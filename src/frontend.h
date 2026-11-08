/* The routines in $01C3FA-$02B6D3 (the game's modes and states, the demos, the screens between
 * the stages, the scroll buffers' layouts, shared combat helpers, enemy shots) and the message
 * dispatcher $00A970. Included from game.h, the comments' format is game.h's. */
#pragma once

/* ---- the demos' playback (frontend_demo.c) ---- */
uint32_t DemoList(uint16_t i);                                       /* $023E82 d0.w -> a0 */
void DemoNextInput(void);                                            /* $023E16 */
void DemoFrame(void);                                                /* $023CBA */

/* ---- the scroll buffers' layouts (frontend_layout.c) ---- */
void CopyBlocks(uint16_t from, uint16_t to, uint16_t blocks);        /* $029F36 a2, a3, d7 */
void ScrollLayout(void);                                             /* $029E2E */
void ScrollLayout2(void);                                            /* $029E58 */
void ScrollLayout4(void);                                            /* $029E66 */
void ScrollLayout14(void);                                           /* $029E82 */
void ScrollLayout10(void);                                           /* $029E9E */
void ScrollLayout6(void);                                            /* $029EAC */
void ScrollLayout8(void);                                            /* $029EBA */
void ScrollLayoutA(void);                                            /* $029EC8 */
void ScrollLayoutC(void);                                            /* $029ED0 */
void ScrollLayoutE(void);                                            /* $029EDE */
void ScrollLayout16(void);                                           /* $029F08 */
void ScrollLayout18(void);                                           /* $029F24 */

/* ---- a stage's frame, a new game (frontend_game.c) ---- */
void StageBcd(void);                                                 /* $01C8B2 */
void DrawListStart(void);                                            /* $01C8F2 */
void DrawListEnd(void);                                              /* $01C902 */
void MovePlayer(uint16_t obj, uint8_t flags);                        /* $01CA86 a5, d2.b */
void MoveWithCamera(uint16_t obj, uint8_t flags, uint16_t dx, uint16_t dy);   /* $01CAE4 a5, d2.b, d0.w, d1.w */
void KeepPlayerOnScreen(uint16_t obj);                               /* $01CAF2 a5 */
void MoveObjects(void);                                              /* $01C97A */
void PlaneShake(void);                                               /* $01CB5A */
void ClearStageTimes(void);                                          /* $01CE26 */
void StageTime(void);                                                /* $01CE3A */
void StageTimeReset(void);                                           /* $01CDB4 */
void NewGame(void);                                                  /* $01CCF4 */
void SaveSplitTime(void);                                            /* $01CDF4 */
void SaveClearTime(void);                                            /* $01CE04 */
void CountVisit(void);                                               /* $01CE14 */
void StageReset(void);                                               /* ($01CD3A, in NewGame's routine) */
void ReadyInit(void);                                                /* $01DFB6 */
void Ready(void);                                                    /* $01E024 */

/* ---- the messages' dispatcher (frontend_message.c) ---- */
void MessageDispatch(void);                                          /* $00A970 */
void MessageNext(void);                                              /* $00AA02 */
void MessageEnd(void);                                               /* $00AA08 */
void MessageNext2(void);                                             /* $00AA0E */

/* ---- a stage's modes (frontend_stage.c) ---- */
void StageEnter(void);                                               /* $01C3FA */
void StageEnterLit(void);                                            /* $01C546 */
void StageMode(void);                                                /* $01C65C */

/* ---- the logos (frontend_logo.c) ---- */
void LogosInit(void);                                                /* $01CE7E */
void Logos(void);                                                    /* $01CF16 */
void LogosState(void);                                               /* $01CF62 */
void CopyPaletteLines(void);                                         /* $01D120 */
void SegaLogo(void);                                                 /* $01CF82 */
void SegaLogoState(void);                                            /* $01D13E */
void SegaLogoIn(void);                                               /* $01D152 */
void SegaLogoHold(void);                                             /* $01D178 */
void SegaLogoOut(void);                                              /* $01D188 */
void SecondLogo(void);                                               /* $01D1AA */
void SecondLogoState(void);                                          /* $01D27E */
void SecondLogoIn(void);                                             /* $01D29A */
void SecondLogoHold(void);                                           /* $01D2C0 */
void SecondLogoOut(void);                                            /* $01D2D0 */
void ThirdLogoHold(void);                                            /* $01D36E */
void ThirdLogoOut(void);                                             /* $01D37E */
void LogosEnd(void);                                                 /* $01D3C8 */

/* ---- the game's end, the scores, the continue (frontend_gameover.c) ---- */
void GameOverInit(void);                                             /* $01D628 */
void GameOver(void);                                                 /* $01D7BE */
void GameOverAway(void);                                             /* $01D7E2 */
void GameOverWhite(void);                                            /* $01D81E */
void GameOverScroll(uint32_t step);                                  /* $01D8AC d0 */
void GameOverTint(void);                                             /* $01D8EA */
void TintRow(uint16_t from, uint16_t to, uint16_t count);           /* $01D930 a1, a2, d5 */
void DrawCredits(void);                                              /* $01D95A */
void DrawContinue(void);                                             /* $01D9A0 */
void DrawCountdown(void);                                            /* $01D9B4 */
void DrawStageReached(void);                                         /* $01D9CA */
void ContinueInit(void);                                             /* $01DA90 */
void ContinueFadeIn(void);                                           /* $01DB28 */
void ContinueCount(void);                                            /* $01DB5C */
void ContinueLeave(void);                                            /* $01DC34 */
void DrawScoresAll(void);                                            /* $01DC4C */
void ScoresIn(void);                                                 /* $01DC52 */
void Scores(void);                                                   /* $01DCDA */
void ScoresLeave(void);                                              /* $01DD16 */
void DrawScores(void);                                               /* $01DDCC */
void DrawHiScore(void);                                              /* $01DEA4 */
void DrawScore(void);                                                /* $01DECC */
void DrawCount42(void);                                              /* $01DF0E */
void DrawCount44(void);                                              /* $01DF24 */

/* ---- called, not ported yet (test/stubs_frontend.c has their recorded stand-ins) ---- */
int sub_10DB2(void);
void sub_10AE4(uint16_t d0, uint16_t d1);
int sub_10D16(void);
void sub_11DD2(void);
void sub_1221C(void);
void sub_1219E(void);
void sub_0FF16(void);
void sub_13ADE(void);
void sub_13278(void);
void sub_14F98(void);
void sub_178FE(void);
void sub_1A280(void);
void sub_19992(void);
void sub_2C33A(void);
void sub_26B8C(void);
void sub_12B6A(void);
uint16_t sub_1B404(uint16_t d0);
void sub_106FE(uint16_t d0, uint16_t d1);
void sub_10F4E(uint32_t a0);
void sub_1FBEC(void);
void sub_11292(void);
void sub_11722(void);
void sub_1B8CA(void);
