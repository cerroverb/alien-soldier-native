/* The stages' times screen's text helpers, BCD numbers and marks into a line of text at a0
 * (the font's codes, a digit is itself plus 1, $22 a blank). Alien Soldier's own code. */
#include "game.h"

/* sbcd, as the oracle's core has it, dst less src less X, in BCD */
uint8_t Sbcd(uint8_t dst, uint8_t src, int *x)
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

/* $020190. The text's end ($FF). */
uint32_t PutEnd(uint32_t at)
{
    bus_wr8(at, 0xFF);
    return at + 1;
}

/* $020196. A space (0). */
uint32_t PutSpace(uint32_t at)
{
    bus_wr8(at, 0);
    return at + 1;
}

/* $02019C. A colon ($25). */
uint32_t PutColon(uint32_t at)
{
    bus_wr8(at, 0x25);
    return at + 1;
}

/* $0201A2. A mark ($2A). */
uint32_t PutMark(uint32_t at)
{
    bus_wr8(at, 0x2A);
    return at + 1;
}

/* $0201A8. Two BCD digits (a negative byte, two blanks). */
uint32_t PutBcd2(uint8_t bcd, uint32_t at)
{
    if (bcd & 0x80) {
        bus_wr8(at, 0x22);
        bus_wr8(at + 1, 0x22);
        return at + 2;
    }
    bus_wr8(at, (uint8_t)((bcd >> 4) + 1));
    bus_wr8(at + 1, (uint8_t)((bcd & 0xF) + 1));
    return at + 2;
}

/* $0201C8. Three BCD digits of a word (negative, three blanks), the first two bytes are the
 * word shifted right by 8 and by 4, plus 1, as the 68k leaves them. */
uint32_t PutBcd3(uint16_t bcd, uint32_t at)
{
    if (bcd & 0x8000) {
        bus_wr8(at, 0x22);
        bus_wr8(at + 1, 0x22);
        bus_wr8(at + 2, 0x22);
        return at + 3;
    }
    bus_wr8(at, (uint8_t)((uint8_t)(bcd >> 8) + 1));
    bus_wr8(at + 1, (uint8_t)((uint8_t)(bcd >> 4) + 1));
    bus_wr8(at + 2, (uint8_t)((bcd & 0xF) + 1));
    return at + 3;
}

/* $020208. A time's difference in BCD, ($FF9412:$FF9413) less ($FF9410:$FF9411), minutes and
 * seconds (60 to a minute), returns the minutes, the seconds in *seconds. */
uint8_t TimeDiff(uint8_t *seconds)
{
    int x = 0;
    uint8_t minutes = Sbcd(rd8(0x9412), rd8(0x9410), &x);
    uint8_t s = rd8(0x9413), from = rd8(0x9411);
    if (s < from) {
        x = 0;
        minutes = Sbcd(minutes, 1, &x);
        x = 0;
        s = Abcd(s, 0x60, &x);
    }
    x = 0;
    *seconds = Sbcd(s, from, &x);
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | minutes;
    return minutes;
}

/* $0201F4. The time's difference as "mm:ss". */
uint32_t PutTimeDiff(uint32_t at)
{
    uint8_t seconds, minutes = TimeDiff(&seconds);
    at = PutBcd2(minutes, at);
    at = PutColon(at);
    return PutBcd2(seconds, at);
}

/* ---- the screen itself (state 6 of the scores screen, mode $2C) ---- */

/* the screen's words (the scores screen's RAM, the lines of text follow at $FF9450) */
#define TM_STATE      0x9400u            /* word, the state, an index times 2 (the table at $1FC1A) */
#define TM_LINE       0x9402u            /* word, the stage counted (times 2 while the text is built), then the line drawn */
#define TM_ROW        0x9404u            /* word, the VRAM offset of the line drawn (a row $100) */
#define TM_TEXT       0x9406u            /* word, the offset of the line's text ($26 a line), the highlight's colour in TimesHighlight */
#define TM_CAM_END    0x9408u            /* word, the camera's y when the lines are in */
#define TM_TIME_A     0x940Au            /* word, the stage's time, split time and clear time (BCD mm:ss) */
#define TM_TIME_B     0x940Cu
#define TM_TIME_C     0x940Eu
#define TM_FROM       0x9410u            /* words, TimeDiff's operands (the later at +2) */
#define TM_CURSOR     0x9414u            /* word, the line under the cursor */
#define TM_HI_TEXT    0x9416u            /* word, the current stage's text offset */
#define TM_HI_VRAM    0x9418u            /* word, its VRAM offset ($FFFF, none) */
#define TM_STEP_X     0x941Au            /* word, the camera's x step held (-1, 0, 1) */
#define TM_STEP_Y     0x941Cu            /* word, the camera's y step held */
#define TM_NAME       0x941Eu            /* word, the offset of the line's name ($16 a name) */
#define TM_HI_NAME    0x9420u            /* word, the current stage's */
#define TM_LINE_AT    0x9422u            /* word, the line's text address */
#define TM_SOUNDED    0x9424u            /* word, the arrival's sound played */
#define TM_TOTAL      0x9428u            /* 3 bytes, the stages' times' total, BCD h, m, s */
#define TM_TOTAL_DIFF 0x942Cu            /* 3 bytes, the clear times' total */
#define TM_VISITS     0x9430u            /* 3 bytes, the visits' total, 5 BCD digits */
#define TM_SECONDS    0x9434u            /* word, the times' total in seconds */
#define TM_DIFF_SECS  0x9436u            /* word, the clear times' total in seconds */
#define TM_VISIT_SUM  0x9438u            /* word, the visits summed */
#define TM_MOVED      0x943Au            /* word, the cursor's sound is owed */
#define TM_CAM_MIN    0x943Cu            /* word, the camera's lowest y */
#define TM_LAST_LINE  0x943Eu            /* word, the last line the cursor reaches */
#define TM_ALL        0x9442u            /* word, nonzero when the screen shows every stage (from $FFFF46) */
#define TM_LINES      0xFFFF9450u        /* the lines of text, $26 bytes each */
#define ALL_FLAG      0xFF46u            /* word, taken into TM_ALL and cleared, set elsewhere (the game cleared, an inference) */
#define STAGE_TIMES   0x01CE4Cu          /* words, by stage, the time a stage starts with */
#define SPLIT_TIMES   0xAA00u            /* words, by stage, v_timer at the stage's message */
#define CLEAR_TIMES   0xAA80u            /* words, by stage, v_timer at the stage's end */
#define VISITS        0xAB00u            /* words, by stage, the times its results were seen */
#define BCD_TABLE     0x05A43Eu          /* a word per number, its decimal digits (BCD) */
#define TEXT_BLANK    0x020650u          /* the names' blank line */
#define TEXT_NAMES    0x020666u          /* the stages' names, $16 bytes each */
#define TEXT_TOTAL    0x020910u          /* the three totals' labels, $17 bytes each */
#define TEXT_TOTAL2   0x020927u
#define TEXT_TOTAL3   0x02093Eu
#define LINE_LEN      0x26
#define NAME_LEN      0x16

/* $01FC26. State 0, the lines of text built at $FF9450, one a stage (25), its number, its time
 * (marks past the stage reached, or when its split is unset), then its split less its time, its
 * clear time less its split, its clear time less its time (blanks where unset), and the visits
 * (blanks when unset with no clear time), then 6 blank lines, the totals (TimesTotals). The
 * camera set over the first lines. With d0 always 1 the shorter layout never ran. */
void TimesInit(void)
{
    wr16(TM_STATE, (uint16_t)(rd16(TM_STATE) + 2));
    uint16_t d0 = 1;
    wr16(TM_ALL, rd16(ALL_FLAG));
    wr16(ALL_FLAG, 0);
    if (rd16(TM_ALL) == 0 && d0 == 0) {
        wr16(TM_LAST_LINE, 0x13);
        wr16(TM_CAM_MIN, 0xFF40);
    } else {
        wr16(TM_LAST_LINE, 0x17);
        wr16(TM_CAM_MIN, 0xFEF0);
    }
    wr16(v_camBY, 0x50);
    wr16(v_camY, 0xF0);
    wr16(v_camX, 0);
    uint32_t at = TM_LINES, times = STAGE_TIMES;
    uint16_t split = SPLIT_TIMES, clear = CLEAR_TIMES, visits = VISITS;
    uint8_t n = 0;
    for (int k = 0x18; k >= 0; k--) {
        int x = 0;
        n = Abcd(n, 1, &x);
        at = PutBcd2(n, at);
        at = PutSpace(at);
        at = PutSpace(at);
        uint16_t stage = rd16(TM_LINE);
        wr16(TM_LINE, (uint16_t)(stage + 2));
        int shown = stage <= rd16(v_stage) && (!(rd16(split) & 0x8000) || stage == rd16(v_stage));
        if (shown) {
            wr16(TM_TIME_A, rom16(times));
            at = PutBcd2(rom8(times), at);
            at = PutColon(at);
            at = PutBcd2(rom8(times + 1), at);
        } else {
            at = PutMark(at);
            at = PutMark(at);
            at = PutColon(at);
            at = PutMark(at);
            at = PutMark(at);
        }
        times += 2;
        at = PutSpace(at);
        at = PutSpace(at);
        wr16(TM_TIME_B, rd16(split));
        split += 2;
        if (!(rd16(TM_TIME_B) & 0x8000)) {
            wr16(TM_FROM + 2, rd16(TM_TIME_A));
            wr16(TM_FROM, rd16(TM_TIME_B));
            at = PutTimeDiff(at);
        } else {
            at = PutBcd2(0xFF, at);
            at = PutColon(at);
            at = PutBcd2(0xFF, at);
        }
        at = PutSpace(at);
        at = PutSpace(at);
        wr16(TM_TIME_C, rd16(clear));
        clear += 2;
        if (!(rd16(TM_TIME_C) & 0x8000)) {
            wr16(TM_FROM + 2, rd16(TM_TIME_B));
            wr16(TM_FROM, rd16(TM_TIME_C));
            at = PutTimeDiff(at);
        } else {
            at = PutBcd2(0xFF, at);
            at = PutColon(at);
            at = PutBcd2(0xFF, at);
        }
        at = PutSpace(at);
        at = PutSpace(at);
        if (!(rd16(TM_TIME_C) & 0x8000)) {
            wr16(TM_FROM + 2, rd16(TM_TIME_A));
            wr16(TM_FROM, rd16(TM_TIME_C));
            at = PutTimeDiff(at);
        } else {
            at = PutBcd2(0xFF, at);
            at = PutColon(at);
            at = PutBcd2(0xFF, at);
        }
        at = PutSpace(at);
        at = PutSpace(at);
        uint16_t v = rd16(visits);
        visits += 2;
        if (!(v & 0x8000) || !(rd16((uint16_t)(clear - 2)) & 0x8000))
            v = rom16(BCD_TABLE + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(v + 1) << 1));
        at = PutBcd3(v, at);
        at = PutSpace(at);
        at = PutSpace(at);
        at = PutEnd(at);
    }
    for (int l = 5; l >= 0; l--) {
        for (int k = 0x24; k >= 0; k--) at = PutSpace(at);
        at = PutEnd(at);
    }
    TimesTotals();
    wr16(TM_LINE, 0);
    wr16(TM_ROW, 0);
    wr16(TM_TEXT, 0);
    wr16(TM_CAM_END, 0);
    wr16(TM_SOUNDED, 0);
}

/* $02040C. A BCD byte (two digits of d0) as a number. */
uint16_t BcdToBin(uint16_t bcd)
{
    uint16_t hi = (uint16_t)((bcd >> 4) & 0xF);
    return (uint16_t)((bcd & 0xF) + hi * 10);
}

/* $020420. The number d0 as BCD (the low byte of its word in the table a1) at a0. */
uint32_t PutBcdByte(uint16_t n, uint32_t at, uint32_t table)
{
    uint16_t v = (uint16_t)(rom16(table + (uint32_t)(int32_t)(int16_t)(uint16_t)(n << 1)) & 0xFF);
    bus_wr8(at, (uint8_t)v);
    return at + 1;
}

/* $0203E8. A count of seconds (d6) as three BCD bytes at a0, hours, minutes, seconds (the
 * table a1). */
uint32_t PutHms(uint32_t seconds, uint32_t at, uint32_t table)
{
    uint32_t q = seconds / 0xE10, r = seconds % 0xE10;
    at = PutBcdByte((uint16_t)q, at, table);
    q = r / 0x3C; r = r % 0x3C;
    at = PutBcdByte((uint16_t)q, at, table);
    return PutBcdByte((uint16_t)r, at, table);
}

/* $020318. The totals' three lines at $FF9852, each its label (22 bytes), the total as
 * "hh:mm:ss" (the visits as five digits after three blanks), 7 blanks and the end. */
void TimesTotalLines(void)
{
    uint32_t at = TM_LINES + 0x402;
    for (int k = 0; k < 0x16; k++) bus_wr8(at++, rom8(TEXT_TOTAL + k));
    at = PutBcd2(rd8(TM_TOTAL), at);
    bus_wr8(at++, 0x25);
    at = PutBcd2(rd8(TM_TOTAL + 1), at);
    bus_wr8(at++, 0x25);
    at = PutBcd2(rd8(TM_TOTAL + 2), at);
    for (int k = 0; k < 7; k++) bus_wr8(at++, 0);
    at = PutEnd(at);
    for (int k = 0; k < 0x16; k++) bus_wr8(at++, rom8(TEXT_TOTAL2 + k));
    at = PutBcd2(rd8(TM_TOTAL_DIFF), at);
    bus_wr8(at++, 0x25);
    at = PutBcd2(rd8(TM_TOTAL_DIFF + 1), at);
    bus_wr8(at++, 0x25);
    at = PutBcd2(rd8(TM_TOTAL_DIFF + 2), at);
    for (int k = 0; k < 7; k++) bus_wr8(at++, 0);
    at = PutEnd(at);
    for (int k = 0; k < 0x16; k++) bus_wr8(at++, rom8(TEXT_TOTAL3 + k));
    bus_wr8(at++, 0);
    bus_wr8(at++, 0);
    bus_wr8(at++, 0);
    at = PutBcd2(rd8(TM_VISITS), at);
    at = PutBcd2(rd8(TM_VISITS + 1), at);
    bus_wr8(at++, (uint8_t)((rd8(TM_VISITS + 2) >> 4) + 1));
    for (int k = 0; k < 7; k++) bus_wr8(at++, 0);
    PutEnd(at);
}

/* $02024A. The totals over the stages with a split or a visit, the times in seconds, the
 * visits plus one each, the clear times less the times in seconds (where the clear time is
 * set), as BCD at TM_TOTAL, TM_VISITS and TM_TOTAL_DIFF, then their lines (the high words of
 * d5 and d6 taken as 0, as TimesInit leaves them). */
void TimesTotals(void)
{
    uint32_t times = STAGE_TIMES;
    uint16_t split = SPLIT_TIMES, clear = CLEAR_TIMES, visits = VISITS;
    wr16(TM_SECONDS, 0);
    wr16(TM_VISIT_SUM, 0);
    wr16(TM_DIFF_SECS, 0);
    for (int k = 0x18; k >= 0; k--) {
        if (!(rd16(split) & 0x8000) || !(rd16(visits) & 0x8000)) {
            uint16_t m = BcdToBin(rom8(times)), s = BcdToBin(rom8(times + 1));
            reg_d2 = (uint32_t)m * 0x3C;   /* d2, the minutes times 60 (mulu's long) */
            wr16(TM_SECONDS, (uint16_t)(rd16(TM_SECONDS) + (uint16_t)(s + m * 0x3C)));
            wr16(TM_VISIT_SUM, (uint16_t)(rd16(TM_VISIT_SUM) + (uint16_t)(rd16(visits) + 1)));
            wr16(TM_FROM + 2, rom16(times));
            wr16(TM_FROM, rd16(clear));
            if (!(rd16(clear) & 0x8000)) {
                uint8_t sec, min = TimeDiff(&sec);
                m = BcdToBin(min);
                reg_d2 = (uint32_t)m * 0x3C;
                s = BcdToBin(sec);
                wr16(TM_DIFF_SECS, (uint16_t)(rd16(TM_DIFF_SECS) + (uint16_t)(s + m * 0x3C)));
            }
        }
        times += 2; split += 2; clear += 2; visits += 2;
    }
    PutHms(rd16(TM_SECONDS), 0xFFFF0000u | TM_TOTAL, BCD_TABLE);
    uint16_t sum = rd16(TM_VISIT_SUM);
    uint16_t q = (uint16_t)(sum / 10), r = (uint16_t)(sum % 10);
    wr16(TM_VISITS, rom16(BCD_TABLE + (uint32_t)(uint16_t)(q << 1)));
    wr8(TM_VISITS + 2, (uint8_t)((rom16(BCD_TABLE + (uint32_t)(uint16_t)(r << 1)) & 0xF) << 4));
    PutHms(rd16(TM_DIFF_SECS), 0xFFFF0000u | TM_TOTAL_DIFF, BCD_TABLE);
    TimesTotalLines();
}

/* a line of text drawn, at its text offset TM_TEXT on the row TM_ROW, in the current stage's
 * colour ($6300, the line remembered as the highlight) when it is line `line`, else by its
 * marks ($2300 with marks, $4300 without, the highlight forgotten when it was this row), then
 * its name ($6300) or, when the line's 12th byte is a blank, the blank line in the line's
 * colour, at +$4A */
static void draw_line(uint16_t line)
{
    uint16_t text = (uint16_t)(0x9450 + rd16(TM_TEXT));
    wr16(TM_LINE_AT, text);
    uint16_t vram = (uint16_t)(0x4006 + rd16(TM_ROW));
    uint16_t colour;
    if ((rd16(v_stage) >> 1) != line) {
        colour = rd8((uint16_t)(text + 4)) == 0x2A ? 0x2300 : 0x4300;
        if (vram == rd16(TM_HI_VRAM)) wr16(TM_HI_VRAM, 0xFFFF);   /* never ran in the recorded runs */
    } else {
        colour = 0x6300;
        wr16(TM_HI_TEXT, rd16(TM_TEXT));
        wr16(TM_HI_NAME, rd16(TM_NAME));
        wr16(TM_HI_VRAM, vram);
    }
    DrawText(colour, vram, 0xFFFF0000u | text);
    text = rd16(TM_LINE_AT);
    uint32_t name;
    if (rd8((uint16_t)(text + 0xB)) == 0x22) {
        colour = rd8((uint16_t)(text + 4)) == 0x2A ? 0x2300 : 0x4300;
        name = TEXT_BLANK;
    } else {
        colour = 0x6300;
        name = TEXT_NAMES + rd16(TM_NAME);
    }
    DrawText(colour, (uint16_t)(0x4050 + rd16(TM_ROW)), name);
}

/* $01FDEC. State 2, a line drawn a frame (draw_line) until 10 are, the next state then. */
void TimesDrawLines(void)
{
    draw_line(rd16(TM_LINE));
    wr16(TM_ROW, (uint16_t)(rd16(TM_ROW) + 0x100));
    wr16(TM_TEXT, (uint16_t)(rd16(TM_TEXT) + LINE_LEN));
    wr16(TM_NAME, (uint16_t)(rd16(TM_NAME) + NAME_LEN));
    wr16(TM_LINE, (uint16_t)(rd16(TM_LINE) + 1));
    if (rd16(TM_LINE) >= 0xA) wr16(TM_STATE, (uint16_t)(rd16(TM_STATE) + 2));
}

/* $01FEAE. State 4, both planes scroll up 2 a frame until the camera's y is $90, then the
 * next state, the camera's end $90 less 8 a stage (or $FEF0 when every stage shows, never
 * ran). */
void TimesScrollIn(void)
{
    wr16(v_camBY, (uint16_t)(rd16(v_camBY) - 2));
    wr16(v_camY, (uint16_t)(rd16(v_camY) - 2));
    if (rd16(v_camY) != 0x90) return;
    wr16(TM_STATE, (uint16_t)(rd16(TM_STATE) + 2));
    if (rd16(TM_ALL)) {
        wr16(TM_CAM_END, 0xFEF0);
        return;
    }
    wr16(TM_CAM_END, (uint16_t)(0x90 - (uint16_t)(rd16(v_stage) << 3)));
}

/* $01FFF0. The arrival's sound ($85), once, when the camera is within $48 of its end. */
void TimesArrivalSound(void)
{
    if (rd16(TM_SOUNDED)) return;
    if ((int16_t)((uint16_t)(rd16(TM_CAM_END) + 0x48) - rd16(v_camY)) < 0) return;
    wr16(TM_SOUNDED, 1);
    QueueSoundUnless2(0x85);
}

/* $01FEE2. State 6, the camera scrolls to its end 2 a frame while the lines from the 11th
 * are drawn one a frame, the next state once 16 are. */
void TimesDrawMore(void)
{
    TimesArrivalSound();
    if (rd16(TM_CAM_END) != rd16(v_camY)) wr16(v_camY, (uint16_t)(rd16(v_camY) - 2));
    draw_line(rd16(TM_LINE));
    wr16(TM_NAME, (uint16_t)(rd16(TM_NAME) + NAME_LEN));
    wr16(TM_ROW, (uint16_t)(rd16(TM_ROW) + 0x100));
    wr16(TM_TEXT, (uint16_t)(rd16(TM_TEXT) + LINE_LEN));
    wr16(TM_LINE, (uint16_t)(rd16(TM_LINE) + 1));
    if (rd16(TM_LINE) >= 0x10) wr16(TM_STATE, (uint16_t)(rd16(TM_STATE) + 2));
}

/* $020592. The cursor's sound ($EF) on the frames divisible by 4. */
void TimesCursorSound(void)
{
    if (bit8(0xA001, 0) || bit8(0xA001, 1)) return;
    QueueSoundUnless2(0xEF);
}

/* $02042E. The line the camera's step TM_STEP_Y uncovers redrawn (draw_line's colours), the
 * line at the camera's y ($90 less y, in rows of 16), 7 on when scrolling up, 9 back when
 * down, when it is between 9 and the last line, the totals' lines ($1B-$1D) have their label
 * $16 bytes in and $2A columns on, and their line in colour $300. Then the camera moves by the
 * step, with the cursor's sound in state $A. */
void TimesRedrawLine(void)
{
    uint16_t d1 = (uint16_t)(((uint16_t)(0x90 - rd16(v_camY)) & 0xFFF0) >> 4);
    uint16_t d4 = d1;
    if (d1 >= 9 && d1 <= rd16(TM_LAST_LINE)) {
        if ((int16_t)rd16(TM_STEP_Y) < 0) d1 += 7;
        else d1 -= 9;
        wr16(TM_CURSOR, d1);
        uint16_t line = d1;
        wr16(TM_NAME, (uint16_t)(d1 * NAME_LEN));
        d1 = (uint16_t)(d1 * LINE_LEN);
        uint16_t text = (uint16_t)(0x9450 + d1);
        wr16(TM_LINE_AT, text);
        d4 = (uint16_t)(((uint16_t)(d4 - 9) & 0xF) * 0x100);
        wr16(TM_ROW, d4);
        d4 += 0x4006;
        uint16_t colour;
        if ((rd16(v_stage) >> 1) != line) {
            colour = rd8((uint16_t)(text + 4)) == 0x2A ? 0x2300 : 0x4300;
            if (d4 == rd16(TM_HI_VRAM)) wr16(TM_HI_VRAM, 0xFFFF);
        } else {
            colour = 0x6300;
            wr16(TM_HI_TEXT, d1);
            wr16(TM_HI_VRAM, d4);
            wr16(TM_HI_NAME, rd16(TM_NAME));
        }
        uint16_t cursor = rd16(TM_CURSOR);
        if (cursor >= 0x1B && cursor <= 0x1D) {
            text += NAME_LEN;
            d4 += 0x2A;
        }
        DrawText(colour, d4, 0xFFFF0000u | text);
        cursor = rd16(TM_CURSOR);
        uint32_t label = cursor == 0x1B ? TEXT_TOTAL : cursor == 0x1C ? TEXT_TOTAL2 : cursor == 0x1D ? TEXT_TOTAL3 : 0;
        if (label) DrawText(0x300, (uint16_t)(rd16(TM_ROW) + 0x4006), label);
        text = rd16(TM_LINE_AT);
        uint32_t name;
        if (rd8((uint16_t)(text + 0xB)) == 0x22) {
            colour = rd8((uint16_t)(text + 4)) == 0x2A ? 0x2300 : 0x4300;
            name = TEXT_BLANK;
        } else {
            colour = 0x6300;
            name = TEXT_NAMES + rd16(TM_NAME);
        }
        DrawText(colour, (uint16_t)(rd16(TM_ROW) + 0x4050), name);
    } else {
        wr16(TM_CURSOR, d1);
    }
    wr16(v_camY, (uint16_t)(rd16(v_camY) + rd16(TM_STEP_Y)));
    if (rd16(TM_STATE) == 0xA) TimesCursorSound();
}

/* $01FFCA. A step of the camera toward its end, none (TM_STEP_Y 0) once there or at its
 * lowest, else up by 1 with the line uncovered redrawn. */
void TimesScrollStep(void)
{
    if (rd16(TM_CAM_END) != rd16(v_camY) && (int16_t)(rd16(v_camY) - rd16(TM_CAM_MIN)) > 0) {
        wr16(TM_STEP_Y, 0xFFFF);
        TimesRedrawLine();
        return;
    }
    wr16(TM_STEP_Y, 0);
}

/* $0205AE. The current stage's line (TM_HI_VRAM, unless none) redrawn in the blink's colour
 * ($300 on the frames bit 1 of the frame count is set, else $6300, kept at TM_TEXT), the line
 * when bit 14 of its VRAM offset is set, then its name (or the blank line) at +$4A likewise. */
void TimesHighlight(void)
{
    if (rd8(TM_HI_VRAM) & 0x80) return;
    uint16_t colour = bit8(v_vblankCount + 1, 1) ? 0x300 : 0x6300;
    wr16(TM_TEXT, colour);
    uint16_t text = (uint16_t)(0x9450 + rd16(TM_HI_TEXT));
    wr16(TM_LINE_AT, text);
    uint16_t vram = rd16(TM_HI_VRAM);
    if (vram & 0x4000) DrawText(colour, vram, 0xFFFF0000u | text);
    text = rd16(TM_LINE_AT);
    uint32_t name = rd8((uint16_t)(text + 0xB)) == 0x22 ? TEXT_BLANK : TEXT_NAMES + rd16(TM_HI_NAME);
    vram = (uint16_t)(rd16(TM_HI_VRAM) + 0x4A);
    if (vram & 0x4000) DrawText(rd16(TM_TEXT), vram, name);
}

/* $01FFAA. State 8, the camera scrolls to its end two steps a frame (TimesScrollStep), the
 * highlight blinking, the next state once it stops. */
void TimesScroll(void)
{
    TimesArrivalSound();
    TimesScrollStep();
    if (rd16(TM_STEP_Y)) {
        TimesScrollStep();
        if (rd16(TM_STEP_Y)) {
            TimesHighlight();
            return;
        }
    }
    wr16(TM_STATE, (uint16_t)(rd16(TM_STATE) + 2));
}

/* $020024. The pads move the camera, left and right by 1 within 0-$D0 (the step kept, the
 * sound owed), up and down by 1 within the end and $90 (TimesRedrawLine), with nothing
 * pressed the x step runs on until a stop ($30, $60, $A0, $D0 or 0, the sound $DB once there,
 * nothing held) and the y step until a row's edge, both clamped. */
void TimesPadStep(void)
{
    uint8_t held = rd8(v_padHeld);
    uint16_t x;
    int stop = 0;
    if (held & 4) {
        x = (uint16_t)(rd16(v_camX) - 1);
        if ((int16_t)x < 0) {
            stop = 1;
        } else {
            wr16(TM_MOVED, 1);
            wr16(TM_STEP_X, 0xFFFF);
            wr16(v_camX, (uint16_t)(rd16(v_camX) - 1));
        }
    }
    if (!stop) {
        if (held & 8) {
            x = (uint16_t)(rd16(v_camX) + 1);
            if ((int16_t)x > 0xD0) {
                stop = 1;
            } else {
                wr16(TM_MOVED, 1);
                wr16(TM_STEP_X, 1);
                wr16(v_camX, (uint16_t)(rd16(v_camX) + 1));
            }
        }
    }
    if (stop) {
        if (rd16(TM_MOVED)) {
            wr16(TM_MOVED, 0);
            QueueSoundUnless2(0xDB);
        }
        wr16(TM_STEP_X, 0);
    }
    if (held & 1) {
        if ((int16_t)(uint16_t)(rd16(v_camY) + 1) > 0x90) {
            wr16(TM_STEP_Y, 0);
            return;
        }
        wr16(TM_STEP_Y, 1);
        TimesRedrawLine();
        return;
    }
    if (held & 2) {
        if ((int16_t)((uint16_t)(rd16(v_camY) - 1) - rd16(TM_CAM_MIN)) < 0) {
            wr16(TM_STEP_Y, 0);
            return;
        }
        wr16(TM_STEP_Y, 0xFFFF);
        TimesRedrawLine();
        return;
    }
    if (rd16(TM_STEP_X)) {
        wr16(v_camX, (uint16_t)(rd16(v_camX) + rd16(TM_STEP_X)));
        if (!(rd16(v_camX) & 0xF)) {
            uint16_t cx = rd16(v_camX);
            if (cx == 0 || cx == 0x30 || cx == 0x60 || cx == 0xA0 || cx == 0xD0) {
                if (!held && rd16(TM_MOVED)) {
                    wr16(TM_MOVED, 0);
                    QueueSoundUnless2(0xDB);
                }
                wr16(TM_STEP_X, 0);
            }
        }
    }
    if ((int16_t)rd16(v_camX) >= 0xD0) {
        wr16(v_camX, 0xD0);
        wr16(TM_STEP_X, 0);
    }
    if ((int16_t)rd16(v_camX) <= 0) {
        wr16(v_camX, 0);
        wr16(TM_STEP_X, 0);
    }
    if (rd16(TM_STEP_Y)) {
        TimesRedrawLine();
        if (!(rd16(v_camY) & 0xF)) wr16(TM_STEP_Y, 0);
    }
    if ((int16_t)rd16(v_camY) >= 0x90) {
        wr16(v_camY, 0x90);
        wr16(TM_STEP_Y, 0);
    }
    if ((int16_t)(rd16(v_camY) - rd16(TM_CAM_MIN)) <= 0) {
        wr16(v_camY, rd16(TM_CAM_MIN));
        wr16(TM_STEP_Y, 0);
    }
}

/* $020016. State $A, the pads twice a frame (TimesPadStep), the highlight blinking. */
void TimesInput(void)
{
    TimesPadStep();
    TimesPadStep();
    TimesHighlight();
}

/* $01FC0E. The state TM_STATE names (the offsets at $1FC1A, each from its own word). */
void StageTimesState(void)
{
    switch (rd16(TM_STATE)) {
    case 0: TimesInit(); break;
    case 2: TimesDrawLines(); break;
    case 4: TimesScrollIn(); break;
    case 6: TimesDrawMore(); break;
    case 8: TimesScroll(); break;
    case 0xA: TimesInput(); break;
    default: call68k(0x01FC1A + rd16(TM_STATE) + (uint32_t)(int16_t)rom16(0x01FC1A + rd16(TM_STATE)));
    }
}

/* $01FBEC. The stages' times, the state, plane B's x the camera's, when every stage shows and
 * Start is pressed, mode 4 (never ran in the recorded runs). */
void StageTimes(void)
{
    StageTimesState();
    wr16(v_camBX, rd16(v_camX));
    if (!rd16(TM_ALL)) return;
    if (!(rd8(v_padPressed) & 0x80)) return;
    wr16(v_mode, 4);
    wr16(v_modeState, 0);
}
