/* Bugmax (stage 12's boss), the pieces it drops and throws, $04D3C4-$04D85B. Type $338 a
 * bouncing pod, $33C a hatching egg that tints the palette, $340 a bouncing bomb, $344 a falling
 * wreck in sparks, the helpers that spawn $33C and $340 from the boss. The boss itself
 * ($4BEBC) is not ported yet. Alien Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u
#define HATCHING 0x941Bu            /* byte, an egg is hatching */
#define BOMB_ANGLE 0x9428u          /* word, the next bomb's angle, by $40 */
#define BURST 0x942Au               /* word, every piece bursts */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }

/* jmp through a table of words, each an offset from itself */
static void jump(uint32_t table, uint16_t i, uint16_t obj)
{
    uint32_t at = table + i;
    call_object(at + (uint32_t)(int16_t)rom16(at), obj);
}

/* $04D3C4. Type $344, falling, while +$5C is 0, every 8 frames (by its slot) a spark in front
 * of it, sometimes with a sound (the table at $4D43C). */
void BugmaxWreck(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x1000);
    if (w(obj, 0x5C)) return;
    if (((obj >> 4) + rd16(v_gameFrames)) & 7) return;
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    Spark88(a0);
    wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
    wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
    wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8((uint16_t)(obj + 0x20)) + 4));
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0x7FFF);
    wr32((uint16_t)(a0 + 8), 0x0E95DC);
    Random();
    if (rd8(v_random) & 3) return;
    QueueSoundUnless2((uint8_t)rom16(0x04D43C + (rd8(0xFF09) & 6)));
}

/* $04D444. Type $338, a pod, falling, flickering, the state's routine (the table at $4D45C,
 * state 4 is an rts). */
void BugmaxPod(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x2000);
    BugmaxFlicker(obj);
    jump(0x04D45C, w(obj, 4), obj);
}

/* $04D462. The pod's state 0, two bounces, in front 7 times in 8. */
void BugmaxPodInit(uint16_t obj)
{
    setw(obj, 0x48, 2);
    next_state(obj);
    if (rd8(v_random) & 7) setw(obj, 0xE, w(obj, 0xE) | 0x8000);
}

/* $04D47E. The pod's state 2, a pod that can be shot (+$5F) blinks and bursts when hit (or
 * explodes on landing), the others bounce on y $130 at half speed, +$48 times. */
void BugmaxPodBounce(uint16_t obj)
{
    if (rd8((uint16_t)(obj + 0x5F))) {
        if (bit8((uint16_t)(obj + 0x22), 7)) {
            clr8((uint16_t)(obj + 0x22), 7);
            if (bit8((uint16_t)(obj + 0x22), 4)) {
                clr8((uint16_t)(obj + 0x22), 4);
                DropHealthHere(obj);
                return;
            }
            wr32((uint16_t)(obj + 0x18), 0);
            wr32((uint16_t)(obj + 0x1C), 0);
            wr32((uint16_t)(obj + 8), 0x0E95DC);
            Spark88Self(obj);
            return;
        }
        BugmaxPodBlink(obj);
    }
    if (bit8((uint16_t)(obj + 0x1C), 7)) return;
    if ((int16_t)w(obj, 0x14) < 0x130) return;
    setw(obj, 0x14, 0x130);
    if (rd8((uint16_t)(obj + 0x5F))) {
        wr32((uint16_t)(obj + 0x18), 0);
        wr32((uint16_t)(obj + 0x1C), 0);
        setw(obj, 0x26, 0x32);
        BigExplosionSelf(obj);
        return;
    }
    wr32((uint16_t)(obj + 0x1C), (uint32_t)-(uint32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 1));
    wr32((uint16_t)(obj + 0x18), (uint32_t)((int32_t)rd32((uint16_t)(obj + 0x18)) >> 1));
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) next_state(obj);
}

/* $04D506. A pod that can be shot, its attributes by the frame (palette line 2's colours $11,
 * $16, $17), unchanged one frame in 8. */
void BugmaxPodBlink(uint16_t obj)
{
    if (!rd8((uint16_t)(obj + 0x5F))) return;
    uint16_t f = rd16(v_gameFrames) & 7;
    if (!f) return;
    if (f == 1) setw(obj, 0xE, 0xC4F1);
    else if (f == 2) setw(obj, 0xE, 0xC4F6);
    else setw(obj, 0xE, 0xC4F7);
}

/* $04D53C. Every 4 frames the flips turned (the table at $4D560 by +$4A, 0-3). */
void BugmaxFlicker(uint16_t obj)
{
    if (rd16(v_gameFrames) & 3) return;
    setw(obj, 0x4A, (uint16_t)((w(obj, 0x4A) + 1) & 3));
    setw(obj, 0xE, w(obj, 0xE) ^ rom16(0x04D560 + 2 * w(obj, 0x4A)));
}

/* $04D568. An egg (type $33C) in slot a0 from the boss (a5), behind it, up to $40 to its left at
 * random, rising. */
void BugmaxSpawnEgg(uint16_t a0, uint16_t obj)
{
    wr16(a0, 0x33C);
    wr16((uint16_t)(a0 + 2), 0xEF80);
    wr32((uint16_t)(a0 + 8), 0x0ECBD0);
    wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
    wr8((uint16_t)(a0 + 0x21), 0x40);
    wr32((uint16_t)(a0 + 0x2C), 0xFE02FC04);
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8((uint16_t)(a0 + 0x20)) - 4));
    wr16((uint16_t)(a0 + 0x26), 0x14);
    wr16((uint16_t)(a0 + 0x24), 0x18);
    wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
    addw((uint16_t)(a0 + 0x10), (int16_t)((rd8(0xFF09) & 0x3F) - 0x40));
    wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
    wr16((uint16_t)(a0 + 0x1C), 0xFFFF);
}

/* $04D5C8. Type $33C, an egg, shaking by $20 each frame while it moves, the state's routine
 * (the table at $4D5FE, state 8 is an rts). */
void BugmaxEgg(uint16_t obj)
{
    if (rd32((uint16_t)(obj + 0x1C))) {
        if (rd16(v_gameFrames) & 1) {
            addw((uint16_t)(obj + 0x10), -0x20);
            addw((uint16_t)(obj + 0x14), -0x20);
        } else {
            addw((uint16_t)(obj + 0x10), 0x20);
            addw((uint16_t)(obj + 0x14), 0x20);
        }
    }
    jump(0x04D5FE, w(obj, 4), obj);
}

/* $04D608. The egg's state 0, falling, the first one hit (while none hatches) stops and hatches
 * with a spark, on the terrain, or when every piece bursts, it becomes a spark. */
void BugmaxEggFall(uint16_t obj)
{
    BugmaxFlicker(obj);
    addl((uint16_t)(obj + 0x1C), 0x800);
    if (!rd8(HATCHING) && bit8((uint16_t)(obj + 0x22), 7)) {
        clr8((uint16_t)(obj + 0x22), 7);
        wr32((uint16_t)(obj + 0x1C), 0);
        setw(obj, 2, 0x4D80);
        wr8(HATCHING, 1);
        setw(obj, 0x5C, 0);
        wr8((uint16_t)(obj + 0x21), 0);
        next_state(obj);
        uint16_t a0, type;
        if (!FreeSlot28(&a0, &type)) return;
        Spark88(a0);
        wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
        wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
        wr32((uint16_t)(a0 + 8), 0x0E953C);
        wr16((uint16_t)(a0 + 0x1C), 0xFFFE);
        return;
    }
    uint16_t x = 0, y = 0, word;
    if (!TerrainAtFrom(obj, &x, &y, &word) && !rd16(BURST)) return;
    wr32((uint16_t)(obj + 8), 0x0E95DC);
    setw(obj, 0x1C, 0xFFFE);
    Spark88Self(obj);
}

/* $04D692. The egg's state 2, the palette darkened by 2 a frame to -$10, then $80 frames. */
void BugmaxEggDarken(uint16_t obj)
{
    BugmaxEggTint(obj);
    addw((uint16_t)(obj + 0x5C), -2);
    if (w(obj, 0x5C) != 0xFFF0) return;
    setw(obj, 0x48, 0x80);
    next_state(obj);
}

/* $04D6AE. The egg's state 4, +$48 frames dark. */
void BugmaxEggDark(uint16_t obj)
{
    BugmaxEggTint(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) next_state(obj);
}

/* $04D6BE. The egg's state 6, lightened by 2 every 32 frames to 2, then gone. */
void BugmaxEggLighten(uint16_t obj)
{
    BugmaxEggTint(obj);
    if (rd16(v_gameFrames) & 0x1F) return;
    addw((uint16_t)(obj + 0x5C), 2);
    if (w(obj, 0x5C) != 2) return;
    wr8(HATCHING, 0);
    set8((uint16_t)(obj + 2), 4);
    next_state(obj);
}

/* $04D6EA. Palette lines 0-1 and line 3 tinted by +$5C. */
void BugmaxEggTint(uint16_t obj)
{
    TintColours(w(obj, 0x5C), 0x1F, 0xE000, v_palette);
    TintColours(w(obj, 0x5C), 0xF, 0xE000, 0xE360);
}

/* $04D718. A bomb (type $340) in slot a0 from the boss (a5), in front of it, its x speed by the
 * next angle ($9428 up by $40), at its y + its y speed's high word. */
void BugmaxSpawnBomb(uint16_t a0, uint16_t obj)
{
    wr16(a0, 0x340);
    wr16((uint16_t)(a0 + 2), 0xEF80);
    wr32((uint16_t)(a0 + 8), 0x0ECBDC);
    wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
    wr8((uint16_t)(a0 + 0x21), 0xC0);
    wr8((uint16_t)(a0 + 0x23), 0x80);
    wr32((uint16_t)(a0 + 0x2C), 0xFF01FF01);
    wr32((uint16_t)(a0 + 0x28), 0xF408F408);
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8((uint16_t)(a0 + 0x20)) + 4));
    wr16((uint16_t)(a0 + 0x26), 0x14);
    wr16((uint16_t)(a0 + 0x24), 0xFF);
    wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
    addw(BOMB_ANGLE, 0x40);
    int16_t s = (int16_t)rom16(SINE + (rd16(BOMB_ANGLE) & 0x1FE));
    wr32((uint16_t)(a0 + 0x18), (uint32_t)(int32_t)s << 1);
    wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
    addw((uint16_t)(a0 + 0x14), (int16_t)w(obj, 0x1C));
}

/* (loc_4D82E, in BugmaxBomb's routine) The bomb explodes, a sound, a big explosion. */
static void bomb_explode(uint16_t obj)
{
    QueueSoundUnless2(0xE4);
    wr32((uint16_t)(obj + 0x18), 0);
    wr32((uint16_t)(obj + 0x1C), 0);
    setw(obj, 0x26, 0xC8);
    wr32((uint16_t)(obj + 0x2C), 0xFC04F808);
    BigExplosionSelf(obj);
}

/* $04D79C. Type $340, a bomb, falling, it explodes when every piece bursts or when hit, is
 * knocked away (sub_2BD1E) when struck (bits 4 and 6 of +$22), else the state's routine (the
 * table at $4D7D6). */
void BugmaxBomb(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x2000);
    if (rd16(BURST)) {
        bomb_explode(obj);
        return;
    }
    int hit4 = bit8((uint16_t)(obj + 0x22), 4);
    clr8((uint16_t)(obj + 0x22), 4);
    if (!hit4) {
        int hit6 = bit8((uint16_t)(obj + 0x22), 6);
        clr8((uint16_t)(obj + 0x22), 6);
        if (!hit6) {
            int hit7 = bit8((uint16_t)(obj + 0x22), 7);
            clr8((uint16_t)(obj + 0x22), 7);
            if (hit7) bomb_explode(obj);
            else jump(0x04D7D6, w(obj, 4), obj);
            return;
        }
    }
    DropHealthMaybeHere(obj, 7);
}

/* $04D7DA. The bomb's state 0, three bounces, then the bounce (the same frame). */
void BugmaxBombInit(uint16_t obj)
{
    setw(obj, 0x48, 3);
    next_state(obj);
    BugmaxBombBounce(obj);
}

/* $04D7E4. The bomb's state 2, falling onto the terrain it bounces at half speed with a random
 * drift and a sound, at the third it explodes. */
void BugmaxBombBounce(uint16_t obj)
{
    if (bit8((uint16_t)(obj + 0x1C), 7)) return;
    uint16_t x = 0, y = 0, word;
    if (!TerrainAtFrom(obj, &x, &y, &word)) return;
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) {
        bomb_explode(obj);
        return;
    }
    wr32((uint16_t)(obj + 0x1C), (uint32_t)-(uint32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 1));
    Random();
    setw(obj, 0x18, (uint16_t)((rd8(v_random) & 7) - 4));
    QueueSoundUnless2(0xE3);
}
