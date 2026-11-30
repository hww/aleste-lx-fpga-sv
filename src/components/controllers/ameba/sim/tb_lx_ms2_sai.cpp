// sim/tb_lx_ms2_sai.cpp - TB aislado de lx_ms2_sai v2 (Verilator, sin wrapper SV)
#include "tb_audio_common.h"
#include "Vlx_ms2_sai.h"
#include <functional>
#include <cstring>
#include <cstdio>

static const double CLK_HZ  = 54e6;
static const double MCLK_HZ = 24.576e6;
static const int    NTX = 9, NRX = 3;

static Vlx_ms2_sai* g_d       = nullptr;
static Clock*       g_ck      = nullptr;
static double       g_ph      = 0.0;
static bool         g_verbose = false;
static uint64_t     g_steps   = 0;

#define VLOG(fmt, ...) do { \
    if (g_verbose) std::printf("[step %6llu] " fmt "\n", (unsigned long long)g_steps, ##__VA_ARGS__); \
} while (0)

static void step() {
    g_ck->ctx->timeInc(g_ck->half);
    g_d->clk = !g_d->clk;
    g_ph += MCLK_HZ / CLK_HZ;
    if (g_ph >= 1.0) { g_ph -= 1.0; g_d->mclk_i = !g_d->mclk_i; }
    g_d->eval();
    g_steps++;
}
static void run(int n) { for (int i = 0; i < n; i++) step(); }

static bool wait_fs(bool rising, int maxsteps = 40000) {
    bool last = g_d->fs_o;
    for (int i = 0; i < maxsteps; i++) {
        step();
        bool f = g_d->fs_o;
        if (rising ? (!last && f) : (last && !f)) {
            VLOG("wait_fs(%s) -> ok (bclk=%d)", rising ? "rising" : "falling", (int)g_d->bclk_o);
            return true;
        }
        last = f;
    }
    VLOG("wait_fs(%s) -> TIMEOUT", rising ? "rising" : "falling");
    return false;
}

// ---- patrones TX: palabra distinta para cada linea, slot y juego ----
static uint32_t pat_l(int set, int k) { return (set ? 0x0F1E2D3Cu : 0x12345678u) ^ (uint32_t)(k * 0x01010101u) ^ 0x80000000u; }
static uint32_t pat_r(int set, int k) { return (set ? 0xA5A55A5Au : 0xCAFEBABEu) ^ (uint32_t)(k * 0x10203040u); }

static void load_tx(int set) {
    VLOG("load_tx(set=%d)", set);
    for (int k = 0; k < NTX; k++) {
        g_d->tx_l_i[k] = pat_l(set, k);
        g_d->tx_r_i[k] = pat_r(set, k);
        if (g_verbose) {
            std::printf("  TX[%d]: L=0x%08x R=0x%08x\n", k, g_d->tx_l_i[k], g_d->tx_r_i[k]);
        }
    }
}

struct Frame { uint32_t l[NTX], r[NTX]; uint8_t fs[64]; };

static bool capture_frame(Frame& f, int mid_bit = -1, std::function<void()> mid = nullptr) {
    std::memset(&f, 0, sizeof f);
    if (!wait_fs(false)) return false;
    bool skip = true, lb = g_d->bclk_o;
    int bits = 0;
    for (int i = 0; i < 30000 && bits < 64; i++) {
        step();
        bool b = g_d->bclk_o;
        if (!lb && b) {
            if (skip) {
                skip = false;
                VLOG("capture_frame: skipped d=63 bit (fs=%d)", (int)g_d->fs_o);
            } else {
                for (int k = 0; k < NTX; k++) {
                    uint32_t bit = (g_d->sd_o >> k) & 1u;
                    if (bits < 32) f.l[k] = (f.l[k] << 1) | bit;
                    else           f.r[k] = (f.r[k] << 1) | bit;
                }
                f.fs[bits] = g_d->fs_o ? 1 : 0;
                if (bits == mid_bit && mid) {
                    VLOG("capture_frame: executing mid callback at bit %d", bits);
                    mid();
                }
                bits++;
            }
        }
        lb = b;
    }
    if (g_verbose && bits == 64) {
        VLOG("capture_frame: captured 64 bits:");
        for (int k = 0; k < NTX; k++) {
            std::printf("  CAP[%d]: L=0x%08x R=0x%08x\n", k, f.l[k], f.r[k]);
        }
    }
    return bits == 64;
}

static void check_frame(const Frame& f, int set, const char* what) {
    for (int k = 0; k < NTX; k++) {
        if (f.l[k] != pat_l(set, k) || f.r[k] != pat_r(set, k)) {
            std::printf("MISMATCH [%s] line %d: got L=0x%08x R=0x%08x, exp L=0x%08x R=0x%08x\n",
                        what, k, f.l[k], f.r[k], pat_l(set, k), pat_r(set, k));
        }
        CHECK(f.l[k] == pat_l(set, k), "%s: linea %d izq %08x esperado %08x", what, k, f.l[k], pat_l(set, k));
        CHECK(f.r[k] == pat_r(set, k), "%s: linea %d der %08x esperado %08x", what, k, f.r[k], pat_r(set, k));
    }
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "-v") == 0 || std::strcmp(argv[i], "--verbose") == 0) {
            g_verbose = true;
        }
    }

    Verilated::commandArgs(argc, argv);
    auto* ctx = new VerilatedContext;
    auto* d   = new Vlx_ms2_sai;
    Clock ck(ctx, CLK_HZ);
    g_d = d; g_ck = &ck;

    VLOG("=== START tb_lx_ms2_sai ===");

    // ---- reset con los dos relojes corriendo ----
    d->clk = 0; d->mclk_i = 0; d->rst = 1; d->sd_i = 0; d->tx_upd_i = 0;
    for (int k = 0; k < NTX; k++) { d->tx_l_i[k] = 0; d->tx_r_i[k] = 0; }
    d->eval();
    run(128);
    d->rst = 0;
    run(64);
    VLOG("Reset released");

    // --- 1) MCLK passthrough y BCLK = MCLK/8 ---
    VLOG("--- Test 1: MCLK passthrough & BCLK = MCLK/8 ---");
    {
        int mclk_rises = 0, last_rise_at = -1, good = 0, bad = 0;
        bool lm = d->mclk_i, lb = d->bclk_o;
        for (int i = 0; i < 6000; i++) {
            step();
            CHECK(d->mclk_o == d->mclk_i, "mclk_o no sigue a mclk_i");
            if (!lm && d->mclk_i) mclk_rises++;
            if (!lb && d->bclk_o) {
                if (last_rise_at >= 0) {
                    if (mclk_rises - last_rise_at == 8) good++;
                    else {
                        bad++;
                        VLOG("BCLK period error: %d mclk_rises", mclk_rises - last_rise_at);
                    }
                }
                last_rise_at = mclk_rises;
            }
            lm = d->mclk_i; lb = d->bclk_o;
        }
        VLOG("Test 1 result: good=%d bad=%d", good, bad);
        CHECK(good > 50 && bad == 0, "BCLK != MCLK/8 (buenos=%d malos=%d)", good, bad);
    }

    // --- 2) FS a 48 kHz y frame_o una vez por trama (1125 clk = 2250 pasos) ---
    VLOG("--- Test 2: FS 48 kHz & frame_o period ---");
    {
        int fs_rises = 0, frames = 0, last_step = -1, ok = 0;
        bool lfs = d->fs_o, lfr = d->frame_o;
        for (int i = 0; i < 16000; i++) {
            step();
            if (!lfs && d->fs_o) {
                fs_rises++;
                VLOG("FS rising #%d", fs_rises);
            }
            if (!lfr && d->frame_o) {
                frames++;
                int diff = (last_step >= 0) ? (i - last_step) : -1;
                VLOG("frame_o pulse #%d (delta_steps=%d)", frames, diff);
                if (last_step >= 0 && diff >= 2246 && diff <= 2254) ok++;
                last_step = i;
            }
            lfs = d->fs_o; lfr = d->frame_o;
        }
        VLOG("Test 2 result: fs_rises=%d frames=%d ok=%d", fs_rises, frames, ok);
        CHECK(fs_rises >= 5, "FS no oscila a 48 kHz (rises=%d)", fs_rises);
        CHECK(frames >= 5, "frame_o no se activa (pulsos=%d)", frames);
        CHECK(ok >= frames - 2, "frame_o sin periodo de 1125 clk (ok=%d de %d)", ok, frames);
    }

    // --- 3) TX: 9 lineas estereo, L y R distintos, y alineacion I2S de FS ---
    VLOG("--- Test 3: TX stereo 9 lines & I2S FS alignment ---");
    load_tx(0);
    d->tx_upd_i = !d->tx_upd_i;
    run(2000);
    Frame f;
    CHECK(capture_frame(f), "timeout capturando trama");
    check_frame(f, 0, "TX juego 0");
    for (int i = 0; i < 64; i++) {
        uint8_t exp = (i >= 31 && i <= 62) ? 1 : 0;
        if (f.fs[i] != exp) {
            VLOG("FS mismatch at bit %d: got %d exp %d", i, f.fs[i], exp);
        }
        CHECK(f.fs[i] == exp, "FS en el bit %d = %d (esperado %d)", i, f.fs[i], exp);
    }

    // --- 4) actualizacion a mitad de trama: la trama en curso no se corrompe ---
    VLOG("--- Test 4: Mid-frame TX update atomicity ---");
    {
        bool done = false;
        auto mid = [&]() {
            load_tx(1);
            d->tx_upd_i = !d->tx_upd_i;
            done = true;
        };
        CHECK(capture_frame(f, 20, mid), "timeout capturando trama (mid)");
        CHECK(done, "no se ejecuto la accion a mitad de trama");
        check_frame(f, 0, "trama en curso (datos antiguos)");
        CHECK(capture_frame(f), "timeout capturando trama siguiente");
        check_frame(f, 1, "trama siguiente (datos nuevos)");
    }

    // --- 5) RX: PCM1864 (2 lineas) y retorno del MCU (1 linea), estereo, datos en el flanco de bajada ---
    VLOG("--- Test 5: RX stereo 3 lines ---");
    {
        const uint16_t rxw[NRX][2] = {{0xBEEF, 0x1234}, {0xABCD, 0x5678}, {0x9ABC, 0xDEF0}};
        CHECK(wait_fs(false), "timeout esperando FS");
        bool lb = d->bclk_o;
        int bit = 0;
        for (int i = 0; i < 30000 && bit < 64; i++) {
            step();
            bool b = d->bclk_o;
            if (lb && !b) {
                int slot = bit / 32, pos = bit % 32;
                uint8_t v = 0;
                for (int k = 0; k < NRX; k++) {
                    uint32_t x = (pos < 16) ? ((rxw[k][slot] >> (15 - pos)) & 1u) : 0u;
                    v |= x << k;
                }
                d->sd_i = v;
                if (g_verbose && (pos == 0 || pos == 15 || pos == 16 || pos == 31)) {
                    VLOG("RX drive bit=%2d (slot=%d pos=%2d fs=%d) -> sd_i=0x%x",
                         bit, slot, pos, (int)d->fs_o, v);
                }
                bit++;
            }
            lb = b;
        }
        CHECK(bit == 64, "no se pudieron enviar los 64 bits de RX");

        // В момент bit==64 мы на спаде BCLK (d=62->63). До rx_tog (d=48) нужно ~50 BCLK (~1750 шагов),
        // а до перезаписи rx_wl в следующем кадре (d=15) ~17 BCLK (~600 шагов) — НЕТ!
        // На bit==63 (последний бит кадра, d=63) уже завершён текущий кадр, и rx_tog (d=48)
        // уже сработал 15 BCLK назад! Нужно лишь ~20 шагов для синхронизатора CDC (3 FF в clk),
        // но не больше ~500 шагов, иначе следующий кадр перезапишет rx_wl при d=15!
        VLOG("RX 64 bits driven, waiting CDC sync (200 steps)...");
        run(200);

        for (int k = 0; k < NRX; k++) {
            uint16_t gl = (uint16_t)(((uint64_t)d->rx_l_o >> (16 * k)) & 0xFFFF);
            uint16_t gr = (uint16_t)(((uint64_t)d->rx_r_o >> (16 * k)) & 0xFFFF);
            VLOG("RX[%d]: got L=0x%04x R=0x%04x | exp L=0x%04x R=0x%04x",
            k, gl, gr, rxw[k][0], rxw[k][1]);
            CHECK(gl == rxw[k][0], "rx linea %d izq=%04x esperado %04x", k, gl, rxw[k][0]);
            CHECK(gr == rxw[k][1], "rx linea %d der=%04x esperado %04x", k, gr, rxw[k][1]);
        }
}
std::printf("tb_lx_ms2_sai: PASS\n");
delete d; delete ctx;
return 0;
}

