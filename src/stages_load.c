/* Stage loading, the game's tiles sent straight to VRAM, the start of a transition. */
#include "game.h"

#define REG(n) (v_vdpRegs + 2 * (n))
#define GAME_TILES 0x0ED7A4          /* the game's tiles in the cartridge */

/* a DMA of the game's tiles (`length_regs`) to the VRAM command `hi`, `lo`, written below the
 * queue's cursor (which stays) and sent from there at once, the interrupts masked and the Z80
 * off the bus */
static void game_tiles_dma(uint16_t lo, uint16_t hi, uint32_t length_regs)
{
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, lo);
    q -= 2; wr16(q, hi);
    uint32_t src = GAME_TILES >> 1;
    wr32(v_scratch, src);
    uint8_t mid = rd8(v_scratch + 2), top = rd8(v_scratch + 1) & 0x7F;
    q -= 2; wr16(q, (uint16_t)(0x9500 | (uint8_t)src));
    q -= 2; wr16(q, (uint16_t)(0x9600 | mid));
    q -= 2; wr16(q, (uint16_t)(0x9700 | top));
    q -= 2; wr16(q, 0x8F02);
    q -= 4; wr32(q, length_regs);
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    while (z80_busreq_bset()) {}
    vdp_ctrl16(rd16(REG(1)) | 0x10);
    vdp_ctrl(rd32(q));
    vdp_ctrl(rd32((uint16_t)(q + 4)));
    vdp_ctrl(rd32((uint16_t)(q + 8)));
    vdp_ctrl16(rd16((uint16_t)(q + 12)));
    vdp_ctrl16(rd16((uint16_t)(q + 14)));
    vdp_ctrl16(rd16(REG(1)) & (uint16_t)~0x10);
    while (!z80_busreq_bclr()) {}
    cpu_set_sr(sr);
}

/* $01127E. The game's tiles to VRAM $6000 ($4000 bytes). */
void LoadGameTiles(void) { game_tiles_dma(0x81, 0x6000, 0x94209000u); }

/* $011292. The game's first $A00 bytes of tiles to VRAM $D400. */
void LoadGameTilesD400(void) { game_tiles_dma(0x83, 0x5400, 0x94059300u); }

/* $0116AC. A transition begins, the $60 bytes at `at` cleared, their first word from the data
 * (a1), then the data's job list started (unless 0) and its palette faded to (v_scratch, unless
 * 0), the fade asked for (v_fadeRequest 6), the stage timer stopped. */
void BeginTransitionAt(uint16_t at, uint32_t data)
{
    for (int k = 0; k < 0x60; k += 4) wr32((uint16_t)(at + k), 0);
    wr16(at, bus_rd16(data));
    uint32_t jobs = bus_rd32(data + 2);
    wr32(v_scratch, bus_rd32(data + 6));
    wr8(v_fadeRequest, 6);
    set8(v_stageFlags, 7);
    wr16(0x8114, 0);
    set8(v_timerStop, 0);
    if (jobs) NextJob(&jobs);
    if (rd32(v_scratch)) {
        sub_0B9EA(rd32(v_scratch));
        sub_03C08();
    }
}

/* $0116A8. The same for the record at $FFC620. */
void BeginTransition(uint32_t data) { BeginTransitionAt(0xC620, data); }
