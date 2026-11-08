/* Shield Viper (stages 20 and 21), its shields and their pieces, $04ED96-$04F26D and the
 * helpers $04F530, $04F090, $04F0BA. Type $370 a shield that throws a piece (its slot in +$5C),
 * $378 a piece thrown, then a spinning blade ($37C), $374 a burst. The boss itself ($4DDD2) is
 * not ported yet. Alien Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u
#define SPIN_TABLE 0x04F598u        /* the pictures by eighths of a turn, attributes, -1, picture */
#define SIDE 0x9400u                /* byte, bit 7, the boss faces left */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }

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
    ViperTurn(obj);
    jump(0x04EDA8, w(obj, 4), obj);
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
    ViperHold(a0, SPIN_TABLE, obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    uint16_t angle = quarter(obj) & 0x1FE;
    int16_t y = (int16_t)rom16(SINE - 0x80 + angle), x = (int16_t)rom16(SINE + angle);
    wr32((uint16_t)(a0 + 0x18), (uint32_t)(x * 0x10));
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)(y * 0x10));
    next_state(obj);
}

/* $04EE54. State 6, the piece spinning (unless +$5E) until it leaves x $60-$1E0 or y $60-$1A0,
 * then deleted. */
void ViperShieldFly(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    if (!rd8((uint16_t)(obj + 0x5E))) ViperSpin(a0);
    uint16_t x = rd16((uint16_t)(a0 + 0x10)), y = rd16((uint16_t)(a0 + 0x14));
    if (x >= 0x60 && x <= 0x1E0 && y >= 0x60 && y <= 0x1A0) return;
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
    ViperShieldReturn(obj);
}

/* $04EEDC. State $C, the piece drawn in by $10 a frame, then 16 frames. */
void ViperShieldReturn(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    ViperHold(a0, SPIN_TABLE, obj);
    addw((uint16_t)(a0 + 0x50), -0x10);
    if (rd16((uint16_t)(a0 + 0x50))) return;
    setw(obj, 0x48, 0x10);
    next_state(obj);
}

/* $04EEFE. State $E, after +$48 frames the shield is back (shown, its harm again), the piece
 * deleted, state 0. */
void ViperShieldDone(uint16_t obj)
{
    uint16_t a0 = w(obj, 0x5C);
    ViperHold(a0, SPIN_TABLE, obj);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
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
            setw(obj, 0x48, 4);
            wr32((uint16_t)(obj + 0x4C), SPIN_TABLE);
            wr16(obj, 0x37C);
            setw(obj, 4, 0);
            return;
        }
        setw(obj, 2, 0x1000);
        return;
    }
    jump(0x04EF6A, w(obj, 4), obj);
}

/* $04EF70. The piece's state 0, after +$4A frames it hurts, 16 frames. */
void ViperPieceArm(uint16_t obj)
{
    addw((uint16_t)(obj + 0x4A), -1);
    if (w(obj, 0x4A)) return;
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
    ViperSpinSelf(obj);
    if (bit8(v_gameFrames + 1, 0)) clr8((uint16_t)(obj + 2), 7);
    else set8((uint16_t)(obj + 2), 7);
    addw((uint16_t)(obj + 0x48), -1);
    if (w(obj, 0x48)) return;
    set8((uint16_t)(obj + 2), 7);
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x4C)));
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x50)));
    next_state(obj);
}

/* $04EFDC. The piece's state 4, spinning, deleted once past x $60-$1E0 or y $60-$1A0 the way it
 * moves. */
void ViperPieceFly(uint16_t obj)
{
    ViperSpinSelf(obj);
    if (!bit8((uint16_t)(obj + 0x18), 7)) {
        if (w(obj, 0x10) > 0x1E0) goto gone;
    } else if (w(obj, 0x10) < 0x60) {
        goto gone;
    }
    if (!bit8((uint16_t)(obj + 0x1C), 7)) {
        if (w(obj, 0x14) > 0x1A0) goto gone;
        return;
    }
    if (w(obj, 0x14) >= 0x60) return;
gone:
    setw(obj, 2, 0x1000);
}

/* $04F01E. ViperSpin for the object itself. */
void ViperSpinSelf(uint16_t obj)
{
    ViperSpin(obj);
}

/* $04F020. The picture by +$56 (the table at $4F598), +$56 on by $10. */
void ViperSpin(uint16_t a0)
{
    ViperPicture(rd16((uint16_t)(a0 + 0x56)), a0, SPIN_TABLE);
    addw((uint16_t)(a0 + 0x56), 0x10);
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
    if (rd8((uint16_t)(obj + 0x5E))) return;
    ViperPicture(rd16((uint16_t)(a0 + 0x54)), a0, table);
    addw((uint16_t)(a0 + 0x54), 0x10);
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
