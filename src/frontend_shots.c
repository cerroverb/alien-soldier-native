/* The enemies' shots and the objects around them, aimed shots set up from the sine table, a
 * shot that bursts into debris, a block that marks the stage's map, the shots' bounds. Alien
 * Soldier's own code. */
#include "game.h"

/* FreeSlot28Down with the slot as the 68k's a0 */
static int free_slot_down(uint32_t *a0)
{
    uint16_t slot, type;
    int z = FreeSlot28Down(&slot, &type);
    *a0 = 0xFFFF0000u | slot;
    return z;
}

#define SINE 0x01B514u                   /* words, the sine (at -$80, by the angle) and cosine */
#define FIRST_OBJECT 0xC620u
#define OBJECTS_END 0xDCA0u

/* $02A8BA. The object deleted, every object of type $12C or $134 not yet bit 1 of its flags
 * gets sub_1A3B2. */
void ReleaseHolders(uint16_t obj)
{
    set8((uint16_t)(obj + 2), 4);
    uint16_t o = FIRST_OBJECT;
    do {
        if ((rd16(o) == 0x12C || rd16(o) == 0x134) && !bit8((uint16_t)(o + 2), 1)) ClearSlot(o);
        o += 0x60;
    } while ((int16_t)(o - OBJECTS_END) < 0);
}

/* $02A8EE. A still picture's set-up (once), its flags ($E100 with bit 15 of +$5E, else $E300),
 * its frame, attributes and size from the table at $2A924 by +$5E. */
void StillPicture(uint16_t obj)
{
    if (rd16((uint16_t)(obj + 4))) return;
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    wr16((uint16_t)(obj + 2), 0xE300);
    uint16_t i = rd16((uint16_t)(obj + 0x5E));
    if (i & 0x8000) {
        i &= 0x7FFF;
        wr16((uint16_t)(obj + 2), 0xE100);
    }
    wr32((uint16_t)(obj + 8), rom32(0x02A924 + i));
    wr16((uint16_t)(obj + 0xE), rom16(0x02A928 + i));
    wr8((uint16_t)(obj + 0x20), rom8(0x02A929 + i));
}

/* $02A94C. A block of the stage (while +4 is 0), set up as StillPicture from the table at
 * $2AA04, and its cells written into the map of collisions at $FF0000 (a list of offsets until
 * $8000, each the cell's value). */
void StageBlock(uint16_t obj)
{
    if (rd16((uint16_t)(obj + 4))) return;
    wr16((uint16_t)(obj + 2), 0xE300);
    uint16_t i = rd16((uint16_t)(obj + 0x5E));
    if (i & 0x8000) {
        i &= 0x7FFF;
        wr16((uint16_t)(obj + 2), 0xE100);
    }
    uint32_t t = rom32(0x02AA04 + (uint32_t)(int16_t)i);
    wr32((uint16_t)(obj + 8), bus_rd32(t));
    wr16((uint16_t)(obj + 0xE), bus_rd16(t + 4));
    wr8((uint16_t)(obj + 0x20), bus_rd8(t + 6));
    uint16_t cell = bus_rd16(t + 8);
    uint16_t x = rd16((uint16_t)(obj + 0x10)), y = rd16((uint16_t)(obj + 0x14));
    uint16_t k = 0;
    do {
        uint16_t at = (uint16_t)(x - 0x80 + rd16(0xA900) + bus_rd16(t + 0xA + k));
        at = (uint16_t)((int16_t)at >> 2) & 0x7E;
        uint16_t row = (uint16_t)(y - 0x80 - rd16(0xA904) + bus_rd16(t + 0xC + k));
        row = (uint16_t)(row << 4) & 0x1F80;
        at = (uint16_t)(at + row);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | at;
        wr16(at, cell);
        k += 4;
    } while (bus_rd16(t + 0xA + k) != 0x8000);
}

/* $02B210. A shot (type $148) at the object (a5) moved by dx, dy, its attributes' bit 15 and
 * size from `attr`, its speed `speed` along the angle `angle`, the full speed kept at +$50
 * (x) and +$54 (y), a quarter of it to start with. */
void AimedShot(uint16_t shot, uint16_t obj, uint16_t dx, uint16_t dy, uint16_t attr, uint16_t angle, uint16_t speed)
{
    wr16(shot, 0x148);
    wr16((uint16_t)(shot + 2), 0xED00);
    wr16((uint16_t)(shot + 4), 0);
    wr16((uint16_t)(shot + 0x26), 0x32);
    wr16((uint16_t)(shot + 0xE), (uint16_t)((attr & 0x8000) + 0x480));
    wr8((uint16_t)(shot + 0x20), (uint8_t)attr);
    wr32((uint16_t)(shot + 8), 0x0E9680);
    wr16((uint16_t)(shot + 0xC), 0);
    wr8((uint16_t)(shot + 0x21), 0);
    wr8((uint16_t)(shot + 0x23), 0);
    wr32((uint16_t)(shot + 0x2C), 0xFC04FC04);
    wr16((uint16_t)(shot + 0x10), rd16((uint16_t)(obj + 0x10)));
    wr16((uint16_t)(shot + 0x14), rd16((uint16_t)(obj + 0x14)));
    wr16((uint16_t)(shot + 0x10), (uint16_t)(rd16((uint16_t)(shot + 0x10)) + dx));
    wr16((uint16_t)(shot + 0x14), (uint16_t)(rd16((uint16_t)(shot + 0x14)) + dy));
    wr16((uint16_t)(shot + 0x48), 3);
    int32_t y = (int16_t)rom16(SINE - 0x80 + (uint32_t)(int16_t)angle) * (int16_t)speed;
    int32_t x = (int16_t)rom16(SINE + (uint32_t)(int16_t)angle) * (int16_t)speed;
    wr32((uint16_t)(shot + 0x54), (uint32_t)y);
    wr32((uint16_t)(shot + 0x50), (uint32_t)x);
    wr32((uint16_t)(shot + 0x18), (uint32_t)(x >> 2));
    wr32((uint16_t)(shot + 0x1C), (uint32_t)(y >> 2));
    reg_d2 = (uint32_t)(x >> 2);
}

/* $02B206. AimedShot at the difficulty's speed (10, or 11 above 0). */
void AimedShotDefault(uint16_t shot, uint16_t obj, uint16_t dx, uint16_t dy, uint16_t attr, uint16_t angle)
{
    uint16_t speed = 10;
    if (rd16(v_difficulty)) speed = 11;
    AimedShot(shot, obj, dx, dy, attr, angle, speed);
}

/* (in $02B4BE) A shot (type $17C) from a description at `desc`, its +$26, speed, frame, +$50,
 * its attributes' bit 15 and size from `attr`, along `angle`, or at the player when the
 * description's last word is 0. */
static void DescribedShot(uint16_t shot, uint32_t desc, uint16_t attr, uint16_t angle)
{
    wr16((uint16_t)(shot + 0x26), bus_rd16(desc));
    uint16_t speed = bus_rd16(desc + 2);
    wr32((uint16_t)(shot + 8), bus_rd32(desc + 4));
    wr32((uint16_t)(shot + 0x50), bus_rd32(desc + 8));
    wr16(shot, 0x17C);
    wr16((uint16_t)(shot + 2), 0xE180);
    wr16((uint16_t)(shot + 0xE), (uint16_t)((attr & 0x8000) + 0x480));
    wr8((uint16_t)(shot + 0x20), (uint8_t)attr);
    wr16((uint16_t)(shot + 0xC), 0);
    wr8((uint16_t)(shot + 0x21), 0);
    wr8((uint16_t)(shot + 0x23), 0);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)((attr & 0x8000) + 0x480);
    if (!bus_rd16(desc + 12)) {
        uint32_t d1;
        angle = AngleToPlayerFrom(shot, &d1);
    }
    int32_t y = (int16_t)rom16(SINE - 0x80 + (uint32_t)(int16_t)angle) * (int16_t)speed;
    int32_t x = (int16_t)rom16(SINE + (uint32_t)(int16_t)angle) * (int16_t)speed;
    wr32((uint16_t)(shot + 0x1C), (uint32_t)y);
    wr32((uint16_t)(shot + 0x18), (uint32_t)x);
}

/* $02B4BE. A shot from the description at $2B526. */
void DescribedShot0(uint16_t shot, uint16_t attr, uint16_t angle)
{
    DescribedShot(shot, 0x02B526, attr, angle);
}

/* $02B49E. A shot from a description (the table at $2B4B6 by `which`) in a free slot at x, y. */
void DescribedShotAt(uint16_t which, uint16_t attr, uint16_t x, uint16_t y, uint16_t angle)
{
    uint32_t shot;
    if (!free_slot_down(&shot)) return;
    wr16((uint16_t)(shot + 0x10), x);
    wr16((uint16_t)(shot + 0x14), y);
    DescribedShot((uint16_t)shot, rom32(0x02B4B6 + (uint32_t)(int16_t)which), attr, angle);
}

/* WallUnder's Z clear, its kind not 0, and not $80 (the cmpi.w #$80 it returns after) */
static int wall_under(uint16_t obj)
{
    uint16_t x, y, word;
    uint16_t k = WallUnder(obj, &x, &y, &word);
    return k != 0 && k != 0x80;
}

/* the shot hits (by the player's state at $FF808C and its own +$22), sub_2BCFE, or the player
 * hurt (`hit`), returns whether to burst, and sets the delete flag when the shot is spent */
static int ShotHit(uint16_t obj, int (*hit)(uint16_t))
{
    if ((int16_t)rd16(0x808C) < 0) {
        if (!bit8((uint16_t)(obj + 0x22), 7)) {
            if (!hit(obj)) return 0;
            set8((uint16_t)(obj + 2), 4);
            return 1;
        }
        if (!bit8((uint16_t)(obj + 0x22), 4)) {
            set8((uint16_t)(obj + 2), 4);
            return 1;
        }
    }
    DropHealthHere(obj);
    return 1;
}

/* $02B298. A shot that waits +$48 frames, then flies (its speed from +$50, +$54) until it
 * leaves the screen, hit or hitting, it bursts into a piece of debris going back at half its
 * speed. */
void BurstingShot(uint16_t obj)
{
    if ((int16_t)(rd16((uint16_t)(obj + 0x10)) - 0x70) < 0 || (int16_t)(rd16((uint16_t)(obj + 0x10)) - 0x1D0) >= 0
        || (int16_t)(rd16((uint16_t)(obj + 0x14)) - 0xA8) < 0 || (int16_t)(rd16((uint16_t)(obj + 0x14)) - 0x158) >= 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (!rd16((uint16_t)(obj + 4))) {
        wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
        if ((int16_t)rd16((uint16_t)(obj + 0x48)) >= 0) return;
        wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
        wr8((uint16_t)(obj + 0x21), 0x40);
        wr32((uint16_t)(obj + 8), 0x0E9788);
        wr16((uint16_t)(obj + 0xC), 0);
        wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x50)));
        wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x54)));
        return;
    }
    if (!ShotHit(obj, wall_under)) return;
    uint32_t a0;
    if (!free_slot_down(&a0)) return;
    uint16_t piece = (uint16_t)a0;
    wr16((uint16_t)(piece + 0x10), rd16((uint16_t)(obj + 0x10)));
    wr16((uint16_t)(piece + 0x14), rd16((uint16_t)(obj + 0x14)));
    uint32_t y = (uint32_t)-(int32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 1);
    uint32_t x = (uint32_t)-(int32_t)((int32_t)rd32((uint16_t)(obj + 0x18)) >> 1);
    wr32((uint16_t)(piece + 0x1C), y);
    wr32((uint16_t)(piece + 0x18), x);
    reg_d2 = x;
    SpawnEffect(piece, 0x02ACA6);
}

/* the burst's test, the tile under the shot of kind 4 or more (TileUnder, cmpi.w #4,d2, bmi) */
static int HurtPlayer(uint16_t obj)
{
    uint16_t x, y, word;
    return (int16_t)(TileUnder(obj, &x, &y, &word) - 4) >= 0;
}


/* $02B542. A shot that appears (its animation to its end), then flies until it leaves the
 * stage's bounds ($FFA970, $FFA974), hit or hitting, a spark going back at a quarter of its
 * speed. */
void SparkShot(uint16_t obj)
{
    if (!rd16((uint16_t)(obj + 4))) {
        if ((int16_t)(rd16((uint16_t)(obj + 0xC)) - 0x80) < 0) return;
        wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
        wr16((uint16_t)(obj + 2), 0xED80);
        wr32((uint16_t)(obj + 8), rd32((uint16_t)(obj + 0x50)));
        wr16((uint16_t)(obj + 0xC), 0);
        wr8((uint16_t)(obj + 0x21), 0x40);
        return;
    }
    uint16_t x = (uint16_t)(rd16(0xA900) + rd16((uint16_t)(obj + 0x10)));
    if ((int16_t)((uint16_t)(x - 0x80) - rd16(0xA970)) < 0 || (int16_t)((uint16_t)(x - 0x1C0) - rd16(0xA974)) >= 0
        || (int16_t)(rd16((uint16_t)(obj + 0x14)) - 0xA0) < 0 || (int16_t)(rd16((uint16_t)(obj + 0x14)) - 0x158) >= 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (!ShotHit(obj, HurtPlayer)) return;
    uint32_t a0;
    if (!free_slot_down(&a0)) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    uint16_t spark = (uint16_t)a0;
    wr16((uint16_t)(spark + 0x10), rd16((uint16_t)(obj + 0x10)));
    wr16((uint16_t)(spark + 0x14), rd16((uint16_t)(obj + 0x14)));
    uint32_t vx = (uint32_t)((int32_t)(uint32_t)-rd32((uint16_t)(obj + 0x18)) >> 2);
    uint32_t vy = (uint32_t)((int32_t)(uint32_t)-rd32((uint16_t)(obj + 0x1C)) >> 2);
    wr32((uint16_t)(spark + 0x18), vx);
    wr32((uint16_t)(spark + 0x1C), vy);
    wr32((uint16_t)(spark + 8), 0x0E9560);
    Spark160(spark);
}
