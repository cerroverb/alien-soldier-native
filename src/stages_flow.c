/* The stages' flows, each frame the stage's process (StageProcess) runs the state v_stageStep
 * names in the table of its group (v_stageGroup, StageFlowA-D), the player at $FFA400 as the
 * object (a5). A state scrolls the camera, waits for the camera or a timer, starts a boss's
 * approach, a transition, or the next stage. */
#include "game.h"
#define NO_CHARGE 0xFFFFFFFFu            /* top_frame_timed, the caller's own cost has this part */

#define PLAYER 0xA400
#define TRANSITION 0xC620            /* the transition's record (BeginTransition), its first word
                                        counts down while it runs */

static void next_step(void) { wr16(v_stageStep, (uint16_t)(rd16(v_stageStep) + 2)); }
static int cam_before(uint16_t x) { return (int16_t)(rd16(v_camX) - x) < 0; }

/* ---- the next stage ---- */

/* the stage done, v_stage on, the transition's bit cleared */
static void stage_on(void)
{
    wr16(0x820C, 0);
    wr16(v_stage, (uint16_t)(rd16(v_stage) + 2));
    clr8(v_spawnList, 7);
    wr8(0xA209, 0);
}

/* ($010390, inside AdvanceStage) The stage cleared, the results asked for ($FF8230 3,
 * $FF80F2 2, $FF80F4 $E000), the game paused ($80), then v_stage on. */
void EndStage(void)
{
    wr16(0x8230, 3);
    wr16(0x80F2, 2);
    wr16(0x80F0, 0);
    wr16(0x80F4, 0xE000);
    wr8(v_pauseFlags, 0x80);
    stage_on();
}

/* $0103B0. Once v_stageTimer is out, the next step, $50 frames, v_stage on. */
void AdvanceStage(void)
{
    if (rd16(v_stageTimer)) return;
    next_step();
    wr16(v_stageTimer, 0x50);
    stage_on();
}

static void preload_next(uint16_t frames)
{
    wr16(v_stageTimer, frames);
    next_step();
    wr8(0xA209, 0);
    wr16(v_stage, (uint16_t)(rd16(v_stage) + 2));
    LoadStageArt();
    wr16(v_stage, (uint16_t)(rd16(v_stage) - 2));
}

/* $0103DC. The next step in $2E frames, the next stage's art loaded meanwhile. */
void PreloadNextStage(void) { preload_next(0x2E); }

/* $0103D4. The same in $5C frames. */
void PreloadNextStageLong(void) { preload_next(0x5C); }

/* $00FF54. The boss's health and counter for the stage (the tables at $FF7E and $FFD2). */
void BossHealthInit(void)
{
    uint16_t stage = rd16(v_stage);
    wr16(v_bossHealthMax, rom16(0xFF7E + stage));
    wr16(v_bossHealth, rom16(0xFF7E + stage));
    wr16(v_bossCounterMax, rom16(0xFFD2 + stage));
    wr16(v_bossCounter, rom16(0xFFD2 + stage));
}

/* $00FF4A. The boss comes, the next step, $56 frames, its health. */
void BossApproach(void)
{
    next_step();
    wr16(v_stageTimer, 0x56);
    BossHealthInit();
}

/* $00FF16. The stage's process, unless $FF813E bit 7, the scroll tables, then the state. */
void StageProcess(void)
{
    /* charged by instruction (the 68000's times), paid before each call as the cartridge runs
       the median was 104 */
    if ((int8_t)rd8(0x813E) < 0) { cpu_charge_insn(12 + 8 + 16); return; }
    cpu_charge_insn(12 + 10 + 18);                        /* tst.b, bpl.s (taken), jsr */
    ScrollTables();
    cpu_charge_insn(4 + 8 + 12 + 12 + 18 + 8);            /* nop, movea.w, move.w x2, movea.l, jmp (a0) */
    uint16_t step = rd16(v_stageStep);
    switch (rom32(0xFF36 + rd16(v_stageGroup))) {
    case 0xC83E: StageFlowA(step, PLAYER); return;
    case 0xD90E: StageFlowB(PLAYER); return;
    case 0xE42C: StageFlowC(PLAYER); return;
    case 0xF0F0: StageFlowD(PLAYER); return;
    default: call68k_missing(rom32(0xFF36 + rd16(v_stageGroup))); return;
    }
}

/* ---- group A (the stages of v_stageGroup 0) ---- */

/* $00C83E. The state `step` (the table at $C84A). */
void StageFlowA(uint16_t step, uint16_t obj)
{
    call_object(0xC8C2 + (uint32_t)(int16_t)rom16(0xC84A + step), obj);
}

/* the camera after the player, plane B at a quarter, the boss once the camera reaches x */
static void scroll_to_boss(uint16_t obj, uint16_t x)
{
    ScrollRight(obj);
    ParallaxQuarter();
    if (!cam_before(x)) BossApproach();
}

/* the camera a pixel a frame up to x, then held there and the transition (data) begun */
static void scroll_to_hold(uint16_t x, uint32_t data)
{
    ScrollStep();
    ParallaxQuarter();
    if (cam_before(x)) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, x);
    wr16(v_camMinX, x);
    wr16(v_camMaxX, x);
    BeginTransition(data);
}

static void follow(uint16_t obj)
{
    CameraFollowX(obj);
    ParallaxQuarter();
}

void FlowA00(uint16_t obj) { next_step(); FlowA02(obj); }                    /* $00C8C2 */
void FlowA02(uint16_t obj) { scroll_to_boss(obj, 0x668); }                    /* $00C8C6 */
void FlowA04(uint16_t obj) { (void)obj; scroll_to_hold(0x6E8, 0x11366); }    /* $00C8DC */
void FlowA0A(uint16_t obj) { scroll_to_boss(obj, 0xB40); }                    /* $00C92E */
void FlowA0C(uint16_t obj) { (void)obj; scroll_to_hold(0xBC0, 0x1137A); }    /* $00C944 */
void FlowA18(uint16_t obj) { scroll_to_boss(obj, 0x1168); }                   /* $00C9E0 */
void FlowA1A(uint16_t obj) { (void)obj; scroll_to_hold(0x11E8, 0x1138E); }   /* $00C9F8 */
void FlowA22(uint16_t obj) { scroll_to_boss(obj, 0x1A78); }                   /* $00CACC */

/* $00C910. The next stage's art once the transition is over, the camera after the player. */
void FlowA06(uint16_t obj)
{
    if (!rd16(TRANSITION)) PreloadNextStage();
    follow(obj);
}

/* $00C922. The next stage once the timer is out. */
void FlowA08(uint16_t obj)
{
    AdvanceStage();
    follow(obj);
}

/* $00C978. */
void FlowA0E(uint16_t obj)
{
    if (!rd16(TRANSITION)) {
        wr16(v_camBY, 0);
        PreloadNextStageLong();
    }
    follow(obj);
}

/* $00C9B0. The camera after the player up to x $FC0, then a wait of $190 frames. */
void FlowA14(uint16_t obj)
{
    ScrollRight(obj);
    ParallaxQuarter();
    if (cam_before(0xFC0)) return;
    next_step();
    wr16(v_camX, 0xFC0);
    wr16(TRANSITION, 0x190);
}

/* $00C99A. Eight objects' +0 from $FFC680 ($60 apart) set to $10, then FlowA14. */
void FlowA12(uint16_t obj)
{
    next_step();
    for (uint16_t k = 0, at = 0xC680; k < 8; k++, at = (uint16_t)(at + 0x60)) wr16(at, 0x10);
    FlowA14(obj);
}

/* $00C9D4. The wait. */
void FlowA16(uint16_t obj)
{
    (void)obj;
    if (!rd16(TRANSITION)) next_step();
}

/* $00CA2C. Once the transition is over, no line scroll, a job list, the palettes, and a screen
 * drawn a row a frame (the descriptor at $CA8A). */
void FlowA1C(uint16_t obj)
{
    if (!rd16(TRANSITION)) {
        wr8(v_vdpRegs + 0x17, 0);
        wr8(v_scrollModeA, 0);
        wr8(v_scrollModeB, 0);
        wr16(0x808A, 0x8000);
        next_step();
        wr16(v_stageTimer, 0x2E);
        wr16(v_camBY, 0);
        uint32_t list = 0x11820;
        NextJob(&list);
        wr16(0x8220, 4);
        PaletteFromList(0x0B98C);
        wr32(v_rowPlane, 0xCA8A);
        wr16(v_rowX, 0);
        wr16(v_rowY, 0);
        wr16(v_rowCount, 0x1F);
    }
    CameraFollowX(obj);
}

/* $00CA9A. The screen's rows when no job runs, then the next stage. */
void FlowA1E(uint16_t obj)
{
    if (!((int16_t)rd16(v_jobKind) < 0)) {
        if ((int16_t)rd16(v_rowCount) < 0) AdvanceStage();
        else DrawNextRow();
    }
    CameraFollowX(obj);
}

/* $00CAB4. A sound, the next stage's art, then FlowA22. */
void FlowA20(uint16_t obj)
{
    QueueSoundUnless1(0x81);
    next_step();
    LoadStageArt();
    FlowA22(obj);
}

/* $00CB56. The line scroll table, 128 lines at plane B's x, 72 at the camera's. */
void LineScrollSplit(void)
{
    /* charged by instruction, 8 + 12 + 4 + 4, 18 a line (the last dbf 14), 12 + 4 + 4, the rts,
     * the fit of 3730 had the refresh in it */
    cpu_charge_insn(8 + 12 + 4 + 4 + 128 * 18 + 4 + 12 + 4 + 4 + 72 * 18 + 4 + 16);
    uint16_t at = v_hscrollLines;
    uint16_t v = (uint16_t)-rd16(v_camBX);
    for (int k = 0; k < 128; k++, at = (uint16_t)(at + 2)) wr16(at, v);
    v = (uint16_t)-rd16(v_camX);
    for (int k = 0; k < 72; k++, at = (uint16_t)(at + 2)) wr16(at, v);
}

/* $00CAE2. Held at x $1AF8, the planes by line, the transition, the line table. */
void FlowA24(uint16_t obj)
{
    (void)obj;
    ScrollStep();
    ParallaxQuarter();
    if (cam_before(0x1AF8)) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, 0x1AF8);
    wr16(v_camMinX, 0x1AF8);
    wr16(v_camMaxX, 0x1AF8);
    wr8(v_scrollModeA, 0x10);
    wr8(v_scrollModeB, 4);
    BeginTransition(0x113AA);
    LineScrollSplit();
}

/* $00CB26. Register 11 by line. */
void FlowA26(uint16_t obj)
{
    (void)obj;
    wr8(v_vdpRegs + 0x17, 3);
    ParallaxQuarter();
    LineScrollSplit();
}

/* $00CB8C. The camera after the player, the line table, plane B at x $C0. */
void FollowSplit(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 18 on entry, 70 on leaving) */
    cpu_charge_insn(18);
    CameraFollowX(obj);
    cpu_charge_insn(18);
    ParallaxQuarter();
    cpu_charge_insn(18);
    LineScrollSplit();
    wr16(v_camBX, 0xC0);
    cpu_charge_insn(16 + 16);
}

/* $00CB78. Then, the timer out, the next step and $FFA02A 2. */
void FlowA2A(uint16_t obj)
{
    /* charged by instruction, paid before each call */
    cpu_charge_insn(18);
    FollowSplit(obj);
    if (rd16(v_stageTimer)) { cpu_charge_insn(12 + 10 + 16); return; }
    next_step();
    wr16(0xA02A, 2);
    cpu_charge_insn(12 + 8 + 16 + 16 + 16);
}

/* $00CB32. Once the transition is over, $2E frames and FlowA2A. */
void FlowA28(uint16_t obj)
{
    /* charged by instruction (the fit was 40 on entry, 68 on leaving), FlowA2A run into by
     * bra.s, else FollowSplit's instructions copied at $CB44 (as FollowSplit charges them) */
    if (!rd16(TRANSITION)) {
        next_step();
        wr16(v_stageTimer, 0x2E);
        cpu_charge_insn(12 + 8 + 16 + 16 + 10);
        FlowA2A(obj);
        return;
    }
    cpu_charge_insn(12 + 10);
    FollowSplit(obj);
}

/* $00CB9E. The stage cleared once $FF8230 and $FF8138 are 0. */
void FlowA2C(uint16_t obj)
{
    FollowSplit(obj);
    if (rd16(0x8230) || rd16(0x8138)) return;
    wr32(0xA22C, 0x1E4E5);
    EndStage();
}

/* the camera after the player (no parallax), the boss once it reaches x */
static void scroll_to_boss_flat(uint16_t obj, uint16_t x)
{
    ScrollRight(obj);
    if (!cam_before(x)) BossApproach();
}

/* the camera a pixel a frame up to x, then held there, $FF808A $8000, the transition begun */
static void scroll_to_hold_flat(uint16_t x, uint32_t data)
{
    ScrollStep();
    if (cam_before(x)) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, x);
    wr16(v_camMinX, x);
    wr16(v_camMaxX, x);
    wr16(0x808A, 0x8000);
    BeginTransition(data);
}

void FlowA2E(uint16_t obj) { next_step(); FlowA30(obj); }                     /* $00CBBA */
void FlowA30(uint16_t obj) { scroll_to_boss_flat(obj, 0x400); }               /* $00CBBE */
void FlowA32(uint16_t obj) { (void)obj; scroll_to_hold_flat(0x480, 0x113B4); } /* $00CBD0 */
void FlowA38(uint16_t obj) { scroll_to_boss_flat(obj, 0x9E0); }               /* $00CC3C */
void FlowA3A(uint16_t obj) { (void)obj; scroll_to_hold_flat(0xA60, 0x113D0); } /* $00CC4E */

/* $00CC06. Once the transition is over, the next stage's flags and art. */
void FlowA34(uint16_t obj)
{
    /* charged by instruction, paid before each call, CameraFollowX is run into by bra.w (the fit
     * was 32 on entry) */
    if (!rd16(TRANSITION)) {
        wr16(v_camBY, 0);
        wr32(v_spawnList, 0x1A9D4);
        cpu_charge_insn(12 + 8 + 16 + 24 + 18);
        PreloadNextStageLong();
        cpu_charge_insn(10);
    } else cpu_charge_insn(12 + 10 + 10);
    CameraFollowX(obj);
}

/* $00CC84. */
void FlowA3C(uint16_t obj)
{
    /* charged by instruction, paid before each call, CameraFollowX is run into by bra.w (the fit
     * was 32 on entry) */
    if (!rd16(TRANSITION)) {
        wr16(v_camBY, 0);
        cpu_charge_insn(12 + 8 + 16 + 18);
        PreloadNextStage();
        cpu_charge_insn(10);
    } else cpu_charge_insn(12 + 10 + 10);
    CameraFollowX(obj);
}

/* ---- the train's pieces (group A's later states) ---- */

/* $00D5BC. The next piece's y $CC, the blocks drawn none. */
void TrainReset(void)
{
    wr16(0x8064, 0xCC);
    wr16(0x8066, 0);
}

/* $00D5C8. On even frames ($FFA001 bit 0 clear) a piece in a free slot from $FFD700, its
 * type, flags, tile, at x 0 and y $FF8064 (which moves $11 down, back to $CC from $13C). */
void TrainSpawn(void)
{
    if (bit8(0xA001, 0)) return;
    uint16_t obj = 0xD700, type;
    if (!FreeSlot8(&obj, &type)) return;
    wr16(obj, 0x178);
    wr16((uint16_t)(obj + 2), 0x8100);
    wr16((uint16_t)(obj + 0xE), 0x2240);
    wr16((uint16_t)(obj + 8), 0);
    wr16((uint16_t)(obj + 0xA), 0xFCFC);
    wr16((uint16_t)(obj + 0x48), 8);
    wr8((uint16_t)(obj + 0x20), 0x60);
    wr16((uint16_t)(obj + 0x10), 0);
    wr16((uint16_t)(obj + 0x14), rd16(0x8064));
    wr16(0x8064, (uint16_t)(rd16(0x8064) + 0x11));
    if ((int16_t)(rd16(0x8064) - 0x13C) >= 0) wr16(0x8064, 0xCC);
}

/* $00D624. A piece, its time out, deleted (+2 bit 4), else at x $1114 on the map, drawn on
 * odd frames. */
void TrainPiece(uint16_t obj)
{
    uint16_t t = (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1);
    wr16((uint16_t)(obj + 0x48), t);
    if ((int16_t)t < 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    wr16((uint16_t)(obj + 0x10), (uint16_t)(0x1114 - rd16(v_camX)));
    set8((uint16_t)(obj + 2), 7);
    if (!bit8(0xA001, 0)) clr8((uint16_t)(obj + 2), 7);
}

/* $00D654. The blocks of chunks, one of the list at $D692 every 8 frames ($FF8066 its offset),
 * then one of two by $FFA001 bit 3. */
void TrainBlocks(void)
{
    uint16_t n = rd16(0x8066);
    if ((int16_t)(n - 0x14) >= 0) {
        DrawChunks(bit8(0xA001, 3) ? 0xD6C6 : 0xD6CE);
        return;
    }
    if (rd16(0xA000) & 7) return;
    uint32_t desc = rom32(0xD692 + (uint32_t)(int16_t)n);
    wr16(0x8066, (uint16_t)(n + 4));
    DrawChunks(desc);
}

/* $00D6D6. The object at $FFDC40 set up. */
void SetupObjectDC40(void)
{
    uint16_t o = 0xDC40;
    wr16(o, 0x170);
    wr16((uint16_t)(o + 2), 0xD00);
    wr16((uint16_t)(o + 4), 0);
    wr32((uint16_t)(o + 8), 0x19C720);
    wr16((uint16_t)(o + 0xC), 0);
    wr16((uint16_t)(o + 0xE), 0x81E8);
    wr8((uint16_t)(o + 0x20), 0);
    wr16((uint16_t)(o + 0x10), 0x910);
    wr16((uint16_t)(o + 0x14), 0x110);
    wr32((uint16_t)(o + 0x18), 0);
    wr32((uint16_t)(o + 0x1C), 0);
}

/* $00D714. It moves off (its state on, its speeds), and a block drawn by columns. */
void LaunchObjectDC40(void)
{
    uint16_t o = 0xDC40;
    wr16((uint16_t)(o + 4), (uint16_t)(rd16((uint16_t)(o + 4)) + 2));
    wr16((uint16_t)(o + 2), 0xEF00);
    wr32((uint16_t)(o + 0x18), 0xFFFAE000u);
    wr32((uint16_t)(o + 0x1C), 0xFFFE8000u);
    DrawChunksByColumn(0xD74E);
}

/* $00D73E. Its fall, +$1C (the y speed) $2000 more a frame once +4 is set. */
void ObjectDC40Fall(uint16_t obj)
{
    if (rd16((uint16_t)(obj + 4))) wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x2000);
}

/* $00D75A. A palette. */
void PaletteBE1E(void) { { uint32_t copy; LoadColours(0x0BE1E, &copy); } }

/* $00CCC8. The camera after the player, near x $1098 (or the player near $1116 on the map) a
 * plane filled a row a frame is set up and the boss comes, from $10B6 the train's pieces. */
void FlowA42(uint16_t obj)
{
    ScrollRight(obj);
    uint16_t x = (uint16_t)(rd16(v_camX) + rd16(PLAYER + 0x10));
    if ((int16_t)(rd16(v_camX) - 0x1098) < 0 && (int16_t)(x - 0x1116) < 0) {
        if ((int16_t)(x - 0x10B6) >= 0) TrainSpawn();
        return;
    }
    wr16(v_rowPlane, 0x6000);
    wr16(v_rowCount, 0x1F);
    wr16(v_rowX, 0);
    wr16(0x8062, 0xC0);
    BossApproach();
}

/* $00CCA2. Once no job runs, the train reset, a job list, then FlowA42. */
void FlowA40(uint16_t obj)
{
    if (!((int16_t)rd16(v_jobKind) < 0)) {
        TrainReset();
        next_step();
        uint32_t list = 0xCCBE;
        NextJob(&list);
    }
    FlowA42(obj);
}

/* $00CD90. The train's pieces and blocks, once the transition is over, the planes back to
 * whole-screen scroll and $2E frames. */
void FlowA46(uint16_t obj)
{
    /* charged by instruction, paid before each call, CameraFollowX is run into by bra.w, its rts
     * this routine's (the fit was 18 on entry, 50 on leaving) */
    cpu_charge_insn(18);
    TrainSpawn();
    cpu_charge_insn(18);
    TrainBlocks();
    uint32_t c = 12;
    if (!rd16(TRANSITION)) {
        wr8(v_vdpRegs + 0x17, 0);
        wr8(v_scrollModeA, 0);
        wr8(v_scrollModeB, 0);
        next_step();
        wr16(v_stageTimer, 0x2E);
        wr16(v_camBY, 0);
        c += 8 + 16 * 3 + 16 + 16 + 16;
    } else c += 10;
    cpu_charge_insn(c + 10);
    CameraFollowX(obj);
}

/* $00CDBC. The timer out, the sound's countdown 1, $FFA02A 4, a block of chunks. */
void FlowA48(uint16_t obj)
{
    /* charged by instruction, paid before each call, CameraFollowX is run into by bra.w (the fit
     * was 32 on entry) */
    if (!rd16(v_stageTimer)) {
        wr8(v_soundCountdown, 1);
        wr16(0xA02A, 4);
        next_step();
        cpu_charge_insn(12 + 8 + 16 + 16 + 16 + 8 + 4 + 20);
        DrawChunks(0xD6A6);
        cpu_charge_insn(10);
    } else cpu_charge_insn(12 + 10 + 10);
    CameraFollowX(obj);
}

/* $00CDE2. The camera after the player up to x $1200. */
void FlowA4A(uint16_t obj)
{
    ScrollRight(obj);
    if (cam_before(0x1200)) return;
    next_step();
    wr16(v_camX, 0x1200);
}

/* $00CDFA. The player past x $140, $40 frames ($FF8058). */
void FlowA4C(uint16_t obj)
{
    (void)obj;
    if ((int16_t)(rd16(PLAYER + 0x10) - 0x140) < 0) return;
    next_step();
    wr16(v_drawWork, 0x40);
}

/* $00CE0E. Then, $FF8230 clear, the stage cleared. */
void FlowA4E(uint16_t obj)
{
    (void)obj;
    wr16(v_drawWork, (uint16_t)(rd16(v_drawWork) - 1));
    if ((int16_t)rd16(v_drawWork) >= 0) return;
    if (rd16(0x8230)) return;
    wr8(0xA230, 0x89);
    wr32(0xA22C, 0x1E587);
    EndStage();
}

/* ---- the storm (group A's states $50-$62) ---- */

/* $00D766. Now and then ($FF8062 counting to $42, then a random start) lightning, a short
 * flash ($FF8220 8), or ($FF8222 2) a long one with the thunder (unless $FF821E is 2) and the
 * bolt object at $FFDB20 (unless 1), not while $FF821E is negative or a flash runs. */
void Lightning(void)
{
    /* charged by instruction (the 68000's times, the fit was 132), paid before the call */
    uint16_t mode = rd16(0x821E);
    if ((int16_t)mode < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    if (rd16(0x8220)) { cpu_charge_insn(12 + 12 + 12 + 10 + 16); return; }
    if (rd16(0x8222)) { cpu_charge_insn(12 + 12 + 12 + 12 + 12 + 10 + 16); return; }
    uint32_t c = 12 + 12 + 12 + 12 + 12 + 12 + 16 + 16;
    wr16(0x8062, (uint16_t)(rd16(0x8062) + 1));
    if (rd16(0x8062) != 0x42) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 12 + 8 + 4 + 12 + 12 + 8;
    wr16(0x8062, (uint16_t)((rd16(v_random) & 0x3F) + 1));
    if (rd16(v_random) & 3) {
        wr16(0x8218, (uint16_t)((rd8(v_random) & 7) + 3));
        wr16(0x8220, 8);
        cpu_charge_insn(c + 8 + 12 + 8 + 4 + 12 + 16 + 16);
        return;
    }
    wr16(0x8222, 2);
    wr16(0x8218, (uint16_t)((rd8(v_random) & 6) + 8));
    c += 10 + 16 + 12 + 8 + 4 + 12 + 8;
    if (mode != 2) { cpu_charge_insn(c + 8 + 8 + 20); QueueSoundUnless2(0x1A); c = 0; }
    else c += 10;
    if (mode == 1) { cpu_charge_insn(c + 8 + 10 + 16); return; }
    cpu_charge_insn(c + 8 + 8 + 8 + 12 + 16 + 12 + 8 + 30 + 16 + 16 + 16 + 12 + 8 + 16 + 12 + 8 + 8 + 12 + 8 + 12
                    + 12 + 16);
    uint16_t o = 0xDB20;
    wr16(o, 0x160);
    wr16((uint16_t)(o + 2), 0xE100);
    wr32((uint16_t)(o + 8), rom32(0xD83A + (rd16(v_random) & 0xC)));
    wr16((uint16_t)(o + 0xC), 0);
    wr16((uint16_t)(o + 0xE), 0x1E8);
    wr8((uint16_t)(o + 0x20), 0x70);
    wr16((uint16_t)(o + 0xE), rd16((uint16_t)(o + 0xE)) | (rd16(v_random) & 0x800));
    wr16((uint16_t)(o + 0x10), (uint16_t)((rd16(v_random) & 0xFF) + 0xA0));
    wr16((uint16_t)(o + 0x14), (uint16_t)(0xF8 + rd16(v_camY)));
}

/* $00CE2E. Six bytes from `src` into $FF615D, +1, +8, +9, +$10, +$11. */
void SetBytes615D(uint32_t src)
{
    static const uint8_t at[] = { 0, 1, 8, 9, 0x10, 0x11 };
    for (int k = 0; k < 6; k++) wr8((uint16_t)(0x615D + at[k]), bus_rd8(src + k));
}

/* $00CEFA. The rain, the vertical scroll's columns ($FF8A00 a long, four more words) moved,
 * and the line table (48 groups of four) from those four words in turn by the frame. */
void RainColumns(void)
{
    wr32(v_vscrollColumns, rd32(v_vscrollColumns) - 0x28000);
    uint16_t d = (uint16_t)((rd16(v_random) & 7) + 8);
    wr16(0x8A04, (uint16_t)(rd16(0x8A04) - 0x41));
    wr16(0x8A08, (uint16_t)(rd16(0x8A08) - d));
    wr16(0x8A0C, (uint16_t)(rd16(0x8A0C) - 0x10));
    wr16(0x8A10, (uint16_t)(rd16(0x8A10) - 0x13));
    uint16_t i = (uint16_t)(rd16(0xA000) << 2), w[4];
    for (int k = 0; k < 4; k++, i = (uint16_t)(i + 4)) w[k] = rd16((uint16_t)(0x8A04 + (i & 0xC)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | w[1];
    for (uint16_t at = v_hscrollLines, n = 0; n < 48; n++)
        for (int k = 0; k < 4; k++, at = (uint16_t)(at + 2)) wr16(at, w[k]);
}

/* $00CEBC. The storm's frame, lightning, rain, the camera bobbing ($FFA960, 0 up, 1 down,
 * negative still). */
void StormFrame(void)
{
    /* charged by instruction, paid before each call (the fit was 42 on entry, 122 on leaving) */
    wr32(0x821A, 0xD84A);
    cpu_charge_insn(24 + 18);
    Lightning();
    cpu_charge_insn(18);
    RainColumns();
    uint16_t dir = rd16(0xA960);
    if ((int16_t)dir < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    if (dir) {
        wr32(v_camY, rd32(v_camY) + 0x1400);
        if ((int16_t)(rd16(v_camY) - 0x18) >= 0) { wr16(0xA960, 0); cpu_charge_insn(12 + 8 + 10 + 32 + 16 + 8 + 16 + 16); }
        else cpu_charge_insn(12 + 8 + 10 + 32 + 16 + 10 + 16);
    } else {
        wr32(v_camY, rd32(v_camY) - 0x1400);
        if ((int32_t)rd32(v_camY) < 0) { wr16(0xA960, (uint16_t)(rd16(0xA960) + 1)); cpu_charge_insn(12 + 8 + 8 + 32 + 8 + 16 + 10 + 16); }
        else cpu_charge_insn(12 + 8 + 8 + 32 + 10 + 16);
    }
}

/* $00CEA6. The boss at x $EC0, the map on plane B, the storm. */
void FlowA52(uint16_t obj)
{
    /* charged by instruction, paid before each call, the storm run into (the fit was 44) */
    if (!cam_before(0xEC0)) {
        wr16(0xA02A, 0x16);
        cpu_charge_insn(16 + 8 + 16 + 18);
        BossApproach();
        cpu_charge_insn(18);
    } else cpu_charge_insn(16 + 10 + 18);
    ScrollRightOnB(obj);
    StormFrame();
}

/* $00CE58. The storm set up, the camera at x $730, the planes by column and line, the bytes
 * at $FF615D, the object at $FFDC40, a transition's wait of $45C, then FlowA52. */
void FlowA50(uint16_t obj)
{
    wr16(0x821E, 1);
    next_step();
    wr16(v_camX, 0x730);
    wr16(v_camY, 0);
    wr16(v_camLastX, rd16(v_camX));
    wr16(0xA92C, rd16(v_camY));
    wr8(v_vdpRegs + 0x17, 3);
    wr8(v_scrollModeA, 0x30);
    wr8(v_scrollModeB, 4);
    SetBytes615D(0xCE4C);
    SetupObjectDC40();
    wr16(0xA02A, 0x34);
    wr16(TRANSITION, 0x45C);
    wr16(0xC624, 0);
    FlowA52(obj);
}

/* $00CF6A. A pixel a frame to x $F00, then held, $80 frames ($FFA962). */
void FlowA54(uint16_t obj)
{
    (void)obj;
    /* charged by instruction, paid before each call (the fit was 18 on entry, 62 on leaving) */
    cpu_charge_insn(18);
    ScrollStepOnB();
    cpu_charge_insn(18);
    StormFrame();
    if (cam_before(0xF00)) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 8 + 16 + 16 + 20 + 8 + 12 + 12 + 12 + 16);
    next_step();
    wr16(0xA962, 0x80);
    wr32(v_camDX, 0);
    wr16(v_camX, 0xF00);
    wr16(v_camMinX, 0xF00);
    wr16(v_camMaxX, 0xF00);
}

/* $00CF9A. Then ($FF8138 clear) the object at $FFDC40 off, the climb's speed ($FFA964) 0. */
void FlowA56(uint16_t obj)
{
    (void)obj;
    /* charged by instruction, paid before each call, the storm run into (the fit was 78) */
    wr16(0xA962, (uint16_t)(rd16(0xA962) - 1));
    uint32_t c = 16;
    if ((int16_t)rd16(0xA962) >= 0) c += 10;
    else if (rd16(0x8138)) c += 8 + 12 + 10;
    else {
        next_step();
        wr32(0xA964, 0);
        cpu_charge_insn(c + 8 + 12 + 8 + 16 + 20 + 18);
        LaunchObjectDC40();
        c = 0;
    }
    wr16(v_camBX, rd16(v_camX));
    wr16(v_camBY, rd16(v_camY));
    cpu_charge_insn(c + 20 + 20 + 10);
    StormFrame();
}

/* the climb's frame, the camera up by the speed, plane A's rows on B, rain, lightning.
 * Charged by instruction, paid before each call, `c` the caller's */
static void climb(uint32_t c)
{
    wr32(v_camY, rd32(v_camY) + rd32(0xA964));
    cpu_charge_insn(c + 16 + 24 + 18);
    DrawRowOnB();
    cpu_charge_insn(18);
    RainColumns();
    wr32(0x821A, 0xD864);
    cpu_charge_insn(24 + 18);
    Lightning();
    cpu_charge_insn(16);
}

/* $00CFDE. The climb speeding up (to 5 pixels) until the camera's y $40. */
void FlowA58(uint16_t obj)
{
    (void)obj;
    /* charged by instruction (the fit was 142 on entry, 76 on leaving) */
    uint32_t c = 16;
    if ((int16_t)(rd16(0xA964) - 5) < 0) { wr32(0xA964, rd32(0xA964) + 0x1000); c += 8 + 32; } else c += 10;
    c += 16;
    if ((int16_t)(rd16(v_camY) - 0x40) >= 0) {
        next_step();
        wr16(0xA02A, 0x1A);
        c += 8 + 16 + 16;
    } else c += 10;
    climb(c);
}

/* $00CFC2. Slowing down, stopped, the bobbing and $40 frames. */
void FlowA5A(uint16_t obj)
{
    (void)obj;
    /* charged by instruction (the fit was 102 on entry, 76 on leaving) */
    wr32(0xA964, rd32(0xA964) - 0x1000);
    uint32_t c = 32;
    if ((int32_t)rd32(0xA964) < 0) {
        next_step();
        wr16(0xA960, 1);
        wr16(0xA962, 0x40);
        c += 8 + 16 + 16 + 16 + 10;
    } else c += 10;
    climb(c);
}

/* the top's frame, lightning, plane B at the camera, rain, the camera bobbing between y $60
 * and $80 */
static void top_frame_timed(uint32_t c)
{
    /* (with c, charged by instruction for FlowA5E, c the cycles before it) */
    int timed = c != NO_CHARGE;
    wr32(0x821A, 0xD864);
    if (timed) cpu_charge_insn(c + 24 + 18);
    Lightning();
    wr16(v_camBX, rd16(v_camX));
    wr16(v_camBY, rd16(v_camY));
    if (timed) cpu_charge_insn(24 + 24 + 18);
    RainColumns();
    c = 12 + 32 + 16 + 16;
    if (!rd16(0xA960)) {
        wr32(v_camY, rd32(v_camY) - 0x4000);
        if ((int16_t)(rd16(v_camY) - 0x60) < 0) { wr16(0xA960, (uint16_t)(rd16(0xA960) + 1)); c += 8 + 8 + 16; }
        else c += 8 + 10;
    } else {
        wr32(v_camY, rd32(v_camY) + 0x4000);
        if ((int16_t)(rd16(v_camY) - 0x80) >= 0) { wr16(0xA960, 0); c += 10 + 8 + 16; }
        else c += 10 + 10;
    }
    if (timed) cpu_charge_insn(c);
}

static void top_frame(void) { top_frame_timed(NO_CHARGE); }

/* $00D01E. The wait out, a transition, the bytes at $FF615D, a palette. */
void FlowA5C(uint16_t obj)
{
    (void)obj;
    wr16(0xA962, (uint16_t)(rd16(0xA962) - 1));
    if ((int16_t)rd16(0xA962) < 0) {
        next_step();
        BeginTransition(0x11408);
        SetBytes615D(0xCE52);
        PaletteBE1E();
    }
    top_frame();
}

/* $00D0AC. */
void FlowA5E(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 18 on entry, 208 on leaving,
     * the top's frame with it) */
    cpu_charge_insn(18);
    CameraFollowX(obj);
    top_frame_timed(10);
}

/* $00D08E. The timer out and $FF8230 clear, the stage cleared. */
void FlowA60(uint16_t obj)
{
    if (!rd16(v_stageTimer) && !rd16(0x8230)) {
        wr32(0xA22C, 0x1E6C6);
        if (!rd16(v_stageTimer)) {
            EndStage();
            return;
        }
    }
    FlowA5E(obj);
}

/* $00D0B4. The next part set up, the camera and plane B at 0, a palette, a transition's wait
 * of $2AC, the camera held between 0 and $A0, the planes by line and column, an H-interrupt
 * effect, then four rows of tile $D. */
void FlowA62(uint16_t obj)
{
    (void)obj;
    wr16(v_camX, 0);
    wr16(v_camY, 0);
    wr16(v_camBX, 0);
    wr16(v_camBY, 0);
    wr16(v_camLastX, rd16(v_camX));
    wr16(0xA92C, rd16(v_camY));
    PaletteBE1E();
    wr16(TRANSITION, 0x2AC);
    wr16(0xC624, 0);
    wr32(0x8240, 0xFFFEE000u);
    next_step();
    wr16(0x821E, 1);
    wr16(v_drawWork, 0);
    wr16(0xA960, 0);
    wr32(0xA962, 0x180000);
    wr16(v_camMinX, 0);
    wr16(v_camMaxX, 0xA0);
    wr8(v_vdpRegs + 0x17, 3);
    wr8(v_scrollModeA, 4);
    wr8(v_scrollModeB, 0x30);
    wr16(v_hintEffect, 0x2C);
    wr16(v_hintState, 0);
    wr16(0x8090, 8);
    wr8(0x780C, 0);
    FillRowsD();
}

/* ---- the sky (group A's states $6C-$76) ---- */

/* $00D538. Plane B's line scroll at $FFE480, its x plus a drift ($FFA918, half a pixel a
 * frame) on the upper lines, the camera's on the lower (by line with register 11 mode 3,
 * else by cell). */
void SkyScroll(void)
{
    uint16_t at = 0xE480;
    wr32(0xA918, rd32(0xA918) + 0x8000);
    uint16_t v = (uint16_t)-(uint16_t)((rd32(v_camBX) + rd32(0xA918)) >> 16);
    uint16_t cam = (uint16_t)-rd16(v_camX);
    /* charged by instruction (the 68000's times), 98, then 5,054 by line or 684 by cell */
    cpu_charge_insn(rd8(v_vdpRegs + 0x17) == 3 ? 98 + 10 + 8 + 26 * 151 + 30 + 20 + 26 * 39 + 30 + 16
                                               : 98 + 8 + 8 + 26 * 18 + 30 + 20 + 26 * 4 + 30 + 16);
    if (rd8(v_vdpRegs + 0x17) == 3) {
        for (int k = 0; k < 0x98; k++, at = (uint16_t)(at + 4)) wr16(at, v);
        for (int k = 0; k < 40; k++, at = (uint16_t)(at + 4)) wr16(at, cam);
    } else {
        for (int k = 0; k < 19; k++, at = (uint16_t)(at + 0x20)) wr16(at, v);
        for (int k = 0; k < 5; k++, at = (uint16_t)(at + 0x20)) wr16(at, cam);
    }
}

/* $00D4BE. The sky's frame, parallax, lightning, the camera bobbing ($FFA960, 0 up, 1 down),
 * negative, falling back (its speed $FFA91C) to y 0 and held under $18, then SkyScroll. */
void SkyFrame(void)
{
    ParallaxQuarter();
    wr32(0x821A, 0xD8B2);
    Lightning();
    uint16_t dir = rd16(0xA960);
    if ((int16_t)dir >= 0) {
        if (dir) {
            wr32(v_camY, rd32(v_camY) + 0x1000);
            if ((int16_t)(rd16(v_camY) - 0x10) >= 0) wr16(0xA960, 0);
        } else {
            wr32(v_camY, rd32(v_camY) - 0x1000);
            if ((int32_t)rd32(v_camY) < 0) wr16(0xA960, (uint16_t)(rd16(0xA960) + 1));
        }
    }
    if ((int16_t)rd16(0xA960) < 0) {
        uint32_t speed = rd32(0xA91C);
        if ((int32_t)speed >= 0 || (int32_t)(speed - 0xFFFF8000u) >= 0) speed -= 0x800;
        wr32(0xA91C, speed);
        wr32(v_camY, rd32(v_camY) + speed);
        if ((int32_t)rd32(v_camY) < 0) {
            wr32(0xA91C, 0);
            wr32(v_camY, 0);
            wr16(0xA960, 0);
        }
        if ((int16_t)(rd16(v_camY) - 0x18) >= 0) wr16(v_camY, 0x18);
    }
    SkyScroll();
}

/* $00D4BA. The camera after the player, the sky. */
void SkyFollow(uint16_t obj)
{
    CameraFollowX(obj);
    SkyFrame();
}

/* the boss's part, step $70, $10 frames ($FF8062), a transition */
static void sky_boss(void)
{
    wr16(v_stageStep, 0x70);
    wr16(0x8062, 0x10);
    BeginTransition(0x11424);
}

/* $00D3A6. The camera a pixel a frame back to x 0, a plane filled a row a frame, then, the
 * timer out, the rows done and $FF8128 counted out, the game paused, the results ($FF8230 4). */
void FlowA6C(uint16_t obj)
{
    (void)obj;
    wr16(v_hudStripX, (uint16_t)(rd16(v_hudStripX) - 1));
    FillNextRow();
    wr32(v_camX, rd32(v_camX) + 0xFFFF0000u);
    SkyFrame();
    if ((int16_t)rd16(v_camX) >= 0) return;
    wr16(v_camX, 0);
    wr32(v_camDX, 0);
    if (rd16(v_stageTimer) || (int16_t)rd16(v_rowCount) >= 0) return;
    wr16(0x8128, (uint16_t)(rd16(0x8128) - 1));
    if ((int16_t)rd16(0x8128) >= 0) return;
    next_step();
    wr16(v_camMinX, 0);
    wr16(v_camMaxX, 0);
    wr16(0x80F2, 0x8002);
    wr16(0x80F0, 0);
    wr16(0x80F4, 0xE000);
    wr8(v_pauseFlags, 0x80);
    if (rd8(0xA209)) {
        QueueSoundUnless1(0x82);
        sky_boss();
        return;
    }
    wr16(0xA29C, 0);
    wr16(0x8230, 4);
}

/* $00D422. The boss's health, shown, plane A by table, the game's pause bits $40. */
void FlowA76(uint16_t obj)
{
    (void)obj;
    BossHealthInit();
    wr16(v_bossShown, rd16(v_bossHealth));
    wr16(v_healthShown, rd16(v_health));
    wr8(v_scrollModeA, 0x10);
    wr8(v_pauseFlags, 0x40);
    wr16(0x808A, 0x8000);
    wr16(0xA02A, 0x20);
    wr16(0x8644, 0x40);
    sky_boss();
}

/* $00D49E. Once the transition is over, $2E frames, $1C0 more ($FF806E). */
void FlowA72(uint16_t obj)
{
    if (!rd16(TRANSITION)) {
        next_step();
        wr16(v_stageTimer, 0x2E);
        wr8(0x80FA, 1);
        wr16(0x806E, 0x1C0);
    }
    SkyFollow(obj);
}

/* $00D468. $10 frames, then the game's pause bits $41, the planes by cell and line. */
void FlowA70(uint16_t obj)
{
    wr16(0x80F2, 0x8004);
    wr16(0x80F0, 0x10);
    wr16(0x80F4, 0xE000);
    wr16(0x8062, (uint16_t)(rd16(0x8062) - 1));
    if ((int16_t)rd16(0x8062) >= 0) return;
    wr8(v_pauseFlags, 0x41);
    next_step();
    wr8(v_vdpRegs + 0x17, 2);
    wr8(v_scrollModeA, 1);
    wr8(v_scrollModeB, 4);
    FlowA72(obj);
}

/* $00D594. $FF806E out and $FF8230 clear, the stage cleared. */
void FlowA74(uint16_t obj)
{
    SkyFollow(obj);
    wr16(0x806E, (uint16_t)(rd16(0x806E) - 1));
    if ((int16_t)rd16(0x806E) >= 0 || rd16(0x8230)) return;
    wr8(0xA230, 0x86);
    wr32(0xA22C, 0x1E4E5);
    if (!rd16(v_stageTimer)) EndStage();
}

/* ---- group A's remaining states ---- */

#define TRAIN_COUNT  0x8062u             /* word, the train's countdown (FlowA42 sets it) */
#define TRAIN_COLOURS 0x003EC6u          /* the list of the train's colours (TintListBy's) */
#define RAIN_COLUMN  0x8058u             /* word, the rain's column being cleared (the drawers' work word) */
#define SKY_COUNT    0xA962u             /* long, the storm's count (16.16) */
#define SKY_BANDS    0x9C00u             /* words, the sky's scroll bands */

/* $00C98E. Step $10, the next stage once the timer is out, the camera following, plane B a
 * quarter. Never ran in the recorded runs, from the listing. */
void FlowA10(uint16_t obj)
{
    AdvanceStage();
    CameraFollowX(obj);
    ParallaxQuarter();
}

/* $00CC20. Step $36, once the timer is out sound $81, the shots' priority 0, the next stage
 * once the timer is out, the camera following. Never ran, from the listing. */
void FlowA36(uint16_t obj)
{
    if (rd16(v_stageTimer) == 0) QueueSoundUnless1(0x81);
    wr16(v_shotPriority, 0);
    AdvanceStage();
    CameraFollowX(obj);
}

/* $00CC96. Step $3E, the shots' priority 0, the next stage once the timer is out, the camera
 * following. Never ran, from the listing. */
void FlowA3E(uint16_t obj)
{
    wr16(v_shotPriority, 0);
    AdvanceStage();
    CameraFollowX(obj);
}

/* $00CD66. While the train's countdown is not negative its colours (the list at $3EC6) tinted
 * from their copies, green and blue by 2 less the countdown / 2 in steps of 2 (0 at 0), red
 * kept. Leaves d2 as the 68k does (the green change). */
void TrainDarken(void)
{
    uint16_t d0 = rd16(TRAIN_COUNT);
    if ((int16_t)d0 < 0) return;
    uint16_t d2 = 0;
    if (d0) d2 = (uint16_t)(2 - (uint16_t)(((int16_t)d0 >> 1) & 0xE));
    uint16_t d3 = d2;
    d2 = (uint16_t)(d2 << 4);
    d3 = (uint16_t)(d3 << 8);
    reg_d2 = d2;
    uint32_t list = TRAIN_COLOURS;
    TintListBy(&list, 0, d2, d3);
}

/* $00CD0A. Step $44, the train's pieces, its countdown down and its colours darkened, its
 * blocks, a row filled, the camera on 0.75 a frame with the column on the right, at x $10A0
 * the camera held there, and once the countdown is negative the next step, the shots in front,
 * the transition at $113EC. */
void FlowA44(uint16_t obj)
{
    (void)obj;
    TrainSpawn();
    wr16(TRAIN_COUNT, (uint16_t)(rd16(TRAIN_COUNT) - 1));
    TrainDarken();
    TrainBlocks();
    FillNextRow();
    wr32(v_camX, rd32(v_camX) + 0xC000);
    DrawColumnRight();
    if ((int16_t)(rd16(v_camX) - 0x10A0) < 0) return;
    wr32(v_camDX, 0);
    wr16(v_camX, 0x10A0);
    wr16(v_camMinX, 0x10A0);
    wr16(v_camMaxX, 0x10A0);
    if ((int16_t)rd16(TRAIN_COUNT) >= 0) return;
    next_step();
    wr16(v_shotPriority, 0x8000);
    BeginTransition(0x0113ECu);
}

/* $00D1FE. The rain stops, until the column reaches $20, its byte in the 23 rows of the rain's
 * tiles at $FF9600 ($20 apart) cleared and the tiles queued for DMA ($220 bytes to VRAM
 * $BAC0), the end speed up $200 to 0, the column on every 8 frames. At $20 the end speed 0. */
void RainStop(void)
{
    if (rd16(RAIN_COLUMN) == 0x20) {
        wr32(v_scriptEndSpeed, 0);
        return;
    }
    uint16_t a0 = 0x9600, d0 = rd16(RAIN_COLUMN);
    for (int k = 22; k >= 0; k--) {
        wr8((uint16_t)(a0 + (int16_t)d0), 0);
        a0 += 0x20;
    }
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, 0x80);
    q -= 2; wr16(q, 0x7AC0);
    q -= 2; wr16(q, 0x9500);
    q -= 2; wr16(q, 0x96CB);
    q -= 4; wr32(q, 0x8F02977Fu);
    q -= 4; wr32(q, 0x94019310u);
    wr16(v_dmaQueue, q);
    wr32(v_scriptEndSpeed, rd32(v_scriptEndSpeed) + 0x200);
    if ((int32_t)rd32(v_scriptEndSpeed) >= 0) wr32(v_scriptEndSpeed, 0);
    if (rd16(v_gameFrames) & 7) return;
    wr16(RAIN_COLUMN, (uint16_t)(rd16(RAIN_COLUMN) + 1));
}

/* ($00D2BC, inside FlowA6A's routine) The storm's end shared by steps $68 and $6A, once no job
 * runs the HUD strip's x on 2 to $20, the camera follows, plane B's x on by the camera's move
 * plus 1.125 (16.16), its column drawn at its x + $158 (or - $58 when that move is negative)
 * and plane B's y, from the descriptor at $D38C, the sky's frame with plane B's x kept, once
 * the camera's and plane B's x sum to $9F0 the sound's countdown, at $A00 the boss's approach
 * register $B 2, the scroll modes $10 and 3, plane B's y 0, every object cleared, the rows to
 * fill from tile $6000 (32 rows at x 0), the job list at $D39C, a type $460 object in slot
 * $C620 in state 0, $60 at $FF8128. */
static void storm_end_frame(uint16_t obj, uint32_t c)
{
    /* charged by instruction (the 68000's times), paid before each call, `c` the caller's */
    if ((int8_t)rd8(v_jobKind) < 0) c += 12 + 10;
    else if ((int16_t)(rd16(v_hudStripX) - 0x20) >= 0) c += 12 + 8 + 16 + 10;
    else c += 12 + 8 + 16 + 8 + 16;
    if ((int8_t)rd8(v_jobKind) >= 0 && (int16_t)(rd16(v_hudStripX) - 0x20) < 0)
        wr16(v_hudStripX, (uint16_t)(rd16(v_hudStripX) + 2));
    wr32(v_scratch, rd32(v_camX));
    cpu_charge_insn(c + 28 + 18);
    CameraFollowX(obj);
    uint32_t d7 = rd32(v_camX) - rd32(v_scratch) + 0x12000;
    wr32(v_camBX, rd32(v_camBX) + d7);
    uint16_t x = (uint16_t)(rd16(v_camBX) + 0x158);
    if ((int32_t)d7 < 0) x = (uint16_t)(rd16(v_camBX) - 0x58);
    cpu_charge_insn(16 + 18 + 16 + 24 + 12 + 8 + 4 + ((int32_t)d7 < 0 ? 8 + 12 + 8 : 10) + 12 + 8 + 4 + 20);
    DrawColumn(x, rd16(v_camBY), 0x00D38Cu);
    wr16(0x8048, rd16(v_camBX));
    cpu_charge_insn(20 + 18);
    SkyFrame();
    wr16(v_camBX, rd16(0x8048));
    uint16_t d5 = (uint16_t)(rd16(v_camBX) + rd16(v_camX));
    c = 20 + 12 + 12 + 8 + ((int16_t)(d5 - 0x9F0) >= 0 ? 8 + 16 : 10) + 8;
    if ((int16_t)(d5 - 0x9F0) >= 0) wr8(v_soundCountdown, 1);
    if ((int16_t)(d5 - 0xA00) < 0) { cpu_charge_insn(c + 10 + 16); return; }
    cpu_charge_insn(c + 8 + 18);
    BossApproach();
    wr8((uint16_t)(v_vdpRegs + 0x17), 2);
    wr8(v_scrollModeA, 0x10);
    wr8(v_scrollModeB, 3);
    wr16(v_camBY, 0);
    cpu_charge_insn(16 + 16 + 16 + 16 + 4 + 4 + 20);
    ClearObjectsBut(0, 0);
    wr16(v_rowPlane, 0x6000);
    wr16(v_rowCount, 0x1F);
    wr16(v_rowX, 0);
    uint32_t list = 0x00D39Cu;
    cpu_charge_insn(16 + 16 + 16 + 8 + 4 + 20);
    NextJob(&list);
    wr16(TRANSITION, 0x460);
    wr16(TRANSITION + 4, 0);
    wr16(0x8128, 0x60);
    cpu_charge_insn(16 + 16 + 16 + 16);
}

/* $00D2B6. Step $6A, register $B 6, the storm's end frame. */
void FlowA6A(uint16_t obj)
{
    wr8((uint16_t)(v_vdpRegs + 0x17), 6);
    storm_end_frame(obj, 16);
}

/* $00D286. Step $68, the next step, $FF821E and the camera's $FFA91C 0, the shots in front, a
 * type $128 object in slot $C620, the HUD strip's tile $C470 at x 0, the scroll modes 9 and
 * $24, then the storm's end frame. */
void FlowA68(uint16_t obj)
{
    next_step();
    wr16(0x821E, 0);
    wr32(0xA91C, 0);
    wr16(v_shotPriority, 0x8000);
    wr16(TRANSITION, 0x128);
    wr16(v_hudStrip, 0xC470);
    wr16(v_hudStripX, 0);
    wr8(v_scrollModeA, 9);
    wr8(v_scrollModeB, 0x24);
    storm_end_frame(obj, 16 + 16 + 24 + 3 * 16 + 16 + 2 * 16 + 10);
}

/* $00D1DA. Step $66, plane B's camera at (the camera's x, $F900), then step $68. */
void FlowA66(uint16_t obj)
{
    wr16(v_camBX, rd16(v_camX));
    wr16(v_camBY, 0xF900);
    FlowA68(obj);
}

/* $00D140. Step $64, while the storm's count is under $B0, the pulse's lists at $D8B2, the
 * lightning, the camera following with plane B a quarter, the sky and the rain, the rain
 * stopping from a count of $60, the count on 0.25, the sky's bands at $9C00, 23 words from
 * -96 by -8 and 4 of 0, then the count / 8 of them -(the count + $50). At $B0 the job list at
 * $D1D0, the next step, the H-interrupt effect and the scroll layout 0, then step $66. */
void FlowA64(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call */
    if ((int16_t)(rd16(SKY_COUNT) - 0xB0) >= 0) {
        uint32_t list = 0x00D1D0u;
        cpu_charge_insn(16 + 8 + 8 + 4 + 20);
        NextJob(&list);
        next_step();
        wr16(v_hintEffect, 0);
        wr16(v_hintState, 0);
        wr16(v_scrollLayout, 0);
        cpu_charge_insn(16 + 3 * 16 + 10);
        FlowA66(obj);
        return;
    }
    wr32(v_paletteList, 0x00D8B2u);
    cpu_charge_insn(16 + 10 + 24 + 18);
    Lightning();
    cpu_charge_insn(18);
    CameraFollowX(obj);
    cpu_charge_insn(18);
    ParallaxQuarter();
    cpu_charge_insn(18);
    SkyScroll();
    cpu_charge_insn(18);
    RainColumns();
    if ((int16_t)(rd16(SKY_COUNT) - 0x60) >= 0) {
        cpu_charge_insn(16 + 8 + 18);
        RainStop();
    } else {
        cpu_charge_insn(16 + 10);
    }
    uint32_t c = 32 + 8 + 4 + 4 + 30 * 22 + 34 + 4 + 22 * 3 + 26 + 8 + 12 + 4 + 8 + 4 + 8 + 16;
    wr32(SKY_COUNT, rd32(SKY_COUNT) + 0x4000);
    uint16_t a0 = SKY_BANDS, d0 = 96;
    for (int k = 22; k >= 0; k--) {
        wr16(a0, (uint16_t)(0 - d0));
        a0 += 2;
        d0 += 8;
    }
    for (int k = 3; k >= 0; k--) {
        wr16(a0, 0);
        a0 += 2;
    }
    a0 = SKY_BANDS;
    d0 = rd16(SKY_COUNT);
    uint16_t d1 = d0;
    d0 += 0x50;
    for (;;) {
        d1 -= 8;
        if ((int16_t)d1 < 0) { cpu_charge_insn(c); return; }
        wr16(a0, (uint16_t)(0 - d0));
        a0 += 2;
        c += 40;
    }
}

/* ---- group B (the stages of v_stageGroup 4) ---- */

/* $00D90E. Before step $40, on even frames, two sprites (at y $148) through $FFA100, then the
 * state (the table at $D95C). */
void StageFlowB(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the callees' time theirs), the median was 100,
     * the frames without the sprites */
    uint32_t c = 16;
    if ((int16_t)(rd16(v_stageStep) - 0x40) >= 0) c += 10;
    else if (c += 8 + 16, bit8(0xA001, 0)) c += 10;
    else {
        static const uint16_t sprites[] = { 0x148, 0x300, 0, 1, 0x148, 0x300, 0, 0 };
        for (int k = 0; k < 8; k++) wr16((uint16_t)(0xA100 + 2 * k), sprites[k]);
        wr16(0xA110, 0xFFFF);
        cpu_charge_insn(c + 8 + 8 + 4 + 7 * 12 + 12 + 12 + 20);
        c = 0;
        DrawSpriteList(0xFFFFA100u);
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);                /* (the step's jump, movea.w, adda.l, jmp) */
    call_object(0xD9D2 + (uint32_t)(int16_t)rom16(0xD95C + rd16(v_stageStep)), obj);
}

/* $00DE2E. The H-interrupt effect $30, StarsSpawn, the next step. */
void StartEffect30(void)
{
    wr16(v_hintEffect, 0x30);
    wr16(v_hintState, 0);
    StarsSpawn();
    next_step();
}

/* the camera after the player, plane B by the camera's move, the boss at x */
static void scroll_b_to_boss(uint16_t obj, uint16_t x)
{
    ScrollRight(obj);
    ParallaxDelta();
    if (!cam_before(x)) BossApproach();
}

/* a pixel a frame until past x (cmp, x - the camera's x negative), then held there and the
 * transition begun, whether it did */
static int scroll_b_to_hold(uint16_t x, uint32_t data)
{
    ScrollStep();
    ParallaxDelta();
    if ((int16_t)(x - rd16(v_camX)) >= 0) return 0;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, x);
    wr16(v_camMinX, x);
    wr16(v_camMaxX, x);
    BeginTransition(data);
    return 1;
}

void FlowB02(uint16_t obj) { scroll_b_to_boss(obj, 0x730); }                  /* $00D9DC */
void FlowB0C(uint16_t obj) { scroll_b_to_boss(obj, 0x1040); }                 /* $00DA44 */
void FlowB04(uint16_t obj) { (void)obj; scroll_b_to_hold(0x7B0, 0x11440); }  /* $00D9F2 */

/* $00D9D2. $50 frames, the effect, then FlowB02. */
void FlowB00(uint16_t obj)
{
    wr16(v_stageTimer, 0x50);
    StartEffect30();
    FlowB02(obj);
}

/* $00DA40. */
void FlowB0A(uint16_t obj)
{
    StartEffect30();
    FlowB0C(obj);
}

/* $00DA22. The next stage's art once the transition is over. */
void FlowB06(uint16_t obj)
{
    if (!rd16(TRANSITION)) PreloadNextStage();
    CameraFollowX(obj);
    ParallaxDelta();
}

/* $00DA5A. Held at x $10C0, the drift ($FFA960) and its flag ($FFA968) cleared. */
void FlowB0E(uint16_t obj)
{
    (void)obj;
    if (!scroll_b_to_hold(0x10C0, 0x11454)) return;
    wr32(0xA960, 0);
    wr16(0xA968, 0);
}

/* $00DAEA. The camera moved by the drift. */
void CameraDrift(void)
{
    wr32(v_camX, rd32(v_camX) + rd32(0xA960));
}

/* $00DA94. The next stage's art once the transition is over, with the drift flag the camera
 * drifts, wrapped within $1000-$10FF (not in stage 10). */
void FlowB10(uint16_t obj)
{
    if (!rd16(TRANSITION)) PreloadNextStage();
    if (!rd16(0xA968)) {
        CameraFollowX(obj);
        ParallaxDelta();
        return;
    }
    CameraDrift();
    ParallaxDelta();
    if (rd16(v_stage) == 0x14 || !rd16(0xA968)) return;
    uint16_t x = rd16(v_camX);
    x = (uint16_t)((x & 0xFF) + 0x1000 - (x & 0x100));
    wr16(v_camX, x);
    wr16(v_camLastX, x);
}

/* $00DB04. The camera after the player to x $1580, $80 frames, the sound's countdown. */
void FlowB16(uint16_t obj)
{
    ScrollRight(obj);
    ParallaxDelta();
    if (cam_before(0x1580)) return;
    next_step();
    wr16(0x806E, 0x80);
    wr16(0x808A, 0x8000);
    wr8(v_soundCountdown, 1);
}

/* $00DAF4. The player's +$20 $40, the effect $30, then FlowB16. */
void FlowB14(uint16_t obj)
{
    wr8(PLAYER + 0x20, 0x40);
    wr16(v_hintEffect, 0x30);
    wr16(v_hintState, 0);
    FlowB16(obj);
}

/* $00DCFC. $FF806E counted down (while not negative). */
void CountDown806E(void)
{
    if ((int16_t)rd16(0x806E) < 0) return;
    wr16(0x806E, (uint16_t)(rd16(0x806E) - 1));
}

/* $00DB2E. The camera after the player to x $15E0, $FF7800 cleared, a job list. */
void FlowB18(uint16_t obj)
{
    ScrollRight(obj);
    ParallaxDelta();
    CountDown806E();
    if (cam_before(0x15E0)) return;
    next_step();
    ClearRam7800();
    uint32_t list = 0xDB5A;
    NextJob(&list);
}

/* $00DB64. Then to x $1760. */
void FlowB1A(uint16_t obj)
{
    ScrollRight(obj);
    ParallaxDelta();
    CountDown806E();
    if (!cam_before(0x1760)) next_step();
}

/* $00DB7E. A pixel a frame until past x $17A0, held there. */
void FlowB1C(uint16_t obj)
{
    (void)obj;
    ScrollStep();
    ParallaxDelta();
    if ((int16_t)(0x17A0 - rd16(v_camX)) >= 0) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, 0x17A0);
}

/* $00DBA0. No targets left, $FF808C 9, the boss, a transition. */
void FlowB20(uint16_t obj)
{
    (void)obj;
    if (rd16(v_targets)) return;
    wr16(0x808C, 9);
    BossApproach();
    BeginTransition(0x11468);
}

/* $00DBBC. Once the transition is over, $FFDB44 -1, the next stage's art. */
void FlowB22(uint16_t obj)
{
    (void)obj;
    if (rd16(TRANSITION)) return;
    wr16(0xDB44, 0xFFFF);
    PreloadNextStage();
}
