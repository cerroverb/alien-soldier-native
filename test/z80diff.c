/* The two sample players side by side (src/z80.c, instruction by instruction, src/z80_native.c,
 * access to access) on the same generated 68k activity, the bus held at random times, drum and
 * voice requests written as src/sound.c writes them (the DAC track's notes, the voices' single
 * samples and mixing slots), requests while two samples mix, the vertical blank's $1FFF and its
 * DMAs from the 68k's bus (in parts too), long stretches of $1FFF set. Every YM2612 write (port,
 * value, master clock) must be the same, and so must what the 68k reads of the mailbox ($1F2A,
 * $1FFC, $1FFD, the slots' flags) at each hold. This reaches paths the oracle's traces do not.
 * usage, z80diff [FRAMES [SEED]]   (the ROM, ALIENSOLDIER_ROM or "Alien Soldier (J) [!].bin") */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mem.h"
#include "z80.h"

#define FRAME 896040u
#define PROGRAM 0x083E70u
#define DAC_SAMPLES 0x0824A2u                                 /* (src/sound.c) */
#define VOICE_SAMPLES 0x082DECu

struct w { uint64_t t; uint8_t port, val; };
static struct { struct Z80Player zp; uint8_t mem[0x2000]; struct w *w; size_t n, cap; } pl[2];
static int cur;

static void ym(int port, uint8_t value)
{
    if (pl[cur].n == pl[cur].cap) pl[cur].w = realloc(pl[cur].w, (pl[cur].cap = pl[cur].cap ? pl[cur].cap * 2 : 1 << 16) * sizeof *pl[cur].w);
    pl[cur].w[pl[cur].n++] = (struct w){ zp.zc, (uint8_t)port, value };
}

static void in(int p) { cur = p; z80_player_native = p; zp = pl[p].zp; memcpy(z80_mem, pl[p].mem, sizeof z80_mem); }
static void out(int p) { pl[p].zp = zp; memcpy(pl[p].mem, z80_mem, sizeof z80_mem); }

static uint64_t now;
static uint32_t seed = 1;
static uint32_t rnd(uint32_t n) { seed = seed * 1103515245u + 12345u; return (seed >> 8) % n; }

static void run_to(uint64_t t)
{
    for (int p = 0; p < 2; p++) {
        in(p);
        while (t > zp.now) {
            uint64_t step = t - zp.now > 0x40000000u ? 0x40000000u : t - zp.now;
            z80_player_run((uint32_t)step);
        }
        out(p);
    }
    now = t;
}

static long holds, flag_diffs;
static void busreq(uint16_t v) { for (int p = 0; p < 2; p++) { in(p); z80_player_busreq(v); out(p); } }
static void reset(uint16_t v) { for (int p = 0; p < 2; p++) { in(p); z80_player_reset(v); out(p); } }
static void dma(uint64_t end, int more) { for (int p = 0; p < 2; p++) { in(p); z80_player_dma(end, more); out(p); } }
static void frame(void) { for (int p = 0; p < 2; p++) { in(p); z80_player_frame(); out(p); } }
static void zram(uint16_t a, uint8_t v) { pl[0].mem[a & 0x1FFF] = v; pl[1].mem[a & 0x1FFF] = v; }
static uint8_t peek(uint16_t a) { return pl[0].mem[a & 0x1FFF]; }

/* the bus taken at the current time, what the 68k reads must be the same for both */
static void take(void)
{
    busreq(0x100);
    holds++;
    static const uint16_t seen[] = { 0x1F2A, 0x1FFC, 0x1FFD, 0x1FFE, 0x1F86, 0x1FA6, 0x1F87, 0x1FA7 };
    for (size_t i = 0; i < sizeof seen / sizeof *seen; i++)
        if (pl[0].mem[seen[i]] != pl[1].mem[seen[i]]) {
            if (!flag_diffs++)
                printf("first mailbox difference: $%04X %02x / %02x at frame %llu + %llu\n", seen[i], pl[0].mem[seen[i]],
                       pl[1].mem[seen[i]], (unsigned long long)(now / FRAME), (unsigned long long)(now % FRAME));
        }
}

/* a request as src/sound.c writes them, a single sample (the DAC track's or a voice's), or a
 * voice into a mixing slot */
static void request(void)
{
    uint32_t desc;
    if (rnd(3)) {
        desc = DAC_SAMPLES + 8u * rnd(8);
        zram(0x1FFD, 1);
    } else {
        desc = VOICE_SAMPLES + 8u * rnd(0x2F);
        if (rom8(desc + 5) & 1) {                              /* a mixing slot (voice_slot) */
            uint16_t slot = rnd(2) ? 0x1F80 : 0x1FA0;
            uint32_t p = ((uint32_t)rom16(desc) << 8) + ((rom8(desc + 3) << 8 | rom8(desc + 2)) & 0x7FFF);
            if (!(peek(0x1FFC) & 1)) { zram(0x1FFE, 0x80); zram(0x1FFD, 0x80); }
            zram((uint16_t)(slot + 6), 0x80);
            zram(slot, rom8(desc)); zram((uint16_t)(slot + 1), rom8(desc + 1));
            for (int k = 0; k < 4; k++) zram((uint16_t)(slot + 2 + k), rom8(p + (uint32_t)k));
            zram(0x1FFB, rom8(desc + 5)); zram((uint16_t)(slot + 7), rom8(desc + 5));
            zram(0x1FFA, 0xC0);
            return;
        }
        zram(0x1FFD, 0x80);
    }
    zram(0x1FE8, rom8(desc)); zram(0x1FE9, rom8(desc + 1));
    zram(0x1FE6, rom8(desc + 2)); zram(0x1FE7, rom8(desc + 3));
    zram(0x1FFE, rom8(desc + 4)); zram(0x1FFB, rom8(desc + 5));
    zram(0x1FF9, rom8(desc + 6)); zram(0x1FFA, rom8(desc + 6)); zram(0x1FF8, (uint8_t)(0x40 << rnd(2)));
}

int main(int argc, char **argv)
{
    const char *rom = getenv("ALIENSOLDIER_ROM");
    if (!rom_load(rom ? rom : "Alien Soldier (J) [!].bin")) { fprintf(stderr, "no ROM\n"); return 2; }
    long frames = argc > 1 ? atol(argv[1]) : 3000;
    seed = argc > 2 ? (uint32_t)atol(argv[2]) : 1;
    for (int p = 0; p < 2; p++) {
        in(p);
        z80_player_power_on();
        z80_player_ym = ym;
        out(p);
    }
    busreq(0x100);
    for (uint32_t i = 0; i < 0xC00; i++) zram((uint16_t)i, rom8(PROGRAM + i));
    run_to(20000);
    reset(0x100);
    run_to(21000);
    busreq(0);
    long long1fff = 0;
    for (long f = 0; f < frames; f++) {
        uint64_t base = (uint64_t)f * FRAME;
        run_to(base);
        frame();
        /* the vertical blank, $1FFF set, the DMAs from the 68k's bus (some in parts), $1FFF clear */
        run_to(base + 1000 + rnd(400));
        take(); zram(0x1FFF, 1);
        run_to(now + 300 + rnd(200)); busreq(0);
        uint64_t t = now + 500 + rnd(3000);
        for (int k = rnd(4); k > 0; k--) {
            run_to(t);
            uint64_t end = t + 2000 + rnd(40000);
            if (rnd(4)) dma(end, 0);
            else {
                uint64_t part = t + 3420;
                while (part < end) { dma(part, 1); run_to(part); part += 3420; }
                dma(end, 0);
            }
            t = end + rnd(5000);
        }
        run_to(t);
        if (long1fff > 0) long1fff--;
        else {
            take(); zram(0x1FFF, 0);
            run_to(now + 300 + rnd(200)); busreq(0);
            if (!rnd(40)) long1fff = 1 + rnd(4);                 /* $1FFF kept set for frames */
        }
        /* the sound driver's holds, some with a request */
        uint64_t at = now + 2000;
        for (int k = rnd(30); k > 0 && at < base + FRAME - 20000; k--) {
            at += 1000 + rnd(30000);
            if (at >= base + FRAME - 3000) break;
            run_to(at);
            take();
            if (!rnd(6)) request();
            run_to(now + 100 + rnd(2500));
            busreq(0);
            at = now;
        }
    }
    run_to((uint64_t)frames * FRAME);
    size_t i = 0;
    while (i < pl[0].n && i < pl[1].n && pl[0].w[i].t == pl[1].w[i].t && pl[0].w[i].port == pl[1].w[i].port && pl[0].w[i].val == pl[1].w[i].val) i++;
    size_t lv = 0;
    for (size_t k = 0, addr = 0; k < i; k++) {
        if (pl[0].w[k].port == 0) addr = pl[0].w[k].val;
        else if (pl[0].w[k].port == 1 && addr == 0x2A) lv++;
    }
    int ok = i == pl[0].n && i == pl[1].n && !flag_diffs;
    printf("z80diff: %ld frames, seed %u, %ld holds: %zu / %zu YM2612 writes the same at the same times (%zu DAC levels), "
           "%ld mailbox differences at a hold\n", frames, argc > 2 ? (unsigned)atol(argv[2]) : 1u, holds, i,
           pl[0].n > pl[1].n ? pl[0].n : pl[1].n, lv, flag_diffs);
    if (i < pl[0].n || i < pl[1].n) {
        for (size_t k = i > 4 ? i - 4 : 0; k < i + 4; k++)
            printf("  %zu: cycle-timed %d = %02x @%llu   native %d = %02x @%llu\n", k,
                   k < pl[0].n ? pl[0].w[k].port : -1, k < pl[0].n ? pl[0].w[k].val : 0, (unsigned long long)(k < pl[0].n ? pl[0].w[k].t : 0),
                   k < pl[1].n ? pl[1].w[k].port : -1, k < pl[1].n ? pl[1].w[k].val : 0, (unsigned long long)(k < pl[1].n ? pl[1].w[k].t : 0));
    }
    return !ok;
}
