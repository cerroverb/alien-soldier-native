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

/* (in $01C3FA, $01C546) Plane A drawn, its next strips, returns whether the plane is done. */
static int DrawPlaneA(uint16_t kind)
{
    if (!kind) {
        wr16(STRIP_X, 0);
        wr16(STRIPS, 0x4000);
        sub_10DB2();
        return sub_10DB2();
    }
    if ((int16_t)kind < 0) {
        kind &= 0x7FFF;
        wr32(STRIPS, rom32(PLANE_A_LISTS - 4 + (uint32_t)(int16_t)kind));
        sub_10D16();
        return sub_10D16();
    }
    wr32(STRIPS, rom32(PLANE_A_LISTS - 4 + (uint32_t)(int16_t)kind));
    sub_10C18();
    return sub_10C18();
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
        sub_10DB2();
        return sub_10DB2();
    }
    wr32(STRIPS, rom32(PLANE_B_LISTS - 4 + (uint32_t)(int16_t)kind));
    sub_10C18();
    return sub_10C18();
}

/* $01C3FA. Mode $0C, a stage's entry, while no job list runs, state 0 the display off, the
 * objects, the registers and the stage's set-up, state 2 plane A, state 4 plane B, two strips a
 * frame, then a fade from white and the stage (mode $10), the display on. */
void StageEnter(void)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    if (rd16(v_modeState) == 4) {
        if (!DrawPlaneB(rd16(0x80AC))) return;
        wr16(v_fadeMode, 4);
        wr16(v_fadeLevel, 0xFFF4);
        wr16(v_fadeComponents, 0xE000);
        FadeStep();
        wr16(v_mode, 0x10);
        wr16(v_modeState, 0);
        wr8(v_pauseFlags, 0);
        set8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0x80);
        sub_0FF16();
        return;
    }
    if (!rd16(v_modeState)) {
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        ClearObjects();
        VdpShadowRegs();
        sub_11DD2();
        sub_1221C();
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        wr16(STRIP_COUNT, 0x1F);
        wr16(STRIP_X, rd16(0xA900));
        wr16(STRIP_Y, rd16(0xA904));
        return;
    }
    if (DrawPlaneA(rd16(0x80AA))) PlaneBNext();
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
        sub_0FF16();
        return;
    }
    if (!rd16(v_modeState)) {
        ClearObjects();
        VdpShadowRegs();
        sub_1219E();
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
        sub_10DB2();
        done = sub_10DB2();
    } else {                             /* (no $8000 case here, the lists by the value as it is) */
        wr32(STRIPS, rom32(PLANE_A_LISTS - 4 + (uint32_t)(int16_t)kind));
        sub_10C18();
        done = sub_10C18();
    }
    if (done) PlaneBNext();
}

/* $01C65C. Mode $10, the stage, the objects moved, the player, the sprites' start, the palette's
 * cycle, the stage's systems and objects, the palette's effect, the messages, the shake, the
 * sprites, the fade, at a fade's end the pause allowed again (bit 0 of $FF80F4) or the stage's
 * end (bit 1, by $FF8230, mode $2C, $34 or $68), the frame counted and frozen while paused. */
void StageMode(void)
{
    StageNothing();
    if ((int8_t)rd8(DEBUG_COLOURS) < 0) {
        wr16(0x8110, 0xC7F0);
        wr16(0x8112, 0x20);
    }
    DebugColour(0x822);
    MoveObjects();
    DebugColour(0xEEE);
    sub_13ADE();
    DebugColour(0x00E);
    SpritesStart();
    DrawListStart();
    StageBcd();
    PaletteCycle();
    DebugColour(0xE00);
    sub_13278();
    DebugColour(0x0E0);
    sub_14F98();
    sub_178FE();
    DebugColour(0x00E);
    sub_1A280();
    DebugColour(0xE00);
    sub_19992();
    DebugColour(0);
    sub_2C33A();
    RasterEffect();
    DebugColour(0);
    sub_0FF16();
    DebugColour(0xEEE);
    PaletteEffect();
    DrawListEnd();
    MessageDispatch();
    sub_12B6A();
    PlaneShake();
    DebugColour(0x00E);
    BuildSprites();
    DebugColour(0);
    FadeStep();
    if (bit8(v_fadeComponents, 0)) {
        clr8(v_fadeComponents, 0);
        wr8(v_pauseFlags, 0x41);
    } else if (bit8(v_fadeComponents, 1)) {
        clr8(v_fadeComponents, 1);
        uint16_t end = rd16(0x8230);
        if (!end) {
            wr8(v_pauseFlags, 0x41);
        } else {
            wr16(0xA21E, 0);
            if (end == 1) {
                wr16(v_mode, 0x2C);
                wr16(v_modeState, 0);
                QueueSoundUnless2(4);
            } else if (end == 3) {
                wr16(v_mode, 0x34);
                wr16(v_modeState, 0);
            } else {
                wr16(v_mode, 0x68);
                wr16(v_modeState, 0);
            }
        }
    }
    if ((int8_t)rd8(v_pauseFlags) >= 0) {
        wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
        wr16(0x813C, (uint16_t)(rd16(0x813C) - 1));
        uint8_t off = 0x80;
        if ((int16_t)rd16(0x813C) < 0) {
            wr16(0x813C, 0xFFFF);
            off = 0;
        }
        wr8(v_paletteOff, off);
    }
    wr8(v_paletteOff, rd8(v_paletteOff) | rd8(v_pauseFlags));
    DebugColoursEnd();
}

/* $01CB30. The stage frame's first call, nothing (an rts). */
void StageNothing(void)
{
}
