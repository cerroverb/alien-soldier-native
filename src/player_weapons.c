/* The weapons' state, the slot in use (v_weaponSlot, of the four at v_weaponSlots), the state
 * (v_weaponState, the table at $17984), the change of weapon by the orbiting icons (state
 * $12-$14, ShotOrbit's shots around the player), the four slots' gauges. */
#include "game.h"

#define WEAPON_STATES 0x017984u    /* word offsets from $1799A, by v_weaponState */
#define GAUGE_STEPS   0x0178DAu    /* frames between a gauge's steps, by the weapon */
#define ICON_MAPS     0x0178E6u    /* the icons' mappings, by the weapon */
#define ORBIT_PLACES  0x017AA4u    /* the orbit's angle for each slot */
#define ICON_ANGLES   0x017A9Cu    /* the icons' own angles */
#define WEAPON_DATA   0x01938Eu    /* (a2 in the states) */

/* $0178FE. The state's routine, then the gauges (+$10 of each slot) of the slots not in use
 * (all but the one in use, with the state $12 or more, all four) grow by 2 every
 * GAUGE_STEPS frames of their weapon, to their most (+$18). */
void WeaponsFrame(uint16_t obj)
{
    /* charged by instruction (the 68000's times, WeaponState's time its own), paid before the
       call as the cartridge runs, the median was 596 */
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 12 + 18);                        /* tst.b, bmi.w, bsr.w */
    WeaponState(obj);
    uint16_t skip = rd16(v_weaponSlot);
    uint32_t c = 12 + 16;                                 /* move.w, cmpi.w */
    if ((int16_t)(rd16(v_weaponState) - 0x12) >= 0) { c += 8 + 4; skip = 8; } else c += 10;
    c += 8 + 8 + 4 + 4;                                   /* movea.w, lea, moveq x2 */
    uint16_t s = v_weaponSlots;
    for (uint16_t i = 0; i < 8; i = (uint16_t)(i + 2), s = (uint16_t)(s + 2)) {
        c += 4 + 8 + 4 + (i < 6 ? 10 : 14);               /* cmp.w, addq.w x2, dbf */
        if (i == skip) { c += 10; continue; }
        c += 8 + 8 + 16;                                  /* beq.s, move.w, subq.w */
        uint16_t weapon = rd16(s);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | weapon;
        wr16((uint16_t)(s + 8), (uint16_t)(rd16((uint16_t)(s + 8)) - 1));
        if ((int16_t)rd16((uint16_t)(s + 8)) >= 0) { c += 10; continue; }
        c += 8 + 22 + 16 + 12 + 12;                       /* bpl.s, move.w, addq.w, move.w, cmp.w */
        wr16((uint16_t)(s + 8), rom16(GAUGE_STEPS + (uint32_t)(int32_t)(int16_t)weapon));
        wr16((uint16_t)(s + 0x10), (uint16_t)(rd16((uint16_t)(s + 0x10)) + 2));
        uint16_t most = rd16((uint16_t)(s + 0x18));
        reg_d2 = (reg_d2 & 0xFFFF0000u) | most;
        if ((int16_t)(most - rd16((uint16_t)(s + 0x10))) < 0) { c += 8 + 12; wr16((uint16_t)(s + 0x10), most); }
        else c += 10;
    }
    cpu_charge_insn(c + 16);
}

/* $017952. The timers v_weaponTimer and v_weaponCooldown down (to -1), then the state's routine
 * (the table at $17984, states 0, $E and $10 lead to an rts) with the slot in use (a1) and
 * WEAPON_DATA (a2). */
void WeaponState(uint16_t obj)
{
    /* charged by instruction (movea.w abs.w 12, adda.w # 12, lea (d16,pc) 8, nop, tst.w abs.w
     * 12, bmi.s, subq.w #,abs.w 16, move.w abs.w 12, movea.w (d8,pc,Xn) 14, adda.l # 16, jmp
     * (a0) 8), the median was 132 */
    cpu_charge_insn(12 + 12 + 8 + 4 + 12 + ((int16_t)rd16(v_weaponTimer) < 0 ? 10 : 8 + 16)
                    + 12 + ((int16_t)rd16(v_weaponCooldown) < 0 ? 10 : 8 + 16) + 12 + 14 + 16 + 8);
    if ((int16_t)rd16(v_weaponTimer) >= 0) wr16(v_weaponTimer, (uint16_t)(rd16(v_weaponTimer) - 1));
    if ((int16_t)rd16(v_weaponCooldown) >= 0) wr16(v_weaponCooldown, (uint16_t)(rd16(v_weaponCooldown) - 1));
    uint16_t slot = (uint16_t)(v_weaponSlots + rd16(v_weaponSlot));
    switch (0x01799A + (uint32_t)(int32_t)(int16_t)rom16(WEAPON_STATES + rd16(v_weaponState))) {
    case SYM_WeaponBuster: WeaponBuster(slot); return;
    case SYM_WeaponLancer: WeaponLancer(slot); return;
    case SYM_WeaponFlame: WeaponFlame(slot); return;
    case SYM_WeaponRanger: WeaponRanger(slot); return;
    case SYM_WeaponSword: WeaponSword(slot); return;
    case SYM_WeaponForce: WeaponForce(slot); return;
    case SYM_WeaponChoiceOpen: WeaponChoiceOpen(obj); return;
    case SYM_WeaponChoice: WeaponChoice(obj); return;
    default: cpu_charge_insn(16); return;  /* loc_17950, rts (its 16 cycles, the oracle runs it) */
    }
}

/* $01799A. The slot in use (a0) and the state's weapon index (d0, the table at $179AC). */
uint16_t WeaponInUse(uint16_t *slot)
{
    *slot = (uint16_t)(v_weaponSlots + rd16(v_weaponSlot));
    return rom16(0x0179ACu + rd16(v_weaponState));
}

/* $017B5E. The weapons' work words $801C-$802F cleared (the homing target, the drift, the
 * homing table). */
void WeaponClear(void)
{
    wr16(v_homingTarget, 0);
    wr16(0x801E, 0);
    wr16(0x8020, 0);
    wr16(0x8022, 0);
    wr16(v_driftY, 0);
    wr16(0x8026, 0);
    wr16(v_driftX, 0);
    wr16(v_homingShift, 0);
    wr16(v_homingTable, 0);
    wr16(0x802E, 0);
}

/* $017C4E. The slot in use is the one the orbit leads with. */
void WeaponSlotFromOrbit(void)
{
    wr16(v_weaponSlot, rd16(v_orbitLead));
}

/* $017BFC. The weapon of the slot in use taken up, its state (the weapon + 2), the cleared work,
 * the first 16 shot slots cleared. */
void WeaponTake(void)
{
    uint16_t s = (uint16_t)(v_weaponSlots + rd16(v_weaponSlot));
    uint16_t st = (uint16_t)(rd16(s) + 2);
    wr16(v_weaponState, st);
    wr16(v_weaponArtDma, (uint16_t)(st << 1));
    WeaponClear();
    ClearShots16();
}

/* $017C1A. Back to a weapon, in state 0 or $12 and up, the saved slot's (v_weaponSaved),
 * v_weaponCooldown 0, the first 16 shot slots cleared. */
void WeaponBack(void)
{
    uint16_t st = rd16(v_weaponState);
    if (!st) wr16(v_weaponSaved, 0);
    if (!st || (int16_t)(st - 0x12) >= 0) {
        uint16_t slot = rd16(v_weaponSaved);
        wr16(v_weaponSlot, slot);
        st = (uint16_t)(rd16((uint16_t)(v_weaponSlots + slot)) + 2);
        wr16(v_weaponState, st);
    }
    wr16(v_weaponArtDma, (uint16_t)(st << 1));
    wr16(v_weaponCooldown, 0);
    ClearShots16();
}

/* $017AAC. The orbit turns (v_orbitStep a frame, by $10) to its slot's place, there, right or
 * left pressed moves the lead to the next or the last slot (sound $A8). */
void OrbitTurn(void)
{
    uint16_t a = rd16(v_orbitAngle);
    if (a != rom16(ORBIT_PLACES + rd16(v_orbitLead))) {
        wr16(v_orbitAngle, (uint16_t)((a + rd16(v_orbitStep)) & 0x1F0));
        return;
    }
    if (bit8(PLAYER_OBJ + 0x6A, 3)) {
        wr16(v_orbitStep, 0xFFF0);
        wr16(v_orbitLead, (uint16_t)(rd16(v_orbitLead) + 2));
        wr16(v_orbitLead, rd16(v_orbitLead) & 6);
        QueueSoundUnless2(0xA8);
        return;
    }
    if (bit8(PLAYER_OBJ + 0x6A, 2)) {
        wr16(v_orbitStep, 0x10);
        wr16(v_orbitLead, (uint16_t)(rd16(v_orbitLead) - 2));
        wr16(v_orbitLead, rd16(v_orbitLead) & 6);
        QueueSoundUnless2(0xA8);
    }
}

/* $0179C2. State $12, the choice opens. The slot in use marked ($258), the orbit led by it at
 * radius $A0 half a turn off its place, v_weaponTimer 0, the shots cleared, the mark at
 * $C2C0 and the four icons (type $3C, ShotOrbit) around the player, sound $C0. */
void WeaponChoiceOpen(uint16_t obj)
{
    (void)obj;
    uint16_t slot = rd16(v_weaponSlot);
    wr16((uint16_t)(0xA258 + slot), 0x258);
    wr16(v_orbitLead, rd16(v_weaponSlot));
    wr16(v_weaponState, (uint16_t)(rd16(v_weaponState) + 2));
    WeaponClear();
    wr16(v_weaponArtDma, 0x14);
    wr16(v_orbitAngle, (uint16_t)((rom16(ORBIT_PLACES + rd16(v_orbitLead)) + 0x100) & 0x1FF));
    wr16(v_orbitRadius, 0xA0);
    wr16(v_weaponTimer, 0);                /* (d0, which WeaponClear left 0) */
    ClearShots();
    uint16_t m = 0xC2C0;
    wr16(m, 0x10);
    wr32((uint16_t)(m + 8), 0x0E968C);
    wr16((uint16_t)(m + 2), 0xE080);
    wr16((uint16_t)(m + 0x10), 0x80);
    wr16((uint16_t)(m + 0x14), 0x80);
    wr16((uint16_t)(m + 0xE), 0xC80);
    wr16((uint16_t)(m + 0xE), rd16((uint16_t)(m + 0xE)) | rd16(v_shotPriority));
    uint16_t a = 0xC320, s = v_weaponSlots;
    uint16_t pri = rd16(v_shotPriority);
    for (uint16_t k = 0; k < 4; k++, a = (uint16_t)(a + 0x60), s = (uint16_t)(s + 2)) {
        wr16(a, 0x3C);
        wr16((uint16_t)(a + 2), 0xC080);
        wr16((uint16_t)(a + 0x10), rom16(WEAPON_DATA + 0x10));
        wr16((uint16_t)(a + 0x14), rom16(WEAPON_DATA + 0x14));
        wr16((uint16_t)(a + 0xE), pri);
        uint16_t w = (uint16_t)(rd16(s) << 1);
        wr32((uint16_t)(a + 8), rom32(ICON_MAPS + (uint32_t)(int32_t)(int16_t)w));
        wr16((uint16_t)(a + 0x48), (uint16_t)(k * 2));
        wr16((uint16_t)(a + 0x50), rom16(ICON_ANGLES + 2 * k));
    }
    QueueSoundUnless2(0xC0);
}

/* $017B8A. State $14, the choice. The orbit closes in (8 a frame, turning with the facing) to
 * radius $20, then turns with the pad, fire, jump or A (or the player's death) takes the
 * weapon (sound $A7), landing, or a script, goes back to the weapon held. */
void WeaponChoice(uint16_t obj)
{
    (void)obj;
    WeaponSlotFromOrbit();
    if (!rd16(v_playerDeath)) {
        if (!bit8(v_playerAction, 6) && bit8(v_playerAction, 0)) { WeaponBack(); return; }
        if (rd16(v_inputScript)) { WeaponBack(); return; }
        wr16(v_orbitRadius, (uint16_t)(rd16(v_orbitRadius) - 8));
        if ((int16_t)(rd16(v_orbitRadius) - 0x20) >= 0) {
            int16_t d = bit8(PLAYER_OBJ + 0xE, 3) ? 16 : -16;
            wr16(v_orbitAngle, (uint16_t)(rd16(v_orbitAngle) + d));
            wr16(v_orbitAngle, rd16(v_orbitAngle) & 0x1F8);
            return;
        }
        OrbitTurn();
        wr16(v_orbitRadius, 0x20);
        if (!(rd8(PLAYER_OBJ + 0x6A) & 0x70)) return;
    }
    QueueSoundUnless2(0xA7);
    wr16(v_weaponCooldown, 8);
    WeaponTake();
}

/* ---- the weapons' own states (the table at $17984, by v_weaponState, a1 the slot in use,
 * a2 WEAPON_DATA), each sets the homing table (v_homingTable, the shots' speeds by angle, or a
 * level) from the slot's gauge, then marks a target for the shots that home. ---- */

/* loc_192D0. The target's mark, four corners of the ready list at $A100 around the object's
 * box (inside the screen's $80-$1BF, $A0-$15F), closing in by the frame (8 steps of 2 from
 * $1A), drawn. */
static void mark_target(uint16_t a, uint32_t c)
{
    uint16_t y = rd16((uint16_t)(a + 0x14)), x = rd16((uint16_t)(a + 0x10));
    c += 16;
    if ((int16_t)(y - 0x160) >= 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 16;
    if ((int16_t)(y - 0xA0) < 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 16;
    if ((int16_t)(x - 0x1C0) >= 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 16;
    if ((int16_t)(x - 0x80) < 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12;
    uint16_t cy = (uint16_t)((int8_t)rd8((uint16_t)(a + 0x28)) + (int8_t)rd8((uint16_t)(a + 0x29)) + y);
    uint16_t cx = (uint16_t)((int8_t)rd8((uint16_t)(a + 0x2A)) + (int8_t)rd8((uint16_t)(a + 0x2B)) + x);
    uint16_t d = (uint16_t)(0x1A - ((rd16(v_gameFrames) & 7) << 1));
    uint16_t y1 = (uint16_t)(cy + d - 8), y0 = (uint16_t)(cy - d - 8);
    uint16_t x1 = (uint16_t)(cx + d - 8), x0 = (uint16_t)(cx - d - 8);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | x1;
    uint16_t at = 0xA100;
    static const uint16_t tiles[4] = { 0xC6FC, 0xDEFC, 0xCEFC, 0xD6FC };
    const uint16_t ys[4] = { y0, y1, y0, y1 }, xs[4] = { x0, x1, x1, x0 };
    for (int k = 0; k < 4; k++, at = (uint16_t)(at + 8)) {
        wr16(at, ys[k]);
        wr16((uint16_t)(at + 2), 0x500);
        wr16((uint16_t)(at + 4), tiles[k]);
        wr16((uint16_t)(at + 6), xs[k]);
    }
    wr16(at, 0xFFFF);
    cpu_charge_insn(c + 104 + 88 + 12 * 8 + 5 * 12 + 8 + 12);   /* the box, the 17 words, the jmp */
    DrawSpriteList(0xFFFFA100u);
}

/* loc_19298. With no shot out (the first 8 slots free), the first part of v_partList that
 * takes a homing shot (bit 7 of +$23) marked, else v_markTimer $80. */
static void mark_a_part(uint32_t c)
{
    wr16(v_markTimer, 0);
    c += 16 + 4 + 8 + 4;
    uint16_t a = SHOTS;
    for (int n = 7; n >= 0; n--, a = (uint16_t)(a + 0x60)) {
        c += 8;
        if (rd16(a)) { cpu_charge_insn(c + 10 + 16 + 16); wr16(v_markTimer, 0x80); return; }
        c += 8 + 8 + (n ? 10 : 14);
    }
    int16_t n = (int16_t)rd16(v_partCount);
    c += 12;
    if (n < 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 8 + 8;
    uint16_t list = 0x8E80;
    for (; n >= 0; n--, list = (uint16_t)(list + 2)) {
        a = rd16(list);
        c += 8 + 16;
        if (bit8((uint16_t)(a + 0x23), 7)) { mark_target(a, c + 10); return; }
        c += 8 + (n ? 10 : 14);
    }
    cpu_charge_insn(c + 16 + 16);
    wr16(v_markTimer, 0x80);
}

/* loc_19292. The mark once v_markTimer runs out. */
static void mark_when_due(void)
{
    wr16(v_markTimer, (uint16_t)(rd16(v_markTimer) - 1));
    if ((int16_t)rd16(v_markTimer) < 0) mark_a_part(0);
}

/* the four slots $C2C0, $C380, $C440, $C500 that are free hold a type $A0 ($8080) with +$48 */
static uint32_t hold_slots(uint16_t value)
{
    uint32_t c = 8 + 4;                                   /* (the 68000's times, returned to the caller) */
    uint16_t a = 0xC2C0;
    for (int n = 3; n >= 0; n--, a = (uint16_t)(a + 0xC0)) {
        c += 8 + 8 + (n ? 10 : 14);
        if (rd16(a)) { c += 10; continue; }
        c += 8 + 12 + 16 + 16;
        wr16(a, 0xA0);
        wr16((uint16_t)(a + 2), 0x8080);
        wr16((uint16_t)(a + 0x48), value);
    }
    return c;
}

/* $017C56. The Buster (state 2), the homing level ($E, less 2 under $708, $3E8, $320 of the
 * gauge) in v_homingTable's high word, the mark. */
void WeaponBuster(uint16_t slot)
{
    /* charged by instruction (moveq, move.w d16(a1) 12, cmpi.w # 8, bpl.s, subq.w, move.w
     * d0,abs.w 12, bra.w 10, loc_19292's subq.w #,abs.w 16, bpl.s, rts) */
    uint16_t g = rd16((uint16_t)(slot + 0x10)), level = 0xE;
    uint32_t c = 4 + 12 + 8;
    if ((int16_t)(g - 0x708) < 0) {
        level -= 2;
        c += 8 + 4 + 8;
        if ((int16_t)(g - 0x3E8) < 0) {
            level -= 2;
            c += 8 + 4 + 8;
            if ((int16_t)(g - 0x320) < 0) { level -= 2; c += 8 + 4; } else c += 10;
        } else c += 10;
    } else c += 10;
    wr16(v_homingTable, level);
    c += 12 + 10 + 16;
    wr16(v_markTimer, (uint16_t)(rd16(v_markTimer) - 1));
    if ((int16_t)rd16(v_markTimer) < 0) mark_a_part(c + 8);
    else cpu_charge_insn(c + 10 + 16);
}

/* $017C7C. The Lancer (state 4), the four slots held ($22C), the level 0, or 1 with the gauge
 * at $320 or more, the mark. */
void WeaponLancer(uint16_t slot)
{
    (void)hold_slots(0x22C);
    wr16(v_homingTable, 0);
    if ((int16_t)(rd16((uint16_t)(slot + 0x10)) - 0x320) >= 0) wr16(v_homingTable, 1);
    mark_when_due();
}

/* $017CB4. The Flame (state 6), the drift (v_driftY, v_driftX) a random direction scaled by the
 * gauge (2, 3 at $3E8, 4 at $708, in the second quarter of each $80 frames 3 or 4 at random),
 * x plus twice v_scriptEndSpeed, the speeds table by the gauge (WEAPON_DATA's, 8 steps of
 * $FA, $19812 past $7D0, never ran). */
void WeaponFlame(uint16_t slot)
{
    uint16_t f = rd16(v_gameFrames), shift;
    if (!(f & 0x80) && (int16_t)((f & 0x7F) - 0x40) >= 0) {
        shift = (uint16_t)((rd16(v_random) & 1) + 3);
    } else {
        uint16_t g = rd16((uint16_t)(slot + 0x10));
        shift = 2;
        if ((int16_t)(g - 0x3E8) >= 0) {
            shift = 3;
            if ((int16_t)(g - 0x708) >= 0) shift = 4;
        }
    }
    uint16_t a = rd16(v_random) & 0x1FE;
    uint32_t vy = (uint32_t)(int16_t)rom16(0x01B514u - 0x80 + a) << shift;
    uint32_t vx = (uint32_t)(int16_t)rom16(0x01B514u + a) << shift;
    wr32(v_driftY, vy);
    vx += rd32(v_scriptEndSpeed) << 1;
    wr32(v_driftX, vx);
    reg_d2 = vx;
    uint16_t g = rd16((uint16_t)(slot + 0x10));
    if ((int16_t)(g - 0x7D0) >= 0) {
        wr32(v_homingTable, 0x019812);
        return;
    }
    int16_t n = (int16_t)(g - 8);
    if (n < 0) n = 0;
    uint16_t i = (uint16_t)(((n / 0xFA) << 2) & 0x1C);
    wr32(v_homingTable, rom32(WEAPON_DATA + i));
}

/* $017D46. The Ranger (state 8), v_homingShift 1 with the gauge empty, the speeds table by the
 * gauge (8 steps of $7D, the last from $3E8), the four slots held ($6C), the target, the first
 * part that takes a homing shot (marked at once while fire is held, else when due), or, with
 * no parts, the target with the least +$24. */
void WeaponRanger(uint16_t slot)
{
    /* charged by instruction (the 68000's times, divs as the oracle counts it, DrawSpriteList's
     * time its own), the median was 692 */
    uint32_t c = 16 + 4 + 12;
    wr16(v_homingShift, 0);
    uint16_t g = rd16((uint16_t)(slot + 0x10)), i;
    if (!g) { c += 8 + 16; wr16(v_homingShift, 1); } else c += 10;
    c += 8;
    if ((int16_t)(g - 0x3E8) >= 0) {
        c += 8 + 4 + 10;
        i = 0x1C;
    } else {
        int16_t n = (int16_t)(g - 8);
        c += 10 + 4;
        if (n < 0) { n = 0; c += 8 + 4; } else c += 10;
        c += divs_cycles(n, 0x7D, 4) + 10 + 8;
        i = (uint16_t)(((n / 0x7D) << 2) & 0x1C);
    }
    c += 30;
    wr32(v_homingTable, rom32(WEAPON_DATA - 0xC + i));
    c += hold_slots(0x6C);
    c += 16 + 12;
    wr16(v_homingTarget, 0);
    int16_t n = (int16_t)rd16(v_partCount);
    if (n >= 0) {
        c += 8 + 8;
        uint16_t list = 0x8E80;
        for (; n >= 0; n--, list = (uint16_t)(list + 2)) {
            uint16_t a = rd16(list);
            c += 8 + 16;
            if (!bit8((uint16_t)(a + 0x23), 7)) { c += 8 + (n ? 10 : 14); continue; }
            c += 10 + 12 + 16;
            wr16(v_homingTarget, a);
            if (!bit8(v_padHeld, 4)) mark_a_part(c + 10);
            else mark_target(a, c + 12 + 4 + 10);
            return;
        }
        cpu_charge_insn(c + 16);                          /* (no part marked, never ran, from the listing) */
        return;
    }
    c += 10 + 12;
    n = (int16_t)rd16(v_targetCount);
    if (n < 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 8 + 8 + 8 + 12;
    uint16_t list = 0x8E00, best = rd16(list);
    list = (uint16_t)(list + 2);
    uint16_t least = rd16((uint16_t)(best + 0x24));
    for (; n > 0; n--, list = (uint16_t)(list + 2)) {
        uint16_t a = rd16(list);
        c += 10 + 8 + 12;
        int16_t d = (int16_t)(least - rd16((uint16_t)(a + 0x24)));
        if (d == 0) { c += 10; continue; }
        if (d < 0) { c += 8 + 10; continue; }
        c += 8 + 8 + 4 + 12 + 10;
        best = a;
        least = rd16((uint16_t)(best + 0x24));
    }
    wr16(v_homingTarget, best);
    cpu_charge_insn(c + 14 + 12 + 16);
}

/* $017DFA. The Sword (state $A), the speeds table by the gauge (8 steps of $80, $19772 from
 * $3E8), the colour $6C of both palettes cycling through $17E3E every 2 frames. */
void WeaponSword(uint16_t slot)
{
    uint16_t g = rd16((uint16_t)(slot + 0x10));
    if ((int16_t)(g - 0x3E8) >= 0) {
        wr32(v_homingTable, 0x019772);
    } else {
        int16_t n = (int16_t)(g - 8);
        if (n < 0) n = 0;
        uint16_t i = (uint16_t)(((n / 0x80) << 2) & 0x1C);
        wr32(v_homingTable, rom32(WEAPON_DATA - 8 + i));
    }
    uint16_t c = rom16(0x017E3Eu + ((rd16(v_gameFrames) << 1) & 6));
    wr16((uint16_t)(v_palette + 0x6C), c);
    wr16((uint16_t)(v_palette + 0xEC), c);
}

/* loc_1344A. The Force's art DMA queued at $8474 (as QueueWeaponArt's), the source `src`
 * (bytes), the command `cmd`, v_weaponArtDma 1. */
static void queue_force_art(uint32_t src, uint32_t cmd)
{
    wr16(v_weaponArtDma, 1);
    uint16_t at = 0x8488;
    at -= 2; wr16(at, 0x82);
    at -= 2; wr16(at, 0x7400);
    src >>= 1;
    wr32(v_scratch, src);
    uint8_t mid = rd8(v_scratch + 2), top = rd8(v_scratch + 1);
    reg_d2 = (reg_d2 & ~0xFFu) | mid;
    at -= 2; wr16(at, (uint16_t)(0x9500 | (uint8_t)src));
    at -= 2; wr16(at, (uint16_t)(0x9600 | mid));
    at -= 2; wr16(at, (uint16_t)(0x9700 | (top & 0x7F)));
    at -= 2; wr16(at, 0x8F02);
    at -= 4; wr32(at, cmd);
}

/* $017E46. The Force (state $C), while its art list (v_homingArtList) is set, v_homingTarget
 * counts its 16 frames by 2, each frame the colour $6C of both palettes from $17E98 (the
 * held mode's half $20 on), the frame's tile word into v_homingArtTile and its art DMAed. */
void WeaponForce(uint16_t slot)
{
    (void)slot;
    if (!rd32(v_homingArtList)) return;
    uint16_t i = rd16(v_homingTarget);
    if ((int16_t)(i - 0x20) >= 0) return;
    wr16(v_homingTarget, (uint16_t)(rd16(v_homingTarget) + 2));
    i &= 0x1E;
    if (rd16(v_shotMode)) i = (uint16_t)(i + 0x20);
    wr16((uint16_t)(v_palette + 0x6C), rom16(0x017E98u + i));
    wr16((uint16_t)(v_palette + 0xEC), rom16(0x017E98u + i));
    i = (uint16_t)((i >> 1) & 0xE);
    uint32_t list = rd32(v_homingArtList);
    wr16(v_homingArtTile, bus_rd16(list + 0x20 + i));
    queue_force_art(bus_rd32(list + 2 * i), 0x94009340u);
}
