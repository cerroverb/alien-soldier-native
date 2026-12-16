/* The two-footed boss of the attract demo and stage 0 (type $30), a metasprite of 25 parts
 * (MetaBuild's lists at $349B6, the root at $C620) driven by poses, each a set of fifteen 8.8 angles at $9400
 * tweened to the bytes at $383F8 by the sequences at $3832C-$383EE. It stands on one foot
 * (the parts at $CB60 and $CF80), steps, stomps, jumps, leaps across the arena, and throws
 * bouncing balls (type $158). Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define ANGLES 0x9400u              /* 15 entries, an 8.8 angle and its step (two words each) */
#define LEGS_A 0x940Cu              /* the entries 3-5 and 6-8, a leg's three angles, each side */
#define LEGS_B 0x9418u
#define LEGS_C 0x9424u              /* the entries 9-11 and 12-14, the other leg's */
#define LEGS_D 0x9430u
#define POSES 0x0383F8u             /* the poses' angle bytes, 15 each, from the sequences' offsets */
#define OFFSETS 0x034A36u           /* AnglesTween's offsets, 15 bytes */
#define FOOT_A 0xCB60u              /* the two feet, the parts 14 and 25 of a root at $C620 */
#define FOOT_B 0xCF80u
#define FLOOR 0x14E                 /* a foot's y on the floor */
#define HEAD_ART 0xC8u              /* the head (the part 2), its art (+8) and attribute (+$E) */
#define HEAD_ATTR 0xCEu
#define ART_OPEN 0xEB720u           /* the head's two arts */
#define ART_SHUT 0xEB732u
#define FOOT_ART 0xEB77Au           /* a foot's art lifted */
#define TIMER 0x11Cu                /* words of the root's own, a counter, the foot lifted, */
#define FOOT_UP 0x11Eu              /* the foot stood on, a second counter, the stage (frames */
#define FOOT_DOWN 0x17Eu            /* passed since the last choice), the arena x, a pose */
#define TIMER2 0x17Cu               /* count, the flags of the step, the poses passed and the */
#define STAGE 0x1DEu                /* pose that began this frame */
#define ARENA_X 0xBCu
#define POSE_COUNT 0x29Cu
#define STEP_FLAGS 0x23Cu
#define POSE_NEW 0x23Eu
#define SEQ_STAND 0x03832Cu         /* the pose sequences */
#define SEQ_IDLE 0x038332u
#define SEQ_IDLE_SLOW 0x038344u
#define SEQ_TIRED 0x038356u
#define SEQ_STEP_A 0x038360u
#define SEQ_STEP_B 0x03836Eu
#define SEQ_CROUCH 0x03837Cu
#define SEQ_CROUCH3 0x038394u
#define SEQ_CROUCH2 0x0383A0u
#define SEQ_SLIDE 0x0383B6u
#define SEQ_LUNGE 0x0383C0u
#define SEQ_LUNGE_END 0x0383CEu
#define SEQ_THROW_POSE 0x0383D4u
#define SEQ_THROW 0x0383E2u
#define SEQ_DEATH 0x0383EEu
#define SEQ_SWAY 0x038322u

static void next_state(uint16_t obj) { wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2)); }

static void intro_start(uint16_t obj);
static void stand_resume(uint16_t obj);
static void stand_start(uint16_t obj);
static void stand_pose(uint16_t obj);
static void tired_start(uint16_t obj);
static void step_a_start(uint16_t obj);
static void step_b_start(uint16_t obj);
static void jump_start(uint16_t obj);
static void leap_start(uint16_t obj);
static void leap(uint16_t obj);
static void crouch3_start(uint16_t obj);
static void throw_start(uint16_t obj);

/* $0374C6. Type $30, once built (+8), the flash's colours and the arena x (+$BC), dead
 * (v_bossHealth 0 with no flash under way), the fall (loc_37D3A). Its state (the table at
 * $3750E from $37542). */
void Biped(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 138 on entry, 86 on leaving),
     * the state's jump, move.w 12, movea.w (pc,d0) 14, adda.l 16, jmp (a0) 8 */
    uint32_t c = 12;
    if (!rd16(O(obj, 4))) c += 10;
    else if (c += 12 + 12, !rd16(O(obj, 8))) c += 10;
    else {
        c += 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, !rd16(v_bossHealth)) {
            cpu_charge_insn(c + 10);
            BipedDieStart(obj);
            return;
        } else c += 12;
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        wr16(O(obj, ARENA_X), (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10))));
        c = 12 + 12 + 12;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);
    BossState(obj, 0x03750E, 0x037542);
}

/* $037542. State 0, every other object cleared, state 2. */
void BipedClear(uint16_t obj)
{
    next_state(obj);
    wr16(O(obj, 8), 0);
    ClearObjectsBut(0x30, 0);
}

/* $037558. State 2, the 25 parts built (the lists at $349B6 and $349C6), the root's words,
 * its boxes ($1B9E4), the stage 2, facing left, its flips, the step (state 8). */
void BipedBuild(uint16_t obj)
{
    wr16(O(obj, 8), (uint16_t)(rd16(O(obj, 8)) + 1));
    wr16(v_scratch, 0x8300);
    MetaBuildRoot(obj, 14, 0x349B6, 0x349F2, 0x34A02, obj);   /* (a4, the object itself) */
    MetaBuild(obj, 10, 0x349C6, 0x349F6, 0x34A20, O(obj, 0x5A0));
    wr16(obj, 0x30);
    wr16(O(obj, 2), 0x8D00);
    wr16(O(obj, 0x962), 0xC100);
    wr16(O(obj, 0x542), 0xC100);
    wr16(O(obj, 0x550), 0x2C8);
    wr16(O(obj, 6), 0);
    ObjectsBoxes(0x1B9E4);
    wr16(O(obj, STAGE), 2);
    wr16(O(obj, 0x54), 0x100);
    BipedFaceSet(obj);
    step_a_start(obj);
}

/* (loc_375D8) The intro, state $1A, $30 frames. */
static void intro_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x1A);
    wr16(O(obj, TIMER), 0x30);
    BipedIntroWait(obj);
}

/* $0375E4. State $1A, the counter, then the message 1, state $1C. */
void BipedIntroWait(uint16_t obj)
{
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) < 0) {
        next_state(obj);     /* (never ran, the message started on the count's end) */
        BipedIntroMessage(obj);
        return;
    }
    next_state(obj);
    MessageStart(1);
    stand_pose(obj);
}

/* $0375FE. State $1C, the idle pose until the stage timer ends, then the flash flags cleared,
 * the camera's least x $40 back, the stage 0, state 6 for $30 frames. */
void BipedIntroMessage(uint16_t obj)
{
    if (rd16(v_stageTimer)) {
        stand_pose(obj);
        return;
    }
    wr8(v_flashFlags, 0);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0x40));
    wr16(O(obj, STAGE), 0);
    wr16(O(obj, 4), 6);
    wr16(O(obj, TIMER), 0x30);
    BipedChoose(obj);
}

/* $037648. State $24 (no state sets it), the sway sequence ($38322), the blink. */
void BipedSway(uint16_t obj)
{
    BipedPose(obj, SEQ_SWAY);
    BipedUpdateBlink(obj);
}

/* (loc_37656) Standing again on the foot that is down, the pose kept through the state's
 * reset, (loc_37676) standing anew. Both state 4 with no step flags. */
static void stand_resume(uint16_t obj)
{
    wr16(v_scratch, rd16(O(obj, 0x58)));
    wr16(v_scratch + 2, rd16(O(obj, 0xC)));
    BipedStateFoot(obj, 4);
    wr16(O(obj, 0x58), rd16(v_scratch));
    wr16(O(obj, 0xC), rd16(v_scratch + 2));
    wr16(O(obj, STEP_FLAGS), 0);
    BipedStand(obj);
}

static void stand_start(uint16_t obj)
{
    BipedStateFoot(obj, 4);
    wr16(O(obj, STEP_FLAGS), 0);
    BipedStand(obj);
}

/* $037680. State 4, the standing sequence, the lifted foot's art, at its end, the pose and
 * count reset, the root its own parent, the intro before the first fight (stage set), else
 * state 6 for ($1E0 - v_bossCounter) / 32 + 2 frames. */
void BipedStand(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x58)) >= 0) {
        BipedPose(obj, SEQ_STAND);
        BipedUpdateBlink(obj);
        wr32(O(rd16(O(obj, FOOT_UP)), 8), FOOT_ART);
        return;
    }
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, POSE_COUNT), 0);
    wr16(O(obj, 0x48), obj);
    if (rd16(O(obj, STAGE))) {
        intro_start(obj);
        return;
    }
    next_state(obj);
    uint16_t d0 = (uint16_t)(0x1E0 - rd16(v_bossCounter));
    d0 = (uint16_t)((int16_t)d0 >> 5);
    wr16(O(obj, TIMER), (uint16_t)(d0 + 2));
    BipedChoose(obj);
}

/* $0376D0. State 6, the idle pose while the counter runs and until a pose begins, the
 * counter at 0 (v_bossCounter) tires it. Then by the random word, no bit of $C800, a
 * throw, the player within $A8 and over $3600 health or bit 0, a leap, else bits 2 and 4
 * clear, a jump, else a throw, within $F8 and bits 4-6 clear, a jump, else a step after
 * 1-8 frames. */
void BipedChoose(uint16_t obj)
{
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) >= 0 || !rd16(O(obj, POSE_NEW))) {
        stand_pose(obj);
        return;
    }
    if (!rd16(v_bossCounter)) {
        tired_start(obj);
        return;
    }
    uint16_t d7 = rd16(v_random);
    if (!(d7 & 0xC800)) {
        throw_start(obj);
        return;
    }
    uint16_t dx, dy;
    uint32_t one;
    uint16_t d = PlayerDistance(obj, &dx, &dy, &one);
    if ((int16_t)(d - 0xA8) < 0) {
        if ((int16_t)(rd16(v_bossHealth) - 0x3600) < 0 || (d7 & 1)) {
            leap_start(obj);
            return;
        }
        if (!(d7 & 0x14)) {
            jump_start(obj);
            return;
        }
        throw_start(obj);
        return;
    }
    if ((int16_t)(d - 0xF8) < 0 && !(d7 & 0x70)) {
        jump_start(obj);
        return;
    }
    wr16(O(obj, TIMER), (uint16_t)((d7 & 7) + 1));
    step_b_start(obj);
}

/* (loc_3773E) The idle sequence (the slow one from frame $E0 of each $100), the blink, the
 * lifted foot on the floor, the facing. */
static void stand_pose(uint16_t obj)
{
    uint32_t seq = SEQ_IDLE;
    if ((int16_t)((rd16(v_gameFrames) & 0xFF) - 0xE0) >= 0) seq = SEQ_IDLE_SLOW;
    BipedPose(obj, seq);
    BipedUpdateBlink(obj);
    wr16(O(rd16(O(obj, FOOT_UP)), 0x14), FLOOR);
    BipedFace(obj);
}

/* (loc_3776E) Tired, state $32 for $B4 frames, the pose reset, the root its own parent. */
static void tired_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x32);
    wr16(O(obj, TIMER), 0xB4);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x48), obj);
    BipedTired(obj);
}

/* $037788. State $32, v_bossCounter up 3 a frame, the tired sequence, both feet lifted on
 * the floor, the blink, at the count's end, standing. */
void BipedTired(uint16_t obj)
{
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) < 0) {
        stand_start(obj);
        return;
    }
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 3));
    BipedPose(obj, SEQ_TIRED);
    BipedUpdate(obj);
    wr32(O(obj, 0x548), FOOT_ART);
    wr16(O(obj, 0x554), FLOOR);
    wr32(O(obj, 0x968), FOOT_ART);
    wr16(O(obj, 0x974), FLOOR);
    BipedBlink(obj);
}

/* (loc_377C4) The step off the first foot, state 8. */
static void step_a_start(uint16_t obj)
{
    BipedStateFoot(obj, 8);
    BipedStepPoseA(obj);
}

/* $0377CA. State 8, the step's sequence until its third pose, the foot down's art lifted,
 * then the step (state $A). */
void BipedStepPoseA(uint16_t obj)
{
    if (rd16(O(obj, POSE_COUNT)) == 2) {
        BipedStepStart(obj, 10);
        BipedStepA(obj);
        return;
    }
    BipedPose(obj, SEQ_STEP_A);
    BipedUpdateBlink(obj);
    wr32(O(rd16(O(obj, 0x48)), 8), FOOT_ART);
}

/* The step's flight (states $A and $E), the fall $5000 a frame, with the moving foot (`up`
 * when facing left, `down` else) at the floor, the stomp, then the next step unless it ran
 * over the arena ($D60 with the stage set, $C70-$D10 without) or the counter ran out, standing
 * (`turn`, the legs swapped first). Within $70 of the player with the random bits of `mask`,
 * a jump or a leap (bits 1-2 of the random byte). */
static void step(uint16_t obj, uint16_t up, uint16_t down, uint32_t seq, void (*again)(uint16_t), int turn, uint16_t mask)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x5000);
    int under = (int32_t)rd32(O(obj, 0x1C)) < 0;
    uint16_t foot = rd16(O(obj, 6)) ? down : up;
    if (under || (int16_t)(rd16(O(foot, 0x14)) - FLOOR) < 0) {
        BipedPose(obj, seq);
        BipedUpdateBlink(obj);
        return;
    }
    BipedStomp(obj);
    int over = !rd16(O(obj, STAGE)) && (int16_t)rd16(v_bossCounter) < 0;   /* (the stomp's N) */
    if (!over) {
        if (rd16(O(obj, STAGE))) {
            if ((int16_t)(rd16(O(obj, ARENA_X)) - 0xD60) < 0) over = 1;
            else { again(obj); return; }
        } else if ((int16_t)(rd16(O(obj, ARENA_X)) - 0xC70) < 0 || (int16_t)(rd16(O(obj, ARENA_X)) - 0xD10) >= 0) {
            over = 1;
        } else {
            wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
            over = (int16_t)rd16(O(obj, TIMER)) < 0;
        }
    }
    if (over) {
        if (turn) BipedSwapLegs(obj);
        stand_start(obj);
        return;
    }
    wr16(O(obj, STEP_FLAGS), 2);
    uint16_t dx, dy;
    uint32_t one;
    if ((int16_t)(PlayerDistance(obj, &dx, &dy, &one) - 0x70) >= 0 || !(rd16(v_random) & mask)) {
        again(obj);
        return;
    }
    if (turn) BipedSwapLegs(obj);
    if (!(rd8(v_random) & 6)) leap_start(obj);
    else jump_start(obj);
}

/* $0377F6. State $A, the first step's flight (the step sequence held), then the other
 * foot's step, a jump or a leap. */
void BipedStepA(uint16_t obj)
{
    step(obj, FOOT_B, FOOT_A, SEQ_STEP_A, step_b_start, 1, 0x1E);
}

/* (loc_3788C) The step off the other foot, state $C. */
static void step_b_start(uint16_t obj)
{
    BipedStateFoot2(obj, 12);
    BipedStepPoseB(obj);
}

/* $037892. State $C, the other foot's step sequence until its third pose, then the step
 * (state $E). */
void BipedStepPoseB(uint16_t obj)
{
    if (rd16(O(obj, POSE_COUNT)) == 2) {
        BipedStepStart(obj, 14);
        BipedStepB(obj);
        return;
    }
    BipedPose(obj, SEQ_STEP_B);
    BipedUpdateBlink(obj);
    wr32(O(rd16(O(obj, 0x48)), 8), FOOT_ART);
}

/* $0378BE. State $E, the other foot's flight, then the first foot's step again, a jump or a
 * leap. (The counter's end here was never reached.) */
void BipedStepB(uint16_t obj)
{
    step(obj, FOOT_A, FOOT_B, SEQ_STEP_B, step_a_start, 0, 0x7800);
}

/* $03795A. The step's flight, state d0, the root its own parent, up $1C000 and 4 a frame
 * forward (by +$54). */
void BipedStepStart(uint16_t obj, uint16_t state)
{
    wr16(O(obj, 4), state);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x1C), 0xFFFE4000);
    wr32(O(obj, 0x18), 0x40000);
    if (rd16(O(obj, 0x54))) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
}

/* $037982. The stomp, the sound $AF, the shake 2, v_bossCounter down $A in the fight. */
void BipedStomp(uint16_t obj)
{
    QueueSoundUnless2(0xAF);
    wr16(v_shakeLevelA, 2);
    if (!rd16(O(obj, STAGE))) wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0xA));
}

/* (loc_379A0) The jump, facing the player, state $10. */
static void jump_start(uint16_t obj)
{
    BipedFace(obj);
    BipedStateFoot(obj, 16);
    BipedCrouch(obj);
}

/* $0379AA. State $10, the crouch sequence until its fourth pose, then v_bossCounter down
 * $3C, the shake, up $D0000 and $38000 a frame forward ($28000 after a step), state $12. */
void BipedCrouch(uint16_t obj)
{
    if (rd16(O(obj, POSE_COUNT)) != 3) {
        BipedPose(obj, SEQ_CROUCH);
        BipedUpdate(obj);
        BipedBlink(obj);
        return;
    }
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x3C));
    next_state(obj);
    wr16(v_shakeLevelA, 2);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x1C), 0xFFF30000);
    wr32(O(obj, 0x18), 0x38000);
    if (!rd16(O(obj, STEP_FLAGS))) wr32(O(obj, 0x18), 0x28000);
    if (rd16(O(obj, 0x54))) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    BipedJump(obj);
}

/* $037A04. State $12, the fall $C000 a frame, the crouch held, coming down with the standing
 * foot past $142, the root raised by the overshoot, the sound $A1, the shake 4, the pose
 * reset, the speed quartered, up $60000, state $14. */
void BipedJump(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0xC000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0) {
        uint16_t d0 = (uint16_t)(rd16(O(rd16(O(obj, FOOT_DOWN)), 0x14)) - 0x142);
        if ((int16_t)d0 >= 0) {
            wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) - d0));
            QueueSoundUnless2(0xA1);
            wr16(v_shakeLevelA, 4);
            wr16(O(obj, 0x58), 0);
            wr16(O(obj, 0xC), 0xFFFF);
            next_state(obj);
            wr32(O(obj, 0x1C), 0xFFFA0000);
            wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 2));
            BipedLand(obj);
            return;
        }
    }
    BipedPose(obj, SEQ_CROUCH);
    BipedUpdate(obj);
}

/* $037A60. State $14, the fall $6000 a frame with the standing sequence, coming down with the
 * standing foot on the floor, standing again. */
void BipedLand(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x6000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 && (int16_t)(rd16(O(rd16(O(obj, FOOT_DOWN)), 0x14)) - FLOOR) >= 0) {
        stand_resume(obj);
        return;
    }
    BipedPose(obj, SEQ_STAND);
    BipedUpdate(obj);
    BipedBlink(obj);
}

/* (loc_37A8A) The leap, facing the player, state $26. */
static void leap_start(uint16_t obj)
{
    BipedFace(obj);
    BipedStateFoot(obj, 38);
    BipedCrouch2(obj);
}

/* (loc_37AAA) The leap itself, the sound $D1, state $28, the shake, up $88000 and $1F000 a
 * frame back (by +$54). */
static void leap(uint16_t obj)
{
    QueueSoundUnless2(0xD1);
    wr16(O(obj, 4), 0x28);
    wr16(v_shakeLevelA, 2);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x1C), 0xFFF78000);
    wr32(O(obj, 0x18), 0xFFFE1000);
    if (rd16(O(obj, 0x54))) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    BipedLeap(obj);
}

/* $037A94. State $26, the leap's crouch sequence until its fourth pose, then the leap. */
void BipedCrouch2(uint16_t obj)
{
    if (rd16(O(obj, POSE_COUNT)) == 3) {
        leap(obj);
        return;
    }
    BipedPose(obj, SEQ_CROUCH2);
    BipedUpdate(obj);
}

/* $037AE2. State $28, the body turned $10 a frame, the fall $8000 a frame, the crouch held,
 * coming down with the standing foot past $14A, v_bossCounter down $58, and (unless it ran
 * out, or the boss is past the arena's edge, $D38 facing right, $C48 facing left) with the
 * random bits $380, the player within $88 or the distance without the bits of $2A00 (a random
 * byte loaded under a word mask), a third crouch (state $30). Else the landing (state $2A), the pose reset, the shake, the standing foot the parent
 * and on the floor, no fall. */
void BipedLeap(uint16_t obj)
{
    wr16(O(obj, 0x56), (uint16_t)(rd16(O(obj, 0x56)) - 0x10));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x8000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0 || (int16_t)(rd16(O(rd16(O(obj, FOOT_DOWN)), 0x14)) - 0x14A) < 0) {
        BipedPose(obj, SEQ_CROUCH2);
        BipedUpdate(obj);
        return;
    }
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x58));
    if ((int16_t)rd16(v_bossCounter) >= 0) {
        int in;
        if (rd16(O(obj, 0x54))) in = (int16_t)(rd16(O(obj, ARENA_X)) - 0xD38) < 0;
        else in = (int16_t)(rd16(O(obj, ARENA_X)) - 0xC48) >= 0;
        if (in && (rd16(v_random) & 0x380)) {
            uint16_t dx, dy;
            uint32_t one;
            uint16_t d = PlayerDistance(obj, &dx, &dy, &one);
            if ((int16_t)(d - 0x88) < 0 || !(d & 0x2A00)) {   /* (move.b of the random byte, then
                                                                  andi.w #$2A00, the distance's bits) */
                crouch3_start(obj);
                return;
            }
        }
    }
    next_state(obj);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(v_shakeLevelA, 2);
    wr16(O(obj, 0x56), 0);
    wr16(O(obj, 0x48), obj);
    uint16_t foot = rd16(O(obj, FOOT_DOWN));
    wr16(O(obj, 0x4A), foot);
    wr16(O(foot, 0x14), FLOOR);
    wr32(O(obj, 0x1C), 0);
    BipedSlide(obj);
}

/* $037B80. State $2A, the slide sequence, the speed braked $1800 a frame toward 0, at its
 * end, the sound $D0, the head's art open, the shake 5, up $80000 and $78000 a frame forward
 * the lunge (state $2C). */
void BipedSlide(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x58)) >= 0) {
        int32_t d0 = 0x1800;
        if ((int32_t)rd32(O(obj, 0x18)) < 0) d0 = -d0;
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - (uint32_t)d0);
        BipedPose(obj, SEQ_SLIDE);
        BipedUpdate(obj);
        return;
    }
    next_state(obj);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    QueueSoundUnless2(0xD0);
    wr32(O(obj, HEAD_ART), ART_OPEN);
    wr16(v_shakeLevelA, 5);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x1C), 0xFFF80000);
    wr32(O(obj, 0x18), 0x78000);
    if (rd16(O(obj, 0x54))) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    BipedLunge(obj);
}

/* $037BEE. State $2C, the fall $8000 a frame with the lunge sequence, coming down with the
 * standing foot past $14C, the sound $A1, the pose reset, the head's art shut, the body
 * straight, the standing foot the parent and on the floor, no fall, the speed quartered, $A
 * frames of the lunge's end (state $2E). */
void BipedLunge(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x8000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0 || (int16_t)(rd16(O(rd16(O(obj, FOOT_DOWN)), 0x14)) - 0x14C) < 0) {
        BipedPose(obj, SEQ_LUNGE);
        BipedUpdate(obj);
        return;
    }
    QueueSoundUnless2(0xA1);
    next_state(obj);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr32(O(obj, HEAD_ART), ART_SHUT);
    wr16(O(obj, 0x56), 0);
    wr16(O(obj, TIMER2), 0xA);
    wr16(O(obj, 0x48), obj);
    uint16_t foot = rd16(O(obj, FOOT_DOWN));
    wr16(O(obj, 0x4A), foot);
    wr16(O(foot, 0x14), FLOOR);
    wr32(O(obj, 0x1C), 0);
    wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 2));
    BipedLungeEnd(obj);
}

/* $037C5E. State $2E, the lunge's end sequence for the count, then standing. */
void BipedLungeEnd(uint16_t obj)
{
    wr16(O(obj, TIMER2), (uint16_t)(rd16(O(obj, TIMER2)) - 1));
    if ((int16_t)rd16(O(obj, TIMER2)) < 0) {
        stand_start(obj);
        return;
    }
    BipedPose(obj, SEQ_LUNGE_END);
    BipedUpdate(obj);
}

/* (loc_37C74) A third crouch after a leap, state $30, the shake 3, the head's art open, the
 * body straight. */
static void crouch3_start(uint16_t obj)
{
    BipedStateFoot(obj, 48);
    wr16(v_shakeLevelA, 3);
    wr32(O(obj, HEAD_ART), ART_OPEN);
    wr16(O(obj, 0x56), 0);
    BipedCrouch3(obj);
}

/* $037C8C. State $30, the third crouch's sequence until its fourth pose, then the leap. */
void BipedCrouch3(uint16_t obj)
{
    if (rd16(O(obj, POSE_COUNT)) == 3) {
        leap(obj);
        return;
    }
    BipedPose(obj, SEQ_CROUCH3);
    BipedUpdate(obj);
}

/* (loc_37CA4) The throw, state $16 on the other foot. */
static void throw_start(uint16_t obj)
{
    BipedStateFoot2(obj, 22);
    BipedThrowPose(obj);
}

/* $037CAA. State $16, the throw's sequence, at its end, state $18 for $20 frames, the pose
 * reset. */
void BipedThrowPose(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x58)) >= 0) {
        BipedPose(obj, SEQ_THROW_POSE);
        BipedUpdate(obj);
        return;
    }
    next_state(obj);
    wr16(O(obj, TIMER), 0x20);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x48), obj);
    BipedThrow(obj);
}

/* $037CD6. State $18, the shake 1, the count over and a pose begun, standing (state 4) for
 * $40 frames on the standing foot. Else v_bossCounter down 1 every other frame, a ball, the
 * throwing sequence, the blink, the lifted foot on the floor. */
void BipedThrow(uint16_t obj)
{
    wr16(v_shakeLevelA, 1);
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) < 0 && rd16(O(obj, POSE_NEW))) {
        wr16(O(obj, 4), 4);
        wr16(O(obj, 0x58), 0);
        wr16(O(obj, 0xC), 0xFFFF);
        wr16(O(obj, TIMER), 0x40);
        wr16(O(obj, 0x48), rd16(O(obj, 0x4A)));
        wr16(O(obj, POSE_COUNT), 0);
        BipedStand(obj);
        return;
    }
    if (bit8(v_gameFrames + 1, 1)) wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 1));
    BipedBall(obj);
    BipedPose(obj, SEQ_THROW);
    BipedUpdate(obj);
    BipedBlink(obj);
    wr16(O(rd16(O(obj, FOOT_UP)), 0x14), FLOOR);
}

/* (loc_37D3A) Dead, state $1E, the timer stopped, the flash flags 2, every object harmless,
 * the root its own parent, one bounce, the body straight, the pose reset, up $20000 and
 * $20000 a frame right facing right, left (facing left) from $CC0 on. Never ran. */
void BipedDieStart(uint16_t obj)
{
    wr16(O(obj, 4), 0x1E);
    set8(v_timerStop, 0);
    wr8(v_flashFlags, 2);
    ObjectsHarmless();
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr16(O(obj, TIMER), 1);
    wr16(O(obj, 0x56), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr32(O(obj, 0x1C), 0xFFFE0000);
    wr32(O(obj, 0x18), 0x20000);
    wr16(O(obj, 0x54), 0x100);
    if ((int16_t)(rd16(O(obj, ARENA_X)) - 0xCC0) >= 0) {
        wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
        wr16(O(obj, 0x54), 0);
    }
    BipedDie(obj);
}

/* $037D9A. State $1E, facing the player, the body turned 8 a frame to $180, the flash's
 * line, the death pose, the fall $4000 a frame, down past $148, the shake 5 and 2, one
 * bounce up $20000, then no speed, y $148, state $20. Never ran. */
void BipedDie(uint16_t obj)
{
    BipedFace(obj);
    if (rd16(O(obj, 0x56)) != 0x180) {
        wr16(O(obj, 0x56), (uint16_t)(rd16(O(obj, 0x56)) - 8));
        wr16(O(obj, 0x56), rd16(O(obj, 0x56)) & 0x1FE);
    }
    FlashLine1();
    BipedDeathPose(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0) return;
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x148) < 0) return;
    wr16(v_shakeLevelA, 5);
    wr16(v_shakeLevelB, 2);
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if ((int16_t)rd16(O(obj, TIMER)) >= 0) {
        wr32(O(obj, 0x1C), 0xFFFE0000);
        return;
    }
    next_state(obj);
    wr16(O(obj, TIMER), 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 0x14), 0x148);
}

/* $037E00. State $20, the flash's line, the count up, at $A0, the fade (state $22, no
 * drawing, $14 frames, every other object cleared), from $90, the palette tinted by the
 * count past it, the shake 4 and 2, the death pose. Never ran. */
void BipedDeathFlash(uint16_t obj)
{
    FlashLine1();
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) + 1));
    uint16_t d0 = rd16(O(obj, TIMER));
    if ((int16_t)(d0 - 0xA0) >= 0) {
        next_state(obj);
        wr16(O(obj, 2), 0);
        wr16(O(obj, 6), 0x14);
        ClearObjectsBut(48, 0);
        BipedFade(obj);
        return;
    }
    d0 = (uint16_t)(d0 - 0x90);
    if ((int16_t)d0 >= 0) BipedTint(d0);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 2);
    BipedDeathPose(obj);
}

/* $037E2A. The death pose, the debris, the death sequence, the parts updated, the head's
 * art open, its attribute's bit 12 set (bit 4 of its first byte) and bit 11 flipped. Never ran. */
void BipedDeathPose(uint16_t obj)
{
    BipedDebris(obj);
    BipedPose(obj, SEQ_DEATH);
    BipedUpdate(obj);
    wr32(O(obj, HEAD_ART), ART_OPEN);
    set8(O(obj, HEAD_ATTR), 4);
    wr16(O(obj, HEAD_ATTR), rd16(O(obj, HEAD_ATTR)) ^ 0x800);
}

/* $037E6C. State $22, +6 down a frame, under 0, the object freed (bit 4 of +2), else the
 * palette tinted by it, $10 at most. Never ran. */
void BipedFade(uint16_t obj)
{
    wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) - 1));
    uint16_t d0 = rd16(O(obj, 6));
    if ((int16_t)d0 < 0) {
        set8(O(obj, 2), 4);
        return;
    }
    if ((int16_t)(d0 - 0x10) < 0) {
        BipedTint(d0);
        return;
    }
    BipedTint(16);
}

/* $037E8C. The head's art shut, open for frames 2-3 of each $20 (the low 7 bits under $20
 * with bit 1), then the parts updated. */
void BipedUpdateBlink(uint16_t obj)
{
    wr32(O(obj, HEAD_ART), ART_SHUT);
    uint16_t d0 = rd16(v_gameFrames) & 0x7F;
    if ((int16_t)(d0 - 0x20) < 0 && (d0 & 2)) wr32(O(obj, HEAD_ART), ART_OPEN);
    BipedUpdate(obj);
}

/* $037EB0. The root's 25 parts placed and on screen. */
void BipedUpdate(uint16_t obj)
{
    MetaUpdate(obj, 24);
}

/* $037EB8. The head's art shut, open on frames with bit 1. */
void BipedBlink(uint16_t obj)
{
    wr32(O(obj, HEAD_ART), ART_SHUT);
    if (bit8(v_gameFrames + 1, 1)) wr32(O(obj, HEAD_ART), ART_OPEN);
}

/* (loc_37EE4) State d0 on the foot `down` (the other `up`, swapped facing right), the pose
 * and count reset, no speed, that foot the parent, on the floor, both kept (+$11E, +$17E),
 * the head's art shut. */
static void state_foot(uint16_t obj, uint16_t state, uint16_t down, uint16_t up)
{
    wr16(O(obj, 4), state);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, POSE_COUNT), 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    if (rd16(O(obj, 6))) { uint16_t t = down; down = up; up = t; }
    wr16(O(obj, 0x48), down);
    wr16(O(obj, 0x4A), down);
    wr16(O(down, 0x14), FLOOR);
    wr16(O(obj, FOOT_UP), up);
    wr16(O(obj, FOOT_DOWN), down);
    wr32(O(obj, HEAD_ART), ART_SHUT);
}

/* $037ED2. State d0 standing on the first foot ($CB60). */
void BipedStateFoot(uint16_t obj, uint16_t state)
{
    state_foot(obj, state, FOOT_A, FOOT_B);
}

/* $037EDC. State d0 standing on the other foot ($CF80). */
void BipedStateFoot2(uint16_t obj, uint16_t state)
{
    state_foot(obj, state, FOOT_B, FOOT_A);
}

/* $037F26. On even frames, a piece of debris (the list at $2ABF0) at a random spot about the
 * root (-$20 to $1F by -8 to 7), thrown up $18000. Never ran. */
void BipedDebris(uint16_t obj)
{
    if (bit8(v_gameFrames + 1, 0)) return;
    uint32_t a0, a1;
    if (!SpawnDebris(&a0, &a1)) return;
    uint16_t piece = (uint16_t)a0;
    SpawnEffectA4(piece, 0x02ABF0u);
    wr8(O(piece, 0x20), 0);
    wr32(O(piece, 0x1C), 0xFFFE8000);
    uint16_t d0 = (uint16_t)((rd8(v_random) & 0x3F) - 0x20), d1 = (uint16_t)((rd8(v_random + 1) & 0xF) - 8);
    wr16(O(piece, 0x10), (uint16_t)(d0 + rd16(O(obj, 0x10))));
    wr16(O(piece, 0x14), (uint16_t)(d1 + rd16(O(obj, 0x14))));
}

/* $037F78. The palette tinted by d0 (TintPalette). Never ran. */
void BipedTint(uint16_t level)
{
    TintPalette(level);
}

/* $037F7E. Facing the player (+$54, $100 with the player to the left), changed, the flips. */
void BipedFace(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    PlayerDistance(obj, &dx, &dy, &one);
    uint16_t d7 = rd16(O(obj, 0x54));
    wr16(O(obj, 0x54), 0x100);
    if ((int16_t)dx >= 0) wr16(O(obj, 0x54), 0);
    if (d7 == rd16(O(obj, 0x54))) return;
    BipedFaceSet(obj);
}

/* $037FA0. The flips (bit 11 of the attributes) of the root and the parts 1, 2, 3, 4, 11, 15
 * and 22 by the facing (+$54), set facing right (the head's cleared), cleared facing left. */
void BipedFaceSet(uint16_t obj)
{
    static const uint16_t attrs[] = { 0xE, 0x6E, 0xCE, 0x12E, 0x18E, 0x5AE, 0x42E, 0x84E };
    int right = !rd16(O(obj, 0x54));
    for (int i = 0; i < 8; i++) {
        uint16_t at = O(obj, attrs[i]);   /* (the attribute's first byte, its bit 3 is bit 11) */
        if ((attrs[i] == HEAD_ATTR) != right) set8(at, 3);
        else clr8(at, 3);
    }
}

/* $037FEC. On even frames, in a free slot, a ball (type $158) from the part 2's place plus
 * 8 by 8, 6 frames a frame of its art, bouncing, thrown forward at (the count's remainder
 * from $20 plus 2 plus a random 0-15) / 4 a frame and up a random 0-3 / 4, facing right,
 * mirrored and $10 to the left. */
void BipedBall(uint16_t obj)
{
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x158);
    wr16(O(slot, 2), 0x8D00);
    wr16(O(slot, 0xE), 0xC3C3);
    wr16(O(slot, 8), 0x500);
    wr16(O(slot, 0xA), 0xF8F8);
    wr8(O(slot, 0x20), 8);
    wr8(O(slot, 0x21), 0x40);
    wr32(O(slot, 0x2C), 0xFA06FA06);
    wr16(O(slot, 0x26), 0x3A);
    wr16(O(slot, 0x10), rd16(O(obj, 0xD0)));
    wr16(O(slot, 0x14), rd16(O(obj, 0xD4)));
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + 8));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) + 8));
    wr16(O(slot, 0x48), 5);
    wr16(O(slot, 0x4A), 0);
    wr32(O(slot, 0x4C), 0x1200);
    uint16_t d1 = (uint16_t)(0x20 - rd16(O(obj, TIMER)) + 2);
    uint32_t d0 = (uint16_t)((rd8(v_random) & 0xF) + d1);
    d0 = (uint32_t)((int32_t)(d0 << 16) >> 2);
    wr32(O(slot, 0x18), d0);
    d0 = rd8(v_random + 1) & 3;
    d0 = (uint32_t)(-(int32_t)(d0 << 16) >> 2);
    wr32(O(slot, 0x1C), d0);
    if (!rd16(O(obj, 0x54))) return;
    wr32(O(slot, 0x18), (uint32_t)-(int32_t)rd32(O(slot, 0x18)));
    wr32(O(slot, 0x4C), (uint32_t)-(int32_t)rd32(O(slot, 0x4C)));
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) - 0x10));
}

/* $0380A4. Type $158, the ball, with the spawn delay over, or hit (bit 7 of +$22, with bit 4
 * too, a health drop with the mask 3), it is freed. Else braked by +$4C, the fall $6000 a
 * frame, down past $144, up $28000 and no more harm, every 6 frames the next of three
 * attributes ($38114), freed after them. */
void BipedBallRun(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) {
        set8(O(obj, 2), 4);
        return;
    }
    if (bit8(O(obj, 0x22), 7)) {
        clr8(O(obj, 0x22), 7);
        if (!bit8(O(obj, 0x22), 4)) {
            set8(O(obj, 2), 4);
            return;
        }
        clr8(O(obj, 0x22), 4);
        DropHealthMaybeHere(obj, 3);
        return;
    }
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - rd32(O(obj, 0x4C)));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x6000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 && (int16_t)(rd16(O(obj, 0x14)) - 0x144) >= 0) {
        wr32(O(obj, 0x1C), 0xFFFD8000);
        wr8(O(obj, 0x21), 0);
    }
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    uint16_t d0 = rd16(O(obj, 0x4A));
    if ((int16_t)(d0 - 6) >= 0) {
        set8(O(obj, 2), 4);
        return;
    }
    wr16(O(obj, 0xE), rom16(0x038114u + d0));
    wr16(O(obj, 0x48), 6);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 2));
}

/* The angles of a group of three entries at `at` (their whole bytes, doubled to $1FE), the
 * first and the second each added to `base` (the second to the first instead, with `chained`),
 * the third to the second, to the parts whose +$56 offsets are listed (each list ends in 0).
 * -> the third */
static uint16_t chain3(uint16_t obj, uint16_t at, uint16_t base, int chained, const uint16_t *p0, const uint16_t *p1, const uint16_t *p2)
{
    uint16_t first = (uint16_t)((uint16_t)(rd8(at) << 1) + base) & 0x1FE;
    for (; *p0; p0++) wr16(O(obj, *p0), first);
    uint16_t second = (uint16_t)((uint16_t)(rd8(O(at, 4)) << 1) + (chained ? first : base)) & 0x1FE;
    for (; *p1; p1++) wr16(O(obj, *p1), second);
    uint16_t third = (uint16_t)((uint16_t)(rd8(O(at, 8)) << 1) + second) & 0x1FE;
    for (; *p2; p2++) wr16(O(obj, *p2), third);
    return third;
}

/* $03811A. The pose, with no hold left (+$C), the next entry of the sequence a1 from +$58
 * (a byte $80, a sound, its number next, a word $FFFE, the end, +$58 left so, $FFFF, from the
 * start, the count reset, else the hold (high byte) and the tween's frames (low), the pose's
 * offset next), the pose tweened, the count (+$29C) and +$23E up, with a hold left, it is
 * counted and the angles stepped. Then the parts' angles (+$56) from the entries' whole bytes
 * the parts 1-3 the first three (the second on the first), the parts 4-8 and 15-19 from the
 * entries 3-5 and 6-8 (swapped facing right) on the part 1's angle, the parts 9-14 and 20-25
 * from the entries 9-11 and 12-14 chained on the part 3's. d2, the part 18's angle. */
void BipedPose(uint16_t obj, uint32_t seq)
{
    static const uint16_t l1a[] = { 0x1D6, 0 }, l1b[] = { 0x236, 0x296, 0 }, l1c[] = { 0x2F6, 0x356, 0 };
    static const uint16_t l2a[] = { 0x5F6, 0 }, l2b[] = { 0x656, 0x6B6, 0 }, l2c[] = { 0x716, 0x776, 0 };
    static const uint16_t l3a[] = { 0x3B6, 0x416, 0x476, 0 }, l3b[] = { 0x4D6, 0x536, 0 }, l3c[] = { 0x596, 0 };
    static const uint16_t l4a[] = { 0x7D6, 0x836, 0x896, 0 }, l4b[] = { 0x8F6, 0x956, 0 }, l4c[] = { 0x9B6, 0 };
    wr16(O(obj, POSE_NEW), 0);
    int step_angles = 1;
    /* charged by instruction (the 68000's times), paid before each call */
    uint32_t c = 16 + 12;
    if ((int16_t)rd16(O(obj, 0xC)) < 0) {
        c += 8;
        for (;;) {
            uint16_t d0 = rd16(O(obj, 0x58));
            c += 12;
            if ((int16_t)d0 < 0) { step_angles = 0; c += 10; break; }
            c += 12 + 18;
            if (rom8(seq + d0) == 0x80) {
                cpu_charge_insn(c + 8 + 14 + 20);
                QueueSoundUnless2(rom8(seq + d0 + 1));
                wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 2));
                d0 = rd16(O(obj, 0x58));
                c = 16 + 12;
            } else c += 10;
            uint16_t d3 = rom16(seq + d0);
            c += 14 + 8;
            if (d3 == 0xFFFE) {
                wr16(O(obj, 0x58), d3);
                cpu_charge_insn(c + 8 + 12 + 16);
                return;
            }
            c += 10 + 8;
            if (d3 == 0xFFFF) {
                wr16(O(obj, 0x58), 0);
                wr16(O(obj, POSE_COUNT), 0);
                c += 8 + 16 + 16 + 10;
                continue;
            }
            wr16(v_scratch, d3);
            d3 &= 0xFF;
            uint32_t a0 = POSES + (uint32_t)(int32_t)(int16_t)rom16(seq + d0 + 2);
            cpu_charge_insn(c + 10 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
            BipedTween(obj, a0, d3);
            wr16(O(obj, 0xC), rd8(v_scratch));
            wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 4));
            wr16(O(obj, POSE_COUNT), (uint16_t)(rd16(O(obj, POSE_COUNT)) + 1));
            wr16(O(obj, POSE_NEW), (uint16_t)(rd16(O(obj, POSE_NEW)) + 1));
            c = 4 + 12 + 12 + 48 + 12;
            if ((int16_t)rd16(O(obj, 0xC)) < 0) { step_angles = 0; c += 10; }
            else c += 8;
            break;
        }
    } else c += 10;
    if (step_angles) {
        wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
        cpu_charge_insn(c + 16 + 8 + 4 + 20);
        AnglesStep(ANGLES, 14);
        c = 0;
    }
    /* the angles (loc_381AC), 16, the first three 32, 40, 36, the movea.w's 32, tst.w and beq.s
     * or the exg's, the legs 140, 140, 152, 152, rts */
    cpu_charge_insn(c + 16 + 32 + 40 + 36 + 32 + 12 + (rd16(O(obj, 6)) ? 8 + 12 : 10) + 140 + 140 + 152 + 152 + 16);
    uint16_t d0 = (uint16_t)(rd8(ANGLES) << 1) & 0x1FE;
    wr16(O(obj, 0xB6), d0);
    uint16_t d1 = (uint16_t)((uint16_t)(rd8(ANGLES + 4) << 1) + d0) & 0x1FE;
    wr16(O(obj, 0x116), d1);
    uint16_t d3 = (uint16_t)(rd8(ANGLES + 8) << 1) & 0x1FE;
    wr16(O(obj, 0x176), d3);
    uint16_t a0 = LEGS_A, a1 = LEGS_B, a2 = LEGS_C, a3 = LEGS_D;
    if (rd16(O(obj, 6))) { a0 = LEGS_B; a1 = LEGS_A; a2 = LEGS_D; a3 = LEGS_C; }
    chain3(obj, a0, d0, 0, l1a, l1b, l1c);
    uint16_t d2 = chain3(obj, a1, d0, 0, l2a, l2b, l2c);
    chain3(obj, a2, d3, 1, l3a, l3b, l3c);
    chain3(obj, a3, d3, 1, l4a, l4b, l4c);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
}

/* $0382BC. The fifteen angles tweened to the pose at a0 (its offsets at $34A36) in d3 frames,
 * d3 kept in +$C. */
void BipedTween(uint16_t obj, uint32_t pose, uint16_t frames)
{
    wr16(O(obj, 0xC), frames);
    AnglesTween(pose, OFFSETS, ANGLES, frames, 14);
}

/* $0382F8. The legs swapped, bit 1 of +6 flipped, the entries 3-5 with 6-8 and 9-11 with
 * 12-14. */
void BipedSwapLegs(uint16_t obj)
{
    wr16(O(obj, 6), rd16(O(obj, 6)) ^ 2);
    for (uint16_t i = 0; i < 3; i++) {
        uint32_t d0 = rd32((uint16_t)(LEGS_A + 4 * i));
        wr32((uint16_t)(LEGS_A + 4 * i), rd32((uint16_t)(LEGS_B + 4 * i)));
        wr32((uint16_t)(LEGS_B + 4 * i), d0);
        d0 = rd32((uint16_t)(LEGS_C + 4 * i));
        wr32((uint16_t)(LEGS_C + 4 * i), rd32((uint16_t)(LEGS_D + 4 * i)));
        wr32((uint16_t)(LEGS_D + 4 * i), d0);
    }
}
