/* Recorded stand-ins for the routines src/frontend*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define VOID_STUB(name) STUB void name(void) { TAKE(name); replay_apply(c); }
/* a routine whose caller tests its N flag */
#define N_STUB(name) STUB int name(void) { TAKE_RET(name, 0); replay_apply(c); return CCR_N(c); }

VOID_STUB(sub_2C33A)
VOID_STUB(sub_1FBEC)
VOID_STUB(sub_2BCFE)
VOID_STUB(sub_12B68)
VOID_STUB(sub_14F06)
