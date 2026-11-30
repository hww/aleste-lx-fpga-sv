// ============================================================================
// lx_i2c.sv - Alex I2C master controller (byte-level, no DMA, no FIFO)
//
// CPU MMIO registers:
//   +0 DATA    RW  byte to transmit / received byte
//   +1 CMD     WO  bit0 START, bit1 STOP, bit2 WR, bit3 RD, bit4 NACK
//   +2 STATUS  RW  bit0 BUSY (ro), bit1 NACK (ro), bit2 DONE (w1c)
//   +3 CTRL    RW  bits[1:0] SLOT, bit2 EN, bit3 IRQE
//
// A CMD write may combine several operations (for example START|WR). They run
// in the fixed order START, WR/RD, STOP. BUSY stays 1 until the whole command
// has finished, and DONE is set once, at that moment. A CMD write while BUSY
// is ignored.
//
// WR and RD are accepted only while the bus is owned (after START, before
// STOP); otherwise they are dropped. STOP while the bus is free is a no-op.
//
// The controller drives SDA/SCL for all slots through a 4-slot mux selected
// by CTRL.SLOT. Pins are open-drain: *_o = 0 pulls the line low, *_o = 1
// releases it (external pull-up). *_i reads the actual line level.
//
// Bus contract: one CPU MMIO operation per cs_i assertion (bus_taken).
// ============================================================================

`default_nettype none

module lx_i2c #(
    parameter int CLK_HZ  = 54_000_000,
    parameter int I2C_KHZ = 100,
    parameter int N_SLOTS = 4
) (
    input  logic        clk,
    input  logic        rst,

    // CPU MMIO
    input  logic        cs_i,
    input  logic        we_i,
    input  logic [2:0]  adr_i,
    input  logic [7:0]  dat_i,
    output logic [7:0]  dat_o,
    output logic        ack_o,
    input  logic        sup_i,

    // I2C pins (per slot, open-drain)
    output logic [N_SLOTS-1:0] scl_o,
    input  logic [N_SLOTS-1:0] scl_i,
    output logic [N_SLOTS-1:0] sda_o,
    input  logic [N_SLOTS-1:0] sda_i,

    output logic        irq_o
);

    // ------------------------------------------------------------------------
    // SCL divider: one SCL half-period = CLK_HZ / (2 * I2C_KHZ) clocks.
    // ------------------------------------------------------------------------
    localparam int HALF  = CLK_HZ / (2 * I2C_KHZ);
    localparam int DIV_W = (HALF <= 1) ? 1 : $clog2(HALF + 1);

    // ------------------------------------------------------------------------
    // CPU bus handshake
    // ------------------------------------------------------------------------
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

    // ------------------------------------------------------------------------
    // Registers and command flags
    // ------------------------------------------------------------------------
    logic [7:0] data_reg;
    logic [7:0] ctrl_reg;
    logic       st_nack;
    logic       st_done;

    wire [1:0] slot_sel = ctrl_reg[1:0];
    wire       en       = ctrl_reg[2];
    wire       irqe     = ctrl_reg[3];

    logic cmd_start;
    logic cmd_stop;
    logic cmd_wr;
    logic cmd_rd;
    logic cmd_nack;
    logic job;          // a command is in flight; DONE is raised when it ends

    // ------------------------------------------------------------------------
    // FSM
    //   *_L = SCL low phase, *_H = SCL high phase (one half-period each)
    // ------------------------------------------------------------------------
    typedef enum logic [3:0] {
        S_IDLE,
        S_START_0,   // bus owned, SCL low: release SDA first (repeated START)
        S_START_A,   // SCL high, SDA high (setup)
        S_START_B,   // SCL high, SDA low  (hold), then SCL low
        S_BIT_L,     // SCL low: put the bit on SDA (or release it for a read)
        S_BIT_H,     // SCL high: slave samples / drives; master samples at end
        S_ACK_L,     // SCL low: ACK slot, who drives SDA depends on direction
        S_ACK_H,     // SCL high: sample ACK from the slave (write)
        S_STOP_A,    // SCL low, SDA low
        S_STOP_B,    // SCL high, SDA low
        S_STOP_C     // SCL high, SDA high (bus free time)
    } state_t;

    state_t state;

    logic [DIV_W-1:0] div_cnt;
    logic [2:0]       bit_cnt;
    logic [7:0]       shifter;
    logic             is_read;
    logic             rx_nack;
    logic             scl_q;
    logic             sda_q;
    logic             bus_active;   // START issued, STOP not yet: SCL is held low between bytes

    wire busy = (state != S_IDLE) | cmd_start | cmd_wr | cmd_rd | cmd_stop | job;

    // ------------------------------------------------------------------------
    // Open-drain pins: only the selected slot is driven, the others are released
    // ------------------------------------------------------------------------
    logic [N_SLOTS-1:0] scl_drive;
    logic [N_SLOTS-1:0] sda_drive;

    always_comb begin
        scl_drive = '1;
        sda_drive = '1;
        if (en) begin
            scl_drive[slot_sel] = scl_q;
            sda_drive[slot_sel] = sda_q;
        end
    end

    assign scl_o = scl_drive;
    assign sda_o = sda_drive;

    wire sda_in = sda_i[slot_sel];

    wire tick = (div_cnt == DIV_W'(HALF - 1));

    // ------------------------------------------------------------------------
    // FSM + datapath
    // ------------------------------------------------------------------------
    always_ff @(posedge clk) begin
        if (rst) begin
            state      <= S_IDLE;
            div_cnt    <= '0;
            bit_cnt    <= '0;
            shifter    <= 8'h00;
            is_read    <= 1'b0;
            rx_nack    <= 1'b0;
            scl_q      <= 1'b1;
            sda_q      <= 1'b1;
            bus_active <= 1'b0;
            data_reg   <= 8'h00;
            ctrl_reg   <= 8'h00;
            st_nack    <= 1'b0;
            st_done    <= 1'b0;
            cmd_start  <= 1'b0;
            cmd_stop   <= 1'b0;
            cmd_wr     <= 1'b0;
            cmd_rd     <= 1'b0;
            cmd_nack   <= 1'b0;
            job        <= 1'b0;
        end else begin
            // ---------------- CPU writes ----------------
            if (cpu_wr) begin
                case (adr_i)
                    3'h0: data_reg <= dat_i;

                    3'h1: begin
                        // A command is accepted only while the controller is idle.
                        if (!busy && (dat_i[3:0] != 4'b0000)) begin
                            cmd_start <= dat_i[0];
                            cmd_stop  <= dat_i[1];
                            cmd_wr    <= dat_i[2];
                            cmd_rd    <= dat_i[3] & ~dat_i[2];
                            cmd_nack  <= dat_i[4];
                            job       <= 1'b1;
                            st_done   <= 1'b0;
                        end
                    end

                    3'h2: if (dat_i[2]) st_done <= 1'b0;   // DONE is w1c

                    3'h3: ctrl_reg <= dat_i;

                    default: ;
                endcase
            end

            // ---------------- FSM ----------------
            case (state)
                S_IDLE: begin
                    div_cnt <= '0;

                    // While the bus is free both lines are released. While we
                    // own the bus (between START and STOP) the lines keep their
                    // last value, so SCL stays low between bytes.
                    if (!bus_active) begin
                        scl_q <= 1'b1;
                        sda_q <= 1'b1;
                    end

                    if (!en) begin
                        // Controller disabled: drop anything pending.
                        cmd_start  <= 1'b0;
                        cmd_stop   <= 1'b0;
                        cmd_wr     <= 1'b0;
                        cmd_rd     <= 1'b0;
                        cmd_nack   <= 1'b0;
                        job        <= 1'b0;
                        bus_active <= 1'b0;
                    end else if (cmd_start) begin
                        cmd_start <= 1'b0;
                        state     <= bus_active ? S_START_0 : S_START_A;
                    end else if ((cmd_wr || cmd_rd) && !bus_active) begin
                        // No START yet: nothing to transfer on, drop it.
                        cmd_wr   <= 1'b0;
                        cmd_rd   <= 1'b0;
                        cmd_nack <= 1'b0;
                    end else if (cmd_wr) begin
                        cmd_wr  <= 1'b0;
                        shifter <= data_reg;
                        is_read <= 1'b0;
                        bit_cnt <= 3'd7;
                        state   <= S_BIT_L;
                    end else if (cmd_rd) begin
                        cmd_rd   <= 1'b0;
                        cmd_nack <= 1'b0;
                        rx_nack  <= cmd_nack;
                        shifter  <= 8'h00;
                        is_read  <= 1'b1;
                        bit_cnt  <= 3'd7;
                        state    <= S_BIT_L;
                    end else if (cmd_stop) begin
                        cmd_stop <= 1'b0;
                        if (bus_active) state <= S_STOP_A;
                    end else if (job) begin
                        // Everything requested by the last CMD write is done.
                        job     <= 1'b0;
                        st_done <= 1'b1;
                    end
                end

                // ---------------- START / repeated START ----------------
                S_START_0: begin
                    scl_q <= 1'b0;
                    sda_q <= 1'b1;
                    if (tick) begin
                        div_cnt <= '0;
                        state   <= S_START_A;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                S_START_A: begin
                    scl_q <= 1'b1;
                    sda_q <= 1'b1;
                    if (tick) begin
                        div_cnt <= '0;
                        sda_q   <= 1'b0;          // SDA 1->0 while SCL is high
                        state   <= S_START_B;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                S_START_B: begin
                    scl_q <= 1'b1;
                    sda_q <= 1'b0;
                    if (tick) begin
                        div_cnt    <= '0;
                        scl_q      <= 1'b0;       // SCL low, ready for data
                        bus_active <= 1'b1;
                        state      <= S_IDLE;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                // ---------------- DATA BIT ----------------
                S_BIT_L: begin
                    scl_q <= 1'b0;
                    sda_q <= is_read ? 1'b1 : shifter[7];   // release SDA for a read
                    if (tick) begin
                        div_cnt <= '0;
                        scl_q   <= 1'b1;
                        state   <= S_BIT_H;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                S_BIT_H: begin
                    scl_q <= 1'b1;
                    if (tick) begin
                        div_cnt <= '0;
                        scl_q   <= 1'b0;
                        shifter <= {shifter[6:0], is_read ? sda_in : 1'b0};
                        if (bit_cnt == 3'd0) begin
                            state <= S_ACK_L;
                        end else begin
                            bit_cnt <= bit_cnt - 3'd1;
                            state   <= S_BIT_L;
                        end
                    end else div_cnt <= div_cnt + 1'b1;
                end

                // ---------------- ACK ----------------
                S_ACK_L: begin
                    scl_q <= 1'b0;
                    // Read: master answers ACK (0) or NACK (1).
                    // Write: master releases SDA so the slave can ACK.
                    sda_q <= is_read ? rx_nack : 1'b1;
                    if (tick) begin
                        div_cnt <= '0;
                        scl_q   <= 1'b1;
                        state   <= S_ACK_H;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                S_ACK_H: begin
                    scl_q <= 1'b1;
                    if (tick) begin
                        div_cnt <= '0;
                        scl_q   <= 1'b0;
                        st_nack <= !is_read & sda_in;   // write: slave did not ACK
                        if (is_read) data_reg <= shifter;
                        state   <= S_IDLE;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                // ---------------- STOP ----------------
                S_STOP_A: begin
                    scl_q <= 1'b0;
                    sda_q <= 1'b0;
                    if (tick) begin
                        div_cnt <= '0;
                        scl_q   <= 1'b1;
                        state   <= S_STOP_B;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                S_STOP_B: begin
                    scl_q <= 1'b1;
                    sda_q <= 1'b0;
                    if (tick) begin
                        div_cnt <= '0;
                        sda_q   <= 1'b1;          // SDA 0->1 while SCL is high
                        state   <= S_STOP_C;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                S_STOP_C: begin
                    scl_q <= 1'b1;
                    sda_q <= 1'b1;
                    if (tick) begin
                        div_cnt    <= '0;
                        bus_active <= 1'b0;
                        state      <= S_IDLE;
                    end else div_cnt <= div_cnt + 1'b1;
                end

                default: state <= S_IDLE;
            endcase
        end
    end

    // ------------------------------------------------------------------------
    // Read mux
    // ------------------------------------------------------------------------
    always_comb begin
        case (adr_i)
            3'h0:    dat_o = data_reg;
            3'h1:    dat_o = 8'h00;                              // CMD is write-only
            3'h2:    dat_o = {5'b00000, st_done, st_nack, busy};
            3'h3:    dat_o = ctrl_reg;
            default: dat_o = 8'hFF;
        endcase
    end

    assign irq_o = st_done & irqe & en;

    wire _unused = &{1'b0, sup_i, scl_i};

endmodule

`default_nettype wire
