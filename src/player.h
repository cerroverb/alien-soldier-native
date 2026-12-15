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
void ClearSlotsBut(uint16_t slot, uint16_t keep, uint16_t keep2, uint32_t fill, uint16_t count);   /* $01C290 a0, d0.w, d1.w, d3, d7.w */
void ClearSlotAt(uint16_t slot);                                     /* $01C398 a0 */
void ClearStageObjects(void);                                        /* $01B746 */
void ObjectsHarmless(void);                                          /* $01B980 */
void ObjectsBoxes(uint32_t list);                                    /* $01B9A0 a1 */
uint16_t TableWord5A43E(uint16_t i);                                 /* $01B404 d0.w -> d0.w */
uint16_t PlayerDistance(uint16_t obj, uint16_t *dx, uint16_t *dy, uint32_t *one);   /* $01B410 a5 -> d0.w, d1.w, d2.w, d3 */
void ScaledSines(uint16_t scale, uint32_t dst, uint16_t obj);        /* $01B44C d0.w, a0, a5 */
void QueueDmaRam(uint16_t vram, uint32_t length, uint16_t reg, uint32_t src);   /* $01B78C d0.w, d4, d3.w, a0 */
void QueueTileStage(uint16_t vram, uint32_t length);                 /* $01B784 d0.w, d4 */
void PlayMusic(uint8_t id);                                          /* $01B8B8 d0.b */
void PlayStageMusic(void);                                           /* $01B8CA */

/* ---- the player's states (player_states.c) ---- */
void PlayerInit(void);                                               /* $014F06 */
void PlayerFellOffScreen(uint16_t obj);                              /* $015134 a5 */
void PlayerFallingBack(uint16_t obj);                                /* $0151D0 a5 */
void PlayerStanding(uint16_t obj);                                   /* $01521E a5 */
void PlayerDashStart(uint16_t obj);                                  /* $0152CA a5 */
void PlayerDashStartAir(uint16_t obj);                               /* $015342 a5 */
int PlayerDashHeld(uint16_t obj);                                    /* $01539C a5 -> !Z */
void PlayerDashShield(uint16_t obj);                                 /* $0153BC a5 */
void PlayerCrouch(uint16_t obj);                                     /* $0153D4 a5 */
void PlayerCrouching(uint16_t obj);                                  /* $015408 a5 */
void PlayerStill(uint16_t obj);                                      /* $01548C a5 */
void PlayerLanding(uint16_t obj);                                    /* $015532 a5 */
int PlayerWeaponChoice(uint16_t obj);                                /* $0155B0 a5 -> !Z */
void PlayerChoosing(uint16_t obj);                                   /* $015610 a5 */
int PlayerFireModeToggle(uint16_t obj);                              /* $015632 a5 -> !Z */
void PlayerWalking(uint16_t obj);                                    /* $0156B8 a5 */
void PlayerWalkingFire(uint16_t obj);                                /* $015758 a5 */
void PlayerDashHold(uint16_t obj);                                   /* $01583A a5 */
void PlayerDash(uint16_t obj);                                       /* $0159E0 a5 */
int PlayerDashStep(uint16_t obj);                                    /* $015A9C a5 -> !Z */
void PlayerDashStop(uint16_t obj);                                   /* $015AF4 a5 */
void PlayerDashStopping(uint16_t obj);                               /* $015B20 a5 */
void PlayerDashFalling(uint16_t obj);                                /* $015B8C a5 */
int PlayerJumpCheck(uint16_t obj);                                   /* $015BB8 a5 -> !Z */
int PlayerJumpCheckCeiling(uint16_t obj);                            /* $015C20 a5 -> !Z */
void PlayerFallOff(uint16_t obj);                                    /* $015C34 a5 */
void PlayerFallOffCeiling(uint16_t obj);                             /* $015C72 a5 */
void PlayerDropStart(uint16_t obj);                                  /* $015CAC a5 */
void PlayerAirborne(uint16_t obj);                                   /* $015CE4 a5 */
uint32_t PlayerJumpBody(uint16_t obj);                               /* $015E40 a5 -> a1 */
uint32_t PlayerJumpLegs(uint16_t obj);                               /* $015E5E a5 -> a2 */
void PlayerLedge(uint16_t obj);                                      /* $015EB6 a5 */
void PlayerAirSteer(uint16_t obj);                                   /* $015F04 a5 */
void PlayerSpin(uint16_t obj);                                       /* $015FC4 a5 */
void PlayerFlying(uint16_t obj);                                     /* $01609A a5 */
int PlayerWeaponChoiceFlying(uint16_t obj);                          /* $01615C a5 -> !Z */
void PlayerChoosingFlying(uint16_t obj);                             /* $0161A6 a5 */
void PlayerGrabbed(uint16_t obj);                                    /* $016210 a5 */
void PlayerHeld(uint16_t obj);                                       /* $01624A a5 */
void PlayerKnockback(uint16_t obj);                                  /* $0162A8 a5 */
void PlayerKnockedBack(uint16_t obj);                                /* $01635A a5 */
void PlayerRecover(uint16_t obj);                                    /* $0163BE a5 */
void PlayerStandingCeiling(uint16_t obj);                            /* $016402 a5 */
void PlayerDashStartCeiling(uint16_t obj);                           /* $0164B0 a5 */
void PlayerCrouchCeiling(uint16_t obj);                              /* $0164FC a5 */
void PlayerCrouchingCeiling(uint16_t obj);                           /* $01652C a5 */
void PlayerStillCeiling(uint16_t obj);                               /* $0165C2 a5 */
void PlayerLandingCeiling(uint16_t obj);                             /* $016670 a5 */
int PlayerWeaponChoiceCeiling(uint16_t obj);                         /* $0166EA a5 -> !Z */
void PlayerChoosingCeiling(uint16_t obj);                            /* $01674A a5 */
void PlayerWalkingCeiling(uint16_t obj);                             /* $0167EE a5 */
void PlayerWalkingFireCeiling(uint16_t obj);                         /* $016890 a5 */
void PlayerFaceUpsideDown(uint16_t obj);                             /* $016902 a5 */
void PlayerToCeiling(uint16_t obj);                                  /* $016928 a5 */
void PlayerTurningOver(uint16_t obj);                                /* $01692C a5 */
void PlayerFlyInLeft(uint16_t obj);                                  /* $016942 a5 */
void PlayerFlyingIn(uint16_t obj);                                   /* $0169E0 a5 */
void PlayerAnimForward(uint16_t obj);                                /* $016A3E a5 */
void PlayerAnimBackward(uint16_t obj);                               /* $016A44 a5 */
void PlayerStandInStart(uint16_t obj);                               /* $016A4A a5 */
void PlayerStandIn(uint16_t obj);                                    /* $016A86 a5 */
void PlayerDashHurt(uint16_t obj);                                   /* $0173FA a5 */

/* ---- the player's looks (player_looks.c) ---- */
void LookIdle(uint16_t obj);                                         /* (loc_16EC8) */
void LookCrouch(uint16_t obj);                                       /* (loc_16EF2) */
void LookCrouchFlat(uint16_t obj);                                   /* (loc_16EF8) */
void LookWalk(uint16_t obj);                                         /* (loc_16F36) */
void LookWalkTimed(uint16_t obj);                                    /* the same, its instructions charged */
void LookFireBackwardsCeiling(uint16_t obj);                         /* $016FCC a5 */
void LookFireBackwards(uint16_t obj);                                /* $016FDC a5 */
uint32_t WalkFireStep(uint16_t obj, uint16_t *dy);                   /* $016FEC a5 -> a2, d6.w */
uint32_t WalkFireStepFast(uint16_t obj, uint16_t *dy);               /* $01717A a5 -> a2, d6.w */
void LookFireStandingCeiling(uint16_t obj);                          /* (loc_17052) */
void LookFireStanding(uint16_t obj);                                 /* (loc_17086) */
void LookFireCrouchingCeiling(uint16_t obj);                         /* (loc_170BA) */
void LookFireCrouching(uint16_t obj);                                /* (loc_170F6) */
void LookFireStillHeldCeiling(uint16_t obj);                         /* (loc_17132) */
void LookFireStillHeld(uint16_t obj);                                /* (loc_17146) */
void LookFireWalkingCeiling(uint16_t obj);                           /* (loc_1715A) */
void LookFireWalking(uint16_t obj);                                  /* (loc_1716A) */
void PlayerAnimFace(uint16_t obj, uint16_t step);                    /* (loc_171CA, d1.w) */
void LookFireAimed(uint16_t obj, uint32_t table, uint32_t offsets, uint8_t dx, uint8_t dy, uint32_t parts);   /* (loc_17274, loc_1727A, a0, a4, d5.b, d6.b, a2) */
void LookFireAimedTimed(uint16_t obj, uint32_t table, uint32_t offsets, uint8_t dx, uint8_t dy, uint32_t parts);   /* the same, its instructions charged */
void LookDashStart(uint16_t obj);                                    /* (loc_17334) */
void PlayerDust(uint16_t obj);                                       /* $017514 a5 */
uint16_t SpinSpark(uint16_t obj, uint16_t slot, uint16_t x, uint16_t shift, uint16_t angle);   /* $0176A0 a5, a0, d4.w, d5.w, d6.w -> a0 */
void SpinSparks(uint16_t obj);                                       /* (loc_17642) */
void DashTrailSpawn(uint16_t obj);                                   /* (loc_177B6) */

/* ---- the shots fired (player_fire.c) ---- */
void PlayerFire(uint16_t obj, uint32_t offsets);                     /* (loc_17ED8, a4) */
void PlayerFireTimed(uint16_t obj, uint32_t offsets, int timed);     /* the same, its instructions charged when timed */
void FireBuster(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot);   /* $017F42 a5, d1.w, d2.w, d6.w, a4 */
void BusterShotHit(uint16_t obj);                                    /* $018026 a5 */
void FireLancer(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot);   /* $0181BE a5, d1.w, d2.w, d6.w, a4 */
void LancerBolt(uint16_t obj, uint16_t x, uint16_t y, uint16_t angle, uint16_t *list);   /* $01823C a5, d1.w, d2.w, d6.w -> a3 */
void LancerBoltHit(uint16_t obj);                                    /* $01830E a5 */
void FireFlame(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot);    /* $018328 a5, d1.w, d2.w, d6.w, a4 */
void FireRanger(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot);   /* $0183FE a5, d1.w, d2.w, d6.w, a4 */
void FireForce(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot);    /* $018530 a5, d1.w, d2.w, d6.w, a4 */
void FireSword(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot);    /* $0186E2 a5, d1.w, d2.w, d6.w, a4 */

/* ---- the weapons' own states (player_weapons.c) ---- */
void WeaponBuster(uint16_t slot);                                    /* $017C56 a1 */
void WeaponLancer(uint16_t slot);                                    /* $017C7C a1 */
void WeaponFlame(uint16_t slot);                                     /* $017CB4 a1 */
void WeaponRanger(uint16_t slot);                                    /* $017D46 a1 */
void WeaponSword(uint16_t slot);                                     /* $017DFA a1 */
void WeaponForce(uint16_t slot);                                     /* $017E46 a1 */

/* ---- the scripted player of stage 19 (player_seven.c) ---- */
void SevenForceFrame(uint16_t obj);                                  /* $019DAE a5 */
void SevenState(uint16_t obj);                                       /* $019E06 a5 */
void SevenStanding(uint16_t obj);                                    /* $019E56 a5 */
int SevenWeaponChoice(uint16_t obj);                                 /* $019E9A a5 -> !Z */
void SevenChoosing(uint16_t obj);                                    /* $019EE4 a5 */
void SevenWalking(uint16_t obj);                                     /* $019F36 a5 */
int SevenDashCheck(uint16_t obj);                                    /* $019F70 a5 -> !Z */
void SevenDash(uint16_t obj);                                        /* $01A01C a5 */
void SevenDashStep(uint16_t obj);                                    /* $01A06A a5 */
void SevenDashStart(uint16_t obj);                                   /* $01A0BA a5 */
void SevenHit(uint16_t obj);                                         /* $01A0C8 a5 */
void SevenKnocked(uint16_t obj);                                     /* $01A122 a5 */
void SevenSteer(uint16_t obj);                                       /* $01A152 a5 */
void SevenHalfSpeeds(uint16_t obj);                                  /* $01A1F2 a5 */
