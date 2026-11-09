/* Clearing, work RAM's areas and VRAM's (the planes, the scroll tables, the sprite table, the
 * tiles), and the screen resets a mode starts with. The 68k clears RAM 16 bytes at a time and
 * VRAM a word at a time through the data port, interrupts masked. The scheme of gunstars'
 * src/clear.c, with Alien Soldier's areas. */
#include "game.h"

#define VDP_INIT 0x002E4Eu               /* the reset's register set */
#define VDP_INIT_SCREEN 0x002E66u        /* a mode's (the window's registers 17 and 18 set) */

static void clear_ram(uint16_t from, uint32_t bytes)
{
    for (uint32_t i = 0; i < bytes; i++) wr8((uint16_t)(from + i), 0);
}

/* `words` words of VRAM from the address the command names */
static void clear_vram(uint32_t command, uint32_t words)
{
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    vdp_ctrl16(0x8F02);
    vdp_ctrl(command);
    for (uint32_t i = 0; i < words; i++) { cpu_charge_mclk(128); cpu_vdp_wait(1); vdp_data(0); }   /* a word, 128 master clocks (move.l to the port, dbf, the port's waits, the oracle's 3,147,144 for $6000 words with the display off), and the VDP's slots when the display runs */
    cpu_set_sr(sr);
}

/* the 24 VDP registers' shadow from a table (written out by the next vertical blank) */
static void vdp_shadow(uint32_t table)
{
    uint16_t reg = 0x8000;
    for (int i = 0; i < 24; i++) {
        reg = (uint16_t)((reg & 0xFF00) | rom8(table + (uint32_t)i));
        wr16((uint16_t)(v_vdpRegs + 2 * i), reg);
        reg += 0x100;
    }
}

/* $002D40. A screen's start from the reset's registers, VRAM and RAM cleared, $FFA200 too. */
void ScreenResetBoot(void)
{
    wr16(v_slowdown, 0);
    VdpShadowRegsBoot();
    ClearVideo();
    ClearObjects();
    ClearPalette();
    ClearTiles();
    FrameInit();
    ClearRamA200();
    ClearRamA000();
    ClearRam8000();
    clear_ram(0xA400, 0x400);
}

/* $002D6C. A mode's start, the registers' shadow, VRAM, the objects, the palette, the tiles,
 * the frame's state, the game's state. */
void ScreenReset(void)
{
    wr16(v_slowdown, 0);
    VdpShadowRegs();
    ClearVideo();
    ClearObjects();
    ClearPalette();
    ClearTiles();
    FrameInit();
    ClearRamA000();
    ClearRam8000();
    clear_ram(0xA400, 0x400);
}

/* $002D94. The planes and scroll tables, in VRAM and in RAM, and VSRAM, the interrupt mask
 * left at 3. */
void ClearVideo(void)
{
    ClearPlaneA();
    ClearPlaneB();
    ClearRamFF0000();
    ClearRamA900();
    ClearHScroll();
    ClearHScrollVram();
    ClearVScroll();
    cpu_set_sr(0x2700);
    vdp_ctrl(0x40000010);                                    /* VSRAM 0 */
    for (int i = 0; i < 20; i++) vdp_data32(0);
    cpu_set_sr(0x2300);
}

/* $002DB4. The objects' RAM and the sprite table, in RAM and VRAM. */
void ClearObjects(void)
{
    ClearObjectRam();
    ClearRamA800();
    ClearRamBE00();
    ClearSprites();
    ClearSpritesVram();
}

/* $002DCA */
void ClearPalette(void) { ClearPaletteRam(); }

/* $0030D4. The palette in RAM. */
void ClearPaletteRam(void) { clear_ram(v_palette, 0x100); }

/* $002DFE. The tile buffer and the tiles in VRAM. */
void ClearTiles(void)
{
    ClearTilePixelArea();
    ClearTilesVram();
}

/* $002E2A. The registers' shadow from the reset's set. */
void VdpShadowRegsBoot(void) { vdp_shadow(VDP_INIT); }

/* $002E32. The registers' shadow from a mode's set. */
void VdpShadowRegs(void) { vdp_shadow(VDP_INIT_SCREEN); }

/* $002EBC. $FF0000-$FF7FFF. */
void ClearRamFF0000(void) { clear_ram(0x0000, 0x8000); }

/* $002EF0. $FF8000-$FF9FFF. */
void ClearRam8000(void) { clear_ram(0x8000, 0x2000); }

/* $002F08. $FFA000-$FFA0FF and $FFA100-$FFA1FF. */
void ClearRamA000(void) { clear_ram(0xA000, 0x100); clear_ram(0xA100, 0x100); }

/* $002F36. $FFA200-$FFA27F. */
void ClearRamA200(void) { clear_ram(0xA200, 0x80); }

/* $002FAE. $FFA400-$FFA45F and $FFA600-$FFA65F. */
void ClearRamA400(void) { clear_ram(0xA400, 0x60); clear_ram(0xA600, 0x60); }

/* $002FDC. $FFA800-$FFA8FF. */
void ClearRamA800(void) { clear_ram(0xA800, 0x100); }

/* $002FF4. $FFA800-$FFA85F. */
void ClearRamA800Head(void) { clear_ram(0xA800, 0x60); }

/* $00300C. $FFA900-$FFA9FF. */
void ClearRamA900(void) { clear_ram(0xA900, 0x100); }

/* $00303C. $FFB400-$FFB7FF, v_tilePixels and v_jobBuffer. */
void ClearTilePixelArea(void) { clear_ram(v_tilePixels, 0x400); }

/* $00306C. $FFBE00-$FFBFBF. */
void ClearRamBE00(void) { clear_ram(0xBE00, 0x1C0); }

/* $003084. $FFA400 and $FFA600's heads, $FFA800's, and $FFBFC0-$FFDC9F. */
void ClearObjectRam(void)
{
    ClearRamA400();
    ClearRamA800Head();
    clear_ram(0xBFC0, 0x1CE0);
}

/* $0030BC. The sprite table in RAM. */
void ClearSprites(void) { clear_ram(v_sprites, 0x270); }

/* $0030EC. The horizontal scroll table in RAM. */
void ClearHScroll(void) { clear_ram(0xE400, 0x800); }

/* $003104. The vertical scroll table in RAM. */
void ClearVScroll(void) { clear_ram(0xEC00, 0xA0); }

/* $00317C. VRAM $0000-$BFFF, the tiles. */
void ClearTilesVram(void) { clear_vram(0x40000000, 0x6000); }

/* $00320C. VRAM $C000-$CFFF, plane A. */
void ClearPlaneA(void) { clear_vram(0x40000003, 0x800); }

/* $00326C. VRAM $E000-$EFFF, plane B. */
void ClearPlaneB(void) { clear_vram(0x60000003, 0x800); }

/* $00329C. VRAM $F000-$F3FF, the horizontal scroll table. */
void ClearHScrollVram(void) { clear_vram(0x70000003, 0x200); }

/* $0032CC. VRAM $F400-$F67F, the sprite table. */
void ClearSpritesVram(void) { clear_vram(0x74000003, 0x140); }
