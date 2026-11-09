/* The routines in $02B6D4-$03D0AD (and the flail boss's to $3A2E6), the enemies' objects, the pickups and the explosions, the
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

/* ---- the walking soldiers, the mine thrower, the debris (enemies_walkers.c) ---- */
void DebrisSpawn(uint16_t slot, uint16_t time, uint16_t w, uint16_t h);   /* $02C256 a0, d0.w, d1.w, d2.w */
void Debris(uint16_t obj);                                           /* $02C280 a5 */
void DebrisWait(uint16_t obj);                                       /* $02C2A0 a5 */
void DebrisPuff(uint16_t obj);                                       /* $02C2AC a5 */
void DebrisPuffWait(uint16_t obj);                                   /* $02C32C a5 */
void WalkerSpawner(void);                                            /* $02C33A */
void WalkerSpawnerStart(void);                                       /* $02C360 */
void WalkerSpawnerWait(void);                                        /* $02C36A */
void WalkerSpawnDelay(void);                                         /* $02C3BC */
uint16_t WalkerSpawnX(void);                                         /* $02C3CE -> d0.w */
int WalkerSlot(uint16_t *slot);                                      /* $02C3F8 -> Z, a0 */
int GroundSpot(uint16_t x, uint16_t y, uint16_t *y_found);           /* $02C41C d0.w, d1.w -> Z, d5.w */
uint16_t MapIndex(uint16_t x, uint16_t y, uint16_t off, uint16_t *row);   /* $02C4A2 d2.w, d1.w, d7.w -> d2.w, d4.w */
void WalkerInit(uint16_t obj, uint16_t kind);                        /* $02C4DC a5, d0.w */
void WalkerAccelerate(uint16_t obj);                                 /* $02C564 a5 */
void WalkerSlow(uint16_t obj);                                       /* $02C5B4 a5 */
void WalkerHit(uint16_t obj);                                        /* $02C622 a5 */
void WalkerFall(uint16_t obj);                                       /* $02C666 a5 */
void Walker(uint16_t obj);                                           /* $02C6A8 a5 */
void WalkerArt(uint16_t obj);                                        /* (loc_2C53C) */
void WalkerState(uint16_t obj);                                      /* $02C6FE a5 */
void WalkerStart(uint16_t obj);                                      /* $02C71E a5 */
void WalkerWalk(uint16_t obj);                                       /* $02C74A a5 */
void WalkerRun(uint16_t obj);                                        /* $02C7C6 a5 */
void WalkerAir(uint16_t obj);                                        /* $02C850 a5 */
void WalkerLand(uint16_t obj);                                       /* $02C886 a5 */
void WalkerFireStart(uint16_t obj);                                  /* (loc_2C8A0) */
void WalkerFire(uint16_t obj);                                       /* $02C8B2 a5 */
void WalkerArrive(uint16_t obj);                                     /* $02C8E4 a5 */
void WalkerArriveState(uint16_t obj);                                /* $02C8EA a5 */
void WalkerArriveStart(uint16_t obj);                                /* $02C902 a5 */
void WalkerArriveWait(uint16_t obj);                                 /* $02C928 a5 */
void ThrowerInit(uint16_t obj);                                      /* $02C93A a5 */
void Thrower(uint16_t obj);                                          /* $02C990 a5 */
void ThrowerState(uint16_t obj);                                     /* $02C9B4 a5 */
void ThrowerStart(uint16_t obj);                                     /* $02C9D0 a5 */
void ThrowerWait(uint16_t obj);                                      /* $02C9EA a5 */
void ThrowerRise(uint16_t obj);                                      /* $02CA02 a5 */
void ThrowerThrow(uint16_t obj);                                     /* $02CA1A a5 */
void TrooperInit(uint16_t obj);                                      /* $02CA40 a5 */
void TrooperArt(uint16_t obj);                                       /* (loc_2CA7C) */
void TrooperRun(uint16_t obj);                                       /* $02CAB8 a5 */
void TrooperSlow(uint16_t obj);                                      /* $02CAD4 a5 */
uint16_t TrooperAim(uint16_t obj, uint16_t *dx, uint16_t *dy);       /* $02CB0A a5 -> d2.w, d3.w, d4.w */
uint16_t FacePlayer(uint16_t obj);                                   /* $02CF18 a5 -> d0.w */
void SpeedFacing(uint16_t obj);                                      /* $02CF32 a5 */
int FallGravity(uint16_t obj);                                       /* $02CF40 a5 -> N */
void TerrainSidesDown(uint16_t obj);                                 /* $02CF64 a5 */

/* ---- the troopers (enemies_troopers.c) ---- */
void TrooperHit(uint16_t obj);                                       /* (loc_2CB86) */
void TrooperFall(uint16_t obj);                                      /* $02CBC6 a5 */
void Bomber(uint16_t obj);                                           /* $02CBF8 a5 */
void BomberState(uint16_t obj);                                      /* $02CC12 a5 */
void BomberStart(uint16_t obj);                                      /* $02CC34 a5 */
void BomberStand(uint16_t obj);                                      /* $02CC54 a5 */
void BomberRun(uint16_t obj);                                        /* $02CC9C a5 */
void BomberAir(uint16_t obj);                                        /* $02CCEE a5 */
void BomberThrow(uint16_t obj);                                      /* $02CD54 a5 */
void BomberHit(uint16_t obj);                                        /* $02CDA8 a5 */
void BomberFall(uint16_t obj);                                       /* $02CDE2 a5 */
void Gunner(uint16_t obj);                                           /* $02CE1C a5 */
void GunnerState(uint16_t obj);                                      /* $02CE34 a5 */
void GunnerStart(uint16_t obj);                                      /* $02CE4E a5 */
void GunnerWait(uint16_t obj);                                       /* $02CE72 a5 */
void GunnerFire(uint16_t obj);                                       /* $02CE96 a5 */
void Sentry(uint16_t obj);                                           /* $02CECA a5 */
void SentryState(uint16_t obj);                                      /* $02CEDE a5 */
void SentryStart(uint16_t obj);                                      /* $02CEF6 a5 */
void SentryWait(uint16_t obj);                                       /* $02CF04 a5 */
void BlinkEveryOther(uint16_t obj);                                  /* $02CF70 a5 */
void FlipperInit(uint16_t obj, uint16_t kind);                       /* $02CF8A a5, d0.w */
void Flipper(uint16_t obj);                                          /* $02D020 a5 */
void FlipperState(uint16_t obj);                                     /* $02D046 a5 */
void FlipperStart(uint16_t obj);                                     /* $02D064 a5 */
void FlipperStand(uint16_t obj);                                     /* $02D07A a5 */
void FlipperFly(uint16_t obj);                                       /* $02D0B2 a5 */
void FlipperTurn(uint16_t obj);                                      /* $02D120 a5 */
void FlipperTurned(uint16_t obj);                                    /* $02D138 a5 */
void FlipperWalk(uint16_t obj);                                      /* $02D156 a5 */
void FlipperStop(uint16_t obj);                                      /* $02D172 a5 */
void FlipperFall(uint16_t obj);                                      /* $02D1AC a5 */
void PuffArt(uint16_t slot);                                         /* $02D258 a0 */

/* ---- the flies (enemies_flies.c) ---- */
void PuffBurst(uint16_t obj);                                        /* (loc_2A5B6, reached by jmp) */
void FlyInit(uint16_t obj, uint16_t kind);                           /* $02D27C a5, d0.w */
void FlyHeading(uint16_t obj);                                       /* $02D2F0 a5 */
void FlyMove(uint16_t obj, uint16_t rx, uint16_t ry);                /* $02D386 a5, d2.w, d3.w */
void FlyCircler(uint16_t obj);                                       /* $02D3E8 a5 */
void FlyCirclerState(uint16_t obj);                                  /* $02D418 a5 */
void FlyCirclerStart(uint16_t obj);                                  /* $02D432 a5 */
void FlyCirclerWait(uint16_t obj);                                   /* $02D446 a5 */
void FlyHome(uint16_t obj);                                          /* $02D474 a5 */
void FlyCirclerCircle(uint16_t obj);                                 /* $02D55E a5 */
void FlyCirclerLeave(uint16_t obj);                                  /* $02D5F0 a5 */
void FlyEnd(uint16_t obj);                                           /* $02D640 a5 */
void FlyLooper(uint16_t obj);                                        /* $02D66C a5 */
void FlyLooperState(uint16_t obj);                                   /* $02D69C a5 */
void FlyLooperStart(uint16_t obj);                                   /* $02D6B2 a5 */
void FlyLooperLoop(uint16_t obj);                                    /* $02D6E8 a5 */
void FlyDiver(uint16_t obj);                                         /* $02D77E a5 */
void FlyDiverState(uint16_t obj);                                    /* $02D7AE a5 */
void FlyDiverStart(uint16_t obj);                                    /* $02D7C8 a5 */
void FlyDiverFall(uint16_t obj);                                     /* $02D802 a5 */
void FlyDiverStop(uint16_t obj);                                     /* $02D834 a5 */
void FlyDiverTurn(uint16_t obj);                                     /* $02D844 a5 */
void FlyDiverAway(uint16_t obj);                                     /* $02D874 a5 */
void FlyDiverFollow(uint16_t obj);                                   /* $02D886 a5 */
void FlyLauncher(uint16_t obj);                                      /* $02D8E8 a5 */
void FlyLauncherStart(uint16_t obj);                                 /* $02D8FC a5 */
void FlyLauncherWait(uint16_t obj);                                  /* $02D91A a5 */
void FlyLauncherKeep(uint16_t obj);                                  /* $02D92A a5 */
void FlyLauncherSend(uint16_t obj);                                  /* $02D954 a5 */
void SpawnFlyDiver(uint16_t slot, uint16_t x);                       /* $02D9BA a0, d0.w */
void FlyChain(uint16_t obj);                                         /* $02D9D0 a5 */
void FlyChainSend(uint16_t obj);                                     /* $02D9E0 a5 */
void FlyChainWait(uint16_t obj);                                     /* $02DA1A a5 */

/* ---- the birds (enemies_birds.c) ---- */

void BirdInit(uint16_t obj, uint16_t kind);                          /* $02DA3A a5, d0.w */
void BirdArt(uint16_t obj);                                          /* $02DA8C a5 */
void BirdFace(uint16_t obj);                                         /* $02DAB0 a5 */
void Bird(uint16_t obj);                                             /* $02DACE a5 */
void BirdState(uint16_t obj);                                        /* $02DB2E a5 */
void BirdStart(uint16_t obj);                                        /* $02DB5C a5 */
void BirdFlyIn(uint16_t obj);                                        /* $02DBAE a5 */
void BirdFlyAcross(uint16_t obj);                                    /* $02DBDA a5 */
void BirdHopIn(uint16_t obj);                                        /* $02DBE0 a5 */
void BirdHop(uint16_t obj);                                          /* $02DC04 a5 */
void BirdLanded(uint16_t obj);                                       /* $02DC62 a5 */
void BirdHopToPlayer(uint16_t obj);                                  /* $02DC8C a5 */
void BirdRest(uint16_t obj);                                         /* $02DCEC a5 */
void BirdRise(uint16_t obj);                                         /* $02DCFE a5 */
void BirdTakeOff(uint16_t obj);                                      /* $02DD16 a5 */
void BirdClimb(uint16_t obj);                                        /* $02DD2E a5 */
void BirdHover(uint16_t obj);                                        /* $02DD52 a5 */
void BirdDip(uint16_t obj);                                          /* $02DD6C a5 */
void BirdLeave(uint16_t obj);                                        /* $02DD84 a5 */
void BirdFollow(uint16_t obj);                                       /* $02DDB0 a5 */
void BirdDrop(uint16_t obj);                                         /* $02DE70 a5 */
void BirdFall(uint16_t obj);                                         /* $02DEFE a5, d2=reg_d2 */

/* ---- stage 10's and 12's small enemies (enemies_stage10.c) ---- */
void Dropping(uint16_t obj);                                         /* $02DF7E a5 */
void DroppingStart(uint16_t obj);                                    /* $02DF8E a5 */
void DroppingFall(uint16_t obj);                                     /* $02DFD4 a5 */
void HopperInit(uint16_t obj, uint16_t kind);                        /* $02E048 a5, d0.w */
void HopperArt(uint16_t obj);                                        /* $02E09A a5 */
void Hopper(uint16_t obj);                                           /* $02E0BE a5 */
void HopperState(uint16_t obj);                                      /* $02E11E a5 */
void HopperStart(uint16_t obj);                                      /* $02E13A a5 */
void HopperAir(uint16_t obj);                                        /* $02E16E a5 */
void HopperLanded(uint16_t obj);                                     /* $02E1B0 a5 */
void HopperCrouch(uint16_t obj);                                     /* $02E1DA a5 */
void HopperHop(uint16_t obj);                                        /* $02E1EC a5 */
void HopperRest(uint16_t obj);                                       /* $02E22C a5 */
void HopperFall(uint16_t obj);                                       /* $02E282 a5 */
void JumperInit(uint16_t obj, uint16_t kind);                        /* $02E2BE a5, d0.w */
void Jumper(uint16_t obj);                                           /* $02E328 a5 */
void JumperState(uint16_t obj);                                      /* $02E358 a5 */
void JumperStart(uint16_t obj);                                      /* $02E376 a5 */
void JumperWait(uint16_t obj);                                       /* $02E386 a5 */
void JumperRise(uint16_t obj);                                       /* $02E3A2 a5 */
void JumperSpring(uint16_t obj);                                     /* $02E3B0 a5 */
void JumperFall(uint16_t obj);                                       /* $02E3F4 a5 */
void JumperEnd(uint16_t obj);                                        /* $02E490 a5 */
void RiderSpawner(uint16_t obj);                                     /* $02E4DC a5 */
void RiderSpawnerState(uint16_t obj);                                /* $02E4FE a5 */
void RiderSpawnerStart(uint16_t obj);                                /* $02E518 a5 */
void RiderSpawnerWait(uint16_t obj);                                 /* $02E524 a5 */
void RiderSpawnerDelay(uint16_t obj);                                /* $02E540 a5 */
void RiderSpawnerKeep(uint16_t obj);                                 /* $02E54C a5 */
void RiderSpawnerSend(uint16_t obj);                                 /* $02E562 a5 */
void RiderSpawnerPause(uint16_t obj);                                /* $02E58E a5 */
void RiderSpawnerNext(uint16_t obj);                                 /* $02E59A a5 */
void Rider(uint16_t obj);                                            /* $02E5EA a5 */
void RiderState(uint16_t obj);                                       /* $02E61A a5 */
void RiderStart(uint16_t obj);                                       /* $02E634 a5 */
void RiderClimb(uint16_t obj);                                       /* $02E65C a5 */
void RiderOnCarrier(uint16_t obj);                                   /* $02E672 a5 */
void RiderRide(uint16_t obj);                                        /* $02E690 a5 */
void SkaterSpawner(uint16_t obj);                                    /* $02E6C2 a5 */
void SkaterSpawnerStart(uint16_t obj);                               /* $02E6E2 a5 */
void SkaterSpawnerSend(uint16_t obj);                                /* $02E6EE a5 */
void SkaterSpawnerWatch(uint16_t obj);                               /* $02E73C a5 */
void SkaterSpawnerWait(uint16_t obj);                                /* $02E752 a5 */
void SkaterInit(uint16_t obj, uint16_t kind);                        /* $02E770 a5, d0.w */
void Skater(uint16_t obj);                                           /* $02E7CC a5 */
void SkaterState(uint16_t obj);                                      /* $02E806 a5 */
void SkaterStart(uint16_t obj);                                      /* $02E81C a5 */
void SkaterIn(uint16_t obj);                                         /* $02E842 a5 */
void SkaterSkate(uint16_t obj);                                      /* $02E85C a5 */
void SkaterNextTime(uint16_t obj);                                   /* $02E8AA a5 */
void SkaterBounce(uint16_t obj);                                     /* $02E8E6 a5 */
void SkaterFall(uint16_t obj);                                       /* $02E92C a5 */
void SkaterEnd(uint16_t obj);                                        /* $02E99E a5 */
void GunshipSpawner(uint16_t obj);                                   /* $02E9FC a5 */
void GunshipSpawnerStart(uint16_t obj);                              /* $02EA0E a5 */
void GunshipSpawnerFill(uint16_t obj);                               /* $02EA28 a5 */
void GunshipPlace(uint16_t obj, uint16_t slot);                      /* $02EA58 a5, a0 */
void GunshipSpawnerKeep(uint16_t obj);                               /* $02EA9A a5 */
void GunshipInit(uint16_t slot);                                     /* $02EABE a0 */
void Gunship(uint16_t obj);                                          /* $02EB00 a5 */
void GunshipStart(uint16_t obj);                                     /* $02EB94 a5 */
void GunshipRise(uint16_t obj);                                      /* $02EBD2 a5 */
void GunshipRiseToPlayer(uint16_t obj);                              /* $02EBE0 a5 */
void GunshipStop(uint16_t obj);                                      /* $02EBF4 a5 */
void GunshipFollow(uint16_t obj);                                    /* $02EC14 a5 */
void GunshipChoose(uint16_t obj);                                    /* $02EC34 a5 */
void GunshipFireStart(uint16_t obj);                                 /* $02EC84 a5 */
void GunshipFire(uint16_t obj);                                      /* $02EC9E a5 */
void GunRecoil(uint16_t obj, uint16_t frame, uint16_t gun);          /* $02ED22 a5, d0.w, a0 */
void GunshipDashStop(uint16_t obj);                                  /* $02ED62 a5 */
void GunshipDash(uint16_t obj);                                      /* $02ED9C a5 */
void GunshipDashOn(uint16_t obj);                                    /* $02EDD8 a5 */
void GunshipBrake(uint16_t obj);                                     /* $02EE0C a5 */
void GunshipBack(uint16_t obj);                                      /* $02EE44 a5 */
void GunshipBackOn(uint16_t obj);                                    /* $02EE80 a5 */
void GunshipLeave(uint16_t obj);                                     /* $02EEC0 a5 */
void GunshipAway(uint16_t obj);                                      /* $02EECC a5 */
void GunshipTrack(uint16_t obj, uint16_t y);                         /* $02EED6 a5, d0.w */

/* ---- Xi-Tiger's entrance (enemies_tiger.c) ---- */
void TigerFigure(uint16_t obj);                                      /* $02EF32 a5 */
void TigerFigureStart(uint16_t obj);                                 /* $02EF4E a5 */
void TigerFigureInit(uint16_t obj);                                  /* $02EF7E a5 */
void TigerFigureFloor(uint16_t obj);                                 /* $02EFBA a5 */
void TigerFigureStand(uint16_t obj);                                 /* $02EFC8 a5 */
void TigerFigureCrouch(uint16_t obj);                                /* $02EFEA a5 */
void TigerFigureLeap(uint16_t obj);                                  /* $02F01A a5 */
void TigerFigureAir(uint16_t obj);                                   /* $02F032 a5 */
void TigerFigureEnd(uint16_t obj);                                   /* $02F06E a5 */
void TigerFigure2(uint16_t obj);                                     /* $02F08C a5 */
void TigerFigure2Start(uint16_t obj);                                /* $02F0A8 a5 */
void TigerFigure2Floor(uint16_t obj);                                /* $02F0BC a5 */
void TigerFigure2Wait(uint16_t obj);                                 /* $02F0CA a5 */
void TigerFigure2Air(uint16_t obj);                                  /* $02F0F6 a5 */
void TigerFigure2Crouch(uint16_t obj);                               /* $02F132 a5 */
void TigerFigure2Pose(uint16_t obj);                                 /* $02F162 a5 */
void TigerFigure2Stay(uint16_t obj);                                 /* $02F19C a5 */

/* ---- the hatches (enemies_hatch.c) ---- */
void HatchEven(uint16_t obj);                                        /* $02F396 a5 */
void HatchOdd(uint16_t obj);                                         /* $02F39A a5 */
void HatchStart(uint16_t obj);                                       /* $02F3E6 a5 */
void HatchWait(uint16_t obj);                                        /* $02F42A a5 */
void HatchOpen(uint16_t obj);                                        /* $02F46C a5 */
void HatchOpenWait(uint16_t obj);                                    /* $02F48E a5 */
void HatchClose(uint16_t obj);                                       /* $02F49A a5 */
void HatchShut(uint16_t obj);                                        /* $02F4C8 a5 */

/* ---- the stars and the yacht (enemies_yacht.c) ---- */
void StarsSpawn(void);                                               /* $02F504 */
void StarInit(uint16_t star);                                        /* $02F516 a0 */
void Star(uint16_t obj);                                             /* $02F580 a5 */
void Yacht(uint16_t obj);                                            /* $02F5C0 a5 */
void YachtInit(uint16_t obj);                                        /* $02F5E8 a5 */
void YachtIdle(uint16_t obj);                                        /* $02F62C a5 */
void YachtColumns(uint16_t obj);                                     /* $02F62E a5 */
void YachtLaunch(uint16_t obj);                                      /* $02F672 a5 */
void YachtRide(uint16_t obj);                                        /* $02F690 a5 */
void YachtJump(uint16_t obj);                                        /* $02F6CA a5 */
void YachtDip(uint16_t obj);                                         /* $02F6EC a5 */
void YachtWreck(uint16_t obj);                                       /* $02F706 a5 */
void YachtBob(uint16_t obj);                                         /* $02F73E a5 */
void YachtDrag(uint16_t obj);                                        /* $02F790 a5 */
void YachtSteer(uint16_t obj);                                       /* $02F7D6 a5 */
void YachtCenter(uint16_t obj);                                      /* $02F82E a5 */
void YachtCells(uint16_t obj);                                       /* $02F868 a5 */
void YachtDebris(uint16_t obj);                                      /* $02F8B8 a5 */

/* ---- the raider of stage 11 (enemies_raider.c) ---- */
void Raider(uint16_t obj);                                           /* $02F90E a5 */
void RaiderInit(uint16_t obj);                                       /* $02F93E a5 */
void RaiderWait(uint16_t obj);                                       /* $02F97A a5 */
void RaiderDone(uint16_t obj);                                       /* $02F9E0 a5 */
void RaiderCount(uint16_t obj);                                      /* $02F9E2 a5 */
void RaiderFall(uint16_t obj);                                       /* $02FA00 a5 */
void RaiderLand(uint16_t obj);                                       /* $02FA3E a5 */
void RaiderStand(uint16_t obj);                                      /* $02FA5E a5 */
void RaiderCrouch(uint16_t obj);                                     /* $02FA86 a5 */
void RaiderLeap(uint16_t obj);                                       /* $02FAB6 a5 */
void RaiderBoard(uint16_t obj);                                      /* $02FAE4 a5 */
void RaiderSettle(uint16_t obj);                                     /* $02FB10 a5 */
void RaiderRide(uint16_t obj);                                       /* $02FB4A a5 */
void RaiderAim(uint16_t obj);                                        /* $02FB54 a5 */
void RaiderFire(uint16_t obj);                                       /* $02FB64 a5 */
void RaiderDrown(uint16_t obj);                                      /* $02FB68 a5 */
void RaiderSink(uint16_t obj);                                       /* $02FB7E a5 */
void RaiderOnYacht(uint16_t obj);                                    /* $02FBEA a5 */
void RaiderFace(uint16_t obj);                                       /* $02FC0E a5 */

/* ---- stages 13 and 14's droppers, cluster bombs and rocks (enemies_clusters.c) ---- */
void DropperSpawner(uint16_t obj);                                   /* $0304E4 a5 */
void DropperSpawnerInit(uint16_t obj);                               /* $0304F4 a5 */
void DropperSpawnerWait(uint16_t obj);                               /* $030516 a5 */
void Dropper(uint16_t obj);                                          /* $03057A a5 */
void DropperInit(uint16_t obj);                                      /* $03058E a5 */
void DropperWait(uint16_t obj);                                      /* $0305D6 a5 */
void DropperRun(uint16_t obj);                                       /* $030612 a5 */
void DropperLeave(uint16_t obj);                                     /* $030660 a5 */
uint16_t SpawnCluster(uint16_t obj, uint16_t n, uint16_t dir, uint16_t x, uint16_t y);   /* $030670 a5, d3.w, d4.w, d5.w, d6.w -> a0 */
void Cluster(uint16_t obj);                                          /* $0306EA a5 */
void ClusterHeld(uint16_t obj);                                      /* $030702 a5 */
void ClusterShare(uint16_t obj, uint16_t piece);                     /* $030844 a5, a0 */
void ClusterWait(uint16_t obj);                                      /* $0308E8 a5 */
uint16_t PadDirection(void);                                         /* $030868 -> d4.w */
void ClusterFly(uint16_t obj);                                       /* $030908 a5 */
void ClusterPiece(uint16_t obj);                                     /* $030A42 a5 */
void ClusterBurst(uint16_t obj);                                     /* $030A4E a5 */
void ClusterKnocked(uint16_t obj);                                   /* $030A60 a5 */
void ClusterHit(uint16_t obj);                                       /* $030A76 a5 */
void DamageByDifficultyAt(uint16_t slot);                            /* $030B24 a0 */
void RockSpawner(uint16_t obj);                                      /* $030B3A a5 */
void RockSpawnerInit(uint16_t obj);                                  /* $030B4A a5 */
void RockSpawnerWait(uint16_t obj);                                  /* $030B7E a5 */
void Rock(uint16_t obj);                                             /* $030CBE a5 */
void RockInit(uint16_t obj);                                         /* $030CCE a5 */
void RockFall(uint16_t obj);                                         /* $030D20 a5 */

/* ---- stages 10 and 11's spitter and tentacles (enemies_tentacle.c) ---- */
void Spitter(uint16_t obj);                                          /* $030D90 a5 */
void SpitterInit(uint16_t obj);                                      /* $030DCA a5 */
void SpitterRise(uint16_t obj);                                      /* $030E1C a5 */
void SpitterSpit(uint16_t obj);                                      /* $030E3C a5 */
void SpitterBack(uint16_t obj);                                      /* $030E86 a5 */
void SpitterPause(uint16_t obj);                                     /* $030EA2 a5 */
void SpitterDrop(uint16_t obj);                                      /* $030EC4 a5 */
void SpitterFall(uint16_t obj);                                      /* $030EDA a5 */
void SpitterSwayLeft(uint16_t obj);                                  /* $030EF6 a5 */
void SpitterSwayRight(uint16_t obj);                                 /* $030F12 a5 */
void SpitterSwayBack(uint16_t obj);                                  /* $030F2E a5 */
void SpitterDie(uint16_t obj);                                       /* $030F56 a5 */
void SpitterDead(uint16_t obj);                                      /* $030F68 a5 */
void SpitterSparks(uint16_t obj);                                    /* $030F7E a5 */
void Spit(uint16_t obj);                                             /* $030FA6 a5 */
void SpitInit(uint16_t obj);                                         /* $030FB6 a5 */
void SpitFall(uint16_t obj);                                         /* $031048 a5 */
void SpitCycle(uint16_t obj);                                        /* $03106A a5 */
void SpitColour(uint16_t obj);                                       /* $031076 a5 */
void SpitHit(uint16_t obj);                                          /* $031096 a5 */
void TentacleBase(uint16_t obj);                                     /* $0310E6 a5 */
void TentacleBaseInit(uint16_t obj);                                 /* $0310FC a5 */
void TentacleBaseSpawn(uint16_t obj);                                /* $03110E a5 */
void TentacleBaseDone(uint16_t obj);                                 /* $03116C a5 */
void TentacleRetire(uint16_t obj);                                   /* $03116E a5 */
void TentacleLink(uint16_t obj);                                     /* $031194 a5 */
void TentacleLinkInit(uint16_t obj);                                 /* $0311AE a5 */
void TentacleLinkWait(uint16_t obj);                                 /* $0311CE a5 */
void TentacleHeadWait(uint16_t obj);                                 /* $031208 a5 */
void TentacleLinkGrow(uint16_t obj);                                 /* $031232 a5 */
void TentacleLinkSweep(uint16_t obj);                                /* $031254 a5 */
void TentacleThrow(uint16_t obj);                                    /* $03126C a5 */
void TentacleHeadReturn(uint16_t obj);                               /* $03129A a5 */
void TentacleLinkReturn(uint16_t obj);                               /* $03129E a5 */
void TentacleLinkShrink(uint16_t obj);                               /* $0312C2 a5 */
void TentacleHeadShrink(uint16_t obj);                               /* $0312E2 a5 */
void TentacleSplashes(uint16_t obj);                                 /* $03130E a5 */
void TentacleHeadUnder(uint16_t obj);                                /* $03131C a5 */
uint16_t SineXY(uint16_t angle, uint16_t *y);                        /* $03133A d0.w -> d0.w, d1.w */
void TentacleHead(uint16_t obj);                                     /* $031352 a5 */
void TentacleHeadInit(uint16_t obj);                                 /* $0313C4 a5 */
void TentacleHeadFall(uint16_t obj);                                 /* $031410 a5 */
void TentaclePieceFall(uint16_t obj);                                /* $031446 a5 */
void TentacleSpark(uint16_t obj, uint16_t slot);                     /* $03146C a5, a0 */
void TentacleSwing(uint16_t obj);                                    /* $031F8E a5 */

/* ---- stage 13's first boss, the orbiter (enemies_orbiter.c) ---- */
void Orbiter(uint16_t obj);                                          /* $0314C2 a5 */
void OrbiterCore(uint16_t obj);                                      /* $0314D8 a5 */
void OrbiterGlow(uint16_t obj);                                      /* $031540 a5 */
void OrbiterInit(uint16_t obj);                                      /* $031594 a5 */
void OrbiterEnter(uint16_t obj);                                     /* $0316C4 a5 */
void OrbiterDrift(uint16_t obj);                                     /* $0316F8 a5 */
void OrbiterCamera(uint16_t obj);                                    /* $03171C a5 */
void OrbiterTurn(uint16_t obj, uint16_t d, uint16_t d2);             /* $031736 a5, d0.w, d1.w */
void PodTurn(uint16_t pod, uint16_t d);                              /* $031768 a4, d0.w */
void PodTurn2(uint16_t pod, uint16_t d);                             /* $031774 a4, d1.w */
void OrbiterPodsIn(uint16_t obj);                                    /* $03178A a5 */
void OrbiterPodsOut(uint16_t obj);                                   /* $0317A8 a5 */
void OrbiterAlign(uint16_t obj);                                     /* $0317D2 a5 */
void OrbiterArrive(uint16_t obj);                                    /* $0317FE a5 */
void OrbiterPause(uint16_t obj);                                     /* $031830 a5 */
void OrbiterApproach(uint16_t obj);                                  /* $0318AC a5 */
void OrbiterChoose(uint16_t obj);                                    /* $0318EC a5 */
void OrbiterSpread(uint16_t obj);                                    /* $03198C a5 */
void OrbiterCharge(uint16_t obj);                                    /* $03199E a5 */
void OrbiterFire(uint16_t obj);                                      /* $0319CC a5 */
void OrbiterRest(uint16_t obj);                                      /* $0319EC a5 */
void OrbiterRegroup(uint16_t obj);                                   /* $031A00 a5 */
void OrbiterSpin(uint16_t obj);                                      /* $031A28 a5 */
void OrbiterSpinCharge(uint16_t obj);                                /* $031A46 a5 */
void OrbiterSpray(uint16_t obj);                                     /* $031A7E a5 */
void OrbiterSprayShot(uint16_t obj);                                 /* $031AA2 a5 */
void OrbiterSmallShot(uint16_t slot);                                /* $031B02 a0 */
void OrbiterSprayEnd(uint16_t obj);                                  /* $031B72 a5 */
void OrbiterSprayRegroup(uint16_t obj);                              /* $031B9A a5 */
void OrbiterSpread2(uint16_t obj);                                   /* $031BFE a5 */
void OrbiterChargeVolley(uint16_t obj);                              /* $031C10 a5 */
void OrbiterVolleyWait(uint16_t obj);                                /* $031C42 a5 */
void OrbiterVolley(uint16_t obj);                                    /* $031C56 a5 */
void OrbiterVolleyShot(uint16_t obj);                                /* $031C72 a5 */
void OrbiterShotFrom(uint16_t pod, uint16_t slot);                   /* $031CBC a4, a0 */
void OrbiterVolleySpin(uint16_t obj);                                /* $031CF8 a5 */
void OrbiterVolleyEnd(uint16_t obj);                                 /* $031D42 a5 */
void OrbiterRest2(uint16_t obj);                                     /* $031D5E a5 */
void OrbiterRegroup2(uint16_t obj);                                  /* $031D72 a5 */
void OrbiterDie(uint16_t obj);                                       /* $031D9A a5 */
void OrbiterBlast(uint16_t obj);                                     /* $031DF6 a5 */
void OrbiterDead(uint16_t obj);                                      /* $031E9C a5 */
void OrbiterWarp(uint16_t obj);                                      /* $031EDE a5 */
void OrbiterTint(uint16_t obj, uint16_t which);                      /* $031F48 a5, d7.w */
void OrbiterFadeIn(uint16_t obj);                                    /* $031F5E a5 */
void OrbiterPod(uint16_t obj);                                       /* $031F86 a5 */
void OrbiterRing(uint16_t obj);                                      /* $031FB4 a5 */
void OrbiterRingArt(uint16_t obj);                                   /* $031FC0 a5 */
void OrbiterShots2(uint16_t obj);                                    /* $032158 a5 */
void OrbiterShotSetup(uint16_t pod, uint16_t slot);                  /* $03216C a4, a0 */
void OrbiterShot(uint16_t obj);                                      /* $032208 a5 */
void OrbiterShotWait(uint16_t obj);                                  /* $032222 a5 */
void OrbiterBigShot(uint16_t obj);                                   /* $032308 a5 */
void OrbiterBigShotBack(uint16_t obj);                               /* $032312 a5 */
void OrbiterOffscreen(uint16_t obj);                                 /* $03231A a5 */
void OrbiterShotCopy(uint16_t obj);                                  /* $032368 a5 */
void OrbiterSmallShotRun(uint16_t obj);                              /* $032382 a5 */
void OrbiterSmallShotHit(uint16_t obj);                              /* (loc_3239E) */
void OrbiterVanish(uint16_t obj);                                    /* $032DCC a5 */

/* ---- stage 13's second boss, the lasher (enemies_lasher.c) ---- */
void Lasher(uint16_t obj);                                           /* $0323E2 a5 */
void LasherCore(uint16_t obj);                                       /* $0323FA a5 */
void LasherInit(uint16_t obj);                                       /* $03244E a5 */
void LasherPartInit(uint16_t obj, uint16_t part);                    /* $032584 a5, a4 */
void LasherCamera(uint16_t obj);                                     /* $0325C0 a5 */
void LasherBackdrop(uint16_t obj);                                   /* $0325DA a5 */
void LasherEnter(uint16_t obj);                                      /* $032676 a5 */
void LasherArrive(uint16_t obj);                                     /* $0326A0 a5 */
void LasherTintBlue(uint16_t obj);                                   /* $0326C4 a5 */
void LasherChoose(uint16_t obj);                                     /* $0326D8 a5 */
void LasherChainSpawn(uint16_t obj);                                 /* $032708 a5 */
uint16_t LasherChainSide(uint16_t obj);                              /* $0327A4 a5 -> d5.w */
void LasherChainFold(uint16_t obj);                                  /* $032836 a5 */
void LasherChainCast(uint16_t obj);                                  /* $0328C0 a5 */
void LasherChainWait(uint16_t obj);                                  /* $03297A a5 */
void LasherRingsStart(uint16_t obj);                                 /* $0329A6 a5 */
void LasherRingsIn(uint16_t obj);                                    /* $0329E0 a5 */
void LasherRingsOut(uint16_t obj);                                   /* $032A06 a5 */
void LasherRingShot(uint16_t obj);                                   /* $032A60 a5 */
void LasherShotDir(uint16_t obj, uint16_t slot);                     /* $032ACC a5, a4 */
void LasherRingsEnd(uint16_t obj);                                   /* $032AE6 a5 */
void LasherSprayStart(uint16_t obj);                                 /* $032AFE a5 */
void LasherSpray(uint16_t obj);                                      /* $032B12 a5 */
void LasherSprayShots(uint16_t obj);                                 /* $032B32 a5 */
void LasherSprayShot(uint16_t obj, uint16_t slot, uint16_t k);       /* $032B92 a5, a0, d6.w */
void LasherSprayEnd(uint16_t obj);                                   /* $032BE2 a5 */
void LasherDie(uint16_t obj);                                        /* $032BFA a5 */
void LasherDead(uint16_t obj);                                       /* $032C0A a5 */
void LasherEye(uint16_t obj);                                        /* $032C6C a5 */
void LasherEyeTrack(uint16_t obj);                                   /* $032C86 a5 */
void LasherEyeTurn(uint16_t obj);                                    /* $032C98 a5 */
void LasherRing(uint16_t obj);                                       /* $032CD2 a5 */
void LasherRingState(uint16_t obj);                                  /* $032CE4 a5 */
void LasherRingIn(uint16_t obj);                                     /* $032CF6 a5 */
void LasherRingOut(uint16_t obj);                                    /* $032D12 a5 */
void LasherRingHold(uint16_t obj);                                   /* $032D2E a5 */
void LasherLink(uint16_t obj);                                       /* $032D46 a5 */
void LasherLinkGrow(uint16_t obj);                                   /* $032D5C a5 */
void LasherLinkSwing(uint16_t obj);                                  /* $032D68 a5 */
void LasherLinkShrink(uint16_t obj);                                 /* $032D80 a5 */
void LasherShot(uint16_t obj);                                       /* $032D9C a5 */

/* ---- stage 20's asteroids, the formations, the health stream, Missiray's shots (enemies_space.c) ---- */
void HealthStream(uint16_t obj);                                     /* $032DFE a5 */
void HealthStreamInit(uint16_t obj);                                 /* $032E10 a5 */
void HealthStreamRun(uint16_t obj);                                  /* $032E3C a5 */
void HealthStreamRun2(uint16_t obj);                                 /* $032EA2 a5 */
void Formation(uint16_t obj);                                        /* $032EE0 a5 */
void FormationState(uint16_t obj);                                   /* $032F32 a5 */
void FormationSpawn(uint16_t obj);                                   /* $032F60 a5 */
uint16_t FormationMember(uint16_t obj, uint16_t slot, uint16_t state, uint16_t dx);   /* $032F84 a5, a0, d5.w, d6.w -> d6.w */
void FormationStraight(uint16_t obj);                                /* $032FF4 a5 */
void FormationLeft(uint16_t obj);                                    /* $033004 a5 */
void FormationWaveStart(uint16_t obj);                               /* $033016 a5 */
void FormationWave(uint16_t obj);                                    /* $03303A a5 */
void FormationDiveStart(uint16_t obj);                               /* $03305A a5 */
void FormationDive(uint16_t obj);                                    /* $033076 a5 */
void FormationClimbStart(uint16_t obj);                              /* $033082 a5 */
void FormationNone(uint16_t obj);                                    /* $0330A4 a5 */
void AsteroidSpawner(uint16_t obj);                                  /* $0330A6 a5 */
void AsteroidSpawnerInit(uint16_t obj);                              /* $0330F2 a5 */
void AsteroidSpawnerWait(uint16_t obj);                              /* $033124 a5 */
void AsteroidSpawnerSpawn(uint16_t obj);                             /* $03313A a5 */
void AsteroidDelay(uint16_t obj);                                    /* $03322E a5 */
void AsteroidSpawnerMove(uint16_t obj);                              /* $033258 a5 */
void Asteroid(uint16_t obj);                                         /* $0332D0 a5 */
void AsteroidStart(uint16_t obj);                                    /* $033358 a5 */
void AsteroidFly(uint16_t obj);                                      /* $033396 a5 */
void AsteroidNone(uint16_t obj);                                     /* $033400 a5 */
void AsteroidSplit(uint16_t obj);                                    /* $033402 a5 */
void AsteroidInit(uint16_t slot);                                    /* $0334DC a0 */
void AsteroidDrifters(uint16_t obj);                                 /* $0334FE a5 */
void FragmentInit(uint16_t slot);                                    /* $0335CA a0 */
void Fragment(uint16_t obj);                                         /* $0335EE a5 */
void FragmentStart(uint16_t obj);                                    /* $033602 a5 */
void FragmentBob(uint16_t obj);                                      /* $03360C a5 */
void FragmentFly(uint16_t obj);                                      /* $033640 a5 */
void FragmentDone(uint16_t obj);                                     /* $033662 a5 */
void MissileLauncher(uint16_t obj);                                  /* $033664 a5 */
void MissileLauncherInit(uint16_t obj);                              /* $03367A a5 */
void MissileLauncherWait(uint16_t obj);                              /* $0336A8 a5 */
void MissileLauncherSlots(uint16_t obj);                             /* $0336B4 a5 */
void MissileLauncherFire(uint16_t obj);                              /* $0336EA a5 */
void MissileLauncherPause(uint16_t obj);                             /* $0337D6 a5 */
void MissileStanding(uint16_t slot, uint16_t x, uint16_t y, uint32_t speed, uint32_t accel);   /* $033956 a0, d0.w, d1.w, d2, d3 */
void MissileLaunched(uint16_t slot, uint16_t x, uint16_t y, uint32_t speed, uint32_t accel, uint16_t wait);   /* $033976 a0, d0.w, d1.w, d2, d3, d4.w */
void Missile(uint16_t obj);                                          /* $0339DE a5 */
void MissileStart(uint16_t obj);                                     /* $033A66 a5 */
void MissileRise(uint16_t obj);                                      /* $033A7A a5 */
void MissileTop(uint16_t obj);                                       /* $033A92 a5 */
void MissileSmoke4(uint16_t obj);                                    /* $033AE0 a5 */
void MissileSmoke(uint16_t obj);                                     /* $033B14 a5 */
void MissileIgnite(uint16_t obj);                                    /* $033B54 a5 */
void MissileLaunch(uint16_t obj);                                    /* $033B86 a5 */
void MissileWait(uint16_t obj);                                      /* $033BA4 a5 */
void MissileFly(uint16_t obj);                                       /* $033BD0 a5 */
void MissileDie(uint16_t obj);                                       /* $033BEC a5 */
void MissileFall(uint16_t obj);                                      /* $033C22 a5 */
void MissileHitBoss(uint16_t obj);                                   /* $033C4A a5 */
void MissileHitBossRun(uint16_t obj);                                /* $033C72 a5 */
void MissileBurst3(uint16_t obj);                                    /* $033CEE a5 */
void MissileSpark(uint16_t obj, uint32_t dx, uint32_t dy);           /* $033D26 a5, d2, d3 */
void DartInit(uint16_t slot, uint16_t x, uint16_t y, uint32_t speed);   /* $033D58 a0, d0.w, d1.w, d2 */
void Dart(uint16_t obj);                                             /* $033DB0 a5 */
void DartStart(uint16_t obj);                                        /* $033DFA a5 */
void DartRise(uint16_t obj);                                         /* $033E0E a5 */
void DartPause(uint16_t obj);                                        /* $033E26 a5 */
void DartAim(uint16_t obj);                                          /* $033E32 a5 */
void DartLaunch(uint16_t obj);                                       /* $033E66 a5 */
void DartFly(uint16_t obj);                                          /* $033E80 a5 */
void DartDie(uint16_t obj);                                          /* $033EA2 a5 */
void DartBurst(uint16_t obj);                                        /* $033EBE a5 */
void DartSpark(uint16_t obj, uint16_t slot, uint16_t dx);            /* $033F06 a5, a0, d0.w */

/* ---- stage 18's bobbers and worms (enemies_worm.c) ---- */
void Bobber(uint16_t obj);                                           /* $02FDAA a5 */
void Worm(uint16_t obj);                                             /* $02FED4 a5 */
void WormInit(uint16_t obj);                                         /* $02FF1C a5 */
void WormSegmentStart(uint16_t obj);                                 /* $02FFE0 a5 */
void WormHeadInit(uint16_t obj);                                     /* $02FFE4 a5 */
void WormRun(uint16_t obj);                                          /* $03015C a5 */
void WormSparkle(uint16_t obj);                                      /* $030230 a5 */
void WormSparkFly(uint16_t obj, uint16_t spark);                     /* $030258 a5, a4 */
void WormPass(uint16_t obj);                                         /* $030288 a5 */
void WormBreak(uint16_t obj);                                        /* $0302CC a5 */
uint32_t WormFling(uint32_t *dy);                                    /* $03034A -> d0, d1 */
void WormFall(uint16_t obj);                                         /* $030366 a5 */
void WormTumble(uint16_t obj);                                       /* $0303B8 a5 */
uint16_t WormHeading(uint16_t obj);                                  /* $0303F0 a5 -> d0.w */
uint16_t WormDirection(uint16_t obj);                                /* $030402 a5 -> d0.w */
void WormSegmentInit(uint16_t obj);                                  /* $0304A4 a5 */
void WormSegmentRun(uint16_t obj);                                   /* $0304A8 a5 */

/* ---- Sniper Honeyviper, stage 1's boss (enemies_honeyviper.c) ---- */
void Honeyviper(uint16_t obj);                                       /* $035656 a5 */
void HoneyviperRun(uint16_t obj);                                    /* $035682 a5 */
void HoneyviperInit(uint16_t obj);                                   /* $0356FA a5 */
void HoneyviperSpawn(uint16_t obj);                                  /* $03570E a5 */
void HoneyviperApproach(uint16_t obj);                               /* $0357C8 a5 */
void HoneyviperEnter2(uint16_t obj);                                 /* $0357E8 a5 */
void HoneyviperRoar(uint16_t obj);                                   /* $0357EC a5 */
void HoneyviperStart(uint16_t obj);                                  /* $035814 a5 */
void HoneyviperTurnRight(uint16_t obj);                              /* $03583C a5 */
void HoneyviperRight(uint16_t obj);                                  /* $035898 a5 */
void HoneyviperTurnLeft(uint16_t obj);                               /* $035922 a5 */
void HoneyviperLeft(uint16_t obj);                                   /* $035954 a5 */
void HoneyviperSway(uint16_t obj);                                   /* $0359BC a5 */
void HoneyviperEnter(uint16_t obj);                                  /* $035A02 a5 */
void HoneyviperWander(uint16_t obj);                                 /* $035A4E a5 */
void HoneyviperDive(uint16_t obj);                                   /* $035B24 a5 */
void HoneyviperCoil(uint16_t obj);                                   /* $035B88 a5 */
void HoneyviperLeap(uint16_t obj);                                   /* $035C6C a5 */
void HoneyviperFrame(uint16_t obj);                                  /* $035D36 a5 */
void HoneyviperDie(uint16_t obj);                                    /* $035D54 a5 */
void HoneyviperDead(uint16_t obj);                                   /* $035DDC a5 */
void HoneyviperDepth(uint16_t obj);                                  /* $035DF2 a5 */
void HoneyviperLowest(uint16_t obj);                                 /* $035E8C a5 */
void HoneyviperArts(uint16_t obj);                                   /* $035EBE a5 */
uint16_t HoneyviperHeadArt(uint16_t obj, uint16_t o, uint32_t arts, uint16_t n);   /* $035EDC a5, a0, a1, d7.w -> a0 */
uint16_t HoneyviperSegmentArts(uint16_t obj, uint16_t o, uint32_t arts, uint16_t n);   /* $035F2C a5, a0, a1, d7.w -> a0 */
void HoneyviperFillAngles(uint16_t angle);                           /* $035FCA d0.w */
void HoneyviperFillAnglesStep(uint16_t obj, uint16_t step);          /* $035FDA a5, d1.w */
void HoneyviperRadii(uint16_t obj);                                  /* $035FF6 a5 */
uint32_t HoneyviperBob(uint16_t obj);                                /* $036058 a5 -> d2 */
void HoneyviperPlace(uint16_t obj);                                  /* $03610E a5 */
void HoneyviperGlow(uint16_t obj);                                   /* $03619C a5 */
void HoneyviperSegment(uint16_t obj);                                /* $0361DE a5 */
void HoneyviperPiece(uint16_t obj);                                  /* $0361EE a5 */
void HoneyviperSpit(uint16_t obj);                                   /* $0362CE a5 */
void Venom(uint16_t obj);                                            /* $036368 a5 */

/* ---- stage 3's long-necked boss, its bubbles and shards (enemies_longneck.c) ---- */
void Longneck(uint16_t obj);                                         /* $03641A a5 */
void LongneckInit(uint16_t obj);                                     /* $0364C2 a5 */
void LongneckRows(uint16_t obj);                                     /* $036504 a5 */
void LongneckMap(uint16_t obj);                                      /* $036544 a5 */
void LongneckSetup(uint16_t obj);                                    /* $036578 a5 */
void LongneckRest(uint16_t obj);                                     /* $0366FC a5 */
void LongneckIdle(uint16_t obj);                                     /* $03671E a5 */
void LongneckRetreatStart(uint16_t obj);                             /* $0367B6 a5 */
void LongneckRetreat(uint16_t obj);                                  /* $0367CC a5 */
void LongneckStepLeft(uint16_t obj);                                 /* $036804 a5 */
void LongneckStepLeftEnd(uint16_t obj);                              /* $036826 a5 */
void LongneckStepRight(uint16_t obj);                                /* $036874 a5 */
void LongneckStepRightEnd(uint16_t obj);                             /* $036896 a5 */
void LongneckArrive(uint16_t obj);                                   /* $0368CC a5 */
void LongneckRoar(uint16_t obj);                                     /* $0368E8 a5 */
void LongneckStart(uint16_t obj);                                    /* $036900 a5 */
void LongneckDying(uint16_t obj);                                    /* $03694C a5 */
void LongneckDeathFrame(uint16_t obj);                               /* $036982 a5 */
void LongneckDeath(uint16_t obj);                                    /* $036990 a5 */
void LongneckFade(uint16_t obj);                                     /* $0369F6 a5 */
void LongneckFrame(uint16_t obj);                                    /* $036A1A a5 */
void LongneckDrift(uint16_t obj);                                    /* $036A2A a5 */
void LongneckDriftTurn(uint16_t obj);                                /* $036A44 a5 */
void LongneckDriftRight(uint16_t obj);                               /* $036A5A a5 */
void LongneckDriftLeft(uint16_t obj);                                /* $036A84 a5 */
void LongneckDriftNone(uint16_t obj);                                /* $036AAC a5 */
void LongneckNeckStart(uint16_t obj);                                /* $036AE2 a5 */
void LongneckNeckSway(uint16_t obj);                                 /* $036AF2 a5 */
void LongneckNeckRaiseStart(uint16_t obj);                           /* $036B6E a5 */
void LongneckNeckRaise(uint16_t obj);                                /* $036B7A a5 */
void LongneckNeckPeck(uint16_t obj);                                 /* $036BB0 a5 */
void LongneckNeckThrashStart(uint16_t obj);                          /* $036C0A a5 */
void LongneckNeckThrash(uint16_t obj);                               /* $036C16 a5 */
void LongneckNeckSwingStart(uint16_t obj);                           /* $036C4C a5 */
void LongneckNeckSwing(uint16_t obj);                                /* $036C54 a5 */
void LongneckBody(uint16_t obj);                                     /* $036CB0 a5 */
void LongneckArms(uint16_t obj);                                     /* $036DD0 a5 */
void LongneckDebris(uint16_t obj);                                   /* $036FEE a5 */
void LongneckScroll(uint16_t obj);                                   /* $037048 a5 */
void LongneckBubbles(uint16_t obj);                                  /* $0371E8 a5 */
void Bubble(uint16_t obj);                                           /* $037276 a5 */
void LongneckShards(uint16_t obj);                                   /* $037370 a5 */
void Shard(uint16_t obj);                                            /* $037436 a5 */

/* ---- the metasprites, a root and its parts (enemies_meta.c) ---- */
extern uint32_t reg_a3;    /* a3 as the last routine to write it left it, MetaBuild reads it */
void MetaBuildRoot(uint16_t root, uint16_t n, uint32_t arts, uint32_t radii, uint32_t links, uint16_t first);   /* $0343EE a5, d7.w, a0, a1, a2, a4, a3=reg_a3 -> a3=reg_a3 */
void MetaBuild(uint16_t root, uint16_t n, uint32_t arts, uint32_t radii, uint32_t links, uint16_t first);   /* $0343F2 a5, d7.w, a0, a1, a2, a4, a3=reg_a3 -> a3=reg_a3 */
void MetaPlaceFrom(uint16_t root, uint16_t first, uint16_t n);       /* $03450E a5, a4, d7.w */
void MetaPlace(uint16_t root, uint16_t n);                           /* $034502 a5, d7.w */
void MetaPlace4(uint16_t root, uint16_t n);                          /* $034698 a5, d7.w */
void MetaPlaceScaled(uint16_t root, uint16_t n);                     /* $034748 a5, d7.w */
void MetaScreen(uint16_t root, uint16_t first, uint16_t n);          /* $03483E a5, a3, d7.w */
void MetaUpdate(uint16_t root, uint16_t n);                          /* $0343CE a5, d7.w */
void MetaUpdateFrom(uint16_t root, uint16_t first, uint16_t n, uint16_t screen);   /* $0343D6 a5, a4, d7.w, a3 */
void MetaUpdate4(uint16_t root, uint16_t n);                         /* $0343DE a5, d7.w */
void MetaUpdateScaled(uint16_t root, uint16_t n);                    /* $0343E6 a5, d7.w */
void MetaUpdateD3(uint16_t root, uint16_t n, uint16_t flip);         /* $0345B2 a5, d7.w, d3.w */
void PartFrame(uint16_t part, uint32_t table, uint16_t root);        /* $034874 a0, a1, a5 */
void PartFrameD3(uint16_t obj, uint16_t flip);                       /* $034900 a5, d3.w */
void AnglesTween(uint32_t targets, uint32_t offsets, uint16_t angles, uint16_t steps, uint16_t n);   /* $0348AA a0, a1, a2, d3.w, d7.w */
void AnglesSet(uint32_t values, uint16_t angles, uint16_t n);        /* $0348CC a0, a1, d7.w */
void AnglesStep(uint16_t angles, uint16_t n);                        /* $0348DC a0, d7.w */

/* ---- the two-footed boss of stage 0 and the attract demo (enemies_biped.c) ---- */
void Biped(uint16_t obj);                                            /* $0374C6 a5 */
void BipedClear(uint16_t obj);                                       /* $037542 a5 */
void BipedBuild(uint16_t obj);                                       /* $037558 a5 */
void BipedIntroWait(uint16_t obj);                                   /* $0375E4 a5 */
void BipedIntroMessage(uint16_t obj);                                /* $0375FE a5 */
void BipedSway(uint16_t obj);                                        /* $037648 a5 */
void BipedStand(uint16_t obj);                                       /* $037680 a5 */
void BipedChoose(uint16_t obj);                                      /* $0376D0 a5 */
void BipedTired(uint16_t obj);                                       /* $037788 a5 */
void BipedStepPoseA(uint16_t obj);                                   /* $0377CA a5 */
void BipedStepA(uint16_t obj);                                       /* $0377F6 a5 */
void BipedStepPoseB(uint16_t obj);                                   /* $037892 a5 */
void BipedStepB(uint16_t obj);                                       /* $0378BE a5 */
void BipedStepStart(uint16_t obj, uint16_t state);                   /* $03795A a5, d0.w */
void BipedStomp(uint16_t obj);                                       /* $037982 a5 */
void BipedCrouch(uint16_t obj);                                      /* $0379AA a5 */
void BipedJump(uint16_t obj);                                        /* $037A04 a5 */
void BipedLand(uint16_t obj);                                        /* $037A60 a5 */
void BipedCrouch2(uint16_t obj);                                     /* $037A94 a5 */
void BipedLeap(uint16_t obj);                                        /* $037AE2 a5 */
void BipedSlide(uint16_t obj);                                       /* $037B80 a5 */
void BipedLunge(uint16_t obj);                                       /* $037BEE a5 */
void BipedLungeEnd(uint16_t obj);                                    /* $037C5E a5 */
void BipedCrouch3(uint16_t obj);                                     /* $037C8C a5 */
void BipedThrowPose(uint16_t obj);                                   /* $037CAA a5 */
void BipedThrow(uint16_t obj);                                       /* $037CD6 a5 */
void BipedDieStart(uint16_t obj);                                    /* (loc_37D3A) */
void BipedDie(uint16_t obj);                                         /* $037D9A a5 */
void BipedDeathFlash(uint16_t obj);                                  /* $037E00 a5 */
void BipedDeathPose(uint16_t obj);                                   /* $037E2A a5 */
void BipedFade(uint16_t obj);                                        /* $037E6C a5 */
void BipedUpdateBlink(uint16_t obj);                                 /* $037E8C a5 */
void BipedUpdate(uint16_t obj);                                      /* $037EB0 a5 */
void BipedBlink(uint16_t obj);                                       /* $037EB8 a5 */
void BipedStateFoot(uint16_t obj, uint16_t state);                   /* $037ED2 a5, d0.w */
void BipedStateFoot2(uint16_t obj, uint16_t state);                  /* $037EDC a5, d0.w */
void BipedDebris(uint16_t obj);                                      /* $037F26 a5 */
void BipedTint(uint16_t level);                                      /* $037F78 d0.w */
void BipedFace(uint16_t obj);                                        /* $037F7E a5 */
void BipedFaceSet(uint16_t obj);                                     /* $037FA0 a5 */
void BipedBall(uint16_t obj);                                        /* $037FEC a5 */
void BipedBallRun(uint16_t obj);                                     /* $0380A4 a5 */
void BipedPose(uint16_t obj, uint32_t seq);                          /* $03811A a5, a1 */
void BipedTween(uint16_t obj, uint32_t pose, uint16_t frames);       /* $0382BC a5, a0, d3.w */
void BipedSwapLegs(uint16_t obj);                                    /* $0382F8 a5 */

/* ---- stage 6's stomping boss, its shells and pieces (enemies_stomper.c) ---- */
void Stomper(uint16_t obj);                                          /* $038518 a5 */
void StomperClear(uint16_t obj);                                     /* $0385A4 a5 */
void StomperBuild(uint16_t obj);                                     /* $0385CA a5 */
void StomperWalk(uint16_t obj);                                      /* $0386EE a5 */
void StomperStep(uint16_t obj);                                      /* $03878A a5 */
void StomperStep2(uint16_t obj);                                     /* $038844 a5 */
void StomperFire(uint16_t obj);                                      /* $038932 a5 */
void StomperRiseStart(uint16_t obj);                                 /* $0389CA a5 */
void StomperRise(uint16_t obj);                                      /* $0389DC a5 */
void StomperDrop(uint16_t obj);                                      /* $0389F4 a5 */
void StomperRoar(uint16_t obj);                                      /* $038A1E a5 */
void StomperRoarWait(uint16_t obj);                                  /* $038A8C a5 */
void StomperIntro(uint16_t obj);                                     /* $038AB0 a5 */
void StomperDie(uint16_t obj);                                       /* $038B5C a5 */
void StomperCamB(uint16_t obj);                                      /* $038BA6 a5 */
void StomperDeathDebris(uint16_t obj);                               /* $038BC0 a5 */
void StomperDeathFade(uint16_t obj);                                 /* $038C66 a5 */
void StomperFadeOut(uint16_t obj);                                   /* $038CBE a5 */
void StomperGone(uint16_t obj);                                      /* $038CD2 a5 */
void StomperTint(uint16_t obj);                                      /* $038CEA a5 */
void StomperGlow(uint16_t obj);                                      /* $038CF4 a5 */
void StomperLanded(uint16_t obj);                                    /* $038D1C a5 */
void StomperSprites(uint16_t obj);                                   /* $038D4C a5 */
uint16_t StomperUpdate(uint16_t obj);                                /* $038E08 a5 -> a0 */
void StomperShot(uint16_t obj);                                      /* $038E1C a5 */
void StomperShell(uint16_t obj);                                     /* $038EA2 a5 */
void StomperBurst(uint16_t obj, uint32_t table);                     /* $03902C a5, a4 */
void StomperSmoke(uint16_t obj, uint32_t table);                     /* $03909A a5, a4 */
void StomperPiece(uint16_t obj);                                     /* $0390F0 a5 */
void StomperPose(uint16_t obj, uint32_t seq);                        /* $0391CC a5, a1 */
void StomperAngles(uint16_t obj);                                    /* $03923E a5 */
void StomperTween(uint16_t obj, uint32_t pose, uint16_t frames);     /* $0392B0 a5, a0, d3.w */
void StomperAnglesSet(uint16_t obj, uint32_t pose);                  /* $0392C6 a5, a0 */
void StomperLayoutRow(void);                                         /* $0393A6 */
void StomperChunks(uint16_t index);                                  /* $0393BE d0.w */

/* ---- stage 2's ring of orbs (enemies_orbring.c) ---- */
void OrbRing(uint16_t obj);                                          /* $033F30 a5 */
void OrbRingSound(uint16_t obj);                                     /* $033F56 a5 */
void OrbRingDeath(uint16_t obj);                                     /* $033F84 a5 */
void OrbRingHit(uint16_t obj);                                       /* $034028 a5 */
void OrbRingSpin(uint16_t obj);                                      /* $034040 a5 */
void OrbRingBob(uint16_t obj);                                       /* $0340B0 a5 */
void OrbRingPlace(uint16_t obj);                                     /* $0340DA a5 */
void OrbRingState(uint16_t obj);                                     /* $034178 a5 */
void OrbRingInit(uint16_t obj);                                      /* $034198 a5 */
void OrbRingNone(uint16_t obj);                                      /* $034270 a5 */
void OrbRingStart(uint16_t obj);                                     /* $034274 a5 */
void OrbRingArrive(uint16_t obj);                                    /* $03429E a5 */
void OrbRingTilt(uint16_t obj);                                      /* $0342BE a5 */
void OrbRingWait(uint16_t obj);                                      /* $0342D6 a5 */
void OrbRingFire(uint16_t obj);                                      /* $0342F6 a5 */
void OrbRingSlow(uint16_t obj);                                      /* $034340 a5 */
void OrbRingPause(uint16_t obj);                                     /* $03439C a5 */
void OrbRingSpeedUp(uint16_t obj);                                   /* $0343AA a5 */

/* ---- stage 2's boss with the flail (enemies_flail.c) ---- */
void Flail(uint16_t obj);                                            /* $0394D8 a5 */
void FlailClear(uint16_t obj);                                       /* $03954C a5 */
void FlailBuild(uint16_t obj);                                       /* $039572 a5 */
void FlailWalkIn(uint16_t obj);                                      /* $0396D2 a5 */
void FlailIntro(uint16_t obj);                                       /* $039720 a5 */
void FlailIntroMessage(uint16_t obj);                                /* $039758 a5 */
void FlailDie(uint16_t obj);                                         /* $0397C4 a5 */
void FlailDeathFlash(uint16_t obj);                                  /* $03987C a5 */
void FlailFade(uint16_t obj);                                        /* $03989E a5 */
void FlailGone(uint16_t obj);                                        /* $0398B4 a5 */
void FlailIdle(uint16_t obj);                                        /* $0398FE a5 */
void FlailTired(uint16_t obj);                                       /* $0399A8 a5 */
void FlailWalk(uint16_t obj);                                        /* $0399E8 a5 */
void FlailJumpStart(uint16_t obj);                                   /* $039A6A a5 */
void FlailCrouch(uint16_t obj);                                      /* $039A8A a5 */
void FlailJump(uint16_t obj);                                        /* $039ABE a5 */
void FlailCrouchPose(uint16_t obj);                                  /* $039B04 a5 */
void FlailWindUp(uint16_t obj);                                      /* $039B38 a5 */
void FlailDash(uint16_t obj);                                        /* $039B70 a5 */
void FlailSpin(uint16_t obj);                                        /* $039C4C a5 */
void FlailSpinEnd(uint16_t obj);                                     /* $039CAE a5 */
void FlailLeapPose(uint16_t obj);                                    /* $039D02 a5 */
void FlailLeap(uint16_t obj);                                        /* $039D44 a5 */
void FlailLand(uint16_t obj);                                        /* $039DEA a5 */
void FlailWalkPose(uint16_t obj);                                    /* $039E20 a5 */
void FlailUpdateAim(uint16_t obj);                                   /* $039E5A a5 */
void FlailUpdate(uint16_t obj);                                      /* $039E5E a5 */
void FlailFace(uint16_t obj);                                        /* $039E76 a5 */
void FlailFlipLeft(uint16_t obj);                                    /* $039E90 a5 */
void FlailPriority(uint16_t obj);                                    /* $039EC0 a5 */
void FlailBlink(uint16_t obj);                                       /* $039F20 a5 */
void FlailCamB(uint16_t obj);                                        /* $039F3A a5 */
void FlailAimBack(uint16_t obj);                                     /* $039FF6 a5 */
void FlailHead(uint16_t obj);                                        /* $03A010 a5 */
void FlailDebris(uint16_t obj);                                      /* $03A122 a5 */
void FlailPose(uint16_t obj, uint32_t seq);                          /* $03A172 a5, a1 */
void FlailTween(uint16_t obj, uint32_t pose, uint16_t frames);       /* $03A2CC a5, a0, d3.w */

/* ---- the shelled boss's head and poses (enemies_shogun.c) ---- */
void ShogunHeadPlace(uint16_t obj);                                  /* $03A010 a5 */
void ShogunSmoke(uint16_t obj);                                      /* $03A122 a5 */
void ShogunScript(uint16_t obj, uint32_t script);                    /* $03A172 a5, a1 */
void ShogunTween(uint16_t obj, uint32_t pose, uint16_t frames);      /* $03A2CC a5, a0, d3.w */

/* ---- Madam Barbar, its grabbers and bouncers (enemies_barbar.c) ---- */
void CameraBClamp(void);                                             /* $035614 */
void Barbar(uint16_t obj);                                           /* $03A47C a5 */
void BarbarInit(uint16_t obj);                                       /* $03A4FE a5 */
void BarbarStart(uint16_t obj);                                      /* $03A51C a5 */
void BarbarEnter(uint16_t obj);                                      /* $03A604 a5 */
void BarbarRoar(uint16_t obj);                                       /* $03A640 a5 */
void BarbarWaitMessage(uint16_t obj);                                /* $03A66A a5 */
void BarbarDying(uint16_t obj);                                      /* $03A6AE a5 */
void BarbarDead(uint16_t obj);                                       /* $03A6F6 a5 */
void BarbarRest(uint16_t obj);                                       /* $03A74A a5 */
void BarbarIdle(uint16_t obj);                                       /* $03A79C a5 */
void BarbarWalkLeft(uint16_t obj);                                   /* $03A806 a5 */
void BarbarWalkRight(uint16_t obj);                                  /* $03A882 a5 */
void BarbarBite(uint16_t obj);                                       /* $03A908 a5 */
void BarbarSpawn(uint16_t obj);                                      /* $03A9CE a5 */
void BarbarPlace(uint16_t obj);                                      /* $03A9F2 a5 */
void BarbarWobble(uint16_t obj);                                     /* $03AA86 a5 */
void BarbarLayers(uint16_t obj);                                     /* $03AAF2 a5 */
void BarbarJaws(uint16_t obj);                                       /* $03AB16 a5 */
void BarbarJaw(uint16_t at);                                         /* $03AB20 a0 */
void BarbarStepSound(uint16_t obj);                                  /* $03AB4C a5 */
void BarbarCamera(uint16_t obj);                                     /* $03AB64 a5 */
void BarbarBlast(uint16_t obj);                                      /* $03AB82 a5 */
void BarbarScript(uint16_t obj, uint32_t script);                    /* $03ABE4 a5, a1 */
void BarbarTween(uint16_t obj, uint32_t pose, uint16_t frames);      /* $03AD8E a5, a0, d3.w */
void BarbarPoseSet(uint16_t obj, uint32_t pose);                     /* $03ADA4 a5, a0 */
void BarbarSpawnGrabber(uint16_t obj);                               /* $03ADB0 a5 */
void Grabber(uint16_t obj);                                          /* $03AE36 a5 */
uint16_t GrabberTileBelow(uint16_t obj, uint16_t *x, uint16_t *y, uint16_t *word);   /* $03B014 a5 -> d2.w, d0.w, d1.w, d3.w */
void BarbarDust(uint16_t obj);                                       /* $03B01E a5 */
void BarbarSpawnSpitball(uint16_t obj);                               /* $03B068 a5 */
void Spitball(uint16_t obj);                                          /* $03B0C0 a5 */

/* ---- Joker and its eggs (enemies_joker.c) ---- */
void Joker(uint16_t obj);                                            /* $03B29E a5 */
void JokerInit(uint16_t obj);                                        /* $03B30E a5 */
void JokerColumns(uint16_t obj);                                     /* $03B330 a5 */
void JokerIntroWait(uint16_t obj);                                   /* $03B420 a5 */
void JokerIntroMessage(uint16_t obj);                                /* $03B434 a5 */
void JokerIntroEnd(uint16_t obj);                                    /* $03B446 a5 */
void JokerFadeOut(uint16_t obj);                                     /* $03B52E a5 */
void JokerDieFall(uint16_t obj);                                     /* $03B56A a5 */
void JokerFadeIn(uint16_t obj);                                      /* $03B5D4 a5 */
void JokerGone(uint16_t obj);                                        /* $03B5E8 a5 */
void JokerBlast(uint16_t obj);                                       /* $03B602 a5 */
void JokerTint(uint16_t obj);                                        /* $03B68E a5 */
void JokerRecoverStart(uint16_t obj);                                /* $03B6F8 a5 */
void JokerRecover(uint16_t obj);                                     /* $03B704 a5 */
void JokerStand(uint16_t obj);                                       /* $03B748 a5 */
void JokerJump(uint16_t obj);                                        /* $03B7CE a5 */
void JokerJumpStep(uint16_t obj);                                    /* $03B7E0 a5 */
void JokerJumpFall(uint16_t obj);                                    /* $03B808 a5 */
void JokerLand(uint16_t obj);                                        /* $03B84E a5 */
void JokerHop(uint16_t obj);                                         /* $03B8BE a5 */
void JokerLeap(uint16_t obj);                                        /* $03B91A a5 */
void JokerStomp(uint16_t obj);                                       /* $03B978 a5 */
void JokerSquat(uint16_t obj);                                       /* $03B9B4 a5 */
void JokerSquashStep(uint16_t obj);                                  /* $03B9D0 a5 */
void JokerSpring(uint16_t obj);                                      /* $03B9F0 a5 */
void JokerPlace(uint16_t obj);                                       /* $03BA1A a5 */
void JokerHeight(uint16_t obj);                                      /* $03BC7A a5 */
void JokerSlow(uint16_t obj);                                        /* $03BC8E a5 */
void JokerScript(uint16_t obj, uint32_t script);                     /* $03BCB4 a5, a1 */
void JokerTween(uint16_t obj, uint32_t pose, uint16_t frames);       /* $03BDF4 a5, a0, d3.w */
void JokerLayEgg(uint16_t obj);                                      /* $03BE16 a5 */
void Egg(uint16_t obj);                                              /* $03BE84 a5 */

/* ---- Flying Neo (enemies_neo.c) ---- */
void Neo(uint16_t obj);                                              /* $03BFF6 a5 */
void NeoInit(uint16_t obj);                                          /* $03C0D0 a5 */
void NeoClearTiles(void);                                            /* $03C110 */
void NeoRows(uint16_t obj);                                          /* $03C156 a5 */
void NeoStart(uint16_t obj);                                         /* $03C168 a5 */
void NeoEnter(uint16_t obj);                                         /* $03C29C a5 */
void NeoRoar(uint16_t obj);                                          /* $03C2C0 a5 */
void NeoWait(uint16_t obj);                                          /* $03C2DA a5 */
void NeoDieBurst(uint16_t obj);                                      /* $03C31C a5 */
void NeoPartsOff(uint16_t obj);                                      /* $03C356 a5 */
void NeoPartBurst(uint16_t part);                                    /* $03C36A a0 */
void NeoHitBox(uint16_t obj);                                        /* $03C390 a5 */
void NeoDieBurstBack(uint16_t obj);                                  /* $03C3AE a5 */
void NeoDieBody(uint16_t obj);                                       /* $03C3E2 a5 */
void NeoDieSparks(uint16_t obj);                                     /* $03C428 a5 */
void NeoDieWait(uint16_t obj);                                       /* $03C4CA a5 */
void NeoDieScroll(uint16_t obj);                                     /* $03C4DE a5 */
void NeoPlayerControlled(uint16_t obj);                              /* $03C4E2 a5 */
void NeoFly(uint16_t obj);                                           /* $03C592 a5 */
void NeoSteer(uint16_t obj, uint16_t dist, uint16_t dx);             /* $03C5BC a5, d0.w, d1.w */
void NeoDashCheck(uint16_t obj, uint16_t dist, uint16_t rnd);        /* $03C660 a5, d0.w, d6.w */
void NeoBob(uint16_t obj);                                           /* $03C688 a5 */
void NeoTurn(uint16_t obj);                                          /* $03C71A a5 */
void NeoReturn(uint16_t obj);                                        /* $03C7B2 a5 */
void NeoSwoop(uint16_t obj);                                         /* $03C7F2 a5 */
void NeoSwoopDown(uint16_t obj);                                     /* $03C870 a5 */
void NeoSwoopUp(uint16_t obj);                                       /* $03C8EC a5 */
void NeoDive(uint16_t obj);                                          /* $03C94A a5 */
void NeoClawArt(uint16_t claw);                                      /* $03C9C0 a0 */
uint16_t NeoTailDistance(uint16_t obj, uint16_t *dx);                /* $03C9E0 a5 -> d0.w, d1.w */
void NeoPlace(uint16_t obj);                                         /* $03C9F0 a5 */
void NeoTail(uint16_t obj);                                          /* $03CA3C a5 */
void NeoFadeStep(uint16_t obj);                                      /* $03CB40 a5 */
void NeoScroll(uint16_t obj);                                        /* $03CB98 a5 */
void NeoBlankTiles(uint16_t obj);                                    /* $03CC56 a5 */
void NeoHeading(uint16_t obj);                                       /* $03CDAE a5 */
void NeoFace(uint16_t obj);                                          /* $03CE14 a5 */
uint16_t NeoParts(uint16_t slot, uint32_t desc, uint16_t n, uint16_t type, uint16_t attr);   /* $03CECA a0, a1, d7.w, d0.w, d2.w -> a0 */
void NeoScript(uint16_t obj, uint32_t script);                       /* $03CF0A a5, a1 */
void NeoTween(uint16_t obj, uint32_t pose, uint16_t frames);         /* $03CFE8 a5, a0, d3.w */

/* ---- objects no stage spawns (enemies_unused.c) ---- */
void Unused31C(uint16_t obj);                                        /* $02FC26 a5 */
void Floater(uint16_t obj);                                          /* $02FCF6 a5 */

/* ---- called, not ported yet (test/stubs_enemies.c has their recorded stand-ins) ---- */
int sub_0E2F6(uint16_t angle, uint16_t x, uint16_t y);              /* d4.w, d5.w, d6.w -> Z, a spark off at an angle, Z when a slot was found */
void sub_2690E(uint16_t obj);                                        /* a5, a type $354 object at $C680 */
void sub_2AFDE(uint16_t slot, uint16_t obj, uint16_t angle, uint16_t dx, uint16_t dy);   /* a0, a5, d0.w, d1.w, d2.w, a type $50 shot */
void sub_2B60C(uint16_t slot, uint16_t obj, uint16_t dx, uint16_t dy);   /* a0, a5, d1.w, d2.w, a type $54 shot */
