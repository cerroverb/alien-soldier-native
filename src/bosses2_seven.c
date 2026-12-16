/* Seven Force, stage 19's boss ($054B84-$05A43B), the capsule (type $428 at $DC40) that comes
 * in, lets a form out and runs the changes between the forms (its states, the tints of the
 * palette lines, the transitions of the planes), and the first form (type $42C at $C620), a
 * walker of 26 metasprite parts (the shared code of enemies_meta.c, the angles at $9400 that
 * its scripts tween) that stands, walks, jumps, dashes with afterimages, throws its blade
 * (type $47C at $CFE0, six parts) and its arm's pieces. The other forms are in
 * bosses2_seven2.c and bosses2_seven3.c. The changes after forms 3, 5, 6 and 7 and the end
 * never ran in the recorded play (a difficulty setting with four forms). Alien Soldier's own
 * code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u
#define CAPSULE 0xDC40u             /* type $428's slot */
#define FORM 0xC620u                /* the forms' slot, its parts follow by $60 */
#define BLADE 0xCFE0u               /* type $47C's slot */
#define BLADE_FLAGS 0xC9DEu         /* byte (part 9's +$1E), the blade's orders from the body */
#define BLADE_TIP_X 0xD1D0u         /* the blade's last part */
#define BLADE_TIP_Y 0xD1D4u
#define BLADE_AIM_X 0xCB10u         /* part 13's place, the blade aims at it */
#define BLADE_AIM_Y 0xCB14u
#define ANIM 0x9400u                /* the parts' angles (a word and its step each) */
#define STAGE_END 0xA958u           /* byte, 1 ends the stage */
#define STAGE_FLAGS 0x8245u         /* byte, bit 2 while the player is carried */
#define PLAYER_FLAGS 0xA402u        /* the player object's +2 */
#define PLAYER_STATE 0xA404u
#define PLAYER_ATTR 0xA40Eu
#define PLAYER_X 0xA410u
#define PLAYER_Y 0xA414u
#define PLAYER_VX 0xA418u
#define PLAYER_VY 0xA41Cu
#define PLAYER_SIZE 0xA420u         /* its +$20 */
#define LINE0_1 0xE302u             /* palette line 0 from its colour 1, and the others */
#define LINE1 0xE320u
#define LINE1_5 0xE32A
#define LINE2_1 0xE342u
#define EYES 0xE37Au                /* line 3's last three colours, and their stage copies */
#define EYES_COPY 0xE3FAu
#define EYE_COLOURS 0x056972u       /* 7 sets of 3 words */
#define FLASH_LIST 0x003E4Cu
#define CAPSULE_STATES 0x054B98u    /* words from $54BD8 */
#define CHANGES 0x0555E6u           /* words from $555F8 */
#define FORM1_STATES 0x0557BAu      /* words from $557E0 */

uint32_t seven_d3;   /* d3 as the last routine to write it left it, the blade mirrors by it */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static int16_t sine(uint16_t at) { return (int16_t)rom16(SINE + at); }
static int16_t cosine(uint16_t at) { return (int16_t)rom16(SINE - 0x80 + at); }
static void d2_w(uint16_t v) { reg_d2 = (reg_d2 & 0xFFFF0000u) | v; }   /* move.w ...,d2 */

/* bclr #n,$23E(a5), the script's flag, and whether it was set */
static int take_flag(uint16_t obj, int n)
{
    int was = bit8(O(obj, 0x23E), n);
    clr8(O(obj, 0x23E), n);
    return was;
}

/* ---- the capsule ---- */

/* $054B84. Type $428, nothing in state 0, else the state (the words at $54B98 from $54BD8). */
void SevenForce(uint16_t obj)
{
    /* charged by instruction (the 68000's times), move.w, beq.w and the shared rts, movea.w,
     * adda.l, jmp */
    if (!w(obj, 4)) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 12 + 14 + 16 + 8);
    BossState(obj, CAPSULE_STATES, 0x054BD8);
}

/* $054BD8. States 0 and 2 (the code before loc_54C3C is skipped), the capsule's sprite at
 * ($60, $128), $40 frames, its colours (the list at $C81E), state 4. */
void SevenForceInit(uint16_t obj)
{
    uint32_t copy;
    setw(obj, 4, 4);
    setw(obj, 2, 0xE900);
    setw(obj, 0xE, 0x2300);
    wr8(O(obj, 0x20), 0x14);
    wr32(O(obj, 8), 0xECE90);
    setw(obj, 0xC, 0);
    setw(obj, 0x48, 0x40);
    setw(obj, 0x10, 0x60);
    setw(obj, 0x14, 0x128);
    LoadColours(0x00C81E, &copy);
}

/* $054C7E. State 4 (the code before loc_54F24 is skipped), after the frames, rightward at 1 a
 * frame, the timer stopped, the boss approach, the stage's step back by 2. */
void SevenForceState04(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    next_state(obj);
    wr32(O(obj, 0x18), 0x10000);
    set8(v_timerStop, 0);
    BossApproach();
    addw(v_stageStep, -2);
}

/* $054F48. State 6, at x $E0 it stops with the other picture, 8 frames. */
void SevenForceState06(uint16_t obj)
{
    if ((int16_t)(w(obj, 0x10) - 0xE0) < 0) return;
    next_state(obj);
    setw(obj, 0x48, 8);
    wr32(O(obj, 8), 0xECEAC);
    setw(obj, 0xC, 0);
    wr32(O(obj, 0x18), 0);
}

/* $054F6C. State 8, when the stage timer runs, the frames down. */
void SevenForceState08(uint16_t obj)
{
    if (rd16(v_stageTimer)) return;
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    next_state(obj);
}

/* $054F7E. State $A, when the stage timer runs, $40 frames, the tint from 0, a sound. */
void SevenForceState0A(uint16_t obj)
{
    if (rd16(v_stageTimer)) return;
    next_state(obj);
    setw(obj, 0x48, 0x40);
    setw(obj, 0x5E, 0);
    QueueSoundUnless2(0xA5);
}

/* (loc_55460) The whole palette tinted by +$5E, colour $32 white. */
static void tint_all(uint16_t obj)
{
    TintColours(w(obj, 0x5E), 63, 0xE000, v_palette);
    wr16(0xE364, 0xEEE);
}

/* $054F9E. State $C, after the frames the tint up to $E, then state $E with $34 frames, the
 * capsule hidden, two sounds and the first form's transition (the data at $11658), the
 * palette tinted. */
void SevenForceState0C(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) {
        cpu_charge_insn(16 + 10 + 16);   /* bpl.w to an rts ($54A02) */
        return;
    }
    addw(O(obj, 0x5E), 1);
    cpu_charge_insn(16 + 12 + 16 + 16);
    if ((int16_t)(w(obj, 0x5E) - 0xE) >= 0) {
        next_state(obj);
        setw(obj, 0x48, 0x34);
        setw(obj, 2, 0);
        cpu_charge_insn(8 + 16 + 16 + 16 + 4 + 20);
        QueueSoundUnless1(0x96);
        cpu_charge_insn(4 + 20);
        QueueSoundUnless2(0x23);
        cpu_charge_insn(12 + 20);
        BeginTransition(0x011658);
    } else {
        cpu_charge_insn(10);
    }
    cpu_charge_insn(10 + 12 + 8 + 4 + 8 + 20);
    tint_all(obj);
    cpu_charge_insn(16 + 16);
}

/* (loc_54FF4) Nothing more, state 0. */
static void idle(uint16_t obj)
{
    setw(obj, 4, 0);
}

/* $054FE4. State $E, the frames, then the tint down to 0, then idle. */
void SevenForceState0E(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) {
        tint_all(obj);
        return;
    }
    addw(O(obj, 0x5E), -1);
    if ((int16_t)w(obj, 0x5E) >= 0) {
        tint_all(obj);
        return;
    }
    idle(obj);
}

/* $054FFA. State $10 (the first form beaten), a leap up at -3.25, sideways at 1.125 toward the
 * middle, then state $12 at once. */
void SevenForceState10(uint16_t obj)
{
    next_state(obj);
    wr32(O(obj, 0x1C), 0xFFFCC000u);
    wr32(O(obj, 0x18), 0x12000);
    if ((int16_t)(w(obj, 0x10) - 0x150) >= 0) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    SevenForceState12(obj);
}

/* $05501A. State $12, the fall gains $2800 a frame, falling and at y $F0, hidden, $40 frames,
 * a sound, the second form's transition (the data at $1166C), the stage's end flag, the
 * lines tinted. */
void SevenForceState12(uint16_t obj)
{
    addl(O(obj, 0x1C), 0x2800);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0 || (int16_t)(w(obj, 0x14) - 0xF0) < 0) {
        SevenForceTintLines(obj);
        return;
    }
    next_state(obj);
    setw(obj, 2, 0);
    setw(obj, 0x48, 0x40);
    QueueSoundUnless2(0xA5);
    BeginTransition(0x01166C);
    wr8(STAGE_END, 1);
    SevenForceTintLines(obj);
}

/* $05505A. State $14, the frames down, then state $16, a sound at $38. */
void SevenForceState14(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) < 0) next_state(obj);
    if (w(obj, 0x48) == 0x38) QueueSoundUnless2(0x25);
    SevenForceTintLines(obj);
}

/* $05507A. State $16, every other frame the tint up from the negative, at 0 idle. */
void SevenForceState16(uint16_t obj)
{
    if (!bit8(v_gameFrames + 1, 0)) {
        SevenForceTintLines(obj);
        return;
    }
    addw(O(obj, 0x5E), 1);
    if (!w(obj, 0x5E) || (int16_t)w(obj, 0x5E) < 0) {
        SevenForceTintLines(obj);
        return;
    }
    idle(obj);
}

/* $055094. State $18 (the second form beaten), the stage's end flag, a leap at -3.5, 1.5
 * sideways toward the middle, state $1A at once. */
void SevenForceState18(uint16_t obj)
{
    wr8(STAGE_END, 1);
    next_state(obj);
    wr32(O(obj, 0x1C), 0xFFFC8000u);
    wr32(O(obj, 0x18), 0x18000);
    if ((int16_t)(w(obj, 0x10) - 0x120) >= 0) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    SevenForceState1A(obj);
}

/* $0550BA. State $1A, as state $12, with $20 frames and the fourth form's transition (the data
 * at $1169E). */
void SevenForceState1A(uint16_t obj)
{
    addl(O(obj, 0x1C), 0x2800);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0 || (int16_t)(w(obj, 0x14) - 0xF0) < 0) {
        SevenForceTintLines(obj);
        return;
    }
    next_state(obj);
    setw(obj, 2, 0);
    setw(obj, 0x48, 0x20);
    QueueSoundUnless2(0xA5);
    BeginTransition(0x01169E);
    SevenForceTintLines(obj);
}

/* $0550F4. State $1C, the frames down, then a sound. */
void SevenForceState1C(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) {
        SevenForceTintLines(obj);
        return;
    }
    next_state(obj);
    QueueSoundUnless2(0x24);
    SevenForceTintLines(obj);
}

/* $05510C. State $1E, once the camera's y is under -$8A0. */
void SevenForceState1E(uint16_t obj)
{
    if ((int16_t)(rd16(v_camY) - (int16_t)0xF760) < 0) next_state(obj);
    SevenForceTintLines(obj);
}

/* $05511C. State $20, as state $16. */
void SevenForceState20(uint16_t obj)
{
    SevenForceState16(obj);
}

/* $055136. State $22 (the fourth form beaten), the player back to its own states, its
 * attribute's bit 4 off, state $58, still, the input script $34, the stage's bit 2, the
 * shots cleared, a fall at 3.5 with 2.125 sideways toward the middle, state $24 at once. */
void SevenForceState22(uint16_t obj)
{
    next_state(obj);
    clr8(v_playerMode, 0);
    clr8(PLAYER_ATTR, 4);
    wr16(PLAYER_STATE, 0x58);
    wr32(PLAYER_VX, 0);
    wr32(PLAYER_VY, 0);
    wr16(v_inputScript, 0x34);
    set8(STAGE_FLAGS, 2);
    ClearShots();
    wr32(O(obj, 0x1C), 0x38000);
    wr32(O(obj, 0x18), 0x22000);
    if ((int16_t)(w(obj, 0x10) - 0x120) >= 0) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    SevenForceState24(obj);
}

/* $055182. State $24, the player's fall slowed by $1000 a frame, the capsule's by $2000,
 * rising and under y $100, hidden, a sound, the last form's transition (the data at $11680). */
void SevenForceState24(uint16_t obj)
{
    addl(PLAYER_VY, (uint32_t)-0x1000);
    addl(O(obj, 0x1C), (uint32_t)-0x2000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 || (int16_t)(w(obj, 0x14) - 0x100) >= 0) {
        SevenForceTintLines(obj);
        return;
    }
    next_state(obj);
    setw(obj, 2, 0);
    QueueSoundUnless2(0xA5);
    BeginTransition(0x011680);
    SevenForceTintLines(obj);
}

/* $0551BE. State $26, the player's fall slowed, once the stage's end flag is clear, $40 frames
 * and $10 more, the player standing at ($D0, -$7C) with its bit 0 set. */
void SevenForceState26(uint16_t obj)
{
    addl(PLAYER_VY, (uint32_t)-0x1000);
    if (rd8(STAGE_END)) {
        SevenForceTintLines(obj);
        return;
    }
    next_state(obj);
    setw(obj, 0x48, 0x40);
    setw(obj, 0x4A, 0x10);
    wr16(PLAYER_STATE, 0);
    wr16(PLAYER_Y, 0xFF84);
    wr16(PLAYER_X, 0xD0);
    set8(PLAYER_FLAGS, 0);
    SevenForceTintLines(obj);
}

/* $0551F6. State $28, the frames down, then the stage's end flag and the carried bit off, the
 * second count down, drawing the chunks at its end ($EF4C), then every other frame the tint
 * up from the negative, at 0 idle. */
void SevenForceState28(uint16_t obj)
{
    if ((int16_t)w(obj, 0x48) >= 0) {
        addw(O(obj, 0x48), -1);
        if ((int16_t)w(obj, 0x48) >= 0) {
            SevenForceTintLines2(obj);
            return;
        }
        wr8(STAGE_END, 1);
        clr8(STAGE_FLAGS, 2);
    }
    addw(O(obj, 0x4A), -1);
    if (!w(obj, 0x4A)) {
        FlyChunks();
    } else if ((int16_t)w(obj, 0x4A) >= 0) {
        SevenForceTintLines2(obj);
        return;
    }
    if (!bit8(v_gameFrames + 1, 0)) {
        SevenForceTintLines2(obj);
        return;
    }
    addw(O(obj, 0x5E), 1);
    if (!w(obj, 0x5E) || (int16_t)w(obj, 0x5E) < 0) {
        SevenForceTintLines2(obj);
        return;
    }
    idle(obj);
}

/* $05523C. State $2A (the third form beaten, never run), the input script $34, a leap at
 * -3.5 with 2.125 sideways toward the middle, state $2C at once. */
void SevenForceState2A(uint16_t obj)
{
    next_state(obj);
    wr16(v_inputScript, 0x34);
    wr32(O(obj, 0x1C), 0xFFFC8000u);
    wr32(O(obj, 0x18), 0x22000);
    if ((int16_t)(w(obj, 0x10) - 0x120) >= 0) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    SevenForceState2C(obj);
}

/* $055262. State $2C (never run), the fall gains $2000, falling and at y $170, hidden, $40
 * frames. */
void SevenForceState2C(uint16_t obj)
{
    addl(O(obj, 0x1C), 0x2000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 && (int16_t)(w(obj, 0x14) - 0x170) >= 0) {
        next_state(obj);
        setw(obj, 2, 0);
        setw(obj, 0x48, 0x40);
    }
    SevenForceTintLines2(obj);
}

/* $055286. State $2E (never run), the frames down, then $20 more, a sound and the fifth form's
 * transition (the data at $11676), the tint up from the negative, at 0 nothing more. */
void SevenForceState2E(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) < 0) {
        next_state(obj);
        setw(obj, 0x48, 0x20);
        QueueSoundUnless2(0x28);
        BeginTransition(0x011676);
    }
    addw(O(obj, 0x5E), 1);
    if (!w(obj, 0x5E) || (int16_t)w(obj, 0x5E) < 0) SevenForceTintLines2(obj);
}

/* $0552BA. State $30 (never run), idle. */
void SevenForceState30(uint16_t obj)
{
    idle(obj);
}

/* $0552BE. State $32 (never run), at the stage's step $9C, two sounds and the sixth form's
 * transition (the data at $11694), idle. */
void SevenForceState32(uint16_t obj)
{
    if (rd16(v_stageStep) != 0x9C) return;
    QueueSoundUnless2(0x27);
    QueueSoundUnless2(0xA5);
    BeginTransition(0x011694);
    idle(obj);
}

/* $0552EC. State $34 (never run), at the stage's step $A6, two sounds and the seventh form's
 * transition (the data at $1168A), idle. */
void SevenForceState34(uint16_t obj)
{
    if (rd16(v_stageStep) != 0xA6) return;
    QueueSoundUnless2(0x26);
    QueueSoundUnless2(0xA5);
    BeginTransition(0x01168A);
    idle(obj);
}

/* $05531A. State $36 (the last form beaten, never run), a sound on the second frame, the
 * lines tinted, at the stage's step $98, state $38 with $200 frames, the sound countdown and
 * the shots' priority, the end's sparks. */
void SevenForceState36(uint16_t obj)
{
    addw(O(obj, 0x48), 1);
    if (w(obj, 0x48) == 2) QueueSoundUnless2(3);
    SevenForceTintLines2(obj);
    if (rd16(v_stageStep) == 0x98) {
        next_state(obj);
        setw(obj, 0x48, 0x200);
        wr8(v_soundCountdown, 1);
        wr16(0x809E, 0xC0);
    }
    SevenForceEndSparks(obj);
}

/* $055352. Both planes shake, the debris sound, and a spark (Spark160, one of two arts) in a
 * free slot at a random place about ($120, $F0) with a random fall (never run). */
void SevenForceEndSparks(uint16_t obj)
{
    (void)obj;
    wr16(v_shakeLevelA, 2);
    wr16(v_shakeLevelB, 2);
    DebrisSound();
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    Spark160(a0);
    wr32(O(a0, 8), 0xE953C);
    if (bit8(v_random, 0)) wr32(O(a0, 8), 0xE9560);
    wr8(O(a0, 0x20), 0);
    uint32_t d0 = (uint16_t)(rd16(v_random) << 1);
    d0 += 0x80000;
    wr32(O(a0, 0x1C), d0);
    uint16_t x = rd8(v_random), y = rd8(v_random + 1);
    x = (uint16_t)(x - 0x80 + 0x120);
    y = (uint16_t)(y - 0x80 + 0xF0);
    wr16(O(a0, 0x10), x);
    wr16(O(a0, 0x14), y);
}

/* $0553CC. State $38 (never run), the frames down, then the stage's end flag, the sparks, the
 * tint up from the negative. */
void SevenForceState38(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) < 0) {
        next_state(obj);
        wr8(STAGE_END, 1);
    }
    SevenForceEndSparks(obj);
    addw(O(obj, 0x5E), 1);
    if (!w(obj, 0x5E) || (int16_t)w(obj, 0x5E) < 0) SevenForceTintLines2(obj);
}

/* $0553EE. State $3A (never run), at the stage's step $A2, the tint from 0, the stage timer
 * $2E and its flag. */
void SevenForceState3A(uint16_t obj)
{
    if (rd16(v_stageStep) != 0xA2) return;
    next_state(obj);
    setw(obj, 0x5E, 0);
    wr16(v_stageTimer, 0x2E);
    wr8(0x80FA, 1);
}

/* $05540C. State $3C (never run), debris, the tint down to -$E, then $210 frames, the first
 * half of the palette tinted. */
void SevenForceState3C(uint16_t obj)
{
    SevenForceEndDebris();
    addw(O(obj, 0x5E), -1);
    if ((int16_t)(w(obj, 0x5E) - (int16_t)0xFFF2) < 0) {
        next_state(obj);
        setw(obj, 0x48, 0x210);
    }
    TintColours(w(obj, 0x5E), 31, 0xE000, v_palette);
}

/* $05543A. State $3E (never run), debris, after the frames, unless the game is over, the
 * stage's message $93 from $1E4E5 and the stage's end. */
void SevenForceState3E(uint16_t obj)
{
    SevenForceEndDebris();
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    if (rd16(v_gameOver)) return;
    wr8(0xA230, 0x93);
    wr32(v_stageMessage, 0x1E4E5);
    EndStage();
}

/* $05547C. Palette lines 1-3 tinted by +$5E, line 1's first 16 colours the other way, colour
 * $32 white. */
void SevenForceTintLines(uint16_t obj)
{
    TintColours((uint16_t)-w(obj, 0x5E), 15, 0xE000, LINE1);
    TintColours(w(obj, 0x5E), 27, 0xE000, LINE2_1);
    wr16(0xE364, 0xEEE);
    TintColours(w(obj, 0x5E), 14, 0xE000, LINE0_1);
}

/* $0554C0. Lines 0, 1 (from colour 5) and 2-3 tinted by +$5E, line 1's first 5 colours the
 * other way, colour $32 white. */
void SevenForceTintLines2(uint16_t obj)
{
    TintColours(w(obj, 0x5E), 14, 0xE000, LINE0_1);
    TintColours(w(obj, 0x5E), 7, 0xE000, LINE1_5);
    TintColours((uint16_t)-w(obj, 0x5E), 4, 0xE000, LINE1);
    wr16(0xE364, 0xEEE);
    TintColours(w(obj, 0x5E), 27, 0xE000, LINE2_1);
}

/* $055518. The capsule's sprite (art $ECDCA) at the form's place, still. */
void SevenForceCapsule(uint16_t obj)
{
    wr8(O(obj, 0x20), 0x14);
    setw(obj, 0xC, 0);
    setw(obj, 2, 0xCD00);
    wr32(O(obj, 8), 0xECDCA);
    setw(obj, 0xE, 0x6300);
    setw(obj, 0x10, rd16(FORM + 0x10));
    setw(obj, 0x14, rd16(FORM + 0x14));
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
}

/* $05554C. A piece of debris (type $188, $10 frames) in a free slot at a random place about
 * ($120, $A0-$11F), falling diagonally at a random speed, one of two tiles (never run). */
void SevenForceEndDebris(void)
{
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    wr16(a0, 0x188);
    wr16(O(a0, 2), 0x8400);
    wr16(O(a0, 0x48), 0x10);
    uint32_t d0 = (uint32_t)((rd16(v_random) & 0x1F) + 8) << 16;
    d0 = (uint32_t)((int32_t)d0 >> 2);
    wr32(O(a0, 0x1C), d0);
    wr32(O(a0, 0x18), d0);
    wr8(O(a0, 0x20), 0x70);
    uint16_t x = rd8(v_random), y = (uint16_t)(rd8(v_random + 1) & 0x7F);
    x = (uint16_t)(x - 0x80 + 0x120);
    y = (uint16_t)(y + 0xA0);
    wr16(O(a0, 0x10), x);
    wr16(O(a0, 0x14), y);
    wr16(O(a0, 0xE), 0x44F4);
    if (!bit8(v_random, 0)) wr16(O(a0, 0xE), 0x44F5);
    wr16(O(a0, 8), 0);
    wr16(O(a0, 0xA), 0xFCFC);
}

/* (loc_555C8, inside the forms' type routines) A form beaten, the timer stopped, the change
 * for the capsule (a5 $DC40, restored after). */
void SevenForceChange(uint16_t change)
{
    set8(v_timerStop, 0);
    SevenForceChangeJump(change, CAPSULE);
}

/* $0555DA. The change by d0 (the words at $555E6 from $555F8). */
void SevenForceChangeJump(uint16_t change, uint16_t obj)
{
    uint32_t at = CHANGES + (uint32_t)(int32_t)(int16_t)change;
    call_object(0x0555F8u + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* $0555F8. Change 0 (never run), state 0. */
void SevenForceChange0(uint16_t obj)
{
    setw(obj, 4, 0);
}

/* $055600. Change 2, after the first form, state $10, the capsule in its place, every other
 * object cleared, the lines tinted from -$C, a sound. */
void SevenForceChange2(uint16_t obj)
{
    setw(obj, 4, 0x10);
    SevenForceCapsule(obj);
    ClearObjectsBut(0x428, 0);
    setw(obj, 0x5E, 0xFFF4);
    SevenForceTintLines(obj);
    QueueSoundUnless2(0x30);
}

/* $05562A. Change 4, after the second form, state $18, the capsule, the objects cleared, the
 * colours at $C00C, the lines tinted from -$E, the scroll modes cleared, a sound. */
void SevenForceChange4(uint16_t obj)
{
    uint32_t copy;
    setw(obj, 4, 0x18);
    SevenForceCapsule(obj);
    ClearObjectsBut(0x428, 0);
    LoadColours(0x00C00C, &copy);
    setw(obj, 0x5E, 0xFFF2);
    SevenForceTintLines(obj);
    wr8(0xF7E7, 0);
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    QueueSoundUnless2(0x30);
}

/* $05566C. Change 6, after the fourth form, the stage's end flag, state $22, the capsule, the
 * objects cleared, the colours at $C01C, the tint from -$E, a sound. */
void SevenForceChange6(uint16_t obj)
{
    uint32_t copy;
    wr8(STAGE_END, 1);
    setw(obj, 4, 0x22);
    SevenForceCapsule(obj);
    ClearObjectsBut(0x428, 0);
    LoadColours(0x00C01C, &copy);
    setw(obj, 0x5E, 0xFFF2);
    SevenForceTintLines(obj);
    QueueSoundUnless2(0x30);
}

/* $0556A8. Change 8, after the third form (never run), state $2A, the capsule, the objects
 * cleared, the tint from -$E, a sound. */
void SevenForceChange8(uint16_t obj)
{
    setw(obj, 4, 0x2A);
    SevenForceCapsule(obj);
    ClearObjectsBut(0x428, 0);
    setw(obj, 0x5E, 0xFFF2);
    SevenForceTintLines(obj);
    QueueSoundUnless2(0x30);
}

/* $0556D2. Change $A, after the sixth form (never run), state $24, the stage's end flag, the
 * objects cleared, a sound. */
void SevenForceChangeA(uint16_t obj)
{
    setw(obj, 4, 0x24);
    wr8(STAGE_END, 1);
    ClearObjectsBut(0x428, 0);
    QueueSoundUnless2(0x30);
}

/* $0556F4. Change $C, after the fifth form (never run), state $26, the same. */
void SevenForceChangeC(uint16_t obj)
{
    setw(obj, 4, 0x26);
    wr8(STAGE_END, 1);
    ClearObjectsBut(0x428, 0);
    QueueSoundUnless2(0x30);
}

/* $055716. Change $E, after the last form (never run), state $36, the player's bit 0 off and
 * scripted (not drawn), the count 0, the scroll modes cleared, the stage's end flag, the
 * objects cleared, the lines tinted from -$E. */
void SevenForceChangeE(uint16_t obj)
{
    setw(obj, 4, 0x36);
    clr8(PLAYER_FLAGS, 0);
    set8(v_playerMode, 0);
    clr8(v_playerMode, 2);
    setw(obj, 0x48, 0);
    wr8(0xF7E7, 0);
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    wr8(STAGE_END, 1);
    ClearObjectsBut(0x428, 0);
    setw(obj, 0x5E, 0xFFF2);
    SevenForceTintLines(obj);
}

/* $05575C. Change $10 (never run), nothing. */
void SevenForceChange10(uint16_t obj)
{
    (void)obj;
}

/* $056942. The eyes' three colours, on even frames the stage's copies, on odd ones the set at
 * d0 of the table at $56972. */
void SevenForceEyes(uint16_t set)
{
    if (!bit8(v_gameFrames + 1, 0)) {
        wr16(EYES, rd16(EYES_COPY));
        wr16(EYES + 2, rd16(EYES_COPY + 2));
        wr16(EYES + 4, rd16(EYES_COPY + 4));
        return;
    }
    wr16(EYES, rom16(EYE_COLOURS + set));
    wr16(EYES + 2, rom16(EYE_COLOURS + 2 + set));
    wr16(EYES + 4, rom16(EYE_COLOURS + 4 + set));
}

/* ---- the first form ---- */

/* $05575E. Type $42C, once started and set up, beaten (no health, no flash) means change 2,
 * else the flash colours (the list at $3E4C), the eyes, the x on screen into +$BC, then the
 * state (the words at $557BA from $557E0). */
void Force1(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 148 on entry, 114 on leaving) */
    uint32_t c = 12;
    if (!w(obj, 4)) c += 10;
    else if (c += 12 + 12, !w(obj, 8)) c += 10;
    else {
        c += 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 10;
        else {
            cpu_charge_insn(c + 8 + 4 + 12);
            SevenForceChange(2);
            return;
        }
        cpu_charge_insn(c + 12 + 20);
        FlashColours(FLASH_LIST);
        cpu_charge_insn(4 + 18);
        SevenForceEyes(0);
        setw(obj, 0xBC, (uint16_t)(w(obj, 0x10) + rd16(v_camX)));
        c = 4 + 12 + 12 + 12;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);   /* move.w, movea.w (d8,pc,Xn), adda.l, jmp (a0) */
    BossState(obj, FORM1_STATES, 0x0557E0);
}

/* (loc_558B4) Ready, state 4, facing right, $C0 frames, the script from its start, +$70 the
 * x, the hit parts the root and part 17, bit 0 of +$62, part 17's y $140, state 4 at once. */
static void ready(uint16_t obj)
{
    setw(obj, 4, 4);
    setw(obj, 0x54, 0x100);
    setw(obj, 0x11C, 0xC0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, 0x70, w(obj, 0x10));
    setw(obj, 0x48, 0xC680);
    setw(obj, 0x4A, 0xCC80);
    set8(O(obj, 0x62), 0);
    setw(obj, 0x674, 0x140);
    Force1State04(obj);
}

/* $0557E0. State 0, set up (the metasprite from the tables at $59E94, $59EFC, $59F16, 26
 * parts, the tween offsets at $59F4A, the frames at $563E6), type $42C, the boxes (the list at
 * $1BEC4), the blade, the x from the capsule, then ready (the code before loc_558B4 is
 * skipped). */
void Force1Init(uint16_t obj)
{
    setw(obj, 8, 1);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 25, 0x059E94, 0x059EFC, 0x059F16, obj);   /* (a4, the object itself) */
    wr32(O(obj, 0x2FC), 0x59F4A);
    wr32(O(obj, 0x35C), 0x563E6);
    wr16(obj, 0x42C);
    setw(obj, 2, 0xCC00);
    setw(obj, 6, 0);
    ObjectsBoxes(0x01BEC4);
    Force1BladeSpawn();
    setw(obj, 0x10, rd16(CAPSULE + 0x10));
    setw(obj, 0x1DE, 2);
    ready(obj);
}

/* $055882. State 2 (never run), the script's flags 0 and 1 pick the second hit part (part 23
 * or part 17) with its y $140, the script at $56244. */
void Force1State02(uint16_t obj)
{
    if (take_flag(obj, 0)) {
        setw(obj, 0x4A, 0xCEC0);
        setw(obj, 0x8B4, 0x140);
    }
    if (take_flag(obj, 1)) {
        setw(obj, 0x4A, 0xCC80);
        setw(obj, 0x674, 0x140);
    }
    Force1Draw(0x056244, obj);
}

/* $0558EE. State 4, after the frames the boss message, the script at $56262. */
void Force1State04(uint16_t obj)
{
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) < 0) {
        next_state(obj);
        MessageStart(8);
    }
    Force1Draw(0x056262, obj);
}

/* (loc_55930) Standing, state 8 from the script's start, the hit parts the root and part 23
 * on the ground, state 8 at once. */
static void stand(uint16_t obj)
{
    setw(obj, 4, 8);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    Force1HitPartsGround(obj, 0xCEC0, obj);
    Force1State08(obj);
}

/* $05590A. State 6, when the stage timer runs, the flash flags cleared, the input script 0,
 * the camera's least x $58 less, standing. Else the script at $56262. */
void Force1State06(uint16_t obj)
{
    if (rd16(v_stageTimer)) {
        Force1Draw(0x056262, obj);
        return;
    }
    next_state(obj);
    wr8(v_flashFlags, 0);
    wr16(v_inputScript, 0);
    addw(v_camMinX, -0x58);
    stand(obj);
}

/* (loc_559B8) Walking, state $A from the script's start, both hit parts part 17 on the
 * ground, state $A at once. */
static void walk_start(uint16_t obj)
{
    setw(obj, 4, 0xA);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    wr8(O(obj, 0x23E), 0);
    Force1HitPartsGround(0xCC80, 0xCC80, obj);
    Force1State0A(obj);
}

/* (loc_55A3C) The jump, the next state, the hit parts the root, up at 1, back at 2, a sound,
 * state $C at once. */
static void jump_start(uint16_t obj)
{
    next_state(obj);
    wr8(O(obj, 0x23E), 0);
    Force1HitParts(obj, obj, obj);
    wr32(O(obj, 0x1C), 0xFFFF0000u);
    Force1SetSpeedX(0xFFFE0000u, obj);
    QueueSoundUnless2(0x5A);
    Force1State0C(obj);
}

/* (loc_55B26) The dash, state $E from the script's start, up at 1.5, the hit parts the root,
 * a sound, the script by the player's height and fall (the three at $56330, $56350, $56370),
 * state $E at once. */
static void dash_start(uint16_t obj)
{
    setw(obj, 4, 0xE);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    wr32(O(obj, 0x1C), 0xFFFE8000u);
    Force1HitParts(obj, obj, obj);
    QueueSoundUnless2(0x5A);
    if ((int16_t)(rd16(PLAYER_Y) - 0x120) >= 0) {
        if ((int16_t)rd16(PLAYER_VY) < 0) wr32(O(obj, 0x41C), 0x56350);
        else wr32(O(obj, 0x41C), 0x56330);
    } else if ((int16_t)(rd16(PLAYER_Y) - 0xE0) >= 0) {
        if (bit8(v_gameFrames + 1, 1) || (int16_t)rd16(PLAYER_VY) >= 0) wr32(O(obj, 0x41C), 0x56350);
        else wr32(O(obj, 0x41C), 0x56370);
    } else if (!(rd16(v_random) & 3)) {    /* never ran */
        wr32(O(obj, 0x41C), 0x56330);
    } else {
        wr32(O(obj, 0x41C), 0x56370);
    }
    Force1State0E(obj);
}

/* (loc_55CAC) The roar, state $14 from the script's start, the hit parts parts 15 and 17 on
 * the ground, $53 frames, the blade anew, state $14 at once. */
static void roar_start(uint16_t obj)
{
    setw(obj, 4, 0x14);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    Force1HitPartsGround(0xCC20, 0xCC80, obj);
    setw(obj, 0x11C, 0x53);
    Force1BladeSpawn();
    Force1State14(obj);
}

/* (loc_55D74) The throw, state $12 from the script's start, a random 4-$13 frames, the arm's
 * pieces stopped, the facing by the player's side (d1 from the distance), the hit parts
 * part 2 and part 23 on the ground, the script at $56390, then both hit parts part 23. */
static void throw_start(uint16_t obj, uint16_t d1)
{
    setw(obj, 4, 0x12);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, 0x11C, (uint16_t)((rd16(v_random) & 0xF) + 4));
    d1 = Force1PiecesStop(0x055E5E, d1);
    setw(obj, 0x54, 0);
    if ((int16_t)d1 >= 0) setw(obj, 0x54, 0x100);
    Force1HitPartsGround(0xC6E0, 0xCEC0, obj);
    Force1Draw(0x056390, obj);
    Force1HitPartsGround(0xCEC0, 0xCEC0, obj);
}

/* (loc_55ED0) State $18 from the script's start, both hit parts part 23, state $18 at once. */
static void state18_start(uint16_t obj)
{
    setw(obj, 4, 0x18);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    Force1HitParts(0xCEC0, 0xCEC0, obj);
    Force1State18(obj);
}

/* $05594E. State 8, standing, without the script's flag 0, it faces the player and the script
 * at $56262 goes on. With it, the next move, the player within $80 means the throw, else on
 * screen x $700-$83F one chance in four of the roar, else one in four of state $18, else on
 * $720-$81F with the distance (or the random bits that replaced it) $F8 or more state $22
 * (never run), else the walk. */
void Force1State08(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 48 and 24 after Force1Draw),
     * the moves' starts (loc_559B8 and the others, shared with other states) charged here */
    if (!take_flag(obj, 0)) {
        cpu_charge_insn(20 + 10 + 18);
        Force1FacePlayer(obj);
        cpu_charge_insn(8 + 4 + 10);
        Force1Draw(0x056262, obj);
        return;
    }
    uint16_t d1, d2;
    uint32_t d3;
    cpu_charge_insn(20 + 8 + 20);
    uint16_t d0 = PlayerDistance(obj, &d1, &d2, &d3);
    uint32_t c = 8;
    if ((int16_t)(d0 - 0x80) < 0) {
        cpu_charge_insn(c + 8 + 10 + 130);   /* bmi.s, bra.w, loc_55D74 to its bsr.w */
        throw_start(obj, d1);
        return;
    }
    c += 10 + 16;
    if ((int16_t)(w(obj, 0xBC) - 0x700) >= 0) {
        c += 8 + 16;
        if ((int16_t)(w(obj, 0xBC) - 0x840) < 0) {
            c += 8 + 12 + 8;
            d0 = (uint16_t)(rd16(v_random) & 3);
            if (!d0) {
                cpu_charge_insn(c + 10 + 98);
                roar_start(obj);
                return;
            }
            c += 12 + 12 + 8;
            d0 = (uint16_t)(rd8(v_random) & 3);
            if (!d0) {
                cpu_charge_insn(c + 10);
                state18_start(obj);
                return;
            }
            c += 12;
        } else c += 10;
    } else c += 10;
    c += 16;
    if ((int16_t)(w(obj, 0xBC) - 0x720) >= 0) {
        c += 8 + 16;
        if ((int16_t)(w(obj, 0xBC) - 0x820) < 0) {
            c += 8 + 8;
            if ((int16_t)(d0 - 0xF8) >= 0) {
                cpu_charge_insn(c + 10);
                Force1State22Start(obj);   /* never ran */
                return;
            }
            c += 12;
        } else c += 10;
    } else c += 10;
    cpu_charge_insn(c + 10 + 98);   /* bra.w, loc_559B8 to its bsr.w */
    walk_start(obj);
}

/* $0559D8. State $A, walking, the script over means standing. The script's flag 0 picks, the
 * player behind, or nearer than $30, or $A0 or further, means the jump, else the dash,
 * forward at 0.5 under $46, else back at 1.5 (2.25 from $70 above the easiest setting). Else
 * the script at $5628E. */
void Force1State0A(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        stand(obj);
        return;
    }
    if (!take_flag(obj, 0)) {
        Force1Draw(0x05628E, obj);
        return;
    }
    uint16_t d0, dx;
    int16_t side = Force1PlayerSide(obj, &d0, &dx);
    if (side < 0 || (int16_t)(d0 - 0x30) < 0 || (int16_t)(d0 - 0xA0) >= 0) {
        jump_start(obj);
        return;
    }
    uint16_t d1 = d0;
    uint32_t speed;
    if ((int16_t)(d1 - 0x46) < 0) {
        speed = 0x8000;
    } else {
        speed = 0xFFFE8000u;
        if ((int16_t)(d1 - 0x70) >= 0 && rd16(v_difficulty)) speed = 0xFFFDC000u;
    }
    Force1SetSpeedX(speed, obj);
    dash_start(obj);
}

/* $055A68. State $C, the jump, the fall gains $2000, the script's flag 0 lands it, state $A
 * from the script's start, the hit parts part 23 and part 17 on the ground, still, a sound,
 * and state $A at once. Else the script at $5628E. */
void Force1State0C(uint16_t obj)
{
    addl(O(obj, 0x1C), 0x2000);
    if (!take_flag(obj, 0)) {
        Force1Draw(0x05628E, obj);
        return;
    }
    setw(obj, 4, 0xA);
    wr8(O(obj, 0x23E), 0);
    Force1HitPartsGround(0xCEC0, 0xCC80, obj);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    QueueSoundUnless2(0x5A);
    Force1State0A(obj);
}

/* $055AAE. State $22 from the script's start, both hit parts part 23 on the ground (never
 * run), state $22 at once. */
void Force1State22Start(uint16_t obj)
{
    setw(obj, 4, 0x22);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    Force1HitPartsGround(0xCEC0, 0xCEC0, obj);
    Force1State22(obj);
}

/* $055ACE. State $22 (never run), the script's flag 7 ends it at screen x $810 facing right,
 * under $730 facing left, standing. Flag 0 puts both hit parts on part 23, else flag 1 on
 * part 17, on the ground. The script at $562A4. */
void Force1State22(uint16_t obj)
{
    if (take_flag(obj, 7)) {
        if (!w(obj, 0x54)) {
            if ((int16_t)(w(obj, 0xBC) - 0x810) >= 0) {
                stand(obj);
                return;
            }
        } else if ((int16_t)(w(obj, 0xBC) - 0x730) < 0) {
            stand(obj);
            return;
        }
    }
    if (take_flag(obj, 0)) Force1HitPartsGround(0xCEC0, 0xCEC0, obj);
    else if (take_flag(obj, 1)) Force1HitPartsGround(0xCC80, 0xCC80, obj);
    Force1Draw(0x0562A4, obj);
}

/* $055B9E. State $E (and $16), the dash, the fall gains $2000, without the script's flag 0 an
 * afterimage and the script at +$41C. With it, the throw of the blade, the x speed halved
 * into +$858, still, the hit parts part 22 and part 23 on the ground, the blade's pieces
 * (the list at $55C64) flying, a sound, state $10 at once. */
void Force1State0E(uint16_t obj)
{
    addl(O(obj, 0x1C), 0x2000);
    if (!take_flag(obj, 0)) {
        Force1Ghost(obj);
        Force1Draw(rd32(O(obj, 0x41C)), obj);
        return;
    }
    next_state(obj);
    wr32(O(obj, 0x858), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    Force1HitPartsGround(0xCE60, 0xCEC0, obj);
    Force1PiecesFly(0x055C64, obj);
    QueueSoundUnless2(0xD1);
    Force1State10(obj);
}

/* $055BF0. State $10, the blade thrown, the script over means +$8B8 cleared, the default boxes
 * and standing. +$8B8 (a speed, never set here) decays by $1000 toward 0. The script's flag
 * 2 stops the pieces (the list at $55C82), flag 3, above the easiest setting, with the
 * player in front within $80, means the throw. Else an afterimage and the script at +$41C. */
void Force1State10(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        wr32(O(obj, 0x8B8), 0);
        Force1BoxesDefault();
        stand(obj);
        return;
    }
    int32_t v = (int32_t)rd32(O(obj, 0x8B8));
    if (v) {    /* never ran */
        if (v >= 0) {
            addl(O(obj, 0x8B8), (uint32_t)-0x1000);
            if ((int32_t)rd32(O(obj, 0x8B8)) < 0) wr32(O(obj, 0x8B8), 0);
        } else {
            addl(O(obj, 0x8B8), 0x1000);
            if ((int32_t)rd32(O(obj, 0x8B8)) >= 0) wr32(O(obj, 0x8B8), 0);
        }
    }
    if (take_flag(obj, 2)) Force1PiecesStop(0x055C82, 0);
    if (take_flag(obj, 3) && rd16(v_difficulty)) {
        uint16_t d0, d1;
        int16_t side = Force1PlayerSide(obj, &d0, &d1);
        if (side >= 0 && (int16_t)(d0 - 0x80) < 0) {
            throw_start(obj, d1);
            return;
        }
    }
    Force1Ghost(obj);
    Force1Draw(rd32(O(obj, 0x41C)), obj);
}

/* $055C8C. On even frames, an afterimage (type $480, 24 frames) of part 18 in a free slot. */
void Force1Ghost(uint16_t obj)
{
    (void)obj;
    uint16_t a0, type;
    if (bit8(v_gameFrames + 1, 0)) { cpu_charge_insn(8 + 4 + 16 + 10 + 16); return; }
    cpu_charge_insn(8 + 4 + 16 + 8 + 20);              /* to the jsr */
    if (!FreeSlot28Down(&a0, &type)) { cpu_charge_insn(8 + 16); return; }
    SpawnGhost(a0, 0xCCE0, 24, 0);
    /* the jmp into SpawnGhost, its time this routine's (its frame by bit 6 of the flags) */
    cpu_charge_insn(10 + 4 + 12 + 12 + 8 + 12 + 12 + 8 + 4 + 12 + 20 + 20 + 20 + 12 + 12 + 12 + 16
                    + (bit8((uint16_t)(a0 + 2), 6) ? 10 + 28 + 16 : 8 + 20 + 20 + 16));
}

/* $055CD6. State $14, the roar, the script over means state $24 (the blade's flag 7). The
 * script's flag 3 puts the hit parts on part 17 and part 23 on the ground, flag 0 a sound.
 * After the frames the blade's flag 4. The script at $5562CA. */
void Force1State14(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        Force1State24Start(obj);
        return;
    }
    if (take_flag(obj, 3)) Force1HitPartsGround(0xCC80, 0xCEC0, obj);
    if (take_flag(obj, 0)) QueueSoundUnless2(0x4F);
    addw(O(obj, 0x11C), -1);
    if (!w(obj, 0x11C)) set8(BLADE_FLAGS, 4);
    Force1Draw(0x0562CA, obj);
}

/* $055D1A. The blade's flag 7, state $24 from the script's start, state $24 at once. */
void Force1State24Start(uint16_t obj)
{
    set8(BLADE_FLAGS, 7);
    setw(obj, 4, 0x24);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    Force1State24(obj);
}

/* $055D34. State $24, the blade back, when its tip is within $10 of part 13 both ways, the
 * blade's flag 5 and standing, else the script at $5562F0. */
void Force1State24(uint16_t obj)
{
    uint16_t d1 = 0;
    int16_t d0 = (int16_t)(rd16(BLADE_TIP_X) - w(obj, 0x4F0));
    if (d0 < 0) d0 = (int16_t)-d0;
    if ((int16_t)(d0 - 0x10) < 0) d1++;
    d0 = (int16_t)(rd16(BLADE_TIP_Y) - w(obj, 0x4F4));
    if (d0 < 0) d0 = (int16_t)-d0;
    if ((int16_t)(d0 - 0x10) < 0 && d1) {
        set8(BLADE_FLAGS, 5);
        stand(obj);
        return;
    }
    Force1Draw(0x0562F0, obj);
}

/* $055DD0. State $12, the throw, the script's flag 0 sends the arm's pieces (the list at
 * $55E40) with a sound. Flag 1, after the frames, or the player behind, or beyond $80 with a
 * random bit, the pieces stop (the list at $55E5E), the default boxes, standing, within $80
 * the throw goes on. Else an afterimage and the script at $56390. */
void Force1State12(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 80 and 22 after Force1Draw),
     * loc_55930 (standing) charged here */
    uint32_t c = 20;
    if (take_flag(obj, 0)) {
        cpu_charge_insn(c + 8 + 8 + 4 + 18);
        Force1PiecesFly(0x055E40, obj);
        cpu_charge_insn(8 + 20);
        QueueSoundUnless2(0xC6);
        c = 0;
    } else c += 10;
    c += 20;
    if (take_flag(obj, 1)) {
        int stop = 0;
        addw(O(obj, 0x11C), -1);
        c += 8 + 16;
        if ((int16_t)w(obj, 0x11C) < 0) {
            stop = 1;
            c += 10;
        } else {
            uint16_t d0, dx;
            cpu_charge_insn(c + 12 + 18);
            int16_t side = Force1PlayerSide(obj, &d0, &dx);
            c = 4;
            if (side < 0) { stop = 1; c += 10; }
            else if (c += 12 + 8, (int16_t)(d0 - 0x80) >= 0) {
                c += 8 + 16;
                if (!bit8(v_random + 1, 0)) { stop = 1; c += 10; }
                else {
                    cpu_charge_insn(c + 12 + 8 + 4 + 18);
                    Force1PiecesStop(0x055E5E, 0);
                    c = 0;
                }
            } else c += 10;
        }
        if (stop) {
            cpu_charge_insn(c + 8 + 4 + 18);
            Force1PiecesStop(0x055E5E, 0);
            cpu_charge_insn(18);
            Force1BoxesDefault();
            cpu_charge_insn(10 + 94);
            stand(obj);
            return;
        }
    } else c += 10;
    cpu_charge_insn(c + 18);
    Force1Ghost(obj);
    cpu_charge_insn(8 + 4 + 10);
    Force1Draw(0x056390, obj);
}

/* $055E7E. The default boxes (the list at $1BEFC). */
void Force1BoxesDefault(void)
{
    ObjectsBoxes(0x01BEFC);
}

/* $055E8A. The pieces of the list at a0 (a damage word, a speed byte, a flag byte, then an
 * object and its boxes long each, to 0), the damage, the speed (times $1000, the other way
 * facing left), the flags or'd into +$21, the boxes. */
void Force1PiecesFly(uint32_t list, uint16_t obj)
{
    uint16_t d1 = rom16(list);
    list += 2;
    int32_t d2 = (int32_t)(int8_t)rom8(list) << 12;
    list++;
    uint8_t d3 = rom8(list);
    list++;
    if (!w(obj, 0x54)) d2 = -d2;
    reg_d2 = (uint32_t)d2;
    for (;;) {
        uint16_t a1 = rom16(list);
        list += 2;
        if (!a1) break;
        wr16(O(a1, 0x26), d1);
        wr32(O(a1, 0x18), (uint32_t)d2);
        wr8(O(a1, 0x21), rd8(O(a1, 0x21)) | d3);
        wr32(O(a1, 0x2C), rom32(list));
        list += 4;
    }
}

/* $055EBA. The pieces of the list at a0 (a mask byte, a byte, then a word each, to 0, an
 * object's address plus $39E0), +$21 masked, the speeds cleared. d1's low byte takes the
 * mask (its high byte stays, the caller tests the sign). */
uint16_t Force1PiecesStop(uint32_t list, uint16_t d1)
{
    d1 = (uint16_t)((d1 & 0xFF00) | rom8(list));
    list++;
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | rom8(list);
    list++;
    for (;;) {
        uint16_t a1 = rom16(list);
        list += 2;
        if (!a1) break;
        wr8((uint16_t)(a1 - 0x39BF), (uint8_t)(rd8((uint16_t)(a1 - 0x39BF)) & d1));
        wr32((uint16_t)(a1 - 0x39C8), 0);
    }
    return d1;
}

/* $055EF0. State $18, the script's flag 0 means the next state, the script at $5562FA. */
void Force1State18(uint16_t obj)
{
    if (!take_flag(obj, 0)) {
        Force1Draw(0x0562FA, obj);
        return;
    }
    next_state(obj);
    Force1State1A(obj);
}

/* $055F06. State $1A, the script's flag 0 means the arm's reach, the count 0, plane A's shake,
 * a sound, the arm harmful, state $1C at once. Else the script at $5562FA. */
void Force1State1A(uint16_t obj)
{
    if (!take_flag(obj, 0)) {
        Force1Draw(0x0562FA, obj);
        return;
    }
    next_state(obj);
    setw(obj, 0x11C, 0);
    wr16(v_shakeLevelA, 3);
    QueueSoundUnless2(0xA0);
    Force1ArmHarm(obj);
    Force1State1C(obj);
}

/* $055F34. State $1C, the arm stretches by 6 a frame until the script's flag 0, then harmless
 * and state $1E at once. */
void Force1State1C(uint16_t obj)
{
    if (!take_flag(obj, 0)) {
        addw(O(obj, 0x11C), 6);
        Force1ArmStretch(obj);
        Force1Draw(0x0562FA, obj);
        return;
    }
    next_state(obj);
    clr8(O(obj, 0x2C1), 6);
    Force1State1E(obj);
}

/* $055F58. State $1E, the arm back by $A a frame, under 0, state $20 from the script's start
 * with the arm's parts at their bases and a sound, state $20 at once. */
void Force1State1E(uint16_t obj)
{
    addw(O(obj, 0x11C), -0xA);
    if ((int16_t)w(obj, 0x11C) >= 0) {
        Force1ArmStretch(obj);
        Force1Draw(0x0562FA, obj);
        return;
    }
    next_state(obj);
    wr8(O(obj, 0x23E), 0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, 0x2F4, w(obj, 0x2F2));
    setw(obj, 0x354, w(obj, 0x352));
    QueueSoundUnless2(0xF1);
    Force1State20(obj);
}

/* $055F96. State $20, the script over means standing, the script at $56322. */
void Force1State20(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        stand(obj);
        return;
    }
    Force1Draw(0x056322, obj);
}

/* $055FA8. Parts 10 and 11's radii, their bases plus the count. */
void Force1ArmStretch(uint16_t obj)
{
    uint16_t d0 = w(obj, 0x11C);
    setw(obj, 0x2F4, (uint16_t)(w(obj, 0x2F2) + d0));
    setw(obj, 0x354, (uint16_t)(w(obj, 0x352) + d0));
}

/* $055FC2. Part 9 harmful, bit 6 of its +$21, $64 damage, its boxes. */
void Force1ArmHarm(uint16_t obj)
{
    set8(O(obj, 0x2C1), 6);
    setw(obj, 0x2C6, 0x64);
    wr32(O(obj, 0x2CC), 0xF808F808u);
}

/* $055FD8. The x speed, the other way when facing left. */
void Force1SetSpeedX(uint32_t speed, uint16_t obj)
{
    if (w(obj, 0x54)) speed = (uint32_t)-(int32_t)speed;
    wr32(O(obj, 0x18), speed);
}

/* $055FE6. The hit parts, the second's y $140. */
void Force1HitPartsGround(uint16_t first, uint16_t second, uint16_t obj)
{
    Force1HitParts(first, second, obj);
    wr16(O(second, 0x14), 0x140);
}

/* $055FF2. The two hit parts (+$48, +$4A), bit 0 of +2 off on the old ones, on on the new. */
void Force1HitParts(uint16_t first, uint16_t second, uint16_t obj)
{
    reg_d2 = 0;
    clr8(O(w(obj, 0x48), 2), 0);
    clr8(O(w(obj, 0x4A), 2), 0);
    setw(obj, 0x48, first);
    setw(obj, 0x4A, second);
    set8(O(first, 2), 0);
    set8(O(second, 2), 0);
}

/* $05601A. The player's side, d3 1 when it is in front (its x offset's sign against the
 * facing), else -1, d0 the distance, d1 the x offset. */
int16_t Force1PlayerSide(uint16_t obj, uint16_t *dist, uint16_t *dx)
{
    uint16_t d2;
    uint32_t d3;
    *dist = PlayerDistance(obj, dx, &d2, &d3);
    if (w(obj, 0x54)) return (int16_t)*dx < 0 ? -1 : 1;
    return (int16_t)*dx < 0 ? 1 : -1;
}

/* $056036. The facing from the player's side, $100 when it is to the right, d0 the distance. */
uint16_t Force1FacePlayer(uint16_t obj)
{
    uint16_t d1, d2;
    uint32_t d3;
    uint16_t d0 = PlayerDistance(obj, &d1, &d2, &d3);
    setw(obj, 0x54, 0);
    if ((int16_t)d1 >= 0) setw(obj, 0x54, 0x100);
    return d0;
}

/* $05604C. The frame, the script, the parts' angles from the tweened values, the metasprite on
 * screen (d3 left as the facing). */
void Force1Draw(uint32_t script, uint16_t obj)
{
    /* charged by instruction before each call, bsr.w, bsr.w, moveq and jmp (the fit was 18 and
     * 34 after MetaUpdate) */
    cpu_charge_insn(18);
    Force1Script(script, obj);
    cpu_charge_insn(18);
    Force1Angles(ANIM, 0x1FE, obj);
    cpu_charge_insn(4 + 12);
    MetaUpdate(obj, 24);
    seven_d3 = (seven_d3 & 0xFFFF0000u) | w(obj, 0x54);
}

/* $05605C. The parts' angles (+$B6 and on by $60) from the high bytes of the values at a0,
 * doubled and masked, each limb's summed down from its first, the last two bytes shift the
 * radii of parts 1, 2 and 3. */
void Force1Angles(uint16_t values, uint16_t mask, uint16_t obj)
{
    cpu_charge_insn(896);   /* by instruction, straight code (the fit was 910) */
    uint16_t d0, d1;
    d0 = (uint16_t)((rd8(values) << 1) & mask);
    setw(obj, 0xB6, d0);
    d1 = (uint16_t)(((rd8(O(values, 4)) << 1) + d0) & mask);
    setw(obj, 0x116, d1);
    d1 = (uint16_t)((rd8(O(values, 8)) << 1) & mask);
    setw(obj, 0x176, d1);
    d0 = (uint16_t)((rd8(O(values, 0xC)) << 1) & mask);
    setw(obj, 0x1D6, d0);
    d0 = (uint16_t)(((rd8(O(values, 0x10)) << 1) + d0) & mask);
    setw(obj, 0x236, d0);
    setw(obj, 0x296, d0);
    d0 = (uint16_t)(((rd8(O(values, 0x14)) << 1) + d0) & mask);
    setw(obj, 0x2F6, d0);
    setw(obj, 0x356, d0);
    d0 = (uint16_t)((rd8(O(values, 0x18)) << 1) & mask);
    setw(obj, 0x3B6, d0);
    d0 = (uint16_t)(((rd8(O(values, 0x1C)) << 1) + d0) & mask);
    setw(obj, 0x416, d0);
    setw(obj, 0x476, d0);
    d0 = (uint16_t)(((rd8(O(values, 0x20)) << 1) + d0) & mask);
    setw(obj, 0x4D6, d0);
    setw(obj, 0x536, d0);
    d0 = (uint16_t)((rd8(O(values, 0x24)) << 1) & mask);
    setw(obj, 0x596, d0);
    setw(obj, 0x5F6, d0);
    d1 = (uint16_t)(((rd8(O(values, 0x28)) << 1) + d0) & mask);
    setw(obj, 0x656, d1);
    setw(obj, 0x6B6, d1);
    d0 = (uint16_t)(((rd8(O(values, 0x2C)) << 1) + d1) & mask);
    setw(obj, 0x716, d0);
    d0 = (uint16_t)(d0 + 0x100);
    d0 = (uint16_t)(((rd8(O(values, 0x30)) << 1) + d0) & mask);
    setw(obj, 0x776, d0);
    d0 = (uint16_t)((rd8(O(values, 0x34)) << 1) & mask);
    setw(obj, 0x7D6, d0);
    setw(obj, 0x836, d0);
    d1 = (uint16_t)(((rd8(O(values, 0x38)) << 1) + d0) & mask);
    setw(obj, 0x896, d1);
    setw(obj, 0x8F6, d1);
    d0 = (uint16_t)(((rd8(O(values, 0x3C)) << 1) + d1) & mask);
    setw(obj, 0x956, d0);
    d0 = (uint16_t)(d0 + 0x100);
    d0 = (uint16_t)(((rd8(O(values, 0x40)) << 1) + d0) & mask);
    setw(obj, 0x9B6, d0);
    int16_t s = (int8_t)rd8(O(values, 0x44));
    setw(obj, 0xB4, (uint16_t)(w(obj, 0xB2) + s));
    setw(obj, 0x114, (uint16_t)(w(obj, 0x112) + s));
    s = (int8_t)rd8(O(values, 0x48));
    setw(obj, 0x174, (uint16_t)(w(obj, 0x172) + s));
}

/* $056190. The script at a1 by +$58, the flags cleared, while the frames +$C are spent, the
 * entries, $80 and a byte set the flags, -2 ends the script (+$58 -2), -1 restarts it (+$29C
 * 0), else a word (its high byte the frames, its low byte the tween's steps) and the frame's
 * offset from the frames' base +$35C, the tween. Then a frame spent and the angles stepped
 * (19 of them). */
void Force1Script(uint32_t script, uint16_t obj)
{
    uint32_t c = 16 + 12;
    wr8(O(obj, 0x23E), 0);
    if ((int16_t)w(obj, 0xC) < 0) {
        c += 8;
        for (;;) {
            int16_t d0 = (int16_t)w(obj, 0x58);
            c += 12;
            if (d0 < 0) { cpu_charge_insn(c + 10 + 8 + 8 + 16); return; }
            c += 12 + 18;
            uint32_t at = script + (uint32_t)(int32_t)d0;
            if (rom8(at) == 0x80) {
                wr8(O(obj, 0x23E), rom8(at + 1));
                addw(O(obj, 0x58), 2);
                c += 8 + 22 + 16 + 10;
                continue;
            }
            uint16_t d3 = rom16(at);
            c += 10 + 14 + 8;
            if (d3 == 0xFFFE) {
                setw(obj, 0x58, d3);
                cpu_charge_insn(c + 8 + 12 + 10 + 8 + 8 + 16);
                return;
            }
            c += 10 + 8;
            if (d3 == 0xFFFF) {
                setw(obj, 0x58, 0);
                setw(obj, 0x29C, 0);
                c += 8 + 16 + 16 + 10;
                continue;
            }
            wr16(v_scratch, d3);
            d3 &= 0xFF;
            uint32_t frame = rd32(O(obj, 0x35C)) + (uint32_t)(int32_t)(int16_t)rom16(at + 2);
            cpu_charge_insn(c + 10 + 12 + 8 + 14 + 4 + 18 + 4 + 18);   /* to the bsr */
            Force1Tween(frame, d3, obj);
            setw(obj, 0xC, rd8(v_scratch));
            addw(O(obj, 0x58), 4);
            addw(O(obj, 0x29C), 1);
            c = 4 + 12 + 12 + 16 + 16 + 12;
            if ((int16_t)w(obj, 0xC) < 0) { cpu_charge_insn(c + 10 + 8 + 8 + 16); return; }
            c += 8;
            break;
        }
    } else {
        c += 10;
    }
    addw(O(obj, 0xC), -1);
    cpu_charge_insn(c + 16 + 8 + 4 + 20);              /* to the jsr */
    AnglesStep(ANIM, 18);
    cpu_charge_insn(8 + 8 + 16);
}

/* $056224. The tween of the 19 values at $9400 to the frame at a0 (with the offsets at +$2FC)
 * in `steps` frames, +$C the steps. */
void Force1Tween(uint32_t frame, uint16_t steps, uint16_t obj)
{
    /* by instruction, movea.l, moveq, movea.w, move.w, jmp and AnglesTween (the fit was 5,028) */
    cpu_charge_insn(52 + AnglesTweenTime(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 18));
    setw(obj, 0xC, steps);
    AnglesTween(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 18);
}

/* $0566B6. The blade (type $47C at $CFE0), its slot cleared six times over (the clear leaves
 * a0 as it is), the metasprite from the tables at $59F5E, $59F76, $59F7C (6 parts), part 5's
 * damage $65 and boxes, the blade's flags 3. */
void Force1BladeSpawn(void)
{
    for (int i = 0; i < 6; i++) ClearSlotAt(BLADE);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(BLADE, 5, 0x059F5E, 0x059F76, 0x059F7C, BLADE);
    wr16(BLADE, 0x47C);
    wr16(BLADE + 2, 0x8C00);
    wr16(BLADE + 0x206, 0x65);
    wr32(BLADE + 0x20C, 0xF808F808u);
    wr32(BLADE + 0x208, 0xF010F010u);
    wr8(BLADE_FLAGS, 3);
}

/* (loc_56770) Held, the facing from the body, the hit parts part 4, parts 1 and 2 placed from
 * the body's parts 13, its angle from the body's part 14, on screen, the handle's angle
 * turns 8 a frame to $140 (to $100 the other way without the flags' bit 0, never run). */
static void blade_held(uint16_t obj)
{
    cpu_charge_insn(8 + 20 + 16 + 16 + 20 + 20 + 20 + 18);    /* to the bsr.w */
    setw(obj, 0x54, rd16(FORM + 0x54));
    setw(obj, 0x48, 0xD160);
    setw(obj, 0x4A, 0xD160);
    setw(obj, 0x190, rd16(FORM + 0x4F0));
    setw(obj, 0x194, rd16(FORM + 0x4F4));
    setw(obj, 0x56, rd16(FORM + 0x536));
    Force1BladeDraw(obj, (uint16_t)seven_d3);
    uint16_t d5 = 8, d6 = 0x1F8;
    /* moveq, move.w, btst, the cmpi and its beq.w, the six turns 104, rts */
    if (!bit8(BLADE_FLAGS, 0)) {    /* never ran */
        if (w(obj, 0xB6) == 0x100) { cpu_charge_insn(36 + 16 + 10 + 16); return; }
        cpu_charge_insn(36 + 16 + 12 + 104 + 16);
        setw(obj, 0xB6, (uint16_t)((w(obj, 0xB6) - d5) & d6));
        setw(obj, 0x116, w(obj, 0xB6));
        setw(obj, 0x176, (uint16_t)((w(obj, 0x176) + d5) & d6));
        setw(obj, 0x1D6, w(obj, 0x176));
        return;
    }
    if (w(obj, 0xB6) == 0x140) { cpu_charge_insn(38 + 16 + 10 + 16); return; }
    setw(obj, 0xB6, (uint16_t)((w(obj, 0xB6) + d5) & d6));
    setw(obj, 0x116, w(obj, 0xB6));
    setw(obj, 0x176, (uint16_t)((w(obj, 0x176) - d5) & d6));
    setw(obj, 0x1D6, w(obj, 0x176));
    /* the second cmpi #$140 and its bne.w (to the rts at $0568E2 when taken) */
    cpu_charge_insn(38 + 16 + 12 + 104 + 16 + (w(obj, 0xB6) == 0x140 ? 12 : 10) + 16);
}

/* $05671A. Type $47C, the blade (d3 the body's facing as its frame left it), with the flags'
 * bit 1 (held) and bit 4 (the throw) the throw, bit 1 off, part 5 flying harmful with its
 * box, the hit parts part 5, a spin of 4.5 a frame the way it faces (+$23C the mirror), then
 * on screen. Held otherwise. Without bit 1, bit 5 takes it back, bit 1 on, part 5 harmless,
 * held. Else flying, the spin on by $20 round (a sound at 0), part 4 at a quarter turn, the
 * life down (at 0 part 0 harmful, never run), on screen, then the speeds toward the aim
 * (+$23C, or the aim at the body's part 13 with bit 7), each bounded by 8 times its
 * component. */
void Force1Blade(uint16_t obj)
{
    /* charged by instruction (the 68000's times, Force1BladeDraw, Force1BladeAim and the sound
     * charge their own), the median was 282 */
    if (bit8(BLADE_FLAGS, 1)) {
        int thrown = bit8(BLADE_FLAGS, 4);
        clr8(BLADE_FLAGS, 4);
        if (!thrown) {
            cpu_charge_insn(16 + 12 + 20 + 10);
            blade_held(obj);
            return;
        }
        clr8(BLADE_FLAGS, 1);
        setw(obj, 0x1E2, 0xD00);
        wr8(O(obj, 0x201), 0xC0);
        wr8(O(obj, 0x203), 0x10);
        setw(obj, 0x48, 0xD1C0);
        setw(obj, 0x4A, 0xD1C0);
        uint32_t d0 = 0x48000;
        setw(obj, 0x23C, 0);
        if (!w(obj, 0x54)) {
            d0 = (uint32_t)-(int32_t)d0;
            setw(obj, 0x23C, 0x100);
        }
        wr32(O(obj, 0x1F8), d0);
        /* to the tst.w 196, bne.s (or neg.l and the move.w), move.l, bra.w Force1BladeDraw */
        cpu_charge_insn(196 + (w(obj, 0x54) ? 10 : 8 + 6 + 16) + 16 + 10);
        Force1BladeDraw(obj, (uint16_t)seven_d3);
        return;
    }
    int back = bit8(BLADE_FLAGS, 5);
    clr8(BLADE_FLAGS, 5);
    if (back) {
        cpu_charge_insn(16 + 10 + 20 + 8 + 20 + 16 + 16 + 16 + 10);
        set8(BLADE_FLAGS, 1);
        setw(obj, 0x1E2, 0);
        wr8(O(obj, 0x201), 0x80);
        wr8(O(obj, 0x203), 0x10);
        blade_held(obj);
        return;
    }
    uint16_t d1 = (uint16_t)((w(obj, 0x56) + 0x20) & 0x1E0);
    setw(obj, 0x56, d1);
    cpu_charge_insn(16 + 10 + 20 + 10 + 12 + 8 + 8 + 12);
    if (!d1) {
        cpu_charge_insn(8 + 8 + 20);
        QueueSoundUnless2(0xC6);
    } else {
        cpu_charge_insn(10);
    }
    d1 = 0x100;
    setw(obj, 0x236, d1);
    addw(O(obj, 0x5C), -1);
    /* move.w, move.w, subq.w, bne.s, bset and bra.s, or bpl.s (and the move.w), bsr.w */
    if (!w(obj, 0x5C)) {    /* never ran */
        cpu_charge_insn(36 + 8 + 20 + 10 + 18);
        set8(O(obj, 0x21), 6);
    } else if ((int16_t)w(obj, 0x5C) < 0) {
        cpu_charge_insn(36 + 10 + 8 + 16 + 18);
        setw(obj, 0x5C, 0xFFFF);
    } else {
        cpu_charge_insn(36 + 10 + 10 + 18);
    }
    Force1BladeDraw(obj, (uint16_t)seven_d3);
    d1 = (uint16_t)(rd16(v_camX) + w(obj, 0x10));
    uint16_t d2 = w(obj, 0x23C);
    d2_w(d2);
    if (bit8(BLADE_FLAGS, 7)) {
        cpu_charge_insn(52 + 8 + 18);
        d2 = Force1BladeAim(obj);
    } else {
        cpu_charge_insn(52 + 10);
    }
    int32_t d0 = cosine(d2), dy = sine(d2);
    int32_t d2l = d0 << 3, d3 = dy << 3;
    reg_d2 = (uint32_t)d2l;
    seven_d3 = (uint32_t)d3;
    /* lea, the two reads, four ext.l and move.l, the two asl.l #3, tst.l, 88, then each speed's
     * bmi.s, add.l, its sign's branch, cmp.l and the bound's branch (and the move.l) */
    uint32_t c = 88;
    if (d2l >= 0) {
        addl(O(obj, 0x1FC), (uint32_t)d0);
        if ((int32_t)rd32(O(obj, 0x1FC)) < 0) c += 8 + 24 + 10;
        else if (d2l < (int32_t)rd32(O(obj, 0x1FC))) { c += 8 + 24 + 8 + 18 + 8 + 16 + 10; wr32(O(obj, 0x1FC), (uint32_t)d2l); }
        else c += 8 + 24 + 8 + 18 + 10;
    } else {
        addl(O(obj, 0x1FC), (uint32_t)d0);
        if ((int32_t)rd32(O(obj, 0x1FC)) >= 0) c += 10 + 24 + 10;
        else if (d2l >= (int32_t)rd32(O(obj, 0x1FC))) { c += 10 + 24 + 8 + 18 + 8 + 16; wr32(O(obj, 0x1FC), (uint32_t)d2l); }
        else c += 10 + 24 + 8 + 18 + 10;
    }
    c += 4 + 16;    /* tst.l d3, the rts */
    if (d3 >= 0) {
        addl(O(obj, 0x1F8), (uint32_t)dy);
        if ((int32_t)rd32(O(obj, 0x1F8)) < 0) c += 8 + 24 + 10;
        else if (d3 < (int32_t)rd32(O(obj, 0x1F8))) { c += 8 + 24 + 8 + 18 + 8 + 16; wr32(O(obj, 0x1F8), (uint32_t)d3); }
        else c += 8 + 24 + 8 + 18 + 10;
    } else {
        addl(O(obj, 0x1F8), (uint32_t)dy);
        if ((int32_t)rd32(O(obj, 0x1F8)) >= 0) c += 10 + 24 + 10;
        else if (d3 >= (int32_t)rd32(O(obj, 0x1F8))) { c += 10 + 24 + 8 + 18 + 8 + 16; wr32(O(obj, 0x1F8), (uint32_t)d3); }
        else c += 10 + 24 + 8 + 18 + 10;
    }
    cpu_charge_insn(c);
}

/* $056924. The blade's six parts on screen, mirrored by d3. */
void Force1BladeDraw(uint16_t obj, uint16_t flip)
{
    /* charged by instruction (moveq, jmp MetaUpdateD3), MetaUpdateD3 has no cost of its own (its
     * time this routine's on the oracle), and the helpers it shares with MetaPlaceFrom and
     * MetaScreen charge their own copies of its loops, 16 cycles short of its, the median was
     * 2,950, and with those charges on top it counted the work twice */
    cpu_charge_insn(4 + 12 + 16);
    MetaUpdateD3(obj, 4, flip);
}

/* $05692C. The angle from part 4 to the body's part 13, as AngleIndex. */
uint16_t Force1BladeAim(uint16_t obj)
{
    uint16_t dx = (uint16_t)(rd16(BLADE_AIM_X) - w(obj, 0x1F0));
    uint32_t d1 = (uint16_t)(rd16(BLADE_AIM_Y) - w(obj, 0x1F4)), a0;
    return AngleIndex(dx, &d1, &a0);
}
