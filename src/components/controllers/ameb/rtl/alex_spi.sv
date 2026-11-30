`default_nettype none

module alex_spi #(
    parameter int FIFO_DEPTH = 16
)(
    input  logic       clk,
    input  logic       rst,

    // CPU MMIO slave (8-bit, offsets 0x00..0x07)
    input  logic       cs_i,
    input  logic       we_i,
    input  logic [2:0] adr_i,
    input  logic [7:0] dat_i,
    output logic [7:0] dat_o,
    output logic       ack_o,

    // Slot SPI & control pins
    output logic       spi_sck_o,
    output logic       spi_mosi_o,
    input  logic       spi_miso_i,
    output logic       spi_cs_n_o,
    input  logic       gpio0_dreq_n_i, // active-low: 0 = module ready

    // Internal FIFO interface to SysDMA (byte stream per direction)
    output logic       dma_tx_req_o,
    input  logic       dma_tx_ack_i,
    input  logic [7:0] dma_tx_dat_i,
    output logic [7:0] dma_tx_dat_o,

    output logic       dma_rx_req_o,
    input  logic       dma_rx_ack_i,
    output logic [7:0] dma_rx_dat_o,
    input  logic       dma_rx_idle_i,

    output logic       irq_o
);

    localparam int PTR_W = $clog2(FIFO_DEPTH + 1);

    logic [15:0] len_cfg;
    logic [7:0]  ctrl_cfg;
    logic [7:0]  fill_cfg;

    logic [1:0]  job_mode;
    logic        job_last;
    logic        job_wait_dreq;
    logic        job_active;

    logic        st_done;
    logic        st_stall;
    logic        cs_n_q;

    wire         en      = ctrl_cfg[0];
    wire [3:0]   clk_div = ctrl_cfg[4:1];
    wire         cpol    = ctrl_cfg[5];
    wire         cpha    = ctrl_cfg[6];
    wire         irq_en  = ctrl_cfg[7];

    localparam logic [1:0] MODE_TX_ONLY = 2'd0;
    localparam logic [1:0] MODE_RX_ONLY = 2'd1;
    localparam logic [1:0] MODE_DUPLEX  = 2'd2;

    // Synchronized DREQ_N input
    logic [1:0] dreq_n_sync;
    always_ff @(posedge clk) begin
        if (rst) dreq_n_sync <= 2'b11;
        else     dreq_n_sync <= {dreq_n_sync[0], gpio0_dreq_n_i};
    end
    wire dreq_n_pin = dreq_n_sync[1]; // 0 = module ready

    // CPU slave handshake
    // CPU slave handshake: one operation per cs_i assertion.
    // bus_taken latches the acceptance of the current cycle; cpu_wr/cpu_rd
    // are single-cycle strobes. Repeated cs_i without deassertion does not
    // repeat the operation (important for Z80 I/O cycles, where IORQ#/RD#/WR#
    // stay active for several clocks).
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
            // else: cs_i still high, cycle already accepted; wait for release
        end
    end

    assign ack_o = ack_q;
    wire cpu_wr = cs_i &  we_i & ~bus_taken & ~ack_q;
    wire cpu_rd = cs_i & ~we_i & ~bus_taken & ~ack_q;

    // TX and RX FIFOs
    logic [7:0]                    tx_mem [FIFO_DEPTH];
    logic [$clog2(FIFO_DEPTH)-1:0] tx_wptr, tx_rptr;
    logic [PTR_W-1:0]              tx_cnt;

    logic [7:0]                    rx_mem [FIFO_DEPTH];
    logic [$clog2(FIFO_DEPTH)-1:0] rx_wptr, rx_rptr;
    logic [PTR_W-1:0]              rx_cnt;

    wire tx_empty = (tx_cnt == '0);
    wire tx_full  = (tx_cnt == PTR_W'(FIFO_DEPTH));
    wire rx_empty = (rx_cnt == '0);
    wire rx_full  = (rx_cnt == PTR_W'(FIFO_DEPTH));

    wire cmd_wr    = cpu_wr && (adr_i == 3'h1);
    wire cmd_abort = cmd_wr && dat_i[6];
    wire cmd_start = cmd_wr && dat_i[5] && !cmd_abort && en && !job_active && !st_done;

    logic       spi_pop_tx;
    wire        cpu_push_tx = cpu_wr && (adr_i == 3'h0) && !tx_full;
    wire        dma_push_tx = dma_tx_ack_i && !tx_full;
    wire        tx_push     = cpu_push_tx || dma_push_tx;
    wire [7:0]  tx_push_dat = dma_push_tx ? dma_tx_dat_i : dat_i;
    wire        tx_pop      = spi_pop_tx && !tx_empty;

    logic       spi_push_rx;
    wire        cpu_pop_rx  = cpu_rd && (adr_i == 3'h0) && !rx_empty;
    wire        dma_pop_rx  = dma_rx_ack_i && !rx_empty;
    wire        rx_push     = spi_push_rx && !rx_full;
    wire        rx_pop      = dma_pop_rx || cpu_pop_rx;

    always_comb begin
        dma_tx_req_o = job_active && (job_mode != MODE_RX_ONLY) && (tx_cnt <= PTR_W'(FIFO_DEPTH / 2)) && !tx_full;
        dma_rx_req_o = (job_mode != MODE_TX_ONLY) && !rx_empty;
        dma_tx_dat_o = tx_mem[tx_rptr];
        dma_rx_dat_o = rx_empty ? 8'h00 : rx_mem[rx_rptr];
    end

    typedef enum logic [2:0] {
        ST_IDLE,
        ST_CS_SETUP,
        ST_WAIT_DREQ,
        ST_RUN,
        ST_STALL,
        ST_CS_RELEASE,
        ST_DONE
    } spi_state_t;

    spi_state_t state;
    logic [3:0]   div_cnt;
    logic [2:0]   bit_cnt;
    logic [16:0]  bytes_left;
    logic [7:0]   sh_tx;
    logic [7:0]   sh_rx;
    logic         sck_q;
    logic         mosi_q;
    logic         sample_phase;

    wire need_tx_byte   = (job_mode == MODE_TX_ONLY) || (job_mode == MODE_DUPLEX);
    wire need_rx_room   = (job_mode == MODE_RX_ONLY) || (job_mode == MODE_DUPLEX);
    wire can_shift_byte = (!need_tx_byte || !tx_empty) && (!need_rx_room || !rx_full);

    assign spi_sck_o  = sck_q;
    assign spi_mosi_o = mosi_q;
    assign spi_cs_n_o = cs_n_q;
    assign irq_o      = st_done && irq_en;

    always_comb begin
        dat_o = 8'hFF;
        case (adr_i)
            3'h0:    dat_o = rx_empty ? 8'hFF : rx_mem[rx_rptr];
            3'h1:    dat_o = 8'h00;
            3'h2:    dat_o = len_cfg[7:0];
            3'h3:    dat_o = len_cfg[15:8];
            3'h4:    dat_o = ctrl_cfg;
            3'h5:    dat_o = {3'b0, ~cs_n_q, dreq_n_pin, st_stall, st_done, (job_active || (state == ST_DONE))};
            3'h6:    dat_o = fill_cfg;
            default: dat_o = 8'hFF;
        endcase
    end

    task automatic load_tx_byte(input logic [7:0] b);
        mosi_q <= b[7];
        sh_tx  <= {b[6:0], 1'b0};
    endtask

    task automatic prime_byte(input logic [1:0] m);
        div_cnt      <= 4'd0;
        bit_cnt      <= 3'd7;
        sample_phase <= 1'b0;
        sck_q        <= cpol;
        if (m == MODE_RX_ONLY) begin
            load_tx_byte(fill_cfg);
        end else begin
            load_tx_byte(tx_mem[tx_rptr]);
            spi_pop_tx <= 1'b1;
        end
    endtask

    always_ff @(posedge clk) begin
        if (rst) begin
            state         <= ST_IDLE;
            len_cfg       <= 16'd0;
            ctrl_cfg      <= 8'h1E;
            fill_cfg      <= 8'hFF;
            job_mode      <= MODE_TX_ONLY;
            job_last      <= 1'b0;
            job_wait_dreq <= 1'b0;
            job_active    <= 1'b0;
            st_done       <= 1'b0;
            st_stall      <= 1'b0;
            cs_n_q        <= 1'b1;
            sck_q         <= 1'b0;
            mosi_q        <= 1'b1;
            div_cnt       <= 4'd0;
            bit_cnt       <= 3'd7;
            bytes_left    <= 17'd0;
            sh_tx         <= 8'h00;
            sh_rx         <= 8'h00;
            sample_phase  <= 1'b0;
            tx_wptr       <= '0;
            tx_rptr       <= '0;
            tx_cnt        <= '0;
            rx_wptr       <= '0;
            rx_rptr       <= '0;
            rx_cnt        <= '0;
        end else begin
            spi_pop_tx  <= 1'b0;
            spi_push_rx <= 1'b0;

            if (cpu_wr) begin
                case (adr_i)
                    3'h2: len_cfg[7:0]   <= dat_i;
                    3'h3: len_cfg[15:8]  <= dat_i;
                    3'h4: ctrl_cfg       <= dat_i;
                    3'h5: begin
                        if (dat_i[1]) st_done  <= 1'b0;
                        if (dat_i[2]) st_stall <= 1'b0;
                    end
                    3'h6: fill_cfg       <= dat_i;
                    default: ;
                endcase
            end

            if (cmd_abort) begin
                state      <= ST_IDLE;
                job_active <= 1'b0;
                cs_n_q     <= 1'b1;
                sck_q      <= cpol;
                tx_wptr    <= '0;
                tx_rptr    <= '0;
                tx_cnt     <= '0;
                rx_wptr    <= '0;
                rx_rptr    <= '0;
                rx_cnt     <= '0;
            end else begin
                if (tx_push && !tx_pop) begin
                    tx_mem[tx_wptr] <= tx_push_dat;
                    tx_wptr         <= tx_wptr + 1'b1;
                    tx_cnt          <= tx_cnt + 1'b1;
                end else if (!tx_push && tx_pop) begin
                    tx_rptr <= tx_rptr + 1'b1;
                    tx_cnt  <= tx_cnt - 1'b1;
                end else if (tx_push && tx_pop) begin
                    tx_mem[tx_wptr] <= tx_push_dat;
                    tx_wptr         <= tx_wptr + 1'b1;
                    tx_rptr         <= tx_rptr + 1'b1;
                end

                if (rx_push && !rx_pop) begin
                    rx_mem[rx_wptr] <= sh_rx;
                    rx_wptr         <= rx_wptr + 1'b1;
                    rx_cnt          <= rx_cnt + 1'b1;
                end else if (!rx_push && rx_pop) begin
                    rx_rptr <= rx_rptr + 1'b1;
                    rx_cnt  <= rx_cnt - 1'b1;
                end else if (rx_push && rx_pop) begin
                    rx_mem[rx_wptr] <= sh_rx;
                    rx_wptr         <= rx_wptr + 1'b1;
                    rx_rptr         <= rx_rptr + 1'b1;
                end

                case (state)
                    ST_IDLE: begin
                        sck_q <= cpol;
                        if (cmd_start) begin
                            job_mode      <= dat_i[1:0];
                            job_last      <= dat_i[3];
                            job_wait_dreq <= dat_i[4];
                            job_active    <= 1'b1;
                            bytes_left    <= (len_cfg == 16'd0) ? 17'h10000 : {1'b0, len_cfg};
                            div_cnt       <= 4'd0;
                            if (dat_i[2]) begin
                                state <= ST_CS_SETUP;
                            end else if (dat_i[4]) begin
                                state <= ST_WAIT_DREQ;
                            end else if (((dat_i[1:0] == MODE_TX_ONLY || dat_i[1:0] == MODE_DUPLEX) && tx_empty) ||
                                         ((dat_i[1:0] == MODE_RX_ONLY || dat_i[1:0] == MODE_DUPLEX) && rx_full)) begin
                                st_stall <= 1'b1;
                                state    <= ST_STALL;
                            end else begin
                                prime_byte(dat_i[1:0]);
                                state <= ST_RUN;
                            end
                        end
                    end

                    ST_CS_SETUP: begin
                        cs_n_q <= 1'b0;
                        if (div_cnt == clk_div) begin
                            div_cnt <= 4'd0;
                            if (job_wait_dreq) begin
                                state <= ST_WAIT_DREQ;
                            end else if ((need_tx_byte && tx_empty) || (need_rx_room && rx_full)) begin
                                st_stall <= 1'b1;
                                state    <= ST_STALL;
                            end else begin
                                prime_byte(job_mode);
                                state <= ST_RUN;
                            end
                        end else begin
                            div_cnt <= div_cnt + 1'b1;
                        end
                    end

                    ST_WAIT_DREQ: begin
                        if (dreq_n_pin == 1'b0) begin
                            if ((need_tx_byte && tx_empty) || (need_rx_room && rx_full)) begin
                                st_stall <= 1'b1;
                                state    <= ST_STALL;
                            end else begin
                                prime_byte(job_mode);
                                state <= ST_RUN;
                            end
                        end
                    end

                    ST_STALL: begin
                        sck_q <= cpol;
                        if (can_shift_byte) begin
                            prime_byte(job_mode);
                            state <= ST_RUN;
                        end
                    end

                    ST_RUN: begin
                        if (div_cnt == clk_div) begin
                            div_cnt <= 4'd0;
                            if (!sample_phase) begin
                                if (!cpha) begin
                                    sh_rx <= {sh_rx[6:0], spi_miso_i};
                                end
                                sck_q        <= ~cpol;
                                sample_phase <= 1'b1;
                            end else begin
                                sck_q <= cpol;
                                if (cpha) begin
                                    sh_rx <= {sh_rx[6:0], spi_miso_i};
                                end
                                if (bit_cnt == 3'd0) begin
                                    if (need_rx_room) spi_push_rx <= 1'b1;
                                    if (bytes_left > 17'd1) begin
                                        bytes_left   <= bytes_left - 17'd1;
                                        bit_cnt      <= 3'd7;
                                        sample_phase <= 1'b0;
                                        if (need_tx_byte && tx_empty) begin
                                            st_stall <= 1'b1;
                                            state    <= ST_STALL;
                                        end else if (need_rx_room && rx_full) begin
                                            st_stall <= 1'b1;
                                            state    <= ST_STALL;
                                        end else if (need_tx_byte) begin
                                            load_tx_byte(tx_mem[tx_rptr]);
                                            spi_pop_tx <= 1'b1;
                                        end else begin
                                            load_tx_byte(fill_cfg);
                                        end
                                    end else begin
                                        bytes_left <= 17'd0;
                                        job_active <= 1'b0;
                                        state      <= job_last ? ST_CS_RELEASE : ST_DONE;
                                    end
                                end else begin
                                    bit_cnt      <= bit_cnt - 3'd1;
                                    mosi_q       <= sh_tx[7];
                                    sh_tx        <= {sh_tx[6:0], 1'b0};
                                    sample_phase <= 1'b0;
                                end
                            end
                        end else begin
                            div_cnt <= div_cnt + 1'b1;
                        end
                    end

                    ST_CS_RELEASE: begin
                        sck_q <= cpol;
                        if (div_cnt == clk_div) begin
                            cs_n_q  <= 1'b1;
                            div_cnt <= 4'd0;
                            state   <= ST_DONE;
                        end else begin
                            div_cnt <= div_cnt + 1'b1;
                        end
                    end

                    ST_DONE: begin
                        sck_q <= cpol;
                        if ((job_mode == MODE_TX_ONLY) || (rx_empty && dma_rx_idle_i)) begin
                            st_done <= 1'b1;
                            state   <= ST_IDLE;
                        end
                    end

                    default: state <= ST_IDLE;
                endcase
            end
        end
    end

endmodule

