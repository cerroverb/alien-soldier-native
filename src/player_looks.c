/* The player's looks, which sprite lists the states hand PlayerSprites (the body at $E8972 and
 * the arms or legs of the moment, their offsets by the frame), the aimed ones that fire
 * (LookFireAimed, then PlayerFire), the dust of the feet, the spin's sparks, the dash's trail. */
#include "game.h"

#define P(o) ((uint16_t)(obj + (o)))

#define BODY        0x0E8972u    /* the standing body */
#define SINE_TABLE  0x01B514u    /* words, $200 bytes a turn, x's from +0, y's from -$80 */
#define WALK_BODIES 0x016F8Cu    /* 8 longs, the walk's bodies by +$48 */
#define WALK_LEGS   0x016FACu    /* 8 longs, its legs */

static void sprites(uint16_t obj, uint8_t dx, uint8_t dy, uint32_t list, uint32_t parts)
{
    uint16_t out;
    PlayerSprites(obj, dx, dy, &list, &parts, &out);
}

/* loc_16EC8. Idle, the arms $E8942, the body moved by the frame's offsets ($16EEA). */
void LookIdle(uint16_t obj)
{
    uint16_t i = (uint16_t)(((int16_t)rd16(v_gameFrames) >> 2) & 6);
    sprites(obj, rom8(0x016EEAu + i), rom8(0x016EEBu + i), BODY, 0x0E8942);
}

/* loc_16EF8. Crouched flat, the legs $E8F0A, the offsets $16F2E by the frame. */
void LookCrouchFlat(uint16_t obj)
{
    uint16_t i = (uint16_t)(((int16_t)rd16(v_gameFrames) >> 2) & 6);
    sprites(obj, rom8(0x016F2Eu + i), rom8(0x016F2Fu + i), BODY, 0x0E8F0A);
}

/* loc_16EF2. Crouching, flat once +$48 is negative, before, the legs $E89C2 8 down. */
void LookCrouch(uint16_t obj)
{
    if ((int16_t)rd16(P(0x48)) < 0) { LookCrouchFlat(obj); return; }
    sprites(obj, 0, 8, BODY, 0x0E89C2);
}

/* loc_16F36. Walking, facing the way held, every 4 frames the next of 8 steps (+$48 by 4, the
 * steps 0 and $10 sound $D6), its body and legs. */
static void look_walk(uint16_t obj, int timed)
{
    /* timed, bclr #,d16 20, btst 16, bne.s (bset 20), subq.w #,d16 16, bmi.s (rts 16), move.w #,d16
     * 16, addq.w 16, andi.w #,d16 20, move.w d16 12, the cmpi.w 8 and their branches, move.b # 8,
     * jsr abs.l 20, the two movea.l (d8,pc,Xn) 14, the two moveq, bra.w */
    uint32_t c = 20 + 16 + (bit8(P(0x69), 2) ? 10 : 8 + 20) + 16;
    clr8(P(0xE), 3);
    if (!bit8(P(0x69), 2)) set8(P(0xE), 3);
    wr16(P(0xC), (uint16_t)(rd16(P(0xC)) - 1));
    if ((int16_t)rd16(P(0xC)) >= 0) { if (timed) cpu_charge_insn(c + 8 + 16); return; }
    c += 10 + 16 + 16 + 20 + 12 + 8;
    wr16(P(0xC), 3);
    wr16(P(0x48), (uint16_t)((rd16(P(0x48)) + 4) & 0x1C));
    uint16_t step = rd16(P(0x48));
    c += step == 0x10 ? 10 : 8 + 8 + (step ? 10 : 8);
    if (step == 0x10 || step == 0) {
        if (timed) cpu_charge_insn(c + 8 + 20);
        c = 0;
        QueueSoundUnless2(0xD6);
    }
    if (timed) cpu_charge_insn(c + 14 + 14 + 4 + 4 + 10);
    sprites(obj, 0, 0, rom32(WALK_BODIES + step), rom32(WALK_LEGS + step));
}

void LookWalk(uint16_t obj) { look_walk(obj, 0); }

/* the same, its instructions charged (the caller's own time on the oracle) */
void LookWalkTimed(uint16_t obj) { look_walk(obj, 1); }

/* $016FEC. The firing walk's step, every 5 frames the next of 6 (+$48 by 4, the steps 0 and
 * $C sound $D6), the legs ($1703A) and their dy ($1702E) of the step before. */
uint32_t WalkFireStep(uint16_t obj, uint16_t *dy)
{
    uint16_t step = rd16(P(0x48));
    wr16(P(0xC), (uint16_t)(rd16(P(0xC)) - 1));
    if ((int16_t)rd16(P(0xC)) < 0) {
        wr16(P(0xC), 4);
        wr16(P(0x48), (uint16_t)(rd16(P(0x48)) + 4));
        if ((int16_t)(rd16(P(0x48)) - 0x18) >= 0) wr16(P(0x48), 0);
        if (step == 0 || step == 0xC) QueueSoundUnless2(0xD6);
    }
    *dy = rom16(0x01702Eu + (step >> 1));
    return rom32(0x01703Au + step);
}

/* $01717A. The firing walk's step with the walk's legs, every 4 frames the next of 8, their dy
 * from $171BA. */
uint32_t WalkFireStepFast(uint16_t obj, uint16_t *dy)
{
    uint16_t step = rd16(P(0x48));
    wr16(P(0xC), (uint16_t)(rd16(P(0xC)) - 1));
    if ((int16_t)rd16(P(0xC)) < 0) {
        wr16(P(0xC), 3);
        wr16(P(0x48), (uint16_t)((rd16(P(0x48)) + 4) & 0x1C));
        if (step == 0x10 || step == 0) QueueSoundUnless2(0xD6);
    }
    *dy = rom16(0x0171BAu + (step >> 1));
    return rom32(WALK_LEGS + step);
}

/* loc_17274 (table $172BC), loc_1727A (table $172F8). The aimed look, the arms by the aim
 * (+$9E, the table's 5 lists, picked through $176E2, or $176F2 upside down) moved by the
 * frame's offsets (from the table's +$14, 4 a list), with the parts given, then the shot. */
static void look_fire_aimed(uint16_t obj, uint32_t table, uint32_t offsets, uint8_t dx, uint8_t dy, uint32_t parts, int timed)
{
    uint32_t pick = bit8(P(0xE), 4) ? 0x0176F2u : 0x0176E2u;
    uint16_t i = rom16(pick + 2 * rd8(P(0x9E)));
    uint32_t arms = rom32(table + i);
    i = (uint16_t)(i * 2 + (rd16(v_gameFrames) & 6));
    dy = (uint8_t)(dy + rom8(table + 0x14 + i));
    dx = (uint8_t)(dx + rom8(table + 0x15 + i));
    /* from loc_1727A, lea, nop, btst, beq.s (lea, nop), moveq, move.b, asl.w #1, the list's
     * word and long, asl.w #1, move.w, andi.w, add.w, the two offsets, bsr.w */
    if (timed) cpu_charge_insn(8 + 4 + 16 + (bit8(P(0xE), 4) ? 8 + 8 + 4 : 10) + 134);
    sprites(obj, dx, dy, arms, parts);
    PlayerFireTimed(obj, offsets, timed);
}

void LookFireAimed(uint16_t obj, uint32_t table, uint32_t offsets, uint8_t dx, uint8_t dy, uint32_t parts)
{
    look_fire_aimed(obj, table, offsets, dx, dy, parts, 0);
}

/* the same, its instructions from loc_1727A charged (the caller's own time on the oracle) */
void LookFireAimedTimed(uint16_t obj, uint32_t table, uint32_t offsets, uint8_t dx, uint8_t dy, uint32_t parts)
{
    look_fire_aimed(obj, table, offsets, dx, dy, parts, 1);
}

/* $016FCC. Walking backwards and firing on a ceiling, the step, the aim from $198F2. */
void LookFireBackwardsCeiling(uint16_t obj)
{
    uint16_t dy;
    uint32_t legs = WalkFireStep(obj, &dy);
    LookFireAimed(obj, 0x0172BC, 0x0198F2, 1, (uint8_t)(dy + 3), legs);
}

/* $016FDC. Walking backwards and firing, the aim from $198B2. */
void LookFireBackwards(uint16_t obj)
{
    uint16_t dy;
    uint32_t legs = WalkFireStep(obj, &dy);
    LookFireAimed(obj, 0x0172BC, 0x0198B2, 1, (uint8_t)(dy + 3), legs);
}

/* loc_17052. Standing and firing on a ceiling, the held mode's arms ($172F8, $198F2) or the
 * other ($19912). */
void LookFireStandingCeiling(uint16_t obj)
{
    /* charged by instruction, as LookFireStanding (the same code at $017052) */
    if (rd16(v_shotMode)) {
        cpu_charge_insn(12 + 8 + 12 + 4 + 4 + 8 + 4 + 12 + 10);
        look_fire_aimed(obj, 0x0172F8, 0x0198F2, 0, 0, 0x0E8942, 1);
    } else {
        cpu_charge_insn(12 + 10 + 12 + 4 + 4 + 12 + 10 + 8 + 4);
        look_fire_aimed(obj, 0x0172BC, 0x019912, 0xFF, 4, 0x0E8992, 1);
    }
}

/* loc_17086. Standing and firing. */
void LookFireStanding(uint16_t obj)
{
    /* charged by instruction (PlayerStanding's own time on the oracle, its only caller)
     * tst.w, beq.s, the lea, moveq's, movea.l and bra.w (and loc_17274's lea, nop) */
    if (rd16(v_shotMode)) {
        cpu_charge_insn(12 + 8 + 12 + 4 + 4 + 8 + 4 + 12 + 10);
        look_fire_aimed(obj, 0x0172F8, 0x0198B2, 0, 0, 0x0E8942, 1);
    } else {
        cpu_charge_insn(12 + 10 + 12 + 4 + 4 + 12 + 10 + 8 + 4);
        look_fire_aimed(obj, 0x0172BC, 0x0198D2, 0xFF, 4, 0x0E8992, 1);
    }
}

/* loc_17132. Still, fire held, on a ceiling. */
void LookFireStillHeldCeiling(uint16_t obj)
{
    LookFireAimed(obj, 0x0172BC, 0x019912, 0, 12, 0x0E89C2);
}

/* loc_17146. Still, fire held. */
void LookFireStillHeld(uint16_t obj)
{
    LookFireAimed(obj, 0x0172BC, 0x0198D2, 0, 12, 0x0E89C2);
}

/* loc_170BA. Crouching and firing on a ceiling, before +$48 is negative the still one, then
 * flat, by the fire mode. */
void LookFireCrouchingCeiling(uint16_t obj)
{
    if ((int16_t)rd16(P(0x48)) >= 0) { LookFireStillHeldCeiling(obj); return; }
    if (rd16(v_shotMode)) LookFireAimed(obj, 0x0172F8, 0x019902, 0, 17, 0x0E8F0A);
    else LookFireAimed(obj, 0x0172BC, 0x019922, 0xFF, 19, 0x0E89F2);
}

/* loc_170F6. Crouching and firing. */
void LookFireCrouching(uint16_t obj)
{
    if ((int16_t)rd16(P(0x48)) >= 0) { LookFireStillHeld(obj); return; }
    if (rd16(v_shotMode)) LookFireAimed(obj, 0x0172F8, 0x0198C2, 0, 17, 0x0E8F0A);
    else LookFireAimed(obj, 0x0172BC, 0x0198E2, 0, 19, 0x0E89F2);
}

/* loc_1715A. Walking forwards and firing on a ceiling. */
void LookFireWalkingCeiling(uint16_t obj)
{
    uint16_t dy;
    uint32_t legs = WalkFireStepFast(obj, &dy);
    LookFireAimed(obj, 0x0172BC, 0x019912, 0xFF, (uint8_t)(dy + 3), legs);
}

/* loc_1716A. Walking forwards and firing. */
void LookFireWalking(uint16_t obj)
{
    uint16_t dy;
    uint32_t legs = WalkFireStepFast(obj, &dy);
    LookFireAimed(obj, 0x0172BC, 0x0198D2, 0xFF, (uint8_t)(dy + 3), legs);
}

/* loc_171CA. The animation on by step, at 0, facing the aim. */
void PlayerAnimFace(uint16_t obj, uint16_t step)
{
    PlayerAnimStep(obj, step);
    if (!rd16(P(0x52))) PlayerFaceAim(obj);
}

/* loc_17334. The dash's start, every 3 frames the next look (+$48 by 4, $1735E's bodies,
 * $1736E's legs, the offsets $1737E). */
void LookDashStart(uint16_t obj)
{
    wr16(P(0xC), (uint16_t)(rd16(P(0xC)) - 1));
    if ((int16_t)rd16(P(0xC)) < 0) {
        wr16(P(0xC), 2);
        wr16(P(0x48), (uint16_t)(rd16(P(0x48)) + 4));
    }
    uint16_t i = rd16(P(0x48));
    sprites(obj, rom8(0x01737Eu + (i >> 1)), rom8(0x01737Fu + (i >> 1)), rom32(0x01735Eu + i), rom32(0x01736Eu + i));
}

/* $017514. The dust of the feet, with fire released, on 1 random in 8 (the random long's bits
 * 13-15 of its low word clear), a piece slot, the effect $2AE58 at a random angle, each speed
 * doubled 0-3 times, at a random x within 16 of the player's, 16 above its y (up to 15 down). */
void PlayerDust(uint16_t obj)
{
    /* charged by instruction (btst #,d16(a5) 16, bne.w 10 or 12, rts 16), paid before each call */
    if (bit8(P(0x69), 4)) { cpu_charge_insn(16 + 10 + 16); return; }
    if (rd16((uint16_t)(v_random + 2)) & 0xE000) { cpu_charge_insn(16 + 12 + 12 + 8 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 12 + 8 + 12 + 18);         /* the tests, bsr.w */
    uint16_t piece;
    if (!FindPieceSlot(&piece)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(12 + 12 + 20);                        /* bne.w, lea, jsr */
    SpawnEffect(piece, 0x02AE58);
    uint16_t a = rd16(v_random) & 0x1FE;
    int32_t vy = (int16_t)rom16(SINE_TABLE - 0x80 + a), vx = (int16_t)rom16(SINE_TABLE + a);
    unsigned ny = rd16(v_random) & 3, nx = ((int16_t)rd16(v_random) >> 1) & 3;
    vy = (int32_t)((uint32_t)vy << ny);
    vx = (int32_t)((uint32_t)vx << nx);
    wr32((uint16_t)(piece + 0x1C), (uint32_t)vy);
    wr32((uint16_t)(piece + 0x18), (uint32_t)vx);
    reg_d2 = (uint32_t)vx;
    /* lea, move.w, andi.w, the two move.w (d8,a1,d0.w) 14, the two ext.l, move.w, andi.w, asl.l
     * 8+2n, move.w, asr.w #1, andi.w, asl.l, the two move.l to d16(a0) 16, movem.l 16, jsr */
    cpu_charge_insn(12 + 12 + 8 + 14 + 14 + 4 + 4 + 12 + 8 + 8 + 2 * ny + 12 + 8 + 8 + 8 + 2 * nx
                    + 16 + 16 + 16 + 20);
    Random();
    wr16((uint16_t)(piece + 0x10), (uint16_t)((rd8(v_random) & 0x1F) - 0x10 + rd16(P(0x10))));
    wr16((uint16_t)(piece + 0x14), (uint16_t)((rd8((uint16_t)(v_random + 1)) & 0x1F) - 16 + rd16(P(0x14))));
    /* movem.l 20, move.b, andi.w, subi.w, add.w, move.w, moveq, btst, beq.s (moveq), move.b,
     * andi.w, sub.w, add.w, move.w, rts */
    cpu_charge_insn(20 + 12 + 8 + 8 + 12 + 12 + 4 + 16 + (bit8(P(0xE), 4) ? 10 : 12) + 12 + 8 + 4 + 12 + 12
                    + 16);
}

/* $0176A0. A spark of the spin in slot `slot`, Spark88, the player's bucket, the speeds from
 * the angle (times 2^shift), at x, 8 above the player, the slot after it. */
uint16_t SpinSpark(uint16_t obj, uint16_t slot, uint16_t x, uint16_t shift, uint16_t angle)
{
    Spark88(slot);
    wr8((uint16_t)(slot + 0x20), rd8(P(0x20)));
    angle &= 0x1FE;
    int32_t vy = (int16_t)rom16(SINE_TABLE - 0x80 + angle), vx = (int16_t)rom16(SINE_TABLE + angle);
    vy = (int32_t)((uint32_t)vy << (shift & 63));
    vx = (int32_t)((uint32_t)vx << (shift & 63));
    wr32((uint16_t)(slot + 0x1C), (uint32_t)vy);
    wr32((uint16_t)(slot + 0x18), (uint32_t)vx);
    reg_d2 = (uint32_t)vx;
    wr16((uint16_t)(slot + 0x14), (uint16_t)(rd16(P(0x14)) - 8));
    wr16((uint16_t)(slot + 0x10), x);
    return (uint16_t)(slot + 0x60);
}

/* loc_17642. The spin's three sparks from $C2C0 (the mapping $E9560), 8 behind the player, at
 * angles $40 apart from $C0 (facing right) or $1E0, speeds times 8. */
void SpinSparks(uint16_t obj)
{
    /* charged by instruction (the spin's start's own time on the oracle, its only caller)
     * movea.w, move.w, the two moveq, btst, beq.s and the two ways, a spark's move.l and bsr.s,
     * addi.w and dbf, rts */
    uint16_t slot = 0xC2C0, x = rd16(P(0x10)), angle;
    uint32_t c = 8 + 12 + 4 + 4 + 16 + (bit8(P(0xE), 3) ? 8 + 8 + 4 + 10 : 10 + 4 + 8);
    if (bit8(P(0xE), 3)) { angle = 0xC0; x = (uint16_t)(x - 8); }
    else { x = (uint16_t)(x + 8); angle = 0x1E0; }
    for (int n = 2; n >= 0; n--) {
        wr32((uint16_t)(slot + 8), 0x0E9560);
        cpu_charge_insn(c + 24 + 18);
        slot = SpinSpark(obj, slot, x, 3, angle);
        angle = (uint16_t)(angle + 0x40);
        c = 8 + (n ? 10 : 14);
    }
    cpu_charge_insn(c + 16);
}

/* loc_177B6. The dash's trail, while $C5C0 holds the shield the mapping $E8EBA ($E8E6A on
 * even frames), else a trail (type $250, $E8680, 3 frames, the player's attribute, its bucket
 * 4 on) at the player's place less the dash's speed, flying back by it, and a spark ($2ADFA,
 * or $2AE14 dashing left) 20 behind, at a random y within 16. */
void DashTrailSpawn(uint16_t obj)
{
    if (rd16(0xC5C0)) {
        wr32(P(8), 0x0E8EBA);
        if (!bit8(v_gameFrames + 1, 0)) wr32(P(8), 0x0E8E6A);
        return;
    }
    uint16_t a;
    if (!ShotSlot12(&a)) return;
    wr16(a, 0x250);
    wr8((uint16_t)(a + 0x21), 0);
    wr16((uint16_t)(a + 2), 0xC880);
    wr32((uint16_t)(a + 8), 0x0E8680);
    wr16((uint16_t)(a + 0xE), rd16(P(0xE)));
    wr8((uint16_t)(a + 0x20), (uint8_t)(rd8(P(0x20)) + 4));
    wr16((uint16_t)(a + 0x48), 3);
    wr16((uint16_t)(a + 0x10), rd16(P(0x10)));
    wr16((uint16_t)(a + 0x14), rd16(P(0x14)));
    uint32_t back = 0 - rd32(P(0x48));
    wr32((uint16_t)(a + 0x18), back);
    wr32((uint16_t)(a + 0x10), rd32((uint16_t)(a + 0x10)) + back);
    wr32((uint16_t)(a + 0x4C), back);
    if (!ShotSlot12(&a)) return;
    uint32_t list = 0x02ADFA;
    wr16((uint16_t)(a + 0x18), 0xFFF4);
    if ((int16_t)rd16(P(0x48)) < 0) {
        list = 0x02AE14;
        wr16((uint16_t)(a + 0x18), 0 - rd16((uint16_t)(a + 0x18)));
    }
    SpawnEffect(a, list);
    wr16((uint16_t)(a + 2), 0x8880);
    wr8((uint16_t)(a + 0x20), (uint8_t)(rd8(P(0x20)) - 4));
    wr16((uint16_t)(a + 0x10), rd16(P(0x10)));
    wr16((uint16_t)(a + 0x14), (uint16_t)((rd8(v_random) & 0x1F) - 0x10 + rd16(P(0x14))));
}
