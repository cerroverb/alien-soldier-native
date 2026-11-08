/* The stars behind stages 8 to 11 (type $208, six of them from $D8E0) and the yacht the player
 * rides in stage 11 (type $1B8, in the slot at $DB20), it scrolls plane B, draws the columns
 * ahead, bobs on the water, steers after the pad, and wrecks when hit. Alien Soldier's
 * instructions, routine by routine. */
#include "game.h"

#define STARS 0xD8E0u               /* the six stars' slots */
#define HSCROLL 0xE400u             /* the H-scroll table's first word */
#define VSCROLL 0xEC00u             /* the V-scroll table's first word */
#define YACHT_WAKE 0x830Au          /* long, a speed the yacht raises to $C000 */
#define YACHT_FLASH 0x02F726u       /* the wreck's palette flash (FlashList) */

/* loc_2F53E, the star placed by the random seed, a fall of $8000-$FFFF (+$1C), x by the camera's
 * move since its +$48, y $80-$FF, the seed stepped */
static void star_place(uint16_t star)
{
    wr32(O(star, 0x1C), (uint32_t)(uint16_t)((rd16(v_random + 2) & 0x7FFF) + 0x8000));
    uint16_t x = (uint16_t)(rd8(v_random) + 0xA0);
    wr16(O(star, 0x10), (uint16_t)(x + (uint16_t)(rd16(v_camX) - rd16(O(star, 0x48)))));
    wr16(O(star, 0x14), (uint16_t)((rd8(v_random + 1) & 0x7F) + 0x80));
    Random();
}

/* $02F516. A star set up in `star`, type $208, a dot (+$A $FCFC), placed by star_place. */
void StarInit(uint16_t star)
{
    wr16(star, 0x208);
    wr16(O(star, 2), 0x8C80);
    wr16(O(star, 8), 0);
    wr16(O(star, 0xA), 0xFCFC);
    wr8(O(star, 0x20), 0x7C);
    wr16(O(star, 0x48), rd16(v_camX));
    wr16(O(star, 0xE), 0x44F5);
    star_place(star);
}

/* $02F504. The six stars set up. */
void StarsSpawn(void)
{
    for (uint16_t i = 0; i < 6; i++) StarInit((uint16_t)(STARS + 0x60 * i));
}

/* $02F580. Type $208, off the screen's sides or bottom, placed again, else drifting with half
 * the camera's move and twice v_scriptEndSpeed. */
void Star(uint16_t obj)
{
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x80) < 0 || (int16_t)(rd16(O(obj, 0x10)) - 0x1C0) >= 0
        || (int16_t)(rd16(O(obj, 0x14)) - 0x138) >= 0) {
        star_place(obj);
        return;
    }
    int16_t dx = (int16_t)(rd16(v_camX) - rd16(O(obj, 0x48))) >> 1;
    wr16(O(obj, 0x10), (uint16_t)(rd16(O(obj, 0x10)) - dx));
    wr16(O(obj, 0x48), rd16(v_camX));
    wr32(O(obj, 0x18), rd32(v_scriptEndSpeed) << 1);
}

/* ---- the yacht ---- */

/* $02F5C0. Type $1B8, plane B scrolled by its speed (+$54), then its state (the table at
 * $2F5D8 from $2F5E8). */
void Yacht(uint16_t obj)
{
    wr32(v_camBX, rd32(v_camBX) + rd32(O(obj, 0x54)));
    BossState(obj, 0x02F5D8, 0x02F5E8);
}

/* $02F5E8. Set up, one hit point, no speeds, the box $FFFC00F0, its start kept in +$4C. */
void YachtInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 2), 0x8D00);
    wr16(O(obj, 0x24), 1);
    wr16(O(obj, 0x50), 0);
    wr32(O(obj, 0x54), 0);
    wr16(O(obj, 0x58), 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr8(O(obj, 0x21), 0x20);
    wr16(O(obj, 0x46), 2);
    wr32(O(obj, 0x28), 0xFFFC00F0);
    wr16(O(obj, 0x4C), rd16(O(obj, 0x10)));
    wr16(O(obj, 0x4E), rd16(O(obj, 0x14)));
}

/* $02F62C. State 2, waiting. */
void YachtIdle(uint16_t obj)
{
    (void)obj;
}

/* $02F62E. State 4, a column of the map drawn $50 ahead each frame, 8 further each time, at
 * $90, the H-interrupt effect $38, plane A by columns, the spawn list off, state 6, music $8B. */
void YachtColumns(uint16_t obj)
{
    uint32_t cam = rd32(v_camX);
    wr16(v_camX, (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x50))));
    DrawColumnRight();
    wr32(v_camX, cam);
    wr16(O(obj, 0x50), (uint16_t)(rd16(O(obj, 0x50)) + 8));
    if ((int16_t)(rd16(O(obj, 0x50)) - 0x90) < 0) return;
    wr16(v_hintEffect, 0x38);
    wr8(v_scrollModeA, 3);
    set8(v_spawnList, 7);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    PlayMusic(0x8B);
}

/* loc_2F894, the scroll tables' first words from the yacht's position (x less $40, $30 less
 * y plus plane A's shake) */
static void yacht_scroll(uint16_t obj)
{
    wr16(HSCROLL, (uint16_t)(rd16(O(obj, 0x10)) - 0x40));
    wr16(VSCROLL, (uint16_t)((uint16_t)(0x30 - rd16(O(obj, 0x14))) + rd16(v_shakeA)));
}

/* loc_2F848, the x speed (+$18) towards 0 by $1800 */
static void yacht_slow(uint16_t obj)
{
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if (v < 0) {
        v += 0x1800;
        if (v >= 0) v = 0;
    } else {
        v -= 0x1800;
        if (v < 0) v = 0;
    }
    wr32(O(obj, 0x18), (uint32_t)v);
}

/* loc_2F7F6, leftwards, up to -3 a frame */
static void yacht_left(uint16_t obj)
{
    if ((int32_t)rd32(O(obj, 0x18)) < -0x30000) return;
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - 0x2000);
}

/* loc_2F81A, rightwards, up to 3 a frame */
static void yacht_right(uint16_t obj)
{
    if ((int32_t)rd32(O(obj, 0x18)) >= 0x30000) return;
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x2000);
}

/* $02F82E. The yacht back towards x $B0, slowed within $10 of it, else steered. */
void YachtCenter(uint16_t obj)
{
    int16_t d = (int16_t)(rd16(O(obj, 0x10)) - 0xB0);
    if (d < 0) {
        if (d >= -0x10) yacht_slow(obj);
        else yacht_right(obj);
    } else {
        if (d < 0x10) yacht_slow(obj);
        else yacht_left(obj);
    }
}

/* $02F7D6. Steered by the pad's left and right between x $70 and $100 (slowed past them),
 * centred while the player is dead or in action bit 0. */
void YachtSteer(uint16_t obj)
{
    if (rd16(v_playerDeath) || bit8(v_playerAction, 0)) { YachtCenter(obj); return; }
    if (bit8(v_padHeld, 2)) {
        if ((int16_t)(rd16(O(obj, 0x10)) - 0x70) < 0) yacht_slow(obj);
        else yacht_left(obj);
        return;
    }
    if (!bit8(v_padHeld, 3)) { YachtCenter(obj); return; }
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x100) >= 0) yacht_slow(obj);
    else yacht_right(obj);
}

/* $02F73E. Bobbing, +$58 0 rising (the y speed down by $2000 to -1 a frame) until y $12E,
 * else sinking (up by $2000 to 1) until y $13C, past each, the other way. */
void YachtBob(uint16_t obj)
{
    int32_t v = (int32_t)rd32(O(obj, 0x1C));
    if (!rd16(O(obj, 0x58))) {
        if ((int16_t)(rd16(O(obj, 0x14)) - 0x12E) < 0) { wr16(O(obj, 0x58), rd16(O(obj, 0x58)) ^ 2); return; }
        if (v < 0 && v < -0x10000) return;
        wr32(O(obj, 0x1C), (uint32_t)(v - 0x2000));
        return;
    }
    if ((int16_t)(rd16(O(obj, 0x14)) - 0x13C) >= 0) { wr16(O(obj, 0x58), rd16(O(obj, 0x58)) ^ 2); return; }
    if (v >= 0 && v >= 0x10000) return;
    wr32(O(obj, 0x1C), (uint32_t)(v + 0x2000));
}

/* $02F790. YACHT_WAKE up to $C000 by $100, v_scriptEndSpeed a quarter of the speed back
 * while the player is in action bit 5 or 0, else 0, the speed (+$54) up to $B0000 by $400. */
void YachtDrag(uint16_t obj)
{
    if ((int32_t)rd32(YACHT_WAKE) < 0xC000) wr32(YACHT_WAKE, rd32(YACHT_WAKE) + 0x100);
    wr32(v_scriptEndSpeed, 0);
    if (bit8(v_playerAction, 5) || bit8(v_playerAction, 0))
        wr32(v_scriptEndSpeed, (uint32_t)(-(int32_t)rd32(O(obj, 0x54)) >> 2));
    if ((int32_t)rd32(O(obj, 0x54)) < 0xB0000) wr32(O(obj, 0x54), rd32(O(obj, 0x54)) + 0x400);
}

/* $02F868. On odd frames, four cells of the wake drawn, one of two pictures by the frame's
 * bit 1. */
void YachtCells(uint16_t obj)
{
    (void)obj;
    if (!bit8(v_gameFrames + 1, 0)) return;
    if (!bit8(v_gameFrames + 1, 1)) { QueueCells4(0x4C705CA1); return; }
    QueueCells4(0x4C705B01);
}

/* $02F8B8. A piece of debris from the wreck (SpawnDebrisTimed), a falling effect, -3 a frame
 * up, at a random spot about the yacht, a random x speed. */
void YachtDebris(uint16_t obj)
{
    uint32_t a0, a1;
    if (!SpawnDebrisTimed(&a0, &a1)) return;
    uint16_t piece = (uint16_t)a0;
    SpawnEffect(piece, a1);
    wr8(O(piece, 0x20), 0);
    wr16(O(piece, 0x1C), 0xFFFD);
    wr16(O(piece, 0x1E), rd16(v_random + 2));
    uint16_t x = (uint16_t)((rd8(v_random) & 0x3F) - 0x10), y = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x18);
    wr16(O(piece, 0x10), (uint16_t)(x + rd16(O(obj, 0x10))));
    wr16(O(piece, 0x14), (uint16_t)(y + rd16(O(obj, 0x14))));
    wr32(O(piece, 0x18), (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
}

/* loc_2F67C, sinking, falling at 2.125 a frame, state 8 and its frame at once */
static void yacht_launch(uint16_t obj)
{
    wr16(O(obj, 0x58), 2);
    wr32(O(obj, 0x1C), 0x22000);
    wr16(O(obj, 4), 8);
    YachtRide(obj);
}

/* $02F672. State 6, sound $55, then yacht_launch. */
void YachtLaunch(uint16_t obj)
{
    QueueSoundUnless2(0x55);
    yacht_launch(obj);
}

/* loc_2F6DC, dragged, the wake drawn, the scroll */
static void yacht_jump_frame(uint16_t obj)
{
    YachtDrag(obj);
    YachtCells(obj);
    yacht_scroll(obj);
}

/* loc_2F6BC, a jump (state $A), -$11000 up then its frame */
static void yacht_jump(uint16_t obj)
{
    wr16(O(obj, 4), 0xA);
    wr32(O(obj, 0x1C), 0xFFFEF000);
    YachtJump(obj);
}

/* $02F690. State 8, riding. Hit (+$24 negative), the wreck (state $E). Bit 1 of +$5A (taken)
 * a jump, bit 0, state $C (a dip). Else bobbing, dragged, steered, the wake drawn, the scroll. */
void YachtRide(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x24)) < 0) {
        wr16(O(obj, 4), 0xE);
        YachtWreck(obj);
        return;
    }
    if (bit8(O(obj, 0x5A), 1)) { clr8(O(obj, 0x5A), 1); yacht_jump(obj); return; }
    if (bit8(O(obj, 0x5A), 0)) {
        clr8(O(obj, 0x5A), 0);
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 4));
        YachtDip(obj);
        return;
    }
    YachtBob(obj);
    YachtDrag(obj);
    YachtSteer(obj);
    YachtCells(obj);
    yacht_scroll(obj);
}

/* $02F6CA. State $A, the jump's fall, $210 a frame more, falling and at y $12C or lower, the
 * sinking (yacht_launch). */
void YachtJump(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x210);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 && (int16_t)(rd16(O(obj, 0x14)) - 0x12C) >= 0) {
        yacht_launch(obj);
        return;
    }
    yacht_jump_frame(obj);
}

/* $02F6EC. State $C, bit 1 of +$5A (taken) starts a jump, else dragged, the wake, the scroll. */
void YachtDip(uint16_t obj)
{
    if (bit8(O(obj, 0x5A), 1)) { clr8(O(obj, 0x5A), 1); yacht_jump(obj); return; }
    yacht_jump_frame(obj);
}

/* $02F706. State $E, wrecked, the palette flash, centred, debris, bobbing, dragged, the
 * scroll. */
void YachtWreck(uint16_t obj)
{
    FlashList(YACHT_FLASH);
    YachtCenter(obj);
    YachtDebris(obj);
    YachtBob(obj);
    YachtDrag(obj);
    yacht_scroll(obj);
}
