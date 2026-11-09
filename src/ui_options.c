/* The options screen (modes $1C and $20), six lines (up and down move between them, the cursor
 * sliding), two-way switches, a list of 21 names, the sound test's music and effects (left and
 * right change them, A or C plays one), B or Start to leave. Alien Soldier's own code. */
#include "game.h"

#define ITEM 0x8062u                     /* word, the line, times 2 (0 to $A) */
#define MOVING 0x8060u                   /* bit 0, the cursor slides to the line */
#define FLASH 0x8064u                    /* word, the cursor's flash, down 2 a frame */
#define REPEAT 0x8068u                   /* word, frames before a held left or right repeats */
#define NAME 0x8061u                     /* byte, the list's entry (0 to $14) */
#define MUSIC 0x8066u                    /* byte, the sound test's music (0 to $98) */
#define EFFECT 0x806Cu                   /* byte, the sound test's effect (0 to $25) */
#define PRESSED 0x806Au                  /* byte, the buttons pressed this frame */
#define HELD 0x806Bu                     /* byte, the buttons held */
#define CURSOR 0xC620u                   /* the cursor's object */

/* $00A00E. QueueRowDma, the VRAM command's high word in d0. */
void QueueRowDmaTo(uint16_t count, uint16_t vram)
{
    QueueRowDma(count, vram);
}

/* $00A168. The cursor's colour ($FFE35C) by its flash, which runs down. */
void OptionsFlash(void)
{
    uint16_t f = rd16(FLASH);
    if (f) {
        f = (uint16_t)(f - 2);
        wr16(FLASH, f);
    }
    wr16((uint16_t)(v_palette + 0x5C), rom16(0x00A180 + (f & 0xE)));
}

/* a switch's line ($00A04C, $00A050), left clears, right sets bit `bit` of the byte at `flags`;
 * its two words (lists until $FFFF) lit or dimmed by it, two rows of tiles at `vram`. The rows'
 * copy takes one word more than the line has (as the 68k's). */
static void option_switch(uint32_t first, uint32_t second, uint16_t flags, int bit, uint16_t vram)
{
    if (rd8(PRESSED) & 0x04) {
        clr8(flags, bit);
        wr16(FLASH, 0xA);
    } else if (rd8(PRESSED) & 0x08) {
        set8(flags, bit);
        wr16(FLASH, 0xA);
    }
    uint16_t lit1 = 0x2000, lit2 = 0x4000;
    if (bit8(flags, bit)) {
        lit2 = 0x2000;
        lit1 = 0x4000;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | lit2;
    uint16_t at = rd16(v_dmaQueue + 2), n = 0, w;
    while ((w = bus_rd16(first)) != 0xFFFF) {
        first += 2;
        wr16(at, (uint16_t)(w + lit1));
        at += 2;
        n++;
    }
    while ((w = bus_rd16(second)) != 0xFFFF) {
        second += 2;
        wr16(at, (uint16_t)(w + lit2));
        at += 2;
        n++;
    }
    uint16_t top = rd16(v_dmaQueue + 2), count = n;
    do {
        wr16(at, (uint16_t)(rd16(top) + 1));
        at += 2;
        top += 2;
    } while (count-- != 0);
    QueueRowDmaTo(n, vram);
    vram = (uint16_t)(vram + 0x80);
    QueueRowDmaTo(n, vram);
}

/* $0098E0. Line 0, bit 1 of $FFFF0F. */
void OptionsLine0(void)
{
    option_switch(0x00A232, 0x00A248, 0xFF0F, 1, 0x429E);
}

/* $009DA0. Line 2, bit 1 of $FFFF39 (the sounds QueueSoundUnless1 leaves out). */
void OptionsLine2(void)
{
    option_switch(0x00A220, 0x00A22A, 0xFF39, 1, 0x44B6);
}

/* $009DB8. Line 3, bit 2 of $FFFF39 (QueueSoundUnless2's). */
void OptionsLine3(void)
{
    option_switch(0x00A220, 0x00A22A, 0xFF39, 2, 0x45B6);
}

/* $0098F8. Line 1, an entry of the list at $998C ($20 bytes, a sound, 15 tiles), A or C (press)
 * plays its sound, left and right change it. */
void OptionsLine1(uint8_t press)
{
    uint32_t entry = 0x00998C + (uint16_t)(rd8(NAME) << 5);
    if (press) {
        wr16(REPEAT, 0x20);
        QueueSound(bus_rd8(entry));
        return;
    }
    uint16_t at = rd16(v_dmaQueue + 2);
    uint32_t tiles = entry + 2;
    for (int i = 0; i < 15; i++, at += 2) wr16(at, bus_rd16(tiles + 2 * (uint32_t)i));
    for (int i = 0; i < 15; i++, at += 2) wr16(at, (uint16_t)(bus_rd16(tiles + 2 * (uint32_t)i) + 1));
    uint8_t n = rd8(NAME);
    if (rd8(PRESSED) & 0x04) {
        wr16(FLASH, 0xA);
        n = n ? (uint8_t)(n - 1) : 0x14;
    } else if (rd8(PRESSED) & 0x08) {
        wr16(FLASH, 0xA);
        n = n == 0x14 ? 0 : (uint8_t)(n + 1);
    }
    wr8(NAME, n);
    QueueRowDmaTo(15, 0x4726);
    QueueRowDmaTo(15, 0x47A6);
}

/* a number's digits as tiles $A302 + 2 * digit, two rows by DMA, three (bit 8, then the low
 * byte's two) at $009F8E, two at $009FDA */
static void sound_number(uint16_t n, uint16_t vram, int three)
{
    uint16_t at = rd16(v_dmaQueue + 2);
    uint16_t hi = (uint16_t)(((uint8_t)((int8_t)n >> 4) & 0xF) * 2 + 0xA302);
    uint16_t lo = (uint16_t)((n & 0xF) * 2 + 0xA302);
    uint16_t top = (uint16_t)((((int16_t)n >> 8) & 1) * 2 + 0xA302);
    if (three) {
        wr16(at, top); wr16((uint16_t)(at + 2), hi); wr16((uint16_t)(at + 4), lo);
        wr16((uint16_t)(at + 6), (uint16_t)(top + 1)); wr16((uint16_t)(at + 8), (uint16_t)(hi + 1));
        wr16((uint16_t)(at + 10), (uint16_t)(lo + 1));
    } else {
        wr16(at, hi); wr16((uint16_t)(at + 2), lo);
        wr16((uint16_t)(at + 4), (uint16_t)(hi + 1)); wr16((uint16_t)(at + 6), (uint16_t)(lo + 1));
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(lo + 1);
    uint16_t count = three ? 3 : 2;
    QueueRowDmaTo(count, vram);
    vram = (uint16_t)(vram + 0x80);
    QueueRowDmaTo(count, vram);
}

/* $009C4C. Line 4, the music, A or C plays it (the table at $A2AA), left and right step it (a
 * held button repeats once REPEAT is out, every other frame), with a sound, its number from the
 * table at $5A43E. */
void OptionsMusic(uint8_t press)
{
    uint8_t m = rd8(MUSIC);
    if (press) {
        QueueSound(rom8(0x00A2AA + m));       /* d0.w's high byte is ITEM's, 0 */
        return;
    }
    int down = 0, up = 0;
    if (rd16(REPEAT)) {
        if (rd8(PRESSED) & 0x04) {
            wr16(FLASH, 6);
            down = 1;
        } else if (rd8(PRESSED) & 0x08) {
            wr16(FLASH, 6);
            up = 1;
        }
    } else if (!(rd8((uint16_t)(v_vblankCount + 1)) & 1)) {
        if (rd8(HELD) & 0x04) down = 1;
        else if (rd8(HELD) & 0x08) up = 1;
    }
    if (down) {
        QueueSound(4);
        m = m ? (uint8_t)(m - 1) : 0x98;
    } else if (up) {
        QueueSound(4);
        m = m == 0x98 ? 0 : (uint8_t)(m + 1);
    }
    wr8(MUSIC, m);
    sound_number(rom16(0x05A43E + (uint16_t)((m << 1) & 0x1FE)), 0x483C, 1);
}

/* $009CFC. Line 5, the effects, as the music, the table at $A284, no sound for a step. */
void OptionsEffect(uint8_t press)
{
    uint8_t e = rd8(EFFECT);
    if (press) {
        QueueSound(rom8(0x00A284 + e));
        return;
    }
    if (rd16(REPEAT)) {
        if (rd8(PRESSED) & 0x04) {
            wr16(FLASH, 6);
            goto down;
        }
        if (rd8(PRESSED) & 0x08) {
            wr16(FLASH, 6);
            goto up;
        }
        goto done;
    }
    if (rd8((uint16_t)(v_vblankCount + 1)) & 1) goto done;
    if (rd8(HELD) & 0x04) goto down;
    if (rd8(HELD) & 0x08) goto up;
    goto done;
down:
    e = e ? (uint8_t)(e - 1) : 0x25;
    goto done;
up:
    e = e == 0x25 ? 0 : (uint8_t)(e + 1);
done:
    wr8(EFFECT, e);
    sound_number(rom16(0x05A43E + (uint16_t)((e << 1) & 0x1FE)), 0x493E, 0);
}

/* ($00988E, inside OptionsInput) A sound ($AD) on left or right pressed, the repeat's frames
 * reset while neither is held, else counted down, the line's routine (the table at $98D4 by
 * ITEM) with the buttons pressed (`press`, A and C). */
static void options_line_input(uint8_t press)
{
    if (rd8(v_padPressed) & 0x0C) QueueSound(0xAD);
    if (!(rd8(v_padHeld) & 0x04) && !(rd8(v_padHeld) & 0x08)) wr16(REPEAT, 0x20);
    else if (rd16(REPEAT)) wr16(REPEAT, (uint16_t)(rd16(REPEAT) - 1));
    uint32_t to = 0x0098E0 + (uint32_t)(int32_t)(int16_t)rom16(0x0098D4 + rd16(ITEM));
    switch (to) {
    case 0x0098E0: OptionsLine0(); break;
    case 0x0098F8: OptionsLine1(press); break;
    case 0x009C4C: OptionsMusic(press); break;
    case 0x009CFC: OptionsEffect(press); break;
    case 0x009DA0: OptionsLine2(); break;
    case 0x009DB8: OptionsLine3(); break;
    default: call68k(to); break;
    }
}

/* $0097EE. The options' input, the cursor sliding to its line, or up and down, else the line's
 * routine (the table at $98D4) with A or C pressed, B a sound only. */
void OptionsInput(void)
{
    OptionsFlash();
    if (bit8(MOVING, 0)) {
        reg_d2 &= 0xFFFF0000u;
        uint16_t to = rom16(0x00A112 + rd16(ITEM));
        uint16_t d = (uint16_t)(to - rd16(CURSOR + 0x14));
        if ((int16_t)d < 0) {
            if ((int16_t)(uint16_t)(d + 2) < 0) {
                wr16(CURSOR + 0x14, (uint16_t)(rd16(CURSOR + 0x14) - 2));
                return;
            }
        } else if ((int16_t)(uint16_t)(d - 2) >= 0) {
            wr16(CURSOR + 0x14, (uint16_t)(rd16(CURSOR + 0x14) + 2));
            return;
        }
        wr16(CURSOR + 0x14, to);
        clr8(MOVING, 0);
        return;
    }
    if (rd8(v_padPressed) & 0x01) {
        QueueSound(0xDB);
        set8(MOVING, 0);
        wr16(FLASH, 0x10);
        wr16(REPEAT, 0x20);
        wr16(ITEM, (uint16_t)(rd16(ITEM) - 2));
        if ((int16_t)rd16(ITEM) < 0) wr16(ITEM, 0xA);
    }
    if (rd8(v_padPressed) & 0x02) {
        QueueSound(0xDB);
        set8(MOVING, 0);
        wr16(FLASH, 0x10);
        wr16(REPEAT, 0x20);
        wr16(ITEM, (uint16_t)(rd16(ITEM) + 2));
        if ((int16_t)(uint16_t)(rd16(ITEM) - 0xC) >= 0) wr16(ITEM, 0);
        return;
    }
    wr8(PRESSED, rd8(v_padPressed));
    wr8(HELD, rd8(v_padHeld));
    uint8_t press = rd8(v_padPressed);
    if (press & 0x10) {
        wr16(REPEAT, 0x20);
        QueueSound(4);
        return;
    }
    press &= 0x60;
    options_line_input(press);
}

/* $00A346. The cursor's object at (x, y), its script. */
void OptionsCursor(uint16_t x, uint16_t y, uint32_t script)
{
    wr16(CURSOR, 0xF8);
    wr16(CURSOR + 2, 0xCC00);
    wr16(CURSOR + 0xE, 0);
    wr16(CURSOR + 0x10, x);
    wr16(CURSOR + 0x14, y);
    wr32(CURSOR + 8, script);
}

/* $00A368. */
void OptionsNone(void)
{
}

/* $0095CA. Mode $1C, state 0 the screen's reset, its tiles, a fade from white, state 2 the
 * plane, the palette, the lines' texts, state 4 the cursor, the lines drawn, mode $20. */
void OptionsInit(void)
{
    if (!rd16(v_modeState)) {
        ScreenReset();
        RunCommands(0x00A1F8);
        ClearStageObjects();
        wr16(v_fadeMode, 4);
        wr16(v_fadeLevel, 0xFFF4);
        wr8(v_fadeComponents, 0);
        FadeStep();
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        LoadGameTiles();
        return;
    }
    if (rd16(v_modeState) == 4) {
        wr16(v_mode, 0x20);
        wr16(v_modeState, 0);
        OptionsCursor(0x118, 0xB3, 0x00A36A);
        wr8(PRESSED, 0);
        wr8(HELD, 0);
        OptionsLine0();
        OptionsLine2();
        OptionsLine3();
        OptionsLine1(0);
        OptionsMusic(0);
        OptionsEffect(0);
        return;
    }
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr16(0xA908, 0x600);
    wr16(0xA90C, 0);
    DrawScreen(0x600, 0, 0x011336);
    PaletteFromList(0x00B948);
    FadeStep();
    wr8((uint16_t)(v_vdpRegs + 0x25), 0);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    wr16(0xA904, 0);
    wr16(0xA900, 0);
    ScrollTables();
    wr16(FLASH, 0);
    wr16(ITEM, 0);
    wr8(NAME, 0);
    wr8(MUSIC, 0);
    wr8(EFFECT, 0);
    wr16(REPEAT, 0x20);
    DrawText(0x8300, 0x4122, 0x0046A3);
    DrawText(0x8300, 0x4290, 0x004734);
    DrawText(0x8300, 0x4490, 0x004749);
    DrawText(0x8300, 0x4590, 0x004754);
    DrawText(0x8300, 0x4710, 0x00475F);
    DrawText(0x8300, 0x4810, 0x004768);
    DrawText(0x8300, 0x4910, 0x004771);
    DrawText(0xA300, 0x4B14, 0x00477C);
}

/* the palette black, copy and all, and $FFFF2A set to 4 ($01CDB8) */
static void palette_black(void)
{
    for (int i = 0; i < 64; i++) wr32((uint16_t)(v_palette + 4 * i), 0);
    wr16(0xFF2A, 4);
}

/* ---- a second options screen (modes $4C and $50), never reached in the recorded runs, from
 * the listing. Its four items (EXTRA_ITEM, 0 to 6) are lines 6 to $C of the lines' table
 * (the words at $9F84), the cursor at the y of the words at $A15E. ---- */

#define EXTRA_ITEM 0x805Eu               /* word, the item, times 2 (0 to 6) */
#define EXTRA_LINES 0x009F84u            /* 4 words, the line of each item */
#define EXTRA_CURSOR_Y 0x00A15Eu         /* 5 words, the cursor's y by item */

/* $009EF6. Its input, with the cursor sliding, 2 a frame to its item's y (snapped within 2),
 * else up and down move the item (within 0 and 6, a sound when it moved) and set the line and
 * the cursor sliding, the line's routine with the buttons. */
void OptionsExtraInput(void)
{
    OptionsFlash();
    if (bit8(MOVING, 0)) {
        reg_d2 &= 0xFFFF0000u;
        uint16_t to = rom16(EXTRA_CURSOR_Y + rd16(EXTRA_ITEM));
        uint16_t d = (uint16_t)(to - rd16(CURSOR + 0x14));
        if ((int16_t)d < 0) {
            if ((int16_t)(d - 0xFFFE) < 0) {
                wr16(CURSOR + 0x14, (uint16_t)(rd16(CURSOR + 0x14) - 2));
                return;
            }
        } else if ((int16_t)(d - 2) >= 0) {
            wr16(CURSOR + 0x14, (uint16_t)(rd16(CURSOR + 0x14) + 2));
            return;
        }
        wr16(CURSOR + 0x14, to);
        clr8(MOVING, 0);
        return;
    }
    uint16_t d0 = rd16(EXTRA_ITEM);
    int sound = 0;
    if (rd8(v_padPressed) & 0x01) {
        set8(MOVING, 0);
        wr16(FLASH, 0x10);
        wr16(REPEAT, 0x20);
        d0 -= 2;
        if ((int16_t)d0 >= 0) sound = 1;
        else d0 = 0;
    }
    if (!sound && (rd8(v_padPressed) & 0x02)) {
        set8(MOVING, 0);
        wr16(FLASH, 0x10);
        wr16(REPEAT, 0x20);
        d0 += 2;
        if ((int16_t)(d0 - 6) < 0) sound = 1;
        else d0 = 6;
    }
    if (sound) QueueSound(0xDB);
    wr16(EXTRA_ITEM, d0);
    wr16(ITEM, rom16(EXTRA_LINES + d0));
    wr8(PRESSED, rd8(v_padPressed));
    wr8(HELD, rd8(v_padHeld));
    options_line_input((uint8_t)(rd8(v_padPressed) & 0x60));
}

/* $009E88. Mode $50, its frame, the fade out's end goes to mode $54 with the palette black,
 * with no fade running Start sounds $C4 and fades to white, the objects, the input, the
 * sprites, the fade, the scroll tables. */
void OptionsExtra(void)
{
    if (bit8(v_fadeComponents, 1)) {
        clr8(v_fadeComponents, 1);
        wr16(v_mode, 0x54);
        wr16(v_modeState, 0);
        palette_black();
        return;
    }
    if (rd16(v_fadeMode) == 0 && (rd8(v_padPressed) & 0x80)) {
        QueueSound(0xC4);
        wr16(v_fadeMode, 2);
        wr16(v_fadeLevel, 0);
    }
    MoveObjects();
    SpritesStart();
    DrawListStart();
    RunObjects();
    OptionsExtraInput();
    DrawListEnd();
    BuildSprites();
    FadeStep();
    ScrollTables();
}

/* $009DD0. Mode $4C, state 0 the screen's reset, its commands ($A1F8), a fade from black, the
 * display off, the game's tiles, then mode $50 with plane A's screen drawn at ($800, 0), the
 * colours at $BA4A, the display on, the camera at (0, -$10) and the scroll tables, the flash,
 * the line and the item 0, the repeat $20, the cursor at ($118, $CA) with the script $A36A,
 * the buttons cleared, then the frame. */
void OptionsExtraInit(void)
{
    if (rd16(v_modeState) == 0) {
        ScreenReset();
        RunCommands(0x00A1F8u);
        wr16(v_fadeMode, 4);
        wr16(v_fadeLevel, 0xFFF4);
        wr8(v_fadeComponents, 0);
        FadeStep();
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        LoadGameTiles();
        return;
    }
    wr16(v_mode, (uint16_t)(rd16(v_mode) + 4));
    wr16(v_modeState, 0);
    DrawScreenA(0x800, 0);
    uint32_t copy;
    LoadColours(0x00BA4Au, &copy);
    FadeStep();
    wr8(0xF7F5, 0);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    wr16(v_camY, 0xFFF0);
    wr16(v_camX, 0);
    ScrollTables();
    wr16(FLASH, 0);
    wr16(ITEM, 0);
    wr16(EXTRA_ITEM, 0);
    wr16(REPEAT, 0x20);
    OptionsCursor(0x118, 0xCA, 0x00A36Au);
    wr8(PRESSED, 0);
    wr8(HELD, 0);
    OptionsExtra();
}

/* $009774. Mode $20, the options' frame, Start fades to white and back to the title. */
void Options(void)
{
    if (bit8(v_fadeComponents, 1)) {
        clr8(v_fadeComponents, 1);
        wr16(v_mode, 0x14);
        wr16(v_modeState, 0);
        palette_black();
        return;
    }
    if (!rd16(v_fadeMode) && (rd8(v_padPressed) & 0x80)) {
        wr8(v_soundCountdown, 2);
        QueueSound(0xC4);
        wr16(v_fadeMode, 2);
        wr16(v_fadeLevel, 0);
    }
    TitleBlink();
    MoveObjects();
    SpritesStart();
    DrawListStart();
    RunObjects();
    OptionsInput();
    DrawListEnd();
    BuildSprites();
    FadeStep();
    ScrollTables();
}

/* ---- the password screen (modes $44, $48) ---- */

#define PW_DIGIT 0x8068u                 /* word, the digit chosen, times 2 (8, the end) */
#define PW_SLIDE 0x806Eu                 /* word, the cursor slides to the digit */
#define PW_KEYS 0x806Au                  /* byte, the directions held (to repeat) */
#define PW_REPEAT 0x806Cu                /* word, frames before a held direction repeats */
#define PW_DIGITS 0xFF3Au                /* the four digits (1 to 10) */
#define PW_SET 0x805Cu                   /* word, the password's set (0, 2) */
#define PW_STAGE 0x805Eu                 /* word, its stage, one more */
#define PW_LINE1 0x9900u                 /* the two lines of text (24 characters and $FF) */
#define PW_LINE2 0x9980u

/* a line of text at `line`, 24 blanks, then from *text an offset into it and the characters
 * until $FF, *text left after them */
static void password_line(uint16_t line, uint32_t *text)
{
    for (int i = 0; i < 24; i++) wr8((uint16_t)(line + i), 0);
    wr8((uint16_t)(line + 24), 0xFF);
    uint16_t at = (uint16_t)(line + bus_rd8((*text)++));
    for (;;) {
        uint8_t c = bus_rd8((*text)++);
        if (c == 0xFF) return;
        wr8(at++, c);
    }
}

/* $00A7FC. The first line of text from *text. */
void PasswordLine1(uint32_t *text)
{
    password_line(PW_LINE1, text);
}

/* $00A802. The second. */
void PasswordLine2(uint32_t *text)
{
    password_line(PW_LINE2, text);
}

/* a game from the password's stage ($01CCEC), bit 0 of $FFA209, the health, the score and the
 * game's counters reset, then the palette black */
static void password_game(void)
{
    set8(0xA209, 0);
    wr16(v_health, 0x200);
    wr16(v_healthMax, 0x200);
    wr32(v_score, 0);
    wr16(0x822A, 0);
    wr16(0xA228, 3);
    wr16(0xFF40, 0);
    wr16(0xFF42, 0);
    wr16(0xFF44, 0);
    wr16(0xFF3E, 0);
    wr16(0x8090, 0);
    wr8(0xFF31, 0);
    ClearStageTimes();
    palette_black();
}

/* a digit kept within 1 and 10 (0 reads as 1) */
static uint8_t password_digit(uint8_t d)
{
    if (!d) d = 1;
    if (!((uint8_t)(d - 0xA) & 0x80)) d = 10;
    return d;
}

/* $00A550. The password's input, left and right choose a digit (the cursor sliding to it) or
 * the end, up and down (held, repeating) change the digit, at the end A, B or C enters it
 * a password of the table at $A82A starts that stage, another is refused. */
void PasswordInput(void)
{
    if (rd16(PW_SLIDE)) {
        reg_d2 &= 0xFFFF0000u;
        uint16_t to = rom16(0x00A70C + rd16(PW_DIGIT));
        uint16_t d = (uint16_t)(to - rd16(CURSOR + 0x10));
        if ((int16_t)d < 0) {
            if ((int16_t)(uint16_t)(d + 4) < 0) {
                wr16(CURSOR + 0x10, (uint16_t)(rd16(CURSOR + 0x10) - 4));
                return;
            }
        } else if ((int16_t)(uint16_t)(d - 4) >= 0) {
            wr16(CURSOR + 0x10, (uint16_t)(rd16(CURSOR + 0x10) + 4));
            return;
        }
        wr16(CURSOR + 0x10, to);
        wr16(PW_SLIDE, 0);
        return;
    }
    uint16_t digit = rd16(PW_DIGIT), slide = 0;
    if (rd8(v_padPressed) & 0x04) {
        slide = 2;
        wr16(FLASH, 0x10);
        digit = (uint16_t)(digit - 2);
        if ((int16_t)digit >= 0) QueueSound(0xDB);
        else digit = 0;
    } else if (rd8(v_padPressed) & 0x08) {
        slide = 2;
        wr16(FLASH, 0x10);
        digit = (uint16_t)(digit + 2);
        if ((int16_t)(uint16_t)(digit - 0xA) < 0) QueueSound(0xDB);
        else digit = 8;
    }
    wr16(PW_DIGIT, digit);
    wr16(PW_SLIDE, slide);
    wr32(CURSOR + 8, 0x00A394);
    if (digit == 8) {
        wr32(CURSOR + 8, 0x00A39A);
        wr8(PW_KEYS, 0xF);
        wr16(PW_REPEAT, 0x18);
        if (rd16(PW_SLIDE)) return;
        uint32_t entered = rd32(PW_DIGITS), table = 0x00A82A, text;
        uint8_t stage = 0;
        uint16_t set;
        for (;;) {
            stage++;
            if (bus_rd16(table) == 0xFFFF) {
                text = 0x00A909;
                PasswordLine1(&text);
                PasswordLine2(&text);
                if (rd8(v_padPressed) & 0x20) QueueSound(0xBB);
                return;
            }
            set = 0;
            if (bus_rd32(table) == entered) break;
            table += 4;
            set = 2;
            if (bus_rd32(table) == entered) break;
            table += 4;
        }
        wr16(PW_SET, set);
        wr16(PW_STAGE, stage);
        text = rd16(PW_SET) ? 0x00A95A : 0x00A91C;
        PasswordLine1(&text);
        text = 0x00A932;
        PasswordLine2(&text);
        uint16_t n = rom16(0x05A43E + (uint16_t)(rd16(PW_STAGE) << 1));
        wr8(0x9907, (uint8_t)((n + 1) & 0xF));
        wr8(0x9906, (uint8_t)((((int8_t)(uint8_t)n >> 4) + 1) & 0xF));
        if (!(rd8(v_padPressed) & 0x20)) return;
        wr16(v_stage, (uint16_t)((rd16(PW_STAGE) - 1) << 1));
        wr16(0xFF0E, rd16(PW_SET));
        QueueSound(0xAD);
        wr16(v_mode, 0x70);
        wr16(v_modeState, 0);
        password_game();
        return;
    }
    uint32_t text = 0x00A8F6;
    PasswordLine1(&text);
    PasswordLine2(&text);
    uint8_t keys = rd8(v_padHeld) & 0xF;
    if (keys != rd8(PW_KEYS)) {
        wr8(PW_KEYS, keys);
        wr16(PW_REPEAT, 0x18);
    } else {
        wr16(PW_REPEAT, (uint16_t)(rd16(PW_REPEAT) - 1));
    }
    int32_t step = 0;
    uint16_t buttons = v_padPressed;
    if ((int16_t)rd16(PW_REPEAT) < 0) {
        wr16(PW_REPEAT, 0xFFFF);
        buttons = v_padHeld;
        if (!(rd8((uint16_t)(v_vblankCount + 1)) & 1)) goto change;
    }
    if (rd8(buttons) & 0x01) {
        step = -1;
        if (buttons == v_padPressed) wr16(FLASH, 0xA);
    } else if (rd8(buttons) & 0x02) {
        step = 1;
        if (buttons == v_padPressed) wr16(FLASH, 0xA);
    }
change:;
    uint16_t at = (uint16_t)(PW_DIGITS + (rd16(PW_DIGIT) >> 1));
    wr8(at, (uint8_t)(rd8(at) + step));
    uint8_t d0 = password_digit(rd8(PW_DIGITS)), d1 = password_digit(rd8(PW_DIGITS + 1));
    uint8_t d2 = password_digit(rd8(PW_DIGITS + 2)), d3 = password_digit(rd8(PW_DIGITS + 3));
    wr8(PW_DIGITS, d0);
    wr8(PW_DIGITS + 1, d1);
    wr8(PW_DIGITS + 2, d2);
    wr8(PW_DIGITS + 3, d3);
    static const uint8_t tail[6] = { 0x2E, 0x00, 0x1D, 0x0F, 0x1E, 0xFF };
    uint16_t line = 0x9800;
    uint8_t digits[4] = { d0, d1, d2, d3 };
    for (int i = 0; i < 4; i++) {
        wr8(line++, digits[i]);
        wr8(line++, 0);
    }
    for (int i = 0; i < 6; i++) wr8(line++, tail[i]);
    DrawText(0xA300, 0x451C, 0xFFFF9800);
}

/* $00A3A0. Mode $44, state 0 the screen's reset, its tiles, a fade from white, then the planes,
 * the palette (five colours of line 1 from $A4AC, into the copy after LoadColours' too), the
 * cursor, the end's text, mode $48. */
void PasswordInit(void)
{
    if (!rd16(v_modeState)) {
        ScreenReset();
        RunCommands(0x00A1F8);
        ClearStageObjects();
        wr16(v_fadeMode, 4);
        wr16(v_fadeLevel, 0xFFF4);
        wr16(v_fadeComponents, 0xE000);
        FadeStep();
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        LoadGameTiles();
        return;
    }
    wr16(v_mode, 0x48);
    wr16(v_modeState, 0);
    DrawScreenA(0x400, 0);
    wr16(0xA908, 0x600);
    wr16(0xA90C, 0);
    DrawScreen(0x600, 0, 0x011336);
    uint32_t copy;
    LoadColours(0x00BA4A, &copy);
    for (int i = 0; i < 5; i++) {
        uint16_t c = rom16(0x00A4AC + 2 * (uint32_t)i);
        wr16((uint16_t)(v_palette + 0x22 + 2 * i), c);
        bus_wr16(copy, c);
        copy += 2;
    }
    FadeStep();
    wr8((uint16_t)(v_vdpRegs + 0x25), 0);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    wr16(0xA904, 0);
    wr16(0xA900, 0);
    ScrollTables();
    OptionsCursor(0xF4, 0xDA, 0x00A394);
    wr16(FLASH, 0);
    wr16(PW_DIGIT, 0);
    wr8(PW_KEYS, 0xF);
    wr16(PW_REPEAT, 0x18);
    wr16(PW_SLIDE, 0);
    DrawText(0xA300, 0x4A14, 0x00477C);
}

/* $00A4B6. Mode $48, the password screen's frame, Start fades to white and back to the title. */
void Password(void)
{
    if (bit8(v_fadeComponents, 1)) {
        clr8(v_fadeComponents, 1);
        wr16(v_mode, 0x14);
        wr16(v_modeState, 0);
        palette_black();
        return;
    }
    if (!rd16(v_fadeMode) && (rd8(v_padPressed) & 0x80)) {
        wr16(v_fadeMode, 2);
        wr16(v_fadeLevel, 0);
        wr16(v_fadeComponents, 0xE000);
    }
    OptionsFlash();
    TitleBlink();
    MoveObjects();
    SpritesStart();
    DrawListStart();
    PasswordInput();
    DrawText(0x8300, 0x4714, 0xFFFF9900);
    DrawText(0x8300, 0x4814, 0xFFFF9980);
    RunObjects();
    DrawListEnd();
    BuildSprites();
    FadeStep();
    ScrollTables();
}
