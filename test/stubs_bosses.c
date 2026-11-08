/* Recorded stand-ins for the routines src/bosses*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }

STUB_A(sub_2A418, R_A5)

/* the marker ($30670, a0 returned), kind d3, side d4, at (d5, d6) from the object a5 */
/* the metasprite code ($343CE-$348DC), the parts placed (d7 + 1), made from three lists, the
 * joints stepped */
/* four sparks at (d5, d6) ($E288) */
STUB void sub_0E288(uint16_t x, uint16_t y) { TAKE(sub_0E288); ARG16(R_D5, x, sub_0E288); ARG16(R_D6, y, sub_0E288); replay_apply(c); }
/* the parts placed from the angles (d7 + 1 of them, the first in a3) */
/* the parts from a3 (d7 + 1) at the legs' slots' places */
/* a falling piece of type $174 in the slot a0 ($2A85E) */
STUB void sub_2A85E(uint16_t slot) { TAKE(sub_2A85E); ARG16(R_A0, slot, sub_2A85E); replay_apply(c); }
/* four sparks at (d5, d6) in the bucket d3 ($E28A) */
STUB void sub_0E28A(uint8_t bucket, uint16_t x, uint16_t y)
{
    TAKE(sub_0E28A); ARG8(R_D3, bucket, sub_0E28A); ARG16(R_D5, x, sub_0E28A); ARG16(R_D6, y, sub_0E28A);
    replay_apply(c);
}
