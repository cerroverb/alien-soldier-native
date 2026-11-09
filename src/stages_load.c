/* Stage loading, the game's tiles sent straight to VRAM, the start of a transition. */
#include "game.h"

#define FONT_TILES 0x0ED7A4u          /* the font's tiles in ROM (the stage messages') */

#define REG(n) (v_vdpRegs + 2 * (n))
#define GAME_TILES 0x0ED7A4          /* the game's tiles in the cartridge */
#define PLAYER 0xA400

/* a DMA of the game's tiles (`length_regs`) to the VRAM command `hi`, `lo`, written below the
 * queue's cursor (which stays) and sent from there at once, the interrupts masked and the Z80
 * off the bus */
static void game_tiles_dma(uint16_t lo, uint16_t hi, uint32_t length_regs)
{
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, lo);
    q -= 2; wr16(q, hi);
    uint32_t src = GAME_TILES >> 1;
    wr32(v_scratch, src);
    uint8_t mid = rd8(v_scratch + 2), top = rd8(v_scratch + 1) & 0x7F;
    reg_d2 = (reg_d2 & ~0xFFu) | mid;
    q -= 2; wr16(q, (uint16_t)(0x9500 | (uint8_t)src));
    q -= 2; wr16(q, (uint16_t)(0x9600 | mid));
    q -= 2; wr16(q, (uint16_t)(0x9700 | top));
    q -= 2; wr16(q, 0x8F02);
    q -= 4; wr32(q, length_regs);
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    while (z80_busreq_bset()) {}
    vdp_ctrl16(rd16(REG(1)) | 0x10);
    vdp_ctrl(rd32(q));
    vdp_ctrl(rd32((uint16_t)(q + 4)));
    vdp_ctrl(rd32((uint16_t)(q + 8)));
    vdp_ctrl16(rd16((uint16_t)(q + 12)));
    vdp_ctrl16(rd16((uint16_t)(q + 14)));
    vdp_ctrl16(rd16(REG(1)) & (uint16_t)~0x10);
    while (!z80_busreq_bclr()) {}
    cpu_set_sr(sr);
}

/* $01127E. The game's tiles to VRAM $6000 ($4000 bytes). */
void LoadGameTiles(void) { game_tiles_dma(0x81, 0x6000, 0x94209000u); }

/* $011292. The game's first $A00 bytes of tiles to VRAM $D400. */
void LoadGameTilesD400(void) { game_tiles_dma(0x83, 0x5400, 0x94059300u); }

/* $0116AC. A transition begins, the $60 bytes at `at` cleared, their first word from the data
 * (a1), then the data's job list started (unless 0) and its palette faded to (v_scratch, unless
 * 0), the fade asked for (v_flashFlags 6), the stage timer stopped. */
void BeginTransitionAt(uint16_t at, uint32_t data)
{
    for (int k = 0; k < 0x60; k += 4) wr32((uint16_t)(at + k), 0);
    wr16(at, bus_rd16(data));
    uint32_t jobs = bus_rd32(data + 2);
    wr32(v_scratch, bus_rd32(data + 6));
    wr8(v_flashFlags, 6);
    set8(v_spawnList, 7);
    wr16(0x8114, 0);
    set8(v_timerStop, 0);
    if (jobs) NextJob(&jobs);
    if (rd32(v_scratch)) {
        LoadColoursKeep(rd32(v_scratch));
        FlashResetList();
    }
}

/* $0116A8. The same for the record at $FFC620. */
void BeginTransition(uint32_t data) { BeginTransitionAt(0xC620, data); }

/* ---- a stage's graphics, art and set-up, by v_stage ---- */

/* $012734. A list of jobs (a0), run at once in the modes $C, $10 and $3C, else started in the
 * background. */
void StageJobs(uint32_t list)
{
    uint16_t mode = rd16(v_mode);
    if (mode == 0x3C || mode == 0xC || mode == 0x10) RunCommands(list);
    else NextJob(&list);
}

/* $01176A. The graphics every stage has (a command list). */
void LoadCommonGraphics(void) { RunCommands(0x11776); }

/* $0111DA. A row of the font's tiles ($80 bytes from FONT_TILES + the row's offset) into the DMA
 * queue, to the font's VRAM address, both move on $400, the rows to go one less. Returns the
 * rows left as the 68k's N flag sees them (negative, done, nothing queued then). */
int16_t FontRowDma(void)
{
    if ((int16_t)rd16(0x8148) < 0) return (int16_t)rd16(0x8148);
    uint16_t q = rd16(v_dmaQueue), vram = rd16(0x8146);
    uint16_t cmd = (uint16_t)((vram & 0x3FFE) + 0x4000), high = (uint16_t)(((vram & 0xC000) >> 14) + 0x80);
    q -= 2; wr16(q, high);
    q -= 2; wr16(q, cmd);
    uint32_t src = (FONT_TILES + rd16(0x814A)) >> 1;
    wr32(v_scratch, src);
    uint8_t s2 = rd8((uint16_t)(v_scratch + 2)), s3 = rd8((uint16_t)(v_scratch + 1)) & 0x7F;
    q -= 1; wr8(q, (uint8_t)src);
    q -= 1; wr8(q, 0x95);
    q -= 1; wr8(q, s2);
    q -= 1; wr8(q, 0x96);
    q -= 1; wr8(q, s3);
    q -= 1; wr8(q, 0x97);
    q -= 2; wr16(q, 0x8F02);
    q -= 4; wr32(q, 0x94029300);
    wr16(v_dmaQueue, q);
    wr16(0x8146, (uint16_t)(vram + 0x400));
    wr16(0x814A, (uint16_t)(rd16(0x814A) + 0x400));
    wr16(0x8148, (uint16_t)(rd16(0x8148) - 1));
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | s2;                    /* (d2, the source's middle byte) */
    return (int16_t)rd16(0x8148);
}

/* $011722. The common graphics, then the stage's (the table at $11736). */
void LoadStageGraphics(void)
{
    LoadCommonGraphics();
    call68k(0x1176A + (uint32_t)(int16_t)rom16(0x11736 + rd16(v_stage)));
}

/* the stage's graphics, its group (v_stageGroup, its process table, 0, 4, 8 or $C), then
 * the jobs */
static void stage_graphics(uint16_t group, uint32_t list)
{
    wr16(v_stageGroup, group);
    StageJobs(list);
}

void StageGraphics0(void) { stage_graphics(0, 0x11790); }     /* $011780 */
void StageGraphics4(void) { stage_graphics(0, 0x11852); }     /* $011842 */
void StageGraphics7(void) { stage_graphics(0, 0x1189C); }     /* $01188C */
void StageGraphics8(void) { stage_graphics(0, 0x118E6); }     /* $0118D6 */
void StageGraphics13(void) { stage_graphics(4, 0x11A6E); }    /* $011A5C */
void StageGraphics16(void) { stage_graphics(4, 0x11AC2); }    /* $011AB0 */
void StageGraphics17(void) { stage_graphics(8, 0x11B06); }    /* $011AF4 */
void StageGraphics19(void) { stage_graphics(8, 0x11BAE); }    /* $011B9C */
void StageGraphics23(void) { stage_graphics(0xC, 0x11C82); }  /* $011C70 */
void StageGraphics24(void) { stage_graphics(0xC, 0x11D46); }  /* $011D34 */

/* $0117E2. Stage 0's, then more. */
void StageGraphics3(void)
{
    wr16(v_stageGroup, 0);
    StageGraphics0();
    StageJobs(0x117F6);
}

/* $011938. The jobs, then the chunks of a list rebased to $A000 (palette 1). */
void StageGraphics9(void)
{
    stage_graphics(4, 0x1195A);
    RebaseChunks(0x119BC, 0xA000);
}

/* $0119C8. Stage 12's, the group 4, the commands at $119FA, then the tiles at $FF9600 scaled
 * into VRAM from $6000 (ScaleTiles, 16 scales a step apart, the copy list at $FF9400). */
void StageGraphics12(void)
{
    wr16(v_stageGroup, 4);
    RunCommands(0x0119FAu);
    wr16(0x8048, 0x6000);
    wr16(0x804A, 0xF);
    wr16(0x8046, 1);
    ScaleTiles(0x9400, 0xFFFF9600u);
}

/* $011C00. */
void StageGraphics22(void)
{
    wr16(v_stageGroup, 0xC);
    set8(0x8144, 0);
    set8(v_cameraLock, 7);
    StageJobs(0x11C36);
}

/* $011C14. The same after the resampled tiles (ResampleStage20Tiles). */
void StageGraphics20(void)
{
    wr16(v_stageGroup, 0xC);
    set8(0x8144, 0);
    set8(v_cameraLock, 7);
    ResampleStage20Tiles();
    StageJobs(0x11C36);
}

/* ($011E1A, the stage art's lists) The art of a list into a job list built at $FF82A0, and
 * started, a word with bit 0 set is a job as it is (with a long and a word), an even word n
 * names the art at $11E6A + 2n (a compressed job, kind 7) to the VRAM address that follows,
 * whose tile ($800 set, the priority) goes to v_artTiles + n, a negative word ends it. */
void QueueStageArt(uint32_t list)
{
    uint16_t to = 0x82A0;
    for (;;) {
        uint16_t n = bus_rd16(list);
        list += 2;
        if ((int16_t)n < 0) break;
        if (n & 1) {
            wr16(to, n);
            wr32((uint16_t)(to + 2), bus_rd32(list));
            wr16((uint16_t)(to + 6), bus_rd16(list + 4));
            list += 6;
            to = (uint16_t)(to + 8);
            continue;
        }
        uint16_t vram = bus_rd16(list);
        list += 2;
        wr16(to, 7);
        wr32((uint16_t)(to + 2), rom32(0x11E6A + (uint32_t)(int16_t)(uint16_t)(n << 1)));
        wr16((uint16_t)(to + 6), vram);
        to = (uint16_t)(to + 8);
        uint16_t at = (uint16_t)(v_artTiles + n);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(vram >> 5);
        wr16(at, (uint16_t)reg_d2);
        wr16(at, rd16(at) | 0x800);
    }
    wr16(to, 0xFFFF);
    uint32_t jobs = 0xFFFF82A0u;
    NextJob(&jobs);
}

/* $011DD2. The stage's art (v_stage, the table at $11DE6). */
void LoadStageArt(void)
{
    wr8(0xA230, 0);
    call68k(0x11E1A + (uint32_t)(int16_t)rom16(0x11DE6 + rd16(v_stage)));
}

#define STAGE_PALETTE 0x0C1A2        /* the palette list most stages start with */

/* most stages', the palette, then the art list */
static void stage_art(uint32_t list)
{
    { uint32_t copy; LoadColours(STAGE_PALETTE, &copy); }
    QueueStageArt(list);
}

void StageArt0(void) { stage_art(0x11E9C); }      /* $011E86 */
void StageArt1(void) { stage_art(0x11EC0); }      /* $011EAA */
void StageArt2(void) { stage_art(0x11EE4); }      /* $011ECE */
void StageArt3(void) { stage_art(0x11F04); }      /* $011EEE */
void StageArt4(void) { stage_art(0x11F24); }      /* $011F0E */
void StageArt5(void) { stage_art(0x11F48); }      /* $011F32 */
void StageArt6(void) { stage_art(0x11F6C); }      /* $011F56 */
void StageArt7(void) { stage_art(0x11F94); }      /* $011F7E */
void StageArt8(void) { stage_art(0x11FB8); }      /* $011FA2 */
void StageArt9(void) { stage_art(0x11FD4); }      /* $011FBE */
void StageArt10(void) { stage_art(0x11FF8); }     /* $011FE2 */
void StageArt11(void) { stage_art(0x1201C); }     /* $012006 */
void StageArt15(void) { stage_art(0x120A6); }     /* $012090 */
void StageArt17(void) { stage_art(0x120E2); }     /* $0120CC */
void StageArt18(void) { stage_art(0x12106); }     /* $0120F0 */

/* $01202A. A palette only. */
void StageArt12(void) { { uint32_t copy; LoadColours(0x0C3F0, &copy); } }

/* $012046. */
void StageArt13(void)
{
    set8(0x80F8, 0);
    stage_art(0x12062);
}

/* $012068. Another palette, and a job list as it is. */
void StageArt14(void)
{
    set8(0x80F8, 0);
    { uint32_t copy; LoadColours(0x0C1E2, &copy); }
    uint32_t list = 0x12086;
    NextJob(&list);
}

/* $0120B4. Two palettes. */
void StageArt16(void)
{
    { uint32_t copy; LoadColours(0x0BF2C, &copy); }
    LoadColoursKeep(0x0C4DE);
}

/* job lists as they are */
static void stage_jobs_list(uint32_t list) { NextJob(&list); }
void StageArt19(void) { stage_jobs_list(0x1211E); }   /* $012112 */
void StageArt20(void) { stage_jobs_list(0x12134); }   /* $012128 */
void StageArt21(void) { stage_jobs_list(0x1214A); }   /* $01213E */
void StageArt23(void) { stage_jobs_list(0x12162); }   /* $012156 */

/* $012758. A stage's set-up record (a0), v_stageStep, v_spawnList (a long), $FF8114,
 * $FF8221, $FF8223, $FF808A, the camera's and plane B's positions (their whole parts), $FF80AA,
 * $FF80AC, the player's x and y (bytes, plus $80), then the palettes' list for sub_0B900. */
void StageConfig(uint32_t rec)
{
    wr16(v_stageStep, bus_rd16(rec));
    wr32(v_spawnList, bus_rd32(rec + 2));
    wr16(0x8114, bus_rd16(rec + 6));
    wr8(0x8221, bus_rd8(rec + 8));
    wr8(0x8223, bus_rd8(rec + 9));
    wr16(0x808A, bus_rd16(rec + 10));
    wr16(v_camX, bus_rd16(rec + 12));
    wr16(v_camY, bus_rd16(rec + 14));
    wr16(v_camBX, bus_rd16(rec + 16));
    wr16(v_camBY, bus_rd16(rec + 18));
    wr16(0x80AA, bus_rd16(rec + 20));
    wr16(0x80AC, bus_rd16(rec + 22));
    wr16(PLAYER + 0x10, (uint16_t)(bus_rd8(rec + 24) + 0x80));
    wr16(PLAYER + 0x14, (uint16_t)(bus_rd8(rec + 25) + 0x80));
    PaletteFromList(bus_rd32(rec + 26));
}

/* $0122A0. The weapons' four timers cleared. */
void ClearWeaponTimers(void)
{
    for (int k = 0; k < 4; k++) wr16((uint16_t)(v_weaponTimers + 2 * k), 0);
}

/* $01239A. $E0 bytes at $FF7800 cleared. */
void ClearRam7800(void)
{
    for (int k = 0; k < 56; k++) wr32((uint16_t)(0x7800 + 4 * k), 0);
}

/* rows of plane A's RAM copy (64 words each, at `rows`) filled with a tile word */
static void fill_rows(const uint16_t *rows, int n, uint16_t tile)
{
    for (int k = 0; k < 64; k++)
        for (int r = 0; r < n; r++) wr16((uint16_t)(rows[r] + 2 * k), tile);
}

/* ($012340, inside StageSetup8) Four rows of the RAM copy filled with tile $D, $FF780D set. */
void FillRowsD(void)
{
    static const uint16_t rows[] = { 0x0C80, 0x0D00, 0x0D80, 0x0E00 };
    fill_rows(rows, 4, 13);
    wr8(0x780D, 0x82);
}

/* the set-up's end shared by StageSetupSpecial0 and StageSetup8, ClearPriorityBits, then FillRowsD */
static void setup_rows_d(void)
{
    ClearPriorityBits();
    FillRowsD();
}

/* $0121F0. */
void StageSetupSpecial0(void)
{
    StageConfig(0x121FE);
    setup_rows_d();
}

/* $0121DE. The special set-up (by $FF814C, the table at $121EE). */
void StageSetupSpecial(void)
{
    call68k(0x121F0 + (uint32_t)(int16_t)rom16(0x121EE + rd16(0x814C)));
}

/* $01225C. The stage's set-up (v_stage, the table at $1226C). */
void StageSetup(void)
{
    call68k(0x122A0 + (uint32_t)(int16_t)rom16(0x1226C + rd16(v_stage)));
}

void StageSetup0(void) { StageConfig(0x127A8); }      /* $0122AE */
void StageSetup1(void) { StageConfig(0x127C6); }      /* $0122B8 */
void StageSetup2(void) { StageConfig(0x127E4); }      /* $0122C2 */
void StageSetup3(void) { StageConfig(0x12802); }      /* $0122CC */
void StageSetup4(void) { StageConfig(0x12820); }      /* $0122D6 */
void StageSetup5(void) { StageConfig(0x1283E); }      /* $0122E0 */
void StageSetup6(void) { StageConfig(0x1285C); }      /* $0122EA */
void StageSetup9(void) { StageConfig(0x128B6); }      /* $012372 */
void StageSetup10(void) { StageConfig(0x128D4); }     /* $01237C */
void StageSetup11(void) { StageConfig(0x128F2); }     /* $012386 */
void StageSetup12(void) { StageConfig(0x12910); }     /* $012390 */
void StageSetup13(void) { StageConfig(0x1292E); }     /* $0123AC */
void StageSetup14(void) { StageConfig(0x1294C); }     /* $0123B6 */
void StageSetup23(void) { StageConfig(0x12AD2); }     /* $0125B0 */
void StageSetup24(void) { StageConfig(0x12B2C); }     /* $0125DA */

/* $0122F4. Three rows of the RAM copy filled with tile $C. */
void StageSetup7(void)
{
    static const uint16_t rows[] = { 0x0480, 0x0500, 0x0C00 };
    StageConfig(0x1287A);
    wr16(0x5000, 0x81E0);
    fill_rows(rows, 3, 12);
    wr8(0x780C, 0x82);
}

/* $012330. */
void StageSetup8(void)
{
    StageConfig(0x12898);
    setup_rows_d();
}

/* $0123C0. The camera held between x $620 and $6A0. */
void StageSetup15(void)
{
    StageConfig(0x1296A);
    wr16(v_camMinX, 0x620);
    wr16(v_camMaxX, 0x6A0);
    set8(v_playerAction + 1, 6);
}

/* $0123DE. Four rows of tile $2FF, plane B by line and scrolled by column, an H-interrupt
 * effect, a block of chunks and its DMAs' commands, then a job list. */
void StageSetup16(void)
{
    static const uint16_t rows[] = { 0x0C00, 0x0C80, 0x0D00, 0x0D80 };
    wr16(v_stageGroup, 4);
    StageConfig(0x12988);
    fill_rows(rows, 4, 0x2FF);
    wr8(0x7AFF, 0x82);
    wr8(v_vdpRegs + 0x17, 4);
    wr8(v_scrollModeB, 3);
    wr16(v_camMinX, 0);
    wr16(v_camMaxX, 0);
    wr16(0x8220, 0xA);
    wr16(0x80C2, 0x50);
    wr16(v_hintEffect, 0x40);
    wr16(v_hintState, 0);
    for (int k = 0; k < 12; k++) wr16((uint16_t)(0xEC12 + 4 * k), 0xFFF0);
    wr16(0xC620, 0x484);
    wr16(0xC624, 0);
    DrawChunks(0x1249A);
    PatchQueue(0x81, 3);
    uint32_t list = 0x12488;
    NextJob(&list);
}

/* the tiles at $FF2000 moved by $150 */
static void offset_plane_b(void) { OffsetTiles(0x2000, 0, 0x150, 0x7F); }

/* $0124AA. */
void StageSetup17(void)
{
    StageConfig(0x129A6);
    offset_plane_b();
}

/* $0124CC. (Its call of $00E4FA is a bare rts.) */
void StageSetup18(void)
{
    StageConfig(0x129C4);
    offset_plane_b();
}

/* $012538. The chunks at $FF4000 moved by $180 (priority set), the player at x $180, the camera
 * $20 further, kept in $FFA928. */
void StageSetup19(void)
{
    OffsetTiles(0x4000, 0x8000, 0x180, 0xBF);
    StageConfig(0x12A5A);
    wr16(PLAYER + 0x10, 0x180);
    wr16(v_camX, (uint16_t)(rd16(v_camX) + 0x20));
    wr16(v_camLastX, rd16(v_camX));
}

/* bits 7 and 6 of v_cameraLock, then the record */
static void setup_scroll_flags(uint32_t rec)
{
    set8(v_cameraLock, 7);
    set8(v_cameraLock, 6);
    StageConfig(rec);
}

void StageSetup20(void) { setup_scroll_flags(0x12A78); }   /* $01256E */
void StageSetup21(void) { setup_scroll_flags(0x12A96); }   /* $012584 */
void StageSetup22(void) { setup_scroll_flags(0x12AB4); }   /* $01259A */

/* the start of a stage, $FF807A, the weapons' timers, the frame divider, the weapon state
 * (v_weaponState, 1-15 kept, else 2) and its art asked for (v_weaponArtDma, twice it), the
 * set-up, the weapon icons, then PlayerInit. (Each calls $012B68, a bare rts, after $FF807A.) */
static void stage_start(void (*setup)(void))
{
    wr16(0x807A, 0);
    ClearWeaponTimers();
    wr16(v_slowdown, 0);
    uint16_t state = rd16(v_weaponState);
    if (state != 0 && (int16_t)(state - 0x10) < 0) {
        wr16(v_weaponArtDma, (uint16_t)(state << 1));
    } else {
        wr16(v_weaponState, 2);
        wr16(v_weaponArtDma, 4);
    }
    setup();
    DrawWeaponIcons();
    PlayerInit();
}

/* $01221C. A stage starts. */
void StageStart(void) { stage_start(StageSetup); }

/* $01219E. The special one (StageSetupSpecial). */
void StageStartSpecial(void) { stage_start(StageSetupSpecial); }

/* the words the resampling reuses (the plane drawers' work words) */
#define RESAMPLE_ROWS  0x8048u            /* word, the rows less one */
#define RESAMPLE_TILES 0x804Au            /* word, the tiles across a row less one */

/* $01B7DC. A DMA sent at once, `bytes` of RAM at `src` to VRAM `vram` (`length_regs` the two
 * length register words), the interrupts masked and the Z80 off the bus, the command's two
 * words kept at v_dmaCommand. Leaves d2 as the 68k does, $80 with the address's top bits. */
void DmaRamNow(uint32_t src, uint32_t length_regs, uint16_t vram)
{
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    while (z80_busreq_bset()) {}
    vdp_ctrl16(rd16(REG(1)) | 0x10);
    vdp_ctrl16(0x8F02);
    vdp_ctrl(length_regs);
    uint32_t half = src >> 1;
    wr32(v_scratch, half);
    uint8_t mid = rd8(v_scratch + 2), top = rd8(v_scratch + 1);
    vdp_ctrl16((uint16_t)(0x9500 | (half & 0xFF)));
    vdp_ctrl16((uint16_t)(0x9600 | mid));
    vdp_ctrl16((uint16_t)(0x9700 | (top & 0x7F)));
    uint16_t high = (uint16_t)(0x80 | (vram >> 14));
    reg_d2 = high;
    wr16(v_dmaCommand, high);
    wr16(v_dmaCommand + 2, (uint16_t)((vram & 0x3FFF) + 0x4000));
    vdp_ctrl16(rd16(v_dmaCommand + 2));
    vdp_ctrl16(rd16(v_dmaCommand));
    vdp_ctrl16(rd16(REG(1)) & (uint16_t)~0x10);
    while (!z80_busreq_bclr()) {}
    cpu_set_sr(sr);
}

/* $012648. The tiles at v_scratch (RESAMPLE_ROWS + 1 pixel rows of RESAMPLE_TILES + 1 tiles)
 * laid out at $FF6000 a row at a time with its mirror after it (32 bytes a row), then each row
 * resampled across (RESAMPLE_ROWS + 1) / 8 rows of 24 tiles at $FF0000, the row's scale (a 16.16
 * step, a long per row at v_drawWork) walks the 64 pixels, wrapping. */
void ResampleTiles(void)
{
    uint32_t scales = rd32(v_drawWork), src = rd32(v_scratch);
    uint16_t dst = 0x6000;
    uint16_t d6 = 0;
    uint16_t rows = rd16(RESAMPLE_ROWS);
    uint16_t tiles = rd16(RESAMPLE_TILES);
    uint16_t pitch = (uint16_t)((tiles + 1) << 5);
    for (int r = rows; r >= 0; r--) {
        for (int t = tiles; t >= 0; t--) {
            wr32(dst, bus_rd32(src + (uint32_t)(int32_t)(int16_t)d6));
            dst += 4;
            d6 += 0x20;
        }
        uint16_t from = dst;
        for (int k = (tiles + 1) * 4 - 1; k >= 0; k--) {
            from--;
            uint8_t b = rd8(from);
            wr8(dst++, (uint8_t)((b >> 4) + (b << 4)));
        }
        d6 = (uint16_t)(d6 - pitch + 4);
        if (!(d6 & 0x1C)) d6 = (uint16_t)(d6 + pitch - 0x20);
    }
    uint16_t buf = 0x6000;
    uint16_t out = 0;
    uint32_t wrap = (uint32_t)((tiles + 1) << 3) << 16;
    for (int g = (int16_t)rows >> 3; g >= 0; g--) {
        for (int r = 7; r >= 0; r--) {
            uint32_t step = rd32((uint16_t)scales);
            scales += 4;
            uint32_t pos = 0;          /* d4, the position, swapped so its integer part is the low word */
            for (int t = 0x17; t >= 0; t--) {
                for (int k = 3; k >= 0; k--) {
                    uint8_t hi = rd8((uint16_t)(buf + (uint16_t)pos));
                    if (pos & 0x80000000u) hi = (uint8_t)(hi << 4);
                    hi &= 0xF0;
                    pos = (pos >> 16) | (pos << 16);
                    pos += step;
                    if ((int32_t)(pos - wrap) >= 0) pos -= wrap;
                    wr8(out, hi);
                    pos = (pos >> 16) | (pos << 16);
                    uint8_t lo = rd8((uint16_t)(buf + (uint16_t)pos));
                    if (!(pos & 0x80000000u)) lo = (uint8_t)((int8_t)lo >> 4);
                    lo &= 0xF;
                    pos = (pos >> 16) | (pos << 16);
                    pos += step;
                    if ((int32_t)(pos - wrap) >= 0) pos -= wrap;
                    wr8(out, rd8(out) | lo);
                    out++;
                    pos = (pos >> 16) | (pos << 16);
                }
                out += 0x1C;
            }
            out = (uint16_t)(out - 0x2FC);
            buf = (uint16_t)(buf + (wrap >> 16));
        }
        out += 0x2E0;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0xFFFF;
}

/* $0125EE. Stage 20's tiles, 96 row scales at $FF9800 ($600000 / ($2000 + $1A0 n), times $100),
 * the 96 rows of 4 tiles at $1C09B2 resampled (ResampleTiles) and the $2400 bytes made sent to
 * VRAM $3C00 at once. */
void ResampleStage20Tiles(void)
{
    uint16_t at = 0x9800, d1 = 0x2000;
    for (int k = 95; k >= 0; k--) {
        uint32_t q = 0x600000u / d1;
        wr32(at, (uint32_t)((int32_t)(int16_t)q << 8));
        at += 4;
        d1 += 0x1A0;
    }
    wr32(v_scratch, 0x1C09B2u);
    wr32(v_drawWork, 0xFFFF9800u);
    wr16(RESAMPLE_ROWS, 0x5F);
    wr16(RESAMPLE_TILES, 3);
    ResampleTiles();
    DmaRamNow(0xFFFF0000u, 0x93009412u, 0x3C00);
}

/* $03C110. The priority bit cleared from the tile words of the map buffers at $FF4020 ($F0
 * words), $FF4AC0 ($10), $FF4360 ($30) and $FF4400 ($30). */
void ClearPriorityBits(void)
{
    static const struct { uint16_t at, n; } runs[] = {
        { 0x4020, 0xF0 }, { 0x4AC0, 0x10 }, { 0x4360, 0x30 }, { 0x4400, 0x30 }
    };
    for (unsigned r = 0; r < 4; r++)
        for (uint16_t k = 0; k < runs[r].n; k++)
            wr16((uint16_t)(runs[r].at + 2 * k), rd16((uint16_t)(runs[r].at + 2 * k)) & 0x7FFF);
}
