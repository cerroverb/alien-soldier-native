/* Recorded stand-ins for the routines src/frontend*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define VOID_STUB(name) STUB void name(void) { TAKE(name); replay_apply(c); }
/* a routine whose caller tests its N flag */
#define N_STUB(name) STUB int name(void) { TAKE_RET(name, 0); replay_apply(c); return CCR_N(c); }

N_STUB(sub_10DB2)
N_STUB(sub_10D16)
VOID_STUB(sub_11DD2)
VOID_STUB(sub_1221C)
VOID_STUB(sub_1219E)
VOID_STUB(sub_0FF16)
VOID_STUB(sub_13ADE)
VOID_STUB(sub_13278)
VOID_STUB(sub_14F98)
VOID_STUB(sub_178FE)
VOID_STUB(sub_1A280)
VOID_STUB(sub_19992)
VOID_STUB(sub_2C33A)
VOID_STUB(sub_12B6A)
STUB void sub_10AE4(uint16_t d0, uint16_t d1)
{
    TAKE(sub_10AE4); ARG16(R_D0, d0, sub_10AE4); ARG16(R_D1, d1, sub_10AE4);
    replay_apply(c);
}
STUB uint16_t sub_1B404(uint16_t d0)
{
    TAKE_RET(sub_1B404, 0); ARG16(R_D0, d0, sub_1B404);
    replay_apply(c);
    return (uint16_t)c->regs_out[R_D0];
}
STUB void sub_106FE(uint16_t d0, uint16_t d1)
{
    TAKE(sub_106FE); ARG16(R_D0, d0, sub_106FE); ARG16(R_D1, d1, sub_106FE);
    replay_apply(c);
}
STUB void sub_10F4E(uint32_t a0) { TAKE(sub_10F4E); ARGADDR(R_A0, a0, sub_10F4E); replay_apply(c); }
VOID_STUB(sub_1FBEC)
VOID_STUB(sub_11292)
VOID_STUB(sub_11722)
VOID_STUB(sub_1B8CA)
/* a free object slot, Z set when found, a0 the slot */
STUB int sub_1C050(uint32_t *a0)
{
    TAKE_RET(sub_1C050, 0);
    replay_apply(c);
    *a0 = c->regs_out[R_A0];
    return CCR_Z(c);
}
STUB void sub_1A3B2(uint32_t a0) { TAKE(sub_1A3B2); ARGADDR(R_A0, a0, sub_1A3B2); replay_apply(c); }
VOID_STUB(sub_2BCFE)
STUB int sub_145F4(void) { TAKE_RET(sub_145F4, 0); replay_apply(c); return !CCR_Z(c); }
STUB uint16_t sub_144CC(void) { TAKE_RET(sub_144CC, 0); replay_apply(c); return (uint16_t)c->regs_out[R_D2]; }
STUB int sub_1C16A(uint32_t *a0)
{
    TAKE_RET(sub_1C16A, 0);
    replay_apply(c);
    *a0 = c->regs_out[R_A0];
    return CCR_Z(c);
}
VOID_STUB(sub_12B68)
VOID_STUB(sub_14F06)
VOID_STUB(sub_1319E)
STUB void sub_131AE(uint16_t d0, uint16_t d3)
{
    TAKE(sub_131AE); ARG16(R_D0, d0, sub_131AE); ARG16(R_D3, d3, sub_131AE);
    replay_apply(c);
}
VOID_STUB(sub_1F612)
VOID_STUB(sub_1F6AC)
VOID_STUB(sub_1F696)
VOID_STUB(sub_1F70C)
VOID_STUB(sub_1F82E)
