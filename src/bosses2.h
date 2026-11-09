/* The routines in $04912E-$05A43B, the bosses of the later stages (Jampan, Destroyer-Mk2,
 * Bugmax, Shield Viper, Wolf Garopa, the Valkirie, Z-Leo, Missiray, Seven Force) and their
 * parts. Included from game.h, the comments' format is game.h's. */
#pragma once

/* ---- Jampan, stage 18's boss (bosses2_jampan.c) ---- */
extern uint32_t jampan_a2;     /* a2 as JampanStep leaves it to the state (FlashColours' list) */
void Jampan(uint16_t obj);                                            /* $04912E a5 */
void JampanStep(uint16_t obj);                                        /* $049138 a5 */
void JampanWait(uint16_t obj);                                        /* $049240 a5 */
void JampanInit(uint16_t obj);                                        /* $049258 a5 */
void JampanParts(uint16_t obj);                                       /* $0492F4 a5 */
void JampanChunks(void);                                              /* $049440 */
void JampanState04(uint16_t obj);                                     /* $04953E a5 */
void JampanState06(uint16_t obj);                                     /* $049570 a5 */
void JampanState08(uint16_t obj);                                     /* $0495C6 a5 */
void JampanState0A(uint16_t obj);                                     /* $049610 a5 */
void JampanState0C(uint16_t obj);                                     /* $04964A a5 */
void JampanState0E(uint16_t obj);                                     /* $049666 a5 */
void JampanState10(uint16_t obj);                                     /* $0496AA a5 */
void JampanState12(uint16_t obj);                                     /* $0496CE a5 */
void JampanState14(uint16_t obj);                                     /* $0496EE a5 */
void JampanState16(uint16_t obj);                                     /* $0497AA a5 */
void JampanState18(uint16_t obj);                                     /* $0497FE a5 */
void JampanState1A(uint16_t obj);                                     /* $049862 a5 */
void JampanState1C(uint16_t obj);                                     /* $049898 a5 */
void JampanState1E(uint16_t obj);                                     /* $0498C0 a5 */
void JampanState20(uint16_t obj);                                     /* $0498F2 a5 */
void JampanState22(uint16_t obj);                                     /* $049930 a5 */
void JampanState24(uint16_t obj);                                     /* $049950 a5 */
void JampanState26(uint16_t obj);                                     /* $049992 a5 */
void JampanState28(uint16_t obj);                                     /* $049A14 a5 */
void JampanState2E(uint16_t obj);                                     /* $049A7E a5 */
void JampanState30(uint16_t obj);                                     /* $049AAE a5 */
void JampanState32(uint16_t obj);                                     /* $049ACE a5 */
void JampanState34(uint16_t obj);                                     /* $049AF6 a5 */
void JampanState36(uint16_t obj);                                     /* $049B2A a5 */
void JampanState38(uint16_t obj);                                     /* $049B64 a5 */
void JampanState3A(uint16_t obj);                                     /* $049BBC a5 */
void JampanState3C(uint16_t obj);                                     /* $049BE6 a5 */
void JampanState3E(uint16_t obj);                                     /* $049C04 a5 */
void JampanState40(uint16_t obj);                                     /* $049C72 a5 */
void JampanState42(uint16_t obj);                                     /* $049C90 a5 */
void JampanState44(uint16_t obj);                                     /* $049CC8 a5 */
void JampanState46(uint16_t obj);                                     /* $049CE2 a5 */
void JampanState48(uint16_t obj);                                     /* $049D12 a5 */
void JampanState4A(uint16_t obj);                                     /* $049D56 a5 */
void JampanState4C(uint16_t obj);                                     /* $049D70 a5 */
void JampanState4E(uint16_t obj);                                     /* $049D92 a5 */
void JampanState52(uint16_t obj);                                     /* $049DB2 a5 */
void JampanState54(uint16_t obj);                                     /* $049E26 a5, a2=jampan_a2 */
void JampanState56(uint16_t obj);                                     /* $049E64 a5 */
void JampanState58(uint16_t obj);                                     /* $049E9A a5 */
void JampanTint(uint16_t obj);                                        /* $049ED2 a5 */
void JampanState5A(uint16_t obj);                                     /* $049EB2 a5 */
void JampanState5C(uint16_t obj);                                     /* $049EEC a5 */
void JampanState5E(uint16_t obj);                                     /* $049F0E a5 */
void JampanState60(uint16_t obj);                                     /* $049F22 a5 */
void JampanState62(uint16_t obj);                                     /* $049F40 a5 */
void JampanState64(uint16_t obj);                                     /* $049F88 a5 */
void JampanState66(uint16_t obj);                                     /* $049FEE a5 */
void JampanEndTimer(void);                                            /* $04A018 */
void JampanEndCount(void);                                            /* $04A026 */
void JampanFollowX(uint16_t obj);                                     /* $04A07E a5 */
void StepTowardPlayerX(uint16_t obj);                                 /* $04A08A a5 */
void JampanFollowY(uint16_t obj);                                     /* $04A0A8 a5 */
void JampanAimTilt(uint16_t obj);                                     /* $04A0C6 a5 */
void JampanTiltY(uint16_t obj);                                       /* $04A0F8 a5 */
void JampanTailOn(void);                                              /* $04A118 */
void JampanTailOff(void);                                             /* $04A144 */
void JampanTail(uint32_t table, uint16_t obj);                        /* $04A160 a2, a5 */
void JampanCamera(uint16_t obj);                                      /* $04A6E0 a5 */
uint32_t JampanTurn(uint16_t obj);                                    /* $04A6FA a5 -> a2 */
void PlaceTurned(uint16_t r, uint16_t ax, uint16_t ay, uint16_t az, uint16_t a0, uint16_t a1, uint32_t table); /* $04A78A d4.w, d5.w, d6.w, d7.w, a0, a1, a2 */
void JampanRemains(uint16_t obj);                                     /* $04A034 a5 */
void JampanRemainsInit(uint16_t obj);                                 /* $04A044 a5 */
void JampanRemainsTurn(uint16_t obj);                                 /* $04A078 a5 */
void JampanShot(uint16_t obj);                                        /* $04A1E4 a5 */
void JampanShotInit(uint16_t obj);                                    /* $04A222 a5 */
void JampanShotBounce(uint16_t obj);                                  /* $04A236 a5 */
void JampanShotWait(uint16_t obj);                                    /* $04A270 a5 */
void JampanShotBurst(uint16_t obj);                                   /* $04A2B2 a5 */
void JampanSwing(uint16_t obj);                                       /* $04A300 a5 */
void JampanSwingState(uint16_t obj);                                  /* $04A316 a5 */
void JampanSwingWait(uint16_t obj);                                   /* $04A328 a5 */
void JampanSwingMove(uint16_t obj);                                   /* $04A340 a5 */
void JampanArm(uint16_t obj);                                         /* $04A368 a5 */
void JampanArmState(uint16_t obj);                                    /* $04A3B8 a5 */
void JampanArmWait(uint16_t obj);                                     /* $04A3CA a5 */
void JampanArmReach(uint16_t obj);                                    /* $04A3D8 a5 */
void JampanArmBack(uint16_t obj);                                     /* $04A40C a5 */
void JampanHand(uint16_t obj);                                        /* $04A432 a5 */
void JampanHandState(uint16_t obj);                                   /* $04A464 a5 */
void JampanHandWait(uint16_t obj);                                    /* $04A478 a5 */
void JampanHandShow(uint16_t obj);                                    /* $04A48A a5 */
void JampanHandOpen(uint16_t obj);                                    /* $04A4A2 a5 */
void JampanHandClose(uint16_t obj);                                   /* $04A50C a5 */
void JampanJaw(uint16_t obj);                                         /* $04A53A a5 */
void JampanJawInit(uint16_t obj);                                     /* $04A54E a5 */
void JampanJawWait(uint16_t obj);                                     /* $04A56C a5 */
void JampanJawOpen(uint16_t obj);                                     /* $04A57E a5 */
void JampanJawClose(uint16_t obj);                                    /* $04A5F0 a5 */
void JampanDebugPad(void);                                            /* $04A65E */

/* ---- Destroyer-Mk2, stage 17's boss (bosses2_destroyer.c) ---- */
extern uint32_t destroyer_d1;  /* d1 as the type's routine and DestroyerParts leave it */
void Destroyer(uint16_t obj);                                         /* $04A84E a5 */
void DestroyerInit(uint16_t obj);                                     /* $04A938 a5 */
void DestroyerState02(uint16_t obj);                                  /* $04AB38 a5 */
void DestroyerState04(uint16_t obj);                                  /* $04AB44 a5 */
void DestroyerState06(uint16_t obj);                                  /* $04AB70 a5 */
void DestroyerState08(uint16_t obj);                                  /* $04AB90 a5 */
void DestroyerState0A(uint16_t obj);                                  /* $04ABC6 a5 */
void DestroyerState0C(uint16_t obj);                                  /* $04ABFC a5 */
void DestroyerState0E(uint16_t obj);                                  /* $04AC12 a5 */
void DestroyerHarm(uint16_t obj);                                     /* $04AC30 a5 */
void DestroyerHarmless(uint16_t obj);                                 /* $04AC5A a5 */
void DestroyerState10(uint16_t obj);                                  /* $04AC7C a5 */
void DestroyerState12(uint16_t obj);                                  /* $04ACAC a5 */
void DestroyerState14(uint16_t obj);                                  /* $04ACC4 a5 */
void DestroyerRowOrder(void);                                         /* $04ACEA */
void DestroyerRingBlink(void);                                        /* $04ACFA */
void DestroyerRingHide(void);                                         /* $04AD12 */
void DestroyerRingShow(void);                                         /* $04AD2E */
void DestroyerState16(uint16_t obj);                                  /* $04AD4C a5 */
void DestroyerShuffle(void);                                          /* $04AD9E */
void DestroyerTint(uint16_t level);                                   /* $04ADCC d0.w */
void DestroyerTintWith(uint16_t level, uint16_t which);               /* $04ADD0 d0.w, d7.w */
void DestroyerMark(uint16_t x, uint16_t obj);                         /* $04ADE0 d0.w, a5 */
void DestroyerPush(uint16_t obj);                                     /* $04AE0C a5 */
void DestroyerRowsMove(void);                                         /* $04AE42 */
void DestroyerState18(uint16_t obj);                                  /* $04AE68 a5 */
void DestroyerState1A(uint16_t obj);                                  /* $04AEAC a5 */
void DestroyerState1C(uint16_t obj);                                  /* $04AEDE a5 */
void DestroyerState1E(uint16_t obj);                                  /* $04AF14 a5 */
void DestroyerState20(uint16_t obj);                                  /* $04AF4A a5 */
void DestroyerState22(uint16_t obj);                                  /* $04AF5A a5 */
void DestroyerState24(uint16_t obj);                                  /* $04AFE2 a5, d1=destroyer_d1 -> d1=destroyer_d1 */
void DestroyerNext(uint16_t obj);                                     /* $04B046 a5 */
void DestroyerHatchesAttack(uint16_t obj);                            /* $04B04C a5 */
void DestroyerHatches0(uint16_t obj);                                 /* $04B060 a5 */
void DestroyerHatches1(uint16_t obj);                                 /* $04B084 a5 */
void DestroyerHatches2(uint16_t obj);                                 /* $04B0AE a5 */
void DestroyerCoreAttack(uint16_t obj);                               /* $04B0E6 a5 */
void DestroyerCore0(uint16_t obj);                                    /* $04B0F8 a5 */
void DestroyerStepNext(uint16_t obj);                                 /* $04B102 a5 */
void DestroyerFanAttack(uint16_t obj);                                /* $04B108 a5 */
void DestroyerFan0(uint16_t obj);                                     /* $04B118 a5 */
void DestroyerFan1(uint16_t obj);                                     /* $04B150 a5 */
void DestroyerDropAttack(uint16_t obj);                               /* $04B19A a5, d1=destroyer_d1 */
void DestroyerDrop0(uint16_t obj);                                    /* $04B1AC a5, d1=destroyer_d1 */
void DestroyerDrop1(uint16_t obj);                                    /* $04B1B6 a5, d1=destroyer_d1 */
void DestroyerDrop2(uint16_t obj);                                    /* $04B22A a5 */
void DestroyerThrowAttack(uint16_t obj);                              /* $04B23E a5, d1=destroyer_d1 */
void DestroyerThrow0(uint16_t obj);                                   /* $04B24E a5, d1=destroyer_d1 */
void DestroyerState26(uint16_t obj);                                  /* $04B2E2 a5 */
void DestroyerState28(uint16_t obj);                                  /* $04B2F2 a5 */
void DestroyerState2A(uint16_t obj);                                  /* $04B304 a5 */
void DestroyerState2C(uint16_t obj);                                  /* $04B336 a5 */
void DestroyerFade(uint16_t obj);                                     /* $04B378 a5 */
void DestroyerState2E(uint16_t obj);                                  /* $04B348 a5 */
void DestroyerState30(uint16_t obj);                                  /* $04B394 a5 */
void DestroyerState32(uint16_t obj);                                  /* $04B3B6 a5 */
void DestroyerState34(uint16_t obj);                                  /* $04B3D0 a5 */
void DestroyerState36(uint16_t obj);                                  /* $04B3EC a5 */
void DestroyerOpenCore(void);                                         /* $04B3FC */
void DestroyerOpen(uint16_t a0);                                      /* $04B400 a0 */
uint16_t DestroyerRaise(uint16_t up);                                 /* $04B470 d0.w -> d0.w */
void DestroyerHatch(uint16_t obj);                                    /* $04B490 a5 */
void DestroyerHatchOpen(uint16_t obj);                                /* $04B4B2 a5 */
void DestroyerCells0(void);                                           /* $04B4E4 */
void DestroyerCells1(void);                                           /* $04B4F2 */
void DestroyerCells2(void);                                           /* $04B500 */
void DestroyerCells3(void);                                           /* $04B50E */
void DestroyerHatchShow(uint16_t obj);                                /* $04B524 a5 */
void DestroyerHatchShoot(uint16_t obj);                               /* $04B540 a5 */
void DestroyerHatchSlide(uint16_t obj);                               /* $04B606 a5 */
void DestroyerHatchMove(uint16_t obj);                                /* $04B652 a5 */
void DestroyerHatchLines(uint16_t x, uint16_t at);                    /* $04B68C d0.w, a0 */
void DestroyerHatchShut(uint16_t obj);                                /* $04B6AC a5 */
void DestroyerHatchWait(uint16_t obj);                                /* $04B6C6 a5 */
void DestroyerHatchClose(uint16_t obj);                               /* $04B6D2 a5 */
void DestroyerShut0(void);                                            /* $04B6F8 */
void DestroyerShut1(void);                                            /* $04B706 */
void DestroyerShut2(void);                                            /* $04B714 */
void DestroyerShut3(void);                                            /* $04B722 */
void DestroyerHatchDone(uint16_t obj);                                /* $04B730 a5 */
void DestroyerPiece(uint16_t obj);                                    /* $04B73C a5 */
void DestroyerPieceRing(uint16_t obj);                                /* $04B74E a5 */
void DestroyerPieceHeld(uint16_t obj);                                /* $04B760 a5 */
void DestroyerPieceFall(uint16_t obj);                                /* $04B7A0 a5 */
void DestroyerPieceDrop(uint16_t obj);                                /* $04B80E a5 */
void DestroyerDrop0Out(uint16_t obj);                                 /* $04B852 a5 */
void DestroyerDrop1Stop(uint16_t obj);                                /* $04B87A a5 */
void DestroyerDrop2Turn(uint16_t obj);                                /* $04B894 a5 */
void DestroyerPieceOff(uint16_t obj);                                 /* $04B8B8 a5 */
void DestroyerPieceKnocked(uint16_t obj);                             /* $04B8DA a5 */
void DestroyerPieceThrown(uint16_t obj);                              /* $04B904 a5 */
void DestroyerThrow0Out(uint16_t obj);                                /* $04B95C a5 */
void DestroyerThrow1Stop(uint16_t obj);                               /* $04B96E a5 */
void DestroyerThrow2Spread(uint16_t obj);                             /* $04B984 a5 */
void DestroyerThrowOff(uint16_t obj);                                 /* $04B9B0 a5 */
void DestroyerThrowKnocked(uint16_t obj);                             /* $04B9D2 a5 */
void DestroyerShot(uint16_t obj);                                     /* $04B9FC a5 */
void DestroyerShotWait(uint16_t obj);                                 /* $04BA20 a5 */
void DestroyerShotFly(uint16_t obj);                                  /* $04BA3E a5 */
void DestroyerCore(uint16_t obj);                                     /* $04BA50 a5 */
void DestroyerCoreBombs(uint16_t obj);                                /* $04BA66 a5 */
void DestroyerCoreWait(uint16_t obj);                                 /* $04BB0C a5 */
void DestroyerCoreRest(uint16_t obj);                                 /* $04BB1E a5 */
void DestroyerBomb(uint16_t obj);                                     /* $04BB2A a5 */
void DestroyerBombWait(uint16_t obj);                                 /* $04BB3E a5 */
void DestroyerBombOut(uint16_t obj);                                  /* $04BB56 a5 */
void DestroyerBombTurn(uint16_t obj);                                 /* $04BB72 a5 */
void DestroyerBombFall(uint16_t obj);                                 /* $04BB88 a5 */
void DestroyerPalette(void);                                          /* $04BBF0 */
void DestroyerParts(uint16_t obj);                                    /* $04BC44 a5, d1=destroyer_d1 -> d1=destroyer_d1 */
void DestroyerFrameSelf(uint16_t obj, uint16_t angle);                /* $04BD50 a5, d2.w */
void DestroyerFrame(uint16_t a0, uint16_t angle);                     /* $04BD52 a0, d2.w */
void DestroyerScrollTop(void);                                        /* $04BDFE */
void DestroyerSparks(uint16_t obj);                                   /* $04BE16 a5 */

/* ---- Bugmax, stage 12's boss, and its pieces (bosses2_bugmax.c) ---- */
void Bugmax(uint16_t obj);                                            /* $04BEBC a5 */
void BugmaxWalk(uint16_t obj);                                        /* $04BEF0 a5 */
void BugmaxCurl(uint16_t obj);                                        /* $04C008 a5 */
void BugmaxLaunch(uint16_t obj);                                      /* $04C09A a5 */
void BugmaxFly(uint16_t obj);                                         /* $04C0FC a5 */
void BugmaxState00(uint16_t obj);                                     /* $04C43C a5 */
void BugmaxState02(uint16_t obj);                                     /* $04C602 a5 */
void BugmaxState04(uint16_t obj);                                     /* $04C614 a5 */
void BugmaxState06(uint16_t obj);                                     /* $04C644 a5 */
void BugmaxState08(uint16_t obj);                                     /* $04C65E a5 */
void BugmaxState0A(uint16_t obj);                                     /* $04C682 a5 */
void BugmaxState0C(uint16_t obj);                                     /* $04C734 a5 */
void BugmaxState0E(uint16_t obj);                                     /* $04C778 a5 */
void BugmaxState10(uint16_t obj);                                     /* $04C794 a5 */
void BugmaxState12(uint16_t obj);                                     /* $04C884 a5 */
void BugmaxState14(uint16_t obj);                                     /* $04C8C4 a5 */
void BugmaxState16(uint16_t obj);                                     /* $04C8DE a5 */
void BugmaxState18(uint16_t obj);                                     /* $04C954 a5 */
void BugmaxState1A(uint16_t obj);                                     /* $04CB4E a5 */
void BugmaxState1C(uint16_t obj);                                     /* $04CB72 a5 */
void BugmaxState1E(uint16_t obj);                                     /* $04CBFE a5 */
void BugmaxState20(uint16_t obj);                                     /* $04CC2A a5 */
void BugmaxState22(uint16_t obj);                                     /* $04CC54 a5 */
void BugmaxState24(uint16_t obj);                                     /* $04CC72 a5 */
void BugmaxState26(uint16_t obj);                                     /* $04CD9C a5 */
void BugmaxState28(uint16_t obj);                                     /* $04CDAC a5 */
void BugmaxState2A(uint16_t obj);                                     /* $04CDE2 a5 */
void BugmaxState2C(uint16_t obj);                                     /* $04CDFE a5 */
void BugmaxState2E(uint16_t obj);                                     /* $04CE1E a5 */
void BugmaxState30(uint16_t obj);                                     /* $04CE4A a5 */
void BugmaxState32(uint16_t obj);                                     /* $04CE62 a5 */
void BugmaxState34(uint16_t obj);                                     /* $04CE92 a5 */
void BugmaxState36(uint16_t obj);                                     /* $04CEB8 a5 */
void BugmaxState38(uint16_t obj);                                     /* $04CECE a5 */
void BugmaxState3A(uint16_t obj);                                     /* $04CF80 a5 */
void BugmaxState3C(uint16_t obj);                                     /* $04CFA2 a5 */
void BugmaxState3E(uint16_t obj);                                     /* $04CFB6 a5 */
void BugmaxState40(uint16_t obj);                                     /* $04CFD4 a5 */
void BugmaxState42(uint16_t obj);                                     /* $04CFE4 a5 */
void BugmaxState44(uint16_t obj);                                     /* $04D0AE a5 */
void BugmaxState46(uint16_t obj);                                     /* $04D0BE a5 */
void BugmaxState48(uint16_t obj);                                     /* $04D0D4 a5 */
void BugmaxState4A(uint16_t obj);                                     /* $04D14E a5 */
void BugmaxState4C(uint16_t obj);                                     /* $04D186 a5 */
void BugmaxState4E(uint16_t obj);                                     /* $04D19C a5 */
void BugmaxState50(uint16_t obj);                                     /* $04D1BC a5 */
void BugmaxState52(uint16_t obj);                                     /* $04D1DC a5 */
void BugmaxState54(uint16_t obj);                                     /* $04D1F2 a5 */
void BugmaxState56(uint16_t obj);                                     /* $04D1FE a5 */
void BugmaxState58(uint16_t obj);                                     /* $04D228 a5 */
void BugmaxState5A(uint16_t obj);                                     /* $04D27E a5 */
void BugmaxState5C(uint16_t obj);                                     /* $04D304 a5 */
void BugmaxState5E(uint16_t obj);                                     /* $04D374 a5 */
void BugmaxState60(uint16_t obj);                                     /* $04D380 a5 */
void BugmaxState62(uint16_t obj);                                     /* $04D39E a5 */
void BugmaxChunksWhole(void);                                         /* $04C5E6 */
void BugmaxChunksGone(void);                                          /* $04C938 */
void BugmaxDebris(uint16_t count);                                    /* $04C6BE d0.w */
void BugmaxLegsSpread(uint16_t step);                                 /* $04C7DC d0.w */
void BugmaxLegsAlign(void);                                           /* $04C806 */
void BugmaxHeadPicture(uint16_t a0);                                  /* $04C82C a0 */
void BugmaxJitterX(uint16_t obj);                                     /* $04C90C a5 */
void BugmaxPattern(uint16_t obj);                                     /* $04CCAA a5 */
void BugmaxPatternHover(uint16_t obj);                                /* $04CD68 a5 */
void BugmaxPatternBombs(uint16_t obj);                                /* $04CCDC a5 */
void BugmaxPatternHatch(uint16_t obj);                                /* $04CCFC a5 */
void BugmaxTailSpread(void);                                          /* $04D04C */
void BugmaxTailArm(void);                                             /* $04D85E */
void BugmaxGrab(void);                                                /* $04D876 */
void BugmaxGrabEnd(void);                                             /* $04D8C2 */
void BugmaxHits(uint16_t obj);                                        /* $04D8D4 a5 */
void BugmaxHit(uint16_t obj);                                         /* $04D8FA a5 */
void BugmaxKeepOn(void);                                              /* $04DA8C */
void BugmaxTint(void);                                                /* $04DAEE */
void BugmaxHeadFlap(void);                                            /* $04DB50 */
uint32_t BugmaxPolar(uint16_t a0, uint32_t x, uint32_t y, uint32_t *py);/* $04DB7C a0, d3, d4 -> d0, d1 */
uint32_t BugmaxPolarAt(uint16_t angle, uint16_t radius, uint32_t x, uint32_t y, uint32_t *py);/* $04DB88 d0.w, d2.w, d3, d4 -> d0, d1 */
uint32_t BugmaxFlyStep(uint16_t obj);                                 /* $04DBA4 a5 -> a0 */
uint32_t BugmaxBob(void);                                             /* $04DBB0 -> a0 */
void BugmaxChaseX(uint32_t a0, uint16_t obj);                         /* $04DBDE a0, a5 */
void BugmaxChaseY(uint16_t obj);                                      /* $04DCDC a5 */
void BugmaxWreck(uint16_t obj);                                       /* $04D3C4 a5 */
void BugmaxPod(uint16_t obj);                                         /* $04D444 a5 */
void BugmaxPodInit(uint16_t obj);                                     /* $04D462 a5 */
void BugmaxPodBounce(uint16_t obj);                                   /* $04D47E a5 */
void BugmaxPodBlink(uint16_t obj);                                    /* $04D506 a5 */
void BugmaxFlicker(uint16_t obj);                                     /* $04D53C a5 */
void BugmaxSpawnEgg(uint16_t a0, uint16_t obj);                       /* $04D568 a0, a5 */
void BugmaxEgg(uint16_t obj);                                         /* $04D5C8 a5 */
void BugmaxEggFall(uint16_t obj);                                     /* $04D608 a5 */
void BugmaxEggDarken(uint16_t obj);                                   /* $04D692 a5 */
void BugmaxEggDark(uint16_t obj);                                     /* $04D6AE a5 */
void BugmaxEggLighten(uint16_t obj);                                  /* $04D6BE a5 */
void BugmaxEggTint(uint16_t obj);                                     /* $04D6EA a5 */
void BugmaxSpawnBomb(uint16_t a0, uint16_t obj);                      /* $04D718 a0, a5 */
void BugmaxBomb(uint16_t obj);                                        /* $04D79C a5 */
void BugmaxBombInit(uint16_t obj);                                    /* $04D7DA a5 */
void BugmaxBombBounce(uint16_t obj);                                  /* $04D7E4 a5 */

/* ---- Shield Viper, stages 20-21's boss, its aura, shields and pieces (bosses2_viper.c) ---- */
void Viper(uint16_t obj);                                             /* $04DDD2 a5 */
void ViperState00(uint16_t obj);                                      /* $04E060 a5 */
void ViperState02(uint16_t obj);                                      /* $04E2A0 a5 */
void ViperState04(uint16_t obj);                                      /* $04E2BC a5 */
void ViperState06(uint16_t obj);                                      /* $04E2CE a5 */
void ViperState08(uint16_t obj);                                      /* $04E2F0 a5 */
void ViperState12(uint16_t obj);                                      /* $04E30A a5 */
void ViperState14(uint16_t obj);                                      /* $04E354 a5 */
void ViperState16(uint16_t obj);                                      /* $04E36C a5 */
void ViperState18(uint16_t obj);                                      /* $04E38A a5 */
void ViperState1A(uint16_t obj);                                      /* $04E3C2 a5 */
void ViperState1C(uint16_t obj);                                      /* $04E3E4 a5 */
void ViperState1E(uint16_t obj);                                      /* $04E3FE a5 */
void ViperState20(uint16_t obj);                                      /* $04E41E a5 */
void ViperState22(uint16_t obj);                                      /* $04E454 a5 */
void ViperState24(uint16_t obj);                                      /* $04E47A a5 */
void ViperState26(uint16_t obj);                                      /* $04E49C a5 */
void ViperState28(uint16_t obj);                                      /* $04E4B6 a5 */
void ViperState2A(uint16_t obj);                                      /* $04E4CC a5 */
void ViperState2C(uint16_t obj);                                      /* $04E532 a5 */
void ViperState2E(uint16_t obj);                                      /* $04E63A a5 */
void ViperState30(uint16_t obj);                                      /* $04E644 a5 */
void ViperState32(uint16_t obj);                                      /* $04E64A a5 */
void ViperState34(uint16_t obj);                                      /* $04E658 a5 */
void ViperState36(uint16_t obj);                                      /* $04E668 a5 */
void ViperState38(uint16_t obj);                                      /* $04E6D4 a5 */
void ViperState3A(uint16_t obj);                                      /* $04E708 a5 */
void ViperState3C(uint16_t obj);                                      /* $04E720 a5 */
void ViperState3E(uint16_t obj);                                      /* $04E74C a5 */
void ViperState40(uint16_t obj);                                      /* $04E784 a5 */
void ViperState42(uint16_t obj);                                      /* $04E7A2 a5 */
void ViperState44(uint16_t obj);                                      /* $04E7CA a5 */
void ViperState46(uint16_t obj);                                      /* $04E7E4 a5 */
void ViperState48(uint16_t obj);                                      /* $04E7FE a5 */
void ViperState4A(uint16_t obj);                                      /* $04E81A a5 */
void ViperState4C(uint16_t obj);                                      /* $04E832 a5 */
void ViperState4E(uint16_t obj);                                      /* $04E846 a5 */
void ViperState50(uint16_t obj);                                      /* $04E858 a5 */
void ViperState52(uint16_t obj);                                      /* $04E86E a5 */
void ViperState54(uint16_t obj);                                      /* $04E882 a5 */
void ViperState56(uint16_t obj);                                      /* $04E8BE a5 */
void ViperState58(uint16_t obj);                                      /* $04E8D2 a5 */
void ViperState5A(uint16_t obj);                                      /* $04EB3E a5 */
void ViperState5C(uint16_t obj);                                      /* $04EB4E a5 */
void ViperState5E(uint16_t obj);                                      /* $04EB58 a5 */
void ViperState60(uint16_t obj);                                      /* $04EB7C a5 */
void ViperState62(uint16_t obj);                                      /* $04EB84 a5 */
void ViperState64(uint16_t obj);                                      /* $04EB8E a5 */
void ViperState66(uint16_t obj);                                      /* $04EB98 a5 */
void ViperState68(uint16_t obj);                                      /* $04EBAC a5 */
void ViperState6A(uint16_t obj);                                      /* $04EBD4 a5 */
void ViperState6C(uint16_t obj);                                      /* $04EC1C a5 */
void ViperState6E(uint16_t obj);                                      /* $04EC42 a5 */
void ViperState70(uint16_t obj);                                      /* $04EC5E a5 */
void ViperState72(uint16_t obj);                                      /* $04ED02 a5 */
void ViperState74(uint16_t obj);                                      /* $04ED14 a5 */
void ViperState76(uint16_t obj);                                      /* $04ED2A a5 */
void ViperState78(uint16_t obj);                                      /* $04ED72 a5 */
void ViperCorePlace(uint16_t obj);                                    /* $04E4E8 a5 */
void ViperCoreShow(uint16_t obj);                                     /* $04E52A a5 */
void ViperBlink(uint16_t obj);                                        /* $04E5C0 a5 */
void ViperFront(uint16_t obj);                                        /* $04E602 a5 */
void ViperShuffle(void);                                              /* $04EAC4 */
void ViperSpeedWobble(void);                                          /* $04F26E */
void ViperTrailReset(uint16_t obj);                                   /* $04F2CC a5 */
void ViperSpreadStart(uint16_t obj);                                  /* $04F32C a5 */
void ViperSpinMove(uint16_t obj);                                     /* $04F37C a5 */
void ViperAimSpin(uint16_t x, uint16_t y, uint16_t obj);              /* $04F38A d0.w, d1.w, a5 */
void ViperAimCentre(uint16_t obj);                                    /* $04F3D2 a5 */
void ViperSpread(uint16_t obj);                                       /* $04F47A a5 */
void ViperMove(uint16_t obj);                                         /* $04F4CC a5 */
void ViperPictures(uint16_t obj);                                     /* $04F4F8 a5 */
void ViperCoreBurst(uint16_t obj);                                    /* $04F5F0 a5 */
void ViperCoreDone(uint16_t obj);                                     /* $04F64E a5 */
void ViperAura(uint16_t obj);                                         /* $04F70C a5 */
void ViperAuraState(uint16_t obj);                                    /* $04F74A a5 */
void ViperAuraState0(uint16_t obj);                                   /* $04F75E a5 */
void ViperAuraState2(uint16_t obj);                                   /* $04F768 a5 */
void ViperAuraState4(uint16_t obj);                                   /* $04F77A a5 */
void ViperAuraState6(uint16_t obj);                                   /* $04F78A a5 */
void ViperRing1(void);                                                /* $04F794 */
void ViperRing2(void);                                                /* $04F7C0 */
void ViperRing3(void);                                                /* $04F7FE */
void ViperAuraClear(void);                                            /* $04F83C */
void ViperAuraDma(void);                                              /* $04F886 */
void ViperShield(uint16_t obj);                                       /* $04ED96 a5 */
void ViperShieldThrow(uint16_t obj);                                  /* $04EDBA a5 */
void ViperShieldAim(uint16_t obj);                                    /* $04EDFE a5 */
void ViperShieldFly(uint16_t obj);                                    /* $04EE54 a5 */
void ViperShieldBack(uint16_t obj);                                   /* $04EE9C a5 */
void ViperShieldReturn(uint16_t obj);                                 /* $04EEDC a5 */
void ViperShieldDone(uint16_t obj);                                   /* $04EEFE a5 */
void ViperPiece(uint16_t obj);                                        /* $04EF2E a5 */
void ViperPieceArm(uint16_t obj);                                     /* $04EF70 a5 */
void ViperPieceBlink(uint16_t obj);                                   /* $04EFA4 a5 */
void ViperPieceFly(uint16_t obj);                                     /* $04EFDC a5 */
void ViperSpinSelf(uint16_t obj);                                     /* $04F01E a5 */
void ViperSpin(uint16_t a0);                                          /* $04F020 a0 */
void ViperHold(uint16_t a0, uint32_t table, uint16_t obj);            /* $04F036 a0, a1, a5 */
void ViperTurn(uint16_t a0);                                          /* $04F090 a0 */
void ViperSpawnBurst(uint16_t a0);                                    /* $04F0BA a0 */
void ViperBurst(uint16_t obj);                                        /* $04F10C a5 */
void ViperBlade(uint16_t obj);                                        /* $04F1A6 a5 */
void ViperBladeStart(uint16_t obj);                                   /* $04F1B8 a5 */
void ViperBladeFly(uint16_t obj);                                     /* $04F1FC a5 */
void ViperSpark(uint16_t obj);                                        /* $04F22C a5 */
void ViperPicture(uint16_t angle, uint16_t a0, uint32_t table);       /* $04F530 d0.w, a0, a1 */

/* ---- Wolf Garopa, stage 22's boss, and the objects of its stage (bosses2_garopa.c) ---- */
void Garopa(uint16_t obj);                                            /* $04F8F0 a5 */
void GaropaState00(uint16_t obj);                                     /* $04F956 a5 */
void GaropaState02(uint16_t obj);                                     /* $04FAD8 a5 */
void GaropaState04(uint16_t obj);                                     /* $04FB1C a5 */
void GaropaState06(uint16_t obj);                                     /* $04FB3A a5 */
void GaropaState08(uint16_t obj);                                     /* $04FBA2 a5 */
void GaropaState0A(uint16_t obj);                                     /* $04FDC6 a5 */
void GaropaState0C(uint16_t obj);                                     /* $04FE08 a5 */
void GaropaState0E(uint16_t obj);                                     /* $04FE50 a5 */
void GaropaState10(uint16_t obj);                                     /* $050F3E a5 */
void GaropaState12(uint16_t obj);                                     /* $050F54 a5 */
void GaropaState14(uint16_t obj);                                     /* $04FC9A a5 */
void GaropaState16(uint16_t obj);                                     /* $04FCBA a5 */
void GaropaState18(uint16_t obj);                                     /* $04FCD0 a5 */
void GaropaState1A(uint16_t obj);                                     /* $04FD0E a5 */
void GaropaState1C(uint16_t obj);                                     /* $04FD2C a5 */
void GaropaState1E(uint16_t obj);                                     /* $04FD50 a5 */
void GaropaJawOpen(uint16_t obj);                                     /* $04FD76 a5 */
void GaropaPhase(uint16_t obj);                                       /* $04FE62 a5 */
void GaropaPhaseInit(uint16_t obj);                                   /* $04FE82 a5 */
void GaropaPhase02(uint16_t obj);                                     /* $04FE94 a5 */
void GaropaPhase04(uint16_t obj);                                     /* $04FFB0 a5 */
void GaropaPhase06(uint16_t obj);                                     /* $050004 a5 */
void GaropaPhase08(uint16_t obj);                                     /* $050060 a5 */
void GaropaPhase0A(uint16_t obj);                                     /* $050120 a5 */
void GaropaPhase0C(uint16_t obj);                                     /* $050160 a5 */
void GaropaPhase0E(uint16_t obj);                                     /* $0501A6 a5 */
void GaropaBody(uint16_t obj);                                        /* $050220 a5 */
void GaropaFacePlayer(uint16_t obj);                                  /* $0503AC a5 */
void GaropaDoorLeft(void);                                            /* $0503D2 */
void GaropaDoorRight(void);                                           /* $050430 */
void GaropaCannon(uint16_t obj);                                      /* $0504A0 a5 */
void GaropaScript(uint32_t a1, uint16_t obj);                         /* $0505D2 a1, a5 */
void GaropaFrame(uint32_t a0, uint16_t length, uint16_t obj);         /* $0507C6 a0, d3.w, a5 */
uint16_t GaropaAimPlayer(uint16_t obj);                               /* $0509B0 a5 -> d3.w */
uint16_t GaropaTurnCannon(uint16_t angle, uint16_t near, uint16_t step);/* $0509D2 d2.w, d3.w, d7.w -> d3.w */
void GaropaFire(uint16_t obj);                                        /* $050A14 a5 */
void GaropaBeamSparks(uint16_t obj);                                  /* $050B7E a5 */
void GaropaSmoke(uint16_t obj);                                       /* $050BEC a5 */
void GaropaMuzzle(uint16_t obj, uint16_t *y, uint16_t *x, uint32_t *sy, uint32_t *sx);/* $050C5C a5 -> d3.w, d4.w, d5, d6 */
void GaropaSpark(uint16_t obj);                                       /* $050C88 a5 */
void GaropaDoorSpawn(uint16_t kind, uint16_t y);                      /* $050CD4 d0.w, d1.w */
void GaropaDeathStart(uint16_t obj);                                  /* $050E3C a5 */
void GaropaDying(uint16_t obj);                                       /* $050E5E a5 */
void GaropaTintLine1(uint16_t obj);                                   /* $050F82 a5 */
void GaropaRock(uint16_t obj);                                      /* $050AF0 a5 */
void GaropaDoor(uint16_t obj);                                      /* $050D50 a5 */
void GaropaPiece(uint16_t obj);                                     /* $050E0C a5 */

/* ---- Z-Leo, stage 24's boss (bosses2_zleo.c) ---- */
void ZLeo(uint16_t obj);                                              /* $051AD6 a5 */
void ZLeoState(uint16_t obj);                                         /* $051B72 a5 */
void ZLeoState00(uint16_t obj);                                       /* $051BBE a5 */
void ZLeoState02(uint16_t obj);                                       /* $051C32 a5 */
void ZLeoState04(uint16_t obj);                                       /* $051E0E a5 */
void ZLeoDeathStart(uint16_t obj);                                    /* $052046 a5 */
void ZLeoState06(uint16_t obj);                                       /* $052096 a5 */
void ZLeoState08(uint16_t obj);                                       /* $0520C8 a5 */
void ZLeoState0A(uint16_t obj);                                       /* $052138 a5 */
void ZLeoState0C(uint16_t obj);                                       /* $05218C a5 */
void ZLeoState10(uint16_t obj);                                       /* $051EB6 a5 */
void ZLeoState12(uint16_t obj);                                       /* $051EFE a5 */
void ZLeoState14(uint16_t obj);                                       /* $051F76 a5 */
void ZLeoState16(uint16_t obj);                                       /* $051FAA a5 */
void ZLeoState18(uint16_t obj);                                       /* $051FE8 a5 */
void ZLeoState1A(uint16_t obj);                                       /* $05200C a5 */
void ZLeoState1C(uint16_t obj);                                       /* $052028 a5 */
void ZLeoState1E(uint16_t obj);                                       /* $0521D6 a5 */
void ZLeoState38(uint16_t obj);                                       /* $05222A a5 */
void ZLeoState20(uint16_t obj);                                       /* $05228A a5 */
void ZLeoState22(uint16_t obj);                                       /* $05229E a5 */
void ZLeoState24(uint16_t obj);                                       /* $0522C4 a5 */
void ZLeoRiseStart(uint16_t obj);                                     /* $0522F6 a5 */
void ZLeoState26(uint16_t obj);                                       /* $05231A a5 */
void ZLeoState28(uint16_t obj);                                       /* $052368 a5 */
void ZLeoState2A(uint16_t obj);                                       /* $0523AA a5 */
void ZLeoState2C(uint16_t obj);                                       /* $052400 a5 */
void ZLeoState2E(uint16_t obj);                                       /* $052450 a5 */
void ZLeoState30(uint16_t obj);                                       /* $05248E a5 */
void ZLeoState32(uint16_t obj);                                       /* $0524EE a5 */
void ZLeoState34(uint16_t obj);                                       /* $05257E a5 */
void ZLeoState36(uint16_t obj);                                       /* $05260A a5 */
void ZLeoFloorBody(uint32_t script, uint16_t obj);                    /* $052624 a1, a5 */
void ZLeoBody(uint32_t script, uint16_t obj);                         /* $05262E a1, a5 */
void ZLeoRows(void);                                                  /* $052682 */
void ZLeoFlamesShow(uint16_t obj);                                    /* $052766 a5 */
void ZLeoFloorSpawn(void);                                            /* $05279E */
void ZLeoMouthChunks(void);                                           /* $0527DE */
void ZLeoRoarChunks(void);                                            /* $0527F2 */
void ZLeoHintTable(void);                                             /* $052806 */
void ZLeoChunks(void);                                                /* $05287A */
void ZLeoClawPicture(uint16_t obj);                                   /* $0528B2 a5 */
void ZLeoFlames(uint16_t obj);                                        /* $0528D8 a5 */
void ZLeoFlameColumn(uint16_t a0, uint16_t lean, uint16_t dx, uint16_t v, uint16_t obj);/* $0528FE a0, d0.w, d1.w, d2.w, a5 */
void ZLeoClaws(uint16_t obj);                                         /* $05293C a5 */
void ZLeoClaw(uint16_t a0, uint16_t dx, uint16_t obj);                /* $05294E a0, d0.w, a5 */
void ZLeoDeathTint(uint16_t obj);                                     /* $052990 a5 */
void ZLeoDebris(uint16_t obj);                                        /* $0529CE a5 */
void ZLeoFloorFall(uint16_t obj);                                     /* $052A54 a5 */
void ZLeoScript(uint32_t a1, uint16_t obj);                           /* $052A80 a1, a5 */
void ZLeoFrame(uint32_t a0, uint16_t length, uint16_t obj);           /* $052C34 a0, d3.w, a5 */
void ZLeoPlaneB(uint16_t obj);                                        /* $052EE4 a5 */
void ZLeoFire(uint16_t obj);                                          /* $052F32 a5 */
void ZLeoShot(uint16_t obj);                                          /* $05305A a5 */
void ZLeoSpawnOrbiter(uint16_t obj);                                  /* $0530EE a5 */
void ZLeoOrbiter(uint16_t obj);                                       /* $053182 a5 */
void ZLeoShard(uint16_t obj);                                         /* $053282 a5 */
void ZLeoClawThrow(uint16_t a4, uint16_t obj);                        /* $053318 a4, a5 */
void ZLeoThrownClaw(uint16_t obj);                                    /* $0533BE a5 */
void ZLeoSpawnPickup(uint16_t obj);                                   /* $0533D6 a5 */
void ZLeoCarrier(uint16_t obj);                                       /* $0534AC a5 */
void ZLeoPaletteCycle(void);                                          /* $052512 */

/* ---- Missiray, stage 23's boss, its launchers, flashes and shots, the exit ship (bosses2_missiray.c) ---- */
void Missiray(uint16_t obj);                                          /* $0537B8 a5 */
void MissirayInit(uint16_t obj);                                      /* $0538E6 a5 */
void MissirayPlaneA(void);                                            /* $053A3A */
void MissirayPlaneAFlipped(void);                                     /* $053A52 */
void MissirayPlaneAClear(void);                                       /* $053A6A */
void MissirayState02(uint16_t obj);                                   /* $053A82 a5 */
void MissirayPlaneB(void);                                            /* $053A90 */
void MissirayPlaneBFlipped(void);                                     /* $053AAA */
void MissirayPlaneBClear(void);                                       /* $053AC4 */
void MissirayState04(uint16_t obj);                                   /* $053ADE a5 */
void MissirayPlaneC(void);                                            /* $053AEC */
void MissirayPlaneCFlipped(void);                                     /* $053B06 */
void MissirayPlaneCClear(void);                                       /* $053B20 */
void MissirayState06(uint16_t obj);                                   /* $053B3A a5 */
void MissirayState08(uint16_t obj);                                   /* $053B5C a5 */
void MissirayState0A(uint16_t obj);                                   /* $053B88 a5 */
void MissirayState0C(uint16_t obj);                                   /* $053BB2 a5 */
void MissirayState0E(uint16_t obj);                                   /* $053C40 a5 */
void MissirayState10(uint16_t obj);                                   /* $053C7A a5 */
void MissirayState12(uint16_t obj);                                   /* $053C8A a5 */
void MissirayState14(uint16_t obj);                                   /* $053C9A a5 */
void MissirayAttack(uint16_t obj);                                    /* $053CAA a5 */
void MissirayNextAttack(uint16_t obj);                                /* $053CCC a5 */
void MissirayDeathStart(uint16_t obj);                                /* $053CE2 a5 */
void MissirayState1C(uint16_t obj);                                   /* $053D2A a5 */
void MissirayState1E(uint16_t obj);                                   /* $053D50 a5 */
void MissirayState20(uint16_t obj);                                   /* $053D7A a5 */
void MissirayDeathTint(uint16_t obj);                                 /* $053DB8 a5 */
void MissirayState22(uint16_t obj);                                   /* $053DD4 a5 */
void MissirayState24(uint16_t obj);                                   /* $053DE8 a5 */
void MissirayState26(uint16_t obj);                                   /* $053DFC a5 */
void MissirayState28(uint16_t obj);                                   /* $053E10 a5 */
void MissirayState2A(uint16_t obj);                                   /* $053E32 a5 */
void MissirayVolleyOne(uint16_t obj);                                 /* $053E46 a5 */
void MissirayVolleyOneStep(uint16_t obj);                             /* $053E68 a5 */
void MissirayVolleyOneWait(uint16_t obj);                             /* $053E7C a5 */
void MissirayVolleyOneSlot(uint16_t obj);                             /* $053EBE a5 */
void MissirayVolleyOneArm(uint16_t obj);                              /* $053EE0 a5 */
void MissirayVolleyOneCount(uint16_t obj);                            /* $053F44 a5 */
void MissirayVolleyPairs(uint16_t obj);                               /* $053F5C a5 */
void MissirayVolleyPairsStart(uint16_t obj);                          /* $053F70 a5 */
void MissirayVolleyPairsSlots(uint16_t obj);                          /* $053F7A a5 */
void MissirayVolleyPairsArm(uint16_t obj);                            /* $053F8C a5 */
void MissirayVolleyPairsCount(uint16_t obj);                          /* $054006 a5 */
void MissirayVolleyAll(uint16_t obj);                                 /* $05401E a5 */
void MissirayVolleyAllStart(uint16_t obj);                            /* $054038 a5 */
void MissirayVolleyAllSlots(uint16_t obj);                            /* $054042 a5 */
void MissirayVolleyAllWait(uint16_t obj);                             /* $054056 a5 */
void MissirayVolleyAllArm(uint16_t obj);                              /* $054076 a5 */
void MissirayVolleyAllDelay(uint16_t obj);                            /* $054102 a5 */
void MissirayVolleyAllCount(uint16_t obj);                            /* $05410E a5 */
void MissirayVolleyAllRepeat(uint16_t obj);                           /* $05411A a5 */
void MissirayTurn(uint16_t obj);                                      /* $05412A a5 */
void MissirayTurnStart(uint16_t obj);                                 /* $054144 a5 */
void MissirayTurnFade(uint16_t obj);                                  /* $054158 a5 */
void MissirayTurnShuffle(uint16_t obj);                               /* $054194 a5 */
void MissirayTurnLauncher(uint16_t obj);                              /* $05420A a5 */
void MissirayTurnNextLauncher(uint16_t obj);                          /* $05423C a5 */
void MissirayTurnMove(uint16_t obj);                                  /* $054284 a5 */
void MissirayTurnEnd(uint16_t obj);                                   /* $0542C0 a5 */
void MissirayRedraw(uint16_t obj);                                    /* $0542CE a5 */
void MissirayRedrawStart(uint16_t obj);                               /* $0542E4 a5 */
void MissirayRedrawA(uint16_t obj);                                   /* $05430A a5 */
void MissirayRedrawB(uint16_t obj);                                   /* $05431E a5 */
void MissirayRedrawC(uint16_t obj);                                   /* $054332 a5 */
void MissirayRedrawFade(uint16_t obj);                                /* $05434C a5 */
void MissirayRedrawFlipped(uint16_t obj);                             /* $05435C a5 */
void MissirayRedrawFlippedStart(uint16_t obj);                        /* $054372 a5 */
void MissirayRedrawFlippedA(uint16_t obj);                            /* $054394 a5 */
void MissirayRedrawFlippedB(uint16_t obj);                            /* $0543A8 a5 */
void MissirayRedrawFlippedC(uint16_t obj);                            /* $0543BC a5 */
void MissirayRedrawFlippedFade(uint16_t obj);                         /* $0543D6 a5 */
uint16_t MissirayClaimSlots(void);                                    /* $05440C -> d0.w */
void MissirayTintStep(void);                                          /* $05450E */
void MissirayTint(void);                                              /* $054528 */
void MissirayFire(uint16_t obj);                                      /* $05472E a5 */
void MissiraySpawnFlash(uint32_t boxes, uint16_t kind, uint16_t x, uint16_t y, uint16_t obj);   /* $0547D8 d3, d4.w, d5.w, d6.w, a5 */
void MissirayLauncher(uint16_t obj);                                  /* $054458 a5 */
void MissirayLauncherRising(uint16_t obj);                            /* $054472 a5 */
void MissirayLauncherIdle(uint16_t obj);                              /* $054484 a5 */
void MissirayLauncherRise(uint16_t obj);                              /* $05448A a5 */
void MissirayLauncherSettle(uint16_t obj);                            /* $0544CA a5 */
void MissirayLauncherEase(uint16_t obj);                              /* $0544F4 a5 */
void MissirayLauncherFiring(uint16_t obj);                            /* $054560 a5 */
void MissirayLauncherRest(uint16_t obj);                              /* $054576 a5 */
void MissirayLauncherLaunch(uint16_t obj);                            /* $05457C a5 */
void MissirayLauncherRecoil(uint16_t obj);                            /* $0545D8 a5 */
void MissirayLauncherSway(uint16_t amplitude, uint16_t obj);          /* $0545FA d0.w, a5 */
void MissirayLauncherReturn(uint16_t obj);                            /* $054616 a5 */
void MissirayLauncherWait(uint16_t obj);                              /* $05463E a5 */
void MissirayLauncherDying(uint16_t obj);                             /* $05464A a5 */
void MissirayLauncherDeathWait(uint16_t obj);                         /* $05465C a5 */
void MissirayLauncherFall(uint16_t obj);                              /* $05467C a5 */
void MissirayLauncherSpark(uint16_t obj);                             /* $0546A6 a5 */
void MissirayLauncherGone(uint16_t obj);                              /* $0546FE a5 */
void MissirayFlash(uint16_t obj);                                     /* $054832 a5 */
void MissirayFlashFollow(uint16_t obj);                               /* $054842 a5 */
void MissirayShotFall(uint16_t obj);                                  /* $0548E4 a5 */
void ExitShip(uint16_t obj);                                          /* $0549E2 a5 */
void ExitShipNone(uint16_t obj);                                      /* $054A02 a5 */
void ExitShipInit(uint16_t obj);                                      /* $054A04 a5 */
void ExitShipDescend(uint16_t obj);                                   /* $054A30 a5 */
void ExitShipSettle(uint16_t obj);                                    /* $054A5A a5 */
void ExitShipOpen(uint16_t obj);                                      /* $054A80 a5 */
void ExitShipWait(uint16_t obj);                                      /* $054AAA a5 */
void ExitShipLeave(uint16_t obj);                                     /* $054AC4 a5 */
void ExitShipClose(uint16_t obj);                                     /* $054AD8 a5 */
void ExitShipDone(uint16_t obj);                                      /* $054B06 a5 */
void ExitShipAccelerate(uint16_t obj);                                /* $054B1E a5 */

/* ---- Seven Force, stage 19's boss, the capsule and the changes, the first form and its blade (bosses2_seven.c) ---- */
extern uint32_t seven_d3;      /* d3 as the last routine to write it left it, the blade's mirror */
void SevenForce(uint16_t obj);                                        /* $054B84 a5 */
void SevenForceInit(uint16_t obj);                                    /* $054BD8 a5 */
void SevenForceState04(uint16_t obj);                                 /* $054C7E a5 */
void SevenForceState06(uint16_t obj);                                 /* $054F48 a5 */
void SevenForceState08(uint16_t obj);                                 /* $054F6C a5 */
void SevenForceState0A(uint16_t obj);                                 /* $054F7E a5 */
void SevenForceState0C(uint16_t obj);                                 /* $054F9E a5 */
void SevenForceState0E(uint16_t obj);                                 /* $054FE4 a5 */
void SevenForceState10(uint16_t obj);                                 /* $054FFA a5 */
void SevenForceState12(uint16_t obj);                                 /* $05501A a5 */
void SevenForceState14(uint16_t obj);                                 /* $05505A a5 */
void SevenForceState16(uint16_t obj);                                 /* $05507A a5 */
void SevenForceState18(uint16_t obj);                                 /* $055094 a5 */
void SevenForceState1A(uint16_t obj);                                 /* $0550BA a5 */
void SevenForceState1C(uint16_t obj);                                 /* $0550F4 a5 */
void SevenForceState1E(uint16_t obj);                                 /* $05510C a5 */
void SevenForceState20(uint16_t obj);                                 /* $05511C a5 */
void SevenForceState22(uint16_t obj);                                 /* $055136 a5 */
void SevenForceState24(uint16_t obj);                                 /* $055182 a5 */
void SevenForceState26(uint16_t obj);                                 /* $0551BE a5 */
void SevenForceState28(uint16_t obj);                                 /* $0551F6 a5 */
void SevenForceState2A(uint16_t obj);                                 /* $05523C a5 */
void SevenForceState2C(uint16_t obj);                                 /* $055262 a5 */
void SevenForceState2E(uint16_t obj);                                 /* $055286 a5 */
void SevenForceState30(uint16_t obj);                                 /* $0552BA a5 */
void SevenForceState32(uint16_t obj);                                 /* $0552BE a5 */
void SevenForceState34(uint16_t obj);                                 /* $0552EC a5 */
void SevenForceState36(uint16_t obj);                                 /* $05531A a5 */
void SevenForceEndSparks(uint16_t obj);                               /* $055352 a5 */
void SevenForceState38(uint16_t obj);                                 /* $0553CC a5 */
void SevenForceState3A(uint16_t obj);                                 /* $0553EE a5 */
void SevenForceState3C(uint16_t obj);                                 /* $05540C a5 */
void SevenForceState3E(uint16_t obj);                                 /* $05543A a5 */
void SevenForceTintLines(uint16_t obj);                               /* $05547C a5 */
void SevenForceTintLines2(uint16_t obj);                              /* $0554C0 a5 */
void SevenForceCapsule(uint16_t obj);                                 /* $055518 a5 */
void SevenForceEndDebris(void);                                       /* $05554C */
void SevenForceChange(uint16_t change);                               /* ($0555C8, inside the forms' type routines) */
void SevenForceChangeJump(uint16_t change, uint16_t obj);             /* $0555DA d0.w, a5 */
void SevenForceChange0(uint16_t obj);                                 /* $0555F8 a5 */
void SevenForceChange2(uint16_t obj);                                 /* $055600 a5 */
void SevenForceChange4(uint16_t obj);                                 /* $05562A a5 */
void SevenForceChange6(uint16_t obj);                                 /* $05566C a5 */
void SevenForceChange8(uint16_t obj);                                 /* $0556A8 a5 */
void SevenForceChangeA(uint16_t obj);                                 /* $0556D2 a5 */
void SevenForceChangeC(uint16_t obj);                                 /* $0556F4 a5 */
void SevenForceChangeE(uint16_t obj);                                 /* $055716 a5 */
void SevenForceChange10(uint16_t obj);                                /* $05575C a5 */
void SevenForceEyes(uint16_t set);                                    /* $056942 d0.w */
void Force1(uint16_t obj);                                            /* $05575E a5 */
void Force1Init(uint16_t obj);                                        /* $0557E0 a5 */
void Force1State02(uint16_t obj);                                     /* $055882 a5 */
void Force1State04(uint16_t obj);                                     /* $0558EE a5 */
void Force1State06(uint16_t obj);                                     /* $05590A a5 */
void Force1State08(uint16_t obj);                                     /* $05594E a5 */
void Force1State0A(uint16_t obj);                                     /* $0559D8 a5 */
void Force1State0C(uint16_t obj);                                     /* $055A68 a5 */
void Force1State22Start(uint16_t obj);                                /* ($055AAE, inside Force1State08) */
void Force1State22(uint16_t obj);                                     /* $055ACE a5 */
void Force1State0E(uint16_t obj);                                     /* $055B9E a5 */
void Force1State10(uint16_t obj);                                     /* $055BF0 a5 */
void Force1Ghost(uint16_t obj);                                       /* $055C8C a5 */
void Force1State14(uint16_t obj);                                     /* $055CD6 a5 */
void Force1State24Start(uint16_t obj);                                /* ($055D1A, inside Force1State14) */
void Force1State24(uint16_t obj);                                     /* $055D34 a5 */
void Force1State12(uint16_t obj);                                     /* $055DD0 a5 */
void Force1BoxesDefault(void);                                        /* $055E7E */
void Force1PiecesFly(uint32_t list, uint16_t obj);                    /* $055E8A a0, a5 */
uint16_t Force1PiecesStop(uint32_t list, uint16_t d1);                /* $055EBA a0, d1.w -> d1.w */
void Force1State18(uint16_t obj);                                     /* $055EF0 a5 */
void Force1State1A(uint16_t obj);                                     /* $055F06 a5 */
void Force1State1C(uint16_t obj);                                     /* $055F34 a5 */
void Force1State1E(uint16_t obj);                                     /* $055F58 a5 */
void Force1State20(uint16_t obj);                                     /* $055F96 a5 */
void Force1ArmStretch(uint16_t obj);                                  /* $055FA8 a5 */
void Force1ArmHarm(uint16_t obj);                                     /* $055FC2 a5 */
void Force1SetSpeedX(uint32_t speed, uint16_t obj);                   /* $055FD8 d0, a5 */
void Force1HitPartsGround(uint16_t first, uint16_t second, uint16_t obj);   /* $055FE6 d0.w, d1.w, a5 */
void Force1HitParts(uint16_t first, uint16_t second, uint16_t obj);   /* $055FF2 d0.w, d1.w, a5 */
int16_t Force1PlayerSide(uint16_t obj, uint16_t *dist, uint16_t *dx); /* $05601A a5 -> d3.w, d0.w, d1.w */
uint16_t Force1FacePlayer(uint16_t obj);                              /* $056036 a5 -> d0.w */
void Force1Draw(uint32_t script, uint16_t obj);                       /* $05604C a1, a5 */
void Force1Angles(uint16_t values, uint16_t mask, uint16_t obj);      /* $05605C a0, d7.w, a5 */
void Force1Script(uint32_t script, uint16_t obj);                     /* $056190 a1, a5 */
void Force1Tween(uint32_t frame, uint16_t steps, uint16_t obj);       /* $056224 a0, d3.w, a5 */
void Force1BladeSpawn(void);                                          /* $0566B6 */
void Force1Blade(uint16_t obj);                                       /* $05671A a5, d3=seven_d3 */
void Force1BladeDraw(uint16_t obj, uint16_t flip);                    /* $056924 a5, d3.w */
uint16_t Force1BladeAim(uint16_t obj);                                /* $05692C a5 -> d2.w */

/* ---- Seven Force's second, third and fourth forms, form 2's floor and spawn list, form 3's target and shots, form 4's shots (bosses2_seven2.c) ---- */
void Force2(uint16_t obj);                                            /* $05699C a5 */
void Force2Init(uint16_t obj);                                        /* $056A06 a5 */
void Force2State02(uint16_t obj);                                     /* $056ABA a5 */
void Force2State04(uint16_t obj);                                     /* $056B16 a5 */
void Force2State06(uint16_t obj);                                     /* $056B6C a5 */
void Force2State08(uint16_t obj);                                     /* $056BB0 a5 */
void Force2State0A(uint16_t obj);                                     /* $056C04 a5 */
void Force2State0C(uint16_t obj);                                     /* $056C5C a5 */
void Force2State0E(uint16_t obj);                                     /* $056CF4 a5 */
void Force2State12(uint16_t obj);                                     /* $056D60 a5 */
void Force2State10(uint16_t obj);                                     /* $056DD0 a5 */
void Force2State14(uint16_t obj);                                     /* $056E32 a5 */
void Force2Approach(uint16_t obj);                                    /* $056E6E a5 */
void Force2ApproachX(uint16_t x, uint16_t obj);                       /* $056E72 d0.w, a5 */
void Force2Draw(uint32_t script, uint16_t obj);                       /* $056EB4 a1, a5 */
void Force2Angles(uint16_t values, uint16_t mask, uint16_t obj);      /* $056EC4 a0, d7.w, a5 */
void Force2LegLift(uint16_t leg, uint16_t lift);                      /* $056FF6 a1, d1.w */
void Force2Sound4(uint8_t sound);                                     /* $057020 d0.b */
void Force2Sound8(uint8_t sound);                                     /* $057032 d0.b */
void Force2Script(uint32_t script, uint16_t obj);                     /* $057044 a1, a5 */
void Force2Tween(uint32_t frame, uint16_t steps, uint16_t obj);       /* $0570D8 a0, d3.w, a5 */
void Force2AnglesSet(uint32_t values);                                /* $0570EC a0 */
void Force2Floor(uint16_t obj);                                       /* $05717A a5 */
void Force2FloorInit(uint16_t obj);                                   /* $05719A a5 */
void Force2FloorStand(uint16_t obj);                                  /* $0571CE a5 */
void Force2FloorFall(uint16_t obj);                                   /* $0571EA a5 */
void Force2Spawner(uint16_t obj);                                     /* $05720C a5 */
void Force3(uint16_t obj);                                            /* $057498 a5 */
void Force3Init(uint16_t obj);                                        /* $05750E a5 */
void Force3Build(uint16_t obj);                                       /* $057520 a5 */
void Force3State02(uint16_t obj);                                     /* $0575B6 a5 */
void Force3State04(uint16_t obj);                                     /* $05761C a5 */
void Force3State06(uint16_t obj);                                     /* $057652 a5 */
void Force3State08(uint16_t obj);                                     /* $0576AE a5 */
void Force3State0A(uint16_t obj);                                     /* $0576B0 a5 */
void Force3State0C(uint16_t obj);                                     /* $0576E4 a5 */
void Force3State0E(uint16_t obj);                                     /* $05770A a5 */
void Force3State10(uint16_t obj);                                     /* $05772A a5 */
void Force3State12(uint16_t obj);                                     /* $0577A6 a5 */
void Force3State14(uint16_t obj);                                     /* $057806 a5 */
void Force3Orbit(uint16_t obj);                                       /* $05783C a5 */
void Force3Target(void);                                              /* $0579B2 */
void Force3ScrollTiles(void);                                         /* $0579F4 */
void Force3Angles(uint16_t values, uint16_t mask, uint16_t obj);      /* $057A82 a0, d7.w, a5 */
uint16_t Force3Chain(uint16_t history, uint16_t part, uint16_t angle, uint16_t mask, uint16_t *out);   /* $057BCA a1, a2, d0.w, d7.w -> a1, d0.w */
void Force3Script(uint32_t script, uint16_t obj);                     /* $057BE6 a1, a5 */
void Force3Tween(uint32_t frame, uint16_t steps, uint16_t obj);       /* $057C7A a0, d3.w, a5 */
void Force3AnglesSet(uint32_t values);                                /* $057C8E a0 */
void Force3TargetNone(uint16_t obj);                                  /* $057D86 a5 */
void Force3Fire(uint16_t obj);                                        /* $057D88 a5 */
void Force3Shot(uint16_t obj);                                        /* $057DF4 a5 */
void Force4(uint16_t obj);                                            /* $057EBE a5 */
void Force4Init(uint16_t obj);                                        /* $057F36 a5 */
void Force4State02(uint16_t obj);                                     /* $057FDA a5 */
void Force4State04(uint16_t obj);                                     /* $05803C a5 */
void Force4State06(uint16_t obj);                                     /* $05807A a5 */
void Force4State08(uint16_t obj);                                     /* $0580B6 a5 */
void Force4State0A(uint16_t obj);                                     /* $058102 a5 */
void Force4State0C(uint16_t obj);                                     /* $058136 a5 */
void Force4Hover(uint16_t obj);                                       /* $058162 a5 */
void Force4State0E(uint16_t obj);                                     /* $05818C a5 */
void Force4HoverScript(uint16_t obj);                                 /* ($0581E0, inside Force4State0C and Force4State0E) */
void Force4State10(uint16_t obj);                                     /* $05826E a5 */
void Force4State12(uint16_t obj);                                     /* $0582F4 a5 */
void Force4ClawFlags(uint16_t obj);                                   /* $05830A a5 */
void Force4SetSpeedX(uint32_t speed, uint16_t obj);                   /* $058318 d0, a5 */
void Force4BoxesClaw(void);                                           /* $058326 */
void Force4State14(uint16_t obj);                                     /* $058384 a5 */
void Force4State16Start(uint16_t obj);                                /* ($05841A, inside Force4State14) */
void Force4State16(uint16_t obj);                                     /* $058430 a5 */
int Force4AboveFloor(uint16_t y);                                     /* $05844E d0.w -> N */
uint16_t Force4FloorY(void);                                          /* $058460 -> d6.w */
void Force4HitPartsFloor(uint16_t first, uint16_t second, uint16_t obj);   /* $05846E d0.w, d1.w, a5 */
void Force4Draw(uint32_t script, uint16_t obj);                       /* $058486 a1, a5 */
void Force4LegToFloor(uint16_t leg, uint16_t floor_y);                /* $0584DC a0, d6.w */
void Force4Angles(uint16_t values, uint16_t mask, uint16_t obj);      /* $0584EC a0, d7.w, a5 */
void Force4Script(uint32_t script, uint16_t obj);                     /* $0586BA a1, a5 */
void Force4Tween(uint32_t frame, uint16_t steps, uint16_t obj);       /* $058756 a0, d3.w, a5 */
void Force4Fire(uint32_t pull, uint32_t drift, uint16_t life, uint16_t angle, uint16_t obj);   /* $0589E8 d4, d5, d6.w, d7.w, a5 */
void Force4Shot(uint16_t obj);                                        /* $058A5E a5 */

/* ---- Seven Force's fifth, sixth and seventh forms (bosses2_seven3.c) ---- */
void Force5(uint16_t obj);                                            /* $058C62 a5 */
void Force5Init(uint16_t obj);                                        /* $058C9A a5 */
void Force5State02(uint16_t obj);                                     /* $058D2C a5 */
void Force5State04(uint16_t obj);                                     /* $058DCE a5 */
void Force5Angles(uint16_t values, uint16_t mask, uint16_t obj);      /* $058DE8 a0, d7.w, a5 */
void Force5Script(uint32_t script, uint16_t obj);                     /* $058F0C a1, a5 */
void Force5Tween(uint32_t frame, uint16_t steps, uint16_t obj);       /* $058FA0 a0, d3.w, a5 */
void Force6(uint16_t obj);                                            /* $058FEE a5 */
void Force6Init(uint16_t obj);                                        /* $059044 a5 */
void Force6State02(uint16_t obj);                                     /* $0590DA a5 */
void Force6State04(uint16_t obj);                                     /* $05911A a5 */
void Force6Angles(uint16_t values, uint16_t mask, uint16_t obj);      /* $059134 a0, d7.w, a5 */
void Force6Script(uint32_t script, uint16_t obj);                     /* $0592FE a1, a5 */
void Force6Tween(uint32_t frame, uint16_t steps, uint16_t obj);       /* $059392 a0, d3.w, a5 */
void Force7(uint16_t obj);                                            /* $0593D4 a5 */
void Force7Init(uint16_t obj);                                        /* $059460 a5 */
void Force7State02(uint16_t obj);                                     /* $059512 a5 */
void Force7State12(uint16_t obj);                                     /* $05954E a5 */
void Force7State14(uint16_t obj);                                     /* $0595A4 a5 */
void Force7State16(uint16_t obj);                                     /* $0595CA a5 */
void Force7State18(uint16_t obj);                                     /* $05960E a5 */
void Force7CentreX(uint16_t obj);                                     /* $05963E a5 */
void Force7CentreY(uint16_t obj);                                     /* $05966A a5 */
void Force7State1A(uint16_t obj);                                     /* $0596CC a5 */
void Force7State1C(uint16_t obj);                                     /* $059710 a5 */
void Force7State04(uint16_t obj);                                     /* $05977A a5 */
void Force7State06(uint16_t obj);                                     /* $0597DA a5 */
void Force7State08(uint16_t obj);                                     /* $059818 a5 */
void Force7State0A(uint16_t obj);                                     /* $059866 a5 */
void Force7State0C(uint16_t obj);                                     /* $0598A4 a5 */
void Force7State0E(uint16_t obj);                                     /* $0598F0 a5 */
void Force7State10(uint16_t obj);                                     /* $05992E a5 */
void Force7Wander(uint16_t obj);                                      /* $059950 a5 */
void Force7SeekY(uint16_t obj);                                       /* $05997A a5 */
void Force7SeekX(uint16_t obj);                                       /* $0599BC a5 */
void Force7Angles(uint16_t values, uint16_t mask, uint16_t obj);      /* $059A10 a0, d7.w, a5 */
void Force7Script(uint32_t script, uint16_t obj);                     /* $059B72 a1, a5 */
void Force7Tween(uint32_t frame, uint16_t steps, uint16_t obj);       /* $059C06 a0, d3.w, a5 */

/* ---- called, not ported yet (test/stubs_bosses2.c has their recorded stand-ins) ---- */
uint16_t sub_269E6(uint16_t obj);          /* a5 -> a0 */
void sub_0F752(void);
int sub_2A0D6(uint16_t *a0);
void sub_2A85E(uint16_t a0);
void sub_2A0BE(uint16_t a0);
void sub_0EF4C(void);
void sub_1B78C(uint16_t src, uint16_t vram, uint16_t cmd, uint32_t regs);   /* a0, d0.w, d3.w, d4, a DMA queued */
