/* Recorded stand-ins for the routines the stages' part calls that are not ported yet (the
 * pattern of test/stubs.h). */
#include "game.h"
#include "stubs.h"

STUB void sub_0B9EA(uint32_t list) { TAKE(sub_0B9EA); ARGADDR(R_A0, list, sub_0B9EA); replay_apply(c); }
STUB void sub_03C08(void) { TAKE(sub_03C08); replay_apply(c); }
