// ============================================================================
// tb_lx_sys.cpp - Verilator test for lx_sys (PIC + Timer)
//
// Каждый тест: bool test_xxx(bool verbose)
// main: прогоняет все тесты; при провале перезапускает его с verbose=true
//       и останавливается.
// ============================================================================

#include "Vlx_sys.h"
#include "verilated.h"

#include <cstdio>
#include <cstdint>
#include <functional>
#include <vector>
#include <string>

// ---------------------------------------------------------------------------
// DUT wrapper: тактирование, сброс, шинные операции
// ---------------------------------------------------------------------------

struct Dut {
    Vlx_sys* m;
    vluint64_t cyc = 0;

    explicit Dut(Vlx_sys* m_) : m(m_) {}

    void tick() {
        m->clk = 0; m->eval();
        m->clk = 1; m->eval();
        cyc++;
    }

    // Один такт с активным cs_i и заданными we/adr/dat.
    // Возвращает dat_o на такте, где ack_o=1 (модуль гарантирует,
    // что dat_o стабилен во время ack_o).
    uint8_t bus_cycle(bool we, uint8_t adr, uint8_t dat = 0xFF,
                      bool sup = true, bool verbose = false,
                      const char* tag = "") {
        // такт 0: cs_i активен, bus_taken=0 -> строба нет
        m->cs_i  = 1;
        m->we_i  = we ? 1 : 0;
        m->adr_i = adr;
        m->dat_i = dat;
        m->sup_i = sup ? 1 : 0;
        tick();

        // такт 1: bus_taken=1, ack_q=1 -> мост забирает данные
        uint8_t out = m->dat_o;
        if (verbose)
            printf("    [%s] %s adr=%02X dat=%02X -> %02X ack=%d\n",
                   tag, we ? "WR" : "RD", adr, dat, out, m->ack_o);
        tick();

        // такт 2: cs_i снят, автомат готов к следующему циклу
        m->cs_i = 0;
        tick();

        return out;
    }

    void write(uint8_t adr, uint8_t dat, bool sup = true,
               bool verbose = false, const char* tag = "") {
        bus_cycle(true, adr, dat, sup, verbose, tag);
    }

    uint8_t read(uint8_t adr, bool sup = true,
                 bool verbose = false, const char* tag = "") {
        return bus_cycle(false, adr, 0xFF, sup, verbose, tag);
    }

    // Прокрутить N тактов без шинных операций
    void idle(int n) {
        m->cs_i = 0;
        for (int i = 0; i < n; i++) tick();
    }

    // Прокрутить N микросекунд (используется для RT / таймаутов).
    // CLK_HZ по умолчанию 54 MHz (см. параметр в RTL), но мы гоняем
    // ровно один us_tick за US_DIV тактов — считаем такты, а не время.
    void run_us(int us, int us_div) {
        m->cs_i = 0;
        for (long i = 0; i < (long)us * us_div; i++) tick();
    }
};

// Помощники
// ---------------------------------------------------------------------------

static const int US_DIV = 54;  // CLK_HZ=54_000_000 / 1_000_000

// В начале файла, после Dut
static constexpr uint8_t PIC_CMD(uint8_t op, uint8_t ch) {
    return (uint8_t)((op << 4) | (ch & 0x0F));
}
static constexpr uint8_t PIC_PRIO(uint8_t pr, uint8_t ch) {
    return (uint8_t)(0x80 | ((pr & 0x07) << 4) | (ch & 0x0F));
}

static bool expect_eq(const char* what, uint32_t got, uint32_t exp,
                      bool verbose) {
    if (got != exp) {
        printf("  FAIL %s: got 0x%X, expected 0x%X\n", what, got, exp);
        return false;
    }
    if (verbose) printf("  ok   %s = 0x%X\n", what, got);
    return true;
}

static bool expect_true(const char* what, bool cond, bool verbose) {
    if (!cond) {
        printf("  FAIL %s\n", what);
        return false;
    }
    if (verbose) printf("  ok   %s\n", what);
    return true;
}

// ---------------------------------------------------------------------------
// Тесты
// ---------------------------------------------------------------------------

// --- Таймер: RT идёт, F4/F5 дают согласованный снимок -----------------------
static bool test_timer_rt_snapshot(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    // reset
    d.m->rst = 1;
    d.idle(4);
    d.m->rst = 0;
    d.idle(2);

    // Подождать ~100 us, чтобы RT был не нулевой
    d.run_us(100, US_DIV);

    // Читаем F4 (снимок), затем F5 (старший байт снимка)
    uint8_t lo = d.read(0xF4, true, verbose, "F4");
    uint8_t hi = d.read(0xF5, true, verbose, "F5");
    uint16_t rt_snap = (uint16_t)lo | ((uint16_t)hi << 8);

    if (verbose) printf("  RT snapshot = %u us\n", rt_snap);
    if (!expect_true("RT snapshot in [90..110] us",
                     rt_snap >= 90 && rt_snap <= 110, verbose))
        return false;

    // Повторное чтение F4/F5 без задержки — снимок должен быть согласован
    lo = d.read(0xF4, true, verbose, "F4b");
    hi = d.read(0xF5, true, verbose, "F5b");
    uint16_t rt_snap2 = (uint16_t)lo | ((uint16_t)hi << 8);
    // допускаем +0..+1 (два цикла подряд)
    if (!expect_true("F4/F5 second snapshot within 1 us of first",
                     rt_snap2 == rt_snap || rt_snap2 == (uint16_t)(rt_snap + 1),
                     verbose))
        return false;
    return true;
}

// --- Таймер: WINDOW таймаут ------------------------------------------------
static bool test_timer_window_timeout(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);

    // Чтение F4 окно НЕ открывает (у каждого режима свой снимок)
    d.read(0xF4, true, verbose, "F4-read");
    if (!expect_true("F4 read does not open WINDOW", !dut.int_block_o, verbose))
        return false;

    // Окно открывает запись F4 (супервизор)
    d.write(0xF4, 0x00, true, verbose, "F4-open");
    if (!expect_true("WINDOW set after F4 write", dut.int_block_o, verbose))
        return false;

    // Ждём > 32 us — окно должно само закрыться
    d.run_us(40, US_DIV);
    if (!expect_true("WINDOW auto-cleared after timeout",
                     !dut.int_block_o, verbose))
        return false;

    // Нормальная последовательность F4->F5 снимает окно раньше таймаута
    d.write(0xF4, 0x00, true, verbose, "F4");
    d.write(0xF5, 0x80, true, verbose, "F5");
    if (!expect_true("WINDOW cleared by F5 before timeout",
                     !dut.int_block_o, verbose))
        return false;

    // NMI никогда не блокируется окном
    d.write(0xF4, 0x00, true, verbose, "F4-nmi");
    if (!expect_true("NMI never blocked by WINDOW",
                     !dut.nmi_block_o, verbose))
        return false;
    return true;
}

// --- Таймер: commit COMPARE и генерация IRQ --------------------------------
static bool test_timer_compare_and_irq(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);

    // Включим канал 6 (таймер) в PIC
    d.write(0x00, PIC_CMD(0x2, 6), true, verbose, "PIC EN ch6");
    // Разрешим все внешние линии (на всякий случай)
    // (в PIC нет глобального enable, только по каналам — оставим как есть)

    // Программируем COMPARE = RT + 50 us
    // Сначала читаем RT, чтобы выбрать цель
    uint8_t lo = d.read(0xF4, true, verbose, "F4-pre");
    uint8_t hi = d.read(0xF5, true, verbose, "F5-pre");
    uint16_t rt_now = (uint16_t)lo | ((uint16_t)hi << 8);
    uint16_t target = (uint16_t)(rt_now + 50);
    if (verbose) printf("  rt_now=%u target=%u\n", rt_now, target);

    // Коммит COMPARE: F4 = low, F5 = high
    d.write(0xF4, (uint8_t)(target & 0xFF), true, verbose, "F4 cmp-lo");
    d.write(0xF5, (uint8_t)(target >> 8), true, verbose, "F5 cmp-hi");

    // Сразу после коммита target в будущем -> t_irq ещё не должен гореть
    // (но pending в PIC может появиться только на фронте t_irq; проверим
    // что канал 6 не в pending)
    uint8_t pend_lo = d.read(0x03, true, verbose, "PEND_L");
    if (!expect_true("ch6 not pending immediately after commit",
                     (pend_lo & (1u << 6)) == 0, verbose))
        return false;

    // Ждём > 50 us + запас; t_irq должен сработать, PIC защёлкнуть pending
    d.run_us(80, US_DIV);

    pend_lo = d.read(0x03, true, verbose, "PEND_L-post");
    if (!expect_true("ch6 pending after target reached",
                     (pend_lo & (1u << 6)) != 0, verbose))
        return false;

    // CLAIM должен вернуть канал 6 (VALID=1, REPEAT=0)
    uint8_t claim = d.read(0x01, true, verbose, "CLAIM");
    if (!expect_true("CLAIM VALID", (claim & 0x80) != 0, verbose))
        return false;
    if (!expect_eq("CLAIM channel", claim & 0x0F, 6, verbose))
        return false;

    // in_service ch6 = 1
    uint8_t isr_lo = d.read(0x07, true, verbose, "ISR_L");
    if (!expect_true("ch6 in_service", (isr_lo & (1u << 6)) != 0, verbose))
        return false;

    // COMPLETE ch6
    d.write(0x00, PIC_CMD(0x1, 6), true, verbose, "COMPLETE ch6");
    isr_lo = d.read(0x07, true, verbose, "ISR_L-post");
    if (!expect_true("ch6 not in_service after COMPLETE",
                     (isr_lo & (1u << 6)) == 0, verbose))
        return false;

    return true;
}

// --- PIC: CLAIM защёлкивает результат --------------------------------------
// --- PIC: CLAIM защёлкивает результат на всё время ack_o -------------------
static bool test_pic_claim_latch(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);

    d.write(0x00, PIC_CMD(0x2, 0), true, verbose, "EN ch0");
    d.write(0x00, PIC_CMD(0x2, 1), true, verbose, "EN ch1");
    d.write(0x00, PIC_PRIO(2, 1), true, verbose, "PRIO ch1=2");
    d.write(0x00, PIC_PRIO(1, 0), true, verbose, "PRIO ch0=1");

    // pending на ch0 и ch1
    d.m->cs_i = 0;
    d.m->irq_i = 0; d.idle(2);
    d.m->irq_i = (1u << 0); d.idle(4);
    d.m->irq_i = (1u << 1); d.idle(4);
    d.m->irq_i = 0; d.idle(2);

    uint8_t pl = d.read(0x03, true, verbose, "PEND_L");
    if (!expect_eq("pending ch0+ch1", pl & 0x03, 0x03, verbose))
        return false;

    // Держим cs_i активным 4 такта. CLAIM должен захватить ch1 (высший
    // приоритет), а dat_o должен быть СТАБИЛЕН во всех тактах, пока
    // cs_i активен (bus_taken блокирует повторные стробы, claim_q держит
    // результат).
    d.m->cs_i  = 1;
    d.m->we_i  = 0;
    d.m->adr_i = 0x01;
    d.m->sup_i = 1;

    uint8_t samples[4];
    for (int i = 0; i < 4; i++) {
        // сэмплируем dat_o в текущем такте (после возможного фронта)
        samples[i] = d.m->dat_o;
        d.tick();
        if (verbose)
            printf("    long-cs sample[%d] = 0x%02X (ack=%d)\n",
                   i, samples[i], d.m->ack_o);
    }
    d.m->cs_i = 0;
    d.tick();

    // Такт 0: cs_i только что взведён, rd ещё не сработал -> claim_q = 0
    // Такты 1..3: claim_q уже защёлкнут -> стабильно
    if (!expect_true("CLAIM VALID in long cs", (samples[1] & 0x80) != 0, verbose))
        return false;
    if (!expect_eq("CLAIM channel = 1 (long cs)", samples[1] & 0x0F, 1, verbose))
        return false;
    if (!expect_eq("CLAIM REPEAT = 0 (long cs)", (samples[1] >> 6) & 1, 0, verbose))
        return false;

    for (int i = 2; i < 4; i++) {
        if (!expect_eq("CLAIM latch stable across cs", samples[i], samples[1], verbose))
            return false;
    }

    // in_service ch1 = 1, ch0 = 0
    uint8_t isr = d.read(0x07, true, verbose, "ISR_L");
    if (!expect_true("ch1 in_service", (isr & (1u << 1)) != 0, verbose))
        return false;
    if (!expect_true("ch0 not in_service", (isr & (1u << 0)) == 0, verbose))
        return false;

    // pending ch1 очищен, ch0 остался
    pl = d.read(0x03, true, verbose, "PEND_L-post");
    if (!expect_true("ch1 pending cleared", (pl & (1u << 1)) == 0, verbose))
        return false;
    if (!expect_true("ch0 still pending", (pl & (1u << 0)) != 0, verbose))
        return false;

    // Второй отдельный CLAIM захватывает ch0 (законно, он ещё pending)
    uint8_t claim2 = d.read(0x01, true, verbose, "CLAIM-ch0");
    if (!expect_eq("second CLAIM channel = 0", claim2 & 0x0F, 0, verbose))
        return false;

    // Третий CLAIM: pending пуст -> 0x00
    uint8_t claim3 = d.read(0x01, true, verbose, "CLAIM-empty");
    if (!expect_eq("CLAIM empty returns 0x00", claim3, 0x00, verbose))
        return false;

    return true;
}

// --- PIC: REPEAT при повторном фронте во время pending ---------------------
static bool test_pic_repeat(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);

    d.write(0x00, PIC_CMD(0x2, 3), true, verbose, "EN ch3");

    // Первый фронт -> pending
    d.m->cs_i = 0;
    d.m->irq_i = 0; d.idle(2);
    d.m->irq_i = (1u << 3); d.idle(4);
    d.m->irq_i = 0; d.idle(2);

    uint8_t pl = d.read(0x03, true, verbose, "PEND_L");
    if (!expect_true("ch3 pending", (pl & (1u << 3)) != 0, verbose))
        return false;

    // Второй фронт при pending -> repeat
    d.m->irq_i = (1u << 3); d.idle(4);
    d.m->irq_i = 0; d.idle(2);

    uint8_t rl = d.read(0x05, true, verbose, "REP_L");
    if (!expect_true("ch3 repeat", (rl & (1u << 3)) != 0, verbose))
        return false;

    // CLAIM -> VALID, REPEAT=1
    uint8_t claim = d.read(0x01, true, verbose, "CLAIM");
    if (!expect_true("CLAIM VALID", (claim & 0x80) != 0, verbose))
        return false;
    if (!expect_eq("CLAIM REPEAT=1", (claim >> 6) & 1, 1, verbose))
        return false;
    if (!expect_eq("CLAIM channel=3", claim & 0x0F, 3, verbose))
        return false;

    // repeat очищен, pending очищен (старый запрос потреблён)
    rl = d.read(0x05, true, verbose, "REP_L-post");
    pl = d.read(0x03, true, verbose, "PEND_L-post");
    if (!expect_true("ch3 repeat cleared", (rl & (1u << 3)) == 0, verbose))
        return false;
    if (!expect_true("ch3 pending cleared", (pl & (1u << 3)) == 0, verbose))
        return false;

    return true;
}

// --- PIC: CLEAR_BOTH сохраняет новый фронт, не превращая его в repeat ------
static bool test_pic_clear_both(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);

    d.write(0x00, PIC_CMD(0x2, 5), true, verbose, "EN ch5");

    // pending + repeat
    d.m->cs_i = 0;
    d.m->irq_i = 0; d.idle(2);
    d.m->irq_i = (1u << 5); d.idle(4);
    d.m->irq_i = 0; d.idle(2);
    d.m->irq_i = (1u << 5); d.idle(4);
    d.m->irq_i = 0; d.idle(2);

    uint8_t pl = d.read(0x03, true, verbose, "PEND_L");
    uint8_t rl = d.read(0x05, true, verbose, "REP_L");
    if (!expect_true("ch5 pending+repeat before CLEAR_BOTH",
                     (pl & (1u << 5)) != 0 && (rl & (1u << 5)) != 0, verbose))
        return false;

    // CLEAR_BOTH ch5
    d.write(0x00, PIC_CMD(0x6, 5), true, verbose, "CLEAR_BOTH ch5");

    pl = d.read(0x03, true, verbose, "PEND_L-post");
    rl = d.read(0x05, true, verbose, "REP_L-post");
    if (!expect_true("ch5 pending cleared", (pl & (1u << 5)) == 0, verbose))
        return false;
    if (!expect_true("ch5 repeat cleared", (rl & (1u << 5)) == 0, verbose))
        return false;

    return true;
}

// --- Привилегии: user-режим не может писать в таймер и PIC COMMAND -------
static bool test_privileges(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);

    // Пользовательская запись в F4 не должна менять WINDOW
    d.write(0xF4, 0x12, false /*sup*/, verbose, "user F4 W");
    if (!expect_true("user F4 write blocked (WINDOW stays 0)",
                     !dut.int_block_o, verbose))
        return false;

    // Пользовательская запись в PIC COMMAND не должна включать канал
    d.write(0x00, PIC_CMD(0x2, 0), false, verbose, "user PIC EN ch0");
    uint8_t en = d.read(0x09, true, verbose, "EN_L");
    if (!expect_true("user PIC COMMAND blocked (ch0 disabled)",
                     (en & 0x01) == 0, verbose))
        return false;

    // Пользовательская запись VECTOR игнорируется
    d.write(0x02, 0x42, false, verbose, "user VECTOR");
    uint8_t vec = d.read(0x02, true, verbose, "VECTOR");
    if (!expect_eq("user VECTOR write ignored (reset 0xFF)", vec, 0xFF, verbose))
        return false;

    // Супервизорная запись VECTOR проходит
    d.write(0x02, 0x42, true, verbose, "sup VECTOR");
    vec = d.read(0x02, true, verbose, "VECTOR2");
    if (!expect_eq("sup VECTOR write accepted", vec, 0x42, verbose))
        return false;

    return true;
}

// --- Шина: длинный cs_i не повторяет операцию ------------------------------
static bool test_bus_single_cycle(bool verbose) {
    Vlx_sys dut;
    Dut d(&dut);

    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);

    d.write(0x00, PIC_CMD(0x2, 0), true, verbose, "EN ch0");

    // Импульс на irq_i[0] -> pending
    d.m->cs_i = 0;
    d.m->irq_i = 0; d.idle(2);
    d.m->irq_i = (1u << 0); d.idle(4);
    d.m->irq_i = 0; d.idle(2);

    // Держим cs_i активным 5 тактов на CLAIM. Строб должен быть один,
    // захват — один канал.
    d.m->cs_i  = 1;
    d.m->we_i  = 0;
    d.m->adr_i = 0x01;
    d.m->sup_i = 1;

    for (int i = 0; i < 5; i++) d.tick();
    uint8_t claim = d.m->dat_o;
    d.m->cs_i = 0;
    d.tick();

    if (verbose) printf("  claim (long cs) = 0x%02X\n", claim);
    if (!expect_true("long cs: CLAIM VALID", (claim & 0x80) != 0, verbose))
        return false;

    // in_service[0]=1, и повторного захвата не было: pending[0] не изменился
    // (если бы CLAIM повторился, он бы вернул 0x00 или захватил другой канал)
    uint8_t isr = d.read(0x07, true, verbose, "ISR_L");
    if (!expect_true("ch0 in_service after single CLAIM",
                     (isr & 0x01) != 0, verbose))
        return false;

    return true;
}


// --- Таймер: одна цель = один запрос (FIRED), даже после переполнения RT ---
static bool test_timer_fires_once(bool verbose) {
    Vlx_sys dut; Dut d(&dut);
    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);
    d.write(0x00, PIC_CMD(0x2, 6), true, verbose, "EN ch6");
    uint8_t lo = d.read(0xF4), hi = d.read(0xF5);
    uint16_t t = (uint16_t)((lo | (hi << 8)) + 50);
    d.write(0xF4, t & 0xFF); d.write(0xF5, t >> 8);
    int irqs = 0;
    for (int ms = 0; ms < 140; ms++) {
        d.run_us(1000, US_DIV);
        uint8_t c = d.read(0x01);
        if (c & 0x80) { irqs++; if (verbose) printf("  IRQ at ~%d ms\n", ms + 1);
                        d.write(0x00, PIC_CMD(0x1, c & 15)); }
    }
    if (!expect_eq("one IRQ in 140 ms (RT wraps twice)", irqs, 1, verbose))
        return false;
    if (!expect_true("FIRED set", (d.read(0xF6) & 0x10) != 0, verbose))
        return false;
    // новая цель снова даёт ровно один запрос
    lo = d.read(0xF4); hi = d.read(0xF5);
    t = (uint16_t)((lo | (hi << 8)) + 100);
    d.write(0xF4, t & 0xFF); d.write(0xF5, t >> 8);
    if (!expect_true("FIRED cleared by commit", (d.read(0xF6) & 0x10) == 0, verbose))
        return false;
    d.run_us(200, US_DIV);
    uint8_t c = d.read(0x01);
    if (!expect_eq("new target -> IRQ ch6", c & 0x8F, 0x86, verbose)) return false;
    d.write(0x00, PIC_CMD(0x1, 6));
    // цель в прошлом при коммите -> сразу один запрос, не два
    lo = d.read(0xF4); hi = d.read(0xF5);
    t = (uint16_t)((lo | (hi << 8)) - 10);
    d.write(0xF4, t & 0xFF); d.write(0xF5, t >> 8);
    d.idle(10);
    c = d.read(0x01);
    if (!expect_eq("past target -> immediate IRQ", c & 0x8F, 0x86, verbose)) return false;
    if (!expect_eq("no REPEAT (single pulse)", (c >> 6) & 1, 0, verbose)) return false;
    d.write(0x00, PIC_CMD(0x1, 6));
    // выключить/включить при DUE после срабатывания -> без нового запроса
    d.write(0xF6, 0); d.write(0xF6, 1); d.idle(10);
    c = d.read(0x01);
    if (!expect_eq("re-enable after firing: no IRQ", c, 0x00, verbose)) return false;
    return true;
}

// --- Таймер: снимки по режимам, чтение пользователя не блокирует INT -------
static bool test_timer_user_snapshot(bool verbose) {
    Vlx_sys dut; Dut d(&dut);
    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);
    d.run_us(300, US_DIV);
    uint8_t ulo = d.read(0xF4, false, verbose, "user F4");
    if (!expect_true("user F4 read: no WINDOW", !dut.int_block_o, verbose)) return false;
    // сто чтений пользователя подряд не держат окно
    for (int i = 0; i < 100; i++) d.read(0xF4, false);
    if (!expect_true("user F4 loop: no WINDOW", !dut.int_block_o, verbose)) return false;
    ulo = d.read(0xF4, false, verbose, "user F4 again");
    d.run_us(500, US_DIV);
    // супервизор читает время "в прерывании" между F4 и F5 пользователя
    uint8_t slo = d.read(0xF4, true, verbose, "sup F4");
    uint8_t shi = d.read(0xF5, true, verbose, "sup F5");
    uint8_t uhi = d.read(0xF5, false, verbose, "user F5");
    uint16_t u = (uint16_t)(ulo | (uhi << 8)), s = (uint16_t)(slo | (shi << 8));
    if (verbose) printf("  user %u sup %u\n", u, s);
    if (!expect_true("user snapshot kept (500 us older than sup)",
                     (uint16_t)(s - u) >= 499 && (uint16_t)(s - u) <= 502, verbose))
        return false;
    // запись пользователя в F4 не открывает окно и не меняет COMPARE
    d.write(0xF4, 0x55, false); d.write(0xF5, 0x55, false);
    if (!expect_eq("user writes: ARMED/ENABLE stay 0", d.read(0xF6) & 0x03, 0, verbose))
        return false;
    return true;
}

// --- PIC: vector_o = VECTOR ------------------------------------------------
static bool test_vector_out(bool verbose) {
    Vlx_sys dut; Dut d(&dut);
    d.m->rst = 1; d.idle(4); d.m->rst = 0; d.idle(2);
    if (!expect_eq("vector_o after reset", dut.vector_o, 0xFF, verbose)) return false;
    d.write(0x02, 0x40, true);
    if (!expect_eq("vector_o after write", dut.vector_o, 0x40, verbose)) return false;
    return true;
}

// ---------------------------------------------------------------------------
// main: прогон всех тестов, при провале — перезапуск с verbose и останов
// ---------------------------------------------------------------------------

struct TestCase {
    const char* name;
    std::function<bool(bool)> fn;
};

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);

    std::vector<TestCase> tests = {
        {"timer_rt_snapshot",       test_timer_rt_snapshot},
        {"timer_window_timeout",    test_timer_window_timeout},
        {"timer_compare_and_irq",   test_timer_compare_and_irq},
        {"pic_claim_latch",         test_pic_claim_latch},
        {"pic_repeat",              test_pic_repeat},
        {"pic_clear_both",          test_pic_clear_both},
        {"privileges",              test_privileges},
        {"bus_single_cycle",        test_bus_single_cycle},
        {"timer_fires_once",        test_timer_fires_once},
        {"timer_user_snapshot",     test_timer_user_snapshot},
        {"vector_out",              test_vector_out},
    };

    int passed = 0;
    for (auto& t : tests) {
        printf("=== %s ===\n", t.name);
        if (t.fn(false)) {
            passed++;
            printf("  PASS\n");
        } else {
            printf("  FAIL (non-verbose). Re-running with verbose=true...\n");
            t.fn(true);
            printf("\nStopped on first failure: %s\n", t.name);
            printf("Summary: %d/%zu passed\n", passed, tests.size());
            return 1;
        }
    }

    printf("\nAll %d tests passed.\n", passed);
    return 0;
}