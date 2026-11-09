/* The routines in $03D0AE-$04912D, the bosses' objects (Caterpillar, Xi-Tiger, Deep Strider,
 * Gusthead, Snake, the type $1C0 family, Sunset Sting, Viblack, Back Stringer, Epsilon 1,
 * Sharpsteel) and their parts. Included from game.h, the comments' format is game.h's. */
#pragma once

#define BOSS_SINES 0x01B514u        /* words, $200 bytes a turn, x's from +0, y's from -$80 */

/* ---- the jumps through the state tables (bosses_common.c) ---- */
void BossState(uint16_t obj, uint32_t table, uint32_t base);         /* (a helper, word offsets from base) */
void BossStateRel(uint16_t obj, uint32_t table);                     /* (a helper, each entry from itself) */
void CamBClamp(void);                                                /* (loc_35614, reached by jmp, bosses_tiger.c) */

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

/* ---- the metasprite code reached by jmp (bosses_tiger.c) ---- */
void JointSteps(uint16_t frames, uint32_t pose, uint32_t rest, uint16_t joints, uint16_t count);   /* (loc_348AA, d3, a0, a1, a2, d7) */

/* ---- Xi-Tiger (bosses_tiger.c) ---- */
void XiTiger(uint16_t obj);                                          /* $03D814 a5 */
void TigerClear(uint16_t obj);                                       /* $03D8B2 a5 */
void TigerStart(uint16_t obj);                                       /* $03D8CE a5 */
void TigerDrop(uint16_t obj);                                        /* $03D9D0 a5 */
void TigerLand(uint16_t obj);                                        /* $03DA3E a5 */
void TigerRoar(uint16_t obj);                                        /* $03DA72 a5 */
void TigerWaitTimer(uint16_t obj);                                   /* $03DA94 a5 */
void TigerIdle(uint16_t obj);                                        /* $03DB48 a5 */
void TigerChargeWind(uint16_t obj);                                  /* $03DBE6 a5 */
void TigerCharge(uint16_t obj);                                      /* $03DC32 a5 */
void TigerPounceWait(uint16_t obj);                                  /* $03DCA8 a5 */
void TigerSwipe(uint16_t obj);                                       /* $03DCE6 a5 */
void TigerLeapCrouch(uint16_t obj);                                  /* $03DD8C a5 */
void TigerLeapUp(uint16_t obj);                                      /* $03DDC4 a5 */
void TigerLeapFall(uint16_t obj);                                    /* $03DE08 a5 */
void TigerLeapLand(uint16_t obj);                                    /* $03DE70 a5 */
void TigerDefeatStart(uint16_t obj);                                 /* (loc_3DEBA, in XiTiger) */
void TigerDefeatFly(uint16_t obj);                                   /* $03DF12 a5 */
void TigerDefeatShake(uint16_t obj);                                 /* $03DF7C a5 */
void TigerDefeatTint(uint16_t obj);                                  /* $03DFD2 a5 */
void TigerDefeatHold(uint16_t obj);                                  /* $03E014 a5 */
void TigerDefeatFade(uint16_t obj);                                  /* $03E02E a5 */
void TigerDefeatGone(uint16_t obj);                                  /* $03E042 a5 */
void TigerPlace(uint16_t obj);                                       /* $03E050 a5 */
uint16_t TigerFace(uint16_t obj);                                    /* $03E062 a5 -> d0.w */
void TigerSides(uint16_t obj);                                       /* $03E076 a5 */
void TigerMapByFrame(uint16_t obj);                                  /* $03E0DC a5 */
void TigerFlanks(uint16_t obj);                                      /* $03E0F6 a5 */
void TigerFlank(uint16_t which, uint16_t slot, uint16_t obj);        /* $03E134 d1.w, a0, a5 */
void TigerCameraB(uint16_t obj);                                     /* $03E18C a5 */
void TigerCameraBY(uint16_t obj);                                    /* $03E198 a5 */
void TigerTint(uint16_t obj);                                        /* $03E1AA a5 */
void TigerAnimate(uint32_t script, uint16_t obj);                    /* $03E21C a1, a5 */
void TigerPoseSet(uint16_t frames, uint32_t pose, uint16_t obj);     /* $03E3B0 d3.w, a0, a5 */
void TigerLayout(uint32_t layout);                                   /* $03E3C6 a0 */

/* ---- Deep Strider (bosses_strider.c) ---- */
void DeepStrider(uint16_t obj);                                      /* $03E582 a5 */
void StriderClear(uint16_t obj);                                     /* $03E5F4 a5 */
void StriderClearObjects(void);                                      /* $03E5FC */
void StriderStart(uint16_t obj);                                     /* $03E60A a5 */
void StriderDescend(uint16_t obj);                                   /* $03E6A0 a5 */
void StriderLandWait(uint16_t obj);                                  /* $03E6E4 a5 */
void StriderJumpIn(uint16_t obj);                                    /* $03E700 a5 */
void StriderJumpRest(uint16_t obj);                                  /* $03E71A a5 */
void StriderHop(uint16_t obj);                                       /* $03E776 a5 */
void StriderTurnIn(uint16_t obj);                                    /* $03E7B6 a5 */
void StriderStance(uint16_t obj);                                    /* $03E7E8 a5 */
void StriderWaitTimer(uint16_t obj);                                 /* $03E7F2 a5 */
void StriderCrouch(uint16_t obj);                                    /* $03E8A6 a5 */
void StriderCrouchWait(uint16_t obj);                                /* $03E8CE a5 */
void StriderLeap(uint16_t obj);                                      /* $03E90A a5 */
void StriderStand(uint16_t obj);                                     /* $03E99A a5 */
void StriderFly(uint16_t obj);                                       /* $03EA20 a5 */
void StriderFlyDown(uint16_t obj);                                   /* $03EAF2 a5 */
void StriderJumpOver(uint16_t obj);                                  /* $03EB5A a5 */
void StriderDefeatStart(uint16_t obj);                               /* (loc_3EBCA, in DeepStrider) */
void StriderDefeatRise(uint16_t obj);                                /* $03EC2E a5 */
void StriderDefeatFall(uint16_t obj);                                /* $03EC7A a5 */
void StriderDefeatWait(uint16_t obj);                                /* $03ECB6 a5 */
void StriderDefeatGone(uint16_t obj);                                /* $03ED18 a5 */
void StriderDefeatSparks(uint16_t obj);                              /* $03ED26 a5 */
void StriderDust(uint16_t obj);                                      /* $03ED9C a5 */
void StriderJumpSet(uint16_t obj);                                   /* $03EDAA a5 */
uint16_t StriderGoalX(uint16_t obj);                                 /* $03EDFC a5 -> d0.w */
int StriderFlight(uint16_t obj);                                     /* $03EE1A a5 -> N */
void StriderParts(uint16_t obj);                                     /* $03EED8 a5 */
void StriderShot(uint16_t obj);                                      /* $03F062 a5 */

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
uint16_t GustheadDefeatSparks(uint16_t obj);                         /* $03FF46 a5 -> a0 */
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

/* ---- Epsilon 1's main (bosses_epsilon_main.c) ---- */
void EpsilonTintE(void);                                             /* $046016 */
void EpsilonTint(uint16_t obj);                                      /* $046ABC a5 */
void EpsilonChunks7E(void);                                          /* $04607E */
void EpsilonChunksBody(void);                                        /* $046062 */
void EpsilonChunksRest(void);                                        /* $046074 */
void EpsilonColumn(uint16_t n);                                      /* $047B08 d0.w */
void EpsilonDraw(uint16_t obj);                                      /* $047A0E a5 */
void EpsilonArmsScroll(void);                                        /* $047906 */
void EpsilonPaletteCycle(uint16_t obj);                              /* $0478C2 a5 */
void EpsilonFaceIdle(uint16_t obj);                                  /* $046B8A a5 */
void EpsilonFaceBack(uint16_t obj);                                  /* $046BF2 a5 */
void EpsilonFaceRight(uint16_t obj);                                 /* $046C08 a5 */
void EpsilonFaceLeft(uint16_t obj);                                  /* $046C1A a5 */
void EpsilonFaceCentre(uint16_t obj);                                /* $046C2C a5 */
void EpsilonFace(uint16_t obj);                                      /* $046B64 a5 */
void EpsilonEyeOpen(uint16_t eye, uint16_t obj);                     /* $046C8E a1, a5 */
void EpsilonEyeOut(uint16_t eye, uint16_t obj);                      /* $046CA6 a1, a5 */
void EpsilonEyeIn(uint16_t eye, uint16_t obj);                       /* $046CB8 a1, a5 */
void EpsilonEyeStill(uint16_t eye, uint16_t obj);                    /* $046CCA a1, a5 */
void EpsilonEyeBurst(uint16_t eye, uint16_t obj);                    /* $046CCC a1, a5 */
void EpsilonEyeShow(uint16_t eye, uint16_t obj);                     /* $046CF0 a1, a5 */
void EpsilonEyeSpark(uint16_t eye, uint16_t obj);                    /* $046D04 a1, a5 */
void EpsilonEyeSparkWait(uint16_t eye, uint16_t obj);                /* $046D5C a1, a5 */
void EpsilonEye(uint16_t eye, uint16_t obj);                         /* $046C5C a1, a5 */
uint16_t EpsilonAnglesEven(void);                                    /* $046674  -> d0.w */
void EpsilonFall(void);                                              /* $046692 */
void EpsilonLift(uint16_t obj);                                      /* $0477F8 a5 */
void EpsilonDrift(uint16_t obj);                                     /* $047832 a5 */
void EpsilonSpread11(uint16_t x, uint16_t y, uint16_t angle, uint16_t slot); /* $0463DC d0.w, d1.w, d2.w, a0 */
void EpsilonSpread5(uint16_t x, uint16_t y, uint16_t angle, uint16_t slot); /* $0463D2 d0.w, d1.w, d2.w, a0 */
void EpsilonWaitJobs(uint16_t obj);                                  /* $045D70 a5 */
void EpsilonWait(uint16_t obj);                                      /* $045D8E a5 */
void EpsilonStart(uint16_t obj);                                     /* $045D9A a5 */
void EpsilonChunksIn(uint16_t obj);                                  /* $046032 a5 */
void EpsilonScrollStart(uint16_t obj);                               /* $0461A6 a5 */
void EpsilonScrollWait(uint16_t obj);                                /* $0461BC a5 */
void EpsilonTintDown(uint16_t obj);                                  /* $046218 a5 */
void EpsilonMessage(uint16_t obj);                                   /* $04624A a5 */
void EpsilonWaitTimer(uint16_t obj);                                 /* $046264 a5 */
void EpsilonChoose(uint16_t obj);                                    /* $04627A a5 */
void EpsilonSpinStart(uint16_t obj);                                 /* $0462AC a5 */
void EpsilonSpinTo60(uint16_t obj);                                  /* $0462BC a5 */
void EpsilonSpinTo80(uint16_t obj);                                  /* $0462D4 a5 */
void EpsilonSettle(uint16_t obj);                                    /* $0462FC a5 */
void EpsilonRingCall(uint16_t obj);                                  /* $046320 a5 */
void EpsilonRingWait(uint16_t obj);                                  /* $046338 a5 */
void EpsilonShotSlot1(uint16_t obj);                                 /* $04634E a5 */
void EpsilonShotSlot2(uint16_t obj);                                 /* $046368 a5 */
void EpsilonSpreadFire(uint16_t obj);                                /* $046382 a5 */
void EpsilonSettle2(uint16_t obj);                                   /* $04645A a5 */
void EpsilonRingCall2(uint16_t obj);                                 /* $04647E a5 */
void EpsilonRingWait2(uint16_t obj);                                 /* $046496 a5 */
void EpsilonSettle3(uint16_t obj);                                   /* $0464FE a5 */
void EpsilonRise(uint16_t obj);                                      /* $04652E a5 */
void EpsilonSlots(uint16_t obj);                                     /* $046560 a5 */
void EpsilonPillarShots(uint16_t obj);                               /* $046590 a5 */
void EpsilonPillarsWait(uint16_t obj);                               /* $0465E0 a5 */
void EpsilonDropStart(uint16_t obj);                                 /* $04662E a5 */
void EpsilonDrop(uint16_t obj);                                      /* $04669C a5 */
void EpsilonLiftOff(uint16_t obj);                                   /* $046710 a5 */
void EpsilonPillarsDown(uint16_t obj);                               /* $04673E a5 */
void EpsilonLand(uint16_t obj);                                      /* $04676C a5 */
void EpsilonLandSettle(uint16_t obj);                                /* $04679C a5 */
void EpsilonHitStart(uint16_t obj);                                  /* $0467D8 a5 */
void EpsilonHitSpin(uint16_t obj);                                   /* $046806 a5 */
void EpsilonHitBounce(uint16_t obj);                                 /* $046818 a5 */
void EpsilonHitFall(uint16_t obj);                                   /* $046842 a5 */
void EpsilonHitWait(uint16_t obj);                                   /* $046866 a5 */
void EpsilonHitRise(uint16_t obj);                                   /* $046878 a5 */
void EpsilonHitEnd(uint16_t obj);                                    /* $04688C a5 */
void EpsilonDefeat(uint16_t obj);                                    /* $0468A0 a5 */
void EpsilonDefeatEyes(uint16_t obj);                                /* $0468BE a5 */
void EpsilonDefeatFall(uint16_t obj);                                /* $046912 a5 */
void EpsilonDefeatBurst(uint16_t obj);                               /* $046986 a5 */
void EpsilonDefeatShow(uint16_t obj);                                /* $0469B0 a5 */
void EpsilonPillarsBlow(uint16_t obj);                               /* $0469D6 a5 */
void EpsilonPillarPair(uint16_t obj);                                /* $0469E0 a5 */
void EpsilonPillarPairWait(uint16_t obj);                            /* $046A36 a5 */
void EpsilonPillarsGone(uint16_t obj);                               /* $046A54 a5 */
void EpsilonDefeatSparks(uint16_t obj);                              /* $046A80 a5 */
void EpsilonDefeatTint(uint16_t obj);                                /* $046A92 a5 */
void EpsilonDefeatClear(uint16_t obj);                               /* $046AD8 a5 */
void EpsilonDefeatFade(uint16_t obj);                                /* $046AF2 a5 */
void EpsilonWaitJobs2(uint16_t obj);                                 /* $046B12 a5 */
void EpsilonEndStart(uint16_t obj);                                  /* $046B2A a5 */
void EpsilonEndTimer(uint16_t obj);                                  /* $046B3C a5 */
void EpsilonEndGone(uint16_t obj);                                   /* $046B5A a5 */
void EpsilonState(uint16_t obj);                                     /* $045CE4 a5 */
void EpsilonChunks7E(void);                                          /* $04607E */
void EpsilonChunks94(void);                                          /* $046094 */
void EpsilonChunksAA(void);                                          /* $0460AA */
void EpsilonChunksC0(void);                                          /* $0460C0 */
void EpsilonChunksD6(void);                                          /* $0460D6 */
void EpsilonChunksEC(void);                                          /* $0460EC */
void EpsilonChunks102(void);                                         /* $046102 */
void EpsilonChunks118(void);                                         /* $046118 */
void EpsilonChunks12E(void);                                         /* $04612E */
void EpsilonChunks16A(void);                                         /* $04616A */

void Epsilon(uint16_t obj);                                          /* $045AD0 a5 */
void EpsilonSpin2Start(uint16_t obj);                                /* $04640A a5 */
void EpsilonSpin2To60(uint16_t obj);                                 /* $04641A a5 */
void EpsilonSpin2To80(uint16_t obj);                                 /* $046432 a5 */
void EpsilonSpin3Start(uint16_t obj);                                /* $0464AE a5 */
void EpsilonSpin3To60(uint16_t obj);                                 /* $0464BE a5 */
void EpsilonSpin3To80(uint16_t obj);                                 /* $0464D6 a5 */
void EpsilonWaitJobs3(uint16_t obj);                                 /* $046B1E a5 */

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

/* ---- Sharpsteel (bosses_sharpsteel.c) ---- */
void Sharpsteel(uint16_t obj);                                       /* $047C1C a5 */
void SharpsteelWaitTimer(uint16_t obj);                              /* $047C96 a5 */
void SharpsteelStart(uint16_t obj);                                  /* $047CA6 a5 */
void SharpsteelTest(uint16_t obj);                                   /* $047D3C a5 */
void SharpsteelDefeatWait(uint16_t obj);                             /* $047D80 a5 */
void SharpsteelRide(uint16_t obj);                                   /* $047DE8 a5 */
void SharpsteelRoar(uint16_t obj);                                   /* $047E02 a5 */
void SharpsteelLift(uint16_t obj);                                   /* $047E14 a5 */
void SharpsteelJump(uint16_t obj);                                   /* $047E36 a5 */
void SharpsteelLandWait(uint16_t obj);                               /* $047E64 a5 */
void SharpsteelGrab(uint16_t obj);                                   /* $047E98 a5 */
void SharpsteelGrabHold(uint16_t obj);                               /* $047EBC a5 */
void SharpsteelGrabEnd(uint16_t obj);                                /* $047EE2 a5 */
void SharpsteelSettle(uint16_t obj);                                 /* $047F02 a5 */
void SharpsteelCarriedPlace(uint16_t obj);                           /* $047F24 a5 */
void SharpsteelJumpSet(uint16_t obj);                                /* $047F3E a5 */
void SharpsteelFootOld(uint16_t obj);                                /* $047F9C a5 */
void SharpsteelFootY(uint16_t obj);                                  /* $047FA2 a5 */
void SharpsteelTrackFill(void);                                      /* $047FB4 */
void SharpsteelTrack(void);                                          /* $047FCA */
uint32_t SharpsteelWander(uint16_t obj);                             /* $047FE4 a5 -> a1 */
void SharpsteelHopSparks(uint16_t x, uint16_t count);                /* $04809A d5.w, d7.w */
void SharpsteelIdle(uint16_t obj);                                   /* $0480CC a5 */
void SharpsteelSlash(uint16_t obj);                                  /* $04814E a5 */
void SharpsteelBite(uint16_t obj);                                   /* $0481AC a5 */
void SharpsteelLeap(uint16_t obj);                                   /* $048246 a5 */
void SharpsteelOff(uint16_t obj);                                    /* $0482C2 a5 */
void SharpsteelDropRise(uint16_t obj);                               /* $048346 a5 */
void SharpsteelDropFall(uint16_t obj);                               /* $04837A a5 */
void SharpsteelBounce(uint16_t obj);                                 /* $0483EA a5 */
void SharpsteelHop(uint16_t obj);                                    /* $04843A a5 */
void SharpsteelHopLand(uint16_t obj);                                /* $04846E a5 */
void SharpsteelNothing(void);                                        /* $048484 */
void SharpsteelCarryWait(uint16_t obj);                              /* $0484E4 a5 */
void SharpsteelCarry(uint16_t obj);                                  /* $048534 a5 */
void SharpsteelCarryFly(uint16_t obj);                               /* $048582 a5 */
void SharpsteelCarryDrop(uint16_t obj);                              /* $0485AE a5 */
void SharpsteelCarryFall(uint16_t obj);                              /* $0485E8 a5 */
void SharpsteelBob(uint16_t obj);                                    /* $048604 a5 */
void SharpsteelSteerX(uint16_t obj);                                 /* $048652 a5 */
void SharpsteelPartsLow(uint16_t obj);                               /* $0486A4 a5 */
void SharpsteelPartsHigh(uint16_t obj);                              /* $0486B8 a5 */
void SharpsteelLegsAShow(uint16_t obj);                              /* $0486CC a5 */
void SharpsteelLegsAHide(uint16_t obj);                              /* $0486E6 a5 */
void SharpsteelLegsBShow(uint16_t obj);                              /* $048700 a5 */
void SharpsteelLegsBHide(uint16_t obj);                              /* $04871A a5 */
void SharpsteelClawsHarm(uint16_t damage, uint16_t obj);             /* $04874E d1.w, a5 */
void SharpsteelClawsSafe(uint16_t obj);                              /* $04879C a5 */
void SharpsteelHeadsHarm(uint16_t obj);                              /* $0487E4 a5 */
void SharpsteelHeadsSafe(uint16_t obj);                              /* $048802 a5 */
void SharpsteelClawMaps(uint16_t obj);                               /* $048820 a5 */
void SharpsteelClawsOpen(uint16_t obj);                              /* $048856 a5 */
void SharpsteelClawsClosed(uint16_t obj);                            /* $0488A0 a5 */
void SharpsteelBuckets24(void);                                      /* $04893A */
void SharpsteelBucketA(uint16_t bucket);                             /* $048940 d0.b */
void SharpsteelBucketB(uint16_t bucket);                             /* $048946 d0.b */
void SharpsteelTint(uint16_t obj);                                   /* $048988 a5 */
void SharpsteelAnimate(uint32_t script, uint16_t obj);               /* $0489F0 a1, a5 */
void SharpsteelAngles(uint16_t obj);                                 /* $048A78 a5 */
void SharpsteelPoseSet(uint16_t frames, uint32_t pose, uint16_t obj); /* $048B84 d3.w, a0, a5 */
void SharpsteelShards(void);                                         /* $048DA0 */
uint16_t SharpsteelShardRing(uint16_t speed, uint16_t count, uint16_t index, uint16_t *place);   /* $048DB4 d4.w, d7.w, d5.w -> d5.w, d6.w */
void SharpsteelShard(uint16_t obj);                                  /* $048E48 a5 */
void SharpsteelDefeatStart(uint16_t obj);                            /* (loc_48F62, in Sharpsteel) */
void SharpsteelPiece(uint16_t obj);                                  /* $049000 a5 */
void SharpsteelShells(uint16_t obj);                                 /* $049090 a5 */
void SharpsteelShell(uint32_t vy, uint16_t count, uint16_t obj);     /* $0490A6 d6, d7.w, a5 */
void SharpsteelShellPiece(uint16_t obj);                             /* $049100 a5 */

/* ---- Viblack's chain (bosses_viblack.c) ---- */
void ChainHead(uint16_t obj);                                        /* $0444C2 a5 */
void ChainLink(uint16_t obj);                                        /* $044628 a5 */
void Viblack(uint16_t obj);                                          /* $04398C a5 */
void ViblackSetup(uint16_t obj);                                     /* $0439FC a5 */
void ViblackStart(uint16_t obj);                                     /* $043A30 a5 */
void ViblackDescend(uint16_t obj);                                   /* $043B28 a5 */
void ViblackLand(uint16_t obj);                                      /* $043B84 a5 */
void ViblackHover(uint16_t obj);                                     /* $043BE2 a5 */
void ViblackChainWait(uint16_t obj);                                 /* $043C46 a5 */
void ViblackAttackGo(uint16_t obj);                                  /* $043C60 a5 */
void ViblackAttack(uint16_t obj);                                    /* $043C76 a5 */
void ViblackDefeatStart(uint16_t obj);                               /* (loc_43D62, in Viblack) */
void ViblackDefeatSteer(uint16_t obj);                               /* $043D90 a5 */
void ViblackDefeatWait(uint16_t obj);                                /* $043DAA a5 */
void ViblackDefeatRise(uint16_t obj);                                /* $043DC0 a5 */
void ViblackDefeatFall(uint16_t obj);                                /* $043DDE a5 */
void ViblackTilt(uint16_t obj);                                      /* $043E44 a5 */
void ViblackTiltRows(uint16_t tilt, uint16_t obj);                   /* $043EB4 d1.w, a5 */
void ViblackSink(uint16_t obj);                                      /* $043EF0 a5 */
void ViblackTiltBack(uint16_t obj);                                  /* $043F66 a5 */
void ViblackGone(uint16_t obj);                                      /* $043F74 a5 */
void ViblackSceneFx(uint16_t obj);                                   /* $043FBC a5 */
void ViblackSceneSparks(uint16_t obj);                               /* $043FC4 a5 */
void ViblackSceneDebris(uint16_t obj);                               /* $043FD4 a5 */
void ViblackSceneFlash(uint16_t obj);                                /* $043FD8 a5 */
uint16_t ViblackScene(uint16_t obj);                                 /* $043FE4 a5 -> d1.w */
uint16_t ViblackColumns(uint16_t obj);                               /* $043FEA a5 -> d1.w */
void ViblackDebris(uint16_t obj);                                    /* $04418E a5 */
void ViblackDebrisFall(uint16_t obj);                                /* $0441EC a5 */
void ViblackPuff(void);                                              /* $04427C */
uint16_t ViblackSteer(uint16_t obj);                                 /* $0442C2 a5 -> d0.w */
void ViblackHum(void);                                               /* $044354 */
void ViblackDivers(void);                                            /* $044368 */
void ViblackChainSpawn(uint16_t obj);                                /* $0443A4 a5 */
void ViblackChainPart(uint16_t slot, uint16_t obj);                  /* $044484 a0, a5 */

/* ---- Back Stringer (bosses_backstringer.c) ---- */
void BackStringer(uint16_t obj);                                     /* $0446AE a5 */
void StringerWaitMusic(uint16_t obj);                                /* $044740 a5 */
void StringerBuild(uint16_t obj);                                    /* $04475A a5 */
void StringerTest(uint16_t obj);                                     /* $0447FA a5 */
void StringerDescend(uint16_t obj);                                  /* $044864 a5 */
void StringerLanding(uint16_t obj);                                  /* $0448A2 a5 */
void StringerSettle(uint16_t obj);                                   /* $0448E6 a5 */
void StringerTurnRound(uint16_t obj);                                /* $044908 a5 */
void StringerRise(uint16_t obj);                                     /* $044930 a5 */
void StringerTurnBack(uint16_t obj);                                 /* $04493E a5 */
void StringerWaitMessage(uint16_t obj);                              /* $044956 a5 */
void StringerMessage(uint16_t obj);                                  /* $04496A a5 */
void StringerIdle(uint16_t obj);                                     /* $0449D0 a5 */
void StringerWalkStart(uint16_t obj);                                /* (loc_44A0C, in StringerIdle) */
void StringerWalk(uint16_t obj);                                     /* $044A80 a5 */
void StringerJumpStart(uint16_t obj);                                /* (loc_44B30, in StringerWalk) */
void StringerJump(uint16_t obj);                                     /* $044B54 a5 */
void StringerCrouchStart(uint16_t obj);                              /* (loc_44BC4, in StringerWalk) */
void StringerCrouch(uint16_t obj);                                   /* $044BE6 a5 */
void StringerLash(uint16_t obj);                                     /* $044C3C a5 */
void StringerLashBack(uint16_t obj);                                 /* $044C84 a5 */
void StringerLashWait(uint16_t obj);                                 /* $044CBA a5 */
void StringerTurnSet(uint16_t obj);                                  /* $044CDA a5 */
void StringerTurnLeftStart(uint16_t obj);                            /* (loc_44CC6, in StringerIdle) */
void StringerTurnRightStart(uint16_t obj);                           /* (loc_44CD0, in StringerIdle) */
void StringerTurnRight(uint16_t obj);                                /* $044CFE a5 */
void StringerTurnLeft(uint16_t obj);                                 /* $044D0A a5 */
void StringerFinalStart(uint16_t obj);                               /* (loc_44D3C, in StringerIdle) */
void StringerFinalWait(uint16_t obj);                                /* $044D6A a5 */
void StringerFinalSpin(uint16_t obj);                                /* $044D9A a5 */
void StringerDefeatStart(uint16_t obj);                              /* (loc_44E6E, in BackStringer) */
uint16_t StringerPieces(uint16_t slot, uint16_t spin, uint16_t n, uint16_t *turn);   /* $044ECC a0, d0.w, d7.w -> a0, d4.w */
void StringerDefeatFlash(uint16_t obj);                              /* $044F12 a5 */
void StringerColours(void);                                          /* $044F60 */
void StringerHeads(uint16_t obj);                                    /* $044FBE a5 */
void StringerHeadArt(uint16_t part, uint16_t index, uint16_t obj);   /* $044FDA a0, d1.w, a5 */
void StringerColoursShift(uint16_t obj);                             /* $045032 a5 */
void StringerStrandsInit(void);                                      /* $04506E */
void StringerStrandsReset(uint16_t obj);                             /* $0450B2 a5 */
void StringerStrandsPlace(uint16_t obj);                             /* $04510E a5 */
void StringerStrandsFall(uint16_t obj);                              /* $0451AA a5 */
void StringerStrandPiece(uint16_t obj);                              /* $0451E6 a5 */
void StringerMove(uint16_t obj);                                     /* $04522C a5 */
void StringerAnimate(uint32_t script, uint16_t obj);                 /* $04526C a1, a5 */
void StringerPoseSet(uint16_t frames, uint32_t pose, uint16_t obj);  /* $045410 d3.w, a0, a5 */
void StringerDrop(uint16_t obj);                                     /* $045696 a5 */
void StringerWeightsSpawn(uint16_t obj);                             /* $0456EC a5 */
void StringerWeight(uint16_t obj);                                   /* $04577C a5 */
void StringerWeightDrift(uint16_t obj);                              /* $0458C0 a5 */
void StringerShellsThrow(uint16_t obj);                              /* $0458D8 a5 */
void StringerShellThrow(uint16_t spin, uint16_t angle, uint16_t x, uint16_t y, uint16_t turn);   /* $0458F6 d3.w, d4.w, d5.w, d6.w, d7.w */
void StringerShell(uint16_t obj);                                    /* $045946 a5 */
void StringerShellPiece(uint16_t obj);                               /* $045A5A a5 */
void StringerPiece(uint16_t obj);                                    /* $045A90 a5 */

/* ---- the five-limbed hovering boss of type $1C0 (bosses_pentapod.c) ---- */
uint8_t AngleByteTo(uint16_t obj, uint16_t target);                 /* $0427EC a5, a4 -> d0.b */
uint32_t WeightedPick(uint32_t table);                               /* $04286A a0 -> a0 */
void CameraBClamp(void);                                             /* $035614 */
uint16_t PentapodBuildParts(uint32_t list, uint16_t slot, uint16_t root);   /* $0417D8 a1, a4, a5 -> d7.w */
void PentapodPlaceParts(uint16_t obj);                               /* $04185E a5 */
void PentapodPose(uint16_t obj);                                     /* $04150C a5 */
void PentapodPart(uint16_t obj);                                     /* $041456 a5 */
int PentapodEdge(uint16_t obj);                                      /* $040F02 a5 -> C */
void PentapodHarmless(uint16_t obj);                                 /* $040F1E a5 */
void PentapodHostile(uint16_t obj);                                  /* $040F3E a5 */
uint32_t PentapodVector(uint16_t obj, uint16_t shift, uint32_t *d1); /* $041226 a5, d2.w -> d0, d1 */
void PentapodFacePlayer(uint16_t obj);                               /* $041260 a5 */
void PentapodAim(uint16_t obj, uint16_t offset);                     /* $041272 a5, d3.w, d2=reg_d2 */
void PentapodTurn(uint16_t obj);                                     /* $0412A4 a5 */
void PentapodBobSpeed(uint16_t obj);                                 /* $0412BA a5 */
void PentapodChunks(uint16_t index, uint32_t table);                 /* $041332 d0.w, a0 */
void PentapodDebris(uint16_t obj, uint32_t range);                   /* $041492 a5, d1 */
void PentapodCamera(uint16_t obj);                                   /* $0414EE a5 */
void PentapodDefeatStart(uint16_t obj);                              /* (loc_4133E, in Pentapod's states) */
void Pentapod(uint16_t obj);                                         /* $040CEE a5 */
void PentapodInit(uint16_t obj);                                     /* $040D34 a5 */
void PentapodBuild(uint16_t obj);                                    /* $040D56 a5 */
void PentapodMessage(uint16_t obj);                                  /* $040E24 a5 */
void PentapodMessageWait(uint16_t obj);                              /* $040E34 a5 */
void PentapodIdle(uint16_t obj);                                     /* $040E9A a5 */
void PentapodFace(uint16_t obj);                                     /* $040E8E a5 */
void PentapodAttackEnd(uint16_t obj);                                /* $040E62 a5 */
void PentapodDashStart(uint16_t obj);                                /* $040F5E a5 */
void PentapodDashAim(uint16_t obj);                                  /* $040F76 a5 */
void PentapodDashOut(uint16_t obj);                                  /* $040FAC a5 */
void PentapodDashBack(uint16_t obj);                                 /* $040FD4 a5 */
void PentapodSpinStart(uint16_t obj);                                /* $041016 a5 */
void PentapodSpinAim(uint16_t obj);                                  /* $041030 a5 */
void PentapodSpinWait(uint16_t obj);                                 /* $04105E a5 */
void PentapodDiveStart(uint16_t obj);                                /* $04106A a5 */
void PentapodDiveAim(uint16_t obj);                                  /* $041088 a5 */
void PentapodWhirlStart(uint16_t obj);                               /* $041138 a5 */
void PentapodDive(uint16_t obj);                                     /* $0410CE a5 */
void PentapodDiveBack(uint16_t obj);                                 /* $0410F6 a5 */
void PentapodWhirl(uint16_t obj);                                    /* $041158 a5 */
void PentapodWobbleStart(uint16_t obj);                              /* $041178 a5 */
void PentapodWobble(uint16_t obj);                                   /* $041192 a5 */
void PentapodDefeat(uint16_t obj);                                   /* $041384 a5 */
void PentapodDefeatFall(uint16_t obj);                               /* $0413F6 a5 */
void PentapodDefeatShake(uint16_t obj);                              /* $04143E a5 */

/* ---- the four-limbed walking boss of type $1C8 (bosses_tetrapod.c) ---- */
uint16_t TetrapodTarget(uint16_t obj);                               /* $041CE6 a5 -> d0.w */
uint16_t TetrapodLimbSelect(uint16_t pose, uint16_t obj, uint16_t *index, uint16_t *d1);   /* $041D36 d0.w, a5 -> a4, d0.w, d1.w */
void TetrapodLimbJoints(uint32_t angles, uint16_t limb, uint16_t radius, uint16_t frames);   /* $041D82 a0, a4, d2.w, d3.w */
uint16_t TetrapodLimbPose(uint16_t pose, uint16_t frames, uint32_t table, uint16_t radius, uint16_t *d6, uint16_t obj);   /* $041D58 d0.w, d3.w, a3, d2.w, a5 -> a4, d6.w */
uint16_t TetrapodLimbStep(uint16_t pose, uint16_t frames, uint32_t table, uint16_t *d6, uint16_t obj);   /* $041D54 d0.w, d3.w, a3, a5 -> a4, d6.w */
void TetrapodShot(uint16_t angle, uint16_t tip);                     /* $041DFE d0.w, a5 */
void TetrapodShootNow(uint16_t obj);                                 /* $041DC6 a5 */
void TetrapodShoot(uint16_t obj);                                    /* $041DBE a5 */
void TetrapodStandOn(uint16_t obj, uint16_t limb);                   /* $041FA8 a5, a4 */
void TetrapodLimbRadii(uint16_t limb, uint16_t radius);              /* $042020 a4, d2.w */
void TetrapodRadii(uint16_t obj, uint16_t radius);                   /* $042044 a5, d2.w */
void TetrapodReachAll(uint16_t obj, uint16_t add);                   /* $042106 a5, d0.w */
void TetrapodChunks(uint16_t index, uint32_t table);                 /* $0423CE d0.w, a0 */
void TetrapodCamera(uint16_t obj);                                   /* $042570 a5 */
void TetrapodBeamInit(uint16_t obj);                                 /* $042740 a5 */
void TetrapodBeam(uint16_t obj);                                     /* $042770 a5 */
void TetrapodSecondPhase(uint16_t obj);                              /* (loc_423DA, in Tetrapod's states) */
void Tetrapod(uint16_t obj);                                         /* $0418FC a5 */
void TetrapodInit(uint16_t obj);                                     /* $041984 a5 */
void TetrapodBuild(uint16_t obj);                                    /* $0419B8 a5 */
void TetrapodMessage(uint16_t obj);                                  /* $041AAA a5 */
void TetrapodMessageWait(uint16_t obj);                              /* $041AC2 a5 */
void TetrapodWalkStart(uint16_t obj);                                /* $041AD4 a5 */
void TetrapodWalk(uint16_t obj);                                     /* $041B02 a5 */
void TetrapodLunge(uint16_t obj);                                    /* $041EC8 a5 */
void TetrapodRetreat(uint16_t obj);                                  /* $041E8E a5 */
void TetrapodLimbsSettle(uint16_t obj);                              /* $041ED6 a5 */
void TetrapodLungeStart(uint16_t obj);                               /* $041E9C a5 */
void TetrapodRetreatStart(uint16_t obj);                             /* $041E74 a5 */
void TetrapodTurn(uint16_t obj);                                     /* $041E52 a5 */
void TetrapodTurnStart(uint16_t obj);                                /* $041E46 a5 */
void TetrapodRecover(uint16_t obj);                                  /* $041F6A a5 */
void TetrapodRest(uint16_t obj);                                     /* $041F2E a5 */
void TetrapodSwing(uint16_t obj);                                    /* $04205E a5 */
void TetrapodDefeatFall(uint16_t obj);                               /* $042150 a5 */
void TetrapodDefeatWait(uint16_t obj);                               /* $0421B0 a5 */
void TetrapodDefeatSink(uint16_t obj);                               /* $0421F2 a5 */
void TetrapodDefeatEnd(uint16_t obj);                                /* $042224 a5 */

/* ---- Sunset Sting (bosses_sting.c) ---- */
uint16_t StingSinCos(uint16_t angle, uint16_t *d1);                 /* $042882 d0.w -> d0.w, d1.w */
uint32_t StingVector(uint16_t angle, uint16_t scale, uint32_t *d1);  /* $0428A0 d0.w, d2.w -> d0, d1 */
uint32_t StingStop(uint16_t obj);                                    /* $0428A8 a5 -> d0 */
int StingOut(uint16_t obj);                                          /* $0428B4 a5 -> Z */
void StingScroll(uint16_t obj);                                      /* $0428E0 a5 */
void SunsetSting(uint16_t obj);                                      /* $042A10 a5 */
void StingState(uint16_t obj);                                       /* $042A8C a5 */
void StingStart(uint16_t obj);                                       /* $042ADE a5 */
void StingEnter(uint16_t obj);                                       /* $042BE4 a5 */
void StingHover(uint16_t obj);                                       /* $042CC0 a5 */
void StingSink(uint16_t obj);                                        /* $042D88 a5 */
void StingLeap(uint16_t obj);                                        /* $042DDA a5 */
void StingSpin(uint16_t obj);                                        /* $042EC8 a5 */
void StingCoreX(uint16_t obj);                                       /* $042F6C a5 */
void StingSwing(uint16_t obj, uint16_t limit);                       /* $042F82 a5, d7.w */
void StingSpinBack(uint16_t obj);                                    /* $042FA6 a5 */
void StingSettle(uint16_t obj);                                      /* $043048 a5 */
void StingRecover(uint16_t obj);                                     /* $04309E a5 */
void StingDefeat(uint16_t obj);                                      /* $04310C a5 */
void StingDefeatShake(uint16_t obj);                                 /* $0431A4 a5 */
void StingDefeatSpark(uint16_t obj);                                 /* $0431C2 a5 */
void StingDefeatFade(uint16_t obj);                                  /* $043226 a5 */
void StingDefeatEnd(uint16_t obj);                                   /* $043294 a5 */
void StingTint(uint16_t obj);                                        /* $0432B0 a5 */
void StingLimbArt(uint16_t angle, uint32_t table, uint16_t obj);     /* $0432D0 d0.w, a0, a5 */
void StingArm(uint16_t obj);                                         /* $04333A a5 */
void StingArmState(uint16_t obj);                                    /* $043368 a5 */
void StingArmStart(uint16_t obj);                                    /* $043382 a5 */
void StingArmGo(uint16_t obj);                                       /* $043392 a5 */
void StingArmOrbit(uint16_t obj);                                    /* $043396 a5 */
void StingArmFall(uint16_t obj);                                     /* $043430 a5 */
void StingArmGone(uint16_t obj);                                     /* $0434D8 a5 */
void StingArmBack(uint16_t obj);                                     /* $0434E2 a5 */
void StingArmEnd(uint16_t obj);                                      /* $0434F6 a5 */
void StingTail(uint16_t obj);                                        /* $043506 a5 */
void StingTailState(uint16_t obj);                                   /* $043566 a5 */
void StingTailStart(uint16_t obj);                                   /* $043582 a5 */
void StingTailGo(uint16_t obj);                                      /* $043592 a5 */
void StingTailOrbit(uint16_t obj);                                   /* $043596 a5 */
void StingTailDrop(uint16_t obj);                                    /* $04361A a5 */
void StingTailFall(uint16_t obj);                                    /* $043738 a5 */
void StingTailRide(uint16_t obj);                                    /* $043764 a5 */
void StingTailBack(uint16_t obj);                                    /* $043816 a5 */
void StingTailEnd(uint16_t obj);                                     /* $043830 a5 */
void StingCore(uint16_t obj);                                        /* $043858 a5 */
void StingCoreState(uint16_t obj);                                   /* $04389E a5 */
void StingCoreStart(uint16_t obj);                                   /* $0438AE a5 */
void StingTrail(uint16_t obj);                                       /* $0438CE a5 */
void StingTrailSpawn(uint16_t obj);                                  /* $0438E6 a5 */

/* ---- objects of the range that belong to no boss (bosses_misc.c) ---- */
void Bouncer(uint16_t obj);                                          /* $03F114 a5 */
void BouncerLand(uint16_t obj);                                      /* $03F182 a5 */

/* ---- called, not ported yet (test/stubs_bosses.c has their recorded stand-ins) ---- */
void sub_2A418(uint16_t obj);
void sub_0E288(uint16_t x, uint16_t y);                                      /* d5.w, d6.w */
void sub_2A85E(uint16_t slot);                                               /* a0 */
void sub_0E28A(uint8_t bucket, uint16_t x, uint16_t y);                     /* d3.b, d5.w, d6.w */
