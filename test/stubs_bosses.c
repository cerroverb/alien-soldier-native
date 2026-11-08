/* Recorded stand-ins for the routines src/bosses*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }

STUB_A(sub_2BD00, R_A0)
STUB_A(sub_2A418, R_A5)
STUB_A(sub_2BEF0, R_A5)
STUB_A(sub_2BCFE, R_A5)
STUB_A(sub_2BEBC, R_A5)

STUB void sub_2BD20(uint16_t slot, uint16_t mask)
{
    TAKE(sub_2BD20); ARG16(R_A0, slot, sub_2BD20); ARG16(R_D0, mask, sub_2BD20);
    replay_apply(c);
}
