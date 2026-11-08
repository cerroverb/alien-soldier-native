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
