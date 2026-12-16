/* The metasprites the bigger enemies and bosses are made of, a root object followed by its
 * parts, each $60 bytes on, built from three tables (MetaBuild), each placed around its parent
 * by an angle and a radius (MetaPlace and its variants), then on screen from the root's position
 * (MetaScreen), and the angle tweens between poses (AnglesTween, AnglesSet, AnglesStep). Alien
 * Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE 0x01B514u              /* words, by the angle from +0, the other axis from -$80 */
#define META_ROOT (v_scratch + 2)    /* $FF8042, the root MetaBuildRoot stores, for MetaBuild */
#define META_SINE_X v_bcdOne         /* $FF8048, $FF804A, MetaPlaceScaled's sines */
#define META_SINE_Y (v_bcdOne + 2)

/* a3 as the routines before left it, MetaBuild reads it for a part whose entry of `arts` is 0
 * before any other (the root's, in every table), as the 68k does (reg_d2's scheme) */
uint32_t reg_a3;

static int16_t sine(uint16_t angle) { return (int16_t)rom16(SINE + (uint32_t)(int32_t)(int16_t)angle); }

/* $0343EE. The root (a5) stored for MetaBuild, then MetaBuild. */
void MetaBuildRoot(uint16_t root, uint16_t n, uint32_t arts, uint32_t radii, uint32_t links, uint16_t first)
{
    wr16(META_ROOT, root);
    MetaBuild(root, n, arts, radii, links, first);
}

/* $0343F2. n+1 parts from `first` on, each from a long of `arts` (0, left as it is, bit 0, a
 * still picture, its attribute, art and size from the three words there, bit 22, a single art,
 * else a table of rotated arts, the top nibble times $20 and bit 27 as $800 to +$50, bits 24-25
 * to +$E's bits 13-14), a byte of `radii` (bits 0-6 to +$52 and +$54, bit 7 to +$E's bit 15),
 * a word of `links` (bits 5-13, the parent's offset from the root, to +$4A, bits 0-4 times 4
 * to +$20, bits 14-15 halved into +$E, a3's bits 24-25 into +$E's 13-14, the last entry's, the
 * caller's a3 before one). v_scratch holds the attribute's base, the root's META_ROOT. The
 * root's +2 gets bits 10-11. */
void MetaBuild(uint16_t root, uint16_t n, uint32_t arts, uint32_t radii, uint32_t links, uint16_t first)
{
    uint32_t a3 = reg_a3;      /* the last non-zero entry of `arts`, before one, the caller's */
    uint16_t part = first;
    for (uint16_t i = 0; i <= n; i++) {
        uint32_t art = rom32(arts + 4u * i);
        if (art) {
            a3 = art;
            uint32_t d5 = art & 0xF0000000u, d6 = art & 0x8000000u;
            art &= 0x7FFFFFFu;
            if (art & 1) {
                art &= ~1u;
                wr16(O(part, 2), 0x8000);
                wr16(O(part, 0xE), rom16(art));
                wr16(O(part, 8), rom16(art + 2));
                wr16(O(part, 0xA), rom16(art + 4));
                wr32(O(part, 0x4C), 0);
                wr16(O(part, 0xE), rd16(O(part, 0xE)) | (uint16_t)(rd16(v_scratch) & 0x8000));
            } else if (art & 0x400000) {
                art &= ~0x400000u;
                wr16(O(part, 2), 0xC000);
                wr16(O(part, 0xE), rd16(v_scratch));
                wr32(O(part, 8), art);
                wr32(O(part, 0x4C), 0);
            } else {
                wr16(O(part, 2), 0xC000);
                wr16(O(part, 0xE), rd16(v_scratch));
                wr32(O(part, 0x4C), art);
                wr16(O(part, 0x50), (uint16_t)((d5 >> 24 << 1) | (d6 >> 16)));
            }
        }
        uint16_t r = rom8(radii + i);
        wr16(O(part, 0x52), (uint16_t)(r & 0x7F));
        wr16(O(part, 0x54), (uint16_t)(r & 0x7F));
        wr16(O(part, 0x56), 0);
        if (r & 0x80) wr16(O(part, 0xE), rd16(O(part, 0xE)) | 0x8000);
        uint16_t link = rom16(links + 2u * i);
        wr16(O(part, 0x4A), (uint16_t)((link & 0x3FE0) + rd16(META_ROOT)));
        wr16(O(part, 0x48), rd16(META_ROOT));
        wr8(O(part, 0x20), (uint8_t)((link & 0x1F) << 2));
        wr16(O(part, 0xE), rd16(O(part, 0xE)) | (uint16_t)((link & 0xC000) >> 1));
        wr16(O(part, 0xE), rd16(O(part, 0xE)) | (uint16_t)(((a3 >> 16) & 0x300) << 5));
        wr16(part, 0x10);
        part = O(part, 0x60);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(2 * (n + 1));   /* d2, the index into `links` */
    reg_a3 = a3;
    wr16(O(root, 2), rd16(O(root, 2)) | 0xC00);
}

/* A part's rotated art from its table at +$4C by its angle (`angle` plus +$50 less `off`),
 * `frames` of them (the table index masked to `mask`), the attribute's flips from the half
 * turn, from `flip` (the root's +$54, a flip at $100 and over) and +$50's bit 11. */
static void part_rotation(uint16_t part, uint16_t angle, uint16_t flip, uint16_t off, int shift, uint16_t mask)
{
    uint32_t table = rd32(O(part, 0x4C));
    if (!table) return;
    uint16_t attr = rd16(O(part, 0xE)) | 0x1800;
    uint16_t at = (uint16_t)(angle + rd16(O(part, 0x50)) - off) & 0x1FE;
    if ((int16_t)(at - 0x100) < 0) attr &= 0xE7FF;
    if ((int16_t)(flip - 0x100) >= 0) attr ^= 0x800;
    wr32(O(part, 8), rom32(table + (uint16_t)(((int16_t)at >> shift) & mask)));
    wr16(O(part, 0xE), attr ^ (uint16_t)(rd16(O(part, 0x50)) & 0x800));
}

/* A part's radius, its +$54 plus the root's +$50, never under 0, times 4 (d2.w) */
static uint16_t part_radius(uint16_t part, uint16_t grow)
{
    uint16_t r = (uint16_t)(rd16(O(part, 0x54)) + grow);
    if ((int16_t)r < 0) r = 0;
    return (uint16_t)(r << 2);
}

/* a long of the parent at `off`, the parent's word (+$4A) is sign-extended into an address, so
 * a word under $8000 (0 before MetaBuild sets it) reads the ROM there (the vectors at $40, $44) */
static uint32_t parent_long(uint16_t parent, uint16_t off)
{
    return parent & 0x8000 ? rd32(O(parent, off)) : rom32((uint32_t)parent + off);
}

/* a part's position (+$40, +$44) at `radius` from `at` on `parent` (its +$40, +$44) */
static void part_place(uint16_t part, uint16_t parent, uint16_t angle, uint16_t flip, uint16_t radius)
{
    int16_t sx = sine((uint16_t)((angle & 0x1FE) - 0x80));
    int16_t sy = sine((uint16_t)((angle + flip) & 0x1FE));
    wr32(O(part, 0x44), (uint32_t)((int32_t)sx * (int16_t)radius) + parent_long(parent, 0x44));
    wr32(O(part, 0x40), (uint32_t)((int32_t)sy * (int16_t)radius) + parent_long(parent, 0x40));
}

/* The n+1 parts from `first` placed around their parents (+$4A), the angle the part's +$56
 * plus the root's, its rotated art (8 frames, from -$10), the radius its +$54 plus the root's
 * +$50 (d5), the mirror `flip` (d3). d2, the last radius. */
static void meta_place_gen(uint16_t root, uint16_t first, uint16_t n, uint16_t flip,
                           uint16_t off, int shift, uint16_t mask)
{
    /* charged by instruction (the 68000's times, muls as the oracle counts it), 72 and each part
     * by its art, angle, mirror and radius (the fit was 423 a part) */
    uint16_t base = rd16(O(root, 0x56)), grow = rd16(O(root, 0x50)), radius = 0;
    uint16_t part = first;
    cpu_charge_insn(56 + 4 + 16);
    for (uint16_t i = 0; i <= n; i++) {
        uint32_t c = 32;
        uint16_t a = (uint16_t)(rd16(O(part, 0x56)) + base);
        if (!rd32(O(part, 0x4C))) c += 10;
        else {
            uint16_t at = (uint16_t)(a + rd16(O(part, 0x50)) - off) & 0x1FE;
            c += 8 + 60 + ((int16_t)(at - 0x100) >= 0 ? 10 : 16) + 8 + ((int16_t)(flip - 0x100) < 0 ? 10 : 16)
                + 80 + 2u * (uint32_t)shift;
        }
        uint16_t r = (uint16_t)(rd16(O(part, 0x54)) + grow);
        c += 16 + ((int16_t)r >= 0 ? 10 : 12) + 54;
        if ((int16_t)r < 0) r = 0;
        c += 2 * muls_cycles((uint16_t)(r << 2)) + 88 + 10;
        cpu_charge_insn(c);
        uint16_t angle = (uint16_t)(rd16(O(part, 0x56)) + base);
        part_rotation(part, angle, flip, off, shift, mask);
        radius = part_radius(part, grow);
        part_place(part, rd16(O(part, 0x4A)), angle, flip, radius);
        part = O(part, 0x60);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | radius;
}

static void meta_place_from(uint16_t root, uint16_t first, uint16_t n, uint16_t flip)
{
    meta_place_gen(root, first, n, flip, 0x10, 3, 0x1C);
}

/* $03450E. The n+1 parts from `first` placed, the mirror the root's +$54. */
void MetaPlaceFrom(uint16_t root, uint16_t first, uint16_t n)
{
    meta_place_from(root, first, n, rd16(O(root, 0x54)));
}

/* $034502. The root's n+1 parts placed (MetaPlaceFrom), n kept in v_scratch for MetaScreen. */
void MetaPlace(uint16_t root, uint16_t n)
{
    wr16(v_scratch, n);
    MetaPlaceFrom(root, O(root, 0x60), n);
}

/* $034698. MetaPlace with 4 rotated arts (from -$20). */
void MetaPlace4(uint16_t root, uint16_t n)
{
    /* charged by instruction as MetaPlaceFrom, after MetaPlace's 28 (the fit was 5,454) */
    wr16(v_scratch, n);
    cpu_charge_insn(28);
    meta_place_gen(root, O(root, 0x60), n, rd16(O(root, 0x54)), 0x20, 4, 0xC);
}

/* $034748. MetaPlace from the parent's +$38 and +$3C (its +$40 and +$44 when bit 1 of the
 * part's +$20 is clear), the sines kept in META_SINE_X/Y, with bit 0 of +$20, the part's own
 * +$38 and +$3C at one and a half times the radius. */
void MetaPlaceScaled(uint16_t root, uint16_t n)
{
    wr16(v_scratch, n);
    uint16_t flip = rd16(O(root, 0x54)), base = rd16(O(root, 0x56)), grow = rd16(O(root, 0x50)), radius = 0;
    uint16_t part = O(root, 0x60);
    for (uint16_t i = 0; i <= n; i++) {
        uint16_t angle = (uint16_t)(rd16(O(part, 0x56)) + base);
        part_rotation(part, angle, flip, 0x10, 3, 0x1C);
        radius = part_radius(part, grow);
        uint16_t parent = rd16(O(part, 0x4A));
        if (!bit8(O(part, 0x20), 1)) parent = O(parent, 8);
        wr16(META_SINE_X, (uint16_t)sine((uint16_t)((angle & 0x1FE) - 0x80)));
        wr16(META_SINE_Y, (uint16_t)sine((uint16_t)((angle + flip) & 0x1FE)));
        int16_t sx = (int16_t)rd16(META_SINE_X), sy = (int16_t)rd16(META_SINE_Y);
        wr32(O(part, 0x44), (uint32_t)((int32_t)sx * (int16_t)radius) + parent_long(parent, 0x3C));
        wr32(O(part, 0x40), (uint32_t)((int32_t)sy * (int16_t)radius) + parent_long(parent, 0x38));
        if (bit8(O(part, 0x20), 0)) {
            radius = (uint16_t)(radius + ((int16_t)radius >> 1));
            wr32(O(part, 0x3C), (uint32_t)((int32_t)sx * (int16_t)radius) + rd32(O(parent, 0x3C)));
            wr32(O(part, 0x38), (uint32_t)((int32_t)sy * (int16_t)radius) + rd32(O(parent, 0x38)));
        }
        part = O(part, 0x60);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | radius;
}

/* $03483E. The n+1 objects from `first` on screen, their +$40 and +$44 less the root's root's
 * (+$48) and parent's (+$4A), from those objects' screen positions. -> d2 */
void MetaScreen(uint16_t root, uint16_t first, uint16_t n)
{
    /* charged by instruction (the 68000's times, 72 and 74 a part), the median was 1,670 */
    uint16_t x0 = rd16(O(root, 0x48)), y0 = rd16(O(root, 0x4A));
    uint16_t dx = (uint16_t)(rd16(O(x0, 0x10)) - rd16(O(x0, 0x40)));
    uint16_t dy = (uint16_t)(rd16(O(y0, 0x14)) - rd16(O(y0, 0x44)));
    uint16_t part = first, y = 0;
    for (uint16_t i = 0; i <= n; i++) {
        wr16(O(part, 0x10), (uint16_t)(dx + rd16(O(part, 0x40))));
        y = (uint16_t)(dy + rd16(O(part, 0x44)));
        wr16(O(part, 0x14), y);
        part = O(part, 0x60);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | y;
    cpu_charge_insn(6 * 12 + (n + 1u) * (4 + 12 + 12 + 4 + 12 + 12 + 8 + 10) + 4 + 16);
}

/* loc_34838, the root and its n+1 parts on screen, n from v_scratch */
static void meta_screen_all(uint16_t root)
{
    MetaScreen(root, root, (uint16_t)(rd16(v_scratch) + 1));
}

/* $0343CE. The root's n+1 parts placed (MetaPlace), then the root and them on screen. */
void MetaUpdate(uint16_t root, uint16_t n)
{
    /* charged by instruction (the 68000's times), paid before each call, bsr.w, then bra.w and
     * loc_34838's move.w and addq.w */
    cpu_charge_insn(18);
    MetaPlace(root, n);
    cpu_charge_insn(10 + 12 + 4);
    meta_screen_all(root);
}

/* $0343D6. The parts from `first` placed (MetaPlaceFrom), then the n+2 objects from `screen`
 * (a3) on screen with n from v_scratch (the caller's). */
void MetaUpdateFrom(uint16_t root, uint16_t first, uint16_t n, uint16_t screen)
{
    cpu_charge_insn(18);   /* as MetaUpdate */
    MetaPlaceFrom(root, first, n);
    cpu_charge_insn(10 + 12 + 4);
    MetaScreen(root, screen, (uint16_t)(rd16(v_scratch) + 1));
}

/* $0343DE. MetaUpdate with 4 rotated arts. */
void MetaUpdate4(uint16_t root, uint16_t n)
{
    cpu_charge_insn(18);   /* as MetaUpdate */
    MetaPlace4(root, n);
    cpu_charge_insn(10 + 12 + 4);
    meta_screen_all(root);
}

/* $0343E6. MetaUpdate from the parents' +$38 and +$3C. */
void MetaUpdateScaled(uint16_t root, uint16_t n)
{
    MetaPlaceScaled(root, n);
    meta_screen_all(root);
}

/* $0345B2. MetaUpdate with the mirror from the caller's d3, not the root's +$54. */
void MetaUpdateD3(uint16_t root, uint16_t n, uint16_t flip)
{
    wr16(v_scratch, n);
    meta_place_from(root, O(root, 0x60), n, flip);
    meta_screen_all(root);
}

/* $034874. `part`'s art from the 4 rotated arts at `table` by its angle plus the root's, a
 * quarter turn on, the half turn flips it both ways, the root's +$54 at 0 flips it vertically. */
void PartFrame(uint16_t part, uint32_t table, uint16_t root)
{
    uint16_t at = (uint16_t)(rd16(O(part, 0x56)) + rd16(O(root, 0x56)) + 0x20) & 0x1FE;
    if ((int16_t)(at - 0x100) >= 0) wr16(O(part, 0xE), rd16(O(part, 0xE)) ^ 0x1800);
    if (!rd16(O(root, 0x54))) wr16(O(part, 0xE), rd16(O(part, 0xE)) ^ 0x800);
    wr32(O(part, 8), rom32(table + (uint16_t)(((int16_t)at >> 4) & 0xC)));
}

/* $034900. The object's own rotated art (8 frames, from -$10) with the mirror from the
 * caller's d3. */
void PartFrameD3(uint16_t obj, uint16_t flip)
{
    uint32_t table = rd32(O(obj, 0x4C));
    uint16_t attr = rd16(O(obj, 0xE)) | 0x1800;
    uint16_t at = (uint16_t)(rd16(O(obj, 0x56)) + rd16(O(obj, 0x50)) - 0x10) & 0x1FE;
    if ((int16_t)(at - 0x100) < 0) attr &= 0xE7FF;
    if ((int16_t)(flip - 0x100) >= 0) attr ^= 0x800;
    wr32(O(obj, 8), rom32(table + (uint16_t)(((int16_t)at >> 3) & 0x1C)));
    attr ^= (uint16_t)(rd16(O(obj, 0x50)) & 0x800);
    wr16(O(obj, 0xE), attr);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | attr;
}

/* divs.w, the quotient's word, or the dividend's low word when it does not fit */
static uint16_t divs_w(int32_t n, int16_t d)
{
    int32_t q = n / d;
    if (q != (int16_t)q) return (uint16_t)n;
    return (uint16_t)q;
}

/* $0348AA. n+1 angle tweens at `angles` (RAM, a value in 8.8 and its step, two words each)
 * the step to reach the byte of `targets` from the value's whole byte, both taken relative to
 * the byte of `offsets`, in `steps` frames (d3). */
void AnglesTween(uint32_t targets, uint32_t offsets, uint16_t angles, uint16_t steps, uint16_t n)
{
    for (uint16_t i = 0; i <= n; i++) {
        uint8_t off = rom8(offsets + i);
        uint16_t to = (uint16_t)(uint8_t)(rom8(targets + i) - off);
        uint16_t from = (uint16_t)(uint8_t)(((int16_t)rd16(angles) >> 8) - off);
        wr16(O(angles, 2), divs_w((int32_t)(int16_t)(to - from) << 8, (int16_t)steps));
        angles = O(angles, 4);
    }
}

/* AnglesTween's time by instruction (the 68000's times, 8, 110 and the divs.w an angle, the
 * dbf's last 4 and rts), for callers charged by instruction, taken before the call */
uint32_t AnglesTweenTime(uint32_t targets, uint32_t offsets, uint16_t angles, uint16_t steps, uint16_t n)
{
    uint32_t c = 8 + 4 + 16;
    for (uint16_t i = 0; i <= n; i++) {
        uint8_t off = rom8(offsets + i);
        uint16_t to = (uint16_t)(uint8_t)(rom8(targets + i) - off);
        uint16_t from = (uint16_t)(uint8_t)(((int16_t)rd16(angles) >> 8) - off);
        c += 110 + divs_cycles((int32_t)(int16_t)(to - from) << 8, (int16_t)steps, 0);
        angles = O(angles, 4);
    }
    return c;
}

/* $0348CC. n+1 angles at `angles` set from the bytes of `values` (whole, a step of 0). */
void AnglesSet(uint32_t values, uint16_t angles, uint16_t n)
{
    for (uint16_t i = 0; i <= n; i++) {
        wr16(angles, (uint16_t)(rom8(values + i) << 8));
        wr16(O(angles, 2), 0);
        angles = O(angles, 4);
    }
}

/* $0348DC. n+1 angles at `angles` stepped. */
void AnglesStep(uint16_t angles, uint16_t n)
{
    /* charged by instruction (the 68000's times, 24 and 42 an angle), the median was 622 (14) */
    cpu_charge_insn(24 + 42u * ((uint32_t)n + 1));
    for (uint16_t i = 0; i <= n; i++) {
        wr16(angles, (uint16_t)(rd16(angles) + rd16(O(angles, 2))));
        angles = O(angles, 4);
    }
}
