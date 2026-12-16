/* Epsilon 1 (type $264), the boss of stage 16, the body drawn at the core's place ($C680,
 * its x, y and speeds at +$10, +$14, +$18, +$1C), swinging by the angle at $9414 whose last
 * values ring at $9480 and feed the six arm angles at $9400, the face's two eyes ($C6E0,
 * $C740) around it, the ring ($C7A0) and the twelve pillars ($C800-$CC20) it commands. Alien
 * Soldier's instructions, routine by routine. */
#include "game.h"

#define EPSILON_STATES  0x045CF0u   /* the state table, each entry from itself */
#define FACE_STATES     0x046B80u   /* the face's, by $941A */
#define EYE_STATES      0x046C7Eu   /* an eye's, by its +4 */
#define CHUNK_PICK      0x046052u   /* the chunk sets drawn in, by +$48 */
#define PILLAR_SLOTS    0x046616u   /* the twelve pillars' slots, words (the same at $46A1E) */
#define LIFT_STEPS      0x04782Au   /* the lift by the angle's quarter, four words */
#define CYCLE_COLOURS   0x0478EAu   /* the colour cycled at $E37C, fourteen words */
#define COLUMN_CELLS    0x047B56u   /* the columns' cells by the column, twelve words */
#define COLUMN_ROWS     0x047B6Eu   /* their rows by the angle's sixteenth */
#define CORE            0xC680u     /* the body's place, x, y, speeds */
#define CORE_X          0xC690u
#define CORE_Y          0xC694u
#define CORE_VX         0xC698u
#define CORE_VY         0xC69Cu
#define FACE_SHIFT      0xC6CCu     /* word, the face's x off the core */
#define DRIFT           0xC6D8u     /* longs, the drift toward the player, and its change */
#define DRIFT_STEP      0xC6DCu
#define EYE1            0xC6E0u
#define EYE2            0xC740u
#define RING            0xC7A0u
#define ARM_ANGLES      0x9400u     /* 6 words, the arms' angles, from the ring at $9480 */
#define DRAW_X          0x940Cu     /* words, the body as drawn */
#define DRAW_Y          0x940Eu
#define SWING_SPEED     0x9410u     /* word, added to the angle */
#define SWING           0x9414u     /* word, the angle */
#define SWING_STRIDE    0x9416u     /* word, the ring's words between one arm's angle and the next */
#define COLUMN_COUNT    0x9418u     /* word, the columns drawn this frame */
#define FACE_STATE      0x941Au
#define SHOT_SLOT1      0x941Cu     /* words, the two spread shots' slots */
#define SHOT_SLOT2      0x941Eu
#define SHOT_TARGET     0x9420u     /* word, the slot the shots are aimed at */
#define FACE_COUNT      0x9422u
#define ARM_Y           0x942Cu     /* 6 words, the arms' y's, and the same at +$C */
#define COLUMN_NEXT     0x9444u     /* word, the next column drawn */
#define COLUMN_DESC     0x9446u     /* the chunk descriptor drawn by column */
#define COLUMN_ANGLES   0x944Eu     /* 6 words, a column's own angle, else the arm's */
#define ARM_RISE        0x9466u     /* 6 words, the arms' y offsets */
#define STILL_FRAMES    0x9472u     /* word, frames the player has stood still, the flag */
#define STILL           0x9474u
#define FALL_SPEED      0x9478u     /* long, added to the core's y speed */
#define SWING_RING      0x9480u     /* 48 words, the angle's last values */
#define HSCROLL         0xE400u     /* the H-scroll table's first word */
#define DEMO_END        0x80FAu     /* byte, set as the boss is gone */

/* ---- the arms, the face and the eyes ---- */

/* $046016. The palette's $3F colours tinted to level $E, with $E000. */
void EpsilonTintE(void)
{
    uint16_t level = 0xE;
    level &= 0xE;
    TintColours(level, 0x3F, 0xE000, v_palette);
}

/* $046ABC. Tinted to +$48's even level. */
void EpsilonTint(uint16_t obj)
{
    TintColours(rd16(obj + 0x48) & 0xE, 0x3F, 0xE000, v_palette);
}

/* $04607E-$04616A. The chunks drawn, the ten lists. */
void EpsilonChunks7E(void) { DrawChunks(0x04608A); }
void EpsilonChunks94(void) { DrawChunks(0x0460A0); }
void EpsilonChunksAA(void) { DrawChunks(0x0460B6); }
void EpsilonChunksC0(void) { DrawChunks(0x0460CC); }
void EpsilonChunksD6(void) { DrawChunks(0x0460E2); }
void EpsilonChunksEC(void) { DrawChunks(0x0460F8); }
void EpsilonChunks102(void) { DrawChunks(0x04610E); }
void EpsilonChunks118(void) { DrawChunks(0x046124); }
void EpsilonChunks12E(void) { DrawChunks(0x04613A); }
void EpsilonChunks16A(void) { DrawChunks(0x046176); }

/* $046062. The body's four chunk sets. */
void EpsilonChunksBody(void)
{
    EpsilonChunks102();
    EpsilonChunksD6();
    EpsilonChunksAA();
    EpsilonChunks7E();
}

/* $046074. The two others. */
void EpsilonChunksRest(void)
{
    EpsilonChunks16A();
    EpsilonChunks12E();
}

/* $047B08. The column `n` (0-11) drawn by column, its cells from $47B56 with $4000, 1 by 2
 * at $2000, its rows by its angle (its own at $944E, else the arm's at $9400). */
void EpsilonColumn(uint16_t n)
{
    /* charged by instruction (the fit was 212), 96, the arm's angle 8 + 8 and 10 or 8 + 8,
     * then 22, 64 to the jmp */
    uint32_t c = 96 + 64;
    n *= 2;
    wr16(COLUMN_DESC, (uint16_t)(0x4000 + rom16(COLUMN_CELLS + n)));
    wr16(COLUMN_DESC + 2, 0x2000);
    wr16(COLUMN_DESC + 4, 1);
    uint16_t a = rd16(COLUMN_ANGLES + n);
    if (!a) {
        c += 8 + 8 + 22;
        if (n >= 0xC) { n -= 0xC; c += 8 + 8; } else c += 10;
        a = rd16(ARM_ANGLES + n);
    } else c += 10;
    a = (uint16_t)(((a + 0x10) & 0x1E0) >> 4);
    wr16(COLUMN_DESC + 6, rom16(COLUMN_ROWS + a));
    cpu_charge_insn(c);
    DrawChunksByColumn(0xFFFF0000u | COLUMN_DESC);
}

/* $047A0E. Once no job runs, every fourth frame the chunks about plane B's camera (all four
 * far sets when its x is off -$80..$180, else each set by its y), the other frames two columns
 * (0 and 6, 1 and 7, 2 and 8... by the frame) below state $70. */
void EpsilonDraw(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 182 on entry, 216 on leaving) */
    if ((int8_t)rd8(v_jobKind) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    uint32_t c = 12 + 12 + 12 + 8 + 4;
    uint16_t phase = rd16(v_gameFrames) & 3;
    if (phase) {
        c += 8 + 16;
        if (rd16(obj + 4) >= 0x70) { cpu_charge_insn(c + 10 + 16); return; }
        c += 12 + 8;
        if (phase == 1) { wr16(COLUMN_NEXT, 0); c += 10 + 16 + 10; }
        else if (phase == 2) { wr16(COLUMN_NEXT, 2); c += 12 + 8 + 10 + 16 + 10; }
        else { wr16(COLUMN_NEXT, 4); c += 12 + 8 + 12 + 8 + 10 + 16; }
        wr16(COLUMN_COUNT, 2);
        c += 16;
        do {
            cpu_charge_insn(c + 12 + 18);
            EpsilonColumn(rd16(COLUMN_NEXT));
            cpu_charge_insn(12 + 4 + 18);
            EpsilonColumn(rd16(COLUMN_NEXT) + 6);
            wr16(COLUMN_NEXT, rd16(COLUMN_NEXT) + 1);
            wr16(COLUMN_COUNT, rd16(COLUMN_COUNT) - 1);
            c = 16 + 16 + 10;
        } while (rd16(COLUMN_COUNT));
        cpu_charge_insn(c - 10 + 8 + 16);
        return;
    }
    c += 10 + 16;
    int16_t bx = (int16_t)rd16(v_camBX), by = (int16_t)rd16(v_camBY);
    int far = bx > 0x180;
    if (far) c += 10;
    else { c += 8 + 16; far = bx < -0x80; c += far ? 10 : 12; }
    if (far) {
        cpu_charge_insn(c + 18);
        EpsilonChunks94();
        cpu_charge_insn(18);
        EpsilonChunksC0();
        cpu_charge_insn(18);
        EpsilonChunksEC();
        cpu_charge_insn(18);
        EpsilonChunks118();
        cpu_charge_insn(16);
        return;
    }
    /* each set, cmpi, blt.s (10 out), cmpi, bgt.s (10 out), in, bsr.w and bra.s, out, bsr.w */
    static const int16_t lo[4] = { 0x20, 0x40, 0x60, 0x80 };
    static void (*const in[4])(void) = { EpsilonChunks7E, EpsilonChunksAA, EpsilonChunksD6, EpsilonChunks102 };
    static void (*const out[4])(void) = { EpsilonChunks94, EpsilonChunksC0, EpsilonChunksEC, EpsilonChunks118 };
    for (int k = 0; k < 4; k++) {
        c += 16;
        int inside = 0;
        if (by < lo[k]) c += 10;
        else { c += 8 + 16; inside = by <= lo[k] + 0x100; c += inside ? 8 : 10; }
        cpu_charge_insn(c + 18);
        if (inside) in[k](); else out[k]();
        c = k < 3 && inside ? 10 : 0;
    }
    cpu_charge_insn(c + 16);
}

/* $047906. The scroll columns ($8A00) $30, then plane B's camera y under the body (8 columns
 * from the core's x - $40), and the six arms' heights (the camera's y - 8, each the cosine of
 * its angle times $40 and its rise further) on the columns $20 apart either side, between
 * $48 and $120, the heights at $942C and +$C. */
void EpsilonArmsScroll(void)
{
    /* charged by instruction (the 68000's times), 24, 364 the 20 columns, 76, a column 22 left of
     * the screen, 38 right, 70 on it, 18 more (22 the last), 56, an arm 80 or 96 off the screen,
     * 94 and its four columns on it, 54 more (58 the last), the rts */
    uint32_t cy = 24 + 18 * 19 + 22 + 76 + 56 + 4 + 4 + 16;
    for (int k = 0; k < 20; k++) wr16(v_vscrollColumns + 2 * k, 0x30);
    uint16_t cam = rd16(v_camBY);
    uint16_t x = rd16(CORE_X) - 0x40;
    for (int k = 0; k < 8; k++) {
        uint16_t c = x - 0x80;
        if ((int16_t)c >= 0 && c <= 0x140) { wr16(v_vscrollColumns + ((c & 0x1F0) >> 3), cam); cy += 70; }
        else cy += (int16_t)c < 0 ? 22 : 38;
        cy += 18;
        x += 0x10;
    }
    uint16_t h = cam - 8;
    uint16_t left = rd16(CORE_X) - 0x60, right = rd16(CORE_X) + 0x40;
    for (int k = 0; k < 6; k++) {
        int32_t c = (int16_t)rom16(BOSS_SINES - 0x80 + rd16(ARM_ANGLES + 2 * k));
        h += (uint16_t)((c << 6) >> 16);
        h += rd16(ARM_RISE + 2 * k);
        cy += 54;
        if (!((int16_t)h > 0x120 || (int16_t)h < 0x48)) {
            uint16_t cols[4] = { left, (uint16_t)(left + 0x10), right, (uint16_t)(right + 0x10) };
            cy += 94 + 8 + 8;
            for (int i = 0; i < 4; i++) {
                uint16_t col = cols[i] - 0x80;
                if ((int16_t)col >= 0 && (int16_t)col <= 0x140) {
                    wr16(v_vscrollColumns + ((col & 0x1F0) >> 3), h);
                    cy += 70;
                } else {
                    cy += (int16_t)col < 0 ? 22 : 38;
                }
            }
        } else {
            cy += (int16_t)h > 0x120 ? 80 : 96;
        }
        left -= 0x20;
        right += 0x20;
        wr16(ARM_Y + 2 * k, h);
        wr16(ARM_Y + 0xC + 2 * k, h);
    }
    cpu_charge_insn(cy);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | cam;
}

/* $0478C2. Every 4 frames the colour at $E37C the next of the fourteen at $478EA (+$52). */
void EpsilonPaletteCycle(uint16_t obj)
{
    if (rd16(v_gameFrames) & 3) return;
    wr16(0xE37C, rom16(CYCLE_COLOURS + 2 * rd16(obj + 0x52)));
    wr16(obj + 0x52, rd16(obj + 0x52) + 1);
    if (rd16(obj + 0x52) != 0xE) return;
    wr16(obj + 0x52, 0);
}

/* $046B8A. The face's state 0, hit (bit 6 of +$22) the hurt face ($EC05E) for 2 frames, the
 * face's state 4 and sound $52, else at a frame count of $x00 or $xF0 the face for 8, state
 * 2, sound $51 past state $10. */
void EpsilonFaceIdle(uint16_t obj)
{
    int hit = bit8(obj + 0x22, 6);
    clr8(obj + 0x22, 6);
    if (hit) {
        wr32(obj + 8, 0xEC05E);
        wr16(FACE_COUNT, 2);
        wr16(FACE_STATE, 4);
        QueueSoundUnless2(0x52);
        return;
    }
    uint16_t t = rd16(v_gameFrames);
    if ((t & 0xFF) && ((t + 0x10) & 0xFF)) return;
    wr32(obj + 8, 0xEC05E);
    wr16(FACE_COUNT, 8);
    wr16(FACE_STATE, 2);
    if (rd16(obj + 4) <= 0x10) return;
    QueueSoundUnless2(0x51);
}

/* $046BF2. State 2, the face back ($EC046) when the count runs out. */
void EpsilonFaceBack(uint16_t obj)
{
    wr16(FACE_COUNT, rd16(FACE_COUNT) - 1);
    if (rd16(FACE_COUNT)) return;
    wr32(obj + 8, 0xEC046);
    wr16(FACE_STATE, 0);
}

/* $046C08. State 4, the face's shift right by 2 to 8. */
void EpsilonFaceRight(uint16_t obj)
{
    (void)obj;
    wr16(FACE_SHIFT, rd16(FACE_SHIFT) + 2);
    if (rd16(FACE_SHIFT) != 8) return;
    wr16(FACE_STATE, rd16(FACE_STATE) + 2);
}

/* $046C1A. State 6, left by 2 to -8. */
void EpsilonFaceLeft(uint16_t obj)
{
    (void)obj;
    wr16(FACE_SHIFT, rd16(FACE_SHIFT) - 2);
    if (rd16(FACE_SHIFT) != 0xFFF8) return;
    wr16(FACE_STATE, rd16(FACE_STATE) + 2);
}

/* $046C2C. State 8, back to 0, another shake while the count lasts, else the face back. */
void EpsilonFaceCentre(uint16_t obj)
{
    wr16(FACE_SHIFT, rd16(FACE_SHIFT) + 2);
    if (rd16(FACE_SHIFT) != 0) return;
    wr16(FACE_COUNT, rd16(FACE_COUNT) - 1);
    if (rd16(FACE_COUNT)) {
        wr16(FACE_STATE, 4);
        return;
    }
    wr32(obj + 8, 0xEC046);
    clr8(obj + 0x22, 6);
    wr16(FACE_STATE, 0);
}

/* $046B64. The body's angle (+$56) from the ring, one stride in, then the face's state. */
void EpsilonFace(uint16_t obj)
{
    wr16(obj + 0x56, rd16(SWING_RING + 2 * rd16(SWING_STRIDE)));
    uint32_t at = FACE_STATES + rd16(FACE_STATE);
    uint32_t target = at + (uint32_t)(int32_t)(int16_t)rom16(at);
    switch (target) {
    case 0x046B8A: EpsilonFaceIdle(obj); break;
    case 0x046BF2: EpsilonFaceBack(obj); break;
    case 0x046C08: EpsilonFaceRight(obj); break;
    case 0x046C1A: EpsilonFaceLeft(obj); break;
    case 0x046C2C: EpsilonFaceCentre(obj); break;
    default: call_object_missing(target, obj); break;
    }
}

/* $046C8E. An eye's state 0, one time in $20 it blinks (state 2), or when hit (bit 3 of +$22,
 * cleared). */
void EpsilonEyeOpen(uint16_t eye, uint16_t obj)
{
    (void)obj;
    if (rd16(v_random) & 0x1F) {
        int hit = bit8(eye + 0x22, 3);
        clr8(eye + 0x22, 3);
        if (!hit) return;
    }
    wr16(eye + 4, rd16(eye + 4) + 2);
}

/* $046CA6. State 2, its radius (+$50) out by 4 to $20. */
void EpsilonEyeOut(uint16_t eye, uint16_t obj)
{
    (void)obj;
    wr16(eye + 0x50, rd16(eye + 0x50) + 4);
    if (rd16(eye + 0x50) != 0x20) return;
    wr16(eye + 4, rd16(eye + 4) + 2);
}

/* $046CB8. State 4, back in by 4 to 0, then bit 6 of +$22 clear, state 0. */
void EpsilonEyeIn(uint16_t eye, uint16_t obj)
{
    (void)obj;
    wr16(eye + 0x50, rd16(eye + 0x50) - 4);
    if (rd16(eye + 0x50)) return;
    clr8(eye + 0x22, 6);
    wr16(eye + 4, 0);
}

/* $046CCA. State 6, nothing. */
void EpsilonEyeStill(uint16_t eye, uint16_t obj)
{
    (void)eye;
    (void)obj;
}

/* $046CCC. State 8, after +$48 frames the eye bursts (the mapping $E953C, attributes $EC80
 * and $480, +$C 0). */
void EpsilonEyeBurst(uint16_t eye, uint16_t obj)
{
    (void)obj;
    wr16(eye + 0x48, rd16(eye + 0x48) - 1);
    if ((int16_t)rd16(eye + 0x48) >= 0) return;
    wr16(eye + 2, 0xEC80);
    wr32(eye + 8, 0xE953C);
    wr16(eye + 0xE, 0x480);
    wr16(eye + 0xC, 0);
    wr16(eye + 4, rd16(eye + 4) + 2);
}

/* $046CF0. State $A, from +$C $80 the eye shown again (bit 15 of +2 clear). */
void EpsilonEyeShow(uint16_t eye, uint16_t obj)
{
    (void)obj;
    if ((int16_t)(rd16(eye + 0xC) - 0x80) < 0) return;
    wr16(eye + 2, rd16(eye + 2) & 0x7FFF);
    wr16(eye + 4, rd16(eye + 4) + 2);
}

/* $046D04. State $C, a spark (Spark88, $E95DC) drifting -2 to 1 by the random byte and the
 * boss's slot, at the eye or the core by the parity of the next byte and the slot, 2 frames,
 * the next state. */
void EpsilonEyeSpark(uint16_t eye, uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr32(slot + 8, 0xE95DC);
    Spark88(slot);
    uint16_t d0 = (uint16_t)((type & 0xFF00) | rd8(v_random));
    d0 = (uint16_t)(((d0 + obj) & 3) - 2);
    wr16(slot + 0x18, d0);
    wr16(eye + 0x48, 2);
    wr16(eye + 4, rd16(eye + 4) + 2);
    d0 = (uint16_t)((d0 & 0xFF00) | rd8(v_random + 1));
    if ((d0 + obj) & 1) {
        wr16(slot + 0x10, rd16(eye + 0x10));
        wr16(slot + 0x14, rd16(eye + 0x14));
        return;
    }
    wr16(slot + 0x10, rd16(CORE_X));
    wr16(slot + 0x14, rd16(CORE_Y));
}

/* $046D5C. State $E, after +$48 frames back to $C. */
void EpsilonEyeSparkWait(uint16_t eye, uint16_t obj)
{
    (void)obj;
    wr16(eye + 0x48, rd16(eye + 0x48) - 1);
    if (rd16(eye + 0x48)) return;
    wr16(eye + 4, rd16(eye + 4) - 2);
}

/* $046C5C. An eye (a1), once the boss is beaten (bit 0 of $C66C) its state at least 6, then
 * its state (the table at $46C7E). */
void EpsilonEye(uint16_t eye, uint16_t obj)
{
    if (bit8(0xC66C, 0) && rd16(eye + 4) < 6) wr16(eye + 4, 6);
    uint32_t at = EYE_STATES + rd16(eye + 4);
    uint32_t target = at + (uint32_t)(int32_t)(int16_t)rom16(at);
    switch (target) {
    case 0x046C8E: EpsilonEyeOpen(eye, obj); break;
    case 0x046CA6: EpsilonEyeOut(eye, obj); break;
    case 0x046CB8: EpsilonEyeIn(eye, obj); break;
    case 0x046CCA: EpsilonEyeStill(eye, obj); break;
    case 0x046CCC: EpsilonEyeBurst(eye, obj); break;
    case 0x046CF0: EpsilonEyeShow(eye, obj); break;
    case 0x046D04: EpsilonEyeSpark(eye, obj); break;
    case 0x046D5C: EpsilonEyeSparkWait(eye, obj); break;
    default: call_object_missing(target, obj); break;
    }
}

/* ---- the body's movement ---- */

/* $046674. Whether the six arms' angles all equal the swing's, 0 then, else the count left
 * from the first that differs. */
uint16_t EpsilonAnglesEven(void)
{
    uint16_t a = rd16(SWING) & 0x1FE;
    int16_t d7 = 5;
    for (;;) {
        if (rd16(ARM_ANGLES + 2 * (5 - d7)) != a) break;
        if (--d7 < 0) break;
    }
    return (uint16_t)(d7 + 1);
}

/* $046692. The core's y speed by the fall speed. */
void EpsilonFall(void)
{
    wr32(CORE_VY, rd32(CORE_VY) + rd32(FALL_SPEED));
}

/* $0477F8. The lift, the swing speed times $4000 up (the angle's quarter 0 or 1) or down
 * (2, 3) on the core's y, only on the half swing the way +$58 says (0, down). */
void EpsilonLift(uint16_t obj)
{
    uint16_t q = (uint16_t)(((rd16(SWING) + 0x40) & 0x180) >> 6);
    int16_t step = (int16_t)rom16(LIFT_STEPS + q);
    int32_t d1 = step * (int16_t)rd16(SWING_SPEED);
    if (!rd16(obj + 0x58)) {
        if (step >= 0) return;
    } else if (step < 0) {
        return;
    }
    wr32(CORE_Y, rd32(CORE_Y) + (uint32_t)d1);
}

/* $047832. The drift, the lift's way (+$58) 1 below y $80, 0 above $E0, between them one time
 * in $40 either by the random bytes, the lift, every 4 frames (every frame while +$58 is 0)
 * the drift's change toward the player ($4000 either way, when not level with it), the drift
 * kept within $20000 (its change turned round), added to the core's x. */
void EpsilonDrift(uint16_t obj)
{
    uint16_t y = rd16(CORE_Y);
    if (y < 0x80) {
        wr16(obj + 0x58, 1);
    } else if (y > 0xE0) {
        wr16(obj + 0x58, 0);
    } else if (!(rd8(v_random) & 0x3F)) {
        if (!(rd8(v_random + 1) & 1)) wr16(obj + 0x58, 0);
        else wr16(obj + 0x58, 1);
    }
    EpsilonLift(obj);
    if (!rd16(obj + 0x58) || !(rd16(v_gameFrames) & 3)) {
        uint16_t dx, dy;
        uint32_t one;
        uint16_t dist = PlayerDistance(obj, &dx, &dy, &one);
        if (dist) {
            if ((int16_t)dx >= 0) wr32(DRIFT_STEP, 0x4000);
            else wr32(DRIFT_STEP, 0xFFFFC000);
        }
    }
    int32_t d0;
    for (;;) {
        d0 = (int32_t)(rd32(DRIFT_STEP) + rd32(DRIFT));
        if (d0 >= 0x20000) { wr32(DRIFT_STEP, 0xFFFFC000); continue; }
        if (d0 <= (int32_t)0xFFFE0000) { wr32(DRIFT_STEP, 0x4000); continue; }
        break;
    }
    wr32(DRIFT, (uint32_t)d0);
    wr32(CORE_X, rd32(CORE_X) + rd32(DRIFT));
}

/* (loc_463E4) A spread shot (type $268, the script $2ADC8, the attribute $8C80) in the slot
 * at (x, y) at the angle, falling as the core does. */
static void EpsilonSpreadSet(uint16_t x, uint16_t y, uint16_t angle, uint16_t slot)
{
    wr32(slot + 0x1C, rd32(CORE_VY));
    wr16(slot + 0x58, angle);
    wr16(slot, 0x268);
    wr32(slot + 0x54, 0x2ADC8);
    wr16(slot + 2, 0x8C80);
    wr16(slot + 0x10, x);
    wr16(slot + 0x14, y);
}

/* $0463DC. A spread shot of eleven (its routine at +$48 SpreadSet11). */
void EpsilonSpread11(uint16_t x, uint16_t y, uint16_t angle, uint16_t slot)
{
    wr32(slot + 0x48, 0x0470CC);
    EpsilonSpreadSet(x, y, angle, slot);
}

/* $0463D2. Of five (SpreadSet5). */
void EpsilonSpread5(uint16_t x, uint16_t y, uint16_t angle, uint16_t slot)
{
    wr32(slot + 0x48, 0x0470C2);
    EpsilonSpreadSet(x, y, angle, slot);
}

/* ---- the states ---- */

/* $045D70. State 0, once no job runs, $80 frames, sound 1. */
void EpsilonWaitJobs(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x80);
    QueueSoundUnless2(1);
}

/* $045D8E. State 2, +$48 frames. */
void EpsilonWait(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $045D9A. State 4, the tint by +$48, up every 8 frames to $F, then the angles, rises and
 * ring cleared, the face's state 0, the player's bucket 4, every object but the boss
 * cleared, the boss at ($120, $F0) with its words, box and kind, the core (type $10), the
 * two eyes (type $10, their mapping, attributes, offsets -$1A and $1A, $36, angles $1C0 and
 * $140, radius 0), the ring (type $278) and the twelve pillars (type $284, six at $C800 and
 * six at $CA40, numbered at +$4A, their x offsets -$50, -$70, ... and $50, $70, ... at
 * +$4C). */
void EpsilonStart(uint16_t obj)
{
    EpsilonTint(obj);
    if (rd16(v_gameFrames) & 7) return;
    wr16(obj + 0x48, rd16(obj + 0x48) + 1);
    if (rd16(obj + 0x48) != 0xF) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(ARM_ANGLES, 0); wr32(ARM_ANGLES + 4, 0); wr32(ARM_ANGLES + 8, 0);
    wr32(COLUMN_ANGLES, 0); wr32(COLUMN_ANGLES + 4, 0); wr32(COLUMN_ANGLES + 8, 0);
    wr32(ARM_RISE, 0); wr32(ARM_RISE + 4, 0); wr32(ARM_RISE + 8, 0);
    wr32(FALL_SPEED, 0);
    uint16_t at = SWING_RING;
    for (int k = 0; k < 6; k++) {
        for (int i = rd16(SWING_STRIDE); i >= 0; i--) {
            wr16(at, 0);
            at += 2;
        }
    }
    wr16(FACE_STATE, 0);
    wr8(PLAYER_OBJ + 0x20, 4);
    ClearObjectsBut(0x264, 0);
    wr16(obj + 0x10, 0x120);
    wr16(obj + 0x14, 0xF0);
    wr16(DRAW_X, rd16(obj + 0x10));
    wr16(DRAW_Y, rd16(obj + 0x14));
    wr16(obj + 0x48, 2);
    wr8(obj + 0x20, 0x40);
    wr32(obj + 8, 0xEC046);
    wr16(obj + 0xE, 0x4300);
    wr16(obj + 2, 0xCC80);
    wr8(obj + 0x21, 0x90);
    wr8(obj + 0x23, 0x88);
    wr16(obj + 0x26, 0xC8);
    wr32(obj + 0x2C, 0xF808F808);
    wr32(obj + 0x28, 0xF808F808);
    wr16(obj + 0x24, 0x16);
    wr16(obj + 0x54, 0x18);
    wr16(CORE, 0x10);
    wr8(CORE + 0x20, rd8(obj + 0x20));
    wr16(CORE + 2, 0xC80);
    wr16(CORE + 0x10, rd16(obj + 0x10));
    wr16(CORE + 0x14, rd16(obj + 0x14));
    wr16(EYE1, 0x10);
    wr8(EYE1 + 0x20, rd8(obj + 0x20));
    wr32(EYE1 + 8, 0xEC082);
    wr16(EYE1 + 0xE, 0x4B00);
    wr16(EYE1 + 2, 0xCC80);
    wr32(EYE1 + 0x28, 0xF404F40A);
    wr8(EYE1 + 0x21, 0x80);
    wr8(EYE1 + 0x23, 0x10);
    wr16(EYE1 + 0x4C, 0xFFE6);
    wr16(EYE1 + 0x4E, 0x36);
    wr16(EYE1 + 0x52, 0x1C0);
    wr16(EYE1 + 0x50, 0);
    wr16(EYE2, 0x10);
    wr8(EYE2 + 0x20, rd8(obj + 0x20));
    wr32(EYE2 + 8, 0xEC082);
    wr16(EYE2 + 0xE, 0x4300);
    wr16(EYE2 + 2, 0xCC80);
    wr32(EYE2 + 0x28, 0xF404F60C);
    wr8(EYE2 + 0x21, 0x80);
    wr8(EYE2 + 0x23, 0x10);
    wr16(EYE2 + 0x4C, 0x1A);
    wr16(EYE2 + 0x4E, 0x36);
    wr16(EYE2 + 0x52, 0x140);
    wr16(EYE2 + 0x50, 0);
    wr16(RING, 0x278);
    wr16(RING + 0xE, 0xC3C0);
    wr16(RING + 8, 0xA00);
    wr16(RING + 0xA, 0xF4F4);
    wr16(RING + 2, 0xC80);
    uint16_t a0 = 0xC800, a1 = 0xCA40, left = 0xFFB0, right = 0x50;
    for (uint16_t k = 0; k < 6; k++) {
        wr16(a0, 0x284);
        wr16(a0 + 2, 0xC80);
        wr16(a0 + 0xE, 0x4308);
        wr16(a0 + 8, 0x700);
        wr16(a0 + 0xA, 0xF8F0);
        wr8(a0 + 0x23, 0x10);
        wr32(a0 + 0x2C, 0xFC04F010);
        wr16(a0 + 0x26, 0xC8);
        wr16(a0 + 0x20, 4);
        wr16(a0 + 0x4A, k);
        wr16(a0 + 0x4C, left);
        wr16(a1, 0x284);
        wr16(a1 + 2, 0xC80);
        wr16(a1 + 0xE, 0x4308);
        wr16(a1 + 8, 0x700);
        wr16(a1 + 0xA, 0xF8F0);
        wr8(a1 + 0x23, 0x10);
        wr32(a1 + 0x2C, 0xFC04F010);
        wr16(a1 + 0x26, 0xC8);
        wr16(a1 + 0x20, 4);
        wr16(a1 + 0x4A, k);
        wr16(a1 + 0x4A, rd16(a1 + 0x4A) + 6);
        wr16(a1 + 0x4C, right);
        left -= 0x20;
        right += 0x20;
        a0 += 0x60;
        a1 += 0x60;
    }
}

/* $046032. State 6, the tint $E, once no job runs, +$48 down, the body's chunk sets (1), the
 * rest (0), under 0, the next state once no job runs. */
void EpsilonChunksIn(uint16_t obj)
{
    EpsilonTintE();
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) < 0) {
        if ((int16_t)rd16(v_jobKind) < 0) return;
        wr16(obj + 4, rd16(obj + 4) + 2);
        return;
    }
    uint32_t at = CHUNK_PICK + (uint16_t)(rd16(obj + 0x48) * 2);
    uint32_t target = at + (uint32_t)(int32_t)(int16_t)rom16(at);
    switch (target) {
    case 0x046062: EpsilonChunksBody(); break;
    case 0x046074: EpsilonChunksRest(); break;
    default: call_object_missing(target, obj); break;
    }
}

/* $0461A6. State 8, the tint $E, $20 frames, the scroll mode $21. */
void EpsilonScrollStart(uint16_t obj)
{
    EpsilonTintE();
    wr16(obj + 0x48, 0x20);
    wr8(v_scrollModeA, 0x21);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0461BC. State $A, the tint $E for +$48 frames, then the swing speed and stride 4, $E
 * frames. */
void EpsilonScrollWait(uint16_t obj)
{
    EpsilonTintE();
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(SWING_SPEED, 4);
    wr16(SWING_STRIDE, 4);
    wr16(obj + 0x48, 0xE);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046218. State $C, the tint down from +$48 every 4 frames to under 0. */
void EpsilonTintDown(uint16_t obj)
{
    TintColours(rd16(obj + 0x48), 0x3F, 0xE000, 0xE300);
    if (rd16(v_gameFrames) & 3) return;
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04624A. State $E, the message 3, sound $8D. */
void EpsilonMessage(uint16_t obj)
{
    MessageStart(3);
    wr16(obj + 4, rd16(obj + 4) + 2);
    QueueSoundUnless1(0x8D);
}

/* $046264. State $10, once the stage timer is out, the flash off, $40 frames. */
void EpsilonWaitTimer(uint16_t obj)
{
    if (rd16(v_stageTimer)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(v_flashFlags, 0);
    wr16(obj + 0x48, 0x40);
}

/* $04627A. State $12, the core's x speed 0, once the ring is at rest, the stomp (state $32)
 * when the player stands still, else the spin to the right ($14) or the left ($26) at
 * random. */
void EpsilonChoose(uint16_t obj)
{
    wr32(CORE_VX, 0);
    if (rd16(RING + 4)) return;
    if (rd16(STILL)) {
        wr16(obj + 4, 0x32);
        return;
    }
    if (rd16(v_random) & 1) wr16(obj + 4, 0x14);
    else wr16(obj + 4, 0x26);
}

/* $0462AC (and $04640A, $0464AE). The drift, the swing speed 8. */
void EpsilonSpinStart(uint16_t obj)
{
    EpsilonDrift(obj);
    wr16(SWING_SPEED, 8);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0462BC (and $04641A, $0464BE). The drift until the swing is under $60. */
void EpsilonSpinTo60(uint16_t obj)
{
    EpsilonDrift(obj);
    if ((rd16(SWING) & 0x1FF) >= 0x60) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0462D4 (and $046432, $0464D6). The drift until the swing reaches $80, then the swing
 * stopped, the stride 4, the core's y speed 1. */
void EpsilonSpinTo80(uint16_t obj)
{
    EpsilonDrift(obj);
    if ((rd16(SWING) & 0x1FF) < 0x80) return;
    wr16(SWING_SPEED, 0);
    wr16(SWING_STRIDE, 4);
    wr16(CORE_VY, 1);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0462FC. State $1A, the core's y speed down $400 a frame until the arms are even, then
 * still, the stride and the swing speed 4. */
void EpsilonSettle(uint16_t obj)
{
    wr32(CORE_VY, rd32(CORE_VY) + 0xFFFFFC00u);
    if (EpsilonAnglesEven()) return;
    wr32(CORE_VY, 0);
    wr16(SWING_STRIDE, 4);
    wr16(SWING_SPEED, 4);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046320. State $1C, once the ring is at rest, its +$5E 0 and its state on by 2. */
void EpsilonRingCall(uint16_t obj)
{
    if (rd16(RING + 4)) return;
    wr16(RING + 0x5E, 0);
    wr16(RING + 4, rd16(RING + 4) + 2);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046338. State $1E, the drift until the ring's state is $A, then on by 2. */
void EpsilonRingWait(uint16_t obj)
{
    EpsilonDrift(obj);
    if (rd16(RING + 4) != 0xA) return;
    wr16(RING + 4, rd16(RING + 4) + 2);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04634E. State $20, the drift, a slot (type $10) for the first spread shot. */
void EpsilonShotSlot1(uint16_t obj)
{
    EpsilonDrift(obj);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x10);
    wr16(SHOT_SLOT1, slot);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046368. State $22, for the second. */
void EpsilonShotSlot2(uint16_t obj)
{
    EpsilonDrift(obj);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x10);
    wr16(SHOT_SLOT2, slot);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046382. State $24, two spread shots of eleven, 8 either side of the boss, at the angle to
 * the target's slot ($9420), then state $1E while the ring moves, else $12. */
void EpsilonSpreadFire(uint16_t obj)
{
    uint16_t target = rd16(SHOT_TARGET);
    uint32_t d1 = (uint16_t)(rd16(target + 0x14) - rd16(obj + 0x14)), a0;
    uint16_t angle = AngleIndex(rd16(target + 0x10) - rd16(obj + 0x10), &d1, &a0);
    EpsilonSpread11(rd16(obj + 0x10) + 8, rd16(obj + 0x14), angle, rd16(SHOT_SLOT1));
    EpsilonSpread11(rd16(obj + 0x10) - 8, rd16(obj + 0x14), angle, rd16(SHOT_SLOT2));
    if (rd16(RING + 4)) {
        wr16(obj + 4, 0x1E);
        return;
    }
    wr16(obj + 4, 0x12);
}

/* $04645A. State $2C, as $1A, then the stride 1 and the swing speed 8. */
void EpsilonSettle2(uint16_t obj)
{
    wr32(CORE_VY, rd32(CORE_VY) + 0xFFFFFC00u);
    if (EpsilonAnglesEven()) return;
    wr32(CORE_VY, 0);
    wr16(SWING_STRIDE, 1);
    wr16(SWING_SPEED, 8);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04647E. State $2E, once the ring is at rest, its +$5E 1 and its state on by 2. */
void EpsilonRingCall2(uint16_t obj)
{
    if (rd16(RING + 4)) return;
    wr16(RING + 0x5E, 1);
    wr16(RING + 4, rd16(RING + 4) + 2);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046496. State $30, the drift until the ring's state is $C, then on by 2, state $12. */
void EpsilonRingWait2(uint16_t obj)
{
    EpsilonDrift(obj);
    if (rd16(RING + 4) != 0xC) return;
    wr16(RING + 4, rd16(RING + 4) + 2);
    wr16(obj + 4, 0x12);
}

/* $0464FE. State $38, as $1A, then the stride 1, the swing speed $10, +$58 0, bit 4 of +$23. */
void EpsilonSettle3(uint16_t obj)
{
    wr32(CORE_VY, rd32(CORE_VY) + 0xFFFFFC00u);
    if (EpsilonAnglesEven()) return;
    wr32(CORE_VY, 0);
    wr16(SWING_STRIDE, 1);
    wr16(SWING_SPEED, 0x10);
    wr16(obj + 0x58, 0);
    set8(obj + 0x23, 4);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04652E. State $3A, the lift to y $40 or above, then still, the core's y $400000, the swing
 * $60 stopped, the stride 7, +$48 0. */
void EpsilonRise(uint16_t obj)
{
    EpsilonLift(obj);
    if ((int16_t)rd16(CORE_Y) > 0x40) return;
    wr32(CORE_VY, 0);
    wr32(CORE_Y, 0x400000);
    wr16(SWING, 0x60);
    wr16(SWING_STRIDE, 7);
    wr16(SWING_SPEED, 0);
    wr16(obj + 0x48, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046560. State $3C, two slots (type $10) for the spread shots, one a frame. */
void EpsilonSlots(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x10);
    wr16(SHOT_SLOT1 + 2 * rd16(obj + 0x48), slot);
    wr16(obj + 0x48, rd16(obj + 0x48) + 1);
    if (rd16(obj + 0x48) != 2) return;
    wr16(obj + 0x48, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046590. State $3E, a slot (type $10, the pillars' sprite words, bucket 4) for each of the
 * twelve pillars at its +$4E, one a frame. */
void EpsilonPillarShots(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    uint16_t pillar = rom16(PILLAR_SLOTS + 2 * rd16(obj + 0x48));
    wr16(pillar + 0x4E, slot);
    wr16(slot, 0x10);
    wr16(slot + 2, 0xCC0);
    wr16(slot + 0xE, 0x4300);
    wr16(slot + 8, 0x700);
    wr16(slot + 0xA, 0xF8F0);
    wr16(slot + 0x20, 4);
    wr16(obj + 0x48, rd16(obj + 0x48) + 1);
    if (rd16(obj + 0x48) != 0xC) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* whether every pillar's state is 0 */
static int pillars_at_rest(void)
{
    for (int k = 0; k < 6; k++) {
        if (rd16(rom16(PILLAR_SLOTS + 2 * k) + 4)) return 0;
        if (rd16(rom16(PILLAR_SLOTS + 0xC + 2 * k) + 4)) return 0;
    }
    return 1;
}

/* $0465E0. State $40, once every pillar is at rest, $40 frames. */
void EpsilonPillarsWait(uint16_t obj)
{
    if (!pillars_at_rest()) return;
    wr16(obj + 0x48, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04662E. State $42, once the arms are even, the core falling $20000 and $4000 more a frame
 * from x $120 (or $40 either side, one time in four each). */
void EpsilonDropStart(uint16_t obj)
{
    if (EpsilonAnglesEven()) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(CORE_VY, 0x20000);
    wr32(FALL_SPEED, 0x4000);
    wr16(CORE_X, 0x120);
    uint16_t pick = rd8(v_random) & 3;
    if (pick == 0 || pick == 1) return;
    if (pick == 2) wr16(CORE_X, rd16(CORE_X) + 0x40);
    else wr16(CORE_X, rd16(CORE_X) + 0xFFC0);
}

/* $04669C. State $44, falling to y $90, then bit 4 of +$23 clear, the fall -$4000 a frame,
 * the swing speed 6, two spread shots of five at angles $7C and $84, +$48 0, every pillar's
 * state on by 2. */
void EpsilonDrop(uint16_t obj)
{
    EpsilonFall();
    if (rd16(CORE_Y) < 0x90) return;
    clr8(obj + 0x23, 4);
    wr32(FALL_SPEED, 0xFFFFC000);
    wr16(SWING_SPEED, 6);
    EpsilonSpread5(rd16(obj + 0x10) + 8, rd16(obj + 0x14), 0x7C, rd16(SHOT_SLOT1));
    EpsilonSpread5(rd16(obj + 0x10) - 8, rd16(obj + 0x14), 0x84, rd16(SHOT_SLOT2));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x84;
    wr16(obj + 0x48, 0);
    for (int k = 0; k < 6; k++) {
        uint16_t a = rom16(PILLAR_SLOTS + 2 * k), b = rom16(PILLAR_SLOTS + 0xC + 2 * k);
        wr16(a + 4, rd16(a + 4) + 2);
        wr16(b + 4, rd16(b + 4) + 2);
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046710. State $46, rising (the fall added above -$20000) until the swing reaches $180,
 * then the stride 6, the swing stopped, the fall $800. */
void EpsilonLiftOff(uint16_t obj)
{
    if ((int32_t)rd32(CORE_VY) >= (int32_t)0xFFFE0000) EpsilonFall();
    if (rd16(SWING) < 0x180) return;
    wr16(SWING_STRIDE, 6);
    wr16(SWING_SPEED, 0);
    wr32(FALL_SPEED, 0x800);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04673E. State $48, the fall, until every pillar is at rest. */
void EpsilonPillarsDown(uint16_t obj)
{
    EpsilonFall();
    if (!pillars_at_rest()) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04676C. State $4A, once the arms are even, still, the stride 1, the swing speed $10, +$58
 * 0, the fall $3000, $20 frames. */
void EpsilonLand(uint16_t obj)
{
    if (EpsilonAnglesEven()) return;
    wr32(CORE_VY, 0);
    wr16(SWING_STRIDE, 1);
    wr16(SWING_SPEED, 0x10);
    wr16(obj + 0x58, 0);
    wr32(FALL_SPEED, 0x3000);
    wr16(obj + 0x48, 0x20);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04679C. State $4C, the fall for +$48 frames (then still), the lift to y $40 or above, then
 * the stride and the swing speed 4, the player's stillness forgotten, state $12. */
void EpsilonLandSettle(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x48) >= 0) {
        EpsilonFall();
        wr16(obj + 0x48, rd16(obj + 0x48) - 1);
        if ((int16_t)rd16(obj + 0x48) < 0) wr32(CORE_VY, 0);
    }
    EpsilonLift(obj);
    if ((int16_t)rd16(CORE_Y) > 0x40) return;
    wr16(SWING_STRIDE, 4);
    wr16(SWING_SPEED, 4);
    wr16(STILL, 0);
    wr16(STILL_FRAMES, 0);
    wr16(obj + 4, 0x12);
}

/* $0467D8. State $4E, the swing stopped, the stride 0, the core rising $10000, its x speed 6,
 * or -6 when bit 0 of the special hits was set (cleared). */
void EpsilonHitStart(uint16_t obj)
{
    wr16(SWING_SPEED, 0);
    wr16(SWING_STRIDE, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(CORE_VY, 0xFFFF0000);
    int left = bit8(v_specialHits, 0);
    clr8(v_specialHits, 0);
    if (!left) {
        wr16(CORE_VX, 6);
        return;
    }
    wr16(CORE_VX, 0xFFFA);
}

/* $046806. State $50, once the arms are even, the swing speed $14. */
void EpsilonHitSpin(uint16_t obj)
{
    if (EpsilonAnglesEven()) return;
    wr16(SWING_SPEED, 0x14);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046818. State $52, off map x $C0..$180, plane A shaken by 8 and the x speed halved the
 * other way. */
void EpsilonHitBounce(uint16_t obj)
{
    uint16_t x = rd16(obj + 0x4E);
    if (!(x > 0x180 || x < 0xC0)) return;
    wr16(v_shakeLevelA, 8);
    wr32(CORE_VX, (uint32_t)-((int32_t)rd32(CORE_VX) >> 1));
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046842. State $54, falling $2000 a frame more to y $100, then still, $60 frames. */
void EpsilonHitFall(uint16_t obj)
{
    wr32(CORE_VY, rd32(CORE_VY) + 0x2000);
    if (rd16(CORE_Y) < 0x100) return;
    wr32(CORE_VY, 0);
    wr32(CORE_VX, 0);
    wr16(obj + 0x48, 0x60);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046866. State $56, +$48 frames, then +$58 0. */
void EpsilonHitWait(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x58, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046878. State $58, the lift to above y $40. */
void EpsilonHitRise(uint16_t obj)
{
    EpsilonLift(obj);
    if (rd16(CORE_Y) >= 0x40) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $04688C. State $5A, bit 2 of the special hits and of +$4C clear, state $12. */
void EpsilonHitEnd(uint16_t obj)
{
    clr8(v_specialHits, 2);
    clr8(obj + 0x4C, 2);
    wr16(obj + 4, 0x12);
}

/* $0468A0. State $5C, beaten, the boss and the eyes not to be hit, $80 frames, the sound
 * countdown 1. */
void EpsilonDefeat(uint16_t obj)
{
    wr8(obj + 0x21, 0);
    wr8(EYE1 + 0x21, 0);
    wr8(EYE2 + 0x21, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x80);
    wr8(v_soundCountdown, 1);
}

/* $0468BE. State $5E, after +$48 frames, both eyes at rest (state 6) burst in 0 to $7F
 * frames each (state 8), sound $52, $40 frames. */
void EpsilonDefeatEyes(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    if (rd16(EYE1 + 4) != 6) return;
    if (rd16(EYE2 + 4) != 6) return;
    wr16(EYE1 + 0x48, rd8(v_random) & 0x7F);
    wr16(EYE1 + 4, rd16(EYE1 + 4) + 2);
    wr16(EYE2 + 0x48, rd8(v_random + 1) & 0x7F);
    wr16(EYE2 + 4, rd16(EYE2 + 4) + 2);
    wr16(obj + 4, rd16(obj + 4) + 2);
    QueueSoundUnless2(0x52);
    wr16(obj + 0x48, 0x40);
}

/* $046912. State $60, after +$48 frames the boss falls ($2000 a frame more) with a spark
 * (Spark88, $E953C, rising 1) every 4 frames, to below y $148, then at y $140, still, $20
 * frames, sound $AC. */
void EpsilonDefeatFall(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x2000);
    if ((int16_t)rd16(obj + 0x14) > 0x148) {
        wr32(obj + 0x14, 0x1400000);
        wr32(obj + 0x1C, 0);
        wr16(obj + 0x48, 0x20);
        wr16(obj + 4, rd16(obj + 4) + 2);
        QueueSoundUnless2(0xAC);
        return;
    }
    if (rd16(v_gameFrames) & 3) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    Spark88(slot);
    wr32(slot + 8, 0xE953C);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    wr16(slot + 0x1C, 0xFFFF);
    wr8(slot + 0x20, rd8(obj + 0x20));
}

/* $046986. State $62, after +$48 frames the boss bursts ($E953C, the attributes $480 and
 * $EC80, +$C 0) with the explosions' burst. */
void EpsilonDefeatBurst(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr32(obj + 8, 0xE953C);
    wr16(obj + 0xE, 0x480);
    wr16(obj + 2, 0xEC80);
    wr16(obj + 0xC, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    SpawnExplosionBurst(obj);
}

/* $0469B0. State $64, from +$C $80 the boss shown ($C80) at the core, $10 lower. */
void EpsilonDefeatShow(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0xC) - 0x80) < 0) return;
    wr16(obj + 2, 0xC80);
    wr16(obj + 0x14, (uint16_t)(rd16(CORE_Y) + 0x10));
    wr16(obj + 0x10, rd16(CORE_X));
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0469D6. State $66, the pillars' pairs from the sixth (+$4A 5). */
void EpsilonPillarsBlow(uint16_t obj)
{
    wr16(obj + 0x4A, 5);
    wr16(obj + 4, rd16(obj + 4) + 2);
    EpsilonPillarPair(obj);
}

/* $0469E0. State $68, the flash's line, the pair +$4A both at state $C go on by 2, $10
 * frames. */
void EpsilonPillarPair(uint16_t obj)
{
    FlashLine1();
    uint16_t n = (uint16_t)(rd16(obj + 0x4A) * 2);
    uint16_t a = rom16(PILLAR_SLOTS + n), b = rom16(PILLAR_SLOTS + 0xC + n);
    if (rd16(a + 4) != 0xC) return;
    if (rd16(b + 4) != 0xC) return;
    wr16(a + 4, rd16(a + 4) + 2);
    wr16(b + 4, rd16(b + 4) + 2);
    wr16(obj + 0x48, 0x10);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046A36. State $6A, the flash's line for +$48 frames, then the next pair (back to $68), or
 * on when none is left. */
void EpsilonPillarPairWait(uint16_t obj)
{
    FlashLine1();
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
    if ((int16_t)rd16(obj + 0x4A) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) - 2);
}

/* $046A54. State $6C, the flash's line until the first pair is at state $12, then $C0
 * frames. */
void EpsilonPillarsGone(uint16_t obj)
{
    FlashLine1();
    uint16_t a = rom16(PILLAR_SLOTS), b = rom16(PILLAR_SLOTS + 0xC);
    if (rd16(a + 4) != 0x12) return;
    if (rd16(b + 4) != 0x12) return;
    wr16(obj + 0x48, 0xC0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046A80. State $6E, the defeat's sparks (Gusthead's) for +$48 frames. */
void EpsilonDefeatSparks(uint16_t obj)
{
    GustheadDefeatSparks(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046A92. State $70, the sparks and the tint by +$48, up every 4 frames to $F. */
void EpsilonDefeatTint(uint16_t obj)
{
    GustheadDefeatSparks(obj);
    EpsilonTint(obj);
    if (rd16(v_gameFrames) & 3) return;
    wr16(obj + 0x48, rd16(obj + 0x48) + 1);
    if (rd16(obj + 0x48) != 0xF) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046AD8. State $72, the tint, once no job runs, every object but the boss cleared. */
void EpsilonDefeatClear(uint16_t obj)
{
    EpsilonTint(obj);
    if ((int8_t)rd8(v_jobKind) < 0) return;
    ClearObjectsBut(0x264, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046AF2. State $74, the tint down by +$48 every 4 frames to 0. */
void EpsilonDefeatFade(uint16_t obj)
{
    EpsilonTint(obj);
    if (rd16(v_gameFrames) & 3) return;
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046B12 (and $046B1E). Once no job runs, the next state. */
void EpsilonWaitJobs2(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046B2A. State $7A, the scroll mode 4, $40 frames. */
void EpsilonEndStart(uint16_t obj)
{
    wr8(v_scrollModeA, 4);
    wr16(obj + 0x48, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046B3C. State $7C, after +$48 frames the stage timer $2E, the end flag, $1E0 frames. */
void EpsilonEndTimer(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(v_stageTimer, 0x2E);
    wr8(DEMO_END, 1);
    wr16(obj + 0x48, 0x1E0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046B5A. State $7E, after +$48 frames the boss is gone (type 0). */
void EpsilonEndGone(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj, 0);
}

/* $045CE4. The boss's state (the table at $45CF0). */
void EpsilonState(uint16_t obj)
{
    BossStateRel(obj, EPSILON_STATES);
}

/* $045AD0. Type $264, Epsilon 1. Past state 6, the player's stillness counted (within $C of
 * the boss or crouching, bit 6 of the action) to $80 ($40 above the easiest setting), the
 * boss counter down by +$50 every 8 frames but for bit 1 of +$4C, the default flash, +$4E
 * the core's x on the map, the body drawn at the core's x and, by the swing's cosine times
 * $20, y, plane B's camera from it, the arms' scroll and the chunks, beaten (health 0, no
 * flash under way) the flash, bit 0 of +$4C, state $5C, the core still, the timer stopped,
 * else the boss at the body's place and the face's shift, its angle's cosine times +$54
 * down, the face, the swing pushed into the ring and the arms' angles taken from it a stride
 * apart, the swing on by its speed, the palette cycled from state $12 on, and a special hit
 * (bit 2 of v_specialHits) once starts state $4E (bit 2 of +$4C). The eyes placed about the
 * body by their angle and radius and offsets, each its state. Then the boss's state, and the
 * H-scroll's first word plane B's camera x negated. */
void Epsilon(uint16_t obj)
{
    /* charged by instruction (the 68000's times, muls as BlastEm counts it), paid before each call */
    if (rd16(obj + 4) > 6) {
        uint32_t c = 16 + 12 + 16;
        int near = 1;
        if (!bit8(v_playerAction, 6)) {
            uint16_t dx, dy;
            uint32_t one;
            cpu_charge_insn(c + 8 + 20);
            near = PlayerDistance(obj, &dx, &dy, &one) <= 0xC;
            c = 8 + (near ? 8 : 10);
        } else {
            c += 10;
        }
        if (near) {
            c += 12;
            if (!rd16(STILL)) {
                wr16(STILL_FRAMES, rd16(STILL_FRAMES) + 1);
                uint16_t limit = rd16(v_difficulty) ? 0x40 : 0x80;
                c += 8 + 16 + 12 + (rd16(v_difficulty) ? 10 + 8 : 8 + 8 + 10) + 12;
                if (!(limit > rd16(STILL_FRAMES))) { wr16(STILL, 1); c += 8 + 16; }
                else c += 10;
            } else {
                c += 10;
            }
        }
        c += 16;
        if (bit8(obj + 0x4C, 1)) c += 10;
        else if (c += 8 + 12 + 8, rd16(v_gameFrames) & 7) c += 10;
        else if (c += 8 + 12, !rd16(obj + 0x50)) c += 10;
        else c += 8 + 16;
        if (!bit8(obj + 0x4C, 1) && !(rd16(v_gameFrames) & 7) && rd16(obj + 0x50))
            wr16(v_bossCounter, rd16(v_bossCounter) - rd16(obj + 0x50));
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        wr16(obj + 0x4E, rd16(CORE_X) + rd16(v_camX));
        int32_t sn = (int16_t)rom16(BOSS_SINES - 0x80 + (rd16(SWING) & 0x1FE));
        wr16(DRAW_Y, (uint16_t)(((sn << 5) >> 16) + rd16(CORE_Y)));
        wr16(DRAW_X, rd16(CORE_X));
        wr16(v_camBX, (uint16_t)(0x180 - rd16(DRAW_X)));
        wr16(v_camBY, (uint16_t)(0x1C8 - rd16(DRAW_Y)));
        cpu_charge_insn(234);
        EpsilonArmsScroll();
        cpu_charge_insn(18);
        EpsilonDraw(obj);
        int beaten = 0;
        c = 16;
        if (!bit8(v_flashFlags, 2)) {
            c += 8 + 16;
            if (bit8(v_flashFlags, 1)) {
                beaten = 1;
                c += 10;
            } else if (c += 12 + 12, rd16(v_bossHealth)) {
                c += 10;
            } else {
                c += 8 + 16 + 20 + 16 + 24 + 24 + 20 + 10;
                wr8(v_flashFlags, 2);
                set8(obj + 0x4C, 0);
                wr16(obj + 4, 0x5C);
                wr32(CORE_VX, 0);
                wr32(CORE_VY, 0);
                set8(v_timerStop, 0);
                beaten = 1;
            }
        } else {
            c += 10;
        }
        if (!beaten) {
            wr16(obj + 0x10, rd16(DRAW_X));
            wr16(obj + 0x14, rd16(DRAW_Y));
            int32_t p = (int16_t)rom16(BOSS_SINES - 0x80 + rd16(obj + 0x56)) * (int16_t)rd16(obj + 0x54);
            wr16(obj + 0x10, rd16(obj + 0x10) + rd16(FACE_SHIFT));
            wr16(obj + 0x14, rd16(obj + 0x14) + (uint16_t)(p >> 16));
            cpu_charge_insn(c + 86 + muls_cycles(rd16(obj + 0x54)) + 8 + 66);
            EpsilonFace(obj);
            c = 36 + 47 * 30 + 34 + 24;
            uint16_t a = rd16(SWING) & 0x1FE;
            for (int k = 0; k < 48; k++) {
                uint16_t old = rd16(SWING_RING + 2 * k);
                wr16(SWING_RING + 2 * k, a);
                a = old;
            }
            uint16_t at = SWING_RING;
            for (int k = 0; k < 6; k++) {
                uint16_t v = 0;
                for (int i = rd16(SWING_STRIDE); i >= 0; i--) {
                    v = rd16(at);
                    at += 2;
                }
                wr16(ARM_ANGLES + 2 * k, v);
                c += 12 + 18 * (uint32_t)rd16(SWING_STRIDE) + 22 + 8 + (k < 5 ? 10 : 14);
            }
            wr16(SWING, rd16(SWING) + rd16(SWING_SPEED));
            c += 12 + 16 + 16;
            if (rd16(obj + 4) >= 0x12) {
                cpu_charge_insn(c + 8 + 18);
                EpsilonPaletteCycle(obj);
                c = 0;
            } else {
                c += 10;
            }
            int special = bit8(v_specialHits, 2);
            clr8(v_specialHits, 2);
            c += 20;
            if (!special) c += 10;
            else if (c += 8 + 16, bit8(obj + 0x4C, 2)) c += 10;
            else c += 8 + 20 + 16;
            if (special && !bit8(obj + 0x4C, 2)) {
                set8(obj + 0x4C, 2);
                wr16(obj + 4, 0x4E);
            }
        }
        c += 36;
        uint16_t bx = rd16(DRAW_X), by = rd16(DRAW_Y);
        uint16_t eyes[2] = { EYE1, EYE2 };
        for (int k = 0; k < 2; k++) {
            uint16_t eye = eyes[k], a = rd16(eye + 0x52);
            int32_t sx = (int16_t)rom16(BOSS_SINES + a) * (int16_t)rd16(eye + 0x50);
            int32_t sy = (int16_t)rom16(BOSS_SINES - 0x80 + a) * (int16_t)rd16(eye + 0x50);
            wr16(eye + 0x10, (uint16_t)((sx >> 16) + bx + rd16(eye + 0x4C)));
            wr16(eye + 0x14, (uint16_t)((sy >> 16) + by + rd16(eye + 0x4E)));
            cpu_charge_insn(c + 146 + 2 * muls_cycles(rd16(eye + 0x50)));
            c = 0;
            EpsilonEye(eye, obj);
        }
        reg_d2 = (reg_d2 & 0xFFFF0000u) | bx;
        cpu_charge_insn(18);
    } else {
        cpu_charge_insn(16 + 10 + 18);
    }
    EpsilonState(obj);
    cpu_charge_insn(12 + 4 + 12 + 16);
    wr16(HSCROLL, (uint16_t)-rd16(v_camBX));
}

/* ---- the states whose routines repeat the spin's ($14-$18) and the job wait's ---- */

/* $04640A. State $26. */
void EpsilonSpin2Start(uint16_t obj) { EpsilonSpinStart(obj); }
/* $04641A. State $28. */
void EpsilonSpin2To60(uint16_t obj) { EpsilonSpinTo60(obj); }
/* $046432. State $2A. */
void EpsilonSpin2To80(uint16_t obj) { EpsilonSpinTo80(obj); }
/* $0464AE. State $32. */
void EpsilonSpin3Start(uint16_t obj) { EpsilonSpinStart(obj); }
/* $0464BE. State $34. */
void EpsilonSpin3To60(uint16_t obj) { EpsilonSpinTo60(obj); }
/* $0464D6. State $36. */
void EpsilonSpin3To80(uint16_t obj) { EpsilonSpinTo80(obj); }
/* $046B1E. State $78. */
void EpsilonWaitJobs3(uint16_t obj) { EpsilonWaitJobs2(obj); }
