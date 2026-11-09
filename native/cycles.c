/* The 68k's time. Each ported routine, as it is entered, charges the runtime's clock the cycles
 * the cartridge's routine takes (build/cycles_gen.inc, from tools/hybrid/costs.txt, the median
 * of its own time over the oracle's timed records, its callees' time left to them), so a frame
 * whose logic runs past the vertical blank on the cartridge runs past it here, and the next
 * vertical blank takes its short path, a lag frame (hal_native.c, cpu_charge).
 *
 * GCC's -finstrument-functions (the Makefile, on src/ only) calls the hook on every function,
 * one without a cost (a static block, a helper) charges nothing, its time being in its caller's
 * own cost. The table is sorted by function the first time it is needed. */
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "hal.h"
#include "native.h"

typedef struct { void (*fn)(void); uint32_t cycles; uint32_t addr; } Cost;

static Cost costs[] = {
#include "cycles_gen.inc"
};
static int sorted;

__attribute__((no_instrument_function))
static int by_fn(const void *a, const void *b)
{
    const Cost *x = a, *y = b;
    return x->fn < y->fn ? -1 : x->fn > y->fn;
}

__attribute__((no_instrument_function))
void __cyg_profile_func_enter(void *fn, void *site);
__attribute__((no_instrument_function))
void __cyg_profile_func_exit(void *fn, void *site);

void __cyg_profile_func_enter(void *fn, void *site)
{
    (void)site;
    if (!sorted) {
        qsort(costs, sizeof costs / sizeof *costs, sizeof *costs, by_fn);
        sorted = 1;
    }
    size_t lo = 0, hi = sizeof costs / sizeof *costs;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if ((void *)costs[mid].fn == fn) {
            static int trace = -1;
            if (trace < 0) trace = getenv("ALIENSOLDIER_TRACE_CHARGES") != NULL;
            if (trace) fprintf(stderr, "charge %06X %u\n", costs[mid].addr, costs[mid].cycles);
            cpu_charge(costs[mid].cycles);
            return;
        }
        if ((void *)costs[mid].fn < fn) lo = mid + 1;
        else hi = mid;
    }
}

void __cyg_profile_func_exit(void *fn, void *site) { (void)fn; (void)site; }
