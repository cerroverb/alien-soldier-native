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
    /* charged by instruction, 164 outside the loops (movea.w # 8, clr.w 4, move.w abs.l 16,
     * asr.w #1 8, add.w abs.l 16, move.w #,(a1) 12, jmp abs.l 12) and 12 for the last dbf of the
     * two size loops and the column loop, the size loops 18 a pass, a column 38 (move.w abs.l 16,
     * move.w 4, addi.w 8, dbf 10) and 4 for its rows' last dbf, a row 54 (move.w d0/d4/d1,(a1)+ 8,
     * move.w #,(a1)+ 12, addi.w 8, dbf 10). The fit was 728 */
    {
        uint32_t cols = (uint32_t)rd16(GRID_COLUMNS) + 1, rows = (uint32_t)rd16(GRID_ROWS) + 1;
        cpu_charge_insn(176 + 18 * cols + 18 * rows + cols * (42 + 54 * rows));
    }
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
    cpu_charge_insn(156);   /* by instruction, the rts in (lea abs.l 12, lea (d8,pc,Xn) 12, move.l abs.l 20) */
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
    /* charged by instruction (move.w abs.w 12, and.w abs.l 16, move.w abs.l 16, subq.w #,abs.l
     * 20, bsr.w 18, after MaskBit eori.w # 8, the mask's word 20, lea and move.w # 20, the 16
     * words 292, the queue's entry and the rts 140), the fit was 108 on entry, 480 on leaving, also on the frames it does nothing */
    if (rd16(v_vblankCount) & rd16(MASK_FRAMES)) { cpu_charge_insn(12 + 16 + 10 + 16); return; }
    uint16_t i = rd16(MASK_STEP);
    if ((int16_t)i < 0) { cpu_charge_insn(12 + 16 + 12 + 16 + 10 + 16); return; }
    cpu_charge_insn(12 + 16 + 12 + 16 + 12 + 20 + 18);
    wr16(MASK_STEP, (uint16_t)(i - 1));
    uint32_t word, command;
    uint16_t bit = (uint16_t)~MaskBit(i, &word, &command);
    cpu_charge_insn(8 + 472);
    reg_d2 = bit;
    uint16_t w = bus_rd16(word) | bit;
    bus_wr16(word, w);
    mask_dma(w, command);
}

/* $007924. A bit of the mask cleared (MASK_STEP up one, to $40), on the frames MASK_FRAMES lets. */
void MaskShow(void)
{
    /* charged by instruction (as MaskHide, with cmpi.w #,d0 and beq.w, after MaskBit the mask's
     * word 20, lea and move.w # 20, the 16 words 292, the queue's entry and the rts 140), the fit was 116 on entry, 480 on
     * leaving, also on the frames it does nothing */
    if (rd16(v_vblankCount) & rd16(MASK_FRAMES)) { cpu_charge_insn(12 + 16 + 10 + 16); return; }
    uint16_t i = rd16(MASK_STEP);
    if (i == 0x40) { cpu_charge_insn(12 + 16 + 12 + 16 + 8 + 10 + 16); return; }
    cpu_charge_insn(12 + 16 + 12 + 16 + 8 + 12 + 20 + 18);
    wr16(MASK_STEP, (uint16_t)(i + 1));
    uint32_t word, command;
    uint16_t bit = MaskBit(i, &word, &command);
    cpu_charge_insn(472);
    uint16_t w = bus_rd16(word) & bit;
    bus_wr16(word, w);
    mask_dma(w, command);
}

/* $0081B4. The object's script, entry i of the table at $8630 (6 bytes each). */
void SetObjectScript(uint16_t obj, uint16_t i)
{
    wr32((uint16_t)(obj + 8), (uint16_t)(i + (uint16_t)(i << 1)) + 0x008630u);
}

/* ---- two objects of the screens, never run in the recorded runs, from the listing ---- */

/* $009274. Type $30C, the count at +$40 down, at 0 its speeds cleared, the picture $E953C, a
 * spark $88 of itself with sound $BB, else deleted once its y is under $60. */
void TimedBurst(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x40), (uint16_t)(rd16((uint16_t)(obj + 0x40)) - 1));
    if (rd16((uint16_t)(obj + 0x40)) == 0) {
        wr32((uint16_t)(obj + 0x18), 0);
        wr32((uint16_t)(obj + 0x1C), 0);
        wr32((uint16_t)(obj + 8), 0x0E953Cu);
        Spark88Self(obj);
        QueueSoundUnless2(0xBB);
        return;
    }
    if (rd16((uint16_t)(obj + 0x14)) >= 0x60) return;
    wr16((uint16_t)(obj + 2), 0x1000);
}

/* $0092C2. Type $310's state 0, once its y reaches $F0, $60 frames, its speeds kept at +$40
 * and +$44 and cleared, state 2 (state 6 for the object in slot $C6E0). */
void PausingFall0(uint16_t obj)
{
    if (rd16((uint16_t)(obj + 0x14)) < 0xF0) return;
    wr16((uint16_t)(obj + 0x48), 0x60);
    wr32((uint16_t)(obj + 0x40), rd32((uint16_t)(obj + 0x1C)));
    wr32((uint16_t)(obj + 0x44), rd32((uint16_t)(obj + 0x18)));
    wr32((uint16_t)(obj + 0x1C), 0);
    wr32((uint16_t)(obj + 0x18), 0);
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    if (obj != 0xC6E0) return;
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 4));
}

/* $0092F8. State 2, the frames down, at 0 the speeds back. */
void PausingFall2(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if (rd16((uint16_t)(obj + 0x48))) return;
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x40)));
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x44)));
}

/* $00930E. State 4, deleted once its y reaches $190. */
void PausingFall4(uint16_t obj)
{
    if (rd16((uint16_t)(obj + 0x14)) < 0x190) return;
    wr16((uint16_t)(obj + 2), 0x1000);
}

/* $0092AE. Type $310, its state (the offsets at $92BA, each from its own word, state 6 does
 * nothing). */
void PausingFall(uint16_t obj)
{
    uint16_t state = rd16((uint16_t)(obj + 4));
    switch (state) {
    case 0: PausingFall0(obj); break;
    case 2: PausingFall2(obj); break;
    case 4: PausingFall4(obj); break;
    case 6: break;
    default: call_object(0x0092BAu + state + (uint32_t)(int16_t)rom16(0x0092BAu + state), obj);
    }
}
