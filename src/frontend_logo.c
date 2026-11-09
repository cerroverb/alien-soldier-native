/* The logos after the reset (modes 4 and 8), the SEGA logo and the next one, each shown a bit at a
 * time through the mask, held, hidden again, Start skips to the opening. The states of mode 8
 * (the words at $1CF72) and of each logo (words at $1D14C and $1D28C, each from its own
 * address). Alien Soldier's own code. */
#include "game.h"

#define LOGO_STATE 0x00ECu               /* word, the logo's state, an index times 2 */
#define LOGO_TIMER 0x8100u               /* word, frames to hold the logo */
#define LOGO_OBJECT 0xC620u              /* the object that draws the logo's sprites */
#define MODE8_STATES 0x01CF72u           /* the states' routines, words, from $01CF82 */
#define GRID_X 0x00D4u                   /* ui_screens.c's grid and mask */
#define GRID_Y 0x00D6u
#define GRID_COLUMNS 0x00D8u
#define GRID_ROWS 0x00DAu
#define GRID_TILE 0x00DCu
#define MASK_VRAM 0x00C0u
#define MASK_STEP 0x00C6u
#define MASK_FRAMES 0x00C8u

/* $01CE7E. Mode 4, state 0 the screen's reset, its tiles, the display off, then plane B's tiles,
 * the palette, the display on, mode 8. */
void LogosInit(void)
{
    if (!rd16(v_modeState)) {
        ScreenReset();
        RunCommands(0x01CEFC);
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        wr8((uint16_t)(v_vdpRegs + 0x25), 0);
        wr16(LOGO_STATE, 0);
        wr16(0x0178, 0);
        return;
    }
    wr16(v_mode, 8);
    wr16(v_modeState, 0);
    wr16(LOGO_TIMER, 0xF0);
    DrawScreenB(0, 0);
    DrawScreenA(0, 0);
    PaletteFromList(0x00B988);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
}

/* $01CF16. Mode 8, Start (from state 4, when no job list runs) leaves for the opening's end,
 * else the objects, the state's routine, the sprites, the fade. */
void Logos(void)
{
    /* charged by instruction (the 68000's times), each call's jsr where it runs (the median, 266,
     * was charged at the return, after the frame's work, the tile job started 1,000 master
     * clocks early) */
    uint32_t c = 12;
    if ((int16_t)rd16(v_jobKind) >= 0) {
        c += 8 + 16;
        if (rd16(v_modeState) >= 4) {
            c += 8 + 20;
            if (rd8(v_padPressed) & 0x80) {
                c += 10 + 16;
                if (rd16(v_modeState) == 6) {
                    c += 8 + 20;
                    if (rd16(LOGO_STATE) == 0xC) { cpu_charge_insn(c + 10 + 16); return; }
                    c += 8;
                } else c += 10;
                cpu_charge_insn(c + 16 + 12);
                wr16(v_mode, 0x28);
                IntroEnd();
                return;
            }
            c += 12;
        } else c += 10;
    } else c += 10;
    cpu_charge_insn(c + 20);
    MoveObjects();
    cpu_charge_insn(20);
    SpritesStart();
    cpu_charge_insn(20);
    DrawListStart();
    cpu_charge_insn(20);
    RunObjects();
    cpu_charge_insn(18);
    LogosState();
    cpu_charge_insn(20);
    DrawListEnd();
    cpu_charge_insn(20);
    BuildSprites();
    cpu_charge_insn(20);
    FadeStep();
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    cpu_charge_insn(16 + 16);
}

/* $01CF62. Mode 8's state routine. */
void LogosState(void)
{
    cpu_charge_insn(12 + 14 + 16 + 8);                    /* (the 68000's times, the median was 52) */
    call68k(0x01CF82 + (uint32_t)(int16_t)rom16(MODE8_STATES + rd16(v_modeState)));
}

/* $01D120. Colours 1-15 of line 3 to line 0, of line 7 to line 4 (the palette's second half). */
void CopyPaletteLines(void)
{
    cpu_charge_insn(4 * 8 + 8 + 15 * (12 + 12 + 10) - 10 + 14 + 16);   /* (the 68000's times, no record timed it) */
    for (uint16_t i = 0; i < 0x1E; i += 2) {
        wr16((uint16_t)(v_palette + 0x02 + i), rd16((uint16_t)(v_palette + 0x62 + i)));
        wr16((uint16_t)(v_palette + 0x82 + i), rd16((uint16_t)(v_palette + 0xE2 + i)));
    }
}

/* the logo's sprites, LOGO_OBJECT's type, attributes, script and place */
static void LogoObject(uint16_t tile, uint32_t script, uint16_t y)
{
    wr16(LOGO_OBJECT, 0x10);
    wr16(LOGO_OBJECT + 2, 0xC000);
    wr16(LOGO_OBJECT + 0xE, tile);
    wr8(LOGO_OBJECT + 0x20, 0);
    wr32(LOGO_OBJECT + 8, script);
    wr16(LOGO_OBJECT + 0x10, 0x120);
    wr16(LOGO_OBJECT + 0x14, y);
}

/* the grid of sprites over the logo, and the mask all set */
static void LogoGrid(uint16_t columns, uint16_t rows)
{
    wr16(GRID_TILE, 0x400);
    wr16(GRID_X, 0xE8);
    wr16(GRID_Y, 0x120);
    wr16(GRID_COLUMNS, columns);
    wr16(GRID_ROWS, rows);
    wr32(MASK_VRAM, 0x40000002);
    wr16(0x00C4, 0xF);
    wr16(MASK_FRAMES, 0);
    wr16(MASK_STEP, 0);
    MaskFill();
    DrawSpriteGrid();
}

/* $01CF82. Mode 8 state 0, the SEGA logo, the display off, the planes' tiles and maps, the
 * palette, the grid and the mask, a sound, a fade from white, colours of line 6 from $0E8000, a
 * DMA of tiles from $0E8080 into the queue, the interrupts on, the logo's sprites, the display
 * on. */
void SegaLogo(void)
{
    /* charged by instruction (the 68000's times, each call's jsr where it runs), no record timed
     * this routine (it runs once, inside the frame-60 vertical blank that lasts to frame 90), so
     * it charged nothing, its $800-long loop over RAM (102,404 cycles) included */
    cpu_charge_insn(20 + 16 + 20);
    clr8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0);
    LoadGameTiles();
    uint32_t copy;
    cpu_charge_insn(12 + 20);
    LoadColours(0x00BA4A, &copy);
    cpu_charge_insn(12 + 20);
    RunCommands(0x00A1B6);
    cpu_charge_insn(12 + 8 + 8 + 8 + 20);
    OffsetTiles(0x2020, 0x8000, 0xFF00, 0xBF);
    cpu_charge_insn(18);
    CopyPaletteLines();
    cpu_charge_insn(12 + 8 + 0x800 * (12 + 16 + 12 + 10) - 10 + 14);
    for (uint16_t a = 0x4000; a < 0x6000; a += 4) wr32(a, rd32(a) | 0xE000E000);
    wr16(0xA908, 0x600);
    wr16(0xA90C, 0);
    cpu_charge_insn(12 + 8 + 8 + 12 + 12 + 20);
    DrawScreen(0x600, 0, 0x011336);
    for (uint16_t a = 0; a < 0x40; a += 4) wr32(a, 0xFFFFFFFF);
    cpu_charge_insn(12 + 4 + 8 + 16 * (12 + 10) - 10 + 14 + 5 * 20 + 28 + 2 * 20 + 20 + 20 + 20);   /* (and DrawSpriteGrid's jsr) */
    LogoGrid(0, 2);
    wr16(LOGO_STATE, 0);
    wr16(0x0178, 0);
    cpu_charge_insn(20 + 20 + 8 + 20);
    QueueSound(0x87);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    wr16(v_fadeMode, 4);
    wr16(v_fadeLevel, 0xFFF4);
    wr16(v_fadeComponents, 0xE000);
    cpu_charge_insn(16 + 3 * 16 + 20);
    FadeStep();
    cpu_charge_insn(12 + 8 + 4 + 8 * (20 + 10) - 10 + 14 + 12 + 2 * 12 + 12 + 10 + 16 + 3 * 16 + 3 * 12 + 12 + 20 + 12 + 16);
    for (uint16_t i = 0; i < 0x20; i += 4) wr32((uint16_t)(v_palette + 0xC0 + i), rom32(0x0E8000 + i));
    uint16_t q = rd16(v_dmaQueue);
    uint32_t src = 0x0E8080 >> 1;
    q -= 2; wr16(q, 0x82);
    q -= 2; wr16(q, 0x6000);
    wr32(0x8040, src);
    q -= 1; wr8(q, rd8(0x8043));
    q -= 1; wr8(q, 0x95);
    q -= 1; wr8(q, rd8(0x8042));
    q -= 1; wr8(q, 0x96);
    q -= 1; wr8(q, rd8(0x8041));
    q -= 1; wr8(q, 0x97);
    q -= 2; wr16(q, 0x8F02);
    q -= 4; wr32(q, 0x94039300);
    wr16(v_dmaQueue, q);
    cpu_set_sr(0x2300);
    LogoObject(0xC200, 0x0E98B0, 0xE8);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    cpu_charge_insn(8 + 12 + 16 + 16 + 16 + 24 + 16 + 16 + 20 + 16 + 16);
}

/* the logo shown a bit more, at the whole of it, held LOGO_TIMER frames */
static void LogoShow(void)
{
    DrawSpriteGrid();
    MaskShow();
    if (rd16(MASK_STEP) != 0x40) return;
    wr16(LOGO_TIMER, 0x40);
    wr16(LOGO_STATE, (uint16_t)(rd16(LOGO_STATE) + 2));
}

/* the logo held until LOGO_TIMER runs out */
static void LogoHold(void)
{
    wr16(LOGO_TIMER, (uint16_t)(rd16(LOGO_TIMER) - 1));
    if (rd16(LOGO_TIMER)) return;
    wr16(LOGO_STATE, (uint16_t)(rd16(LOGO_STATE) + 2));
}

/* $01D13E. Mode 8 state 2, the SEGA logo's state routine. */
void SegaLogoState(void)
{
    uint32_t at = 0x01D14C + rd16(LOGO_STATE);
    call68k(at + (uint32_t)(int16_t)rom16(at));
}

/* $01D152. The SEGA logo shown a bit at a time. */
void SegaLogoIn(void)
{
    LogoShow();
}

/* $01D178. The SEGA logo held. */
void SegaLogoHold(void)
{
    LogoHold();
}

/* $01D188. The SEGA logo hidden a bit at a time, then $80 frames, the next state. */
void SegaLogoOut(void)
{
    DrawSpriteGrid();
    MaskHide();
    if ((int16_t)rd16(MASK_STEP) >= 0) return;
    wr16(LOGO_TIMER, 0x80);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $01D1AA. Mode 8 state 4, the second logo, its colours (line 2), its tiles (a job), its
 * sprites, the grid and the mask. */
void SecondLogo(void)
{
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    for (uint16_t i = 0; i < 0x20; i += 4) wr32((uint16_t)(v_palette + 0x40 + i), rom32(0x01D25E + i));
    uint32_t list = 0x01D254;
    NextJob(&list);
    LogoObject(0xC200, 0x0E98C2, 0xE4);
    LogoGrid(2, 1);
    wr16(LOGO_STATE, 0);
}

/* $01D27E. Mode 8 state 6, the second logo's state routine. */
void SecondLogoState(void)
{
    uint32_t at = 0x01D28C + rd16(LOGO_STATE);
    call68k(at + (uint32_t)(int16_t)rom16(at));
}

/* $01D29A. The second logo shown a bit at a time (and later the third). */
void SecondLogoIn(void)
{
    LogoShow();
}

/* $01D2C0. The second logo held. */
void SecondLogoHold(void)
{
    LogoHold();
}

/* $01D2D0. The second logo hidden a bit at a time, then the third, its sprites, the grid and
 * the mask. */
void SecondLogoOut(void)
{
    DrawSpriteGrid();
    MaskHide();
    if ((int16_t)rd16(MASK_STEP) >= 0) return;
    LogoObject(0xA000, 0x01D5E0, 0xE8);
    LogoGrid(1, 5);
    wr16(LOGO_STATE, (uint16_t)(rd16(LOGO_STATE) + 2));
}

/* $01D36E. The third logo held. */
void ThirdLogoHold(void)
{
    LogoHold();
}

/* $01D37E. The third logo hidden a bit at a time, then its sprites gone, the last state. */
void ThirdLogoOut(void)
{
    DrawSpriteGrid();
    MaskHide();
    if ((int16_t)rd16(MASK_STEP) >= 0) return;
    wr16(LOGO_OBJECT + 2, 0);
    wr16(v_modeState, 6);
    wr16(LOGO_STATE, 0xC);
}

/* $01D3C8. The logos' end, the objects cleared, the opening (mode $24). */
void LogosEnd(void)
{
    ClearStageObjects();
    wr16(v_mode, 0x24);
    wr16(v_modeState, 0);
}
