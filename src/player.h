/* The routines in $013ADE-$01C3F9, the objects' loops and spawns, collision, the player's
 * movement, states and drawing, its weapons and shots. Included from game.h, the comments'
 * format is game.h's. */
#pragma once

/* ---- the objects' loops, their spawns from the stage's list (player_objects.c) ---- */
void RunShots(void);                                                 /* $019992 */
void ObjectsFrame(void);                                             /* $01A280 */
void RunObjects(void);                                               /* $01A29C */
void SpawnObjects(void);                                             /* $01A2FA */
void SpawnObject(uint32_t entry);                                    /* $01A324 a4 */
int FindFreeSlot(uint32_t end, uint16_t *slot);                      /* $01A38A a0 -> Z, a5 */
int FindSpareSlot(uint32_t end, uint16_t *slot);                     /* $01A39C a0 -> !Z, a5 */
void DeleteObject(uint16_t obj);                                     /* $01A3B0 a5 */
uint16_t ClearSlot(uint16_t slot);                                   /* $01A3B2 a0 -> a0 */
