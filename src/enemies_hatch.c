/* The hatches in the scenery that open to drop a soldier (the object types $78, $AC, $B0,
 * $BC, $C0, $C8-$E0, $FC, $10C, $110 and $130 run HatchEven, $100 HatchOdd), drawn into the
 * plane as blocks of tiles, every other frame. Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define HATCH_FRAMES 0x02F4FAu   /* the block's tile words by the opening (+$4C) */

/* the block's tiles for the opening, drawn by columns (the descriptor at +$50) */
static void hatch_draw(uint16_t obj)
{
    wr16(O(obj, 0x56), rom16(HATCH_FRAMES + (uint32_t)(int32_t)(int16_t)rd16(O(obj, 0x4C))));
    DrawChunksByColumn((uint32_t)(int32_t)(int16_t)obj + 0x50);
}

/* the frames the hatch works on (+$48 0), by `odd`, past x $70 to the left it is closed (state
 * 4) unless just set up or closed, then its state (the table at $2F3DA from $2F3E6) */
static void hatch(uint16_t obj, uint16_t odd)
{
    wr16(O(obj, 0x48), (uint16_t)((rd16(v_gameFrames) & 1) ^ odd));
    uint16_t state = rd16(O(obj, 4));
    if (state && state != 4 && (int16_t)(rd16(O(obj, 0x10)) - 0x70) < 0) wr16(O(obj, 4), 4);
    call_object(0x02F3E6u + (uint32_t)(int32_t)(int16_t)rom16(0x02F3DAu + (uint32_t)(int32_t)(int16_t)rd16(O(obj, 4))), obj);
}

/* $02F396. The hatch working on even frames. */
void HatchEven(uint16_t obj)
{
    hatch(obj, 0);
}

/* $02F39A. On odd frames. */
void HatchOdd(uint16_t obj)
{
    hatch(obj, 1);
}

/* $02F3E6. Set up, $21 frames, 5 openings, the block's place by +$5E (the table at $2F41A). */
void HatchStart(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 2), 0x100);
    wr16(O(obj, 0x4A), 0x20);
    wr16(O(obj, 0x4E), 5);
    wr16(O(obj, 0x50), rom16(0x02F41Au + (uint32_t)(int32_t)(int16_t)rd16(O(obj, 0x5E))));
    wr16(O(obj, 0x52), 0x4000);
    wr8(O(obj, 0x54), 0);
    wr8(O(obj, 0x55), 1);
}

/* $02F42A. Left of x $1A8, after its wait, opening (state 6), a soldier jumping out (type $2B0,
 * +$5F $B, 8 below) from the slots at $C680, sound $45. */
void HatchWait(uint16_t obj)
{
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x1A8) >= 0) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) >= 0) return;
    wr16(O(obj, 4), 6);
    uint16_t slot, type;
    if (!FreeSlotC680(&slot, &type)) return;
    wr16(slot, 0x2B0);
    wr8(O(slot, 0x5F), 0xB);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) + 8));
    QueueSoundUnless2(0x45);
}

/* the hatch done, freed, closed, drawn on its frames */
static void hatch_done(uint16_t obj)
{
    set8(O(obj, 2), 4);
    wr16(O(obj, 0x4C), 0);
    if (rd16(O(obj, 0x48))) return;
    hatch_draw(obj);
}

/* $02F46C. State 6, opening, a step each of its frames, open, $21 frames (state 8). */
void HatchOpen(uint16_t obj)
{
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + 2));
    if (rd16(O(obj, 0x4C)) == 8) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x4A), 0x20);
    }
    hatch_draw(obj);
}

/* $02F48E. State 8, open. */
void HatchOpenWait(uint16_t obj)
{
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) < 0) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02F49A. State $A, closing, closed, the next opening after $40 to $BF frames, or after the
 * fifth, done. */
void HatchClose(uint16_t obj)
{
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) - 2));
    if (rd16(O(obj, 0x4C))) { hatch_draw(obj); return; }
    wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 1));
    if ((int16_t)rd16(O(obj, 0x4E)) < 0) { hatch_done(obj); return; }
    wr16(O(obj, 4), 2);
    wr16(O(obj, 0x4A), (uint16_t)((rd16(v_random) & 0x7F) + 0x40));
    hatch_draw(obj);
}

/* $02F4C8. State 4, closed for good, on its frame. */
void HatchShut(uint16_t obj)
{
    if (rd16(O(obj, 0x48))) return;
    hatch_done(obj);
}
