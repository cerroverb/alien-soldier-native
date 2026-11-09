/* Recorded stand-ins for the routines src/bosses2*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

/* a routine of an object (a5) */
#define OBJ_STUB(name) STUB void name(uint16_t obj) { TAKE(name); ARG16(R_A5, obj, name); replay_apply(c); }

/* its object ($C680) in a0 */
STUB uint16_t sub_269E6(uint16_t obj) { TAKE_RET(sub_269E6, 0); ARG16(R_A5, obj, sub_269E6); replay_apply(c); return (uint16_t)c->regs_out[R_A0]; }

STUB void sub_0F752(void) { TAKE(sub_0F752); replay_apply(c); }

/* the shared metasprite code at $343CE-$348DC, called by Wolf Garopa */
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

/* the chunks drawn at Seven Force's end (the stage flow's, $EF4C) */
STUB void sub_0EF4C(void) { TAKE(sub_0EF4C); replay_apply(c); }

/* a DMA queued from a0 to VRAM d0 (form 3's scroll tiles, never run) */
STUB void sub_1B78C(uint16_t src, uint16_t vram, uint16_t cmd, uint32_t regs)
{
    TAKE(sub_1B78C);
    ARG16(R_A0, src, sub_1B78C); ARG16(R_D0, vram, sub_1B78C); ARG16(R_D3, cmd, sub_1B78C); ARG32(R_D4, regs, sub_1B78C);
    replay_apply(c);
}
