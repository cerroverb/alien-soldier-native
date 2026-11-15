/* Alien Soldier in C, the ported routines, by the part of the game they belong to. Each is the
 * 68k routine of the same name (tools/disasm/names.txt). The comment after each prototype gives
 * its address and registers, "$003156 a2 -> d0.b", the registers its parameters were (results
 * aside), then its results (the return value, then the pointer parameters), a flag Z / N / C
 * when it returns one. The tests' adapters are generated from these (tools/gen_ports.py), a
 * comment with "manual" has its adapter in test/ports.c. */
#pragma once
#include <stdint.h>
#include "mem.h"
#include "hal.h"
#include "symbols_gen.h"
#include "sound.h"
#include "ui.h"
#include "stages.h"
#include "player.h"
#include "frontend.h"
#include "bosses2.h"
#include "bosses.h"
#include "enemies.h"

/* ---- the reset and the main loop (boot.c) ---- */
extern int checksum_check;
void Start(void);                                                    /* $000200 */
void MainLoop(void);                                                 /* ($000462, the reset's end) */
void VdpInitRegs(void);                                              /* $002E08 */
void IoInit(void);                                                   /* $002E7E */
void FrameInit(void);                                                /* $002DD0 */
void ClearDmaArea(void);                                             /* $003134 */
void ClearRamF000(void);                                             /* $00311C */
void ClearRamB800(void);                                             /* $003054 */

/* ---- clearing, and the screen resets (clear.c) ---- */
void ScreenResetBoot(void);                                          /* $002D40 */
void ScreenReset(void);                                              /* $002D6C */
void ClearVideo(void);                                               /* $002D94 */
void ClearObjects(void);                                             /* $002DB4 */
void ClearPaletteRam(void);                                          /* $0030D4 */
void ClearPalette(void);                                             /* $002DCA */
void ClearTiles(void);                                               /* $002DFE */
void VdpShadowRegsBoot(void);                                        /* $002E2A */
void VdpShadowRegs(void);                                            /* $002E32 */
void ClearRamFF0000(void);                                           /* $002EBC */
void ClearRam8000(void);                                             /* $002EF0 */
void ClearRamA000(void);                                             /* $002F08 */
void ClearRamA200(void);                                             /* $002F36 */
void ClearRamA400(void);                                             /* $002FAE */
void ClearRamA800(void);                                             /* $002FDC */
void ClearRamA800Head(void);                                         /* $002FF4 */
void ClearRamA900(void);                                             /* $00300C */
void ClearTilePixelArea(void);                                       /* $00303C */
void ClearRamBE00(void);                                             /* $00306C */
void ClearObjectRam(void);                                           /* $003084 */
void ClearSprites(void);                                             /* $0030BC */
void ClearHScroll(void);                                             /* $0030EC */
void ClearVScroll(void);                                             /* $003104 */
void ClearTilesVram(void);                                           /* $00317C */
void ClearPlaneA(void);                                              /* $00320C */
void ClearPlaneB(void);                                              /* $00326C */
void ClearHScrollVram(void);                                         /* $00329C */
void ClearSpritesVram(void);                                         /* $0032CC */

/* ---- the pads (pads.c) ---- */
void ResetPads(void);                                                /* $0033A4 */
void ReadPads(void);                                                 /* $0033BA */
void ReadPad1(void);                                                 /* $0033D8 */
void ReadPad2(void);                                                 /* $0033FA */
uint8_t RemapButtons(uint8_t buttons, uint16_t map);                 /* $003462 d0.b, a3 -> d0.b */
uint8_t CopyBit(uint8_t buttons, uint8_t raw, uint8_t to, uint8_t from);   /* $00348C d0.b, d1.b, d2.b, d3.b -> d0.b */
uint8_t PadId(uint32_t port);                                        /* $00349A a2 -> d0.b */

/* ---- mode 0, the region check (mode0.c) ---- */
void Mode0(void);                                                    /* $0004BA */

/* ---- the vertical blank (vblank.c) ---- */
void VBlank(void);                                                   /* $000A7A */
void CheckPause(void);                                               /* $000B82 */
void GameFrame(void);                                                /* $000C16 */

/* ---- H-interrupt effects (hint.c) ---- */
void HintEffect(void);                                               /* $001356 a6=reg_a6 -> a6=reg_a6 */
void HintNone(void);                                                 /* $0013BC */
void HintLines0(void);                                               /* $0013DE -> a6=reg_a6 */
void HintLines1Regs(void);                                           /* $001436 -> a6=reg_a6 */
void HintLines7(void);                                               /* $00147E -> a6=reg_a6 */
void HintLines7b(void);                                              /* $0014B6 -> a6=reg_a6 */
void HintBands0(void);                                               /* $0014EE -> a6=reg_a6 */
void HintScroll(void);                                               /* $001546 */
void HintBands1(void);                                               /* $0015BC -> a6=reg_a6 */
void HintBands3(void);                                               /* $0015F4 -> a6=reg_a6 */
void HintBands7(void);                                               /* $00162C -> a6=reg_a6 */
void HintLines1(void);                                               /* $001662 -> a6=reg_a6 */
void HintSplit(void);                                                /* $00169A -> a6=reg_a6 */
void HintRows1(void);                                                /* $00172A -> a6=reg_a6 */
void HintPlanes(void);                                               /* $001782 -> a6=reg_a6 */
void HintLine3(void);                                                /* $001904 -> a6=reg_a6 */
void HintWater(void);                                                /* $00195C */
void HintLine3b(void);                                               /* $001A8E -> a6=reg_a6 */
void HintLines1c(void);                                              /* $001ADC -> a6=reg_a6 */
void HintRows0(void);                                                /* $001B24 -> a6=reg_a6 */
void HintHalf(void);                                                 /* $001C1E */
void HintHandler(void);                                              /* (the H-interrupt, the handler copied to v_hintCode) */

/* ---- the VDP (vdp.c) ---- */
void VdpWriteReg0(void);                                             /* $000EDC */
void VdpWriteRegs(void);                                             /* $000E9C */
void VBlankDma(void);                                                /* $000D12 */
void QueueDma(uint32_t command, uint32_t src, uint32_t length_regs); /* (a helper, a DMA into the queue) */

/* ---- background jobs and command lists, copies and decompression (jobs.c) ---- */
void RunCommands(uint32_t list);                                     /* $00263E a0 */
uint32_t CmdCopyToRam(uint32_t list);                                /* $002670 a0 -> a0 */
uint32_t CmdCopyToVram(uint32_t list);                               /* $002686 a0 -> a0 */
uint32_t CmdDecodeToRam(uint32_t list);                              /* $0026D4 a0 -> a0 */
uint32_t CmdDecodeToVram(uint32_t list);                             /* $002700 a0 -> a0 */
uint32_t CmdRleToRam(uint32_t list);                                 /* $00272C a0 -> a0 */
uint32_t CmdRleToVram(uint32_t list);                                /* $002746 a0 -> a0 */
uint16_t NextJob(uint32_t *list);                                    /* $0027D8 -> d0.w, a0 */
void RunJobs(void);                                                  /* $002866 */
/* a job's place while it waits for the vertical blank to take its buffer (jobs.c), what the
 * 68k kept in its registers and on its stack there, so that a state taken at that wait goes on
 * from it (native/state.c, run-ahead, save states). job 0, none waiting */
typedef struct { uint32_t job, src, vram, n, last, list, cost; } JobWait;
extern JobWait job_wait;
void JobCopyToRam(void);                                             /* $0028AC */
void JobCopyToVram(void);                                            /* $0028C2 */
void JobDecodeToRam(void);                                           /* $0028EA */
void JobDecodeToVram(void);                                          /* $002906 */
void JobRleToRam(void);                                              /* $00295C */
void JobRleToVram(void);                                             /* $002972 */
void RleChunk(uint32_t end, uint32_t *src, uint32_t *dst);           /* $0029B6 a4 -> a1, a2 */
void RleRun(uint32_t *src, uint32_t *dst);                           /* $0029D4 -> a1, a2 */
void ClearTilePixels(void);                                          /* $002A58 */
uint32_t DecodeTile(uint32_t src);                                   /* $002A68 a1 -> a1 */
uint32_t PackTile(uint32_t dst);                                     /* $002BDC a2 -> a2 */
uint32_t WriteTileVram(uint32_t vram);                               /* $002C08 a3 -> a3 */
void QueueTileDma(uint32_t bytes, uint32_t *src, uint32_t *vram);    /* $002C62 d1 -> a2, a3 */

/* ---- sprites (sprites.c) ---- */
void BuildSprites(void);                                             /* $002016 */
void SpritesStart(void);                                             /* $0021F0 */
uint32_t Animate(uint16_t obj, uint32_t script, uint32_t d3);       /* $002160 a5, a4, d3 -> a4 */
uint32_t ObjectScript(uint16_t obj);                                 /* $00218C a5 -> a4 */
void DrawMapping(uint16_t obj, uint32_t map, uint16_t *count, uint16_t *at);   /* $0022C4 a5, a4 -> d4.b, a3 */
void DrawMappingDma(uint16_t obj, uint32_t map, uint16_t *count, uint16_t *at, uint16_t *dma);   /* $002384 a5, a4 -> d4.w, a3, a2 */
void DrawPlayerSprites(uint16_t obj, uint16_t *count, uint16_t *at); /* $00208E a5 -> d4.b, a3 */
void QueueDmaBlock(uint16_t *q, uint32_t src, uint16_t *vram);       /* $001F6A a1 -> a0, d0.w */
void DrawSpriteList(uint32_t list);                                  /* $00258C a0 */
void LoadPalettes(uint32_t list);                                    /* $001FC8 a0 */
uint32_t LoadPaletteLine(uint32_t *list, uint32_t to);               /* $001FE2 a2 -> a2, a0 */

/* ---- the sound, the 68k's side (sound.c), sound.h ---- */

/* ---- arithmetic (math.c) ---- */
uint32_t Random(void);                                               /* $003980 -> d0 */

/* ---- calls through computed addresses (dispatch.c) ---- */
void call68k(uint32_t addr);
void call68k_missing(uint32_t addr);     /* the tests' recorded call, natively a fatal error */
void call_object(uint32_t addr, uint16_t obj);       /* the same, the object in a5 */
void call_object_missing(uint32_t addr, uint16_t obj);

/* Registers the 68k keeps from one routine to another, kept in C globals (states carry them) */
extern uint32_t reg_d2;    /* d2 as the last routine to write it left it, an object's routine reads
                               the one before's (BirdFall), natively every routine that writes d2
                               must keep it (REG_D2_CHECK=1 make test lists those that do not) */
extern uint32_t reg_a6;     /* a6, the tests set it from each recorded call (test/replay.c) */

/* the work RAM words the game's wait loops spin on, each followed by a comma, test/replay.c
 * finds the waits for the vertical blank by them (none named yet) */
#define WAIT_VARS v_jobBufferFull,
