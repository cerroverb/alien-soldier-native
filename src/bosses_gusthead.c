/* Gusthead, its arm's segments (type $1BC) and the debris it throws or the wind carries. */
#include "game.h"

#define GUSTHEAD        0xC620u     /* the boss's object (the first stage slot) */
#define JOINT_ANGLE     0x9400u     /* words, the first segment's three bends, as GustheadSegment reads them */
#define JOINT_BEND2     0x9404u
#define JOINT_BEND3     0x9408u
#define JOINT_TURN1     0x940Cu     /* longs, the three joints' speeds (16.16) */
#define JOINT_TURN2     0x9410u
#define JOINT_TURN3     0x9414u
#define WIND            0x9428u     /* long, the wind's speed (bit 31, blowing left) */
#define MAPPING_COUNTS  0x9502u     /* words, the segments drawn with each mapping, this frame */
#define ARENA_SPEED     0xA960u     /* long, the arena's scroll, added to loose segments' x */
#define SEGMENT_MAPS    0x04054Au   /* the segments' mappings, by their bucket */
#define DEBRIS_MAPS     0x040318u   /* the debris' mappings, four */
#define LOOSE_STATES    0x04012Cu
#define EDGE_STATES     0x040364u

/* $040070. Type $1BC, one of the arm's segments, shown when the boss is, while it is attached
 * (bit 7 of the boss's +$4A clear), its three bends come from the joints' words (the first
 * segment, +$4A clear, the angle plus twice its own +$4B) or are twice the oldest of the segment
 * before it (+$57, +$5B, +$5F), then halved go to the head of its four-byte records (+$54, +$58,
 * +$5C), its mapping by its bucket. Loose, it drifts with the arena, the state's routine (the
 * table at $4012C). */
void GustheadSegment(uint16_t obj)
{
    if (bit8(GUSTHEAD + 0x4A, 7)) {
        wr32(obj + 0x10, rd32(obj + 0x10) + rd32(ARENA_SPEED));
        BossStateRel(obj, LOOSE_STATES);
        return;
    }
    uint16_t d1 = 0, d2 = 0, d3 = 0;
    uint16_t shown = rd16(GUSTHEAD + 2) & 0x8000;
    wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
    wr16(obj + 2, rd16(obj + 2) | shown);
    if (!rd8(obj + 0x4A)) {
        d1 = (uint16_t)((rd8(obj + 0x4B) * 2 + rd16(JOINT_ANGLE)) & 0x1FF);
        wr16(obj + 0x4E, d1);
        d1 = (uint16_t)((int16_t)d1 >> 1);
        d2 = rd16(JOINT_BEND2);
        wr16(obj + 0x50, d2);
        d2 = (uint16_t)((int16_t)d2 >> 1);
        d3 = rd16(JOINT_BEND3);
        wr16(obj + 0x52, d3);
        d3 = (uint16_t)((int16_t)d3 >> 1);
    } else {
        uint16_t prev = (uint16_t)(obj - 0x60);
        d1 = rd8(prev + 0x57);
        wr16(obj + 0x4E, d1);
        d2 = rd8(prev + 0x5B);
        wr16(obj + 0x50, d2);
        d3 = rd8(prev + 0x5F);
        wr16(obj + 0x52, d3);
        wr16(obj + 0x4E, rd16(obj + 0x4E) + d1);
        wr16(obj + 0x50, rd16(obj + 0x50) + d2);
        wr16(obj + 0x52, rd16(obj + 0x52) + d3);
    }
    uint8_t b1 = (uint8_t)d1, b2 = (uint8_t)d2, b3 = (uint8_t)d3;
    for (int k = 0; k < 4; k++) {
        uint8_t old;
        old = rd8(obj + 0x54 + k); wr8(obj + 0x54 + k, b1); b1 = old;
        old = rd8(obj + 0x58 + k); wr8(obj + 0x58 + k, b2); b2 = old;
        old = rd8(obj + 0x5C + k); wr8(obj + 0x5C + k, b3); b3 = old;
    }
    SegmentMapping(obj);
}

/* $040132. A loose segment's state 0, drawn behind (bit 8 of +2), flung along its angle (+$4E),
 * x at 4 times the sine, y at 8 times, upward. */
void SegmentLoose(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 2, rd16(obj + 2) | 0x100);
    uint16_t a = rd16(obj + 0x4E) & 0x1FE;
    int32_t vx = (int16_t)rom16(BOSS_SINES + a);
    int32_t vy = (int16_t)rom16(BOSS_SINES - 0x80 + a);
    wr32(obj + 0x18, (uint32_t)vx << 2);
    uint32_t y = (uint32_t)vy << 3;
    if ((int32_t)y >= 0) y = (uint32_t)-y;
    wr32(obj + 0x1C, y);
}

/* $04016A. State 2, falling (gravity $1000), from y $150 it stops and lies there (sub_2A79C,
 * the mapping $1A0E96, the attribute word $4000). */
void SegmentLooseFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x1000);
    if ((int16_t)rd16(obj + 0x14) < 0x150) return;
    wr32(obj + 0x1C, 0);
    wr32(obj + 0x18, 0);
    sub_2A79C(obj);
    wr32(obj + 8, 0x1A0E96);
    wr16(obj + 0xE, 0x4000);
}

/* $04019A. While the wind blows, every 8 frames a piece of debris (type $1E4) comes in from the
 * side it blows from (x $1C4 or $7C) at y $70-$16F, at twice the wind's speed, rising $1000,
 * sound $D1 every 64 frames. */
void DebrisWindSpawn(void)
{
    if (!rd32(WIND)) return;
    if (rd16(v_gameFrames) & 7) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    if (!(rd16(v_gameFrames) & 0x3F)) QueueSoundUnless2(0xD1);
    wr16(slot, 0x1E4);
    wr32(slot + 8, 0xE91FA);
    wr16(slot + 0xE, 0x480);
    wr16(slot + 2, 0xCC40);
    wr8(slot + 0x20, 0x7C);
    wr16(slot + 0x48, 0x100);
    wr16(slot + 0x14, (uint16_t)((rd16(v_random) & 0xFF) - 0x80 + 0xF0));
    wr32(slot + 0x18, rd32(WIND) + rd32(WIND));
    wr32(slot + 0x1C, 0xFFFFF000);
    wr16(slot + 0x10, bit8(WIND, 7) ? 0x1C4 : 0x7C);
}

/* the debris' bounds, x $60-$1E0, y $60-$180 (unsigned) */
static int debris_out(uint16_t obj)
{
    return rd16(obj + 0x10) < 0x60 || rd16(obj + 0x10) > 0x1E0
        || rd16(obj + 0x14) < 0x60 || rd16(obj + 0x14) > 0x180;
}

/* $04022E. Type $1E4, wind-blown debris, freed after +$48 frames or out of bounds. In the wind
 * it gains the wind's speed every other frame and falls by $400, else by $2000. */
void DebrisWind(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) < 0 || debris_out(obj)) {
        set8(obj + 2, 4);
        return;
    }
    uint32_t wind = rd32(WIND);
    if (wind) {
        wr8(obj + 0x4A, (uint8_t)(rd8(obj + 0x4A) + 1));
        if (bit8(obj + 0x4A, 0)) wr32(obj + 0x18, rd32(obj + 0x18) + wind);
        wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x400);
    } else {
        wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x2000);
    }
    wr32(obj + 0x14, rd32(obj + 0x14) + rd32(obj + 0x1C));
}

/* $04028E. Every 32 frames while v_scriptEndSpeed is set, a piece of debris (type $1E8) at y
 * $F0 on the side it moves from (x $78, or $1C8 when it is negative). */
void DebrisEdgeSpawn(void)
{
    if (rd16(v_gameFrames) & 0x1F) return;
    if (!rd32(v_scriptEndSpeed)) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x1E8);
    wr16(slot + 2, 0xED00);
    DebrisMapping(slot);
    wr8(slot + 0x21, 0xC0);
    wr32(slot + 0x2C, 0xFE02FE02);
    wr32(slot + 0x28, 0xF808F808);
    wr16(slot + 0x24, 2);
    wr16(slot + 0x26, 8);
    wr8(slot + 0x20, 0x10);
    wr16(slot + 0x14, 0xF0);
    wr16(slot + 0x10, (int32_t)rd32(v_scriptEndSpeed) < 0 ? 0x1C8 : 0x78);
}

/* $0402F8. One of four mappings by the random number, flipped (attribute word $8000). */
void DebrisMapping(uint16_t slot)
{
    Random();
    uint16_t i = (uint16_t)((rd8(v_random) & 3) * 4);
    wr32(slot + 8, rom32(DEBRIS_MAPS + i));
    wr16(slot + 0xE, 0x8000);
}

/* loc_4076E. Debris broken, it stops, a piece (sub_2A79E, mapping $E95DC) at its place if a slot
 * is free, then sub_2BCFE. */
static void debris_break(uint16_t obj)
{
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
    uint16_t slot, type;
    if (FreeSlot28(&slot, &type)) {
        sub_2A79E(slot);
        wr32(slot + 8, 0xE95DC);
        wr16(slot + 0x10, rd16(obj + 0x10));
        wr16(slot + 0x14, rd16(obj + 0x14));
    }
    sub_2BCFE(obj);
}

/* debris hit, broken when its health (+$24) is spent or the hit carried bit 4, else it stops
 * as a piece (mapping $E95DC, sub_2A79C). 0, not hit. */
static int debris_hit(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x24) < 0) {
        debris_break(obj);
        return 1;
    }
    if (!bit8(obj + 0x22, 7)) return 0;
    clr8(obj + 0x22, 7);
    if (bit8(obj + 0x22, 4)) {
        clr8(obj + 0x22, 4);
        debris_break(obj);
        return 1;
    }
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
    wr32(obj + 8, 0xE95DC);
    sub_2A79C(obj);
    return 1;
}

/* loc_404F2. On the floor (y $150 on), it lies there (the mapping $1A0E96, sub_2A79C, the
 * attribute word $C000) and bounces up at 2.5. */
static void debris_floor(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x14) < 0x150) return;
    wr32(obj + 8, 0x1A0E96);
    sub_2A79C(obj);
    wr16(obj + 0xE, 0xC000);
    wr32(obj + 0x1C, 0xFFFD8000);
    wr16(obj + 0x18, 0);
}

/* $040328. Type $1E8, debris thrown in from the side, when not hit, the state's routine (the
 * table at $40364). */
void DebrisEdge(uint16_t obj)
{
    if (debris_hit(obj)) return;
    BossStateRel(obj, EDGE_STATES);
}

/* $04036A. State 0, x speed 4 times v_scriptEndSpeed (8 times on the easiest), a random lift
 * of -$800 to $7FF a frame (+$4C). */
void DebrisEdgeStart(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    uint32_t vx = rd32(v_scriptEndSpeed);
    vx += vx;
    vx += vx;
    if (!rd16(v_difficulty)) vx += vx;
    wr32(obj + 0x18, vx);
    wr32(obj + 0x4C, (uint32_t)(int32_t)(int16_t)((rd16(v_random) & 0xFFF) - 0x800));
}

/* $040396. State 2, freed out of bounds, its lift added to its y speed, falling, it may land. */
void DebrisEdgeFly(uint16_t obj)
{
    DebrisFlip(obj);
    if (debris_out(obj)) {
        set8(obj + 2, 4);
        return;
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x4C));
    if (!bit8(obj + 0x1C, 7)) debris_floor(obj);
}

/* $0403D8. The sprite flipped vertically (bit 12 of +$E) while it falls. */
void DebrisFlip(uint16_t obj)
{
    if (!bit8(obj + 0x1C, 7)) wr16(obj + 0xE, rd16(obj + 0xE) | 0x1000);
    else wr16(obj + 0xE, rd16(obj + 0xE) & 0xEFFF);
}

/* $0403F0. Four pieces of debris (type $214) from the object, $10 lower, thrown up at 6 and
 * sideways by 16 times the sines at $120, $160, $1A0, $1E0. */
void DebrisBurstSpawn(uint16_t obj)
{
    uint16_t angle = 0x120;
    for (int k = 0; k < 4; k++) {
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) return;
        int32_t vx = (int16_t)rom16(BOSS_SINES + angle);
        wr32(slot + 0x18, (uint32_t)vx << 4);
        wr32(slot + 0x1C, 0xFFFA0000);
        wr16(slot, 0x214);
        wr16(slot + 2, 0xED40);
        wr32(slot + 0x10, rd32(obj + 0x10));
        wr32(slot + 0x14, rd32(obj + 0x14));
        wr16(slot + 0x14, rd16(slot + 0x14) + 0x10);
        DebrisMapping(slot);
        wr8(slot + 0x20, 0x10);
        wr8(slot + 0x21, 0xC0);
        wr32(slot + 0x2C, 0xFE02FE02);
        wr32(slot + 0x28, 0xF808F808);
        wr16(slot + 0x24, 2);
        wr16(slot + 0x26, 0x10);
        angle += 0x40;
    }
}

/* $04046C. Type $214, thrown debris, falling ($2000), freed out of bounds, it may land. */
void DebrisBurst(uint16_t obj)
{
    if (debris_hit(obj)) return;
    DebrisFlip(obj);
    if (debris_out(obj)) {
        set8(obj + 2, 4);
        return;
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x2000);
    if (!bit8(obj + 0x1C, 7)) debris_floor(obj);
}

/* $04051C. A segment's mapping by its sprite bucket (+$20), its animation reset, that mapping's
 * count (MAPPING_COUNTS) up one. */
void SegmentMapping(uint16_t obj)
{
    uint16_t i = (uint16_t)((((rd8(obj + 0x20) + 2) & 0x7F) - 0x20) & 0x3C);
    wr32(obj + 8, rom32(SEGMENT_MAPS + i));
    wr16(obj + 0xC, 0);
    i >>= 1;
    wr16(MAPPING_COUNTS + i, rd16(MAPPING_COUNTS + i) + 1);
}

/* $04058A. v_scriptEndSpeed, the first joint's turn ($940C), else the third's ($9414), a 16th
 * of it (a 32nd on the easiest). */
void GustheadDrift(void)
{
    uint32_t v = rd32(JOINT_TURN1);
    if (v || (v = rd32(JOINT_TURN3)) != 0)
        v = (uint32_t)((int32_t)v >> (rd16(v_difficulty) ? 4 : 5));
    wr32(v_scriptEndSpeed, v);
}

/* $0405A8. The three joints turn by their speeds (16.16, each angle kept to $1FF). */
void GustheadJointsTurn(void)
{
    if (rd32(JOINT_TURN1)) {
        wr32(JOINT_ANGLE, rd32(JOINT_ANGLE) + rd32(JOINT_TURN1));
        wr16(JOINT_ANGLE, rd16(JOINT_ANGLE) & 0x1FF);
    }
    if (rd32(JOINT_TURN2)) {
        wr32(JOINT_BEND2, rd32(JOINT_BEND2) + rd32(JOINT_TURN2));
        wr16(JOINT_BEND2, rd16(JOINT_BEND2) & 0x1FF);
    }
    if (rd32(JOINT_TURN3)) {
        wr32(JOINT_BEND3, rd32(JOINT_BEND3) + rd32(JOINT_TURN3));
        wr16(JOINT_BEND3, rd16(JOINT_BEND3) & 0x1FF);
    }
}

/* swap, add.w, add.w, a product's high word times 4, as a word */
static int16_t high4(int32_t p)
{
    return (int16_t)(uint16_t)(((uint32_t)p >> 16) << 2);
}

/* $04065A. The arms, four of four segments each from the boss (the slots after it), each one at
 * its distance (+$48) from the one before along its three angles (+$4E, +$50, +$52), its sprite
 * bucket the one before's plus its depth (-$3F to $3F). The slot at +$660 is placed at the
 * boss's +($1A, -6). */
void GustheadArms(uint16_t obj)
{
    wr32(obj + 0x670, rd32(obj + 0x10));
    wr32(obj + 0x674, rd32(obj + 0x14));
    wr16(obj + 0x670, rd16(obj + 0x670) + 0x1A);
    wr16(obj + 0x674, rd16(obj + 0x674) + 0xFFFA);
    wr16(obj + 0x5C, 4);
    uint16_t seg = (uint16_t)(obj + 0x60);
    do {
        uint16_t prev = obj;
        for (int k = 0; k < 4; k++) {
            int16_t dist = (int16_t)rd16(seg + 0x48);
            uint16_t a = rd16(seg + 0x4E) & 0x1FE;
            uint16_t b = rd16(seg + 0x50) & 0x1FE;
            uint16_t c = rd16(seg + 0x52) & 0x1FE;
            int16_t sa = (int16_t)rom16(BOSS_SINES + a), ca = (int16_t)rom16(BOSS_SINES - 0x80 + a);
            int16_t sb = (int16_t)rom16(BOSS_SINES + b), cb = (int16_t)rom16(BOSS_SINES - 0x80 + b);
            int16_t sc = (int16_t)rom16(BOSS_SINES + c), cc = (int16_t)rom16(BOSS_SINES - 0x80 + c);

            int16_t depth = high4(high4(ca * dist) * sb);
            depth >>= 2;
            if (depth >= 0x3F) depth = 0x3F;
            else if (depth <= -0x3F) depth = -0x3F;
            wr8(seg + 0x20, (uint8_t)(depth + rd8(prev + 0x20)));

            uint32_t x = (uint32_t)(sa * sc) << 2;
            x -= (uint32_t)(high4(ca * cb) * cc) << 2;
            x = (uint32_t)((int16_t)(x >> 16) * dist) << 2;
            wr32(seg + 0x10, x + rd32(prev + 0x10));

            uint32_t y = (uint32_t)(sa * cc) << 2;
            y += (uint32_t)(high4(ca * cb) * sc) << 2;
            y = (uint32_t)((int16_t)(y >> 16) * dist) << 2;
            wr32(seg + 0x14, y + rd32(prev + 0x14));

            prev = seg;
            seg += 0x60;
        }
        wr16(obj + 0x5C, rd16(obj + 0x5C) - 1);
    } while (rd16(obj + 0x5C));
}
