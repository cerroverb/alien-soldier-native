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
void DrawNextRow(void);                                              /* $010C18 */
void DrawScreen(uint16_t x, uint16_t y, uint32_t desc);              /* $010AFA d0.w, d1.w, a0 */
void DrawScreenA(uint16_t x, uint16_t y);                            /* $010AF4 d0.w, d1.w */
void DrawScreenCamera(void);                                         /* $010AEC */
void DrawScreenB(uint16_t x, uint16_t y);                            /* $010AE4 d0.w, d1.w */
void HScrollPlane(uint16_t v, uint16_t shake, uint8_t mode, uint8_t flags, uint16_t at, uint16_t lines);   /* $010496 d0.w, d1.w, d3.b, d5.b, a0, a1 */
void VScrollPlane(uint16_t v, uint8_t flags, uint16_t at);           /* $0104B0 d0.w, d5.b, a0 */
void ScrollTables(void);                                             /* $0103FA */
