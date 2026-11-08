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

/* ---- calls through computed addresses (dispatch.c) ---- */
void call68k(uint32_t addr);
void call68k_missing(uint32_t addr);     /* the tests' recorded call, natively a fatal error */
void call_object(uint32_t addr, uint16_t obj);       /* the same, the object in a5 */
void call_object_missing(uint32_t addr, uint16_t obj);

/* Registers the 68k keeps from one routine to another, kept in C globals (states carry them) */
extern uint32_t reg_a6;     /* a6, the tests set it from each recorded call (test/replay.c) */

/* the work RAM words the game's wait loops spin on, each followed by a comma, test/replay.c
 * finds the waits for the vertical blank by them (none named yet) */
#define WAIT_VARS
