/* The HUD, the weapons' icons (four slots, v_weaponSlots, each icon 2 x 2 tiles sent from the
 * staging buffer). */
#include "game.h"

/* $0131D6. A DMA of 2 words from the staging buffer (auto-increment $80, a column) to the
 * VRAM command word `vram`, written below q, the staging cursor moved on by 4. */
uint16_t QueueIconColumn(uint16_t q, uint16_t vram)
{
    uint16_t stage = rd16(v_tileStage);
    uint8_t hi = (uint8_t)(stage >> 8), lo = (uint8_t)stage;
    q -= 2; wr16(q, 0x83);
    q -= 2; wr16(q, vram);
    uint8_t mid = (uint8_t)((lo >> 1) | (hi & 1) << 7);
    reg_d2 = (reg_d2 & ~0xFFu) | mid;
    q -= 2; wr16(q, (uint16_t)(0x9500 | mid));
    q -= 2; wr16(q, (uint16_t)(0x9600 | (uint8_t)((int8_t)hi >> 1)));
    q -= 4; wr32(q, 0x8F80977Fu);
    q -= 4; wr32(q, 0x94009302u);
    wr16(v_tileStage, (uint16_t)(stage + 4));
    return q;
}

/* $0131AE. Icon `id` (its four tiles from $C584 + 2 id) to the VRAM command word `vram`, two
 * columns, the second at vram + 2. */
void DrawIcon(uint16_t id, uint16_t vram)
{
    uint16_t tile = (uint16_t)((id << 1) + 0xC584);
    uint16_t at = rd16(v_tileStage);
    for (int k = 0; k < 4; k++) wr16((uint16_t)(at + 2 * k), (uint16_t)(tile + k));
    uint16_t q = rd16(v_dmaQueue);
    q = QueueIconColumn(q, vram);
    q = QueueIconColumn(q, (uint16_t)(vram + 2));
    wr16(v_dmaQueue, q);
}

/* $01319E. The icon of the weapon in slot v_weaponSlot (a word offset), at its place (the
 * table at $13196). */
void DrawWeaponIcon(void)
{
    uint16_t slot = rd16(v_weaponSlot);
    DrawIcon(rd16((uint16_t)(v_weaponSlots + slot)), rom16(0x13196 + slot));
}

/* $013178. The four slots' icons (v_weaponSlot kept). */
void DrawWeaponIcons(void)
{
    wr16(v_scratch, rd16(v_weaponSlot));
    wr16(v_weaponSlot, 0);
    for (int k = 0; k < 4; k++) {
        DrawWeaponIcon();
        wr16(v_weaponSlot, (uint16_t)(rd16(v_weaponSlot) + 2));
    }
    wr16(v_weaponSlot, rd16(v_scratch));
}

/* ---- the HUD's lines, tile words built in RAM, sent by the vertical blank's fixed DMAs
 * ($FF84A0 the health line, $FF8500 the weapon line, $FF8560 the boss line) ---- */

#define BCD_TABLE 0x05A43E           /* a word per number, its decimal digits (BCD) */
#define DIGIT0    0xC7B4             /* the tile of the digit 0 */
#define BLANK     0xC7F8
#define PADS_HUD  0xFF30             /* bits, the lines shown as numbers or not at all */

/* the BCD of n from the table at `bcd` (a word index) into v_scratch, the digits drawn */
static uint16_t number(uint16_t to, uint32_t bcd, uint16_t index)
{
    wr16(v_scratch, bus_rd16(bcd + (uint32_t)(int16_t)index));
    return HudDigits(to, v_scratch, DIGIT0, 1);
}

/* (n + 1) words of `tile` */
static uint16_t fill(uint16_t to, uint16_t n, uint16_t tile)
{
    do {
        wr16(to, tile);
        to = (uint16_t)(to + 2);
    } while (n-- != 0);
    return to;
}

/* the rest of a line, up to `end`, blank */
static void fill_to(uint16_t to, uint16_t end)
{
    uint16_t n = (uint16_t)((uint16_t)(end - to) >> 1);
    n = (uint16_t)(n - 1);
    if ((int16_t)n >= 0) fill(to, n, BLANK);
}

/* a line's DMA record (16 bytes) below `at`, to the VRAM command `vram`, from RAM `src`
 * (registers 21, 22 as given), `length` registers */
static void line_dma(uint16_t at, uint16_t vram, uint16_t src21, uint32_t length)
{
    at -= 2; wr16(at, 0x83);
    at -= 2; wr16(at, vram);
    at -= 2; wr16(at, src21);
    at -= 2; wr16(at, 0x96C2);
    at -= 2; wr16(at, 0x977F);
    at -= 2; wr16(at, 0x8F02);
    at -= 4; wr32(at, length);
}

/* $01320C. n + 1 bytes of BCD at `from` as digit tiles (`base` + digit) at `to`, the leading
 * zeros blank ($C7BE). Where it stopped. */
uint16_t HudDigits(uint16_t to, uint16_t from, uint16_t base, uint16_t n)
{
    /* charged by instruction, moveq and rts 20, a digit 26 shown, 38 a zero after one, 46 a
     * leading zero, the byte's reads 30 and 16, the dbf 10, 14 at the end */
    uint16_t seen = 0;
    uint32_t c = 4 + 16 + 4;
    do {
        uint16_t d = (rd8(from) >> 4) & 0xF;
        c += 8 + 14 + 8;
        if (d == 0 && seen == 0) {
            d = 0xC7BE;
            c += 46;
        } else {
            c += d ? 26 : 38;
            seen++;
            d = (uint16_t)(d + base);
        }
        wr16(to, d);
        to = (uint16_t)(to + 2);
        d = rd8(from) & 0xF;
        from++;
        c += 8 + 8;
        if (d == 0 && seen == 0) {
            d = 0xC7BE;
            c += 46;
        } else {
            c += d ? 26 : 38;
            seen++;
            d = (uint16_t)(d + base);
        }
        wr16(to, d);
        to = (uint16_t)(to + 2);
        c += 10;
    } while (n-- != 0);
    cpu_charge_insn(c);
    return to;
}

/* the 68000's time of a dbf loop of move.w d0,(a0)+ run n + 1 times */
static uint32_t fill_time(uint16_t n)
{
    return 18u * n + 22;
}

/* the 68000's time of the code of fill_to(to, end) */
static uint32_t fill_to_time(uint16_t to, uint16_t end)
{
    uint16_t n = (uint16_t)((uint16_t)((uint16_t)(end - to) >> 1) - 1);
    return (int16_t)n < 0 ? 34 : 40 + fill_time(n);
}

/* the 68000's time of a line's DMA record and the rts */
#define LINE_DMA_TIME 116

/* $012E50. The weapon line at $FF8510, the slot's ammunition (v_ammo, +8 its most) as a gauge
 * ($FA a tile) or as numbers, then for a while (v_hitTimer) the last hit's percentage. */
void DrawWeaponLine(uint32_t bcd)
{
    uint16_t to = 0x8510, over = 0x8510;
    uint16_t ammo = (uint16_t)(v_ammo + rd16(v_weaponSlot));
    uint32_t c = 8 + 4 + 12 + 8 + 4 + 16;
    if (bit8(PADS_HUD, 5)) {
        to = fill(to, 4, 0xC7E2);
        c += 8 + 8 + 5 * 8 + 10;
    } else {
        c += 10 + 16;
        if (bit8(PADS_HUD, 1)) {
            cpu_charge_insn(c + 8 + 8 + 8 + 22 + 8 + 4 + 18);   /* to the bsr */
            to = number(to, bcd, (uint16_t)(rd16(ammo) << 1));
            wr16(to, 0xC7E0);
            to = (uint16_t)(to + 2);
            cpu_charge_insn(12 + 12 + 8 + 22 + 8 + 4 + 18);
            to = number(to, bcd, (uint16_t)(rd16((uint16_t)(ammo + 8)) << 1));
            c = 10;
        } else {
            uint16_t n = rd16((uint16_t)(ammo + 8));
            uint32_t tiles = 0x12F86;
            c += 10 + 8 + 12 + 8 + 4;
            for (;;) {
                n = (uint16_t)(n - 0xFA);
                c += 4;
                if ((int16_t)n < 0) break;
                wr16(to, rom16(tiles));
                tiles += 2;
                to = (uint16_t)(to + 2);
                c += 8 + 12 + 10;
            }
            c += 10 + 8;
            n = rd16(ammo);
            if (n) {
                n = (uint16_t)(n + 0x7C);
                tiles = 0x12F66;
                c += 8 + 8 + 8 + 4;
                for (;;) {
                    n = (uint16_t)(n - 0xFA);
                    c += 4;
                    if ((int16_t)n < 0) break;
                    wr16(over, rom16(tiles));
                    tiles += 2;
                    over = (uint16_t)(over + 2);
                    c += 8 + 12 + 10;
                }
                c += 10 + 8;
                if ((int16_t)(n - 0xFF83) >= 0) {
                    wr16(over, (uint16_t)(rom16(tiles) + 1));
                    c += 8 + 8 + 4 + 8;
                } else {
                    c += 10;
                }
            } else {
                c += 10;
            }
        }
        wr16(v_hitTimer, (uint16_t)(rd16(v_hitTimer) - 1));
        c += 16;
        if ((int16_t)rd16(v_hitTimer) < 0) {
            wr16(v_hitTimer, 0xFFFF);
            c += 8 + 16 + 10;
        } else {
            uint16_t i = (uint16_t)((int16_t)rd16(v_hitPercent) >> 1);
            wr16(to, 0xC7BF);
            to = (uint16_t)(to + 2);
            uint8_t pct = rom8(0x12FA6 + (uint32_t)(int16_t)i);
            wr16(to, (uint16_t)(((pct >> 4) & 0xF) + DIGIT0));
            to = (uint16_t)(to + 2);
            reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)((pct & 0xF) + DIGIT0);
            wr16(to, (uint16_t)reg_d2);
            to = (uint16_t)(to + 2);
            wr16(to, 0xC7C0);
            to = (uint16_t)(to + 2);
            c += 10 + 12 + 12 + 8 + 8 + 4 + 14 + 4 + 14 + 8 + 8 + 8 + 8 + 8 + 8 + 12;
        }
    }
    cpu_charge_insn(c + fill_to_time(to, 0x8538) + LINE_DMA_TIME);
    fill_to(to, 0x8538);
    line_dma(0x8510, 0x510C, 0x9588, 0x94009314u);
}

/* the timer's digits (BCD minutes and seconds) at $FF85A8, under $30 seconds blank for a
 * frame every $27 with the warning sound */
static void timer_line(void)
{
    uint16_t to = 0x85A8;
    uint32_t c = 18 + 12;
    if (rd8(v_timer) == 0 && (c += 8 + 16, (int8_t)(rd8(v_timer + 1) - 0x30) < 0)
        && (c += 8 + 16, !bit8(v_timerStop, 0))) {
        c += 8 + 16;
        wr16(v_timerWarn, (uint16_t)(rd16(v_timerWarn) - 1));
        if ((int16_t)rd16(v_timerWarn) < 0) {
            wr16(v_timerWarn, 0x26);
            cpu_charge_insn(c + 8 + 16 + 8 + 20);           /* to the jsr */
            QueueSoundUnless2(0x40);
            fill(to, 4, BLANK);
            cpu_charge_insn(10 + 8 + 5 * 8 + 10);
            return;
        }
    }
    cpu_charge_insn(c + 10 + 138);
    wr16(to, BLANK);
    wr16((uint16_t)(to + 2), (uint16_t)((rd8(v_timer) & 0xF) + DIGIT0));
    wr16((uint16_t)(to + 4), 0xC7C1);
    uint8_t s = rd8(v_timer + 1);
    wr16((uint16_t)(to + 6), (uint16_t)(((s >> 4) & 0xF) + DIGIT0));
    wr16((uint16_t)(to + 8), (uint16_t)((s & 0xF) + DIGIT0));
}

/* the boss line at $FF8570, its health (v_bossShown, moving to v_bossHealth $100 a frame) as a
 * bar ($400 a tile) or as numbers, or the targets left (v_targets) */
static void boss_line(uint32_t bcd)
{
    uint16_t to = 0x8570;
    uint32_t c = 8 + 16;
    if (bit8(PADS_HUD, 3)) {
        to = fill(to, 4, 0xC7E2);
        fill(to, 22, BLANK);
        c += 8 + 8 + 5 * 8 + 8 + 4 + 10 + fill_time(22);
    } else {
        c += 10 + 12;
        if (!((int8_t)rd8(v_pauseFlags) < 0)) {
            c += 8 + 12 + 12;
            uint16_t d = (uint16_t)(rd16(v_bossShown) - rd16(v_bossHealth));
            if ((int16_t)d < 0) {
                if ((int16_t)(d - 0xFF00) >= 0) wr16(v_bossShown, rd16(v_bossHealth));
                else wr16(v_bossShown, (uint16_t)(rd16(v_bossShown) + 0x100));
                c += 8 + 8 + ((int16_t)(d - 0xFF00) >= 0 ? 10 + 20 + 10 : 8 + 20 + 10);
            } else {
                if ((int16_t)(d - 0x100) >= 0) wr16(v_bossShown, (uint16_t)(rd16(v_bossShown) - 0x100));
                else wr16(v_bossShown, rd16(v_bossHealth));
                c += 10 + 8 + ((int16_t)(d - 0x100) >= 0 ? 10 + 20 : 8 + 20 + 10);
            }
        } else {
            c += 10;
        }
        c += 12;
        if (rd16(v_targets)) {
            uint16_t n = 26;
            c += 10 + 4 + 16;
            if (!bit8(v_hudFlags, 1)) {
                wr16(to, BLANK);
                to = (uint16_t)(to + 2);
                cpu_charge_insn(c + 8 + 12 + 8 + 12 + 8 + 22 + 8 + 4 + 18);
                c = 4;
                to = number(to, bcd, (uint16_t)(rd16(v_targets) << 1));
                n = 22;
            } else {
                c += 10;
            }
            fill(to, n, BLANK);
            c += 8 + fill_time(n) + 10;
        } else if (c += 12 + 16, bit8(PADS_HUD, 2)) {
            cpu_charge_insn(c + 8 + 8 + 12 + 10 + 8 + 22 + 8 + 4 + 18);
            to = number(to, bcd, (uint16_t)((int16_t)rd16(v_bossShown) >> 2) & 0xFFFE);
            wr16(to, 0xC7E0);
            to = (uint16_t)(to + 2);
            cpu_charge_insn(12 + 12 + 10 + 8 + 22 + 8 + 4 + 18);
            to = number(to, bcd, (uint16_t)((int16_t)rd16(v_bossHealthMax) >> 2) & 0xFFFE);
            fill(to, 18, BLANK);
            c = 4 + 8 + fill_time(18) + 10;
        } else {
            uint16_t left = 28;
            c += 10 + 4 + 12 + 4;
            uint16_t h = (uint16_t)(rd16(v_bossShown) - 1);
            if ((int16_t)h >= 0) {
                c += 8 + 4 + 22 + 10 + 4 + 20 + 8 + 8 + 4;
                uint16_t full = (uint16_t)((int16_t)h >> 8);
                full = (uint16_t)((int16_t)full >> 2);
                left = (uint16_t)(left - full);
                uint16_t part = (uint16_t)((((int16_t)h >> 7) & 7) + 0xC7E4);
                full = (uint16_t)(full - 1);
                if ((int16_t)full >= 0) {
                    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0xC7EB;
                    to = fill(to, full, 0xC7EB);
                    c += 8 + 8 + fill_time(full);
                } else {
                    c += 10;
                }
                wr16(to, part);
                to = (uint16_t)(to + 2);
                left = (uint16_t)(left - 1);
                c += 8 + 4;
            } else {
                c += 10;
            }
            left = (uint16_t)(left - 1);
            c += 4;
            if ((int16_t)left >= 0) {
                fill(to, left, 0xC7C3);
                c += 8 + 8 + fill_time(left);
            } else {
                c += 10;
            }
        }
    }
    cpu_charge_insn(c + LINE_DMA_TIME);
    line_dma(0x8570, 0x518C, 0x95B8, 0x94009321u);
}

/* the health line at $FF84B0, the debug text and the score, the health (v_healthShown, moving
 * to v_health) as a bar ($40 a tile) or as numbers, flashing when low, then for a while the
 * last change (v_healthDelta) */
static void health_line(uint32_t bcd)
{
    uint16_t to = 0x84B0;
    uint32_t c = 12;
    if ((int8_t)rd8(v_pauseFlags) < 0 && (c += 8 + 16, bit8(v_pauseFlags, 0))
        && (c += 8 + 16, !bit8(v_padHeld, 4))) {
        static const uint16_t text[] = { 0xC7F4, 0xC7F5, 0xC7F6, 0xC7F7, 0xC7BF };
        for (int k = 0; k < 5; k++, to = (uint16_t)(to + 2)) wr16(to, text[k]);
        cpu_charge_insn(c + 8 + 10 + 8 + 5 * 12 + 8 + 8 + 4 + 18);
        to = HudDigits(to, v_score, DIGIT0, 3);
        wr16(to, 0xC7D2);
        wr16((uint16_t)(to + 2), 0xC7D3);
        cpu_charge_insn(12 + 12 + 10 + fill_to_time((uint16_t)(to + 4), 0x84D8) + LINE_DMA_TIME);
        fill_to((uint16_t)(to + 4), 0x84D8);
        line_dma(0x84B0, 0x508C, 0x9558, 0x94009314u);
        return;
    }
    c += 10 + 8 + 16;
    if (bit8(PADS_HUD, 4)) {
        to = fill(to, 4, 0xC7E2);
        cpu_charge_insn(c + 8 + 8 + 5 * 8 + 10 + fill_to_time(to, 0x84D8) + LINE_DMA_TIME);
        fill_to(to, 0x84D8);
        line_dma(0x84B0, 0x508C, 0x9558, 0x94009314u);
        return;
    }
    c += 10 + 16;
    wr16(v_healthDeltaTimer, (uint16_t)(rd16(v_healthDeltaTimer) - 1));
    if ((int16_t)rd16(v_healthDeltaTimer) < 0) { wr16(v_healthDeltaTimer, 0xFFFF); c += 8 + 16; }
    else c += 10;
    c += 12 + 4 + 12;
    uint16_t d = (uint16_t)(rd16(v_healthShown) - rd16(v_health));
    if ((int16_t)d < 0) {
        if ((int16_t)(d - 0xFFF0) >= 0) wr16(v_healthShown, rd16(v_health));
        else wr16(v_healthShown, (uint16_t)(rd16(v_healthShown) + 0x10));
        c += 8 + 8 + ((int16_t)(d - 0xFFF0) >= 0 ? 10 + 20 + 10 : 8 + 20 + 10);
    } else {
        if ((int16_t)(d - 8) >= 0) wr16(v_healthShown, (uint16_t)(rd16(v_healthShown) - 8));
        else wr16(v_healthShown, rd16(v_health));
        c += 10 + 8 + ((int16_t)(d - 8) >= 0 ? 10 + 20 : 8 + 20 + 10);
    }
    c += 4 + 16;
    uint16_t vbl = rd16(v_vblankCount);
    if ((int16_t)(rd16(v_health) - 2) < 0 && (c += 8 + 12 + 10, !(vbl & 0x10))
        && (c += 8 + 8, (vbl & 3) == 0)) {
        fill(to, 19, 0xC7D1);
        cpu_charge_insn(c + 8 + 8 + fill_time(19) + 10 + LINE_DMA_TIME);
        line_dma(0x84B0, 0x508C, 0x9558, 0x94009314u);
        return;
    }
    c += 10 + 12;
    if (rd16(0x8304) == 0 && (c += 8 + 16, !bit8(v_hudFlags, 1))) {
        fill(to, 19, 0xC551);
        cpu_charge_insn(c + 8 + 8 + fill_time(19) + 10 + LINE_DMA_TIME);
        line_dma(0x84B0, 0x508C, 0x9558, 0x94009314u);
        return;
    }
    c += 10 + 16;
    if (bit8(PADS_HUD, 0)) {
        cpu_charge_insn(c + 8 + 8 + 12 + 8 + 8 + 22 + 8 + 4 + 18);
        to = number(to, bcd, (uint16_t)(rd16(v_healthShown) << 1) & 0xFFFE);
        wr16(to, 0xC7E0);
        to = (uint16_t)(to + 2);
        cpu_charge_insn(12 + 12 + 8 + 8 + 22 + 8 + 4 + 18);
        to = number(to, bcd, (uint16_t)(rd16(v_healthMax) << 1) & 0xFFFE);
        wr16(to, BLANK);
        to = (uint16_t)(to + 2);
        c = 12 + 10;
    } else {
        c += 10 + 12 + 18 + 12 + 4;
        uint16_t left = (uint16_t)((int16_t)rd16(v_healthMax) >> 6);
        uint16_t h = (uint16_t)(rd16(v_healthShown) - 1);
        if ((int16_t)h >= 0) {
            c += 8 + 4 + 18 + 4 + 12 + 8 + 8 + 4;
            uint16_t full = (uint16_t)((int16_t)h >> 6);
            left = (uint16_t)(left - full);
            uint16_t part = (uint16_t)((((int16_t)h >> 3) & 7) + 0xC7C4);
            full = (uint16_t)(full - 1);
            if ((int16_t)full >= 0) {
                reg_d2 = (reg_d2 & 0xFFFF0000u) | 0xC7CB;
                to = fill(to, full, 0xC7CB);
                c += 8 + 8 + fill_time(full);
            } else {
                c += 10;
            }
            wr16(to, part);
            to = (uint16_t)(to + 2);
            left = (uint16_t)(left - 1);
            c += 8 + 4;
        } else {
            c += 10;
        }
        left = (uint16_t)(left - 1);
        c += 4;
        if ((int16_t)left >= 0) { to = fill(to, left, 0xC7C3); c += 8 + 8 + fill_time(left); }
        else c += 10;
    }
    uint16_t timer = rd16(v_healthDeltaTimer);
    c += 12;
    if ((int16_t)timer >= 0 && (c += 8 + 12 + 8, (int16_t)(timer - 0x12) < 0 ? (c += 10, 1)
                                : (c += 8 + 16, !bit8(v_hudFlags, 2) ? (c += 8, 1) : 0))) {
        uint16_t sign = 0xC7BF;
        uint16_t delta = rd16(v_healthDelta);
        c += 8 + 12 + 12;
        if (!(delta & 0x8000)) { sign = 0xC7E1; c += 8 + 8; }
        else c += 10;
        delta &= 0x7FFF;
        wr16(to, sign);
        to = (uint16_t)(to + 2);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | DIGIT0;    /* the digits' base, in d2 */
        delta = (uint16_t)(delta << 1);
        uint32_t at = bcd + (uint32_t)(int16_t)delta;
        uint16_t hundreds = bus_rd8(at) & 0xF;
        c += 8 + 8 + 8 + 14 + 8;
        if (hundreds) {
            hundreds = (uint16_t)(hundreds + DIGIT0);
            wr16(to, hundreds);
            to = (uint16_t)(to + 2);
            c += 8 + 4 + 8;
        } else {
            c += 10;
        }
        uint16_t tens = (bus_rd16(at) >> 4) & 0xF;
        c += 14 + 14 + 8 + 4;
        if (hundreds || tens) {
            wr16(to, (uint16_t)(tens + DIGIT0));
            to = (uint16_t)(to + 2);
            c += hundreds ? 10 + 4 + 8 : 8 + 4 + 8 + 4 + 8;
        } else {
            c += 8 + 4 + 10;
        }
        wr16(to, (uint16_t)((bus_rd16(at) & 0xF) + DIGIT0));
        to = (uint16_t)(to + 2);
        c += 14 + 8 + 4 + 8;
    } else {
        c += 10;                                         /* the bmi taken, or the bne */
    }
    cpu_charge_insn(c + fill_to_time(to, 0x84D8) + LINE_DMA_TIME);
    fill_to(to, 0x84D8);
    line_dma(0x84B0, 0x508C, 0x9558, 0x94009314u);
}

/* the 68k's sbcd of 1 from v, X clear (the oracle's core, for any byte) */
static uint8_t bcd_dec(uint8_t v)
{
    uint32_t res = (uint32_t)(v & 0xF) - 1;
    uint32_t corf = res > 0xF ? 6 : 0;
    res += v & 0xF0;
    if (res > 0xFF) res += 0xA0;
    return (uint8_t)(res - corf);
}

/* a frame of the stage timer, a second off every $3C frames (BCD minutes and seconds), the
 * minutes' underflow clearing it */
static uint32_t timer_tick(void)
{
    wr8(v_timerFrames, (uint8_t)(rd8(v_timerFrames) - 1));
    if ((int8_t)rd8(v_timerFrames) >= 0) return 16 + 10;
    wr8(v_timerFrames, 0x3B);
    uint8_t s = bcd_dec(rd8(v_timer + 1));
    uint32_t c = 16 + 8 + 16 + 4 + 12 + 4 + 6 + 8;
    if (s == 0x99) {
        uint8_t m = bcd_dec(rd8(v_timer));
        c += 8 + 12 + 4 + 6 + 8;
        if (m == 0x99) {
            reg_d2 = (reg_d2 & ~0xFFu) | m;
            wr16(v_timer, 0);
            return c + 8 + 16 + 10;
        }
        wr8(v_timer, m);
        s = 0x59;
        c += 10 + 12 + 8;
    } else {
        c += 10;
    }
    reg_d2 = (reg_d2 & ~0xFFu) | s;
    wr8(v_timer + 1, s);
    return c + 12;
}

/* $0133D4. The weapon art asked for (v_weaponArtDma, 2 and up, an index into the table at
 * $1342A) set up as the fixed DMA at $FF8478 (to VRAM $B400), sent once when it reads 1. */
void QueueWeaponArt(void)
{
    uint16_t n = rd16(v_weaponArtDma);
    if (n == 0 || n == 1) return;
    wr16(v_weaponArtDma, 1);
    uint16_t at = 0x8488;
    at -= 2; wr16(at, 0x82);
    at -= 2; wr16(at, 0x7400);
    uint32_t src = rom32(0x1342A + (uint32_t)(int16_t)(uint16_t)(n - 4)) >> 1;
    wr32(v_scratch, src);
    uint8_t mid = rd8(v_scratch + 2), top = rd8(v_scratch + 1);
    reg_d2 = (reg_d2 & ~0xFFu) | top;
    at -= 2; wr16(at, (uint16_t)(0x9500 | (uint8_t)src));
    at -= 2; wr16(at, (uint16_t)(0x9600 | mid));
    at -= 2; wr16(at, (uint16_t)(0x9700 | top));
    at -= 2; wr16(at, 0x8F02);
    at -= 4; wr32(at, 0x94029300u);
}

/* $012B68. An rts (the setup calls it). */
void HudNothing(void)
{
}

/* $012B6A. The HUD each frame, the fixed DMAs' records cleared, the stage timer counted down
 * (a second every $3C frames, BCD), the boss counter held to its most, the weapon art, then,
 * unless a message is up (v_messageOn bit 7), the lines, the timer and the boss's with
 * v_hudFlags bit 0, else the weapon's and the health's. */
void UpdateHud(void)
{
    uint32_t t = 3 * 24 + 10 + 12;
    wr32(0x84A0, 0);
    wr32(0x8500, 0);
    wr32(0x8560, 0);
    if (!((int8_t)rd8(v_pauseFlags) < 0) && (t += 8 + 16, !bit8(v_timerStop, 0))
        && (t += 8 + 12, rd16(v_timer) != 0) && (t += 8 + 12, (int16_t)rd16(v_freeze) < 0))
        t += 8 + timer_tick();
    else
        t += 10;                                         /* the branch taken */
    clr8(v_bossCounterFull, 0);
    uint16_t c = rd16(v_bossCounter);
    t += 20 + 12;
    if (c != 0) {
        if ((int16_t)c < 0) {
            wr16(v_bossCounter, 0);
            t += 8 + 8 + 16 + 10;
        } else if ((int16_t)(c - rd16(v_bossCounterMax)) >= 0) {
            wr16(v_bossCounter, rd16(v_bossCounterMax));
            set8(v_bossCounterFull, 0);
            t += 8 + 10 + 12 + 8 + 20 + 20;
        } else {
            t += 8 + 10 + 12 + 10;
        }
    } else {
        t += 10;
    }
    cpu_charge_insn(t + 18);
    QueueWeaponArt();
    if ((int8_t)rd8(v_messageOn) < 0) { cpu_charge_insn(12 + 8 + 16); return; }
    if (bit8(v_hudFlags, 0)) {
        cpu_charge_insn(12 + 10 + 12 + 16 + 10);
        timer_line();
        boss_line(BCD_TABLE);
        return;
    }
    cpu_charge_insn(12 + 10 + 12 + 16 + 12 + 18);
    DrawWeaponLine(BCD_TABLE);
    health_line(BCD_TABLE);
}

/* $013278. The HUD's sprites at $FFA100, with the game paused for debugging (v_pauseFlags bits
 * 7 and 0, not B held) the frame divider set by the pad (C less, the other more, 0-3) and its
 * marks, else the two corner marks unless v_hudFlags bit 1, then the weapon's mark (the slot's,
 * or 1), the sprite whose tile is `tile` (d0, set to $150 by the divider's marks), and the
 * six of v_hudStrip, DrawSpriteList. */
void HudSprites(uint16_t tile)
{
    /* charged by instruction (the 68000's times, the median was 256), BlastEm's 212 and 252 on
     * the usual paths, and the pause's, the slowdown marks', the strip's */
    uint32_t c = 8 + 8 + 12;
    uint16_t to = 0xA100;
    if ((int8_t)rd8(v_pauseFlags) >= 0) c += 10;
    else if (c += 12 + 16, !bit8(v_pauseFlags, 0)) c += 10;
    else if (c += 12 + 16, bit8(v_padHeld, 4)) c += 10;
    else {
        c += 12 + 12;
        if (rd16(0xFF0E) == 0) {
            c += 8 + 16;
            int more = 1;
            if (bit8(v_padPressed, 2)) {
                c += 8 + 16;
                wr16(v_slowdown, (uint16_t)(rd16(v_slowdown) - 1));
                if ((int16_t)rd16(v_slowdown) >= 0) { more = 0; c += 10; }
                else { wr16(v_slowdown, 0); c += 8 + 16; }
            } else c += 10;
            if (more) {
                c += 16;
                if (bit8(v_padPressed, 3)) {
                    c += 8 + 16 + 16;
                    wr16(v_slowdown, (uint16_t)(rd16(v_slowdown) + 1));
                    if ((int16_t)(rd16(v_slowdown) - 4) >= 0) { wr16(v_slowdown, 3); c += 8 + 16; }
                    else c += 10;
                } else c += 10;
            }
        } else c += 10;
        c += 16;
        if (!bit8(v_hudFlags, 1)) {
            c += 12 + 8 * 12 + 10;
            static const uint16_t marks[] = { 0xA2, 0xC00, 0xC7F9, 0x194, 0xA2, 0, 0xC7FD, 0x1B4 };
            for (int k = 0; k < 8; k++, to = (uint16_t)(to + 2)) wr16(to, marks[k]);
        } else if (c += 10 + 12, rd16(0xFF0E) == 0) {
            c += 8 + 8 + 8 + 3 * 12 + 12 + 8 + 4;
            tile = 0x150;
            static const uint16_t first[] = { 0x150, 0xC00, 0xC7D8, 0x10C };
            for (int k = 0; k < 4; k++, to = (uint16_t)(to + 2)) wr16(to, first[k]);
            uint16_t n = (uint16_t)((rd16(v_slowdown) & 3) - 1);
            if ((int16_t)n < 0) c += 10;
            else c += 8;
            for (uint16_t x = 0x12C; (int16_t)n >= 0; n--, x = (uint16_t)(x + 8)) {
                wr16(to, tile);
                wr16((uint16_t)(to + 2), 0);
                wr16((uint16_t)(to + 4), 0xC7DB);
                wr16((uint16_t)(to + 6), x);
                to = (uint16_t)(to + 8);
                c += 8 + 3 * 12;
                if (x == 0x13C) break;
                c += 4 + ((int16_t)(n - 1) < 0 ? 10 : 8);
            }
        } else c += 10;
    }
    wr16(to, 0x80);
    wr16((uint16_t)(to + 2), 0xB00);
    wr16((uint16_t)(to + 4), 0xC6F0);
    to = (uint16_t)(to + 6);
    c += 3 * 12 + 16;
    if (bit8(v_hudFlags, 0)) { wr16(to, 1); c += 10 + 12 + 10; }
    else if (c += 8 + 12, rd8(v_messageOn) != 0) { wr16(to, 1); c += 8 + 12 + 10; }
    else { wr16(to, rom16(0x133CC + rd16(v_weaponSlot))); c += 10 + 8 + 4 + 12 + 18; }
    to = (uint16_t)(to + 2);
    wr16(to, 0x80);
    wr16((uint16_t)(to + 2), 0x300);
    wr16((uint16_t)(to + 4), tile);
    wr16((uint16_t)(to + 6), 0);
    to = (uint16_t)(to + 8);
    c += 12 + 12 + 8 + 12 + 12;
    uint16_t strip = rd16(v_hudStrip);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | strip;
    if (!strip) c += 10;
    else {
        c += 8 + 12;
        if ((int16_t)rd16(v_hudStripX) < 0) {
            wr16(v_hudStrip, 0);
            wr16(v_hudStripX, 0);
            c += 8 + 16 + 16 + 10;
        } else {
            c += 10 + 8 + 8 + 8 + 12 + 4 + 6 * (4 * 8 + 8 + 10) + 4;
            uint16_t y = 0xA0, x = (uint16_t)(0x60 + rd16(v_hudStripX));
            for (int k = 0; k < 6; k++) {
                wr16(to, y);
                wr16((uint16_t)(to + 2), 0x700);
                wr16((uint16_t)(to + 4), strip);
                wr16((uint16_t)(to + 6), x);
                to = (uint16_t)(to + 8);
                y = (uint16_t)(y + 0x20);
            }
        }
    }
    wr16(to, 0xFFFF);
    cpu_charge_insn(c + 12 + 12);                         /* move.w #-1,(a1), jmp DrawSpriteList */
    DrawSpriteList(0xFFFFA100u);
}
