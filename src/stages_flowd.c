/* The stages' flow D (v_stageGroup $C, stages 20 to 24), the states StageFlowD runs each frame
 * from the table at $F0FC, the player at $FFA400 as the object (a5). Stage 20 flies through
 * space (the asteroids' spawner), its end the dive onto the planet, a perspective floor drawn
 * through the H-interrupt's scroll tables, then stage 21's climb and its boss, stage 22's end
 * (from step $40) rides the platforms (type $3E0) up to Wolf Garopa, stage 24's start (from
 * step $76) scrolls right to Z-Leo. The steps $4E to $54, $7C, $7E, $8A and $8C never ran in
 * the recorded runs, ported from the listing. Alien Soldier's own code. */
#include "game.h"

#define STAGE_SIGNAL  0xA958u            /* byte, $80 while the stage goes on, $40 at the dive, 1 when done, 0 waiting */
#define DRIFT_Y       0xA960u            /* long, the camera's y step a frame (16.16) */
#define DRIFT_SUM     0xA964u            /* long, the y steps summed */
#define DRIFT_BAND    0xA968u            /* word, bit 8 of the sum last frame */
#define DRIFT_CROSSED 0xA96Au            /* byte, 1 the frame the sum crosses a band of $100 */
#define SCROLL_X      0x8062u            /* long, the scroll's speed (16.16) */
#define SCROLL_PHASE  0x8066u            /* long, the scroll's position, its high word the scroll word */
#define SCROLL_PHASE2 0x806Au            /* long, a second position (the near rows) */
#define FLOOR_TOP     0x9D90u            /* long, the floor's top in 16.16, its high word read as a word too */
#define FLOOR_CUT     0x9D94u            /* word, the row the floor's far edge is cut at */
#define FLOOR_SHIFT   0x9D96u            /* long, the floor's sideways position (16.16) */
#define FLOOR_SPEED_X 0x9D9Eu            /* long, the floor's sideways speed */
#define FLOOR_SPEED_Y 0x9DA2u            /* long, the floor's forward speed */
#define FLOOR_PHASE   0x9DA6u            /* long, the floor's sideways phase */
#define FLOOR_DEPTH   0x9DAAu            /* long, the floor's depth (its high word the rows) */
#define FLOOR_TINT    0x9DAEu            /* word, the palette's tint level */
#define FLOW_TIMER    0x9DB0u            /* word, a state's frames left */
#define FLOOR_CAM_Y   0x9DB2u            /* long, plane B's y from the depth */
#define LAND_SPEED    0x9DB6u            /* long, plane B's y speed on landing */
#define CHUNKS_OWED   0x9DBAu            /* byte, stage 22's chunks to redraw once the camera is past $200 */
#define WALL_X        0x9DFCu            /* word, the wall's VRAM column being drawn ($80 a frame) */
#define WALL_ROW      0x9DFEu            /* word, the wall's rows drawn */
#define FLOOR_TABLE   0x9D80u            /* 8 words, the floor's scroll words by shift */
#define BAND_SCROLL   0xE482u            /* plane A's scroll words by band of 16 lines, 32 bytes apart */
#define LINE_SCROLL   0xE480u            /* plane A's line scroll words, 4 bytes apart */
#define LINE_SCROLL_B 0xE580u            /* plane B's, the second half */
#define SPRITE_Y      0xEC00u            /* the sprites' y words the floor's objects read */
#define PLANE_A       0x011326u          /* the planes' descriptors (stages_scroll.c) */
#define PLANE_C       0x011346u
#define TRANSITION    0xC620u            /* the transition's record (BeginTransition) */
#define PLAYER        0xA400u
#define GAME_FLAG     0xA209u            /* byte, bit 0 set by the game over screen */
#define STAGE_MUSIC   0xA230u            /* the stage's music, 0 for none */
#define SHIP_STATE    0x8128u            /* word, reused as a counter here */
#define PLATFORM_A    0xDB20u            /* the platforms' slots (type $3E0), the launcher's ($3C8) */
#define PLATFORM_B    0xDB80u
#define LAUNCHER      0xDBE0u

static void next_step(void) { wr16(v_stageStep, (uint16_t)(rd16(v_stageStep) + 2)); }

/* ---- stage 20, space, and the dive ---- */

/* $00FB72. The scroll's position on by its speed, plane A's 192 line scroll words (4 bytes
 * apart) its high word. */
void SpaceScroll(void)
{
    cpu_charge_insn(70 + 26 * 191 + 30 + 16);   /* by instruction (the 68000's times) */
    uint32_t d0 = rd32(SCROLL_PHASE) + rd32(SCROLL_X);
    wr32(SCROLL_PHASE, d0);
    uint16_t w = (uint16_t)(d0 >> 16);
    uint16_t a0 = LINE_SCROLL;
    for (int k = 0xBF; k >= 0; k--, a0 += 4) wr16(a0, w);
}

/* $00FBD8. The floor's words, the depth and plane B's y on by the forward speed, the phase by
 * the sideways speed, its high word and that halved 1 to 6 times make the table of 8 words at
 * $9D80 (4, twice), the four from the entry the sprite's y low bits name (halved on the odd
 * frames) fill plane A's 48 bands of 4 scroll words, plane B's y from its long (halved on the
 * even frames). Leaves d2 as the 68k does. */
void FloorScroll(void)
{
    uint32_t d0 = rd32(FLOOR_SPEED_Y);
    wr32(FLOOR_DEPTH, rd32(FLOOR_DEPTH) + d0);
    wr32(FLOOR_CAM_Y, rd32(FLOOR_CAM_Y) + d0);
    d0 = rd32(FLOOR_PHASE) + rd32(FLOOR_SPEED_X);
    wr32(FLOOR_PHASE, d0);
    uint16_t w0 = (uint16_t)(d0 >> 16);
    uint16_t w1 = (uint16_t)((int16_t)w0 >> 1), w2 = (uint16_t)((int16_t)w0 >> 2), w3 = (uint16_t)((int16_t)w0 >> 3);
    uint16_t a0 = FLOOR_TABLE;
    for (int k = 1; k >= 0; k--) {
        wr16(a0, w0); a0 += 2;
        wr16(a0, w1); a0 += 2;
        wr16(a0, w2); a0 += 2;
        wr16(a0, w3); a0 += 2;
    }
    /* charged by instruction (the 68000's times), 412, the halving's 10 or 40, 3,604, the camera's
     * 10 or 18, 32 */
    cpu_charge_insn(412 + (bit8(0xA001, 0) ? 40 : 10) + 3604 + (bit8(0xA001, 0) ? 10 : 18) + 32);
    uint16_t i = (uint16_t)((rd16(SPRITE_Y + 2) & 3) << 1);
    a0 = (uint16_t)(FLOOR_TABLE + i);
    uint16_t d0w = rd16(a0), d1 = rd16((uint16_t)(a0 + 2)), d2 = rd16((uint16_t)(a0 + 4)), d3 = rd16((uint16_t)(a0 + 6));
    if (bit8(0xA001, 0)) {
        d0w = (uint16_t)((int16_t)d0w >> 1);
        d1 = (uint16_t)((int16_t)d1 >> 1);
        d2 = (uint16_t)((int16_t)d2 >> 1);
        d3 = (uint16_t)((int16_t)d3 >> 1);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    a0 = BAND_SCROLL;
    for (int k = 0x2F; k >= 0; k--) {
        wr16(a0, d0w); a0 += 4;
        wr16(a0, d1); a0 += 4;
        wr16(a0, d2); a0 += 4;
        wr16(a0, d3); a0 += 4;
    }
    uint32_t y = rd32(FLOOR_CAM_Y);
    if (!bit8(0xA001, 0)) y = (uint32_t)((int32_t)y >> 1);
    wr32(v_camBY, y);
}

/* $00FBA8. The floor's speeds ease, the forward one down $40 a frame while it is positive or
 * at least -$0.7F80, the sideways one likewise to -$0.8000, then the floor's words. */
void FloorEase(void)
{
    /* charged by instruction (the 68000's times), 54 or 84 each speed, it runs on into FloorScroll */
    cpu_charge_insn(((int16_t)rd16(FLOOR_SPEED_Y) < 0 && (int32_t)(rd32(FLOOR_SPEED_Y) - 0xFFFF8080u) >= 0 ? 84 : 54)
                    + ((int16_t)rd16(FLOOR_SPEED_X) < 0 && (int32_t)(rd32(FLOOR_SPEED_X) - 0xFFFF8000u) >= 0 ? 84 : 54));
    if ((int16_t)rd16(FLOOR_SPEED_Y) >= 0 || (int32_t)(rd32(FLOOR_SPEED_Y) - 0xFFFF8080u) >= 0)
        wr32(FLOOR_SPEED_Y, rd32(FLOOR_SPEED_Y) - 0x40);
    if ((int16_t)rd16(FLOOR_SPEED_X) >= 0 || (int32_t)(rd32(FLOOR_SPEED_X) - 0xFFFF8000u) >= 0)
        wr32(FLOOR_SPEED_X, rd32(FLOOR_SPEED_X) - 0x40);
    FloorScroll();
}

/* $00FB3A. The camera's y on by the drift, summed, the frame the sum crosses a band of $100
 * flagged. */
void DriftY(void)
{
    uint32_t d0 = rd32(DRIFT_Y);
    wr32(v_camY, rd32(v_camY) + d0);
    wr32(DRIFT_SUM, rd32(DRIFT_SUM) + d0);
    wr8(DRIFT_CROSSED, 0);
    uint16_t band = (uint16_t)(rd16(DRIFT_SUM) & 0x100);
    if (band == rd16(DRIFT_BAND)) return;
    wr8(DRIFT_CROSSED, (uint8_t)(rd8(DRIFT_CROSSED) + 1));
    wr16(DRIFT_BAND, band);
}

/* ($00FB24, inside FlowD04's routine) The drift, then plane A's row at (0, y - $F8). */
static void drift_row(uint32_t c)
{
    cpu_charge_insn(c + 18);                     /* the caller's, bsr.s */
    DriftY();
    cpu_charge_insn(4 + 12 + 8 + 12 + 10);
    DrawRow(0, (uint16_t)(rd16(v_camY) - 0xF8), PLANE_A);
}

/* $00F1EC. Step 2, the scroll and the floor's words, the scroll's speed down $100 a frame, the
 * drift down $80, while the drift's whole part is -4 or more the drift, then the next step,
 * the signal cleared. */
void FlowD02(uint16_t obj)
{
    (void)obj;
    /* charged by instruction (the 68000's times), paid before each call */
    cpu_charge_insn(18);
    SpaceScroll();
    cpu_charge_insn(18);
    FloorEase();
    wr32(SCROLL_X, rd32(SCROLL_X) - 0x100);
    wr32(DRIFT_Y, rd32(DRIFT_Y) - 0x80);
    if ((int16_t)(rd16(DRIFT_Y) - 0xFFFC) >= 0) {
        cpu_charge_insn(32 + 32 + 16 + 10);
        DriftY();
        return;
    }
    next_step();
    wr8(STAGE_SIGNAL, 0);
    cpu_charge_insn(32 + 32 + 16 + 12 + 16 + 16 + 16);
}

/* $00F19A. Step 0, the next step, the signal $80, the drift's sum and band cleared, the scroll
 * speed and the drift 1.0, the floor's speeds $0.7000 and $0.C000, register $B 3, the scroll
 * modes 1, the asteroids' spawner (type $3AC) in slot $C620, then step 2's frame. */
void FlowD00(uint16_t obj)
{
    next_step();
    wr8(STAGE_SIGNAL, 0x80);
    wr32(DRIFT_SUM, 0);
    wr16(DRIFT_BAND, 0);
    wr8(DRIFT_CROSSED, 0);
    wr32(SCROLL_X, 0x10000);
    wr32(DRIFT_Y, 0x10000);
    wr32(FLOOR_SPEED_X, 0x7000);
    wr32(FLOOR_SPEED_Y, 0xC000);
    wr8((uint16_t)(v_vdpRegs + 0x17), 3);
    wr8(v_scrollModeA, 1);
    wr8(v_scrollModeB, 1);
    wr16(TRANSITION, 0x3AC);
    wr16(TRANSITION + 4, 0);
    FlowD02(obj);
}

/* $00F218. Step 4, the scroll and the floor's words, the drift until it crosses a band, then
 * the next step, the signal $40, the camera's y into $F700 (its low byte kept), the drift and
 * plane A's row. */
void FlowD04(uint16_t obj)
{
    (void)obj;
    cpu_charge_insn(18);
    SpaceScroll();
    cpu_charge_insn(18);
    FloorEase();
    if (!rd8(DRIFT_CROSSED)) {
        cpu_charge_insn(12 + 10);
        DriftY();
        return;
    }
    next_step();
    wr8(STAGE_SIGNAL, 0x40);
    wr16(v_camY, (uint16_t)((rd16(v_camY) & 0xFF) + 0xF700));
    drift_row(12 + 12 + 16 + 16 + 20 + 20 + 10);
}

/* $00F242. Step 6, the scroll and the floor's words, the drift and the row until the camera's
 * y is under $F600, then the shots in front, the signal $80, $80 frames, the boss's approach. */
void FlowD06(uint16_t obj)
{
    (void)obj;
    cpu_charge_insn(18);
    SpaceScroll();
    cpu_charge_insn(18);
    FloorEase();
    if ((int16_t)(rd16(v_camY) - 0xF600) >= 0) {
        drift_row(16 + 10);
        return;
    }
    wr16(v_shotPriority, 0x8000);
    wr8(STAGE_SIGNAL, 0x80);
    wr16(FLOW_TIMER, 0x80);
    cpu_charge_insn(16 + 12 + 16 + 16 + 16 + 12);
    BossApproach();
}

/* $00F26C. Step 8, the floor's words, the timer down, at its end the next step and the
 * transition at $11568. */
void FlowD08(uint16_t obj)
{
    (void)obj;
    FloorEase();
    wr16(FLOW_TIMER, (uint16_t)(rd16(FLOW_TIMER) - 1));
    if ((int16_t)rd16(FLOW_TIMER) >= 0) return;
    next_step();
    BeginTransition(0x011568u);
}

/* ($00F2B0, inside FlowD0A's routine) The dive's set-up, the signal 0, the H-interrupt effect
 * $50, the scroll layout $16, the floor cut at $60, its speeds $0.4000 and $0.8000, its depth
 * $200.0, plane B's y $1E8.0, plane A's rows from (0, $F500) set up (32 rows). */
static void dive_setup(void)
{
    wr8(STAGE_SIGNAL, 0);
    wr16(v_hintEffect, 0x50);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0x16);
    wr16(FLOOR_CUT, 0x60);
    wr32(FLOOR_SPEED_X, 0x4000);
    wr32(FLOOR_SPEED_Y, 0x8000);
    wr32(FLOOR_DEPTH, 0x02000000u);
    wr32(FLOOR_CAM_Y, 0x01E80000u);
    wr32(v_rowPlane, PLANE_A);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0xF500);
    wr16(v_rowCount, 0x1F);
}

/* $00FD08. The palette tinted to the floor's level (TintPalette), the 16 colours at $E340
 * ($C000) by its negative. */
void FloorTint(void)
{
    TintPalette(rd16(FLOOR_TINT));
    TintColours((uint16_t)(0 - rd16(FLOOR_TINT)), 15, 0xC000, 0xE340);
}

/* $00FCF4. While the tint's level is not 0, down 1 on the even frames, the tint. */
void FloorTintDown(void)
{
    if (rd16(FLOOR_TINT) == 0) return;
    if (!bit8(0xA001, 0)) wr16(FLOOR_TINT, (uint16_t)(rd16(FLOOR_TINT) - 1));
    FloorTint();
}

/* $00F288. Step $A, the floor's words, once the transition's record is clear the tint $1C
 * and its step, the next stage preloaded (the long way), the colours at $C212, the dive's
 * set-up. */
void FlowD0A(uint16_t obj)
{
    (void)obj;
    FloorEase();
    if (rd16(TRANSITION)) return;
    wr16(FLOOR_TINT, 0x1C);
    FloorTintDown();
    PreloadNextStageLong();
    uint32_t copy;
    LoadColours(0x00C212u, &copy);
    dive_setup();
}

/* $00F304. Step $2C, step $C, the timer and the tint 0, register $B 3, the dive's set-up. */
void FlowD2C(uint16_t obj)
{
    (void)obj;
    wr16(v_stageStep, 0xC);
    wr16(v_stageTimer, 0);
    wr16(FLOOR_TINT, 0);
    wr8((uint16_t)(v_vdpRegs + 0x17), 3);
    dive_setup();
}

/* $00FC8C. The floor's far rows, the scroll speed -7.5, the position on by it and its whole
 * part pulled toward 0 by $40 (kept while that does not cross 0), 96 scroll words down from
 * $9F00, from the position stepping down by the position / $7000 (times $100), then 24 words
 * of the second position's whole part / 16 and one of the floor's shift. */
void FloorFarRows(void)
{
    /* charged by instruction (the 68000's times, divs as the oracle counts it), the median was
     * 4,476, stage 21's calls 4,206 */
    uint32_t c = 24 + 16 + 24 + 12;
    wr32(SCROLL_X, 0xFFF88000u);
    wr32(SCROLL_PHASE, rd32(SCROLL_PHASE) + rd32(SCROLL_X));
    uint16_t d0 = rd16(SCROLL_PHASE);
    if ((int16_t)d0 >= 0) {
        d0 -= 0x40;                      /* never ran */
        c += 10 + 8;
        if ((int16_t)d0 >= 0) { wr16(SCROLL_PHASE, d0); c += 8 + 12; }
        else c += 10;
    } else {
        d0 += 0x40;
        c += 8 + 8;
        if ((int16_t)d0 < 0) { wr16(SCROLL_PHASE, d0); c += 10 + 12; }
        else c += 8 + 10;
    }
    int32_t phase = (int32_t)rd32(SCROLL_PHASE);
    c += 16 + divs_cycles(phase, 0x7000, 4) + 4 + 24 + 8 + 16 + 4 + 96 * 34 + 4 + 16 + 24 + 12 + 14 + 4 + 24 * 18 + 4 + 12 + 8 + 16;
    cpu_charge_insn(c);
    int32_t q = phase / 0x7000;
    uint32_t step = (uint32_t)phase;     /* divs, the dividend stays on overflow */
    if (q >= -0x8000 && q <= 0x7FFF) step = (uint32_t)q;
    step = (uint32_t)((int32_t)(int16_t)(uint16_t)step << 8);
    uint16_t a0 = 0x9F00;
    uint32_t d1 = rd32(SCROLL_PHASE);
    for (int k = 95; k >= 0; k--) {
        a0 -= 2;
        wr16(a0, (uint16_t)(d1 >> 16));
        d1 -= step;
    }
    wr32(SCROLL_PHASE2, rd32(SCROLL_PHASE2) + rd32(SCROLL_X));
    uint16_t near = (uint16_t)((int16_t)rd16(SCROLL_PHASE2) >> 4);
    for (int k = 23; k >= 0; k--) {
        a0 -= 2;
        wr16(a0, near);
    }
    a0 -= 2;
    wr16(a0, rd16(FLOOR_SHIFT));
}

/* $00FD32. The floor's near rows, the far rows, 7 rows of 32 bytes copied from $9B00 to
 * $9A00, the cut row the depth less $20, 24 bands of 4 words from $9B1E, 32 less half the
 * depth where the band's edge (from that plus $20, 8 a band) lies within 0-$80, else 96 down
 * by 8 a band, and 4 words each at $981E of the shift (on by half the sideways speed), then
 * the rows past the cut from $9B8E + the cut (to $9C00), 9 of the cut negated with the words
 * at $9E0E copied to $988E + the cut, the rest a step from 0 (the step from the floor's top
 * under $60, $6000 / it less $100 times $200, or -2.0 at 0, else the top / $3000 less $200,
 * negated, times $80) with the words at $9E40 picked by the row. */
void FloorNearRows(void)
{
    /* charged by instruction (the 68000's times, divu as the oracle counts it) */
    cpu_charge_insn(18);
    FloorFarRows();
    uint32_t c = 16 + 4 + 7 * (8 * 20) + 6 * 10 + 14 + 32 + 146;
    uint16_t a0 = 0x9A00, a1 = 0x9B00;
    for (int k = 6; k >= 0; k--)
        for (int b = 0; b < 32; b += 4) {
            wr32(a0, rd32(a1));
            a0 += 4;
            a1 += 4;
        }
    wr16(FLOOR_CUT, (uint16_t)(rd16(FLOOR_DEPTH) - 0x20));
    uint16_t d0 = (uint16_t)(32 - (uint16_t)((int16_t)rd16(FLOOR_DEPTH) >> 1));
    uint16_t d2 = d0, d3 = d0;
    d2 += 0x20;
    uint16_t d6 = 96;
    uint32_t shift = rd32(FLOOR_SHIFT) + (uint32_t)((int32_t)rd32(FLOOR_SPEED_X) >> 1);
    wr32(FLOOR_SHIFT, shift);
    uint16_t d1 = (uint16_t)(shift >> 16);
    a0 = 0x9B1E;
    a1 = 0x981E;
    for (int k = 23; k >= 0; k--) {
        d0 = d3;
        if ((int16_t)d2 < 0) { d0 = d6; c += 22; }
        else if ((int16_t)(d2 - 0x80) >= 0) { d0 = d6; c += 32; }
        else c += 30;
        c += 64 + 4 + 4 + (k ? 10 : 14);
        for (int w = 0; w < 4; w++) { wr16(a0, d0); a0 += 2; }
        for (int w = 0; w < 4; w++) { wr16(a1, d1); a1 += 2; }
        d2 += 8;
        d6 -= 8;
    }
    uint32_t step;
    if ((int16_t)(rd16(FLOOR_TOP) - 0x60) >= 0) {
        uint32_t top = rd32(FLOOR_TOP);
        c += 16 + 10 + 16 + 4 + divu_cycles(top, 0x3000) + 8 + 4 + 4 + 22;
        uint32_t q = top / 0x3000;       /* divu, the dividend stays when the quotient overflows */
        uint16_t w = q > 0xFFFF ? (uint16_t)top : (uint16_t)q;
        w = (uint16_t)(0 - (uint16_t)(w - 0x200));
        step = (uint32_t)((int32_t)(int16_t)w << 7);
    } else {
        uint16_t top = rd16(FLOOR_TOP);
        if (top == 0) {
            c += 16 + 8 + 12 + 8 + 12 + 10;
            step = 0xFFFE0000u;
        } else {
            c += 16 + 8 + 12 + 10 + 12 + divu_cycles(0x6000, top) + 8 + 4 + 24 + 10 + 10;
            uint16_t w = (uint16_t)(0x6000 / top);
            w -= 0x100;
            step = (uint32_t)((int32_t)(int16_t)w << 9);
        }
    }
    uint16_t cut = rd16(FLOOR_CUT);
    uint32_t pos = (uint32_t)(uint16_t)(0 - cut) << 16;
    a0 = (uint16_t)((cut & 0xFFFE) + 0x8E + 0x9B00);
    uint16_t a2 = (uint16_t)((cut & 0xFFFE) + 0x8E + 0x9800);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | a2;   /* d2, the last address computed */
    a1 = 0x9E0E;
    d3 = (uint16_t)(0 - cut);
    c += 132;
    for (int k = 8; k >= 0; k--) {
        if (a0 >= 0x9C00) { cpu_charge_insn(c + 10 + 10 + 16); return; }
        wr16(a0, d3); a0 += 2;
        wr16(a2, rd16(a1)); a1 += 2; a2 += 2;
        c += 10 + 8 + 8 + 8 + 8 + (k ? 10 : 14);
    }
    c += 32;
    a1 = 0x9E40;
    d2 = (uint16_t)(0 - cut);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    for (;;) {
        if (a0 >= 0x9C00) { cpu_charge_insn(c + 6 + 10 + 16); return; }
        c += 86;
        uint16_t w = (uint16_t)(pos >> 16);
        wr16(a0, w); a0 += 2;
        pos += step;
        d3 = (uint16_t)((uint16_t)(w - d2) << 1);
        wr16(a2, rd16((uint16_t)(a1 + (int16_t)d3))); a2 += 2;
        d2 -= 2;
        reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    }
}

/* $00F31C. Step $C, the depth $200.0, the tint down, the floor's words and rows, a row of
 * plane A a frame, at the last the next step, the signal, $FF820C and the game flag cleared. */
void FlowD0C(uint16_t obj)
{
    (void)obj;
    wr32(FLOOR_DEPTH, 0x02000000u);
    /* charged by instruction (the 68000's times), paid before each call */
    cpu_charge_insn(24 + 18);
    FloorTintDown();
    cpu_charge_insn(18);
    FloorScroll();
    cpu_charge_insn(18);
    FloorNearRows();
    if ((int16_t)rd16(v_rowCount) >= 0) {
        cpu_charge_insn(12 + 8 + 20);
        DrawNextRow();
        cpu_charge_insn(10 + 16);
        return;
    }
    cpu_charge_insn(12 + 10 + 16 + 16 + 16 + 16 + 16);
    next_step();
    wr8(STAGE_SIGNAL, 0);
    wr16(0x820C, 0);
    wr8(GAME_FLAG, 0);
}

/* $00F350. Step $E, the tint down, the floor's words and rows, its top the depth's whole part
 * plus $60, while the signal is clear both speeds ease by $80 to -$0.8000 and nothing more
 * until both are there, then the signal 1, $50 frames, the stage $15 ($2A), the shift $166,
 * the depth $200.0, a missile launcher (type $3C8) in slot $DB20, with the signal the forward
 * speed up $10 a frame, and at a depth of 0 the next step, the speed 0, the camera's y $E0. */
void FlowD0E(uint16_t obj)
{
    (void)obj;
    /* charged by instruction (the 68000's times), paid before each call */
    cpu_charge_insn(18);
    FloorTintDown();
    cpu_charge_insn(18);
    FloorScroll();
    cpu_charge_insn(18);
    FloorNearRows();
    wr16(FLOOR_TOP, (uint16_t)(rd16(FLOOR_DEPTH) + 0x60));
    uint32_t c = 12 + 8 + 12 + 12;
    if (!rd8(STAGE_SIGNAL)) {
        int easing = 0;
        c += 8 + 4 + 4 + 24 + 24;   /* bne.s, moveq, tst.w d7, the cmpi.l's */
        if (rd32(FLOOR_SPEED_X) != 0xFFFF8000u) {
            wr32(FLOOR_SPEED_X, rd32(FLOOR_SPEED_X) - 0x80);
            easing++;
            c += 8 + 32 + 4;
        } else c += 10;
        if (rd32(FLOOR_SPEED_Y) != 0xFFFF8000u) {
            wr32(FLOOR_SPEED_Y, rd32(FLOOR_SPEED_Y) - 0x80);
            easing++;
            c += 8 + 32 + 4;
        } else c += 10;
        if (easing) { cpu_charge_insn(c + 10 + 16); return; }
        c += 8 + 16 + 16 + 16 + 16 + 24 + 16;
        wr8(STAGE_SIGNAL, 1);
        wr16(v_stageTimer, 0x50);
        wr16(v_stage, 0x2A);
        wr16(FLOOR_SHIFT, 0x166);
        wr32(FLOOR_DEPTH, 0x02000000u);
        wr16(PLATFORM_A, 0x3C8);
    }
    else c += 10;
    wr32(FLOOR_SPEED_Y, rd32(FLOOR_SPEED_Y) + 0x10);
    c += 32 + 12;
    if (rd16(FLOOR_DEPTH)) { cpu_charge_insn(c + 10 + 16); return; }
    cpu_charge_insn(c + 8 + 16 + 24 + 16 + 16);
    next_step();
    wr32(FLOOR_SPEED_Y, 0);
    wr16(v_camY, 0xE0);
}

/* $00F3E0. Step $10, the floor's words and rows, once the shift is under -$80 the next step,
 * the H-interrupt effect and the scroll layout 0. */
void FlowD10(uint16_t obj)
{
    (void)obj;
    cpu_charge_insn(18);
    FloorScroll();
    cpu_charge_insn(18);
    FloorNearRows();
    if ((int16_t)(rd16(FLOOR_SHIFT) - 0xFF80) >= 0) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 8 + 16 + 48 + 16);
    next_step();
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0);
}

/* $00FC74. The far rows, then their 128 words from $9E00 into plane B's line scroll words
 * (4 bytes apart, from $E580). */
void FloorFarToB(void)
{
    FloorFarRows();
    uint16_t a1 = LINE_SCROLL_B, a0 = 0x9E00;
    for (int k = 127; k >= 0; k--) {
        wr16(a1, rd16(a0));
        a0 += 2;
        a1 += 4;
    }
}

/* $00F402. Step $12, the floor's words, the far rows to plane B, the signal 0, the boss's
 * approach, the transition at $11554, the wall's column and row 0. */
void FlowD12(uint16_t obj)
{
    (void)obj;
    FloorScroll();
    FloorFarToB();
    wr8(STAGE_SIGNAL, 0);
    BossApproach();
    BeginTransition(0x011554u);
    wr16(WALL_X, 0);
    wr16(WALL_ROW, 0);
}

/* $00FE68. A row of the wall, 64 words of tile $81D4 + the row at $9B80, queued for DMA to
 * VRAM $E800 + the column ($80 bytes), the column on by $80, the row by 1. */
void WallRow(void)
{
    uint16_t a1 = 0x9B80;
    uint16_t tile = (uint16_t)(rd16(WALL_ROW) + 0x81D4);
    for (int k = 63; k >= 0; k--) {
        wr16(a1, tile);
        a1 += 2;
    }
    uint16_t vram = (uint16_t)(rd16(WALL_X) + 0xE800);
    wr16(WALL_X, (uint16_t)(rd16(WALL_X) + 0x80));
    wr16(WALL_ROW, (uint16_t)(rd16(WALL_ROW) + 1));
    QueueDmaRam(vram, 0x94009340u, 0x8F02, 0xFFFF9B80u);
}

/* $00F42C. Step $14, the floor's words, the far rows to plane B, a wall row, at the 12th the
 * next step. */
void FlowD14(uint16_t obj)
{
    (void)obj;
    FloorScroll();
    FloorFarToB();
    WallRow();
    if ((int16_t)(rd16(WALL_ROW) - 0xC) < 0) return;
    next_step();
}

/* $00F448. Step $16, the floor's words, the far rows to plane B, once the transition's record
 * is clear $FF830E 1, the next step, plane A's rows from (0, $F100) set up (17 rows), the tint
 * $E and the palette tinted. */
void FlowD16(uint16_t obj)
{
    (void)obj;
    FloorScroll();
    FloorFarToB();
    if (rd16(TRANSITION)) return;
    wr8(0x830E, 1);
    next_step();
    wr32(v_rowPlane, PLANE_A);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0xF100);
    wr16(v_rowCount, 0x10);
    wr16(FLOOR_TINT, 0xE);
    FloorTint();
}

/* ($00F7AC, inside FlowD18's routine) The map buffer's 49 rows at $FF4300 rebased to `base`. */
static void rebase_4300(uint16_t base)
{
    RebaseTiles(0x4300, base, 48);
}

/* $00F484. Step $18, the tint, a row of plane A, at the last the next step, $20 frames at
 * $FF8128, plane C's rows from (0, $F400) set up (32 rows), plane B's scroll mode 4, the map
 * buffer's rows at $FF4300 rebased to $A000. */
void FlowD18(uint16_t obj)
{
    (void)obj;
    FloorTint();
    DrawNextRow();
    if ((int16_t)rd16(v_rowCount) >= 0) return;
    next_step();
    wr16(SHIP_STATE, 0x20);
    wr32(v_rowPlane, PLANE_C);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0xF400);
    wr16(v_rowCount, 0x1F);
    wr8(v_scrollModeB, 4);
    rebase_4300(0xA000);
}

/* $00F4C6. Step $1A, the tint, the counter at $FF8128 down, then, a row of plane C while 27
 * or more rows are left, else the rows filled from tile $6000 (its high word) at x 0, and at
 * the last the H-interrupt effect $50, the scroll layout $16, the scroll's position and the
 * floor's depth 0, its top $60.0, plane B's camera at (0, $F4E2), the next stage preloaded. */
void FlowD1A(uint16_t obj)
{
    (void)obj;
    FloorTint();
    wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) - 1));
    if ((int16_t)rd16(SHIP_STATE) >= 0) return;
    if ((int16_t)(rd16(v_rowCount) - 0x1B) >= 0) {
        DrawNextRow();
        return;
    }
    wr16(v_rowPlane, 0x6000);
    wr16(v_rowX, 0);
    FillNextRow();
    if ((int16_t)rd16(v_rowCount) >= 0) return;
    wr16(v_hintEffect, 0x50);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0x16);
    wr32(SCROLL_PHASE, 0);
    wr32(FLOOR_TOP, 0x600000u);
    wr32(FLOOR_DEPTH, 0);
    wr16(v_camBX, 0);
    wr16(v_camBY, 0xF4E2);
    PreloadNextStage();
}

/* $00F528. Step $1C, the tint, the floor's rows, the tint's level down 1 a frame while it is
 * positive, then once the timer is out music $89, the next step, the next stage, the landing
 * speed 1.0. */
void FlowD1C(uint16_t obj)
{
    (void)obj;
    FloorTint();
    FloorNearRows();
    if ((int16_t)rd16(FLOOR_TINT) > 0) {
        wr16(FLOOR_TINT, (uint16_t)(rd16(FLOOR_TINT) - 1));
        return;
    }
    if (rd16(v_stageTimer)) return;
    PlayMusic(0x89);
    next_step();
    wr16(v_stage, (uint16_t)(rd16(v_stage) + 2));
    wr32(LAND_SPEED, 0x10000);
}

/* $00F788. Plane B's camera, its y less the landing speed, its x less the scroll's, plane C's
 * row at (0, y - $F8) drawn. */
void LandScroll(void)
{
    wr32(v_camBY, rd32(v_camBY) - rd32(LAND_SPEED));
    wr32(v_camBX, rd32(v_camBX) - rd32(SCROLL_X));
    DrawRow(0, (uint16_t)(rd16(v_camBY) - 0xF8), PLANE_C);
}

/* $00FEC0. The slot a0 a landing light (type $41C), flags 0, $80 at +$21, $10 at +$23,
 * $40827E at +$28. */
void LandingLight(uint16_t slot)
{
    wr16(slot, 0x41C);
    wr16((uint16_t)(slot + 2), 0);
    wr8((uint16_t)(slot + 0x21), 0x80);
    wr8((uint16_t)(slot + 0x23), 0x10);
    wr32((uint16_t)(slot + 0x28), 0x40827Eu);
}

/* $00FEA0. Two landing lights, slot $DB80 (+$48 0) at x $D0, slot $DBE0 (+$48 1) at $170. */
void LandingLights(void)
{
    wr16(PLATFORM_B + 0x48, 0);
    wr16(PLATFORM_B + 0x10, 0xD0);
    LandingLight(PLATFORM_B);
    wr16(LAUNCHER + 0x48, 1);
    wr16(LAUNCHER + 0x10, 0x170);
    LandingLight(LAUNCHER);
}

/* $00F560. Step $1E, the landing's scroll, the floor's rows, the depth and the top down
 * $0.8000 a frame, once the top is negative the next step, plane B's y fraction 0, the
 * palette cycle $12, the landing lights. */
void FlowD1E(uint16_t obj)
{
    (void)obj;
    LandScroll();
    FloorNearRows();
    wr32(FLOOR_DEPTH, rd32(FLOOR_DEPTH) - 0x8000);
    wr32(FLOOR_TOP, rd32(FLOOR_TOP) - 0x8000);
    if ((int32_t)rd32(FLOOR_TOP) >= 0) return;
    next_step();
    wr16(v_camBY + 2, 0);
    wr16(v_paletteCycle, 0x12);
    LandingLights();
}

/* $00F58E. Step $20, the landing's scroll, the camera's y plane B's, under $F400 the landing
 * speed down $400 a frame, once under $F3E0 the next step, the H-interrupt effect, the layout,
 * register $B and the scroll modes 0, plane A's rows from (0, $F400) set up (32 rows), the map
 * buffer's rows at $FF4300 rebased to $2000. */
void FlowD20(uint16_t obj)
{
    (void)obj;
    LandScroll();
    wr16(v_camY, rd16(v_camBY));
    if ((int16_t)(rd16(v_camBY) - 0xF400) < 0) wr32(LAND_SPEED, rd32(LAND_SPEED) - 0x400);
    if ((int16_t)(rd16(v_camBY) - 0xF3E0) >= 0) return;
    next_step();
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0);
    wr8((uint16_t)(v_vdpRegs + 0x17), 0);
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    wr32(v_rowPlane, PLANE_A);
    wr16(v_rowCount, 0x1F);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0xF400);
    rebase_4300(0x2000);
}

/* $00F5EE. Step $22, plane B's x less the scroll's speed, the camera plane B's, a row of plane
 * A, at the last the next step and the rows to fill from tile $6000 at x 0 (32 rows). */
void FlowD22(uint16_t obj)
{
    (void)obj;
    wr32(v_camBX, rd32(v_camBX) - rd32(SCROLL_X));
    wr16(v_camX, rd16(v_camBX));
    wr16(v_camY, rd16(v_camBY));
    DrawNextRow();
    if ((int16_t)rd16(v_rowCount) >= 0) return;
    next_step();
    wr16(v_rowPlane, 0x6000);
    wr16(v_rowCount, 0x1F);
    wr16(v_rowX, 0);
}

/* $00F724. Stage 22's scroll, the camera's x less the scroll's speed, with chunks owed and
 * the x in $200-$7FFF they are redrawn (owed no more), unless owed negative, the x kept
 * within $3F. */
void WrapScroll22(void)
{
    wr32(v_camX, rd32(v_camX) - rd32(SCROLL_X));
    int8_t owed = (int8_t)rd8(CHUNKS_OWED);
    if (owed) {
        if (owed < 0) return;
        if ((int16_t)rd16(v_camX) < 0) return;
        if ((int16_t)(rd16(v_camX) - 0x200) < 0) return;
        wr8(CHUNKS_OWED, 0);
        RedrawStage22Chunks();
    }
    wr16(v_camX, rd16(v_camX) & 0x3F);
}

/* $00F624. Step $24, the scroll, plane B's camera the camera's, a row filled, at the last the
 * next step, $50 frames, the game flag 0, a health stream (type $494) in slot $DB20 with its
 * words at +2, +4 and +$21 cleared. */
void FlowD24(uint16_t obj)
{
    (void)obj;
    WrapScroll22();
    wr16(v_camBX, rd16(v_camX));
    wr16(v_camBY, rd16(v_camY));
    FillNextRow();
    if ((int16_t)rd16(v_rowCount) >= 0) return;
    next_step();
    wr16(v_stageTimer, 0x50);
    wr8(GAME_FLAG, 0);
    wr16(PLATFORM_A, 0x494);
    wr16(PLATFORM_A + 4, 0);
    wr16(PLATFORM_A + 2, 0);
    wr8(PLATFORM_A + 0x21, 0);
}

/* $00F662. Step $2E, step $24, the scroll's speed -7.5, the landing lights, the game flag's
 * bit 0 set. */
void FlowD2E(uint16_t obj)
{
    (void)obj;
    wr16(v_stageStep, 0x24);
    wr32(SCROLL_X, 0xFFF88000u);
    LandingLights();
    set8(GAME_FLAG, 0);
}

/* $00F67C. Step $26, the scroll, the boss's approach. */
void FlowD26(uint16_t obj)
{
    (void)obj;
    WrapScroll22();
    BossApproach();
}

/* $00F6FA. The script's end speed down $800 a frame to -1.0, the scroll's speed down $800 a
 * frame to -10.0, the scroll. */
void SlowScroll22(void)
{
    if (rd32(v_scriptEndSpeed) != 0xFFFF0000u) wr32(v_scriptEndSpeed, rd32(v_scriptEndSpeed) - 0x800);
    uint32_t d0 = rd32(SCROLL_X);
    if ((int32_t)(d0 - 0xFFF60000u) > 0) {
        d0 -= 0x800;
        wr32(SCROLL_X, d0);
    }
    WrapScroll22();
}

/* $00F686. Step $28, the slowing scroll, once the timer is out the next step, the chunks owed
 * 0, the transition at $11584. */
void FlowD28(uint16_t obj)
{
    (void)obj;
    SlowScroll22();
    if (rd16(v_stageTimer)) return;
    next_step();
    wr8(CHUNKS_OWED, 0);
    BeginTransition(0x011584u);
}

/* $00F6A6. Step $2A, the scroll, once the transition's record is clear step $30, $2E frames,
 * $80 at $FF8128. */
void FlowD2A(uint16_t obj)
{
    (void)obj;
    WrapScroll22();
    if (rd16(TRANSITION)) return;
    wr16(v_stageStep, 0x30);
    wr16(v_stageTimer, 0x2E);
    wr16(SHIP_STATE, 0x80);
}

/* the stage's end once the game is not over and the script is done, the music, the message at
 * $1E4E5, EndStage */
static void end_with_music(uint8_t music)
{
    if (rd16(v_gameOver)) return;
    if (rd16(v_scriptStep)) return;
    wr8(STAGE_MUSIC, music);
    wr32(v_stageMessage, 0x01E4E5u);
    EndStage();
}

/* $00F6C4. Step $30, the scroll, once the timer is out and the counter at $FF8128 runs down,
 * the stage's end with music $8F. */
void FlowD30(uint16_t obj)
{
    (void)obj;
    WrapScroll22();
    if (rd16(v_stageTimer)) return;
    wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) - 1));
    if ((int16_t)rd16(SHIP_STATE) >= 0) return;
    end_with_music(0x8F);
}

/* $00F6F4. Step $32, the scroll. Never ran, from the listing. */
void FlowD32(uint16_t obj)
{
    (void)obj;
    WrapScroll22();
}

/* ---- stage 22's end, the platforms up to the boss ---- */

/* $00F914. The camera's y less the drift, the sprites' y words at $EC00, the y at +0, +4,
 * +$48 and +$4C, half of it at +8 and +$44, a quarter at the 14 words from +$C. Leaves d2 as
 * the 68k does. */
void PlatformScroll(void)
{
    wr32(v_camY, rd32(v_camY) - rd32(DRIFT_Y));
    uint16_t d0 = rd16(v_camY);
    uint16_t d1 = (uint16_t)((int16_t)d0 >> 1), d2 = (uint16_t)((int16_t)d0 >> 2);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    wr16(SPRITE_Y, d0);
    wr16(SPRITE_Y + 4, d0);
    wr16(SPRITE_Y + 0x48, d0);
    wr16(SPRITE_Y + 0x4C, d0);
    wr16(SPRITE_Y + 8, d1);
    wr16(SPRITE_Y + 0x44, d1);
    uint16_t a0 = SPRITE_Y + 0xC;
    for (int k = 13; k >= 0; k--, a0 += 4) wr16(a0, d2);
}

/* $00F7FA. Step $40, the next step, the drift -2.0, register $B 4, the scroll modes 2 and 8,
 * $200 frames, the platforms (type $3E0) in slots $DB20 (at ($150, $120), its home there, the
 * one the player rides) and $DB80 (at ($D0, $120), the other), a missile launcher (type $3C8)
 * in $DBE0, then step $42's frame. */
void FlowD40(uint16_t obj)
{
    next_step();
    wr32(DRIFT_Y, 0xFFFE0000u);
    wr8((uint16_t)(v_vdpRegs + 0x17), 4);
    wr8(v_scrollModeA, 2);
    wr8(v_scrollModeB, 8);
    wr16(FLOW_TIMER, 0x200);
    wr16(PLATFORM_A, 0x3E0);
    wr16(PLATFORM_A + 2, 0xC400);
    wr32(PLATFORM_A + 8, 0x1CF762u);
    wr16(PLATFORM_A + 0xE, 0x8200);
    wr8(PLATFORM_A + 0x21, 0x20);
    wr16(PLATFORM_A + 0x46, 2);
    wr32(PLATFORM_A + 0x28, 0xFF000100u);
    wr16(PLATFORM_A + 0x10, 0x150);
    wr16(PLATFORM_A + 0x14, 0x120);
    wr16(PLATFORM_A + 0x4C, 0x150);
    wr16(PLATFORM_A + 0x4E, 0x120);
    wr16(PLATFORM_A + 0x56, 0);
    wr16(PLATFORM_B, 0x3E0);
    wr16(PLATFORM_B + 0x56, 1);
    wr16(PLATFORM_B + 2, 0xC400);
    wr32(PLATFORM_B + 8, 0x1CF780u);
    wr16(PLATFORM_B + 0xE, 0x8200);
    wr16(PLATFORM_B + 0x10, 0xD0);
    wr16(PLATFORM_B + 0x14, 0x120);
    wr16(LAUNCHER, 0x3C8);
    FlowD42(obj);
}

/* $00F89C. Step $42, the platforms' scroll, the timer down, at its end $80 frames and the
 * boss's approach. */
void FlowD42(uint16_t obj)
{
    (void)obj;
    PlatformScroll();
    wr16(FLOW_TIMER, (uint16_t)(rd16(FLOW_TIMER) - 1));
    if ((int16_t)rd16(FLOW_TIMER) >= 0) return;
    wr16(FLOW_TIMER, 0x80);
    BossApproach();
}

/* $00F8B4. Step $44, the scroll, the timer down, at its end the next step and the transition
 * at $1163C. */
void FlowD44(uint16_t obj)
{
    (void)obj;
    PlatformScroll();
    wr16(FLOW_TIMER, (uint16_t)(rd16(FLOW_TIMER) - 1));
    if ((int16_t)rd16(FLOW_TIMER) >= 0) return;
    next_step();
    BeginTransition(0x01163Cu);
}

/* $00F8D0. Step $46, once the transition's record is clear the next step, $2E frames, $FF830E
 * 1 (never ran), the scroll. */
void FlowD46(uint16_t obj)
{
    (void)obj;
    if (rd16(TRANSITION) == 0) {
        next_step();
        wr16(v_stageTimer, 0x2E);
        wr8(0x830E, 1);
    }
    PlatformScroll();
}

/* $00F8EA. Step $48, the scroll, once the timer is out the stage's end with music $9F. Never
 * ran, from the listing. */
void FlowD48(uint16_t obj)
{
    (void)obj;
    PlatformScroll();
    if (rd16(v_stageTimer)) return;
    end_with_music(0x9F);
}

/* $00F950. Type $3E0, a platform, its bucket the player's ($FFA420) less 4, the one the
 * player rides (+$56 0) moves while bit 0 of +6 is set (and cleared), unless the shooting
 * mode is held with bit 2 of the player's action, up by 1 to y $D0, down by 1 to $160, the
 * other platform ($DB80) takes its y. */
void Platform(uint16_t obj)
{
    wr8((uint16_t)(obj + 0x20), rd8(PLAYER + 0x20));
    wr8((uint16_t)(obj + 0x20), (uint8_t)(rd8((uint16_t)(obj + 0x20)) - 4));
    if (rd16((uint16_t)(obj + 0x56))) return;
    int was = bit8((uint16_t)(obj + 6), 0);
    clr8((uint16_t)(obj + 6), 0);
    if (was && !(rd16(v_shotMode) && bit8(v_playerAction, 2))) {
        if (bit8(v_padHeld, 0)) {
            wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(obj + 0x14)) - 1));
            if ((int16_t)(rd16((uint16_t)(obj + 0x14)) - 0xD0) >= 0) goto done;
            wr16((uint16_t)(obj + 0x14), 0xD0);
        }
        if (bit8(v_padHeld, 1)) {
            wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(obj + 0x14)) + 1));
            if ((int16_t)(rd16((uint16_t)(obj + 0x14)) - 0x160) >= 0) wr16((uint16_t)(obj + 0x14), 0x160);
        }
    }
done:
    wr16(PLATFORM_B + 0x14, rd16((uint16_t)(obj + 0x14)));
}

/* ---- stage 23's start (never ran in the recorded runs, from the listing) ---- */

/* $00F9B6. Step $4E, the next step, the signal 0, a type $410 object in slot $DB20 at ($256,
 * $60), a type $10 object in $DB80 (flags $C500, attributes $AC0, bucket $10, the picture
 * $1CE4F8), the camera's limits 0 and $C0, the palette level 0, sound $C9, then step $50's
 * frame. */
void FlowD4E(uint16_t obj)
{
    next_step();
    wr8(STAGE_SIGNAL, 0);
    wr16(PLATFORM_A, 0x410);
    wr16(PLATFORM_A + 0x10, 0x256);
    wr16(PLATFORM_A + 0x14, 0x60);
    wr16(PLATFORM_B, 0x10);
    wr16(PLATFORM_B + 2, 0xC500);
    wr16(PLATFORM_B + 0xE, 0xAC0);
    wr8(PLATFORM_B + 0x20, 0x10);
    wr32(PLATFORM_B + 8, 0x1CE4F8u);
    wr16(v_camMinX, 0);
    wr16(v_camMaxX, 0xC0);
    wr32(v_paletteLevel, 0);
    QueueSoundUnless2(0xC9);
    FlowD50(obj);
}

/* $00FA0E. Step $50, the palette level (a speed here) up $1000 a frame to 2.0, the camera's x
 * on by it, at $C0 the next step, the x $C0. */
void FlowD50(uint16_t obj)
{
    (void)obj;
    if ((int16_t)(rd16(v_paletteLevel) - 2) < 0) wr32(v_paletteLevel, rd32(v_paletteLevel) + 0x1000);
    wr32(v_camX, rd32(v_camX) + rd32(v_paletteLevel));
    if ((int16_t)(rd16(v_camX) - 0xC0) < 0) return;
    next_step();
    wr16(v_camX, 0xC0);
}

/* $00FA3A. Step $52, the camera's y $100 less the object's y at $DB34 while that is negative
 * (else 0), under -$20 the next step and -$20. */
void FlowD52(uint16_t obj)
{
    (void)obj;
    uint16_t d0 = (uint16_t)(0x100 - rd16(PLATFORM_A + 0x14));
    if ((int16_t)d0 >= 0) d0 = 0;
    if ((int16_t)(d0 - 0xFFE0) < 0) {
        next_step();
        d0 = 0xFFE0;
    }
    wr16(v_camY, d0);
}

/* $00FA5A. Step $54, on the signal, the game not over and the script done, the next stage
 * and the stage's end with music $8F. */
void FlowD54(uint16_t obj)
{
    (void)obj;
    if (!rd8(STAGE_SIGNAL)) return;
    if (rd16(v_gameOver)) return;
    if (rd16(v_scriptStep)) return;
    wr16(v_stage, (uint16_t)(rd16(v_stage) + 2));
    wr8(STAGE_MUSIC, 0x8F);
    wr32(v_stageMessage, 0x01E4E5u);
    EndStage();
}

/* $00FA84. Step $62, the next step. Never ran. */
void FlowD62(uint16_t obj)
{
    (void)obj;
    next_step();
}

/* ---- stage 24's start ---- */

/* $00FAF8. Plane B's x the camera's less $300, over 16. */
void ParallaxSixteenth(void)
{
    wr16(v_camBX, (uint16_t)((int16_t)(uint16_t)(rd16(v_camX) - 0x300) >> 4));
}

/* $00FA94. Step $78, the scroll right with the parallax to x $480, then the boss's approach. */
void FlowD78(uint16_t obj)
{
    ScrollRight(obj);
    ParallaxSixteenth();
    if ((int16_t)(rd16(v_camX) - 0x480) < 0) return;
    BossApproach();
}

/* $00FA8A. Step $76, the next step, plane B's y $20, then step $78's frame. */
void FlowD76(uint16_t obj)
{
    next_step();
    wr16(v_camBY, 0x20);
    FlowD78(obj);
}

/* $00FAAA. Step $7A, the scroll's step with the parallax to x $500, then the next step, the
 * camera held at $500, the transition at $11618. */
void FlowD7A(uint16_t obj)
{
    (void)obj;
    ScrollStep();
    ParallaxSixteenth();
    if ((int16_t)(rd16(v_camX) - 0x500) < 0) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, 0x500);
    wr16(v_camMinX, 0x500);
    wr16(v_camMaxX, 0x500);
    BeginTransition(0x011618u);
}

/* $00FAE0. Step $7C, once the transition's record is clear the next stage preloaded (never
 * ran). */
void FlowD7C(uint16_t obj)
{
    (void)obj;
    if (rd16(TRANSITION)) return;
    PreloadNextStage();
}

/* $00FAEC. Step $7E, the parallax. Never ran, from the listing. */
void FlowD7E(uint16_t obj)
{
    (void)obj;
    ParallaxSixteenth();
}

/* $00FB08. Step $8A, mode $8C, state 0. Never ran, from the listing. */
void FlowD8A(uint16_t obj)
{
    (void)obj;
    wr16(v_mode, 0x8C);
    wr16(v_modeState, 0);
}

/* $00FB1E. Step $8C, the scroll right. Never ran, from the listing. */
void FlowD8C(uint16_t obj)
{
    ScrollRight(obj);
}

/* $00FEDE. Type $41C, a landing light, bucket $80 at +$21, its y $150 less ($F3E0 less the
 * camera's y), the first (+$48 0) keeps the player's y $20 above its own, less 1. */
void LandingLightRun(uint16_t obj)
{
    wr8((uint16_t)(obj + 0x21), 0x80);
    uint16_t d0 = (uint16_t)(0xF3E0 - rd16(v_camY));
    uint16_t d1 = (uint16_t)(0x150 - d0);
    wr16((uint16_t)(obj + 0x14), d1);
    if (rd16((uint16_t)(obj + 0x48))) return;
    d1 -= 0x20;
    if ((int16_t)(d1 - rd16(PLAYER + 0x14)) >= 0) return;
    wr16(PLAYER + 0x14, d1);
    wr16(PLAYER + 0x14, (uint16_t)(rd16(PLAYER + 0x14) - 1));
}

/* $00F0F0. Group D's states (the table at $F0FC, from $F19A, the steps with nothing to do
 * point at an rts). */
void StageFlowD(uint16_t obj)
{
    call_object(0xF19A + (uint32_t)(int16_t)rom16(0xF0FC + rd16(v_stageStep)), obj);
}
