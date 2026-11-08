/* Recorded stand-ins for the routines src/bosses*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

#define STUB_A(name, reg)  STUB void name(uint16_t r) { TAKE(name); ARG16(reg, r, name); replay_apply(c); }

STUB_A(sub_2A418, R_A5)

/* the marker ($30670, a0 returned), kind d3, side d4, at (d5, d6) from the object a5 */
STUB uint16_t sub_30670(uint16_t kind, uint16_t side, uint16_t x, uint16_t y, uint16_t obj)
{
    TAKE_RET(sub_30670, 0); ARG16(R_D3, kind, sub_30670); ARG16(R_D4, side, sub_30670);
    ARG16(R_D5, x, sub_30670); ARG16(R_D6, y, sub_30670); ARG16(R_A5, obj, sub_30670);
    replay_apply(c);
    return (uint16_t)c->regs_out[R_A0];
}
/* the metasprite code ($343CE-$348DC), the parts placed (d7 + 1), made from three lists, the
 * joints stepped */
STUB void sub_343CE(uint16_t count, uint16_t obj) { TAKE(sub_343CE); ARG16(R_D7, count, sub_343CE); ARG16(R_A5, obj, sub_343CE); replay_apply(c); }
STUB void sub_343EE(uint16_t count, uint32_t l0, uint32_t l1, uint32_t l2, uint16_t obj)
{
    TAKE(sub_343EE); ARG16(R_D7, count, sub_343EE); ARGADDR(R_A0, l0, sub_343EE); ARGADDR(R_A1, l1, sub_343EE);
    ARGADDR(R_A2, l2, sub_343EE); ARG16(R_A5, obj, sub_343EE);
    replay_apply(c);
}
STUB void sub_348DC(uint16_t count, uint16_t joints) { TAKE(sub_348DC); ARG16(R_D7, count, sub_348DC); ARG16(R_A0, joints, sub_348DC); replay_apply(c); }
/* four sparks at (d5, d6) ($E288) */
STUB void sub_0E288(uint16_t x, uint16_t y) { TAKE(sub_0E288); ARG16(R_D5, x, sub_0E288); ARG16(R_D6, y, sub_0E288); replay_apply(c); }
/* the parts placed from the angles (d7 + 1 of them, the first in a3) */
STUB uint16_t sub_34698(uint16_t count, uint16_t obj)
{
    TAKE_RET(sub_34698, 0); ARG16(R_D7, count, sub_34698); ARG16(R_A5, obj, sub_34698);
    replay_apply(c);
    return (uint16_t)c->regs_out[R_A3];
}
/* the parts from a3 (d7 + 1) at the legs' slots' places */
STUB void sub_3483E(uint16_t count, uint16_t first, uint16_t obj)
{
    TAKE(sub_3483E); ARG16(R_D7, count, sub_3483E); ARG16(R_A3, first, sub_3483E); ARG16(R_A5, obj, sub_3483E);
    replay_apply(c);
}
/* a falling piece of type $174 in the slot a0 ($2A85E) */
STUB void sub_2A85E(uint16_t slot) { TAKE(sub_2A85E); ARG16(R_A0, slot, sub_2A85E); replay_apply(c); }
/* a part's mapping by its angle from four (a1) ($34874) */
STUB void sub_34874(uint16_t slot, uint32_t maps, uint16_t obj)
{
    TAKE(sub_34874); ARG16(R_A0, slot, sub_34874); ARGADDR(R_A1, maps, sub_34874); ARG16(R_A5, obj, sub_34874);
    replay_apply(c);
}
/* a spark at (d5, d6) along the angle d4 ($E2F6), Z when a slot was found */
STUB int sub_0E2F6(uint16_t angle, uint16_t x, uint16_t y)
{
    TAKE_RET(sub_0E2F6, 0); ARG16(R_D4, angle, sub_0E2F6); ARG16(R_D5, x, sub_0E2F6); ARG16(R_D6, y, sub_0E2F6);
    replay_apply(c);
    return CCR_Z(c);
}
/* four sparks at (d5, d6) in the bucket d3 ($E28A) */
STUB void sub_0E28A(uint8_t bucket, uint16_t x, uint16_t y)
{
    TAKE(sub_0E28A); ARG8(R_D3, bucket, sub_0E28A); ARG16(R_D5, x, sub_0E28A); ARG16(R_D6, y, sub_0E28A);
    replay_apply(c);
}
