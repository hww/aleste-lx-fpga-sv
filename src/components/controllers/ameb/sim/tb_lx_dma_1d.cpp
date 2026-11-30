#include "Vlx_dma_1d.h"
#include "verilated.h"
#include "Vlx_dma_1d___024root.h"
#include "verilated.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {

constexpr uint8_t REG_SRC_0  = 0x0;
constexpr uint8_t REG_SRC_1  = 0x1;
constexpr uint8_t REG_SRC_2  = 0x2;
constexpr uint8_t REG_DST_0  = 0x3;
constexpr uint8_t REG_DST_1  = 0x4;
constexpr uint8_t REG_DST_2  = 0x5;
constexpr uint8_t REG_LEN_L  = 0x6;
constexpr uint8_t REG_LEN_H  = 0x7;
constexpr uint8_t REG_CTRL   = 0x8;
constexpr uint8_t REG_STATUS = 0x9;

constexpr uint8_t CTRL_START     = (1u << 0);
constexpr uint8_t SRC_INC      = (0u << 1);
constexpr uint8_t SRC_DEC      = (1u << 1);
constexpr uint8_t SRC_FIXED    = (2u << 1);
constexpr uint8_t DST_INC      = (0u << 3);
constexpr uint8_t DST_DEC      = (1u << 3);
constexpr uint8_t DST_FIXED    = (2u << 3);
constexpr uint8_t TRIG_DRQ     = (1u << 5);
constexpr uint8_t AUTO_RELOAD  = (1u << 6);
constexpr uint8_t IRQ_EN       = (1u << 7);

constexpr uint8_t STAT_BUSY = (1u << 0);
constexpr uint8_t STAT_DONE = (1u << 1);
constexpr uint8_t STAT_ERR  = (1u << 2);

class DmaHarness {
public:
    explicit DmaHarness(size_t mem_bytes = 65536)
        : ctx_(new VerilatedContext),
          dut_(new Vlx_dma_1d(ctx_)),
          mem_(mem_bytes, 0x00) {
        dut_->clk = 0;
        dut_->rst = 1;
        dut_->cs_i = 0;
        dut_->we_i = 0;
        dut_->adr_i = 0;
        dut_->dat_i = 0;
        dut_->dma_dat_i = 0;
        dut_->dma_ack_i = 0;
        dut_->dma_err_i = 0;
        dut_->drq_i = 0;
        tick(4);
        dut_->rst = 0;
        tick(2);
    }

    ~DmaHarness() {
        dut_->final();
        delete dut_;
        delete ctx_;
    }

    void tick(int cycles = 1) {
        for (int i = 0; i < cycles; ++i) {
            // Clear previous cycle bus handshake before evaluating combinational outputs
            dut_->dma_ack_i = 0;
            dut_->dma_err_i = 0;

            dut_->clk = 0;
            dut_->eval();
            ctx_->timeInc(5);

            if (dut_->dma_cyc_o) {
                uint32_t adr = static_cast<uint32_t>(dut_->dma_adr_o);
                std::printf("[DMA_BUS] we=%d adr=0x%06X dat_o=0x%02X err_match=%d\n",
                            dut_->dma_we_o, adr, dut_->dma_dat_o,
                            (error_on_adr_ && adr == error_adr_) ? 1 : 0);
                if (error_on_adr_ && adr == error_adr_) {
                    dut_->dma_err_i = 1;
                } else if (dut_->dma_we_o) {
                    if (adr < mem_.size()) {
                        mem_[adr] = static_cast<uint8_t>(dut_->dma_dat_o);
                    }
                    dut_->dma_ack_i = 1;
                } else {
                    dut_->dma_dat_i = (adr < mem_.size()) ? mem_[adr] : 0xFF;
                    dut_->dma_ack_i = 1;
                }
            }

            // Re-evaluate with bus response applied before posedge clk
            dut_->eval();

            dut_->clk = 1;
            dut_->eval();
            ctx_->timeInc(5);

            if (dut_->dack_o != 0) {
                dack_history_.push_back(static_cast<uint8_t>(dut_->dack_o));
            }
        }
    }

    void mmio_write(uint8_t ch, uint8_t reg, uint8_t val) {
        dut_->adr_i = static_cast<uint8_t>(((ch & 0x3u) << 4) | (reg & 0xFu));
        dut_->dat_i = val;
        dut_->we_i = 1;
        dut_->cs_i = 1;
        while (!dut_->ack_o) {
            tick(1);
        }
        dut_->cs_i = 0;
        dut_->we_i = 0;
        tick(1);
    }

    uint8_t mmio_read(uint8_t ch, uint8_t reg) {
        dut_->adr_i = static_cast<uint8_t>(((ch & 0x3u) << 4) | (reg & 0xFu));
        dut_->we_i = 0;
        dut_->cs_i = 1;
        while (!dut_->ack_o) {
            tick(1);
        }
        uint8_t v = static_cast<uint8_t>(dut_->dat_o);
        dut_->cs_i = 0;
        tick(1);
        return v;
    }

    void set_drq(uint8_t mask) { dut_->drq_i = mask; }

    void set_error_adr(bool enable, uint32_t adr = 0) {
        error_on_adr_ = enable;
        error_adr_ = adr;
    }

    void clear_dack_history() { dack_history_.clear(); }
    const std::vector<uint8_t>& dack_history() const { return dack_history_; }

    uint8_t rd_mem(uint32_t adr) const { return mem_.at(adr); }
    void wr_mem(uint32_t adr, uint8_t val) { mem_.at(adr) = val; }

    void cfg_ch(uint8_t ch, uint32_t src, uint32_t dst, uint16_t len, uint8_t ctrl_no_start) {
        mmio_write(ch, REG_SRC_0, static_cast<uint8_t>(src & 0xFFu));
        mmio_write(ch, REG_SRC_1, static_cast<uint8_t>((src >> 8) & 0xFFu));
        mmio_write(ch, REG_SRC_2, static_cast<uint8_t>((src >> 16) & 0xFFu));
        mmio_write(ch, REG_DST_0, static_cast<uint8_t>(dst & 0xFFu));
        mmio_write(ch, REG_DST_1, static_cast<uint8_t>((dst >> 8) & 0xFFu));
        mmio_write(ch, REG_DST_2, static_cast<uint8_t>((dst >> 16) & 0xFFu));
        mmio_write(ch, REG_LEN_L, static_cast<uint8_t>(len & 0xFFu));
        mmio_write(ch, REG_LEN_H, static_cast<uint8_t>((len >> 8) & 0xFFu));
        mmio_write(ch, REG_CTRL, static_cast<uint8_t>(ctrl_no_start | CTRL_START));
    }
    // Внутри класса DmaHarness (в public):
    void dump_debug_state() const {
        auto* r = dut_->rootp;
        std::printf("DBG: st=%d cur_ch=%d has_req=%d busy=0x%X err=0x%X cyc=%d adr=0x%06X\n",
                    static_cast<int>(r->lx_dma_1d__DOT__st),
                    static_cast<int>(r->lx_dma_1d__DOT__cur_ch),
                    static_cast<int>(r->lx_dma_1d__DOT__has_req),
                    static_cast<unsigned>(r->lx_dma_1d__DOT__ch_busy),
                    static_cast<unsigned>(r->lx_dma_1d__DOT__ch_err),
                    static_cast<int>(dut_->dma_cyc_o),
                    static_cast<unsigned>(dut_->dma_adr_o));
    }
private:
    VerilatedContext* ctx_;
    Vlx_dma_1d* dut_;
    std::vector<uint8_t> mem_;
    std::vector<uint8_t> dack_history_;
    bool error_on_adr_ = false;
    uint32_t error_adr_ = 0;
};

void test_mem_to_mem_inc(DmaHarness& tb) {
    std::printf("[TEST] Ch0 MEM->MEM INC + IRQ...\n");
    for (uint32_t i = 0; i < 6; ++i) {
        tb.wr_mem(0x0100 + i, static_cast<uint8_t>(0xA0 + i));
        tb.wr_mem(0x0200 + i, 0x00);
    }

    tb.cfg_ch(0, 0x0100, 0x0200, 6, SRC_INC | DST_INC | IRQ_EN);

    int guard = 0;
    while (!(tb.mmio_read(0, REG_STATUS) & STAT_DONE)) {
        tb.tick(2);
        assert(++guard < 300 && "MEM->MEM timeout");
    }

    for (uint32_t i = 0; i < 6; ++i) {
        assert(tb.rd_mem(0x0200 + i) == static_cast<uint8_t>(0xA0 + i));
    }
    tb.mmio_write(0, REG_STATUS, STAT_DONE);
    assert((tb.mmio_read(0, REG_STATUS) & STAT_DONE) == 0);
}

void test_drq_paced_fixed_dst(DmaHarness& tb) {
    std::printf("[TEST] Ch1 DRQ-paced SRC_INC -> DST_FIXED + DACK...\n");
    tb.clear_dack_history();
    tb.set_drq(0x00);
    tb.wr_mem(0x0300, 0x10);
    tb.wr_mem(0x0301, 0x20);
    tb.wr_mem(0x0302, 0x30);
    tb.wr_mem(0x0400, 0x00);

    tb.cfg_ch(1, 0x0300, 0x0400, 3, SRC_INC | DST_FIXED | TRIG_DRQ);

    // Must not move while DRQ=0
    tb.tick(20);
    assert(tb.rd_mem(0x0400) == 0x00);

    // Allow transfer until 2nd byte (0x20) is written, then drop DRQ
    tb.set_drq(1u << 1);
    int guard = 0;
    while (tb.rd_mem(0x0400) != 0x20) {
        tb.tick(1);
        if (++guard >= 100) {
            std::printf("WAIT 0x20 timeout: dst[0x0400]=0x%02X status=0x%02X\n",
                        tb.rd_mem(0x0400),
                        tb.mmio_read(1, REG_STATUS));
            assert(false && "DRQ wait 0x20 timeout");
        }
    }
    tb.set_drq(0x00);
    tb.tick(15);
    assert(tb.rd_mem(0x0400) == 0x20);
    assert((tb.mmio_read(1, REG_STATUS) & STAT_DONE) == 0);

    // Release 3rd byte and wait for completion
    tb.set_drq(1u << 1);
    guard = 0;
    while (!(tb.mmio_read(1, REG_STATUS) & STAT_DONE)) {
        tb.tick(2);
        assert(++guard < 200 && "DRQ final timeout");
    }
    tb.set_drq(0x00);
    assert(tb.rd_mem(0x0400) == 0x30);
    tb.mmio_write(1, REG_STATUS, STAT_DONE);
}

void test_bus_error(DmaHarness& tb) {
    std::printf("[TEST] Ch2 Bus error handling...\n");
    tb.wr_mem(0x0500, 0x55);
    tb.wr_mem(0x0600, 0x00);
    tb.wr_mem(0x0601, 0x00);
    tb.set_error_adr(true, 0x0601);

    tb.cfg_ch(2, 0x0500, 0x0600, 3, SRC_FIXED | DST_INC);

    int guard = 0;
    while (!(tb.mmio_read(2, REG_STATUS) & STAT_ERR)) {
        tb.tick(2);
        if (++guard >= 200) {
            std::printf("ERR timeout: status=0x%02X mem[0x0600]=0x%02X mem[0x0601]=0x%02X\n",
                        tb.mmio_read(2, REG_STATUS),
                        tb.rd_mem(0x0600),
                        tb.rd_mem(0x0601));
            tb.dump_debug_state();
            assert(false && "Bus error timeout");
        }
    }
    uint8_t st = tb.mmio_read(2, REG_STATUS);
    assert((st & STAT_ERR) != 0);
    assert((st & STAT_BUSY) == 0);
    assert(tb.rd_mem(0x0600) == 0x55);

    tb.set_error_adr(false);
    tb.mmio_write(2, REG_STATUS, STAT_ERR);
    assert((tb.mmio_read(2, REG_STATUS) & STAT_ERR) == 0);
}

} // namespace

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    DmaHarness tb;

    test_mem_to_mem_inc(tb);
    test_drq_paced_fixed_dst(tb);
    test_bus_error(tb);

    std::printf("ALL DMA TESTS PASSED\n");
    return 0;
}