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
void RasterEffect(void);                                             /* $026B8C */
void RasterNone(void);                                               /* $026BBA */
void ScrollLayoutNone(void);                                         /* $029F5A */

/* ---- a stage's frame, a new game (frontend_game.c) ---- */
uint16_t StageBcd(void);                                             /* $01C8B2 -> d0.w */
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
void PaletteBlack(void);                                             /* ($01CDB8, in NewGame's routine) */

/* ---- the messages' dispatcher (frontend_message.c) ---- */
void MessageDispatch(void);                                          /* $00A970 */
void MessageNext(void);                                              /* $00AA02 */
void MessageEnd(void);                                               /* $00AA08 */
void MessageNext2(void);                                             /* $00AA0E */

/* ---- a stage's modes (frontend_stage.c) ---- */
void StageIntro(void);                                               /* $01E264 */
void StageIntroWait(void);                                           /* $01E364 */
void IntroText(void);                                                /* $01E430 */
void StageEnter(void);                                               /* $01C3FA */
void StageEnterLit(void);                                            /* $01C546 */
void StageMode(void);                                                /* $01C65C */
void StageNothing(void);                                             /* $01CB30 */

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

/* ---- the enemies' shared helpers (frontend_combat.c) ---- */
void SpawnGhost(uint16_t slot, uint16_t from, uint16_t frames, uint16_t blink);   /* ($02A03C, inside the callers' routines) a0, a1, d3.w, d4.w */
void BlinkTimed(uint16_t obj);                                       /* $02A092 a5 */
void FlickerFrame(uint16_t obj);                                     /* $02A128 a0 */
void BigExplosion(uint16_t obj);                                     /* $02A2A4 a0 */
void BigExplosionSelf(uint16_t obj);                                 /* $02A2A2 a5 */
void BigExplosionRun(uint16_t obj);                                  /* $02A30E a5 */
void BigExplosionStill(uint16_t obj);                                /* $02A32A a5 */
int SpawnDebris(uint32_t *a0, uint32_t *a1);                         /* $02A39C -> Z, a0, a1 */
int SpawnDebrisTimed(uint32_t *a0, uint32_t *a1);                    /* $02A390 -> Z, a0, a1 */
void DebrisSound(void);                                              /* $02A3E6 */
uint32_t SpawnEffect(uint16_t obj, uint32_t list);                   /* $02A616 a0, a1 -> a1 */
uint32_t SpawnEffectSelf(uint16_t obj, uint32_t list);               /* $02A614 a5, a1 -> a1 */
uint32_t SpawnEffect58(uint16_t obj, uint32_t list);                 /* $02A64C a0, a1 -> a1 */
uint32_t SpawnEffectA4Self(uint16_t obj, uint32_t list);             /* $02A67E a5, a1 -> a1 */
uint32_t SpawnEffectA4(uint16_t obj, uint32_t list);                 /* $02A688 a0, a1 -> a1 */
void AnimateEffect(uint16_t obj);                                    /* $02A6D8 a5 */
void AnimateEffectFalling(uint16_t obj);                             /* $02A6D0 a5 */
void AnimateEffectFlip(uint16_t obj);                                /* $02A6B4 a5 */
void FrameScript(uint16_t obj);                                      /* $02A70A a5 */
void Spark88(uint16_t obj);                                          /* $02A79E a0 */
void Spark88Self(uint16_t obj);                                      /* $02A79C a5 */
void Spark188(uint16_t obj);                                         /* $02A7A6 a0 */
void Spark1A8(uint16_t obj);                                         /* $02A7AE a0 */
void Spark160(uint16_t obj);                                         /* $02A7BE a0 */
void Spark160Self(uint16_t obj);                                     /* $02A7BC a5 */
void DeleteAtAnimEnd(uint16_t obj);                                  /* $02A7E6 a5 */
void DeleteAtAnimEndFalling(uint16_t obj);                           /* $02A7DE a5 */
void DeleteTimed(uint16_t obj);                                      /* $02A7F6 a5 */
void FlipWithFrame(uint16_t obj);                                    /* $02A824 a5 */
void BlinkBySlot(uint16_t obj);                                      /* $02A834 a5 */
void FlashingSpark(uint16_t obj);                                    /* $02A80C a5 */
void FlashingSparkFalling(uint16_t obj);                             /* $02A804 a5 */
void Spark88Shake(uint16_t obj);                                     /* $02A418 a5 */
void Pickup424Look(uint16_t slot);                                   /* $02A0BE a0 */
int Pickup424Spawn(uint16_t *slot);                                  /* $02A0D6 -> Z, a0 */
void Pickup424(uint16_t obj);                                        /* $02A102 a5 */
void FallingPiece174(uint16_t slot);                                 /* $02A85E a0 */
void SpawnShot50(uint16_t slot, uint16_t obj, uint16_t angle, uint16_t dx, uint16_t dy);   /* $02AFDE a0, a5, d0.w, d1.w, d2.w */
void SpawnShot54(uint16_t slot, uint16_t obj, uint16_t dx, uint16_t dy);   /* $02B60C a0, a5, d1.w, d2.w */
void ShotScript(uint16_t obj);                                       /* $02A76E a5 */
void Shot50(uint16_t obj);                                           /* $02B03A a5 */
void Shot4C(uint16_t obj);                                           /* $02B0BC a5 */
void Shot54(uint16_t obj);                                           /* $02B652 a5 */
void FallingPiece174Run(uint16_t obj);                               /* $02A8A2 a5 */

/* ---- the cutscenes and their raster effects (frontend_cutscene.c) ---- */
void Object354At(uint16_t obj);                                      /* $02690E a5 */
uint16_t Object150At(uint16_t obj);                                  /* $0269E6 a5 -> a0 */
void QueueShockwavePattern(void);                                    /* $027376 */
void ShockwavePatternClear(void);                                    /* $0272A8 */
void ShockwavePattern150(void);                                      /* $0272BE */
void ShockwavePattern354(void);                                      /* $027302 */
void ShockwavePatternMask(void);                                     /* $0273BC */
void ShockwaveFlash(void);                                           /* $026E4C */
void ShockwaveEnd(uint16_t obj);                                     /* $026ACE a5 */
void Shockwave354(uint16_t obj);                                     /* $026928 a5 */
void Shockwave354Init(uint16_t obj);                                 /* $026942 a5 */
void Shockwave354Load(uint16_t obj);                                 /* $02695C a5 */
void Shockwave354Start(uint16_t obj);                                /* $026980 a5 */
void Shockwave354Run(uint16_t obj);                                  /* $0269B4 a5 */
void Shockwave354Wave(uint16_t obj);                                 /* $0269C4 a5 */
void Shockwave150(uint16_t obj);                                     /* $026A00 a5 */
void Shockwave150Init(uint16_t obj);                                 /* $026A1A a5 */
void Shockwave150Load(uint16_t obj);                                 /* $026A34 a5 */
void Shockwave150Start(uint16_t obj);                                /* $026A58 a5 */
void Shockwave150Run(uint16_t obj);                                  /* $026A8E a5 */
void Shockwave150Wave(uint16_t obj);                                 /* $026A9E a5 */
void RasterSetup(void);                                              /* $026AEE */
void RasterSetup0(void);                                             /* $026B08 */
void RasterSetup2(void);                                             /* $026B2A */
void RasterSetup8(void);                                             /* $026B4C */
void RasterSetup4(void);                                             /* $026B6E */
void CopyRows32(uint16_t to, uint16_t from, uint16_t n);             /* $026DE0 a0, a1, d7.w */
void CopyWaveRows(void);                                             /* $026DD6 */
void RasterWaveTables(void);                                         /* $0271BC */
void RasterWave(void);                                               /* $026BA6 */
void RasterWaveWide(void);                                           /* $0274CA */
void ClearWaveBuffer(void);                                          /* $026EAC */
void WaveRamp(void);                                                 /* $026BD6 */
void WaveTablesB(void);                                              /* $026D80 */
void WaveTablesC(void);                                              /* $026DB4 */
void WaveFill(void);                                                 /* $026CCA */
void RasterWaveB(void);                                              /* $026BAE */
void RasterWaveC(void);                                              /* $026BBC */
void ClearScaleBuffer(void);                                         /* $0268E8 */
void RunCommandsKeep(uint16_t list);                                 /* $0268D8 a0 */
void QueueScaledColumn(uint16_t list);                               /* $0267CA a0 */
uint32_t ResampleColumn(uint32_t src, uint16_t *dst, uint32_t step, uint32_t row_step, uint32_t pos);   /* $026700 a1, d0, d1, d2 -> d2, a5 */
void ScaleTiles(uint16_t list, uint32_t src);                        /* $02667C a0, a1 */
void ShipFloorInit(void);                                            /* $0260A2 */
void ShipFloorFrame(void);                                           /* $0260CE */
void ShipObject(uint16_t slot);                                      /* $01E996 a0 */
void ShipSpriteRow(uint16_t *at, uint16_t tile, uint16_t size, uint16_t y);   /* $01EB9E d0.w, d1.w, d3.w -> a0 */
void ShipSprites(void);                                              /* $01EB66 */
void ShipBob(void);                                                  /* $01EBB6 */
void ShipTint(uint16_t pal, uint16_t which, uint16_t count);         /* $01EC2A a0, d7.w, d5.w */
void ShipTintAll(void);                                              /* $01EC20 */
void ShipGroundScroll(void);                                         /* $01EC34 */
void ShipFlare(uint16_t dx);                                         /* $01ED3C d7.w */
void ShipFlares(uint16_t dx);                                        /* $01ED38 d7.w */
void ShipFlareRun(uint16_t obj);                                     /* $01ED62 a5 */
void ShipSpark(void);                                                /* $01ED7C */
void ShipBegin(void);                                                /* $01E924 */
void ShipApproach(void);                                             /* $01E9D8 */
void ShipFade(void);                                                 /* $01E9B0 */
void ShipLand(void);                                                 /* $01EA22 */
void ShipGround(void);                                               /* $01EA9A */
void ShipWalk(void);                                                 /* $01EAAE */
void ShipDoor(void);                                                 /* $01EAFA */
void ShipLiftOff(void);                                                /* $01EB2C */
void ShipDone(void);                                                 /* $01EB4E */
void ShipFrame(void);                                                /* $01E8F6 */
void ShipInit(void);                                                 /* $01E86A */
void CutsceneWalkInit(void);                                         /* $01EDC2 */
void CutsceneWalkFrame(void);                                        /* $01EE3C */
void CutsceneScaleInit(void);                                        /* $01EE5A */
void CutsceneScaleFrame(void);                                       /* $01EE66 */
void CutsceneVariantInit(void);                                      /* $01E83E */
void CutsceneVariantFrame(void);                                     /* $01E854 */
void CutsceneInit(void);                                             /* $01E76C */
void CutsceneFrame(void);                                            /* $01E7DE */
void EnterStage(void);                                               /* ($01E3DE, inside StageIntro) */
void FontDma(void);                                                  /* ($011256, inside LoadGameTiles) */

/* ---- the enemies' shots (frontend_shots.c) ---- */
void ReleaseHolders(uint16_t obj);                                   /* $02A8BA a5 */
void StillPicture(uint16_t obj);                                     /* $02A8EE a5 */
void StageBlock(uint16_t obj);                                       /* $02A94C a5 */
void AimedShot(uint16_t shot, uint16_t obj, uint16_t dx, uint16_t dy, uint16_t attr, uint16_t angle, uint16_t speed);/* $02B210 a0, a5, d0.w, d1.w, d2.w, d6.w, d7.w */
void AimedShotDefault(uint16_t shot, uint16_t obj, uint16_t dx, uint16_t dy, uint16_t attr, uint16_t angle);/* $02B206 a0, a5, d0.w, d1.w, d2.w, d6.w */
void DescribedShot0(uint16_t shot, uint16_t attr, uint16_t angle);   /* $02B4BE a0, d2.w, d6.w */
void DescribedShotAt(uint16_t which, uint16_t attr, uint16_t x, uint16_t y, uint16_t angle);/* $02B49E d1.w, d2.w, d3.w, d4.w, d6.w */
void BurstingShot(uint16_t obj);                                     /* $02B298 a5 */
void SparkShot(uint16_t obj);                                        /* $02B542 a5 */

/* ---- the weapon setup screen (frontend_setup.c) ---- */
void ClearSetupBuffers(void);                                        /* $01F002 */
void FillAmmo(void);                                                 /* $01F072 */
void ResetAmmo(void);                                                /* $01F05E */
void DrawSetupScreen(void);                                          /* $01F02E */
void WeaponSetupInit(void);                                          /* $01EE9E */
void WeaponSetupState(void);                                         /* $01F12C */
void WeaponSetup(void);                                              /* $01F084 */
void DrawSetupTitle(void);                                           /* $01F612 */
void DrawControlsLineLit(void);                                      /* ($01F68A, in DrawControlsLine's routine) */
void DrawControlsLine(void);                                         /* $01F696 */
void FindControls(void);                                             /* $01F6AC */
void DrawSetupLine3(void);                                           /* $01F70C */
void DrawSetupLine3Lit(void);                                        /* ($01F700, in DrawSetupLine3's routine) */
int ScrollToward(void);                                              /* $01F720 -> !Z */
void SetupArrows3(void);                                             /* $01F73C */
void SetupArrows2(void);                                             /* $01F784 */
void SetupFlash(void);                                               /* $01F7BE */
void FloorCell(uint16_t at, uint8_t a, uint8_t b);                   /* $01F9C4 d0.w, d1.b, d2.b */
void SetupFloor(void);                                               /* $01F82E */
void SetupChoose(void);                                              /* $01F496 */
void SetupWeapons(void);                                             /* $01F14E */
void SetupControls(void);                                            /* $01F238 */
void SetupMore(void);                                                /* $01F356 */
void SetupClear(void);                                               /* $01F3B8 */
void SetupConfirm(void);                                             /* $01F3E6 */
void SetupStart(void);                                               /* $01F464 */
void SetupDone(void);                                                /* $01F494 */

/* ---- the stages' times screen's text (frontend_times.c) ---- */
uint8_t Sbcd(uint8_t dst, uint8_t src, int *x);                      /* (a helper, the 68k's sbcd) */
uint32_t PutEnd(uint32_t at);                                        /* $020190 a0 -> a0 */
uint32_t PutSpace(uint32_t at);                                      /* $020196 a0 -> a0 */
uint32_t PutColon(uint32_t at);                                      /* $02019C a0 -> a0 */
uint32_t PutMark(uint32_t at);                                       /* $0201A2 a0 -> a0 */
uint32_t PutBcd2(uint8_t bcd, uint32_t at);                          /* $0201A8 d0.b, a0 -> a0 */
uint32_t PutBcd3(uint16_t bcd, uint32_t at);                         /* $0201C8 d0.w, a0 -> a0 */
uint8_t TimeDiff(uint8_t *seconds);                                  /* $020208 -> d2.b, d3.b */
uint32_t PutTimeDiff(uint32_t at);                                   /* $0201F4 a0 -> a0 */
uint16_t BcdToBin(uint16_t bcd);                                     /* $02040C d0.w -> d0.w */
uint32_t PutBcdByte(uint16_t n, uint32_t at, uint32_t table);        /* $020420 d0.w, a0, a1 -> a0 */
uint32_t PutHms(uint32_t seconds, uint32_t at, uint32_t table);      /* $0203E8 d6, a0, a1 -> a0 */
void TimesTotalLines(void);                                          /* $020318 */
void TimesTotals(void);                                              /* $02024A */
void TimesInit(void);                                                /* $01FC26 */
void TimesDrawLines(void);                                           /* $01FDEC */
void TimesScrollIn(void);                                            /* $01FEAE */
void TimesArrivalSound(void);                                        /* $01FFF0 */
void TimesDrawMore(void);                                            /* $01FEE2 */
void TimesCursorSound(void);                                         /* $020592 */
void TimesRedrawLine(void);                                          /* $02042E */
void TimesScrollStep(void);                                          /* $01FFCA */
void TimesHighlight(void);                                           /* $0205AE */
void TimesScroll(void);                                              /* $01FFAA */
void TimesPadStep(void);                                             /* $020024 */
void TimesInput(void);                                               /* $020016 */
void StageTimesState(void);                                          /* $01FC0E */
void StageTimes(void);                                               /* $01FBEC */

/* ---- called, not ported yet (test/stubs_frontend.c has their recorded stand-ins) ---- */
