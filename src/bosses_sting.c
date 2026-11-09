/* Sunset Sting, stage 14's boss, the boss (type $1EC, the root at $C620), its core (type
 * $20C at $C680, which the sixteen limbs orbit), eight arms (type $1F0) and eight tails (type
 * $1F4) that drop at the player, and the tails' trail (type $1F8). The boss's state word holds
 * two flags in its high byte (bit 15, the state began, bit 14, its second step), the dispatch
 * takes the low byte. Six words at $9800 pass between them, the flags byte (bit 0, the limbs
 * spin, bit 7, beaten, $FF, gone), the mask of the limbs that drop (+2), the limbs' turn a
 * frame (+4). The defeat (states $12 to $18 and the limbs' ends) ran in no recorded run and is
 * ported from the listing. */
#include "game.h"

#define STING_STATES    0x042A9Cu   /* the state tables (each entry an offset from itself) */
#define ARM_STATES      0x043374u
#define TAIL_STATES     0x043572u
#define CORE_STATES     0x0438AAu
#define STING_CHUNKS    0x042AB6u   /* four chunk lists drawn in turn, by +$48 */
#define STING_FIRST     0x042BBAu   /* the chunks drawn at the start */
#define ARM_TEMPLATE    0x042BCCu   /* the arms' and the tails' type, hits and boxes */
#define TAIL_TEMPLATE   0x042BD8u
#define ARM_ARTS        0x0432FAu   /* 16 arts round the turn */
#define TAIL_ARTS       0x04331Au
#define CORE_ARTS       0x043892u   /* three arts by +6 */
#define TAIL_RATES      0x043616u   /* the frames between the tails' radius steps, by the difficulty */
#define SINE_B          0x01B494u   /* the second sine table (SinCos's) */
#define STING_FLAGS     0x9800u     /* the shared words */
#define STING_MASK      0x9802u
#define STING_TURN      0x9804u
#define STING_LINES     0x9810u     /* the lines' x's, $190 bytes built down from $99A0 */
#define STING_LINES_END 0x99A0u
#define STING_COLUMNS   0x9C00u     /* the columns' values, built down from $9CE0 */
#define STING_COLS_END  0x9CE0u
#define HSCROLL         0xE400u     /* the horizontal scroll table (v_hscrollSrc) */
#define ROOT            0xC620u     /* the boss */
#define CORE            0xC680u     /* its core */
#define VDP_REG0        (v_vdpRegs + 1u)        /* the registers' values as written */
#define VDP_REG_B       (v_vdpRegs + 0x17u)
#define PLAYER_X        (PLAYER_OBJ + 0x10u)

/* ---- the helpers all its objects share ($0428A0-$042A0E) ---- */

/* $042882. The sines of the angle d0 (a turn of $400), d1 its own, d0 a quarter on. */
uint16_t StingSinCos(uint16_t angle, uint16_t *d1)
{
    uint16_t at = (uint16_t)(angle >> 1) & 0x1FE;
    *d1 = rom16(SINE_B + at);
    at = (uint16_t)(at + 0x80) & 0x1FE;
    return rom16(SINE_B + at);
}

/* $0428A0. The sines times the scale d2, d0 the quarter on, d1 the angle's own. */
uint32_t StingVector(uint16_t angle, uint16_t scale, uint32_t *d1)
{
    uint16_t s1;
    uint16_t s0 = StingSinCos(angle, &s1);
    *d1 = (uint32_t)((int32_t)(int16_t)s1 * (int16_t)scale);
    return (uint32_t)((int32_t)(int16_t)s0 * (int16_t)scale);
}

/* $0428A8. The speeds cleared, d0 0. */
uint32_t StingStop(uint16_t obj)
{
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
    return 0;
}

/* $0428B4. Z when the object is out of the arena, its x in the stage $100 or more from $780,
 * or its y $A0 or more from $F0 (d0 0, else d0 is its distance from y $F0, Z clear even at 0
 * the compare's flags). */
int StingOut(uint16_t obj)
{
    uint16_t d0 = (uint16_t)(rd16(v_camX) + rd16(obj + 0x10) - 0x780);
    if ((int16_t)d0 < 0) d0 = (uint16_t)-d0;
    if (d0 >= 0x100) return 1;
    d0 = (uint16_t)(rd16(obj + 0x14) - 0xF0);
    if ((int16_t)d0 < 0) d0 = (uint16_t)-d0;
    return d0 >= 0xA0;
}

/* $0428E0. The scroll tables from the core's x. Gone ($FF), the first line's x $60. While
 * the limbs spin (bit 0), the lines' x's from $99A0 down, 44 the core's then 56 bending by
 * +$58 (its change a sixteenth of itself each line), the last the boss's x, plane B's y $AC
 * above the boss's y, the scroll table from line (y - $94), 40 the boss's x, then 100 from
 * STING_LINES. Else the first line's x is the core's, and the columns from $9CE0 down, $1E0
 * up by 2 for ($158 - the core's y) / 2 + 1, then a slope from the core's y less $71 to the
 * boss's y over (their difference + $48) / 2 lines (the rest the same), to $9C00. */
void StingScroll(uint16_t obj)
{
    if (rd8(STING_FLAGS) == 0xFF) {
        wr16(HSCROLL, 0x60);
        return;
    }
    uint32_t d0 = rd32(CORE + 0x10);
    if (bit8(STING_FLAGS, 0)) {
        uint16_t a0 = STING_LINES_END;
        for (int i = 0; i < 11; i++) {
            for (int k = 0; k < 4; k++) {
                a0 -= 4;
                wr32(a0, d0);
            }
        }
        uint32_t d1 = rd32(obj + 0x58);
        uint32_t d2 = (uint32_t)((int32_t)d1 >> 4);
        for (int i = 0; i < 28; i++) {
            a0 -= 4;
            wr32(a0, d0);
            d0 += d1;
            d1 += d2;
            a0 -= 4;
            wr32(a0, d0);
            d0 += d1;
            d1 += d2;
        }
        wr32(obj + 0x10, d0);
        reg_d2 = d2;
        uint16_t y = rd16(obj + 0x14);
        wr16(v_camBY, (uint16_t)(y - 0xAC));
        a0 = (uint16_t)(HSCROLL + ((uint16_t)(y - 0x94) << 2));
        uint16_t x = rd16(obj + 0x10);
        for (int i = 0; i < 10; i++) {
            wr16(a0, x);
            wr16(a0 + 4, x);
            wr16(a0 + 8, x);
            wr16(a0 + 0xC, x);
            a0 += 0x10;
        }
        uint16_t a1 = STING_LINES;
        for (int i = 0; i < 25; i++) {
            wr16(a0, x);
            wr16(a0 + 4, x);
            wr16(a0 + 8, x);
            wr16(a0 + 0xC, x);
            wr16(a0, rd16(a1));
            wr16(a0 + 4, rd16(a1 + 4));
            wr16(a0 + 8, rd16(a1 + 8));
            wr16(a0 + 0xC, rd16(a1 + 0xC));
            a0 += 0x10;
            a1 += 0x10;
        }
        return;
    }
    wr16(HSCROLL, (uint16_t)(d0 >> 16));
    uint16_t a0 = STING_COLS_END;
    uint16_t d7 = (uint16_t)(0x158 - rd16(CORE + 0x14)) >> 1;
    uint16_t d2 = 0x1E0;
    for (;;) {
        a0 -= 2;
        wr16(a0, d2);
        d2 += 2;
        if (d7-- == 0) break;
    }
    uint16_t from = (uint16_t)(rd16(CORE + 0x14) - 0x71);
    uint16_t d1 = from;
    uint16_t top = (uint16_t)-(uint16_t)(from - 0xAC);
    d2 = rd16(obj + 0x14);
    uint32_t d2l = (reg_d2 & 0xFFFF0000u) | d2;
    d1 = (uint16_t)(d1 - d2);
    uint32_t v = (uint32_t)top << 16;        /* d0 swapped, the value's whole word on top */
    if (d1) {
        d7 = (uint16_t)(((int16_t)(d1 + 0x48) >> 1) - 1);
        if ((int16_t)d1 < 0) {
            d1 = (uint16_t)-d1;
            d2l = 0;
        }
        d1 = (uint16_t)(d1 << 8);
        /* divs.w, the dividend's high word is 0, a quotient past a word leaves it as it is */
        int32_t q = (int32_t)(uint32_t)d1 / (int16_t)d7;
        if (q != (int16_t)q) q = (int16_t)d1;
        int32_t step = (int16_t)q;
        if (!(uint16_t)d2l) step = -step;    /* tst.w d2, the boss's y, or 0 going up */
        step <<= 8;
        for (;;) {
            v += (uint32_t)step;
            a0 -= 2;
            wr16(a0, (uint16_t)(v >> 16));
            if (a0 <= STING_COLUMNS) {
                reg_d2 = d2l;
                return;
            }
            if (d7-- == 0) break;
        }
    }
    do {
        a0 -= 2;
        wr16(a0, (uint16_t)(v >> 16));
    } while (a0 != STING_COLUMNS);
    reg_d2 = d2l;
}

/* ---- the boss ---- */

/* $042A8C. The state (its low byte) through STING_STATES. */
void StingState(uint16_t obj)
{
    uint32_t at = STING_STATES + (rd16(obj + 4) & 0xFF);
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* $042A10. Type $1EC, Sunset Sting. Its state, the scroll tables, then, before state $12, the
 * flash colours reset, while the counter is empty and the state under $E, +$54's byte counts
 * $20 a frame and state $E comes round when it wraps, no health left, the timer stops, the
 * flags' bit 7, state $12. Every 16 frames one of four chunk lists is drawn (+$48 by 4). */
void SunsetSting(uint16_t obj)
{
    StingState(obj);
    StingScroll(obj);
    if ((rd16(obj + 4) & 0xFF) >= 0x12) return;
    FlashColoursDefault();
    if (!rd16(v_bossCounter) && (rd16(obj + 4) & 0x7FFF) < 0xE) {
        wr8(obj + 0x54, (uint8_t)(rd8(obj + 0x54) + 0x20));
        if (!rd8(obj + 0x54)) wr16(obj + 4, 0xE);
    }
    if (!rd16(v_bossHealth)) {
        set8(v_timerStop, 0);
        set8(STING_FLAGS, 7);
        wr16(obj + 4, 0x12);
    }
    if (rd16(v_gameFrames) & 0xF) return;
    uint16_t at = rd8(obj + 0x48) & 0xF;
    DrawChunks(rom32(STING_CHUNKS + at));
    wr8(obj + 0x48, (uint8_t)(rd8(obj + 0x48) + 4));
}

/* loc_432C6, the flags cleared, the next state */
static void sting_next(uint16_t obj)
{
    wr8(obj + 4, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $042ADE. State 0, once no job runs, every other object cleared, the sound queue's last slot
 * in a frame, the boss at ($1E0, $D8), status $8D00, a target with hits $14 and $95 and its
 * boxes, the player's bucket $40, the core (type $20C, $95 hits, attribute $6300) and the
 * sixteen limbs from ARM_TEMPLATE and TAIL_TEMPLATE (their angles $80 apart, from 0 and $40,
 * their indexes 0-15 at +$46), the turn 8, the planes swapped, the first chunks, state 2. */
void StingStart(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    ClearObjectsBut(0x1EC, 0);
    wr8(v_soundCountdown, 1);
    wr16(obj + 0x10, 0x1E0);
    wr16(obj + 0x14, 0xD8);
    wr16(obj + 2, 0x8D00);
    wr8(obj + 0x21, 0x50);
    wr8(obj + 0x23, 0x84);
    wr16(obj + 0x24, 0x14);
    wr16(obj + 0x26, 0x95);
    wr32(obj + 0x28, 0xF010F010);
    wr32(obj + 0x2C, 0xF20EF20E);
    wr8(PLAYER_OBJ + 0x20, 0x40);
    uint16_t a0 = obj + 0x60;
    wr16(a0, 0x20C);
    wr8(a0 + 0x21, 0x40);
    wr16(a0 + 0x26, 0x95);
    wr16(a0 + 0xE, 0x6300);
    uint16_t angle = 0, index = 0;
    uint32_t a1 = ARM_TEMPLATE;
    a0 += 0x60;
    for (;;) {
        for (int i = 0; i < 8; i++) {
            wr16(a0 + 0xE, 0x6300);
            wr16(a0, rom16(a1));
            wr16(a0 + 0x26, rom16(a1 + 2));
            wr32(a0 + 0x28, rom32(a1 + 4));
            wr32(a0 + 0x2C, rom32(a1 + 8));
            wr16(a0 + 6, angle);
            wr16(a0 + 0x46, index);
            angle += 0x80;
            index++;
            a0 += 0x60;
        }
        if (a1 == TAIL_TEMPLATE) break;
        angle = 64;
        a1 = TAIL_TEMPLATE;
    }
    reg_d2 = index;
    wr16(STING_TURN, 8);
    wr16(v_scrollShift, 2);
    DrawChunks(STING_FIRST);
    sting_next(obj);
}

/* the scroll set-up the states share, plane A's mode 0, B's 1, register $B 0, the H-interrupt
 * effect $34, the spin off */
static void sting_scroll_plain(void)
{
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 1);
    wr8(VDP_REG_B, 0);
    wr16(v_hintEffect, 0x34);
    wr16(v_hintState, 0);
    clr8(STING_FLAGS, 0);
}

/* bset #7,$4(a5), the state's bit 15, set, whether it was */
static int sting_begun(uint16_t obj)
{
    int was = bit8(obj + 4, 7);
    set8(obj + 4, 7);
    return was;
}

/* the bob, +$1C by +$58, which turns round when +$1C reaches 1 or -1 */
static void sting_bob(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x58));
    uint32_t d7 = 0x10000;
    if ((int16_t)rd16(obj + 0x58) < 0) d7 = (uint32_t)-(int32_t)d7;
    if (rd32(obj + 0x1C) == d7) wr32(obj + 0x58, (uint32_t)-(int32_t)rd32(obj + 0x58));
}

/* $042BE4. State 2, at its start the boss and the core at stage x $780, y $10 and $90, the
 * plain scroll, +$58 -$1000 and the y speed 1. First the core comes down 2 a frame to y $140
 * (shaking both planes 4, the speed 2) while the boss falls to y $C0, then bit 14, the message
 * 3 and the music $8A. Then the bob until the message's timer runs out, the flash flags
 * cleared, the camera held between $620 and $6A0, the next state. */
void StingEnter(uint16_t obj)
{
    if (!sting_begun(obj)) {
        uint16_t x = (uint16_t)(0x780 - rd16(v_camX));
        wr16(obj + 0x10, x);
        wr16(CORE + 0x10, x);
        wr16(obj + 0x14, 0x10);
        wr16(CORE + 0x14, 0x90);
        sting_scroll_plain();
        wr32(obj + 0x58, 0xFFFFF000);
        wr16(obj + 0x1C, 1);
    }
    if (!bit8(obj + 4, 6)) {
        if (rd16(CORE + 0x14) != 0x140) {
            wr16(CORE + 0x14, rd16(CORE + 0x14) + 2);
            if (rd16(CORE + 0x14) == 0x140) {
                wr16(v_shakeLevelA, 4);
                wr16(v_shakeLevelB, 4);
                wr16(obj + 0x1C, 2);
            }
        }
        if (rd16(obj + 0x14) < 0xC0) return;
        set8(obj + 4, 6);
        MessageStart(3);
        PlayMusic(0x8A);
        return;
    }
    sting_bob(obj);
    if (rd16(v_stageTimer)) return;
    wr8(v_flashFlags, 0);
    wr16(v_camMinX, 0x620);
    wr16(v_camMaxX, 0x6A0);
    sting_next(obj);
}

/* $042CC0. State 4, the speeds cleared. The limbs not spinning, +$4A and +$4C cleared and y
 * moves 1 a frame to $71 above the core's, there, or spinning, at the start (bit 15), within
 * $80 of the player in x, +$4A is +$58 / 32 and +$4C $20 (the spin is wound down over $20
 * frames to state 6), else, or already begun, +$58 less +$4A, +$4C down, state 6 at 0.
 * Not within, +$4C set means (at $20) state $A at once with +$56 $200, else state 6, +$4C
 * clear, every limb may drop, the counter less $50, state $A ($C one time in 8), +$56 $200. */
void StingHover(uint16_t obj)
{
    StingStop(obj);
    if (!bit8(STING_FLAGS, 0)) {
        wr32(obj + 0x4A, 0);
        uint16_t goal = (uint16_t)(rd16(CORE + 0x14) - 0x71);
        if (goal != rd16(obj + 0x14)) {
            uint16_t step = 1;
            if ((int16_t)(goal - rd16(obj + 0x14)) < 0) step = 0xFFFF;
            wr16(obj + 0x14, rd16(obj + 0x14) + step);
            return;
        }
    } else {
        int wind = 1;
        if (!sting_begun(obj)) {
            uint16_t dx = (uint16_t)(rd16(PLAYER_X) - rd16(obj + 0x10));
            if ((int16_t)dx < 0) dx = (uint16_t)-dx;
            if (dx < 0x80) {
                wr16(obj + 0x4A, (uint16_t)((int32_t)rd32(obj + 0x58) >> 5));
                wr16(obj + 0x4C, 0x20);
            } else {
                wind = 0;
            }
        }
        if (wind) {
            wr32(obj + 0x58, rd32(obj + 0x58) - (uint32_t)(int32_t)(int16_t)rd16(obj + 0x4A));
            wr16(obj + 0x4C, rd16(obj + 0x4C) - 1);
            if (rd16(obj + 0x4C)) return;
            wr16(obj + 4, 6);
            return;
        }
    }
    if (rd16(obj + 0x4C)) {
        uint16_t d0 = rd16(obj + 0x4C);
        if ((int16_t)d0 < 0) d0 = (uint16_t)-d0;
        if (d0 == 0x20) {
            wr16(obj + 4, 0xA);
            wr16(obj + 0x56, 0x200);
            StingState(obj);
            return;
        }
        wr32(obj + 0x4A, 0);
        wr16(obj + 4, 6);
        return;
    }
    wr16(STING_MASK, 0xFFFF);
    wr16(v_bossCounter, rd16(v_bossCounter) - 0x50);
    uint16_t state = 10;
    if (!(Random() & 7)) state += 2;
    wr16(obj + 4, state);
    wr16(obj + 0x56, 0x200);
    wr32(obj + 0x4A, 0);
}

/* $042D88. State 6, at its start the plain scroll and +$4A $14, the boss sinks 2 a frame for
 * those frames, then it is thrown up at -4.25 with +$4A $1000 a frame of gravity, the counter
 * $30 more, the next state. */
void StingSink(uint16_t obj)
{
    if (!sting_begun(obj)) {
        sting_scroll_plain();
        wr16(obj + 0x4A, 0x14);
    }
    wr16(obj + 0x14, rd16(obj + 0x14) + 2);
    wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
    if (rd16(obj + 0x4A)) return;
    wr32(obj + 0x1C, 0xFFFBC000);
    wr32(obj + 0x4A, 0x1000);
    wr16(v_bossCounter, rd16(v_bossCounter) + 0x30);
    sting_next(obj);
}

/* $042DDA. State 8, until bit 14, the core, thrown (its +$4A set) it falls by it (its hits
 * $102 once falling), x copied to the boss, at y $140 it lands (hits $95, plane B shaking 8,
 * stopped, the counter less $50, bit 14). Not thrown, once the boss is $A0 above it, it is
 * thrown at -6 with $2000 of gravity, drifting 1 away from stage x $780 or, within $80 of it,
 * toward the player. Until bit 15 the boss's y speed grows by +$4A to 4.25, then is 0 (bit
 * 15), then y goes up 1 a frame to $71 above the core, there, state 4. */
void StingLeap(uint16_t obj)
{
    if (!bit8(obj + 4, 6)) {
        if (rd32(CORE + 0x4A)) {
            wr32(CORE + 0x1C, rd32(CORE + 0x1C) + rd32(CORE + 0x4A));
            if ((int32_t)rd32(CORE + 0x1C) >= 0) wr16(CORE + 0x26, 0x102);
            wr16(obj + 0x10, rd16(CORE + 0x10));
            if (rd16(CORE + 0x14) >= 0x140) {
                wr16(CORE + 0x26, 0x95);
                wr16(CORE + 0x14, 0x140);
                wr16(v_shakeLevelB, 8);
                wr32(CORE + 0x18, 0);
                wr32(CORE + 0x1C, 0);
                wr32(CORE + 0x4A, 0);
                wr16(v_bossCounter, rd16(v_bossCounter) - 0x50);
                set8(obj + 4, 6);
            }
        } else if ((uint16_t)(rd16(CORE + 0x14) - rd16(obj + 0x14)) >= 0xA0) {
            wr32(CORE + 0x1C, 0xFFFA0000);
            wr32(CORE + 0x4A, 0x2000);
            uint16_t d1 = rd16(obj + 0x10);
            uint16_t d0 = (uint16_t)(d1 + rd16(v_camX) - 0x780);
            uint32_t d7 = 0xFFFF0000;
            if ((int16_t)d0 < 0) {
                d0 = (uint16_t)-d0;
                d7 = 0x10000;
            }
            if (d0 < 0x80) {
                d7 = 0x10000;
                if ((int16_t)(d1 - rd16(PLAYER_X)) < 0) d7 = 0xFFFF0000;
            }
            wr32(CORE + 0x18, d7);
        }
    }
    if (!bit8(obj + 4, 7)) {
        wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x4A));
        if (rd32(obj + 0x1C) != 0x44000) return;
        wr32(obj + 0x1C, 0);
        set8(obj + 4, 7);
    }
    if ((uint16_t)(rd16(CORE + 0x14) - 0x71) != rd16(obj + 0x14)) {
        wr16(obj + 0x14, rd16(obj + 0x14) - 1);
        return;
    }
    wr16(obj + 4, 4);
}

/* $042F6C. The core's x toward the player's by an eighth. */
void StingCoreX(uint16_t obj)
{
    uint32_t d7 = 0x2000;
    if ((int16_t)(rd16(obj + 0x10) - rd16(PLAYER_X)) < 0) d7 = (uint32_t)-(int32_t)d7;
    wr32(CORE + 0x10, rd32(CORE + 0x10) - d7);
}

/* $042F82. The swing, +$4A by +$4C into +$58, at the limit d7 either way, +$4C turns round. */
void StingSwing(uint16_t obj, uint16_t limit)
{
    wr16(obj + 0x4A, rd16(obj + 0x4A) + rd16(obj + 0x4C));
    uint16_t d0 = rd16(obj + 0x4A);
    wr32(obj + 0x58, rd32(obj + 0x58) + (uint32_t)(int32_t)(int16_t)d0);
    if ((int16_t)rd16(obj + 0x4C) < 0) d0 = (uint16_t)-d0;
    if (d0 == limit) wr16(obj + 0x4C, (uint16_t)-rd16(obj + 0x4C));
}

/* the spin's scroll set-up, plane A's mode 4, B's 1, register 0's bit 4 off, register $B 3,
 * the spin on */
static void sting_scroll_spin(void)
{
    wr8(v_scrollModeA, 4);
    wr8(v_scrollModeB, 1);
    wr8(VDP_REG0, rd8(VDP_REG0) & 0xEF);
    wr8(VDP_REG_B, 3);
    set8(STING_FLAGS, 0);
}

/* $042EC8. State $A, at its start the spin's scroll, +$49 a random count to $3F and, +$4A
 * clear, the swing -$300 by $20, +$56 frames, then state 4. The core's x, the swing to $300,
 * every $40 frames the turn grows to 8, no limb drops, but when +$49 runs out, the count is
 * a random $3F ($1F on the harder settings) and one tail (8 + the random's bits 16-18) drops. */
void StingSpin(uint16_t obj)
{
    if (!sting_begun(obj)) {
        sting_scroll_spin();
        wr8(obj + 0x49, (uint8_t)(Random() & 0x3F));
        if (!rd16(obj + 0x4A)) {
            wr16(obj + 0x4A, 0xFD00);
            wr16(obj + 0x4C, 0x20);
        }
    }
    wr16(obj + 0x56, rd16(obj + 0x56) - 1);
    if (!rd16(obj + 0x56)) wr16(obj + 4, 4);
    StingCoreX(obj);
    StingSwing(obj, 0x300);
    if (!(rd16(v_gameFrames) & 0x3F) && rd16(STING_TURN) != 8) wr16(STING_TURN, rd16(STING_TURN) + 1);
    wr16(STING_MASK, 0);
    wr8(obj + 0x49, (uint8_t)(rd8(obj + 0x49) - 1));
    if (rd8(obj + 0x49)) return;
    uint32_t r = Random();
    uint8_t count = r & 0x3F;
    if (rd16(v_difficulty)) count >>= 1;
    wr8(obj + 0x49, count);
    uint16_t bit = ((uint16_t)(r >> 16) & 0xF) | 8;
    wr16(STING_MASK, (uint16_t)(1u << bit));
}

/* $042FA6. State $C (reached by no code that runs), as state $A the other way round, the
 * swing -$1000 by $200 to $1000, the turn down to -8 every $10 frames, the count a random
 * $7F ($3F), one arm (the random's bits 16-18) drops. */
void StingSpinBack(uint16_t obj)
{
    if (!sting_begun(obj)) {
        sting_scroll_spin();
        wr8(obj + 0x49, (uint8_t)(Random() & 0x3F));
        if (!rd16(obj + 0x4A)) {
            wr16(obj + 0x4A, 0xF000);
            wr16(obj + 0x4C, 0x200);
        }
    }
    wr16(obj + 0x56, rd16(obj + 0x56) - 1);
    if (!rd16(obj + 0x56)) wr16(obj + 4, 4);
    StingCoreX(obj);
    StingSwing(obj, 0x1000);
    if (!(rd16(v_gameFrames) & 0xF) && rd16(STING_TURN) != 0xFFF8) wr16(STING_TURN, rd16(STING_TURN) - 1);
    wr16(STING_MASK, 0);
    wr8(obj + 0x49, (uint8_t)(rd8(obj + 0x49) - 1));
    if (rd8(obj + 0x49)) return;
    uint32_t r = Random();
    uint8_t count = r & 0x7F;
    if (rd16(v_difficulty)) count >>= 1;
    wr8(obj + 0x49, count);
    uint16_t bit = (uint16_t)(r >> 16) & 7;
    wr16(STING_MASK, (uint16_t)(1u << bit));
}

/* $043048. State $E (the counter empty), the speeds cleared. The limbs not spinning, +$4A and
 * +$4C cleared and y 1 a frame to $71 above the core, there, the next state. Spinning, at the
 * start +$4A is +$58 / 32 and +$4C $20, the spin wound down by +$4A over those frames, then
 * the next state with the flags cleared. */
void StingSettle(uint16_t obj)
{
    StingStop(obj);
    if (!bit8(STING_FLAGS, 0)) {
        wr32(obj + 0x4A, 0);
        uint16_t goal = (uint16_t)(rd16(CORE + 0x14) - 0x71);
        if (goal == rd16(obj + 0x14)) {
            wr16(obj + 4, rd16(obj + 4) + 2);
            return;
        }
        uint16_t step = 1;
        if ((int16_t)(goal - rd16(obj + 0x14)) < 0) step = 0xFFFF;
        wr16(obj + 0x14, rd16(obj + 0x14) + step);
        return;
    }
    if (!sting_begun(obj)) {
        wr16(obj + 0x4A, (uint16_t)((int32_t)rd32(obj + 0x58) >> 5));
        wr16(obj + 0x4C, 0x20);
    }
    wr32(obj + 0x58, rd32(obj + 0x58) - (uint32_t)(int32_t)(int16_t)rd16(obj + 0x4A));
    wr16(obj + 0x4C, rd16(obj + 0x4C) - 1);
    if (!rd16(obj + 0x4C)) sting_next(obj);
}

/* $04309E. State $10, at its start the plain scroll, +$4A $14, +$58 -$1000 and the y speed
 * 1, the bob while the counter fills 2 a frame, full, state 4. */
void StingRecover(uint16_t obj)
{
    if (!sting_begun(obj)) {
        sting_scroll_plain();
        wr16(obj + 0x4A, 0x14);
        wr32(obj + 0x58, 0xFFFFF000);
        wr16(obj + 0x1C, 1);
    }
    sting_bob(obj);
    wr16(v_bossCounter, rd16(v_bossCounter) + 2);
    if (!bit8(v_bossCounterFull, 0)) return;
    wr16(obj + 4, 4);
}

/* $04310C. State $12 (reached by no code that runs), the defeat. The sound queue's last slot
 * in a frame, harmless (+$21, +$23 0), line 1 flashing, at its start the plain scroll, x the
 * core's, the speeds cleared (the core's too, and its +$4A). The core comes down 2 a frame to
 * y $140 and the boss 1 a frame to $71 above it, both there, +$4A $100 frames, +$4C and +$4E
 * cleared, the y speed -8, y $20 lower, the next state. */
void StingDefeat(uint16_t obj)
{
    wr8(v_soundCountdown, 1);
    wr8(obj + 0x21, 0);
    wr8(obj + 0x23, 0);
    FlashLine1();
    if (!sting_begun(obj)) {
        sting_scroll_plain();
        wr16(obj + 0x10, rd16(CORE + 0x10));
        uint32_t zero = StingStop(obj);
        wr32(CORE + 0x18, zero);
        wr32(CORE + 0x1C, zero);
        wr32(CORE + 0x4A, zero);
    }
    uint16_t moving = 0;
    uint16_t d0 = rd16(CORE + 0x14);
    if (d0 < 0x140) {
        wr16(CORE + 0x14, rd16(CORE + 0x14) + 2);
        moving++;
    }
    d0 = (uint16_t)(d0 - 0x71);
    if (d0 != rd16(obj + 0x14)) {
        uint16_t step = 1;
        if ((int16_t)(d0 - rd16(obj + 0x14)) < 0) step = 0xFFFF;
        wr16(obj + 0x14, rd16(obj + 0x14) + step);
        moving++;
    }
    if (moving) return;
    wr16(obj + 0x4A, 0x100);
    wr32(obj + 0x4C, 0);
    wr16(obj + 0x1C, 0xFFF8);
    wr16(obj + 0x14, rd16(obj + 0x14) + 0x20);
    sting_next(obj);
}

/* $0431C2. A spark ($88, art $E95DC, bucket $30, in front) within $20 of the boss at random,
 * every 8 frames the sound $BB. */
void StingDefeatSpark(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    Spark88(slot);
    uint16_t x = (uint16_t)((rd16(v_random) & 0x3F) - 0x20 + rd16(obj + 0x10));
    uint16_t y = (uint16_t)((rd16(v_random + 2) & 0x3F) - 0x20 + rd16(obj + 0x14));
    wr16(slot + 0x10, x);
    wr16(slot + 0x14, y);
    wr32(slot + 8, 0xE95DC);
    wr8(slot + 0x20, 0x30);
    set8(slot + 0xE, 7);
    if (rd16(v_gameFrames) & 7) return;
    QueueSoundUnless2(0xBB);
}

/* $0431A4. State $14 (reached by no code that runs), the y speed turns round every 4 frames
 * (+$4C's byte by $40), a spark, line 1 flashing, for +$4A frames, then the next state. */
void StingDefeatShake(uint16_t obj)
{
    wr8(obj + 0x4C, (uint8_t)(rd8(obj + 0x4C) + 0x40));
    if (!rd8(obj + 0x4C)) wr32(obj + 0x1C, (uint32_t)-(int32_t)rd32(obj + 0x1C));
    StingDefeatSpark(obj);
    FlashLine1();
    wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
    if (!rd16(obj + 0x4A)) sting_next(obj);
}

/* $0432B0. The whole palette tinted by half of +6. */
void StingTint(uint16_t obj)
{
    TintColours((uint16_t)((int16_t)rd16(obj + 6) >> 1), 63, 0xE000, v_palette);
}

/* $043226. State $16 (reached by no code that runs), the shake and the spark go on while +6
 * counts up to $1C, the palette darkening with it, at $1C the H-interrupt effect ends, plane
 * A's mode 4, the boss hidden, the flags $FF, past it, every $20 frames (+$4A's byte by 8)
 * nothing until it wraps, every other object cleared, the object sub_269E6 makes placed $38
 * lower, the planes back, the speed 0, +6 made even, +$4A -$100, the next state. */
void StingDefeatFade(uint16_t obj)
{
    wr8(obj + 0x4C, (uint8_t)(rd8(obj + 0x4C) + 0x40));
    if (!rd8(obj + 0x4C)) wr32(obj + 0x1C, (uint32_t)-(int32_t)rd32(obj + 0x1C));
    StingDefeatSpark(obj);
    StingTint(obj);
    uint16_t level = rd16(obj + 6);
    if (level > 0x1C) {
        wr8(obj + 0x4A, (uint8_t)(rd8(obj + 0x4A) + 8));
        if (rd8(obj + 0x4A)) return;
        ClearObjectsBut(0x1EC, 0);
        uint16_t a0 = Object150At(obj);
        wr16(v_scrollShift, 0);
        wr32(obj + 0x1C, 0);
        wr16(a0 + 0x14, rd16(a0 + 0x14) + 0x38);
        wr16(obj + 6, rd16(obj + 6) & 0xFFFE);
        wr16(obj + 0x4A, 0xFF00);
        sting_next(obj);
        return;
    }
    if (level == 0x1C) {
        wr16(v_hintEffect, 0);
        wr16(v_hintState, 0);
        wr8(v_scrollModeA, 4);
        wr16(obj + 2, 0);
        wr8(STING_FLAGS, 0xFF);
    }
    wr16(obj + 6, rd16(obj + 6) + 1);
}

/* $043294. State $18 (reached by no code that runs), +6 back down by 2 a frame (the palette
 * lightening) while +$4A counts up by 2 to 0, then the boss goes (bit 4). */
void StingDefeatEnd(uint16_t obj)
{
    if (rd16(obj + 6)) wr16(obj + 6, rd16(obj + 6) - 2);
    StingTint(obj);
    wr16(obj + 0x4A, rd16(obj + 0x4A) + 2);
    if (rd16(obj + 0x4A)) return;
    set8(obj + 2, 4);
}

/* ---- the limbs ---- */

/* $0432D0. The object's art from the 16 of `table` by the angle d0 (a turn of $400, rounded
 * to sixteenths), the second half mirrored (the attribute's bits 11 and 12 swapped, bit 11
 * set and 12 clear otherwise). */
void StingLimbArt(uint16_t angle, uint32_t table, uint16_t obj)
{
    uint16_t at = (uint16_t)((uint16_t)(angle + 0x20) >> 4) & 0x3C;
    set8(obj + 0xE, 3);
    clr8(obj + 0xE, 4);
    if (at & 0x20) {
        at &= (uint16_t)~0x20;
        wr8(obj + 0xE, rd8(obj + 0xE) ^ 0x18);
    }
    wr32(obj + 8, rom32(table + at));
}

/* a limb's state through its table (the whole state word) */
static void limb_state(uint16_t obj, uint32_t table)
{
    uint32_t at = table + rd16(obj + 4);
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* $043368. The arm's state through ARM_STATES. */
void StingArmState(uint16_t obj)
{
    limb_state(obj, ARM_STATES);
}

/* $04333A. Type $1F0, an arm. Its state, not in state $C, the boss beaten (bit 7) makes it
 * harmless in state $C, else its angle turns by STING_TURN. */
void StingArm(uint16_t obj)
{
    StingArmState(obj);
    if (rd16(obj + 4) == 0xC) return;
    if (bit8(STING_FLAGS, 7)) {
        wr8(obj + 0x21, 0);
        wr16(obj + 4, 0xC);
    }
    wr16(obj + 6, rd16(obj + 6) + rd16(STING_TURN));
}

/* $043396. State 4, the radius +$44 grows by 2 to $80, the arm at the boss's place plus the
 * vector of its angle by the radius, its art by the angle. Its bit of STING_MASK set, every
 * limb dropping means no counter loss, else $F off, it is thrown along its angle at 8 with
 * $1800 of gravity, bouncing (the difficulty / 2) + 1 times (+$48), hostile ($C0), its angle
 * kept (+$44), +$4A 0, hits $10, state 6, the sound $CC. */
void StingArmOrbit(uint16_t obj)
{
    uint16_t radius = rd16(obj + 0x44);
    if (radius != 0x80) wr16(obj + 0x44, radius + 2);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | radius;
    uint32_t d1;
    uint32_t d0 = StingVector(rd16(obj + 6), radius, &d1);
    wr32(obj + 0x10, d0 + rd32(ROOT + 0x10));
    wr32(obj + 0x14, d1 + rd32(ROOT + 0x14));
    StingLimbArt(rd16(obj + 6), ARM_ARTS, obj);
    if (!((rd16(STING_MASK) >> (rd16(obj + 0x46) & 31)) & 1)) return;
    if (rd16(STING_MASK) != 0xFFFF) wr16(v_bossCounter, rd16(v_bossCounter) - 0xF);
    reg_d2 = 8;
    d0 = StingVector(rd16(obj + 6), 8, &d1);
    wr32(obj + 0x18, d0);
    wr32(obj + 0x1C, d1);
    wr32(obj + 0x58, 0x1800);
    wr16(obj + 0x48, (uint16_t)((rd16(v_difficulty) >> 1) + 1));
    wr8(obj + 0x21, 0xC0);
    wr16(obj + 0x44, rd16(obj + 6));
    wr16(obj + 0x4A, 0);
    wr16(obj + 0x24, 0x10);
    wr16(obj + 4, rd16(obj + 4) + 2);
    QueueSoundUnless2(0xCC);
}

/* $043392. State 2, the next state, then StingArmOrbit. */
void StingArmGo(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    StingArmOrbit(obj);
}

/* $043382. State 0, status $CD00, bucket $40, then StingArmGo. */
void StingArmStart(uint16_t obj)
{
    wr16(obj + 2, 0xCD00);
    wr8(obj + 0x20, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
    StingArmGo(obj);
}

/* loc_434C8, out of the arena, state $A */
static void arm_out(uint16_t obj)
{
    if (!StingOut(obj)) return;
    wr16(obj + 4, 0xA);
}

/* $043430. State 6, the fall. Shot out (+$24 negative), stopped, harmless, state 8, an
 * explosion rising, and killed (bit 4 of +$22) a big health drop in a slot at its place.
 * Else gravity, the angle turning by +$4A (its art by it), with bounces left and falling,
 * from y $140 it bounces, +$4A 48 the way it moves, the y speed 7/8 of itself upward, a
 * bounce off. Out of the arena, state $A. */
void StingArmFall(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x24) < 0) {
        uint32_t zero = StingStop(obj);
        wr8(obj + 0x21, (uint8_t)zero);
        wr16(obj + 4, 8);
        SpawnExplosionUp(obj);
        int killed = bit8(obj + 0x22, 4);
        clr8(obj + 0x22, 4);
        if (!killed) return;
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) return;
        wr16(slot + 0x10, rd16(obj + 0x10));
        wr16(slot + 0x14, rd16(obj + 0x14));
        DropHealthBig(slot);
        return;
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x58));
    wr16(obj + 0x44, rd16(obj + 0x44) + rd16(obj + 0x4A));
    StingLimbArt(rd16(obj + 0x44), ARM_ARTS, obj);
    if (rd16(obj + 0x48)) {
        int32_t vy = (int32_t)rd32(obj + 0x1C);
        if (vy >= 0) {
            uint16_t below = (uint16_t)(((uint32_t)vy + rd32(obj + 0x14)) >> 16) + 8;
            if (below < 0x148) return;
            uint16_t turn = 48;
            if ((int16_t)rd16(obj + 0x18) < 0) turn = (uint16_t)-turn;
            wr16(obj + 0x4A, turn);
            vy = -(vy - (vy >> 3));
            wr32(obj + 0x1C, (uint32_t)vy);
            wr16(obj + 0x48, rd16(obj + 0x48) - 1);
        }
    }
    arm_out(obj);
}

/* $0434D8. State 8, gravity, out of the arena, state $A. */
void StingArmGone(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x58));
    arm_out(obj);
}

/* $0434E2. State $A, stopped, the radius 0, harmless, state 4 (it grows back). */
void StingArmBack(uint16_t obj)
{
    uint32_t zero = StingStop(obj);
    wr16(obj + 0x44, (uint16_t)zero);
    wr8(obj + 0x21, (uint8_t)zero);
    wr16(obj + 4, 4);
}

/* $0434F6. State $C (reached by no code that runs), a spark $88, art $E95DC. */
void StingArmEnd(uint16_t obj)
{
    Spark88Self(obj);
    wr32(obj + 8, 0xE95DC);
}

/* $043566. The tail's state through TAIL_STATES. */
void StingTailState(uint16_t obj)
{
    limb_state(obj, TAIL_STATES);
}

/* $043506. Type $1F4, a tail. Its state, not in state $E, the boss beaten (bit 7) throws it
 * along its angle at 8 with the y speed's whole word 2 less, $1800 of gravity, +$48 its angle
 * and +$4A $80, harmless, status $CD00, state $E, its angle turns by STING_TURN. */
void StingTail(uint16_t obj)
{
    StingTailState(obj);
    if (rd16(obj + 4) == 0xE) return;
    if (bit8(STING_FLAGS, 7)) {
        reg_d2 = 8;
        uint32_t d1;
        uint32_t d0 = StingVector(rd16(obj + 6), 8, &d1);
        wr32(obj + 0x18, d0);
        wr16(obj + 0x1C, rd16(obj + 0x1C) - 2);
        wr32(obj + 0x58, 0x1800);
        wr16(obj + 0x48, rd16(obj + 6));
        wr16(obj + 0x4A, 0x80);
        wr8(obj + 0x21, 0);
        wr16(obj + 2, 0xCD00);
        wr16(obj + 4, 0xE);
    }
    wr16(obj + 6, rd16(obj + 6) + rd16(STING_TURN));
}

/* $043596. State 4, the radius +$44 grows by 2 to $98, the tail at the boss's place plus the
 * vector of its angle by the radius, its art by the angle. Its bit of STING_MASK set, every
 * limb dropping means no counter loss, else only in the lower half of the turn (the angle +
 * $20 under $240) and $A off, its angle kept (+$44), +$48 $230, a target (+$21 $40, its hit
 * bit cleared), the next state. */
void StingTailOrbit(uint16_t obj)
{
    uint16_t radius = rd16(obj + 0x44);
    if (radius != 0x98) wr16(obj + 0x44, radius + 2);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | radius;
    uint32_t d1;
    uint32_t d0 = StingVector(rd16(obj + 6), radius, &d1);
    wr32(obj + 0x10, d0 + rd32(ROOT + 0x10));
    wr32(obj + 0x14, d1 + rd32(ROOT + 0x14));
    StingLimbArt(rd16(obj + 6), TAIL_ARTS, obj);
    if (!((rd16(STING_MASK) >> (rd16(obj + 0x46) & 31)) & 1)) return;
    if (rd16(STING_MASK) != 0xFFFF) {
        uint16_t at = (uint16_t)(rd16(obj + 6) + 0x20) & 0x3FF;
        if (at >= 0x240) return;
        wr16(v_bossCounter, rd16(v_bossCounter) - 0xA);
    }
    wr16(obj + 0x44, rd16(obj + 6));
    wr16(obj + 0x48, 0x230);
    wr8(obj + 0x21, 0x40);
    clr8(obj + 0x22, 7);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $043592. State 2, the next state, then StingTailOrbit. */
void StingTailGo(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    StingTailOrbit(obj);
}

/* $043582. State 0, status $C100, bucket $40, then StingTailGo. */
void StingTailStart(uint16_t obj)
{
    wr16(obj + 2, 0xC100);
    wr8(obj + 0x20, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
    StingTailGo(obj);
}

/* loc_43754, out of the arena, state $C */
static void tail_out(uint16_t obj)
{
    if (!StingOut(obj)) return;
    wr16(obj + 4, 0xC);
}

/* loc_4366E, thrown off at half the vector's x (d0) and its y (d1) upward (3/4 of it on the
 * harder settings), $1400 of gravity, turning 64 the way it goes, harmless, status $CD00,
 * state 8, +$48 the angle. d2 is d1 / 4 when the difficulty is set. */
static void tail_throw(uint16_t obj, int32_t d0, int32_t d1)
{
    wr16(obj + 0x48, rd16(obj + 6));
    d0 >>= 1;
    if (rd16(v_difficulty)) {
        int32_t d2 = d1 >> 2;
        d1 -= d2;
        reg_d2 = (uint32_t)d2;
    }
    d1 = -d1;
    wr32(obj + 0x1C, (uint32_t)d1);
    wr32(obj + 0x58, 0x1400);
    uint16_t turn = 64;
    wr32(obj + 0x18, (uint32_t)d0);
    if (d0 < 0) turn = (uint16_t)-turn;
    wr16(obj + 0x4A, turn);
    wr8(obj + 0x21, 0);
    wr16(obj + 2, 0xCD00);
    wr16(obj + 4, 8);
}

/* $04361A. State 6, the drop. The radius grows by +$48's low byte (the rate) a frame along the
 * angle +$44, the rate up by 1 every other frame (every 4th on the harder settings), while
 * +$49 counts, when it runs out the rate is -4 (-8). Below y $148 (the box's bottom) it is
 * thrown off (tail_throw). Else, hit (bit 7 of +$22), killed (bit 4) it is thrown off along
 * x away from the player's facing, else within $18 below the player it grabs on, +$49 the y
 * offset (doubled less $18 when the player crouches), +$48 the x offset by the facing, +$4A
 * the facing's bit, stopped, harmless, state $A. Out of the arena, state $C. */
void StingTailDrop(uint16_t obj)
{
    uint16_t every = rom16(TAIL_RATES + rd16(v_difficulty));
    uint16_t rate = (uint16_t)(int16_t)(int8_t)rd8(obj + 0x48);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | rate;
    int step = 1;
    if (rd8(obj + 0x49)) {
        wr8(obj + 0x49, (uint8_t)(rd8(obj + 0x49) - 1));
        if (rd8(obj + 0x49)) {
            step = 0;
        } else {
            uint8_t d0 = 0xFC;
            if (rd16(v_difficulty)) d0 = (uint8_t)(d0 + d0);
            wr8(obj + 0x48, d0);
        }
    }
    if (step && !(rd16(v_gameFrames) & every)) wr8(obj + 0x48, (uint8_t)(rd8(obj + 0x48) + 1));
    uint32_t d1;
    uint32_t d0 = StingVector(rd16(obj + 0x44), rate, &d1);
    wr32(obj + 0x10, rd32(obj + 0x10) + d0);
    wr32(obj + 0x14, rd32(obj + 0x14) + d1);
    uint16_t bottom = (uint16_t)((int16_t)(int8_t)rd8(obj + 0x2D) + rd16(obj + 0x14));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | bottom;
    if (bottom >= 0x148) {
        tail_throw(obj, (int32_t)d0, (int32_t)d1);
        return;
    }
    int hit = bit8(obj + 0x22, 7);
    clr8(obj + 0x22, 7);
    if (!hit) {
        tail_out(obj);
        return;
    }
    int killed = bit8(obj + 0x22, 4);
    clr8(obj + 0x22, 4);
    if (killed) {
        int32_t vx = (int32_t)d0;
        if (vx < 0) vx = -vx;
        if (!bit8(PLAYER_OBJ + 0xE, 3)) vx = -vx;
        wr32(obj + 0x18, (uint32_t)vx);
        tail_throw(obj, vx, (int32_t)d1);
        return;
    }
    uint16_t dy = (uint16_t)(rd16(obj + 0x14) - rd16(PLAYER_OBJ + 0x14));
    if ((int16_t)dy > 0x18) {
        tail_out(obj);
        return;
    }
    if (bit8(v_playerAction, 1)) {
        uint8_t low = (uint8_t)(dy - 0x14);
        dy = (uint16_t)((dy & 0xFF00) | low);
        if (!(low & 0x80)) {
            dy = (uint16_t)((dy & 0xFF00) | (uint8_t)(low + 0x14));
            dy = (uint16_t)(dy + dy - 0x18);
        }
    }
    wr8(obj + 0x49, (uint8_t)dy);
    uint16_t dx = (uint16_t)(rd16(obj + 0x10) - rd16(PLAYER_X));
    if (!bit8(PLAYER_OBJ + 0xE, 3)) dx = (uint16_t)-dx;
    wr8(obj + 0x48, (uint8_t)dx);
    wr8(obj + 0x4A, (uint8_t)(rd8(PLAYER_OBJ + 0xE) & 8));
    uint32_t zero = StingStop(obj);
    wr8(obj + 0x21, (uint8_t)zero);
    wr16(obj + 4, 0xA);
}

/* $043738. State 8, $4000 of gravity, the angle +$48 turning by +$4A (its art by it), out of
 * the arena, state $C. */
void StingTailFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x4000);
    wr16(obj + 0x48, rd16(obj + 0x48) + rd16(obj + 0x4A));
    StingLimbArt(rd16(obj + 0x48), TAIL_ARTS, obj);
    tail_out(obj);
}

/* $043764. State $A, on the player. Every 16 frames (+$4B) a trail piece, every 8 frames of
 * +$4A... when its low 3 bits are clear, harmless and the player's health 1 less. Its place
 * is the player's plus +$48's byte (mirrored by the facing, which flips its art when it
 * changes, +$4A) and +$49's byte (crouching, half way to $18, or $18 more when under -8). The
 * player dashing (bit 4 of v_playerAction) throws it off, the y speed's whole word 2 less,
 * $1800 of gravity, turning 32 against the facing, harmless, status $CD00, state 8. */
void StingTailRide(uint16_t obj)
{
    wr8(obj + 0x4B, (uint8_t)((rd8(obj + 0x4B) + 1) & 0xF));
    if (!rd8(obj + 0x4B)) StingTrailSpawn(obj);
    if (!(rd16(obj + 0x4A) & 7)) {
        wr8(obj + 0x21, 0);
        wr16(v_health, rd16(v_health) - 1);
    }
    uint16_t dx = (uint16_t)(int16_t)(int8_t)rd8(obj + 0x48);
    uint16_t facing = rd8(PLAYER_OBJ + 0xE) & 8;
    if (!facing) dx = (uint16_t)-dx;
    if ((uint8_t)facing != rd8(obj + 0x4A)) {
        wr8(obj + 0xE, rd8(obj + 0xE) ^ 8);
        wr8(obj + 0x4A, (uint8_t)facing);
    }
    wr16(obj + 0x10, (uint16_t)(dx + rd16(PLAYER_X)));
    uint16_t dy = (uint16_t)(int16_t)(int8_t)rd8(obj + 0x49);
    if (bit8(v_playerAction, 1)) {
        if ((int16_t)(dy - 0xFFF8) >= 0) {
            uint16_t half = (uint16_t)(24 - dy) >> 1;
            dy = (uint16_t)(dy + half);
        } else {
            dy = (uint16_t)(dy + 0x18);
        }
    }
    wr16(obj + 0x14, (uint16_t)(dy + rd16(PLAYER_OBJ + 0x14)));
    if (!bit8(v_playerAction, 4)) return;
    wr16(obj + 0x1C, rd16(obj + 0x1C) - 2);
    wr32(obj + 0x58, 0x1800);
    uint16_t turn = 32;
    if (bit8(PLAYER_OBJ + 0xE, 3)) turn = (uint16_t)-turn;
    wr16(obj + 0x4A, turn);
    wr8(obj + 0x21, 0);
    wr16(obj + 2, 0xCD00);
    wr16(obj + 4, 8);
}

/* $043816. State $C, stopped, the radius 0, harmless, status $C100, state 4. */
void StingTailBack(uint16_t obj)
{
    uint32_t zero = StingStop(obj);
    wr16(obj + 0x44, (uint16_t)zero);
    wr8(obj + 0x21, (uint8_t)zero);
    wr16(obj + 2, 0xC100);
    wr16(obj + 4, 4);
}

/* $043830. State $E (reached by no code that runs), gravity by +$58, the angle +$48 turning
 * by +$4A (its art by it), out of the arena, the slot is freed (type 0). */
void StingTailEnd(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x58));
    wr16(obj + 0x48, rd16(obj + 0x48) + rd16(obj + 0x4A));
    StingLimbArt(rd16(obj + 0x48), TAIL_ARTS, obj);
    if (!StingOut(obj)) return;
    wr16(obj, 0);
}

/* ---- the core and the trail ---- */

/* $04389E. The core's state through CORE_STATES. */
void StingCoreState(uint16_t obj)
{
    limb_state(obj, CORE_STATES);
}

/* $043858. Type $20C, the core. Its state, the boss beaten (bit 7) makes it harmless, every
 * 8 frames its art turns (+6 by 4 round 0, 4, 8). */
void StingCore(uint16_t obj)
{
    StingCoreState(obj);
    if (bit8(STING_FLAGS, 7)) wr8(obj + 0x21, 0);
    if (rd16(v_gameFrames) & 7) return;
    wr16(obj + 6, rd16(obj + 6) + 4);
    if (rd16(obj + 6) == 0xC) wr16(obj + 6, 0);
    wr32(obj + 8, rom32(CORE_ARTS + rd16(obj + 6)));
}

/* $0438AE. State 0, status $CD00, art $EBF84, bucket $40, the box $E008 $F010, state 2. */
void StingCoreStart(uint16_t obj)
{
    wr16(obj + 2, 0xCD00);
    wr32(obj + 8, 0xEBF84);
    wr8(obj + 0x20, 0x40);
    wr32(obj + 0x2C, 0xE008F010);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0438CE. Type $1F8, a tail's trail piece, gravity by +$58 for +$48 frames, then gone. */
void StingTrail(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x58));
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    set8(obj + 2, 4);
}

/* $0438E6. A trail piece (type $1F8, status $CD00, attribute $8480 with the shots' priority,
 * art $E91FA, bucket 4) at the object's place, $3000 of gravity, $18 frames. */
void StingTrailSpawn(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x1F8);
    wr16(slot + 2, 0xCD00);
    wr16(slot + 0xE, 0x8480 | rd16(v_shotPriority));
    wr32(slot + 8, 0xE91FA);
    wr8(slot + 0x20, 4);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    wr32(slot + 0x58, 0x3000);
    wr16(slot + 0x48, 0x18);
}
