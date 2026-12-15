/* The opening (modes $24 and $28), the story's text scrolling up, then the title's letters one
 * by one, each zoomed out of the middle of the screen and back. Alien Soldier's own code. */
#include "game.h"

#define FONT 0x0ED7A4u                   /* the letters' pictures, 64 bytes each (4 bits a pixel) */

/* the opening's RAM, at $FF0100 */
#define LETTER_TEXT 0x0100u              /* long, the next letter of the title */
#define ZOOM 0x0108u                     /* word, the letter's size (from $21, down by 4) */
#define LETTERS 0x010Au                  /* word, the title's letters left */
#define ZOOM_SHADE 0x010Cu               /* word, the backdrop's shade, an index times 2 */
#define LETTER 0x2380u                   /* the letter being zoomed, 8 bits a pixel ($80 bytes) */
#define TEXT_DELAY 0x00FCu               /* word, frames (in fours) before the next line */
#define TEXT_VRAM 0x00F6u                /* word, the next line's VRAM command */
#define TEXT_LINE 0x00F8u                /* long, the next line of the story */
#define TEXT_LINE2 0x0172u               /* long, the next line of the story's second layer */
#define TEXT_STATE 0x0178u               /* word, the story text's routine, an index times 2 */
#define CREDIT_STATE 0x0126u             /* word, IntroCredits' routine, an index times 2 */
#define CREDIT_TIME 0x0180u              /* word, down 1, or 2 on even frames, each frame */
#define CREDIT_DONE 0x0182u
#define CREDIT_LIST 0x0120u              /* long, the credits' next character (a word) */
#define CREDIT_VRAM 0x0184u              /* word, their next VRAM command */

/* `words` zero words to VRAM from the command, the interrupts masked */
static void clear_vram(uint32_t command, uint16_t words)
{
    /* charged by instruction (the 68000's times, move.w d1,(a0) 8 and dbf 10 a word) and by the
     * VDP's slots while the display runs (cpu_vdp_wait) */
    cpu_charge_insn(14);
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    cpu_charge_insn(12 + 12 + 20 + 28 + 8 + 8);
    vdp_ctrl16(0x8F02);
    vdp_ctrl(command);
    for (uint16_t i = 0; i < words; i++) { cpu_charge_insn(i + 1u < words ? 18 : 22); cpu_vdp_wait(1); vdp_data(0); }
    cpu_charge_insn(16);
    cpu_set_sr(sr);
}

/* $004840. Mode $24, VRAM's planes cleared, the opening's state, then mode $28. */
void IntroInit(void)
{
    clear_vram(0x40000001, 0x800);
    clear_vram(0x60000002, 0x800);
    wr16(0x00EC, 0);
    wr16(TEXT_STATE, 0);
    wr8((uint16_t)(v_vdpRegs + 0x25), 4);
    wr16(v_hintEffect, 0x44);
    wr16(v_hintState, 0);
    wr16(v_introLevel, 0);
    wr16(0xA904, 0);
    wr16(0xA900, 0);
    wr16(0xA90C, 0);
    cpu_charge_insn(20 + 20 + 16 + 16 + 16 + 20 + 3 * 16 + 20);
    ScrollTables();
    wr16(v_mode, (uint16_t)(rd16(v_mode) + 4));
    wr16(v_modeState, 0);
    cpu_charge_insn(16 + 16 + 16);
}

/* the opening's end ($005102), a fade to white, a sound, then state $18 */
void IntroEnd(void)
{
    /* charged by instruction (bclr 20, the moves to abs.w 16, jsr abs.l 20), paid before each
     * call, Intro's time */
    cpu_charge_insn(20 + 16 + 16 + 16 + 20);
    clr8(v_fadeComponents, 0);
    wr16(v_fadeMode, 2);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeComponents, 0xE000);
    FadeStep();
    cpu_charge_insn(8 + 20);
    QueueSound(1);
    wr16(v_modeState, 0x18);
    cpu_charge_insn(16 + 16);
}

/* a letter's 64 bytes from the font (4 bits a pixel) as 128 (8 bits, each nibble twice) */
static void expand_letter(uint32_t src, uint16_t to)
{
    for (int i = 0; i < 64; i++) {
        uint8_t b = bus_rd8(src++);
        uint8_t hi = b & 0xF0, lo = b & 0x0F;
        wr8(to++, (uint8_t)(hi >> 4 | hi));
        wr8(to++, (uint8_t)(lo << 4 | lo));
        reg_d2 = (reg_d2 & 0xFFFFFF00u) | lo;
    }
}

/* the title's next letter into LETTER */
static void next_letter(void)
{
    uint32_t text = rd32(LETTER_TEXT);
    uint8_t c = bus_rd8(text);
    wr32(LETTER_TEXT, text + 1);
    expand_letter(FONT + (uint16_t)(c << 6), LETTER);
}

static void clear_ram_longs(uint16_t at, uint16_t longs)
{
    do {
        wr32(at, 0);
        at += 4;
    } while (longs-- != 0);
}

/* the letters' tiles ($1000 bytes from $FF2080) to VRAM by a DMA now, the Z80 off the bus, the
 * display on, the next state */
static void letters_dma(void)
{
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    while (z80_busreq_bset()) {}
    vdp_ctrl16((uint16_t)(rd16((uint16_t)(v_vdpRegs + 2)) | 0x10));
    vdp_ctrl16(0x8F02);
    vdp_ctrl(0x93009405);
    vdp_ctrl16(0x9500);
    vdp_ctrl16(0x9688);
    vdp_ctrl16(0x977F);
    wr32(v_dmaCommand, 0x60000081);
    vdp_ctrl16(rd16(v_dmaCommand));
    vdp_ctrl16(rd16((uint16_t)(v_dmaCommand + 2)));
    vdp_ctrl16((uint16_t)(rd16((uint16_t)(v_vdpRegs + 2)) & ~0x10));
    while (!z80_busreq_bclr()) {}
    cpu_set_sr(sr);
    cpu_set_sr(0x2300);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $004D02. The backdrop's colours 1-5 of line 0 by ZOOM_SHADE. */
void ZoomShade(void)
{
    uint16_t i = rd16(ZOOM_SHADE);
    wr16((uint16_t)(v_palette + 2), rom16(0x004D30 + i));
    uint16_t c = rom16(0x004D1E + i);
    for (int k = 0; k < 4; k++) wr16((uint16_t)(v_palette + 4 + 2 * k), c);
}

/* the zoom's line scroll table ($FF9CE0 on both sides of its middle) for the size ZOOM, and its
 * DMA into the queue ($004E20) */
static void zoom_lines(void)
{
    uint16_t at = 0x9CE0, d0 = 0x70, d1 = 0x70, n;
    for (;;) {
        n = rd16(ZOOM);
        do {
            wr16(at, (uint16_t)(d0 - d1));
            at += 2;
            if (++d1 == 0xE0) goto up;
        } while (n-- != 0);
        d0++;
    }
up:
    at = 0x9CE0;
    d0 = 0x6F;
    d1 = 0x6F;
    for (;;) {
        n = rd16(ZOOM);
        do {
            at -= 2;
            wr16(at, (uint16_t)(d0 - d1));
            if ((int16_t)--d1 < 0) goto queue;
        } while (n-- != 0);
        d0--;
    }
queue:;
    uint16_t q = (uint16_t)(rd16(v_dmaQueue) - 0x10);
    wr16(v_dmaQueue, q);
    wr32(q, 0x94059300);
    wr32((uint16_t)(q + 4), 0x8F02977F);
    wr32((uint16_t)(q + 8), 0x96889500);
    wr32((uint16_t)(q + 12), 0x60000081);
}

/* the size's step, each pixel of the letter repeated */
static uint16_t zoom_repeat(void)
{
    return (uint16_t)((uint16_t)((uint16_t)(rd16(ZOOM) + 1) >> 1) - 1);
}

/* the next state of $004D42 and $004FD6, the shade a step on, the size 4 less, $A00 bytes of
 * the letters' tiles cleared */
static void zoom_step(void)
{
    wr16(ZOOM_SHADE, (uint16_t)(rd16(ZOOM_SHADE) + 2));
    ZoomShade();
    wr16(ZOOM, (uint16_t)(rd16(ZOOM) - 4));
    clear_ram_longs(0x1000, 0x27F);
}

/* $004D42. State 9, the letter drawn at its size into the tiles (its left half mirrored to the
 * left from $FF14C3, its right half from $FF1500), until the size is 1, then the next letter,
 * or after the last the title's letters to VRAM. */
void ZoomIn(void)
{
    if (rd16(ZOOM) == 1) {
        QueueSoundUnless2(0x12);
        wr16(ZOOM, 0x21);
        wr16(ZOOM_SHADE, 0);
        clear_ram_longs(0x1000, 0x27F);
        wr16(LETTERS, (uint16_t)(rd16(LETTERS) - 1));
        if (rd16(LETTERS)) {
            next_letter();
            return;
        }
        uint32_t title = 0x004FC8;
        uint16_t to = 0x2080;
        for (int i = 0; i < 13; i++, to += 0x80) expand_letter(FONT + (uint16_t)(bus_rd8(title++) << 6), to);
        letters_dma();
        return;
    }
    zoom_step();
    uint16_t a0 = 0x2384, a1 = 0x14C3, a2 = 0x14C3, rep = zoom_repeat(), n;
    for (int row = 0; row < 16; row++) {
        for (int x = 0; x < 4; x++) {
            uint8_t c = rd8(--a0);
            n = rep;
            do {
                wr8(a1, c);
                if (!(a1 & 3)) {
                    a1 -= 0x3C;
                    if (a1 < 0x1000) goto next_row;
                }
                a1--;
            } while (n-- != 0);
        }
    next_row:
        a0 += 0xC;
        a2 += 4;
        a1 = a2;
    }
    a0 = 0x2384;
    a1 = a2 = 0x1500;
    for (int row = 0; row < 16; row++) {
        for (int x = 0; x < 4; x++) {
            uint8_t c = rd8(a0++);
            reg_d2 = (reg_d2 & 0xFFFFFF00u) | c;
            n = rep;
            do {
                wr8(a1++, c);
                if (!(a1 & 3)) {
                    a1 += 0x3C;
                    if (a1 >= 0x1A00) goto next_row2;
                }
            } while (n-- != 0);
        }
    next_row2:
        a0 += 4;
        a2 += 4;
        a1 = a2;
    }
    zoom_lines();
}

/* $004FD6. State 10, the whole title drawn at its size the same way, until the size is 1, then
 * a sound, and $1C0 frames. */
void ZoomOut(void)
{
    if (rd16(ZOOM) == 1) {
        QueueSoundUnless2(0x38);
        wr16(v_introTimer, 0x1C0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        return;
    }
    zoom_step();
    uint16_t a0 = 0x2384, a2 = 0x2384, a1 = 0x14C3, a3 = 0x14C3, rep = zoom_repeat(), n;
    for (int row = 0; row < 16; row++) {
        for (int x = 0; x < 0x34; x++) {
            uint8_t c = rd8(--a0);
            n = rep;
            do {
                wr8(a1, c);
                if (!(a1 & 3)) {
                    a1 -= 0x3C;
                    if (a1 < 0x1000) goto next_row;
                }
                a1--;
            } while (n-- != 0);
            if (!(a0 & 7)) {
                a0 -= 0x78;
                if (a0 < 0x1A00) goto next_row;
            }
        }
    next_row:
        a2 += 8;
        a0 = a2;
        a3 += 4;
        a1 = a3;
    }
    a0 = a2 = 0x2384;
    a1 = a3 = 0x1500;
    for (int row = 0; row < 16; row++) {
        for (int x = 0; x < 0x34; x++) {
            uint8_t c = rd8(a0++);
            reg_d2 = (reg_d2 & 0xFFFFFF00u) | c;
            n = rep;
            do {
                wr8(a1++, c);
                if (!(a1 & 3)) {
                    a1 += 0x3C;
                    if (a1 >= 0x1A00) goto next_row2;
                }
            } while (n-- != 0);
            if (!(a0 & 7)) {
                a0 += 0x78;
                if (a0 >= 0x2E00) goto next_row2;
            }
        }
    next_row2:
        a2 += 8;
        a0 = a2;
        a3 += 4;
        a1 = a3;
    }
    zoom_lines();
}

/* the opening's palette from its copy, at the level v_introLevel (one less than 64 colours) */
static void intro_tint(uint16_t level)
{
    TintColours(level, 0x3E, 0xE000, (uint16_t)(v_palette + 2));
}

/* $00498A. State 0, the opening's timer. */
void IntroStart(void)
{
    wr16(v_introTimer, 0x2900);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $004998. State 1, a sound at $18C0. */
void IntroSound(void)
{
    /* charged by instruction (cmpi.w #,abs.l 20, bne.w, move.b # 8, jsr abs.l 20, addq.w #,abs.w
     * 16, rts 16), the median was 46 */
    if (rd16(v_introTimer) != 0x18C0) { cpu_charge_insn(20 + 10 + 16); return; }
    cpu_charge_insn(20 + 12 + 8 + 20);
    QueueSound(1);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
    cpu_charge_insn(16 + 16);
}

/* $0049B4. State 2, at $1880, the level 0. */
void IntroWait(void)
{
    if (rd16(v_introTimer) != 0x1880) return;
    wr16(v_introLevel, 0);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $0049CE. State 3, darker a level every 4 frames down to -14, then the letters' tiles' jobs. */
void IntroDarken(void)
{
    if (rd16(v_vblankCount) & 3) return;
    wr16(v_introLevel, (uint16_t)(rd16(v_introLevel) - 2));
    intro_tint(rd16(v_introLevel));
    if (rd16(v_introLevel) != 0xFFF2) return;
    uint32_t list = 0x0048DA;
    NextJob(&list);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $004A16. State 4, dark until the jobs are done, then the picture's set-up. */
void IntroJobs(void)
{
    intro_tint(0xFFF2);
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr32(0xA940, 0x011346);
    wr16(0xA946, 0);
    wr16(0xA908, 0);
    wr16(0xA90C, 0);
    wr16(0xA948, 0);
    wr16(0xA944, 0x1F);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $004A5C. State 5, the picture drawn four steps a frame, when done its palette, a sound. */
void IntroPicture(void)
{
    intro_tint(0xFFF2);
    DrawNextRow();
    DrawNextRow();
    DrawNextRow();
    DrawNextRow();
    if ((int16_t)rd16(0xA944) >= 0) return;
    PaletteFromList(0x00B944);
    wr16(v_introLevel, 0xFFF2);
    intro_tint(rd16(v_introLevel));
    QueueSound(0x88);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $004ACE. State 6, brighter a level every 4 frames up to 0. */
void IntroBrighten(void)
{
    if (rd16(v_vblankCount) & 3) return;
    wr16(v_introLevel, (uint16_t)(rd16(v_introLevel) + 2));
    intro_tint(rd16(v_introLevel));
    if (rd16(v_introLevel)) return;
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $004B08. State 7, a sound at $80. */
void IntroSound2(void)
{
    if (rd16(v_introTimer) != 0x80) return;
    QueueSound(1);
    wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
}

/* $004B24. State 8, at 0, the screen for the title's letters (the planes' first tiles cleared,
 * the palette, a line of text, the zoom's H-interrupt), the first letter, its DMA. */
void IntroTitle(void)
{
    if (rd16(v_introTimer)) return;
    QueueSound(4);
    clr8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0);
    wr8((uint16_t)(v_vdpRegs + 0x25), 0);
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr8((uint16_t)(v_vdpRegs + 0x17), 0);
    wr16(0xA940, 0x4000);
    wr16(0xA946, 0);
    FillPlane();
    wr16(0xA940, 0x6000);
    wr16(0xA946, 0);
    FillPlane();
    vdp_ctrl16(0x8F02);
    vdp_ctrl(0x40000000);
    for (int i = 0; i < 0x20; i++) vdp_data(0);
    uint32_t copy;
    LoadColours(0x00BA4A, &copy);
    DrawText(0x8300, 0x4680, 0x004CCC);
    wr16(v_hintEffect, 0x3C);
    wr16(v_hintState, 0);
    wr16(ZOOM, 0x21);
    wr16(ZOOM_SHADE, 0);
    ZoomShade();
    wr16(0x8090, 0x10);
    wr16(LETTERS, 0x0C);
    clear_ram_longs(0x1000, 0x77F);
    wr32(LETTER_TEXT, 0x004CF5);
    next_letter();
    wr16((uint16_t)(v_palette + 0x82), 2);
    for (int k = 0; k < 4; k++) wr16((uint16_t)(v_palette + 0x84 + 2 * k), 0xA);
    letters_dma();
}

/* $0050F8. State 11, the timer's end, then IntroEnd. */
void IntroLast(void)
{
    wr16(v_introTimer, (uint16_t)(rd16(v_introTimer) - 1));
    if (rd16(v_introTimer)) return;
    IntroEnd();
}

/* $005130. State 12, when the fade to white is over, the display off and mode $14. */
void IntroLeave(void)
{
    if (!bit8(v_fadeComponents, 1)) return;
    clr8(v_fadeComponents, 1);
    clr8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0);
    wr16(v_mode, 0x14);
    wr16(v_modeState, 0);
}

/* $00495E. The opening's timer down one, then its state's routine (the table at $4970). */
void IntroState(void)
{
    cpu_charge_insn(20 + 12 + 12 + 12 + 8);   /* by instruction (subq.w #,abs.l, move.w abs.w, lea, adda.w, jmp), the median was 66 */
    wr16(v_introTimer, (uint16_t)(rd16(v_introTimer) - 1));
    uint16_t i = rd16(v_modeState);
    uint32_t at = 0x004970 + (uint32_t)(int32_t)(int16_t)i;
    uint32_t to = at + (uint32_t)(int32_t)(int16_t)rom16(at);
    switch (to & 0xFFFF) {
    case 0x498A: IntroStart(); break;
    case 0x4998: IntroSound(); break;
    case 0x49B4: IntroWait(); break;
    case 0x49CE: IntroDarken(); break;
    case 0x4A16: IntroJobs(); break;
    case 0x4A5C: IntroPicture(); break;
    case 0x4ACE: IntroBrighten(); break;
    case 0x4B08: IntroSound2(); break;
    case 0x4B24: IntroTitle(); break;
    case 0x4D42: ZoomIn(); break;
    case 0x4FD6: ZoomOut(); break;
    case 0x50F8: IntroLast(); break;
    case 0x5130: IntroLeave(); break;
    default: call68k(to); break;
    }
}

/* $0058A8. The story's text, its colours, its first lines. */
void StoryTextStart(void)
{
    wr16((uint16_t)(v_palette + 0x42), 0x200);
    wr16((uint16_t)(v_palette + 0x62), 2);
    wr16((uint16_t)(v_palette + 0x44), 0xEEE);
    wr16((uint16_t)(v_palette + 0x64), 0xEE);
    wr16((uint16_t)(v_palette + 0xC2), 0x200);
    wr16((uint16_t)(v_palette + 0xE2), 2);
    wr16((uint16_t)(v_palette + 0xC4), 0xEEE);
    wr16((uint16_t)(v_palette + 0xE4), 0xEE);
    wr32(TEXT_LINE, 0x005A36);
    wr32(TEXT_LINE2, 0x00675D);
    wr16(TEXT_VRAM, 0x4C88);
    wr16(TEXT_DELAY, 1);
    wr16(TEXT_STATE, (uint16_t)(rd16(TEXT_STATE) + 2));
}

/* $005904. The story's text colours, the second flickering on odd frames. */
void StoryTextColours(void)
{
    /* charged by instruction (move.w #,abs.w 16, move.w abs.w 12, andi.w 8, the bne.s, rts 16),
     * the median was 110 */
    cpu_charge_insn(16 + 16 + 12 + 8 + (rd16(v_vblankCount) & 1 ? 10 : 8) + 16 + 16 + 16);
    wr16((uint16_t)(v_palette + 0x42), 0x200);
    wr16((uint16_t)(v_palette + 0x62), 2);
    if (rd16(v_vblankCount) & 1) {
        wr16((uint16_t)(v_palette + 0x44), 0xEEA);
        wr16((uint16_t)(v_palette + 0x64), 0xEA);
        return;
    }
    wr16((uint16_t)(v_palette + 0x44), 0xEEE);
    wr16((uint16_t)(v_palette + 0x64), 0xEE);
}

/* $005936. The story scrolling up a line every 4 frames, every $18 of those its next line ($FE
 * a blank one), with the second layer's (its leading blanks skipped), and a blank line under. */
void StoryTextScroll(void)
{
    /* charged by instruction, paid before each call (bsr.w 18, move.w abs.w 12, andi.w 8, the
     * branches, subq.w #,abs.w 16 and abs.l 20, move.w #,abs.l 20, move.w abs.l 16, movea.l abs.l
     * 20, cmpi.b #,(a0) 12, jsr abs.l 20, a blank of the second layer 38, addi.l #,abs.l 32,
     * addi.w #,abs.l 24, cmpi.w #,abs.l 20, rts 16), the fit was 18 on entry, 46 on leaving,
     * also on the frames it draws */
    cpu_charge_insn(18);
    StoryTextColours();
    if (rd16(v_vblankCount) & 3) { cpu_charge_insn(12 + 8 + 10 + 16); return; }
    wr16(0xA904, (uint16_t)(rd16(0xA904) - 1));
    wr16(TEXT_DELAY, (uint16_t)(rd16(TEXT_DELAY) - 1));
    if (rd16(TEXT_DELAY)) { cpu_charge_insn(12 + 8 + 12 + 16 + 20 + 10 + 16); return; }
    cpu_charge_insn(12 + 8 + 12 + 16 + 20 + 12 + 20 + 8 + 16 + 20 + 12);
    wr16(TEXT_DELAY, 0x18);
    uint32_t line = rd32(TEXT_LINE);
    if (bus_rd8(line) == 0xFE) {
        cpu_charge_insn(8 + 12 + 20);
        DrawText(0xC300, rd16(TEXT_VRAM), 0x005A14);
        cpu_charge_insn(10);
    } else {
        cpu_charge_insn(10 + 8 + 16 + 20 + 8);
        uint16_t vram = rd16(TEXT_VRAM), n = 0x1F;
        uint32_t line2 = rd32(TEXT_LINE2);
        do {
            if (bus_rd8(line2)) {
                cpu_charge_insn(8 + 10 + 20);
                DrawText(0xE300, vram, line2);
                break;
            }
            cpu_charge_insn(38 + (n ? 0 : 4 + 10));
            line2++;
            vram = (uint16_t)(vram + 2);
        } while (n-- != 0);
        wr32(TEXT_LINE2, rd32(TEXT_LINE2) + 0x22);
        cpu_charge_insn(32 + 8 + 16 + 20 + 20);
        DrawText(0xC300, rd16(TEXT_VRAM), rd32(TEXT_LINE));
        wr32(TEXT_LINE, rd32(TEXT_LINE) + 0x22);
        cpu_charge_insn(32);
    }
    uint16_t vram = (uint16_t)(rd16(TEXT_VRAM) + 0x80);
    cpu_charge_insn(8 + 16 + 8 + 8 + (vram >= 0x5000 ? 8 + 8 : 10) + 12 + 20);
    if (vram >= 0x5000) vram = (uint16_t)(vram - 0x1000);
    DrawText(0xC300, vram, 0x005A14);
    wr16(TEXT_VRAM, (uint16_t)(rd16(TEXT_VRAM) + 0x180));
    if (rd16(TEXT_VRAM) < 0x5000) { cpu_charge_insn(24 + 20 + 10 + 16); return; }
    wr16(TEXT_VRAM, (uint16_t)(rd16(TEXT_VRAM) - 0x1000));
    cpu_charge_insn(24 + 20 + 12 + 24 + 16);
}

/* $00588C. The story's text (TEXT_STATE, the table at $58A4), but in state $18. */
void StoryText(void)
{
    /* charged by instruction (cmpi.w #,abs.w 16, beq.w, move.w abs.l 16, lea 12, adda.w 12, jmp
     * 8, or the rts 16), the median was 78 */
    if (rd16(v_modeState) == 0x18) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 12 + 16 + 12 + 12 + 8);
    uint16_t i = rd16(TEXT_STATE);
    uint32_t at = 0x0058A4 + (uint32_t)(int32_t)(int16_t)i;
    uint32_t to = at + (uint32_t)(int32_t)(int16_t)rom16(at);
    switch (to & 0xFFFF) {
    case 0x58A8: StoryTextStart(); break;
    case 0x5936: StoryTextScroll(); break;
    default: call68k(to); break;
    }
}

/* $0074AC. The credits' line, its title, then the characters to DMA one by one. */
void CreditsStart(void)
{
    DrawTextTall82(0xC580, 0x6C80, 0x007602);
    wr32(CREDIT_LIST, 0x14A636);
    wr16(CREDIT_VRAM, 0x7C00);
    wr16(CREDIT_TIME, 0);
    wr16(CREDIT_DONE, 0);
    wr16(CREDIT_STATE, (uint16_t)(rd16(CREDIT_STATE) + 2));
}

/* $0074E6. Each $10 frames (by CREDIT_TIME), the next character's tiles ($40 words of the font
 * at $1412B6, the character less $20) by DMA, until a negative word. */
void CreditsType(void)
{
    /* charged by instruction, paid before the call (move.w abs.l 16, sub.w abs.l 16, cmpi.w # 8,
     * the bcs.w, subi.w #,abs.l 24, movea.l abs.l 20, move.w (a0) 8, subi.w # 8, ext.l 4, lsl.l
     * #7 22, addi.l # 16, jsr (d16,pc) 18, nop 4, addi.w # 8, cmpi.w # 8, the bne.s, move.w
     * d0,abs.l 16, addq.l #,abs.l 24, tst.w (a0) 8, bpl.w, addq.w #,abs.l 20, rts 16), the median
     * was 68 */
    if ((uint16_t)(rd16(CREDIT_DONE) - rd16(CREDIT_TIME)) < 0x10) { cpu_charge_insn(16 + 16 + 8 + 10 + 16); return; }
    cpu_charge_insn(16 + 16 + 8 + 12 + 24 + 20 + 8 + 8 + 4 + 22 + 16 + 16 + 18);
    wr16(CREDIT_DONE, (uint16_t)(rd16(CREDIT_DONE) - 0x10));
    uint16_t c = (uint16_t)(bus_rd16(rd32(CREDIT_LIST)) - 0x20);
    QueueDmaFrom(((uint32_t)(int32_t)(int16_t)c << 7) + 0x1412B6, rd16(CREDIT_VRAM));
    uint16_t vram = (uint16_t)(rd16(CREDIT_VRAM) + 0x80);
    cpu_charge_insn(4 + 16 + 8 + 8 + (vram == 0x8000 ? 8 + 8 : 10) + 16 + 24 + 20 + 8);
    if (vram == 0x8000) vram = 0x7000;
    wr16(CREDIT_VRAM, vram);
    wr32(CREDIT_LIST, rd32(CREDIT_LIST) + 2);
    if ((int16_t)bus_rd16(rd32(CREDIT_LIST)) >= 0) { cpu_charge_insn(10 + 16); return; }
    wr16(CREDIT_STATE, (uint16_t)(rd16(CREDIT_STATE) + 2));
    cpu_charge_insn(12 + 20 + 16);
}

/* $007558. The credits' line done. */
void CreditsDone(void)
{
}

/* $007484. The opening's credits line (CREDIT_STATE, the table at $74A6). */
void IntroCredits(void)
{
    /* charged by instruction (subq.w #,abs.l 20, btst #,abs.w 16, the bne.s, move.w abs.l 16, lea
     * 12, adda.w 12, jmp 8), the median was 96 */
    cpu_charge_insn(20 + 16 + (rd8((uint16_t)(v_gameFrames + 1)) & 1 ? 10 : 8 + 20) + 16 + 12 + 12 + 8);
    wr16(CREDIT_TIME, (uint16_t)(rd16(CREDIT_TIME) - 1));
    if (!(rd8((uint16_t)(v_gameFrames + 1)) & 1)) wr16(CREDIT_TIME, (uint16_t)(rd16(CREDIT_TIME) - 1));
    uint16_t i = rd16(CREDIT_STATE);
    uint32_t at = 0x0074A6 + (uint32_t)(int32_t)(int16_t)i;
    uint32_t to = at + (uint32_t)(int32_t)(int16_t)rom16(at);
    switch (to & 0xFFFF) {
    case 0x74AC: CreditsStart(); break;
    case 0x74E6: CreditsType(); break;
    case 0x7558: CreditsDone(); break;
    default: call68k(to); break;
    }
}

/* $0048FC. Mode $28, the opening's frame, Start (once the fade in is over, the jobs done)
 * ends it. */
void Intro(void)
{
    /* charged by instruction (btst #,abs.w 16, tst.w abs.l 16, tst.w abs.w 12, the branches,
     * jsr abs.l 20, bsr.w 18, addq.w #,abs.w 16), paid before each call, the fit was 346 on
     * entry, 118 on leaving */
    uint32_t c = 16;
    if (!bit8(v_fadeComponents, 0)) c += 10;
    else if (c += 8 + 16, rd16(v_introLevel)) c += 10;
    else if (c += 8 + 12, (int16_t)rd16(v_jobKind) < 0) c += 10;
    else if (c += 8 + 16, rd8(v_padPressed) & 0x80) {
        cpu_charge_insn(c + 10);                          /* bne.w to the end's code */
        IntroEnd();
        return;
    } else c += 12;
    cpu_charge_insn(c + 20);
    MoveObjects();
    cpu_charge_insn(20);
    SpritesStart();
    cpu_charge_insn(20);
    DrawListStart();
    cpu_charge_insn(20);
    RunObjects();
    cpu_charge_insn(18);
    IntroState();
    cpu_charge_insn(18);
    StoryText();
    cpu_charge_insn(18);
    IntroCredits();
    cpu_charge_insn(20);
    DrawListEnd();
    cpu_charge_insn(20);
    BuildSprites();
    cpu_charge_insn(20);
    FadeStep();
    cpu_charge_insn(20);
    ScrollTables();
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    cpu_charge_insn(16 + 16);                             /* addq.w, rts */
}

/* $00BA00. Colours from a list (a byte offset into the palette, a count less one, the colours)
 * into the palette and its copy, the list's end, and (*copy) the copy's. */
uint32_t LoadColours(uint32_t list, uint32_t *copy)
{
    /* charged by instruction (the 68000's times, 80, 34 a colour), the median was 620, a short
     * list's (a 64-colour list is 2,276) */
    uint16_t at = (uint16_t)(v_palette + bus_rd8(list));
    uint16_t n = bus_rd8(list + 1);
    list += 2;
    cpu_charge_insn(80 + (n + 1u) * 34 + 4 + 16);
    do {
        wr16(at, bus_rd16(list));
        wr16((uint16_t)(at + 0x80), bus_rd16(list));
        at += 2;
        list += 2;
    } while (n-- != 0);
    *copy = 0xFFFF0000u | (uint16_t)(at + 0x80);
    return list;
}

/* $00B9EA. LoadColours, colour 6 of lines 1 and 3 ($FFE36C, $FFE3EC) then as line 3's was. */
void LoadColoursKeep(uint32_t list)
{
    wr16(0x8040, rd16((uint16_t)(v_palette + 0xEC)));
    uint32_t copy;
    LoadColours(list, &copy);
    wr16((uint16_t)(v_palette + 0x6C), rd16(0x8040));
    wr16((uint16_t)(v_palette + 0xEC), rd16(0x8040));
}

/* $00B900. A screen's palette, each line's colour 0 black, the colours of $BA2A, then of each
 * list a word list names ($B9EA plus the word, until 0). */
void PaletteFromList(uint32_t lists)
{
    for (int line = 0; line < 4; line++) {
        wr16((uint16_t)(v_palette + 0x20 * line), 0);
        wr16((uint16_t)(v_palette + 0x80 + 0x20 * line), 0);
    }
    uint32_t copy;
    LoadColours(0x00BA2A, &copy);
    for (;;) {
        uint16_t w = bus_rd16(lists);
        lists += 2;
        if (!w) return;
        LoadColours(0x00B9EA + (uint32_t)(int32_t)(int16_t)w, &copy);
    }
}
