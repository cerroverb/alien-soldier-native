/* The demos' playback, run at the start of each game frame (GameFrame), while a demo plays, the
 * pads read from a recorded list of (buttons, frames) runs instead of the controller, Start or
 * the list's end goes back to the title. Alien Soldier's own code. */
#include "game.h"

#define DEMO_INPUTS 0x023E9Eu            /* the four demos' input lists (longs) */
#define DEMO_STAGES 0x023E96u            /* the four demos' stages (words, v_stage's) */
#define RECORD_RAM 0xFFFC0000u           /* where a recording goes (work RAM from its start) */

/* $023E82. The input list of demo `i` (the demo's number times 4), or the recording buffer
 * while recording. */
uint32_t DemoList(uint16_t i)
{
    if (rd16(v_demoRecord)) return RECORD_RAM;
    return rom32(DEMO_INPUTS + (uint32_t)(int16_t)i);
}

/* $023E16. The next frame's input, the current run's pads into v_demoPads, and the next run
 * once its frames are over. Recording, the pads' state appended to the buffer when it changes
 * (the frames of the last state counted). */
void DemoNextInput(void)
{
    if (!rd16(v_demoRecord)) {
        wr16(v_demoPads, rd16(v_demoInput));
        wr16(v_demoRun, (uint16_t)(rd16(v_demoRun) - 1));
        if (rd16(v_demoRun)) return;
        uint32_t list = rd32(v_demoList);
        wr16(v_demoInput, bus_rd16(list));
        wr16(v_demoRun, bus_rd16(list + 2));
        wr32(v_demoList, list + 4);
        return;
    }
    uint16_t pads = (uint16_t)(rd8(v_padHeld) << 8 | rd8(v_padPressed));
    if (pads == rd16(v_demoInput)) {
        wr16(v_demoRun, (uint16_t)(rd16(v_demoRun) + 1));
        return;
    }
    uint32_t at = RECORD_RAM + (uint32_t)(int16_t)rd16(v_demoRecordAt);
    bus_wr16(at, rd16(v_demoRun));
    bus_wr16(at + 2, pads);
    wr8(v_demoInput, rd8(v_padHeld));
    wr8((uint16_t)(v_demoInput + 1), rd8(v_padPressed));
    wr16(v_demoRun, 1);
    wr16(v_demoRecordAt, (uint16_t)(rd16(v_demoRecordAt) + 4));
}

/* $023CBA. Each frame while v_demoMode is set. The first frame sets the demo up, the random
 * seed and the counters cleared, the difficulty, the sound and the controls saved and set to
 * the demo's, the demo's stage and its input list, $1000 frames. Then each frame the recorded
 * pads replace the controller's, until Start (when no job list runs) or the frames are over
 * then the title (mode $14) again, the saved settings back, the next demo's turn, the palette
 * black, the display and the H-interrupt off. */
void DemoFrame(void)
{
    if (!rd16(v_demoMode)) return;
    wr16(v_demoRecord, 0);
    if (!rd16(v_demoState)) {
        wr32(v_random, 0x8522BD7A);
        wr16(v_vblankCount, 0);
        wr16(v_gameFrames, 0);
        wr16(v_savedDifficulty, rd16(v_difficulty));
        wr16(v_savedSoundOff, rd16(v_soundSettings));
        wr8(v_savedControls, rd8(v_controls));
        wr16(v_difficulty, 2);
        wr16(v_soundSettings, 0);
        wr8(v_controls, 0);
        wr16(v_demoInput, 0);
        uint16_t i = rd16(v_demoIndex) & 6;
        wr16(v_demoStage, rom16(DEMO_STAGES + i));
        uint32_t list = DemoList((uint16_t)(i << 1));
        wr16(v_demoRun, bus_rd16(list));
        wr32(v_demoList, list + 2);
        wr16(v_demoTimer, 0x1000);
        wr16(v_demoState, (uint16_t)(rd16(v_demoState) + 4));
        if (rd16(v_demoRecord)) {
            wr16(v_demoRecordAt, 0);
            wr16(v_demoRun, 0);
        }
        return;
    }
    if ((int16_t)rd16(v_jobKind) < 0 || !(rd8(v_padPressed) & 0x80)) {
        if (rd16(v_demoTimer)) {
            if (rd16(v_demoTimer) == 0x80) wr8(v_soundCountdown, 1);
            DemoNextInput();
            if (!rd16(v_demoRecord)) {
                wr8(v_padHeld, rd8(v_demoPads));
                wr8(v_padPressed, rd8((uint16_t)(v_demoPads + 1)));
            }
            wr16(v_demoTimer, (uint16_t)(rd16(v_demoTimer) - 1));
            return;
        }
    }
    wr8(v_soundPause, 0);
    wr16(v_mode, 0x14);
    wr16(v_modeState, 0);
    wr16(v_demoMode, 0);
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr16(v_difficulty, rd16(v_savedDifficulty));
    wr16(v_soundSettings, rd16(v_savedSoundOff));
    wr8(v_controls, rd8(v_savedControls));
    wr16(v_demoIndex, (uint16_t)(rd16(v_demoIndex) + 2));
    wr16(v_demoIndex, rd16(v_demoIndex) & 6);
    wr8(v_soundQueue, 4);
    for (uint16_t a = v_palette; a < v_palette + 0x100; a += 4) wr32(a, 0);
    clr8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0);
    vdp_ctrl16(rd16((uint16_t)(v_vdpRegs + 2)));
    wr8((uint16_t)(v_vdpRegs + 0x25), 0);
    vdp_ctrl16(rd16((uint16_t)(v_vdpRegs + 0x24)));
    wr8((uint16_t)(v_vdpRegs + 0x0F), 0x10);
    vdp_ctrl16(rd16((uint16_t)(v_vdpRegs + 0x0E)));
    wr8((uint16_t)(v_vdpRegs + 1), (uint8_t)(rd8((uint16_t)(v_vdpRegs + 1)) & 0xEF));
    vdp_ctrl16(rd16(v_vdpRegs));
}
