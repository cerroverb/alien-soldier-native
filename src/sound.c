/* The 68k's side of the sound, the requests the game queues, and the driver, a sequencer in the
 * style of Sega's SMPS run once a frame from the vertical blank. Treasure's engine, the driver is
 * Gunstar Heroes' grown up (gunstars' src/sound.c was the template), with the Z80 playing the
 * drums and the voices from a mailbox in its RAM ($1F80-$1FFF) and the 68k writing the YM2612
 * and the PSG itself, a register at a time, with the Z80's bus held.
 *
 * Its RAM is $FFF800-$FFFBFF, the globals (v_snd*), then 24 tracks of $30 bytes (TR_*), the DAC
 * (FM 6 when it plays no sample), FM 1-6 and PSG 1-3 of the music, three FM and three PSG
 * effects, each taking over a music track's channel (TF_TAKEN on the music's), the special
 * effects' FM and PSG tracks ($FFFB40, $FFFB70), then the total levels as written ($FFFBE0). A
 * track is bytes, notes ($80 a rest, $81-$DF), durations ($00-$7F, times the track's divider),
 * and commands ($E0-$FF, SoundCommand). */
#include <string.h>
#include "game.h"

/* ---- RAM -------------------------------------------------------------------------------------- */
#define T_DAC           0xF840
#define T_FM1           0xF870
#define T_FM4           0xF900
#define T_PSG1          0xF990
#define T_PSG3          0xF9F0
#define T_SFX           0xFA20   /* FM effects at $FA20-$FA80, PSG at $FAB0-$FB10 */
#define T_SFX_FM2       0xFA50
#define T_SFX_PSG3      0xFB10
#define TRACK_SIZE      0x30
#define CLEAR_ALL       0x390    /* the bytes from $F800 a stop clears (to $FB8F) */
#define CLEAR_MUSIC     0x220    /* and a new song (to $FA1F, the music's tracks) */

/* a track */
#define TR_FLAGS        0x00
#define TR_CHANNEL      0x01     /* FM, 0-2, 4-6 (the YM2612's key-on value), PSG, $80, $A0, $C0, $E0 (noise) */
#define TR_DIVIDER      0x02     /* durations are times this */
#define TR_ENV_SCALE    0x03     /* the frequency envelope's values are times this */
#define TR_DATA         0x04     /* long, the next byte */
#define TR_TRANSPOSE    0x08
#define TR_VOLUME       0x09     /* attenuation, FM added to the carriers' total level, PSG 0-15 */
#define TR_ENVELOPE     0x0A     /* bit 7, modulation on, bits 0-6, the frequency envelope, from 1 */
#define TR_VOICE        0x0B     /* FM, the voice, PSG, the volume envelope, from 1 */
#define TR_VOL_POS      0x0C     /* the volume envelope's position */
#define TR_STACK        0x0D     /* the call stack's top, return addresses below it in the track */
#define TR_TIMER        0x0E     /* frames left of the note */
#define TR_DURATION     0x0F
#define TR_FREQ         0x10     /* word, FM block and number, the PSG period, the DAC track's note */
#define TR_FILL         0x12     /* frames until the note is cut (note fill) */
#define TR_FILL_START   0x13
#define TR_MOD_DATA     0x14     /* long, the modulation's parameters */
#define TR_MOD_WAIT     0x18
#define TR_MOD_SPEED    0x19
#define TR_MOD_DELTA    0x1A
#define TR_MOD_STEPS    0x1B
#define TR_MOD_SUM      0x1C     /* word */
#define TR_DETUNE       0x1E
#define TR_PAN_MODE     0x1F     /* the pan animation, 0 none, 1-3 */
#define TR_PAN_TABLE    0x20     /* (an effect's FM voices here instead, a long) */
#define TR_PAN_POS      0x21
#define TR_PAN_LIMIT    0x22
#define TR_PAN_RATE     0x23
#define TR_PAN_TIMER    0x24
#define TR_ALGORITHM    0x25     /* FM, the voice's feedback and algorithm, noise, its mode */
#define TR_ENV_POS      0x26     /* the frequency envelope's position */
#define TR_PAN          0x27     /* register $B4, pan, AMS, FMS */
#define TR_LOOPS        0x28     /* loop counters (command $F7) */

#define TF_PLAYING 0x80
#define TF_TIE     0x10          /* the next note continues this one (no key off and on) */
#define TF_TAKEN   0x04          /* an effect uses the channel */
#define TF_REST    0x02
#define TF_PAUSED  0x01          /* stopped by command $FF 1 */
#define TB_PLAYING 7
#define TB_TIE     4
#define TB_TAKEN   2
#define TB_REST    1
#define TB_PAUSED  0

/* ---- ROM -------------------------------------------------------------------------------------- */
#define DAC_SAMPLES     0x0824A2u    /* the DAC track's notes $81 and up, 8 bytes each for the Z80 */
#define PAN_TABLES      0x082884u    /* long pointers, the pan animations */
#define VOICE_SAMPLES   0x082DECu    /* requests $10-$3F, 8 bytes each for the Z80 */
#define SONG_FM_IDS     0x0830B0u    /* a song's DAC and FM tracks' channels */
#define SONG_PSG_IDS    0x0830B8u
#define MUSIC_OF        0x083196u    /* long pointers, the music track of a channel (by channel) */
#define EFFECT_OF       0x0831B6u    /* and its effect track */
#define FM_FREQS        0x083808u    /* a word for each of the 12 notes of an octave */
#define LFO_REGS        0x08398Cu    /* command $E9's four registers */
#define CARRIERS        0x083A86u    /* each algorithm's carrier operators (bits) */
#define VOICE_REGS      0x083AF2u    /* the registers a voice's bytes go to, after $B0 */
#define TL_REGS         0x083B06u
#define FM3_REGS        0x0827E8u    /* FM 3's special mode, its four operators' frequency registers */
#define FE_FREQS        0x083CC2u    /* command $FE's operator offsets */
#define SSG_REGS        0x083CE6u    /* command $FF 0's registers, in pairs */
#define Z80_PROGRAM     0x083E70u
#define Z80_PROGRAM_SIZE 0xC00
#define PSG_PERIODS     0x084C18u
#define FREQ_ENVELOPES  0x084CC8u
#define VOL_ENVELOPES   0x084D8Cu
#define SONGS           0x084E78u    /* long pointers, $81-$9F */
#define PRIORITIES      0x084EF4u    /* a byte for each sound $01-$FF ($FF, at once) */
#define EFFECTS         0x084FF2u    /* long pointers, $A0-$F8, then $40-$7F from +$174 */
#define SPECIALS        0x085156u    /* long pointers, $F9-$FC */
#define VOICE_SIZE      25

/* The Z80's mailbox. $1F2A, set while the Z80 writes the YM2612 itself (the 68k waits). The
 * sample it plays, $1FFD its state ($80 a voice, 1 a drum, 0 none), $1FFC the playing one's
 * priority (bits 6-7) and flags, $1FE6-$1FE9 and $1FFE the request, $1FFB its flags, $1FF9 and
 * $1FFA the pan of FM 6 (which the DAC shares) for a drum and a voice, $1FF8 a new pan. Two more
 * voices mix in slots at $1F80 and $1FA0 (+6, playing, +7, its flags). */
#define Z80_YM_BUSY     0x1F2A
#define Z80_SLOT_A      0x1F80
#define Z80_SLOT_B      0x1FA0
#define Z80_PAN_NEW     0x1FF8
#define Z80_PAN_DRUM    0x1FF9
#define Z80_PAN_VOICE   0x1FFA
#define Z80_FLAGS       0x1FFB
#define Z80_PLAYING     0x1FFC
#define Z80_STATE       0x1FFD
#define Z80_REQUEST     0x1FFE

static uint8_t flags(uint16_t t) { return rd8(t); }
static uint8_t channel(uint16_t t) { return rd8((uint16_t)(t + TR_CHANNEL)); }
static int is_psg(uint16_t t) { return channel(t) & 0x80; }
static void d2_b(uint8_t v) { reg_d2 = (reg_d2 & 0xFFFFFF00u) | v; }   /* move.b ...,d2 */
static int playing(uint16_t t) { return flags(t) & TF_PLAYING; }
static uint8_t tr8(uint16_t t, int field) { return rd8((uint16_t)(t + field)); }
static void tr8w(uint16_t t, int field, uint8_t v) { wr8((uint16_t)(t + field), v); }
static uint8_t next(uint32_t *data) { return bus_rd8((*data)++); }

/* A track from a table of long pointers the 68k indexes by its own offset (an entry that is not
 * work RAM names no track, 0) */
static uint16_t ram_ptr(uint32_t table, int32_t off)
{
    uint32_t p = rom32(table + (uint32_t)off);
    return is_ram(p) ? (uint16_t)p : 0;
}

static void sound_stop_all(void);
static void psg_volume(uint16_t t);

/* ---- the chips -------------------------------------------------------------------------------- */

/* the interrupts masked (move sr,-(sp), ori #$700,sr), the status register as it was */
static uint16_t mask_irq(void)
{
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(sr | 0x700);
    return sr;
}

static void z80_take(void)
{
    z80_busreq(0x100);
    while (z80_busreq_bset()) {}
}

static void z80_give(void) { z80_busreq(0); }

/* the Z80's bus, once the Z80 is not writing the YM2612 itself (the pause's, its time in its
 * caller's) */
static void z80_take_ym_untimed(void)
{
    for (;;) {
        z80_take();
        if (!z80_ram_read8(Z80_YM_BUSY)) return;
        z80_give();
        SoundDelay();
    }
}

/* the Z80's bus, once the Z80 is not writing the YM2612 itself, SoundYm1's and SoundYm2's head
 * charged by instruction around the accesses, each at its instruction's start as the oracle's
 * core makes them, `c` to move.w #$100 (the request), move.w, bset, bne.s to tst.b $A01F2A (its
 * read), while the Z80 is between a YM2612 address and its data, tst.b (an access to the Z80's
 * bus 1 more), beq.s to move.w #0 (the release), move.w, bsr.w, SoundDelay (its own), bra.s to
 * the request again, then tst.b, beq.s taken, to the first poll's read */
static void z80_take_ym(uint32_t c)
{
    cpu_charge_insn(c);
    for (;;) {
        z80_take();
        cpu_charge_insn(20 + 24 + 8);
        if (!z80_ram_read8(Z80_YM_BUSY)) break;
        cpu_charge_insn(17 + 8);
        z80_give();
        cpu_charge_insn(20 + 18);
        SoundDelay();
        cpu_charge_insn(10);
    }
    cpu_charge_insn(17 + 10 + 9);
}

/* $08367E. Sixteen nops, time for the Z80 */
void SoundDelay(void) {}

/* $0835B0. A register of the YM2612's first part (channels 0-2), the Z80's bus held for it, a
 * total level ($40-$4F) is kept in v_sndTotalLevels. */
void SoundYm1(uint8_t reg, uint8_t value)
{
    /* charged by instruction around the chip's accesses (the oracle, 18 or 38 or 70 to the bus
     * request, 12, 20, 32, 27 to the first poll, 17, 13, 4, 17, 13, 20, 16, an access to the Z80's
     * bus 1 more, out/cycles/ymtime.py), so the polls meet the busy flag when the oracle's do */
    uint32_t c = reg >= 0x50 ? 8 + 10 : reg < 0x40 ? 8 + 12 + 8 + 10 : 8 + 12 + 8 + 12 + 8 + 8 + 14;
    if (reg >= 0x40 && reg < 0x50) wr8((uint16_t)(v_sndTotalLevels + reg), value);
    z80_take_ym(c + 12);                                  /* to the request */
    while (ym_read8(0) & 0x80) {}
    cpu_charge_insn(8 + 13);                              /* bmi.s, the address's write */
    ym_write8(0, reg);
    cpu_charge_insn(4 + 9);                               /* nop, the second poll's read */
    while (ym_read8(0) & 0x80) {}
    cpu_charge_insn(8 + 13);                              /* bmi.s, the data's write */
    ym_write8(1, value);
    z80_give();                                           /* (the release at move.w #0's start) */
    cpu_charge_insn(20 + 16);
}

/* $083618. Of the second part (channels 4-6) */
void SoundYm2(uint8_t reg, uint8_t value)
{
    /* charged by instruction around the chip's accesses (the oracle, 18 or 38 or 70 to the bus
     * request, 12, 20, 32, 27 to the first poll, 17, 13, 4, 17, 13, 20, 16, an access to the Z80's
     * bus 1 more, out/cycles/ymtime.py), so the polls meet the busy flag when the oracle's do */
    uint32_t c = reg >= 0x50 ? 8 + 10 : reg < 0x40 ? 8 + 12 + 8 + 10 : 8 + 12 + 8 + 12 + 8 + 8 + 14;
    if (reg >= 0x40 && reg < 0x50) wr8((uint16_t)(v_sndTotalLevels + 0x10 + reg), value);
    z80_take_ym(c + 12);                                  /* to the request */
    while (ym_read8(0) & 0x80) {}
    cpu_charge_insn(8 + 13);                              /* bmi.s, the address's write */
    ym_write8(2, reg);
    cpu_charge_insn(4 + 9);                               /* nop, the second poll's read */
    while (ym_read8(0) & 0x80) {}
    cpu_charge_insn(8 + 13);                              /* bmi.s, the data's write */
    ym_write8(3, value);
    z80_give();                                           /* (the release at move.w #0's start) */
    cpu_charge_insn(20 + 16);
}

/* $0835A0 */
void SoundYm(uint8_t reg, uint8_t value) { SoundYm1(reg, value); }

/* $0835A4. A register of the track's channel, in the part it belongs to. */
void SoundYmChannel(uint16_t t, uint8_t reg, uint8_t value)
{
    /* by instruction (move.b d16(a5) 12, bclr #2,d2 12, bne.s, add.b 4, falls into SoundYm1, or
     * the add.b at $83616 before SoundYm2) */
    uint8_t ch = channel(t);
    d2_b(ch & ~4);
    if (ch & 4) { cpu_charge_insn(12 + 12 + 10 + 4); SoundYm2((uint8_t)(reg + (ch & ~4)), value); }
    else { cpu_charge_insn(12 + 12 + 8 + 4); SoundYm1((uint8_t)(reg + ch), value); }
}

/* $083596. The same, unless an effect has the channel. */
void SoundYmFree(uint16_t t, uint8_t reg, uint8_t value)
{
    if (flags(t) & TF_TAKEN) return;
    SoundYmChannel(t, reg, value);
}

/* $08357E. Key off, unless the note is tied or an effect has the channel. */
void SoundNoteOff(uint16_t t)
{
    if (flags(t) & (TF_TIE | TF_TAKEN)) return;
    SoundKeyOff(t);
}

/* $08358A */
void SoundKeyOff(uint16_t t) { SoundYm(0x28, channel(t)); }   /* (bra.w SoundYm) */

/* key on (all four operators), unless resting or the channel is taken */
static void key_on(uint16_t t)
{
    if (flags(t) & (TF_REST | TF_TAKEN)) return;
    SoundYm(0x28, channel(t) | 0xF0);                   /* (bra.w SoundYm) */
}

/* $08347C. Every FM channel keyed off, then every operator silent. */
void SoundKeyOffAll(void)
{
    for (int ch = 2; ch >= 0; ch--) {
        SoundYm1(0x28, (uint8_t)ch);
        SoundYm1(0x28, (uint8_t)(ch + 4));
    }
    SoundSilenceTl();
}

/* $083490. Every operator's total level at its quietest. */
void SoundSilenceTl(void)
{
    for (int ch = 2; ch >= 0; ch--) {
        uint8_t reg = (uint8_t)(0x40 + ch);
        for (int op = 0; op < 4; op++, reg += 4) {
            SoundYm1(reg, 0x7F);
            SoundYm2(reg, 0x7F);
        }
    }
    reg_d2 = 0xFFFF;                                 /* moveq #2, then dbf */
}

/* $083454. The track's channel silent, its operators' total levels and release rates at most. */
void SoundSilenceOps(uint16_t t)
{
    for (int op = 0; op < 4; op++) SoundYmChannel(t, (uint8_t)(0x40 + 4 * op), 0x7F);
    for (int op = 0; op < 4; op++) SoundYmChannel(t, (uint8_t)(0x80 + 4 * op), 0x0F);
}

/* $084BF0 */
void SoundPsgOff(uint16_t t) { psg_write(channel(t) | 0x1F); }

/* $084BEA. The PSG channel silent, unless an effect has it. */
void SoundPsgNoteOff(uint16_t t)
{
    if (flags(t) & TF_TAKEN) return;
    SoundPsgOff(t);
}

static void psg_silence(void)
{
    psg_write(0x9F);
    psg_write(0xBF);
    psg_write(0xDF);
    psg_write(0xFF);
}

/* $084B98. The PSG channel's volume (0 loudest, 15 silent), unless it rests or is taken, a
 * tied note with a note fill keeps quiet once the fill ran out. */
void SoundPsgSetVolume(uint16_t t, uint8_t volume)
{
    /* charged by instruction (the 68000's times), the median was 114 */
    uint8_t f = flags(t);
    if (f & TF_REST) { cpu_charge_insn(12 + 10 + 16); return; }
    if (f & TF_TAKEN) { cpu_charge_insn(12 + 8 + 12 + 10 + 16); return; }
    uint32_t c = 12 + 8 + 12 + 8 + 12;
    if (!(f & TF_TIE)) c += 8;
    else if (!tr8(t, TR_FILL_START)) c += 10 + 12 + 10;
    else if (tr8(t, TR_FILL)) c += 10 + 12 + 8 + 12 + 10;
    else { cpu_charge_insn(c + 10 + 12 + 8 + 12 + 8 + 16); return; }
    cpu_charge_insn(c + 12 + 8 + 16 + 16);
    psg_write((uint8_t)((volume | channel(t)) + 0x10));
}

/* the Z80's sample state (1FFD), with it, FM 6's pan (TR_PAN) handed to the Z80 */
static uint8_t z80_pan(uint16_t t)
{
    /* charged by instruction, each Z80 access at its instruction's start (the request at move.w
     * #$100's, the state's read at move.b's, the pan's write at its move.b's, the release at
     * move.w #0's) */
    cpu_charge_insn(14 + 20);
    uint16_t sr = mask_irq();
    z80_take();
    cpu_charge_insn(20 + 24 + 8);
    uint8_t busy = z80_ram_read8(Z80_STATE);
    cpu_charge_insn(17);
    if (busy) { cpu_charge_insn(12); z80_ram_write8(Z80_PAN_NEW, tr8(t, TR_PAN)); cpu_charge_insn(25); }
    else cpu_charge_insn(10);
    z80_give();
    cpu_charge_insn(20 + 16 + 4);
    cpu_set_sr(sr);
    return busy;
}

/* $08289A. The pan (register $B4), unless taken. FM 6 is the DAC's channel, while the Z80 plays
 * a sample the pan goes to the Z80 instead (the track's own, from TR_PAN). */
void SoundWritePan(uint16_t t, uint8_t pan)
{
    /* charged by instruction (the 68000's times, SoundYmChannel's its own), 38 taken, 88 to the
     * channel's write, FM 6 through the Z80 (z80_pan), the median was 90 */
    if (flags(t) & TF_TAKEN) { cpu_charge_insn(12 + 10 + 16); return; }
    if (channel(t) == 6) {
        cpu_charge_insn(12 + 8 + 16 + 12 + 14 + 12);
        if (z80_pan(t)) { cpu_charge_insn(10 + 16); return; }   /* (the 68k compares a5 with $40 too, never) */
        cpu_charge_insn(8 + 8 + 18);
    } else cpu_charge_insn(12 + 8 + 16 + 10 + 8 + 18);
    SoundYmChannel(t, 0xB4, pan);
    cpu_charge_insn(16);
}

/* ---- the driver's state ----------------------------------------------------------------------- */

/* The Z80's program into its RAM and the Z80 started (also request 0), then every sound
 * stopped. */
static void z80_load(void)
{
    uint16_t sr = mask_irq();
    z80_take();
    for (uint16_t i = 0; i < Z80_PROGRAM_SIZE; i++) z80_ram_write8(i, rom8(Z80_PROGRAM + i));
    z80_reset(0);
    z80_reset(0x100);                /* (sixteen nops apart) */
    z80_give();
    cpu_set_sr(sr);
    sound_stop_all();
}

/* $082328 */
void SoundInit(void) { z80_load(); }

/* Every sound stopped, the driver's RAM cleared, every FM channel keyed off and silent, the PSG
 * silent (request 4). */
static void sound_stop_all(void)
{
    SoundYm1(0x27, 0);
    memset(&ram[v_sndPriority], 0, CLEAR_ALL);
    wr8(v_sndRequest, 0xFF);
    SoundKeyOffAll();
    psg_silence();
}

/* $082A8A */
void SoundCmdStop(void) { sound_stop_all(); }

/* $0834D2. The globals and the music's tracks cleared, the effect's priority kept. */
void SoundClearMusic(void)
{
    SoundYm1(0x27, 0);
    uint8_t priority = rd8(v_sndPriority);
    memset(&ram[v_sndPriority], 0, CLEAR_MUSIC);
    wr8(v_sndPriority, priority);
    wr8(v_sndRequest, 0xFF);
}

/* ---- the frame -------------------------------------------------------------------------------- */

/* $000BD4. Each vertical blank, a sound the game asked for after a delay goes into the queue
 * (v_soundNext, after v_soundDelay frames), then the driver runs, unless it is still running
 * from the vertical blank this one interrupted (v_soundBusy). */
void UpdateSound(void)
{
    uint16_t delay = rd16(v_soundDelay);
    if (delay) wr16(v_soundDelay, (uint16_t)(delay - 1));
    else {
        uint8_t id = rd8(v_soundNext);
        if (id && QueueSound(id)) wr8(v_soundNext, 0);
    }
    if (rd8(v_soundBusy)) return;
    wr8(v_soundBusy, 1);
    SoundDriver();
    wr8(v_soundBusy, 0);
}

/* $0034EE. A sound into the first free slot of the queue (one holding the same sound counts as
 * free), 0 when the four are taken. */
int QueueSound(uint8_t id)
{
    /* by instruction, a taken slot tst.b and cmp.b abs.w 12 each, bpl.w 12, bne.w 10 (46), a
     * free one tst.b 12, bpl.w 10, move.b 12, rts 16 (50), the same sound 76, none clr.b 4 and
     * rts 16 */
    for (int i = 0; i < 4; i++) {
        uint8_t slot = rd8((uint16_t)(v_soundQueue + i));
        if (!(slot & 0x80) || slot == id) {
            cpu_charge_insn(46 * i + (slot & 0x80 ? 76 : 50));
            wr8((uint16_t)(v_soundQueue + i), id);
            return id != 0;
        }
    }
    cpu_charge_insn(46 * 4 + 4 + 16);
    return 0;
}

/* $0034DA. QueueSound, unless bit 1 of $FFFF39 is set (then Z clear, as btst left it). */
int QueueSoundUnless1(uint8_t id)
{
    /* by instruction (btst #,abs.w 16, beq.s 10 into QueueSound, or 8 and rts 16) */
    if (rd8(0xFF39) & 0x02) { cpu_charge_insn(16 + 8 + 16); return 1; }
    cpu_charge_insn(16 + 10);
    return QueueSound(id);
}

/* $0034E4. QueueSound, unless bit 2 of $FFFF39 is set. */
int QueueSoundUnless2(uint8_t id)
{
    /* by instruction, as QueueSoundUnless1 */
    if (rd8(0xFF39) & 0x04) { cpu_charge_insn(16 + 8 + 16); return 1; }
    cpu_charge_insn(16 + 10);
    return QueueSound(id);
}

static void sound_pause(void);

/* $082324. A frame of sound, the pause, the music lowered or restored, the tempo, the fade out,
 * the sound asked for, then every playing track, the music's, the effects', the special
 * effects'. */
void SoundDriver(void)
{
    /* charged by instruction (the 68000's times, adda.w #$30,a5 12, the tracks' jsr 18, the
     * callees' time theirs), the median was 1,136. A song's start and a stop on the DAC track
     * unwind the driver, the part run is charged. Its own time is paid before each call (PAY), so
     * that the callees' YM2612 writes and Z80 bus requests fall when the oracle's do */
    uint32_t c = 10 + 16 + 12;
#define PAY() (cpu_charge_insn(c), c = 0)
    wr8(v_sndGroup, 0);
    if (rd8(v_soundPause)) {
        cpu_charge_insn(c + 10 + 16 + 12 + 12 + 10);      /* (the pause's switch, its Z80 waits are the HAL's) */
        sound_pause();
        return;
    }
    c += 12 + 18;
    PAY(); SoundDuck();
    c += 18;
    PAY(); SoundTempo();
    c += 18;
    PAY(); SoundFadeOut();
    c += 16;
    if (rd32(v_soundQueue)) { c += 8 + 18; PAY(); SoundTakeRequests(); } else c += 10;
    c += 18;
    PAY();
    if (SoundPlayRequest()) { cpu_charge_insn(c); return; }   /* a song started, its tracks begin next frame */
    uint16_t t = T_DAC;
    c += 8 + 8;
    if (playing(t)) {
        c += 8 + 18;
        PAY();
        if (SoundDacTrack(t)) { cpu_charge_insn(c); return; }   /* (a stop on the DAC track ends the frame) */
    } else c += 10;
    wr8(v_sndDacPlayed, 0);
    c += 16 + 4;
    for (int i = 0; i < 6; i++) { t += TRACK_SIZE; c += 12 + 8; if (playing(t)) { c += 8 + 18; PAY(); SoundFmTrack(t); } else c += 10; c += i < 5 ? 10 : 14; }
    c += 4;
    for (int i = 0; i < 3; i++) { t += TRACK_SIZE; c += 12 + 8; if (playing(t)) { c += 8 + 18; PAY(); SoundPsgTrack(t); } else c += 10; c += i < 2 ? 10 : 14; }
    wr8(v_sndGroup, 0x80);
    c += 16 + 4;
    for (int i = 0; i < 3; i++) { t += TRACK_SIZE; c += 12 + 8; if (playing(t)) { c += 8 + 18; PAY(); SoundFmTrack(t); } else c += 10; c += i < 2 ? 10 : 14; }
    c += 4;
    for (int i = 0; i < 3; i++) { t += TRACK_SIZE; c += 12 + 8; if (playing(t)) { c += 8 + 18; PAY(); SoundPsgTrack(t); } else c += 10; c += i < 2 ? 10 : 14; }
    wr8(v_sndGroup, 0x40);
    c += 16 + 4;
    for (int i = 0; i < 2; i++) {
        t += TRACK_SIZE;
        c += 12 + 8;
        if (!playing(t)) { c += 10 + (i < 1 ? 10 : 14); continue; }
        c += 8 + 12;                                      /* (the two extra tracks, never ran, from the listing) */
        if (is_psg(t)) { c += 10 + 18; PAY(); SoundPsgTrack(t); }
        else { c += 8 + 18; PAY(); SoundFmTrack(t); c += 10; }   /* (bra.s after the return) */
        c += i < 1 ? 10 : 14;
    }
    cpu_charge_insn(c + 16);
#undef PAY
}

/* The pause (v_soundPause 1, then $FF while it lasts), every operator silent, the total levels
 * kept to come back, the PSG silent. The resume ($80), the total levels written again. */
static void sound_pause(void)
{
    uint8_t p = rd8(v_soundPause);
    if (p == 0xFF) return;
    if (!(p & 0x80)) {
        wr8(v_soundPause, 0xFF);
        uint16_t sr = mask_irq();
        z80_take_ym_untimed();                       /* (held until the first write gives it back) */
        cpu_set_sr(sr);
        uint8_t levels[32];
        memcpy(levels, &ram[v_sndTotalLevels + 0x40], sizeof levels);
        SoundSilenceTl();
        memcpy(&ram[v_sndTotalLevels + 0x40], levels, sizeof levels);
        psg_silence();
        return;
    }
    wr8(v_soundPause, 0);
    uint16_t sr = mask_irq();
    z80_give();
    cpu_set_sr(sr);
    for (int ch = 2; ch >= 0; ch--) {
        uint8_t reg = (uint8_t)(0x40 + ch);
        for (int op = 0; op < 4; op++, reg += 4) {
            SoundYm1(reg, rd8((uint16_t)(v_sndTotalLevels + reg)));
            SoundYm2(reg, rd8((uint16_t)(v_sndTotalLevels + 0x10 + reg)));
        }
    }
    reg_d2 = 0xFFFF;                                 /* moveq #2, then dbf */
}

/* $08342A. Every v_sndTempo frames, every note of the music's ten tracks lasts a frame more. */
void SoundTempo(void)
{
    /* charged by instruction (the 68000's times), the median was 62, no tempo 38 */
    if (!rd8(v_sndTempo)) { cpu_charge_insn(12 + 10 + 16); return; }
    wr8(v_sndTempoCount, (uint8_t)(rd8(v_sndTempoCount) - 1));
    if (rd8(v_sndTempoCount)) { cpu_charge_insn(12 + 8 + 16 + 10 + 16); return; }
    wr8(v_sndTempoCount, rd8(v_sndTempo));
    uint32_t c = 12 + 8 + 16 + 8 + 20 + 8 + 4 + 4;
    uint16_t t = T_DAC;
    for (int i = 0; i < 10; i++, t += TRACK_SIZE) {
        c += 8 + 8 + (i < 9 ? 10 : 14);
        if (playing(t)) { c += 8 + 16; tr8w(t, TR_TIMER, (uint8_t)(tr8(t, TR_TIMER) + 1)); } else c += 10;
    }
    cpu_charge_insn(c + 16);
}

/* $082A7E. Request 1, the music fades out over 40 steps, 3 frames apart, the DAC stops. */
void SoundCmdFadeOut(void)
{
    wr8(v_sndFadeDelay, 3);
    wr8(v_sndFadeSteps, 0x28);
    wr8(T_DAC, 0);
}

/* $0833BC. The fade out, every 3 frames, the music's FM and PSG a step quieter, tracks that
 * reach silence stop, after the last step, everything stops. */
void SoundFadeOut(void)
{
    /* charged by instruction (the 68000's times, the callees' time theirs), the median, 42, was
     * the no-fade path, a fade's step is several hundred (rush0's frame 935, 924 on the oracle) */
    if (!rd8(v_sndFadeSteps)) { cpu_charge_insn(4 + 12 + 10 + 16); return; }
    if (rd8(v_sndFadeDelay)) {
        cpu_charge_insn(4 + 12 + 8 + 12 + 8 + 16 + 16);
        wr8(v_sndFadeDelay, (uint8_t)(rd8(v_sndFadeDelay) - 1));
        return;
    }
    wr8(v_sndFadeSteps, (uint8_t)(rd8(v_sndFadeSteps) - 1));
    if (!rd8(v_sndFadeSteps)) {
        /* the stop, SoundYm's call, the $E4 longs cleared, SoundKeyOffAll's call, the branch on to
         * the PSG's silence (that part's time, sound_stop_all's callees') */
        cpu_charge_insn(4 + 12 + 8 + 12 + 10 + 16 + 10 + 4 + 4 + 18 + 8 + 8 + 0xE4 * (20 + 10) - 10 + 14 + 16 + 18 + 10);
        sound_stop_all();
        return;
    }
    wr8(v_sndFadeDelay, 3);
    uint32_t c = 4 + 12 + 8 + 12 + 10 + 16 + 12 + 16 + 8 + 4;
    uint16_t t = T_FM1;
    for (int i = 0; i < 6; i++, t += TRACK_SIZE) {
        uint32_t next = 12 + (i < 5 ? 10 : 14);           /* adda.w, dbf (after the call) */
        c += 8;                                           /* tst.b */
        if (!playing(t)) { c += 10 + next; continue; }
        tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) + 1));
        c += 8 + 16;
        if (tr8(t, TR_VOLUME) & 0x80) { c += 8 + 16 + 10 + next; clr8(t, TB_PLAYING); }
        else { cpu_charge_insn(c + 10 + 18); c = next; SoundFmVolume(t); }
    }
    c += 4;
    for (int i = 0; i < 3; i++, t += TRACK_SIZE) {
        uint32_t next = 12 + (i < 2 ? 10 : 14);
        c += 8;
        if (!playing(t)) { c += 10 + next; continue; }
        tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) + 1));
        c += 8 + 16 + 16;
        if (tr8(t, TR_VOLUME) >= 0x10) { c += 8 + 16 + 10 + next; clr8(t, TB_PLAYING); }
        else { cpu_charge_insn(c + 10 + 12 + 18); c = next; SoundPsgSetVolume(t, tr8(t, TR_VOLUME)); }
    }
    cpu_charge_insn(c + 16);
}

/* the music's FM and PSG tracks quieter by v_sndDuckFm and v_sndDuckPsg (an FM track whose
 * volume went past 127, a PSG one past 15, is not written) */
static void duck_lower(void)
{
    uint8_t step = rd8(v_sndDuckFm);
    uint16_t t = T_FM1;
    for (int i = 0; i < 6; i++, t += TRACK_SIZE) {
        if (!playing(t)) continue;
        tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) + step));
        if (!(tr8(t, TR_VOLUME) & 0x80)) SoundFmVolume(t);
    }
    step = rd8(v_sndDuckPsg);
    for (int i = 0; i < 3; i++, t += TRACK_SIZE) {
        if (!playing(t)) continue;
        tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) + step));
        if (tr8(t, TR_VOLUME) < 0x10) SoundPsgSetVolume(t, tr8(t, TR_VOLUME));
    }
}

/* and louder again by as much, the steps forgotten */
static void duck_restore(void)
{
    uint8_t step = rd8(v_sndDuckFm);
    uint16_t t = T_FM1;
    for (int i = 0; i < 6; i++, t += TRACK_SIZE) {
        if (!playing(t)) continue;
        tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) - step));
        SoundFmVolume(t);
    }
    step = rd8(v_sndDuckPsg);
    for (int i = 0; i < 3; i++, t += TRACK_SIZE) {
        if (!playing(t)) continue;
        tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) - step));
        SoundPsgSetVolume(t, tr8(t, TR_VOLUME));
    }
    wr8(v_sndDuckFm, 0);
    wr8(v_sndDuckPsg, 0);
}

/* the Z80's playing sample's flags */
static uint8_t z80_playing(void)
{
    uint16_t sr = mask_irq();
    z80_take();
    uint8_t v = z80_ram_read8(Z80_PLAYING);
    z80_give();
    cpu_set_sr(sr);
    return v;
}

/* $0836A0. The music lowered and restored, by the commands $FF 3 and $FF 4 (v_sndDuck), or
 * under a voice that asks for it (v_sndVoiceDuck 1, from its flags' bit 5), once the Z80 plays
 * it (bit 5 of $1FFC) the music is lowered (by $0A and 2 when no steps were given), and
 * restored when it stops. */
void SoundDuck(void)
{
    if (rd8(v_sndVoiceDuck) != 2) {
        uint8_t d = rd8(v_sndDuck);
        if (d & 0x80) {
            wr8(v_sndDuck, 0);
            duck_restore();
            return;
        }
        if (d == 1) {
            wr8(v_sndDuck, 2);
            duck_lower();
            return;
        }
    }
    if (rd8(v_sndDuck) == 2) return;
    uint8_t v = rd8(v_sndVoiceDuck);
    if (!v) return;
    if (v == 1) {
        if (!(z80_playing() & 0x20)) return;
        wr8(v_sndVoiceDuck, 2);
        if (!(rd8(v_sndDuckFm) | rd8(v_sndDuckPsg))) {
            wr8(v_sndDuckFm, 0x0A);
            wr8(v_sndDuckPsg, 2);
        }
        duck_lower();
        return;
    }
    if (z80_playing() & 0x20) return;
    wr8(v_sndVoiceDuck, 0);
    duck_restore();
}

/* ---- the requests ----------------------------------------------------------------------------- */

/* $0829AA. The queue's sounds taken, its slots cleared, the one of the highest priority (that of
 * the playing effect counts, bit 7 aside) becomes the request, one of priority $FF at once, the
 * slots after it holding another such left for later. */
void SoundTakeRequests(void)
{
    /* by instruction, lea 8 twice, move.b abs.w 12, moveq 4, a slot move.b -(a1) 10, move.b 4,
     * clr.b (a1) 12, subq.b 4, bcs.s, a sound andi.w 8, move.b (d8,a0,d0.w) 14, cmpi.b 8,
     * beq.w, the priorities' moves and ands 28, bcs.s, move.b 4 and move.b abs.w 12, dbf 10,
     * the last 14, tst.b 4, bmi.s, move.b abs.w 12, rts 16 */
    uint32_t c = 8 + 8 + 12 + 4;
    uint8_t best = rd8(v_sndPriority);
    uint16_t slot = (uint16_t)(v_soundQueue + 4);
    for (int i = 3; i >= 0; i--) {
        slot--;
        uint8_t id = rd8(slot);
        wr8(slot, 0);
        c += 10 + 4 + 12 + 4 + (i ? 10 : 14);
        if (!id) { c += 10; continue; }
        c += 8 + 8 + 14 + 8;
        uint8_t prio = rom8(PRIORITIES + (uint8_t)(id - 1));
        d2_b(prio);
        if (prio == 0xFF) {
            c += 10 + 12 + 10;                   /* beq.w, move.b, bra.s (to the same dbf) */
            wr8(v_sndRequest, id);
            while (i-- > 0) {
                slot--;
                uint8_t other = rd8(slot);
                c += 10 + 4 + (i ? 10 : 14);
                if (other) {
                    uint8_t p = rom8(PRIORITIES + (uint8_t)(other - 1));
                    d2_b(p);
                    c += 8 + 8 + 14 + 8;
                    if (p == 0xFF) { c += 10; continue; }
                    c += 12;
                } else c += 10;
                c += 12;
                wr8(slot, 0);
            }
            cpu_charge_insn(c + 16);
            return;
        }
        c += 12 + 28;
        if ((prio & 0x7F) < (best & 0x7F)) { c += 10; continue; }
        c += 8 + 4 + 12;
        best = prio;
        wr8(v_sndRequest, id);
    }
    c += 4;
    if (!(best & 0x80)) { c += 8 + 12; wr8(v_sndPriority, best); }
    else c += 10;
    cpu_charge_insn(c + 16);
}

/* $082A82, $082A86, requests 2 and 3 */
void SoundCmdStopEffects(void) { SoundStopEffects(); }
void SoundCmdStopSpecial(void) { SoundStopSpecial(); }

static int start_song(uint8_t id);
static void start_effect(uint32_t ptr);
static void start_special(uint32_t ptr);
static void play_voice(uint8_t id);

/* $082A1A. The request, 0 the Z80's program again, 1-4 commands, $10-$3E a voice, $40-$7F and
 * $A0-$F8 effects, $81-$9F songs, $F9-$FC special effects. Returns 1 when a song started (the
 * 68k leaves the driver's frame there). */
int SoundPlayRequest(void)
{
    uint8_t id = rd8(v_sndRequest);
    wr8(v_sndRequest, 0xFF);
    if (!id) {
        z80_load();
        return 0;
    }
    if (id == 0xFF) return 0;
    if (id < 0x10) {
        switch (id) {
        case 1: SoundCmdFadeOut(); break;
        case 2: SoundCmdStopEffects(); break;
        case 3: SoundCmdStopSpecial(); break;
        case 4: SoundCmdStop(); break;
        }
        return 0;
    }
    if (id < 0x40) {
        if (id < 0x3F) play_voice(id);
        return 0;
    }
    if (id < 0x81) {
        if (id < 0x80) start_effect(rom32(EFFECTS + 4u * (id + 0x1Du)));
        return 0;
    }
    if (id < 0xA0) return start_song(id);
    if (id < 0xF9) {
        start_effect(rom32(EFFECTS + 4u * (id - 0xA0u)));
        return 0;
    }
    if (id < 0xFD) start_special(rom32(SPECIALS + 4u * (id - 0xF9u)));
    return 0;
}

/* $082DC2. A voice sample's first four bytes, its descriptor's word 0 is its bank (times 256),
 * bytes 2 and 3 its offset there (low byte first) */
uint8_t SoundSampleHeader(uint32_t desc, uint8_t *b1, uint8_t *b2, uint8_t *b3)
{
    uint32_t bank = (uint32_t)rom16(desc) << 8;
    uint16_t off = (uint16_t)((rom8(desc + 3) << 8 | rom8(desc + 2)) & 0x7FFF);
    uint32_t p = bank + off;
    uint8_t b0 = bus_rd8(p);
    *b1 = bus_rd8(p + 1);
    *b2 = bus_rd8(p + 2);
    *b3 = bus_rd8(p + 3);
    d2_b(b0);
    return b0;
}

/* a voice that asks for the music lowered (its flags' bit 5), when none is playing that did */
static void voice_duck(uint32_t desc, uint8_t was)
{
    if (!(rom8(desc + 5) & 0x20) || (was & 0x20) || rd8(v_sndVoiceDuck) == 2) return;
    wr8(v_sndVoiceDuck, 1);
}

/* a voice into one of the Z80's mixing slots ($1F80 or $1FA0), with the first four bytes of its
 * sample, `was` the Z80's playing flags (bit 0, it mixes already, else it is asked to) */
static void voice_slot(uint32_t desc, uint16_t slot, uint8_t was)
{
    uint8_t h1, h2, h3, h0 = SoundSampleHeader(desc, &h1, &h2, &h3);
    uint16_t sr = mask_irq();
    z80_take();
    if (!(was & 1)) {
        z80_ram_write8(Z80_REQUEST, 0x80);
        z80_ram_write8(Z80_STATE, 0x80);
    }
    z80_ram_write8((uint16_t)(slot + 6), 0x80);
    z80_ram_write8(slot, rom8(desc));
    z80_ram_write8((uint16_t)(slot + 1), rom8(desc + 1));
    z80_ram_write8((uint16_t)(slot + 2), h0);
    z80_ram_write8((uint16_t)(slot + 3), h1);
    z80_ram_write8((uint16_t)(slot + 4), h2);
    z80_ram_write8((uint16_t)(slot + 5), h3);
    z80_ram_write8(Z80_FLAGS, rom8(desc + 5));
    z80_ram_write8((uint16_t)(slot + 7), rom8(desc + 5));
    z80_ram_write8(Z80_PAN_VOICE, 0xC0);
    z80_give();
    cpu_set_sr(sr);
    voice_duck(desc, was);
}

/* Requests $10-$3E, a voice (8 bytes at VOICE_SAMPLES, bits 6-7 of byte 5 its priority, bit 0
 * that it mixes with another, in the Z80's slots, byte 6's bits 6-7 the slot it wants). Played
 * when its priority is not below the playing ones'. */
static void play_voice(uint8_t id)
{
    cpu_charge(973);                                      /* a voice's start (the oracle, 592 + 6,808 master clocks, the Z80's bus taken twice) */
    uint32_t desc = VOICE_SAMPLES + 8u * (uint8_t)(id - 0x10);
    uint8_t prio = rom8(desc + 5) & 0xC0;
    if (!(rom8(desc + 5) & 1)) {
        uint16_t sr = mask_irq();
        z80_take();
        uint8_t was = z80_ram_read8(Z80_PLAYING);
        uint8_t a = z80_ram_read8(Z80_SLOT_A + 7);
        uint8_t b = z80_ram_read8(Z80_SLOT_B + 7);
        z80_give();
        cpu_set_sr(sr);
        d2_b(was & 1 ? a & 0xC0 : a);
        if (was & 1) {
            if (prio < (a & 0xC0) || prio < (b & 0xC0)) return;
        } else if (prio < (was & 0xC0)) return;
        sr = mask_irq();
        z80_take();
        z80_ram_write8(Z80_STATE, 0x80);
        z80_ram_write8(0x1FE8, rom8(desc));
        z80_ram_write8(0x1FE9, rom8(desc + 1));
        z80_ram_write8(0x1FE6, rom8(desc + 2));
        z80_ram_write8(0x1FE7, rom8(desc + 3));
        z80_ram_write8(Z80_REQUEST, rom8(desc + 4));
        z80_ram_write8(Z80_FLAGS, rom8(desc + 5));
        z80_ram_write8(Z80_PAN_VOICE, rom8(desc + 6));
        z80_give();
        cpu_set_sr(sr);
        voice_duck(desc, was);
        return;
    }
    uint16_t sr = mask_irq();
    z80_take();
    uint8_t was = z80_ram_read8(Z80_PLAYING);
    uint8_t a = z80_ram_read8(Z80_SLOT_A + 7);
    uint8_t b = z80_ram_read8(Z80_SLOT_B + 7);
    uint8_t a_on = z80_ram_read8(Z80_SLOT_A + 6);
    uint8_t b_on = z80_ram_read8(Z80_SLOT_B + 6);
    z80_give();
    cpu_set_sr(sr);
    d2_b(a);
    if (!(was & 1) && prio < (was & 0xC0)) return;
    a &= 0xC0;
    d2_b(a);
    b &= 0xC0;
    uint8_t want = rom8(desc + 6) & 0xC0;
    int slot_a;
    if (want == 0x80) {
        if (prio < a) return;
        slot_a = 1;
    } else if (want == 0x40) {
        if (prio < b) return;
        slot_a = 0;
    } else if (!a_on) slot_a = 1;
    else if (!b_on) slot_a = 0;
    else if (rd8(v_sndVoiceSlot) & 1) {
        if (prio >= b) slot_a = 0;
        else if (prio >= a) slot_a = 1;
        else return;
    } else {
        if (prio >= a) slot_a = 1;
        else if (prio >= b) slot_a = 0;
        else return;
    }
    if (slot_a) set8(v_sndVoiceSlot, 0);
    else clr8(v_sndVoiceSlot, 0);
    voice_slot(desc, slot_a ? Z80_SLOT_A : Z80_SLOT_B, was);
}

/* Requests $81-$9F, a song. The effects stop, the music's RAM is cleared, then its header, the
 * voices (a word offset), the counts of DAC/FM and PSG tracks, the divider, the tempo, each
 * track's data (a word offset) and its transpose and volume (PSG, and the envelopes). Channels
 * the effects hold stay theirs, every channel keyed off. */
static int start_song(uint8_t id)
{
    SoundStopEffects();
    SoundStopSpecial();
    SoundClearMusic();
    uint32_t head = rom32(SONGS + 4u * (uint8_t)(id - 0x81));
    wr32(v_sndVoices, head + bus_rd16(head));
    wr8(v_sndTempo, bus_rd8(head + 5));
    wr8(v_sndTempoCount, bus_rd8(head + 5));
    uint32_t p = head + 6;
    /* (the 68k sets the PSG loop's divider in the FM part's, every song has a DAC track) */
    uint8_t divider = bus_rd8(head + 4);
    uint8_t n = bus_rd8(head + 2);
    uint16_t t = T_DAC;
    for (int i = 0; i < n; i++, t += TRACK_SIZE) {
        wr8(t, TF_PLAYING);
        tr8w(t, TR_CHANNEL, rom8(SONG_FM_IDS + (uint32_t)i));
        tr8w(t, TR_DIVIDER, divider);
        tr8w(t, TR_STACK, TRACK_SIZE);
        tr8w(t, TR_PAN, 0xC0);
        tr8w(t, TR_TIMER, 1);
        wr32((uint16_t)(t + TR_DATA), head + bus_rd16(p));
        wr16((uint16_t)(t + TR_TRANSPOSE), bus_rd16(p + 2));
        p += 4;
    }
    n = bus_rd8(head + 3);
    t = T_PSG1;
    for (int i = 0; i < n; i++, t += TRACK_SIZE) {
        wr8(t, TF_PLAYING);
        tr8w(t, TR_CHANNEL, rom8(SONG_PSG_IDS + (uint32_t)i));
        tr8w(t, TR_DIVIDER, divider);
        tr8w(t, TR_STACK, TRACK_SIZE);
        tr8w(t, TR_TIMER, 1);
        wr32((uint16_t)(t + TR_DATA), head + bus_rd16(p));
        wr16((uint16_t)(t + TR_TRANSPOSE), bus_rd16(p + 2));
        tr8w(t, TR_ENVELOPE, bus_rd8(p + 4));
        tr8w(t, TR_VOICE, bus_rd8(p + 5));
        p += 6;
    }
    t = T_SFX;
    for (int i = 0; i < 6; i++, t += TRACK_SIZE) {
        if (!playing(t)) continue;
        uint8_t ch = channel(t);
        uint16_t m = ram_ptr(MUSIC_OF, ch & 0x80 ? ch >> 3 : (uint8_t)((ch - 2) << 2));
        if (m) set8(m, TB_TAKEN);
    }
    if (rd16(v_sndSpecialFm) & 0x8000) set8(T_FM4, TB_TAKEN);
    if (rd16(v_sndSpecialPsg) & 0x8000) set8(T_PSG3, TB_TAKEN);
    t = T_FM1;
    for (int i = 0; i < 6; i++, t += TRACK_SIZE) SoundNoteOff(t);
    for (int i = 0; i < 3; i++, t += TRACK_SIZE) SoundPsgNoteOff(t);
    if (!bit8(T_PSG3, TB_TAKEN)) psg_write(0xFF);
    return 1;
}

/* An effect, its header (the voices, the divider, the count of tracks), then per track its flags
 * and channel, data, transpose and volume. Each takes its channel's music track (TF_TAKEN), a
 * noise effect on PSG 3 silences it. */
static void start_effect(uint32_t ptr)
{
    uint32_t voices = ptr + bus_rd16(ptr);
    uint8_t divider = bus_rd8(ptr + 2);
    uint8_t n = bus_rd8(ptr + 3);
    uint32_t p = ptr + 4;
    cpu_charge(236);                                      /* an effect's start (the oracle, 592 + 1,650 master clocks, 4,880 a channel) */
    do {
        cpu_charge(697);
        uint8_t ch = bus_rd8(p + 1);
        int32_t off = ch & 0x80 ? ch >> 3 : (int16_t)((ch - 2) * 4);
        uint16_t m = ram_ptr(MUSIC_OF, off);
        if (m) set8(m, TB_TAKEN);
        if (ch == 0xC0) {
            psg_write(ch | 0x1F);
            psg_write((ch | 0x1F) ^ 0x20);
        }
        uint16_t t = ram_ptr(EFFECT_OF, off);
        if (t) {
            memset(&ram[t], 0, TRACK_SIZE);
            wr32((uint16_t)(t + TR_PAN_TABLE), voices);
            wr16(t, bus_rd16(p));
            tr8w(t, TR_DIVIDER, divider);
            wr32((uint16_t)(t + TR_DATA), ptr + bus_rd16(p + 2));
            wr16((uint16_t)(t + TR_TRANSPOSE), bus_rd16(p + 4));
            tr8w(t, TR_TIMER, 1);
            tr8w(t, TR_STACK, TRACK_SIZE);
            if (!(ch & 0x80)) tr8w(t, TR_PAN, 0xC0);
        }
        p += 6;
    } while (--n);
    if (playing(T_SFX_FM2)) set8(v_sndSpecialFm, TB_TAKEN);
    if (playing(T_SFX_PSG3)) set8(v_sndSpecialPsg, TB_TAKEN);
}

/* $F9-$FC, a special effect, on its own two tracks (FM over FM 4, PSG over PSG 3), held back
 * while an effect has the channel. */
static void start_special(uint32_t ptr)
{
    wr32(v_sndSpecialVoices, ptr + bus_rd16(ptr));
    uint8_t divider = bus_rd8(ptr + 2);
    uint8_t n = bus_rd8(ptr + 3);
    uint32_t p = ptr + 4;
    uint8_t ch;
    do {
        ch = bus_rd8(p + 1);
        uint16_t t;
        if (!(ch & 0x80)) {
            set8(T_FM4, TB_TAKEN);
            t = v_sndSpecialFm;
        } else {
            set8(T_PSG3, TB_TAKEN);
            t = v_sndSpecialPsg;
        }
        memset(&ram[t], 0, TRACK_SIZE);
        wr16(t, bus_rd16(p));
        tr8w(t, TR_DIVIDER, divider);
        wr32((uint16_t)(t + TR_DATA), ptr + bus_rd16(p + 2));
        wr16((uint16_t)(t + TR_TRANSPOSE), bus_rd16(p + 4));
        tr8w(t, TR_TIMER, 1);
        tr8w(t, TR_STACK, TRACK_SIZE);
        if (!(ch & 0x80)) tr8w(t, TR_PAN, 0xC0);
        p += 6;
    } while (--n);
    if (playing(T_SFX_FM2)) set8(v_sndSpecialFm, TB_TAKEN);
    if (playing(T_SFX_PSG3)) {
        set8(v_sndSpecialPsg, TB_TAKEN);
        psg_write(ch | 0x1F);
        psg_write((ch | 0x1F) ^ 0x20);
    }
}

/* a music track gets its channel back from an effect, the voice again (FM), or the noise's
 * mode (PSG 3) */
static void give_back_fm(uint16_t m, uint32_t table)
{
    clr8(m, TB_TAKEN);
    set8(m, TB_REST);
    SoundLoadVoice(m, tr8(m, TR_VOICE), table);
}

static void give_back_psg(uint16_t m)
{
    clr8(m, TB_TAKEN);
    set8(m, TB_REST);
    if (channel(m) == 0xE0) psg_write(tr8(m, TR_ALGORITHM));
}

/* $08329C. Every effect stops, the music gets its channels back (FM 4 goes to the special effect
 * when it plays). */
void SoundStopEffects(void)
{
    wr8(v_sndPriority, 0);
    SoundYm1(0x27, 0);
    uint16_t t = T_SFX;
    /* a3 on the 68k, the effect track being stopped. Giving FM 4 to the special effect does not
     * set it, so the loop goes on from the a3 it had (the first time, here, this track). */
    uint16_t back = t;
    for (int i = 0; i < 6; i++, t += TRACK_SIZE) {
        if (!playing(t)) continue;
        clr8(t, TB_PLAYING);
        uint8_t ch = channel(t);
        if (!(ch & 0x80)) {
            SoundNoteOff(t);
            if (ch == 4 && playing(v_sndSpecialFm)) {
                give_back_fm(v_sndSpecialFm, rd32(v_sndSpecialVoices));
            } else {
                back = t;
                uint16_t m = ram_ptr(MUSIC_OF, (uint8_t)((ch - 2) << 2));
                if (m) give_back_fm(m, rd32(v_sndVoices));
            }
            t = back;
        } else {
            SoundPsgNoteOff(t);
            uint16_t m = v_sndSpecialPsg;
            if (ch != 0xE0 && ch != 0xC0) m = ram_ptr(MUSIC_OF, ch >> 3);
            if (m) give_back_psg(m);
        }
    }
}

/* $083340. The special effects stop, FM 4 and PSG 3 back to the music, unless an effect has
 * them. */
void SoundStopSpecial(void)
{
    uint16_t t = v_sndSpecialFm;
    if (playing(t)) {
        clr8(t, TB_PLAYING);
        if (!(flags(t) & TF_TAKEN)) {
            SoundKeyOff(t);
            clr8(T_FM4, TB_TAKEN);
            set8(T_FM4, TB_REST);
            if (playing(T_FM4)) SoundLoadVoice(T_FM4, tr8(T_FM4, TR_VOICE), rd32(v_sndVoices));
        }
    }
    t = v_sndSpecialPsg;
    if (playing(t)) {
        clr8(t, TB_PLAYING);
        if (!(flags(t) & TF_TAKEN)) {
            SoundPsgOff(t);
            clr8(T_PSG3, TB_TAKEN);
            set8(T_PSG3, TB_REST);
            if (playing(T_PSG3) && channel(T_PSG3) == 0xE0) psg_write(tr8(T_PSG3, TR_ALGORITHM));
        }
    }
}

/* ---- notes ------------------------------------------------------------------------------------ */

/* $0825E4. The note's length, n times the track's divider (a byte, 0 is 256 times). */
void SoundSetDuration(uint16_t t, uint8_t n)
{
    uint8_t d = n;
    for (uint8_t k = tr8(t, TR_DIVIDER); --k;) d = (uint8_t)(d + n);
    tr8w(t, TR_DURATION, d);
    tr8w(t, TR_TIMER, d);
}

/* $082604. A note starts, the track's position kept, its timer from its duration, unless tied,
 * the note fill, the envelopes and the modulation start again. */
void SoundNoteStart(uint16_t t, uint32_t data)
{
    /* charged by instruction (the 68000's times), the median, 276, was the modulated note's */
    wr32((uint16_t)(t + TR_DATA), data);
    tr8w(t, TR_TIMER, tr8(t, TR_DURATION));
    if (flags(t) & TF_TIE) { cpu_charge_insn(16 + 20 + 12 + 10 + 16); return; }
    cpu_charge_insn(16 + 20 + 12 + 8 + 20 + 48 + 16 + (tr8(t, TR_ENVELOPE) & 0x80 ? 8 + 16 + 48 + 8 + 8 + 12 + 16 : 10) + 16);
    tr8w(t, TR_FILL, tr8(t, TR_FILL_START));
    tr8w(t, TR_VOL_POS, 0);
    tr8w(t, TR_ENV_POS, 0);
    tr8w(t, TR_ENV_SCALE, 0);
    if (!(tr8(t, TR_ENVELOPE) & 0x80)) return;
    uint32_t mod = rd32((uint16_t)(t + TR_MOD_DATA));
    tr8w(t, TR_MOD_WAIT, bus_rd8(mod));
    tr8w(t, TR_MOD_SPEED, bus_rd8(mod + 1));
    tr8w(t, TR_MOD_DELTA, bus_rd8(mod + 2));
    tr8w(t, TR_MOD_STEPS, (uint8_t)(bus_rd8(mod + 3) >> 1));
    wr16((uint16_t)(t + TR_MOD_SUM), 0);
}

/* $08264C. The note fill, when its count runs out, the note is cut (and the track's update ends
 * for this frame, returns 1). */
int SoundNoteFill(uint16_t t)
{
    if (!tr8(t, TR_FILL)) return 0;
    tr8w(t, TR_FILL, (uint8_t)(tr8(t, TR_FILL) - 1));
    if (tr8(t, TR_FILL)) return 0;
    set8(t, TB_REST);
    if (is_psg(t)) SoundPsgNoteOff(t);
    else SoundNoteOff(t);
    return 1;
}

/* $082674. The modulation, after its wait, every `speed` frames the sum moves by delta, for
 * `steps`, then delta turns round. */
void SoundModulate(uint16_t t)
{
    /* charged by instruction (the 68000's times), 42 off, 76 waiting, 86 between steps, 180 at
     * the turn, 214 a step, the fit was 63, 24 more past the wait and 123 on a step */
    if (!(tr8(t, TR_ENVELOPE) & 0x80)) { cpu_charge_insn(42); return; }
    if (tr8(t, TR_MOD_WAIT)) {
        cpu_charge_insn(76);
        tr8w(t, TR_MOD_WAIT, (uint8_t)(tr8(t, TR_MOD_WAIT) - 1));
        return;
    }
    tr8w(t, TR_MOD_SPEED, (uint8_t)(tr8(t, TR_MOD_SPEED) - 1));
    if (tr8(t, TR_MOD_SPEED)) { cpu_charge_insn(86); return; }
    cpu_charge_insn(tr8(t, TR_MOD_STEPS) ? 214 : 180);
    uint32_t mod = rd32((uint16_t)(t + TR_MOD_DATA));
    tr8w(t, TR_MOD_SPEED, bus_rd8(mod + 1));
    if (!tr8(t, TR_MOD_STEPS)) {
        tr8w(t, TR_MOD_STEPS, bus_rd8(mod + 3));
        tr8w(t, TR_MOD_DELTA, (uint8_t)-tr8(t, TR_MOD_DELTA));
        return;
    }
    tr8w(t, TR_MOD_STEPS, (uint8_t)(tr8(t, TR_MOD_STEPS) - 1));
    wr16((uint16_t)(t + TR_MOD_SUM), (uint16_t)(rd16((uint16_t)(t + TR_MOD_SUM)) + (int8_t)tr8(t, TR_MOD_DELTA)));
}

/* $082714. The frequency to write, the frequency envelope's next value (times its scale), the
 * detune, the note's frequency and the modulation. The envelope's commands, $80 from the start,
 * $81 hold, $82 n go to n, $84 n the scale plus n, $83 the note ends (it rests, and the $83
 * is what is returned). */
uint16_t SoundFreq(uint16_t t)
{
    /* charged by instruction (the 68000's times, mulu.w 38 and 2 a source bit set, as the
     * oracle's core counts it), the median was 116 */
    uint16_t f = 0;
    uint8_t env = tr8(t, TR_ENVELOPE) & 0x7F;
    if (env) {
        uint32_t c = 4 + 12 + 8 + 8 + 8 + 4 + 10 + 18;
        uint32_t table = rom32(FREQ_ENVELOPES + 4u * (env - 1u));
        for (;;) {
            c += 4 + 12 + 16 + 14;
            uint8_t pos = tr8(t, TR_ENV_POS);
            tr8w(t, TR_ENV_POS, (uint8_t)(pos + 1));
            uint8_t v = bus_rd8(table + pos);
            if (!(v & 0x80)) c += 10;
            else {
                c += 8;
                int k = v == 0x80 ? 0 : v == 0x81 ? 1 : v == 0x83 ? 2 : v == 0x82 ? 3 : v == 0x84 ? 4 : 5;
                c += 16 * k + (k < 5 ? 18 : 0);          /* the cmpi/beq chain, 8+8 a test passed, 8+10 the one taken */
            }
            if (v == 0x80) { c += 16 + 10; tr8w(t, TR_ENV_POS, 0); continue; }
            if (v == 0x81) { c += 16 + 10; tr8w(t, TR_ENV_POS, (uint8_t)(tr8(t, TR_ENV_POS) - 2)); continue; }
            if (v == 0x83) {
                set8(t, TB_REST);
                c += 16 + 12 + (is_psg(t) ? 10 : 8) + 10;   /* bset, tst.b, bmi, bra.w to the note off */
                cpu_charge_insn(c);
                if (is_psg(t)) SoundPsgNoteOff(t);
                else SoundNoteOff(t);
                return v;
            }
            if (v == 0x82) { c += 22 + 10; tr8w(t, TR_ENV_POS, bus_rd8(table + pos + 1)); continue; }
            if (v == 0x84) {
                c += 14 + 16 + 16 + 10;
                tr8w(t, TR_ENV_SCALE, (uint8_t)(tr8(t, TR_ENV_SCALE) + bus_rd8(table + pos + 1)));
                tr8w(t, TR_ENV_POS, (uint8_t)(tr8(t, TR_ENV_POS) + 1));
                continue;
            }
            uint16_t scale = (uint16_t)(int8_t)tr8(t, TR_ENV_SCALE);
            c += 4 + 12 + 4 + 38;
            for (uint16_t b = scale; b; b >>= 1) if (b & 1) c += 2;
            f = (uint16_t)((uint32_t)(uint16_t)(int8_t)v * scale);   /* mulu */
            break;
        }
        cpu_charge_insn(c);
    }
    f = (uint16_t)(f + (int8_t)tr8(t, TR_DETUNE) + rd16((uint16_t)(t + TR_FREQ)));
    uint32_t c = env ? 0 : 4 + 12 + 8 + 10;
    c += 12 + 4 + 4 + 12 + 12;
    if (tr8(t, TR_ENVELOPE) & 0x80) { c += 8 + 12; f = (uint16_t)(f + rd16((uint16_t)(t + TR_MOD_SUM))); }
    else c += 10;
    cpu_charge_insn(c + 16);
    return f;
}

/* ---- the DAC track ---------------------------------------------------------------------------- */

/* $0823D6. Its notes are the Z80's drums ($81 and up, 8 bytes each at DAC_SAMPLES), asked for
 * unless the Z80 plays a voice, or a drum of a higher priority. A command that stops it returns
 * 1, the 68k then leaves the whole frame's update (the stop pops the driver's return). */
int SoundDacTrack(uint16_t t)
{
    /* charged by instruction (the 68000's times, an access to the Z80's bus 1 more, the callees'
     * time theirs), 650 cycles a sample started, as the oracle's accesses fall */
    tr8w(t, TR_TIMER, (uint8_t)(tr8(t, TR_TIMER) - 1));
    if (tr8(t, TR_TIMER)) { cpu_charge_insn(16 + 10 + 16); return 0; }
    uint32_t c = 16 + 12 + 16 + 16 + 4;
    wr8(v_sndDacPlayed, 0x80);
    uint32_t data = rd32((uint16_t)(t + TR_DATA));
    uint8_t b;
    while ((b = next(&data)) >= 0xE0) {
        cpu_charge_insn(c + 8 + 8 + 8 + 18);
        c = 10 + 4;
        if (SoundCommand(t, b, &data)) { cpu_charge_insn(c); return 1; }
    }
    c += 8 + 8 + 10 + 4;
    int timed = 0;
    if (b & 0x80) {
        tr8w(t, TR_FREQ, b);
        b = next(&data);
        c += 8 + 12 + 8;
        if (b & 0x80) {
            data--;
            tr8w(t, TR_TIMER, tr8(t, TR_DURATION));
            timed = 1;
            c += 8 + 8 + 20 + 10;
        }
    }
    if (!timed) {
        cpu_charge_insn(c + 10 + 18);
        c = 0;
        SoundSetDuration(t, b);
    }
    c += 16 + 4 + 12 + 8;
    wr32((uint16_t)(t + TR_DATA), data);
    uint8_t note = tr8(t, TR_FREQ);
    if (note < 0x81) { cpu_charge_insn(c + 10 + 16); return 0; }
    /* the Z80's bus, each access at its instruction's start, as the oracle's core makes them (the
     * request at move.w #$100's, the bus granted at the first bset, the state's read at tst.b's,
     * the release at move.w #0's) */
    cpu_charge_insn(c + 8 + 4 + 12 + 12 + 14 + 20);
    uint32_t desc = DAC_SAMPLES + 8u * (uint8_t)(note - 0x81);
    uint16_t sr = mask_irq();
    z80_take();
    cpu_charge_insn(20 + 24 + 8);
    if (!(z80_ram_read8(Z80_STATE) & 0x80)) {
        cpu_charge_insn(17 + 8);
        uint8_t now = z80_ram_read8(Z80_PLAYING) & 0xC0;
        cpu_charge_insn(17 + 8 + 12 + 8 + 4);
        if ((rom8(desc + 5) & 0xC0) >= now) {
            static const uint16_t to[7] = { 0x1FE8, 0x1FE9, 0x1FE6, 0x1FE7, Z80_REQUEST, Z80_FLAGS, Z80_PAN_DRUM };
            cpu_charge_insn(12);
            z80_ram_write8(Z80_STATE, 1);
            for (int i = 0; i < 7; i++) {
                cpu_charge_insn(21);
                z80_ram_write8(to[i], i < 6 ? rom8(desc + (uint32_t)i) : tr8(t, TR_PAN));
            }
            cpu_charge_insn(25);
        } else cpu_charge_insn(10);
    } else cpu_charge_insn(17 + 10);
    z80_give();
    cpu_charge_insn(20 + 16 + 16);
    cpu_set_sr(sr);
    return 0;
}

/* ---- FM tracks -------------------------------------------------------------------------------- */

static void fm3_write_freqs(uint16_t f);

/* $082552. A frame of an FM track, at the note's end the next note (key off, the frequency, the
 * pan animation, key on), else the note fill, the pan animation, the modulation. */
void SoundFmTrack(uint16_t t)
{
    /* charged by instruction (the 68000's times, jsr d16(pc) 18, lsr.w #8 22, the callees' time
     * theirs), the median was 302, the paths 58, 128, 178 and 300 */
    tr8w(t, TR_TIMER, (uint8_t)(tr8(t, TR_TIMER) - 1));
    if (!tr8(t, TR_TIMER)) {
        clr8(t, TB_TIE);
        cpu_charge_insn(16 + 8 + 16 + 18);                /* (paid before each call, as the instructions run) */
        if (SoundFmNextNote(t)) return;
        cpu_charge_insn(18);
        SoundFmNoteFreq(t);
        cpu_charge_insn(18);
        SoundPanStart(t);
        uint8_t f = flags(t);
        cpu_charge_insn(10 + 12 + (f & TF_REST ? 10 + 16 : 8 + 12 + (f & TF_TAKEN ? 10 + 16 : 8 + 4 + 12 + 8 + 10)));
        key_on(t);
        return;
    }
    cpu_charge_insn(16 + 10 + 18);
    if (SoundNoteFill(t)) return;
    cpu_charge_insn(18);
    SoundPanStep(t);
    cpu_charge_insn(18);
    SoundModulate(t);
    uint32_t c = 10 + 12;                                 /* (paid as it runs, the two YM2612 writes where the oracle's fall) */
    if (!tr8(t, TR_ENVELOPE)) { cpu_charge_insn(c + 10 + 16); return; }
    uint8_t f = flags(t);
    c += 12 + 12;
    if (f & TF_REST) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 12;
    if (f & TF_TAKEN) { cpu_charge_insn(c + 10 + 16); return; }
    cpu_charge_insn(c + 12 + 18);
    uint16_t fq = SoundFreq(t);
    c = 12;
    if (rd8(v_sndFm3Special)) {
        c += 8 + 16;
        if (channel(t) == 2) {                            /* (the special channel 3, never ran, from the listing) */
            cpu_charge_insn(c + 10 + 8 + 8 + 12 + (rd8(v_sndGroup) ? 8 + 8 : 10) + 4 + 4 * (4 + 8 + 4 + 4 + 22 + 8 + 18 + 4 + 8 + 18) + 3 * 10 + 14 + 16);
            fm3_write_freqs(fq);
            return;
        }
        c += 12;
    } else c += 10;
    cpu_charge_insn(c + 4 + 22 + 8 + 18);
    SoundYmChannel(t, 0xA4, (uint8_t)(fq >> 8));
    cpu_charge_insn(4 + 8 + 18);
    SoundYmChannel(t, 0xA0, (uint8_t)fq);
    cpu_charge_insn(16);
}

/* $08257C. The track's next note, its commands, key off, the note's frequency (or a rest), its
 * duration (else the last one). Returns 1 when a command stopped the track. */
int SoundFmNextNote(uint16_t t)
{
    /* charged by instruction (the 68000's times, the callees' time theirs, SoundNoteStart's
     * though it is reached by bra.w), the median, 158, was the oracle's own time with
     * SoundNoteStart's in it */
    uint32_t data = rd32((uint16_t)(t + TR_DATA));
    clr8(t, TB_REST);
    cpu_charge_insn(16 + 16);
    uint8_t b;
    for (;;) {
        b = next(&data);
        if (b < 0xE0) break;
        cpu_charge_insn(4 + 8 + 8 + 8 + 18);
        if (SoundCommand(t, b, &data)) return 1;
        cpu_charge_insn(10);
    }
    cpu_charge_insn(4 + 8 + 8 + 10 + 18);
    SoundNoteOff(t);
    if (b & 0x80) {
        cpu_charge_insn(4 + 8 + 18);
        SoundFmNote(t, b, data);
        b = next(&data);
        if (b & 0x80) {
            cpu_charge_insn(8 + 8 + 8 + 10);
            SoundNoteStart(t, data - 1);
            return 0;
        }
        cpu_charge_insn(8 + 10 + 18);
    } else cpu_charge_insn(4 + 10 + 18);
    SoundSetDuration(t, b);
    cpu_charge_insn(10);
    SoundNoteStart(t, data);
    return 0;
}

/* $0825B2. A note's FM frequency (block and number) from its octave and key, transposed, $80 a
 * rest (and the note starts there). */
void SoundFmNote(uint16_t t, uint8_t note, uint32_t data)
{
    /* charged by instruction (the 68000's times, divu as the oracle counts it), a rest runs on
     * into SoundNoteStart (its time charged there) */
    uint8_t n = (uint8_t)(note - 0x80);
    if (!n) {
        cpu_charge_insn(8 + 10 + 16 + 16);
        set8(t, TB_REST);
        wr16((uint16_t)(t + TR_FREQ), 0);
        SoundNoteStart(t, data);
        return;
    }
    n = (uint8_t)(n + tr8(t, TR_TRANSPOSE)) & 0x7F;
    cpu_charge_insn(8 + 8 + 12 + 16 + 4 + divu_cycles(n, 12) + 4 + 8 + 8 + 14 + 4 + 8 + 4 + 28 + 4 + 12 + 16);
    wr16((uint16_t)(t + TR_FREQ), (uint16_t)(rom16(FM_FREQS + 2u * (n % 12)) | (n / 12 & 7) << 11));
}

/* FM 3 in its special mode, each operator's frequency, the note's plus its offset (the music's
 * or the effects') */
static void fm3_write_freqs(uint16_t f)
{
    uint16_t offs = rd8(v_sndGroup) ? (uint16_t)(v_sndFm3Freqs + 8) : (uint16_t)v_sndFm3Freqs;
    for (int op = 0; op < 4; op++) {
        uint16_t v = (uint16_t)(f + rd16((uint16_t)(offs + 2 * op)));
        SoundYm1(rom8(FM3_REGS + 2u * op), (uint8_t)(v >> 8));
        SoundYm1(rom8(FM3_REGS + 2u * op + 1), (uint8_t)v);
    }
}


/* $0826C4. The new note's frequency, none is a rest. */
void SoundFmNoteFreq(uint16_t t)
{
    /* charged by instruction (the 68000's times, jsr d16(pc) 18, lsr.w #8 22, the callees' time
     * theirs), each part where it runs so that the two YM2612 writes fall as the oracle's, the
     * median was 210 */
    if (!rd16((uint16_t)(t + TR_FREQ))) {
        cpu_charge_insn(12 + 8 + 16 + 16);
        set8(t, TB_REST);
        return;
    }
    uint8_t f = flags(t);
    if (f & TF_REST) { cpu_charge_insn(12 + 10 + 12 + 10 + 16); return; }
    if (f & TF_TAKEN) { cpu_charge_insn(12 + 10 + 12 + 12 + 12 + 10 + 16); return; }
    cpu_charge_insn(12 + 10 + 12 + 12 + 12 + 12 + 18);
    uint16_t fq = SoundFreq(t);
    if (rd8(v_sndFm3Special) && channel(t) == 2) {
        cpu_charge_insn(12 + 8 + 16 + 10 + 8 + 8 + 12 + (rd8(v_sndGroup) ? 8 + 8 : 10) + 4 + 3 * 108 + 112 + 16);
        fm3_write_freqs(fq);
        return;
    }
    cpu_charge_insn(12 + (rd8(v_sndFm3Special) ? 8 + 16 + 12 : 10) + 4 + 22 + 8 + 18);
    SoundYmChannel(t, 0xA4, (uint8_t)(fq >> 8));
    cpu_charge_insn(4 + 8 + 18);
    SoundYmChannel(t, 0xA0, (uint8_t)fq);
    cpu_charge_insn(16);
}

/* The pan animation (command $E4), every `rate` frames the next pan from the table, up to
 * `limit`, then from the start again (mode 1 and 3) or holding (mode 2). */
static void pan_step(uint16_t t)
{
    if (tr8(t, TR_PAN_TIMER) == tr8(t, TR_PAN_RATE)) {
        if ((int8_t)(tr8(t, TR_PAN_LIMIT) - tr8(t, TR_PAN_POS)) < 0) {
            if (tr8(t, TR_PAN_MODE) == 2) return;
            tr8w(t, TR_PAN_POS, 0);
        }
        tr8w(t, TR_PAN_TIMER, 0);
        tr8w(t, TR_PAN_POS, (uint8_t)(tr8(t, TR_PAN_POS) + 1));
    }
    uint32_t table = rom32(PAN_TABLES + (uint32_t)(int16_t)((tr8(t, TR_PAN_TABLE) - 1) * 4));
    uint8_t pan = bus_rd8(table + (uint32_t)(int16_t)(tr8(t, TR_PAN_POS) - 1));
    SoundWritePan(t, pan | (tr8(t, TR_PAN) & 0x37));
    tr8w(t, TR_PAN_TIMER, (uint8_t)(tr8(t, TR_PAN_TIMER) + 1));
}

/* $082824. The animation from its start. */
void SoundPanRestart(uint16_t t)
{
    tr8w(t, TR_PAN_TIMER, tr8(t, TR_PAN_RATE));
    tr8w(t, TR_PAN_POS, 0);
    pan_step(t);
}

/* $0827F0. At a new note, modes 2 and 3 start the animation again, mode 1 steps it. */
void SoundPanStart(uint16_t t)
{
    if (flags(t) & TF_REST) {
        SoundPan0Start(t);
        return;
    }
    uint8_t mode = tr8(t, TR_PAN_MODE);
    switch (mode) {
    case 0: SoundPan0Start(t); return;
    case 1: SoundPan1Start(t); return;
    case 2: SoundPan2Start(t); return;
    case 3: SoundPan3Start(t); return;
    case 4: SoundPanStep(t); return;                 /* (past the table, the next routine) */
    default: call68k_missing(SYM_SoundPan0Start + 2u * mode); return;    /* not in the game */
    }
}

/* $082802. Mode 0, nothing (and the rest's return). */
void SoundPan0Start(uint16_t t) { (void)t; }

/* $082804, $082806, $082808, the table's entries */
void SoundPan1Start(uint16_t t) { pan_step(t); }
void SoundPan2Start(uint16_t t) { SoundPanRestart(t); }
void SoundPan3Start(uint16_t t) { SoundPanRestart(t); }

/* $08280A. Each frame, modes 2 and 3 step the animation. */
void SoundPanStep(uint16_t t)
{
    /* charged by instruction (the 68000's times, the step reached by the jmp its own), 22 to the
     * rest's rts, 58 to the jmp, the median was 58 */
    if (flags(t) & TF_REST) {
        cpu_charge_insn(12 + 10);
        SoundPan0Step(t);
        return;
    }
    cpu_charge_insn(12 + 8 + 4 + 12 + 8 + 14);
    uint8_t mode = tr8(t, TR_PAN_MODE);
    switch (mode) {
    case 0: SoundPan0Step(t); return;
    case 1: SoundPan1Step(t); return;
    case 2: SoundPan2Step(t); return;
    case 3: SoundPan3Step(t); return;
    case 4: SoundPanRestart(t); return;              /* (past the table) */
    default: call68k_missing(SYM_SoundPan0Step + 2u * mode); return;
    }
}

/* $08281C, $08281E. Modes 0 and 1, nothing each frame (and the rest's return). */
void SoundPan0Step(uint16_t t) { (void)t; }
void SoundPan1Step(uint16_t t) { (void)t; }

/* $082820, $082822 */
/* SoundPan2Step's and SoundPan3Step's own time (the 68000's times, from bra.s to rts, SoundWritePan's
 * its own), 200 between steps, 264 a step, 302 one that starts again, 116 one held at the end */
static uint32_t pan_step_cycles(uint16_t t)
{
    if (tr8(t, TR_PAN_TIMER) != tr8(t, TR_PAN_RATE)) return 200;
    if ((int8_t)(tr8(t, TR_PAN_LIMIT) - tr8(t, TR_PAN_POS)) >= 0) return 264;
    return tr8(t, TR_PAN_MODE) == 2 ? 116 : 302;
}

/* paid as the cartridge runs, all but the addq.b and rts after SoundWritePan before it */
static void pan_step_timed(uint16_t t)
{
    uint32_t c = pan_step_cycles(t);
    if (c == 116) { cpu_charge_insn(c); pan_step(t); return; }
    cpu_charge_insn(c - 16 - 16);
    pan_step(t);
    cpu_charge_insn(16 + 16);
}

void SoundPan2Step(uint16_t t) { pan_step_timed(t); }
void SoundPan3Step(uint16_t t) { pan_step_timed(t); }

/* The voice table the track's voice numbers index, the song's, an effect's own, or the special
 * effects'. */
static uint32_t voices(uint16_t t)
{
    uint8_t group = rd8(v_sndGroup);
    if (!group) return rd32(v_sndVoices);
    if (group & 0x80) return rd32((uint16_t)(t + TR_PAN_TABLE));
    return rd32(v_sndSpecialVoices);
}

/* a voice of a table (a word, from 0, the 68k's count is signed) */
static uint32_t voice_at(uint32_t table, uint16_t voice)
{
    if ((int16_t)(voice - 1) >= 0) table += (uint32_t)voice * VOICE_SIZE;
    return table;
}

/* $0839DC. An FM voice of the table into the channel, feedback and algorithm, the 20 operator
 * registers, the 4 total levels (the carriers' plus the track's volume), the pan (FM 6's to
 * the Z80 while it plays a sample). */
void SoundLoadVoice(uint16_t t, uint16_t voice, uint32_t table)
{
    /* charged by instruction, in place (the 68000's times, the callees' time theirs, the Z80's
     * accesses at their instructions' starts, z80_pan), the median, 1,358, went before the first
     * YM2612 write and brought the 25 writes closer than the oracle's, each meeting the busy flag */
    if ((int16_t)(voice - 1) >= 0) cpu_charge_insn(4 + 8 + 8 + voice * 8u + (voice - 1u) * 10 + 14);
    else cpu_charge_insn(4 + 10);
    uint32_t v = voice_at(table, voice);
    uint8_t algo = bus_rd8(v++);
    tr8w(t, TR_ALGORITHM, algo);
    cpu_charge_insn(8 + 12 + 4 + 8 + 18);
    SoundYmChannel(t, 0xB0, algo);
    cpu_charge_insn(8 + 4);
    uint32_t regs = VOICE_REGS;
    for (int i = 0; i < 20; i++) {
        uint8_t reg = rom8(regs++);
        cpu_charge_insn(8 + 8 + 18);
        SoundYmChannel(t, reg, bus_rd8(v++));
        cpu_charge_insn(i < 19 ? 10 : 14);
    }
    cpu_charge_insn(4 + 8 + 14 + 12);
    uint8_t carriers = rom8(CARRIERS + (algo & 7)), volume = tr8(t, TR_VOLUME);
    for (int i = 0; i < 4; i++) {
        uint8_t reg = rom8(regs++), tl = bus_rd8(v++);
        cpu_charge_insn(8 + 8 + 8 + (carriers & 1 ? 8 + 4 : 10) + 18);
        if (carriers & 1) tl = (uint8_t)(tl + volume);
        carriers >>= 1;
        SoundYmChannel(t, reg, tl);
        cpu_charge_insn(i < 3 ? 10 : 14);
    }
    if (channel(t) == 6) {
        cpu_charge_insn(16 + 12 + 14 + 12);              /* cmpi, bne.w, cmpa.l #$40,a5 (never a track), beq.w */
        if (z80_pan(t)) { cpu_charge_insn(10 + 16); return; }
        cpu_charge_insn(8 + 12 + 8 + 18);
    } else cpu_charge_insn(16 + 10 + 12 + 8 + 18);
    SoundYmChannel(t, 0xB4, tr8(t, TR_PAN));
    cpu_charge_insn(16);
}

/* $083A8E. The carriers' total levels again with the track's volume (a sum past 255 is left as
 * it was), unless taken or the volume is past 127. */
void SoundFmVolume(uint16_t t)
{
    /* charged by instruction (the 68000's times, the voice's offset is a loop, 18 a voice, the
     * callees' time theirs), the median, 460, was one voice's */
    if (flags(t) & TF_TAKEN) { cpu_charge_insn(12 + 10 + 16); return; }
    uint32_t c = 12 + 8 + 4 + 12 + 16 + 12;
    uint8_t group = rd8(v_sndGroup);
    c += !group ? 10 : 8 + 16 + 12 + (group & 0x80 ? 10 : 8 + 16);
    uint8_t voice = tr8(t, TR_VOICE);
    c += 4 + (!voice ? 10 : 8 + 8 + voice * (8u + 10) + 4);
    uint32_t v = voice_at(voices(t), voice) + 21;
    uint8_t carriers = rom8(CARRIERS + (tr8(t, TR_ALGORITHM) & 7)), volume = tr8(t, TR_VOLUME);
    c += 12 + 8 + 12 + 8 + 14 + 12;
    if (volume & 0x80) { cpu_charge_insn(c + 10 + 16); return; }
    c += 8 + 4;
    for (int i = 0; i < 4; i++) {
        uint8_t reg = rom8(TL_REGS + (uint32_t)i), tl = bus_rd8(v + (uint32_t)i);
        int carrier = carriers & 1;
        carriers >>= 1;
        uint32_t dbf = i < 3 ? 10 : 14;
        c += 8 + 8 + 8;
        if (!carrier) { c += 10 + dbf; continue; }
        c += 8 + 4;
        if (tl + volume >= 0x100) { c += 10 + dbf; continue; }
        cpu_charge_insn(c + 8 + 18);
        SoundYmChannel(t, reg, (uint8_t)(tl + volume));
        c = dbf;                                          /* (the dbf after the call) */
    }
    cpu_charge_insn(c + 16);
}

/* ---- PSG tracks ------------------------------------------------------------------------------- */

static void psg_write_freq(uint16_t t);

/* $084A70. A frame of a PSG track, at the note's end the next note, its period, its volume
 * envelope, else the note fill, the volume envelope, the modulation. */
void SoundPsgTrack(uint16_t t)
{
    /* charged by instruction (the 68000's times, the callees' time theirs, the volume tail's
     * instructions read ahead from the track), the median was 286, the paths 58, 128 and 288 */
    tr8w(t, TR_TIMER, (uint8_t)(tr8(t, TR_TIMER) - 1));
    if (!tr8(t, TR_TIMER)) {
        clr8(t, TB_TIE);
        cpu_charge_insn(16 + 8 + 16 + 18);                /* (paid before each call, as the instructions run) */
        if (SoundPsgNextNote(t)) return;
        cpu_charge_insn(18);
        SoundPsgNoteFreq(t);
        uint32_t c = 10 + 12 + 4 + 12;
        uint8_t volume = tr8(t, TR_VOLUME), env = tr8(t, TR_VOICE);
        if (!env) c += 10;
        else {
            c += 8 + 8 + 4 + 10 + 18;
            uint32_t table = rom32(VOL_ENVELOPES + 4u * (env - 1u));
            uint8_t pos = tr8(t, TR_VOL_POS);
            for (int guard = 0; guard < 512; guard++) {
                c += 4 + 12 + 16 + 14;
                uint8_t v = bus_rd8(table + pos);
                pos++;
                if (!(v & 0x80)) { c += 10 + 4 + 8 + ((uint8_t)(volume + v) < 0x10 ? 10 : 8 + 4); break; }
                c += 8 + 8;
                if (v == 0x83) { c += 10 + 16 + 16 + 10; break; }
                c += 8 + 8;
                if (v == 0x81) { c += 10 + 16 + 16; break; }
                c += 8 + 8;
                if (v == 0x82) { c += 10 + 22 + 10; pos = bus_rd8(table + 0x83); continue; }
                c += 8 + 8;
                if (v == 0x80) { c += 10 + 16 + 10; pos = 0; continue; }
                c += 8 + 4 + 8 + ((uint8_t)(volume + v) < 0x10 ? 10 : 8 + 4);
                break;
            }
        }
        cpu_charge_insn(c);
        psg_volume(t);
        return;
    }
    cpu_charge_insn(16 + 10 + 18);
    if (SoundNoteFill(t)) return;
    cpu_charge_insn(18);
    SoundPsgEnvelope(t);
    cpu_charge_insn(18);
    SoundModulate(t);
    uint32_t c = 10 + 12;
    if (!tr8(t, TR_ENVELOPE)) c += 10 + 16;
    else {
        uint8_t f = flags(t);
        c += 8 + 12;
        if (f & TF_REST) c += 10 + 16;
        else {
            c += 8 + 12;
            if (f & TF_TAKEN) c += 10 + 16;
            else {
                cpu_charge_insn(c + 8 + 18);              /* bne.s, jsr SoundFreq */
                psg_write_freq(t);
                return;
            }
        }
    }
    cpu_charge_insn(c);
}

/* $084A96. As SoundFmNextNote, with PSG notes (and no key off). */
int SoundPsgNextNote(uint16_t t)
{
    clr8(t, TB_REST);
    uint32_t data = rd32((uint16_t)(t + TR_DATA));
    uint8_t b;
    while ((b = next(&data)) >= 0xE0)
        if (SoundCommand(t, b, &data)) return 1;
    if (b & 0x80) {
        SoundPsgNote(t, b, data);
        b = next(&data);
        if (b & 0x80) {
            SoundNoteStart(t, data - 1);
            return 0;
        }
    }
    SoundSetDuration(t, b);
    SoundNoteStart(t, data);
    return 0;
}

/* $084ACA. A note's PSG period, transposed, $80 a rest (period $FFFF, the channel silent). The
 * note starts here too. */
void SoundPsgNote(uint16_t t, uint8_t note, uint32_t data)
{
    if (note < 0x81) {
        set8(t, TB_REST);
        wr16((uint16_t)(t + TR_FREQ), 0xFFFF);
        SoundNoteStart(t, data);
        SoundPsgNoteOff(t);
        return;
    }
    uint8_t n = (uint8_t)(note - 0x81 + tr8(t, TR_TRANSPOSE)) & 0x7F;
    wr16((uint16_t)(t + TR_FREQ), rom16(PSG_PERIODS + 2u * n));
    SoundNoteStart(t, data);
}

/* the period into the channel, its low 4 bits with the channel (noise, as tone 3), then the
 * rest, not when resting or taken */
static void psg_write_freq(uint16_t t)
{
    /* (charged from SoundFreq's return as the instructions run, move.b, cmpi.b, bne.s (move.b),
       move.w, andi.b, or.b, lsr.w #4, andi.b, the two move.b's to the port, rts) */
    uint16_t f = SoundFreq(t);
    uint8_t ch = channel(t);
    cpu_charge_insn(12 + 8 + (ch == 0xE0 ? 8 + 8 : 10) + 4 + 8 + 4 + 14 + 8 + 16);
    if (ch == 0xE0) ch = 0xC0;
    psg_write(ch | (f & 0x0F));
    cpu_charge_insn(16);
    psg_write((uint8_t)(f >> 4) & 0x3F);
    cpu_charge_insn(16);
}

/* $084AFA. The new note's period, negative ($FFFF) is a rest. */
void SoundPsgNoteFreq(uint16_t t)
{
    /* charged by instruction (the 68000's times, the callee's time its), the median was 200 */
    if ((int16_t)rd16((uint16_t)(t + TR_FREQ)) < 0) {
        cpu_charge_insn(12 + 8 + 16 + 16);
        set8(t, TB_REST);
        return;
    }
    uint8_t f = flags(t);
    if (f & TF_REST) { cpu_charge_insn(12 + 10 + 12 + 10 + 16); return; }
    if (f & TF_TAKEN) { cpu_charge_insn(12 + 10 + 12 + 8 + 12 + 10 + 16); return; }
    cpu_charge_insn(12 + 10 + 12 + 8 + 12 + 8 + 18);      /* move.w, bpl.s, btst, bne.s x2, jsr SoundFreq */
    psg_write_freq(t);
}

/* The volume envelope's next value added to the track's volume (15 at most). Its commands, $80
 * from the start, $81 hold, $82 n go to (the 68k reads n from $83 bytes into the table, never
 * used), $83 the note ends. */
static void psg_volume(uint16_t t)
{
    uint8_t volume = tr8(t, TR_VOLUME), env = tr8(t, TR_VOICE);
    if (!env) {
        SoundPsgSetVolume(t, volume);
        return;
    }
    uint32_t table = rom32(VOL_ENVELOPES + 4u * (env - 1u));
    for (;;) {
        uint8_t pos = tr8(t, TR_VOL_POS);
        tr8w(t, TR_VOL_POS, (uint8_t)(pos + 1));
        uint8_t v = bus_rd8(table + pos);
        if (v == 0x83) {
            tr8w(t, TR_VOL_POS, (uint8_t)(tr8(t, TR_VOL_POS) - 2));
            set8(t, TB_REST);
            SoundPsgNoteOff(t);
            return;
        }
        if (v == 0x81) {
            tr8w(t, TR_VOL_POS, (uint8_t)(tr8(t, TR_VOL_POS) - 2));
            return;
        }
        if (v == 0x82) { tr8w(t, TR_VOL_POS, bus_rd8(table + 0x83)); continue; }
        if (v == 0x80) { tr8w(t, TR_VOL_POS, 0); continue; }
        volume = (uint8_t)(volume + v);
        if (volume >= 0x10) volume = 15;
        SoundPsgSetVolume(t, volume);
        return;
    }
}

/* $084B46. Each frame, the volume envelope, if the track has one. */
void SoundPsgEnvelope(uint16_t t)
{
    if (!tr8(t, TR_VOICE)) return;
    cpu_charge(143);                                      /* the envelope (the oracle, 269 master clocks, 1,003 more with one) */
    psg_volume(t);
}

/* ---- the commands ----------------------------------------------------------------------------- */

static int cmd_extended(uint16_t t, uint32_t *data);

/* $083820. A command ($E0-$FF) and its bytes. */
int SoundCommand(uint16_t t, uint8_t cmd, uint32_t *data)
{
    switch (cmd) {
    case 0xE0: return SoundCmdPan(t, data);
    case 0xE1: return SoundCmdDetune(t, data);
    case 0xE2: return SoundCmdComm(t, data);
    case 0xE3: return SoundCmdSilence(t, data);
    case 0xE4: return SoundCmdPanAnim(t, data);
    case 0xE5: return SoundCmdVolumeFmPsg(t, data);
    case 0xE6: return SoundCmdVolumeFm(t, data);
    case 0xE7: return SoundCmdTie(t, data);
    case 0xE8: return SoundCmdNoteFill(t, data);
    case 0xE9: return SoundCmdLfo(t, data);
    case 0xEA: return SoundCmdTempo(t, data);
    case 0xEB: return SoundCmdQueue(t, data);
    case 0xEC: return SoundCmdVolumePsg(t, data);
    case 0xED: return SoundCmdYmChannel(t, data);
    case 0xEE: return SoundCmdYm(t, data);
    case 0xEF: return SoundCmdVoice(t, data);
    case 0xF0: return SoundCmdModulation(t, data);
    case 0xF1: return SoundCmdEnvelopeFmPsg(t, data);
    case 0xF2: return SoundCmdStopTrack(t, data);
    case 0xF3: return SoundCmdNoise(t, data);
    case 0xF4: return SoundCmdEnvelope(t, data);
    case 0xF5: return SoundCmdVolEnvelope(t, data);
    case 0xF6: return SoundCmdJump(t, data);
    case 0xF7: return SoundCmdLoop(t, data);
    case 0xF8: return SoundCmdCall(t, data);
    case 0xF9: return SoundCmdReturn(t, data);
    case 0xFA: return SoundCmdDivider(t, data);
    case 0xFB: return SoundCmdTranspose(t, data);
    case 0xFC: return SoundCmdModOn(t, data);
    case 0xFD: return SoundCmdModOff(t, data);
    case 0xFE: return SoundCmdFm3(t, data);
    default: return cmd_extended(t, data);
    }
}

/* $E0, the pan (FM, AMS and FMS kept) */
int SoundCmdPan(uint16_t t, uint32_t *data)
{
    uint8_t pan = next(data);
    if (is_psg(t)) return 0;
    pan |= tr8(t, TR_PAN) & 0x37;
    tr8w(t, TR_PAN, pan);
    SoundWritePan(t, pan);
    return 0;
}

/* $E1, the detune */
int SoundCmdDetune(uint16_t t, uint32_t *data) { tr8w(t, TR_DETUNE, next(data)); return 0; }

/* $E2, a byte for the game (nothing in the driver reads it) */
int SoundCmdComm(uint16_t t, uint32_t *data) { (void)t; wr8(v_sndComm, next(data)); return 0; }

/* $E3, the channel silent, and the track stops */
int SoundCmdSilence(uint16_t t, uint32_t *data)
{
    SoundSilenceOps(t);
    return SoundCmdStopTrack(t, data);
}

/* $E4, the pan animation, its mode (0 off, the pan again), table, start, limit, rate */
int SoundCmdPanAnim(uint16_t t, uint32_t *data)
{
    uint8_t mode = next(data);
    tr8w(t, TR_PAN_MODE, mode);
    if (!mode) {
        SoundWritePan(t, tr8(t, TR_PAN));
        return 0;
    }
    tr8w(t, TR_PAN_TABLE, next(data));
    tr8w(t, TR_PAN_POS, next(data));
    tr8w(t, TR_PAN_LIMIT, next(data));
    uint8_t rate = next(data);
    tr8w(t, TR_PAN_RATE, rate);
    tr8w(t, TR_PAN_TIMER, rate);
    return 0;
}

/* $E5, the volume plus the first byte (PSG) or the second (FM, written) */
int SoundCmdVolumeFmPsg(uint16_t t, uint32_t *data)
{
    uint8_t v = next(data);
    if (!is_psg(t)) return SoundCmdVolumeFm(t, data);
    tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) + v));
    (*data)++;
    return 0;
}

/* $E6, the FM volume plus a byte, written */
int SoundCmdVolumeFm(uint16_t t, uint32_t *data)
{
    tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) + next(data)));
    SoundFmVolume(t);
    return 0;
}

/* $E7, the next note tied to this one */
int SoundCmdTie(uint16_t t, uint32_t *data) { (void)data; set8(t, TB_TIE); return 0; }

/* $E8, the note fill */
int SoundCmdNoteFill(uint16_t t, uint32_t *data)
{
    uint8_t v = next(data);
    tr8w(t, TR_FILL, v);
    tr8w(t, TR_FILL_START, v);
    return 0;
}

/* $E9, the LFO, the operators' AM bits (a mask of four, over bytes from the long at
 * TR_PAN_TABLE, the 68k's test of the voices' pointer reads the flags the dispatch left, never
 * zero), the LFO register (the same mask byte), the AMS and FMS */
int SoundCmdLfo(uint16_t t, uint32_t *data)
{
    uint32_t src = rd32((uint16_t)(t + TR_PAN_TABLE));
    uint8_t mask = bus_rd8(*data);
    for (int op = 0; op < 4; op++, mask = (uint8_t)(mask << 1)) {
        uint8_t v = bus_rd8(src++);
        if (mask & 0x80) SoundYmFree(t, rom8(LFO_REGS + (uint32_t)op), v | 0x80);
    }
    SoundYm1(0x22, next(data));
    uint8_t pan = next(data) | (tr8(t, TR_PAN) & 0xC0);
    tr8w(t, TR_PAN, pan);
    SoundWritePan(t, pan);
    return 0;
}

/* $EA, the tempo */
int SoundCmdTempo(uint16_t t, uint32_t *data)
{
    (void)t;
    uint8_t v = next(data);
    wr8(v_sndTempo, v);
    wr8(v_sndTempoCount, v);
    return 0;
}

/* $EB, a sound into the queue's first slot */
int SoundCmdQueue(uint16_t t, uint32_t *data) { (void)t; wr8(v_soundQueue, next(data)); return 0; }

/* $EC, the volume plus a byte (not written, PSG) */
int SoundCmdVolumePsg(uint16_t t, uint32_t *data)
{
    tr8w(t, TR_VOLUME, (uint8_t)(tr8(t, TR_VOLUME) + next(data)));
    return 0;
}

/* $ED, a register of the channel, unless taken */
int SoundCmdYmChannel(uint16_t t, uint32_t *data)
{
    uint8_t reg = next(data), v = next(data);
    SoundYmFree(t, reg, v);
    return 0;
}

/* $EE, a register of the first part */
int SoundCmdYm(uint16_t t, uint32_t *data)
{
    (void)t;
    uint8_t reg = next(data), v = next(data);
    SoundYm1(reg, v);
    return 0;
}

/* $EF, the FM voice, loaded unless an effect has the channel */
int SoundCmdVoice(uint16_t t, uint32_t *data)
{
    uint8_t v = next(data);
    tr8w(t, TR_VOICE, v);
    if (flags(t) & TF_TAKEN) return 0;
    SoundLoadVoice(t, v, voices(t));
    return 0;
}

/* $F0, the modulation's parameters (here in the track's data), and on */
int SoundCmdModulation(uint16_t t, uint32_t *data)
{
    set8((uint16_t)(t + TR_ENVELOPE), 7);
    wr32((uint16_t)(t + TR_MOD_DATA), *data);
    tr8w(t, TR_MOD_WAIT, next(data));
    tr8w(t, TR_MOD_SPEED, next(data));
    tr8w(t, TR_MOD_DELTA, next(data));
    tr8w(t, TR_MOD_STEPS, (uint8_t)(next(data) >> 1));
    wr16((uint16_t)(t + TR_MOD_SUM), 0);
    return 0;
}

/* $F1, the frequency envelope, the first byte's for PSG, the second's for FM */
int SoundCmdEnvelopeFmPsg(uint16_t t, uint32_t *data)
{
    uint8_t v = next(data);
    if (!is_psg(t)) return SoundCmdEnvelope(t, data);
    tr8w(t, TR_ENVELOPE, v);
    (*data)++;
    return 0;
}

/* $F2, the track stops. FM keys off (not while the DAC track plays a note), an effect gives its
 * channel back to the music (FM 4 to the special effect when it plays), and the priority goes.
 * The track's update ends (returns 1). */
int SoundCmdStopTrack(uint16_t t, uint32_t *data)
{
    (void)data;
    clr8(t, TB_PLAYING);
    clr8(t, TB_TIE);
    if (is_psg(t)) SoundPsgNoteOff(t);
    else if (rd8(v_sndDacPlayed) & 0x80) return 1;
    else SoundNoteOff(t);
    if (!(rd8(v_sndGroup) & 0x80)) return 1;
    wr8(v_sndPriority, 0);
    uint8_t ch = channel(t);
    if (!(ch & 0x80)) {
        uint16_t m;
        uint32_t table;
        if (ch == 4 && playing(v_sndSpecialFm)) {
            m = v_sndSpecialFm;
            table = rd32(v_sndSpecialVoices);
        } else {
            m = ram_ptr(MUSIC_OF, (uint8_t)((ch - 2) << 2));
            table = rd32(v_sndVoices);
            if (m && !playing(m)) m = 0;
        }
        if (m) give_back_fm(m, table);
        if (channel(t) == 2 && !rd8(v_sndFm3Special)) SoundYm1(0x27, 0);
        return 1;
    }
    uint16_t m = v_sndSpecialPsg;
    if (!playing(m) || (ch != 0xE0 && ch != 0xC0)) m = ram_ptr(MUSIC_OF, ch >> 3);
    if (m) give_back_psg(m);
    return 1;
}

/* $F3, PSG 3 as noise, its mode, written unless taken */
int SoundCmdNoise(uint16_t t, uint32_t *data)
{
    tr8w(t, TR_CHANNEL, 0xE0);
    uint8_t mode = next(data);
    tr8w(t, TR_ALGORITHM, mode);
    if (!(flags(t) & TF_TAKEN)) psg_write(mode);
    return 0;
}

/* $F4, the frequency envelope */
int SoundCmdEnvelope(uint16_t t, uint32_t *data) { tr8w(t, TR_ENVELOPE, next(data)); return 0; }

/* $F5, the PSG volume envelope */
int SoundCmdVolEnvelope(uint16_t t, uint32_t *data) { tr8w(t, TR_VOICE, next(data)); return 0; }

/* $F6, a jump, a word, from its second byte */
int SoundCmdJump(uint16_t t, uint32_t *data)
{
    (void)t;
    uint16_t off = (uint16_t)(next(data) << 8);
    off |= next(data);
    *data += (uint32_t)(int32_t)(int16_t)off;
    *data -= 1;
    return 0;
}

/* $F7, a loop, counter n, count, jump while the counter runs */
int SoundCmdLoop(uint16_t t, uint32_t *data)
{
    uint8_t i = next(data), count = next(data);
    uint16_t c = (uint16_t)(t + TR_LOOPS + i);
    if (!rd8(c)) wr8(c, count);
    wr8(c, (uint8_t)(rd8(c) - 1));
    if (rd8(c)) return SoundCmdJump(t, data);
    *data += 2;
    return 0;
}

/* $F8, a call, the return (the jump's word) onto the track's stack, then the jump */
int SoundCmdCall(uint16_t t, uint32_t *data)
{
    uint8_t sp = (uint8_t)(tr8(t, TR_STACK) - 4);
    wr32((uint16_t)(t + sp), *data);
    tr8w(t, TR_STACK, sp);
    return SoundCmdJump(t, data);
}

/* $F9, the return, past the call's word */
int SoundCmdReturn(uint16_t t, uint32_t *data)
{
    uint8_t sp = tr8(t, TR_STACK);
    *data = rd32((uint16_t)(t + sp)) + 2;
    tr8w(t, TR_STACK, (uint8_t)(sp + 4));
    return 0;
}

/* $FA, the divider */
int SoundCmdDivider(uint16_t t, uint32_t *data) { tr8w(t, TR_DIVIDER, next(data)); return 0; }

/* $FB, the transpose plus a byte */
int SoundCmdTranspose(uint16_t t, uint32_t *data)
{
    tr8w(t, TR_TRANSPOSE, (uint8_t)(tr8(t, TR_TRANSPOSE) + next(data)));
    return 0;
}

/* $FC, $FD, the modulation on and off */
int SoundCmdModOn(uint16_t t, uint32_t *data) { (void)data; set8((uint16_t)(t + TR_ENVELOPE), 7); return 0; }
int SoundCmdModOff(uint16_t t, uint32_t *data) { (void)data; clr8((uint16_t)(t + TR_ENVELOPE), 7); return 0; }

/* $FE, FM 3's special mode, its operators' offsets (four bytes, through a table), and on (the
 * music's sets v_sndFm3Special) */
int SoundCmdFm3(uint16_t t, uint32_t *data)
{
    (void)t;
    uint16_t offs = (uint16_t)(v_sndFm3Freqs + 8);
    if (!rd8(v_sndGroup)) {
        offs = v_sndFm3Freqs;
        wr8(v_sndFm3Special, 0x80);
    }
    for (int op = 0; op < 4; op++) wr16((uint16_t)(offs + 2 * op), rom16(FE_FREQS + 2u * next(data)));
    SoundYm1(0x27, 0x40);
    return 0;
}

/* $FF 0, the operators' SSG-EG (four bytes) and attack rates at most, unless taken */
static int cmd_ssg(uint16_t t, uint32_t *data)
{
    for (int op = 0; op < 4; op++) {
        SoundYmFree(t, rom8(SSG_REGS + 2u * op), next(data));
        SoundYmFree(t, rom8(SSG_REGS + 2u * op + 1), 0x1F);
    }
    return 0;
}

/* $FF 1, the music paused (nonzero, its playing tracks marked TF_PAUSED, FM keyed off with its
 * pan off, the PSG silent) or resumed (0, the pans again, FM 6's from the Z80's while it plays
 * a sample) */
static int cmd_pause_music(uint16_t t, uint32_t *data)
{
    (void)t;
    uint8_t on = next(data);
    uint16_t m = T_DAC;
    if (on) {
        if (playing(m)) { clr8(m, TB_PLAYING); set8(m, TB_PAUSED); }
        for (int i = 0; i < 6; i++) {
            m += TRACK_SIZE;
            if (!playing(m)) continue;
            clr8(m, TB_PLAYING);
            set8(m, TB_PAUSED);
            SoundYmFree(m, 0xB4, 0);
            SoundNoteOff(m);
        }
        for (int i = 0; i < 3; i++) {
            m += TRACK_SIZE;
            if (!playing(m)) continue;
            clr8(m, TB_PLAYING);
            set8(m, TB_PAUSED);
            SoundPsgNoteOff(m);
        }
        return 0;
    }
    uint16_t sr = mask_irq();
    z80_take();
    uint8_t state = z80_ram_read8(Z80_STATE);
    uint8_t pan = z80_ram_read8(Z80_PAN_DRUM);
    uint8_t voice_pan = z80_ram_read8(Z80_PAN_VOICE);
    z80_give();
    cpu_set_sr(sr);
    d2_b(voice_pan);
    if (state) SoundYm2(0xB6, state & 0x80 ? voice_pan : pan);
    if (bit8(m, TB_PAUSED)) { set8(m, TB_PLAYING); clr8(m, TB_PAUSED); }
    for (int i = 0; i < 6; i++) {
        m += TRACK_SIZE;
        if (!bit8(m, TB_PAUSED)) continue;
        set8(m, TB_PLAYING);
        clr8(m, TB_PAUSED);
        if (flags(m) & TF_TAKEN) continue;
        if (channel(m) == 6) {
            sr = mask_irq();
            z80_take();
            uint8_t busy = z80_ram_read8(Z80_STATE);
            z80_give();
            cpu_set_sr(sr);
            if (busy) continue;
        }
        SoundYmChannel(m, 0xB4, tr8(m, TR_PAN));
    }
    for (int i = 0; i < 3; i++) {
        m += TRACK_SIZE;
        if (bit8(m, TB_PAUSED)) { set8(m, TB_PLAYING); clr8(m, TB_PAUSED); }
    }
    return 0;
}

/* $FF 2, the music's ten tracks' divider */
static int cmd_divider_all(uint16_t t, uint32_t *data)
{
    (void)t;
    uint8_t v = next(data);
    uint16_t m = T_DAC;
    for (int i = 0; i < 10; i++, m += TRACK_SIZE) tr8w(m, TR_DIVIDER, v);
    reg_d2 = 0xFFFF;                                 /* moveq #9, then dbf */
    return 0;
}

/* $FF 3, the music lowered (SoundDuck) by FM and PSG steps, unless it is already (with steps of
 * one not restored yet, the bytes are not skipped) */
static int cmd_duck(uint16_t t, uint32_t *data)
{
    (void)t;
    if (rd8(v_sndDuck)) {
        *data += 2;
        return 0;
    }
    wr8(v_sndDuck, 1);
    if (!(rd8(v_sndDuckFm) | rd8(v_sndDuckPsg))) {
        wr8(v_sndDuckFm, next(data));
        wr8(v_sndDuckPsg, next(data));
    }
    return 0;
}

/* $FF 4, the music restored, once it was lowered */
static int cmd_unduck(uint16_t t, uint32_t *data)
{
    (void)t; (void)data;
    if (rd8(v_sndDuck) == 2) wr8(v_sndDuck, 0x80);
    return 0;
}

/* $FF n, the extended commands (the 68k's table at $838B0, none ran in a recorded session) */
static int cmd_extended(uint16_t t, uint32_t *data)
{
    uint8_t n = next(data);
    switch (n) {
    case 0: return cmd_ssg(t, data);
    case 1: return cmd_pause_music(t, data);
    case 2: return cmd_divider_all(t, data);
    case 3: return cmd_duck(t, data);
    case 4: return cmd_unduck(t, data);
    default: call68k_missing(0x0838B0u + 4u * n); return 0;     /* past the table, not in the game */
    }
}
