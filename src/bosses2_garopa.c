/* Wolf Garopa (stage 22's boss, object type $3E8 at $C620, $04F8F0-$050E5D, the runs of stages
 * 20 and 21 reach it), a wolf of 24 metasprite parts (the slots after it, placed by the shared
 * code at $343CE from the values at $9400 that its scripts animate), a shoulder (+$960) carrying
 * a cannon (+$A20) that turns toward the player and fires a beam (+$B40), its head (+$9C0),
 * nose (+$A80) and jaw (+$AE0), it walks after a target x, jumps, bites, and opens the doors of
 * its stage. The objects of its stage, $050AF0-$050E3B, type $408 a falling rock that can be
 * shot, $418 a door that pushes the player back, $420 a scrolling piece. Their comparisons
 * follow the 68k's flags, "cmp, bpl" tests the sign of the difference, not a signed order.
 * Alien Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define PLAYER 0xA400u              /* the player object, x at +$10, y at +$14 */
#define SINE 0x01B514u
#define BOSS 0xC620u                /* the boss's slot */
#define ANIM 0x9400u                /* 19 entries of a value (a byte, high) and its delta (words) */
#define DOOR_OPEN 0x9DBAu           /* byte, a door of the stage was opened */
#define PLAYER_LAYER 0xA420u        /* byte, the player object's +$20 */
#define DOOR 0xDC40u                /* type $418's slot, and the piece's ($420) */
#define DOOR_PIECE 0xDB20u
#define NOSE_COLOUR 0xE37Eu         /* palette line 1's last colour */
#define LINE1 0xE362u               /* palette line 1 from its colour 1 */
/* the boss's slot keeps its state in the parts' spare words, named by offset from it */
#define TIMER 0x11Cu                /* words, a counter, and a second */
#define TIMER2 0x11Eu
#define FOOT1_ANGLE 0xB6u           /* the four leg roots' angles */
#define FOOT2_ANGLE 0x116u
#define FOOT3_ANGLE 0x176u
#define FOOT4_ANGLE 0x1D6u
#define SCRIPT_FLAGS 0x23Eu         /* byte, the script's $80 entries, bit 7 a step, 6 a roar,
                                       3 a foot down (bits 0-1 which), 2 a jump */
#define SCRIPT_STEPS 0x29Cu         /* word, the frames of the script run */
#define SCRIPT 0x2FCu               /* long, the walking script */
#define PHASE 0x35Cu                /* word, the body's phase (the words at $4FE72) */
#define BODY_X 0x35Eu               /* words, the body's position, kept */
#define BODY_Y 0x3BCu
#define WALK_FLAGS 0x41Cu           /* byte, bit 0 at the target x, 1 a jump ahead, 2 the far jump */
#define TARGET_X 0x47Cu             /* word */
#define FIRE_WAIT 0x4DCu            /* words, frames to the beam (negative, firing), the shots left */
#define SHOTS_LEFT 0x4DEu
#define RECOIL 0x53Cu               /* words, the cannon's recoil, the head's angle to turn to */
#define HEAD_AIM 0x53Eu
#define SMOKE 0x5FCu                /* words, frames of smoke, the tint's steps left */
#define TINT 0x5FEu
#define TINT_WHICH 0x65Cu           /* word, the tint's colour bits, byte +$65E, bit 3 the beam grows */
#define BEAM_FLAGS 0x65Eu
#define BEAM 0x6BCu                 /* word, the beam's length */
#define FOOT_Y 0x734u               /* the third foot's y */
#define SHOULDER 0x960u             /* type $10 */
#define HEAD 0x9C0u                 /* type $10, its angle at +$56 */
#define CANNON 0xA20u               /* type $10, its angle at +$56 */
#define NOSE 0xA80u                 /* type $10 */
#define JAW 0xAE0u                  /* type $10 */
#define BEAM_OBJ 0xB40u             /* type $10 */
#define STATES 0x04F930u            /* by +4, words from $4F956 */
#define PHASES 0x04FE72u            /* by PHASE, words from $4FE82 */
#define FEET 0x04FFA8u              /* the four feet's slots */
#define FRAMES 0x0508A2u            /* the scripts' frames, 19 bytes each, after the base bytes */
#define CANNON_TABLE 0x050586u      /* the cannon's pictures by quarters */
#define CHUNK_LISTS 0x0505AAu       /* the stage's chunk lists by the frame */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static int16_t sine(int16_t at) { return (int16_t)rom16(SINE + (uint32_t)(int32_t)at); }
static void d2_w(uint16_t v) { reg_d2 = (reg_d2 & 0xFFFF0000u) | v; }   /* move.w ...,d2 */
static uint16_t part(uint16_t obj, uint16_t off) { return (uint16_t)(obj + off); }

/* the N flag of a word compare (cmp.w b,a, a - b) */
static int minus(uint16_t a, uint16_t b) { return (int16_t)(uint16_t)(a - b) < 0; }

/* (loc_50B28, in GaropaRock's routine) bounced up into a spark */
static void rock_spark(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), (uint32_t)-rd32((uint16_t)(obj + 0x1C)));
    wr32((uint16_t)(obj + 8), 0x0E95A4);
    Spark160Self(obj);
}

/* $050AF0. Type $408, a rock, once the spawns stop (v_spawnDelay not negative) or when it is
 * struck, it breaks (sub_2BCFE) and flies left, or is deleted at random, when hit it bounces
 * back as a spark, out of x $78-$287 or above y $98 deleted, at y $150 it bounces with a sound. */
void GaropaRock(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) < 0) {
        if (!bit8((uint16_t)(obj + 0x22), 7)) {
            uint16_t x = w(obj, 0x10);
            if (minus(x, 0x78) || !minus(x, 0x288) || minus(w(obj, 0x14), 0x98)) {
                set8((uint16_t)(obj + 2), 4);
                return;
            }
            if (minus(w(obj, 0x14), 0x150)) return;
            QueueSoundUnless2(0x37);
            wr32((uint16_t)(obj + 0x18), (uint32_t)(((int32_t)rd32((uint16_t)(obj + 0x18)) >> 2) - 0x28000));
            rock_spark(obj);
            return;
        }
        if (!bit8((uint16_t)(obj + 0x22), 4)) {
            wr32((uint16_t)(obj + 0x18), (uint32_t)-rd32((uint16_t)(obj + 0x18)));
            rock_spark(obj);
            return;
        }
    }
    if (bit8(0xFF09, 0)) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    DropHealthHere(obj);
    setw(obj, 2, w(obj, 2) | 0xA00);
    wr32((uint16_t)(obj + 0x18), 0xFFFA8000);
}

/* $050D50. Type $418, a door at world x $1F0, gone when $9DBA is clear, when struck (bit 4 of
 * +$22) it breaks with a sound and a shake (its chunks redrawn, RedrawStage22Chunks, before the camera
 * reaches $1F0). Otherwise the player, within $18 of its y (above or below by +$48), is kept to
 * its left, placed 2 before it and stopped, unless +$4C (set once the player was past it). */
void GaropaDoor(uint16_t obj)
{
    if (!rd8(0x9DBA)) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (bit8((uint16_t)(obj + 0x22), 4)) {
        QueueSoundUnless2(0xBC);
        wr16(0xA010, 6);
        if (minus(rd16(v_camX), 0x1F0)) RedrawStage22Chunks();
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    setw(obj, 0x10, (uint16_t)(0x1F0 - rd16(v_camX)));
    uint16_t y = rd16(PLAYER + 0x14), x = rd16(PLAYER + 0x10);
    int beyond;
    if (!w(obj, 0x48)) beyond = minus((uint16_t)(y + 0x18), w(obj, 0x14));
    else beyond = !minus((uint16_t)(y - 0x18), w(obj, 0x14));
    if (beyond) {
        if (!minus(x, w(obj, 0x10))) setw(obj, 0x4C, 1);
        return;
    }
    if (minus(x, w(obj, 0x10))) return;
    if (w(obj, 0x4C)) return;
    wr16(PLAYER + 0x10, (uint16_t)(w(obj, 0x10) - 2));
    wr32(PLAYER + 0x18, 0);
    wr8(v_playerFrameFlags, 1);
    if (!minus(rd16(PLAYER + 0x10), 0x91)) return;
    set8((uint16_t)(obj + 0x21), 6);
    if (rd16(0xDB20)) set8(0xDB22, 4);
}

/* $050E0C. Type $420, +$1C frames, then gone, at $DC50's x + $30 while $DC40 is there, else
 * moving left by $A.8, then sub_2BDB0. */
void GaropaPiece(uint16_t obj)
{
    setw(obj, 0x1C, (uint16_t)(w(obj, 0x1C) - 1));
    if ((int16_t)w(obj, 0x1C) < 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (rd16(0xDC40)) setw(obj, 0x10, (uint16_t)(rd16(0xDC50) + 0x30));
    else wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) - 0xA8000);
    HealthPickup(obj);
}

/* ---- the boss ---- */

/* $04F8F0. The type's routine, once started and set up, when the boss's health is gone (no
 * flash on) the death starts and nothing else runs this frame, else the dying and the flash,
 * then the state. */
void Garopa(uint16_t obj)
{
    if (!w(obj, 4)) cpu_charge_insn(12 + 10);
    else if (!w(obj, 8)) cpu_charge_insn(12 + 12 + 12 + 10);
    else {
        uint32_t c = 12 + 12 + 12 + 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, !rd16(v_bossHealth)) {
            cpu_charge_insn(c + 10);
            GaropaDeathStart(obj);
            return;
        }
        else c += 12;
        cpu_charge_insn(c + 18);
        GaropaDying(obj);
        cpu_charge_insn(20);
        FlashColoursDefault();
    }
    cpu_charge_insn(12 + 14 + 16 + 8);   /* move.w, movea.w (d8,pc,Xn), adda.l, jmp (a0) */
    BossState(obj, STATES, 0x04F956);
}

/* (loc_4FB50, in state 4) The cannon recoils when the script says a jump, the head's aim a
 * random angle about $1A0, the cannon turned by 4 toward a random angle about $170. */
static uint16_t aim_random(uint16_t obj)
{
    cpu_charge_insn(16 + (bit8(part(obj, SCRIPT_FLAGS), 2) ? 8 + 16 : 10) + 12 + 8 + 8 + 12 + 12 + 8 + 8 + 4 + 4 + 10);
    if (bit8(part(obj, SCRIPT_FLAGS), 2)) setw(obj, RECOIL, 0x1C);
    uint16_t a = (uint16_t)((rd8(v_random) & 0xE) + 0x1A0);
    d2_w(a);
    setw(obj, HEAD_AIM, a);
    a = (uint16_t)((rd16(v_random) & 0xE) + 0x170);
    return GaropaTurnCannon(a, 0, 4);
}

/* (loc_4FB82, in state 6) The attack cycle, a random time, $80 frames to the beam, state 8. */
static void attack_start(uint16_t obj)
{
    cpu_charge_insn(12 + 8 + 8 + 12 + 16 + 16 + 16);
    setw(obj, TIMER, (uint16_t)((rd16(v_random) & 0x1C0) + 0x100));
    setw(obj, FIRE_WAIT, 0x80);
    setw(obj, 4, 8);
    setw(obj, TIMER2, 0);
    GaropaState08(obj);
}

/* $04F956. State 0, once the job list ends, the player's layer $18, the metasprite set up
 * (the tables at $3530C, $35370, $3538A, 24 parts), the leg roots' angles, the feet in front,
 * the shoulder, head, cannon, nose, jaw and beam, the boxes (the list at $1BDEC), the tiles
 * offset, the stage's chunks, then at ($10, $110) facing the target x $E0, the walk (phase 2)
 * and state 4, run at once. */
void GaropaState00(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr8(PLAYER_LAYER, 0x18);
    setw(obj, 8, 1);
    wr16(v_scratch, 0x288);
    MetaBuildRoot(obj, 24, 0x03530C, 0x035370, 0x03538A, obj);   /* (a4, the object itself) */
    wr16(obj, 0x3E8);
    setw(obj, 2, 0xC00);
    setw(obj, FOOT1_ANGLE, 0x1F8);
    setw(obj, FOOT2_ANGLE, 0x1F8);
    setw(obj, FOOT3_ANGLE, 0x120);
    setw(obj, FOOT4_ANGLE, 0x120);
    set8(part(obj, 0x36E), 3);
    set8(part(obj, 0x54E), 3);
    set8(part(obj, 0x72E), 3);
    set8(part(obj, 0x90E), 3);
    d2_w(0xAA88);
    setw(obj, SHOULDER, 0x10);
    setw(obj, SHOULDER + 2, 0);
    setw(obj, HEAD, 0x10);
    setw(obj, HEAD + 2, 0xC000);
    setw(obj, HEAD + 0xE, 0xAA88);
    wr8(part(obj, HEAD + 0x20), 24 + 4);
    wr32(part(obj, HEAD + 8), 0x0ED172);
    setw(obj, CANNON, 0x10);
    setw(obj, CANNON + 2, 0xC000);
    setw(obj, CANNON + 0xE, 0xAA88);
    wr8(part(obj, CANNON + 0x20), 8);
    wr32(part(obj, CANNON + 8), 0x0ED190);
    d2_w(0x2A88);
    setw(obj, NOSE, 0x10);
    setw(obj, NOSE + 2, 0xC000);
    setw(obj, NOSE + 0xE, 0x2A88);
    wr8(part(obj, NOSE + 0x20), 24 + 4);
    wr32(part(obj, NOSE + 8), 0x0ED33A);
    setw(obj, JAW, 0x10);
    setw(obj, JAW + 2, 0xC000);
    setw(obj, JAW + 0xE, 0x2A88);
    wr8(part(obj, JAW + 0x20), 24);
    wr32(part(obj, JAW + 8), 0x0ED328);
    setw(obj, BEAM_OBJ, 0x10);
    setw(obj, BEAM_OBJ + 2, 0x8000);
    setw(obj, BEAM_OBJ + 0x10, 0);
    setw(obj, BEAM_OBJ + 8, 0x500);
    ObjectsBoxes(0x01BDEC);
    OffsetTiles(0x2020, 0xE000, 0x1E0, 16);
    DrawChunks(0x04FA96);
    setw(obj, 0x1DE, 2);
    setw(obj, 4, 4);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, 0x10, 0x10);
    setw(obj, 0x14, 0x110);
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    setw(obj, TARGET_X, 0xE0);
    GaropaPhaseInit(obj);
    GaropaState04(obj);
}

/* $04FAD8. State 2 (the bytes after the chunk list at $4FA96, code the disassembler did not
 * reach), the feet's anchors the body, the script at $50874 run, then the body. */
void GaropaState02(uint16_t obj)
{
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    cpu_charge_insn(12 + 12 + 8 + 4 + 18);
    GaropaScript(0x050874, obj);
    cpu_charge_insn(10);
    GaropaBody(obj);
}

/* $04FB1C. State 4, at the target x with a foot down, the boss's message and state 6, the
 * phase, the random aim. */
void GaropaState04(uint16_t obj)
{
    if (!bit8(part(obj, WALK_FLAGS), 0)) cpu_charge_insn(16 + 10);
    else if (!bit8(part(obj, SCRIPT_FLAGS), 3)) cpu_charge_insn(16 + 8 + 16 + 10);
    else {
        next_state(obj);
        cpu_charge_insn(16 + 8 + 16 + 8 + 16 + 4 + 20);
        MessageStart(0);
        cpu_charge_insn(10);
    }
    cpu_charge_insn(18);
    GaropaPhase(obj);
    aim_random(obj);
}

/* $04FB3A. State 6, while the stage timer runs, the phase and the random aim, then the flash
 * ends and the attack cycle starts. */
void GaropaState06(uint16_t obj)
{
    if (rd16(v_stageTimer)) {
        cpu_charge_insn(12 + 10 + 18);
        GaropaPhase(obj);
        aim_random(obj);
        return;
    }
    cpu_charge_insn(12 + 8 + 16 + 16 + 10);
    next_state(obj);
    wr8(v_flashFlags, 0);
    attack_start(obj);
}

/* (loc_4FC88, in state 8) The bite, state $14, the head facing right, the target x $12C. */
static void bite_start(uint16_t obj)
{
    cpu_charge_insn(16 + 20 + 16);
    setw(obj, 4, 0x14);
    set8(part(obj, HEAD + 0xE), 3);
    setw(obj, TARGET_X, 0x12C);
    GaropaState14(obj);
}

/* $04FBA2. State 8 (the attack), with health, after TIMER frames, between shots and with the
 * beam off, the bite, every TIMER2 frames (at random to $3F) a random target x about $C8, the
 * phase, facing the player, with no health the random aim instead. Then the cannon aimed at
 * the player, the head's aim a half turn from it, FIRE_WAIT counts down, at $40 the tint starts
 * and the beam sound, at its end $14 shots. While firing, once the shots are $14 and the cannon
 * is off its aim, the beam ends, every 4 frames a shot (loc_50A14), or at the end a new wait of
 * $80 to $BF and $3F frames of smoke, while the wait is under $40, the beam's sparks. */
void GaropaState08(uint16_t obj)
{
    uint32_t c = 12;
    if (!rd16(v_bossHealth)) c += 10;
    else {
        addw(part(obj, TIMER), -1);
        if (c += 8 + 16, !((int16_t)w(obj, TIMER) < 0)) c += 10;
        else if (c += 8 + 12, !((int16_t)w(obj, SHOTS_LEFT) < 0)) c += 10;
        else if (c += 8 + 12, w(obj, BEAM)) c += 10;
        else {
            wr8(part(obj, BEAM_FLAGS), 0);
            setw(obj, BEAM, 0);
            cpu_charge_insn(c + 8 + 16 + 16 + 10);
            bite_start(obj);
            return;
        }
    }
    addw(part(obj, TIMER2), -1);
    c += 16;
    if ((int16_t)w(obj, TIMER2) < 0) {
        setw(obj, TIMER2, rd8(v_random) & 0x3F);
        setw(obj, TARGET_X, (uint16_t)((rd16(v_random) & 0x3F) + 0xC8));
        c += 8 + 12 + 8 + 12 + 12 + 8 + 8 + 12;
    } else c += 10;
    cpu_charge_insn(c + 18);
    GaropaPhase(obj);
    cpu_charge_insn(18);
    GaropaFacePlayer(obj);
    if (!rd16(v_bossHealth)) {
        cpu_charge_insn(12 + 10);
        aim_random(obj);
        return;
    }
    cpu_charge_insn(12 + 12 + 18);
    uint16_t aimed = GaropaAimPlayer(obj);
    setw(obj, HEAD_AIM, (uint16_t)((w(obj, CANNON + 0x56) + 0x100) & 0x1FE));
    c = 12 + 8 + 8 + 12 + 12;
    if (!((int16_t)w(obj, FIRE_WAIT) < 0)) {
        addw(part(obj, FIRE_WAIT), -1);
        c += 8 + 16;
        if ((int16_t)w(obj, FIRE_WAIT) < 0) {
            setw(obj, SHOTS_LEFT, 0x14);
            cpu_charge_insn(c + 8 + 16 + 16);
            return;
        }
        c += 10 + 16;
        if ((int16_t)w(obj, FIRE_WAIT) < 0x40) {
            cpu_charge_insn(c + 10);
            GaropaBeamSparks(obj);
            return;
        }
        c += 12;
        if (w(obj, FIRE_WAIT) != 0x40) { cpu_charge_insn(c + 10 + 16); return; }
        setw(obj, TINT, 0x18);
        setw(obj, TINT_WHICH, 0x2000);
        wr8(part(obj, BEAM_FLAGS), 8);
        cpu_charge_insn(c + 8 + 16 + 16 + 16 + 8 + 12);
        QueueSoundUnless2(0xED);
        return;
    }
    c += 10 + 16;
    if (w(obj, SHOTS_LEFT) == 0x14) {
        c += 8 + 4;
        if (!aimed) {
            cpu_charge_insn(c + 10);
            GaropaBeamSparks(obj);
            return;
        }
        wr8(part(obj, BEAM_FLAGS), 0);
        setw(obj, BEAM, 0);
        c += 12 + 16 + 16;
    } else c += 10;
    c += 12 + 8;
    if (rd16(v_gameFrames) & 3) { cpu_charge_insn(c + 10 + 16); return; }
    addw(part(obj, SHOTS_LEFT), -1);
    c += 8 + 16;
    if (!((int16_t)w(obj, SHOTS_LEFT) < 0)) {
        cpu_charge_insn(c + 10);
        GaropaFire(obj);
        return;
    }
    setw(obj, FIRE_WAIT, (uint16_t)((rd16(v_random) & 0x3F) + 0x80));
    setw(obj, SMOKE, 0x3F);
    cpu_charge_insn(c + 12 + 12 + 8 + 8 + 12 + 16 + 16);
}

/* $04FC9A. State $14, the phase, the cannon turned by 8 to $140, there, $20 frames. */
void GaropaState14(uint16_t obj)
{
    GaropaPhase(obj);
    if (!GaropaTurnCannon(0x140, 0, 8)) return;
    next_state(obj);
    setw(obj, TIMER2, 0x20);
}

/* $04FCBA. State $16, the phase, after TIMER2 frames, one bite. */
void GaropaState16(uint16_t obj)
{
    GaropaPhase(obj);
    addw(part(obj, TIMER2), -1);
    if (!((int16_t)w(obj, TIMER2) < 0)) return;
    next_state(obj);
    setw(obj, TIMER2, 1);
}

/* $04FCD0. State $18, the phase, the cannon turned by 22 to $C0, there, a sound and a spark,
 * and the jaw opens (state $1A), or after TIMER2 bites the jaw shuts (state $1C). */
void GaropaState18(uint16_t obj)
{
    GaropaPhase(obj);
    if (!GaropaTurnCannon(0xC0, 0, 22)) return;
    QueueSoundUnless2(0x35);
    GaropaSpark(obj);
    addw(part(obj, TIMER2), -1);
    if ((int16_t)w(obj, TIMER2) < 0) {
        addw(part(obj, 4), 4);
        clr8(part(obj, JAW + 0xE), 3);
        GaropaJawOpen(obj);
        return;
    }
    next_state(obj);
}

/* $04FD0E. State $1A, the phase, the jaw open, the cannon turned by 16 to $140, there, back to
 * state $18. */
void GaropaState1A(uint16_t obj)
{
    GaropaPhase(obj);
    GaropaJawOpen(obj);
    if (!GaropaTurnCannon(0x140, 0, 16)) return;
    addw(part(obj, 4), -2);
}

/* $04FD2C. State $1C, the phase, the jaw open, the cannon turned by 12 to $180, there, $30
 * frames. */
void GaropaState1C(uint16_t obj)
{
    GaropaPhase(obj);
    GaropaJawOpen(obj);
    if (!GaropaTurnCannon(0x180, 0, 12)) return;
    next_state(obj);
    setw(obj, TIMER2, 0x30);
}

/* (loc_4FD80, in state $1E) The jump toward the player, on the easiest difficulty a pickup
 * (Pickup424Spawn) at ($1A8, $C8), state $A with a jump ahead, 1 or 3 doors, $40 frames, the target
 * x $140, the head facing right, state $A run at once. */
static void jump_near(uint16_t obj)
{
    if (!rd16(v_difficulty)) {
        uint16_t a0;
        if (Pickup424Spawn(&a0)) {
            wr16((uint16_t)(a0 + 0x10), 0x1A8);
            wr16((uint16_t)(a0 + 0x14), 0xC8);
        }
    }
    setw(obj, 4, 0xA);
    set8(part(obj, WALK_FLAGS), 1);
    setw(obj, TIMER, (uint16_t)((rd16(v_random) & 2) + 1));
    setw(obj, TIMER2, 0x40);
    setw(obj, TARGET_X, 0x140);
    set8(part(obj, HEAD + 0xE), 3);
    GaropaState0A(obj);
}

/* (loc_4FE18, in state $1E) The far jump, on the easiest difficulty a pickup at ($1A8, $130),
 * state $E with the far jump, 0-3 doors, the head facing right, state $E run at once. */
static void jump_far(uint16_t obj)
{
    if (!rd16(v_difficulty)) {
        uint16_t a0;
        if (Pickup424Spawn(&a0)) {
            wr16((uint16_t)(a0 + 0x10), 0x1A8);
            wr16((uint16_t)(a0 + 0x14), 0x130);
        }
    }
    setw(obj, 4, 0xE);
    set8(part(obj, WALK_FLAGS), 2);
    setw(obj, TIMER, rd16(v_random) & 3);
    set8(part(obj, HEAD + 0xE), 3);
    GaropaState0E(obj);
}

/* $04FD50. State $1E, the phase, the jaw open, after TIMER2 frames the jaw flipped back and,
 * at random, the near or the far jump. */
void GaropaState1E(uint16_t obj)
{
    GaropaPhase(obj);
    GaropaJawOpen(obj);
    addw(part(obj, TIMER2), -1);
    if (!((int16_t)w(obj, TIMER2) < 0)) return;
    set8(part(obj, JAW + 0xE), 3);
    if (bit8(0xFF09, 0)) jump_far(obj);
    else jump_near(obj);
}

/* $04FD76. The jaw's open picture. */
void GaropaJawOpen(uint16_t obj)
{
    wr32(part(obj, JAW + 8), 0x0ED310);
}

static void state_0c_start(uint16_t obj);

/* $04FDC6. State $A (the near jump), with no door open, after TIMER2 frames and with health,
 * the right door opened, one of TIMER, at TIMER's end, or with no health, state $C for $40
 * frames, else the phase and the random aim. */
void GaropaState0A(uint16_t obj)
{
    if (!rd8(DOOR_OPEN)) {
        if ((int16_t)w(obj, TIMER) < 0) {
            state_0c_start(obj);
            return;
        }
        addw(part(obj, TIMER2), -1);
        if (!((int16_t)w(obj, TIMER2) < 0)) goto phase;
        if (!rd16(v_bossHealth)) {
            state_0c_start(obj);
            return;
        }
        GaropaDoorRight();
        if (rd8(DOOR_OPEN)) addw(part(obj, TIMER), -1);
    }
phase:
    GaropaPhase(obj);
    aim_random(obj);
}

/* (loc_4FDF8, in state $A) State $C, the jump ahead over, $40 frames, run at once. */
static void state_0c_start(uint16_t obj)
{
    next_state(obj);
    clr8(part(obj, WALK_FLAGS), 1);
    setw(obj, TIMER, 0x40);
    GaropaState0C(obj);
}

/* $04FE08. State $C, after TIMER frames the attack cycle again, else the phase and the random
 * aim. */
void GaropaState0C(uint16_t obj)
{
    addw(part(obj, TIMER), -1);
    if ((int16_t)w(obj, TIMER) < 0) {
        attack_start(obj);
        return;
    }
    GaropaPhase(obj);
    aim_random(obj);
}

/* $04FE50. State $E (the far jump), once it is over the attack cycle again, else the phase and
 * the random aim. */
void GaropaState0E(uint16_t obj)
{
    if (!bit8(part(obj, WALK_FLAGS), 2)) {
        attack_start(obj);
        return;
    }
    GaropaPhase(obj);
    aim_random(obj);
}

/* $04FE62. The body's phase (the words at $4FE72 from $4FE82, 0 an rts). */
void GaropaPhase(uint16_t obj)
{
    uint32_t at = PHASES + w(obj, PHASE);
    call_object(0x04FE82 + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* $04FE82. The walk, phase 2, the script from its start, the frame -1. */
void GaropaPhaseInit(uint16_t obj)
{
    setw(obj, PHASE, 2);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
}

/* (loc_4FF7A, the phases' feet) The foot a0 the anchor, on the ground (y $148), on a step a
 * sound, then the body. `c` the cycles of the caller's instructions not yet charged (the
 * instructions' times, as BlastEm takes them, each part charged before the call after it). */
static void anchor_down(uint16_t obj, uint32_t c);
static void foot_down(uint16_t obj, uint16_t a0, uint32_t c)
{
    setw(obj, 0x4A, a0);
    wr16((uint16_t)(a0 + 0x14), 0x148);
    c += 12 + 16 + 16;
    if (!bit8(part(obj, SCRIPT_FLAGS), 7)) {
        anchor_down(obj, c + 10);   /* beq.s to loc_4FF9A, the anchor (the same foot) set again */
        return;
    }
    cpu_charge_insn(c + 8 + 4 + 20);
    QueueSoundUnless2(0xCF);
    cpu_charge_insn(10);
    GaropaBody(obj);
}

/* (loc_4FF6C) The foot the script names (bits 0-1 of its flags) down. */
static void script_foot_down(uint16_t obj, uint32_t c)
{
    foot_down(obj, rom16(FEET + (uint16_t)((rd8(part(obj, SCRIPT_FLAGS)) & 3) * 2)), c + 12 + 8 + 8 + 14);
}

/* (loc_4FF9A) The anchor foot kept on the ground, then the body. */
static void anchor_down(uint16_t obj, uint32_t c)
{
    uint16_t a0 = w(obj, 0x4A);
    wr16((uint16_t)(a0 + 0x14), 0x148);
    cpu_charge_insn(c + 12 + 16 + 10);
    GaropaBody(obj);
}

/* (loc_4FF64) A foot down as the script says, else the anchor kept, then the body. */
static void feet_then_body(uint16_t obj, uint32_t c)
{
    if (bit8(part(obj, SCRIPT_FLAGS), 3)) script_foot_down(obj, c + 16 + 8);
    else anchor_down(obj, c + 16 + 10);
}

/* (loc_500E8, phases 8 and $C) The same by btst, beq.w and bra.w. */
static void feet_then_body_w(uint16_t obj, uint32_t c)
{
    if (bit8(part(obj, SCRIPT_FLAGS), 3)) script_foot_down(obj, c + 16 + 12 + 10);
    else anchor_down(obj, c + 16 + 10);
}

/* the walk's speed toward the target x, `step` more a frame up to `limit` when the target is
 * 4 or more away (else `step` less, at the target), the script for the way, its cycles */
static uint32_t walk_speed(uint16_t obj, uint32_t *script)
{
    uint16_t at = part(obj, 0x18);
    int16_t d0 = (int16_t)(w(obj, TARGET_X) - w(obj, 0x10));
    clr8(part(obj, WALK_FLAGS), 0);
    if (d0 < 0) {
        if (d0 < -4) {
            *script = 0x050814;
            if ((int32_t)rd32(at) >= 0) { addl(at, (uint32_t)-0x1000); return 150; }
            if (!((int32_t)rd32(at) < (int32_t)0xFFFFA000)) { addl(at, (uint32_t)-0x1000); return 180; }
            return 140;
        }
        set8(part(obj, WALK_FLAGS), 0);
        *script = 0x0507EA;
        addl(at, (uint32_t)-0x1000);
        return 152;
    }
    if (d0 >= 4) {
        *script = 0x0507EA;
        if ((int32_t)rd32(at) < 0) { addl(at, 0x1000); return 142; }
        if (!((int32_t)rd32(at) >= 0x4000)) { addl(at, 0x1000); return 172; }
        return 142;
    }
    set8(part(obj, WALK_FLAGS), 0);
    *script = 0x0507EA;
    addl(at, (uint32_t)-0x1000);
    return 154;
}

/* $04FE94. Phase 2, the walk, the speed toward the target x, the script for the way (walking
 * right at $507EA, left at $50814), its step, a jump when the script says, the body its own
 * anchor, ahead (phase 4, faster, up at 3) or, with a jump ahead flagged, the far one (phase 6,
 * at $10000 more, up at $1.8), else the feet. */
void GaropaPhase02(uint16_t obj)
{
    uint32_t script;
    cpu_charge_insn(walk_speed(obj, &script) + 16 + 18);
    wr32(part(obj, SCRIPT), script);
    GaropaScript(script, obj);
    if (bit8(part(obj, SCRIPT_FLAGS), 2)) {
        setw(obj, 0x4A, obj);
        if (!bit8(part(obj, WALK_FLAGS), 1)) {
            addw(part(obj, PHASE), 2);
            addl(part(obj, 0x18), 0xC000);
            wr32(part(obj, 0x1C), 0xFFFD0000);
            cpu_charge_insn(16 + 12 + 12 + 16 + 8 + 16 + 32 + 24 + 10);
        } else {
            setw(obj, PHASE, 6);
            setw(obj, 0x58, 0);
            setw(obj, 0xC, 0xFFFF);
            addl(part(obj, 0x18), 0x10000);
            wr32(part(obj, 0x1C), 0xFFFFE800);
            cpu_charge_insn(16 + 12 + 12 + 16 + 10 + 16 + 16 + 16 + 32 + 24 + 10);
        }
        GaropaBody(obj);
        return;
    }
    feet_then_body(obj, 16 + 10);
}

/* $04FFB0. Phase 4, the jump ahead, slowing by $800, falling faster by $3800, the script on,
 * when the script ends, a step, the last foot the anchor, the walk again, or after the far jump
 * phase $C. */
void GaropaPhase04(uint16_t obj)
{
    addl(part(obj, 0x18), (uint32_t)-0x800);
    addl(part(obj, 0x1C), 0x3800);
    cpu_charge_insn(32 + 32 + 16 + 18);
    GaropaScript(rd32(part(obj, SCRIPT)), obj);
    if (!((int16_t)w(obj, 0x58) < 0)) {
        cpu_charge_insn(12 + 10);
        GaropaBody(obj);
        return;
    }
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    set8(part(obj, SCRIPT_FLAGS), 7);
    uint32_t c = 12 + 12 + 16 + 16 + 20 + 8 + 16;
    if (!bit8(part(obj, WALK_FLAGS), 2)) {
        setw(obj, PHASE, 2);
        c += 8 + 16 + 10;
    } else {
        setw(obj, PHASE, 0xC);
        setw(obj, TIMER2, 0);
        c += 10 + 16 + 16 + 10;
    }
    foot_down(obj, 0xCF20, c);
}

/* $050004. Phase 6, the far jump's rise, slowing by $400, falling faster by $4000, the script
 * at $5083E (a roar with a sound), when it ends, phase 8, the third foot the anchor on the
 * ground, the planes shaking, phase 8 run at once (the code falls into it). */
void GaropaPhase06(uint16_t obj)
{
    addl(part(obj, 0x18), (uint32_t)-0x400);
    addl(part(obj, 0x1C), 0x4000);
    if (!((int16_t)w(obj, 0x58) < 0)) {
        int roar = bit8(part(obj, SCRIPT_FLAGS), 6);
        clr8(part(obj, SCRIPT_FLAGS), 6);
        if (roar) {
            cpu_charge_insn(32 + 32 + 12 + 8 + 20 + 8 + 4 + 20);
            QueueSoundUnless2(0xEE);
            cpu_charge_insn(8 + 4 + 18);
        } else {
            cpu_charge_insn(32 + 32 + 12 + 8 + 20 + 10 + 8 + 4 + 18);
        }
        GaropaScript(0x05083E, obj);
        cpu_charge_insn(10);
        GaropaBody(obj);
        return;
    }
    addw(part(obj, PHASE), 2);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, 0x4A, 0xCD40);
    setw(obj, FOOT_Y, 0x148);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    cpu_charge_insn(32 + 32 + 12 + 10 + 7 * 16);
    GaropaPhase08(obj);
}

/* $050060. Phase 8, the stand after the far jump, the speed toward the target x by $1400 (to
 * $E000, or -$10000), the script at $50850, with a foot down, the speed $2000 (feet 0-1) or
 * $4000 more, at foot 2 without a jump ahead, the leap, phase $A, the body its own anchor, at
 * $10000 more, up at 6, else the feet. */
void GaropaPhase08(uint16_t obj)
{
    uint16_t at = part(obj, 0x18);
    int16_t d0 = (int16_t)(w(obj, TARGET_X) - w(obj, 0x10));
    uint32_t c;
    if (d0 < 0) {
        if (!(d0 < -4)) c = 50;
        else if ((int32_t)rd32(at) >= 0) { addl(at, (uint32_t)-0x1400); c = 116; }
        else if (!((int32_t)rd32(at) < (int32_t)0xFFFF0000)) { addl(at, (uint32_t)-0x1400); c = 146; }
        else c = 106;
    } else {
        if (!(d0 >= 4)) c = 52;
        else if ((int32_t)rd32(at) < 0) { addl(at, 0x1400); c = 108; }
        else if (!((int32_t)rd32(at) >= 0xE000)) { addl(at, 0x1400); c = 138; }
        else c = 108;
    }
    cpu_charge_insn(c + 8 + 4 + 18);
    GaropaScript(0x050850, obj);
    if (bit8(part(obj, SCRIPT_FLAGS), 3)) {
        uint16_t foot = rd8(part(obj, SCRIPT_FLAGS)) & 3;
        addl(at, foot >= 2 ? 0x4000 : 0x2000);
        c = 16 + 12 + 12 + 8 + 12 + 8 + (foot >= 2 ? 10 : 8 + 12) + 24 + 8;
        if (foot != 2) {
            feet_then_body_w(obj, c + 10);
            return;
        }
        c += 8 + 16;
        if (!bit8(part(obj, WALK_FLAGS), 1)) {
            addw(part(obj, PHASE), 2);
            setw(obj, 0x58, 0);
            setw(obj, 0xC, 0xFFFF);
            setw(obj, 0x48, obj);
            setw(obj, 0x4A, obj);
            addl(at, 0x10000);
            wr32(part(obj, 0x1C), 0xFFFA0000);
            cpu_charge_insn(c + 10 + 16 + 16 + 16 + 12 + 12 + 32 + 24 + 10);
            GaropaBody(obj);
            return;
        }
        feet_then_body_w(obj, c + 8);
        return;
    }
    feet_then_body_w(obj, 16 + 10);
}

/* $050120. Phase $A, the leap, slowing by $800, falling faster by $3800, the script at $5086A,
 * when it ends the walk again with a step, the last foot the anchor. */
void GaropaPhase0A(uint16_t obj)
{
    addl(part(obj, 0x18), (uint32_t)-0x800);
    addl(part(obj, 0x1C), 0x3800);
    cpu_charge_insn(32 + 32 + 8 + 4 + 18);
    GaropaScript(0x05086A, obj);
    if (!((int16_t)w(obj, 0x58) < 0)) {
        cpu_charge_insn(12 + 10);
        GaropaBody(obj);
        return;
    }
    setw(obj, PHASE, 2);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    set8(part(obj, SCRIPT_FLAGS), 7);
    foot_down(obj, 0xCF20, 12 + 12 + 16 + 16 + 16 + 20 + 8 + 10);
}

/* $050160. Phase $C, the crouch after the far jump, the script at $50874, at its roar, phase
 * $E, the body its own anchor, at $14000, up at 8, a sound, else the feet. */
void GaropaPhase0C(uint16_t obj)
{
    cpu_charge_insn(8 + 4 + 18);
    GaropaScript(0x050874, obj);
    if (!bit8(part(obj, SCRIPT_FLAGS), 6)) {
        feet_then_body_w(obj, 16 + 8);
        return;
    }
    addw(part(obj, PHASE), 2);
    setw(obj, 0x4A, obj);
    wr32(part(obj, 0x18), 0x14000);
    wr32(part(obj, 0x1C), 0xFFF80000);
    cpu_charge_insn(16 + 10 + 16 + 12 + 24 + 24 + 4 + 20);
    QueueSoundUnless2(0x2A);
    cpu_charge_insn(10);
    GaropaBody(obj);
}

/* $0501A6. Phase $E, the far jump itself, once (TIMER2 0) the left door opened, counted when
 * it is, the anchor's speed $800 less, falling faster by $6800, the script at $50874, when it
 * ends the planes shake, TIMER counted (at its end, or with no health, the far jump over), the
 * walk again with a step, the last foot the anchor. */
void GaropaPhase0E(uint16_t obj)
{
    uint32_t c;
    if (!w(obj, TIMER2)) {
        cpu_charge_insn(12 + 8 + 18);
        GaropaDoorLeft();
        c = 12;
        if (rd8(DOOR_OPEN)) { addw(part(obj, TIMER2), 1); c += 8 + 16; }
        else c += 10;
    } else {
        c = 12 + 10;
    }
    addl((uint16_t)(w(obj, 0x48) + 0x18), (uint32_t)-0x800);
    addl(part(obj, 0x1C), 0x6800);
    cpu_charge_insn(c + 12 + 32 + 32 + 8 + 4 + 18);
    GaropaScript(0x050874, obj);
    if (!((int16_t)w(obj, 0x58) < 0)) {
        cpu_charge_insn(12 + 10);
        GaropaBody(obj);
        return;
    }
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    c = 12 + 12 + 16 + 16 + 12;
    int over = 1;
    if (rd16(v_bossHealth)) {
        addw(part(obj, TIMER), -1);
        over = (int16_t)w(obj, TIMER) < 0;
        c += over ? 8 + 16 + 8 + 20 : 8 + 16 + 10;
    } else {
        c += 10 + 20;
    }
    if (over) clr8(part(obj, WALK_FLAGS), 2);
    setw(obj, PHASE, 2);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    set8(part(obj, SCRIPT_FLAGS), 7);
    foot_down(obj, 0xCF20, c + 16 + 16 + 16 + 20 + 8 + 10);
}

/* (loc_50220, the phases' end) The 24 parts placed (the shared code at $343CE), the smoke, the
 * tint, the body's position kept, plane B behind it ($130 - x, y + $10, its x $FEF6 past $108
 * or under -$10A, as the code has it), the shoulder $A left and $34 up, the head's angle turned
 * by 2 toward its aim, its place from the body by the angle (x by 16, y by 8 plus the recoil's
 * eighth), the nose and jaw from the body and the animation's values at $9438-$9444 (the nose
 * open from $30, the jaw from $40), with health the nose's colour cycles every 4 frames, the
 * cannon, the stage's chunks by the frame. */
void GaropaBody(uint16_t obj)
{
    cpu_charge_insn(4 + 20);
    MetaUpdate(obj, 24);
    cpu_charge_insn(18);
    GaropaSmoke(obj);
    cpu_charge_insn(18);
    GaropaTintLine1(obj);
    uint32_t c = 140 + 88 + 326 + 36 + 72 + 18;
    setw(obj, BODY_X, w(obj, 0x10));
    setw(obj, BODY_Y, w(obj, 0x14));
    uint16_t bx = (uint16_t)(0x130 - w(obj, BODY_X)), by = (uint16_t)(w(obj, BODY_Y) + 0x10);
    wr16(v_camBX, bx);
    wr16(v_camBY, by);
    int16_t cx = (int16_t)rd16(v_camBX);
    if (cx < 0) {
        if (cx < (int16_t)0xFEF6) { wr16(v_camBX, 0xFEF6); c += 54; }
        else c += 26;
    } else if (!(cx < 0x108)) {
        wr16(v_camBX, 0xFEF6);
        c += 50;
    } else {
        c += 26;
    }
    setw(obj, SHOULDER + 0x10, (uint16_t)(w(obj, BODY_X) - 0xA));
    setw(obj, SHOULDER + 0x14, (uint16_t)(w(obj, BODY_Y) - 0x34));
    int16_t d2 = (int16_t)(w(obj, HEAD_AIM) - w(obj, HEAD + 0x56));
    d2_w((uint16_t)d2);
    if (d2 < 0) {
        if (d2 < -4) {
            if (d2 < -0x100) { addw(part(obj, HEAD + 0x56), 2); c += 90; }
            else { addw(part(obj, HEAD + 0x56), -2); c += 82; }
            setw(obj, HEAD + 0x56, w(obj, HEAD + 0x56) & 0x1FE);
        } else {
            c += 28;
        }
    } else if (d2 >= 4) {
        if (d2 >= 0x100) { addw(part(obj, HEAD + 0x56), -2); c += 82; }
        else { addw(part(obj, HEAD + 0x56), 2); c += 94; }
        setw(obj, HEAD + 0x56, w(obj, HEAD + 0x56) & 0x1FE);
    } else {
        c += 30;
    }
    int16_t angle = (int16_t)w(obj, HEAD + 0x56);
    int32_t s1 = (int32_t)sine((int16_t)(angle - 0x80)) << 3, s2 = (int32_t)sine(angle) << 4;
    uint16_t d1 = (uint16_t)((uint16_t)(s1 >> 16) + ((int16_t)w(obj, RECOIL) >> 3));
    uint16_t x = (uint16_t)((uint16_t)(s2 >> 16) + w(obj, BODY_X) + 0x12);
    setw(obj, HEAD + 0x10, x);
    d1 = (uint16_t)(d1 + w(obj, BODY_Y) - 0x47);
    setw(obj, HEAD + 0x14, d1);
    int16_t d5 = (int8_t)rd8(ANIM + 0x3C), d6 = (int8_t)rd8(ANIM + 0x40);
    uint16_t nx = (uint16_t)(w(obj, BODY_X) + 0x38 + d5);
    setw(obj, NOSE + 0x10, nx);
    uint16_t ny = (uint16_t)(w(obj, BODY_Y) - 0x1C + d6);
    setw(obj, NOSE + 0x14, ny);
    uint16_t open = rd8(ANIM + 0x38);
    c += open < 0x30 ? 38 : 46;
    c += open < 0x40 ? 20 : 10;
    if (open < 0x30) {
        wr32(part(obj, NOSE + 8), 0x0ED33A);
        nx += 0x1E;
        ny -= 0x12;
    } else {
        wr32(part(obj, NOSE + 8), 0x0ED352);
        nx += 0x24;
        ny -= 6;
    }
    wr32(part(obj, JAW + 8), open < 0x40 ? 0x0ED328 : 0x0ED310);
    d6 = (int8_t)rd8(ANIM + 0x44);
    setw(obj, JAW + 0x10, nx);
    reg_d2 = (uint32_t)(uint16_t)s2 << 16 | nx;
    setw(obj, JAW + 0x14, (uint16_t)(ny + d6));
    if (!rd16(v_bossHealth)) c += 8 + 10;
    else if (rd16(v_gameFrames) & 3) c += 10 + 12 + 8 + 10;
    else { wr16(NOSE_COLOUR, (uint16_t)((rd16(NOSE_COLOUR) + 0x20) & 0xEE)); c += 10 + 12 + 8 + 8 + 20 + 20; }
    cpu_charge_insn(c);
    GaropaCannon(obj);
    cpu_charge_insn(10 + 12 + 8 + 8 + 18 + 12);   /* bra.w, then move.w, asl.w, andi.w, movea.l (d8,pc,Xn), jmp */
    DrawChunks(rom32(CHUNK_LISTS + ((rd16(v_gameFrames) << 1) & 0xC)));
}

/* $0503AC. The head faces the player (bit 3 of its +$E) when 6 or more away. */
void GaropaFacePlayer(uint16_t obj)
{
    int16_t d1 = (int16_t)(rd16(v_playerX) - w(obj, HEAD + 0x10)), d0 = d1 < 0 ? (int16_t)-d1 : d1;
    if (d0 < 6) return;
    set8(part(obj, HEAD + 0xE), 3);
    if (d1 >= 0) return;
    clr8(part(obj, HEAD + 0xE), 3);
}

/* $0503D2. The left door (kind 0 at y $E2) while none is open and the camera is under $10,
 * with a sound and the stage's chunks (the lists at $50414 and $50420). */
void GaropaDoorLeft(void)
{
    if (rd8(DOOR_OPEN)) return;
    if (!((int16_t)rd16(v_camX) < 0x10)) return;
    wr8(DOOR_OPEN, 1);
    GaropaDoorSpawn(0, 0xE2);
    QueueSoundUnless2(0xD0);
    DrawChunksByColumn(0x050414);
    DrawChunks(0x050420);
}

/* $050430. The right door (kind 1 at y $DE), the same (the list at $50466). */
void GaropaDoorRight(void)
{
    if (rd8(DOOR_OPEN)) return;
    if (!((int16_t)rd16(v_camX) < 0x10)) return;
    wr8(DOOR_OPEN, 1);
    GaropaDoorSpawn(1, 0xDE);
    QueueSoundUnless2(0xD0);
    DrawChunks(0x050466);
}

/* $0504A0. The cannon, its recoil 4 less a frame, its place from the shoulder by its angle (32
 * and 54 less the recoil, 6 lower but for angles $120-$1DF), its picture by the angle (the
 * shared code at $34874, the table at $50586), the beam flickers, the beam's length $C more a
 * frame to $180 while it grows, else 2 less until hidden, shown, its place from the cannon by
 * the length. */
void GaropaCannon(uint16_t obj)
{
    addw(part(obj, RECOIL), -4);
    if ((int16_t)w(obj, RECOIL) < 0) setw(obj, RECOIL, 0);
    uint16_t a = w(obj, CANNON + 0x56);
    int16_t d3 = (int16_t)(32 - w(obj, RECOIL)), d4 = (int16_t)(54 - w(obj, RECOIL));
    uint32_t m1 = (uint32_t)((int32_t)sine((int16_t)(a - 0x80)) * d3), m2 = (uint32_t)((int32_t)sine((int16_t)a) * d4);
    uint16_t d1 = (uint16_t)(m1 >> 16), d2 = (uint16_t)(m2 >> 16);
    if (!(a >= 0x120 && a < 0x1E0)) d1 += 6;
    d1 += w(obj, SHOULDER + 0x14);
    d2 += w(obj, SHOULDER + 0x10);
    reg_d2 = m2 << 16 | d2;
    setw(obj, CANNON + 0x14, d1);
    setw(obj, CANNON + 0x10, d2);
    uint16_t a0 = part(obj, CANNON);
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0xE7FF);
    PartFrame(a0, CANNON_TABLE, obj);
    FlickerFrame(part(obj, BEAM_OBJ));
    int16_t len = (int16_t)w(obj, BEAM);
    if (bit8(part(obj, BEAM_FLAGS), 3)) {
        len += 0xC;
        if (!(len < 0x180)) len = 0x180;
    } else {
        len -= 2;
        if (len < 0) {
            clr8(part(obj, BEAM_OBJ + 2), 7);
            setw(obj, BEAM, 0);
            return;
        }
    }
    setw(obj, BEAM, (uint16_t)len);
    set8(part(obj, BEAM_OBJ + 2), 7);
    if (bit8(part(obj, BEAM_FLAGS), 1) && bit8(v_gameFrames + 1, 2)) clr8(part(obj, BEAM_OBJ + 2), 7);
    m1 = (uint32_t)((int32_t)sine((int16_t)(a - 0x80)) * len);
    m2 = (uint32_t)((int32_t)sine((int16_t)a) * len);
    d1 = (uint16_t)((m1 >> 16) + w(obj, CANNON + 0x14));
    d2 = (uint16_t)((m2 >> 16) + w(obj, CANNON + 0x10));
    reg_d2 = m2 << 16 | d2;
    setw(obj, BEAM_OBJ + 0x14, d1);
    setw(obj, BEAM_OBJ + 0x10, d2);
}

/* (loc_348AA, in the shared code's sub_34874 routine, GaropaFrame jumps there) For each of the
 * 19 entries at a2 (a value's high byte, then its delta), the way from the value to the frame's
 * byte at a0, each taken from the base byte at a1 (in a byte), times $100 over d3 frames (the
 * dividend left as it was when the quotient does not fit a word), into the delta. */
static void frame_deltas(uint32_t a0, uint32_t a1, uint16_t a2, int16_t d3, int d7)
{
    for (int i = 0; i <= d7; i++) {
        uint8_t base = rom8(a1 + (uint32_t)i);
        uint16_t d0 = (uint16_t)((rom8(a0 + (uint32_t)i) - base) & 0xFF);
        uint16_t d1 = (uint16_t)((((int16_t)rd16(a2) >> 8) - base) & 0xFF);
        int32_t diff = (int16_t)(d0 - d1);
        int32_t dividend = diff * 256;
        int32_t q = d3 ? dividend / d3 : dividend;   /* (a zero would be a trap on the 68k) */
        uint16_t result = (q < -32768 || q > 32767) ? (uint16_t)dividend : (uint16_t)q;
        wr16((uint16_t)(a2 + 2), result);
        a2 += 4;
    }
}

/* $0507C6. A frame of a script loaded, +$C its length, the deltas of the 19 values at $9400
 * toward the frame's bytes at a0 (the base bytes at $508A2). */
void GaropaFrame(uint32_t a0, uint16_t length, uint16_t obj)
{
    setw(obj, 0xC, length);
    frame_deltas(a0, FRAMES, ANIM, (int16_t)length, 18);
}

/* $0505D2. A script step, the flags cleared, with the frame over (+$C negative), the script's
 * next entries from +$58, $80 and a byte set the flags, $FFFE ends (+$58 -2), $FFFF loops
 * (+$58 0, the steps 0), else a word (its high byte the frame's length, its low byte how many
 * frames the deltas take) and an offset to the frame's bytes from $508A2, which load it, else
 * the frame counted down and the deltas added (the shared code at $348DC). Then the four leg
 * roots' angles from the values (the roots' own at +$B2, +$112, +$172, +$1D2), the 16 leg
 * parts' angles as sums of the values (twice each byte), the lower legs' pictures $ED304, or
 * $ED30A when bent $10-$FF. */
void GaropaScript(uint32_t a1, uint16_t obj)
{
    wr8(part(obj, SCRIPT_FLAGS), 0);
    uint32_t c = 16 + 12;
    if ((int16_t)w(obj, 0xC) < 0) {
        c += 8;
        for (;;) {
            int16_t d0 = (int16_t)w(obj, 0x58);
            c += 12;
            if (d0 < 0) { cpu_charge_insn(c + 10); goto angles; }
            c += 12 + 18;
            uint32_t at = a1 + (uint32_t)(int32_t)d0;
            if (rom8(at) == 0x80) {
                wr8(part(obj, SCRIPT_FLAGS), rom8(at + 1));
                addw(part(obj, 0x58), 2);
                c += 8 + 22 + 16 + 10;
                continue;
            }
            uint16_t d3 = rom16(at);
            c += 10 + 14 + 8;
            if (d3 == 0xFFFE) {
                setw(obj, 0x58, d3);
                cpu_charge_insn(c + 8 + 12 + 16);
                return;
            }
            c += 10 + 8;
            if (d3 == 0xFFFF) {
                setw(obj, 0x58, 0);
                setw(obj, SCRIPT_STEPS, 0);
                c += 8 + 16 + 16 + 10;
                continue;
            }
            wr16(v_scratch, d3);
            uint32_t frame = 0x0508A2 + (uint32_t)(int32_t)(int16_t)rom16(at + 2);
            cpu_charge_insn(c + 10 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
            GaropaFrame(frame, d3 & 0xFF, obj);
            setw(obj, 0xC, rd8(v_scratch));
            addw(part(obj, 0x58), 4);
            addw(part(obj, SCRIPT_STEPS), 1);
            c = 4 + 12 + 12 + 16 + 16 + 12;
            if ((int16_t)w(obj, 0xC) < 0) { cpu_charge_insn(c + 10); goto angles; }
            c += 8;
            break;
        }
    } else {
        c += 10;
    }
    addw(part(obj, 0xC), -1);
    cpu_charge_insn(c + 16 + 8 + 4 + 20);
    AnglesStep(ANIM, 18);
angles:;
    uint16_t a0 = ANIM;
    int16_t v = (int8_t)rd8(a0);
    setw(obj, 0xB4, (uint16_t)(v + w(obj, 0xB2)));
    setw(obj, 0x114, (uint16_t)(v + w(obj, 0x112)));
    v = (int8_t)rd8((uint16_t)(a0 + 4));
    setw(obj, 0x174, (uint16_t)(v + w(obj, 0x172)));
    setw(obj, 0x1D4, (uint16_t)(v + w(obj, 0x1D2)));
    static const struct { uint16_t b0, b1, b2, a0, a1, a2, a3, a4, pic; uint16_t add; } legs[4] = {
        { 0x8, 0xC, 0x10, 0x236, 0x296, 0x2F6, 0x356, 0x3B6, 0x368, 0 },
        { 0x14, 0x18, 0x1C, 0x416, 0x476, 0x4D6, 0x536, 0x596, 0x548, 0 },
        { 0x20, 0x24, 0x28, 0x5F6, 0x656, 0x6B6, 0x716, 0x776, 0x728, 0x10 },
        { 0x2C, 0x30, 0x34, 0x7D6, 0x836, 0x896, 0x8F6, 0x956, 0x908, 0x10 },
    };
    uint16_t d2 = 0;
    c = 8 + 8 + 12 + 12 + 64 + 68 + 16;   /* the values' setup, the roots, the rts */
    for (int i = 0; i < 4; i++) {
        uint16_t d0 = (uint16_t)((rd8((uint16_t)(a0 + legs[i].b0)) << 1) & 0x1FE);
        setw(obj, legs[i].a0, d0);
        setw(obj, legs[i].a1, d0);
        uint16_t d1 = (uint16_t)(((rd8((uint16_t)(a0 + legs[i].b1)) << 1) + d0) & 0x1FE);
        setw(obj, legs[i].a2, d1);
        setw(obj, legs[i].a3, d1);
        uint16_t b = (uint16_t)(rd8((uint16_t)(a0 + legs[i].b2)) << 1);
        d2 = b & 0x1FE;
        setw(obj, legs[i].a4, (uint16_t)((b + d1 + legs[i].add) & 0x1FE));
        wr32(part(obj, legs[i].pic), (d2 >= 0x10 && d2 < 0x100) ? 0x0ED30A : 0x0ED304);
        c += 172 + (legs[i].add ? 8 : 0) + (d2 < 0x10 ? 10 : d2 >= 0x100 ? 8 + 8 + 10 : 8 + 8 + 8 + 16);
    }
    cpu_charge_insn(c);
    d2_w(d2);
}

/* $0509B0. The cannon aimed at the player, turned by 4 toward the player's angle (by 2 between
 * shots), 1 when within $C of it. */
uint16_t GaropaAimPlayer(uint16_t obj)
{
    uint32_t d1 = 0, a0 = 0;
    uint16_t angle = AngleToPlayer(part(obj, CANNON), &d1, &a0);
    uint16_t step = 4;
    if (w(obj, SHOTS_LEFT) != 0x14 && !((int16_t)w(obj, SHOTS_LEFT) < 0)) step = 2;
    return GaropaTurnCannon(angle, 0, step);
}

/* $0509D2. The cannon's angle turned by `step` the short way toward `angle`, `near` one more
 * when within $C of it. */
uint16_t GaropaTurnCannon(uint16_t angle, uint16_t near, uint16_t step)
{
    uint16_t at = BOSS + CANNON + 0x56;
    int16_t d2 = (int16_t)(angle - rd16(at));
    d2_w((uint16_t)d2);
    if (d2 < 0) {
        if (d2 >= -0xC) return (uint16_t)(near + 1);
        if (d2 < -0x100) addw(at, (int16_t)step);
        else addw(at, (int16_t)-step);
    } else {
        if (d2 < 0xC) return (uint16_t)(near + 1);
        if (d2 >= 0x100) addw(at, (int16_t)-step);
        else addw(at, (int16_t)step);
    }
    wr16(at, rd16(at) & 0x1FE);
    return near;
}

/* (loc_2B6B2, in the mines' code) a0's picture by the angle d2 (quarters, the longs at
 * $2B6C4) */
static void shot_picture(uint16_t a0, uint16_t d2)
{
    d2 = (uint16_t)(((d2 + 0x20) & 0xC0) >> 4);
    d2_w(d2);
    wr32((uint16_t)(a0 + 8), rom32(0x02B6C4 + d2));
}

/* (loc_50A14, in state 8) A shot, the planes shake, a flash (the effect at $2ADC8) in a free
 * slot, the recoil $1C, a shot (type $408) in another with a sound, $80 along the cannon's angle
 * from it (the flash there too, jittered by -4..3), moving a quarter of that a frame, its
 * picture by the angle. */
void GaropaFire(uint16_t obj)
{
    wr16(v_shakeLevelA, 1);
    wr16(v_shakeLevelB, 1);
    uint16_t a0, type;
    cpu_charge_insn(16 + 16 + 20);
    if (!FreeSlot28Down(&a0, &type)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(12 + 12 + 20);
    SpawnEffect(a0, 0x02ADC8);
    wr8((uint16_t)(a0 + 0x20), 4);
    wr16((uint16_t)(a0 + 2), 0x8040);
    uint16_t a3 = a0;
    setw(obj, RECOIL, 0x1C);
    cpu_charge_insn(16 + 16 + 4 + 16 + 20);
    if (!FreeSlot28Down(&a0, &type)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(12 + 8 + 20);
    QueueSoundUnless2(0x36);
    /* the stores 100, the sines 56, muls.w #$80 twice 46 each, the position 64, the jitter 56,
     * the rest 108, the picture (loc_2B6B2, jumped to) 76 */
    cpu_charge_insn(100 + 56 + 2 * 46 + 64 + 56 + 108 + 76);
    wr16(a0, 0x408);
    wr16((uint16_t)(a0 + 2), 0xCC00);
    wr8((uint16_t)(a0 + 0x21), 0x42);
    wr32((uint16_t)(a0 + 0x2C), 0xFE02FE02);
    wr16((uint16_t)(a0 + 0x26), 4);
    wr8((uint16_t)(a0 + 0x20), 8);
    uint16_t a = w(obj, CANNON + 0x56);
    d2_w(a);
    int32_t d3 = (int32_t)sine((int16_t)(a - 0x80)) * 0x80, d4 = (int32_t)sine((int16_t)a) * 0x80;
    uint16_t d5 = (uint16_t)((d3 >> 16) + w(obj, CANNON + 0x14)), d6 = (uint16_t)((d4 >> 16) + w(obj, CANNON + 0x10));
    wr16((uint16_t)(a0 + 0x14), d5);
    wr16((uint16_t)(a0 + 0x10), d6);
    d5 += (uint16_t)((rd8(v_random) & 7) - 4);
    d6 += (uint16_t)((rd8(0xFF09) & 7) - 4);
    wr16((uint16_t)(a3 + 0x14), d5);
    wr16((uint16_t)(a3 + 0x10), d6);
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)(d3 >> 2));
    wr32((uint16_t)(a0 + 0x18), (uint32_t)(d4 >> 2));
    wr16((uint16_t)(a0 + 0xE), 0x8480);
    shot_picture(a0, a);
}

/* (loc_50B7E, in state 8) The beam's sparks, every other frame a spark (the effect at $2AF48)
 * in a free slot from the cannon's muzzle, off at random by $40, moving back 4 times that a
 * frame. */
void GaropaBeamSparks(uint16_t obj)
{
    if (bit8(v_gameFrames + 1, 0)) { cpu_charge_insn(16 + 10 + 16); return; }
    uint16_t a0, type;
    cpu_charge_insn(16 + 12 + 20);
    if (!FreeSlot28Down(&a0, &type)) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(12 + 12 + 20);
    SpawnEffect(a0, 0x02AF48);
    wr8((uint16_t)(a0 + 0x20), 4);
    wr16((uint16_t)(a0 + 2), 0x8C40);
    uint16_t d3, d4;
    uint32_t d5, d6;
    cpu_charge_insn(16 + 16 + 18);
    GaropaMuzzle(obj, &d3, &d4, &d5, &d6);
    cpu_charge_insn(12 + 8 + 28 + 8 + 8 + 40 + 8 + 8 + 24 + 12 + 24 + 32 + 16);
    uint16_t r = rd16(v_random) & 0x1FE;
    int32_t s1 = sine((int16_t)(r - 0x80)), s2 = sine((int16_t)r);
    uint32_t t = (uint32_t)(s2 << 6);
    reg_d2 = t << 16 | t >> 16;   /* asl.l #6, swap */
    d3 += (uint16_t)((s1 << 6) >> 16);
    d4 += (uint16_t)((s2 << 6) >> 16);
    wr16((uint16_t)(a0 + 0x14), d3);
    wr16((uint16_t)(a0 + 0x10), d4);
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)(-s1 << 2));
    wr32((uint16_t)(a0 + 0x18), (uint32_t)(-s2 << 2));
}

/* $050BEC. SMOKE frames of smoke, every other frame a puff (the effect at $2AD4A) in a free
 * slot from the muzzle, jittered by -4..3, rising four times the angle's sine and $3 back. */
void GaropaSmoke(uint16_t obj)
{
    if ((int16_t)w(obj, SMOKE) < 0) return;
    addw(part(obj, SMOKE), -1);
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    SpawnEffect(a0, 0x02AD4A);
    wr8((uint16_t)(a0 + 0x20), 4);
    wr16((uint16_t)(a0 + 2), 0x8C00);
    uint16_t d3, d4;
    uint32_t d5, d6;
    GaropaMuzzle(obj, &d3, &d4, &d5, &d6);
    d3 += (uint16_t)((rd8(v_random) & 7) - 4);
    d4 += (uint16_t)((rd8(0xFF09) & 7) - 4);
    wr16((uint16_t)(a0 + 0x14), d3);
    wr16((uint16_t)(a0 + 0x10), d4);
    wr32((uint16_t)(a0 + 0x1C), d5 << 2);
    wr32((uint16_t)(a0 + 0x18), (d6 << 2) - 0x30000);
}

/* $050C5C. The cannon's muzzle, $80 along its angle from it (*y, *x), and the angle's sines
 * (*sy, *sx). */
void GaropaMuzzle(uint16_t obj, uint16_t *y, uint16_t *x, uint32_t *sy, uint32_t *sx)
{
    uint16_t a = w(obj, CANNON + 0x56);
    int32_t s1 = sine((int16_t)(a - 0x80)), s2 = sine((int16_t)a);
    *sy = (uint32_t)s1;
    *sx = (uint32_t)s2;
    *y = (uint16_t)(((s1 << 7) >> 16) + w(obj, CANNON + 0x14));
    *x = (uint16_t)(((s2 << 7) >> 16) + w(obj, CANNON + 0x10));
}

/* $050C88. A spark (Spark188, the picture $E962C) in a free slot 8 left of and below the
 * cannon, drifting up and left, for $10 frames. */
void GaropaSpark(uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    wr32((uint16_t)(a0 + 8), 0x0E962C);
    Spark188(a0);
    wr8((uint16_t)(a0 + 0x20), 4);
    wr16((uint16_t)(a0 + 2), 0xEC00);
    wr16((uint16_t)(a0 + 0x18), 0xFFFE);
    wr16((uint16_t)(a0 + 0x1C), 0xFFFE);
    wr16((uint16_t)(a0 + 0x48), 0x10);
    wr16((uint16_t)(a0 + 0x10), (uint16_t)(w(obj, CANNON + 0x10) - 8));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)(w(obj, CANNON + 0x14) + 8));
}

/* $050CD4. A door (type $418 at $DC40) of `kind` at y, its boxes by the kind, the piece (type
 * $420 at $DB20, a health pickup first) at y $120 (kind 1, $B0), for $28 frames. */
void GaropaDoorSpawn(uint16_t kind, uint16_t y)
{
    uint16_t a0 = DOOR;
    wr16(a0, 0x418);
    wr16((uint16_t)(a0 + 2), 0);
    wr16((uint16_t)(a0 + 0x48), kind);
    wr16((uint16_t)(a0 + 0x4C), 0);
    wr16((uint16_t)(a0 + 0x14), y);
    wr8((uint16_t)(a0 + 0x21), 0x80);
    wr8((uint16_t)(a0 + 0x23), 0x90);
    wr16((uint16_t)(a0 + 0x24), 4);
    wr16((uint16_t)(a0 + 0x26), 0x115);
    uint32_t box = 0x7EF030;
    uint16_t py = 0x120;
    if (kind) {
        box = 0x8200F030;
        py = 0xB0;
    }
    reg_d2 = box;
    wr32((uint16_t)(a0 + 0x28), box);
    wr32((uint16_t)(a0 + 0x2C), box);
    a0 = DOOR_PIECE;
    wr16((uint16_t)(a0 + 0x14), py);
    DropHealthSmall(a0);
    wr16(a0, 0x420);
    wr16((uint16_t)(a0 + 2), 0xE000);
    wr16((uint16_t)(a0 + 0x1C), 0x28);
}

/* $050E3C. The death starts, $40 frames in +6, the tint 0, the stage timer stopped, the spawns
 * 8, the flash, every object harmless. */
void GaropaDeathStart(uint16_t obj)
{
    setw(obj, 6, 0x40);
    setw(obj, 0x26, 0);
    set8(v_timerStop, 0);
    wr16(v_spawnDelay, 8);
    wr8(v_flashFlags, 2);
    ObjectsHarmless();
}

/* $050E5E. Dying (no health), +6 frames, at the end state $10, unset, $60 frames, plane B at
 * $FEB0, every object but the boss and the doors cleared, the palette tinted 28, before it the
 * tint one more a frame to 28 in the last $20 frames, palette line 1 flashing until then, a
 * sound every 8 frames, every other frame a spark (one picture in 4 the other) in a free slot
 * within $20 of the boss, drifting left 5-8. */
void GaropaDying(uint16_t obj)
{
    if (rd16(v_bossHealth)) return;
    addw(part(obj, 6), -1);
    if ((int16_t)w(obj, 6) < 0) {
        setw(obj, 4, 0x10);
        setw(obj, 8, 0);
        setw(obj, TIMER, 0x60);
        wr16(v_camBX, 0xFEB0);
        ClearObjectsBut(0x3E8, 0x41C);
        TintPalette(28);
        return;
    }
    if ((int16_t)w(obj, 6) < 0x20) {
        addw(part(obj, 0x26), 1);
        uint16_t level = w(obj, 0x26);
        if (!((int16_t)level < 0x1C)) level = 28;
        TintPalette(level);
    } else {
        FlashLine1();
    }
    if (!(rd16(v_gameFrames) & 7)) QueueSoundUnless2(0xBB);
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    wr16((uint16_t)(a0 + 0x14), (uint16_t)((rd8(v_random) & 0x3F) - 0x20 + w(obj, 0x14)));
    wr16((uint16_t)(a0 + 0x10), (uint16_t)((rd8(0xFF09) & 0x3F) - 0x20 + w(obj, 0x10)));
    wr32((uint16_t)(a0 + 8), 0x0E96FC);
    if (rd16(v_random) & 3) wr32((uint16_t)(a0 + 8), 0x0E953C);
    Spark88(a0);
    wr16((uint16_t)(a0 + 0x18), (uint16_t)((rd16(v_gameFrames) & 3) - 8));
}

/* $050F3E. State $10, $A0 frames, plane A's scroll mode 4, the Valkirie's entrance
 * (Object150At). */
void GaropaState10(uint16_t obj)
{
    next_state(obj);
    setw(obj, TIMER, 0xA0);
    wr8(v_scrollModeA, 4);
    Object150At(obj);
}

/* $050F54. State $12, at $80 frames left the sound queue's countdown, the palette tinted 2
 * less a frame (to 0), at the end the slot freed (bit 4 of +2). */
void GaropaState12(uint16_t obj)
{
    if (w(obj, TIMER) == 0x80) wr8(v_soundCountdown, 1);
    addw(part(obj, TIMER), -1);
    if ((int16_t)w(obj, TIMER) < 0) {
        set8(part(obj, 2), 4);
        return;
    }
    addw(part(obj, 0x26), -2);
    int16_t level = (int16_t)w(obj, 0x26);
    if (level < 0) level = 0;
    TintPalette((uint16_t)level);
}

/* $050F82. The tint, TINT steps toward 0, one a frame, palette line 1's 14 colours from their
 * copies tinted by it in TINT_WHICH's colours. */
void GaropaTintLine1(uint16_t obj)
{
    int16_t d0 = (int16_t)w(obj, TINT);
    if (!d0) return;
    if (d0 >= 0) d0--;
    else d0++;
    setw(obj, TINT, (uint16_t)d0);
    TintColours((uint16_t)d0, 13, w(obj, TINT_WHICH), LINE1);
}
