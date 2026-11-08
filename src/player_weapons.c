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
    if ((int8_t)rd8(v_paletteOff) < 0) return;
    WeaponState(obj);
    uint16_t skip = rd16(v_weaponSlot);
    if ((int16_t)(rd16(v_weaponState) - 0x12) >= 0) skip = 8;
    uint16_t s = v_weaponSlots;
    for (uint16_t i = 0; i < 8; i = (uint16_t)(i + 2), s = (uint16_t)(s + 2)) {
        if (i == skip) continue;
        uint16_t weapon = rd16(s);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | weapon;
        wr16((uint16_t)(s + 8), (uint16_t)(rd16((uint16_t)(s + 8)) - 1));
        if ((int16_t)rd16((uint16_t)(s + 8)) >= 0) continue;
        wr16((uint16_t)(s + 8), rom16(GAUGE_STEPS + (uint32_t)(int32_t)(int16_t)weapon));
        wr16((uint16_t)(s + 0x10), (uint16_t)(rd16((uint16_t)(s + 0x10)) + 2));
        uint16_t most = rd16((uint16_t)(s + 0x18));
        reg_d2 = (reg_d2 & 0xFFFF0000u) | most;
        if ((int16_t)(most - rd16((uint16_t)(s + 0x10))) < 0) wr16((uint16_t)(s + 0x10), most);
    }
}

/* $017952. The timers v_weaponTimer and v_weaponCooldown down (to -1), then the state's routine
 * (the table at $17984, states 0, $E and $10 lead to an rts). */
void WeaponState(uint16_t obj)
{
    if ((int16_t)rd16(v_weaponTimer) >= 0) wr16(v_weaponTimer, (uint16_t)(rd16(v_weaponTimer) - 1));
    if ((int16_t)rd16(v_weaponCooldown) >= 0) wr16(v_weaponCooldown, (uint16_t)(rd16(v_weaponCooldown) - 1));
    uint32_t at = 0x01799A + (uint32_t)(int32_t)(int16_t)rom16(WEAPON_STATES + rd16(v_weaponState));
    if (at == 0x017950) return;            /* loc_17950, rts */
    call_object(at, obj);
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
