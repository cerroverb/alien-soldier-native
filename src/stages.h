/* The stages, their process states and flows, the camera, the planes' maps and scroll tables,
 * stage loading, the HUD (the routines from $00C83E to $013ADD). Included by game.h, the
 * comments follow its format. */
#pragma once
#include <stdint.h>

/* ---- the camera and the planes' maps (stages_scroll.c) ---- */
void CameraFollowRight(uint16_t obj);                                /* $0102FC a5 */
void CameraFollowX(uint16_t obj);                                    /* $010086 a5 */
void CameraFollowXCentre(uint16_t obj);                              /* $01019A a5 */
void CameraFollowUp(uint16_t obj);                                   /* $010366 a5 */
void ParallaxQuarter(void);                                          /* $0102E0 */
void ParallaxDelta(void);                                            /* $0102EC */
void DrawColumn(uint16_t x, uint16_t y, uint32_t desc);              /* $010704 d0.w, d1.w, a0 */
void DrawColumnA(uint16_t x, uint16_t y);                            /* $0106FE d0.w, d1.w */
void DrawColumnRight(void);                                          /* $0106F2 */
void DrawColumnMap(uint16_t x, uint16_t y);                          /* $0108A4 d0.w, d1.w */
void DrawColumnRightLow(void);                                       /* $010894 */
void ScrollRight(uint16_t obj);                                      /* $010060 a5 */
void ScrollStep(void);                                               /* $010068 */
void ScrollRightTall(uint16_t obj);                                  /* $010026 a5 */
void ScrollStepTall(void);                                           /* $010044 */
void ScrollRightOnB(uint16_t obj);                                   /* $010286 a5 */
void ScrollStepOnB(void);                                            /* $0102AE */
void DrawRow(uint16_t x, uint16_t y, uint32_t desc);                 /* ($0109E0, inside DrawRowA) */
void DrawRowA(void);                                                 /* $0109CE */
void DrawRowOnB(void);                                               /* $0102B8 */
void ScrollUp(uint16_t obj);                                         /* $010352 a5 */
void ScrollStepUp(void);                                             /* $01035A */
int DrawNextRow(void);                                               /* $010C18 -> N */
int DrawNextRowTall(void);                                           /* $010D16 -> N */
int FillNextRow(void);                                               /* $010DB2 -> N */
void FillPlane(void);                                                /* $010E14 */
void QueueCells4(uint32_t src_vram);                                 /* $010EC6 d0 */
void DrawChunks(uint32_t desc);                                      /* $010F4E a0 */
void DrawChunksByColumn(uint32_t desc);                              /* $011058 a0 */
void PatchQueue(uint16_t command, uint16_t n);                       /* $011046 d0.w, d7.w */
void RebaseChunks(uint32_t list, uint16_t base);                     /* $011170 a0, d0.w */
void RebaseTiles(uint16_t at, uint16_t base, uint16_t n);            /* $01119E a0, d0.w, d7.w */
void OffsetTiles(uint16_t at, uint16_t base, uint16_t add, uint16_t n);   /* $0111B4 a0, d0.w, d1.w, d7.w */
void DrawScreen(uint16_t x, uint16_t y, uint32_t desc);              /* $010AFA d0.w, d1.w, a0 */
void DrawScreenA(uint16_t x, uint16_t y);                            /* $010AF4 d0.w, d1.w */
void DrawScreenCamera(void);                                         /* $010AEC */
void DrawScreenB(uint16_t x, uint16_t y);                            /* $010AE4 d0.w, d1.w */
void HScrollPlane(uint16_t v, uint16_t shake, uint8_t mode, uint8_t flags, uint16_t at, uint16_t lines);   /* $010496 d0.w, d1.w, d3.b, d5.b, a0, a1 */
void VScrollPlane(uint16_t v, uint8_t flags, uint16_t at);           /* $0104B0 d0.w, d5.b, a0 */
void ScrollTables(void);                                             /* $0103FA */

/* ---- stage loading (stages_load.c) ---- */
void LoadGameTiles(void);                                            /* $01127E */
void LoadGameTilesD400(void);                                        /* $011292 */
void BeginTransitionAt(uint16_t at, uint32_t data);                  /* $0116AC a0, a1 */
void BeginTransition(uint32_t data);                                 /* $0116A8 a1 */

/* ---- called, not ported yet (test/stubs_stages.c has their recorded stand-ins) ---- */
void sub_0B9EA(uint32_t list);
void sub_03C08(void);
