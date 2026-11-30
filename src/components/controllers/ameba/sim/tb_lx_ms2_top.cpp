// sim/tb_lx_ms2_top.cpp - integration TB for lx_ms2_top (lx_ms2 + lx_ms2_sai)
#include "tb_audio_common.h"
#include "Vlx_ms2_top.h"
#include <cstdint>
#include <cstdio>
#include <vector>

static const double CLK_HZ = 54e6;
static const uint32_t MEMSZ = 1u << 16;

struct MemSlave {
    std::vector<uint8_t> ram;
    int wait_cycles = 1;
    int cnt = 0;
    explicit MemSlave(uint32_t sz) : ram(sz, 0) {}

    void step(Vlx_ms2_top* d) {
        if (d->dma_cyc_o) {
            if (cnt < wait_cycles) {
                cnt++;
                d->dma_ack_i = 0;
                d->dma_err_i = 0;
            } else {
                uint32_t a = d->dma_adr_o;
                if (a >= ram.size()) {
                    d->dma_ack_i = 0;
                    d->dma_err_i = 1;
                } else {
                    d->dma_ack_i = 1;
                    d->dma_err_i = 0;
                    d->dma_dat_i = ram[a];
                }
                cnt = 0;
            }
        } else {
            cnt = 0;
            d->dma_ack_i = 0;
            d->dma_err_i = 0;
        }
    }
};

static void cycle(Vlx_ms2_top* d, Clock& ck, MemSlave& mem) {
    mem.step(d);
    d->eval();
    ck.ctx->timeInc(ck.half);
    d->clk = !d->clk;
    d->eval();
    ck.ctx->timeInc(ck.half);
    d->clk = !d->clk;
    d->eval();
}

static void mmio_wr(Vlx_ms2_top* d, Clock& ck, MemSlave& mem, uint8_t adr, uint8_t dat) {
    d->cs_i = 1; d->we_i = 1; d->adr_i = adr; d->dat_i = dat;
    cycle(d, ck, mem);
    CHECK(d->ack_o, "mmio_wr(0x%02x): no ack", adr);
    d->cs_i = 0; d->we_i = 0;
    cycle(d, ck, mem);
}

static uint8_t mmio_rd(Vlx_ms2_top* d, Clock& ck, MemSlave& mem, uint8_t adr) {
    d->cs_i = 1; d->we_i = 0; d->adr_i = adr;
    cycle(d, ck, mem);
    CHECK(d->ack_o, "mmio_rd(0x%02x): no ack", adr);
    uint8_t v = d->dat_o;
    d->cs_i = 0;
    cycle(d, ck, mem);
    return v;
}

static void run_clk(Vlx_ms2_top* d, Clock& ck, MemSlave& mem, int n_clk,
                    double mclk_ratio = 24.576e6 / 54e6) {
    static double mphase = 0.0;
    for (int i = 0; i < n_clk; i++) {
        mphase += 2.0 * mclk_ratio;
        if (mphase >= 1.0) {
            mphase -= 1.0;
            d->mclk_i = !d->mclk_i;
        }
        cycle(d, ck, mem);
    }
}

// Captures one 32-bit MSB-first I2S left-slot word on DAC A lane `lane` (0..3),
// starting on the first BCLK rising edge after FS falling edge.
static uint32_t capture_dac_a(Vlx_ms2_top* d, Clock& ck, MemSlave& mem, int lane) {
    bool last_fs = d->fs_o;
    for (int i = 0; i < 8000; i++) {
        run_clk(d, ck, mem, 1);
        if (!d->fs_o && last_fs) break;
        last_fs = d->fs_o;
    }

    uint32_t word = 0;
    bool last_b = d->bclk_o;
    int bits = 0;
    int bclk_after_fs = 0;
    for (int i = 0; i < 1000 && bits < 32; i++) {
        run_clk(d, ck, mem, 1);
        if (!last_b && d->bclk_o) {
            if (bclk_after_fs == 0) {
                bclk_after_fs++;
                last_b = d->bclk_o;
                continue;
            }
            bclk_after_fs++;
            uint32_t bit = (d->dac_a_sd_o >> lane) & 1u;
            word = (word << 1) | bit;
            bits++;
        }
        last_b = d->bclk_o;
    }
    return word;
}

static void setup_ch0(Vlx_ms2_top* d, Clock& ck, MemSlave& mem) {
    mem.ram[0x10] = 0x11;
    mem.ram[0x11] = 0x22;
    mem.ram[0x12] = 0x33;
    mem.ram[0x13] = 0x44;

    // START = 0x000010, END = 0x000014, LPOS = 0x000010, STEP = 0x010000 (1.0)
    mmio_wr(d, ck, mem, 0x21, 0x10); mmio_wr(d, ck, mem, 0x22, 0x00); mmio_wr(d, ck, mem, 0x23, 0x00);
    mmio_wr(d, ck, mem, 0x24, 0x14); mmio_wr(d, ck, mem, 0x25, 0x00); mmio_wr(d, ck, mem, 0x26, 0x00);
    mmio_wr(d, ck, mem, 0x27, 0x10); mmio_wr(d, ck, mem, 0x28, 0x00); mmio_wr(d, ck, mem, 0x29, 0x00);
    mmio_wr(d, ck, mem, 0x2A, 0xFF); mmio_wr(d, ck, mem, 0x2B, 0xFF);
    mmio_wr(d, ck, mem, 0x2C, 0x00); mmio_wr(d, ck, mem, 0x2D, 0x00); mmio_wr(d, ck, mem, 0x2E, 0x01);

    // Enable MS2 (0x00) and start ch0 with loop=1 (0x20: 0x03)
    mmio_wr(d, ck, mem, 0x00, 0x01);
    mmio_wr(d, ck, mem, 0x20, 0x03);
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    auto* ctx = new VerilatedContext;
    auto* d   = new Vlx_ms2_top;
    Clock ck(ctx, CLK_HZ);
    MemSlave mem(MEMSZ);

    const int CLK_PER_SAMPLE = 54000000 / 48000; // 1125 cycles

    d->clk = 0;
    d->rst = 1;
    d->cs_i = 0; d->we_i = 0; d->adr_i = 0; d->dat_i = 0;
    d->mclk_i = 0;
    d->adc_sd_i = 0;
    d->mcu_rx_i = 0;
    d->dma_ack_i = 0; d->dma_dat_i = 0; d->dma_err_i = 0;
    d->eval();

    run_clk(d, ck, mem, 128);
    d->rst = 0;
    run_clk(d, ck, mem, 128);

    // Check reset defaults under new register map
    CHECK(mmio_rd(d, ck, mem, 0x00) == 0x00, "CTRL != 0x00 after reset");
    CHECK(mmio_rd(d, ck, mem, 0x10) == 0xFF && mmio_rd(d, ck, mem, 0x11) == 0xFF,
          "VOL_L/R != 0xFF after reset");

    // Scenario A: external connector mode (LOOPBACK=0 in top, adc_sd_i=0, mcu_rx_i=0)
    setup_ch0(d, ck, mem);
    run_clk(d, ck, mem, 2 * CLK_PER_SAMPLE);

    uint32_t w0 = capture_dac_a(d, ck, mem, 0);
    CHECK(w0 != 0, "dac_a_sd_o[0] is all zeros");
    CHECK((int16_t)d->out_l != 0 || (int16_t)d->out_r != 0,
          "out_l/r should be non-zero with active channel");

    // Scenario B: feed back DAC A lane 0 into ADC DOUT1 (adc_sd_i[0]) with EXT_ENABLE on ch0
    mmio_wr(d, ck, mem, 0x20, 0x13); // play=1 + loop=1 + EXT_ENABLE (bit 4)
    for (int s = 0; s < 32; s++) {
        for (int c = 0; c < CLK_PER_SAMPLE; c++) {
            d->adc_sd_i = (d->dac_a_sd_o & 0x1u) ? 1u : 0u;
            run_clk(d, ck, mem, 1);
        }
    }
    CHECK((int16_t)d->out_l != 0 || (int16_t)d->out_r != 0,
          "external return path produced zero output (out_l=%d out_r=%d dac_a=0x%x adc_sd=0x%x)",
          (int16_t)d->out_l, (int16_t)d->out_r, d->dac_a_sd_o, d->adc_sd_i);

    std::printf("tb_lx_ms2_top: PASS\n");
    delete d;
    delete ctx;
    return 0;
}