// sim/tb_audio_common.h - utilidades compartidas por los TB de audio (Verilator)
#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <deque>
#include <string>
#include <verilated.h>

// ---- Reloj ----
struct Clock {
    VerilatedContext* ctx;
    vluint64_t half;                 // semiperiodo en unidades de tiempo
    Clock(VerilatedContext* c, double clk_hz, double timescale_hz = 1e9)
        : ctx(c), half((vluint64_t)(timescale_hz / (2.0 * clk_hz))) {}
    void tick() {
        ctx->timeInc(half); eval();
        ctx->timeInc(half); eval();
    }
    void eval() {}                   // reemplazado por macro EVAL en cada TB
};

// ---- Modelo simple de memoria DMA (respuesta 1 ciclo) ----
struct DmaMem {
    std::vector<uint8_t> mem;
    int latency = 1;                 // ciclos hasta dma_ack
    int pend = 0;
    bool ack = false;
    uint8_t dat = 0;

    DmaMem(size_t n = 1 << 20) : mem(n, 0) {}
    void write24(uint32_t a, uint32_t v, int bytes) {
        for (int i = 0; i < bytes; i++) mem[(a + i) & (mem.size()-1)] = (v >> (8*i)) & 0xFF;
    }
    // Llamar cada ciclo antes de eval, con las señales actuales del DUT.
    void step(bool cyc, uint32_t adr) {
        ack = false;
        if (!cyc) { pend = 0; return; }
        if (pend == 0) { pend = latency; dat = mem[adr & (mem.size()-1)]; }
        if (--pend == 0) ack = true;
    }
};

// ---- SAI-like frame generator: 48 kHz con BCLK/FS ----
// Modela sólo lo necesario: FS=1 durante 32 BCLK, FS=0 durante 32 BCLK,
// un pulso frame_o al inicio de trama (flanco de FS).
struct SaiFrame {
    int bclk_per_half = 32;
    int cnt = 0;
    bool fs = false;
    bool frame_pulse = false;
    void step() {
        frame_pulse = false;
        if (++cnt >= bclk_per_half) {
            cnt = 0;
            fs = !fs;
            if (fs) frame_pulse = true;   // inicio de trama al subir FS
        }
    }
};

// ---- utilidades de aserción ----
#define CHECK(cond, ...) do { \
    if (!(cond)) { std::fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
                   std::fprintf(stderr, __VA_ARGS__); std::fprintf(stderr, "\n"); \
                   std::exit(1); } \
} while (0)

static inline int16_t sat16(int32_t v) {
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return (int16_t)v;
}