/* The stage's introduction, mode $34 (StageIntro, the screen reset, the stage's music, the
 * font's tiles loaded a row a frame, then the "STAGE N" banner), mode $38 (StageIntroWait, the
 * banner's text written line by line from v_stageMessage, Start skipping, until the fade is
 * done), and the entry into the stage (mode $C). */
#include "game.h"

#define STAGE_MUSIC 0xA230               /* the stage's music, 0 for none */
#define FONT_VRAM 0x8146                 /* the font's VRAM address, $400 a row */
#define FONT_ROWS 0x8148                 /* rows to go, negative when done */
#define FONT_SRC 0x814A                  /* the row's offset into the font's tiles */
#define FONT_TILES 0x0ED7A4u
#define INTRO_PALETTES 0x01E334u
#define INTRO_TEXT 0x0047F2u
#define STAGE_SOUND_TABLE 0x01E40Cu      /* a byte per stage, the sound at its start */

/* ($01E3DE, inside StageIntro) The stage itself, mode $C, the weapon back, the timer, the
 * stage's sound, its graphics. */
void EnterStage(void)
{
    wr16(v_mode, 0xC);
    wr16(v_modeState, 0);
    WeaponBack();
    wr16(v_stageTimer, 0x50);
    uint16_t d0 = rd16(v_stage);
    d0 = (uint16_t)((d0 & 0xFF00) | (uint8_t)((int8_t)(uint8_t)d0 >> 1));
    wr8(0x80C8, rom8(STAGE_SOUND_TABLE + (uint32_t)(int16_t)d0));
    wr8(v_timerStop, 0);
    LoadStageGraphics();
}

/* $01E264. Mode $34, state 0 resets the screen and the objects, plays the stage's music and
 * enters the stage, state 2 loads the font a row a frame (FontRowDma, until its rows run out),
 * state 4 shows the banner, the palettes, a fade from black, the text, mode $38. */
void StageIntro(void)
{
    if (!rd16(v_modeState)) {
        ScreenReset();
        ClearStageObjects();
        uint8_t music = rd8(STAGE_MUSIC);
        if (music) PlayMusic(music);
        EnterStage();
        return;
    }
    if (rd16(v_modeState) != 4) {
        if ((int8_t)rd8(v_jobKind) < 0) return;
        if (FontRowDma() >= 0) return;
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        return;
    }
    wr16(v_mode, 0x38);
    wr16(v_modeState, 0);
    uint8_t music = rd8(STAGE_MUSIC);
    if (music) PlayMusic(music);
    LoadPalettes(INTRO_PALETTES);
    wr16(v_fadeMode, 4);
    wr16(v_fadeLevel, 0xFFF4);
    wr16(v_fadeComponents, 0xE000);
    FadeStep();
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    wr8(0xF7F5, 0);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    IntroText();
    wr16(v_camY, 0);
    wr16(v_camX, 0);
    wr16(v_camBY, 0);
    wr16(v_camBX, 0);
    ScrollTables();
}

/* $01E430. The banner's text. */
void IntroText(void)
{
    DrawText(0xC100, 0x4B9E, INTRO_TEXT);
}

/* $01E364. Mode $38, Start (once the fade's first step is done) starts a fade to black, each
 * frame a line of the stage's message (v_stageMessage, a row byte, the text, to an $FD) is
 * drawn, the fade steps on, state 2 at its first component, the stage at its second. */
void StageIntroWait(void)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    if (rd16(v_modeState) && (rd8(v_padPressed) & 0x80)) {
        wr16(v_modeState, 0);
        wr16(v_fadeMode, 2);
        wr16(v_fadeLevel, 0);
        wr16(v_fadeComponents, 0xE000);
    }
    uint32_t text = rd32(v_stageMessage);
    if (text) {
        uint16_t vram = (uint16_t)((uint16_t)(bus_rd8(text) << 7) + 0x400C);
        uint16_t d3 = DrawText(0xC300, vram, text + 1);
        int32_t skip = (int16_t)(((int16_t)d3 >> 1) + 2);                /* the row byte, the text, its $FF */
        wr32(v_stageMessage, (uint32_t)((int32_t)rd32(v_stageMessage) + skip));
        if (bus_rd8(rd32(v_stageMessage)) == 0xFD) wr32(v_stageMessage, 0);
    }
    FadeStep();
    int first = bit8(v_fadeComponents, 0);
    clr8(v_fadeComponents, 0);
    if (first) {
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        return;
    }
    int second = bit8(v_fadeComponents, 1);
    clr8(v_fadeComponents, 1);
    if (!second) return;
    EnterStage();
}
