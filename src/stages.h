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

void StageJobs(uint32_t list);                                       /* $012734 a0 */
void LoadCommonGraphics(void);                                       /* $01176A */
int16_t FontRowDma(void);                                            /* $0111DA -> d0.w */
void LoadStageGraphics(void);                                        /* $011722 */
void DmaRamNow(uint32_t src, uint32_t length_regs, uint16_t vram);   /* $01B7DC a0, d4, d5.w */
void ResampleTiles(void);                                            /* $012648 */
void ResampleStage20Tiles(void);                                     /* $0125EE */
void ClearPriorityBits(void);                                        /* $03C110 */
void StageGraphics0(void);                                           /* $011780 */
void StageGraphics3(void);                                           /* $0117E2 */
void StageGraphics4(void);                                           /* $011842 */
void StageGraphics7(void);                                           /* $01188C */
void StageGraphics8(void);                                           /* $0118D6 */
void StageGraphics9(void);                                           /* $011938 */
void StageGraphics12(void);                                          /* $0119C8 */
void StageGraphics13(void);                                          /* $011A5C */
void StageGraphics16(void);                                          /* $011AB0 */
void StageGraphics17(void);                                          /* $011AF4 */
void StageGraphics19(void);                                          /* $011B9C */
void StageGraphics22(void);                                          /* $011C00 */
void StageGraphics20(void);                                          /* $011C14 */
void StageGraphics23(void);                                          /* $011C70 */
void StageGraphics24(void);                                          /* $011D34 */
void QueueStageArt(uint32_t list);                                   /* ($011E1A, the stage art's lists) */
void LoadStageArt(void);                                             /* $011DD2 */
void StageArt0(void);                                                /* $011E86 */
void StageArt1(void);                                                /* $011EAA */
void StageArt2(void);                                                /* $011ECE */
void StageArt3(void);                                                /* $011EEE */
void StageArt4(void);                                                /* $011F0E */
void StageArt5(void);                                                /* $011F32 */
void StageArt6(void);                                                /* $011F56 */
void StageArt7(void);                                                /* $011F7E */
void StageArt8(void);                                                /* $011FA2 */
void StageArt9(void);                                                /* $011FBE */
void StageArt10(void);                                               /* $011FE2 */
void StageArt11(void);                                               /* $012006 */
void StageArt12(void);                                               /* $01202A */
void StageArt13(void);                                               /* $012046 */
void StageArt14(void);                                               /* $012068 */
void StageArt15(void);                                               /* $012090 */
void StageArt16(void);                                               /* $0120B4 */
void StageArt17(void);                                               /* $0120CC */
void StageArt18(void);                                               /* $0120F0 */
void StageArt19(void);                                               /* $012112 */
void StageArt20(void);                                               /* $012128 */
void StageArt21(void);                                               /* $01213E */
void StageArt23(void);                                               /* $012156 */
void StageConfig(uint32_t rec);                                      /* $012758 a0 */
void ClearWeaponTimers(void);                                        /* $0122A0 */
void ClearRam7800(void);                                             /* $01239A */
void StageSetupSpecial0(void);                                       /* $0121F0 */
void StageSetupSpecial(void);                                        /* $0121DE */
void StageSetup(void);                                               /* $01225C */
void StageSetup0(void);                                              /* $0122AE */
void StageSetup1(void);                                              /* $0122B8 */
void StageSetup2(void);                                              /* $0122C2 */
void StageSetup3(void);                                              /* $0122CC */
void StageSetup4(void);                                              /* $0122D6 */
void StageSetup5(void);                                              /* $0122E0 */
void StageSetup6(void);                                              /* $0122EA */
void StageSetup7(void);                                              /* $0122F4 */
void StageSetup8(void);                                              /* $012330 */
void StageSetup9(void);                                              /* $012372 */
void StageSetup10(void);                                             /* $01237C */
void StageSetup11(void);                                             /* $012386 */
void StageSetup12(void);                                             /* $012390 */
void StageSetup13(void);                                             /* $0123AC */
void StageSetup14(void);                                             /* $0123B6 */
void StageSetup15(void);                                             /* $0123C0 */
void StageSetup16(void);                                             /* $0123DE */
void StageSetup17(void);                                             /* $0124AA */
void StageSetup18(void);                                             /* $0124CC */
void StageSetup19(void);                                             /* $012538 */
void StageSetup20(void);                                             /* $01256E */
void StageSetup21(void);                                             /* $012584 */
void StageSetup22(void);                                             /* $01259A */
void StageSetup23(void);                                             /* $0125B0 */
void StageSetup24(void);                                             /* $0125DA */
void StageStart(void);                                               /* $01221C */
void StageStartSpecial(void);                                        /* $01219E */

/* ---- the HUD (stages_hud.c) ---- */
uint16_t QueueIconColumn(uint16_t q, uint16_t vram);                 /* $0131D6 a1, d3.w -> a1 */
void DrawIcon(uint16_t id, uint16_t vram);                           /* $0131AE d0.w, d3.w */
void DrawWeaponIcon(void);                                           /* $01319E */
void DrawWeaponIcons(void);                                          /* $013178 */
uint16_t HudDigits(uint16_t to, uint16_t from, uint16_t base, uint16_t n);   /* $01320C a0, a1, d5.w, d7.w -> a0 */
void DrawWeaponLine(uint32_t bcd);                                   /* $012E50 a4 */
void QueueWeaponArt(void);                                           /* $0133D4 */
void HudNothing(void);                                               /* $012B68 */
void UpdateHud(void);                                                /* $012B6A */
void HudSprites(uint16_t tile);                                      /* $013278 d0.w */

/* ---- the stages' flows (stages_flow.c) ---- */
void EndStage(void);                                                 /* ($010390, inside AdvanceStage) */
void AdvanceStage(void);                                             /* $0103B0 */
void PreloadNextStage(void);                                         /* $0103DC */
void PreloadNextStageLong(void);                                     /* $0103D4 */
void BossHealthInit(void);                                           /* $00FF54 */
void BossApproach(void);                                             /* $00FF4A */
void StageProcess(void);                                             /* $00FF16 */
void StageFlowA(uint16_t step, uint16_t obj);                        /* $00C83E d0.w, a5 */
void LineScrollSplit(void);                                          /* $00CB56 */
void FollowSplit(uint16_t obj);                                      /* $00CB8C a5 */
void FlowA00(uint16_t obj);                                          /* $00C8C2 a5 */
void FlowA02(uint16_t obj);                                          /* $00C8C6 a5 */
void FlowA04(uint16_t obj);                                          /* $00C8DC a5 */
void FlowA06(uint16_t obj);                                          /* $00C910 a5 */
void FlowA08(uint16_t obj);                                          /* $00C922 a5 */
void FlowA0A(uint16_t obj);                                          /* $00C92E a5 */
void FlowA0C(uint16_t obj);                                          /* $00C944 a5 */
void FlowA0E(uint16_t obj);                                          /* $00C978 a5 */
void FlowA12(uint16_t obj);                                          /* $00C99A a5 */
void FlowA14(uint16_t obj);                                          /* $00C9B0 a5 */
void FlowA16(uint16_t obj);                                          /* $00C9D4 a5 */
void FlowA18(uint16_t obj);                                          /* $00C9E0 a5 */
void FlowA1A(uint16_t obj);                                          /* $00C9F8 a5 */
void FlowA1C(uint16_t obj);                                          /* $00CA2C a5 */
void FlowA1E(uint16_t obj);                                          /* $00CA9A a5 */
void FlowA20(uint16_t obj);                                          /* $00CAB4 a5 */
void FlowA22(uint16_t obj);                                          /* $00CACC a5 */
void FlowA24(uint16_t obj);                                          /* $00CAE2 a5 */
void FlowA26(uint16_t obj);                                          /* $00CB26 a5 */
void FlowA28(uint16_t obj);                                          /* $00CB32 a5 */
void FlowA2A(uint16_t obj);                                          /* $00CB78 a5 */
void FlowA2C(uint16_t obj);                                          /* $00CB9E a5 */

void FlowA2E(uint16_t obj);                                          /* $00CBBA a5 */
void FlowA30(uint16_t obj);                                          /* $00CBBE a5 */
void FlowA32(uint16_t obj);                                          /* $00CBD0 a5 */
void FlowA34(uint16_t obj);                                          /* $00CC06 a5 */
void FlowA38(uint16_t obj);                                          /* $00CC3C a5 */
void FlowA3A(uint16_t obj);                                          /* $00CC4E a5 */
void FlowA3C(uint16_t obj);                                          /* $00CC84 a5 */

void TrainReset(void);                                               /* $00D5BC */
void TrainSpawn(void);                                               /* $00D5C8 */
void TrainPiece(uint16_t obj);                                       /* $00D624 a5 */
void TrainBlocks(void);                                              /* $00D654 */
void SetupObjectDC40(void);                                          /* $00D6D6 */
void LaunchObjectDC40(void);                                         /* $00D714 */
void ObjectDC40Fall(uint16_t obj);                                   /* $00D73E a5 */
void PaletteBE1E(void);                                              /* $00D75A */

void FlowA40(uint16_t obj);                                          /* $00CCA2 a5 */
void FlowA42(uint16_t obj);                                          /* $00CCC8 a5 */
void FlowA46(uint16_t obj);                                          /* $00CD90 a5 */
void FlowA48(uint16_t obj);                                          /* $00CDBC a5 */
void FlowA4A(uint16_t obj);                                          /* $00CDE2 a5 */
void FlowA4C(uint16_t obj);                                          /* $00CDFA a5 */
void FlowA4E(uint16_t obj);                                          /* $00CE0E a5 */

void Lightning(void);                                                /* $00D766 */
void SetBytes615D(uint32_t src);                                     /* $00CE2E a1 */
void RainColumns(void);                                              /* $00CEFA */
void StormFrame(void);                                               /* $00CEBC */
void FlowA50(uint16_t obj);                                          /* $00CE58 a5 */
void FlowA52(uint16_t obj);                                          /* $00CEA6 a5 */
void FlowA54(uint16_t obj);                                          /* $00CF6A a5 */
void FlowA56(uint16_t obj);                                          /* $00CF9A a5 */
void FlowA58(uint16_t obj);                                          /* $00CFDE a5 */
void FlowA5A(uint16_t obj);                                          /* $00CFC2 a5 */
void FlowA5C(uint16_t obj);                                          /* $00D01E a5 */
void FlowA5E(uint16_t obj);                                          /* $00D0AC a5 */
void FlowA60(uint16_t obj);                                          /* $00D08E a5 */
void FlowA62(uint16_t obj);                                          /* $00D0B4 a5 */
void FillRowsD(void);                                                /* ($012340, inside StageSetup8) */

void SkyScroll(void);                                                /* $00D538 */
void SkyFrame(void);                                                 /* $00D4BE */
void SkyFollow(uint16_t obj);                                        /* $00D4BA a5 */
void FlowA6C(uint16_t obj);                                          /* $00D3A6 a5 */
void FlowA76(uint16_t obj);                                          /* $00D422 a5 */
void FlowA72(uint16_t obj);                                          /* $00D49E a5 */
void FlowA70(uint16_t obj);                                          /* $00D468 a5 */
void FlowA74(uint16_t obj);                                          /* $00D594 a5 */

void StageFlowB(uint16_t obj);                                       /* $00D90E a5 */
void StartEffect30(void);                                            /* $00DE2E */
void CameraDrift(void);                                              /* $00DAEA */
void FlowB00(uint16_t obj);                                          /* $00D9D2 a5 */
void FlowB02(uint16_t obj);                                          /* $00D9DC a5 */
void FlowB04(uint16_t obj);                                          /* $00D9F2 a5 */
void FlowB06(uint16_t obj);                                          /* $00DA22 a5 */
void FlowB0A(uint16_t obj);                                          /* $00DA40 a5 */
void FlowB0C(uint16_t obj);                                          /* $00DA44 a5 */
void FlowB0E(uint16_t obj);                                          /* $00DA5A a5 */
void FlowB10(uint16_t obj);                                          /* $00DA94 a5 */
void FlowB14(uint16_t obj);                                          /* $00DAF4 a5 */
void FlowB16(uint16_t obj);                                          /* $00DB04 a5 */

void CountDown806E(void);                                            /* $00DCFC */
void FlowB18(uint16_t obj);                                          /* $00DB2E a5 */
void FlowB1A(uint16_t obj);                                          /* $00DB64 a5 */
void FlowB1C(uint16_t obj);                                          /* $00DB7E a5 */
void FlowB20(uint16_t obj);                                          /* $00DBA0 a5 */
void FlowB22(uint16_t obj);                                          /* $00DBBC a5 */

/* ---- group A's remaining states (stages_flow.c) ---- */
void FlowA10(uint16_t obj);                                          /* $00C98E a5 */
void FlowA36(uint16_t obj);                                          /* $00CC20 a5 */
void FlowA3E(uint16_t obj);                                          /* $00CC96 a5 */
void TrainDarken(void);                                              /* $00CD66 */
void FlowA44(uint16_t obj);                                          /* $00CD0A a5 */
void RainStop(void);                                                 /* $00D1FE */
void FlowA6A(uint16_t obj);                                          /* $00D2B6 a5 */
void FlowA68(uint16_t obj);                                          /* $00D286 a5 */
void FlowA66(uint16_t obj);                                          /* $00D1DA a5 */
void FlowA64(uint16_t obj);                                          /* $00D140 a5 */

/* ---- the rest of flow B, stages 13 to 16 (stages_flowb.c) ---- */
uint16_t StarsPhase(uint16_t *phase, uint32_t *step);                /* $00E3C0 -> d0.w, a0, a1 */
void StarsTile(void);                                                /* $00E34E */
void StarsDrift(void);                                               /* $00DCEE */
void FlowB08(uint16_t obj);                                          /* $00DA34 a5 */
void FlowB12(uint16_t obj);                                          /* $00DAA4 a5 */
void FlowB24(uint16_t obj);                                          /* $00DBCE a5 */
void FlowB26(uint16_t obj);                                          /* $00DBF4 a5 */
void FlowB2A(uint16_t obj);                                          /* $00DC88 a5 */
void FlowB28(uint16_t obj);                                          /* $00DC70 a5 */
void FlowB34(uint16_t obj);                                          /* $00DD0E a5 */
void FlowB2C(uint16_t obj);                                          /* $00DCC0 a5 */
void FlowB36(uint16_t obj);                                          /* $00DD2E a5 */
void FlowB38(uint16_t obj);                                          /* $00DD5E a5 */
void FlowB3A(uint16_t obj);                                          /* $00DDA6 a5 */
void FlowB3C(uint16_t obj);                                          /* $00DDE8 a5 */
void FlowB3E(uint16_t obj);                                          /* $00DE00 a5 */
void FlowB42(uint16_t obj);                                          /* $00DE4E a5 */
void FlowB40(uint16_t obj);                                          /* $00DE44 a5 */
void FlowB44(uint16_t obj);                                          /* $00DE60 a5 */
void FlowB46(uint16_t obj);                                          /* $00DE8E a5 */
void FlowB48(uint16_t obj);                                          /* $00DEA2 a5 */
void FlowB4A(uint16_t obj);                                          /* $00DEAA a5 */
void FlowB4C(uint16_t obj);                                          /* $00DECA a5 */
void FlowB4E(uint16_t obj);                                          /* $00DEEE a5 */
void FlowB50(uint16_t obj);                                          /* $00DF26 a5 */
void FlowB52(uint16_t obj);                                          /* $00DF34 a5 */
void FlowB54(uint16_t obj);                                          /* $00DF3C a5 */
void FlowB58(uint16_t obj);                                          /* $00DF8E a5 */
void FlowB56(uint16_t obj);                                          /* $00DF6C a5 */
void FlowB5A(uint16_t obj);                                          /* $00DF92 a5 */
void FlowB5C(uint16_t obj);                                          /* $00DFD2 a5 */
void FlowB5E(uint16_t obj);                                          /* $00DFDE a5 */
void FlowB62(uint16_t obj);                                          /* $00E084 a5 */
void FlowB60(uint16_t obj);                                          /* $00E056 a5 */
void FlowB64(uint16_t obj);                                          /* $00E09A a5 */
void FlowB68(uint16_t obj);                                          /* $00E110 a5 */
void FlowB66(uint16_t obj);                                          /* $00E0A2 a5 */
void FlowB6A(uint16_t obj);                                          /* $00E11C a5 */
void DescentSprites(void);                                           /* $00E1F2 */
void FlowB6C(uint16_t obj);                                          /* $00E1C0 a5 */
void FlowB70(uint16_t obj);                                          /* $00E1D6 a5 */
void FlowB72(uint16_t obj);                                          /* $00E1E8 a5 */
void FlowB74(uint16_t obj);                                          /* $00E256 a5 */

/* ---- flow C, stages 17 to 19 (stages_flowc.c) ---- */
void StageFlowC(uint16_t obj);                                       /* $00E42C a5 */
void ParallaxEighth(void);                                           /* $00E67A */
void FlowC00(uint16_t obj);                                          /* $00E4DE a5 */
void FlowC02(uint16_t obj);                                          /* $00E4FC a5 */
void FlowC04(uint16_t obj);                                          /* $00E512 a5 */
void FlowC06(uint16_t obj);                                          /* $00E54E a5 */
void FlowC08(uint16_t obj);                                          /* $00E562 a5 */
void FlowC0A(uint16_t obj);                                          /* $00E570 a5 */
void FlowC0C(uint16_t obj);                                          /* $00E5B6 a5 */
void FlowC0E(uint16_t obj);                                          /* $00E5D0 a5 */
void FlowC10(uint16_t obj);                                          /* $00E5EA a5 */
void FlowC12(uint16_t obj);                                          /* $00E602 a5 */
void FlowC14(uint16_t obj);                                          /* $00E636 a5 */
void FlowC16(uint16_t obj);                                          /* $00E644 a5 */
void FlowC18(uint16_t obj);                                          /* $00E656 a5 */
void FlowC28(uint16_t obj);                                          /* $00E686 a5 */
void FlowC2A(uint16_t obj);                                          /* $00E6AC a5 */
void FlowC2C(uint16_t obj);                                          /* $00E6BA a5 */
void FlowC30(uint16_t obj);                                          /* $00E6D6 a5 */
void FlowC32(uint16_t obj);                                          /* $00E6FC a5 */
void FlowC34(uint16_t obj);                                          /* $00E70A a5 */
void FlowC38(uint16_t obj);                                          /* $00E72C a5 */
void FlowC3A(uint16_t obj);                                          /* $00E752 a5 */
void FlowC3C(uint16_t obj);                                          /* $00E760 a5 */
void FlowC40(uint16_t obj);                                          /* $00E782 a5 */
void FlowC42(uint16_t obj);                                          /* $00E7A8 a5 */
void FlowC44(uint16_t obj);                                          /* $00E7B6 a5 */
void FillShaftRows(void);                                            /* $00EFE8 */
void ClearShaftBytes(void);                                          /* $00F02C */
void FillShaftTop(void);                                             /* $00F040 */
void ClearShaftTop(void);                                            /* $00F05C */
void FlowC70(uint16_t obj);                                          /* $00E7D8 a5 */
void FlowC72(uint16_t obj);                                          /* $00E830 a5 */
void FlowC74(uint16_t obj);                                          /* $00E846 a5 */
void FlowC76(uint16_t obj);                                          /* $00E858 a5 */
void FlowC78(uint16_t obj);                                          /* $00E876 a5 */
void ShaftDropA(void);                                               /* $00EC38 */
void ShaftDropB(void);                                               /* $00ECAA */
void ShaftDropRowB(void);                                            /* $00EC86 */
void FlowC7A(uint16_t obj);                                          /* $00E892 a5 */
void FlowC7C(uint16_t obj);                                          /* $00E8AA a5 */
void FlowC7E(uint16_t obj);                                          /* $00E8C0 a5 */
void ShaftTilesB(void);                                              /* $00EED8 */
void EndSpeedToZero(void);                                           /* $00F08C */
void FlowC80(uint16_t obj);                                          /* $00E8DC a5 */
int ShaftRowsB(void);                                                /* $00EF28 -> N */
void FlowC82(uint16_t obj);                                          /* $00E8FA a5 */
void FlowC84(uint16_t obj);                                          /* $00E90A a5 */
void ShaftRise(void);                                                /* $00ECCC */
void FlowC86(uint16_t obj);                                          /* $00E916 a5 */
void ShaftBob(void);                                                 /* $00ECF4 */
void FlowC88(uint16_t obj);                                          /* $00E930 a5 */
void FlowC8A(uint16_t obj);                                          /* $00E95C a5 */
void CentreCamera60(void);                                           /* $00E9A2 */
void FlyRiseA(void);                                                 /* $00ED32 */
void FlyFollowA(void);                                               /* $00ED7E */
void FlyDropB(void);                                                 /* $00ED9A */
void FlyUpA(void);                                                   /* $00EDE0 */
void FlyUpB(void);                                                   /* $00EE0A */
void FlyUpB2(void);                                                  /* $00EE36 */
void FlowC8C(uint16_t obj);                                          /* $00E9D0 a5 */
void FlowC8E(uint16_t obj);                                          /* $00EA06 a5 */
void FlowC90(uint16_t obj);                                          /* $00EA24 a5 */
void FlowC92(uint16_t obj);                                          /* $00EA3C a5 */
void NarrowFollow(uint16_t obj);                                     /* $00EA8C a5 */
void FlowC94(uint16_t obj);                                          /* $00EA76 a5 */
void FlowC96(uint16_t obj);                                          /* $00EAA4 a5 */
void FlyPaletteJobs(void);                                           /* $00EF7A */
void FlowC98(uint16_t obj);                                          /* $00EABA a5 */
int FlyTilesA(void);                                                 /* $00EFAC -> N */
void FlowC9A(uint16_t obj);                                          /* $00EADA a5 */
void FlowC9C(uint16_t obj);                                          /* $00EAF2 a5 */
void FlowC9E(uint16_t obj);                                          /* $00EB1A a5 */
void FlowCA0(uint16_t obj);                                          /* $00EB48 a5 */
void FlyChunks(void);                                                /* $00EF4C */

/* ---- flow D, stages 20 to 24 (stages_flowd.c) ---- */
void SpaceScroll(void);                                              /* $00FB72 */
void FloorScroll(void);                                              /* $00FBD8 */
void FloorEase(void);                                                /* $00FBA8 */
void DriftY(void);                                                   /* $00FB3A */
void FlowD02(uint16_t obj);                                          /* $00F1EC a5 */
void FlowD00(uint16_t obj);                                          /* $00F19A a5 */
void FlowD04(uint16_t obj);                                          /* $00F218 a5 */
void FlowD06(uint16_t obj);                                          /* $00F242 a5 */
void FlowD08(uint16_t obj);                                          /* $00F26C a5 */
void FloorTint(void);                                                /* $00FD08 */
void FloorTintDown(void);                                            /* $00FCF4 */
void FlowD0A(uint16_t obj);                                          /* $00F288 a5 */
void FlowD2C(uint16_t obj);                                          /* $00F304 a5 */
void FloorFarRows(void);                                             /* $00FC8C */
void FloorNearRows(void);                                            /* $00FD32 */
void FlowD0C(uint16_t obj);                                          /* $00F31C a5 */
void FlowD0E(uint16_t obj);                                          /* $00F350 a5 */
void FlowD10(uint16_t obj);                                          /* $00F3E0 a5 */
void FloorFarToB(void);                                              /* $00FC74 */
void FlowD12(uint16_t obj);                                          /* $00F402 a5 */
void WallRow(void);                                                  /* $00FE68 */
void FlowD14(uint16_t obj);                                          /* $00F42C a5 */
void FlowD16(uint16_t obj);                                          /* $00F448 a5 */
void FlowD18(uint16_t obj);                                          /* $00F484 a5 */
void FlowD1A(uint16_t obj);                                          /* $00F4C6 a5 */
void FlowD1C(uint16_t obj);                                          /* $00F528 a5 */
void LandScroll(void);                                               /* $00F788 */
void LandingLight(uint16_t slot);                                    /* $00FEC0 a0 */
void LandingLights(void);                                            /* $00FEA0 */
void FlowD1E(uint16_t obj);                                          /* $00F560 a5 */
void FlowD20(uint16_t obj);                                          /* $00F58E a5 */
void FlowD22(uint16_t obj);                                          /* $00F5EE a5 */
void WrapScroll22(void);                                             /* $00F724 */
void FlowD24(uint16_t obj);                                          /* $00F624 a5 */
void FlowD2E(uint16_t obj);                                          /* $00F662 a5 */
void FlowD26(uint16_t obj);                                          /* $00F67C a5 */
void SlowScroll22(void);                                             /* $00F6FA */
void FlowD28(uint16_t obj);                                          /* $00F686 a5 */
void FlowD2A(uint16_t obj);                                          /* $00F6A6 a5 */
void FlowD30(uint16_t obj);                                          /* $00F6C4 a5 */
void FlowD32(uint16_t obj);                                          /* $00F6F4 a5 */
void PlatformScroll(void);                                           /* $00F914 */
void FlowD40(uint16_t obj);                                          /* $00F7FA a5 */
void FlowD42(uint16_t obj);                                          /* $00F89C a5 */
void FlowD44(uint16_t obj);                                          /* $00F8B4 a5 */
void FlowD46(uint16_t obj);                                          /* $00F8D0 a5 */
void FlowD48(uint16_t obj);                                          /* $00F8EA a5 */
void Platform(uint16_t obj);                                         /* $00F950 a5 */
void FlowD4E(uint16_t obj);                                          /* $00F9B6 a5 */
void FlowD50(uint16_t obj);                                          /* $00FA0E a5 */
void FlowD52(uint16_t obj);                                          /* $00FA3A a5 */
void FlowD54(uint16_t obj);                                          /* $00FA5A a5 */
void FlowD62(uint16_t obj);                                          /* $00FA84 a5 */
void ParallaxSixteenth(void);                                        /* $00FAF8 */
void FlowD78(uint16_t obj);                                          /* $00FA94 a5 */
void FlowD76(uint16_t obj);                                          /* $00FA8A a5 */
void FlowD7A(uint16_t obj);                                          /* $00FAAA a5 */
void FlowD7C(uint16_t obj);                                          /* $00FAE0 a5 */
void FlowD7E(uint16_t obj);                                          /* $00FAEC a5 */
void FlowD8A(uint16_t obj);                                          /* $00FB08 a5 */
void FlowD8C(uint16_t obj);                                          /* $00FB1E a5 */
void LandingLightRun(uint16_t obj);                                  /* $00FEDE a5 */
void StageFlowD(uint16_t obj);                                       /* $00F0F0 a5 */

/* ---- pieces the flows and the bosses scatter (stages_pieces.c) ---- */
void FourSparksBucket(uint8_t bucket, uint16_t x, uint16_t y);       /* $00E28A d3.b, d5.w, d6.w */
void FourSparks(uint16_t x, uint16_t y);                             /* $00E288 d5.w, d6.w */
int SparkAtAngle(uint16_t angle, uint16_t x, uint16_t y);            /* $00E2F6 d4.w, d5.w, d6.w -> Z */
void RedrawStage22Chunks(void);                                      /* $00F752 */

/* ---- called, not ported yet (test/stubs_stages.c has their recorded stand-ins) ---- */
