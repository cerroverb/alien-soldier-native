/* The cutscenes between the stages and the raster effects they use, the objects that run them
 * (types $354 and $150 in slot $C680), the resampled bands of the planes. Alien Soldier's own
 * code. */
#include "game.h"

#define CUT_SLOT 0xC680u                 /* the slot the cutscenes' object takes */

/* $02690E. A type $354 object in slot $C680 at the object's place, state 0. */
void Object354At(uint16_t obj)
{
    wr16(CUT_SLOT, 0x354);
    wr16(CUT_SLOT + 4, 0);
    wr16(CUT_SLOT + 0x10, rd16((uint16_t)(obj + 0x10)));
    wr16(CUT_SLOT + 0x14, rd16((uint16_t)(obj + 0x14)));
}

/* $0269E6. A type $150 object in slot $C680 at the object's place, state 0, the slot returned. */
uint16_t Object150At(uint16_t obj)
{
    wr16(CUT_SLOT, 0x150);
    wr16(CUT_SLOT + 4, 0);
    wr16(CUT_SLOT + 0x10, rd16((uint16_t)(obj + 0x10)));
    wr16(CUT_SLOT + 0x14, rd16((uint16_t)(obj + 0x14)));
    return CUT_SLOT;
}
