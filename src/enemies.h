/* The routines in $02B6D4-$03D0AD, the enemies' objects, the pickups and the explosions, the
 * first bosses' parts. Included from game.h, the comments' format is game.h's. */
#pragma once

/* an object's field, the object's RAM offset plus the field's */
#define O(obj, off) ((uint16_t)((obj) + (off)))

/* ---- mines, pickups and explosions (enemies_pickups.c) ---- */
void MineBob(uint16_t obj);                                          /* $02B6D4 a5 */
void MineHover(uint16_t obj);                                        /* $02B77C a5 */
void SpawnMineThrown(uint16_t obj, uint16_t dx, uint16_t dy);        /* $02B80C a5, d5.w, d6.w */
void MineThrown(uint16_t obj);                                       /* $02B88A a5 */
void SpawnBombFalling(uint16_t obj, uint16_t dx, uint16_t dy, uint32_t speed);   /* $02B8E0 a5, d5.w, d6.w, d7 */
void BombFalling(uint16_t obj);                                      /* $02B93E a5 */
void MineDropper(uint16_t obj);                                      /* $02B9C4 a5 */
void MineDropped(uint16_t obj);                                      /* $02BA5E a5 */
void MineKnocked(uint16_t obj);                                      /* (loc_30ABA, reached by jmp) */
void DamageByDifficulty(uint16_t obj);                               /* $030B0E a5 */
void HealthUpInit(uint16_t obj);                                     /* $02BAB4 a5 */
void HealthUp(uint16_t obj);                                         /* $02BB4C a5 */
void FreezeSound1B(uint16_t obj);                                    /* $02BB5A a5 */
void FreezeSound1C(uint16_t obj);                                    /* $02BB70 a5 */
void WeaponItemInit(uint16_t obj);                                   /* $02BB86 a5 */
void WeaponItem(uint16_t obj);                                       /* $02BCEE a5 */
void DropHealthHere(uint16_t obj);                                   /* $02BCFE a5 */
void DropHealthSmall(uint16_t slot);                                 /* $02BD00 a0 */
void DropHealthBig(uint16_t slot);                                   /* $02BD10 a0 */
void DropHealthBigAt(uint16_t slot);                                 /* $02BD18 a0 */
void DropHealthMaybeHere(uint16_t obj, uint16_t mask);               /* $02BD1E a5, d0.w */
void DropHealthMaybe(uint16_t slot, uint16_t mask);                  /* $02BD20 a0, d0.w */
void HealthPickup(uint16_t obj);                                     /* $02BDB0 a5 */
void ExplosionRing8(uint16_t obj, uint16_t speed, uint16_t angle);   /* $02BE56 a5, d1.w, d2.w */
void ExplosionRing(uint16_t obj, uint16_t shift, uint16_t speed, uint16_t angle, uint32_t art);   /* $02BE60 a5, d0.w, d1.w, d2.w, a1 */
void SpawnExplosionUp(uint16_t obj);                                 /* $02BEBC a5 */
void SpawnExplosionBurst(uint16_t obj);                              /* $02BEF0 a5 */
void ExplosionUp(uint16_t obj);                                      /* $02BF58 a5 */
void ExplosionUpRise(uint16_t obj);                                  /* $02BFA6 a5 */
void ExplosionUpToPlayer(uint16_t obj);                              /* $02BFC0 a5 */
void ExplosionUpAim(uint16_t obj);                                   /* $02BFD0 a5 */
void ExplosionUpFall(uint16_t obj);                                  /* $02BFFE a5 */
void ExplosionUpZigzag(uint16_t obj);                                /* $02C008 a5 */
void ExplosionUpZigzagStart(uint16_t obj);                           /* $02C01A a5 */
void ExplosionUpZigzagTurn(uint16_t obj);                            /* $02C024 a5 */
void ExplosionUpZigzagWait(uint16_t obj);                            /* $02C058 a5 */
void ExplosionUpTrail(uint16_t obj);                                 /* $02C07A a5 */
void ExplosionUpPuff(uint16_t obj);                                  /* $02C08C a5 */
void ExplosionUpPuffWait(uint16_t obj);                              /* $02C0BC a5 */
void ObjectDone(uint16_t obj);                                       /* $02C0D6 a5 */
void ExplosionBurst(uint16_t obj);                                   /* $02C0DE a5 */
void ExplosionBurstScatter(uint16_t obj);                            /* $02C100 a5 */
void ExplosionBurstPuff(uint16_t obj);                               /* $02C112 a5 */
void ExplosionBurstPuffWait(uint16_t obj);                           /* $02C15E a5 */
void ExplosionBurstRings3(uint16_t obj);                             /* $02C17A a5 */
void ExplosionBurstRings2(uint16_t obj);                             /* $02C1D6 a5 */
void ExplosionBurstRing(uint16_t obj);                               /* $02C224 a5 */

/* ---- called, not ported yet (test/stubs_enemies.c has their recorded stand-ins) ---- */
void sub_2A2A2(uint16_t obj);
void sub_2A32A(uint16_t obj);
void sub_2A79C(uint16_t obj);
