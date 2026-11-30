// sim/tb_lx_ms2.cpp - isolated TB for lx_ms2 (the "sound card" core: no SAI, no top)
//
// Verilator, no SV wrapper. The TB plays the role of:
//   - CPU (register bus: cs/we/adr/dat, ack one cycle later),
//   - sample memory (8-bit DMA slave, with wait states and error),
//   - SAI (drives frame_i, and sets rx_ext_i / fx_rx_*_i),
// and compares ALL outputs against a bit-exact reference model
// (playback, loop, mixing, FX, headphones, saturation, CV, timer).
// One "frame" = one frame_i pulse; we wait for tx_upd_o to toggle (the mixer
// publishes) and then compare the outputs.
//
// On failure, the CHECK macro prints file:line plus the tag, the expected and
// actual values, and the relevant intermediate state (channel positions,
// sample, gains) so the failure is self-explanatory.
#include "tb_audio_common.h"
#include "Vlx_ms2.h"
#include <cstdint>
#include <cstring>
#include <vector>
#include <cstdio>

static const double   CLK_HZ = 54e6;
static const uint32_t MEMSZ  = 1u << 20;          // addresses >= MEMSZ -> dma_err_i

static Vlx_ms2* g_d  = nullptr;
static Clock*   g_ck = nullptr;
static std::vector<uint8_t> g_mem(MEMSZ, 0);
static int      g_dma_wait = 1, g_dma_cnt = 0;
static uint64_t g_dma_cycles = 0;                 // cycles with dma_cyc_o high
static uint64_t g_rx_pack = 0;
static bool g_verbose = false;

// ============================================================ clock, DMA, bus
static void half() {
    g_ck->ctx->timeInc(g_ck->half);
    g_d->clk = !g_d->clk;
    g_d->eval();
}

static void dma_model() {                         // combinatorial slave with wait states
    if (g_d->dma_cyc_o) {
        g_dma_cycles++;
        if (g_dma_cnt < g_dma_wait) { g_dma_cnt++; g_d->dma_ack_i = 0; g_d->dma_err_i = 0; }
        else {
            uint32_t a = g_d->dma_adr_o;
            if (a >= MEMSZ) { g_d->dma_ack_i = 0; g_d->dma_err_i = 1; }
            else            { g_d->dma_ack_i = 1; g_d->dma_err_i = 0; g_d->dma_dat_i = g_mem[a]; }
            g_dma_cnt = 0;
        }
    } else { g_dma_cnt = 0; g_d->dma_ack_i = 0; g_d->dma_err_i = 0; }
}

static void cycle() {                             // one full clk cycle
    dma_model();
    g_d->eval();
    half();                                       // rising edge
    half();                                       // falling edge
}
static void run(int n) { for (int i = 0; i < n; i++) cycle(); }

static void w8(int a, int v) {
    g_d->cs_i = 1; g_d->we_i = 1; g_d->adr_i = a; g_d->dat_i = v;
    cycle();
    CHECK(g_d->ack_o, "w8(0x%02x): no ack", a);
    g_d->cs_i = 0; g_d->we_i = 0;
    cycle();
}
static int r8(int a) {
    g_d->cs_i = 1; g_d->we_i = 0; g_d->adr_i = a;
    cycle();
    CHECK(g_d->ack_o, "r8(0x%02x): no ack", a);
    int v = g_d->dat_o;
    g_d->cs_i = 0;
    cycle();
    return v;
}

// ======================================================== reference model
struct Ch {
    bool play = false, loop = false, b16 = false, irq = false, ext = false, eof = false;
    uint32_t start = 0, end = 0, lpos = 0, step = 0x010000;
    uint64_t pos = 0;
    int16_t  smp = 0;
    int vol_l = 255, vol_r = 255, ext_gain = 255, fx_send = 0;
};
struct Model {
    Ch c[4];
    bool en = false;
    int gvol_l = 255, gvol_r = 255, fx_ret_l = 255, fx_ret_r = 255, hp_l = 255, hp_r = 255;
    int irq_ctrl = 0, irq_stat = 0, tper = 0, tcnt = 0;
    int16_t rx[4] = {0, 0, 0, 0}, fxrx_l = 0, fxrx_r = 0;
    uint16_t cv_t[8];
    uint32_t cv_y[8];
    int cv_sh = 0;
    Model() { for (int i = 0; i < 8; i++) { cv_t[i] = (i & 1) ? 0x0000 : 0xFFFF; cv_y[i] = (uint32_t)cv_t[i] << 8; } }
};
static Model m;

static int16_t fetch(const Ch& c, uint32_t idx) {
    if (c.b16) {
        uint32_t a = idx & ~1u;
        if (a + 1 >= MEMSZ) return 0;
        return (int16_t)(((uint16_t)g_mem[a + 1] << 8) | g_mem[a]);
    }
    if (idx >= MEMSZ) return 0;
    return (int16_t)((uint16_t)g_mem[idx] << 8);
}

static void model_tick() {
    if (m.tper) {
        if (m.tcnt <= 1) { m.tcnt = m.tper; if (m.irq_ctrl & 2) m.irq_stat |= 2; }
        else m.tcnt--;
    }
    if (m.en) {
        for (int n = 0; n < 4; n++) {
            Ch& c = m.c[n];
            if (!c.play) continue;
            uint64_t np = (c.pos + (c.b16 ? ((uint64_t)c.step << 1) : (uint64_t)c.step)) & 0xFFFFFFFFFFull;
            uint32_t idx = (uint32_t)(np >> 16);
            if (idx >= c.end) {
                c.eof = true;
                if (c.irq && (m.irq_ctrl & 1)) m.irq_stat |= 1;
                if (c.loop && c.lpos < c.end) {
                    np = ((uint64_t)((c.lpos + (idx - c.end)) & 0xFFFFFF) << 16) | (np & 0xFFFF);
                    c.pos = np;
                    c.smp = fetch(c, (uint32_t)(c.pos >> 16));
                } else {
                    c.pos = np;
                    c.play = false;
                    c.smp = 0;
                }
            } else {
                c.pos = np;
                c.smp = fetch(c, (uint32_t)(c.pos >> 16));
            }
        }
    }
    for (int i = 0; i < 8; i++) {                 // CV smoother
        int64_t diff = ((int64_t)m.cv_t[i] << 8) - (int64_t)m.cv_y[i];
        int64_t sft  = diff >> m.cv_sh;
        int64_t stp  = (sft == 0 && diff != 0) ? (diff < 0 ? -1 : 1) : sft;
        m.cv_y[i] = (uint32_t)((int64_t)m.cv_y[i] + stp);
    }
}

struct Out { int16_t ol, orr, hl, hr; int32_t fxl, fxr, txe[4]; };
static Out expect() {
    Out o; std::memset(&o, 0, sizeof o);
    int32_t accl = 0, accr = 0, fxl = 0, fxr = 0;
    for (int n = 0; n < 4; n++) {
        const Ch& c = m.c[n];
        int32_t src = c.ext ? m.rx[n] : c.smp;
        o.txe[n] = m.en ? (int32_t)c.smp * c.ext_gain : 0;
        int32_t pl = src * c.vol_l, pr = src * c.vol_r;
        accl += pl; accr += pr;
        fxl += (pl >> 8) * c.fx_send;
        fxr += (pr >> 8) * c.fx_send;
    }
    int32_t dry_l = (((int32_t)(int16_t)(accl >> 10)) * m.gvol_l) >> 8;
    int32_t dry_r = (((int32_t)(int16_t)(accr >> 10)) * m.gvol_r) >> 8;
    int32_t wet_l = ((int32_t)m.fxrx_l * m.fx_ret_l) >> 8;
    int32_t wet_r = ((int32_t)m.fxrx_r * m.fx_ret_r) >> 8;
    o.ol  = m.en ? sat16(dry_l + wet_l) : 0;
    o.orr = m.en ? sat16(dry_r + wet_r) : 0;
    o.hl  = (int16_t)(((int32_t)o.ol  * m.hp_l) >> 8);
    o.hr  = (int16_t)(((int32_t)o.orr * m.hp_r) >> 8);
    o.fxl = m.en ? (fxl >> 2) : 0;
    o.fxr = m.en ? (fxr >> 2) : 0;
    return o;
}

// ------------------------------------------------ bitfield helpers
static int32_t sx(uint32_t v, int bits) {
    uint32_t s = 1u << (bits - 1);
    v &= (bits == 32) ? ~0u : ((1u << bits) - 1);
    return (int32_t)((v ^ s) - s);
}
static uint32_t fld(const uint32_t* w, int k, int bits = 24) {
    uint32_t v = 0;
    for (int b = 0; b < bits; b++) { int p = bits * k + b; v |= ((w[p / 32] >> (p % 32)) & 1u) << b; }
    return v;
}

// ------------------------------------------------ verbose failure dump
static void dump_state(const char* tag) {
    std::fprintf(stderr, "  state: en=%d irq_ctrl=0x%02x irq_stat=0x%02x tper=%d tcnt=%d\n",
                 m.en, m.irq_ctrl, m.irq_stat, m.tper, m.tcnt);
    std::fprintf(stderr, "  globals: gvol_l=%d gvol_r=%d fx_ret_l=%d fx_ret_r=%d hp_l=%d hp_r=%d\n",
                 m.gvol_l, m.gvol_r, m.fx_ret_l, m.fx_ret_r, m.hp_l, m.hp_r);
    std::fprintf(stderr, "  fx_rx: l=%d r=%d\n", m.fxrx_l, m.fxrx_r);
    for (int n = 0; n < 4; n++) {
        const Ch& c = m.c[n];
        std::fprintf(stderr,
            "  ch%d: play=%d loop=%d b16=%d irq=%d ext=%d eof=%d "
            "start=0x%06x end=0x%06x lpos=0x%06x step=0x%06x pos=0x%010llx "
            "smp=%d rx=%d vol_l=%d vol_r=%d ext_gain=%d fx_send=%d\n",
            n, c.play, c.loop, c.b16, c.irq, c.ext, c.eof,
            c.start, c.end, c.lpos, c.step, (unsigned long long)c.pos,
            c.smp, m.rx[n], c.vol_l, c.vol_r, c.ext_gain, c.fx_send);
    }
    (void)tag;
}

#define CHECK_CTX(cond, tag, ...) do { \
    if (!(cond)) { \
        std::fprintf(stderr, "FAIL %s:%d [%s]: ", __FILE__, __LINE__, tag); \
        std::fprintf(stderr, __VA_ARGS__); std::fprintf(stderr, "\n"); \
        dump_state(tag); \
        std::exit(1); \
    } \
} while (0)

static void check_outputs(const char* tag) {
    if (g_verbose) {
        std::printf("[%s] out=(%d,%d) hp=(%d,%d) fx=(%d,%d)\n",
                    tag, (int16_t)g_d->out_l, (int16_t)g_d->out_r,
                    (int16_t)g_d->hp_l_o, (int16_t)g_d->hp_r_o,
                    sx(g_d->fx_l_o, 24), sx(g_d->fx_r_o, 24));
    }

    Out e = expect();
    CHECK_CTX((int16_t)g_d->out_l  == e.ol,  tag, "out_l = %d, expected %d",  (int16_t)g_d->out_l,  e.ol);
    CHECK_CTX((int16_t)g_d->out_r  == e.orr, tag, "out_r = %d, expected %d",  (int16_t)g_d->out_r,  e.orr);
    CHECK_CTX((int16_t)g_d->hp_l_o == e.hl,  tag, "hp_l  = %d, expected %d",  (int16_t)g_d->hp_l_o, e.hl);
    CHECK_CTX((int16_t)g_d->hp_r_o == e.hr,  tag, "hp_r  = %d, expected %d",  (int16_t)g_d->hp_r_o, e.hr);
    CHECK_CTX(sx(g_d->fx_l_o, 24) == e.fxl,  tag, "fx_l  = %d, expected %d",  sx(g_d->fx_l_o, 24), e.fxl);
    CHECK_CTX(sx(g_d->fx_r_o, 24) == e.fxr,  tag, "fx_r  = %d, expected %d",  sx(g_d->fx_r_o, 24), e.fxr);
    const uint32_t* tx = &g_d->tx_ext_o[0];
    const uint32_t* cv = &g_d->cv_o[0];
    for (int n = 0; n < 4; n++)
        CHECK_CTX(sx(fld(tx, n), 24) == e.txe[n], tag,
                  "tx_ext[%d] = %d, expected %d", n, sx(fld(tx, n), 24), e.txe[n]);
    for (int i = 0; i < 8; i++) {
        uint32_t ex = (m.cv_y[i] ^ 0x800000u) & 0xFFFFFFu;
        CHECK_CTX(fld(cv, i) == ex, tag,
                  "cv[%d] = 0x%06x, expected 0x%06x", i, fld(cv, i), ex);
    }
    CHECK_CTX((g_d->irq_o != 0) == (m.irq_stat != 0), tag,
              "irq_o = %d, expected %d", g_d->irq_o, m.irq_stat != 0);
}

static void check_status(const char* tag) {
    int play = 0, eof = 0;
    for (int n = 0; n < 4; n++) { play |= m.c[n].play << n; eof |= m.c[n].eof << n; }
    int st = r8(0x01);
    CHECK_CTX(st == ((play << 4) | eof), tag,
              "STATUS = 0x%02x, expected 0x%02x", st, (play << 4) | eof);
    int is = r8(0x05);
    CHECK_CTX(is == m.irq_stat, tag,
              "IRQ_STAT = 0x%02x, expected 0x%02x", is, m.irq_stat);
}

// ------------------------------------------------ frame (tick) and reset
static void next_frame() {
    int before = g_d->tx_upd_o;
    g_d->frame_i = 1; cycle(); g_d->frame_i = 0;
    int n = 0;
    while (g_d->tx_upd_o == before && n < 1200) { cycle(); n++; }
    CHECK(g_d->tx_upd_o != before, "mixer did not publish after tick (timeout)");
    model_tick();
}

static void do_reset() {
    g_d->rst = 1; g_d->cs_i = 0; g_d->frame_i = 0; run(8);
    g_d->rst = 0; run(64);                        // includes the gain-RAM init sweep
    m = Model();
    g_dma_wait = 1;
    g_rx_pack = 0; g_d->rx_ext_i = 0; g_d->fx_rx_l_i = 0; g_d->fx_rx_r_i = 0;
}

// ------------------------------------------------ model-tracked writes
static int cb(int n) { return 0x20 + 0x10 * n; }
static void wr24(int n, int off, uint32_t v) {
    w8(cb(n) + off,     v & 0xFF);
    w8(cb(n) + off + 1, (v >> 8) & 0xFF);
    w8(cb(n) + off + 2, (v >> 16) & 0xFF);
}
static void set_en(bool e)                     { w8(0x00, e ? 1 : 0); m.en = e; }
static void set_gvol(int l, int r)             { w8(0x10, l); w8(0x11, r); m.gvol_l = l; m.gvol_r = r; }
static void set_hp(int l, int r)               { w8(0x12, l); w8(0x13, r); m.hp_l = l; m.hp_r = r; }
static void set_ext_gain(int n, int v)         { w8(0x14 + n, v); m.c[n].ext_gain = v; }
static void set_fx_send(int n, int v)          { w8(0x18 + n, v); m.c[n].fx_send = v; }
static void set_fx_ret(int l, int r)           { w8(0x1C, l); w8(0x1D, r); m.fx_ret_l = l; m.fx_ret_r = r; }
static void set_vol(int n, int l, int r)       { w8(cb(n) + 0xA, l); w8(cb(n) + 0xB, r); m.c[n].vol_l = l; m.c[n].vol_r = r; }
static void set_start(int n, uint32_t v)       { wr24(n, 0x1, v); m.c[n].start = v & 0xFFFFFF; }
static void set_end(int n, uint32_t v)         { wr24(n, 0x4, v); m.c[n].end   = v & 0xFFFFFF; }
static void set_lpos(int n, uint32_t v)        { wr24(n, 0x7, v); m.c[n].lpos  = v & 0xFFFFFF; }
static void set_step(int n, uint32_t v)        { wr24(n, 0xC, v); m.c[n].step  = v & 0xFFFFFF; }
static void set_rx(int n, int16_t v) {
    m.rx[n] = v;
    g_rx_pack = (g_rx_pack & ~(0xFFFFull << (16 * n))) | ((uint64_t)(uint16_t)v << (16 * n));
    g_d->rx_ext_i = g_rx_pack;
}
static void set_fxrx(int16_t l, int16_t r) {
    m.fxrx_l = l; m.fxrx_r = r;
    g_d->fx_rx_l_i = (uint16_t)l; g_d->fx_rx_r_i = (uint16_t)r;
}
static void set_cv(int i, uint16_t v) { w8(0x60 + 2 * i, v & 0xFF); w8(0x61 + 2 * i, v >> 8); m.cv_t[i] = v; }
static void set_cv_slew(int s)        { w8(0x70, s); m.cv_sh = s & 15; }
static void ch_ctrl(int n, bool play, bool loop, bool b16, bool irq, bool ext) {
    Ch& c = m.c[n];
    w8(cb(n), (play ? 1 : 0) | (loop ? 2 : 0) | (b16 ? 4 : 0) | (irq ? 8 : 0) | (ext ? 16 : 0));
    c.loop = loop; c.b16 = b16; c.irq = irq; c.ext = ext;
    if (play && !c.play) { c.pos = (uint64_t)c.start << 16; c.eof = false; if (m.en) c.smp = fetch(c, c.start); }
    c.play = play;
    if (!play) c.smp = 0;
    run(200);                                     // first DMA read finishes before the tick
}

// ================================================================== TESTS
static void test_regs() {
    do_reset();
    CHECK(r8(0x00) == 0x00, "CTRL after reset = 0x%02x, expected 0x00", r8(0x00));
    CHECK(r8(0x10) == 0xFF && r8(0x11) == 0xFF, "global VOL_L/R after reset = 0x%02x/0x%02x, expected 0xFF/0xFF", r8(0x10), r8(0x11));
    for (int n = 0; n < 4; n++) {
        CHECK(r8(0x14 + n) == 0xFF, "EXT_GAIN%d after reset = 0x%02x, expected 0xFF", n, r8(0x14 + n));
        CHECK(r8(0x18 + n) == 0x00, "FX_SEND%d after reset = 0x%02x, expected 0x00", n, r8(0x18 + n));
        CHECK(r8(cb(n) + 0xA) == 0xFF && r8(cb(n) + 0xB) == 0xFF,
              "ch%d VOL_L/R after reset = 0x%02x/0x%02x, expected 0xFF/0xFF", n, r8(cb(n) + 0xA), r8(cb(n) + 0xB));
        CHECK(r8(cb(n) + 0xC) == 0x00 && r8(cb(n) + 0xD) == 0x00 && r8(cb(n) + 0xE) == 0x01,
              "ch%d STEP after reset = %02x %02x %02x, expected 00 00 01", n,
              r8(cb(n) + 0xC), r8(cb(n) + 0xD), r8(cb(n) + 0xE));
    }
    CHECK(r8(0x1C) == 0xFF && r8(0x1D) == 0xFF, "FX_RETURN after reset = 0x%02x/0x%02x, expected 0xFF/0xFF", r8(0x1C), r8(0x1D));
    CHECK(r8(0x12) == 0xFF && r8(0x13) == 0xFF, "HP_VOL after reset = 0x%02x/0x%02x, expected 0xFF/0xFF", r8(0x12), r8(0x13));
    CHECK(r8(0x60) == 0xFF && r8(0x61) == 0xFF && r8(0x62) == 0x00 && r8(0x63) == 0x00,
          "CV0/1 after reset = %02x %02x %02x %02x, expected FF FF 00 00",
          r8(0x60), r8(0x61), r8(0x62), r8(0x63));
    CHECK(r8(0x70) == 0x00, "CV_SLEW after reset = 0x%02x, expected 0x00", r8(0x70));
    CHECK(r8(0x06) == 0xFF, "reserved address 0x06 reads 0x%02x, expected 0xFF", r8(0x06));
    CHECK(r8(0x1E) == 0xFF, "reserved address 0x1E reads 0x%02x, expected 0xFF", r8(0x1E));

    // each gain in its own RAM slot: no aliasing
    std::vector<int> addrs = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D};
    for (int n = 0; n < 4; n++) { addrs.push_back(cb(n) + 0xA); addrs.push_back(cb(n) + 0xB); }
    for (size_t i = 0; i < addrs.size(); i++) w8(addrs[i], (int)(3 * i + 1));
    for (size_t i = 0; i < addrs.size(); i++) {
        int v = r8(addrs[i]);
        CHECK(v == (int)(3 * i + 1), "RAM alias at 0x%02x: read 0x%02x, expected 0x%02x", addrs[i], v, (int)(3 * i + 1));
    }
    // 24-bit: the high byte applies the value
    wr24(2, 0x1, 0xABCDEF); wr24(2, 0x4, 0x123456); wr24(2, 0x7, 0x0F1E2D); wr24(2, 0xC, 0x03C0FF);
    uint32_t exp24[4] = {0xABCDEF, 0x123456, 0x0F1E2D, 0x03C0FF};
    int offs[4] = {0x1, 0x4, 0x7, 0xC};
    for (int k = 0; k < 4; k++) {
        uint32_t v = r8(cb(2) + offs[k]) | (r8(cb(2) + offs[k] + 1) << 8) | (r8(cb(2) + offs[k] + 2) << 16);
        CHECK(v == exp24[k], "24-bit reg at +0x%X = 0x%06x, expected 0x%06x", offs[k], v, exp24[k]);
    }
    // CV: LO first, HI applies
    set_cv(5, 0xBEEF);
    CHECK(r8(0x6A) == 0xEF && r8(0x6B) == 0xBE, "CV5 readback = %02x %02x, expected EF BE", r8(0x6A), r8(0x6B));
    std::printf("  test_regs ok\n");
}

static void test_playback8() {
    do_reset();
    const uint8_t s[6] = {0x40, 0x20, 0xE0, 0x00, 0x7F, 0x80};
    for (int i = 0; i < 6; i++) g_mem[0x100 + i] = s[i];
    set_en(true);
    w8(0x04, 0x01); m.irq_ctrl = 1;                         // end-of-sample IRQ
    set_start(0, 0x100); set_end(0, 0x106); set_step(0, 0x010000);
    set_vol(0, 200, 100); set_ext_gain(0, 0xC0); set_fx_send(0, 0x40);
    ch_ctrl(0, true, false, false, true, false);
    int eof_frame = -1;
    for (int f = 1; f <= 9; f++) {
        next_frame();
        char tag[32]; std::snprintf(tag, sizeof tag, "playback8 f%d", f);
        check_outputs(tag);
        if (m.c[0].eof && eof_frame < 0) eof_frame = f;
    }
    CHECK(eof_frame == 6, "end-of-sample at frame %d, expected 6", eof_frame);
    check_status("playback8");
    CHECK(g_d->irq_o, "irq_o should be high after end-of-sample");
    w8(0x01, 0x01); m.c[0].eof = false;                     // clear EOF
    w8(0x05, 0x01); m.irq_stat &= ~1;                       // clear IRQ
    check_status("playback8 after clear");
    CHECK(!g_d->irq_o, "irq_o should be low after clearing");
    std::printf("  test_playback8 ok\n");
}

static void setup_multi() {
    for (int i = 0; i < 0x1000; i++) g_mem[i] = (uint8_t)((i * 37u + 11u) ^ (i >> 3));
    set_en(true);
    set_gvol(0xF0, 0xC0); set_fx_ret(0xB0, 0x60); set_hp(0x90, 0xFF);
    set_fxrx(0x1000, -0x0800);
    // ch0: 8-bit, loop, step 1.0
    set_start(0, 0x300); set_end(0, 0x30A); set_lpos(0, 0x302); set_step(0, 0x010000);
    set_vol(0, 0xFF, 0xFF); set_ext_gain(0, 0xFF); set_fx_send(0, 0x20);
    // ch1: 16-bit, loop, step 1.5 samples
    set_start(1, 0x400); set_end(1, 0x40C); set_lpos(1, 0x404); set_step(1, 0x018000);
    set_vol(1, 0x80, 0xFF); set_ext_gain(1, 0x70);
    // ch2: 8-bit, no loop, step 0.75, panned left, high FX send
    set_start(2, 0x500); set_end(2, 0x520); set_lpos(2, 0); set_step(2, 0x00C000);
    set_vol(2, 0xFF, 0x40); set_ext_gain(2, 0x80); set_fx_send(2, 0xC0);
    // ch3: external input, no DMA
    set_rx(3, 0x2000); set_vol(3, 0xA0, 0x50); set_fx_send(3, 0x80);
    ch_ctrl(3, false, false, false, false, true);
    ch_ctrl(0, true, true,  false, false, false);
    ch_ctrl(1, true, true,  true,  false, false);
    ch_ctrl(2, true, false, false, false, false);
}

static void run_multi(int frames, const char* name) {
    for (int f = 1; f <= frames; f++) {
        next_frame();
        char tag[64]; std::snprintf(tag, sizeof tag, "%s f%d", name, f);
        check_outputs(tag);
    }
}

static void test_multi() {
    do_reset();
    setup_multi();
    run_multi(50, "multi");                                 // covers loops, ch2 end, full mix
    check_status("multi");
    std::printf("  test_multi ok\n");
}

static void test_slow_dma() {
    do_reset();
    g_dma_wait = 40;                                        // 4 channels x ~42 cycles < watchdog
    setup_multi();
    g_dma_wait = 40;
    run_multi(12, "slow DMA");
    std::printf("  test_slow_dma ok\n");
}

static void test_saturation() {
    do_reset();
    set_en(true);
    set_fx_ret(0xFF, 0xFF);
    set_fxrx(32767, -32768);
    set_vol(3, 0xFF, 0x00); set_rx(3, 32767);               // L positive
    set_vol(2, 0x00, 0xFF); set_rx(2, -32768);              // R negative
    ch_ctrl(3, false, false, false, false, true);
    ch_ctrl(2, false, false, false, false, true);
    next_frame(); check_outputs("saturation");
    CHECK((int16_t)g_d->out_l == 32767,  "out_l = %d, expected +32767 (saturation)", (int16_t)g_d->out_l);
    CHECK((int16_t)g_d->out_r == -32768, "out_r = %d, expected -32768 (saturation)", (int16_t)g_d->out_r);
    std::printf("  test_saturation ok\n");
}

static void test_disabled() {
    do_reset();
    setup_multi();
    run_multi(3, "before disable");
    set_en(false);
    uint64_t c0 = g_dma_cycles;
    for (int f = 1; f <= 4; f++) { next_frame(); check_outputs("disabled"); }
    CHECK((int16_t)g_d->out_l == 0 && (int16_t)g_d->hp_l_o == 0 && g_d->fx_l_o == 0,
          "outputs not silent with MS2 disabled: out_l=%d hp_l=%d fx_l=%d",
          (int16_t)g_d->out_l, (int16_t)g_d->hp_l_o, g_d->fx_l_o);
    CHECK(g_dma_cycles == c0, "DMA active with MS2 disabled (%llu extra cycles)",
          (unsigned long long)(g_dma_cycles - c0));
    set_en(true);
    std::printf("  test_disabled ok\n");
}

static void test_cv() {
    do_reset();
    set_cv(0, 0x8000); next_frame(); check_outputs("cv mid");
    CHECK(fld(&g_d->cv_o[0], 0) == 0x000000, "CV 0x8000 -> 0x%06x, expected 0x000000 (binary offset)", fld(&g_d->cv_o[0], 0));
    set_cv(0, 0xFFFF); next_frame(); check_outputs("cv max");
    CHECK(fld(&g_d->cv_o[0], 0) == 0x7FFF00, "CV 0xFFFF -> 0x%06x, expected 0x7FFF00", fld(&g_d->cv_o[0], 0));
    set_cv(0, 0x0000); next_frame(); check_outputs("cv min");
    CHECK(fld(&g_d->cv_o[0], 0) == 0x800000, "CV 0x0000 -> 0x%06x, expected 0x800000", fld(&g_d->cv_o[0], 0));

    set_cv_slew(4); set_cv(2, 0x0000);                     // CUTOFF1 (index 2): FFFF -> 0000, smoothed
    for (int f = 1; f <= 25; f++) { next_frame(); check_outputs("cv slew"); }
    CHECK(m.cv_y[2] != (uint32_t)m.cv_t[2] << 8, "CV smoothing finished too early (cv_y[2]=0x%06x)", m.cv_y[2]);

    set_cv_slew(2); set_cv(3, 0x1234);                     // RES1 (index 3): must reach the exact target
    int f = 0;
    while (m.cv_y[3] != ((uint32_t)0x1234 << 8) && f < 300) { next_frame(); check_outputs("cv converge"); f++; }
    CHECK(m.cv_y[3] == ((uint32_t)0x1234 << 8), "CV did not converge (cv_y[3]=0x%06x, target=0x%06x)", m.cv_y[3], (uint32_t)0x1234 << 8);
    next_frame(); check_outputs("cv converge end");
    std::printf("  test_cv ok\n");
}

static void test_timer() {
    do_reset();
    w8(0x04, 0x02); m.irq_ctrl = 2;                         // timer IRQ
    w8(0x02, 5); m.tper = 5;
    w8(0x03, 0); m.tcnt = m.tper;
    CHECK(r8(0x02) == 5 && r8(0x03) == 0, "TIMER readback = %d/%d, expected 5/0", r8(0x02), r8(0x03));
    for (int f = 1; f <= 4; f++) { next_frame(); check_outputs("timer"); CHECK(!g_d->irq_o, "IRQ too early at frame %d", f); }
    next_frame(); check_outputs("timer 5");
    CHECK(g_d->irq_o, "timer did not fire at frame 5");
    CHECK(r8(0x05) == 0x02, "IRQ_STAT = 0x%02x, expected 0x02", r8(0x05));
    w8(0x05, 0x02); m.irq_stat &= ~2;
    CHECK(!g_d->irq_o, "irq_o should be low after clearing");
    for (int f = 6; f <= 10; f++) { next_frame(); check_outputs("timer 2"); }
    CHECK(g_d->irq_o, "timer did not fire again at frame 10");
    std::printf("  test_timer ok\n");
}

static void test_dma_error() {
    do_reset();
    set_en(true);
    set_start(0, 0x800000); set_end(0, 0x800010);          // out of memory -> dma_err_i
    ch_ctrl(0, true, false, false, false, false);
    for (int f = 1; f <= 5; f++) { next_frame(); check_outputs("dma error"); }
    CHECK((int16_t)g_d->out_l == 0, "DMA error should give silence (out_l=%d)", (int16_t)g_d->out_l);
    std::printf("  test_dma_error ok\n");
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    for (int i = 1; i < argc; i++)
        if (std::strcmp(argv[i], "-v") == 0) g_verbose = true;
    
    auto* ctx = new VerilatedContext;
    auto* d   = new Vlx_ms2;
    Clock ck(ctx, CLK_HZ);
    g_d = d; g_ck = &ck;

    d->clk = 0; d->rst = 1; d->cs_i = 0; d->we_i = 0; d->adr_i = 0; d->dat_i = 0;
    d->dma_dat_i = 0; d->dma_ack_i = 0; d->dma_err_i = 0;
    d->frame_i = 0; d->rx_ext_i = 0; d->fx_rx_l_i = 0; d->fx_rx_r_i = 0;
    d->eval();

    std::printf("tb_lx_ms2: starting\n");
    test_regs();
    test_playback8();
    test_multi();
    test_slow_dma();
    test_saturation();
    test_disabled();
    test_cv();
    test_timer();
    test_dma_error();

    std::printf("tb_lx_ms2: PASS\n");
    delete d; delete ctx;
    return 0;
}