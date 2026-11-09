/* The routines in $00354A-$00C83D, arithmetic, the score, the palette's fades, the results,
 * the text engine, the story, planet, credits and ship sequences, the title, options and
 * password screens. Included from game.h, the comments' format is game.h's. */
#pragma once

/* ---- angles and the score (ui_math.c) ---- */
uint16_t Atan2(uint16_t dx, uint32_t *d1, uint32_t *a0);             /* $003580 d0.w -> d2.w, d1, a0 */
uint16_t AngleIndex(uint16_t dx, uint32_t *d1, uint32_t *a0);        /* $00355A d0.w -> d2.w, d1, a0 */
uint16_t AngleToPlayer(uint16_t obj, uint32_t *d1, uint32_t *a0);    /* $00354A a5 -> d2.w, d1, a0 */
void AddScore(uint32_t points);                                      /* $003954 d0 */
uint8_t Abcd(uint8_t a, uint8_t b, int *x);                          /* (a helper, the 68k's abcd) */

/* ---- the palette's fades and flashes (ui_math.c) ---- */
uint16_t TintColour(uint16_t colour, uint16_t which, uint16_t red, uint16_t green, uint16_t blue);   /* $003B9A d6.w, d0.w, d1.w, d2.w, d3.w -> d6.w */
void TintLevels(uint16_t level, uint16_t *red, uint16_t *green, uint16_t *blue);   /* $003B66 d0.w -> d1.w, d2.w, d3.w */
void FadeStep(void);                                                 /* $0039AA */
uint16_t FlashLevel(uint16_t *which);                                /* $003AE4 -> d0.w, d7.w */
void TintColours(uint16_t level, uint16_t count, uint16_t which, uint16_t pal);   /* $003B32 d0.w, d5.w, d7.w, a0 */
void TintPalette(uint16_t level);                                    /* $003B28 d0.w */
void FlashLine1(void);                                               /* $003ABA */
void FlashList(uint32_t list);                                       /* $003ADE a4 */
void FlashReset(void);                                               /* $003C0E */
void FlashColours(uint32_t list);                                    /* $003C26 a2 */
void FlashColoursDefault(void);                                      /* $003C20 */
uint32_t FlashResetList(void);                                       /* $003C08 -> a2 */
uint16_t AngleToPlayerFrom(uint16_t obj, uint32_t *d1);              /* $003564 a0 -> d2.w, d1 */
uint16_t SinCos(uint16_t angle, uint16_t *d1);                       /* $008618 d0.w -> d0.w, d1.w */

/* ---- the palette's cycles and effects in a stage (ui_palette.c) ---- */
void TintList(uint16_t level, uint32_t *list);                       /* $003E5A d0.w -> a2 */
void TintListBy(uint32_t *list, uint16_t red, uint16_t green, uint16_t blue);   /* ($003E5E, inside TintList) */
int FadeListTowards(uint16_t target, uint32_t *list);                /* $003F3E d0.w -> !Z, a2 */
int FadeListToColours(uint32_t list, uint32_t colours);              /* $003FB6 a2, a3 -> !Z */
void TintByLevel(void);                                              /* $004030 */
void CycleNone(void);                                                /* $00410A */
uint16_t CycleLight(void);                                           /* $0040E8 -> d0.w */
uint16_t CycleBlink(void);                                           /* $0040C0 -> d0.w */
uint16_t CycleAlternate(void);                                       /* $00411C -> d0.w */
uint16_t CycleTimed(void);                                           /* $004132 -> d0.w */
void CycleSets(void);                                                /* $00415E */
uint16_t CycleFlames(void);                                          /* $0041A8 -> d0.w */
void CycleFixed(void);                                               /* $004258 */
uint16_t CycleGreen(void);                                           /* $0042A4 -> d0.w */
uint16_t PaletteCycle(uint16_t d0);                                   /* $004094 d0.w -> d0.w */
void EffectPulse(void);                                              /* $004336 */
void EffectDarken(void);                                             /* $004360 */
void EffectBrighten(void);                                           /* $004368 */
void PaletteEffect(void);                                            /* $004316 */

/* ---- text drawn by DMA (ui_text.c) ---- */
void QueueRowDma(uint16_t count, uint16_t vram);                     /* $004594 d3.w, d4.w */
void DrawTextTall(uint16_t tile, uint16_t vram, uint32_t text);      /* $0045D2 d0.w, d4.w, a0 */
uint16_t DrawText(uint16_t tile, uint16_t vram, uint32_t text);      /* $004614 d0.w, d4.w, a0 -> d3.w */
void DrawNumber(uint32_t bcd, uint16_t tile, uint16_t vram, uint16_t digits);   /* $004386 d0, d1.w, d4.w, d7.w */
void QueueRowDma82(uint16_t count, uint16_t vram);                   /* $0075C4 d3.w, d4.w */
void DrawTextTall82(uint16_t tile, uint16_t vram, uint32_t text);    /* $00758C d0.w, d4.w, a0 */
void QueueDmaFrom(uint32_t src, uint16_t vram);                      /* $00755A d0, d4.w */

/* ---- the opening (ui_intro.c) ---- */
void IntroInit(void);                                                /* $004840 */
void Intro(void);                                                    /* $0048FC */
void IntroState(void);                                               /* $00495E */
void IntroStart(void);                                               /* $00498A */
void IntroSound(void);                                               /* $004998 */
void IntroWait(void);                                                /* $0049B4 */
void IntroDarken(void);                                              /* $0049CE */
void IntroJobs(void);                                                /* $004A16 */
void IntroPicture(void);                                             /* $004A5C */
void IntroBrighten(void);                                            /* $004ACE */
void IntroSound2(void);                                              /* $004B08 */
void IntroTitle(void);                                               /* $004B24 */
void ZoomShade(void);                                                /* $004D02 */
void ZoomIn(void);                                                   /* $004D42 */
void ZoomOut(void);                                                  /* $004FD6 */
void IntroLast(void);                                                /* $0050F8 */
void IntroLeave(void);                                               /* $005130 */
void IntroEnd(void);                                                 /* ($005102, in IntroLast, the logos' Start too) */
void StoryText(void);                                                /* $00588C */
void StoryTextStart(void);                                           /* $0058A8 */
void StoryTextColours(void);                                         /* $005904 */
void StoryTextScroll(void);                                          /* $005936 */
void IntroCredits(void);                                             /* $007484 */
void CreditsStart(void);                                             /* $0074AC */
void CreditsType(void);                                              /* $0074E6 */
void CreditsDone(void);                                              /* $007558 */
uint32_t LoadColours(uint32_t list, uint32_t *copy);                 /* $00BA00 a0 -> a0, a2 */
void LoadColoursKeep(uint32_t list);                                 /* $00B9EA a0 */
void PaletteFromList(uint32_t lists);                                /* $00B900 a4 */

/* ---- pieces of the screens between the stages (ui_screens.c) ---- */
void DrawSpriteGrid(void);                                           /* $00769A */
void TimedBurst(uint16_t obj);                                       /* $009274 a5 */
void PausingFall(uint16_t obj);                                      /* $0092AE a5 */
void PausingFall0(uint16_t obj);                                     /* $0092C2 a5 */
void PausingFall2(uint16_t obj);                                     /* $0092F8 a5 */
void PausingFall4(uint16_t obj);                                     /* $00930E a5 */
void MaskFill(void);                                                 /* $0077BA */
uint16_t MaskBit(uint16_t i, uint32_t *word, uint32_t *command);     /* $007988 d0.w -> d2.w, a2, d6 */
void MaskHide(void);                                                 /* $0078C0 */
void MaskShow(void);                                                 /* $007924 */
void SetObjectScript(uint16_t obj, uint16_t i);                      /* $0081B4 a5, d1.w */

/* ---- the title (ui_title.c) ---- */
void TitleInit(void);                                                /* $009322 */
void Title(void);                                                    /* $009478 */
void TitleItem1(uint16_t tile);                                      /* $00959A d0.w */
void TitleItem2(uint16_t tile);                                      /* $0095AA d0.w */
void TitleItem3(uint16_t tile);                                      /* $0095BA d0.w */
void TitleBlink(void);                                               /* $00A190 */

/* ---- the options (ui_options.c) ---- */
void OptionsInit(void);                                              /* $0095CA */
void Options(void);                                                  /* $009774 */
void OptionsInput(void);                                             /* $0097EE */
void OptionsLine0(void);                                             /* $0098E0 */
void OptionsLine1(uint8_t press);                                    /* $0098F8 d5.b */
void OptionsMusic(uint8_t press);                                    /* $009C4C d5.b */
void OptionsEffect(uint8_t press);                                   /* $009CFC d5.b */
void OptionsLine2(void);                                             /* $009DA0 */
void OptionsLine3(void);                                             /* $009DB8 */
void QueueRowDmaTo(uint16_t count, uint16_t vram);                   /* $00A00E d3.w, d0.w */
void OptionsFlash(void);                                             /* $00A168 */
void OptionsCursor(uint16_t x, uint16_t y, uint32_t script);         /* $00A346 d0.w, d1.w, d2 */
void OptionsNone(void);                                              /* $00A368 */
void OptionsExtraInit(void);                                         /* $009DD0 */
void OptionsExtra(void);                                             /* $009E88 */
void OptionsExtraInput(void);                                        /* $009EF6 */

/* ---- the password screen (ui_options.c) ---- */
void PasswordInit(void);                                             /* $00A3A0 */
void Password(void);                                                 /* $00A4B6 */
void PasswordInput(void);                                            /* $00A550 */
void PasswordLine1(uint32_t *text);                                  /* $00A7FC -> a0 */
void PasswordLine2(uint32_t *text);                                  /* $00A802 -> a0 */

/* ---- the messages over a stage, the results' sprites (ui_message.c) ---- */
void MessageRow(uint16_t dy, uint16_t dx, uint32_t *list);           /* $00B40A d5.w, d6.w -> a0 */
void MessageSpritesAt(uint32_t list);                                /* $00B3E6 a0 */
void MessageSprites(uint32_t list);                                  /* $00B3F0 a0 */
void MessageLetter(void);                                            /* $00B38C */
void MessageType(void);                                              /* $00AAA2 */
void MessageBlink(void);                                             /* $00AAC6 */
void MessageDrop(void);                                              /* $00AADC */
void MessageFall(void);                                              /* $00AB14 */
void SpriteLetters(uint32_t text);                                   /* $00B326 a0 */
void ResultRays(uint32_t *a0, uint32_t *a1);                         /* $00B268 -> a0, a1 */
void ResultSprites(void);                                            /* $00B22C */
void ResultDigits(void);                                             /* $00B2EA */
void ResultText(void);                                               /* $00B1E0 */
void ResultTextDigits(void);                                         /* $00B1F8 */
void MessageStart(uint16_t event);                                   /* $00B44E d0.w */
void MessageStart2(uint16_t event);                                  /* $00B4E4 d0.w */
void MessageDarkType(void);                                          /* $00AEB8 */
void MessageDark(void);                                              /* $00AE9A */
void MessageSoundType(void);                                         /* $00AF94 */
void MessageSound(void);                                             /* $00AF82 */
void MessageWait(void);                                              /* $00B018 */
void MessageWaitStart(void);                                         /* $00B00E */
void MessageText3(void);                                             /* $00B026 */
void ResultType(void);                                               /* $00B03A */
void ResultClose(void);                                              /* $00B088 */
void ResultOpen(void);                                               /* $00B0B6 */
void ResultBonus(void);                                              /* $00B0D8 */
void ResultBonusIn(void);                                            /* $00B136 */
void ResultBonusWait(void);                                          /* $00B156 */
void ResultBonusApart(void);                                         /* $00B16C */
void ResultBonusAdd(void);                                           /* $00B18C */
void MessageNumber(void);                                            /* $00AEE4 */
void MessageBlinkWord(void);                                         /* $00AFB8 */

/* ---- called, not ported yet (test/stubs_ui.c has their recorded stand-ins) ---- */
