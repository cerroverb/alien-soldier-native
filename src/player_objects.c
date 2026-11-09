/* The objects' loops, each slot's routine from the object routines' table at $5DC (by its type),
 * then the slot freed when its routine asked (bit 4 of +2) or, for one bound to the screen
 * (bit 1), when it is off it, else it joins the draw list. The objects come into the stage from
 * a list of spawns ordered by x, read as the camera goes right. */
#include "game.h"

#define OBJECT_ROUTINES 0x0005DCu    /* a long per type (a type is a multiple of 4) */
#define OBJECTS         0xC620u      /* the stage's objects, up to $DCA0 */
#define OBJECTS_END     0xDCA0u
#define SPAWN_END       0x0Cu        /* a spawn list entry's size */

/* the object's routine, jsr through the table (movea.w sign-extends the type) */
static void run_type(uint16_t obj, uint16_t type)
{
    call_object(bus_rd32((uint32_t)(int16_t)type + OBJECT_ROUTINES), obj);
}

/* after the routine, freed (bit 4), or freed off the screen (bit 1, x - left beyond width,
 * y - $40 beyond $130), or listed to be drawn */
static void keep_or_free(uint16_t obj, uint16_t left, uint16_t width)
{
    if (!bit8((uint16_t)(obj + 2), 4)) {
        if (!bit8((uint16_t)(obj + 2), 1)) goto draw;
        if ((uint16_t)(rd16((uint16_t)(obj + 0x10)) - left) <= width
            && (uint16_t)(rd16((uint16_t)(obj + 0x14)) - 0x40) <= 0x130) goto draw;
    }
    DeleteObject(obj);
    return;
draw:;
    uint16_t at = rd16(v_drawCursor);
    wr16(at, obj);
    wr16(v_drawCursor, (uint16_t)(at + 2));
}

/* $019992. The shots' slots, $BFC0 to $C620 (none while v_paletteOff's bit 7 is set). */
void RunShots(void)
{
    if ((int8_t)rd8(v_paletteOff) < 0) return;
    cpu_charge(804);                                      /* a frame that runs (the oracle, 272 + 5,629 master clocks, 832 a shot) */
    for (uint16_t obj = SHOTS; obj < OBJECTS; obj = (uint16_t)(obj + 0x60)) {
        uint16_t type = rd16(obj);
        if (!type) continue;
        cpu_charge(119);
        run_type(obj, type);
        keep_or_free(obj, 0x70, 0x160);
    }
}

/* $01A280. The spawns the camera reached, then the objects ($808C counts down to -1 on the
 * way). */
void ObjectsFrame(void)
{
    if ((int8_t)rd8(v_paletteOff) < 0) return;
    if ((int16_t)rd16(v_spawnDelay) >= 0) wr16(v_spawnDelay, (uint16_t)(rd16(v_spawnDelay) - 1));
    SpawnObjects();
    RunObjects();
}

/* $01A29C. The objects' slots, $C620 to $DCA0, type $10's routine is not run here, but its slot
 * is kept or freed as the others'. */
void RunObjects(void)
{
    /* charged by instruction (the 68000's times, the routines' jsr (a0) 16, DeleteObject's bsr.w
     * 18, their time theirs), the fit was 20,414 master clocks and 877 an object */
    uint32_t c = 8;
    for (uint16_t obj = OBJECTS; obj < OBJECTS_END; obj = (uint16_t)(obj + 0x60)) {
        uint16_t type = rd16(obj);
        c += 8 + 8 + 10 + ((uint16_t)(obj + 0x60) < OBJECTS_END ? 10 : 8);   /* move.w, lea, cmpa.w, bcs.s */
        if (!type) { c += 10; continue; }
        c += 8 + 8;
        if (type != 0x10) { c += 8 + 4 + 16 + 16; run_type(obj, type); } else c += 10;
        c += 16;
        if (bit8((uint16_t)(obj + 2), 4)) c += 10 + 18 + 10;
        else {
            c += 8 + 16;
            if (!bit8((uint16_t)(obj + 2), 1)) c += 10 + 12 + 8 + 12;
            else {
                c += 8 + 12 + 8 + 8;
                if ((uint16_t)(rd16((uint16_t)(obj + 0x10)) - 0x60) > 0x180) c += 10 + 18 + 10;
                else {
                    c += 8 + 12 + 8 + 8;
                    c += (uint16_t)(rd16((uint16_t)(obj + 0x14)) - 0x40) <= 0x130 ? 10 + 12 + 8 + 12 : 8 + 18 + 10;
                }
            }
        }
        keep_or_free(obj, 0x60, 0x180);
    }
    cpu_charge_insn(c + 16);
}

/* $01A2FA. Every spawn whose x is at most the camera's + $140, from the list's cursor
 * (v_spawnList, none while it is negative or v_camDX is). */
void SpawnObjects(void)
{
    /* charged by instruction (the 68000's times, SpawnObject's time its own), 42 with no list,
     * 62 moving back, else 118 and 72 a spawn, the median was 118 */
    uint32_t entry = rd32(v_spawnList);
    if ((int32_t)entry < 0) { cpu_charge_insn(16 + 10 + 16); return; }
    if ((int16_t)rd16(v_camDX) < 0) { cpu_charge_insn(16 + 8 + 12 + 10 + 16); return; }
    cpu_charge_insn(16 + 8 + 12 + 8 + 4);
    while ((int16_t)(rd16(v_camX) + 0x140) >= (int16_t)bus_rd16(entry)) {
        cpu_charge_insn(12 + 8 + 8 + 8 + 18);
        SpawnObject(entry);
        cpu_charge_insn(8 + 10);
        entry += SPAWN_END;
    }
    cpu_charge_insn(12 + 8 + 8 + 10 + 16 + 16);
    wr32(v_spawnList, entry);
}

/* $01A324. One spawn, x, y (words), the type (bit 0, hard only, bit 1, not on the hardest),
 * +$5E's word, then the first and the end slot to look in. A free slot there, else one whose
 * object may give way (bit 6 of +3), none, nothing. The slot is cleared before the difficulty
 * is looked at. */
void SpawnObject(uint32_t entry)
{
    uint16_t slot = bus_rd16(entry + 8);
    uint32_t end = (uint32_t)(int16_t)bus_rd16(entry + 0xA);
    if (!FindFreeSlot(end, &slot)) {
        slot = bus_rd16(entry + 8);
        if (!FindSpareSlot(end, &slot)) return;
    }
    DeleteObject(slot);
    uint16_t type = bus_rd16(entry + 4);
    if (type & 1) {
        type &= (uint16_t)~1;
        if (!rd16(v_difficulty)) return;
    } else if (type & 2) {
        type &= (uint16_t)~2;
        if (rd16(v_difficulty)) return;
    }
    wr16(slot, type);
    wr16((uint16_t)(slot + 0x5E), bus_rd16(entry + 6));
    wr16((uint16_t)(slot + 0x10), (uint16_t)(bus_rd16(entry) - rd16(v_camX) + 0x80));
    wr16((uint16_t)(slot + 0x12), 0);
    wr16((uint16_t)(slot + 0x14), (uint16_t)(bus_rd16(entry + 2) + rd16(v_camY)));
    wr16((uint16_t)(slot + 0x16), 0);
}

/* $01A38A. The first free slot from *slot (a sign-extended word, as end is) below end, 1 and
 * *slot that slot, or 0 and *slot at or past end. */
int FindFreeSlot(uint32_t end, uint16_t *slot)
{
    /* (its loop branches back to its entry, its cost, 40, is a pass's, the rest charged here) */
    uint32_t a = (uint32_t)(int16_t)*slot;
    for (int pass = 0;; pass++) {
        if (pass) cpu_charge(40);
        if (!rd16((uint16_t)a)) { *slot = (uint16_t)a; return 1; }
        a += 0x60;
        if (a >= end) break;
    }
    *slot = (uint16_t)a;
    return 0;
}

/* $01A39C. The first slot from *slot below end whose object may give way (bit 6 of +3). */
int FindSpareSlot(uint32_t end, uint16_t *slot)
{
    /* (its loop branches back to its entry, its cost, 48, is a pass's, the rest charged here) */
    uint32_t a = (uint32_t)(int16_t)*slot;
    for (int pass = 0;; pass++) {
        if (pass) cpu_charge(48);
        if (bit8((uint16_t)(a + 3), 6)) { *slot = (uint16_t)a; return 1; }
        a += 0x60;
        if (a >= end) break;
    }
    *slot = (uint16_t)a;
    return 0;
}

/* $01A3B0. The object's slot cleared. */
void DeleteObject(uint16_t obj)
{
    ClearSlot(obj);
}

/* $01A3B2. $60 bytes cleared, the next slot (d0 is left 0). */
uint16_t ClearSlot(uint16_t slot)
{
    for (int i = 0; i < 0x60; i += 4) wr32((uint16_t)(slot + i), 0);
    return (uint16_t)(slot + 0x60);
}
