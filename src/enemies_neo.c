/* Flying Neo, stage 7's boss (type $154, at $C620), a 9-part metasprite with a tail of 8
 * segments (from $CAA0) that trail a heading history at $9800 along the scaled sines at
 * $9900 and $9A00, flying back and forth over the player, swooping, and diving with its claws
 * ($C800, $C980) forward, the ground scrolls under it (the raster table at $9506, the
 * H-scroll from $E40A) and its own tiles are staged to VRAM. The poses are scripts of 4
 * angles tweened in $9400, +$54 is its facing ($100 right), +$BC its x in the stage. Alien
 * Soldier's instructions, routine by routine. */
#include "game.h"

#define ANGLES 0x9400u              /* 4 angle tweens, a value in 8.8 and its step */
#define POSES 0x03D082u             /* the poses the scripts' offsets are from */
#define POSE_OFFSETS 0x034F86u      /* 4 bytes, the angles' offsets (sub_348AA's a1) */
#define HEADINGS 0x9800u            /* 36 words, the tail's heading history, the latest first */
#define SINES_Y 0x9900u             /* longs by angle, the tail's scaled sines (ScaledSines) */
#define SINES_X 0x9A00u
#define RASTER 0x9506u              /* words, the H-interrupt effect's table */
#define HSCROLL 0xE400u             /* the H-scroll table, plane B's word at +$A, every 4 */
#define WING_BEAT 0x03CA34u         /* 4 byte pairs, the side pieces' sway by v_gameFrames */
#define FADE_COLOURS 0x03CB5Cu      /* the death's colours, one per entry of the list at $3E12 */
#define TILES_EVEN 0x03CCCEu        /* 2 x 28 words, the tiles by the facing, frames with bit 1 set */
#define TILES_ODD 0x03CD3Eu         /* and clear */
#define PALETTE_LIST 0x003E12u
#define SCRIPT_FLY 0x03D00Au
#define SCRIPT_TURN 0x03D01Cu
#define SCRIPT_DIVE 0x03D02Eu
#define SCRIPT_SWOOP 0x03D054u
#define SCRIPT_DOWN 0x03D05Eu
#define SCRIPT_UP 0x03D070u
#define HEALTH_FLAG 0x8246u         /* word, set to 2 at a health threshold (not named, what reads it is unsure) */
#define BOSS_OBJ 0xC620u            /* the boss's slot */
#define TAIL_HEAD 0xCA40u           /* the first of the tail's objects */

static void neo_die_start(uint16_t obj);
static void neo_fly_start(uint16_t obj, uint32_t c);
static void neo_turn_start(uint16_t obj, uint32_t c);
static void neo_return_start(uint16_t obj, uint32_t c);
static void neo_swoop_start(uint16_t obj, uint32_t c);
static void neo_dive_start(uint16_t obj, uint32_t c);

/* $03BFF6. Once started (+4), with +$23C positive the flash request cleared, the hit flash on
 * the colours at $3E12. Shown (+8) and with no flash on, +$23C negative nothing, zero the
 * health against its threshold ($2580, $3880 on a harder difficulty, at or under it, +$23C
 * set at a health under $2380 else HEALTH_FLAG 2), positive every 16 frames the colours a
 * step toward $620 (at the end +$23C -1), the health gone, the death (state $C at once), else
 * +$BC the x of the tail's head in the stage. Then the state's routine (the table at
 * $3C0A8, offsets from $3C0D0). */
void Neo(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 88 on entry, 268 on leaving) */
    uint32_t c = 12;
    if (!rd16(O(obj, 4))) c += 10;
    else {
        c += 12 + 12;
        int16_t v = (int16_t)rd16(O(obj, 0x23C));
        if (v > 0) { clr8(v_flashFlags, 0); c += 8 + 8 + 20; }
        else c += v < 0 ? 10 : 8 + 10;
        cpu_charge_insn(c + 12 + 20);
        FlashColours(PALETTE_LIST);
        c = 12;
        if (!rd16(O(obj, 8))) c += 10;
        else {
            c += 8 + 16;
            if (bit8(v_flashFlags, 1)) c += 10;
            else if (c += 8 + 16, bit8(v_flashFlags, 2)) c += 10;
            else {
                c += 8 + 12;
                v = (int16_t)rd16(O(obj, 0x23C));
                if (v < 0) c += 10;
                else if (!v) {
                    uint16_t d0 = 0x2580;
                    c += 8 + 10 + 8 + 12;
                    if (rd16(v_difficulty)) { d0 = 0x3880; c += 8 + 8; } else c += 10;
                    c += 12;
                    if ((int16_t)(d0 - rd16(v_bossHealth)) >= 0) {
                        c += 8 + 16;
                        if ((int16_t)(rd16(v_bossHealth) - 0x2380) >= 0) { wr16(HEALTH_FLAG, 2); c += 10 + 16; }
                        else { wr16(O(obj, 0x23C), 1); c += 8 + 16 + 10; }
                    } else c += 10;
                } else {
                    c += 8 + 8 + 12 + 8;
                    if (rd16(v_gameFrames) & 0xF) c += 10;
                    else {
                        uint32_t list = PALETTE_LIST;
                        cpu_charge_insn(c + 8 + 8 + 12 + 20);
                        c = 0;
                        if (!FadeListTowards(0x620, &list)) { wr16(O(obj, 0x23C), 0xFFFF); c += 8 + 16 + 10; }
                        else c += 10;
                    }
                }
                c += 12;
                if (!rd16(v_bossHealth)) { cpu_charge_insn(c + 10); neo_die_start(obj); return; }
                c += 12;
            }
            wr16(O(obj, 0xBC), (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x430))));
            c += 12 + 12 + 12;
        }
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);   /* move.w, movea.w (d8,pc,Xn), adda.l, jmp (a0) */
    BossState(obj, 0x03C0A8, 0x03C0D0);
}

/* $03C0D0. State 0, shown (+8 1), every object but type $154 cleared, the tail's sines
 * scaled by 12 into SINES_Y, the plane buffers' tiles' bit 15 off, the screen at $11346 to
 * draw, $20 rows from ($F00, $F760). */
void NeoInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 8), 1);
    ClearObjectsBut(0x154, 0);
    ScaledSines(12, 0xFFFF9900u, obj);
    NeoClearTiles();
    wr32(v_rowPlane, 0x011346);
    wr16(v_rowX, 0xF00);
    wr16(v_rowY, 0xF760);
    wr16(v_rowCount, 0x1F);
}

/* $03C110. Bit 15 off the words of the plane buffers at $4020 (240), $4AC0 (16), $4360 (48)
 * and $4400 (48). The stage set-ups of stage 7 call it too. */
void NeoClearTiles(void)
{
    uint16_t a0 = 0x4020;
    for (int i = 0; i < 0xF0; i++, a0 = O(a0, 2)) wr16(a0, rd16(a0) & 0x7FFF);
    a0 = 0x4AC0;
    for (int i = 0; i < 0x10; i++, a0 = O(a0, 2)) wr16(a0, rd16(a0) & 0x7FFF);
    a0 = 0x4360;
    for (int i = 0; i < 0x30; i++, a0 = O(a0, 2)) wr16(a0, rd16(a0) & 0x7FFF);
    a0 = 0x4400;
    for (int i = 0; i < 0x30; i++, a0 = O(a0, 2)) wr16(a0, rd16(a0) & 0x7FFF);
}

/* $03C156. State 2, a row a frame, drawn, state 4 and the shots' priority 0. */
void NeoRows(uint16_t obj)
{
    if (!DrawNextRow()) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(v_shotPriority, 0);
}

/* $03C168. State 4, the 9 parts from $C680 (sub_343EE, the lists at $34F46, $34F6A, $34F74,
 * the attribute's base $300), the boss's words (bit 8 of +2 on two parts), the side pieces
 * at $C9E0 (type $10, $C080, $4300, the art $EBBB8) and $C680 (type $10, $8080, $6398, $D00),
 * the tail's 9 objects from $CA40 (type $10, $8080, from the lists at $3CEF0, $3CEF6, $3CEFC,
 * $3CF02), the boxes ($1BB94), the colours at $C330 (sub_B9EA), no flash, the H-interrupt
 * effect $28 from its start, the scroll layout $C, plane B by column, state 6, the hold-on
 * itself, +$17E 2, at rest, $80 frames, facing left at ($138, $20), its facing's set-up. */
void NeoStart(uint16_t obj)
{
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 8, 0x034F46, 0x034F6A, 0x034F74, 0xC680);
    wr16(O(obj, 0x54), 0);
    wr16(O(obj, 0x56), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 2), 0xD00);
    set8(O(obj, 0x1E2), 0);
    set8(O(obj, 0x362), 0);
    uint16_t d0 = 0x10, d2 = 0x8080;
    uint16_t a0 = 0xC9E0;
    wr16(a0, d0);
    wr16(O(a0, 2), 0xC080);
    wr16(O(a0, 0xE), 0x4300);
    wr32(O(a0, 8), 0xEBBB8);
    wr8(O(a0, 0x20), 0x18);
    a0 = 0xC680;
    wr16(a0, d0);
    wr16(O(a0, 2), 0x8080);
    wr16(O(a0, 0xE), 0x6398);
    wr16(O(a0, 8), 0xD00);
    wr8(O(a0, 0x20), 0x18);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    a0 = NeoParts(TAIL_HEAD, 0x03CEF0, 2, d0, d2);
    a0 = NeoParts(a0, 0x03CEF6, 1, d0, d2);
    a0 = NeoParts(a0, 0x03CEFC, 1, d0, d2);
    NeoParts(a0, 0x03CF02, 1, d0, d2);
    ObjectsBoxes(0x01BB94);
    LoadColoursKeep(0x00C330);
    FlashReset();
    wr16(v_hintEffect, 0x28);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0xC);
    wr8(v_scrollModeB, 3);
    wr16(O(obj, 4), 6);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr16(O(obj, 0x17E), 2);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 0x1DE), 0x80);
    wr16(O(obj, 0x54), 0);
    wr16(O(obj, 0x10), 0x138);
    wr16(O(obj, 0x14), 0x20);
    NeoFace(obj);
    NeoEnter(obj);
}

/* lea, nop, bsr.w to the script, bra.w to NeoPlace, the script at `script` and the parts
 * placed (charged by instruction, `c` the caller's) */
static void neo_script_place(uint16_t obj, uint32_t script, uint32_t c)
{
    cpu_charge_insn(c + 8 + 4 + 18);
    NeoScript(obj, script);
    cpu_charge_insn(10);
    NeoPlace(obj);
}

/* loc_3C2A2, the bob, the flying script, the parts placed */
static void neo_fly_frame(uint16_t obj, uint32_t c)
{
    cpu_charge_insn(c + 18);
    NeoBob(obj);
    neo_script_place(obj, SCRIPT_FLY, 0);
}

/* $03C29C. State 6, +$1DE frames of the flying frame, then state 8 and message 7 at once. */
void NeoEnter(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 42 on entry, 40 on leaving) */
    wr16(O(obj, 0x1DE), (uint16_t)(rd16(O(obj, 0x1DE)) - 1));
    if ((int16_t)rd16(O(obj, 0x1DE)) >= 0) { neo_fly_frame(obj, 16 + 8); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    cpu_charge_insn(16 + 10 + 16 + 4 + 20);
    MessageStart(7);
    NeoRoar(obj);
}

/* $03C2C0. State 8, the flying frame while the message's timer runs, then state $A, $30
 * frames, the camera's least x $A0 less, the flash flags cleared, at once. */
void NeoRoar(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 40 on entry, 42 on leaving) */
    if (rd16(v_stageTimer)) { neo_fly_frame(obj, 12 + 10); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x1DE), 0x30);
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0xA0));
    wr8(v_flashFlags, 0);
    cpu_charge_insn(12 + 8 + 16 + 16 + 20 + 16);
    NeoWait(obj);
}

/* $03C2DA. State $A, +$1DE frames of the flying frame, then the flight at once. */
void NeoWait(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 44 on entry, 42 on leaving) */
    wr16(O(obj, 0x1DE), (uint16_t)(rd16(O(obj, 0x1DE)) - 1));
    if ((int16_t)rd16(O(obj, 0x1DE)) >= 0) { neo_fly_frame(obj, 16 + 10); return; }
    neo_fly_start(obj, 16 + 8 + 10);
}

/* loc_3C2E4, the death's start, state $C, hidden (+8), +$48 0, +$4A the second part, the
 * parts off, at rest, the timer stopped, a flash of 2, every object harmless, a spawn delay
 * of 4, then state $C's frame */
static void neo_die_start(uint16_t obj)
{
    wr16(O(obj, 4), 0xC);
    wr16(O(obj, 8), 0);
    wr16(O(obj, 0x48), 0);
    wr16(O(obj, 0x4A), 0xC6E0);
    NeoPartsOff(obj);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    set8(v_timerStop, 0);
    wr8(v_flashFlags, 2);
    ObjectsHarmless();
    wr16(v_spawnDelay, 4);
    NeoDieBurst(obj);
}

/* $03C31C. State $C, the fade's step, the hit box, the scroll, every 6 frames the part at
 * +$4A bursts and +$4A moves on, at $C9E0 state $E with +$4A $CD40. */
void NeoDieBurst(uint16_t obj)
{
    NeoFadeStep(obj);
    NeoHitBox(obj);
    NeoScroll(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 0x48), 5);
    uint16_t a0 = rd16(O(obj, 0x4A));
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 0x60));
    if ((int16_t)(rd16(O(obj, 0x4A)) - 0xC9E0) >= 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x4A), 0xCD40);
    }
    NeoPartBurst(a0);
}

/* $03C356. Bit 8 of +2 on the 19 objects from $C680. */
void NeoPartsOff(uint16_t obj)
{
    (void)obj;
    uint16_t a0 = 0xC682;
    for (int i = 0; i < 19; i++, a0 = O(a0, 0x60)) set8(a0, 0);
}

/* $03C36A. The object at `part` an effect ($2ABF0, sub_2A616) at rest, falling at -1.125,
 * +$20 0, sound $BC. */
void NeoPartBurst(uint16_t part)
{
    SpawnEffect(part, 0x02ABF0);
    wr32(O(part, 0x18), 0);
    wr32(O(part, 0x1C), 0xFFFEE000u);
    wr8(O(part, 0x20), 0);
    QueueSoundUnless2(0xBC);
}

/* $03C390. The hit box (+$70, +$74), 14 (16 facing right) right and 28 down of the boss. */
void NeoHitBox(uint16_t obj)
{
    uint16_t d0 = 14, d1 = 28;
    if (rd16(O(obj, 0x54))) d0 = 16;
    wr16(O(obj, 0x70), (uint16_t)(d0 + rd16(O(obj, 0x10))));
    wr16(O(obj, 0x74), (uint16_t)(d1 + rd16(O(obj, 0x14))));
}

/* $03C3AE. State $E, as state $C, every 5 frames the part at +$4A bursting backward, at
 * $C9E0 state $10. */
void NeoDieBurstBack(uint16_t obj)
{
    NeoFadeStep(obj);
    NeoHitBox(obj);
    NeoScroll(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 0x48), 4);
    uint16_t a0 = rd16(O(obj, 0x4A));
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 0x60));
    if (rd16(O(obj, 0x4A)) == 0xC9E0) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    NeoPartBurst(a0);
}

/* $03C3E2. State $10, the fade's step, the hit box, the scroll, after +$48 frames state $12
 * with $70, the blank tiles, the side piece at $C9E0 a spark (sub_2A79E, the art $E953C)
 * thrown backward at 1.125. */
void NeoDieBody(uint16_t obj)
{
    NeoFadeStep(obj);
    NeoHitBox(obj);
    NeoScroll(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x70);
    NeoBlankTiles(obj);
    uint16_t a0 = 0xC9E0;
    wr32(O(a0, 8), 0xE953C);
    wr32(O(a0, 0x18), 0xFFFEE000u);
    if (rd16(O(obj, 0x54))) wr32(O(a0, 0x18), 0u - rd32(O(a0, 0x18)));
    Spark88(a0);
}

/* $03C428. State $12, the fade's step, the hit box, the scroll, every 4 frames a spark
 * (sub_2A79E, $E953C, rising at -0.9375) in a free slot of the 28 from $CF80 at a random
 * spot within $20 across ($20 further right facing right) and $10 up of the boss, with sound
 * $BC every 8 frames (then nothing more), after +$48 frames state $14 with $10, +$62 $1000,
 * the chunks at $3CEA0 drawn. */
void NeoDieSparks(uint16_t obj)
{
    NeoFadeStep(obj);
    NeoHitBox(obj);
    NeoScroll(obj);
    if (!(rd16(v_gameFrames) & 3)) {
        uint16_t a0, type;
        if (FreeSlot28(&a0, &type)) {
            wr32(O(a0, 8), 0xE953C);
            wr32(O(a0, 0x1C), 0xFFFF1000u);
            Spark88(a0);
            wr8(O(a0, 0x20), 0);
            uint16_t d0 = (uint16_t)((rd8(v_random) & 0x3F) - 0x20 + rd16(O(obj, 0x10)));
            uint16_t d1 = (uint16_t)(rd8(v_random + 1) & 0x1F);
            d1 = (uint16_t)(d1 - 0x10);
            if (rd16(O(obj, 0x54))) d0 = (uint16_t)(d0 + 0x20);
            d1 = (uint16_t)(d1 + rd16(O(obj, 0x14)));
            wr16(O(a0, 0x10), d0);
            wr16(O(a0, 0x14), d1);
            if (!(rd16(v_gameFrames) & 7)) {
                QueueSoundUnless2(0xBC);
                return;
            }
        }
    }
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 0x62), 0x1000);
    DrawChunks(0x03CEA0);
}

/* $03C4CA. State $14, after +$48 frames state $16, the stage's state on, its timer $5C, the
 * scroll. */
void NeoDieWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(v_stageStep, (uint16_t)(rd16(v_stageStep) + 2));
        wr16(v_stageTimer, 0x5C);
    }
    NeoDieScroll(obj);
}

/* $03C4DE. State $16, the scroll. */
void NeoDieScroll(uint16_t obj)
{
    NeoScroll(obj);
}

/* $03C4E2. State $18 (never ran, from the listing), the hold-on itself, no heading, at rest,
 * pad 1's up and down move it a pixel a frame with the heading -$20 or $20, left and right
 * 2 a frame with the facing, the flying script, the parts placed. */
void NeoPlayerControlled(uint16_t obj)
{
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr16(O(obj, 0x23E), 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    if (bit8(v_padHeld, 0)) {
        wr16(O(obj, 0x1C), 0xFFFF);
        wr16(O(obj, 0x23E), 0xFFE0);
    }
    if (bit8(v_padHeld, 1)) {
        wr16(O(obj, 0x1C), 1);
        wr16(O(obj, 0x23E), 0x20);
    }
    if (bit8(v_padHeld, 3)) {
        wr16(O(obj, 0x18), 2);
        wr16(O(obj, 0x54), 0x100);
        NeoFace(obj);
    }
    if (bit8(v_padHeld, 2)) {
        wr16(O(obj, 0x18), 0xFFFE);
        wr16(O(obj, 0x54), 0);
        NeoFace(obj);
    }
    NeoScript(obj, SCRIPT_FLY);
    NeoPlace(obj);
}

/* loc_3C57A, the flight's common start, the hold-on itself, the wings' art $EBC18, then
 * state $1A's frame (`c` the caller's charge) */
static void neo_fly_begin(uint16_t obj, uint32_t c)
{
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr32(O(obj, 0x1E8), 0xEBC18);
    wr32(O(obj, 0x368), 0xEBC18);
    cpu_charge_insn(c + 12 + 12 + 24 + 24);
    NeoFly(obj);
}

/* loc_3C55C, the flight, state $1A, the bob reset, no dash, $40 to $43F frames */
static void neo_fly_start(uint16_t obj, uint32_t c)
{
    wr16(O(obj, 4), 0x1A);
    wr16(O(obj, 0x17E), 0);
    wr16(O(obj, 0x1DC), 0);
    wr16(O(obj, 0x1DE), (uint16_t)((rd16(v_random) & 0x3FF) + 0x40));
    neo_fly_begin(obj, c + 16 + 16 + 16 + 12 + 8 + 8 + 12);
}

/* $03C592. State $1A, after +$1DE frames the turn at once, the bob, the player's distance
 * from the tail's head and the steering, still in the state, the flying script and the parts
 * placed. */
void NeoFly(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 46 on entry, 104 on leaving) */
    wr16(O(obj, 0x1DE), (uint16_t)(rd16(O(obj, 0x1DE)) - 1));
    if ((int16_t)rd16(O(obj, 0x1DE)) < 0) { neo_turn_start(obj, 16 + 10); return; }
    cpu_charge_insn(16 + 12 + 18);
    NeoBob(obj);
    uint16_t dx;
    cpu_charge_insn(18);
    uint16_t d0 = NeoTailDistance(obj, &dx);
    cpu_charge_insn(18);
    NeoSteer(obj, d0, dx);
    if (rd16(O(obj, 4)) != 0x1A) { cpu_charge_insn(16 + 8 + 16); return; }
    neo_script_place(obj, SCRIPT_FLY, 16 + 10);
}

/* $03C5BC. The steering, `dist` the distance and `dx` the player's x from the tail's head
 * (dist $40 more on frames with bit 8 set), the player behind the facing turns it at once,
 * facing right and not dashing (+$1DC) the x speed up to 2.75 by $3200 and the dash check,
 * dashing, +$11C frames of braking by $4200 down to -3.875, then the dash off, facing left
 * the same the other way, the dash check only under $E4 away. */
void NeoSteer(uint16_t obj, uint16_t dist, uint16_t dx)
{
    /* charged by instruction, paid before each call (the fit was 204 on entry, 12 on leaving) */
    uint16_t d6 = rd8(v_random);
    uint16_t d7 = (uint16_t)(((int16_t)rd16(v_gameFrames) >> 2) & 0x40);
    dist = (uint16_t)(dist + d7);
    uint32_t c = 12 + 12 + 12 + 10 + 8 + 4 + 12;
    if (rd16(O(obj, 0x54))) {
        c += 12 + 4;
        if ((int16_t)dx < 0) { neo_turn_start(obj, c + 10); return; }
        c += 12 + 12;
        if (!rd16(O(obj, 0x1DC))) {
            c += 8 + 24;
            if ((int32_t)(rd32(O(obj, 0x18)) - 0x2C000) < 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x3200); c += 8 + 32; }
            else c += 10;
            cpu_charge_insn(c + 18);
            NeoDashCheck(obj, dist, d6);
            cpu_charge_insn(16);
            return;
        }
        c += 10 + 16;
        wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
        if ((int16_t)rd16(O(obj, 0x11C)) < 0) { wr16(O(obj, 0x1DC), 0); cpu_charge_insn(c + 8 + 16 + 16); return; }
        c += 10 + 24;
        if ((int32_t)(rd32(O(obj, 0x18)) - 0xFFFC2000u) >= 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0xFFFFBE00u); c += 8 + 32; }
        else c += 10;
        cpu_charge_insn(c + 16);
        return;
    }
    c += 10 + 4;
    if ((int16_t)dx >= 0) { neo_turn_start(obj, c + 10); return; }
    c += 12 + 12;
    if (!rd16(O(obj, 0x1DC))) {
        c += 8 + 24;
        if ((int32_t)(rd32(O(obj, 0x18)) - 0xFFFD4000u) >= 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0xFFFFCE00u); c += 8 + 32; }
        else c += 10;
        c += 8;
        if ((int16_t)(dist - 0xE4) < 0) {
            cpu_charge_insn(c + 8 + 18);
            NeoDashCheck(obj, dist, d6);
            cpu_charge_insn(16);
        } else cpu_charge_insn(c + 10 + 16);
        return;
    }
    c += 10 + 16;
    wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) - 1));
    if ((int16_t)rd16(O(obj, 0x11C)) < 0) { wr16(O(obj, 0x1DC), 0); cpu_charge_insn(c + 10 + 16 + 16); return; }
    c += 8 + 24;
    if ((int32_t)(rd32(O(obj, 0x18)) - 0x3E000) < 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x4200); c += 8 + 32; }
    else c += 10;
    cpu_charge_insn(c + 16);
}

/* $03C660. Under $D4 away, on frames with bit 9 set and bit 0 clear the swoop at once, else
 * a dash (+$1DC 2 up) of 3 to 18 frames (+$11C) by `rnd`. */
void NeoDashCheck(uint16_t obj, uint16_t dist, uint16_t rnd)
{
    /* charged by instruction (the fit was 36) */
    if ((int16_t)(dist - 0xD4) >= 0) { cpu_charge_insn(8 + 10 + 16); return; }
    uint16_t d0 = rd16(v_gameFrames);
    uint32_t c = 8 + 8 + 12 + 10;
    if (d0 & 0x200) {
        c += 8 + 8;
        if (!(d0 & 1)) { neo_swoop_start(obj, c + 10); return; }
        c += 12;
    } else c += 10;
    wr16(O(obj, 0x1DC), (uint16_t)(rd16(O(obj, 0x1DC)) + 2));
    rnd = (uint16_t)((rnd & 0xF) + 3);
    wr16(O(obj, 0x11C), rnd);
    cpu_charge_insn(c + 16 + 8 + 4 + 12 + 16);
}

/* $03C688. The bob, +$17E its way (0 up, 2 down), y's speed $1E00 a frame toward -1.125 or
 * 1.125, going up under y $B0 (or under $C6 one frame in 8) it turns down, going down from
 * $DC (or from $C6 one frame in 8) it turns up. */
void NeoBob(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 170) */
    uint16_t d7 = rd16(O(obj, 0x14));
    uint32_t d6 = rd32(O(obj, 0x1C));
    uint16_t d0 = rd16(v_random);
    int up = !rd16(O(obj, 0x17E));
    uint32_t c = 12 + 16 + 12 + 12 + (up ? 12 : 10);
    for (;;) {
        if (up) {
            wr16(O(obj, 0x17E), 0);
            c += 16 + 8;
            if ((int16_t)(d7 - 0xB0) < 0) { up = 0; c += 10; continue; }
            c += 8 + 8;
            if ((int16_t)(d7 - 0xC6) < 0) {
                c += 8 + 8;
                d0 &= 7;
                if (!d0) { up = 0; c += 10; continue; }
                c += 8;
            } else c += 10;
            c += 14;
            if ((int32_t)(d6 - 0xFFFEE000u) < 0) { cpu_charge_insn(c + 10 + 16); return; }
            d6 += 0xFFFFE200u;
            wr32(O(obj, 0x1C), d6);
            cpu_charge_insn(c + 8 + 16 + 16 + 16);
            return;
        }
        wr16(O(obj, 0x17E), 2);
        c += 16 + 8;
        if ((int16_t)(d7 - 0xDC) >= 0) { up = 1; c += 10; continue; }
        c += 8 + 8;
        if ((int16_t)(d7 - 0xC6) >= 0) {
            c += 8 + 8;
            d0 &= 7;
            if (!d0) { up = 1; c += 10; continue; }
            c += 8;
        } else c += 10;
        c += 14;
        if ((int32_t)(d6 - 0x12000) >= 0) { cpu_charge_insn(c + 10 + 16); return; }
        d6 += 0x1E00;
        wr32(O(obj, 0x1C), d6);
        cpu_charge_insn(c + 8 + 16 + 16 + 16);
        return;
    }
}

/* loc_3C6F2, the turn, state $1C, the wings' art $EBC18, the hold-on itself, the script from
 * its start, then its frame (`c` the caller's charge) */
static void neo_turn_start(uint16_t obj, uint32_t c)
{
    wr16(O(obj, 4), 0x1C);
    wr32(O(obj, 0x1E8), 0xEBC18);
    wr32(O(obj, 0x368), 0xEBC18);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    cpu_charge_insn(c + 16 + 24 + 24 + 12 + 12 + 16 + 16);
    NeoTurn(obj);
}

/* $03C71A. State $1C, y's speed $E00 up, facing left, past x $E80 in the stage the return
 * at once, else the x speed $4200 toward -5.375, facing right, short of $1120 the return,
 * else toward 5.375, the turning script, the parts placed. */
void NeoTurn(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 148 on entry, 10 on leaving) */
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0xE00);
    uint32_t c = 32 + 12;
    if (!rd16(O(obj, 0x54))) {
        c += 8 + 16;
        if ((int16_t)(rd16(O(obj, 0xBC)) - 0xE80) < 0) { neo_return_start(obj, c + 10); return; }
        c += 12 + 24;
        if ((int32_t)(rd32(O(obj, 0x18)) - 0xFFFAA000u) >= 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0xFFFFBE00u); c += 8 + 32 + 10; }
        else c += 10;
    } else {
        c += 10 + 16;
        if ((int16_t)(rd16(O(obj, 0xBC)) - 0x1120) >= 0) { neo_return_start(obj, c + 10); return; }
        c += 12 + 24;
        if ((int32_t)(rd32(O(obj, 0x18)) - 0x56000) < 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x4200); c += 8 + 32; }
        else c += 10;
    }
    neo_script_place(obj, SCRIPT_TURN, c);
}

/* loc_3C770, the return, state $1E, y $C0, at rest, the hold-on itself, $20 to $5F frames,
 * facing right left of x $FD0 in the stage, its facing's set-up, then its frame */
static void neo_return_start(uint16_t obj, uint32_t c)
{
    wr16(O(obj, 4), 0x1E);
    wr16(O(obj, 0x14), 0xC0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 0x48), obj);
    wr16(O(obj, 0x4A), obj);
    wr16(O(obj, 0x1DE), (uint16_t)((rd16(v_random) & 0x3F) + 0x20));
    wr16(O(obj, 0x54), 0);
    c += 16 + 16 + 24 + 24 + 12 + 12 + 12 + 8 + 8 + 12 + 16 + 16;
    if ((int16_t)(rd16(O(obj, 0xBC)) - 0xFD0) < 0) { wr16(O(obj, 0x54), 0x100); c += 8 + 16; } else c += 10;
    cpu_charge_insn(c + 18);
    NeoFace(obj);
    NeoReturn(obj);
}

/* $03C7B2. State $1E, +$1DE frames of the flying script and the parts placed, then by
 * v_random's bit 0 the dive or the flight, at once. */
void NeoReturn(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 56 on entry, 10 on leaving) */
    wr16(O(obj, 0x1DE), (uint16_t)(rd16(O(obj, 0x1DE)) - 1));
    if ((int16_t)rd16(O(obj, 0x1DE)) >= 0) { neo_script_place(obj, SCRIPT_FLY, 16 + 10); return; }
    if (!(rd16(v_random) & 1)) neo_dive_start(obj, 16 + 8 + 12 + 8 + 10);
    else neo_fly_start(obj, 16 + 8 + 12 + 8 + 12 + 10);
}

/* loc_3C7D6, the swoop, state $20, rising at -3, +6 0, the script from its start, then its
 * frame */
static void neo_swoop_start(uint16_t obj, uint32_t c)
{
    wr16(O(obj, 4), 0x20);
    wr32(O(obj, 0x1C), 0xFFFD0000u);
    wr16(O(obj, 6), 0);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    cpu_charge_insn(c + 16 + 24 + 16 + 16 + 16);
    NeoSwoop(obj);
}

/* $03C7F2. State $20, at y $A0 and over, the x speed toward and then at -2.125 (right) or
 * 2.125 (left), the swooping script, the parts placed, the wings' beat $EBBCA, else state
 * $22 with the script from its start, at rest in x, +$11C $E000 (-$2000 facing right), at
 * once. */
void NeoSwoop(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 136 on entry, 58 on leaving) */
    if ((int16_t)(rd16(O(obj, 0x14)) - 0xA0) >= 0) {
        uint32_t c = 16 + 8 + 12;
        if (rd16(O(obj, 0x54))) {
            c += 8 + 24;
            if ((int32_t)(rd32(O(obj, 0x18)) - 0xFFFDE000u) >= 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0xFFFFDE00u); c += 8 + 32; }
            else c += 10;
            wr32(O(obj, 0x18), 0xFFFDE000u);
            c += 24 + 10;
        } else {
            c += 10 + 24;
            if ((int32_t)(rd32(O(obj, 0x18)) - 0x22000) < 0) { wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x2200); c += 8 + 32; }
            else c += 10;
            wr32(O(obj, 0x18), 0x22000);
            c += 24;
        }
        cpu_charge_insn(c + 8 + 4 + 18);
        NeoScript(obj, SCRIPT_SWOOP);
        cpu_charge_insn(18);
        NeoPlace(obj);
        wr32(O(obj, 0x3C8), 0xEBBCA);
        cpu_charge_insn(24 + 16);
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, 0x11C), 0xE000);
    uint32_t c = 16 + 10 + 16 + 16 + 16 + 24 + 16 + 12;
    if (rd16(O(obj, 0x54))) { wr16(O(obj, 0x11C), (uint16_t)-rd16(O(obj, 0x11C))); c += 8 + 16; } else c += 10;
    cpu_charge_insn(c);
    NeoSwoopDown(obj);
}

/* loc_3C8AE, the script at `script`, the parts placed, the wings' beat $EBBB8, their art
 * $EBC18 before entry 2 else $EBC0C (the other on the other wing), `c` the caller's charge */
static void neo_swoop_frame(uint16_t obj, uint32_t script, uint32_t c)
{
    cpu_charge_insn(c + 18);
    NeoScript(obj, script);
    cpu_charge_insn(18);
    NeoPlace(obj);
    wr32(O(obj, 0x3C8), 0xEBBB8);
    uint32_t d0 = 0xEBC0C, d1 = 0xEBC18;
    c = 24 + 12 + 12 + 16;
    if ((int16_t)(rd16(O(obj, 6)) - 2) < 0) {
        uint32_t t = d0; d0 = d1; d1 = t;
        c += 8 + 6;
    } else c += 10;
    wr32(O(obj, 0x1E8), d0);
    wr32(O(obj, 0x368), d1);
    cpu_charge_insn(c + 16 + 16 + 16);
}

/* $03C870. State $22, under y $D8, the x speed +$11C more a frame, y's up to 4 by $4800,
 * sound $D1 every 8 frames, the diving down script's frame, else state $24 with +$11C
 * doubled, at once. */
void NeoSwoopDown(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 190 on entry, 142 on leaving) */
    if ((int16_t)(rd16(O(obj, 0x14)) - 0xD8) >= 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x11C), (uint16_t)(rd16(O(obj, 0x11C)) << 1));
        cpu_charge_insn(16 + 10 + 16 + 12 + 8 + 12);
        NeoSwoopUp(obj);
        return;
    }
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + (uint32_t)(int32_t)(int16_t)rd16(O(obj, 0x11C)));
    uint32_t c = 16 + 8 + 12 + 4 + 24 + 24;
    if ((int32_t)(rd32(O(obj, 0x1C)) - 0x40000) < 0) { wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4800); c += 8 + 32; }
    else c += 10;
    c += 12 + 8;
    if (!(rd16(v_gameFrames) & 7)) { cpu_charge_insn(c + 8 + 8 + 20); QueueSoundUnless2(0xD1); c = 0; }
    else c += 10;
    neo_swoop_frame(obj, SCRIPT_DOWN, c + 8 + 4);
}

/* $03C8EC. State $24, under y $B8 the flight (state $1A, +$17E 2, no dash) at once, else
 * the x speed +$11C less a frame, y's down to -2.5 by $4800, the pulling up script's frame. */
void NeoSwoopUp(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 156 on entry, 144 on leaving) */
    if ((int16_t)(rd16(O(obj, 0x14)) - 0xB8) < 0) {
        wr16(O(obj, 4), 0x1A);
        wr16(O(obj, 0x17E), 2);
        wr16(O(obj, 0x1DC), 0);
        neo_fly_begin(obj, 16 + 8 + 16 + 16 + 16 + 10);
        return;
    }
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - (uint32_t)(int32_t)(int16_t)rd16(O(obj, 0x11C)));
    uint32_t c = 16 + 10 + 12 + 4 + 24 + 24;
    if ((int32_t)(rd32(O(obj, 0x1C)) - 0xFFFD8000u) >= 0) { wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x4800); c += 8 + 32; }
    else c += 10;
    neo_swoop_frame(obj, SCRIPT_UP, c + 8 + 4 + 10);
}

/* loc_3C92E, the dive, state $26, the script from its start, +6 0, at rest, then its frame */
static void neo_dive_start(uint16_t obj, uint32_t c)
{
    wr16(O(obj, 4), 0x26);
    wr16(O(obj, 0x58), 0);
    wr16(O(obj, 0xC), 0xFFFF);
    wr16(O(obj, 6), 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    cpu_charge_insn(c + 16 + 16 + 16 + 16 + 24 + 24);
    NeoDive(obj);
}

/* $03C94A. State $26, facing left from x $FA0 in the stage, or right short of $1000, the
 * claws, the hold-on the claw at $C800 (from entry 5, $C980), the claw's y $BC below the
 * camera's, the diving script, the parts placed, both claws' arts, else falling at 1.125
 * and 1.125 along the facing, the turn at once. */
void NeoDive(uint16_t obj)
{
    /* charged by instruction, paid before each call, the second claw's art run into (the fit
     * was 182 on entry, 52 on leaving) */
    int claws;
    uint32_t c = 12;
    if (!rd16(O(obj, 0x54))) {
        claws = (int16_t)(rd16(O(obj, 0xBC)) - 0xFA0) >= 0;
        c += 8 + 16 + (claws ? 10 : 8);
    } else {
        claws = (int16_t)(rd16(O(obj, 0xBC)) - 0x1000) < 0;
        c += 10 + 16 + (claws ? 12 : 10);
    }
    if (!claws) {
        wr32(O(obj, 0x1C), 0x12000);
        wr32(O(obj, 0x18), 0x12000);
        c += 24 + 24 + 12;
        if (rd16(O(obj, 0x54))) { wr32(O(obj, 0x18), 0u - rd32(O(obj, 0x18))); c += 12 + 24 + 10; }
        else c += 10;
        neo_turn_start(obj, c);
        return;
    }
    uint16_t a0 = 0xC800, a1 = 0xC980;
    c += 8 + 8 + 16;
    if ((int16_t)(rd16(O(obj, 6)) - 5) >= 0) {
        uint16_t t = a0; a0 = a1; a1 = t;
        c += 8 + 6;
    } else c += 10;
    wr16(O(obj, 0x48), a0);
    wr16(O(obj, 0x4A), a0);
    wr16(O(a0, 0x14), (uint16_t)(rd16(v_camY) + 0xBC));
    cpu_charge_insn(c + 12 + 12 + 12 + 8 + 12 + 8 + 4 + 18);
    NeoScript(obj, SCRIPT_DIVE);
    cpu_charge_insn(18);
    NeoPlace(obj);
    cpu_charge_insn(8 + 18);
    NeoClawArt(0xC800);
    cpu_charge_insn(8);
    NeoClawArt(0xC980);
}

/* $03C9C0. The claw's art $EBC0C, or $EBC18 when its y is at $B2 below the camera's or
 * lower. */
void NeoClawArt(uint16_t claw)
{
    /* charged by instruction (the fit was 84) */
    wr32(O(claw, 8), 0xEBC0C);
    uint16_t d0 = (uint16_t)(rd16(v_camY) + 0xB2);
    if ((int16_t)(d0 - rd16(O(claw, 0x14))) < 0) { cpu_charge_insn(24 + 12 + 8 + 12 + 10 + 16); return; }
    wr32(O(claw, 8), 0xEBC18);
    cpu_charge_insn(24 + 12 + 8 + 12 + 8 + 24 + 16);
}

/* $03C9E0. The player's distance (sub_1B410) from the tail's head at $CA40 (a5 then the
 * boss's slot again). -> d0 the distance, d1 the player's x from it */
uint16_t NeoTailDistance(uint16_t obj, uint16_t *dx)
{
    /* charged by instruction (movea.w, jsr, movea.w, rts) */
    (void)obj;
    uint16_t dy;
    uint32_t one;
    cpu_charge_insn(8 + 20);
    uint16_t d = PlayerDistance(TAIL_HEAD, dx, &dy, &one);
    cpu_charge_insn(8 + 16);
    return d;
}

static void neo_tiles(uint16_t obj);

/* $03C9F0. The boss's own box (+$A0 $E, $10 facing right, +$A4 $1C), its place in the
 * metasprite (+$40, +$44) 0, the parts from $C6E0 placed and the 9 objects from the boss on
 * screen (sub_343D6), the scroll, the heading, the tail, the tiles. */
void NeoPlace(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 140 on entry, 990 on leaving,
     * the tiles' time with it) */
    uint32_t c = 16 + 16 + 12;
    wr16(O(obj, 0xA0), 0xE);
    wr16(O(obj, 0xA4), 0x1C);
    if (rd16(O(obj, 0x54))) { wr16(O(obj, 0xA0), 0x10); c += 8 + 16; } else c += 10;
    wr16(O(obj, 0x40), 0);
    wr16(O(obj, 0x44), 0);
    wr16(v_scratch, 8);
    cpu_charge_insn(c + 16 + 16 + 8 + 4 + 4 + 16 + 20);
    MetaUpdateFrom(obj, 0xC6E0, 7, obj);
    cpu_charge_insn(18);
    NeoScroll(obj);
    cpu_charge_insn(18);
    NeoHeading(obj);
    cpu_charge_insn(18);
    NeoTail(obj);
    cpu_charge_insn(10);
    neo_tiles(obj);
}

/* $03CA3C. The wings' beat +$3C8 ($EBBCA on frames with bits 7 and 3 set, else $EBBB8), the
 * side pieces at $C9E0 (at (-46, 22), or (76, 22) facing right, plus a sway from WING_BEAT
 * by v_gameFrames, mirrored) and $CA40 (at (50, 10), or (-18, 10)), the heading +$23E into
 * the history at HEADINGS (36 words), the 8 tail segments from $CAA0, each heading (from
 * every fourth word of the history), nearer 0 by 28, 24, ... 0, added to the segment's angle
 * +$56, the segment at the scaled sines of its angle (x by the facing's half turn) from the
 * object before it. */
void NeoTail(uint16_t obj)
{
    /* charged by instruction (the fit was 3502) */
    uint32_t c = 24 + 12 + 10;
    wr32(O(obj, 0x3C8), 0xEBBB8);
    uint16_t d0 = rd16(v_gameFrames);
    if (!(d0 & 0x80)) c += 10;
    else if (c += 8 + 10, !(d0 & 8)) c += 10;
    else { c += 8 + 24; wr32(O(obj, 0x3C8), 0xEBBCA); }
    c += 92 + 56 + 28 + 48 + 32 + 36 * 30 + 4 + 76 + 4 + 16;   /* the history's loop, the last dbf and rts */
    d0 = rd16(v_gameFrames) & 6;
    int16_t d4 = (int8_t)rom8(WING_BEAT + d0), d5 = (int8_t)rom8(WING_BEAT + d0 + 1);
    uint16_t a0 = 0xC9E0;
    int16_t x = -46, y = 22;
    if (rd16(O(obj, 0x54))) {
        x = 76;
        d4 = (int16_t)-d4;
        c += 8 + 4 + 4;
    } else c += 10;
    x = (int16_t)(x + d4);
    y = (int16_t)(y + d5);
    wr16(O(a0, 0x10), (uint16_t)(x + rd16(O(obj, 0x10))));
    wr16(O(a0, 0x14), (uint16_t)(y + rd16(O(obj, 0x14))));
    a0 = TAIL_HEAD;
    x = 50;
    y = 10;
    if (rd16(O(obj, 0x54))) { x = -18; c += 8 + 4; } else c += 10;
    wr16(O(a0, 0x10), (uint16_t)(x + rd16(O(obj, 0x10))));
    wr16(O(a0, 0x14), (uint16_t)(y + rd16(O(obj, 0x14))));
    uint16_t a1 = HEADINGS;
    d0 = rd16(O(obj, 0x23E));
    for (int i = 0; i < 36; i++) {
        uint16_t d1 = rd16(a1);
        wr16(a1, d0);
        a1 = O(a1, 2);
        d0 = d1;
    }
    a0 = TAIL_HEAD;
    a1 = 0xCAA0;
    uint16_t a2 = HEADINGS + 6;
    uint16_t d4w = (uint16_t)(rd16(O(obj, 0x54)) << 1), d5w = 0x3FC, d6 = 28;
    uint32_t d2 = 0;
    for (int i = 0; i < 8; i++) {
        d0 = rd16(a2);
        c += 196;
        if (d0) {
            if ((int16_t)d0 >= 0) { d0 = (uint16_t)(d0 - d6); c += 8 + 8 + 10 + 4; }
            else { d0 = (uint16_t)(d0 + d6); c += 8 + 8 + 8 + 4 + 10; }
        } else c += 8 + 10;
        wr16(O(a1, 0x56), (uint16_t)(rd16(O(a1, 0x56)) + d0));
        d0 = rd16(O(a1, 0x56));
        uint16_t d1 = d0;
        d0 = (uint16_t)(d0 + d4w) & d5w;
        d1 &= d5w;
        uint32_t d3 = rd32((uint16_t)(SINES_Y + d1));
        d2 = rd32((uint16_t)(SINES_X + d0));
        d2 += rd32(O(a0, 0x10));
        d3 += rd32(O(a0, 0x14));
        wr32(O(a1, 0x10), d2);
        wr32(O(a1, 0x14), d3);
        if (d6) { d6 = (uint16_t)(d6 - 4); c += 8 + 4; } else c += 10;
        a0 = O(a0, 0x60);
        a1 = O(a1, 0x60);
        a2 = O(a2, 8);
    }
    reg_d2 = d2;
    cpu_charge_insn(c);
}

/* $03CB40. Every 16 frames the colours of the list at $3E12 a step toward FADE_COLOURS'. */
void NeoFadeStep(uint16_t obj)
{
    (void)obj;
    if (rd16(v_gameFrames) & 0xF) return;
    FadeListToColours(PALETTE_LIST, FADE_COLOURS);
}

/* $03CB98. y no lower than $FE. The raster table at RASTER, from the camera's y less $60 over
 * 8 plus 16 words down by 8 from 0, then the rest of 8 the camera's y negated, 9 words (fewer
 * above the top) from the entry of y less $C0 over 4, 88 less y. The H-scroll from HSCROLL
 * plane B's words, the camera's y less $60 (no less than 0) plus $9D of them x plus $120 (or
 * $148, $118 facing right, with x at $200 and over or under $28), then the camera's x negated
 * to the table's end. */
void NeoScroll(uint16_t obj)
{
    /* charged by instruction (the 68000's times, cmpi.w #,d16(a5) 16, move.w d16(a5) 12, the
     * loops' move.w d0,(a0)+ 8, addq.w #4,a0 8, cmpa.w # 10, dbf 10 or 14), the fit was 7524 */
    uint32_t c = 16;
    if ((int16_t)(rd16(O(obj, 0x14)) - 0xFE) >= 0) { wr16(O(obj, 0x14), 0xFE); c += 8 + 16; } else c += 10;
    uint16_t a0 = RASTER, d0 = 0;
    uint16_t d7 = (uint16_t)((int16_t)(uint16_t)(rd16(v_camY) - 0x60) >> 3);
    uint16_t d6 = (uint16_t)(7 - d7);
    d7 = (uint16_t)(d7 + 0xF);
    c += 8 + 4 + 12 + 8 + 12 + 4 + 4 + 8;
    do {
        wr16(a0, d0);
        a0 = O(a0, 2);
        d0 = (uint16_t)(d0 - 8);
        c += 8 + 4 + 10;
    } while (--d7 != 0xFFFF);
    d0 = (uint16_t)-rd16(v_camY);
    c += 4 + 12 + 4;
    do {
        wr16(a0, d0);
        a0 = O(a0, 2);
        c += 8 + 10;
    } while (--d6 != 0xFFFF);
    d7 = 8;
    d0 = (uint16_t)((int16_t)(uint16_t)((rd16(O(obj, 0x14)) - 0xC0) & 0xFFF8) >> 2);
    int rows = 1;
    c += 4 + 4 + 12 + 8 + 8 + 10;                         /* (the dbf expired), moveq, move.w, subi.w, andi.w, asr.w #2 */
    if ((int16_t)d0 < 0) {
        d0 = (uint16_t)((int16_t)d0 >> 1);
        d7 = (uint16_t)(d7 + d0);
        c += 8 + 8 + 4;
        if ((int16_t)d7 < 0) { rows = 0; c += 10; } else c += 8 + 8 + 10;
        d0 = RASTER;
    } else {
        d0 = (uint16_t)(d0 + RASTER);
        c += 10 + 8;
    }
    if (rows) {
        a0 = d0;
        d0 = (uint16_t)(88 - rd16(O(obj, 0x14)));
        c += 4 + 4 + 12;
        do {
            wr16(a0, d0);
            a0 = O(a0, 2);
            c += 8 + 10;
        } while (--d7 != 0xFFFF);
        c += 4;
    }
    a0 = HSCROLL + 0xA;
    d7 = (uint16_t)(rd16(v_camY) - 0x60);
    c += 8 + 12 + 8;
    if ((int16_t)d7 < 0) { d7 = 0; c += 8 + 4; } else c += 10;
    d7 = (uint16_t)(d7 + 0x9C);
    d0 = (uint16_t)(0x120 + rd16(O(obj, 0x10)));
    c += 8 + 8 + 12 + 16;
    if ((int16_t)(rd16(O(obj, 0x10)) - 0x200) >= 0 || (int16_t)(rd16(O(obj, 0x10)) - 0x28) < 0) {
        c += (int16_t)(rd16(O(obj, 0x10)) - 0x200) >= 0 ? 10 : 8 + 16 + 8;
        d0 = 0x148;
        c += 8 + 12;
        if (rd16(O(obj, 0x54))) { d0 = 0x118; c += 8 + 8; } else c += 10;
    } else c += 8 + 16 + 10;
    do {
        wr16(a0, d0);
        a0 = O(a0, 4);
        c += 8 + 8 + 10;
    } while (--d7 != 0xFFFF);
    d0 = (uint16_t)-rd16(v_camX);
    c += 4 + 12 + 4;
    do {
        wr16(a0, d0);
        a0 = O(a0, 4);
        c += 8 + 8 + 10 + 10;
    } while ((int16_t)(a0 - 0xE78A) < 0);
    cpu_charge_insn(c - 2 + 16);                          /* (the last bmi.s not taken), rts */
}

/* loc_3CC92, the 28 tiles staged (v_tileStage) queued to VRAM $EB80 (the source halved as
 * bytes, an arithmetic shift of the high byte), the staging cursor $38 on */
static void neo_tiles_dma(void)
{
    uint16_t q = rd16(v_dmaQueue);
    q = O(q, -2); wr16(q, 0x83);
    q = O(q, -2); wr16(q, 0x6B80);
    uint8_t d2 = rd8(v_tileStage), d3 = rd8(v_tileStage + 1);
    uint8_t carry = d2 & 1;
    d2 = (uint8_t)((int8_t)d2 >> 1);
    d3 = (uint8_t)((d3 >> 1) | (carry << 7));
    q = O(q, -1); wr8(q, d3);
    q = O(q, -1); wr8(q, 0x95);
    q = O(q, -1); wr8(q, d2);
    q = O(q, -1); wr8(q, 0x96);
    q = O(q, -4); wr32(q, 0x8F02977Fu);
    q = O(q, -4); wr32(q, 0x9400931Cu);
    wr16(v_dmaQueue, q);
    wr16(v_tileStage, (uint16_t)(rd16(v_tileStage) + 0x38));
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | d2;
}

/* $03CC56. 28 blank tiles ($193) staged and queued. */
void NeoBlankTiles(uint16_t obj)
{
    (void)obj;
    uint16_t a0 = rd16(v_tileStage);
    for (int i = 0; i < 28; i++, a0 = O(a0, 2)) wr16(a0, 0x193);
    neo_tiles_dma();
}

/* loc_3CC66, the 28 tiles from TILES_EVEN (frames with bit 1 set) or TILES_ODD, the second
 * half facing right, staged and queued */
static void neo_tiles(uint16_t obj)
{
    /* (charged by instruction for NeoPlace, the DMA's 204 with it) */
    uint32_t c = 12 + 4 + 8 + 4 + 16 + 12 + 28 * 22 + 4 + 204;
    uint16_t a0 = rd16(v_tileStage);
    uint32_t a1 = TILES_EVEN;
    if (!bit8(v_gameFrames + 1, 1)) { a1 = TILES_ODD; c += 8 + 8 + 4; } else c += 10;
    if (rd16(O(obj, 0x54))) { a1 += 0x38; c += 8 + 16; } else c += 10;
    for (int i = 0; i < 28; i++, a0 = O(a0, 2), a1 += 2) wr16(a0, rom16(a1));
    neo_tiles_dma();
    cpu_charge_insn(c);
}

/* $03CDAE. The heading +$23E, 0, on frames with v_random's bits 0-3 clear nothing, else by
 * the tail's root angle (+$536, a quarter of the circle), not turning (+$17C 0), under $200
 * up (-$20), from $340 the turn on one time in 4 (else up), between the turn on (+$17C 2),
 * turning, from $200 down ($20), under $C0 down one time in 4 (8 on frames with bit 8 set)
 * else the turn off, between the turn off. */
void NeoHeading(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 138) */
    wr16(O(obj, 0x23E), 0);
    uint16_t d0 = rd16(O(obj, 0x536)) & 0x3FC;
    uint16_t d1 = rd16(v_random) & 0xF;
    uint32_t c = 16 + 12 + 8 + 12 + 8;
    if (!d1) { cpu_charge_insn(c + 10 + 16); return; }
    c += 8 + 12;
    if (!rd16(O(obj, 0x17C))) {
        c += 8 + 8;
        if ((int16_t)(d0 - 0x200) < 0) { wr16(O(obj, 0x23E), 0xFFE0); cpu_charge_insn(c + 10 + 16 + 16); return; }
        c += 8 + 8;
        if ((int16_t)(d0 - 0x340) >= 0) {
            d1 &= 3;
            c += 10 + 8;
            if (d1) { wr16(O(obj, 0x23E), 0xFFE0); cpu_charge_insn(c + 8 + 16 + 16); return; }
            c += 10;
        } else c += 8;
        wr16(O(obj, 0x17C), (uint16_t)(rd16(O(obj, 0x17C)) + 2));
        cpu_charge_insn(c + 16 + 16);
        return;
    }
    c += 10 + 8;
    if ((int16_t)(d0 - 0x200) >= 0) { wr16(O(obj, 0x23E), 0x20); cpu_charge_insn(c + 10 + 16 + 16); return; }
    c += 8 + 8;
    if ((int16_t)(d0 - 0xC0) < 0) {
        uint16_t d2 = 3;
        c += 10 + 4 + 16;
        if (bit8(v_gameFrames, 0)) { d2 = 7; c += 8 + 4; } else c += 10;
        reg_d2 = d2;
        d1 &= d2;
        c += 4;
        if (d1) { wr16(O(obj, 0x23E), 0x20); cpu_charge_insn(c + 8 + 16 + 16); return; }
        c += 10;
    } else c += 8;
    wr16(O(obj, 0x17C), 0);
    cpu_charge_insn(c + 16 + 16);
}

/* $03CE14. The facing's set-up, facing left, +$28 $E01CD42E, bit 11 of +2 on the part at
 * +$3CE and off the first, +$6A $E2F4, on the parts at +$12E, +$2AE, +$1EE, +$36E, off the 9
 * tail objects from $CA40, the chunks at $3CEAE drawn, facing right the other way, +$28
 * $E01CF040, +$6A $F4, the chunks at $3CEBC. */
void NeoFace(uint16_t obj)
{
    uint16_t a0 = TAIL_HEAD;
    if (!rd16(O(obj, 0x54))) {
        wr32(O(obj, 0x28), 0xE01CD42Eu);
        set8(O(obj, 0x3CE), 3);
        clr8(O(obj, 0x6E), 3);
        wr16(O(obj, 0x6A), 0xE2F4);
        set8(O(obj, 0x12E), 3);
        set8(O(obj, 0x2AE), 3);
        set8(O(obj, 0x1EE), 3);
        set8(O(obj, 0x36E), 3);
        for (int i = 0; i < 9; i++, a0 = O(a0, 0x60)) clr8(O(a0, 0xE), 3);
        DrawChunks(0x03CEAE);
        return;
    }
    wr32(O(obj, 0x28), 0xE01CF040u);
    clr8(O(obj, 0x3CE), 3);
    set8(O(obj, 0x6E), 3);
    wr16(O(obj, 0x6A), 0xF4);
    clr8(O(obj, 0x12E), 3);
    clr8(O(obj, 0x2AE), 3);
    clr8(O(obj, 0x1EE), 3);
    clr8(O(obj, 0x36E), 3);
    for (int i = 0; i < 9; i++, a0 = O(a0, 0x60)) set8(O(a0, 0xE), 3);
    DrawChunks(0x03CEBC);
}

/* $03CECA. n+1 objects from `slot`, each the type `type`, +$20 $18, the attribute `attr`,
 * and +$E, +8 and +$A from the three words at `desc`. -> the slot after them */
uint16_t NeoParts(uint16_t slot, uint32_t desc, uint16_t n, uint16_t type, uint16_t attr)
{
    /* (its loop branches back to its entry, its cost, 112, is a pass's, the rest charged here) */
    for (uint16_t i = 0; i <= n; i++) {
        if (i) cpu_charge(112);
        wr16(slot, type);
        wr8(O(slot, 0x20), 0x18);
        wr16(O(slot, 2), attr);
        wr16(O(slot, 0xE), rom16(desc));
        wr16(O(slot, 8), rom16(desc + 2));
        wr16(O(slot, 0xA), rom16(desc + 4));
        slot = O(slot, 0x60);
    }
    return slot;
}

/* an angle from a byte of ANGLES, twice it, in the circle */
static uint16_t angle_of(uint16_t at) { return (uint16_t)(rd8(at) << 1) & 0x1FE; }

/* $03CF0A. The pose script at `script` (as JokerScript's, the poses from POSES, +6 the
 * entries since the loop, +$A set on a new entry). Then the angles into the parts' +$56, 1-2
 * (a), 3-4 (a+b), 5-6 (c), 7-8 (c+d). */
void NeoScript(uint16_t obj, uint32_t script)
{
    wr16(O(obj, 0xA), 0);
    uint32_t c = 16 + 12;
    if ((int16_t)rd16(O(obj, 0xC)) >= 0) { c += 10; goto step; }
    c += 8;
    for (;;) {
        uint16_t d0 = rd16(O(obj, 0x58));
        c += 12;
        if ((int16_t)d0 < 0) { cpu_charge_insn(c + 10); goto angles; }
        c += 12 + 18;
        if (rom8(script + d0) == 0x80) {
            cpu_charge_insn(c + 8 + 14 + 20);
            QueueSoundUnless2(rom8(script + d0 + 1));
            wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 2));
            d0 = rd16(O(obj, 0x58));
            c = 16 + 12;
        } else {
            c += 10;
        }
        uint16_t d3 = rom16(script + d0);
        c += 14 + 8;
        if (d3 == 0xFFFE) {        /* (never ran) */
            wr16(O(obj, 0x58), d3);
            cpu_charge_insn(c + 8 + 12 + 16);
            return;
        }
        c += 10 + 8;
        if (d3 == 0xFFFF) {
            wr16(O(obj, 0x58), 0);
            wr16(O(obj, 6), 0);
            c += 8 + 16 + 16 + 10;
            continue;
        }
        wr16(v_scratch, d3);
        d3 &= 0xFF;
        uint32_t pose = POSES + (uint32_t)(int32_t)(int16_t)rom16(script + d0 + 2);
        cpu_charge_insn(c + 10 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
        NeoTween(obj, pose, d3);
        wr16(O(obj, 0xC), rd8(v_scratch));
        wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 4));
        wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) + 1));
        wr16(O(obj, 0xA), (uint16_t)(rd16(O(obj, 0xA)) + 1));
        c = 4 + 12 + 12 + 16 + 16 + 16 + 12;
        if ((int16_t)rd16(O(obj, 0xC)) < 0) { cpu_charge_insn(c + 10); goto angles; }
        c += 8;
        break;
    }
step:
    wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
    cpu_charge_insn(c + 16 + 8 + 4 + 20);
    AnglesStep(ANGLES, 3);
angles: {
        uint16_t d0, d1;
        d0 = angle_of(ANGLES);
        wr16(O(obj, 0x116), d0);
        wr16(O(obj, 0x176), d0);
        d1 = (uint16_t)((rd8(ANGLES + 4) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x1D6), d1);
        wr16(O(obj, 0x236), d1);
        d0 = angle_of(ANGLES + 8);
        wr16(O(obj, 0x296), d0);
        wr16(O(obj, 0x2F6), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0xC) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x356), d1);
        wr16(O(obj, 0x3B6), d1);
        /* 16 the setup, 196 the four parts, 16 the rts */
        cpu_charge_insn(16 + 196 + 16);
    }
}

/* $03CFE8. The pose at `pose` reached in `frames` (sub_348AA, 4 angles, the offsets at
 * POSE_OFFSETS), +$C the frames. */
void NeoTween(uint16_t obj, uint32_t pose, uint16_t frames)
{
    wr16(O(obj, 0xC), frames);
    AnglesTween(pose, POSE_OFFSETS, ANGLES, frames, 3);
}
