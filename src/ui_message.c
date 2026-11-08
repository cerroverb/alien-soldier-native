/* The messages shown over a stage (the state at $FF80C2, run by the table at $A9A2), words of
 * letters from the font as sprites, which appear, fly and fall, and the results' sprites. Alien
 * Soldier's own code. */
#include "game.h"

#define FONT 0x0ED7A4u                   /* the letters' pictures, 64 bytes each */
#define MSG_STATE 0x80C2u                /* word, the message's routine, an index times 2 */
#define MSG_VRAM 0x80C4u                 /* word, the next letter's VRAM command */
#define MSG_TIMER 0x80C6u                /* word */
#define MSG_SPEED 0x80C8u                /* long, the fall's speed, 16.16 */
#define MSG_POS 0x80CEu                  /* long, the text, or the fall's position, 16.16 */
#define READY 0xA100u                    /* the ready sprites (8 bytes each), DrawSpriteList's */

/* $00B40A. A row of sprites into the ready list, from the list at *list the first tile, y, x
 * (+$80 + dx), the step down, the count less one, each tile 2 on. */
void MessageRow(uint16_t dy, uint16_t dx, uint32_t *list)
{
    uint16_t tile = bus_rd16(*list), y = bus_rd16(*list + 2);
    uint16_t x = (uint16_t)(bus_rd8(*list + 4) + 0x80 + dx);
    uint16_t step = (uint16_t)(bus_rd8(*list + 5) + dy);
    uint16_t n = bus_rd16(*list + 6);
    *list += 8;
    uint16_t at = READY;
    do {
        wr16(at, x);
        wr16((uint16_t)(at + 2), 0x100);
        wr16((uint16_t)(at + 4), tile);
        wr16((uint16_t)(at + 6), y);
        at += 8;
        tile = (uint16_t)(tile + 2);
        y = (uint16_t)(y + step);
    } while (n-- != 0);
    wr16(at, 0xFFFF);
}

/* $00B3E6. MessageRow moved by MSG_SPEED's and MSG_POS's high words, drawn. */
void MessageSpritesAt(uint32_t list)
{
    MessageRow(rd16(MSG_SPEED), rd16(MSG_POS), &list);
    DrawSpriteList(0xFFFFA100);
}

/* $00B3F0. MessageRow drawn, but on the frames with bit 3 of v_gameFrames (a blink). */
void MessageSprites(uint32_t list)
{
    if (rd8((uint16_t)(v_gameFrames + 1)) & 8) return;
    MessageRow(0, 0, &list);
    DrawSpriteList(0xFFFFA100);
}

/* $00B38C. The message's next letter (MSG_POS, the text, until $FF, then the next state), its
 * picture to $FFA300 and a DMA of it to VRAM at MSG_VRAM into the queue. */
void MessageLetter(void)
{
    uint32_t text = rd32(MSG_POS);
    uint8_t c = bus_rd8(text++);
    if (c == 0xFF) {
        wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
        return;
    }
    wr32(MSG_POS, text);
    uint32_t src = FONT + (uint16_t)(c << 6);
    for (int i = 0; i < 16; i++) wr32((uint16_t)(0xA300 + 4 * i), bus_rd32(src + 4 * (uint32_t)i));
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, 0x0083);
    q -= 2; wr16(q, rd16(MSG_VRAM));
    q -= 2; wr16(q, 0x9580);
    q -= 2; wr16(q, 0x96D1);
    q -= 4; wr32(q, 0x8F02977F);
    q -= 4; wr32(q, 0x94009320);
    wr16(v_dmaQueue, q);
    wr16(MSG_VRAM, (uint16_t)(rd16(MSG_VRAM) + 0x40));
}

/* $00AAA2. A letter each frame, after the last (unless the state is then $1E) a sound and the
 * timers of the next. */
void MessageType(void)
{
    MessageLetter();
    if (rd16(MSG_STATE) == 0x1E) return;
    QueueSoundUnless2(0x16);
    wr16(MSG_TIMER, 0x60);
    wr16(MSG_POS, 0x64);
}

/* $00AAC6. The message blinking for MSG_TIMER frames. */
void MessageBlink(void)
{
    MessageSprites(0x00B43E);
    wr16(MSG_TIMER, (uint16_t)(rd16(MSG_TIMER) - 1));
    if ((int16_t)rd16(MSG_TIMER) < 0) wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
}

/* $00AADC. The message's fall starts, a sound, its speed, bit 0 of $FFA272 cleared. */
void MessageDrop(void)
{
    MessageSprites(0x00B43E);
    QueueSoundUnless2(0x17);
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    wr16(MSG_TIMER, 0x34);
    wr32(MSG_POS, 0);
    wr32(MSG_SPEED, 0x20000);
    clr8(0xA272, 0);
    sub_1CDF4();
}

/* $00AB14. The fall for MSG_TIMER frames, the position on by the speed, the speed less $2000,
 * then no message. */
void MessageFall(void)
{
    wr16(MSG_TIMER, (uint16_t)(rd16(MSG_TIMER) - 1));
    if ((int16_t)rd16(MSG_TIMER) < 0) {
        wr16(MSG_STATE, 0);
        return;
    }
    uint32_t speed = rd32(MSG_SPEED);
    wr32(MSG_POS, rd32(MSG_POS) + speed);
    speed -= 0x2000;
    wr32(MSG_SPEED, 0);
    MessageSpritesAt(0x00B446);
    wr32(MSG_SPEED, speed);
}

/* $00B326. A word of letters (until a negative byte) as the ready list's tiles, 8 bytes on from
 * $FFA104, tile $E6A0 + c (odd, less $2000, the bit cleared), the size word $100, the last
 * sprite's link $FFFF. */
void SpriteLetters(uint32_t text)
{
    uint16_t at = 0xA104;
    for (;;) {
        uint8_t c = bus_rd8(text++);
        if (c & 0x80) break;
        uint16_t tile = (uint16_t)(c + 0xE6A0);
        if (tile & 1) tile &= 0xFFFE;
        else tile = (uint16_t)(tile - 0x2000);
        wr16(at, tile);
        wr16((uint16_t)(at - 2), 0x100);
        at += 8;
    }
    wr16((uint16_t)(at - 4), 0xFFFF);
}

/* $00B268. The results' rays, five pairs of sprites at the angle $FF80C6 (the sine table at
 * $1B514), out to $FF80CE times 1 to 5, about ($FF80CC, $120), then five sprites from y $FF80C4
 * down by $C at x $FF80D4. *a0 and *a1 are left at $FFA178 and $FFA17E. */
void ResultRays(uint32_t *a0, uint32_t *a1)
{
    uint16_t angle = rd16(0x80C6), r = rd16(0x80CE), dist = r, cx = rd16(0x80CC);
    uint16_t p0 = 0xA120, p1 = 0xA126, p2 = 0xA128, p3 = 0xA12E;
    for (int i = 0; i < 5; i++) {
        int16_t s = (int16_t)rom16(0x01B514 - 0x80 + (uint32_t)(int32_t)(int16_t)angle);
        int16_t c = (int16_t)rom16(0x01B514 + (uint32_t)(int32_t)(int16_t)angle);
        uint16_t x = (uint16_t)(((uint32_t)((int32_t)s * (int16_t)dist) << 2) >> 16);
        uint16_t y = (uint16_t)(((uint32_t)((int32_t)c * (int16_t)dist) << 2) >> 16);
        wr16(p0, (uint16_t)(x + cx));
        wr16(p1, (uint16_t)(y + 0x120));
        wr16(p2, (uint16_t)(-x + cx));
        wr16(p3, (uint16_t)(-y + 0x120));
        p0 -= 8;
        p1 -= 8;
        p2 += 8;
        p3 += 8;
        dist = (uint16_t)(dist + r);
    }
    uint16_t y = rd16(0x80C4), at = 0xA150;
    for (int i = 0; i < 5; i++, at += 8) {
        wr16(at, rd16(0x80D4));
        wr16((uint16_t)(at + 6), y);
        y = (uint16_t)(y + 0xC);
    }
    *a0 = 0xFFFF0000u | at;
    *a1 = 0xFFFF0000u | (uint16_t)(at + 6);
}

/* $00B22C. ResultRays, then four more sprites from y $FF80D6 down by $C at x $FF80D4. */
void ResultSprites(void)
{
    uint32_t a0, a1;
    ResultRays(&a0, &a1);
    uint16_t y = rd16(0x80D6), at = (uint16_t)a0, at1 = (uint16_t)a1;
    for (int i = 0; i < 4; i++) {
        wr16(at, rd16(0x80D4));
        wr16(at1, y);
        at += 8;
        at1 += 8;
        y = (uint16_t)(y + 0xC);
    }
}

/* $00B2EA. Two BCD bytes ($FF822C, $FF822D) as digits, each digit times 2 added to the tiles of
 * sprites 15 to 18 of the ready list ($FFA17C). */
void ResultDigits(void)
{
    uint8_t b = rd8(0x822C);
    wr16(0xA17C, (uint16_t)(rd16(0xA17C) + ((b >> 4) & 0xF) * 2));
    wr16(0xA184, (uint16_t)(rd16(0xA184) + (b & 0xF) * 2));
    b = rd8(0x822D);
    wr16(0xA18C, (uint16_t)(rd16(0xA18C) + ((b >> 4) & 0xF) * 2));
    wr16(0xA194, (uint16_t)(rd16(0xA194) + (b & 0xF) * 2));
}

/* $00B1E0. The results' sprites with the word at $B354, drawn. */
void ResultText(void)
{
    SpriteLetters(0x00B354);
    ResultSprites();
    DrawSpriteList(0xFFFFA100);
}

/* $00B1F8. The same, with the digits. */
void ResultTextDigits(void)
{
    SpriteLetters(0x00B354);
    ResultDigits();
    ResultSprites();
    DrawSpriteList(0xFFFFA100);
}
