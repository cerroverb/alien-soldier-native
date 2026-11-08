/* The player's input scripts (PlayerScript runs one by v_inputScript, the table at $19A34)
 * the buttons a stage's start or end presses for the player, and the steps between them.
 * Five of the table's targets are code the disassembly shows as data ($19AE4, $19BD4, $19BF6,
 * $19C30, $19C48), they are here by their instructions. */
#include "game.h"

static void next_script(void) { wr16(v_inputScript, (uint16_t)(rd16(v_inputScript) + 2)); }
static void press(uint16_t obj, uint8_t b) { wr8((uint16_t)(obj + 0x6A), b); }
static void hold(uint16_t obj, uint8_t b) { wr8((uint16_t)(obj + 0x69), b); }

/* walk to x, script 6 after it, $16 frames of jump, the pause off, v_scriptTimer $100 */
static void walk_to(uint16_t x)
{
    wr16(v_scriptX, x);
    wr16(v_scriptCount, 0x16);
    wr16(v_inputScript, 6);
    wr8(v_pauseFlags, 0);
    wr16(v_scriptStep, 2);
    wr16(v_scriptTimer, 0x100);
}

/* $019A6C. Walk to $1BF8. */
void ScriptWalkTo1BF8(uint16_t obj) { (void)obj; walk_to(0x1BF8); }

/* $019A90. Walk to $12C0. */
void ScriptWalkTo12C0(uint16_t obj) { (void)obj; walk_to(0x12C0); }

/* $019AB4. Walk to $1640, the action's low bits 0 and 1 set. */
void ScriptWalkTo1640(uint16_t obj)
{
    (void)obj;
    walk_to(0x1640);
    set8(v_playerAction + 1, 1);
    set8(v_playerAction + 1, 0);
}

/* ($019AE4) Walk to $690, the next script. */
static void script_walk_to_690(void)
{
    wr16(v_scriptX, 0x690);
    next_script();
    wr8(v_pauseFlags, 0);
    wr16(v_scriptStep, 2);
    wr16(v_scriptTimer, 0x100);
    set8(v_playerAction + 1, 1);
    set8(v_playerAction + 1, 0);
}

/* $019B14. Until landed (the action byte 0), then $20 frames facing right. Action bit 6, fire. */
void ScriptLand(uint16_t obj)
{
    if (bit8(v_playerAction, 6)) { press(obj, 0x20); return; }
    if (rd8(v_playerAction)) return;
    next_script();
    wr16(v_scriptWait, 0x20);
    set8((uint16_t)(obj + 0xE), 3);
}

/* $019B34. v_scriptWait's frames. */
void ScriptWait(uint16_t obj)
{
    (void)obj;
    wr16(v_scriptWait, (uint16_t)(rd16(v_scriptWait) - 1));
    if ((int16_t)rd16(v_scriptWait) < 0) next_script();
}

/* $019B40. Right until past v_scriptX (on the ground), then a jump of v_scriptCount frames, a
 * wall on the right (bit 1 of the player's +7) jumps at once (script $10). */
void ScriptWalkRight(uint16_t obj)
{
    if (bit8(PLAYER_OBJ + 7, 1)) {
        wr16(v_inputScript, 0x10);
        press(obj, 0x20);
        return;
    }
    hold(obj, 8);
    if (bit8(v_playerAction, 0)) return;
    if ((int16_t)(rd16(v_scriptX) - rd16(v_playerMapX)) >= 0) return;
    next_script();
    press(obj, 0x20);
    wr16(v_scriptWait, rd16(v_scriptCount));
}

/* $019B80. Right and jump held, at its end right, jump and A, and the action's low bits 0, 1, 7. */
void ScriptJump(uint16_t obj)
{
    hold(obj, 0x28);
    wr16(v_scriptWait, (uint16_t)(rd16(v_scriptWait) - 1));
    if ((int16_t)rd16(v_scriptWait) >= 0) return;
    next_script();
    hold(obj, 0x2A);
    press(obj, 0x20);
    set8(v_playerAction + 1, 1);
    set8(v_playerAction + 1, 0);
    set8(v_playerAction + 1, 7);
}

/* x stopped at $200, the player's flags cleared, the step 0 */
static void stop_at_200(uint16_t obj)
{
    if ((int16_t)(rd16((uint16_t)(obj + 0x10)) - 0x200) < 0) return;
    wr16((uint16_t)(obj + 0x10), 0x200);
    wr16((uint16_t)(obj + 2), 0);
    wr16(v_scriptStep, 0);
}

/* $019BB0. Right and jump held (jump not pressed) to x $200. */
void ScriptExit(uint16_t obj)
{
    clr8((uint16_t)(obj + 0x6A), 5);
    hold(obj, 0x28);
    stop_at_200(obj);
}

/* ($019BD4) Right and jump held (pressed too with action bit 6), landed, script $A. */
static void script_jump_on(uint16_t obj)
{
    hold(obj, 0x28);
    if (bit8(v_playerAction, 6)) press(obj, 0x28);
    if (!rd8(v_playerAction)) wr16(v_inputScript, 0xA);
}

/* ($019BF6) ScriptWalkRight's (a wall, script $2C), the jump pressed with right. */
static void script_walk_right2(uint16_t obj)
{
    if (bit8(PLAYER_OBJ + 7, 1)) {
        wr16(v_inputScript, 0x2C);
        press(obj, 0x20);
        return;
    }
    hold(obj, 8);
    if (bit8(v_playerAction, 0)) return;
    if ((int16_t)(rd16(v_scriptX) - rd16(v_playerMapX)) >= 0) return;
    next_script();
    press(obj, 0x22);
}

/* ($019C30) To x $200. */
static void script_exit2(uint16_t obj) { stop_at_200(obj); }

/* ($019C48) Right and jump held, landed (action bit 0 clear), script $28. */
static void script_jump_back(uint16_t obj)
{
    hold(obj, 0x28);
    if (!bit8(v_playerAction, 0)) wr16(v_inputScript, 0x28);
}

/* $019C5E. The walk to the middle ($1040) started (low action bit 4, upside down, jump). */
void ScriptCentreStart(uint16_t obj)
{
    next_script();
    wr16(v_scriptStep, 2);
    wr16(v_scriptTimer, 0x100);
    set8(v_playerAction + 1, 4);
    if (bit8((uint16_t)(obj + 0xE), 4)) press(obj, 0x20);
    ScriptCentre(obj);
}

/* $019C82. Toward $1040, there and landed, the step 0. */
void ScriptCentre(uint16_t obj)
{
    if (bit8(v_playerAction, 6)) { press(obj, 0x20); return; }
    if (ScriptMoveTo(obj, 0x1040)) return;
    if (rd8(v_playerAction)) return;
    wr16(v_scriptStep, 0);
}

/* $019CA6. The fly in started, x $148 facing right in front, rising $E frames. */
void ScriptFlyInStart(uint16_t obj)
{
    next_script();
    wr16(v_scriptStep, 2);
    wr16(v_scriptTimer, 0x200);
    set8(v_playerAction + 1, 0);
    set8(v_playerAction + 1, 5);
    wr16((uint16_t)(obj + 0x10), 0x148);
    clr8((uint16_t)(obj + 0xE), 3);
    wr16(v_shotPriority, 0x8000);
    set8((uint16_t)(obj + 0xE), 3);
    press(obj, 0x20);
    clr8((uint16_t)(obj + 2), 0);
    wr16(v_scriptCount, 0xE);
    ScriptFlyIn(obj);
}

/* $019CEC. Back 2.5 a frame with jump held, rising while v_scriptCount lasts, then once falling,
 * the next script. */
void ScriptFlyIn(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) - 0x28000);
    hold(obj, 0x20);
    wr16(v_scriptCount, (uint16_t)(rd16(v_scriptCount) - 1));
    if ((int16_t)rd16(v_scriptCount) >= 0) {
        wr32((uint16_t)(obj + 0x1C), 0xFFF90000u);
        return;
    }
    if ((int32_t)rd32((uint16_t)(obj + 0x1C)) < 0) return;
    set8((uint16_t)(obj + 2), 0);
    next_script();
    wr8(v_playerAction + 1, 0);
    ScriptFlyInEnd(obj);
}

/* $019D20. Back 2.5 a frame until landed, the script and the step 0, v_scriptEndSpeed -$12000. */
void ScriptFlyInEnd(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) - 0x28000);
    if (rd8(v_playerAction)) return;
    wr16(v_inputScript, 0);
    wr16(v_scriptStep, 0);
    wr32(v_scriptEndSpeed, 0xFFFEE000u);
}

/* $019D42. v_scriptWait's frames, then no script. */
void ScriptCountdown(uint16_t obj)
{
    (void)obj;
    wr16(v_scriptWait, (uint16_t)(rd16(v_scriptWait) - 1));
    if ((int16_t)rd16(v_scriptWait) < 0) wr16(v_inputScript, 0);
}

/* $019D4E. The player's state $48, alive. */
void ScriptState48(uint16_t obj)
{
    (void)obj;
    if (!rd16(v_playerDeath)) wr16(PLAYER_OBJ + 4, 0x48);
}

/* $019D5C. Fire held. */
void ScriptFire(uint16_t obj) { hold(obj, 0x10); }

/* $019D64. Facing right, ScriptFireIfAction6. */
void ScriptFaceRight(uint16_t obj)
{
    set8((uint16_t)(obj + 0xE), 3);
    ScriptFireIfAction6(obj);
}

/* $019D6C. Facing left, ScriptFireIfAction6. */
void ScriptFaceLeft(uint16_t obj)
{
    clr8((uint16_t)(obj + 0xE), 3);
    ScriptFireIfAction6(obj);
}

/* $019D72. Action bit 6, jump and up pressed. */
void ScriptFireIfAction6(uint16_t obj)
{
    if (bit8(v_playerAction, 6)) press(obj, 0x21);
}

/* $019D82. Toward x (in the stage), right or left held (bits 3, 2 of +$69) while 6 or more away,
 * whether it moves. */
int ScriptMoveTo(uint16_t obj, uint16_t x)
{
    int16_t d = (int16_t)(x - rd16(v_playerMapX));
    int16_t far = d < 0 ? (int16_t)-d : d;
    if (far - 6 < 0) return 0;
    if (d >= 0) set8((uint16_t)(obj + 0x69), 3);
    else set8((uint16_t)(obj + 0x69), 2);
    return 1;
}

/* the targets of PlayerScript's table past the disassembly's code */
int ScriptHidden(uint32_t at, uint16_t obj)
{
    switch (at) {
    case 0x019AE4: script_walk_to_690(); return 1;
    case 0x019BD4: script_jump_on(obj); return 1;
    case 0x019BF6: script_walk_right2(obj); return 1;
    case 0x019C30: script_exit2(obj); return 1;
    case 0x019C48: script_jump_back(obj); return 1;
    default: return 0;
    }
}
