/* The reset's set-up routines, the VDP's registers, the I/O chip, the frame's state. The same
 * code as Gunstar Heroes' (gunstars' src/boot.c) at other addresses. */
#include "game.h"

#define VDP_INIT 0x002E4Eu       /* the game's 24 VDP registers */

/* $002E08. The VDP's 24 registers, and their shadow v_vdpRegs. */
void VdpInitRegs(void)
{
    uint16_t reg = 0x8000;
    for (int i = 0; i < 24; i++) {
        reg = (uint16_t)((reg & 0xFF00) | rom8(VDP_INIT + (uint32_t)i));
        vdp_ctrl16(reg);
        wr16((uint16_t)(v_vdpRegs + 2 * i), reg);
        reg += 0x100;
    }
}

/* $002E7E. The I/O chip, the serial ports off, the pads' TH lines outputs (and high). */
void IoInit(void)
{
    io_write8(0xA10013, 0);
    io_write8(0xA10019, 0);
    io_write8(0xA1001F, 0);
    io_write8(PAD1_CTRL, 0x40);
    io_write8(PAD2_CTRL, 0x40);
    io_write8(0xA1000D, 0);
    io_write8(PAD1_DATA, 0x40);
    wr32(0xFF00, 0);
}

/* $002DD0. The frame's state, the DMA area, the sprite and scroll areas cleared, the pads
 * reset, the DMA queue empty, the scroll tables' addresses. */
void FrameInit(void)
{
    ClearDmaArea();
    ClearRamF000();
    ClearRamB800();
    ResetPads();
    wr16(v_dmaQueue, 0xF400);
    wr16(v_dmaQueue + 2, 0xF400);
    wr32(v_hscrollSrc, 0xFFFFE400);
    wr32(v_vscrollSrc, 0xFFFFEC00);
}

static void clear(uint16_t from, uint16_t bytes)
{
    for (uint16_t i = 0; i < bytes; i++) wr8((uint16_t)(from + i), 0);
}

/* $003134. $FFF700-$FFF7CF. */
void ClearDmaArea(void) { clear(v_dmaCommand, 13 * 16); }

/* $00311C. $FFF000-$FFF6FF. */
void ClearRamF000(void) { clear(0xF000, 0x70 * 16); }

/* $003054. $FFB800-$FFB8BF. */
void ClearRamB800(void) { clear(0xB800, 12 * 16); }
