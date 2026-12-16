/* The first boss of stage 13 (type $3B8, from $C620), a core with six pods on rings about it
 * (the parts from $C680, kinds 2 and 4 in +$48), drifting with the camera on it, closing its
 * pods to approach the player and opening them to fire, shots from two pods (kind 6, each
 * splitting into eight), a spray of small shots (kind 8), or a volley. Alien Soldier's
 * instructions, routine by routine. */
#include "game.h"

#define CORE 0xC620u                /* the core's slot, its pods at +$60 to +$240 */
#define POD(i) ((uint16_t)(0xC680u + 0x60u * (i)))
#define GLOW_INDEX 0x9400u          /* word, the glow's colour pair, times 2 (0-$12) */
#define BOSS_GONE 0x9416u           /* word, 1 once the boss is dead, its shots vanish */
#define HSCROLL_80 0xE480u          /* the H-scroll table's entries from line $20 */
#define GLOW_A 0x031FF8u            /* $10 longs by angle (times 4), a shot's x speed... */
#define GLOW_B 0x032038u            /* ...its y speed... */
#define START_X 0x032078u           /* ...its start's x offset... */
#define START_Y 0x0320B8u           /* ...and y offset from the pod */
#define RING_ATTRS 0x0320F8u        /* $10 words by angle, the ring's and shots' attributes */
#define RING_ARTS 0x032118u         /* $10 longs, the ring's arts */
#define SHOT_ARTS 0x0322C8u         /* $10 longs, the shots' arts */
#define PODS_RADII 0x031682u        /* 6 words, the pods' radii */

/* $0314C2. Type $3B8, by its kind (+$48, the table at $314CE). */
void Orbiter(uint16_t obj)
{
    uint16_t kind = rd16(O(obj, 0x48));
    call_object(0x0314CEu + kind + (uint32_t)(int32_t)(int16_t)rom16(0x0314CEu + kind), obj);
}

/* $031540. Every fourth frame, the next of ten colour pairs (GLOW_INDEX, the tables at $3156C
 * and $31580) into the palette's words $66 and $68. */
void OrbiterGlow(uint16_t obj)
{
    /* charged by instruction (the 68000's times), move.w, andi.w, bne.w, move.w, addq.w,
     * cmpi.w, bcs.s, clr.w, move.w three times, rts */
    (void)obj;
    if (rd16(v_gameFrames) & 3) { cpu_charge_insn(12 + 8 + 10 + 16); return; }
    uint16_t i = (uint16_t)(rd16(GLOW_INDEX) + 2);
    cpu_charge_insn(12 + 8 + 12 + 12 + 4 + 8 + (i >= 0x14 ? 8 + 4 : 10) + 12 + 24 + 24 + 16);
    if (i >= 0x14) i = 0;
    wr16(GLOW_INDEX, i);
    wr16(v_palette + 0x66, rom16(0x03156Cu + i));
    wr16(v_palette + 0x68, rom16(0x031580u + i));
}

/* $0314D8. The core, the flash, the glow, dead (v_bossHealth 0) before state $2E, state $2E
 * with the timer stopped and BOSS_GONE, then its state (the table at $3150E). */
void OrbiterCore(uint16_t obj)
{
    /* charged by instruction (the 68000's times), jsr, bsr.w, cmpi.w, bcc.s, tst.w, bne.s,
     * bset, move.w, move.w, then the jump (44) */
    cpu_charge_insn(20);
    FlashColoursDefault();
    cpu_charge_insn(18);
    OrbiterGlow(obj);
    uint32_t c = 16;
    if (rd16(O(obj, 4)) >= 0x2E) c += 10;
    else if (rd16(v_bossHealth)) c += 8 + 12 + 10;
    else {
        set8(v_timerStop, 0);
        wr16(BOSS_GONE, 1);
        wr16(O(obj, 4), 0x2E);
        c += 8 + 12 + 8 + 20 + 16 + 16;
    }
    cpu_charge_insn(c + 44);
    BossStateRel(obj, 0x03150E);
}

/* $03171C. The camera on the core, x $2C0 less its x, y its y less $C0. */
void OrbiterCamera(uint16_t obj)
{
    wr16(v_camX, (uint16_t)(0x2C0 - rd16(O(obj, 0x10))));
    wr16(v_camY, (uint16_t)(rd16(O(obj, 0x14)) - 0xC0));
}

/* $031594. State 0, BOSS_GONE off, at ($200, $E0), the camera on it, once no job runs, plane A
 * by tables, $18 hit points, the box, the map ($316AE), and the six pods set up from the
 * tables at $31676 (angle, in +$46 too), $31682 (radius), $3168E (the one each turns on),
 * $3169A (the kind) and $316A6 (the art by kind). */
void OrbiterInit(uint16_t obj)
{
    wr16(BOSS_GONE, 0);
    wr16(O(obj, 0x14), 0xE0);
    wr16(O(obj, 0x10), 0x200);
    OrbiterCamera(obj);
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr8(v_scrollModeA, 4);
    wr8(O(obj, 0x21), 0x50);
    wr8(O(obj, 0x23), 0x98);
    wr16(O(obj, 0x24), 0x18);
    wr16(O(obj, 2), 0x4C00);
    wr32(O(obj, 0x2C), 0xE020E020);
    wr32(O(obj, 0x28), 0xD030D030);
    wr16(O(obj, 0x26), 0x8C);
    DrawChunks(0x316AE);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    uint16_t pod = obj;
    for (int i = 5; i >= 0; i--) {
        pod = O(pod, 0x60);
        wr16(O(pod, 0x10), rd16(O(obj, 0x10)));
        wr16(O(pod, 0x14), rd16(O(obj, 0x14)));
        wr16(O(pod, 2), 0xCC00);
        wr16(pod, 0x3B8);
        wr16(O(pod, 0xE), 0x6300);
        wr8(O(pod, 0x20), 0x30);
        wr8(O(pod, 0x21), 0xC0);
        wr8(O(pod, 0x23), 0x10);
        wr32(O(pod, 0x2C), 0xFC04FC04);
        wr32(O(pod, 0x28), 0xF010F010);
        wr16(O(pod, 0x26), 0x3C);
        wr16(O(pod, 0x40), rom16(0x031676u + 2 * i));
        wr16(O(pod, 0x46), rd16(O(pod, 0x40)));
        wr16(O(pod, 0x42), rom16(PODS_RADII + 2 * i));
        wr16(O(pod, 0x44), rom16(0x03168Eu + 2 * i));
        uint16_t kind = rom16(0x03169Au + 2 * i);
        wr16(O(pod, 0x48), kind);
        wr32(O(pod, 8), rom32(0x0316A6u + (uint16_t)((kind - 2) << 1)));
    }
}

/* $0316F8. Drifting round, the angle +$40 on by 8, the speeds 4 times its sines. */
void OrbiterDrift(uint16_t obj)
{
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) + 8) & 0x1FE);
    uint16_t sy;
    uint16_t sx = SineXY(rd16(O(obj, 0x40)), &sy);
    wr32(O(obj, 0x18), (uint32_t)((int32_t)(int16_t)sx << 2));
    wr32(O(obj, 0x1C), (uint32_t)((int32_t)(int16_t)sy << 2));
}

/* $031768. A pod's angle on by `d`. */
void PodTurn(uint16_t pod, uint16_t d)
{
    wr16(O(pod, 0x40), (uint16_t)(rd16(O(pod, 0x40)) + d) & 0x1FE);
}

/* $031774. A ring pod's angle and its own (+$46) on by `d`. */
void PodTurn2(uint16_t pod, uint16_t d)
{
    wr16(O(pod, 0x40), (uint16_t)(rd16(O(pod, 0x40)) + d) & 0x1FE);
    wr16(O(pod, 0x46), (uint16_t)(rd16(O(pod, 0x46)) + d) & 0x1FE);
}

/* $031736. The four pods on by `d`, the two ring pods ($C740, $C860) by `d2`. */
void OrbiterTurn(uint16_t obj, uint16_t d, uint16_t d2)
{
    (void)obj;
    PodTurn(POD(0), d);
    PodTurn(POD(1), d);
    PodTurn(POD(3), d);
    PodTurn(POD(4), d);
    PodTurn2(POD(2), d2);
    PodTurn2(POD(5), d2);
}

/* $03178A. The pods drawn in, each radius down by 8 to 0. */
void OrbiterPodsIn(uint16_t obj)
{
    (void)obj;
    for (int i = 0; i < 6; i++) {
        if (!rd16(O(POD(i), 0x42))) continue;
        wr16(O(POD(i), 0x42), (uint16_t)(rd16(O(POD(i), 0x42)) - 8));
    }
}

/* $0317A8. The pods let out, each radius up by 8 to its table's. d2, the last radius read. */
void OrbiterPodsOut(uint16_t obj)
{
    (void)obj;
    uint16_t r = 0;
    for (int i = 5; i >= 0; i--) {
        uint16_t pod = POD(5 - i);
        r = rom16(PODS_RADII + 2 * i);
        if (r == rd16(O(pod, 0x42))) continue;
        wr16(O(pod, 0x42), (uint16_t)(rd16(O(pod, 0x42)) + 8));
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | r;
}

/* $0317D2. The pods lined up on the first's angle, the first three (and the ring's own) on it,
 * the other three a half turn on. */
void OrbiterAlign(uint16_t obj)
{
    (void)obj;
    uint16_t a = rd16(O(POD(0), 0x40)), b = (uint16_t)(a + 0x100) & 0x1FE;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | a;
    wr16(O(POD(1), 0x40), a);
    wr16(O(POD(2), 0x40), a);
    wr16(O(POD(2), 0x46), a);
    wr16(O(POD(3), 0x40), b);
    wr16(O(POD(4), 0x40), b);
    wr16(O(POD(5), 0x40), b);
    wr16(O(POD(5), 0x46), b);
}

/* $0316C4. State 2, drifting in from the right at 2 a frame, the pods turning, at x $160,
 * the boss message, state 4. */
void OrbiterEnter(uint16_t obj)
{
    OrbiterDrift(obj);
    OrbiterTurn(obj, 0xC, 0x10);
    wr16(O(obj, 0x18), (uint16_t)(rd16(O(obj, 0x18)) - 2));
    OrbiterCamera(obj);
    if (rd16(O(obj, 0x10)) >= 0x160) return;
    MessageStart(3);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0317FE. State 4, drifting until the stage timer is set, then the flash off, +$23 bit 4 off,
 * $20 frames (state 6). */
void OrbiterArrive(uint16_t obj)
{
    OrbiterDrift(obj);
    OrbiterTurn(obj, 0xC, 0x10);
    OrbiterCamera(obj);
    if (rd16(v_stageTimer)) return;
    wr8(v_flashFlags, 0);
    wr8(O(obj, 0x23), rd8(O(obj, 0x23)) & 0xEF);
    wr16(O(obj, 0x4A), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* loc_3184C, one of the 8 places at $3188C chosen at random (+$54), the speeds' changes to
 * reach it in $80 frames (+$4C, +$50, the distance times $200), state 8 */
static void orbiter_aim(uint16_t obj)
{
    uint16_t i = (uint16_t)(Random() & 0x1C);
    wr16(O(obj, 0x54), i);
    int32_t dx = (int16_t)(rom16(0x03188Cu + i) - rd16(O(obj, 0x10)));
    wr32(O(obj, 0x4C), (uint32_t)((dx << 16) >> 7));
    int32_t dy = (int16_t)(rom16(0x03188Eu + i) - rd16(O(obj, 0x14)));
    wr32(O(obj, 0x50), (uint32_t)((dy << 16) >> 7));
    wr16(O(obj, 0x4A), 0x80);
    wr16(O(obj, 4), 8);
}

/* $031830. State 6, drifting $20 frames, then aimed at a place. */
void OrbiterPause(uint16_t obj)
{
    OrbiterDrift(obj);
    OrbiterTurn(obj, 0xC, 0x10);
    OrbiterCamera(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    orbiter_aim(obj);
}

/* $0318AC. State 8, the pods out, drifting, the speeds changed towards the place for $80
 * frames, then $1C frames (state $A). */
void OrbiterApproach(uint16_t obj)
{
    OrbiterPodsOut(obj);
    OrbiterDrift(obj);
    OrbiterTurn(obj, 0xC, 0x10);
    OrbiterCamera(obj);
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + rd32(O(obj, 0x4C)));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + rd32(O(obj, 0x50)));
    OrbiterCamera(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0x1C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* the ring pods' angle words, their +$40 and their own +$46 */
static void pods_angles_rings(uint16_t a)
{
    wr16(O(POD(2), 0x40), a);
    wr16(O(POD(2), 0x46), a);
    wr16(O(POD(5), 0x40), a);
    wr16(O(POD(5), 0x46), a);
}

/* the pods' angle words, the four pods' +$40 and the ring pods' +$40 and +$46 */
static void pods_angles_all(uint16_t a)
{
    wr16(O(POD(0), 0x40), a);
    wr16(O(POD(1), 0x40), a);
    pods_angles_rings(a);
    wr16(O(POD(3), 0x40), a);
    wr16(O(POD(4), 0x40), a);
}

/* loc_31BC2, every pod aimed at the player (to a sixteenth of a turn), $1C frames, state $20 */
static void orbiter_aim_all(uint16_t obj)
{
    uint32_t d1, a0;
    uint16_t a = (uint16_t)(AngleToPlayer(obj, &d1, &a0) + 0x10) & 0x1E0;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | a;
    pods_angles_all(a);
    wr16(O(obj, 0x4A), 0x1C);
    wr16(O(obj, 4), 0x20);
}

/* $0318EC. State $A, drifting with the pods in, $1C frames, then still, by Random's low two
 * bits, 0, the spin (state $16), 1, every pod aimed at the player (state $20), else the ring
 * pods aimed at the player and the others a random $20-$80 either side, state $C. */
void OrbiterChoose(uint16_t obj)
{
    OrbiterDrift(obj);
    OrbiterPodsIn(obj);
    OrbiterTurn(obj, 0xC, 0x10);
    OrbiterCamera(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    uint16_t r = (uint16_t)(Random() & 3);
    if (!r) {
        wr16(O(obj, 0x4A), 0x1C);
        wr16(O(obj, 4), 0x16);
        return;
    }
    if (r == 1) { orbiter_aim_all(obj); return; }
    uint32_t d1, a0;
    uint16_t a = (uint16_t)(AngleToPlayer(obj, &d1, &a0) + 0x10) & 0x1E0;
    pods_angles_rings(a);
    uint16_t d = (uint16_t)((Random() & 0x60) + 0x20);
    a = (uint16_t)(a - d) & 0x1FE;
    wr16(O(POD(0), 0x40), a);
    wr16(O(POD(1), 0x40), a);
    a = (uint16_t)(a + d + d) & 0x1FE;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | a;
    wr16(O(POD(3), 0x40), a);
    wr16(O(POD(4), 0x40), a);
    wr16(O(obj, 0x4A), 0x1C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03198C. State $C, the pods out, $1C frames, then state $E. */
void OrbiterSpread(uint16_t obj)
{
    OrbiterPodsOut(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031F48. The boss's palette line ($E360, $F colours) tinted by +$4A's even part, the
 * component `which`. */
void OrbiterTint(uint16_t obj, uint16_t which)
{
    TintColours((uint16_t)(rd16(O(obj, 0x4A)) & 0xE), 0xF, which, v_palette + 0x60);
}

/* $0319CC. State $10, tinted, the camera, +$4A frames, then $20 (state $12). */
void OrbiterFire(uint16_t obj)
{
    OrbiterTint(obj, 0x2000);
    OrbiterCamera(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03199E. State $E, the tint up (+$4A to $E), the camera, then a shot from each ring pod
 * (OrbiterShots2), sound $EA, state $10. */
void OrbiterCharge(uint16_t obj)
{
    OrbiterTint(obj, 0x2000);
    OrbiterCamera(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
    if (rd16(O(obj, 0x4A)) != 0xE) return;
    OrbiterShots2(obj);
    QueueSoundUnless2(0xEA);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0319EC. State $12, still +$4A frames, then $1C (state $14). */
void OrbiterRest(uint16_t obj)
{
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0x1C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031A00. State $14, drifting with the pods in, $1C frames, then the pods lined up and a
 * place aimed at (state 8). */
void OrbiterRegroup(uint16_t obj)
{
    OrbiterDrift(obj);
    OrbiterPodsIn(obj);
    OrbiterTurn(obj, 0xC, 0x10);
    OrbiterCamera(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    OrbiterAlign(obj);
    orbiter_aim(obj);
}

/* $031A28. State $16, the pods out, spinning the other way (-8, the rings $20), $1C frames. */
void OrbiterSpin(uint16_t obj)
{
    OrbiterPodsOut(obj);
    OrbiterTurn(obj, 0xFFF8, 0x20);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031A46. State $18, spinning, the tint up to $E, then $80 frames of spray (state $1A),
 * sound $56. */
void OrbiterSpinCharge(uint16_t obj)
{
    OrbiterTurn(obj, 0xFFF8, 0x20);
    OrbiterTint(obj, 0x8000);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
    if (rd16(O(obj, 0x4A)) != 0xE) return;
    wr16(O(obj, 0x4A), 0x80);
    QueueSoundUnless2(0x56);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031B02. A small shot (kind 8) in `slot`, $46 damage, the burst's art. */
void OrbiterSmallShot(uint16_t slot)
{
    wr16(O(slot, 2), 0xEC00);
    wr32(O(slot, 8), 0xE96E0);
    wr16(O(slot, 0xC), 0);
    wr16(O(slot, 0xE), 0x8480);
    wr8(O(slot, 0x21), 0x40);
    wr32(O(slot, 0x2C), 0xFC04FC04);
    wr16(O(slot, 0x26), 0x46);
    wr16(O(slot, 0x48), 8);
    wr16(O(slot, 4), 0);
}

/* $031AA2. On even frames of the spray, a shot from the core with the speeds the tables give
 * for +$4A's bits 1-4, one time in 16 a big one (kind 6, state 8, $64 damage), else small. */
void OrbiterSprayShot(uint16_t obj)
{
    if (rd16(O(obj, 0x4A)) & 1) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    uint16_t i = (uint16_t)(((rd16(O(obj, 0x4A)) & 0xE) << 2) + ((rd16(O(obj, 0x4A)) & 0x10) >> 2));
    wr16(O(slot, 0x18), rom16(GLOW_A + i));
    wr16(O(slot, 0x1C), rom16(GLOW_B + i));
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(slot, 0x3B8);
    if (Random() & 0xF) { OrbiterSmallShot(slot); return; }
    wr16(O(slot, 2), 0xCC00);
    wr32(O(slot, 8), 0x1CEC90);
    wr16(O(slot, 0xE), 0x400);
    wr8(O(slot, 0x21), 0x40);
    wr32(O(slot, 0x2C), 0xF010F010);
    wr16(O(slot, 0x26), 0x64);
    wr16(O(slot, 0x48), 6);
    wr16(O(slot, 4), 8);
}

/* $031A7E. State $1A, spinning and spraying $80 frames, then $E (state $1C). */
void OrbiterSpray(uint16_t obj)
{
    OrbiterTurn(obj, 0xFFF8, 0x20);
    OrbiterSprayShot(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0xE);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031B72. State $1C, spinning, the tint down $E frames, then $1C (state $1E). */
void OrbiterSprayEnd(uint16_t obj)
{
    OrbiterTurn(obj, 0xFFF8, 0x20);
    OrbiterTint(obj, 0x8000);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0x1C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031B9A. State $1E, drifting with the pods in and spinning, $1C frames, then lined up and
 * aimed (state 8). */
void OrbiterSprayRegroup(uint16_t obj)
{
    OrbiterDrift(obj);
    OrbiterPodsIn(obj);
    OrbiterTurn(obj, 0xFFF8, 0x20);
    OrbiterCamera(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    OrbiterAlign(obj);
    orbiter_aim(obj);
}

/* $031BFE. State $20, the pods out, $1C frames, then state $22. */
void OrbiterSpread2(uint16_t obj)
{
    OrbiterPodsOut(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031C10. State $22, the tint up to $E, then the volley's slots from $C8C0 and $CEC0 (+$58,
 * +$5C), $10 frames (state $24). */
void OrbiterChargeVolley(uint16_t obj)
{
    OrbiterTint(obj, 0xC000);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
    if (rd16(O(obj, 0x4A)) != 0xE) return;
    wr32(O(obj, 0x58), 0xFFFFC8C0);
    wr32(O(obj, 0x5C), 0xFFFFCEC0);
    wr16(O(obj, 0x4A), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031C42. State $24, $10 frames, then $41 (state $26). */
void OrbiterVolleyWait(uint16_t obj)
{
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0x41);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03216C. A shot (kind 6, type $3B8) in `slot` from the pod's angle (to a sixteenth of a
 * turn, in +$54 times 4), its speeds to come (+$4C, +$50) and its start from the pod, waiting
 * 8 frames. */
void OrbiterShotSetup(uint16_t pod, uint16_t slot)
{
    wr16(O(slot, 2), 0xEC00);
    wr8(O(slot, 0x21), 0x40);
    wr32(O(slot, 0x2C), 0xF808F808);
    wr32(O(slot, 0x28), 0xF010F010);
    wr16(O(slot, 0x26), 0x64);
    wr32(O(slot, 8), 0xE968C);
    wr16(slot, 0x3B8);
    uint16_t i = (uint16_t)(((rd16(O(pod, 0x40)) + 0x10) & 0x1E0) >> 3);
    wr16(O(slot, 0x54), i);
    wr32(O(slot, 0x4C), rom32(GLOW_A + i));
    wr32(O(slot, 0x10), rom32(START_X + i) + rd32(O(pod, 0x10)));
    wr32(O(slot, 0x50), rom32(GLOW_B + i));
    wr32(O(slot, 0x14), rom32(START_Y + i) + rd32(O(pod, 0x14)));
    wr8(O(slot, 0x20), 0);
    wr16(O(slot, 0xE), (uint16_t)(0x480 | rd16(v_shotPriority)));
    wr16(O(slot, 0x48), 6);
    wr16(O(slot, 0x4A), 8);
    wr16(O(slot, 4), 0);
}

/* $031CBC. A shot set up from `pod` in `slot` and let go at once (state 2), its speeds, its art
 * and attribute by the angle. */
void OrbiterShotFrom(uint16_t pod, uint16_t slot)
{
    OrbiterShotSetup(pod, slot);
    wr32(O(slot, 0x18), rd32(O(slot, 0x4C)));
    wr32(O(slot, 0x1C), rd32(O(slot, 0x50)));
    uint16_t i = rd16(O(slot, 0x54));
    wr32(O(slot, 8), rom32(SHOT_ARTS + i));
    wr16(O(slot, 0xE), rom16(RING_ATTRS + (i >> 1)));
    wr16(O(slot, 2), 0xCC00);
    wr16(O(slot, 4), 2);
}

/* $031C72. From frame $3F down to $C of the volley, every fourth, a shot from each ring pod into
 * the next slots of +$58 and +$5C, sound $CE. */
void OrbiterVolleyShot(uint16_t obj)
{
    uint16_t t = rd16(O(obj, 0x4A));
    if (t >= 0x40 || t < 0xC || (t & 3)) return;
    uint16_t slot = (uint16_t)rd32(O(obj, 0x58));
    wr32(O(obj, 0x58), rd32(O(obj, 0x58)) + 0x60);
    OrbiterShotFrom(POD(2), slot);
    QueueSoundUnless2(0xCE);
    slot = (uint16_t)rd32(O(obj, 0x5C));
    wr32(O(obj, 0x5C), rd32(O(obj, 0x5C)) + 0x60);
    OrbiterShotFrom(POD(5), slot);
}

/* $031CF8. The volley's spin, the pods by 2, 4, 8 and -2, -4, -8. */
void OrbiterVolleySpin(uint16_t obj)
{
    (void)obj;
    PodTurn(POD(0), 2);
    PodTurn(POD(1), 4);
    PodTurn2(POD(2), 8);
    PodTurn(POD(3), 0xFFFE);
    PodTurn(POD(4), 0xFFFC);
    PodTurn2(POD(5), 0xFFF8);
}

/* $031C56. State $26, the volley, $41 frames, then $E (state $28). */
void OrbiterVolley(uint16_t obj)
{
    OrbiterVolleySpin(obj);
    OrbiterVolleyShot(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0xE);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031D42. State $28, the tint down $E frames, then $20 (state $2A). */
void OrbiterVolleyEnd(uint16_t obj)
{
    OrbiterTint(obj, 0xC000);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031D5E. State $2A, as OrbiterRest. */
void OrbiterRest2(uint16_t obj)
{
    OrbiterRest(obj);
}

/* $031D72. State $2C, as OrbiterRegroup. */
void OrbiterRegroup2(uint16_t obj)
{
    OrbiterRegroup(obj);
}

/* $031D9A. State $2E, dead, no hits, the pods flung off at random speeds from the tables
 * (state 2), $100 frames, still, plane A's scroll mode 0, $F7E7 3, state $30. */
void OrbiterDie(uint16_t obj)
{
    wr8(O(obj, 0x21), 0);
    uint16_t pod = obj;
    for (int i = 0; i < 6; i++) {
        pod = O(pod, 0x60);
        uint16_t r = (uint16_t)(Random() & 0x3C);
        wr32(O(pod, 0x18), rom32(GLOW_A + r));
        wr32(O(pod, 0x1C), rom32(GLOW_B + r));
        wr8(O(pod, 0x21), 0);
        wr16(O(pod, 4), 2);
    }
    wr16(O(obj, 0x4A), 0x100);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr8(v_scrollModeA, 0);
    wr8(0xF7E7, 3);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031DF6. A blast each frame, the flash, both planes shaken (4), the debris sound, a spark
 * (Spark88) at a random spot within $20 of the core with random speeds and one of 8 arts
 * ($31E7C), in front. */
void OrbiterBlast(uint16_t obj)
{
    cpu_charge_insn(20);
    FlashLine1();
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    cpu_charge_insn(16 + 16 + 20);
    DebrisSound();
    uint16_t slot, type;
    cpu_charge_insn(20);
    if (!FreeSlot28Down(&slot, &type)) {
        cpu_charge_insn(10 + 16);
        return;
    }
    cpu_charge_insn(12 + 20);
    Spark88(slot);
    cpu_charge_insn(16 + 12 + 12 + 8 + 8 + 8 + 8 + 12 + 12 + 12 + 12 + 2 * (12 + 4 + 12 + 16) + 12 + 8 + 4 + 4
                    + 30 + 20 + 16);
    wr8(O(slot, 0x20), 0);
    uint16_t x = (uint16_t)((rd8(v_random) & 0x3F) - 0x20), y = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x20);
    wr16(O(slot, 0x10), (uint16_t)(x + rd16(O(obj, 0x10))));
    wr16(O(slot, 0x14), (uint16_t)(y + rd16(O(obj, 0x14))));
    wr32(O(slot, 0x18), (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
    wr32(O(slot, 0x1C), (uint32_t)((int32_t)(int16_t)rd16(v_random + 2) << 2));
    wr32(O(slot, 8), rom32(0x031E7Cu + (uint16_t)((rd8(v_random + 2) & 7) * 4)));
    wr16(O(slot, 0xE), rd16(O(slot, 0xE)) | 0x8000);
}

/* $031EDE. The last $40 frames, on even ones, the H-scroll entries from line $20 ($C0 of them)
 * outside $140-$17F shifted by the 16 words at $31F28 in turn. d2, the last entry. */
void OrbiterWarp(uint16_t obj)
{
    uint16_t t = rd16(O(obj, 0x4A));
    if (t >= 0x40) {
        cpu_charge_insn(12 + 8 + 10 + 16);
        return;
    }
    if (t & 1) {
        cpu_charge_insn(12 + 8 + 12 + 8 + 10 + 16);
        return;
    }
    uint32_t c = 12 + 8 + 12 + 8 + 12 + 8 + 8 + 4 + 4 + 8 + 4 + 16;   /* the last dbf's 4 and rts */
    uint16_t at = HSCROLL_80, i = 0, d = 0;
    for (int k = 0; k < 0xC0; k++) {
        d = rd16(at) & 0x1FF;
        c += 8 + 8 + 8 + 4 + 8 + 10 + (d < 0x140 ? 8 + 10 + 14 + 8 : d < 0x180 ? 8 + 8 + 8 + 10 : 8 + 8 + 8 + 8 + 14 + 8);
        if (d < 0x140 || d >= 0x180) {
            d = (uint16_t)(d + rom16(0x031F28u + i));
            wr16(at, d);
        }
        at = O(at, 4);
        i = (uint16_t)(i + 2) & 0x1E;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d;
    cpu_charge_insn(c);
}

/* $031F5E. The last $E frames, the whole palette tinted white, more each frame. */
void OrbiterFadeIn(uint16_t obj)
{
    if (rd16(O(obj, 0x4A)) >= 0xE) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 12 + 8 + 8 + 12 + 8 + 8 + 8 + 12);
    TintColours((uint16_t)((0xF - rd16(O(obj, 0x4A))) & 0xE), 0x3F, 0xE000, v_palette);
}

/* $031E9C. State $30, blasting $100 frames, the fade and the warp at the end, then the map
 * ($31EC8) drawn and the core gone. */
void OrbiterDead(uint16_t obj)
{
    cpu_charge_insn(18);
    OrbiterBlast(obj);
    cpu_charge_insn(18 + 4);
    OrbiterFadeIn(obj);
    cpu_charge_insn(18 + 4);
    OrbiterWarp(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 12 + 12 + 20);
    DrawChunks(0x31EC8);
    cpu_charge_insn(16 + 16);
    wr16(O(obj, 2), 0x1000);
}

/* $03231A. Off the screen (x outside $60-$1DF, y outside $60-$17F), gone. */
void OrbiterOffscreen(uint16_t obj)
{
    if (rd16(O(obj, 0x10)) >= 0x60 && rd16(O(obj, 0x10)) < 0x1E0 && rd16(O(obj, 0x14)) >= 0x60
        && rd16(O(obj, 0x14)) < 0x180) return;
    wr16(O(obj, 2), 0x1000);
}

/* $031F86. Kind 2, a pod, on its ring about the one it turns on (+$44) at its angle and radius
 * (TentacleSwing's placing), flung off (state 2), gone off the screen. */
void OrbiterPod(uint16_t obj)
{
    if (rd16(O(obj, 4))) { OrbiterOffscreen(obj); return; }
    TentacleSwing(obj);
}

/* $031FC0. A ring pod's art and attribute by its own angle (+$46, to a sixteenth of a turn). */
void OrbiterRingArt(uint16_t obj)
{
    uint16_t i = (uint16_t)(((rd16(O(obj, 0x46)) + 0x10) & 0x1E0) >> 3);
    wr32(O(obj, 8), rom32(RING_ARTS + i));
    wr16(O(obj, 0xE), rom16(RING_ATTRS + (i >> 1)));
}

/* $031FB4. Kind 4, a ring pod, placed and drawn by its angle, flung off (state 2), spinning
 * $20 a frame, gone off the screen. */
void OrbiterRing(uint16_t obj)
{
    if (rd16(O(obj, 4))) {
        wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) + 0x20));
        OrbiterRingArt(obj);
        OrbiterOffscreen(obj);
        return;
    }
    TentacleSwing(obj);
    OrbiterRingArt(obj);
}

/* $032158. A shot from each ring pod, in $C8C0 and $CEC0. */
void OrbiterShots2(uint16_t obj)
{
    (void)obj;
    OrbiterShotSetup(POD(2), 0xC8C0);
    OrbiterShotSetup(POD(5), 0xCEC0);
}

/* $032DCC. Once the boss is dead (BOSS_GONE), a spark (Spark160) in its place and gone. */
void OrbiterVanish(uint16_t obj)
{
    if (!rd16(BOSS_GONE)) return;
    uint16_t slot, type;
    if (FreeSlot28Down(&slot, &type)) {
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        wr32(O(slot, 8), 0xE9560);
        Spark160(slot);
    }
    wr16(O(obj, 2), 0x1000);
}

/* $032208. Kind 6, a shot, vanishing with the boss, its state (the table at $32218). */
void OrbiterShot(uint16_t obj)
{
    OrbiterVanish(obj);
    BossStateRel(obj, 0x032218);
}

/* $032222. State 0, after 8 frames, off at its speeds with its art and attribute, and seven
 * copies behind it (state 4), each waiting 4k frames before it moves. */
void OrbiterShotWait(uint16_t obj)
{
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr32(O(obj, 0x18), rd32(O(obj, 0x4C)));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x50)));
    uint16_t i = rd16(O(obj, 0x54));
    wr32(O(obj, 8), rom32(SHOT_ARTS + i));
    wr16(O(obj, 0xE), rom16(RING_ATTRS + (i >> 1)));
    wr16(O(obj, 2), 0xCC00);
    uint16_t copy = obj;
    for (int k = 6; k >= 0; k--) {
        copy = O(copy, 0x60);
        wr16(O(copy, 2), 0xCC00);
        wr16(copy, 0x3B8);
        wr16(O(copy, 0x48), 6);
        wr16(O(copy, 4), 4);
        wr32(O(copy, 0x4C), rd32(O(obj, 0x4C)));
        wr32(O(copy, 0x50), rd32(O(obj, 0x50)));
        wr32(O(copy, 8), rd32(O(obj, 8)));
        wr16(O(copy, 0xE), rd16(O(obj, 0xE)));
        wr8(O(copy, 0x21), rd8(O(obj, 0x21)));
        wr32(O(copy, 0x10), rd32(O(obj, 0x10)));
        wr32(O(copy, 0x14), rd32(O(obj, 0x14)));
        wr32(O(copy, 0x2C), rd32(O(obj, 0x2C)));
        wr32(O(copy, 0x28), rd32(O(obj, 0x28)));
        wr16(O(copy, 0x26), 0x64);
        wr16(O(copy, 0x4A), (uint16_t)((k + 1) << 2));
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* loc_32344, a health pickup by Random's low 5 bits, no more hits (+2 bit 8 off) */
static void orbiter_shot_drop(uint16_t obj)
{
    DropHealthMaybeHere(obj, (uint16_t)(Random() & 0x1F));
    wr16(O(obj, 2), rd16(O(obj, 2)) & 0xFEFF);
}

/* $032308. State 8, a big shot, hit by the player's shot (+$22 bit 4), back the way it came
 * (state 2), else gone off the screen. */
void OrbiterBigShot(uint16_t obj)
{
    if (bit8(O(obj, 0x22), 4)) {
        clr8(O(obj, 0x22), 4);
        wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
        wr16(O(obj, 4), 2);
        return;
    }
    OrbiterOffscreen(obj);
}

/* $032312. State 6, hit by the player's shot, a health pickup maybe, else gone off the
 * screen. */
void OrbiterBigShotBack(uint16_t obj)
{
    if (bit8(O(obj, 0x22), 4)) {
        clr8(O(obj, 0x22), 4);
        orbiter_shot_drop(obj);
        return;
    }
    OrbiterOffscreen(obj);
}

/* $032368. State 4, a copy, off at the speeds after its wait (state 2). */
void OrbiterShotCopy(uint16_t obj)
{
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr32(O(obj, 0x18), rd32(O(obj, 0x4C)));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x50)));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
}

/* loc_3239E, a small shot hit, in stage $1A a blue tint, a spark (Spark160) and gone */
void OrbiterSmallShotHit(uint16_t obj)
{
    if (rd16(v_stage) == 0x1A) {
        wr16(v_tintLevel, 0xE0);
        wr8(v_tintFlags, 0x20);
        wr8(v_tintSpeed, 8);
    }
    uint16_t slot, type;
    if (FreeSlot28Down(&slot, &type)) {
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        wr32(O(slot, 8), 0xE9560);
        Spark160(slot);
    }
    wr16(O(obj, 2), 0x1000);
}

/* $032382. Kind 8, a small shot, vanishing with the boss, gone off the screen, hit (+$22 bit
 * 7), by the player's shot (bit 4), a health pickup maybe, else the burst. */
void OrbiterSmallShotRun(uint16_t obj)
{
    OrbiterVanish(obj);
    OrbiterOffscreen(obj);
    if (!bit8(O(obj, 0x22), 7)) return;
    clr8(O(obj, 0x22), 7);
    if (bit8(O(obj, 0x22), 4)) {
        clr8(O(obj, 0x22), 4);
        orbiter_shot_drop(obj);
        return;
    }
    OrbiterSmallShotHit(obj);
}
