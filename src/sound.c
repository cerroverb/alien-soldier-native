/* The 68k's side of the sound, the requests the game queues, and the driver's call each frame.
 * Treasure's engine, as in Gunstar Heroes (gunstars' src/sound.c). */
#include "game.h"

/* $000BD4. Each vertical blank, a sound the game asked for after a delay goes into the queue
 * (v_soundNext, after v_soundDelay frames), then the driver runs, unless it is still running
 * from the vertical blank this one interrupted (v_soundBusy). */
void UpdateSound(void)
{
    uint16_t delay = rd16(v_soundDelay);
    if (delay) wr16(v_soundDelay, (uint16_t)(delay - 1));
    else {
        uint8_t id = rd8(v_soundNext);
        if (id && QueueSound(id)) wr8(v_soundNext, 0);
    }
    if (rd8(v_soundBusy)) return;
    wr8(v_soundBusy, 1);
    SoundDriver();
    wr8(v_soundBusy, 0);
}

/* $0034EE. A sound into the first free slot of the queue (one holding the same sound counts as
 * free), 0 when the four are taken. */
int QueueSound(uint8_t id)
{
    for (int i = 0; i < 4; i++) {
        uint8_t slot = rd8((uint16_t)(v_soundQueue + i));
        if (!(slot & 0x80) || slot == id) {
            wr8((uint16_t)(v_soundQueue + i), id);
            return id != 0;
        }
    }
    return 0;
}

/* $0034DA. QueueSound, unless bit 1 of $FFFF39 is set (then Z clear, as btst left it). */
int QueueSoundUnless1(uint8_t id)
{
    if (rd8(0xFF39) & 0x02) return 1;
    return QueueSound(id);
}

/* $0034E4. QueueSound, unless bit 2 of $FFFF39 is set. */
int QueueSoundUnless2(uint8_t id)
{
    if (rd8(0xFF39) & 0x04) return 1;
    return QueueSound(id);
}
