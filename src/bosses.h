/* The routines in $03D0AE-$04912D, the bosses' objects (Caterpillar, Xi-Tiger, Deep Strider,
 * Gusthead, Snake, the type $1C0 family, Sunset Sting, Viblack, Back Stringer, Epsilon 1,
 * Sharpsteel) and their parts. Included from game.h, the comments' format is game.h's. */
#pragma once

#define BOSS_SINES 0x01B514u        /* words, $200 bytes a turn, x's from +0, y's from -$80 */

/* ---- the jumps through the state tables (bosses_common.c) ---- */
void BossState(uint16_t obj, uint32_t table, uint32_t base);         /* (a helper, word offsets from base) */
void BossStateRel(uint16_t obj, uint32_t table);                     /* (a helper, each entry from itself) */

/* ---- the Caterpillar (bosses_caterpillar.c) ---- */
void Caterpillar(uint16_t obj);                                      /* $03D0AE a5 */
void CaterpillarStart(uint16_t obj);                                 /* $03D0C2 a5 */
uint16_t CaterpillarSegments(uint16_t slot, uint32_t *list, uint16_t count);   /* $03D16C a0, d7.w -> a0, a1 */
void CaterpillarWave(uint16_t obj);                                  /* $03D0CA a5 */
void SegmentOnWave(uint16_t obj);                                    /* $03D450 a5 */
void SegmentShooter(uint16_t obj);                                   /* $03D1F4 a5 */
int ShotSlotD280(uint16_t *slot);                                    /* $03D4AC -> Z, a0 */
void SegmentFour(uint16_t obj);                                      /* $03D2F8 a5 */
void SegmentTwo(uint16_t obj);                                       /* $03D38A a5 */
void SegmentShip(uint16_t obj);                                      /* $03D412 a5 */
void CaterpillarShip(uint16_t obj);                                  /* $03D4B6 a5 */
void ShipStart(uint16_t obj);                                        /* $03D562 a5 */
void ShipTurnStart(uint16_t obj);                                    /* $03D630 a5 */
void ShipTurns(uint16_t obj);                                        /* $03D654 a5 */
void ShipLeave(uint16_t obj);                                        /* $03D6B4 a5 */
void ShipFly(uint16_t obj);                                          /* $03D6D4 a5 */
void ShipDefeat(uint16_t obj);                                       /* $03D6DA a5 */
void ShipBreakUp(uint16_t obj);                                      /* $03D726 a5 */
void ShipSteer(uint16_t obj);                                        /* $03D78C a5 */

/* ---- Gusthead (bosses_gusthead.c) ---- */
void GustheadSegment(uint16_t obj);                                  /* $040070 a5 */
void SegmentLoose(uint16_t obj);                                     /* $040132 a5 */
void SegmentLooseFall(uint16_t obj);                                 /* $04016A a5 */
void SegmentMapping(uint16_t obj);                                   /* $04051C a5 */
void DebrisWindSpawn(void);                                          /* $04019A */
void DebrisWind(uint16_t obj);                                       /* $04022E a5 */
void DebrisEdgeSpawn(void);                                          /* $04028E */
void DebrisMapping(uint16_t slot);                                   /* $0402F8 a0 */
void DebrisEdge(uint16_t obj);                                       /* $040328 a5 */
void DebrisEdgeStart(uint16_t obj);                                  /* $04036A a5 */
void DebrisEdgeFly(uint16_t obj);                                    /* $040396 a5 */
void DebrisFlip(uint16_t obj);                                       /* $0403D8 a5 */
void DebrisBurstSpawn(uint16_t obj);                                 /* $0403F0 a5 */
void DebrisBurst(uint16_t obj);                                      /* $04046C a5 */
void GustheadDrift(void);                                            /* $04058A */
void GustheadJointsTurn(void);                                       /* $0405A8 */
void GustheadArms(uint16_t obj);                                     /* $04065A a5 */
void GustheadClear(uint16_t obj);                                    /* $03F2B8 a5 */
void GustheadStart(uint16_t obj);                                    /* $03F2D0 a5 */
void GustheadAppear(uint16_t obj);                                   /* $03F3C8 a5 */
void GustheadBlinkSlow(uint16_t obj);                                /* $03F3D4 a5 */
void GustheadBlinkFast(uint16_t obj);                                /* $03F3F6 a5 */
void GustheadArmsIn(uint16_t obj);                                   /* $03F44C a5 */
void GustheadSlow(uint16_t obj);                                     /* $03F48A a5 */
void GustheadReady(uint16_t obj);                                    /* $03F4C2 a5 */
void GustheadWindStart(uint16_t obj);                                /* $03F564 a5 */
void GustheadWindDown(uint16_t obj);                                 /* $03F5A2 a5 */
void GustheadSwingIn(uint16_t obj);                                  /* $03F5EE a5 */
void GustheadFollow(uint16_t obj);                                   /* $03F62C a5 */
void GustheadMoveY(uint16_t obj);                                    /* $03F686 a5 */
void GustheadBob(uint16_t obj);                                      /* $03F6AE a5 */
void GustheadSwing(void);                                            /* $03F6D2 */
void GustheadSwingEdge(uint16_t obj);                                /* $03F6F0 a5 */
void GustheadSwingCount(uint16_t obj);                               /* $03F718 a5 */
void GustheadSwingOut(uint16_t obj);                                 /* $03F748 a5 */
void GustheadWindEnd(uint16_t obj);                                  /* $03F77E a5 */
void Gusthead(uint16_t obj);                                         /* $03F1A0 a5 */
void GustheadFrame(uint16_t obj);                                    /* $03F1A4 a5 */
void GustheadChoose(uint16_t obj);                                   /* $03F4EA a5 */
void GustheadSweepStart(uint16_t obj);                               /* $03F79A a5 */
void GustheadSweepTurn(uint16_t obj);                                /* $03F7E2 a5 */
void GustheadSweep(uint16_t obj);                                    /* $03F854 a5 */
void GustheadSweepGoal(uint16_t obj);                                /* $03F898 a5 */
void GustheadSlamSparks(uint16_t obj);                               /* $03F8BC a5 */
void GustheadSweepSpeed(uint16_t obj);                               /* $03F93E a5 */
void GustheadSweepEnd(uint16_t obj);                                 /* $03F97A a5 */
void GustheadSweepRest(uint16_t obj);                                /* $03F9DE a5 */
void GustheadDiveStart(uint16_t obj);                                /* $03FA2A a5 */
void GustheadDiveSpin(uint16_t obj);                                 /* $03FA42 a5 */
void GustheadDiveWarn(uint16_t obj);                                 /* $03FA7C a5 */
void GustheadDiveBlink(uint16_t obj);                                /* $03FAB2 a5 */
void GustheadDiveOff(uint16_t obj);                                  /* $03FAEE a5 */
void GustheadDiveSlow(uint16_t obj);                                 /* $03FB2E a5 */
void GustheadDiveShow(uint16_t obj);                                 /* $03FB70 a5 */
void GustheadDiveEnd(uint16_t obj);                                  /* $03FBA2 a5 */
void GustheadHalfStart(uint16_t obj);                                /* $03FBCA a5 */
void GustheadHalfWait(uint16_t obj);                                 /* $03FBEC a5 */
void GustheadRetreatStart(uint16_t obj);                             /* $03FC1A a5 */
void GustheadRetreatSpin(uint16_t obj);                              /* $03FC32 a5 */
void GustheadRetreatBlink(uint16_t obj);                             /* $03FC6E a5 */
void GustheadRetreatOff(uint16_t obj);                               /* $03FCAA a5 */
void GustheadRetreatSlow(uint16_t obj);                              /* $03FCD6 a5 */
void GustheadRetreatShow(uint16_t obj);                              /* $03FD18 a5 */
void GustheadRetreatEnd(uint16_t obj);                               /* $03FD4A a5 */
void GustheadFinalChoose(uint16_t obj);                              /* $03FD76 a5 */
void GustheadFinalStart(uint16_t obj);                               /* $03FD86 a5 */
void GustheadFinalTurn(uint16_t obj);                                /* $03FDCE a5 */
void GustheadFinalBlow(uint16_t obj);                                /* $03FDF4 a5 */
void GustheadFinalWait(uint16_t obj);                                /* $03FE3C a5 */
void GustheadFinalMarker(uint16_t obj);                              /* $03FE6C a5 */
void GustheadFinalBack(uint16_t obj);                                /* $03FECE a5 */
void GustheadDefeat(uint16_t obj);                                   /* $03FEF2 a5 */
void GustheadDefeatSlow(uint16_t obj);                               /* $03FF00 a5 */
void GustheadDefeatFall(uint16_t obj);                               /* $03FF1E a5 */
void GustheadDefeatSparks(uint16_t obj);                             /* $03FF46 a5 */
void GustheadDefeatTint(uint16_t obj);                               /* $03FFE4 a5 */
void GustheadTint(void);                                             /* $03FFFE */
void GustheadDefeatHold(uint16_t obj);                               /* $040018 a5 */
void GustheadDefeatFade(uint16_t obj);                               /* $040026 a5 */
void GustheadDefeatStop(uint16_t obj);                               /* $040040 a5 */
void GustheadDefeatGone(uint16_t obj);                               /* $040060 a5 */

/* ---- the Snake (bosses_snake.c) ---- */
void Snake(uint16_t obj);                                            /* $04079E a5 */
void SnakeStart(uint16_t obj);                                       /* $040854 a5 */
void SnakeEnter(uint16_t obj);                                       /* $040942 a5 */
void SnakeRoam(uint16_t obj);                                        /* $04096C a5 */
void SnakeRoamGoal(uint16_t obj);                                    /* $04098C a5 */
void SnakeRoamSpeed(void);                                           /* $0409F0 */
void SnakeLow(uint16_t obj);                                         /* $040A20 a5 */
void SnakeLeave(uint16_t obj);                                       /* $040A48 a5 */
void SnakeDefeat(uint16_t obj);                                      /* $040A6E a5 */
void SnakeBreakUp(uint16_t obj);                                     /* $040AB8 a5 */
void SnakePart(uint16_t obj);                                        /* $040AF6 a5 */
void SnakePartLow(uint16_t obj);                                     /* $040B58 a5 */
void SnakePartWait(uint16_t obj);                                    /* $040B9C a5 */
void SnakePiece(uint16_t obj, uint16_t slot);                        /* $040BAA a5, a0 */
void SnakeSteer(uint16_t obj);                                       /* $040BFC a5 */
void SnakeMapping(uint16_t obj);                                     /* $040C82 a5 */

/* ---- Epsilon 1 (bosses_epsilon.c) ---- */
void EpsilonShotCheck(uint16_t obj);                                 /* $0477D8 a5 */
void SpreadShot(uint16_t obj);                                       /* $047146 a5 */
void SpreadWait(uint16_t obj);                                       /* $04719E a5 */
void SpreadTrail(uint16_t obj);                                      /* $0471AA a5 */
void SpreadBlink(uint16_t obj);                                      /* $047220 a5 */
void SpreadDropBeam(void);                                           /* $0472AA */
void BarrageEmitter(uint16_t obj);                                   /* $0472C0 a5 */
void EmitterStart(uint16_t obj);                                     /* $0472D8 a5 */
void EmitterWait(uint16_t obj);                                      /* $0472E4 a5 */
void EmitterFire(uint16_t obj);                                      /* $0472F6 a5 */
void BarrageRowSet(uint16_t slot);                                   /* $04734A a0 */
void EmitterEnd(uint16_t obj);                                       /* $047374 a5 */
void BarrageRow(uint16_t obj);                                       /* $047382 a5 */
void BarrageRowFall(uint16_t obj);                                   /* $04739E a5 */
void BarrageRowOpen(uint16_t obj);                                   /* $0473C8 a5 */
void EpsilonOpening(uint16_t obj);                                   /* $047B8E a5 */
void OpeningStart(uint16_t obj);                                     /* $047BA2 a5 */
void OpeningGo(uint16_t obj);                                        /* $047BD4 a5 */
void OpeningRound(uint16_t obj);                                     /* $047BEA a5 */
void OpeningEnd(uint16_t obj);                                       /* $047C0E a5 */
void EpsilonRing(uint16_t obj);                                      /* $046D68 a5 */
void RingStart(uint16_t obj);                                        /* $046DBC a5 */
void RingChase(uint16_t obj);                                        /* $046DE6 a5 */
void RingTurn(uint16_t obj);                                         /* $046E30 a5 */
void RingBeam(uint16_t obj);                                         /* $046EA2 a5 */
void RingFollow(uint16_t obj);                                       /* $046F1E a5 */
void RingRound(uint16_t obj);                                        /* $046F3A a5 */
void RingDealStart(uint16_t obj);                                    /* $046F80 a5 */
void RingShuffle(uint16_t obj);                                      /* $046FA2 a5 */
void RingTake(uint16_t obj);                                         /* $046FE0 a5 */
void RingDrop(uint16_t obj);                                         /* $04700A a5 */
void RingEmit(uint16_t obj);                                         /* $047068 a5 */
void RingReset(uint16_t obj);                                        /* $0470BC a5 */
void SpreadSet5(uint16_t obj);                                       /* $0470C2 a5 */
void SpreadSet11(uint16_t obj);                                      /* $0470CC a5 */
void EpsilonPillar(uint16_t obj);                                    /* $047486 a5 */
void PillarWait(uint16_t obj);                                       /* $047508 a5 */
void PillarRise(uint16_t obj);                                       /* $047532 a5 */
void PillarPlace(uint16_t obj);                                      /* $0475C4 a5 */
void PillarShow(uint16_t obj);                                       /* $0475FA a5 */
void PillarPhaseClear(uint16_t obj);                                 /* $04765A a5 */
void PillarPhase(uint16_t obj, uint16_t phase);                      /* $04765C a5, d0.w */
void PillarUp(uint16_t obj);                                         /* $04766C a5 */
void PillarEnd(uint16_t obj);                                        /* $0476F4 a5 */
void PillarFall(uint16_t obj);                                       /* $047700 a5 */
void PillarSink(uint16_t obj);                                       /* $047754 a5 */
void PillarBlast(uint16_t obj);                                      /* $04779E a5 */
void PillarGone(uint16_t obj);                                       /* $0477CE a5 */

/* ---- Viblack's chain (bosses_viblack.c) ---- */
void ChainHead(uint16_t obj);                                        /* $0444C2 a5 */
void ChainLink(uint16_t obj);                                        /* $044628 a5 */

/* ---- Back Stringer (bosses_backstringer.c) ---- */
void StringerDrop(uint16_t obj);                                     /* $045696 a5 */

/* ---- objects of the range that belong to no boss (bosses_misc.c) ---- */
void Bouncer(uint16_t obj);                                          /* $03F114 a5 */
void BouncerLand(uint16_t obj);                                      /* $03F182 a5 */

/* ---- called, not ported yet (test/stubs_bosses.c has their recorded stand-ins) ---- */
void sub_2A418(uint16_t obj);
uint16_t sub_30670(uint16_t kind, uint16_t side, uint16_t x, uint16_t y, uint16_t obj);   /* d3.w, d4.w, d5.w, d6.w, a5 -> a0 */
