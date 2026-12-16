/* Shared helpers of the enemies and their shots, blinking, animation scripts, the explosions'
 * and the debris' objects set up, a free slot taken for a piece of debris. An object is its work
 * RAM offset (a5 or a0), +0 its type, +2 its flags (bit 4 or $1000 in the word, delete), +8 its
 * frame, +E its attributes, +$48 and on its own words. Alien Soldier's own code. */
#include "game.h"

#define LAYER 0x808Au                    /* word, the priority bits the effects take */
#define FLIP_BITS 0x8092u                /* word, the flip bits of this frame (MoveObjects) */
#define DEBRIS_TIMER 0x809Eu             /* word, frames to the next debris' sound */

/* $02A03C (reached by a jump, inside its callers' routines). An afterimage of `from` in `slot`
 * a blinking object (type $480, BlinkTimed) for `frames` frames shown on `blink`'s frames, at
 * its place with its attributes, its +$20 and bits 7 and 15 of its flags, its frame (a still
 * picture's words when bit 6 is clear, never run). */
void SpawnGhost(uint16_t slot, uint16_t from, uint16_t frames, uint16_t blink)
{
    uint8_t d2 = rd8((uint16_t)(from + 0x20));
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | d2;
    wr16(slot, 0x480);
    wr16((uint16_t)(slot + 2), (uint16_t)((rd16((uint16_t)(from + 2)) & 0xC080) | 0x100));
    wr16((uint16_t)(slot + 0x10), rd16((uint16_t)(from + 0x10)));
    wr16((uint16_t)(slot + 0x14), rd16((uint16_t)(from + 0x14)));
    wr16((uint16_t)(slot + 0xE), rd16((uint16_t)(from + 0xE)));
    wr8((uint16_t)(slot + 0x20), d2);
    wr16((uint16_t)(slot + 0x48), frames);
    wr16((uint16_t)(slot + 0x4A), blink);
    if (!bit8((uint16_t)(slot + 2), 6)) {
        wr16((uint16_t)(slot + 8), rd16((uint16_t)(from + 8)));
        wr16((uint16_t)(slot + 0xA), rd16((uint16_t)(from + 0xA)));
        return;
    }
    wr32((uint16_t)(slot + 8), rd32((uint16_t)(from + 8)));
}

/* $02A092. A blinking object, +$48 frames, then deleted, shown on the frames whose bit 0 is
 * +$4A's. */
void BlinkTimed(uint16_t obj)
{
    uint16_t t = (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1);
    wr16((uint16_t)(obj + 0x48), t);
    if ((int16_t)t < 0) {
        set8((uint16_t)(obj + 2), 4);
        cpu_charge_insn(16 + 8 + 20 + 16);
        return;
    }
    set8((uint16_t)(obj + 2), 7);
    if (!((rd16(v_gameFrames) & 1) ^ rd16((uint16_t)(obj + 0x4A)))) {
        clr8((uint16_t)(obj + 2), 7);
        cpu_charge_insn(16 + 10 + 20 + 12 + 8 + 12 + 4 + 8 + 20 + 16);
    } else {
        cpu_charge_insn(16 + 10 + 20 + 12 + 8 + 12 + 4 + 10 + 16);
    }
}

/* $02A128. A frame and attributes from the table at $2A140 by the frame count (4 frames). */
void FlickerFrame(uint16_t obj)
{
    uint16_t i = (uint16_t)(rd16(v_gameFrames) << 2) & 0xC;
    wr16((uint16_t)(obj + 0xE), rom16(0x02A140 + i));
    wr16((uint16_t)(obj + 0xA), rom16(0x02A142 + i));
}

/* $02A2A4. A big explosion (type $C4) at the object, rising (falling if flipped, bit 12 of +E),
 * the planes shaken, a sound. */
void BigExplosion(uint16_t obj)
{
    wr16(obj, 0xC4);
    wr32((uint16_t)(obj + 0x1C), 0xFFFDC000);
    uint16_t attr = (uint16_t)(0x480 + rd16(LAYER));
    if (bit8((uint16_t)(obj + 0xE), 4)) {
        attr |= 0x1000;
        wr32((uint16_t)(obj + 0x1C), (uint32_t)-rd32((uint16_t)(obj + 0x1C)));
    }
    wr16((uint16_t)(obj + 0xE), attr);
    wr16((uint16_t)(obj + 2), 0xE500);
    wr32((uint16_t)(obj + 8), 0x0E9560);
    wr16((uint16_t)(obj + 0xC), 0);
    wr8((uint16_t)(obj + 0x20), 0x10);
    wr16((uint16_t)(obj + 0x48), 3);
    wr8((uint16_t)(obj + 0x21), 0x40);
    wr32((uint16_t)(obj + 0x2C), 0xF010F010);
    wr16(0xA010, 2);
    wr16(0xA014, 2);
    QueueSoundUnless2(0xBC);
}

/* $02A2A2. The object (a5) itself becomes a big explosion. */
void BigExplosionSelf(uint16_t obj)
{
    BigExplosion(obj);
}

/* $02A30E. The big explosion's routine, deleted at the animation's end (+C reaching $80), it
 * hurts (+$21) for +$48 frames. */
void BigExplosionRun(uint16_t obj)
{
    if ((int16_t)(rd16((uint16_t)(obj + 0xC)) - 0x80) >= 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) wr8((uint16_t)(obj + 0x21), 0);
}

/* $02A32A. The object becomes a big explosion where it is (type $C4, still, its flip kept), the
 * planes shaken, a sound. */
void BigExplosionStill(uint16_t obj)
{
    wr16(obj, 0xC4);
    wr32((uint16_t)(obj + 0x18), 0);
    wr32((uint16_t)(obj + 0x1C), 0);
    uint16_t attr = (uint16_t)(0x480 + rd16(LAYER));
    attr = (uint16_t)(attr + (rd16((uint16_t)(obj + 0xE)) & 0x1000));
    wr16((uint16_t)(obj + 0xE), attr);
    wr16((uint16_t)(obj + 2), 0xE100);
    wr32((uint16_t)(obj + 8), 0x0E9870);
    wr16((uint16_t)(obj + 0xC), 0);
    wr8((uint16_t)(obj + 0x20), 0x10);
    wr16((uint16_t)(obj + 0x48), 3);
    wr8((uint16_t)(obj + 0x21), 0x40);
    wr32((uint16_t)(obj + 0x2C), 0xF001F010);
    wr16(0xA010, 2);
    wr16(0xA014, 2);
    QueueSoundUnless2(0xBC);
}

/* (in $02A390, $02A39C and $02A3E6) A free slot (*a0) for a piece of debris, and its animation
 * (*a1, one of two, by the random number), returns whether there was one. */
static int TakeDebrisSlot(uint32_t *a0, uint32_t *a1)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return 0;
    *a0 = 0xFFFF0000u | slot;
    *a1 = 0x02ABF0;
    if (!(rd16(v_random) & 0x300)) *a1 = 0x02ACA6;
    return 1;
}

/* the debris' sound, every 32 frames, or every 8 when bit 3 of the random number is set */
static int DebrisSoundDue(void)
{
    uint16_t f = rd16(v_gameFrames) & 0x1F;
    if (!f) return 1;
    return !(f & 7) && bit8(v_random, 3);
}

/* $02A39C. A piece of debris (sometimes with a sound), a free slot in *a0 and its animation in
 * *a1, returns whether there was a slot. */
int SpawnDebris(uint32_t *a0, uint32_t *a1)
{
    if (DebrisSoundDue()) QueueSoundUnless2(0xBC);
    return TakeDebrisSlot(a0, a1);
}

/* $02A390. SpawnDebris, its sound only when DEBRIS_TIMER has run out. */
int SpawnDebrisTimed(uint32_t *a0, uint32_t *a1)
{
    wr16(DEBRIS_TIMER, (uint16_t)(rd16(DEBRIS_TIMER) - 1));
    if ((int16_t)rd16(DEBRIS_TIMER) >= 0) return TakeDebrisSlot(a0, a1);
    wr16(DEBRIS_TIMER, 0xFFFF);
    return SpawnDebris(a0, a1);
}

/* $02A3E6. The debris' sound when DEBRIS_TIMER has run out, until then a slot taken (and left
 * to the caller, which takes another). */
void DebrisSound(void)
{
    wr16(DEBRIS_TIMER, (uint16_t)(rd16(DEBRIS_TIMER) - 1));
    if ((int16_t)rd16(DEBRIS_TIMER) >= 0) {
        uint32_t a0, a1;
        TakeDebrisSlot(&a0, &a1);
        return;
    }
    wr16(DEBRIS_TIMER, 0xFFFF);
    if (DebrisSoundDue()) QueueSoundUnless2(0xBC);
}

/* $02A616. An effect (type $38) at `obj` running the animation at `list`, frames, each its
 * time, attributes (with LAYER's bits), frame and the frame's other word. Returns the list
 * after the first frame. */
uint32_t SpawnEffect(uint16_t obj, uint32_t list)
{
    wr16(obj, 0x38);
    wr16((uint16_t)(obj + 2), 0x8D40);
    wr16((uint16_t)(obj + 0x4C), bus_rd16(list));
    wr16((uint16_t)(obj + 0xE), bus_rd16(list + 2));
    wr16((uint16_t)(obj + 8), bus_rd16(list + 4));
    wr16((uint16_t)(obj + 0xA), bus_rd16(list + 6));
    list += 8;
    wr32((uint16_t)(obj + 0x48), list);
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | rd16(LAYER));
    wr8((uint16_t)(obj + 0x21), 0);
    return list;
}

/* $02A614. The object (a5) itself becomes such an effect. */
uint32_t SpawnEffectSelf(uint16_t obj, uint32_t list)
{
    return SpawnEffect(obj, list);
}

/* $02A64C. An effect of type $58. */
uint32_t SpawnEffect58(uint16_t obj, uint32_t list)
{
    list = SpawnEffect(obj, list);
    wr16(obj, 0x58);
    return list;
}

/* $02A67E. The object itself becomes an effect of type $A4. */
uint32_t SpawnEffectA4Self(uint16_t obj, uint32_t list)
{
    list = SpawnEffectSelf(obj, list);
    wr16(obj, 0xA4);
    return list;
}

/* $02A688. An effect of type $A4. */
uint32_t SpawnEffectA4(uint16_t obj, uint32_t list)
{
    list = SpawnEffect(obj, list);
    wr16(obj, 0xA4);
    return list;
}

/* $02A6D8. The effect's animation, at the frame's end the next (its attributes with LAYER's
 * bits), at the list's end (a negative time) the object deleted. */
void AnimateEffect(uint16_t obj)
{
    /* charged by instruction (the 68000's times), 42 counting, 172 the next frame, 98 the end,
     * the median was 42 */
    wr16((uint16_t)(obj + 0x4C), (uint16_t)(rd16((uint16_t)(obj + 0x4C)) - 1));
    if (rd16((uint16_t)(obj + 0x4C))) { cpu_charge_insn(42); return; }
    uint32_t list = rd32((uint16_t)(obj + 0x48));
    wr16((uint16_t)(obj + 0x4C), bus_rd16(list));
    if ((int16_t)rd16((uint16_t)(obj + 0x4C)) < 0) {
        cpu_charge_insn(98);
        wr16((uint16_t)(obj + 2), 0x1000);
        return;
    }
    cpu_charge_insn(172);
    wr16((uint16_t)(obj + 0xE), bus_rd16(list + 2));
    wr16((uint16_t)(obj + 8), bus_rd16(list + 4));
    wr16((uint16_t)(obj + 0xA), bus_rd16(list + 6));
    wr32((uint16_t)(obj + 0x48), list + 8);
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | rd16(LAYER));
}

/* $02A6D0. AnimateEffect, falling ($8000 more each frame). */
void AnimateEffectFalling(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x8000);
    AnimateEffect(obj);
}

/* $02A6B4. AnimateEffect, flipped with the frame's flip bits. */
void AnimateEffectFlip(uint16_t obj)
{
    AnimateEffect(obj);
    cpu_charge_insn(20 + 12 + 16 + 16);   /* andi.w, move.w, or.w, rts (the fit was 66) */
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) & 0xE7FF);
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | rd16(FLIP_BITS));
}

/* $02A70A. A script of frames at +$54 (one a frame), at its end (a negative word) the speeds
 * from +$4C and +$50 and the routine at +$48. */
void FrameScript(uint16_t obj)
{
    /* charged by instruction (movea.l d16 16, tst.w (a0)+ 8, bmi.s, move.w (a0)+,d16 16, move.l
     * a0,d16 16, move.w abs.w 12, or.w d0,d16 16, rts 16, move.l d16,d16 32, jmp (a0) 8), the
     * median was 142 */
    uint32_t list = rd32((uint16_t)(obj + 0x54));
    if ((int16_t)bus_rd16(list) >= 0) cpu_charge_insn(16 + 8 + 8 + 16 * 3 + 16 + 12 + 16 + 16);
    else cpu_charge_insn(16 + 8 + 10 + 16 + 32 + 32 + 8);
    if ((int16_t)bus_rd16(list) >= 0) {
        wr16((uint16_t)(obj + 0xE), bus_rd16(list + 2));
        wr16((uint16_t)(obj + 8), bus_rd16(list + 4));
        wr16((uint16_t)(obj + 0xA), bus_rd16(list + 6));
        wr32((uint16_t)(obj + 0x54), list + 8);
        wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | rd16(LAYER));
        return;
    }
    uint32_t next = rd32((uint16_t)(obj + 0x48));
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x4C)));
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x50)));
    call_object(next, obj);
}

/* the explosions' and sparks' common part, their flags, attributes, animation, harmless */
static void SetupSpark(uint16_t obj, uint16_t type)
{
    wr16(obj, type);
    wr16((uint16_t)(obj + 2), 0xED40);
    wr16((uint16_t)(obj + 0xE), (uint16_t)(0x480 | rd16(LAYER)));
    wr16((uint16_t)(obj + 0xC), 0);
    wr8((uint16_t)(obj + 0x21), 0);
}

/* $02A79E. A spark (type $88) at the object. */
void Spark88(uint16_t obj)
{
    SetupSpark(obj, 0x88);
}

/* $02A79C. The object itself becomes a spark $88. */
void Spark88Self(uint16_t obj)
{
    Spark88(obj);
}

/* $02A7A6. A spark of type $188. */
void Spark188(uint16_t obj)
{
    SetupSpark(obj, 0x188);
}

/* $02A7AE. A spark of type $1A8. */
void Spark1A8(uint16_t obj)
{
    SetupSpark(obj, 0x1A8);
}

/* $02A7BE. A spark of type $160. */
void Spark160(uint16_t obj)
{
    SetupSpark(obj, 0x160);
}

/* $02A7BC. The object itself becomes a spark $160. */
void Spark160Self(uint16_t obj)
{
    Spark160(obj);
}

/* $02A7E6. Deleted at the animation's end (+C reaching $80). */
void DeleteAtAnimEnd(uint16_t obj)
{
    if ((int16_t)(rd16((uint16_t)(obj + 0xC)) - 0x80) >= 0) wr16((uint16_t)(obj + 2), 0x1000);
}

/* $02A7DE. DeleteAtAnimEnd, falling ($2000 more each frame). */
void DeleteAtAnimEndFalling(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x2000);
    DeleteAtAnimEnd(obj);
}

/* $02A7F6. Deleted after +$48 frames. */
void DeleteTimed(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) wr16((uint16_t)(obj + 2), 0x1000);
}

/* $02A824. The attributes' flip bits from the frame's. */
void FlipWithFrame(uint16_t obj)
{
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) & 0xE7FF);
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | rd16(FLIP_BITS));
}

/* $02A834. Shown every other frame, the objects at odd $20 slots on the others. */
void BlinkBySlot(uint16_t obj)
{
    int lit = bit8(0xA001, 0);
    if (obj & 0x20) lit = !lit;
    if (lit) set8((uint16_t)(obj + 2), 7);
    else clr8((uint16_t)(obj + 2), 7);
}

/* $02A80C. FlipWithFrame, BlinkBySlot, deleted at the animation's end. */
void FlashingSpark(uint16_t obj)
{
    FlipWithFrame(obj);
    BlinkBySlot(obj);
    if ((int16_t)(rd16((uint16_t)(obj + 0xC)) - 0x80) >= 0) wr16((uint16_t)(obj + 2), 0x1000);
}

/* $02A804. FlashingSpark, falling ($3000 more each frame). */
void FlashingSparkFalling(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x3000);
    FlashingSpark(obj);
}

/* $02A418. The object itself a spark $88 with the picture $E953C, still in x, rising 4 a frame,
 * in bucket 4, both planes shake by 4, sound $BC. Never ran in the recorded runs, from the
 * listing. */
void Spark88Shake(uint16_t obj)
{
    Spark88(obj);
    wr32((uint16_t)(obj + 8), 0x0E953Cu);
    wr32((uint16_t)(obj + 0x18), 0);
    wr32((uint16_t)(obj + 0x1C), 0xFFFC0000u);
    wr8((uint16_t)(obj + 0x20), 4);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    QueueSoundUnless2(0xBC);
}

/* $02A0BE. The slot a0 looks like a pickup of type $424, attributes $C6B4, frame $900, $F4F8 at
 * +$A, bucket 0. Never ran, from the listing. */
void Pickup424Look(uint16_t slot)
{
    wr16((uint16_t)(slot + 0xE), 0xC6B4);
    wr16((uint16_t)(slot + 8), 0x900);
    wr16((uint16_t)(slot + 0xA), 0xF4F8);
    wr8((uint16_t)(slot + 0x20), 0);
}

/* $02A0D6. A pickup of type $424 in a free slot (Z when one was found, the slot in *slot), with
 * Pickup424Look's words and $40 frames at +$48. Never ran, from the listing. */
int Pickup424Spawn(uint16_t *slot)
{
    uint16_t type;
    if (!FreeSlot28Down(slot, &type)) return 0;
    wr16(*slot, 0x424);
    wr16((uint16_t)(*slot + 0xE), 0xC6B4);
    wr16((uint16_t)(*slot + 8), 0x900);
    wr16((uint16_t)(*slot + 0xA), 0xF4F8);
    wr8((uint16_t)(*slot + 0x20), 0);
    wr16((uint16_t)(*slot + 0x48), 0x40);
    return 1;
}

/* $02A102. Type $424, shown while +$48 counts down (hidden on the frames bit 2 of +$49 is set),
 * then deleted. Never ran, from the listing. */
void Pickup424(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    set8((uint16_t)(obj + 2), 7);
    if (bit8((uint16_t)(obj + 0x49), 2)) clr8((uint16_t)(obj + 2), 7);
}

/* $02A85E. The slot a0 a falling piece of type $174, flags $EDC0, the picture $E95A4 with the
 * shots' priority, its x speed the random word times 8, its y speed up by the random byte's
 * low two bits (whole units in the high word). Never ran, from the listing. */
void FallingPiece174(uint16_t slot)
{
    wr16(slot, 0x174);
    wr16((uint16_t)(slot + 2), 0xEDC0);
    wr16((uint16_t)(slot + 0xE), 0x480);
    wr32((uint16_t)(slot + 8), 0x0E95A4u);
    wr16((uint16_t)(slot + 0xC), 0);
    wr16((uint16_t)(slot + 0xE), rd16((uint16_t)(slot + 0xE)) | rd16(LAYER));
    wr8((uint16_t)(slot + 0x21), 0);
    wr32((uint16_t)(slot + 0x18), (uint32_t)((int32_t)(int16_t)rd16(v_random) << 3));
    wr16((uint16_t)(slot + 0x1C), (uint16_t)(0 - (rd8(v_random) & 3)));
}

/* $02A8A2. Type $174, falls (4 more a frame), deleted once its animation count reaches $80.
 * Never ran, from the listing. */
void FallingPiece174Run(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x40000u);
    if ((int16_t)(rd16((uint16_t)(obj + 0xC)) - 0x80) < 0) return;
    wr16((uint16_t)(obj + 2), 0x1000);
}

/* $02AFDE. A type $50 shot in `slot` from the object, its angle d0 at +$48 (+$4A 1), at the
 * object's place plus (dx, dy), the attribute one of the eight at $2B02A by the angle's
 * eighth (the flips), with the layer bit of $808A, art $A00, size $F4F4. Never ran in the
 * recorded play (the stomper's fire state), from the listing. */
void SpawnShot50(uint16_t slot, uint16_t obj, uint16_t angle, uint16_t dx, uint16_t dy)
{
    wr16(slot, 0x50);
    wr16((uint16_t)(slot + 0x48), angle);
    wr16((uint16_t)(slot + 0x4A), 1);
    wr16((uint16_t)(slot + 2), 0x8100);
    wr16((uint16_t)(slot + 0x10), (uint16_t)(dx + rd16((uint16_t)(obj + 0x10))));
    wr16((uint16_t)(slot + 0x14), (uint16_t)(dy + rd16((uint16_t)(obj + 0x14))));
    uint16_t i = (uint16_t)(((angle + 8) & 0x70) >> 3);
    wr16((uint16_t)(slot + 0xE), rom16(0x02B02Au + i));
    wr16((uint16_t)(slot + 8), 0xA00);
    wr16((uint16_t)(slot + 0xA), 0xF4F4);
    wr16((uint16_t)(slot + 0xE), rd16((uint16_t)(slot + 0xE)) | (uint16_t)(rd16(LAYER) & 0x8000));
}

/* $02B60C. A type $54 shot in `slot` from the object, its script at $2ACD0 plus the random
 * word's bits 3-4 (one of four), +$4C 1, its state, kind byte and +$5E 0, at the object's
 * place plus (dx, dy). Never ran in the recorded play, from the listing. */
void SpawnShot54(uint16_t slot, uint16_t obj, uint16_t dx, uint16_t dy)
{
    wr16(slot, 0x54);
    wr16((uint16_t)(slot + 2), 0x8D40);
    wr32((uint16_t)(slot + 0x48), 0x2ACD0u + (rd16(v_random) & 0x18));
    wr16((uint16_t)(slot + 0x4C), 1);
    wr16((uint16_t)(slot + 4), 0);
    wr8((uint16_t)(slot + 0x21), 0);
    wr16((uint16_t)(slot + 0x5E), 0);
    wr16((uint16_t)(slot + 0x10), (uint16_t)(dx + rd16((uint16_t)(obj + 0x10))));
    wr16((uint16_t)(slot + 0x14), (uint16_t)(dy + rd16((uint16_t)(obj + 0x14))));
}

/* $02A76E. A shot's picture script (+$48 the entry, +$4C its frames left), when the count runs
 * out the next entry's attribute (with the layer bits of $808A), art and size, a negative count
 * is a jump to the long after it. Never ran in the recorded play, from the listing. */
void ShotScript(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x4C), (uint16_t)(rd16((uint16_t)(obj + 0x4C)) - 1));
    if (rd16((uint16_t)(obj + 0x4C))) return;
    for (;;) {
        uint32_t a0 = rd32((uint16_t)(obj + 0x48));
        uint16_t count = rom16(a0);
        wr16((uint16_t)(obj + 0x4C), count);
        if ((int16_t)count < 0) {
            wr32((uint16_t)(obj + 0x48), rom32(a0 + 2));
            continue;
        }
        wr16((uint16_t)(obj + 8), rom16(a0 + 4));
        wr16((uint16_t)(obj + 0xA), rom16(a0 + 6));
        wr32((uint16_t)(obj + 0x48), a0 + 8);
        wr16((uint16_t)(obj + 0xE), rom16(a0 + 2) | rd16(LAYER));
        return;
    }
}

/* $02B03A. Type $50 (SpawnShot50), after +$4A frames the shot becomes type $4C, a hostile
 * (+$21 $40, box $F808 both ways, +$26 $50) moving along its angle (+$48) by the table at
 * $2B166 (dx, dy of the sixteenth turns), its attribute from the sixteen at $2B09C with the layer
 * bit, art 0, size $FCFC. Never ran in the recorded play, from the listing. */
void Shot50(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x4A), (uint16_t)(rd16((uint16_t)(obj + 0x4A)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x4A)) >= 0) return;
    wr16(obj, 0x4C);
    wr16((uint16_t)(obj + 2), 0x8D00);
    wr8((uint16_t)(obj + 0x21), 0x40);
    wr32((uint16_t)(obj + 0x2C), 0xF808F808u);
    wr16((uint16_t)(obj + 0x26), 0x50);
    uint16_t d0 = rd16((uint16_t)(obj + 0x48));
    wr32((uint16_t)(obj + 0x1C), rom32(0x02B166u + d0));
    wr32((uint16_t)(obj + 0x18), rom32(0x02B166u + 0x20 + d0));
    d0 = (uint16_t)(((d0 + 4) & 0x78) >> 2);
    wr16((uint16_t)(obj + 0xE), rom16(0x02B09Cu + d0));
    wr16((uint16_t)(obj + 8), 0);
    wr16((uint16_t)(obj + 0xA), 0xFCFC);
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | (uint16_t)(rd16(LAYER) & 0x8000));
}

/* $02B0BC. Type $4C (the shot Shot50 becomes), off the screen's middle (x $88-$1B7, y $A8-$157)
 * it is freed, on it, while $808C is negative with +$22 bit 7 set and bit 4 clear it waits for
 * the ground (TileAt), else it is freed and, dropping health first when $808C is not negative or
 * bit 7 is clear, bursts, a piece from FreeSlot28Down at its place, thrown by the table at $2B166
 * (a quarter of the entry at its angle plus a random sixteenth), the effect list at $2AD16.
 * Never ran in the recorded play, from the listing. */
void Shot4C(uint16_t obj)
{
    uint16_t x = rd16((uint16_t)(obj + 0x10)), y = rd16((uint16_t)(obj + 0x14));
    if ((int16_t)(x - 0x88) < 0 || (int16_t)(x - 0x1B8) >= 0 || (int16_t)(y - 0xA8) < 0 || (int16_t)(y - 0x158) >= 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if ((int16_t)rd16(0x808C) >= 0 || !bit8((uint16_t)(obj + 0x22), 7)) {
        DropHealthHere(obj);
    } else if (!bit8((uint16_t)(obj + 0x22), 4)) {
        uint16_t word;
        if (!TileAt(x, y, &word)) return;
        set8((uint16_t)(obj + 2), 4);
    } else {
        set8((uint16_t)(obj + 2), 4);
    }
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    wr16((uint16_t)(slot + 0x10), x);
    wr16((uint16_t)(slot + 0x14), y);
    uint16_t d0 = (uint16_t)(((rd16(v_random) & 0x3C) + rd16((uint16_t)(obj + 0x48)) - 0x5C) & 0x7C);
    wr32((uint16_t)(slot + 0x1C), (uint32_t)((int32_t)rom32(0x02B166u + d0) >> 2));
    wr32((uint16_t)(slot + 0x18), (uint32_t)((int32_t)rom32(0x02B166u + 0x20 + d0) >> 2));
    SpawnEffect(slot, 0x02AD16u);
}

/* $02B652. Type $54 (SpawnShot54), off the screen's rows (y under $80 or at $15C and over) it is
 * freed, else, until it has landed (+$5E), on ground (TileAt) it lands, +$5E 1, dx 0, dy a
 * random $6000-$7FFC quartered by four, the way dy pointed, then its picture script and gravity
 * ($8000 a frame on dy). Never ran in the recorded play, from the listing. */
void Shot54(uint16_t obj)
{
    uint16_t y = rd16((uint16_t)(obj + 0x14));
    if ((int16_t)(y - 0x80) < 0 || (int16_t)(y - 0x15C) >= 0) {
        set8((uint16_t)(obj + 2), 4);
        return;
    }
    if (!rd16((uint16_t)(obj + 0x5E))) {
        uint16_t word;
        if (TileAt(rd16((uint16_t)(obj + 0x10)), y, &word)) {
            wr16((uint16_t)(obj + 0x5E), (uint16_t)(rd16((uint16_t)(obj + 0x5E)) + 1));
            wr32((uint16_t)(obj + 0x1C), 0);
            uint32_t d0 = (uint32_t)(uint16_t)((rd16(v_random) & 0xFFFC) - 0x6000) << 2;
            if ((int16_t)rd16((uint16_t)(obj + 0x18)) < 0) d0 = (uint32_t)-(int32_t)d0;
            wr32((uint16_t)(obj + 0x18), d0);
        }
    }
    ShotScript(obj);
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) + 0x8000);
}
