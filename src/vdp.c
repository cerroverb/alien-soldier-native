/* The VDP side of the vertical blank, the registers from their shadow (v_vdpRegs) and the DMAs
 * (the sprite table, the palette, the DMAs queued during the frame, the scroll tables, and the
 * blocks the game leaves at fixed places). Treasure's engine, as in Gunstar Heroes (gunstars'
 * src/vdp.c). */
#include "game.h"

#define REG(n) (v_vdpRegs + 2 * (n))
#define DMA_ENABLE 0x10                  /* register 1 */
#define HINT_ENABLE 0x10                 /* register 0 */
#define QUEUE_END 0xF400                 /* the DMA queue grows down from here */
#define PALETTE_COLOURS 64

/* $000EDC. Register 0, its H-interrupt bit cleared while the display is off. */
void VdpWriteReg0(void)
{
    /* charged by instruction (the 68000's times), the median was 66, the display off 82 */
    uint16_t r0 = rd16(REG(0));
    if (!rd8(v_displayOn)) { r0 &= (uint16_t)~HINT_ENABLE; cpu_charge_insn(12 + 12 + 12 + 14 + 16 + 16); }
    else cpu_charge_insn(12 + 12 + 10 + 16 + 16);
    vdp_ctrl16(r0);
}

/* $000E9C. The registers the frame may change, 1-5, 7, 10-13, 15-18. */
void VdpWriteRegs(void)
{
    static const uint8_t regs[] = { 1, 2, 3, 4, 5, 7, 10, 11, 12, 13, 15, 16, 17, 18 };
    for (unsigned i = 0; i < sizeof regs; i++) vdp_ctrl16(rd16(REG(regs[i])));
}

/* A DMA from the 68k's bus, auto-increment 2, the length in words (registers 19 and 20 in one
 * write), the source (21-23), then the command, which the game writes from v_dmaCommand as two
 * words. */
static void dma(uint32_t src, uint16_t words, uint32_t command)
{
    src = (src & 0xFFFFFF) >> 1;
    vdp_ctrl16(0x8F02);
    vdp_ctrl(0x93000000u | (uint32_t)(words & 0xFF) << 16 | 0x9400u | words >> 8);
    vdp_ctrl16((uint16_t)(0x9500 | (src & 0xFF)));
    vdp_ctrl16((uint16_t)(0x9600 | (src >> 8 & 0xFF)));
    vdp_ctrl16((uint16_t)(0x9700 | (src >> 16 & 0x7F)));
    wr32(v_dmaCommand, command);
    vdp_ctrl16(rd16(v_dmaCommand));
    vdp_ctrl16(rd16(v_dmaCommand + 2));
}

/* a DMA kept as 16 bytes in RAM (the queue's form), five writes to the control port */
static void dma_record(uint16_t at)
{
    vdp_ctrl(rd32(at));
    vdp_ctrl(rd32((uint16_t)(at + 4)));
    vdp_ctrl(rd32((uint16_t)(at + 8)));
    vdp_ctrl16(rd16((uint16_t)(at + 12)));
    vdp_ctrl16(rd16((uint16_t)(at + 14)));
}

/* $000D12. The vertical blank's DMAs, with interrupts masked, the sprite table to VRAM $F400,
 * the palette to CRAM (or, with the display off, CRAM filled with v_fadeColor), the queued DMAs,
 * the horizontal scroll table to VRAM $F000 (a line per line in line scroll mode, register 11
 * bit 1) and the vertical one to VSRAM (20 columns in column mode, bit 2), the DMAs left at
 * $FF84A0, $FF8560 and $FF8500 (when their first word is set), and at $FF8478 once when
 * $FFA21E is 1. */
void VBlankDma(void)
{
    /* charged by instruction (the 68000's times, move.l (a3)+,(a0) 20, move.w (a3)+,(a0) 12, the
     * status register moves 14 and 16, bset and bclr of a low bit on a data register 10 and 12 as
     * BlastEm times them), paid before each write to the VDP as the cartridge runs,
     * the DMAs themselves are the VDP's (hal dma_command). The fit was 1,214 cycles beside the
     * DMAs */
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    cpu_charge_insn(14 + 16 + 12 + 12 + 10 + 8);          /* move.w sr, move.w #,sr, lea, move.w, bset #4,d0, move.w */
    vdp_ctrl16(rd16(REG(1)) | DMA_ENABLE);
    cpu_charge_insn(12 + 20 + 36 + 24 + 32);              /* the DMA's registers and command */
    dma(RAM_BASE | v_sprites, 0x140, 0x74000083);                /* VRAM $F400 */
    uint32_t c = 12;                                      /* tst.b */
    if (!rd8(v_displayOn)) {
        cpu_charge_insn(c + 12 + 12);                     /* bne.w, move.w #$8F02 */
        vdp_ctrl16(0x8F02);
        cpu_charge_insn(20);
        vdp_ctrl(0xC0000000);                                    /* CRAM 0 */
        uint32_t fill = rd16(v_fadeColor) * 0x10001u;
        cpu_charge_insn(12 + 12 + 4 + 4 + 4 + 8);         /* lea, move.w, move.w, swap, move.w, move.w #31 */
        for (int i = 0; i < PALETTE_COLOURS / 2; i++) {
            cpu_charge_insn(12);
            vdp_data32(fill);
            cpu_charge_insn(i < PALETTE_COLOURS / 2 - 1 ? 10 : 14);
        }
        c = 10;                                           /* bra.w */
    } else {
        cpu_charge_insn(c + 10 + 12 + 20 + 36 + 24 + 32);
        dma(RAM_BASE | v_palette, PALETTE_COLOURS, 0xC0000080);  /* CRAM 0 */
        c = 0;
    }
    c += 8 + 12 + 6;                                      /* lea, movea.w, cmpa.w */
    uint16_t q = rd16(v_dmaQueue);
    if (q != QUEUE_END) {
        c += 12;
        for (; q != QUEUE_END; q += 16) {
            cpu_charge_insn(c + 60 + 24);
            dma_record(q);
            c = 6 + ((uint16_t)(q + 16) != QUEUE_END ? 10 : 8);
        }
        c += 12 + 12;
        wr16(v_dmaQueue, q);
        wr16(v_dmaQueue + 2, q);
    } else c += 10;
    cpu_charge_insn(c + 12 + 16 + (rd8(REG(11) + 1) & 2 ? 10 + 20 : 8 + 20 + 10) + 36 + 24 + 32);
    dma(0xFFE400, rd8(REG(11) + 1) & 2 ? 0x1C0 : 2, 0x70000083);   /* VRAM $F000 */
    cpu_charge_insn(12 + 16 + (rd8(REG(11) + 1) & 4 ? 10 + 20 : 8 + 20 + 10) + 36 + 24 + 32);
    dma(0xFFEC00, rd8(REG(11) + 1) & 4 ? 0x28 : 2, 0x40000090);    /* VSRAM */
    static const uint16_t fixed[] = { 0x84A0, 0x8560, 0x8500 };
    c = 0;
    for (unsigned i = 0; i < 3; i++) {
        c += 8 + 8;
        if (rd16(fixed[i])) { cpu_charge_insn(c + 8 + 60 + 24); dma_record(fixed[i]); c = 0; } else c += 10;
    }
    c += 12;
    if (rd16(0xA21E) == 1) {
        cpu_charge_insn(c + 8 + 16 + 8 + 16 + 8 + 60 + 24);
        wr16(0xA21E, 0);
        dma_record(0x8478);
        c = 0;
    } else c += rd16(0xA21E) ? 8 + 16 + 10 : 10;
    cpu_charge_insn(c + 12 + 12 + 8);                     /* move.w, bclr #4,d0, move.w d0,(a0) */
    vdp_ctrl16(rd16(REG(1)) & (uint16_t)~DMA_ENABLE);
    cpu_set_sr(sr);
    wr8(v_jobBufferFull, 0);
    cpu_charge_insn(16 + 16 + 16);                        /* move.w (a7)+,sr, clr.b, rts */
}

/* A DMA into the queue, as VBlankDma writes it out, the length registers (a long), register
 * 15, the source registers 23, 22, 21, the command. */
void QueueDma(uint32_t command, uint32_t src, uint32_t length_regs)
{
    uint16_t q = rd16(v_dmaQueue);
    src = (src & 0xFFFFFF) >> 1;
    q -= 4; wr32(q, command);
    q -= 2; wr16(q, (uint16_t)(0x9500 | (src & 0xFF)));
    q -= 2; wr16(q, (uint16_t)(0x9600 | (src >> 8 & 0xFF)));
    q -= 2; wr16(q, (uint16_t)(0x9700 | (src >> 16 & 0xFF)));
    q -= 2; wr16(q, 0x8F02);
    q -= 4; wr32(q, length_regs);
    wr16(v_dmaQueue, q);
}
