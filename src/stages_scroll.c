/* The camera and the planes' maps. The camera (v_camX, v_camY, 16.16) follows the player, a
 * stage's map is drawn from three levels of tables a plane descriptor names (16 bytes in the
 * cartridge, the layout, a byte per block of 256 pixels, 32 to a row, the blocks, a byte per
 * chunk of 32 pixels, 8 x 8 to a block, the chunks, 4 x 4 tile words each, then a word set when
 * the plane's copy in RAM at $FF0000 is written too, and the VDP command word of its VRAM).
 * World y is drawn negated. A column or a row coming into view goes to the staging buffer at
 * v_tileStage and is queued for the vertical blank's DMA, DrawScreen writes a whole screen
 * straight to the VDP. ScrollTables writes the scroll tables from the camera and the planes'
 * modes (v_scrollModeA, B). */
#include "game.h"

#define PLAYER 0xA400
#define REG(n) (v_vdpRegs + 2 * (n))
#define SCROLL_MODE (REG(11) + 1)
#define PLANE_A      0x11316         /* layout $FF7000, blocks $FF6000, chunks $FF4000, RAM copy, VRAM $C000 */
#define PLANE_A_ONLY 0x11326         /* the same without the RAM copy */
#define PLANE_B      0x11336         /* layout $FF7000, blocks $FF6800, chunks $FF2000, VRAM $E000 */
#define PLANE_A_ON_B 0x11346         /* plane A's tables, to VRAM $E000 */
#define DRAW_A   (v_drawWork + 0)    /* word, the layout's column (x >> 8), or row (y >> 3 & $3E0) */
#define DRAW_B   (v_drawWork + 2)    /* word, the block's column of chunks, or row */
#define DRAW_C   (v_drawWork + 4)    /* word, the chunk's tile pair, or row */
#define DRAW_MAP (v_drawWork + 6)     /* long, where it goes in the RAM copy ($FFFF0000 + offset) */

/* a descriptor's tables */
static uint32_t layout_of(uint32_t desc) { return bus_rd32(desc); }
static uint32_t blocks_of(uint32_t desc) { return bus_rd32(desc + 4); }
static uint32_t chunks_of(uint32_t desc) { return bus_rd32(desc + 8); }
static uint16_t copied(uint32_t desc) { return bus_rd16(desc + 12); }
static uint16_t vram_of(uint32_t desc) { return bus_rd16(desc + 14); }

/* ---- the camera ---- */

/* $0102FC. The player past x $F0 pushes the camera right, by an eighth of the distance, 6
 * pixels a frame at most (not while v_playerAction bit 5, or with no player). */
void CameraFollowRight(uint16_t obj)
{
    /* charged by instruction (the 68000's times), the median was 160, the camera moving */
    if (bit8(v_playerAction, 5)) { cpu_charge_insn(16 + 10 + 16); return; }
    if (!rd16(obj)) { cpu_charge_insn(16 + 12 + 8 + 10 + 16); return; }
    uint16_t d = (uint16_t)(rd16((uint16_t)(obj + 0x10)) - 0xF0);
    uint32_t c = 16 + 12 + 8 + 8 + 4 + 12 + 8;            /* btst, bne.w, tst.w, beq.s, moveq, move.w, subi.w */
    if ((int16_t)d < 0) { cpu_charge_insn(c + 10 + 16); return; }
    uint32_t step = (uint32_t)((int32_t)((uint32_t)d << 16) >> 3);
    c += 8 + 4 + 14 + 14;                                 /* bmi.s, swap, asr.l #3, cmpi.l */
    if ((int32_t)(step - 0x60000) >= 0) { c += 8 + 12; step = 0x60000; } else c += 10;
    wr32(v_camX, rd32(v_camX) + step);
    cpu_charge_insn(c + 24 + 16);                         /* add.l, rts */
}

/* the camera moved by -d (a word) << 16 >> shift, 6 pixels at most, kept to the right of
 * v_camMinX or the left of v_camMaxX, each returns its 68000 time from the neg.w to the rts */
static uint32_t camera_right(uint16_t d, int shift)
{
    uint32_t c = 4 + 4 + 8 + 2 * (uint32_t)shift + 14 + 8 + 4 + 12 + 4 + 6;
    uint32_t cam = rd32(v_camX);
    uint32_t step = (uint32_t)((int32_t)((uint32_t)(uint16_t)-d << 16) >> shift);
    if ((int32_t)(step - 0x60000) >= 0) { step = 0x60000; c += 8 + 12; } else c += 10;
    cam += step;
    uint32_t limit = (uint32_t)rd16(v_camMaxX) << 16;
    int32_t e = (int32_t)(limit - cam);
    if (e <= 0) { cam = limit; c += (e ? 8 + 10 : 10) + 4 + 16 + 16; } else c += 8 + 8 + 16 + 16;
    wr32(v_camX, cam);
    return c;
}

static uint32_t camera_left(uint16_t d, int shift)
{
    uint32_t c = 4 + 4 + 8 + 2 * (uint32_t)shift + 14 + 8 + 4 + 12 + 4 + 6;
    uint32_t cam = rd32(v_camX);
    uint32_t step = (uint32_t)((int32_t)((uint32_t)(uint16_t)-d << 16) >> shift);
    if ((int32_t)(step - 0xFFFA0000u) < 0) { step = 0xFFFA0000u; c += 8 + 12; } else c += 10;
    cam += step;
    uint32_t limit = (uint32_t)rd16(v_camMinX) << 16;
    int32_t e = (int32_t)(limit - cam);
    if (e >= 0) { cam = limit; c += (e ? 8 + 10 : 10) + 4 + 16 + 16; } else c += 8 + 8 + 16 + 16;
    wr32(v_camX, cam);
    return c;
}

/* the camera towards the player, its x against `left` facing left (+$E bit 3), `right` facing
 * right, by an eighth of the distance on the side it faces, a sixteenth behind it. Charged by
 * instruction (the 68000's times), `jump` the bra.w CameraFollowX takes to the shared code */
static void camera_follow(uint16_t obj, uint16_t left, uint16_t right, uint32_t jump)
{
    if (bit8(v_playerAction, 5)) { cpu_charge_insn(16 + 10 + 16); return; }
    if (!rd16(obj)) { cpu_charge_insn(16 + 12 + 8 + 10 + 16); return; }
    uint32_t c = 16 + 12 + 8 + 12 + 4 + 16 + jump + 4 + 16 + 8 + 12;
    uint16_t x = rd16((uint16_t)(obj + 0x10));
    if (bit8((uint16_t)(obj + 0xE), 3)) {
        uint16_t d = (uint16_t)(left - x);
        c += 8;
        if ((int16_t)d >= 0) c += 10 + camera_left(d, 3);
        else c += 8 + 4 + camera_right(d, 4);
    } else {
        uint16_t d = (uint16_t)(right - x);
        c += 10;
        if ((int16_t)d < 0) c += 10 + camera_right(d, 3);
        else c += 8 + 4 + camera_left(d, 4);
    }
    cpu_charge_insn(c);
}

/* $010086. The camera kept $C8 ahead of the player facing left, $178 facing right. */
void CameraFollowX(uint16_t obj) { camera_follow(obj, 0xC8, 0x178, 10); }

/* $01019A. The camera centred on the player ($120 either way). */
void CameraFollowXCentre(uint16_t obj) { camera_follow(obj, 0x120, 0x120, 0); }

/* $010366. The player above y $108 pushes the camera up (v_camY grows), by an eighth of the
 * distance, 6 pixels a frame at most. */
void CameraFollowUp(uint16_t obj)
{
    if (!rd16(obj)) return;
    uint16_t d = (uint16_t)(rd16((uint16_t)(obj + 0x14)) - 0x108);
    if ((int16_t)d >= 0) return;
    uint32_t step = (uint32_t)((int32_t)((uint32_t)(uint16_t)-d << 16) >> 3);
    if ((int32_t)(step - 0x60000) >= 0) step = 0x60000;
    wr32(v_camY, rd32(v_camY) + step);
}

/* $0102E0. Plane B at a quarter of the camera's x. */
void ParallaxQuarter(void)
{
    wr16(v_camBX, (uint16_t)((int16_t)rd16(v_camX) >> 2));
}

/* $0102EC. Plane B moved by a quarter of the camera's last move. */
void ParallaxDelta(void)
{
    uint32_t d = (uint32_t)((int32_t)((uint32_t)rd16(v_camDX) << 16) >> 2);
    wr32(v_camBX, rd32(v_camBX) + d);
}

/* ---- columns ---- */

/* a column's place across the planes, from its x */
static void column_start(uint16_t x)
{
    wr16(DRAW_A, (uint16_t)(x >> 8));
    wr16(DRAW_B, (uint16_t)((x >> 5) & 7));
    wr16(DRAW_C, (uint16_t)((x >> 2) & 6));
    wr32(DRAW_MAP, 0xFFFF0000u | ((x >> 2) & 0x7E));
}

/* the chunk under the column at (negated) y, its tile pair's offset in the chunks */
static uint16_t column_chunk(uint32_t desc, uint16_t y)
{
    uint16_t block = (uint16_t)(bus_rd8(layout_of(desc) + (uint16_t)(rd16(DRAW_A) + ((y >> 3) & 0x3E0))) << 6);
    uint16_t at = (uint16_t)(rd16(DRAW_B) + ((y >> 2) & 0x38) + block);
    return (uint16_t)(bus_rd8(blocks_of(desc) + at) << 5);
}

/* a chunk's tiles in the column into the RAM copy, `rows` of them from the first */
static void column_map(uint32_t tiles, uint16_t y, int rows)
{
    uint16_t at = (uint16_t)(rd32(DRAW_MAP) + ((y << 4) & 0x1E00));
    reg_d2 = 0xFFFF0000u | at;
    for (int r = 0; r < rows; r++)
        wr16((uint16_t)(at + 0x80 * r), bus_rd16(tiles + 8 * r));
}

/* the column of 9 chunks from y ((negated) y + $100 and the first chunk's top part again),
 * into the staging buffer when `staged`, into the RAM copy when not staged or the plane has one */
static void column(uint16_t x, uint16_t y, uint32_t desc, int staged)
{
    /* charged by instruction, a pass at a time (the 68000's times, $10704-$1081C staged,
     * $108A4-$109A6 not), the start 162 (12 more for the lea and nop of $108A4), a pass 180 and
     * its bne.w, then 4 rows each */
    static const uint8_t map_rows[4] = { 14, 44, 78, 98 };  /* subq, bmi.s and the moves to the RAM copy */
    int keep = staged && copied(desc);
    cpu_charge_insn(staged ? 162 : 12 + 162);
    y = (uint16_t)-y;
    column_start(x);
    for (int16_t n = 8;; n--) {
        uint16_t chunk = column_chunk(desc, y);
        uint32_t tiles = chunks_of(desc) + (uint16_t)(rd16(DRAW_C) + chunk);
        if (n == 0) {
            y = (uint16_t)(y - 0x100);
            int rows = (y & 0x18) >> 3;
            if (staged)                  /* the moves to the stage, tst.w, beq.s, the RAM copy's */
                cpu_charge_insn(180 + 12 + 94 + (rows < 3 ? 30 * rows + 14 : 90) + 8
                                + (keep ? 8 + 50 + map_rows[rows] : 10));
            else                         /* then rts */
                cpu_charge_insn(180 + 12 + 94 + 8 + 50 + map_rows[rows] + 16);
            if (staged) {
                uint16_t at = (uint16_t)(rd16(v_tileStage) + ((y >> 2) & 0x38));
                for (int r = 0; r < rows; r++) wr16((uint16_t)(at + 2 * r), bus_rd16(tiles + 8 * r));
            }
            if (!staged || copied(desc)) column_map(tiles, y, rows);
            return;
        }
        if (staged) {
            uint16_t at = (uint16_t)(rd16(v_tileStage) + ((y >> 2) & 0x38));
            for (int r = 0; r < 4; r++) wr16((uint16_t)(at + 2 * r), bus_rd16(tiles + 8 * r));
        }
        /* bne.w, 4 moves (to the stage, beq.w, the RAM copy), suba.l, addi.w, dbf */
        cpu_charge_insn(180 + 10 + (!staged ? 204 : keep ? 330 : 194));
        if (!staged || copied(desc)) column_map(tiles, y, 4);
        y = (uint16_t)(y + 0x20);
    }
}

/* a DMA from the staging buffer (at its cursor, v_tileStage) to VRAM `vram` (a command's first
 * word) written below q in the queue, the command, the source, then `inc_src` (register 15 and
 * the source's top) and the length registers */
static uint16_t queue_staged(uint16_t q, uint16_t vram, uint32_t inc_src, uint32_t length_regs)
{
    uint16_t stage = rd16(v_tileStage);
    uint8_t hi = (uint8_t)(stage >> 8), lo = (uint8_t)stage;
    uint8_t src_lo = (uint8_t)((lo >> 1) | (hi & 1) << 7);    /* the word halved, asr.b, roxr.b */
    uint8_t src_hi = (uint8_t)((int8_t)hi >> 1);
    reg_d2 = (reg_d2 & ~0xFFu) | src_lo;
    q -= 2; wr16(q, 0x83);
    q -= 2; wr16(q, vram);
    q -= 2; wr16(q, (uint16_t)(0x9500 | src_lo));
    q -= 2; wr16(q, (uint16_t)(0x9600 | src_hi));
    q -= 4; wr32(q, inc_src);
    q -= 4; wr32(q, length_regs);
    return q;
}

/* the same into the queue, the staging cursor moved on by `bytes` */
static void queue_stage(uint16_t vram, uint32_t inc_src, uint32_t length_regs, uint16_t bytes)
{
    wr16(v_dmaQueue, queue_staged(rd16(v_dmaQueue), vram, inc_src, length_regs));
    wr16(v_tileStage, (uint16_t)(rd16(v_tileStage) + bytes));
}

/* $010704. The column at x from y (a plane's 64 x 32 cells, 32 tiles, auto-increment $80) into
 * the staging buffer and queued for VRAM, into the RAM copy when the plane has one. */
void DrawColumn(uint16_t x, uint16_t y, uint32_t desc)
{
    column(x, y, desc, 1);
    uint16_t cmd = (uint16_t)(((x >> 2) & 0x7E) + vram_of(desc));
    reg_d2 = 0xFFFF0000u | cmd;          /* its low byte the source's (queue_staged) */
    queue_stage(cmd, 0x8F80977Fu, 0x94009320u, 0x40);
    cpu_charge_insn(230);                /* the queue's instructions, $107DA-$1081C, rts */
}

/* $0106FE. Plane A's column at (x, y). */
void DrawColumnA(uint16_t x, uint16_t y) { DrawColumn(x, y, PLANE_A); }

/* $0106F2. Plane A's column coming into view on the right ($158 past the camera). */
void DrawColumnRight(void) { DrawColumnA((uint16_t)(rd16(v_camX) + 0x158), rd16(v_camY)); }

/* $0108A4. The column at x from y into plane A's RAM copy only. */
void DrawColumnMap(uint16_t x, uint16_t y) { column(x, y, PLANE_A_ONLY, 0); }

/* $010894. The column coming into view on the right, $1000 below the camera, into the RAM copy. */
void DrawColumnRightLow(void)
{
    DrawColumnMap((uint16_t)(rd16(v_camX) + 0x158), (uint16_t)(rd16(v_camY) - 0x1000));
}

/* $010060. The camera after the player, then the column coming into view. */
void ScrollRight(uint16_t obj)
{
    /* charged by instruction, bsr.w, then bra.w (the fit was 28) */
    cpu_charge_insn(18);
    CameraFollowRight(obj);
    cpu_charge_insn(10);
    DrawColumnRight();
}

/* the camera's pixel to the right, unless the player is left of x $91 with +7 bit 1 */
static int step_right(void)
{
    /* charged by instruction, cmpi.w #,abs.w 16, bpl.s, btst #,abs.w 16, beq.s, then rts or
     * addi.l #,abs.w 32 (the branch after it the caller's) */
    if ((int16_t)(rd16(PLAYER + 0x10) - 0x91) < 0) {
        if (bit8(PLAYER + 7, 1)) { cpu_charge_insn(16 + 8 + 16 + 8 + 16); return 0; }
        cpu_charge_insn(16 + 8 + 16 + 10 + 32);
    } else cpu_charge_insn(16 + 10 + 32);
    wr32(v_camX, rd32(v_camX) + 0x10000);
    return 1;
}

/* $010068. The camera a pixel to the right (see step_right), then the column coming into view. */
void ScrollStep(void)
{
    if (!step_right()) return;
    cpu_charge_insn(10);                                  /* bra.w (the fit was 70) */
    DrawColumnRight();
}

/* both columns of a plane twice as tall, the low one in the RAM copy, then the one in view */
static void columns_tall(void)
{
    /* charged by instruction, paid before each call, bsr.w, move.w, addi.w, move.w, lea, nop, bra.w */
    cpu_charge_insn(18);
    DrawColumnRightLow();
    cpu_charge_insn(12 + 8 + 12 + 8 + 4 + 10);
    DrawColumn((uint16_t)(rd16(v_camX) + 0x158), rd16(v_camY), PLANE_A_ONLY);
}

/* $010026. ScrollRight on a plane twice as tall. */
void ScrollRightTall(uint16_t obj)
{
    cpu_charge_insn(18);                                  /* bsr.w (the fit was 92, 74 of it after the calls) */
    CameraFollowRight(obj);
    columns_tall();
}

/* $010044. ScrollStep on a plane twice as tall. */
void ScrollStepTall(void)
{
    if (!step_right()) return;
    cpu_charge_insn(10);                                  /* bra.s (the fit was 142) */
    columns_tall();
}

/* plane B kept at the camera, and plane A's column coming into view drawn on it (at y $F700) */
static void columns_on_b(void)
{
    /* charged by instruction, move.w abs.w,abs.w 20 twice, move.w, addi.w, move.w #, lea, nop, jmp (d16,pc) */
    cpu_charge_insn(20 + 20 + 12 + 8 + 8 + 8 + 4 + 10);
    wr16(v_camBX, rd16(v_camX));
    wr16(v_camBY, rd16(v_camY));
    DrawColumn((uint16_t)(rd16(v_camX) + 0x158), 0xF700, PLANE_A_ON_B);
}

/* $010286. ScrollRight with the map on plane B. */
void ScrollRightOnB(uint16_t obj)
{
    cpu_charge_insn(18);                                  /* bsr.w (the fit was 110, 92 of it after the call) */
    CameraFollowRight(obj);
    columns_on_b();
}

/* $0102AE. The camera a pixel to the right, the map on plane B. */
void ScrollStepOnB(void)
{
    cpu_charge_insn(32 + 10);                             /* addi.l #,abs.w, bra.s (the fit was 134) */
    wr32(v_camX, rd32(v_camX) + 0x10000);
    columns_on_b();
}

/* ---- rows ---- */

/* ($0109E0, inside DrawRowA) The row at (negated) y of 16 chunks from x (64 cells, 2 tile
 * rows of the chunk) into the staging buffer, into the RAM copy too when the plane has one,
 * and queued for VRAM. */
static void row(uint16_t x, uint16_t y, uint32_t desc, int timed)
{
    /* timed (from DrawRowA, its own hook) charged by instruction, a pass at a time (the 68000's
     * times, $109E0-$10ADA), the start 148, a pass 334 and its beq.w, the RAM copy's 96, then
     * suba.l, addi.w, dbf 34 (38 the last), the queue's 238 with the rts. From elsewhere its time
     * is in the caller's fit. */
    int keep = timed && copied(desc);
    if (timed) cpu_charge_insn(148);
    y = (uint16_t)-y;
    wr16(DRAW_A, (uint16_t)((y >> 3) & 0x3E0));
    wr16(DRAW_B, (uint16_t)((y >> 2) & 0x38));
    wr16(DRAW_C, (uint16_t)(y & 0x18));
    wr32(DRAW_MAP, 0xFFFF0000u | ((y << 4) & 0x1F80));
    for (int n = 0; n < 16; n++) {
        uint16_t block = (uint16_t)(bus_rd8(layout_of(desc) + (uint16_t)((x >> 8) + rd16(DRAW_A))) << 6);
        uint16_t at = (uint16_t)(((x >> 5) & 7) + rd16(DRAW_B) + block);
        uint16_t chunk = (uint16_t)(bus_rd8(blocks_of(desc) + at) << 5);
        uint16_t cell = (uint16_t)((x >> 2) & 0x78);
        uint32_t tiles = chunks_of(desc) + (uint16_t)(rd16(DRAW_C) + chunk);
        uint16_t to = (uint16_t)(rd16(v_tileStage) + cell);
        if (timed) cpu_charge_insn(334 + (keep ? 12 + 96 : 10) + 34 + (n == 15 ? 4 : 0));
        for (int k = 0; k < 4; k++) wr16((uint16_t)(to + 2 * k), bus_rd16(tiles + 2 * k));
        if (copied(desc)) {
            to = (uint16_t)(cell + (uint16_t)rd32(DRAW_MAP));
            for (int k = 0; k < 4; k++) wr16((uint16_t)(to + 2 * k), bus_rd16(tiles + 2 * k));
        }
        x = (uint16_t)(x + 0x20);
    }
    uint16_t cmd = (uint16_t)(((y << 4) & 0xF80) + vram_of(desc));
    reg_d2 = 0xFFFF0000u | cmd;          /* its low byte the source's (queue_staged) */
    queue_stage(cmd, 0x8F02977Fu, 0x94009340u, 0x80);
    if (timed) cpu_charge_insn(238);
}

void DrawRow(uint16_t x, uint16_t y, uint32_t desc) { row(x, y, desc, 0); }

/* $0109CE. Plane A's row at the camera's y, from $60 left of it. */
void DrawRowA(void)
{
    cpu_charge_insn(12 + 8 + 12 + 8 + 4);                 /* by instruction, move.w, subi.w, move.w, lea, nop */
    row((uint16_t)(rd16(v_camX) - 0x60), rd16(v_camY), PLANE_A, 1);
}

/* $010352. The camera after the player going up, then plane A's row. */
void ScrollUp(uint16_t obj)
{
    cpu_charge_insn(18);                                  /* bsr.w, then bra.w (the fit was 28, 10 of it after the calls) */
    CameraFollowUp(obj);
    cpu_charge_insn(10);
    DrawRowA();
}

/* $01035A. The camera half a pixel up, then plane A's row. */
void ScrollStepUp(void)
{
    cpu_charge_insn(32 + 10);                             /* addi.l #,abs.w, bra.w (the fit was 43) */
    wr32(v_camY, rd32(v_camY) + 0x8000);
    DrawRowA();
}

/* $0102B8. Plane B kept at the camera, and plane A's row drawn on it ($910 below). */
void DrawRowOnB(void)
{
    wr16(v_camBX, rd16(v_camX));
    wr16(v_camBY, rd16(v_camY));
    DrawRow((uint16_t)(rd16(v_camX) - 0x60), (uint16_t)(rd16(v_camY) - 0x910), PLANE_A_ON_B);
}

/* a row of 16 chunks at (negated) y from x into `buffer`, into the RAM copy too when the plane
 * has one, a chunk of block $FF is the chunks' first */
static void screen_row(uint16_t x, uint16_t y, uint32_t desc, uint16_t buffer)
{
    for (int n = 0; n < 16; n++) {
        uint8_t b = bus_rd8(layout_of(desc) + (uint16_t)((x >> 8) + ((y >> 3) & 0x3E0)));
        cpu_charge_insn((copied(desc) ? 422 + 2 + 122 : 422) + (b == 0xFF ? 2 : 0));   /* a chunk's instructions (the 68000's times, $10B20-$10BC0, 422 cycles, 124 more with the RAM copy, 2 more for an empty block) */
        uint16_t at = (uint16_t)(((x >> 5) & 7) + ((y >> 2) & 0x38) + (b << 6));
        uint16_t chunk = (uint16_t)(bus_rd8(blocks_of(desc) + at) << 5);
        uint16_t cell = (uint16_t)((x >> 2) & 0x78);
        uint16_t off = (uint16_t)((y & 0x18) + chunk);
        if (b == 0xFF) off = 0;
        uint32_t tiles = chunks_of(desc) + off;
        uint16_t to = (uint16_t)(buffer + cell);
        for (int k = 0; k < 4; k++) wr16((uint16_t)(to + 2 * k), bus_rd16(tiles + 2 * k));
        if (copied(desc)) {
            to = (uint16_t)(((y << 4) & 0x1F80) + cell);
            for (int k = 0; k < 4; k++) wr16((uint16_t)(to + 2 * k), bus_rd16(tiles + 2 * k));
        }
        x = (uint16_t)(x + 0x20);
    }
}

/* $010C18. The next row of a screen drawn a row a frame, v_rowPlane's tables at (v_rowX,
 * v_rowY), queued for VRAM, v_rowY 8 lower, v_rowCount one less. Whether that went negative
 * (the screen is done, the callers test the 68k's N flag). */
int DrawNextRow(void)
{
    /* charged by instruction, movea.l abs.w 16, two move.w abs.w 12, neg.w, moveq, the chunks
     * (screen_row's, DrawScreen's loop), the last dbf 4 more, then the queue's entry to the rts
     * 270 (move.w/move.l #,-(a1) 12/20, addi.w #,abs.w 20, subq.w #,abs.w 16), the fit was 366
     * and the chunks */
    cpu_charge_insn(16 + 12 + 12 + 4 + 4);
    uint32_t desc = rd32(v_rowPlane);
    uint16_t y = (uint16_t)-rd16(v_rowY);
    screen_row(rd16(v_rowX), y, desc, rd16(v_tileStage));
    cpu_charge_insn(4 + 270);
    uint16_t cmd = (uint16_t)(((y << 4) & 0xF80) + vram_of(desc));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | cmd;    /* its low byte the source's (queue_staged) */
    queue_stage(cmd, 0x8F02977Fu, 0x94009340u, 0x80);
    wr16(v_rowY, (uint16_t)(rd16(v_rowY) - 8));
    wr16(v_rowCount, (uint16_t)(rd16(v_rowCount) - 1));
    return (int16_t)rd16(v_rowCount) < 0;
}

/* $010D16. DrawNextRow on a plane twice as tall, first the row $1000 lower, into the RAM copy
 * only (a chunk of block $FF the chunks' first). */
int DrawNextRowTall(void)
{
    uint32_t desc = rd32(v_rowPlane);
    uint16_t x = rd16(v_rowX);
    uint16_t y = (uint16_t)-(uint16_t)(rd16(v_rowY) - 0x1000);
    for (int n = 0; n < 16; n++) {
        uint8_t b = bus_rd8(layout_of(desc) + (uint16_t)((x >> 8) + ((y >> 3) & 0x3E0)));
        uint16_t at = (uint16_t)(((x >> 5) & 7) + ((y >> 2) & 0x38) + (b << 6));
        uint16_t chunk = (uint16_t)(bus_rd8(blocks_of(desc) + at) << 5);
        uint16_t cell = (uint16_t)((x >> 2) & 0x78);
        uint16_t off = (uint16_t)((y & 0x18) + chunk);
        if (b == 0xFF) off = 0;
        uint32_t tiles = chunks_of(desc) + off;
        uint16_t to = (uint16_t)(((y << 4) & 0x1F80) + cell);
        for (int k = 0; k < 4; k++) wr16((uint16_t)(to + 2 * k), bus_rd16(tiles + 2 * k));
        x = (uint16_t)(x + 0x20);
    }
    return DrawNextRow();
}

/* $010DB2. The next row of a screen filled with one tile word (v_rowX), unless v_rowCount is
 * negative, 64 cells staged and queued to the row 31 - v_rowCount of the plane whose command
 * word is v_rowPlane's high word, v_rowCount one less. Whether it is (then) negative. */
int FillNextRow(void)
{
    if ((int16_t)rd16(v_rowCount) < 0) return 1;
    uint16_t at = rd16(v_tileStage);
    for (int k = 0; k < 64; k++) wr16((uint16_t)(at + 2 * k), rd16(v_rowX));
    uint16_t vram = (uint16_t)(((uint16_t)(31 - rd16(v_rowCount)) << 7) + rd16(v_rowPlane));
    queue_stage(vram, 0x8F02977Fu, 0x94009340u, 0x80);
    wr16(v_rowCount, (uint16_t)(rd16(v_rowCount) - 1));
    return (int16_t)rd16(v_rowCount) < 0;
}

/* $010E14. A whole plane filled with one tile word (v_rowX), $800 words at $FF2000, sent
 * straight to the VDP (the command word in v_rowPlane's high word), the interrupts masked and
 * the Z80 off the bus. */
void FillPlane(void)
{
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    while (z80_busreq_bset()) {}
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(rd16(REG(1)) | 0x10);
    vdp_ctrl16((uint16_t)reg_d2);
    for (uint16_t k = 0; k < 0x800; k++) wr16((uint16_t)(0x2000 + 2 * k), rd16(v_rowX));
    vdp_ctrl16(0x8F02);
    vdp_ctrl(0x93009408);
    vdp_ctrl16(0x9500);
    vdp_ctrl16(0x9690);
    vdp_ctrl16(0x977F);
    wr16(v_dmaCommand, 0x83);
    vdp_ctrl16(rd16(v_rowPlane));
    vdp_ctrl16(rd16(v_dmaCommand));
    vdp_ctrl16(rd16(REG(1)) & (uint16_t)~0x10);
    while (!z80_busreq_bclr()) {}
    cpu_set_sr(sr);
}

/* $010EC6. Four DMAs into the queue of 4 words each, from RAM (the low word, its address, $8
 * apart) to VRAM (the high word, a command's first word, $80 apart). The source registers
 * take the address rotated right, as the 68k's ror.w does. */
void QueueCells4(uint32_t src_vram)
{
    uint16_t src = (uint16_t)src_vram, vram = (uint16_t)(src_vram >> 16);
    uint16_t q = rd16(v_dmaQueue);
    for (int k = 0; k < 4; k++) {
        uint16_t r = (uint16_t)(src >> 1 | src << 15);
        q -= 2; wr16(q, 0x83);
        q -= 2; wr16(q, vram);
        q -= 2; wr16(q, (uint16_t)(0x9500 | (r & 0xFF)));
        q -= 2; wr16(q, (uint16_t)(0x9600 | (r >> 8)));
        q -= 4; wr32(q, 0x8F02977Fu);
        q -= 4; wr32(q, 0x94009304u);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)((int16_t)r >> 8);   /* asr.w */
        src = (uint16_t)(src + 8);
        vram = (uint16_t)(vram + 0x80);
    }
    wr16(v_dmaQueue, q);
}

/* A block of chunks (4 x 4 tiles each) a descriptor names, +0 the VRAM command word (and +1
 * bit 0, written to the RAM copy of the plane too, at its low 13 bits), +2 the chunks' base in
 * RAM, +4 the columns less one, +5 the rows less one, +6 the chunks by row. */
#define BLOCK_LENGTH (v_drawWork + 0)    /* long, the length registers of each DMA */
#define BLOCK_WORDS  (v_drawWork + 3)    /* byte, its length in words */
#define BLOCK_START  (v_drawWork + 4)    /* word, where the block starts in the staging buffer */
#define BLOCK_STEP   (v_drawWork + 6)    /* word, the chunks of a row (DrawChunks), the columns less one (DrawChunksByColumn) */

static uint16_t chunk_tiles(uint32_t desc, uint32_t list, uint16_t k)
{
    return (uint16_t)((bus_rd8(list + k) << 5) + bus_rd16(desc + 2));
}

/* $010F4E. The block by rows, each row of tiles staged and queued (auto-increment 2). */
void DrawChunks(uint32_t desc)
{
    /* charged by instruction (the 68000's times), 178 (move.w abs.w,abs.w 20), a row 942 and
     * 480 a chunk across, 54 to the end, with the plane's RAM copy 102 and a line 34 and 128 a
     * chunk across, the median, 3,148, was a row of four */
    uint8_t w = bus_rd8(desc + 4), h = bus_rd8(desc + 5);
    {
        uint32_t c = 178 + ((uint32_t)h + 1) * (942 + 480 * ((uint32_t)w + 1)) + 4 + 12 + 16;
        if (bus_rd8(desc + 1) & 1) c += 8 + 94 + 4 * ((uint32_t)h + 1) * (8 + 4 * ((uint32_t)w + 1) * 32 + 4 + 22) + 4 + 16;
        else c += 10 + 16;
        cpu_charge_insn(c);
    }
    wr16(BLOCK_START, rd16(v_tileStage));
    wr32(BLOCK_LENGTH, 0x94009300u);
    wr8(BLOCK_WORDS, (uint8_t)((w + 1) << 2));
    wr16(BLOCK_STEP, (uint16_t)(w + 1));
    uint32_t list = desc + 6;
    uint16_t to = rd16(v_tileStage), q = rd16(v_dmaQueue), vram = 0;
    for (int row = 0; row <= h; row++) {
        for (uint16_t line = 0; line < 0x20; line += 8) {
            for (uint16_t k = 0; k <= w; k++) {
                uint16_t t = chunk_tiles(desc, list, k);
                wr32(to, rd32((uint16_t)(t + line)));
                wr32((uint16_t)(to + 4), rd32((uint16_t)(t + 4 + line)));
                to = (uint16_t)(to + 8);
            }
            uint16_t cmd = (uint16_t)((bus_rd16(desc) & 0xEFFE) + vram);
            q = queue_staged(q, cmd, 0x8F02977Fu, rd32(BLOCK_LENGTH));
            reg_d2 = (cmd & 0xFF00u) | (uint8_t)((int8_t)rd8(v_tileStage) >> 1);  /* here d2 has the source's top */
            wr16(v_tileStage, to);
            vram = (uint16_t)(vram + 0x80);
        }
        list += (uint32_t)(int16_t)rd16(BLOCK_STEP);
    }
    wr16(v_dmaQueue, q);
    if (!(bus_rd8(desc + 1) & 1)) return;
    uint16_t from = rd16(BLOCK_START);
    uint16_t lines = (uint16_t)(((h + 1) << 2) - 1);
    uint16_t map = (uint16_t)(bus_rd16(desc) & 0x1FFE);
    uint16_t words = (uint16_t)(rd8(BLOCK_WORDS) - 1);
    do {
        uint16_t n = words, off = 0;
        do {
            wr16((uint16_t)(map + off), rd16(from));
            from = (uint16_t)(from + 2);
            off = (uint16_t)(off + 2);
        } while (n-- != 0);
        map = (uint16_t)(map + 0x80);
    } while (lines-- != 0);
}

/* $011058. The block by columns, each column of tiles staged and queued (auto-increment $80). */
void DrawChunksByColumn(uint32_t desc)
{
    /* charged by instruction (the 68000's times), 178, a column 8 + 4 cells of 44, 140 a chunk
     * down and 198 (the last row's dbf with them), 22 more, 28 to the btst's end, with the
     * plane's RAM copy 98 and a line of words 30 and 36 a word, the fit was 2,390 (BlastEm,
     * stage 16's columns of 1 by 2, 2,332 to the btst) */
    uint8_t w = bus_rd8(desc + 4), h = bus_rd8(desc + 5);
    {
        uint32_t c = 178 + ((uint32_t)w + 1) * (8 + 4 * (44 + 140 * ((uint32_t)h + 1) + 4 + 194) + 4 + 8 + 10) + 4 + 12 + 16;
        if (bus_rd8(desc + 1) & 1) c += 8 + 90 + 4 * ((uint32_t)w + 1) * (8 + 36 * 4 * ((uint32_t)h + 1) + 4 + 18) + 4 + 16;
        else c += 10 + 16;
        cpu_charge_insn(c);
    }
    wr16(BLOCK_START, rd16(v_tileStage));
    wr32(BLOCK_LENGTH, 0x94009300u);
    wr8(BLOCK_WORDS, (uint8_t)((h + 1) << 2));
    wr16(BLOCK_STEP, w);
    uint32_t list = desc + 6;
    uint16_t to = rd16(v_tileStage), q = rd16(v_dmaQueue), vram = 0;
    for (int col = 0; col <= w; col++) {
        for (uint16_t cell = 0; cell < 8; cell += 2) {
            uint16_t k = 0;
            for (int row = 0; row <= h; row++) {
                uint16_t t = chunk_tiles(desc, list, k);
                for (int r = 0; r < 4; r++) {
                    wr16(to, rd16((uint16_t)(t + cell + 8 * r)));
                    to = (uint16_t)(to + 2);
                }
                k = (uint16_t)(k + w + 1);
            }
            uint16_t cmd = (uint16_t)((bus_rd16(desc) & 0xEFFE) + vram);
            q = queue_staged(q, cmd, 0x8F80977Fu, rd32(BLOCK_LENGTH));
            reg_d2 = (cmd & 0xFF00u) | (uint8_t)((int8_t)rd8(v_tileStage) >> 1);  /* here d2 has the source's top */
            wr16(v_tileStage, to);
            vram = (uint16_t)(vram + 2);
        }
        list++;
    }
    wr16(v_dmaQueue, q);
    if (!(bus_rd8(desc + 1) & 1)) return;
    uint16_t from = rd16(BLOCK_START);
    uint16_t cols = (uint16_t)(((w + 1) << 2) - 1);
    uint16_t map = (uint16_t)(bus_rd16(desc) & 0x1FFE);
    uint16_t words = (uint16_t)(rd8(BLOCK_WORDS) - 1);
    do {
        uint16_t n = words, off = 0;
        do {
            wr16((uint16_t)(map + off), rd16(from));
            from = (uint16_t)(from + 2);
            off = (uint16_t)(off + 0x80);
        } while (n-- != 0);
        map = (uint16_t)(map + 2);
    } while (cols-- != 0);
}

/* $011046. The command word (+$E) of the queue's first n + 1 DMAs set to `command`. */
void PatchQueue(uint16_t command, uint16_t n)
{
    uint16_t q = rd16(v_dmaQueue);
    do {
        wr16((uint16_t)(q + 0xE), command);
        q = (uint16_t)(q + 0x10);
    } while (n-- != 0);
}

/* ---- tile words rebased ---- */

/* $011170. The chunks a list names (a RAM word, the chunks' base, then their numbers, $FF the
 * end), each of their 16 tile words its tile number (13 bits) plus `base`. */
void RebaseChunks(uint32_t list, uint16_t base)
{
    uint16_t chunks = bus_rd16(list);
    list += 2;
    for (;;) {
        uint16_t c = bus_rd8(list++);
        if (c == 0xFF) return;
        uint16_t at = (uint16_t)(chunks + (uint16_t)(c << 5));
        for (int k = 0; k < 16; k++, at = (uint16_t)(at + 2)) {
            reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)((rd16(at) & 0x1FFF) + base);
            wr16(at, (uint16_t)reg_d2);
        }
    }
}

/* $01119E. n + 1 groups of 16 tile words at `at`, the tile number (13 bits) plus `base`. */
void RebaseTiles(uint16_t at, uint16_t base, uint16_t n)
{
    /* charged by instruction (the 68000's times, 38 a word, 4 and 14 a row of 16 with the outer
     * dbf's 10), the median, 636, was one row's, the title's 39 rows take 25,000 cycles */
    uint32_t c = 0;
    do {
        c += 4 + 16 * 38 + 4 + (n ? 10 : 14);
        for (int k = 0; k < 16; k++, at = (uint16_t)(at + 2)) {
            reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)((rd16(at) & 0x1FFF) + base);
            wr16(at, (uint16_t)reg_d2);
        }
        if (c >= 4096) { cpu_charge_insn(c); c = 0; }     /* (charged as it goes, a vertical blank falls inside) */
    } while (n-- != 0);
    cpu_charge_insn(c + 16);
}

/* $0111B4. n + 1 groups of 16 tile words at `at`, a tile number (11 bits) other than 0 moved
 * by `add` (within 11 bits), the flips kept, the rest (priority, palette) from `base`. */
void OffsetTiles(uint16_t at, uint16_t base, uint16_t add, uint16_t n)
{
    /* charged by instruction (the 68000's times, 74 a word with a tile, 64 without, 4 and 10 a
     * row of 16), the median, 1,210, was a short call's, and the logo's $C0 rows take 215,000
     * cycles on the oracle (out/cycles/segatime.py) */
    uint32_t c = 0;
    do {
        c += 4;
        for (int k = 0; k < 16; k++, at = (uint16_t)(at + 2)) {
            uint16_t v = rd16(at);
            uint16_t flips = v & 0x1800, tile = v & 0x7FF;
            c += tile ? 74 : 64;
            if (tile) tile = (uint16_t)((tile + add) & 0x7FF);
            reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)((tile | flips) + base);
            wr16(at, (uint16_t)reg_d2);
        }
        c += 4 + (n ? 10 : 14);                           /* (the inner dbf's last 14, the outer dbf) */
        if (c >= 4096) { cpu_charge_insn(c); c = 0; }     /* (charged as it goes, a vertical blank falls inside) */
    } while (n-- != 0);
    cpu_charge_insn(c + 16);
}

/* $010AFA. A whole screen (32 rows from (x, y)) straight to the VDP, a row at a time through
 * v_screenRow, with the interrupts masked and the Z80 off the bus. */
void DrawScreen(uint16_t x, uint16_t y, uint32_t desc)
{
    /* charged by instruction (the 68000's times), each part where it runs, so that the Z80 is
     * held from the bset's start to the bclr's as on the oracle, 30 to the request, 82 to the
     * rows, a row 4, its chunks (screen_row), 188 with its DMA's command (the DMA the VDP's) and 4
     * on the last, then 32 to the release and 64, the fit was 6,300 at the entry (the request
     * came ~44,000 master clocks late, and the Z80 ran on) */
    cpu_charge_insn(14 + 16);
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    while (z80_busreq_bset()) {}
    cpu_charge_insn(24 + 8 + 12 + 12 + 10 + 8 + 4 + 4);
    vdp_ctrl16(rd16(REG(1)) | 0x10);
    y = (uint16_t)-y;
    for (int row = 0; row < 32; row++) {
        cpu_charge_insn(4);
        screen_row(x, y, desc, v_screenRow);
        cpu_charge_insn(4 + 4 + 14 + 8 + 12 + 20 + 12 + 12 + 12 + 12 + 12 + 16 + 16);   /* (the chunks' last dbf 4 more) */
        vdp_ctrl16(0x8F02);
        vdp_ctrl(0x93409400);
        vdp_ctrl16(0x95C0);
        vdp_ctrl16(0x96D4);
        vdp_ctrl16(0x977F);
        wr16(v_dmaCommand + 2, (uint16_t)(((y << 4) & 0xF80) + vram_of(desc)));
        wr16(v_dmaCommand, 0x83);
        vdp_ctrl16(rd16(v_dmaCommand + 2));
        vdp_ctrl16(rd16(v_dmaCommand));
        cpu_charge_insn(16 + 8 + 4 + (row < 31 ? 10 : 14));
        y = (uint16_t)(y + 8);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | rd16(v_dmaCommand + 2);
    cpu_charge_insn(12 + 12 + 8);
    vdp_ctrl16(rd16(REG(1)) & (uint16_t)~0x10);
    while (!z80_busreq_bclr()) {}
    cpu_charge_insn(24 + 8 + 16 + 16);
    cpu_set_sr(sr);
}

/* $010AF4. Plane A's screen at (x, y). */
void DrawScreenA(uint16_t x, uint16_t y) { DrawScreen(x, y, PLANE_A); }

/* $010AEC. Plane A's screen at the camera. */
void DrawScreenCamera(void) { DrawScreenA(rd16(v_camX), rd16(v_camY)); }

/* $010AE4. Plane B's screen at (x, y). */
void DrawScreenB(uint16_t x, uint16_t y) { DrawScreen(x, y, PLANE_B); }

/* ---- the scroll tables ---- */

/* $010496. A plane's horizontal scroll, by its mode (`flags`, v_scrollModeA or B) every line or
 * every cell (register 11's mode 2) at v, or the lines of v_hscrollLines from `shake` lines
 * down (at `lines`, the per-line table), or the one value at `at` unless bit 0. */
void HScrollPlane(uint16_t v, uint16_t shake, uint8_t mode, uint8_t flags, uint16_t at, uint16_t lines)
{
    /* charged by instruction (the 68000's times, the fit was 87 and 13 a line filled or 31 a line
       copied, 451 for mode 2's 28 lines, which take 386) */
    if (flags & 4) {
        if (mode == 2) {
            cpu_charge_insn(10 + 10 + 8 + 10 + 8 + 27 * 12 + 16);
            for (int k = 0; k < 28; k++) wr16((uint16_t)(at + 0x20 * k), v);
        } else {
            cpu_charge_insn(10 + 10 + 8 + 12 + 8 + 7 * (8 + 31 * 12 + 8) + 6 * 10 + 14 + 16);
            for (int k = 0; k < 224; k++) wr16((uint16_t)(at + 4 * k), v);
        }
    } else if (flags & 0x10) {
        uint32_t from = 0xFFFF8800u;
        uint32_t c = 10 + 12 + 10 + 10 + 8 + 4 + 8;
        if (mode == 2) {
            cpu_charge_insn(c + 10 + 4 + 24 * (12 + 8) + 16);
            for (int k = 0; k < 24; k++) {
                wr16(lines, bus_rd16(from));
                from += 2;
                lines = (uint16_t)(lines + 0x20);
            }
            return;
        }
        /* the table from line `shake`, its last value again for the lines a negative shake
           leaves (a word count) */
        uint16_t extra = (int16_t)shake < 0 ? shake : 0;
        c += 8 + 4 + 8 + 4 + ((int16_t)shake < 0 ? 10 : 8 + 4) + 8 + 8 + 0xC0 * (12 + 8 + 10) + 4 + 12
           + ((uint32_t)extra + 1) * (8 + 8 + 10) + 4 + 16;
        cpu_charge_insn(c);
        from += (uint16_t)(shake << 1);
        for (int k = 0; k < 0xC0; k++) {
            wr16(lines, bus_rd16(from));
            from += 2;
            lines = (uint16_t)(lines + 4);
        }
        uint16_t last = bus_rd16(from - 2);
        uint16_t n = extra;
        do {
            wr16(lines, last);
            lines = (uint16_t)(lines + 4);
        } while (n-- != 0);
    } else if (!(flags & 1)) {
        cpu_charge_insn(10 + 12 + 10 + 12 + 10 + 8 + 8 + 16);
        wr16(at, v);
    } else cpu_charge_insn(10 + 12 + 10 + 12 + 10 + 10 + 16);
}

/* $0104B0. A plane's vertical scroll, every 2 cells at v (bit 3), the 20 columns of
 * v_vscrollColumns (bit 5), or the one value unless bit 1. */
void VScrollPlane(uint16_t v, uint8_t flags, uint16_t at)
{
    /* charged by instruction (the 68000's times, the fit was 87 and 9 a column filled or 30 a
       column copied) */
    if (flags & 8) {
        cpu_charge_insn(10 + 10 + 8 + 19 * 12 + 16);
        for (int k = 0; k < 20; k++) wr16((uint16_t)(at + 4 * k), v);
    } else if (flags & 0x20) {
        cpu_charge_insn(10 + 12 + 10 + 10 + 8 + 8 + 20 * (12 + 8) + 19 * 10 + 14 + 16);
        for (int k = 0; k < 20; k++) wr16((uint16_t)(at + 4 * k), rd16((uint16_t)(v_vscrollColumns + 2 * k)));
    } else if (!(flags & 2)) {
        cpu_charge_insn(10 + 12 + 10 + 12 + 10 + 8 + 8 + 16);
        wr16(at, v);
    } else cpu_charge_insn(10 + 12 + 10 + 12 + 10 + 10 + 16);
}

/* $0103FA. Registers 2 and 4 (plane A at $C000 and B at $E000, or with v_scrollShift A at $E000
 * and B at $C000), then both planes' scroll tables from the camera and the shakes, with
 * v_scrollShift the tables' words swapped (plane A's at +2). */
void ScrollTables(void)
{
    /* charged by instruction (the 68000's times, the planes' routines' time theirs), paid before
       each call as the cartridge runs */
    wr16(REG(2), 0x8230);
    wr16(REG(4), 0x8407);
    uint32_t c = 16 + 16 + 12 + 10;                       /* move.w x2, tst.w, beq.s */
    if (rd16(v_scrollShift)) {
        c += 16 + 16 - 2;
        wr16(REG(2), 0x8238);
        wr16(REG(4), 0x8406);
    }
    uint8_t mode = rd8(SCROLL_MODE) & 3;
    uint16_t shift = rd16(v_scrollShift);
    /* move.b, move.b, andi.w x2, move.b, movea.w x2, adda.w x2, move.w, neg.w, move.w, bsr.w */
    cpu_charge_insn(c + 12 + 4 + 8 + 8 + 12 + 8 + 8 + 16 + 16 + 12 + 4 + 12 + 18);
    HScrollPlane((uint16_t)-rd16(v_camX), rd16(v_shakeA), mode, rd8(v_scrollModeA),
                 (uint16_t)(0xE400 + shift), (uint16_t)(0xE480 + shift));
    cpu_charge_insn(8 + 16 + 12 + 4 + 12 + 18);           /* movea.w, adda.w, move.w, neg.w, add.w, bsr.w */
    VScrollPlane((uint16_t)(-rd16(v_camY) + rd16(v_shakeA)), rd8(v_scrollModeA), (uint16_t)(0xEC00 + shift));
    /* move.b, movea.w x2, suba.w x2, move.w, neg.w, move.w, bsr.w */
    cpu_charge_insn(12 + 8 + 8 + 16 + 16 + 12 + 4 + 12 + 18);
    HScrollPlane((uint16_t)-rd16(v_camBX), rd16(v_shakeB), mode, rd8(v_scrollModeB),
                 (uint16_t)(0xE402 - shift), (uint16_t)(0xE482 - shift));
    cpu_charge_insn(8 + 16 + 12 + 4 + 12 + 10);           /* movea.w, suba.w, move.w, neg.w, add.w, bra.w */
    VScrollPlane((uint16_t)(-rd16(v_camBY) + rd16(v_shakeB)), rd8(v_scrollModeB), (uint16_t)(0xEC02 - shift));
}
