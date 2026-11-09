/* Recorded stand-ins for the routines src/bosses*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }


/* the marker ($30670, a0 returned), kind d3, side d4, at (d5, d6) from the object a5 */
/* the metasprite code ($343CE-$348DC), the parts placed (d7 + 1), made from three lists, the
 * joints stepped */
/* the parts placed from the angles (d7 + 1 of them, the first in a3) */
/* the parts from a3 (d7 + 1) at the legs' slots' places */
