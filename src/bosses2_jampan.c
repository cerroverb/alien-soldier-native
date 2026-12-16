/* Jampan (stage 18's boss, object type $218, $04912E-$04A84D), a body of sixteen segments
 * turned in three dimensions around the head ($C620), its arms and jaw (types $220, $224,
 * $228 in the slots after it), the tail of six pieces ($CE60-$D040) it opens, its remains.
 * The angles of the body are words at $9400, $9404, $9408 (each the high word of a long that
 * the speeds at $940C, $9410, $9414 turn, kept in $1FF), the segments' radius added by $9424,
 * the tilts toward the player at $9426, $9428, $942A, the tail's radius at $942C.
 * Alien Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u              /* words, by the angle from +0, the other axis from -$80 */
#define HEAD 0xC620u                /* the head, the boss's own slot */
#define ARM1 0xC680u                /* the arms ($224, $220, $224, $220) and the jaw ($228) */
#define ARM2 0xC6E0u
#define ARM3 0xC740u
#define ARM4 0xC7A0u
#define JAW 0xC800u
#define SEGMENTS 0xC860u            /* the body's 16 segments */
#define TAIL 0xCE60u                /* the tail's 6 pieces, the last at $D040 */
#define TAIL_END 0xD040u
#define REMAINS 0xD0A0u             /* type $23C */
#define ANGLE_X 0x9400u             /* words (the high words of longs) */
#define ANGLE_Y 0x9404u
#define ANGLE_Z 0x9408u
#define SPIN_X 0x940Cu              /* longs, added to the angles */
#define SPIN_Y 0x9410u
#define SPIN_Z 0x9414u
#define RADIUS 0x9424u              /* added to each segment's radius */
#define TILT_X 0x9426u              /* words added to the angles */
#define TILT_Y 0x9428u
#define TILT_Z 0x942Au
#define TAIL_RADIUS 0x942Cu
#define END_TIMER 0x942Eu
#define SHAKE_A 0xA010u             /* words, the planes' shake */
#define SHAKE_B 0xA014u
#define PLAYER_X 0xA410u
#define PLAYER_Y 0xA414u

#define STATES 0x0491D6u            /* by +4, words, each an offset from itself */
#define FLASH_LIST 0x003DF4u        /* FlashColoursDefault's list, a count - 1, then addresses */

uint32_t jampan_a2;                 /* a2 as JampanStep leaves it for the state's routine */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }

/* a word of the sine table, signed, by a byte offset (negative from -$80) */
static int16_t sine(uint32_t table, int16_t at) { return (int16_t)rom16(table + (uint32_t)(int32_t)at); }

/* $04912E. The type's routine, the step, then plane B where the head is. */
void Jampan(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.w twice, rts */
    cpu_charge_insn(18);
    JampanStep(obj);
    cpu_charge_insn(18);
    JampanCamera(obj);
    cpu_charge_insn(16);
}

/* $049138. The counter drained by +$4E every 8 frames (not while bit 1 of +$4C is set), the
 * death when the boss's health is gone, the palette's flash, the world x in +$58, the head's
 * bob between -1 and 1 while bit 2 of +$4C is set, then the state's routine. */
void JampanStep(uint16_t obj)
{
    /* charged by instruction (the 68000's times), tst.w, beq.w, btst, bne.s, move.w, andi.w,
     * bne.s, move.w, beq.s, sub.w, the three checks and the death, jsr, move.w, add.w, move.w,
     * btst, beq.s, tst.l, beq.s, the bob's moves, bpl.s, neg.l, cmpi.l, bne.s and neg.l, then the
     * jump (44) */
    uint32_t c = 12;
    if (w(obj, 4)) {
        c += 12 + 16;
        if (bit8((uint16_t)(obj + 0x4C), 1)) c += 10;
        else {
            c += 8 + 12 + 8;
            if (rd16(v_gameFrames) & 7) c += 10;
            else {
                uint16_t d = w(obj, 0x4E);
                c += 8 + 12;
                if (d) { addw(v_bossCounter, (int16_t)-d); c += 8 + 16; }
                else c += 10;
            }
        }
        c += 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else {
            c += 8 + 16;
            if (bit8(v_flashFlags, 1)) c += 10;
            else {
                c += 8 + 12;
                if (rd16(v_bossHealth)) c += 10;
                else {
                    wr8(v_flashFlags, 2);
                    set8((uint16_t)(obj + 0x4C), 0);
                    wr32(v_scriptEndSpeed, 0);
                    setw(obj, 4, 0x52);
                    set8(v_timerStop, 0);
                    c += 8 + 16 + 20 + 20 + 16 + 20;
                }
            }
        }
        cpu_charge_insn(c + 20);
        /* FlashColours leaves a2 past its list when it ran, at the list when it did not, state
         * $54 takes that a2 as its sine table */
        int flashing = rd16(v_flashTimer) || bit8(v_flashFlags, 0);
        FlashColoursDefault();
        jampan_a2 = flashing ? FLASH_LIST + 2 + 2 * ((uint32_t)rom16(FLASH_LIST) + 1) : FLASH_LIST;
        setw(obj, 0x58, (uint16_t)(w(obj, 0x10) + rd16(v_camX)));
        c = 36 + 16;
        if (!bit8((uint16_t)(obj + 0x4C), 2)) c += 10;
        else if (!rd32((uint16_t)(obj + 0x54))) c += 8 + 16 + 10;
        else {
            uint32_t y = rd32((uint16_t)(obj + 0x1C)) + rd32((uint16_t)(obj + 0x54));
            wr32((uint16_t)(obj + 0x1C), y);
            c += 8 + 16 + 8 + 16 + 24 + 16;
            if ((int32_t)y < 0) { y = (uint32_t)-y; c += 8 + 6; } else c += 10;
            c += 14;
            if (y == 0x10000) { wr32((uint16_t)(obj + 0x54), (uint32_t)-rd32((uint16_t)(obj + 0x54))); c += 8 + 24; }
            else c += 10;
        }
    } else c += 10;
    cpu_charge_insn(c + 44);
    uint32_t at = STATES + w(obj, 4);
    call_object(at + (uint32_t)(int16_t)rom16(at), obj);
}

/* $049240. State 0, waits for the job list's end, then clears every object but itself. */
void JampanWait(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    next_state(obj);
    ClearObjectsBut(0x218, 0);
}

/* $049258. State 2, the music's sound, the angles cleared, the plane's chunks, the head placed
 * and made hostile, then the parts (JampanParts). */
void JampanInit(uint16_t obj)
{
    QueueSoundUnless2(1);
    next_state(obj);
    setw(obj, 0x48, 0x80);
    for (uint16_t a = 0x9400; a < 0x9424; a += 4) wr32(a, 0);
    for (uint16_t a = 0x9424; a <= 0x942C; a += 2) wr16(a, 0);
    JampanChunks();
    wr8(0xA420, 4);
    setw(obj, 0x10, 0x1E8);
    setw(obj, 0x14, 0xF0);
    wr16(ANGLE_Y, 0x100);
    wr16(ANGLE_Z, 0x100);
    wr8((uint16_t)(obj + 0x20), 0x40);
    setw(obj, 2, 0xD00);
    wr8((uint16_t)(obj + 0x21), 0x10);
    wr8((uint16_t)(obj + 0x23), 0x80);
    wr32((uint16_t)(obj + 0x2C), 0xF010F010);
    wr32((uint16_t)(obj + 0x28), 0xF010F010);
    setw(obj, 0x24, 0x20);
    JampanParts(obj);
}

/* an arm, its type, flags, picture and the segment it hangs from (+$50) */
static void arm(uint16_t a, uint16_t type, uint16_t flags, uint32_t picture, uint16_t segment)
{
    wr16(a, type);
    wr16((uint16_t)(a + 2), flags);
    wr32((uint16_t)(a + 8), picture);
    wr16((uint16_t)(a + 0xE), 0x6B00);
    wr8((uint16_t)(a + 0x20), 4);
    wr16((uint16_t)(a + 0x50), segment);
}

/* $0492F4. The parts after the head, four arms, the jaw, the 16 segments (their types, radii,
 * angles and pictures from the tables at $4945E-$494FE), the tail's 6 pieces, then the body
 * turned. */
void JampanParts(uint16_t obj)
{
    arm(ARM1, 0x224, 0x4D00, 0x0EC25C, 0xC8C0);
    arm(ARM2, 0x220, 0xCD00, 0x0EC244, 0xC8C0);
    arm(ARM3, 0x224, 0x4D00, 0x0EC25C, 0xC920);
    arm(ARM4, 0x220, 0xCD00, 0x0EC244, 0xC920);
    wr16(JAW, 0x228);
    wr16(JAW + 2, 0x100);
    uint16_t a = SEGMENTS;
    for (uint16_t i = 0; i < 16; i++, a += 0x60) {
        wr16((uint16_t)(a + 2), 0xCD00);
        wr16((uint16_t)(a + 0xE), 0x6B00);
        wr16(a, rom16(0x04945E + 2 * i));
        wr16((uint16_t)(a + 0x48), rom16(0x04949E + 2 * i));
        wr16((uint16_t)(a + 0xE), rd16((uint16_t)(a + 0xE)) | rom16(0x04947E + 2 * i));
        wr16((uint16_t)(a + 0x4A), rom16(0x0494BE + 2 * i));
        wr16((uint16_t)(a + 0x4C), rom16(0x0494DE + 2 * i));
        wr32((uint16_t)(a + 8), rom32(0x0494FE + 4 * i));
    }
    for (uint16_t i = 0; i < 6; i++, a += 0x60) {
        wr16(a, 0x10);
        wr16((uint16_t)(a + 2), 0x4D00);
        wr16((uint16_t)(a + 0xE), 0x6B00);
        wr32((uint16_t)(a + 8), 0x0EC238);
    }
    JampanTurn(obj);
}

/* $049440. Plane chunks (the list at $4944E). */
void JampanChunks(void)
{
    DrawChunks(0x04944E);
}

/* $04953E. State 4, +$48 frames, then the first arms shown and the body spun. */
void JampanState04(uint16_t obj)
{
    JampanTurn(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    JampanTurn(obj);
    wr16(ARM2 + 0x52, 1);
    wr16(ARM4 + 0x52, 1);
    wr16(SPIN_Y, 4);
    wr16(SPIN_Z, 4);
    setw(obj, 0x48, 3);
    next_state(obj);
}

/* $049570. State 6, falling and drifting left to y $110, then a bounce, the planes shaken. */
void JampanState06(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x2000);
    wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) + 0xFFFF0000);
    JampanTurn(obj);
    if (w(obj, 0x14) < 0x110) return;
    setw(obj, 0x14, 0x110);
    wr32((uint16_t)(obj + 0x14), rd32((uint16_t)(obj + 0x14)) & 0xFFFF0000);
    wr32((uint16_t)(obj + 0x1C), (uint32_t)-rd32((uint16_t)(obj + 0x1C)) + 0x2000);
    next_state(obj);
    wr16(SHAKE_A, 4);
    wr16(SHAKE_B, 4);
    QueueSoundUnless2(0xA1);
}

/* $0495C6. State 8, rising and drifting until the speed is spent, +$48 bounces (back to state
 * 6), then the bob starts and the spin stops. */
void JampanState08(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x2000);
    wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) + 0xFFFF0000);
    JampanTurn(obj);
    if (rd32((uint16_t)(obj + 0x1C))) return;
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        addw((uint16_t)(obj + 4), -2);
        return;
    }
    set8((uint16_t)(obj + 0x4C), 2);
    wr32((uint16_t)(obj + 0x1C), 0xFFFF0000);
    wr32((uint16_t)(obj + 0x54), 0x2000);
    wr16(SPIN_Y, 0);
    wr16(SPIN_Z, 0);
    next_state(obj);
}

/* $049610. State $A, the y and z angles back to $100 by 4, then arms 1 and 3 called. */
void JampanState0A(uint16_t obj)
{
    JampanTurn(obj);
    if (rd16(ANGLE_Y) != 0x100) {
        if (rd16(ANGLE_Y) < 0x100) {
            addw(ANGLE_Y, 4);
            addw(ANGLE_Z, 4);
        } else {
            addw(ANGLE_Y, -4);
            addw(ANGLE_Z, -4);
        }
        return;
    }
    wr16(ARM1 + 0x52, 2);
    wr16(ARM3 + 0x52, 2);
    next_state(obj);
}

/* $04964A. State $C, until arm 1 is done, then arms 2 and 4 hidden. */
void JampanState0C(uint16_t obj)
{
    JampanTiltY(obj);
    JampanTurn(obj);
    if (rd16(ARM1 + 0x52)) return;
    wr16(ARM2 + 0x52, 0);
    wr16(ARM4 + 0x52, 0);
    next_state(obj);
}

/* $049666. State $E, the x tilt back to 0, then the arms called, the boss's message and music. */
void JampanState0E(uint16_t obj)
{
    JampanTiltY(obj);
    JampanTurn(obj);
    uint16_t t = rd16(TILT_X);
    if (t) {
        if ((int16_t)t < 0) addw(TILT_X, 1);
        else addw(TILT_X, -1);
        return;
    }
    wr16(ARM1 + 0x52, 2);
    wr16(ARM3 + 0x52, 2);
    next_state(obj);
    MessageStart(3);
    PlayMusic(0x8A);
}

/* $0496AA. State $10, until the stage's timer is out, then the flash cleared, arms 2 and 4
 * shown. */
void JampanState10(uint16_t obj)
{
    JampanTiltY(obj);
    JampanTurn(obj);
    if (rd16(v_stageTimer)) return;
    wr8(v_flashFlags, 0);
    wr16(ARM2 + 0x52, 1);
    wr16(ARM4 + 0x52, 1);
    next_state(obj);
}

/* $0496CE. State $12, until arm 1 is done, then the jaw and the first segment called. */
void JampanState12(uint16_t obj)
{
    JampanTiltY(obj);
    JampanTurn(obj);
    if (rd16(ARM1 + 0x52)) return;
    wr16(JAW + 0x52, 1);
    wr16(SEGMENTS + 0x52, 1);
    next_state(obj);
}

/* $0496EE. State $14, following the player, every 32 frames (64 on the easiest) an attack by
 * the random number, or state $16 when the counter is spent. */
void JampanState14(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.w before each call (and sub_4A116's rts),
     * tst.w, ble.w, move.w, tst.w, bne.s, andi.w, bne.w, bra.s, move.b, andi.b and the attack's
     * beq.s and cmpi.w, its moves, rts */
    cpu_charge_insn(18);
    JampanFollowX(obj);
    cpu_charge_insn(18);
    JampanAimTilt(obj);
    cpu_charge_insn(18);
    JampanTiltY(obj);
    /* (sub_4A116 here, an rts) */
    cpu_charge_insn(18 + 16 + 18);
    JampanTurn(obj);
    if ((int16_t)rd16(v_bossCounter) <= 0) {
        wr16(ARM1 + 0x52, 2);
        wr16(ARM3 + 0x52, 2);
        set8((uint16_t)(obj + 0x4C), 1);
        setw(obj, 4, 0x16);
        cpu_charge_insn(12 + 10 + 16 + 16 + 20 + 16 + 16);
        return;
    }
    uint32_t c = 12 + 12 + 12 + 12;
    uint16_t f = rd16(v_gameFrames);
    int hard = rd16(v_difficulty) != 0;
    c += hard ? 10 + 8 : 8 + 8;
    if (hard ? (f & 0x1F) : (f & 0x3F)) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + (hard ? 0 : 10);
    uint16_t r = rd8(v_random) & 7;
    c += 12 + 8;
    if (r == 0) {
        wr16(SEGMENTS + 0x52, 0);
        wr16(ARM1 + 0x52, 0xFFFF);
        wr16(ARM3 + 0x52, 0xFFFF);
        setw(obj, 0x48, 0x40);
        setw(obj, 0x4E, 8);
        setw(obj, 4, 0x2E);
        c += 10 + 112;
    } else if (r == 1) {
        setw(obj, 0x4E, 2);
        setw(obj, 4, 0x22);
        c += 8 + 8 + 10 + 48;
    } else if (r == 2) {
        setw(obj, 0x4E, 0xA);
        setw(obj, 4, 0x3E);
        c += 8 + 8 + 8 + 8 + 10 + 48;
    } else {
        set8((uint16_t)(obj + 0x4C), 1);
        wr16(ARM1 + 0x52, 2);
        wr16(ARM3 + 0x52, 2);
        c += 8 + 8 + 8 + 8 + 8 + 68;
    }
    cpu_charge_insn(c);
}

/* a tilt one step toward 0, returns whether it was 0 */
static int tilt_toward_zero(uint16_t a)
{
    uint16_t t = rd16(a);
    if (!t) return 1;
    if ((int16_t)t < 0) addw(a, 1);
    else addw(a, -1);
    return 0;
}

/* $0497AA. State $16, the tilts back to 0, then the head drops (state $18). */
void JampanState16(uint16_t obj)
{
    JampanTurn(obj);
    tilt_toward_zero(TILT_X);
    if (!tilt_toward_zero(TILT_Y)) return;
    if (rd16(TILT_X)) return;
    clr8((uint16_t)(obj + 0x4C), 2);
    wr32((uint16_t)(obj + 0x54), 0);
    setw(obj, 0x1C, 1);
    setw(obj, 0x48, 4);
    next_state(obj);
}

/* $0497FE. State $18, falling to y $110, bouncing at half speed +$48 times, the planes shaken. */
void JampanState18(uint16_t obj)
{
    JampanTurn(obj);
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x2000);
    if (w(obj, 0x14) < 0x110) return;
    wr16(SHAKE_A, 4);
    wr16(SHAKE_B, 4);
    QueueSoundUnless2(0xA1);
    setw(obj, 0x14, 0x110);
    wr32((uint16_t)(obj + 0x1C), (uint32_t)-(uint32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 1));
    if (w(obj, 0x1C)) {
        addw((uint16_t)(obj + 0x48), -1);
        if (w(obj, 0x48)) return;
    }
    wr32((uint16_t)(obj + 0x1C), 0);
    setw(obj, 0x48, 0x40);
    wr16(ARM1 + 0x52, 0xFFFE);
    wr16(ARM3 + 0x52, 0xFFFE);
    next_state(obj);
}

/* $049862. State $1A, turning and sliding toward x $13A0, the counter refilled, +$48 frames. */
void JampanState1A(uint16_t obj)
{
    if (w(obj, 0x58) >= 0x13A0) {
        addw(ANGLE_Z, -2);
        wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) - 0x8000);
    } else {
        addw(ANGLE_Z, 2);
        wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) + 0x8000);
    }
    JampanTurn(obj);
    addw(v_bossCounter, 8);
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) next_state(obj);
}

/* $049898. State $1C, the counter refilled until full, then the arms called. */
void JampanState1C(uint16_t obj)
{
    JampanTurn(obj);
    addw(v_bossCounter, 8);
    if (!bit8(v_bossCounterFull, 0)) return;
    setw(obj, 0x48, 0x40);
    wr16(ARM1 + 0x52, 2);
    wr16(ARM3 + 0x52, 2);
    next_state(obj);
}

/* $0498C0. State $1E, turning back toward z angle $100 for +$48 frames. */
void JampanState1E(uint16_t obj)
{
    if (rd16(ANGLE_Z) < 0x100) {
        addw(ANGLE_Z, 2);
        wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) + 0x8000);
    } else {
        addw(ANGLE_Z, -2);
        wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) - 0x8000);
    }
    JampanTurn(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) next_state(obj);
}

/* $0498F2. State $20, rising to y $F0, then the bob again (state $12). */
void JampanState20(uint16_t obj)
{
    JampanFollowX(obj);
    JampanTurn(obj);
    addw((uint16_t)(obj + 0x14), -1);
    if (w(obj, 0x14) > 0xF0) return;
    setw(obj, 0x14, 0xF0);
    set8((uint16_t)(obj + 0x4C), 2);
    wr32((uint16_t)(obj + 0x1C), 0xFFFF0000);
    wr32((uint16_t)(obj + 0x54), 0x2000);
    clr8((uint16_t)(obj + 0x4C), 1);
    setw(obj, 4, 0x12);
}

/* $049930. State $22, arms 2 and 4 and the jaw hidden, 8 frames. */
void JampanState22(uint16_t obj)
{
    JampanTiltY(obj);
    JampanTurn(obj);
    wr16(ARM2 + 0x52, 0);
    wr16(ARM4 + 0x52, 0);
    wr16(JAW + 0x52, 0);
    setw(obj, 0x48, 8);
    next_state(obj);
}

/* $049950. State $24, +$48 frames, then the arm on the player's side called and the slide's
 * direction (+$5A) toward the player. */
void JampanState24(uint16_t obj)
{
    JampanTiltY(obj);
    JampanTurn(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
    clr8((uint16_t)(obj + 0x4C), 1);
    wr16(SEGMENTS + 0x52, 0);
    if ((int16_t)(rd16(PLAYER_X) - w(obj, 0x10)) < 0) {
        wr16(ARM3 + 0x52, 2);
        setw(obj, 0x5A, 0xFFFE);
        return;
    }
    wr16(ARM1 + 0x52, 2);
    setw(obj, 0x5A, 2);
}

/* $049992. State $26, when both arms are done, a shot (type $238) from the first segment. */
void JampanState26(uint16_t obj)
{
    JampanAimTilt(obj);
    JampanTiltY(obj);
    JampanTurn(obj);
    if (rd16(ARM1 + 0x52) || rd16(ARM3 + 0x52)) return;
    wr16(ARM2 + 0x52, 1);
    wr16(ARM4 + 0x52, 1);
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    wr16(SEGMENTS + 2, rd16(SEGMENTS + 2) & 0x7FFF);
    wr16(a0, 0x238);
    wr16((uint16_t)(a0 + 2), 0xCD00);
    wr32((uint16_t)(a0 + 8), 0x0EC238);
    wr16((uint16_t)(a0 + 0xE), 0xEB00);
    wr32((uint16_t)(a0 + 0x10), rd32(SEGMENTS + 0x10));
    wr32((uint16_t)(a0 + 0x14), rd32(SEGMENTS + 0x14));
    wr8((uint16_t)(a0 + 0x20), 4);
    wr16((uint16_t)(a0 + 0x26), 0x80);
    wr16(SEGMENTS + 2, rd16(SEGMENTS + 2) & 0x7FFF);
    next_state(obj);
    setw(obj, 0x48, rd16(v_difficulty) ? 0x10 : 0x40);
}

/* $049A14. State $28, the first segment blinking, the head sliding by +$5A within x $1300-$1440
 * for +$48 frames, then back to state $26, or to $12 when out of range or the counter is spent. */
void JampanState28(uint16_t obj)
{
    wr16(SEGMENTS + 2, rd16(SEGMENTS + 2) ^ 0x8000);
    JampanTiltY(obj);
    JampanTurn(obj);
    uint16_t step = w(obj, 0x5A);
    uint16_t x = (uint16_t)(step + w(obj, 0x58));
    if (x <= 0x1440 && x >= 0x1300) {
        setw(obj, 0x10, (uint16_t)(w(obj, 0x10) + step));
        addw((uint16_t)(obj + 0x48), -1);
        if (w(obj, 0x48)) return;
        wr16(SEGMENTS + 2, rd16(SEGMENTS + 2) | 0x8000);
        wr16(SEGMENTS + 0x52, 1);
        wr16(ARM2 + 0x52, 1);
        wr16(ARM4 + 0x52, 1);
        if ((int16_t)rd16(v_bossCounter) > 0) {
            addw((uint16_t)(obj + 4), -2);
            return;
        }
    }
    wr16(SEGMENTS + 2, rd16(SEGMENTS + 2) | 0x8000);
    set8((uint16_t)(obj + 0x4C), 1);
    setw(obj, 4, 0x12);
}

/* $049A7E. State $2E, following, the y tilt back to 0, then 16 frames. */
void JampanState2E(uint16_t obj)
{
    JampanFollowX(obj);
    JampanAimTilt(obj);
    JampanTurn(obj);
    if (!tilt_toward_zero(TILT_Y)) return;
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $049AAE. State $30, following for +$48 frames, then the tail out. */
void JampanState30(uint16_t obj)
{
    JampanFollowX(obj);
    JampanAimTilt(obj);
    uint32_t table = JampanTurn(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    JampanTailOn();
    JampanTail(table, obj);
    next_state(obj);
}

/* $049ACE. State $32, the tail growing to radius $18. */
void JampanState32(uint16_t obj)
{
    JampanFollowX(obj);
    JampanAimTilt(obj);
    JampanTail(JampanTurn(obj), obj);
    addw(TAIL_RADIUS, 1);
    if (rd16(TAIL_RADIUS) != 0x18) return;
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $049AF6. State $34, 16 frames more, then a sound and the strike. */
void JampanState34(uint16_t obj)
{
    JampanFollowX(obj);
    JampanAimTilt(obj);
    JampanTail(JampanTurn(obj), obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0x14);
    next_state(obj);
    clr8((uint16_t)(obj + 0x4C), 1);
    QueueSoundUnless2(0xD1);
}

/* $049B2A. State $36, the y angle up by 4 for +$48 frames, then the planes shaken. */
void JampanState36(uint16_t obj)
{
    addw(ANGLE_Y, 4);
    JampanFollowX(obj);
    JampanTail(JampanTurn(obj), obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0x14);
    next_state(obj);
    wr16(SHAKE_A, 4);
    wr16(SHAKE_B, 4);
    QueueSoundUnless2(0xA1);
}

/* $049B64. State $38, the y angle back by 4 for +$48 frames, again (state $36) while the player
 * is within $80 and the counter lasts, else the arms called and the tail harmless. */
void JampanState38(uint16_t obj)
{
    addw(ANGLE_Y, -4);
    JampanFollowX(obj);
    JampanTail(JampanTurn(obj), obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    set8((uint16_t)(obj + 0x4C), 1);
    if ((int16_t)rd16(v_bossCounter) > 0) {
        int16_t d = (int16_t)(rd16(PLAYER_X) - w(obj, 0x10));
        if (d < 0) d = (int16_t)-d;
        if ((uint16_t)d < 0x80) {
            setw(obj, 0x48, 0x10);
            addw((uint16_t)(obj + 4), -4);
            return;
        }
    }
    wr16(ARM1 + 0x52, 2);
    wr16(ARM3 + 0x52, 2);
    wr8(TAIL + 0x21, 0);
    next_state(obj);
}

/* $049BBC. State $3A, the tail drawn back, then hidden, arms 2 and 4 hidden. */
void JampanState3A(uint16_t obj)
{
    JampanAimTilt(obj);
    JampanTail(JampanTurn(obj), obj);
    addw(TAIL_RADIUS, -1);
    if (rd16(TAIL_RADIUS)) return;
    wr16(ARM2 + 0x52, 0);
    wr16(ARM4 + 0x52, 0);
    JampanTailOff();
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $049BE6. State $3C, +$48 frames, then arms 2 and 4 shown, state $12. */
void JampanState3C(uint16_t obj)
{
    JampanTurn(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    wr16(ARM2 + 0x52, 1);
    wr16(ARM4 + 0x52, 1);
    setw(obj, 4, 0x12);
}

/* $049C04. State $3E, the tilts back to 0, then the bob stopped, the arms' state 3, the body
 * spun. */
void JampanState3E(uint16_t obj)
{
    JampanTurn(obj);
    tilt_toward_zero(TILT_X);
    if (!tilt_toward_zero(TILT_Y)) return;
    if (rd16(TILT_X)) return;
    clr8((uint16_t)(obj + 0x4C), 2);
    wr32((uint16_t)(obj + 0x1C), 0);
    wr32((uint16_t)(obj + 0x54), 0);
    wr16(SEGMENTS + 0x52, 0);
    wr16(ARM1 + 0x52, 3);
    wr16(ARM3 + 0x52, 3);
    wr16(ANGLE_Z, rd16(ANGLE_Z) & 0x1FC);
    wr16(SPIN_Z, 4);
    wr16(SPIN_Y, 4);
    next_state(obj);
}

/* $049C72. State $40, until the z angle is $180, then the spin stops there and the tail out. */
void JampanState40(uint16_t obj)
{
    uint32_t table = JampanTurn(obj);
    if (rd16(ANGLE_Z) != 0x180) return;
    wr16(SPIN_Z, 0);
    JampanTailOn();
    JampanTail(table, obj);
    next_state(obj);
}

/* $049C90. State $42, the y spin up to 8, the tail growing to radius $18. */
void JampanState42(uint16_t obj)
{
    if (rd32(SPIN_Y) != 0x80000) wr32(SPIN_Y, rd32(SPIN_Y) + 0x4000);
    JampanTail(JampanTurn(obj), obj);
    addw(TAIL_RADIUS, 1);
    if (rd16(TAIL_RADIUS) < 0x18) return;
    wr16(TAIL_RADIUS, 0x18);
    wr16(TAIL + 0x26, 0xA0);
    next_state(obj);
}

/* $049CC8. State $44, $100 frames of the spin, the counter drained. */
void JampanState44(uint16_t obj)
{
    JampanTail(JampanTurn(obj), obj);
    setw(obj, 0x48, 0x100);
    next_state(obj);
    clr8((uint16_t)(obj + 0x4C), 1);
}

/* $049CE2. State $46, following the player (in y too for the first $40 frames) until +$48 or the
 * counter runs out. */
void JampanState46(uint16_t obj)
{
    cpu_charge_insn(16);
    if (w(obj, 0x48) >= 0xC0) {
        cpu_charge_insn(8 + 18);
        JampanFollowY(obj);
    } else {
        cpu_charge_insn(10);
    }
    cpu_charge_insn(18);
    JampanFollowX(obj);
    cpu_charge_insn(18);
    uint32_t turn = JampanTurn(obj);
    cpu_charge_insn(18);
    JampanTail(turn, obj);
    cpu_charge_insn(12);
    if ((int16_t)rd16(v_bossCounter) > 0) {
        addw((uint16_t)(obj + 0x48), -1);
        if (w(obj, 0x48)) {
            cpu_charge_insn(8 + 16 + 10 + 16);
            return;
        }
        cpu_charge_insn(8 + 16 + 8);
    } else {
        cpu_charge_insn(10);
    }
    cpu_charge_insn(20 + 16 + 16);
    set8((uint16_t)(obj + 0x4C), 1);
    next_state(obj);
}

/* $049D12. State $48, back to y $F0, then the bob, the y angle on a multiple of 8. */
void JampanState48(uint16_t obj)
{
    JampanTail(JampanTurn(obj), obj);
    int16_t d = (int16_t)(w(obj, 0x14) - 0xF0);
    if (d) {
        if (d >= 0) addw((uint16_t)(obj + 0x14), -1);
        else addw((uint16_t)(obj + 0x14), 1);
        return;
    }
    set8((uint16_t)(obj + 0x4C), 2);
    wr32((uint16_t)(obj + 0x1C), 0xFFFF0000);
    wr32((uint16_t)(obj + 0x54), 0x2000);
    wr16(ANGLE_Y, rd16(ANGLE_Y) & 0x1F8);
    next_state(obj);
}

/* $049D56. State $4A, until the y angle is $100, then the y spin stops. */
void JampanState4A(uint16_t obj)
{
    JampanTail(JampanTurn(obj), obj);
    if (rd16(ANGLE_Y) != 0x100) return;
    wr16(SPIN_Y, 0);
    next_state(obj);
}

/* $049D70. State $4C, the tail drawn back by 4, then hidden. */
void JampanState4C(uint16_t obj)
{
    JampanTail(JampanTurn(obj), obj);
    uint16_t r = rd16(TAIL_RADIUS);
    wr16(TAIL_RADIUS, (uint16_t)(r - 4));
    if (r > 4) return;
    wr16(TAIL_RADIUS, 0);
    JampanTailOff();
    wr16(ANGLE_Z, rd16(ANGLE_Z) & 0x1F8);
    next_state(obj);
}

/* $049D92. State $4E, the z angle by 8 to $100, then state $12. */
void JampanState4E(uint16_t obj)
{
    JampanTurn(obj);
    addw(ANGLE_Z, 8);
    wr16(ANGLE_Z, rd16(ANGLE_Z) & 0x1F8);
    if (rd16(ANGLE_Z) == 0x100) setw(obj, 4, 0x12);
}

/* $049DB2. State $52, the death, the tail drawn back, the tilts to 0, then the head stopped and
 * harmless, the first segment hidden, a sound. */
void JampanState52(uint16_t obj)
{
    JampanTail(JampanTurn(obj), obj);
    if (rd16(TAIL_RADIUS)) {
        addw(TAIL_RADIUS, -1);
        return;
    }
    tilt_toward_zero(TILT_X);
    if (rd16(TILT_X)) {
        if ((int16_t)rd16(TILT_Y) < 0) addw(TILT_Y, 1);
        else addw(TILT_Y, -1);
        return;
    }
    clr8((uint16_t)(obj + 0x4C), 2);
    wr32((uint16_t)(obj + 0x1C), 0);
    wr32((uint16_t)(obj + 0x54), 0);
    wr32(SPIN_Y, 0);
    wr32(SPIN_Z, 0);
    wr16(SEGMENTS + 2, rd16(SEGMENTS + 2) | 0x8000);
    wr8((uint16_t)(obj + 0x21), 0);
    wr8(v_soundCountdown, 1);
    next_state(obj);
}

/* $049E26. State $54, falling to y $110 in sparks, then the tail hidden, the z angle even. The
 * tail is placed before the body is turned, with the a2 JampanStep left (not the sine table). */
void JampanState54(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x200);
    JampanTail(jampan_a2, obj);
    JampanTurn(obj);
    GustheadDefeatSparks(obj);
    if (w(obj, 0x14) < 0x110) return;
    JampanTailOff();
    wr32((uint16_t)(obj + 0x1C), 0);
    setw(obj, 0x14, 0x110);
    wr16(ANGLE_Z, rd16(ANGLE_Z) & 0x1FE);
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $049E64. State $56, sparks for +$48 frames, then the remains (type $23C) where the head is. */
void JampanState56(uint16_t obj)
{
    JampanTurn(obj);
    GustheadDefeatSparks(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0x40);
    next_state(obj);
    wr16(REMAINS, 0x23C);
    wr16(REMAINS + 2, 0xD00);
    wr32(REMAINS + 0x10, rd32((uint16_t)(obj + 0x10)));
    wr32(REMAINS + 0x14, rd32((uint16_t)(obj + 0x14)));
}

/* $049E9A. State $58, sparks until the remains are above y $60, then they stop. */
void JampanState58(uint16_t obj)
{
    GustheadDefeatSparks(obj);
    if (rd16(REMAINS + 0x14) >= 0x60) return;
    wr32(REMAINS + 0x1C, 0);
    next_state(obj);
}

/* $049ED2. The palette tinted by +$5C (even, up to $E). */
void JampanTint(uint16_t obj)
{
    TintColours(w(obj, 0x5C) & 0xE, 0x3F, 0xE000, v_palette);
}

/* $049EB2. State $5A, the palette tinted up to level $F, then the planes' scroll modes off. */
void JampanState5A(uint16_t obj)
{
    JampanTint(obj);
    addw((uint16_t)(obj + 0x5C), 1);
    if (w(obj, 0x5C) != 0xF) return;
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    wr8(0xF7E7, 0);
    next_state(obj);
}

/* $049EEC. State $5C, every object but the head and the remains cleared, Object150At's object,
 * plane A's scroll mode 4. */
void JampanState5C(uint16_t obj)
{
    JampanTint(obj);
    ClearObjectsBut(0x218, 0x23C);
    Object150At(obj);
    wr8(v_scrollModeA, 4);
    next_state(obj);
}

/* $049F0E. State $5E, the tint back down to 0. */
void JampanState5E(uint16_t obj)
{
    JampanTint(obj);
    addw((uint16_t)(obj + 0x5C), -1);
    if (w(obj, 0x5C) == 0) next_state(obj);
}

/* $049F22. State $60, the head at the remains, which are deleted, $80 frames. */
void JampanState60(uint16_t obj)
{
    setw(obj, 0x10, rd16(REMAINS + 0x10));
    setw(obj, 0x14, rd16(REMAINS + 0x14));
    set8(REMAINS + 2, 4);
    setw(obj, 0x48, 0x80);
    next_state(obj);
}

/* $049F40. State $62, after +$48 frames the colours at $C55E, the body rebuilt and turned, the
 * arms and the jaw shown, the end's timer. */
void JampanState62(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    LoadColoursKeep(0x00C55E);
    JampanParts(obj);
    JampanTurn(obj);
    wr16(RADIUS, 0xFFF8);
    wr16(ANGLE_Y, 0x100);
    wr16(ANGLE_Z, 0x100);
    wr16(ARM2 + 0x52, 1);
    wr16(ARM4 + 0x52, 1);
    wr16(JAW + 0x52, 1);
    next_state(obj);
    JampanEndTimer();
}

/* the speeds of states $64, $66, by the angle to the player */
static void drift(uint16_t obj)
{
    uint32_t d1, a0;
    uint16_t angle = AngleToPlayer(obj, &d1, &a0);
    int32_t x = sine(SINE, (int16_t)angle), y = sine(SINE, (int16_t)(angle - 0x80));
    reg_d2 = (uint32_t)((int32_t)(uint32_t)-x >> 4);
    wr32((uint16_t)(obj + 0x50), reg_d2);
    wr32((uint16_t)(obj + 0x54), (uint32_t)((int32_t)(uint32_t)-y >> 4));
    wr32((uint16_t)(obj + 0x18), (uint32_t)x << 3);
    wr32((uint16_t)(obj + 0x1C), (uint32_t)y << 3);
}

/* $049F88. State $64, the arms' state 1, a push toward the player that slows, for $40-$7F
 * frames. */
void JampanState64(uint16_t obj)
{
    JampanEndCount();
    wr16(ARM1 + 0x52, 1);
    wr16(ARM3 + 0x52, 1);
    JampanDebugPad();
    JampanTurn(obj);
    next_state(obj);
    setw(obj, 0x48, (uint16_t)((rd16(v_random) & 0x3F) + 0x40));
    drift(obj);
}

/* $049FEE. State $66, the push slowing for +$48 frames, then another (state $64). */
void JampanState66(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.w before each call, move.l, add.l twice,
     * subq.w, bne.s, subq.w, rts */
    cpu_charge_insn(18);
    JampanEndCount();
    cpu_charge_insn(18);
    JampanDebugPad();
    cpu_charge_insn(18);
    JampanTurn(obj);
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x18)) + rd32((uint16_t)(obj + 0x50)));
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + rd32((uint16_t)(obj + 0x54)));
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) { addw((uint16_t)(obj + 4), -2); cpu_charge_insn(80 + 16 + 8 + 16 + 16); }
    else cpu_charge_insn(80 + 16 + 10 + 16);
}

/* $04A018. The end's timer, $100 frames, the stage's timer $2E. */
void JampanEndTimer(void)
{
    wr16(END_TIMER, 0x100);
    wr16(v_stageTimer, 0x2E);
}

/* $04A026. The end's timer down, at 0, $A958 set. */
void JampanEndCount(void)
{
    /* charged by instruction (the 68000's times), subq.w, bne.s, move.b, rts */
    addw(END_TIMER, -1);
    if (!rd16(END_TIMER)) { wr8(0xA958, 1); cpu_charge_insn(16 + 8 + 16 + 16); }
    else cpu_charge_insn(16 + 10 + 16);
}

/* $04A07E. One step toward the player's x, two when the difficulty is not the easiest. */
void JampanFollowX(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.s, tst.w, beq.s, bsr.s, rts */
    cpu_charge_insn(18);
    StepTowardPlayerX(obj);
    if (rd16(v_difficulty)) {
        cpu_charge_insn(12 + 8 + 18);
        StepTowardPlayerX(obj);
        cpu_charge_insn(16);
    } else cpu_charge_insn(12 + 10 + 16);
}

/* $04A08A. The x one pixel toward the player's. */
void StepTowardPlayerX(uint16_t obj)
{
    /* charged by instruction (the 68000's times) as JampanFollowY */
    int16_t d = (int16_t)(rd16(PLAYER_X) - w(obj, 0x10));
    if (!d) {
        cpu_charge_insn(12 + 12 + 10 + 16);
        return;
    }
    cpu_charge_insn(12 + 12 + 8 + 4 + (d < 0 ? 10 + 8 : 8 + 8 + 10) + 16 + 16);
    setw(obj, 0x10, (uint16_t)(w(obj, 0x10) + (d < 0 ? -1 : 1)));
}

/* $04A0A8. The y one pixel toward the player's. */
void JampanFollowY(uint16_t obj)
{
    int16_t d = (int16_t)(rd16(PLAYER_Y) - w(obj, 0x14));
    if (!d) {
        cpu_charge_insn(12 + 12 + 10 + 16);
        return;
    }
    cpu_charge_insn(12 + 12 + 8 + 4 + (d < 0 ? 10 + 8 : 8 + 8 + 10) + 16 + 16);
    setw(obj, 0x14, (uint16_t)(w(obj, 0x14) + (d < 0 ? -1 : 1)));
}

/* $04A0C6. The x tilt one step toward the angle to the player (a quarter of its low byte from
 * the middle, negated on the turn's first half). */
void JampanAimTilt(uint16_t obj)
{
    /* charged by instruction (the 68000's times), jsr, move.w, andi.w, subi.w, asr.w, cmpi.w,
     * bcc.s, neg.w, move.w, sub.w, beq.s, tst.w, bmi.s, addq.w or subq.w, bra.s, rts */
    uint32_t d1, a0;
    cpu_charge_insn(20);
    uint16_t angle = AngleToPlayer(obj, &d1, &a0);
    int16_t t = (int16_t)((int16_t)((angle & 0xFF) - 0x80) >> 2);
    uint32_t c = 4 + 8 + 8 + 10 + 8 + (angle < 0x100 ? 8 + 4 : 10) + 12 + 4;
    if (angle < 0x100) t = (int16_t)-t;
    t = (int16_t)(t - (int16_t)rd16(TILT_X));
    if (!t) { cpu_charge_insn(c + 10 + 16); return; }
    cpu_charge_insn(c + 8 + 4 + (t < 0 ? 10 + 16 : 8 + 16 + 10) + 16);
    addw(TILT_X, t < 0 ? -1 : 1);
}

/* $04A0F8. The y tilt one step toward the head's height from $F0. */
void JampanTiltY(uint16_t obj)
{
    /* charged by instruction (the 68000's times), move.w, subi.w, sub.w, beq.s, tst.w, bmi.s,
     * addq.w or subq.w, rts */
    int16_t d = (int16_t)(w(obj, 0x14) - 0xF0 - rd16(TILT_Y));
    if (!d) { cpu_charge_insn(12 + 8 + 12 + 10 + 16); return; }
    cpu_charge_insn(12 + 8 + 12 + 8 + 4 + (d < 0 ? 10 : 8) + 16 + 16);
    addw(TILT_Y, d < 0 ? -1 : 1);
}

/* $04A118. The tail's pieces shown, the last one hurting. */
void JampanTailOn(void)
{
    for (uint16_t a = TAIL; a < TAIL + 6 * 0x60; a += 0x60) wr16((uint16_t)(a + 2), rd16((uint16_t)(a + 2)) | 0x8000);
    wr8(TAIL + 0x21, 0x40);
    wr16(TAIL + 0x26, 0xA0);
    wr32(TAIL + 0x2C, 0xF808F808);
}

/* $04A144. The tail's pieces hidden and harmless. */
void JampanTailOff(void)
{
    for (uint16_t a = TAIL; a < TAIL + 6 * 0x60; a += 0x60) wr16((uint16_t)(a + 2), rd16((uint16_t)(a + 2)) & 0x7FFF);
    wr8(TAIL + 0x21, 0);
}

/* $04A160. The tail, its last piece placed from the first segment by the tail's radius and the
 * segment's angles, each piece from the one after it, it hurts while the first segment is shown
 * (before the death's state). a2 is the sine table JampanTurn leaves. */
void JampanTail(uint32_t table, uint16_t obj)
{
    uint16_t r = rd16(TAIL_RADIUS);
    uint16_t ax = (uint16_t)((rd16(0xC8AA) + rd16(ANGLE_X) + rd16(TILT_X)) & 0x1FE);
    uint16_t ay = (uint16_t)((rd16(0xC8AC) + rd16(ANGLE_Y) + rd16(TILT_Y)) & 0x1FE);
    uint16_t az = (uint16_t)((rd16(0xC8AE) + rd16(ANGLE_Z) + rd16(TILT_Z)) & 0x1FE);
    /* charged by instruction, paid before each PlaceTurned (the fit was 182 on entry, 524 on
     * leaving) */
    uint16_t a1 = SEGMENTS, a0 = TAIL_END;
    cpu_charge_insn(48 + 72 + 24 + 16 + 18);
    PlaceTurned(r, ax, ay, az, a0, a1, table);
    a1 = a0;
    a0 = (uint16_t)(a0 - 0x60);
    uint32_t c = 4 + 8 + 8 + 18;
    for (int i = 0; i < 5; i++) {
        cpu_charge_insn(c);
        PlaceTurned(r, ax, ay, az, a0, a1, table);
        wr16((uint16_t)(a0 + 0xE), rd16(TAIL_END + 0xE));
        wr8((uint16_t)(a0 + 0x20), rd8(TAIL_END + 0x20));
        a1 = a0;
        a0 = (uint16_t)(a0 - 0x60);
        c = 20 + 20 + 4 + 8 + (i < 4 ? 10 + 18 : 14);
    }
    c += 16;
    if (w(obj, 4) < 0x52) {
        c += 8 + 12 + 8;
        if (rd16(TAIL + 0xE) & 0x8000) {
            wr8(TAIL + 0x21, 0x40);
            cpu_charge_insn(c + 10 + 16 + 16);
            return;
        }
        c += 8;
    } else c += 10;
    wr8(TAIL + 0x21, 0);
    cpu_charge_insn(c + 16 + 16);
}

/* $04A6E0. Plane B placed by the head, x $A4 - its x, y its y + $4C. */
void JampanCamera(uint16_t obj)
{
    wr16(v_camBX, (uint16_t)(0xA4 - w(obj, 0x10)));
    wr16(v_camBY, (uint16_t)(w(obj, 0x14) + 0x4C));
}

/* $04A6FA. The body turned, the angles by their speeds (kept in $1FF), then each of the 16
 * segments placed from the head by its radius (+$48) and angles (+$4A, +$4C, +$4E). Returns the
 * sine table (a2). */
uint32_t JampanTurn(uint16_t obj)
{
    /* charged by instruction, a spin 64 added, 26 when none, the masks 60 and the setup 20, a
     * segment 186 before PlaceTurned (the lea of the sine table in the loop), 18 after it (22
     * the last), the rts 16 */
    uint32_t c = 60 + 20;
    if (rd32(SPIN_X)) { wr32(ANGLE_X, rd32(ANGLE_X) + rd32(SPIN_X)); c += 64; } else c += 26;
    if (rd32(SPIN_Y)) { wr32(ANGLE_Y, rd32(ANGLE_Y) + rd32(SPIN_Y)); c += 64; } else c += 26;
    if (rd32(SPIN_Z)) { wr32(ANGLE_Z, rd32(ANGLE_Z) + rd32(SPIN_Z)); c += 64; } else c += 26;
    wr16(ANGLE_X, rd16(ANGLE_X) & 0x1FF);
    wr16(ANGLE_Y, rd16(ANGLE_Y) & 0x1FF);
    wr16(ANGLE_Z, rd16(ANGLE_Z) & 0x1FF);
    uint16_t a0 = SEGMENTS;
    for (int i = 0; i < 16; i++, a0 += 0x60) {
        uint16_t r = (uint16_t)(rd16((uint16_t)(a0 + 0x48)) + rd16(RADIUS));
        uint16_t ax = (uint16_t)(rd16((uint16_t)(a0 + 0x4A)) + rd16(ANGLE_X) + rd16(TILT_X));
        uint16_t ay = (uint16_t)(rd16((uint16_t)(a0 + 0x4C)) + rd16(ANGLE_Y) + rd16(TILT_Y) + rd16(TILT_Z));
        uint16_t az = (uint16_t)(rd16((uint16_t)(a0 + 0x4E)) + rd16(ANGLE_Z));
        cpu_charge_insn(c + 186);
        PlaceTurned(r, ax & 0x1FE, ay & 0x1FE, az & 0x1FE, a0, obj, SINE);
        c = 18;
    }
    cpu_charge_insn(22 + 16);
    return SINE;
}

/* $04A78A. Object a0 placed from a1 at radius d4 turned by the angles d5, d6, d7 (byte offsets
 * into the sine table a2), its priority (+$20) a1's plus the depth (kept within -$3F..$3F), in
 * front of a1 (bit 15 of +E set) when that is not more than a1's, and its x and y. */
void PlaceTurned(uint16_t r, uint16_t ax, uint16_t ay, uint16_t az, uint16_t a0, uint16_t a1, uint32_t table)
{
    int16_t sx = sine(table, (int16_t)ax), cx = sine(table, (int16_t)(ax - 0x80));
    int16_t sy = sine(table, (int16_t)ay), cy = sine(table, (int16_t)(ay - 0x80));
    int16_t sz = sine(table, (int16_t)az), cz = sine(table, (int16_t)(az - 0x80));
    uint16_t depth = (uint16_t)((uint32_t)(cx * (int16_t)r) >> 16);
    depth = (uint16_t)(depth << 2);
    depth = (uint16_t)((uint32_t)((int16_t)depth * sy) >> 16);
    /* by instruction (the fit was 1,032), 52, the bound 26-34, 44 and the front bit 30 or 38,
     * the two places 180 each, the rts, and the ten muls.w by their sources */
    uint32_t c = 52 + ((int16_t)depth >= 0x3F ? 26 : (int16_t)depth <= -0x3F ? 34 : 28) + 44 + 360 + 16
        + 3 * muls_cycles(r) + muls_cycles((uint16_t)sy) + 2 * muls_cycles((uint16_t)sx)
        + 2 * muls_cycles((uint16_t)cx) + muls_cycles((uint16_t)cz) + muls_cycles((uint16_t)sz);
    if ((int16_t)depth >= 0x3F) depth = 0x3F;
    else if ((int16_t)depth <= -0x3F) depth = 0xFFC1;
    depth = (uint16_t)(depth + rd8((uint16_t)(a1 + 0x20)));
    cpu_charge_insn(c + ((uint8_t)depth <= rd8((uint16_t)(a1 + 0x20)) ? 38 : 30));
    wr8((uint16_t)(a0 + 0x20), (uint8_t)depth);
    if ((uint8_t)depth <= rd8((uint16_t)(a1 + 0x20))) wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) | 0x8000);
    else wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0x7FFF);

    uint32_t d3 = (uint32_t)(sx * sz) << 2;
    uint16_t t = (uint16_t)((uint32_t)(cx * cy) >> 16);
    t = (uint16_t)(t << 2);
    d3 -= (uint32_t)((int16_t)t * cz) << 2;
    d3 = (uint32_t)((int16_t)(d3 >> 16) * (int16_t)r) << 2;
    wr32((uint16_t)(a0 + 0x10), d3 + rd32((uint16_t)(a1 + 0x10)));

    d3 = (uint32_t)(sx * cz) << 2;
    t = (uint16_t)((uint32_t)(cx * cy) >> 16);
    t = (uint16_t)(t << 2);
    reg_d2 = (uint32_t)((int16_t)t * sz) << 2;
    d3 += reg_d2;
    d3 = (uint32_t)((int16_t)(d3 >> 16) * (int16_t)r) << 2;
    wr32((uint16_t)(a0 + 0x14), d3 + rd32((uint16_t)(a1 + 0x14)));
}

/* ---- the parts ---- */

/* a part's state, the table at `table` by +4, each word an offset from itself */
static void part_state(uint32_t table, uint16_t obj)
{
    uint32_t at = table + w(obj, 4);
    call_object(at + (uint32_t)(int16_t)rom16(at), obj);
}

/* behind the head (bit 15 of +E set) unless the part's priority byte is above the head's */
static void part_depth(uint16_t obj)
{
    if (rd8((uint16_t)(obj + 0x20)) > rd8(HEAD + 0x20)) setw(obj, 0xE, w(obj, 0xE) & 0x7FFF);
    else setw(obj, 0xE, w(obj, 0xE) | 0x8000);
}

/* $04A034. The remains (type $23C), the state's routine (the table at $4A040). */
void JampanRemains(uint16_t obj)
{
    part_state(0x04A040, obj);
}

/* $04A044. The remains' state 0, the arms 1 and 3 shown, the others and the jaw hidden, the
 * body turned around the remains, rising. */
void JampanRemainsInit(uint16_t obj)
{
    wr8((uint16_t)(obj + 0x20), 0x40);
    wr16(ARM1 + 0x52, 1);
    wr16(ARM3 + 0x52, 1);
    wr16(ARM2 + 0x52, 0);
    wr16(ARM4 + 0x52, 0);
    wr16(SEGMENTS + 0x52, 0);
    wr16(JAW + 0x52, 0);
    JampanTurn(obj);
    wr32((uint16_t)(obj + 0x1C), 0xFFFE0000);
    next_state(obj);
}

/* $04A078. The remains' state 2, the body turned around them. */
void JampanRemainsTurn(uint16_t obj)
{
    JampanTurn(obj);
}

/* (loc_4A2F0, in JampanShot's routine) The shot becomes a spark. */
static void JampanShotEnd(uint16_t obj)
{
    wr32((uint16_t)(obj + 8), 0x0E953C);
    Spark88Self(obj);
}

/* $04A1E4. The shot (type $238), a spark once the head is dying, deleted below y $180, its
 * fall's speed by +$4C, then the state's routine (the table at $4A218). */
void JampanShot(uint16_t obj)
{
    if (rd16(HEAD + 4) >= 0x52) {
        JampanShotEnd(obj);
        return;
    }
    if (w(obj, 0x14) >= 0x180) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (rd32((uint16_t)(obj + 0x4C))) wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + rd32((uint16_t)(obj + 0x4C)));
    part_state(0x04A218, obj);
}

/* $04A222. The shot's state 0, falling, 4 bounces. */
void JampanShotInit(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x4C), 0x2000);
    setw(obj, 0x48, 4);
    next_state(obj);
}

/* $04A236. The shot's state 2, bouncing at half speed on y $128, +$48 times or until the
 * speed is spent, then $40 frames still. */
void JampanShotBounce(uint16_t obj)
{
    if (w(obj, 0x14) < 0x128) return;
    setw(obj, 0x14, 0x128);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        wr32((uint16_t)(obj + 0x1C), (uint32_t)-(uint32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 1));
        if (w(obj, 0x1C)) return;
    }
    wr32((uint16_t)(obj + 0x1C), 0);
    wr32((uint16_t)(obj + 0x4C), 0);
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04A270. The shot's state 4, after +$48 frames it bursts, a sound, the planes shaken, hurting,
 * rising. */
void JampanShotWait(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    QueueSoundUnless2(0xBB);
    wr16(SHAKE_A, 4);
    wr16(SHAKE_B, 4);
    wr8((uint16_t)(obj + 0x21), 0x40);
    wr32((uint16_t)(obj + 0x2C), 0xE020E020);
    setw(obj, 0x1C, 0xFFFA);
    setw(obj, 0x48, 2);
    setw(obj, 0x4A, 4);
    next_state(obj);
}

/* $04A2B2. The shot's state 6, every 2 frames a falling spark where it is, after 4 it becomes a
 * spark itself. */
void JampanShotBurst(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    uint16_t a0, type;
    if (FreeSlot28(&a0, &type)) {
        wr32((uint16_t)(a0 + 8), 0x0E95A4);
        wr32((uint16_t)(a0 + 0x10), rd32((uint16_t)(obj + 0x10)));
        wr32((uint16_t)(a0 + 0x14), rd32((uint16_t)(obj + 0x14)));
        wr32((uint16_t)(a0 + 0x1C), 0x4000);
        Spark88(a0);
        addw((uint16_t)(obj + 0x4A), -1);
        if (!w(obj, 0x4A)) {
            JampanShotEnd(obj);
            return;
        }
    }
    setw(obj, 0x48, 2);
}

/* $04A300. Type $234, the state's routine (the table at $4A322), then +$4C from +$54 - $20
 * while +$54 is not 0. */
void JampanSwing(uint16_t obj)
{
    JampanSwingState(obj);
    if (w(obj, 0x54)) setw(obj, 0x4C, (uint16_t)(w(obj, 0x54) - 0x20));
}

/* $04A316. Type $234's state (the table at $4A322). */
void JampanSwingState(uint16_t obj)
{
    part_state(0x04A322, obj);
}

/* $04A328. Type $234's state 0, waiting to be called (+$52). */
void JampanSwingWait(uint16_t obj)
{
    if (!w(obj, 0x52)) return;
    setw(obj, 0x50, 8);
    next_state(obj);
    setw(obj, 0x56, 4);
}

/* $04A340. Type $234's state 2, +$54 swung by +$56, turning every 16 frames, until it is 0. */
void JampanSwingMove(uint16_t obj)
{
    setw(obj, 0x54, (uint16_t)(w(obj, 0x54) + w(obj, 0x56)));
    if (!w(obj, 0x54)) {
        addw((uint16_t)(obj + 4), -2);
        return;
    }
    addw((uint16_t)(obj + 0x50), -1);
    if (w(obj, 0x50)) return;
    setw(obj, 0x50, 0x10);
    setw(obj, 0x56, (uint16_t)-w(obj, 0x56));
}

/* $04A368. An arm (type $220), the state's routine (the table at $4A3C4), then placed from its
 * segment (+$50) at the radius +$48 and the angle +$4A, behind or in front of the head. */
void JampanArm(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.s, movea.w, move.b, lea, move.w twice,
     * move.w twice, muls.w twice by the radius, add.l twice, move.l twice, move.b, cmp.b, the
     * depth's branch and ori.w or andi.w, rts */
    cpu_charge_insn(18);
    JampanArmState(obj);
    uint16_t a1 = w(obj, 0x50);
    wr8((uint16_t)(obj + 0x20), rd8((uint16_t)(a1 + 0x20)));
    uint16_t angle = w(obj, 0x4A);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | angle;
    int16_t r = (int16_t)w(obj, 0x48);
    int32_t x = sine(SINE, (int16_t)angle) * r;
    int32_t y = sine(SINE, (int16_t)(angle - 0x80)) * r;
    wr32((uint16_t)(obj + 0x10), (uint32_t)x + rd32((uint16_t)(a1 + 0x10)));
    wr32((uint16_t)(obj + 0x14), (uint32_t)y + rd32((uint16_t)(a1 + 0x14)));
    cpu_charge_insn(188 + 2 * muls_cycles((uint16_t)r) + (rd8((uint16_t)(obj + 0x20)) > rd8(HEAD + 0x20) ? 30 : 38) + 16);
    part_depth(obj);
}

/* $04A3B8. The arm's state (the table at $4A3C4). */
void JampanArmState(uint16_t obj)
{
    part_state(0x04A3C4, obj);
}

/* $04A3CA. The arm's state 0, waiting to be called (+$52). */
void JampanArmWait(uint16_t obj)
{
    if (w(obj, 0x52)) next_state(obj);
}

/* the arm's angle to the player, when it is more than 4 from its own */
static void arm_aim(uint16_t obj)
{
    /* charged by instruction (the 68000's times), jsr, move.w, sub.w, bpl.s, neg.w, cmpi.w,
     * bls.s, move.w */
    uint32_t d1, a0;
    cpu_charge_insn(20);
    uint16_t angle = AngleToPlayer(obj, &d1, &a0);
    int16_t d = (int16_t)(angle - w(obj, 0x4A));
    uint32_t c = 4 + 12 + (d < 0 ? 8 + 4 : 10) + 8;
    if (d < 0) d = (int16_t)-d;
    if ((uint16_t)d > 4) { setw(obj, 0x4A, angle); c += 8 + 12; } else c += 10;
    cpu_charge_insn(c);
}

/* $04A3D8. The arm's state 2, aimed at the player, reaching out to $1C, until +$52 is 0. */
void JampanArmReach(uint16_t obj)
{
    /* charged by instruction (the 68000's times), cmpi.w, beq.s, addq.w, tst.w, bne.w, addq.w,
     * rts */
    arm_aim(obj);
    uint32_t c = 16;
    if (w(obj, 0x48) != 0x1C) { addw((uint16_t)(obj + 0x48), 2); c += 8 + 16; } else c += 10;
    c += 12;
    if (!w(obj, 0x52)) { next_state(obj); c += 12 + 16; } else c += 10;
    cpu_charge_insn(c + 16);
}

/* $04A40C. The arm's state 4, aimed, drawn back to 0, then state 0. */
void JampanArmBack(uint16_t obj)
{
    /* charged by instruction (the 68000's times), subq.w, bne.s, clr.w, rts */
    arm_aim(obj);
    addw((uint16_t)(obj + 0x48), -2);
    if (!w(obj, 0x48)) { setw(obj, 4, 0); cpu_charge_insn(16 + 8 + 16 + 16); }
    else cpu_charge_insn(16 + 10 + 16);
}

/* $04A432. A hand (type $224), the state's routine (the table at $4A470), then at its segment
 * (+$50), behind or in front of the head. */
void JampanHand(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.s, movea.w, move.b, move.l twice, move.b,
     * cmp.b, the depth's branch and ori.w or andi.w, rts */
    cpu_charge_insn(18);
    JampanHandState(obj);
    uint16_t a1 = w(obj, 0x50);
    wr8((uint16_t)(obj + 0x20), rd8((uint16_t)(a1 + 0x20)));
    cpu_charge_insn(12 + 20 + 64 + 12 + 12 + (rd8((uint16_t)(obj + 0x20)) > rd8(HEAD + 0x20) ? 30 : 38) + 16);
    wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(a1 + 0x10)));
    wr32((uint16_t)(obj + 0x14), rd32((uint16_t)(a1 + 0x14)));
    part_depth(obj);
}

/* $04A464. The hand's state (the table at $4A470). */
void JampanHandState(uint16_t obj)
{
    part_state(0x04A470, obj);
}

/* $04A478. The hand's state 0, waiting to be called (+$52), then 16 frames. */
void JampanHandWait(uint16_t obj)
{
    /* charged by instruction (the 68000's times), tst.w, beq.s, move.w, addq.w, rts */
    if (!w(obj, 0x52)) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 8 + 16 + 16 + 16);
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04A48A. The hand's state 2, after +$48 frames shown. */
void JampanHandShow(uint16_t obj)
{
    /* charged by instruction (the 68000's times), subq.w, bne.s, ori.w, move.w, addq.w, rts */
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 8 + 20 + 16 + 16 + 16);
    setw(obj, 2, w(obj, 2) | 0x8000);
    setw(obj, 0x48, 4);
    next_state(obj);
}

/* $04A4A2. The hand's state 4, its pictures (the table at $4A4F4) every 4 frames, at the
 * sixth, state 6, called with -1 or -2 (+$52), it stops after the second or third. */
void JampanHandOpen(uint16_t obj)
{
    /* charged by instruction (the 68000's times), subq.w, bne.s, move.w, move.w, move.l,
     * addq.w, tst.w, bpl.s, cmpi.w, bne.s, cmpi.w and its branch, clr.w twice, cmpi.w, bne.s,
     * addq.w, rts */
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) { cpu_charge_insn(16 + 10 + 16); return; }
    setw(obj, 0x48, 4);
    wr32((uint16_t)(obj + 8), rom32(0x04A4F4 + w(obj, 0x4A)));
    addw((uint16_t)(obj + 0x4A), 4);
    uint32_t c = 16 + 8 + 16 + 12 + 30 + 16 + 12;
    if ((int16_t)w(obj, 0x52) < 0) {
        c += 8 + 16;
        int two = w(obj, 0x52) == 0xFFFE;
        c += two ? 8 + 16 : 10 + 16;
        if (two ? w(obj, 0x4A) == 0xC : w(obj, 0x4A) == 8) {
            setw(obj, 0x52, 0);
            setw(obj, 4, 0);
            cpu_charge_insn(c + (two ? 10 : 8) + 16 + 16 + 16);
            return;
        }
        c += two ? 8 + 10 : 10;
    } else c += 10;
    c += 16;
    if (w(obj, 0x4A) == 0x18) { next_state(obj); c += 8 + 16; } else c += 10;
    cpu_charge_insn(c + 16);
}

/* $04A50C. The hand's state 6, hidden, again (state 2) while +$52 counts down, else state 0
 * (a negative +$52 repeats). */
void JampanHandClose(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) return;
    setw(obj, 0x4A, 0);
    setw(obj, 2, w(obj, 2) & 0x7FFF);
    if ((int16_t)w(obj, 0x52) >= 0) {
        addw((uint16_t)(obj + 0x52), -1);
        if (!w(obj, 0x52)) {
            setw(obj, 4, 0);
            return;
        }
    }
    setw(obj, 0x48, 4);
    addw((uint16_t)(obj + 4), -4);
}

/* $04A53A. The jaw (type $228), the state's routine (the table at $4A546). */
void JampanJaw(uint16_t obj)
{
    part_state(0x04A546, obj);
}

/* $04A54E. The jaw's state 0, the 13 segments from $C980 at angle $20. */
void JampanJawInit(uint16_t obj)
{
    for (uint16_t a = 0xC980, i = 0; i < 13; i++, a += 0x60) wr32((uint16_t)(a + 0x54), 0x200000);
    next_state(obj);
}

/* $04A56C. The jaw's state 2, waiting to be called (+$52), then 32 frames. */
void JampanJawWait(uint16_t obj)
{
    if (!w(obj, 0x52)) return;
    setw(obj, 0x48, 0x20);
    next_state(obj);
}

/* the 13 segments from $C980 turned, each one's angle (+$54, a long) by twice its speed in the
 * table, its y angle +$4C from it in $1FF */
static void jaw_turn(uint32_t table)
{
    uint16_t a = 0xC980;
    for (uint16_t i = 0; i < 13; i++, a += 0x60) {
        uint32_t d = rom32(table + 4 * i);
        wr32((uint16_t)(a + 0x54), rd32((uint16_t)(a + 0x54)) + d);
        wr32((uint16_t)(a + 0x54), rd32((uint16_t)(a + 0x54)) + d);
        wr16((uint16_t)(a + 0x4C), rd16((uint16_t)(a + 0x54)));
        wr16((uint16_t)(a + 0x4C), rd16((uint16_t)(a + 0x4C)) & 0x1FF);
    }
}

/* $04A57E. The jaw's state 4, the segments turned one way for +$48 frames, then 32 frames. */
void JampanJawOpen(uint16_t obj)
{
    jaw_turn(0x04A5BC);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0x20);
    next_state(obj);
}

/* $04A5F0. The jaw's state 6, turned back for +$48 frames, then state 2. */
void JampanJawClose(uint16_t obj)
{
    jaw_turn(0x04A62A);
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) setw(obj, 4, 2);
}

/* $04A65E. Pad 1 turning the body (a test left in, A with left/right, B/C with up/down, the
 * radius with up or down and Start). */
void JampanDebugPad(void)
{
    uint8_t held;
    if (bit8(v_padHeld, 2)) {
        if (bit8(v_padHeld, 6)) addw(ANGLE_X, -2);
        if (bit8(v_padHeld, 4)) addw(ANGLE_Y, -2);
        if (bit8(v_padHeld, 5)) addw(ANGLE_Z, -2);
    }
    if (bit8(v_padHeld, 3)) {
        if (bit8(v_padHeld, 6)) addw(ANGLE_X, 2);
        if (bit8(v_padHeld, 4)) addw(ANGLE_Y, 2);
        if (bit8(v_padHeld, 5)) addw(ANGLE_Z, 2);
    }
    held = rd8(v_padHeld);
    if ((held & 1) && (held & 0x80)) addw(RADIUS, 2);
    held = rd8(v_padHeld);
    if ((held & 2) && (held & 0x80)) addw(RADIUS, -2);
}
