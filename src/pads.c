/* The pads. Each vertical blank ReadPads reads both 3-button pads through the I/O chip, the Z80
 * held off its bus meanwhile, and keeps for each the buttons held, newly pressed and newly
 * released (v_padHeld, v_padPressed, v_padReleased, pad 1 at the address, pad 2 at the next).
 * Bits, 0 up, 1 down, 2 left, 3 right, 4 B, 5 C, 6 A, 7 Start. In a game the controls page can
 * give A, B and C to other buttons (v_buttonMap). The same code as Gunstar Heroes' (gunstars'
 * src/pads.c). */
#include "game.h"

#define TH 0x40                 /* the select line of a pad's port */
#define PAD_3BUTTON 0x0D        /* the device ID of a 3-button pad */
#define BUT_B 4
#define BUT_C 5
#define BUT_A 6

/* $0033A4. No pause, the pads as all held (so nothing reads as newly pressed), then read. */
void ResetPads(void)
{
    wr8(v_pauseFlags, 0);
    wr16(v_padHeld, 0xFFFF);
    wr16(v_padPressed, 0);
    wr16(v_padReleased, 0);
    ReadPads();
}

/* $0033BA. Both pads, with the Z80 off the bus (the I/O chip is behind it). */
void ReadPads(void)
{
    /* charged by instruction (the 68000's times, bset and bclr on $A11100 24, their branches 8 or
     * 10 a spin), the median was 150, one spin of the oracle's Z80 bus release */
    /* paid as the instructions run, so that the Z80 is held from the first bset's start to the
     * first bclr's (the release), as on the oracle */
    uint32_t c = 24 + 10;                                 /* (the oracle's Z80 lets the bus go after its instruction, one spin the median, the HAL grants at once) */
    while (z80_busreq_bset()) c += 24 + 10;
    cpu_charge_insn(c + 24 + 8 + 18);
    ReadPad1();
    cpu_charge_insn(18);
    ReadPad2();
    c = 24 + 10;                                          /* (the release spins once on the oracle too, 576 cycles from ReadPad2 to VBlankDma, out/cycles/f60time.py) */
    while (!z80_busreq_bclr()) c += 24 + 10;
    cpu_charge_insn(c + 24 + 8 + 16);
}

/* One pad, the ID its port answers, and with a 3-button pad its buttons (remapped), the ones
 * pressed since the last frame and the ones released, anything else reads as no buttons. */
static void read_pad(int pad, uint32_t port)
{
    /* charged by instruction as it runs (the 68000's times, three lea 28, the bsr.w 18), so the
     * time between PadId and RemapButtons falls there as on BlastEm, the median was 258 */
    cpu_charge_insn(8 + 12 + 8 + 18);
    uint8_t id = PadId(port);
    wr8(v_padId + pad, id);
    if (id != PAD_3BUTTON) {                                     /* (ReadPad1 branches to ReadPad2's clears) */
        cpu_charge_insn(12 + 8 + 12 + (pad ? 0 : 10) + 12 + 16 + 16 + 16);
        wr8(v_padHeld + pad, 0);
        wr8(v_padPressed + pad, 0);
        wr8(v_padReleased + pad, 0);
        return;
    }
    io_write8(port, 0);
    uint8_t buttons = (uint8_t)(io_read8(port) << 2) & 0xC0;    /* Start and A */
    io_write8(port, TH);
    buttons |= io_read8(port) & 0x3F;                            /* C, B and the d-pad */
    cpu_charge_insn(12 + 8 + 10 + 12 + 4 + 4 + 8 + 4 + 4 + 8 + 12 + 4 + 4 + 8 + 8 + 4 + 4 + 18);
    buttons = RemapButtons((uint8_t)~buttons, (uint16_t)(v_buttonMap + pad));
    uint8_t old = rd8(v_padHeld + pad), changed = old ^ buttons;
    reg_d2 = (reg_d2 & ~0xFFu) | changed;
    wr8(v_padHeld + pad, buttons);
    wr8(v_padReleased + pad, old & changed);
    wr8(v_padPressed + pad, buttons & changed);
    cpu_charge_insn(8 + 4 + 4 + 8 + 4 + 12 + 4 + 12 + 16);
}

/* $0033D8 */
void ReadPad1(void) { read_pad(0, PAD1_DATA); }

/* $0033FA */
void ReadPad2(void) { read_pad(1, PAD2_DATA); }

/* $003462. In a game (v_pauseFlags bit 6), A, B and C each take the raw button whose bit the
 * map names, map[0] for A, map[2] for B, map[4] for C. */
uint8_t RemapButtons(uint8_t buttons, uint16_t map)
{
    /* charged by instruction (the 68000's times), the third copy is CopyBit's code run on into
     * (not a call, its 42 cycles are this routine's in the records), the median was 126 */
    if (!(rd8(v_pauseFlags) & 0x40)) { cpu_charge_insn(16 + 10 + 16); return buttons; }
    uint8_t raw = buttons;
    buttons = CopyBit(buttons, raw, BUT_A, rd8(map));
    buttons = CopyBit(buttons, raw, BUT_B, rd8((uint16_t)(map + 2)));
    reg_d2 = (reg_d2 & ~0xFFu) | BUT_C;
    uint8_t from = rd8((uint16_t)(map + 4));
    cpu_charge_insn(16 + 12 + 4 + 8 + 8 + 18 + 8 + 12 + 18 + 8 + 12 + 6 + ((raw >> (from & 31)) & 1 ? 12 + 6 : 10 + 8) + 16);   /* beq.w, bset or bclr d2,d0 (6 or 8), rts */
    if ((raw >> (from & 31)) & 1) return (uint8_t)(buttons | 1u << BUT_C);
    return (uint8_t)(buttons & ~(1u << BUT_C));
}

/* $00348C. Bit `to` of buttons set to bit `from` of raw. */
uint8_t CopyBit(uint8_t buttons, uint8_t raw, uint8_t to, uint8_t from)
{
    if ((raw >> (from & 31)) & 1) return (uint8_t)(buttons | 1u << (to & 31));
    return (uint8_t)(buttons & ~(1u << (to & 31)));
}

/* $00349A. The device on a port, Sega's way, two bits from the d-pad lines with TH high, two
 * with it low. */
uint8_t PadId(uint32_t port)
{
    io_write8(port, TH);
    uint8_t high = io_read8(port);
    high |= (uint8_t)(high << 1);
    uint8_t id = (high & 8) | ((uint8_t)(high << 1) & 4);
    io_write8(port, 0);
    uint8_t low = io_read8(port);
    low |= low >> 1;
    reg_d2 = (reg_d2 & ~0xFFu) | ((low >> 1) & 2);
    return id | ((low >> 1) & 2) | (low & 1);
}
