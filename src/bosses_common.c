/* What the bosses' routines share, their jumps through state tables by +4. */
#include "game.h"

/* move.w $4(a5),d0 / movea.w table(pc,d0.w),a0 / adda.l #base,a0 / jmp (a0), a table of word
 * offsets from one base */
void BossState(uint16_t obj, uint32_t table, uint32_t base)
{
    int16_t state = (int16_t)rd16(obj + 4);
    call_object(base + (uint32_t)(int32_t)(int16_t)rom16(table + (uint32_t)(int32_t)state), obj);
}

/* move.w $4(a5),d0 / lea table(pc,d0.w),a0 / adda.w (a0),a0 / jmp (a0), each entry an offset
 * from itself */
void BossStateRel(uint16_t obj, uint32_t table)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)rd16(obj + 4);
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}
