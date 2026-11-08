/* Recorded stand-ins for the routines src/player*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }
#define STUB_A1(name, reg) STUB void name(uint16_t r, uint32_t data) \
    { TAKE(name); ARG16(reg, r, name); ARGADDR(R_A1, data, name); replay_apply(c); }

STUB_A1(sub_2A614, R_A5)
STUB_A1(sub_2A616, R_A0)
STUB_A1(sub_2A67E, R_A5)
STUB_A1(sub_2A688, R_A0)
STUB_A(sub_2A7A6, R_A0)
STUB_A(sub_2A7BE, R_A0)

STUB_A(sub_15134, R_A5)
STUB_A(sub_16210, R_A5)
STUB_A(sub_162A8, R_A5)
STUB_A(sub_19DAE, R_A5)
