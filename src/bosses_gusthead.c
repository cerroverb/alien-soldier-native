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
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (d2 & 0xFF00) | b2;   /* clr.w d2, then d2.w, then its low byte */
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
    reg_d2 = y;
}

/* $04016A. State 2, falling (gravity $1000), from y $150 it stops and lies there (sub_2A79C,
 * the mapping $1A0E96, the attribute word $4000). */
void SegmentLooseFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x1000);
    if ((int16_t)rd16(obj + 0x14) < 0x150) return;
    wr32(obj + 0x1C, 0);
    wr32(obj + 0x18, 0);
    Spark88Self(obj);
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
        Spark88(slot);
        wr32(slot + 8, 0xE95DC);
        wr16(slot + 0x10, rd16(obj + 0x10));
        wr16(slot + 0x14, rd16(obj + 0x14));
    }
    DropHealthHere(obj);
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
    Spark88Self(obj);
    return 1;
}

/* loc_404F2. On the floor (y $150 on), it lies there (the mapping $1A0E96, sub_2A79C, the
 * attribute word $C000) and bounces up at 2.5. */
static void debris_floor(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x14) < 0x150) return;
    wr32(obj + 8, 0x1A0E96);
    Spark88Self(obj);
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
    /* charged by instruction (the 68000's times), move.l twice, addi.w twice, move.w, movea.w,
     * lea, a round's move.w, movea.w, lea, subq.w, bne.w, a segment's 546 of moves, masks,
     * swaps, adds and leas, its ten muls.w by their sources, the clamp's branches and dbf, rts */
    cpu_charge_insn(64 + 40 + 16 + 4 + 8 + 16);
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
            uint32_t t = 546 + (k == 3 ? 14 : 10) + muls_cycles((uint16_t)dist) * 3 + muls_cycles((uint16_t)sb)
                + 2 * muls_cycles((uint16_t)sa) + 2 * muls_cycles((uint16_t)ca) + muls_cycles((uint16_t)cc)
                + muls_cycles((uint16_t)sc);
            depth >>= 2;
            if (depth >= 0x3F) { depth = 0x3F; t += 26; }
            else if (depth <= -0x3F) { depth = -0x3F; t += 10 + 8 + 8 + 8; }
            else t += 10 + 8 + 10;
            cpu_charge_insn(t);
            wr8(seg + 0x20, (uint8_t)(depth + rd8(prev + 0x20)));

            uint32_t x = (uint32_t)(sa * sc) << 2;
            x -= (uint32_t)(high4(ca * cb) * cc) << 2;
            x = (uint32_t)((int16_t)(x >> 16) * dist) << 2;
            wr32(seg + 0x10, x + rd32(prev + 0x10));

            uint32_t y = (uint32_t)(sa * cc) << 2;
            y += (uint32_t)(high4(ca * cb) * sc) << 2;
            reg_d2 = (uint32_t)(high4(ca * cb) * sc) << 2;   /* that product, the last in d2 */
            y = (uint32_t)((int16_t)(y >> 16) * dist) << 2;
            wr32(seg + 0x14, y + rd32(prev + 0x14));

            prev = seg;
            seg += 0x60;
        }
        wr16(obj + 0x5C, rd16(obj + 0x5C) - 1);
        cpu_charge_insn(8 + 4 + 12 + 16 + (rd16(obj + 0x5C) ? 10 : 12));
    } while (rd16(obj + 0x5C));
}

/* ---- the boss (type $1B0), its first states and its movement ---- */

#define JOINT_SWING     0x9418u     /* long, added to the first joint's turn (GustheadSwingIn, Out) */
#define SWING_STEP      0x941Cu     /* long, added to the second joint's turn, which swings */

/* $03F2B8. State 0, once no job runs, every object cleared but the boss. */
void GustheadClear(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    ClearObjectsBut(0x1B0, 0);
}

/* $03F2D0. State 2, the joints at rest, the player's bucket 4, the boss at ($120, $F0), its box
 * and kind, its four arms of four segments (type $1BC, 4 rounds of $40 apart, the first of
 * each at $A8 from the one before, the others $98), and a slot of type $10 after them. */
void GustheadStart(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    for (uint16_t a = JOINT_ANGLE; a < 0x9424; a += 4) wr32(a, 0);
    wr16(0x9424, 0);
    wr8(PLAYER_OBJ + 0x20, 4);
    wr16(obj + 0x10, 0x120);
    wr16(obj + 0x14, 0xF0);
    wr8(obj + 0x20, 0x40);
    wr16(obj + 2, 0x4C00);
    wr8(obj + 0x21, 0x10);
    wr8(obj + 0x23, 0x88);
    wr32(obj + 0x2C, 0xF808F808);
    wr32(obj + 0x28, 0xF010F010);
    wr16(obj + 0x24, 0x16);
    wr16(obj + 0x26, 0x50);
    wr16(obj + 0xE, 0x300);
    wr32(obj + 8, 0xEBFF8);
    uint16_t seg = (uint16_t)(obj + 0x60);
    uint8_t turn = 0;
    for (int arm = 0; arm < 4; arm++) {
        uint8_t n = 0;
        for (int k = 0; k < 4; k++) {
            wr16(seg, 0x1BC);
            wr16(seg + 2, 0x4C00);
            wr16(seg + 0xE, 0xB00);
            wr32(seg + 8, 0xEC022);
            wr16(seg + 0x48, n ? 0x18 : 0x28);
            wr16(seg + 0x48, rd16(seg + 0x48) + 0x80);
            wr8(seg + 0x4B, turn);
            wr8(seg + 0x4A, n);
            seg += 0x60;
            n++;
        }
        turn += 0x40;
    }
    wr16(seg, 0x10);
    wr16(seg + 2, 0x6100);
    wr32(seg + 8, 0xE9680);
    wr16(seg + 0xE, 0x480);
}

/* $03F3C8. State 4, $20 frames. */
void GustheadAppear(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x20);
}

/* $03F3D4. State 6, blinking every 4 frames for $20 frames. */
void GustheadBlinkSlow(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 3)) wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x20);
}

/* $03F3F6. State 8, every other frame for $20, then the joints at $40, $80, $180 turning $10 a
 * frame, the boss bobbing ($2000), $40 frames. */
void GustheadBlinkFast(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 1)) wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x40);
    wr16(JOINT_TURN1, 0x10);
    wr16(JOINT_ANGLE, 0x40);
    wr16(JOINT_BEND2, 0x80);
    wr16(JOINT_BEND3, 0x180);
    wr32(obj + 0x1C, 0xFFFF0000);
    wr32(obj + 0x4C, 0x2000);
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadBob(obj);
}

/* $03F44C. State $A, the segments draw in by 2 a frame, blinking, for $40 frames. */
void GustheadArmsIn(uint16_t obj)
{
    uint16_t seg = (uint16_t)(obj + 0x60);
    for (int k = 0; k < 16; k++) {
        wr16(seg + 0x48, rd16(seg + 0x48) - 2);
        seg += 0x60;
    }
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadBob(obj);
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03F48A. State $C, blinking while the first joint slows to a stop, then shown, harmful, and
 * the message 3. */
void GustheadSlow(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadBob(obj);
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) - 0x2000);
    if (rd32(JOINT_TURN1)) return;
    wr16(obj + 2, rd16(obj + 2) | 0x8000);
    wr8(obj + 0x21, 0x50);
    wr16(obj + 4, rd16(obj + 4) + 2);
    MessageStart(3);
}

/* $03F4C2. State $E, until v_stageTimer runs out, then behind (bit 8 of +2), the camera's least
 * x $A0 less. */
void GustheadReady(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadBob(obj);
    if (rd16(v_stageTimer)) return;
    wr8(v_flashFlags, 0);
    wr16(obj + 2, rd16(obj + 2) | 0x100);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0xA0));
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03F564. The wind attack's start, bobbing, the joints' turns stopped, their angles to a
 * multiple of 8, y toward $F0, then GustheadWindDown. */
void GustheadWindStart(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x1C, 0xFFFF0000);
    wr32(obj + 0x4C, 0x2000);
    wr32(JOINT_TURN1, 0);
    wr32(JOINT_TURN2, 0);
    wr32(JOINT_TURN3, 0);
    wr32(JOINT_ANGLE, rd32(JOINT_ANGLE) & 0x1F80000);
    wr32(JOINT_BEND2, rd32(JOINT_BEND2) & 0x1F80000);
    wr32(JOINT_BEND3, rd32(JOINT_BEND3) & 0x1F80000);
    wr16(obj + 0x52, 0xF0);
    GustheadWindDown(obj);
}

/* $03F5A2. The second joint down 8 a frame to 0, then it swings (-2, $1000 a frame), the first
 * joint's swing toward the player's side. */
void GustheadWindDown(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadFollow(obj);
    wr16(JOINT_BEND2, (uint16_t)(rd16(JOINT_BEND2) - 8));
    wr16(JOINT_BEND2, rd16(JOINT_BEND2) & 0x1F8);
    if (rd16(JOINT_BEND2)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(JOINT_TURN2, 0xFFFE0000);
    wr32(SWING_STEP, 0x1000);
    wr32(JOINT_SWING, rd16(PLAYER_OBJ + 0x10) >= 0x120 ? 0x1000 : 0xFFFFF000);
}

/* $03F5EE. The first joint's turn grows by the swing to $C or -$C, then 4 rounds. */
void GustheadSwingIn(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadSwing();
    GustheadFollow(obj);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) + rd32(JOINT_SWING));
    if (rd32(JOINT_TURN1) != 0xC0000 && rd32(JOINT_TURN1) != 0xFFF40000) return;
    wr16(obj + 0x48, 4);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03F62C. Out of the player's way, within $10 of the player's x it stays, else it makes for
 * x $E0 (the player right of $120) or $160, half a pixel a frame (+$50), then GustheadMoveY. */
void GustheadFollow(uint16_t obj)
{
    uint16_t d = (uint16_t)(rd16(obj + 0x10) - rd16(PLAYER_OBJ + 0x10));
    if ((int16_t)d < 0) d = (uint16_t)-d;
    if (d <= 0x10) wr16(obj + 0x50, 0);
    else wr16(obj + 0x50, rd16(PLAYER_OBJ + 0x10) >= 0x120 ? 0xE0 : 0x160);
    if (rd16(obj + 0x50)) {
        uint16_t dx = (uint16_t)(rd16(obj + 0x50) - rd16(obj + 0x10));
        if (!dx) wr16(obj + 0x50, 0);
        else if ((int16_t)dx >= 0) wr32(obj + 0x10, rd32(obj + 0x10) + 0x8000);
        else wr32(obj + 0x10, rd32(obj + 0x10) - 0x8000);
    }
    GustheadMoveY(obj);
}

/* $03F686. Toward the y +$52 a pixel a frame (0, none), then GustheadBob. */
void GustheadMoveY(uint16_t obj)
{
    if (rd16(obj + 0x52)) {
        uint16_t dy = (uint16_t)(rd16(obj + 0x52) - rd16(obj + 0x14));
        if (!dy) wr16(obj + 0x52, 0);
        else if ((int16_t)dy >= 0) wr16(obj + 0x14, rd16(obj + 0x14) + 1);
        else wr16(obj + 0x14, rd16(obj + 0x14) - 1);
    }
    GustheadBob(obj);
}

/* $03F6AE. The bob, +$4C added to the y speed, turned round when the speed reaches 1 either
 * way. */
void GustheadBob(uint16_t obj)
{
    if (!rd32(obj + 0x4C)) return;
    wr32(obj + 0x1C, rd32(obj + 0x1C) + rd32(obj + 0x4C));
    uint32_t v = rd32(obj + 0x1C);
    if ((int32_t)v < 0) v = (uint32_t)-v;
    if (v == 0x10000) wr32(obj + 0x4C, (uint32_t)-rd32(obj + 0x4C));
}

/* $03F6D2. The second joint's swing, its turn grows by SWING_STEP, turned round at 2 either
 * way. */
void GustheadSwing(void)
{
    wr32(JOINT_TURN2, rd32(JOINT_TURN2) + rd32(SWING_STEP));
    uint32_t v = rd32(JOINT_TURN2);
    if ((int32_t)v < 0) v = (uint32_t)-v;
    if (v == 0x20000) wr32(SWING_STEP, (uint32_t)-rd32(SWING_STEP));
}

/* $03F6F0. Swinging with the wind's and the edge's debris until the second joint is at 0. */
void GustheadSwingEdge(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadSwing();
    GustheadFollow(obj);
    DebrisEdgeSpawn();
    if (rd16(JOINT_BEND2)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03F718. Then, while the second joint is off 0, back to the state before for +$48 rounds. */
void GustheadSwingCount(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadSwing();
    GustheadFollow(obj);
    if (!rd16(JOINT_BEND2)) return;
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (!rd16(obj + 0x48)) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) - 2);
}

/* $03F748. The first joint's turn shrinks by the swing to 0, the swing turned round at random. */
void GustheadSwingOut(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadSwing();
    GustheadFollow(obj);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) - rd32(JOINT_SWING));
    if (rd32(JOINT_TURN1)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    if (rd8(v_random) & 1) wr32(JOINT_SWING, (uint32_t)-rd32(JOINT_SWING));
}

/* $03F77E. Then state $10 (the next attack's choice). */
void GustheadWindEnd(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadFollow(obj);
    wr16(obj + 4, 0x10);
}

/* ---- the boss's frame and its attacks ---- */

#define ARENA_MOVING    0xA968u     /* word, the arena scrolls (ARENA_SPEED added to the boss's x) */
#define TINT_STEP       0x9424u     /* word, the defeat's tint, by 2 */
#define TINT_HOLD       0x9426u     /* word, frames the tint is held */
#define BOSS_STATES     0x03F24Cu   /* the boss's state table */
#define BOSS_MAPS       0x03F198u   /* its two mappings, by +$58 */
#define SWEEP_BENDS     0x03F8B4u   /* the third joint's goals, by +$56 */
#define DEFEAT_MAPS     0x03FFC4u   /* the defeat's sparks' mappings, eight */

/* $03F1A0. Type $1B0, Gusthead, the boss of stage 10. */
void Gusthead(uint16_t obj)
{
    GustheadFrame(obj);
}

/* $03F1A4. Past state 0, the mapping swapped every 8 frames, the arena's scroll added to x while
 * it moves, the wind from the fly-in's end speed (before state $50) or half the arena's scroll
 * the other way, beaten (health 0, no flash under way) it flashes, lets its arms go, stops the
 * timer and goes to state $5C, the default flash, +$5C its x on the map. Then its state. */
void GustheadFrame(uint16_t obj)
{
    /* charged by instruction (the 68000's times), tst.w, beq.w, move.w, andi.w, bne.s and the
     * mapping's swap, tst.w, beq.s and add.l, cmpi.w, bcc.s and the wind, the three checks and
     * the defeat, jsr, move.w, add.w, move.w, then the jump (44) */
    uint32_t c = 12;
    if (rd16(obj + 4)) {
        c += 12 + 12 + 8;
        if (!(rd16(v_gameFrames) & 7)) {
            wr16(obj + 0x58, (uint16_t)((rd16(obj + 0x58) + 4) & 4));
            wr32(obj + 8, rom32(BOSS_MAPS + rd16(obj + 0x58)));
            wr16(obj + 0xC, 0);
            c += 8 + 16 + 20 + 12 + 8 + 30 + 16;
        } else c += 10;
        c += 12;
        if (rd16(ARENA_MOVING)) { wr32(obj + 0x10, rd32(obj + 0x10) + rd32(ARENA_SPEED)); c += 8 + 16 + 24; }
        else c += 10;
        c += 16;
        if (rd16(obj + 4) < 0x50) { wr32(WIND, rd32(v_scriptEndSpeed)); c += 8 + 28 + 10; }
        else { wr32(WIND, (uint32_t)-((int32_t)rd32(ARENA_SPEED) >> 1)); c += 10 + 16 + 10 + 6 + 16; }
        c += 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else {
            c += 8 + 16;
            if (bit8(v_flashFlags, 1)) c += 10;
            else {
                c += 8 + 12;
                if (rd16(v_bossHealth)) c += 10;
                else {
                    wr8(v_flashFlags, 2);
                    set8(obj + 0x4A, 7);
                    wr32(v_scriptEndSpeed, 0);
                    wr16(obj + 4, 0x5C);
                    set8(v_timerStop, 0);
                    c += 8 + 16 + 20 + 20 + 16 + 20;
                }
            }
        }
        cpu_charge_insn(c + 20);
        c = 0;
        FlashColoursDefault();
        wr16(obj + 0x5C, rd16(obj + 0x10) + rd16(v_camX));
        c += 12 + 12 + 12;
    } else c += 10;
    cpu_charge_insn(c + 44);
    BossStateRel(obj, BOSS_STATES);
}

/* $03F4EA. State $10, the next attack, at random (+$5A, 1 the wind, state $12, 3 the sweep,
 * $20, 2 the dive, $2A), or under $3200 health the retreat (bit 6 of +$4A, the arena moving
 * from a stop, state $40). */
void GustheadChoose(uint16_t obj)
{
    if (rd16(v_bossHealth) < 0x3200) {
        set8(obj + 0x4A, 6);
        wr16(ARENA_MOVING, 1);
        wr32(ARENA_SPEED, 0);
        wr16(obj + 4, 0x40);
        GustheadRetreatStart(obj);
        return;
    }
    uint16_t pick = rd16(v_random) & 3;
    if (pick == 1) {
        wr16(obj + 0x5A, 3);
        wr16(obj + 4, 0x20);
        GustheadSweepStart(obj);
    } else if (pick == 2) {
        wr16(obj + 0x5A, 2);
        wr16(obj + 4, 0x2A);
        GustheadDiveStart(obj);
    } else {
        wr16(obj + 0x5A, 1);
        wr16(obj + 4, 0x12);
        GustheadWindStart(obj);
    }
}

/* $03F79A. State $20, rising, bobbing, no wind, the joints' angles kept to their turn's
 * remainder, turning $80000. */
void GustheadSweepStart(uint16_t obj)
{
    wr32(obj + 0x1C, 0xFFFF0000);
    wr32(obj + 0x4C, 0x2000);
    wr32(v_scriptEndSpeed, 0);
    wr32(JOINT_ANGLE, rd32(JOINT_ANGLE) & 0x01F80000);
    wr32(JOINT_BEND2, rd32(JOINT_BEND2) & 0x01F80000);
    wr32(JOINT_BEND3, rd32(JOINT_BEND3) & 0x01F80000);
    wr32(JOINT_TURN1, 0x80000);
    wr32(JOINT_TURN2, 0x80000);
    wr32(JOINT_TURN3, 0x80000);
    wr16(obj + 4, rd16(obj + 4) + 2);
    GustheadSweepTurn(obj);
}

/* $03F7E2. State $22, each joint stops at its angle ($40, 0, $180), all three stopped, the
 * boss stops bobbing, the joints turn 0, $100000, $40000 and the first goal is taken. */
void GustheadSweepTurn(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    if (rd16(JOINT_ANGLE) == 0x40) wr32(JOINT_TURN1, 0);
    if (rd16(JOINT_BEND2) == 0) wr32(JOINT_TURN2, 0);
    if (rd16(JOINT_BEND3) != 0x180) return;
    wr32(JOINT_TURN3, 0);
    if (rd32(JOINT_TURN2)) return;
    if (rd32(JOINT_TURN1)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x1C, 0);
    wr32(obj + 0x4C, 0);
    wr32(JOINT_TURN1, 0);
    wr32(JOINT_TURN2, 0x100000);
    wr32(JOINT_TURN3, 0x40000);
    wr16(obj + 0x56, 0);
    GustheadSweepGoal(obj);
}

/* $03F854. State $24, moving along the third joint's angle (both parts, bits 0-1 of +$4B), at
 * its angle $100 below y $120 the slam's debris and sparks, at the goal (+$54) the third joint
 * turns back and the next goal is taken. */
void GustheadSweep(uint16_t obj)
{
    wr8(obj + 0x4B, rd8(obj + 0x4B) | 3);
    GustheadSweepSpeed(obj);
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    if (rd16(JOINT_BEND3) == 0x100 && (int16_t)rd16(obj + 0x14) >= 0x120) {
        DebrisBurstSpawn(obj);
        GustheadSlamSparks(obj);
    }
    if (rd16(obj + 0x54) != rd16(JOINT_BEND3)) return;
    wr32(JOINT_TURN3, (uint32_t)-(int32_t)rd32(JOINT_TURN3));
    GustheadSweepGoal(obj);
}

/* $03F898. The next goal of the third joint from the four at $3F8B4 (+$56), after the fourth
 * the next state. */
void GustheadSweepGoal(uint16_t obj)
{
    wr16(obj + 0x54, rom16(SWEEP_BENDS + rd16(obj + 0x56)));
    wr16(obj + 0x56, rd16(obj + 0x56) + 2);
    if (rd16(obj + 0x56) <= 6) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03F8BC. Four sparks (type $10, Spark88) at the boss, $10 below, flung $20 apart from angle
 * $150, x at 8 times the sine, y at 16, sound $4C. */
void GustheadSlamSparks(uint16_t obj)
{
    uint16_t slot, type, a = 0x150;
    for (int k = 0; k < 4; k++) {
        if (!FreeSlot28(&slot, &type)) return;
        wr16(slot, 0x10);
        Spark88(slot);
        wr16(slot + 0x10, rd16(obj + 0x10));
        wr16(slot + 0x14, rd16(obj + 0x14));
        wr16(slot + 0x14, rd16(slot + 0x14) + 0x10);
        wr32(slot + 8, 0x1A0E96);
        wr16(slot + 0xE, 0x4000);
        wr8(slot + 0x20, rd8(obj + 0x20));
        wr8(slot + 0x20, (uint8_t)(rd8(slot + 0x20) - 4));
        wr32(slot + 0x18, (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES + a) << 3));
        wr32(slot + 0x1C, (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES - 0x80 + a) << 4));
        a += 0x20;
    }
    QueueSoundUnless2(0x4C);
}

/* $03F93E. The speed from the third joint's angle, x twice its sine when bit 0 of +$4B, y 16
 * times its cosine when bit 1. */
void GustheadSweepSpeed(uint16_t obj)
{
    uint16_t a = rd16(JOINT_BEND3) & 0x1FE;
    uint32_t vx = 0, vy = 0;
    if (bit8(obj + 0x4B, 0)) vx = (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES + a) * 2);
    if (bit8(obj + 0x4B, 1)) vy = (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES - 0x80 + a) << 4);
    wr32(obj + 0x18, vx);
    wr32(obj + 0x1C, vy);
    reg_d2 = vy;
}

/* $03F97A. State $26, from y $F0 down, the boss put at y $F0 falling $10000 with the bob
 * -$2000, the joints' angles kept to their remainders, turning 8 (the word). */
void GustheadSweepEnd(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    if (rd16(obj + 0x14) < 0xF0) return;
    wr32(obj + 0x14, 0xF00000);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0x10000);
    wr32(obj + 0x4C, 0xFFFFE000);
    wr32(JOINT_ANGLE, rd32(JOINT_ANGLE) & 0x01F80000);
    wr32(JOINT_BEND2, rd32(JOINT_BEND2) & 0x01F80000);
    wr32(JOINT_BEND3, rd32(JOINT_BEND3) & 0x01F80000);
    wr16(JOINT_TURN1, 8);
    wr16(JOINT_TURN2, 8);
    wr16(JOINT_TURN3, 8);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03F9DE. State $28, each joint stops at its angle ($40, $80, $180, the third's turn's word
 * cleared), all three stopped, state $10. */
void GustheadSweepRest(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    if (rd16(JOINT_ANGLE) == 0x40) wr32(JOINT_TURN1, 0);
    if (rd16(JOINT_BEND2) == 0x80) wr32(JOINT_TURN2, 0);
    if (rd16(JOINT_BEND3) != 0x180) return;
    wr16(JOINT_TURN3, 0);
    if (rd32(JOINT_TURN1)) return;
    if (rd32(JOINT_TURN2)) return;
    wr16(obj + 4, 0x10);
}

/* $03FA2A. State $2A, rising, bobbing, not to be hit (+$21 0). */
void GustheadDiveStart(uint16_t obj)
{
    wr32(obj + 0x1C, 0xFFFF0000);
    wr32(obj + 0x4C, 0x2000);
    wr8(obj + 0x21, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    GustheadDiveSpin(obj);
}

/* $03FA42. State $2C, blinking, the first joint's turn up by $2000 to $100000, then $20 frames
 * and the warning. */
void GustheadDiveSpin(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) + 0x2000);
    if (rd32(JOINT_TURN1) != 0x100000) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x20);
    GustheadDiveWarn(obj);
}

/* $03FA7C. Not on the easiest setting, a warning marker (sub_30670, kind 2) at the slot at
 * +$660's place, facing the player (right of the boss, side 0 there, left, side $10, $34 to
 * the left). */
void GustheadDiveWarn(uint16_t obj)
{
    if (!rd16(v_difficulty)) return;
    uint16_t y = rd16(obj + 0x674);
    if ((int16_t)(rd16(obj + 0x10) - rd16(v_playerX)) < 0)
        SpawnCluster(obj, 2, 0, rd16(obj + 0x670), y);
    else
        SpawnCluster(obj, 2, 0x10, (uint16_t)(rd16(obj + 0x670) - 0x34), y);
}

/* $03FAB2. State $2E, blinking every 4 frames for +$48 frames, then off the screen (y $200) for
 * $20. */
void GustheadDiveBlink(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    if (!(rd16(v_gameFrames) & 3)) wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x48, 0x20);
    wr16(obj + 0x14, 0x200);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FAEE. State $30, after +$48 frames, back at y $F0, x at random about the map's $1190. */
void GustheadDiveOff(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    uint16_t x = (uint16_t)(0x1190 + ((rd16(v_random) & 0xFF) - 0x80) - rd16(v_camX));
    wr16(obj + 0x10, x);
    wr16(obj + 0x14, 0xF0);
}

/* $03FB2E. State $32, blinking every 4 frames, the first joint's turn down by $2000 to $80000,
 * then $20 frames. */
void GustheadDiveSlow(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    if (!(rd16(v_gameFrames) & 3)) wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) - 0x2000);
    if (rd32(JOINT_TURN1) != 0x80000) return;
    wr16(obj + 0x48, 0x20);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FB70. State $34, blinking every frame for +$48 frames, then shown, $20 frames. */
void GustheadDiveShow(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 2, rd16(obj + 2) | 0x8000);
    wr16(obj + 0x48, 0x20);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FBA2. State $36, after +$48 frames, to be hit again (+$21 $50), state $10. */
void GustheadDiveEnd(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr8(obj + 0x21, 0x50);
    wr16(obj + 4, 0x10);
}

/* $03FBCA. State $38, the joints' turns quartered. */
void GustheadHalfStart(uint16_t obj)
{
    wr32(JOINT_TURN1, (uint32_t)((int32_t)rd32(JOINT_TURN1) >> 2));
    wr32(JOINT_TURN2, (uint32_t)((int32_t)rd32(JOINT_TURN2) >> 2));
    wr32(JOINT_TURN3, (uint32_t)((int32_t)rd32(JOINT_TURN3) >> 2));
    wr16(obj + 4, rd16(obj + 4) + 2);
    GustheadHalfWait(obj);
}

/* $03FBEC. States $3A-$3E, the boss counter up by 2 until full, then bit 6 of +$4A cleared,
 * state $10. */
void GustheadHalfWait(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(v_bossCounter, rd16(v_bossCounter) + 2);
    if (!bit8(v_bossCounterFull, 0)) return;
    clr8(obj + 0x4A, 6);
    wr16(obj + 4, 0x10);
}

/* $03FC1A. State $40, the dive again (rising, bobbing, not to be hit). */
void GustheadRetreatStart(uint16_t obj)
{
    wr32(obj + 0x1C, 0xFFFF0000);
    wr32(obj + 0x4C, 0x2000);
    wr8(obj + 0x21, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    GustheadRetreatSpin(obj);
}

/* $03FC32. State $42, as the dive's spin, then $40 frames and the warning. */
void GustheadRetreatSpin(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) + 0x2000);
    if (rd32(JOINT_TURN1) != 0x100000) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x40);
    GustheadDiveWarn(obj);
}

/* $03FC6E. State $44, as the dive's blinking, then off the screen for $80 frames. */
void GustheadRetreatBlink(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    if (!(rd16(v_gameFrames) & 3)) wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x48, 0x80);
    wr16(obj + 0x14, 0x200);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FCAA. State $46, after +$48 frames, back at ($198, $F0). */
void GustheadRetreatOff(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x10, 0x198);
    wr16(obj + 0x14, 0xF0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FCD6. State $48, as the dive's slowing, then $40 frames. */
void GustheadRetreatSlow(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    if (!(rd16(v_gameFrames) & 3)) wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) - 0x2000);
    if (rd32(JOINT_TURN1) != 0x80000) return;
    wr16(obj + 0x48, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FD18. State $4A, blinking every frame for +$48 frames, then shown, $40 frames. */
void GustheadRetreatShow(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 2, rd16(obj + 2) | 0x8000);
    wr16(obj + 0x48, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FD4A. State $4C, after +$48 frames, to be hit (+$21 $50, +$23 $10). */
void GustheadRetreatEnd(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadDrift();
    DebrisWindSpawn();
    GustheadBob(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr8(obj + 0x21, 0x50);
    wr8(obj + 0x23, 0x10);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FD76. State $4E, the last attack (+$5A 6), state $50. */
void GustheadFinalChoose(uint16_t obj)
{
    wr16(obj + 0x5A, 6);
    wr16(obj + 4, 0x50);
    GustheadFinalStart(obj);
}

/* $03FD86. State $50, rising, bobbing, no wind, the joints stopped at their remainders, y $F0,
 * the box's +$24 $E. */
void GustheadFinalStart(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x1C, 0xFFFF0000);
    wr32(obj + 0x4C, 0x2000);
    wr32(v_scriptEndSpeed, 0);
    wr32(JOINT_TURN1, 0);
    wr32(JOINT_TURN2, 0);
    wr32(JOINT_TURN3, 0);
    wr32(JOINT_ANGLE, rd32(JOINT_ANGLE) & 0x01F80000);
    wr32(JOINT_BEND2, rd32(JOINT_BEND2) & 0x01F80000);
    wr32(JOINT_BEND3, rd32(JOINT_BEND3) & 0x01F80000);
    wr16(obj + 0x14, 0xF0);
    wr16(obj + 0x24, 0xE);
    GustheadFinalTurn(obj);
}

/* $03FDCE. State $52, the second joint back by 8 a frame (to multiples of 8) to $1E0. */
void GustheadFinalTurn(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    GustheadMoveY(obj);
    wr16(JOINT_BEND2, rd16(JOINT_BEND2) - 8);
    wr16(JOINT_BEND2, rd16(JOINT_BEND2) & 0x1F8);
    if (rd16(JOINT_BEND2) != 0x1E0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FDF4. State $54, the arena's scroll up by $200 to $1D000, harmful (+$23 $88), the first
 * joint's turn down by $800, held at -$100000 (an unsigned compare, from a turn above
 * -$100000 the hold comes at once). */
void GustheadFinalBlow(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    DebrisWindSpawn();
    GustheadMoveY(obj);
    if (rd32(ARENA_SPEED) != 0x1D000) wr32(ARENA_SPEED, rd32(ARENA_SPEED) + 0x200);
    wr8(obj + 0x23, 0x88);
    wr32(JOINT_TURN1, rd32(JOINT_TURN1) - 0x800);
    if (rd32(JOINT_TURN1) < 0xFFF00000u) return;
    wr32(JOINT_TURN1, 0xFFF00000);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FE3C. State $56, the arena's scroll up to $1D000, then $80 frames. */
void GustheadFinalWait(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    DebrisWindSpawn();
    GustheadMoveY(obj);
    if (rd32(ARENA_SPEED) != 0x1D000) {
        wr32(ARENA_SPEED, rd32(ARENA_SPEED) + 0x200);
        return;
    }
    wr16(obj + 0x48, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FE6C. State $58, at every $80 of the camera's x ($40 ahead on the easiest setting, $10
 * behind otherwise) the next state, and but at $100 of every $200 a marker (sub_30670, kind
 * 2, side $10) at the slot at +$660's place, drawn in front. */
void GustheadFinalMarker(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    DebrisWindSpawn();
    GustheadMoveY(obj);
    uint16_t x = rd16(v_camX);
    if (!rd16(v_difficulty)) x += 0x40;
    else x -= 0x10;
    if (x & 0x7E) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    if ((x & 0x1FE) == 0x100) return;
    uint16_t slot = SpawnCluster(obj, 2, 0x10, (uint16_t)(rd16(obj + 0x670) - 0x34), rd16(obj + 0x674));
    wr16(slot + 2, rd16(slot + 2) & 0xFEFF);
}

/* $03FECE. State $5A, back to $58 once the camera's x, $10 behind, is off a multiple of $80. */
void GustheadFinalBack(uint16_t obj)
{
    GustheadJointsTurn();
    GustheadArms(obj);
    DebrisWindSpawn();
    GustheadMoveY(obj);
    if (!((rd16(v_camX) - 0x10) & 0x7E)) return;
    wr16(obj + 4, rd16(obj + 4) - 2);
}

/* $03FEF2. State $5C, beaten, not to be hit, no fall. */
void GustheadDefeat(uint16_t obj)
{
    wr8(obj + 0x21, 0);
    wr32(obj + 0x1C, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FF00. State $5E, sparks while the arena's scroll comes down by $200 to under
 * $E800. */
void GustheadDefeatSlow(uint16_t obj)
{
    GustheadDefeatSparks(obj);
    if ((int32_t)(rd32(ARENA_SPEED) - 0xE800) >= 0) {
        wr32(ARENA_SPEED, rd32(ARENA_SPEED) - 0x200);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FF1E. State $60, falling ($1000 a frame), sparking, blinking, to y $180, then still,
 * +$48 0. */
void GustheadDefeatFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x1000);
    GustheadDefeatSparks(obj);
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    if ((int16_t)rd16(obj + 0x14) < 0x180) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x1C, 0);
    wr16(obj + 0x48, 0);
}

/* $03FF46. The defeat's frame, the flash's line, both planes shaken by 4, the debris' sound,
 * and a spark (Spark88) in front at random about the boss (x -$24..$1B, y -$24..-5), rising
 * $FFFA.rrrr, x at 4 times the random word, one of eight mappings. */
uint16_t GustheadDefeatSparks(uint16_t obj)
{
    FlashLine1();
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    DebrisSound();
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return slot;   /* a0, the last slot looked at */
    Spark88(slot);
    wr8(slot + 0x20, 0);
    wr16(slot + 0x1C, 0xFFFA);
    wr16(slot + 0x1E, rd16(v_random + 2));
    uint16_t x = (uint16_t)((rd8(v_random) & 0x3F) - 0x24 + rd16(obj + 0x10));
    uint16_t y = (uint16_t)((rd8(v_random + 1) & 0x1F) - 0x24 + rd16(obj + 0x14));
    wr16(slot + 0x10, x);
    wr16(slot + 0x14, y);
    wr32(slot + 0x18, (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
    wr32(slot + 8, rom32(DEFEAT_MAPS + (rd8(v_random + 2) & 7) * 4));
    return slot;
}

/* $03FFE4. State $62, the tint, its step up to $F, then held 4 frames. */
void GustheadDefeatTint(uint16_t obj)
{
    GustheadTint();
    wr16(TINT_STEP, rd16(TINT_STEP) + 1);
    if (rd16(TINT_STEP) != 0xF) return;
    wr16(TINT_HOLD, 4);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03FFFE. The palette's $3F colours tinted to the step's even level, with $E000. */
void GustheadTint(void)
{
    TintColours(rd16(TINT_STEP) & 0xE, 0x3F, 0xE000, v_palette);
}

/* $040018. State $64, the tint held. */
void GustheadDefeatHold(uint16_t obj)
{
    GustheadTint();
    wr16(TINT_HOLD, rd16(TINT_HOLD) - 1);
    if (rd16(TINT_HOLD)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $040026. State $66, the tint back down, below 0 every object but the boss cleared. */
void GustheadDefeatFade(uint16_t obj)
{
    GustheadTint();
    wr16(TINT_STEP, rd16(TINT_STEP) - 1);
    if ((int16_t)rd16(TINT_STEP) >= 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    ClearObjectsBut(0x1B0, 0);
}

/* $040040. State $68, the arena's scroll stopped at a multiple of $80 of the camera's x, then
 * $40 frames. */
void GustheadDefeatStop(uint16_t obj)
{
    if (rd32(ARENA_SPEED)) {
        if (rd16(v_camX) & 0x7F) return;
        wr32(ARENA_SPEED, 0);
    }
    wr16(obj + 0x48, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $040060. State $6A, after +$48 frames the boss is gone (type 0, bit 4 of the byte at +2). */
void GustheadDefeatGone(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj, 0);
    set8(obj + 2, 4);
}
