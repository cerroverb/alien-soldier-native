/* Arithmetic the game shares. */
#include "game.h"

/* $003980. The next random number, the seed (v_random, a fixed one when 0) times 41, its two
 * halves added into the new high word. Returns d0 as the 68k leaves it, the seed's high word,
 * and the sum. */
uint32_t Random(void)
{
    uint32_t r = rd32(v_random);
    if (!r) r = 0x2A6D365A;
    uint32_t x = r * 41;
    uint16_t sum = (uint16_t)((uint16_t)x + (uint16_t)(x >> 16));
    wr32(v_random, (uint32_t)sum << 16 | (x & 0xFFFF));
    return (r & 0xFFFF0000u) | sum;
}
