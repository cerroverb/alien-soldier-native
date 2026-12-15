/* A stage's modes, its entry (mode $0C, and $80 without the fade), the planes drawn a strip at a
 * time, and the stage itself (mode $10), every system of the frame in turn, the fades' ends,
 * the pause. Alien Soldier's own code. */
#include "game.h"

#define DEBUG_COLOURS 0xF746u            /* bit 7, each system's start shown in the backdrop colour */
#define STRIPS 0xA940u                   /* long, the strips' list for the plane being drawn */
#define STRIP_COUNT 0xA944u              /* word, strips left */
#define STRIP_X 0xA946u                  /* word, the strips' x */
#define STRIP_Y 0xA948u                  /* word, the strips' y */
#define PLANE_A_LISTS 0x01C536u          /* longs, plane A's strip lists, by $FF80AA (from 4) */
#define PLANE_B_LISTS 0x01C53Eu          /* longs, plane B's, by $FF80AC */

/* the backdrop colour (CRAM word 1) set to `colour` while DEBUG_COLOURS is on */
static void DebugColour(uint16_t colour)
{
    if ((int8_t)rd8(DEBUG_COLOURS) >= 0) return;
    vdp_ctrl(0xC0420000);
    vdp_data(colour);
}

/* (the code at $0012E0, which the stage's frame jumps to) DEBUG_COLOURS on, the display off,
 * register 7 (the backdrop) set to each colour of line 0 from 15 to 0, the display and register
 * 15 again. */
static void DebugColoursEnd(void)
{
    if ((int8_t)rd8(DEBUG_COLOURS) >= 0) return;
    vdp_ctrl16((uint16_t)(rd16((uint16_t)(v_vdpRegs + 2)) & ~0x40));
    for (int16_t i = 15; i >= 0; i--) vdp_ctrl16((uint16_t)(i | 0x8700));
    vdp_ctrl16(rd16((uint16_t)(v_vdpRegs + 2)));
    vdp_ctrl16(rd16((uint16_t)(v_vdpRegs + 0x0E)));
}

/* (in $01C3FA, $01C546) Plane A done, plane B's strips from the camera's second position. */
static void PlaneBNext(void)
{
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr16(STRIP_COUNT, 0x1F);
    wr16(STRIP_X, rd16(0xA908));
    wr16(STRIP_Y, rd16(0xA90C));
}

/* (in $01C3FA, $01C546) Plane B drawn, its next strips, returns whether the plane is done. */
static int DrawPlaneB(uint16_t kind)
{
    if (!kind) {
        wr16(STRIP_X, 0);
        wr16(STRIPS, 0x6000);
        FillNextRow();
        return FillNextRow();
    }
    wr32(STRIPS, rom32(PLANE_B_LISTS - 4 + (uint32_t)(int16_t)kind));
    DrawNextRow();
    return DrawNextRow();
}

/* $01C3FA. Mode $0C, a stage's entry, while no job list runs, state 0 the display off, the
 * objects, the registers and the stage's set-up, state 2 plane A, state 4 plane B, two strips a
 * frame, then a fade from white and the stage (mode $10), the display on. */
void StageEnter(void)
{
    /* charged by instruction (tst.b abs.w 12, cmpi.w #,abs.w 16, move.w abs.w 12, jsr abs.l 20,
     * move.l (d8,a0,d0.w),abs.w 30, addq.w and clr.w and move.w #,abs.w 16, move.w abs.w,abs.w
     * 24, bclr/bset #,abs.w 20, jmp abs.l 12), paid before each call, the fit was 132 on entry,
     * 46 on leaving */
    if ((int8_t)rd8(v_jobKind) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    uint32_t c = 12 + 8 + 16;
    uint16_t state = rd16(v_modeState), kind;
    int done;
    if (state == 4) {
        kind = rd16(0x80AC);
        c += 10 + 12;
        if (!kind) {
            cpu_charge_insn(c + 8 + 16 + 16 + 20);
            wr16(STRIP_X, 0);
            wr16(STRIPS, 0x6000);
            FillNextRow();
            cpu_charge_insn(20);
            done = FillNextRow();
            if (!done) { cpu_charge_insn(8 + 16); return; }
            c = 10;
        } else {
            cpu_charge_insn(c + 10 + 8 + 4 + 30 + 20);
            wr32(STRIPS, rom32(PLANE_B_LISTS - 4 + (uint32_t)(int16_t)kind));
            DrawNextRow();
            cpu_charge_insn(20);
            done = DrawNextRow();
            if (!done) { cpu_charge_insn(10 + 16); return; }
            c = 12;
        }
        cpu_charge_insn(c + 16 + 16 + 16 + 20);
        wr16(v_fadeMode, 4);
        wr16(v_fadeLevel, 0xFFF4);
        wr16(v_fadeComponents, 0xE000);
        FadeStep();
        cpu_charge_insn(16 + 16 + 16 + 20 + 16 + 12);
        wr16(v_mode, 0x10);
        wr16(v_modeState, 0);
        wr8(v_pauseFlags, 0);
        set8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0x80);
        StageProcess();
        return;
    }
    c += 12 + 12;
    if (!state) {
        cpu_charge_insn(c + 8 + 20 + 16 + 20);
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        ClearObjects();
        cpu_charge_insn(20);
        VdpShadowRegs();
        cpu_charge_insn(20);
        LoadStageArt();
        cpu_charge_insn(20);
        StageStart();
        cpu_charge_insn(16 + 16 + 24 + 24 + 16);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        wr16(STRIP_COUNT, 0x1F);
        wr16(STRIP_X, rd16(0xA900));
        wr16(STRIP_Y, rd16(0xA904));
        return;
    }
    c += 10 + 12;
    kind = rd16(0x80AA);
    if (!kind) {
        cpu_charge_insn(c + 8 + 16 + 16 + 20);
        wr16(STRIP_X, 0);
        wr16(STRIPS, 0x4000);
        FillNextRow();
        cpu_charge_insn(20);
        done = FillNextRow();
        if (!done) { cpu_charge_insn(8 + 16); return; }
        c = 10;
    } else if ((int16_t)kind < 0) {
        cpu_charge_insn(c + 10 + 8 + 8 + 8 + 4 + 30 + 20);
        kind &= 0x7FFF;
        wr32(STRIPS, rom32(PLANE_A_LISTS - 4 + (uint32_t)(int16_t)kind));
        DrawNextRowTall();
        cpu_charge_insn(20);
        done = DrawNextRowTall();
        if (!done) { cpu_charge_insn(10 + 16); return; }
        c = 12 + 10;
    } else {
        cpu_charge_insn(c + 10 + 10 + 8 + 4 + 30 + 20);
        wr32(STRIPS, rom32(PLANE_A_LISTS - 4 + (uint32_t)(int16_t)kind));
        DrawNextRow();
        cpu_charge_insn(20);
        done = DrawNextRow();
        if (!done) { cpu_charge_insn(10 + 16); return; }
        c = 12;
    }
    cpu_charge_insn(c + 16 + 16 + 24 + 24 + 16);
    PlaneBNext();
}

/* $01C546. Mode $80, a stage's entry with the display on, state 0 the objects, the registers,
 * the stage's other set-up, a fade in from black, then the planes as StageEnter, and the stage
 * (mode $10) with the fade's level set. */
void StageEnterLit(void)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    if (rd16(v_modeState) == 4) {
        if (!DrawPlaneB(rd16(0x80AC))) return;
        wr16(v_mode, 0x10);
        wr16(v_modeState, 0);
        wr8(v_pauseFlags, 0);
        wr16(v_fadeMode, 0x8004);
        wr16(v_fadeLevel, 0x10);
        wr16(v_fadeComponents, 0xE000);
        StageProcess();
        return;
    }
    if (!rd16(v_modeState)) {
        ClearObjects();
        VdpShadowRegs();
        StageStartSpecial();
        wr16(v_fadeMode, 0x8004);
        wr16(v_fadeLevel, 0x10);
        wr16(v_fadeComponents, 0xE000);
        FadeStep();
        set8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0x80);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        wr16(STRIP_COUNT, 0x1F);
        wr16(STRIP_X, rd16(0xA900));
        wr16(STRIP_Y, rd16(0xA904));
        return;
    }
    uint16_t kind = rd16(0x80AA);
    int done;
    if (!kind) {
        wr16(STRIP_X, 0);
        wr16(STRIPS, 0x4000);
        FillNextRow();
        done = FillNextRow();
    } else {                             /* (no $8000 case here, the lists by the value as it is) */
        wr32(STRIPS, rom32(PLANE_A_LISTS - 4 + (uint32_t)(int16_t)kind));
        DrawNextRow();
        done = DrawNextRow();
    }
    if (done) PlaneBNext();
}

/* $01C65C. Mode $10, the stage, the objects moved, the player, the sprites' start, the palette's
 * cycle, the stage's systems and objects, the palette's effect, the messages, the shake, the
 * sprites, the fade, at a fade's end the pause allowed again (bit 0 of $FF80F4) or the stage's
 * end (bit 1, by $FF8230, mode $2C, $34 or $68), the frame counted and frozen while paused. */
void StageMode(void)
{
    /* charged by instruction (the 68000's times, bsr.w 18, jsr abs.l 20, each debug test's tst.b
     * and bpl.s 22 with the colours off, the callees' time theirs) as each call is made, the
     * median was 970 */
#define DBG(colour) (cpu_charge_insn(12 + ((int8_t)rd8(DEBUG_COLOURS) < 0 ? 8 : 10)), DebugColour(colour))
    cpu_charge_insn(18);
    StageNothing();
    cpu_charge_insn(12);
    if ((int8_t)rd8(DEBUG_COLOURS) < 0) {
        cpu_charge_insn(8 + 18 + 18);
        wr16(0x8110, 0xC7F0);
        wr16(0x8112, 0x20);
    } else cpu_charge_insn(10);
    DBG(0x822);
    cpu_charge_insn(18);
    MoveObjects();
    DBG(0xEEE);
    cpu_charge_insn(20);
    CollideFrame();
    DBG(0x00E);
    cpu_charge_insn(20);
    SpritesStart();
    cpu_charge_insn(18);
    DrawListStart();
    cpu_charge_insn(18);
    uint16_t bcd = StageBcd();
    cpu_charge_insn(20);
    uint16_t d0 = PaletteCycle(bcd);
    DBG(0xE00);
    cpu_charge_insn(20);
    HudSprites(d0);                      /* (d0 as PaletteCycle left it) */
    DBG(0x0E0);
    cpu_charge_insn(20);
    PlayerFrame(0);
    cpu_charge_insn(20);
    WeaponsFrame(0xA400);    /* (a5 as PlayerFrame left it, the player) */
    DBG(0x00E);
    cpu_charge_insn(20);
    ObjectsFrame();
    DBG(0xE00);
    cpu_charge_insn(20);
    RunShots();
    DBG(0);
    cpu_charge_insn(20);
    WalkerSpawner();
    cpu_charge_insn(20);
    RasterEffect();
    DBG(0);
    cpu_charge_insn(20);
    StageProcess();
    DBG(0xEEE);
    cpu_charge_insn(20);
    PaletteEffect();
    cpu_charge_insn(18);
    DrawListEnd();
    cpu_charge_insn(20);
    MessageDispatch();
    cpu_charge_insn(20);
    UpdateHud();
    cpu_charge_insn(18);
    PlaneShake();
    DBG(0x00E);
    cpu_charge_insn(20);
    BuildSprites();
    DBG(0);
    cpu_charge_insn(20);
    FadeStep();
#undef DBG
    uint32_t c = 20;
    if (bit8(v_fadeComponents, 0)) {
        clr8(v_fadeComponents, 0);
        c += 8 + 16 + 10;
        wr8(v_pauseFlags, 0x41);
    } else if (c += 10 + 20, bit8(v_fadeComponents, 1)) {
        clr8(v_fadeComponents, 1);
        uint16_t end = rd16(0x8230);
        c += 8 + 12;
        if (!end) {
            c += 10 + 16 + 10;
            wr8(v_pauseFlags, 0x41);
        } else {
            c += 8 + 16;
            wr16(0xA21E, 0);
            if (end == 1) {
                c += 8 + 8 + 16 + 16 + 4 + 20 + 10;
                cpu_charge_insn(c);
                c = 0;
                wr16(v_mode, 0x2C);
                wr16(v_modeState, 0);
                QueueSoundUnless2(4);
            } else if (end == 3) {
                c += 10 + 8 + 8 + 16 + 16 + 10;
                wr16(v_mode, 0x34);
                wr16(v_modeState, 0);
            } else {
                c += 10 + 8 + 10 + 16 + 16;
                wr16(v_mode, 0x68);
                wr16(v_modeState, 0);
            }
        }
    } else c += 10;
    c += 12;
    if ((int8_t)rd8(v_pauseFlags) >= 0) {
        c += 8 + 16 + 16;
        wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
        wr16(0x813C, (uint16_t)(rd16(0x813C) - 1));
        uint8_t off = 0x80;
        if ((int16_t)rd16(0x813C) < 0) {
            c += 8 + 16 + 8 + 10;
            wr16(0x813C, 0xFFFF);
            off = 0;
        } else c += 10 + 8;
        c += 12;
        wr8(v_paletteOff, off);
    } else c += 10;
    wr8(v_paletteOff, rd8(v_paletteOff) | rd8(v_pauseFlags));
    c += 12 + 16 + 12 + 12;                               /* (then $0012E0's test, tst.b 12, the bpl.w and rts below) */
    if ((int8_t)rd8(DEBUG_COLOURS) >= 0) c += 10 + 16;
    cpu_charge_insn(c);
    DebugColoursEnd();
}

/* $01CB30. The stage frame's first call, nothing (an rts). */
void StageNothing(void)
{
}
