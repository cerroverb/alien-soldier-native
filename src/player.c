/* The player (the object at $FFA400, type 8), its frame, the pad and the input scripts, the
 * hit and the fall, its state by the table at $15062, and what it shows. */
#include "game.h"

#define STATES  0x015062u     /* word offsets from $150C2, by the state (+4) */
#define SCRIPTS 0x019A34u     /* word offsets from $19A6C, by v_inputScript */

/* $014F98. The player's frame. With v_playerMode's bit 1 it is gone, while v_paletteOff's bit 7
 * is set only shown (unless v_freeze is negative). Else its input, its death (v_playerDeath
 * positive, the sparks, the score's or health's end, the fall), the scripted modes, the palette
 * and the aim, a hit (Knockback) or a grab, a fall off the bottom of the screen, its state, then
 * its look, its blinking, its box and its centre. */
void PlayerFrame(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the callees' time theirs, those reached by a
     * branch to a routine with a cost of its own too, as the records count them), the median was
     * 740, the Seven Force's path 226. Not counted, PlayerSparksOut, PlayerFallStart and
     * PlayerFellOff, branched to without a cost (their time this routine's on the oracle) */
    (void)obj;
    uint16_t p = PLAYER_OBJ;
    if (bit8(v_playerMode, 1)) {
        cpu_charge_insn(8 + 16 + 10 + 12 + 16 + 16);
        wr16(p, 0);
        wr16((uint16_t)(p + 2), 0);
        return;
    }
    if ((int8_t)rd8(v_paletteOff) < 0) {
        cpu_charge_insn(8 + 16 + 12 + 12 + 10 + 12 + ((int16_t)rd16(v_freeze) >= 0 ? 8 + 20 : 10) + 16);
        if ((int16_t)rd16(v_freeze) >= 0) set8((uint16_t)(p + 2), 7);
        return;
    }
    cpu_charge_insn(8 + 16 + 12 + 12 + 8 + 20);
    PlayerInput(p);
    cpu_charge_insn(18);
    PlayerPad(p);
    wr8(v_playerAction, 0);
    wr16((uint16_t)(p + 6), 0);
    uint32_t c = 16 + 16 + 12;
    int16_t death = (int16_t)rd16(v_playerDeath);
    if (death > 0) { cpu_charge_insn(c + 8 + 10); PlayerSparksOut(p); return; }
    c += death ? 8 + 12 : 10;
    c += 12;
    if (!rd16(v_timer)) { cpu_charge_insn(c + 10); PlayerFallStart(p); return; }
    c += 12 + 12;
    if (!rd16(v_health)) { cpu_charge_insn(c + 10); PlayerFallStart(p); return; }
    c += 12 + 16;
    if (bit8(v_playerMode, 0)) { cpu_charge_insn(c + 10); SevenForceFrame(p); return; }
    c += 12 + 16;
    if (bit8(v_playerMode, 2)) {
        cpu_charge_insn(c + 10);
        SevenForceFrame(p);
        set8((uint16_t)(p + 2), 0);
        return;
    }
    cpu_charge_insn(c + 12 + 18);
    PlayerPalette();
    cpu_charge_insn(18);
    PlayerAim(p);
    c = 20;
    if (bit8((uint16_t)(p + 0x22), 6)) {
        clr8((uint16_t)(p + 0x22), 6);
        cpu_charge_insn(c + 8 + 18);
        PlayerKnockback(p);
        c = 10;
    } else if (c += 10 + 20, bit8((uint16_t)(p + 0x22), 1)) {
        clr8((uint16_t)(p + 0x22), 1);
        cpu_charge_insn(c + 8 + 18);
        PlayerGrabbed(p);
        c = 10;
    } else {
        c += 10 + 16;
        if (rd16((uint16_t)(p + 4)) == 0x36) c += 10;
        else if (c += 8 + 12, (int16_t)rd16((uint16_t)(p + 0x1C)) < 0) c += 10;
        else if (c += 8 + 16, bit8(v_playerAction + 1, 0)) c += 10;
        else if (c += 8 + 16, (int16_t)(rd16((uint16_t)(p + 0x14)) - 0x171) >= 0) {
            cpu_charge_insn(c + 10);
            PlayerFellOff(p);
            return;
        } else c += 12;
        cpu_charge_insn(c + 18);
        PlayerFireButton(p);
        cpu_charge_insn(18);
        PlayerState(p);
        c = 0;
    }
    cpu_charge_insn(c + 18);
    PlayerPriority(p);
    wr8((uint16_t)(p + 0x6B), rd8((uint16_t)(p + 0x69)));
    cpu_charge_insn(20 + 18);
    PlayerBlink(p);
    cpu_charge_insn(18);
    PlayerBox(p);
    wr8(v_playerFrameFlags, 0);
    cpu_charge_insn(16 + 10 + 152);                       /* clr.b, bra.w PlayerCentre (no call, its 152 this routine's) */
    PlayerCentre(p);
}

/* $015052. The state's routine, the table at $15062 by +4 (states $2C-$30 lead to an rts). */
void PlayerState(uint16_t obj)
{
    uint32_t at = 0x0150C2 + (uint32_t)(int32_t)(int16_t)rom16(STATES + rd16((uint16_t)(obj + 4)));
    if (at == 0x014F96) return;            /* loc_14F96, rts */
    call_object(at, obj);
}

/* loc_150C2. Off the bottom of the screen, sound $2B, the pad masked to $73, v_playerDeath
 * $8000, the shots cleared, state $36 placed at y $120 facing as it was, then the state's
 * routine. */
void PlayerFellOff(uint16_t obj)
{
    QueueSoundUnless2(0x2B);
    wr8(v_padMask, 0x73);
    wr16(v_playerDeath, 0x8000);
    ClearShots();
    wr8(v_fallFlags, 1);
    wr8(v_fallFlags + 1, 1);
    wr16((uint16_t)(obj + 4), 0x36);
    wr16((uint16_t)(obj + 2), 0xC100);
    clr8((uint16_t)(obj + 0xE), 4);
    wr8((uint16_t)(obj + 0x4C), rd8((uint16_t)(obj + 0xE)));
    wr8((uint16_t)(obj + 0x4D), rd8((uint16_t)(obj + 0x20)));
    set8((uint16_t)(obj + 0xE), 3);
    set8((uint16_t)(obj + 0xE), 7);
    wr8((uint16_t)(obj + 0x21), 0x81);
    wr32((uint16_t)(obj + 0x18), 0);
    wr32((uint16_t)(obj + 0x1C), 0);
    wr16((uint16_t)(obj + 0x14), 0x120);
    wr16((uint16_t)(obj + 0x48), 3);
    wr16((uint16_t)(obj + 0x4A), 0xA0);
    PlayerFellOffScreen(obj);
}

/* loc_16AA8. The score's time or the health out, v_playerDeath 2, hidden, no collision,
 * shielded, $30 frames of sparks to come, sound $1F. */
void PlayerFallStart(uint16_t obj)
{
    wr16(v_playerDeath, 2);
    wr16((uint16_t)(obj + 2), 0x100);
    wr8((uint16_t)(obj + 0x21), 0);
    wr8((uint16_t)(obj + 0x23), 0x10);
    wr16((uint16_t)(obj + 0x48), 0x30);
    QueueSoundUnless2(0x1F);
}

/* loc_16ACE. Hidden, a spark a frame for +$48 frames, the last starting the fade out
 * (v_gameOver, white, the pause flags $80). */
void PlayerSparksOut(uint16_t obj)
{
    clr8((uint16_t)(obj + 2), 7);
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) return;
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if (!rd16((uint16_t)(obj + 0x48))) {
        wr16(v_gameOver, 1);
        wr16(v_fadeMode, 0x8002);
        wr16(v_fadeLevel, 0);
        wr16(v_fadeComponents, 0xE000);
        wr8(v_pauseFlags, 0x80);
    }
    ThrowSpark(obj);
}

/* $0199F4. The input script's buttons (pressed ones held too), and v_scriptTimer down to -1
 * (v_scriptStep cleared there). */
void PlayerInput(uint16_t obj)
{
    /* charged by instruction (bsr.s 18, move.b d16 12, or.b d0,d16 16, subq.w #,abs.w 16, bpl.s,
     * move.w #,abs.w 16, clr.w abs.w 16, rts 16), paid before the call, the fit was 18 on entry,
     * 102 on leaving */
    cpu_charge_insn(18);
    PlayerScript(obj);
    wr8((uint16_t)(obj + 0x69), rd8((uint16_t)(obj + 0x69)) | rd8((uint16_t)(obj + 0x6A)));
    wr16(v_scriptTimer, (uint16_t)(rd16(v_scriptTimer) - 1));
    if ((int16_t)rd16(v_scriptTimer) < 0) {
        cpu_charge_insn(12 + 16 + 16 + 8 + 16 + 16 + 16);
        wr16(v_scriptTimer, 0xFFFF);
        wr16(v_scriptStep, 0);
    } else cpu_charge_insn(12 + 16 + 16 + 10 + 16);
}

/* $019A10. The buttons cleared, the player's x in the map kept, then the input script's routine
 * (the table at $19A34 by v_inputScript). */
void PlayerScript(uint16_t obj)
{
    /* charged by instruction (clr.b d16 16, move.w abs.w 12, add.w d16 12, move.w d0,abs.w 12,
     * movea.w (d8,pc,Xn) 14, adda.l # 16, jmp (a0) 8), paid before the script's routine (a bare
     * rts there charges its 16), the median was 120 */
    cpu_charge_insn(16 + 16 + 12 + 12 + 12 + 12 + 14 + 16 + 8);
    wr8((uint16_t)(obj + 0x69), 0);
    wr8((uint16_t)(obj + 0x6A), 0);
    wr16(v_playerMapX, (uint16_t)(rd16(v_camX) + rd16((uint16_t)(obj + 0x10))));
    uint32_t at = 0x019A6C + (uint32_t)(int32_t)(int16_t)rom16(SCRIPTS + rd16(v_inputScript));
    if (!ScriptHidden(at, obj)) call_object(at, obj);
}

/* $016B04. Without a script, the pad's buttons held (+$69) and pressed (+$6A), masked by
 * v_padMask. */
void PlayerPad(uint16_t obj)
{
    /* charged by instruction (tst.w abs.w 12, bne.s, move.b abs.w,d16 20, move.b abs.w 12, and.b
     * d0,d16 16, rts 16), the median was 122 */
    if (rd16(v_inputScript)) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 8 + 20 + 20 + 12 + 16 + 16 + 16);
    wr8((uint16_t)(obj + 0x69), rd8(v_padHeld));
    wr8((uint16_t)(obj + 0x6A), rd8(v_padPressed));
    uint8_t m = rd8(v_padMask);
    wr8((uint16_t)(obj + 0x69), rd8((uint16_t)(obj + 0x69)) & m);
    wr8((uint16_t)(obj + 0x6A), rd8((uint16_t)(obj + 0x6A)) & m);
}

/* $016B24. v_fireTimer counts down, fire (bit 4) pressed within it sets v_fireFlags' bit 0,
 * pressed after it starts it again ($10). Then v_healthLost, the health less its most. */
void PlayerFireButton(uint16_t obj)
{
    /* charged by instruction (subq.w #,abs.w 16, bmi.s, btst #,d16 16, beq.s, bset #,abs.w 20,
     * bra.s, move.w #,abs.w 16, move.w abs.w 12, sub.w abs.w 12, move.w d0,abs.w 12, rts 16), the
     * median was 122 */
    wr16(v_fireTimer, (uint16_t)(rd16(v_fireTimer) - 1));
    int fire = bit8((uint16_t)(obj + 0x6A), 4);
    if ((int16_t)rd16(v_fireTimer) >= 0) {
        cpu_charge_insn(16 + 8 + 16 + (fire ? 8 + 20 + 10 : 10) + 52);
        if (fire) set8(v_fireFlags, 0);
    } else {
        cpu_charge_insn(16 + 10 + 16 + 16 + (fire ? 8 + 16 : 10) + 52);
        wr16(v_fireTimer, 0xFFFF);
        if (fire) wr16(v_fireTimer, 0x10);
    }
    wr16(v_healthLost, (uint16_t)(rd16(v_health) - rd16(v_healthMax)));
}

/* $016B5C. Unless v_playerAction's bit 5, the sprite's priority from v_shotPriority. */
void PlayerPriority(uint16_t obj)
{
    /* charged by instruction (btst #,abs.w 16, bne.s, bclr #,d16 20, move.w abs.w 12, or.w d0,d16
     * 16, rts 16), the median was 90 */
    if (bit8(v_playerAction, 5)) { cpu_charge_insn(16 + 10 + 16); return; }
    cpu_charge_insn(16 + 8 + 20 + 12 + 16 + 16);
    clr8((uint16_t)(obj + 0xE), 7);
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | rd16(v_shotPriority));
}

/* $016C00. Shown, while +$5E (the time since a hurt) runs, shielded and blinking (shown on even
 * frames, unless v_playerAction's bit 5), after it, -1, and the shield off unless +$21's bit 6
 * is set. */
void PlayerBlink(uint16_t obj)
{
    /* charged by instruction (bset #,d16 20, subq.w #,d16 16, bpl.s, bset/bclr #,d16 20, btst
     * #,d16 16 or abs.w 16, the branches, move.w #,d16 16, rts 16), the median was 122 */
    set8((uint16_t)(obj + 2), 7);
    wr16((uint16_t)(obj + 0x5E), (uint16_t)(rd16((uint16_t)(obj + 0x5E)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x5E)) >= 0) {
        set8((uint16_t)(obj + 0x23), 4);
        if (bit8(v_playerAction, 5)) { cpu_charge_insn(20 + 16 + 10 + 20 + 16 + 10 + 16); return; }
        if (rd8(v_gameFrames + 1) & 1) { cpu_charge_insn(20 + 16 + 10 + 20 + 16 + 8 + 16 + 8 + 20 + 16); clr8((uint16_t)(obj + 2), 7); }
        else cpu_charge_insn(20 + 16 + 10 + 20 + 16 + 8 + 16 + 10 + 16);
        return;
    }
    wr16((uint16_t)(obj + 0x5E), 0xFFFF);
    if (bit8((uint16_t)(obj + 0x21), 6)) { cpu_charge_insn(20 + 16 + 8 + 16 + 16 + 10 + 16); return; }
    cpu_charge_insn(20 + 16 + 8 + 16 + 16 + 8 + 20 + 16);
    clr8((uint16_t)(obj + 0x23), 4);
}

/* $016B74. A box asked for (+$5C, 4 on) from the table at $16BB2 into +$28, upside down (bit 4
 * of +$E) its top and bottom swapped and negated (through v_scratch and the long after). */
void PlayerBox(uint16_t obj)
{
    /* charged by instruction (the 68000's times), 38 unchanged, 116, 218 facing left, the
     * median was 38 */
    uint16_t i = rd16((uint16_t)(obj + 0x5C));
    if (!i) { cpu_charge_insn(38); return; }
    cpu_charge_insn(bit8((uint16_t)(obj + 0xE), 4) ? 218 : 116);
    wr16((uint16_t)(obj + 0x5C), 0);
    uint32_t box = rom32(0x016BB2 + (uint32_t)(int32_t)(int16_t)(uint16_t)(i - 4));
    if (bit8((uint16_t)(obj + 0xE), 4)) {
        wr32(v_scratch, box);
        wr32(v_scratch + 4, box);
        wr8(v_scratch + 1, (uint8_t)(0 - rd8(v_scratch + 4)));
        wr8(v_scratch, (uint8_t)(0 - rd8(v_scratch + 5)));
        box = rd32(v_scratch);
    }
    wr32((uint16_t)(obj + 0x28), box);
}

/* loc_16BCE. The box's centre into v_playerX, v_playerY. */
void PlayerCentre(uint16_t obj)
{
    int16_t x = (int16_t)((int8_t)rd8((uint16_t)(obj + 0x2A)) + (int8_t)rd8((uint16_t)(obj + 0x2B)));
    wr16(v_playerX, (uint16_t)((x >> 1) + rd16((uint16_t)(obj + 0x10))));
    int16_t y = (int16_t)((int8_t)rd8((uint16_t)(obj + 0x28)) + (int8_t)rd8((uint16_t)(obj + 0x29)));
    wr16(v_playerY, (uint16_t)((y >> 1) + rd16((uint16_t)(obj + 0x14))));
}

/* $016C6E. The player's two colours ($E352 and $E3D2, 4 words each), flashing after full health
 * every 4 frames in 32, else the normal ones (other ones in the held fire mode, v_shotMode). */
void PlayerPalette(void)
{
    /* charged by instruction (the 68000's times), the median was 210 */
    uint32_t src, c = 12;
    uint16_t f = rd16(v_gameFrames);
    if (!rd16(v_healthLost) && !(f & 0x10) && !(f & 3)) {
        c += 8 + 12 + 10 + 8 + 8 + 8 + 8 + 4 + 10;
        src = 0x016CC0;
    } else {
        if (rd16(v_healthLost)) c += 10;
        else if (f & 0x10) c += 8 + 12 + 10 + 10;
        else c += 8 + 12 + 10 + 8 + 8 + 10;
        c += 8 + 4 + 12;
        src = 0x016CB0;
        if (rd16(v_shotMode)) { c += 8 + 8 + 4; src = 0x016CB8; } else c += 10;
    }
    cpu_charge_insn(c + 8 + 8 + 4 * 20 + 16);
    wr32(0xE352, rom32(src));
    wr32(0xE3D2, rom32(src));
    wr32(0xE356, rom32(src + 4));
    wr32(0xE3D6, rom32(src + 4));
}

/* $016D80. The aim (+$9E, 0-7) from the pad's direction while fire is pressed (held with
 * v_shotMode set), left and right also turn the player (bit 3 of +$E), no direction, ahead. */
void PlayerAim(uint16_t obj)
{
    /* charged by instruction (the 68000's times), the median was 100 */
    if (rd16(v_inputScript)) { cpu_charge_insn(38); return; }
    uint8_t d = rd8((uint16_t)(obj + 0x69));
    uint32_t c = 48;
    if (rd16(v_shotMode)) {
        if (!bit8((uint16_t)(obj + 0x69), 4)) { cpu_charge_insn(96); return; }
        c += 8 + 16 + 10;
    } else {
        if (!bit8((uint16_t)(obj + 0x6A), 4)) { cpu_charge_insn(98); return; }
        c += 10 + 16 + 10;
    }
    if (d & 4) {
        c += 60;
        clr8((uint16_t)(obj + 0xE), 3);
        d &= (uint8_t)~8;
    } else if (d & 8) {
        c += 70;
        set8((uint16_t)(obj + 0xE), 3);
        d &= (uint8_t)~4;
    } else c += 40;
    d &= 0xF;
    uint8_t aim;
    if (!d) {
        aim = bit8((uint16_t)(obj + 0xE), 3) ? 0 : 4;
        c += 36 + (aim ? 38 : 50);
    } else {
        aim = rom8(0x016DE6 + d);
        c += 60;
    }
    cpu_charge_insn(c);
    wr8((uint16_t)(obj + 0x9E), aim);
}
