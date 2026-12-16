/* Stage 2's boss (type $F4, from $C620), a walker of 23 parts (MetaBuild's lists at $34BAC)
 * with a flail of three orbs swung from its back (the sprites at $CF20) and a head with two
 * trailing sprites (from $D040), posed by fifteen 8.8 angles at $9400 tweened to the bytes at
 * $3A38A by the sequences at $3A2E6-$3A380. It walks in, idles and chooses, a step, a jump, a
 * dash with the flail wound up, a spin, or a leap, tired, it rests. Dead, it topples with its
 * debris. Plane B's camera follows it. Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE 0x01B514u              /* words, by the angle from +0, the other axis from -$80 */
#define ANGLES 0x9400u              /* 15 entries, an 8.8 angle and its step (two words each) */
#define POSES 0x03A38Au             /* the poses' angle bytes, 15 each, from the sequences' offsets */
#define OFFSETS 0x034C54u           /* AnglesTween's offsets, 15 bytes */
#define FOOT_A 0xCAA0u              /* the feet, the parts 12 and 23 */
#define FOOT_B 0xCEC0u
#define FLOOR 0x148                 /* a foot's y on the floor */
#define FOOT_A_Y 0x494u             /* the feet's y words */
#define FOOT_B_Y 0x8B4u
#define ANCHOR_A 0xC860u            /* the flail's anchors, the parts 6 and 17 */
#define ANCHOR_B 0xCC80u
#define FLAIL 0xCF20u               /* the flail's three orbs, the parts 24-26 */
#define FLAIL_LINKS 0x039FEAu       /* 3 pairs of words, each orb's parent and radius */
#define HEAD 0xA20u                 /* the head sprite (the part 27) and its two trailers */
#define TRAIL_A 0xA80u
#define TRAIL_B 0xAE0u
#define HEAD_ARTS 0x03A0DAu         /* 4 longs, the head's arts by the aim */
#define DASH_ARTS 0x034B80u         /* 8 longs, the part 6's arts by the flail's angle */
#define EYE_ART 0x68u               /* the part 1's art, $EB876 open, $EB888 shut */
#define ART_OPEN 0xEB876u
#define ART_SHUT 0xEB888u
#define TIMER 0x11Cu                /* words of the root's own, a counter, the poses left, a */
#define POSES_LEFT 0x11Eu           /* pose begun this frame, the arena x, the wave's direction, */
#define POSE_NEW 0x17Cu             /* the wave's angle, its count, the flail's anchor, its */
#define ARENA_X 0x17Eu              /* angle */
#define WAVE_DIR 0x1DCu
#define WAVE 0x1DEu
#define WAVE_COUNT 0x23Cu
#define ANCHOR 0x23Eu
#define FLAIL_ANGLE 0x29Cu
#define COUNT 0xBCu                 /* a second and a third counter */
#define COUNT2 0xBEu
#define DEBRIS_TIMER 0x809Eu        /* word, frames to the next debris' sound */
#define SEQ_IDLE 0x03A2E6u          /* the pose sequences */
#define SEQ_TIRED 0x03A2F0u
#define SEQ_CROUCH 0x03A2FAu
#define SEQ_WALK 0x03A314u
#define SEQ_SPIN 0x03A326u
#define SEQ_SPIN_END 0x03A338u
#define SEQ_DASH 0x03A33Eu
#define SEQ_LEAP 0x03A358u
#define SEQ_LAND 0x03A372u
#define SEQ_DEATH 0x03A380u

static void next_state(uint16_t obj) { wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2)); }
static void shake(uint16_t level) { wr16(v_shakeLevelA, level); wr16(v_shakeLevelB, level); }
static int16_t sine(uint16_t angle) { return (int16_t)rom16(SINE + (uint32_t)(int32_t)(int16_t)angle); }

static void idle_start(uint16_t obj);
static void idle_state(uint16_t obj);
static void stomp_fx(uint16_t obj);
static void windup_start(uint16_t obj);
static void spin_start(uint16_t obj);
static void leap_pose_start(uint16_t obj);
static void die_start(uint16_t obj);
static void death_bounce(uint16_t obj);
static void death_pose(uint16_t obj);
static void tired_start(uint16_t obj);
static void flip_right(uint16_t obj);
static void dash_art(uint16_t obj);

/* $0394D8. Type $F4, built (+$26), the flash's colours and the arena x (+$17E), dead
 * (v_bossHealth 0 with no flash under way), the fall. Its state (the table at $39522 from
 * $3954C). */
void Flail(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 142 on entry, 86 on leaving),
     * the state's jump, move.w 12, movea.w (pc,d0) 14, adda.l 16, jmp (a0) 8 */
    uint32_t c = 12;
    if (!rd16(obj + 4)) c += 10;
    else if (c += 12 + 12, !rd16(obj + 0x26)) c += 10;
    else {
        c += 12 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, !rd16(v_bossHealth)) {
            cpu_charge_insn(c + 10);
            die_start(obj);
            return;
        } else c += 12;
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        wr16(obj + ARENA_X, (uint16_t)(rd16(v_camX) + rd16(obj + 0x10)));
        c = 12 + 12 + 12;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);
    BossState(obj, 0x039522, 0x03954C);
}

/* $03954C. State 0, $40 frames, every other object cleared, the sound queue's countdown 1. */
void FlailClear(uint16_t obj)
{
    next_state(obj);
    wr16(O(obj, 0x48), 0x40);
    ClearObjectsBut(0xF4, 0);
    wr16(O(obj, 8), 0);
    wr16(O(obj, 0xA), 0);
    wr8(v_soundCountdown, 1);
}

/* $039572. State 2, after the count and once no job runs, the 23 parts built (the lists at
 * $34BAC, $34C0C, $34C24), the parts 1, 2 and 13 in front, the priorities, the root and the
 * feet flagged, the root's words facing left, the flail's orbs (types $10 at $CF20, three
 * attributes from $6464), the head and its trailers (types $10 at $D040), its boxes ($1BA48),
 * its chunks ($396C6), its flips, the feet at x $2E0, the walk's pose. */
void FlailBuild(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) return;
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(O(obj, 0x48), 0);
    next_state(obj);
    wr16(O(obj, COUNT), 0x20);
    wr16(O(obj, WAVE_DIR), 0);
    wr16(O(obj, WAVE), 0);
    wr16(O(obj, WAVE_COUNT), 0);
    wr16(O(obj, FLAIL_ANGLE), 0);
    wr16(O(obj, 0x26), (uint16_t)(rd16(O(obj, 0x26)) + 1));
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 23, 0x34BAC, 0x34C0C, 0x34C24, obj);   /* (a4, the object itself) */
    set8(O(obj, 0x6E), 7);
    set8(O(obj, 0xCE), 7);
    set8(O(obj, 0x4EE), 7);
    FlailPriority(obj);
    set8(O(obj, 2), 0);
    set8(O(obj, 0x482), 0);
    set8(O(obj, 0x8A2), 0);
    wr16(obj, 0xF4);
    wr16(O(obj, 0x54), 0x100);
    wr16(O(obj, 0x56), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    uint16_t a0 = FLAIL, d0 = 0x6464;
    for (int i = 0; i < 3; i++) {
        wr16(a0, 0x10);
        wr16(O(a0, 2), 0x8000);
        wr16(O(a0, 0xE), d0);
        wr8(O(a0, 0x20), 0x80);
        wr16(O(a0, 8), 0x500);
        wr16(O(a0, 0xA), 0xF8F8);
        d0 = (uint16_t)(d0 + 4);
        a0 = O(a0, 0x60);
    }
    wr16(O(obj, 0x9C8), 0);
    wr16(O(obj, 0x9CA), 0xFCFC);
    a0 = 0xD040;
    for (int i = 0; i < 3; i++) {
        wr16(a0, 0x10);
        wr16(O(a0, 2), 0);
        wr16(O(a0, 0x10), 0);
        wr8(O(a0, 0x21), 0);
        wr8(O(a0, 0x23), 0x10);
        wr32(O(a0, 0x2C), 0xFA06FA06);
        wr32(O(a0, 0x28), 0xFA06FA06);
        wr16(O(a0, 0x26), 0x63);
        a0 = O(a0, 0x60);
    }
    wr16(O(obj, HEAD + 0xE), 0x8300);
    wr16(O(obj, HEAD + 2), 0xC000);
    wr32(O(obj, HEAD + 8), 0xEB98A);
    wr8(O(obj, HEAD + 0x20), 0xC);
    ObjectsBoxes(0x1BA48);
    DrawChunks(0x0396C6u);
    FlailFlipLeft(obj);
    wr16(O(obj, 0x490), 0x2E0);
    wr16(O(obj, 0x8B0), 0x2E0);
    FlailWalkPose(obj);
}

/* $0396D2. State 4, the walk in, a pose begun at the sequence's entry $C, or at its entry 4
 * past the arena's $13A8, the stomp, at the entry 4 before it, state 6 for $40 frames with
 * the pose reset, and the stomp. */
void FlailWalkIn(uint16_t obj)
{
    FlailWalkPose(obj);
    if (!rd16(O(obj, POSE_NEW))) return;
    if (rd16(O(obj, 0x58)) != 0xC) {
        if (rd16(O(obj, 0x58)) != 4) return;
        if ((int16_t)(rd16(O(obj, ARENA_X)) - 0x13A8) < 0) {
            next_state(obj);
            wr16(O(obj, 0x58), 0);
            wr16(O(obj, 0xC), 0xFFFF);
            wr16(O(obj, COUNT2), 0x40);
        }
    }
    stomp_fx(obj);
}

/* (loc_39708, loc_39A3E) A stomp, the shake 4, the sound $A1. */
static void stomp_fx(uint16_t obj)
{
    (void)obj;
    shake(4);
    QueueSoundUnless2(0xA1);
}

/* $039720. State 6, the idle (its count held at $10) on the second foot, the counter, then
 * the message 4 and the music $8A, state 8. */
void FlailIntro(uint16_t obj)
{
    wr16(O(obj, COUNT), 0x10);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), FOOT_B);
    wr16(O(obj, FOOT_B_Y), FLOOR);
    FlailIdle(obj);
    wr16(O(obj, COUNT2), (uint16_t)(rd16(O(obj, COUNT2)) - 1));
    if ((int16_t)rd16(O(obj, COUNT2)) >= 0) return;
    next_state(obj);
    MessageStart(4);
    PlayMusic(0x8A);
}

/* $039758. State 8, the idle held until the stage timer ends, then the flash flags cleared,
 * the camera's least x $40 back, state $A. */
void FlailIntroMessage(uint16_t obj)
{
    wr16(O(obj, COUNT), 0x10);
    FlailIdle(obj);
    if (rd16(v_stageTimer)) return;
    next_state(obj);
    wr8(v_flashFlags, 0);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0x40));
}

/* (loc_39778) Dead, the sound queue's countdown 1, the timer stopped, the flash flags 2,
 * every object harmless, the debris' timer $48, state $12, the root its own parent, the head
 * sprite $C deep and its trailers off, $13F frames, the tint 0, the pose reset, the first
 * bounce. */
static void die_start(uint16_t obj)
{
    wr8(v_soundCountdown, 1);
    set8(v_timerStop, 0);
    wr8(v_flashFlags, 2);
    ObjectsHarmless();
    wr16(DEBRIS_TIMER, 0x48);
    wr16(O(obj, 4), 0x12);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr8(O(obj, HEAD + 0x20), 0xC);
    wr8(O(obj, HEAD + 0x21), 0);
    wr16(O(obj, COUNT), 0x13F);
    wr16(O(obj, 6), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    death_bounce(obj);
}

/* (loc_3982A) A bounce of the dead boss, up $46000, the shake 4, a random x speed fraction,
 * 2 a frame right (within the arena's $12A8-$1327 and on a random bit, 3 left), the debris,
 * the death's pose. */
static void death_bounce(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0xFFFBA000);
    shake(4);
    wr16(O(obj, 0x1A), rd16(v_random));
    int left = 0;
    if ((int16_t)(rd16(O(obj, ARENA_X)) - 0x12A8) >= 0)
        left = (int16_t)(rd16(O(obj, ARENA_X)) - 0x1328) >= 0 || bit8(v_random + 1, 3);
    wr16(O(obj, 0x18), left ? 0xFFFD : 2);
    death_pose(obj);
}

/* (loc_3986A) The debris, the death's sequence, the aim and the update. */
static void death_pose(uint16_t obj)
{
    FlailDebris(obj);
    FlailPose(obj, SEQ_DEATH);
    FlailUpdateAim(obj);
}

/* $0397C4. State $12, the flash's line, the counter over, Xi-Tiger's tint up 4 a frame to
 * $20, then state $14 for $60 frames, not built, plane B's camera x -$150, every other
 * object cleared. The counter, the body turned $C a frame, the fall $4000 a frame, down past
 * $120, held there and bounced again. */
void FlailDie(uint16_t obj)
{
    FlashLine1();
    if ((int16_t)rd16(O(obj, COUNT)) < 0) {
        TigerTint(obj);
        wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) + 4));
        if ((int16_t)(rd16(O(obj, 6)) - 0x20) >= 0) {
            next_state(obj);
            wr16(O(obj, COUNT), 0x60);
            wr16(O(obj, 0x26), 0);
            wr16(v_camBX, 0xFEB0);
            ClearObjectsBut(0xF4, 0);
            return;
        }
    }
    wr16(O(obj, COUNT), (uint16_t)(rd16(O(obj, COUNT)) - 1));
    wr16(O(obj, 0x56), (uint16_t)(rd16(O(obj, 0x56)) + 0xC) & 0x1FE);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 && (int16_t)(rd16(O(obj, 0x14)) - 0x120) >= 0) {
        wr16(O(obj, 0x14), 0x120);
        death_bounce(obj);
        return;
    }
    death_pose(obj);
}

/* $03987C. State $14, the flash's line, the counter, then state $16, sub_269E6's object,
 * plane A's scroll mode 4. Xi-Tiger's tint. */
void FlailDeathFlash(uint16_t obj)
{
    FlashLine1();
    wr16(O(obj, COUNT), (uint16_t)(rd16(O(obj, COUNT)) - 1));
    if ((int16_t)rd16(O(obj, COUNT)) < 0) {
        next_state(obj);
        Object150At(obj);
        wr8(v_scrollModeA, 4);
    }
    TigerTint(obj);
}

/* $03989E. State $16, the tint down 2 a frame, at 0, state $18 for $E0 frames. */
void FlailFade(uint16_t obj)
{
    wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) - 2));
    if (!rd16(O(obj, 6))) {
        next_state(obj);
        wr16(O(obj, COUNT), 0xE0);
    }
    TigerTint(obj);
}

/* $0398B4. State $18, the counter, then the object freed. */
void FlailGone(uint16_t obj)
{
    wr16(O(obj, COUNT), (uint16_t)(rd16(O(obj, COUNT)) - 1));
    if ((int16_t)rd16(O(obj, COUNT)) >= 0) return;
    set8(O(obj, 2), 4);
}

/* (loc_398C2, loc_398D2) The idle, ($1E0 - v_bossCounter) / 16 + 2 frames (or the count as
 * it is), state $A, the pose reset, no x speed, the flail's angle 0, the trailers off, the
 * second foot the parent and on the floor. */
static void idle_start(uint16_t obj)
{
    uint16_t d0 = (uint16_t)(0x1E0 - rd16(v_bossCounter));
    d0 = (uint16_t)((int16_t)d0 >> 4);
    wr16(O(obj, COUNT), (uint16_t)(d0 + 2));
    idle_state(obj);
}

static void idle_state(uint16_t obj)
{
    wr16(O(obj, 4), 0xA);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, FLAIL_ANGLE), 0);
    wr8(O(obj, HEAD + 0x21), 0);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), FOOT_B);
    wr16(O(obj, FOOT_B_Y), FLOOR);
    FlailIdle(obj);
}

/* $0398FE. State $A, facing the player every $10 frames, the counter with the idle sequence
 * (the first foot on the floor), over, v_bossCounter at 0 tires it, at $1D8 and over with
 * under $6000 health it spins. Else by the player's distance and the random word, within $D0,
 * a step (0 of 8), the dash (bit 1 clear), a jump (bit 0 clear) or a leap, farther, the dash
 * on bit 3, else a step (state $C from the walk's second entry). */
void FlailIdle(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 0xF)) FlailFace(obj);
    wr16(O(obj, COUNT), (uint16_t)(rd16(O(obj, COUNT)) - 1));
    if ((int16_t)rd16(O(obj, COUNT)) >= 0) {
        FlailPose(obj, SEQ_IDLE);
        FlailUpdateAim(obj);
        wr16(O(obj, FOOT_A_Y), FLOOR);
        return;
    }
    uint16_t d0 = rd16(v_bossCounter);
    if (!d0) {
        tired_start(obj);
        return;
    }
    if ((int16_t)(rd16(v_bossHealth) - 0x6000) < 0 && (int16_t)(d0 - 0x1D8) >= 0) {
        spin_start(obj);
        return;
    }
    uint16_t dx, dy;
    uint32_t one;
    if ((int16_t)(PlayerDistance(obj, &dx, &dy, &one) - 0xD0) < 0) {
        d0 = rd16(v_random) & 7;
        if (d0) {
            if (!(d0 & 2)) { windup_start(obj); return; }
            if (!(d0 & 1)) { FlailJumpStart(obj); return; }
            leap_pose_start(obj);
            return;
        }
    } else if (bit8(v_random, 3)) {
        windup_start(obj);
        return;
    }
    wr16(O(obj, 4), 0xC);
    wr16(O(obj, 0x58), 4);
    wr16(O(obj, 0xC), 0xFFFF);
}

/* (loc_39988) Tired, the sound $42, state $28 for $BA frames, the pose reset. */
static void tired_start(uint16_t obj)
{
    QueueSoundUnless2(0x42);
    wr16(O(obj, 4), 0x28);
    wr16(O(obj, COUNT), 0xBA);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    FlailTired(obj);
}

/* $0399A8. State $28, the counter, then the idle for $50 frames. v_bossCounter up 3 a frame,
 * the shake 4, the tired sequence, the first foot on the floor, the eye shut. */
void FlailTired(uint16_t obj)
{
    wr16(O(obj, COUNT), (uint16_t)(rd16(O(obj, COUNT)) - 1));
    if ((int16_t)rd16(O(obj, COUNT)) < 0) {
        wr16(O(obj, COUNT), 0x50);
        idle_state(obj);
        return;
    }
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 3));
    shake(4);
    FlailPose(obj, SEQ_TIRED);
    FlailUpdateAim(obj);
    wr16(O(obj, FOOT_A_Y), FLOOR);
    wr32(O(obj, EYE_ART), ART_SHUT);
}

/* $0399E8. State $C, the walk, a pose begun at the sequence's entry $C, the stomp, at its
 * entry 4, v_bossCounter at 0, the idle (never ran), past the arena's edge the way it faces
 * ($1288 facing left, $1348 facing right), the idle for $60 frames from the walk's second
 * entry, else within $88 of the player a jump (PlayerDistance's Z is never set), and the
 * stomp. */
void FlailWalk(uint16_t obj)
{
    FlailWalkPose(obj);
    if (!rd16(O(obj, POSE_NEW))) return;
    if (rd16(O(obj, 0x58)) == 0xC) {
        stomp_fx(obj);
        return;
    }
    if (rd16(O(obj, 0x58)) != 4) return;
    if (!rd16(v_bossCounter)) {
        wr16(O(obj, 0x58), 0);
        wr16(O(obj, COUNT), 4);
        idle_start(obj);
        return;
    }
    uint16_t d0 = rd16(O(obj, ARENA_X));
    int on;
    if (rd16(O(obj, 0x54))) on = (int16_t)(d0 - 0x1288) >= 0;
    else on = (int16_t)(d0 - 0x1348) < 0;
    if (!on) {
        wr16(O(obj, 0x58), 4);
        wr16(O(obj, COUNT), 0x60);
        idle_state(obj);
        return;
    }
    uint16_t dx, dy;
    uint32_t one;
    if ((int16_t)(PlayerDistance(obj, &dx, &dy, &one) - 0x88) < 0) FlailJumpStart(obj);
    stomp_fx(obj);
}

/* $039A6A. The jump, state $E, the pose reset, the second foot the parent and on the floor,
 * the crouch. */
void FlailJumpStart(uint16_t obj)
{
    wr16(O(obj, 4), 0xE);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), FOOT_B);
    wr16(O(obj, FOOT_B_Y), FLOOR);
    FlailCrouch(obj);
}

/* $039A8A. State $E, the flail aimed back, at the crouch sequence's entry $14, state $10,
 * the second foot the root's parent, the flail's angle the part 6's, the trailers on,
 * v_bossCounter down $50, the sound $D1. The crouch's pose. */
void FlailCrouch(uint16_t obj)
{
    FlailAimBack(obj);
    if ((int16_t)(rd16(O(obj, 0x58)) - 0x14) >= 0) {
        next_state(obj);
        wr16(O(obj, 0x48), FOOT_B);
        wr16(O(obj, FLAIL_ANGLE), rd16(O(obj, 0x296)));
        wr8(O(obj, HEAD + 0x21), 0xC0);
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x50));
        QueueSoundUnless2(0xD1);
    }
    FlailCrouchPose(obj);
}

/* $039ABE. State $10, the crouch's pose, a pose begun at the sequence's entry $18, the sound
 * $A1, the shake 8, the trailers off. At the sequence's end, the idle, else the flail's angle
 * (when set) $10 on, in sixteenths of the turn. */
void FlailJump(uint16_t obj)
{
    FlailCrouchPose(obj);
    if (rd16(O(obj, POSE_NEW)) && rd16(O(obj, 0x58)) == 0x18) {
        QueueSoundUnless2(0xA1);
        shake(8);
        wr8(O(obj, HEAD + 0x21), 0);
    }
    if ((int16_t)rd16(O(obj, 0x58)) < 0) {
        idle_start(obj);
        return;
    }
    uint16_t d0 = rd16(O(obj, FLAIL_ANGLE));
    if (d0) d0 = (uint16_t)(d0 + 0x10) & 0x1F0;
    wr16(O(obj, FLAIL_ANGLE), d0);
}

/* $039B04. The crouch's sequence, the update, the eye shut. */
void FlailCrouchPose(uint16_t obj)
{
    FlailPose(obj, SEQ_CROUCH);
    FlailUpdate(obj);
    wr32(O(obj, EYE_ART), ART_SHUT);
}

/* (loc_39B1C) The dash's wind-up, state $1A, one pose, the flail's angle 0, the pose reset. */
static void windup_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x1A);
    wr16(O(obj, POSES_LEFT), 1);
    wr16(O(obj, FLAIL_ANGLE), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    FlailWindUp(obj);
}

/* $039B38. State $1A, the poses counted out, state $1C with the counter 0, the trailers on,
 * the flail's angle $20 back (in sixteenths). The dash's sequence, the update, the eye open. */
void FlailWindUp(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, POSES_LEFT)) < 0) {
        next_state(obj);
        wr16(O(obj, TIMER), 0);
        wr8(O(obj, HEAD + 0x21), 0xC0);
        wr16(O(obj, FLAIL_ANGLE), (uint16_t)(rd16(O(obj, FLAIL_ANGLE)) - 0x20) & 0x1E0);
    }
    FlailPose(obj, SEQ_DASH);
    FlailUpdate(obj);
    wr32(O(obj, EYE_ART), ART_OPEN);
}

/* $039B70. State $1C, at the sequence's end, no x speed and the idle. The flail's angle (when
 * set) $10 back, a pose begun with the poses at -3, the sound $D0, v_bossCounter down $62,
 * the shake 3, the counter up, the dash $5C000 a frame the way it faces. The speed braked
 * $4000 a frame to 0, at 0 after a dash, the trailers off. The dash's sequence, the update,
 * the eye shut, the part 6's art by the flail's angle. */
void FlailDash(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x58)) < 0) {
        wr32(O(obj, 0x18), 0);
        idle_start(obj);
        return;
    }
    if (rd16(O(obj, FLAIL_ANGLE))) wr16(O(obj, FLAIL_ANGLE), (uint16_t)(rd16(O(obj, FLAIL_ANGLE)) - 0x10) & 0x1E0);
    if (rd16(O(obj, POSE_NEW)) && rd16(O(obj, POSES_LEFT)) == 0xFFFD) {
        QueueSoundUnless2(0xD0);
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x62));
        shake(3);
        wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) + 1));
        wr32(O(obj, 0x18), 0xFFFA4000);
        if (!rd16(O(obj, 0x54))) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    }
    int stopped;
    if (rd16(O(obj, 0x54))) {
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x4000);
        stopped = (int32_t)rd32(O(obj, 0x18)) >= 0;
    } else {
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - 0x4000);
        stopped = (int32_t)rd32(O(obj, 0x18)) < 0;
    }
    if (stopped) {
        wr32(O(obj, 0x18), 0);
        if (rd16(O(obj, TIMER))) wr8(O(obj, HEAD + 0x21), 0);
    }
    FlailPose(obj, SEQ_DASH);
    FlailUpdate(obj);
    wr32(O(obj, EYE_ART), ART_SHUT);
    dash_art(obj);
}

/* (loc_39EE4) The part 6's art from the 8 at $34B80 by the flail's angle less $110, the
 * root's flips from that angle plus its facing and turn (the half turn flips it). */
static void dash_art(uint16_t obj)
{
    uint16_t d0 = (uint16_t)(rd16(O(obj, FLAIL_ANGLE)) - 0x110), d1 = d0;
    d0 = (uint16_t)(((int16_t)d0 >> 3) & 0x1C);
    wr32(O(obj, 0x248), rom32(DASH_ARTS + d0));
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) & 0xE7FF);
    d1 = (uint16_t)(d1 + rd16(O(obj, 0x54)) + rd16(O(obj, 0x56))) & 0x1FE;
    if ((int16_t)(d1 - 0x100) >= 0) wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | 0x1800);
}

/* (loc_39C14) The spin, state $1E, the second foot the parent and on the floor, $C poses,
 * the trailers on, the head sprite 8 deep, the flail's angle 0, the pose reset. */
static void spin_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x1E);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), FOOT_B);
    wr16(O(obj, FOOT_B_Y), FLOOR);
    wr16(O(obj, POSES_LEFT), 0xC);
    wr8(O(obj, HEAD + 0x21), 0xC0);
    wr8(O(obj, HEAD + 0x20), 8);
    wr16(O(obj, FLAIL_ANGLE), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    FlailSpin(obj);
}

/* $039C4C. State $1E, the poses counted out, state $20 with the pose reset and the flail on
 * the part 6. Else facing the player, the flail's angle $10 back a frame (in sixteenths), the
 * sound $D1 each full turn, the flail on the part 6 (the part 17 from the sequence's entry
 * 9), the spin's sequence, the update, the eye shut. */
void FlailSpin(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, POSES_LEFT)) < 0) {
        next_state(obj);
        wr16(O(obj, 0x58), 0);
        wr16(O(obj, 0xC), 0xFFFF);
        wr16(O(obj, ANCHOR), ANCHOR_A);
        FlailSpinEnd(obj);
        return;
    }
    FlailFace(obj);
    wr16(O(obj, FLAIL_ANGLE), (uint16_t)(rd16(O(obj, FLAIL_ANGLE)) - 0x10) & 0x1E0);
    if (!rd16(O(obj, FLAIL_ANGLE))) QueueSoundUnless2(0xD1);
    wr16(O(obj, ANCHOR), ANCHOR_A);
    if ((int16_t)(rd16(O(obj, 0x58)) - 9) >= 0) wr16(O(obj, ANCHOR), ANCHOR_B);
    FlailPose(obj, SEQ_SPIN);
    FlailUpdate(obj);
    wr32(O(obj, EYE_ART), ART_SHUT);
}

/* $039CAE. State $20, v_bossCounter down 1 a frame, at the sequence's end, the head sprite
 * $C deep and its trailers off, the idle. Else the flail's angle $10 back a frame, the sound
 * $D1 each full turn, the spin's end sequence, the update. */
void FlailSpinEnd(uint16_t obj)
{
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 1));
    if ((int16_t)rd16(O(obj, 0x58)) < 0) {
        wr8(O(obj, HEAD + 0x20), 0xC);
        wr8(O(obj, HEAD + 0x21), 0);
        idle_start(obj);
        return;
    }
    wr16(O(obj, FLAIL_ANGLE), (uint16_t)(rd16(O(obj, FLAIL_ANGLE)) - 0x10) & 0x1E0);
    if (!rd16(O(obj, FLAIL_ANGLE))) QueueSoundUnless2(0xD1);
    FlailPose(obj, SEQ_SPIN_END);
    FlailUpdate(obj);
}

/* (loc_39CEC) The leap, state $22, the pose reset, two poses. */
static void leap_pose_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x22);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, POSES_LEFT), 2);
    FlailLeapPose(obj);
}

/* $039D02. State $22, the leap's sequence with the eye open until the poses are counted out,
 * then state $24, the root its own parent, up $5C000, $18 frames before the turn, 3 before
 * the push, facing the player. */
void FlailLeapPose(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, POSES_LEFT)) >= 0) {
        FlailPose(obj, SEQ_LEAP);
        FlailUpdateAim(obj);
        wr32(O(obj, EYE_ART), ART_OPEN);
        return;
    }
    next_state(obj);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x1C), 0xFFFA4000);
    wr16(O(obj, COUNT2), 0x18);
    wr16(O(obj, TIMER), 3);
    FlailFace(obj);
    FlailLeap(obj);
}

/* $039D44. State $24, at the third frame, the shake 3, v_bossCounter down $7D, the push, a
 * random 0-$1FFFE plus $13000 a frame the way it faces. After $18 frames, the body turned
 * $10 a frame for $20 frames (in sixteenths). The fall $3000 a frame with the leap's
 * sequence, coming down with the second foot on the floor, state $26, that foot the parent,
 * no fall, the shake 5, the pose reset, the sound $A1. */
void FlailLeap(uint16_t obj)
{
    wr16(O(obj, TIMER), (uint16_t)(rd16(O(obj, TIMER)) - 1));
    if (!rd16(O(obj, TIMER))) {
        shake(3);
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x7D));
        wr32(O(obj, 0x18), ((uint32_t)rd16(v_random) << 1) + 0x13000u);
        if (rd16(O(obj, 0x54))) wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    }
    wr16(O(obj, COUNT2), (uint16_t)(rd16(O(obj, COUNT2)) - 1));
    if ((int16_t)rd16(O(obj, COUNT2)) < 0 && (int16_t)(rd16(O(obj, COUNT2)) - 0xFFE0) >= 0)
        wr16(O(obj, 0x56), (uint16_t)(rd16(O(obj, 0x56)) + 0x10) & 0x1F0);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0 || (int16_t)(rd16(O(obj, FOOT_B_Y)) - FLOOR) < 0) {
        FlailPose(obj, SEQ_LEAP);
        FlailUpdateAim(obj);
        return;
    }
    next_state(obj);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), FOOT_B);
    wr16(O(obj, FOOT_B_Y), FLOOR);
    wr32(O(obj, 0x1C), 0);
    shake(5);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    QueueSoundUnless2(0xA1);
    FlailLand(obj);
}

/* $039DEA. State $26, the x speed braked $1000 a frame to 0, at the sequence's end, the idle,
 * else the landing's sequence, the aim and the update. */
void FlailLand(uint16_t obj)
{
    int stopped;
    if ((int16_t)rd16(O(obj, 0x18)) < 0) {
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x1000);
        stopped = (int32_t)rd32(O(obj, 0x18)) >= 0;
    } else {
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - 0x1000);
        stopped = (int32_t)rd32(O(obj, 0x18)) < 0;
    }
    if (stopped) wr32(O(obj, 0x18), 0);
    if ((int16_t)rd16(O(obj, 0x58)) < 0) {
        idle_start(obj);
        return;
    }
    FlailPose(obj, SEQ_LAND);
    FlailUpdateAim(obj);
}

/* $039E20. The walk's sequence, the first foot on the floor and the parent, from its entry
 * 9 the second foot instead, the aim and the update. */
void FlailWalkPose(uint16_t obj)
{
    /* charged by instruction (the 68000's times), lea, nop, bsr.w, move.w three times, cmpi.w,
     * bpl.s, move.w three times, bra.w */
    cpu_charge_insn(8 + 4 + 18);
    FlailPose(obj, SEQ_WALK);
    wr16(O(obj, FOOT_A_Y), FLOOR);
    wr16(O(obj, 0x48), FOOT_A);
    wr16(O(obj, 0x4A), FOOT_A);
    if ((int16_t)(rd16(O(obj, 0x58)) - 9) < 0) {
        wr16(O(obj, FOOT_B_Y), FLOOR);
        wr16(O(obj, 0x48), FOOT_B);
        wr16(O(obj, 0x4A), FOOT_B);
        cpu_charge_insn(48 + 16 + 8 + 48 + 10);
    } else cpu_charge_insn(48 + 16 + 10 + 10);
    FlailUpdateAim(obj);
}

/* $039E5A. The flail aimed back, then the update. */
void FlailUpdateAim(uint16_t obj)
{
    FlailAimBack(obj);
    FlailUpdate(obj);
}

/* (loc_39F58) The flail's three orbs, the wave's angle (+$1DE) 4 a frame up to $50 then down
 * to $1B0 (+$1DC its direction, +$23C its count), each orb at its parent's position (the
 * root, then the orb before, the pairs at $39FEA) at the parent's radius, the first at the
 * body's turn plus a half turn plus the count, each next the wave's angle further. d2, the
 * wave's angle. */
static void flail_place(uint16_t obj)
{
    uint16_t d0 = rd16(O(obj, WAVE)), d1 = rd16(O(obj, WAVE_COUNT));
    uint32_t c = 12 + 12 + 12;
    if (!rd16(O(obj, WAVE_DIR))) {
        d0 = (uint16_t)(d0 + 4) & 0x1FC;
        d1 = (uint16_t)(d1 + 1);
        c += 8 + 4 + 4 + 8 + 8;
        if (d0 == 0x50) { wr16(O(obj, WAVE_DIR), (uint16_t)(rd16(O(obj, WAVE_DIR)) + 1)); c += 8 + 16 + 10; }
        else c += 10;
    } else {
        d0 = (uint16_t)(d0 - 4) & 0x1FC;
        d1 = (uint16_t)(d1 - 1);
        c += 10 + 4 + 4 + 8 + 8;
        if (d0 == 0x1B0) { wr16(O(obj, WAVE_DIR), 0); c += 8 + 16; }
        else c += 10;
    }
    /* the stores and the setup 112, a pass 144, the two muls.w (An) and the dbf, the rts */
    c += 112 + 16;
    wr16(O(obj, WAVE), d0);
    wr16(O(obj, WAVE_COUNT), d1);
    uint16_t a0 = FLAIL;
    uint32_t a2 = FLAIL_LINKS;
    d0 = (uint16_t)(rd16(O(obj, 0x56)) + 0x80 + rd16(O(obj, WAVE_COUNT)));
    uint16_t d2 = rd16(O(obj, WAVE));
    for (int i = 0; i < 3; i++) {
        d0 &= 0x1FE;
        uint16_t a3 = rom16(a2);
        int16_t radius = (int16_t)rom16(a2 + 2);
        a2 += 4;
        c += 144 + 2 * (muls_cycles((uint16_t)radius) + 4) + (i < 2 ? 10 : 14);
        int32_t d4 = sine((uint16_t)(d0 - 0x80)) * radius, d5 = sine(d0) * radius;
        d4 <<= 2;
        d5 <<= 2;
        wr32(O(a0, 0x14), (uint32_t)d4 + rd32(O(a3, 0x14)));
        wr32(O(a0, 0x10), (uint32_t)d5 + rd32(O(a3, 0x10)));
        d0 = (uint16_t)(d0 + d2);
        a0 = O(a0, 0x60);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    cpu_charge_insn(c);
}

/* $039E5E. The 23 parts placed and on screen, plane B's camera, the head and its trailers,
 * the blink, the flail's orbs. */
void FlailUpdate(uint16_t obj)
{
    cpu_charge_insn(4 + 20);
    MetaUpdate(obj, 22);
    cpu_charge_insn(18);
    FlailCamB(obj);
    cpu_charge_insn(18);
    FlailHead(obj);
    cpu_charge_insn(18);
    FlailBlink(obj);
    cpu_charge_insn(10);
    flail_place(obj);
}

/* $039E76. Facing the player (+$54, $100 with the player to the left), its flips. */
void FlailFace(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    PlayerDistance(obj, &dx, &dy, &one);
    wr16(O(obj, 0x54), 0);
    if ((int16_t)dx < 0) wr16(O(obj, 0x54), 0x100);
    if (!rd16(O(obj, 0x54))) {
        flip_right(obj);
        return;
    }
    FlailFlipLeft(obj);
}

/* $039E90. The flips (bit 11 of the attributes) facing left, the parts 1, 2 and 9 set, 13
 * and 20 cleared, (loc_39EA8) facing right, the other way. */
void FlailFlipLeft(uint16_t obj)
{
    set8(O(obj, 0x6E), 3);
    set8(O(obj, 0xCE), 3);
    clr8(O(obj, 0x4EE), 3);
    set8(O(obj, 0x36E), 3);
    clr8(O(obj, 0x78E), 3);
}

static void flip_right(uint16_t obj)
{
    clr8(O(obj, 0x6E), 3);
    clr8(O(obj, 0xCE), 3);
    set8(O(obj, 0x4EE), 3);
    clr8(O(obj, 0x36E), 3);
    set8(O(obj, 0x78E), 3);
}

/* $039EC0. The parts 3-6 and 14-17 in front (bit 15 of their attributes). */
void FlailPriority(uint16_t obj)
{
    static const uint16_t attrs[] = { 0x12E, 0x18E, 0x1EE, 0x24E, 0x54E, 0x5AE, 0x60E, 0x66E };
    for (int i = 0; i < 8; i++) set8(O(obj, attrs[i]), 7);
}

/* $039F20. The eye (the part 1's art) open, shut on frames with bit 3. */
void FlailBlink(uint16_t obj)
{
    wr32(O(obj, EYE_ART), ART_OPEN);
    if (bit8(v_gameFrames + 1, 3)) return;
    wr32(O(obj, EYE_ART), ART_SHUT);
}

/* $039F3A. Plane B's camera on the boss, x $BC less its x, y its y plus $50, kept in bounds. */
void FlailCamB(uint16_t obj)
{
    wr16(v_camBX, (uint16_t)(0xBC - rd16(O(obj, 0x10))));
    wr16(v_camBY, (uint16_t)(rd16(O(obj, 0x14)) + 0x50));
    cpu_charge_insn(8 + 12 + 12 + 12 + 8 + 12 + 12);
    CameraBClamp();
}

/* $039FF6. The flail on the part 6, its angle the part's less a half turn. */
void FlailAimBack(uint16_t obj)
{
    wr16(O(obj, ANCHOR), ANCHOR_A);
    wr16(O(obj, FLAIL_ANGLE), (uint16_t)(rd16(O(obj, 0x296)) - 0x80));
    wr16(O(obj, FLAIL_ANGLE), rd16(O(obj, FLAIL_ANGLE)) & 0x1FE);
}

/* $03A010. The head sprite, its attribute's flips from the flail's angle plus the body's
 * turn and a quarter (vertical before the half turn, horizontal outside the middle half,
 * flipped again facing left), its art from the four by that angle, its place the anchor's.
 * Its trailers off (+$21 0), or on ($C0) at one and two times 128 sines of the flail's
 * angle plus a half turn (reversed facing right) back from the anchor. d2, the x sine times
 * 128. */
void FlailHead(uint16_t obj)
{
    /* charged by instruction (the 68000's times), move.w, add.w, addi.w, andi.w, bclr, cmpi.w,
     * bpl.s, bset, bset, cmpi.w, bpl.s, cmpi.w, bmi.s, bclr, tst.w, beq.s, eori.w, asr.w, andi.w,
     * move.l, movea.w, move.w twice, tst.b, bne.s, clr.b twice or the trailers' 318, rts */
    uint16_t d0 = (uint16_t)(rd16(O(obj, FLAIL_ANGLE)) + rd16(O(obj, 0x56)) + 0x20) & 0x1FE;
    uint32_t c = 68 + ((int16_t)(d0 - 0x100) < 0 ? 8 + 20 : 10) + 20 + 8
        + ((int16_t)(d0 - 0x180) >= 0 ? 10 : 8 + 8 + ((int16_t)(d0 - 0x80) < 0 ? 10 : 8 + 20))
        + 12 + (rd16(O(obj, 0x54)) ? 8 + 20 : 10) + 116;
    clr8(O(obj, HEAD + 0xE), 4);
    if ((int16_t)(d0 - 0x100) < 0) set8(O(obj, HEAD + 0xE), 4);
    set8(O(obj, HEAD + 0xE), 3);
    if ((int16_t)(d0 - 0x180) < 0 && (int16_t)(d0 - 0x80) >= 0) clr8(O(obj, HEAD + 0xE), 3);
    if (rd16(O(obj, 0x54))) wr16(O(obj, HEAD + 0xE), rd16(O(obj, HEAD + 0xE)) ^ 0x800);
    d0 = (uint16_t)(((int16_t)d0 >> 4) & 0xC);
    wr32(O(obj, HEAD + 8), rom32(HEAD_ARTS + d0));
    uint16_t a0 = rd16(O(obj, ANCHOR));
    wr16(O(obj, HEAD + 0x10), rd16(O(a0, 0x10)));
    wr16(O(obj, HEAD + 0x14), rd16(O(a0, 0x14)));
    if (!rd8(O(obj, HEAD + 0x21))) {
        wr8(O(obj, TRAIL_A + 0x21), 0);
        wr8(O(obj, TRAIL_B + 0x21), 0);
        cpu_charge_insn(c + 8 + 32 + 16);
        return;
    }
    cpu_charge_insn(c + 318 + (rd16(O(obj, 0x54)) ? 10 : 8 + 4));
    wr8(O(obj, TRAIL_A + 0x21), 0xC0);
    wr8(O(obj, TRAIL_B + 0x21), 0xC0);
    d0 = (uint16_t)(rd16(O(obj, FLAIL_ANGLE)) + 0x80);
    if (!rd16(O(obj, 0x54))) d0 = (uint16_t)-d0;
    d0 &= 0x1FE;
    int32_t d1 = (int32_t)sine((uint16_t)(d0 - 0x80)) << 7, d2 = (int32_t)sine(d0) << 7;
    reg_d2 = (uint32_t)d2;
    uint32_t d3 = rd32(O(a0, 0x10)) - (uint32_t)d1, d4 = rd32(O(a0, 0x14)) - (uint32_t)d2;
    wr32(O(obj, TRAIL_A + 0x10), d3);
    wr32(O(obj, TRAIL_A + 0x14), d4);
    d3 -= (uint32_t)d1;
    d4 -= (uint32_t)d2;
    wr32(O(obj, TRAIL_B + 0x10), d3);
    wr32(O(obj, TRAIL_B + 0x14), d4);
}

/* $03A122. A piece of debris in its time (SpawnDebrisTimed), thrown against the boss's
 * speeds from a random spot about it (-$20 to $1F each way). */
void FlailDebris(uint16_t obj)
{
    uint32_t a0, a1;
    if (!SpawnDebrisTimed(&a0, &a1)) return;
    uint16_t piece = (uint16_t)a0;
    SpawnEffectA4(piece, a1);
    wr8(O(piece, 0x20), 0);
    wr32(O(piece, 0x18), rd32(O(obj, 0x18)));
    wr32(O(piece, 0x1C), rd32(O(obj, 0x1C)));
    wr32(O(piece, 0x18), (uint32_t)-(int32_t)rd32(O(piece, 0x18)));
    wr32(O(piece, 0x1C), (uint32_t)-(int32_t)rd32(O(piece, 0x1C)));
    uint16_t d0 = (uint16_t)((rd8(v_random) & 0x3F) - 0x20), d1 = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x20);
    wr16(O(piece, 0x10), (uint16_t)(d0 + rd16(O(obj, 0x10))));
    wr16(O(piece, 0x14), (uint16_t)(d1 + rd16(O(obj, 0x14))));
}

/* an entry's whole byte doubled and added to `base`, to $1FE */
static uint16_t angle_of(uint16_t at, uint16_t base) { return (uint16_t)((uint16_t)(rd8(at) << 1) + base) & 0x1FE; }

/* $03A172. The pose, with no hold left (+$C), the next entry of the sequence a1 from +$58 (a
 * word $FFFE, the end, +$58 left so, $FFFF, from the start, else the hold (high byte, signed,
 * added to the tween's frames less one) and the tween's frames (low), the pose's offset
 * next), the pose tweened, +$11E down and +$17C up, with a hold left, it is counted and the
 * angles stepped. Then the parts' angles (+$56) from the entries' whole bytes, the parts
 * 1, 2, 3-4 and 5-6 (on 3-4's) from the entries 0-3, 7, 8-9, 10-11 (on 8-9's) and 12 (on
 * 10-11's) from 4-7, 13, 14-15, 16-17 (on 14-15's) from 8-10, 18, 19-20, 21-22 (on 19-20's)
 * and 23 (on 21-22's) from 11-14. */
void FlailPose(uint16_t obj, uint32_t seq)
{
    /* charged by instruction, paid before each call (the fit was 88 on entry, 698 on leaving)
     * the angles from $3A1E4 688 with the rts */
    wr16(O(obj, POSE_NEW), 0);
    int step_angles = 1;
    uint32_t c = 16 + 12;
    if ((int16_t)rd16(O(obj, 0xC)) < 0) {
        c += 8;
        for (;;) {
            uint16_t d0 = rd16(O(obj, 0x58));
            c += 12;
            if ((int16_t)d0 < 0) { step_angles = 0; c += 10; break; }
            uint16_t d3 = rom16(seq + d0);
            c += 8 + 14 + 8;
            if (d3 == 0xFFFE) {
                wr16(O(obj, 0x58), d3);
                cpu_charge_insn(c + 8 + 12 + 16);
                return;
            }
            c += 10 + 8;
            if (d3 == 0xFFFF) {
                wr16(O(obj, 0x58), 0);
                c += 8 + 16 + 10;
                continue;
            }
            wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 4));
            wr16(O(obj, POSES_LEFT), (uint16_t)(rd16(O(obj, POSES_LEFT)) - 1));
            wr16(O(obj, POSE_NEW), (uint16_t)(rd16(O(obj, POSE_NEW)) + 1));
            wr16(v_scratch, d3);
            d3 &= 0xFF;
            uint32_t a0 = POSES + (uint32_t)(int32_t)(int16_t)rom16(seq + d0 + 2);
            cpu_charge_insn(c + 10 + 16 + 16 + 16 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
            FlailTween(obj, a0, d3);
            uint16_t d1 = (uint16_t)(int16_t)(int8_t)rd8(v_scratch);
            wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) + d1));
            c = 12 + 4 + 16 + 12;
            if ((int16_t)rd16(O(obj, 0xC)) < 0) { step_angles = 0; c += 10; } else c += 8;
            break;
        }
    } else c += 10;
    if (step_angles) {
        wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
        cpu_charge_insn(c + 16 + 8 + 4 + 20);
        AnglesStep(ANGLES, 14);
        c = 0;
    }
    cpu_charge_insn(c + 688);
    wr16(O(obj, 0xB6), angle_of(ANGLES, 0));
    wr16(O(obj, 0x116), angle_of(ANGLES + 4, 0));
    uint16_t d0 = angle_of(ANGLES + 8, 0);
    wr16(O(obj, 0x176), d0);
    wr16(O(obj, 0x1D6), d0);
    uint16_t d1 = angle_of(ANGLES + 0xC, d0);
    wr16(O(obj, 0x236), d1);
    wr16(O(obj, 0x296), d1);
    wr16(O(obj, 0x2F6), angle_of(ANGLES + 0x10, 0));
    d0 = angle_of(ANGLES + 0x14, 0);
    wr16(O(obj, 0x356), d0);
    wr16(O(obj, 0x3B6), d0);
    d1 = angle_of(ANGLES + 0x18, d0);
    wr16(O(obj, 0x416), d1);
    wr16(O(obj, 0x476), d1);
    wr16(O(obj, 0x4D6), angle_of(ANGLES + 0x1C, d1));
    wr16(O(obj, 0x536), angle_of(ANGLES + 0x20, 0));
    d0 = angle_of(ANGLES + 0x24, 0);
    wr16(O(obj, 0x596), d0);
    wr16(O(obj, 0x5F6), d0);
    d1 = angle_of(ANGLES + 0x28, d0);
    wr16(O(obj, 0x656), d1);
    wr16(O(obj, 0x6B6), d1);
    wr16(O(obj, 0x716), angle_of(ANGLES + 0x2C, 0));
    d0 = angle_of(ANGLES + 0x30, 0);
    wr16(O(obj, 0x776), d0);
    wr16(O(obj, 0x7D6), d0);
    d1 = angle_of(ANGLES + 0x34, d0);
    wr16(O(obj, 0x836), d1);
    wr16(O(obj, 0x896), d1);
    wr16(O(obj, 0x8F6), angle_of(ANGLES + 0x38, d1));
}

/* $03A2CC. The fifteen angles tweened to the pose at a0 (its offsets at $34C54) in d3 frames,
 * d3 less one kept in +$C. */
void FlailTween(uint16_t obj, uint32_t pose, uint16_t frames)
{
    wr16(O(obj, 0xC), frames);
    wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
    AnglesTween(pose, OFFSETS, ANGLES, frames, 14);
}
