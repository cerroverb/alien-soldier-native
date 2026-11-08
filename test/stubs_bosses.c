/* Recorded stand-ins for the routines src/bosses*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }

STUB_A(sub_2A79C, R_A5)
STUB_A(sub_2BD00, R_A0)
STUB_A(sub_2A418, R_A5)
STUB_A(sub_2A79E, R_A0)
STUB_A(sub_2BEF0, R_A5)
STUB_A(sub_2BCFE, R_A5)
STUB_A(sub_2BEBC, R_A5)

STUB void sub_2B206(uint16_t slot, uint16_t obj, uint16_t dx, uint16_t dy, uint16_t flags, uint16_t angle)
{
    TAKE(sub_2B206);
    ARG16(R_A0, slot, sub_2B206); ARG16(R_A5, obj, sub_2B206); ARG16(R_D0, dx, sub_2B206);
    ARG16(R_D1, dy, sub_2B206); ARG16(R_D2, flags, sub_2B206); ARG16(R_D6, angle, sub_2B206);
    replay_apply(c);
}

STUB void sub_2BD20(uint16_t slot, uint16_t mask)
{
    TAKE(sub_2BD20); ARG16(R_A0, slot, sub_2BD20); ARG16(R_D0, mask, sub_2BD20);
    replay_apply(c);
}
