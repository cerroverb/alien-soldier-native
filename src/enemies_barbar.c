/* Madam Barbar, stages 3-4's boss (type $118, at $C620), a 28-part metasprite that walks after
 * the player, bites (two jaw angles), spits spitballs (type $11C) and drops grabbers (type $120)
 * that walk up to the player and hold on, its poses are scripts of 12 angles tweened in $9400.
 * v_bossCounter is its stamina, the moves spend it, the rest state fills it. Alien Soldier's
 * instructions, routine by routine. */
#include "game.h"

#define ANGLES 0x9400u              /* 12 angle tweens, a value in 8.8 and its step */
#define POSES 0x03B20Eu             /* the poses the scripts' offsets are from */
#define POSE_OFFSETS 0x034F14u      /* 12 bytes, the angles' offsets (sub_348AA's a1) */
#define WOBBLE 0x03AACEu            /* 16 bytes, the wobble by v_gameFrames */
#define JAW_L 0xC7FCu               /* the jaws' angles, the boss's +$1DC and +$1DE */
#define JAW_R 0xC7FEu
#define SCRIPT_IDLE 0x03B1B2u
#define SCRIPT_SPAWN 0x03B1BCu
#define SCRIPT_DYING 0x03B1C6u
#define SCRIPT_BITE 0x03B1D0u
#define SCRIPT_LEFT 0x03B1EAu
#define SCRIPT_RIGHT 0x03B1FCu
#define DUST_EFFECT 0x03B178u
#define PLAYER_X 0xA410u            /* the player object's x */
#define DEATH_WAIT 0x809Eu          /* word, set to $48 as the boss dies (not named, what reads it is unsure) */

/* ---- the boss ---- */

static void barbar_die_start(uint16_t obj);

/* $03A47C. Once started (+4) and shown (+8), with no flash on and the health gone, the death
 * (the sound queue's countdown, the timer stopped, a flash of 2, every object harmless, a
 * spawn delay of 4, state $A at once), else the hit flash and +$BC the x in the stage. Then
 * the state's routine (the table at $3A4E4, offsets from $3A4FE). */
void Barbar(uint16_t obj)
{
    uint32_t c = 12;
    if (!rd16(O(obj, 4))) c += 10;
    else if (c += 12 + 12, !rd16(O(obj, 8))) c += 10;
    else {
        c += 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, !rd16(v_bossHealth)) {
            wr8(v_soundCountdown, 1);
            set8(v_timerStop, 0);
            wr8(v_flashFlags, 2);
            cpu_charge_insn(c + 8 + 16 + 20 + 16 + 20);
            ObjectsHarmless();
            wr16(v_spawnDelay, 4);
            cpu_charge_insn(16 + 10);
            barbar_die_start(obj);
            return;
        }
        else c += 10;
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        wr16(O(obj, 0xBC), (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10))));
        c = 12 + 12 + 12;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);   /* move.w, movea.w (d8,pc,Xn), adda.l, jmp (a0) */
    BossState(obj, 0x03A4E4, 0x03A4FE);
}

/* $03A4FE. State 0, hidden (+8), every object but types $118 and $12C cleared, the sound
 * queue's countdown 1. */
void BarbarInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 8), 0);
    ClearObjectsBut(0x118, 0x12C);
    wr8(v_soundCountdown, 1);
}

/* $03A51C. State 2, once no job runs, shown, the 28 parts (sub_343EE, the lists at $34E48,
 * $34EBC, $34EDA, the attribute's base $300), four parts' bit 8 and six parts' bit 15 of +2,
 * the boss's own words (its art pointer the angles at $9800, $3A9, $100, $8BA9, $100), the
 * boxes ($1BAF4), the chunks at $3A5F2 drawn, the layers, the wobble, the pose at POSES set,
 * then as state 4. */
void BarbarStart(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(O(obj, 8), (uint16_t)(rd16(O(obj, 8)) + 1));
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 28, 0x034E48, 0x034EBC, 0x034EDA, obj);   /* (a4, the object itself) */
    set8(O(obj, 0x962), 0);
    set8(O(obj, 0x9C2), 0);
    set8(O(obj, 0xA22), 0);
    set8(O(obj, 0xA82), 0);
    set8(O(obj, 0x18E), 7);
    set8(O(obj, 0x1EE), 7);
    set8(O(obj, 0x24E), 7);
    set8(O(obj, 0x3CE), 7);
    set8(O(obj, 0x42E), 7);
    set8(O(obj, 0x48E), 7);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(obj, 0x118);
    wr16(O(obj, 2), 0xCD00);
    wr32(O(obj, 8), 0xFFFF9800u);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr8(O(obj, 0x20), 0x20);
    wr16(0x9800, 0x3A9);
    wr16(0x9802, 0x100);
    wr16(0x9806, 0x8BA9);
    wr16(0x9808, 0x100);
    wr16(O(obj, 0x17E), 1);
    wr16(O(obj, 0x9D0), 0x248);
    ObjectsBoxes(0x01BAF4);
    DrawChunks(0x03A5F2);
    BarbarLayers(obj);
    BarbarWobble(obj);
    BarbarPoseSet(obj, POSES);
    BarbarEnter(obj);
}

/* the idle script, then the parts placed (loc_3A65C, loc_3A7DE) */
static void barbar_idle_frame(uint16_t obj)
{
    cpu_charge_insn(8 + 4 + 18);
    BarbarScript(obj, SCRIPT_IDLE);
    cpu_charge_insn(10);
    BarbarPlace(obj);
}

/* the walking left script (loc_3A830), the step's sound, the foot down (the part at $CF80 on
 * entries 8 and $C, else $CFE0) at y $C8 and the hold-on object, the parts placed */
static void barbar_left_frame(uint16_t obj)
{
    cpu_charge_insn(8 + 4 + 18);
    BarbarScript(obj, SCRIPT_LEFT);
    cpu_charge_insn(18);
    BarbarStepSound(obj);
    uint16_t a0 = 0xCF80;
    uint32_t c = 8 + 16;
    if (rd16(O(obj, 0x58)) == 8) c += 10;
    else if (c += 8 + 16, rd16(O(obj, 0x58)) == 0xC) c += 10;
    else { a0 = 0xCFE0; c += 8 + 8; }
    wr16(O(a0, 0x14), 0xC8);
    wr16(O(obj, 0x48), a0);
    wr16(O(obj, 0x4A), a0);
    cpu_charge_insn(c + 16 + 12 + 12 + 10);
    BarbarPlace(obj);
}

/* $03A604. State 4, when the script has ended (+$17E), the script restarted with 3 to go,
 * once the boss is left of x $5C0 in the stage, state 6 (the hold-on at $CFE0, +$9D4 $C8,
 * the script from its start, 7 to go) at once, else the walking left frame. */
void BarbarEnter(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x17E)) >= 0) { cpu_charge_insn(12 + 10); barbar_left_frame(obj); return; }
    wr16(O(obj, 0x17E), 3);
    if ((int16_t)(rd16(O(obj, 0xBC)) - 0x5C0) >= 0) { cpu_charge_insn(12 + 12 + 16 + 16 + 10); barbar_left_frame(obj); return; }
    cpu_charge_insn(12 + 12 + 16 + 16 + 12 + 16 + 12 + 16 + 16 + 16 + 16 + 16);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xCFE0);
    wr16(O(obj, 0x9D4), 0xC8);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x17E), 7);
    BarbarRoar(obj);
}

/* $03A640. State 6, once the script has run its count, state 8, message 6, music $8A, the
 * idle frame. */
void BarbarRoar(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x17E)) < 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        cpu_charge_insn(12 + 8 + 16 + 4 + 20);
        MessageStart(6);
        cpu_charge_insn(8 + 20);
        PlayMusic(0x8A);
    } else {
        cpu_charge_insn(12 + 10);
    }
    barbar_idle_frame(obj);
}

static void barbar_idle_start(uint16_t obj);
static void barbar_idle_begin(uint16_t obj);

/* $03A66A. State 8, dust, while the message's timer runs, the idle frame, then the flash
 * flags cleared, the camera's least x $A0 less, and state $E at once (the script where it
 * is). */
void BarbarWaitMessage(uint16_t obj)
{
    cpu_charge_insn(18);
    BarbarDust(obj);
    if (rd16(v_stageTimer)) { cpu_charge_insn(12 + 10); barbar_idle_frame(obj); return; }
    wr8(v_flashFlags, 0);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0xA0));
    cpu_charge_insn(12 + 8 + 16 + 20 + 10);
    barbar_idle_begin(obj);
}

/* loc_3A682, the death's start, state $A, the hold-on objects, the script from its start,
 * +$11C $11F frames, DEATH_WAIT $48, then state $A's frame (never ran) */
static void barbar_die_start(uint16_t obj)
{
    cpu_charge_insn(16 + 12 + 16 + 16 + 16 + 16 + 16 + 16);
    wr16(O(obj, 4), 0xA);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xCFE0);
    wr16(O(obj, 0x9D4), 0xC8);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x11C), 0x11F);
    wr16(DEATH_WAIT, 0x48);
    BarbarDying(obj);
}

/* $03A6AE. State $A (never ran, from the listing), +$11C down, at -1 state $C with $30 to
 * go, the blast, the dying script, the parts placed, under $38 to go the 29 objects of the
 * boss flicker, hidden (+2 bit 7) on even frames, shown on odd ones with plane B's camera x
 * -$150. */
void BarbarDying(uint16_t obj)
{
    wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
    if ((int16_t)rd16(O(obj, 0x11C)) < 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x11C), 0x30);
    }
    BarbarBlast(obj);
    BarbarScript(obj, SCRIPT_DYING);
    BarbarPlace(obj);
    if ((int16_t)(rd16(O(obj, 0x11C)) - 0x38) >= 0) return;
    uint16_t a0 = obj;
    if (bit8(v_gameFrames + 1, 0)) {
        wr16(v_camBX, 0xFEB0);
        for (int i = 0; i < 29; i++, a0 = O(a0, 0x60)) clr8(O(a0, 2), 7);
        return;
    }
    for (int i = 0; i < 29; i++, a0 = O(a0, 0x60)) set8(O(a0, 2), 7);
}

/* $03A6F6. State $C (never ran, from the listing), +$11C down, at -1 every object but type
 * $12C cleared, else the parts placed. */
void BarbarDead(uint16_t obj)
{
    wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
    if ((int16_t)rd16(O(obj, 0x11C)) < 0) {
        ClearObjectsBut(0, 0x12C);
        return;
    }
    BarbarPlace(obj);
}

/* loc_3A726, the rest's start, the script from its start, state $18, the hold-on objects,
 * nothing to go, then its frame */
static void barbar_rest_start(uint16_t obj)
{
    cpu_charge_insn(16 + 16 + 16 + 12 + 16 + 16 + 16);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 4), 0x18);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xCFE0);
    wr16(O(obj, 0x9D4), 0xC8);
    wr16(O(obj, 0x17E), 0);
    BarbarRest(obj);
}

/* $03A74A. State $18, at each end of the script, once v_bossCounter has reached $1E0, state
 * $E at once, else the counter 2 up, dust, the idle frame. */
void BarbarRest(uint16_t obj)
{
    uint32_t c = 12;
    if ((int16_t)rd16(O(obj, 0x17E)) < 0) {
        wr16(O(obj, 0x17E), 0);
        c += 8 + 16 + 16;
        if ((int16_t)(rd16(v_bossCounter) - 0x1E0) >= 0) { cpu_charge_insn(c + 10); barbar_idle_start(obj); return; }
        c += 12;
    } else {
        c += 10;
    }
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 2));
    cpu_charge_insn(c + 20 + 18);
    BarbarDust(obj);
    barbar_idle_frame(obj);
}

/* loc_3A780, state $E's start (loc_3A776 first restarts the script), the hold-on objects,
 * one script to go, then its frame */
static void barbar_idle_begin(uint16_t obj)
{
    cpu_charge_insn(16 + 12 + 16 + 16 + 16);
    wr16(O(obj, 4), 0xE);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xCFE0);
    wr16(O(obj, 0x9D4), 0xC8);
    wr16(O(obj, 0x17E), 1);
    BarbarIdle(obj);
}

static void barbar_idle_start(uint16_t obj)
{
    cpu_charge_insn(16 + 16);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    barbar_idle_begin(obj);
}

static void barbar_left_start(uint16_t obj);
static void barbar_right_start(uint16_t obj);
static void barbar_bite_start(uint16_t obj);
static void barbar_spawn_start(uint16_t obj);

/* $03A79C. State $E, while the script runs, the idle frame, at its end the next move from
 * the player's distance and v_random, under $70 away, a bite on bits 12-13 else a spawn,
 * under $100, a spawn on bits 12-14 clear, else (and otherwise) a walk toward the player. */
void BarbarIdle(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x17E)) >= 0) { cpu_charge_insn(12 + 10); barbar_idle_frame(obj); return; }
    uint16_t d7 = rd16(v_random);
    uint16_t d0 = (uint16_t)(rd16(PLAYER_X) - rd16(O(obj, 0x10)));
    uint16_t d1 = d0;
    uint32_t c = 12 + 8 + 12 + 12 + 12 + 4;
    if ((int16_t)d1 < 0) { d1 = (uint16_t)-d1; c += 8 + 4; }
    else c += 10;
    c += 8;
    if ((int16_t)(d1 - 0x70) < 0) {
        c += 8 + 8;
        if (d7 & 0x3000) { cpu_charge_insn(c + 10); barbar_bite_start(obj); }
        else { cpu_charge_insn(c + 12 + 10); barbar_spawn_start(obj); }
        return;
    }
    c += 10 + 8;
    if ((int16_t)(d1 - 0x100) < 0) {
        c += 8 + 8;
        if (!(d7 & 0x7000)) { cpu_charge_insn(c + 10); barbar_spawn_start(obj); return; }
        c += 12;
    } else {
        c += 10;
    }
    c += 4;
    if ((int16_t)d0 >= 0) { cpu_charge_insn(c + 10); barbar_right_start(obj); }
    else { cpu_charge_insn(c + 12 + 10); barbar_left_start(obj); }
}

/* loc_3A7EC, state $10, the script from its start, one to go, then its frame */
static void barbar_left_start(uint16_t obj)
{
    cpu_charge_insn(16 + 16 + 16 + 16 + 16);
    wr16(O(obj, 4), 0x10);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 6), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x17E), 1);
    BarbarWalkLeft(obj);
}

/* $03A806. State $10, a grabber maybe, at the script's end, with the stamina gone the rest at
 * once, with the player no further than $60 to the left the idle state at once, else three
 * more, the walking left frame. */
void BarbarWalkLeft(uint16_t obj)
{
    cpu_charge_insn(18);
    BarbarSpawnGrabber(obj);
    if ((int16_t)rd16(O(obj, 0x17E)) < 0) {
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0));
        if ((int16_t)rd16(v_bossCounter) < 0) { cpu_charge_insn(12 + 8 + 20 + 10); barbar_rest_start(obj); return; }
        uint16_t d0 = (uint16_t)(rd16(PLAYER_X) + 0x60);
        if ((int16_t)(d0 - rd16(O(obj, 0x10))) >= 0) { cpu_charge_insn(12 + 8 + 20 + 12 + 12 + 8 + 12 + 10); barbar_idle_start(obj); return; }
        wr16(O(obj, 0x17E), 3);
        cpu_charge_insn(12 + 8 + 20 + 12 + 12 + 8 + 12 + 12 + 16);
    } else {
        cpu_charge_insn(12 + 10);
    }
    barbar_left_frame(obj);
}

/* loc_3A868, state $12, the script from its start, one to go, then its frame */
static void barbar_right_start(uint16_t obj)
{
    cpu_charge_insn(16 + 16 + 16 + 16 + 16);
    wr16(O(obj, 4), 0x12);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 6), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 0x17E), 1);
    BarbarWalkRight(obj);
}

/* $03A882. State $12, as the walk left, to the right (the foot at $D040 on entries 4 and
 * $10, else $D0A0). */
void BarbarWalkRight(uint16_t obj)
{
    cpu_charge_insn(18);
    BarbarSpawnGrabber(obj);
    if ((int16_t)rd16(O(obj, 0x17E)) < 0) {
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0));
        if ((int16_t)rd16(v_bossCounter) < 0) { cpu_charge_insn(12 + 8 + 20 + 10); barbar_rest_start(obj); return; }
        uint16_t d0 = (uint16_t)(rd16(PLAYER_X) - 0x60);
        if ((int16_t)(d0 - rd16(O(obj, 0x10))) < 0) { cpu_charge_insn(12 + 8 + 20 + 12 + 12 + 8 + 12 + 10); barbar_idle_start(obj); return; }
        wr16(O(obj, 0x17E), 3);
        cpu_charge_insn(12 + 8 + 20 + 12 + 12 + 8 + 12 + 12 + 16);
    } else {
        cpu_charge_insn(12 + 10);
    }
    cpu_charge_insn(8 + 4 + 18);
    BarbarScript(obj, SCRIPT_RIGHT);
    cpu_charge_insn(18);
    BarbarStepSound(obj);
    uint16_t a0 = 0xD040;
    uint32_t c = 8 + 16;
    if (rd16(O(obj, 0x58)) == 4) c += 10;
    else if (c += 8 + 16, rd16(O(obj, 0x58)) == 0x10) c += 10;
    else { a0 = 0xD0A0; c += 8 + 8; }
    wr16(O(a0, 0x14), 0xC8);
    wr16(O(obj, 0x48), a0);
    wr16(O(obj, 0x4A), a0);
    cpu_charge_insn(c + 16 + 12 + 12 + 10);
    BarbarPlace(obj);
}

/* loc_3A8E4, state $14, the script from its start, the hold-on objects, +$11E clear, then
 * its frame */
static void barbar_bite_start(uint16_t obj)
{
    cpu_charge_insn(16 + 16 + 16 + 12 + 16 + 16 + 16);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 4), 0x14);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xCFE0);
    wr16(O(obj, 0x9D4), 0xC8);
    wr16(O(obj, 0x11E), 0);
    BarbarBite(obj);
}

static void barbar_place(uint16_t obj, int timed);

/* $03A908. State $14, a grabber maybe, at the script's end the rest (stamina gone) or the idle
 * state at once. On entry $C, once, $52 of stamina spent, sound $B2. The teeth's attribute
 * (+$1A6, +$3E6) $FF on entries $C to $12, else $86, the jaws (+$1DC, +$1DE) 4 wider up to
 * $60 before entry $C, 4 narrower down to $10 from it, the biting script, the parts placed. */
void BarbarBite(uint16_t obj)
{
    cpu_charge_insn(18);
    BarbarSpawnGrabber(obj);
    uint16_t d0 = rd16(O(obj, 0x58));
    if ((int16_t)d0 < 0) {
        if ((int16_t)rd16(v_bossCounter) < 0) {
            cpu_charge_insn(12 + 8 + 12 + 10);
            barbar_rest_start(obj);
        } else {
            cpu_charge_insn(12 + 8 + 12 + 12 + 10);
            barbar_idle_start(obj);
        }
        return;
    }
    uint32_t c = 12 + 10 + 12;
    if (!rd16(O(obj, 0x11E)) && d0 == 0xC) {
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x52));
        wr16(O(obj, 0x11E), (uint16_t)(rd16(O(obj, 0x11E)) + 1));
        cpu_charge_insn(c + 8 + 8 + 8 + 20 + 16 + 8 + 20);
        QueueSoundUnless2(0xB2);
        d0 = rd16(O(obj, 0x58));
        c = 12;
    } else {
        c += rd16(O(obj, 0x11E)) ? 10 : 8 + 8 + 10;
    }
    uint16_t d1 = 0x86;
    c += 8 + 8;
    if ((int16_t)(d0 - 0xC) < 0) c += 10;
    else if ((int16_t)(d0 - 0x14) >= 0) c += 8 + 8 + 10;
    else { c += 8 + 8 + 8 + 8; d1 = 0xFF; }
    wr16(O(obj, 0x1A6), d1);
    wr16(O(obj, 0x3E6), d1);
    d1 = rd16(O(obj, 0x1DC));
    uint16_t d2 = rd16(O(obj, 0x1DE));
    c += 12 + 12 + 12 + 12 + 8;
    if ((int16_t)(d0 - 0xC) >= 0) {
        c += 8 + 8;
        if ((int16_t)(d1 - 0x10) >= 0) {
            d1 = (uint16_t)(d1 - 4);
            d2 = (uint16_t)(d2 - 4);
            c += 8 + 4 + 4 + 10;
        } else {
            c += 10;
        }
    } else {
        c += 10 + 8;
        if ((int16_t)(d1 - 0x60) < 0) {
            d1 = (uint16_t)(d1 + 4);
            d2 = (uint16_t)(d2 + 4);
            c += 8 + 4 + 4;
        } else {
            c += 10;
        }
    }
    d1 &= 0x1FE;
    d2 &= 0x1FE;
    wr16(O(obj, 0x1DC), d1);
    wr16(O(obj, 0x1DE), d2);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    cpu_charge_insn(c + 8 + 8 + 12 + 12 + 8 + 4 + 18);
    BarbarScript(obj, SCRIPT_BITE);
    cpu_charge_insn(10);
    barbar_place(obj, 1);
}

/* loc_3A9A0, state $16, the script from its start, the hold-on objects, 7 to 22 scripts to
 * go by v_random, then its frame */
static void barbar_spawn_start(uint16_t obj)
{
    cpu_charge_insn(16 + 16 + 16 + 12 + 16 + 16 + 12 + 8 + 4 + 12);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 4), 0x16);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), 0xCFE0);
    wr16(O(obj, 0x9D4), 0xC8);
    wr16(O(obj, 0x17E), (uint16_t)((rd16(v_random) & 0x1E) + 7));
    BarbarSpawn(obj);
}

/* $03A9CE. State $16, a point of stamina a frame, the rest at once when it is gone, the idle
 * state at once when the scripts have run, else a spitball maybe, the spawning script, the
 * parts placed. */
void BarbarSpawn(uint16_t obj)
{
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 1));
    if ((int16_t)rd16(v_bossCounter) < 0) { cpu_charge_insn(20 + 10); barbar_rest_start(obj); return; }
    if ((int16_t)rd16(O(obj, 0x17E)) < 0) { cpu_charge_insn(20 + 12 + 12 + 10); barbar_idle_start(obj); return; }
    cpu_charge_insn(20 + 12 + 12 + 12 + 18);
    BarbarSpawnSpitball(obj);
    cpu_charge_insn(8 + 4 + 18);
    BarbarScript(obj, SCRIPT_SPAWN);
    cpu_charge_insn(10);
    BarbarPlace(obj);
}

/* loc_3A9F6, the 28 parts placed (sub_34502), the first 24 from $C680 shifted in groups (6 by
 * (36, 10), 6 by (-36, 10), 3 by (-40, -20), 3 by (-40, -20), 3 by (40, -20), 3 by (40,
 * -20)), the boss and its parts on screen (sub_3483E), plane B's camera, the wobble, `timed`,
 * its instructions charged before each call (BarbarPlace's, the bite's fit has them) */
static void barbar_place(uint16_t obj, int timed)
{
    if (timed) cpu_charge_insn(4 + 20);
    MetaPlace(obj, 27);
    /* movea.w and the moveq's 20, two groups of 6 (16 + 16 + 8 a part, the dbf's), 4 for the
     * second's moveq, 16 for the next moveq's, four groups of 3 (4 for each moveq after the
     * first), movea.w, moveq, jsr 28 */
    if (timed) cpu_charge_insn(8 + 12 + 2 * (4 + 6 * 40 + 5 * 10 + 14) - 4 + 16 + 4 * (3 * 40 + 2 * 10 + 14) + 3 * 4 + 4 + 4 + 20);
    uint16_t a0 = 0xC680;
    for (int i = 0; i < 6; i++, a0 = O(a0, 0x60)) {
        wr16(O(a0, 0x40), (uint16_t)(rd16(O(a0, 0x40)) + 36));
        wr16(O(a0, 0x44), (uint16_t)(rd16(O(a0, 0x44)) + 10));
    }
    for (int i = 0; i < 6; i++, a0 = O(a0, 0x60)) {
        wr16(O(a0, 0x40), (uint16_t)(rd16(O(a0, 0x40)) - 36));
        wr16(O(a0, 0x44), (uint16_t)(rd16(O(a0, 0x44)) + 10));
    }
    for (int i = 0; i < 3; i++, a0 = O(a0, 0x60)) {
        wr16(O(a0, 0x40), (uint16_t)(rd16(O(a0, 0x40)) - 40));
        wr16(O(a0, 0x44), (uint16_t)(rd16(O(a0, 0x44)) - 20));
    }
    for (int i = 0; i < 3; i++, a0 = O(a0, 0x60)) {
        wr16(O(a0, 0x40), (uint16_t)(rd16(O(a0, 0x40)) - 40));
        wr16(O(a0, 0x44), (uint16_t)(rd16(O(a0, 0x44)) - 20));
    }
    for (int i = 0; i < 3; i++, a0 = O(a0, 0x60)) {
        wr16(O(a0, 0x40), (uint16_t)(rd16(O(a0, 0x40)) + 40));
        wr16(O(a0, 0x44), (uint16_t)(rd16(O(a0, 0x44)) - 20));
    }
    for (int i = 0; i < 3; i++, a0 = O(a0, 0x60)) {
        wr16(O(a0, 0x40), (uint16_t)(rd16(O(a0, 0x40)) + 40));
        wr16(O(a0, 0x44), (uint16_t)(rd16(O(a0, 0x44)) - 20));
    }
    reg_d2 = 20;   /* moveq #20,d2 (the shift) */
    MetaScreen(obj, obj, 28);
    if (timed) cpu_charge_insn(18);
    BarbarCamera(obj);
    BarbarWobble(obj);
}

/* $03A9F2. The jaws, then the parts placed and the rest (loc_3A9F6). */
void BarbarPlace(uint16_t obj)
{
    cpu_charge_insn(18);
    BarbarJaws(obj);
    barbar_place(obj, 1);
}

/* $03AA86. The angle words at $9804 and $980A, $24EA and $240E, their high bytes less a
 * byte of WOBBLE by v_gameFrames (the second 8 frames on), their low bytes plus and less the
 * byte halved. */
void BarbarWobble(uint16_t obj)
{
    (void)obj;
    uint16_t d7 = rd16(v_gameFrames) & 0xF;
    uint8_t d0 = rom8(WOBBLE + d7);
    d7 = (uint16_t)(d7 + 8) & 0xF;
    uint8_t d1 = rom8(WOBBLE + d7);
    wr16(v_scratch, 0x24EA);
    wr16(v_scratch + 2, 0x240E);
    wr8(v_scratch, (uint8_t)(rd8(v_scratch) - d0));
    wr8(v_scratch + 2, (uint8_t)(rd8(v_scratch + 2) - d1));
    d0 = (uint8_t)((int8_t)d0 >> 1);
    d1 = (uint8_t)((int8_t)d1 >> 1);
    wr8(v_scratch + 1, (uint8_t)(rd8(v_scratch + 1) + d0));
    wr8(v_scratch + 3, (uint8_t)(rd8(v_scratch + 3) - d1));
    wr16(0x9804, rd16(v_scratch));
    wr16(0x980A, rd16(v_scratch + 2));
}

/* $03AAF2. Bit 11 of +2 (byte +$E's bit 3) off the first four parts, on the parts 10 to 13. */
void BarbarLayers(uint16_t obj)
{
    clr8(O(obj, 0x6E), 3);
    clr8(O(obj, 0xCE), 3);
    clr8(O(obj, 0x12E), 3);
    clr8(O(obj, 0x18E), 3);
    set8(O(obj, 0x2AE), 3);
    set8(O(obj, 0x30E), 3);
    set8(O(obj, 0x36E), 3);
    set8(O(obj, 0x3CE), 3);
}

/* $03AB16. Both jaws' angles. */
void BarbarJaws(uint16_t obj)
{
    (void)obj;
    BarbarJaw(JAW_L);
    BarbarJaw(JAW_R);
}

/* $03AB20. The angle at `at` 8 down to 8 while bit 2 of v_gameFrames is clear, 8 up to $20
 * while it is set, kept a multiple of 4 in the circle. */
void BarbarJaw(uint16_t at)
{
    if (!bit8(v_gameFrames + 1, 2)) {
        wr16(at, (uint16_t)(rd16(at) - 8));
        if ((int16_t)(rd16(at) - 8) < 0) wr16(at, 8);
        wr16(at, rd16(at) & 0x1FC);
        return;
    }
    wr16(at, (uint16_t)(rd16(at) + 8));
    if ((int16_t)(rd16(at) - 0x20) < 0) {
        wr16(at, rd16(at) & 0x1FC);
        return;
    }
    wr16(at, 0x20);
    wr16(at, rd16(at) & 0x1FC);
}

/* $03AB4C. Sound $AF on a frame the script moved on (+$29C), unless the boss is off (+7
 * bit 0). */
void BarbarStepSound(uint16_t obj)
{
    if (!rd16(O(obj, 0x29C))) return;
    if (bit8(O(obj, 7), 0)) return;
    QueueSoundUnless2(0xAF);
}

/* $03AB64. Plane B's camera, x $BC less the boss's x, y its y plus $50, clamped. */
void BarbarCamera(uint16_t obj)
{
    /* charged by instruction (the fit was 210, CameraBClamp's time with it) */
    wr16(v_camBX, (uint16_t)(0xBC - rd16(O(obj, 0x10))));
    wr16(v_camBY, (uint16_t)(rd16(O(obj, 0x14)) + 0x50));
    cpu_charge_insn(8 + 12 + 12 + 12 + 8 + 12 + 12);
    CameraBClamp();
}

/* $03AB82. Never ran (from the listing), both planes shaken by 6, a debris effect
 * (sub_2A390, sub_2A688) with +$1C 1 and +$1E random, at a random spot within $40 across and
 * $1D up of the boss, its x speed four times a random word. */
void BarbarBlast(uint16_t obj)
{
    wr16(v_shakeLevelA, 6);
    wr16(v_shakeLevelB, 6);
    uint32_t slot, list;
    if (!SpawnDebrisTimed(&slot, &list)) return;
    SpawnEffectA4((uint16_t)slot, list);
    uint16_t a0 = (uint16_t)slot;
    wr8(O(a0, 0x20), 0);
    wr16(O(a0, 0x1C), 1);
    wr16(O(a0, 0x1E), rd16(v_random + 2));
    uint16_t d0 = (uint16_t)((rd8(v_random) & 0x7F) - 0x40 + rd16(O(obj, 0x10)));
    uint16_t d1 = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x1D + rd16(O(obj, 0x14)));
    wr16(O(a0, 0x10), d0);
    wr16(O(a0, 0x14), d1);
    wr32(O(a0, 0x18), (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
}

/* an angle from a byte of ANGLES, twice it, in the circle */
static uint16_t angle_of(uint16_t at) { return (uint16_t)(rd8(at) << 1) & 0x1FE; }

/* $03ABE4. The pose script at `script` (as ShogunScript's, the poses from POSES, an entry
 * with a high byte of $80 plays the sound of its low byte, never ran), +$29C set as an entry
 * starts, with +$58 and +6 on, +$17E one less, the frames to hold the low byte plus the signed
 * high byte. Then the angles into the parts' +$56, 1 (a), 2 (a+b), 3 (a+2b), 4 (a+3b), 5 and 6
 * (that plus and less the jaw +$1DC, the first not masked), 7 (c), 8 (c+d), 9 (c+2d), 10
 * (c+3d), 11 and 12 (with the jaw +$1DE, as before), 13-14 (e), 15 and 24 (e+f), 16-17 (g),
 * 18 and 25 (g+h), 19-20 (i), 21 and 26 (i+j), 22-23 (k), 24 and 28 (k+l). */
void BarbarScript(uint16_t obj, uint32_t script)
{
    wr16(O(obj, 0x29C), 0);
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
            wr16(O(obj, 6), 0);
            c += 8 + 16 + 16 + 10;
            continue;
        }
        wr16(v_scratch, d3);
        d3 &= 0xFF;
        uint32_t pose = POSES + (uint32_t)(int32_t)(int16_t)rom16(script + d0 + 2);
        cpu_charge_insn(c + 10 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
        BarbarTween(obj, pose, d3);
        wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) + (int8_t)rd8(v_scratch)));
        wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 4));
        wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) + 1));
        wr16(O(obj, 0x29C), (uint16_t)(rd16(O(obj, 0x29C)) + 1));
        wr16(O(obj, 0x17E), (uint16_t)(rd16(O(obj, 0x17E)) - 1));
        c = 12 + 4 + 16 + 16 + 16 + 16 + 16 + 12;
        if ((int16_t)rd16(O(obj, 0xC)) < 0) { cpu_charge_insn(c + 10); goto angles; }
        c += 8;
        break;
    }
step:
    wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
    cpu_charge_insn(c + 16 + 8 + 4 + 20);
    AnglesStep(ANGLES, 11);
angles: {
        uint16_t d0, d1, d2;
        d0 = angle_of(ANGLES);
        wr16(O(obj, 0xB6), d0);
        d1 = (uint16_t)(rd8(ANGLES + 4) << 1);
        d0 = (uint16_t)(d0 + d1) & 0x1FE;
        wr16(O(obj, 0x116), d0);
        d0 = (uint16_t)(d0 + d1) & 0x1FE;
        wr16(O(obj, 0x176), d0);
        d0 = (uint16_t)(d0 + d1) & 0x1FE;
        wr16(O(obj, 0x1D6), d0);
        d2 = rd16(O(obj, 0x1DC));
        d1 = (uint16_t)-d2;
        d2 = (uint16_t)(d2 + d0);
        d1 = (uint16_t)(d1 + d0) & 0x1FE;
        wr16(O(obj, 0x236), d2);
        wr16(O(obj, 0x296), d1);
        d0 = angle_of(ANGLES + 8);
        wr16(O(obj, 0x2F6), d0);
        d1 = (uint16_t)(rd8(ANGLES + 0xC) << 1);
        d0 = (uint16_t)(d0 + d1) & 0x1FE;
        wr16(O(obj, 0x356), d0);
        d0 = (uint16_t)(d0 + d1) & 0x1FE;
        wr16(O(obj, 0x3B6), d0);
        d0 = (uint16_t)(d0 + d1) & 0x1FE;
        wr16(O(obj, 0x416), d0);
        d2 = rd16(O(obj, 0x1DE));
        d1 = (uint16_t)-d2;
        d2 = (uint16_t)(d2 + d0);
        d1 = (uint16_t)(d1 + d0) & 0x1FE;
        wr16(O(obj, 0x476), d2);
        wr16(O(obj, 0x4D6), d1);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
        d1 = angle_of(ANGLES + 0x10);
        wr16(O(obj, 0x536), d1);
        wr16(O(obj, 0x596), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x14) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x5F6), d0);
        wr16(O(obj, 0x9B6), d0);
        d1 = angle_of(ANGLES + 0x18);
        wr16(O(obj, 0x656), d1);
        wr16(O(obj, 0x6B6), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x1C) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x716), d0);
        wr16(O(obj, 0xA16), d0);
        d1 = angle_of(ANGLES + 0x20);
        wr16(O(obj, 0x776), d1);
        wr16(O(obj, 0x7D6), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x24) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x836), d0);
        wr16(O(obj, 0xA76), d0);
        d1 = angle_of(ANGLES + 0x28);
        wr16(O(obj, 0x896), d1);
        wr16(O(obj, 0x8F6), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x2C) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x956), d0);
        wr16(O(obj, 0xAD6), d0);
        /* 8+8 the setup, 172 and 176 the two legs, 4*100 the eight parts, 16 the rts */
        cpu_charge_insn(16 + 172 + 176 + 400 + 16);
    }
}

/* $03AD8E. The pose at `pose` reached in `frames` (sub_348AA, 12 angles, the offsets at
 * POSE_OFFSETS), +$C the frames. */
void BarbarTween(uint16_t obj, uint32_t pose, uint16_t frames)
{
    wr16(O(obj, 0xC), frames);
    AnglesTween(pose, POSE_OFFSETS, ANGLES, frames, 11);
}

/* $03ADA4. The 12 angles set to the pose at `pose` (sub_348CC). */
void BarbarPoseSet(uint16_t obj, uint32_t pose)
{
    (void)obj;
    AnglesSet(pose, ANGLES, 11);
}

/* $03ADB0. Every 64 frames, a grabber (type $120) in a free slot of the 8 from $D700, its
 * words, at the boss's x and a pixel above its y, +$48 $20, +$4A 0, its walking speed +$4C 3
 * a frame either way by v_random's bit 4, its speed half that, falling at 1.5. */
void BarbarSpawnGrabber(uint16_t obj)
{
    if (rd16(v_gameFrames) & 0x3F) return;
    uint16_t a0 = 0xD700, type;
    if (!FreeSlot8(&a0, &type)) return;
    wr16(a0, 0x120);
    wr16(O(a0, 4), 0);
    wr16(O(a0, 2), 0x8D00);
    wr16(O(a0, 0xE), 0xF3B3);
    wr16(O(a0, 8), 0xA00);
    wr16(O(a0, 0xA), 0xF4F4);
    wr8(O(a0, 0x20), 4);
    wr16(O(a0, 0x10), rd16(O(obj, 0x10)));
    wr16(O(a0, 0x14), rd16(O(obj, 0x14)));
    wr16(O(a0, 0x14), (uint16_t)(rd16(O(a0, 0x14)) - 1));
    wr8(O(a0, 0x21), 0x80);
    wr32(O(a0, 0x28), 0xF40CF40Cu);
    wr16(O(a0, 0x48), 0x20);
    wr16(O(a0, 0x4A), 0);
    uint32_t d0 = 0x30000;
    if (bit8(v_random, 4)) d0 = 0u - d0;
    wr32(O(a0, 0x4C), d0);
    wr32(O(a0, 0x18), (uint32_t)((int32_t)d0 >> 1));
    wr32(O(a0, 0x1C), 0x18000);
}

/* ---- the grabbers (type $120) ---- */

/* $03B014. The tile 12 under the grabber (sub_144EA from (0, 12)). */
uint16_t GrabberTileBelow(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word)
{
    *x = 0;
    *y = 12;
    return TileNear(obj, x, y, word);
}

/* loc_3AED6, stopped, no x speed, after $20 to $30 frames (or at once on v_random's bits 0-1
 * clear) off again at the walking speed for 8 to 23 frames */
static void grabber_stop(uint16_t obj)
{
    wr32(O(obj, 0x18), 0);
    if ((int16_t)(rd16(O(obj, 0x48)) - 0xFFD0) >= 0) {
        if ((int16_t)(rd16(O(obj, 0x48)) - 0xFFE0) >= 0) return;
        if (!(rd16(v_random) & 3)) return;
    }
    wr32(O(obj, 0x18), rd32(O(obj, 0x4C)));
    wr16(O(obj, 0x48), (uint16_t)((rd8(v_random + 1) & 0xF) + 8));
}

/* loc_3AF6A, state 3, holding on, no x speed, while the player is held (v_grabFlags bit 1,
 * taken), the hold kept (bit 0), 7 presses to escape, the player at the grabber's x and $14
 * above, else back to state 2 with +$48 0 */
static void grabber_hold(uint16_t obj)
{
    wr16(O(obj, 4), 3);
    wr32(O(obj, 0x18), 0);
    int held = bit8(v_grabFlags, 1);
    clr8(v_grabFlags, 1);
    if (!held) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 1));
        wr16(O(obj, 0x48), 0);
        return;
    }
    wr16(v_grabEscape, 7);
    set8(v_grabFlags, 0);
    wr16(v_grabX, rd16(O(obj, 0x10)));
    wr16(v_grabY, (uint16_t)(rd16(O(obj, 0x14)) + 0xFFEC));
}

/* $03AE36. Type $120. Once the spawn delay has passed and it is hit (+$24), it dies, a spark
 * (sub_2A7BC) thrown up and out, sound $BC, plane A shaken by 2. Else the facing (+$E bit 3)
 * flipped on frames with bit 2 set, +$5E its x in the stage, then by state +4, 0 falling,
 * then walking (+$4A) for +$48 frames and stopping, turning (state 1 at once, the speed
 * halved) past x $600 or short of $4A0, 1 turned, once past 7 of y speed, on a tile under,
 * on the ground (state 2, +$21 $82, +$48 0, aligned up), 2 walking, the player's hold on
 * (+$22 bit 1) grabs (state 3), else stopping after +$48 frames, off the screen (+2 bit 4)
 * outside x $450 to $650, else a tile ahead by its way or no ground under it turns it back
 * (state 1) at half speed, with a hop of 4 at a wall, 3 holding on. */
void Grabber(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0 || (int16_t)rd16(O(obj, 0x24)) < 0) {
        wr32(O(obj, 0x18), 0);
        wr32(O(obj, 0x1C), 0xFFFEE000u);
        if (bit8(O(obj, 0xE), 4)) wr32(O(obj, 0x1C), 0u - rd32(O(obj, 0x1C)));
        QueueSoundUnless2(0xBC);
        wr16(v_shakeLevelA, 2);
        wr32(O(obj, 8), 0xE953C);
        Spark160Self(obj);
        return;
    }
    clr8(O(obj, 0xE), 3);
    if (!bit8(v_gameFrames + 1, 2)) set8(O(obj, 0xE), 3);
    wr16(O(obj, 0x5E), (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10))));
    uint16_t d0 = rd16(O(obj, 4));
    if (d0 == 0) {
        if (!rd16(O(obj, 0x4A))) {
            wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x3000);
            if ((int32_t)rd32(O(obj, 0x1C)) >= 0) return;
            if ((int16_t)(rd16(O(obj, 0x14)) - 0xB8) >= 0) return;
            wr16(O(obj, 0x14), 0xB8);
            wr32(O(obj, 0x1C), 0);
            wr32(O(obj, 0x18), rd32(O(obj, 0x4C)));
            wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
            return;
        }
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
        if ((int16_t)rd16(O(obj, 0x48)) < 0) { grabber_stop(obj); return; }
        if ((int16_t)(rd16(O(obj, 0x5E)) - 0x600) < 0 && (int16_t)(rd16(O(obj, 0x5E)) - 0x4A0) >= 0) return;
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 1));
        wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x4C)) >> 1));
        wr32(O(obj, 0x4C), 0u - rd32(O(obj, 0x4C)));
        clr8(O(obj, 0xE), 4);
        return;
    }
    if (d0 == 1) {
        if ((int16_t)(rd16(O(obj, 0x1C)) - 7) < 0) {
            wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3000);
            if ((int32_t)rd32(O(obj, 0x1C)) < 0) return;
        }
        uint16_t x, y, word;
        if (!GrabberTileBelow(obj, &x, &y, &word)) return;
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 1));
        wr8(O(obj, 0x21), 0x82);
        wr16(O(obj, 0x48), 0);
        AlignUp(obj, y);
        return;
    }
    if (d0 == 3) { grabber_hold(obj); return; }
    int grab = bit8(O(obj, 0x22), 1);
    clr8(O(obj, 0x22), 1);
    if (grab) {
        set8(v_grabFlags, 1);
        grabber_hold(obj);
        return;
    }
    wr8(O(obj, 0x21), 0x82);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) { grabber_stop(obj); return; }
    if ((int16_t)(rd16(O(obj, 0x5E)) - 0x650) < 0 && (int16_t)(rd16(O(obj, 0x5E)) - 0x450) >= 0) {
        uint16_t x, y, word;
        if (GrabberTileBelow(obj, &x, &y, &word)) {
            x = (int16_t)rd16(O(obj, 0x18)) >= 0 ? 8 : (uint16_t)-8;
            y = 0;
            if (!TileNear(obj, &x, &y, &word)) return;
            wr8(O(obj, 0x21), 0x80);
            wr32(O(obj, 0x1C), 0xFFFC0000u);
        }
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 1));
        wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
        return;
    }
    set8(O(obj, 2), 4);
}

/* loc_3B03E, the slot at a random spot, within $10 of the boss's x either way, 8 to $17
 * below its y */
static void dust_place(uint16_t obj, uint16_t a0)
{
    uint16_t d0 = (uint16_t)((rd8(v_random) & 0x1F) - 0x10 + rd16(O(obj, 0x10)));
    wr16(O(a0, 0x10), d0);
    d0 = (uint16_t)((rd8(v_random + 1) & 0xF) + 8 + rd16(O(obj, 0x14)));
    wr16(O(a0, 0x14), d0);
}

/* $03B01E. The effect at DUST_EFFECT (sub_2A616) in a free slot of the 28 from $CF80, the
 * attribute $8100, +$20 $20, under the boss. */
void BarbarDust(uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    SpawnEffect(a0, DUST_EFFECT);
    wr16(O(a0, 2), 0x8100);
    wr8(O(a0, 0x20), 0x20);
    dust_place(obj, a0);
}

/* $03B068. Every 16 frames, a spitball (type $11C) in a free slot of the 28 from $CF80, its
 * words, +$48 $F, +$4A 2 bounces, its x speed a random word, under the boss. */
void BarbarSpawnSpitball(uint16_t obj)
{
    if (rd16(v_gameFrames) & 0xF) return;
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    wr16(a0, 0x11C);
    wr16(O(a0, 4), 0);
    wr16(O(a0, 2), 0x8D00);
    wr16(O(a0, 0xE), 0xC3C3);
    wr16(O(a0, 8), 0);
    wr16(O(a0, 0xA), 0xFCFC);
    wr16(O(a0, 0x26), 0xB3);
    wr8(O(a0, 0x20), 4);
    wr16(O(a0, 0x48), 0xF);
    wr16(O(a0, 0x4A), 2);
    wr32(O(a0, 0x18), (uint32_t)(int32_t)(int16_t)rd16(v_random));
    dust_place(obj, a0);
}

/* ---- the spitballs (type $11C) ---- */

/* $03B0C0. Type $11C. Before the spawn delay has passed, off the screen (+2 bit 4, never
 * ran). State 0, every 16 frames the next art (+$E) up to $C5, then state 2 with the x speed
 * eight times. State 2, the art $C3C5, falling up to 7 a frame, on a tile under it a bounce
 * (+$4A) at -3.75 with the art $C3D2, the bounces gone, a quarter of the time a big health
 * (sub_2BD10) in a free slot from $D9A0 down thrown up at it, the x speed 0, the y speed
 * word -2, a big explosion (sub_2A2A2). */
void Spitball(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) {
        set8(O(obj, 2), 4);
        return;
    }
    if (!rd16(O(obj, 4))) {
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
        if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
        wr16(O(obj, 0x48), 0xF);
        wr16(O(obj, 0xE), (uint16_t)(rd16(O(obj, 0xE)) + 1));
        if (rd8(O(obj, 0xF)) != 0xC5) return;
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) << 3);
        return;
    }
    wr16(O(obj, 0xE), 0xC3C5);
    if ((int16_t)(rd16(O(obj, 0x1C)) - 7) < 0) {
        wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x6000);
        if ((int32_t)rd32(O(obj, 0x1C)) < 0) return;
    }
    uint16_t x = 0, y = 0, word;
    if (!TileNear(obj, &x, &y, &word)) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) >= 0) {
        wr32(O(obj, 0x1C), 0xFFFC4000u);
        wr16(O(obj, 0xE), 0xC3D2);
        return;
    }
    if (!(rd16(v_random) & 3)) {
        uint16_t a0, type;
        if (FreeSlot28Down(&a0, &type)) {
            DropHealthBig(a0);
            set8(O(a0, 2), 2);
            wr16(O(a0, 0x10), rd16(O(obj, 0x10)));
            wr16(O(a0, 0x14), rd16(O(obj, 0x14)));
            wr32(O(a0, 0x1C), 0xFFFF6000u);
        }
    }
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, 0x1C), 0xFFFE);
    BigExplosionSelf(obj);
}
