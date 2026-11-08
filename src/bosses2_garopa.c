/* Objects of Wolf Garopa's stage (stage 22, the runs of stages 20 and 21 reach it),
 * $050AF0-$050E3B, type $408 a falling rock that can be shot, $418 a door that pushes the player
 * back, $420 a scrolling piece. Their comparisons follow the 68k's flags, "cmp, bpl" tests the
 * sign of the difference, not a signed order. Alien Soldier's own code, ported instruction by
 * instruction. */
#include "game.h"

#define PLAYER 0xA400u              /* the player object, x at +$10, y at +$14 */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }

/* the N flag of a word compare (cmp.w b,a, a - b) */
static int minus(uint16_t a, uint16_t b) { return (int16_t)(uint16_t)(a - b) < 0; }

/* (loc_50B28, in GaropaRock's routine) bounced up into a spark */
static void rock_spark(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), (uint32_t)-rd32((uint16_t)(obj + 0x1C)));
    wr32((uint16_t)(obj + 8), 0x0E95A4);
    Spark160Self(obj);
}

/* $050AF0. Type $408, a rock, once the spawns stop (v_spawnDelay not negative) or when it is
 * struck, it breaks (sub_2BCFE) and flies left, or is deleted at random, when hit it bounces
 * back as a spark, out of x $78-$287 or above y $98 deleted, at y $150 it bounces with a sound. */
void GaropaRock(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) < 0) {
        if (!bit8((uint16_t)(obj + 0x22), 7)) {
            uint16_t x = w(obj, 0x10);
            if (minus(x, 0x78) || !minus(x, 0x288) || minus(w(obj, 0x14), 0x98)) {
                set8((uint16_t)(obj + 2), 4);
                return;
            }
            if (minus(w(obj, 0x14), 0x150)) return;
            QueueSoundUnless2(0x37);
            wr32((uint16_t)(obj + 0x18), (uint32_t)(((int32_t)rd32((uint16_t)(obj + 0x18)) >> 2) - 0x28000));
            rock_spark(obj);
            return;
        }
        if (!bit8((uint16_t)(obj + 0x22), 4)) {
            wr32((uint16_t)(obj + 0x18), (uint32_t)-rd32((uint16_t)(obj + 0x18)));
            rock_spark(obj);
            return;
        }
    }
    if (bit8(0xFF09, 0)) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    DropHealthHere(obj);
    setw(obj, 2, w(obj, 2) | 0xA00);
    wr32((uint16_t)(obj + 0x18), 0xFFFA8000);
}

/* $050D50. Type $418, a door at world x $1F0, gone when $9DBA is clear, when struck (bit 4 of
 * +$22) it breaks with a sound and a shake (its chunks redrawn, sub_0F752, before the camera
 * reaches $1F0). Otherwise the player, within $18 of its y (above or below by +$48), is kept to
 * its left, placed 2 before it and stopped, unless +$4C (set once the player was past it). */
void GaropaDoor(uint16_t obj)
{
    if (!rd8(0x9DBA)) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (bit8((uint16_t)(obj + 0x22), 4)) {
        QueueSoundUnless2(0xBC);
        wr16(0xA010, 6);
        if (minus(rd16(v_camX), 0x1F0)) sub_0F752();
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    setw(obj, 0x10, (uint16_t)(0x1F0 - rd16(v_camX)));
    uint16_t y = rd16(PLAYER + 0x14), x = rd16(PLAYER + 0x10);
    int beyond;
    if (!w(obj, 0x48)) beyond = minus((uint16_t)(y + 0x18), w(obj, 0x14));
    else beyond = !minus((uint16_t)(y - 0x18), w(obj, 0x14));
    if (beyond) {
        if (!minus(x, w(obj, 0x10))) setw(obj, 0x4C, 1);
        return;
    }
    if (minus(x, w(obj, 0x10))) return;
    if (w(obj, 0x4C)) return;
    wr16(PLAYER + 0x10, (uint16_t)(w(obj, 0x10) - 2));
    wr32(PLAYER + 0x18, 0);
    wr8(v_playerFrameFlags, 1);
    if (!minus(rd16(PLAYER + 0x10), 0x91)) return;
    set8((uint16_t)(obj + 0x21), 6);
    if (rd16(0xDB20)) set8(0xDB22, 4);
}

/* $050E0C. Type $420, +$1C frames, then gone, at $DC50's x + $30 while $DC40 is there, else
 * moving left by $A.8, then sub_2BDB0. */
void GaropaPiece(uint16_t obj)
{
    setw(obj, 0x1C, (uint16_t)(w(obj, 0x1C) - 1));
    if ((int16_t)w(obj, 0x1C) < 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (rd16(0xDC40)) setw(obj, 0x10, (uint16_t)(rd16(0xDC50) + 0x30));
    else wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) - 0xA8000);
    HealthPickup(obj);
}
