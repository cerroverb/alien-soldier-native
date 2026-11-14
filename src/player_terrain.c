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
 * bsr to one of the slopes above, then a step of y. */
static void slope_target(uint32_t base, uint32_t table, uint16_t i, uint16_t obj, uint16_t x, uint16_t y)
{
    uint32_t at = base + (uint32_t)(int32_t)(int16_t)rom16(table + i);
    switch (at) {
    case 0x014C68: return;
    case 0x014C72: snap_down(obj, y); return;
    case 0x014C86: snap_up(obj, y); return;
    case 0x014C9E: slope_half(obj, x, y, 8); add_y(obj, -12); return;
    case 0x014CAA: slope_half(obj, x, y, 8); add_y(obj, -4); return;
    case 0x014CB2: slope_half(obj, x, y, 8); add_y(obj, 4); return;
    case 0x014CBA: slope_half(obj, x, y, 8); add_y(obj, 12); return;
    case 0x014CC4: slope_half(obj, x, y, 4); add_y(obj, -12); return;
    case 0x014CCE: slope_half(obj, x, y, 4); add_y(obj, -4); return;
    case 0x014CD6: slope_half(obj, x, y, 4); add_y(obj, 4); return;
    case 0x014CDE: slope_half(obj, x, y, 4); add_y(obj, 12); return;
    case 0x014CE8: slope_half(obj, x, y, 8); return;
    case 0x014CEC: slope_half(obj, x, y, 4); return;
    case 0x014D08: slope_even(obj, x, y, 4); add_y(obj, 4); return;
    case 0x014D10: slope_even(obj, x, y, 4); add_y(obj, -12); return;
    case 0x014D1A: slope_even(obj, x, y, 4); add_y(obj, -4); return;
    case 0x014D22: slope_even(obj, x, y, 4); add_y(obj, 12); return;
    case 0x014D2C: slope_even(obj, x, y, 0); add_y(obj, 4); return;
    case 0x014D34: slope_even(obj, x, y, 0); add_y(obj, -12); return;
    case 0x014D3E: slope_even(obj, x, y, 0); add_y(obj, -4); return;
    case 0x014D46: slope_even(obj, x, y, 0); add_y(obj, 12); return;
    case 0x014D50: slope_even(obj, x, y, 4); return;
    case 0x014D54: slope_even(obj, x, y, 0); return;
    case 0x014D6E: slope_quarter(obj, x, y, 8); add_y(obj, -10); return;
    case 0x014D7A: slope_quarter(obj, x, y, 8); add_y(obj, -6); return;
    case 0x014D82: slope_quarter(obj, x, y, 8); add_y(obj, -2); return;
    case 0x014D8A: slope_quarter(obj, x, y, 8); add_y(obj, 2); return;
    case 0x014D92: slope_quarter(obj, x, y, 6); add_y(obj, -10); return;
    case 0x014D9C: slope_quarter(obj, x, y, 6); add_y(obj, -6); return;
    case 0x014DA4: slope_quarter(obj, x, y, 6); add_y(obj, -2); return;
    case 0x014DAC: slope_quarter(obj, x, y, 6); add_y(obj, 2); return;
    case 0x014DB4: slope_quarter(obj, x, y, 4); add_y(obj, -10); return;
    case 0x014DBE: slope_quarter(obj, x, y, 4); add_y(obj, -6); return;
    case 0x014DC6: slope_quarter(obj, x, y, 4); add_y(obj, -2); return;
    case 0x014DCE: slope_quarter(obj, x, y, 4); add_y(obj, 2); return;
    case 0x014DD6: slope_quarter(obj, x, y, 2); add_y(obj, -10); return;
    case 0x014DE0: slope_quarter(obj, x, y, 2); add_y(obj, -6); return;
    case 0x014DE8: slope_quarter(obj, x, y, 2); add_y(obj, -2); return;
    case 0x014DF0: slope_quarter(obj, x, y, 2); add_y(obj, 2); return;
    case 0x014DF8: slope_quarter(obj, x, y, 8); return;
    case 0x014DFC: slope_quarter(obj, x, y, 6); return;
    case 0x014E00: slope_quarter(obj, x, y, 4); return;
    case 0x014E04: slope_quarter(obj, x, y, 2); return;
    case 0x014E20: slope_quarter_up(obj, x, y, 5); add_y(obj, -6); return;
    case 0x014E2A: slope_quarter_up(obj, x, y, 5); add_y(obj, -10); return;
    case 0x014E34: slope_quarter_up(obj, x, y, 5); add_y(obj, 2); return;
    case 0x014E3C: slope_quarter_up(obj, x, y, 5); add_y(obj, -2); return;
    case 0x014E44: slope_quarter_up(obj, x, y, 3); add_y(obj, -6); return;
    case 0x014E4C: slope_quarter_up(obj, x, y, 3); add_y(obj, -10); return;
    case 0x014E56: slope_quarter_up(obj, x, y, 3); add_y(obj, 2); return;
    case 0x014E5E: slope_quarter_up(obj, x, y, 3); add_y(obj, -2); return;
    case 0x014E66: slope_quarter_up(obj, x, y, 1); add_y(obj, -6); return;
    case 0x014E6E: slope_quarter_up(obj, x, y, 1); add_y(obj, -10); return;
    case 0x014E78: slope_quarter_up(obj, x, y, 1); add_y(obj, 2); return;
    case 0x014E80: slope_quarter_up(obj, x, y, 1); add_y(obj, -2); return;
    case 0x014E88: slope_quarter_up(obj, x, y, -1); add_y(obj, -6); return;
    case 0x014E90: slope_quarter_up(obj, x, y, -1); add_y(obj, -10); return;
    case 0x014E9A: slope_quarter_up(obj, x, y, -1); add_y(obj, 2); return;
    case 0x014EA2: slope_quarter_up(obj, x, y, -1); add_y(obj, -2); return;
    case 0x014EAA: slope_quarter_up(obj, x, y, 5); return;
    case 0x014EAE: slope_quarter_up(obj, x, y, 3); return;
    case 0x014EB2: slope_quarter_up(obj, x, y, 1); return;
    case 0x014EB6: slope_quarter_up(obj, x, y, -1); return;
    case 0x014ED2: wall_right(obj, x); return;
    case 0x014EEA: wall_left(obj, x); return;
    default: break;
    }
}

/* bset #0 (and #2 when the kind is below $80) on +6 */
static void floor_met(uint16_t obj, uint16_t kind)
{
    set8((uint16_t)(obj + 6), 0);
    if ((int16_t)(kind - 0x80) < 0) set8((uint16_t)(obj + 6), 2);
}

/* loc_148B0, loc_149EE, loc_14A48, the floor under the middle, the left or the right */
static void floor_under(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, uint32_t base, uint32_t table)
{
    floor_met(obj, kind);
    kind &= 0x7E;
    d2_word(kind);
    if ((int16_t)(kind - 0x40) >= 0) { snap_down(obj, y); return; }
    slope_target(base, table, kind, obj, x, y);
}

/* loc_14AA2, loc_14BBC, loc_14C12, the ceiling over the middle, the left or the right */
static void ceiling_over(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, uint32_t base, uint32_t table)
{
    if ((int16_t)(kind - 0x80) < 0) { set8((uint16_t)(obj + 6), 2); return; }
    set8((uint16_t)(obj + 6), 1);
    kind = (uint16_t)((kind & 0x7E) - 0x40);
    d2_word(kind);
    if ((int16_t)kind < 0) { snap_up(obj, y); return; }
    slope_target(base, table, kind, obj, x, y);
}

/* $01490A, $01497C, the floor at the feet, left or right, a wall ($C0 and up) put out of,
 * a slope's own part ($10-$3F) met */
static void feet(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, int right)
{
    if ((int16_t)(kind - 0x10) < 0) return;
    if ((int16_t)(kind - 0xC0) >= 0) {
        if (right) wall_right(obj, x); else wall_left(obj, x);
        return;
    }
    uint16_t full = kind;
    kind &= 0x7E;
    d2_word(kind);
    if ((int16_t)(kind - 0x40) >= 0) return;
    if ((int16_t)(kind - 0x10) >= 0) {
        set8((uint16_t)(obj + 6), 0);
        if ((int16_t)(full - 0x80) < 0) set8((uint16_t)(obj + 6), 2);
    }
    if (right) slope_target(0x0149EE, 0x0149BE, kind, obj, x, y);
    else slope_target(0x01497C, 0x01494C, kind, obj, x, y);
}

/* $014AF8, $014B5A, the head's, left or right */
static void head(uint16_t obj, uint16_t x, uint16_t y, uint16_t kind, int right)
{
    if ((int16_t)(kind - 0x80) >= 0 && (int16_t)(kind - 0xC0) < 0) {
        if (right) wall_right(obj, x); else wall_left(obj, x);
        return;
    }
    kind = (uint16_t)((kind & 0x7E) - 0x40);
    d2_word(kind);
    if ((int16_t)kind < 0) return;
    if ((int16_t)(kind - 0x10) >= 0) set8((uint16_t)(obj + 6), 1);
    if (right) slope_target(0x014BBC, 0x014B8C, kind, obj, x, y);
    else slope_target(0x014B5A, 0x014B2A, kind, obj, x, y);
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

static uint16_t probe(uint16_t obj, int16_t dx, int16_t dy, uint16_t *x, uint16_t *y)
{
    uint16_t word;
    *x = (uint16_t)dx;
    *y = (uint16_t)dy;
    return TerrainAt(obj, 0x80, x, y, &word);
}

/* $0146FC. Down, the feet's two sides (24 below), then under the middle, left or right (32
 * below), the first met. */
void TerrainDown(uint16_t obj)
{
    uint16_t x, y, k;
    if ((k = probe(obj, -8, 24, &x, &y))) feet(obj, x, y, k, 0);
    else if ((k = probe(obj, 8, 24, &x, &y))) feet(obj, x, y, k, 1);
    if ((k = probe(obj, 0, 32, &x, &y))) { floor_under(obj, x, y, k, 0x01490A, 0x0148DA); return; }
    if ((k = probe(obj, -8, 32, &x, &y))) { floor_under(obj, x, y, k, 0x014A48, 0x014A18); return; }
    if ((k = probe(obj, 8, 32, &x, &y))) floor_under(obj, x, y, k, 0x014AA2, 0x014A72);
}

/* $014760. The same, the floor only while not going up (the speed y, +$1C, not negative). */
void TerrainDownFalling(uint16_t obj)
{
    uint16_t x, y, k;
    if ((k = probe(obj, -8, 24, &x, &y))) feet(obj, x, y, k, 0);
    else if ((k = probe(obj, 8, 24, &x, &y))) feet(obj, x, y, k, 1);
    if ((k = probe(obj, 0, 32, &x, &y))) {
        if ((int16_t)rd16((uint16_t)(obj + 0x1C)) >= 0) floor_under(obj, x, y, k, 0x01490A, 0x0148DA);
        return;
    }
    if ((k = probe(obj, -8, 32, &x, &y))) {
        if ((int16_t)rd16((uint16_t)(obj + 0x1C)) >= 0) floor_under(obj, x, y, k, 0x014A48, 0x014A18);
        return;
    }
    if ((k = probe(obj, 8, 32, &x, &y)) && (int16_t)rd16((uint16_t)(obj + 0x1C)) >= 0)
        floor_under(obj, x, y, k, 0x014AA2, 0x014A72);
}

/* (loc_147D6) Up, the head's two sides (24 above), then over the middle, left or right. */
void TerrainUp(uint16_t obj)
{
    uint16_t x, y, k;
    if ((k = probe(obj, -8, -24, &x, &y))) head(obj, x, y, k, 0);
    else if ((k = probe(obj, 8, -24, &x, &y))) head(obj, x, y, k, 1);
    if ((k = probe(obj, 0, -32, &x, &y))) { ceiling_over(obj, x, y, k, 0x014AF8, 0x014AC8); return; }
    if ((k = probe(obj, -8, -32, &x, &y))) { ceiling_over(obj, x, y, k, 0x014C12, 0x014BE2); return; }
    if ((k = probe(obj, 8, -32, &x, &y))) ceiling_over(obj, x, y, k, 0x014C68, 0x014C38);
}

/* $01483A. The same, the ceiling only while going up. */
void TerrainUpRising(uint16_t obj)
{
    uint16_t x, y, k;
    if ((k = probe(obj, -8, -24, &x, &y))) head(obj, x, y, k, 0);
    else if ((k = probe(obj, 8, -24, &x, &y))) head(obj, x, y, k, 1);
    if ((k = probe(obj, 0, -32, &x, &y))) {
        if ((int16_t)rd16((uint16_t)(obj + 0x1C)) < 0) ceiling_over(obj, x, y, k, 0x014AF8, 0x014AC8);
        return;
    }
    if ((k = probe(obj, -8, -32, &x, &y))) {
        if ((int16_t)rd16((uint16_t)(obj + 0x1C)) < 0) ceiling_over(obj, x, y, k, 0x014C12, 0x014BE2);
        return;
    }
    if ((k = probe(obj, 8, -32, &x, &y)) && (int16_t)rd16((uint16_t)(obj + 0x1C)) < 0)
        ceiling_over(obj, x, y, k, 0x014C68, 0x014C38);
}

/* $014648. The walls 8 left and right of the middle (+7 bits 2, 3 met). */
void TerrainSides(uint16_t obj)
{
    uint16_t x, y;
    if ((int16_t)(probe(obj, -8, 0, &x, &y) - 0x80) >= 0) {
        set8((uint16_t)(obj + 7), 2);
        wall_left(obj, x);
    }
    if ((int16_t)(probe(obj, 8, 0, &x, &y) - 0x80) >= 0) {
        set8((uint16_t)(obj + 7), 3);
        wall_right(obj, x);
    }
}

/* loc_14694, the walls 8 left and right of the middle, and at `far` from it */
void TerrainSidesFar(uint16_t obj, int16_t far)
{
    uint16_t x, y;
    if ((int16_t)(probe(obj, -8, 0, &x, &y) - 0x80) >= 0) {
        set8((uint16_t)(obj + 7), 2);
        wall_left(obj, x);
    } else if ((int16_t)(probe(obj, -8, far, &x, &y) - 0x80) >= 0) {
        wall_left(obj, x);
    }
    if ((int16_t)(probe(obj, 8, 0, &x, &y) - 0x80) >= 0) {
        set8((uint16_t)(obj + 7), 3);
        wall_right(obj, x);
        return;
    }
    if ((int16_t)(probe(obj, 8, far, &x, &y) - 0x80) >= 0) wall_right(obj, x);
}

/* $01468A. The same, and 24 toward where it goes (above when going down, below when going up). */
void TerrainSidesTall(uint16_t obj)
{
    TerrainSidesFar(obj, (int16_t)rd16((uint16_t)(obj + 0x1C)) < 0 ? 24 : -24);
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
    if ((int16_t)rd16((uint16_t)(obj + 0x1C)) < 0) return;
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
    if (!on_platform(obj, p, 0)) return;
    if ((int16_t)rd16((uint16_t)(obj + 0x1C)) < 0) {
        uint16_t top = (uint16_t)(rd16((uint16_t)(p + 0x4A)) - 0x20);
        if ((int16_t)(top - rd16((uint16_t)(obj + 0x14))) >= 0) return;
        wr16((uint16_t)(obj + 0x14), top);
        return;
    }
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
    wr16((uint16_t)(p + 6), 0);
    if ((int32_t)rd32((uint16_t)(obj + 0x1C)) > 0) return;
    if (!on_platform(obj, p, bit8((uint16_t)(obj + 0xE), 4))) return;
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
    if ((int16_t)k < 0) return;
    do {
        uint16_t p = rd16(list);
        list = (uint16_t)(list + 2);
        PlatformContact(obj, p);
    } while (k-- != 0);
}
