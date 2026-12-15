/* The scripted player of stage 19 (v_playerMode bit 0, SevenForceFrame in place of the states)
 * flying with the pad, its own states (the table at $19E16 by +4), standing 0, walking 2,
 * choosing a weapon 4, the dash 6 and its start 8, knocked back $A, back to standing $C. */
#include "game.h"

#define P(o) ((uint16_t)(obj + (o)))

/* $019DAE. The frame, the palette and the aim, a hit (bit 6 of +$22, SevenHit) or the fire
 * button and the state, falling below y $158 stops, then the priority, the buttons kept, the
 * blinking, the box and the centre. */
void SevenForceFrame(uint16_t obj)
{
    /* charged by instruction (the 68000's times, jsr abs.l 20, bsr.w 18, bclr #,d16 20, clr.l
     * d16 24, move.b d16,d16 20), paid before each call, PlayerCentre's 152 (reached by jmp,
     * no cost of its own) here. The fit was 422, all but 20 of it after the calls. */
    cpu_charge_insn(20);
    PlayerPalette();
    cpu_charge_insn(20);
    PlayerAim(obj);
    if (bit8(P(0x22), 6)) {
        clr8(P(0x22), 6);
        cpu_charge_insn(20 + 8 + 18);
        SevenHit(obj);
        cpu_charge_insn(10);
    } else {
        cpu_charge_insn(20 + 10 + 20);
        PlayerFireButton(obj);
        cpu_charge_insn(18);
        SevenState(obj);
    }
    uint32_t c = 12;
    if ((int16_t)rd16(P(0x1C)) < 0) c += 10;
    else if (c += 8 + 16, (int16_t)(rd16(P(0x14)) - 0x158) < 0) c += 10;
    else { wr32(P(0x1C), 0); c += 8 + 24; }
    cpu_charge_insn(c + 20);
    PlayerPriority(obj);
    wr8(P(0x6B), rd8(P(0x69)));
    cpu_charge_insn(20 + 20);
    PlayerBlink(obj);
    cpu_charge_insn(20);
    PlayerBox(obj);
    wr8(v_playerFrameFlags, 0);
    cpu_charge_insn(16 + 12 + 152);                       /* clr.b, jmp PlayerCentre and its instructions */
    PlayerCentre(obj);
}

/* loc_19E24, standing (state 0), stopped, the box $1C, facing the aim, its instructions (to the
 * jmp to PlayerFaceAim) take STAND_CYCLES */
#define STAND_CYCLES (16 + 20 + 16 + 16 + 24 + 16 + 16 + 16 + 12)
static void stand(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    clr8(v_fireFlags, 0);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0);
    wr32(P(0x18), 0);
    wr16(P(0x48), 0);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x1C);
    PlayerFaceAim(obj);
}

/* $019E06. The state's routine (the table at $19E16 from $19E24). */
void SevenState(uint16_t obj)
{
    switch (0x019E24u + rom16(0x019E16u + rd16(P(4)))) {
    case SYM_SevenStanding: SevenStanding(obj); return;
    case SYM_SevenWalking: SevenWalking(obj); return;
    case SYM_SevenChoosing: SevenChoosing(obj); return;
    case SYM_SevenDash: SevenDash(obj); return;
    case SYM_SevenDashStart: SevenDashStart(obj); return;
    case SYM_SevenKnocked: SevenKnocked(obj); return;
    default: stand(obj); return;           /* loc_19E24 */
    }
}

/* the arms $E8F3A ($E8F6A on even frames) */
static uint32_t arms(void) { return bit8(v_gameFrames + 1, 0) ? 0x0E8F3A : 0x0E8F6A; }

/* loc_1A250, the body $E8972 with the arms */
static void look_plain(uint16_t obj)
{
    uint32_t list = 0x0E8972, parts = arms();
    uint16_t out;
    PlayerSprites(obj, 0xFF, 0xFE, &list, &parts, &out);
}

/* loc_1A208, fire held, the aimed look ($172F8, $198B2) firing, else facing the pad, plain.
 * Timed, its instructions charged (movea.l # 12, btst 16, lea abs.l 12, jsr and jmp abs.l), as
 * for the states that reach it by bra.w, else its time is the caller's fit. */
static void look_timed(uint16_t obj, int timed)
{
    uint32_t parts = arms();
    uint32_t c = 12 + 16 + (bit8(v_gameFrames + 1, 0) ? 10 : 8 + 12) + 16;
    if (bit8(P(0x69), 4)) {
        if (timed) {
            cpu_charge_insn(c + 10 + 12 + 4 + 4 + 12 + 12);
            LookFireAimedTimed(obj, 0x0172F8, 0x0198B2, 0, 0xFF, parts);
        } else LookFireAimed(obj, 0x0172F8, 0x0198B2, 0, 0xFF, parts);
        return;
    }
    if (timed) cpu_charge_insn(c + 8 + 20);
    PlayerFaceByPad(obj);
    if (timed) cpu_charge_insn(12 + 4 + 4 + 12);
    uint32_t list = 0x0E8972;
    uint16_t out;
    PlayerSprites(obj, 0xFF, 0xFE, &list, &parts, &out);
}

/* loc_19F10, walking (state 2) */
static void walk_start(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    wr16(P(4), 2);
    wr16(P(0x48), 4);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x1C);
    PlayerFaceAim(obj);
}

/* the dash's start reached by a branch, its instructions charged (c before it), jsr abs.l 20,
 * move.b #,abs.w 16, five move.w #,d16 16, move.l #,d16 24, btst 16, neg.l d16 24, rts */
static void dash_start_timed(uint16_t obj, uint32_t c)
{
    cpu_charge_insn(c + 20);
    PlayerDashShield(obj);
    cpu_charge_insn(16 + 20);
    wr8(v_padMask, 0x7F);
    ClearShots16();
    wr16(P(4), 8);
    wr16(P(0x48), 0xFFFC);
    wr16(P(0x4A), 0xA);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x1C);
    wr32(P(0x18), 0xFFFE0000u);
    if (!bit8(P(0xE), 3)) { wr32(P(0x18), 0 - rd32(P(0x18))); cpu_charge_insn(5 * 16 + 24 + 16 + 8 + 24 + 16); }
    else cpu_charge_insn(5 * 16 + 24 + 16 + 10 + 16);
}

/* $01A1F2. Both speeds halved. */
void SevenHalfSpeeds(uint16_t obj)
{
    wr32(P(0x18), (uint32_t)((int32_t)rd32(P(0x18)) >> 1));
    wr32(P(0x1C), (uint32_t)((int32_t)rd32(P(0x1C)) >> 1));
}

/* $019E9A. A pressed, with down the fire mode toggles (sound $A3), else, the cooldown out, the
 * weapon choice (state 4), Z clear. */
int SevenWeaponChoice(uint16_t obj)
{
    if (!bit8(P(0x6A), 6)) return 0;
    if (bit8(P(0x69), 1)) {
        wr8(v_padMask, 0x7F);
        wr16(v_shotMode, rd16(v_shotMode) ^ 2);
        QueueSoundUnless2(0xA3);
        return 0;
    }
    if ((int16_t)rd16(v_weaponCooldown) >= 0) return 0;
    wr16(v_weaponSaved, rd16(v_weaponSlot));
    wr16(v_weaponState, 0x12);
    wr8(v_padMask, 0x7F);
    wr16(v_orbitDX, 0);
    wr16(v_orbitDY, 0xFFEE);
    wr16(P(4), 4);
    wr16(P(0x5C), 0x1C);
    return 1;
}

/* $019F70. Jump pressed, the dash (state 6), the pad masked to $73, the shots cleared, sound
 * $A6, the fall flag, $C frames, the speed (+$48) $78000 toward the way held (or faced), the
 * full-health dash hurts (PlayerDashHurt, $E8E6A), else $E86AA (never ran), Z clear. */
int SevenDashCheck(uint16_t obj)
{
    if (!bit8(P(0x6A), 5)) return 0;
    wr16(P(4), 6);
    wr8(v_padMask, 0x73);
    ClearShots16();
    QueueSoundUnless2(0xA6);
    wr8(v_fallFlags, 1);
    wr16(P(0x50), 0xC);
    wr16(P(0x12), 0);
    wr32(P(0x18), 0);
    wr32(P(0x1C), 0);
    if (bit8(P(0x69), 2) || (!bit8(P(0x69), 3) && !bit8(P(0xE), 3))) {
        wr32(P(0x48), 0xFFF88000u);
        clr8(P(0xE), 3);
    } else {
        wr32(P(0x48), 0x78000);
        set8(P(0xE), 3);
    }
    if (!rd16(v_healthLost) && !bit8(v_playerAction + 1, 7)) {
        PlayerDashHurt(obj);
        wr32(P(8), 0x0E8E6A);
        wr16(v_healthLost, 0x78);
        return 1;
    }
    wr32(P(8), 0x0E86AA);
    wr16(v_healthLost, 0x78);
    return 1;
}

/* $019E56. Standing (state 0), the box $1C, the speeds halved, the dust, the choice, the dash,
 * fire twice (the dash's start), a direction held (not with fire in the held mode) walks, the
 * look. */
void SevenStanding(uint16_t obj)
{
    /* charged by instruction, paid before each call (the helpers it reaches by branch, the
     * dash's start, walk_start and the look, charged here), the fit was 734, all but 34 of it
     * after the calls */
    wr16(P(0x5C), 0x1C);
    cpu_charge_insn(16 + 18);
    SevenHalfSpeeds(obj);
    cpu_charge_insn(20);
    PlayerDust(obj);
    cpu_charge_insn(18);
    if (SevenWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (SevenDashCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(v_fireFlags, 0)) { dash_start_timed(obj, c + 10); return; }
    c += 12 + 16;
    int walk;
    if (!bit8(P(0x69), 4)) { c += 10; walk = 1; }
    else if (c += 8 + 12, rd16(v_shotMode)) { c += 10 + 10; walk = 0; }
    else { c += 8; walk = 1; }
    if (walk) {
        c += 12 + 8;
        if (rd8(P(0x69)) & 0xF) { cpu_charge_insn(c + 10 + 16 + 64 + 12); walk_start(obj); return; }
        c += 12 + 10;
    }
    cpu_charge_insn(c);
    look_timed(obj, 1);
}

/* $019EE4. Choosing (state 4), the choice over, standing, the speeds halved, the plain look. */
void SevenChoosing(uint16_t obj)
{
    if ((int16_t)(rd16(v_weaponState) - 0x12) < 0) { stand(obj); return; }
    SevenHalfSpeeds(obj);
    look_plain(obj);
}

/* $01A152. Flying with the pad, the direction held (the angle from $1A1E2) pushes each speed
 * by twice its sine, to a limit (14 times it for y, 18 for x), a speed against its limit's
 * way is halved instead. */
void SevenSteer(uint16_t obj)
{
    uint16_t a = (uint16_t)(rom8(0x01A1E2u + (rd8(P(0x69)) & 0xF)) << 1);
    int16_t sy = (int16_t)rom16(0x01B514u - 0x80 + a), sx = (int16_t)rom16(0x01B514u + a);
    int32_t ly = sy * 0xE, lx = sx * 0x12;
    uint32_t vy = (uint32_t)(int32_t)sy << 1, vx = (uint32_t)(int32_t)sx << 1;
    vy += rd32(P(0x1C));
    if ((int32_t)vy < 0) {
        if (ly == 0) {
            wr32(P(0x1C), (uint32_t)ly);
        } else if (ly > 0) {
            wr32(P(0x1C), (uint32_t)((int32_t)rd32(P(0x1C)) >> 1));
        } else {
            if ((int32_t)((uint32_t)ly - vy) >= 0) vy = (uint32_t)ly;
            wr32(P(0x1C), vy);
        }
    } else {
        if (ly < 0) {
            wr32(P(0x1C), (uint32_t)((int32_t)rd32(P(0x1C)) >> 1));
        } else {
            if ((int32_t)((uint32_t)ly - vy) < 0) vy = (uint32_t)ly;
            wr32(P(0x1C), vy);
        }
    }
    vx += rd32(P(0x18));
    if ((int32_t)vx < 0) {
        if (lx == 0) {
            vx = (uint32_t)lx;
            wr32(P(0x18), vx);
        } else if (lx > 0) {
            wr32(P(0x18), (uint32_t)((int32_t)rd32(P(0x18)) >> 1));
        } else {
            if ((int32_t)((uint32_t)lx - vx) >= 0) vx = (uint32_t)lx;
            wr32(P(0x18), vx);
        }
    } else {
        if (lx < 0) {
            wr32(P(0x18), (uint32_t)((int32_t)rd32(P(0x18)) >> 1));
        } else {
            if ((int32_t)((uint32_t)lx - vx) < 0) vx = (uint32_t)lx;
            wr32(P(0x18), vx);
        }
    }
    reg_d2 = vx;
}

/* $019F36. Walking (state 2), the choice, the dash, fire twice, fire held in the held mode, or
 * no direction, standing, else steering and the look. */
void SevenWalking(uint16_t obj)
{
    /* charged by instruction, paid before each call (as SevenStanding, stand's 152 too), the fit
     * was 732, all but 18 of it after the calls */
    cpu_charge_insn(18);
    if (SevenWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (SevenDashCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(v_fireFlags, 0)) { dash_start_timed(obj, c + 10); return; }
    c += 12 + 16;
    if (!bit8(P(0x69), 4)) c += 10;
    else if (c += 8 + 12, rd16(v_shotMode)) { cpu_charge_insn(c + 10 + STAND_CYCLES); stand(obj); return; }
    else c += 12;
    c += 12 + 8;
    if (!(rd8(P(0x69)) & 0xF)) { cpu_charge_insn(c + 10 + STAND_CYCLES); stand(obj); return; }
    cpu_charge_insn(c + 12 + 18);
    SevenSteer(obj);
    cpu_charge_insn(10);
    look_timed(obj, 1);
}

/* $01A06A. A step of the dash, x on by the speed (+$48). */
void SevenDashStep(uint16_t obj)
{
    wr32(P(0x10), rd32(P(0x10)) + rd32(P(0x48)));
}

/* $01A01C. The dash (state 6), with v_playerFrameFlags clear its frames (+$50) run down, three
 * steps a frame, the trail, over, the shield's slot freed and standing. */
void SevenDash(uint16_t obj)
{
    if (!rd8(v_playerFrameFlags)) {
        wr16(P(0x50), (uint16_t)(rd16(P(0x50)) - 1));
        if ((int16_t)rd16(P(0x50)) >= 0) {
            wr16(v_dashFlag, 1);
            set8(P(0x21), 6);
            set8(P(0x23), 4);
            SevenDashStep(obj);
            SevenDashStep(obj);
            SevenDashStep(obj);
            set8(v_playerAction, 4);
            DashTrailSpawn(obj);
            return;
        }
    }
    wr16(0xC5C0, 0);
    clr8(v_fireFlags, 0);
    clr8(P(0x21), 6);
    clr8(P(0x23), 4);
    wr16(v_fallFlags, 0);
    stand(obj);
}

/* $01A0BA. The dash's start (state 8), +$4A frames of its look, then standing. */
void SevenDashStart(uint16_t obj)
{
    wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
    if ((int16_t)rd16(P(0x4A)) < 0) { stand(obj); return; }
    LookDashStart(obj);
}

/* $01A0C8. Hit, sound $19, v_playerDeath $8000, the shots cleared, state $A for $10 frames,
 * speed x 3.5 the way of what hit (v_knockSpeed's sign, 0, backwards). */
void SevenHit(uint16_t obj)
{
    QueueSoundUnless2(0x19);
    wr8(v_padMask, 0x7F);
    wr16(v_playerDeath, 0x8000);
    ClearShots();
    wr16(P(4), 0xA);
    wr16(P(0x48), 0x10);
    int16_t k = (int16_t)rd16(v_knockSpeed);
    if (k) {
        wr32(P(0x18), k < 0 ? 0xFFFC8000u : 0x38000u);
        return;
    }
    wr32(P(0x18), 0xFFFC8000u);
    if (!bit8(P(0xE), 3)) wr32(P(0x18), 0 - rd32(P(0x18)));
}

/* $01A122. Knocked back (state $A), the hurt sprites, +$48 frames, then back (v_playerDeath 0,
 * shown $CC00, no collision but bit 7) and standing. */
void SevenKnocked(uint16_t obj)
{
    uint32_t list = 0x0E8BAA, parts = 0x0E89C2;
    uint16_t out;
    PlayerSprites(obj, 0xFF, 0xFF, &list, &parts, &out);
    wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
    if ((int16_t)rd16(P(0x48)) >= 0) return;
    wr16(v_playerDeath, 0);
    wr16(P(2), 0xCC00);
    wr8(P(0x21), 0x80);
    stand(obj);
}
