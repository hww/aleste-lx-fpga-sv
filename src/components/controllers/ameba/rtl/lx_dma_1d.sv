`default_nettype none

module lx_dma_1d #(
    parameter int NUM_CH = 4
)(
    input  logic        clk,
    input  logic        rst,

    // CPU slave (MMIO)
    input  logic        cs_i,
    input  logic        we_i,
    input  logic [6:0]  adr_i,      // [5:4] = channel (0..3), [3:0] = reg
    input  logic [7:0]  dat_i,
    output logic [7:0]  dat_o,
    output logic        ack_o,

    // Bus master (memory & I/O)
    output logic        dma_cyc_o,
    output logic        dma_we_o,
    output logic [23:0] dma_adr_o,
    output logic [7:0]  dma_dat_o,
    input  logic [7:0]  dma_dat_i,
    input  logic        dma_ack_i,
    input  logic        dma_err_i,

    // 4 peripheral / SPI request & acknowledge lines
    input  logic [NUM_CH-1:0] drq_i,
    output logic [NUM_CH-1:0] dack_o,

    output logic        irq_o
);

    // Регистры на канал (16 байт на канал):
    // 0x0..0x2 : SRC[23:0]
    // 0x3..0x5 : DST[23:0]
    // 0x6..0x7 : LEN[15:0] (0 = 65536)
    // 0x8      : CTRL
    //              [0]   = start / busy trigger
    //              [2:1] = src mode: 00=INC, 01=DEC, 10=FIXED
    //              [4:3] = dst mode: 00=INC, 01=DEC, 10=FIXED
    //              [5]   = trig src: 0=SW immediate, 1=use drq_i[ch]
    //              [6]   = auto-reload (ring)
    //              [7]   = irq enable
    // 0x9      : STATUS ([0]=busy, [1]=done, [2]=err; W1C for done/err)

    logic [23:0] src_cfg  [NUM_CH];
    logic [23:0] dst_cfg  [NUM_CH];
    logic [15:0] len_cfg  [NUM_CH];
    logic [7:0]  ctrl_cfg [NUM_CH];

    logic [23:0] src_cur  [NUM_CH];
    logic [23:0] dst_cur  [NUM_CH];
    logic [16:0] len_cur  [NUM_CH];
    logic [NUM_CH-1:0] ch_busy;
    logic [NUM_CH-1:0] ch_done;
    logic [NUM_CH-1:0] ch_err;

    typedef enum logic [1:0] {
        S_IDLE,
        S_RD,
        S_WR,
        S_GAP
    } state_t;

    state_t st;
    logic [$clog2(NUM_CH)-1:0] cur_ch;
    logic [7:0] buf_byte;

    // CPU MMIO handshake
        // CPU MMIO handshake: one operation per cs_i assertion.
    // bus_taken latches the acceptance of the current cycle; cpu_wr is a
    // single-cycle strobe. Repeated cs_i without deassertion does not repeat
    // the operation (important for Z80 I/O cycles).
    logic bus_taken;
    logic ack_q;

    always_ff @(posedge clk) begin
        if (rst) begin
            bus_taken <= 1'b0;
            ack_q     <= 1'b0;
        end else begin
            if (!cs_i) begin
                bus_taken <= 1'b0;
                ack_q     <= 1'b0;
            end else if (!bus_taken) begin
                bus_taken <= 1'b1;
                ack_q     <= 1'b1;
            end
        end
    end

    assign ack_o = ack_q;
    wire cpu_wr = cs_i & we_i & ~bus_taken & ~ack_q;

    // Выбор следующего готового канала (простой round-robin / приоритет SW и DRQ)
    logic has_req;
    logic [$clog2(NUM_CH)-1:0] next_ch;

    always_comb begin
        logic [$clog2(NUM_CH)-1:0] ch_idx;
        has_req = 1'b0;
        next_ch = '0;
        for (int i = 0; i < NUM_CH; i++) begin
            ch_idx = $clog2(NUM_CH)'((cur_ch + 1 + i) % NUM_CH);
            if (!has_req && ch_busy[ch_idx]) begin
                if (!ctrl_cfg[ch_idx][5] || drq_i[ch_idx]) begin
                    has_req = 1'b1;
                    next_ch = ch_idx;
                end
            end
        end
    end

    // Выходы мастера шины и DACK
    always_comb begin
        dma_cyc_o = (st == S_RD) || (st == S_WR);
        dma_we_o  = (st == S_WR);
        dma_adr_o = (st == S_WR) ? dst_cur[cur_ch] : src_cur[cur_ch];
        dma_dat_o = buf_byte;
        dack_o    = '0;
        if ((st == S_RD || st == S_WR) && (dma_ack_i || dma_err_i) && ctrl_cfg[cur_ch][5]) begin
            dack_o[cur_ch] = 1'b1;
        end
    end

    // Прерывание при любом done с включённым irq enable
    always_comb begin
        irq_o = 1'b0;
        for (int i = 0; i < NUM_CH; i++) begin
            if (ch_done[i] && ctrl_cfg[i][7]) irq_o = 1'b1;
        end
    end

    // Чтение регистров CPU
    always_comb begin
        int ch;
        ch = int'(adr_i[5:4]);
        dat_o = 8'hFF;
        if (ch < NUM_CH) begin
            case (adr_i[3:0])
                4'h0: dat_o = src_cfg[ch][7:0];
                4'h1: dat_o = src_cfg[ch][15:8];
                4'h2: dat_o = src_cfg[ch][23:16];
                4'h3: dat_o = dst_cfg[ch][7:0];
                4'h4: dat_o = dst_cfg[ch][15:8];
                4'h5: dat_o = dst_cfg[ch][23:16];
                4'h6: dat_o = len_cfg[ch][7:0];
                4'h7: dat_o = len_cfg[ch][15:8];
                4'h8: dat_o = ctrl_cfg[ch];
                4'h9: dat_o = {5'b0, ch_err[ch], ch_done[ch], ch_busy[ch]};
                default: dat_o = 8'hFF;
            endcase
        end
    end

    // Основной автомат и запись регистров
    always_ff @(posedge clk) begin
        if (rst) begin
            st     <= S_IDLE;
            cur_ch <= '0;
            buf_byte <= 8'h00;
            for (int i = 0; i < NUM_CH; i++) begin
                src_cfg[i]  <= '0;
                dst_cfg[i]  <= '0;
                len_cfg[i]  <= '0;
                ctrl_cfg[i] <= '0;
                src_cur[i]  <= '0;
                dst_cur[i]  <= '0;
                len_cur[i]  <= '0;
                ch_busy[i]  <= 1'b0;
                ch_done[i]  <= 1'b0;
                ch_err[i]   <= 1'b0;
            end
        end else begin
            // Запись регистров от CPU
            if (cpu_wr) begin
                int ch;
                ch = int'(adr_i[5:4]);
                if (ch < NUM_CH) begin
                    case (adr_i[3:0])
                        4'h0: src_cfg[ch][7:0]   <= dat_i;
                        4'h1: src_cfg[ch][15:8]  <= dat_i;
                        4'h2: src_cfg[ch][23:16] <= dat_i;
                        4'h3: dst_cfg[ch][7:0]   <= dat_i;
                        4'h4: dst_cfg[ch][15:8]  <= dat_i;
                        4'h5: dst_cfg[ch][23:16] <= dat_i;
                        4'h6: len_cfg[ch][7:0]   <= dat_i;
                        4'h7: len_cfg[ch][15:8]  <= dat_i;
                        4'h8: begin
                            ctrl_cfg[ch] <= dat_i;
                            if (dat_i[0] && !ch_busy[ch]) begin
                                src_cur[ch] <= src_cfg[ch];
                                dst_cur[ch] <= dst_cfg[ch];
                                len_cur[ch] <= (len_cfg[ch] == 16'd0) ? 17'h10000 : {1'b0, len_cfg[ch]};
                                ch_busy[ch] <= 1'b1;
                                ch_done[ch] <= 1'b0;
                                ch_err[ch]  <= 1'b0;
                            end
                        end
                        4'h9: begin
                            if (dat_i[1]) ch_done[ch] <= 1'b0;
                            if (dat_i[2]) ch_err[ch]  <= 1'b0;
                        end
                        default: ;
                    endcase
                end
            end

            // Конечный автомат пересылки (по 1 байту + 1 такт паузы S_GAP)
            case (st)
                S_IDLE: begin
                    if (has_req) begin
                        cur_ch <= next_ch;
                        st     <= S_RD;
                    end
                end

                S_RD: begin
                    if (dma_err_i) begin
                        ch_err[cur_ch]  <= 1'b1;
                        ch_busy[cur_ch] <= 1'b0;
                        st              <= S_IDLE;
                    end else if (dma_ack_i) begin
                        buf_byte <= dma_dat_i;
                        st       <= S_WR;
                    end
                end

                S_WR: begin
                    if (dma_err_i) begin
                        ch_err[cur_ch]  <= 1'b1;
                        ch_busy[cur_ch] <= 1'b0;
                        st              <= S_IDLE;
                    end else if (dma_ack_i) begin
                        // Обновление адресов (INC / DEC / FIXED)
                        case (ctrl_cfg[cur_ch][2:1])
                            2'd0:    src_cur[cur_ch] <= src_cur[cur_ch] + 24'd1;
                            2'd1:    src_cur[cur_ch] <= src_cur[cur_ch] - 24'd1;
                            default: ; // FIXED
                        endcase

                        case (ctrl_cfg[cur_ch][4:3])
                            2'd0:    dst_cur[cur_ch] <= dst_cur[cur_ch] + 24'd1;
                            2'd1:    dst_cur[cur_ch] <= dst_cur[cur_ch] - 24'd1;
                            default: ; // FIXED
                        endcase

                        if (len_cur[cur_ch] > 17'd1) begin
                            len_cur[cur_ch] <= len_cur[cur_ch] - 17'd1;
                            st              <= S_GAP;
                        end else begin
                            // Конец блока
                            if (ctrl_cfg[cur_ch][6]) begin
                                // Auto-reload (ring)
                                src_cur[cur_ch] <= src_cfg[cur_ch];
                                dst_cur[cur_ch] <= dst_cfg[cur_ch];
                                len_cur[cur_ch] <= (len_cfg[cur_ch] == 16'd0) ? 17'h10000 : {1'b0, len_cfg[cur_ch]};
                                ch_done[cur_ch] <= 1'b1;
                            end else begin
                                len_cur[cur_ch] <= 17'd0;
                                ch_busy[cur_ch] <= 1'b0;
                                ch_done[cur_ch] <= 1'b1;
                            end
                            st <= S_GAP;
                        end
                    end
                end

                S_GAP: begin
                    st <= S_IDLE;
                end

                default: st <= S_IDLE;
            endcase
        end
    end

    wire _unused_adr = adr_i[6];


endmodule
