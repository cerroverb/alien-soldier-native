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
    reg_d2 = x;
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
    SaveSplitTime();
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
    /* charged by instruction (a letter, moveq, move.b (a0)+ 8, bmi.s, addi.w, bclr #0,d0 12,
     * bne.s (subi.w), the two moves, addq.w, bra.s, the end's move.w #,d16(a1) 16, rts) */
    uint32_t cy = 8 + 8;
    uint16_t at = 0xA104;
    for (;;) {
        uint8_t c = bus_rd8(text++);
        if (c & 0x80) break;
        uint16_t tile = (uint16_t)(c + 0xE6A0);
        if (tile & 1) { tile &= 0xFFFE; cy += 10; }
        else { tile = (uint16_t)(tile - 0x2000); cy += 8 + 8; }
        cy += 4 + 8 + 8 + 8 + 12 + 8 + 12 + 8 + 10;
        wr16(at, tile);
        wr16((uint16_t)(at - 2), 0x100);
        at += 8;
    }
    wr16((uint16_t)(at - 4), 0xFFFF);
    cpu_charge_insn(cy + 4 + 8 + 10 + 16 + 16);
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
        uint32_t sx = (uint32_t)((int32_t)s * (int16_t)dist) << 2;
        uint16_t x = (uint16_t)(sx >> 16);
        uint16_t y = (uint16_t)(((uint32_t)((int32_t)c * (int16_t)dist) << 2) >> 16);
        wr16(p0, (uint16_t)(x + cx));
        wr16(p1, (uint16_t)(y + 0x120));
        wr16(p2, (uint16_t)(-x + cx));
        reg_d2 = sx << 16 | (uint16_t)(-x + cx);  /* swapped, its low word then -x + cx */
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

/* the message's text and its letters' VRAM */
static void message_text(uint32_t text)
{
    wr32(MSG_POS, text);
    wr16(MSG_VRAM, 0x5400);
}

/* $00B44E. A message for event d0, with bit 1 of $FFA209 (or $FFFF2A at 4 or more) the one at
 * $B544 (state $1E), else bit 0 of $FF80A8 cleared, state $10 and a speed from the table at
 * $B49C (by $FFFF2A at 2, the second of the pair). */
void MessageStart(uint16_t event)
{
    if (!bit8(0xA209, 1)) {
        clr8(0x80A8, 0);
        if ((int16_t)(uint16_t)(rd16(0xFF2A) - 4) < 0) {
            event = (uint16_t)(event << 3);
            if (rd16(0xFF2A) == 2) event = (uint16_t)(event + 4);
            wr16(MSG_STATE, 0x10);
            wr32(MSG_SPEED, rom32(0x00B49C + (uint32_t)(int32_t)(int16_t)event));
            return;
        }
    } else {
        clr8(0xA209, 1);
    }
    wr16(MSG_STATE, 0x1E);
    message_text(0x00B544);
    wr8((uint16_t)(v_vdpRegs + 0x25), 4);
}

/* $00B4E4. Bit 0 of $FF80A8 set, state 2, a speed from the table at $B506 (as MessageStart). */
void MessageStart2(uint16_t event)
{
    set8(0x80A8, 0);
    event = (uint16_t)(event << 3);
    if (rd16(0xFF2A) == 2) event = (uint16_t)(event + 4);
    wr16(MSG_STATE, 2);
    wr32(MSG_SPEED, rom32(0x00B506 + (uint32_t)(int32_t)(int16_t)event));
}

/* $00AEB8. A letter of the message, after the last (unless the state is then $52) its timers
 * and a darkening (TintByLevel's level $E0, all three components, 2 a frame). */
void MessageDarkType(void)
{
    MessageLetter();
    if (rd16(MSG_STATE) == 0x52) return;
    wr16(MSG_TIMER, 0xEC);
    wr16(0x80D4, 0x80);
    wr16(v_tintLevel, 0xE0);
    wr8(v_tintFlags, 0xE0);
    wr8(v_tintSpeed, 2);
}

/* $00AE9A. The message at $B534, then MessageDarkType. */
void MessageDark(void)
{
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    StageTime();
    clr8(0xA272, 0);
    message_text(0x00B534);
    MessageDarkType();
}

/* $00AF94. A letter of the message, after the last (unless the state is then $58) its timers
 * and a sound. */
void MessageSoundType(void)
{
    MessageLetter();
    if (rd16(MSG_STATE) == 0x58) return;
    wr16(MSG_TIMER, 0xF0);
    wr16(0x80D4, 0x100);
    QueueSoundUnless2(0xD2);
}

/* $00AF82. The message at $B56A, then MessageSoundType. */
void MessageSound(void)
{
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    message_text(0x00B56A);
    MessageSoundType();
}

/* $00B018. $50 frames (MSG_POS's high word), then state $2E. */
void MessageWait(void)
{
    wr16(MSG_POS, (uint16_t)(rd16(MSG_POS) - 1));
    if ((int16_t)rd16(MSG_POS) < 0) wr16(MSG_STATE, 0x2E);
}

/* $00B00E. The wait's start, then MessageWait. */
void MessageWaitStart(void)
{
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    wr16(MSG_POS, 0x50);
    MessageWait();
}

/* $00B026. The message at $B552. */
void MessageText3(void)
{
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    message_text(0x00B552);
}

/* $00B03A. A letter of the results' word, after the last (unless the state is then $30) the
 * darkening, the rays' and sprites' places, a sound. */
void ResultType(void)
{
    MessageLetter();
    if (rd16(MSG_STATE) == 0x30) return;
    wr16(v_tintLevel, 0xE0);
    wr8(v_tintFlags, 0xE0);
    wr8(v_tintSpeed, 2);
    wr16(0x80C6, 0x80);
    wr16(0x80CE, 0x40);
    wr16(0x80CC, 0xE8);
    wr16(0x80D4, 0x200);
    wr16(0x80C4, 0x108);
    wr16(0x80D6, 0x200);
    QueueSoundUnless2(0xBE);
}

/* $00B088. The rays turning (8 a frame) and closing in (4 a frame) until they meet. */
void ResultClose(void)
{
    ResultText();
    wr16(0x80C6, (uint16_t)(rd16(0x80C6) + 8) & 0x1FE);
    wr16(0x80CE, (uint16_t)(rd16(0x80CE) - 4));
    if ((int16_t)rd16(0x80CE) >= 0) return;
    if ((int16_t)(uint16_t)(rd16(0x80CE) - 4) >= 0) return;
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    wr16(0x80C6, 0);
    wr16(0x80CE, 0);
}

/* $00B0B6. The rays out again to -12, then $20 frames. */
void ResultOpen(void)
{
    ResultText();
    wr16(0x80CE, (uint16_t)(rd16(0x80CE) - 1));
    if (rd16(0x80CE) != 0xFFF4) return;
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    wr16(0x80CE, 0xFFF4);
    wr16(0x80C8, 0x20);
}

/* $00B0D8. After the frames a sound ($FF80FA, which), then the time bonus (v_timer, its
 * last digit cleared, into $FF822C) shown, or with none state $46. */
void ResultBonus(void)
{
    ResultText();
    wr16(0x80C8, (uint16_t)(rd16(0x80C8) - 1));
    if ((int16_t)rd16(0x80C8) >= 0) return;
    if (rd8(0x80FA)) QueueSoundUnless1(0x83);
    else QueueSoundUnless2(0xC4);
    SaveClearTime();
    if (rd16(v_timer)) {
        wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
        wr16(0x80D4, 0xF0);
        wr16(0x822C, rd16(v_timer));
        wr16(0x822C, rd16(0x822C) & 0xFFF0);
        return;
    }
    wr16(MSG_STATE, 0x46);
    wr16(0x80D4, 0xF0);
    wr16(0x80C4, 0x11A);
}

/* $00B136. The bonus's sprites moving in until $FF80CC is $E0, then 4 frames. */
void ResultBonusIn(void)
{
    ResultTextDigits();
    wr16(0x80CC, (uint16_t)(rd16(0x80CC) - 1));
    wr16(0x80D4, (uint16_t)(rd16(0x80D4) + 1));
    if (rd16(0x80CC) != 0xE0) return;
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    wr16(0x80C8, 4);
}

/* $00B156. The frames, then $FF80D6 at $114. */
void ResultBonusWait(void)
{
    ResultTextDigits();
    wr16(0x80C8, (uint16_t)(rd16(0x80C8) - 1));
    if ((int16_t)rd16(0x80C8) >= 0) return;
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
    wr16(0x80D6, 0x114);
}

/* $00B16C. The sprites moving apart until $FF80C4 is $EC, then $40 frames (state 4 on). */
void ResultBonusApart(void)
{
    ResultTextDigits();
    wr16(0x80C4, (uint16_t)(rd16(0x80C4) - 2));
    wr16(0x80D6, (uint16_t)(rd16(0x80D6) + 2));
    if (rd16(0x80C4) != 0xEC) return;
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 4));
    wr16(0x80C8, 0x40);
}

/* $00B18C. The frames, then no message and the time bonus added to the score. */
void ResultBonusAdd(void)
{
    ResultTextDigits();
    wr16(0x80C8, (uint16_t)(rd16(0x80C8) - 1));
    if ((int16_t)rd16(0x80C8) >= 0) return;
    wr16(MSG_STATE, 0);
    AddScore(rd16(v_timer));
}

/* $00AEE4. A message with a two-digit number ($FF8232, BCD) moving down to $FC for
 * $FF80D4 frames (at $40 the sound $FF80C8 holds, once), the word at $B37A, x $EC. */
void MessageNumber(void)
{
    /* charged by instruction (addq/subq.w and cmpi.w on abs.w 16, jsr abs.l 20, bsr.w 18, asr.w
     * #4 14, the five sprites' loop 46 each, jmp abs.l 12), paid before each call, the fit was
     * 594 on entry, 140 on leaving */
    uint32_t c = 16 + 16;
    wr16(0x80C6, (uint16_t)(rd16(0x80C6) + 1));
    if ((int16_t)(uint16_t)(rd16(0x80C6) - 0xFC) >= 0) { wr16(0x80C6, 0xFC); c += 8 + 16; } else c += 10;
    c += 16;
    if (rd16(0x80D4) == 0x40) {
        uint8_t sound = rd8(0x80C8);
        c += 8 + 12;
        if (sound) {
            cpu_charge_insn(c + 8 + 16 + 20);
            c = 0;
            wr8(0x80C8, 0);
            QueueSoundUnless2(sound);
        } else c += 10;
    } else c += 10;
    wr16(0x80D4, (uint16_t)(rd16(0x80D4) - 1));
    c += 16;
    if ((int16_t)rd16(0x80D4) < 0) { wr16(MSG_STATE, 0); c += 8 + 16; } else c += 10;
    cpu_charge_insn(c + 8 + 4 + 18);
    SpriteLetters(0x00B37A);
    cpu_charge_insn(110 + 5 * 46 + 4 + 84 + 8 + 12);
    uint8_t b = rd8(0x8232);
    uint16_t lo = (uint16_t)((b & 0xF) * 2 + 0xC6A0), hi = (uint16_t)(((b >> 4) & 0xF) * 2 + 0xC6A0);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | lo;
    uint16_t y = rd16(0x80C6), at = READY;
    for (int i = 0; i < 5; i++, at += 8) {
        wr16(at, 0xEC);
        wr16((uint16_t)(at + 6), y);
        y = (uint16_t)(y + 0xC);
    }
    y = (uint16_t)(y + 6);
    wr16(at, 0xEC);
    wr16((uint16_t)(at + 6), y);
    wr16((uint16_t)(at + 4), hi);
    y = (uint16_t)(y + 0xC);
    at += 8;
    wr16(at, 0xEC);
    wr16((uint16_t)(at + 6), y);
    wr16((uint16_t)(at + 4), lo);
    DrawSpriteList(0xFFFFA100);
}

/* $00AFB8. A message (the word at $B382, x $EC, nine letters) blinking for $FF80D4 frames, a
 * sound at $5C. */
void MessageBlinkWord(void)
{
    /* charged by instruction (as MessageNumber, the nine sprites' loop 46 each), paid before
     * each call, the fit was 124 on entry, 96 on leaving */
    uint32_t c = 16;
    if (rd16(0x80D4) == 0x5C) { cpu_charge_insn(c + 8 + 8 + 20); c = 0; QueueSoundUnless2(0x15); } else c += 10;
    wr16(0x80D4, (uint16_t)(rd16(0x80D4) - 1));
    c += 16;
    if ((int16_t)rd16(0x80D4) < 0) { wr16(MSG_STATE, 0); c += 8 + 16; } else c += 10;
    c += 16;
    if (bit8(0x80D5, 4)) { cpu_charge_insn(c + 10 + 16); return; }
    cpu_charge_insn(c + 8 + 8 + 4 + 18);
    SpriteLetters(0x00B382);
    cpu_charge_insn(32 + 9 * 46 + 4 + 8 + 12);
    uint16_t y = rd16(0x80C6), at = READY;
    for (int i = 0; i < 9; i++, at += 8) {
        wr16(at, 0xEC);
        wr16((uint16_t)(at + 6), y);
        y = (uint16_t)(y + 0xC);
    }
    DrawSpriteList(0xFFFFA100);
}
