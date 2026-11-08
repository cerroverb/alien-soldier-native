/* Recorded stand-ins for the routines src/bosses2*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

/* a routine of an object (a5) */
#define OBJ_STUB(name) STUB void name(uint16_t obj) { TAKE(name); ARG16(R_A5, obj, name); replay_apply(c); }

/* its object ($C680) in a0 */
STUB uint16_t sub_269E6(uint16_t obj) { TAKE_RET(sub_269E6, 0); ARG16(R_A5, obj, sub_269E6); replay_apply(c); return (uint16_t)c->regs_out[R_A0]; }

STUB void sub_0F752(void) { TAKE(sub_0F752); replay_apply(c); }
