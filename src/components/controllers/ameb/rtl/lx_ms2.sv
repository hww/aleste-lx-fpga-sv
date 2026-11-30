// ============================================================================
// lx_ms2.sv - Magic Sound 2 del Aleste LX, rev. D
//
// 4 canales de muestras por DMA (maestro Wishbone de 8 bits), 48 kHz.
// Novedades de la rev. D respecto a la C:
//   - CH_CTRL bit 4 EXT_ENABLE: la fuente del canal es la entrada del conector
//     externo (SAI RX) en lugar de la muestra del DMA.
//   - Controles de ganancia y mezcla agrupados en el bloque 10h-1Fh.
//   - Todas las ganancias (8 bits) viven en una RAM pequena (2 puertos) y un
//     unico multiplicador las recorre en secuencia tras cada tick de 48 kHz.
//
// Camino de senal (por voz n):
//   smp[n]  --x EXT_GAIN[n]-------------------> tx_ext_o[n]  (DAC A, a la analogica)
//   src[n] = EXT_ENABLE ? rx_ext_i[n] : smp[n]       (retorno del ADC)
//   seco   = suma_n( src[n] x VOL_L/R[n] ) -> x VOL_L/R global
//   envio  = suma_n( src[n] x VOL_L/R[n] x FX_SEND_GAIN[n] )  -> fx_l_o/fx_r_o (MCU)
//   retorno del MCU (fx_rx_*_i) x FX_RETURN_L/R
//   principal out_l/r = sat( seco + retorno FX )                 (DAC A, DATA3)
//   auriculares hp_l/r = principal x HP_VOL_L/R                  (DAC A, DATA4)
//   cv_o: 8 CV suavizados hacia el DAC B
//
// Pagina MMIO 7 (FF0380-FF03FF):
//   00 CTRL      RW  bit 0 habilita la MS2 (si no, silencio y sin DMA)
//   01 STATUS    R   [3:0] fin de muestra (pegajoso), [7:4] canal sonando
//                W   1 = borra el fin de muestra de ese canal
//   02 TIMER_LO  RW  periodo del temporizador en muestras de 48 kHz
//   03 TIMER_HI  RW  (0 = parado)
//   04 IRQ_CTRL  RW  bit 0 IRQ fin de muestra, bit 1 IRQ temporizador
//   05 IRQ_STAT  R   bit 0 fin de muestra pendiente, bit 1 temporizador
//                W   1 = borra
//   06-0F        reservado (comun / sistema)
//   10 VOL_L     RW  volumen global izquierdo (0-255, def. FF)
//   11 VOL_R     RW  volumen global derecho (0-255, def. FF)
//   12 HP_VOL_L  RW  volumen de auriculares izquierdo (def. FF)
//   13 HP_VOL_R  RW  volumen de auriculares derecho (def. FF)
//   14-17 EXT_GAIN_CH0..3      RW  ganancia hacia el conector externo (def. FF)
//   18-1B FX_SEND_GAIN_CH0..3  RW  ganancia de envio a FX (def. 0)
//   1C FX_RETURN_L, 1D FX_RETURN_R  RW  volumen del retorno FX del MCU (def. FF)
//   1E-1F        reservado (mezclador)
//   60-6F CV     RW  8 valores de 16 bits (sin signo) hacia el DAC B, 2 bytes
//                    cada uno (LO primero; el HI aplica): 60/61 CUTOFF0,
//                    62/63 RES0, 64/65 CUTOFF1, ... 6E/6F RES3.
//                    0 = minimo, FFFF = maximo (se envia como complemento a
//                    dos con el MSB invertido). Reset: CUTOFF=FFFF, RES=0000.
//   70 CV_SLEW   RW  [3:0] suavizado de los CV: constante de tiempo 2^n
//                    muestras (0 = sin suavizado, 10 = ~21 ms)
//   20-2F, 30-3F, 40-4F, 50-5F: canales 0-3
//     +0 CTRL    RW  bit 0 suena, bit 1 bucle, bit 2 16 bits, bit 3 IRQ al
//                    terminar, bit 4 EXT_ENABLE
//     +1..+3 START, +4..+6 END, +7..+9 LOOP (24 bits, byte bajo primero)
//     +A VOL_L, +B VOL_R   volumen del canal
//     +C..+E STEP 8.16 (1.0 = 010000h = 48 kHz, en 8 y en 16 bits)
//     +F  R: [0] sonando, [1] fin; [7:4] pos. alta
//     En 16 bits START/END/LOOP son direcciones en bytes y deben ser pares.
// El byte alto de cada valor de 24 bits (+3, +6, +9, +E) aplica el valor.
// Ganancias: g/256 (255 ~ 1.0).
// ============================================================================
`default_nettype none

module lx_ms2 #(
    parameter int CLK_HZ   = 54_000_000,
    parameter int RATE_HZ  = 48_000,
    // 1: el tick de 48 kHz viene de frame_i (inicio de trama del SAI), asi no
    //    hay deriva entre el reloj interno y el MCLK. 0: divisor interno.
    parameter bit EXT_TICK = 1'b1
) (
    input  logic        clk,
    input  logic        rst,

    // Esclavo (CPU), ya decodificado
    input  logic        cs_i,
    input  logic        we_i,
    input  logic [6:0]  adr_i,
    input  logic [7:0]  dat_i,
    output logic [7:0]  dat_o,
    output logic        ack_o,

    // Maestro de lectura (DMA de muestras)
    output logic        dma_cyc_o,
    output logic [23:0] dma_adr_o,
    input  logic [7:0]  dma_dat_i,
    input  logic        dma_ack_i,
    input  logic        dma_err_i,

    // Lado SAI (todo en el dominio clk)
    input  logic        frame_i,        // pulso de 1 clk: inicio de trama
    input  logic [4*16-1:0] rx_ext_i,   // retorno de los 4 conectores (16 bits con signo)
    output logic [4*24-1:0] tx_ext_o,   // audio de las 4 voces hacia el DAC A (24 bits con signo)
    output logic [8*24-1:0] cv_o,       // 8 CV hacia el DAC B: CUTOFF0,RES0,CUTOFF1,... (24 bits con signo)
    output logic [23:0] fx_l_o,         // envio FX izquierdo hacia el MCU (24 bits con signo)
    output logic [23:0] fx_r_o,
    input  logic signed [15:0] fx_rx_l_i,   // retorno FX del MCU (16 bits con signo)
    input  logic signed [15:0] fx_rx_r_i,
    output logic        tx_upd_o,       // se invierte al terminar de actualizar lo anterior

    output logic signed [15:0] out_l,   // mezcla principal: seco + retorno FX
    output logic signed [15:0] out_r,
    output logic signed [15:0] hp_l_o,  // auriculares
    output logic signed [15:0] hp_r_o,
    output logic        irq_o
);

    localparam int DIV = CLK_HZ / RATE_HZ;

    // ------------------------------------------------------------- Registros
    logic [7:0]  g_ctrl, irq_ctrl;
    logic [1:0]  irq_stat;
    logic [15:0] tmr_period, tmr_cnt;

    logic [3:0]  c_play, c_loop, c_16b, c_irq, c_eof, c_ext;
    logic [23:0] c_start [4], c_end [4], c_lpos [4], c_step [4];
    logic [15:0] tmp [4];
    logic [15:0] cv_t [8];                      // CV objetivo
    logic [7:0]  cv_tmp;                        // byte bajo en espera
    logic [3:0]  cv_sh;                         // suavizado
    logic [39:0] c_pos [4];
    logic signed [15:0] c_smp [4];

    logic ack_q;
    always_ff @(posedge clk) ack_q <= cs_i & ~ack_q;
    assign ack_o = ack_q;
    wire wr = cs_i & we_i & ~ack_q;
    wire       is_ch = (adr_i[6:4] >= 3'd2) && (adr_i[6:4] <= 3'd5);
    wire [1:0] ch    = 2'(adr_i[6:4] - 3'd2);
    wire [3:0] reg_o = adr_i[3:0];
    wire       en    = g_ctrl[0];

    // ------------------------------------------- RAM de ganancias (8 bits x 32)
    // indice = {grupo[2:0], n[1:0]}
    //   0: EXT_GAIN[n]   1: FX_SEND[n]   2: VOL_L canal n   3: VOL_R canal n
    //   4: n=0 VOL_L glob, 1 VOL_R glob, 2 FX_RETURN_L, 3 FX_RETURN_R
    //   5: n=0 HP_VOL_L, 1 HP_VOL_R
    // gmap devuelve {valido, indice[4:0]} para una direccion de la CPU.
    function automatic logic [5:0] gmap(input logic [6:0] a);
        logic [1:0] n;
        gmap = 6'd0;
        if (a[6:4] >= 3'd2 && a[6:4] <= 3'd5) begin
            n = 2'(a[6:4] - 3'd2);
            case (a[3:0])
                4'hA: gmap = {1'b1, 3'd2, n};
                4'hB: gmap = {1'b1, 3'd3, n};
                default: ;
            endcase
        end else if (a[6:4] == 3'd1) begin
            case (a[3:0])
                4'h0: gmap = {1'b1, 3'd4, 2'd0};      // VOL_L global
                4'h1: gmap = {1'b1, 3'd4, 2'd1};      // VOL_R global
                4'h2: gmap = {1'b1, 3'd5, 2'd0};      // HP_VOL_L
                4'h3: gmap = {1'b1, 3'd5, 2'd1};      // HP_VOL_R
                4'h4, 4'h5, 4'h6, 4'h7: gmap = {1'b1, 3'd0, a[1:0]}; // EXT_GAIN_CH0..3
                4'h8, 4'h9, 4'hA, 4'hB: gmap = {1'b1, 3'd1, a[1:0]}; // FX_SEND_GAIN_CH0..3
                4'hC: gmap = {1'b1, 3'd4, 2'd2};      // FX_RETURN_L
                4'hD: gmap = {1'b1, 3'd4, 2'd3};      // FX_RETURN_R
                default: ;
            endcase
        end
    endfunction

    function automatic logic [7:0] gdef(input logic [4:0] i);
        gdef = (i[4:2] == 3'd1) ? 8'h00 : 8'hFF;      // envio FX a 0, el resto a 1.0
    endfunction

    wire [5:0] gsel = gmap(adr_i);

    logic [4:0] init_cnt;
    logic       init_run;
    always_ff @(posedge clk) begin
        if (rst) begin init_cnt <= '0; init_run <= 1'b1; end
        else if (init_run) begin
            init_cnt <= init_cnt + 5'd1;
            if (init_cnt == 5'd31) init_run <= 1'b0;
        end
    end

    logic [7:0] gram [32];
    logic [7:0] cpu_q, mx_q, gm_data;
    logic [4:0] gm_addr, mx_addr;
    logic       gm_we;
    always_comb begin
        if (init_run) begin
            gm_we = 1'b1; gm_addr = init_cnt; gm_data = gdef(init_cnt);
        end else begin
            gm_we = wr & gsel[5]; gm_addr = gsel[4:0]; gm_data = dat_i;
        end
    end
    always_ff @(posedge clk) begin           // puerto A: CPU, puerto B: mezclador
        if (gm_we) gram[gm_addr] <= gm_data;
        cpu_q <= gram[gm_addr];
        mx_q  <= gram[mx_addr];
    end

    // ---------------------------------------------------------- Reloj 48 kHz
    logic [$clog2(DIV)-1:0] div;
    logic tick_i;
    always_ff @(posedge clk) begin
        tick_i <= 1'b0;
        if (rst) div <= '0;
        else if (div == DIV - 1) begin div <= '0; tick_i <= 1'b1; end
        else div <= div + 1'b1;
    end
    wire tick = EXT_TICK ? frame_i : tick_i;

    // -------------------------------------------------------------- DMA
    typedef enum logic [1:0] {D_IDLE, D_RD0, D_RD1} dstate_t;
    dstate_t dst;
    logic [1:0] dch;
    logic [3:0] todo;
    logic [7:0] lo_byte;
    // En 16 bits la posicion cuenta bytes: el paso se duplica y la direccion
    // se alinea a par (START/END/LOOP en bytes y pares). Asi STEP = 1.0 son
    // 48 kHz tambien en 16 bits, y los pasos fraccionarios no desalinean.
    wire  [23:0] cur_idx = c_pos[dch][39:16];
    wire  [23:0] cur_adr = cur_idx - {23'd0, c_16b[dch] & cur_idx[0]};

    always_comb begin
        dma_cyc_o = (dst == D_RD0) || (dst == D_RD1);
        dma_adr_o = (dst == D_RD1) ? cur_adr + 24'd1 : cur_adr;
    end

    always_ff @(posedge clk) begin
        if (rst) begin
            g_ctrl <= '0;
            cv_tmp <= '0; cv_sh <= 4'd0;
            for (int i = 0; i < 8; i++) cv_t[i] <= (i % 2) ? 16'h0000 : 16'hFFFF;
            irq_ctrl <= '0; irq_stat <= '0;
            tmr_period <= '0; tmr_cnt <= '0;
            c_play <= '0; c_loop <= '0; c_16b <= '0; c_irq <= '0; c_eof <= '0; c_ext <= '0;
            dst <= D_IDLE; todo <= '0; dch <= '0;
            for (int i = 0; i < 4; i++) begin
                c_start[i] <= '0; c_end[i] <= '0; c_lpos[i] <= '0; c_step[i] <= 24'h010000;
                tmp[i] <= '0; c_pos[i] <= '0; c_smp[i] <= '0;
            end
        end else begin
            // ---- temporizador
            if (tick && tmr_period != 16'd0) begin
                if (tmr_cnt <= 16'd1) begin
                    tmr_cnt <= tmr_period;
                    if (irq_ctrl[1]) irq_stat[1] <= 1'b1;
                end else tmr_cnt <= tmr_cnt - 16'd1;
            end

            // ---- avance de los canales (en el tick) y peticion de lectura
            if (tick && g_ctrl[0]) begin
                for (int i = 0; i < 4; i++) begin
                    if (c_play[i]) begin : adv
                        logic [39:0] np;
                        np = c_pos[i] + (c_16b[i] ? {15'd0, c_step[i], 1'b0} : {16'd0, c_step[i]});
                        if (np[39:16] >= c_end[i]) begin
                            c_eof[i] <= 1'b1;
                            if (c_irq[i] && irq_ctrl[0]) irq_stat[0] <= 1'b1;
                            if (c_loop[i] && c_lpos[i] < c_end[i])
                                np = {c_lpos[i] + (np[39:16] - c_end[i]), np[15:0]};
                            else begin
                                c_play[i] <= 1'b0;
                                c_smp[i]  <= '0;
                            end
                        end
                        c_pos[i] <= np;
                    end
                end
                todo <= c_play;
            end

            // ---- lectura de las muestras, canal a canal
            case (dst)
                D_IDLE: begin
                    if (todo[0])      begin dch <= 2'd0; dst <= D_RD0; end
                    else if (todo[1]) begin dch <= 2'd1; dst <= D_RD0; end
                    else if (todo[2]) begin dch <= 2'd2; dst <= D_RD0; end
                    else if (todo[3]) begin dch <= 2'd3; dst <= D_RD0; end
                end
                D_RD0: if (dma_ack_i || dma_err_i) begin
                    if (c_16b[dch]) begin
                        lo_byte <= dma_ack_i ? dma_dat_i : 8'h00;
                        dst <= D_RD1;
                    end else begin
                        if (c_play[dch]) c_smp[dch] <= dma_ack_i ? {dma_dat_i, 8'h00} : 16'sd0;
                        todo[dch] <= 1'b0;
                        dst <= D_IDLE;
                    end
                end
                D_RD1: if (dma_ack_i || dma_err_i) begin
                    if (c_play[dch]) c_smp[dch] <= dma_ack_i ? {dma_dat_i, lo_byte} : 16'sd0;
                    todo[dch] <= 1'b0;
                    dst <= D_IDLE;
                end
                default: dst <= D_IDLE;
            endcase
            if (!g_ctrl[0]) todo <= '0;

            // ---- escrituras de la CPU (las ganancias van a la RAM, arriba)
            if (wr) begin
                if (is_ch) begin
                    case (reg_o)
                        4'h0: begin
                            c_loop[ch] <= dat_i[1];
                            c_16b[ch]  <= dat_i[2];
                            c_irq[ch]  <= dat_i[3];
                            c_ext[ch]  <= dat_i[4];
                            c_play[ch] <= dat_i[0];
                            if (dat_i[0] && !c_play[ch]) begin
                                c_pos[ch] <= {c_start[ch], 16'd0};
                                c_eof[ch] <= 1'b0;
                                todo[ch]  <= g_ctrl[0];
                            end
                            if (!dat_i[0]) c_smp[ch] <= '0;
                        end
                        4'h1, 4'h4, 4'h7, 4'hC: tmp[ch][7:0]  <= dat_i;
                        4'h2, 4'h5, 4'h8, 4'hD: tmp[ch][15:8] <= dat_i;
                        4'h3: c_start[ch] <= {dat_i, tmp[ch]};
                        4'h6: c_end[ch]   <= {dat_i, tmp[ch]};
                        4'h9: c_lpos[ch]  <= {dat_i, tmp[ch]};
                        4'hE: c_step[ch]  <= {dat_i, tmp[ch]};
                        default: ;
                    endcase
                end else if (adr_i[6:4] == 3'd6) begin
                    if (!adr_i[0]) cv_tmp <= dat_i;
                    else cv_t[adr_i[3:1]] <= {dat_i, cv_tmp};
                end else begin
                    case (adr_i)
                        7'h00: g_ctrl   <= dat_i;
                        7'h01: c_eof    <= c_eof & ~dat_i[3:0];
                        7'h02: tmr_period[7:0]  <= dat_i;
                        7'h03: begin tmr_period[15:8] <= dat_i; tmr_cnt <= {dat_i, tmr_period[7:0]}; end
                        7'h04: irq_ctrl <= dat_i;
                        7'h05: irq_stat <= irq_stat & ~dat_i[1:0];
                        7'h70: cv_sh    <= dat_i[3:0];
                        default: ;
                    endcase
                end
            end
        end
    end

    assign irq_o = |irq_stat;

    // ---------------------------------------------------------------- Lectura
    // Las ganancias salen de cpu_q (lectura sincrona de la RAM): valida en el
    // ciclo de ack, porque ack_o llega un ciclo despues de cs_i.
    always_comb begin
        dat_o = 8'hFF;
        if (gsel[5]) dat_o = cpu_q;
        else if (is_ch) begin
            case (reg_o)
                4'h0: dat_o = {3'b000, c_ext[ch], c_irq[ch], c_16b[ch], c_loop[ch], c_play[ch]};
                4'h1: dat_o = c_start[ch][7:0];
                4'h2: dat_o = c_start[ch][15:8];
                4'h3: dat_o = c_start[ch][23:16];
                4'h4: dat_o = c_end[ch][7:0];
                4'h5: dat_o = c_end[ch][15:8];
                4'h6: dat_o = c_end[ch][23:16];
                4'h7: dat_o = c_lpos[ch][7:0];
                4'h8: dat_o = c_lpos[ch][15:8];
                4'h9: dat_o = c_lpos[ch][23:16];
                4'hC: dat_o = c_step[ch][7:0];
                4'hD: dat_o = c_step[ch][15:8];
                4'hE: dat_o = c_step[ch][23:16];
                4'hF: dat_o = {c_pos[ch][39:36], 2'b00, c_eof[ch], c_play[ch]};
                default: ;
            endcase
        end else if (adr_i[6:4] == 3'd6) begin
            dat_o = adr_i[0] ? cv_t[adr_i[3:1]][15:8] : cv_t[adr_i[3:1]][7:0];
        end else begin
            case (adr_i)
                7'h00: dat_o = g_ctrl;
                7'h01: dat_o = {c_play, c_eof};
                7'h02: dat_o = tmr_period[7:0];
                7'h03: dat_o = tmr_period[15:8];
                7'h04: dat_o = irq_ctrl;
                7'h05: dat_o = {6'd0, irq_stat};
                7'h70: dat_o = {4'd0, cv_sh};
                default: ;
            endcase
        end
    end

    // ------------------------------------------- Mezclador multiplexado (1 MAC)
    // Tras cada tick, una operacion cada 3 ciclos:
    //   ph0: la RAM lee la ganancia (mx_addr) y se fija el operando A
    //   ph1: p_r <= A x ganancia
    //   ph2: se consume p_r
    // Por voz n (op 0..4):
    //   0: smp x EXT_GAIN          -> tx_ext[n]
    //   1: src x VOL_L             -> pl, acc_l
    //   2: src x VOL_R             -> pr, acc_r
    //   3: pl[23:8] x FX_SEND      -> fxl_acc
    //   4: pr[23:8] x FX_SEND      -> fxr_acc
    // Final:
    //   5: acc_l/1024 x VOL_L glob  -> dry_l        6: idem R -> dry_r
    //   7: retorno FX L x FX_RETURN_L -> wet_l
    //   8: retorno FX R x FX_RETURN_R; out_l = sat(dry_l+wet_l), out_r = sat(dry_r+wet_r)
    //   9: out_l x HP_VOL_L -> hp_l    10: out_r x HP_VOL_R -> hp_r; publica
    // ~130 ciclos de los 1125 disponibles por muestra.
    logic        mx_act, mx_pend;
    logic [9:0]  mx_wd;
    logic [1:0]  mx_ph, mx_ch;
    logic [3:0]  mx_op;
    logic signed [25:0] acc_l, acc_r, fxl_acc, fxr_acc;
    logic signed [23:0] pl_r, pr_r;
    logic signed [15:0] a_r, a_n, dry_l, dry_r, wet_l;
    logic signed [24:0] p_r;
    logic signed [23:0] txe [4];

    wire signed [15:0] p16   = p_r[23:8];
    wire signed [15:0] smp_n = c_smp[mx_ch];
    wire signed [15:0] src_n = c_ext[mx_ch] ? $signed(rx_ext_i[16*mx_ch +: 16]) : smp_n;

    function automatic logic signed [15:0] sat16(input logic signed [16:0] x);
        if (x > 17'sd32767)       sat16 = 16'sh7FFF;
        else if (x < -17'sd32768) sat16 = 16'sh8000;
        else                      sat16 = x[15:0];
    endfunction

    always_comb begin
        case (mx_op)
            4'd0:         a_n = smp_n;
            4'd1, 4'd2:   a_n = src_n;
            4'd3:         a_n = pl_r[23:8];
            4'd4:         a_n = pr_r[23:8];
            4'd5:         a_n = acc_l[25:10];       // /256 vol. de voz, /4 voces
            4'd6:         a_n = acc_r[25:10];
            4'd7:         a_n = fx_rx_l_i;
            4'd8:         a_n = fx_rx_r_i;
            4'd9:         a_n = out_l;
            4'd10:        a_n = out_r;
            default:      a_n = '0;
        endcase
        case (mx_op)
            4'd0:         mx_addr = {3'd0, mx_ch};
            4'd1:         mx_addr = {3'd2, mx_ch};
            4'd2:         mx_addr = {3'd3, mx_ch};
            4'd3, 4'd4:   mx_addr = {3'd1, mx_ch};
            4'd5:         mx_addr = {3'd4, 2'd0};
            4'd6:         mx_addr = {3'd4, 2'd1};
            4'd7:         mx_addr = {3'd4, 2'd2};
            4'd8:         mx_addr = {3'd4, 2'd3};
            4'd9:         mx_addr = {3'd5, 2'd0};
            default:      mx_addr = {3'd5, 2'd1};
        endcase
    end

    always_ff @(posedge clk) begin
        a_r <= a_n;
        p_r <= a_r * $signed({1'b0, mx_q});

        if (rst) begin
            mx_act <= 1'b0; mx_pend <= 1'b0; mx_wd <= '0;
            mx_ph <= '0; mx_op <= '0; mx_ch <= '0;
            acc_l <= '0; acc_r <= '0; fxl_acc <= '0; fxr_acc <= '0;
            pl_r <= '0; pr_r <= '0; dry_l <= '0; dry_r <= '0; wet_l <= '0;
            out_l <= '0; out_r <= '0; hp_l_o <= '0; hp_r_o <= '0;
            fx_l_o <= '0; fx_r_o <= '0;
            tx_upd_o <= 1'b0;
            for (int i = 0; i < 4; i++) txe[i] <= '0;
        end else if (tick) begin
            // las muestras nuevas las trae el DMA: se espera a que termine
            mx_pend <= 1'b1; mx_wd <= '0; mx_act <= 1'b0;
        end else if (mx_pend) begin
            mx_wd <= mx_wd + 10'd1;
            if ((todo == 4'd0 && dst == D_IDLE) || mx_wd == 10'd768) begin   // watchdog: DMA colgado
                mx_pend <= 1'b0; mx_act <= 1'b1;
                mx_ph <= '0; mx_op <= '0; mx_ch <= '0;
                acc_l <= '0; acc_r <= '0; fxl_acc <= '0; fxr_acc <= '0;
            end
        end else if (mx_act) begin
            if (mx_ph != 2'd2) mx_ph <= mx_ph + 2'd1;
            else begin
                mx_ph <= '0;
                case (mx_op)
                    4'd0: txe[mx_ch] <= en ? p_r[23:0] : 24'sd0;
                    4'd1: begin pl_r <= p_r[23:0]; acc_l <= acc_l + 26'(p_r); end
                    4'd2: begin pr_r <= p_r[23:0]; acc_r <= acc_r + 26'(p_r); end
                    4'd3: fxl_acc <= fxl_acc + 26'(p_r);
                    4'd4: fxr_acc <= fxr_acc + 26'(p_r);
                    4'd5: dry_l <= p16;
                    4'd6: dry_r <= p16;
                    4'd7: wet_l <= p16;
                    4'd8: begin
                        out_l <= en ? sat16(17'(dry_l) + 17'(wet_l)) : 16'sd0;
                        out_r <= en ? sat16(17'(dry_r) + 17'(p16))   : 16'sd0;
                    end
                    4'd9:  hp_l_o <= p16;
                    4'd10: hp_r_o <= p16;
                    default: ;
                endcase

                if (mx_op == 4'd4 && mx_ch != 2'd3) begin
                    mx_op <= 4'd0; mx_ch <= mx_ch + 2'd1;
                end else if (mx_op == 4'd10) begin
                    mx_act   <= 1'b0;
                    fx_l_o   <= en ? fxl_acc[25:2] : 24'd0;
                    fx_r_o   <= en ? fxr_acc[25:2] : 24'd0;
                    tx_upd_o <= ~tx_upd_o;               // datos estables: el SAI puede copiarlos
                end else mx_op <= mx_op + 4'd1;
            end
        end
    end

    always_comb
        for (int i = 0; i < 4; i++) tx_ext_o[24*i +: 24] = txe[i];

    // ------------------------------------------------ CV con suavizado (DAC B)
    // Tras cada tick, un solo sumador recorre los 8 CV: y += (objetivo-y)>>n,
    // con paso minimo de 1 LSB para llegar siempre al valor final. Termina en
    // ~16 ciclos, mucho antes de que el mezclador publique (tx_upd_o).
    logic [23:0] cv_y [8];
    logic [3:0]  cv_i;
    logic        cv_run;
    wire  [2:0]  ci = cv_i[2:0];
    wire signed [24:0] cv_diff = $signed({1'b0, cv_t[ci], 8'h00}) -$signed({1'b0, cv_y[ci]});
    wire signed [24:0] cv_sft  = cv_diff >>> cv_sh;
    wire signed [24:0] cv_stp  = (cv_sft == 25'sd0 && cv_diff != 25'sd0)
                               ? (cv_diff[24] ? -25'sd1 : 25'sd1) : cv_sft;
    wire signed [24:0] cv_nxt  = $signed({1'b0, cv_y[ci]}) + cv_stp;

    always_ff @(posedge clk) begin
        if (rst) begin
            cv_run <= 1'b0; cv_i <= '0;
            for (int i = 0; i < 8; i++) cv_y[i] <= {((i % 2) ? 16'h0000 : 16'hFFFF), 8'h00};
        end else if (tick) begin
            cv_run <= 1'b1; cv_i <= '0;
        end else if (cv_run) begin
            cv_y[ci] <= cv_nxt[23:0];
            cv_i     <= cv_i + 4'd1;
            if (cv_i == 4'd7) cv_run <= 1'b0;
        end
    end

    always_comb
        for (int i = 0; i < 8; i++) cv_o[24*i +: 24] = {~cv_y[i][23], cv_y[i][22:0]};

endmodule
