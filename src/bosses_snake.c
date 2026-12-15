/* The Snake, a head (type $298) that flies toward a point, turning 8 a step every 16 frames, and
 * 23 body parts (type $29C) put along the places it was, each part throws pieces when it passes
 * low, and blows up when the head, beaten, lets it go. Every part's mapping cycles. */
#include "game.h"

#define SNAKE_STATES  0x040844u
#define PART_STATES   0x040B52u
#define ROAM_STEPS    0x0409BCu     /* 16 words, an index into ROAM_X / ROAM_Y */
#define ROAM_X        0x0409DCu     /* the goal's x from the camera's */
#define ROAM_Y        0x0409E6u
#define PIECE_MAPS    0x040BECu     /* the pieces' mappings, four */
#define BODY_SCRIPTS  0x040CB0u     /* 30 words, the scripts the mappings cycle through */

/* the snake's work RAM */
#define SNAKE_ANGLE   0x9400u       /* word, its heading, 0-$1FF */
#define SNAKE_TURN    0x9402u       /* word, 8 or -8 */
#define SNAKE_GOAL_X  0x9406u       /* word, the point it flies toward (x in the stage) */
#define SNAKE_GOAL_Y  0x9408u
#define SNAKE_SPEED_X 0x940Au       /* words, its speed's multipliers */
#define SNAKE_SPEED_Y 0x940Cu
#define SNAKE_SPACING 0x940Eu       /* word, the frames between two parts */
#define SNAKE_TRAIL   0x9420u       /* its places, x in the stage and y (longs), newest first */
#define SNAKE_PARTS   23

/* $04079E. Type $298, the head. Out of its first state it keeps its x in the stage (+$4E), its
 * health spent, a flash and state $A (bit 1 of +$4C stops it). The palette's flash, its place to
 * the head of the trail, the parts put SNAKE_SPACING places apart along it, the mapping's
 * cycle. Then the state's routine (the table at $40844). */
void Snake(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call */
    if (rd16(obj + 4)) {
        wr16(obj + 0x4E, (uint16_t)(rd16(obj + 0x10) + rd16(v_camX)));
        uint32_t c = 12 + 12 + 12 + 12 + 12 + 16;
        if (bit8(obj + 0x4C, 1)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 10;
        else c += 8 + 16 + 16;
        if (!bit8(obj + 0x4C, 1) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            wr8(v_flashFlags, 2);
            wr16(obj + 4, 0xA);
        }
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        c = 56 + 44 + 18 + (uint32_t)SNAKE_PARTS * (16 + 38 * ((uint32_t)rd16(SNAKE_SPACING) - 1) + 42 + 10) + 4
            + (uint32_t)SNAKE_PARTS * 82 + 4;
        uint32_t place = (uint32_t)(uint16_t)(rd16(obj + 0x10) + rd16(v_camX)) << 16 | rd16(obj + 0x14);
        uint16_t at = SNAKE_TRAIL;
        for (int part = 0; part < SNAKE_PARTS; part++) {
            uint16_t n = (uint16_t)(rd16(SNAKE_SPACING) - 1);
            do {
                uint32_t older = rd32(at);
                wr32(at, place);
                at += 4;
                place = older;
            } while (n-- != 0);
        }
        uint16_t p = (uint16_t)(obj + 0x60);
        uint16_t from = SNAKE_TRAIL;
        uint16_t step = (uint16_t)(rd16(SNAKE_SPACING) * 4);
        for (int part = 0; part < SNAKE_PARTS; part++) {
            from += step;
            wr16(p + 0x10, (uint16_t)(rd16(from) - rd16(v_camX)));
            wr16(p + 0x14, rd16(from + 2));
            p += 0x60;
        }
        cpu_charge_insn(c);
        SnakeMapping(obj);
        cpu_charge_insn(44);
    } else {
        cpu_charge_insn(12 + 10 + 44);
    }
    BossStateRel(obj, SNAKE_STATES);
}

/* $040854. State 0, once no job runs, the player's bucket 4, spacing 4, speeds $10, the boss's
 * health $4000, the head's sprite, box and kind, the parts (every other one harmful), their
 * mapping cycles staggered by 4 every two parts. */
void SnakeStart(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(PLAYER_OBJ + 0x20, 4);
    wr16(SNAKE_SPACING, 4);
    wr16(SNAKE_SPEED_X, 0x10);
    wr16(SNAKE_SPEED_Y, 0x10);
    wr16(v_bossHealthMax, 0x4000);
    wr16(v_bossHealth, 0x4000);
    wr16(obj + 0xE, 0xE300);
    wr16(obj + 2, 0xCD00);
    wr32(obj + 8, 0x8630);
    wr16(obj + 0xC, 0);
    wr16(obj + 0x54, 0);
    wr8(obj + 0x20, 0x10);
    wr8(obj + 0x21, 0x50);
    wr32(obj + 0x2C, 0xFE02FE02);
    wr32(obj + 0x28, 0xF010F010);
    wr16(obj + 0x24, 0x28);
    wr16(obj + 0x26, 0x80);
    wr8(v_flashFlags, 6);
    wr8(obj + 0x23, 0x80);
    uint16_t phase = 0;
    uint16_t p = (uint16_t)(obj + 0x60);
    for (int k = SNAKE_PARTS - 1; k >= 0; k--) {
        wr16(p, 0x29C);
        wr32(p + 8, 0x8630);
        wr16(p + 0xC, 0);
        wr16(p + 0xE, 0xE300);
        wr16(p + 2, 0xCD00);
        wr16(p + 0x26, 0x80);
        wr8(p + 0x20, 0x10);
        wr16(p + 0x24, 0x14);
        if (!(k & 1)) {
            wr8(p + 0x21, 0x50);
            wr32(p + 0x2C, 0xFE02FE02);
            wr32(p + 0x28, 0xF010F010);
            phase += 4;
            if (phase > 0x1E) phase = 0;
        }
        wr16(p + 0x54, phase);
        p += 0x60;
    }
}

/* $040942. State 2, the flash off, the goal $120 right of the camera, y $100, $80 frames. */
void SnakeEnter(uint16_t obj)
{
    SnakeSteer(obj);
    wr8(v_flashFlags, 0);
    wr16(obj + 0x4A, 0);
    wr16(SNAKE_GOAL_X, rd16(v_camX));
    wr16(SNAKE_GOAL_X, rd16(SNAKE_GOAL_X) + 0x120);
    wr16(SNAKE_GOAL_Y, 0x100);
    wr16(obj + 0x48, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04096C. State 4, roaming, until v_stageTimer reaches $56. */
void SnakeRoam(uint16_t obj)
{
    SnakeSteer(obj);
    SnakeRoamGoal(obj);
    SnakeRoamSpeed();
    if (rd16(v_stageTimer) < 0x56) return;
    wr16(obj + 0x48, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04098C. Every $80 frames the next of the roaming goals (+$52). */
void SnakeRoamGoal(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 0x7F)) wr16(obj + 0x52, rd16(obj + 0x52) + 1);
    uint16_t i = rom16(ROAM_STEPS + (rd16(obj + 0x52) & 0xF) * 2);
    wr16(SNAKE_GOAL_X, (uint16_t)(rd16(v_camX) + rom16(ROAM_X + i)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(rd16(v_camX) + rom16(ROAM_X + i));
    wr16(SNAKE_GOAL_Y, rom16(ROAM_Y + i));
}

/* $0409F0. Every 64 frames, random speeds of 8 to $17. */
void SnakeRoamSpeed(void)
{
    if (rd16(v_gameFrames) & 0x3F) return;
    wr16(SNAKE_SPEED_X, (uint16_t)((rd8(v_random) & 0xF) - 8 + 0x10));
    wr16(SNAKE_SPEED_Y, (uint16_t)((rd8(v_random + 1) & 0xF) - 8 + 0x10));
}

/* $040A20. State 6, toward ($160 right of the camera, $140) for $80 frames, then $100 more. */
void SnakeLow(uint16_t obj)
{
    wr16(SNAKE_GOAL_X, rd16(v_camX));
    wr16(SNAKE_GOAL_X, rd16(SNAKE_GOAL_X) + 0x160);
    wr16(SNAKE_GOAL_Y, 0x140);
    SnakeSteer(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x48, 0x100);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $040A48. State 8, down out of the screen ($120 right of the camera, y $200), then the head is
 * gone (type 0, flags $1000). */
void SnakeLeave(uint16_t obj)
{
    wr16(SNAKE_GOAL_X, rd16(v_camX));
    wr16(SNAKE_GOAL_X, rd16(SNAKE_GOAL_X) + 0x120);
    wr16(SNAKE_GOAL_Y, 0x200);
    SnakeSteer(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj, 0);
    wr16(obj + 2, 0x1000);
}

/* $040A6E. State $A, beaten, a blast (sub_2BEF0), sound $BC, the head hidden and harmless, the
 * parts let go one by one from +$4A (itself) after $10 frames, a first piece (sub_2BD20). */
void SnakeDefeat(uint16_t obj)
{
    SnakeSteer(obj);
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

/* $040AB8. State $C, every 8 frames the next part is harmless and told to blow up (+$5E), after
 * the last, the head goes (flags $1000) and state $E (nothing). */
void SnakeBreakUp(uint16_t obj)
{
    SnakeSteer(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    uint16_t part = (uint16_t)(rd16(obj + 0x4A) + 0x60);
    wr8(part + 0x21, 0);
    wr16(part + 0x5E, 1);
    if (part > (uint16_t)(obj + 0x8A0)) {
        wr16(obj + 2, 0x1000);
        wr16(obj + 4, rd16(obj + 4) + 2);
        return;
    }
    wr16(obj + 0x4A, part);
    wr16(obj + 0x48, 8);
}

/* $040AF6. Type $29C, a body part. The mapping's cycle, harmless once the boss's health is
 * spent, told to blow up (+$5E) in states 0 and 2, a blast (sub_2BEF0), hidden, a piece
 * (sub_2BD20), state 4. Then the state's routine (the table at $40B52). */
void SnakePart(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the callees' time theirs), the median was 112,
     * the path of a part blown up */
    cpu_charge_insn(18);
    SnakeMapping(obj);
    uint32_t c = 12;
    if (rd8(obj + 0x21)) {
        c += 8 + 12;
        if (!rd16(v_bossHealth)) { c += 8 + 16; wr8(obj + 0x21, 0); } else c += 10;
    } else c += 10;
    c += 16;
    if (rd16(obj + 4) < 4) {
        c += 8 + 12;
        if (rd16(obj + 0x5E)) {
            cpu_charge_insn(c + 8 + 16 + 20);
            wr16(obj + 4, 4);
            SpawnExplosionBurst(obj);
            wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
            cpu_charge_insn(20 + 20);
            uint16_t slot, type;
            if (FreeSlot28(&slot, &type)) {
                cpu_charge_insn(8 + 4 + 20);
                DropHealthMaybe(slot, 3);
                wr16(slot + 0x10, rd16(obj + 0x10));
                wr16(slot + 0x14, rd16(obj + 0x14));
                c = 20 + 20;
            } else c = 10;
        } else c += 10;
    } else c += 10;
    cpu_charge_insn(c + 12 + 12 + 12 + 8);                /* (the state's jump through the table) */
    BossStateRel(obj, PART_STATES);
}

/* $040B58. State 0, low (y $140-$160) it throws a piece (one of 8 slots from $CF80, sub_2A79E)
 * and waits 8 frames, sound $4C when the frame count is a multiple of 8. */
void SnakePartLow(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x14) < 0x140) return;
    if ((int16_t)rd16(obj + 0x14) > 0x160) return;
    uint16_t slot = 0xCF80, type;
    if (!FreeSlot8(&slot, &type)) return;
    Spark88(slot);
    SnakePiece(obj, slot);
    wr16(obj + 0x48, 8);
    wr16(obj + 4, rd16(obj + 4) + 2);
    if (!(rd16(v_gameFrames) & 7)) QueueSoundUnless2(0x4C);
}

/* $040B9C. State 2, 8 frames, then state 0 again. */
void SnakePartWait(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) - 2);
}

/* $040BAA. A piece (slot) at the part, thrown left at 1-4 and up at 0-3 by the random number,
 * one of four mappings, the attribute word $C000. */
void SnakePiece(uint16_t obj, uint16_t slot)
{
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    wr16(slot + 0x18, (uint16_t)((rd8(v_random + 1) & 3) - 4));
    wr16(slot + 0x1C, (uint16_t)-(rd8(v_random) & 3));
    wr32(slot + 8, rom32(PIECE_MAPS + (rd16(v_random) & 3) * 4));
    wr16(slot + 0xE, 0xC000);
}

/* $040BFC. Every 16 frames the heading turns 8 toward the goal (left as it is when the goal is
 * straight behind), the speed along the heading, the sines times SNAKE_SPEED_X and _Y. */
void SnakeSteer(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 0xF)) {
        uint16_t dx = (uint16_t)(rd16(SNAKE_GOAL_X) - rd16(v_camX) - rd16(obj + 0x10));
        uint32_t dy = (uint16_t)(rd16(SNAKE_GOAL_Y) - rd16(obj + 0x14));
        uint32_t a0;
        uint16_t to = AngleIndex(dx, &dy, &a0);
        uint16_t off = (uint16_t)((rd16(SNAKE_ANGLE) + 0x100 - to) & 0x1FF);
        if (off != 0x100) wr16(SNAKE_TURN, off >= 0x100 ? 8 : 0xFFF8);
    }
    wr16(SNAKE_ANGLE, (uint16_t)(rd16(SNAKE_ANGLE) + rd16(SNAKE_TURN)));
    wr16(SNAKE_ANGLE, rd16(SNAKE_ANGLE) & 0x1FF);
    uint16_t a = (uint16_t)((rd16(SNAKE_ANGLE) + 0x100) & 0x1FE);
    int32_t vx = (int16_t)rom16(BOSS_SINES + a) * (int16_t)rd16(SNAKE_SPEED_X);
    int32_t vy = (int16_t)rom16(BOSS_SINES - 0x80 + a) * (int16_t)rd16(SNAKE_SPEED_Y);
    wr32(obj + 0x18, (uint32_t)vx);
    wr32(obj + 0x1C, (uint32_t)vy);
}

/* $040C82. Every other frame the mapping's cycle (+$54, 0-$1D) steps, the script from the
 * table, back and forth through 0-$F. */
void SnakeMapping(uint16_t obj)
{
    /* charged by instruction (the 68000's times), the median was 142, the stepping frames' */
    if (rd16(v_gameFrames) & 1) { cpu_charge_insn(12 + 8 + 10 + 16); return; }
    uint32_t c = 12 + 8 + 8 + 16 + 16;
    wr16(obj + 0x54, rd16(obj + 0x54) + 1);
    if (rd16(obj + 0x54) == 0x1E) { wr16(obj + 0x54, 0); c += 8 + 16; } else c += 10;
    uint16_t i = rom16(BODY_SCRIPTS + rd16(obj + 0x54) * 2);
    cpu_charge_insn(c + 12 + 4 + 14 + 4 + 20);
    SetObjectScript(obj, (uint16_t)(i + i));
    cpu_charge_insn(16);
}
