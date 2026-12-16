/* The troopers, the bomb thrower (type $8C, its fall $1D8), the gunner (type $1E0), the soldier
 * that waits then turns (type $36C), and the soldier that flips over onto the ceiling when the
 * player jumps (type $28C, its fall $290). Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define FLIPPER_ARTS 0x02D004u   /* the flipping soldier's art, a long per pose (by +$5C, from 4) */

/* movea.w table(pc,d0.w),a0, adda.l #base,a0, jmp (a0) */
static void jump_from(uint32_t base, uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(base + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0) */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* the fall's frames, falling ($5C00 a frame) and blinking while +$48 counts down, then an
 * explosion and a health pickup in its place (big one time in 8) */
static void fall_blinking(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x5C00);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        SpawnExplosionUp(obj);
        DropHealthMaybeHere(obj, 7);
        return;
    }
    set8(O(obj, 2), 7);
    if (!bit8(O(obj, 0x49), 0)) clr8(O(obj, 2), 7);
}

/* loc_2CB86. Shot down, type $1D8, harmless, thrown up and back. */
void TrooperHit(uint16_t obj)
{
    wr16(obj, 0x1D8);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr32(O(obj, 8), 0xEA69C);
    wr16(O(obj, 0xC), 0);
    wr16(O(obj, 0x48), 0x10);
    wr32(O(obj, 0x1C), 0xFFFB2000);
    wr32(O(obj, 0x18), 0xFFFEA000);
    if (bit8(O(obj, 0xE), 3)) wr32(O(obj, 0x18), 0 - rd32(O(obj, 0x18)));
}

/* $02CBC6. Type $1D8, its fall. */
void TrooperFall(uint16_t obj)
{
    fall_blinking(obj);
}

/* ---- the bomb thrower (type $8C) ---- */

/* $02CBF8. Type $8C, shot to nothing, it falls (state $A), its state, its pose's art. */
void Bomber(uint16_t obj)
{
    if (rd16(O(obj, 4))) {
        wr16(O(obj, 6), 0);
        if ((int16_t)rd16(O(obj, 0x24)) < 0) BomberHit(obj);
    }
    BomberState(obj);
    TrooperArt(obj);
}

/* $02CC12. No new pose, the state (the table at $2CC26 from $2CC34). */
void BomberState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_from(0x02CC34u, 0x02CC26u, rd16(O(obj, 4)), obj);
}

static void bomber_stand(uint16_t obj);
static void bomber_run(uint16_t obj);
static void bomber_jump(uint16_t obj);
static void bomber_fall(uint16_t obj);
static void bomber_throw(uint16_t obj);

/* $02CC34. Set up, $1E of health. */
void BomberStart(uint16_t obj)
{
    wr16(O(obj, 0x24), 0x1E);
    TrooperInit(obj);
    bomber_stand(obj);
}

/* loc_2CC3E. Standing (state 2, pose 4) $61 frames, stopped. */
static void bomber_stand(uint16_t obj)
{
    wr16(O(obj, 4), 2);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 0x48), 0x60);
    wr32(O(obj, 0x18), 0);
    BomberStand(obj);
}

/* $02CC54. State 2, slowing, then facing the player, throwing within $60, else running. */
void BomberStand(uint16_t obj)
{
    TerrainSides(obj);
    TerrainDown(obj);
    if (!bit8(O(obj, 6), 0)) { bomber_fall(obj); return; }
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) { TrooperSlow(obj); return; }
    wr16(O(obj, 0x48), 0xFFFF);
    if ((int16_t)(FacePlayer(obj) - 0x60) < 0) { bomber_throw(obj); return; }
    if ((int16_t)rd16(O(obj, 0x48)) < 0) { bomber_run(obj); return; }
    TrooperSlow(obj);
}

/* loc_2CC90. To running (state 4, pose 8). */
static void bomber_run(uint16_t obj)
{
    wr16(O(obj, 4), 4);
    wr16(O(obj, 0x5C), 8);
    BomberRun(obj);
}

/* $02CC9C. State 4, running at the player, standing within $50, a wall either side, a jump. */
void BomberRun(uint16_t obj)
{
    TerrainSides(obj);
    TerrainDown(obj);
    if (!bit8(O(obj, 6), 0)) { bomber_fall(obj); return; }
    if ((int16_t)(FacePlayer(obj) - 0x50) < 0) { bomber_stand(obj); return; }
    if (bit8(O(obj, 7), 1) || bit8(O(obj, 7), 0)) { bomber_jump(obj); return; }
    TrooperRun(obj);
}

/* loc_2CCD6. A jump (state 8, pose $24), up $5C000. */
static void bomber_jump(uint16_t obj)
{
    wr16(O(obj, 4), 8);
    wr16(O(obj, 0x5C), 0x24);
    wr32(O(obj, 0x1C), 0xFFFA4000);
    TrooperRun(obj);
    BomberAir(obj);
}

/* $02CCEE. States 6 and 8, in the air, falling ($6000 a frame up to $7C000), landed, standing.
 * Falling and not landed, the terrain above is looked at too. */
void BomberAir(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 20 on entry, 90 on leaving,
     * cmpi.l #,d16 24, move.l #,d16 24, addi.l #,d16 32), the last TerrainUpRising and the
     * landing are run into (jmp abs.l 12, bne.w 10) */
    cpu_charge_insn(20);
    TerrainSidesTall(obj);
    uint32_t c = 24;
    if ((int32_t)(rd32(O(obj, 0x1C)) - 0x7C000) >= 0) {
        wr32(O(obj, 0x1C), 0x7C000);
        c += 8 + 24 + 10;
    } else {
        wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x6000);
        c += 10 + 32;
        if ((int32_t)rd32(O(obj, 0x1C)) < 0) {
            cpu_charge_insn(c + 10 + 12);
            TerrainUpRising(obj);
            return;
        }
        c += 8;
    }
    cpu_charge_insn(c + 20);
    TerrainDownFalling(obj);
    if (bit8(O(obj, 6), 0)) { cpu_charge_insn(16 + 10 + 16 + 16 + 16 + 24); bomber_stand(obj); return; }   /* (loc_2CC3E's moves, run into BomberStand) */
    cpu_charge_insn(16 + 12 + 12);
    TerrainUpRising(obj);
}

/* loc_2CD28. Off the ground (state 6, pose $28), half its speed across. */
static void bomber_fall(uint16_t obj)
{
    wr16(O(obj, 4), 6);
    wr16(O(obj, 0x5C), 0x28);
    wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
    BomberAir(obj);
}

/* loc_2CD42. Throwing (state $C, pose $10) for $37 frames. */
static void bomber_throw(uint16_t obj)
{
    wr16(O(obj, 4), 0xC);
    wr16(O(obj, 0x5C), 0x10);
    wr16(O(obj, 0x48), 0x36);
    BomberThrow(obj);
}

/* $02CD54. State $C, a bomb at $1E frames left (24 ahead, 6 up, $38000 the way it faces),
 * slowing, facing the player till $10 frames are left, then standing. */
void BomberThrow(uint16_t obj)
{
    TerrainSides(obj);
    TerrainDown(obj);
    if (!bit8(O(obj, 6), 0)) { bomber_fall(obj); return; }
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) { bomber_stand(obj); return; }
    if (rd16(O(obj, 0x48)) == 0x1E) {
        uint16_t dx = 24;
        uint32_t speed = 0x38000;
        if (bit8(O(obj, 0xE), 3)) {
            dx = (uint16_t)-24;
            speed = 0 - speed;
        }
        SpawnBombFalling(obj, dx, (uint16_t)-6, speed);
    }
    TrooperSlow(obj);
    if ((int16_t)(rd16(O(obj, 0x48)) - 0x10) >= 0) FacePlayer(obj);
}

/* $02CDA8. Shot down, state $A (pose $24), harmless, thrown up and back, its fall. */
void BomberHit(uint16_t obj)
{
    wr16(O(obj, 4), 0xA);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr16(O(obj, 0x5C), 0x24);
    wr16(O(obj, 0x48), 0x10);
    wr32(O(obj, 0x1C), 0xFFFB2000);
    wr32(O(obj, 0x18), 0xFFFEA000);
    if (bit8(O(obj, 0xE), 3)) wr32(O(obj, 0x18), 0 - rd32(O(obj, 0x18)));
    BomberFall(obj);
}

/* $02CDE2. State $A, its fall. */
void BomberFall(uint16_t obj)
{
    fall_blinking(obj);
}

/* ---- the gunner (type $1E0) ---- */

/* $02CE1C. Type $1E0, shot to nothing, it falls (TrooperHit), its state, its pose's art. */
void Gunner(uint16_t obj)
{
    if (rd16(O(obj, 4))) {
        wr16(O(obj, 6), 0);
        if ((int16_t)rd16(O(obj, 0x24)) < 0) { TrooperHit(obj); return; }
    }
    GunnerState(obj);
    TrooperArt(obj);
}

/* $02CE34. No new pose, the state (the table at $2CE48 from $2CE4E). */
void GunnerState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_from(0x02CE4Eu, 0x02CE48u, rd16(O(obj, 4)), obj);
}

static void gunner_wait(uint16_t obj);

/* $02CE4E. Set up, $A of health. */
void GunnerStart(uint16_t obj)
{
    wr16(O(obj, 0x24), 0xA);
    TrooperInit(obj);
    gunner_wait(obj);
}

/* loc_2CE58. Waiting (state 2, pose 4), $98 frames, $60 on the harder settings. */
static void gunner_wait(uint16_t obj)
{
    wr16(O(obj, 4), 2);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 0x48), rom16(0x02CE14u + (uint32_t)(int32_t)(int16_t)rd16(v_difficulty)));
    GunnerWait(obj);
}

/* $02CE72. State 2, then firing (state 4), 1 shot, 4 on the harder settings. */
void GunnerWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0xC), 0x80);
    wr16(O(obj, 0x48), 0);
    wr16(O(obj, 0x4A), rom16(0x02CE18u + (uint32_t)(int32_t)(int16_t)rd16(v_difficulty)));
    GunnerFire(obj);
}

/* $02CE96. State 4, at each end of its animation, a shot (sub_2B210, speed 10) at the player
 * from the gun, the shots done, waiting. */
void GunnerFire(uint16_t obj)
{
    if ((int16_t)(rd16(O(obj, 0xC)) - 0x80) < 0) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) < 0) { gunner_wait(obj); return; }
    uint16_t dx, dy;
    uint16_t angle = TrooperAim(obj, &dx, &dy);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(rd16(v_shotPriority) + 0x40);
    AimedShot(slot, obj, dx, dy, (uint16_t)(rd16(v_shotPriority) + 0x40), angle, 10);
}

/* ---- the waiting soldier (type $36C) ---- */

/* $02CECA. Type $36C, shot to nothing, it falls (WalkerHit), its state, its pose's art. */
void Sentry(uint16_t obj)
{
    if (rd16(O(obj, 4)) && (int16_t)rd16(O(obj, 0x24)) < 0) { WalkerHit(obj); return; }
    SentryState(obj);
    WalkerArt(obj);
}

/* $02CEDE. No new pose, the state (the table at $2CEF2 from $2CEF6). */
void SentryState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_from(0x02CEF6u, 0x02CEF2u, rd16(O(obj, 4)), obj);
}

/* $02CEF6. Set up as a soldier. */
void SentryStart(uint16_t obj)
{
    WalkerInit(obj, 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0);
    SentryWait(obj);
}

/* $02CF04. Every $39 frames, pose $10. */
void SentryWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 0x48), 0x38);
    wr16(O(obj, 0x5C), 0x10);
}

/* ---- the flipping soldier (type $28C) ---- */

/* $02CF70. Shown every other frame. */
void BlinkEveryOther(uint16_t obj)
{
    if (rd16(v_gameFrames) & 1) {
        wr16(O(obj, 2), rd16(O(obj, 2)) & 0x7FFF);
        return;
    }
    wr16(O(obj, 2), rd16(O(obj, 2)) | 0x8000);
}

/* $02CF8A. Its look and boxes (+$5F bit 7, upright), +$27, +$25 and +$5A (times 16) from the
 * table at $2CFEC by `kind`. */
void FlipperInit(uint16_t obj, uint16_t kind)
{
    wr16(O(obj, 2), 0xEF00);
    wr16(O(obj, 0xE), (uint16_t)(rd16(v_artTiles + 8) | rd16(v_shotPriority)));
    if (bit8(O(obj, 0x5F), 7)) clr8(O(obj, 0xE), 4);
    wr8(O(obj, 0x20), 0x48);
    wr8(O(obj, 0x21), 0xC0);
    wr8(O(obj, 0x23), 5);
    wr32(O(obj, 0x2C), 0xE020E818);
    wr32(O(obj, 0x28), 0xE020E818);
    uint32_t t = 0x02CFECu + (uint32_t)(int32_t)(int16_t)kind;
    wr8(O(obj, 0x27), rom8(t));
    wr8(O(obj, 0x25), rom8(t + 1));
    wr16(O(obj, 0x5A), (uint16_t)(rom8(t + 2) << 4));
}

/* loc_2CFF0. Its pose's art. */
static void flipper_art(uint16_t obj)
{
    /* charged by instruction (the 68000's times), move.w, beq.s, subq.w, move.l, clr.w, rts */
    uint16_t pose = rd16(O(obj, 0x5C));
    if (!pose) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 8 + 4 + 30 + 16 + 16);
    wr32(O(obj, 8), rom32(FLIPPER_ARTS + (uint32_t)(int32_t)(int16_t)(uint16_t)(pose - 4)));
    wr16(O(obj, 0xC), 0);
}

/* loc_2D18C. Shot down, or the spawns stopped, type $290, harmless, $40 frames of puffs. */
static void flipper_hit(uint16_t obj)
{
    /* clr.w, move.w twice, clr.w, clr.b twice, clr.l, rts */
    cpu_charge_insn(16 + 12 + 16 + 16 + 16 + 16 + 24 + 16);
    wr16(O(obj, 4), 0);
    wr16(obj, 0x290);
    wr16(O(obj, 0x48), 0x40);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr32(O(obj, 0x18), 0);
}

/* $02D020. Type $28C, shot to nothing or the spawns stopped, it goes (type $290), its state
 * (the table at $2D056), its pose's art. */
void Flipper(uint16_t obj)
{
    /* charged by instruction (the 68000's times), tst.w, beq.s, tst.w, bmi.w, tst.w, bpl.w,
     * jsr, clr.w, bsr.s, bra.w */
    if (rd16(O(obj, 4))) {
        if ((int16_t)rd16(O(obj, 0x24)) < 0) { cpu_charge_insn(12 + 8 + 12 + 10); flipper_hit(obj); return; }
        if ((int16_t)rd16(v_spawnDelay) >= 0) {
            cpu_charge_insn(12 + 8 + 12 + 12 + 12 + 10);
            flipper_hit(obj);
            return;
        }
        cpu_charge_insn(12 + 8 + 12 + 12 + 12 + 12 + 20);
        Random();
        wr16(O(obj, 6), 0);
        cpu_charge_insn(16 + 18);
    } else cpu_charge_insn(12 + 10 + 18);
    FlipperState(obj);
    cpu_charge_insn(10);
    flipper_art(obj);
}

/* $02D046. No new pose, the state (the table at $2D056). */
void FlipperState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02D056u, rd16(O(obj, 4)), obj);
}

/* $02D064. Set up, standing $100 frames. */
void FlipperStart(uint16_t obj)
{
    FlipperInit(obj, 0);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 0x48), 0x100);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    FlipperStand(obj);
}

/* $02D07A. State 2, the player's jump button flips it (up $60000 when upright), its time out,
 * the turn (state 6, pose $10, $20 frames). */
void FlipperStand(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (!rd16(O(obj, 0x48))) {
        wr16(O(obj, 0x48), 0x20);
        wr16(O(obj, 4), 6);
        wr16(O(obj, 0x5C), 0x10);
        return;
    }
    if (!bit8(v_padPressed, 5)) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (!bit8(O(obj, 0xE), 4)) wr32(O(obj, 0x1C), 0xFFFA0000);
}

/* $02D0B2. State 4, flying ($4000 a frame toward the floor, up to $80000) until the terrain
 * $20 below or $1C above, standing on it (bit 4 of +$E, on the ceiling), the screens shaken. */
void FlipperFly(uint16_t obj)
{
    if ((int32_t)rd32(O(obj, 0x1C)) < 0x80000) wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    uint16_t x = 0, y, word;
    if ((int32_t)rd32(O(obj, 0x1C)) < 0) y = 0xFFE4;
    else y = 0x20;
    if (!TerrainAtFrom(obj, &x, &y, &word)) return;
    wr16(O(obj, 4), 2);
    wr16(0xA010, 4);
    wr16(0xA014, 4);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0) {
        clr8(O(obj, 0xE), 4);
        AlignUp(obj, 0x20);
        return;
    }
    set8(O(obj, 0xE), 4);
    AlignDown(obj, 0xFFE4);
}

/* $02D120. State 6, then pose $14, $20 frames. */
void FlipperTurn(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x5C), 0x14);
    wr16(O(obj, 0x48), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D138. State 8, then walking left (pose $1C), $20 frames. */
void FlipperTurned(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x5C), 0x1C);
    wr16(O(obj, 0x18), 0xFFFF);
    wr16(O(obj, 0x48), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D156. State $A, then stopped (pose $18), $20 frames. */
void FlipperWalk(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x18), 0);
    wr16(O(obj, 0x5C), 0x18);
    wr16(O(obj, 0x48), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D172. State $C, then standing again (state 2), $100 frames. */
void FlipperStop(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x48), 0x100);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 4), 2);
}

/* $02D1AC. Type $290, blinking, falling to the floor if it was flying, a puff about it each
 * frame a slot is free (sound $BB every 8th frame), the last of $40 an explosion and a health
 * pickup (big one time in 4). */
void FlipperFall(uint16_t obj)
{
    BlinkEveryOther(obj);
    if (rd32(O(obj, 0x1C))) {
        if ((int32_t)rd32(O(obj, 0x1C)) < 0x80000) wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
        uint16_t x = 0, y = 0x20, word;
        if (TerrainAtFrom(obj, &x, &y, &word)) {
            clr8(O(obj, 0xE), 4);
            AlignUp(obj, 0x20);
        }
    }
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    if (!(rd16(v_gameFrames) & 7)) QueueSoundUnless2(0xBB);
    PuffArt(slot);
    Spark88(slot);
    uint16_t d = (uint16_t)((rd8(v_random) & 0x3F) - 0x20);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + d));
    d = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x20);
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) + d));
    wr16(O(slot, 0x1C), 0xFFFE);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    SpawnExplosionBurst(obj);
    DropHealthMaybeHere(obj, 3);
}

/* $02D258. One of the puffs' arts by the random number. */
void PuffArt(uint16_t slot)
{
    wr32(O(slot, 8), rom32(0x02D26Cu + (uint16_t)((rd16(v_random) & 3) << 2)));
}
