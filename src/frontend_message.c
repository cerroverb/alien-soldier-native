/* The messages' dispatcher, the routine of the state at $FF80C2 (the words at $A9A2, offsets
 * from $AA02), run each frame of a stage, its states are in src/ui_message.c. Alien Soldier's
 * own code. */
#include "game.h"

#define MSG_STATE 0x80C2u                /* word, the message's routine, an index times 2 */
#define STATES 0x00A9A2u                 /* the states' routines, words, from $AA02 */
#define STATE_BASE 0x00AA02u

/* $00A970. The message's state (unless the frame is frozen or there is none), first, unless
 * bit 0 of $FF80A8, the buttons A, B, C pressed this frame into $FF8310. */
void MessageDispatch(void)
{
    if ((int8_t)rd8(v_paletteOff) < 0) return;
    if (!rd16(MSG_STATE)) return;
    if (!bit8(0x80A8, 0)) wr8(0x8310, rd8(v_padPressed) & 0x70);
    call68k(STATE_BASE + (uint32_t)(int16_t)rom16(STATES + rd16(MSG_STATE)));
}

/* $00AA02. The next state. */
void MessageNext(void)
{
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
}

/* $00AA08. No message. */
void MessageEnd(void)
{
    wr16(MSG_STATE, 0);
}

/* $00AA0E. The next state (as $AA02). */
void MessageNext2(void)
{
    wr16(MSG_STATE, (uint16_t)(rd16(MSG_STATE) + 2));
}
