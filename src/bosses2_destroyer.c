/* Destroyer-Mk2 (stage 17's boss, object type $240, $04A84E-$04BEBB), a machine drawn in plane
 * B, whose rows ($9820 their x, $9620 their speeds, $9420 their order) are scrolled through the
 * line table at $E520, its two side pieces ($C680, $C6E0), the hatches (type $244, four from
 * $C7A0) and their shots ($248), the ring of eight pieces around it (type $258 from $C920,
 * turned by $9404 and $9408), the core ($25C at $C740) and its bombs ($260 from $CC20).
 * Alien Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u              /* words, by the angle from +0, the other axis from -$80 */
#define SIDE1 0xC680u
#define SIDE2 0xC6E0u
#define CORE 0xC740u                /* type $25C */
#define HATCHES 0xC7A0u             /* type $244, four */
#define RING 0xC920u                /* type $258, eight */
#define BOMBS 0xCC20u               /* type $260, eight */
#define RADIUS 0x9404u              /* word, the ring's radius */
#define RING_ANGLE 0x9408u          /* word (the high word of a long), the ring's angle, in $1FF */
#define RING_SPIN 0x940Cu           /* long, added to it */
#define RING_LEFT 0x9410u           /* word, the pieces of the ring left */
#define ROW_MARK 0x9414u            /* word, the x the rows are moved to */
#define PALETTE_STEP 0x9418u        /* word, the palette's cycle */
#define ATTACK 0x941Au              /* word, the attack (even, in $1E) */
#define ATTACK_STEP 0x941Cu         /* word, the attack's step */
#define BOUNCED 0x941Eu             /* word, a piece of attack 4 bounced */
#define ROW_ORDER 0x9420u           /* 256 words */
#define ROW_SPEED 0x9620u           /* 256 words */
#define ROW_X 0x9820u               /* 256 words */
#define LINES 0xE520u               /* plane B's line scroll, words, 4 bytes apart */
#define SHAKE_A 0xA010u
#define SHAKE_B 0xA014u
#define PLAYER_X 0xA410u            /* the player object's x and y */
#define PLAYER_Y 0xA414u

#define STATES 0x04A900u            /* by +4, words, each an offset from itself */

uint32_t destroyer_d1;              /* d1 as the type's routine leaves it, DestroyerParts' after */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static int16_t sine(int16_t at) { return (int16_t)rom16(SINE + (uint32_t)(int32_t)at); }
static void d2_w(uint16_t v) { reg_d2 = (reg_d2 & 0xFFFF0000u) | v; }   /* move.w ...,d2 */

/* jmp through a table of words, each an offset from itself */
static void jump(uint32_t table, uint16_t i, uint16_t obj)
{
    uint32_t at = table + i;
    call_object(at + (uint32_t)(int16_t)rom16(at), obj);
}

/* the same to routines that do not take the object */
static void jump_plain(uint32_t table, uint16_t i)
{
    uint32_t at = table + i;
    call68k(at + (uint32_t)(int16_t)rom16(at));
}

/* $04A84E. The type's routine, plane B's top rows kept still, the counter drained by +$50 every
 * 8 frames, the death when the boss's health is gone, the flash, the palette's cycle, the rows
 * placed on the lines (while bit 3 of +$4C is set), the x from line $E6E0's, then the state. */
void Destroyer(uint16_t obj)
{
    if (!w(obj, 4)) cpu_charge_insn(12 + 10 + 44);
    else {
        cpu_charge_insn(12 + 12 + 18);
        DestroyerScrollTop();
        uint32_t c = 16;
        if (bit8((uint16_t)(obj + 0x4C), 1)) c += 10;
        else if (c += 8 + 12 + 8, rd16(v_gameFrames) & 7) c += 10;
        else if (c += 8 + 12, !w(obj, 0x50)) c += 10;
        else c += 8 + 16;
        if (!bit8((uint16_t)(obj + 0x4C), 1) && !(rd16(v_gameFrames) & 7)) {
            uint16_t d = w(obj, 0x50);
            if (d) addw(v_bossCounter, (int16_t)-d);
        }
        c += 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 10;
        else c += 8 + 16 + 20 + 16 + 20;
        if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            wr8(v_flashFlags, 2);
            set8((uint16_t)(obj + 0x4C), 0);
            setw(obj, 4, 0x2A);
            set8(v_timerStop, 0);
        }
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        cpu_charge_insn(18);
        DestroyerPalette();
        /* the rows on the lines, the setup 76, 183 lines 36 each with dbf, else 26, then the x 72
         * and the state's jump 44 */
        cpu_charge_insn(bit8((uint16_t)(obj + 0x4C), 3) ? 76 + 183 * 36 + 182 * 10 + 14 + 72 + 44 : 16 + 10 + 72 + 44);
        /* d1 for the states, the last row's x when the rows are placed, otherwise FlashColours'
         * (not kept, bit 3 is only cleared in state $32, after the states that read d1) */
        if (bit8((uint16_t)(obj + 0x4C), 3)) {
            uint16_t x = (uint16_t)(0xC70 - rd16(v_camX) + 0xFF80);
            for (uint16_t i = 0; i <= 0xB6; i++) {
                destroyer_d1 = rd16((uint16_t)(ROW_X + 0x90 + 2 * i));     /* FlashColours' d1 had 0 above */
                wr16((uint16_t)(LINES + 4 * i), (uint16_t)(x + destroyer_d1));
            }
        }
        setw(obj, 0x10, (uint16_t)(rd16(0xE6E0) + 0xC0));
        setw(obj, 0x4E, (uint16_t)(w(obj, 0x10) + rd16(v_camX)));
    }
    jump(STATES, w(obj, 4), obj);
}

/* a hatch, its picture, place and attributes from the table at $4AB18 */
static void hatch(uint16_t a, uint8_t priority, uint32_t entry)
{
    wr16(a, 0x244);
    wr16((uint16_t)(a + 2), 0x4D00);
    wr8((uint16_t)(a + 0x23), 0x10);
    wr16((uint16_t)(a + 0x26), 0x96);
    wr8((uint16_t)(a + 0x20), priority);
    wr32((uint16_t)(a + 8), 0x0EC2AA);
    wr16((uint16_t)(a + 0x4E), rom16(entry));
    wr16((uint16_t)(a + 0x4A), rom16(entry + 2));
    wr16((uint16_t)(a + 0x4C), rom16(entry + 4));
    wr16((uint16_t)(a + 0xE), rom16(entry + 6));
}

/* a side piece, hurt by the player, its boxes and its offset in y */
static void side(uint16_t a, uint32_t box1, uint32_t box2, uint16_t dy)
{
    wr16(a, 0x10);
    wr16((uint16_t)(a + 2), 0xD00);
    wr8((uint16_t)(a + 0x23), 0x10);
    wr16((uint16_t)(a + 0x26), 0x96);
    wr8((uint16_t)(a + 0x23), 0x10);
    wr32((uint16_t)(a + 0x2C), box1);
    wr32((uint16_t)(a + 0x28), box2);
    wr16((uint16_t)(a + 0x4C), dy);
}

/* $04A938. State 0, when the job list is done, the rows cleared, every object but this one and
 * type $3DC cleared, the boss placed with its parts. */
void DestroyerInit(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    next_state(obj);
    wr32(RADIUS, 0);
    wr32(RING_ANGLE, 0);
    wr32(RING_SPIN, 0);
    wr16(PALETTE_STEP, 0);
    for (uint16_t i = 0; i < 0x200; i += 4) {
        wr32((uint16_t)(ROW_X + i), 0);
        wr32((uint16_t)(ROW_SPEED + i), 0);
    }
    wr8(0xA420, 4);
    set8((uint16_t)(obj + 0x4C), 3);
    ClearObjectsBut(0x240, 0x3DC);
    setw(obj, 0x10, (uint16_t)(0xC0 - rd16(v_camX)));
    setw(obj, 0x14, 0x118);
    wr8(v_scrollModeB, 4);
    wr8(v_scrollModeA, 1);
    for (uint16_t i = 0; i <= 0xB7; i++) wr16((uint16_t)(LINES + 4 * i), 0xFF80);
    wr8((uint16_t)(obj + 0x20), 0x40);
    setw(obj, 2, 0x100);
    wr8((uint16_t)(obj + 0x23), 0x88);
    setw(obj, 0x26, 0x96);
    wr32((uint16_t)(obj + 0x2C), 0xF808E818);
    wr32((uint16_t)(obj + 0x28), 0xF40CE020);
    setw(obj, 0x24, 0x1C);
    wr16(RING_LEFT, 8);
    wr16(CORE, 0x25C);
    wr8(CORE + 0x23, 0x10);
    wr16(CORE + 2, 0xD00);
    side(SIDE1, 0x0028E020, 0x0034D030, 0xFFC0);
    side(SIDE2, 0xD800E020, 0xCC00D030, 0x40);
    uint8_t priority = rd8((uint16_t)(obj + 0x20));
    for (uint16_t i = 0; i < 4; i++) hatch((uint16_t)(HATCHES + 0x60 * i), priority, 0x04AB18 + 8 * i);
    wr16(RADIUS, 0xD0);
    uint16_t a = RING, angle = 0;
    for (uint16_t i = 0; i < 8; i++, a += 0x60, angle += 0x40) {
        wr16(a, 0x258);
        wr16((uint16_t)(a + 2), 0xCD00);
        wr8((uint16_t)(a + 0x23), 0x18);
        wr16((uint16_t)(a + 0x26), 0x28);
        wr32((uint16_t)(a + 0x2C), 0xF808F808);
        wr32((uint16_t)(a + 0x28), 0xF010F010);
        wr16((uint16_t)(a + 0x24), 0x30);
        wr8((uint16_t)(a + 0x20), priority);
        wr32((uint16_t)(a + 8), 0x0EC2D4);
        wr16((uint16_t)(a + 0xE), 0xEB00);
        wr16((uint16_t)(a + 0x4C), angle);
    }
}

/* $04AB38. State 2. */
void DestroyerState02(uint16_t obj)
{
    wr8(0xF7E7, 3);
    next_state(obj);
}

/* $04AB44. State 4, the machine's chunks (the list at $4AB56). */
void DestroyerState04(uint16_t obj)
{
    next_state(obj);
    DrawChunksByColumn(0x04AB56);
}

/* $04AB70. State 6, the ring spun, the rows in order, $80 frames. */
void DestroyerState06(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    wr16(RING_SPIN, 8);
    DestroyerParts(obj);
    DestroyerRowOrder();
    setw(obj, 0x48, 0x80);
    next_state(obj);
}

/* $04AB90. State 8, the rows shuffled, the machine flickering, for +$48 frames. */
void DestroyerState08(uint16_t obj)
{
    DestroyerShuffle();
    DestroyerShuffle();
    DestroyerShuffle();
    DestroyerShuffle();
    DestroyerTint(rd16(v_random) & 0xE);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x4A, 0);
    next_state(obj);
    QueueSoundUnless2(0x5B);
}

/* $04ABC6. State $A, the rows, four a frame in the shuffled order, moved to $E0. */
void DestroyerState0A(uint16_t obj)
{
    DestroyerParts(obj);
    DestroyerTint(rd16(v_random) & 0xE);
    DestroyerMark(0xE0, obj);
    addw((uint16_t)(obj + 0x4A), 4);
    if (w(obj, 0x4A) != 0x100) return;
    next_state(obj);
    setw(obj, 0x48, 0x80);
    DestroyerTint(0);
}

/* $04ABFC. State $C, +$48 frames, then 16. */
void DestroyerState0C(uint16_t obj)
{
    DestroyerParts(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04AC12. State $E, +$48 frames, then hurting and the boss's message. */
void DestroyerState0E(uint16_t obj)
{
    DestroyerParts(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    DestroyerHarm(obj);
    MessageStart(3);
    next_state(obj);
}

/* $04AC30. The boss, its sides and the 12 objects from $C7A0 hurt the player. */
void DestroyerHarm(uint16_t obj)
{
    wr8((uint16_t)(obj + 0x21), 0xD0);
    wr8(SIDE1 + 0x21, 0xC0);
    wr8(SIDE2 + 0x21, 0xC0);
    for (uint16_t i = 0; i < 12; i++) wr8((uint16_t)(HATCHES + 0x60 * i + 0x21), 0xC0);
}

/* $04AC5A. They no longer do. */
void DestroyerHarmless(uint16_t obj)
{
    wr8((uint16_t)(obj + 0x21), 0);
    wr8(SIDE1 + 0x21, 0);
    wr8(SIDE2 + 0x21, 0);
    for (uint16_t i = 0; i < 12; i++) wr8((uint16_t)(HATCHES + 0x60 * i + 0x21), 0);
}

/* $04AC7C. State $10, when the stage's timer is out, the camera's least x back by $A0, the
 * flash cleared, the 9 objects from $C920 with kind 8. */
void DestroyerState10(uint16_t obj)
{
    DestroyerParts(obj);
    if (rd16(v_stageTimer)) return;
    next_state(obj);
    addw(v_camMinX, -0xA0);
    wr8(v_flashFlags, 0);
    for (uint16_t i = 0; i < 9; i++) wr8((uint16_t)(RING + 0x60 * i + 0x23), 8);
}

/* $04ACAC. State $12, every other time the ring closes in (state $14, the same frame), else
 * state $20. */
void DestroyerState12(uint16_t obj)
{
    DestroyerParts(obj);
    setw(obj, 0x54, w(obj, 0x54) ^ 1);
    if (!w(obj, 0x54)) {
        setw(obj, 4, 0x20);
        return;
    }
    next_state(obj);
    DestroyerState14(obj);
}

/* $04ACC4. State $14, the ring blinking, closing in by 4 to below $60, then hidden, the rows in
 * order, harmless, $40 frames. */
void DestroyerState14(uint16_t obj)
{
    DestroyerParts(obj);
    DestroyerRingBlink();
    addw(RADIUS, -4);
    if (rd16(RADIUS) >= 0x60) return;
    DestroyerRingHide();
    DestroyerRowOrder();
    DestroyerHarmless(obj);
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04ACEA. The rows' order, $FF down to 0. */
void DestroyerRowOrder(void)
{
    uint16_t a = ROW_ORDER;
    for (int16_t i = 0xFF; i >= 0; i--, a += 2) wr16(a, (uint16_t)i);
}

/* $04ACFA. The ring's pieces blink. */
void DestroyerRingBlink(void)
{
    for (uint16_t i = 0; i < 8; i++) wr16((uint16_t)(RING + 0x60 * i + 2), rd16((uint16_t)(RING + 0x60 * i + 2)) ^ 0x8000);
}

/* $04AD12. The ring's pieces hidden and harmless. */
void DestroyerRingHide(void)
{
    for (uint16_t i = 0; i < 8; i++) {
        uint16_t a = (uint16_t)(RING + 0x60 * i);
        wr16((uint16_t)(a + 2), rd16((uint16_t)(a + 2)) & 0x7FFF);
        wr8((uint16_t)(a + 0x21), 0);
    }
}

/* $04AD2E. The ring's pieces shown and hurting. */
void DestroyerRingShow(void)
{
    for (uint16_t i = 0; i < 8; i++) {
        uint16_t a = (uint16_t)(RING + 0x60 * i);
        wr16((uint16_t)(a + 2), rd16((uint16_t)(a + 2)) | 0x8000);
        wr8((uint16_t)(a + 0x21), 0x80);
    }
}

/* $04AD4C. State $16, when the four hatches are shut, the rows shuffled and flickering for +$48
 * frames (a sound at $40). */
void DestroyerState16(uint16_t obj)
{
    cpu_charge_insn(18);
    DestroyerParts(obj);
    static const uint16_t hatch[4] = { 4, 0x64, 0xC4, 0x124 };
    for (int k = 0; k < 4; k++) {
        if (rd16((uint16_t)(HATCHES + hatch[k]))) {
            cpu_charge_insn(k * (12 + 8) + 12 + 10 + 16);
            return;
        }
    }
    cpu_charge_insn(4 * (12 + 8));
    for (int k = 0; k < 4; k++) {
        cpu_charge_insn(18);
        DestroyerShuffle();
    }
    cpu_charge_insn(12 + 8 + 18);
    DestroyerTint(rd16(v_random) & 0xE);
    cpu_charge_insn(16);
    if (w(obj, 0x48) == 0x40) {
        cpu_charge_insn(8 + 4 + 20);
        QueueSoundUnless2(0xE6);
    } else {
        cpu_charge_insn(10);
    }
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 16 + 16 + 16);
    setw(obj, 0x4A, 0);
    next_state(obj);
}

/* $04AD9E. Two random entries of the rows' order swapped. */
void DestroyerShuffle(void)
{
    Random();
    uint16_t i = (uint16_t)((rd16(v_random) & 0xFF) * 2);
    uint16_t j = (uint16_t)((rd16(0xFF0A) & 0xFF) * 2);
    uint16_t t = rd16((uint16_t)(ROW_ORDER + i));
    wr16((uint16_t)(ROW_ORDER + i), rd16((uint16_t)(ROW_ORDER + j)));
    wr16((uint16_t)(ROW_ORDER + j), t);
    d2_w(t);
}

/* $04ADCC. Palette line 1's colours tinted by d0. */
void DestroyerTint(uint16_t level)
{
    DestroyerTintWith(level, 0x7000);
}

/* $04ADD0. The same, which colours by d7. */
void DestroyerTintWith(uint16_t level, uint16_t which)
{
    TintColours(level, 0xF, which, 0xE360);
}

/* $04ADE0. Four rows, from +$4A in the order, moved to d0 and stopped. */
void DestroyerMark(uint16_t x, uint16_t obj)
{
    uint16_t at = (uint16_t)(w(obj, 0x4A) * 2);
    for (int i = 0; i < 4; i++, at += 2) {
        uint16_t row = (uint16_t)(rd16((uint16_t)(ROW_ORDER + at)) * 2);
        wr16((uint16_t)(ROW_X + row), x);
        wr16((uint16_t)(ROW_SPEED + row), 0);
        d2_w(row);
    }
    cpu_charge_insn(8 + 8 + 8 + 12 + 4 + 8 + 4 * (14 + 4 + 14 + 18 + 4 + 10) + 4 + 16);
}

/* $04AE0C. Four rows, from +$4A in the order, set moving (-1, 1, -1, 1). */
void DestroyerPush(uint16_t obj)
{
    uint16_t at = (uint16_t)(w(obj, 0x4A) * 2);
    for (int16_t k = 3; k >= 0; k--, at += 2) {
        uint16_t row = (uint16_t)(rd16((uint16_t)(ROW_ORDER + at)) * 2);
        wr16((uint16_t)(ROW_SPEED + row), (k & 1) ? 0xFFFF : 1);
        d2_w(row);
    }
    cpu_charge_insn(8 + 8 + 12 + 4 + 8 + 4 * (14 + 4 + 4 + 8 + 4 + 10) + 2 * (8 + 18 + 10) + 2 * (10 + 18) + 4 + 16);
}

/* $04AE42. 255 rows moved by their speeds, a negative speed grows by 1 each frame. */
void DestroyerRowsMove(void)
{
    uint32_t c = 8 + 8 + 8 + 4 + 16;   /* the last dbf's 4 and rts */
    for (uint16_t i = 0; i < 0x1FE; i += 2) {
        uint16_t s = rd16((uint16_t)(ROW_SPEED + i));
        c += 8 + 8 + 8 + 10 + (!s ? 10 : 8 + 8 + 12 + 8 + ((int16_t)s < 0 ? 10 : 8 + 12) + 12);
        if (!s) continue;
        addw((uint16_t)(ROW_X + i), (int16_t)s);
        if ((int16_t)rd16((uint16_t)(ROW_SPEED + i)) >= 0) addw((uint16_t)(ROW_SPEED + i), 1);
        addw((uint16_t)(ROW_SPEED + i), -1);
    }
    cpu_charge_insn(c);
}

/* $04AE68. State $18, the next of the patterns at $4AE9C (the tint's colours), the mark -$20. */
void DestroyerState18(uint16_t obj)
{
    DestroyerParts(obj);
    uint16_t i = w(obj, 0x56);
    wr16(ROW_MARK, 0xFFE0);
    setw(obj, 0x48, rom16(0x04AE9C + i));
    setw(obj, 0x56, (uint16_t)((w(obj, 0x56) + 2) & 0xE));
    next_state(obj);
}

/* the end of states $1A and $1C, four rows on, at $100 the next state */
static void rows_tail(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4A), 4);
    if (w(obj, 0x4A) != 0x100) {
        cpu_charge_insn(16 + 16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 16 + 8 + 16 + 16 + 16);
    setw(obj, 0x4A, 0);
    next_state(obj);
}

/* $04AEAC. State $1A, the rows set moving, four a frame. */
void DestroyerState1A(uint16_t obj)
{
    cpu_charge_insn(18);
    DestroyerParts(obj);
    cpu_charge_insn(18);
    DestroyerRowsMove();
    cpu_charge_insn(12 + 8 + 12 + 18);
    DestroyerTintWith(rd16(v_gameFrames) & 0xE, w(obj, 0x48));
    cpu_charge_insn(18);
    DestroyerPush(obj);
    rows_tail(obj);
}

/* $04AEDE. State $1C, the rows moved to the mark, four a frame. */
void DestroyerState1C(uint16_t obj)
{
    cpu_charge_insn(18);
    DestroyerParts(obj);
    cpu_charge_insn(18);
    DestroyerRowsMove();
    cpu_charge_insn(12 + 8 + 12 + 18);
    DestroyerTintWith(rd16(v_gameFrames) & 0xE, w(obj, 0x48));
    cpu_charge_insn(12 + 18);
    DestroyerMark(rd16(ROW_MARK), obj);
    rows_tail(obj);
}

/* $04AF14. State $1E, the ring blinking, opening by 4 to $D0, then shown, hurting, state $12. */
void DestroyerState1E(uint16_t obj)
{
    cpu_charge_insn(18);
    DestroyerParts(obj);
    cpu_charge_insn(12 + 8 + 18);
    DestroyerTint(rd16(v_gameFrames) & 0xE);
    cpu_charge_insn(18);
    DestroyerRingBlink();
    addw(RADIUS, 4);
    if (rd16(RADIUS) != 0xD0) {
        cpu_charge_insn(16 + 16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 16 + 8 + 18);
    DestroyerRingShow();
    cpu_charge_insn(4 + 18);
    DestroyerTint(0);
    cpu_charge_insn(18);
    DestroyerHarm(obj);
    cpu_charge_insn(16 + 16);
    setw(obj, 4, 0x12);
}

/* $04AF4A. State $20. */
void DestroyerState20(uint16_t obj)
{
    setw(obj, 0x1C, 0);
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04AF5A. State $22, the rows rise (by the table at $4AFBE, less on the wave's way down) until
 * the angle +$1C turns round, then the next attack. Rows too high, state $12. */
void DestroyerState22(uint16_t obj)
{
    DestroyerParts(obj);
    addw((uint16_t)(obj + 0x1C), -0x10);
    uint16_t angle = w(obj, 0x1C) & 0x1FE;
    if (!angle) {
        next_state(obj);
        wr16(ATTACK_STEP, 0);
        wr16(ATTACK, (uint16_t)((rd16(ATTACK) + 2) & 0x1E));
        setw(obj, 0x48, (uint16_t)(rd16(v_playerX) - w(obj, 0x10)));
        return;
    }
    uint16_t i = (uint16_t)(rd16(RING_LEFT) * 2);
    uint16_t up = rom16(0x04AFBE + i);
    int16_t c = sine((int16_t)(angle - 0x80));
    if (c < 0) {
        d2_w(rom16(0x04AFD0 + i));
        uint32_t d = (uint32_t)(int32_t)c << (rom16(0x04AFD0 + i) & 63);
        up = (uint16_t)(up + (uint16_t)(d >> 16));
    }
    if (DestroyerRaise(up)) setw(obj, 4, 0x12);
}

/* $04AFE2. State $24, the attack's routine (the tables at $4AFFC and $4B026, by $941A, the
 * second when the player was to the left). */
void DestroyerState24(uint16_t obj)
{
    DestroyerParts(obj);
    jump((int16_t)w(obj, 0x48) < 0 ? 0x04B026 : 0x04AFFC, rd16(ATTACK), obj);
}

/* $04B046. The next state. */
void DestroyerNext(uint16_t obj)
{
    next_state(obj);
}

/* $04B04C. Attack, the hatches open toward the player (the steps at $4B058). */
void DestroyerHatchesAttack(uint16_t obj)
{
    jump(0x04B058, rd16(ATTACK_STEP), obj);
}

/* $04B060. The upper hatch on the player's side opens, 32 frames. */
void DestroyerHatches0(uint16_t obj)
{
    addw(ATTACK_STEP, 2);
    DestroyerOpen((int16_t)rd16(v_playerX) > (int16_t)w(obj, 0x10) ? 0xC800 : 0xC7A0);
    setw(obj, 0x48, 0x20);
}

/* $04B084. Then the lower one, $40 frames. */
void DestroyerHatches1(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    addw(ATTACK_STEP, 2);
    DestroyerOpen((int16_t)rd16(v_playerX) > (int16_t)w(obj, 0x10) ? 0xC8C0 : 0xC860);
    setw(obj, 0x48, 0x40);
}

/* $04B0AE. Then both on the player's side. */
void DestroyerHatches2(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    addw(ATTACK_STEP, 2);
    if ((int16_t)rd16(v_playerX) > (int16_t)w(obj, 0x10)) {
        DestroyerOpen(0xC800);
        DestroyerOpen(0xC8C0);
        return;
    }
    DestroyerOpen(0xC7A0);
    DestroyerOpen(0xC860);
}

/* $04B0E6. Attack, the core's bombs (the steps at $4B0F2). */
void DestroyerCoreAttack(uint16_t obj)
{
    jump(0x04B0F2, rd16(ATTACK_STEP), obj);
}

/* $04B0F8. The core called (a5, the boss, is not used). */
void DestroyerCore0(uint16_t obj)
{
    (void)obj;
    DestroyerOpenCore();
    addw(ATTACK_STEP, 2);
}

/* $04B102. The next step (a5, the boss, is not used). */
void DestroyerStepNext(uint16_t obj)
{
    (void)obj;
    addw(ATTACK_STEP, 2);
}

/* $04B108. Attack, a fan of shots (the steps at $4B114). */
void DestroyerFanAttack(uint16_t obj)
{
    jump(0x04B114, rd16(ATTACK_STEP), obj);
}

/* $04B118. The fan's start, $30 to the player's side, angle $1E0 or $120, 5 shots. */
void DestroyerFan0(uint16_t obj)
{
    if ((int16_t)(rd16(v_playerX) - w(obj, 0x10)) >= 0) {
        setw(obj, 0x58, 0x30);
        setw(obj, 0x5A, 0x1E0);
    } else {
        setw(obj, 0x58, 0xFFD0);
        setw(obj, 0x5A, 0x120);
    }
    setw(obj, 0x58, (uint16_t)(w(obj, 0x58) + w(obj, 0x10)));
    setw(obj, 0x5C, 5);
    addw(ATTACK_STEP, 2);
}

/* The N flag DescribedShotAt(4, ...) returns, its last instruction's, the x speed's sign (the
 * sine of the angle times $A) when a slot was free, else FreeSlot28Down's last type read. */
static int shot_n(uint16_t angle)
{
    for (uint16_t a = 0xD9A0; a >= 0xCF80; a -= 0x60)
        if (!rd16(a)) return sine((int16_t)angle) < 0;
    return (rd16(0xCF80) & 0x8000) != 0;
}

/* $04B150. A shot of the fan (DescribedShotAt's kind 4) at angle +$5A, the angle turned by $10,
 * back when the 68k's N flag is set (btst leaves DescribedShotAt's, see shot_n). After 5, a
 * sound and the next state. */
void DestroyerFan1(uint16_t obj)
{
    uint16_t angle = w(obj, 0x5A) & 0x1FE;
    int n = shot_n(angle);
    d2_w(0x8004);
    DescribedShotAt(4, 0x8004, w(obj, 0x58), w(obj, 0x14), angle);
    if (n) setw(obj, 0x5A, (uint16_t)(w(obj, 0x5A) - 0x10));
    else setw(obj, 0x5A, (uint16_t)(w(obj, 0x5A) + 0x10));
    addw((uint16_t)(obj + 0x5C), -1);
    if (w(obj, 0x5C)) return;
    QueueSoundUnless2(0xE9);
    DestroyerNext(obj);
}

/* $04B19A. Attack, pieces dropped, three (the steps at $4B1A6). */
void DestroyerDropAttack(uint16_t obj)
{
    jump(0x04B1A6, rd16(ATTACK_STEP), obj);
}

/* a piece of the ring (type $258) launched from the boss, way +$46, d1's priority */
static void launch(uint16_t a, uint16_t way, uint16_t arg, uint16_t obj)
{
    wr16(a, 0x258);
    wr16((uint16_t)(a + 2), 0xCD00);
    wr8((uint16_t)(a + 0x23), 0x10);
    wr16((uint16_t)(a + 0x26), 0x28);
    wr8((uint16_t)(a + 0x21), 0xC0);
    wr32((uint16_t)(a + 0x2C), 0xF808FE02);
    wr32((uint16_t)(a + 0x28), 0xF010F010);
    wr16((uint16_t)(a + 0x24), 0x30);
    wr8((uint16_t)(a + 0x20), (uint8_t)destroyer_d1);
    wr32((uint16_t)(a + 8), 0x0EC2D4);
    wr16((uint16_t)(a + 0xE), 0xEB00);
    wr16((uint16_t)(a + 0x4C), 0);
    wr16((uint16_t)(a + 0x46), way);
    wr16((uint16_t)(a + 0x44), arg);
    wr16((uint16_t)(a + 0x10), w(obj, 0x10));
    wr16((uint16_t)(a + 0x14), w(obj, 0x14));
}

/* $04B1AC. Three to drop, then the first (DestroyerDrop1). */
void DestroyerDrop0(uint16_t obj)
{
    setw(obj, 0x4A, 3);
    addw(ATTACK_STEP, 2);
    DestroyerDrop1(obj);
}

/* $04B1B6. A piece dropped (way 2, +$4A in +$44), its priority d1's, $40 frames. */
void DestroyerDrop1(uint16_t obj)
{
    uint16_t a0, type;
    if (FreeSlot28Down(&a0, &type)) launch(a0, 2, w(obj, 0x4A), obj);
    setw(obj, 0x48, 0x40);
    addw(ATTACK_STEP, 2);
}

/* $04B22A. +$48 frames, then the next (+$4A counts them), or the next state. */
void DestroyerDrop2(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    addw((uint16_t)(obj + 0x4A), -1);
    if (!w(obj, 0x4A)) {
        DestroyerNext(obj);
        return;
    }
    addw(ATTACK_STEP, -2);
}

/* $04B23E. Attack, five pieces thrown (the steps at $4B24A). */
void DestroyerThrowAttack(uint16_t obj)
{
    jump(0x04B24A, rd16(ATTACK_STEP), obj);
}

/* $04B24E. Five pieces (way 4) with the speeds in y at $4B2CE, their priority d1's. */
void DestroyerThrow0(uint16_t obj)
{
    uint16_t k = 0;
    for (int i = 0; i < 5; i++) {
        uint16_t a0, type;
        if (!FreeSlot28Down(&a0, &type)) continue;
        launch(a0, 4, rom16(0x04B2CE + k), obj);
        k += 2;
    }
    wr16(BOUNCED, 0);
    addw(ATTACK_STEP, 2);
}

/* $04B2E2. State $26, $40 frames. */
void DestroyerState26(uint16_t obj)
{
    DestroyerParts(obj);
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04B2F2. State $28, +$48 frames, then state $22. */
void DestroyerState28(uint16_t obj)
{
    DestroyerParts(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) setw(obj, 4, 0x22);
}

/* $04B304. State $2A, the death, when the hatches and the core are still, harmless, $100
 * frames. */
void DestroyerState2A(uint16_t obj)
{
    DestroyerParts(obj);
    if (rd16(HATCHES + 4) || rd16(HATCHES + 0x64) || rd16(HATCHES + 0xC4) || rd16(HATCHES + 0x124) || rd16(CORE + 4)) return;
    DestroyerHarmless(obj);
    setw(obj, 0x48, 0x100);
    next_state(obj);
}

/* $04B336. State $2C, sparks for +$48 frames. */
void DestroyerState2C(uint16_t obj)
{
    DestroyerSparks(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) next_state(obj);
}

/* $04B378. The palette tinted by +$48 (even, up to $E). */
void DestroyerFade(uint16_t obj)
{
    TintColours(w(obj, 0x48) & 0xE, 0x3F, 0xE000, v_palette);
}

/* $04B348. State $2E, tinted up to level $F, then chunks cleared (the list at $4B366). */
void DestroyerState2E(uint16_t obj)
{
    DestroyerFade(obj);
    addw((uint16_t)(obj + 0x48), 1);
    if (w(obj, 0x48) != 0xF) return;
    next_state(obj);
    DrawChunksByColumn(0x04B366);
}

/* $04B394. State $30, chunks cleared (the list at $4B3A6). */
void DestroyerState30(uint16_t obj)
{
    DestroyerFade(obj);
    next_state(obj);
    DrawChunksByColumn(0x04B3A6);
}

/* $04B3B6. State $32, the scroll modes off, the rows no longer placed. */
void DestroyerState32(uint16_t obj)
{
    DestroyerFade(obj);
    wr8(0xF7E7, 0);
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    clr8((uint16_t)(obj + 0x4C), 3);
    next_state(obj);
}

/* $04B3D0. State $34, every object but this one and type $3DC cleared, plane A's mode 4. */
void DestroyerState34(uint16_t obj)
{
    DestroyerFade(obj);
    ClearObjectsBut(0x240, 0x3DC);
    wr8(v_scrollModeA, 4);
    next_state(obj);
}

/* $04B3EC. State $36, tinted back down, then the boss deleted. */
void DestroyerState36(uint16_t obj)
{
    DestroyerFade(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    wr16(obj, 0);
    next_state(obj);
}

/* $04B3FC. The core called. */
void DestroyerOpenCore(void)
{
    DestroyerOpen(CORE);
}

/* $04B400. An object (a0) called, state 2 when it is at 0. */
void DestroyerOpen(uint16_t a0)
{
    if (!rd16((uint16_t)(a0 + 4))) addw((uint16_t)(a0 + 4), 2);
}

/* $04B470. Every row up by d0 while the first is above $110, 0, else 1. */
uint16_t DestroyerRaise(uint16_t up)
{
    if ((int16_t)rd16(ROW_X) >= 0x110) {
        cpu_charge_insn(16 + 10 + 8 + 16);
        return 1;
    }
    for (uint16_t i = 0; i < 0x1FE; i += 2) addw((uint16_t)(ROW_X + i), (int16_t)up);
    cpu_charge_insn(16 + 8 + 8 + 8 + 255 * (12 + 10) + 4 + 4 + 16);
    return 0;
}

/* ---- the hatches (type $244) ---- */

/* $04B490. A hatch, the state's routine (the table at $4B49C, state 0 waits). */
void DestroyerHatch(uint16_t obj)
{
    jump(0x04B49C, w(obj, 4), obj);
}

/* $04B4B2. Hatch state 2, when its neighbour (the table at $4B51C) is shut, shown, its cells
 * (by +$4E, the routines at $4B4DC). */
void DestroyerHatchOpen(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    uint16_t i = w(obj, 0x4E);
    if (rd16((uint16_t)(rom16(0x04B51C + i) + 4))) return;
    next_state(obj);
    setw(obj, 2, w(obj, 2) | 0x8000);
    jump_plain(0x04B4DC, i);
}

/* $04B4E4-$04B50E. The four hatches' open cells. */
void DestroyerCells0(void) { QueueCells4(0x44804001); }
void DestroyerCells1(void) { QueueCells4(0x44984001); }
void DestroyerCells2(void) { QueueCells4(0x4C804001); }
void DestroyerCells3(void) { QueueCells4(0x4C984001); }

/* $04B524. Hatch state 4, its picture, 4 frames. */
void DestroyerHatchShow(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr32((uint16_t)(obj + 8), 0x0EC2B6);
    setw(obj, 0x48, 4);
    next_state(obj);
}

/* $04B540. Hatch state 6, then a shot (type $248) out of it, by the tables at $4B5DE-$4B5F6,
 * $18 frames ($C above the easiest). */
void DestroyerHatchShoot(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    next_state(obj);
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    wr16(a0, 0x248);
    wr8((uint16_t)(a0 + 0x21), 0x40);
    wr8((uint16_t)(a0 + 0x23), 0x10);
    wr32((uint16_t)(a0 + 0x2C), 0xFC04D42C);
    wr16((uint16_t)(a0 + 0x26), 0x100);
    wr16((uint16_t)(a0 + 2), 0xCD00);
    wr32((uint16_t)(a0 + 8), 0x0EC292);
    wr16((uint16_t)(a0 + 0xE), 0x4300);
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr32((uint16_t)(a0 + 0x10), rd32((uint16_t)(obj + 0x10)));
    wr32((uint16_t)(a0 + 0x14), rd32((uint16_t)(obj + 0x14)));
    uint16_t i = w(obj, 0x4E);
    addw((uint16_t)(a0 + 0x10), (int16_t)rom16(0x04B5DE + i));
    addw((uint16_t)(a0 + 0x14), (int16_t)rom16(0x04B5E6 + i));
    wr16((uint16_t)(a0 + 0x4C), rom16(0x04B5EE + i));
    wr32((uint16_t)(a0 + 0x50), rom32(0x04B5F6 + 2 * i));
    uint16_t t = rd16(v_difficulty) ? 0xC : 0x18;
    setw(obj, 0x48, t);
    wr16((uint16_t)(a0 + 0x48), t);
}

/* $04B606. Hatch state 8, after +$48 frames its rows start moving (the tables at $4B632,
 * $4B642), a sound. */
void DestroyerHatchSlide(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    uint16_t i = w(obj, 0x4E);
    wr32((uint16_t)(obj + 0x58), 0);
    wr32((uint16_t)(obj + 0x50), rom32(0x04B632 + 2 * i));
    wr32((uint16_t)(obj + 0x54), rom32(0x04B642 + 2 * i));
    next_state(obj);
    QueueSoundUnless2(0xE7);
}

/* $04B652. Hatch state $A, its lines (the upper or lower block) moved by +$58 until it is back
 * at 0, then 8 frames. */
void DestroyerHatchMove(uint16_t obj)
{
    addl((uint16_t)(obj + 0x50), rd32((uint16_t)(obj + 0x54)));
    addl((uint16_t)(obj + 0x58), rd32((uint16_t)(obj + 0x50)));
    DestroyerHatchLines(w(obj, 0x58), w(obj, 0x4E) < 4 ? 0xE52C : 0xE720);
    if (rd32((uint16_t)(obj + 0x58))) return;
    setw(obj, 0x48, 8);
    next_state(obj);
}

/* $04B68C. 28 lines from a0 (4 bytes apart) at line $E6E0's x + d0. */
void DestroyerHatchLines(uint16_t x, uint16_t at)
{
    x = (uint16_t)(x + rd16(0xE6E0));
    for (int i = 0; i < 7; i++, at += 0x10) {
        wr16(at, x);
        wr16((uint16_t)(at + 4), x);
        wr16((uint16_t)(at + 8), x);
        wr16((uint16_t)(at + 0xC), x);
    }
}

/* $04B6AC. Hatch state $C, after +$48 frames shut's picture, 4 frames. */
void DestroyerHatchShut(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    wr32((uint16_t)(obj + 8), 0x0EC2AA);
    setw(obj, 0x48, 4);
    next_state(obj);
}

/* $04B6C6. Hatch state $E, +$48 frames. */
void DestroyerHatchWait(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) next_state(obj);
}

/* $04B6D2. Hatch state $10, hidden, its shut cells (the routines at $4B6F0). */
void DestroyerHatchClose(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    next_state(obj);
    setw(obj, 2, w(obj, 2) & 0x7FFF);
    jump_plain(0x04B6F0, w(obj, 0x4E));
}

/* $04B6F8-$04B722. The four hatches' shut cells. */
void DestroyerShut0(void) { QueueCells4(0x448032C1); }
void DestroyerShut1(void) { QueueCells4(0x449832A1); }
void DestroyerShut2(void) { QueueCells4(0x4C8031C1); }
void DestroyerShut3(void) { QueueCells4(0x4C9831A1); }

/* $04B730. Hatch state $12, back to state 0 when the job list is done. */
void DestroyerHatchDone(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    setw(obj, 4, 0);
}

/* ---- the ring's pieces (type $258) ---- */

/* $04B73C. A piece, its way's routine (the table at $4B748 by +$46). */
void DestroyerPiece(uint16_t obj)
{
    jump(0x04B748, w(obj, 0x46), obj);
}

/* $04B74E. Way 0, in the ring, the state's routine (the table at $4B75A). */
void DestroyerPieceRing(uint16_t obj)
{
    jump(0x04B75A, w(obj, 4), obj);
}

/* $04B760. In the ring until the boss dies or the piece is destroyed (+$24 negative), then it
 * flies off away from the player, one fewer left. */
void DestroyerPieceHeld(uint16_t obj)
{
    if (rd16(0xC624) < 0x2A && (int16_t)w(obj, 0x24) >= 0) return;
    QueueSoundUnless2(0xBB);
    addw(RING_LEFT, -1);
    next_state(obj);
    setw(obj, 0x1C, 0xFFFC);
    setw(obj, 0x18, (int16_t)(rd16(PLAYER_X) - w(obj, 0x10)) < 0 ? 2 : 0xFFFE);
}

/* $04B7A0. Falling and turning, sparks every 8 frames, deleted below y $180. */
void DestroyerPieceFall(uint16_t obj)
{
    addl((uint16_t)(obj + 0x1C), 0x4000);
    addw((uint16_t)(obj + 0x4C), 0x10);
    DestroyerFrameSelf(obj, w(obj, 0x4C) & 0x1C0);
    setw(obj, 0xE, w(obj, 0xE) | 0x8000);
    if (!(rd16(v_gameFrames) & 7)) {
        uint16_t a0, type;
        if (FreeSlot28Down(&a0, &type)) {
            wr32((uint16_t)(a0 + 8), 0x0E95DC);
            wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
            wr32((uint16_t)(a0 + 0x10), rd32((uint16_t)(obj + 0x10)));
            wr32((uint16_t)(a0 + 0x14), rd32((uint16_t)(obj + 0x14)));
            Spark88(a0);
            wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8((uint16_t)(a0 + 0x20)) - 4));
            wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) | 0x8000);
        }
    }
    if (w(obj, 0x14) >= 0x180) setw(obj, 2, 0x1000);
}

/* a dropped or thrown piece hit (bit 7 of +$22), bounced back, falling if bit 4 was set too */
static int piece_hit(uint16_t obj)
{
    if (!bit8((uint16_t)(obj + 0x22), 7)) return 0;
    clr8((uint16_t)(obj + 0x22), 7);
    int fall = bit8((uint16_t)(obj + 0x22), 4);
    clr8((uint16_t)(obj + 0x22), 4);
    if (fall) wr32((uint16_t)(obj + 0x1C), 0xFFFC0000);
    return 1;
}

/* the piece knocked away, speed back, harmless, state 8 */
static void piece_away(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x18), (uint32_t)-rd32((uint16_t)(obj + 0x18)));
    wr8((uint16_t)(obj + 0x21), 0);
    setw(obj, 4, 8);
}

/* $04B80E. Way 2, dropped, knocked away when hit before state 8, the state's routine (the table
 * at $4B848). */
void DestroyerPieceDrop(uint16_t obj)
{
    if (w(obj, 4) < 8 && piece_hit(obj)) piece_away(obj);
    jump(0x04B848, w(obj, 4), obj);
}

/* $04B852. Out at x speed 4, y speed -1 or 1 by bit 0 of +$45, 20 frames. */
void DestroyerDrop0Out(uint16_t obj)
{
    next_state(obj);
    setw(obj, 0x48, 0x14);
    setw(obj, 0x18, 4);
    setw(obj, 0x1C, bit8((uint16_t)(obj + 0x45), 0) ? 1 : 0xFFFF);
}

/* $04B87A. +$48 frames, then still for 16. */
void DestroyerDrop1Stop(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x18, 0);
    setw(obj, 0x1C, 0);
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04B894. Turning for +$48 frames, then off at x speed 2. */
void DestroyerDrop2Turn(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4C), 0x10);
    DestroyerFrameSelf(obj, w(obj, 0x4C) & 0x1FE);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x18, 2);
    next_state(obj);
}

/* $04B8B8. Turning, deleted past x $1E0. */
void DestroyerPieceOff(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4C), 0x10);
    DestroyerFrameSelf(obj, w(obj, 0x4C) & 0x1FE);
    if (w(obj, 0x10) >= 0x1E0) setw(obj, 2, 0x1000);
}

/* $04B8DA. Knocked away, turning, falling, deleted below y $180. */
void DestroyerPieceKnocked(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4C), 0x10);
    DestroyerFrameSelf(obj, w(obj, 0x4C) & 0x1FE);
    addl((uint16_t)(obj + 0x1C), 0x4000);
    if ((int16_t)w(obj, 0x14) >= 0x180) setw(obj, 2, 0x1000);
}

/* $04B904. Way 4, thrown, when one of the five is hit (or one was, $941E) before state 8, its
 * y speed +$44 (or the hit's fall) and knocked away, the state's routine (the table at $4B952). */
void DestroyerPieceThrown(uint16_t obj)
{
    if (w(obj, 4) < 8) {
        if (rd16(BOUNCED)) {
            setw(obj, 0x1C, w(obj, 0x44));
            wr16(BOUNCED, 1);
            piece_away(obj);
        } else if (piece_hit(obj)) {
            wr16(BOUNCED, 1);
            piece_away(obj);
        }
    }
    jump(0x04B952, w(obj, 4), obj);
}

/* $04B95C. Out at x speed 4, 20 frames. */
void DestroyerThrow0Out(uint16_t obj)
{
    next_state(obj);
    setw(obj, 0x48, 0x14);
    setw(obj, 0x18, 4);
}

/* $04B96E. +$48 frames, then still for 16. */
void DestroyerThrow1Stop(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x18, 0);
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04B984. Turning and moving in y by +$44 for +$48 frames, then off at x speed 2. */
void DestroyerThrow2Spread(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4C), 0x10);
    DestroyerFrameSelf(obj, w(obj, 0x4C) & 0x1FE);
    addw((uint16_t)(obj + 0x14), (int16_t)w(obj, 0x44));
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x18, 2);
    next_state(obj);
}

/* $04B9B0. As $04B8B8. */
void DestroyerThrowOff(uint16_t obj)
{
    DestroyerPieceOff(obj);
}

/* $04B9D2. As $04B8DA. */
void DestroyerThrowKnocked(uint16_t obj)
{
    DestroyerPieceKnocked(obj);
}

/* ---- the hatches' shots (type $248) ---- */

/* $04B9FC. Deleted outside world x $C10-$E70, else the state's routine (the table at $4BA1C). */
void DestroyerShot(uint16_t obj)
{
    uint16_t x = (uint16_t)(w(obj, 0x10) + rd16(v_camX));
    if (x < 0xC10 || x > 0xE70) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    jump(0x04BA1C, w(obj, 4), obj);
}

/* $04BA20. Blinking for +$48 frames, then shown and off at x speed +$4C. */
void DestroyerShotWait(uint16_t obj)
{
    setw(obj, 2, w(obj, 2) ^ 0x8000);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 2, w(obj, 2) | 0x8000);
    setw(obj, 0x18, w(obj, 0x4C));
    next_state(obj);
}

/* $04BA3E. Speeding up by +$50. */
void DestroyerShotFly(uint16_t obj)
{
    addl((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x50)));
}

/* ---- the core (type $25C) and its bombs (type $260) ---- */

/* $04BA50. The core, the state's routine (the table at $4BA5C, state 0 waits). */
void DestroyerCore(uint16_t obj)
{
    jump(0x04BA5C, w(obj, 4), obj);
}

/* $04BA66. Eight bombs ($CC20 on) $30 to the player's side, timed 4 frames apart, aimed by the
 * player's distance and height. */
void DestroyerCoreBombs(uint16_t obj)
{
    next_state(obj);
    int16_t dx = (int16_t)(rd16(PLAYER_X) - w(obj, 0x10));
    uint16_t off, step;
    if (dx >= 0) {
        off = 0x30;
        step = 4;
    } else {
        off = 0xFFD0;
        step = 0xFFFC;
    }
    d2_w(step);
    int16_t d = (int16_t)(dx - off);
    if (d < 0) d = (int16_t)-d;
    uint16_t reach = (uint16_t)((uint16_t)d >> 2);
    uint16_t fall = rd16(PLAYER_Y) >= 0x110 ? 4 : 0xFFFC;
    uint16_t a = BOMBS, t = 0;
    for (int i = 0; i < 8; i++, a += 0x60, t += 4) {
        wr16(a, 0x260);
        wr8((uint16_t)(a + 0x21), 0x40);
        wr32((uint16_t)(a + 0x2C), 0xFF02FF02);
        wr16((uint16_t)(a + 0x26), 0x80);
        wr16((uint16_t)(a + 2), 0x6D00);
        wr32((uint16_t)(a + 8), 0x0E9680);
        wr16((uint16_t)(a + 0xE), 0x8480);
        wr16((uint16_t)(a + 0xC), 0);
        wr32((uint16_t)(a + 0x10), rd32((uint16_t)(obj + 0x10)));
        addw((uint16_t)(a + 0x10), (int16_t)off);
        wr32((uint16_t)(a + 0x14), rd32((uint16_t)(obj + 0x14)));
        wr16((uint16_t)(a + 0x48), t);
        wr16((uint16_t)(a + 0x4A), reach);
        wr16((uint16_t)(a + 0x4C), step);
        wr16((uint16_t)(a + 0x50), fall);
    }
    setw(obj, 0x52, 8);
}

/* $04BB0C. When the bombs are gone (+$52 counts them), 32 frames. */
void DestroyerCoreWait(uint16_t obj)
{
    if (w(obj, 0x52)) return;
    setw(obj, 0x48, 0x20);
    next_state(obj);
}

/* $04BB1E. +$48 frames, then state 0. */
void DestroyerCoreRest(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (!w(obj, 0x48)) setw(obj, 4, 0);
}

/* $04BB2A. A bomb, the state's routine (the table at $4BB36). */
void DestroyerBomb(uint16_t obj)
{
    jump(0x04BB36, w(obj, 4), obj);
}

/* $04BB3E. After +$48 frames shown, 16 frames. */
void DestroyerBombWait(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    setw(obj, 0x48, 0x10);
    setw(obj, 2, w(obj, 2) | 0x8000);
    next_state(obj);
}

/* $04BB56. After +$48 frames off at the speed in +$4C, a sound. */
void DestroyerBombOut(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x4C)));
    next_state(obj);
    QueueSoundUnless2(0xE8);
}

/* $04BB72. After +$4A frames down or up at the speed in +$50. */
void DestroyerBombTurn(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4A), -1);
    if ((int16_t)w(obj, 0x4A) >= 0) return;
    setw(obj, 0x18, 0);
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x50)));
    next_state(obj);
}

/* $04BB88. Deleted out of y $81-$17F, on the terrain it bursts (a spark, bounced up at half
 * speed, a random drift). Either way the core counts it. */
void DestroyerBombFall(uint16_t obj)
{
    if (w(obj, 0x14) >= 0x180 || w(obj, 0x14) <= 0x80) {
        addw(CORE + 0x52, -1);
        setw(obj, 2, 0x1000);
        return;
    }
    uint16_t x = 0, y = 0, word;
    if (!TerrainAtFrom(obj, &x, &y, &word)) return;
    QueueSoundUnless2(0xBC);
    addw(CORE + 0x52, -1);
    wr8((uint16_t)(obj + 0x21), 0);
    wr32((uint16_t)(obj + 8), 0x0E95DC);
    Spark88Self(obj);
    setw(obj, 0x1C, (uint16_t)((int16_t)-w(obj, 0x1C) >> 1));
    setw(obj, 0x18, (uint16_t)((rd16(v_random) & 3) - 2));
}

/* ---- the frame ---- */

/* $04BBF0. Every 4 frames colours 3 and 4 of line 3 from the tables at $4BC1C, $4BC30. */
void DestroyerPalette(void)
{
    if (rd16(v_gameFrames) & 3) return;
    uint16_t i = rd16(PALETTE_STEP);
    wr16(0xE366, rom16(0x04BC1C + i));
    wr16(0xE368, rom16(0x04BC30 + i));
    addw(PALETTE_STEP, 2);
    if (rd16(PALETTE_STEP) == 0x14) wr16(PALETTE_STEP, 0);
}

/* $04BC44. The parts placed, the sides, the core, the hatches (by their lines' x), the ring's
 * pieces still in it (state 0) around the boss by $9404 and its angle (turned by $940C), each
 * with its picture and in front or behind by its sine. d1 is left the last piece's priority. */
void DestroyerParts(uint16_t obj)
{
    wr32(SIDE1 + 0x10, rd32((uint16_t)(obj + 0x10)));
    wr32(SIDE1 + 0x14, rd32((uint16_t)(obj + 0x14)));
    addw(SIDE1 + 0x14, (int16_t)rd16(SIDE1 + 0x4C));
    wr32(SIDE2 + 0x10, rd32((uint16_t)(obj + 0x10)));
    wr32(SIDE2 + 0x14, rd32((uint16_t)(obj + 0x14)));
    addw(SIDE2 + 0x14, (int16_t)rd16(SIDE2 + 0x4C));
    wr32(CORE + 0x10, rd32((uint16_t)(obj + 0x10)));
    wr32(CORE + 0x14, rd32((uint16_t)(obj + 0x14)));
    uint16_t a = HATCHES;
    for (int i = 0; i < 4; i++, a += 0x60) {
        uint16_t line = rd16((uint16_t)(a + 0x4E)) < 4 ? 0xE52C : 0xE720;
        wr16((uint16_t)(a + 0x10), (uint16_t)(rd16(line) + 0xC0 + rd16((uint16_t)(a + 0x4A)) + rd16((uint16_t)(a + 0x58))));
        wr32((uint16_t)(a + 0x14), rd32((uint16_t)(obj + 0x14)));
        addw((uint16_t)(a + 0x14), (int16_t)rd16((uint16_t)(a + 0x4C)));
    }
    addl(RING_ANGLE, rd32(RING_SPIN));
    wr16(RING_ANGLE, rd16(RING_ANGLE) & 0x1FF);
    uint16_t priority = rd8((uint16_t)(obj + 0x20));
    uint16_t radius = rd16(RADIUS), turn = rd16(RING_ANGLE);
    a = RING;
    for (int i = 0; i < 8; i++, a += 0x60) {
        if (rd16((uint16_t)(a + 4))) continue;
        uint16_t angle = (uint16_t)((rd16((uint16_t)(a + 0x4C)) + turn) & 0x1FE);
        int32_t x = sine((int16_t)angle) * (int16_t)(uint16_t)(rd16((uint16_t)(a + 0x4A)) + radius);
        wr32((uint16_t)(a + 0x10), (uint32_t)x + rd32((uint16_t)(obj + 0x10)));
        wr32((uint16_t)(a + 0x14), rd32((uint16_t)(obj + 0x14)));
        DestroyerFrame(a, angle);
        uint32_t d1 = (uint32_t)(sine((int16_t)(angle - 0x80)) * 0x40);
        d1 = d1 << 16 | d1 >> 16;
        d1 = (d1 & 0xFFFF0000u) | (uint16_t)-(uint16_t)d1;
        if ((int16_t)d1 < 0) wr16((uint16_t)(a + 0xE), rd16((uint16_t)(a + 0xE)) | 0x8000);
        else wr16((uint16_t)(a + 0xE), rd16((uint16_t)(a + 0xE)) & 0x7FFF);
        d1 = (d1 & 0xFFFF0000u) | (uint16_t)(d1 + priority);
        wr8((uint16_t)(a + 0x20), (uint8_t)d1);
        destroyer_d1 = d1;
    }
}

/* $04BD50. DestroyerFrame for the object itself. */
void DestroyerFrameSelf(uint16_t obj, uint16_t angle)
{
    DestroyerFrame(obj, angle);
}

/* $04BD52. A ring piece's picture and attributes by its angle d2 (eighths, the tables at
 * $4BD6C and $4BD8C). */
void DestroyerFrame(uint16_t a0, uint16_t angle)
{
    uint16_t i = (uint16_t)((uint16_t)((angle + 0x20) & 0x1C0) >> 4);
    wr32((uint16_t)(a0 + 8), rom32(0x04BD6C + i));
    wr16((uint16_t)(a0 + 0xE), rom16(0x04BD8C + (i >> 1)));
    d2_w(i >> 1);
}

/* $04BDFE. Plane B's top 40 lines scrolled with the camera. */
void DestroyerScrollTop(void)
{
    uint16_t x = (uint16_t)-rd16(v_camX);
    for (uint16_t i = 0; i < 40; i++) wr16((uint16_t)(0xE480 + 4 * i), x);
}

/* $04BE16. Sparks over the boss, the flash, a debris sound, the planes shaken, a spark at a
 * random place near it, in front. */
void DestroyerSparks(uint16_t obj)
{
    FlashLine1();
    DebrisSound();
    wr16(SHAKE_B, 2);
    wr16(SHAKE_A, 4);
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    Spark160(a0);
    wr8((uint16_t)(a0 + 0x20), 0);
    wr16((uint16_t)(a0 + 0x18), 6);
    wr16((uint16_t)(a0 + 0x1A), rd16(0xFF0A));
    uint16_t dx = (uint16_t)((rd8(v_random) & 0x1F) - 0x24);
    uint16_t dy = (uint16_t)((rd8(0xFF09) & 0x3F) - 0x24);
    wr16((uint16_t)(a0 + 0x10), (uint16_t)(dx + w(obj, 0x10)));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)(dy + w(obj, 0x14)));
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)(int32_t)(int16_t)rd16(v_random) << 2);
    wr32((uint16_t)(a0 + 8), rom32(0x04BE9A + (rd8(0xFF09) & 7) * 4));
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) | 0x8000);
}
