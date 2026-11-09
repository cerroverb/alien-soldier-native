/* Two object types no stage spawns (no recorded run reached them, both from the listing)
 * type $31C, whose state table points into other objects' code, and type $1B4, a floater.
 * Alien Soldier's instructions, routine by routine. */
#include "game.h"

/* $02FC26. Type $31C (never ran, from the listing). Left of x $70 state 4, then the state's
 * routine from the table at $2FC46 (offsets from $2FC4C), its three entries point to $304B2,
 * $3051E and $30520, inside the worms' and the droppers' routines (the code at $2FC4C to
 * $2FCF5 is reached by nothing). */
void Unused31C(uint16_t obj)
{
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x70) < 0) wr16(O(obj, 4), 4);
    BossState(obj, 0x02FC46, 0x02FC4C);
}

/* $02FCF6. Type $1B4 (never ran, from the listing). Started once (+4), +$21 $20, +$46 2, the
 * attribute $C500, +$E $480, the art $E907A, the size $A050, its place kept in +$4C and
 * +$4E, +$50 to +$54 0, at ($160, $110). Then every 10 frames its way across (+$52) flips,
 * 1.125 a frame, its way up or down (+$50) at -1.137 or 1.137, flipping at y $100 and $140. */
void Floater(uint16_t obj)
{
    if (!rd16(O(obj, 4))) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr8(O(obj, 0x21), 0x20);
        wr16(O(obj, 0x46), 2);
        wr16(O(obj, 2), 0xC500);
        wr16(O(obj, 0xE), 0x480);
        wr32(O(obj, 8), 0xE907A);
        wr16(O(obj, 0x2A), 0xA050);
        wr16(O(obj, 0x4C), rd16(O(obj, 0x10)));
        wr16(O(obj, 0x4E), rd16(O(obj, 0x14)));
        wr16(O(obj, 0x50), 0);
        wr16(O(obj, 0x52), 0);
        wr16(O(obj, 0x54), 0);
        wr16(O(obj, 0x10), 0x160);
        wr16(O(obj, 0x14), 0x110);
    }
    wr16(O(obj, 0x54), (uint16_t)(rd16(O(obj, 0x54)) - 1));
    if ((int16_t)rd16(O(obj, 0x54)) < 0) {
        wr16(O(obj, 0x54), 9);
        wr16(O(obj, 0x52), rd16(O(obj, 0x52)) ^ 1);
    }
    if (!rd16(O(obj, 0x52))) wr32(O(obj, 0x10), rd32(O(obj, 0x10)) - 0x12000);
    else wr32(O(obj, 0x10), rd32(O(obj, 0x10)) + 0x12000);
    if (!rd16(O(obj, 0x50))) {
        wr32(O(obj, 0x1C), 0xFFFEDD00u);
        if ((int16_t)(rd16(O(obj, 0x14)) - 0x100) >= 0) return;
        wr16(O(obj, 0x50), rd16(O(obj, 0x50)) ^ 1);
        return;
    }
    wr32(O(obj, 0x1C), 0x12300);
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x140) < 0) return;
    wr16(O(obj, 0x50), rd16(O(obj, 0x50)) ^ 1);
}
