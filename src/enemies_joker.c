/* Joker, stage 5's boss (type $15C, at $C620), a 19-part metasprite on a ground that rises
 * with it (four columns drawn as it arrives, the raster table at $9520 fans the plane's lines
 * from its feet, the tiles at $9600 animate), hopping after the player and leaping high to
 * stomp, laying an egg (type $198) at each landing. The poses are scripts of 10 angles
 * tweened in $9400, +$1DC is its squash. v_bossCounter is its stamina. Alien Soldier's
 * instructions, routine by routine. */
#include "game.h"

#define ANGLES 0x9400u              /* 10 angle tweens, a value in 8.8 and its step */
#define POSES 0x03BF88u             /* the poses the scripts' offsets are from */
#define POSE_OFFSETS 0x0350DCu      /* 10 bytes, the angles' offsets (sub_348AA's a1) */
#define RASTER 0x9520u              /* words, the H-interrupt effect's table */
#define TILES_A 0x9600u             /* 8 words, the ground's tiles, queued to VRAM $E188 */
#define TILES_B 0x9610u             /* and $E208 */
#define GROUND_TILES 0x03BC1Au      /* 2 x 16 words, the ground's tiles by v_gameFrames */
#define EDGE_TILES 0x03BC5Au        /* 2 x 8 words, the edge's tiles by +$29C */
#define SCRIPT_INTRO 0x03BF14u
#define SCRIPT_RECOVER 0x03BF2Eu
#define SCRIPT_STAND 0x03BF38u
#define SCRIPT_JUMP 0x03BF42u
#define SCRIPT_FALL 0x03BF4Cu
#define SCRIPT_LEAP 0x03BF56u
#define SCRIPT_STOMP 0x03BF5Cu
#define SCRIPT_SQUAT 0x03BF66u
#define SCRIPT_LAND 0x03BF6Cu
#define SCRIPT_DYING 0x03BF7Eu
#define LEVEL_FLAG 0xF7E7u          /* byte, cleared as the boss goes (not named, a stage flag, unsure) */
#define BOSS_X 0xC630u              /* the boss's x, the object at $C620 */

static void joker_die_start(uint16_t obj);
static void joker_choose(uint16_t obj);
static void joker_stand_start(uint16_t obj);
static void joker_hop_start(uint16_t obj);
static void joker_land_start(uint16_t obj);
static void joker_intro_start(uint16_t obj);
static void joker_recover_start(uint16_t obj);

/* $03B29E. Once started (+4) and shown (+8), with no flash on and the health gone, the death
 * (state $1E at once), else the hit flash and +$BC the x in the stage. Then the state's
 * routine (the table at $3B2E6, offsets from $3B30E). */
void Joker(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 92 on entry, 88 on leaving),
     * the state's jump, move.w 12, movea.w (pc,d0) 14, adda.l 16, jmp (a0) 8 */
    uint32_t c = 12;
    if (!rd16(obj + 4)) c += 10;
    else if (c += 12 + 12, !rd16(obj + 8)) c += 10;
    else {
        c += 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, !rd16(v_bossHealth)) {
            cpu_charge_insn(c + 10);
            joker_die_start(obj);
            return;
        } else c += 12;
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        wr16(obj + 0xBC, (uint16_t)(rd16(v_camX) + rd16(obj + 0x10)));
        c = 12 + 12 + 12;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);
    BossState(obj, 0x03B2E6, 0x03B30E);
}

/* $03B30E. State 0, hidden, +$48 the camera's x, +$4A 4 columns, every object but type $15C
 * cleared. */
void JokerInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 8), 0);
    wr16(O(obj, 0x48), rd16(v_camX));
    wr16(O(obj, 0x4A), 4);
    ClearObjectsBut(0x15C, 0);
}

/* $03B330. State 2, once no job runs, a column of plane A a frame (+$48 8 on, at +$48 plus
 * $158), four of them, then shown, the 19 parts (sub_343EE, the lists at $35056, $350A2,
 * $350B6, the attribute's base $300), the four objects from $CD40 type $10, the boss's type,
 * bit 8 of +2 on it and two parts, the boxes ($1BB3C), the chunks at $3B3F8 drawn, bit 15 of
 * +2 on the 18 parts from $C680, +$35C 2 (arriving), x $238, the squash $40, the H-interrupt
 * effect $10 from its start, the scroll layout $E, plane B by column, then as state 6. */
void JokerColumns(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) >= 0) {
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + 8));
        DrawColumnA((uint16_t)(rd16(O(obj, 0x48)) + 0x158), rd16(v_camY));
        return;
    }
    wr16(O(obj, 8), (uint16_t)(rd16(O(obj, 8)) + 1));
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 18, 0x035056, 0x0350A2, 0x0350B6, obj);   /* (a4, the object itself) */
    uint16_t a0 = 0xCD40;
    for (int i = 0; i < 4; i++, a0 = O(a0, 0x60)) wr16(a0, 0x10);
    wr16(obj, 0x15C);
    set8(O(obj, 2), 0);
    set8(O(obj, 0x362), 0);
    set8(O(obj, 0x6C2), 0);
    ObjectsBoxes(0x01BB3C);
    DrawChunks(0x03B3F8);
    a0 = 0xC680;
    for (int i = 0; i < 18; i++, a0 = O(a0, 0x60)) set8(O(a0, 3), 7);
    wr16(O(obj, 0x35C), 2);
    wr16(O(obj, 0x10), 0x238);
    wr16(O(obj, 0x1DC), 0x40);
    wr16(v_hintEffect, 0x10);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0xE);
    wr8(v_scrollModeB, 2);
    joker_stand_start(obj);
}

/* loc_3B40A, the arrival's message, state $18, the script from its start, $40 frames */
static void joker_intro_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x18);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x11C), 0x40);
    JokerIntroWait(obj);
}

/* loc_3B464, the arrival's frame, the intro script, the squash 2 up to $56 on entries 4 and
 * $10, else one down to $32, on a new entry 8 or $14 the facing (+$54) flipped and +$6D0
 * from +$370, the hold-on at $CCE0, +$6D4 $144, the parts placed, +$374 $144 */
static void joker_intro_frame(uint16_t obj)
{
    JokerScript(obj, SCRIPT_INTRO);
    uint16_t d7 = rd16(O(obj, 0x58));
    if (d7 == 0x10 || d7 == 4) {
        if ((int16_t)(rd16(O(obj, 0x1DC)) - 0x56) < 0) wr16(O(obj, 0x1DC), (uint16_t)(rd16(O(obj, 0x1DC)) + 2));
    } else if ((int16_t)(rd16(O(obj, 0x1DC)) - 0x32) >= 0) {
        wr16(O(obj, 0x1DC), (uint16_t)(rd16(O(obj, 0x1DC)) - 1));
    }
    if (rd16(O(obj, 0x3BC)) && (rd16(O(obj, 0x58)) == 8 || rd16(O(obj, 0x58)) == 0x14)) {
        wr16(O(obj, 0x54), rd16(O(obj, 0x54)) ^ 0x100);
        wr16(O(obj, 0x6D0), rd16(O(obj, 0x370)));
    }
    wr16(O(obj, 0x48), 0xCCE0);
    wr16(O(obj, 0x4A), 0xCCE0);
    wr16(O(obj, 0x6D4), 0x144);
    JokerPlace(obj);
    wr16(O(obj, 0x374), 0x144);
}

/* $03B420. State $18, $40 frames of the arrival, then state $1A and message 5 at once. */
void JokerIntroWait(uint16_t obj)
{
    wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
    if ((int16_t)rd16(O(obj, 0x11C)) >= 0) { joker_intro_frame(obj); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    MessageStart(5);
    JokerIntroMessage(obj);
}

/* $03B434. State $1A, the arrival while the message's timer runs, then state $1C, $40
 * frames, at once. */
void JokerIntroMessage(uint16_t obj)
{
    if (rd16(v_stageTimer)) { joker_intro_frame(obj); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x11C), 0x40);
    JokerIntroEnd(obj);
}

/* $03B446. State $1C, $40 frames more of the arrival, then the flash flags cleared, +$35C
 * off, the camera's bounds $60 further left and $40 further right, the next move at once. */
void JokerIntroEnd(uint16_t obj)
{
    wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
    if ((int16_t)rd16(O(obj, 0x11C)) >= 0) { joker_intro_frame(obj); return; }
    wr8(v_flashFlags, 0);
    wr16(O(obj, 0x35C), 0);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0x60));
    wr16(v_camMaxX, (uint16_t)(rd16(v_camMaxX) + 0x40));
    joker_choose(obj);
}

/* loc_3B4D8, the death's start (never ran, from the listing), a spawn delay of 4, a flash
 * of 2, the timer stopped, every object harmless, state $1E, the script from its start, no
 * squash ($40), falling at -1.125 from rest, the hold-on itself, $80 frames, +$A 0, then
 * state $1E's frame */
static void joker_die_start(uint16_t obj)
{
    wr16(v_spawnDelay, 4);
    wr8(v_flashFlags, 2);
    set8(v_timerStop, 0);
    ObjectsHarmless();
    wr16(O(obj, 4), 0x1E);
    wr16(O(obj, 0x29E), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x54), 0);
    wr16(O(obj, 0x1DC), 0x40);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0xFFFEE000u);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr16(O(obj, 0x11C), 0x80);
    wr16(O(obj, 0xA), 0);
    JokerDieFall(obj);
}

/* loc_3B57A, the death's frame (never ran), the blast, plane A shaken by 4, falling $3000 a
 * frame, while rising the squash (as a long) up to $48, while falling down to $34, the floor
 * at y $120 with a bounce of -3.25, the dying script, the parts placed */
static void joker_fall_frame(uint16_t obj)
{
    JokerBlast(obj);
    wr16(v_shakeLevelA, 4);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0) {
        if ((int16_t)(rd16(O(obj, 0x1DC)) - 0x48) < 0) wr32(O(obj, 0x1DC), rd32(O(obj, 0x1DC)) + 0x18000);
    } else {
        if ((int16_t)(rd16(O(obj, 0x1DC)) - 0x34) >= 0) wr32(O(obj, 0x1DC), rd32(O(obj, 0x1DC)) - 0x18000);
        if ((int16_t)(rd16(O(obj, 0x14)) - 0x120) >= 0) {
            wr16(O(obj, 0x14), 0x120);
            wr32(O(obj, 0x1C), 0xFFFCC000u);
        }
    }
    JokerScript(obj, SCRIPT_DYING);
    JokerPlace(obj);
}

/* loc_3B56A. State $1E (never ran, from the listing), $80 frames, then state $20, a line's
 * flash (sub_3ABA), the death's frame. */
void JokerDieFall(uint16_t obj)
{
    wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
    if ((int16_t)rd16(O(obj, 0x11C)) < 0) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    FlashLine1();
    joker_fall_frame(obj);
}

/* $03B52E. State $20 (never ran, from the listing), the palette tinted by +$A, up a frame, the
 * death's frame until $20, then state $22, the boss gone (+2 and +8 0), every object but type
 * $15C cleared, plane A's scroll mode 4, the object sub_269E6 makes $10 lower. */
void JokerFadeOut(uint16_t obj)
{
    JokerTint(obj);
    wr16(O(obj, 0xA), (uint16_t)(rd16(O(obj, 0xA)) + 1));
    if ((int16_t)(rd16(O(obj, 0xA)) - 0x20) < 0) { joker_fall_frame(obj); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 2), 0);
    wr16(O(obj, 8), 0);
    ClearObjectsBut(0x15C, 0);
    wr8(v_scrollModeA, 4);
    uint16_t a0 = Object150At(obj);
    wr16(O(a0, 0x14), (uint16_t)(rd16(O(a0, 0x14)) + 0x10));
}

/* $03B5D4. State $22 (never ran, from the listing), +$A 2 down to 0 (then state $24, $70
 * frames), the tint. */
void JokerFadeIn(uint16_t obj)
{
    wr16(O(obj, 0xA), (uint16_t)(rd16(O(obj, 0xA)) - 2));
    if (!rd16(O(obj, 0xA))) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x11C), 0x70);
    }
    JokerTint(obj);
}

/* $03B5E8. State $24 (never ran, from the listing), $70 frames, then off the screen (+2 bit
 * 4), both planes' scroll modes 0, LEVEL_FLAG cleared. */
void JokerGone(uint16_t obj)
{
    wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
    if ((int16_t)rd16(O(obj, 0x11C)) >= 0) return;
    set8(O(obj, 2), 4);
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    wr8(LEVEL_FLAG, 0);
}

/* $03B602. Never ran (from the listing), the debris' sound, in a free slot from $D9A0 down,
 * one time in 8 a falling piece (sub_2A85E), else a spark (sub_2A7BE) behind the plane (+3
 * bit 7) with an x speed four times a random word, rising at -2 with the art $E953C (or, on
 * v_random's bit 0, resting with $E9604), at a random spot within $20 across and $12 up of
 * the boss. */
void JokerBlast(uint16_t obj)
{
    DebrisSound();
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    if (!(rd16(v_random) & 7)) {
        FallingPiece174(a0);
    } else {
        Spark160(a0);
        set8(O(a0, 3), 7);
        wr32(O(a0, 0x18), (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
        wr32(O(a0, 8), 0xE953C);
        wr16(O(a0, 0x1C), 0xFFFE);
        if (bit8(v_random, 0)) {
            wr32(O(a0, 8), 0xE9604);
            wr16(O(a0, 0x1C), 0);
        }
    }
    wr8(O(a0, 0x20), 0);
    uint16_t d0 = (uint16_t)((rd8(v_random) & 0x3F) - 0x20 + rd16(O(obj, 0x10)));
    uint16_t d1 = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x12 + rd16(O(obj, 0x14)));
    wr16(O(a0, 0x10), d0);
    wr16(O(a0, 0x14), d1);
}

/* $03B68E. Never ran (from the listing), the palette tinted (sub_3B28) by half of +$A. */
void JokerTint(uint16_t obj)
{
    TintPalette((uint16_t)((int16_t)rd16(O(obj, 0xA)) >> 1));
}

/* loc_3B69A, the next move, state 4, the script from its start, the hold-ons itself and
 * $C980, +$374 $144, no x speed, no squash, with the stamina gone the recovery at once, else
 * by the player's distance and v_random, under $6A away a stand one time in 4 else a hop,
 * further a hop one time in 16 else a stand */
static void joker_choose(uint16_t obj)
{
    wr16(O(obj, 4), 4);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xC980);
    wr16(O(obj, 0x374), 0x144);
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, 0x1DC), 0x40);
    if ((int16_t)rd16(v_bossCounter) <= 0) { joker_recover_start(obj); return; }
    uint16_t dx, dy;
    uint32_t one;
    if ((int16_t)(PlayerDistance(obj, &dx, &dy, &one) - 0x6A) < 0) {
        if (!(rd16(v_random) & 3)) joker_stand_start(obj);
        else joker_hop_start(obj);
        return;
    }
    if (!(rd16(v_random) & 0xF)) joker_hop_start(obj);
    else joker_stand_start(obj);
}

/* loc_3B6F8 (state 4's entry), the recovery, state $26, $30 frames (unused), then its frame */
static void joker_recover_start(uint16_t obj)
{
    wr16(O(obj, 4), 0x26);
    wr16(O(obj, 0x11C), 0x30);
    JokerRecover(obj);
}

/* $03B6F8. State 4's entry, the recovery (loc_3B6F8). */
void JokerRecoverStart(uint16_t obj)
{
    joker_recover_start(obj);
}

/* $03B704. State $26, once the stamina is full (v_bossCounterFull's bit 0, taken), the next
 * move at once, else 2 of stamina a frame, the recovering script, the parts placed. */
void JokerRecover(uint16_t obj)
{
    int full = bit8(v_bossCounterFull, 0);
    clr8(v_bossCounterFull, 0);
    if (full) { joker_choose(obj); return; }
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 2));
    JokerScript(obj, SCRIPT_RECOVER);
    JokerPlace(obj);
}

/* loc_3B722, a stand, +$26 $16, state 6, the script from its start, the hold-ons itself and
 * $C980, +$374 $144, then its frame */
static void joker_stand_start(uint16_t obj)
{
    wr16(O(obj, 0x26), 0x16);
    wr16(O(obj, 4), 6);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xC980);
    wr16(O(obj, 0x374), 0x144);
    JokerStand(obj);
}

/* $03B748. State 6, the standing script, the parts placed, at its end the jump, sound $44
 * (twice), state 8, the script from its start, the hold-on itself, the squash's speed -1.25,
 * rising at -5, plane A shaken by 2, $C of stamina spent (not while arriving), the x speed
 * -1.25 while arriving, else 1 plus a random fraction toward the player. */
void JokerStand(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x58)) >= 0) {
        JokerScript(obj, SCRIPT_STAND);
        JokerPlace(obj);
        return;
    }
    QueueSoundUnless2(0x44);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x23C), 0xFFFEC000u);
    wr32(O(obj, 0x1C), 0xFFFB0000u);
    wr16(v_shakeLevelA, 2);
    QueueSoundUnless2(0x44);
    if (!rd16(O(obj, 0x35C))) wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0xC));
    if (rd16(O(obj, 0x35C))) {
        wr32(O(obj, 0x18), 0xFFFEC000u);
    } else {
        uint16_t dx, dy;
        uint32_t one;
        PlayerDistance(obj, &dx, &dy, &one);
        uint32_t d0 = 0x10000 | rd16(v_random);
        if ((int16_t)dx < 0) d0 = 0u - d0;
        wr32(O(obj, 0x18), d0);
    }
    JokerJump(obj);
}

/* $03B7E0. The squash's speed +$23C $A00 up and added to the squash (a long), gravity $2000. */
void JokerJumpStep(uint16_t obj)
{
    wr32(O(obj, 0x23C), rd32(O(obj, 0x23C)) + 0xA00);
    wr32(O(obj, 0x1DC), rd32(O(obj, 0x1DC)) + rd32(O(obj, 0x23C)));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
}

/* $03B7CE. State 8, the jump's step, once falling, state $A with the script from its start
 * (at once), else the jumping script, the parts placed. */
void JokerJump(uint16_t obj)
{
    JokerJumpStep(obj);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x58), 0);
        wr16(O(obj, 0xC), 0xFFFF);
        JokerJumpFall(obj);
        return;
    }
    JokerScript(obj, SCRIPT_JUMP);
    JokerPlace(obj);
}

/* $03B808. State $A, the jump's step, once the foot (+$374) is down at $144, the landing at
 * once, else the falling script, the parts placed. */
void JokerJumpFall(uint16_t obj)
{
    JokerJumpStep(obj);
    if ((int16_t)(rd16(O(obj, 0x374)) - 0x144) >= 0) { joker_land_start(obj); return; }
    JokerScript(obj, SCRIPT_FALL);
    JokerPlace(obj);
}

/* loc_3B820, the landing, state $C, the script from its start, the hold-on $C980, +$374
 * $144, no y speed, sound $53, an egg, then its frame */
static void joker_land_start(uint16_t obj)
{
    wr16(O(obj, 4), 0xC);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x4A), 0xC980);
    wr16(O(obj, 0x374), 0x144);
    wr32(O(obj, 0x1C), 0);
    QueueSoundUnless2(0x53);
    JokerLayEgg(obj);
    JokerLand(obj);
}

/* $03B84E. State $C, the landing script (the squash 2 down to $30 before entry $C, one up to
 * $40 from it), the x speed slowing, the parts placed, at its end, while arriving, a stand
 * at x $190 and over else the arrival's message, otherwise the next move, at once. */
void JokerLand(uint16_t obj)
{
    uint16_t d0 = rd16(O(obj, 0x58));
    if ((int16_t)d0 < 0) {
        if (rd16(O(obj, 0x35C))) {
            if ((int16_t)(rd16(O(obj, 0x10)) - 0x190) >= 0) joker_stand_start(obj);
            else joker_intro_start(obj);
            return;
        }
        joker_choose(obj);
        return;
    }
    if ((int16_t)(d0 - 0xC) >= 0) {
        if ((int16_t)(rd16(O(obj, 0x1DC)) - 0x40) < 0) wr16(O(obj, 0x1DC), (uint16_t)(rd16(O(obj, 0x1DC)) + 1));
    } else if ((int16_t)(rd16(O(obj, 0x1DC)) - 0x30) >= 0) {
        wr16(O(obj, 0x1DC), (uint16_t)(rd16(O(obj, 0x1DC)) - 2));
    }
    JokerSlow(obj);
    JokerScript(obj, SCRIPT_LAND);
    JokerPlace(obj);
}

/* loc_3B89E, a hop, state $E, the script from its start, the hold-ons itself and $C980, +$374
 * $144, then its frame */
static void joker_hop_start(uint16_t obj)
{
    wr16(O(obj, 4), 0xE);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xC980);
    wr16(O(obj, 0x374), 0x144);
    JokerHop(obj);
}

/* $03B8BE. State $E, the squash (a long) $8000 down a frame with the standing script, the
 * parts placed, at its end the leap, sound $44 (twice), +$26 $56, state $10, the script from
 * its start, the hold-on itself, rising at -8, $3E of stamina spent, plane A shaken by 2. */
void JokerHop(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x58)) >= 0) {
        wr32(O(obj, 0x1DC), rd32(O(obj, 0x1DC)) - 0x8000);
        JokerScript(obj, SCRIPT_STAND);
        JokerPlace(obj);
        return;
    }
    QueueSoundUnless2(0x44);
    wr16(O(obj, 0x26), 0x56);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x1C), 0xFFF80000u);
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x3E));
    wr16(v_shakeLevelA, 2);
    QueueSoundUnless2(0x44);
    JokerLeap(obj);
}

/* $03B91A. State $10, gravity $2000, the squash 2 up, while the squash's foot (half the
 * squash over $40, from y) is at $C8 and over, the leaping script and the parts placed, else
 * the stomp, state $12, the script from its start, the squash's speed -2, no y speed, plane
 * A shaken by 5, sound $A1, +$26 $16, at once. */
void JokerLeap(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    wr16(O(obj, 0x1DC), (uint16_t)(rd16(O(obj, 0x1DC)) + 2));
    uint16_t d0 = (uint16_t)(((int16_t)(uint16_t)(rd16(O(obj, 0x1DC)) - 0x40) >> 1) + rd16(O(obj, 0x14)));
    if ((int16_t)(d0 - 0xC8) >= 0) {
        JokerScript(obj, SCRIPT_LEAP);
        JokerPlace(obj);
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr32(O(obj, 0x23C), 0xFFFE0000u);
    wr32(O(obj, 0x1C), 0);
    wr16(v_shakeLevelA, 5);
    QueueSoundUnless2(0xA1);
    wr16(O(obj, 0x26), 0x16);
    JokerStomp(obj);
}

/* $03B978. State $12, the squash's speed $1000 up, while negative added to the squash (a
 * long), y from the squash, the stomping script, the parts placed, at its end state $14 with
 * the script from its start and no squash speed, at once. */
void JokerStomp(uint16_t obj)
{
    wr32(O(obj, 0x23C), rd32(O(obj, 0x23C)) + 0x1000);
    if ((int32_t)rd32(O(obj, 0x23C)) < 0) wr32(O(obj, 0x1DC), rd32(O(obj, 0x1DC)) + rd32(O(obj, 0x23C)));
    JokerHeight(obj);
    if ((int16_t)rd16(O(obj, 0x58)) < 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x58), 0);
        wr16(O(obj, 0xC), 0xFFFF);
        wr32(O(obj, 0x23C), 0);
        JokerSquat(obj);
        return;
    }
    JokerScript(obj, SCRIPT_STOMP);
    JokerPlace(obj);
}

/* $03B9D0. The squash's speed +$23C $180 up and added to the squash (a long). */
void JokerSquashStep(uint16_t obj)
{
    wr32(O(obj, 0x23C), rd32(O(obj, 0x23C)) + 0x180);
    wr32(O(obj, 0x1DC), rd32(O(obj, 0x1DC)) + rd32(O(obj, 0x23C)));
}

/* $03B9B4. State $14, the squash's step, under $40, y from it, the squatting script, the
 * parts placed, else state $16 with the script from its start, at once. */
void JokerSquat(uint16_t obj)
{
    JokerSquashStep(obj);
    if ((int16_t)(rd16(O(obj, 0x1DC)) - 0x40) < 0) {
        JokerHeight(obj);
        JokerScript(obj, SCRIPT_SQUAT);
        JokerPlace(obj);
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    JokerSpring(obj);
}

/* $03B9F0. State $16, the squash's speed $280 more up and the step, gravity $2000, the
 * landing at once when the foot (+$374) is at $140, else the falling script, the parts
 * placed. */
void JokerSpring(uint16_t obj)
{
    wr32(O(obj, 0x23C), rd32(O(obj, 0x23C)) + 0x280);
    JokerSquashStep(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    if ((int16_t)(rd16(O(obj, 0x374)) - 0x140) >= 0) { joker_land_start(obj); return; }
    JokerScript(obj, SCRIPT_FALL);
    JokerPlace(obj);
}

/* divs.w's quotient as the 68k leaves the register, unchanged on an overflow */
static uint32_t divs_l(uint32_t n, int16_t d)
{
    int32_t q = (int32_t)n / d;
    if (q != (int16_t)q) return n;
    return ((uint32_t)((int32_t)n % d) << 16) | (uint16_t)q;
}

static uint32_t swap32(uint32_t v) { return (v << 16) | (v >> 16); }

/* $03BA1A. The feet ($CD40, $CE00) at (-$1C, $10) and ($1C, $10) and the knees ($CDA0,
 * $CE60) at (-$1D, h) and ($1D, h), h $24 plus half the squash over $40, the pairs swapped
 * when facing right (+$54), the 22 parts placed and on screen (sub_343CE), plane B's camera x
 * $C0 less the boss's x between $60 and $1E0, else -$18E. The raster table at RASTER, 96
 * words from $80 down by 2, then from the entry of y less $98 outward 31 each way, a fan
 * from $1B0 less y by the squash's ratio (a division). The ground's tiles at TILES_A and
 * TILES_B from GROUND_TILES by v_gameFrames (the pair, and $800 over it, swapped), every 16
 * frames +$29E flipped, on even frames +$29C 4 toward 0 or $C by it, the edge's tiles from
 * EDGE_TILES by +$29C, both rows queued to VRAM ($E188 and $E208). */
void JokerPlace(uint16_t obj)
{
    uint16_t a0 = 0xCD40, a1 = 0xCE00, a2 = 0xCDA0, a3 = 0xCE60;
    if (rd16(O(obj, 0x54))) {
        uint16_t t = a0; a0 = a1; a1 = t;
        t = a2; a2 = a3; a3 = t;
    }
    /* the movea.w's 32, tst.w 12, beq.s or the exg's, the positions 24, the feet 64, the knees'
     * height 36 and the knees 56, moveq and jsr 24 */
    cpu_charge_insn(32 + 12 + (rd16(O(obj, 0x54)) ? 8 + 12 : 10) + 24 + 64 + 36 + 56 + 24);
    wr16(O(a0, 0x40), 0xFFE4);
    wr16(O(a0, 0x44), 0x10);
    wr16(O(a1, 0x40), 0x1C);
    wr16(O(a1, 0x44), 0x10);
    uint16_t d5 = (uint16_t)(((int16_t)(uint16_t)(rd16(O(obj, 0x1DC)) - 0x40) >> 1) + 0x24);
    wr16(O(a2, 0x40), 0xFFE3);
    wr16(O(a2, 0x44), d5);
    wr16(O(a3, 0x40), 0x1D);
    wr16(O(a3, 0x44), d5);
    MetaUpdate(obj, 21);
    uint32_t c;
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x60) < 0) c = 16 + 10 + 16 + 10;
    else if ((int16_t)(rd16(O(obj, 0x10)) - 0x1E0) >= 0) c = 16 + 8 + 16 + 8 + 16 + 10;
    else c = 16 + 8 + 16 + 10 + 8 + 12 + 12;
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x60) < 0 || (int16_t)(rd16(O(obj, 0x10)) - 0x1E0) >= 0)
        wr16(v_camBX, 0xFE72);
    else
        wr16(v_camBX, (uint16_t)(0xC0 - rd16(O(obj, 0x10))));
    c += 8 + 8 + 8 + 96 * 12 + 95 * 10 + 14;   /* the raster's 96 words */
    uint16_t d0 = 0x80;
    a0 = RASTER;
    for (int i = 0; i < 0x60; i++) {
        wr16(a0, d0);
        a0 = O(a0, 2);
        d0 = (uint16_t)(d0 - 2);
    }
    uint32_t step = 0;
    uint16_t over = (uint16_t)(rd16(O(obj, 0x1DC)) - 0x40);
    c += 4 + 12 + 8;
    if (!over) c += 10;
    else c += 8 + 4 + 24 + divs_cycles((int32_t)(int16_t)over << 8, (int16_t)rd16(O(obj, 0x1DC)), 8) + 4 + 8 + 24 + 10;
    /* the fan's setup 80, its 31 lines 48 each with dbf, the ground's tiles 232 */
    c += 80 + 31 * 48 + 30 * 10 + 14 + 232;
    if (over) {
        step = (uint32_t)((int32_t)(int16_t)over << 8);
        step = divs_l(step, (int16_t)rd16(O(obj, 0x1DC)));
        step = swap32(step) & 0xFFFF0000u;
        step = (uint32_t)((int32_t)step >> 8);
        step <<= 1;
    }
    uint32_t d3 = (uint16_t)(0x1B0 - rd16(O(obj, 0x14))), d4 = d3;
    d0 = (uint16_t)(rd16(O(obj, 0x14)) - 0x98 + RASTER) & 0xFFFE;
    a0 = d0;
    a1 = d0;
    for (int i = 0; i < 31; i++) {
        a0 = O(a0, -2);
        wr16(a0, (uint16_t)d3);
        wr16(a1, (uint16_t)d4);
        a1 = O(a1, 2);
        d3 = swap32(swap32(d3) + step);
        d4 = swap32(swap32(d4) - step);
    }
    a0 = TILES_A;
    a1 = TILES_B;
    d0 = rd16(v_gameFrames) & 0x1C;
    uint16_t d1 = rom16(GROUND_TILES + d0), d2 = rom16(GROUND_TILES + d0 + 2);
    d3 = rom16(GROUND_TILES + d0 + 0x20);
    d4 = rom16(GROUND_TILES + d0 + 0x22);
    wr16(O(a0, 8), d1);
    wr16(O(a0, 0xA), d2);
    d1 = (uint16_t)(d1 + 0x800);
    d2 = (uint16_t)(d2 + 0x800);
    wr16(O(a0, 4), d2);
    wr16(O(a0, 6), d1);
    wr16(O(a1, 8), (uint16_t)d3);
    wr16(O(a1, 0xA), (uint16_t)d4);
    d3 = (uint16_t)(d3 + 0x800);
    d4 = (uint16_t)(d4 + 0x800);
    wr16(O(a1, 4), (uint16_t)d4);
    wr16(O(a1, 6), (uint16_t)d3);
    c += 12 + 8 + ((rd16(v_gameFrames) & 0xF) ? 10 : 8 + 20);
    if (!(rd16(v_gameFrames) & 0xF)) wr16(O(obj, 0x29E), rd16(O(obj, 0x29E)) ^ 1);
    d0 = rd16(O(obj, 0x29C));
    c += 12 + 16;
    if (bit8(v_gameFrames + 1, 0)) c += 10;
    else {
        c += 8 + 12;
        if (!rd16(O(obj, 0x29E))) {
            d0 = (uint16_t)(d0 - 4);
            c += 12 + 4 + ((int16_t)d0 < 0 ? 8 + 4 + 10 : 10);
            if ((int16_t)d0 < 0) d0 = 0;
        } else {
            d0 = (uint16_t)(d0 + 4);
            c += 10 + 4 + 8 + ((int16_t)(d0 - 0x10) >= 0 ? 8 + 4 : 10);
            if ((int16_t)(d0 - 0x10) >= 0) d0 = 12;
        }
    }
    /* the edge's tiles 200, the two DMA entries pushed (the 68k's own, inline) 208 */
    cpu_charge_insn(c + 200 + 208);
    wr16(O(obj, 0x29C), d0);
    d1 = rom16(EDGE_TILES + d0);
    d2 = rom16(EDGE_TILES + d0 + 2);
    d3 = rom16(EDGE_TILES + d0 + 0x10);
    d4 = rom16(EDGE_TILES + d0 + 0x12);
    wr16(O(a0, 0xC), d1);
    wr16(O(a0, 0xE), d2);
    d1 = (uint16_t)(d1 + 0x800);
    d2 = (uint16_t)(d2 + 0x800);
    wr16(a0, d2);
    wr16(O(a0, 2), d1);
    wr16(O(a1, 0xC), (uint16_t)d3);
    wr16(O(a1, 0xE), (uint16_t)d4);
    d3 = (uint16_t)(d3 + 0x800);
    d4 = (uint16_t)(d4 + 0x800);
    wr16(a1, (uint16_t)d4);
    wr16(O(a1, 2), (uint16_t)d3);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    QueueDma(0x61880083u, 0xFF0000u | TILES_A, 0x94009308u);   /* (the same words as the 68k pushes) */
    QueueDma(0x62080083u, 0xFF0000u | TILES_B, 0x94009308u);
}

/* $03BC7A. y, $C8 plus half the squash over $40. */
void JokerHeight(uint16_t obj)
{
    wr16(O(obj, 0x14), (uint16_t)(((int16_t)(uint16_t)(rd16(O(obj, 0x1DC)) - 0x40) >> 1) + 0xC8));
}

/* $03BC8E. The x speed $2000 nearer 0, not past it. */
void JokerSlow(uint16_t obj)
{
    uint32_t d0 = rd32(O(obj, 0x18));
    if (!d0) return;
    if ((int32_t)d0 < 0) {
        d0 += 0x2000;
        if ((int32_t)d0 >= 0) d0 = 0;
        wr32(O(obj, 0x18), d0);
        return;
    }
    d0 -= 0x2000;
    if ((int32_t)d0 < 0) d0 = 0;
    wr32(O(obj, 0x18), d0);
}

/* an angle from a byte of ANGLES, twice it, in the circle */
static uint16_t angle_of(uint16_t at) { return (uint16_t)(rd8(at) << 1) & 0x1FE; }

/* $03BCB4. The pose script at `script` (as BarbarScript's, the poses from POSES, +$35E the
 * entries since the loop, +$3BC set on a new entry), the frames to hold the word's high byte,
 * the tween's the low. Then the angles into the parts' +$56, 1-2 (a), 3-4 (a+b), 11-12 (c),
 * 13-14 (c+d), 6-7 (e), 8-9 (e+f), 10 (e+f+g), 15-16 (h), 17-18 (h+i), 19 (h+i+j). */
void JokerScript(uint16_t obj, uint32_t script)
{
    wr16(O(obj, 0x3BC), 0);
    uint32_t c = 16 + 12;
    if ((int16_t)rd16(O(obj, 0xC)) >= 0) { c += 10; goto step; }
    c += 8;
    for (;;) {
        uint16_t d0 = rd16(O(obj, 0x58));
        c += 12;
        if ((int16_t)d0 < 0) { cpu_charge_insn(c + 10); goto angles; }
        c += 12 + 18;
        if (rom8(script + d0) == 0x80) {        /* (never ran) */
            cpu_charge_insn(c + 8 + 14 + 20);
            QueueSoundUnless2(rom8(script + d0 + 1));
            wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 2));
            d0 = rd16(O(obj, 0x58));
            c = 16 + 12;
        } else {
            c += 10;
        }
        uint16_t d3 = rom16(script + d0);
        c += 14 + 8;
        if (d3 == 0xFFFE) {
            wr16(O(obj, 0x58), d3);
            cpu_charge_insn(c + 8 + 12 + 16);
            return;
        }
        c += 10 + 8;
        if (d3 == 0xFFFF) {
            wr16(O(obj, 0x58), 0);
            wr16(O(obj, 0x35E), 0);
            c += 8 + 16 + 16 + 10;
            continue;
        }
        wr16(v_scratch, d3);
        d3 &= 0xFF;
        uint32_t pose = POSES + (uint32_t)(int32_t)(int16_t)rom16(script + d0 + 2);
        cpu_charge_insn(c + 10 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
        JokerTween(obj, pose, d3);
        wr16(O(obj, 0xC), rd8(v_scratch));
        wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 4));
        wr16(O(obj, 0x35E), (uint16_t)(rd16(O(obj, 0x35E)) + 1));
        wr16(O(obj, 0x3BC), (uint16_t)(rd16(O(obj, 0x3BC)) + 1));
        c = 4 + 12 + 12 + 16 + 16 + 16 + 12;
        if ((int16_t)rd16(O(obj, 0xC)) < 0) { cpu_charge_insn(c + 10); goto angles; }
        c += 8;
        break;
    }
step:
    wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
    cpu_charge_insn(c + 16 + 8 + 4 + 20);
    AnglesStep(ANGLES, 9);
angles: {
        uint16_t d0, d1;
        d0 = angle_of(ANGLES);
        wr16(O(obj, 0xB6), d0);
        wr16(O(obj, 0x116), d0);
        d1 = (uint16_t)((rd8(ANGLES + 4) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x176), d1);
        wr16(O(obj, 0x1D6), d1);
        d0 = angle_of(ANGLES + 8);
        wr16(O(obj, 0x416), d0);
        wr16(O(obj, 0x476), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0xC) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x4D6), d1);
        wr16(O(obj, 0x536), d1);
        d0 = angle_of(ANGLES + 0x10);
        wr16(O(obj, 0x236), d0);
        wr16(O(obj, 0x296), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0x14) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x2F6), d1);
        wr16(O(obj, 0x356), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x18) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x3B6), d0);
        d0 = angle_of(ANGLES + 0x1C);
        wr16(O(obj, 0x596), d0);
        wr16(O(obj, 0x5F6), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0x20) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x656), d1);
        wr16(O(obj, 0x6B6), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x24) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x716), d0);
        /* 20 the setup, 476 the ten parts, 16 the rts */
        cpu_charge_insn(20 + 476 + 16);
    }
}

/* $03BDF4. The pose at `pose` reached in `frames` (sub_348AA, 10 angles, the offsets at
 * POSE_OFFSETS), +$C the frames. */
void JokerTween(uint16_t obj, uint32_t pose, uint16_t frames)
{
    wr16(O(obj, 0xC), frames);
    AnglesTween(pose, POSE_OFFSETS, ANGLES, frames, 9);
}

/* $03BE16. Not while arriving (+$35C), an egg (type $198) in a free slot of the 4 from
 * $D700, $14 of stamina spent, its words, $26 under the boss, +$48 $C0 frames to its first
 * shot, +$4A 4 shots. */
void JokerLayEgg(uint16_t obj)
{
    if (rd16(O(obj, 0x35C))) return;
    uint16_t a0 = 0xD700, type;
    if (!FreeSlot4(&a0, &type)) return;
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x14));
    wr16(a0, 0x198);
    wr16(O(a0, 2), 0x8100);
    wr16(O(a0, 0xE), 0x436A);
    wr16(O(a0, 8), 0x500);
    wr16(O(a0, 0xA), 0xF8F8);
    wr8(O(a0, 0x20), 0x20);
    wr16(O(a0, 0x24), 0x50);
    wr8(O(a0, 0x21), 0x80);
    wr32(O(a0, 0x28), 0xF808F808u);
    wr16(O(a0, 0x10), rd16(O(obj, 0x10)));
    wr16(O(a0, 0x14), rd16(O(obj, 0x14)));
    wr16(O(a0, 0x14), (uint16_t)(rd16(O(a0, 0x14)) + 0x26));
    wr16(O(a0, 0x48), 0xC0);
    wr16(O(a0, 0x4A), 4);
}

/* ---- the eggs (type $198) ---- */

/* $03BE84. Type $198. Before the spawn delay has passed, off the screen (never ran). Hit
 * (+$24), it bursts (loc_2A5B6). Under y $148 it sinks 2 a frame at the boss's x. Every +$48
 * frames a shot at the player (sub_2B4BE, $8004) from a free slot of the 4 from $D400, the
 * next in $50 to $CF frames, and one of its 4 gone, the last bursting it, under $30 frames to
 * the shot its size (+$A) $F7F8 and $F9F8 by frames with bit 1 set, else $F8F8. */
void Egg(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) {
        set8(O(obj, 2), 4);
        return;
    }
    if ((int16_t)rd16(O(obj, 0x24)) < 0) { PuffBurst(obj); return; }
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x148) < 0) {
        wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) + 2));
        wr16(O(obj, 0x10), rd16(BOSS_X));
    }
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) {
        wr16(O(obj, 0xA), 0xF8F8);
        if ((int16_t)(rd16(O(obj, 0x48)) - 0x30) >= 0) return;
        wr16(O(obj, 0xA), 0xF7F8);
        if (bit8(v_gameFrames + 1, 1)) return;
        wr16(O(obj, 0xA), 0xF9F8);
        return;
    }
    uint16_t a0 = 0xD400, type;
    if (FreeSlot4(&a0, &type)) {
        wr16(O(a0, 0x10), rd16(O(obj, 0x10)));
        wr16(O(a0, 0x14), rd16(O(obj, 0x14)));
        reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x8004;
        DescribedShot0(a0, 0x8004, 0);   /* aimed at the player, the angle (d6, stale) unused */
        wr16(O(obj, 0x48), (uint16_t)((rd16(v_random) & 0x7F) + 0x50));
    }
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) < 0) PuffBurst(obj);
}
