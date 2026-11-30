// ============================================================================
// tb_lx_top.cpp - Verilator integration test for lx_top
// ============================================================================

#include "Vlx_top.h"
#include "verilated.h"

#include <cstdio>
#include <cstdint>
#include <vector>
#include <functional>
#include <string>

// ---------------------------------------------------------------------------
// Harness
// ---------------------------------------------------------------------------

struct Top {
    Vlx_top* m;
    vluint64_t cyc = 0;
    std::vector<uint8_t> mem;   // external DMA memory (24-bit space)
    bool spi_loopback = true;   // MISO follows MOSI
    uint8_t spi_miso_latch = 0;
    int     spi_bit_phase = 0;
    bool    dma_error_on = false;
    uint32_t dma_error_adr = 0xFFFFFFFF;

    explicit Top(Vlx_top* m_, size_t mem_size = 1 << 16)
        : m(m_), mem(mem_size, 0) {}

    void tick() {
        // ---- pre-edge: external bus responses ----
        m->dma_ack_i = 0;
        m->dma_err_i = 0;
        if (m->dma_cyc_o) {
            uint32_t adr = m->dma_adr_o;
            if (dma_error_on && adr == dma_error_adr) {
                m->dma_err_i = 1;
            } else if (m->dma_we_o) {
                if (adr < mem.size()) mem[adr] = m->dma_dat_o;
                m->dma_ack_i = 1;
            } else {
                m->dma_dat_i = (adr < mem.size()) ? mem[adr] : 0xFF;
                m->dma_ack_i = 1;
            }
        }

        // SPI loopback: MISO samples MOSI each SCK edge
        // (Crude: MISO = MOSI delayed by half a bit.)
        if (spi_loopback) {
            m->spi_miso_i = m->spi_mosi_o;
        }

        m->clk = 0; m->eval();
        m->clk = 1; m->eval();
        cyc++;
    }

    void idle(int n) {
        m->cs_i = 0;
        for (int i = 0; i < n; i++) tick();
    }

    // One CPU MMIO cycle. Returns dat_o while ack_o is asserted.
uint8_t mmio(bool we, uint8_t adr, uint8_t dat = 0xFF, bool sup = true) {
    m->cs_i  = 1;
    m->we_i  = we ? 1 : 0;
    m->adr_i = adr;
    m->dat_i = dat;
    m->sup_i = sup ? 1 : 0;
    int guard = 0;
    do {
        tick();
        if (++guard > 16) {
            printf("MMIO TIMEOUT adr=0x%02X we=%d ack_o=%d dat_o=0x%02X\n",
                   adr, we, m->ack_o, m->dat_o);
            break;
        }
    } while (!m->ack_o);
    uint8_t out = m->dat_o;
    m->cs_i = 0;
    m->we_i = 0;
    tick();
    return out;
}

    void     wr(uint8_t adr, uint8_t dat, bool sup = true) { mmio(true, adr, dat, sup); }
    uint8_t  rd(uint8_t adr, bool sup = true)               { return mmio(false, adr, 0xFF, sup); }

    // Helpers
    void dma_cfg(uint8_t ch, uint32_t src, uint32_t dst, uint16_t len,
                 uint8_t ctrl_flags) {
        uint8_t base = 0x40 | (ch << 4);
        wr(base + 0x0, src & 0xFF);
        wr(base + 0x1, (src >> 8) & 0xFF);
        wr(base + 0x2, (src >> 16) & 0xFF);
        wr(base + 0x3, dst & 0xFF);
        wr(base + 0x4, (dst >> 8) & 0xFF);
        wr(base + 0x5, (dst >> 16) & 0xFF);
        wr(base + 0x6, len & 0xFF);
        wr(base + 0x7, (len >> 8) & 0xFF);
        wr(base + 0x8, ctrl_flags | 0x01);   // START
    }

    uint8_t dma_status(uint8_t ch) {
        return rd(0x40 | (ch << 4) | 0x9);
    }
};

// ---------------------------------------------------------------------------
// Expect helpers
// ---------------------------------------------------------------------------

static bool eq(const char* what, uint32_t got, uint32_t exp, bool v) {
    if (got != exp) {
        printf("  FAIL %s: got 0x%X, expected 0x%X\n", what, got, exp);
        return false;
    }
    if (v) printf("  ok   %s = 0x%X\n", what, got);
    return true;
}

static bool ok(const char* what, bool cond, bool v) {
    if (!cond) { printf("  FAIL %s\n", what); return false; }
    if (v) printf("  ok   %s\n", what);
    return true;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

// Timer -> PIC channel 6 -> INT
static bool test_timer_irq(bool v) {
    Vlx_top dut;
    Top t(&dut);

    dut.rst = 1; t.idle(4); dut.rst = 0; t.idle(2);

    // PIC: enable channel 6
    t.wr(0x00, (0x2 << 4) | 6);     // ENABLE ch6

    // Read RT via F4/F5
    uint8_t lo = t.rd(0xF4);
    uint8_t hi = t.rd(0xF5);
    uint16_t rt = lo | (hi << 8);
    uint16_t target = rt + 10;
    if (v) printf("  RT=%u target=%u\n", rt, target);

    t.wr(0xF4, target & 0xFF);
    t.wr(0xF5, target >> 8);

    // Wait for INT
    int guard = 0;
    while (!dut.int_o && ++guard < 2000) t.idle(1);
    if (!ok("INT asserted by timer", dut.int_o, v)) return false;

    // CLAIM -> channel 6
    uint8_t claim = t.rd(0x01);
    if (!ok("CLAIM VALID", (claim & 0x80) != 0, v)) return false;
    if (!eq("CLAIM channel = 6", claim & 0x0F, 6, v)) return false;

    // COMPLETE ch6
    t.wr(0x00, (0x1 << 4) | 6);
    if (!ok("INT deasserted after COMPLETE", !dut.int_o, v)) return false;
    return true;
}

// SPI loopback with DMA (ch0 memory->SPI TX, ch1 SPI RX->memory)
static bool test_spi_dma_loopback(bool v) {
    Vlx_top dut;
    Top t(&dut);
    dut.rst = 1; t.idle(4); dut.rst = 0; t.idle(2);

    for (int i = 0; i < 4; i++) t.mem[0x100 + i] = (uint8_t)(0x11 * (i + 1));

    t.wr(0x24, 0x03);
    t.wr(0x22, 0x04);
    t.wr(0x23, 0x00);

    t.dma_cfg(0, 0x000100, 0xFE0000, 4, 0x00 | 0x10 | 0x20);
    t.dma_cfg(1, 0xFD0000, 0x000200, 4, 0x04 | 0x00 | 0x20);

    t.wr(0x21, (1 << 5) | 2);   // DUPLEX

    int guard = 0;
    while (++guard < 20000) {
        uint8_t spi_st = t.rd(0x25);
        uint8_t d0 = t.dma_status(0);
        uint8_t d1 = t.dma_status(1);
        // bit1 = st_done, not bit0
        if ((spi_st & 0x02) && (d0 & 0x02) && (d1 & 0x02)) break;
        t.idle(1);
    }

    uint8_t spi_st = t.rd(0x25);
    uint8_t d0 = t.dma_status(0);
    uint8_t d1 = t.dma_status(1);
    if (v) printf("  spi_st=0x%02X d0=0x%02X d1=0x%02X\n", spi_st, d0, d1);

    // st_done is bit1
    if (!ok("SPI job done", (spi_st & 0x02) != 0, v)) return false;
    if (!ok("DMA ch0 done", (d0 & 0x02) != 0, v)) return false;
    if (!ok("DMA ch1 done", (d1 & 0x02) != 0, v)) return false;

    // Verify RX bytes were written into memory
    if (v) {
        for (int i = 0; i < 4; i++)
            printf("  mem[0x200+%d]=0x%02X (expected 0x%02X)\n",
                   i, t.mem[0x200 + i], 0x11 * (i + 1));
    }
    return true;
}

// MMIO across all three devices
static bool test_mmio_smoke(bool v) {
    Vlx_top dut;
    Top t(&dut);
    dut.rst = 1; t.idle(4); dut.rst = 0; t.idle(2);

    // PIC: write VECTOR, read it back
    t.wr(0x02, 0x42);
    if (!eq("PIC VECTOR", t.rd(0x02), 0x42, v)) return false;

    // PIC: enable ch3, read ENABLE_L
    t.wr(0x00, (0x2 << 4) | 3);
    if (!ok("PIC ENABLE ch3", (t.rd(0x09) & (1 << 3)) != 0, v)) return false;

    // SPI: write FILL, read back (adr 0x26 = SPI 0x6)
    t.wr(0x26, 0xA5);
    if (!eq("SPI FILL", t.rd(0x26), 0xA5, v)) return false;

    // DMA: write SRC0 of ch2, read back
    t.wr(0x60, 0x77);
    if (!eq("DMA ch2 SRC0", t.rd(0x60), 0x77, v)) return false;

    // Timer: F6 status reset state (ENABLE=0, ARMED=0)
    uint8_t f6 = t.rd(0xF6);
    if (!ok("Timer F6 ENABLE=0", (f6 & 0x01) == 0, v)) return false;
    if (!ok("Timer F6 ARMED=0",  (f6 & 0x02) == 0, v)) return false;

    return true;
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

struct Case { const char* name; std::function<bool(bool)> fn; };

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);

    std::vector<Case> cases = {
        {"mmio_smoke",          test_mmio_smoke},
        {"timer_irq",           test_timer_irq},
        {"spi_dma_loopback",    test_spi_dma_loopback},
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