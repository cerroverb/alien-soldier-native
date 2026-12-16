/* The cutscenes and their raster effects, the shockwave an end-of-stage object (types $354 and
 * $150 in slot $C680) spreads over plane B through the H-interrupt's scroll tables, the tiles
 * a stage's art is scaled into column by column, and the ship between the stages (modes $68 and
 * $6C, the ship flies in over a perspective floor, lands, the player walks out). Alien Soldier's
 * own code. */
#include "game.h"

#define CUT_SLOT 0xC680u                 /* the slot the cutscenes' object takes */

/* the raster effect's words */
#define RASTER_STATE   0x807Au           /* word, RasterEffect's state, an index times 2 */
#define RASTER_COUNT   0x807Cu           /* word, the shockwave's radius (counts up to $7F) */
#define RASTER_X       0x807Eu           /* word, the shockwave's centre x */
#define RASTER_Y       0x8080u           /* word, its y */
#define RASTER_SPAN    0x8082u           /* word, the wave's extent (the never-run effects') */
#define RASTER_SPEED   0x80A0u           /* long, the wave's spread, divided by the radius */
#define WAVE_CURVE     0x026FBCu         /* words, the wave's shape, read backwards from here */
#define WAVE_COLOURS   0x026E8Cu         /* 16 words, the flash's colours by the radius */
#define WAVE_MASKS     0x02740Eu         /* 8 longs, then 8 longs, the pattern's masks by the radius */
#define PATTERN        0x9400u           /* $60 bytes, the shockwave's tile pattern, sent to VRAM $B3A0 */
#define WAVE_BUFFER    0x9800u           /* the wave's rows, $9500 their copy, $9600, $9A00 the scroll words */
#define VDP_REG_B      (v_vdpRegs + 0x17)/* byte, register $B's mirror (the scroll modes) */

/* the ship cutscene's words */
#define SHIP_STATE     0x8128u           /* word, the state, an index times 2 (the table at $1E912) */
#define SHIP_PHASE     0x812Au           /* word, the bob's phase, then the walk's frames */
#define SHIP_PHASE_ADD 0x812Cu           /* long, added to the phase a frame (its high word) */
#define SHIP_TIMER     0x8130u           /* word, a wait, then the walk's step */
#define SHIP_TINT      0x8132u           /* word, the tint's level */
#define SHIP_GROUND    0x8134u           /* word, the ground's scroll phase */
#define SHIP_LIFT      0x8136u           /* word, the sprites' lift (negative, up) */
#define FLOOR_STEP     0x9F08u           /* long, the floor's scale step a column (16.16) */
#define FLOOR_STEP_NOW 0x9F0Cu           /* long, its copy for the frame */
#define FLOOR_CENTRE   0x9F10u           /* word, the scroll table's centre offset */
#define FLOOR_ROWS     0x9F12u           /* word, the floor's rows less one */
#define FLOOR_SHIFT    0x9F14u           /* word, added to the floor's scroll words */
#define SHIP_SPRITES   0xA100u           /* the sprite list built a frame */
#define SHIP_DOOR_X    0xE3BAu           /* word, the door's position (0 shut) */
#define SHIP_DOOR_Y    0xE3BCu
#define SHIP_SCROLL    0xE402u           /* the ground's line scroll words (every 4 bytes) */
#define SHIP_PALETTE   0xE322u           /* the ship's colours in the palette */
#define SINE_TABLE     0x01B494u         /* words, the sine, by an even index */
#define SHIP_FLAME     0x01ED28u         /* 2 x 3 words, the flame's colours, by the frame */
#define CUT_VARIANT    0xA29Cu           /* word, the cutscene's variant, an index times 2 */
#define GAME_FLAG      0xA209u           /* byte, bit 0 set by the game over screen */
#define SHIP_HUD_DELAY 0x814Cu           /* word, cleared when the ship is done */

/* ---- the objects that run the shockwave ---- */

/* $02690E. A type $354 object in slot $C680 at the object's place, state 0. */
void Object354At(uint16_t obj)
{
    wr16(CUT_SLOT, 0x354);
    wr16(CUT_SLOT + 4, 0);
    wr16(CUT_SLOT + 0x10, rd16((uint16_t)(obj + 0x10)));
    wr16(CUT_SLOT + 0x14, rd16((uint16_t)(obj + 0x14)));
}

/* $0269E6. A type $150 object in slot $C680 at the object's place, state 0, the slot returned. */
uint16_t Object150At(uint16_t obj)
{
    wr16(CUT_SLOT, 0x150);
    wr16(CUT_SLOT + 4, 0);
    wr16(CUT_SLOT + 0x10, rd16((uint16_t)(obj + 0x10)));
    wr16(CUT_SLOT + 0x14, rd16((uint16_t)(obj + 0x14)));
    return CUT_SLOT;
}

/* $027376. The pattern ($60 bytes at $FF9400) queued for DMA to VRAM $B3A0. */
void QueueShockwavePattern(void)
{
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, 0x82);
    q -= 2; wr16(q, 0x73A0);
    q -= 2; wr16(q, 0x9500);
    q -= 2; wr16(q, 0x96CA);
    q -= 4; wr32(q, 0x8F02977Fu);
    q -= 4; wr32(q, 0x94009330u);
    wr16(v_dmaQueue, q);
}

/* $0272A8. The wave's extent 0, the pattern cleared and queued. */
void ShockwavePatternClear(void)
{
    wr16(RASTER_SPAN, 0);
    for (uint16_t k = 0; k < 0x60; k += 4) wr32((uint16_t)(PATTERN + k), 0);
    QueueShockwavePattern();
}

/* $0272BE. Type $150's pattern, four rows of $EEEE, a row of 0 and of $EEEE0000, two of $EEEE,
 * three of 0, one of $EEEE0000, queued. Leaves d2 $EEEEEEEE as the 68k does. */
void ShockwavePattern150(void)
{
    uint16_t at = PATTERN;
    for (int k = 0; k < 4; k++) {
        wr32(at, 0xEEEEEEEEu); at += 4;
        wr32(at, 0xEEEEEEEEu); at += 4;
    }
    wr32(at, 0); at += 4;
    wr32(at, 0); at += 4;
    wr32(at, 0xEEEE0000u); at += 4;
    wr32(at, 0xEEEE0000u); at += 4;
    wr32(at, 0xEEEEEEEEu); at += 4;
    wr32(at, 0xEEEEEEEEu); at += 4;
    wr32(at, 0xEEEEEEEEu); at += 4;
    wr32(at, 0xEEEEEEEEu); at += 4;
    for (int k = 0; k < 3; k++) {
        wr32(at, 0); at += 4;
        wr32(at, 0); at += 4;
    }
    wr32(at, 0xEEEE0000u); at += 4;
    wr32(at, 0xEEEE0000u);
    reg_d2 = 0xEEEEEEEEu;
    QueueShockwavePattern();
}

/* $027302. Type $354's pattern, 8 longs of $EEEE, 4 of 0, 4 of $EEEE, 8 of 0, queued. Leaves
 * d2 $EEEEEEEE as the 68k does. */
void ShockwavePattern354(void)
{
    uint16_t at = PATTERN;
    for (int k = 0; k < 8; k++, at += 4) wr32(at, 0xEEEEEEEEu);
    for (int k = 0; k < 4; k++, at += 4) wr32(at, 0);
    for (int k = 0; k < 4; k++, at += 4) wr32(at, 0xEEEEEEEEu);
    for (int k = 0; k < 8; k++, at += 4) wr32(at, 0);
    reg_d2 = 0xEEEEEEEEu;
    QueueShockwavePattern();
}

/* $0273BC. The pattern's three rows of 8 longs masked, the odd longs by the first mask of the
 * radius (the table at $2740E by the radius / 4, 8 longs), the even by the second, queued. */
void ShockwavePatternMask(void)
{
    uint16_t i = (uint16_t)(((int16_t)rd16(RASTER_COUNT) >> 2) & 0x1C);
    uint32_t m0 = rom32(WAVE_MASKS + i), m1 = rom32(WAVE_MASKS + 0x20 + i);
    uint16_t a0 = PATTERN, a1 = PATTERN + 0x20, a2 = PATTERN + 0x40;
    for (int k = 3; k >= 0; k--) {
        uint32_t d2 = rd32(a0) & m0, d3 = rd32(a1) & m0, d4 = rd32(a2) & m0;
        wr32(a0, d2); a0 += 4;
        wr32(a1, d3); a1 += 4;
        wr32(a2, d4); a2 += 4;
        d2 = rd32(a0) & m1; d3 = rd32(a1) & m1; d4 = rd32(a2) & m1;
        wr32(a0, d2); a0 += 4;
        wr32(a1, d3); a1 += 4;
        wr32(a2, d4); a2 += 4;
        reg_d2 = d2;
    }
    QueueShockwavePattern();
}

/* $026E4C. The flash, palette entries $E37C and $E3FC set from the radius less $40 (the table
 * at $26E8C by half of it, under $40, $EEE, or $8CE on the even frames when the random
 * number's bit 0 is clear). */
void ShockwaveFlash(void)
{
    uint16_t d0 = (uint16_t)(rd16(RASTER_COUNT) - 0x40);
    if ((int16_t)d0 < 0) {
        d0 = 0xEEE;
        if (!bit8(0xA001, 0) && !bit8(v_random, 0)) d0 = 0x8CE;
    } else {
        d0 = rom16(WAVE_COLOURS + (uint16_t)(((int16_t)d0 >> 1) & 0x1E));
    }
    wr16(0xE37C + 0x80, d0);
    wr16(0xE37C, d0);
}

/* $026ACE. The shockwave over, the raster effect, the H-interrupt effect and the scroll layout
 * 0, the object deleted, plane B's scroll mode 4, the pattern cleared. */
void ShockwaveEnd(uint16_t obj)
{
    wr16(RASTER_STATE, 0);
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0);
    set8((uint16_t)(obj + 2), 4);
    wr8(v_scrollModeB, 4);
    ShockwavePatternClear();
}

/* $026942. Type $354's state 0, state 2, flags $100, plane B's scroll mode 4, the shots'
 * priority 0, the pattern cleared. */
void Shockwave354Init(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), 2);
    wr16((uint16_t)(obj + 2), 0x100);
    wr8(v_scrollModeB, 4);
    wr16(v_shotPriority, 0);
    ShockwavePatternClear();
}

/* $02695C. State 2, the commands at $26976. */
void Shockwave354Load(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    RunCommands(0x026976u);
}

/* $026980. State 4, plane B's scroll mode 3, layout $14, the H-interrupt effect 4, register
 * $B 3, the radius 0, the raster effect's state 8, sound $CA. */
void Shockwave354Start(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    wr8(v_scrollModeB, 3);
    wr16(v_scrollLayout, 0x14);
    wr16(v_hintEffect, 4);
    wr16(v_hintState, 0);
    wr8((uint16_t)VDP_REG_B, 3);
    wr16(RASTER_COUNT, 0);
    wr16(RASTER_STATE, 8);
    QueueSoundUnless2(0xCA);
}

/* $0269C4. State 8, the flash, the centre at the object, the radius up 3 a frame, the pattern
 * masked until $7F, then over. */
void Shockwave354Wave(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.w, move.w, move.w, addq.w, cmpi.w, bmi.w
     * (into the mask, or bra.w to the end), the fit of 1,174 held the mask, charged as its own */
    cpu_charge_insn(18);
    ShockwaveFlash();
    wr16(RASTER_X, rd16((uint16_t)(obj + 0x10)));
    wr16(RASTER_Y, rd16((uint16_t)(obj + 0x14)));
    wr16(RASTER_COUNT, (uint16_t)(rd16(RASTER_COUNT) + 3));
    int more = (int16_t)(rd16(RASTER_COUNT) - 0x7F) < 0;
    cpu_charge_insn(20 + 20 + 16 + 16 + (more ? 10 : 12 + 10));
    if (more) ShockwavePatternMask();
    else ShockwaveEnd(obj);
}

/* $0269B4. State 6, the spread $18000, the pattern, then state 8's frame. */
void Shockwave354Run(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    wr32(RASTER_SPEED, 0x18000u);
    ShockwavePattern354();
    Shockwave354Wave(obj);
}

/* $026928. Type $354, its state (the words at $26938, from $26942). */
void Shockwave354(uint16_t obj)
{
    switch (rd16((uint16_t)(obj + 4))) {
    case 0: Shockwave354Init(obj); break;
    case 2: Shockwave354Load(obj); break;
    case 4: Shockwave354Start(obj); break;
    case 6: Shockwave354Run(obj); break;
    case 8: Shockwave354Wave(obj); break;
    default: call_object(0x026942u + (uint32_t)(int16_t)rom16(0x026938u + rd16((uint16_t)(obj + 4))), obj);
    }
}

/* $026A1A. Type $150's state 0, as type $354's. */
void Shockwave150Init(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), 2);
    wr16((uint16_t)(obj + 2), 0x100);
    wr8(v_scrollModeB, 4);
    wr16(v_shotPriority, 0);
    ShockwavePatternClear();
}

/* $026A34. State 2, the commands at $26A4E. */
void Shockwave150Load(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    RunCommands(0x026A4Eu);
}

/* $026A58. State 4, plane B's scroll mode 3, layout 4, the H-interrupt effect $10, register
 * $B 3, the radius 0, sound $CA, the raster effect's state 2. */
void Shockwave150Start(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    wr8(v_scrollModeB, 3);
    wr16(v_scrollLayout, 4);
    wr16(v_hintEffect, 0x10);
    wr16(v_hintState, 0);
    wr8((uint16_t)VDP_REG_B, 3);
    wr16(RASTER_COUNT, 0);
    QueueSoundUnless2(0xCA);
    wr16(RASTER_STATE, 2);
}

/* $026A9E. State 8, the flash, the centre at the object, the spread less $3C0, the radius up
 * 1 or 2 by the frame, the pattern masked until $7F, then over. */
void Shockwave150Wave(uint16_t obj)
{
    /* charged by instruction (the 68000's times), bsr.w, move.w, move.w, subi.l, move.w, andi.w,
     * addq.w, add.w, cmpi.w, bmi.w (into the mask, or on into the end), the fit of 1,288 held the
     * mask, which is charged as its own */
    cpu_charge_insn(18);
    ShockwaveFlash();
    wr16(RASTER_X, rd16((uint16_t)(obj + 0x10)));
    wr16(RASTER_Y, rd16((uint16_t)(obj + 0x14)));
    wr32(RASTER_SPEED, rd32(RASTER_SPEED) - 0x3C0);
    uint16_t d0 = (uint16_t)((rd16(v_gameFrames) & 1) + 1);
    wr16(RASTER_COUNT, (uint16_t)(rd16(RASTER_COUNT) + d0));
    int more = (int16_t)(rd16(RASTER_COUNT) - 0x7F) < 0;
    cpu_charge_insn(20 + 20 + 32 + 12 + 8 + 4 + 16 + 16 + (more ? 10 : 12));
    if (more) ShockwavePatternMask();
    else ShockwaveEnd(obj);
}

/* $026A8E. State 6, the spread $18000, the pattern, then state 8's frame. */
void Shockwave150Run(uint16_t obj)
{
    wr16((uint16_t)(obj + 4), (uint16_t)(rd16((uint16_t)(obj + 4)) + 2));
    wr32(RASTER_SPEED, 0x18000u);
    ShockwavePattern150();
    Shockwave150Wave(obj);
}

/* $026A00. Type $150, its state (the words at $26A10, from $26A1A). */
void Shockwave150(uint16_t obj)
{
    switch (rd16((uint16_t)(obj + 4))) {
    case 0: Shockwave150Init(obj); break;
    case 2: Shockwave150Load(obj); break;
    case 4: Shockwave150Start(obj); break;
    case 6: Shockwave150Run(obj); break;
    case 8: Shockwave150Wave(obj); break;
    default: call_object(0x026A1Au + (uint32_t)(int16_t)rom16(0x026A10u + rd16((uint16_t)(obj + 4))), obj);
    }
}

/* ---- the raster effect's set-up by a stage (never ran in the recorded runs, from the listing) ---- */

/* $026B08. State 0, layout 4, plane B's scroll mode $80, the H-interrupt effect $10, register
 * $B 3, the radius 0. */
void RasterSetup0(void)
{
    wr16(v_scrollLayout, 4);
    wr8(v_scrollModeB, 0x80);
    wr16(v_hintEffect, 0x10);
    wr16(v_hintState, 0);
    wr8((uint16_t)VDP_REG_B, 3);
    wr16(RASTER_COUNT, 0);
}

/* $026B2A. State 2, the same. */
void RasterSetup2(void)
{
    wr16(v_scrollLayout, 4);
    wr8(v_scrollModeB, 0x80);
    wr16(v_hintEffect, 0x10);
    wr16(v_hintState, 0);
    wr8((uint16_t)VDP_REG_B, 3);
    wr16(RASTER_COUNT, 0);
}

/* $026B4C. State 8, layout $14, the H-interrupt effect 4. */
void RasterSetup8(void)
{
    wr16(v_scrollLayout, 0x14);
    wr8(v_scrollModeB, 0x80);
    wr16(v_hintEffect, 4);
    wr16(v_hintState, 0);
    wr8((uint16_t)VDP_REG_B, 3);
    wr16(RASTER_COUNT, 0);
}

/* $026B6E. States 4 and 6, as state 0 without the radius cleared. */
void RasterSetup4(void)
{
    wr16(v_scrollLayout, 4);
    wr8(v_scrollModeB, 0x80);
    wr16(v_hintEffect, 0x10);
    wr16(v_hintState, 0);
    wr8((uint16_t)VDP_REG_B, 3);
}

/* $026AEE. The raster effect set up for its state (the words at $26AFE, from $26B08). */
void RasterSetup(void)
{
    switch (rd16(RASTER_STATE)) {
    case 0: RasterSetup0(); break;
    case 2: RasterSetup2(); break;
    case 4: case 6: RasterSetup4(); break;
    case 8: RasterSetup8(); break;
    default: call68k(0x026B08u + (uint32_t)(int16_t)rom16(0x026AFEu + rd16(RASTER_STATE)));
    }
}

/* ---- the raster effect's frame (RasterEffect, frontend_layout.c) ---- */

/* $026DE0. `n` + 1 rows of 32 bytes copied from `from` to `to`. */
void CopyRows32(uint16_t to, uint16_t from, uint16_t n)
{
    /* (its loop branches back to its entry, its cost, 172, is a pass's, the rest charged here) */
    for (int k = n; k >= 0; k--)
        for (int b = (k != n ? (cpu_charge(172), 0) : 0); b < 32; b += 4) {
            wr32(to, rd32(from));
            to += 4;
            from += 4;
        }
}

/* $026DD6. The wave buffer's first 7 rows copied to $FF9500. */
void CopyWaveRows(void)
{
    CopyRows32(0x9500, WAVE_BUFFER, 6);
}

/* $0271BC. The wave's tables, $7F words of the curve (by the radius' spread, scaled by the
 * radius) at $9B00 outward both ways, then, from the row the wave's y names, 127 scroll words
 * at $9800 and offsets at $9600 for the lines (2 apart), each line's x shift from the curve
 * against the centre, clamped. Leaves d2 as the 68k does. */
void RasterWaveTables(void)
{
    uint16_t a0 = 0x9B00, a2 = 0x9B00;
    uint16_t d1 = (uint16_t)(rd16(RASTER_COUNT) << 9);
    uint32_t d3 = 0;
    uint16_t count = rd16(RASTER_COUNT);
    if (count) d3 = ((rd32(RASTER_SPEED) / count) & 0xFFFF) << 9;
    uint32_t d2 = 0;
    for (int k = 0x7E; k >= 0; k--) {
        d2 -= d3;
        uint16_t d4 = (uint16_t)((d2 >> 16) & 0xFFFE);
        uint16_t d0;
        if ((uint16_t)(d4 - 0xFF00) & 0x8000) d0 = 0;
        else d0 = (uint16_t)(((uint32_t)rom16(WAVE_CURVE + (uint32_t)(int32_t)(int16_t)d4) * d1) >> 16) & 0xFFFE;
        a0 -= 2; wr16(a0, d0);
        wr16(a2, d0); a2 += 2;
    }
    uint32_t src = 0xFFFF9A00u + (uint32_t)(int32_t)(int16_t)((uint16_t)(0 - (uint16_t)(rd16(RASTER_Y) - 0x180)) & 0xFFFE);
    uint16_t scroll = 0x9800, offs = 0x9600;
    uint16_t d4 = (uint16_t)(rd16(RASTER_X) - 0x80);
    uint16_t line = 2;
    for (int k = 126; k >= 0; k--) {
        uint16_t d0 = bus_rd16(src);
        src += 2;
        if ((int32_t)(src - 0xFFFF9A02u) < 0 || (int32_t)(src - 0xFFFF9C00u) >= 0) d0 = 0;
        uint16_t d5 = (uint16_t)(d4 - d0), d6 = d5;
        if ((int16_t)d5 < 0 || (int16_t)(d5 - 4) < 0) {
            d5 = (uint16_t)((int16_t)d5 >> 1);
            d0 = (uint16_t)(d0 + d5);
            if ((int16_t)d0 < 0) d0 = 0;
            d5 = (uint16_t)(d6 & 2);
        } else {
            if ((int16_t)(d0 - 0x9E) >= 0) d0 = 0x9E;
            if ((int16_t)(d5 - 0x140) >= 0) {
                d0 = 0;
                d5 = (uint16_t)(d6 & 2);
            } else {
                uint16_t t = (uint16_t)((uint16_t)((int16_t)d5 >> 1) + d0);
                if ((int16_t)(t - 0x100) >= 0) d0 = (uint16_t)(0x140 - d5);   /* never ran */
            }
        }
        wr16(offs, d5); offs += 2;
        d0 = (uint16_t)((uint16_t)(d0 - line) & 0xFE);
        wr16(scroll, d0); scroll += 2;
        line += 2;
    }
    reg_d2 = (d2 & 0xFFFF0000u) | 0xFE;
}

/* $026BA6. State 2, the wave's rows copied, its tables. */
void RasterWave(void)
{
    CopyWaveRows();
    RasterWaveTables();
}

/* $0274CA. State 8, the same wave over lines 4 apart ($3F words of the curve at $9A80, the
 * first 4 rows copied, the offsets in steps of 4). Leaves d2 as the 68k does. */
void RasterWaveWide(void)
{
    CopyRows32(0x9500, WAVE_BUFFER, 3);
    uint16_t a0 = 0x9A80, a2 = 0x9A80;
    uint16_t d1 = (uint16_t)(rd16(RASTER_COUNT) << 9);
    uint32_t d3 = 0;
    uint16_t count = rd16(RASTER_COUNT);
    if (count) d3 = ((rd32(RASTER_SPEED) / count) & 0xFFFF) << 9;
    uint32_t d2 = 0;
    for (int k = 0x3E; k >= 0; k--) {
        d2 -= d3;
        uint16_t d4 = (uint16_t)((d2 >> 16) & 0xFFFE);
        uint16_t d0;
        if ((uint16_t)(d4 - 0xFF00) & 0x8000) d0 = 0;
        else d0 = (uint16_t)(((uint32_t)rom16(WAVE_CURVE + (uint32_t)(int32_t)(int16_t)d4) * d1) >> 16) & 0xFFFC;
        a0 -= 2; wr16(a0, d0);
        wr16(a2, d0); a2 += 2;
    }
    uint32_t src = 0xFFFF9A00u + (uint32_t)(int32_t)(int16_t)((uint16_t)(0 - (uint16_t)((int16_t)(uint16_t)(rd16(RASTER_Y) - 0x180) >> 1)) & 0xFFFE);
    uint16_t scroll = 0x9800, offs = 0x9600;
    uint16_t d4 = (uint16_t)(rd16(RASTER_X) - 0x80);
    uint16_t line = 4;
    for (int k = 62; k >= 0; k--) {
        uint16_t d0 = bus_rd16(src);
        src += 2;
        if ((int32_t)(src - 0xFFFF9A02u) < 0 || (int32_t)(src - 0xFFFF9B00u) >= 0) d0 = 0;
        uint16_t d5 = (uint16_t)(d4 - d0), d6 = d5;
        if ((int16_t)d5 < 0 || (int16_t)(d5 - 8) < 0) {
            d5 = (uint16_t)((int16_t)d5 >> 1);
            d0 = (uint16_t)(d0 + d5);
            if ((int16_t)d0 < 0) d0 = 0;
            d5 = (uint16_t)(d6 & 4);
        } else {
            if ((int16_t)(d0 - 0x9E) >= 0) d0 = 0x9E;
            if ((int16_t)(d5 - 0x140) >= 0) {
                d0 = 0;
                d5 = (uint16_t)(d6 & 4);
            } else {
                uint16_t t = (uint16_t)((uint16_t)((int16_t)d5 >> 1) + d0);
                if ((int16_t)(t - 0x100) >= 0) d0 = (uint16_t)(0x140 - d5);   /* never ran */
            }
        }
        wr16(offs, d5); offs += 2;
        d0 = (uint16_t)((uint16_t)(d0 - line) & 0xFC);
        wr16(scroll, d0); scroll += 2;
        line += 4;
    }
    reg_d2 = (d2 & 0xFFFF0000u) | 0xFC;
}

/* $026EAC. The pattern's $100 bytes at $FF9400 cleared. Never ran, from the listing. */
void ClearWaveBuffer(void)
{
    for (uint16_t k = 0; k < 0x100; k += 4) wr32((uint16_t)(PATTERN + k), 0);
}

/* $026BD6. The curve's ramp, 63 words at $9480 outward both ways, each the next of a run from
 * $30 by the curve's word at the radius times $60 / $4000, clamped to 0-$60 (at radius $80 all
 * 96, at $180 all 0). Never ran, from the listing. */
void WaveRamp(void)
{
    uint16_t a0 = 0x9480, a1 = 0x9480;
    uint16_t i = (uint16_t)(rd16(RASTER_COUNT) & 0x1FE);
    if (i == 0x80 || i == 0x180) {
        uint16_t v = i == 0x80 ? 96 : 0;
        for (int k = 62; k >= 0; k--) {
            wr16(a0, v); a0 += 2;
            a1 -= 2; wr16(a1, v);
        }
        return;
    }
    int32_t d1 = ((int32_t)(int16_t)rom16(WAVE_CURVE + i) * 0x60) << 2;
    int32_t d0 = 0x300000;
    for (int k = 62; k >= 0; k--) {
        if (d0 < 0) {
            d0 = 0;
        } else if (d0 - 0x600000 >= 0) {
            d0 = 0x600000;
        } else {
            d0 += d1;
            if (d0 < 0) d0 = 0;
            else if (d0 - 0x600000 >= 0) d0 = 0x600000;
        }
        wr16(a0, (uint16_t)((uint32_t)d0 >> 16)); a0 += 2;
        a1 -= 2; wr16(a1, (uint16_t)((uint32_t)d0 >> 16));
    }
}

/* $026D80. 127 scroll words at $9800 from the ramp's at $9400 (each less its line, times 2,
 * even) and, with a centre x, offsets at $9600 ($140 less four times the word, twice). Never
 * ran, from the listing. Leaves d2 as the 68k does. */
void WaveTablesB(void)
{
    uint16_t a0 = 0x9400, a2 = 0x9800, a3 = 0x9600;
    uint16_t d1 = 1;
    for (int k = 126; k >= 0; k--) {
        uint16_t d0 = rd16(a0);
        a0 += 2;
        wr16(a2, (uint16_t)(((uint16_t)(d0 - d1) << 1) & 0xFE)); a2 += 2;
        if (rd16(RASTER_X)) {
            uint16_t d3 = (uint16_t)(0x140 - (uint16_t)(rd16((uint16_t)(a0 - 2)) << 2));
            wr16(a3, d3); a3 += 2;
            wr16(a3, d3); a3 += 2;
        }
        d1++;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0xFE;
}

/* $026DB4. The same with every offset the centre x. Never ran, from the listing. */
void WaveTablesC(void)
{
    uint16_t a0 = 0x9400, a2 = 0x9800, a3 = 0x9600;
    uint16_t d1 = 1, d6 = rd16(RASTER_X);
    for (int k = 126; k >= 0; k--) {
        uint16_t d0 = rd16(a0);
        a0 += 2;
        wr16(a2, (uint16_t)(((uint16_t)(d0 - d1) << 1) & 0xFE)); a2 += 2;
        wr16(a3, d6); a3 += 2;
        wr16(a3, d6); a3 += 2;
        d1++;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0xFE;
}

/* $026CCA. The wave's extent + 1 words of its y written at $9400 from the radius. Never ran
 * from the listing. */
void WaveFill(void)
{
    uint16_t a0 = (uint16_t)((rd16(RASTER_COUNT) & 0x1FE) + PATTERN);
    uint16_t d1 = rd16(RASTER_Y);
    for (int k = rd16(RASTER_SPAN); k >= 0; k--) {
        wr16(a0, d1);
        a0 += 2;
    }
}

/* $026BAE. State 4, the rows copied, the ramp, its tables. Never ran, from the listing. */
void RasterWaveB(void)
{
    CopyWaveRows();
    WaveRamp();
    WaveTablesB();
}

/* $026BBC. State 6, the extent clamped at 0, the buffer cleared, the rows copied, the y
 * filled in, the tables. Never ran, from the listing. */
void RasterWaveC(void)
{
    if ((int16_t)rd16(RASTER_SPAN) < 0) wr16(RASTER_SPAN, 0);
    ClearWaveBuffer();
    CopyWaveRows();
    WaveFill();
    WaveTablesC();
}

/* ---- the tiles scaled column by column (stage 12's art) ---- */

/* the drawers' words the scaler reuses */
#define SCALE        0x8040u             /* word, the scale ($20 is 1:1, smaller is larger) */
#define SCALE_SRC_A  0x8042u             /* word, the column's source address (low word) */
#define SCALE_SRC_B  0x8044u             /* word, the next column's */
#define SCALE_STEP   0x8046u             /* word, taken from the scale a column */
#define SCALE_VRAM   0x8048u             /* word, the VRAM address the next column goes to */
#define SCALE_LEFT   0x804Au             /* word, columns left */
#define SCALE_BUFFER 0x9800u             /* the column's tiles ($200 bytes), its length word first */

/* $0268E8. The scaled column's buffer cleared. */
void ClearScaleBuffer(void)
{
    for (uint16_t k = 0; k < 0x200; k += 4) wr32((uint16_t)(SCALE_BUFFER + k), 0);
}

/* $0268D8. RunCommands with the registers kept. */
void RunCommandsKeep(uint16_t list)
{
    uint32_t d2 = reg_d2;
    RunCommands(0xFFFF0000u | list);
    reg_d2 = d2;
}

/* a copy command of the buffer at `src` to the VRAM address kept at SCALE_VRAM, which moves on
 * by `bytes`, the buffer's length word, the list a0's words, then RunCommandsKeep */
static void queue_scaled(uint16_t list, uint16_t src, uint16_t bytes, int first)
{
    wr16(src, bytes);
    if (first) wr16((uint16_t)(list + 2), 0xFFFF);
    wr16((uint16_t)(list + 4), src);
    wr16((uint16_t)(list + 6), rd16(SCALE_VRAM));
    if (first) wr16((uint16_t)(list + 8), 0xFFFF);
    wr16(SCALE_VRAM, (uint16_t)(rd16(SCALE_VRAM) + bytes));
    RunCommandsKeep(list);
}

/* $0267CA. The scaled column sent from the buffer by the copy list a0, at a scale of $19 or
 * more $200 bytes, $11-$18, three parts of $60 ($9800, $9880, $9900), 9-$10, two of $40, under
 * 9, one of $20 (the last two never ran). */
void QueueScaledColumn(uint16_t list)
{
    int16_t scale = (int16_t)rd16(SCALE);
    if (scale >= 0x19) {
        queue_scaled(list, SCALE_BUFFER, 0x200, 1);
    } else if (scale >= 0x11) {
        queue_scaled(list, SCALE_BUFFER, 0x60, 1);
        queue_scaled(list, SCALE_BUFFER + 0x80, 0x60, 0);
        queue_scaled(list, SCALE_BUFFER + 0x100, 0x60, 0);
    } else if (scale >= 9) {
        queue_scaled(list, SCALE_BUFFER, 0x40, 1);
        queue_scaled(list, SCALE_BUFFER + 0x80, 0x40, 0);
    } else {
        queue_scaled(list, SCALE_BUFFER, 0x20, 1);
    }
}

/* $026700. One column of pixel pairs scaled into the buffer, the source's column at `pos`
 * (16.16 tiles across, 4 pixel-pair bytes a tile row, 4 tiles to a row group of $80 bytes) and
 * the one at `pos` + `step` (clamped to $FFFFF) give the high and low nibbles, each from the
 * byte's half the position's fraction names, the rows walk down by `row_step` in 16.16 until
 * 128, a byte every 4 at *dst + 2. *dst moves on a byte (to the next tile every 4), and `pos`
 * on by two steps is returned (left in d2). */
uint32_t ResampleColumn(uint32_t src, uint16_t *dst, uint32_t step, uint32_t row_step, uint32_t pos)
{
    uint16_t a4 = (uint16_t)(*dst + 2);
    uint32_t d5 = 0;
    uint16_t d7 = 0;
    if (!((uint16_t)(pos - 0x8000) & 0x8000)) d7 += 1;
    uint16_t d6 = (uint16_t)(((pos >> 16) & 0xFFFC) << 5);
    uint32_t a2 = src + (uint32_t)(int32_t)(int16_t)d6;
    wr16(SCALE_SRC_A, (uint16_t)a2);
    uint16_t d3 = (uint16_t)((pos >> 16) & 3);
    pos += step;
    if ((int32_t)(pos - 0x100000) >= 0) pos = 0xFFFFF;
    if ((uint16_t)(pos - 0x8000) & 0x8000) d7 += 2;
    d6 = (uint16_t)(((pos >> 16) & 0xFFFC) << 5);
    uint32_t a3 = src + (uint32_t)(int32_t)(int16_t)d6;
    wr16(SCALE_SRC_B, (uint16_t)a3);
    uint16_t d4 = (uint16_t)((pos >> 16) & 3);
    pos += step;
    do {
        uint8_t hi = bus_rd8(a2 + (uint32_t)(int32_t)(int16_t)d3);
        if (d7 & 1) hi = (uint8_t)(hi << 4);
        hi &= 0xF0;
        uint8_t lo = bus_rd8(a3 + (uint32_t)(int32_t)(int16_t)d4);
        if (d7 & 2) lo = (uint8_t)((int8_t)lo >> 4);
        lo &= 0xF;
        wr8(a4, (uint8_t)(lo | hi));
        d5 += row_step;
        uint16_t d0 = (uint16_t)((d5 >> 16) & 0xFFFC);
        a2 = (uint32_t)((int32_t)(int16_t)d0 + (int32_t)(int16_t)rd16(SCALE_SRC_A));
        a3 = (uint32_t)((int32_t)(int16_t)d0 + (int32_t)(int16_t)rd16(SCALE_SRC_B));
        a4 += 4;
    } while ((int32_t)(d5 - 0x800000) < 0);
    *dst += 1;
    if (!(*dst & 3)) *dst = (uint16_t)(*dst - 4 + 0x80);
    reg_d2 = pos;
    return pos;
}

/* $02667C. The tiles at a1 scaled into the copy list a0 (its kind word 1), for each scale
 * from $20 down by SCALE_STEP, SCALE_LEFT + 1 times, the buffer cleared, the columns scaled
 * across 16 tiles (the step $8000 / the scale, in 16.16 / 32, the rows' step 8 times that) and
 * sent to the VRAM address SCALE_VRAM. */
void ScaleTiles(uint16_t list, uint32_t src)
{
    wr16(list, 1);
    wr16(SCALE, 0x20);
    do {
        uint16_t dst = SCALE_BUFFER;
        int16_t scale = (int16_t)rd16(SCALE);
        uint32_t d0 = 0x8000;                /* divs, the quotient, or the dividend on overflow */
        if (scale) {
            int32_t q = 0x8000 / scale;
            if (q >= -0x8000 && q <= 0x7FFF) d0 = (uint32_t)q;
        }
        d0 = (d0 & 0xFFFF) << 5;
        uint32_t d1 = d0 << 3;
        uint32_t pos = 0;
        reg_d2 = 0;
        ClearScaleBuffer();
        do pos = ResampleColumn(src, &dst, d0, d1, pos); while ((int32_t)(pos - 0x100000) < 0);
        QueueScaledColumn(list);
        wr16(SCALE, (uint16_t)(rd16(SCALE) - rd16(SCALE_STEP)));
        wr16(SCALE_LEFT, (uint16_t)(rd16(SCALE_LEFT) - 1));
    } while ((int16_t)rd16(SCALE_LEFT) >= 0);
}

/* ---- the ship between the stages (modes $68 and $6C) ---- */

/* $0260A2. The floor's perspective set up, the scale step $1FFFE, the centre $1E, 12 rows, no
 * shift, the H-interrupt effect 8, the scroll layout 2. */
void ShipFloorInit(void)
{
    wr32(FLOOR_STEP, 0x1FFFEu);
    wr16(FLOOR_CENTRE, 0x1E);
    wr16(FLOOR_ROWS, 0xB);
    wr16(FLOOR_SHIFT, 0);
    wr16(v_hintEffect, 8);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 2);
}

/* $0260CE. The floor's frame, plane B's rows at $FF9400 built from the map at $FF0400, each
 * of the 12 rows' 20 column pairs mirrored about the centre, the source column scaled by the
 * step ($FF9F0C) a column, the rows queued for DMA to VRAM $C400 on ($80 a row), then the 16
 * line scroll words either side of the centre ($9F80 + the centre offset) from the step less
 * 2 times 4, plus the shift. Leaves d2 as the 68k does. */
void ShipFloorFrame(void)
{
    wr16(SCALE, 0x9400);
    wr16(SCALE_SRC_A, 0xC400);
    uint32_t d0 = rd32(FLOOR_STEP);
    wr32(FLOOR_STEP_NOW, d0);
    uint16_t d3 = 0;
    uint32_t d4 = 0;
    uint16_t d2 = 0;
    for (int col = 19; col >= 0; col--) {
        uint16_t a1 = (uint16_t)(rd16(SCALE) + 0x26 - d3), a2 = (uint16_t)(rd16(SCALE) + 0x28 + d3);
        d4 += d0;
        uint16_t d1 = (uint16_t)((d4 >> 16) & 0xFFFE);
        d2 = d1;
        d1 = (uint16_t)(0 - d1);
        for (int row = rd16(FLOOR_ROWS); row >= 0; row--) {
            wr16(a1, rd16((uint16_t)(0x0400 + 0x26 + (int16_t)d1)));
            wr16(a2, rd16((uint16_t)(0x0400 + 0x28 + (int16_t)d2)));
            d1 += 0x80;
            d2 += 0x80;
            a1 += 0x80;
            a2 += 0x80;
        }
        d3 += 2;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    uint16_t q = rd16(v_dmaQueue);
    uint16_t vram = rd16(SCALE_SRC_A);
    for (int row = rd16(FLOOR_ROWS); row >= 0; row--) {
        q -= 2; wr16(q, 0x83);
        q -= 2; wr16(q, (uint16_t)((vram & 0x3FFE) | 0x4000));
        uint8_t hi = rd8(SCALE), lo = rd8(SCALE + 1);
        uint8_t carry = hi & 1;
        hi = (uint8_t)((int8_t)hi >> 1);
        lo = (uint8_t)((lo >> 1) | (carry << 7));
        q -= 1; wr8(q, lo);
        q -= 1; wr8(q, 0x95);
        q -= 1; wr8(q, hi);
        q -= 1; wr8(q, 0x96);
        q -= 4; wr32(q, 0x8F02977Fu);
        q -= 4; wr32(q, 0x94009328u);
        vram += 0x80;
        wr16(SCALE, (uint16_t)(rd16(SCALE) + 0x80));
    }
    wr16(v_dmaQueue, q);
    uint32_t d1 = (rd32(FLOOR_STEP_NOW) - 0x20000) << 2;
    uint32_t a1 = 0xFFFF9F80u + rd16(FLOOR_CENTRE), a2 = a1;
    uint16_t d5 = rd16(FLOOR_SHIFT);
    uint32_t d6 = 0, d7 = 0 - d1;
    for (int k = 15; k >= 0; k--) {
        if ((int32_t)(a1 - 0xFFFF9F80u) >= 0) {
            d6 -= d1;
            a1 -= 2;
            wr16((uint16_t)a1, (uint16_t)((d6 >> 16) + d5));
        }
        if ((int32_t)(a2 - 0xFFFF9FC0u) < 0) {
            d7 += d1;
            wr16((uint16_t)a2, (uint16_t)((d7 >> 16) + d5));
            a2 += 2;
        }
    }
}

/* $01E996. The slot a0 an object of type $10 (the ship's halves), flags $CC00, attributes
 * $E3C0, the picture $1198D2. */
void ShipObject(uint16_t slot)
{
    wr16(slot, 0x10);
    wr16((uint16_t)(slot + 2), 0xCC00);
    wr16((uint16_t)(slot + 0xE), 0xE3C0);
    wr32((uint16_t)(slot + 8), 0x1198D2u);
}

/* $01EB9E. Ten sprites in a row into the list at *at, y, size `size`, tile `tile`, x from $80
 * by $20. */
void ShipSpriteRow(uint16_t *at, uint16_t tile, uint16_t size, uint16_t y)
{
    uint16_t x = 0x80;
    for (int k = 9; k >= 0; k--) {
        wr16(*at, y); *at += 2;
        wr16(*at, size); *at += 2;
        wr16(*at, tile); *at += 2;
        wr16(*at, x); *at += 2;
        x += 0x20;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | x;   /* d2, the x after the last */
}

/* $01EB66. The sprite list, three rows of tiles $C3DC (size $F00) at y $A0, $140 and $160
 * plus the lift, drawn. */
void ShipSprites(void)
{
    uint16_t at = SHIP_SPRITES;
    ShipSpriteRow(&at, 0xC3DC, 0xF00, (uint16_t)(0xA0 + rd16(SHIP_LIFT)));
    ShipSpriteRow(&at, 0xC3DC, 0xF00, (uint16_t)(0x140 + rd16(SHIP_LIFT)));
    ShipSpriteRow(&at, 0xC3DC, 0xF00, (uint16_t)(0x160 + rd16(SHIP_LIFT)));
    wr16(at, 0xFFFF);
    DrawSpriteList(0xFFFF0000u | SHIP_SPRITES);
}

/* $01EBB6. The ship bobs, the phase's step up $800 (16.16), the phase on by it, the bob a
 * triangle of 0-$1F from the phase, both halves' y $133 plus it, their x $14E plus and $F2
 * less half of it, plane B's y half plus 1, the floor's shift a quarter less $18. Leaves d2
 * as the 68k does. */
void ShipBob(void)
{
    wr32(SHIP_PHASE_ADD, rd32(SHIP_PHASE_ADD) + 0x800);
    wr16(SHIP_PHASE, (uint16_t)(rd16(SHIP_PHASE) + rd16(SHIP_PHASE_ADD)));
    uint16_t a0 = 0xC620, a1 = CUT_SLOT;
    uint16_t d0 = (uint16_t)(rd16(SHIP_PHASE) & 0x3F);
    if ((int16_t)(d0 - 0x20) >= 0) d0 = (uint16_t)((d0 - 0x20) ^ 0x1F);
    uint16_t d1 = d0, d2 = d0;
    wr16((uint16_t)(a0 + 0x14), (uint16_t)(d0 + 0x133));
    wr16((uint16_t)(a1 + 0x14), (uint16_t)(d0 + 0x133));
    d2 = (uint16_t)((int16_t)d2 >> 1);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    wr16((uint16_t)(a0 + 0x10), (uint16_t)(0x14E + d2));
    wr16((uint16_t)(a1 + 0x10), (uint16_t)(0xF2 - d2));
    d1 = (uint16_t)((uint16_t)((int16_t)d1 >> 1) + 1);
    wr16(v_camBY, d1);
    d1 = (uint16_t)((uint16_t)((int16_t)d1 >> 1) - 0x18);
    wr16(FLOOR_SHIFT, d1);
}

/* $01EC2A. The colours of the palette at `pal` (`count` + 1, `which`) tinted to the level. */
void ShipTint(uint16_t pal, uint16_t which, uint16_t count)
{
    TintColours(rd16(SHIP_TINT), count, which, pal);
}

/* $01EC20. The whole palette tinted ($E000, 64 colours). */
void ShipTintAll(void)
{
    ShipTint(v_palette, 0xE000, 63);
}

/* $01EC34. The ground scrolls, the phase on by $108, 224 line scroll words at $E402 (every 4
 * bytes) from the sine at $1B494 by the phase (less 8 bits), the phase's index on $181 and its
 * fraction $4000 a line, plane B's y less 4, the step on, its low 6 bits (mirrored in the
 * second half of 64, where the step counts twice on the odd frames) less $20 as a 16.16 shift
 * times 8, the sprites' y words at $EC08-$EC44 from it less the lift / 2, the flame's colours
 * at $E324-$E328 by the frame. Leaves d2 as the 68k does. */
void ShipGroundScroll(void)
{
    uint16_t at = SHIP_SCROLL;
    wr16(SHIP_GROUND, (uint16_t)(rd16(SHIP_GROUND) + 0x108));
    uint32_t v = (uint32_t)rd16(SHIP_GROUND) << 16;   /* the index in the high word once swapped */
    for (int k = 0xDF; k >= 0; k--) {
        uint16_t d2 = (uint16_t)((v >> 16) & 0x1FE);
        int32_t d1 = ((int32_t)(int16_t)rom16(SINE_TABLE + d2)) << 8;
        wr16(at, (uint16_t)((uint32_t)d1 >> 16));
        v += 0x01814000u;
        at += 4;
    }
    wr16(v_camBY, (uint16_t)(rd16(v_camBY) - 4));
    uint16_t d7 = (uint16_t)((int16_t)rd16(SHIP_LIFT) >> 1);
    wr16(SHIP_TIMER, (uint16_t)(rd16(SHIP_TIMER) + 1));
    uint16_t d0 = (uint16_t)(rd16(SHIP_TIMER) & 0x3F);
    if (bit8(SHIP_TIMER + 1, 6)) {
        d0 ^= 0x3F;
        if (!bit8(0xA001, 0)) wr16(SHIP_TIMER, (uint16_t)(rd16(SHIP_TIMER) + 1));
    }
    int32_t shift = ((int32_t)(int16_t)(uint16_t)(d0 - 0x20)) << 13;
    uint32_t d1 = 0xFFF80000u - (uint32_t)shift;
    uint32_t d2 = (d1 << 16) | (uint16_t)((uint16_t)(d1 >> 16) - d7);
    reg_d2 = d2;
    wr16(0xEC18, (uint16_t)d2);
    wr16(0xEC34, (uint16_t)d2);
    d1 -= (uint32_t)shift;
    uint16_t y = (uint16_t)((uint16_t)(d1 >> 16) - d7);
    wr16(0xEC14, y);
    wr16(0xEC10, y);
    wr16(0xEC0C, y);
    wr16(0xEC08, y);
    wr16(0xEC38, y);
    wr16(0xEC3C, y);
    wr16(0xEC40, y);
    wr16(0xEC44, y);
    y = (uint16_t)((uint16_t)-10 - d7);
    wr16(0xEC1C, y);
    wr16(0xEC30, y);
    y = (uint16_t)((uint16_t)((uint16_t)-12 + (uint16_t)((uint32_t)shift >> 16)) - d7);
    wr16(0xEC20, y);
    wr16(0xEC24, y);
    wr16(0xEC28, y);
    wr16(0xEC2C, y);
    uint16_t f = (uint16_t)((rd16(v_gameFrames) & 2) << 2);
    wr16(0xE326, rom16(SHIP_FLAME + f));
    wr16(0xE328, rom16(SHIP_FLAME + 2 + f));
    wr16(0xE324, rom16(SHIP_FLAME + 4 + f));
}

/* $01ED3C. A flare (type $274, SpawnEffect's list $2AE48) in a free slot at x $120 + `dx`. */
void ShipFlare(uint16_t dx)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16((uint16_t)(slot + 0x10), 0x120);
    wr16((uint16_t)(slot + 0x10), (uint16_t)(rd16((uint16_t)(slot + 0x10)) + dx));
    SpawnEffect(slot, 0x02AE48u);
    wr16(slot, 0x274);
}

/* $01ED38. Two flares, `dx` either side. */
void ShipFlares(uint16_t dx)
{
    ShipFlare(dx);
    ShipFlare((uint16_t)(0 - dx));
}

/* $01ED62. Type $274, its y $E1 less the floor's shift, animated, shown behind. */
void ShipFlareRun(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x14), (uint16_t)(0xE1 - rd16(FLOOR_SHIFT)));
    AnimateEffect(obj);
    set8((uint16_t)(obj + 0xE), 7);
}

/* $01ED7C. A spark (SpawnEffect's list $2AE2E) in a free slot at x the random byte + $A0, y the
 * next byte's low 6 bits + $100, rising 8 to 11 by the frame. */
void ShipSpark(void)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16((uint16_t)(slot + 0x10), (uint16_t)(rd8(v_random) + 0xA0));
    wr16((uint16_t)(slot + 0x14), (uint16_t)((rd8(v_random + 1) & 0x3F) + 0x100));
    wr16((uint16_t)(slot + 0x1C), (uint16_t)(0 - (uint16_t)((rd16(v_gameFrames) & 3) + 8)));
    SpawnEffect(slot, 0x02AE2Eu);
}

/* the frame's end shared by the approach and the fade ($1EA14), the bob, the sprites, the floor */
static void ship_flight_frame(void)
{
    ShipBob();
    ShipSprites();
    ShipFloorFrame();
}

/* $01E924. State 0, state 2, the phase's step 2.0, $100 frames, sound $1E, the ship's halves in
 * $C620 and $C680 (the second behind), the camera at 0 and plane B's at $28, the chunks at
 * $1E97A (by columns) and $1E986 drawn. */
void ShipBegin(void)
{
    wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
    wr32(SHIP_PHASE_ADD, 0x20000u);
    wr16(SHIP_TIMER, 0x100);
    QueueSoundUnless2(0x1E);
    ShipObject(0xC620);
    ShipObject(CUT_SLOT);
    set8(CUT_SLOT + 0xE, 3);
    wr16(v_camX, 0);
    wr16(v_camBX, 0x28);
    DrawChunksByColumn(0x01E97Au);
    DrawChunks(0x01E986u);
}

/* $01E9D8. State 2, the wait down, at its end sound $A5, state 4, $50 frames, both halves
 * cleared. A spark, two flares every 16 frames once the phase is $200, the flight's frame. */
void ShipApproach(void)
{
    wr16(SHIP_TIMER, (uint16_t)(rd16(SHIP_TIMER) - 1));
    if ((int16_t)rd16(SHIP_TIMER) < 0) {
        QueueSoundUnless2(0xA5);
        wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
        wr16(SHIP_TIMER, 0x50);
        wr16(0xC620, 0);
        wr16(CUT_SLOT, 0);
    }
    ShipSpark();
    uint16_t d0 = rd16(SHIP_PHASE);
    if ((int16_t)(d0 - 0x200) >= 0 && !(d0 & 0xF)) ShipFlares(14);
    ship_flight_frame();
}

/* $01E9B0. State 4, the floor's step down $1800 a frame, every 4 frames the tint up 2, state 6
 * at $E, the palette tinted, the flight's frame. */
void ShipFade(void)
{
    wr32(FLOOR_STEP, rd32(FLOOR_STEP) - 0x1800);
    if (!(rd16(v_gameFrames) & 3)) {
        wr16(SHIP_TINT, (uint16_t)(rd16(SHIP_TINT) + 2));
        if ((int16_t)(rd16(SHIP_TINT) - 0xE) >= 0) wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
    }
    ShipTintAll();
    ship_flight_frame();
}

/* $01EA22. State 6, the wait down, at its end sound $82, state 8, the door shut, the phase 0
 * with its step $182.0, the timer 0, the lift -$20, the H-interrupt effect off, register $B 7,
 * the scroll modes 6 and 9, the cameras 0, the screen drawn, the camera's x $1E0, plane B's
 * screen drawn at its camera. */
void ShipLand(void)
{
    wr16(SHIP_TIMER, (uint16_t)(rd16(SHIP_TIMER) - 1));
    if ((int16_t)rd16(SHIP_TIMER) >= 0) return;
    QueueSoundUnless1(0x82);
    wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
    wr16(SHIP_DOOR_X, 0);
    wr16(SHIP_DOOR_Y, 0);
    wr16(SHIP_PHASE, 0);
    wr32(SHIP_PHASE_ADD, 0x01820000u);
    wr16(SHIP_TIMER, 0);
    wr16(SHIP_LIFT, 0xFFE0);
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr8((uint16_t)VDP_REG_B, 7);
    wr8(v_scrollModeA, 6);
    wr8(v_scrollModeB, 9);
    wr16(v_camX, 0);
    wr16(v_camY, 0);
    wr16(v_camBX, 0);
    wr16(v_camBY, 0);
    DrawScreenCamera();
    wr16(v_camX, 0x1E0);
    DrawScreenB(rd16(v_camBX), rd16(v_camBY));
}

/* $01EAAE. State $A, every other frame the lift up 1 to 0, the walk's frames on, at $C0 sound
 * $11, state $C, the door open ($48, $2AE), the tint $C, then state $C's frame, else the
 * ground's scroll, the tint, the sprites. */
void ShipWalk(void)
{
    if (!bit8(0xA001, 0)) {
        wr16(SHIP_LIFT, (uint16_t)(rd16(SHIP_LIFT) + 1));
        if ((int16_t)rd16(SHIP_LIFT) >= 0) wr16(SHIP_LIFT, 0);
    }
    wr16(SHIP_PHASE, (uint16_t)(rd16(SHIP_PHASE) + 1));
    if (rd16(SHIP_PHASE) == 0xC0) {
        QueueSoundUnless2(0x11);
        wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
        wr16(SHIP_DOOR_X, 0x48);
        wr16(SHIP_DOOR_Y, 0x2AE);
        wr16(SHIP_TINT, 0xC);
        ShipDoor();
        return;
    }
    ShipGroundScroll();
    ShipTintAll();
    ShipSprites();
}

/* $01EA9A. State 8, every 16 frames the tint down 2, state $A at 0, then state $A's frame. */
void ShipGround(void)
{
    if (!(rd16(v_gameFrames) & 0xF)) {
        wr16(SHIP_TINT, (uint16_t)(rd16(SHIP_TINT) - 2));
        if (rd16(SHIP_TINT) == 0) wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
    }
    ShipWalk();
}

/* $01EAFA. State $C, the walk's frames on, at $160 state $E and its frame, else the tint down
 * to 0, the ship's 15 colours ($E322, $8000) tinted, the ground's scroll, the sprites. */
void ShipDoor(void)
{
    wr16(SHIP_PHASE, (uint16_t)(rd16(SHIP_PHASE) + 1));
    if (rd16(SHIP_PHASE) == 0x160) {
        wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
        ShipLiftOff();
        return;
    }
    wr16(SHIP_TINT, (uint16_t)(rd16(SHIP_TINT) - 1));
    if ((int16_t)rd16(SHIP_TINT) < 0) wr16(SHIP_TINT, 0);
    ShipTint(SHIP_PALETTE, 0x8000, 14);
    ShipGroundScroll();
    ShipSprites();
}

/* $01EB2C. State $E, the lift down 2 a frame, the tint up 1, state $10 at $10, else the
 * ground's scroll, the sprites, the palette tinted. */
void ShipLiftOff(void)
{
    wr16(SHIP_LIFT, (uint16_t)(rd16(SHIP_LIFT) - 2));
    wr16(SHIP_TINT, (uint16_t)(rd16(SHIP_TINT) + 1));
    if (rd16(SHIP_TINT) == 0x10) {
        wr16(SHIP_STATE, (uint16_t)(rd16(SHIP_STATE) + 2));
        return;
    }
    ShipGroundScroll();
    ShipSprites();
    ShipTintAll();
}

/* $01EB4E. State $10, the stage's graphics, mode $80, state 0, the HUD's delay 0. */
void ShipDone(void)
{
    LoadStageGraphics();
    wr16(v_mode, 0x80);
    wr16(v_modeState, 0);
    wr16(SHIP_HUD_DELAY, 0);
}

/* $01E8F6. The ship's frame, the HUD's sprites (d0 as RunObjects left it, the last slot's type
 * when no routine ran, 0 while it is empty) and the HUD, then the state (the words at $1E912,
 * from $1E924). */
void ShipFrame(void)
{
    HudSprites(rd16(0xDC40));
    UpdateHud();
    switch (rd16(SHIP_STATE)) {
    case 0: ShipBegin(); break;
    case 2: ShipApproach(); break;
    case 4: ShipFade(); break;
    case 6: ShipLand(); break;
    case 8: ShipGround(); break;
    case 0xA: ShipWalk(); break;
    case 0xC: ShipDoor(); break;
    case 0xE: ShipLiftOff(); break;
    case 0x10: ShipDone(); break;
    default: call68k(0x01E924u + (uint32_t)(int16_t)rom16(0x01E912u + rd16(SHIP_STATE)));
    }
}

/* $01E86A. The ship's set-up, the commands at $1E8A4, the palettes at $B9A0, the health bar
 * full, the boss's $7000, the timer stopped, the floor set up. */
void ShipInit(void)
{
    RunCommands(0x01E8A4u);
    PaletteFromList(0x00B9A0u);
    wr16(v_healthShown, rd16(v_health));
    wr16(v_bossShown, 0x7000);
    wr16(v_bossHealth, 0x7000);
    wr16(v_bossHealthMax, 0x7000);
    set8(v_timerStop, 0);
    ShipFloorInit();
}

/* $01EDC2. Variant 2's set-up, the timer $7FFF, the player set up in state $5C, $F7F5 0, the
 * commands at $1EE12, the palettes at $B9E6, the camera at ($1000, $EC00) for the screen drawn,
 * then y $EC10, the shots' priority $8000. Never ran in the recorded runs, from the listing. */
void CutsceneWalkInit(void)
{
    wr16(v_timer, 0x7FFF);
    PlayerInit();
    wr16(0xA404, 0x5C);
    wr8(0xF7F5, 0);
    RunCommands(0x01EE12u);
    PaletteFromList(0x00B9E6u);
    wr16(v_camX, 0x1000);
    wr16(v_camY, 0xEC00);
    DrawScreenCamera();
    wr16(v_camY, 0xEC10);
    wr16(v_shotPriority, 0x8000);
}

/* $01EE3C. Variant 2's frame, the player, the routine at $220D0, the objects, the shots, the
 * column on the right. Never ran, from the listing. */
void CutsceneWalkFrame(void)
{
    PlayerFrame(0);
    call68k(0x0220D0u);
    ObjectsFrame();
    RunShots();
    DrawColumnRight();
}

/* $01EE5A. Variant 4's set-up, $F7F5 0, then the code at $7B30. Never ran, from the listing. */
void CutsceneScaleInit(void)
{
    wr8(0xF7F5, 0);
    call68k(0x007B30u);
}

/* $01EE66. Variant 4's frame, the code at $7C24 while the state is 0, else $FF820C 0, the next
 * stage, the spawn list's bit 7 clear, the game flag and the scroll modes 0, sound $97, the
 * stage entered. Never ran, from the listing. */
void CutsceneScaleFrame(void)
{
    if (rd16(SHIP_STATE) == 0) {
        call68k(0x007C24u);
        return;
    }
    wr16(0x820C, 0);
    wr16(v_stage, (uint16_t)(rd16(v_stage) + 2));
    clr8(v_spawnList, 7);
    wr8(GAME_FLAG, 0);
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    QueueSoundUnless1(0x97);
    EnterStage();
}

/* $01E83E. The variant's set-up (the words at $1E84E, from $1E854). */
void CutsceneVariantInit(void)
{
    switch (rd16(CUT_VARIANT)) {
    case 0: ShipInit(); break;
    case 2: CutsceneWalkInit(); break;
    case 4: CutsceneScaleInit(); break;
    default: call68k(0x01E854u + (uint32_t)(int16_t)rom16(0x01E84Eu + rd16(CUT_VARIANT)));
    }
}

/* $01E854. The variant's frame (the words at $1E864, from $1E86A). */
void CutsceneVariantFrame(void)
{
    switch (rd16(CUT_VARIANT)) {
    case 0: ShipFrame(); break;
    case 2: CutsceneWalkFrame(); break;
    case 4: CutsceneScaleFrame(); break;
    default: call68k(0x01E86Au + (uint32_t)(int16_t)rom16(0x01E864u + rd16(CUT_VARIANT)));
    }
}

/* $01E76C. Mode $68, state 0 resets the screen and the objects, starts a fade from black
 * (mode 4, level -$C), turns the display off and loads the font, state 2 goes to mode $6C with
 * the game flag set, the ship's words cleared, the variant set up, the display on. */
void CutsceneInit(void)
{
    if (rd16(v_modeState) == 0) {
        ScreenReset();
        ClearStageObjects();
        wr16(v_fadeMode, 4);
        wr16(v_fadeLevel, 0xFFF4);
        wr8(v_fadeComponents, 0);
        FadeStep();
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        FontDma();
        return;
    }
    wr16(v_mode, (uint16_t)(rd16(v_mode) + 4));
    wr16(v_modeState, 0);
    set8(GAME_FLAG, 0);
    wr32(SHIP_STATE, 0);
    wr32(SHIP_PHASE_ADD, 0);
    wr32(SHIP_TIMER, 0);
    wr32(SHIP_GROUND, 0);
    CutsceneVariantInit();
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    FadeStep();
}

/* $01E7DE. Mode $6C, the objects moved and run with the variant's frame between the draw
 * list's start and end, the sprites, the fade, the scroll tables, the frame counted, the fade
 * in's end moves the state on, a fade out's (never ran) goes to mode $C with the stage's
 * graphics. */
void CutsceneFrame(void)
{
    MoveObjects();
    SpritesStart();
    DrawListStart();
    RunObjects();
    CutsceneVariantFrame();
    DrawListEnd();
    BuildSprites();
    FadeStep();
    ScrollTables();
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    if (bit8(v_fadeComponents, 0)) {
        clr8(v_fadeComponents, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        return;
    }
    if (!bit8(v_fadeComponents, 1)) return;
    clr8(v_fadeComponents, 1);
    wr16(v_mode, 0xC);
    wr16(v_modeState, 0);
    LoadStageGraphics();
}
