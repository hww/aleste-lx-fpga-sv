#include "Valex_spi.h"
#include "verilated.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {

constexpr uint8_t REG_DATA   = 0x0;
constexpr uint8_t REG_CMD    = 0x1;
constexpr uint8_t REG_LEN_L  = 0x2;
constexpr uint8_t REG_LEN_H  = 0x3;
constexpr uint8_t REG_CTRL   = 0x4;
constexpr uint8_t REG_STATUS = 0x5;
constexpr uint8_t REG_FILL   = 0x6;

constexpr uint8_t MODE_TX_ONLY = 0x0;
constexpr uint8_t MODE_RX_ONLY = 0x1;

constexpr uint8_t CMD_FIRST     = (1u << 2);
constexpr uint8_t CMD_LAST      = (1u << 3);
constexpr uint8_t CMD_WAIT_DREQ = (1u << 4);
constexpr uint8_t CMD_START     = (1u << 5);

constexpr uint8_t STAT_BUSY  = (1u << 0);
constexpr uint8_t STAT_DONE  = (1u << 1);
constexpr uint8_t STAT_STALL = (1u << 2);
constexpr uint8_t STAT_CSA   = (1u << 4);

class SpiHarness {
public:
    explicit SpiHarness(VerilatedContext* ctx)
        : ctx_(ctx), dut_(new Valex_spi(ctx_)) {
        dut_->clk = 0;
        dut_->rst = 1;
        dut_->cs_i = 0;
        dut_->we_i = 0;
        dut_->adr_i = 0;
        dut_->dat_i = 0;
        dut_->spi_miso_i = 0;
        dut_->gpio0_dreq_n_i = 1;
        dut_->dma_tx_ack_i = 0;
        dut_->dma_tx_dat_i = 0;
        dut_->dma_rx_ack_i = 0;
        dut_->dma_rx_idle_i = 1;

        for (int i = 0; i < 4; ++i) {
            tick();
        }
        dut_->rst = 0;
        for (int i = 0; i < 2; ++i) {
            tick();
        }
    }

    ~SpiHarness() {
        dut_->final();
        delete dut_;
    }

   void tick(int cycles = 1) {
        for (int i = 0; i < cycles; ++i) {
            dut_->clk = 0;
            dut_->eval();
            ctx_->timeInc(5);

            // Handle DMA RX drain if requested
            if (auto_rx_drain_ && dut_->dma_rx_req_o) {
                dut_->dma_rx_ack_i = 1;
                rx_captured_.push_back(static_cast<uint8_t>(dut_->dma_rx_dat_o));
            } else {
                dut_->dma_rx_ack_i = 0;
            }

            dut_->clk = 1;
            dut_->eval();
            ctx_->timeInc(5);

            // When CS_N just went low, put MSB (bit 7) of first byte on MISO
            if (!dut_->spi_cs_n_o && prev_cs_n_) {
                load_next_slave_byte();
            } else if (!dut_->spi_sck_o && prev_sck_) {
                // Falling edge of SCK (Mode 0): advance to next MISO bit
                miso_bit_idx_++;
                if (miso_bit_idx_ >= 8) {
                    load_next_slave_byte();
                } else {
                    dut_->spi_miso_i = static_cast<uint8_t>((slave_byte_ >> (7 - miso_bit_idx_)) & 1u);
                }
            }

            // Capture MOSI on rising SCK (Mode 0)
            if (dut_->spi_sck_o && !prev_sck_) {
                mosi_shift_ = static_cast<uint8_t>((mosi_shift_ << 1) | (dut_->spi_mosi_o & 1u));
                mosi_bits_++;
                if (mosi_bits_ == 8) {
                    mosi_captured_.push_back(mosi_shift_);
                    mosi_bits_ = 0;
                    mosi_shift_ = 0;
                }
            }

            prev_sck_ = dut_->spi_sck_o;
            prev_cs_n_ = dut_->spi_cs_n_o;
        }
    }

    void mmio_write(uint8_t reg, uint8_t val) {
        dut_->cs_i = 1;
        dut_->we_i = 1;
        dut_->adr_i = reg;
        dut_->dat_i = val;
        int guard = 0;
        while (!dut_->ack_o) {
            tick();
            assert(++guard < 20 && "MMIO write ack timeout");
        }
        tick(); // complete ack cycle
        dut_->cs_i = 0;
        dut_->we_i = 0;
        tick();
    }

    uint8_t mmio_read(uint8_t reg) {
        dut_->cs_i = 1;
        dut_->we_i = 0;
        dut_->adr_i = reg;
        int guard = 0;
        while (!dut_->ack_o) {
            tick();
            assert(++guard < 20 && "MMIO read ack timeout");
        }
        uint8_t val = static_cast<uint8_t>(dut_->dat_o);
        tick();
        dut_->cs_i = 0;
        tick();
        return val;
    }

    void push_tx_byte(uint8_t b) {
        mmio_write(REG_DATA, b);
    }


void load_next_slave_byte() {
        if (!slave_queue_.empty()) {
            slave_byte_ = slave_queue_.front();
            slave_queue_.erase(slave_queue_.begin());
        } else {
            slave_byte_ = 0x00;
        }
        miso_bit_idx_ = 0;
        dut_->spi_miso_i = static_cast<uint8_t>((slave_byte_ >> 7) & 1u);
    }

    void queue_slave_rx(uint8_t b) {
        slave_queue_.push_back(b);
    }

    void reset_slave_rx() {
        slave_queue_.clear();
        slave_byte_ = 0x00;
        miso_bit_idx_ = 0;
        dut_->spi_miso_i = 0;
    }

    void set_auto_rx_drain(bool enable) {
        auto_rx_drain_ = enable;
    }

    void clear_captures() {
        mosi_captured_.clear();
        rx_captured_.clear();
    }

    const std::vector<uint8_t>& mosi_bytes() const { return mosi_captured_; }
    const std::vector<uint8_t>& rx_bytes() const { return rx_captured_; }
    Valex_spi* raw() { return dut_; }

private:
    VerilatedContext* ctx_;
    Valex_spi* dut_;
    bool prev_sck_ = false;
    bool prev_cs_n_ = true;    
    uint8_t mosi_shift_ = 0;
    int mosi_bits_ = 0;
    uint8_t slave_byte_ = 0x00;
    int miso_bit_idx_ = 0;
    bool auto_rx_drain_ = true;
    std::vector<uint8_t> mosi_captured_;
    std::vector<uint8_t> rx_captured_;
    std::vector<uint8_t> slave_queue_;
};

void test_tx_only_packet(SpiHarness& tb) {
    std::printf("[TEST] TX_ONLY packet (2 bytes, FIRST + LAST)...\n");
    tb.clear_captures();

    // EN=1, DIV=1 (fast divider for simulation), CPOL=0, CPHA=0
    tb.mmio_write(REG_CTRL, 0x03);
    tb.mmio_write(REG_LEN_L, 0x02);
    tb.mmio_write(REG_LEN_H, 0x00);

    tb.push_tx_byte(0xA5);
    tb.push_tx_byte(0x5A);

    tb.mmio_write(REG_CMD, MODE_TX_ONLY | CMD_FIRST | CMD_LAST | CMD_START);

    int guard = 0;
    while (!(tb.mmio_read(REG_STATUS) & STAT_DONE)) {
        tb.tick(4);
        assert(++guard < 500 && "TX_ONLY timeout");
    }

    assert((tb.mmio_read(REG_STATUS) & STAT_CSA) == 0 && "CS_N should be released after LAST");
    assert(tb.mosi_bytes().size() == 2);
    assert(tb.mosi_bytes()[0] == 0xA5);
    assert(tb.mosi_bytes()[1] == 0x5A);

    // Clear DONE (W1C)
    tb.mmio_write(REG_STATUS, STAT_DONE);
    assert((tb.mmio_read(REG_STATUS) & STAT_DONE) == 0);
}

void test_rx_only_dma_drain(SpiHarness& tb) {
    std::printf("[TEST] RX_ONLY with DMA RX drain...\n");
    tb.clear_captures();
    tb.reset_slave_rx();
    tb.set_auto_rx_drain(true);

    tb.queue_slave_rx(0x11);
    tb.queue_slave_rx(0x22);
    tb.queue_slave_rx(0x33);

    tb.mmio_write(REG_FILL, 0xFF);
    tb.mmio_write(REG_LEN_L, 0x03);
    tb.mmio_write(REG_LEN_H, 0x00);
    tb.mmio_write(REG_CMD, MODE_RX_ONLY | CMD_FIRST | CMD_LAST | CMD_START);

    int guard = 0;
    while (!(tb.mmio_read(REG_STATUS) & STAT_DONE)) {
        tb.tick(4);
        assert(++guard < 600 && "RX_ONLY timeout");
    }

    std::printf("Captured RX (%zu): ", tb.rx_bytes().size());
    for (uint8_t b : tb.rx_bytes()) {
        std::printf("0x%02X ", b);
    }
    std::printf("\n");

    assert(tb.rx_bytes().size() == 3);
    assert(tb.rx_bytes()[0] == 0x11);
    assert(tb.rx_bytes()[1] == 0x22);
    assert(tb.rx_bytes()[2] == 0x33);
    assert(tb.mosi_bytes().size() == 3);
    assert(tb.mosi_bytes()[0] == 0xFF);

    tb.mmio_write(REG_STATUS, STAT_DONE);
}

void test_stall_and_resume(SpiHarness& tb) {
    std::printf("[TEST] STALL on empty TX FIFO and resume on push...\n");
    tb.clear_captures();

    // Queue 1 byte only, request 2 bytes -> should stall after byte 1
    tb.push_tx_byte(0x7E);
    tb.mmio_write(REG_LEN_L, 0x02);
    tb.mmio_write(REG_LEN_H, 0x00);
    tb.mmio_write(REG_CMD, MODE_TX_ONLY | CMD_FIRST | CMD_LAST | CMD_START);

    int guard = 0;
    while (!(tb.mmio_read(REG_STATUS) & STAT_STALL)) {
        tb.tick(4);
        assert(++guard < 400 && "Expected STALL");
    }
    assert(tb.mosi_bytes().size() == 1);
    assert(tb.mosi_bytes()[0] == 0x7E);

    // Clear STALL and supply second byte
    tb.mmio_write(REG_STATUS, STAT_STALL);
    tb.push_tx_byte(0xE7);

    guard = 0;
    while (!(tb.mmio_read(REG_STATUS) & STAT_DONE)) {
        tb.tick(4);
        assert(++guard < 500 && "Expected completion after STALL resume");
    }
    assert(tb.mosi_bytes().size() == 2);
    assert(tb.mosi_bytes()[1] == 0xE7);

    tb.mmio_write(REG_STATUS, STAT_DONE);
}

void test_wait_dreq(SpiHarness& tb) {
    std::printf("[TEST] WAIT_DREQ holds start until gpio0_dreq_n_i == 0...\n");
    tb.clear_captures();
    tb.raw()->gpio0_dreq_n_i = 1;

    tb.push_tx_byte(0x99);
    tb.mmio_write(REG_LEN_L, 0x01);
    tb.mmio_write(REG_LEN_H, 0x00);
    tb.mmio_write(REG_CMD, MODE_TX_ONLY | CMD_FIRST | CMD_LAST | CMD_WAIT_DREQ | CMD_START);

    tb.tick(40);
    assert(tb.mosi_bytes().empty() && "Should not shift while DREQ_N is high");
    assert((tb.mmio_read(REG_STATUS) & STAT_BUSY) != 0);

    // Assert DREQ_N (active low)
    tb.raw()->gpio0_dreq_n_i = 0;

    int guard = 0;
    while (!(tb.mmio_read(REG_STATUS) & STAT_DONE)) {
        tb.tick(4);
        assert(++guard < 400 && "WAIT_DREQ transfer timeout");
    }
    assert(tb.mosi_bytes().size() == 1);
    assert(tb.mosi_bytes()[0] == 0x99);

    tb.mmio_write(REG_STATUS, STAT_DONE);
}

} // namespace

int main(int argc, char** argv) {
    VerilatedContext ctx;
    ctx.commandArgs(argc, argv);

    SpiHarness tb(&ctx);
    test_tx_only_packet(tb);
    test_rx_only_dma_drain(tb);
    test_stall_and_resume(tb);
    test_wait_dreq(tb);

    std::printf("ALL TESTS PASSED\n");
    return 0;
}