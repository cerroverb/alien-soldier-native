/* The title screen (modes $14 and $18), the picture, its three choices (left and right move
 * between them, Start takes one), a demo after a while. Alien Soldier's own code. */
#include "game.h"

#define CHOICE v_paletteLevel            /* word, the choice, times 2 (0, 2, 4), at $FF8068 */

/* $009322. Mode $14, state 0 the screen's reset, its tiles, a fade from white, then the planes'
 * tiles moved to their places, the scroll, the texts, the palette, mode $18. */
void TitleInit(void)
{
    if (!rd16(v_modeState)) {
        ScreenReset();
        ClearStageObjects();
        RunCommands(0x00A1B6);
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
    wr16(v_mode, 0x18);
    wr16(v_modeState, 0);
    RebaseTiles(0x4020, 0xC180, 38);
    OffsetTiles(0x2020, 0x6000, 0xFF00, 0xBF);
    wr16(0xA900, 0);
    wr16(0xA904, 0);
    DrawScreen(0, 0, 0x011316);
    wr16(0xA908, 0x600);
    wr16(0xA90C, 0);
    DrawScreen(0x600, 0, 0x011336);
    wr8((uint16_t)(v_vdpRegs + 0x25), 0);
    wr16(CHOICE, 2);
    QueueSound(0x91);
    ScrollTables();
    DrawText(0xA300, 0x4086, 0x0046B4);
    DrawText(0xA300, 0x4202, 0x0046D9);
    DrawText(0x8300, 0x4892, 0x004701);
    DrawText(0xA300, 0x4C0C, 0x004718);
    uint32_t copy;
    LoadColours(0x00BA4A, &copy);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    FadeStep();
}

/* $00959A. The first choice's text in the tiles `tile` (lit, $A300, else $C300). */
void TitleItem1(uint16_t tile)
{
    DrawText(tile, 0x4A9E, 0x004698);
}

/* $0095AA. The second's. */
void TitleItem2(uint16_t tile)
{
    DrawText(tile, 0x4ABA, 0x0046A3);
}

/* $0095BA. The third's. */
void TitleItem3(uint16_t tile)
{
    DrawText(tile, 0x4A86, 0x0046AB);
}

/* $00A190. Two colours of line 1 ($FFE376, $FFE37E) blinking with the frames. */
void TitleBlink(void)
{
    uint16_t i = (uint16_t)(rd16(v_vblankCount) << 1) & 2;
    wr16((uint16_t)(v_palette + 0x76), rom16(0x00A1AE + i));
    wr16((uint16_t)(v_palette + 0x7E), rom16(0x00A1AE + i + 4));
}

/* $009478. Mode $18, the title, once the fade is over, left and right move the choice, $700
 * frames start a demo, Start takes the choice (0, mode $44, 2, mode $1C, 4, mode $70, a demo
 * too), the choices drawn, the one taken lit. */
void Title(void)
{
    /* by instruction, paid before each call (tst.w abs.w 12, bne.w 10 or 12, btst #,abs.w 16,
     * cmpi.w #,abs.w 16, the writes to abs.w 12 to 24, jsr abs.l 20, bsr.w 18, rts 16) */
    uint32_t c = 12;
    if (!rd16(v_fadeLevel)) {
        c += 12 + 12 + 8;
        if (rd8(v_padPressed) & 0x0C) {
            cpu_charge_insn(c + 8 + 8 + 20);
            c = 0;
            QueueSound(0xDB);
        } else c += 10;
        c += 12 + 16;
        uint16_t choice = rd16(CHOICE);
        if (rd8(v_padPressed) & 0x04) {
            c += 8 + 4;
            choice = (uint16_t)(choice - 2);
            if ((int16_t)choice >= 0) { c += 10; goto chosen; }
            choice = 0;
            c += 8 + 4;
        } else c += 10;
        c += 16;
        if (rd8(v_padPressed) & 0x08) {
            c += 8 + 4 + 8;
            choice = (uint16_t)(choice + 2);
            if ((int16_t)(uint16_t)(choice - 6) < 0) { c += 10; goto chosen; }
            choice = 4;
            c += 8 + 4;
        } else c += 10;
    chosen:
        wr16(CHOICE, choice & 6);
        c += 8 + 12 + 16 + 16;
        if (rd16(v_gameFrames) == 0x700) {
            wr16(v_demoMode, 1);
            wr16(0xFF5C, 0);
            cpu_charge_insn(c + 8 + 16 + 16 + 16);
            return;
        }
        c += 10 + 16;
        if (rd8(v_padPressed) & 0x80) {
            wr8(v_soundCountdown, 2);
            cpu_charge_insn(c + 8 + 16 + 8 + 20);
            QueueSound(0xC4);
            wr16(v_modeState, 0);
            if (rd16(v_demoMode)) {
                wr16(v_mode, 0x70);
                cpu_charge_insn(16 + 12 + 8 + 16 + 20);
                NewGame();
                wr16(v_stage, rd16(0xFF64));
                cpu_charge_insn(20 + 16);   /* move.w abs.w,abs.w, rts */
                return;
            }
            c = 16 + 12 + 10 + 12;
            choice = rd16(CHOICE);
            if (!choice) {
                wr16(v_mode, 0x44);
                cpu_charge_insn(c + 10 + 16 + 16);
                return;
            }
            c += 8 + 8 + 4;
            if (!(uint16_t)(choice - 2)) {
                wr16(v_mode, 0x70);
                cpu_charge_insn(c + 10 + 16 + 12);
                NewGame();
                return;
            }
            wr16(v_mode, 0x1C);
            cpu_charge_insn(c + 8 + 16 + 16);
            return;
        }
        c += 10;
    } else c += 10;
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    c += 16 + 16;
    if (rd16(v_gameFrames) == 0x200) {
        cpu_charge_insn(c + 8 + 8 + 20);
        c = 0;
        QueueSound(0x10);
    } else c += 10;
    cpu_charge_insn(c + 8 + 16 + (rd16(CHOICE) == 2 ? 10 : 16) + 18);
    TitleItem1(rd16(CHOICE) == 2 ? 0xA300 : 0xC300);
    cpu_charge_insn(8 + 16 + (rd16(CHOICE) == 4 ? 10 : 16) + 18);
    TitleItem2(rd16(CHOICE) == 4 ? 0xA300 : 0xC300);
    cpu_charge_insn(8 + 12 + (rd16(CHOICE) == 0 ? 10 : 16) + 18);
    TitleItem3(rd16(CHOICE) == 0 ? 0xA300 : 0xC300);
    cpu_charge_insn(18);
    TitleBlink();
    cpu_charge_insn(4 + 20);
    FadeStep();
    cpu_charge_insn(12);
    ScrollTables();
}
