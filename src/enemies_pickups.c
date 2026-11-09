/* Mines and bombs, the pickups (health, the most health up, a weapon) and the explosions, the
 * object types $48, $2B4, $84, $1D0, $104, $108, $20, $32C, $330, $24C, $194, $1A0 and $1A4, and
 * the spawns the other objects call. Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE_TABLE  0x01B514u   /* words, $200 bytes a turn, x's from +0, y's from -$80 */
#define BOB_OFFSETS 0x02B778u   /* bytes, -1, 0, 1, 0 (the same at $2B808) */
#define BOB_OFFSETS2 0x02B808u
#define WEAPON_ARTS 0x0178E6u   /* the weapon items' art, a long per weapon (times 4) */
#define BLINK_FLIPS 0x01C972u   /* a word per 2 frames, the flip bits a pickup takes */

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0), the routine a word offset from its entry
 * gives */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* the bob, the object's y its +$48 plus -1, 0, 1, 0 by the frame */
static void bob(uint16_t obj, uint32_t offsets)
{
    uint16_t i = (uint16_t)((int16_t)rd16(v_gameFrames) >> 2) & 3;
    wr16(O(obj, 0x14), (uint16_t)((int8_t)rom8(offsets + i) + rd16(O(obj, 0x48))));
}

/* $02B6D4. Type $48, a mine, set up its first frame (+$5F bit 1 flipped, bit 0 bobbing). The
 * player within $10 sets it off, an explosion of $9C (sub_2A32A), one time in eight a big
 * health pickup in a free slot. */
void MineBob(uint16_t obj)
{
    if (!rd16(O(obj, 4))) {
        wr16(O(obj, 0x48), rd16(O(obj, 0x14)));
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 2), 0xE300);
        wr32(O(obj, 8), 0xE975C);
        uint16_t attr = 0xC80;
        if (bit8(O(obj, 0x5F), 1)) attr |= 0x1000;
        wr16(O(obj, 0xE), attr);
        wr8(O(obj, 0x20), 0x10);
    }
    if (bit8(O(obj, 0x5F), 0)) bob(obj, BOB_OFFSETS);
    uint16_t dx, dy;
    uint32_t one;
    if ((int16_t)(PlayerDistance(obj, &dx, &dy, &one) - 0x10) >= 0) return;
    if (!(rd16(v_random) & 7)) {
        uint16_t slot, type;
        if (FreeSlot28(&slot, &type)) {
            DropHealthBig(slot);
            wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
            wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        }
    }
    wr16(O(obj, 0x26), 0x9C);
    BigExplosionStill(obj);
    if (bit8(O(obj, 0x5F), 0)) wr32(O(obj, 0x1C), 0);
}

/* $02B77C. Type $2B4, a hovering mine, bobbing. A shot knocks it away (MineKnocked) or, the
 * shot spent, sets it off, so does the player within $C (an explosion of $64, sub_2A2A2). */
void MineHover(uint16_t obj)
{
    if (!rd16(O(obj, 4))) {
        wr16(O(obj, 0x48), rd16(O(obj, 0x14)));
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 2), 0x8F00);
        wr8(O(obj, 0x21), 0x40);
        wr32(O(obj, 0x2C), 0xFC04FC04);
        wr16(O(obj, 0xE), 0xC4C8);
        wr16(O(obj, 8), 0x500);
        wr16(O(obj, 0xA), 0xF8F8);
        wr8(O(obj, 0x20), 0x10);
    }
    bob(obj, BOB_OFFSETS2);
    if (bit8(O(obj, 0x22), 7)) {
        if (bit8(O(obj, 0x22), 4)) { MineKnocked(obj); return; }
    } else {
        uint16_t dx, dy;
        uint32_t one;
        if ((int16_t)(PlayerDistance(obj, &dx, &dy, &one) - 0xC) >= 0) return;
    }
    wr16(O(obj, 0x26), 0x64);
    BigExplosionSelf(obj);
    wr32(O(obj, 0x1C), 0);
}

/* $02B80C. A thrown mine (type $84) in a free slot at the object's place plus (dx, dy), thrown
 * away from the player ($8000 to $20000 across, by the random number) and up. */
void SpawnMineThrown(uint16_t obj, uint16_t dx, uint16_t dy)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(O(slot, 0x10), (uint16_t)(dx + rd16(O(obj, 0x10))));
    wr16(O(slot, 0x14), (uint16_t)(dy + rd16(O(obj, 0x14))));
    wr16(slot, 0x84);
    wr16(O(slot, 2), 0x8F00);
    wr16(O(slot, 0xE), 0xC4C8);
    wr16(O(slot, 8), 0x500);
    wr16(O(slot, 0xA), 0xF8F8);
    wr8(O(slot, 0x20), 0x20);
    wr16(O(slot, 0x26), 0x64);
    wr8(O(slot, 0x21), 0x40);
    wr32(O(slot, 0x2C), 0xFC04FC04);
    uint16_t pdx, pdy;
    uint32_t one;
    PlayerDistance(obj, &pdx, &pdy, &one);
    uint32_t speed = (uint32_t)(uint16_t)((rd8(v_random) & 7) - 8) << 16;
    speed = (uint32_t)((int32_t)speed >> 1);
    if ((int16_t)pdx >= 0) speed = 0 - speed;
    wr32(O(slot, 0x18), speed);
    wr16(O(slot, 0x1C), 0xFFFA);
    wr16(O(slot, 0x1E), rd16(v_random));
}

/* $02B88A. Type $84, falls ($3000 a frame). Knocked by a shot (MineKnocked), or bouncing off
 * the ground (not off a kind 2 tile while it rises) or a spent shot, half its speed across,
 * up $14000, and gone into a puff (sub_2A79C). */
void MineThrown(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3000);
    if (bit8(O(obj, 0x22), 7)) {
        if (bit8(O(obj, 0x22), 4)) { MineKnocked(obj); return; }
    } else {
        uint16_t x, y, word;
        uint16_t kind = TileUnder(obj, &x, &y, &word);
        if (!kind) return;
        if (kind == 2 && (int32_t)rd32(O(obj, 0x1C)) < 0) return;
    }
    wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
    wr32(O(obj, 0x1C), 0xFFFEC000);
    wr32(O(obj, 8), 0xE953C);
    Spark88Self(obj);
}

/* $02B8E0. A falling bomb (type $1D0) in a free slot at the object's place plus (dx, dy), its
 * speed across `speed`, up $6000. */
void SpawnBombFalling(uint16_t obj, uint16_t dx, uint16_t dy, uint32_t speed)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(O(slot, 0x10), (uint16_t)(dx + rd16(O(obj, 0x10))));
    wr16(O(slot, 0x14), (uint16_t)(dy + rd16(O(obj, 0x14))));
    wr16(slot, 0x1D0);
    wr16(O(slot, 2), 0xEF00);
    wr16(O(slot, 0xE), 0xC80);
    wr32(O(slot, 8), 0xE975C);
    wr8(O(slot, 0x20), 0x3C);
    wr16(O(slot, 0x26), 0x18);
    wr8(O(slot, 0x21), 0x40);
    wr8(O(slot, 0x23), 0x80);
    wr32(O(slot, 0x2C), 0xFC04FC04);
    wr32(O(slot, 0x18), speed);
    wr32(O(slot, 0x1C), 0xFFFFA000);
}

/* $02B93E. Type $1D0, every fourth frame a spark near it (sub_2A7A6, $E9638), falling ($3800 a
 * frame) until a shot or the ground stops it, then still, up $10000, gone into a puff. */
void BombFalling(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + 1));
    if (!(rd16(O(obj, 0x48)) & 3)) {
        uint16_t slot, type;
        if (FreeSlot28(&slot, &type)) {
            wr32(O(slot, 8), 0xE9638);
            wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
            wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
            /* d0's high byte is the free slot's type (0), then the x offset's */
            uint16_t d = (uint16_t)((rd8(v_random) & 7) - 4);
            wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + d));
            d = (uint16_t)(((d & 0xFF00) | (rd8(v_random + 1) & 7)) - 4);
            wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) + d));
            wr16(O(slot, 0x48), 7);
            Spark188(slot);
        }
    }
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3800);
    if (!bit8(O(obj, 0x22), 7)) {
        uint16_t x, y, word;
        if (!TileUnder(obj, &x, &y, &word)) return;
    }
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0xFFFF0000);
    wr32(O(obj, 8), 0xE95DC);
    Spark88Self(obj);
}

/* $02B9C4. Type $104, while v_spawnDelay is negative, a mine (type $108) dropped in the slots
 * from $DB20 every so many frames ($40, $28 or $10 by the difficulty, plus up to $3F), else
 * gone. */
void MineDropper(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) {
        set8(O(obj, 2), 4);
        return;
    }
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 0x48), (uint16_t)((rd16(v_random) & 0x3F) + rom16(0x02BA58u + (uint32_t)(int32_t)(int16_t)rd16(v_difficulty))));
    uint16_t slot, type;
    if (!FreeSlotDB20(&slot, &type)) return;
    wr16(slot, 0x108);
    wr16(O(slot, 2), 0x8F80);
    wr16(O(slot, 0xE), 0xC4C8);
    wr16(O(slot, 8), 0x500);
    wr16(O(slot, 0xA), 0xF8F8);
    wr8(O(slot, 0x20), 0x10);
    wr8(O(slot, 0x21), 0x40);
    wr32(O(slot, 0x28), 0xFC04FC04);
    wr16(O(slot, 0x26), 0x64);
    wr32(O(slot, 0x18), 0xFFFF6000);
    wr16(O(slot, 0x1C), 3);
    wr16(O(slot, 0x14), 0xA0);
    wr16(O(slot, 0x10), (uint16_t)((rd8(v_random) & 0x7F) + 0x120));
}

/* $02BA5E. Type $108, gone into a puff once v_spawnDelay is not negative, on the ground it
 * explodes ($62, sub_2A2A2), a shot knocks it away, or a spent one puffs it. */
void MineDropped(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) goto puff;
    uint16_t x, y, word;
    if (TileUnder(obj, &x, &y, &word)) {
        wr32(O(obj, 0x18), 0);
        wr32(O(obj, 0x1C), 0xFFFF0000);
        wr16(O(obj, 0x26), 0x62);
        BigExplosionSelf(obj);
        return;
    }
    if (!bit8(O(obj, 0x22), 7)) return;
    if (bit8(O(obj, 0x22), 4)) { MineKnocked(obj); return; }
puff:
    wr32(O(obj, 8), 0xE9584);
    wr32(O(obj, 0x1C), 0xFFFF0000);
    Spark88Self(obj);
}

/* loc_30ABA. Knocked by the player's shot, type $3A4, state $A, $80 frames, up $20000, away
 * $60000 the way the player faces (right when bit 3 of the pad is held or the player is flipped,
 * else left). */
void MineKnocked(uint16_t obj)
{
    wr8(O(obj, 0x22), 0);
    wr16(obj, 0x3A4);
    wr16(O(obj, 0x46), 0x80);
    wr16(O(obj, 4), 0xA);
    wr8(O(obj, 0x21), 1);
    DamageByDifficulty(obj);
    wr32(O(obj, 0x1C), 0xFFFE0000);
    if (!bit8(v_padHeld, 3) && !(rd16(O(PLAYER_OBJ, 0xE)) & 0x800)) {
        wr32(O(obj, 0x18), 0xFFFA0000);
        return;
    }
    wr32(O(obj, 0x18), 0x60000);
}

/* $030B0E. The object's hurt (+$26), $64, or $C8 on the easiest setting. */
void DamageByDifficulty(uint16_t obj)
{
    if (rd16(v_difficulty)) {
        wr16(O(obj, 0x26), 0x64);
        return;
    }
    wr16(O(obj, 0x26), 0xC8);
}

/* $02BAB4. The most health up's set up. */
void HealthUpInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 2), 0xE700);
    wr32(O(obj, 8), 0xE97B8);
    wr16(O(obj, 0xC), 0);
    wr16(O(obj, 0xE), 0x480);
    wr8(O(obj, 0x20), 0);
    wr8(O(obj, 0x21), 0xC0);
    wr8(O(obj, 0x23), 0x30);
    wr32(O(obj, 0x2C), 0xF808F808);
    wr32(O(obj, 0x28), 0xFC04FC04);
}

/* $02BB4C. Type $20, the most health up. Touched (not by a spent shot), sound $A7, the most
 * health $20 more (up to $400) and the health filled, unless it is out, then type $32C. Else
 * drawn at the shots' priority. */
void HealthUp(uint16_t obj)
{
    if (!rd16(O(obj, 4))) HealthUpInit(obj);
    int hit = bit8(O(obj, 0x22), 7);
    clr8(O(obj, 0x22), 7);
    if (hit) {
        int spent = bit8(O(obj, 0x22), 4);
        clr8(O(obj, 0x22), 4);
        if (!spent) {
            QueueSoundUnless2(0xA7);
            if ((int16_t)rd16(v_health) > 0) {
                wr16(v_healthMax, (uint16_t)(rd16(v_healthMax) + 0x20));
                if ((int16_t)(rd16(v_healthMax) - 0x400) >= 0) wr16(v_healthMax, 0x400);
                wr16(v_health, rd16(v_healthMax));
            }
            wr16(obj, 0x32C);
            wr8(O(obj, 0x21), 0);
            return;
        }
    }
    clr8(O(obj, 0xE), 7);
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | rd16(v_shotPriority));
}

/* $02BB5A. Type $32C, $30 frames frozen, gone, sound $1B. */
void FreezeSound1B(uint16_t obj)
{
    wr16(v_freeze, 0x30);
    set8(O(obj, 2), 4);
    QueueSoundUnless2(0x1B);
}

/* $02BB70. Type $330, the same with sound $1C. */
void FreezeSound1C(uint16_t obj)
{
    wr16(v_freeze, 0x30);
    set8(O(obj, 2), 4);
    QueueSoundUnless2(0x1C);
}

/* $02BB86. The weapon item's set up, +$48 the frame count, +$4C -1. */
void WeaponItemInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 2), 0xC700);
    wr16(O(obj, 0xE), rd16(v_shotPriority));
    wr8(O(obj, 0x21), 0xC0);
    wr8(O(obj, 0x23), 0x30);
    wr32(O(obj, 0x2C), 0xF808F808);
    wr32(O(obj, 0x28), 0xFC04FC04);
    wr16(O(obj, 0x48), rd16(v_gameFrames));
    wr16(O(obj, 0x4C), 0xFFFF);
}

/* $02BCEE. Type $24C, the weapon item, its weapon going round with +$48 (every $40 counts, 6
 * weapons). A spent shot ($22 bit 3) turns it to the weapon in use for $18 frames (blinking).
 * Touched, sound $A7, no weapon in use, gone, else the slot takes its weapon (the weapon's
 * state, art and icon, the shots cleared), or the same weapon gets $FA more ammunition (up to
 * $7D0, filled), then type $330. */
void WeaponItem(uint16_t obj)
{
    if (!rd16(O(obj, 4))) WeaponItemInit(obj);
    wr8(O(obj, 0x20), 0x7C);
    if (!bit8(v_gameFrames + 1, 0)) wr8(O(obj, 0x20), 0);
    if ((int16_t)rd16(O(obj, 0x4C)) < 0) {
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + 1));
    } else {
        wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) - 1));
        if (!bit8(O(obj, 0x4D), 0) && !(bit8(O(obj, 0x22), 7) && !bit8(O(obj, 0x22), 4))) {
            wr32(O(obj, 8), 0xE9952);
            goto spent;
        }
    }
    uint16_t i = (uint16_t)((int16_t)rd16(O(obj, 0x48)) >> 4) & 0x1C;
    if ((int16_t)(i - 0x18) >= 0) {
        i = 0;
        wr16(O(obj, 0x48), i);
    }
    wr32(O(obj, 8), rom32(WEAPON_ARTS + i));
spent:;
    uint16_t slot;
    int shot = bit8(O(obj, 0x22), 3);
    clr8(O(obj, 0x22), 3);
    if (shot && !bit8(O(obj, 0x22), 4) && WeaponInUse(&slot)) {
        wr16(O(obj, 0x48), (uint16_t)(rd16(slot) << 5));
        wr16(O(obj, 0x4C), 0x18);
    }
    int hit = bit8(O(obj, 0x22), 7);
    clr8(O(obj, 0x22), 7);
    if (hit) {
        int gone = bit8(O(obj, 0x22), 4);
        clr8(O(obj, 0x22), 4);
        if (!gone) {
            QueueSoundUnless2(0xA7);
            if (!WeaponInUse(&slot)) {
                set8(O(obj, 2), 4);
                return;
            }
            uint16_t w = (uint16_t)((int16_t)rd16(O(obj, 0x48)) >> 5) & 0xE;
            if ((int16_t)(w - 0xC) >= 0) w = 0;
            if (rd16(slot) != w) {
                wr16(slot, w);
                wr16(O(slot, 8), 0);
                w = (uint16_t)(w + 2);
                wr16(v_weaponState, w);
                wr16(v_weaponArtDma, (uint16_t)(w << 1));
                WeaponClear();
                ClearShots16();
                DrawWeaponIcon();
            } else {
                wr16(O(slot, 0x18), (uint16_t)(rd16(O(slot, 0x18)) + 0xFA));
                if ((int16_t)(rd16(O(slot, 0x18)) - 0x7D0) >= 0) wr16(O(slot, 0x18), 0x7D0);
            }
            wr16(O(slot, 0x10), rd16(O(slot, 0x18)));
            wr16(obj, 0x330);
            wr8(O(obj, 0x21), 0);
        }
    }
    wr8(O(obj, 0x22), 0);
}

/* the health pickup (type $194) in the slot, the small (0, $1E health, sound $46) or the big
 * (1, $64, sound $47), with 6 or more solid hostiles about, type $10 and gone instead */
static void health_pickup(uint16_t slot, uint16_t big)
{
    if ((int16_t)(rd16(v_solidHostiles) - 6) >= 0) {
        wr16(slot, 0x10);
        set8(O(slot, 2), 4);
        return;
    }
    wr16(slot, 0x194);
    wr16(O(slot, 2), 0xE140);
    wr16(O(slot, 0xE), (uint16_t)(0x480 | rd16(v_shotPriority)));
    wr16(O(slot, 0xC), 0);
    wr8(O(slot, 0x20), 0);
    wr8(O(slot, 0x21), 0x40);
    wr8(O(slot, 0x22), 0);
    wr8(O(slot, 0x23), 0x20);
    wr32(O(slot, 0x2C), 0xFA06FA06);
    wr8(O(slot, 0x4C), rom8(0x02BDA2u + big));
    wr16(O(slot, 0x48), rom16(0x02BDA4u + 2 * big));
    wr32(O(slot, 8), rom32(0x02BDA8u + 4 * big));
    wr16(O(slot, 0x4A), 0xA0);
}

/* $02BCFE. The object becomes a small health pickup. */
void DropHealthHere(uint16_t obj)
{
    DropHealthSmall(obj);
}

/* $02BD00. A small health pickup in the slot. */
void DropHealthSmall(uint16_t slot)
{
    health_pickup(slot, 0);
}

/* $02BD10. A big one. */
void DropHealthBig(uint16_t slot)
{
    health_pickup(slot, 1);
}

/* $02BD18. A big one (DropHealthMaybe's other way in). */
void DropHealthBigAt(uint16_t slot)
{
    health_pickup(slot, 1);
}

/* $02BD1E. The object becomes a health pickup, DropHealthMaybe. */
void DropHealthMaybeHere(uint16_t obj, uint16_t mask)
{
    DropHealthMaybe(obj, mask);
}

/* $02BD20. A health pickup in the slot, big when the random number and the mask have no bit in
 * common, else small. */
void DropHealthMaybe(uint16_t slot, uint16_t mask)
{
    if (!(rd16(v_random) & mask)) {
        DropHealthBigAt(slot);
        return;
    }
    health_pickup(slot, 0);
}

/* $02BDB0. Type $194, a health pickup, blinking its last $20 of $A0 frames, carried with the
 * scroll (v_scriptEndSpeed, $830A). Touched (not by a spent shot), its sound, 500 points, its
 * health (+$48) added up to the most (not when the health is out) and shown, gone. */
void HealthPickup(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the callees' time theirs), the median was 270 */
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) < 0) { cpu_charge_insn(16 + 10 + 20 + 16); goto gone; }
    uint32_t c = 16 + 8 + 16;
    if ((int16_t)(rd16(O(obj, 0x4A)) - 0x20) < 0) {
        set8(O(obj, 2), 7);
        c += 8 + 20 + 16;
        if (!bit8(v_gameFrames + 1, 0)) { clr8(O(obj, 2), 7); c += 8 + 20; }
        else c += 10;
    } else c += 10;
    int hit = bit8(O(obj, 0x22), 7);
    clr8(O(obj, 0x22), 7);
    c += 20;
    if (hit) {
        int spent = bit8(O(obj, 0x22), 4);
        clr8(O(obj, 0x22), 4);
        c += 8 + 20;
        if (!spent) {
            cpu_charge_insn(c + 8 + 12 + 20);
            QueueSoundUnless2(rd8(O(obj, 0x4C)));
            cpu_charge_insn(12 + 20);
            AddScore(0x500);
            c = 12;
            uint16_t h = rd16(v_health);
            if (!h) c += 10;
            else if ((int16_t)h < 0) c += 8 + 10;
            else {
                h = (uint16_t)(h + rd16(O(obj, 0x48)));
                c += 8 + 8 + 12 + 12;
                if ((int16_t)(h - rd16(v_healthMax)) >= 0) { h = rd16(v_healthMax); c += 8 + 12; }
                else c += 10;
            }
            cpu_charge_insn(c + 12 + 20 + 16 + 20 + 16);
            wr16(v_health, h);
            wr16(v_healthDelta, rd16(O(obj, 0x48)));
            wr16(v_healthDeltaTimer, 0x30);
            goto gone;
        }
    }
    cpu_charge_insn(c + 10 + 186);
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) & 0xE7FF);
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | rom16(BLINK_FLIPS + ((uint16_t)((int16_t)rd16(v_gameFrames) >> 1) & 6)));
    wr32(O(obj, 0x10), rd32(O(obj, 0x10)) + rd32(v_scriptEndSpeed));
    wr32(O(obj, 0x14), rd32(O(obj, 0x14)) + rd32(0x830A));
    return;
gone:
    set8(O(obj, 2), 4);
}

/* $02BE56. A ring of 8 puffs ($E953C). */
void ExplosionRing8(uint16_t obj, uint16_t speed, uint16_t angle)
{
    ExplosionRing(obj, 3, speed, angle, 0xE953C);
}

/* $02BE60. A ring of 2^shift puffs (sub_2A7BE, the art `art`) at the object's place, flying out
 * at the sine table's speeds times 2^speed from `angle`, evenly apart (an angle is taken only
 * when a slot was free). */
void ExplosionRing(uint16_t obj, uint16_t shift, uint16_t speed, uint16_t angle, uint32_t art)
{
    uint16_t n = (uint16_t)((1u << shift) - 1);
    uint16_t step = (uint16_t)(0x1FF >> shift) & 0x1FE;
    do {
        uint16_t slot, type;
        if (FreeSlot28(&slot, &type)) {
            angle &= 0x1FE;
            uint32_t vx = (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE + angle);
            uint32_t vy = (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE - 0x80 + angle);
            wr32(O(slot, 0x18), vx << speed);
            wr32(O(slot, 0x1C), vy << speed);
            wr32(O(slot, 0x10), rd32(O(obj, 0x10)));
            wr32(O(slot, 0x14), rd32(O(obj, 0x14)));
            wr32(O(slot, 8), art);
            Spark160(slot);
            angle = (uint16_t)(angle + step);
        }
    } while (n-- != 0);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | angle;
}

/* the explosion's common part, at the object's place, shown, harmless, the screens shaken */
static void explosion(uint16_t obj, uint16_t slot)
{
    wr32(O(slot, 0x10), rd32(O(obj, 0x10)));
    wr32(O(slot, 0x14), rd32(O(obj, 0x14)));
    wr16(O(slot, 2), 0xED40);
    wr16(O(slot, 0xE), 0x480);
    wr16(O(slot, 0xC), 0);
    wr16(O(slot, 0xE), rd16(O(slot, 0xE)) | rd16(v_shotPriority));
    wr8(O(slot, 0x21), 0);
    wr16(0xA010, 2);
    wr16(0xA014, 2);
}

/* $02BEBC. An explosion of type $1A0 (6 puffs, one of four ways by the random number), sound
 * $BB. */
void SpawnExplosionUp(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr32(O(slot, 8), 0xE953C);
    wr16(slot, 0x1A0);
    wr16(O(slot, 0x4A), 6);
    wr16(O(slot, 0x4C), rd8(v_random) & 3);
    QueueSoundUnless2(0xBB);
    explosion(obj, slot);
}

/* $02BEF0. An explosion of type $1A4 (8 puffs, one of four ways), sound $BC. */
void SpawnExplosionBurst(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(O(slot, 0x4A), 8);
    wr16(slot, 0x1A4);
    wr32(O(slot, 8), 0xE9560);
    wr16(O(slot, 0x4C), rd8(v_random) & 3);
    QueueSoundUnless2(0xBC);
    explosion(obj, slot);
}

/* $02BF58. Type $1A0, gone at the end of its animation or off the screen, else its puffs
 * (ExplosionUpTrail) and its way of moving by +$4C (the table at $2BF9E). */
void ExplosionUp(uint16_t obj)
{
    if (rd16(O(obj, 0xC)) >= 0x80 || rd16(O(obj, 0x10)) < 0x80 || rd16(O(obj, 0x10)) > 0x1C0
        || rd16(O(obj, 0x14)) < 0x80 || rd16(O(obj, 0x14)) > 0x160) {
        ObjectDone(obj);
        return;
    }
    ExplosionUpTrail(obj);
    jump_rel(0x02BF9Eu, (uint16_t)(rd16(O(obj, 0x4C)) * 2), obj);
}

/* $02BFA6. Way 0, up $40000, then slowing $4000 a frame (+$4E set). */
void ExplosionUpRise(uint16_t obj)
{
    if (!rd16(O(obj, 0x4E))) {
        wr32(O(obj, 0x1C), 0xFFFC0000);
        return;
    }
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x4000);
}

/* $02BFC0. Way 1, by +$4E (the table at $2BFCC). */
void ExplosionUpToPlayer(uint16_t obj)
{
    jump_rel(0x02BFCCu, rd16(O(obj, 0x4E)), obj);
}

/* $02BFD0. Across toward the player (the sine of the angle to it a quarter turn on, times 16),
 * up $20000. */
void ExplosionUpAim(uint16_t obj)
{
    uint32_t d1, a0;
    uint16_t angle = AngleToPlayer(obj, &d1, &a0);
    angle = (uint16_t)(angle + 0x100) & 0x1FE;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | angle;
    wr32(O(obj, 0x18), (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE + angle) << 4);
    wr32(O(obj, 0x1C), 0xFFFE0000);
    wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) + 2));
}

/* $02BFFE. Falling, $4000 a frame. */
void ExplosionUpFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
}

/* $02C008. Ways 2 and 3, by +$4E (the table at $2C014). */
void ExplosionUpZigzag(uint16_t obj)
{
    jump_rel(0x02C014u, rd16(O(obj, 0x4E)), obj);
}

/* $02C01A. A random angle to start from. */
void ExplosionUpZigzagStart(uint16_t obj)
{
    wr16(O(obj, 0x5E), rd16(v_random));
    wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) + 2));
    ExplosionUpZigzagTurn(obj);
}

/* $02C024. The speed of the angle +$5E (times 16) for 4 frames. */
void ExplosionUpZigzagTurn(uint16_t obj)
{
    wr16(O(obj, 0x5E), rd16(O(obj, 0x5E)) & 0x1FE);
    uint16_t angle = rd16(O(obj, 0x5E));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | angle;
    wr32(O(obj, 0x18), (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE + angle) << 4);
    wr32(O(obj, 0x1C), (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE - 0x80 + angle) << 4);
    wr16(O(obj, 0x5A), 4);
    wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) + 2));
}

/* $02C058. After the 4 frames, way 3 starts again from a random angle, way 2 turns $40 back. */
void ExplosionUpZigzagWait(uint16_t obj)
{
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if (rd16(O(obj, 0x5A))) return;
    if (rd16(O(obj, 0x4C)) == 3) {
        wr16(O(obj, 0x4E), 0);
        return;
    }
    wr16(O(obj, 0x5E), (uint16_t)(rd16(O(obj, 0x5E)) + 0xFFC0));
    wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 2));
}

/* $02C07A. The puffs it leaves, by +4 (the table at $2C086, the last ends the object). */
void ExplosionUpTrail(uint16_t obj)
{
    jump_rel(0x02C086u, rd16(O(obj, 4)), obj);
}

/* $02C08C. A puff ($E9560, sub_2A7BE) at its place, 4 frames to the next. */
void ExplosionUpPuff(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr32(O(slot, 8), 0xE9560);
    Spark160(slot);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(obj, 0x48), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C0BC. The wait, +$4A puffs in all. */
void ExplosionUpPuffWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C0D6. The object is done (freed after its routine). */
void ObjectDone(uint16_t obj)
{
    set8(O(obj, 2), 4);
}

/* $02C0DE. Type $1A4, gone at the end of its animation, else one of four ways by +$4C (the table
 * at $2C0F8). */
void ExplosionBurst(uint16_t obj)
{
    if (rd16(O(obj, 0xC)) >= 0x80) {
        ObjectDone(obj);
        return;
    }
    jump_rel(0x02C0F8u, (uint16_t)(rd16(O(obj, 0x4C)) * 2), obj);
}

/* $02C100. Way 0, puffs about it, by +4 (the table at $2C10C, the last ends the object). */
void ExplosionBurstScatter(uint16_t obj)
{
    jump_rel(0x02C10Cu, rd16(O(obj, 4)), obj);
}

/* $02C112. A puff ($E953C) up to $20 from its place either way, 2 frames to the next. */
void ExplosionBurstPuff(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr32(O(slot, 8), 0xE953C);
    Spark160(slot);
    uint16_t dx = (uint16_t)((rd8(v_random) & 0x3F) - 0x20);
    uint16_t dy = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x20);
    wr16(O(slot, 0x10), (uint16_t)(dx + rd16(O(obj, 0x10))));
    wr16(O(slot, 0x14), (uint16_t)(dy + rd16(O(obj, 0x14))));
    wr16(O(obj, 0x48), 2);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C15E. The wait, +$4A + 1 puffs in all. */
void ExplosionBurstPuffWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) >= 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C17A. Way 1, once, three rings of 2 from a random angle (speeds 2, 8, 32). */
void ExplosionBurstRings3(uint16_t obj)
{
    if (rd16(O(obj, 4))) return;
    wr16(O(obj, 0x58), rd16(v_random) & 0x1FE);
    ExplosionRing(obj, 1, 1, rd16(O(obj, 0x58)), 0xE953C);
    ExplosionRing(obj, 1, 3, rd16(O(obj, 0x58)), 0xE953C);
    ExplosionRing(obj, 1, 5, rd16(O(obj, 0x58)), 0xE953C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C1D6. Way 2, once, two rings of 4, the second turned $40. */
void ExplosionBurstRings2(uint16_t obj)
{
    if (rd16(O(obj, 4))) return;
    wr16(O(obj, 0x58), rd16(v_random) & 0x1FE);
    ExplosionRing(obj, 2, 3, rd16(O(obj, 0x58)), 0xE953C);
    ExplosionRing(obj, 2, 5, (uint16_t)(rd16(O(obj, 0x58)) + 0x40) & 0x1FE, 0xE953C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C224. Way 3, once, a ring of 8. */
void ExplosionBurstRing(uint16_t obj)
{
    if (rd16(O(obj, 4))) return;
    wr16(O(obj, 0x58), rd16(v_random) & 0x1FE);
    ExplosionRing(obj, 3, 4, rd16(O(obj, 0x58)), 0xE953C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}
