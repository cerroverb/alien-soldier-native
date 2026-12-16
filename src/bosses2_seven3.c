/* Seven Force's fifth, sixth and seventh forms (bosses2_seven.c has the capsule and the first,
 * bosses2_seven2.c the second to fourth). The fifth (type $43C at $C620, 25 parts) and the
 * sixth (type $440, 23 parts) only stand through their scripts in the code that remains, and
 * never ran in the recorded play, the seventh (type $444, 26 parts) comes down, grabs the
 * player and carries it to the middle, lets it go, then wanders about its target, charging and
 * swooping. Alien Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define CAPSULE 0xDC40u             /* type $428's slot, the forms start from its place */
#define ANIM 0x9400u                /* the parts' angles (a word and its step each) */
#define STAGE_END 0xA958u           /* byte, 1 ends the stage */
#define PLAYER_STATE 0xA404u
#define PLAYER_ATTR 0xA40Eu
#define PLAYER_X 0xA410u
#define PLAYER_Y 0xA414u
#define PLAYER_VY 0xA41Cu
#define PLAYER_SIZE 0xA420u
#define FLASH_LIST 0x003E4Cu
#define FORM5_STATES 0x058C94u      /* words from $58C9A */
#define FORM6_STATES 0x05903Eu      /* words from $59044 */
#define FORM7_STATES 0x059442u      /* words from $59460 */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static uint32_t swap32(uint32_t v) { return (v >> 16) | (v << 16); }

/* the frames' start, the script from its start, no frames spent */
static void script_restart(uint16_t obj)
{
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
}

/* the parts' script (Force1Script's form, n+1 angles stepped) */
static void run_script(uint32_t script, uint16_t n, void (*tween)(uint32_t, uint16_t, uint16_t), uint16_t obj)
{
    wr8(O(obj, 0x23E), 0);
    if ((int16_t)w(obj, 0xC) < 0) {
        for (;;) {
            int16_t d0 = (int16_t)w(obj, 0x58);
            if (d0 < 0) return;
            uint32_t at = script + (uint32_t)(int32_t)d0;
            if (rom8(at) == 0x80) {
                wr8(O(obj, 0x23E), rom8(at + 1));
                addw(O(obj, 0x58), 2);
                continue;
            }
            uint16_t d3 = rom16(at);
            if (d3 == 0xFFFE) {
                setw(obj, 0x58, d3);
                return;
            }
            if (d3 == 0xFFFF) {
                setw(obj, 0x58, 0);
                setw(obj, 0x29C, 0);
                continue;
            }
            wr16(v_scratch, d3);
            d3 &= 0xFF;
            uint32_t frame = rd32(O(obj, 0x35C)) + (uint32_t)(int32_t)(int16_t)rom16(at + 2);
            tween(frame, d3, obj);
            setw(obj, 0xC, rd8(v_scratch));
            addw(O(obj, 0x58), 4);
            addw(O(obj, 0x29C), 1);
            if ((int16_t)w(obj, 0xC) < 0) return;
            break;
        }
    }
    addw(O(obj, 0xC), -1);
    AnglesStep(ANIM, n);
}

/* ---- the fifth form (never run) ---- */

/* $058C62. Type $43C, once started and set up, the flash colours and the eyes (set 24), then
 * the state (the words at $58C94 from $58C9A). */
void Force5(uint16_t obj)
{
    if (w(obj, 4) && w(obj, 8)) {
        FlashColours(FLASH_LIST);
        SevenForceEyes(24);
    }
    BossState(obj, FORM5_STATES, 0x058C9A);
}

/* (loc_58DAA) Ready, state 4 at ($120, $E0) from the script's start, the hit parts itself,
 * state 4 at once. */
static void ready5(uint16_t obj)
{
    setw(obj, 4, 4);
    setw(obj, 0x10, 0x120);
    setw(obj, 0x14, 0xE0);
    script_restart(obj);
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    Force5State04(obj);
}

/* $058C9A. State 0, set up (the metasprite from the tables at $5A356, $5A3CE, $5A3EC, 25
 * parts, the offsets at $5A428, the frames at $58FCA), type $43C, the boxes (the list at
 * $1BF90), the x from the capsule, then ready (the code before loc_58DAA is skipped). */
void Force5Init(uint16_t obj)
{
    setw(obj, 8, 1);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 25, 0x05A356, 0x05A3CE, 0x05A3EC, obj);   /* (a4, the object itself) */
    wr32(O(obj, 0x2FC), 0x5A428);
    wr32(O(obj, 0x35C), 0x58FCA);
    wr16(obj, 0x43C);
    setw(obj, 2, 0xCC00);
    setw(obj, 6, 0);
    ObjectsBoxes(0x01BF90);
    setw(obj, 0x10, rd16(CAPSULE + 0x10));
    setw(obj, 0x1DE, 2);
    ready5(obj);
}

/* (loc_58DD8) The frame, the script, the angles, the metasprite on screen. */
static void draw5(uint32_t script, uint16_t obj)
{
    Force5Script(script, obj);
    Force5Angles(ANIM, 0x1FE, obj);
    MetaUpdate(obj, 24);
}

/* $058D2C. State 2, the angle turned by the pad, the script at $58FC0. */
void Force5State02(uint16_t obj)
{
    if (bit8(v_padHeld, 2)) addw(O(obj, 0x56), 2);
    if (bit8(v_padHeld, 3)) addw(O(obj, 0x56), -2);
    setw(obj, 0x56, (uint16_t)(w(obj, 0x56) & 0x1FE));
    draw5(0x058FC0, obj);
}

/* $058DCE. State 4, the script at $58FC0. */
void Force5State04(uint16_t obj)
{
    draw5(0x058FC0, obj);
}

/* $058DE8. The parts' angles from the values at a0, the same instructions as Force1Angles. */
void Force5Angles(uint16_t values, uint16_t mask, uint16_t obj)
{
    Force1Angles(values, mask, obj);
}

/* $058F0C. The script (18 angles). */
void Force5Script(uint32_t script, uint16_t obj)
{
    run_script(script, 17, Force5Tween, obj);
}

/* $058FA0. The tween of the 18 values to the frame at a0 in `steps` frames. */
void Force5Tween(uint32_t frame, uint16_t steps, uint16_t obj)
{
    /* by instruction, movea.l, moveq, movea.w, move.w, jmp and AnglesTween */
    cpu_charge_insn(52 + AnglesTweenTime(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 17));
    setw(obj, 0xC, steps);
    AnglesTween(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 17);
}

/* ---- the sixth form (never run) ---- */

/* $058FEE. Type $440, once started and set up, beaten means change $C, else the flash colours
 * and the eyes (set 30), then the state (the words at $5903E from $59044). */
void Force6(uint16_t obj)
{
    if (w(obj, 4) && w(obj, 8)) {
        if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            SevenForceChange(12);
            return;
        }
        FlashColours(FLASH_LIST);
        SevenForceEyes(30);
    }
    BossState(obj, FORM6_STATES, 0x059044);
}

/* (loc_590E4) Ready, state 4 at ($120, $E0) from the script's start, still, the flash flags
 * cleared, the hit parts itself, $70 frames, state 4 at once. */
static void ready6(uint16_t obj)
{
    setw(obj, 4, 4);
    setw(obj, 0x10, 0x120);
    setw(obj, 0x14, 0xE0);
    script_restart(obj);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr8(v_flashFlags, 0);
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    setw(obj, 0x11C, 0x70);
    Force6State04(obj);
}

/* $059044. State 0, set up (the attributes' base $8300, the metasprite from the tables at
 * $5A2A2, $5A302, $5A31A, 23 parts, the offsets at $5A34A, the frames at $593BC), type $440,
 * the boxes (the list at $1BFA0), the x from the capsule, then ready (the code before
 * loc_590E4 is skipped). */
void Force6Init(uint16_t obj)
{
    setw(obj, 8, 1);
    wr16(v_scratch, 0x8300);
    MetaBuildRoot(obj, 23, 0x05A2A2, 0x05A302, 0x05A31A, obj);   /* (a4, the object itself) */
    wr32(O(obj, 0x2FC), 0x5A34A);
    wr32(O(obj, 0x35C), 0x593BC);
    wr16(obj, 0x440);
    setw(obj, 2, 0xCC00);
    setw(obj, 6, 0);
    ObjectsBoxes(0x01BFA0);
    setw(obj, 0x10, rd16(CAPSULE + 0x10));
    setw(obj, 0x1DE, 2);
    ready6(obj);
}

/* (loc_59124) The frame, the script, the angles, the metasprite on screen. */
static void draw6(uint32_t script, uint16_t obj)
{
    Force6Script(script, obj);
    Force6Angles(ANIM, 0x1FE, obj);
    MetaUpdate(obj, 22);
}

/* $0590DA. State 2, the script at $593B2. */
void Force6State02(uint16_t obj)
{
    draw6(0x0593B2, obj);
}

/* $05911A. State 4, the script at $593B2. */
void Force6State04(uint16_t obj)
{
    draw6(0x0593B2, obj);
}

/* $059134. The parts' angles from the values at a0, five pairs of parts mirrored about a
 * half turn (the sixth byte skipped), parts 1 and 3 at a quarter turn, two more pairs and a
 * third doubled, then part 2's own, the radii of the limbs' parts from two bytes (half for
 * the near ones, the far ones the other way). */
void Force6Angles(uint16_t values, uint16_t mask, uint16_t obj)
{
    uint16_t d6 = 0x100, d0, d2, d3;
    static const uint16_t pairs[5][2] = { { 0x1D6, 0x3B6 }, { 0x236, 0x416 }, { 0x296, 0x476 }, { 0x2F6, 0x4D6 }, { 0x356, 0x536 } };
    for (int i = 0; i < 5; i++) {
        d0 = (uint16_t)((rd8(O(values, (uint16_t)(4 * i))) << 1) & mask);
        setw(obj, pairs[i][0], d0);
        setw(obj, pairs[i][1], (uint16_t)((d6 - d0) & mask));
    }
    setw(obj, 0xB6, 0x80);
    setw(obj, 0x176, 0x80);
    d3 = (uint16_t)((rd8(O(values, 0x18)) << 1) & mask);
    setw(obj, 0x596, d3);
    setw(obj, 0x6B6, (uint16_t)((d6 - d3) & mask));
    d3 = (uint16_t)((rd8(O(values, 0x1C)) << 1) & mask);
    setw(obj, 0x5F6, d3);
    setw(obj, 0x656, d3);
    setw(obj, 0x716, (uint16_t)((d6 - d3) & mask));
    setw(obj, 0x776, (uint16_t)((d6 - d3) & mask));
    d2 = (uint16_t)((rd8(O(values, 0x20)) << 1) & mask);
    setw(obj, 0x7D6, d2);
    setw(obj, 0x836, d2);
    setw(obj, 0x896, (uint16_t)((d6 - d2) & mask));
    setw(obj, 0x8F6, (uint16_t)((d6 - d2) & mask));
    d2 = (uint16_t)((rd8(O(values, 0x24)) << 1) & mask);
    setw(obj, 0x116, d2);
    int16_t d1 = (int8_t)rd8(O(values, 0x28));
    int16_t half = (int16_t)(d1 >> 1);
    setw(obj, 0x114, (uint16_t)(w(obj, 0x112) - half));
    setw(obj, 0xB4, (uint16_t)(w(obj, 0xB2) + half));
    setw(obj, 0x594, (uint16_t)(w(obj, 0x592) + d1));
    setw(obj, 0x5F4, (uint16_t)(w(obj, 0x5F2) + half));
    setw(obj, 0x654, (uint16_t)(w(obj, 0x652) + half));
    setw(obj, 0x6B4, (uint16_t)(w(obj, 0x6B2) + d1));
    setw(obj, 0x714, (uint16_t)(w(obj, 0x712) + half));
    setw(obj, 0x774, (uint16_t)(w(obj, 0x772) + half));
    setw(obj, 0x7D4, (uint16_t)(w(obj, 0x7D2) - d1));
    setw(obj, 0x834, (uint16_t)(w(obj, 0x832) - d1));
    setw(obj, 0x894, (uint16_t)(w(obj, 0x892) - half));
    setw(obj, 0x8F4, (uint16_t)(w(obj, 0x8F2) - half));
    d1 = (int8_t)rd8(O(values, 0x2C));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)d1;
    static const uint16_t radii[10] = { 0x1D4, 0x234, 0x294, 0x2F4, 0x354, 0x3B4, 0x414, 0x474, 0x4D4, 0x534 };
    for (int i = 0; i < 10; i++) setw(obj, radii[i], (uint16_t)(w(obj, (uint16_t)(radii[i] - 2)) + d1));
}

/* $0592FE. The script (12 angles). */
void Force6Script(uint32_t script, uint16_t obj)
{
    run_script(script, 11, Force6Tween, obj);
}

/* $059392. The tween of the 12 values to the frame at a0 in `steps` frames. */
void Force6Tween(uint32_t frame, uint16_t steps, uint16_t obj)
{
    /* by instruction, movea.l, moveq, movea.w, move.w, jmp and AnglesTween */
    cpu_charge_insn(52 + AnglesTweenTime(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 11));
    setw(obj, 0xC, steps);
    AnglesTween(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 11);
}

/* ---- the seventh form ---- */

/* $0593D4. Type $444, once started and set up, beaten means change 6, else the flash colours,
 * the eyes (set 36) and the x kept under $1E0 and over $A0 (never ran), then the state (the
 * words at $59442 from $59460). */
void Force7(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 148 on entry, 126 on leaving) */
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
            SevenForceChange(6);
            return;
        }
        cpu_charge_insn(c + 12 + 20);
        FlashColours(FLASH_LIST);
        cpu_charge_insn(4 + 20);
        SevenForceEyes(36);
        c = 16;
        if ((int16_t)(w(obj, 0x10) - 0x1E0) >= 0) { setw(obj, 0x10, 0x1DF); c += 8 + 16 + 10; }
        else if (c += 10 + 16, (int16_t)(w(obj, 0x10) - 0xA0) < 0) { setw(obj, 0x10, 0xA1); c += 8 + 16; }    /* never ran */
        else c += 10;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);   /* move.w, movea.w (d8,pc,Xn), adda.l, jmp (a0) */
    BossState(obj, FORM7_STATES, 0x059460);
}

/* (loc_5951C) Ready, state $12, the hit parts itself, the speeds from the capsule, +$50 -$20,
 * the angle $80, the target x $120, the input script $2E, state $12 at once. */
static void ready7(uint16_t obj)
{
    setw(obj, 4, 0x12);
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    wr32(O(obj, 0x18), rd32(CAPSULE + 0x18));
    wr32(O(obj, 0x1C), rd32(CAPSULE + 0x1C));
    setw(obj, 0x50, 0xFFE0);
    setw(obj, 0x56, 0x80);
    setw(obj, 0x3BC, 0x120);
    wr16(v_inputScript, 0x2E);
    Force7State12(obj);
}

/* $059460. State 0, set up (the metasprite from the tables at $5A024, $5A090, $5A0AC, 26
 * parts, the offsets at $5A0E2, the frames at $59C9C), type $444, the place from the capsule
 * with half its x speed, then ready (the code before loc_5951C is skipped). */
void Force7Init(uint16_t obj)
{
    setw(obj, 8, 1);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 26, 0x05A024, 0x05A090, 0x05A0AC, obj);   /* (a4, the object itself) */
    wr32(O(obj, 0x2FC), 0x5A0E2);
    wr32(O(obj, 0x35C), 0x59C9C);
    wr16(obj, 0x444);
    setw(obj, 2, 0xCC00);
    setw(obj, 6, 0);
    setw(obj, 0x10, rd16(CAPSULE + 0x10));
    setw(obj, 0x14, rd16(CAPSULE + 0x14));
    wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(CAPSULE + 0x18) >> 1));
    wr32(O(obj, 0x1C), rd32(CAPSULE + 0x1C));
    setw(obj, 0x1DE, 2);
    ready7(obj);
}

/* (loc_59A00) The frame, the script, the angles, the metasprite on screen. */
static void draw7(uint32_t script, uint16_t obj)
{
    Force7Script(script, obj);
    Force7Angles(ANIM, 0x1FE, obj);
    MetaUpdate(obj, 25);
}

/* $059512. State 2 (never run), the script at $59C26. */
void Force7State02(uint16_t obj)
{
    draw7(0x059C26, obj);
}

/* $05954E. State $12, coming down, above y $10, +$50 up to 0, the fall slowed by $1000, x
 * sought, the script at $59C30, at y $10, still, at y 0, health $7000, the angle $180, $40
 * frames, state $14 at once. */
void Force7State12(uint16_t obj)
{
    if ((int16_t)(w(obj, 0x14) - 0x10) >= 0) {
        addw(O(obj, 0x50), 1);
        if ((int16_t)w(obj, 0x50) >= 0) setw(obj, 0x50, 0);
        addl(O(obj, 0x1C), (uint32_t)-0x1000);
        Force7SeekX(obj);
        draw7(0x059C30, obj);
        return;
    }
    next_state(obj);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    setw(obj, 0x14, 0);
    wr16(v_bossHealth, 0x7000);
    wr16(v_bossHealthMax, 0x7000);
    setw(obj, 0x50, 0);
    setw(obj, 0x56, 0x180);
    setw(obj, 0x11C, 0x40);
    Force7State14(obj);
}

/* $0595A4. State $14, the frames down (the script at $59C30), then the dive at 3.5 with a
 * sound, state $16 at once. */
void Force7State14(uint16_t obj)
{
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) >= 0) {
        draw7(0x059C30, obj);
        return;
    }
    next_state(obj);
    wr32(O(obj, 0x1C), 0x38000);
    QueueSoundUnless2(0xD0);
    Force7State16(obj);
}

/* $0595CA. State $16, the dive, at the player's x, $20 above the player it grabs, still, the
 * stage's end flag, the player's bit 4 off, $80 frames, a sound, state $18 at once. Else
 * the script at $59C30. */
void Force7State16(uint16_t obj)
{
    setw(obj, 0x10, rd16(PLAYER_X));
    uint16_t d0 = (uint16_t)(rd16(PLAYER_Y) - 0x20);
    if ((int16_t)(d0 - w(obj, 0x14)) >= 0) {
        draw7(0x059C30, obj);
        return;
    }
    next_state(obj);
    wr32(O(obj, 0x1C), 0);
    wr8(STAGE_END, 1);
    clr8(PLAYER_ATTR, 4);
    setw(obj, 0x11C, 0x80);
    QueueSoundUnless2(0x2B);
    Force7State18(obj);
}

/* (loc_59696) The player let go, the next state from the script's start, the input script 0,
 * the player in its own states (bit 0 of v_playerMode), state 0, box $20, leftward at 1,
 * down at 2.5, state $1A at once. */
static void release(uint16_t obj)
{
    next_state(obj);
    wr8(O(obj, 0x23E), 0);
    script_restart(obj);
    wr16(v_inputScript, 0);
    set8(v_playerMode, 0);
    wr16(PLAYER_STATE, 0);
    wr8(PLAYER_SIZE, 0x20);
    wr32(O(obj, 0x18), 0xFFFF0000u);
    wr32(O(obj, 0x1C), 0x28000);
    Force7State1A(obj);
}

/* $05960E. State $18, carrying, the frames down, then the player let go, toward the middle,
 * the player $20 under it, not falling, the script at $59C30. */
void Force7State18(uint16_t obj)
{
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) < 0) {
        release(obj);
        return;
    }
    Force7CentreX(obj);
    Force7CentreY(obj);
    wr16(PLAYER_X, w(obj, 0x10));
    wr16(PLAYER_Y, (uint16_t)(w(obj, 0x14) + 0x20));
    wr32(PLAYER_VY, 0);
    draw7(0x059C30, obj);
}

/* $05963E. The x toward $100 by 4 a frame, kept at $120 at the least (the other way never
 * ran). */
void Force7CentreX(uint16_t obj)
{
    if (w(obj, 0x10) == 0x100) return;
    if ((int16_t)(w(obj, 0x10) - 0x100) >= 0) {
        addw(O(obj, 0x10), -4);
        if ((int16_t)(w(obj, 0x10) - 0x120) >= 0) return;
        setw(obj, 0x10, 0x120);
        return;
    }
    addw(O(obj, 0x10), 4);    /* never ran */
    if ((int16_t)(w(obj, 0x10) - 0x120) >= 0) setw(obj, 0x10, 0x120);
}

/* $05966A. The y toward $100 by 2 a frame. */
void Force7CentreY(uint16_t obj)
{
    if (w(obj, 0x14) == 0x100) return;
    if ((int16_t)(w(obj, 0x14) - 0x100) >= 0) {
        addw(O(obj, 0x14), -2);
        if ((int16_t)(w(obj, 0x14) - 0x100) >= 0) return;
        setw(obj, 0x14, 0x100);    /* never ran */
        return;
    }
    addw(O(obj, 0x14), 2);    /* never ran */
    if ((int16_t)(w(obj, 0x14) - 0x100) >= 0) setw(obj, 0x14, 0x100);
}

/* $0596CC. State $1A, pulling away, the x speed up by $1000, the fall down by $1000, the
 * angle back by 8 to 0 (the script at $59C42), then the target ($160, $F0), the boxes (the
 * list at $1BFB0), $40 frames, state $1C at once. */
void Force7State1A(uint16_t obj)
{
    addl(O(obj, 0x18), 0x1000);
    addl(O(obj, 0x1C), (uint32_t)-0x1000);
    addw(O(obj, 0x56), -8);
    if ((int16_t)w(obj, 0x56) >= 0) {
        draw7(0x059C42, obj);
        return;
    }
    next_state(obj);
    setw(obj, 0x3BC, 0x160);
    setw(obj, 0x3BE, 0xF0);
    ObjectsBoxes(0x01BFB0);
    setw(obj, 0x11C, 0x40);
    Force7State1C(obj);
}

/* (loc_5975E) At rest, the target ($160, $F0), a random $10-$4F frames, state 4 at once. */
static void rest(uint16_t obj)
{
    setw(obj, 0x3BC, 0x160);
    setw(obj, 0x3BE, 0xF0);
    setw(obj, 0x11C, (uint16_t)((rd16(v_random) & 0x3F) + 0x10));
    Force7State04(obj);
}

/* (loc_5974A) Resting, state 4 from the script's start, at rest. */
static void rest_start(uint16_t obj)
{
    setw(obj, 4, 4);
    wr8(O(obj, 0x23E), 0);
    script_restart(obj);
    rest(obj);
}

/* (loc_59738) Resting again, the charge's wait $60 ($40 above the easiest setting), resting. */
static void rest_again(uint16_t obj)
{
    setw(obj, 0x11E, 0x60);
    if (rd16(v_difficulty)) setw(obj, 0x11E, 0x40);
    rest_start(obj);
}

/* $059710. State $1C, the frames down, seeking y (the script at $59C42), then the flash flags
 * cleared, the timer on, at rest (state 4). */
void Force7State1C(uint16_t obj)
{
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) >= 0) {
        Force7SeekY(obj);
        draw7(0x059C42, obj);
        return;
    }
    wr8(v_flashFlags, 0);
    clr8(v_timerStop, 0);
    setw(obj, 4, 4);
    rest(obj);
}

/* (loc_597C2) The charge, state 6 from the script's start, rightward at 2.75, state 6 at
 * once. */
static void charge_start(uint16_t obj)
{
    setw(obj, 4, 6);
    script_restart(obj);
    wr32(O(obj, 0x18), 0x2C000);
    Force7State06(obj);
}

/* (loc_5983C) The swoop down, state $A from the script's start, at 1.5 right and 0.75 down,
 * a sound, state $A at once. */
static void swoop_down_start(uint16_t obj)
{
    setw(obj, 4, 0xA);
    script_restart(obj);
    wr32(O(obj, 0x18), 0x18000);
    wr32(O(obj, 0x1C), 0xC000);
    QueueSoundUnless2(0xDC);
    Force7State0A(obj);
}

/* (loc_598C6) The swoop up, state $E from the script's start, at 1.5 right and 0.75 up, a
 * sound, state $E at once. */
static void swoop_up_start(uint16_t obj)
{
    setw(obj, 4, 0xE);
    script_restart(obj);
    wr32(O(obj, 0x18), 0x18000);
    wr32(O(obj, 0x1C), 0xFFFF4000u);
    QueueSoundUnless2(0xDC);
    Force7State0E(obj);
}

/* $05977A. State 4, at rest, the charge's wait down to -1, at its end, when the player is
 * moving (v_playerAction's bit 2, above the easiest setting only with the health $2858 or
 * more), the charge, else the frames down, then a swoop down or up by a random bit. Wandering
 * meanwhile, the script at $59C54. */
void Force7State04(uint16_t obj)
{
    addw(O(obj, 0x11E), -1);
    if ((int16_t)w(obj, 0x11E) < 0) {
        setw(obj, 0x11E, 0xFFFF);
        int charge = 1;
        if (rd16(v_difficulty) && (int16_t)(rd16(v_bossHealth) - 0x2858) < 0) charge = 0;
        if (charge && bit8(v_playerAction, 2)) {
            charge_start(obj);
            return;
        }
        addw(O(obj, 0x11C), -1);
        if ((int16_t)w(obj, 0x11C) < 0) {
            if (!bit8(v_random, 0)) swoop_down_start(obj);
            else swoop_up_start(obj);
            return;
        }
    }
    Force7Wander(obj);
    draw7(0x059C54, obj);
}

/* $0597DA. State 6, the charge, the x speed down by $1800 a frame (the script at $59C66),
 * the script over means state 8 with $60 frames, the target x $1D0, the script from its
 * start, a sound, state 8 at once. */
void Force7State06(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) >= 0) {
        addl(O(obj, 0x18), (uint32_t)-0x1800);
        draw7(0x059C66, obj);
        return;
    }
    next_state(obj);
    setw(obj, 0x11C, 0x60);
    setw(obj, 0x3BC, 0x1D0);
    script_restart(obj);
    QueueSoundUnless2(0xF1);
    Force7State08(obj);
}

/* $059818. State 8, the frames down (kept at $60 while the player moves), wandering with the
 * script at $59C42, then resting. */
void Force7State08(uint16_t obj)
{
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) < 0) {
        rest_start(obj);
        return;
    }
    if (bit8(v_playerAction, 2)) setw(obj, 0x11C, 0x60);
    Force7Wander(obj);
    draw7(0x059C42, obj);
}

/* $059866. State $A, the swoop down, the speeds down by $1C00 and $E00 (the script at
 * $59C6C), the script over means state $C from its start with a sound, state $C at once. */
void Force7State0A(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) >= 0) {
        addl(O(obj, 0x18), (uint32_t)-0x1C00);
        addl(O(obj, 0x1C), (uint32_t)-0xE00);
        draw7(0x059C6C, obj);
        return;
    }
    next_state(obj);
    wr8(O(obj, 0x23E), 0);
    script_restart(obj);
    QueueSoundUnless2(0xD0);
    Force7State0C(obj);
}

/* $0598A4. State $C, the script at $59C76 over means resting again, the speeds up by $1E00 and
 * $1600. */
void Force7State0C(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        rest_again(obj);
        return;
    }
    addl(O(obj, 0x18), 0x1E00);
    addl(O(obj, 0x1C), 0x1600);
    draw7(0x059C76, obj);
}

/* $0598F0. State $E, the swoop up, the x speed down by $1C00, the fall up by $1200 (the
 * script at $59C84), the script over means state $10 from its start with a sound, state $10
 * at once. */
void Force7State0E(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) >= 0) {
        addl(O(obj, 0x18), (uint32_t)-0x1C00);
        addl(O(obj, 0x1C), 0x1200);
        draw7(0x059C84, obj);
        return;
    }
    next_state(obj);
    wr8(O(obj, 0x23E), 0);
    script_restart(obj);
    QueueSoundUnless2(0xD0);
    Force7State10(obj);
}

/* $05992E. State $10, the script at $59C8E over means resting again, the x speed up by $1E00,
 * the fall down by $1600. */
void Force7State10(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        rest_again(obj);
        return;
    }
    addl(O(obj, 0x18), 0x1E00);
    addl(O(obj, 0x1C), (uint32_t)-0x1600);
    draw7(0x059C8E, obj);
}

/* $059950. Every $20 frames new random offsets -$10..$F of the target (+$41C, +$41E), then
 * the seeking. */
void Force7Wander(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 0x1F)) {
        setw(obj, 0x41E, (uint16_t)((rd8(v_random) & 0x1F) - 0x10));
        setw(obj, 0x41C, (uint16_t)((rd8(v_random) & 0x1F) - 0x10));
    }
    Force7SeekY(obj);
}

/* $05997A. The fall toward the target's y plus its offset, by $1000 a frame within -1..1,
 * then the x. */
void Force7SeekY(uint16_t obj)
{
    uint16_t d1 = (uint16_t)(w(obj, 0x3BE) + w(obj, 0x41E));
    int32_t v = (int32_t)rd32(O(obj, 0x1C));
    if ((int16_t)(w(obj, 0x14) - d1) < 0) {
        if ((int16_t)w(obj, 0x1C) < 0 || v < 0x10000) addl(O(obj, 0x1C), 0x1000);
    } else {
        if ((int16_t)w(obj, 0x1C) >= 0 || v >= (int32_t)0xFFFF0000) addl(O(obj, 0x1C), (uint32_t)-0x1000);
    }
    Force7SeekX(obj);
}

/* $0599BC. The x speed toward the target's x plus its offset, by $800 a frame within -1..1. */
void Force7SeekX(uint16_t obj)
{
    uint16_t d1 = (uint16_t)(w(obj, 0x3BC) + w(obj, 0x41C));
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if ((int16_t)(w(obj, 0x10) - d1) < 0) {
        if ((int16_t)w(obj, 0x18) < 0 || v < 0x10000) addl(O(obj, 0x18), 0x800);
        return;
    }
    if ((int16_t)w(obj, 0x18) >= 0 || v >= (int32_t)0xFFFF0000) addl(O(obj, 0x18), (uint32_t)-0x800);
}

/* swap d0, add.l d1,d0, swap d0, and.w d7,d0, the angle on by the step's integer part */
static uint16_t accumulate(uint32_t *d0, uint32_t step, uint16_t mask)
{
    *d0 = swap32(swap32(*d0) + step);
    *d0 = (*d0 & 0xFFFF0000u) | ((*d0 & 0xFFFF) & mask);
    return (uint16_t)*d0;
}

/* $059A10. The parts' angles from the values at a0, three chains of four from a byte stepped
 * by a word (over 128, with the fraction), two parts from bytes, two more chains from a byte
 * (a half turn on for the first) and the leg's three from bytes summed. */
void Force7Angles(uint16_t values, uint16_t mask, uint16_t obj)
{
    uint32_t d0, d1, d2;
    setw(obj, 0x416, 0x100);
    d0 = (uint32_t)(rd8(values) << 1);
    d1 = (uint32_t)rd16(O(values, 0x20)) << 9;
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0xB6, (uint16_t)d0);
    setw(obj, 0x116, accumulate(&d0, d1, mask));
    setw(obj, 0x176, accumulate(&d0, d1, mask));
    setw(obj, 0x1D6, accumulate(&d0, d1, mask));
    d0 = (uint32_t)(rd8(O(values, 4)) << 1);
    d1 = (uint32_t)rd16(O(values, 0x24)) << 9;
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0x236, (uint16_t)d0);
    setw(obj, 0x296, accumulate(&d0, d1, mask));
    setw(obj, 0x2F6, accumulate(&d0, d1, mask));
    setw(obj, 0x356, accumulate(&d0, d1, mask));
    setw(obj, 0x3B6, accumulate(&d0, d1, mask));
    uint16_t a = (uint16_t)((rd8(O(values, 8)) << 1) & mask);
    setw(obj, 0x476, a);
    uint16_t b = (uint16_t)(((rd8(O(values, 0xC)) << 1) + a) & mask);
    setw(obj, 0x4D6, b);
    setw(obj, 0x536, b);
    d0 = (uint32_t)((rd8(O(values, 0x10)) << 1) + b);
    d2 = (uint32_t)rd16(O(values, 0x28)) << 9;
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0x716, (uint16_t)d0);
    d0 = (d0 & 0xFFFF0000u) | (uint16_t)((uint16_t)d0 + 0x100);
    setw(obj, 0x596, accumulate(&d0, d2, mask));
    setw(obj, 0x5F6, accumulate(&d0, d2, mask));
    setw(obj, 0x656, accumulate(&d0, d2, mask));
    setw(obj, 0x6B6, accumulate(&d0, d2, mask));
    a = (uint16_t)((rd8(O(values, 0x14)) << 1) & mask);
    setw(obj, 0x776, a);
    b = (uint16_t)(((rd8(O(values, 0x18)) << 1) + a) & mask);
    setw(obj, 0x7D6, b);
    setw(obj, 0x836, b);
    d0 = (uint32_t)((rd8(O(values, 0x1C)) << 1) + b);
    d2 = (uint32_t)rd16(O(values, 0x2C)) << 9;
    reg_d2 = d2;
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0xA16, (uint16_t)d0);
    d0 = (d0 & 0xFFFF0000u) | (uint16_t)((uint16_t)d0 + 0x100);
    setw(obj, 0x896, accumulate(&d0, d2, mask));
    setw(obj, 0x8F6, accumulate(&d0, d2, mask));
    setw(obj, 0x956, accumulate(&d0, d2, mask));
    setw(obj, 0x9B6, accumulate(&d0, d2, mask));
}

/* $059B72. The script (12 angles). */
void Force7Script(uint32_t script, uint16_t obj)
{
    run_script(script, 11, Force7Tween, obj);
}

/* $059C06. The tween of the 12 values to the frame at a0 in `steps` frames. */
void Force7Tween(uint32_t frame, uint16_t steps, uint16_t obj)
{
    /* by instruction, movea.l, moveq, movea.w, move.w, jmp and AnglesTween */
    cpu_charge_insn(52 + AnglesTweenTime(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 11));
    setw(obj, 0xC, steps);
    AnglesTween(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 11);
}
