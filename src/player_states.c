/* The player's states (PlayerState runs one by +4, the table at $15062) and the routines they
 * share, standing, walking, crouching, the jump and the fall, the dash, the ledge, the hit and
 * the grab, the same upside down (on a ceiling, bit 4 of +$E), the fall off the screen and the
 * way back, the fly-ins of a stage's end. The fields, +4 the state, +6 what the terrain met
 * (bit 0 floor, 1 ceiling, 2 a ledge), +$C a frame counter, +$48 and +$4A counters (+$48 also a
 * long, the dash's speed), +$4C/+$4D the look kept while off the screen, +$50 the dash's frames,
 * +$52 the animation's counter, +$5C a box asked for, +$5E the hurt timer, +$69 the buttons held,
 * +$6A pressed, +$9E the aim. The looks (which sprites) are in player_looks.c, the firing in
 * player_fire.c. */
#include "game.h"

#define P(o) ((uint16_t)(obj + (o)))

/* ---- $014F06. The player set up at a stage's start, type 8, shown, hidden until drawn
 * ($4D00), the attribute $4DC0, its box, shielded $40 frames, v_healthLost $78 (the flash
 * before it is right), the camera's last place, then the weapon in use taken up. ---- */
void PlayerInit(void)
{
    uint16_t obj = PLAYER_OBJ;
    wr8(v_padMask, 0x7F);
    wr16(v_camLastX, rd16(v_camX));
    wr16(v_camLastY, rd16(v_camY));
    wr16(obj, 8);
    wr16(P(2), 0x4D00);
    wr16(P(4), 0);
    wr16(P(0xE), 0x4DC0);
    wr16(P(0xDA), 0xB800);
    wr8(P(0x20), 8);
    wr32(P(0x18), 0);
    wr32(P(0x1C), 0);
    wr8(P(0x21), 0x81);
    wr8(P(0x23), 0x10);
    wr32(P(0x28), 0xEC24F60Au);
    wr16(v_healthLost, 0x78);
    wr8(P(0x6B), 0);
    wr16(P(0x9E), 0);
    wr16(P(0x5E), 0x40);
    wr32(v_speedLimit, 0x74000);
    wr32(v_speedLimitY, 0x74000);
    WeaponTake();
}

/* ---- the states' shared ends ---- */

/* loc_151EE, standing (state 0), stopped, facing the aim */
static void stand(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    clr8(v_fireFlags, 0);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0);
    wr32(P(0x18), 0);
    wr16(P(0x48), 0);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 4);
    PlayerFaceAim(obj);
}

/* loc_1546E, standing still (state $A) */
static void stand_still(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0xA);
    wr16(P(0x48), 0);
    wr16(P(0x5C), 4);
    PlayerFaceAim(obj);
}

/* loc_15502, landed (state $16), sound $B1, timed, its instructions charged (move.b, clr.w,
 * the four move.w, move.b, jsr, bra.w) */
static void land_timed(uint16_t obj, int timed)
{
    wr8(v_padMask, 0x7F);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0x16);
    wr16(P(0x48), 2);
    wr16(P(0x4A), 6);
    wr16(P(0x5C), 8);
    if (timed) cpu_charge_insn(16 + 16 + 64 + 8 + 20);
    QueueSoundUnless2(0xB1);
    if (timed) cpu_charge_insn(10);
    PlayerFaceAim(obj);
}

static void land(uint16_t obj) { land_timed(obj, 0); }

/* loc_15694, walking (state 2) */
static void walk_start(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    wr16(P(4), 2);
    wr16(P(0x48), 4);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 4);
    PlayerFaceAim(obj);
}

/* loc_15740, walking and firing (state 4) */
static void walk_fire_start(uint16_t obj)
{
    wr16(P(4), 4);
    wr16(P(0x48), 0);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 4);
}

/* loc_1566C, left or right held, walking backwards fires (state 4) */
static void walk_dir(uint16_t obj)
{
    if (bit8(P(0x69), 3)) {
        if (bit8(P(0xE), 3)) walk_fire_start(obj);
        else walk_start(obj);
        return;
    }
    if (!bit8(P(0x69), 2)) { stand_still(obj); return; }
    if (!bit8(P(0xE), 3)) walk_fire_start(obj);
    else walk_start(obj);
}

/* walk_from_stand's instructions (to its rts, or the bra.w to PlayerFaceAim), walk_start 90,
 * walk_fire_start 80, stand_still 90 */
static uint32_t walk_from_stand_cycles(uint16_t obj)
{
    if (!bit8(P(0x69), 4)) return 16 + 10 + 90;
    if (rd16(v_shotMode)) return 16 + 8 + 12 + 8 + 16;
    uint32_t c = 16 + 8 + 12 + 10 + 16;
    if (bit8(P(0x69), 3)) return c + 8 + 16 + (bit8(P(0xE), 3) ? 10 + 80 : 12 + 10 + 90);
    c += 10 + 16;
    if (!bit8(P(0x69), 2)) return c + 10 + 90;
    return c + 12 + 16 + (bit8(P(0xE), 3) ? 12 + 90 : 10 + 80);
}

/* LookCrouch (loc_16EF2) run inline, its instructions charged, flat (+$48 negative) tst.w, bpl.s,
 * move.w abs.w, asr.w #2, andi.w, the two move.b (d8,pc,Xn), the two movea.l, bra.w, else tst.w,
 * bpl.s, the two moveq, the two movea.l, bra.w */
static void look_crouch_timed(uint16_t obj)
{
    if ((int16_t)rd16(P(0x48)) < 0) cpu_charge_insn(12 + 8 + 12 + 10 + 8 + 14 + 14 + 12 + 12 + 10);
    else cpu_charge_insn(12 + 10 + 4 + 4 + 12 + 12 + 10);
    LookCrouch(obj);
}

/* LookFireCrouching (loc_170F6) run inline, its instructions charged, tst.w, bpl.w, still
 * (loc_17146, movea.l, the two moveq, lea abs.l, bra.w, loc_17274's lea, nop), else tst.w abs.w,
 * beq.s, lea abs.l, the two moveq, the table's lea and nop (loc_17274's with the other table),
 * movea.l, bra.w */
static void look_fire_crouching_timed(uint16_t obj)
{
    if ((int16_t)rd16(P(0x48)) >= 0) {
        cpu_charge_insn(12 + 10 + 12 + 4 + 4 + 12 + 10 + 8 + 4);
        LookFireAimedTimed(obj, 0x0172BC, 0x0198D2, 0, 12, 0x0E89C2);
    } else if (rd16(v_shotMode)) {
        cpu_charge_insn(12 + 12 + 12 + 8 + 12 + 4 + 4 + 8 + 4 + 12 + 10);
        LookFireAimedTimed(obj, 0x0172F8, 0x0198C2, 0, 17, 0x0E8F0A);
    } else {
        cpu_charge_insn(12 + 12 + 12 + 10 + 12 + 4 + 4 + 12 + 10 + 8 + 4);
        LookFireAimedTimed(obj, 0x0172BC, 0x0198E2, 0, 19, 0x0E89F2);
    }
}

/* LookFireCrouchingCeiling (loc_170BA) run inline, its instructions charged, the floor's
 * (loc_170F6) the same code */
static void look_fire_crouching_ceiling_timed(uint16_t obj)
{
    if ((int16_t)rd16(P(0x48)) >= 0) {
        cpu_charge_insn(12 + 10 + 12 + 4 + 4 + 12 + 10 + 8 + 4);
        LookFireAimedTimed(obj, 0x0172BC, 0x019912, 0, 12, 0x0E89C2);
    } else if (rd16(v_shotMode)) {
        cpu_charge_insn(12 + 12 + 12 + 8 + 12 + 4 + 4 + 8 + 4 + 12 + 10);
        LookFireAimedTimed(obj, 0x0172F8, 0x019902, 0, 17, 0x0E8F0A);
    } else {
        cpu_charge_insn(12 + 12 + 12 + 10 + 12 + 4 + 4 + 12 + 10 + 8 + 4);
        LookFireAimedTimed(obj, 0x0172BC, 0x019922, 0xFF, 19, 0x0E89F2);
    }
}

/* walk_from_still's instructions (to its rts, or the bra.w to PlayerFaceAim), stand 150 */
static uint32_t walk_from_still_cycles(uint16_t obj)
{
    if (!bit8(P(0x69), 4)) return 16 + 10 + 90;
    if (rd16(v_shotMode)) return 16 + 8 + 12 + 10 + 150;
    uint32_t c = 16 + 8 + 12 + 12 + 16;
    if (bit8(P(0x69), 3)) return c + 8 + 16 + (bit8(P(0xE), 3) ? 10 + 80 : 12 + 10 + 90);
    c += 10 + 16;
    if (!bit8(P(0x69), 2)) return c + 10 + 90;
    return c + 12 + 16 + (bit8(P(0xE), 3) ? 12 + 90 : 10 + 80);
}

/* loc_1564C, from standing, with fire held in the held mode nothing changes */
static void walk_from_stand(uint16_t obj)
{
    if (!bit8(P(0x69), 4)) { walk_start(obj); return; }
    if (!rd16(v_shotMode)) walk_dir(obj);
}

/* loc_1565C, from standing still or landing, with fire held in the held mode, standing */
static void walk_from_still(uint16_t obj)
{
    if (!bit8(P(0x69), 4)) { walk_start(obj); return; }
    if (rd16(v_shotMode)) { stand(obj); return; }
    walk_dir(obj);
}

/* loc_153DA, crouching (state $E) */
static void crouch_from(uint16_t obj)
{
    clr8(v_fireFlags, 0);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0xE);
    wr16(P(0x4A), 0xA);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 8);
    wr8(v_padMask, 0x7F);
    PlayerFaceAim(obj);
}

/* $0153D4. Crouching, +$48 2. */
void PlayerCrouch(uint16_t obj)
{
    wr16(P(0x48), 2);
    crouch_from(obj);
}

/* loc_15C3C, falling (state 6), the right way up */
static void fall(uint16_t obj)
{
    clr8(v_fireFlags, 0);
    wr16(P(4), 6);
    clr8(P(0xE), 4);
    wr16(P(0x5C), 0xC);
    wr16(P(0x48), 0xFFFF);
    wr16(P(0x4A), 0);
    wr8(v_padMask, 0x7F);
}

/* $015C34. Off the floor, falling, the animation reset. */
void PlayerFallOff(uint16_t obj)
{
    wr16(v_fallFlags, 0);
    wr16(P(0x52), 0);
    fall(obj);
}

/* loc_15C7A, falling off a ceiling (state $28), the right way up, speed y $12000 */
static void fall_from_ceiling(uint16_t obj)
{
    clr8(v_fireFlags, 0);
    wr16(P(4), 0x28);
    clr8(P(0xE), 4);
    wr16(P(0x5C), 0xC);
    wr32(P(0x1C), 0x12000);
    wr16(P(0x48), 0xFFFF);
    wr16(P(0x4A), 0);
    wr8(v_padMask, 0x7F);
}

/* $015C72. Off the ceiling, falling, the animation reset. */
void PlayerFallOffCeiling(uint16_t obj)
{
    wr16(v_fallFlags, 0);
    wr16(P(0x52), 0);
    fall_from_ceiling(obj);
}

/* $015CAC. The jump down from a ledge (state $14), speed y $3A000. */
void PlayerDropStart(uint16_t obj)
{
    clr8(v_fireFlags, 0);
    wr16(P(0x52), 0xFFE0);
    wr16(P(4), 0x14);
    wr32(P(0x1C), 0x3A000);
    wr16(P(0x5C), 0xC);
    wr16(P(0x48), 0xFFFF);
    wr16(P(0x4A), 4);
    wr16(v_fallFlags, 0);
    wr8(v_padMask, 0x7F);
}

/* loc_163D2, standing on a ceiling (state $18) */
static void stand_ceiling(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    clr8(v_fireFlags, 0);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0x18);
    wr32(P(0x18), 0);
    wr16(P(0x48), 0);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x10);
    PlayerFaceAim(obj);
}

/* loc_165A4, standing still on a ceiling (state $1E) */
static void stand_still_ceiling(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0x1E);
    wr16(P(0x48), 0);
    wr16(P(0x5C), 0x10);
    PlayerFaceAim(obj);
}

/* loc_1663A, landed on a ceiling (state $26), upside down, sound $B1, timed, its instructions
 * charged (move.b, clr.w, move.w, bset, the three move.w, move.b, jsr, bra.w) */
static void land_ceiling_timed(uint16_t obj, int timed)
{
    wr8(v_padMask, 0x7F);
    wr16(v_fallFlags, 0);
    wr16(P(4), 0x26);
    set8(P(0xE), 4);
    wr16(P(0x48), 2);
    wr16(P(0x4A), 6);
    wr16(P(0x5C), 0x14);
    if (timed) cpu_charge_insn(16 + 16 + 16 + 20 + 48 + 8 + 20);
    QueueSoundUnless2(0xB1);
    if (timed) cpu_charge_insn(10);
    PlayerFaceAim(obj);
}

static void land_ceiling(uint16_t obj) { land_ceiling_timed(obj, 0); }

/* loc_167CA, walking on a ceiling (state $1A) */
static void walk_start_ceiling(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    wr16(P(4), 0x1A);
    wr16(P(0x48), 4);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x10);
    PlayerFaceAim(obj);
}

/* loc_16878, walking and firing on a ceiling (state $1C) */
static void walk_fire_start_ceiling(uint16_t obj)
{
    wr16(P(4), 0x1C);
    wr16(P(0x48), 0);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x10);
}

/* loc_167A2, walk_dir's upside down */
static void walk_dir_ceiling(uint16_t obj)
{
    if (bit8(P(0x69), 3)) {
        if (bit8(P(0xE), 3)) walk_fire_start_ceiling(obj);
        else walk_start_ceiling(obj);
        return;
    }
    if (!bit8(P(0x69), 2)) { stand_still_ceiling(obj); return; }
    if (!bit8(P(0xE), 3)) walk_fire_start_ceiling(obj);
    else walk_start_ceiling(obj);
}

/* loc_16782 */
static void walk_from_stand_ceiling(uint16_t obj)
{
    if (!bit8(P(0x69), 4)) { walk_start_ceiling(obj); return; }
    if (!rd16(v_shotMode)) walk_dir_ceiling(obj);
}

/* loc_16792 */
static void walk_from_still_ceiling(uint16_t obj)
{
    if (!bit8(P(0x69), 4)) { walk_start_ceiling(obj); return; }
    if (rd16(v_shotMode)) { stand_ceiling(obj); return; }
    walk_dir_ceiling(obj);
}

/* loc_16502, crouching on a ceiling (state $22) */
static void crouch_ceiling_from(uint16_t obj)
{
    wr16(P(4), 0x22);
    set8(P(0xE), 4);
    wr16(P(0x4A), 0xA);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x14);
    wr8(v_padMask, 0x7F);
    PlayerFaceAim(obj);
}

/* $0164FC. Crouching on a ceiling, +$48 2. */
void PlayerCrouchCeiling(uint16_t obj)
{
    wr16(P(0x48), 2);
    crouch_ceiling_from(obj);
}

/* ---- the dash ---- */

/* loc_17386 (sub_153BC's end), the dash's shield, the object at $C5C0 (type $1CC, 8 frames,
 * the mapping $E9800, the player's priority bit), dx and dy from the player mirrored by its
 * facing, speed x `speed` (mirrored too), the screen tinted (level $E0, all components, 8 a
 * frame), sound $43. */
static void dash_shield(uint16_t obj, int16_t dx, int16_t dy, uint32_t speed)
{
    wr16(v_tintLevel, 0xE0);
    wr8(v_tintFlags, 0xE0);
    wr8(v_tintSpeed, 8);
    uint16_t a = 0xC5C0;
    wr16(a, 0x1CC);
    wr16((uint16_t)(a + 2), 0xE900);
    wr8((uint16_t)(a + 0x21), 0x50);
    wr16((uint16_t)(a + 0x48), 8);
    wr32((uint16_t)(a + 8), 0x0E9800);
    wr16((uint16_t)(a + 0xE), (uint16_t)((rd16(P(0xE)) & 0x8000) + 0x480));
    wr16((uint16_t)(a + 0x26), 2);
    if (bit8(P(0xE), 3)) {
        dx = (int16_t)-dx;
        speed = 0 - speed;
    }
    wr16((uint16_t)(a + 0x10), (uint16_t)(dx + rd16(P(0x10))));
    wr16((uint16_t)(a + 0x14), (uint16_t)(dy + rd16(P(0x14))));
    wr32((uint16_t)(a + 0x18), speed);
    reg_d2 = speed;
    QueueSoundUnless2(0x43);
}

/* $0153BC. The shield 4 left of the player, 10 above it (below upside down), going left. */
void PlayerDashShield(uint16_t obj)
{
    dash_shield(obj, -4, bit8(P(0xE), 4) ? 10 : -10, 0xFFFC0000u);
}

/* loc_15286, the dash's start on the floor (state $3A), the shield, the shots cleared, +$48 -4,
 * +$4A 10 frames, speed x 2 backwards */
static void dash_start_timed(uint16_t obj, int timed)
{
    if (timed) cpu_charge_insn(18);
    PlayerDashShield(obj);
    wr8(v_padMask, 0x7F);
    if (timed) cpu_charge_insn(16 + 20);
    ClearShots16();
    wr16(P(4), 0x3A);
    wr16(P(0x48), 0xFFFC);
    wr16(P(0x4A), 0xA);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 4);
    wr32(P(0x18), 0xFFFE0000u);
    /* the five move.w, move.l, btst, bne.s (neg.l), rts */
    if (timed) cpu_charge_insn(80 + 24 + 16 + (bit8(P(0xE), 3) ? 10 : 8 + 24) + 16);
    if (!bit8(P(0xE), 3)) wr32(P(0x18), 0 - rd32(P(0x18)));
}


/* loc_1646C, the same on a ceiling (state $3E) */
static void dash_start_ceiling_timed(uint16_t obj, int timed)
{
    if (timed) cpu_charge_insn(18);
    PlayerDashShield(obj);
    wr8(v_padMask, 0x7F);
    if (timed) cpu_charge_insn(16 + 20);
    ClearShots16();
    wr16(P(4), 0x3E);
    wr16(P(0x48), 0xFFFC);
    wr16(P(0x4A), 0xA);
    wr16(P(0xC), 0xFFFF);
    wr16(P(0x5C), 0x10);
    wr32(P(0x18), 0xFFFE0000u);
    /* as dash_start_timed's */
    if (timed) cpu_charge_insn(80 + 24 + 16 + (bit8(P(0xE), 3) ? 10 : 8 + 24) + 16);
    if (!bit8(P(0xE), 3)) wr32(P(0x18), 0 - rd32(P(0x18)));
}

static void dash_start_ceiling(uint16_t obj) { dash_start_ceiling_timed(obj, 0); }

/* loc_1533A, state $3C */
static void dash_start_air_state(uint16_t obj) { wr16(P(4), 0x3C); }

/* loc_152FC, the dash's start in the air (state $3C), speed y -2, x 4 backwards */
static void dash_start_air_timed(uint16_t obj, int timed)
{
    if (timed) cpu_charge_insn(18);
    PlayerDashShield(obj);
    wr8(v_padMask, 0x7F);
    if (timed) cpu_charge_insn(16 + 20);
    ClearShots16();
    wr16(P(0x48), 0xFFFC);
    wr16(P(0x4A), 0xA);
    wr16(P(0xC), 0xFFFF);
    wr32(P(0x1C), 0xFFFE0000u);
    wr32(P(0x18), 0xFFFC0000u);
    /* the three move.w, two move.l, btst, bne.s (neg.l), move.w, rts */
    if (timed) cpu_charge_insn(48 + 48 + 16 + (bit8(P(0xE), 3) ? 10 : 8 + 24) + 16 + 16);
    if (!bit8(P(0xE), 3)) wr32(P(0x18), 0 - rd32(P(0x18)));
    dash_start_air_state(obj);
}

static void dash_start_air(uint16_t obj) { dash_start_air_timed(obj, 0); }

/* $0173FA. The player hurt by its own dash (the counter was not full), the object at $C5C0
 * (type $230, hidden $4000, the mapping $E8F22, the player's attribute with bit 12 flipped, its
 * bucket and place), the screen tinted blue, the health down by $1E (the easiest difficulty
 * never ran) or $32, shown $30 frames, sound $41. */
void PlayerDashHurt(uint16_t obj)
{
    QueueSoundUnless2(0x41);
    wr16(v_tintLevel, 0xE0);
    wr8(v_tintFlags, 0x20);
    wr8(v_tintSpeed, 2);
    uint16_t a = 0xC5C0;
    wr16(a, 0x230);
    wr8((uint16_t)(a + 0x21), 0x54);
    wr16((uint16_t)(a + 2), 0x4000);
    wr32((uint16_t)(a + 8), 0x0E8F22);
    wr16((uint16_t)(a + 0xE), rd16(P(0xE)));
    wr16((uint16_t)(a + 0xE), rd16((uint16_t)(a + 0xE)) ^ 0x1000);
    wr8((uint16_t)(a + 0x20), rd8(P(0x20)));
    wr16((uint16_t)(a + 0x10), rd16(P(0x10)));
    wr16((uint16_t)(a + 0x14), rd16(P(0x14)));
    if (!rd16(v_difficulty)) {
        wr16((uint16_t)(a + 0x26), 0x26);
        wr16(v_health, (uint16_t)(rd16(v_health) - 0x1E));
        wr16(v_healthDelta, 0x801E);
        wr16(v_healthDeltaTimer, 0x30);
        return;
    }
    wr16((uint16_t)(a + 0x26), 0x23);
    wr16(v_health, (uint16_t)(rd16(v_health) - 0x32));
    wr16(v_healthDelta, 0x8032);
    wr16(v_healthDeltaTimer, 0x30);
}

/* loc_1593C, the dash begins (state $10, or $24 upside down), the pad masked to $73, the shots
 * cleared, both fall flags, $C frames, the speed (+$48, a long) $78000 toward the way held (or
 * faced), and the look, the full-health dash (v_healthLost 0 and the action's bit 7 clear)
 * invulnerable, else the hurting one (sound $A6, the mapping $E86AA). Returns 1 (d0). */
static int dash_begin_as(uint16_t obj, uint16_t state, int timed)
{
    wr16(P(4), state);
    wr8(v_padMask, 0x73);
    if (timed) cpu_charge_insn(16 + 16 + 20);
    ClearShots16();
    wr8(v_fallFlags, 1);
    wr8(v_fallFlags + 1, 1);
    wr16(P(0x4E), 0);
    wr16(P(0x50), 0xC);
    wr16(P(0x12), 0);
    wr32(P(0x18), 0);
    wr32(P(0x1C), 0);
    /* the two move.b, clr.w, move.w, clr.w, the two clr.l, the way's tests, move.l, bclr or bset
     * (bra.s), tst.w, bne.s */
    uint32_t c = 16 + 16 + 16 + 16 + 16 + 24 + 24 + 16;
    if (bit8(P(0x69), 2)) c += 10 + 24 + 20 + 10;
    else if (bit8(P(0x69), 3)) c += 8 + 16 + 10 + 24 + 20;
    else c += 8 + 16 + 8 + 16 + (bit8(P(0xE), 3) ? 10 + 24 + 20 : 8 + 24 + 20 + 10);
    c += 12;
    if (bit8(P(0x69), 2) || (!bit8(P(0x69), 3) && !bit8(P(0xE), 3))) {
        wr32(P(0x48), 0xFFF88000u);
        clr8(P(0xE), 3);
    } else {
        wr32(P(0x48), 0x78000);
        set8(P(0xE), 3);
    }
    if (!rd16(v_healthLost) && !bit8(v_playerAction + 1, 7)) {
        /* bne.s, btst, bne.s, bsr.w, move.l, move.w, moveq, rts */
        if (timed) cpu_charge_insn(c + 8 + 16 + 8 + 18);
        PlayerDashHurt(obj);
        if (timed) cpu_charge_insn(24 + 16 + 4 + 16);
        wr32(P(8), 0x0E8E6A);
        wr16(v_healthLost, 0x78);
        return 1;
    }
    /* move.b, jsr, move.l, move.w, moveq, rts */
    if (timed) cpu_charge_insn(c + (rd16(v_healthLost) ? 10 : 8 + 16 + 10) + 8 + 20);
    QueueSoundUnless2(0xA6);
    if (timed) cpu_charge_insn(24 + 16 + 4 + 16);
    wr32(P(8), 0x0E86AA);
    wr16(v_healthLost, 0x78);
    return 1;
}

/* loc_15936 */
static int dash_begin(uint16_t obj) { return dash_begin_as(obj, 0x10, 0); }

/* loc_1592E */
static int dash_begin_ceiling(uint16_t obj) { return dash_begin_as(obj, 0x24, 0); }

/* loc_159F4, the dash's end, the shield's slot freed, the fire flag, the shield bits (+$21 bit
 * 6, +$23 bit 4), off the ground (bit 0 of +6, or bit 1 upside down) it keeps a speed (the
 * dash's, or half of it after a wall) and falls, on it, a stop (state $40), or crouching after
 * a wall (state $E, or $22 upside down). */
static void dash_end(uint16_t obj)
{
    wr16(0xC5C0, 0);
    clr8(v_fireFlags, 0);
    clr8(P(0x21), 6);
    clr8(P(0x23), 4);
    int bit = bit8(P(0xE), 4) ? 1 : 0;
    if (!bit8(P(6), bit)) {
        wr16(P(0x52), 0xFFE0);
        wr32(P(0x18), rd32(P(0x48)));
        if (rd16(P(0x4E))) wr32(P(0x18), (uint32_t)((int32_t)rd32(P(0x18)) >> 1));
        if (!bit8(P(0xE), 4)) fall(obj);
        else fall_from_ceiling(obj);
        return;
    }
    wr16(v_fallFlags, 0);
    if (!rd16(P(0x4E))) { PlayerDashStop(obj); return; }
    if (!bit8(P(0xE), 4)) crouch_from(obj);
    else crouch_ceiling_from(obj);
}

/* $015A9C. A step of the dash, the walls (and 24 above or below), the floor or ceiling, against
 * a wall (bit 1 of +7 going right, bit 0 going left) Z clear, else x on by the speed (+$48),
 * kept within $90-$1AF unless the action's low bit 1. */
int PlayerDashStep(uint16_t obj)
{
    wr16(P(6), 0);
    PlayerSidesUp(obj);
    PlayerFloorOrCeiling(obj);
    if ((int16_t)rd16(P(0x48)) >= 0) {
        if (bit8(P(7), 1)) return 1;
    } else {
        if (bit8(P(7), 0)) return 1;
    }
    wr32(P(0x10), rd32(P(0x10)) + rd32(P(0x48)));
    if (bit8(v_playerAction + 1, 1)) return 0;
    if ((int16_t)(rd16(P(0x10)) - 0x1AF) >= 0) {
        wr16(P(0x10), 0x1AF);
        return 0;
    }
    if ((int16_t)(rd16(P(0x10)) - 0x90) < 0) wr16(P(0x10), 0x90);
    return 0;
}

/* $0159E0. The dash (states $10 and $24), with v_playerFrameFlags clear its frames (+$50) run
 * down, three steps a frame, a wall ends it. Then the trail. */
void PlayerDash(uint16_t obj)
{
    if (!rd8(v_playerFrameFlags)) {
        wr16(P(0x50), (uint16_t)(rd16(P(0x50)) - 1));
        if ((int16_t)rd16(P(0x50)) >= 0) {
            wr16(v_dashFlag, 1);
            set8(P(0x21), 6);
            set8(P(0x23), 4);
            if (PlayerDashStep(obj) || PlayerDashStep(obj) || PlayerDashStep(obj)) { dash_end(obj); return; }
            set8(v_playerAction, 4);
            DashTrailSpawn(obj);
            return;
        }
    }
    PlayerFloorOrCeiling(obj);
    dash_end(obj);
}

/* $015AF4. The stop after a dash (state $40), speed x 2 against the dash's way, 2 frames. */
void PlayerDashStop(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    wr16(P(4), 0x40);
    wr16(P(0x5C), 4);
    wr32(P(0x18), 0xFFFE0000u);
    if ((int16_t)rd16(P(0x48)) >= 0) wr32(P(0x18), 0 - rd32(P(0x18)));
    wr16(P(0x48), 2);
}

/* $015B20. Stopping (states $40, $42), the walls, the floor or ceiling, off it, falling, the
 * speed down by $4000 to 0, then crouching (upside down too), the look of a crouch. */
void PlayerDashStopping(uint16_t obj)
{
    PlayerSides(obj);
    PlayerFloorOrCeiling(obj);
    int bit = bit8(P(0xE), 4) ? 1 : 0;
    if (!bit8(P(6), bit)) { PlayerFallOff(obj); return; }
    PlayerSlow(obj, 0x4000);
    if (!rd32(P(0x18))) {
        if (!bit8(P(0xE), 4)) crouch_from(obj);
        else crouch_ceiling_from(obj);
        return;
    }
    wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
    LookCrouch(obj);
}

/* $015B8C. State $44 (never ran), falling at $8800 a frame, landed, the stop at half speed. */
void PlayerDashFalling(uint16_t obj)
{
    PlayerSidesTall(obj);
    wr32(P(0x1C), rd32(P(0x1C)) + 0x8800);
    PlayerFloorFalling(obj);
    if (!bit8(P(6), 0)) return;
    PlayerDashStop(obj);
    wr32(P(0x18), (uint32_t)((int32_t)rd32(P(0x18)) >> 1));
}

/* $0152CA. The dash's start on the floor (state $3A), off it, state $3C, +$4A frames then
 * standing, fire pressed with down held (PlayerDashHeld) begins the dash, slowing by $2000. */
void PlayerDashStart(uint16_t obj)
{
    PlayerSides(obj);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { dash_start_air_state(obj); return; }
    wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
    if ((int16_t)rd16(P(0x4A)) < 0) { stand(obj); return; }
    if (PlayerDashHeld(obj)) { dash_begin(obj); return; }
    PlayerSlow(obj, 0x2000);
    LookDashStart(obj);
}

/* $015342. The dash's start in the air (state $3C), falling at $5000 a frame, the walls, the
 * floor (landing) or the ceiling going up, +$4A frames then falling, slowing by $1800. */
void PlayerDashStartAir(uint16_t obj)
{
    wr32(P(0x1C), rd32(P(0x1C)) + 0x5000);
    PlayerSidesTall(obj);
    if ((int16_t)rd16(P(0x1C)) >= 0) {
        PlayerFloorFalling(obj);
        if (bit8(P(6), 0)) { land(obj); return; }
    } else {
        wr8(P(6), 0);
        PlayerCeilingRising(obj);
    }
    wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
    if ((int16_t)rd16(P(0x4A)) < 0) { fall(obj); return; }
    PlayerSlow(obj, 0x1800);
    LookDashStart(obj);
}

/* $01539C. Fire pressed (bit 5 of +$6A) with down held, v_healthLost refreshed, Z clear (the
 * dash begins), never ran. */
int PlayerDashHeld(uint16_t obj)
{
    if (!bit8(P(0x6A), 5)) return 0;
    if (!bit8(P(0x69), 1)) return 0;
    wr16(v_healthLost, (uint16_t)(rd16(v_health) - rd16(v_healthMax)));
    return 1;
}

/* $0164B0. The dash's start on a ceiling (state $3E), off it, state $3C, +$4A frames then
 * standing on it, slowing by $2000. */
void PlayerDashStartCeiling(uint16_t obj)
{
    PlayerSides(obj);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { dash_start_air_state(obj); return; }
    wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
    if ((int16_t)rd16(P(0x4A)) < 0) { stand_ceiling(obj); return; }
    PlayerSlow(obj, 0x2000);
    LookDashStart(obj);
}

/* $01583A. State $56 (never ran), a dash in place, 7 frames with fire pressed, +$4E down, then
 * the shots cleared and the dash state ($10, or $24 upside down) with its look. */
void PlayerDashHold(uint16_t obj)
{
    if (bit8(P(0x6A), 5)) wr16(P(0x50), 7);
    wr16(P(0x4E), (uint16_t)(rd16(P(0x4E)) - 1));
    if ((int16_t)rd16(P(0x4E)) < 0) {
        ClearShots16();
        wr16(P(0x4E), 0);
        if (rd16(P(0x50)) != 7) wr16(P(0x4E), (uint16_t)(rd16(P(0x4E)) + 2));
        wr16(P(4), 0x10);
        if (bit8(P(0xE), 4)) wr16(P(4), 0x24);
        if (!rd16(v_healthLost) && !bit8(v_playerAction + 1, 7)) {
            wr32(P(8), 0x0E8E6A);
            PlayerDashHurt(obj);
        } else {
            QueueSoundUnless2(0xA6);
        }
    }
    wr16(v_dashFlag, 1);
    set8(P(0x21), 6);
    set8(P(0x23), 4);
    set8(v_playerAction, 4);
    wr16(P(6), 0);
    PlayerSidesUp(obj);
    PlayerFloorOrCeiling(obj);
}

/* ---- the weapon choice and the jump, from the ground ---- */

/* $015632. Down held with A, the fire mode toggled (v_shotMode bit 1), sound $A3, Z set. */
int PlayerFireModeToggle(uint16_t obj)
{
    (void)obj;
    wr8(v_padMask, 0x7F);
    wr16(v_shotMode, rd16(v_shotMode) ^ 2);
    QueueSoundUnless2(0xA3);
    return 0;
}

/* $0155B0. A pressed (bit 6 of +$6A), with down held the fire mode toggles, else, once
 * v_weaponCooldown is out, the weapon choice (v_weaponState $12, the orbit $12 above the
 * player, state $C), Z clear. */
int PlayerWeaponChoice(uint16_t obj)
{
    if (!bit8(P(0x6A), 6)) return 0;
    if (bit8(P(0x69), 1)) return PlayerFireModeToggle(obj);
    if ((int16_t)rd16(v_weaponCooldown) >= 0) return 0;
    wr16(v_weaponSaved, rd16(v_weaponSlot));
    wr16(v_weaponState, 0x12);
    wr8(v_padMask, 0x7F);
    wr16(v_orbitDX, 0);
    wr16(v_orbitDY, 0xFFEE);
    wr32(P(0x18), 0);
    wr32(P(0x1C), 0);
    wr16(P(4), 0xC);
    wr16(P(0x5C), 4);
    if (bit8(P(0x69), 1)) wr16(P(0x5C), 8);
    return 1;
}

/* $015610. Choosing a weapon (state $C), off the floor, falling, the choice over (v_weaponState
 * below $12), standing, else the idle look. */
void PlayerChoosing(uint16_t obj)
{
    /* charged by instruction (jsr 18, nop, bsr.w 18, btst 16, beq.w, cmpi.w #,abs.w 16, bmi.w,
     * bra.w, standing and LookIdle (loc_16EC8, move.w, asr.w #2, andi.w, the two offsets, the
     * two movea.l, bra.w) run inline), paid before each call, the fit was 18 on entry, 184 on
     * leaving */
    cpu_charge_insn(18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10); PlayerFallOff(obj); return; }
    if ((int16_t)(rd16(v_weaponState) - 0x12) < 0) { cpu_charge_insn(16 + 12 + 16 + 10 + 150); stand(obj); return; }
    cpu_charge_insn(16 + 12 + 16 + 12 + 10 + 12 + 10 + 8 + 14 + 14 + 12 + 12 + 10);
    LookIdle(obj);
}

/* $015BB8. Jump pressed (bit 5 of +$6A), with down held, a dash (left or right held too, or the
 * action's low bit 6, or no ledge under, bit 2 of +6) or the drop through a ledge, else the
 * jump (state 8, speed y -$58000, 5 frames), Z clear in each case but no press. */
int PlayerJumpCheck(uint16_t obj)
{
    if (!bit8(P(0x6A), 5)) return 0;
    if (bit8(P(0x69), 1)) {
        if (rd8(P(0x69)) & 0xC) return dash_begin(obj);
        if (bit8(v_playerAction + 1, 6)) return dash_begin(obj);
        if (!bit8(P(6), 2)) return dash_begin(obj);
        PlayerDropStart(obj);
        return 1;
    }
    wr16(P(4), 8);
    wr32(P(0x1C), 0xFFFA8000u);
    wr16(P(0x5C), 0xC);
    wr16(P(0x48), 5);
    wr16(P(0x4A), 0);
    wr16(v_fallFlags, 0);
    wr16(P(0x52), 0);
    wr8(v_padMask, 0x7F);
    return 1;                              /* (the move's Z, $7F is not 0) */
}

/* $015C20. On a ceiling, jump pressed, with up held, a dash (state $24), else the drop off it
 * (state $28) at speed y $20000, Z clear with a press. */
int PlayerJumpCheckCeiling(uint16_t obj)
{
    if (!bit8(P(0x6A), 5)) return 0;
    if (bit8(P(0x69), 0)) return dash_begin_ceiling(obj);
    PlayerFallOffCeiling(obj);
    wr32(P(0x1C), 0x20000);
    return 1;
}

/* ---- standing, walking, crouching ---- */

/* $01521E. Standing (state 0), the walls and the floor (off it, falling), the dust, the weapon
 * choice, the jump, the dash (fire pressed twice), fire held in the held mode (firing), down
 * (crouching), left or right (walking), the idle or the firing look. */
void PlayerStanding(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * looks, the dash's start and the walks run inline on the oracle are charged here), the
     * fixed cost was 748 */
    cpu_charge_insn(18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10); PlayerFallOff(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    PlayerDust(obj);
    cpu_charge_insn(18);
    if (PlayerWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_timed(obj, 1); return; }
    c += 12 + 16;
    if (!bit8(P(0x69), 4) || !rd16(v_shotMode)) {
        c += bit8(P(0x69), 4) ? 8 + 12 + 8 : 10;
        c += 16;
        if (bit8(P(0x69), 1)) { cpu_charge_insn(c + 10); PlayerCrouch(obj); return; }
        c += 12 + 16;
        if (bit8(P(0x69), 2)) { cpu_charge_insn(c + 10 + walk_from_stand_cycles(obj)); walk_from_stand(obj); return; }
        c += 12 + 16;
        if (bit8(P(0x69), 3)) { cpu_charge_insn(c + 10 + walk_from_stand_cycles(obj)); walk_from_stand(obj); return; }
        c += 12;
    } else {
        c += 8 + 12 + 10;
    }
    c += 16;
    /* LookIdle (loc_16EC8, inline), move.w, asr.w #2, andi.w, the two offsets, the two movea.l,
     * bra.w PlayerSprites */
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10 + 12 + 10 + 8 + 14 + 14 + 12 + 12 + 10); LookIdle(obj); }
    else { cpu_charge_insn(c + 12 + 10); LookFireStanding(obj); }
}

/* $015408. Crouching (state $E), the action's bit 1, the walls and floor, the choice, the jump,
 * the dash, slowing, after +$48 frames, down released stands (unless fire is held in the held
 * mode), the crouched look, or the crouched firing one. */
void PlayerCrouching(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * dash's start, standing and the looks run inline on the oracle are charged here), paid
     * before each call, the fit was 38 on entry, 798 on leaving */
    set8(v_playerAction, 1);
    cpu_charge_insn(20 + 18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10); PlayerFallOff(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    if (PlayerWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(8 + 16 + 10); dash_start_timed(obj, 1); return; }
    cpu_charge_insn(8 + 16 + 12 + 18);
    PlayerSlowDefault(obj);
    wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
    uint32_t c = 16;                                      /* subq.w */
    if ((int16_t)rd16(P(0x48)) < 0) {
        wr16(P(0x48), 0xFFFF);
        c += 8 + 16 + 16;
        int stay = 0;
        if (!bit8(P(0x69), 4)) c += 10;
        else if (c += 8 + 12, rd16(v_shotMode)) { c += 10; stay = 1; }
        else c += 8;
        if (!stay) {
            c += 16;
            if (!bit8(P(0x69), 1)) { cpu_charge_insn(c + 10 + 150); stand(obj); return; }
            c += 12;
        }
    } else c += 10;
    c += 16;
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10); look_crouch_timed(obj); }
    else { cpu_charge_insn(c + 12 + 10); look_fire_crouching_timed(obj); }
}

/* $01548C. Standing still (state $A), the walls and floor, the choice, the jump, the dash, down
 * (crouching), slowing, stopped, left or right walks, else standing, moving, the firing look
 * with fire held, else the walking sprites still. */
void PlayerStill(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * dash's start, the walks, standing and the firing look run inline on the oracle are
     * charged here), paid before each call, the fit was 18 on entry, 690 on leaving */
    cpu_charge_insn(18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10); PlayerFallOff(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    if (PlayerWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_timed(obj, 1); return; }
    c += 12 + 16;
    if (bit8(P(0x69), 1)) { cpu_charge_insn(c + 10); PlayerCrouch(obj); return; }
    cpu_charge_insn(c + 12 + 18);
    PlayerSlowDefault(obj);
    c = 16;                                               /* move.l d16,d0 */
    if (!rd32(P(0x18))) {
        c += 8 + 16;
        if (bit8(P(0x69), 2)) { cpu_charge_insn(c + 10 + walk_from_still_cycles(obj)); walk_from_still(obj); return; }
        c += 12 + 16;
        if (bit8(P(0x69), 3)) { cpu_charge_insn(c + 10 + walk_from_still_cycles(obj)); walk_from_still(obj); return; }
        cpu_charge_insn(c + 12 + 10 + 150);                /* bra.w, loc_151EE to its bra.w */
        stand(obj);
        return;
    }
    c += 10 + 16;
    if (bit8(P(0x69), 4)) {
        /* loc_17146 inline, movea.l, the two moveq, lea abs.l, bra.w, loc_17274's lea, nop */
        cpu_charge_insn(c + 10 + 12 + 4 + 4 + 12 + 10 + 8 + 4);
        LookFireAimedTimed(obj, 0x0172BC, 0x0198D2, 0, 12, 0x0E89C2);
        return;
    }
    cpu_charge_insn(c + 12 + 12 + 12 + 4 + 4 + 10);       /* the two movea.l, the two moveq, bra.w */
    uint32_t list = 0x0E8972, parts = 0x0E89C2;
    uint16_t out;
    PlayerSprites(obj, 0, 6, &list, &parts, &out);
}

/* $015532. Landing (state $16), the action's bit 1, the walls and floor, the choice, the jump,
 * the dash, slowing by $4000, +$4A and +$48 down, +$48 out, down crouches (+$48 -1), left or
 * right walks, else standing still, the crouched looks. */
void PlayerLanding(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * dash's start, the walks, standing still and the looks run inline on the oracle are
     * charged here), paid before each call, the fit was 38 on entry, 724 on leaving */
    set8(v_playerAction, 1);
    cpu_charge_insn(20 + 18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10); PlayerFallOff(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    if (PlayerWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(8 + 16 + 10); dash_start_timed(obj, 1); return; }
    cpu_charge_insn(8 + 16 + 12 + 12 + 18);               /* move.l #,d1, bsr.w */
    PlayerSlow(obj, 0x4000);
    wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
    wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
    uint32_t c = 16 + 16;                                 /* the two subq.w */
    if ((int16_t)rd16(P(0x48)) < 0) {
        c += 8 + 16;
        if (bit8(P(0x69), 1)) {
            cpu_charge_insn(c + 8 + 18);
            PlayerCrouch(obj);
            wr16(P(0x48), 0xFFFF);
            c = 16 + 10;                                  /* move.w #,d16, bra.s */
        } else {
            c += 10 + 16;
            if (bit8(P(0x69), 2)) { cpu_charge_insn(c + 10 + walk_from_still_cycles(obj)); walk_from_still(obj); return; }
            c += 12 + 16;
            if (bit8(P(0x69), 3)) { cpu_charge_insn(c + 10 + walk_from_still_cycles(obj)); walk_from_still(obj); return; }
            cpu_charge_insn(c + 12 + 10 + 90);             /* bra.w, loc_1546E to its bra.w */
            stand_still(obj);
            return;
        }
    } else c += 10;
    c += 16;
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10); look_crouch_timed(obj); }
    else { cpu_charge_insn(c + 12 + 10); look_fire_crouching_timed(obj); }
}

/* $0156B8. Walking (state 2), the walls and floor, the choice, the jump, the dash, down
 * (crouching), fire held in the held mode, or neither way held, standing still, else
 * accelerating, fire held, walking backwards fires (state 4), forwards the firing walk's look. */
void PlayerWalking(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * dash's start, standing still, the firing walk's start and the looks run inline on the
     * oracle are charged here), paid before each call, the fit was 18 on entry, 542 on leaving */
    cpu_charge_insn(18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10); PlayerFallOff(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    if (PlayerWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_timed(obj, 1); return; }
    c += 12 + 16;
    if (bit8(P(0x69), 1)) { cpu_charge_insn(c + 10); PlayerCrouch(obj); return; }
    c += 12 + 16;
    if (!bit8(P(0x69), 4)) c += 10;
    else if (c += 8 + 12, rd16(v_shotMode)) { cpu_charge_insn(c + 10 + 90); stand_still(obj); return; }
    else c += 12;
    c += 16;
    if (!bit8(P(0x69), 2)) {
        c += 8 + 16;
        if (!bit8(P(0x69), 3)) { cpu_charge_insn(c + 10 + 90); stand_still(obj); return; }
        c += 12;
    } else c += 10;
    cpu_charge_insn(c + 18);
    PlayerAccelerate(obj);
    c = 16;
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10); LookWalkTimed(obj); return; }
    c += 12 + 16;
    if (bit8(P(0x69), 3)) {
        c += 8 + 16;
        if (!bit8(P(0xE), 3)) { cpu_charge_insn(c + 10 + 80); walk_fire_start(obj); return; }
        c += 12 + 10;
    } else {
        c += 10 + 16;
        if (bit8(P(0xE), 3)) { cpu_charge_insn(c + 10 + 80); walk_fire_start(obj); return; }
        c += 12 + 10;
    }
    /* loc_1716A inline, bsr.s, then moveq, addq.w, lea abs.l, bra.w, loc_17274's lea, nop */
    cpu_charge_insn(c + 18);
    uint16_t dy;
    uint32_t legs = WalkFireStepFast(obj, &dy);
    cpu_charge_insn(4 + 4 + 12 + 10 + 8 + 4);
    LookFireAimedTimed(obj, 0x0172BC, 0x0198D2, 0xFF, (uint8_t)(dy + 3), legs);
}

/* loc_16E70, the slower acceleration leftwards, to 2.375 */
static void accelerate_left_slow(uint16_t obj, int timed)
{
    /* timed, move.l d16 16, bpl.s, cmpi.l # 14, bmi.s, subi.l # 16, move.l to d16 16, rts 16 */
    uint32_t v = rd32(P(0x18));
    if (timed) cpu_charge_insn(16 + ((int32_t)v >= 0 ? 10 + 16 : 8 + 14 + ((int32_t)(v - 0xFFFD6000u) < 0 ? 10 : 8 + 16)) + 16 + 16);
    if ((int32_t)v >= 0 || (int32_t)(v - 0xFFFD6000u) >= 0) v -= 0xA800;
    wr32(P(0x18), v);
}

/* loc_16E8A, rightwards */
static void accelerate_right_slow(uint16_t obj, int timed)
{
    /* timed, as leftwards (bmi.s, bpl.s, addi.l) */
    uint32_t v = rd32(P(0x18));
    if (timed) cpu_charge_insn(16 + ((int32_t)v < 0 ? 10 + 16 : 8 + 14 + ((int32_t)(v - 0x2A000u) >= 0 ? 10 : 8 + 16)) + 16 + 16);
    if ((int32_t)v < 0 || (int32_t)(v - 0x2A000u) < 0) v += 0xA800;
    wr32(P(0x18), v);
}

/* $015758. Walking backwards and firing (state 4), the walls and floor, the choice, the jump,
 * down (crouching), fire released, walking, the firing walk (LookFireBackwards), then left or
 * right against the facing accelerates slowly, with it walks, neither, standing still. */
void PlayerWalkingFire(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * walk's start, standing still and the slow accelerations run inline on the oracle are
     * charged here), paid before each call, the fit was 18 on entry, 350 on leaving */
    cpu_charge_insn(18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerFloor(obj);
    if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10); PlayerFallOff(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    if (PlayerWeaponChoice(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheck(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(P(0x69), 1)) { cpu_charge_insn(c + 10); PlayerCrouch(obj); return; }
    c += 12 + 16;
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10 + 90); walk_start(obj); return; }
    cpu_charge_insn(c + 12 + 18);
    LookFireBackwards(obj);
    c = 16;
    if (bit8(P(0x69), 2)) {
        c += 8 + 16;
        if (!bit8(P(0xE), 3)) { cpu_charge_insn(c + 10 + 90); walk_start(obj); return; }
        cpu_charge_insn(c + 12 + 10);
        accelerate_left_slow(obj, 1);
        return;
    }
    c += 10 + 16;
    if (!bit8(P(0x69), 3)) { cpu_charge_insn(c + 10 + 90); stand_still(obj); return; }
    c += 12 + 16;
    if (bit8(P(0xE), 3)) { cpu_charge_insn(c + 10 + 90); walk_start(obj); return; }
    cpu_charge_insn(c + 12 + 10);
    accelerate_right_slow(obj, 1);
}

/* ---- the jump and the fall ---- */

/* loc_15E90, the ledge grabbed (state $12), the player aligned up (the 68k passes the ceiling
 * probe's y, 32 above the player's, the same offset in its cell), speed y -$7A000, x 0 */
static void ledge_grab(uint16_t obj)
{
    cpu_charge_insn(20);
    AlignUp(obj, rd16(P(0x14)));
    cpu_charge_insn(16 + 24 + 24 + 16 + 16 + 16);   /* move.w, move.l, clr.l, move.w, move.b, rts */
    wr16(P(4), 0x12);
    wr32(P(0x1C), 0xFFF86000u);
    wr32(P(0x18), 0);
    wr16(P(0x52), 6);
    wr8(v_padMask, 0x7F);
}

/* loc_15F6A, the spin (state $4E), speed x quartered, y -$18000, 5 turns (+$4C), the fall flag,
 * the slots from $C2C0 cleared (8), the sparks, sound $B0 */
static void spin_start(uint16_t obj)
{
    clr8(v_fireFlags, 0);
    wr8(v_padMask, 0x7F);
    wr16(P(4), 0x4E);
    wr32(P(0x18), (uint32_t)((int32_t)rd32(P(0x18)) >> 2));
    wr32(P(0x1C), 0xFFFE8000u);
    wr16(P(0x5C), 0xC);
    wr16(P(0x48), 0xFFFF);
    wr16(P(0x4A), 0);
    wr16(P(0x4C), 5);
    wr8(v_fallFlags + 1, 1);
    /* bclr, move.b, move.w, move.l, asr.l #2, move.l, move.l, the two move.w, clr.w, move.w,
     * move.b, movea.w, moveq, jsr */
    cpu_charge_insn(20 + 16 + 16 + 16 + 12 + 16 + 24 + 32 + 16 + 16 + 16 + 8 + 4 + 20);
    ClearSlots(0xC2C0, 7);
    cpu_charge_insn(8 + 20);
    QueueSoundUnless2(0xB0);
    cpu_charge_insn(10);
    SpinSparks(obj);
}

/* $015E40. The jump's body, rising, or falling slower than 3 (a1 $E8C9A), else $E8C82. */
uint32_t PlayerJumpBody(uint16_t obj)
{
    if ((int16_t)rd16(P(0x1C)) >= 0 && (int16_t)(rd16(P(0x1C)) - 3) >= 0) return 0x0E8C9A;
    return 0x0E8C82;
}

/* $015E5E. The jump's legs by the speed y, 2 to 6 falling $E8C6A, rising $E8C52, else $E8C2A. */
uint32_t PlayerJumpLegs(uint16_t obj)
{
    int16_t v = (int16_t)rd16(P(0x1C));
    if (v < 0) v = (int16_t)-v;
    if ((int16_t)(v - 7) >= 0 || (int16_t)(v - 2) < 0) return 0x0E8C2A;
    if ((int16_t)rd16(P(0x1C)) < 0) return 0x0E8C52;
    return 0x0E8C6A;
}

/* the speed x toward `limit` (in the air), past it, cut to it, before it, on by $7777 */
static uint32_t air_toward(uint32_t v, uint32_t limit, int right)
{
    if (right) {
        if ((int32_t)v >= 0 && (int32_t)(v - limit) >= 0) return limit;
        return v + 0x7777;
    }
    if ((int32_t)v < 0 && (int32_t)(v - limit) < 0) return limit;
    return v - 0x7777;
}

/* $015F04. The air's steering while fire is held, left or right held turns the player and
 * moves the speed x toward -3.5 or 3.5, neither, toward the way it goes. */
void PlayerAirSteer(uint16_t obj)
{
    uint32_t v = rd32(P(0x18));
    if (bit8(P(0x69), 2)) {
        clr8(P(0xE), 3);
        v = air_toward(v, 0xFFFC8000u, 0);
    } else if (bit8(P(0x69), 3)) {
        set8(P(0xE), 3);
        v = air_toward(v, 0x38000, 1);
    } else if ((int32_t)v < 0) {
        v = air_toward(v, 0x38000, 1);
    } else if (v) {
        v = air_toward(v, 0xFFFC8000u, 0);
    }
    wr32(P(0x18), v);
}

/* loc_15DBE, the air's steering while fire is held, the limits by the facing (3.5 forwards,
 * 2.75 backwards), without turning, then the aimed look (LookFireAir), c the cycles not yet
 * charged */
static void air_steer_firing(uint16_t obj, uint32_t c)
{
    uint32_t v = rd32(P(0x18));
    int left = bit8(P(0x69), 2), right = !left && bit8(P(0x69), 3);
    c += 16 + (left ? 8 : 10 + 16 + (right ? 8 : 10));
    if (!left && !right) {
        c += 16;
        if ((int32_t)v < 0) { right = 1; c += 10; }
        else if (v) { left = 1; c += 8 + 10; }
        else c += 8 + 8;
    }
    if (left) {
        uint32_t limit = bit8(P(0xE), 3) ? 0xFFFD4000u : 0xFFFC8000u;
        c += 12 + 16 + (bit8(P(0xE), 3) ? 8 + 12 : 10) + 16;
        if ((int32_t)v >= 0) c += 10 + 16 + 10;
        else c += 8 + 6 + ((int32_t)(v - limit) >= 0 ? 10 + 16 + 10 : 8 + 4 + 10);
        v = air_toward(v, limit, 0);
    } else if (right) {
        uint32_t limit = bit8(P(0xE), 3) ? 0x38000 : 0x2C000;
        c += 12 + 16 + (bit8(P(0xE), 3) ? 10 : 8 + 12) + 16;
        if ((int32_t)v < 0) c += 10 + 16 + 10;
        else c += 8 + 6 + ((int32_t)(v - limit) < 0 ? 10 + 16 + 10 : 8 + 4 + 10);
        v = air_toward(v, limit, 1);
    }
    wr32(P(0x18), v);
    cpu_charge_insn(c + 16 + 18);                         /* move.l, bsr.w */
    uint32_t legs = PlayerJumpLegs(obj);
    cpu_charge_insn(12 + 4 + 4 + 10 + 8 + 4);             /* lea, the two moveq, bra.w, loc_17274's lea, nop */
    LookFireAimedTimed(obj, 0x0172BC, 0x0198D2, 0xFF, 3, legs);
}

/* loc_15D60, the air's controls, fire twice, the dash, jump pressed, without down the spin
 * (unless the second fall flag), with down and no fall flag the dash, fire held after the
 * animation, aiming (steering by the facing), else steering, the animation, the sprites */
static void air_control(uint16_t obj, uint32_t c)
{
    c += 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_air_timed(obj, 1); return; }
    c += 12 + 16;
    if (bit8(P(0x6A), 5)) {
        c += 8 + 16;
        if (!bit8(P(0x69), 1)) {
            c += 8 + 12;
            if (!rd8(v_fallFlags + 1)) { cpu_charge_insn(c + 8 + 10); spin_start(obj); return; }
        } else {
            c += 10 + 12;
            if (!rd8(v_fallFlags)) {
                cpu_charge_insn(c + 8 + 10);
                dash_begin_as(obj, 0x10, 1);
                return;
            }
        }
    }
    c += 10 + 12;
    if (!rd16(P(0x52))) {
        c += 8 + 16;
        if (bit8(P(0x69), 4)) { air_steer_firing(obj, c + 10); return; }
        c += 12;
    } else {
        c += 10;
    }
    cpu_charge_insn(c + 18);
    PlayerAirSteer(obj);
    if (rd16(P(0x52))) {
        /* move.w, tst.w, bne.w, loc_171CA, bsr.s, tst.w, beq.w (or rts) */
        cpu_charge_insn(8 + 12 + 10 + 18);
        PlayerAnimStep(obj, 2);
        if (!rd16(P(0x52))) { cpu_charge_insn(12 + 10); PlayerFaceAim(obj); }
        else cpu_charge_insn(12 + 12 + 16);
        return;
    }
    cpu_charge_insn(8 + 12 + 12 + 18);
    uint32_t list = PlayerJumpBody(obj);
    cpu_charge_insn(18);
    uint32_t parts = PlayerJumpLegs(obj);
    cpu_charge_insn(4 + 4 + 10);                          /* the two moveq, bra.w */
    uint16_t out;
    PlayerSprites(obj, 0, 0, &list, &parts, &out);
}

/* loc_15D3A, rising, the ceiling, landing on it, or up held at a ledge, grabbing it, then the
 * controls */
static void air_rising(uint16_t obj, uint32_t c)
{
    wr8(P(6), 0);
    cpu_charge_insn(c + 16 + 18);                         /* clr.b, jsr */
    PlayerCeilingRising(obj);
    c = 4 + 16;
    if (bit8(P(6), 1)) { cpu_charge_insn(c + 10); land_ceiling_timed(obj, 1); return; }
    c += 12 + 16;
    if (bit8(P(6), 2)) {
        c += 8 + 16;
        if (bit8(P(0x69), 0)) { cpu_charge_insn(c + 10); ledge_grab(obj); return; }
        c += 12;
    } else {
        c += 10;
    }
    air_control(obj, c);
}

/* loc_15D1E, falling, the floor after +$4A frames (landing), then the controls */
static void air_falling(uint16_t obj, uint32_t c)
{
    c += 12;
    if ((int16_t)rd16(P(0x4A)) >= 0) {
        wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
        air_control(obj, c + 8 + 16 + 10);
        return;
    }
    cpu_charge_insn(c + 10 + 18);
    PlayerFloorFalling(obj);
    if (bit8(P(6), 0)) { cpu_charge_insn(16 + 10); land_timed(obj, 1); return; }
    air_control(obj, 16 + 12 + 10);
}

/* loc_15D12, the walls, then rising or falling, c the cycles not yet charged */
static void air_walls(uint16_t obj, uint32_t c)
{
    cpu_charge_insn(c + 18);                              /* jsr */
    PlayerSidesTall(obj);
    if ((int16_t)rd16(P(0x1C)) >= 0) air_falling(obj, 4 + 12 + 8);
    else air_rising(obj, 4 + 12 + 10);
}

/* $015CE4. The jump and the fall (states 6, 8, $14, $28), the action's bit 0, jump held for
 * +$48 frames keeps the rise, else gravity $8800, the walls, then rising or falling. */
void PlayerAirborne(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * ends it runs inline on the oracle are charged here), the median was 966 */
    set8(v_playerAction, 0);
    uint32_t c = 20 + 16 + (bit8(P(0x69), 5) ? 10 : 8 + 16) + 12;
    if (!bit8(P(0x69), 5)) wr16(P(0x48), 0xFFFF);
    if ((int16_t)rd16(P(0x48)) >= 0) {
        wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
        c += 8 + 16 + 16;
        if ((int32_t)rd32(P(0x1C)) < 0) { air_rising(obj, c + 10); return; }
        c += 8 + 10;
        air_falling(obj, c);                              /* (bpl.s, after bmi.s, a speed of 0 too) */
        return;
    } else {
        c += 10;
    }
    wr32(P(0x1C), rd32(P(0x1C)) + 0x8800);
    air_walls(obj, c + 32);                               /* addi.l */
}

/* $015EB6. Hanging from a ledge (state $12), the action's bit 0, gravity, the walls, the floor
 * (landing) or the ceiling (landing on it), the animation to $38, then falling. */
void PlayerLedge(uint16_t obj)
{
    set8(v_playerAction, 0);
    wr32(P(0x1C), rd32(P(0x1C)) + 0x8800);
    PlayerSidesTall(obj);
    if ((int16_t)rd16(P(0x1C)) >= 0) {
        PlayerFloorFalling(obj);
        if (bit8(P(6), 0)) { land(obj); return; }
    } else {
        wr8(P(6), 0);
        PlayerCeilingRising(obj);
        if (bit8(P(6), 1)) { land_ceiling(obj); return; }
    }
    if ((int16_t)(rd16(P(0x52)) - 0x38) >= 0) { PlayerFallOff(obj); return; }
    PlayerAnimStep(obj, 2);
}

/* the flying look, the arms $E8F3A (or $E8F6A on odd frames), fire held, the aimed look
 * (LookFireAir with the offsets $198B2, dx 0, dy -1), else facing the pad with the body $E8972,
 * timed, its instructions charged, c the cycles not yet charged */
static void look_flying_timed(uint16_t obj, uint32_t c, int timed)
{
    uint32_t parts = bit8(v_gameFrames + 1, 0) ? 0x0E8F3A : 0x0E8F6A;
    c += 12 + 16 + (bit8(v_gameFrames + 1, 0) ? 10 : 8 + 12) + 16;   /* movea.l, btst, bne.s (movea.l), btst */
    if (bit8(P(0x69), 4)) {
        if (timed) cpu_charge_insn(c + 10 + 12 + 4 + 4 + 8 + 4 + 10);   /* bne.w, lea, the two moveq, lea, nop, bra.w */
        if (timed) LookFireAimedTimed(obj, 0x0172F8, 0x0198B2, 0, 0xFF, parts);
        else LookFireAimed(obj, 0x0172F8, 0x0198B2, 0, 0xFF, parts);
        return;
    }
    if (timed) cpu_charge_insn(c + 12 + 18);              /* bne.w, bsr.w */
    PlayerFaceByPad(obj);
    if (timed) cpu_charge_insn(12 + 4 + 4 + 10);          /* movea.l, the two moveq, bra.w */
    uint32_t list = 0x0E8972;
    uint16_t out;
    PlayerSprites(obj, 0xFF, 0xFE, &list, &parts, &out);
}

static void look_flying(uint16_t obj) { look_flying_timed(obj, 0, 0); }

/* loc_160D8 (sub_1609A's end), fire twice, the dash, jump pressed, with down and no fall flag
 * the dash, else falling at -8, else the flying look, c the cycles not yet charged */
static void flying_control(uint16_t obj, uint32_t c)
{
    c += 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_air_timed(obj, 1); return; }
    c += 12 + 16;
    if (bit8(P(0x6A), 5)) {
        c += 8 + 12;
        if (!rd8(v_fallFlags)) {
            c += 8 + 16;
            if (bit8(P(0x69), 1)) { cpu_charge_insn(c + 10); dash_begin_as(obj, 0x10, 1); return; }
            c += 12;
        } else {
            c += 10;
        }
        /* move.l, bra.s, move.w, bra.w, loc_15C3C, bclr, move.w, bclr, the two move.w, clr.w,
         * move.b, rts */
        cpu_charge_insn(c + 24 + 10 + 16 + 10 + 20 + 16 + 20 + 32 + 16 + 16 + 16);
        wr32(P(0x1C), 0xFFF80000u);
        wr16(P(0x52), 0xFFE0);
        fall(obj);
        return;
    }
    look_flying_timed(obj, c + 10, 1);
}

/* $01615C. A pressed while flying, with down the fire mode toggles, else, the cooldown out, the
 * weapon choice (state $54). */
int PlayerWeaponChoiceFlying(uint16_t obj)
{
    if (!bit8(P(0x6A), 6)) return 0;
    if (!bit8(P(0x69), 1)) {
        if ((int16_t)rd16(v_weaponCooldown) >= 0) return 0;
        wr16(v_weaponSaved, rd16(v_weaponSlot));
        wr16(v_weaponState, 0x12);
        wr8(v_padMask, 0x7F);
        wr16(v_orbitDX, 0);
        wr16(v_orbitDY, 0xFFEE);
        wr16(P(4), 0x54);
        return 1;
    }
    PlayerFireModeToggle(obj);
    return 0;
}

/* $01609A. Flying (state $46, the stage's start and end), the action's bits 0 and 6, the
 * walls, the floor (landing), the ceiling (landing on it), the weapon choice, the controls. */
void PlayerFlying(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the routines it reaches charge their own, the
     * ends it runs inline on the oracle are charged here), the median was 806 */
    set8(v_playerAction, 0);
    set8(v_playerAction, 6);
    cpu_charge_insn(20 + 20 + 18);                        /* the two bset, jsr */
    PlayerSidesTall(obj);
    wr8(P(6), 0);
    cpu_charge_insn(4 + 16 + 18);                         /* nop, clr.b, bsr.w */
    PlayerFloorFalling(obj);
    if (bit8(P(6), 0)) { cpu_charge_insn(16 + 10); land_timed(obj, 1); return; }
    wr8(P(6), 0);
    cpu_charge_insn(16 + 12 + 16 + 18);                   /* btst, bne.w, clr.b, bsr.w */
    PlayerCeilingRising(obj);
    if (bit8(P(6), 1)) { cpu_charge_insn(16 + 10); land_ceiling_timed(obj, 1); return; }
    cpu_charge_insn(16 + 12 + 18);                        /* btst, bne.w, bsr.w */
    if (PlayerWeaponChoiceFlying(obj)) { cpu_charge_insn(10 + 16); return; }   /* bne.w, rts */
    flying_control(obj, 12);
}

/* $015FC4. The spin (state $4E), +$4C turns, then flying (state $46), stopped, gravity $C000,
 * the walls, the floor or ceiling, jump pressed, the dash (down held, no fall flag) or falling
 * at -8 (never ran), else the flying look. */
void PlayerSpin(uint16_t obj)
{
    wr16(P(0x4C), (uint16_t)(rd16(P(0x4C)) - 1));
    if ((int16_t)rd16(P(0x4C)) < 0) {
        wr16(P(4), 0x46);
        wr32(P(0x18), 0);
        wr32(P(0x1C), 0);
        PlayerFaceAim(obj);
        PlayerFlying(obj);
        return;
    }
    set8(v_playerAction, 0);
    set8(v_playerAction, 6);
    PlayerSidesTall(obj);
    wr32(P(0x1C), rd32(P(0x1C)) + 0xC000);
    if ((int32_t)rd32(P(0x1C)) >= 0) {
        wr8(P(6), 0);
        PlayerFloorFalling(obj);
        if (bit8(P(6), 0)) { land(obj); return; }
    } else {
        wr8(P(6), 0);
        PlayerCeilingRising(obj);
        if (bit8(P(6), 1)) { land_ceiling(obj); return; }
    }
    if (bit8(v_fireFlags, 0)) { dash_start_air(obj); return; }
    if (bit8(P(0x6A), 5)) {
        if (!rd8(v_fallFlags) && bit8(P(0x69), 1)) { dash_begin(obj); return; }
        wr32(P(0x1C), 0xFFF80000u);
        wr16(P(0x52), 0xFFE0);
        fall(obj);
        return;
    }
    look_flying(obj);
}

/* $0161A6. Choosing a weapon while flying (state $54), the action's bits 0 and 6, the walls,
 * the floor or ceiling, the choice over, flying (state $46) facing the aim, the flying body. */
void PlayerChoosingFlying(uint16_t obj)
{
    set8(v_playerAction, 0);
    set8(v_playerAction, 6);
    PlayerSidesTall(obj);
    wr8(P(6), 0);
    PlayerFloorFalling(obj);
    if (bit8(P(6), 0)) { land(obj); return; }
    wr8(P(6), 0);
    PlayerCeilingRising(obj);
    if (bit8(P(6), 1)) { land_ceiling(obj); return; }
    if ((int16_t)(rd16(v_weaponState) - 0x12) < 0) {
        wr16(P(4), 0x46);
        PlayerFaceAim(obj);
    }
    uint32_t parts = bit8(v_gameFrames + 1, 0) ? 0x0E8F3A : 0x0E8F6A;
    uint32_t list = 0x0E8972;
    uint16_t out;
    PlayerSprites(obj, 0xFF, 0xFE, &list, &parts, &out);
}

/* ---- the hit and the grab ---- */

/* $016210. Grabbed (state $32), v_playerDeath $8000, no collision but bit 7, stopped, the grab
 * flag's bit 1. */
void PlayerGrabbed(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    wr16(v_playerDeath, 0x8000);
    wr16(P(4), 0x32);
    wr8(P(0x21), 0x80);
    wr16(P(0x5C), 4);
    wr16(P(0x48), 0);
    wr16(P(0x4A), 0);
    wr16(P(0x52), 0);
    wr32(P(0x18), 0);
    wr32(P(0x1C), 0);
    set8(v_grabFlags, 1);
}

/* $01624A. Held (states $32, $34), the action's bit 3, the holder's bit 0 clear, or its bit 2
 * clear with +$4A (up by the buttons pressed) past v_grabEscape, let go (Knockback after a
 * v_grabTimer of $30), else at the holder's place (v_grabX, v_grabY), the animation back. */
void PlayerHeld(uint16_t obj)
{
    set8(v_playerAction, 3);
    int let_go = 0;
    if (!bit8(v_grabFlags, 0)) {
        let_go = 1;
    } else {
        clr8(v_grabFlags, 0);
        if (!bit8(v_grabFlags, 2)) {
            if (rd8(P(0x6A)) & 0x2C) wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) + 1));
            if ((int16_t)(rd16(v_grabEscape) - rd16(P(0x4A))) < 0) {
                clr8(v_grabFlags, 1);
                let_go = 1;
            }
        } else {
            clr8(v_grabFlags, 2);
        }
    }
    if (let_go) {
        wr8(v_grabTimer, 0x30);
        PlayerKnockback(obj);
        return;
    }
    set8(v_grabFlags, 1);
    wr16(P(0x10), rd16(v_grabX));
    wr16(P(0x14), rd16(v_grabY));
    PlayerAnimStep(obj, 0xFFFE);
}

/* $0162A8. Knocked back (state $2A), v_playerDeath $8000, the shots cleared, $C frames, while
 * the hurt timer runs (negative), sound $19 every 8 frames, speed y -1.375 and x
 * v_knockSpeed's (or 0.5625 backwards), else sound $19, y -1.5, x v_knockSpeed's (its word) or
 * 3.5 backwards. */
void PlayerKnockback(uint16_t obj)
{
    wr8(v_padMask, 0x7F);
    clr8(P(0xE), 4);
    wr16(v_playerDeath, 0x8000);
    ClearShots();
    wr16(P(4), 0x2A);
    wr16(P(0x48), 0xC);
    if ((int16_t)rd16(P(0x5E)) < 0) {
        if (!(rd16(v_gameFrames) & 7)) QueueSoundUnless2(0x19);
        wr32(P(0x1C), 0xFFFEA000u);
        if (rd32(v_knockSpeed)) { wr32(P(0x18), rd32(v_knockSpeed)); return; }
        wr32(P(0x18), 0xFFFF7000u);
        if (!bit8(P(0xE), 3)) wr32(P(0x18), 0 - rd32(P(0x18)));
        return;
    }
    QueueSoundUnless2(0x19);
    wr32(P(0x1C), 0xFFFE8000u);
    if (rd16(v_knockSpeed)) { wr32(P(0x18), rd32(v_knockSpeed)); return; }
    wr32(P(0x18), 0xFFFC8000u);
    if (!bit8(P(0xE), 3)) wr32(P(0x18), 0 - rd32(P(0x18)));
}

/* $0163BE. Back from a hit, v_playerDeath 0, shown ($CD00), the collision on. */
void PlayerRecover(uint16_t obj)
{
    wr16(v_playerDeath, 0);
    wr16(P(2), 0xCD00);
    wr8(P(0x21), 0x81);
}

/* $01635A. Flying back from a hit (state $2A), the hurt sprites ($E8BAA, $E89C2), +$48 frames,
 * then back, falling with both fall flags, gravity $6000, the walls, the floor (back and
 * landing) or the ceiling going up. */
void PlayerKnockedBack(uint16_t obj)
{
    /* charged by instruction (the two movea.l, the two moveq, bsr.w 18, subq.w #,d16 16, bpl.s,
     * move.b #,abs.w 16, addi.l #,d16 32, tst.w d16 12, bmi.s, btst 16, beq.s, clr.b d16 16, jmp
     * (d16,pc) 10, rts 16, landing run inline), paid before each call, the fit was 50 on entry,
     * 158 on leaving */
    cpu_charge_insn(12 + 12 + 4 + 4 + 18);
    uint32_t list = 0x0E8BAA, parts = 0x0E89C2;
    uint16_t out;
    PlayerSprites(obj, 0xFF, 0xFF, &list, &parts, &out);
    wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
    if ((int16_t)rd16(P(0x48)) < 0) {
        cpu_charge_insn(16 + 8 + 18);
        PlayerRecover(obj);
        cpu_charge_insn(18);
        PlayerFallOff(obj);
        wr8(v_fallFlags, 1);
        wr8(v_fallFlags + 1, 1);
        cpu_charge_insn(16 + 16 + 10);
        PlayerAirborne(obj);
        return;
    }
    wr32(P(0x1C), rd32(P(0x1C)) + 0x6000);
    cpu_charge_insn(16 + 10 + 32 + 18);
    PlayerSidesTall(obj);
    if ((int16_t)rd16(P(0x1C)) >= 0) {
        cpu_charge_insn(12 + 8 + 18);
        PlayerFloorFalling(obj);
        if (!bit8(P(6), 0)) { cpu_charge_insn(16 + 10 + 16); return; }
        cpu_charge_insn(16 + 8 + 18);
        PlayerRecover(obj);
        cpu_charge_insn(10);
        land_timed(obj, 1);
        return;
    }
    wr8(P(6), 0);
    cpu_charge_insn(12 + 10 + 16 + 10);
    PlayerCeilingRising(obj);
}

/* ---- upside down, on a ceiling ---- */

/* $0166EA. A pressed on a ceiling, with up held the fire mode toggles (sound $A3), else, the
 * cooldown out, the weapon choice (state $20, the orbit's centre on the player). */
int PlayerWeaponChoiceCeiling(uint16_t obj)
{
    if (!bit8(P(0x6A), 6)) return 0;
    if (bit8(P(0x69), 0)) {
        wr16(v_shotMode, rd16(v_shotMode) ^ 2);
        QueueSoundUnless2(0xA3);
        return 0;
    }
    if ((int16_t)rd16(v_weaponCooldown) >= 0) return 0;
    wr16(v_weaponSaved, rd16(v_weaponSlot));
    wr16(v_weaponState, 0x12);
    wr8(v_padMask, 0x7F);
    wr16(v_orbitDX, 0);
    wr16(v_orbitDY, 0);
    wr32(P(0x18), 0);
    wr32(P(0x1C), 0);
    wr16(P(4), 0x20);
    wr16(P(0x5C), 0x10);
    if (bit8(P(0x69), 0)) wr16(P(0x5C), 0x14);
    return 1;
}

/* $016402. Standing on a ceiling (state $18), PlayerStanding's upside down (up crouches). */
void PlayerStandingCeiling(uint16_t obj)
{
    /* charged by instruction, as PlayerStanding (jsr (d16,pc) and a nop for its calls of the
     * walls and the ceiling, the walks' code is the floor's, the same times) */
    cpu_charge_insn(18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { cpu_charge_insn(4 + 16 + 10); PlayerFallOffCeiling(obj); return; }
    cpu_charge_insn(4 + 16 + 12 + 18);
    PlayerDust(obj);
    cpu_charge_insn(18);
    if (PlayerWeaponChoiceCeiling(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheckCeiling(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_ceiling_timed(obj, 1); return; }
    c += 12 + 16;
    if (!bit8(P(0x69), 4) || !rd16(v_shotMode)) {
        c += bit8(P(0x69), 4) ? 8 + 12 + 8 : 10;
        c += 16;
        if (bit8(P(0x69), 0)) { cpu_charge_insn(c + 10); PlayerCrouchCeiling(obj); return; }
        c += 12 + 16;
        if (bit8(P(0x69), 2)) { cpu_charge_insn(c + 10 + walk_from_stand_cycles(obj)); walk_from_stand_ceiling(obj); return; }
        c += 12 + 16;
        if (bit8(P(0x69), 3)) { cpu_charge_insn(c + 10 + walk_from_stand_cycles(obj)); walk_from_stand_ceiling(obj); return; }
        c += 12;
    } else {
        c += 8 + 12 + 10;
    }
    c += 16;
    /* LookIdle inline, as PlayerStanding's */
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10 + 12 + 10 + 8 + 14 + 14 + 12 + 12 + 10); LookIdle(obj); }
    else { cpu_charge_insn(c + 12 + 10); LookFireStandingCeiling(obj); }
}

/* $01652C. Crouching on a ceiling (state $22), PlayerCrouching's upside down, jump pressed
 * without up drops off, with up the dash. */
void PlayerCrouchingCeiling(uint16_t obj)
{
    /* charged by instruction, as PlayerCrouching (jump pressed, up held the dash, else off the
     * ceiling), the fit was 38 on entry, 814 on leaving */
    set8(v_playerAction, 1);
    cpu_charge_insn(20 + 18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { cpu_charge_insn(4 + 16 + 10); PlayerFallOffCeiling(obj); return; }
    cpu_charge_insn(4 + 16 + 12 + 18);
    if (PlayerWeaponChoiceCeiling(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(P(0x6A), 5)) {
        c += 8 + 16;
        if (!bit8(P(0x69), 0)) { cpu_charge_insn(c + 10); PlayerFallOffCeiling(obj); return; }
        cpu_charge_insn(c + 12 + 10 + 10);                /* bra.w, loc_1592E's bra.s (its move.w dash_begin_as's 16) */
        dash_begin_as(obj, 0x24, 1);
        return;
    }
    c += 10 + 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_ceiling_timed(obj, 1); return; }
    cpu_charge_insn(c + 12 + 18);
    PlayerSlowDefault(obj);
    wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
    c = 16;                                               /* subq.w */
    if ((int16_t)rd16(P(0x48)) < 0) {
        wr16(P(0x48), 0xFFFF);
        c += 8 + 16 + 16;
        int stay = 0;
        if (!bit8(P(0x69), 4)) c += 10;
        else if (c += 8 + 12, rd16(v_shotMode)) { c += 10; stay = 1; }
        else c += 8;
        if (!stay) {
            c += 16;
            if (!bit8(P(0x69), 0)) { cpu_charge_insn(c + 10 + 150); stand_ceiling(obj); return; }
            c += 12;
        }
    } else c += 10;
    c += 16;
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10); look_crouch_timed(obj); }
    else { cpu_charge_insn(c + 12 + 10); look_fire_crouching_ceiling_timed(obj); }
}

/* $0165C2. Standing still on a ceiling (state $1E), PlayerStill's upside down. */
void PlayerStillCeiling(uint16_t obj)
{
    PlayerSides(obj);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { PlayerFallOffCeiling(obj); return; }
    if (PlayerWeaponChoiceCeiling(obj)) return;
    if (PlayerJumpCheckCeiling(obj)) return;
    if (bit8(v_fireFlags, 0)) { dash_start_ceiling(obj); return; }
    if (bit8(P(0x69), 0)) { PlayerCrouchCeiling(obj); return; }
    PlayerSlowDefault(obj);
    if (!rd32(P(0x18))) {
        if (bit8(P(0x69), 2) || bit8(P(0x69), 3)) { walk_from_still_ceiling(obj); return; }
        stand_ceiling(obj);
        return;
    }
    if (bit8(P(0x69), 4)) { LookFireStillHeldCeiling(obj); return; }
    uint32_t list = 0x0E8972, parts = 0x0E89C2;
    uint16_t out;
    PlayerSprites(obj, 0, 6, &list, &parts, &out);
}

/* $016670. Landing on a ceiling (state $26), PlayerLanding's upside down. */
void PlayerLandingCeiling(uint16_t obj)
{
    PlayerSides(obj);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { PlayerFallOffCeiling(obj); return; }
    if (PlayerWeaponChoiceCeiling(obj)) return;
    if (PlayerJumpCheckCeiling(obj)) return;
    if (bit8(v_fireFlags, 0)) { dash_start_ceiling(obj); return; }
    PlayerSlow(obj, 0x4000);
    wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
    wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
    if ((int16_t)rd16(P(0x48)) < 0) {
        if (bit8(P(0x69), 0)) {
            PlayerCrouchCeiling(obj);
            wr16(P(0x48), 0xFFFF);
        } else {
            if (bit8(P(0x69), 2) || bit8(P(0x69), 3)) { walk_from_still_ceiling(obj); return; }
            stand_still_ceiling(obj);
            return;
        }
    }
    if (!bit8(P(0x69), 4)) LookCrouch(obj);
    else LookFireCrouchingCeiling(obj);
}

/* $01674A. Choosing a weapon on a ceiling (state $20), the choice over, standing on it, off
 * it, falling, the idle look. */
void PlayerChoosingCeiling(uint16_t obj)
{
    if ((int16_t)(rd16(v_weaponState) - 0x12) < 0) { stand_ceiling(obj); return; }
    PlayerSides(obj);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { PlayerFallOffCeiling(obj); return; }
    LookIdle(obj);
}

/* $0167EE. Walking on a ceiling (state $1A), PlayerWalking's upside down. */
void PlayerWalkingCeiling(uint16_t obj)
{
    /* charged by instruction, as PlayerWalking (the same code at $0167EE, jsr (d16,pc) and a
     * nop for its calls of the walls and the ceiling), the fit was 18 on entry, 866 on leaving */
    cpu_charge_insn(18);
    PlayerSides(obj);
    cpu_charge_insn(4 + 18);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { cpu_charge_insn(4 + 16 + 10); PlayerFallOffCeiling(obj); return; }
    cpu_charge_insn(4 + 16 + 12 + 18);
    if (PlayerWeaponChoiceCeiling(obj)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(8 + 18);
    if (PlayerJumpCheckCeiling(obj)) { cpu_charge_insn(10 + 16); return; }
    uint32_t c = 8 + 16;
    if (bit8(v_fireFlags, 0)) { cpu_charge_insn(c + 10); dash_start_ceiling_timed(obj, 1); return; }
    c += 12 + 16;
    if (bit8(P(0x69), 0)) { cpu_charge_insn(c + 10); PlayerCrouchCeiling(obj); return; }
    c += 12 + 16;
    if (!bit8(P(0x69), 4)) c += 10;
    else if (c += 8 + 12, rd16(v_shotMode)) { cpu_charge_insn(c + 10 + 90); stand_still_ceiling(obj); return; }
    else c += 12;
    c += 16;
    if (!bit8(P(0x69), 2)) {
        c += 8 + 16;
        if (!bit8(P(0x69), 3)) { cpu_charge_insn(c + 10 + 90); stand_still_ceiling(obj); return; }
        c += 12;
    } else c += 10;
    cpu_charge_insn(c + 18);
    PlayerAccelerate(obj);
    c = 16;
    if (!bit8(P(0x69), 4)) { cpu_charge_insn(c + 10); LookWalkTimed(obj); return; }
    c += 12 + 16;
    if (bit8(P(0x69), 3)) {
        c += 8 + 16;
        if (!bit8(P(0xE), 3)) { cpu_charge_insn(c + 10 + 80); walk_fire_start_ceiling(obj); return; }
        c += 12 + 10;
    } else {
        c += 10 + 16;
        if (bit8(P(0xE), 3)) { cpu_charge_insn(c + 10 + 80); walk_fire_start_ceiling(obj); return; }
        c += 12 + 10;
    }
    /* loc_1715A inline, as loc_1716A in PlayerWalking */
    cpu_charge_insn(c + 18);
    uint16_t dy;
    uint32_t legs = WalkFireStepFast(obj, &dy);
    cpu_charge_insn(4 + 4 + 12 + 10 + 8 + 4);
    LookFireAimedTimed(obj, 0x0172BC, 0x019912, 0xFF, (uint8_t)(dy + 3), legs);
}

/* $016890. Walking backwards and firing on a ceiling (state $1C), PlayerWalkingFire's upside
 * down. */
void PlayerWalkingFireCeiling(uint16_t obj)
{
    PlayerSides(obj);
    PlayerCeiling(obj);
    if (!bit8(P(6), 1)) { PlayerFallOffCeiling(obj); return; }
    if (PlayerWeaponChoiceCeiling(obj)) return;
    if (PlayerJumpCheckCeiling(obj)) return;
    if (bit8(v_fireFlags, 0)) { dash_start_ceiling(obj); return; }
    if (bit8(P(0x69), 0)) { PlayerCrouchCeiling(obj); return; }
    if (!bit8(P(0x69), 4)) { walk_start_ceiling(obj); return; }
    LookFireBackwardsCeiling(obj);
    if (bit8(P(0x69), 2)) {
        if (!bit8(P(0xE), 3)) { walk_start_ceiling(obj); return; }
        accelerate_left_slow(obj, 0);
        return;
    }
    if (!bit8(P(0x69), 3)) { stand_still_ceiling(obj); return; }
    if (bit8(P(0xE), 3)) { walk_start_ceiling(obj); return; }
    accelerate_right_slow(obj, 0);
}

/* $016902. State $48, upside down, facing the pad's left or right. */
void PlayerFaceUpsideDown(uint16_t obj)
{
    set8(P(0xE), 4);
    if (bit8(v_padHeld, 2)) { clr8(P(0xE), 3); return; }
    if (bit8(v_padHeld, 3)) set8(P(0xE), 3);
}

/* $016928. State $4A, standing on a ceiling. */
void PlayerToCeiling(uint16_t obj) { stand_ceiling(obj); }

/* $01692C. State $4C, gravity $8800 until falling, then the right way up, the crouched look. */
void PlayerTurningOver(uint16_t obj)
{
    wr32(P(0x1C), rd32(P(0x1C)) + 0x8800);
    if ((int32_t)rd32(P(0x1C)) >= 0) { PlayerFallOff(obj); return; }
    clr8(P(0xE), 4);
    LookCrouchFlat(obj);
}

/* ---- off the screen and back, the fly-ins ---- */

/* loc_1720C, the continue markers, +$48 + 1 entries of the ready list at $A100 from x - $10,
 * drawn, the mapping by the frame (the table at $17242) */
static void continue_markers(uint16_t obj)
{
    /* (charged by instruction for PlayerFellOffScreen) */
    uint16_t at = 0xA100, x = (uint16_t)(rd16(P(0x10)) + 0xFFF0);
    int16_t n = (int16_t)rd16(P(0x48));
    uint32_t c = 8 + 4 + 12 + 12 + 8;
    do {
        cpu_charge_insn(c + 18);
        SpriteEntry(&at, &x);
        c = 4 + (n > 0 ? 10 : 8);
    } while (--n >= 0);
    wr16(at, 0xFFFF);
    cpu_charge_insn(c + 12 + 20);
    DrawSpriteList(0xFFFFA100u);
    wr32(P(8), rom32(0x017242u + ((rd16(v_gameFrames) << 2) & 0x1C)));
    cpu_charge_insn(12 + 10 + 8 + 32 + 16);
}

/* $015134. Fallen off the screen (state $36), the action's bits 5 and 0, the health down 1
 * (2 on even frames) to 0, the hurt timer $10, +$4A frames, then (or a button pressed, sound
 * $BD, +$48 out) back (state $38), shown, falling in from y $170 at -9, the pad free, the look
 * kept. */
void PlayerFellOffScreen(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 266 on entry, 156 on leaving) */
    uint32_t c = 20 + 20 + 16 + 16;
    set8(v_playerAction, 5);
    set8(v_playerAction, 0);
    wr8(P(0x20), 8);
    if (!bit8(v_gameFrames + 1, 0)) { wr16(v_health, (uint16_t)(rd16(v_health) - 1)); c += 8 + 16; } else c += 10;
    wr16(v_health, (uint16_t)(rd16(v_health) - 1));
    c += 16;
    if ((int16_t)rd16(v_health) < 0) { wr16(v_health, 0); c += 8 + 16; } else c += 10;
    wr16(P(0x5E), 0x10);
    wr16(P(0x4A), (uint16_t)(rd16(P(0x4A)) - 1));
    c += 16 + 16;
    int back = (int16_t)rd16(P(0x4A)) < 0;
    if (back) c += 10;
    else {
        c += 8 + 12 + 8;
        if (!(rd8(P(0x6A)) & 0x70)) c += 10;
        else {
            cpu_charge_insn(c + 8 + 8 + 20);
            QueueSoundUnless2(0xBD);
            wr16(P(0x48), (uint16_t)(rd16(P(0x48)) - 1));
            back = (int16_t)rd16(P(0x48)) < 0;
            c = 16 + (back ? 10 : 8);
        }
    }
    if (!back) { cpu_charge_insn(c + 10); continue_markers(obj); return; }
    cpu_charge_insn(c + 16 + 16 + 16 * 3 + 24 + 16 + 16 * 2 + 20 * 2 + 16 * 2);   /* into PlayerFallingBack */
    wr16(v_playerDeath, 0);
    wr8(v_padMask, 0x7F);
    wr16(P(4), 0x38);
    wr16(P(2), 0xCD00);
    wr16(P(0x5C), 0xC);
    wr32(P(0x1C), 0xFFF70000u);
    wr16(P(0x5E), 0x50);
    wr16(P(0x48), 0);
    wr16(P(0x4A), 0);
    wr8(P(0xE), rd8(P(0x4C)));
    wr8(P(0x20), rd8(P(0x4D)));
    wr16(P(0x14), 0x170);
    wr16(P(0x52), 0xFF80);
    PlayerFallingBack(obj);
}

/* $0151D0. Falling back in (state $38), gravity $3000, once falling, the fall flags cleared,
 * the jump's course from the walls on. */
void PlayerFallingBack(uint16_t obj)
{
    /* charged by instruction (bclr, addi.l, bmi.w (the two clr.b, bra.w), then PlayerAirborne's
     * code from loc_15D12), the median was 386 */
    uint32_t c = 20 + 32;
    clr8(v_fireFlags, 0);
    wr32(P(0x1C), rd32(P(0x1C)) + 0x3000);
    if ((int32_t)rd32(P(0x1C)) >= 0) {
        wr8(v_fallFlags, 0);
        wr8(v_fallFlags + 1, 0);
        c += 12 + 16 + 16 + 10;
    } else {
        c += 10;
    }
    air_walls(obj, c);
}

/* $016942. State $50 (never ran), the fly-in from the left, shown, the action's low bit 0, the
 * next state, from ($78, $100) at (4.0625, 1.5) facing right, the dash's hurt object (sound
 * $E0) and look, then the dash. */
void PlayerFlyInLeft(uint16_t obj)
{
    wr16(v_playerDeath, 0);
    wr8(v_padMask, 0x70);
    set8(v_playerAction + 1, 0);
    wr16(P(2), 0xCD00);
    wr16(P(4), (uint16_t)(rd16(P(4)) + 2));
    wr16(P(0x48), 0);
    ClearShots();
    wr16(P(0x10), 0x78);
    wr16(P(0x14), 0x100);
    wr32(P(0x18), 0x41000);
    wr32(P(0x1C), 0x18000);
    set8(P(0xE), 3);
    clr8(P(0xE), 4);
    uint16_t a = 0xC5C0;
    wr16(a, 0x230);
    wr8((uint16_t)(a + 0x21), 0x54);
    wr16((uint16_t)(a + 2), 0x4000);
    wr32((uint16_t)(a + 8), 0x0E8F22);
    wr16((uint16_t)(a + 0xE), rd16(P(0xE)));
    wr16((uint16_t)(a + 0xE), rd16((uint16_t)(a + 0xE)) ^ 0x1000);
    wr8((uint16_t)(a + 0x20), rd8(P(0x20)));
    wr16((uint16_t)(a + 0x10), rd16(P(0x10)));
    wr16((uint16_t)(a + 0x14), rd16(P(0x14)));
    QueueSoundUnless2(0xE0);
    wr32(P(8), 0x0E8E6A);
    PlayerFlyingIn(obj);
}

/* $0169E0. Flying in (state $52), while +$48 is 0 the speeds ease ($620, $C00), the shield
 * bits, the action's bit 4, the trail, else the shield off, the shots cleared, the action's
 * low bit 0 off, falling at (6.5, -1) with the animation at -$20. */
void PlayerFlyingIn(uint16_t obj)
{
    if (!rd16(P(0x48))) {
        wr32(P(0x1C), rd32(P(0x1C)) - 0x620);
        wr32(P(0x18), rd32(P(0x18)) - 0xC00);
        set8(P(0x21), 6);
        set8(P(0x23), 4);
        set8(v_playerAction, 4);
        DashTrailSpawn(obj);
        return;
    }
    clr8(P(0x21), 6);
    clr8(P(0x23), 4);
    ClearShots();
    clr8(v_playerAction + 1, 0);
    wr16(P(0x52), 0xFFE0);
    wr32(P(0x18), 0x68000);
    wr16(P(0x1C), 0xFFFF);
    fall(obj);
}

/* $016A3E. State $58, the animation on by 4, facing the aim once it is at 0. */
void PlayerAnimForward(uint16_t obj) { PlayerAnimFace(obj, 4); }

/* $016A44. State $5A, the animation back by 4. */
void PlayerAnimBackward(uint16_t obj) { PlayerAnimFace(obj, 0xFFFC); }

/* $016A4A. State $5C (never ran), the fly-in's stand at ($120, $100), facing right, the next
 * state, then PlayerStandIn. */
void PlayerStandInStart(uint16_t obj)
{
    wr16(P(4), (uint16_t)(rd16(P(4)) + 2));
    wr8(v_padMask, 0x70);
    set8(v_playerAction + 1, 0);
    wr16(P(2), 0xCD00);
    ClearShots();
    wr16(P(0x10), 0x120);
    wr16(P(0x14), 0x100);
    set8(P(0xE), 3);
    clr8(P(0xE), 4);
    wr32(P(8), 0x0E8E6A);
    PlayerStandIn(obj);
}

/* $016A86. State $5E (never ran), shielded, the mapping $E8EBA ($E8E6A on even frames). */
void PlayerStandIn(uint16_t obj)
{
    set8(P(0x23), 4);
    wr32(P(8), 0x0E8EBA);
    if (!bit8(v_gameFrames + 1, 0)) wr32(P(8), 0x0E8E6A);
}
