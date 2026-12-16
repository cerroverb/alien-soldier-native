/* Stage 6's boss (type $B4, from $C620), a stomping walker of ten parts (MetaBuild's lists at
 * $34A8C) and two plain sprites, posed by six 8.8 angles at $9400 tweened to the bytes at
 * $3936A by the sequences at $392D2-$39348. It rises out of the ground (the chunks at
 * $393D4), roars, then walks the arena stomping (the feet at $C800 and $C9E0), fires homing
 * shells (type $138) and, dead, tumbles into pieces (type $B8). Plane B's camera follows it.
 * Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define ANGLES 0x9400u              /* 6 entries, an 8.8 angle and its step (two words each) */
#define LEG_B 0x940Cu               /* the entries 3-5, the other leg's */
#define POSES 0x03936Au             /* the poses' angle bytes, 6 each, from the sequences' offsets */
#define OFFSETS 0x034ADAu           /* AnglesTween's offsets, 6 bytes */
#define FOOT_A 0xC800u              /* the feet, the parts 5 and 10 */
#define FOOT_B 0xC9E0u
#define FLOOR 0x14C                 /* a foot's y on the floor */
#define FOOT_ART 0xEB7FEu           /* a foot's art lifted */
#define SPRITE_A 0x420u             /* the two plain sprites after the parts, the one that recoils */
#define SPRITE_B 0x480u             /* and the one the shells come from */
#define TIMER 0x11Cu                /* words of the root's own, a counter, the lifted foot (the */
#define FOOT_UP 0x11Eu              /* fire state), a second counter, a count down by pose, the */
#define TIMER2 0x17Cu               /* pose that began this frame, the bob, the arena x, the */
#define POSE_DOWN 0x17Eu            /* recoil */
#define POSE_NEW 0x1DCu
#define BOB 0x1DEu
#define ARENA_X 0xBCu
#define RECOIL 0x23Cu
#define BOBS 0x03859Cu              /* 4 words, the bob by the frame */
#define LAYOUT_ROW 0x644Au          /* 5 bytes of the stage's chunk map the boss stands out of (inferred) */
#define CHUNKS 0x0393D4u            /* 19 longs, the chunk blocks of the rise, by the frame */
#define GLOW 0x038D0Cu              /* 8 words, the palette's $7E and $FE by the frame */
#define SHELL_ARTS 0x038FECu        /* 8 by 4 words, a shell's attribute, art and size by its angle */
#define SEQ_FIRE_SMOKE 0x0392D2u    /* the pose sequences */
#define SEQ_FIRE_BURST 0x0392D8u
#define SEQ_DROP 0x0392E2u
#define SEQ_ROAR 0x0392ECu
#define SEQ_ROAR_END 0x0392FEu
#define SEQ_STEP 0x039304u
#define SEQ_STEP2 0x039326u
#define SEQ_STEP2_FAST 0x039348u
#define POSE_STAND 0x03936Au        /* 6 angles, standing */
#define POSE_RISE 0x03939Au         /* 6 angles, in the ground */
#define BURST_A 0x039086u           /* 5 words each, the burst's shot and smoke offsets, by the foot */
#define BURST_B 0x039090u

static void next_state(uint16_t obj) { wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2)); }
static void shake(uint16_t a, uint16_t b) { wr16(v_shakeLevelA, a); wr16(v_shakeLevelB, b); }

static void walk_start(uint16_t obj);
static void walk_start_other(uint16_t obj);
static void walk_state(uint16_t obj);
static void step_start(uint16_t obj);
static void step2_start(uint16_t obj);
static void step2_start_fast(uint16_t obj);
static void fire_start(uint16_t obj);
static void rise_start(uint16_t obj);
static void die_start(uint16_t obj);
static void angles_update(uint16_t obj);

/* $038518. Type $B4, the flash's colours, built (+8), the bob (+$1DE, BOBS by the frame) and
 * the arena x (+$BC), dead (v_bossHealth 0 with no flash under way), the fall. Its state (the
 * table at $38576 from $3859C). */
void Stomper(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 44 on entry, 198 on leaving),
     * the bob's move.w (a0,d0.w),$1DE(a5) 22, the state's jump 50 */
    uint32_t c = 12;
    if (rd16(O(obj, 4))) {
        cpu_charge_insn(c + 12 + 20);
        FlashColoursDefault();
        c = 12;
        if (rd16(O(obj, 8))) {
            c += 8 + 16;
            if (bit8(v_flashFlags, 2)) c += 10;
            else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
            else if (c += 8 + 12, !rd16(v_bossHealth)) {
                cpu_charge_insn(c + 10);
                die_start(obj);
                return;
            } else c += 12;
            uint16_t d0 = (uint16_t)(((int16_t)rd16(v_gameFrames) >> 1) & 6);
            wr16(O(obj, BOB), rom16(BOBS + d0));
            wr16(O(obj, ARENA_X), (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10))));
            c += 8 + 4 + 12 + 8 + 8 + 22 + 12 + 12 + 12;
        } else c += 10;
    } else c += 10;
    cpu_charge_insn(c + 12 + 14 + 16 + 8);
    BossState(obj, 0x038576, 0x03859C);
}

/* $0385A4. State 0, the sound queue's countdown 1, every object but the $B4s and $12Cs
 * cleared, state 2 after $80 frames. */
void StomperClear(uint16_t obj)
{
    next_state(obj);
    wr8(v_soundCountdown, 1);
    wr16(O(obj, 8), 1);
    ClearObjectsBut(0xB4, 0x12C);
    wr16(O(obj, 0x48), 0x80);
}

/* $0385CA. State 2, once no job runs and the count is over, the ten parts built (the lists
 * at $34A8C, $34AB8, $34AC4), the root's words at x $200, the feet's flags, the two plain
 * sprites (types $10), its boxes ($1BB4C), its chunks ($3868A), the rise. */
void StomperBuild(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 10, 0x34A8C, 0x34AB8, 0x34AC4, obj);   /* (a4, the object itself) */
    wr16(obj, 0xB4);
    wr16(O(obj, 0x54), 0);
    wr16(O(obj, 0x56), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0xA), 0);
    wr16(O(obj, 2), 0xD00);
    wr16(O(obj, 0x10), 0x200);
    wr16(O(obj, 0x1E2), 0xC100);
    wr16(O(obj, 0x3C2), 0xC100);
    wr16(O(obj, SPRITE_A), 0x10);
    wr16(O(obj, SPRITE_A + 2), 0x8000);
    wr16(O(obj, SPRITE_A + 0xE), 0x6467);
    wr16(O(obj, SPRITE_A + 8), 0x800);
    wr16(O(obj, SPRITE_A + 0xA), 0xF4FC);
    wr8(O(obj, SPRITE_A + 0x20), 0x10);
    wr16(O(obj, SPRITE_B), 0x10);
    wr16(O(obj, SPRITE_B + 2), 0xC000);
    wr16(O(obj, SPRITE_B + 0xE), 0xB00);
    wr32(O(obj, SPRITE_B + 8), 0xEB86A);
    wr8(O(obj, SPRITE_B + 0x20), 0x10);
    ObjectsBoxes(0x1BB4C);
    DrawChunks(0x03868Au);
    rise_start(obj);
}

/* (loc_38696, loc_3869E, loc_386A2) Walking on the other foot (+$A 2), on the first (+$A 0),
 * or as it is, state 4 (state $20 with v_bossCounter at 0 or under) for $10 frames, the pose
 * reset, the standing foot the parent and on the floor, the standing angles. */
static void walk_start_other(uint16_t obj)
{
    wr16(O(obj, 0xA), 2);
    walk_state(obj);
}

static void walk_start(uint16_t obj)
{
    wr16(O(obj, 0xA), 0);
    walk_state(obj);
}

static void walk_state(uint16_t obj)
{
    wr16(O(obj, 4), 4);
    if ((int16_t)rd16(v_bossCounter) <= 0) wr16(O(obj, 4), 0x20);
    wr16(O(obj, TIMER), 0x10);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    uint16_t foot = rd16(O(obj, 0xA)) ? FOOT_B : FOOT_A;
    wr16(O(obj, 0x48), foot);
    wr16(O(obj, 0x4A), foot);
    wr16(O(foot, 0x14), FLOOR);
    StomperAnglesSet(obj, POSE_STAND);
    StomperWalk(obj);
}

/* $0386EE. States 4 and $20, in $20, v_bossCounter up $C a frame to $1E0, still until then.
 * The counter, then by the player's side (dx + $28 under 0, the player well to the left, and
 * on frames with bit 15, in the arena's left part, the fire, else, or on an easy game, the
 * next step) a step toward it, 1-2 steps, the slow ones past $1190, else the fast one on a
 * random 0 of 4 or the normal one. */
void StomperWalk(uint16_t obj)
{
    if (rd16(O(obj, 4)) == 0x20) {
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 0xC));
        if ((int16_t)(rd16(v_bossCounter) - 0x1E0) < 0) {
            angles_update(obj);
            return;
        }
        wr16(v_bossCounter, 0x1E0);
    }
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) >= 0) {
        angles_update(obj);
        return;
    }
    uint16_t dx, dy;
    uint32_t one;
    PlayerDistance(obj, &dx, &dy, &one);
    dx = (uint16_t)(dx + 0x28);
    if ((int16_t)dx < 0) {
        if (bit8(v_gameFrames + 1, 7) && (int16_t)(rd16(O(obj, ARENA_X)) - 0x1180) < 0) {
            fire_start(obj);
            return;
        }
    } else if (rd16(v_difficulty) && (rd16(v_random) & 3)) {
        step2_start_fast(obj);
        return;
    }
    wr16(O(obj, TIMER), (uint16_t)((rd16(v_random) & 1) + 1));
    if ((int16_t)(rd16(O(obj, ARENA_X)) - 0x1190) >= 0) {
        step_start(obj);
        return;
    }
    if (!(rd16(v_random) & 3)) step2_start_fast(obj);
    else step2_start(obj);
}

/* (loc_3876C) The angles, then the update. */
static void angles_update(uint16_t obj)
{
    StomperAngles(obj);
    StomperUpdate(obj);
}

/* (loc_38774) The slow step, state 6 from the sequence's third entry. */
static void step_start(uint16_t obj)
{
    wr16(O(obj, 4), 6);
    wr16(O(obj, 0x58), 8);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, POSE_NEW), 0);
    StomperStep(obj);
}

/* A stomp when the sequence reaches `at` or `at2` with a new pose, the shake, the sound $49,
 * v_bossCounter down $80. The counter under 0, or the steps counted and the boss not where it
 * goes on stepping (past `edge` with `past`, before it without), the walk starts again, on the
 * first foot or the other by the entry reached (`other` when the entry `at` facing the first
 * foot means the other). 1 when the walk started. */
static int stomp(uint16_t obj, uint16_t at, uint16_t at2, uint16_t edge, int past, int other)
{
    if (rd16(O(obj, 0x58)) != at && rd16(O(obj, 0x58)) != at2) return 0;
    if (!rd16(O(obj, POSE_NEW))) return 0;
    shake(3, 3);
    QueueSoundUnless2(0x49);
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x80));
    if ((int16_t)rd16(v_bossCounter) >= 0) {
        wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
        if ((int16_t)rd16(O(obj, TIMER)) >= 0) {
            int over = (int16_t)(rd16(O(obj, ARENA_X)) - edge) >= 0;
            if (over == past) return 0;
        }
    }
    uint16_t d0 = rd16(O(obj, 0xA)) ? at2 : at;
    if ((d0 == rd16(O(obj, 0x58))) == other) walk_start_other(obj);
    else walk_start(obj);
    return 1;
}

/* The step's frame, a shell, the sequence `seq`, the standing foot (the other from the
 * sequence's entry `from` to before `to`) the parent and on the floor, the update. */
static void step_frame(uint16_t obj, uint32_t seq, uint16_t from, uint16_t to)
{
    StomperShot(obj);
    StomperPose(obj, seq);
    uint16_t a0 = FOOT_A, a1 = FOOT_B;
    if (rd16(O(obj, 0xA))) { a0 = FOOT_B; a1 = FOOT_A; }
    if ((int16_t)(rd16(O(obj, 0x58)) - from) >= 0 && (int16_t)(rd16(O(obj, 0x58)) - to) < 0) { uint16_t t = a0; a0 = a1; a1 = t; }
    wr16(O(obj, 0x48), a0);
    wr16(O(obj, 0x4A), a0);
    wr16(O(a0, 0x14), FLOOR);
    StomperUpdate(obj);
}

/* $03878A. State 6, the slow step (the sequence at $39304), a stomp at its entries 8 and
 * $18, walking on again past $11A0 or when counted out, the shells. */
void StomperStep(uint16_t obj)
{
    if (stomp(obj, 8, 0x18, 0x11A0, 1, 0)) return;
    step_frame(obj, SEQ_STEP, 5, 0x18);
}

/* (loc_38826, loc_38834) The fast step (state $1C, 8 frames) or the normal one (state 8),
 * the pose reset. */
static void step2_start_fast(uint16_t obj)
{
    wr16(O(obj, 4), 0x1C);
    wr16(O(obj, TIMER), 8);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    StomperStep2(obj);
}

static void step2_start(uint16_t obj)
{
    wr16(O(obj, 4), 8);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    StomperStep2(obj);
}

/* $038844. States 8 and $1C, the step (the sequence at $39326 in state 8, the faster one at
 * $39348 in $1C), a stomp at its entries $10 and $20, walking on again before $1220 or when
 * counted out, the shells. */
void StomperStep2(uint16_t obj)
{
    if (stomp(obj, 0x10, 0x20, 0x1220, 0, 1)) return;
    step_frame(obj, rd16(O(obj, 4)) == 8 ? SEQ_STEP2 : SEQ_STEP2_FAST, 0x10, 0x20);
}

/* (loc_388F0) The fire, state $1E, the pose reset, the standing foot the parent (the other
 * kept), the side a random bit, $38 frames. Never ran. */
static void fire_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x1E);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, POSE_NEW), 0);
    uint16_t d0 = FOOT_A, d1 = FOOT_B;
    if (rd16(O(obj, 0xA))) { d0 = FOOT_B; d1 = FOOT_A; }
    wr16(O(obj, 0x48), d0);
    wr16(O(obj, 0x4A), d0);
    wr16(O(obj, FOOT_UP), d1);
    wr16(O(obj, TIMER), rd16(v_random) & 1);
    wr16(O(obj, TIMER2), 0x38);
    StomperFire(obj);
}

/* $038932. State $1E, for the count, v_bossCounter up 6 a frame to $1E0, the smoke and the
 * pose, then v_bossCounter down $E a frame, the bursts and the pose, until it runs out, the
 * walk. The update, the standing foot's art lifted, the other on the floor. Never ran. */
void StomperFire(uint16_t obj)
{
    uint32_t a4 = rd16(O(obj, TIMER)) ? BURST_A : BURST_B;
    wr16(O(obj, TIMER2), (uint16_t)(rd16(O(obj, TIMER2)) - 1));
    if ((int16_t)rd16(O(obj, TIMER2)) >= 0) {
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 6));
        if ((int16_t)(rd16(v_bossCounter) - 0x1E0) >= 0) wr16(v_bossCounter, 0x1E0);
        StomperPose(obj, SEQ_FIRE_SMOKE);
        StomperSmoke(obj, a4);
    } else {
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0xE));
        if ((int16_t)rd16(v_bossCounter) < 0) {
            walk_state(obj);
            return;
        }
        StomperPose(obj, SEQ_FIRE_BURST);
        StomperBurst(obj, a4);
    }
    StomperUpdate(obj);
    wr32(O(rd16(O(obj, 0x48)), 8), FOOT_ART);
    wr16(O(rd16(O(obj, FOOT_UP)), 0x14), FLOOR);
}

/* (loc_389A2) The rise, state $10 at ($196, $60), the root its own parent, the angles of the
 * ground pose, the layout's row, state $12. */
static void rise_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x10);
    wr16(O(obj, 0x10), 0x196);
    wr16(O(obj, 0x14), 0x60);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    StomperAnglesSet(obj, POSE_RISE);
    StomperLayoutRow();
    StomperRiseStart(obj);
}

/* $0389CA. State $10, state $12 for $30 frames, the angles and the update. */
void StomperRiseStart(uint16_t obj)
{
    next_state(obj);
    wr16(O(obj, TIMER), 0x30);
    angles_update(obj);
}

/* $0389DC. State $12, the counter, the ground's chunks by it less $10, then state $14. */
void StomperRise(uint16_t obj)
{
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) < 0) {
        next_state(obj);
        StomperDrop(obj);
        return;
    }
    StomperChunks((uint16_t)(rd16(O(obj, TIMER)) - 0x10));
    angles_update(obj);
}

/* $0389F4. State $14, the fall $4000 a frame with the drop sequence until the part 10 is on
 * the floor, then the landing, state $16. */
void StomperDrop(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if ((int16_t)(rd16(O(obj, 0x3D4)) - FLOOR) < 0) {
        StomperPose(obj, SEQ_DROP);
        StomperUpdate(obj);
        return;
    }
    next_state(obj);
    StomperLanded(obj);
    wr16(O(obj, TIMER), 0);
    StomperRoar(obj);
}

/* $038A1E. State $16, the roar's sequence, at its end, the sound $4E and the sequence of its
 * end, at that one's end, state $18 for $30 frames with the root its own parent and the
 * standing angles. The feet's arts lifted (on the object the update leaves in a0). */
void StomperRoar(uint16_t obj)
{
    uint32_t seq;
    if (rd16(O(obj, TIMER))) {
        if ((int16_t)rd16(O(obj, 0x58)) < 0) {
            next_state(obj);
            wr16(O(obj, 0x4A), obj);
            wr16(O(obj, TIMER), 0x30);
            StomperAnglesSet(obj, POSE_STAND);
            StomperRoarWait(obj);
            return;
        }
        seq = SEQ_ROAR_END;
    } else if ((int16_t)rd16(O(obj, 0x58)) >= 0) {
        seq = SEQ_ROAR;
    } else {
        wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) + 1));
        wr16(O(obj, 0x58), 0);
        wr16(O(obj, 0xC), 0xFFFF);
        QueueSoundUnless2(0x4E);
        seq = SEQ_ROAR_END;
    }
    StomperPose(obj, seq);
    uint16_t a0 = StomperUpdate(obj);
    wr32(O(a0, 0x1E8), FOOT_ART);
    wr32(O(a0, 0x3C8), FOOT_ART);
}

/* $038A8C. State $18, the counter, then the message 0, the sound $8A, state $1A. */
void StomperRoarWait(uint16_t obj)
{
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) >= 0) {
        angles_update(obj);
        return;
    }
    next_state(obj);
    MessageStart(0);
    QueueSoundUnless1(0x8A);
    StomperIntro(obj);
}

/* $038AB0. State $1A, until the stage timer ends, then the flash flags cleared, the camera's
 * least x $A0 back, the walk. */
void StomperIntro(uint16_t obj)
{
    if (rd16(v_stageTimer)) {
        angles_update(obj);
        return;
    }
    wr8(v_flashFlags, 0);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0xA0));
    walk_start(obj);
}

/* (loc_38ACC) Dead, the sound $AC, the timer stopped, state $A, the flash flags 2, not built,
 * the spawn delay 4, the shake 8, every object harmless, thrown $20000 a frame (left from x
 * $120) and up $10000, one bounce (+$48 -1), the parts 1-10 drawn become pieces (type $B8),
 * the others are freed, the plain sprites' flags 4. */
static void die_start(uint16_t obj)
{
    QueueSoundUnless2(0xAC);
    set8(v_timerStop, 0);
    wr16(O(obj, 4), 0xA);
    wr8(v_flashFlags, 2);
    wr16(O(obj, 8), 0);
    wr16(v_spawnDelay, 4);
    shake(8, 8);
    ObjectsHarmless();
    wr32(O(obj, 0x18), 0x20000);
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x120) >= 0) wr32(O(obj, 0x18), 0xFFFE0000);
    wr32(O(obj, 0x1C), 0xFFFF0000);
    wr16(O(obj, 0x48), 0xFFFF);
    uint16_t a0 = 0xC680;
    for (int i = 0; i < 10; i++) {
        if (bit8(O(a0, 2), 7)) {
            wr16(a0, 0xB8);
            wr16(O(a0, 4), 0);
        } else {
            set8(O(a0, 2), 4);
        }
        a0 = O(a0, 0x60);
    }
    wr16(O(obj, SPRITE_A + 2), 4);
    wr16(O(obj, SPRITE_B + 2), 4);
    StomperDie(obj);
}

/* $038B5C. State $A, the fall $3000 a frame, down past $142, the shake 6 and the bounce (the
 * speed halved, up $22000), then state $C for $A0 frames with no speed. Plane B's camera. */
void StomperDie(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 && (int16_t)(rd16(O(obj, 0x14)) - 0x142) >= 0) {
        shake(6, 6);
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + 1));
        if (rd16(O(obj, 0x48))) {
            next_state(obj);
            wr32(O(obj, 0x18), 0);
            wr32(O(obj, 0x1C), 0);
            wr16(O(obj, 0x48), 0xA0);
        } else {
            wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
            wr32(O(obj, 0x1C), 0xFFFDE000);
        }
    }
    StomperCamB(obj);
}

/* $038BA6. Plane B's camera on the boss, x $CC less its x, y its y plus $3E. */
void StomperCamB(uint16_t obj)
{
    wr16(v_camBX, (uint16_t)(0xCC - rd16(O(obj, 0x10))));
    wr16(v_camBY, (uint16_t)(rd16(O(obj, 0x14)) + 0x3E));
}

/* (loc_38BCE) The death's debris, plane B's camera (its y -$30 on even frames under $40 of
 * the count), the shake 2, a piece of debris (the list at $2ABF0, or on frames without bit
 * 1 the one at $2AD28 thrown up $2E000) at a random spot from (-$3C, -$34) by $3C, the sound
 * $BB every 8 frames. d2, the random x. */
static void death_debris(uint16_t obj)
{
    StomperCamB(obj);
    if ((int16_t)(rd16(O(obj, 0x48)) - 0x40) < 0 && !bit8(v_gameFrames + 1, 0)) wr16(v_camBY, 0xFFD0);
    shake(2, 2);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    uint32_t list = 0x02ABF0u;
    if (!bit8(v_gameFrames + 1, 1)) {
        list = 0x02AD28u;
        wr32(O(slot, 0x1C), 0xFFFD2000);
    }
    SpawnEffectA4(slot, list);
    wr8(O(slot, 0x20), 0);
    uint16_t d0 = (uint16_t)(rd16(O(obj, 0x10)) - 0x3C), d1 = (uint16_t)(rd16(O(obj, 0x14)) - 0x34);
    uint16_t d2 = rd8(v_random) & 0x3C, d3 = rd8(v_random + 1) & 0x3C;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    wr16(O(slot, 0x10), (uint16_t)(d0 + d2));
    wr16(O(slot, 0x14), (uint16_t)(d1 + d3));
    if (rd16(v_gameFrames) & 7) return;
    QueueSoundUnless2(0xBB);
}

/* $038BC0. State $C, the counter, then state $E with the tint at 0, the debris. */
void StomperDeathDebris(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        next_state(obj);
        wr16(O(obj, 6), 0);
    }
    death_debris(obj);
}

/* $038C66. State $E, the palette tinted by +6, up a frame, with the debris, at $F, state $22
 * for 8 frames, plane B's camera y -$30, plane A's scroll mode 4, every object but the $B4s
 * and $12Cs cleared, the type $354 object at $C680 at (-$18, -$10) from the boss. */
void StomperDeathFade(uint16_t obj)
{
    StomperTint(obj);
    wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) + 1));
    if ((int16_t)(rd16(O(obj, 6)) - 0xF) < 0) {
        death_debris(obj);
        return;
    }
    wr16(O(obj, 4), 0x22);
    wr16(O(obj, 0x48), 8);
    wr16(v_camBY, 0xFFD0);
    wr8(v_scrollModeA, 4);
    ClearObjectsBut(0xB4, 0x12C);
    Object354At(obj);
    uint16_t a0 = 0xC680;   /* (a0, the object Object354At made) */
    wr16(O(a0, 0x10), (uint16_t)(rd16(O(obj, 0x10)) - 0x18));
    wr16(O(a0, 0x14), (uint16_t)(rd16(O(obj, 0x14)) - 0x10));
}

/* $038CBE. State $22, the counter, then state $24 for $C0 frames, the tint. */
void StomperFadeOut(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        next_state(obj);
        wr16(O(obj, 0x48), 0xC0);
    }
    StomperTint(obj);
}

/* $038CD2. State $24, the counter, then the object freed, the tint down a frame to 0. */
void StomperGone(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        set8(O(obj, 2), 4);
        return;
    }
    wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) - 1));
    if ((int16_t)rd16(O(obj, 6)) >= 0) StomperTint(obj);
}

/* $038CEA. The palette tinted by +6. */
void StomperTint(uint16_t obj)
{
    TintPalette(rd16(O(obj, 6)));
}

/* $038CF4. The palette's colours $7E and $FE from the glow's words by the frame. */
void StomperGlow(uint16_t obj)
{
    (void)obj;
    uint16_t d0 = (uint16_t)(((int16_t)rd16(v_gameFrames) >> 2) & 0xE);
    d0 = rom16(GLOW + d0);
    wr16(v_palette + 0x7E, d0);
    wr16(v_palette + 0xFE, d0);
}

/* $038D1C. Landed, no fall, the first foot the parent and on the floor, the pose reset, the
 * shake 5, the sound $DA. */
void StomperLanded(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 0x4A), FOOT_A);
    wr16(O(obj, 0x1F4), FLOOR);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    shake(5, 5);
    QueueSoundUnless2(0xDA);
}

/* $038D4C. The plain sprites placed, the second at (-$10, $18 + the bob) from the root, its
 * y $13C at most, the first at (-$44 + the recoil, -$2C + the bob), the recoil down 4 a frame
 * (never ran). Plane B's camera on the boss, its y with the bob, kept in bounds. */
void StomperSprites(uint16_t obj)
{
    uint16_t d1 = rd16(O(obj, BOB));
    wr16(O(obj, SPRITE_B + 0x10), rd16(O(obj, 0x10)));
    wr16(O(obj, SPRITE_B + 0x14), rd16(O(obj, 0x14)));
    wr16(O(obj, SPRITE_B + 0x10), (uint16_t)(rd16(O(obj, SPRITE_B + 0x10)) - 0x10));
    wr16(O(obj, SPRITE_B + 0x14), (uint16_t)(rd16(O(obj, SPRITE_B + 0x14)) + 0x18));
    wr16(O(obj, SPRITE_B + 0x14), (uint16_t)(rd16(O(obj, SPRITE_B + 0x14)) + d1));
    if ((int16_t)(rd16(O(obj, SPRITE_B + 0x14)) - 0x13C) >= 0) wr16(O(obj, SPRITE_B + 0x14), 0x13C);
    uint16_t d0 = rd16(O(obj, RECOIL));
    if (d0) {
        d0 = (uint16_t)(d0 - 4);
        if ((int16_t)d0 < 0) d0 = 0;
    }
    wr16(O(obj, RECOIL), d0);
    d0 = (uint16_t)(d0 + rd16(O(obj, 0x10)) - 0x44);
    wr16(O(obj, SPRITE_A + 0x10), d0);
    wr16(O(obj, SPRITE_A + 0x14), rd16(O(obj, 0x14)));
    wr16(O(obj, SPRITE_A + 0x14), (uint16_t)(rd16(O(obj, SPRITE_A + 0x14)) - 0x2C));
    wr16(O(obj, SPRITE_A + 0x14), (uint16_t)(rd16(O(obj, SPRITE_A + 0x14)) + d1));
    wr16(v_camBX, (uint16_t)(0xCC - rd16(O(obj, 0x10))));
    d1 = (uint16_t)(d1 + rd16(O(obj, 0x14)) + 0x3E);
    wr16(v_camBY, d1);
    CameraBClamp();
}

/* (loc_38DC4) Every 8 frames, a puff of smoke (the list at $2AD28) at ($14, -$30) from the
 * root, rising 2 a frame. -> a0, the slot found, or the last looked at */
static uint16_t smoke_puff(uint16_t obj, uint16_t a0)
{
    if (rd16(v_gameFrames) & 7) return a0;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return slot;
    SpawnEffectA4(slot, 0x02AD28u);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + 0x14));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) - 0x30));
    wr8(O(slot, 0x20), 4);
    wr16(O(slot, 0x18), 2);
    return slot;
}

/* $038E08. The ten parts placed and on screen, the plain sprites, the glow, the smoke.
 * -> a0, the root's +$48 (MetaScreen's), or the smoke's slot */
uint16_t StomperUpdate(uint16_t obj)
{
    MetaUpdate(obj, 9);
    StomperSprites(obj);
    StomperGlow(obj);
    return smoke_puff(obj, rd16(O(obj, 0x48)));
}

/* $038E1C. Every $20 frames of the even $100s (past $1190 on an easy game, never ran), a
 * shell (type $138) in one of the 4 slots from $D880, at ($C, -$30) from the second sprite,
 * aimed up ($180), the sound $4A. */
void StomperShot(uint16_t obj)
{
    if (!rd16(v_difficulty) && (int16_t)(rd16(O(obj, ARENA_X)) - 0x1190) < 0) return;
    uint16_t d0 = rd16(v_gameFrames);
    if (d0 & 0x100) return;
    if (d0 & 0x1F) return;
    uint16_t slot = 0xD880, type;
    if (!FreeSlot4(&slot, &type)) return;
    wr16(slot, 0x138);
    wr16(O(slot, 2), 0x8D00);
    wr8(O(slot, 0x21), 0xC0);
    wr8(O(slot, 0x23), 8);
    wr32(O(slot, 0x2C), 0xFC04FC04);
    wr32(O(slot, 0x28), 0xF808F808);
    wr8(O(slot, 0x20), 8);
    wr16(O(slot, 0x26), 0x14);
    wr16(O(slot, 0x10), rd16(O(obj, SPRITE_B + 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, SPRITE_B + 0x14)));
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + 0xC));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) - 0x30));
    wr16(O(slot, 0x56), 0x180);
    QueueSoundUnless2(0x4A);
}

/* a speed (+$18 or +$1C) eased toward `to` (the sine times 16), by `step` (the sine halved)
 * while short of it, else set to it, `unsigned_cmp` for the 68k's bcs on the x */
static void ease_speed(uint16_t at, int32_t to, int32_t step, int unsigned_cmp)
{
    int32_t v = (int32_t)rd32(at);
    int reached;
    if (to < 0) reached = to - v >= 0;
    else if (unsigned_cmp) reached = (uint32_t)to < (uint32_t)v;
    else reached = to - v < 0;
    if (reached) wr32(at, (uint32_t)to);
    else wr32(at, (uint32_t)(v + step));
}

/* $038EA2. Type $138, the shell, in a tile, hit (bit 7 of +$22), with the spawn delay over
 * or +$24 under 0, it bursts (its speeds reversed, the art $E9584, a spark $88). Else its
 * attribute, art and size by its angle (8 of them, mirrored from the half turn), a trail of
 * smoke (the list at $2AD6C) every 4 frames thrown back by four times its speed and moving at
 * a quarter (an eighth, down) of it, its speeds eased toward 16 times its angle's sines, by
 * half of them a frame, its angle turned 4 toward the player's. d2, the angle's difference. */
void StomperShell(uint16_t obj)
{
    uint16_t x = 0, y = 0, word;
    int burst = TileNear(obj, &x, &y, &word) != 0;
    if (!burst) burst = bit8(O(obj, 0x22), 7) || (int16_t)rd16(v_spawnDelay) >= 0 || (int16_t)rd16(O(obj, 0x24)) < 0;
    if (burst) {
        wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
        wr32(O(obj, 0x1C), (uint32_t)-(int32_t)rd32(O(obj, 0x1C)));
        wr32(O(obj, 8), 0xE9584);
        Spark88Self(obj);
        return;
    }
    uint16_t d1 = (uint16_t)(rd16(O(obj, 0x56)) - 0x10);
    uint16_t d0 = (uint16_t)(((int16_t)d1 >> 2) & 0x38);
    wr16(O(obj, 0xE), rom16(SHELL_ARTS + d0));
    wr16(O(obj, 8), rom16(SHELL_ARTS + d0 + 2));
    wr16(O(obj, 0xA), rom16(SHELL_ARTS + d0 + 4));
    d1 &= 0x1FE;
    if ((int16_t)(d1 - 0x100) >= 0) wr16(O(obj, 0xE), rd16(O(obj, 0xE)) ^ 0x1800);
    if (!(rd16(v_gameFrames) & 3)) {
        uint16_t slot, type;
        if (FreeSlot28(&slot, &type)) {
            SpawnEffectA4(slot, 0x02AD6Cu);
            wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
            wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
            int32_t v = -((int32_t)rd32(O(obj, 0x18)) << 2);
            wr32(O(slot, 0x10), rd32(O(slot, 0x10)) + (uint32_t)v);
            wr32(O(slot, 0x18), (uint32_t)(v >> 2));
            v = -((int32_t)rd32(O(obj, 0x1C)) << 2);
            wr32(O(slot, 0x14), rd32(O(slot, 0x14)) + (uint32_t)v);
            wr32(O(slot, 0x1C), (uint32_t)(v >> 3));
        }
    }
    int32_t sy = (int16_t)rom16(0x01B514u + (uint32_t)(int32_t)(int16_t)(uint16_t)(d1 - 0x80));
    int32_t sx = (int16_t)rom16(0x01B514u + d1);
    ease_speed(O(obj, 0x1C), sy << 4, sy >> 1, 0);
    ease_speed(O(obj, 0x18), sx << 4, sx >> 1, 1);
    reg_d2 = (uint32_t)(sx << 4);
    uint32_t a0, dyl = 0;
    uint16_t d2 = (uint16_t)(AngleToPlayer(obj, &dyl, &a0) - rd16(O(obj, 0x56)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    int up;
    if ((int16_t)d2 < 0) up = (int16_t)(d2 - 0xFF00) < 0;
    else up = (int16_t)(d2 - 0x100) < 0;
    wr16(O(obj, 0x56), (uint16_t)(rd16(O(obj, 0x56)) + (up ? 4 : -4)) & 0x1FE);
}

/* $03902C. Every 4 frames of the fire, the recoil $14, a type $50 shot from the table a4
 * (its three words, the angle and the offsets) and the sound $BB, then a type $54 shot (the
 * two words after) rising 1 a frame and moving at a random 0-$1FFFE plus $28000. d2, the
 * table's last word. Never ran. */
void StomperBurst(uint16_t obj, uint32_t table)
{
    if (rd16(v_gameFrames) & 3) return;
    wr16(O(obj, RECOIL), 0x14);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    uint16_t d0 = rom16(table), d1 = rom16(table + 2), d2 = rom16(table + 4);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    SpawnShot50(slot, obj, d0, d1, d2);
    QueueSoundUnless2(0xBB);
    if (!FreeSlot28(&slot, &type)) return;
    wr16(O(slot, 0x1C), 1);
    wr32(O(slot, 0x18), ((uint32_t)rd16(v_random) << 1) + 0x28000u);
    d1 = rom16(table + 6);
    d2 = rom16(table + 8);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    SpawnShot54(slot, obj, d1, d2);
}

/* $03909A. On even frames of the fire, a puff of smoke (the list at $2AD6C) at the table
 * a4's offsets (its second and third words) from the root, each by a random -4 to 3, rising
 * $4000 a frame. d2, the y. Never ran. */
void StomperSmoke(uint16_t obj, uint32_t table)
{
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    uint16_t d1 = (uint16_t)((rd8(v_random) & 7) - 4), d2 = (uint16_t)((rd8(v_random + 1) & 7) - 4);
    d1 = (uint16_t)(d1 + rom16(table + 2) + rd16(O(obj, 0x10)));
    d2 = (uint16_t)(d2 + rom16(table + 4) + rd16(O(obj, 0x14)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    wr16(O(slot, 0x10), d1);
    wr16(O(slot, 0x14), d2);
    SpawnEffectA4(slot, 0x02AD6Cu);
    wr32(O(slot, 0x1C), 0xFFFFC000);
}

/* $0390F0. Type $B8, a piece of the dead boss, the random seed stepped. New (+4 0), drawn
 * behind (in front without rotated arts), one bounce, a random angle, thrown. Else its spin
 * (+$54) eased toward 1 or -1 every other frame, the fall $4000 a frame, down past $140 with
 * the bounce left, thrown again, up $31000 and a random -$38000 to -$30000 across, its spin
 * 8 the way it goes. Its art from its rotated arts (+$4C) by its angle, the half turn
 * mirrored. */
void StomperPiece(uint16_t obj)
{
    Random();
    int throw;
    if (!rd16(O(obj, 4))) {
        next_state(obj);
        wr16(O(obj, 2), 0xCF00);
        if (!rd32(O(obj, 0x4C))) wr16(O(obj, 2), 0x8F00);
        wr16(O(obj, 0x48), 1);
        wr16(O(obj, 0x56), rd16(v_random + 2));
        throw = 1;
    } else {
        if (bit8(v_gameFrames + 1, 0)) {
            uint16_t spin = rd16(O(obj, 0x54));
            if ((int16_t)spin < 0) {
                if (spin != 0xFFFF) wr16(O(obj, 0x54), (uint16_t)(spin + 1));
            } else if (spin != 1) {
                wr16(O(obj, 0x54), (uint16_t)(spin - 1));
            }
        }
        wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
        throw = (int32_t)rd32(O(obj, 0x1C)) >= 0 && rd16(O(obj, 0x48)) && (int16_t)(rd16(O(obj, 0x14)) - 0x140) >= 0;
        if (throw) wr16(O(obj, 0x48), 0);
    }
    if (throw) {
        wr32(O(obj, 0x1C), 0xFFFCF000);
        uint32_t d0 = ((uint32_t)(rd16(v_random) & 7) << 16) - 0x38000u;
        wr32(O(obj, 0x18), d0);
        if ((int16_t)rd16(O(obj, 0x18)) < 0) wr16(O(obj, 0x54), 0xFFF8);
        else wr16(O(obj, 0x54), 8);
    }
    uint32_t arts = rd32(O(obj, 0x4C));
    if (!arts) return;
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) & 0xE7FF);
    uint16_t d0 = (uint16_t)(rd16(O(obj, 0x56)) + rd16(O(obj, 0x54)));
    wr16(O(obj, 0x56), d0);
    d0 &= 0x2C;
    if ((int16_t)(d0 - 0x20) >= 0) set8(O(obj, 0xE), 3);
    d0 &= 0x1C;
    wr32(O(obj, 8), rom32(arts + d0));
}

/* $0391CC. The pose, with no hold left (+$C), the next entry of the sequence a1 from +$58
 * (a word $FFFE, the end, +$58 left so, $FFFF, from the start, else the hold (high byte,
 * signed, added to the tween's frames) and the tween's frames (low), the pose's offset next),
 * the pose tweened, +$17E down and +$1DC up, with a hold left, it is counted and the angles
 * stepped. Then the angles. */
void StomperPose(uint16_t obj, uint32_t seq)
{
    wr16(O(obj, POSE_NEW), 0);
    int step_angles = 1;
    if ((int16_t)rd16(O(obj, 0xC)) < 0) {
        for (;;) {
            uint16_t d0 = rd16(O(obj, 0x58));
            if ((int16_t)d0 < 0) { step_angles = 0; break; }
            uint16_t d3 = rom16(seq + d0);
            if (d3 == 0xFFFE) {
                wr16(O(obj, 0x58), d3);
                return;
            }
            if (d3 == 0xFFFF) {
                wr16(O(obj, 0x58), 0);
                continue;
            }
            wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 4));
            wr16(O(obj, POSE_DOWN), (uint16_t)(rd16(O(obj, POSE_DOWN)) - 1));
            wr16(O(obj, POSE_NEW), (uint16_t)(rd16(O(obj, POSE_NEW)) + 1));
            wr16(v_scratch, d3);
            d3 &= 0xFF;
            uint32_t a0 = POSES + (uint32_t)(int32_t)(int16_t)rom16(seq + d0 + 2);
            StomperTween(obj, a0, d3);
            uint16_t d1 = (uint16_t)(int16_t)(int8_t)rd8(v_scratch);
            wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) + d1));
            if ((int16_t)rd16(O(obj, 0xC)) < 0) step_angles = 0;
            break;
        }
    }
    if (step_angles) {
        wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
        AnglesStep(ANGLES, 5);
    }
    StomperAngles(obj);
}

/* $03923E. The parts' angles (+$56) from the entries' whole bytes (doubled to $1FE), the
 * parts 1-2 the first entry, 3-4 the second on it, 5 the third on that, the parts 6-10 the
 * same from the other three entries (the legs swapped by +$A). */
void StomperAngles(uint16_t obj)
{
    uint16_t a0 = ANGLES, a1 = LEG_B;
    if (rd16(O(obj, 0xA))) { a0 = LEG_B; a1 = ANGLES; }
    uint16_t d0 = (uint16_t)(rd8(a0) << 1) & 0x1FE;
    wr16(O(obj, 0xB6), d0);
    wr16(O(obj, 0x116), d0);
    uint16_t d1 = (uint16_t)((uint16_t)(rd8(O(a0, 4)) << 1) + d0) & 0x1FE;
    wr16(O(obj, 0x176), d1);
    wr16(O(obj, 0x1D6), d1);
    d0 = (uint16_t)((uint16_t)(rd8(O(a0, 8)) << 1) + d1) & 0x1FE;
    wr16(O(obj, 0x236), d0);
    d0 = (uint16_t)(rd8(a1) << 1) & 0x1FE;
    wr16(O(obj, 0x296), d0);
    wr16(O(obj, 0x2F6), d0);
    d1 = (uint16_t)((uint16_t)(rd8(O(a1, 4)) << 1) + d0) & 0x1FE;
    wr16(O(obj, 0x356), d1);
    wr16(O(obj, 0x3B6), d1);
    d0 = (uint16_t)((uint16_t)(rd8(O(a1, 8)) << 1) + d1) & 0x1FE;
    wr16(O(obj, 0x416), d0);
}

/* $0392B0. The six angles tweened to the pose at a0 (its offsets at $34ADA) in d3 frames, d3
 * kept in +$C. */
void StomperTween(uint16_t obj, uint32_t pose, uint16_t frames)
{
    wr16(O(obj, 0xC), frames);
    AnglesTween(pose, OFFSETS, ANGLES, frames, 5);
}

/* $0392C6. The six angles set from the bytes at a0. */
void StomperAnglesSet(uint16_t obj, uint32_t pose)
{
    (void)obj;
    AnglesSet(pose, ANGLES, 5);
}

/* $0393A6. Five bytes of the layout's row at $644A, $C5, then $CE four times. */
void StomperLayoutRow(void)
{
    wr8(LAYOUT_ROW, 0xC5);
    for (uint16_t i = 1; i < 5; i++) wr8((uint16_t)(LAYOUT_ROW + i), 0xCE);
}

/* $0393BE. The rise's chunks, the block d0 of 19 drawn (none out of them). */
void StomperChunks(uint16_t index)
{
    uint16_t d0 = (uint16_t)(index << 2);
    if ((int16_t)d0 < 0) return;
    if ((int16_t)(d0 - 0x4C) >= 0) return;
    DrawChunks(rom32(CHUNKS + d0));
}
