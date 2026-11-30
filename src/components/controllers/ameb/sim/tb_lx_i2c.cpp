// ============================================================================
// tb_lx_i2c.cpp - Verilator test for lx_i2c (master-only, byte-level)
//
// The testbench acts as an I2C slave on slot 0:
//   - START/STOP detected by SDA edges while SCL is high
//   - Address byte: 0xA0 (write) / 0xA1 (read) is ACKed, anything else NACKed
//   - Write: slave ACKs, first byte is the register pointer, then data bytes
//   - Read:  slave drives mem[reg++], master ACKs/NACKs
//
// Scenarios:
//   1. START + WR addr 0xA0 + WR reg 0x00 + WR data 0x42 + STOP
//      -> slave receives reg=0x00, data=0x42
//   2. START + WR addr 0xA0 + WR reg 0x00 + START + WR addr 0xA1 + RD + NACK + STOP
//      -> master reads back 0x5A
//
// Slave timing model (this is what the previous version got wrong):
//   - the 8 data bits are sampled on the 8 rising edges of SCL;
//   - after the 8th rising edge the slave waits for SCL to fall and then
//     drives ACK (receiving) or releases SDA (transmitting);
//   - after the 9th rising edge, at the next falling edge, the slave
//     RELEASES SDA again (or puts the next MSB on it when transmitting).
//     The old model left SDA low after an ACK, which turned every '1' of the
//     following byte into a '0'.
// ============================================================================

#include "Vlx_i2c.h"
#include "verilated.h"

#include <cstdio>
#include <cstdint>
#include <vector>
#include <functional>

// ---------------------------------------------------------------------------
// I2C slave model
// ---------------------------------------------------------------------------

struct I2cSlave {
    enum Phase { IDLE, ADDR, REG, DATA_W, DATA_R };

    uint8_t mem[256] = {0};

    Phase   phase    = IDLE;
    int     sda_q    = 1;       // SDA driven by the slave (1 = release)
    int     bit_cnt  = 0;       // SCL rising edges seen in the current byte (0..9)
    uint8_t shifter  = 0;       // received byte
    uint8_t txbyte   = 0;       // byte being transmitted
    bool    is_read  = false;
    bool    got_start = false;
    bool    got_stop  = false;
    bool    got_addr  = false;
    bool    got_reg   = false;
    bool    master_nack = false;
    uint8_t addr = 0;
    uint8_t reg  = 0;

    int scl_prev = 1;
    int sda_prev = 1;

    // Called once per clock with the resulting LINE levels (wire-AND of all drivers)
    void update(int scl, int sda) {
        // START: SDA 1->0 while SCL is high
        if (scl && sda_prev == 1 && sda == 0) {
            phase     = ADDR;
            got_start = true;
            got_stop  = false;
            got_addr  = false;
            got_reg   = false;
            is_read   = false;
            bit_cnt   = 0;
            shifter   = 0;
            sda_q     = 1;
        }
        // STOP: SDA 0->1 while SCL is high
        if (scl && sda_prev == 0 && sda == 1) {
            got_stop = true;
            phase    = IDLE;
            sda_q    = 1;
        }

        // SCL rising edge: sample
        if (phase != IDLE && scl && !scl_prev) {
            bit_cnt++;
            if (bit_cnt <= 8) {
                if (phase != DATA_R)
                    shifter = (uint8_t)((shifter << 1) | (sda & 1));
            } else if (bit_cnt == 9 && phase == DATA_R) {
                master_nack = (sda & 1) != 0;     // master ACK (0) / NACK (1)
            }
        }

        // SCL falling edge: drive
        if (phase != IDLE && !scl && scl_prev) {
            if (bit_cnt == 8) {
                if (phase == DATA_R) {
                    sda_q = 1;                    // release SDA for the master's ACK/NACK
                } else {
                    bool ack = true;
                    if (phase == ADDR) {
                        addr     = shifter;
                        got_addr = true;
                        is_read  = (addr & 1) != 0;
                        ack      = ((addr & 0xFE) == 0xA0);
                    } else if (phase == REG) {
                        reg     = shifter;
                        got_reg = true;
                    } else {                      // DATA_W
                        mem[reg] = shifter;
                        reg++;
                    }
                    sda_q = ack ? 0 : 1;
                    if (!ack) phase = IDLE;
                }
            } else if (bit_cnt == 9) {
                // End of byte: release SDA, then prepare the next byte
                bit_cnt = 0;
                shifter = 0;
                sda_q   = 1;
                switch (phase) {
                case ADDR:
                    if (is_read) {
                        phase  = DATA_R;
                        txbyte = mem[reg++];
                        sda_q  = (txbyte >> 7) & 1;
                    } else {
                        phase = REG;
                    }
                    break;
                case REG:
                    phase = DATA_W;
                    break;
                case DATA_R:
                    if (!master_nack) {
                        txbyte = mem[reg++];
                        sda_q  = (txbyte >> 7) & 1;
                    } else {
                        phase = IDLE;
                    }
                    break;
                default:
                    break;
                }
            } else if (phase == DATA_R && bit_cnt >= 1 && bit_cnt <= 7) {
                sda_q = (txbyte >> (7 - bit_cnt)) & 1;
            }
        }

        scl_prev = scl;
        sda_prev = sda;
    }

    int sda_out() const { return sda_q; }
};

// ---------------------------------------------------------------------------
// Harness
// ---------------------------------------------------------------------------

struct Top {
    Vlx_i2c* m;
    I2cSlave slave;
    uint64_t cyc = 0;

    explicit Top(Vlx_i2c* m_) : m(m_) {}

    void tick() {
        int scl_m = (m->scl_o >> 0) & 1;   // master: 1 = release, 0 = pull low
        int sda_m = (m->sda_o >> 0) & 1;

        int scl_line = scl_m;                         // slave never pulls SCL
        int sda_line = sda_m & slave.sda_out();       // wire-AND

        slave.update(scl_line, sda_line);

        m->sda_i = sda_line ? 0xF : 0xE;
        m->scl_i = scl_line ? 0xF : 0xE;

        m->clk = 0; m->eval();
        m->clk = 1; m->eval();
        cyc++;
    }

    void idle(int n) {
        m->cs_i = 0;
        for (int i = 0; i < n; i++) tick();
    }

    // One MMIO cycle
    uint8_t mmio(bool we, uint8_t adr, uint8_t dat = 0xFF, bool sup = true) {
        m->cs_i  = 1;
        m->we_i  = we ? 1 : 0;
        m->adr_i = adr;
        m->dat_i = dat;
        m->sup_i = sup ? 1 : 0;
        int guard = 0;
        do {
            tick();
            if (++guard > 16) break;
        } while (!m->ack_o);
        uint8_t out = m->dat_o;
        m->cs_i = 0;
        m->we_i = 0;
        tick();
        return out;
    }

    void wr(uint8_t adr, uint8_t dat) { mmio(true, adr, dat); }
    uint8_t rd(uint8_t adr)          { return mmio(false, adr); }

    // Wait for STATUS.DONE (bit2) with timeout
    bool wait_done(const char* tag, int max_cycles = 2000000) {
        for (int i = 0; i < max_cycles; i++) {
            uint8_t st = rd(0x02);
            if (st & 0x04) return true;
            idle(1);
        }
        printf("  TIMEOUT waiting for DONE (%s)\n", tag);
        printf("    STATUS=0x%02X CTRL=0x%02X DATA=0x%02X\n",
            rd(0x02), rd(0x03), rd(0x00));
        printf("    scl_o=0x%X sda_o=0x%X scl_i=0x%X sda_i=0x%X\n",
            (unsigned)(m->scl_o & 0xF), (unsigned)(m->sda_o & 0xF),
            (unsigned)(m->scl_i & 0xF), (unsigned)(m->sda_i & 0xF));
        return false;
    }

    void clear_done() { wr(0x02, 0x04); }
};

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

static bool test_i2c_write(bool v) {
    Vlx_i2c dut;
    Top t(&dut);
    dut.rst = 1; t.idle(4); dut.rst = 0; t.idle(2);

    // Enable, slot 0
    t.wr(0x03, 0x04);   // I2C_CTRL: EN=1, SLOT=0

    t.wr(0x01, 0x01);   // CMD.START
    if (!t.wait_done("START")) return false;
    t.clear_done();

    // Write address 0xA0 (EEPROM write)
    t.wr(0x00, 0xA0);
    t.wr(0x01, 0x04);   // CMD.WR
    if (!t.wait_done("ADDR write")) return false;
    if (v) printf("  after ADDR: slave addr=0x%02X got_addr=%d is_read=%d got_start=%d NACK=%d\n",
           t.slave.addr, t.slave.got_addr, t.slave.is_read, t.slave.got_start,
           (t.rd(0x02) >> 1) & 1);
    t.clear_done();

    // Write register 0x00
    t.wr(0x00, 0x00);
    t.wr(0x01, 0x04);
    if (!t.wait_done("REG write")) return false;
    if (v) printf("  after REG:  slave reg=0x%02X got_reg=%d\n", t.slave.reg, t.slave.got_reg);
    t.clear_done();

    // Write data 0x42
    t.wr(0x00, 0x42);
    t.wr(0x01, 0x04);
    if (!t.wait_done("DATA write")) return false;
    if (v) printf("  after DATA: slave mem[0x00]=0x%02X reg=0x%02X\n",
           t.slave.mem[0x00], t.slave.reg);
    t.clear_done();

    // STOP
    t.wr(0x01, 0x02);   // CMD.STOP
    if (!t.wait_done("STOP")) return false;
    t.clear_done();

    if (t.slave.addr != 0xA0) {
        printf("  FAIL slave.addr = 0x%02X, expected 0xA0\n", t.slave.addr);
        return false;
    }
    if (!t.slave.got_stop) {
        printf("  FAIL slave did not see STOP\n");
        return false;
    }
    if (t.slave.mem[0x00] != 0x42) {
        printf("  FAIL slave.mem[0x00] = 0x%02X, expected 0x42\n", t.slave.mem[0x00]);
        return false;
    }
    return true;
}

static bool test_i2c_read(bool v) {
    Vlx_i2c dut;
    Top t(&dut);
    dut.rst = 1; t.idle(4); dut.rst = 0; t.idle(2);

    // Preload slave memory
    t.slave.mem[0x00] = 0x5A;

    t.wr(0x03, 0x04);   // EN=1, SLOT=0

    // START + WR addr 0xA0
    t.wr(0x01, 0x01);   // START
    if (!t.wait_done("START")) return false;
    t.clear_done();

    t.wr(0x00, 0xA0);
    t.wr(0x01, 0x04);   // WR
    if (!t.wait_done("ADDR W")) return false;
    t.clear_done();

    // Write register 0x00
    t.wr(0x00, 0x00);
    t.wr(0x01, 0x04);
    if (!t.wait_done("REG")) return false;
    t.clear_done();

    // Repeated START + WR addr 0xA1 (read)
    t.wr(0x01, 0x01);   // START
    if (!t.wait_done("RESTART")) return false;
    t.clear_done();

    t.wr(0x00, 0xA1);
    t.wr(0x01, 0x04);   // WR
    if (!t.wait_done("ADDR R")) return false;
    t.clear_done();

    // RD with NACK (last byte)
    t.wr(0x01, 0x08 | 0x10);   // RD | NACK
    if (!t.wait_done("RD")) return false;
    uint8_t data = t.rd(0x00);
    t.clear_done();

    // STOP
    t.wr(0x01, 0x02);
    if (!t.wait_done("STOP")) return false;
    t.clear_done();

    if (v) printf("  master read: 0x%02X, expected 0x5A\n", data);
    if (data != 0x5A) {
        printf("  FAIL read 0x%02X, expected 0x5A\n", data);
        return false;
    }
    return true;
}

// Combined command: START|WR then WR|STOP in a single CMD write each.
static bool test_i2c_combined(bool v) {
    Vlx_i2c dut;
    Top t(&dut);
    dut.rst = 1; t.idle(4); dut.rst = 0; t.idle(2);

    t.wr(0x03, 0x04);

    t.wr(0x00, 0xA0);
    t.wr(0x01, 0x01 | 0x04);          // START | WR (address)
    if (!t.wait_done("START|WR")) return false;
    t.clear_done();

    t.wr(0x00, 0x10);
    t.wr(0x01, 0x04);                 // WR (register 0x10)
    if (!t.wait_done("REG")) return false;
    t.clear_done();

    t.wr(0x00, 0x99);
    t.wr(0x01, 0x04 | 0x02);          // WR | STOP (data)
    if (!t.wait_done("WR|STOP")) return false;
    t.clear_done();

    if (v) printf("  slave mem[0x10] = 0x%02X\n", t.slave.mem[0x10]);
    if (t.slave.mem[0x10] != 0x99 || !t.slave.got_stop) {
        printf("  FAIL mem[0x10]=0x%02X got_stop=%d\n", t.slave.mem[0x10], t.slave.got_stop);
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

struct Case { const char* name; std::function<bool(bool)> fn; };

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);

    std::vector<Case> cases = {
        {"i2c_write",    test_i2c_write},
        {"i2c_read",     test_i2c_read},
        {"i2c_combined", test_i2c_combined},
    };

    int passed = 0;
    for (auto& c : cases) {
        printf("=== %s ===\n", c.name);
        if (c.fn(false)) { passed++; printf("  PASS\n"); }
        else {
            printf("  FAIL (non-verbose). Re-running with verbose=true...\n");
            c.fn(true);
            printf("\nStopped on first failure: %s\n", c.name);
            printf("Summary: %d/%zu passed\n", passed, cases.size());
            return 1;
        }
    }
    printf("\nAll %d tests passed.\n", passed);
    return 0;
}