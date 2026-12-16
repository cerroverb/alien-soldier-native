/* Sniper Honeyviper, stage 1's boss (type $E4, from $C620), a head with seventeen segments
 * (type $E8) that follow the angles it leaves in a history at $9800, swaying in from the right,
 * roaming the arena, coiling to leap at the player, and spitting venom (type $1FC), dead, its
 * pieces fall (type $EC). Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE 0x01B514u
#define HISTORY 0x9800u             /* $48 words, the head's angles, the latest first */
#define SEGMENT(i) ((uint16_t)(0xC680u + 0x60u * (i)))
#define HEAD_ARTS 0x035F6Au         /* 4 longs, the head's arts by direction */
#define SEGMENT_ARTS 0x035F7Au      /* $10 longs, a segment's */
#define TAIL_ARTS 0x035FBAu         /* 4 longs, the tail's */
#define HEAD_ARTS2 0x035B1Cu        /* 2 longs, the head's arts roaming, by the frame */
#define GLOW 0x0361C6u              /* 3 words, three sets, the palette's $7A-$7E */

/* $035FCA. The history filled with one angle. */
void HoneyviperFillAngles(uint16_t angle)
{
    for (uint16_t i = 0; i < 0x48; i++) wr16((uint16_t)(HISTORY + 2 * i), angle);
}

/* $035FDA. The history filled from the head's angle, `step` more each entry. d2, $1FE. */
void HoneyviperFillAnglesStep(uint16_t obj, uint16_t step)
{
    uint16_t a = rd16(O(obj, 0x56));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x1FE;
    for (uint16_t i = 0; i < 0x48; i++) {
        wr16((uint16_t)(HISTORY + 2 * i), a);
        a = (uint16_t)(a + step) & 0x1FE;
    }
}

/* $03619C. The palette's words $7A-$7E from one of three sets, by the frame's bit 1, or the
 * third when the random word's bits 4-7 are clear. */
void HoneyviperGlow(uint16_t obj)
{
    (void)obj;
    uint16_t set = bit8(v_gameFrames + 1, 1) ? 0 : 8;
    if (!(rd16(v_random) & 0xF0)) set = 16;
    wr16(v_palette + 0x7A, rom16(GLOW + set));
    wr16(v_palette + 0x7C, rom16(GLOW + 2 + set));
    wr16(v_palette + 0x7E, rom16(GLOW + 4 + set));
}

/* $035682. Alive and dead (v_bossHealth 0, no flash under way), the flash, state $1E, the timer
 * stopped. Then the glow, the colours' flash, its arena x (+$5E), its state (the table at
 * $356D8 from $356FA). */
void HoneyviperRun(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 114 on entry, 108 on leaving),
     * the state's jump 50 */
    uint32_t c = 12;
    if (rd16(O(obj, 4))) {
        c += 12 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 10;
        else {
            wr8(v_flashFlags, 2);
            wr16(O(obj, 4), 0x1E);
            set8(v_timerStop, 0);
            c += 8 + 16 + 16 + 20;
        }
        cpu_charge_insn(c + 18);
        HoneyviperGlow(obj);
        cpu_charge_insn(20);
        FlashColoursDefault();
        wr16(O(obj, 0x5E), (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10))));
        c = 12 + 12 + 12;
    } else c += 10;
    cpu_charge_insn(c + 12 + 14 + 16 + 8);
    BossState(obj, 0x0356D8, 0x0356FA);
}

/* $035656. Type $E4, no shake asked (+$52), HoneyviperRun, still here, the segment it stands
 * on (+$48) gets +2's bit 0, and a shake asked for and bigger than the planes' takes them
 * (plane B half). */
void Honeyviper(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the callee's time its own), the median was 124 */
    wr16(O(obj, 0x52), 0);
    cpu_charge_insn(16 + 18);
    HoneyviperRun(obj);
    if (!rd16(obj)) { cpu_charge_insn(8 + 10 + 16); return; }
    set8(O(rd16(O(obj, 0x48)), 2), 0);
    uint16_t shake = rd16(O(obj, 0x52));
    if (!shake) { cpu_charge_insn(8 + 8 + 12 + 20 + 12 + 10 + 16); return; }
    if ((int16_t)(shake - rd16(v_shakeLevelA)) < 0) { cpu_charge_insn(8 + 8 + 12 + 20 + 12 + 8 + 12 + 10 + 16); return; }
    cpu_charge_insn(8 + 8 + 12 + 20 + 12 + 8 + 12 + 8 + 12 + 8 + 12 + 16);
    wr16(v_shakeLevelA, shake);
    wr16(v_shakeLevelB, (uint16_t)((int16_t)shake >> 1));
}

/* $0356FA. State 0, the head its own stand, every other object cleared. */
void HoneyviperInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), obj);
    ClearObjectsBut(0xE4, 0);
}

/* $03570E. State 2, eighteen objects from the head's slot set up as segments (type $E8, $C hit
 * points, every other one with +$21 $10), then the head itself, type $E4, at x $320 with the
 * third segment, $20 hit points, radius $E0, angle $70, the history all 0. State $10. */
void HoneyviperSpawn(uint16_t obj)
{
    wr16(O(obj, 4), 0x10);
    uint16_t o = obj;
    for (int i = 0; i < 18; i++) {
        wr16(o, 0xE8);
        wr16(O(o, 2), 0xC000);
        wr16(O(o, 0xE), 0x8300);
        wr32(O(o, 8), 0xEB654);
        wr8(O(o, 0x20), 0x20);
        wr16(O(o, 0x48), (uint16_t)(6 * i));
        wr8(O(o, 0x21), 0x50);
        if (i & 1) wr8(O(o, 0x21), 0x10);
        wr32(O(o, 0x2C), 0xFE02FE02);
        wr32(O(o, 0x28), 0xF20EF20E);
        wr16(O(o, 0x24), 0xC);
        wr16(O(o, 0x26), 0x50);
        wr8(O(o, 0x23), 4);
        o = O(o, 0x60);
    }
    wr16(obj, 0xE4);
    wr16(O(obj, 2), 0xCC00);
    wr16(O(obj, 0x10), 0x320);
    wr16(O(obj, 0x130), 0x320);
    wr8(O(obj, 0x23), 0x80);
    wr16(O(obj, 0x24), 0x20);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4C), 0);
    wr16(O(obj, 0x4E), 0);
    wr16(O(obj, 0x54), 0xE0);
    wr16(O(obj, 0x56), 0x70);
    wr16(O(obj, 0x5A), 0);
    wr16(O(obj, 0xBE), 0);
    HoneyviperFillAngles(0);
}

/* $035DF2. The radius (+$54) towards $C0 by $A, from above $C0 down, stopping at $C0. */
void HoneyviperDepth(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 90), move.w, cmpi.w, bpl.s, the
     * step's subi.w or addi.w, cmpi.w, bmi.s, the move, rts */
    uint16_t r = rd16(O(obj, 0x54));
    if ((int16_t)(r - 0xC0) >= 0) {
        r = (uint16_t)(r - 0xA);
        if ((int16_t)(r - 0xCB) < 0) { wr16(O(obj, 0x54), 0xC0); cpu_charge_insn(20 + 10 + 16 + 10 + 16 + 16); return; }
        wr16(O(obj, 0x54), r);
        cpu_charge_insn(20 + 10 + 16 + 8 + 12 + 16);
        return;
    }
    r = (uint16_t)(r + 0xA);
    if ((int16_t)(r - 0xB5) < 0) { wr16(O(obj, 0x54), r); cpu_charge_insn(20 + 8 + 16 + 10 + 12 + 16); return; }
    wr16(O(obj, 0x54), 0xC0);
    cpu_charge_insn(20 + 8 + 16 + 8 + 16 + 16);
}

/* $035FF6. The segments' radii (+$54), the radius split in $11s, the first d0+1 of 17 one
 * less than 25 less the count of $11s. */
void HoneyviperRadii(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 1070), moveq, move.w, bpl.s (or
     * moveq, move.w to the radius), a subtraction's subq.w, subi.w, bpl.s, addi.w, movea.w,
     * moveq, 17 moves with lea and dbf, movea.w, r + 1 subq.w with lea and dbf, rts */
    int16_t n = 25, r = (int16_t)rd16(O(obj, 0x54));
    uint32_t c = 4 + 12 + (r < 0 ? 8 + 4 + 12 : 10);
    if (r < 0) { r = 0; wr16(O(obj, 0x54), 0); }
    do {
        n--;
        r = (int16_t)(r - 0x11);
        c += 4 + 8 + (r >= 0 ? 10 : 8);
    } while (r >= 0);
    r = (int16_t)(r + 0x11);
    c += 8 + 8 + 4 + 17 * 30 + 4 + 8 + (uint32_t)(r + 1) * 34 + 4 + 16;
    for (int i = 0; i < 17; i++) wr16(O(SEGMENT(i), 0x54), (uint16_t)n);
    for (int i = 0; i <= r; i++) wr16(O(SEGMENT(i), 0x54), (uint16_t)(rd16(O(SEGMENT(i), 0x54)) - 1));
    cpu_charge_insn(c);
}

/* $036058. The bob of the head, 12 times the sine of the third segment's angle half a turn
 * on. -> d2 */
uint32_t HoneyviperBob(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 118), moveq, movea.l #, move.w,
     * addi.w, andi.w, move.w (d8,a0,d0.w), muls.w by 12, rts */
    uint16_t a = (uint16_t)(rd16(O(obj, 0x176)) + 0x100) & 0x1FE;
    uint32_t d2 = (uint32_t)((int32_t)(int16_t)rom16(SINE + a) * 12);
    cpu_charge_insn(4 + 12 + 12 + 8 + 8 + 14 + muls_cycles(12) + 16);
    reg_d2 = d2;
    return d2;
}

/* $03610E. The head's angle into the history (the rest shifted on), every segment placed on
 * the one before it from the history's every fourth entry plus its turn (+$BE times its rank)
 * at its radius times 4, the sines a quarter turn apart with the roll (+$5A) on the y's,
 * their +2 bit 0 and +$58 cleared. d2, $1FE. */
void HoneyviperPlace(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 8194), the start 28, the history's
     * 72 moves of 30 (34 the last), the set-up 96, a segment's 250 and its two muls.w by the
     * radius (254 the last), rts */
    uint32_t c = 28 + 72 * 30 + 4 + 96 + 4 + 16;
    uint16_t a = rd16(O(obj, 0x56));
    for (uint16_t i = 0; i < 0x48; i++) {
        uint16_t next = rd16((uint16_t)(HISTORY + 2 * i));
        wr16((uint16_t)(HISTORY + 2 * i), a);
        a = next;
    }
    clr8(O(obj, 2), 0);
    wr16(O(obj, 0x58), 0);
    uint16_t before = obj, roll = rd16(O(obj, 0x5A)), turn = 0;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x1FE;
    for (int i = 0; i < 17; i++) {
        uint16_t seg = SEGMENT(i);
        uint16_t ang = (uint16_t)(rd16((uint16_t)(HISTORY + 8 + 8 * i)) + turn) & 0x1FE;
        wr16(O(seg, 0x56), ang);
        int16_t sx = (int16_t)rom16(SINE + ang - 0x80);
        int16_t sy = (int16_t)rom16(SINE + ((uint16_t)(ang + roll) & 0x1FE));
        int16_t r = (int16_t)rd16(O(seg, 0x54));
        c += 250 + 2 * muls_cycles((uint16_t)r);
        wr32(O(seg, 0x44), (uint32_t)(((int32_t)sx * r) << 2) + rd32(O(before, 0x44)));
        wr32(O(seg, 0x40), (uint32_t)(((int32_t)sy * r) << 2) + rd32(O(before, 0x40)));
        clr8(O(seg, 2), 0);
        wr16(O(seg, 0x58), 0);
        before = seg;
        turn = (uint16_t)(turn + rd16(O(obj, 0xBE)));
    }
    cpu_charge_insn(c);
}

/* $035E8C. The lowest of the segments 7 to 11 (the biggest +$44) is what the head stands on
 * (+$48, +$4A), set at y $144. */
void HoneyviperLowest(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 340), movea.w twice, move.l, moveq,
     * a segment's cmp.l, bpl.s (or move.l, movea.w), lea, dbf, move.w twice, move.w #, rts */
    uint16_t low = SEGMENT(6);
    uint32_t y = rd32(O(low, 0x44));
    uint32_t c = 8 + 8 + 16 + 4 + 4 + 12 + 12 + 16 + 16;
    for (int i = 7; i <= 10; i++) {
        c += 18 + 8 + 10;
        if ((int32_t)(y - rd32(O(SEGMENT(i), 0x44))) >= 0) { c += 10; continue; }
        c += 8 + 16 + 4;
        y = rd32(O(SEGMENT(i), 0x44));
        low = SEGMENT(i);
    }
    wr16(O(obj, 0x48), low);
    wr16(O(obj, 0x4A), low);
    wr16(O(low, 0x14), 0x144);
    cpu_charge_insn(c);
}

/* $035EDC. The head's (or the tail's) art from 4 by its angle plus the roll, +$E's bit 4 for
 * the lower half, bit 3 for the left half. -> a0 (the object after) */
uint16_t HoneyviperHeadArt(uint16_t obj, uint16_t o, uint32_t arts, uint16_t n)
{
    /* charged by instruction (the 68000's times, asr.w #4 14), the median was 226 a pass */
    uint32_t c = 0;
    for (uint16_t k = 0; k <= n; k++) {
        uint16_t a = (uint16_t)(rd16(O(o, 0x56)) + rd16(O(obj, 0x5A))) & 0x1FE;
        c += 12 + 12 + 8 + 20 + 8;
        set8(O(o, 0xE), 4);
        if ((int16_t)(a - 0x100) >= 0) { c += 8 + 20; clr8(O(o, 0xE), 4); } else c += 10;
        c += 20 + 8;
        set8(O(o, 0xE), 3);
        if ((int16_t)(a - 0x180) >= 0) c += 10;
        else if ((int16_t)(a - 0x80) < 0) c += 8 + 8 + 10;
        else { c += 8 + 8 + 8 + 20; clr8(O(o, 0xE), 3); }
        c += 8 + 8 + 14 + 30 + 8 + (k < n ? 10 : 14 + 16);
        wr32(O(o, 8), rom32(arts + (uint16_t)(((a + 0x20) & 0xC0) >> 4)));
        o = O(o, 0x60);
    }
    cpu_charge_insn(c);
    return o;
}

/* $035F2C. n+1 segments' arts from 16 by their angle plus the roll, bit 3 for the left half.
 * -> a0 */
uint16_t HoneyviperSegmentArts(uint16_t obj, uint16_t o, uint32_t arts, uint16_t n)
{
    /* charged by instruction (the 68000's times, asr.w #3 12), the median was 166 a pass */
    uint32_t c = 0;
    for (uint16_t k = 0; k <= n; k++) {
        uint16_t a = (uint16_t)(rd16(O(o, 0x56)) + rd16(O(obj, 0x5A))) & 0x1FE;
        c += 12 + 12 + 8 + 20 + 8;
        set8(O(o, 0xE), 3);
        if ((int16_t)(a - 0x180) >= 0) c += 10;
        else if ((int16_t)(a - 0x80) < 0) c += 8 + 8 + 10;
        else { c += 8 + 8 + 8 + 20; clr8(O(o, 0xE), 3); }
        c += 8 + 8 + 12 + 30 + 8 + (k < n ? 10 : 14 + 16);
        wr32(O(o, 8), rom32(arts + (uint16_t)(((a + 0x10) & 0x1E0) >> 3)));
        o = O(o, 0x60);
    }
    cpu_charge_insn(c);
    return o;
}

/* $035EBE. The head's, the sixteen segments' and the tail's arts. */
void HoneyviperArts(uint16_t obj)
{
    /* charged by instruction, paid before each call (movea.w, movea.l #, moveq, bsr.s, the
     * tail's art run into), the fit was 38 on entry, 52 on leaving */
    cpu_charge_insn(4 + 12 + 4 + 18);
    uint16_t o = HoneyviperHeadArt(obj, obj, HEAD_ARTS, 0);
    cpu_charge_insn(12 + 4 + 18);
    o = HoneyviperSegmentArts(obj, o, SEGMENT_ARTS, 15);
    cpu_charge_insn(12 + 4);
    HoneyviperHeadArt(obj, o, TAIL_ARTS, 0);
}

/* the frame's end, the radii, the placing, the stand, the screen positions, the arts, the
 * head no lower than y $144. Charged by instruction, paid before each call, `c` the caller's,
 * `rts` 0 when the caller goes on after it (loc_35AD8) */
static void honeyviper_frame(uint16_t obj, uint16_t stand, uint32_t c, int rts)
{
    cpu_charge_insn(c + 18);
    HoneyviperRadii(obj);
    cpu_charge_insn(18);
    HoneyviperPlace(obj);
    cpu_charge_insn(18);
    HoneyviperLowest(obj);
    wr16(O(obj, 0x48), stand);
    cpu_charge_insn(16 + 4 + 4 + 20);                     /* move.w #, movea.w, moveq, jsr */
    MetaScreen(obj, obj, 17);
    cpu_charge_insn(18);
    HoneyviperArts(obj);
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x144) < 0) { cpu_charge_insn(16 + 10 + (rts ? 16 : 0)); return; }
    cpu_charge_insn(16 + 8 + 16 + (rts ? 16 : 0));
    wr16(O(obj, 0x14), 0x144);
}

/* loc_35868, the frame standing on the third segment */
static void honeyviper_frame_a(uint16_t obj, uint32_t c) { honeyviper_frame(obj, 0xC740, c, 1); }

/* loc_35AD8, the frame standing on the ninth, the head's roaming art by the frame */
static void honeyviper_frame_b(uint16_t obj, uint32_t c)
{
    honeyviper_frame(obj, 0xC980, c, 0);
    wr32(O(obj, 8), rom32(HEAD_ARTS2 + (rd16(v_gameFrames) & 4)));
    clr8(O(obj, 0xE), 4);
    cpu_charge_insn(12 + 8 + 30 + 20 + 16);               /* move.w, andi.w, move.l, bclr, rts */
}

/* $035D36. The frame from the head itself, the radii, the placing, the head its own stand,
 * the screen positions, the arts. */
void HoneyviperFrame(uint16_t obj)
{
    /* charged by instruction, paid before each call, the arts run into by bra.w (the fit was
     * 18 on entry, 82 on leaving) */
    cpu_charge_insn(18);
    HoneyviperRadii(obj);
    cpu_charge_insn(18);
    HoneyviperPlace(obj);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    cpu_charge_insn(12 + 12 + 4 + 4 + 20);
    MetaScreen(obj, obj, 17);
    cpu_charge_insn(10);
    HoneyviperArts(obj);
}

/* $0359BC. A shake of 1, the radius towards $C0, the angle swaying by 8 a frame, $18 frames
 * each way (+$4C the way, +$4E the frames), the third segment's x bobbing. */
void HoneyviperSway(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 34 on entry, 144 on leaving) */
    wr16(O(obj, 0x52), 1);
    cpu_charge_insn(16 + 18);
    HoneyviperDepth(obj);
    uint16_t a = rd16(O(obj, 0x56));
    uint32_t c = 12 + 12;
    if (!rd16(O(obj, 0x4C))) {
        a = (uint16_t)(a + 8);
        wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 1));
        c += 8 + 4 + 16;
        if ((int16_t)rd16(O(obj, 0x4E)) < 0) {
            c += 8 + 16 + 10 + 16;
            wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + 1));
            wr16(O(obj, 0x4E), 0x18);
        } else c += 10;
    } else {
        a = (uint16_t)(a - 8);
        wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 1));
        c += 10 + 4 + 16;
        if ((int16_t)rd16(O(obj, 0x4E)) < 0) {
            c += 8 + 16 + 16;
            wr16(O(obj, 0x4C), 0);
            wr16(O(obj, 0x4E), 0x18);
        } else c += 10;
    }
    wr16(O(obj, 0x56), a & 0x1F8);
    cpu_charge_insn(c + 8 + 12 + 18);
    wr32(O(obj, 0x130), rd32(O(obj, 0x130)) + HoneyviperBob(obj));
    cpu_charge_insn(24 + 16);
}

/* $0357C8. State $10, swaying in, past arena x $810, state $12 with $40 frames. */
void HoneyviperApproach(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 18 on entry, 188 on leaving) */
    cpu_charge_insn(18);
    HoneyviperSway(obj);
    if ((int16_t)(rd16(O(obj, 0x5E)) - 0x810) < 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x4C), 0);
        wr16(O(obj, 0x4E), 0x40);
        honeyviper_frame_a(obj, 16 + 12 + 16 + 16 + 16 + 10);
        return;
    }
    honeyviper_frame_a(obj, 16 + 10);
}

/* $035A02. States 4 and $12, a shake of 2, the angle by $10 towards $80 (up with +$4C 0), at
 * $80 after its frames, state on with a shake of 4 and the second segment's +$5E $A0. */
void HoneyviperEnter(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 34 on entry, 338 on leaving) */
    wr16(O(obj, 0x52), 2);
    cpu_charge_insn(16 + 18);
    HoneyviperDepth(obj);
    uint16_t a = (uint16_t)(rd16(O(obj, 0x56)) - 0x10);
    uint32_t c = 12 + 8 + 12;
    if (!rd16(O(obj, 0x4C))) { a = (uint16_t)(a + 0x20); c += 8 + 8; } else c += 10;
    a &= 0x1F0;
    wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 1));
    c += 8 + 16;
    if ((int16_t)rd16(O(obj, 0x4E)) >= 0) c += 10;
    else if (a != 0x80) c += 8 + 8 + 10;
    else {
        c += 8 + 8 + 8 + 16 + 16 + 16 + 16 + 16;
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x52), 4);
        wr16(O(obj, 0x4C), 0);
        wr16(O(obj, 0x4E), 0);
        wr16(O(obj, 0x11E), 0xA0);
    }
    wr16(O(obj, 0x56), a);
    honeyviper_frame_b(obj, c + 12 + 10);
}

/* $0357E8. State $12, HoneyviperEnter. */
void HoneyviperEnter2(uint16_t obj)
{
    HoneyviperEnter(obj);
}

/* $0362CE. Venom (type $1FC) spat from the head towards the player, out at 2 and 4 a frame
 * (+$4C, +$54), slowing by $1000 and $2000 (+$48, +$50) for 9 frames. */
void HoneyviperSpit(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    wr16(slot, 0x1FC);
    wr16(O(slot, 2), 0x8D00);
    wr16(O(slot, 0xE), 0xC400);
    wr16(O(slot, 8), 0xF00);
    wr16(O(slot, 0xA), 0xF0F0);
    wr8(O(slot, 0x21), 0xC0);
    wr8(O(slot, 0x23), 0x10);
    wr32(O(slot, 0x2C), 0xF20EF20E);
    wr32(O(slot, 0x28), 0xF010F010);
    wr16(O(slot, 0x26), 0x32);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr32(O(slot, 0x4C), 0x20000);
    wr32(O(slot, 0x54), 0x40000);
    wr32(O(slot, 0x48), 0x1000);
    wr32(O(slot, 0x50), 0x2000);
    wr16(O(slot, 0x58), 9);
    if ((int16_t)(rd16(PLAYER_OBJ + 0x10) - rd16(O(obj, 0x10))) < 0) {
        wr32(O(slot, 0x48), (uint32_t)-(int32_t)rd32(O(slot, 0x48)));
        wr32(O(slot, 0x4C), (uint32_t)-(int32_t)rd32(O(slot, 0x4C)));
    }
    wr32(O(slot, 0x18), rd32(O(slot, 0x4C)));
    wr32(O(slot, 0x1C), rd32(O(slot, 0x54)));
}

/* $035A4E. States 6, $14, $16, the counter up by 2, the angle swaying by 8 within $100-$17F
 * for random $18-$27 frames each way, in state 6, after its frames (+$5C), a spit and the turn
 * (state $C left of arena x $7C0, else 8) for $30 frames. */
void HoneyviperWander(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 244 on entry, 212 on leaving) */
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 2));
    uint16_t a = rd16(O(obj, 0x56)), t = (uint16_t)((rd8(v_random) & 0xF) + 0x18);
    uint32_t c = 20 + 12 + 12 + 8 + 8 + 12;
    if (!rd16(O(obj, 0x4C))) {
        int turn = 0;
        c += 8 + 8;
        if ((int16_t)(a - 0x180) >= 0 || (int16_t)(a - 0x100) < 0) {
            c += (int16_t)(a - 0x180) >= 0 ? 10 : 8 + 8 + 8;
            a = (uint16_t)(a + 8);
            wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 1));
            c += 4 + 16;
            if ((int16_t)rd16(O(obj, 0x4E)) < 0) { turn = 1; c += 8; } else c += 10;
        } else {
            c += 8 + 8 + 10;
            turn = 1;
        }
        if (turn) {
            c += 16 + 10 + 12;
            wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + 1));
            wr16(O(obj, 0x4E), t);
        }
    } else {
        int turn = 0;
        c += 10 + 8;
        if ((int16_t)(a - 0x180) >= 0) {
            c += 10;
            turn = 1;
        } else {
            a = (uint16_t)(a - 8);
            wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 1));
            c += 8 + 4 + 16;
            if ((int16_t)rd16(O(obj, 0x4E)) < 0) { turn = 1; c += 8; } else c += 10;
        }
        if (turn) {
            c += 16 + 12;
            wr16(O(obj, 0x4C), 0);
            wr16(O(obj, 0x4E), t);
        }
    }
    wr16(O(obj, 0x56), a & 0x1F8);
    c += 8 + 12 + 16;
    if (rd16(O(obj, 4)) == 0x14) { honeyviper_frame_b(obj, c + 10); return; }
    c += 8 + 16;
    if (rd16(O(obj, 4)) == 0x16) { honeyviper_frame_b(obj, c + 10); return; }
    wr16(O(obj, 0x5C), (uint16_t)(rd16(O(obj, 0x5C)) - 1));
    c += 8 + 16;
    if ((int16_t)rd16(O(obj, 0x5C)) >= 0) { honeyviper_frame_b(obj, c + 10); return; }
    cpu_charge_insn(c + 8 + 18);
    HoneyviperSpit(obj);
    wr16(O(obj, 0x4C), 0x30);
    if ((int16_t)(rd16(O(obj, 0x5E)) - 0x7C0) < 0) { wr16(O(obj, 4), 0xC); c = 16 + 16 + 10 + 16; }
    else { wr16(O(obj, 4), 8); c = 16 + 16 + 8 + 16 + 10; }
    honeyviper_frame_b(obj, c);
}

/* $0357EC. State $14, after its frames, sound $48, a shake of 8, the boss message, state $16,
 * wandering. */
void HoneyviperRoar(uint16_t obj)
{
    /* charged by instruction, paid before each call (Wander run into by bra.w) */
    wr16(O(obj, 0x5C), (uint16_t)(rd16(O(obj, 0x5C)) - 1));
    if ((int16_t)rd16(O(obj, 0x5C)) >= 0) { cpu_charge_insn(16 + 10); HoneyviperWander(obj); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    cpu_charge_insn(16 + 12 + 16 + 8 + 20);
    QueueSoundUnless2(0x48);
    wr16(O(obj, 0x52), 8);
    cpu_charge_insn(16 + 4 + 20);
    MessageStart(3);
    cpu_charge_insn(10);
    HoneyviperWander(obj);
}

/* $035814. State $16, once the stage timer is set, state 6 with 8 frames, the second
 * segment's +$5E $60, the flash off, the camera's least x $A0 less, wandering. */
void HoneyviperStart(uint16_t obj)
{
    /* charged by instruction, paid before the run into Wander (the fit was 22) */
    if (rd16(v_stageTimer)) { cpu_charge_insn(12 + 10); HoneyviperWander(obj); return; }
    wr16(O(obj, 4), 6);
    wr16(O(obj, 0x5C), 8);
    wr16(O(obj, 0x11E), 0x60);
    wr8(v_flashFlags, 0);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0xA0));
    cpu_charge_insn(12 + 12 + 16 + 16 + 16 + 16 + 20 + 10);
    HoneyviperWander(obj);
}

/* $03583C. State 8, turning right, the angle by 8 to $70 after its frames, then state $A. */
void HoneyviperTurnRight(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 18 on entry, 228 on leaving) */
    cpu_charge_insn(18);
    HoneyviperDepth(obj);
    uint16_t a = (uint16_t)(rd16(O(obj, 0x56)) + 8) & 0x1F8;
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) - 1));
    uint32_t c = 12 + 8 + 8 + 16;
    if ((int16_t)rd16(O(obj, 0x4C)) >= 0) c += 10;
    else if (a != 0x70) c += 8 + 8 + 10;
    else {
        c += 8 + 8 + 8 + 16 + 16 + 16;
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x4C), 0);
        wr16(O(obj, 0x4E), 0);
    }
    wr16(O(obj, 0x56), a);
    honeyviper_frame_a(obj, c + 12);
}

/* loc_3590C, back to the entrance (state 4) for $40 frames, $100 to the next spit, `c` the
 * caller's charge, the way's move included */
static void honeyviper_return(uint16_t obj, uint16_t way, uint32_t c)
{
    wr16(O(obj, 0x4C), way);
    wr16(O(obj, 4), 4);
    wr16(O(obj, 0x4E), 0x40);
    wr16(O(obj, 0x5C), 0x100);
    honeyviper_frame_a(obj, c + 16 + 16 + 16 + 10);
}

/* $035898. State $A, swaying right, the counter down, out, back to the entrance. At angle 0
 * on the way back left of arena x $710, the turn left (state $C). With the counter at $12 or
 * more, a random bit, at angle 0 on the way out, the dive (state $18). */
void HoneyviperRight(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 18 on entry, 292 on leaving) */
    cpu_charge_insn(18);
    HoneyviperSway(obj);
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 1));
    if ((int16_t)rd16(v_bossCounter) < 0) { honeyviper_return(obj, 0, 20 + 10 + 16); return; }
    uint32_t c = 20 + 12 + 16;
    if (rd16(O(obj, 0x56))) c += 10;
    else {
        c += 8 + 12;
        if (!rd16(O(obj, 0x4C))) c += 10;
        else {
            c += 8 + 16;
            if ((int16_t)(rd16(O(obj, 0x5E)) - 0x710) >= 0) c += 10;
            else {
                wr16(O(obj, 4), 0xC);
                wr16(O(obj, 0x4C), 0);
                honeyviper_frame_a(obj, c + 8 + 16 + 16 + 10);
                return;
            }
        }
    }
    c += 16;
    if ((int16_t)(rd16(v_bossCounter) - 0x12) < 0) { honeyviper_frame_a(obj, c + 10); return; }
    c += 12 + 16;
    if (!bit8(v_random + 1, 0)) { honeyviper_frame_a(obj, c + 10); return; }
    c += 12 + 16;
    if (rd16(O(obj, 0x56))) { honeyviper_frame_a(obj, c + 10); return; }
    c += 12 + 12;
    if (rd16(O(obj, 0x4C))) { honeyviper_frame_a(obj, c + 10); return; }
    wr16(O(obj, 4), 0x18);
    wr16(O(obj, 0x4C), 0);
    honeyviper_frame_a(obj, c + 12 + 16 + 16 + 10);
}

/* $035922. State $C, turning left, the angle by -8 to $90 after its frames, then state $E. */
void HoneyviperTurnLeft(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 18 on entry, 266 on leaving) */
    cpu_charge_insn(18);
    HoneyviperDepth(obj);
    uint16_t a = (uint16_t)(rd16(O(obj, 0x56)) - 8) & 0x1F8;
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) - 1));
    uint32_t c = 12 + 8 + 8 + 16;
    if ((int16_t)rd16(O(obj, 0x4C)) >= 0) c += 10;
    else if (a != 0x90) c += 8 + 8 + 10;
    else {
        c += 8 + 8 + 8 + 16 + 16 + 16;
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x4C), 1);
        wr16(O(obj, 0x4E), 0);
    }
    wr16(O(obj, 0x56), a);
    honeyviper_frame_a(obj, c + 12 + 10);
}

/* $035954. State $E, swaying left, the counter out, back to the entrance the other way. At
 * angle $100 on the way out right of arena x $870, the turn right (state 8). With the counter
 * at $12 or more, a random bit clear, at $100 on the way back, the dive the other way. */
void HoneyviperLeft(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 18 on entry, 300 on leaving) */
    cpu_charge_insn(18);
    HoneyviperSway(obj);
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 1));
    if ((int16_t)rd16(v_bossCounter) < 0) { honeyviper_return(obj, 1, 20 + 10 + 16 + 10); return; }
    uint32_t c = 20 + 12 + 16;
    if (rd16(O(obj, 0x56)) != 0x100) c += 10;
    else {
        c += 8 + 12;
        if (rd16(O(obj, 0x4C))) c += 10;
        else {
            c += 8 + 16;
            if ((int16_t)(rd16(O(obj, 0x5E)) - 0x870) < 0) c += 10;
            else {
                wr16(O(obj, 4), 8);
                wr16(O(obj, 0x4C), 0);
                honeyviper_frame_a(obj, c + 8 + 16 + 16 + 10);
                return;
            }
        }
    }
    c += 16;
    if ((int16_t)(rd16(v_bossCounter) - 0x12) < 0) { honeyviper_frame_a(obj, c + 10); return; }
    c += 12 + 16;
    if (bit8(v_random + 1, 0)) { honeyviper_frame_a(obj, c + 10); return; }
    c += 12 + 16;
    if (rd16(O(obj, 0x56)) != 0x100) { honeyviper_frame_a(obj, c + 10); return; }
    c += 12 + 12;
    if (!rd16(O(obj, 0x4C))) { honeyviper_frame_a(obj, c + 10); return; }
    wr16(O(obj, 4), 0x18);
    wr16(O(obj, 0x4C), 2);
    honeyviper_frame_a(obj, c + 12 + 16 + 16 + 10);
}

/* $035B24. State $18, the counter down, a shake of 1, the bob, the angle by 8 towards $180,
 * there and at y $142 or lower, sound $DA, y $144, a shake of 8, the coil (state $1A). */
void HoneyviperDive(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 54 on entry, 286 on leaving) */
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 1));
    wr16(O(obj, 0x52), 1);
    cpu_charge_insn(20 + 16 + 18);
    wr32(O(obj, 0x130), rd32(O(obj, 0x130)) + HoneyviperBob(obj));
    uint16_t a = rd16(O(obj, 0x56));
    uint32_t c = 24 + 12 + 8;
    if (a == 0x180) {
        c += 8 + 16;
        if ((int16_t)(rd16(O(obj, 0x14)) - 0x142) < 0) { honeyviper_frame_a(obj, c + 10); return; }
        cpu_charge_insn(c + 12 + 8 + 20);
        QueueSoundUnless2(0xDA);
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x14), 0x144);
        wr16(O(obj, 0x52), 8);
        honeyviper_frame_a(obj, 16 + 16 + 16 + 10);
        return;
    }
    c += 10 + 12;
    if (!rd16(O(obj, 0x4C))) {
        a = (uint16_t)(a + 8);
        c += 8 + 4 + 10;
    } else {
        a = (uint16_t)(a - 8);
        wr16(O(obj, 0x4E), 0x18);
        c += 10 + 4 + 16;
    }
    wr16(O(obj, 0x56), a & 0x1F8);
    honeyviper_frame_a(obj, c + 8 + 12 + 10);
}

/* $035B88. State $1A, coiling, still, the angle by $20 and the roll by 8, back and forth
 * about $80, the radius up by 4 to $1A0, then sound $D7, a shake of 8, the history all $80,
 * no turn or roll, the frame, and the leap, right at 2.5 (left when the player is to the
 * left) and up at 5.5, the counter down $34 (state $1C). d2, the roll. */
void HoneyviperCoil(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 202 on entry, 162 on leaving) */
    wr32(O(obj, 0x18), 0);
    uint16_t a = rd16(O(obj, 0x56)), roll = rd16(O(obj, 0x5A));
    uint32_t c = 24 + 12 + 12 + 12;
    if (rd16(O(obj, 0x4C))) {
        roll = (uint16_t)(roll - 8);
        a = (uint16_t)(a - 0x20) & 0x1E0;
        c += 8 + 4 + 8 + 8 + 8;
        if (a == 0x80) { wr16(O(obj, 0x4C), 0); c += 8 + 16 + 10; } else c += 10;
    } else {
        roll = (uint16_t)(roll + 8);
        a = (uint16_t)(a + 0x20) & 0x1E0;
        c += 10 + 4 + 8 + 8 + 8;
        if (a == 0x80) { wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + 1)); c += 8 + 16; } else c += 10;
    }
    wr16(O(obj, 0x56), a);
    roll &= 0x1FE;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | roll;
    wr16(O(obj, 0x5A), roll);
    wr16(O(obj, 0x54), (uint16_t)(rd16(O(obj, 0x54)) + 4));
    c += 12 + 8 + 12 + 16 + 16;
    if ((int16_t)(rd16(O(obj, 0x54)) - 0x1A0) < 0) {
        cpu_charge_insn(c + 10 + 18);
        HoneyviperRadii(obj);
        cpu_charge_insn(18);
        HoneyviperPlace(obj);
        wr16(O(obj, 0x48), obj);
        wr16(O(obj, 0x4A), obj);
        cpu_charge_insn(12 + 12 + 4 + 4 + 20);
        MetaScreen(obj, obj, 17);
        cpu_charge_insn(18);
        HoneyviperArts(obj);
        wr32(O(obj, 8), 0xEB696);
        wr16(O(obj, 0xE), rd16(O(obj, 0xE)) & 0xE7FF);
        cpu_charge_insn(24 + 12 + 8 + 12 + 16);
        return;
    }
    cpu_charge_insn(c + 8 + 8 + 20);
    QueueSoundUnless2(0xD7);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x52), 8);
    wr16(O(obj, 0x54), 0x1A0);
    wr16(O(obj, 0x56), 0x80);
    cpu_charge_insn(16 + 16 + 16 + 8 + 12 + 18);
    HoneyviperFillAngles(0x80);
    wr16(O(obj, 0xBE), 0);
    wr16(O(obj, 0x5A), 0);
    cpu_charge_insn(16 + 16 + 18);
    HoneyviperFrame(obj);
    wr32(O(obj, 0x18), 0x28000);
    wr32(O(obj, 0x1C), 0xFFFA8000);
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x34));
    uint16_t dx, dy;
    uint32_t one;
    cpu_charge_insn(24 + 24 + 20 + 20);
    PlayerDistance(obj, &dx, &dy, &one);
    if ((int16_t)dx < 0) { wr32(O(obj, 0x18), 0xFFFD8000); cpu_charge_insn(4 + 8 + 24 + 16); }
    else cpu_charge_insn(4 + 10 + 16);
}

/* $035C6C. State $1C, the leap, the angle by $10, the roll by 2 and the turn (+$BE) by 2 the
 * other way, back and forth to a turn of $1C (+$4E the way), the history all the angle, the
 * radius down by 8 to $120, falling by $2400 a frame, down at y $138 or lower, sound $48, a
 * shake of 8, y $138, the angle $180, no roll or turn, and the sway (state 8 or $C by the
 * player's side) with the history wound 10 a step. d2, the turn. */
void HoneyviperLeap(uint16_t obj)
{
    /* charged by instruction, paid before each call, the frame run into (the fit was 162 on
     * entry, 106 on leaving) */
    uint16_t a = rd16(O(obj, 0x56)), roll = rd16(O(obj, 0x5A)), turn = rd16(O(obj, 0xBE));
    uint32_t c = 12 + 12 + 12 + 12;
    if (rd16(O(obj, 0x4E))) {
        roll = (uint16_t)(roll + 2);
        a = (uint16_t)(a + 0x10);
        turn = (uint16_t)(turn - 2);
        c += 8 + 4 + 8 + 4 + 8;
        if (turn == 0xFFE4) { wr16(O(obj, 0x4E), 0); c += 8 + 16 + 10; } else c += 10;
    } else {
        roll = (uint16_t)(roll - 2);
        a = (uint16_t)(a - 0x10);
        turn = (uint16_t)(turn + 2);
        c += 10 + 4 + 8 + 4 + 8;
        if (turn == 0x1C) { wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) + 1)); c += 8 + 16; } else c += 10;
    }
    a &= 0x1FE;
    wr16(O(obj, 0x56), a);
    wr16(O(obj, 0xBE), turn);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | turn;
    wr16(O(obj, 0x5A), roll & 0x1FE);
    cpu_charge_insn(c + 8 + 12 + 12 + 8 + 12 + 18);
    HoneyviperFillAngles(a);
    wr16(O(obj, 0x54), (uint16_t)(rd16(O(obj, 0x54)) - 8));
    c = 16 + 16;
    if ((int16_t)(rd16(O(obj, 0x54)) - 0x120) < 0) { wr16(O(obj, 0x54), 0x120); c += 8 + 16; } else c += 10;
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2400);
    c += 32;
    if ((int32_t)rd32(O(obj, 0x1C)) < 0) { cpu_charge_insn(c + 10); HoneyviperFrame(obj); return; }
    c += 8 + 16;
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x138) < 0) { cpu_charge_insn(c + 10); HoneyviperFrame(obj); return; }
    cpu_charge_insn(c + 8 + 8 + 20);
    QueueSoundUnless2(0x48);
    wr16(O(obj, 0x52), 8);
    wr16(O(obj, 0x14), 0x138);
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 0x56), 0x180);
    wr16(O(obj, 0xBE), 0);
    wr16(O(obj, 0x5A), 0);
    uint16_t dx, dy;
    uint32_t one;
    cpu_charge_insn(16 + 16 + 24 + 16 + 16 + 16 + 20);
    PlayerDistance(obj, &dx, &dy, &one);
    if ((int16_t)dx < 0) {
        wr16(O(obj, 4), 8);
        wr16(O(obj, 0x4C), 0);
        cpu_charge_insn(4 + 8 + 16 + 16 + 4 + 18);
        HoneyviperFillAnglesStep(obj, 10);
        cpu_charge_insn(10);
    } else {
        wr16(O(obj, 4), 0xC);
        wr16(O(obj, 0x4C), 1);
        cpu_charge_insn(4 + 10 + 16 + 16 + 4 + 18);
        HoneyviperFillAnglesStep(obj, (uint16_t)-10);
    }
    HoneyviperFrame(obj);
}

/* $035D54. State $1E, dead, v_spawnDelay 3, every object harmless, the head's +2 0, $C0
 * frames, the head's picture as a piece (type $EC, the head's arts) in a free slot, the
 * seventeen segments pieces too (the last with the tail's arts). */
void HoneyviperDie(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(v_spawnDelay, 3);
    ObjectsHarmless();
    wr16(O(obj, 2), 0);
    wr16(O(obj, 0x4C), 0xC0);
    uint16_t slot, type;
    if (FreeOrSpareSlot(&slot, &type)) {
        wr16(slot, 0xEC);
        wr16(O(slot, 4), 0);
        wr16(O(slot, 2), 0xCD00);
        wr16(O(slot, 0xE), 0x8300);
        wr32(O(slot, 8), 0xEB654);
        wr32(O(slot, 0x4C), HEAD_ARTS);
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        wr16(O(slot, 0x48), 0);
    }
    for (int i = 0; i < 17; i++) {
        wr16(SEGMENT(i), 0xEC);
        wr16(O(SEGMENT(i), 2), 0xCD00);
        wr32(O(SEGMENT(i), 0x4C), SEGMENT_ARTS);
        wr16(O(SEGMENT(i), 4), 0);
    }
    wr32(O(SEGMENT(16), 0x4C), TAIL_ARTS);
}

/* $035DDC. State $20, the flash $C0 frames, then every object cleared. */
void HoneyviperDead(uint16_t obj)
{
    FlashLine1();
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) - 1));
    if ((int16_t)rd16(O(obj, 0x4C)) >= 0) return;
    ClearObjectsBut(0, 0);
}

/* $0361DE. Type $E8, a segment, no lower than y $144. */
void HoneyviperSegment(uint16_t obj)
{
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x144) < 0) return;
    wr16(O(obj, 0x14), 0x144);
}

/* $0361EE. Type $EC, a piece, after its frames, state 1 falling from 4 a frame up, plane A
 * shaken (4), a spark (Spark88) rising from it, sound $C1. Falling by $4000 a frame, turning
 * by $20, its art from its table (+$4C, a segment's 16, or the head's and tail's 4) by the
 * angle, flipped by the half. */
void HoneyviperPiece(uint16_t obj)
{
    if (!rd16(O(obj, 4))) {
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
        if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 1));
        wr16(O(obj, 2), 0xCF00);
        wr16(v_shakeLevelA, 4);
        wr32(O(obj, 0x1C), 0xFFFC0000);
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) return;
        wr32(O(slot, 8), 0xE9560);
        Spark88(slot);
        wr8(O(slot, 0x20), 0);
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        wr32(O(slot, 0x1C), 0xFFFE0000);
        QueueSoundUnless2(0xC1);
        return;
    }
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    uint32_t arts = rd32(O(obj, 0x4C));
    uint16_t a = (uint16_t)(rd16(O(obj, 0x56)) + 0x20) & 0x1E0;
    wr16(O(obj, 0x56), a);
    set8(O(obj, 0xE), 3);
    if ((int16_t)(a - 0x180) < 0 && (int16_t)(a - 0x80) >= 0) clr8(O(obj, 0xE), 3);
    if (arts == SEGMENT_ARTS) {
        wr32(O(obj, 8), rom32(arts + (uint16_t)((int16_t)a >> 3)));
        return;
    }
    set8(O(obj, 0xE), 4);
    if ((int16_t)(a - 0x100) >= 0) clr8(O(obj, 0xE), 4);
    wr32(O(obj, 8), rom32(arts + (uint16_t)(((int16_t)a >> 4) & 0xC)));
}

/* $036368. Type $1FC, the venom, deleted outside arena x $6D0-$8AF or while v_spawnDelay is
 * not negative. Hit (+$22 bit 7), still and a puff (by the player's shot, a big health pickup,
 * unseen). Else bouncing between y $CC and $144, at the edges its speeds set again with the
 * y reversed, slowing 9 frames, the shots' flip. */
void Venom(uint16_t obj)
{
    uint16_t x = (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10)));
    if ((int16_t)(x - 0x8B0) >= 0 || (int16_t)(x - 0x6D0) < 0 || (int16_t)rd16(v_spawnDelay) >= 0) {
        set8(O(obj, 2), 4);
        return;
    }
    if (bit8(O(obj, 0x22), 7)) {
        clr8(O(obj, 0x22), 7);
        if (bit8(O(obj, 0x22), 4)) {
            clr8(O(obj, 0x22), 4);
            uint16_t slot, type;
            if (FreeSlot28(&slot, &type)) {
                wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
                wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
                DropHealthBig(slot);
            }
        }
        wr32(O(obj, 0x18), 0);
        wr32(O(obj, 0x1C), 0);
        PuffBurst(obj);
        return;
    }
    int turn;
    if ((int16_t)rd16(O(obj, 0x50)) >= 0) turn = (int16_t)(rd16(O(obj, 0x14)) - 0x144) >= 0;
    else turn = (int16_t)(rd16(O(obj, 0x14)) - 0xCC) < 0;
    if (turn) {
        wr32(O(obj, 0x18), rd32(O(obj, 0x4C)));
        wr32(O(obj, 0x54), (uint32_t)-(int32_t)rd32(O(obj, 0x54)));
        wr32(O(obj, 0x50), (uint32_t)-(int32_t)rd32(O(obj, 0x50)));
        wr32(O(obj, 0x1C), rd32(O(obj, 0x54)));
        wr16(O(obj, 0x58), 9);
    }
    wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) - 1));
    if ((int16_t)rd16(O(obj, 0x58)) >= 0) {
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - rd32(O(obj, 0x48)));
        wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - rd32(O(obj, 0x50)));
    }
    wr16(O(obj, 0xE), (uint16_t)((rd16(O(obj, 0xE)) & 0xE7FF) | rd16(v_shotFlip)));
}
