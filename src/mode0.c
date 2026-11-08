/* Mode 0, after the reset, a Japanese NTSC console goes on to the logos (mode 4), an overseas
 * or PAL one draws a screen of text (the game is for Japanese consoles) and stays on it. */
#include "game.h"

#define REGION_PALETTE 0x00BA4Au
#define REGION_TEXT1 0x000582u
#define REGION_TEXT2 0x00059Eu
#define REGION_TEXT3 0x0005AEu
#define REGION_TEXT4 0x0005B2u
#define REGION_TEXT5 0x0005D2u

/* $0004BA */
void Mode0(void)
{
    if (rd16(v_modeState)) return;
    uint8_t version = io_read8(IO_VERSION);
    if (!(version & 0x80) || (version & 0x40)) {
        wr16(v_mode, 4);
        wr16(v_modeState, 0);
        return;
    }
    wr16(v_fadeColor, 0);
    ScreenResetBoot();
    QueueSound(4);
    clr8(v_vdpRegs + 3, 6);
    wr8(v_displayOn, 0);
    LoadGameTiles();
    uint32_t copy;
    LoadColours(REGION_PALETTE, &copy);
    DrawText(0x8300, 0x438C, REGION_TEXT1);
    DrawText(0x8300, 0x4518, REGION_TEXT2);
    DrawText(0x8300, 0x46A4, REGION_TEXT3);
    DrawText(0x8300, 0x4808, REGION_TEXT4);
    DrawText(0x8300, 0x49A0, REGION_TEXT5);
    set8(v_vdpRegs + 3, 6);
    wr8(v_displayOn, 0x80);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 4));
}
