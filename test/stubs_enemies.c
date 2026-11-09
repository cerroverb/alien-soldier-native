/* Recorded stand-ins for the routines src/enemies*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }






/* $00E2F6, a spark off at an angle d4 from (d5, d6) */
STUB int sub_0E2F6(uint16_t angle, uint16_t x, uint16_t y)
{
    TAKE_RET(sub_0E2F6, 0); ARG16(R_D4, angle, sub_0E2F6); ARG16(R_D5, x, sub_0E2F6); ARG16(R_D6, y, sub_0E2F6);
    replay_apply(c);
    return CCR_Z(c);   /* Z when a slot was found */
}

/* $02690E, a type $354 object at $C680 at the object's place */
STUB_A(sub_2690E, R_A5)

/* $02AFDE, a type $50 shot in a0 from a5 at the angle d0 and the offsets d1, d2 */
STUB void sub_2AFDE(uint16_t slot, uint16_t obj, uint16_t angle, uint16_t dx, uint16_t dy)
{
    TAKE(sub_2AFDE); ARGADDR(R_A0, slot, sub_2AFDE); ARGADDR(R_A5, obj, sub_2AFDE);
    ARG16(R_D0, angle, sub_2AFDE); ARG16(R_D1, dx, sub_2AFDE); ARG16(R_D2, dy, sub_2AFDE);
    replay_apply(c);
}

/* $02B60C, a type $54 shot in a0 from a5 at the offsets d1, d2 */
STUB void sub_2B60C(uint16_t slot, uint16_t obj, uint16_t dx, uint16_t dy)
{
    TAKE(sub_2B60C); ARGADDR(R_A0, slot, sub_2B60C); ARGADDR(R_A5, obj, sub_2B60C);
    ARG16(R_D1, dx, sub_2B60C); ARG16(R_D2, dy, sub_2B60C);
    replay_apply(c);
}
