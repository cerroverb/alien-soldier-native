/* Text drawn by DMA, strings and numbers as rows of tile numbers built in the DMA buffer
 * (v_dmaQueue + 2, its free end) and queued for the vertical blank, each character two tiles
 * high (the tile under a character's is the next one). */
#include "game.h"

#define DMA_BUF (v_dmaQueue + 2)         /* word, the DMA buffer's free end */

/* a DMA into the queue, `count` words from the buffer's free end (which moves past them) to
 * VRAM, the command `vram` << 16 | `low` */
static void queue_row(uint16_t count, uint16_t vram, uint16_t low)
{
    uint16_t q = rd16(v_dmaQueue);
    uint8_t hi = rd8(DMA_BUF), lo = rd8((uint16_t)(DMA_BUF + 1));
    uint8_t src_mid = (uint8_t)((int8_t)hi >> 1);               /* asr.b, roxr.b, the address / 2 */
    uint8_t src_lo = (uint8_t)((hi & 1) << 7 | lo >> 1);
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | src_lo;
    q -= 2; wr16(q, low);
    q -= 2; wr16(q, vram);
    q -= 1; wr8(q, src_lo);
    q -= 1; wr8(q, 0x95);
    q -= 1; wr8(q, src_mid);
    q -= 1; wr8(q, 0x96);
    q -= 4; wr32(q, 0x8F02977F);
    q -= 4; wr32(q, 0x94009300);
    wr8((uint16_t)(q + 3), (uint8_t)count);
    wr16(v_dmaQueue, q);
    wr16(DMA_BUF, (uint16_t)(rd16(DMA_BUF) + (uint16_t)(count << 1)));
}

/* $004594. A row of `count` tiles from the buffer to VRAM (the command's high word `vram`). */
void QueueRowDma(uint16_t count, uint16_t vram)
{
    queue_row(count, vram, 0x0083);
}

/* $0075C4. The same with the command's low word $82. */
void QueueRowDma82(uint16_t count, uint16_t vram)
{
    queue_row(count, vram, 0x0082);
}

/* the top row's tiles (a string's, from the buffer's free end, `n` words) and the bottom row's
 * after them, each the tile below */
static void bottom_row(uint16_t n)
{
    uint16_t top = rd16(DMA_BUF), bottom = (uint16_t)(top + n * 2);
    uint16_t count = (uint16_t)(n - 1);
    do {
        wr16(bottom, (uint16_t)(rd16(top) + 1));
        top += 2;
        bottom += 2;
    } while (count-- != 0);
}

/* a string's characters (until $FF) as tiles, tile + character * 2, in the buffer, how many */
static uint16_t text_row(uint16_t tile, uint32_t text)
{
    uint16_t at = rd16(DMA_BUF), n = 0;
    for (;;) {
        uint8_t c = bus_rd8(text++);
        if (c == 0xFF) {
            reg_d2 = 0xFF;                       /* moveq #0, move.b, the end mark */
            break;
        }
        wr16(at, (uint16_t)(c * 2 + tile));
        at += 2;
        n++;
    }
    return n;
}

/* $0045D2. A string (until $FF) in two rows of tiles, the second at vram + $80. */
void DrawTextTall(uint16_t tile, uint16_t vram, uint32_t text)
{
    uint16_t n = text_row(tile, text);
    bottom_row(n);
    QueueRowDma(n, vram);
    vram = (uint16_t)(vram + 0x80);
    QueueRowDma(n, vram);
}

/* $004614. DrawTextTall, the second row wrapping back $1000 when it is past $5000 (bit 13 of
 * the command aside). */
uint16_t DrawText(uint16_t tile, uint16_t vram, uint32_t text)
{
    /* charged by instruction (the 68000's times), 62 a character, 30 a tile below */
    uint16_t n = text_row(tile, text);
    bottom_row(n);
    cpu_charge_insn(12 + 4 + 62u * n + 4 + 26 + 4 + 4 + 12 + 30u * n + 4 + 4 + 18);
    QueueRowDma(n, vram);
    vram = (uint16_t)(vram + 0x80);
    int wrap = (int16_t)(uint16_t)((vram & 0xDFFF) - 0x5000) >= 0;
    if (wrap) vram = (uint16_t)(vram - 0x1000);
    cpu_charge_insn(8 + 4 + 8 + 8 + (wrap ? 8 + 8 : 10) + 4 + 10);
    QueueRowDma(n, vram);
    return (uint16_t)(n * 2);                      /* (d3 as QueueRowDma leaves it, the length doubled) */
}

/* $004386. The last `digits` digits of a BCD number (1 to 8, another count, all 8), its leading
 * zeros left out (each moves the text on a character), in two rows of tiles, digit * 2 + tile. */
void DrawNumber(uint32_t bcd, uint16_t tile, uint16_t vram, uint16_t digits)
{
    uint16_t at = rd16(DMA_BUF), shown = 0, first = 0;
    wr32(0x8040, bcd);
    if (digits >= 1 && digits <= 7) first = (uint16_t)(8 - digits);
    for (uint16_t i = first; i < 8; i++) {
        uint8_t b = rd8((uint16_t)(0x8040 + i / 2));
        uint16_t d = (i & 1) ? (b & 0xF) : (uint16_t)((int8_t)b >> 4) & 0xF;
        if (i < 7 && d == 0 && !shown) {
            digits--;
            vram = (uint16_t)(vram + 2);
            continue;
        }
        if (i < 7) shown = 1;
        wr16(at, (uint16_t)(d * 2 + tile));
        at += 2;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0xFFFF;     /* the bottom row's dbf counter */
    bottom_row(digits);
    QueueRowDma(digits, vram);
    vram = (uint16_t)(vram + 0x80);
    QueueRowDma(digits, vram);
}

/* $00758C. DrawTextTall, the DMAs' command low word $82. */
void DrawTextTall82(uint16_t tile, uint16_t vram, uint32_t text)
{
    uint16_t n = text_row(tile, text);
    bottom_row(n);
    QueueRowDma82(n, vram);
    vram = (uint16_t)(vram + 0x80);
    QueueRowDma82(n, vram);
}

/* $00755A. A DMA of $40 words from `src` (ROM) to VRAM into the queue (the command's high word
 * `vram`, its low word $82). */
void QueueDmaFrom(uint32_t src, uint16_t vram)
{
    /* by instruction (movea.w abs.w 12, the moves to -(a1) 8/12/20, lsr.l #1 10 and #8 24, move.w
     * a1,abs.w 12, rts 16), the median was 214 */
    cpu_charge_insn(12 + 12 + 8 + 10 + 8 + 12 + 24 + 8 + 12 + 24 + 8 + 12 + 12 + 20 + 12 + 16);
    uint16_t q = rd16(v_dmaQueue);
    src >>= 1;
    q -= 2; wr16(q, 0x0082);
    q -= 2; wr16(q, vram);
    q -= 1; wr8(q, (uint8_t)src);
    q -= 1; wr8(q, 0x95);
    src >>= 8;
    q -= 1; wr8(q, (uint8_t)src);
    q -= 1; wr8(q, 0x96);
    src >>= 8;
    q -= 1; wr8(q, (uint8_t)src);
    q -= 1; wr8(q, 0x97);
    q -= 2; wr16(q, 0x8F02);
    q -= 4; wr32(q, 0x94009340);
    wr16(v_dmaQueue, q);
}
