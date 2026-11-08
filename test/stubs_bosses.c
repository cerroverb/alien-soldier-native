/* Recorded stand-ins for the routines src/bosses*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }

STUB_A(sub_2A418, R_A5)

/* the marker ($30670, a0 returned), kind d3, side d4, at (d5, d6) from the object a5 */
STUB uint16_t sub_30670(uint16_t kind, uint16_t side, uint16_t x, uint16_t y, uint16_t obj)
{
    TAKE_RET(sub_30670, 0); ARG16(R_D3, kind, sub_30670); ARG16(R_D4, side, sub_30670);
    ARG16(R_D5, x, sub_30670); ARG16(R_D6, y, sub_30670); ARG16(R_A5, obj, sub_30670);
    replay_apply(c);
    return (uint16_t)c->regs_out[R_A0];
}
