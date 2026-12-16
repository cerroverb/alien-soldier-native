/* Shield Viper (stages 20 and 21's boss, object type $34C at $C620, $04DDD2-$04ED95 and
 * $04F26E-$04F8EF), a head that spins (its angle +$56, turned by $9400 a frame) and flies the
 * way it faces at the speed $941C, with 24 shields (type $370, the slots after it) that follow
 * its path through the trails at $94A0 (angles) and $9700 (positions), a core at +$960 that
 * fires bursts, and its aura (type $3A8 at +$9C0), three rings drawn into the tiles at $9C00,
 * DMAed to VRAM $3A80. Its shields and their pieces, $04ED96-$04F26D, a shield throws a piece
 * ($378, its slot in +$5C) that becomes a spinning blade ($37C), $374 a burst. Alien Soldier's
 * own code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u
#define SPIN_TABLE 0x04F598u        /* the pictures by eighths of a turn, attributes, -1, picture */
#define SIDE 0x9400u                /* byte, bit 7, the boss faces left */
#define SPIN 0x9400u                /* word, added to the head's angle a frame */
#define SPREAD_STEP 0x9404u         /* word, the shields' spread, an angle a shield */
#define ANCHOR_X 0x9408u            /* words, the objects the head's x and y follow (itself) */
#define ANCHOR_Y 0x940Au
#define LAST_POS 0x940Cu            /* long, the head's last position, x then y */
#define BOB_ANGLE 0x9410u           /* word, the bob's angle (a byte), and its step */
#define BOB_STEP 0x9412u
#define SPREAD 0x9415u              /* byte, bit 0, the shields spread around the head */
#define TURNS 0x9416u               /* byte, the dives counted (bit 0 the side, bit 1 the way) */
#define BOB 0x941Au                 /* word, the bob, a sine times 16 */
#define SPEED 0x941Cu               /* word, the head's speed, wobbled by the words at $4F28C */
#define SPEED_STEP 0x941Eu          /* word, the wobble's index */
#define ORDER 0x9420u               /* 16 words, the pieces' places, shuffled */
#define NEAR_TOGGLE 0x9440u         /* word, every other time, the near attack */
#define RING1 0x9450u               /* longs, the rings' speeds (their high words added) */
#define RING2 0x9454u
#define RING3 0x9458u
#define RING1_ROW 0x945Cu           /* words, the rings' rows, to $30 */
#define RING2_ROW 0x945Eu
#define RING3_ROW 0x9460u
#define ANGLE_TRAIL 0x94A0u         /* 97 words, the head's past angles */
#define SPREAD_TRAIL 0x9620u        /* 65 words, the angles of the spread's tail */
#define POS_TRAIL 0x9700u           /* 97 longs, the head's past positions */
#define RING_TILES 0x9C00u          /* 96 longs, the aura's tiles, built from $9D80 down */
#define RING_TILES_END 0x9D80u
#define AURA_COLOUR 0xE310u         /* the aura's colour, palette line 0's 8th */
#define PLAYER_LAYER 0xA420u        /* byte, the player object's +$20 */
#define BOSS 0xC620u                /* the head's slot */
#define SHIELDS 0x60u               /* from the head, 24 shields */
#define CORE 0x960u                 /* type $10 */
#define AURA 0x9C0u                 /* type $3A8 */
#define HEAD_TABLE 0x04F558u        /* the head's pictures by eighths of a turn */
#define SHIELD_LIST 0x04E1E0u       /* 24 shields, a radius, a byte for +$5E, a picture */
#define PIECE_LIST 0x04E944u        /* 32 pieces of 12 bytes, x, y, a turn, 0, a speed, 0 */
#define STATES 0x04DFE6u            /* by +4, words, each an offset from itself */
#define AURA_STATES 0x04F756u

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static void d2_w(uint16_t v) { reg_d2 = (reg_d2 & 0xFFFF0000u) | v; }   /* move.w ...,d2 */
static int16_t sine(int16_t at) { return (int16_t)rom16(SINE + (uint32_t)(int32_t)at); }

/* jmp through a table of words, each an offset from itself */
static void jump(uint32_t table, uint16_t i, uint16_t obj)
{
    uint32_t at = table + i;
    call_object(at + (uint32_t)(int16_t)rom16(at), obj);
}

/* $04ED96. Type $370, a shield, turned toward +$54, then the state's routine (the table at
 * $4EDA8, states 0 and 8 are rts). */
void ViperShield(uint16_t obj)
{
    cpu_charge_insn(4 + 18);
    ViperTurn(obj);
    uint16_t state = w(obj, 4);
    cpu_charge_insn(12 + 12 + 12 + 8);   /* states 0 and 8 are an rts, charged by call_object */
    jump(0x04EDA8, state, obj);
}

/* $04EDBA. State 2, the piece (+$5C) takes the shield's look and angle, the shield hidden and
 * harmless (its harm kept in +$5A), then state 4 the same frame. */
void ViperShieldThrow(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    wr16((uint16_t)(a0 + 2), w(obj, 2));
    wr32((uint16_t)(a0 + 8), rd32((uint16_t)(obj + 8)));
    wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr16((uint16_t)(a0 + 0x56), (uint16_t)((w(obj, 0x56) + w(obj, 0x52)) & 0x1FF));
    wr16((uint16_t)(a0 + 0x50), 0);
    setw(obj, 2, w(obj, 2) & 0x7FFF);
    wr8((uint16_t)(obj + 0x5A), rd8((uint16_t)(obj + 0x21)));
    wr8((uint16_t)(obj + 0x21), 0);
    next_state(obj);
    cpu_charge_insn(12 + 20 + 32 + 20 + 20 + 12 + 12 + 8 + 12 + 16 + 20 + 20 + 16 + 16);
    ViperShieldAim(obj);
}

/* the shield's angle a quarter turn on, toward the boss's side */
static uint16_t quarter(uint16_t obj)
{
    uint16_t angle = (uint16_t)(w(obj, 0x56) + w(obj, 0x52));
    return (uint16_t)(angle + (bit8(SIDE, 7) ? 0xFF80 : 0x80));
}

/* $04EDFE. State 4, the piece held at the shield, after +$48 frames off at speed $10 a quarter
 * turn on. */
void ViperShieldAim(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    cpu_charge_insn(12 + 8 + 4 + 18);
    ViperHold(a0, SPIN_TABLE, obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    uint16_t angle = quarter(obj) & 0x1FE;
    int16_t y = (int16_t)rom16(SINE - 0x80 + angle), x = (int16_t)rom16(SINE + angle);
    wr32((uint16_t)(a0 + 0x18), (uint32_t)(x * 0x10));
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)(y * 0x10));
    next_state(obj);
    cpu_charge_insn(16 + 8 + 12 + 12 + 16 + (bit8(SIDE, 7) ? 8 + 8 + 10 : 10 + 8) + 8 + 12 + 14 + 14
                    + 2 * (muls_cycles(0x10) + 4) + 16 + 16 + 16 + 16);
}

/* $04EE54. State 6, the piece spinning (unless +$5E) until it leaves x $60-$1E0 or y $60-$1A0,
 * then deleted. */
void ViperShieldFly(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    cpu_charge_insn(12 + 12);
    if (!rd8((uint16_t)(obj + 0x5E))) {
        cpu_charge_insn(8 + 18);
        ViperSpin(a0);
    } else {
        cpu_charge_insn(10);
    }
    uint16_t x = rd16((uint16_t)(a0 + 0x10)), y = rd16((uint16_t)(a0 + 0x14));
    int k = x < 0x60 ? 0 : x > 0x1E0 ? 1 : y < 0x60 ? 2 : y > 0x1A0 ? 3 : 4;   /* the check that leaves */
    if (k == 4) {
        cpu_charge_insn(4 * (16 + 8) + 16);
        return;
    }
    cpu_charge_insn(k * (16 + 8) + 16 + 10 + 20 + 16 + 16 + 16 + 16);
    wr16((uint16_t)(a0 + 2), rd16((uint16_t)(a0 + 2)) & 0x7FFF);
    wr16((uint16_t)(a0 + 2), 0x1000);
    setw(obj, 0x5C, 0);
    next_state(obj);
}

/* $04EE9C. State $A, a new piece (+$5C) at the shield, shown, half a turn on, at distance $300. */
void ViperShieldBack(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    wr16((uint16_t)(a0 + 2), w(obj, 2));
    set8((uint16_t)(a0 + 2), 7);
    wr32((uint16_t)(a0 + 8), rd32((uint16_t)(obj + 8)));
    wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr16((uint16_t)(a0 + 0x56), (uint16_t)((w(obj, 0x56) + w(obj, 0x52) + 0x80) & 0x1FF));
    wr16((uint16_t)(a0 + 0x50), 0x300);
    next_state(obj);
    cpu_charge_insn(12 + 20 + 20 + 32 + 20 + 20 + 12 + 12 + 8 + 8 + 12 + 16 + 16);
    ViperShieldReturn(obj);
}

/* $04EEDC. State $C, the piece drawn in by $10 a frame, then 16 frames. */
void ViperShieldReturn(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    cpu_charge_insn(12 + 8 + 4 + 18);
    ViperHold(a0, SPIN_TABLE, obj);
    addw((uint16_t)(a0 + 0x50), -0x10);
    if (rd16((uint16_t)(a0 + 0x50))) {
        cpu_charge_insn(20 + 10 + 16);
        return;
    }
    setw(obj, 0x48, 0x10);
    next_state(obj);
    cpu_charge_insn(20 + 8 + 16 + 16 + 16);
}

/* $04EEFE. State $E, after +$48 frames the shield is back (shown, its harm again), the piece
 * deleted, state 0. */
void ViperShieldDone(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    cpu_charge_insn(12 + 8 + 4 + 18);
    ViperHold(a0, SPIN_TABLE, obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 20 + 20 + 16 + 16 + 16 + 16);
    wr8((uint16_t)(obj + 0x21), rd8((uint16_t)(obj + 0x5A)));
    setw(obj, 2, w(obj, 2) | 0x8000);
    wr16((uint16_t)(a0 + 2), 0x1000);
    setw(obj, 0x5C, 0);
    setw(obj, 4, 0);
}

/* $04EF2E. Type $378, a thrown piece, when bit 0 of $C678 is set it becomes a blade (type $37C)
 * if shown, else it is deleted, otherwise the state's routine (the table at $4EF6A). */
void ViperPiece(uint16_t obj)
{
    if (bit8(0xC678, 0)) {
        if (bit8((uint16_t)(obj + 2), 7)) {
            cpu_charge_insn(16 + 8 + 16 + 8 + 16 + 24 + 12 + 16 + 16);
            setw(obj, 0x48, 4);
            wr32((uint16_t)(obj + 0x4C), SPIN_TABLE);
            wr16(obj, 0x37C);
            setw(obj, 4, 0);
            return;
        }
        cpu_charge_insn(16 + 8 + 16 + 10 + 16 + 16);
        setw(obj, 2, 0x1000);
        return;
    }
    cpu_charge_insn(16 + 10 + 12 + 12 + 12 + 8);
    jump(0x04EF6A, w(obj, 4), obj);
}

/* $04EF70. The piece's state 0, after +$4A frames it hurts, 16 frames. */
void ViperPieceArm(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4A), -1);
    if (w(obj, 0x4A)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 16 + 16 + 16 + 24 + 24 + 16 + 16 + 16);
    setw(obj, 0x48, 0x10);
    wr8((uint16_t)(obj + 0x21), 0xC0);
    wr8((uint16_t)(obj + 0x23), 0x10);
    wr32((uint16_t)(obj + 0x2C), 0xFE02FE02);
    wr32((uint16_t)(obj + 0x28), 0xF808F808);
    setw(obj, 0x26, 0x80);
    next_state(obj);
}

/* $04EFA4. The piece's state 2, spinning, blinking for +$48 frames, then shown and off at the
 * speeds in +$4C and +$50. */
void ViperPieceBlink(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperSpinSelf(obj);
    cpu_charge_insn(16);
    if (bit8(v_gameFrames + 1, 0)) {
        cpu_charge_insn(8 + 20 + 10);
        clr8((uint16_t)(obj + 2), 7);
    } else {
        cpu_charge_insn(10 + 20);
        set8((uint16_t)(obj + 2), 7);
    }
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 20 + 32 + 32 + 16 + 16);
    set8((uint16_t)(obj + 2), 7);
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x4C)));
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x50)));
    next_state(obj);
}

/* $04EFDC. The piece's state 4, spinning, deleted once past x $60-$1E0 or y $60-$1A0 the way it
 * moves. */
void ViperPieceFly(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperSpinSelf(obj);
    cpu_charge_insn(16);
    if (!bit8((uint16_t)(obj + 0x18), 7)) {
        cpu_charge_insn(8 + 16);
        if (w(obj, 0x10) > 0x1E0) goto gone;
        cpu_charge_insn(8 + 10);
    } else {
        cpu_charge_insn(10 + 16);
        if (w(obj, 0x10) < 0x60) goto gone;
        cpu_charge_insn(8);
    }
    cpu_charge_insn(16);
    if (!bit8((uint16_t)(obj + 0x1C), 7)) {
        cpu_charge_insn(8 + 16);
        if (w(obj, 0x14) > 0x1A0) goto gone;
        cpu_charge_insn(8 + 10 + 16);
        return;
    }
    cpu_charge_insn(10 + 16);
    if (w(obj, 0x14) >= 0x60) {
        cpu_charge_insn(8 + 16);
        return;
    }
gone:
    cpu_charge_insn(10 + 16 + 16);
    setw(obj, 2, 0x1000);
}

/* $04F01E. ViperSpin for the object itself. */
void ViperSpinSelf(uint16_t obj)
{
    cpu_charge_insn(4);
    ViperSpin(obj);
}

/* $04F020. The picture by +$56 (the table at $4F598), +$56 on by $10. */
void ViperSpin(uint16_t a0)
{
    cpu_charge_insn(12 + 8 + 4 + 18);
    ViperPicture(rd16((uint16_t)(a0 + 0x56)), a0, SPIN_TABLE);
    addw((uint16_t)(a0 + 0x56), 0x10);
    cpu_charge_insn(20 + 16);
}

/* $04F036. The piece (a0) held at distance +$50 a quarter turn on from the shield (a5), spinning
 * by +$54 (pictures from a1) unless +$5E. */
void ViperHold(uint16_t a0, uint32_t table, uint16_t obj)
{
    uint16_t angle = quarter(obj) & 0x1FE;
    int16_t y = (int16_t)rom16(SINE - 0x80 + angle), x = (int16_t)rom16(SINE + angle);
    int16_t r = (int16_t)rd16((uint16_t)(a0 + 0x50));
    wr32((uint16_t)(a0 + 0x10), (uint32_t)(x * r) + rd32((uint16_t)(obj + 0x10)));
    wr32((uint16_t)(a0 + 0x14), (uint32_t)(y * r) + rd32((uint16_t)(obj + 0x14)));
    cpu_charge_insn(12 + 12 + 16 + (bit8(SIDE, 7) ? 8 + 8 + 10 : 10 + 8) + 8 + 12 + 14 + 14
                    + 2 * (muls_cycles((uint16_t)r) + 8) + 18 + 18 + 16 + 16 + 12);
    if (rd8((uint16_t)(obj + 0x5E))) {
        cpu_charge_insn(10 + 16);
        return;
    }
    cpu_charge_insn(8 + 12 + 18);
    ViperPicture(rd16((uint16_t)(a0 + 0x54)), a0, table);
    addw((uint16_t)(a0 + 0x54), 0x10);
    cpu_charge_insn(20 + 16);
}

/* $04F090. The object's (a0) angle +$52 turned one step toward +$54, twice. */
void ViperTurn(uint16_t a0)
{
    for (int i = 0; i < 2; i++) {
        uint16_t d = (uint16_t)((rd16((uint16_t)(a0 + 0x54)) - rd16((uint16_t)(a0 + 0x52))) & 0x1FF);
        if (!d) return;
        addw((uint16_t)(a0 + 0x52), d < 0x100 ? 1 : -1);
    }
}

/* $04F0BA. A burst (type $374) in slot a0, a sound one frame in 4. */
void ViperSpawnBurst(uint16_t a0)
{
    wr16(a0, 0x374);
    wr16((uint16_t)(a0 + 2), 0xCC80);
    wr8((uint16_t)(a0 + 0x21), 0x40);
    wr32((uint16_t)(a0 + 0x2C), 0xFF01FF01);
    wr32((uint16_t)(a0 + 8), 0x0ECFF4);
    wr16((uint16_t)(a0 + 0xE), 0x8300);
    wr16((uint16_t)(a0 + 0x26), 0x28);
    wr16((uint16_t)(a0 + 0x48), 0x10);
    wr16((uint16_t)(a0 + 0xC), 0);
    if (bit8(v_gameFrames + 1, 1) || bit8(v_gameFrames + 1, 0)) return;
    QueueSoundUnless2(0x58);
}

/* $04F10C. Type $374, a burst, knocked away when struck (bit 4 of +$22), else its pictures
 * and times from the table at $4F15E (8 bytes each), deleted at the end (-1). */
void ViperBurst(uint16_t obj)
{
    if (bit8((uint16_t)(obj + 0x22), 4)) {
        clr8((uint16_t)(obj + 0x22), 4);
        DropHealthMaybeHere(obj, 7);
        return;
    }
    if (w(obj, 4)) {
        addw((uint16_t)(obj + 0x48), -1);
        if (!w(obj, 0x48)) setw(obj, 4, 0);
        return;
    }
    uint32_t at = 0x04F15E + (uint32_t)(int16_t)w(obj, 0x5C);
    setw(obj, 0x48, rom16(at));
    if ((int16_t)w(obj, 0x48) < 0) {
        setw(obj, 2, 0x1000);
        return;
    }
    wr32((uint16_t)(obj + 8), rom32(at + 4));
    setw(obj, 0xC, 0);
    addw((uint16_t)(obj + 0x5C), 8);
    next_state(obj);
}

/* $04F1A6. Type $37C, a blade, the state's routine (the table at $4F1B2, state 4 is an rts). */
void ViperBlade(uint16_t obj)
{
    jump(0x04F1B2, w(obj, 4), obj);
}

/* $04F1B8. The blade's state 0, after +$48 frames harmless, a spark, off an eighth of its speed
 * by its angle (+$56 + +$52). */
void ViperBladeStart(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    setw(obj, 2, 0xCE80);
    wr8((uint16_t)(obj + 0x21), 0);
    next_state(obj);
    ViperSpark(obj);
    uint16_t angle = (uint16_t)((w(obj, 0x56) + w(obj, 0x52)) & 0x1FE);
    int32_t y = (int16_t)rom16(SINE - 0x80 + angle), x = (int16_t)rom16(SINE + angle);
    wr32((uint16_t)(obj + 0x58), (uint32_t)(x >> 3));
    wr32((uint16_t)(obj + 0x5C), (uint32_t)(y >> 3));
}

/* $04F1FC. The blade's state 2, speeding up by +$58 and +$5C, spinning (the pictures at +$4C)
 * when it has them. */
void ViperBladeFly(uint16_t obj)
{
    addl((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x58)));
    addl((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x5C)));
    if (!rd32((uint16_t)(obj + 0x4C))) return;
    addw((uint16_t)(obj + 0x56), 0x10);
    ViperPicture((uint16_t)(w(obj, 0x56) + w(obj, 0x52)), obj, rd32((uint16_t)(obj + 0x4C)));
}

/* $04F22C. A rising spark where the object is, a sound when it has a box (+$2C). */
void ViperSpark(uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    wr32((uint16_t)(a0 + 8), 0x0E9560);
    Spark88(a0);
    wr8((uint16_t)(a0 + 0x20), 0);
    wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
    wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
    wr32((uint16_t)(a0 + 0x1C), 0xFFFE0000);
    if (w(obj, 0x2C)) QueueSoundUnless2(0xC1);
}

/* $04F530. The object's (a0) flips and picture by the angle d0 (eighths, entries of 8 bytes at
 * a1, the flip bits, then the picture at +4). */
void ViperPicture(uint16_t angle, uint16_t a0, uint32_t table)
{
    uint32_t a2 = table + ((uint16_t)((angle + 0x20) & 0x1C0) >> 3);
    uint16_t flips = bus_rd16(a2);
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0xF7FF);
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) & 0xEFFF);
    wr16((uint16_t)(a0 + 0xE), rd16((uint16_t)(a0 + 0xE)) | flips);
    wr32((uint16_t)(a0 + 8), bus_rd32(a2 + 4));
}

/* ---- the boss ---- */

/* $04DDD2. The type's routine, once started, the world x in +$5A, the pictures, the flash, the
 * death when the boss's health is gone (state $70), while alive, the bob from its angle, the
 * head turned toward +$54, with the shields spread, each at its angle and radius from the sum
 * before it, the head placed from its anchors, the shields from it, the angle of the 13th given
 * to the first 17 and the last 8 hung from the 17th through SPREAD_TRAIL, else (the recorded
 * play) the head's angle and position pushed into the trails when it moves, each shield's angle
 * and position from 8 and 16 bytes further in, the speed's wobble, then the state. */
void Viper(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call, the fit was 80 and
     * 8,374 after the state's routine. DBF(n), a dbf loop's n turns. */
#define DBF(n) ((n) * 10 + 4)
    if (!w(obj, 4)) {
        cpu_charge_insn(12 + 10 + 12 + 12 + 12 + 8);          /* tst.w, beq.w, the state's jump */
        jump(STATES, w(obj, 4), obj);
        return;
    }
    cpu_charge_insn(12 + 12 + 12 + 12 + 12 + 18);             /* tst.w, beq.w, move.w, add.w, move.w, bsr.w */
    setw(obj, 0x5A, (uint16_t)(w(obj, 0x10) + rd16(v_camX)));
    ViperPictures(obj);
    cpu_charge_insn(20);                                      /* jsr */
    FlashColoursDefault();
    uint32_t c;
    if (bit8(v_flashFlags, 1)) c = 16 + 10;                   /* btst, bne.s */
    else if (rd16(v_bossHealth)) c = 16 + 8 + 12 + 10;        /* tst.w, bne.s */
    else c = 16 + 8 + 12 + 8 + 16 + 16 + 20 + 20;             /* move.b, move.w, bset, bset */
    if (!bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
        wr8(v_flashFlags, 2);
        setw(obj, 4, 0x70);
        set8((uint16_t)(obj + 0x58), 0);
        set8(v_timerStop, 0);
    }
    c += 16;                                                  /* btst */
    if (bit8((uint16_t)(obj + 0x58), 0)) {
        cpu_charge_insn(c + 10 + 12 + 12 + 12 + 8);           /* bne.w, the state's jump */
        jump(STATES, w(obj, 4), obj);
        return;
    }
    /* bne.w, lea, move.w, andi.w, add.w, move.w (d8,a3,d0), ext.l, asl.l, swap, move.w, move.w,
     * add.w, movea.w, bsr.w */
    cpu_charge_insn(c + 12 + 12 + 12 + 8 + 4 + 14 + 4 + 16 + 4 + 12 + 12 + 16 + 4 + 18);
    wr16(BOB, (uint16_t)(((int32_t)sine((int16_t)((rd16(BOB_ANGLE) & 0xFF) * 2 - 0x80)) << 4) >> 16));
    addw(BOB_ANGLE, (int16_t)rd16(BOB_STEP));
    ViperTurn(obj);
    c = 16;                                                   /* btst */
    if (bit8(SPREAD, 0)) {
        uint32_t d5 = 0, d6 = 0;
        c += 12 + 4 + 4 + 8 + 8;                              /* beq.w, moveq, moveq, move.w, lea */
        for (uint16_t a0 = (uint16_t)(obj + SHIELDS); a0 <= obj + 16 * 0x60; a0 += 0x60) {
            uint16_t angle = (uint16_t)((rd16((uint16_t)(a0 + 0x56)) + rd16((uint16_t)(a0 + 0x52))) & 0x1FE);
            int16_t r = (int16_t)rd16((uint16_t)(a0 + 0x50));
            /* move.w, add.w, andi.w, move.w, move.w, muls.w d16, muls.w d16, add.l, add.l,
             * move.l, move.l, lea */
            c += 12 + 12 + 8 + 14 + 14 + 2 * (muls_cycles((uint16_t)r) + 8) + 8 + 8 + 16 + 16 + 8;
            d5 += (uint32_t)((int32_t)sine((int16_t)angle) * r);
            d6 += (uint32_t)((int32_t)sine((int16_t)(angle - 0x80)) * r);
            wr32((uint16_t)(a0 + 0x48), d5);
            wr32((uint16_t)(a0 + 0x4C), d6);
        }
        c += DBF(16);
        uint16_t a0 = rd16(ANCHOR_X);
        /* movea.w, cmpa.w, beq.s (move.l, sub.l, move.l) twice */
        c += 12 + 6 + (a0 != obj ? 8 + 16 + 18 + 16 : 10);
        if (a0 != obj) wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(a0 + 0x10)) - rd32((uint16_t)(a0 + 0x48)));
        a0 = rd16(ANCHOR_Y);
        c += 12 + 6 + (a0 != obj ? 8 + 16 + 18 + 16 : 10);
        if (a0 != obj) wr32((uint16_t)(obj + 0x14), rd32((uint16_t)(a0 + 0x14)) - rd32((uint16_t)(a0 + 0x4C)));
        for (a0 = (uint16_t)(obj + SHIELDS); a0 <= obj + 16 * 0x60; a0 += 0x60) {
            wr32((uint16_t)(a0 + 0x10), rd32((uint16_t)(a0 + 0x48)) + rd32((uint16_t)(obj + 0x10)));
            wr32((uint16_t)(a0 + 0x14), rd32((uint16_t)(a0 + 0x4C)) + rd32((uint16_t)(obj + 0x14)));
        }
        /* move.w, lea, 16 of move.l, add.l, move.l twice, lea */
        c += 8 + 8 + 16 * (16 + 18 + 16 + 16 + 18 + 16 + 8) + DBF(16);
        uint16_t angle = w(obj, 0x4D6);
        for (a0 = obj; a0 <= obj + 16 * 0x60; a0 += 0x60) wr16((uint16_t)(a0 + 0x56), angle);
        /* move.w, move.w, lea, 17 of move.w, lea, move.w, lea, lea */
        c += 12 + 8 + 4 + 17 * (12 + 8) + DBF(17) + 8 + 8 + 8;
        uint16_t a1 = (uint16_t)(obj + 0x600);
        for (a0 = (uint16_t)(obj + 0x660); a0 <= obj + 0x660 + 7 * 0x60; a0 += 0x60) {
            uint16_t at = rd16((uint16_t)(a0 + 0x56)) & 0x1FE;
            int16_t r = (int16_t)rd16((uint16_t)(a0 + 0x50));
            /* move.w, andi.w, move.w, move.w, muls.w d16 twice, add.l d16 twice, move.l twice,
             * movea.w, lea */
            c += 12 + 8 + 14 + 14 + 2 * (muls_cycles((uint16_t)r) + 8) + 18 + 18 + 16 + 16 + 4 + 8;
            wr32((uint16_t)(a0 + 0x10), (uint32_t)((int32_t)sine((int16_t)at) * r) + rd32((uint16_t)(a1 + 0x10)));
            wr32((uint16_t)(a0 + 0x14), (uint32_t)((int32_t)sine((int16_t)(at - 0x80)) * r) + rd32((uint16_t)(a1 + 0x14)));
            a1 = a0;
        }
        /* move.w, add.w, lea, move.w, 65 words of 20, lea, lea, moveq, move.w, 8 of lea,
         * move.w, lea, bra.w */
        c += DBF(8) + 12 + 12 + 8 + 8 + 65 * 20 + DBF(65) + 8 + 8 + 4 + 8 + 8 * (8 + 16 + 8) + DBF(8) + 10;
        uint16_t v = (uint16_t)(w(obj, 0x656) + w(obj, 0x652));
        for (uint16_t at = SPREAD_TRAIL; at < SPREAD_TRAIL + 65 * 2; at += 2) {
            uint16_t old = rd16(at);
            wr16(at, v);
            v = old;
        }
        a1 = SPREAD_TRAIL;
        for (a0 = (uint16_t)(obj + 0x660); a0 <= obj + 0x660 + 7 * 0x60; a0 += 0x60) {
            a1 += 0x10;
            wr16((uint16_t)(a0 + 0x56), rd16(a1));
        }
    } else {
        uint16_t angle = w(obj, 0x56);
        uint32_t pos = (uint32_t)w(obj, 0x10) << 16 | w(obj, 0x14);
        reg_d2 = pos;
        /* beq.w, lea, lea, move.w, move.w, swap, move.w, cmp.l, beq.s */
        c += 10 + 8 + 8 + 12 + 12 + 4 + 12 + 18;
        if (pos != rd32(LAST_POS)) {
            c += 8 + 16 + 8 + 97 * 48 + DBF(97);              /* move.l, move.w, 97 of 48 */
            wr32(LAST_POS, pos);
            uint16_t a1 = ANGLE_TRAIL, a2 = POS_TRAIL;
            for (int i = 0; i < 97; i++) {
                uint16_t old = rd16(a1);
                wr16(a1, angle);
                angle = old;
                a1 += 2;
                uint32_t oldp = rd32(a2);
                wr32(a2, pos);
                pos = oldp;
                a2 += 4;
            }
            reg_d2 = pos;
        } else c += 10;
        /* lea, lea, lea, move.w, 24 of lea, move.w, lea, move.l, move.w, swap, move.w, lea */
        c += 8 + 8 + 8 + 8 + 24 * 80 + DBF(24);
        uint16_t a1 = ANGLE_TRAIL, a2 = POS_TRAIL;
        for (uint16_t a0 = (uint16_t)(obj + SHIELDS); a0 <= obj + 24 * 0x60; a0 += 0x60) {
            a1 += 8;
            wr16((uint16_t)(a0 + 0x56), rd16(a1));
            a2 += 0x10;
            uint32_t p = rd32(a2);
            wr16((uint16_t)(a0 + 0x14), (uint16_t)p);
            wr16((uint16_t)(a0 + 0x10), (uint16_t)(p >> 16));
        }
    }
    cpu_charge_insn(c + 18);                                  /* bsr.w */
    ViperSpeedWobble();
    cpu_charge_insn(12 + 12 + 12 + 8);                        /* the state's jump */
    jump(STATES, w(obj, 4), obj);
#undef DBF
}

/* $04E060. State 0, once the job list ends, every other object cleared, the head at ($160,
 * $180) with its sprites and boxes, the 24 shields (the list at $4E1E0, the first 18 can be
 * hit, every other one of them with a box), the core (type $10, radius $60) and the aura
 * (type $3A8), every angle $80, the trails at $80. */
void ViperState00(uint16_t obj)
{
    if ((int8_t)rd8(v_jobKind) < 0) return;
    next_state(obj);
    ClearObjectsBut(0x34C, 0);
    wr16(SPREAD_STEP, 0);
    wr8(PLAYER_LAYER, 4);
    wr16(0x9418, 0x50);
    wr16(SPEED, 0x14);
    wr16(ANCHOR_X, obj);
    wr16(ANCHOR_Y, obj);
    setw(obj, 0x10, 0x160);
    setw(obj, 0x14, 0x180);
    setw(obj, 0xE, 0xA300);
    setw(obj, 2, 0x4C00);
    wr32((uint16_t)(obj + 8), 0x0ECF8E);
    setw(obj, 0xC, 0);
    wr8((uint16_t)(obj + 0x20), 0x10);
    wr8((uint16_t)(obj + 0x21), 0x50);
    wr32((uint16_t)(obj + 0x2C), 0xFE02FE02);
    wr32((uint16_t)(obj + 0x28), 0xF010F010);
    setw(obj, 0x24, 0x14);
    setw(obj, 0x26, 0x80);
    wr8(v_flashFlags, 6);
    wr8((uint16_t)(obj + 0x23), 0x80);
    uint32_t a1 = SHIELD_LIST;
    uint16_t a0 = (uint16_t)(obj + SHIELDS);
    for (int d7 = 0x17; d7 >= 0; d7--) {
        wr16((uint16_t)(a0 + 0xE), 0xA300);
        wr16((uint16_t)(a0 + 2), 0xCC00);
        wr16((uint16_t)(a0 + 0x26), 0x80);
        wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8((uint16_t)(obj + 0x20)) + 4));
        wr16((uint16_t)(a0 + 0x24), 0x14);
        wr16(a0, 0x370);
        wr16((uint16_t)(a0 + 0x50), rom16(a1));
        wr8((uint16_t)(a0 + 0x5E), rom8(a1 + 3));
        wr32((uint16_t)(a0 + 8), rom32(a1 + 4));
        wr16((uint16_t)(a0 + 0xC), 0);
        a1 += 8;
        if (d7 >= 6) {
            if (!(d7 & 1)) {
                wr8((uint16_t)(a0 + 0x21), 0xD0);
                wr8((uint16_t)(a0 + 0x23), 4);
                wr32((uint16_t)(a0 + 0x2C), 0xFE02FE02);
                wr32((uint16_t)(a0 + 0x28), 0xF808F808);
                wr16((uint16_t)(a0 + 0x24), 0x10);
            } else {
                wr32((uint16_t)(a0 + 0x2C), 0);
            }
        }
        a0 += 0x60;
    }
    wr16((uint16_t)(a0 + 2), 0x4C00);
    wr16(a0, 0x10);
    wr32((uint16_t)(a0 + 8), 0x0ECFFA);
    wr16((uint16_t)(a0 + 0xE), 0x8300);
    wr16((uint16_t)(a0 + 0x50), 0x60);
    a0 += 0x60;
    wr16(a0, 0x3A8);
    wr16((uint16_t)(a0 + 2), 0xC00);
    for (a0 = obj; a0 <= obj + 24 * 0x60; a0 += 0x60) wr16((uint16_t)(a0 + 0x56), 0x80);
    for (uint16_t at = ANGLE_TRAIL; at < ANGLE_TRAIL + 0x80; at += 4) wr32(at, 0x00800080);
    for (uint16_t at = SPREAD_TRAIL; at < SPREAD_TRAIL + 0x80; at += 4) wr32(at, 0x00800080);
}

/* $04E2A0. State 2, at ($180, $1A0) facing up, $80 frames (state 4 the same frame). */
void ViperState02(uint16_t obj)
{
    next_state(obj);
    setw(obj, 0x10, 0x180);
    setw(obj, 0x14, 0x1A0);
    setw(obj, 0x56, 0x80);
    setw(obj, 0x48, 0x80);
    ViperState04(obj);
}

/* $04E2BC. State 4, after +$48 frames, shown. */
void ViperState04(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    set8((uint16_t)(obj + 2), 7);
    next_state(obj);
}

/* $04E2CE. State 6, rising, at y $E0 the spin -8 and the boss's message. */
void ViperState06(uint16_t obj)
{
    ViperMove(obj);
    if ((int16_t)w(obj, 0x14) > 0xE0) return;
    next_state(obj);
    wr16(SPIN, 0xFFF8);
    MessageStart(3);
}

/* $04E2F0. State 8, spinning, once the stage timer runs, the flash ends, state $32. */
void ViperState08(uint16_t obj)
{
    ViperSpinMove(obj);
    if (rd16(v_stageTimer)) return;
    wr8(v_flashFlags, 0);
    setw(obj, 4, 0x32);
}

/* $04E30A. State $12 (never run), the speed $14, y $180 facing up, the dive counted, on its odd
 * dives from x $180 spinning -4 toward angle $100, on the even from $C0 spinning 4 toward 0. */
void ViperState12(uint16_t obj)
{
    wr16(SPEED, 0x14);
    next_state(obj);
    setw(obj, 0x14, 0x180);
    setw(obj, 0x56, 0x80);
    wr8(TURNS, (uint8_t)(rd8(TURNS) + 1));
    if (bit8(TURNS, 0)) {
        setw(obj, 0x10, 0x180);
        wr16(SPIN, 0xFFFC);
        setw(obj, 0x4A, 0x100);
        return;
    }
    setw(obj, 0x10, 0xC0);
    wr16(SPIN, 4);
    setw(obj, 0x4A, 0);
}

/* $04E354. State $14, rising at $14, to y $140. */
void ViperState14(uint16_t obj)
{
    wr16(SPEED, 0x14);
    ViperMove(obj);
    if ((int16_t)w(obj, 0x14) > 0x140) return;
    next_state(obj);
}

/* $04E36C. State $16, spinning, until the angle (in $1FC) is +$4A. */
void ViperState16(uint16_t obj)
{
    wr16(SPEED, 0x14);
    ViperSpinMove(obj);
    if ((w(obj, 0x56) & 0x1FC) != w(obj, 0x4A)) return;
    next_state(obj);
}

/* $04E38A. State $18, spinning, until the 13th shield's angle is $80, the shields spread, the
 * head anchored to the 13th. */
void ViperState18(uint16_t obj)
{
    wr16(SPEED, 0x14);
    ViperSpinMove(obj);
    uint16_t angle = w(obj, 0x4D6) & 0x1FC;
    if (angle != 0x80) return;
    next_state(obj);
    setw(obj, 0x4D6, angle);
    ViperSpreadStart(obj);
    wr16(ANCHOR_X, (uint16_t)(obj + 0x480));
    wr16(ANCHOR_Y, (uint16_t)(obj + 0x480));
}

/* $04E3C2. State $1A, the spread's step $18 (negative on the even dives), the shields' turns. */
void ViperState1A(uint16_t obj)
{
    wr16(SPEED, 0x14);
    next_state(obj);
    wr16(SPREAD_STEP, 0x18);
    if (!bit8(TURNS, 0)) wr16(SPREAD_STEP, (uint16_t)-rd16(SPREAD_STEP));
    ViperSpread(obj);
}

/* $04E3E4. State $1C, until the head's turn reaches its aim. */
void ViperState1C(uint16_t obj)
{
    wr16(SPEED, 0x14);
    if ((uint16_t)((w(obj, 0x54) - w(obj, 0x52)) & 0x1FF)) return;
    next_state(obj);
}

/* $04E3FE. State $1E, the head its own anchor in x, the bob's step $10, the spread $28, three
 * turns (state $20 the same frame). */
void ViperState1E(uint16_t obj)
{
    wr16(SPEED, 0x14);
    wr16(ANCHOR_X, obj);
    next_state(obj);
    wr16(BOB_STEP, 0x10);
    wr16(SPREAD_STEP, 0x28);
    setw(obj, 0x4A, 3);
    ViperState20(obj);
}

/* $04E41E. State $20, the spread's step from the words at $4E44A by the turn (negative on the
 * even dives), the shields' turns. */
void ViperState20(uint16_t obj)
{
    wr16(SPEED, 0x14);
    wr16(SPREAD_STEP, rom16(0x04E44A + (uint16_t)((3 - w(obj, 0x4A)) * 2)));
    if (!bit8(TURNS, 0)) wr16(SPREAD_STEP, (uint16_t)-rd16(SPREAD_STEP));
    ViperSpread(obj);
    next_state(obj);
}

/* $04E454. State $22, once the head's turn reaches its aim, another turn (state $20), +$4A
 * times. */
void ViperState22(uint16_t obj)
{
    wr16(SPEED, 0x14);
    if ((uint16_t)((w(obj, 0x54) - w(obj, 0x52)) & 0x1FF)) return;
    addw((uint16_t)(obj + 0x4A), -1);
    if (!w(obj, 0x4A)) {
        next_state(obj);
        return;
    }
    addw((uint16_t)(obj + 4), -2);
}

/* $04E47A. State $24, the spread's step $20 (negative on the even dives), the shields' turns. */
void ViperState24(uint16_t obj)
{
    wr16(SPEED, 0x14);
    wr16(SPREAD_STEP, 0x20);
    if (!bit8(TURNS, 0)) wr16(SPREAD_STEP, (uint16_t)-rd16(SPREAD_STEP));
    ViperSpread(obj);
    next_state(obj);
}

/* $04E49C. State $26, until the head's turn reaches its aim. */
void ViperState26(uint16_t obj)
{
    wr16(SPEED, 0x14);
    if ((uint16_t)((w(obj, 0x54) - w(obj, 0x52)) & 0x1FF)) return;
    next_state(obj);
}

/* $04E4B6. State $28, $40 frames of blinking. */
void ViperState28(uint16_t obj)
{
    wr16(SPEED, 0x14);
    setw(obj, 0x48, 0x40);
    ViperBlink(obj);
    next_state(obj);
}

/* $04E4CC. State $2A, blinking +$48 frames, then $10 bursts. */
void ViperState2A(uint16_t obj)
{
    wr16(SPEED, 0x14);
    ViperBlink(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x4A, 0x10);
    next_state(obj);
}

/* $04E4E8. The core placed at its radius from the head, a quarter turn past the way the head
 * faces (to the nearest eighth), its +2's top bit flipped each time. */
void ViperCorePlace(uint16_t obj)
{
    uint16_t angle = (uint16_t)((w(obj, 0x56) + w(obj, 0x52) + 0x120) & 0x1C0);
    uint16_t a0 = (uint16_t)(obj + CORE);
    wr16((uint16_t)(a0 + 2), rd16((uint16_t)(a0 + 2)) ^ 0x8000);
    int16_t r = (int16_t)rd16((uint16_t)(a0 + 0x50));
    wr32((uint16_t)(a0 + 0x10), (uint32_t)((int32_t)sine((int16_t)angle) * r) + rd32((uint16_t)(obj + 0x10)));
    wr32((uint16_t)(a0 + 0x14), (uint32_t)((int32_t)sine((int16_t)(angle - 0x80)) * r) + rd32((uint16_t)(obj + 0x14)));
}

/* $04E52A. The core shown. */
void ViperCoreShow(uint16_t obj)
{
    setw(obj, CORE + 2, w(obj, CORE + 2) & 0x7FFF);
}

/* $04E532. State $2C (never run), the core placed, blinking, every 3 frames a burst from the
 * core the way it points, turned by twice the bob, at speed $20, the head turned on by 4, after
 * +$4A bursts the core shown and the pieces in front. */
void ViperState2C(uint16_t obj)
{
    wr16(SPEED, 0x14);
    ViperCorePlace(obj);
    ViperBlink(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (!((int16_t)w(obj, 0x48) < 0)) return;
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    ViperSpawnBurst(a0);
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr16((uint16_t)(a0 + 0x10), w(obj, CORE + 0x10));
    wr16((uint16_t)(a0 + 0x14), w(obj, CORE + 0x14));
    uint16_t angle = (uint16_t)((w(obj, 0x56) + w(obj, 0x52) + 0x120) & 0x1C0);
    angle = (uint16_t)((angle + rd16(BOB) + rd16(BOB)) & 0x1FE);
    wr32((uint16_t)(a0 + 0x18), (uint32_t)((int32_t)sine((int16_t)angle) << 5));
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)((int32_t)sine((int16_t)(angle - 0x80)) << 5));
    setw(obj, 0x48, 2);
    addw((uint16_t)(obj + 0x56), 4);
    addw((uint16_t)(obj + 0x4A), -1);
    if (w(obj, 0x4A)) return;
    ViperCoreShow(obj);
    ViperFront(obj);
    next_state(obj);
}

/* $04E5C0. The head, shields and core in front (bit $2000 of +$E) two frames in four, else
 * behind, a shield's piece (+$5C) with it. */
void ViperBlink(uint16_t obj)
{
    uint16_t bits = bit8(v_gameFrames + 1, 1) ? 0 : 0x2000;
    uint32_t c = 4 + 16 + (bits ? 8 + 8 : 10) + 8 + 4 + 4 + 16;   /* the last dbf's 4 and rts */
    for (uint16_t a0 = obj; a0 <= obj + 24 * 0x60; a0 += 0x60) {
        c += 20 + 16 + 12 + 8 + 10 + (rd16(a0) != 0x370 ? 10 : !rd16((uint16_t)(a0 + 0x5C)) ? 8 + 12 + 10 : 8 + 12 + 8 + 12 + 20 + 16);
        if (a0 == obj + 24 * 0x60) cpu_charge_insn(c);
        wr16((uint16_t)(a0 + 0xE), (rd16((uint16_t)(a0 + 0xE)) & 0xDFFF) | bits);
        if (rd16(a0) != 0x370 || !rd16((uint16_t)(a0 + 0x5C))) continue;
        uint16_t a1 = rd16((uint16_t)(a0 + 0x5C));
        wr16((uint16_t)(a1 + 0xE), (rd16((uint16_t)(a1 + 0xE)) & 0xDFFF) | bits);
    }
}

/* $04E602. The same, all in front. */
void ViperFront(uint16_t obj)
{
    uint32_t c = 8 + 4 + 4 + 16;   /* the last dbf's 4 and rts */
    for (uint16_t a0 = obj; a0 <= obj + 24 * 0x60; a0 += 0x60) {
        c += 20 + 20 + 12 + 8 + 10 + (rd16(a0) != 0x370 ? 10 : !rd16((uint16_t)(a0 + 0x5C)) ? 8 + 12 + 10 : 8 + 12 + 8 + 12 + 20 + 20);
        if (a0 == obj + 24 * 0x60) cpu_charge_insn(c);
        wr16((uint16_t)(a0 + 0xE), (rd16((uint16_t)(a0 + 0xE)) & 0xDFFF) | 0x2000);
        if (rd16(a0) != 0x370 || !rd16((uint16_t)(a0 + 0x5C))) continue;
        uint16_t a1 = rd16((uint16_t)(a0 + 0x5C));
        wr16((uint16_t)(a1 + 0xE), (rd16((uint16_t)(a1 + 0xE)) & 0xDFFF) | 0x2000);
    }
}

/* $04E63A. State $2E (never run), the trails reset behind the head. */
void ViperState2E(uint16_t obj)
{
    ViperTrailReset(obj);
    next_state(obj);
}

/* $04E644. State $30 (never run), the next state. */
void ViperState30(uint16_t obj)
{
    next_state(obj);
}

/* $04E64A. State $32, two aims (states $34 and $36 the same frame). */
void ViperState32(uint16_t obj)
{
    setw(obj, 0x4C, 2);
    setw(obj, 0x4E, 0);
    next_state(obj);
    ViperState34(obj);
}

/* $04E658. State $34, eight aims, the first at once. */
void ViperState34(uint16_t obj)
{
    setw(obj, 0x48, 1);
    setw(obj, 0x4A, 8);
    next_state(obj);
    ViperState36(obj);
}

/* $04E668. State $36, spinning, every +$48 ($10) frames the spin set toward the player, +$4A
 * times, then again from state $34, +$4C times, then every other time, with the head within
 * ($88-$1B8, $A8-$158), the near attack (state $4E), else the next. */
void ViperState36(uint16_t obj)
{
    ViperSpinMove(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    addw((uint16_t)(obj + 0x4A), -1);
    if (w(obj, 0x4A)) {
        setw(obj, 0x48, 0x10);
        ViperAimSpin(rd16(v_playerX), rd16(v_playerY), obj);
        return;
    }
    addw((uint16_t)(obj + 0x4C), -1);
    if (w(obj, 0x4C)) {
        setw(obj, 4, 0x34);
        return;
    }
    wr16(NEAR_TOGGLE, (uint16_t)((rd16(NEAR_TOGGLE) + 1) & 1));
    if (rd16(NEAR_TOGGLE) && w(obj, 0x10) >= 0x88 && w(obj, 0x10) <= 0x1B8 && w(obj, 0x14) >= 0xA8 && w(obj, 0x14) <= 0x158) {
        setw(obj, 4, 0x4E);
        return;
    }
    next_state(obj);
}

/* $04E6D4. State $38, spinning, the spin set toward ($120, $80) or ($120, $180) at random, the
 * angle to reach in +$4A. */
void ViperState38(uint16_t obj)
{
    ViperSpinMove(obj);
    next_state(obj);
    if (!bit8(v_random, 0)) {
        setw(obj, 0x4A, 0x80);
        ViperAimSpin(0x120, 0x80, obj);
        return;
    }
    setw(obj, 0x4A, 0x180);
    ViperAimSpin(0x120, 0x180, obj);
}

/* $04E708. State $3A, spinning, until the angle (in $1FC) is +$4A. */
void ViperState3A(uint16_t obj)
{
    ViperSpinMove(obj);
    if ((w(obj, 0x56) & 0x1FC) != w(obj, 0x4A)) return;
    next_state(obj);
}

/* $04E720. State $3C, flying straight, facing down ($180) to y $180 then state $32, else up to
 * y $60 then state $3E. */
void ViperState3C(uint16_t obj)
{
    ViperMove(obj);
    if (w(obj, 0x4A) == 0x180) {
        if ((int16_t)w(obj, 0x14) < 0x180) return;
        setw(obj, 4, 0x32);
        return;
    }
    if ((int16_t)w(obj, 0x14) > 0x60) return;
    setw(obj, 4, 0x3E);
}

/* $04E74C. State $3E, at y $60 facing down, the dive counted, from x $1A0 spinning 2, or on
 * every other pair from $A0 spinning -2. */
void ViperState3E(uint16_t obj)
{
    next_state(obj);
    setw(obj, 0x14, 0x60);
    setw(obj, 0x56, 0x180);
    wr8(TURNS, (uint8_t)(rd8(TURNS) + 1));
    if (bit8(TURNS, 1)) {
        setw(obj, 0x10, 0xA0);
        setw(obj, 0x4A, 0xFFFE);
        return;
    }
    setw(obj, 0x10, 0x1A0);
    setw(obj, 0x4A, 2);
}

/* $04E784. State $40, diving to y $D0, then the spin +$4A, two turns. */
void ViperState40(uint16_t obj)
{
    ViperMove(obj);
    if ((int16_t)w(obj, 0x14) < 0xD0) return;
    wr16(SPIN, w(obj, 0x4A));
    setw(obj, 0x48, 2);
    next_state(obj);
}

/* $04E7A2. State $42, spinning, at each half turn (the angle's low byte 0) the spin doubled,
 * +$48 times, then $40 frames. */
void ViperState42(uint16_t obj)
{
    ViperSpinMove(obj);
    if (w(obj, 0x56) & 0xFE) return;
    addw(SPIN, (int16_t)rd16(SPIN));
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04E7CA. State $44, spinning +$48 frames, then blinking $10 frames. */
void ViperState44(uint16_t obj)
{
    ViperSpinMove(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    ViperBlink(obj);
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04E7E4. State $46, spinning and blinking +$48 frames, then $80 frames. */
void ViperState46(uint16_t obj)
{
    ViperSpinMove(obj);
    ViperBlink(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0x80);
    next_state(obj);
}

/* $04E7FE. State $48, spinning and blinking, the core's bursts, +$48 frames, then the core
 * shown and all in front. */
void ViperState48(uint16_t obj)
{
    ViperSpinMove(obj);
    ViperBlink(obj);
    ViperCoreBurst(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    ViperCoreDone(obj);
    next_state(obj);
}

/* $04E81A. State $4A, spinning, until the angle (in $1FC) is $180 (down). */
void ViperState4A(uint16_t obj)
{
    ViperSpinMove(obj);
    if ((w(obj, 0x56) & 0x1FC) != 0x180) return;
    next_state(obj);
}

/* $04E832. State $4C, diving to y $180, then state $32. */
void ViperState4C(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperMove(obj);
    if ((int16_t)w(obj, 0x14) < 0x180) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 16 + 16);
    setw(obj, 4, 0x32);
}

/* $04E846. State $4E (the near attack), $80 frames, the spin doubled (state $50 the same
 * frame). */
void ViperState4E(uint16_t obj)
{
    next_state(obj);
    setw(obj, 0x48, 0x80);
    addw(SPIN, (int16_t)rd16(SPIN));
    ViperState50(obj);
}

/* $04E858. State $50, spinning +$48 frames, then $10 frames. */
void ViperState50(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperSpinMove(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 16 + 16 + 16);
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04E86E. State $52, blinking and spinning +$48 frames. */
void ViperState52(uint16_t obj)
{
    ViperBlink(obj);
    ViperSpinMove(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
}

/* $04E882. State $54, blinking, each shield given a piece from a free slot (type $10, its
 * delay 2, 4, 6, ...) and its state 2, while slots last, +$48 the delay after the last. */
void ViperState54(uint16_t obj)
{
    ViperBlink(obj);
    uint16_t d6 = 2, a1 = (uint16_t)(obj + SHIELDS);
    for (int i = 0; i < 24; i++) {
        uint16_t a0, type;
        if (!FreeSlot28(&a0, &type)) break;
        wr16(a0, 0x10);
        wr16((uint16_t)(a1 + 0x5C), a0);
        wr16((uint16_t)(a1 + 0x48), d6);
        addw((uint16_t)(a1 + 4), 2);
        d6 += 2;
        a1 += 0x60;
    }
    setw(obj, 0x48, d6);
    next_state(obj);
}

/* $04E8BE. State $56, blinking +$48 frames, then all in front. */
void ViperState56(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperBlink(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 18);
    ViperFront(obj);
    cpu_charge_insn(16 + 16);
    next_state(obj);
}

/* $04E8D2. State $58, spinning, the places shuffled, then twelve pieces (type $378, the first
 * shield's look) from free slots at the places of the list at $4E944 the shuffle names (12 bytes
 * each, x, y, a turn, a speed), their times $20, $40, ..., +$48 the time after the last. */
void ViperState58(uint16_t obj)
{
    ViperSpinMove(obj);
    ViperShuffle();
    uint16_t a1 = ORDER, d6 = 0x20;
    for (int i = 0; i < 12; i++) {
        uint16_t a0, type;
        if (!FreeSlot28(&a0, &type)) break;
        wr16(a0, 0x378);
        wr16((uint16_t)(a0 + 2), 0x4C80);
        wr16((uint16_t)(a0 + 0xE), w(obj, SHIELDS + 0xE));
        wr32((uint16_t)(a0 + 8), rd32((uint16_t)(obj + SHIELDS + 8)));
        uint16_t place = rd16(a1);
        a1 += 2;
        uint32_t at = PIECE_LIST + (uint16_t)(place * 12);
        wr16((uint16_t)(a0 + 0x10), rom16(at));
        wr16((uint16_t)(a0 + 0x14), rom16(at + 2));
        wr16((uint16_t)(a0 + 0x4C), rom16(at + 4));
        wr16((uint16_t)(a0 + 0x50), rom16(at + 8));
        wr16((uint16_t)(a0 + 0x4A), d6);
        d6 += 0x20;
    }
    setw(obj, 0x48, d6);
    next_state(obj);
}

/* $04EAC4. The pieces' places, 0-9 each or $A on at random, $14-$19 each or 6 on, then eight
 * swaps of a place with one at random. */
void ViperShuffle(void)
{
    uint16_t a0 = ORDER;
    for (uint16_t d6 = 0; d6 < 10; d6++) {
        Random();
        uint16_t v = d6;
        if (bit8(v_random, 0)) v += 0xA;
        wr16(a0, v);
        a0 += 2;
    }
    for (uint16_t d6 = 0x14; d6 < 0x1A; d6++) {
        Random();
        uint16_t v = d6;
        if (bit8(v_random, 0)) v += 6;
        wr16(a0, v);
        a0 += 2;
    }
    for (uint16_t d6 = 0; d6 < 16; d6 += 2) {
        Random();
        uint16_t d1 = (uint16_t)((rd16(v_random) & 0xF) * 2);
        uint16_t t = rd16((uint16_t)(ORDER + d6));
        d2_w(t);
        wr16((uint16_t)(ORDER + d6), rd16((uint16_t)(ORDER + d1)));
        wr16((uint16_t)(ORDER + d1), t);
    }
}

/* $04EB3E. State $5A, spinning +$48 frames. */
void ViperState5A(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperSpinMove(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 16 + 16);
    next_state(obj);
}

/* $04EB4E. State $5C, spinning, the next state. */
void ViperState5C(uint16_t obj)
{
    ViperSpinMove(obj);
    next_state(obj);
}

/* $04EB58. State $5E, every 8 frames the spin set toward ($120, $F0), spinning, facing up (in
 * $1FC) the spin doubled. */
void ViperState5E(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperAimCentre(obj);
    cpu_charge_insn(18);
    ViperSpinMove(obj);
    if ((w(obj, 0x56) & 0x1FC) != 0x80) {
        cpu_charge_insn(12 + 8 + 8 + 10 + 16);
        return;
    }
    cpu_charge_insn(12 + 8 + 8 + 8 + 12 + 16 + 16 + 16);
    addw(SPIN, (int16_t)rd16(SPIN));
    next_state(obj);
}

/* $04EB7C. State $60, spinning, the next state, and state $62's the same frame. */
void ViperState60(uint16_t obj)
{
    ViperSpinMove(obj);
    next_state(obj);
    ViperState62(obj);
}

/* $04EB84. State $62, spinning, the next state. */
void ViperState62(uint16_t obj)
{
    ViperSpinMove(obj);
    next_state(obj);
}

/* $04EB8E. State $64, spinning, the next state. */
void ViperState64(uint16_t obj)
{
    ViperSpinMove(obj);
    next_state(obj);
}

/* $04EB98. State $66, spinning and blinking, $40 frames. */
void ViperState66(uint16_t obj)
{
    ViperSpinMove(obj);
    ViperBlink(obj);
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04EBAC. State $68, spinning and blinking +$48 frames, then the pieces from the first
 * shield, $18 of them, 8 frames apart. */
void ViperState68(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperSpinMove(obj);
    cpu_charge_insn(18);
    ViperBlink(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 8 + 12 + 16 + 16 + 16 + 16);
    setw(obj, 0x4A, (uint16_t)(obj + SHIELDS));
    setw(obj, 0x4C, 0x18);
    setw(obj, 0x48, 8);
    next_state(obj);
}

/* $04EBD4. State $6A, spinning and blinking, after +$48 frames the shield +$4A given a piece
 * from a free slot and its state 2, the next shield in 8 frames, +$4C times, then $10 frames. */
void ViperState6A(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperSpinMove(obj);
    cpu_charge_insn(18);
    ViperBlink(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (!((int16_t)w(obj, 0x48) < 0)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    uint16_t a0, type;
    cpu_charge_insn(16 + 8 + 20);
    if (!FreeSlot28(&a0, &type)) {
        cpu_charge_insn(10 + 16);
        return;
    }
    wr16(a0, 0x10);
    uint16_t a1 = w(obj, 0x4A);
    wr16((uint16_t)(a1 + 0x5C), a0);
    addw((uint16_t)(a1 + 4), 2);
    addw((uint16_t)(obj + 0x4C), -1);
    cpu_charge_insn(8 + 12 + 12 + 12 + 16 + 16);
    if (!w(obj, 0x4C)) {
        cpu_charge_insn(10 + 16 + 16 + 16);
        setw(obj, 0x48, 0x10);
        next_state(obj);
        return;
    }
    cpu_charge_insn(8 + 8 + 12 + 16 + 16);
    setw(obj, 0x4A, (uint16_t)(a1 + 0x60));
    setw(obj, 0x48, 8);
}

/* $04EC1C. State $6C, spinning and blinking +$48 frames, then all in front, the spin doubled,
 * $40 frames. */
void ViperState6C(uint16_t obj)
{
    ViperSpinMove(obj);
    ViperBlink(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    ViperFront(obj);
    addw(SPIN, (int16_t)rd16(SPIN));
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $04EC42. State $6E, spinning +$48 frames, then the spin halved, state $32. */
void ViperState6E(uint16_t obj)
{
    cpu_charge_insn(18);
    ViperSpinMove(obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    cpu_charge_insn(16 + 8 + 12 + 8 + 12 + 16 + 16);
    wr16(SPIN, (uint16_t)((int16_t)rd16(SPIN) >> 1));
    setw(obj, 4, 0x32);
}

/* $04EC5E. State $70 (the death), with a free slot, all in front, then a blade (type $37C, the
 * head's look and angle, the head's pictures) written where ViperFront's loop left a0, over the
 * core, not in the free slot, the head harmless and hidden, each shield shown (or
 * its piece, the shield's slot freed) becomes a blade with the shield's pictures (none for a
 * shield with +$5E), its delay 2, 4, ..., +$48 the delay after the last. */
void ViperState70(uint16_t obj)
{
    uint16_t a0, type;
    if (FreeSlot28(&a0, &type)) {
        ViperFront(obj);
        a0 = (uint16_t)(obj + 25 * 0x60);   /* the a0 ViperFront's loop leaves, the core's slot, not the free one */
        wr16(a0, 0x37C);
        wr16((uint16_t)(a0 + 4), 0);
        wr32((uint16_t)(a0 + 0x4C), HEAD_TABLE);
        wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
        wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
        wr32((uint16_t)(a0 + 8), rd32((uint16_t)(obj + 8)));
        wr16((uint16_t)(a0 + 0xE), w(obj, 0xE));
        wr16((uint16_t)(a0 + 2), w(obj, 2));
        wr16((uint16_t)(a0 + 0x56), w(obj, 0x56));
    }
    wr8((uint16_t)(obj + 0x21), 0);
    clr8((uint16_t)(obj + 2), 7);
    uint16_t d6 = 2, a1 = (uint16_t)(obj + SHIELDS);
    for (int i = 0; i < 24; i++) {
        a0 = a1;
        if (rd16((uint16_t)(a1 + 0x5C))) {
            a0 = rd16((uint16_t)(a1 + 0x5C));
            wr16((uint16_t)(a1 + 2), 0x1000);
        }
        if (bit8((uint16_t)(a0 + 2), 7)) {
            wr16(a0, 0x37C);
            wr16((uint16_t)(a0 + 4), 0);
            wr16((uint16_t)(a0 + 0x48), d6);
            d6 += 2;
            if (!rd8((uint16_t)(a1 + 0x5E))) wr32((uint16_t)(a0 + 0x4C), SPIN_TABLE);
            else wr32((uint16_t)(a0 + 0x4C), 0);
        }
        a1 += 0x60;
    }
    setw(obj, 0x48, d6);
    next_state(obj);
}

/* $04ED02. State $72, +$48 frames, then $80 more. */
void ViperState72(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    addw((uint16_t)(obj + 0x48), 0x80);
    next_state(obj);
}

/* $04ED14. State $74, palette line 1 flashing, +$48 frames. */
void ViperState74(uint16_t obj)
{
    FlashLine1();
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0);
    next_state(obj);
}

/* $04ED2A. State $76, the palette tinted by +$48 (in $E), one more every 4 frames to $E, then
 * the aura's slot freed, 4 frames. */
void ViperState76(uint16_t obj)
{
    TintColours(w(obj, 0x48) & 0xE, 0x3F, 0xE000, v_palette);
    if (bit8(v_gameFrames + 1, 0) || bit8(v_gameFrames + 1, 1)) return;
    addw((uint16_t)(obj + 0x48), 1);
    if (w(obj, 0x48) != 0xE) return;
    setw(obj, AURA + 2, 0x1000);
    setw(obj, 0x48, 4);
    next_state(obj);
}

/* $04ED72. State $78, the palette tinted by $E, +$48 frames, then the head's slot freed. */
void ViperState78(uint16_t obj)
{
    TintColours(0xE, 0x3F, 0xE000, v_palette);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 2, 0x1000);
}

/* $04F26E. The speed $10 more than the word at $4F28C by SPEED_STEP (in $1F). */
void ViperSpeedWobble(void)
{
    wr16(SPEED, (uint16_t)(rom16(0x04F28C + 2 * rd16(SPEED_STEP)) + 0x10));
    wr16(SPEED_STEP, (uint16_t)((rd16(SPEED_STEP) + 1) & 0x1F));
}

/* $04F2CC. (never run) The spread ended, each of the 25 objects takes its turn into its angle
 * (the turn and its aim cleared), and the trails are rebuilt with 4 entries an object, the
 * positions stepped an eighth of the way to the next object's. */
void ViperTrailReset(uint16_t obj)
{
    clr8(SPREAD, 0);
    uint16_t a1 = ANGLE_TRAIL, a2 = POS_TRAIL;
    for (uint16_t a0 = obj; a0 <= obj + 24 * 0x60; a0 += 0x60) {
        uint16_t angle = (uint16_t)(rd16((uint16_t)(a0 + 0x56)) + rd16((uint16_t)(a0 + 0x52)));
        wr16((uint16_t)(a0 + 0x56), angle);
        wr16((uint16_t)(a0 + 0x52), 0);
        wr16((uint16_t)(a0 + 0x54), 0);
        int16_t dx = (int16_t)((int16_t)(rd16((uint16_t)(a0 + 0x70)) - rd16((uint16_t)(a0 + 0x10))) >> 3);
        int16_t dy = (int16_t)((int16_t)(rd16((uint16_t)(a0 + 0x74)) - rd16((uint16_t)(a0 + 0x14))) >> 3);
        d2_w((uint16_t)dy);
        uint16_t x = rd16((uint16_t)(a0 + 0x10)), y = rd16((uint16_t)(a0 + 0x14));
        for (int i = 0; i < 4; i++) {
            wr16(a1, angle);
            a1 += 2;
            wr16(a2, x);
            wr16((uint16_t)(a2 + 2), y);
            a2 += 4;
            x += (uint16_t)dx;
            y += (uint16_t)dy;
        }
    }
}

/* $04F32C. (never run) The spread started, the head and the first 16 shields take the 13th's
 * angle, their turns (and aims) what they were past it, SPREAD_TRAIL from the last 8 shields'
 * angles, 8 entries each, and the 65th the last. */
void ViperSpreadStart(uint16_t obj)
{
    set8(SPREAD, 0);
    uint16_t angle = w(obj, 0x4D6);
    for (uint16_t a0 = obj; a0 <= obj + 16 * 0x60; a0 += 0x60) {
        uint16_t turn = (uint16_t)(rd16((uint16_t)(a0 + 0x56)) - angle);
        wr16((uint16_t)(a0 + 0x52), turn);
        wr16((uint16_t)(a0 + 0x54), turn);
        wr16((uint16_t)(a0 + 0x56), angle);
    }
    uint16_t a1 = SPREAD_TRAIL, v = 0;
    for (uint16_t a0 = (uint16_t)(obj + 0x660); a0 <= obj + 0x660 + 7 * 0x60; a0 += 0x60) {
        v = rd16((uint16_t)(a0 + 0x56));
        for (int i = 0; i < 8; i++) {
            wr16(a1, v);
            a1 += 2;
        }
    }
    wr16(a1, v);
}

/* $04F37C. The head's angle turned by the spin, then the move. */
void ViperSpinMove(uint16_t obj)
{
    addw((uint16_t)(obj + 0x56), (int16_t)rd16(SPIN));
    ViperMove(obj);
}

/* $04F38A. The spin set toward (x, y), 4 when the point is less than half a turn on from the
 * way the head faces, else -4. */
void ViperAimSpin(uint16_t x, uint16_t y, uint16_t obj)
{
    uint32_t d1 = (uint16_t)(y - w(obj, 0x14)), a0 = 0;
    cpu_charge_insn(12 + 12 + 20);
    uint16_t angle = AngleIndex((uint16_t)(x - w(obj, 0x10)), &d1, &a0);
    angle = (uint16_t)((angle + 0x100 - w(obj, 0x56)) & 0x1FF);
    d2_w(angle);
    cpu_charge_insn(8 + 12 + 8 + 8 + (angle >= 0x100 ? 8 + 16 + 10 : 10 + 16) + 16);
    if (angle >= 0x100) wr16(SPIN, 0xFFFC);
    else wr16(SPIN, 4);
}

/* $04F3D2. (never run) Every 8 frames the spin set toward ($120, $F0). */
void ViperAimCentre(uint16_t obj)
{
    if (rd16(v_gameFrames) & 7) {
        cpu_charge_insn(12 + 8 + 10 + 16);
        return;
    }
    cpu_charge_insn(12 + 8 + 8 + 8 + 8 + 18);
    ViperAimSpin(0x120, 0xF0, obj);
    cpu_charge_insn(16);
}

/* $04F47A. (never run) The aims of the shields around the 13th, a step more each way for three
 * on each side, then one more each way less, then the eight before them one less each. */
void ViperSpread(uint16_t obj)
{
    int16_t step = (int16_t)rd16(SPREAD_STEP);
    uint16_t a0 = (uint16_t)(obj + 0x480), a1 = a0, d0 = 0, d1 = 0;
    for (int i = 0; i < 3; i++) {
        a0 -= 0x60;
        a1 += 0x60;
        d0 += (uint16_t)step;
        d1 -= (uint16_t)step;
        wr16((uint16_t)(a0 + 0x54), d0);
        wr16((uint16_t)(a1 + 0x54), d1);
    }
    a0 -= 0x60;
    a1 += 0x60;
    d0 -= (uint16_t)step;
    d1 -= (uint16_t)step;
    wr16((uint16_t)(a0 + 0x54), d0);
    wr16((uint16_t)(a1 + 0x54), d1);
    for (int i = 0; i < 8; i++) {
        a0 -= 0x60;
        d0 -= (uint16_t)step;
        wr16((uint16_t)(a0 + 0x54), d0);
    }
}

/* $04F4CC. The head moved at the speed the way opposite its angle. */
void ViperMove(uint16_t obj)
{
    uint16_t angle = (uint16_t)((w(obj, 0x56) + 0x100) & 0x1FE);
    int16_t speed = (int16_t)rd16(SPEED);
    d2_w((uint16_t)speed);
    addl((uint16_t)(obj + 0x10), (uint32_t)((int32_t)sine((int16_t)angle) * speed));
    addl((uint16_t)(obj + 0x14), (uint32_t)((int32_t)sine((int16_t)(angle - 0x80)) * speed));
}

/* $04F4F8. The head's picture by its angle turned (the table at $4F558), the first 18 shields'
 * (the table at $4F598). */
void ViperPictures(uint16_t obj)
{
    ViperPicture((uint16_t)(w(obj, 0x56) + w(obj, 0x52)), obj, HEAD_TABLE);
    for (uint16_t a0 = (uint16_t)(obj + SHIELDS); a0 <= obj + 18 * 0x60; a0 += 0x60)
        ViperPicture((uint16_t)(rd16((uint16_t)(a0 + 0x56)) + rd16((uint16_t)(a0 + 0x52))), a0, SPIN_TABLE);
}

/* $04F5F0. The core placed, the blinking, every other frame a burst from the core the way
 * opposite the head's angle turned, at speed $20. */
void ViperCoreBurst(uint16_t obj)
{
    ViperCorePlace(obj);
    ViperBlink(obj);
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    ViperSpawnBurst(a0);
    wr8((uint16_t)(a0 + 0x20), rd8((uint16_t)(obj + 0x20)));
    wr16((uint16_t)(a0 + 0x10), w(obj, CORE + 0x10));
    wr16((uint16_t)(a0 + 0x14), w(obj, CORE + 0x14));
    uint16_t angle = (uint16_t)((w(obj, 0x56) + w(obj, 0x52) + 0x100) & 0x1FE);
    wr32((uint16_t)(a0 + 0x18), (uint32_t)((int32_t)sine((int16_t)angle) << 5));
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)((int32_t)sine((int16_t)(angle - 0x80)) << 5));
}

/* $04F64E. The core shown, all in front. */
void ViperCoreDone(uint16_t obj)
{
    ViperCoreShow(obj);
    ViperFront(obj);
}

/* ---- the aura, type $3A8 ---- */

/* (loc_4F84E, the rings' end) The rows from `row` to row + width of the 96 (counted from the
 * bottom of the tiles, the first long above them) filled with $08080808 and $80808080 in turn. */
static void ring_rows(uint16_t row, uint16_t width)
{
    uint16_t a1 = RING_TILES_END, end = (uint16_t)(row + width);
    d2_w(end);
    uint32_t d3 = 0x08080808;
    for (int d7 = 0x5F; d7 >= 0; d7--) {
        if ((uint16_t)d7 >= row && (uint16_t)d7 <= end) {
            wr32(a1, d3);
            d3 = 0x88888888 - d3;
        }
        a1 -= 4;
    }
}

/* $04F70C. The aura's routine, every other frame, the tiles cleared, the first ring, its
 * colour (by the ring's row while the head cannot be hit, else at random), the state's
 * routine (the table at $4F756), the tiles' DMA to VRAM $3A80. */
void ViperAura(uint16_t obj)
{
    if (bit8(v_gameFrames + 1, 0)) return;
    ViperAuraClear();
    ViperRing1();
    uint16_t colour;
    if (bit8(BOSS + 0x21, 6)) colour = (uint16_t)(((rd16(RING1_ROW) * 2) & 0xEE0) + 0x660);
    else colour = rd16(v_random) & 0xEEE;
    wr16(AURA_COLOUR, colour);
    ViperAuraState(obj);
    ViperAuraDma();
}

/* $04F74A. The state's routine. */
void ViperAuraState(uint16_t obj)
{
    jump(AURA_STATES, w(obj, 4), obj);
}

/* $04F75E. State 0, $A frames (state 2 the same frame). */
void ViperAuraState0(uint16_t obj)
{
    setw(obj, 0x48, 0xA);
    next_state(obj);
    ViperAuraState2(obj);
}

/* $04F768. State 2, +$48 frames, then $A more. */
void ViperAuraState2(uint16_t obj)
{
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 0x48, 0xA);
    next_state(obj);
}

/* $04F77A. State 4, the second ring, +$48 frames. */
void ViperAuraState4(uint16_t obj)
{
    ViperRing2();
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
}

/* $04F78A. State 6, the second and third rings. */
void ViperAuraState6(uint16_t obj)
{
    (void)obj;
    ViperRing2();
    ViperRing3();
}

/* a ring's row stepped by its speed (which grows by $2000 a time), back to 0 at $30 */
static uint16_t ring_step(uint16_t speed, uint16_t row)
{
    addl(speed, 0x2000);
    addw(row, (int16_t)rd16(speed));
    uint16_t r = rd16(row);
    if ((int16_t)r >= 0x30) {
        r = 0;
        wr32(speed, 0);
        wr16(row, 0);
    }
    return r;
}

/* $04F794. The first ring, its row stepped, drawn at the row twice over, the row wide. */
void ViperRing1(void)
{
    uint16_t r = ring_step(RING1, RING1_ROW);
    ring_rows((uint16_t)(r * 2), r);
}

/* $04F7C0. The second ring, the same, not drawn while the head cannot be hit or is hidden. */
void ViperRing2(void)
{
    uint16_t r = ring_step(RING2, RING2_ROW);
    if (bit8(BOSS + 0x21, 6) || bit8(BOSS + 2, 7)) return;
    ring_rows((uint16_t)(r * 2), r);
}

/* $04F7FE. The third ring, the same. */
void ViperRing3(void)
{
    uint16_t r = ring_step(RING3, RING3_ROW);
    if (bit8(BOSS + 0x21, 6) || bit8(BOSS + 2, 7)) return;
    ring_rows((uint16_t)(r * 2), r);
}

/* $04F83C. The 96 longs of the tiles cleared. */
void ViperAuraClear(void)
{
    for (uint16_t a1 = RING_TILES_END; a1 > RING_TILES; ) {
        a1 -= 4;
        wr32(a1, 0);
    }
}

/* $04F886. The tiles' DMA (from $9C00) to VRAM $3A80 into the queue. */
void ViperAuraDma(void)
{
    QueueDmaRam(0x3A80, 0x940093C0, 0x8F02, 0xFFFF9C00);
}
