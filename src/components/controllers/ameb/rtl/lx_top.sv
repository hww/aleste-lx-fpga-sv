// ============================================================================
// lx_top.sv - Alesta LX top-level: PIC + Timer + SPI + DMA
//
// CPU MMIO address map (adr_i[7:0]):
//   0x00..0x1F  PIC   (lx_sys, adr_i[7:5] == 3'b000)
//   0x20..0x3F  SPI   (alex_spi, adr_i[7:5] == 3'b001)
//   0x40..0x7F  DMA   (lx_dma_1d, adr_i[7:6] == 2'b01)
//   0xF4..0xF6  Timer (lx_sys)
//
// DMA master port goes to external memory / I/O bus (dma_*).
// SPI FIFO interface is wired to DMA peripheral request/ack:
//   ch0: memory -> SPI TX FIFO   (DRQ = SPI TX FIFO not full)
//   ch1: SPI RX FIFO -> memory   (DRQ = SPI RX FIFO not empty)
//
// IRQ aggregation: PIC channels 0..5, 7..15 from irq_ext_i;
//                  channel 6 from timer (internal).
// SPI IRQ is wired to PIC channel 5 by default (platform policy).
// DMA IRQ is wired to PIC channel 4 by default.
//
// Bus contract: one CPU MMIO operation per cs_i assertion. ack_o is
// produced by the bus_taken state machine below; submodules receive a
// single-cycle cs_i gate and their own ack_o is not used for the top.
// ============================================================================

`default_nettype none

module lx_top #(
    parameter int CLK_HZ     = 54_000_000,
    parameter int NUM_DMA    = 4,
    parameter int FIFO_DEPTH = 16
) (
    input  logic        clk,
    input  logic        rst,

    // CPU MMIO slave
    input  logic        cs_i,
    input  logic        we_i,
    input  logic [7:0]  adr_i,
    input  logic [7:0]  dat_i,
    output logic [7:0]  dat_o,
    output logic        ack_o,
    input  logic        sup_i,

    // External IRQ lines (channels 0..5, 7..15; bit 6 tied to timer internally)
    input  logic [15:0] irq_ext_i,
    output logic        int_o,
    output logic        int_block_o,
    output logic        nmi_block_o,

    // SPI pins
    output logic        spi_sck_o,
    output logic        spi_mosi_o,
    input  logic        spi_miso_i,
    output logic        spi_cs_n_o,
    input  logic        gpio0_dreq_n_i,

    // DMA master port (memory / I/O bus)
    output logic        dma_cyc_o,
    output logic        dma_we_o,
    output logic [23:0] dma_adr_o,
    output logic [7:0]  dma_dat_o,
    input  logic [7:0]  dma_dat_i,
    input  logic        dma_ack_i,
    input  logic        dma_err_i
);

    // ------------------------------------------------------------------------
    // CPU bus state machine: one operation per cs_i assertion.
    //
    // The submodules see cs_i_gated = cs_i & sel & ~bus_taken. They perform
    // their internal side effect on the single cycle when cs_i_gated is high.
    // The top owns ack_o and dat_o mux, so the exact sample cycle of the
    // external bridge is irrelevant.
    // ------------------------------------------------------------------------

    logic cpu_bus_taken;
    logic cpu_ack_q;

    always_ff @(posedge clk) begin
        if (rst) begin
            cpu_bus_taken <= 1'b0;
            cpu_ack_q     <= 1'b0;
        end else begin
            if (!cs_i) begin
                cpu_bus_taken <= 1'b0;
                cpu_ack_q     <= 1'b0;
            end else if (!cpu_bus_taken) begin
                cpu_bus_taken <= 1'b1;
                cpu_ack_q     <= 1'b1;
            end
        end
    end

    assign ack_o = cpu_ack_q;

    wire cpu_cycle = cs_i & ~cpu_bus_taken;

    // ------------------------------------------------------------------------
    // Address decoders
    // ------------------------------------------------------------------------

    wire sys_sel = (adr_i[7:5] == 3'b000) ||
                   (adr_i == 8'hF4) ||
                   (adr_i == 8'hF5) ||
                   (adr_i == 8'hF6);

    wire spi_sel = (adr_i[7:5] == 3'b001);
    wire dma_sel = (adr_i[7:6] == 2'b01);

    // ------------------------------------------------------------------------
    // IRQ aggregation
    // ------------------------------------------------------------------------
    logic [15:0] irq_to_pic;
    logic        spi_irq;
    logic        dma_irq;

    always_comb begin
        irq_to_pic      = irq_ext_i;
        irq_to_pic[6]   = 1'b0;   // internal timer owns channel 6 in lx_sys
        irq_to_pic[5]   = irq_ext_i[5] | spi_irq;
        irq_to_pic[4]   = irq_ext_i[4] | dma_irq;
    end

    // ------------------------------------------------------------------------
    // PIC + Timer
    // ------------------------------------------------------------------------
    logic [7:0] sys_dat;

    lx_sys #(.CLK_HZ(CLK_HZ)) u_sys (
        .clk         (clk),
        .rst         (rst),
        .cs_i        (cpu_cycle & sys_sel),
        .we_i        (we_i),
        .adr_i       (adr_i),
        .dat_i       (dat_i),
        .dat_o       (sys_dat),
        .ack_o       (),
        .sup_i       (sup_i),
        .irq_i       (irq_to_pic),
        .int_ack_i   (1'b0),
        .int_o       (int_o),
        .int_block_o (int_block_o),
        .nmi_block_o (nmi_block_o)
    );

    // ------------------------------------------------------------------------
    // SPI
    // ------------------------------------------------------------------------
    logic [7:0] spi_dat;
    logic       spi_ack_unused;

    logic        spi_dma_tx_req;
    logic        spi_dma_tx_ack;
    logic [7:0]  spi_dma_tx_dat;    // DMA -> SPI TX FIFO
    logic [7:0]  spi_dma_tx_out;    // SPI TX FIFO current byte (unused)
    logic        spi_dma_rx_req;
    logic        spi_dma_rx_ack;
    logic [7:0]  spi_dma_rx_dat;    // SPI RX FIFO current byte
    logic        spi_dma_rx_idle;

    alex_spi #(.FIFO_DEPTH(FIFO_DEPTH)) u_spi (
        .clk              (clk),
        .rst              (rst),
        .cs_i             (cpu_cycle & spi_sel),
        .we_i             (we_i),
        .adr_i            (adr_i[2:0]),
        .dat_i            (dat_i),
        .dat_o            (spi_dat),
        .ack_o            (spi_ack_unused),
        .spi_sck_o        (spi_sck_o),
        .spi_mosi_o       (spi_mosi_o),
        .spi_miso_i       (spi_miso_i),
        .spi_cs_n_o       (spi_cs_n_o),
        .gpio0_dreq_n_i   (gpio0_dreq_n_i),
        .dma_tx_req_o     (spi_dma_tx_req),
        .dma_tx_ack_i     (spi_dma_tx_ack),
        .dma_tx_dat_i     (spi_dma_tx_dat),
        .dma_tx_dat_o     (spi_dma_tx_out),
        .dma_rx_req_o     (spi_dma_rx_req),
        .dma_rx_ack_i     (spi_dma_rx_ack),
        .dma_rx_dat_o     (spi_dma_rx_dat),
        .dma_rx_idle_i    (spi_dma_rx_idle),
        .irq_o            (spi_irq)
    );

    // ------------------------------------------------------------------------
    // DMA
    // ------------------------------------------------------------------------
    logic [7:0] dma_dat;
    logic       dma_ack_unused;

    logic [NUM_DMA-1:0] dma_drq;
    logic [NUM_DMA-1:0] dma_dack;

    // ch0: memory -> SPI TX FIFO (DRQ = SPI TX FIFO not full)
    // ch1: SPI RX FIFO -> memory (DRQ = SPI RX FIFO not empty)
    assign dma_drq[0] = spi_dma_tx_req;
    assign dma_drq[1] = spi_dma_rx_req;
    assign dma_drq[2] = 1'b0;
    assign dma_drq[3] = 1'b0;

    // DACK gates
    assign spi_dma_tx_ack = dma_dack[0];
    assign spi_dma_rx_ack = dma_dack[1];

    // SPI TX FIFO push: DMA drives dma_dat_o in the DACK cycle (S_WR, dma_we_o=1,
    // adr = 0xFE_xxxx), SPI latches it into TX FIFO on the same edge.
    assign spi_dma_tx_dat  = dma_dat_o;
    assign spi_dma_rx_idle = !spi_dma_rx_req;

    // DMA read data mux:
    //   src in SPI RX space (0xFD_xxxx), read -> spi_dma_rx_dat
    //   otherwise                             -> external memory (dma_dat_i)
    logic [7:0] dma_dat_mux;
    always_comb begin
        dma_dat_mux = dma_dat_i;
        if (!dma_we_o && (dma_adr_o[23:16] == 8'hFD))
            dma_dat_mux = spi_dma_rx_dat;
    end

    lx_dma_1d #(.NUM_CH(NUM_DMA)) u_dma (
        .clk        (clk),
        .rst        (rst),
        .cs_i       (cpu_cycle & dma_sel),
        .we_i       (we_i),
        .adr_i      (adr_i[6:0]),
        .dat_i      (dat_i),
        .dat_o      (dma_dat),
        .ack_o      (dma_ack_unused),
        .dma_cyc_o  (dma_cyc_o),
        .dma_we_o   (dma_we_o),
        .dma_adr_o  (dma_adr_o),
        .dma_dat_o  (dma_dat_o),
        .dma_dat_i  (dma_dat_mux),
        .dma_ack_i  (dma_ack_i),
        .dma_err_i  (dma_err_i),
        .drq_i      (dma_drq),
        .dack_o     (dma_dack),
        .irq_o      (dma_irq)
    );

    // ------------------------------------------------------------------------
    // CPU read mux
    // ------------------------------------------------------------------------
    always_comb begin
        dat_o = 8'hFF;
        if (sys_sel)      dat_o = sys_dat;
        else if (spi_sel) dat_o = spi_dat;
        else if (dma_sel) dat_o = dma_dat;
    end

    // ch2/ch3 DACK unused in this top
    wire _unused_dack = &{1'b0, dma_dack[3:2]};

endmodule

`default_nettype wire
