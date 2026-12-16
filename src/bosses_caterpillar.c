/* The Caterpillar, a controller (type $128) that rolls a wave along a table of heights and turns
 * it into plane B's column scroll, and fifteen segments riding the wave by their x in the stage
 * (+$58) and their place in the table (+$5A), shooters ($13C), two animated kinds ($140, $144)
 * and one ($288) that leaves the wave after $200 frames as the ship (type $294). The ship flies
 * toward a point, turning 8 a step every 16 frames, and drags seven parts after it along the
 * places it was. */
#include "game.h"

#define WAVE          0x9800u       /* the wave's heights, 121 angles (words) */
#define SEGMENTS      0x03D19Au     /* the segments, type, x, wave index (words) */
#define SHOOTER_AIMS  0x03D2E0u     /* the shooters' shots, angle, dx, dy (+ a pad), 8 bytes each */
#define FOUR_MAPS     0x03D37Au     /* the $140 segments' mappings, four */
#define TWO_MAPS      0x03D40Au     /* the $144 segments' mappings, two */
#define SHIP_STATES   0x03D552u

/* the ship's work RAM */
#define SHIP_ANGLE    0x9400u       /* word, its heading, 0-$1FF */
#define SHIP_TURN     0x9402u       /* word, 8 or -8, added to the heading each frame */
#define SHIP_GOAL_X   0x9408u       /* word, the point it flies toward (x in the stage) */
#define SHIP_GOAL_Y   0x940Au
#define SHIP_SPEED    0x940Cu       /* word, its speed's multiplier */
#define SHIP_SPACING  0x940Eu       /* word, the frames between two parts */
#define SHIP_TRAIL    0x9420u       /* its places, x in the stage and y (longs), newest first */

/* $03D0AE. Type $128, the state's routine (the table at $3D0BE from $3D0C2). */
void Caterpillar(uint16_t obj)
{
    BossState(obj, 0x03D0BE, 0x03D0C2);
}

/* $03D0C2. State 0, the segments set up, one in the next slot, fourteen from $300 on. */
void CaterpillarStart(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    uint32_t list = SEGMENTS;
    uint16_t slot = CaterpillarSegments(obj, &list, 0);
    CaterpillarSegments((uint16_t)(slot + 0x2A0), &list, 13);
}

/* $03D16C. count + 1 segments in the slots after slot, $60 apart, from the list, shown, behind
 * nothing, harmless, in sprite bucket $20. The last slot (a0) and the list's next entry (a1). */
uint16_t CaterpillarSegments(uint16_t slot, uint32_t *list, uint16_t count)
{
    do {
        slot += 0x60;
        wr16(slot + 0xE, 0xC300);
        wr16(slot + 4, 0);
        wr16(slot + 2, 0x4080);
        wr8(slot + 0x21, 0);
        wr8(slot + 0x20, 0x20);
        wr16(slot, rom16(*list));
        wr16(slot + 0x58, rom16(*list + 2));
        wr16(slot + 0x5A, rom16(*list + 4));
        *list += 6;
    } while (count-- != 0);
    return slot;
}

/* $03D0CA. State 2, the wave's phase (+$56) moves 4, the heights from it, 11 falling by 6, 4
 * level $10 lower, 24 groups of four (-6, -6, -38, -38 after each), 10 rising by 6. Then plane
 * B's 20 columns, the sine of the height under each (from plane B's x - $201) times 64, less
 * $10. */
void CaterpillarWave(uint16_t obj)
{
    wr16(obj + 0x56, rd16(obj + 0x56) + 4);
    wr16(obj + 0x56, rd16(obj + 0x56) & 0x1FE);
    uint16_t h = rd16(obj + 0x56);
    uint16_t at = WAVE;
    for (int i = 0; i < 11; i++) { wr16(at, h); at += 2; h -= 6; }
    h -= 0x10;
    for (int i = 0; i < 4; i++) { wr16(at, h); at += 2; }
    h += 0xFFDA;
    for (int i = 0; i < 24; i++) {
        wr16(at, h); at += 2; h -= 6;
        wr16(at, h); at += 2; h -= 6;
        wr16(at, h); at += 2; h += 0xFFDA;
        wr16(at, h); at += 2; h += 0xFFDA;
    }
    for (int i = 0; i < 10; i++) { wr16(at, h); at += 2; h += 6; }

    uint16_t x = (uint16_t)((rd16(v_camBX) - 0x200 - 1) & 0xFFF0);
    uint16_t from = (uint16_t)(((int16_t)x >> 3) + WAVE);
    uint16_t to = v_vscrollColumns;
    for (int i = 0; i < 20; i++) {
        uint16_t a = rd16(from) & 0x1FE;
        from += 2;
        int32_t s = (int16_t)rom16(BOSS_SINES + a);
        uint16_t v = (uint16_t)((uint32_t)(s << 6) >> 16);
        wr16(to, (uint16_t)(v - 0x10));
        to += 2;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x1FE;   /* the mask */
}

/* $03D450. A segment on the wave, x from its x in the stage and plane B's, shown and given its
 * collision kind (+$4E) between x $70 and $1E0, else hidden and harmless, y $A8 less the sine
 * of the wave's height under it (+$5A) times 64. */
void SegmentOnWave(uint16_t obj)
{
    wr16(obj + 0x10, (uint16_t)(rd16(obj + 0x58) - rd16(v_camBX)));
    set8(obj + 2, 7);
    wr8(obj + 0x21, rd8(obj + 0x4E));
    /* charged by instruction (the 68000's times), 76, the range's 50, 62 or 84, 134 */
    if ((int16_t)(rd16(obj + 0x10) - 0x70) < 0 || (int16_t)(rd16(obj + 0x10) - 0x1E0) >= 0) {
        cpu_charge_insn(76 + ((int16_t)(rd16(obj + 0x10) - 0x70) < 0 ? 16 + 10 : 16 + 8 + 16 + 8) + 20 + 16 + 134);
        clr8(obj + 2, 7);
        wr8(obj + 0x21, 0);
    } else {
        cpu_charge_insn(76 + 16 + 8 + 16 + 10 + 134);
    }
    uint16_t a = rd16((uint16_t)(WAVE + rd16(obj + 0x5A))) & 0x1FE;
    int32_t s = (int16_t)rom16(BOSS_SINES + a);
    uint16_t d = (uint16_t)((uint32_t)(s << 6) >> 16);
    wr16(obj + 0x14, (uint16_t)(0xA8 - d));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(0xA8 - d);
}

/* the first time, state 2, collision kind $80, the box, the health, a random delay (0-15) */
static void segment_start(uint16_t obj, uint16_t health, uint16_t count)
{
    /* charged by instruction (the 68000's times), bne.s not taken (2 less than the entry's),
     * addq.w, move.b, move.l, move.w, jsr, move.w, andi.w, move.w, move.w, clr.w */
    cpu_charge_insn(16 + 16 + 24 + 16 + 20 - 2);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4E, 0x80);
    wr32(obj + 0x28, 0xF010F010);
    wr16(obj + 0x24, health);
    Random();
    cpu_charge_insn(12 + 8 + 12 + 16 + 16);
    wr16(obj + 0x48, rd16(v_random) & 0xF);
    wr16(obj + 0x4A, count);
    wr16(obj + 0x4C, 0);
}

/* a segment's frame, blown up when its health is spent, else on the wave, freed once left of x
 * $70 in the stage, 0 when it may act (it can be hit) */
static int segment_frame(uint16_t obj)
{
    /* charged by instruction (the 68000's times), tst.w, bpl.s, jmp or bsr.w, move.w, add.w,
     * cmpi.w, bpl.s, bset, rts, tst.b, beq.s, rts */
    if ((int16_t)rd16(obj + 0x24) < 0) {
        cpu_charge_insn(12 + 8 + 12);
        Spark88Shake(obj);
        return 1;
    }
    cpu_charge_insn(12 + 10 + 18);
    SegmentOnWave(obj);
    if ((int16_t)(rd16(v_camX) + rd16(obj + 0x10) - 0x70) < 0) {
        set8(obj + 2, 4);
        cpu_charge_insn(12 + 12 + 8 + 8 + 20 + 16);
        return 1;
    }
    if (!rd8(obj + 0x21)) { cpu_charge_insn(12 + 12 + 8 + 10 + 12 + 10 + 16); return 1; }
    cpu_charge_insn(12 + 12 + 8 + 10 + 12 + 8);
    return 0;
}

/* $03D1F4. Type $13C, a shooter. After its delay (+$48) it fires 4 shots, 5 frames apart (+$4A,
 * +$4C), cycling its three aims (+$54), then waits $20-$9F frames. */
void SegmentShooter(uint16_t obj)
{
    if (!rd16(obj + 4)) {
        wr32(obj + 8, 0xEB5E6);
        cpu_charge_insn(24 + 16);   /* its mapping's move.l, its clr.w */
        segment_start(obj, 0x43, 3);
        wr16(obj + 0x54, 0);
    }
    if (segment_frame(obj)) return;
    /* charged by instruction (the 68000's times), subq.w, bpl.s three times, the reset, the
     * shot's bsr.w, bne.s, its aim and jsr, move.l, subi.l, rts */
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) { cpu_charge_insn(16 + 10 + 16); return; }
    wr16(obj + 0x4C, rd16(obj + 0x4C) - 1);
    if ((int16_t)rd16(obj + 0x4C) >= 0) { cpu_charge_insn(16 + 8 + 16 + 10 + 16); return; }
    wr16(obj + 0x4C, 4);
    wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
    uint32_t c = 16 + 8 + 16 + 8 + 16 + 16;
    if ((int16_t)rd16(obj + 0x4A) < 0) {
        wr16(obj + 0x48, (uint16_t)((rd16(v_random) & 0x7F) + 0x20));
        wr16(obj + 0x4A, 3);
        wr16(obj + 0x54, 0xFFF8);
        cpu_charge_insn(c + 8 + 12 + 8 + 8 + 12 + 16 + 16 + 16);
        return;
    }
    uint16_t shot;
    cpu_charge_insn(c + 10 + 18);
    if (!ShotSlotD280(&shot)) { cpu_charge_insn(10 + 16); return; }
    uint16_t aim = (uint16_t)((rd16(obj + 0x54) + 8) & 0x18);
    cpu_charge_insn(8 + 12 + 4 + 8 + 8 + (aim == 0x18 ? 8 + 4 : 10) + 12 + 42 + 8 + 20);
    if (aim == 0x18) aim = 8;
    wr16(obj + 0x54, aim);
    uint16_t angle = rom16(SHOOTER_AIMS + aim);
    uint16_t dx = rom16(SHOOTER_AIMS + 2 + aim);
    uint16_t dy = rom16(SHOOTER_AIMS + 4 + aim);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x8000;
    AimedShotDefault(shot, obj, dx, dy, 0x8000, angle);
    wr32(shot + 0x18, 0xFFFEE000);
    wr32(shot + 0x50, rd32(shot + 0x50) - 0x12000);
    cpu_charge_insn(24 + 32 + 16);
}

/* $03D4AC. A free slot of the 20 from $D280, Z, a0. */
int ShotSlotD280(uint16_t *slot)
{
    uint16_t type;
    *slot = 0xD280;
    return FreeSlot20(slot, &type);
}

/* $03D2F8. Type $140, four mappings by the frame count, +$48 counts down from $80 over and over. */
void SegmentFour(uint16_t obj)
{
    if (!rd16(obj + 4)) segment_start(obj, 0x58, 8);
    if (segment_frame(obj)) return;
    /* charged by instruction (the 68000's times), subq.w, bpl.s, move.w, move.w, andi.w,
     * move.l, rts */
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) < 0) { wr16(obj + 0x48, 0x80); cpu_charge_insn(16 + 8 + 16); }
    else cpu_charge_insn(16 + 10);
    cpu_charge_insn(12 + 8 + 30 + 16);
    wr32(obj + 8, rom32(FOUR_MAPS + (rd16(v_gameFrames) & 0xC)));
}

/* $03D38A. Type $144, two mappings, swapped every 4 frames. */
void SegmentTwo(uint16_t obj)
{
    if (!rd16(obj + 4)) segment_start(obj, 0x6E, 8);
    if (segment_frame(obj)) return;
    /* charged by instruction (the 68000's times), subq.w, bpl.s, nop, move.w, asr.w, andi.w,
     * move.l, rts */
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    cpu_charge_insn(16 + ((int16_t)rd16(obj + 0x48) < 0 ? 8 + 4 : 10) + 12 + 8 + 8 + 30 + 16);
    wr32(obj + 8, rom32(TWO_MAPS + ((uint16_t)((int16_t)rd16(v_gameFrames) >> 1) & 4)));
}

/* $03D412. Type $288, on the wave for $200 frames, hit only from the side (bit 4 of +$23),
 * then the ship (type $294, state 0). */
void SegmentShip(uint16_t obj)
{
    if (!rd16(obj + 4)) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr8(obj + 0x4E, 0x80);
        wr8(obj + 0x23, 0x10);
        wr32(obj + 0x28, 0xF010F010);
        wr16(obj + 0x5C, 0x1FF);
        wr32(obj + 8, 0xEB622);
    }
    wr16(obj + 0x5C, rd16(obj + 0x5C) - 1);
    if ((int16_t)rd16(obj + 0x5C) >= 0) {
        SegmentOnWave(obj);
        return;
    }
    wr16(obj, 0x294);
    wr16(obj + 4, 0);
}

/* $03D4B6. Type $294, the ship. Out of its first state it keeps its x in the stage (+$4E), its
 * health spent, a flash and state $A (once, bit 1 of +$4C). Its place goes to the head of the
 * trail, which moves down by one, and its seven parts are put SHIP_SPACING places apart along
 * it. Then the state's routine (the table at $3D552). */
void CaterpillarShip(uint16_t obj)
{
    if (rd16(obj + 4)) {
        /* charged by instruction (the 68000's times, the fit was 2,704), the checks, the trail
         * moved on (each part's spacing of longs), the parts placed from it, the state jump */
        uint32_t c = 12 + 12 + 12 + 12 + 12 + 16;
        if (bit8(obj + 0x4C, 1)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 10;
        else c += 8 + 16 + 16;
        uint32_t spaced = (uint32_t)(uint16_t)(rd16(SHIP_SPACING) - 1) + 1;
        c += 8 + 12 + 12 + 4 + 12 + 8 + 7 * (12 + 4 + spaced * 38 + 4 + 10) + 4;
        c += 8 + 8 + 8 + 12 + 4 + 4 + 7 * (12 + 8 + 12 + 12 + 20 + 8 + 10) + 4 + 44;
        cpu_charge_insn(c);
        wr16(obj + 0x4E, (uint16_t)(rd16(obj + 0x10) + rd16(v_camX)));
        if (!bit8(obj + 0x4C, 1) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            wr8(v_flashFlags, 2);
            wr16(obj + 4, 0xA);
        }
        uint16_t at = SHIP_TRAIL;
        uint32_t place = (uint32_t)(uint16_t)(rd16(obj + 0x10) + rd16(v_camX)) << 16 | rd16(obj + 0x14);
        for (int part = 0; part < 7; part++) {
            uint16_t n = (uint16_t)(rd16(SHIP_SPACING) - 1);
            do {
                uint32_t older = rd32(at);
                wr32(at, place);
                at += 4;
                place = older;
            } while (n-- != 0);
        }
        uint16_t from = SHIP_TRAIL;
        uint16_t p = (uint16_t)(obj + 0x60);
        uint16_t step = (uint16_t)(rd16(SHIP_SPACING) * 4);
        for (int part = 0; part < 7; part++) {
            from += step;
            wr16(p + 0x10, (uint16_t)(rd16(from) - rd16(v_camX)));
            wr16(p + 0x14, rd16(from + 2));
            p += 0x60;
        }
    } else {
        cpu_charge_insn(12 + 10 + 44);
    }
    BossStateRel(obj, SHIP_STATES);
}

/* $03D562. State 0, once no job runs, the ship's goal ($170, $100), speed $C, spacing 6, the
 * boss's health $4000, its box and kind, its seven parts (type $10, every other one harmful). */
void ShipStart(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(SHIP_SPACING, 6);
    wr16(SHIP_SPEED, 0xC);
    wr16(SHIP_GOAL_X, 0x170);
    wr16(SHIP_GOAL_Y, 0x100);
    wr16(v_bossHealthMax, 0x4000);
    wr16(v_bossHealth, 0x4000);
    wr16(obj + 2, 0xCD00);
    wr8(obj + 0x20, 0x10);
    wr8(obj + 0x21, 0x50);
    wr8(obj + 0x23, 0x10);
    wr32(obj + 0x2C, 0xFE02FE02);
    wr32(obj + 0x28, 0xF010F010);
    wr16(obj + 0x24, 0x28);
    wr16(obj + 0x26, 0x80);
    wr8(v_flashFlags, 6);
    uint16_t p = (uint16_t)(obj + 0x60);
    for (int k = 6; k >= 0; k--) {
        wr16(p, 0x10);
        wr32(p + 8, 0xEB62E);
        wr16(p + 0xE, 0xE45A);
        wr16(p + 2, 0x8D00);
        wr16(p + 0x26, 0x80);
        wr16(p + 8, 0xA00);
        wr16(p + 0xA, 0xF4F4);
        wr8(p + 0x20, 0x10);
        wr16(p + 0x24, 0x14);
        if (!(k & 1)) {
            wr8(p + 0x21, 0x50);
            wr32(p + 0x2C, 0xFE02FE02);
            wr32(p + 0x28, 0xF010F010);
        }
        p += 0x60;
    }
}

/* $03D630. State 2, hit from any side now, the goal's x $220, $80 frames. */
void ShipTurnStart(uint16_t obj)
{
    ShipSteer(obj);
    wr8(obj + 0x23, 0x80);
    wr8(v_flashFlags, 0);
    wr16(obj + 0x4A, 0);
    wr16(SHIP_GOAL_X, 0x220);
    wr16(obj + 0x48, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03D654. State 4, the goal's x swaps between $C0 and $220 every $100 frames, until plane B's
 * x reaches $880, then the boss bar goes, the ship is harmless and makes for ($120, $F0) for
 * $40 frames. */
void ShipTurns(uint16_t obj)
{
    ShipSteer(obj);
    if (rd16(v_camBX) < 0x880) {
        wr16(obj + 0x48, rd16(obj + 0x48) - 1);
        if (rd16(obj + 0x48)) return;
        wr16(obj + 0x4A, rd16(obj + 0x4A) ^ 1);
        wr16(obj + 0x48, 0x100);
        wr16(SHIP_GOAL_X, rd16(obj + 0x4A) ? 0xC0 : 0x220);
        return;
    }
    wr16(v_bossHealth, 0);
    wr16(v_bossHealthMax, 0);
    wr8(obj + 0x21, 0);
    wr16(SHIP_GOAL_X, 0x120);
    wr16(SHIP_GOAL_Y, 0xF0);
    set8(obj + 0x4C, 1);
    wr16(obj + 0x48, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $03D6B4. State 6, after $40 frames it makes for ($40, $80), 3 faster. */
void ShipLeave(uint16_t obj)
{
    ShipSteer(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(SHIP_GOAL_X, 0x40);
    wr16(SHIP_GOAL_Y, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(SHIP_SPEED, rd16(SHIP_SPEED) + 3);
}

/* $03D6D4. State 8, flying on. */
void ShipFly(uint16_t obj)
{
    ShipSteer(obj);
}

/* $03D6DA. State $A, beaten, a blast (sub_2BEF0), sound $BC, the ship hidden and harmless, its
 * parts go one by one from +$4A (itself) every $10 frames, a first piece (sub_2BD20) at it. */
void ShipDefeat(uint16_t obj)
{
    ShipSteer(obj);
    SpawnExplosionBurst(obj);
    QueueSoundUnless2(0xBC);
    wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
    wr16(obj + 0x48, 0x10);
    wr16(obj + 0x4A, obj);
    wr8(obj + 0x21, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    DropHealthMaybe(slot, 3);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
}

/* $03D726. State $C, every $A frames the next part falls apart (mapping $E953C, sub_2A79E) with
 * a piece at it and sound $BB, after the seventh, state $E (nothing). */
void ShipBreakUp(uint16_t obj)
{
    ShipSteer(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    uint16_t part = (uint16_t)(rd16(obj + 0x4A) + 0x60);
    wr32(part + 8, 0xE953C);
    Spark88(part);
    if (part > (uint16_t)(obj + 0x2A0)) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        return;
    }
    wr16(obj + 0x4A, part);
    wr16(obj + 0x48, 0xA);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    DropHealthMaybe(slot, 3);
    wr16(slot + 0x10, rd16(part + 0x10));
    wr16(slot + 0x14, rd16(part + 0x14));
    QueueSoundUnless2(0xBB);
}

/* $03D78C. Every 16 frames the heading turns 8 toward the goal (left as it is when the goal is
 * straight behind), the speed along the heading, SHIP_SPEED times the sines. */
void ShipSteer(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 0xF)) {
        uint16_t dx = (uint16_t)(rd16(SHIP_GOAL_X) - rd16(v_camX) - rd16(obj + 0x10));
        uint32_t dy = (uint16_t)(rd16(SHIP_GOAL_Y) - rd16(obj + 0x14));
        uint32_t a0;
        uint16_t to = AngleIndex(dx, &dy, &a0);
        uint16_t off = (uint16_t)((rd16(SHIP_ANGLE) + 0x100 - to) & 0x1FF);
        if (off != 0x100) wr16(SHIP_TURN, off >= 0x100 ? 8 : 0xFFF8);
    }
    wr16(SHIP_ANGLE, (uint16_t)(rd16(SHIP_ANGLE) + rd16(SHIP_TURN)));
    wr16(SHIP_ANGLE, rd16(SHIP_ANGLE) & 0x1FF);
    uint16_t a = (uint16_t)((rd16(SHIP_ANGLE) + 0x100) & 0x1FE);
    int16_t speed = (int16_t)rd16(SHIP_SPEED);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)speed;
    int32_t vx = (int16_t)rom16(BOSS_SINES + a) * speed;
    int32_t vy = (int16_t)rom16(BOSS_SINES - 0x80 + a) * speed;
    wr32(obj + 0x18, (uint32_t)vx);
    wr32(obj + 0x1C, (uint32_t)vy);
}
