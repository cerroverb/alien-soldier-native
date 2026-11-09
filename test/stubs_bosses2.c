/* Recorded stand-ins for the routines src/bosses2*.c calls that are not ported yet (the pattern
 * of test/stubs.h). */
#include "game.h"
#include "stubs.h"

/* a routine of an object (a5) */
#define OBJ_STUB(name) STUB void name(uint16_t obj) { TAKE(name); ARG16(R_A5, obj, name); replay_apply(c); }

/* the shared metasprite code at $343CE-$348DC, called by Wolf Garopa */
/* the chunks drawn at Seven Force's end (the stage flow's, $EF4C) */
/* a DMA queued from a0 to VRAM d0 (form 3's scroll tiles, never run) */
STUB void sub_1B78C(uint16_t src, uint16_t vram, uint16_t cmd, uint32_t regs)
{
    TAKE(sub_1B78C);
    ARG16(R_A0, src, sub_1B78C); ARG16(R_D0, vram, sub_1B78C); ARG16(R_D3, cmd, sub_1B78C); ARG32(R_D4, regs, sub_1B78C);
    replay_apply(c);
}
