/* H-interrupt effects. Each frame HintEffect runs the effect v_hintEffect names (an index times
 * 4). The first time (v_hintState 0) an effect sets the H-interrupt counter (register 10), runs
 * a command list that copies its handler into work RAM at v_hintCode (the H-interrupt vector),
 * and turns H-interrupts on (register 0 bit 4), each frame it writes registers again and points
 * a6 (reg_a6) at the table its handler reads, line by line. Treasure's engine, the scheme of
 * gunstars' src/hint.c, with Alien Soldier's 23 effects. */
#include "game.h"

#define RTE 0x4E73
#define HINT_ENABLE 0x10                 /* register 0 */
#define EFFECT_TABLE 0x001360u
#define REG(n) (v_vdpRegs + 2 * (n))
/* command lists that copy a handler to v_hintCode */
#define HANDLER_1418 0x001418u
#define HANDLER_1528 0x001528u
#define HANDLER_1594 0x001594u
#define HANDLER_16E6 0x0016E6u
#define HANDLER_1764 0x001764u
#define HANDLER_183C 0x00183Cu
#define HANDLER_193E 0x00193Eu
#define HANDLER_19CC 0x0019CCu
#define HANDLER_1AC8 0x001AC8u
#define HANDLER_1B6E 0x001B6Eu
#define HANDLER_1C6C 0x001C6Cu

uint32_t reg_a6;

/* $001356 */
void HintEffect(void)
{
    uint32_t effect = rom32(EFFECT_TABLE + rd16(v_hintEffect));
    switch (effect) {
    case SYM_HintNone: HintNone(); break;
    case SYM_HintLines0: HintLines0(); break;
    case SYM_HintLines1: HintLines1(); break;
    case SYM_HintLines1Regs: HintLines1Regs(); break;
    case SYM_HintLines7: HintLines7(); break;
    case SYM_HintLines7b: HintLines7b(); break;
    case SYM_HintLines1c: HintLines1c(); break;
    case SYM_HintScroll: HintScroll(); break;
    case SYM_HintBands0: HintBands0(); break;
    case SYM_HintBands1: HintBands1(); break;
    case SYM_HintBands3: HintBands3(); break;
    case SYM_HintBands7: HintBands7(); break;
    case SYM_HintPlanes: HintPlanes(); break;
    case SYM_HintSplit: HintSplit(); break;
    case SYM_HintWater: HintWater(); break;
    case SYM_HintLine3: HintLine3(); break;
    case SYM_HintLine3b: HintLine3b(); break;
    case SYM_HintRows1: HintRows1(); break;
    case SYM_HintRows0: HintRows0(); break;
    case SYM_HintHalf: HintHalf(); break;
    default: call68k_missing(effect); break;
    }
}

/* the first frame of an effect, v_hintState moves on */
static int first(void)
{
    if (rd16(v_hintState)) return 0;
    wr16(v_hintState, (uint16_t)(rd16(v_hintState) + 4));
    return 1;
}

/* the handler copied into RAM, and H-interrupts on (register 0's shadow) */
static void install(uint32_t handler)
{
    RunCommands(handler);
    wr8(REG(0) + 1, rd8(REG(0) + 1) | HINT_ENABLE);
}

/* the usual first frame, register 10 set to `line` and written, the handler, register 0 written */
static void start(uint8_t line, uint32_t handler)
{
    wr8(REG(10) + 1, line);
    vdp_ctrl16(rd16(REG(10)));
    install(handler);
    vdp_ctrl16(rd16(REG(0)));
}

/* $0013BC. H-interrupts off (register 0's bit 4), and a bare rte for a handler. */
void HintNone(void)
{
    if (!first()) return;
    wr8(REG(0) + 1, rd8(REG(0) + 1) & (uint8_t)~HINT_ENABLE);
    vdp_ctrl16(rd16(REG(0)));
    wr16(v_hintCode, RTE);
}

/* $0013DE. Every line, the table at $FF9E00. */
void HintLines0(void)
{
    if (first()) start(0, HANDLER_1418);
    reg_a6 = 0xFFFF9E00;
}

/* $001436. Every other line, the table at $FF9E00, registers 0 and 10 written each frame. */
void HintLines1Regs(void)
{
    if (first()) start(1, HANDLER_1418);
    vdp_ctrl16(rd16(REG(0)));
    vdp_ctrl16(rd16(REG(10)));
    reg_a6 = 0xFFFF9E00;
}

/* $00147E. Every eighth line, the table at $FF9E00. */
void HintLines7(void)
{
    if (first()) start(7, HANDLER_1418);
    reg_a6 = 0xFFFF9E00;
}

/* $0014B6. Every eighth line, the table at $FF9FC0. */
void HintLines7b(void)
{
    if (first()) start(7, HANDLER_1418);
    reg_a6 = 0xFFFF9FC0;
}

/* $0014EE. Every line, the second handler, the table at $FF9E00. */
void HintBands0(void)
{
    if (first()) start(0, HANDLER_1528);
    reg_a6 = 0xFFFF9E00;
}

/* $001546. The handler from $1594 on the line v_hintLine ($FFC66B) gives, written each frame
 * with the first column's vertical scroll of plane B. */
void HintScroll(void)
{
    if (first()) {
        vdp_ctrl16(rd16(REG(10)));
        install(HANDLER_1594);
        vdp_ctrl16(rd16(REG(0)));
    }
    vdp_ctrl(0x40020010);                                    /* VSRAM 2 */
    vdp_data(rd16(0xEC04));
    wr8(REG(10) + 1, rd8(0xC66B));
    vdp_ctrl16(rd16(REG(10)));
}

/* $0015BC. Every other line, the second handler, the table at $FF9E00. */
void HintBands1(void)
{
    if (first()) start(1, HANDLER_1528);
    reg_a6 = 0xFFFF9E00;
}

/* $0015F4. Every fourth line, the second handler, the table at $FF9E00. */
void HintBands3(void)
{
    if (first()) start(3, HANDLER_1528);
    reg_a6 = 0xFFFF9E00;
}

/* $00162C. Every eighth line, the second handler, the table at $FF9E00. */
void HintBands7(void)
{
    if (first()) start(7, HANDLER_1528);
    reg_a6 = 0xFFFF9E00;
}

/* $001662. Every other line, the table at $FF9C00. */
void HintLines1(void)
{
    if (first()) start(1, HANDLER_1418);
    reg_a6 = 0xFFFF9C00;
}

/* $00169A. On line $C0, the handler from $16E6, which writes the VDP's registers, register 18
 * written once, register 2 every frame, a6 the control port. */
void HintSplit(void)
{
    if (first()) {
        start(0xC0, HANDLER_16E6);
        vdp_ctrl16(rd16(REG(18)));
    }
    vdp_ctrl16(rd16(REG(2)));
    reg_a6 = 0xC00004;
}

/* $00172A. Every other line, the handler from $1764, the table at $FF9C04. */
void HintRows1(void)
{
    if (first()) start(1, HANDLER_1764);
    reg_a6 = 0xFFFF9C04;
}

/* $001782. On line $C8, the handler from $183C, registers 2, 4 and 7 written, the first
 * line's scroll (both planes, both ways) written at once, and the pair at $FF9FF8 for the
 * handler, the vertical scrolls and plane A's horizontal one (the negated $FFA928 with effect
 * $30). */
void HintPlanes(void)
{
    /* charged by instruction (the 68000's times), each port write's instruction before it, the
     * first frame's 112 before RunCommands and 44 after it, move.w abs.w,abs.l 24, move.l
     * #,abs.l 28 */
    if (first()) {
        wr8(REG(10) + 1, 0xC8);
        cpu_charge_insn(12 + 12 + 16 + 16 + 24);
        vdp_ctrl16(rd16(REG(10)));
        cpu_charge_insn(8 + 4 + 20);
        RunCommands(HANDLER_183C);
        wr8(REG(0) + 1, rd8(REG(0) + 1) | HINT_ENABLE);
        cpu_charge_insn(20 + 24);
        vdp_ctrl16(rd16(REG(0)));
        cpu_charge_insn(24);
    } else {
        cpu_charge_insn(12 + 10 + 24);
    }
    vdp_ctrl16(rd16(REG(2)));
    cpu_charge_insn(24);
    vdp_ctrl16(rd16(REG(4)));
    cpu_charge_insn(24);
    vdp_ctrl16(rd16(REG(7)));
    cpu_charge_insn(28);
    vdp_ctrl(0x70020003);                                    /* VRAM $F002 */
    cpu_charge_insn(24);
    vdp_data(rd16(0xE402));
    cpu_charge_insn(28);
    vdp_ctrl(0x70000003);                                    /* VRAM $F000 */
    cpu_charge_insn(24);
    vdp_data(rd16(0xE400));
    cpu_charge_insn(28);
    vdp_ctrl(0x40020010);                                    /* VSRAM 2 */
    cpu_charge_insn(24);
    vdp_data(rd16(0xEC02));
    cpu_charge_insn(28);
    vdp_ctrl(0x40000010);                                    /* VSRAM 0 */
    cpu_charge_insn(24);
    vdp_data(rd16(0xEC00));
    wr16(0x9FF8, rd16(0xEC00));
    wr16(0x9FFA, rd16(0xEC02));
    wr16(0x9FFC, rd16(v_hintEffect) == 0x30 ? (uint16_t)-rd16(0xA928) : rd16(0xE400));
    cpu_charge_insn(8 + 16 + 16 + 12 + 4 + 16 + (rd16(v_hintEffect) == 0x30 ? 10 : 8 + 12) + 8 + 8 + 16);
    reg_a6 = 0xFFFF9FF8;
}

/* $001904. Every fourth line, the handler from $193E, the table at $FF9800, registers 10 and 0
 * written each frame. */
void HintLine3(void)
{
    if (first()) {
        wr8(REG(10) + 1, 3);
        install(HANDLER_193E);
    }
    vdp_ctrl16(rd16(REG(10)));
    vdp_ctrl16(rd16(REG(0)));
    reg_a6 = 0xFFFF9800;
}

/* $00195C. The water line, the handler from $19CC on the line where the level ($FFA012 less
 * $FF8128) shows, at most $E2 ($FF8134 keeps its negation), registers 10, 11 and 4 written. */
void HintWater(void)
{
    if (first()) {
        vdp_ctrl16(rd16(REG(10)));
        install(HANDLER_19CC);
        vdp_ctrl16(rd16(REG(0)));
    }
    uint16_t line = (uint16_t)(rd16(0xA012) - rd16(0x8128));
    wr16(0x8134, (uint16_t)-line);
    line = (uint16_t)(line + 0xDF);
    if ((int16_t)(line - 0xE2) >= 0) line = 0xE2;
    wr8(REG(10) + 1, (uint8_t)line);
    vdp_ctrl16(rd16(REG(10)));
    vdp_ctrl16(rd16(REG(11)));
    vdp_ctrl16(rd16(REG(4)));
}

/* $001A8E. Every fourth line, the handler from $1AC8, the table at $FF9C00, registers 7 and 12
 * written each frame. */
void HintLine3b(void)
{
    if (first()) {
        wr8(REG(10) + 1, 3);
        install(HANDLER_1AC8);
    }
    vdp_ctrl16(rd16(REG(7)));
    vdp_ctrl16(rd16(REG(12)));
    reg_a6 = 0xFFFF9C00;
}

/* $001ADC. Every other line, the table at $FF9C00, registers 0 and 10 written each frame. */
void HintLines1c(void)
{
    if (first()) start(1, HANDLER_1418);
    vdp_ctrl16(rd16(REG(0)));
    vdp_ctrl16(rd16(REG(10)));
    reg_a6 = 0xFFFF9C00;
}

/* $001B24. Every line, the handler from $1B6E, the table at $FF9E40, registers 11, 2 and 10
 * written each frame. */
void HintRows0(void)
{
    if (first()) {
        wr8(REG(10) + 1, 0);
        install(HANDLER_1B6E);
        vdp_ctrl16(rd16(REG(0)));
    }
    vdp_ctrl16(rd16(REG(11)));
    vdp_ctrl16(rd16(REG(2)));
    reg_a6 = 0xFFFF9E40;
    vdp_ctrl16(rd16(REG(10)));
}

/* $001C1E. On line $80, the handler from $1C6C, registers 2, 4, 17 and 18 written each frame. */
void HintHalf(void)
{
    if (first()) {
        wr8(REG(10) + 1, 0x80);
        install(HANDLER_1C6C);
        vdp_ctrl16(rd16(REG(0)));
    }
    vdp_ctrl16(rd16(REG(2)));
    vdp_ctrl16(rd16(REG(4)));
    vdp_ctrl16(rd16(REG(17)));
    vdp_ctrl16(rd16(REG(18)));
}

/* ---- the handlers, the code the effects copy to v_hintCode ($FFEE00), which the 68k runs at
 * each H-interrupt. Natively the runtime calls HintHandler (native/hal_native.c), which runs the
 * one whose bytes are there (by the ROM they were copied from), the tests replay the 68k's (an
 * interrupt is a recorded block). Their runs of nops (to reach the line's blank) are cpu_nops,
 * 4 cycles a nop. ---- */

/* $001424 (HintLines0, HintLines1Regs, HintLines7, HintLines7b, HintLines1, HintLines1c)
 * plane A's vertical scroll for this line, from the table at a6 */
static void handler_vscroll_a(void)
{
    vdp_ctrl(0x40000010);
    vdp_data(rd16((uint16_t)reg_a6));
    reg_a6 += 2;
}

/* $001534 (HintBands0, HintBands1, HintBands3, HintBands7), plane B's */
static void handler_vscroll_b(void)
{
    vdp_ctrl(0x40020010);
    vdp_data(rd16((uint16_t)reg_a6));
    reg_a6 += 2;
}

/* $0015A0 (HintScroll), plane B's vertical scroll from $FF9E00, then the counter off */
static void handler_scroll_once(void)
{
    vdp_ctrl(0x40020010);
    vdp_data(rd16(0x9E00));
    vdp_ctrl16(0x8AFF);
}

/* $0016F2 (HintSplit, a6 the control port), plane A's name table at $4000, plane A's vertical
 * scroll 0 and horizontal scroll from $FF0180, a wait of 16 turns, the name table at $A000 */
static void handler_split(void)
{
    vdp_ctrl16(0x8210);
    vdp_ctrl(0x40000010);
    vdp_data(0);
    vdp_ctrl(0x70000003);
    vdp_data(rd16(0x0180));
    wr16(0x0186, 0x10);
    do wr16(0x0186, (uint16_t)(rd16(0x0186) - 1)); while (rd16(0x0186));
    cpu_spin(16 * 30 / 10);                                  /* (subq.w to memory and bne.s, ~30 cycles a turn) */
    vdp_ctrl16(0x8228);
}

/* $001770 (HintRows1), both planes' vertical scroll for this line, a long from the table at a6 */
static void handler_vscroll_both(void)
{
    vdp_ctrl(0x40000010);
    vdp_data32(rd32((uint16_t)reg_a6));
    reg_a6 += 4;
}

/* $001848 (HintPlanes), plane B's and plane A's vertical scroll, plane B's horizontal scroll from
 * the table at a6, plane A's 0, 48 nops, then registers 2, 4 and 7 */
static void handler_planes(void)
{
    vdp_ctrl(0x40020010);
    vdp_data(rd16((uint16_t)reg_a6));
    vdp_ctrl(0x40000010);
    vdp_data(rd16((uint16_t)(reg_a6 + 2)));
    vdp_ctrl(0x70020003);
    vdp_data(rd16((uint16_t)(reg_a6 + 4)));
    reg_a6 += 6;
    vdp_ctrl(0x70000003);
    vdp_data(0);
    cpu_nops(48);
    vdp_ctrl16(0x8238);
    vdp_ctrl16(0x8406);
    vdp_ctrl16(0x8718);
}

/* $00194A (HintLine3), colour 5 for this line, from the table at a6 */
static void handler_colour(void)
{
    vdp_ctrl(0xC00A0000);
    vdp_data(rd16((uint16_t)reg_a6));
    reg_a6 += 2;
}

/* $0019D8 (HintWater), plane B's vertical scroll from $FF8134, 73 nops, registers 11 and 4 */
static void handler_water(void)
{
    vdp_ctrl(0x40020010);
    vdp_data(rd16(0x8134));
    cpu_nops(73);
    vdp_ctrl16(0x8B00);
    vdp_ctrl16(0x8402);
}

/* $001AD4 (HintLine3b), one register write from the table at a6 */
static void handler_register(void)
{
    vdp_ctrl16(rd16((uint16_t)reg_a6));
    reg_a6 += 2;
}

/* $001B7A (HintRows0), a register write, plane A's vertical scroll and a register write from the
 * table at a6, 64 nops, one more register write */
static void handler_rows(void)
{
    vdp_ctrl16(rd16((uint16_t)reg_a6));
    vdp_ctrl(0x40000010);
    vdp_data(rd16((uint16_t)(reg_a6 + 2)));
    vdp_ctrl16(rd16((uint16_t)(reg_a6 + 4)));
    cpu_nops(64);
    vdp_ctrl16(rd16((uint16_t)(reg_a6 + 6)));
    reg_a6 += 8;
}

/* $001C78 (HintHalf), 64 nops, then the window's registers 17 and 18 */
static void handler_half(void)
{
    cpu_nops(64);
    vdp_ctrl16(0x910A);
    vdp_ctrl16(0x9200);
}

/* the H-interrupt, the handler whose code was copied to v_hintCode (an rte there, none), and its
 * instructions' time (the 68000's, nops and HintSplit's 16 turns counted) taken from the 68k */
void HintHandler(void)
{
    static const struct { uint32_t rom; void (*run)(void); uint32_t cycles; } handlers[] = {
        { 0x001424, handler_vscroll_a, 68 }, { 0x001534, handler_vscroll_b, 68 },
        { 0x0015A0, handler_scroll_once, 92 }, { 0x0016F2, handler_split, 630 },
        { 0x001770, handler_vscroll_both, 76 }, { 0x001848, handler_planes, 464 },
        { 0x00194A, handler_colour, 68 }, { 0x0019D8, handler_water, 404 },
        { 0x001AD4, handler_register, 40 }, { 0x001B7A, handler_rows, 384 },
        { 0x001C78, handler_half, 316 },
    };
    /* each handler compared to its rte, $001534's first 16 bytes are $001848's as well */
    for (unsigned k = 0; k < sizeof handlers / sizeof *handlers; k++) {
        uint32_t n = 0;
        while (n < 0x200 && (rom8(handlers[k].rom + n) << 8 | rom8(handlers[k].rom + n + 1)) != RTE) n += 2;
        int same = 1;
        for (uint32_t i = 0; i < n + 2 && same; i++) same = rd8((uint16_t)(v_hintCode + i)) == rom8(handlers[k].rom + i);
        if (same) {
            handlers[k].run();
            cpu_charge_hint(handlers[k].cycles);
            return;
        }
    }
    if (rd16(v_hintCode) == RTE) cpu_charge_hint(20);
}
