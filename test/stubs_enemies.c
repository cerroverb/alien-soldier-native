/* Recorded stand-ins for the routines src/enemies*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }

STUB_A(sub_2A2A2, R_A5)
STUB_A(sub_2A32A, R_A5)
STUB_A(sub_2A79C, R_A5)
STUB_A(sub_2A79E, R_A0)

STUB void sub_2B210(uint16_t slot, uint16_t obj, uint16_t dx, uint16_t dy, uint16_t look, uint16_t angle, uint16_t speed)
{
    TAKE(sub_2B210);
    ARG16(R_A0, slot, sub_2B210); ARG16(R_A5, obj, sub_2B210); ARG16(R_D0, dx, sub_2B210);
    ARG16(R_D1, dy, sub_2B210); ARG16(R_D2, look, sub_2B210); ARG16(R_D6, angle, sub_2B210);
    ARG16(R_D7, speed, sub_2B210);
    replay_apply(c);
}

STUB_A(sub_2A7BC, R_A5)

STUB void sub_2B206(uint16_t slot, uint16_t obj, uint16_t dx, uint16_t dy, uint16_t look, uint16_t angle)
{
    TAKE(sub_2B206);
    ARG16(R_A0, slot, sub_2B206); ARG16(R_A5, obj, sub_2B206); ARG16(R_D0, dx, sub_2B206);
    ARG16(R_D1, dy, sub_2B206); ARG16(R_D2, look, sub_2B206); ARG16(R_D6, angle, sub_2B206);
    replay_apply(c);
}

STUB void sub_2B4BE(uint16_t slot, uint16_t look)
{
    TAKE(sub_2B4BE);
    ARG16(R_A0, slot, sub_2B4BE); ARG16(R_D2, look, sub_2B4BE);
    replay_apply(c);
}
