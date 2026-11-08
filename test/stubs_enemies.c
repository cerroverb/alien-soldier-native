/* Recorded stand-ins for the routines src/enemies*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }






/* $00E2F6, a spark off at an angle d4 from (d5, d6) */
STUB void sub_0E2F6(uint16_t angle, uint16_t x, uint16_t y)
{
    TAKE(sub_0E2F6); ARG16(R_D4, angle, sub_0E2F6); ARG16(R_D5, x, sub_0E2F6); ARG16(R_D6, y, sub_0E2F6);
    replay_apply(c);
}

/* $02690E, a type $354 object at $C680 at the object's place */
STUB_A(sub_2690E, R_A5)
