/* Recorded stand-ins for the routines src/enemies*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }

STUB_A(sub_2A2A2, R_A5)
STUB_A(sub_2A32A, R_A5)
STUB_A(sub_2A79C, R_A5)
