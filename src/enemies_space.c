/* Stage 20's asteroids (type $3B0) from their spawner (type $3AC), the fragments a split
 * leaves (type $458), the stream of health pickups from the right edge (type $494, stages
 * 20-23), the formation waves of stage 6 (type $3B4), and Missiray's shots in stages 20-23
 * the launcher (type $3C8) that fires missiles (type $3C4) in rounds, and the darts (type
 * $3CC). Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE 0x01B514u              /* words, by the angle from +0, the other axis from -$80 */
#define BOSS_SLOT 0xDB20u           /* the boss's object, Missiray is type $3E0 */
#define SCROLL_DX 0x8062u           /* long, the scroll's x speed (drifting rocks ride it) */
#define SCROLL_DY 0xA960u           /* long, its y speed */
#define STAGE_END 0xA958u           /* byte, $80 while the stage goes on */
#define SIDE_FLAG 0x9410u           /* bit 0, the rocks come from the right */
#define FORMATION_STATES 0x032F50u  /* 8 words, the formation's first state by its kind (+$5F) */
#define ROCK_DELAYS 0x033244u       /* 8 words, the frames between rocks by the scroll's speed */
#define ROCK_SIZES 0x0331AEu        /* $40 words, 0 a small rock, else a big one, by +$5C */
#define ROCK_PLACES 0x033290u       /* 4 sets of 4 (x, y), where the spawner moves */
#define DRIFT_ARTS 0x03357Au        /* 4 longs, the drifting rocks' arts */
#define DRIFT_LEFT 0x03358Au        /* 8 (x, y), where they start, from the left... */
#define DRIFT_RIGHT 0x0335AAu       /* ...and from the right */
#define BOB_TABLE 0x03363Cu         /* 4 bytes, a fragment's bob */
#define MISSILE_XS 0x033766u        /* 10 words, the missiles' x */
#define MISSILE_TIMES 0x03377Au     /* rounds of 10 delays and the pause, -1 at the end... */
#define MISSILE_TIMES_B 0x0337A8u   /* ...and against Missiray */

#define DONE(obj) wr16(O(obj, 2), 0x1000)

/* ---- the health stream ---- */

/* $032DFE. Type $494, its state (the table at $32E0A). */
void HealthStream(uint16_t obj)
{
    BossStateRel(obj, 0x032E0A);
}

/* $032E10. Set up, $10 pickups (state 2), in stage 8, $18 of them from state 4. */
void HealthStreamInit(uint16_t obj)
{
    wr16(O(obj, 2), 0x100);
    wr16(O(obj, 0xE), 0xA300);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (rd16(v_stage) != 0x10) return;
    wr16(O(obj, 0x48), 0x18);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* a pickup (DropHealthMaybe, big by 1 in 16) at x $1D0, y $D0-$140 */
static void health_stream_drop(uint16_t slot)
{
    DropHealthMaybe(slot, 0xF);
    wr16(O(slot, 0x14), (uint16_t)((Random() & 0x70) + 0xD0));
    wr16(O(slot, 0x10), 0x1D0);
}

/* $032E3C. State 2, at ($1D0, $120), every eighth frame a pickup moving left at 8.5 a frame,
 * until $10 are out, then gone. */
void HealthStreamRun(uint16_t obj)
{
    wr16(O(obj, 0x10), 0x1D0);
    wr16(O(obj, 0x14), 0x120);
    if (rd16(v_gameFrames) & 7) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    DropHealthMaybe(slot, 0xF);
    wr16(O(slot, 2), rd16(O(slot, 2)) | 0x800);
    wr32(O(slot, 0x18), 0xFFF78000);
    wr16(O(slot, 0x14), (uint16_t)((Random() & 0x70) + 0xD0));
    wr16(O(slot, 0x10), 0x1D0);
    if (rd16(O(obj, 0x48))) return;
    DONE(obj);
}

/* $032EA2. State 4, every eighth frame a pickup, still, counted whether placed or not. */
void HealthStreamRun2(uint16_t obj)
{
    if (rd16(v_gameFrames) & 7) return;
    uint16_t slot, type;
    if (FreeSlot28Down(&slot, &type)) health_stream_drop(slot);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (!rd16(O(obj, 0x48))) DONE(obj);
}

/* ---- the formations ---- */

/* $032F32. The formation's state (the table at $32F3E). */
void FormationState(uint16_t obj)
{
    BossStateRel(obj, 0x032F3E);
}

/* $032EE0. Type $3B4, its state, then, its time (+$5A) out or hit, or dead (+$24 negative) or
 * while v_spawnDelay is not negative, a shot at the player (AimedShot, speed 9) and a spark
 * in its place. */
void Formation(uint16_t obj)
{
    FormationState(obj);
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if (rd16(O(obj, 0x5A)) && !bit8(O(obj, 0x22), 7)) {
        if ((int16_t)rd16(O(obj, 0x24)) >= 0 && (int16_t)rd16(v_spawnDelay) < 0) return;
        uint32_t d1, a0;
        uint16_t angle = AngleToPlayer(obj, &d1, &a0), slot, type;
        if (FreeSlot28(&slot, &type)) {
            reg_d2 = (reg_d2 & 0xFFFF0000u) | rd16(v_shotPriority);
            AimedShot(slot, obj, 0, 1, rd16(v_shotPriority), angle, 9);
        }
    }
    wr32(O(obj, 8), 0xE953C);
    Spark88Self(obj);
}

/* $032F84. A member of the formation in `slot`, `dx` right of `obj` (its +$5C), $200 frames,
 * one hit point, in the state `state`. -> d6.w (dx plus $20) */
uint16_t FormationMember(uint16_t obj, uint16_t slot, uint16_t state, uint16_t dx)
{
    wr16(O(slot, 0x5E), rd16(O(obj, 0x5E)));
    wr16(O(slot, 0x5A), 0x200);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + dx));
    wr16(O(slot, 0x5C), dx);
    wr16(O(slot, 4), state);
    wr16(slot, 0x3B4);
    wr16(O(slot, 2), 0xED00);
    wr16(O(slot, 0xE), 0x400);
    wr32(O(slot, 8), 0xEB3C8);
    wr8(O(slot, 0x21), 0xC0);
    wr16(O(slot, 0x24), 1);
    wr16(O(slot, 0x26), 0x32);
    wr32(O(slot, 0x2C), 0xFE02FE02);
    wr32(O(slot, 0x28), 0xF808F808);
    wr8(O(slot, 0x20), 0x40);
    wr8(O(slot, 0x23), 8);
    return (uint16_t)(dx + 0x20);
}

/* $032F60. State 0, the formation's members, itself, then the byte of +$5E more in free slots,
 * $20 apart, in the state the kind (+$5F) gives. */
void FormationSpawn(uint16_t obj)
{
    uint16_t state = rom16(FORMATION_STATES + (rd16(O(obj, 0x5E)) & 0xFF));
    uint16_t n = rd8(O(obj, 0x5E)), dx = 0, slot = obj, type;
    for (;;) {
        dx = FormationMember(obj, slot, state, dx);
        if (!FreeSlot28(&slot, &type)) return;
        if (n-- == 0) return;
    }
}

/* $033004. State 8, flying left, gone past x $60. */
void FormationLeft(uint16_t obj)
{
    if (rd16(O(obj, 0x10)) >= 0x60) return;
    wr16(O(obj, 2), rd16(O(obj, 2)) | 0x1000);
}

/* $032FF4. State 2, left at 1.25 a frame (state 8). */
void FormationStraight(uint16_t obj)
{
    wr32(O(obj, 0x18), 0xFFFEC000);
    wr16(O(obj, 4), 8);
}

/* $03303A. State 6, the y speed swinging between -1 and 1 by +$5C a frame, flying left. */
void FormationWave(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + rd32(O(obj, 0x5C)));
    int32_t v = (int32_t)rd32(O(obj, 0x1C));
    if (v < 0) v = -v;
    if (v == 0x10000) wr32(O(obj, 0x5C), (uint32_t)-(int32_t)rd32(O(obj, 0x5C)));
    FormationLeft(obj);
}

/* $033016. State 4, left at 1 a frame for its place's frames (+$5C counts down), then up at 1
 * swinging by $800 a frame (state 6). */
void FormationWaveStart(uint16_t obj)
{
    wr32(O(obj, 0x18), 0xFFFF0000);
    wr16(O(obj, 0x5C), (uint16_t)(rd16(O(obj, 0x5C)) - 1));
    if ((int16_t)rd16(O(obj, 0x5C)) >= 0) return;
    wr32(O(obj, 0x1C), 0xFFFF0000);
    wr32(O(obj, 0x5C), 0x800);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    FormationWave(obj);
}

/* $033076. State $C, the y speed by +$5C a frame, flying left. */
void FormationDive(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + rd32(O(obj, 0x5C)));
    FormationLeft(obj);
}

/* $03305A. State $A, left at 1.25 for its place's frames, then diving by $1C0 a frame (state
 * $C). */
void FormationDiveStart(uint16_t obj)
{
    wr32(O(obj, 0x18), 0xFFFEC000);
    wr16(O(obj, 0x5C), (uint16_t)(rd16(O(obj, 0x5C)) - 1));
    if ((int16_t)rd16(O(obj, 0x5C)) >= 0) return;
    wr32(O(obj, 0x5C), 0x1C0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    FormationDive(obj);
}

/* $033082. State $E, left at 1.25 for its place's frames, then climbing by $1C0 a frame (state
 * $C). */
void FormationClimbStart(uint16_t obj)
{
    wr32(O(obj, 0x18), 0xFFFEC000);
    wr16(O(obj, 0x5C), (uint16_t)(rd16(O(obj, 0x5C)) - 1));
    if ((int16_t)rd16(O(obj, 0x5C)) >= 0) return;
    wr32(O(obj, 0x5C), 0xFFFFFE40);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
    FormationDive(obj);
}

/* $0330A4. State $10, nothing. */
void FormationNone(uint16_t obj)
{
    (void)obj;
}

/* ---- the asteroids' spawner ---- */

/* $0334DC. A rock (type $3B0) in `slot`. */
void AsteroidInit(uint16_t slot)
{
    wr16(slot, 0x3B0);
    wr16(O(slot, 2), 0xCC00);
    wr16(O(slot, 0xE), 0x6400);
    wr8(O(slot, 0x21), 0xC0);
    wr8(O(slot, 0x23), 0x10);
    wr16(O(slot, 0xC), 0);
}

/* $0334FE. Every $40 frames, a drifting rock (bit 0 of +$5F, no hits, one of 4 arts) at the
 * next of 8 places on the side the scroll comes from, for $40 frames. */
void AsteroidDrifters(uint16_t obj)
{
    if (rd16(v_gameFrames) & 0x3F) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    AsteroidInit(slot);
    wr16(O(slot, 0xE), 0x400);
    wr8(O(slot, 0x21), 0);
    wr8(O(slot, 0x20), 0x60);
    set8(O(slot, 0x5F), 0);
    wr32(O(slot, 8), rom32(DRIFT_ARTS + (uint16_t)((rd8(v_random + 1) & 3) * 4)));
    wr16(O(slot, 0xC), 0);
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) + 1));
    uint16_t i = (uint16_t)((rd16(O(obj, 0x5A)) & 7) * 4);
    uint32_t places = bit8(SIDE_FLAG, 0) ? DRIFT_RIGHT : DRIFT_LEFT;
    wr16(O(slot, 0x10), rom16(places + i));
    wr16(O(slot, 0x14), rom16(places + i + 2));
    wr16(O(slot, 0x48), 0x40);
}

/* $0330A6. Type $3AC, gone once the stage's end comes (STAGE_END not $80) after its set-up,
 * the side the scroll comes from (SIDE_FLAG, the right unless both speeds are negative),
 * the drifting rocks, its state (the table at $330EA). */
void AsteroidSpawner(uint16_t obj)
{
    if (rd16(O(obj, 4)) && rd8(STAGE_END) != 0x80) { DONE(obj); return; }
    if (bit8(SCROLL_DX, 7) && bit8(SCROLL_DY, 7)) clr8(SIDE_FLAG, 0);
    else set8(SIDE_FLAG, 0);
    AsteroidDrifters(obj);
    BossStateRel(obj, 0x0330EA);
}

/* $0330F2. Set up, a glow at ($1B0, $170), the rocks' sizes from a random start (+$5C). */
void AsteroidSpawnerInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 2), 0xE000);
    wr32(O(obj, 8), 0xE9680);
    wr16(O(obj, 0xE), 0x8480);
    wr16(O(obj, 0x10), 0x1B0);
    wr16(O(obj, 0x14), 0x170);
    wr16(O(obj, 0x5C), rd16(v_random));
    wr16(O(obj, 0x5C), rd16(O(obj, 0x5C)) & 3);
}

/* $033124. State 2, once the scroll comes from the left at 4 or more a frame, state 4. */
void AsteroidSpawnerWait(uint16_t obj)
{
    if (bit8(SIDE_FLAG, 0)) return;
    if ((int16_t)rd16(SCROLL_DX) > -4) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03322E. The frames to the next rock (+$48) by the scroll's speed (ROCK_DELAYS). */
void AsteroidDelay(uint16_t obj)
{
    int32_t v = (int32_t)rd32(SCROLL_DX);
    if (v < 0) v = -v;
    wr16(O(obj, 0x48), rom16(ROCK_DELAYS + (uint16_t)((uint32_t)v >> 16 & 0xE)));
}

/* $03313A. State 4, a rock in a free slot at the spawner's place, big or small by ROCK_SIZES
 * (+$5C counts them), the delay, state 6. */
void AsteroidSpawnerSpawn(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    AsteroidDelay(obj);
    AsteroidInit(slot);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(obj, 0x5C), (uint16_t)(rd16(O(obj, 0x5C)) + 1));
    if (rom16(ROCK_SIZES + (uint16_t)((rd16(O(obj, 0x5C)) & 0x3F) * 2))) {
        wr32(O(slot, 8), 0x1CEC6C);
        wr8(O(slot, 0x5E), 1);
        wr32(O(slot, 0x2C), 0xFC04FC04);
        wr32(O(slot, 0x28), 0xE818E818);
        return;
    }
    wr32(O(slot, 8), 0x1CEC90);
    wr8(O(slot, 0x5E), 0);
    wr32(O(slot, 0x2C), 0xFE02FE02);
    wr32(O(slot, 0x28), 0xF010F010);
}

/* $033258. State 6, after the delay, to one of its set's 4 places at random, state 4. */
void AsteroidSpawnerMove(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    uint32_t set = ROCK_PLACES + (uint16_t)((rd16(O(obj, 0x5C)) & 3) << 4);
    uint16_t i = (uint16_t)((rd16(v_random) & 3) * 4);
    wr16(O(obj, 0x10), rom16(set + i));
    wr16(O(obj, 0x14), rom16(set + i + 2));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
}

/* ---- the asteroids ---- */

/* $0335CA. A fragment (type $458) in `slot`, $40 frames. */
void FragmentInit(uint16_t slot)
{
    wr16(slot, 0x458);
    wr16(O(slot, 2), 0x8E00);
    wr16(O(slot, 0xE), 0x44C8);
    wr16(O(slot, 8), 0x500);
    wr16(O(slot, 0xA), 0xF8F8);
    wr16(O(slot, 0x48), 0x40);
}

/* $033402. Once (+$48), by the random byte against 3 (or $F on the easiest), a health pickup
 * (big from a big rock) carried on at half the speed, or a fragment to fly off at half the
 * speed. */
void AsteroidSplit(uint16_t obj)
{
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x48), 1);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    uint16_t mask = rd16(v_difficulty) ? 3 : 0xF;
    if (rd8(v_random) & mask) {
        DropHealthMaybe(slot, bit8(O(obj, 0x5E), 0) ? 0 : 1);
        set8(O(slot, 2), 3);
        set8(O(slot, 2), 2);
        wr8(O(slot, 0x20), (uint8_t)(rd8(O(obj, 0x20)) + 4));
        wr32(O(slot, 0x10), rd32(O(obj, 0x10)));
        wr32(O(slot, 0x14), rd32(O(obj, 0x14)));
        wr32(O(slot, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
        wr32(O(slot, 0x1C), (uint32_t)((int32_t)rd32(O(obj, 0x1C)) >> 1));
        return;
    }
    FragmentInit(slot);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr8(O(slot, 0x20), (uint8_t)(rd8(O(obj, 0x20)) + 4));
    wr32(O(slot, 0x4C), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
    wr32(O(slot, 0x50), (uint32_t)((int32_t)rd32(O(obj, 0x1C)) >> 1));
}

/* $033396. State 2, hit (+$22 bit 7), by the player's shot (bit 4), sound $32 and the split,
 * a small rock then flies on right at 1 and up at 4, a big one bounces back at half speed,
 * both slowing (+$4C, +$50). */
void AsteroidFly(uint16_t obj)
{
    if (!bit8(O(obj, 0x22), 7)) return;
    clr8(O(obj, 0x22), 7);
    if (bit8(O(obj, 0x22), 4)) {
        clr8(O(obj, 0x22), 4);
        QueueSoundUnless2(0x32);
        AsteroidSplit(obj);
    }
    if (!bit8(O(obj, 0x5E), 0)) {
        wr32(O(obj, 0x4C), 0xFFFFA000);
        wr32(O(obj, 0x18), 0x10000);
        wr32(O(obj, 0x1C), 0xFFFC0000);
        return;
    }
    wr32(O(obj, 0x4C), 0xFFFFE800);
    wr32(O(obj, 0x50), 0xFFFFE800);
    wr32(O(obj, 0x18), (uint32_t)(-(int32_t)rd32(O(obj, 0x18)) >> 1));
    wr32(O(obj, 0x1C), (uint32_t)(-(int32_t)rd32(O(obj, 0x1C)) >> 1));
}

/* $033358. State 0, not split yet, a small rock ($64 damage) off at -2.5 and -1.25 a frame, a
 * big one ($C8) at -2 and -1, state 2 at once. */
void AsteroidStart(uint16_t obj)
{
    wr16(O(obj, 0x48), 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (!bit8(O(obj, 0x5E), 0)) {
        wr16(O(obj, 0x26), 0x64);
        wr32(O(obj, 0x18), 0xFFFD8000);
        wr32(O(obj, 0x1C), 0xFFFEC000);
    } else {
        wr16(O(obj, 0x26), 0xC8);
        wr32(O(obj, 0x18), 0xFFFE0000);
        wr32(O(obj, 0x1C), 0xFFFF0000);
    }
    AsteroidFly(obj);
}

/* $033400. State 4, nothing. */
void AsteroidNone(uint16_t obj)
{
    (void)obj;
}

/* $0332D0. Type $3B0, a drifting rock (bit 0 of +$5F) rides half the scroll's speeds for its
 * $40 frames, then takes +2's bit 9. A rock past its start speeds back up (by $2000 a frame to
 * its start speeds), gone left of x $60 or above y $60, then its state (the table at
 * $33352). */
void Asteroid(uint16_t obj)
{
    /* charged by instruction (the 68000's times), the state's routine after */
    if (bit8(O(obj, 0x5F), 0)) {
        wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(SCROLL_DX) >> 1));
        wr32(O(obj, 0x1C), (uint32_t)((int32_t)rd32(SCROLL_DY) >> 1));
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
        if (!rd16(O(obj, 0x48))) { wr16(O(obj, 2), rd16(O(obj, 2)) | 0x200); cpu_charge_insn(126 + 8 + 20 + 16); }
        else cpu_charge_insn(126 + 10 + 16);
        return;
    }
    if (rd16(O(obj, 4))) {
        uint32_t c = 16 + 12 + 12 + 8 + 16;
        if (!bit8(O(obj, 0x5E), 0)) {
            c += 8 + 24;
            if ((int32_t)rd32(O(obj, 0x18)) > (int32_t)0xFFFD8000) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - 0x2000); c += 8 + 32; }
            else c += 10;
            c += 24;
            if ((int32_t)rd32(O(obj, 0x1C)) > (int32_t)0xFFFEC000) { wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x2000); c += 8 + 32 + 10; }
            else c += 10;
        } else {
            c += 10 + 24;
            if ((int32_t)rd32(O(obj, 0x18)) > (int32_t)0xFFFE0000) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - 0x2000); c += 8 + 32; }
            else c += 10;
            c += 24;
            if ((int32_t)rd32(O(obj, 0x1C)) > (int32_t)0xFFFF0000) { wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x2000); c += 8 + 32; }
            else c += 10;
        }
        c += 16;
        if ((int16_t)rd16(O(obj, 0x10)) < 0x60) { cpu_charge_insn(c + 10 + 16 + 16); DONE(obj); return; }
        c += 12 + 16;
        if ((int16_t)rd16(O(obj, 0x14)) < 0x60) { cpu_charge_insn(c + 10 + 16 + 16); DONE(obj); return; }
        cpu_charge_insn(c + 12 + 44);
    } else {
        cpu_charge_insn(16 + 12 + 12 + 10 + 44);
    }
    BossStateRel(obj, 0x033352);
}

/* ---- the fragments ---- */

/* $0335EE. Type $458, its state (the table at $335FA). */
void Fragment(uint16_t obj)
{
    BossStateRel(obj, 0x0335FA);
}

/* $03360C. State 2, bobbing about its y (BOB_TABLE by the frame) for its frames, then off at
 * the speeds kept in +$4C and +$50 (state 4). */
void FragmentBob(uint16_t obj)
{
    uint16_t d = (uint16_t)(int8_t)rom8(BOB_TABLE + (((int16_t)rd16(v_gameFrames) >> 2) & 3));
    wr16(O(obj, 0x14), (uint16_t)(d + rd16(O(obj, 0x4A))));
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr32(O(obj, 0x18), rd32(O(obj, 0x4C)));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x50)));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033602. State 0, its y kept in +$4A, state 2 at once. */
void FragmentStart(uint16_t obj)
{
    wr16(O(obj, 0x4A), rd16(O(obj, 0x14)));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    FragmentBob(obj);
}

/* $033640. State 4, within $10 of the player's x, $C8 damage, the big explosion, still. */
void FragmentFly(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    if ((int16_t)(PlayerDistance(obj, &dx, &dy, &one) - 0x10) >= 0) return;
    wr16(O(obj, 0x26), 0xC8);
    BigExplosionSelf(obj);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
}

/* $033662. State 6, nothing. */
void FragmentDone(uint16_t obj)
{
    (void)obj;
}

/* ---- Missiray's missiles ---- */

/* loc_33998, a missile (type $3C4) in `slot` at (x, y), its flying speed (+$58) and the change
 * a frame (+$5C), $28 hit points, $64 damage, in front of Missiray */
static void missile_common(uint16_t slot, uint16_t x, uint16_t y, uint32_t speed, uint32_t accel)
{
    wr16(slot, 0x3C4);
    wr16(O(slot, 0xE), 0x400);
    if (rd16(BOSS_SLOT) == 0x3E0) wr16(O(slot, 0xE), rd16(O(slot, 0xE)) | 0x4000);
    wr16(O(slot, 2), 0xCC00);
    wr16(O(slot, 0x24), 0x28);
    wr16(O(slot, 0x26), 0x64);
    wr8(O(slot, 0x20), 0x40);
    wr16(O(slot, 0xC), 0);
    wr16(O(slot, 0x10), x);
    wr16(O(slot, 0x14), y);
    wr32(O(slot, 0x58), speed);
    wr32(O(slot, 0x5C), accel);
}

/* $033956. A missile standing (+$47 0), its stand's art and boxes. */
void MissileStanding(uint16_t slot, uint16_t x, uint16_t y, uint32_t speed, uint32_t accel)
{
    wr8(O(slot, 0x47), 0);
    wr32(O(slot, 8), 0xEB3D8);
    wr32(O(slot, 0x2C), 0xF010FE02);
    wr32(O(slot, 0x28), 0xF010F808);
    missile_common(slot, x, y, speed, accel);
}

/* $033976. A missile launched (+$47 1) after `wait` frames. */
void MissileLaunched(uint16_t slot, uint16_t x, uint16_t y, uint32_t speed, uint32_t accel, uint16_t wait)
{
    wr8(O(slot, 0x47), 1);
    wr32(O(slot, 8), 0xEB3FC);
    wr32(O(slot, 0x2C), 0xE020FE02);
    wr32(O(slot, 0x28), 0xE020F808);
    wr16(O(slot, 0x48), wait);
    missile_common(slot, x, y, speed, accel);
}

/* $033664. Type $3C8, the launcher, its state (the table at $33670). */
void MissileLauncher(uint16_t obj)
{
    BossStateRel(obj, 0x033670);
}

/* $03367A. Set up, against Missiray (type $3E0 in the boss's slot), state 4, else a type $454
 * object in a free slot (+$40), $200 frames (state 2). */
void MissileLauncherInit(uint16_t obj)
{
    wr16(O(obj, 0x4A), 0);
    if (rd16(BOSS_SLOT) == 0x3E0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 4));
        return;
    }
    uint16_t slot, type;
    if (FreeSlot28(&slot, &type)) {
        wr16(slot, 0x454);
        wr16(O(obj, 0x40), slot);
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x200);
}

/* $0336A8. State 2, after its frames, state 4. */
void MissileLauncherWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0336B4. State 4, ten slots taken (type $10) into +$4C on, state 6. */
void MissileLauncherSlots(uint16_t obj)
{
    for (uint16_t i = 0; i < 5; i++) wr32(O(obj, 0x4C + 4 * i), 0);
    for (uint16_t i = 0; i < 10; i++) {
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) break;
        wr16(slot, 0x10);
        wr16(O(obj, 0x4C + 2 * i), slot);
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0336EA. State 6, a round, each of the ten slots taken gets a missile at its x (MISSILE_XS)
 * and y $180, flying up at 1 and $1000 a frame faster, launched after the round's delay for
 * it (MISSILE_TIMES, or MISSILE_TIMES_B against Missiray, from +$4A), then the round's pause
 * (+$48) and state 8, or, at the rounds' end, gone with its type $454 object. */
void MissileLauncherFire(uint16_t obj)
{
    uint32_t times = (rd16(BOSS_SLOT) == 0x3E0 ? MISSILE_TIMES_B : MISSILE_TIMES) + rd16(O(obj, 0x4A));
    uint16_t at = O(obj, 0x4C);
    uint32_t xs = MISSILE_XS;
    for (int i = 0; i < 10; i++) {
        uint16_t wait = rom16(times);
        times += 2;
        if (!rd16(at)) continue;
        uint16_t slot = rd16(at);
        at = O(at, 2);
        uint16_t x = rom16(xs);
        xs += 2;
        reg_d2 = 0xFFFF0000u;
        MissileLaunched(slot, x, 0x180, 0xFFFF0000, 0xFFFFF000, wait);
    }
    wr16(O(obj, 0x48), rom16(times));
    times += 2;
    if ((int16_t)rom16(times) >= 0) {
        wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 0x16));
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        return;
    }
    DONE(obj);
    if (rd16(BOSS_SLOT) == 0x3E0) return;
    DONE(rd16(O(obj, 0x40)));
}

/* $0337D6. State 8, the pause, then state 4. */
void MissileLauncherPause(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 4), 4);
}

/* $033B14. A puff of smoke (Spark88, behind) 4 steps on from the missile, at its +$29 below. */
void MissileSmoke(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    Spark88(slot);
    wr16(O(slot, 2), rd16(O(slot, 2)) & 0xFEFF);
    wr8(O(slot, 0x20), (uint8_t)(rd8(O(obj, 0x20)) + 4));
    wr32(O(slot, 8), 0xE95DC);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) + rd8(O(obj, 0x29))));
}

/* $033AE0. The smoke every fourth frame. */
void MissileSmoke4(uint16_t obj)
{
    if (rd16(v_gameFrames) & 3) return;
    MissileSmoke(obj);
}

/* loc_33A22, hit (+$22 bit 7, taken) or dead (+$24 negative), dying */
static int missile_hit_check(uint16_t obj)
{
    if (bit8(O(obj, 0x22), 7)) { clr8(O(obj, 0x22), 7); return 1; }
    return (int16_t)rd16(O(obj, 0x24)) < 0;
}

/* $0339DE. Type $3C4, a missile, in flight (states 2-$C) against Missiray, Missiray's flash
 * kills it, and reaching Missiray's y (+$2C on) it hits (bit 6 of Missiray's +$22, state $12),
 * else hit (+$22 bit 7) or dead (+$24 negative), sound $30 and state $E. Then its state (the
 * table at $33A50). */
void Missile(uint16_t obj)
{
    uint16_t state = rd16(O(obj, 4));
    if (state && state < 0xE) {
        int die = 0;
        if (rd16(BOSS_SLOT) == 0x3E0) {
            if (bit8(v_flashFlags, 1)) die = 1;
            else if ((int16_t)((uint16_t)(int8_t)rd8(O(obj, 0x2C)) + rd16(O(obj, 0x14))) > (int16_t)rd16(BOSS_SLOT + 0x14)) {
                die = missile_hit_check(obj);
            } else {
                set8(BOSS_SLOT + 0x22, 6);
                wr16(O(obj, 4), 0x12);
                wr8(O(obj, 0x21), 0);
                die = -1;
            }
        } else {
            die = missile_hit_check(obj);
        }
        if (die == 1) {
            QueueSoundUnless2(0x30);
            wr16(O(obj, 4), 0xE);
            wr8(O(obj, 0x21), 0);
        }
    }
    BossStateRel(obj, 0x033A50);
}

/* $033A66. State 0, a launched missile waits (state $A), a standing one rises (state 2). */
void MissileStart(uint16_t obj)
{
    if (rd8(O(obj, 0x47))) { wr16(O(obj, 4), 0xA); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033A7A. State 2, hits on, up at 4 a frame (state 4). */
void MissileRise(uint16_t obj)
{
    wr8(O(obj, 0x21), 0xC0);
    wr8(O(obj, 0x23), 8);
    wr16(O(obj, 0x1C), 0xFFFC);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033A92. State 4, the rise slowing by $1800 a frame, falling at 2 or more, still, the
 * ignition's art (behind), $18 frames (state 6), the first smoke. */
void MissileTop(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x1800);
    if (bit8(O(obj, 0x1C), 7)) return;
    if (rd16(O(obj, 0x1C)) < 2) return;
    wr32(O(obj, 0x1C), 0);
    wr32(O(obj, 8), 0xEB492);
    wr16(O(obj, 0xC), 0);
    wr16(O(obj, 2), rd16(O(obj, 2)) | 0x2000);
    wr32(O(obj, 0x2C), 0xE020FE02);
    wr32(O(obj, 0x28), 0xE020F808);
    wr16(O(obj, 0x48), 0x18);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    MissileSmoke(obj);
}

/* $033B54. State 6, smoking, down $3000 a frame faster, at the ignition's end (+$C $80), the
 * flying art (in front), $10 frames (state 8). */
void MissileIgnite(uint16_t obj)
{
    MissileSmoke4(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3000);
    if (rd16(O(obj, 0xC)) < 0x80) return;
    wr32(O(obj, 8), 0xEB3FC);
    wr16(O(obj, 0xC), 0);
    wr16(O(obj, 2), rd16(O(obj, 2)) & 0xDFFF);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033B86. State 8, smoking, up $800 a frame more, $10 frames, then its flying speed, state
 * $C. */
void MissileLaunch(uint16_t obj)
{
    MissileSmoke4(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0xFFFFF800u);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr32(O(obj, 0x1C), rd32(O(obj, 0x58)));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 4));
}

/* $033BD0. State $C, flying, the speed changing by +$5C, smoking, gone above y $80. */
void MissileFly(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + rd32(O(obj, 0x5C)));
    MissileSmoke4(obj);
    if ((int16_t)rd16(O(obj, 0x14)) > 0x80) return;
    DONE(obj);
}

/* $033BA4. State $A, a launched missile's wait, then hits on, its flying speed, sound $57,
 * flying (state $C) at once. */
void MissileWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 0x48), 0);
    wr8(O(obj, 0x21), 0xC0);
    wr8(O(obj, 0x23), 8);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x58)));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    QueueSoundUnless2(0x57);
    MissileFly(obj);
}

/* $033BEC. State $E, dying, still, then tumbling the way the player faces (2 a frame), up at
 * 1.5 and falling by $2000 a frame, $18 frames (state $10). */
void MissileDie(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0);
    if (bit8(PLAYER_OBJ + 0xE, 3)) wr16(O(obj, 0x18), 2);
    else wr16(O(obj, 0x18), 0xFFFE);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x18);
    wr32(O(obj, 0x1C), 0xFFFE8000);
    wr32(O(obj, 0x5C), 0x2000);
}

/* $033C22. State $10, flickering, smoking, falling, at the end a spark (Spark160) in its
 * place. */
void MissileFall(uint16_t obj)
{
    wr16(O(obj, 2), rd16(O(obj, 2)) ^ 0x8000);
    MissileSmoke4(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + rd32(O(obj, 0x5C)));
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr32(O(obj, 8), 0xE953C);
    Spark160Self(obj);
}

/* $033D26. A spark (Spark160) in the missile's place at the speeds (dx, dy). */
void MissileSpark(uint16_t obj, uint32_t dx, uint32_t dy)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    Spark160(slot);
    wr8(O(slot, 0x20), 0x60);
    wr32(O(slot, 8), 0xE953C);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr32(O(slot, 0x18), dx);
    wr32(O(slot, 0x1C), dy);
}

/* $033CEE. Three sparks at angles $40, $80, $C0, 8 times the sines a frame, sound $BB. */
void MissileBurst3(uint16_t obj)
{
    int32_t dx = 0;
    for (uint16_t a = 0x40; a <= 0xC0; a += 0x40) {
        dx = (int32_t)(int16_t)rom16(SINE + a) << 3;
        int32_t dy = (int32_t)(int16_t)rom16(SINE + a - 0x80) << 3;
        MissileSpark(obj, (uint32_t)dx, (uint32_t)dy);
    }
    reg_d2 = (uint32_t)dx;
    QueueSoundUnless2(0xBB);
}

/* $033C4A. State $12, hit Missiray, behind, at its y, the burst, 4 sparks to climb (state
 * $14). */
void MissileHitBoss(uint16_t obj)
{
    clr8(O(obj, 2), 7);
    wr16(O(obj, 0x14), rd16(BOSS_SLOT + 0x14));
    MissileBurst3(obj);
    wr16(O(obj, 0x48), 4);
    wr16(O(obj, 0x4A), 0x20);
    wr16(O(obj, 0x4C), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033C72. State $14, at Missiray's y, every 4 frames a spark (type $10, Spark160, $32 damage)
 * +$4A above, 8 higher each, after the fourth, the missile a spark itself +$4A above. */
void MissileHitBossRun(uint16_t obj)
{
    wr16(O(obj, 0x14), rd16(BOSS_SLOT + 0x14));
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) - 1));
    if (!rd16(O(obj, 0x4C))) {
        wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) - rd16(O(obj, 0x4A))));
        wr32(O(obj, 8), 0xE953C);
        Spark160Self(obj);
        return;
    }
    uint16_t slot, type;
    if (FreeSlot28(&slot, &type)) {
        wr16(slot, 0x10);
        wr32(O(slot, 8), 0xE95DC);
        Spark160(slot);
        wr8(O(slot, 0x20), 0x60);
        wr32(O(slot, 0x2C), 0xFE02F40C);
        wr8(O(slot, 0x21), 0x40);
        wr16(O(slot, 0x26), 0x32);
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), (uint16_t)(rd16(O(obj, 0x14)) - rd16(O(obj, 0x4A))));
        wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 8));
    }
    wr16(O(obj, 0x48), 4);
}

/* ---- Missiray's darts ---- */

/* $033D58. A dart (type $3CC) in `slot` at (x, y), its flying speed in +$58, $28 hit points,
 * $50 damage. */
void DartInit(uint16_t slot, uint16_t x, uint16_t y, uint32_t speed)
{
    wr16(slot, 0x3CC);
    wr32(O(slot, 8), 0xED152);
    wr16(O(slot, 0xC), 0);
    wr32(O(slot, 0x2C), 0xFC04FC04);
    wr32(O(slot, 0x28), 0xF808F808);
    wr16(O(slot, 2), 0xEC00);
    wr16(O(slot, 0xE), 0x300);
    wr8(O(slot, 0x21), 0xC0);
    wr8(O(slot, 0x23), 8);
    wr16(O(slot, 0x24), 0x28);
    wr16(O(slot, 0x26), 0x50);
    wr8(O(slot, 0x20), 0x60);
    wr16(O(slot, 0x10), x);
    wr16(O(slot, 0x14), y);
    wr32(O(slot, 0x58), speed);
}

/* $033DB0. Type $3CC, after its start, hit (+$22 bit 7), the flash's bit 1, or dead (+$24
 * negative), dying (state $C) unless past it, then its state (the table at $33DEA). */
void Dart(uint16_t obj)
{
    if (rd16(O(obj, 4))) {
        int hit = bit8(O(obj, 0x22), 7);
        if (hit) clr8(O(obj, 0x22), 7);
        if (hit || bit8(v_flashFlags, 1) || (int16_t)rd16(O(obj, 0x24)) < 0) {
            if (rd16(O(obj, 4)) < 0xC) {
                wr16(O(obj, 4), 0xC);
                wr8(O(obj, 0x21), 0);
            }
        }
    }
    BossStateRel(obj, 0x033DEA);
}

/* $033DFA. State 0, down at 4 a frame, $10 frames (state 2). */
void DartStart(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0x40000);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033E0E. State 2, slowing by $3800 a frame, after the frames, still (state 4). */
void DartRise(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x3800);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033E26. State 4, $10 frames (state 6). */
void DartPause(uint16_t obj)
{
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033E32. State 6, after the frames, the launch's art and boxes, its flying speed (state
 * 8). */
void DartAim(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr32(O(obj, 8), 0xED156);
    wr16(O(obj, 0xC), 0);
    wr32(O(obj, 0x2C), 0xFF01D62A);
    wr32(O(obj, 0x28), 0xF808D030);
    wr8(O(obj, 0x23), 0x10);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x58)));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033E66. State 8, at the launch's end (+$C $80), the flying art (state $A). */
void DartLaunch(uint16_t obj)
{
    if (rd16(O(obj, 0xC)) < 0x80) return;
    wr32(O(obj, 8), 0xED13E);
    wr16(O(obj, 0xC), 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033E80. State $A, falling faster by $800 a frame up to 1.75, gone from y $180. */
void DartFly(uint16_t obj)
{
    if ((int32_t)rd32(O(obj, 0x1C)) < 0x1C000) wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x800);
    if ((int16_t)rd16(O(obj, 0x14)) < 0x180) return;
    DONE(obj);
}

/* $033EA2. State $C, dying, still, 4 pairs of sparks, 8 apart, every 2 frames (state $E). */
void DartDie(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 0x48), 2);
    wr16(O(obj, 0x4A), 4);
    wr16(O(obj, 0x4C), 8);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $033F06. A spark (Spark160, behind) `dx` from the dart. */
void DartSpark(uint16_t obj, uint16_t slot, uint16_t dx)
{
    wr16(O(slot, 0x10), (uint16_t)(dx + rd16(O(obj, 0x10))));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr32(O(slot, 8), 0xE95DC);
    Spark160(slot);
    wr8(O(slot, 0x20), 0x60);
    wr16(O(slot, 2), rd16(O(slot, 2)) & 0xFEFF);
}

/* $033EBE. State $E, flickering, every 2 frames a pair of sparks +$4C either side, 8 further
 * each time, after the fourth pair, gone. */
void DartBurst(uint16_t obj)
{
    wr16(O(obj, 2), rd16(O(obj, 2)) ^ 0x8000);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    uint16_t slot, type;
    if (FreeSlot28(&slot, &type)) {
        DartSpark(obj, slot, rd16(O(obj, 0x4C)));
        if (FreeSlot28(&slot, &type)) DartSpark(obj, slot, (uint16_t)-rd16(O(obj, 0x4C)));
    }
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (!rd16(O(obj, 0x4A))) { DONE(obj); return; }
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + 8));
    wr16(O(obj, 0x48), 2);
}
