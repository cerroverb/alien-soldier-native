/* The palette's cycles and effects in a stage, colours that change with v_gameFrames (lights,
 * water, flames), tints over the whole palette or over a list of colours. Each writes the
 * colour and its copy $80 bytes on (the copy the fades start from). */
#include "game.h"

#define FRAMES_LO (v_gameFrames + 1)     /* v_gameFrames' low byte, bit 0, the odd frames */

/* both the colour and its copy */
static void set_colour(uint16_t at, uint16_t c)
{
    wr16(at, c);
    wr16((uint16_t)(at + 0x80), c);
}

/* $003E5A. The colours a list names (at *list, a count less one, then their addresses), each
 * from its copy with the level added to all three components (0 to 14), *list left after it. */
/* one component of a colour with a change added, kept within 0 and `top` (its field's mask),
 * the 68000's time of the clamp, 22 under 0, 28 within, `over` past */
static uint16_t tint_part(uint16_t colour, uint16_t mask, uint16_t add, uint16_t top, uint32_t over, uint32_t *c)
{
    int16_t v = (int16_t)((colour & mask) + add);
    if (v < 0) { v = 0; *c += 22; }
    else if (v > (int16_t)top) { v = (int16_t)top; *c += over; }
    else *c += 28;
    uint16_t nibble = mask == 0x00E ? 0x00F : mask == 0x0E0 ? 0x0F0 : 0xF00;
    return (uint16_t)((colour & (uint16_t)~nibble) | (uint16_t)v);
}

/* the list's colours tinted, TintColour's code inline as the 68k has it (no call), `timed`
 * charges its instructions (TintList's loop, 36 to the first clamp, 28 between, 30 after) */
static void tint_list(uint32_t *list, uint16_t red, uint16_t green, uint16_t blue, int timed)
{
    uint32_t c = 8 + 4 + 16;                              /* move.w (a2)+,d5, the last dbf, rts */
    uint16_t count = bus_rd16(*list);
    *list += 2;
    do {
        uint16_t at = bus_rd16(*list);
        *list += 2;
        uint16_t col = rd16((uint16_t)(at + 0x80));
        c += 36 + 28 + 28 + 30;
        col = tint_part(col, 0x00E, red, 0x00E, 30, &c);
        col = tint_part(col, 0x0E0, green, 0x0E0, 34, &c);
        col = tint_part(col, 0xE00, blue, 0xE00, 34, &c);
        wr16(at, col);
    } while (count-- != 0);
    if (timed) cpu_charge_insn(c);
}

void TintList(uint16_t level, uint32_t *list)
{
    /* charged by instruction (the 68000's times, TintLevels' its own), the median was 1,896 */
    uint16_t red, green, blue;
    cpu_charge_insn(18);
    TintLevels(level, &red, &green, &blue);
    tint_list(list, red, green, blue, 1);
}

/* ($003E5E, inside TintList) The colours the list names, each from its copy with the three
 * components' changes added (red in bits 1-3, green in 5-7, blue in 9-11), clamped. Its time is
 * its caller's (no routine of its own on the oracle). */
void TintListBy(uint32_t *list, uint16_t red, uint16_t green, uint16_t blue)
{
    tint_list(list, red, green, blue, 0);
}

/* one component's step towards the target's, 1 when it moved */
static uint16_t step_towards(uint16_t c, uint16_t target, uint16_t step, uint16_t *moved)
{
    if (c == target) return c;
    *moved = 1;
    return (int16_t)(uint16_t)(c - target) < 0 ? (uint16_t)(c + step) : (uint16_t)(c - step);
}

/* $003F3E. The colours a list names (as TintList's) a step nearer the colour `target`, each
 * component by one level, the colour and its copy, whether any moved (!Z). */
int FadeListTowards(uint16_t target, uint32_t *list)
{
    uint16_t moved = 0;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (target & 0xE00);
    uint16_t count = bus_rd16(*list);
    *list += 2;
    do {
        uint16_t at = bus_rd16(*list), c = rd16((uint16_t)(at + 0x80)), out;
        *list += 2;
        out = step_towards(c & 0x00E, target & 0x00E, 2, &moved);
        out |= step_towards(c & 0x0E0, target & 0x0E0, 0x20, &moved);
        out |= step_towards(c & 0xE00, target & 0xE00, 0x200, &moved);
        set_colour(at, out);
    } while (count-- != 0);
    return moved != 0;
}

/* $003FB6. The colours a list names (as TintList's) each a step nearer its own target, the
 * words at `colours` in order, each component by one level, the colour and its copy, whether
 * any moved (!Z). Reached by jmp from the bosses' fades. */
int FadeListToColours(uint32_t list, uint32_t colours)
{
    uint16_t moved = 0;
    uint16_t count = bus_rd16(list);
    list += 2;
    do {
        uint16_t at = bus_rd16(list), c = rd16((uint16_t)(at + 0x80)), target = bus_rd16(colours), out;
        list += 2;
        colours += 2;
        reg_d2 = (reg_d2 & 0xFFFF0000u) | (target & 0xE00);
        out = step_towards(c & 0x00E, target & 0x00E, 2, &moved);
        out |= step_towards(c & 0x0E0, target & 0x0E0, 0x20, &moved);
        out |= step_towards(c & 0xE00, target & 0xE00, 0x200, &moved);
        set_colour(at, out);
    } while (count-- != 0);
    return moved != 0;
}

/* $004030. The whole palette from its copy, darkened by v_tintLevel / 16 - 14 on the components
 * v_tintFlags' bits 5-7 name (red, green, blue, the others by 14), the level then less
 * v_tintSpeed, down to 0. */
void TintByLevel(void)
{
    uint16_t level = (uint16_t)(((int16_t)rd16(v_tintLevel) >> 4) + 0xFFF2);
    uint16_t red = (uint16_t)-14, green = 0xFF20, blue = 0xF200;
    /* charged by instruction (the 68000's times), paid before each call, the fit was 3124, all
     * but 234 of it after the calls */
    uint32_t c = 12 + 14 + 8 + 4 + 8 + 8 + 16 + 16 + 16 + 8 + 8 + 8 + 8;   /* the start, the three btst, the loop's setup */
    if (bit8(v_tintFlags, 5)) { red = level; c += 8 + 4; } else c += 10;
    if (bit8(v_tintFlags, 6)) { green = (uint16_t)(level << 4); c += 8 + 4 + 14; } else c += 10;
    if (bit8(v_tintFlags, 7)) { blue = (uint16_t)(level << 8); c += 8 + 4 + 22; } else c += 10;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | green;
    for (int i = 0; i < 64; i++) {
        cpu_charge_insn(c + 8 + 18);                      /* move.w (a1)+, jsr (d16,pc) */
        wr16((uint16_t)(v_palette + 2 * i), TintColour(rd16((uint16_t)(v_palette + 0x80 + 2 * i)), 0xE000, red, green, blue));
        c = 8 + 10;                                       /* move.w d6,(a0)+, dbf */
    }
    c += 4 + 4 + 12 + 16;                                 /* (dbf expired), moveq, move.b, sub.w d0,abs.w */
    wr16(v_tintLevel, (uint16_t)(rd16(v_tintLevel) - rd8(v_tintSpeed)));
    if ((int16_t)rd16(v_tintLevel) < 0) { wr16(v_tintLevel, 0); c += 8 + 16; } else c += 10;
    cpu_charge_insn(c + 16);
}

/* $00410A. No cycle. */
void CycleNone(void)
{
}

/* $0040E8. Colour 15 of line 1 by v_gameFrames (a table of 8, a level darker on frames with bit
 * 1 clear), returns the colour (d0). */
uint16_t CycleLight(void)
{
    /* charged by instruction (move.w abs.w 12, asr.w #2 10, andi.w, move.w (d8,pc,d0.w) 14,
     * btst #,abs.w 16, bne.s 10 or 8 and subq.w, movea.w, the two move.w, rts) */
    cpu_charge_insn(12 + 10 + 8 + 14 + 16 + (rd8(FRAMES_LO) & 2 ? 10 : 8 + 4) + 8 + 8 + 12 + 16);
    uint16_t c = rom16(0x00410C + (uint16_t)(((int16_t)rd16(v_gameFrames) >> 2) & 0xE));
    if (!(rd8(FRAMES_LO) & 2)) c = (uint16_t)(c - 2);
    wr16((uint16_t)(v_palette + 0x3E), c);
    wr16((uint16_t)(v_palette + 0xBE), c);
    return c;                                    /* (d0, as the 68k leaves it) */
}

/* $0040C0. Colours 14 and 15 of line 0, brighter on odd frames, then CycleLight. */
uint16_t CycleBlink(void)
{
    /* charged by instruction (the two move.w #, btst #,abs.w, bne.s (the two move.w #), movea.w,
     * the four moves), on into CycleLight, which charges its own */
    cpu_charge_insn(8 + 8 + 16 + (rd8(FRAMES_LO) & 1 ? 10 : 8 + 8 + 8) + 8 + 12 + 8 + 12 + 8);
    uint16_t c0 = 0x8CE, c1 = 0x6AE;
    if (!(rd8(FRAMES_LO) & 1)) {
        c0 = 0x08E;
        c1 = 0x04E;
    }
    set_colour((uint16_t)(v_palette + 0x1C), c0);
    set_colour((uint16_t)(v_palette + 0x1E), c1);
    return CycleLight();
}

/* $00411C. Colour 6 of line 0, by odd and even frames. */
uint16_t CycleAlternate(void)
{
    uint16_t c = (rd8(FRAMES_LO) & 1) ? 0x480 : 0x4C0;
    wr16((uint16_t)(v_palette + 0x0C), c);
    return c;
}

/* $004132. Colours 10 and 11 of line 0 from a pair of two by v_gameFrames, while v_paletteTimer
 * counts down, then the first pair and the cycle off. */
uint16_t CycleTimed(void)
{
    uint16_t i = (uint16_t)(rd16(v_gameFrames) << 2) & 4;
    wr16(v_paletteTimer, (uint16_t)(rd16(v_paletteTimer) - 1));
    if ((int16_t)rd16(v_paletteTimer) < 0) {
        wr16(v_paletteCycle, 0);
        i = 0;
    }
    wr16((uint16_t)(v_palette + 0x14), rom16(0x004156 + i));
    wr16((uint16_t)(v_palette + 0x16), rom16(0x004158 + i));
    return i;
}

/* $00415E. Six colours of line 1 from one of two sets, by odd and even frames. */
void CycleSets(void)
{
    uint32_t set = (rd8(FRAMES_LO) & 1) ? 0x004190 : 0x00419C;
    static const uint8_t at[6] = { 0x0A, 0x0C, 0x0E, 0x10, 0x14, 0x16 };
    for (int i = 0; i < 6; i++) wr16((uint16_t)(v_palette + 0x20 + at[i]), rom16(set + 2 * (uint32_t)i));
}

/* $0041A8. Colours by v_gameFrames, unless v_paletteTimer's bits say not, bit 2 clear, colour 14
 * of line 1 and colours 4-6 of line 1, bit 1 clear, colour 13 (bit 0 set) or 14 of line 0. */
uint16_t CycleFlames(void)
{
    uint16_t frames = rd16(v_gameFrames), timer = rd16(v_paletteTimer), d0 = frames;
    uint16_t i1 = (uint16_t)((int16_t)frames >> 1) & 0xE;
    uint16_t i2 = (uint16_t)((int16_t)frames >> 2) & 0xE;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | i2;
    if (!(timer & 4)) {
        set_colour((uint16_t)(v_palette + 0x3C), rom16(0x00423C + i2));
        uint16_t i = (uint16_t)(frames << 1) & 2;
        d0 = i;
        set_colour((uint16_t)(v_palette + 0x28), rom16(0x00424C + i));
        set_colour((uint16_t)(v_palette + 0x2A), rom16(0x004250 + i));
        set_colour((uint16_t)(v_palette + 0x2C), rom16(0x004254 + i));
    }
    if (timer & 2) return d0;
    if (timer & 1) set_colour((uint16_t)(v_palette + 0x1C), rom16(0x00422C + i1));
    else set_colour((uint16_t)(v_palette + 0x1A), rom16(0x00422C + i1));
    return d0;
}

/* $004258. Colour 1 and colours 6-11 of line 0, on odd frames from their copies, on even frames
 * a fixed set. */
void CycleFixed(void)
{
    static const uint16_t set[6] = { 0xCEE, 0xCCA, 0xC88, 0xA62, 0x820, 0x600 };
    uint16_t at = (uint16_t)(v_palette + 2);
    if (!(rd8(FRAMES_LO) & 1)) {
        wr16(at, 0x200);
        for (int i = 0; i < 6; i++) wr16((uint16_t)(v_palette + 0x0C + 2 * i), set[i]);
        return;
    }
    wr16(at, rd16((uint16_t)(at + 0x80)));
    for (int i = 0; i < 6; i++) {
        at = (uint16_t)(v_palette + 0x0C + 2 * i);
        wr16(at, rd16((uint16_t)(at + 0x80)));
    }
}

/* cycle 8 ($0042E2, reached only through the table), colours 2, 14 and 15 of line 0, fixed on
 * even frames, from their copies on odd ones */
static void cycle_42E2(void)
{
    if (!(rd8(FRAMES_LO) & 1)) {
        wr16((uint16_t)(v_palette + 0x04), 0xEEE);
        wr16((uint16_t)(v_palette + 0x1C), 0x800);
        wr16((uint16_t)(v_palette + 0x1E), 0xE64);
        return;
    }
    wr16((uint16_t)(v_palette + 0x04), rd16((uint16_t)(v_palette + 0x84)));
    wr16((uint16_t)(v_palette + 0x1C), rd16((uint16_t)(v_palette + 0x9C)));
    wr16((uint16_t)(v_palette + 0x1E), rd16((uint16_t)(v_palette + 0x9E)));
}

/* $0042A4. Colour 15 of line 1 a level of green on (wrapping), colour 14 from a table of 16. */
uint16_t CycleGreen(void)
{
    uint16_t at = (uint16_t)(v_palette + 0x3E);
    wr16(at, (uint16_t)(rd16(at) + 0x10));
    wr16(at, rd16(at) & 0xF0);
    uint16_t i = (uint16_t)(((int16_t)rd16(v_gameFrames) >> 2) & 0x1E);
    wr16((uint16_t)(v_palette + 0x3C), rom16(0x0042C2 + i));
    return i;
}

/* $004094. The stage's palette cycle (v_paletteCycle, through the table at $40AC), unless bit 7
 * of v_paletteOff. Returns d0 as the 68k leaves it, d0 as given when off, else the cycle's index,
 * or what the cycle left in it. */
uint16_t PaletteCycle(uint16_t d0)
{
    /* charged by instruction (tst.b abs.w 12, bpl.s, move.w, movea.w (d8,pc,d0.w) 14, adda.l #
     * 16, jmp (a0) 8), paid before the cycle, which charges its own */
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 8 + 16); return d0; }
    cpu_charge_insn(12 + 10 + 12 + 14 + 16 + 8);
    uint16_t i = rd16(v_paletteCycle);
    uint32_t to = 0x0040C0 + (uint32_t)(int32_t)(int16_t)rom16(0x0040AC + (uint32_t)(int32_t)(int16_t)i);
    switch (to) {
    case 0x0040C0: return CycleBlink();
    case 0x0040E8: return CycleLight();
    case 0x00410A: CycleNone(); break;
    case 0x00411C: return CycleAlternate();
    case 0x004132: return CycleTimed();
    case 0x00415E: CycleSets(); break;
    case 0x0041A8: return CycleFlames();
    case 0x004258: CycleFixed(); break;
    case 0x0042E2: cycle_42E2(); break;
    case 0x0042A4: return CycleGreen();
    default: call68k(to); break;
    }
    return i;
}

/* $004336. The list at v_paletteList tinted by v_paletteTimer, then the list after it by minus
 * that, on even frames the timer counts down, the effect off below 0. */
void EffectPulse(void)
{
    /* charged by instruction, paid before each call (movea.l abs.w 16, move.w abs.w 12, bsr.w,
     * neg.w, btst #,abs.w 16, subq.w #,abs.w 16, clr.w abs.w 16), the fit was 126, 80 of it
     * after the calls */
    uint32_t list = rd32(v_paletteList);
    cpu_charge_insn(16 + 12 + 18);
    TintList(rd16(v_paletteTimer), &list);
    cpu_charge_insn(12 + 4 + 18);
    TintList((uint16_t)-rd16(v_paletteTimer), &list);
    if (rd8(FRAMES_LO) & 1) { cpu_charge_insn(16 + 10 + 16); return; }
    wr16(v_paletteTimer, (uint16_t)(rd16(v_paletteTimer) - 1));
    if ((int16_t)rd16(v_paletteTimer) < 0) { wr16(v_paletteEffect, 0); cpu_charge_insn(16 + 8 + 16 + 8 + 16 + 16); }
    else cpu_charge_insn(16 + 8 + 16 + 10 + 16);
}

/* $004360. TintByLevel, then CycleFlames. */
void EffectDarken(void)
{
    cpu_charge_insn(18);                                  /* bsr.w, then bra.w (the fit was 28, its bra.w charged after CycleFlames) */
    TintByLevel();
    cpu_charge_insn(10);
    CycleFlames();
}

/* $004368. The palette tinted by v_paletteLevel, one up on even frames (the effect off when it
 * reaches 0), then CycleFlames. */
void EffectBrighten(void)
{
    /* charged by instruction, paid before each call (btst #,abs.w 16, addq.w #,abs.w 16, clr.w
     * abs.w 16, move.w abs.w 12, jsr (d16,pc) 18, bra.w 10) */
    uint32_t c = 16;
    if (!(rd8(FRAMES_LO) & 1)) {
        wr16(v_paletteLevel, (uint16_t)(rd16(v_paletteLevel) + 1));
        c += 8 + 16;
        if (!rd16(v_paletteLevel)) { wr16(v_paletteEffect, 0); c += 8 + 16; } else c += 10;
    } else c += 10;
    cpu_charge_insn(c + 12 + 18);
    TintPalette(rd16(v_paletteLevel));
    cpu_charge_insn(10);
    CycleFlames();
}

/* $004316. The stage's palette effect (v_paletteEffect, through the table at $432E), unless bit
 * 7 of v_paletteOff. */
void PaletteEffect(void)
{
    /* charged by instruction (tst.b abs.w 12, bpl.s, rts 16, move.w abs.w 12, movea.w
     * (d8,pc,Xn) 14, adda.l # 16, jmp (a0) 8), the median was 74 */
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 8 + 16); return; }
    cpu_charge_insn(12 + 10 + 12 + 14 + 16 + 8);
    uint16_t i = rd16(v_paletteEffect);
    uint32_t to = 0x004336 + (uint32_t)(int32_t)(int16_t)rom16(0x00432E + (uint32_t)(int32_t)(int16_t)i);
    switch (to) {
    case 0x00410A: CycleNone(); break;
    case 0x004336: EffectPulse(); break;
    case 0x004360: EffectDarken(); break;
    case 0x004368: EffectBrighten(); break;
    default: call68k(to); break;
    }
}
