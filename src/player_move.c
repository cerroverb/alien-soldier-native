/* The player's movement helpers, the terrain probes as its states use them (none while
 * v_playerAction's low byte has bit 5), its speed's steps, the facing from the pad and the aim,
 * its animation and its sprites. */
#include "game.h"

/* bit 5 of v_playerAction's low byte, the terrain is not looked at */
static int no_terrain(void) { return bit8(v_playerAction + 1, 5); }

/* $016CC8. */
void PlayerSides(uint16_t obj)
{
    /* charged by instruction (btst #,abs.w 16, bne.w 10 to an rts or 12, jmp abs.l 12) */
    if (no_terrain()) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 12);
    TerrainSides(obj);
}

/* $016CD8. */
void PlayerSidesTall(uint16_t obj)
{
    /* charged by instruction, as PlayerSides */
    if (no_terrain()) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 12);
    TerrainSidesTall(obj);
}

/* $016CE8. The platforms, then the floor. */
void PlayerFloor(uint16_t obj)
{
    /* charged by instruction (btst #,abs.w 16, bne.w, jsr abs.l 20, jmp abs.l 12), paid before
     * each call */
    if (no_terrain()) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 20);
    PlatformsCheck(obj);
    cpu_charge_insn(12);
    TerrainDown(obj);
}

/* $016CFE. The platforms, then the floor while not going up. */
void PlayerFloorFalling(uint16_t obj)
{
    /* charged by instruction, as PlayerFloor */
    if (no_terrain()) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 20);
    PlatformsCheck(obj);
    cpu_charge_insn(12);
    TerrainDownFalling(obj);
}

/* $016D14. The platforms, then the ceiling. */
void PlayerCeiling(uint16_t obj)
{
    /* charged by instruction, as PlayerFloor */
    if (no_terrain()) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 20);
    PlatformsCheck(obj);
    cpu_charge_insn(12);
    TerrainUp(obj);
}

/* $016D2A. The platforms, then the ceiling while going up. */
void PlayerCeilingRising(uint16_t obj)
{
    /* charged by instruction, as PlayerFloor */
    if (no_terrain()) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 20);
    PlatformsCheck(obj);
    cpu_charge_insn(12);
    TerrainUpRising(obj);
}

/* $016D40. The platforms, then the floor, or the ceiling upside down (bit 4 of +$E). */
void PlayerFloorOrCeiling(uint16_t obj)
{
    /* charged by instruction, as PlayerFloor (btst #,d16 16, beq.w, jmp abs.l 12) */
    if (no_terrain()) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 20);
    PlatformsCheck(obj);
    if (!bit8((uint16_t)(obj + 0xE), 4)) { cpu_charge_insn(16 + 10); TerrainDown(obj); }
    else { cpu_charge_insn(16 + 12 + 12); TerrainUp(obj); }
}

/* $016D60. The walls, and 24 above (below upside down). */
void PlayerSidesUp(uint16_t obj)
{
    if (no_terrain()) return;
    TerrainSidesFar(obj, bit8((uint16_t)(obj + 0xE), 4) ? 24 : -24);
}

/* $016C40. Left or right held turns the player (bit 3 of +$E, right). */
void PlayerFaceByPad(uint16_t obj)
{
    if (bit8((uint16_t)(obj + 0x69), 2)) { clr8((uint16_t)(obj + 0xE), 3); return; }
    if (bit8((uint16_t)(obj + 0x69), 3)) set8((uint16_t)(obj + 0xE), 3);
}

/* $016C62. A free one of the first 12 shot slots. */
int ShotSlot12(uint16_t *slot)
{
    *slot = SHOTS;
    return FindSlotFrom(11, slot);
}

/* $016DF6. Fire held in the fire-on-press mode (v_shotMode 0) turns the player to face its aim
 * (+$9E) when it points behind. */
void PlayerFaceAim(uint16_t obj)
{
    if (rd16(v_shotMode)) return;
    if (!bit8((uint16_t)(obj + 0x69), 4)) return;
    int8_t aim = (int8_t)rd8((uint16_t)(obj + 0x9E));
    if (bit8((uint16_t)(obj + 0xE), 3)) {
        if ((int8_t)(aim - 3) < 0) return;
        if ((int8_t)(aim - 6) >= 0) return;
    } else {
        if ((int8_t)(aim - 2) >= 0 && (int8_t)(aim - 7) < 0) return;
    }
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) ^ 0x800);
}

/* $016E34. The speed x (+$18) up by $A800 toward the facing, to 4.125 at most. */
void PlayerAccelerate(uint16_t obj)
{
    uint32_t v = rd32((uint16_t)(obj + 0x18));
    if (!bit8((uint16_t)(obj + 0xE), 3)) {
        if ((int32_t)v >= 0 || (int32_t)(v - 0xFFFBE000u) >= 0) v -= 0xA800;
    } else {
        if ((int32_t)v < 0 || (int32_t)(v - 0x42000u) < 0) v += 0xA800;
    }
    wr32((uint16_t)(obj + 0x18), v);
}

/* $016EAA. The speed x toward 0 by step (to 0 at most). */
void PlayerSlow(uint16_t obj, uint32_t step)
{
    uint32_t v = rd32((uint16_t)(obj + 0x18));
    if ((int32_t)v >= 0) {
        v -= step;
        if ((int32_t)v < 0) v = 0;
    } else {
        v += step;
        if ((int32_t)v >= 0) v = 0;
    }
    wr32((uint16_t)(obj + 0x18), v);
}

/* $016EA4. By $C000. */
void PlayerSlowDefault(uint16_t obj) { PlayerSlow(obj, 0xC000); }

/* $0171D6. The animation's counter (+$52) on by step, its frame (of 8) from the table at
 * $171EC into +8. */
void PlayerAnimStep(uint16_t obj, uint16_t step)
{
    uint16_t n = (uint16_t)(rd16((uint16_t)(obj + 0x52)) + step);
    wr16((uint16_t)(obj + 0x52), n);
    wr32((uint16_t)(obj + 8), rom32(0x0171ECu + (n & 0x1C)));
}

/* $017262. A sprite of the ready list at *at ($138, tile $CFDB) at x *x, *x 8 on. */
void SpriteEntry(uint16_t *at, uint16_t *x)
{
    uint16_t a = *at;
    wr16(a, 0x138);
    wr16((uint16_t)(a + 2), 0);
    wr16((uint16_t)(a + 4), 0xCFDB);
    wr16((uint16_t)(a + 6), *x);
    *at = (uint16_t)(a + 8);
    *x = (uint16_t)(*x + 8);
}

/* the last word of an entry, its high byte up by dy, its low byte by dx */
static uint16_t moved(uint16_t w, uint16_t dy, uint8_t dx)
{
    return (uint16_t)((((w & 0xFF00) + dy) & 0xFF00) | (uint8_t)(w + dx));
}

/* $0174A8. The player's sprites built at $8780 (its mapping, +8, +$DC cleared), the entries of
 * *list (4 words, their place moved by dy, dx) to the first with bit 15, whose tiles (bits
 * 0-9, plus its size's) start the entries of *parts (to the one with bit 15), their tiles from
 * there. */
void PlayerSprites(uint16_t obj, uint8_t dx, uint8_t dy, uint32_t *list, uint32_t *parts, uint16_t *out)
{
    /* charged by instruction (the 68000's times, muls as the oracle counts it, 42 for 1-4), 78,
     * 102 a list entry, 190 the last, 72 a part, 86 the last, the median was 932 */
    uint32_t c = 78;
    uint16_t a3 = 0x8780;
    wr32((uint16_t)(obj + 8), 0xFFFF8780u);
    wr32((uint16_t)(obj + 0xDC), 0);
    uint16_t y = (uint16_t)(dy << 8);
    uint32_t a1 = *list, a2 = *parts;
    for (;;) {
        uint16_t w = bus_rd16(a1); a1 += 2;
        int last = w & 0x8000;
        w &= 0x7FFF;
        wr16(a3, w); a3 = (uint16_t)(a3 + 2);
        c += last ? 190 : 102;
        if (!last) {
            wr32(a3, bus_rd32(a1)); a1 += 4; a3 = (uint16_t)(a3 + 4);
            wr16(a3, moved(bus_rd16(a1), y, dx)); a1 += 2; a3 = (uint16_t)(a3 + 2);
            continue;
        }
        uint16_t tile = w & 0x3FF;
        uint8_t size = bus_rd8(a1);
        tile = (uint16_t)(tile + (uint16_t)((((size >> 2) + 1) * ((size & 3) + 1))));
        wr32(a3, bus_rd32(a1)); a1 += 4; a3 = (uint16_t)(a3 + 4);
        wr16(a3, moved(bus_rd16(a1), y, dx)); a1 += 2; a3 = (uint16_t)(a3 + 2);
        for (;;) {
            uint16_t p = bus_rd16(a2); a2 += 2;
            wr16(a3, (uint16_t)(p + tile)); a3 = (uint16_t)(a3 + 2);
            wr32(a3, bus_rd32(a2)); a2 += 4; a3 = (uint16_t)(a3 + 4);
            wr16(a3, bus_rd16(a2)); a2 += 2; a3 = (uint16_t)(a3 + 2);
            if (p & 0x8000) {
                c += 86;
                reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(p + tile);   /* d2.w, the last tile */
                break;
            }
            c += 72;
        }
        break;
    }
    cpu_charge_insn(c);
    *list = a1;
    *parts = a2;
    *out = a3;
}
