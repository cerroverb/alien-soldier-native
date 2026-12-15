/* The scroll buffers' layouts, run by the vertical blank each frame, v_scrollLayout picks which
 * work RAM tables are copied to the ones the H-interrupt effects and the DMAs read ($FF9E00,
 * $FF9C00, $FFE400...), as they are or each word repeated. Alien Soldier's own code. */
#include "game.h"

#define LAYOUTS 0x029E3Eu                /* the layouts' routines, words, from $029E58 */
#define LAYOUT_BASE 0x029E58u

/* $029F36. Copies `blocks` + 1 blocks of 64 bytes from `from` to `to`. */
void CopyBlocks(uint16_t from, uint16_t to, uint16_t blocks)
{
    /* by instruction, a pass 16 move.l (a2)+,(a3)+ 20 each and dbf 10, the last dbf 14 and rts
     * 16 */
    do {
        cpu_charge_insn(16 * 20 + 10 + (blocks ? 0 : 4 + 16));
        for (int i = 0; i < 16; i++) {
            wr32(to, rd32(from));
            from += 4;
            to += 4;
        }
    } while (blocks-- != 0);
}

/* (in $029E82) `blocks` + 1 times, four words from `from`, each written four times into a block
 * of 64 bytes at `to` (one in every other word). */
static void SpreadWords4(uint16_t from, uint16_t to, uint16_t blocks)
{
    /* by instruction, a block 238 (four move.w (a2)+,d0 8, the writes (a3) 8 or d16(a3) 12),
     * lea 8, dbf 10), the last dbf 14 and rts 16 */
    do {
        cpu_charge_insn(238 + (blocks ? 0 : 4 + 16));
        for (int k = 0; k < 4; k++) {
            uint16_t w = rd16(from);
            from += 2;
            for (int j = 0; j < 4; j++) wr16((uint16_t)(to + 16 * k + 4 * j), w);
        }
        to += 0x40;
    } while (blocks-- != 0);
}

/* (in $029E66) `blocks` + 1 times, eight words from `from`, each written twice into a block of
 * 64 bytes at `to` (one in every other word). */
static void SpreadWords2(uint16_t from, uint16_t to, uint16_t blocks)
{
    /* by instruction, a block 270 (move.w (a2),(a3) 12, 15 moves to d16(a3) 16, lea 8, dbf 10),
     * the last dbf 14 and rts 16 */
    do {
        cpu_charge_insn(270 + (blocks ? 0 : 4 + 16));
        for (int k = 0; k < 8; k++) {
            uint16_t w = rd16(from);
            from += 2;
            wr16((uint16_t)(to + 8 * k), w);
            wr16((uint16_t)(to + 8 * k + 4), w);
        }
        to += 0x40;
    } while (blocks-- != 0);
}

/* $029E2E. The layout v_scrollLayout names (an index times 2). */
void ScrollLayout(void)
{
    cpu_charge_insn(12 + 14 + 16 + 8);   /* by instruction (move.w abs.w, movea.w (d8,pc,Xn), adda.l #, jmp (a0)), the median was 50 */
    call68k(LAYOUT_BASE + (uint32_t)(int16_t)rom16(LAYOUTS + rd16(v_scrollLayout)));
}

/* $029E58. Layout 2, $FF9F80, 64 bytes, to $FF9FC0. */
void ScrollLayout2(void)
{
    CopyBlocks(0x9F80, 0x9FC0, 0);
}

/* $029E66. Layout 4, $FF9500 to $FF9E00 (256 bytes), 112 words from $FF9600 each twice into
 * $FFE40A. */
void ScrollLayout4(void)
{
    cpu_charge_insn(8 + 8 + 4 + 18);                      /* movea.w #, movea.w #, moveq, bsr.w (the fit was 3926, all but 38 after the call) */
    CopyBlocks(0x9500, 0x9E00, 3);
    cpu_charge_insn(8 + 8 + 4 + 10);                      /* movea.w #, movea.w #, moveq, bra.w */
    SpreadWords2(0x9600, 0xE40A, 13);
}

/* $029E82. Layout $14, $FF9500 to $FF9E00 (128 bytes), 56 words from $FF9600 each four times
 * into $FFE412. */
void ScrollLayout14(void)
{
    cpu_charge_insn(8 + 8 + 4 + 18);                      /* (as ScrollLayout4, the fit was 3472) */
    CopyBlocks(0x9500, 0x9E00, 1);
    cpu_charge_insn(8 + 8 + 4 + 10);
    SpreadWords4(0x9600, 0xE412, 13);
}

/* $029E9E. Layout $10, $FF9C00 to $FF9E00, 512 bytes. */
void ScrollLayout10(void)
{
    CopyBlocks(0x9C00, 0x9E00, 7);
}

/* $029EAC. Layout 6, $FF9C00 to $FF9E00, 256 bytes. */
void ScrollLayout6(void)
{
    CopyBlocks(0x9C00, 0x9E00, 3);
}

/* $029EBA. Layout 8, $FF9C00 to $FF9E00, 128 bytes. */
void ScrollLayout8(void)
{
    CopyBlocks(0x9C00, 0x9E00, 1);
}

/* $029EC8. Layout $A, the word at $FF9E02 to $FF9E00. */
void ScrollLayoutA(void)
{
    wr16(0x9E00, rd16(0x9E02));
}

/* $029ED0. Layout $C, $FF9500 to $FF9E00, 64 bytes. */
void ScrollLayoutC(void)
{
    CopyBlocks(0x9500, 0x9E00, 0);
}

/* $029EDE. Layout $E, $FF9520 to $FF9E1E, 192 bytes. */
void ScrollLayoutE(void)
{
    CopyBlocks(0x9520, 0x9E1E, 2);
}

/* $029F08. Layout $16, $FF9A00 to $FF9C00 (256 bytes), 112 words from $FF9800 each twice into
 * $FFE400. */
void ScrollLayout16(void)
{
    cpu_charge_insn(8 + 8 + 4 + 18);                      /* (as ScrollLayout4, the fit was 3926) */
    CopyBlocks(0x9A00, 0x9C00, 3);
    cpu_charge_insn(8 + 8 + 4 + 10);
    SpreadWords2(0x9800, 0xE400, 13);
}

/* $029F24. Layout $18, $FF9E00 to $FF9E40, 32 bytes. */
void ScrollLayout18(void)
{
    for (uint16_t i = 0; i < 0x20; i += 4) wr32((uint16_t)(0x9E40 + i), rd32((uint16_t)(0x9E00 + i)));
}

/* $026B8C. The stage's raster effect of the state at $FF807A (the words at $26B9C, from
 * $26BA6, state 0 is none). */
void RasterEffect(void)
{
    cpu_charge_insn(12 + 14 + 16 + 8);   /* by instruction, as ScrollLayout, the median was 52 */
    call68k(0x026BA6 + (uint32_t)(int16_t)rom16(0x026B9C + rd16(0x807A)));
}

/* $029F5A. Layout 0, nothing (CopyBlocks' rts). */
void ScrollLayoutNone(void)
{
}

/* $026BBA. The raster effect's state 0, nothing. */
void RasterNone(void)
{
}
