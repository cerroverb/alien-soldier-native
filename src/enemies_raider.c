/* The raider of stage 11 (type $368), waits for the camera at x $17A0 with no type $36C object
 * left, drops in, stands, leaps onto the yacht (the slot at $DB20), lets the stage go on, rides
 * firing every $40 frames, and sinks at the end. Alien Soldier's instructions, routine by
 * routine. */
#include "game.h"

#define YACHT_SLOT 0xDB20u          /* the yacht's object */
#define GAME_FLAG 0xA209u           /* byte, bit 0 set by the game over screen */

/* the object's frame, its art, from frame 0 */
static void raider_art(uint16_t obj, uint32_t art)
{
    wr32(O(obj, 8), art);
    wr16(O(obj, 0xC), 0);
}

/* $02F90E. Type $368, its state (the table at $2F91E from $2F93E). */
void Raider(uint16_t obj)
{
    BossState(obj, 0x02F91E, 0x02F93E);
}

/* $02F93E. Set up, $800 hit points, the box $F60AF40C, at y $120, state 4 at once. */
void RaiderInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 4));
    wr16(O(obj, 2), 0xED00);
    wr16(O(obj, 0xE), 0x8000);
    raider_art(obj, 0x1A0F76);
    wr8(O(obj, 0x20), 0x3C);
    wr16(O(obj, 0x24), 0x800);
    wr8(O(obj, 0x21), 0x80);
    wr32(O(obj, 0x28), 0xF60AF40C);
    wr16(O(obj, 0x14), 0x120);
    RaiderWait(obj);
}

/* loc_2FB88, every $40 frames, sound $2C and a shot (type $188, $18 frames) from $10 above,
 * aimed 4 steps behind the raider's own direction */
static void raider_fire(uint16_t obj)
{
    if (rd16(v_gameFrames) & 0x3F) return;
    QueueSoundUnless2(0x2C);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x188);
    wr16(O(slot, 2), 0x8500);
    wr16(O(slot, 0xE), 0xC168);
    wr16(O(slot, 8), 0xD00);
    wr16(O(slot, 0xA), 0xF0F8);
    wr8(O(slot, 0x20), rd8(O(obj, 0x20)));
    wr8(O(slot, 0x20), (uint8_t)(rd8(O(slot, 0x20)) - 4));
    wr16(O(slot, 0x1C), 0xFFFF);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) - 0x10));
    wr16(O(slot, 0x48), 0x18);
}

/* $02F97A. State 4, once the camera is at x $17A0 and no object of type $36C is left in
 * $C620-$DB20, the stage timer stopped, $40 frames (state 6). Before, firing while alive,
 * dead, state 2 with the timer running. */
void RaiderWait(uint16_t obj)
{
    if ((int16_t)(rd16(v_camX) - 0x17A0) >= 0) {
        uint16_t o = 0xC620;
        for (; (int16_t)(o - YACHT_SLOT) < 0; o = O(o, 0x60)) {
            if (rd16(o) == 0x36C) break;
        }
        if ((int16_t)(o - YACHT_SLOT) >= 0) {
            set8(v_timerStop, 0);
            wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
            wr16(O(obj, 0x48), 0x40);
            raider_art(obj, 0x1A0F62);
            wr8(O(obj, 0x21), 0);
            return;
        }
    }
    if ((int16_t)rd16(O(obj, 0x24)) >= 0) { raider_fire(obj); return; }
    wr8(O(obj, 0x21), 0);
    wr16(O(obj, 4), 2);
    raider_art(obj, 0x1A0FD2);
    clr8(v_timerStop, 0);
}

/* $02F9E0. State 2, nothing. */
void RaiderDone(uint16_t obj)
{
    (void)obj;
}

/* $02F9E2. State 6, after +$48 frames, falling from -2.5 a frame (state 8). */
void RaiderCount(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr32(O(obj, 0x1C), 0xFFFD8000);
    raider_art(obj, 0x1A0EB6);
    RaiderFall(obj);
}

/* loc_2FA8E, the leap (state $10), the player's direction, -$B000 x, -6 y */
static void raider_leap(uint16_t obj)
{
    wr16(O(obj, 4), 0x10);
    raider_art(obj, 0x1A0EDE);
    wr8(O(obj, 0x20), rd8(PLAYER_OBJ + 0x20));
    wr32(O(obj, 0x18), 0xFFFF5000);
    wr32(O(obj, 0x1C), 0xFFFA0000);
    RaiderLeap(obj);
}

/* $02FA00. State 8, falling, $3800 a frame more, down at y $120 and lower, landed there, $20
 * frames (state $A), or the leap at once after a game over (GAME_FLAG). */
void RaiderFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x3800);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0) return;
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x120) < 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x20);
    wr16(O(obj, 0x14), 0x120);
    wr32(O(obj, 0x1C), 0);
    raider_art(obj, 0x1A0FA6);
    if (bit8(GAME_FLAG, 0)) raider_leap(obj);
}

/* $02FC0E. Facing the player (+$E bit 3, the player to the left). */
void RaiderFace(uint16_t obj)
{
    clr8(O(obj, 0xE), 3);
    if ((int16_t)(rd16(PLAYER_OBJ + 0x10) - rd16(O(obj, 0x10))) < 0) set8(O(obj, 0xE), 3);
}

/* $02FA3E. State $A, landed, facing the player, then standing $A0 frames (state $C). */
void RaiderLand(uint16_t obj)
{
    RaiderFace(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0xA0);
    raider_art(obj, 0x1A0F8A);
    RaiderStand(obj);
}

/* $02FA5E. State $C, standing, facing the player, then crouched facing right, $40 frames
 * (state $E). */
void RaiderStand(uint16_t obj)
{
    RaiderFace(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    clr8(O(obj, 0xE), 3);
    wr16(O(obj, 0x48), 0x40);
    raider_art(obj, 0x1A0FB2);
    RaiderCrouch(obj);
}

/* $02FA86. State $E, crouched, then the leap. */
void RaiderCrouch(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    raider_leap(obj);
}

/* $02FAB6. State $10, the leap, $4000 a frame more, falling, +$E bit 7 off, at 5.25 a frame
 * down, onto the yacht (state $12, $20 frames, +2 $E000). */
void RaiderLeap(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0) return;
    clr8(O(obj, 0xE), 7);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0x54000) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x20);
    wr16(O(obj, 2), 0xE000);
    RaiderBoard(obj);
}

/* $02FBEA. On the yacht, facing left, $44 right of it and $27 above. */
void RaiderOnYacht(uint16_t obj)
{
    set8(O(obj, 0xE), 3);
    wr16(O(obj, 0x10), (uint16_t)(rd16(YACHT_SLOT + 0x10) + 0x44));
    wr16(O(obj, 0x14), (uint16_t)(rd16(YACHT_SLOT + 0x14) - 0x27));
}

/* $02FAE4. State $12, on the yacht $20 frames, then $20 more (state $14), sound $18. */
void RaiderBoard(uint16_t obj)
{
    RaiderOnYacht(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x20);
    raider_art(obj, 0x1A0EDE);
    QueueSoundUnless2(0x18);
}

/* $02FB10. State $14, on the yacht, then state $16, the stage's step and the yacht's state on
 * by 2, $F targets, the timer running. */
void RaiderSettle(uint16_t obj)
{
    RaiderOnYacht(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    raider_art(obj, 0x1A0ED2);
    wr16(v_stageStep, (uint16_t)(rd16(v_stageStep) + 2));
    wr16(YACHT_SLOT + 4, (uint16_t)(rd16(YACHT_SLOT + 4) + 2));
    wr16(v_targets, 0xF);
    clr8(v_timerStop, 0);
    wr32(O(obj, 8), 0x1A0EB6);
}

/* $02FB4A. State $16, riding the yacht in the player's direction. */
void RaiderRide(uint16_t obj)
{
    wr8(O(obj, 0x20), rd8(PLAYER_OBJ + 0x20));
    RaiderOnYacht(obj);
}

/* $02FB54. State $18, the firing pose, then state $1A at once. */
void RaiderAim(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    raider_art(obj, 0x1A0EDE);
    RaiderFire(obj);
}

/* $02FB64. State $1A, firing every $40 frames. */
void RaiderFire(uint16_t obj)
{
    raider_fire(obj);
}

/* $02FB68. State $1C, the sinking pose (+2 $EE00), then state $1E at once. */
void RaiderDrown(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    raider_art(obj, 0x1A0FD6);
    wr16(O(obj, 2), 0xEE00);
    RaiderSink(obj);
}

/* $02FB7E. State $1E, sinking, $2000 a frame faster. */
void RaiderSink(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
}
