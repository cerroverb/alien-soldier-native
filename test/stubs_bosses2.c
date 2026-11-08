/* Recorded stand-ins for the routines src/bosses2*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

/* a routine of an object (a5) */
#define OBJ_STUB(name) STUB void name(uint16_t obj) { TAKE(name); ARG16(R_A5, obj, name); replay_apply(c); }

OBJ_STUB(sub_3FF46)
OBJ_STUB(sub_269E6)

STUB void sub_0F752(void) { TAKE(sub_0F752); replay_apply(c); }

/* the shared metasprite code at $343CE-$348DC, called by Wolf Garopa */
STUB void sub_343EE(uint32_t a0, uint32_t a1, uint32_t a2, uint16_t count, uint16_t a4)
{
    TAKE(sub_343EE); ARG32(R_A0, a0, sub_343EE); ARG32(R_A1, a1, sub_343EE); ARG32(R_A2, a2, sub_343EE);
    ARG16(R_D7, count, sub_343EE); ARG16(R_A4, a4, sub_343EE);
    replay_apply(c);
}
STUB void sub_343CE(uint16_t count) { TAKE(sub_343CE); ARG16(R_D7, count, sub_343CE); replay_apply(c); }
STUB void sub_348DC(uint16_t a0, uint16_t count)
{
    TAKE(sub_348DC); ARG16(R_A0, a0, sub_348DC); ARG16(R_D7, count, sub_348DC);
    replay_apply(c);
}
STUB void sub_34874(uint16_t a0, uint32_t table, uint16_t obj)
{
    TAKE(sub_34874); ARG16(R_A0, a0, sub_34874); ARG32(R_A1, table, sub_34874); ARG16(R_A5, obj, sub_34874);
    replay_apply(c);
}
/* a pickup in a free slot (Z when found, its slot in a0) */
STUB int sub_2A0D6(uint16_t *a0)
{
    TAKE_RET(sub_2A0D6, 0);
    replay_apply(c);
    *a0 = (uint16_t)c->regs_out[R_A0];
    return CCR_Z(c);
}

/* a piece of debris, and a pickup's kind, in a0 (Z-Leo's death and rise, never run) */
STUB void sub_2A85E(uint16_t a0) { TAKE(sub_2A85E); ARG16(R_A0, a0, sub_2A85E); replay_apply(c); }
STUB void sub_2A0BE(uint16_t a0) { TAKE(sub_2A0BE); ARG16(R_A0, a0, sub_2A0BE); replay_apply(c); }
