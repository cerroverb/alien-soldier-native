/* The game's end (modes $2C and $30), the planes scroll away, the scores, then the continue
 * screen (the credits left and a countdown), the title after it. Mode $30's states are the words
 * at $1D7CE (from $1D7E2). Alien Soldier's own code. */
#include "game.h"

#define CREDITS v_credits
#define COUNTDOWN v_paletteLevel         /* word, the continue's countdown, at $FF8068 */
#define HISCORE v_hiScore
#define GAME_OVERS 0xFF40u               /* word, the games over (BCD, up to 9999) */

/* sbcd, as the oracle's core has it, dst less src less X, in BCD */
static uint8_t sbcd(uint8_t dst, uint8_t src, int *x)
{
    unsigned res = (dst & 0x0Fu) - (src & 0x0Fu) - (unsigned)*x;
    unsigned corf = res > 0xF ? 6 : 0;
    res += (dst & 0xF0u) - (src & 0xF0u);
    if (res > 0xFF) {
        res += 0xA0;
        *x = 1;
    } else {
        *x = res < corf;
    }
    return (uint8_t)(res - corf);
}

/* $01D628. Mode $2C, state 0 the screen's reset, its tiles, the objects cleared, a fade from
 * white, one more game over counted, the display off. Then the palette, the planes' places, the
 * display on, mode $30. */
void GameOverInit(void)
{
    if (rd16(v_modeState)) {
        wr16(v_mode, 0x30);
        wr16(v_modeState, 0);
        uint32_t copy;
        LoadColours(0x00BAF0, &copy);
        FadeStep();
        wr16(0x8014, 0);
        wr16(0x8016, 0xFFF2);
        GameOverTint();
        set8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0x80);
        wr16(0xA904, 0xFF00);
        wr16(0xA900, 0);
        wr16(0xA90C, 0xFF00);
        wr16(0xA908, 0x10);
        wr8(0xA95B, 4);
        sub_103FA();
        wr8((uint16_t)(v_vdpRegs + 0x17), 3);
        wr8((uint16_t)(v_vdpRegs + 0x25), 0);
        DrawScoresAll();
        wr16(v_gameFrames, 0);
        return;
    }
    if ((int16_t)rd16(v_jobKind) < 0) return;
    ScreenReset();
    RunCommands(0x01D70A);
    sub_1B746();
    wr16(v_fadeMode, 4);
    wr16(v_fadeLevel, 0xFFF4);
    wr16(v_fadeComponents, 0xE000);
    FadeStep();
    set8(0xA209, 1);
    wr16(0x8048, 1);
    int x = 0;
    wr8((uint16_t)(GAME_OVERS + 1), Abcd(rd8((uint16_t)(GAME_OVERS + 1)), rd8(0x8049), &x));
    wr8(GAME_OVERS, Abcd(rd8(GAME_OVERS), rd8(0x8048), &x));
    if (x) wr16(GAME_OVERS, 0x9999);
    clr8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    sub_1127E();
}

/* $01D7BE. Mode $30, the state's routine. */
void GameOver(void)
{
    call68k(0x01D7E2 + (uint32_t)(int16_t)rom16(0x01D7CE + rd16(v_modeState)));
}

/* $01D8AC. The scroll table at $FFE400, 224 lines, alternately the two planes' x (the negated
 * camera, which plane first by bit 0 of $FFA281), each line on by `step` (16.16). */
void GameOverScroll(uint32_t step)
{
    uint16_t at = 0xE400;
    uint32_t a = (uint32_t)-rd32(0xA900), b = a;
    if (!bit8(0xA281, 0)) {
        uint32_t t = a;
        a = b;
        b = t;
    }
    for (int i = 0; i < 0x70; i++) {
        wr16(at, (uint16_t)(a >> 16));
        at += 4;
        a += step;
        wr16(at, (uint16_t)(b >> 16));
        at += 4;
        b += step;
    }
}

/* the planes moved on, 12 pixels, and their columns drawn (in $01D7E2) */
static void GameOverMove(void)
{
    FadeStep();
    sub_103FA();
    GameOverScroll(0xFFFF0000);
    wr16(0xA900, (uint16_t)(rd16(0xA900) + 8));
    sub_106FE((uint16_t)(rd16(0xA900) + 0x1C0), rd16(0xA904));
    wr16(0xA900, (uint16_t)(rd16(0xA900) + 4));
    sub_106FE((uint16_t)(rd16(0xA900) + 0x1C0), rd16(0xA904));
}

/* $01D7E2. State 0, the planes scroll away (a sound at frames $20 and $24), at x $3C0 a fade to
 * white. */
void GameOverAway(void)
{
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    if (rd16(v_gameFrames) == 0x20 || rd16(v_gameFrames) == 0x24) QueueSound(0x1D);
    if ((int16_t)(rd16(0xA900) - 0x3C0) >= 0) {
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        wr16(v_fadeMode, 2);
        wr16(v_fadeLevel, 0);
        wr16(v_fadeComponents, 0xE000);
    }
    GameOverMove();
}

/* $01D81E. State 2, at the fade's end the scores' planes and a fade from white, until then the
 * planes go on. */
void GameOverWhite(void)
{
    if (!bit8(v_fadeComponents, 1)) {
        GameOverMove();
        return;
    }
    clr8(v_fadeComponents, 1);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr8((uint16_t)(v_vdpRegs + 0x17), 0);
    wr8((uint16_t)(v_vdpRegs + 0x25), 0x12);
    wr16(v_fadeMode, 4);
    wr16(v_fadeLevel, 0xFFF4);
    wr16(v_fadeComponents, 0xE000);
    wr16(0xA940, 0x4000);
    wr16(0xA946, 0);
    sub_10E14();
    wr16(0xA940, 0x6000);
    wr16(0xA946, 0);
    sub_10E14();
}

/* $01D930. `count` + 1 colours from `from` to `to`, tinted by the level at $FF8016. */
void TintRow(uint16_t from, uint16_t to, uint16_t count)
{
    do {
        uint16_t c = rd16(from), r, g, b;
        from += 2;
        TintLevels(rd16(0x8016), &r, &g, &b);
        wr16(to, TintColour(c, 0xFFFF, r, g, b));
        to += 2;
    } while (count-- != 0);
}

/* $01D8EA. Lines 4-7 of the palette, tinted, into lines 0-3, four colours by the level at
 * $FF8014, three rows of five by $FF8016. */
void GameOverTint(void)
{
    uint16_t from = 0xE386, to = 0xE306;
    for (int i = 0; i < 4; i++) {
        uint16_t c = rd16(from), r, g, b;
        from += 2;
        TintLevels(rd16(0x8014), &r, &g, &b);
        wr16(to, TintColour(c, 0xFFFF, r, g, b));
        to += 2;
    }
    TintRow(0xE3A2, 0xE322, 4);
    TintRow(0xE3C2, 0xE342, 4);
    TintRow(0xE3E2, 0xE362, 4);
}

/* $01D95A. The credits left (unless the difficulty is 0). */
void DrawCredits(void)
{
    if (!rd16(v_difficulty)) return;
    DrawNumber(rd16(CREDITS), 0x4302, 0x6B42, 2);
}

/* (in $01D95A) The credits' label and its colon. */
static void DrawCreditsLabel(void)
{
    DrawText(0x2300, 0x6B34, 0x0047B2);
    DrawText(0x0300, 0x6B42, 0x004689);
}

/* $01D9A0. The continue's question. */
void DrawContinue(void)
{
    DrawText(0x6300, 0x669E, 0x004790);
}

/* $01D9CA. The stage reached (its number from the table at $5A43E), and the difficulty. */
void DrawStageReached(void)
{
    DrawText(0x2300, 0x6B06, 0x0047A1);
    DrawNumber(sub_1B404((uint16_t)(rd16(v_stage) + 2)), 0x4302, 0x6B12, 2);
    DrawText(0x0300, 0x6B12, 0x004689);
    DrawText(0x2300, 0x6B1A, 0x0047BA);
    DrawText(0x4300, 0x6B26, rd16(v_difficulty) ? 0x0047C6 : 0x0047C1);
}

/* $01D9B4. The countdown's digit, then DrawStageReached. */
void DrawCountdown(void)
{
    DrawNumber(rd16(COUNTDOWN), 0x4302, 0x66B0, 1);
    DrawStageReached();
}

/* (the code at $01DA44, in $01D95A's routine) The difficulty 0's line, a label, and the
 * stage's password (4 bytes from the table at $A82A by stage and difficulty, kept at $FFFF3A)
 * as text. The 68k builds the table's address in d0, whose high word is 0 here
 * (PaletteFromList cleared d0, only word operations follow, as the records show). */
static void DrawPasswordLine(void)
{
    DrawText(0x2300, 0x6B32, 0x0047A8);
    uint32_t at = (uint32_t)(uint16_t)(rd16(v_stage) << 2) + 0xA82A;
    at += (uint16_t)(rd16(v_difficulty) << 1);
    wr32(0x9980, bus_rd32(at));
    wr32(0xFF3A, bus_rd32(at));
    wr8(0x9984, 0xFF);
    DrawText(0x4300, 0x6B44, 0xFFFF9980);
}

/* $01DA90. State $A, the continue screen, the display off, the planes' places 0, no credits
 * left, the title (mode $14). Else the countdown 9 (10 seconds), the palette, the texts, the
 * planes, a fade from white, the credits' label, or with the difficulty 0 the password. */
void ContinueInit(void)
{
    clr8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0);
    wr32(0xA900, 0);
    wr32(0xA904, 0);
    wr32(0xA908, 0);
    wr32(0xA90C, 0);
    if (!rd16(CREDITS)) {
        wr16(v_mode, 0x14);
        wr16(v_modeState, 0);
        return;
    }
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr32(COUNTDOWN, 0x000A0000);
    wr32(COUNTDOWN, rd32(COUNTDOWN) - 0x200);
    PaletteFromList(0x00B95A);
    DrawContinue();
    DrawStageReached();
    wr16(0xA940, 0x4000);
    wr16(0xA946, 0);
    sub_10E14();
    wr16(0xA940, 0x6000);
    wr16(0xA946, 0);
    sub_10E14();
    wr16(v_fadeMode, 4);
    wr16(v_fadeLevel, 0xFFF4);
    wr16(v_fadeComponents, 0xE000);
    if (rd16(v_difficulty)) DrawCreditsLabel();
    else DrawPasswordLine();
}

/* $01DB28. State $C, the display on, the credits, the fade, at its end a sound. */
void ContinueFadeIn(void)
{
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    DrawCredits();
    sub_103FA();
    FadeStep();
    if (!bit8(v_fadeComponents, 0)) return;
    clr8(v_fadeComponents, 0);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    QueueSoundUnless1(0x94);
}

/* $01DB5C. State $E, the countdown ($200 a frame on the long, a second a digit, A, B or C a
 * digit at once, with a sound), at its end a fade to white and state $12. Start, a credit used,
 * a fade to white, state $10. */
void ContinueCount(void)
{
    DrawCredits();
    DrawCountdown();
    if (rd8(v_padPressed) & 0x70) {
        QueueSound(0xA2);
        wr16(COUNTDOWN, (uint16_t)(rd16(COUNTDOWN) - 1));
        if ((int16_t)rd16(COUNTDOWN) < 0) goto over;
    } else {
        uint16_t before = rd16(COUNTDOWN);
        wr32(COUNTDOWN, rd32(COUNTDOWN) - 0x200);
        if ((int32_t)rd32(COUNTDOWN) < 0) goto over;
        if (before != rd16(COUNTDOWN)) QueueSound(0xA2);
    }
    if (rd8(v_padPressed) & 0x80) {
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        QueueSound(1);
        wr16(v_fadeMode, 2);
        wr16(v_fadeLevel, 0);
        wr16(v_fadeComponents, 0xE000);
        if (rd16(v_difficulty)) {
            int x = 0;
            wr8(0xA229, sbcd(rd8(0xA229), 1, &x));
        }
    }
    goto done;
over:
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 4));
    QueueSound(1);
    wr16(v_fadeMode, 2);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeComponents, 0xE000);
done:
    FadeStep();
    sub_103FA();
}

/* $01DC34. State $12, at the fade's end the title (mode $14). */
void ContinueLeave(void)
{
    if (!bit8(v_fadeComponents, 1)) {
        FadeStep();
        sub_103FA();
        return;
    }
    clr8(v_fadeComponents, 1);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr16(v_mode, 0x14);
    wr16(v_modeState, 0);
}

/* $01DC4C. The scores' screen drawn. */
void DrawScoresAll(void)
{
    DrawScores();
}

/* $01DC52. State 4, the scores, the fade, at its end the stage's visit counted, the plane's
 * tiles, its map. */
void ScoresIn(void)
{
    wr16(0xA90C, 0x50);
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    DrawHiScore();
    DrawScore();
    sub_103FA();
    FadeStep();
    if (!bit8(v_fadeComponents, 0)) return;
    clr8(v_fadeComponents, 0);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    CountVisit();
    RunCommands(0x01DCB2);
    sub_1119E(0x4000, 15, 0xFFFF2020);
    sub_10F4E(0x01DCC4);
    wr16(0xA908, 0);
}

/* $01DCDA. State 6, the scores until Start, then a fade to white. */
void Scores(void)
{
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    sub_1FBEC();
    DrawHiScore();
    DrawScore();
    sub_103FA();
    FadeStep();
    if (!(rd8(v_padPressed) & 0x80)) return;
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr16(v_fadeMode, 2);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeComponents, 0xE000);
}

/* $01DD16. State 8, at the fade's end the next state. */
void ScoresLeave(void)
{
    FadeStep();
    if (!bit8(v_fadeComponents, 1)) return;
    clr8(v_fadeComponents, 1);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr8((uint16_t)(v_vdpRegs + 0x25), 0);
}

/* $01DEA4. The high score (lit while v_scoreOn is $FFFF, on the frames bit 1 of $FFA001 is 0). */
void DrawHiScore(void)
{
    uint16_t tile = 0xC302;
    if (rd16(v_scoreOn) == 0xFFFF && !bit8(0xA001, 1)) tile = 0x8302;
    DrawNumber(rd32(HISCORE), tile, 0x52AA, 8);
}

/* $01DECC. The score (the high score, lit, on those frames). */
void DrawScore(void)
{
    uint32_t score = rd32(v_score);
    uint16_t tile = 0xC302;
    if (rd16(v_scoreOn) == 0xFFFF && !bit8(0xA001, 1)) {
        tile = 0x8302;
        score = rd32(HISCORE);
    }
    DrawNumber(score, tile, 0x53AA, 8);
}

/* $01DF0E. The count at $FFFF42 (4 digits). */
void DrawCount42(void)
{
    DrawNumber(rd16(0xFF42), 0xC302, 0x55B8, 4);
}

/* $01DF24. The count at $FFFF44 (4 digits). */
void DrawCount44(void)
{
    DrawNumber(rd16(0xFF44), 0xC302, 0x56B8, 4);
}

/* $01DDCC. The scores' screen, a new high score kept (v_scoreOn $FFFF), the numbers and the
 * texts. */
void DrawScores(void)
{
    uint32_t score = rd32(v_score);
    if ((int32_t)(score - rd32(HISCORE)) >= 0) {
        wr32(HISCORE, score);
        wr16(v_scoreOn, 0xFFFF);
    }
    DrawHiScore();
    DrawScore();
    DrawCount42();
    DrawCount44();
    DrawTextTall(0xE300, 0x5120, 0x0047FE);
    DrawTextTall(0x8300, 0x528A, 0x004806);
    DrawTextTall(0xA300, 0x52AA, 0x00468C);
    DrawTextTall(0x8300, 0x538A, 0x004811);
    DrawTextTall(0xA300, 0x53AA, 0x00468C);
    DrawTextTall(0x8300, 0x558A, 0x004820);
    DrawTextTall(0xA300, 0x55B8, 0x004687);
    DrawTextTall(0x8300, 0x568A, 0x004832);
    DrawTextTall(0xA300, 0x56B8, 0x004687);
}
