/* Collision, the stage objects sorted into lists by their kinds (+$21's bits), their boxes made
 * from their places, then the player's shots against the targets, the shots against the
 * terrain, the player against what hurts it, the player's special attack ($C5C0) and the
 * objects that strike (bit 0) against the targets. The terrain, a map of words in RAM from
 * $FF0000 (a tile per 8x8 cell, $80 bytes a row, its number in bits 0-10, flips in 11 and 12)
 * and a byte per tile at $FF7800 (its kind, $80 and up solid). */
#include "game.h"

#define TERRAIN_MAP   0x0000u    /* words, 64 a row */
#define TERRAIN_KINDS 0x7800u    /* a byte per tile */

/* bset / bclr / btst on an object's byte */
static void obset(uint16_t obj, int off, int n) { set8((uint16_t)(obj + off), n); }
static int obit(uint16_t obj, int off, int n) { return bit8((uint16_t)(obj + off), n); }
static int16_t ow(uint16_t obj, int off) { return (int16_t)rd16((uint16_t)(obj + off)); }
static void obj_wr16(uint16_t obj, int off, uint16_t v) { wr16((uint16_t)(obj + off), v); }

/* abcd, as ui_math.c has it (the oracle's core's), two BCD bytes and X */
static uint8_t abcd(uint8_t a, uint8_t b, int *x)
{
    unsigned r = (a & 0x0F) + (b & 0x0F) + (unsigned)*x;
    if (r > 9) r += 6;
    r += (a & 0xF0) + (b & 0xF0);
    *x = r > 0x99;
    if (*x) r -= 0xA0;
    return (uint8_t)r;
}

/* a BCD word plus 1 (v_bcdOne, set to 1, through abcd -(a4),-(a3)), 9999 at most */
static void bcd_up(uint16_t word)
{
    wr16(v_bcdOne, 1);
    int x = 0;
    wr8((uint16_t)(word + 1), abcd(rd8((uint16_t)(word + 1)), rd8(v_bcdOne + 1), &x));
    wr8(word, abcd(rd8(word), rd8(v_bcdOne), &x));
    if (x) wr16(word, 0x9999);
}

static void hurt(uint16_t hostile, uint16_t damage);

/* a word onto a list, its cursor moves on, the list's count (less one) up one */
static void list_add(uint16_t *at, uint16_t count, uint16_t obj)
{
    wr16(*at, obj);
    *at = (uint16_t)(*at + 2);
    wr16(count, (uint16_t)(rd16(count) + 1));
}

/* $013ADE. A frame's collisions (none while v_paletteOff's bit 7 is set), the lists, then the
 * shots from $BFC0 on odd frames and from $C020 on even ones (every other slot), the player,
 * the special attack and the strikers. Health below 0 is 0, v_cheatHealth set keeps it full. */
void CollideFrame(void)
{
    /* charged by instruction (the 68000's times, the callees' time theirs), paid before each
       call as the cartridge runs, the median was 228 */
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 8 + 18);                         /* tst.b, bmi.s, bsr.w */
    CollideLists();
    uint16_t shots = (rd8(v_gameFrames + 1) & 1) ? 0xBFC0 : 0xC020;
    /* movea.w, btst, bne.s (and movea.w), bsr.w */
    cpu_charge_insn(8 + 16 + (shots == 0xBFC0 ? 10 : 8 + 8) + 18);
    ShotsHitTargets(shots);
    cpu_charge_insn(18);
    ShotsHitTerrain(shots);
    cpu_charge_insn(18);
    PlayerHitHostiles();
    cpu_charge_insn(18);
    SpecialHitsTargets();
    cpu_charge_insn(18);
    StrikersHitTargets();
    uint32_t c = 12;                                      /* tst.w */
    if ((int16_t)rd16(v_health) < 0) { c += 8 + 16; wr16(v_health, 0); } else c += 10;
    c += 12;                                              /* tst.w */
    if (rd16(v_cheatHealth)) {
        c += 8 + 20 + 16;                                 /* move.w abs.w,abs.w 20 */
        wr16(v_health, rd16(v_healthMax));
        wr16(v_timer, 0x5000);
    } else c += 10;
    cpu_charge_insn(c + 16);
}

/* $013B2A. The 60 objects' slots from $C620 sorted into the lists (each count -1 when empty)
 * those that hurt the player (+$21 bit 1 or 6, one slot in two, by the frame's parity), their
 * box at +$38-$3E from +$2C-$2F, the targets (bit 4 or 7, bit 4 the boss's parts as well), their
 * box at +$30-$36 from +$28-$2B, the platforms (bit 5, their place last frame at +$4C, +$4E,
 * this one's at +$48, +$4A), the strikers (bit 0). v_solidHostiles counts the hostile ones with
 * bit 5 of +$23. */
void CollideLists(void)
{
    /* charged by instruction (the 68000's times), the fit was 16,431 master clocks and 913 an
     * object, 1,326 more a hostile, 1,471 a target */
    uint32_t c = 5 * 8 + 4 + 6 * 12 + 8 + 4;
    uint16_t hostile = v_hostileList, target = v_targetList, part = v_partList;
    uint16_t platform = v_platformList, striker = v_strikerList;
    wr16(v_hostileCount, 0xFFFF);
    wr16(v_targetCount, 0xFFFF);
    wr16(v_partCount, 0xFFFF);
    wr16(v_platformCount, 0xFFFF);
    wr16(v_strikerCount, 0xFFFF);
    wr16(v_solidHostiles, 0xFFFF);
    uint16_t obj = 0xC620;
    for (int n = 59; n >= 0; n--, obj = (uint16_t)(obj + 0x60)) {
        c += 8 + 8 + (n ? 10 : 14);                       /* tst.w, lea, dbf */
        if (!rd16(obj)) { c += 10; continue; }
        c += 12 + 12 + 12 + 12 + 4 + 8;
        uint16_t x = rd16((uint16_t)(obj + 0x10)), y = rd16((uint16_t)(obj + 0x14));
        uint8_t kind = rd8((uint16_t)(obj + 0x21));
        if (kind & 0x42) {
            int odd = rd8(v_gameFrames + 1) & 1;
            c += 8 + 16 + (odd ? 10 + 10 + ((n & 1) ? 10 : 8) : 8 + 10 + ((n & 1) ? 8 + 10 : 10));
            if (odd != (n & 1)) {
                c += 8 + 16 + 16 + 4 * 32;
                list_add(&hostile, v_hostileCount, obj);
                if (obit(obj, 0x23, 5)) { c += 8 + 16; wr16(v_solidHostiles, (uint16_t)(rd16(v_solidHostiles) + 1)); } else c += 10;
                obj_wr16(obj, 0x3C, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x2E)) + x));
                obj_wr16(obj, 0x3E, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x2F)) + x));
                obj_wr16(obj, 0x38, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x2C)) + y));
                obj_wr16(obj, 0x3A, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x2D)) + y));
            }
        } else c += 10;
        c += 4 + 8;
        if (kind & 0x90) {
            c += 8 + 8 + 16 + 10 + 4 * 32;
            list_add(&target, v_targetCount, obj);
            if (kind & 0x10) { c += 8 + 8 + 16; list_add(&part, v_partCount, obj); } else c += 10;
            obj_wr16(obj, 0x34, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x2A)) + x));
            obj_wr16(obj, 0x36, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x2B)) + x));
            obj_wr16(obj, 0x30, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x28)) + y));
            obj_wr16(obj, 0x32, (uint16_t)((int8_t)rd8((uint16_t)(obj + 0x29)) + y));
        } else c += 10;
        c += 10;
        if (kind & 0x20) {
            c += 8 + 20 + 20 + 12 + 12 + 8 + 16;
            obj_wr16(obj, 0x4C, rd16((uint16_t)(obj + 0x48)));
            obj_wr16(obj, 0x4E, rd16((uint16_t)(obj + 0x4A)));
            obj_wr16(obj, 0x48, x);
            obj_wr16(obj, 0x4A, y);
            list_add(&platform, v_platformCount, obj);
        } else c += 10;
        c += 10;
        if (kind & 1) { c += 8 + 8 + 16; list_add(&striker, v_strikerCount, obj); } else c += 10;
    }
    cpu_charge_insn(c + 16);
}

/* $013C50. Four shots from shots, every other slot, one that collides (bit 6 of +$21) over a
 * terrain tile of kind 4 or more (signed, $80 and up are less) stops colliding and is marked
 * (bit 6 of +$23). */
void ShotsHitTerrain(uint16_t shots)
{
    /* charged by instruction (the 68000's times), 76, then a slot 18 empty, 46 or 70 not
     * tested, 190, 202 or 220 tested, each 8 and the dbf, the median was 418 */
    uint32_t c = 76 + 3 * 10 + 14 + 4 * 8 + 16;
    uint16_t cx = (uint16_t)(rd16(v_camX) - 0x80), cy = (uint16_t)(rd16(v_camY) + 0x80);
    uint16_t s = shots;
    for (int n = 3; n >= 0; n--, s = (uint16_t)(s + 0xC0)) {
        if (!rd16(s)) { c += 18; continue; }
        if (!obit(s, 0x21, 6)) { c += 46; continue; }
        if (obit(s, 0x23, 6)) { c += 70; continue; }
        uint16_t cell = (uint16_t)(((int16_t)(rd16((uint16_t)(s + 0x10)) + cx) >> 2) & 0x7E);
        cell = (uint16_t)(cell + ((uint16_t)((rd16((uint16_t)(s + 0x14)) - cy) << 4) & 0x1F80));
        uint16_t tile = rd16((uint16_t)(TERRAIN_MAP + (int16_t)cell)) & 0x7FF;
        uint8_t kind = rd8((uint16_t)(TERRAIN_KINDS + tile));
        reg_d2 = (reg_d2 & 0xFFFF0000u) | (tile & 0xFF00) | kind;
        if (!kind) { c += 190; continue; }
        if ((int8_t)(kind - 4) < 0) { c += 202; continue; }
        c += 220;
        clr8((uint16_t)(s + 0x21), 6);
        set8((uint16_t)(s + 0x23), 6);
    }
    cpu_charge_insn(c);
}

/* the boss's health (v_bossHealth) gone, its bar, the flash and timers cleared, one more kill */
static void boss_down(void)
{
    wr16(v_bossHealth, 0);
    wr16(v_bossHealthMax, 0);
    wr8(v_flashFlags, 0);
    wr16(v_bossCounter, 0);
    wr16(v_bossCounterMax, 0);
    wr8(v_bossCounterFull, 0);
    CountKill();
}

/* the boss hit for d4 times the part's +$24 */
static int boss_damage(uint16_t part, uint16_t hit)
{
    wr16(v_hitPercent, rd16((uint16_t)(part + 0x24)));
    wr16(v_hitTimer, 0x20);
    uint16_t d = (uint16_t)(hit * rd16((uint16_t)(part + 0x24)));
    wr16(v_bossHealth, (uint16_t)(rd16(v_bossHealth) - d));
    return (int16_t)rd16(v_bossHealth) < 0;
}

/* $013CCA. Four shots from shots (every other slot), each a 16x16 box, against the targets. A
 * boss part (bit 4 of +$21) takes it while the boss has health (or v_flashFlags bit 2), only
 * the homing target from a homing shot (bit 1 of +$23), another target only while its
 * vitality (+$24) is not negative. Blocked (v_flashFlags bit 1, the target's bit 4 of +$23,
 * or the low bits of both +$23s in common), the shot bounces off ($50). Else the shot spends
 * its power (+$26, then -1) on the target, points 17 (33 on others), kills counted. */
void ShotsHitTargets(uint16_t shots)
{
    /* charged by instruction (the 68000's times, mulu 38 + 2 a set bit of its source, the jsrs'
     * 20 and bsr.w's 18 here, the callees' time theirs), paid before each call, the fixed part
     * was 261 and 63 a target */
    if ((int16_t)rd16(v_targetCount) < 0) { cpu_charge_insn(12 + 8 + 16); return; }
    uint32_t c = 12 + 10 + 4 + 4 + 4;
    uint16_t s = shots;
    for (int n = 3; n >= 0; n--, s = (uint16_t)(s + 0xC0)) {
        c += 8;
        if (!rd16(s)) { c += 10 + 8 + (n ? 10 : 14); continue; }
        c += 12 + 16;
        if (!obit(s, 0x21, 6)) { c += 10 + 8 + (n ? 10 : 14); continue; }
        c += 12 + 12 + 4 + 4 + 4 + 12 + 4 + 4 + 4 + 8 + 12;
        uint16_t x0 = (uint16_t)(rd16((uint16_t)(s + 0x10)) - 8), x1 = (uint16_t)(x0 + 16);
        uint16_t y0 = (uint16_t)(rd16((uint16_t)(s + 0x14)) - 8), y1 = (uint16_t)(y0 + 16);
        reg_d2 = (reg_d2 & 0xFFFF0000u) | y0;
        uint16_t list = v_targetList;
        uint16_t k = rd16(v_targetCount);
        do {
            uint16_t t = rd16(list);
            list = (uint16_t)(list + 2);
            c += 8 + 12;
            if ((int16_t)(x1 - rd16((uint16_t)(t + 0x34))) < 0) { c += 10; goto next; }
            c += 8 + 12;
            if ((int16_t)(x0 - rd16((uint16_t)(t + 0x36))) >= 0) { c += 10; goto next; }
            c += 8 + 12;
            if ((int16_t)(y0 - rd16((uint16_t)(t + 0x32))) >= 0) { c += 10; goto next; }
            c += 8 + 12;
            if ((int16_t)(y1 - rd16((uint16_t)(t + 0x30))) < 0) { c += 10; goto next; }
            c += 8 + 12;
            int blocked;
            if (obit(t, 0x21, 4)) {
                c += 10 + 16;
                if (!bit8(v_flashFlags, 2)) {
                    c += 8 + 12;
                    if (!rd16(v_bossHealth)) { c += 10; goto next; }
                    c += 8;
                } else c += 10;
                c += 16;
                if (obit(s, 0x23, 1)) {
                    c += 8 + 14;
                    if (t != rd16(v_homingTarget)) { c += 10; goto next; }
                    c += 8;
                } else c += 10;
                c += 16;
                if (bit8(v_flashFlags, 1)) { c += 10; blocked = 1; }
                else {
                    c += 12 + 16;
                    if (obit(t, 0x23, 4)) { c += 10; blocked = 1; }
                    else {
                        c += 12 + 12 + 12 + 8 + 4;
                        blocked = (rd8((uint16_t)(s + 0x23)) & 0x0F & rd8((uint16_t)(t + 0x23))) != 0;
                        c += blocked ? 10 : 12;
                    }
                }
                if (!blocked) {
                    c += 16;
                    if (obit(t, 0x23, 7)) {
                        cpu_charge_insn(c + 8 + 8 + 20);
                        c = 20;
                        QueueSoundUnless2(0xAE);
                        set8(v_flashFlags, 3);
                    } else c += 10;
                    c += 20 + 20 + 20 + 16;
                    set8(v_flashFlags, 0);
                    obset(s, 0x22, 7);
                    obset(t, 0x22, 6);
                    if (!obit(s, 0x23, 7)) { cpu_charge_insn(c + 8 + 4 + 20); c = 0; AddScore(17); } else c += 10;
                    uint16_t power = rd16((uint16_t)(s + 0x26));
                    obj_wr16(s, 0x26, 0xFFFF);
                    c += 12 + 16 + 20 + 16 + 38 + 8 + 2 * __builtin_popcount(rd16((uint16_t)(t + 0x24))) + 16;
                    if (boss_damage(t, power)) { cpu_charge_insn(c + 12 + 16 * 6 + 18); c = 10; boss_down(); } else c += 10;
                    break;
                }
            } else {
                c += 8 + 10 + 12;
                if (ow(t, 0x24) < 0) { c += 10; goto next; }
                c += 12 + 16;
                if (obit(t, 0x23, 4)) { c += 10; blocked = 1; }
                else {
                    c += 8 + 12 + 12 + 8 + 4;
                    blocked = (rd8((uint16_t)(s + 0x23)) & 0x0F & rd8((uint16_t)(t + 0x23))) != 0;
                    c += blocked ? 10 : 8;
                }
                if (!blocked) {
                    cpu_charge_insn(c + 20 + 20 + 8 + 20);
                    c = 12 + 16 + 16;
                    obset(s, 0x22, 7);
                    obset(t, 0x22, 6);
                    QueueSoundUnless2(0xAE);
                    uint16_t power = rd16((uint16_t)(s + 0x26));
                    obj_wr16(s, 0x26, 0xFFFF);
                    obj_wr16(t, 0x24, (uint16_t)(rd16((uint16_t)(t + 0x24)) - power));
                    if (ow(t, 0x24) >= 0) {
                        c += 10 + 16;
                        if (!obit(s, 0x23, 7)) { cpu_charge_insn(c + 12 + 4 + 20); c = 10; AddScore(33); } else c += 10;
                        break;
                    }
                    c += 8 + 12 + 4 + 12 + 16;
                    obj_wr16(s, 0x26, (uint16_t)(0 - rd16((uint16_t)(t + 0x24))));
                    if (obit(t, 0x23, 6)) {
                        c += 8 + 16;
                        wr16(v_targets, (uint16_t)(rd16(v_targets) - 1));
                        if ((int16_t)rd16(v_targets) < 0) { c += 8 + 16; wr16(v_targets, 0); } else c += 10;
                    } else c += 10;
                    c += 16;
                    if (!obit(t, 0x23, 7)) { cpu_charge_insn(c + 12 + 18); c = 10; CountKill(); } else c += 10;
                    break;
                }
            }
            c += 20 + 16 + 20 + 20 + 10;
            clr8((uint16_t)(s + 0x21), 6);
            wr8((uint16_t)(s + 0x23), 0x50);
            obset(t, 0x22, 3);
            obset(t, 0x22, 0);
            break;
        next:
            c += k ? 10 : 14;
        } while (k-- != 0);
        c += 8 + (n ? 10 : 14);
    }
    cpu_charge_insn(c + 16);
}

/* $013E9A. The player (its box from +$28-$2B) against what hurts it (not while bit 4 of
 * v_playerAction's low byte), a solid one (bit 5 of +$23) is only told, with the player not shielded (bit 4 of
 * its +$23) the hostile is told (bit 7 of +$22), and one that hurts (bit 6 of +$21) takes its
 * +$26 off the health (1 left stays 1 but at 1, 0), adds to v_damage and knocks the player back
 * (hurt). One that grabs (bit 1), every 256 frames, holds the player if it can be held
 * (bit 0 of its +$21). */
void PlayerHitHostiles(void)
{
    /* charged by instruction (the 68000's times, abcd 18), the median was 358 a call */
    if (bit8(v_playerAction + 1, 4)) { cpu_charge_insn(16 + 10 + 16); return; }
    uint32_t c = 16 + 12 + 16;
    wr8(v_grabTimer, (uint8_t)(rd8(v_grabTimer) - 1));
    if ((int8_t)rd8(v_grabTimer) < 0) { c += 8 + 16; wr8(v_grabTimer, 0xFF); } else c += 10;
    wr32(v_knockSpeed, 0);
    uint16_t p = PLAYER_OBJ;
    c += 24 + 8 + 12;                                     /* clr.l abs.w 24, movea.w #, tst.b d16 */
    if (!rd8((uint16_t)(p + 0x21))) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 4 * (12 + 4 + 12) + 8 + 12;
    uint16_t x0 = (uint16_t)((int8_t)rd8((uint16_t)(p + 0x2A)) + rd16((uint16_t)(p + 0x10)));
    uint16_t x1 = (uint16_t)((int8_t)rd8((uint16_t)(p + 0x2B)) + rd16((uint16_t)(p + 0x10)));
    uint16_t y0 = (uint16_t)((int8_t)rd8((uint16_t)(p + 0x28)) + rd16((uint16_t)(p + 0x14)));
    uint16_t y1 = (uint16_t)((int8_t)rd8((uint16_t)(p + 0x29)) + rd16((uint16_t)(p + 0x14)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | y0;
    uint16_t list = v_hostileList;
    uint16_t k = rd16(v_hostileCount);
    if ((int16_t)k < 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12;
    do {
        uint16_t h = rd16(list);
        list = (uint16_t)(list + 2);
        c += 8 + 12;
        if ((int16_t)(x1 - rd16((uint16_t)(h + 0x3C))) < 0) { c += 10; goto next; }
        c += 12 + 12;
        if ((int16_t)(x0 - rd16((uint16_t)(h + 0x3E))) >= 0) { c += 10; goto next; }
        c += 12 + 12;
        if ((int16_t)(y0 - rd16((uint16_t)(h + 0x3A))) >= 0) { c += 10; goto next; }
        c += 12 + 12;
        if ((int16_t)(y1 - rd16((uint16_t)(h + 0x38))) < 0) { c += 10; goto next; }
        c += 12 + 16;
        if (obit(h, 0x23, 5)) { c += 8 + 20 + 10; obset(h, 0x22, 7); goto next; }
        c += 10 + 16;
        if (obit(p, 0x23, 4)) { c += 10; goto next; }
        c += 8 + 20 + 12 + 10;                            /* bne.s, bset #,d16, move.b d16, btst #,d6 10 */
        obset(h, 0x22, 7);
        uint8_t kind = rd8((uint16_t)(h + 0x21));
        if (kind & 0x40) {
            c += 8 + 12 + 8 + 16 + 12 + 16;
            wr8((uint16_t)(p + 0x22), rd8((uint16_t)(p + 0x22)) | (rd8((uint16_t)(h + 0x21)) & 0x48));
            uint16_t damage = rd16((uint16_t)(h + 0x26));
            if (rd16(v_health) == 1) {
                c += 8 + 16 + 10;
                wr16(v_health, 0);
            } else {
                c += 10 + 16;
                wr16(v_health, (uint16_t)(rd16(v_health) - damage));
                if ((int16_t)rd16(v_health) < 0) { c += 8 + 16 + 10; wr16(v_health, 1); } else c += 10;
            }
            /* hurt's instructions, its branches from the RAM before it runs */
            c += 8 + 8 + 16 + 4 + 18 + 18 + (rd16(v_damage) == 0x9999 ? 8 + 16 : 10) + 28 + 12 + 20 + 16 + 16;
            if (obit(h, 0x21, 1)) c += 10 + 16;
            else {
                uint16_t lo = 0x10, hi = 0x3C;
                c += 8 + 16 + 8 + 8 + 12;
                if (!rd16(v_difficulty)) { lo = 0x20; hi = 0x78; c += 8 + 8 + 8; } else c += 10;
                c += 4;
                if ((int16_t)(lo - damage) >= 0) c += 8 + 12 + 16;
                else { c += 10 + 4; c += (int16_t)(hi - damage) < 0 ? 8 + 12 + 16 : 10 + 12 + 16; }
            }
            cpu_charge_insn(c);
            hurt(h, damage);
            return;
        }
        c += 10 + 10;
        if (!(kind & 2)) { c += 10; goto next; }
        c += 8 + 12;
        if ((int8_t)rd8(v_grabTimer) >= 0) { c += 10; goto next; }
        c += 8 + 16;
        if (!obit(p, 0x21, 0)) { c += 8 + 10 + 10; goto next; }
        c += 10 + 20 + 20 + 20;
        clr8((uint16_t)(p + 0x21), 0);
        obset(p, 0x22, 1);
        obset(h, 0x22, 1);
    next:
        c += k ? 10 : 14;
    } while (k-- != 0);
    cpu_charge_insn(c + 16);
}

/* loc_13F9C, the hurt counted (v_damage, BCD, 9999 at most), the hostile's speed kept for the
 * knock back, the bar's change, and (unless the hostile grabs) the player's knock back time
 * the hurt within 16-60 (32-120 on the easiest) */
static void hurt(uint16_t hostile, uint16_t damage)
{
    bcd_up(v_damage);
    wr32(v_knockSpeed, rd32((uint16_t)(hostile + 0x18)));
    wr16(v_healthDelta, damage);
    wr16(v_healthDelta, rd16(v_healthDelta) | 0x8000);
    wr16(v_healthDeltaTimer, 0x30);
    if (obit(hostile, 0x21, 1)) return;
    wr16(v_freeze, 4);
    uint16_t lo = 0x10, hi = 0x3C;
    if (!rd16(v_difficulty)) { lo = 0x20; hi = 0x78; }
    if ((int16_t)(lo - damage) >= 0) { wr16(PLAYER_OBJ + 0x5E, lo); return; }
    if ((int16_t)(hi - damage) < 0) { wr16(PLAYER_OBJ + 0x5E, hi); return; }
    wr16(PLAYER_OBJ + 0x5E, damage);
}

/* $01400C. The special attack (the object at $C5C0, a 56x60 box) against what hurts the player
 * (told, $90 on +$22) and the targets, a boss part while the boss has health takes the attack's
 * power (+$26) times its +$24, another target, its vitality not negative, loses the power. */
/* the 68000's time of a box test (4 cmp.w d16(An),Dn and their branches) that fails at test `fail`
 * (0-3) or passes (4) */
static uint32_t box_cycles(int fail)
{
    return fail < 4 ? (uint32_t)(fail * (12 + 8) + 12 + 10) : 4 * (12 + 8);
}

/* which of the box tests fails first (4, none), as in_target orders them */
static int box_fail(uint16_t t, uint16_t x0, uint16_t x1, uint16_t y0, uint16_t y1, int hostile)
{
    int o = hostile ? 8 : 0;                              /* (the hostile box at +$38-$3E, the target's at +$30-$36) */
    if ((int16_t)(x1 - rd16((uint16_t)(t + 0x34 + o))) < 0) return 0;
    if ((int16_t)(x0 - rd16((uint16_t)(t + 0x36 + o))) >= 0) return 1;
    if ((int16_t)(y0 - rd16((uint16_t)(t + 0x32 + o))) >= 0) return 2;
    if ((int16_t)(y1 - rd16((uint16_t)(t + 0x30 + o))) < 0) return 3;
    return 4;
}

void SpecialHitsTargets(void)
{
    /* charged by instruction (the 68000's times, the callees' time theirs), the fit, 38 and 164 a
     * target, missed the hostiles' loop (rush0's frame 5072, 55,902 master clocks on the oracle) */
    uint16_t a = 0xC5C0;
    uint32_t c = 8 + 8;
    if (!rd16(a)) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 12;
    if (!rd8((uint16_t)(a + 0x21))) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 4 * 16 + 8 + 12;
    uint16_t x0 = (uint16_t)(rd16((uint16_t)(a + 0x10)) - 28), x1 = (uint16_t)(rd16((uint16_t)(a + 0x10)) + 28);
    uint16_t y0 = (uint16_t)(rd16((uint16_t)(a + 0x14)) - 30), y1 = (uint16_t)(rd16((uint16_t)(a + 0x14)) + 30);
    reg_d2 = 0xFFFF0000u | y0;   /* moveq #-30 */
    uint16_t list = v_hostileList;
    uint16_t k = rd16(v_hostileCount);
    if ((int16_t)k >= 0) {
        c += 12;
        do {
            uint16_t h = rd16(list);
            list = (uint16_t)(list + 2);
            int f = box_fail(h, x0, x1, y0, y1, 1);
            c += 8 + box_cycles(f) + (k ? 10 : 14);
            if (f < 4) continue;
            c += 20;
            wr8((uint16_t)(h + 0x22), rd8((uint16_t)(h + 0x22)) | 0x90);
        } while (k-- != 0);
    } else c += 10;
    c += 8 + 8 + 4 + 12;
    list = v_targetList;
    k = rd16(v_targetCount);
    if ((int16_t)k < 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12;
    do {
        uint16_t t = rd16(list);
        list = (uint16_t)(list + 2);
        int f = box_fail(t, x0, x1, y0, y1, 0);
        c += 8 + box_cycles(f) + (k ? 10 : 14);           /* (the fetch, the tests, dbf) */
        if (f < 4) continue;
        c += 12;
        if (obit(t, 0x21, 4)) {
            c += 10 + 16;
            if (!bit8(v_flashFlags, 2)) {
                c += 8 + 12;
                if (!rd16(v_bossHealth)) { c += 10; continue; }
                c += 8;
            } else c += 10;
            c += 20 + 16;
            obset(a, 0x22, 7);
            if (bit8(v_flashFlags, 1)) { c += 10; continue; }
            c += 8 + 16;
            if (obit(t, 0x23, 4)) { c += 10; continue; }
            cpu_charge_insn(c + 8 + 16 + 8 + 20);
            c = 0;
            QueueSoundUnless2(0xAE);
            uint8_t power = rd8((uint16_t)(a + 0x21));
            wr8(v_specialHits, rd8(v_specialHits) | power);
            set8(v_specialHits, 0);
            set8(v_flashFlags, 0);
            wr8((uint16_t)(t + 0x22), rd8((uint16_t)(t + 0x22)) | power);
            c += 20 + 12 + 16 + 20 + 20 + 16 + 12 + 20 + 16 + 38 + 8 + 2 * (uint32_t)__builtin_popcount(rd16((uint16_t)(t + 0x24))) + 16;
            if (boss_damage(t, rd16((uint16_t)(a + 0x26)))) { cpu_charge_insn(c + 8 + 96 + 18); c = 10; boss_down(); }
            else c += 10;
        } else {
            c += 8 + 10 + 12;
            if (ow(t, 0x24) < 0) { c += 10; continue; }
            c += 12 + 20 + 20 + 16;
            wr8((uint16_t)(t + 0x22), rd8((uint16_t)(t + 0x22)) | 0x10);
            wr8((uint16_t)(a + 0x22), rd8((uint16_t)(a + 0x22)) | 0x80);
            if (obit(t, 0x23, 4)) { c += 10; continue; }
            cpu_charge_insn(c + 12 + 20 + 16 + 8 + 20);
            c = 0;
            wr8((uint16_t)(t + 0x22), rd8((uint16_t)(t + 0x22)) | 0x50);
            QueueSoundUnless2(0xAE);
            obj_wr16(t, 0x24, (uint16_t)(rd16((uint16_t)(t + 0x24)) - rd16((uint16_t)(a + 0x26))));
            c += 20 + 12 + 16;
            if (ow(t, 0x24) >= 0) { c += 10; continue; }
            c += 12 + 16;
            if (obit(t, 0x23, 6)) {
                c += 8 + 16;
                wr16(v_targets, (uint16_t)(rd16(v_targets) - 1));
                if ((int16_t)rd16(v_targets) < 0) { c += 8 + 16; wr16(v_targets, 0); } else c += 10;
            } else c += 10;
            c += 16;
            if (obit(t, 0x23, 7)) { c += 12; continue; }
            cpu_charge_insn(c + 12 + 18);
            c = 10;
            CountKill();
        }
    } while (k-- != 0);
    cpu_charge_insn(c + 16);
}

/* $014190. The strikers (each a 16x16 box) against the targets, as the special attack's but
 * a hit on a target marks it $40 and the striker's own +$21 marks the boss part. */
void StrikersHitTargets(void)
{
    /* charged by instruction (the 68000's times, mulu 38 + 2 a set bit of its source, the
     * callees' time theirs), paid before each call as the cartridge runs, the median was 46 */
    uint16_t list = v_strikerList;
    uint16_t k = rd16(v_strikerCount);
    if ((int16_t)k < 0) { cpu_charge_insn(8 + 12 + 10 + 16); return; }
    uint32_t c = 8 + 12 + 12 + 4;                         /* movea.w, move.w, bmi.w, moveq */
    do {
        uint16_t s = rd16(list);
        list = (uint16_t)(list + 2);
        uint16_t x0 = (uint16_t)(rd16((uint16_t)(s + 0x10)) - 8), x1 = (uint16_t)(rd16((uint16_t)(s + 0x10)) + 8);
        uint16_t y0 = (uint16_t)(rd16((uint16_t)(s + 0x14)) - 8), y1 = (uint16_t)(rd16((uint16_t)(s + 0x14)) + 8);
        reg_d2 = 0xFFFF0000u | y0;   /* moveq #-8 */
        uint16_t tl = v_targetList;
        uint16_t j = rd16(v_targetCount);
        c += 8 + 4 * (4 + 12) + 8 + 12;                   /* movea.w, moveq and add.w x4, movea.w, move.w */
        if ((int16_t)j < 0) { cpu_charge_insn(c + 10 + 16); return; }
        c += 12;
        do {
            uint16_t t = rd16(tl);
            tl = (uint16_t)(tl + 2);
            c += 8 + 12;
            if ((int16_t)(x1 - rd16((uint16_t)(t + 0x34))) < 0) { c += 10; goto next; }
            c += 8 + 12;
            if ((int16_t)(x0 - rd16((uint16_t)(t + 0x36))) >= 0) { c += 10; goto next; }
            c += 8 + 12;
            if ((int16_t)(y0 - rd16((uint16_t)(t + 0x32))) >= 0) { c += 10; goto next; }
            c += 8 + 12;
            if ((int16_t)(y1 - rd16((uint16_t)(t + 0x30))) < 0) { c += 10; goto next; }
            c += 8 + 12;                                  /* bmi.s, btst d5 */
            if (obit(t, 0x21, 4)) {
                c += 10 + 16;
                if (!bit8(v_flashFlags, 2)) {
                    c += 8 + 12;
                    if (!rd16(v_bossHealth)) { c += 10; goto next; }
                    c += 12;
                } else c += 10;
                c += 20 + 16;                             /* bset, btst */
                obset(s, 0x22, 7);
                if (bit8(v_flashFlags, 1)) { c += 10; goto next; }
                c += 8 + 16;
                if (obit(t, 0x23, 4)) { c += 10; goto next; }
                cpu_charge_insn(c + 8 + 16 + 8 + 20);     /* bne.s, movem.l, move.b, jsr */
                QueueSoundUnless2(0xAE);
                wr8(v_specialHits, rd8(v_specialHits) | 0x40);
                set8(v_flashFlags, 0);
                wr8((uint16_t)(t + 0x22), rd8((uint16_t)(t + 0x22)) | rd8((uint16_t)(s + 0x21)));
                /* movem.l, ori.b, bset, move.b, or.b, move.w, move.w, move.w, mulu.w, sub.w */
                c = 20 + 20 + 20 + 12 + 16 + 12 + 24 + 16 + 38 + 8 + 2 * (uint32_t)__builtin_popcount(rd16((uint16_t)(t + 0x24))) + 16;
                if (boss_damage(t, rd16((uint16_t)(s + 0x26)))) {
                    cpu_charge_insn(c + 8 + 6 * 16 + 18);  /* bpl.s, the clr's, bsr.w */
                    boss_down();
                    c = 10;                               /* bra.w */
                } else c += 10;
            } else {
                c += 8 + 10 + 12;                         /* bne.s, beq.w, tst.w */
                if (ow(t, 0x24) < 0) { c += 10; goto next; }
                c += 12 + 20 + 16;                        /* bmi.w, bset, btst */
                obset(s, 0x22, 7);
                if (obit(t, 0x23, 4)) { c += 10; goto next; }
                wr8((uint16_t)(t + 0x22), rd8((uint16_t)(t + 0x22)) | 0x40);
                cpu_charge_insn(c + 12 + 20 + 16 + 8 + 20);   /* bne.w, ori.b, movem.l, move.b, jsr */
                QueueSoundUnless2(0xAE);
                obj_wr16(t, 0x24, (uint16_t)(rd16((uint16_t)(t + 0x24)) - rd16((uint16_t)(s + 0x26))));
                c = 20 + 12 + 16;                         /* movem.l, move.w, sub.w */
                if (ow(t, 0x24) >= 0) { c += 10; goto next; }
                c += 12 + 16;                             /* bpl.w, btst #6 */
                if (obit(t, 0x23, 6)) {
                    c += 8 + 16;
                    wr16(v_targets, (uint16_t)(rd16(v_targets) - 1));
                    if ((int16_t)rd16(v_targets) < 0) { c += 8 + 16; wr16(v_targets, 0); } else c += 10;
                } else c += 10;
                c += 16;                                  /* btst #7 */
                if (obit(t, 0x23, 7)) { c += 10; goto next; }
                cpu_charge_insn(c + 12 + 18);             /* bne.w, bsr.w */
                CountKill();
                c = 10;                                   /* bra.w */
            }
        next:
            c += j ? 10 : 14;                             /* dbf d6 */
        } while (j-- != 0);
        c += k ? 10 : 14;                                 /* dbf d7 */
    } while (k-- != 0);
    cpu_charge_insn(c + 16);
}

/* $0144A6. One more enemy destroyed (v_kills, BCD, 9999 at most). */
void CountKill(void)
{
    bcd_up(v_kills);
}
