/* Back Stringer's objects. */
#include "game.h"

/* $045696. Type $320, plane B's y follows it ($168 below). Asked (bit 0 of +$5E), it drops
 * +$5C / 16 pixels with a shake of both planes, and stops (flags $1000) from y $170 on, the
 * player is put behind it (bit 7 of its +$E cleared) while above it. */
void StringerDrop(uint16_t obj)
{
    if (bit8(obj + 0x5E, 0)) {
        clr8(obj + 0x5E, 0);
        int32_t drop = 0x1000 * (int16_t)rd16(obj + 0x5C);
        wr32(obj + 0x14, rd32(obj + 0x14) + (uint32_t)drop);
        wr16(obj + 0x5C, 0);
        wr16(v_shakeLevelA, 2);
        wr16(v_shakeLevelB, 3);
        if ((int16_t)(rd16(obj + 0x14) - 0x170) >= 0) {
            wr16(obj + 2, 0x1000);
            return;
        }
    }
    wr16(v_camBY, (uint16_t)(0x168 + rd16(obj + 0x14)));
    wr32(obj + 0x1C, 0);
    if ((int16_t)(rd16(PLAYER_OBJ + 0x14) - rd16(obj + 0x14)) < 0) clr8(PLAYER_OBJ + 0xE, 7);
}
