/* hal.h on pulseman, the VDP, PSG, YM2612 and pads are the runtime's, the Z80 is src/z80.c, the
 * sample player ported to C, whose YM2612 writes go to the runtime's chip at their time (with
 * --slowdown off src/z80_native.c, the same player run from access to access).
 *
 * The 68k's own sound driver writes the YM2612 directly (holding the Z80's bus). Time, the
 * runtime's position in the frame (mdrt_now), plus a little for each of the game's accesses to the
 * Z80's bus (the game's code moves no clock of its own), when the game waits on the Z80 (its busy
 * flag at $1FFD, before it writes the chip) the player runs on meanwhile, as beside a real 68k.
 * The runtime's sound tick runs the player through the rest of the frame. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "hal.h"
#include "native.h"
#include "recomp.h"
#include "z80.h"

mdrt *native_m;
static uint16_t sr = 0x2700;            /* the 68k's status register, its interrupt mask */
static uint64_t frame_base;             /* the player's master clock at this frame's start */
static int at_main;                     /* in MainLoop's wait */
static long handshakes;                 /* (this session's, not in a state) */


static mdrt_vdp *vdp(void) { return mdrt_get_vdp(native_m); }
static uint32_t now(void) { return mdrt_now(native_m); }   /* (the 68k's clock, the routines' cycles move it, cpu_charge) */

static void run_to(uint64_t t)
{
    while (t > zp.now) {
        uint64_t step = t - zp.now > 1u << 30 ? 1u << 30 : t - zp.now;
        z80_player_run((uint32_t)step);
    }
}

/* the player catches up with the game, after the access's time */
static void z80_now(void)
{
    run_to(frame_base + now());
}

/* the player's YM2612 writes, to the runtime's chip at their time in the frame */
static void player_ym(int port, uint8_t value)
{
    mdrt_ym_write(native_m, zp.zc > frame_base ? (uint32_t)(zp.zc - frame_base) : 0, port, value);
}

/* the runtime's sound tick, the player through the frame */
static void sound_tick(void *user, uint32_t until)
{
    (void)user;
    run_to(frame_base + until);
}

/* The H-interrupt, the handler runs at its line's start (the runtime's call), its time, and the
 * exception's, are taken from the 68k's work, cpu_charge_hint adds them to what the charge under
 * way moves the clock (the charges inside the handler are its count's, not the clock's). */
static int hint_running;
static uint32_t hint_clock;              /* inside the handler, master clocks since the interrupt, for its VDP writes' place in the line */
static void hint_step(uint32_t cycles) { if (hint_running) { hint_clock += cycles * 7 * 65 / 64; mdrt_hint_clock(native_m, hint_clock); } }      /* inside the handler (with the bus refresh, 2 cycles a 128) */
static int charging;                    /* inside cpu_charge, the 68k at work */
static uint32_t hint_debt;              /* master clocks the H-interrupts took from the work under way */
static uint32_t hint_masked;            /* the time of one taken as the mask dropped, charged after it */
static int hint_late;                   /* inside cpu_set_sr, the 68k takes a held H-interrupt as its mask drops */
static uint32_t hint_count;             /* the H-interrupts so far (the marks) */
static void run_to(uint64_t t);
static uint32_t bank_charged;           /* the Z80's bank accesses charged to the 68k so far (the marks) */
static uint64_t next_sync;              /* the next periodic sync of the Z80 (BlastEm's, a line after the last) */
/* The bus refresh, the 68k loses 2 cycles every 128 of its own, and BlastEm adds them only when
 * it syncs (genesis.c refresh_advance, gen_update_refresh), at the periodic sync a line after the
 * last, at a VDP access, a write to the SR or an rte (sync_components, m68k_core_x86.c do_sync)
 * and before an interrupt, at an I/O access the delays before it (the refresh during the access
 * itself free, gen_update_refresh_free_access). A DMA starts the count again. The count runs on
 * the instructions' time (cpu_charge_insn, a fitted cost less its refresh, cpu_charge_fit), on
 * the Z80's bank accesses and on the delays themselves. */
static uint32_t rf_counter;             /* master clocks into the refresh's period (refresh_counter) */
static uint32_t rf_elapsed;             /* the counted master clocks since the last sync */
static int rf_insn;                     /* inside cpu_charge_insn, the time counted */
static uint32_t refresh_advance(uint32_t elapsed)
{
    uint32_t delay = 0;
    rf_counter += elapsed;
    while (rf_counter >= 128 * 7) { rf_counter -= 128 * 7; rf_counter += 2 * 7; delay += 2 * 7; }
    return delay;
}
static uint32_t refresh_take(void)       /* the delays owed at a sync, in master clocks */
{
    uint32_t d = refresh_advance(rf_elapsed);
    rf_elapsed = 0;
    return d;
}
static void cpu_charge_now(uint32_t cycles);
static void charge_uncounted(uint32_t cycles)
{
    int s = rf_insn;
    rf_insn = 0;
    cpu_charge_now(cycles);
    rf_insn = s;
}
/* at a VDP access (sync, the sync after it too) or an I/O access, the instruction's time charged
 * the delays before the access's 4 cycles, those counted without one */
static void refresh_access(int sync)
{
    if (hint_running) return;                             /* (the handler's time is its own, hint_step) */
    uint32_t d;
    if (rf_elapsed >= 4 * 7) {
        d = refresh_advance(rf_elapsed - 4 * 7);
        rf_counter = (rf_counter + 4 * 7) % (128 * 7);
    } else if (sync) d = refresh_advance(rf_elapsed);
    else { d = 0; rf_counter = (rf_counter + rf_elapsed) % (128 * 7); }
    rf_elapsed = 0;
    if (d) charge_uncounted(d / 7);
}
static void hint(void *user)
{
    (void)user;
    hint_count++;
    hint_debt += refresh_take();                          /* (BlastEm syncs before the interrupt, the refresh owed) */
    next_sync = frame_base + mdrt_now(native_m) + 3420;
    if (native_slowdown) {                                /* (BlastEm syncs the Z80 at the interrupt, its bank accesses so far hold the 68k there) */
        run_to(frame_base + mdrt_now(native_m));
        hint_debt += z80_player_bank_accesses * 8 * 7, bank_charged += z80_player_bank_accesses;
        z80_player_bank_accesses = 0;
        next_sync = frame_base + mdrt_now(native_m) + 3420;
    }
    hint_running = 1;
    /* the exception (as cpu_charge_hint's note), then the wait for the instruction under way to end
     * and int_ack's 6800 cycle beyond its 10, in BlastEm on average 145 master clocks while the
     * 68k waits in the main loop ($000460, jsr $002866), 102 while it works (stage 9's 2,268
     * line-200 H-interrupts, their VDP writes and acknowledgements) */
    hint_clock = 44 * 7 + 10 + (charging || hint_late ? 102 : 145);
    mdrt_hint_clock(native_m, hint_clock);
    if (native_recomp) reg_a6 = A(6);                     /* (the handler's table, the cartridge's code keeps it in a6) */
    HintHandler();
    if (native_recomp) A(6) = reg_a6;
    hint_running = 0;
}

/* the handler's instruction times and the exception's as BlastEm counts them (m68k_core_x86.c
 * 44 cycles, genesis.c int_ack adds 5 + (the 68k's cycle count mod 10) master clocks, 9.5 the
 * mean), all with the bus refresh, 2 cycles a 128, 323 master clocks for the exception. Taken
 * while the 68k works (one held by the mask, as the mask drops, after it), while it waits for the
 * vertical blank it costs nothing. */
void cpu_charge_hint(uint32_t cycles)
{
    uint32_t mclk = (cycles * 7 + 318) * 65 / 64;
    if (hint_late) hint_masked = mclk;
    else if (charging) hint_debt += mclk;
}

/* ALIENSOLDIER_Z80TRACE=PATH:FIRST:LAST logs the Z80 player's instructions of those frames as the
 * oracle's z80trace does (frame, master clocks into the frame on the oracle's grid, 788 on from
 * the vertical interrupt, pc) */
static FILE *z80t;
static long z80t_first, z80t_last;
static void z80_trace(uint64_t t, uint16_t pc)
{
    long f = native_frames();
    if (f < z80t_first || f > z80t_last || t < frame_base) return;
    uint32_t rec[3] = { (uint32_t)f, (uint32_t)(t - frame_base + 788), pc };
    fwrite(rec, 4, 3, z80t);
}

/* ALIENSOLDIER_BUSTRACE=PATH:FIRST:LAST, the 68k's accesses to the Z80's bus and the YM2612,
 * three uint32 each (frame, master clocks on the oracle's grid, the oracle's capture code, $80
 * a read, $40 a write, with the address), for a comparison with the oracle's VBlank records */
static FILE *bust;
static long bust_first, bust_last;
static void bus_log(uint32_t code)
{
    if (!bust) return;
    long f = native_frames();
    if (f < bust_first || f > bust_last) return;
    uint32_t rec[3] = { (uint32_t)f, (uint32_t)(now() + 788), code };
    fwrite(rec, 4, 3, bust);
}

void native_hal_start(mdrt *m)
{
    const char *bt = getenv("ALIENSOLDIER_BUSTRACE");
    if (bt) {
        char path[512];
        if (sscanf(bt, "%511[^:]:%ld:%ld", path, &bust_first, &bust_last) == 3) bust = fopen(path, "wb");
    }
    const char *zt = getenv("ALIENSOLDIER_Z80TRACE");
    if (zt) {
        char path[512];
        if (sscanf(zt, "%511[^:]:%ld:%ld", path, &z80t_first, &z80t_last) == 3 && (z80t = fopen(path, "wb"))) z80_player_trace = z80_trace;
    }
    native_m = m;
    mdrt_set_hint(m, hint, NULL);
    mdrt_set_sound_tick(m, sound_tick, NULL);
    sr = 0x2700;
    mdrt_set_hint_masked(m, 1);
    at_main = 0;
    frame_base = 0;
    z80_player_native = !native_slowdown;                 /* (--slowdown off, the sample player without its instructions, z80_native.c) */
    z80_player_power_on();
    z80_player_ym = player_ym;
}

long native_frames(void) { return (long)mdrt_frame_count(native_m); }   /* (the console's, on through the host's reset, a state sets it) */
long native_handshakes(void) { return handshakes; }

static int vblank_pending;              /* the frame ended while level 6 was masked */
static int vblank_depth;                /* vertical blanks being served (one inside another, a lag frame) */
static uint64_t ym_busy_until;          /* the YM2612 busy to this master clock (ym_write8) */
static uint32_t mclk_carry;             /* master clocks charged below a cycle, kept for the next (cpu_charge_mclk) */
static uint32_t fifo[4];                /* the VDP's FIFO, when each entry is read out, master clocks into the frame (cpu_vdp_wait) */
static uint8_t fifo_idx;                /* the oldest entry */
static uint16_t ctrl_first;             /* the first word of a VDP command written in two, else 0 */

/* a state's, the status register, the frame count (the console's own state has it too, the one
 * a load goes by), the clock, the clock model's (the chip's busy time, the next refresh, the
 * master clocks below a cycle, the FIFO, a half-written command, a vertical blank deferred,
 * MainLoop's place in its idle pass, its time and its idle flag, an H-interrupt's time owed or
 * held by the mask, the Z80's next periodic sync) */
static int main_idx = -1;               /* MainLoop's idle pass, where it goes on after the handler's rte (main_entry) */
static uint64_t main_back;              /* and when */
static int main_idle;                   /* MainLoop waits, no vertical blank served since (one masked or off) */
#define HAL_STATE (2 + 8 + 8 + 4 + 8 + 8 + 4 + 16 + 2 + 1 + 1 + 1 + 8 + 1 + 4 + 4)
size_t native_hal_save(uint8_t *out)
{
    if (out) {
        int64_t f = native_frames();
        uint8_t pending = (uint8_t)vblank_pending;
        memcpy(out, &sr, 2);
        memcpy(out + 2, &f, 8);
        memcpy(out + 10, &frame_base, 8);
        uint32_t ns = next_sync > frame_base ? (uint32_t)(next_sync - frame_base) : 0;
        memcpy(out + 18, &ns, 4);                         /* (the Z80's next periodic sync, from the frame's start) */
        memcpy(out + 22, &ym_busy_until, 8);
        memcpy(out + 30, &rf_counter, 4);
        memcpy(out + 34, &rf_elapsed, 4);
        memcpy(out + 38, &mclk_carry, 4);
        memcpy(out + 42, fifo, 16);
        memcpy(out + 58, &ctrl_first, 2);
        memcpy(out + 60, &pending, 1);
        memcpy(out + 61, &fifo_idx, 1);
        int8_t idx = (int8_t)main_idx;
        memcpy(out + 62, &idx, 1);
        memcpy(out + 63, &main_back, 8);
        uint8_t idle = (uint8_t)main_idle;
        memcpy(out + 71, &idle, 1);
        memcpy(out + 72, &hint_debt, 4);
        memcpy(out + 76, &hint_masked, 4);
    }
    return HAL_STATE;
}
int native_hal_load(const uint8_t *in, size_t size)
{
    if (size != HAL_STATE) return -1;
    uint8_t pending;
    memcpy(&sr, in, 2);
    memcpy(&frame_base, in + 10, 8);
    uint32_t ns;
    memcpy(&ns, in + 18, 4);
    next_sync = frame_base + ns;
    memcpy(&ym_busy_until, in + 22, 8);
    memcpy(&rf_counter, in + 30, 4);
    memcpy(&rf_elapsed, in + 34, 4);
    memcpy(&mclk_carry, in + 38, 4);
    memcpy(fifo, in + 42, 16);
    memcpy(&ctrl_first, in + 58, 2);
    memcpy(&pending, in + 60, 1);
    memcpy(&fifo_idx, in + 61, 1);
    int8_t idx;
    memcpy(&idx, in + 62, 1);
    main_idx = idx;
    memcpy(&main_back, in + 63, 8);
    uint8_t idle;
    memcpy(&idle, in + 71, 1);
    main_idle = idle;
    memcpy(&hint_debt, in + 72, 4);
    memcpy(&hint_masked, in + 76, 4);
    mdrt_set_hint_masked(native_m, (sr & 0x700) >= 0x400);
    fifo_idx &= 3;
    vblank_pending = pending;
    vblank_depth = 0;
    native_cycles_reset();                                /* (the load goes on from MainLoop, the routines' stack is empty there, a job waiting is entered again, jobs.c) */
    return 0;
}
/* The Z80's accesses to the 68k's bus hold the 68k 8 cycles each (BlastEm, genesis.c z80_read_bank),
 * with --slowdown on they are charged as BlastEm charges them, when it runs its Z80 up to the 68k,
 * at the 68k's accesses to the Z80's side (the RAM, the YM2612, the bus request), at the VDP's
 * ports, at interrupts, and a line (3,420 master clocks, its max_cycles) after the last of those
 * otherwise (cpu_charge). Charged there, they fall inside a bus request when one was just made, and
 * the Z80 waits them out with the 68k. */
static void z80_bill(void)
{
    uint32_t n = z80_player_bank_accesses;
    if (!n || !native_slowdown) return;
    z80_player_bank_accesses = 0;
    bank_charged += n;
    rf_elapsed += n * 8 * 7;                              /* (the refresh counts the wait) */
    int s = rf_insn;
    rf_insn = 0;
    cpu_charge(n * 8);
    rf_insn = s;
}
static void z80_sync(void) { refresh_access(0); z80_now(); z80_bill(); }
static void vdp_sync(void)
{
    refresh_access(1);
    if (native_slowdown) { z80_now(); z80_bill(); }
    next_sync = frame_base + mdrt_now(native_m) + 3420;
}

/* The status' vertical blank bit follows the beam, set at line 224's start, cleared at line 261's
 * (the oracle's core, system.c), the frame here starting at the interrupt 788 master clocks into
 * line 224 (770 in H32), its first 37 lines less that, and its last 788 (the runtime
 * sets its own flag at the frame's handshake and clears it after the handler, which is not the
 * blank's span once a handler is served late or inside another). A poll outside the blank costs
 * the polling instructions, so a handler waiting on it reaches the frame's end. */
static int in_blank(uint32_t t)
{
    uint32_t vint = (mdrt_vdp_reg(vdp(), 12) & 1) ? 788 : 770;
    return (t + vint) % (262 * 3420) < 37 * 3420;
}
uint16_t vdp_status(void)
{
    vdp_sync();
    uint16_t st = mdrt_vdp_status(vdp());
    if (in_blank(mdrt_now(native_m)) || !(mdrt_vdp_reg(vdp(), 1) & 0x40)) st |= 8;
    else {
        st &= (uint16_t)~8;
        if (!native_recomp) cpu_charge(30);               /* move.w (xxx).l,d0 16, btst 10, bne.s taken 10 */
    }
    return st;
}
uint16_t vdp_read(void) { vdp_sync(); return mdrt_vdp_read16(vdp()); }
/* A DMA from the 68k's bus holds the 68k, a command long with CD5 set, while register 1 enables
 * DMA and register 23 names the bus, costs by the length in registers 19 and 20, charged when the
 * command is written (one written as two words completes on the second). In H40 outside the
 * display the time is BlastEm's, slot by slot (dma_slots), otherwise line by line (dma_command). */

/* the length registers as they stand before the command (the transfer counts them down) */
static uint32_t dma_words(void) { return mdrt_vdp_reg(vdp(), 19) | (uint32_t)mdrt_vdp_reg(vdp(), 20) << 8; }

/* BlastEm's slots on a line outside the display in H40 (vdp.c, vdp_inactive), 0 to 182 and 229
 * to 255, 16 master clocks each but the horizontal sync's 230 to 246, slot 0 is the vertical
 * interrupt's, the frame's start. The refresh slots (is_refresh) take no access. */
static const uint8_t hsync_mclk[17] = { 19, 20, 20, 20, 18, 20, 20, 20, 18, 20, 20, 20, 18, 20, 20, 20, 19 };
static uint8_t slot_of(unsigned i) { return (uint8_t)(i < 183 ? i : i + 46); }
static uint32_t slot_mclk(unsigned i) { unsigned s = slot_of(i); return s >= 230 && s < 247 ? hsync_mclk[s - 230] : 16; }
static int slot_refresh(uint8_t s) { return s == 250 || s == 26 || s == 59 || s == 90 || s == 122 || s == 154; }

/* A DMA from the 68k's bus outside the display in H40, slot by slot as BlastEm runs it, the VDP
 * stands at its first slot boundary from the write, starts reading 48 master clocks on (the 4
 * slots' delay, vdp_control_port_write), then reads a word a slot into the 4-entry FIFO but on a
 * refresh slot and the one after (run_dma_src), an entry is written 48 master clocks after its
 * read, in an access slot, a word to CRAM or VSRAM in one, to VRAM a byte a slot (external_slot).
 * The 68k is held to the slot boundary where vdp_run_dma_done stops, it runs the VDP in steps of
 * the length left times 16 (32 to VRAM) and looks at the DMA after each. Returns the end, or 0
 * when the transfer reaches the display (line 0 starts at slot 165 of the frame's 38th line). */
static uint32_t dma_slots(uint32_t t, uint32_t words, int vram, int on)
{
    uint32_t c = t - t % 3420, ready[4] = { 0 };
    unsigned i = 0, head = 0, count = 0, half = 0;
    while (c < t) c += slot_mclk(i), i = (i + 1) % 210;
    for (uint32_t start = c + 48; c < start; ) c += slot_mclk(i), i = (i + 1) % 210;
    while (words) {
        uint32_t target = c + words * (vram ? 32 : 16);
        while (c < target) {
            uint8_t s = slot_of(i);
            if (!slot_refresh(s)) {
                if (count && ready[head] <= c) {
                    if (vram && !half) half = 1;
                    else { half = 0; head = (head + 1) & 3; count--; }
                }
                if (words && !slot_refresh(slot_of((i + 209) % 210)) && count < 4) {
                    ready[(head + count) & 3] = c + 48; count++;
                    words--;
                }
            }
            c += slot_mclk(i); i = (i + 1) % 210;
        }
        if (on && c > 37 * 3420 + 165 * 16) return 0;
    }
    return c;
}

static void dma_command(uint32_t cmd, uint32_t words)
{
    if (!(cmd & 0x80) || !(mdrt_vdp_reg(vdp(), 1) & 0x10) || (mdrt_vdp_reg(vdp(), 23) & 0x80)) return;
    if (!words) words = 0x10000;
    unsigned cd = (cmd >> 30 & 3) | (cmd >> 2 & 0x3C);
    /* Otherwise (H32, or into the display) as the earlier oracle's core timed it
     * (ref/gpgx/core/vdp_ctrl.c, vdp_dma_update), the transfer goes
     * on line by line at the line's rate, and the 68k is held to its end. Words a line, H40 (H32)
     * to VRAM 102 (83) in the blank or with the display off, 9 (8) while the display runs, to CRAM
     * or VSRAM 198 (161) and 18 (16). The blank, lines 224-260, the frame starts 788 (770) master
     * clocks into line 224, at the vertical interrupt. */
    int h40 = mdrt_vdp_reg(vdp(), 12) & 1, on = mdrt_vdp_reg(vdp(), 1) & 0x40, vram = (cd & 7) == 1;
    uint32_t vint = h40 ? 788 : 770;
    uint32_t t0 = mdrt_now(native_m), t = t0;
    uint32_t end = h40 ? dma_slots(t0, words, vram, on) : 0;
    if (end) {
        /* the 68k waits whole cycles of its own (vdp_port_write rounds the stall up) */
        z80_now();
        z80_player_dma(frame_base + end, 0);
        uint32_t stall = (end - t0 + 6) / 7;
        /* and after a DMA the refresh counts from zero (vdp_port_write, did_dma) */
        rf_counter = 0;
        rf_elapsed = 0;
        cpu_charge(stall);
        return;
    }
    while (words) {
        uint32_t line = (t + vint) / 3420, start = line * 3420 - vint;
        int blank = !on || line % 262 < 37;
        uint32_t rate = blank ? (vram ? (h40 ? 102 : 83) : (h40 ? 198 : 161)) : (vram ? (h40 ? 9 : 8) : (h40 ? 18 : 16));
        uint32_t can = (start + 3420 - t) * rate / 3420;
        if (can >= words) { t += words * 3420 / rate; words = 0; }
        else { words -= can; t = start + 3420; }
    }
    /* the Z80, an access to the 68k's bus waits for the DMA's end (memz80.c, dma_endCycles, the
     * player runs to the DMA's start first) */
    z80_now();
    z80_player_dma(frame_base + t, 0);
    rf_counter = 0;
    rf_elapsed = 0;
    cpu_charge((t - t0) / 7);
}

void vdp_ctrl(uint32_t v)
{
    hint_step(28);
    vdp_sync();
    uint32_t words = dma_words();
    ctrl_first = 0;
    mdrt_vdp_ctrl32(vdp(), v);
    if ((v >> 30) != 2) dma_command(v, words);
}
void vdp_ctrl16(uint16_t v)
{
    hint_step(20);
    vdp_sync();
    uint32_t words = dma_words();
    mdrt_vdp_ctrl16(vdp(), v);
    if (ctrl_first) { dma_command((uint32_t)ctrl_first << 16 | v, words); ctrl_first = 0; }
    else if ((v >> 14) != 2) ctrl_first = v;
}
void vdp_data(uint16_t v) { hint_step(20); vdp_sync(); mdrt_vdp_data16(vdp(), v); }
void vdp_data32(uint32_t v) { hint_step(28); vdp_sync(); mdrt_vdp_data32(vdp(), v); }

void psg_write(uint8_t v) { vdp_sync(); mdrt_psg_port(native_m, now(), v); }
/* The YM2612 is busy for 32 of its cycles (42 master clocks each) after a data write, from the
 * write rounded up to its cycle (the oracle's sound.c). The driver polls the flag before each
 * write (tst.b (a0), bmi.s), a poll while busy takes the 68k to the flag's clearing. */
#define YM_CYCLE 42
uint8_t ym_read8(uint16_t off)
{
    (void)off;
    z80_sync();                                           /* (the Z80's DAC writes keep the chip busy too, one flag for both) */
    bus_log(0x80A04000u | off);
    uint64_t t = frame_base + mdrt_now(native_m);
    if (zp.ym_free > ym_busy_until) ym_busy_until = zp.ym_free;
    if (native_recomp) return t < ym_busy_until ? 0x80 : 0;     /* (the cartridge's own loop polls) */
    /* the poll loop's passes while busy, tst.b (a0) 8 with the Z80 bus's 1, bmi.s taken 10 (19
     * cycles, the oracle's SoundYm1/2 calls take 211 cycles, 231 with one pass, 265 with three) */
    if (t < ym_busy_until) cpu_charge((uint32_t)((ym_busy_until - t + 19 * 7 - 1) / (19 * 7)) * 19);
    return 0;
}
void ym_write8(uint16_t off, uint8_t v)
{
    z80_sync();
    bus_log(0x40A04000u | off);
    mdrt_ym_write(native_m, now(), off & 3, v);
    if (off & 1) {
        uint64_t at = (uint64_t)mdrt_now(native_m) + 788;   /* (the oracle's grid, from its frame's start, 788 before the vertical interrupt) */
        ym_busy_until = frame_base + (at + YM_CYCLE - 1) / YM_CYCLE * YM_CYCLE + 32 * YM_CYCLE - 788;
        z80_player_ym_busy(frame_base + now());           /* (the player polls the busy flag) */
    }
}

uint8_t z80_ram_read8(uint16_t off) { z80_sync(); bus_log(0x80A00000u | (off & 0x1FFF)); return z80_mem[off & 0x1FFF]; }
void z80_ram_write8(uint16_t off, uint8_t v) { z80_sync(); bus_log(0x40A00000u | (off & 0x1FFF)); z80_mem[off & 0x1FFF] = v; }
void z80_ram_write32(uint16_t off, uint32_t v)
{
    z80_sync();
    for (int i = 0; i < 4; i++) z80_mem[(off + i) & 0x1FFF] = (uint8_t)(v >> (24 - 8 * i));
}
void z80_busreq(uint16_t v) { refresh_access(0); z80_now(); bus_log(0x40A11100u); z80_player_busreq(v); z80_bill(); }
uint8_t z80_busack(void) { z80_sync(); bus_log(0x80A11100u); return zp.bus_taken ? 0 : 1; }    /* granted at once */
/* granted at once, for the cartridge's code (--slowdown exact) the bit as read before the write,
 * as BlastEm acknowledges a request at the Z80's next M-cycle (z80_assert_busreq), so a loop on it
 * goes round once more as the bus changes hands */
uint8_t z80_busreq_bset(void)
{
    uint8_t was = native_recomp && !zp.bus_taken;
    refresh_access(0); z80_now(); bus_log(0x80A11100u); bus_log(0x40A11100u); z80_player_busreq(0x100); z80_bill();
    return was;
}
uint8_t z80_busreq_bclr(void)
{
    uint8_t was = native_recomp ? !zp.bus_taken : 1;
    refresh_access(0); z80_now(); bus_log(0x80A11100u); bus_log(0x40A11100u); z80_player_busreq(0); z80_bill();
    return was;
}
void z80_reset(uint16_t v)
{
    refresh_access(0);
    z80_now();
    if (!(v & 0x100)) mdrt_ym_reset(native_m, now());
    z80_player_reset(v);
}

uint8_t io_read8(uint32_t addr) { refresh_access(0); return mdrt_pad_read(mdrt_get_pads(native_m), addr | 1); }
void io_write8(uint32_t addr, uint8_t v) { refresh_access(0); mdrt_pad_write(mdrt_get_pads(native_m), addr | 1, v); }
static uint16_t io16(uint32_t addr) { uint8_t b = io_read8(addr); return (uint16_t)(b << 8 | b); }
uint16_t io_read16(uint32_t addr) { return io16(addr); }
uint32_t io_read32(uint32_t addr) { return (uint32_t)io16(addr) << 16 | io16(addr + 2); }
void tmss_write(uint32_t v) { (void)v; }                                 /* (no TMSS, the VDP is unlocked) */

/* Words written to the VDP's data port while the display runs, as the oracle's core times them
 * (ref/gpgx/core/vdp_ctrl.c, vdp_68k_data_w_m5), the VDP reads its 4-entry FIFO out at fixed
 * access slots of each line (18 a line in H40, 16 in H32), a word to VRAM takes two slots, so the
 * 68k is held once the FIFO is full until its oldest entry is out. In the vertical blank (the
 * status' bit 3, line 224 to the frame's end) and with the display off the writes are free. The
 * frame here starts at the vertical interrupt, 788 master clocks into line 224 (770 in H32). */
static const uint16_t fifo_h32[] = {
    230, 510, 810, 970, 1130, 1450, 1610, 1770, 2090, 2250, 2410, 2730, 2890, 3050, 3350, 3370,
    3420 + 230, 3420 + 510, 3420 + 810, 3420 + 970, 3420 + 1130, 3420 + 1450, 3420 + 1610, 3420 + 1770,
    3420 + 2090, 3420 + 2250, 3420 + 2410, 3420 + 2730 };
static const uint16_t fifo_h40[] = {
    352, 820, 948, 1076, 1332, 1460, 1588, 1844, 1972, 2100, 2356, 2484, 2612, 2868, 2996, 3124, 3364, 3380,
    3420 + 352, 3420 + 820, 3420 + 948, 3420 + 1076, 3420 + 1332, 3420 + 1460, 3420 + 1588, 3420 + 1844,
    3420 + 1972, 3420 + 2100, 3420 + 2356, 3420 + 2484 };
void cpu_vdp_wait(uint32_t words)
{
    if (!(mdrt_vdp_reg(vdp(), 1) & 0x40)) return;
    int h40 = mdrt_vdp_reg(vdp(), 12) & 1;
    const uint16_t *timing = h40 ? fifo_h40 : fifo_h32;
    uint32_t vint = h40 ? 788 : 770;
    while (words--) {
        uint32_t now = mdrt_now(native_m);
        if ((now + vint) % (262 * 3420) < 37 * 3420) continue;   /* (the vertical blank, lines 224-260) */
        uint32_t cycles = now;
        uint32_t last = fifo[(fifo_idx + 3) & 3];
        if (cycles < last) {
            if (cycles < fifo[fifo_idx]) {                /* full, the 68k waits for the oldest */
                uint64_t base = frame_base;
                cpu_charge((((fifo[fifo_idx] + 6) / 7) * 7 - cycles) / 7);
                if (frame_base != base) { words++; continue; }   /* (the wait ran into the next frame, whose start emptied the FIFO, the word again from there) */
            }
            cycles = last;
        }
        uint32_t line = (cycles + vint) / 3420 * 3420 - vint;
        unsigned slot = 0;
        while (cycles - line >= timing[slot]) slot++;
        fifo[fifo_idx] = line + timing[slot + 1];         /* (a VRAM word, two slots, fifo_byte_access) */
        fifo_idx = (fifo_idx + 1) & 3;
    }
}

static void vblank_interrupt(void);
static int idle_wait;                    /* the 68k waits for the frame's end (hal_wait_vblank) */

uint16_t cpu_get_sr(void) { return sr; }
static void vblank_serve(void);
/* the mask, a held vertical blank interrupt (level 6) served as it drops below 6, then a held
 * H-interrupt (level 4, the runtime holds it, mdrt_set_hint_masked) taken as it drops below 4 */
static void full_sync(void);
void cpu_set_sr(uint16_t v)
{
    full_sync();                                          /* (BlastEm syncs at a write to the SR, and at an rte) */
    sr = v;
    if (vblank_pending && (sr & 0x700) < 0x600) {
        vblank_pending = 0;
        if (native_recomp) rc_irq = 2;                    /* (BlastEm, taken as the next instruction starts) */
        else { vblank_depth++; vblank_serve(); vblank_depth--; }
    }
    if ((sr & 0x700) >= 0x400) { mdrt_set_hint_masked(native_m, 1); return; }
    hint_late = 1;
    mdrt_set_hint_masked(native_m, 0);
    hint_late = 0;
    if (hint_masked) { uint32_t m = hint_masked; hint_masked = 0; cpu_charge_mclk(m); }
}

/* a busy loop, the time it takes (dbf, ~10 cycles a turn) */
/* --slowdown off (the default), the logic's time stops at the frame's end, so the vertical blank
 * always finds the frame's logic done and no frame lags, the game's own waits (cpu_spin) keep
 * their time. --slowdown on, the cartridge's lag frames, as the clock model has them. */
int native_slowdown;
static int spinning;
void cpu_spin(uint32_t loops) { hint_step(loops * 10); spinning++; cpu_charge(loops * 10); spinning--; }
void cpu_nops(uint32_t n) { hint_step(n * 4); cpu_charge_insn(n * 4); }

/* a routine's 68k cycles (native/cycles.c). When they reach the frame's end the vertical blank
 * interrupt comes now, inside whatever runs (the frame's logic, it goes on after, a lag frame,
 * a background job, the frame is served from inside it), the cycles left over into the next
 * frame, while level 6 is masked it waits for the mask to drop. */
/* ALIENSOLDIER_MARKS=FILE, each mark as text, the logic pass ($A280 + 1), the frame and the
 * master clock in it (tools/oracle/logictime.py's points on the cartridge), the Z80's bank
 * accesses charged so far and the H-interrupts so far */
void cpu_mark(uint32_t pc)
{
    static FILE *f;
    static int checked;
    if (!checked) { const char *p = getenv("ALIENSOLDIER_MARKS"); if (p) f = fopen(p, "w"); checked = 1; }
    if (f) fprintf(f, "%u %ld %X %u %u %u\n", rd16(v_vblankCount) + 1u, native_frames(), (unsigned)pc, (unsigned)mdrt_now(native_m), bank_charged, hint_count);
}

/* time counted from the instructions' times, the bus refresh's count runs on it, its delays come
 * at the syncs (rf_counter) */
void cpu_charge_insn(uint32_t cycles)
{
    int s = rf_insn;
    rf_insn = 1;
    cpu_charge(cycles);
    rf_insn = s;
}

/* a cost fitted on BlastEm's times, its refresh in it, the instructions' share (128 of 130) */
void cpu_charge_fit(uint32_t cycles)
{
    cpu_charge_insn(cycles - cycles / 65);
}

void cpu_charge_mclk(uint32_t mclk)
{
    mclk += mclk_carry;
    mclk_carry = mclk % 7;
    cpu_charge(mclk / 7);
}

static uint32_t overrun;                /* the cycles the logic ran past the frame (the trace) */
uint32_t cpu_charge_owner;              /* the routine (its 68k address) whose cost is being charged, the trace's */
static uint64_t charged;                /* the cycles charged since the last vertical blank (the trace) */
static void cpu_charge_now(uint32_t cycles);
static void periodic_sync(void)
{
    uint32_t d = refresh_take();
    if (d) charge_uncounted(d / 7);
    if (native_slowdown) {
        z80_now();
        uint32_t n = z80_player_bank_accesses;
        z80_player_bank_accesses = 0;
        bank_charged += n;
        rf_elapsed += n * 8 * 7;
        if (n) charge_uncounted(n * 8);
    }
    next_sync = frame_base + mdrt_now(native_m) + 3420;
}
/* BlastEm's sync_components outside the periodic one (a write to the SR, an rte) */
static void full_sync(void)
{
    if (hint_running) return;
    uint32_t d = refresh_take();
    if (d) charge_uncounted(d / 7);
    if (native_slowdown) { z80_now(); z80_bill(); }
    next_sync = frame_base + mdrt_now(native_m) + 3420;
}
void cpu_charge(uint32_t cycles)
{
    if (!hint_running && cycles) {                        /* (the periodic syncs inside the charge) */
        uint64_t t = frame_base + mdrt_now(native_m);
        if (t >= next_sync) { periodic_sync(); t = frame_base + mdrt_now(native_m); }
        while (cycles && t + (uint64_t)cycles * 7 > next_sync) {
            uint32_t c1 = (uint32_t)((next_sync - t + 6) / 7);
            if (c1 > cycles) c1 = cycles;
            cpu_charge_now(c1);
            cycles -= c1;
            periodic_sync();
            t = frame_base + mdrt_now(native_m);
        }
    }
    cpu_charge_now(cycles);
}
static void cpu_charge_now(uint32_t cycles)
{
    static int trace = -1;
    if (hint_running) return;                             /* (the H-interrupt handler's, cpu_charge_hint) */
    if (rf_insn) rf_elapsed += cycles * 7;
    if (trace < 0) trace = getenv("ALIENSOLDIER_TRACE_CHARGES") != NULL;
    if (trace) fprintf(stderr, "charge %u @%06X t=%u\n", cycles, cpu_charge_owner, (unsigned)mdrt_now(native_m));
    for (;;) {
        charged += cycles;
        while (cycles) {
            uint32_t left = (mdrt_frame_mclks(native_m) - mdrt_now(native_m)) / 7;
            if (!native_slowdown && !spinning && rd16(v_mode) == 0x10 && cycles >= left) {   /* (no lag in play, StageMode, the frame's last clocks, the intro, the screens and the loads keep the cartridge's) */
                cycles = left ? left - 1 : 0;
                if (!cycles) break;
            }
            charging++;
            int end = mdrt_charge(native_m, cycles);
            charging--;
            if (!end) break;
            cycles = cycles > left ? cycles - left : 0;
            if (vblank_depth >= 4) return;
            overrun = cycles;
            vblank_interrupt();                           /* (masked, the frame passes, the interrupt waits) */
        }
        if (!native_slowdown) z80_player_bank_accesses = 0;   /* (--slowdown on, charged at the syncs, z80_bill) */
        cycles = hint_debt / 7;                           /* the H-interrupts' time on top (any they meet in turn after) */
        if (!cycles) return;
        hint_debt %= 7;
    }
}

/* the frame's end, the picture shown, the runtime's handshake, then this frame's vertical blank
 * interrupt (its short path when the last one's logic is still running, v_frameReady) */
static void vblank_interrupt(void)
{
    uint32_t len = mdrt_frame_mclks(native_m);
    int from_wait = idle_wait;                            /* (MainLoop's or a job's wait, not the logic overrunning) */
    if (mdrt_wait_vblank(native_m)) native_quit();
    handshakes++;
    run_to(frame_base + len);                             /* (if the runtime's tick has not) */
    uint32_t carry = idle_wait ? 0 : z80_player_bank_accesses;   /* (those in work the frame's end interrupts hold that work, after the handler) */
    z80_player_bank_accesses = 0;                         /* (those while the 68k idles only slow its wait) */
    idle_wait = 0;
    frame_base += len;
    next_sync = frame_base + 3420;                        /* (BlastEm syncs at the interrupt, the next a line on) */
    memset(fifo, 0, sizeof fifo);
    z80_player_frame();
    native_frame_done(native_frames());
    if (!from_wait) mdrt_present_held(native_m);         /* (run-ahead, a frame the logic overran is shown as it is) */
    native_load_now();                                    /* (--load-state, at the first frame) */
    static int trace = -1;
    if (trace < 0) trace = getenv("ALIENSOLDIER_TRACE") != NULL;
    if (trace > 1 || (trace && getenv("ALIENSOLDIER_TRACE_CYCLES"))) { trace = 2; fprintf(stderr, "frame %ld: %llu cycles charged\n", native_frames(), (unsigned long long)charged); }
    charged = 0;
    vblank_depth++;
    if (!(mdrt_vdp_reg(vdp(), 1) & 0x20)) {}
    else if ((sr & 0x700) >= 0x600) vblank_pending = 1;  /* (level 6 masked, served when the mask drops, cpu_set_sr) */
    else if (native_recomp) rc_irq = 1;                   /* (taken between instructions, recomp.c) */
    else vblank_serve();
    z80_player_bank_accesses += carry;
    overrun = 0;
    vblank_depth--;
    mdrt_vblank_end(native_m);
}

/* MainLoop's pass with no job, move.w #$2300,sr 16, jsr RunJobs 20, move.w (v_jobKind).w,d0 12,
 * beq.w 10 (taken), rts 16, bra.s 10. The oracle's core runs instructions while its clock is under
 * the interrupt's (788 into its frame, the native frame's start), so the one that crosses it ends,
 * and the interrupt is taken there (system.c, m68k_run(vint_cycle), then m68k_set_irq(6), served
 * by the next run's m68ki_check_interrupts), the exception 50-59 cycles by the clock
 * (m68kcpu.h m68ki_cycle_interrupts[(cycles / 7) % 10]). After the handler's rte the pass goes
 * on from the instruction after it, main_idx, from main_back. */
static const uint8_t main_pass[6] = { 16, 20, 12, 10, 16, 10 };
static int main_next;
static uint32_t main_entry(void)
{
    static const uint8_t exc[10] = { 50, 59, 58, 57, 56, 55, 54, 53, 52, 51 };
    uint64_t t = main_back;
    int i = main_idx;
    while (t < frame_base) { t += 7u * main_pass[i]; i = (i + 1) % 6; }
    main_next = i;
    uint32_t e = (uint32_t)(t - frame_base);              /* the crossing instruction's end, after the interrupt */
    return e + 7u * exc[((e + 788) / 7) % 10];
}

/* the vertical blank interrupt itself */
static void vblank_serve(void)
{
    static int trace = -1;
    if (trace < 0) trace = getenv("ALIENSOLDIER_TRACE") != NULL;
    if (trace && !rd8(v_frameReady)) fprintf(stderr, "frame %ld: lag (the logic runs %u cycles into this frame)\n", native_frames(), (unsigned)overrun);
    if (trace && getenv("ALIENSOLDIER_TRACE_CYCLES")) fprintf(stderr, "frame %ld: vblank at %u sr %04X divider %04X ready %d\n", native_frames(), (unsigned)mdrt_now(native_m), sr, rd16(v_frameDivider), rd8(v_frameReady));
    native_ram_dump(native_frames());
    uint16_t sr0 = sr;                                    /* (the exception masks level 6 and below, the rte puts the mask back) */
    sr = (uint16_t)((sr & ~0x700) | 0x600);
    mdrt_set_hint_masked(native_m, 1);
    int idle = main_idle;
    main_idle = 0;
    if (vblank_depth == 1 && idle && main_idx >= 0 && main_back < frame_base) cpu_charge_mclk(main_entry());
    else {
        /* the interrupt's entry otherwise (a job or the logic interrupted), the oracle enters the
         * handler 1,190-1,265 master clocks into the frame, the interrupt at 788, the exception
         * (50-59 cycles) and the interrupted instruction's rest, 440 the mean */
        cpu_charge_mclk(440);
        main_idx = -1;
    }
    VBlank();
    cpu_set_sr(sr0);
    if (vblank_depth == 1 && idle) {                      /* back into MainLoop's pass, with no job, it idles to the next */
        main_back = frame_base + now();
        if (!rd16(v_jobKind)) main_idx = main_next; else main_idx = -1;
    }
}

int native_recomp;
int native_rc_vblank_enter(void)
{
    static int trace = -1;
    if ((sr & 0x700) >= 0x600) { vblank_pending = 1; return 0; }
    if (trace < 0) trace = getenv("ALIENSOLDIER_TRACE") != NULL;
    if (trace && !rd8(v_frameReady)) fprintf(stderr, "frame %ld: lag\n", native_frames());
    native_ram_dump(native_frames());
    sr = (uint16_t)((sr & ~0x700) | 0x600);
    mdrt_set_hint_masked(native_m, 1);
    return 1;
}
uint32_t native_rc_cycle(void) { return (uint32_t)((frame_base + mdrt_now(native_m)) / 7); }

/* MainLoop's wait for the frame's end */
void hal_wait_vblank(void)
{
    int main_wait = at_main;
    at_main = 0;
    z80_now();
    z80_bill();                                           /* (the work's own accesses charged first) */
    rf_counter = (rf_counter + rf_elapsed) % (128 * 7);   /* (the refresh owed delays only the wait) */
    rf_elapsed = 0;
    if (main_wait) cpu_mark(0x462);                       /* (MainLoop's pass, the work done) */
    idle_wait = 1;
    vblank_interrupt();
    if (native_ahead_wait()) return;                      /* (run-ahead, inside the frames run ahead, state.c) */
    native_script_reset();                                /* (alone, a script's RESET, as a session's host's) */
    native_net_wait(main_wait);                           /* (netplay, a rollback goes on from MainLoop, a reset from power on) */
    int resumable = main_wait || job_wait.job;            /* (MainLoop's wait, or a job's, jobs.c keeps its place) */
    native_states_wait(resumable);                        /* (a state saved or loaded, state.c) */
    native_ahead_begin(resumable);                        /* (run-ahead, the frames ahead run from here, state.c) */
}

/* MainLoop's wait, where states are taken and the game goes on from after a load */
void hal_wait_vblank_main(void)
{
    at_main = 1;
    main_idle = 1;
    if (main_idx < 0) { main_back = frame_base + now(); main_idx = 5; }   /* (RunJobs's rts just made, the bra.s next) */
    hal_wait_vblank();
}
