/* The routines in $013ADE-$01C3F9, the objects' loops and spawns, collision, the player's
 * movement, states and drawing, its weapons and shots. Included from game.h, the comments'
 * format is game.h's. */
#pragma once

#define PLAYER_OBJ 0xA400u          /* the player's object */
#define SHOTS  0xBFC0u              /* the shots' slots, $60 bytes each, up to $C620 */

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

/* ---- the player (player.c) ---- */
void PlayerFrame(uint16_t obj);                                      /* $014F98 a5 */
void PlayerState(uint16_t obj);                                      /* $015052 a5 */
void PlayerFellOff(uint16_t obj);                                    /* (loc_150C2) */
void PlayerFallStart(uint16_t obj);                                  /* (loc_16AA8) */
void PlayerSparksOut(uint16_t obj);                                  /* (loc_16ACE) */
void PlayerInput(uint16_t obj);                                      /* $0199F4 a5 */
void PlayerScript(uint16_t obj);                                     /* $019A10 a5 */
void PlayerPad(uint16_t obj);                                        /* $016B04 a5 */
void PlayerFireButton(uint16_t obj);                                 /* $016B24 a5 */
void PlayerPriority(uint16_t obj);                                   /* $016B5C a5 */
void PlayerBlink(uint16_t obj);                                      /* $016C00 a5 */
void PlayerBox(uint16_t obj);                                        /* $016B74 a5 */
void PlayerCentre(uint16_t obj);                                     /* (loc_16BCE) */
void PlayerPalette(void);                                            /* $016C6E */
void PlayerAim(uint16_t obj);                                        /* $016D80 a5 */

/* ---- the input scripts (player_scripts.c) ---- */
void ScriptWalkTo1BF8(uint16_t obj);                                 /* $019A6C a5 */
void ScriptWalkTo12C0(uint16_t obj);                                 /* $019A90 a5 */
void ScriptWalkTo1640(uint16_t obj);                                 /* $019AB4 a5 */
void ScriptLand(uint16_t obj);                                       /* $019B14 a5 */
void ScriptWait(uint16_t obj);                                       /* $019B34 a5 */
void ScriptWalkRight(uint16_t obj);                                  /* $019B40 a5 */
void ScriptJump(uint16_t obj);                                       /* $019B80 a5 */
void ScriptExit(uint16_t obj);                                       /* $019BB0 a5 */
void ScriptCentreStart(uint16_t obj);                                /* $019C5E a5 */
void ScriptCentre(uint16_t obj);                                     /* $019C82 a5 */
void ScriptFlyInStart(uint16_t obj);                                 /* $019CA6 a5 */
void ScriptFlyIn(uint16_t obj);                                      /* $019CEC a5 */
void ScriptFlyInEnd(uint16_t obj);                                   /* $019D20 a5 */
void ScriptCountdown(uint16_t obj);                                  /* $019D42 a5 */
void ScriptState48(uint16_t obj);                                    /* $019D4E a5 */
void ScriptFire(uint16_t obj);                                       /* $019D5C a5 */
void ScriptFaceRight(uint16_t obj);                                  /* $019D64 a5 */
void ScriptFaceLeft(uint16_t obj);                                   /* $019D6C a5 */
void ScriptFireIfAction6(uint16_t obj);                              /* $019D72 a5 */
int ScriptMoveTo(uint16_t obj, uint16_t x);                          /* $019D82 a5, d0.w -> !Z */
int ScriptHidden(uint32_t at, uint16_t obj);                         /* (the table's targets past the code) */

/* ---- the player's movement helpers (player_move.c) ---- */
void PlayerSides(uint16_t obj);                                      /* $016CC8 a5 */
void PlayerSidesTall(uint16_t obj);                                  /* $016CD8 a5 */
void PlayerFloor(uint16_t obj);                                      /* $016CE8 a5 */
void PlayerFloorFalling(uint16_t obj);                               /* $016CFE a5 */
void PlayerCeiling(uint16_t obj);                                    /* $016D14 a5 */
void PlayerCeilingRising(uint16_t obj);                              /* $016D2A a5 */
void PlayerFloorOrCeiling(uint16_t obj);                             /* $016D40 a5 */
void PlayerSidesUp(uint16_t obj);                                    /* $016D60 a5 */
void PlayerFaceByPad(uint16_t obj);                                  /* $016C40 a5 */
int ShotSlot12(uint16_t *slot);                                      /* $016C62 -> Z, a0 */
void PlayerFaceAim(uint16_t obj);                                    /* $016DF6 a5 */
void PlayerAccelerate(uint16_t obj);                                 /* $016E34 a5 */
void PlayerSlow(uint16_t obj, uint32_t step);                        /* $016EAA a5, d1 */
void PlayerSlowDefault(uint16_t obj);                                /* $016EA4 a5 */
void PlayerAnimStep(uint16_t obj, uint16_t step);                    /* $0171D6 a5, d1.w */
void SpriteEntry(uint16_t *at, uint16_t *x);                         /* $017262 -> a1, d1.w */
void PlayerSprites(uint16_t obj, uint8_t dx, uint8_t dy, uint32_t *list, uint32_t *parts, uint16_t *out);   /* $0174A8 a5, d5.b, d6.b -> a1, a2, a3 */

/* ---- the weapons' state (player_weapons.c) ---- */
void WeaponsFrame(uint16_t obj);                                     /* $0178FE a5 */
void WeaponState(uint16_t obj);                                      /* $017952 a5 */
uint16_t WeaponInUse(uint16_t *slot);                                /* $01799A -> d0.w, a0 */
void WeaponClear(void);                                              /* $017B5E */
void WeaponSlotFromOrbit(void);                                      /* $017C4E */
void WeaponTake(void);                                               /* $017BFC */
void WeaponBack(void);                                               /* $017C1A */
void OrbitTurn(void);                                                /* $017AAC */
void WeaponChoiceOpen(uint16_t obj);                                 /* $0179C2 a5 */
void WeaponChoice(uint16_t obj);                                     /* $017B8A a5 */

/* ---- collision (player_collide.c) ---- */
void CollideFrame(void);                                             /* $013ADE */
void CollideLists(void);                                             /* $013B2A */
void ShotsHitTerrain(uint16_t shots);                                /* $013C50 a5 */
void ShotsHitTargets(uint16_t shots);                                /* $013CCA a5 */
void PlayerHitHostiles(void);                                        /* $013E9A */
void SpecialHitsTargets(void);                                       /* $01400C */
void StrikersHitTargets(void);                                       /* $014190 */
void CountKill(void);                                                /* $0144A6 */

/* ---- the terrain and the platforms (player_terrain.c) ---- */
uint16_t TerrainAt(uint16_t obj, uint16_t less, uint16_t *x, uint16_t *y, uint16_t *word);   /* $01459A a5, d7.w -> d2.w, d0.w, d1.w, d3.w */
uint16_t TerrainAtFrom(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word);   /* $01458A a5 -> d2.w, d0.w, d1.w, d3.w */
void TerrainDown(uint16_t obj);                                      /* $0146FC a5 */
void TerrainDownFalling(uint16_t obj);                               /* $014760 a5 */
void TerrainUp(uint16_t obj);                                        /* (loc_147D6, reached by jmp) */
void TerrainUpRising(uint16_t obj);                                  /* $01483A a5 */
void TerrainSides(uint16_t obj);                                     /* $014648 a5 */
void TerrainSidesTall(uint16_t obj);                                 /* $01468A a5 */
void TerrainSidesFar(uint16_t obj, int16_t far);                     /* (loc_14694, d6) */
uint16_t TileAt(uint16_t x, uint16_t y, uint16_t *word);             /* $0144F2 d0.w, d1.w -> d2.w, d3.w */
uint16_t TileUnder(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word);   /* $0144CC a5 -> d2.w, d0.w, d1.w, d3.w */
uint16_t TileNear(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word);    /* $0144EA a5 -> d2.w, d0.w, d1.w, d3.w */
uint16_t WallUnder(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word);   /* $0145F4 a5 -> d2.w, d0.w, d1.w, d3.w */
void AlignUp(uint16_t obj, uint16_t y);                              /* $014534 a5, d1.w */
void AlignDown(uint16_t obj, uint16_t y);                            /* $014548 a5, d1.w */
void PlatformLand(uint16_t obj, uint16_t p);                         /* $014304 a5, a2 */
void PlatformStand(uint16_t obj, uint16_t p);                        /* $014386 a5, a2 */
void PlatformUnder(uint16_t obj, uint16_t p);                        /* $014416 a5, a2 */
void PlatformContact(uint16_t obj, uint16_t p);                      /* $0142EC a5, a2 */
void PlatformsCheck(uint16_t obj);                                   /* $0142D8 a5 */

/* ---- the shots and their pieces (player_shots.c) ---- */
void DashTrail(uint16_t obj);                                        /* $017884 a5 */
void ShotFlipAnim(uint16_t obj);                                     /* $0178BC a5 */
void ShotUntilHit(uint16_t obj);                                     /* $0188EE a5 */
void ShotOrbit(uint16_t obj);                                        /* $018906 a5 */
void ShotKnock(uint16_t obj);                                        /* $01898E a5 */
void Spark(uint16_t obj);                                            /* $018A66 a5 */
void ShotTimed(uint16_t obj);                                        /* $018ACA a5 */
void ShotShrink(uint16_t obj);                                       /* $018B2A a5 */
void ShotGone(uint16_t obj);                                         /* $018C1E a5 */
void ShotRing(uint16_t obj);                                         /* $018C26 a5 */
void ShotBurst(uint16_t obj);                                        /* $018C52 a5 */
void ShotHoming(uint16_t obj);                                       /* $018D5E a5 */
void ShotShadow(uint16_t obj);                                       /* $018E92 a5 */
void ShotBack(uint16_t obj);                                         /* $018EE8 a5 */
void ShotScatter(uint16_t obj);                                      /* $018F06 a5 */
void ScatterPiece(uint16_t piece);                                   /* $018F58 a0 */
void ShotCarried(uint16_t obj);                                      /* $018FA6 a5 */
void ScatterPieceSlow(uint16_t piece);                               /* $019084 a0 */
void ThrowSpark(uint16_t obj);                                       /* $0190D2 a5 */
void SparkSlowing(uint16_t obj);                                     /* $019154 a5 */
void ShotCountdown(uint16_t obj);                                    /* $01917A a5 */
void PlayerAura(uint16_t obj);                                       /* $019188 a5 */
void ShotRise(uint16_t obj);                                         /* $019232 a5 */
void ClearShots(void);                                               /* $019244 */
void ClearShots16(void);                                             /* $01924C */
void ClearSlots(uint16_t slot, uint16_t count);                      /* $01925A a0, d7.w */
int FindSlotFrom(uint16_t count, uint16_t *slot);                    /* $01C042 d7.w -> Z, a0 */
int FindPieceSlot(uint16_t *slot);                                   /* $01C03C -> Z, a0 */

/* ---- the objects' shared helpers (player_utils.c) ---- */
int FreeSlot28(uint16_t *slot, uint16_t *type);                      /* $01C050 -> Z, a0, d0.w */
int FreeSlot20(uint16_t *slot, uint16_t *type);                      /* $01C0A4 -> Z, a0, d0.w */
int FreeSlot8(uint16_t *slot, uint16_t *type);                       /* $01C11C -> Z, a0, d0.w */
int FreeSlot4(uint16_t *slot, uint16_t *type);                       /* $01C144 -> Z, a0, d0.w */
int FreeSlot28Down(uint16_t *slot, uint16_t *type);                  /* $01C16A -> Z, a0, d0.w */
int FreeSlotC680(uint16_t *slot, uint16_t *type);                    /* $01C014 -> Z, a0, d0.w */
int FreeSlotDB20(uint16_t *slot, uint16_t *type);                    /* $01C028 -> Z, a0, d0.w */
int FreeOrSpareSlot(uint16_t *slot, uint16_t *type);                 /* $01C304 -> Z, a0, d0.w */
void ClearObjectsBut(uint16_t keep, uint16_t keep2);                 /* $01C288 d0.w, d1.w */
void ClearSlotAt(uint16_t slot);                                     /* $01C398 a0 */
void ClearStageObjects(void);                                        /* $01B746 */
void ObjectsHarmless(void);                                          /* $01B980 */
void ObjectsBoxes(uint32_t list);                                    /* $01B9A0 a1 */
uint16_t TableWord5A43E(uint16_t i);                                 /* $01B404 d0.w -> d0.w */
uint16_t PlayerDistance(uint16_t obj, uint16_t *dx, uint16_t *dy, uint32_t *one);   /* $01B410 a5 -> d0.w, d1.w, d2.w, d3 */
void ScaledSines(uint16_t scale, uint32_t dst, uint16_t obj);        /* $01B44C d0.w, a0, a5 */
void QueueDmaRam(uint16_t vram, uint32_t length, uint16_t reg, uint32_t src);   /* (loc_1B78C, d0, d4, d3, a0) */
void QueueTileStage(uint16_t vram, uint32_t length);                 /* $01B784 d0.w, d4 */
void PlayMusic(uint8_t id);                                          /* $01B8B8 d0.b */
void PlayStageMusic(void);                                           /* $01B8CA */

/* ---- called, not ported yet (test/stubs_player.c has their recorded stand-ins) ---- */
void sub_15134(uint16_t obj);
void sub_16210(uint16_t obj);
void sub_162A8(uint16_t obj);
void sub_19DAE(uint16_t obj);
void sub_2A614(uint16_t obj, uint32_t data);
void sub_2A616(uint16_t piece, uint32_t data);
void sub_2A67E(uint16_t obj, uint32_t data);
void sub_2A688(uint16_t piece, uint32_t data);
void sub_2A7A6(uint16_t piece);
void sub_2A7BE(uint16_t piece);
