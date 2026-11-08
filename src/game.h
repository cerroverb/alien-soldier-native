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

/* ---- the reset's set-up (boot.c) ---- */
void VdpInitRegs(void);                                              /* $002E08 */
void IoInit(void);                                                   /* $002E7E */
void FrameInit(void);                                                /* $002DD0 */
void ClearDmaArea(void);                                             /* $003134 */
void ClearRamF000(void);                                             /* $00311C */
void ClearRamB800(void);                                             /* $003054 */

/* ---- the pads (pads.c) ---- */
void ResetPads(void);                                                /* $0033A4 */
void ReadPads(void);                                                 /* $0033BA */
void ReadPad1(void);                                                 /* $0033D8 */
void ReadPad2(void);                                                 /* $0033FA */
uint8_t RemapButtons(uint8_t buttons, uint16_t map);                 /* $003462 d0.b, a3 -> d0.b */
uint8_t CopyBit(uint8_t buttons, uint8_t raw, uint8_t to, uint8_t from);   /* $00348C d0.b, d1.b, d2.b, d3.b -> d0.b */
uint8_t PadId(uint32_t port);                                        /* $00349A a2 -> d0.b */

/* ---- the vertical blank (vblank.c) ---- */
void VBlank(void);                                                   /* $000A7A */
void CheckPause(void);                                               /* $000B82 */
void GameFrame(void);                                                /* $000C16 */

/* ---- the VDP (vdp.c) ---- */
void VdpWriteReg0(void);                                             /* $000EDC */
void VdpWriteRegs(void);                                             /* $000E9C */
void VBlankDma(void);                                                /* $000D12 */

/* ---- the sound, the 68k's side (sound.c) ---- */
void UpdateSound(void);                                              /* $000BD4 */
int QueueSound(uint8_t id);                                          /* $0034EE d0.b -> !Z */

/* ---- arithmetic (math.c) ---- */
uint32_t Random(void);                                               /* $003980 -> d0 */

/* ---- called, not ported yet (test/stubs.c has their recorded stand-ins) ---- */
void HintEffect(void);
void SoundDriver(void);
void sub_29E2E(void);
void sub_23CBA(void);

/* ---- calls through computed addresses (dispatch.c) ---- */
void call68k(uint32_t addr);
void call68k_missing(uint32_t addr);     /* the tests' recorded call, natively a fatal error */
void call_object(uint32_t addr, uint16_t obj);       /* the same, the object in a5 */
void call_object_missing(uint32_t addr, uint16_t obj);

/* Registers the 68k keeps from one routine to another, kept in C globals (states carry them) */
extern uint32_t reg_a6;     /* a6, the tests set it from each recorded call (test/replay.c) */

/* the work RAM words the game's wait loops spin on, each followed by a comma, test/replay.c
 * finds the waits for the vertical blank by them (none named yet) */
#define WAIT_VARS v_jobBufferFull,
