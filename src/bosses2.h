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

/* ---- called, not ported yet (test/stubs_bosses2.c has their recorded stand-ins) ---- */
void sub_3FF46(uint16_t obj);
void sub_269E6(uint16_t obj);
