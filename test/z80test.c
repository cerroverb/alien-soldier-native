/* The Z80 sample player's port (src/z80.c) against a .sndtrace (tools/oracle/sndtrace.py --dma)
 * the 68k's writes to Z80 RAM, the bus and the reset, and the VDP's DMAs, are applied in the order
 * the oracle made them, the player run where the oracle runs its Z80, and every YM2612 port write
 * the player makes (the DAC's address and data, FM 6's pan and key, the DAC on and off) must be the
 * oracle's, the same port and value at the same master clock.
 *
 * Where the oracle (Genesis Plus GX) runs its Z80, it runs the 68k a line at a time, then the Z80
 * to the line's end (and in the frame's first line to the vertical interrupt's clock first), and
 * the Z80 up to the 68k's time when the 68k writes the bus request or the reset. Between those
 * points a DMA the 68k starts is already there for every Z80 access the oracle makes after it, so
 * the player is run only at them. The frames start at the vertical blank, as the oracle's.
 *
 * The YM2612 writes made while the 68k holds the Z80's bus are the 68k's own (its sound driver)
 * they only set the chip's busy flag. Which they are goes by their times, the oracle logs the bus
 * request before the Z80 catches up to it, so the Z80's last writes come after it in the trace,
 * and the Z80 finishes the instruction under way, so its write can come a little after the request.
 *
 * --native, the player without its instructions (src/z80_native.c, --slowdown off) on the same
 * inputs. Its DAC levels (the data written to register $2A) must be the oracle's, every one in
 * order, how far each level's time is from the oracle's is printed (mean and max, master clocks),
 * and how many of all its YM2612 writes are the oracle's, in order and at their times.
 * usage, z80test [--native] FILE.sndtrace...   (Z80_DEBUG=1, the writes around a difference) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mem.h"
#include "z80.h"

struct w { uint64_t t; uint8_t port, val; };
static struct w *got;
static size_t ngot, capgot;

static void ym(int port, uint8_t value)
{
    if (ngot == capgot) got = realloc(got, (capgot = capgot ? capgot * 2 : 1 << 16) * sizeof *got);
    got[ngot++] = (struct w){ zp.zc, (uint8_t)port, value };
}

static uint32_t u32(const uint8_t *p) { return (uint32_t)(p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24); }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

#define LINE 3420u                                        /* master clocks a line */
#define FRAME (262u * LINE)
#define VINT 788u                                         /* the vertical interrupt in the frame's first line (H40) */
#define SETTLE 400                                        /* master clocks, longer than any of the player's instructions */

/* the bus requests, whether the 68k held the bus at time t */
static struct { uint64_t t; int taken; } *reqs;
static size_t nreqs;
static size_t req_at(uint64_t t)                         /* the requests at or before t */
{
    size_t lo = 0, hi = nreqs;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (reqs[mid].t <= t) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}
/* the 68k held the bus all through [t0, t1] */
static int bus_held(uint64_t t0, uint64_t t1)
{
    size_t k = req_at(t1);
    return k && reqs[k - 1].taken && req_at(t0) == k;
}

static uint64_t unwrap(uint32_t t32, uint32_t *last, uint64_t *high)
{
    if (t32 < *last && *last - t32 > 0x80000000u) *high += 1ull << 32;
    *last = t32;
    return *high | t32;
}

/* a time modulo 2^32 near t */
static uint64_t near(uint32_t v, uint64_t t)
{
    uint64_t x = (t & ~0xFFFFFFFFull) | v;
    if (x + 0x80000000u < t) x += 1ull << 32;
    else if (x > t + 0x80000000u && x >= 1ull << 32) x -= 1ull << 32;
    return x;
}

/* the events' sizes after their time */
static size_t skip(const uint8_t *d, size_t o, uint8_t t)
{
    switch (t) {
    case 1: return 2;
    case 2: return 1;
    case 3: return 3;
    case 4: case 5: return 2;
    case 6: return 4 + 4 * (size_t)u32(d + o);
    case 8: return 5;
    default: return 0;
    }
}

static void run_to(uint64_t t)
{
    while (t > zp.now) {
        uint64_t step = t - zp.now > 0x40000000u ? 0x40000000u : t - zp.now;
        z80_player_run((uint32_t)step);
    }
}

/* the oracle's points of running its Z80, up to t, the vertical interrupt's clock, the lines' ends */
static uint64_t frame_start, next_sync;
static void sync_to(uint64_t t)
{
    while (next_sync <= t) {
        run_to(next_sync);
        next_sync = next_sync == frame_start + VINT ? frame_start + LINE : next_sync + LINE;
    }
}

static int native;

/* the DAC levels of a list of writes, part I's data while its address is $2A */
static size_t levels(const struct w *v, size_t n, struct w *out)
{
    size_t k = 0;
    int addr = -1;
    for (size_t i = 0; i < n; i++) {
        if (v[i].port == 0) addr = v[i].val;
        else if (v[i].port == 1 && addr == 0x2A) out[k++] = v[i];
    }
    return k;
}

static int compare_native(const char *name, const struct w *want, size_t nwant)
{
    struct w *lg = malloc(sizeof *lg * (ngot + 1)), *lw = malloc(sizeof *lw * (nwant + 1));
    size_t ng = levels(got, ngot, lg), nw = levels(want, nwant, lw), i = 0;
    while (i < ng && i < nw && lg[i].val == lw[i].val) i++;
    int ok = i == ng && i == nw;
    double sum = 0, ssum = 0;
    uint64_t max = 0;
    for (size_t k = 0; k < i; k++) {
        int64_t d = (int64_t)(lg[k].t - lw[k].t);
        uint64_t a = (uint64_t)(d < 0 ? -d : d);
        sum += (double)a;
        ssum += (double)d;
        if (a > max) max = a;
    }
    size_t same = 0, at = 0;
    while (same < ngot && same < nwant && got[same].port == want[same].port && got[same].val == want[same].val) {
        if (got[same].t == want[same].t) at++;
        same++;
    }
    printf("%s: native player: %zu / %zu DAC levels match in order (%zu made); their times off by %.1f master clocks mean"
           " (%.1f signed), %llu max; %zu / %zu of all its YM2612 writes the oracle's in order, %zu at their times",
           name, i, nw, ng, i ? sum / (double)i : 0.0, i ? ssum / (double)i : 0.0, (unsigned long long)max, same, nwant, at);
    if (!ok) {
        printf("; first difference at level %zu:", i);
        if (i < ng) printf(" got %02x at frame %u + %u,", lg[i].val, (unsigned)(lg[i].t / FRAME), (unsigned)(lg[i].t % FRAME));
        else printf(" got none,");
        if (i < nw) printf(" expected %02x at frame %u + %u", lw[i].val, (unsigned)(lw[i].t / FRAME), (unsigned)(lw[i].t % FRAME));
        else printf(" expected none");
        if (getenv("Z80_DEBUG"))
            for (size_t k = i > 8 ? i - 8 : 0; k < i + 8 && (k < ng || k < nw); k++)
                printf("\n  %8zu  got %02x @%-12llu  want %02x @%llu", k, k < ng ? lg[k].val : 0,
                       (unsigned long long)(k < ng ? lg[k].t : 0), k < nw ? lw[k].val : 0, (unsigned long long)(k < nw ? lw[k].t : 0));
    }
    if (getenv("Z80_DEBUG")) {                           /* the first write at another time */
        size_t k = 0;
        while (k < same && got[k].t == want[k].t) k++;
        if (k < same)
            for (size_t j = k > 4 ? k - 4 : 0; j < k + 6 && j < same; j++)
                printf("\n  write %zu: port %d = %02x  got @%llu  want @%llu (%+lld)", j, got[j].port, got[j].val,
                       (unsigned long long)got[j].t, (unsigned long long)want[j].t, (long long)(got[j].t - want[j].t));
    }
    printf("\n");
    free(lg);
    free(lw);
    return !ok;
}

static int run(const char *path)
{
    const char *name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
    FILE *f = fopen(path, "rb");
    if (!f) { printf("%s: cannot open\n", name); return 1; }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc((size_t)len);
    if (fread(d, 1, (size_t)len, f) != (size_t)len) { fclose(f); free(d); return 1; }
    fclose(f);
    if (memcmp(d, "MDST", 4) || u32(d + 4) < 3 || u32(d + 4) > 4) { printf("%s: not a sndtrace\n", name); free(d); return 1; }
    if (u32(d + 16) & 4) { printf("%s: recorded by the runtime, not the oracle, skipped\n", name); free(d); return 0; }
    if (u32(d + 16) & 2) { printf("%s: recorded with the Nuked FM core (another busy flag), skipped\n", name); free(d); return 0; }
    if (!(u32(d + 16) & 1)) { printf("%s: not from power on (the player's registers unknown), skipped\n", name); free(d); return 0; }
    if (u32(d + 4) != 4) { printf("%s: without the DMAs (sndtrace.py --dma), skipped\n", name); free(d); return 0; }
    size_t o = 20;
    z80_player_native = native;
    z80_player_power_on();
    memcpy(z80_mem, d + o, 0x2000);
    o += 0x2000 + 12;
    ngot = 0;
    z80_player_ym = ym;
    nreqs = 0;
    reqs = realloc(reqs, sizeof *reqs * (size_t)(len / 7 + 1));
    {
        uint64_t hi2 = 0;
        uint32_t last2 = 0;
        for (size_t p = o; p < (size_t)len;) {
            uint8_t t = d[p++];
            if (t == 7 || t > 8) break;
            uint64_t time = unwrap(u32(d + p), &last2, &hi2);
            p += 4;
            if (t == 4) {
                reqs[nreqs].t = time;
                reqs[nreqs++].taken = (u16(d + p) & 0x100) != 0;
            }
            p += skip(d, p, t);
        }
    }
    struct w *want = malloc(sizeof *want * (size_t)(len / 6 + 1));
    size_t nwant = 0, n68k = 0;
    uint64_t high = 0;
    uint32_t last = 0;
    frame_start = 0;
    next_sync = VINT;
    zp.frame = VINT;                /* the player's frame starts at the interrupt, as the native's (its grids count from 788 before) */
    while (o < (size_t)len) {
        uint8_t t = d[o++];
        if (t == 7) break;
        uint64_t time = unwrap(u32(d + o), &last, &high);
        o += 4;
        if (t != 1) sync_to(time);
        switch (t) {
        case 1:
            if (time >= SETTLE && bus_held(time - SETTLE, time)) {   /* the 68k's own */
                if (d[o] & 1) z80_player_ym_busy(time);
                n68k++;
            } else {
                want[nwant++] = (struct w){ time, d[o], d[o + 1] };
            }
            o += 2;
            break;
        case 2: o += 1; break;
        case 3:                     /* (the oracle takes them only with the bus held, out of reset) */
            if (zp.bus_taken && zp.running) z80_mem[u16(d + o) & 0x1FFF] = d[o + 2];
            o += 3;
            break;
        case 4: run_to(time); z80_player_busreq(u16(d + o)); o += 2; break;
        case 5: run_to(time); z80_player_reset(u16(d + o)); o += 2; break;
        case 6:                                          /* a frame's end, the next starts */
            o += 4 + 4 * (size_t)u32(d + o);
            run_to(time);
            frame_start = time;
            next_sync = time + VINT;
            z80_player_frame();
            zp.frame += VINT;
            break;
        case 8:
            z80_player_dma(u32(d + o) ? near(u32(d + o), time) : 0, d[o + 4]);
            o += 5;
            break;
        default: printf("%s: bad tag %d\n", name, t); free(d); free(want); return 1;
        }
    }
    if (native) {
        int bad = compare_native(name, want, nwant);
        free(d);
        free(want);
        return bad;
    }
    size_t i = 0, ndata = 0;
#define SAME(a, b) ((a).t == (b).t && (a).port == (b).port && (a).val == (b).val)
    while (i < ngot && i < nwant && SAME(got[i], want[i])) ndata += want[i++].port & 1;
    int ok = i == ngot && i == nwant;
    printf("%s: %zu / %zu of the player's YM2612 writes match at their times (%zu of data; %zu the 68k's)",
           name, i, nwant, ndata, n68k);
    if (!ok) {
        printf("; first difference at %zu:", i);
        if (i < ngot) printf(" got port %d = %02x at frame %u + %u,", got[i].port, got[i].val, (unsigned)(got[i].t / FRAME), (unsigned)(got[i].t % FRAME));
        else printf(" got none,");
        if (i < nwant) printf(" expected port %d = %02x at frame %u + %u", want[i].port, want[i].val, (unsigned)(want[i].t / FRAME), (unsigned)(want[i].t % FRAME));
        else printf(" expected none");
        if (getenv("Z80_DEBUG"))
            for (size_t k = i > 8 ? i - 8 : 0; k < i + 8 && (k < ngot || k < nwant); k++)
                printf("\n  %6zu  got %d = %02x @%-12llu  want %d = %02x @%llu", k,
                       k < ngot ? got[k].port : -1, k < ngot ? got[k].val : 0, (unsigned long long)(k < ngot ? got[k].t : 0),
                       k < nwant ? want[k].port : -1, k < nwant ? want[k].val : 0, (unsigned long long)(k < nwant ? want[k].t : 0));
    }
    printf("\n");
    free(d);
    free(want);
    return !ok;
}

int main(int argc, char **argv)
{
    const char *rom = getenv("ALIENSOLDIER_ROM");
    if (!rom_load(rom ? rom : "Alien Soldier (J) [!].bin")) { fprintf(stderr, "no ROM\n"); return 2; }
    int bad = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--native")) { native = 1; continue; }
        bad |= run(argv[i]);
    }
    return bad;
}
