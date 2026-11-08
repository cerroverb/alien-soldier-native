/* Back Stringer's objects. */
#include "game.h"

/* $045696. Type $320, plane B's y follows it ($168 below). Asked (bit 0 of +$5E), it drops
 * +$5C / 16 pixels with a shake of both planes, and stops (flags $1000) from y $170 on, the
 * player is put behind it (bit 7 of its +$E cleared) while above it. */
void StringerDrop(uint16_t obj)
{
    if (bit8(obj + 0x5E, 0)) {
        clr8(obj + 0x5E, 0);
        int32_t drop = 0x1000 * (int16_t)rd16(obj + 0x5C);
        wr32(obj + 0x14, rd32(obj + 0x14) + (uint32_t)drop);
        wr16(obj + 0x5C, 0);
        wr16(v_shakeLevelA, 2);
        wr16(v_shakeLevelB, 3);
        if ((int16_t)(rd16(obj + 0x14) - 0x170) >= 0) {
            wr16(obj + 2, 0x1000);
            return;
        }
    }
    wr16(v_camBY, (uint16_t)(0x168 + rd16(obj + 0x14)));
    wr32(obj + 0x1C, 0);
    if ((int16_t)(rd16(PLAYER_OBJ + 0x14) - rd16(obj + 0x14)) < 0) clr8(PLAYER_OBJ + 0xE, 7);
}

#define SPIN_ATTRS 0x01C972u        /* the spinning pieces' attribute bits by their turn, four words */

/* $045946. Type $328 (reached by no code that runs), a shell. While the spawn delay runs,
 * hit (bit 7 of +$22, killed, bit 4, a big health drop in a slot at its place) it bursts
 * (Spark88Self, $E9584) thrown back an eighth of its speed, else rising $1000 a frame more
 * to above y $90 (then gone), turning by +$4E (its attribute's bits $1800 from $1C972) and by
 * +$48 along its angle (+$56, x 16 times the cosine), every other frame a piece (type $360,
 * $EC42A, turning as it does) thrown back twice its speed. */
void StringerShell(uint16_t obj)
{
    int burst = 1;
    if ((int16_t)rd16(v_spawnDelay) < 0) {
        int hit = bit8(obj + 0x22, 7);
        clr8(obj + 0x22, 7);
        if (!hit) {
            burst = 0;
        } else {
            int killed = bit8(obj + 0x22, 4);
            clr8(obj + 0x22, 4);
            if (killed) {
                uint16_t slot, type;
                if (FreeSlot28Down(&slot, &type)) {
                    DropHealthBig(slot);
                    wr16(slot + 0x10, rd16(obj + 0x10));
                    wr16(slot + 0x14, rd16(obj + 0x14));
                }
            }
        }
    }
    if (burst) {
        wr32(obj + 0x18, (uint32_t)-((int32_t)rd32(obj + 0x18) >> 3));
        wr32(obj + 0x1C, (uint32_t)-((int32_t)rd32(obj + 0x1C) >> 3));
        wr32(obj + 8, 0xE9584);
        Spark88Self(obj);
        return;
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) - 0x1000);
    if ((int16_t)(rd16(obj + 0x14) - 0x90) < 0) {
        set8(obj + 2, 4);
        return;
    }
    wr16(obj + 0x4C, (rd16(obj + 0x4C) + rd16(obj + 0x4E)) & 6);
    wr16(obj + 0xE, rd16(obj + 0xE) & 0xE7FF);
    wr16(obj + 0xE, rd16(obj + 0xE) | rom16(SPIN_ATTRS + rd16(obj + 0x4C)));
    wr16(obj + 0x56, (rd16(obj + 0x56) + rd16(obj + 0x48)) & 0x1FE);
    wr32(obj + 0x18, (uint32_t)((int32_t)(int16_t)rom16(0x01B514 - 0x80 + rd16(obj + 0x56)) << 4));
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    uint32_t vx = (uint32_t)(-(int32_t)rd32(obj + 0x18)) << 1;
    uint32_t vy = (uint32_t)(-(int32_t)rd32(obj + 0x1C)) << 1;
    wr32(slot + 0x18, vx);
    wr32(slot + 0x1C, vy);
    wr32(slot + 0x10, rd32(slot + 0x10) + vx);
    wr32(slot + 0x14, rd32(slot + 0x14) + vy);
    wr16(slot, 0x360);
    wr16(slot + 2, 0xEC80);
    wr16(slot + 0xE, 0xA300);
    wr32(slot + 8, 0xEC42A);
    wr16(slot + 0x4A, rd16(obj + 0x4E));
    wr8(slot + 0x20, 0);
}

/* $045A5A. Type $360 (reached by no code that runs), a shell's piece, turning by +$4A (the
 * attribute's bits $1800 from $1C972) until its +$C reaches $80, then hidden ($1000). */
void StringerShellPiece(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0xC) - 0x80) >= 0) {
        wr16(obj + 2, 0x1000);
        return;
    }
    wr16(obj + 0x48, (rd16(obj + 0x48) + rd16(obj + 0x4A)) & 6);
    wr16(obj + 0xE, rd16(obj + 0xE) & 0xE7FF);
    wr16(obj + 0xE, rd16(obj + 0xE) | rom16(SPIN_ATTRS + rd16(obj + 0x48)));
}
