/* An object (a5, the player most often) against the terrain and the platforms. The terrain map
 * (words at $FF0000, a row of 64 per 8 lines, the tile in bits 0-10, flips in 11 and 12) and the
 * tiles' kinds (bytes at $FF7800), 0 nothing, below $80 a slope or ledge, solid from above or
 * below by the kind, $80 and up a wall. The probes put the object back out of the tile, down
 * onto a floor (y up to the cell's top), up under a ceiling, out of a wall to the side, the
 * slopes by the column within the cell. +6 and +7 keep what was met (bits 0-2, floor, ceiling,
 * wall, +7 bits 0-3 the walls left and right). */
#include "game.h"

#define TERRAIN_MAP   0x0000u
#define TERRAIN_KINDS 0x7800u

static void add_y(uint16_t obj, int16_t d)
{
    wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(obj + 0x14)) + d));
}

/* the map's word at (x, y) less the camera's (x, y less `less`), and its tile's kind */
static uint16_t map_word(uint16_t x, uint16_t y, uint16_t less)
{
    uint16_t cell = (uint16_t)(((int16_t)(uint16_t)(x - less + rd16(v_camX)) >> 2) & 0x7E);
    cell = (uint16_t)(cell + ((uint16_t)((uint16_t)(y - less - rd16(v_camY)) << 4) & 0x1F80));
    return rd16((uint16_t)(TERRAIN_MAP + cell));
}

/* d2's low word (its high word as it was) */
static void d2_word(uint16_t w) { reg_d2 = (reg_d2 & 0xFFFF0000u) | w; }

static uint16_t kind_of(uint16_t word)
{
    return rd8((uint16_t)(TERRAIN_KINDS + (word & 0x7FF))) & 0xFE;
}

/* $014C72. Onto the floor, the speed y (+$1C) 0, y up to the top of y's cell. */
static void snap_down(uint16_t obj, uint16_t y)
{
    wr32((uint16_t)(obj + 0x1C), 0);
    add_y(obj, (int16_t)-((y - rd16(v_camY)) & 7));
}

/* $014C86. Under the ceiling, y down to the bottom of y's cell. */
static void snap_up(uint16_t obj, uint16_t y)
{
    wr32((uint16_t)(obj + 0x1C), 0);
    add_y(obj, (int16_t)((uint16_t)(0 - (y - rd16(v_camY)) - 1) & 7));
}

/* the column within the cell */
static uint16_t column(uint16_t x) { return (uint16_t)(x + rd16(v_camX)); }

/* $014CE8 (base 8), $014CEC (4), a slope of 1 in 2 */
static void slope_half(uint16_t obj, uint16_t x, uint16_t y, int16_t base)
{
    snap_down(obj, y);
    add_y(obj, (int16_t)(base - (((column(x) & 7) >> 1) + 1)));
}

/* $014D50 (4), $014D54 (0), the same, up the other way */
static void slope_even(uint16_t obj, uint16_t x, uint16_t y, int16_t base)
{
    snap_down(obj, y);
    add_y(obj, (int16_t)(base + ((column(x) & 6) >> 1)));
}

/* $014DF8 (8), $014DFC (6), $014E00 (4), $014E04 (2), 1 in 4 */
static void slope_quarter(uint16_t obj, uint16_t x, uint16_t y, int16_t base)
{
    snap_down(obj, y);
    add_y(obj, (int16_t)(base - (((column(x) & 7) >> 2) + 1)));
}

/* $014EAA (5), $014EAE (3), $014EB2 (1), $014EB6 (-1), 1 in 4 up the other way */
static void slope_quarter_up(uint16_t obj, uint16_t x, uint16_t y, int16_t base)
{
    snap_down(obj, y);
    add_y(obj, (int16_t)(base + (((column(x) & 7) >> 2) + 1)));
}

/* $014ED2. Out of a wall on the right (+7 bit 1). */
static void wall_right(uint16_t obj, uint16_t x)
{
    set8((uint16_t)(obj + 7), 1);
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x10)) - ((column(x) & 7) + 1)));
}

/* $014EEA. Out of a wall on the left (+7 bit 0). */
static void wall_left(uint16_t obj, uint16_t x)
{
    set8((uint16_t)(obj + 7), 0);
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x10)) + (((uint16_t)(0 - column(x) - 1) & 7) + 1)));
}

/* the slopes' code reached through the tables (a word per kind / 2, from the table's base), the
 * targets, by address. Many are past the disassembly's code (it shows them as data), each is a
 * bsr to one of the slopes above, then a step of y. Returns the target's 68000 cycles to its
 * rts (bsr 18, bra 10, rts 16, the slopes' own as counted from their instructions). */
static uint32_t slope_target(uint32_t base, uint32_t table, uint16_t i, uint16_t obj, uint16_t x, uint16_t y)
{
    uint32_t at = base + (uint32_t)(int32_t)(int16_t)rom16(table + i);
    switch (at) {
    case 0x014C68: return 16;
    case 0x014C72: snap_down(obj, y); return 80;
    case 0x014C86: snap_up(obj, y); return 88;
    case 0x014C9E: slope_half(obj, x, y, 8); add_y(obj, -12); return 238;
    case 0x014CAA: slope_half(obj, x, y, 8); add_y(obj, -4); return 234;
    case 0x014CB2: slope_half(obj, x, y, 8); add_y(obj, 4); return 234;
    case 0x014CBA: slope_half(obj, x, y, 8); add_y(obj, 12); return 238;
    case 0x014CC4: slope_half(obj, x, y, 4); add_y(obj, -12); return 228;
    case 0x014CCE: slope_half(obj, x, y, 4); add_y(obj, -4); return 224;
    case 0x014CD6: slope_half(obj, x, y, 4); add_y(obj, 4); return 224;
    case 0x014CDE: slope_half(obj, x, y, 4); add_y(obj, 12); return 228;
    case 0x014CE8: slope_half(obj, x, y, 8); return 184;
    case 0x014CEC: slope_half(obj, x, y, 4); return 174;
    case 0x014D08: slope_even(obj, x, y, 4); add_y(obj, 4); return 230;
    case 0x014D10: slope_even(obj, x, y, 4); add_y(obj, -12); return 234;
    case 0x014D1A: slope_even(obj, x, y, 4); add_y(obj, -4); return 230;
    case 0x014D22: slope_even(obj, x, y, 4); add_y(obj, 12); return 234;
    case 0x014D2C: slope_even(obj, x, y, 0); add_y(obj, 4); return 220;
    case 0x014D34: slope_even(obj, x, y, 0); add_y(obj, -12); return 224;
    case 0x014D3E: slope_even(obj, x, y, 0); add_y(obj, -4); return 220;
    case 0x014D46: slope_even(obj, x, y, 0); add_y(obj, 12); return 224;
    case 0x014D50: slope_even(obj, x, y, 4); return 180;
    case 0x014D54: slope_even(obj, x, y, 0); return 170;
    case 0x014D6E: slope_quarter(obj, x, y, 8); add_y(obj, -10); return 240;
    case 0x014D7A: slope_quarter(obj, x, y, 8); add_y(obj, -6); return 236;
    case 0x014D82: slope_quarter(obj, x, y, 8); add_y(obj, -2); return 236;
    case 0x014D8A: slope_quarter(obj, x, y, 8); add_y(obj, 2); return 236;
    case 0x014D92: slope_quarter(obj, x, y, 6); add_y(obj, -10); return 240;
    case 0x014D9C: slope_quarter(obj, x, y, 6); add_y(obj, -6); return 236;
    case 0x014DA4: slope_quarter(obj, x, y, 6); add_y(obj, -2); return 236;
    case 0x014DAC: slope_quarter(obj, x, y, 6); add_y(obj, 2); return 236;
    case 0x014DB4: slope_quarter(obj, x, y, 4); add_y(obj, -10); return 240;
    case 0x014DBE: slope_quarter(obj, x, y, 4); add_y(obj, -6); return 236;
    case 0x014DC6: slope_quarter(obj, x, y, 4); add_y(obj, -2); return 236;
    case 0x014DCE: slope_quarter(obj, x, y, 4); add_y(obj, 2); return 236;
    case 0x014DD6: slope_quarter(obj, x, y, 2); add_y(obj, -10); return 230;
    case 0x014DE0: slope_quarter(obj, x, y, 2); add_y(obj, -6); return 226;
    case 0x014DE8: slope_quarter(obj, x, y, 2); add_y(obj, -2); return 226;
    case 0x014DF0: slope_quarter(obj, x, y, 2); add_y(obj, 2); return 226;
    case 0x014DF8: slope_quarter(obj, x, y, 8); return 186;
    case 0x014DFC: slope_quarter(obj, x, y, 6); return 186;
    case 0x014E00: slope_quarter(obj, x, y, 4); return 186;
    case 0x014E04: slope_quarter(obj, x, y, 2); return 176;
    case 0x014E20: slope_quarter_up(obj, x, y, 5); add_y(obj, -6); return 236;
    case 0x014E2A: slope_quarter_up(obj, x, y, 5); add_y(obj, -10); return 240;
    case 0x014E34: slope_quarter_up(obj, x, y, 5); add_y(obj, 2); return 236;
    case 0x014E3C: slope_quarter_up(obj, x, y, 5); add_y(obj, -2); return 236;
    case 0x014E44: slope_quarter_up(obj, x, y, 3); add_y(obj, -6); return 236;
    case 0x014E4C: slope_quarter_up(obj, x, y, 3); add_y(obj, -10); return 240;
    case 0x014E56: slope_quarter_up(obj, x, y, 3); add_y(obj, 2); return 236;
    case 0x014E5E: slope_quarter_up(obj, x, y, 3); add_y(obj, -2); return 236;
    case 0x014E66: slope_quarter_up(obj, x, y, 1); add_y(obj, -6); return 236;
    case 0x014E6E: slope_quarter_up(obj, x, y, 1); add_y(obj, -10); return 240;
    case 0x014E78: slope_quarter_up(obj, x, y, 1); add_y(obj, 2); return 236;
    case 0x014E80: slope_quarter_up(obj, x, y, 1); add_y(obj, -2); return 236;
    case 0x014E88: slope_quarter_up(obj, x, y, -1); add_y(obj, -6); return 226;
    case 0x014E90: slope_quarter_up(obj, x, y, -1); add_y(obj, -10); return 230;
    case 0x014E9A: slope_quarter_up(obj, x, y, -1); add_y(obj, 2); return 226;
    case 0x014EA2: slope_quarter_up(obj, x, y, -1); add_y(obj, -2); return 226;
    case 0x014EAA: slope_quarter_up(obj, x, y, 5); return 186;
    case 0x014EAE: slope_quarter_up(obj, x, y, 3); return 186;
    case 0x014EB2: slope_quarter_up(obj, x, y, 1); return 186;
    case 0x014EB6: slope_quarter_up(obj, x, y, -1); return 176;
    case 0x014ED2: wall_right(obj, x); return 80;
    case 0x014EEA: wall_left(obj, x); return 88;
    default: break;
    }
    return 0;
}

/* the jump through a slope table, movea.w (d8,pc,d2.w), adda.l #, jmp (a4) */
#define JUMP_CYCLES (14 + 16 + 8)

/* loc_148B0, loc_149EE, loc_14A48, the floor under the middle, the left or the right (bset #0,
 * and #2 when the kind is below $80, on +6), returns its cycles to the rts */
static uint32_t floor_under(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, uint32_t base, uint32_t table)
{
    uint32_t c = 20 + 8;                                  /* bset, cmpi.w */
    set8((uint16_t)(obj + 6), 0);
    if ((int16_t)(kind - 0x80) < 0) { c += 8 + 20; set8((uint16_t)(obj + 6), 2); } else c += 10;
    kind &= 0x7E;
    d2_word(kind);
    c += 8 + 8;                                           /* andi.w, cmpi.w */
    if ((int16_t)(kind - 0x40) >= 0) { snap_down(obj, y); return c + 10 + 80; }
    return c + 12 + JUMP_CYCLES + slope_target(base, table, kind, obj, x, y);
}

/* loc_14AA2, loc_14BBC, loc_14C12, the ceiling over the middle, the left or the right */
static uint32_t ceiling_over(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, uint32_t base, uint32_t table)
{
    if ((int16_t)(kind - 0x80) < 0) { set8((uint16_t)(obj + 6), 2); return 8 + 10 + 20 + 16; }
    set8((uint16_t)(obj + 6), 1);
    kind = (uint16_t)((kind & 0x7E) - 0x40);
    d2_word(kind);
    uint32_t c = 8 + 12 + 20 + 8 + 8;                     /* cmpi.w, bmi.w, bset, andi.w, subi.w */
    if ((int16_t)kind < 0) { snap_up(obj, y); return c + 10 + 88; }
    return c + 12 + JUMP_CYCLES + slope_target(base, table, kind, obj, x, y);
}

/* $01490A, $01497C, the floor at the feet, left or right, a wall ($C0 and up) put out of,
 * a slope's own part ($10-$3F) met */
static uint32_t feet(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, int right)
{
    if ((int16_t)(kind - 0x10) < 0) return 8 + 10 + 16;
    if ((int16_t)(kind - 0xC0) >= 0) {
        if (right) { wall_right(obj, x); return 8 + 12 + 8 + 10 + 80; }
        wall_left(obj, x);
        return 8 + 12 + 8 + 10 + 88;
    }
    uint32_t c = 8 + 12 + 8 + 12 + 4 + 8 + 8;            /* cmpi.w, bmi.w, cmpi.w, bpl.w, move.w, andi.w, cmpi.w */
    uint16_t full = kind;
    kind &= 0x7E;
    d2_word(kind);
    if ((int16_t)(kind - 0x40) >= 0) return c + 10 + 16;
    c += 12 + 8;                                          /* bpl.w, cmpi.w */
    if ((int16_t)(kind - 0x10) >= 0) {
        c += 8 + 20 + 8;
        set8((uint16_t)(obj + 6), 0);
        if ((int16_t)(full - 0x80) < 0) { c += 8 + 20; set8((uint16_t)(obj + 6), 2); } else c += 10;
    } else c += 10;
    c += JUMP_CYCLES;
    if (right) return c + slope_target(0x0149EE, 0x0149BE, kind, obj, x, y);
    return c + slope_target(0x01497C, 0x01494C, kind, obj, x, y);
}

/* $014AF8, $014B5A, the head's, left or right */
static uint32_t head(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, int right)
{
    uint32_t c = 8;                                       /* cmpi.w #$80 */
    if ((int16_t)(kind - 0x80) >= 0) {
        c += 8 + 8;                                       /* bmi.s, cmpi.w #$C0 */
        if ((int16_t)(kind - 0xC0) < 0) {
            if (right) { wall_right(obj, x); return c + 10 + 80; }
            wall_left(obj, x);
            return c + 10 + 88;
        }
        c += 12;
    } else c += 10;
    kind = (uint16_t)((kind & 0x7E) - 0x40);
    d2_word(kind);
    c += 8 + 8;                                           /* andi.w, subi.w */
    if ((int16_t)kind < 0) return c + 10 + 16;
    c += 12 + 8;                                          /* bmi.w, cmpi.w */
    if ((int16_t)(kind - 0x10) >= 0) { c += 8 + 20; set8((uint16_t)(obj + 6), 1); } else c += 10;
    c += JUMP_CYCLES;
    if (right) return c + slope_target(0x014BBC, 0x014B8C, kind, obj, x, y);
    return c + slope_target(0x014B5A, 0x014B2A, kind, obj, x, y);
}

/* $01459A. The kind of the tile at the object's place plus (*x, *y) (*x, *y made the place,
 * `less` is what the map's origin is from the camera, $80), 0 above y $A0, its flips add 8
 * (bit 11) and $40 (bit 12) to a kind not 0. *word is the map's word. */
uint16_t TerrainAt(uint16_t obj, uint16_t less, uint16_t *x, uint16_t *y, uint16_t *word)
{
    /* charged by instruction (the 68000's times, asr.w #2 10, asl.w #4 14), the median was 204 */
    *x = (uint16_t)(*x + rd16((uint16_t)(obj + 0x10)));
    *y = (uint16_t)(*y + rd16((uint16_t)(obj + 0x14)));
    if ((int16_t)(*y - 0xA0) < 0) { cpu_charge_insn(12 + 12 + 8 + 8 + 4 + 4 + 16); *word = 0; reg_d2 = 0; return 0; }
    uint32_t c = 12 + 12 + 8 + 10 + 4 + 4 + 12 + 10 + 8 + 4 + 4 + 12 + 14 + 8 + 4 + 14 + 4 + 8 + 14 + 8;
    *word = map_word(*x, *y, less);
    uint16_t kind = kind_of(*word);
    if (kind) {
        c += 8 + 10;
        if (*word & 0x0800) { c += 8 + 4; kind = (uint16_t)(kind + 8); } else c += 10;
        c += 10;
        if (*word & 0x1000) { c += 8 + 8; kind = (uint16_t)(kind + 0x40); } else c += 10;
    } else c += 10;
    cpu_charge_insn(c + 16);
    d2_word(kind);
    return kind;
}

/* $01458A. The same from the map's origin $80. */
uint16_t TerrainAtFrom(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word)
{
    return TerrainAt(obj, 0x80, x, y, word);
}

/* the routines' time, paid before each probe as the cartridge runs (`on`), or not at all where
 * a caller's fitted cost holds it (TerrainSidesFar, never timed on its own) */
typedef struct { int on; uint32_t c; } Pay;

static void pay(Pay *p)
{
    if (p->on) cpu_charge_insn(p->c);
    p->c = 0;
}

static void pay_end(Pay *p, uint32_t c)
{
    p->c += c;
    pay(p);
}

/* moveq, moveq (or move.w), bsr.w TerrainAt, paid, then the probe */
static uint16_t probe(Pay *p, uint16_t obj, int16_t dx, int16_t dy, uint16_t *x, uint16_t *y)
{
    uint16_t word;
    p->c += 4 + 4 + 18;
    pay(p);
    *x = (uint16_t)dx;
    *y = (uint16_t)dy;
    return TerrainAt(obj, 0x80, x, y, &word);
}

/* lea, lea, move.w #$80,d7 */
#define SETUP_CYCLES (12 + 12 + 8)

/* the floor below, the feet's two sides (24 below), then under the middle, left or right (32
 * below), `falling` only while not going up (the speed y, +$1C, not negative) */
static void terrain_down(Pay *p, uint16_t obj, int falling)
{
    static const struct { int16_t dx; uint32_t base, table; } under[3] = {
        { 0, 0x01490A, 0x0148DA }, { -8, 0x014A48, 0x014A18 }, { 8, 0x014AA2, 0x014A72 } };
    uint16_t x, y, k;
    p->c += SETUP_CYCLES;
    if ((k = probe(p, obj, -8, 24, &x, &y))) {
        p->c += 4 + 8 + 18;                               /* move.w d2,d2, beq.s, bsr.w */
        p->c += feet(obj, x, y, k, 0) + 10;               /* bra.s */
    } else {
        p->c += 4 + 10;
        if ((k = probe(p, obj, 8, 24, &x, &y))) { p->c += 4 + 8 + 18; p->c += feet(obj, x, y, k, 1); }
        else p->c += 4 + 10;
    }
    for (int n = 0; n < 3; n++) {
        if ((k = probe(p, obj, under[n].dx, 32, &x, &y))) {
            p->c += 4 + 8;
            if (falling) {
                p->c += 12;                               /* tst.w $1C(a5) */
                if ((int16_t)rd16((uint16_t)(obj + 0x1C)) < 0) { pay_end(p, 10 + 16); return; }
                p->c += 8;
            }
            pay_end(p, 10 + floor_under(obj, x, y, k, under[n].base, under[n].table));   /* bra.w */
            return;
        }
        p->c += 4 + 10;
    }
    pay_end(p, 16);
}

/* the ceiling above, the head's two sides (24 above), then over the middle, left or right (32
 * above), `rising` only while going up */
static void terrain_up(Pay *p, uint16_t obj, int rising)
{
    static const struct { int16_t dx; uint32_t base, table; } over[3] = {
        { 0, 0x014AF8, 0x014AC8 }, { -8, 0x014C12, 0x014BE2 }, { 8, 0x014C68, 0x014C38 } };
    uint16_t x, y, k;
    p->c += SETUP_CYCLES;
    if ((k = probe(p, obj, -8, -24, &x, &y))) {
        p->c += 4 + 8 + 18;
        p->c += head(obj, x, y, k, 0) + 10;
    } else {
        p->c += 4 + 10;
        if ((k = probe(p, obj, 8, -24, &x, &y))) { p->c += 4 + 8 + 18; p->c += head(obj, x, y, k, 1); }
        else p->c += 4 + 10;
    }
    for (int n = 0; n < 3; n++) {
        if ((k = probe(p, obj, over[n].dx, -32, &x, &y))) {
            p->c += 4 + 8;
            if (rising) {
                p->c += 12;
                if ((int16_t)rd16((uint16_t)(obj + 0x1C)) >= 0) { pay_end(p, 10 + 16); return; }
                p->c += 8;
            }
            pay_end(p, 10 + ceiling_over(obj, x, y, k, over[n].base, over[n].table));
            return;
        }
        p->c += 4 + 10;
    }
    pay_end(p, 16);
}

/* $0146FC. Down, the feet's two sides (24 below), then under the middle, left or right (32
 * below), the first met. */
void TerrainDown(uint16_t obj)
{
    /* charged by instruction (the 68000's times, TerrainAt's its own), paid before each probe
     * as the cartridge runs, the median was 350 */
    Pay p = { 1, 0 };
    terrain_down(&p, obj, 0);
}

/* $014760. The same, the floor only while not going up (the speed y, +$1C, not negative). */
void TerrainDownFalling(uint16_t obj)
{
    /* charged by instruction, as TerrainDown, the median was 252 */
    Pay p = { 1, 0 };
    terrain_down(&p, obj, 1);
}

/* (loc_147D6) Up, the head's two sides (24 above), then over the middle, left or right. */
void TerrainUp(uint16_t obj)
{
    /* charged by instruction, as TerrainDown (its time had been in PlayerCeiling's fit) */
    Pay p = { 1, 0 };
    terrain_up(&p, obj, 0);
}

/* $01483A. The same, the ceiling only while going up. */
void TerrainUpRising(uint16_t obj)
{
    /* charged by instruction, as TerrainDown, the median was 252 */
    Pay p = { 1, 0 };
    terrain_up(&p, obj, 1);
}

/* $014648. The walls 8 left and right of the middle (+7 bits 2, 3 met). */
void TerrainSides(uint16_t obj)
{
    /* charged by instruction, as TerrainDown, the median was 138 */
    Pay p = { 1, SETUP_CYCLES };
    uint16_t x, y, k;
    k = probe(&p, obj, -8, 0, &x, &y);
    p.c += 8;                                             /* cmpi.w */
    if ((int16_t)(k - 0x80) >= 0) {
        p.c += 8 + 20 + 18 + 88;                          /* bmi.s, bset, bsr.w, WallLeft */
        set8((uint16_t)(obj + 7), 2);
        wall_left(obj, x);
    } else p.c += 10;
    k = probe(&p, obj, 8, 0, &x, &y);
    p.c += 8;
    if ((int16_t)(k - 0x80) >= 0) {
        p.c += 8 + 20 + 18 + 80;
        set8((uint16_t)(obj + 7), 3);
        wall_right(obj, x);
    } else p.c += 10;
    pay_end(&p, 16);
}

/* loc_14694, the walls 8 left and right of the middle, and at `far` from it */
static void sides_far(Pay *p, uint16_t obj, int16_t far)
{
    uint16_t x, y, k;
    p->c += SETUP_CYCLES;
    k = probe(p, obj, -8, 0, &x, &y);
    p->c += 8;                                            /* cmpi.w */
    if ((int16_t)(k - 0x80) >= 0) {
        p->c += 8 + 20 + 18 + 88 + 10;                    /* bmi.s, bset, bsr.w, WallLeft, bra.s */
        set8((uint16_t)(obj + 7), 2);
        wall_left(obj, x);
    } else {
        p->c += 10;
        k = probe(p, obj, -8, far, &x, &y);
        p->c += 8;
        if ((int16_t)(k - 0x80) >= 0) {
            p->c += 8 + 18 + 88;
            wall_left(obj, x);
        } else p->c += 10;
    }
    k = probe(p, obj, 8, 0, &x, &y);
    p->c += 8;
    if ((int16_t)(k - 0x80) >= 0) {
        set8((uint16_t)(obj + 7), 3);
        wall_right(obj, x);
        pay_end(p, 8 + 20 + 10 + 80);                     /* bmi.s, bset, bra.w WallRight */
        return;
    }
    p->c += 10;
    k = probe(p, obj, 8, far, &x, &y);
    p->c += 8;
    if ((int16_t)(k - 0x80) >= 0) {
        wall_right(obj, x);
        pay_end(p, 8 + 10 + 80);
        return;
    }
    pay_end(p, 10 + 16);
}

void TerrainSidesFar(uint16_t obj, int16_t far)
{
    Pay p = { 0, 0 };
    sides_far(&p, obj, far);
}

/* $01468A. The same, and 24 toward where it goes (above when going down, below when going up). */
void TerrainSidesTall(uint16_t obj)
{
    /* charged by instruction, as TerrainDown, the median was 286 */
    int up = (int16_t)rd16((uint16_t)(obj + 0x1C)) < 0;
    Pay p = { 1, 4 + 12 + (up ? 10 : 8 + 4) };           /* moveq, tst.w, bmi.s (moveq) */
    sides_far(&p, obj, up ? 24 : -24);
}

/* $0144F2. The kind of the tile at (x, y) on the screen (its flips not counted), *word the
 * map's word. */
uint16_t TileAt(uint16_t x, uint16_t y, uint16_t *word)
{
    *word = map_word(x, y, 0x80);
    uint16_t kind = kind_of(*word);
    d2_word(kind);
    return kind;
}

/* $0144CC. The tile at the object's place. */
uint16_t TileUnder(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word)
{
    *x = rd16((uint16_t)(obj + 0x10));
    *y = rd16((uint16_t)(obj + 0x14));
    return TileAt(*x, *y, word);
}

/* $0144EA. The tile at the object's place plus (*x, *y). */
uint16_t TileNear(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word)
{
    *x = (uint16_t)(*x + rd16((uint16_t)(obj + 0x10)));
    *y = (uint16_t)(*y + rd16((uint16_t)(obj + 0x14)));
    return TileAt(*x, *y, word);
}

/* $0145F4. The tile at the object's place, when it is a wall ($80 and up), else 0. */
uint16_t WallUnder(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word)
{
    /* TileUnder's and TileAt's code over again in its own (no call, their time is its) */
    *x = rd16((uint16_t)(obj + 0x10));
    *y = rd16((uint16_t)(obj + 0x14));
    *word = map_word(*x, *y, 0x80);
    uint16_t k = kind_of(*word);
    d2_word(k);
    if (k && (int16_t)(k - 0x80) < 0) { k = 0; reg_d2 = 0; }
    return k;
}

/* $014534. y up to the top of y's cell, the speed y 0. */
void AlignUp(uint16_t obj, uint16_t y)
{
    add_y(obj, (int16_t)-((y - rd16(v_camY)) & 7));
    wr32((uint16_t)(obj + 0x1C), 0);
}

/* $014548. y down to the bottom of y's cell, the speed y 0. */
void AlignDown(uint16_t obj, uint16_t y)
{
    add_y(obj, (int16_t)((uint16_t)(0 - (y - rd16(v_camY)) - 1) & 7));
    wr32((uint16_t)(obj + 0x1C), 0);
}

/* the platform's box against the object's, x within its +$28-+$2A (from its place +$48) and
 * the object's 8 either side, y its +$4A +-6 against the object's -$1A..+$26 (the last test
 * skipped when skip_top is set) */
/* the 68000's time of PlatformLand's and PlatformStand's four tests (as BlastEm takes them)
 * by the test that failed, or none */
static uint32_t on_platform_cycles(uint16_t obj, uint16_t p)
{
    uint16_t px = rd16((uint16_t)(p + 0x48)), py = rd16((uint16_t)(p + 0x4A));
    uint16_t x = rd16((uint16_t)(obj + 0x10)), y = rd16((uint16_t)(obj + 0x14));
    if ((int16_t)((uint16_t)(rd16((uint16_t)(p + 0x28)) + px) - (uint16_t)(x + 8)) >= 0) return 54;
    if ((int16_t)((uint16_t)(rd16((uint16_t)(p + 0x2A)) + px) - (uint16_t)(x - 8)) < 0) return 110;
    if ((int16_t)((uint16_t)(py - 6) - (uint16_t)(y + 0x26)) >= 0) return 158;
    if ((int16_t)((uint16_t)(py + 6) - (uint16_t)(y - 0x1A)) < 0) return 206;
    return 204;
}

static int on_platform(uint16_t obj, uint16_t p, int skip_top)
{
    uint16_t px = rd16((uint16_t)(p + 0x48)), py = rd16((uint16_t)(p + 0x4A));
    uint16_t x = rd16((uint16_t)(obj + 0x10)), y = rd16((uint16_t)(obj + 0x14));
    if ((int16_t)((uint16_t)(rd16((uint16_t)(p + 0x28)) + px) - (uint16_t)(x + 8)) >= 0) return 0;
    if ((int16_t)((uint16_t)(rd16((uint16_t)(p + 0x2A)) + px) - (uint16_t)(x - 8)) < 0) return 0;
    if ((int16_t)((uint16_t)(py - 6) - (uint16_t)(y + 0x26)) >= 0) return 0;
    if (skip_top) return 1;
    return (int16_t)((uint16_t)(py + 6) - (uint16_t)(y - 0x1A)) >= 0;
}

/* the platform's move this frame (its last place less this one, negated) */
static uint16_t platform_dx(uint16_t p)
{
    return (uint16_t)(0 - (rd16((uint16_t)(p + 0x4C)) - rd16((uint16_t)(p + 0x48))));
}

/* $014304. Landing on a platform (not going up), onto its top ($20 above its y), carried with
 * it and the camera. */
void PlatformLand(uint16_t obj, uint16_t p)
{
    /* charged by instruction (the 68000's times), 38 rising, 24, the tests, 16 off, 168 landing */
    if ((int16_t)rd16((uint16_t)(obj + 0x1C)) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 12 + on_platform_cycles(obj, p) + (on_platform(obj, p, 0) ? 152 + 16 : 16));
    if (!on_platform(obj, p, 0)) return;
    wr32((uint16_t)(obj + 0x1C), 0);
    set8((uint16_t)(obj + 6), 0);
    set8((uint16_t)(p + 6), 0);
    uint16_t dx = (uint16_t)(platform_dx(p) + rd16(v_camDX));
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x10)) + dx));
    wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(p + 0x4A)) - 0x20));
}

/* $014386. Standing on a platform, going up, kept under its top, else onto it, carried with it. */
void PlatformStand(uint16_t obj, uint16_t p)
{
    /* charged by instruction (the 68000's times), the tests, 16 off, 12 and 166 standing, 66
     * or 76 rising */
    uint32_t c = on_platform_cycles(obj, p);
    if (!on_platform(obj, p, 0)) { cpu_charge_insn(c + 16); return; }
    c += 12;
    if ((int16_t)rd16((uint16_t)(obj + 0x1C)) < 0) {
        uint16_t top = (uint16_t)(rd16((uint16_t)(p + 0x4A)) - 0x20);
        if ((int16_t)(top - rd16((uint16_t)(obj + 0x14))) >= 0) { cpu_charge_insn(c + 8 + 12 + 8 + 12 + 10 + 16); return; }
        cpu_charge_insn(c + 8 + 12 + 8 + 12 + 8 + 12 + 16);
        wr16((uint16_t)(obj + 0x14), top);
        return;
    }
    cpu_charge_insn(c + 166);
    wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(p + 0x4A)) - 0x20));
    wr32((uint16_t)(obj + 0x1C), 0);
    set8((uint16_t)(obj + 6), 0);
    set8((uint16_t)(p + 6), 0);
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x10)) + platform_dx(p)));
}

/* $014416. Hanging under a platform (its +6 cleared first, not while going down), $20 below its
 * y, carried. Upside down (bit 4 of +$E), the last test of the box is skipped. */
void PlatformUnder(uint16_t obj, uint16_t p)
{
    /* charged by instruction (the 68000's times, the fit was 398), 32 and the beq.s or bpl.w,
     * the tests as PlatformLand's (the btst #4 and its bne.s before the last), 16 off, 168 on */
    uint32_t c = 16 + 16;
    wr16((uint16_t)(p + 6), 0);
    int32_t vy = (int32_t)rd32((uint16_t)(obj + 0x1C));
    if (vy > 0) { cpu_charge_insn(c + 8 + 10 + 16); return; }
    c += vy ? 8 + 12 : 10;
    int skip = bit8((uint16_t)(obj + 0xE), 4);
    uint32_t t = on_platform_cycles(obj, p);
    if (t > 158) t = skip ? 156 + 16 + 10 : 156 + 16 + 8 + 40 + (t == 206 ? 10 : 8);
    if (!on_platform(obj, p, skip)) { cpu_charge_insn(c + t + 16); return; }
    cpu_charge_insn(c + t + 168);
    wr32((uint16_t)(obj + 0x1C), 0);
    set8((uint16_t)(obj + 6), 1);
    set8((uint16_t)(p + 6), 1);
    uint16_t dx = (uint16_t)(platform_dx(p) + rd16(v_camDX));
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x10)) + dx));
    wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(p + 0x4A)) + 0x20));
}

/* $0142EC. The object against one platform, by the platform's +$46 (the table at $142FC
 * nothing, land, under, stand). */
void PlatformContact(uint16_t obj, uint16_t p)
{
    uint32_t at = 0x014304 + (uint32_t)(int32_t)(int16_t)rom16(0x0142FC + rd16((uint16_t)(p + 0x46)));
    switch (at) {
    case 0x014304: PlatformLand(obj, p); return;
    case 0x014386: PlatformStand(obj, p); return;
    case 0x014416: PlatformUnder(obj, p); return;
    default: return;                       /* $0142EA, rts */
    }
}

/* $0142D8. The object against every platform. */
void PlatformsCheck(uint16_t obj)
{
    uint16_t list = v_platformList;
    uint16_t k = rd16(v_platformCount);
    /* charged by instruction (the 68000's times), 20, then 26 before each platform's bsr.s, the
     * dbf after, the rts */
    if ((int16_t)k < 0) { cpu_charge_insn(8 + 12 + 10 + 16); return; }
    uint32_t c = 8 + 12 + 8;
    do {
        uint16_t p = rd16(list);
        list = (uint16_t)(list + 2);
        cpu_charge_insn(c + 8 + 18);
        PlatformContact(obj, p);
        c = 10;
    } while (k-- != 0);
    cpu_charge_insn(14 + 16);
}
