/* Helpers the objects share, free slots in the objects' ranges, the player's distance, the
 * slots' clearing, the boxes and kinds from a list, the stage's music, a scaled sine table, a
 * DMA of tiles into the queue. The slot searches are the scheme of gunstars' src/objects.c
 * (SlotFree24 and the others), n slots from a0, Z set at a free one, else a0 the last and d0 its
 * type, Alien Soldier's ranges and instructions. */
#include "game.h"

#define SINE_QUARTER 0x01B494u   /* 65 words, a quarter turn */

/* n slots from *slot, $60 apart, a free one (1, *type 0), or the last and its type (0).
 * Charged by instruction (the 68000's times, `pre` before the first test), the searches are one
 * run of unrolled tests, FreeSlot28 going on into FreeSlot20, FreeSlot8 and FreeSlot4, so each
 * charges its whole search (28 a slot taken, 34 to the rts from a free one, 36 when none is) */
static int slots_from(uint16_t *slot, uint16_t *type, int n, int16_t step, uint32_t pre)
{
    uint16_t a = *slot;
    int k;
    for (k = 0;; k++) {
        *type = rd16(a);
        if (!*type || k == n - 1) break;
        a = (uint16_t)(a + step);
    }
    cpu_charge_insn(pre + 28u * (uint32_t)k + (*type ? 36 : 34));
    *slot = a;
    return *type == 0;
}

/* $01C050. A free slot of the 28 from $CF80. */
int FreeSlot28(uint16_t *slot, uint16_t *type)
{
    *slot = 0xCF80;
    return slots_from(slot, type, 28, 0x60, 8);
}

/* $01C0A4. Of 20 from *slot. */
int FreeSlot20(uint16_t *slot, uint16_t *type) { return slots_from(slot, type, 20, 0x60, 0); }

/* $01C11C. Of 8. */
int FreeSlot8(uint16_t *slot, uint16_t *type) { return slots_from(slot, type, 8, 0x60, 0); }

/* $01C144. Of 4. */
int FreeSlot4(uint16_t *slot, uint16_t *type) { return slots_from(slot, type, 4, 0x60, 0); }

/* $01C16A. Of the 28 from $D9A0 down. */
int FreeSlot28Down(uint16_t *slot, uint16_t *type)
{
    *slot = 0xD9A0;
    return slots_from(slot, type, 28, -0x60, 8);
}

/* a dbf search, count + 1 slots from *slot, past the last when none is free */
static int slots_dbf(uint16_t *slot, uint16_t *type, uint16_t count)
{
    uint16_t a = *slot;
    for (;;) {
        *type = rd16(a);
        if (!*type) break;
        a = (uint16_t)(a + 0x60);
        if (count-- == 0) break;
    }
    *slot = a;
    return *type == 0;
}

/* $01C014. Of the 16 from $C680. */
int FreeSlotC680(uint16_t *slot, uint16_t *type)
{
    *slot = 0xC680;
    return slots_dbf(slot, type, 15);
}

/* $01C028. Of the 4 from $DB20. */
int FreeSlotDB20(uint16_t *slot, uint16_t *type)
{
    *slot = 0xDB20;
    return slots_dbf(slot, type, 3);
}

/* $01C304. FreeSlot28's, or from $CF80 the first free or giving way (bit 6 of +3, cleared) of
 * 27, none, Z clear. */
int FreeOrSpareSlot(uint16_t *slot, uint16_t *type)
{
    if (FreeSlot28(slot, type)) return 1;
    uint16_t a = 0xCF80;
    for (int n = 26; n >= 0; n--) {
        *type = rd16(a);
        if (!*type) { *slot = a; return 1; }
        if (bit8((uint16_t)(a + 3), 6)) {
            for (int i = 0; i < 0x60; i += 4) wr32((uint16_t)(a + i), 0);
            *slot = a;
            return 1;
        }
        a = (uint16_t)(a + 0x60);
    }
    *slot = a;
    return 0;
}

/* $01C288. Every object of the 61 from $C620 cleared but types `keep` and `keep2`. */
void ClearObjectsBut(uint16_t keep, uint16_t keep2)
{
    ClearSlotsBut(0xC620, keep, keep2, 0, 60);
}

/* $01C290. `count`+1 slots from `slot` on filled with `fill`, but those of types `keep` and
 * `keep2` and the empty ones. */
void ClearSlotsBut(uint16_t slot, uint16_t keep, uint16_t keep2, uint32_t fill, uint16_t count)
{
    /* (its loop branches back to its entry, its cost, 38, is a pass's, the rest charged here) */
    uint16_t a = slot, t = 0;
    for (int n = count; n >= 0; n--, a = (uint16_t)(a + 0x60)) {
        if (n != count) cpu_charge(38);
        t = rd16(a);
        if (!t || t == keep || t == keep2) continue;
        for (int i = 0; i < 0x60; i += 4) wr32((uint16_t)(a + i), fill);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | t;   /* d2.w, the last slot's type */
}

/* $01C398. The slot's $60 bytes cleared (a0 left). */
void ClearSlotAt(uint16_t slot)
{
    for (int i = 0; i < 0x60; i += 4) wr32((uint16_t)(slot + i), 0);
}

/* $01B746. The objects' slots $C620-$DCA0 cleared. */
void ClearStageObjects(void)
{
    uint16_t a = 0xC620;
    do {
        for (int i = 0; i < 0x60; i += 4) wr32((uint16_t)(a + i), 0);
        a = (uint16_t)(a + 0x60);
    } while (a < 0xDCA0);
}

/* $01B980. The collision kinds 1, 4 and 7 (+$21 & $92) of the 61 objects from $C620 off. */
void ObjectsHarmless(void)
{
    uint16_t a = 0xC620;
    for (int n = 60; n >= 0; n--, a = (uint16_t)(a + 0x60))
        if (rd8((uint16_t)(a + 0x21)) & 0x92) wr8((uint16_t)(a + 0x21), 0);
}

/* $01B9A0. Objects' collisions from a list (to $FFFE), the object (a word), its kind (+$21), its
 * power (a byte, bit 0 shielded, the rest twice the +$24 word), its two boxes (+$28, +$2C), its
 * hurt (+$26, a byte, twice), its +$23. */
void ObjectsBoxes(uint32_t list)
{
    /* (its loop branches back to its entry, its cost, 238, is a pass's, the rest charged here) */
    for (int pass = 0;; pass++) {
        if (pass) cpu_charge(238);
        uint16_t obj = bus_rd16(list); list += 2;
        if (obj == 0xFFFE) return;
        wr8((uint16_t)(obj + 0x21), bus_rd8(list)); list += 1;
        wr8((uint16_t)(obj + 0x23), 0);
        uint8_t b = bus_rd8(list); list += 1;
        if (b & 1) {
            b &= (uint8_t)~1;
            wr8((uint16_t)(obj + 0x23), 0x10);
        }
        wr8((uint16_t)(obj + 0x25), (uint8_t)(b >> 1));
        wr8((uint16_t)(obj + 0x24), 0);
        wr32((uint16_t)(obj + 0x28), bus_rd32(list)); list += 4;
        wr32((uint16_t)(obj + 0x2C), bus_rd32(list)); list += 4;
        wr16((uint16_t)(obj + 0x26), (uint16_t)(bus_rd8(list) << 1)); list += 1;
        wr8((uint16_t)(obj + 0x23), bus_rd8(list)); list += 1;
    }
}

/* $01B404. The word d0 (a byte offset) of the table at $5A43E. */
uint16_t TableWord5A43E(uint16_t i)
{
    return rom16(0x05A43Eu + (uint32_t)(int32_t)(int16_t)i);
}

/* $01B410. The player's place from the object, dx (and its size), dy, d3 1. */
uint16_t PlayerDistance(uint16_t obj, uint16_t *dx, uint16_t *dy, uint32_t *one)
{
    /* charged by instruction (movea.w #, two move.w and sub.w d16 12 each, bpl.s, moveq, rts),
     * the fit was 94 */
    cpu_charge_insn(8 + 12 + 12 + 4 + ((int16_t)(rd16(PLAYER_OBJ + 0x10) - rd16((uint16_t)(obj + 0x10))) < 0 ? 8 + 4 : 10) + 12 + 12 + 4 + 16);
    *dx = (uint16_t)(rd16(PLAYER_OBJ + 0x10) - rd16((uint16_t)(obj + 0x10)));
    uint16_t size = (int16_t)*dx < 0 ? (uint16_t)(0 - *dx) : *dx;
    *dy = (uint16_t)(rd16(PLAYER_OBJ + 0x14) - rd16((uint16_t)(obj + 0x14)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | *dy;
    *one = 1;
    return size;
}

/* $01B44C. A sine table of 256 longs at dst scaled by `scale` times 4 (the quarter at $1B494
 * mirrored into the four quarters), a5 kept in v_scratch on the way. */
void ScaledSines(uint16_t scale, uint32_t dst, uint16_t obj)
{
    uint32_t a0 = dst, a1 = dst + 0x204, a2 = dst + 0x200, a3 = dst + 0x404, a4 = dst + 0x400;
    wr16(v_scratch, obj);
    int16_t m = (int16_t)(uint16_t)(scale << 2);
    uint32_t src = SINE_QUARTER;
    for (int i = 0; i < 64; i++) {
        uint32_t v = (uint32_t)((int16_t)rom16(src) * m);
        src += 2;
        bus_wr32(a0, v); a0 += 4;
        a1 -= 4; bus_wr32(a1, v);
        bus_wr32(a4, v); a4 += 4;
        v = 0 - v;
        bus_wr32(a2, v); a2 += 4;
        a3 -= 4; bus_wr32(a3, v);
    }
    uint32_t v = (uint32_t)((int16_t)rom16(src) * m);
    bus_wr32(a0, v);
    bus_wr32(a2, 0 - v);
}

/* loc_1B78C. A DMA into the queue (backwards), the VRAM address `vram` as its command, the
 * source (the RAM at src) in registers $95-$97, `reg` before them and the length's register
 * pair `length` last. v_scratch keeps the source's address halved. */
void QueueDmaRam(uint16_t vram, uint32_t length, uint16_t reg, uint32_t src)
{
    uint16_t q = rd16(v_dmaQueue);
    q = (uint16_t)(q - 2); wr16(q, (uint16_t)((vram >> 14) | 0x80));
    q = (uint16_t)(q - 2); wr16(q, (uint16_t)((vram & 0x3FFF) + 0x4000));
    uint32_t half = src >> 1;
    wr32(v_scratch, half);
    uint8_t mid = rd8(v_scratch + 2), high = rd8(v_scratch + 1) & 0x7F;
    q = (uint16_t)(q - 1); wr8(q, (uint8_t)half);
    q = (uint16_t)(q - 1); wr8(q, 0x95);
    q = (uint16_t)(q - 1); wr8(q, mid);
    q = (uint16_t)(q - 1); wr8(q, 0x96);
    q = (uint16_t)(q - 1); wr8(q, high);
    q = (uint16_t)(q - 1); wr8(q, 0x97);
    q = (uint16_t)(q - 2); wr16(q, reg);
    q = (uint16_t)(q - 4); wr32(q, length);
    wr16(v_dmaQueue, q);
    reg_d2 = high;   /* moveq #0, then the source's high byte */
}

/* $01B784. The tiles staged (v_tileStage) to VRAM vram, the auto increment 2 ($8F02). */
void QueueTileStage(uint16_t vram, uint32_t length)
{
    QueueDmaRam(vram, length, 0x8F02, (uint32_t)(int32_t)(int16_t)rd16(v_tileStage));
}

/* $01B8B8. A sound, the music off in the options (v_soundOff bit 1), sound 4 instead. */
void PlayMusic(uint8_t id)
{
    if (bit8(v_soundOff, 1)) id = 4;
    QueueSound(id);
}

/* $01B8CA. The stage's music (the table at $1B8EC), sound 4 with the music off. */
void PlayStageMusic(void)
{
    if (bit8(v_soundOff, 1)) { QueueSound(4); return; }
    QueueSound(rom8(0x01B8ECu + (uint32_t)(int32_t)(int16_t)((int16_t)rd16(v_stage) >> 1)));
}
