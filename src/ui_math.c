/* Arithmetic the game shares, the angle of a vector, the score's packed decimal, and the
 * palette's tints (a fade's step, a flash). The angle is the scheme of gunstars' src/math.c
 * (Atan2), the BCD sum its AddBcd's, Alien Soldier's instructions throughout. */
#include "game.h"

#define ATAN_TABLE 0x0036A4u     /* 256 words, the angle of each slope up to 1 (in $10000 a turn) */

/* swap, clr.w, divu.w, lsr.w #8, add.w on the register holding `small`, the slope small / big
 * as a table index (times 2) under the remainder, the table's angle for it */
static uint16_t slope_angle(uint16_t small, uint16_t big, uint32_t *reg)
{
    uint32_t n = (uint32_t)small << 16;
    *reg = (n % big) << 16 | (uint16_t)((uint16_t)(n / big) >> 8) * 2;
    return rom16(ATAN_TABLE + (uint16_t)*reg);
}

static uint16_t atan2_angle(uint16_t dx, uint32_t *d1, uint32_t *a0)
{
    uint32_t d0;
    uint16_t dy = (uint16_t)*d1;
    *a0 = ATAN_TABLE;
    if ((int16_t)dx >= 0) {
        if (dx == 0) {
            if ((int16_t)dy < 0) return 0xC000;
            if (dy != 0) return 0x4000;
            return 0;
        }
        if (dy == 0) return 0;
        if ((int16_t)dy >= 0) {
            if (dy < dx) return slope_angle(dy, dx, d1);
            if (dy == dx) return 0x2000;
            return (uint16_t)(0x4000 - slope_angle(dx, dy, &d0));
        }
        dy = (uint16_t)-dy;
        *d1 = (*d1 & 0xFFFF0000u) | dy;
        if (dy < dx) return (uint16_t)(0 - slope_angle(dy, dx, d1));
        if (dy == dx) return 0xE000;
        return (uint16_t)(0xC000 + slope_angle(dx, dy, &d0));
    }
    dx = (uint16_t)-dx;
    if (dy == 0) return 0x8000;
    if ((int16_t)dy >= 0) {
        if (dy < dx) return (uint16_t)(0x8000 - slope_angle(dy, dx, d1));
        if (dy == dx) return 0x6000;
        return (uint16_t)(0x4000 + slope_angle(dx, dy, &d0));
    }
    dy = (uint16_t)-dy;
    *d1 = (*d1 & 0xFFFF0000u) | dy;
    if (dy < dx) return (uint16_t)(0x8000 + slope_angle(dy, dx, d1));
    if (dy == dx) return 0xA000;
    return (uint16_t)(0xC000 - slope_angle(dx, dy, &d0));
}

/* Atan2's time by its instructions, the rts in (lea (d16,pc) 8, nop 4, tst.w 4, a bcc.w 10
 * taken, 12 not, beq.s 10 or 8, a divided path swap, clr.w, divu.w, lsr.w #8 22, add.w, then
 * add.w or sub.w (d8,a0,Dn) 14, its constant clr.w 4 or move.w #imm 8) */
static uint32_t atan2_cycles(uint16_t dx, uint16_t dy)
{
    uint32_t c = 16;
    if ((int16_t)dx >= 0) {
        c += 12;
        if (dx == 0) {
            c += 12 + 4;
            if ((int16_t)dy < 0) return c + 10 + 8 + 16;
            if (dy != 0) return c + 12 + 10 + 8 + 16;
            return c + 12 + 12 + 4 + 16;
        }
        c += 10 + 4;
        if (dy == 0) return c + 10 + 4 + 16;
        c += 8;
        if ((int16_t)dy >= 0) {
            c += 12 + 4;
            if (dy < dx) return c + 10 + 4 + 4 + 4 + divu_cycles((uint32_t)dy << 16, dx) + 22 + 4 + 14 + 16;
            if (dy == dx) return c + 12 + 12 + 8 + 16;
            return c + 12 + 10 + 8 + 4 + 4 + divu_cycles((uint32_t)dx << 16, dy) + 22 + 4 + 14 + 16;
        }
        dy = (uint16_t)-dy;
        c += 10 + 4 + 4;
        if (dy < dx) return c + 10 + 4 + 4 + 4 + divu_cycles((uint32_t)dy << 16, dx) + 22 + 4 + 14 + 16;
        if (dy == dx) return c + 12 + 12 + 8 + 16;
        return c + 12 + 10 + 8 + 4 + 4 + divu_cycles((uint32_t)dx << 16, dy) + 22 + 4 + 14 + 16;
    }
    dx = (uint16_t)-dx;
    c += 10 + 4 + 4;
    if (dy == 0) return c + 10 + 8 + 16;
    c += 12;
    if ((int16_t)dy >= 0) c += 12 + 4;
    else { dy = (uint16_t)-dy; c += 10 + 4 + 4; }
    if (dy < dx) return c + 10 + 8 + 4 + 4 + divu_cycles((uint32_t)dy << 16, dx) + 22 + 4 + 14 + 16;
    if (dy == dx) return c + 12 + 12 + 8 + 16;
    return c + 12 + 10 + 8 + 4 + 4 + divu_cycles((uint32_t)dx << 16, dy) + 22 + 4 + 14 + 16;
}

/* $003580. The angle of (dx, dy) (dy the low word of *d1), 0 along +x, $4000 along +y, a turn
 * $10000 (d2.w). *d1 is left as the 68k leaves its d1 (negated when dy < 0, the divided register
 * when dy is the smaller), *a0 the table's address. */
uint16_t Atan2(uint16_t dx, uint32_t *d1, uint32_t *a0)
{
    cpu_charge_insn(atan2_cycles(dx, (uint16_t)*d1));
    uint16_t angle = atan2_angle(dx, d1, a0);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | angle;
    return angle;
}

/* $00355A. The angle of (dx, dy) as one of 256 directions, times 2. */
uint16_t AngleIndex(uint16_t dx, uint32_t *d1, uint32_t *a0)
{
    /* charged by instruction, bsr.s 18, then asr.w #7 20, andi.w #, rts (the fit was 18, 44) */
    cpu_charge_insn(18);
    uint16_t index = (uint16_t)((int16_t)Atan2(dx, d1, a0) >> 7) & 0x1FE;
    cpu_charge_insn(20 + 8 + 16);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | index;
    return index;
}

/* $00354A. The direction from the object to the player's centre, as AngleIndex. */
uint16_t AngleToPlayer(uint16_t obj, uint32_t *d1, uint32_t *a0)
{
    cpu_charge_insn(12 + 12 + 12 + 12);   /* by instruction, on into AngleIndex (the fit was 48) */
    uint16_t dx = (uint16_t)(rd16(v_playerX) - rd16((uint16_t)(obj + 0x10)));
    *d1 = (*d1 & 0xFFFF0000u) | (uint16_t)(rd16(v_playerY) - rd16((uint16_t)(obj + 0x14)));
    return AngleIndex(dx, d1, a0);
}

/* abcd, as the oracle's core has it, two BCD bytes and X (gunstars' src/math.c) */
uint8_t Abcd(uint8_t a, uint8_t b, int *x)
{
    unsigned r = (a & 0x0F) + (b & 0x0F) + (unsigned)*x;
    if (r > 9) r += 6;
    r += (a & 0xF0) + (b & 0xF0);
    *x = r > 0x99;
    if (*x) r -= 0xA0;
    return (uint8_t)r;
}

/* $003954. Points (8 BCD digits) added to the score while v_timer is not 0, 99,999,999 at
 * most. The points go through $FFA006 (the byte before them cleared). */
void AddScore(uint32_t points)
{
    if (!rd16(v_timer)) return;
    wr8(0xA005, 0);
    wr32(0xA006, points);
    int x = 0;
    for (int i = 3; i >= 0; i--)
        wr8((uint16_t)(v_score + i), Abcd(rd8((uint16_t)(v_score + i)), rd8((uint16_t)(0xA006 + i)), &x));
    if (x) wr32(v_score, 0x99999999);
}

/* $003B9A. A colour (0BGR) with the levels added to the components `which` names (bit 15 red,
 * bit 14 green, bit 13 blue), each kept within 0 and 14, r as is, g times 16, b times 256. */
uint16_t TintColour(uint16_t colour, uint16_t which, uint16_t red, uint16_t green, uint16_t blue)
{
    /* charged by instruction (the 68000's times), 20, a component left alone 20, one changed 34
     * and its clamp (22 under 0, 28 within, 30 or 34 past) and 12, the median was 228 */
    uint32_t cy = 4 + 16;
    int16_t c;
    if (which & 0x8000) {
        c = (int16_t)((colour & 0x00E) + red);
        cy += 34 + 12;
        if (c < 0) { c = 0; cy += 22; }
        else if (c >= 0x00F) { c = 0x00E; cy += 30; }
        else cy += 28;
        colour = (uint16_t)((colour & 0xFFF0) | (uint16_t)c);
    } else cy += 20;
    if (which & 0x4000) {
        c = (int16_t)((colour & 0x0E0) + green);
        cy += 34 + 12;
        if (c < 0) { c = 0; cy += 22; }
        else if (c >= 0x0E1) { c = 0x0E0; cy += 34; }
        else cy += 28;
        colour = (uint16_t)((colour & 0xFF0F) | (uint16_t)c);
    } else cy += 20;
    if (which & 0x2000) {
        c = (int16_t)((colour & 0xE00) + blue);
        cy += 34 + 12;
        if (c < 0) { c = 0; cy += 22; }
        else if (c >= 0xE01) { c = 0xE00; cy += 34; }
        else cy += 28;
        colour = (uint16_t)((colour & 0xF0FF) | (uint16_t)c);
    } else cy += 20;
    cpu_charge_insn(cy);
    return colour;
}

/* $003B66. A level as TintColour's three, red, green (times 16), blue (times 256). */
void TintLevels(uint16_t level, uint16_t *red, uint16_t *green, uint16_t *blue)
{
    *red = level;
    *green = (uint16_t)(level << 4);
    *blue = (uint16_t)(level << 8);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | *green;
}

/* $0039AA. A fade's step, while v_fadeMode is not 0, v_fadeLevel moves by 2 towards its end
 * (bit 15 of the mode, brighter, else darker, bit 1, towards white, else back to the colours),
 * on the components v_fadeComponents takes in turn (blue, then green, then red), the whole
 * palette from its copy at $FFE380. At the end the mode is cleared and v_fadeComponents gets
 * bit 0 (back) or bit 1 (white). Bit 2 of v_fadeFlags, in white fades, a step every 4 frames. */
void FadeStep(void)
{
    /* charged by instruction (the 68000's times, TintColour's bsr.w 18 here, its time its own),
     * the median was 38 (no fade), a fading frame's own time is about 3,170 */
    uint16_t mode = rd16(v_fadeMode);
    if (!mode) { cpu_charge_insn(12 + 10 + 16); return; }
    uint32_t c = 12 + 12 + 4 + 12 + 8 + 10;
    int16_t step = 0;
    uint16_t quarter = rd16(v_vblankCount) & 3;
    if (!(mode & 2)) {
        c += 8 + 16;
        if (rd8(v_fadeFlags) & 1) { c += 10; goto back; }
        c += 8 + 4;
        if ((int16_t)mode < 0) {
            c += 8 + 12;
            if (!rd16(v_fadeLevel)) { c += 10; goto back; }
            c += 8 + 4 + 10;
            step = -2;
        } else {
            c += 10 + 12;
            if ((int16_t)rd16(v_fadeLevel) >= 0) { c += 8; goto back; }
            c += 10 + 4 + 10;
            step = 2;
        }
    } else {
        c += 10 + 16;
        if (rd8(v_fadeFlags) & 2) { c += 10; goto white; }
        c += 8 + 4;
        if ((int16_t)mode < 0) {
            c += 8 + 16;
            if ((int16_t)(uint16_t)(rd16(v_fadeLevel) - 0x10) >= 0) { c += 10; goto white; }
            c += 8 + 16;
            if (!(rd8(v_fadeFlags) & 4)) c += 10 + 4 + 10;
            else if (!quarter) c += 8 + 4 + 8 + 4 + 10;   /* (never ran, from the listing) */
            else c += 8 + 4 + 10;
            if (!(rd8(v_fadeFlags) & 4) || !quarter) step = 2;
        } else {
            c += 10 + 16;
            if ((int16_t)(uint16_t)(rd16(v_fadeLevel) - 0xFFF0) < 0) { c += 8; goto white; }
            c += 10 + 16;
            if (!(rd8(v_fadeFlags) & 4)) c += 10 + 4;
            else if (!quarter) c += 8 + 4 + 8 + 4;        /* (never ran, from the listing) */
            else c += 8 + 4 + 10;
            if (!(rd8(v_fadeFlags) & 4) || !quarter) step = -2;
        }
    }
    uint16_t level = rd16(v_fadeLevel), r = level, g = level, b = level, next;
    uint16_t at = rd16(v_fadeComponents);
    c += 8 + 8 + 12 + 12 + 12 + 8;
    if (at == 0xE000) {
        c += 8 + 8 + 4 + 10;
        next = 0x8000;
        b = (uint16_t)(b + step);
    } else if (at == 0x8000) {
        c += 10 + 8 + 8 + 8 + 4 + 4 + 10;
        next = 0xC000;
        b = (uint16_t)(b + step);
        g = (uint16_t)(g + step);
    } else {
        c += 10 + 8 + 10 + 8 + 4 + 4 + 4 + 16;
        next = 0xE000;
        b = (uint16_t)(b + step);
        g = (uint16_t)(g + step);
        r = (uint16_t)(r + step);
        wr16(v_fadeLevel, (uint16_t)(rd16(v_fadeLevel) + step));
    }
    wr16(v_fadeComponents, next);
    g = (uint16_t)(g << 4);
    b = (uint16_t)(b << 8);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | g;
    c += 12 + 14 + 22 + 8 + 4;
    for (int i = 0; i < 64; i++) {                        /* (paid before each bsr.w, as the cartridge runs) */
        cpu_charge_insn(c + 8 + 18);
        c = 8 + 10;                                       /* move.w, dbf (the median's 10 on the last too) */
        wr16((uint16_t)(v_palette + 2 * i), TintColour(rd16((uint16_t)(v_palette + 0x80 + 2 * i)), 0xE000, r, g, b));
    }
    cpu_charge_insn(c + 4 + 16);
    return;
back:
    cpu_charge_insn(c + 16 + 16 + 20 + 16);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeMode, 0);
    set8(v_fadeComponents, 0);
    return;
white:
    cpu_charge_insn(c + 16 + 16 + 20 + 16);
    wr16(v_fadeLevel, 0xFFF4);
    wr16(v_fadeMode, 0);
    set8(v_fadeComponents, 1);
}

/* $003AE4. A flash's level (d0) and components (d7), 14 on all on the frames v_gameFrames is a
 * multiple of 128 while bit 2 of $FFFF09 is clear, otherwise 6 to 9 on red, or (off the
 * multiples of 32, when the seed's top two bits are not 0) -8 to -11 on green and blue. */
uint16_t FlashLevel(uint16_t *which)
{
    uint16_t level = 14;
    *which = 0xE000;
    if (!(rd16(v_gameFrames) & 0x7F) && !(rd8(v_random + 1) & 4)) return level;
    level = (uint16_t)((rd8(v_random + 1) & 3) + 6);
    *which = 0x8000;
    if (!(rd16(v_gameFrames) & 0x1F)) return level;
    if (!(rd8(v_random) & 3)) return level;
    level = (uint16_t)(-level - 2);
    *which = 0x6000;
    return level;
}

/* $003B32. count + 1 colours from pal + $80 to pal, tinted. */
void TintColours(uint16_t level, uint16_t count, uint16_t which, uint16_t pal)
{
    /* charged by instruction (the 68000's times, TintLevels' and TintColour's their own), each
     * part where it runs, 34, a colour 44, 20 out, the median, 768, was a short call's */
    uint16_t r, g, b;
    cpu_charge_insn(4 + 8 + 18);
    TintLevels(level, &r, &g, &b);
    uint16_t from = (uint16_t)(pal + 0x80);
    cpu_charge_insn(4);
    do {
        cpu_charge_insn(8 + 18);
        wr16(pal, TintColour(rd16(from), which, r, g, b));
        cpu_charge_insn(8 + (count ? 10 : 14));
        pal += 2;
        from += 2;
    } while (count-- != 0);
    cpu_charge_insn(16);
}

/* $003B28. The whole palette from its copy, tinted. */
void TintPalette(uint16_t level)
{
    TintColours(level, 63, 0xE000, v_palette);
}

/* $003ABA. A flash on palette line 1's colours 1-15, but colours 6 and 10 of lines 0 and 2
 * ($FFE36C, $FFE3EC) kept as they were. */
void FlashLine1(void)
{
    /* charged by instruction, paid before each call (bsr.s 18, move.w abs.w,abs.w 20), the fit
     * was 146, all but 18 of it after the calls */
    cpu_charge_insn(18);
    uint16_t which, level = FlashLevel(&which);
    wr16(0x8040, rd16((uint16_t)(v_palette + 0xEC)));
    wr16(0x8042, rd16((uint16_t)(v_palette + 0x6C)));
    cpu_charge_insn(20 + 20 + 8 + 4 + 18);
    TintColours(level, 14, which, (uint16_t)(v_palette + 0x62));
    wr16((uint16_t)(v_palette + 0xEC), rd16(0x8040));
    wr16((uint16_t)(v_palette + 0x6C), rd16(0x8042));
    cpu_charge_insn(20 + 20 + 16);
}

/* $003ADE. A flash on the colours a list names (a count less one, then their addresses). */
void FlashList(uint32_t list)
{
    /* charged by instruction, paid before each call (bsr.s, bra.w, move.w (a4)+, bsr.w, a colour
     * movea.w (a4)+ 8, move.w d16(a0) 12, bsr.w, move.w d6,(a0), dbf), the fit was 876, all but
     * 18 of it after the calls */
    cpu_charge_insn(18);
    uint16_t which, level = FlashLevel(&which);
    uint16_t count = bus_rd16(list), r, g, b;
    list += 2;
    cpu_charge_insn(10 + 8 + 18);
    TintLevels(level, &r, &g, &b);
    uint32_t c = 4;
    do {
        uint16_t at = bus_rd16(list);
        list += 2;
        cpu_charge_insn(c + 8 + 12 + 18);
        wr16(at, TintColour(rd16((uint16_t)(at + 0x80)), which, r, g, b));
        c = 8 + (count ? 10 : 14);
    } while (count-- != 0);
    cpu_charge_insn(c + 16);
}

/* $003C0E. No flash, its timer and requests cleared. */
void FlashReset(void)
{
    wr16(v_flashTimer, 0);
    clr8(v_flashFlags, 0);
    clr8(v_flashFlags, 3);
}

/* $003C26. A hit's flash on the colours a list names (a count less one, then their addresses)
 * bit 0 of v_flashFlags starts it at 10 (25 with bit 3), 5 less each frame, the colours that
 * much brighter than their copies at +$80. */
void FlashColours(uint32_t list)
{
    /* charged by instruction (the 68000's times, it was 96, and 189 a colour), moveq three
     * times, tst.w, bne.s, with no timer bclr and beq.w (out, or the timer 10, bclr, beq.w and
     * 25), moveq, subq.w, beq.s, move.w, the steps' shifts, a colour's three clamps, bclr, rts */
    reg_d2 = 0;
    uint32_t c = 12 + 12;
    if (!rd16(v_flashTimer)) {
        c += 8 + 20;
        if (!bit8(v_flashFlags, 0)) { cpu_charge_insn(c + 10 + 16); return; }
        clr8(v_flashFlags, 0);
        wr16(v_flashTimer, 10);
        c += 12 + 16 + 20;
        if (bit8(v_flashFlags, 3)) {
            clr8(v_flashFlags, 3);
            wr16(v_flashTimer, 0x19);
            c += 12 + 16;
        } else c += 10;
    } else c += 10;
    uint16_t r = 0;
    wr16(v_flashTimer, (uint16_t)(rd16(v_flashTimer) - 5));
    c += 4 + 16;
    if (rd16(v_flashTimer)) { r = rd16(v_flashTimer); c += 8 + 12; } else c += 10;
    reg_d2 = r;
    uint16_t g = (uint16_t)(r << 4) & 0xFFE0;
    uint16_t b = (uint16_t)(g << 4) & 0xFE00;
    uint16_t count = bus_rd16(list);
    list += 2;
    c += 4 + 14 + 8 + 4 + 14 + 8 + 8 + 20 + 16 + 4;      /* the shifts, move.w (a2)+, bclr, rts, the last dbf */
    do {
        uint16_t at = bus_rd16(list), col = rd16((uint16_t)(at + 0x80));
        int16_t x;
        list += 2;
        c += 94;
        x = (int16_t)((col & 0x00E) + r);
        c += x < 0 ? 22 : x >= 0x00F ? 30 : 28;
        uint16_t out = x < 0 ? 0 : x >= 0x00F ? 0x00E : (uint16_t)x;
        x = (int16_t)((col & 0x0E0) + g);
        c += x < 0 ? 22 : x >= 0x0E1 ? 34 : 28;
        out |= x < 0 ? 0 : x >= 0x0E1 ? 0x0E0 : (uint16_t)x;
        x = (int16_t)((col & 0xE00) + b);
        c += x < 0 ? 22 : x >= 0xE01 ? 34 : 28;
        out |= x < 0 ? 0 : x >= 0xE01 ? 0xE00 : (uint16_t)x;
        wr16(at, out);
    } while (count-- != 0);
    clr8(v_flashFlags, 0);
    cpu_charge_insn(c);
}

/* $003C20. FlashColours on the default list. */
void FlashColoursDefault(void)
{
    FlashColours(0x003DF4);
}

/* $003C08. FlashReset, and the default list's address left in a2. */
uint32_t FlashResetList(void)
{
    FlashReset();
    return 0x003DF4;
}

/* $003564. AngleToPlayer for the object a0. */
uint16_t AngleToPlayerFrom(uint16_t obj, uint32_t *d1)
{
    uint32_t a0;
    return AngleToPlayer(obj, d1, &a0);
}

/* $008618. The sine table's (at $1B494) value at the angle (times 2) in *d1, and its value a
 * quarter turn on returned. */
uint16_t SinCos(uint16_t angle, uint16_t *d1)
{
    *d1 = rom16(0x01B494 + (uint32_t)(int32_t)(int16_t)angle);
    angle = (uint16_t)(angle + 0x80) & 0x1FE;
    return rom16(0x01B494 + angle);
}
