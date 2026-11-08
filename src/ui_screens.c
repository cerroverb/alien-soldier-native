/* Pieces of the screens between the stages, a grid of sprites, a plane's tiles hidden and shown
 * a bit at a time, an object's script from a table. Alien Soldier's own code. */
#include "game.h"

#define GRID_X 0x00D4u                   /* word, the grid's centre */
#define GRID_Y 0x00D6u
#define GRID_COLUMNS 0x00D8u             /* word, its columns less one */
#define GRID_ROWS 0x00DAu                /* word, its rows less one */
#define GRID_TILE 0x00DCu                /* word, the sprites' tile word */
#define MASK_VRAM 0x00C0u                /* long, the masked tiles' VRAM command */
#define MASK_STEP 0x00C6u                /* word, the bits shown (0 to $40) */
#define MASK_FRAMES 0x00C8u              /* word, a step on the frames v_vblankCount & it is 0 */

/* $00769A. A grid of 32x32 sprites (columns and rows from GRID_*) centred on GRID_X, GRID_Y,
 * as a ready list at $FFA100, drawn. */
void DrawSpriteGrid(void)
{
    uint16_t x0 = 0, y0 = 0, n;
    n = rd16(GRID_COLUMNS);
    do x0 = (uint16_t)(x0 - 0x20); while (n-- != 0);
    x0 = (uint16_t)(((int16_t)x0 >> 1) + rd16(GRID_X));
    n = rd16(GRID_ROWS);
    do y0 = (uint16_t)(y0 - 0x20); while (n-- != 0);
    y0 = (uint16_t)(((int16_t)y0 >> 1) + rd16(GRID_Y));
    uint16_t tile = rd16(GRID_TILE), at = 0xA100, x = x0, columns = rd16(GRID_COLUMNS);
    do {
        uint16_t rows = rd16(GRID_ROWS), y = y0;
        do {
            wr16(at, x);
            wr16((uint16_t)(at + 2), 0x0F00);
            wr16((uint16_t)(at + 4), tile);
            wr16((uint16_t)(at + 6), y);
            at += 8;
            y = (uint16_t)(y + 0x20);
        } while (rows-- != 0);
        x = (uint16_t)(x + 0x20);
    } while (columns-- != 0);
    wr16(at, 0xFFFF);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0xFFFF;     /* the rows' dbf counter */
    DrawSpriteList(0xFFFFA100);
}

/* $0077BA. The mask all set ($FF0000, 32 bytes), and $100 words of $FFFF to VRAM at MASK_VRAM.
 * The $8F02 meant for register 15 goes to the data port (the 68k's a0 is the data port). */
void MaskFill(void)
{
    for (int i = 0; i < 8; i++) wr32((uint16_t)(4 * i), 0xFFFFFFFF);
    cpu_set_sr(0x2700);
    vdp_data(0x8F02);
    vdp_ctrl(rd32(MASK_VRAM));
    for (int i = 0; i < 0x100; i++) vdp_data(0xFFFF);
    cpu_set_sr(0x2300);
}

/* $007988. Step i of the mask (the table at $79BA), its bit's word (the table at $79FA), the mask
 * word it is in, the VRAM command of that word's tile. */
uint16_t MaskBit(uint16_t i, uint32_t *word, uint32_t *command)
{
    uint8_t b = rom8(0x0079BA + (uint32_t)(int32_t)(int16_t)i);
    uint16_t bit = rom16(0x0079FA + (uint8_t)((b & 3) << 1));
    uint32_t off = (uint8_t)((b & 0x3C) >> 1);
    *word = 0xFFFF0000u + off;
    *command = rd32(MASK_VRAM) + (off << 16);
    reg_d2 = bit;
    return bit;
}

/* the mask word into a tile ($FF0040, 16 words) and its DMA to VRAM into the queue */
static void mask_dma(uint16_t w, uint32_t command)
{
    for (int i = 0; i < 16; i++) wr16((uint16_t)(0x0040 + 2 * i), w);
    uint16_t q = (uint16_t)(rd16(v_dmaQueue) - 0x10);
    wr16(v_dmaQueue, q);
    wr32(q, 0x94009310);
    wr32((uint16_t)(q + 4), 0x8F20977F);
    wr32((uint16_t)(q + 8), 0x96809520);
    wr32((uint16_t)(q + 12), command | 0x80);
}

/* $0078C0. A bit of the mask set again (MASK_STEP down one), on the frames MASK_FRAMES lets. */
void MaskHide(void)
{
    if (rd16(v_vblankCount) & rd16(MASK_FRAMES)) return;
    uint16_t i = rd16(MASK_STEP);
    if ((int16_t)i < 0) return;
    wr16(MASK_STEP, (uint16_t)(i - 1));
    uint32_t word, command;
    uint16_t bit = (uint16_t)~MaskBit(i, &word, &command);
    reg_d2 = bit;
    uint16_t w = bus_rd16(word) | bit;
    bus_wr16(word, w);
    mask_dma(w, command);
}

/* $007924. A bit of the mask cleared (MASK_STEP up one, to $40), on the frames MASK_FRAMES lets. */
void MaskShow(void)
{
    if (rd16(v_vblankCount) & rd16(MASK_FRAMES)) return;
    uint16_t i = rd16(MASK_STEP);
    if (i == 0x40) return;
    wr16(MASK_STEP, (uint16_t)(i + 1));
    uint32_t word, command;
    uint16_t bit = MaskBit(i, &word, &command);
    uint16_t w = bus_rd16(word) & bit;
    bus_wr16(word, w);
    mask_dma(w, command);
}

/* $0081B4. The object's script, entry i of the table at $8630 (6 bytes each). */
void SetObjectScript(uint16_t obj, uint16_t i)
{
    wr32((uint16_t)(obj + 8), (uint16_t)(i + (uint16_t)(i << 1)) + 0x008630u);
}
