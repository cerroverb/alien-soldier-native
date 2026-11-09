/* Stage 2's ring of orbs (type $190, from $C620), eight plain sprites (types $10, from $C680)
 * placed on a ring that spins (+$4C, 24-bit 8.8), tilts (+$54) and rolls (+$5C), bobbing up
 * and down, drifting across the arena and firing aimed shots, dead, the orbs fly off as
 * sparks. Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE 0x01B514u              /* words, by the angle from +0, the other axis from -$80 */
#define ORBS 0xC680u                /* the eight orbs, $60 apart */
#define BOB_SPEED 0xC6DCu           /* long, the ring's up and down speed (the first orb's +$5C) */
#define RING_ANGLE 0xC66Cu          /* word, the root's angle (its +$4C's whole part) */
#define SOUND_WAIT 0x9400u          /* word, frames to the next tick */
#define SOUND_WAITS 0x033F7Au       /* 5 words, the tick's period by the spin's speed */
#define STATES 0x034184u            /* the states' table, word offsets, each from itself */
#define JOBS 0x034266u              /* the job list the ring starts */

/* $033F30. Type $190, its death, its state (the table at $34184), the tick, past state 2 the
 * spin, the orbs placed, the bob, the hit's shake. */
void OrbRing(uint16_t obj)
{
    OrbRingDeath(obj);
    OrbRingState(obj);
    OrbRingSound(obj);
    if (rd16(O(obj, 4)) <= 2) return;
    OrbRingSpin(obj);
    OrbRingPlace(obj);
    OrbRingBob(obj);
    OrbRingHit(obj);
}

/* $033F56. Spinning (+$50's whole part), the tick, the sound $54 every period of the table by
 * the speed. */
void OrbRingSound(uint16_t obj)
{
    if (!rd16(O(obj, 0x50))) return;
    wr16(SOUND_WAIT, (uint16_t)(rd16(SOUND_WAIT) - 1));
    if ((int16_t)rd16(SOUND_WAIT) >= 0) return;
    uint16_t d0 = (uint16_t)(rd16(O(obj, 0x50)) * 2);
    wr16(SOUND_WAIT, rom16(SOUND_WAITS + d0));
    QueueSoundUnless2(0x54);
}

/* $033F84. Past state 2, with no flash under way and v_bossHealth 0, state 2, no speed, each
 * orb a spark $160 flying 16 times its angle's sines (the art $E95DC), two rings of
 * explosions, the sound $BC, the shake 4. d2, the last orb's sine index. */
void OrbRingDeath(uint16_t obj)
{
    if (rd16(O(obj, 4)) <= 2) return;
    if (bit8(v_flashFlags, 1)) return;
    if (rd16(v_bossHealth)) return;
    wr16(O(obj, 4), 2);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    uint16_t a0 = ORBS;
    for (int i = 0; i < 8; i++) {
        uint16_t d2 = (uint16_t)((uint16_t)(rd16(O(a0, 0x4C)) + rd16(O(obj, 0x4C))) * 2);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
        int32_t d0 = (int16_t)rom16(SINE + (uint32_t)(int32_t)(int16_t)d2);
        int32_t d1 = (int16_t)rom16(SINE + (uint32_t)(int32_t)(int16_t)(uint16_t)(d2 - 0x80));
        wr32(O(a0, 0x18), (uint32_t)(d0 << 4));
        wr32(O(a0, 0x1C), (uint32_t)(d1 << 4));
        wr32(O(a0, 8), 0xE95DC);
        Spark160(a0);
        a0 = O(a0, 0x60);
    }
    ExplosionRing8(obj, 3, 0);
    ExplosionRing8(obj, 4, 0x20);
    QueueSoundUnless2(0xBC);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, rd16(v_shakeLevelA));
}

/* $034028. Hit (bit 6 of +$22, cleared), the shake 4. */
void OrbRingHit(uint16_t obj)
{
    if (!bit8(O(obj, 0x22), 6)) return;
    clr8(O(obj, 0x22), 6);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, rd16(v_shakeLevelA));
}

/* $034040. The spin (+$4C) by its speed (+$50) and the tilt (+$54) by its (+$58), both kept
 * to 24 bits, tilting, the roll (+$5C, a byte) by its speed (+$5E). From state $A, the drift
 * a quarter of the spin's speed the way it goes, turned back outside x $140-$1A0. */
void OrbRingSpin(uint16_t obj)
{
    wr32(O(obj, 0x4C), (rd32(O(obj, 0x4C)) + rd32(O(obj, 0x50))) & 0xFFFFFFu);
    wr32(O(obj, 0x54), (rd32(O(obj, 0x54)) + rd32(O(obj, 0x58))) & 0xFFFFFFu);
    if (rd32(O(obj, 0x58))) {
        wr16(O(obj, 0x5C), (uint16_t)(rd16(O(obj, 0x5C)) + rd16(O(obj, 0x5E))));
        wr16(O(obj, 0x5C), rd16(O(obj, 0x5C)) & 0xFF);
    }
    if (rd16(O(obj, 4)) < 0xA) return;
    int32_t d0 = (int32_t)rd32(O(obj, 0x50)) >> 2;
    if ((int32_t)rd32(O(obj, 0x18)) < 0) d0 = -d0;
    wr32(O(obj, 0x18), (uint32_t)d0);
    uint16_t x = rd16(O(obj, 0x10));
    if (x >= 0x140 && x <= 0x1A0) return;
    wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    wr32(O(obj, 0x10), rd32(O(obj, 0x10)) + rd32(O(obj, 0x18)));
}

/* $0340B0. The bob, its speed (BOB_SPEED, when set) into +$1C, reversed when that reaches
 * -$8000 either way. */
void OrbRingBob(uint16_t obj)
{
    if (!rd32(BOB_SPEED)) return;
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + rd32(BOB_SPEED));
    int32_t d0 = (int32_t)rd32(O(obj, 0x1C));
    if (d0 >= 0) d0 = -d0;
    if (d0 != (int32_t)0xFFFF8000) return;
    wr32(BOB_SPEED, (uint32_t)-(int32_t)rd32(BOB_SPEED));
}

/* $0340DA. The orbs placed, each at its angle (+$4C) plus the ring's on a circle of its radius
 * (+$4A), the circle tilted (+$54, its depth into the orb's +$20 above the root's) and rolled
 * (+$5C), about the root's position (longs). d2, the last orb's y. */
void OrbRingPlace(uint16_t obj)
{
    uint16_t a0 = ORBS;
    uint32_t d2 = reg_d2;
    for (int i = 0; i < 8; i++) {
        uint16_t d0 = (uint16_t)((uint16_t)(rd16(O(a0, 0x4C)) + rd16(O(obj, 0x4C))) & 0xFF) * 2;
        int32_t d1 = (int16_t)rom16(SINE + d0);
        d2 = (uint32_t)(int32_t)(int16_t)rom16(SINE + (uint32_t)(int32_t)(int16_t)(uint16_t)(d0 - 0x80));
        int16_t radius = (int16_t)rd16(O(a0, 0x4A));
        d1 *= radius;
        d2 = (uint32_t)((int32_t)d2 * radius);
        d2 = (d2 >> 16) | (d2 << 16);
        uint16_t d5 = (uint16_t)d2;
        uint16_t d3 = (uint16_t)(rd16(O(obj, 0x54)) * 2);
        int16_t d4 = (int16_t)rom16(SINE + (uint32_t)(int32_t)(int16_t)(uint16_t)(d3 - 0x80));
        d2 = (uint32_t)((int32_t)(int16_t)d2 * d4);
        d2 <<= 2;
        d4 = (int16_t)rom16(SINE + d3);
        int32_t depth = (int16_t)d5 * d4;
        uint8_t depth8 = (uint8_t)(((uint32_t)depth >> 16) & 0xFF);
        wr8(O(a0, 0x20), (uint8_t)(depth8 + rd8(O(obj, 0x20))));
        int16_t sx = (int16_t)((uint32_t)d1 >> 16), sy = (int16_t)(d2 >> 16);
        d0 = (uint16_t)(rd16(O(obj, 0x5C)) * 2);
        int32_t c = (int16_t)rom16(SINE + d0), s = (int16_t)rom16(SINE + (uint32_t)(int32_t)(int16_t)(uint16_t)(d0 - 0x80));
        int32_t rx = ((sx * c) - (sy * s)) << 2;
        int32_t ry = ((sx * s) + (sy * c)) << 2;
        uint32_t px = (uint32_t)rx + rd32(O(obj, 0x10)), py = (uint32_t)ry + rd32(O(obj, 0x14));
        wr32(O(a0, 0x10), px);
        wr32(O(a0, 0x14), py);
        d2 = py;
        a0 = O(a0, 0x60);
    }
    reg_d2 = d2;
}

/* $034178. The ring's state, the table at $34184, word offsets from each entry. */
void OrbRingState(uint16_t obj)
{
    BossStateRel(obj, STATES);
}

/* $034198. State 0, the root's art, words and boxes at ($200, $118), v_bossHealth 0, the flash
 * flags 6, the eight orbs' arts, words and boxes, each $20 of angle on at the radius $BC,
 * rising $8000 a frame, the bob $800, state 4, the job list at $34266 started. */
void OrbRingInit(uint16_t obj)
{
    wr32(O(obj, 8), 0xEB592);
    wr16(O(obj, 0xE), 0xB00);
    wr16(O(obj, 2), 0xCC00);
    wr8(O(obj, 0x20), 0x40);
    wr16(O(obj, 0x10), 0x200);
    wr16(O(obj, 0x14), 0x118);
    wr32(O(obj, 0x28), 0xF010F010);
    wr8(O(obj, 0x21), 0x50);
    wr16(O(obj, 0x26), 2);
    wr16(v_bossHealth, 0);
    wr16(O(obj, 0x24), 0x28);
    wr8(v_flashFlags, 6);
    wr8(O(obj, 0x23), 0x80);
    uint16_t a0 = ORBS, d6 = 0;
    for (int i = 0; i < 8; i++) {
        wr16(a0, 0x10);
        wr32(O(a0, 8), 0xEB5B0);
        wr16(O(a0, 0xE), 0xB00);
        wr16(O(a0, 2), 0xCC00);
        wr8(O(a0, 0x21), 0x50);
        wr16(O(a0, 0x26), 2);
        wr32(O(a0, 0x28), 0xFC04FC04);
        wr8(O(a0, 0x23), 0x10);
        wr16(O(a0, 0x4C), d6);
        wr16(O(a0, 0x4A), 0xBC);
        d6 = (uint16_t)(d6 + 0x20);
        a0 = O(a0, 0x60);
    }
    wr32(O(obj, 0x1C), 0xFFFF8000);
    wr32(BOB_SPEED, 0x800);
    wr16(O(obj, 4), 4);
    uint32_t list = JOBS;
    NextJob(&list);
}

/* $034270. State 2, the object's type cleared. */
void OrbRingNone(uint16_t obj)
{
    wr16(obj, 0);
}

/* $034274. State 4, once no job runs, the tilt $C0, the spin $40000 a frame, the roll 2, left
 * $10000 a frame, state 6. */
void OrbRingStart(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(O(obj, 0x54), 0xC0);
    wr32(O(obj, 0x50), 0x40000);
    wr16(O(obj, 0x5E), 2);
    wr32(O(obj, 0x18), 0xFFFF0000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03429E. State 6, once past x $1C0, the health $1E00, the flash flags cleared, state 8. */
void OrbRingArrive(uint16_t obj)
{
    if (rd16(O(obj, 0x10)) >= 0x1C0) return;
    wr16(v_bossHealthMax, 0x1E00);
    wr16(v_bossHealth, 0x1E00);
    wr8(v_flashFlags, 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0342BE. State 8, once past x $180, the tilt's speed $8000, state $A. */
void OrbRingTilt(uint16_t obj)
{
    if (rd16(O(obj, 0x10)) >= 0x180) return;
    wr32(O(obj, 0x58), 0x8000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0342D6. State $A, state $C for a random 0-$3F frames (plus $40 on an easy game, never
 * ran). */
void OrbRingWait(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), rd16(v_random) & 0x3F);
    if (rd16(v_difficulty)) return;
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + 0x40));
}

/* $0342F6. State $C, the counter, over, an aimed shot ($8004, from (-$18, 0)) at the player
 * and state $A. With the tilt at 0, the roll's direction flipped (bit 0 of +$4A), no tilting,
 * state $E. */
void OrbRingFire(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        uint32_t dy = 0, a0;
        uint16_t d6 = AngleToPlayer(obj, &dy, &a0);
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) return;
        AimedShotDefault(slot, obj, 0xFFE8, 0, 0x8004, d6);
        wr16(O(obj, 4), 0xA);
    }
    if (rd32(O(obj, 0x54))) return;
    wr8(O(obj, 0x4A), rd8(O(obj, 0x4A)) ^ 1);
    wr32(O(obj, 0x58), 0);
    wr16(O(obj, 4), 0xE);
}

/* $034340. State $E, the spin slowed $800 a frame, at 0, state $10, and (not on an easy
 * game) $20 frames and an aimed shot ($8004) from each orb at its angle plus the ring's. */
void OrbRingSlow(uint16_t obj)
{
    wr32(O(obj, 0x50), rd32(O(obj, 0x50)) - 0x800);
    if (rd32(O(obj, 0x50))) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (!rd16(v_difficulty)) return;
    wr16(O(obj, 0x48), 0x20);
    uint16_t orb = ORBS;
    for (int i = 0; i < 8; i++) {
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) break;
        uint16_t d6 = (uint16_t)((uint16_t)(rd16(O(orb, 0x4C)) + rd16(RING_ANGLE)) & 0xFF) * 2;
        AimedShotDefault(slot, orb, 0, 0, 0x8004, d6);
        orb = O(orb, 0x60);
    }
}

/* $03439C. State $10, the counter, then state $12. */
void OrbRingPause(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0343AA. State $12, the spin sped up $800 a frame, at $40000, the tilt's speed $8000 and
 * state $A. */
void OrbRingSpeedUp(uint16_t obj)
{
    wr32(O(obj, 0x50), rd32(O(obj, 0x50)) + 0x800);
    if (rd32(O(obj, 0x50)) < 0x40000u) return;
    wr32(O(obj, 0x58), 0x8000);
    wr16(O(obj, 4), 0xA);
}
