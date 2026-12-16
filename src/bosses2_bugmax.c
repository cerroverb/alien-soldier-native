/* Bugmax (stage 12's boss, object type $300, $04BEBC-$04D3C3 and $04D85E-$04DDD1), a body
 * ($C620) with a head ($C680) and five legs ($C6E0-$C860) that walk after the player, hung
 * from the previous piece by an angle (+$4C, turned by +$4E) and a radius (+$50), when its
 * health falls it curls up, launches and flies, eight tail pieces ($C8C0-$CB60) trail behind the
 * body, the last one grabbing the player, while plane B's lines ($9520, H-interrupt effect $10)
 * bend with the bob of its flight ($9400). The pieces it drops and throws, $04D3C4-$04D85B, type
 * $338 a bouncing pod, $33C a hatching egg that tints the palette, $340 a bouncing bomb, $344 a
 * falling wreck in sparks. Alien Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u
#define HATCHING 0x941Bu            /* byte, an egg is hatching */
#define BOMB_ANGLE 0x9428u          /* word, the next bomb's angle, by $40 */
#define BURST 0x942Au               /* word, every piece bursts */
#define BOSS 0xC620u                /* the boss's own slot */
#define HEAD 0xC680u                /* type $10 */
#define LEGS 0xC6E0u                /* five, $60 apart, to $C860 */
#define TAIL 0xC8C0u                /* eight, $60 apart, to $CB60 */
#define TAIL_END 0xCB60u            /* the last tail piece, the one that grabs */
#define BOB 0x9400u                 /* long, the flight's bob, a sine times its amplitude */
#define BOB_ANGLE 0x9404u           /* long, the high word the angle */
#define BOB_SPIN 0x9408u            /* long added to it (its high word a counter the states step) */
#define BOB_DOWN 0x940Cu            /* words, the bob's amplitude with a positive sine (below) */
#define BOB_UP 0x940Eu              /* and with a negative one (above) */
#define TAIL_STEP 0x9410u           /* word, the angle between the tail's pieces */
#define TAIL_RADIUS 0x9412u         /* word, the tail pieces' radius */
#define TAIL_AIM 0x9414u            /* word, the tail's angle while TAIL_AIMED */
#define FIN_ANGLE 0x9416u           /* word, the head's and first leg's angle in flight */
#define FACING_LEFT 0x9418u         /* byte, the flight's x speed grows leftward */
#define CHASE 0x9419u               /* byte, bit 0 chase TARGET_X (the player), bit 1 keep going */
#define TAIL_AIMED 0x941Au          /* byte, the tail points at TAIL_AIM */
#define NEAR 0x941Cu                /* byte, bit 0, within $10 of the target */
#define BAND_Y 0x9420u              /* word, the flight's height, and the band below it */
#define BAND_H 0x9422u
#define TARGET_X 0x9424u            /* word, the world x chased (0, the player's) */
#define PATTERN 0x9426u             /* word, the flight pattern, 0, 2 or 4 */
#define LINES 0x9520u               /* 96 words, plane B's lines for effect $10 */
#define TRAIL 0x95E0u               /* the body's past positions, 8 words of x, or 8 longs */
#define ANGLE_TRAIL 0x9600u         /* 32 words, the first leg's past angles */
#define TAIL_TRAIL 0x9680u          /* 64 words, the tail's */
#define PLAYER_LAYER 0xA420u        /* byte, the player object's +$20 */
#define GRAB_TIME 0x824Eu           /* the player grabbed, its time, flags and place */
#define GRAB_X 0x8250u
#define GRAB_Y 0x8252u
#define GRAB_FLAGS 0x825Cu
#define FLASH_LIST 0x003E3Cu        /* FlashColours' list for this boss */
#define TINT_LIST 0x003E2Eu         /* the colours tinted by the bob, a count - 1, then addresses */
#define PHASES 0x04BEE8u            /* by +$5E, words, each an offset from itself */
#define STATES 0x04C3D8u            /* by +4 */
#define PATTERNS 0x04CCB6u          /* by PATTERN */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static void d2_w(uint16_t v) { reg_d2 = (reg_d2 & 0xFFFF0000u) | v; }   /* move.w ...,d2 */
static int16_t sine(int16_t at) { return (int16_t)rom16(SINE + (uint32_t)(int32_t)at); }

/* jmp through a table of words, each an offset from itself */
static void jump(uint32_t table, uint16_t i, uint16_t obj)
{
    uint32_t at = table + i;
    call_object(at + (uint32_t)(int16_t)rom16(at), obj);
}

/* (loc_4D3D4, in BugmaxWreck's routine, the boss's state $5C enters it with d7 the state) Every
 * 8 frames (by d7 and the frame) a spark in front of the object, sometimes with a sound (the
 * table at $4D43C). */
static void wreck_sparks(uint16_t obj, uint16_t d7)
{
    if ((d7 + rd16(v_gameFrames)) & 7) return;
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

/* $04D3C4. Type $344, falling, while +$5C is 0, every 8 frames (by its slot) a spark in front of
 * it, sometimes with a sound. */
void BugmaxWreck(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x1000);
    if (w(obj, 0x5C)) return;
    wreck_sparks(obj, (uint16_t)(obj >> 4));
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

/* ---- the boss ---- */

/* $04DB88. A point at `angle` (in $1FE), `radius` from (x, y) (16.16), x in the return, y in
 * *py. */
uint32_t BugmaxPolarAt(uint16_t angle, uint16_t radius, uint32_t x, uint32_t y, uint32_t *py)
{
    angle &= 0x1FE;
    int16_t r = (int16_t)radius;
    *py = y + (uint32_t)((int32_t)sine((int16_t)(angle - 0x80)) * r);
    return x + (uint32_t)((int32_t)sine((int16_t)angle) * r);
}

/* $04DB7C. The point at a0's angle (+$4C turned by +$4E) and radius (+$50) from (x, y). */
uint32_t BugmaxPolar(uint16_t a0, uint32_t x, uint32_t y, uint32_t *py)
{
    d2_w(rd16((uint16_t)(a0 + 0x50)));
    uint16_t angle = (uint16_t)(rd16((uint16_t)(a0 + 0x4C)) + rd16((uint16_t)(a0 + 0x4E)));
    return BugmaxPolarAt(angle, rd16((uint16_t)(a0 + 0x50)), x, y, py);
}

/* a0 placed at its angle and radius from (x, y) */
static void place_polar(uint16_t a0, uint32_t x, uint32_t y)
{
    uint32_t py, px = BugmaxPolar(a0, x, y, &py);
    wr32((uint16_t)(a0 + 0x10), px);
    wr32((uint16_t)(a0 + 0x14), py);
}

/* a0 placed at `angle` and `radius` from (x, y) */
static void place_polar_at(uint16_t a0, uint16_t angle, uint16_t radius, uint32_t x, uint32_t y)
{
    d2_w(radius);
    uint32_t py, px = BugmaxPolarAt(angle, radius, x, y, &py);
    wr32((uint16_t)(a0 + 0x10), px);
    wr32((uint16_t)(a0 + 0x14), py);
}

/* the head, then each leg hung from the piece before it (the body first), `timed`, the
 * instructions charged before each call (the walk's, loc_4BF0C) and the loop's end after */
static void hang_legs(uint16_t obj, int timed)
{
    if (timed) cpu_charge_insn(8 + 16 + 16 + 18);
    place_polar(HEAD, rd32((uint16_t)(obj + 0x10)), rd32((uint16_t)(obj + 0x14)));
    if (timed) cpu_charge_insn(32 + 8 + 8 + 4);
    uint16_t from = obj;
    for (uint16_t a0 = LEGS; a0 <= LEGS + 4 * 0x60; a0 += 0x60) {
        if (timed) cpu_charge_insn(32 + 18);
        place_polar(a0, rd32((uint16_t)(from + 0x10)), rd32((uint16_t)(from + 0x14)));
        if (timed) cpu_charge_insn(32 + 4 + 8 + (a0 == LEGS + 4 * 0x60 ? 14 : 10));
        from = a0;
    }
}

/* a word pushed at the front of a buffer of n words, the rest moved up one */
static void push_word(uint16_t at, int n, uint16_t v)
{
    for (int i = 0; i < n; i++) {
        uint16_t old = rd16(at);
        wr16(at, v);
        v = old;
        at += 2;
    }
}

/* the same with longs */
static void push_long(uint16_t at, int n, uint32_t v)
{
    for (int i = 0; i < n; i++) {
        uint32_t old = rd32(at);
        wr32(at, v);
        v = old;
        at += 4;
    }
}

/* the legs from the second take their angles from ANGLE_TRAIL's rows (the last word of each) */
static void legs_from_trail(void)
{
    uint16_t a0 = LEGS, a1 = ANGLE_TRAIL;
    for (int i = 0; i < 4; i++) {
        a0 += 0x60;
        a1 += 0x10;
        wr16((uint16_t)(a0 + 0x4C), rd16((uint16_t)(a1 - 2)));
    }
}

/* an angle from (dx, dy), kept within [lo, hi] (unsigned, as the 68k compares) */
static uint16_t angle_within(uint16_t dx, uint16_t dy, uint16_t lo, uint16_t hi)
{
    uint32_t d1 = dy, a0 = 0;
    uint16_t angle = AngleIndex(dx, &d1, &a0);
    /* cmpi.w, bcs.s, cmpi.w, bhi.s, the move.w's and bra.s (paid by the caller's next charge) */
    cpu_charge_insn(angle >= hi ? 8 + 8 + 8 + 10 : angle <= lo ? 8 + 10 + 8 + 8 + 8 : 8 + 10 + 8 + 10);
    if (angle >= hi) angle = hi;
    else if (angle <= lo) angle = lo;
    d2_w(angle);
    return angle;
}

/* plane B's x from the boss's world x (+$5C) */
static void plane_b_x(uint16_t obj)
{
    wr16(v_camBX, (uint16_t)(0x168 - w(obj, 0x5C) + rd16(v_camX)));
}

/* the 68000's time of loc_4C392's tests (btst, bne.s, btst, bne.w, tst.w, bne.s, the death's
 * move.b, bset, move.w, move.w, bset, bra.w) and the state's jump (move.w, lea (d8,PC,Xn),
 * adda.w, jmp) */
static uint32_t states_cost(void)
{
    uint32_t c;
    if (bit8(v_flashFlags, 2)) c = 16 + 10;
    else if (bit8(v_flashFlags, 1)) c = 16 + 8 + 16 + 10;
    else if (rd16(v_bossHealth)) c = 16 + 8 + 16 + 12 + 12 + 10;
    else c = 16 + 8 + 16 + 12 + 12 + 8 + 16 + 20 + 16 + 16 + 20 + 10;
    return c + 12 + 12 + 12 + 8;
}

/* (loc_4C392, the phases' end) The death when the boss's health is gone, then the state. */
static void states(uint16_t obj)
{
    if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
        wr8(v_flashFlags, 2);
        set8((uint16_t)(obj + 0x5A), 0);
        setw(obj, 4, 0x56);
        wr16(BURST, 1);
        set8(v_timerStop, 0);
    }
    jump(STATES, w(obj, 4), obj);
}

/* $04BEBC. The type's routine, once started, the palette's flash, the world x in +$58, then the
 * phase's routine (the table at $4BEE8 by +$5E), which ends in the state's. */
void Bugmax(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call, tst.w, beq.w, then the
     * state's jump (move.w, lea (d8,PC,Xn), adda.w, jmp) or lea, jsr, after the flash move.w,
     * add.w, move.w and the phase's jump, the fit was 58 and 80 after the phase */
    if (!w(obj, 4)) {
        cpu_charge_insn(12 + 10 + 12 + 12 + 12 + 8);
        jump(STATES, w(obj, 4), obj);
        return;
    }
    cpu_charge_insn(12 + 12 + 12 + 20);
    FlashColours(FLASH_LIST);
    setw(obj, 0x58, (uint16_t)(w(obj, 0x10) + rd16(v_camX)));
    cpu_charge_insn(12 + 12 + 12 + 12 + 12 + 12 + 8);
    jump(PHASES, w(obj, 0x5E), obj);
}

/* $04BEF0. Walking, plane B behind it, the head and legs hung, the body's x pushed into TRAIL,
 * the head leans toward where the body was three frames ago (within $140-$1C0), the first leg
 * toward where it was eight frames ago (within $40-$C0), the other legs follow that angle
 * through ANGLE_TRAIL. */
void BugmaxWalk(uint16_t obj)
{
    plane_b_x(obj);
    wr16(v_camBY, (uint16_t)(w(obj, 0x14) + 0x128));
    cpu_charge_insn(44 + 32);
    hang_legs(obj, 1);
    push_word(TRAIL, 8, w(obj, 0x10));
    uint16_t x3 = rd16(TRAIL + 4), x8 = rd16(TRAIL + 0xE);
    /* the trail's push 28 and 8 words 20 each with dbf, the first angle's setup and jsr */
    cpu_charge_insn(28 + 8 * 20 + 7 * 10 + 14 + 12 + 12 + 4 + 12 + 24 + 20);
    wr16(HEAD + 0x4C, angle_within((uint16_t)(x3 - w(obj, 0x10)), (uint16_t)(rd16(HEAD + 0x14) - w(obj, 0x14)), 0x140, 0x1C0));
    cpu_charge_insn(12 + 4 + 12 + 24 + 20);
    uint16_t angle = angle_within((uint16_t)(x8 - w(obj, 0x10)), (uint16_t)(rd16(LEGS + 0x14) - w(obj, 0x14)), 0x40, 0xC0);
    wr16(LEGS + 0x4C, angle);
    push_word(ANGLE_TRAIL, 32, angle);
    legs_from_trail();
    /* the store and the angles' push (8 rows of 4 words, 20 each, the dbf's), the legs from the
     * trail (32, 4 of 40, the dbf's), bra.w, then loc_4C392's tests and the state's jump */
    uint32_t c = 12 + 4 + 8 + 8 + 8 + 8 * (4 * 20 + 3 * 10 + 14) + 7 * 10 + 14 + 32 + 4 * 40 + 3 * 10 + 14 + 10;
    if (bit8(v_flashFlags, 2)) c += 16 + 10;
    else if (bit8(v_flashFlags, 1)) c += 16 + 8 + 16 + 10;
    else if (rd16(v_bossHealth)) c += 16 + 8 + 16 + 12 + 12 + 10;
    else c += 16 + 8 + 16 + 12 + 12 + 8 + 16 + 20 + 16 + 16 + 20 + 10;
    cpu_charge_insn(c + 12 + 12 + 12 + 8);
    states(obj);
}

/* $04C008. Curled, plane B's y fixed, the legs placed from the last one up, each the previous
 * one's radius away at its own angle turned half a circle, the body from the first leg the same
 * way, the head hung from the body. */
void BugmaxCurl(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call, move.w, sub.w, add.w,
     * move.w, move.w #, movea.w, movea.w, move.w, the fit was 181 and 864 after the state's
     * routine */
    cpu_charge_insn(8 + 12 + 12 + 12 + 16 + 8 + 8 + 8);
    plane_b_x(obj);
    wr16(v_camBY, 0x1F0);
    uint16_t a1 = LEGS + 4 * 0x60, a0 = LEGS + 3 * 0x60;
    for (int i = 0; i < 4; i++) {
        cpu_charge_insn((i ? 16 + 16 + 4 + 8 + 10 : 0) + 16 + 16 + 12 + 12 + 12 + 8 + 18);   /* move.l, move.l, move.w, move.w, add.w, addi.w, bsr.w */
        uint16_t angle = (uint16_t)(rd16((uint16_t)(a0 + 0x4C)) + rd16((uint16_t)(a0 + 0x4E)) + 0x100);
        place_polar_at(a0, angle, rd16((uint16_t)(a1 + 0x50)), rd32((uint16_t)(a1 + 0x10)), rd32((uint16_t)(a1 + 0x14)));
        a1 = a0;
        a0 -= 0x60;
    }
    /* move.l, move.l, movea.w, lea, dbf, movea.w, move.l, move.l, move.w, move.w, add.w, addi.w,
     * bsr.w */
    cpu_charge_insn(16 + 16 + 4 + 8 + 14 + 4 + 16 + 16 + 12 + 12 + 12 + 8 + 18);
    uint16_t angle = (uint16_t)(w(obj, 0x4C) + w(obj, 0x4E) + 0x100);
    place_polar_at(obj, angle, rd16(LEGS + 0x50), rd32(LEGS + 0x10), rd32(LEGS + 0x14));
    cpu_charge_insn(16 + 16 + 8 + 16 + 16 + 18);              /* move.l, move.l, movea.w, move.l, move.l, bsr.w */
    place_polar(HEAD, rd32((uint16_t)(obj + 0x10)), rd32((uint16_t)(obj + 0x14)));
    cpu_charge_insn(16 + 16 + 10 + states_cost());            /* move.l, move.l, bra.w */
    states(obj);
}

/* (loc_4C22C, the flight's second half, shared with BugmaxLaunch) The body's world position
 * pushed into TRAIL's longs, the head and the first leg lean (FIN_ANGLE +/- $80) toward where the
 * body was 3 and 8 frames ago, the other legs follow through ANGLE_TRAIL, the tail pieces follow
 * the head's angle doubled through TAIL_TRAIL (or point at TAIL_AIM), each hung from the piece
 * before it, the head's picture flaps. */
static void fly_tail(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call, the push (move.w, add.w,
     * swap, move.w, lea, move.w, 8 longs of 38 with the dbf's), the two pasts and moveq's */
    cpu_charge_insn(12 + 12 + 4 + 12 + 8 + 8 + 8 * 38 + 4 + 16 + 16 + 4 + 4);
    push_long(TRAIL, 8, (uint32_t)(uint16_t)(w(obj, 0x10) + rd16(v_camX)) << 16 | w(obj, 0x14));
    uint32_t p3 = rd32(TRAIL + 8), p8 = rd32(TRAIL + 0x1C);
    uint16_t fins[2] = { HEAD, LEGS };
    uint32_t pasts[2] = { p3, p8 };
    uint16_t offs[2] = { 0x80, (uint16_t)-0x80 };
    for (int i = 0; i < 2; i++) {
        /* (move.w d2,abs.w, moveq, moveq) move.w, swap, move.w, sub.w, swap, swap, movea.w,
         * move.w, addi.w/subi.w, move.w, bsr.w */
        cpu_charge_insn((i ? 12 + 4 + 4 : 0) + 4 + 4 + 4 + 12 + 4 + 4 + 8 + 12 + 8 + 12 + 18);
        uint32_t x = (uint32_t)(uint16_t)((uint16_t)(pasts[i] >> 16) - rd16(v_camX)) << 16;
        uint32_t y = (uint32_t)(uint16_t)pasts[i] << 16;
        uint16_t a0 = fins[i];
        d2_w(rd16((uint16_t)(a0 + 0x50)));
        uint32_t py, px = BugmaxPolarAt((uint16_t)(rd16(FIN_ANGLE) + offs[i]), rd16((uint16_t)(a0 + 0x50)), x, y, &py);
        cpu_charge_insn(4 + 4 + 12 + 12 + 20);             /* swap, swap, sub.w, sub.w, jsr */
        uint32_t d1 = py << 16 | (uint16_t)((uint16_t)(py >> 16) - w(obj, 0x14)), a0r = 0;   /* swap d1, sub.w */
        uint16_t angle = AngleIndex((uint16_t)((uint16_t)(px >> 16) - w(obj, 0x10)), &d1, &a0r);
        wr16((uint16_t)(a0 + 0x4C), angle);
    }
    /* move.w d2,abs.w, the angles' push (move.w, lea, move.w, 8 rows of move.w # and 4 words of
     * 30 with the dbf's), the legs from the trail (4 movea/lea/move.w #, 4 of 50), the tail's
     * push (move.w, add.w, lea, move.w, 8 rows of 8 words), the tail's angles (4 of them, 8 of
     * 50), the tail's setup (move.w #, movea.w, move.w, movea.w) */
    cpu_charge_insn(12 + 4 + 8 + 8 + 8 * (8 + 4 * 30) + 4 * 8 + 7 * 10 + 14
                    + 8 + 8 + 8 + 8 + 4 * 50 + 4
                    + 12 + 4 + 8 + 8 + 8 * (8 + 8 * 30) + 8 * 4 + 7 * 10 + 14
                    + 8 + 8 + 8 + 8 + 8 * 50 + 4
                    + 8 + 8 + 12 + 8);
    push_word(ANGLE_TRAIL, 32, rd16(LEGS + 0x4C));
    legs_from_trail();
    push_word(TAIL_TRAIL, 64, (uint16_t)(rd16(HEAD + 0x4C) * 2));
    uint16_t a0 = TAIL, a1 = TAIL_TRAIL;
    for (int i = 0; i < 8; i++) {
        a1 += 0x10;
        wr16((uint16_t)(a0 + 0x4C), rd16((uint16_t)(a1 - 2)));
        a0 += 0x60;
    }
    uint16_t radius = rd16(TAIL_RADIUS), from = HEAD;
    d2_w(radius);
    a0 = TAIL;
    for (int i = 0; i < 8; i++) {
        /* tst.b, bne.s, move.w abs.w (or move.w d16, bra.s), add.w, move.l, move.l, bsr.w */
        cpu_charge_insn((rd8(TAIL_AIMED) ? 12 + 10 + 12 : 12 + 8 + 12 + 10) + 12 + 16 + 16 + 18);
        uint16_t angle = rd8(TAIL_AIMED) ? rd16(TAIL_AIM) : rd16((uint16_t)(a0 + 0x4C));
        angle = (uint16_t)(angle + rd16((uint16_t)(a0 + 0x4E)));
        uint32_t py, px = BugmaxPolarAt(angle, radius, rd32((uint16_t)(from + 0x10)), rd32((uint16_t)(from + 0x14)), &py);
        wr32((uint16_t)(a0 + 0x10), px);
        wr32((uint16_t)(a0 + 0x14), py);
        cpu_charge_insn(16 + 16 + 4 + 8 + (i == 7 ? 14 : 10));   /* move.l, move.l, movea.w, lea, dbf */
        from = a0;
        a0 += 0x60;
    }
    cpu_charge_insn(18);                                    /* bsr.w */
    BugmaxHeadFlap();
    cpu_charge_insn(states_cost());
    states(obj);
}

/* $04C09A. Launching, plane B's y fixed, the head hung from the body, each leg hung from the
 * piece before it at its own angle (not turned), then the flight's tail. */
void BugmaxLaunch(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call, move.w, sub.w, add.w,
     * move.w, move.w #, movea.w, move.l, move.l, bsr.w, the fit was 118 and 6,926 after */
    cpu_charge_insn(8 + 12 + 12 + 12 + 16 + 8 + 16 + 16 + 18);
    plane_b_x(obj);
    wr16(v_camBY, 0x1F0);
    place_polar(HEAD, rd32((uint16_t)(obj + 0x10)), rd32((uint16_t)(obj + 0x14)));
    cpu_charge_insn(16 + 16 + 8 + 8 + 4);                   /* move.l, move.l, move.w #, movea.w, movea.w */
    uint16_t from = obj;
    for (uint16_t a0 = LEGS; a0 <= LEGS + 4 * 0x60; a0 += 0x60) {
        cpu_charge_insn(16 + 16 + 12 + 12 + 18);            /* move.l, move.l, move.w, move.w, bsr.w */
        place_polar_at(a0, rd16((uint16_t)(a0 + 0x4C)), rd16((uint16_t)(a0 + 0x50)), rd32((uint16_t)(from + 0x10)), rd32((uint16_t)(from + 0x14)));
        /* move.l, move.l, movea.w, lea, dbf (and bra.w) */
        cpu_charge_insn(16 + 16 + 4 + 8 + (a0 == LEGS + 4 * 0x60 ? 14 + 10 : 10));
        from = a0;
    }
    fly_tail(obj);
}

/* $04C0FC. Flying, plane B's x from the body's, its lines $60, $5E, ... (96 of them), with a bob
 * the lines from the body's y bend plane B toward it, by $400 / bob - 1 a line, up to the bob's
 * lines (plane B's y $204 - y above the body, $22C - y below), the palette tinted by the bob,
 * while the head is still there (type $10) the head and legs hung as when walking, then the
 * tail. */
void BugmaxFly(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call, the fit was 446 and
     * 11,412 after, most of it the lines and the tail */
    wr16(v_camBX, (uint16_t)(0x190 - w(obj, 0x10)));
    uint16_t v = 0x60, a0 = LINES;
    for (int i = 0; i < 0x60; i++) {
        wr16(a0, v);
        a0 += 2;
        v -= 2;
    }
    /* move.w, sub.w, move.w, move.w, move.w, movea.w, 96 lines of 22 with the dbf's, tst.w */
    uint32_t c = 8 + 12 + 12 + 8 + 8 + 8 + 96 * 22 + 4 + 12;
    int16_t bob = (int16_t)rd16(BOB);
    if (!bob) c += 10;                                    /* beq.w */
    else if (bob >= 0) {
        wr16(v_camBY, (uint16_t)(0x204 - w(obj, 0x14)));
        /* beq.w, tst.w, bmi.w, move.w, sub.w, move.w, moveq, move.w, move.w, divu.w, swap, clr.w,
         * lsr.l, subi.l, movea.w, movea.w, move.w, subi.w, subi.w, andi.w, adda.w, move.l,
         * move.w */
        c += 12 + 12 + 12 + 8 + 12 + 12 + 4 + 8 + 12 + divu_cycles(0x400, (uint16_t)bob) + 4 + 4 + 16
             + 16 + 8 + 4 + 12 + 8 + 8 + 8 + 8 + 16 + 12;
        uint32_t step = ((0x400u / (uint16_t)bob) << 12) - 0x10000;
        reg_d2 = step;
        a0 = LINES;
        uint16_t a1 = a0;
        a0 += (uint16_t)((uint16_t)(w(obj, 0x14) - 8 - 0xA0) & 0x1FE);
        uint32_t d1 = rd32(v_camBY);
        uint16_t n = (uint16_t)bob;
        do {
            c += 6;                                       /* cmpa.w */
            if (a0 == a1) { c += 10; break; }             /* beq.w */
            c += 12 + 8 + 4 + 4 + 8;                      /* beq.w, sub.l, move.l, swap, move.w -(a0) */
            d1 -= step;
            a0 -= 2;
            wr16(a0, (uint16_t)(d1 >> 16));
            c += n ? 10 : 14 + 10;                        /* dbf (and bra.s) */
        } while (n-- != 0);
    } else {
        wr16(v_camBY, (uint16_t)(0x22C - w(obj, 0x14)));
        uint16_t up = (uint16_t)-bob;
        /* beq.w, tst.w, bmi.w, move.w, sub.w, move.w, moveq, move.w, move.w, neg.w, divu.w, swap,
         * clr.w, lsr.l, subi.l, movea.w, movea.w, adda.w, move.w, subi.w, subi.w, andi.w, adda.w,
         * move.l, move.w, neg.w */
        c += 12 + 12 + 10 + 8 + 12 + 12 + 4 + 8 + 12 + 4 + divu_cycles(0x400, up) + 4 + 4 + 16
             + 16 + 8 + 4 + 12 + 12 + 8 + 8 + 8 + 8 + 16 + 12 + 4;
        uint32_t step = ((0x400u / up) << 12) - 0x10000;
        reg_d2 = step;
        a0 = LINES;
        uint16_t a1 = (uint16_t)(a0 + 0xC0);
        a0 += (uint16_t)((uint16_t)(w(obj, 0x14) - 8 - 0xA0) & 0x1FE);
        uint32_t d1 = rd32(v_camBY);
        uint16_t n = up;
        do {
            c += 6;                                       /* cmpa.w */
            if (a0 == a1) { c += 10; break; }             /* beq.s */
            c += 8 + 8 + 4 + 4 + 8;                       /* beq.s, add.l, move.l, swap, move.w (a0)+ */
            d1 += step;
            wr16(a0, (uint16_t)(d1 >> 16));
            a0 += 2;
            c += n ? 10 : 14;                             /* dbf */
        } while (n-- != 0);
    }
    cpu_charge_insn(c + 18);                              /* bsr.w */
    BugmaxTint();
    if (rd16(HEAD) != 0x10) {
        cpu_charge_insn(8 + 12 + 10 + states_cost());     /* movea.w, cmpi.w, bne.w */
        states(obj);
        return;
    }
    cpu_charge_insn(12 + 12);                             /* cmpi.w, bne.w (hang_legs pays the movea.w) */
    hang_legs(obj, 1);
    fly_tail(obj);
}

/* $04DAEE. The colours of the list at $3E2E tinted by the bob, darker above (the words at
 * $4DB2C by the bob's eighths, to $40), lighter below ($4DB3E). */
void BugmaxTint(void)
{
    /* charged by instruction (the 68000's times), paid before each call, the fit was 538, 378
     * of it after the calls */
    int16_t bob = (int16_t)rd16(BOB);
    if (!bob) { cpu_charge_insn(12 + 10 + 16); return; }
    uint32_t table = 0x04DB2C;
    uint16_t d0 = (uint16_t)bob;
    uint32_t c = 12 + 8 + 4;                              /* move.w, beq.s, tst.w */
    if (bob < 0) {
        d0 = (uint16_t)-bob;
        table = 0x04DB3E;
        c += 8 + 4 + 8 + 4 + 10;                          /* bpl.s, neg.w, lea, nop, bra.s */
    } else c += 10 + 8 + 4;                               /* bpl.s, lea, nop */
    c += 8;                                               /* cmpi.w */
    if (d0 >= 0x40) { d0 = 0x40; c += 8 + 8; } else c += 10;
    uint16_t level = rom16(table + 2 * (d0 >> 3));
    /* lsr.w, add.w, move.w (d8,a0,d0.w), move.w #, lea abs.l, jmp abs.l, move.w (a4)+, bsr.w */
    cpu_charge_insn(c + 12 + 4 + 14 + 8 + 12 + 12 + 8 + 18);
    /* (loc_03B4C, in TintColours' routine) the list's colours from their copies, tinted */
    uint32_t list = TINT_LIST;
    uint16_t count = rom16(list), r, g, b;
    list += 2;
    TintLevels(level, &r, &g, &b);
    c = 4;                                                /* move.w d7,d0 */
    do {
        uint16_t at = rom16(list);
        list += 2;
        cpu_charge_insn(c + 8 + 12 + 18);                 /* movea.w (a4)+, move.w d16(a0), bsr.w */
        wr16(at, TintColour(rd16((uint16_t)(at + 0x80)), 0xE000, r, g, b));
        c = 8 + (count ? 10 : 14);                        /* move.w d6,(a0), dbf */
    } while (count-- != 0);
    cpu_charge_insn(c + 16);
}

/* $04DB50. Every 4 frames the head's picture the other of its two. */
void BugmaxHeadFlap(void)
{
    if (rd16(v_gameFrames) & 3) return;
    if (rd32(HEAD + 8) != 0x0ECB28) wr32(HEAD + 8, 0x0ECB28);
    else wr32(HEAD + 8, 0x0ECB3A);
}

/* $04C43C. State 0, once the job list ends, every other object cleared, the body at world x
 * $604, y $C8, the head above it (angle $180, radius $50) and the legs below (angle $80, the
 * radii and pictures at $4C5BE), the stage's chunks drawn, plane B placed, ANGLE_TRAIL at $80. */
void BugmaxState00(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    next_state(obj);
    wr8(PLAYER_LAYER, 4);
    ClearObjectsBut(0x300, 0);
    setw(obj, 0x5E, 0);
    setw(obj, 0x5C, 0x604);
    setw(obj, 0x10, (uint16_t)(0x604 - rd16(v_camX)));
    setw(obj, 0x14, 0xC8);
    wr8((uint16_t)(obj + 0x20), 0x40);
    wr32((uint16_t)(obj + 8), 0x0ECB94);
    setw(obj, 0xE, 0x300);
    setw(obj, 0xE, w(obj, 0xE) ^ 0x800);
    setw(obj, 2, 0xCD80);
    setw(obj, 0x26, 0x80);
    wr32((uint16_t)(obj + 0x2C), 0xF808F808);
    wr32((uint16_t)(obj + 0x28), 0xF010F010);
    wr8((uint16_t)(obj + 0x21), 0xD0);
    setw(obj, 0x24, 4);
    setw(obj, 0x50, 0x40);
    wr16(HEAD, 0x10);
    wr32(HEAD + 8, 0x0ECB88);
    wr16(HEAD + 0xE, w(obj, 0xE));
    wr16(HEAD + 2, w(obj, 2));
    wr32(HEAD + 0x28, 0xF010F808);
    wr8(HEAD + 0x21, 0xD0);
    wr8(HEAD + 0x23, 0x80);
    wr8(HEAD + 0x20, (uint8_t)(rd8((uint16_t)(obj + 0x20)) - 4));
    wr16(HEAD + 0x4C, 0x180);
    wr16(HEAD + 0x50, 0x50);
    wr16(HEAD + 0x24, 4);
    wr16(HEAD + 0x10, w(obj, 0x10));
    wr16(HEAD + 0x14, w(obj, 0x14));
    uint32_t a1 = 0x04C5BE;
    for (uint16_t a0 = LEGS; a0 <= LEGS + 4 * 0x60; a0 += 0x60) {
        wr16(a0, 0x10);
        wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
        wr16((uint16_t)(a0 + 2), w(obj, 2));
        wr16((uint16_t)(a0 + 0x24), 4);
        wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
        wr32((uint16_t)(a0 + 0x2C), 0xFE02FE02);
        wr32((uint16_t)(a0 + 0x28), 0xF808F010);
        wr8((uint16_t)(a0 + 0x21), 0xD0);
        wr16((uint16_t)(a0 + 0x26), 0x80);
        wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
        wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
        wr16((uint16_t)(a0 + 0x4C), 0x80);
        wr16((uint16_t)(a0 + 0x50), rom16(a1));
        wr32((uint16_t)(a0 + 8), rom32(a1 + 4));
        a1 += 8;
    }
    BugmaxChunksWhole();
    plane_b_x(obj);
    wr16(v_camBY, (uint16_t)(w(obj, 0x14) + 0x128));
    for (uint16_t a0 = ANGLE_TRAIL; a0 < ANGLE_TRAIL + 0x40; a0 += 2) wr16(a0, 0x80);
}

/* $04C5E6. The stage's chunks with the boss's nest whole (the list at $4C5F2). */
void BugmaxChunksWhole(void)
{
    DrawChunksByColumn(0x04C5F2);
}

/* $04C602. State 2, the world x kept in +$4A, $80 frames. */
void BugmaxState02(uint16_t obj)
{
    setw(obj, 0x4A, w(obj, 0x5C));
    setw(obj, 0x48, 0x80);
    next_state(obj);
}

/* $04C614. State 4, +$48 frames with the world x $60 further every other pair of frames, then
 * back at +$4A for $80 frames. */
void BugmaxState04(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) {
        setw(obj, 0x5C, w(obj, 0x4A));
        setw(obj, 0x48, 0x80);
        next_state(obj);
        return;
    }
    uint16_t x = w(obj, 0x4A);
    if (rd16(v_gameFrames) & 2) x += 0x60;
    setw(obj, 0x5C, x);
}

/* $04C644. State 6, the pieces kept on plane B, after +$48 frames the boss's message. */
void BugmaxState06(uint16_t obj)
{
    BugmaxKeepOn();
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    MessageStart(3);
    next_state(obj);
}

/* $04C65E. State 8, kept on plane B, once the stage timer runs, it can be hit, the flash ends,
 * the camera may go $A0 further left. */
void BugmaxState08(uint16_t obj)
{
    BugmaxKeepOn();
    if (rd16(v_stageTimer)) return;
    wr8((uint16_t)(obj + 0x21), 0xD0);
    wr8(v_flashFlags, 0);
    wr16(BURST, 0);
    addw(v_camMinX, -0xA0);
    next_state(obj);
}

/* $04C682. State $A, the hits and the approach, kept on plane B, at health $6800 three pieces
 * of debris and the nest's first break (the list at $4C6AE). */
void BugmaxState0A(uint16_t obj)
{
    BugmaxHits(obj);
    BugmaxKeepOn();
    if (rd16(v_bossHealth) > 0x6800) return;
    next_state(obj);
    BugmaxDebris(3);
    DrawChunksByColumn(0x04C6AE);
}

/* $04C734. State $C, the same, at health $6000 it stops, curls (phase 2), seven pieces of debris
 * and the nest's second break (the list at $4C768). */
void BugmaxState0C(uint16_t obj)
{
    BugmaxHits(obj);
    BugmaxKeepOn();
    if (rd16(v_bossHealth) > 0x6000) return;
    wr32((uint16_t)(obj + 0x18), 0);
    addw((uint16_t)(obj + 0x5E), 2);
    next_state(obj);
    BugmaxDebris(7);
    DrawChunksByColumn(0x04C768);
}

/* $04C6BE. `count` pieces of debris (the sizes and times at $4C70A) at the pieces the words at
 * $4C6FC name, while free slots last. */
void BugmaxDebris(uint16_t count)
{
    uint16_t d7 = (uint16_t)(count - 1), d6 = 0;
    do {
        uint16_t a0, type;
        if (!FreeSlot28(&a0, &type)) return;
        uint16_t time = rom16(0x04C70A + d6), wd = rom16(0x04C70A + 0xE + d6), ht = rom16(0x04C70A + 0x1C + d6);
        d2_w(ht);
        uint16_t a1 = rom16(0x04C6FC + d6);
        wr16((uint16_t)(a0 + 0x10), rd16((uint16_t)(a1 + 0x10)));
        wr16((uint16_t)(a0 + 0x14), rd16((uint16_t)(a1 + 0x14)));
        DebrisSpawn(a0, time, wd, ht);
        d6 += 2;
    } while (d7-- != 0);
}

/* $04C778. State $E, the body takes the first leg's angle, its world x target $118, the last
 * leg's angle $80, every piece's angle the last leg's. */
void BugmaxState0E(uint16_t obj)
{
    setw(obj, 0x4C, rd16(LEGS + 0x4C));
    setw(obj, 0x4A, 0x118);
    wr16(LEGS + 4 * 0x60 + 0x4C, 0x80);
    BugmaxLegsAlign();
    next_state(obj);
}

/* $04C794. State $10, the head's picture, the last leg's y jittered about +$4A, every 8 frames
 * the pieces' turns spread one more step apart (to -7), then $40 frames. */
void BugmaxState10(uint16_t obj)
{
    BugmaxHeadPicture(HEAD);
    wr16(LEGS + 4 * 0x60 + 0x14, (uint16_t)((rd16(v_random) & 3) - 2 + w(obj, 0x4A)));
    if (rd16(v_gameFrames) & 7) return;
    addw((uint16_t)(obj + 0x48), 1);
    if (w(obj, 0x48) < 8) {
        BugmaxLegsSpread((uint16_t)-w(obj, 0x48));
        return;
    }
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04C7DC. The turns (+$4E) of the seven pieces the words at $4C7F8 name, 0, 2 * step, 4 *
 * step, ... */
void BugmaxLegsSpread(uint16_t step)
{
    uint16_t d6 = 0;
    for (int i = 0; i < 7; i++) {
        uint16_t a0 = rom16(0x04C7F8 + 2 * i);
        wr16((uint16_t)(a0 + 0x4E), d6);
        d6 += (uint16_t)(2 * step);
    }
}

/* $04C806. The last leg's angle given to the six other pieces, the head's turned half a circle
 * back. */
void BugmaxLegsAlign(void)
{
    uint16_t angle = rd16((uint16_t)(rom16(0x04C7F8) + 0x4C));
    for (int i = 1; i < 7; i++) wr16((uint16_t)(rom16(0x04C7F8 + 2 * i) + 0x4C), angle);
    wr16(HEAD + 0x4C, (uint16_t)((rd16(HEAD + 0x4C) - 0x100) & 0x1FF));
}

/* $04C82C. a0's picture by its angle turned, to the nearest $20, looking up ($160-$170), down
 * (above $170) or ahead, drawn in front. */
void BugmaxHeadPicture(uint16_t a0)
{
    uint16_t angle = (uint16_t)((rd16((uint16_t)(a0 + 0x4C)) + rd16((uint16_t)(a0 + 0x4E)) + 0x10) & 0x1E0);
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0xF7FF);
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0xEFFF);
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) | 0x800);
    if (angle < 0x160) wr32((uint16_t)(a0 + 8), 0x0ECB6A);
    else if (angle > 0x170) wr32((uint16_t)(a0 + 8), 0x0ECB88);
    else wr32((uint16_t)(a0 + 8), 0x0ECB7C);
}

/* $04C884. State $12, the head's picture, the last leg's y jittered, the pieces spread by -7 or
 * -8 at random, after +$48 frames, -8 frames of state $14. */
void BugmaxState12(uint16_t obj)
{
    BugmaxHeadPicture(HEAD);
    wr16(LEGS + 4 * 0x60 + 0x14, (uint16_t)((rd16(v_random) & 3) - 2 + w(obj, 0x4A)));
    uint16_t step = (uint16_t)((rd8(v_random) & 1) - 1 + 8);
    BugmaxLegsSpread((uint16_t)-step);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0xFFF8);
    next_state(obj);
}

/* $04C8C4. State $14, the pieces spread by +$48, one less a frame, to -$14. */
void BugmaxState14(uint16_t obj)
{
    BugmaxLegsSpread(w(obj, 0x48));
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48) != 0xFFEC) return;
    next_state(obj);
}

/* $04C8DE. State $16, spread by +$48, one more a frame, at 0 the last leg's speeds set (it
 * launches) with a sound. */
void BugmaxState16(uint16_t obj)
{
    BugmaxLegsSpread(w(obj, 0x48));
    addw((uint16_t)(obj + 0x48), 1);
    if (w(obj, 0x48)) return;
    wr32(LEGS + 4 * 0x60 + 0x1C, 0xFFFA0000);
    wr32(LEGS + 4 * 0x60 + 0x18, 0xFFFD0000);
    next_state(obj);
    QueueSoundUnless2(0xE4);
}

/* $04C90C. The world x from +$4A, $80 further every other frame once the camera is at $410 (not
 * written before, when it would be $80 nearer). */
void BugmaxJitterX(uint16_t obj)
{
    uint16_t x = w(obj, 0x4A);
    if (!(rd16(v_gameFrames) & 1)) {
        setw(obj, 0x5C, x);
        return;
    }
    if (rd16(v_camX) < 0x410) return;
    setw(obj, 0x5C, (uint16_t)(x + 0x80));
}

/* $04C938. The stage's chunks with the nest gone (the list at $4C944). */
void BugmaxChunksGone(void)
{
    DrawChunksByColumn(0x04C944);
}

/* $04C954. State $18, the flying form, the body takes the last leg's speeds (half its y speed),
 * its sprites and boxes, the head's ($ECB28, above), the legs' (the radii, turns and pictures at
 * $4CB06), the eight tail pieces' (type $10, the pictures at $4CB2E, the last one with a box, a
 * palette and in front), the tail's step $20, phase 4, +$4A the world x, the head's angle $180
 * and the first leg's $80, ANGLE_TRAIL at $A0, TRAIL at the body's position. */
void BugmaxState18(uint16_t obj)
{
    next_state(obj);
    wr32((uint16_t)(obj + 0x18), rd32(LEGS + 4 * 0x60 + 0x18));
    wr32((uint16_t)(obj + 0x1C), (uint32_t)((int32_t)rd32(LEGS + 4 * 0x60 + 0x1C) >> 1));
    wr16(FIN_ANGLE, 0x100);
    wr8((uint16_t)(obj + 0x20), 0x40);
    wr32((uint16_t)(obj + 8), 0x0ECB52);
    setw(obj, 0xE, 0x300);
    setw(obj, 2, 0xCD80);
    setw(obj, 0x26, 0x80);
    wr32((uint16_t)(obj + 0x2C), 0xF808F808);
    wr32((uint16_t)(obj + 0x28), 0xF808F808);
    setw(obj, 0x24, 0x14);
    setw(obj, 0x4C, 0);
    setw(obj, 0x4E, 0);
    wr32(HEAD + 8, 0x0ECB28);
    wr16(HEAD + 0xE, w(obj, 0xE));
    wr16(HEAD + 2, w(obj, 2));
    wr16(HEAD + 0x26, 0x80);
    wr32(HEAD + 0x2C, 0xF808F808);
    wr32(HEAD + 0x28, 0xF808F808);
    wr8(HEAD + 0x23, 0x80);
    wr16(HEAD + 0x24, 0x1C);
    wr8(HEAD + 0x20, (uint8_t)(rd8((uint16_t)(obj + 0x20)) - 4));
    wr16(HEAD + 0x4C, 0x180);
    wr16(HEAD + 0x4E, 0);
    wr16(HEAD + 0x50, 0x40);
    uint32_t a1 = 0x04CB06;
    for (uint16_t a0 = LEGS; a0 <= LEGS + 4 * 0x60; a0 += 0x60) {
        wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
        wr16((uint16_t)(a0 + 2), w(obj, 2));
        wr16((uint16_t)(a0 + 0x26), 0x80);
        wr32((uint16_t)(a0 + 0x2C), 0xF808F808);
        wr32((uint16_t)(a0 + 0x28), 0xF808F808);
        wr16((uint16_t)(a0 + 0x24), 2);
        wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
        wr16((uint16_t)(a0 + 0x4C), 0x80);
        wr16((uint16_t)(a0 + 0x50), rom16(a1));
        wr16((uint16_t)(a0 + 0x4E), rom16(a1 + 2));
        wr32((uint16_t)(a0 + 8), rom32(a1 + 4));
        a1 += 8;
    }
    a1 = 0x04CB2E;
    for (uint16_t a0 = TAIL; a0 <= TAIL_END; a0 += 0x60) {
        wr16(a0, 0x10);
        wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
        wr16((uint16_t)(a0 + 2), w(obj, 2));
        wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
        wr32((uint16_t)(a0 + 8), rom32(a1));
        a1 += 4;
    }
    wr32(TAIL_END + 0x2C, 0xFF01FF01);
    wr16(TAIL_END + 0x26, 0x10);
    wr8(TAIL_END + 0x21, 0x40);
    wr16(TAIL_STEP, 0x20);
    addw((uint16_t)(obj + 0x5E), 2);
    setw(obj, 0x4A, w(obj, 0x5C));
    wr16(HEAD + 0x4C, 0x180);
    wr16(LEGS + 0x4C, 0x80);
    for (uint16_t a0 = ANGLE_TRAIL; a0 < ANGLE_TRAIL + 0x40; a0 += 2) wr16(a0, 0xA0);
    uint32_t pos = (uint32_t)(uint16_t)(w(obj, 0x10) + rd16(v_camX)) << 16 | w(obj, 0x14);
    for (uint16_t a0 = TRAIL; a0 < TRAIL + 0x20; a0 += 4) wr32(a0, pos);
}

/* $04CB4E. State $1A, falling faster, the fins' angle $10 more a frame (in $1F0), to $140. */
void BugmaxState1A(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x1800);
    wr16(FIN_ANGLE, (uint16_t)((rd16(FIN_ANGLE) + 0x10) & 0x1F0));
    if (rd16(FIN_ANGLE) != 0x140) return;
    next_state(obj);
}

/* $04CB72. State $1C, falling faster, the x jittered, the fins' angle 8 less a frame (in $1F8),
 * at $180 the nest is gone, the body, head and first three legs can be hit, the head's radius
 * $60, the line effect $10 on plane B's layout $E, the bob's amplitudes $140 and its spin $C,
 * phase 6 (the flight), $10 frames. */
void BugmaxState1C(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x1800);
    BugmaxJitterX(obj);
    wr16(FIN_ANGLE, (uint16_t)((rd16(FIN_ANGLE) - 8) & 0x1F8));
    if (rd16(FIN_ANGLE) != 0x180) return;
    next_state(obj);
    BugmaxChunksGone();
    wr8((uint16_t)(obj + 0x21), 0xD0);
    wr8(HEAD + 0x21, 0xD0);
    wr16(HEAD + 0x50, 0x60);
    for (uint16_t a0 = LEGS; a0 <= LEGS + 2 * 0x60; a0 += 0x60) wr8((uint16_t)(a0 + 0x21), 0xD0);
    setw(obj, 0x48, 0x10);
    wr16(v_hintEffect, 0x10);
    wr16(v_hintState, 0);
    wr8(v_scrollModeB, 2);
    wr16(v_scrollLayout, 0xE);
    wr16(BOB_DOWN, 0x140);
    wr16(BOB_UP, 0x140);
    wr32(BOB_SPIN, 0xC0000);
    addw((uint16_t)(obj + 0x5E), 2);
}

/* $04CBFE. State $1E, after +$48 frames plane B's chunks (the list at $4CC16). */
void BugmaxState1E(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
    DrawChunks(0x04CC16);
}

/* $04CC2A. State $20, once the job list ends, more of them (the list at $4CC40). */
void BugmaxState20(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    next_state(obj);
    DrawChunks(0x04CC40);
}

/* $04CC54. State $22, the flight, the tail's step one less a frame, to $18, then pattern 0. */
void BugmaxState22(uint16_t obj)
{
    BugmaxFlyStep(obj);
    addw(TAIL_STEP, -1);
    BugmaxTailSpread();
    if (rd16(TAIL_STEP) != 0x18) return;
    wr16(PATTERN, 0);
    next_state(obj);
}

/* (loc_4CC8E, in state $24) The next pattern of the list at $4CCBC (16 words, by +$56), run. */
static void pattern_next(uint16_t obj)
{
    setw(obj, 0x54, 0);
    wr16(PATTERN, rom16(0x04CCBC + w(obj, 0x56)));
    BugmaxPattern(obj);
    addw((uint16_t)(obj + 0x56), 2);
    setw(obj, 0x56, w(obj, 0x56) & 0x1E);
}

/* (loc_4CD3A, in BugmaxPatternHatch's routine) The player far right, every fourth time the
 * next pattern, else the bob $140 below and $100 above, the band $E0-$100, state $32. */
static void pattern_far(uint16_t obj)
{
    addw((uint16_t)(obj + 0x54), 1);
    setw(obj, 0x54, w(obj, 0x54) & 3);
    if (!w(obj, 0x54)) {
        pattern_next(obj);
        return;
    }
    wr16(BOB_DOWN, 0x140);
    wr16(BOB_UP, 0x100);
    wr16(BAND_Y, 0xE0);
    wr16(BAND_H, 0x20);
    setw(obj, 4, 0x32);
}

/* $04CC72. State $24, the chase and target cleared, the flight, with the player's world x past
 * $530 the far pattern, else the next pattern. */
void BugmaxState24(uint16_t obj)
{
    wr8(CHASE, 0);
    wr16(TARGET_X, 0);
    BugmaxFlyStep(obj);
    if ((uint16_t)(rd16(v_playerX) + rd16(v_camX)) >= 0x530) {
        pattern_far(obj);
        return;
    }
    pattern_next(obj);
}

/* $04CCAA. The pattern's routine (the table at $4CCB6 by PATTERN). */
void BugmaxPattern(uint16_t obj)
{
    jump(PATTERNS, rd16(PATTERN), obj);
}

/* $04CCDC. Pattern 2, the bob $80, the band $B0-$D0, state $44 (the bombs). */
void BugmaxPatternBombs(uint16_t obj)
{
    wr16(BOB_DOWN, 0x80);
    wr16(BOB_UP, 0x80);
    wr16(BAND_Y, 0xB0);
    wr16(BAND_H, 0x20);
    setw(obj, 4, 0x44);
}

/* $04CCFC. Pattern 4, while no egg hatches, the bob $80 below and $140 above, the band $C0-$E0
 * state $26 (the eggs), else nothing (the code after its branch never runs). */
void BugmaxPatternHatch(uint16_t obj)
{
    if (rd8(HATCHING)) return;
    wr16(BOB_DOWN, 0x80);
    wr16(BOB_UP, 0x140);
    wr16(BAND_Y, 0xC0);
    wr16(BAND_H, 0x20);
    setw(obj, 4, 0x26);
}

/* $04CD68. Pattern 0, while no egg hatches, the bob $140, the band $C0-$140, else by the
 * player's y added to the camera's x (as the code has it) below $530 the bombs' pattern, else
 * the far one. */
void BugmaxPatternHover(uint16_t obj)
{
    if (!rd8(HATCHING)) {
        wr16(BOB_DOWN, 0x140);
        wr16(BOB_UP, 0x140);
        wr16(BAND_Y, 0xC0);
        wr16(BAND_H, 0x80);
        return;
    }
    if ((uint16_t)(rd16(v_playerY) + rd16(v_camX)) < 0x530) BugmaxPatternBombs(obj);
    else pattern_far(obj);
}

/* $04CD9C. State $26, the flight, keep going. */
void BugmaxState26(uint16_t obj)
{
    BugmaxFlyStep(obj);
    set8(CHASE, 1);
    next_state(obj);
}

/* $04CDAC. State $28, the bob's spin one more a frame to $18, then the player chased (not near),
 * $10 eggs, $80 frames each. */
void BugmaxState28(uint16_t obj)
{
    BugmaxFlyStep(obj);
    addw(BOB_SPIN, 1);
    if (rd16(BOB_SPIN) != 0x18) return;
    wr8(CHASE, 0);
    wr16(TARGET_X, 0);
    set8(CHASE, 0);
    clr8(NEAR, 0);
    setw(obj, 0x4A, 0x10);
    setw(obj, 0x48, 0x80);
    next_state(obj);
}

/* $04CDE2. State $2A, the flight and the chase, after +$48 frames, or once near the target, the
 * next state. */
void BugmaxState2A(uint16_t obj)
{
    cpu_charge_insn(18);
    uint32_t a0 = BugmaxFlyStep(obj);
    cpu_charge_insn(18);
    BugmaxChaseX(a0, obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        int near = bit8(NEAR, 0);
        clr8(NEAR, 0);
        if (!near) {
            cpu_charge_insn(16 + 8 + 20 + 10 + 16);
            return;
        }
        cpu_charge_insn(16 + 8 + 20 + 8 + 16 + 16);
    } else {
        cpu_charge_insn(16 + 10 + 16 + 16);
    }
    next_state(obj);
}

/* $04CDFE. State $2C, the flight and the chase, an egg in a free slot, then $10 frames. */
void BugmaxState2C(uint16_t obj)
{
    uint32_t a0 = BugmaxFlyStep(obj);
    BugmaxChaseX(a0, obj);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    BugmaxSpawnEgg(slot, obj);
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04CE1E. State $2E, the flight and the chase, an egg hatching ends the eggs, else after +$48
 * frames another egg (state $2C), +$4A times. */
void BugmaxState2E(uint16_t obj)
{
    uint32_t a0 = BugmaxFlyStep(obj);
    BugmaxChaseX(a0, obj);
    if (rd8(HATCHING)) {
        next_state(obj);
        return;
    }
    uint16_t dx, dy;
    uint32_t one;
    PlayerDistance(obj, &dx, &dy, &one);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    addw((uint16_t)(obj + 0x4A), -1);
    if (!w(obj, 0x4A)) {
        next_state(obj);
        return;
    }
    addw((uint16_t)(obj + 4), -2);
}

/* $04CE4A. State $30, the bob's spin one less a frame to $C, then state $24. */
void BugmaxState30(uint16_t obj)
{
    BugmaxFlyStep(obj);
    addw(BOB_SPIN, -1);
    if (rd16(BOB_SPIN) != 0xC) return;
    setw(obj, 4, 0x24);
}

/* $04CE62. State $32, the target $80 left of the player's world x, chased for $80 frames. */
void BugmaxState32(uint16_t obj)
{
    BugmaxFlyStep(obj);
    wr8(CHASE, 0);
    clr8(NEAR, 0);
    set8(CHASE, 0);
    wr16(TARGET_X, (uint16_t)(rd16(v_camX) + rd16(v_playerX) - 0x80));
    setw(obj, 0x48, 0x80);
    next_state(obj);
}

/* $04CE92. State $34, the flight and the chase, once near, or after +$48 frames, keep going. */
void BugmaxState34(uint16_t obj)
{
    uint32_t a0 = BugmaxFlyStep(obj);
    BugmaxChaseX(a0, obj);
    int near = bit8(NEAR, 0);
    clr8(NEAR, 0);
    if (!near) {
        addw((uint16_t)(obj + 0x48), -1);
        if (w(obj, 0x48)) return;
    }
    wr8(CHASE, 0);
    set8(CHASE, 1);
    next_state(obj);
}

/* $04CEB8. State $36, $60 frames, the tail aimed. */
void BugmaxState36(uint16_t obj)
{
    BugmaxFlyStep(obj);
    setw(obj, 0x48, 0x60);
    wr8(TAIL_AIMED, 1);
    next_state(obj);
}

/* $04CECE. State $38, the tail's step from the words at $4CF20 by +$48 (two less a frame), at
 * the end the tail aimed at the player (an angle of $40-$1C0, never looking up), its end armed,
 * a sound. */
void BugmaxState38(uint16_t obj)
{
    BugmaxFlyStep(obj);
    wr16(TAIL_STEP, rom16(0x04CF20 + w(obj, 0x48)));
    BugmaxTailSpread();
    addw((uint16_t)(obj + 0x48), -2);
    if (!((int16_t)w(obj, 0x48) < 0)) return;
    uint32_t d1 = 0, a0 = 0;
    uint16_t angle = AngleToPlayer(obj, &d1, &a0);
    if (angle >= 0x100) {
        if (angle <= 0x1C0) angle = 0x1C0;
    } else if (angle >= 0x40) {
        angle = 0x40;
    }
    d2_w(angle);
    wr16(TAIL_AIM, angle);
    BugmaxTailArm();
    next_state(obj);
    QueueSoundUnless2(0xE2);
}

/* $04CF80. State $3A, the grab checked, the tail's step one less a frame to 0, then 8 frames. */
void BugmaxState3A(uint16_t obj)
{
    BugmaxFlyStep(obj);
    BugmaxGrab();
    addw(TAIL_STEP, -1);
    BugmaxTailSpread();
    if (rd16(TAIL_STEP)) return;
    setw(obj, 0x48, 8);
    next_state(obj);
}

/* $04CFA2. State $3C, the grab checked, +$48 frames. */
void BugmaxState3C(uint16_t obj)
{
    BugmaxFlyStep(obj);
    BugmaxGrab();
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
}

/* $04CFB6. State $3E, the tail's end disarmed past -$10, its step one less a frame to -$20. */
void BugmaxState3E(uint16_t obj)
{
    BugmaxFlyStep(obj);
    BugmaxGrabEnd();
    addw(TAIL_STEP, -1);
    BugmaxTailSpread();
    if (rd16(TAIL_STEP) != 0xFFE0) return;
    next_state(obj);
}

/* $04CFD4. State $40, the tail's step $20. */
void BugmaxState40(uint16_t obj)
{
    BugmaxFlyStep(obj);
    wr16(TAIL_STEP, 0x20);
    next_state(obj);
}

/* $04CFE4. State $42, the tail's step one less a frame to $18, then the tail free, state $24. */
void BugmaxState42(uint16_t obj)
{
    BugmaxFlyStep(obj);
    addw(TAIL_STEP, -1);
    BugmaxTailSpread();
    if (rd16(TAIL_STEP) != 0x18) return;
    wr8(TAIL_AIMED, 0);
    wr16(TAIL_AIM, 0);
    setw(obj, 4, 0x24);
}

/* $04D04C. The tail pieces' radius $40 less twice the step's size, their turns 0, then 2 steps
 * more each for three, 3 for three, 4 for two. */
void BugmaxTailSpread(void)
{
    int16_t twice = (int16_t)(rd16(TAIL_STEP) * 2);
    if (twice < 0) twice = (int16_t)-twice;
    wr16(TAIL_RADIUS, (uint16_t)(0x40 - twice));
    uint16_t step = rd16(TAIL_STEP), d6 = 0, a0 = TAIL;
    for (int i = 0; i < 3; i++) {
        wr16((uint16_t)(a0 + 0x4E), d6);
        d6 += (uint16_t)(2 * step);
        a0 += 0x60;
    }
    for (int i = 0; i < 3; i++) {
        wr16((uint16_t)(a0 + 0x4E), d6);
        d6 += (uint16_t)(3 * step);
        a0 += 0x60;
    }
    for (int i = 0; i < 2; i++) {
        wr16((uint16_t)(a0 + 0x4E), d6);
        d6 += (uint16_t)(4 * step);
        a0 += 0x60;
    }
}

/* $04D0AE. State $44, keep going. */
void BugmaxState44(uint16_t obj)
{
    BugmaxFlyStep(obj);
    set8(CHASE, 1);
    next_state(obj);
}

/* $04D0BE. State $46, the bob's spin one more a frame, to $20. */
void BugmaxState46(uint16_t obj)
{
    BugmaxFlyStep(obj);
    addw(BOB_SPIN, 1);
    if (rd16(BOB_SPIN) != 0x20) return;
    next_state(obj);
}

/* $04D0D4. State $48, $80 frames chasing the player, a target $D0 beside the player only with
 * no egg hatching and the pattern word's high byte 2 (never, by the camera at $3C0 or $460, or
 * the pad's left or right). */
void BugmaxState48(uint16_t obj)
{
    BugmaxFlyStep(obj);
    next_state(obj);
    setw(obj, 0x48, 0x80);
    wr8(CHASE, 0);
    clr8(NEAR, 0);
    set8(CHASE, 0);
    int right = 0, left = 0;
    if (!rd8(HATCHING) && rd8(PATTERN) == 2) {
        if (rd16(v_camX) == 0x3C0) right = 1;
        else if (rd16(v_camX) == 0x460) left = 1;
        else if (bit8(v_padHeld, 2)) right = 1;
        else if (bit8(v_padHeld, 3)) left = 1;
    }
    if (right) wr16(TARGET_X, (uint16_t)(rd16(v_camX) + rd16(v_playerX) + 0xD0));
    else if (left) wr16(TARGET_X, (uint16_t)(rd16(v_camX) + rd16(v_playerX) - 0xD0));
    else wr16(TARGET_X, 0);
}

/* $04D14E. State $4A, the flight and the chase, within $20 of the player, or near the target,
 * or after +$48 frames, 8 frames, keep going. */
void BugmaxState4A(uint16_t obj)
{
    uint32_t a0 = BugmaxFlyStep(obj);
    BugmaxChaseX(a0, obj);
    uint16_t dx, dy;
    uint32_t one;
    if (PlayerDistance(obj, &dx, &dy, &one) >= 0x20) {
        int near = bit8(NEAR, 0);
        clr8(NEAR, 0);
        if (!near) {
            addw((uint16_t)(obj + 0x48), -1);
            if (w(obj, 0x48)) return;
        }
    }
    setw(obj, 0x48, 8);
    wr8(CHASE, 0);
    set8(CHASE, 1);
    next_state(obj);
}

/* $04D186. State $4C, after +$48 frames, 8 bombs. */
void BugmaxState4C(uint16_t obj)
{
    BugmaxFlyStep(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x4C, 8);
    next_state(obj);
}

/* $04D19C. State $4E, the flight, the height kept, a bomb in a free slot, then 8 frames. */
void BugmaxState4E(uint16_t obj)
{
    BugmaxFlyStep(obj);
    BugmaxChaseY(obj);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    BugmaxSpawnBomb(slot, obj);
    setw(obj, 0x48, 8);
    next_state(obj);
}

/* $04D1BC. State $50, the flight and the chase, after +$48 frames another bomb (state $4E),
 * +$4C times. */
void BugmaxState50(uint16_t obj)
{
    uint32_t a0 = BugmaxFlyStep(obj);
    BugmaxChaseX(a0, obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    addw((uint16_t)(obj + 0x4C), -1);
    if (!w(obj, 0x4C)) {
        next_state(obj);
        return;
    }
    addw((uint16_t)(obj + 4), -2);
}

/* $04D1DC. State $52, the bob's spin one less a frame, to $C. */
void BugmaxState52(uint16_t obj)
{
    BugmaxFlyStep(obj);
    addw(BOB_SPIN, -1);
    if (rd16(BOB_SPIN) != 0xC) return;
    next_state(obj);
}

/* $04D1F2. State $54, back to state $24. */
void BugmaxState54(uint16_t obj)
{
    BugmaxFlyStep(obj);
    setw(obj, 4, 0x24);
}

/* $04D1FE. State $56 (the death), the flight until the bob is 0-$20, then it cannot be hit,
 * stops, $20 frames. */
void BugmaxState56(uint16_t obj)
{
    BugmaxFlyStep(obj);
    if ((int16_t)rd16(BOB) < 0) return;
    if ((int16_t)rd16(BOB) > 0x20) return;
    wr8((uint16_t)(obj + 0x21), 0);
    wr32((uint16_t)(obj + 0x18), 0);
    wr32((uint16_t)(obj + 0x1C), 0);
    setw(obj, 0x48, 0x20);
    next_state(obj);
}

/* $04D228. State $58, unless an egg hatches, +$48 frames (two a frame) with the palette tinted
 * by the words at $4D252, then $10 frames. */
void BugmaxState58(uint16_t obj)
{
    if (!rd8(HATCHING)) {
        addw((uint16_t)(obj + 0x48), -2);
        if (!((int16_t)w(obj, 0x48) < 0)) {
            TintColours(rom16(0x04D252 + (w(obj, 0x48) & 0x1E)), 0x3F, 0xE000, v_palette);
            return;
        }
    }
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04D27E. State $5A, after +$48 frames the fourteen pieces from the head become wrecks (type
 * $344) behind, rising by 2 with a random drift of -2 to 1, the eight tail pieces again, without
 * sparks, the body rises by 6. */
void BugmaxState5A(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    for (uint16_t a0 = HEAD; a0 <= TAIL_END; a0 += 0x60) {
        wr16(a0, 0x344);
        wr16((uint16_t)(a0 + 2), 0xCF80);
        wr8((uint16_t)(a0 + 0x21), 0);
        wr16((uint16_t)(a0 + 0x1C), 0xFFFE);
        Random();
        wr16((uint16_t)(a0 + 0x18), (uint16_t)((rd8(v_random) & 3) - 2));
    }
    for (uint16_t a0 = TAIL; a0 <= TAIL_END; a0 += 0x60) {
        wr16(a0, 0x344);
        wr16((uint16_t)(a0 + 0x5C), 1);
        wr8((uint16_t)(a0 + 0x21), 0);
        wr16((uint16_t)(a0 + 0x1C), 0xFFFE);
        Random();
        wr16((uint16_t)(a0 + 0x18), (uint16_t)((rd8(v_random) & 3) - 2));
    }
    setw(obj, 0x1C, 0xFFFA);
    next_state(obj);
}

/* $04D304. State $5C, above y $80 the wreck's sparks (with d7 the state, $5C), else the body at
 * world x $530, behind, still, the bob's spin 2 and amplitudes $40, $80 frames, a spark in front
 * of it. */
void BugmaxState5C(uint16_t obj)
{
    if ((int16_t)w(obj, 0x14) > 0x80) {
        wreck_sparks(obj, 0x5C);
        return;
    }
    setw(obj, 0x10, (uint16_t)(0x530 - rd16(v_camX)));
    setw(obj, 2, w(obj, 2) & 0x7FFF);
    wr32((uint16_t)(obj + 0x1C), 0);
    wr16(BOB_SPIN, 2);
    wr16(BOB_DOWN, 0x40);
    wr16(BOB_UP, 0x40);
    setw(obj, 0x48, 0x80);
    next_state(obj);
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    Spark88(a0);
    wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
    wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0x7FFF);
    wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8((uint16_t)(a0 + 0x20)) + 4));
    wr32((uint16_t)(a0 + 8), 0x0E953C);
}

/* $04D374. State $5E, +$48 frames. */
void BugmaxState5E(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
}

/* $04D380. State $60, falling faster to a y speed of $8000, then the stage timer $5C. */
void BugmaxState60(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x800);
    if (rd32((uint16_t)(obj + 0x1C)) < 0x8000) return;
    wr16(v_stageTimer, 0x5C);
    next_state(obj);
}

/* $04D39E. State $62, the bob, the x speed a sixteenth of it, at y $170 the sound queue's
 * countdown and the slot freed (type 0, $1000 in +2). */
void BugmaxState62(uint16_t obj)
{
    BugmaxBob();
    wr32((uint16_t)(obj + 0x18), (uint32_t)((int32_t)rd32(BOB) >> 4));
    if ((int16_t)w(obj, 0x14) < 0x170) return;
    wr8(v_soundCountdown, 1);
    wr16(obj, 0);
    setw(obj, 2, 0x1000);
}

/* $04D85E. The tail's end armed, it harms, its box $FC04FC04, its hits cleared. */
void BugmaxTailArm(void)
{
    wr8(TAIL_END + 0x21, 2);
    wr32(TAIL_END + 0x2C, 0xFC04FC04);
    wr8(TAIL_END + 0x22, 0);
}

/* $04D876. The tail's end grabbing the player, struck (bit 1 of +$22) it starts the grab (bit 1
 * of the grab flags, +$5C 2), while the grab flag holds, the player held $2BC frames (bits 0
 * and 2) at the end's position, when it drops, +$5C cleared. */
void BugmaxGrab(void)
{
    uint16_t a0 = TAIL_END;
    if (!rd16((uint16_t)(a0 + 0x5C))) {
        int struck = bit8((uint16_t)(a0 + 0x22), 1);
        clr8((uint16_t)(a0 + 0x22), 1);
        if (!struck) return;
        set8(GRAB_FLAGS, 1);
        wr16((uint16_t)(a0 + 0x5C), 2);
    }
    int holding = bit8(GRAB_FLAGS, 1);
    clr8(GRAB_FLAGS, 1);
    if (!holding) {
        wr16((uint16_t)(a0 + 0x5C), 0);
        return;
    }
    wr16(GRAB_TIME, 0x2BC);
    set8(GRAB_FLAGS, 0);
    set8(GRAB_FLAGS, 2);
    wr16(GRAB_X, rd16((uint16_t)(a0 + 0x10)));
    wr16(GRAB_Y, rd16((uint16_t)(a0 + 0x14)));
}

/* $04D8C2. The grab while the tail's step is above -$10, past it the end harmless. */
void BugmaxGrabEnd(void)
{
    if ((int16_t)rd16(TAIL_STEP) > -0x10) {
        BugmaxGrab();
        return;
    }
    wr8(TAIL_END + 0x21, 0);
}

/* $04D8D4. The hits on the body and the seven pieces from the head, then the body's x speed
 * toward plane B's middle ($168 - plane B's x), by $4000 a frame (twice while it moves the
 * other way), then, as the code has it, set to -$28000 unless above it. */
void BugmaxHits(uint16_t obj)
{
    BugmaxHit(obj);
    for (uint16_t a5 = HEAD; a5 <= HEAD + 6 * 0x60; a5 += 0x60) BugmaxHit(a5);
    int16_t dx = (int16_t)(0x168 - rd16(v_camBX) - w(obj, 0x10));
    if (!dx) return;
    uint16_t at = (uint16_t)(obj + 0x18);
    if (dx >= 0) {
        addl(at, 0x4000);
        if (bit8(at, 7)) addl(at, 0x4000);
    } else {
        addl(at, 0xFFFFC000);
        if (!bit8(at, 7)) addl(at, 0xFFFFC000);
    }
    if ((int32_t)rd32(at) > (int32_t)0xFFFD8000) return;
    wr32(at, 0xFFFD8000);
}

/* $04D8FA. A piece struck (bit 6 of +$22), plane B shakes, the body's x speed $4000 against...
 * as the code has it, toward $20000 the way it moves (clamped from the near side), a pod (type
 * $338, from $CF80) at the body's x and the piece's y, behind it, one time in 8 (in 4 above the
 * easiest difficulty) a pod that can be shot (+$5F), with its own picture, rising at $40000
 * and drifting left 1-4, else a wreck-like pod (the pictures at $4DA1A) drifting 0-3 left,
 * -4 to 3 down. */
void BugmaxHit(uint16_t obj)
{
    int struck = bit8((uint16_t)(obj + 0x22), 6);
    clr8((uint16_t)(obj + 0x22), 6);
    if (!struck) return;
    wr16(v_shakeLevelB, 4);
    if (bit8(BOSS + 0x18, 7)) {
        addl(BOSS + 0x18, 0xFFFFC000);
        if (!((int32_t)rd32(BOSS + 0x18) < (int32_t)0xFFFE0000)) wr32(BOSS + 0x18, 0xFFFE0000);
    } else {
        addl(BOSS + 0x18, 0x4000);
        if (!((int32_t)rd32(BOSS + 0x18) < 0x20000)) wr32(BOSS + 0x18, 0x20000);
    }
    uint16_t a0 = 0xCF80, type;
    if (!FreeSlot20(&a0, &type)) return;
    wr16(a0, 0x338);
    wr16((uint16_t)(a0 + 0x10), rd16(BOSS + 0x10));
    wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
    wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8((uint16_t)(obj + 0x20)) - 8));
    Random();
    uint8_t r = rd8(v_random);
    int shootable;
    if (!rd16(v_difficulty)) shootable = !(r & 7);
    else shootable = !(r & 3);
    if (shootable) {
        wr8((uint16_t)(a0 + 0x5F), 1);
        wr16((uint16_t)(a0 + 2), 0x8F80);
        wr16((uint16_t)(a0 + 0xE), 0x44F1);
        wr16((uint16_t)(a0 + 8), 0);
        wr16((uint16_t)(a0 + 0xA), 0xFCFC);
        wr8((uint16_t)(a0 + 0x21), 0x40);
        wr32((uint16_t)(a0 + 0x2C), 0xFE02FE02);
        wr16((uint16_t)(a0 + 0x26), 0x14);
        wr16((uint16_t)(a0 + 0x24), 2);
        wr32((uint16_t)(a0 + 0x1C), 0xFFFC0000);
        wr16((uint16_t)(a0 + 0x18), (uint16_t)-(uint16_t)((rd8(0xFF09) & 3) + 1));
        return;
    }
    wr16((uint16_t)(a0 + 2), 0xCF80);
    wr32((uint16_t)(a0 + 8), rom32(0x04DA1A + ((rd8(0xFF09) & 1) << 2)));
    wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
    wr16((uint16_t)(a0 + 0x18), (uint16_t)-(uint16_t)(rd8(0xFF09) & 3));
    wr16((uint16_t)(a0 + 0x1C), (uint16_t)((rd8(0xFF0A) & 7) - 4));
}

/* $04DA8C. The body and the seven pieces from the head kept on plane B, each within the margins
 * at $4DAD2 of its middle ($168 - plane B's x), as the 68k compares them (unsigned). */
void BugmaxKeepOn(void)
{
    uint16_t mid = (uint16_t)(0x168 - rd16(v_camBX));
    d2_w(mid);
    uint32_t a2 = 0x04DAD2;
    for (uint16_t a0 = BOSS; a0 <= BOSS + 7 * 0x60; a0 += 0x60) {
        uint16_t lo = (uint16_t)(mid - rom16(a2)), hi = (uint16_t)(mid + rom16(a2 + 2));
        uint16_t x = rd16((uint16_t)(a0 + 0x10));
        if (lo >= x) wr16((uint16_t)(a0 + 0x10), lo);
        else if (hi <= x) wr16((uint16_t)(a0 + 0x10), hi);
        a2 += 4;
    }
}

/* $04DBA4. The flight's step, the bob, the chase in x (with the sine table the bob leaves in
 * a0), the height, a0 for the states that chase again. */
uint32_t BugmaxFlyStep(uint16_t obj)
{
    uint32_t a0 = BugmaxBob();
    BugmaxChaseX(a0, obj);
    BugmaxChaseY(obj);
    return a0;
}

/* $04DBB0. The bob, its angle turned by its spin, the sine's other axis times the amplitude
 * (upward when negative, else downward), a0 the sine table. */
uint32_t BugmaxBob(void)
{
    addl(BOB_ANGLE, rd32(BOB_SPIN));
    int16_t s = sine((int16_t)((rd16(BOB_ANGLE) & 0x1FE) - 0x80));
    int32_t bob;
    if (s < 0) bob = (int32_t)s * (int16_t)rd16(BOB_UP);
    else bob = (int32_t)s * (int16_t)rd16(BOB_DOWN);
    wr32(BOB, (uint32_t)bob);
    return SINE;
}

/* $04DBDE. The chase in x, the speed's step a quarter of the size of the word after the one at
 * a0 (the sine table) by the frame, or $2000 when the body's world x is out of $440-$5E0
 * ($480-$620 with the camera at $410), which also turns it, else when chasing (bit 0 of CHASE)
 * or every $80 frames the target's (or the player's) side, NEAR set within $10 of it, when
 * keeping going (bit 1) $1000 the way it moves (stopped, nothing), the speed stepped and kept
 * within $20000 either way. */
void BugmaxChaseX(uint32_t a0, uint16_t obj)
{
    uint16_t d0 = rd16(v_gameFrames) & 0x1FE;
    int32_t d6 = (int16_t)bus_rd16(a0 + d0 + 2);
    if (d6 < 0) d6 = -d6;
    d6 >>= 2;
    int16_t wx = (int16_t)w(obj, 0x58);
    int far_right, far_left;
    if (rd16(v_camX) >= 0x410) {
        far_right = wx > 0x620;
        far_left = wx < 0x480;
    } else {
        far_right = wx > 0x5E0;
        far_left = wx < 0x440;
    }
    if (far_right) {
        d6 = 0x2000;
        wr8(FACING_LEFT, 1);
    } else if (far_left) {
        d6 = 0x2000;
        wr8(FACING_LEFT, 0);
    } else {
        int aim = bit8(CHASE, 0);
        if (!aim) {
            if (bit8(CHASE, 1)) {
                uint32_t speed = rd32((uint16_t)(obj + 0x18));
                if (!speed) return;
                d6 = 0x1000;
                wr8(FACING_LEFT, bit8((uint16_t)(obj + 0x18), 7) ? 0 : 1);
            } else if (!(rd16(v_gameFrames) & 0x7F)) {
                aim = 1;
            }
        }
        if (aim) {
            int16_t x = (int16_t)rd16(TARGET_X);
            if (x) x = (int16_t)(x - rd16(v_camX));
            else x = (int16_t)rd16(v_playerX);
            int16_t dx = (int16_t)(x - w(obj, 0x10));
            int16_t size = dx < 0 ? (int16_t)-dx : dx;
            if ((uint16_t)size < 0x10) set8(NEAR, 0);
            if (!dx) return;
            wr8(FACING_LEFT, dx < 0 ? 1 : 0);
        }
    }
    uint16_t at = (uint16_t)(obj + 0x18);
    if (!rd8(FACING_LEFT)) addl(at, (uint32_t)d6);
    else addl(at, (uint32_t)-d6);
    if (!((int32_t)rd32(at) < 0x20000)) {
        wr32(at, 0x20000);
        return;
    }
    if ((int32_t)rd32(at) > (int32_t)0xFFFE0000) return;
    wr32(at, 0xFFFE0000);
}

/* $04DCDC. The height, above the band the y speed $1000 more, below it $1000 less, within it,
 * $2000 up or down by the bob's angle (down in its first half from $80), kept within $20000. */
void BugmaxChaseY(uint16_t obj)
{
    uint16_t at = (uint16_t)(obj + 0x1C);
    int16_t top = (int16_t)rd16(BAND_Y), y = (int16_t)w(obj, 0x14);
    if (y < top) {
        addl(at, 0x1000);
    } else if (y > (int16_t)(top + rd16(BAND_H))) {
        addl(at, (uint32_t)-0x1000);
    } else {
        uint16_t angle = (uint16_t)((rd16(BOB_ANGLE) - 0x80) & 0x1FF);
        if (angle >= 0x100) addl(at, 0x2000);
        else addl(at, (uint32_t)-0x2000);
    }
    if (!((int32_t)rd32(at) < 0x20000)) {
        wr32(at, 0x20000);
        return;
    }
    if ((int32_t)rd32(at) > (int32_t)0xFFFE0000) return;
    wr32(at, 0xFFFE0000);
}
