/* The 68k's time. Each ported routine, as it is entered, charges the runtime's clock the cycles
 * the cartridge's routine takes (build/cycles_gen.inc, from tools/hybrid/costs.txt, the median
 * of its own time over the oracle's timed records, its callees' time left to them), so a frame
 * whose logic runs past the vertical blank on the cartridge runs past it here, and the next
 * vertical blank takes its short path, a lag frame (hal_native.c, cpu_charge).
 *
 * GCC's -finstrument-functions (the Makefile, on src/ only) calls the hook on every function,
 * one without a cost (a static block, a helper) charges nothing, its time being in its caller's
 * own cost. The table is sorted by function the first time it is needed. */
#include <stdlib.h>
#include "game.h"
#include "hal.h"
#include "native.h"

typedef struct { void (*fn)(void); uint32_t enter, leave; uint32_t addr; } Cost;   /* the cycles charged at entry (its own time before its first callee) and at return (the rest) */

static Cost costs[] = {
#include "cycles_gen.inc"
};
static int sorted;

__attribute__((no_instrument_function))
static int by_fn(const void *a, const void *b)
{
    const Cost *x = a, *y = b;
    uintptr_t f = (uintptr_t)x->fn, g = (uintptr_t)y->fn;      /* (as integers, Clang refuses ordering function pointers) */
    return f < g ? -1 : f > g;
}

__attribute__((no_instrument_function))
void __cyg_profile_func_enter(void *fn, void *site);
__attribute__((no_instrument_function))
void __cyg_profile_func_exit(void *fn, void *site);

/* the routines being run, a stack of their table indexes (-1 for a function without a cost, whose
 * charges are its caller's), for the charge at return and the trace's attribution */
static int32_t stack[1024];
static unsigned depth;

/* ALIENSOLDIER_MARK_FNS=ADDR,... (hex), a timing mark (cpu_mark, ALIENSOLDIER_MARKS) as each of
 * these routines is entered, before its cost, where a breakpoint on the cartridge's routine fires,
 * and one with the address | $1000000 as it returns */
static uint32_t mark_fns[256];
static int mark_n = -1;
__attribute__((no_instrument_function))
static int marked(uint32_t addr)
{
    if (mark_n < 0) {
        mark_n = 0;
        const char *e = getenv("ALIENSOLDIER_MARK_FNS");
        for (char *end; e && *e && mark_n < 256; e = *end ? end + 1 : end) {
            mark_fns[mark_n] = (uint32_t)strtoul(e, &end, 16);
            if (end == e) break;
            mark_n++;
        }
    }
    for (int i = 0; i < mark_n; i++) if (mark_fns[i] == addr) return 1;
    return 0;
}

void __cyg_profile_func_enter(void *fn, void *site)
{
    (void)site;
    if (!sorted) {
        qsort(costs, sizeof costs / sizeof *costs, sizeof *costs, by_fn);
        sorted = 1;
    }
    int32_t found = -1;
    size_t lo = 0, hi = sizeof costs / sizeof *costs;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if ((void *)costs[mid].fn == fn) { found = (int32_t)mid; break; }
        if ((void *)costs[mid].fn < fn) lo = mid + 1;
        else hi = mid;
    }
    if (depth < sizeof stack / sizeof *stack) stack[depth] = found;
    depth++;
    if (found >= 0) {
        if (mark_n && marked(costs[found].addr)) cpu_mark(costs[found].addr);
        cpu_charge_owner = costs[found].addr;
        cpu_charge_fit(costs[found].enter);
    }
}

/* a state loaded, the game goes on from MainLoop's wait, where no routine is open */
void native_cycles_reset(void) { depth = 0; cpu_charge_owner = 0; }

void __cyg_profile_func_exit(void *fn, void *site)
{
    (void)fn; (void)site;
    if (!depth) return;
    depth--;
    if (depth >= sizeof stack / sizeof *stack) return;
    int32_t k = stack[depth];
    if (k >= 0) {
        cpu_charge_owner = costs[k].addr;
        cpu_charge_fit(costs[k].leave);
        if (mark_n > 0 && marked(costs[k].addr)) cpu_mark(costs[k].addr | 0x1000000u);   /* (its return, all its time charged) */
    }
    for (unsigned d = depth; d-- > 0;)                  /* the caller's attribution back */
        if (stack[d] >= 0) { cpu_charge_owner = costs[stack[d]].addr; break; }
}
