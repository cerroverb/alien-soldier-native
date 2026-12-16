/* Sprites. Each frame BuildSprites writes the sprite table at v_sprites (80 at most), the
 * player's (the object at $FFA400), then the objects listed at v_drawList, each stepping its
 * animation. A sprite goes into one of 64 priority buckets (the object's +$20, by 4)
 * S_BUCKETS keeps, for each bucket, its first sprite's number and a pointer just past its last
 * one, and the link fields chain each bucket's sprites, at the end the buckets are chained in
 * order after the sprites reserved at the table's head. The scheme of gunstars' src/sprites.c,
 * Alien Soldier's builder leaves out an object whose place is off the table's range, and has a
 * single player whose frames' tiles are sent by DMA.
 *
 * An object's fields used here, +2 its drawing flags (bit 7 drawn, bit 6 a mapping (else one
 * sprite), bit 5 animated), +3 bit 7 fixed on screen (no camera), +8 the animation script, the
 * mapping, or a single sprite's size, +$A and +$B the single sprite's offsets, +$C the script's
 * timer, +$E the tile word (flip and palette bits, and the base tile), +$10 x, +$14 y, +$20 the
 * priority, +$DA the VRAM address the frame's tiles are sent to, +$DC the last frame drawn,
 * +$E0 the tiles' list. */
#include "game.h"

#define SPRITES_MAX 0x50
#define BUCKETS 64
#define S_COUNT    0xBE00                /* sprites written */
#define S_FREE     0xBE01                /* 80 less them */
#define S_NEXT     0xBE02                /* where the next goes */
#define S_BUCKETS  0xBE04                /* per bucket, its first sprite (a word), past its last */
#define FLIP_V     0x1000
#define FLIP_H     0x0800
#define PLAYER     0xA400

static uint16_t bucket_of(uint16_t obj) { return (uint16_t)(S_BUCKETS + 2 + (rd8((uint16_t)(obj + 0x20)) & 0xFC)); }

/* the bucket's last sprite (just before the pointer) links to the one about to be written */
static void link_into(uint16_t bucket, uint8_t count)
{
    wr8((uint16_t)(rd16(bucket) - 5), count);
}

static uint16_t camera(uint16_t obj) { return (rd8((uint16_t)(obj + 3)) & 0x80) ? 0 : rd16(v_cameraY); }

/* $0021F0. A new table, the buckets empty (each pointing into itself, so a first link lands in
 * its first-sprite word), the reserved sprites (v_reservedSprites, at least 1) kept. */
void SpritesStart(void)
{
    /* charged by instruction (the 68000's times), the median was 1,824 */
    for (int k = 0; k < BUCKETS; k++) wr32((uint16_t)(S_BUCKETS + 4 * k), (uint32_t)(S_BUCKETS + 6 + 4 * k));
    uint16_t reserved = rd16(v_reservedSprites);
    cpu_charge_insn(4 + 8 + 12 + BUCKETS * (12 + 4 + 10) + 4 + 12 + (reserved ? 10 : 12 + 4) + 12 + 12 + 8 + 12 + 16 + 16);
    if (!reserved) reserved = 1;
    wr8(S_COUNT, (uint8_t)reserved);
    wr16(S_NEXT, (uint16_t)(v_sprites + 8 * reserved));
    wr8(v_spritesStarted, 1);
    reg_d2 = 0xFFFF;                     /* moveq #63 and dbf */
}

/* the buckets chained in order after the reserved sprites, the last link 0 */
static void sprites_finish(void)
{
    wr8(S_FREE, (uint8_t)(SPRITES_MAX - rd8(S_COUNT)));
    uint16_t reserved = rd16(v_reservedSprites);
    if (!reserved) reserved = 1;
    uint16_t last = (uint16_t)(v_sprites + 8 * reserved);
    for (int k = 0; k < BUCKETS; k++) {
        uint16_t first = rd16((uint16_t)(S_BUCKETS + 4 * k));
        if (!first) continue;
        wr8((uint16_t)(last - 5), (uint8_t)first);
        last = rd16((uint16_t)(S_BUCKETS + 4 * k + 2));
    }
    wr8((uint16_t)(last - 5), 0);
    wr8(v_spritesStarted, 0);
    reg_d2 = 0xFFFF;                     /* moveq #63 and dbf */
}

/* One sprite, size (+8), tile word (+$E), at the object's place plus its offsets, none when off
 * the table's range or at x 0 (which would mask the line's later sprites). */
static void draw_sprite(uint16_t obj, uint8_t *count, uint16_t *at)
{
    if ((int8_t)*count >= SPRITES_MAX) return;
    uint16_t y = (uint16_t)((int8_t)rd8((uint16_t)(obj + 0xB)) + rd16((uint16_t)(obj + 0x14)) - camera(obj));
    if (y >= 0x200) return;
    uint16_t x = (uint16_t)((int8_t)rd8((uint16_t)(obj + 0xA)) + rd16((uint16_t)(obj + 0x10)));
    if (x == 0 || x >= 0x220) return;
    uint16_t bucket = bucket_of(obj);
    link_into(bucket, *count);
    wr16(*at, y);
    (*count)++;
    wr16((uint16_t)(*at + 2), (uint16_t)((rd16((uint16_t)(obj + 8)) & 0xFF00) | *count));
    wr16((uint16_t)(*at + 4), rd16((uint16_t)(obj + 0xE)));
    wr16((uint16_t)(*at + 6), x);
    *at += 8;
    wr16(bucket, *at);
}

/* $002016. The frame's sprites. $FF813E goes to d3's top byte, while its bit 7 is set the
 * animations hold. */
void BuildSprites(void)
{
    /* charged by instruction (the 68000's times, ror.l #8 24, the bsr.w 18, the pea and bra.w to
     * Animate 26), paid before each call as the cartridge runs it, the fit was 22,529 master
     * clocks and 1,752 an object, 975 one drawn by its mapping */
    uint32_t c = 12;
    if (!rd8(v_spritesStarted)) { cpu_charge_insn(c + 12 + 18); c = 0; SpritesStart(); } else c += 10;
    cpu_charge_insn(c + 12 + 24 + 12 + 12 + 8 + 18);
    c = 12;
    uint32_t hold = (uint32_t)rd8(0x813E) << 24;
    uint16_t count = rd8(S_COUNT), at = rd16(S_NEXT);
    DrawPlayerSprites(PLAYER, &count, &at);
    uint16_t n = rd16(v_drawCount);
    if (!n) c += 10;
    else c += 12 + 4 + 8;
    for (uint16_t i = 0; i < n; i++) {
        uint16_t obj = rd16((uint16_t)(v_drawList + 2 * i));
        uint8_t f = rd8((uint16_t)(obj + 2));
        uint32_t dbf = i + 1 < n ? 10 : 14;
        c += 8 + 12;                                      /* movea.w, move.b */
        if (!(f & 0x80)) {
            c += 10;
            if (!f) c += 10;
            else if (!(f & 0x40)) c += 8 + 4 + 10;
            else if (!(f & 0x20)) c += 8 + 4 + 8 + 4 + 10;
            else { cpu_charge_insn(c + 8 + 4 + 8 + 4 + 8 + 16 + 16 + 10); c = 0; Animate(obj, rd32((uint16_t)(obj + 8)), hold); }
            c += dbf;
            continue;
        }
        c += 8 + 4;
        if (!(f & 0x40)) {
            c += 10 + 8;
            uint8_t k = (uint8_t)count;
            if ((int8_t)k >= SPRITES_MAX) c += 10 + 10;
            else {
                c += 8 + 12 + 4 + 12 + 12;
                uint16_t y = (uint16_t)((int8_t)rd8((uint16_t)(obj + 0xB)) + rd16((uint16_t)(obj + 0x14)));
                if (rd8((uint16_t)(obj + 3)) & 0x80) c += 10;
                else { c += 8 + 12; y = (uint16_t)(y - rd16(v_cameraY)); }
                c += 8;
                if (y >= 0x200) c += 10 + 10;
                else {
                    c += 8 + 12 + 4 + 12;
                    uint16_t x = (uint16_t)((int8_t)rd8((uint16_t)(obj + 0xA)) + rd16((uint16_t)(obj + 0x10)));
                    if (!x) c += 10 + 10;
                    else {
                        c += 8 + 8;
                        if (x >= 0x220) c += 10 + 10;
                        else c += 8 + 12 + 8 + 4 + 12 + 12 + 8 + 12 + 4 + 4 + 8 + 16 + 8 + 12 + 10;
                    }
                }
            }
            draw_sprite(obj, &k, &at);
            count = (uint16_t)((count & 0xFF00) | k);
            c += dbf;
            continue;
        }
        c += 12 + 16 + 4;
        uint32_t map = rd32((uint16_t)(obj + 8));
        if (f & 0x20) { cpu_charge_insn(c + 8 + 18); c = 0; map = Animate(obj, map, hold); } else c += 10;
        cpu_charge_insn(c + 4 + 18);                      /* swap, bsr.w */
        DrawMapping(obj, map, &count, &at);
        c = 4 + dbf;                                      /* swap */
    }
    c += 12 + 12 + 10 + 8 + 12 + 12 + 4 + 8 + 12;
    c += rd16(v_reservedSprites) ? 10 : 12 + 4;
    c += 12 + 8 + 4;
    wr8(S_COUNT, (uint8_t)count);
    wr16(S_NEXT, at);
    reg_a3 = 0xFFFF0000u | at;   /* a3, the sprite pointer, as the objects' routines then see it */
    for (int k = 0; k < BUCKETS; k++) c += rd16((uint16_t)(S_BUCKETS + 4 * k)) ? 8 + 8 + 12 + 8 + 8 : 8 + 10 + 8;   /* (addq.w #2,a0, 8) */
    c += 63 * 10 + 14 + 16 + 16 + 16;
    cpu_charge_insn(c);
    sprites_finish();
}

/* $002160. The animation script at `script` (entries of a word, the offset of the frame's
 * mapping, and a word, its frames, a frame count of 0 jumps by the first word), the timer at +$C
 * counts down unless d3 is negative, a timer whose low byte is negative stays. Returns the
 * frame's mapping. */
uint32_t Animate(uint16_t obj, uint32_t script, uint32_t d3)
{
    /* charged by instruction (the 68000's times), 54 held by the timer's sign, 102 from 0, 96
     * held by d3, 98 counting, 142 to the next frame, 164 through the jump, the median was 100 */
    int hold = (int32_t)d3 < 0;
    uint16_t timer = rd16((uint16_t)(obj + 0xC));
    uint32_t c = 54;
    if (!((uint8_t)timer & 0x80)) {
        if ((uint8_t)timer == 0) {
            c = 102;
            timer = bus_rd16(script + 2);
            wr32((uint16_t)(obj + 8), script);
        } else {
            c = hold ? 96 : 98;
            if (!hold) timer--;
            if (!hold && timer == 0) {
                c = 142;
                script += 4;
                timer = bus_rd16(script + 2);
                if (!timer) {
                    c = 164;
                    script += (uint32_t)(int16_t)bus_rd16(script);
                    timer = bus_rd16(script + 2);
                }
                wr32((uint16_t)(obj + 8), script);
            }
        }
        wr16((uint16_t)(obj + 0xC), timer);
    }
    cpu_charge_insn(c);
    return script + (uint32_t)(int16_t)bus_rd16(script);
}

/* $00218C. The object's script (+8). */
uint32_t ObjectScript(uint16_t obj) { return rd32((uint16_t)(obj + 8)); }

/* $0022C4. An object's mapping, pieces of 6 bytes (a tile word, bit 15 on the last piece, the
 * size word, a y offset byte, an x offset byte), flipped with the object. Nothing when the
 * object's place is off the table's range. */
void DrawMapping(uint16_t obj, uint32_t map, uint16_t *count, uint16_t *at)
{
    /* charged by instruction (the 68000's times, lsr.w #5 16, swap 4, jmp (a0) 8), the fit was
     * 1,751 + 1,311 master clocks a piece, 241 more flipped across, 236 flipped down */
    uint32_t c = 12 + 4 + 8 + 8 + 12 + 12 + 12;
    uint16_t attr = rd16((uint16_t)(obj + 0xE)), flags = attr & 0xF800, base = attr & 0x7FF;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | base;
    c += (rd8((uint16_t)(obj + 3)) & 0x80) ? 10 : 8 + 12;
    uint16_t x0 = rd16((uint16_t)(obj + 0x10)), y0 = (uint16_t)(rd16((uint16_t)(obj + 0x14)) - camera(obj));
    if (y0 >= 0x200) { cpu_charge_insn(c + 8 + 10 + 16); return; }
    if (x0 >= 0x220) { cpu_charge_insn(c + 8 + 8 + 8 + 10 + 16); return; }
    c += 8 + 8 + 8 + 8 + 12 + 8 + 4 + 12 + 12 + 10;
    uint16_t bucket = bucket_of(obj);
    link_into(bucket, (uint8_t)*count);
    if (flags & FLIP_H) { x0 = (uint16_t)(x0 - 7); c += 10 + 8 + 4 + 10; } else c += 8 + 8 + 10;
    for (;;) {
        c += 8;
        if ((int8_t)*count >= SPRITES_MAX) { cpu_charge_insn(c + 10 + 16); return; }
        c += 8 + 8 + 8 + 4 + 4 + 8 + 4 + 10 + (flags & FLIP_V ? 8 + 36 : 10) + 4 + 4 + 4 + 4 + 12 + 8 + 4 + 8;
        uint16_t tile = bus_rd16(map), size = bus_rd16(map + 2);
        int16_t y = (int8_t)bus_rd8(map + 4);
        if (flags & FLIP_V) y = (int16_t)(-y - (((size >> 5) & 0x18) + 8));
        *count = (uint16_t)((*count & 0xFF00) | (uint8_t)(*count + 1));
        wr16(*at, (uint16_t)(y + y0));
        wr16((uint16_t)(*at + 2), (uint16_t)((size & 0xFF00) | (uint8_t)*count));
        int16_t x = (int8_t)bus_rd8(map + 5);
        if (flags & FLIP_H) { x = (int16_t)(-x - ((uint16_t)((size >> 8) * 2) & 0x18)); c += 4 + 12 + 4 + 8 + 4; }
        map += 6;
        uint16_t sx = (uint16_t)(x + x0);
        c += 4;
        if ((int16_t)sx < 0) { sx = 1; c += 10 + 4; }
        else if (sx & 0x1FF) { sx &= 0x1FF; c += 8 + 8 + 10; }
        else { sx = 1; c += 8 + 8 + 8 + 4; }
        c += 4;
        wr16((uint16_t)(*at + 4), (uint16_t)(((tile & 0x7FFF) ^ flags) + base));
        wr16((uint16_t)(*at + 6), sx);
        *at += 8;
        if (tile & 0x8000) { c += 10 + 8 + 4 + 4 + 8 + 8; break; }
        c += 8 + 4 + 4 + 8 + 8;
    }
    wr16(bucket, *at);
    cpu_charge_insn(c + 12 + 16);
}

/* $002384. A mapping whose pieces carry their tiles' sources (pieces of 8 bytes, a tile word,
 * the source long, whose high word is the size, the offsets), the sources listed from *dma. */
void DrawMappingDma(uint16_t obj, uint32_t map, uint16_t *count, uint16_t *at, uint16_t *dma)
{
    /* charged by instruction (the 68000's times), the median was 2,292, a mapping of 4 pieces */
    uint32_t c = 12 + 4 + 8 + 8 + 12 + 12 + 12;
    uint16_t attr = rd16((uint16_t)(obj + 0xE)), flags = attr & 0xF800, base = attr & 0x7FF;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | base;
    c += (rd8((uint16_t)(obj + 3)) & 0x80) ? 10 : 8 + 12;
    uint16_t x0 = rd16((uint16_t)(obj + 0x10)), y0 = (uint16_t)(rd16((uint16_t)(obj + 0x14)) - camera(obj));
    if (y0 >= 0x200) { cpu_charge_insn(c + 8 + 10 + 16); return; }
    if (x0 >= 0x220) { cpu_charge_insn(c + 8 + 8 + 8 + 10 + 16); return; }
    c += 8 + 8 + 8 + 8 + 12 + 8 + 4 + 12 + 12 + 10;
    uint16_t bucket = bucket_of(obj);
    link_into(bucket, (uint8_t)*count);
    if (flags & FLIP_H) { x0 = (uint16_t)(x0 - 8); c += 10 + 8 + 4; } else c += 8 + 8 + 10;
    for (;;) {
        c += 8;
        if ((int8_t)*count >= SPRITES_MAX) { cpu_charge_insn(c + 10 + 16); return; }
        c += 8 + 8 + 12 + 12 + 4 + 4 + 4 + 8 + 4 + 10 + (flags & FLIP_V ? 8 + 44 : 10) + 4 + 8 + 4 + 8 + 4 + 8 + 4 + 4 + 8 + 8 + 4 + 8;
        uint16_t tile = bus_rd16(map);
        uint32_t src = bus_rd32(map + 2);
        wr32(*dma, src);
        *dma += 4;
        *count = (uint16_t)((src >> 16 & 0xFF00) | (uint8_t)*count);
        int16_t y = (int8_t)bus_rd8(map + 6);
        if (flags & FLIP_V) y = (int16_t)(-y - (((*count >> 5) & 0x18) + 9));
        wr16(*at, (uint16_t)(y + y0));
        *count = (uint16_t)((*count & 0xFF00) | (uint8_t)(*count + 1));
        wr16((uint16_t)(*at + 2), *count);
        wr16((uint16_t)(*at + 4), (uint16_t)(((tile & 0x1FFF) ^ flags) + base));
        int16_t x = (int8_t)bus_rd8(map + 7);
        if (flags & FLIP_H) { x = (int16_t)(-x - ((uint16_t)(bus_rd8(map + 2) * 2) & 0x18)); c += 4 + 12 + 4 + 8 + 4; }
        map += 8;
        uint16_t sx = (uint16_t)(x + x0);
        c += 4;
        if ((int16_t)sx < 0) { sx = 1; c += 10 + 4; }
        else if (sx & 0x1FF) { sx &= 0x1FF; c += 8 + 8 + 10; }
        else { sx = 1; c += 8 + 8 + 8 + 4; }
        c += 8 + 4;
        wr16((uint16_t)(*at + 6), sx);
        *at += 8;
        if (tile & 0x8000) { c += 8; break; }
        c += 10;
    }
    wr16(bucket, *at);
    cpu_charge_insn(c + 12 + 16);
}

/* $001F6A. A DMA of a block (its length in bytes, then the data, at src) to VRAM vram, into the
 * queue at q, vram moves on past it. */
void QueueDmaBlock(uint16_t *q, uint32_t src, uint16_t *vram)
{
    uint16_t bytes = bus_rd16(src);
    src += 2;
    uint16_t v = *vram;
    *q -= 2; wr16(*q, (uint16_t)(0x80 | ((v >> 14) & 3)));
    *q -= 2; wr16(*q, (uint16_t)((v & 0x3FFF) | 0x4000));
    *vram = (uint16_t)(v + bytes);
    uint16_t words = bytes >> 1;
    *q -= 2; wr16(*q, (uint16_t)(0x9300 | (words & 0xFF)));
    *q -= 2; wr16(*q, (uint16_t)(0x9400 | (words >> 8)));
    *q -= 2; wr16(*q, 0x8F02);
    uint32_t s = (src & 0xFFFFFF) >> 1;
    *q -= 2; wr16(*q, (uint16_t)(0x9500 | (s & 0xFF)));
    *q -= 2; wr16(*q, (uint16_t)(0x9600 | (s >> 8 & 0xFF)));
    *q -= 2; wr16(*q, (uint16_t)(0x9700 | (s >> 16 & 0xFF)));
}

/* $00208E. The player, hidden (+2 clear or positive), a mapping of static tiles (+2 bit 5), or
 * a frame whose tiles are sent by DMA when it changes (+$DC the last one). */
void DrawPlayerSprites(uint16_t obj, uint16_t *count, uint16_t *at)
{
    /* charged by instruction (the 68000's times, the tail calls' bra.w 10, QueueDmaBlock's jsr
     * 20, the callees' time theirs), paid before each call, the median was 540 */
    uint16_t f = rd16((uint16_t)(obj + 2));
    if (!(f & 0x8000)) {
        if (f) { cpu_charge_insn(12 + 12 + 8 + 16 + 10); ObjectScript(obj); }
        else cpu_charge_insn(12 + 12 + 10 + 16);
        return;
    }
    if (!rd32((uint16_t)(obj + 8))) { cpu_charge_insn(12 + 10 + 16 + 10 + 16); return; }
    cpu_charge_insn(12 + 10 + 16 + 12 + 4 + 18);          /* (paid before each call, as the cartridge runs) */
    uint32_t map = ObjectScript(obj);
    uint32_t c = 10;
    if (f & 0x20) {
        cpu_charge_insn(c + 10);
        DrawMapping(obj, map, count, at);
        return;
    }
    c += 12 + 8 + 18;
    uint16_t dma = (uint16_t)(obj + 0xE0);
    if (map == rd32((uint16_t)(obj + 0xDC))) {
        cpu_charge_insn(c + 10);
        DrawMappingDma(obj, map, count, at, &dma);
        return;
    }
    cpu_charge_insn(c + 12 + 16 + 18);
    wr32((uint16_t)(obj + 0xDC), map);
    DrawMappingDma(obj, map, count, at, &dma);
    uint16_t list = (uint16_t)(obj + 0xE0);
    c = 8 + 6;
    if (dma == list) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 12 + 12;
    uint16_t q = rd16(v_dmaQueue), vram = rd16((uint16_t)(obj + 0xDA));
    for (; list < dma; list += 4) {
        cpu_charge_insn(c + 12 + 20);                     /* movea.l, jsr */
        c = 6 + ((uint16_t)(list + 4) < dma ? 10 : 8);    /* cmpa.w, bhi.s */
        QueueDmaBlock(&q, rd32(list), &vram);
    }
    wr16(v_dmaQueue, q);
    cpu_charge_insn(c + 12 + 16);
}

/* $00258C. A list of ready sprites (8 bytes each, their link byte the priority, ends at a word
 * $FFFF), each into its bucket, nothing while the table is empty. */
void DrawSpriteList(uint32_t list)
{
    /* charged by instruction (the 68000's times, 148 a sprite), the fit was 1,638 master clocks
     * and 525 a sprite, half the sprite's true time */
    uint8_t count = rd8(S_COUNT);
    uint16_t at = rd16(S_NEXT);
    if (!count) { cpu_charge_insn(4 + 12 + 12 + 10 + 16); return; }
    uint32_t c = 4 + 12 + 12 + 12;
    int more = 1;                                         /* (the list goes on, the limit is checked) */
    while (more) {
        c += 8;
        if ((int8_t)count >= SPRITES_MAX) { c += 10; break; }
        c += 8 + 20 + 10 + 8 + 4 + 12 + 12 + 4 + 8 + 20 + 12 + 12;
        uint32_t first = bus_rd32(list), second = bus_rd32(list + 4);
        list += 8;
        wr32(at, first);
        uint16_t bucket = (uint16_t)(S_BUCKETS + 2 + ((first & 0xFF) & 0xFC));
        link_into(bucket, count);
        count++;
        wr8((uint16_t)(at + 3), count);
        wr32((uint16_t)(at + 4), second);
        at += 8;
        wr16(bucket, at);
        if (bus_rd16(list) == 0xFFFF) { c += 8; more = 0; }
        else c += 10;
    }
    wr16(S_NEXT, at);
    wr8(S_COUNT, count);
    cpu_charge_insn(c + 12 + 12 + 4 + 16);
}

/* $001FC8. Four palette lines from a list of pointers (0, the line left as it is) into the
 * palette and its copy at $FFE380. */
void LoadPalettes(uint32_t list)
{
    uint32_t to = RAM_BASE | v_palette;
    for (int line = 0; line < 4; line++) to = LoadPaletteLine(&list, to);
}

/* $001FE2. One line of 16 colours from the list's next pointer, into the palette at `to` and
 * the copy $80 bytes on, returns the next line's place. */
uint32_t LoadPaletteLine(uint32_t *list, uint32_t to)
{
    uint32_t src = bus_rd32(*list);
    *list += 4;
    if (src) {
        for (uint32_t i = 0; i < 32; i += 4) {
            bus_wr32(to + i, bus_rd32(src + i));
            bus_wr32(to + 0x80 + i, bus_rd32(src + i));
        }
    }
    return to + 32;
}
