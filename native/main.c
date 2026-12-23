/* The native game's entry, a window (pulseman's SDL3 platform, or SDL2's, make SDL=2), or headless with pictures.
 *
 *   aliensoldier [--rom FILE] [--headless] [--slowdown on|off|exact] [--frames N] [--shot FILE.ppm] [--shots DIR --every N]
 *           [--input FILE [--input-by-pass]] (both pads from a script, as tools/oracle/script.py's, pad 1's RESET the
 *           host's reset)
 *           [--sound FILE.sndtrace] (headless, the runtime's sound trace, as the oracle's)
 *           [--golden FILE] (headless, a line of hashes a frame, tools/golden.py)
 *           [--host [PORT] | --join ADDR[:PORT] | --peer ADDR[:PORT]] [--port PORT] [--delay N]
 *           [--net-sim MS,MS,%,%] (netplay, net.c, from power on, in the window each player's
 *           controls, headless their column of the --input script)
 *           [--fm-core nuked|ymfm] (the FM core, pulseman's default, Nuked-OPN2) [--wav FILE] (the sound, as made)
 *           [--run-ahead N] (frames shown ahead of the game, 0-8, input lag taken away, headless, for tests,
 *           in the window the Options page's Run-ahead, this game's default 2)
 *           [--lowpass on|off] (a Model 1 console's low-pass on the sound, BlastEm's 3390 Hz, off by default,
 *           in the window on gives it for the run, else the Sound page's setting holds)
 *           [--version]
 *           [--save-state FRAME:FILE] [--load-state FILE] [--load-at FRAME:FILE]
 *           [--requests FILE --state FILE] (headless, native/state.c)
 *           [--net-load FRAME:FILE] (netplay's host, a state for everyone, net.c)
 *           [--net-save FRAME:FILE] (netplay, a state every machine played, as the window saves one)
 *           [--hold ADDR=VAL,...] [--poke FRAME:ADDR=VAL,...;...] (RAM words, hex, as the oracle's
 *           run.py, held before every frame's vertical blank code, or written before frame F's)
 *           [--hold-if WADDR=WVAL:ADDR=VAL,...] (held while the word at WADDR is WVAL, an option
 *           set while a screen is up, whatever frame it comes up at)
 *
 * A routine not ported yet stops the game with its address (call68k_missing). */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "native.h"
#include "z80.h"
#include "mdrt/mix.h"

#ifndef ALIENSOLDIER_VERSION
#define ALIENSOLDIER_VERSION "0.4.0"
#endif
/* netplay's options (mdrt_net_parse) as aliensoldier takes them, two players, one at each machine (not
 * pulseman's --here and --players) */
#define ALIENSOLDIER_NET_USAGE "[--host [PORT] | --join ADDR[:PORT] | --peer ADDR[:PORT]] [--port PORT] [--delay N] [--name NAME] [--net-sim MS,MS,%,%]"

static jmp_buf out, again, fresh;
static long stop_after = -1;
static const char *shot_path, *shots_dir;
static FILE *picture_log;                 /* --picture-log FILE, each frame, its number, the pass count, the size and the picture as RGB */
static long shots_every = 60;
static uint16_t picture[320 * 240];
static int pic_w, pic_h;

void native_quit(void) { longjmp(out, 1); }
void native_restart(void) { longjmp(again, 1); }
void native_power_on_again(void) { longjmp(fresh, 1); }

/* --input FILE, both pads from a script as tools/oracle/script.py reads it ("FRAME:P1|P2"
 * entries, by newline or comma, buttons joined by '+', held until the next entry, '#' a
 * comment), by the console's frame count. Pad 1's RESET (once, at its own entry's frame) is the
 * host's reset, in a session the bit with the host's buttons (MDRT_NET_RESET_BIT, every machine
 * powered on again at the frame they are for), alone the console powered on again in place at
 * that frame's wait as a session does it (native_script_reset). The frames go on through it. */
static struct { long frame; uint16_t pads[2]; } *script;
static size_t script_n;

static uint16_t buttons_of(const char *s, const char *end)
{
    static const struct { const char *name; uint16_t bit; } names[] = {
        { "UP", MDRT_PAD_UP }, { "DOWN", MDRT_PAD_DOWN }, { "LEFT", MDRT_PAD_LEFT }, { "RIGHT", MDRT_PAD_RIGHT },
        { "A", MDRT_PAD_A }, { "B", MDRT_PAD_B }, { "C", MDRT_PAD_C }, { "START", MDRT_PAD_START },
        { "X", MDRT_PAD_X }, { "Y", MDRT_PAD_Y }, { "Z", MDRT_PAD_Z }, { "MODE", MDRT_PAD_MODE },
        { "RESET", MDRT_NET_RESET_BIT },
    };
    uint16_t b = 0;
    while (s < end) {
        const char *e = s;
        while (e < end && *e != '+') e++;
        for (unsigned k = 0; k < sizeof names / sizeof *names; k++)
            if ((size_t)(e - s) == strlen(names[k].name) && !strncmp(s, names[k].name, (size_t)(e - s))) b |= names[k].bit;
        s = e + 1;
    }
    return b;
}

static int read_script(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "cannot read %s\n", path); return 0; }
    char line[4096];
    while (fgets(line, sizeof line, f)) {
        char *hash = strchr(line, '#');
        if (hash) *hash = 0;
        for (char *item = strtok(line, ",\n\r"); item; item = strtok(NULL, ",\n\r")) {
            while (*item == ' ') item++;
            char *colon = strchr(item, ':');
            if (!colon) continue;
            char *end = colon + 1 + strlen(colon + 1);
            while (end > colon + 1 && (end[-1] == ' ' || end[-1] == '\t')) end--;
            char *bar = memchr(colon + 1, '|', (size_t)(end - colon - 1));
            script = realloc(script, (script_n + 1) * sizeof *script);
            script[script_n].frame = atol(item);
            script[script_n].pads[0] = buttons_of(colon + 1, bar ? bar : end);
            script[script_n].pads[1] = bar ? buttons_of(bar + 1, end) : 0;
            if (script[script_n].pads[1] & MDRT_NET_RESET_BIT) { fprintf(stderr, "%s: RESET is pad 1's\n", path); fclose(f); return 0; }
            script_n++;
        }
    }
    fclose(f);
    return 1;
}

/* --requests FILE, the player's requests as the window's menu and F4 make them ("N:SAVE",
 * "N:LOAD", "N:REWIND", "N:" none, by the handshakes since power on, a rewind sets the frame count
 * back), SAVE and LOAD at their handshake, REWIND until the next entry, --state FILE the file
 * they name */
static struct { long at; unsigned req; } *reqs;
static size_t reqs_n;
static long handshakes;
static const char *state_file;

static int read_requests(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "cannot read %s\n", path); return 0; }
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *colon = strchr(line, ':');
        if (!colon) continue;
        reqs = realloc(reqs, (reqs_n + 1) * sizeof *reqs);
        reqs[reqs_n].at = atol(line);
        reqs[reqs_n].req = strstr(colon, "SAVE") ? MDRT_REQUEST_SAVE : strstr(colon, "LOAD") ? MDRT_REQUEST_LOAD
                         : strstr(colon, "REWIND") ? MDRT_REQUEST_REWIND : 0;
        reqs_n++;
    }
    fclose(f);
    return 1;
}

static unsigned script_requests(void *user)
{
    (void)user;
    long h = ++handshakes;
    unsigned r = 0;
    for (size_t i = 0; i < reqs_n && reqs[i].at <= h; i++) r = reqs[i].at == h ? reqs[i].req : reqs[i].req & MDRT_REQUEST_REWIND;
    return r;
}

static const char *script_request_path(void *user) { (void)user; return state_file; }

/* --input-by-pass, the script's frame numbers are logic passes (v_vblankCount, which GameFrame
 * counts, the next pass is the count plus one), as tools/oracle/passlags.py gives them to BlastEm
 * and the oracle, so the native game plays the same game whatever its lag frames */
static int input_by_pass;

/* a pad's buttons at a frame, RESET only at its own entry's frame, not held as buttons are */
static uint16_t script_buttons(int pad, long frame)
{
    if (input_by_pass) frame = frame ? (long)rd16(v_vblankCount) + 1 : 0;
    size_t now = script_n;
    for (size_t i = 0; i < script_n && script[i].frame <= frame; i++) now = i;
    if (now == script_n || pad >= 2) return 0;
    uint16_t b = script[now].pads[pad];
    return script[now].frame == frame ? b : (uint16_t)(b & ~MDRT_NET_RESET_BIT);
}

/* netplay's local player, headless, this pad's column of the script */
static uint16_t script_pad(int pad, int k)
{
    (void)k;
    return script_buttons(pad, native_frames());
}

/* netplay's local player in the window, the window's pad 1 controls (pad 2's for a second pad) */
static uint16_t window_pad(int pad, int k)
{
    (void)pad;
    uint16_t b[MDRT_PADS];
    mdrt_platform_input(native_m, b);
    return b[k];
}

static long script_reset = -1;          /* alone, the frame a script's RESET was given for */

static void script_source(void *user, uint16_t b[2])
{
    (void)user;
    long frame = native_frames() + 1;                    /* (the handshake sets the coming frame's pads, its vertical blank reads them, as the oracle's script's frame N is read by frame N's) */
    b[0] = script_buttons(0, frame);
    b[1] = script_buttons(1, frame);
    if (b[0] & MDRT_NET_RESET_BIT) script_reset = frame;
    b[0] &= (uint16_t)~MDRT_NET_RESET_BIT;               /* (no pad's button) */
}

/* at every wait, once the frame's vertical blank code has run, alone, a script's RESET powers the
 * console on again in place at the wait of the frame it was given for, where a session's host
 * reset does (MDRT_NET_RESET), so that the two can be compared */
void native_script_reset(void)
{
    if (script_reset < 0 || native_frames() != script_reset || native_net_on()) return;
    script_reset = -1;
    mdrt_power_on(native_m);
    native_power_on_again();
}

/* a routine the game reached that is not ported, the game stops there */
void call68k_missing(uint32_t addr)
{
    fprintf(stderr, "frame %ld: routine $%06X is not ported yet\n", native_frames(), addr & 0xFFFFFF);
    native_quit();
}

void call_object_missing(uint32_t addr, uint16_t obj)
{
    fprintf(stderr, "frame %ld: object type routine $%06X (slot $%04X, type $%03X) is not ported yet\n",
            native_frames(), addr & 0xFFFFFF, obj, rd16(obj));
    native_quit();
}

static uint8_t read68k(void *user, uint32_t addr)
{
    (void)user;
    addr &= 0xFFFFFF;
    if (addr >= 0xFF0000) return ram[addr & 0xFFFF];
    if (addr < ROM_SIZE) return rom8(addr);
    return 0;
}

static void write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "cannot write %s\n", path); return; }
    fprintf(f, "P6\n%d %d\n255\n", pic_w, pic_h);
    for (int i = 0; i < pic_w * pic_h; i++) {
        uint32_t rgb = mdrt_vdp_rgb(picture[i], 0);
        uint8_t px[3] = { (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb };
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}

/* --golden FILE, a line a frame, at its handshake (before its vertical blank code), the frame,
 * hashes of work RAM, the VDP's state, the Z80's RAM, the picture and the frame's sound, and the
 * sound's samples, so that two builds can be compared frame for frame, bit for bit (make golden,
 * make golden-check, tools/golden.py) */
static FILE *golden;
static uint64_t golden_pic, golden_snd;
static int golden_samples;

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 0x100000001B3ull;
    return h;
}
#define FNV0 0xCBF29CE484222325ull

static void golden_audio(void *user, const int16_t *s, int n)
{
    (void)user;
    golden_snd = fnv(FNV0, s, (size_t)n * 4);
    golden_samples = n;
}

/* --wav FILE, the sound as made, 16-bit stereo at the output rate (the header's lengths written at
 * the end) */
static FILE *wav;
static uint32_t wav_frames, wav_rate;
static void wav_audio(void *user, const int16_t *s, int n)
{
    if (golden) golden_audio(user, s, n);
    fwrite(s, 4, (size_t)n, wav);
    wav_frames += (uint32_t)n;
}
static void wav_header(void)
{
    uint32_t data = wav_frames * 4, rate = wav_rate, bps = rate * 4;
    uint8_t h[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0 };
    uint32_t riff = 36 + data;
    memcpy(h + 4, &riff, 4);
    memcpy(h + 24, &rate, 4);
    memcpy(h + 28, &bps, 4);
    h[32] = 4; h[34] = 16;
    memcpy(h + 36, "data", 4);
    memcpy(h + 40, &data, 4);
    fseek(wav, 0, SEEK_SET);
    fwrite(h, 1, 44, wav);
    fclose(wav);
}

/* with --run-ahead the picture column is the one shown after the frame's handshake (the frames
 * ahead's, presented after it), the line waits for the next handshake */
static int run_ahead;
static char golden_head[64], golden_tail[48];
static long golden_wait_frame = -1;
static void golden_flush(void)
{
    if (golden_wait_frame < 0) return;
    fprintf(golden, "%ld %s %016llx %s", golden_wait_frame, golden_head, (unsigned long long)golden_pic, golden_tail);
    golden_wait_frame = -1;
}

static void golden_line(long frame)
{
    mdrt_vdp_state s;
    mdrt_vdp_get_state(mdrt_get_vdp(native_m), &s);
    uint64_t v = fnv(fnv(fnv(fnv(FNV0, s.reg, 24), s.vram, 0x10000), s.cram, sizeof s.cram), s.vsram, sizeof s.vsram);
    if (run_ahead) {
        golden_flush();
        snprintf(golden_head, sizeof golden_head, "%016llx %016llx %016llx", (unsigned long long)fnv(FNV0, ram, RAM_SIZE),
                 (unsigned long long)v, (unsigned long long)fnv(FNV0, z80_mem, sizeof z80_mem));
        snprintf(golden_tail, sizeof golden_tail, "%016llx %d\n", (unsigned long long)golden_snd, golden_samples);
        golden_wait_frame = frame;
        return;
    }
    fprintf(golden, "%ld %016llx %016llx %016llx %016llx %016llx %d\n", frame, (unsigned long long)fnv(FNV0, ram, RAM_SIZE),
            (unsigned long long)v, (unsigned long long)fnv(FNV0, z80_mem, sizeof z80_mem), (unsigned long long)golden_pic,
            (unsigned long long)golden_snd, golden_samples);
}

/* --run-ahead N, headless, the frames ahead at every handshake */
static int headless_ahead(void *user) { (void)user; return run_ahead; }

static void keep_picture(void *user, const uint16_t *px, int w, int h, int pitch)
{
    (void)user;
    if (golden) {
        golden_pic = FNV0;
        for (int y = 0; y < h; y++) golden_pic = fnv(golden_pic, px + y * pitch, (size_t)w * 2);
    }
    pic_w = w > 320 ? 320 : w;
    pic_h = h > 240 ? 240 : h;
    for (int y = 0; y < pic_h; y++) memcpy(picture + y * pic_w, px + y * pitch, (size_t)pic_w * 2);
}

/* --hold, --poke, RAM words (hex addresses in work RAM) */
static struct { long frame; uint16_t addr, value; } *pokes;
static size_t npokes, nholds;
static struct { uint16_t addr, value, when_addr, when_value; int when; } *holds;

static int read_holds(const char *spec, int when)
{
    for (const char *p = spec; *p;) {
        unsigned a, v, wa = 0, wv = 0;
        int n;
        if (when) {
            if (sscanf(p, "%x=%x:%n", &wa, &wv, &n) != 2) return 0;
            p += n;
        }
        if (sscanf(p, "%x=%x%n", &a, &v, &n) != 2) return 0;
        holds = realloc(holds, (nholds + 1) * sizeof *holds);
        holds[nholds].addr = (uint16_t)a;
        holds[nholds].when = when;
        holds[nholds].when_addr = (uint16_t)wa;
        holds[nholds].when_value = (uint16_t)wv;
        holds[nholds++].value = (uint16_t)v;
        p += n;
        if (*p == ',') p++;
    }
    return 1;
}

static int read_pokes(const char *spec)
{
    for (const char *p = spec; *p;) {
        long f;
        int n;
        if (sscanf(p, "%ld:%n", &f, &n) != 1) return 0;
        p += n;
        while (*p && *p != ';') {
            unsigned a, v;
            if (sscanf(p, "%x=%x%n", &a, &v, &n) != 2) return 0;
            pokes = realloc(pokes, (npokes + 1) * sizeof *pokes);
            pokes[npokes].frame = f;
            pokes[npokes].addr = (uint16_t)a;
            pokes[npokes++].value = (uint16_t)v;
            p += n;
            if (*p == ',') p++;
        }
        if (*p == ';') p++;
    }
    return 1;
}

/* ALIENSOLDIER_RAMDUMP=DIR, work RAM as the vertical blank interrupt is entered, a file a frame
 * (DIR/FRAME.ram), for a diff against the oracle's VBlank records */
void native_ram_dump(long frame)
{
    static const char *dump = NULL; static int checked;
    if (!checked) { dump = getenv("ALIENSOLDIER_RAMDUMP"); checked = 1; }
    if (!dump) return;
    char path[1024];
    snprintf(path, sizeof path, "%s/%06ld.ram", dump, frame);
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(ram, 1, RAM_SIZE, f); fclose(f); }
}

void native_frame_done(long frame)
{
    int ahead = mdrt_ahead_running(native_m);            /* (a frame run ahead, pokes and holds as ever, nothing kept) */
    if (golden && !ahead) golden_line(frame);

    for (size_t i = 0; i < npokes; i++)
        if (pokes[i].frame == frame) wr16(pokes[i].addr, pokes[i].value);
    for (size_t i = 0; i < nholds; i++)
        if (!holds[i].when || rd16(holds[i].when_addr) == holds[i].when_value) wr16(holds[i].addr, holds[i].value);
    static int trace = -1;
    if (trace < 0) trace = getenv("ALIENSOLDIER_TRACE") != NULL;
    if (trace && frame % 30 == 0)
        fprintf(stderr, "frame %ld: mode %02X step %02X stage %02X fade %04X/%04X display %02X timer %04X jobs %04X\n", frame,
                rd16(v_mode), rd16(v_modeState), rd16(v_stage), rd16(v_fadeMode), rd16(v_fadeLevel), rd8(v_displayOn),
                rd16(v_modeTimer), rd16(v_jobKind));
    if (ahead) return;
    {   /* ALIENSOLDIER_VDPDUMP=DIR:FIRST:LAST, the VDP's state (mdrt_vdp_state) at each of those frames' ends, DIR/FRAME.vdp,
         * and work RAM, DIR/FRAME.ram */
        static int checked; static char dir[512]; static long first, last;
        if (!checked) { const char *e = getenv("ALIENSOLDIER_VDPDUMP"); checked = 1; if (!e || sscanf(e, "%511[^:]:%ld:%ld", dir, &first, &last) != 3) dir[0] = 0; }
        if (dir[0] && frame >= first && frame <= last) {
            static mdrt_vdp_state st;
            mdrt_vdp_get_state(mdrt_get_vdp(native_m), &st);
            char path[600]; snprintf(path, sizeof path, "%s/%06ld.vdp", dir, frame);
            FILE *f = fopen(path, "wb"); if (f) { fwrite(&st, sizeof st, 1, f); fclose(f); }
            snprintf(path, sizeof path, "%s/%06ld.ram", dir, frame);
            f = fopen(path, "wb"); if (f) { fwrite(ram, 1, RAM_SIZE, f); fclose(f); }
        }
    }
    if (picture_log) {
        uint32_t head[4] = { (uint32_t)frame, rd16(v_vblankCount), (uint32_t)pic_w, (uint32_t)pic_h };
        fwrite(head, 4, 4, picture_log);
        static uint8_t row[3 * 512];
        for (int y = 0; y < pic_h; y++) {
            for (int x = 0; x < pic_w; x++) {
                uint32_t rgb = mdrt_vdp_rgb(picture[y * pic_w + x], 0);
                row[3 * x] = (uint8_t)(rgb >> 16); row[3 * x + 1] = (uint8_t)(rgb >> 8); row[3 * x + 2] = (uint8_t)rgb;
            }
            fwrite(row, 3, (size_t)pic_w, picture_log);
        }
    }
    if (shots_dir && frame % shots_every == 0) {
        char path[1024];
        snprintf(path, sizeof path, "%s/%06ld.ppm", shots_dir, frame);
        write_ppm(path);
    }
    if (stop_after >= 0 && frame >= stop_after && !native_net_on()) native_quit();   /* (netplay, net.c ends it) */
}

/* the game as a new console starts it, the HAL, work RAM and the registers the C port keeps as a
 * new process has them (the window's Reset starts the game in the same process) */
static void power_on(mdrt *m)
{
    size_t n;
    const uint8_t *host = mdrt_get_net(m) ? mdrt_net_settings(mdrt_get_net(m), &n) : NULL;
    if (host && n >= 1) native_slowdown = host[0];         /* (a session, the host's game options for everyone) */
    native_hal_start(m);
    memset(ram, 0, RAM_SIZE);
    reg_a6 = 0;
    reg_d2 = 0;
    reg_a3 = 0;
}

void native_game(mdrt *m, void *user)
{
    (void)user;
    if (setjmp(out)) return;
    power_on(m);
    native_states_init(m);
    native_net_start(m);                                  /* (netplay, from power on) */
    if (setjmp(fresh)) {                                  /* (the console powered on again in place, the host's reset) */
        power_on(m);
        native_states_forget();
    }
    if (native_recomp) rc_run();                         /* (the cartridge's code, recomp.c) */
    if (setjmp(again)) MainLoop();                        /* (a state loaded, on from MainLoop's wait) */
    Start();
    MainLoop();
}

/* the window's Game page (pulseman's menu, Esc), the options --slowdown gives on the command line,
 * kept in settings.ini, the command line's win for that run. In a session the host's hold for
 * everyone (net_settings, power_on). */
static int slowdown_given;
static const char *const off_on_names[] = { "off", "on" };
static const char *const slowdown_labels[] = { "off (no lag frames)", "on (lag frames)" };
static const mdrt_sdl_option game_options[] = {
    { .key = "game.slowdown", .label = "Slowdown", .count = 2, .names = off_on_names, .labels = slowdown_labels, .def = 0 },
};

static void options_use(const int *values, void *user)
{
    (void)user;
    if (!slowdown_given) native_slowdown = values[0];
}

static uint8_t net_bytes[1];
static const void *net_settings(size_t *size, void *user)
{
    (void)user;
    net_bytes[0] = (uint8_t)native_slowdown;
    *size = sizeof net_bytes;
    return net_bytes;
}

static int options_session(int *values, void *user)
{
    (void)user;
    mdrt_net *nt = native_net_session();
    size_t n;
    const uint8_t *host = nt ? mdrt_net_settings(nt, &n) : NULL;
    if (!host || n < 1) return 0;
    values[0] = host[0];
    return 1;
}

/* an option that changes the simulation, into netplay's identity */
static void add_setup(char *setup, size_t size, const char *opt, const char *value)
{
    size_t k = strlen(setup);
    snprintf(setup + k, size - k, "%s %s ", opt, value);
}

static const char *rom_ok(const uint8_t *b, size_t n, void *user)
{
    (void)user;
    return rom_check(b, (long)n) ? NULL : "not Alien Soldier (J), 2 MB";
}

static void rom_use(const uint8_t *b, size_t n, void *user) { (void)n; (void)user; rom_image = b; }

static void sink(void *user, const void *bytes, size_t n) { fwrite(bytes, 1, n, (FILE *)user); }

int main(int argc, char **argv)
{
    mdrt_sdl_home("aliensoldier");                            /* (a macOS app from the Finder, its files in Application Support) */
    const char *rom = "Alien Soldier (J) [!].bin", *rom_given = NULL;
    const char *sound_path = NULL, *save_path = NULL, *load_path = NULL, *fm_core = NULL, *golden_path = NULL, *wav_path = NULL;
    uint32_t lowpass = 0;                                 /* (--lowpass, the console's low-pass, its cutoff, 0 off) */
    const char *load_at_path = NULL, *net_load_path = NULL, *net_save_path = NULL;
    long save_frame = -1, load_at = -1, net_load_at = -1, net_save_at = -1;
    int headless = 0, scale = 0;
    mdrt_net_options netopt;
    mdrt_net_options_init(&netopt);
    char setup[2048] = "", err[256];                      /* (the options that change the simulation, netplay's identity) */
    int net;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--version")) { printf("aliensoldier %s (aliensoldier: Alien Soldier, rebuilt in C)\n", ALIENSOLDIER_VERSION); return 0; }
        else if (!strcmp(argv[i], "--rom") && i + 1 < argc) rom = rom_given = argv[++i];
        else if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (!strcmp(argv[i], "--slowdown") && i + 1 < argc) {
            const char *v = argv[++i];
            slowdown_given = 1;
            if (!strcmp(v, "on")) native_slowdown = 1;
            else if (!strcmp(v, "off")) native_slowdown = 0;
            else if (!strcmp(v, "exact")) native_slowdown = native_recomp = 1;
            else { fprintf(stderr, "--slowdown on, off or exact\n"); return 1; }
        }
        else if (!strcmp(argv[i], "--run-ahead") && i + 1 < argc) {
            run_ahead = atoi(argv[++i]);
            if (run_ahead < 0 || run_ahead > 8) { fprintf(stderr, "--run-ahead 0 to 8\n"); return 1; }
        }
        else if (!strcmp(argv[i], "--lowpass") && i + 1 < argc) {
            const char *v = argv[++i];
            if (!strcmp(v, "on")) lowpass = MDRT_MIX_LOWPASS_MODEL1;
            else if (!strcmp(v, "off")) lowpass = 0;
            else { fprintf(stderr, "--lowpass on or off\n"); return 1; }
        }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) stop_after = atol(argv[++i]);
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc) shot_path = argv[++i];
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) shots_dir = argv[++i];
        else if (!strcmp(argv[i], "--picture-log") && i + 1 < argc) { const char *pl = argv[++i]; picture_log = strcmp(pl, "-") ? fopen(pl, "wb") : stdout; }
        else if (!strcmp(argv[i], "--every") && i + 1 < argc) shots_every = atol(argv[++i]);
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--input") && i + 1 < argc) { if (!read_script(argv[++i])) return 1; }
        else if (!strcmp(argv[i], "--input-by-pass")) input_by_pass = 1;
        else if (!strcmp(argv[i], "--sound") && i + 1 < argc) sound_path = argv[++i];
        else if (!strcmp(argv[i], "--fm-core") && i + 1 < argc) fm_core = argv[++i];
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc) wav_path = argv[++i];
        else if (!strcmp(argv[i], "--golden") && i + 1 < argc) { golden_path = argv[++i]; headless = 1; }
        else if (!strcmp(argv[i], "--save-state") && i + 1 < argc && strchr(argv[i + 1], ':')) {
            save_frame = atol(argv[++i]);
            save_path = strchr(argv[i], ':') + 1;
        } else if (!strcmp(argv[i], "--load-state") && i + 1 < argc) load_path = argv[++i];
        else if (!strcmp(argv[i], "--load-at") && i + 1 < argc && strchr(argv[i + 1], ':')) {
            load_at = atol(argv[++i]);
            load_at_path = strchr(argv[i], ':') + 1;
        } else if (!strcmp(argv[i], "--net-load") && i + 1 < argc && strchr(argv[i + 1], ':')) {
            net_load_at = atol(argv[++i]);
            net_load_path = strchr(argv[i], ':') + 1;
        } else if (!strcmp(argv[i], "--net-save") && i + 1 < argc && strchr(argv[i + 1], ':')) {
            net_save_at = atol(argv[++i]);
            net_save_path = strchr(argv[i], ':') + 1;
        }
        else if (!strcmp(argv[i], "--requests") && i + 1 < argc) { if (!read_requests(argv[++i])) return 1; }
        else if (!strcmp(argv[i], "--state") && i + 1 < argc) state_file = argv[++i];
        else if (!strcmp(argv[i], "--hold") && i + 1 < argc) { add_setup(setup, sizeof setup, argv[i], argv[i + 1]); if (!read_holds(argv[++i], 0)) { fprintf(stderr, "bad --hold\n"); return 2; } }
        else if (!strcmp(argv[i], "--hold-if") && i + 1 < argc) { add_setup(setup, sizeof setup, argv[i], argv[i + 1]); if (!read_holds(argv[++i], 1)) { fprintf(stderr, "bad --hold-if\n"); return 2; } }
        else if (!strcmp(argv[i], "--poke") && i + 1 < argc) { add_setup(setup, sizeof setup, argv[i], argv[i + 1]); if (!read_pokes(argv[++i])) { fprintf(stderr, "bad --poke\n"); return 2; } }
        else if ((net = mdrt_net_parse(&netopt, argc, argv, &i, err, sizeof err)) < 0) { fprintf(stderr, "%s\n", err); return 2; }
        else if (!net) {
            fprintf(stderr, "usage: %s [--version] [--rom FILE] [--headless] [--slowdown on|off|exact] [--frames N] [--shot FILE.ppm] [--shots DIR --every N] [--picture-log FILE] [--scale N] [--input FILE] [--sound FILE.sndtrace] [--golden FILE] [--fm-core nuked|ymfm] [--wav FILE] [--lowpass on|off] [--run-ahead N] [--save-state FRAME:FILE] [--load-state FILE] [--load-at FRAME:FILE] [--net-load FRAME:FILE] [--net-save FRAME:FILE] [--requests FILE --state FILE] [--hold ADDR=VAL,...] [--hold-if WADDR=WVAL:ADDR=VAL,...] [--poke FRAME:ADDR=VAL,...;...] %s\n", argv[0], ALIENSOLDIER_NET_USAGE);
            return 2;
        }
    }
    if (netopt.on && (load_path || load_at_path || reqs_n)) { fprintf(stderr, "netplay starts at power on: no --load-state, --load-at or --requests (the host's --net-load loads one for everyone)\n"); return 2; }
    if ((net_load_path || net_save_path) && !netopt.on) { fprintf(stderr, "--net-load and --net-save are a session's (alone: --load-at, --save-state)\n"); return 2; }
    if (native_recomp && (netopt.on || load_path || load_at_path || save_path || reqs_n || run_ahead)) {
        fprintf(stderr, "--slowdown exact has no states, run-ahead or netplay (they go on from the C port's MainLoop)\n");
        return 2;
    }
    if (netopt.on && (netopt.here != 1 || netopt.players != 2)) { fprintf(stderr, "netplay: two players, one at each machine (no --here or --players)\n"); return 2; }
    mdrt_config c = { 0 };
    c.audio_rate = 48000;
    c.read68k = read68k;
    c.domestic = 1;                                       /* (a Japanese console, the cartridge stops on an overseas one) */
    c.fm_core = fm_core;
    c.lowpass_hz = lowpass;
    if (!headless) {
        mdrt_sdl_options o = { .title = "Alien Soldier", .scale = scale, .app = "aliensoldier",
                               .rom_path = rom_given, .rom_default = rom,
                               .rom_hint = "Alien Soldier (J): the 2 MB cartridge",
                               .rom_check = rom_ok, .rom_use = rom_use,
                               .can_run_ahead = 1, .run_ahead = 2 };                  /* (the game's own delay, 2 frames at most) */
        o.net_identity = native_net_identity(ALIENSOLDIER_VERSION, setup);   /* (the menu's Online page) */
        o.net_reset = 1;                                  /* (the host's Reset in a session, the console for everyone) */
        o.net_states = 1;                                 /* (save slots in a session, anyone saves, the host loads for everyone) */
        o.state_check = native_state_check;
        o.options_title = "Game";
        o.options = game_options;
        o.noptions = (int)(sizeof game_options / sizeof *game_options);
        o.options_use = options_use;
        o.net_settings = net_settings;
        o.options_session = options_session;
        if (netopt.on) {                                  /* (the window connects, then powers on) */
            native_input_fn local = script_n ? script_pad : window_pad;   /* (--input, the script's column, for tests) */
            if (!native_net_open(&netopt, ALIENSOLDIER_VERSION, setup, local, err, sizeof err)) { fprintf(stderr, "netplay: %s\n", err); return 1; }
            native_net_load_at(net_load_at, net_load_path);
            native_net_save_at(net_save_at, net_save_path);
            o.net = native_net();
            o.net_udp = native_net_udp();
        }
        int r = mdrt_sdl_run(&c, &o, native_game, NULL);
        native_net_close();
        return r;
    }
    if (!rom_load(rom)) { fprintf(stderr, "cannot load the ROM %s\n", rom); return 1; }
    c.platform = (mdrt_platform){ .present = keep_picture, .ahead = run_ahead ? headless_ahead : NULL };
    if (golden_path) {
        if (!(golden = fopen(golden_path, "w"))) { fprintf(stderr, "cannot write %s\n", golden_path); return 1; }
        c.platform.audio = golden_audio;
    }
    if (wav_path) {
        if (!(wav = fopen(wav_path, "wb"))) { fprintf(stderr, "cannot write %s\n", wav_path); return 1; }
        static const uint8_t blank[44];
        fwrite(blank, 1, 44, wav);
        wav_rate = (uint32_t)c.audio_rate;
        c.platform.audio = wav_audio;
    }
    if (reqs_n) {
        c.platform.requests = script_requests;
        c.platform.request_path = script_request_path;
    }
    mdrt *m = mdrt_new(&c);
    if (!m) return 1;
    if (script_n) mdrt_set_pad_source(m, script_source, NULL);
    native_states_options(save_frame, save_path, load_path, load_at, load_at_path);
    if (netopt.on) {                                      /* (from power on, the session's pads replace the script's) */
        if (!native_net_open(&netopt, ALIENSOLDIER_VERSION, setup, script_pad, err, sizeof err)) { fprintf(stderr, "netplay: %s\n", err); return 1; }
        native_net_load_at(net_load_at, net_load_path);
        native_net_save_at(net_save_at, net_save_path);
        if (!native_net_connect()) return 1;
        native_net_stop_at(stop_after);
    }
    FILE *sound = sound_path ? fopen(sound_path, "wb") : NULL;
    if (sound_path && !sound) { fprintf(stderr, "cannot write %s\n", sound_path); return 1; }
    if (sound) mdrt_record(m, MDRT_TRACE_SOUND, sink, sound);
    native_game(m, NULL);
    native_net_close();
    if (sound) {
        mdrt_record(m, MDRT_TRACE_SOUND, NULL, NULL);
        fclose(sound);
    }
    if (wav) wav_header();
    if (golden) golden_flush();
    if (golden && fclose(golden)) { fprintf(stderr, "cannot write %s\n", golden_path); return 1; }
    if (shot_path) write_ppm(shot_path);
    if (getenv("ALIENSOLDIER_TRACE")) {
        mdrt_vdp_state st;
        mdrt_vdp_get_state(mdrt_get_vdp(m), &st);
        fprintf(stderr, "VDP registers:");
        for (int i = 0; i < 24; i++) fprintf(stderr, " %02X", mdrt_vdp_reg(mdrt_get_vdp(m), i));
        fprintf(stderr, "\nCRAM:");
        for (int i = 0; i < 64; i++) fprintf(stderr, "%s%03X", i % 16 ? " " : "\n  ", st.cram[i]);
        fprintf(stderr, "\nRAM palette:");
        for (int i = 0; i < 64; i++) fprintf(stderr, "%s%03X", i % 16 ? " " : "\n  ", rd16((uint16_t)(v_palette + 2 * i)));
        fprintf(stderr, "\n");
    }
    printf("%ld frames\n", native_frames());
    if (reqs_n) printf("%ld handshakes\n", handshakes);
    mdrt_free(m);
    return 0;
}
