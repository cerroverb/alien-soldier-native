/* Recorded stand-ins for the routines the stages' part calls that are not ported yet (the
 * pattern of test/stubs.h). */
#include "game.h"
#include "stubs.h"

STUB void sub_0B9EA(uint32_t list) { TAKE(sub_0B9EA); ARGADDR(R_A0, list, sub_0B9EA); replay_apply(c); }
STUB void sub_03C08(void) { TAKE(sub_03C08); replay_apply(c); }
STUB void sub_0BA00(uint32_t list) { TAKE(sub_0BA00); ARGADDR(R_A0, list, sub_0BA00); replay_apply(c); }
STUB void sub_0B900(uint32_t list) { TAKE(sub_0B900); ARGADDR(R_A4, list, sub_0B900); replay_apply(c); }
STUB void sub_125EE(void) { TAKE(sub_125EE); replay_apply(c); }
STUB void sub_3C110(void) { TAKE(sub_3C110); replay_apply(c); }
STUB void sub_14F06(void) { TAKE(sub_14F06); replay_apply(c); }
/* a free object slot from a0 on, Z clear when none (returned nonzero), the slot in a0 */
STUB int sub_1C11C(uint16_t from, uint16_t *slot)
{
    TAKE_RET(sub_1C11C, 1); ARG16(R_A0, from, sub_1C11C);
    replay_apply(c);
    *slot = (uint16_t)c->regs_out[R_A0];
    return !CCR_Z(c);
}
STUB void sub_2F504(void) { TAKE(sub_2F504); replay_apply(c); }
