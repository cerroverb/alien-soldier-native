/* The stages' times screen's text helpers, BCD numbers and marks into a line of text at a0
 * (the font's codes, a digit is itself plus 1, $22 a blank). Alien Soldier's own code. */
#include "game.h"

/* sbcd, as the oracle's core has it, dst less src less X, in BCD */
uint8_t Sbcd(uint8_t dst, uint8_t src, int *x)
{
    unsigned res = (dst & 0x0Fu) - (src & 0x0Fu) - (unsigned)*x;
    unsigned corf = res > 0xF ? 6 : 0;
    res += (dst & 0xF0u) - (src & 0xF0u);
    if (res > 0xFF) {
        res += 0xA0;
        *x = 1;
    } else {
        *x = res < corf;
    }
    return (uint8_t)(res - corf);
}

/* $020190. The text's end ($FF). */
uint32_t PutEnd(uint32_t at)
{
    bus_wr8(at, 0xFF);
    return at + 1;
}

/* $020196. A space (0). */
uint32_t PutSpace(uint32_t at)
{
    bus_wr8(at, 0);
    return at + 1;
}

/* $02019C. A colon ($25). */
uint32_t PutColon(uint32_t at)
{
    bus_wr8(at, 0x25);
    return at + 1;
}

/* $0201A2. A mark ($2A). */
uint32_t PutMark(uint32_t at)
{
    bus_wr8(at, 0x2A);
    return at + 1;
}

/* $0201A8. Two BCD digits (a negative byte, two blanks). */
uint32_t PutBcd2(uint8_t bcd, uint32_t at)
{
    if (bcd & 0x80) {
        bus_wr8(at, 0x22);
        bus_wr8(at + 1, 0x22);
        return at + 2;
    }
    bus_wr8(at, (uint8_t)((bcd >> 4) + 1));
    bus_wr8(at + 1, (uint8_t)((bcd & 0xF) + 1));
    return at + 2;
}

/* $0201C8. Three BCD digits of a word (negative, three blanks), the first two bytes are the
 * word shifted right by 8 and by 4, plus 1, as the 68k leaves them. */
uint32_t PutBcd3(uint16_t bcd, uint32_t at)
{
    if (bcd & 0x8000) {
        bus_wr8(at, 0x22);
        bus_wr8(at + 1, 0x22);
        bus_wr8(at + 2, 0x22);
        return at + 3;
    }
    bus_wr8(at, (uint8_t)((uint8_t)(bcd >> 8) + 1));
    bus_wr8(at + 1, (uint8_t)((uint8_t)(bcd >> 4) + 1));
    bus_wr8(at + 2, (uint8_t)((bcd & 0xF) + 1));
    return at + 3;
}

/* $020208. A time's difference in BCD, ($FF9412:$FF9413) less ($FF9410:$FF9411), minutes and
 * seconds (60 to a minute), returns the minutes, the seconds in *seconds. */
uint8_t TimeDiff(uint8_t *seconds)
{
    int x = 0;
    uint8_t minutes = Sbcd(rd8(0x9412), rd8(0x9410), &x);
    uint8_t s = rd8(0x9413), from = rd8(0x9411);
    if (s < from) {
        x = 0;
        minutes = Sbcd(minutes, 1, &x);
        x = 0;
        s = Abcd(s, 0x60, &x);
    }
    x = 0;
    *seconds = Sbcd(s, from, &x);
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | minutes;
    return minutes;
}

/* $0201F4. The time's difference as "mm:ss". */
uint32_t PutTimeDiff(uint32_t at)
{
    uint8_t seconds, minutes = TimeDiff(&seconds);
    at = PutBcd2(minutes, at);
    at = PutColon(at);
    return PutBcd2(seconds, at);
}
