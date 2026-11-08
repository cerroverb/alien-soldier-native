/* Sharpsteel (type $21C), the boss of stage 11, a metasprite of 18 parts after the boss's slot
 * whose joints ($9400, 8 longs) are tweened between the poses its scripts at $48BA6-$48CBA
 * name, riding the carrier ($DB20), its claws, its leaps off and back onto the carrier, and
 * its defeat into pieces. Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define SHARP_STATES    0x047C5Cu   /* the state table, offsets from $47C94 */
#define SHARP_POSES     0x048CD8u   /* the poses the scripts point into */
#define SHARP_REST      0x03529Eu   /* the pose the joints' angles are measured from */
#define JOINTS          0x9400u     /* 8 longs, a joint's angle (the high word) and its step */
#define TRACK           0x9600u     /* 6 words, the carrier's x and $74, the last six frames */
#define CARRIER         0xDB20u     /* the carrier (type $1B8) the boss rides */
#define CARRIED         0xDBE0u     /* the object the boss picks up, its state at +4 */
#define CLAWS_A         0xC860u     /* the four parts of each claw */
#define CLAWS_B         0xC9E0u
#define CLAW_MAPS       0x048846u   /* the claws' tips' mappings (PartFrame), four */
#define CLAWS_OPEN_MAPS 0x048922u   /* the claws' six parts' mappings, open and closed */
#define CLAWS_SHUT_MAPS 0x04890Au
#define SHARD_ANGLES    0x048E2Au   /* the shards' angles, ten bytes, their places, pairs */
#define SHARD_PLACES    0x048E34u

static void SharpsteelLeapStart(uint16_t obj);
static void SharpsteelSlashStart(uint16_t obj);
static void SharpsteelBiteStart(uint16_t obj);
static void SharpsteelHopStart(uint16_t obj);
static void SharpsteelOffStart(uint16_t obj);
static void SharpsteelOffWait(uint16_t obj);
static void SharpsteelReturn(uint16_t obj);

/* ---- the parts' flags ---- */

/* $0486A4. Bit 15 of the 18 parts' attributes clear. */
void SharpsteelPartsLow(uint16_t obj)
{
    for (int k = 0; k < 18; k++) clr8(obj + 0x60 * k + 0xE, 7);
}

/* $0486B8. Set. */
void SharpsteelPartsHigh(uint16_t obj)
{
    for (int k = 0; k < 18; k++) set8(obj + 0x60 * k + 0xE, 7);
}

/* $0486CC. The first legs' parts (+$240, +$2A0, +$300, +$360) shown (bit 15 clear). */
void SharpsteelLegsAShow(uint16_t obj)
{
    clr8(obj + 0x24E, 7); clr8(obj + 0x2AE, 7); clr8(obj + 0x30E, 7); clr8(obj + 0x36E, 7);
}

/* $0486E6. Hidden. */
void SharpsteelLegsAHide(uint16_t obj)
{
    set8(obj + 0x24E, 7); set8(obj + 0x2AE, 7); set8(obj + 0x30E, 7); set8(obj + 0x36E, 7);
}

/* $048700. The second legs' parts (+$3C0 to +$4E0) shown. */
void SharpsteelLegsBShow(uint16_t obj)
{
    clr8(obj + 0x3CE, 7); clr8(obj + 0x42E, 7); clr8(obj + 0x48E, 7); clr8(obj + 0x4EE, 7);
}

/* $04871A. Hidden. */
void SharpsteelLegsBHide(uint16_t obj)
{
    set8(obj + 0x3CE, 7); set8(obj + 0x42E, 7); set8(obj + 0x48E, 7); set8(obj + 0x4EE, 7);
}

/* $04874E. The claws harmful, bit 6 of the kind on +$560, +$620 and the four parts at $C860,
 * their damage `damage`. */
void SharpsteelClawsHarm(uint16_t damage, uint16_t obj)
{
    set8(obj + 0x561, 6);
    set8(obj + 0x621, 6);
    wr16(obj + 0x566, damage);
    wr16(obj + 0x626, damage);
    set8(CLAWS_A + 0x21, 6); set8(CLAWS_A + 0x81, 6); set8(CLAWS_A + 0xE1, 6); set8(CLAWS_A + 0x141, 6);
    wr16(CLAWS_A + 0x26, damage); wr16(CLAWS_A + 0x86, damage);
    wr16(CLAWS_A + 0xE6, damage); wr16(CLAWS_A + 0x146, damage);
}

/* $04879C. The claws harmless. */
void SharpsteelClawsSafe(uint16_t obj)
{
    clr8(obj + 0x561, 6);
    clr8(obj + 0x621, 6);
    clr8(CLAWS_A + 0x21, 6); clr8(CLAWS_A + 0x81, 6); clr8(CLAWS_A + 0xE1, 6); clr8(CLAWS_A + 0x141, 6);
}

/* $0487E4. The six head parts' kinds with $50. */
void SharpsteelHeadsHarm(uint16_t obj)
{
    for (int k = 0; k < 6; k++) wr8(obj + 0x60 * k + 0x21, rd8(obj + 0x60 * k + 0x21) | 0x50);
}

/* $048802. Without. */
void SharpsteelHeadsSafe(uint16_t obj)
{
    for (int k = 0; k < 6; k++) wr8(obj + 0x60 * k + 0x21, rd8(obj + 0x60 * k + 0x21) & 0xAF);
}

/* $048820. The claws' tips ($C980, $CB00), bits $1800 of their attributes clear, their mapping
 * by their angle (PartFrame, the four at $48846). */
void SharpsteelClawMaps(uint16_t obj)
{
    wr16(0xC980 + 0xE, rd16(0xC980 + 0xE) & 0xE7FF);
    PartFrame(0xC980, CLAW_MAPS, obj);
    wr16(0xCB00 + 0xE, rd16(0xCB00 + 0xE) & 0xE7FF);
    PartFrame(0xCB00, CLAW_MAPS, obj);
}

/* (loc_488F0) The six first parts' attributes with `mask` and `bits`, their mappings from the
 * six at `maps`. */
static void SharpsteelClawsSet(uint16_t mask, uint16_t bits, uint32_t maps, uint16_t obj)
{
    for (int k = 0; k < 6; k++) {
        uint16_t part = (uint16_t)(obj + 0x60 * k);
        wr16(part + 0xE, (rd16(part + 0xE) & mask) | bits);
        wr32(part + 8, rom32(maps + 4 * k));
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | mask;
}

/* $048856. The claws open, the parts at +$240 and +$3C0 their attributes and sprite words,
 * facing left (+$56 under $100) bit $800 on the six first parts and those two flipped. */
void SharpsteelClawsOpen(uint16_t obj)
{
    wr16(obj + 0x24E, 0xEB9C);
    wr16(obj + 0x248, 0xB00);
    wr16(obj + 0x24A, 0xF4F0);
    wr16(obj + 0x3CE, 0xFB9C);
    wr16(obj + 0x3C8, 0xB00);
    wr16(obj + 0x3CA, 0xF4F0);
    uint16_t bits = 0;
    if ((int16_t)(rd16(obj + 0x56) - 0x100) < 0) {
        bits = 0x800;
        wr16(obj + 0x24E, rd16(obj + 0x24E) ^ 0x1800);
        wr16(obj + 0x3CE, rd16(obj + 0x3CE) ^ 0x1800);
    }
    SharpsteelClawsSet(0xF7FF, bits, CLAWS_OPEN_MAPS, obj);
}

/* $0488A0. The claws closed, facing up (+$56 $80 to $17F) bit $1000 and the flips. */
void SharpsteelClawsClosed(uint16_t obj)
{
    wr16(obj + 0x24E, 0xEB90);
    wr16(obj + 0x248, 0xE00);
    wr16(obj + 0x24A, 0xF0F4);
    wr16(obj + 0x3CE, 0xE390);
    wr16(obj + 0x3C8, 0xE00);
    wr16(obj + 0x3CA, 0xF0F4);
    uint16_t bits = 0;
    if ((int16_t)(rd16(obj + 0x56) - 0x80) >= 0 && (int16_t)(rd16(obj + 0x56) - 0x180) < 0) {
        bits = 0x1000;
        wr16(obj + 0x24E, rd16(obj + 0x24E) ^ 0x1800);
        wr16(obj + 0x3CE, rd16(obj + 0x3CE) ^ 0x1800);
    }
    SharpsteelClawsSet(0xEFFF, bits, CLAWS_SHUT_MAPS, obj);
}

/* (loc_4894A) A claw's four parts' buckets, `bucket` for three, 8 less for the last. */
static void SharpsteelClawBuckets(uint16_t bucket, uint16_t claw)
{
    wr8(claw + 0x20, (uint8_t)bucket);
    wr8(claw + 0x80, (uint8_t)bucket);
    wr8(claw + 0xE0, (uint8_t)bucket);
    bucket -= 8;
    wr8(claw + 0x140, (uint8_t)bucket);
}

/* $048940. The first claw's ($C860). */
void SharpsteelBucketA(uint16_t bucket)
{
    SharpsteelClawBuckets(bucket, CLAWS_A);
}

/* $048946. The second claw's ($C9E0). */
void SharpsteelBucketB(uint16_t bucket)
{
    SharpsteelClawBuckets(bucket, CLAWS_B);
}

/* $04893A. Both claws' buckets 24. */
void SharpsteelBuckets24(void)
{
    SharpsteelBucketB(24);
    SharpsteelBucketA(24);
}

/* ---- the carrier, the claws' sparks, the poses ---- */

/* $047F24. The carried object at the part +$370's x, $10 above +$374's y. */
void SharpsteelCarriedPlace(uint16_t obj)
{
    wr16(CARRIED + 0x10, (uint16_t)(rd16(obj + 0x370) + 0));
    wr16(CARRIED + 0x14, (uint16_t)(rd16(obj + 0x374) + 0xFFF0));
}

/* $047FA2. +$194 (the foot's y), the carrier's y and the jump's height (+$2FC), 12 up. */
void SharpsteelFootY(uint16_t obj)
{
    wr16(obj + 0x194, (uint16_t)(rd16(CARRIER + 0x14) + rd16(obj + 0x2FC) + 0xFFF4));
}

/* $047F9C. +$190 (the foot's x) the oldest of the track, then the foot's y. */
void SharpsteelFootOld(uint16_t obj)
{
    wr16(obj + 0x190, rd16(TRACK + 0xA));
    SharpsteelFootY(obj);
}

/* $047FB4. The track's six words the carrier's x and $74. */
void SharpsteelTrackFill(void)
{
    uint16_t x = (uint16_t)(rd16(CARRIER + 0x10) + 0x74);
    for (int k = 0; k < 6; k++) wr16(TRACK + 2 * k, x);
}

/* $047FCA. The carrier's x and $74 pushed into the track. */
void SharpsteelTrack(void)
{
    uint16_t x = (uint16_t)(rd16(CARRIER + 0x10) + 0x74);
    for (int k = 0; k < 6; k++) {
        uint16_t old = rd16(TRACK + 2 * k);
        wr16(TRACK + 2 * k, x);
        x = old;
    }
}

/* $04809A. `count` + 1 sparks (SparkAtAngle) at (x, $150) at angles $120 to $15E from the random
 * bytes (the first, SparkAtAngle leaves a4 on the sine table, so the next take its bytes), until
 * one finds no slot, sound $4C. */
void SharpsteelHopSparks(uint16_t x, uint16_t count)
{
    uint32_t at = 0xFFFF08;
    int in_ram = 1;
    for (int k = count; k >= 0; k--) {
        uint8_t b = in_ram ? rd8((uint16_t)at) : rom8(at);
        at++;
        uint16_t angle = (uint16_t)((b & 0x3E) + 0x120);
        int found = SparkAtAngle(angle, x, 0x150);
        at = BOSS_SINES;
        in_ram = 0;
        if (!found) break;
    }
    QueueSoundUnless2(0x4C);
}

/* $048B84. The joints' steps to the pose at `pose` over `frames` (+$C). */
void SharpsteelPoseSet(uint16_t frames, uint32_t pose, uint16_t obj)
{
    wr16(obj + 0xC, frames);
    JointSteps(frames, pose, SHARP_REST, JOINTS, 7);
}

/* $048A78. The parts' angles from the joints' high bytes doubled, the body's and the legs'
 * about $180 and $80 less and plus the first, the arms' from the next. The byte at +$1C of the
 * joints (a lean) takes from five parts' +$B4, +$114, ... by 0, a third, a third, a half and
 * all of it. */
void SharpsteelAngles(uint16_t obj)
{
    uint16_t d0 = (uint16_t)(rd8(JOINTS) << 1) & 0x1FE;
    uint16_t d1 = (uint16_t)(0x180 - d0) & 0x1FE;
    wr16(obj + 0xB6, d1);
    wr16(obj + 0x116, d1);
    uint16_t d2 = (uint16_t)(0x80 + d0) & 0x1FE;
    wr16(obj + 0x176, d2);
    d2 = (uint16_t)(d2 + d0) & 0x1FE;
    wr16(obj + 0x1D6, d2);
    wr16(obj + 0x236, d2);
    d1 = rd16(obj + 0xB6);
    d2 = (uint16_t)((rd8(JOINTS + 4) << 1) - 0x80 + d1) & 0x1FE;
    wr16(obj + 0x296, d2);
    uint16_t d3 = (uint16_t)((rd8(JOINTS + 8) << 1) + d2) & 0x1FE;
    wr16(obj + 0x2F6, d3);
    d2 = (uint16_t)(rd8(JOINTS + 0xC) << 1);
    d3 = (uint16_t)(d3 + d2) & 0x1FE;
    wr16(obj + 0x356, d3);
    d3 = (uint16_t)(d3 + d2) & 0x1FE;
    wr16(obj + 0x3B6, d3);
    wr16(obj + 0x596, d3);
    wr16(obj + 0x656, d3);
    d2 = (uint16_t)((rd8(JOINTS + 0x10) << 1) + 0x80 + d1) & 0x1FE;
    wr16(obj + 0x416, d2);
    d3 = (uint16_t)((rd8(JOINTS + 0x14) << 1) + d2) & 0x1FE;
    wr16(obj + 0x476, d3);
    d2 = (uint16_t)(rd8(JOINTS + 0x18) << 1);
    d3 = (uint16_t)(d3 + d2) & 0x1FE;
    wr16(obj + 0x4D6, d3);
    d3 = (uint16_t)(d3 + d2) & 0x1FE;
    wr16(obj + 0x536, d3);
    wr16(obj + 0x5F6, d3);
    wr16(obj + 0x6B6, d3);
    int32_t lean = (int8_t)rd8(JOINTS + 0x1C);
    uint16_t half = 0, third = 0, whole = 0;
    uint32_t d2l = 0;
    if (lean) {
        whole = (uint16_t)lean;
        half = (uint16_t)((int16_t)lean >> 1);
        int16_t q = (int16_t)(lean / 3), r = (int16_t)(lean % 3);
        d2l = (uint32_t)(uint16_t)r << 16 | (uint16_t)q;
        third = (uint16_t)q;
    }
    wr16(obj + 0xB4, rd16(obj + 0xB2));                 /* (d4, 0 shifted) */
    wr16(obj + 0x114, rd16(obj + 0x112) - third);
    wr16(obj + 0x174, rd16(obj + 0x172) - third);
    wr16(obj + 0x1D4, rd16(obj + 0x1D2) - half);
    wr16(obj + 0x234, rd16(obj + 0x232) - whole);
    reg_d2 = d2l;
}

/* $0489F0. The script at `script` (+$58 its cursor, +$C the pose's frames left, +$23E the
 * script's flags byte, from its $80 xx entries), when the frames run out, the next entry
 * $80 xx the flags, $FFFE the end, $FFFF back to the start (+$29C 0), else the pose (its low
 * byte the frames, the high byte the frames kept) and its offset from $48CD8, +$29C up. Then a
 * frame off and the joints stepped (sub_348DC), and the parts' angles. */
void SharpsteelAnimate(uint32_t script, uint16_t obj)
{
    wr8(obj + 0x23E, 0);
    if ((int16_t)rd16(obj + 0xC) < 0) {
        for (;;) {
            uint16_t at = rd16(obj + 0x58);
            if ((int16_t)at < 0) {
                SharpsteelAngles(obj);
                return;
            }
            if (rom8(script + at) == 0x80) {
                wr8(obj + 0x23E, rom8(script + at + 1));
                wr16(obj + 0x58, rd16(obj + 0x58) + 2);
                continue;
            }
            uint16_t entry = rom16(script + at);
            if (entry == 0xFFFE) {
                wr16(obj + 0x58, entry);
                return;
            }
            if (entry == 0xFFFF) {
                wr16(obj + 0x58, 0);
                wr16(obj + 0x29C, 0);
                continue;
            }
            wr16(v_scratch, entry);
            uint32_t pose = SHARP_POSES + (uint32_t)(int32_t)(int16_t)rom16(script + at + 2);
            SharpsteelPoseSet(entry & 0xFF, pose, obj);
            wr16(obj + 0xC, rd8(v_scratch));
            wr16(obj + 0x58, rd16(obj + 0x58) + 4);
            wr16(obj + 0x29C, rd16(obj + 0x29C) + 1);
            if ((int16_t)rd16(obj + 0xC) < 0) {
                SharpsteelAngles(obj);
                return;
            }
            break;
        }
    }
    wr16(obj + 0xC, rd16(obj + 0xC) - 1);
    AnglesStep(JOINTS, 7);
    SharpsteelAngles(obj);
}

/* $048988. The tint (+$3BE on, 1 up, 2 down) of the 14 colours from $E364 by +$35E, a step
 * (+$3BC, or 1 every other frame) a frame between -8 and 0, at 0 going up (or past -8 going
 * down) the tint ends. */
void SharpsteelTint(uint16_t obj)
{
    uint16_t way = rd16(obj + 0x3BE);
    if (!way) return;
    uint16_t step = rd16(obj + 0x3BC);
    if (!step && !bit8(v_gameFrames + 1, 0)) step = 1;
    uint16_t level;
    if (way == 2) {
        level = rd16(obj + 0x35E) - step;
        wr16(obj + 0x35E, level);
        if ((int16_t)level >= 0) {
            level = 0;
        } else if ((int16_t)(level - 0xFFF8) < 0) {
            level = 0xFFF8;
            wr16(obj + 0x3BE, 0);
        }
    } else {
        level = rd16(obj + 0x35E) + step;
        wr16(obj + 0x35E, level);
        if ((int16_t)level >= 0) {
            level = 0;
            wr16(obj + 0x3BE, 0);
        } else if ((int16_t)(level - 0xFFF8) < 0) {
            level = 0xFFF8;
        }
    }
    TintColours(level, 13, 0xE000, 0xE364);
}

/* (loc_48694) The tint, the claws' tips and the parts placed (MetaUpdate, 18). */
static void SharpsteelPlace(uint16_t obj)
{
    SharpsteelTint(obj);
    SharpsteelClawMaps(obj);
    MetaUpdate(obj, 17);
}

/* (loc_48690) The script, then the parts placed. */
static void SharpsteelAnimatePlace(uint32_t script, uint16_t obj)
{
    SharpsteelAnimate(script, obj);
    SharpsteelPlace(obj);
}

/* $047FE4. Riding, the foot's sparks when the script's flags bit 0 (at the part +$2B0's x),
 * the boss toward +$11E along the carrier (+$11C 1 right, -1 left), its speed +$198 by $E00
 * up to $10000 or by $2000 down to -$1E000, past the goal the other way to a new one 8 to $87
 * back (not under $B0) or 8 to $47 on (not past $160). The walking script, or the standing
 * one while the speed is at its most. */
uint32_t SharpsteelWander(uint16_t obj)
{
    if (bit8(obj + 0x23E, 0)) SharpsteelHopSparks(rd16(obj + 0x2B0), 2);
    uint16_t x = rd16(obj + 0x10);
    uint32_t v = rd32(obj + 0x198);
    if ((int16_t)rd16(obj + 0x11C) >= 0) {
        if ((int16_t)(x - rd16(obj + 0x11E)) < 0) {
            if ((int32_t)v >= 0 && (int32_t)(v - 0x10000) >= 0) return 0x048BB0;
            goto faster;
        }
        wr16(obj + 0x11C, 0xFFFF);
        uint16_t goal = (uint16_t)(x - ((rd16(v_random) & 0x7F) + 8));
        wr16(obj + 0x11E, goal);
        if ((int16_t)(goal - 0xB0) < 0) wr16(obj + 0x11E, 0xB0);
        goto slower;
    }
    if ((int16_t)(x - rd16(obj + 0x11E)) >= 0) {
        if ((int32_t)v < 0 && (int32_t)(v - 0xFFFE2000u) < 0) return 0x048BB0;
        goto slower;
    }
    wr16(obj + 0x11C, 1);
    {
        uint16_t goal = (uint16_t)((rd16(v_random) & 0x3F) + 8 + x);
        wr16(obj + 0x11E, goal);
        if ((int16_t)(goal - 0x160) >= 0) wr16(obj + 0x11E, 0x160);
    }
faster:
    wr32(obj + 0x198, v + 0xE00);
    return 0x048BCC;
slower:
    wr32(obj + 0x198, v - 0x2000);
    return 0x048BB0;
}

/* $047F3E. A jump off the carrier set, the script's start, the limbs' slots $C7A0, the foot
 * at ($120, $120), the player's bucket $10, the height $E00000, the heads harmless, the tint
 * from -$28 up, the body's angle 0, the claws closed, the parts' bit 15 clear, the claws'
 * buckets 24. */
void SharpsteelJumpSet(uint16_t obj)
{
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x48, 0xC7A0);
    wr16(obj + 0x4A, 0xC7A0);
    wr16(obj + 0x194, 0x120);
    wr16(obj + 0x190, 0x120);
    wr8(PLAYER_OBJ + 0x20, 0x10);
    wr32(obj + 0x2FC, 0xE00000);
    SharpsteelHeadsSafe(obj);
    wr16(obj + 0x35E, 0xFFD8);
    wr16(obj + 0x3BC, 0);
    wr16(obj + 0x3BE, 1);
    wr16(obj + 0x56, 0);
    SharpsteelClawsClosed(obj);
    SharpsteelPartsLow(obj);
    SharpsteelBucketA(24);
    SharpsteelBucketB(24);
}

/* $048604. Bobbing (+$11E bit 1 the way), rising, slower by $E00 a frame from -$18000, the way
 * turned above y $170, falling, slower from $18000, turned below y $172. */
void SharpsteelBob(uint16_t obj)
{
    uint32_t vy = rd32(obj + 0x1C);
    if (!rd16(obj + 0x11E)) {
        if ((int32_t)vy < 0) {
            if ((int16_t)(rd16(obj + 0x14) - 0x170) < 0) {
                wr16(obj + 0x11E, rd16(obj + 0x11E) ^ 2);
                return;
            }
            if ((int32_t)(vy - 0xFFFE8000u) < 0) return;
        }
        wr32(obj + 0x1C, vy - 0xE00);
        return;
    }
    if ((int32_t)vy >= 0) {
        if ((int16_t)(rd16(obj + 0x14) - 0x172) >= 0) {
            wr16(obj + 0x11E, rd16(obj + 0x11E) ^ 2);
            return;
        }
        if ((int32_t)(vy - 0x18000) >= 0) return;
    }
    wr32(obj + 0x1C, vy + 0xE00);
}

/* $048652. The x speed toward the player by $3000 a frame, to $28000 either way. */
void SharpsteelSteerX(uint16_t obj)
{
    uint32_t vx = rd32(obj + 0x18);
    if ((int16_t)(rd16(v_playerX) - rd16(obj + 0x10)) >= 0) {
        if ((int32_t)vx >= 0 && (int32_t)(vx - 0x28000) >= 0) return;
        wr32(obj + 0x18, vx + 0x3000);
        return;
    }
    if ((int32_t)vx < 0 && (int32_t)(vx - 0xFFFD8000u) < 0) return;
    wr32(obj + 0x18, vx - 0x3000);
}

/* $048DB4. `count` + 1 shards (type $364, the mapping $1A0F1A, bucket $20) at the places at
 * $48E34 (pairs about ($120, $160), a negative x flips them), thrown `speed` times the sine
 * and cosine of the angles at $48E2A (*index), the x speed halved, *index and *place on. */
uint16_t SharpsteelShardRing(uint16_t speed, uint16_t count, uint16_t index, uint16_t *place)
{
    uint32_t d2 = reg_d2;
    for (int k = count; k >= 0; k--) {
        uint16_t slot, type;
        if (!FreeSlot28Down(&slot, &type)) break;
        wr16(slot, 0x364);
        wr16(slot + 2, 0xEC00);
        wr16(slot + 0xE, 0);
        wr32(slot + 8, 0x1A0F1A);
        wr8(slot + 0x20, 0x20);
        uint16_t a = (uint16_t)(rom8(SHARD_ANGLES + index) << 1);
        int32_t vy = (int16_t)rom16(BOSS_SINES - 0x80 + a) * (int16_t)speed;
        d2 = (uint32_t)((int16_t)rom16(BOSS_SINES + a) * (int16_t)speed);
        wr32(slot + 0x1C, (uint32_t)vy);
        d2 = (uint32_t)((int32_t)d2 >> 1);
        wr32(slot + 0x18, d2);
        int16_t x = (int8_t)rom8(SHARD_PLACES + *place);
        if (x < 0) wr16(slot + 0xE, rd16(slot + 0xE) | 0x800);
        wr16(slot + 0x10, (uint16_t)(x + 0x120));
        wr16(slot + 0x14, (uint16_t)((int8_t)rom8(SHARD_PLACES + 1 + *place) + 0x160));
        index++;
        *place += 2;
    }
    reg_d2 = d2;
    return index;
}

/* $048DA0. Ten shards, six at speed 18, four at 16. */
void SharpsteelShards(void)
{
    uint16_t place = 0;
    uint16_t index = SharpsteelShardRing(18, 5, 0, &place);
    SharpsteelShardRing(16, 3, index, &place);
}

/* $0490A6. A shell (type $414) from the part at +$4E0 (its place, mapping and attribute),
 * kind $40, its box, rising `vy`, blinking on the odd or even frames by the count. */
void SharpsteelShell(uint32_t vy, uint16_t count, uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x414);
    wr16(slot + 2, 0xC480);
    wr8(slot + 0x20, 0);
    wr16(slot + 0x10, rd16(obj + 0x4F0));
    wr16(slot + 0x14, rd16(obj + 0x4F4));
    wr32(slot + 8, rd32(obj + 0x4E8));
    wr16(slot + 0xE, rd16(obj + 0x4EE));
    wr8(slot + 0x21, 0x40);
    wr32(slot + 0x2C, 0xF010FA06);
    wr16(slot + 0x26, 0x56);
    wr32(slot + 0x1C, vy);
    wr16(slot + 0x48, count);
    wr16(slot + 0x48, rd16(slot + 0x48) & 1);
    wr16(slot + 0x4A, 0xF);
}

/* $049090. Six shells rising -$60000 to -$38000 by $8000. */
void SharpsteelShells(uint16_t obj)
{
    uint32_t vy = 0xFFFA0000;
    for (int k = 5; k >= 0; k--) {
        SharpsteelShell(vy, (uint16_t)k, obj);
        vy += 0x8000;
    }
}

/* $049100. Type $414, a shell, while the spawn delay runs it blinks (shown on the frames of
 * its parity, +$48) for $F frames, then it is gone. */
void SharpsteelShellPiece(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) {
        set8(obj + 2, 4);
        return;
    }
    set8(obj + 2, 7);
    if ((rd16(obj + 0x4A) & 1) != rd16(obj + 0x48)) clr8(obj + 2, 7);
    wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
    if ((int16_t)rd16(obj + 0x4A) >= 0) return;
    set8(obj + 2, 4);
}

/* $049000. Type $3BC, a piece of the beaten boss, both planes shaken by 4 and 2, blinking
 * every frame, every 8 frames a spark (Spark88, $E95DC) thrown back an eighth of its speed, with
 * sound $BC every 16, its x speed down by $4000 a frame, falling faster while it goes right. */
void SharpsteelPiece(uint16_t obj)
{
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 2);
    wr16(obj + 0x48, rd16(obj + 0x48) + 1);
    uint16_t n = rd16(obj + 0x48);
    set8(obj + 2, 7);
    if (n & 1) clr8(obj + 2, 7);
    if (!(n & 7)) {
        if (!(rd16(v_gameFrames) & 0xF)) QueueSoundUnless2(0xBC);
        uint16_t slot, type;
        if (FreeSlot28Down(&slot, &type)) {
            wr16(slot + 0x10, rd16(obj + 0x10));
            wr16(slot + 0x14, rd16(obj + 0x14));
            wr32(slot + 0x18, (uint32_t)(-(int32_t)rd32(obj + 0x18) >> 3));
            wr32(slot + 8, 0xE95DC);
            Spark88(slot);
        }
    }
    wr32(obj + 0x18, rd32(obj + 0x18) - 0x4000);
    if ((int16_t)rd16(obj + 0x18) >= 0) wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x1000);
    else wr32(obj + 0x1C, rd32(obj + 0x1C) - 0x1000);
}

/* $048E48. Type $364, a shard. While the spawn delay runs, falling $B00 a frame more, at
 * state 0, once it falls, state 2 and its box (kind $C0, health 1, damage $64), hit (bit 7 of
 * +$22, or its health spent) it drops health maybe (mask 21) and bursts (Spark88Self,
 * $E95A4), past y $150 it lands (BouncerLand, bit 15 of the attribute kept), before, if not
 * yet caught (+$48), on the carrier ($F0 wide, 10 above to 6 below) it is caught, bit 4 of the
 * attribute clear, rising -2. */
void SharpsteelShard(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) {
        wr32(obj + 0x1C, 0);
        wr32(obj + 8, 0xE95A4);
        Spark88Self(obj);
        return;
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0xB00);
    if (!rd16(obj + 4)) {
        if ((int16_t)rd16(obj + 0x1C) < 0) return;
        wr16(obj + 4, rd16(obj + 4) + 2);
        set8(obj + 0xE, 4);
        set8(obj + 0xE, 7);
        wr8(obj + 0x21, 0xC0);
        wr16(obj + 0x24, 1);
        wr16(obj + 0x26, 0x64);
        wr32(obj + 0x28, 0xF60AF60A);
        wr32(obj + 0x2C, 0xFC04FC04);
        return;
    }
    int burst;
    if (bit8(obj + 0x22, 7)) {
        clr8(obj + 0x22, 7);
        int killed = bit8(obj + 0x22, 4);
        clr8(obj + 0x22, 4);
        if (!killed) {
            wr32(obj + 0x1C, 0);
            wr32(obj + 8, 0xE95A4);
            Spark88Self(obj);
            return;
        }
        burst = 1;
    } else {
        burst = (int16_t)rd16(obj + 0x24) < 0;
    }
    if (burst) {
        uint16_t slot, type;
        if (FreeSlot28(&slot, &type)) {
            wr16(slot + 0x10, rd16(obj + 0x10));
            wr16(slot + 0x14, rd16(obj + 0x14));
            DropHealthMaybe(slot, 21);
            wr16(slot + 2, 0xE440);
            wr32(slot + 0x1C, 0x2000);
        }
        wr32(obj + 0x1C, 0);
        wr32(obj + 8, 0xE95A4);
        Spark88Self(obj);
        return;
    }
    if ((int16_t)(rd16(obj + 0x14) - 0x150) >= 0) {
        uint16_t high = rd16(obj + 0xE) & 0x8000;
        wr32(obj + 0x1C, 0xFFFC8000);
        BouncerLand(obj);
        wr16(obj + 0xE, rd16(obj + 0xE) | high);
        return;
    }
    if (rd16(obj + 0x48)) return;
    uint16_t cx = rd16(CARRIER + 0x10);
    if ((int16_t)(cx - rd16(obj + 0x10)) >= 0) return;
    if ((int16_t)((uint16_t)(cx + 0xF0) - rd16(obj + 0x10)) < 0) return;
    uint16_t cy = (uint16_t)(rd16(CARRIER + 0x14) - 0xA);
    if ((int16_t)(cy - rd16(obj + 0x14)) >= 0) return;
    if ((int16_t)((uint16_t)(cy + 0x10) - rd16(obj + 0x14)) < 0) return;
    wr16(obj + 0x48, rd16(obj + 0x48) + 1);
    clr8(obj + 0xE, 4);
    wr16(obj + 0x1C, 0xFFFE);
}

/* ---- the boss ---- */

/* $047C1C. Type $21C, past state 0 and once started (+8), beaten (health 0, no flash under
 * way) its defeat starts, else the default flash and the carrier's track. Then its state (the
 * table at $47C5C). */
void Sharpsteel(uint16_t obj)
{
    if (rd16(obj + 4) && rd16(obj + 8)) {
        if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            SharpsteelDefeatStart(obj);
            return;
        }
        FlashColoursDefault();
        SharpsteelTrack();
    }
    BossState(obj, SHARP_STATES, 0x047C94);
}

/* $047C96. State 0, once the stage timer is out, not started. */
void SharpsteelWaitTimer(uint16_t obj)
{
    if (rd16(v_stageTimer)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 8, 0);
}

/* (loc_47D94) The ride, state $C, the script's start, bit 3 of +$182, the foot at (-$20,
 * $168), the limbs' slots $C7A0 and $C9E0, the body's angle $80, going right to x $120, $A0
 * frames, the claws open, the parts' bit 15, the first claw's buckets 12. */
static void SharpsteelRideStart(uint16_t obj)
{
    wr16(obj + 4, 0xC);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    set8(obj + 0x182, 3);
    wr16(obj + 0x190, 0xFFE0);
    wr16(obj + 0x3D4, 0x168);
    wr16(obj + 0x48, 0xC7A0);
    wr16(obj + 0x4A, 0xC9E0);
    wr16(obj + 0x56, 0x80);
    wr16(obj + 0x11C, 1);
    wr16(obj + 0x11E, 0x120);
    wr16(obj + 0x17C, 0xA0);
    SharpsteelClawsOpen(obj);
    SharpsteelPartsHigh(obj);
    SharpsteelBucketA(12);
    SharpsteelRide(obj);
}

/* $047CA6. State 2, started, the 18 parts made (sub_343EE, the lists at $35220, $35268,
 * $3527A, the attribute $8300), the claws' tips' attributes $C300, the boss's type and
 * attribute, +6 0, +$C2 $CC00, the claws open, its boxes ($1BCB2), +$1DE 2, the ride. */
void SharpsteelStart(uint16_t obj)
{
    wr16(obj + 8, rd16(obj + 8) + 1);
    wr16(v_scratch, 0x8300);
    MetaBuildRoot(obj, 17, 0x35220, 0x35268, 0x3527A, obj);   /* (a4, the object itself) */
    wr16(obj + 0x36E, 0xC300);
    wr16(obj + 0x4EE, 0xC300);
    wr16(obj, 0x21C);
    wr16(obj + 2, 0xCC00);
    wr16(obj + 6, 0);
    wr16(obj + 0xC2, 0xCC00);
    SharpsteelClawsOpen(obj);
    ObjectsBoxes(0x1BCB2);
    wr16(obj + 0x1DE, 2);
    SharpsteelRideStart(obj);
}

/* $047D3C. State 4 (a test), C opens the claws, B closes them, left and right turn the body
 * by 2, the script $48BA6, the parts placed. */
void SharpsteelTest(uint16_t obj)
{
    if (bit8(v_padPressed, 5)) SharpsteelClawsOpen(obj);
    if (bit8(v_padPressed, 4)) SharpsteelClawsClosed(obj);
    if (bit8(v_padHeld, 2)) wr16(obj + 0x56, rd16(obj + 0x56) + 2);
    if (bit8(v_padHeld, 3)) wr16(obj + 0x56, rd16(obj + 0x56) - 2);
    wr16(obj + 0x56, rd16(obj + 0x56) & 0x1FE);
    SharpsteelAnimate(0x048BA6, obj);
    SharpsteelPlace(obj);
}

/* $047D80. State $1E, the flash's line for +$48 frames, then the boss is gone. */
void SharpsteelDefeatWait(uint16_t obj)
{
    FlashLine1();
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    set8(obj + 2, 4);
}

/* $047DE8. State $C, riding for +$17C frames, then the message 4 and the roar. */
void SharpsteelRide(uint16_t obj)
{
    wr16(obj + 0x17C, rd16(obj + 0x17C) - 1);
    if ((int16_t)rd16(obj + 0x17C) >= 0) {
        SharpsteelAnimatePlace(SharpsteelWander(obj), obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    MessageStart(4);
    SharpsteelRoar(obj);
}

/* $047E02. State $E, riding while the stage timer runs, then the lift. */
void SharpsteelRoar(uint16_t obj)
{
    if (rd16(v_stageTimer)) {
        SharpsteelAnimatePlace(SharpsteelWander(obj), obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    SharpsteelLift(obj);
}

/* $047E14. State $10, riding while +$3D4 rises to $1C0, then bit 3 of +$182 clear, the jump
 * set. */
void SharpsteelLift(uint16_t obj)
{
    wr16(obj + 0x3D4, rd16(obj + 0x3D4) + 1);
    if ((int16_t)(rd16(obj + 0x3D4) - 0x1C0) < 0) {
        SharpsteelAnimatePlace(SharpsteelWander(obj), obj);
        return;
    }
    clr8(obj + 0x182, 3);
    wr16(obj + 4, rd16(obj + 4) + 2);
    SharpsteelJumpSet(obj);
    SharpsteelJump(obj);
}

/* (loc_47EA0) The foot on the track's newest and its y, the grabbing script. */
static void SharpsteelAnimateGrab(uint16_t obj)
{
    wr16(obj + 0x190, rd16(TRACK));
    SharpsteelFootY(obj);
    SharpsteelAnimatePlace(0x048BE8, obj);
}

/* (the jump's frame) The foot on the track's newest and its y, the jumping script. */
static void SharpsteelAnimateJump(uint16_t obj)
{
    wr16(obj + 0x190, rd16(TRACK));
    SharpsteelFootY(obj);
    SharpsteelAnimatePlace(0x048C0A, obj);
}

/* $047E36. State $12, the jump's height down $22000 a frame to the carrier, then $20 frames,
 * +$E1 $10. */
void SharpsteelJump(uint16_t obj)
{
    wr32(obj + 0x2FC, rd32(obj + 0x2FC) - 0x22000);
    if ((int32_t)rd32(obj + 0x2FC) >= 0) {
        SharpsteelAnimateJump(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x11C, 0x20);
    wr8(obj + 0xE1, 0x10);
    SharpsteelLandWait(obj);
}

/* $047E64. State $14, +$11C frames on the carrier, then the script's start, +$29C 0, both
 * legs hidden, the grab. */
void SharpsteelLandWait(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) {
        SharpsteelAnimateJump(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x29C, 0);
    SharpsteelLegsBHide(obj);
    SharpsteelLegsAHide(obj);
    SharpsteelGrab(obj);
}

/* $047E98. State $16, the grabbing script to its second pose, then the carried object's state
 * on by 2. */
void SharpsteelGrab(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0x29C) - 2) < 0) {
        SharpsteelAnimateGrab(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(CARRIED + 4, rd16(CARRIED + 4) + 2);
    SharpsteelGrabHold(obj);
}

/* $047EBC. State $18, the carried object in the claws to the seventh pose, then its state on
 * by 2, thrown -$28000 and -$30000 up. */
void SharpsteelGrabHold(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0x29C) - 7) < 0) {
        SharpsteelCarriedPlace(obj);
        SharpsteelAnimateGrab(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(CARRIED + 4, rd16(CARRIED + 4) + 2);
    wr32(CARRIED + 0x18, 0xFFFD8000);
    wr32(CARRIED + 0x1C, 0xFFFD0000);
    SharpsteelGrabEnd(obj);
}

/* $047EE2. State $1A, the script to its end, then the script's start, $20 frames, the track
 * filled. */
void SharpsteelGrabEnd(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x58) >= 0) {
        SharpsteelAnimateGrab(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x11C, 0x20);
    SharpsteelTrackFill();
    SharpsteelSettle(obj);
}

/* (the standing frame) The foot on the track's oldest and its y, the standing script. */
static void SharpsteelAnimateStand(uint16_t obj)
{
    SharpsteelFootOld(obj);
    SharpsteelAnimatePlace(0x048C0A, obj);
}

/* (loc_480E0) The next move, +$35C counting the attacks, run out, 1 or 2 more and the leap
 * off after $20 to $3F frames, else facing the player (+$54 $100 to the right), the slash
 * from $3C away, the bite nearer. */
static void SharpsteelChoose(uint16_t obj)
{
    wr16(obj + 0x35C, rd16(obj + 0x35C) - 1);
    if ((int16_t)rd16(obj + 0x35C) < 0) {
        wr16(obj + 0x11C, (uint16_t)((rd16(v_random) & 0x1F) + 0x20));
        wr16(obj + 0x35C, (uint16_t)((rd8(v_random) & 1) + 1));
        SharpsteelLeapStart(obj);
        return;
    }
    uint16_t dx, dy;
    uint32_t one;
    uint16_t dist = PlayerDistance(obj, &dx, &dy, &one);
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | rd8(v_random);
    wr16(obj + 0x54, 0);
    if ((int16_t)dx >= 0) wr16(obj + 0x54, 0x100);
    if ((int16_t)(dist - 0x3C) >= 0) SharpsteelSlashStart(obj);
    else SharpsteelBiteStart(obj);
}

/* $047F02. State $1C, +$11C frames standing, then the flash off, $B attacks, the next move. */
void SharpsteelSettle(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) < 0) {
        wr8(v_flashFlags, 0);
        wr16(obj + 0x35C, 0xB);
        SharpsteelChoose(obj);
        return;
    }
    SharpsteelAnimateStand(obj);
}

/* (loc_480C2) The idle, state $2A, the flags 0. */
static void SharpsteelIdleStart(uint16_t obj)
{
    wr16(obj + 4, 0x2A);
    wr16(obj + 0x23E, 0);
    SharpsteelIdle(obj);
}

/* $0480CC. State $2A, standing until the script's flags, then the next move. */
void SharpsteelIdle(uint16_t obj)
{
    if (!rd16(obj + 0x23E)) {
        SharpsteelAnimateStand(obj);
        return;
    }
    SharpsteelChoose(obj);
}

/* (loc_48130) The slash, state $20, the script's start, the flags 0, the parts' bit 15 clear,
 * the first claw's buckets 64. */
static void SharpsteelSlashStart(uint16_t obj)
{
    wr16(obj + 4, 0x20);
    wr16(obj + 0x58, 0);
    wr16(obj + 0x23E, 0);
    wr16(obj + 0xC, 0xFFFF);
    SharpsteelPartsLow(obj);
    SharpsteelBucketA(64);
    SharpsteelSlash(obj);
}

/* $04814E. State $20, the slashing script to its end (then the next move), its flags bit 0
 * hides the first legs and makes the claws harmful ($A7, sound $D1), bit 1 harmless. */
void SharpsteelSlash(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x58) < 0) {
        SharpsteelChoose(obj);
        return;
    }
    if (bit8(obj + 0x23E, 0)) {
        SharpsteelLegsAHide(obj);
        SharpsteelClawsHarm(0xA7, obj);
        QueueSoundUnless2(0xD1);
    }
    if (bit8(obj + 0x23E, 1)) SharpsteelClawsSafe(obj);
    SharpsteelFootOld(obj);
    SharpsteelAnimatePlace(0x048C4C, obj);
}

/* (loc_4818E) The bite, state $36, the script's start, the flags 0, the parts' bit 15 clear,
 * the first claw's buckets 16. */
static void SharpsteelBiteStart(uint16_t obj)
{
    wr16(obj + 4, 0x36);
    wr16(obj + 0x58, 0);
    wr16(obj + 0x23E, 0);
    wr16(obj + 0xC, 0xFFFF);
    SharpsteelPartsLow(obj);
    SharpsteelBucketA(16);
    SharpsteelBite(obj);
}

/* $0481AC. State $36, the biting script to its end (then the next move), bit 0 hides the
 * first legs, the claws harmful ($82, sound $DC), bit 1 harmless, the claws' buckets 24. */
void SharpsteelBite(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x58) < 0) {
        SharpsteelChoose(obj);
        return;
    }
    if (bit8(obj + 0x23E, 0)) {
        SharpsteelLegsAHide(obj);
        SharpsteelClawsHarm(0x82, obj);
        QueueSoundUnless2(0xDC);
    }
    if (bit8(obj + 0x23E, 1)) {
        SharpsteelClawsSafe(obj);
        SharpsteelBuckets24();
    }
    SharpsteelFootOld(obj);
    SharpsteelAnimatePlace(0x048C6E, obj);
}

/* (loc_481F0) The leap off, state $22, the script's start, +$11E 0, facing left, the tint
 * from 6 down, the limbs' slots $C6E0, still, -$24000 up, the heads harmless, both legs
 * shown, the parts' bit 15 clear, the claws' buckets 24. */
static void SharpsteelLeapStart(uint16_t obj)
{
    wr16(obj + 4, 0x22);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x11E, 0);
    wr16(obj + 0x54, 0);
    wr16(obj + 0x35E, 6);
    wr16(obj + 0x3BC, 0);
    wr16(obj + 0x3BE, 2);
    wr16(obj + 0x48, 0xC6E0);
    wr16(obj + 0x4A, 0xC6E0);
    wr32(obj + 0xD8, 0);
    wr32(obj + 0xDC, 0xFFFDC000);
    SharpsteelHeadsSafe(obj);
    SharpsteelLegsAShow(obj);
    SharpsteelLegsBShow(obj);
    SharpsteelPartsLow(obj);
    SharpsteelBuckets24();
    SharpsteelLeap(obj);
}

/* (loc_482A8) Off the screen, state $24, still, the limbs' slots the boss itself, the heads
 * harmless. */
static void SharpsteelOffStart(uint16_t obj)
{
    wr16(obj + 4, 0x24);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    SharpsteelHeadsSafe(obj);
    SharpsteelOff(obj);
}

/* (loc_48298) Off the screen for $1F frames (a random word read, then replaced by $F). */
static void SharpsteelOffWait(uint16_t obj)
{
    uint16_t n = rd16(v_random);
    n = 0xF;
    n += 0x10;
    wr16(obj + 0x11C, n);
    SharpsteelOffStart(obj);
}

/* $048246. State $22, the leap (falling $4000 a frame more, from y $160 once, 4 sparks
 * (FourSparksBucket, bucket 96) at (x, $150) with the shots' priority 0, sound $4D) to y $200, then
 * off the screen. */
void SharpsteelLeap(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0x14) - 0x200) >= 0) {
        SharpsteelOffStart(obj);
        return;
    }
    wr32(obj + 0xDC, rd32(obj + 0xDC) + 0x4000);
    if (!rd16(obj + 0x11E) && (int16_t)(rd16(obj + 0x14) - 0x160) >= 0) {
        wr16(obj + 0x11E, rd16(obj + 0x11E) + 1);
        wr16(v_shotPriority, 0);
        FourSparksBucket(96, rd16(obj + 0x10), 0x150);
        wr16(v_shotPriority, 0x8000);
        QueueSoundUnless2(0x4D);
    }
    SharpsteelAnimatePlace(0x048C90, obj);
}

/* (loc_482E2) The drop back onto the carrier, state 6, the script's start, the foot at
 * ($120, $190), the body's angle 0, the limbs' slots $C6E0, -$80000 up, the tint from -$1C up
 * by 1, the claws closed, the parts' bit 15 clear, the claws' buckets 24, the shards, sound
 * $4C. */
static void SharpsteelDropStart(uint16_t obj)
{
    wr16(obj + 4, 6);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0xD0, 0x120);
    wr16(obj + 0xD4, 0x190);
    wr16(obj + 0x56, 0);
    wr16(obj + 0x48, 0xC6E0);
    wr16(obj + 0x4A, 0xC6E0);
    wr32(obj + 0xD8, 0);
    wr32(obj + 0xDC, 0xFFF80000);
    wr16(obj + 0x35E, 0xFFE4);
    wr16(obj + 0x3BC, 1);
    wr16(obj + 0x3BE, 1);
    SharpsteelClawsClosed(obj);
    SharpsteelPartsLow(obj);
    SharpsteelBuckets24();
    SharpsteelShards();
    QueueSoundUnless2(0x4C);
    SharpsteelDropRise(obj);
}

/* (loc_482CA) Back, +$35C counting, left, the hop from the carrier, run out, 6 to 9 more and
 * the drop. */
static void SharpsteelReturn(uint16_t obj)
{
    wr16(obj + 0x35C, rd16(obj + 0x35C) - 1);
    if ((int16_t)rd16(obj + 0x35C) >= 0) {
        SharpsteelDropStart(obj);
        return;
    }
    wr16(obj + 0x35C, (uint16_t)((rd8(v_random) & 3) + 6));
    SharpsteelHopStart(obj);
}

/* $0482C2. State $24, +$11C frames off the screen, then back. */
void SharpsteelOff(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) return;
    SharpsteelReturn(obj);
}

/* $048346. State 6, rising ($1400 a frame less) to the top, then the script's start, the
 * body's angle $100, the claws closed, the parts' bit 15, the heads harmful. */
void SharpsteelDropRise(uint16_t obj)
{
    wr32(obj + 0xDC, rd32(obj + 0xDC) + 0x1400);
    if ((int32_t)rd32(obj + 0xDC) < 0) {
        SharpsteelAnimatePlace(0x048C1E, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x56, 0x100);
    SharpsteelClawsClosed(obj);
    SharpsteelPartsHigh(obj);
    SharpsteelHeadsHarm(obj);
    SharpsteelDropFall(obj);
}

/* $04837A. State 8, falling ($2000 a frame more) to $20 above the carrier, then the script's
 * start, +$11E 0, both planes shaken by 8 and 4, sound $2F, the carrier pushed down $20000
 * (its +$58 2), the boss thrown toward x $B0 from the carrier's x (the difference over 32)
 * and up -$28000. */
void SharpsteelDropFall(uint16_t obj)
{
    wr32(obj + 0xDC, rd32(obj + 0xDC) + 0x2000);
    uint16_t floor = (uint16_t)(rd16(CARRIER + 0x14) - 0x20);
    if ((int16_t)(floor - rd16(obj + 0xD4)) < 0) {
        SharpsteelAnimatePlace(0x048C2C, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x11E, 0);
    wr16(v_shakeLevelA, 8);
    wr16(v_shakeLevelB, 4);
    QueueSoundUnless2(0x2F);
    wr32(CARRIER + 0x1C, 0x20000);
    wr16(CARRIER + 0x58, 2);
    uint32_t d0 = (uint16_t)(0xB0 - rd16(CARRIER + 0x10));
    d0 <<= 16;
    wr32(obj + 0xD8, (uint32_t)((int32_t)d0 >> 5));
    wr32(obj + 0xDC, 0xFFFD8000);
    SharpsteelBounce(obj);
}

/* $0483EA. State $A, the bounce (falling $3A00 a frame more, from y $160 once, the dust
 * (FourSparks) at (x, $150), sound $4C) to y $240, then off the screen. */
void SharpsteelBounce(uint16_t obj)
{
    wr32(obj + 0xDC, rd32(obj + 0xDC) + 0x3A00);
    if (!rd16(obj + 0x11E) && (int16_t)(rd16(obj + 0xD4) - 0x160) >= 0) {
        wr16(obj + 0x11E, rd16(obj + 0x11E) + 1);
        FourSparks(rd16(obj + 0x10), 0x150);
        QueueSoundUnless2(0x4C);
    }
    if ((int16_t)(rd16(obj + 0xD4) - 0x240) >= 0) {
        SharpsteelOffWait(obj);
        return;
    }
    SharpsteelAnimatePlace(0x048C3A, obj);
}

/* (loc_48430) The hop back from above, state $26, the jump set. */
static void SharpsteelHopStart(uint16_t obj)
{
    wr16(obj + 4, 0x26);
    SharpsteelJumpSet(obj);
    SharpsteelHop(obj);
}

/* $048484. Nothing. */
void SharpsteelNothing(void)
{
}

/* $04843A. State $26, the height down $22000 a frame to the carrier (SharpsteelNothing from
 * $60 up), then $20 frames, +$E1 $10. */
void SharpsteelHop(uint16_t obj)
{
    wr32(obj + 0x2FC, rd32(obj + 0x2FC) - 0x22000);
    if ((int32_t)rd32(obj + 0x2FC) >= 0) {
        if ((int16_t)(rd16(obj + 0x2FC) - 0x60) >= 0) SharpsteelNothing();
        SharpsteelAnimateStand(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x11C, 0x20);
    wr8(obj + 0xE1, 0x10);
    SharpsteelHopLand(obj);
}

/* $04846E. State $28, +$11C frames standing, then the idle. */
void SharpsteelHopLand(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) < 0) {
        SharpsteelIdleStart(obj);
        return;
    }
    SharpsteelAnimateStand(obj);
}

/* $0484E4. State $2C (the carry, reached by no code that runs), the parts placed while the
 * part +$314 is $38 or more under the carrier's y, then both planes shaken by 8 and 2, bit 0
 * of the carrier's +$5A, its fall 0 and its x speed $8000, the boss's $A000, both the other
 * way from x $120 on. */
void SharpsteelCarryWait(uint16_t obj)
{
    if ((int16_t)((uint16_t)(rd16(obj + 0x314) - rd16(CARRIER + 0x14)) - 0x38) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(v_shakeLevelA, 8);
        wr16(v_shakeLevelB, 2);
        set8(CARRIER + 0x5A, 0);
        wr32(CARRIER + 0x1C, 0);
        wr32(CARRIER + 0x18, 0x8000);
        wr32(obj + 0x18, 0xA000);
        if ((int16_t)(rd16(obj + 0x10) - 0x120) >= 0) {
            wr32(obj + 0x18, (uint32_t)-(int32_t)rd32(obj + 0x18));
            wr32(CARRIER + 0x18, (uint32_t)-(int32_t)rd32(CARRIER + 0x18));
        }
        SharpsteelCarry(obj);
        return;
    }
    SharpsteelAngles(obj);
    SharpsteelPlace(obj);
}

/* $048534. State $2E, falling $1200 a frame more, the carrier $30 above the part +$314, the
 * carrying script, at its flags bit 0, bit 1 of the carrier's +$5A, +$11E 0, $A000 more
 * down, $15000 the way faced. */
void SharpsteelCarry(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x1200);
    if (!bit8(obj + 0x23E, 0)) {
        wr16(CARRIER + 0x14, (uint16_t)(rd16(obj + 0x314) - 0x30));
        SharpsteelAnimatePlace(0x048C9E, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    set8(CARRIER + 0x5A, 1);
    wr16(obj + 0x11E, 0);
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0xA000);
    uint32_t vx = 0x15000;
    if ((int16_t)rd16(obj + 0x18) < 0) vx = (uint32_t)-(int32_t)vx;
    wr32(obj + 0x18, vx);
    SharpsteelCarryFly(obj);
}

/* $048582. State $30, bobbing with the carrying script to its end, then the script's start,
 * the flags 0, 3 drops. */
void SharpsteelCarryFly(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x58) >= 0) {
        SharpsteelBob(obj);
        SharpsteelAnimatePlace(0x048C9E, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x23E, 0);
    wr16(obj + 0x11C, 3);
    SharpsteelCarryDrop(obj);
}

/* $0485AE. State $32, the dropping script, its flags bit 1 the shells, bit 0 the script
 * again and a drop less (none left, the fall), toward the player, bobbing. */
void SharpsteelCarryDrop(uint16_t obj)
{
    if (bit8(obj + 0x23E, 1)) SharpsteelShells(obj);
    if (bit8(obj + 0x23E, 0)) {
        wr16(obj + 0x58, 0);
        wr16(obj + 0xC, 0xFFFF);
        wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
        if ((int16_t)rd16(obj + 0x11C) < 0) {
            wr16(obj + 4, rd16(obj + 4) + 2);
            SharpsteelCarryFall(obj);
            return;
        }
    }
    SharpsteelSteerX(obj);
    SharpsteelBob(obj);
    SharpsteelAnimatePlace(0x048CBA, obj);
}

/* $0485E8. State $34, falling $2000 a frame more to y $200, then back. */
void SharpsteelCarryFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x2000);
    if ((int16_t)(rd16(obj + 0x14) - 0x200) >= 0) {
        SharpsteelReturn(obj);
        return;
    }
    SharpsteelAnimatePlace(0x048CBA, obj);
}

/* (loc_48F62, in Sharpsteel) The defeat, the sound countdown 1, not started, the timer
 * stopped, the spawn delay 8, the flash, every object harmless, state $1E, hidden, $80
 * frames, the 14 slots after the boss pieces (type $3BC, bits 1-3 of +2, numbered at +$48),
 * each after Random, thrown $12000 and 0 to 1.5 more (the random's high word's half in the
 * fraction) and up or down 0 to $F over 4 by turns. */
void SharpsteelDefeatStart(uint16_t obj)
{
    wr8(v_soundCountdown, 1);
    wr16(obj + 8, 0);
    set8(v_timerStop, 0);
    wr16(v_spawnDelay, 8);
    wr8(v_flashFlags, 2);
    ObjectsHarmless();
    wr16(obj + 4, 0x1E);
    wr16(obj + 2, 0);
    wr16(obj + 0x48, 0x80);
    uint16_t slot = obj, n = 0;
    for (int k = 0; k < 14; k++) {
        uint32_t d0 = Random();
        slot += 0x60;
        wr16(slot, 0x3BC);
        set8(slot + 2, 1);
        set8(slot + 2, 3);
        set8(slot + 2, 2);
        wr16(slot + 0x48, (uint16_t)k);
        d0 = (d0 & 0xFFFF0000u) | (rd8(v_random) & 3);
        d0 = (d0 << 16) | (d0 >> 16);
        d0 = (uint32_t)((int32_t)d0 >> 1);
        d0 += 0x12000;
        wr32(slot + 0x18, d0);
        uint16_t w = rd8(v_random) & 0xF;
        n++;
        if (!(n & 1)) w = (uint16_t)-w;
        d0 = (d0 & 0xFFFF0000u) | w;
        d0 = (d0 << 16) | (d0 >> 16);
        d0 = (uint32_t)((int32_t)d0 >> 2);
        wr32(slot + 0x1C, d0);
    }
}
