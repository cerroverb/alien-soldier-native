/* States of the native game, pulseman's whole console (mdrt_get_state) with the game's own parts,
 * work RAM ("RAM "), the Z80's sample player ("Z80 ", its RAM and registers) and "GSTR" (what the
 * C port keeps outside RAM from one frame to the next, reg_a6, the H-interrupt handler's table,
 * which the next frame's lines read, reg_d2, the HAL's clock and frame count, and a waiting job's
 * place, job_wait).
 *
 * A state is taken at MainLoop's wait (hal_wait_vblank_main), once the frame's vertical blank code
 * has run, the job list is done there, so nothing on the C stack is needed again, and a loaded
 * state goes on by calling MainLoop afresh (native_restart). Or at a job's wait for the vertical
 * blank to take its buffer (a stage's graphics being decoded, in play too), the job's place is
 * kept in job_wait, and MainLoop's RunJobs, entered afresh, goes on from it (jobs.c). Elsewhere (a
 * load's work the frame's end interrupts) a save asked for is taken at the next such wait, if it
 * comes within a second (the platform gives up on it after 1.5), a load is taken at any wait.
 *
 * In the window, the menu's save slots and the Autosave (the file each request names
 * mdrt_request_path), F4 held steps back through the last ten seconds (a state every third frame).
 * In a session the window saves and loads them itself (net_states, a state every machine played,
 * the host's loaded for everyone by netplay, which then restarts the game as for a rollback).
 * Headless, --save-state FRAME:FILE, --load-state FILE (at the first wait), --load-at FRAME:FILE
 * (at that frame's wait, the console's frames going on, as a session's host's load). */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "native.h"
#include "z80.h"

static mdrt *m;
static long seen = -1;                  /* the handshake whose requests were taken */
static char pending[1100];              /* a save asked for out of MainLoop's wait, its file */
static long pending_until;
static long save_frame = -1;            /* --save-state */
static const char *save_path, *load_path;
static long load_at = -1;               /* --load-at */
static const char *load_at_path;

/* ---- the game's parts ---------------------------------------------------------------------- */

/* the player's registers field by field, little-endian, at the offsets its struct has on the usual
 * hosts, a state's bytes are the same on every host and compiler, the padding zeros */
#define Z80_REGS (96 + 96)                  /* (the native player's gap list at 96) */
#define Z80_FIELDS(X) X(0, 8, now) X(8, 8, zc) X(16, 8, frame) X(24, 8, ym_free) X(32, 1, running) X(33, 1, bus_taken) \
    X(34, 2, pc) X(36, 2, sp) X(38, 2, ix) X(40, 2, iy) X(42, 1, a) X(43, 1, f) X(44, 1, b) X(45, 1, c) X(46, 1, d) \
    X(47, 1, e) X(48, 1, h) X(49, 1, l) X(50, 1, a2) X(51, 1, f2) X(52, 1, b2) X(53, 1, c2) X(54, 1, d2) X(55, 1, e2) \
    X(56, 1, h2) X(57, 1, l2) X(60, 4, bank) X(64, 8, dma_end) X(72, 1, dma_more) X(73, 1, dma_wait) \
    X(74, 2, n_at) X(76, 4, n_gap) X(80, 8, n_hold) X(88, 1, n_i) X(89, 1, n_v) X(90, 1, n_req) X(91, 1, n_pos) \
    X(92, 1, n_page) X(93, 1, n_byte) X(94, 1, n_half) X(95, 1, n_nlen)
static void put_le(uint8_t *o, uint64_t v, int n) { for (int k = 0; k < n; k++) o[k] = (uint8_t)(v >> (8 * k)); }
static uint64_t get_le(const uint8_t *in, int n) { uint64_t v = 0; for (int k = 0; k < n; k++) v |= (uint64_t)in[k] << (8 * k); return v; }

static size_t z80_save(void *user, uint8_t *out)
{
    (void)user;
    if (out) {
        memcpy(out, z80_mem, sizeof z80_mem);
        uint8_t *o = out + sizeof z80_mem;
        memset(o, 0, Z80_REGS);
#define PUT(at, n, field) put_le(o + (at), zp.field, n);
        Z80_FIELDS(PUT)
#undef PUT
        memcpy(o + 96, zp.n_len, sizeof zp.n_len);
    }
    return sizeof z80_mem + Z80_REGS;
}

static int z80_load(void *user, const uint8_t *in, size_t size)
{
    (void)user;
    if (size != sizeof z80_mem + Z80_REGS) return -1;
    memcpy(z80_mem, in, sizeof z80_mem);
    const uint8_t *r = in + sizeof z80_mem;
#define GET(at, n, field) zp.field = get_le(r + (at), n);
    Z80_FIELDS(GET)
#undef GET
    memcpy(zp.n_len, r + 96, sizeof zp.n_len);
    return 0;
}

#define GSTR_PORT 12                    /* reg_a6, reg_d2, reg_a3 */
#define GSTR_JOB 28                     /* then the HAL's, then a waiting job's place (job_wait, jobs.c), a state from
                                           before it had none (no job waiting, taken at MainLoop's wait) */

static size_t gstr_save(void *user, uint8_t *out)
{
    (void)user;
    size_t hal = native_hal_save(out ? out + GSTR_PORT : NULL);
    if (out) {
        memcpy(out, &reg_a6, 4);
        memcpy(out + 4, &reg_d2, 4);
        memcpy(out + 8, &reg_a3, 4);
        const uint32_t w[7] = { job_wait.job, job_wait.src, job_wait.vram, job_wait.n, job_wait.last, job_wait.list, job_wait.cost };
        for (int k = 0; k < 7; k++) put_le(out + GSTR_PORT + hal + 4 * k, w[k], 4);
    }
    return GSTR_PORT + hal + GSTR_JOB;
}

static int gstr_load(void *user, const uint8_t *in, size_t size)
{
    (void)user;
    size_t hal = native_hal_save(NULL);
    if (size != GSTR_PORT + hal && size != GSTR_PORT + hal + GSTR_JOB) return -1;
    if (native_hal_load(in + GSTR_PORT, hal)) return -1;
    memcpy(&reg_a6, in, 4);
    memcpy(&reg_d2, in + 4, 4);
    memcpy(&reg_a3, in + 8, 4);
    uint32_t w[7] = { 0 };
    if (size > GSTR_PORT + hal) for (int k = 0; k < 7; k++) w[k] = (uint32_t)get_le(in + GSTR_PORT + hal + 4 * k, 4);
    job_wait = (JobWait){ w[0], w[1], w[2], w[3], w[4], w[5], w[6] };
    return 0;
}

/* ---- rewind, the last ten seconds, a state every third frame -------------------------------- */

#define REWIND_EVERY 3
#define REWIND_STATES 200
static struct { uint8_t *buf; size_t len, cap; } ring[REWIND_STATES];
static int ring_first, ring_n;

static void ring_push(void)
{
    int i = (ring_first + ring_n) % REWIND_STATES;
    if (ring_n == REWIND_STATES) {
        ring_first = (ring_first + 1) % REWIND_STATES;
        ring_n--;
    }
    size_t n = mdrt_get_state(m, NULL, 0);
    if (ring[i].cap < n) {
        uint8_t *b = realloc(ring[i].buf, n);
        if (!b) return;
        ring[i].buf = b;
        ring[i].cap = n;
    }
    ring[i].len = mdrt_get_state(m, ring[i].buf, ring[i].cap);
    ring_n++;
}

/* ---- saving and loading -------------------------------------------------------------------- */

void native_states_init(mdrt *console)
{
    m = console;
    native_states_forget();                               /* (a new game, the last one's states are not its own) */
    seen = -1;
    mdrt_add_state_memory(m, "RAM ", ram, RAM_SIZE);
    mdrt_add_state_part(m, "Z80 ", z80_save, z80_load, NULL);
    mdrt_add_state_part(m, "GSTR", gstr_save, gstr_load, NULL);
}

void native_states_forget(void)
{
    ring_first = ring_n = 0;
    pending[0] = 0;
}

void native_states_options(long frame, const char *save, const char *load, long at, const char *at_path)
{
    save_frame = frame;
    save_path = save;
    load_path = load;
    load_at = at;
    load_at_path = at_path;
}

const char *native_state_check(const void *state, size_t size, void *user)
{
    (void)user;
    size_t ram_n, z80_n, gstr_n;
    if (!mdrt_state_part(state, size, "RAM ", &ram_n) || !mdrt_state_part(state, size, "Z80 ", &z80_n)
        || !mdrt_state_part(state, size, "GSTR", &gstr_n) || ram_n != RAM_SIZE || z80_n != sizeof z80_mem + Z80_REGS
        || (gstr_n != GSTR_PORT + native_hal_save(NULL) && gstr_n != GSTR_PORT + native_hal_save(NULL) + GSTR_JOB))
        return "that state is not aliensoldier's";
    return NULL;
}

uint8_t *native_read_state(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = n > 0 ? malloc((size_t)n) : NULL;
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) {
        free(b);
        b = NULL;
    }
    fclose(f);
    *size = b ? (size_t)n : 0;
    return b;
}

static int save(const char *path)
{
    size_t n = mdrt_get_state(m, NULL, 0);
    uint8_t *b = malloc(n);
    FILE *f = b ? fopen(path, "wb") : NULL;
    int ok = f && mdrt_get_state(m, b, n) == n && fwrite(b, 1, n, f) == n;
    if (f && fclose(f)) ok = 0;
    free(b);
    return ok;
}

static int load(const char *path)
{
    size_t n;
    uint8_t *b = native_read_state(path, &n);
    if (!b) { fprintf(stderr, "aliensoldier: cannot read %s\n", path); return -1; }
    int bad = mdrt_set_state(m, b, n);
    free(b);
    if (bad) fprintf(stderr, "aliensoldier: %s is not a state of this build\n", path);
    return bad ? -1 : 0;
}

/* at every wait, once the frame's vertical blank code has run, at_main, MainLoop's. A load goes
 * on from MainLoop (native_restart does not return). */
/* --load-state, at the first frame's end (before MainLoop's first wait, which the reset's 45 frames
 * precede), so the run goes on from the state's frame at once */
void native_load_now(void)
{
    if (!m || !load_path) return;
    const char *p = load_path;
    load_path = NULL;
    if (load(p) == 0) {
        printf("aliensoldier: state loaded from %s (frame %ld)\n", p, native_frames());
        native_restart();
    }
}

/* ---- run-ahead ----------------------------------------------------------------------------- */

static uint8_t *ahead_buf;
static size_t ahead_cap, ahead_len;
static long ahead_from;                 /* the handshake the frames ahead began after */
static int ahead_n;

int native_ahead_wait(void)
{
    if (!m || !mdrt_ahead_running(m)) return 0;
    if (native_handshakes() - ahead_from < ahead_n) return 1;   /* (still running ahead) */
    mdrt_ahead(m, 0);
    if (mdrt_set_state(m, ahead_buf, ahead_len) == 0) native_restart();
    fprintf(stderr, "aliensoldier: run-ahead's state would not load back\n");
    native_quit();
    return 1;
}

void native_ahead_begin(int at_main)
{
    if (!m) return;
    int n = mdrt_ahead_wanted(m);
    if (n <= 0) return;
    size_t len = at_main && !native_net_on() ? mdrt_get_state(m, NULL, 0) : 0;
    if (len > ahead_cap) {
        uint8_t *b = realloc(ahead_buf, len);
        if (b) { ahead_buf = b; ahead_cap = len; }
    }
    if (!len || len > ahead_cap) { mdrt_present_held(m); return; }   /* (not MainLoop's wait, or online, the frame as it is) */
    ahead_len = mdrt_get_state(m, ahead_buf, ahead_cap);
    ahead_from = native_handshakes();
    ahead_n = n;
    mdrt_ahead(m, n);
}

void native_states_wait(int at_main)
{
    if (!m) return;
    unsigned req = 0;
    long frame = native_frames();
    if (native_handshakes() != seen) {
        seen = native_handshakes();
        req = native_net_on() ? 0 : mdrt_requests(m);   /* (netplay, no save, load or rewind) */
    }
    const char *path = mdrt_request_path(m);
    if (pending[0] && frame > pending_until) pending[0] = 0;   /* (not in play, the platform gives up on it) */
    if (load_at >= 0 && frame == load_at) {               /* --load-at, as netplay loads the host's */
        load_at = -1;
        if (load(load_at_path) == 0) {
            mdrt_set_frame_count(m, (uint64_t)frame);
            printf("aliensoldier: state loaded from %s at frame %ld\n", load_at_path, frame);
            ring_n = 0;
            pending[0] = 0;
            native_restart();
        }
    }
    if ((req & MDRT_REQUEST_LOAD) && path && load(path) == 0) {
        printf("aliensoldier: state loaded from %s (frame %ld)\n", path, native_frames());
        ring_n = 0;
        pending[0] = 0;
        native_restart();
    }
    if ((req & MDRT_REQUEST_SAVE) && path) {
        snprintf(pending, sizeof pending, "%s", path);
        pending_until = frame + 60;
    }
    if (!at_main) return;
    if (pending[0]) {
        if (save(pending)) printf("aliensoldier: state saved at frame %ld into %s\n", frame, pending);
        else fprintf(stderr, "aliensoldier: cannot write %s\n", pending);
        pending[0] = 0;
    }
    if (save_frame >= 0 && frame >= save_frame) {         /* --save-state */
        save_frame = -1;
        if (save(save_path)) printf("aliensoldier: state saved at frame %ld into %s\n", frame, save_path);
        else fprintf(stderr, "aliensoldier: cannot write %s\n", save_path);
    }
    if ((req & MDRT_REQUEST_REWIND) && ring_n) {          /* a step back, the newest, kept when it is the last */
        int i = (ring_first + ring_n - 1) % REWIND_STATES;
        if (ring_n > 1) ring_n--;
        if (mdrt_set_state(m, ring[i].buf, ring[i].len) == 0) native_restart();
    } else if (!(req & MDRT_REQUEST_REWIND) && frame % REWIND_EVERY == 0) {
        ring_push();
    }
}
