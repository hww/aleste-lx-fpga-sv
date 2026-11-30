// ============================================================================
// lx_ms2_top.sv - Top de integracion: lx_ms2 + lx_ms2_sai (rev. D, v3)
//
// Toda la mezcla (voces, retorno FX, auriculares) ocurre en la FPGA. El MCU
// solo recibe un estereo (envio FX) y devuelve un estereo (retorno FX); va
// como esclavo SAI con el MCLK/BCLK/FS de la FPGA.
//
// Asignacion de lineas (2x PCM1681 + 1x PCM1864 + MCU):
//   DAC A (audio)  DATA1: L = voz 0,  R = voz 1
//                  DATA2: L = voz 2,  R = voz 3
//                  DATA3: L/R = mezcla principal (seco + retorno FX)
//                  DATA4: L/R = auriculares (principal x HP_VOL)
//   DAC B (CV)     DATAj: L = CUTOFF j, R = RES j   (j = 0..3)
//   MCU            mcu_tx_o: envio FX estereo; mcu_rx_i: retorno FX estereo
//   ADC (PCM1864)  DOUT1: L = retorno voz 0, R = voz 1
//                  DOUT2: L = retorno voz 2, R = voz 3
//
//   LOOPBACK = 1 (pruebas): el audio de las voces que sale por DATA1/DATA2 del
//   DAC A vuelve como retorno del ADC, y el envio FX vuelve como retorno FX
//   (MCU transparente, sin retardo).
// ============================================================================
`default_nettype none

module lx_ms2_top #(
    parameter int CLK_HZ   = 54_000_000,
    parameter bit LOOPBACK = 1'b0
) (
    input  logic        clk,            // 54 MHz
    input  logic        rst,
    input  logic        mclk_i,         // 24.576 MHz

    // Esclavo de CPU (ya decodificado)
    input  logic        cs_i,
    input  logic        we_i,
    input  logic [6:0]  adr_i,
    input  logic [7:0]  dat_i,
    output logic [7:0]  dat_o,
    output logic        ack_o,

    // Maestro DMA
    output logic        dma_cyc_o,
    output logic [23:0] dma_adr_o,
    input  logic [7:0]  dma_dat_i,
    input  logic        dma_ack_i,
    input  logic        dma_err_i,

    // Pines SAI
    output logic        mclk_o,
    output logic        bclk_o,
    output logic        fs_o,
    output logic [3:0]  dac_a_sd_o,
    output logic [3:0]  dac_b_sd_o,
    input  logic [1:0]  adc_sd_i,
    output logic        mcu_tx_o,
    input  logic        mcu_rx_i,

    // Observacion
    output logic signed [15:0] out_l,
    output logic signed [15:0] out_r,
    output logic signed [15:0] hp_l,
    output logic signed [15:0] hp_r,
    output logic        irq_o
);

    logic        frame;
    logic [4*16-1:0] rx_ext;
    logic [4*24-1:0] tx_ext;
    logic [8*24-1:0] cv;
    logic [23:0] fx_l, fx_r;
    logic signed [15:0] fx_rx_l, fx_rx_r;
    logic        tx_upd;

    // ---- palabras de 32 bits por linea (dato justificado a la izquierda)
    logic [9*32-1:0] tx_l, tx_r;
    wire [31:0] main_l = {out_l, 16'h0000};
    wire [31:0] main_r = {out_r, 16'h0000};
    wire [31:0] phn_l  = {hp_l,  16'h0000};
    wire [31:0] phn_r  = {hp_r,  16'h0000};
    always_comb begin
        // DAC A
        tx_l[0*32 +: 32] = {tx_ext[0*24 +: 24], 8'h00};   // voz 0
        tx_r[0*32 +: 32] = {tx_ext[1*24 +: 24], 8'h00};   // voz 1
        tx_l[1*32 +: 32] = {tx_ext[2*24 +: 24], 8'h00};   // voz 2
        tx_r[1*32 +: 32] = {tx_ext[3*24 +: 24], 8'h00};   // voz 3
        tx_l[2*32 +: 32] = main_l;  tx_r[2*32 +: 32] = main_r;   // principal
        tx_l[3*32 +: 32] = phn_l;   tx_r[3*32 +: 32] = phn_r;    // auriculares
        // DAC B: CUTOFF j a la izquierda, RES j a la derecha
        for (int j = 0; j < 4; j++) begin
            tx_l[(4+j)*32 +: 32] = {cv[(2*j)*24   +: 24], 8'h00};
            tx_r[(4+j)*32 +: 32] = {cv[(2*j+1)*24 +: 24], 8'h00};
        end
        // MCU: envio FX
        tx_l[8*32 +: 32] = {fx_l, 8'h00};
        tx_r[8*32 +: 32] = {fx_r, 8'h00};
    end

    // ---- retornos (ADC y MCU)
    logic [3*16-1:0] rx_l, rx_r;
    logic [8:0] sd_o;
    wire [2:0] sd_in = LOOPBACK ? {sd_o[8], dac_a_sd_o[1], dac_a_sd_o[0]}
                                : {mcu_rx_i, adc_sd_i};
    // voz 0 = L de DOUT1, 1 = R de DOUT1, 2 = L de DOUT2, 3 = R de DOUT2
    assign rx_ext  = {rx_r[31:16], rx_l[31:16], rx_r[15:0], rx_l[15:0]};
    assign fx_rx_l = rx_l[47:32];
    assign fx_rx_r = rx_r[47:32];

    assign dac_a_sd_o = sd_o[3:0];
    assign dac_b_sd_o = sd_o[7:4];
    assign mcu_tx_o   = sd_o[8];

    lx_ms2 #(
        .CLK_HZ   (CLK_HZ),
        .RATE_HZ  (48_000),
        .EXT_TICK (1'b1)
    ) u_ms2 (
        .clk(clk), .rst(rst),
        .cs_i(cs_i), .we_i(we_i), .adr_i(adr_i), .dat_i(dat_i),
        .dat_o(dat_o), .ack_o(ack_o),
        .dma_cyc_o(dma_cyc_o), .dma_adr_o(dma_adr_o),
        .dma_dat_i(dma_dat_i), .dma_ack_i(dma_ack_i), .dma_err_i(dma_err_i),
        .frame_i(frame), .rx_ext_i(rx_ext),
        .tx_ext_o(tx_ext), .cv_o(cv),
        .fx_l_o(fx_l), .fx_r_o(fx_r), .fx_rx_l_i(fx_rx_l), .fx_rx_r_i(fx_rx_r),
        .tx_upd_o(tx_upd),
        .out_l(out_l), .out_r(out_r), .hp_l_o(hp_l), .hp_r_o(hp_r), .irq_o(irq_o)
    );

    lx_ms2_sai #(.NTX(9), .NRX(3)) u_sai (
        .clk(clk), .rst(rst), .mclk_i(mclk_i),
        .mclk_o(mclk_o), .bclk_o(bclk_o), .fs_o(fs_o),
        .sd_o(sd_o), .sd_i(sd_in),
        .tx_l_i(tx_l), .tx_r_i(tx_r), .tx_upd_i(tx_upd),
        .rx_l_o(rx_l), .rx_r_o(rx_r), .frame_o(frame)
    );

endmodule
