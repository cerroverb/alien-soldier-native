/* Xi-Tiger's entrance, the two figures that come before the boss (type $45C, the one that
 * jumps away to the left, type $460, the one that jumps in from the left as the scroll passes).
 * Alien Soldier's instructions, routine by routine. */
#include "game.h"

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0) */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* the art, its animation from the start */
static void art(uint16_t obj, uint32_t a)
{
    wr32(O(obj, 8), a);
    wr16(O(obj, 0xC), 0);
}

/* in the air, falling $4000 a frame, 1 once it stands on the ground (going down) */
static int landed(uint16_t obj)
{
    if (!bit8(O(obj, 0x1C), 7)) {
        TerrainDown(obj);
        if (bit8(O(obj, 6), 0)) return 1;
    }
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    return 0;
}

/* $02EF32. Type $45C, by +4 (the table at $2EF42). */
void TigerFigure(uint16_t obj)
{
    wr16(O(obj, 6), 0);
    jump_rel(0x02EF42u, rd16(O(obj, 4)), obj);
}

/* $02EF4E. Set up at x $100 facing left, standing $80 frames. */
void TigerFigureStart(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x80);
    TigerFigureInit(obj);
    set8(O(obj, 0xE), 3);
    wr16(O(obj, 0x10), 0x100);
    TigerFigureFloor(obj);
    art(obj, 0xEBD32);
}

/* $02EF7E. The figures' colours (the list at $C1C2), look and boxes. */
void TigerFigureInit(uint16_t obj)
{
    uint32_t copy;
    LoadColours(0x00C1C2u, &copy);
    wr16(O(obj, 2), 0xCD00);
    wr16(O(obj, 0xE), 0xE400);
    wr32(O(obj, 0x2C), 0xF010F808);
    wr32(O(obj, 0x28), 0xF010F808);
    wr8(O(obj, 0x21), 0xC0);
    wr8(O(obj, 0x23), 0x10);
    wr8(O(obj, 0x20), 0x60);
}

/* $02EFBA. On the floor, the camera's y + $A8. */
void TigerFigureFloor(uint16_t obj)
{
    wr16(O(obj, 0x14), rd16(v_camY));
    wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) + 0xA8));
}

/* $02EFC8. Standing, then crouching $10 frames. */
void TigerFigureStand(uint16_t obj)
{
    TigerFigureFloor(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    art(obj, 0xEBD5C);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02EFEA. Crouching, then a jump up $60000, 4 a frame to the left. */
void TigerFigureCrouch(uint16_t obj)
{
    TigerFigureFloor(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    art(obj, 0xEBD32);
    wr32(O(obj, 0x1C), 0xFFFA0000);
    wr16(O(obj, 0x18), 0xFFFC);
    wr16(O(obj, 0x48), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02F01A. 4 frames, then the jump's art. */
void TigerFigureLeap(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    art(obj, 0xEBD7A);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02F032. In the air, landed, still, $80 frames. */
void TigerFigureAir(uint16_t obj)
{
    if (!landed(obj)) return;
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, 0x48), 0x80);
    art(obj, 0xEBD32);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02F06E. Then freed ($1000), the player's input given back (v_inputScript 0), the colours
 * of the list at $C1A2. */
void TigerFigureEnd(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 2), 0x1000);
    wr16(v_inputScript, 0);
    uint32_t copy;
    LoadColours(0x00C1A2u, &copy);
}

/* $02F08C. Type $460, by +4 (the table at $2F09C). */
void TigerFigure2(uint16_t obj)
{
    wr16(O(obj, 6), 0);
    jump_rel(0x02F09Cu, rd16(O(obj, 4)), obj);
}

/* $02F0A8. Set up at x $60 under the floor. */
void TigerFigure2Start(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    TigerFigureInit(obj);
    TigerFigure2Floor(obj);
    wr16(O(obj, 0x10), 0x60);
}

/* $02F0BC. The camera's y + $128. */
void TigerFigure2Floor(uint16_t obj)
{
    wr16(O(obj, 0x14), rd16(v_camY));
    wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) + 0x128));
}

/* $02F0CA. Waiting for plane B's x to go negative, then a jump up $60000, 2 a frame right. */
void TigerFigure2Wait(uint16_t obj)
{
    wr16(O(obj, 0x10), 0x60);
    TigerFigure2Floor(obj);
    if ((int16_t)rd16(v_camBX) >= 0) return;
    wr32(O(obj, 0x1C), 0xFFFA0000);
    wr16(O(obj, 0x18), 2);
    wr32(O(obj, 8), 0xEBD7A);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02F0F6. In the air, landed, crouching $10 frames. */
void TigerFigure2Air(uint16_t obj)
{
    if (!landed(obj)) return;
    wr32(O(obj, 0x18), 0);
    art(obj, 0xEBD5C);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02F132. Crouching, then standing $20 frames, sound $20. */
void TigerFigure2Crouch(uint16_t obj)
{
    TigerFigure2Floor(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    art(obj, 0xEBD32);
    wr16(O(obj, 0x48), 0x20);
    wr16(O(obj, 0x4A), 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    QueueSoundUnless2(0x20);
}

/* $02F162. Two more arts (the table at $2F194), 4 frames apart. */
void TigerFigure2Pose(uint16_t obj)
{
    TigerFigure2Floor(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    art(obj, rom32(0x02F194u + (uint32_t)(int32_t)(int16_t)(uint16_t)(rd16(O(obj, 0x4A)) << 2)));
    wr16(O(obj, 0x48), 4);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
    if (rd16(O(obj, 0x4A)) == 2) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02F19C. Standing on. */
void TigerFigure2Stay(uint16_t obj)
{
    TigerFigure2Floor(obj);
}
