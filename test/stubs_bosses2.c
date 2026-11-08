/* Recorded stand-ins for the routines src/bosses2*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

/* a routine of an object (a5) */
#define OBJ_STUB(name) STUB void name(uint16_t obj) { TAKE(name); ARG16(R_A5, obj, name); replay_apply(c); }

OBJ_STUB(sub_3FF46)
OBJ_STUB(sub_269E6)

STUB void sub_2BD1E(uint16_t mask, uint16_t obj)
{
    TAKE(sub_2BD1E); ARG16(R_D0, mask, sub_2BD1E); ARG16(R_A5, obj, sub_2BD1E);
    replay_apply(c);
}
OBJ_STUB(sub_2BDB0)
STUB void sub_0F752(void) { TAKE(sub_0F752); replay_apply(c); }
