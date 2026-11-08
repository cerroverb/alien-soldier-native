/* The sound driver's routines (sound.c), the 68k's side of the sound, a sequencer in the style of
 * Sega's SMPS run once a frame from the vertical blank. Registers as in game.h, a5 is the track
 * (its work RAM offset), a4 the track's data, d5 a note or a command. A routine that ends its
 * track's update for the frame (the 68k pops its caller's return address) returns 1. */
#pragma once
#include <stdint.h>

/* ---- the frame, the requests ---- */
void UpdateSound(void);                                              /* $000BD4 */
int QueueSound(uint8_t id);                                          /* $0034EE d0.b -> !Z */
int QueueSoundUnless1(uint8_t id);                                   /* $0034DA d0.b -> !Z */
int QueueSoundUnless2(uint8_t id);                                   /* $0034E4 d0.b -> !Z */
void SoundDriver(void);                                              /* $082324 */
void SoundInit(void);                                                /* $082328 */
void SoundTakeRequests(void);                                        /* $0829AA */
int SoundPlayRequest(void);                                          /* $082A1A -> - */
void SoundCmdFadeOut(void);                                          /* $082A7E */
void SoundCmdStopEffects(void);                                      /* $082A82 */
void SoundCmdStopSpecial(void);                                      /* $082A86 */
void SoundCmdStop(void);                                             /* $082A8A */
uint8_t SoundSampleHeader(uint32_t desc, uint8_t *b1, uint8_t *b2, uint8_t *b3);   /* $082DC2 a0 -> d2.b, d3.b, d4.b, d5.b */
void SoundStopEffects(void);                                         /* $08329C */
void SoundStopSpecial(void);                                         /* $083340 */
void SoundFadeOut(void);                                             /* $0833BC */
void SoundTempo(void);                                               /* $08342A */
void SoundClearMusic(void);                                          /* $0834D2 */
void SoundDuck(void);                                                /* $0836A0 */

/* ---- the tracks ---- */
int SoundDacTrack(uint16_t t);                                       /* $0823D6 a5 -> - */
void SoundFmTrack(uint16_t t);                                       /* $082552 a5 */
int SoundFmNextNote(uint16_t t);                                     /* $08257C a5 -> - */
void SoundFmNote(uint16_t t, uint8_t note, uint32_t data);           /* $0825B2 a5, d5.b, a4 */
void SoundSetDuration(uint16_t t, uint8_t n);                        /* $0825E4 a5, d5.b */
void SoundNoteStart(uint16_t t, uint32_t data);                      /* $082604 a5, a4 */
int SoundNoteFill(uint16_t t);                                       /* $08264C a5 -> - */
void SoundModulate(uint16_t t);                                      /* $082674 a5 */
void SoundFmNoteFreq(uint16_t t);                                    /* $0826C4 a5 */
uint16_t SoundFreq(uint16_t t);                                      /* $082714 a5 -> d6.w */
void SoundPanStart(uint16_t t);                                      /* $0827F0 a5 */
void SoundPan0Start(uint16_t t);                                     /* $082802 a5 */
void SoundPan1Start(uint16_t t);                                     /* $082804 a5 */
void SoundPan2Start(uint16_t t);                                     /* $082806 a5 */
void SoundPan3Start(uint16_t t);                                     /* $082808 a5 */
void SoundPanStep(uint16_t t);                                       /* $08280A a5 */
void SoundPan0Step(uint16_t t);                                      /* $08281C a5 */
void SoundPan1Step(uint16_t t);                                      /* $08281E a5 */
void SoundPan2Step(uint16_t t);                                      /* $082820 a5 */
void SoundPan3Step(uint16_t t);                                      /* $082822 a5 */
void SoundPanRestart(uint16_t t);                                    /* $082824 a5 */
void SoundWritePan(uint16_t t, uint8_t pan);                         /* $08289A a5, d1.b */
void SoundLoadVoice(uint16_t t, uint16_t voice, uint32_t table);     /* $0839DC a5, d0.w, a1 */
void SoundFmVolume(uint16_t t);                                      /* $083A8E a5 */
void SoundPsgTrack(uint16_t t);                                      /* $084A70 a5 */
int SoundPsgNextNote(uint16_t t);                                    /* $084A96 a5 -> - */
void SoundPsgNote(uint16_t t, uint8_t note, uint32_t data);          /* $084ACA a5, d5.b, a4 */
void SoundPsgNoteFreq(uint16_t t);                                   /* $084AFA a5 */
void SoundPsgEnvelope(uint16_t t);                                   /* $084B46 a5 */
void SoundPsgSetVolume(uint16_t t, uint8_t volume);                  /* $084B98 a5, d6.b */
void SoundPsgNoteOff(uint16_t t);                                    /* $084BEA a5 */
void SoundPsgOff(uint16_t t);                                        /* $084BF0 a5 */

/* ---- the chips ---- */
void SoundSilenceOps(uint16_t t);                                    /* $083454 a5 */
void SoundKeyOffAll(void);                                           /* $08347C */
void SoundSilenceTl(void);                                           /* $083490 */
void SoundNoteOff(uint16_t t);                                       /* $08357E a5 */
void SoundKeyOff(uint16_t t);                                        /* $08358A a5 */
void SoundYmFree(uint16_t t, uint8_t reg, uint8_t value);            /* $083596 a5, d0.b, d1.b */
void SoundYm(uint8_t reg, uint8_t value);                            /* $0835A0 d0.b, d1.b */
void SoundYmChannel(uint16_t t, uint8_t reg, uint8_t value);         /* $0835A4 a5, d0.b, d1.b */
void SoundYm1(uint8_t reg, uint8_t value);                           /* $0835B0 d0.b, d1.b */
void SoundYm2(uint8_t reg, uint8_t value);                           /* $083618 d0.b, d1.b */
void SoundDelay(void);                                               /* $08367E */

/* ---- the tracks' commands ($E0-$FF), each takes the track and its data, returns 1 when the
 * track's update ends (a stop) ---- */
int SoundCommand(uint16_t t, uint8_t cmd, uint32_t *data);           /* $083820 a5, d5.b -> -, a4 */
int SoundCmdPan(uint16_t t, uint32_t *data);                         /* $08382A a5 -> -, a4 */
int SoundCmdDetune(uint16_t t, uint32_t *data);                      /* $08382E a5 -> -, a4 */
int SoundCmdComm(uint16_t t, uint32_t *data);                        /* $083832 a5 -> -, a4 */
int SoundCmdSilence(uint16_t t, uint32_t *data);                     /* $083836 a5 -> -, a4 */
int SoundCmdPanAnim(uint16_t t, uint32_t *data);                     /* $08383A a5 -> -, a4 */
int SoundCmdVolumeFmPsg(uint16_t t, uint32_t *data);                 /* $08383E a5 -> -, a4 */
int SoundCmdVolumeFm(uint16_t t, uint32_t *data);                    /* $083842 a5 -> -, a4 */
int SoundCmdTie(uint16_t t, uint32_t *data);                         /* $083846 a5 -> -, a4 */
int SoundCmdNoteFill(uint16_t t, uint32_t *data);                    /* $08384A a5 -> -, a4 */
int SoundCmdLfo(uint16_t t, uint32_t *data);                         /* $08384E a5 -> -, a4 */
int SoundCmdTempo(uint16_t t, uint32_t *data);                       /* $083852 a5 -> -, a4 */
int SoundCmdQueue(uint16_t t, uint32_t *data);                       /* $083856 a5 -> -, a4 */
int SoundCmdVolumePsg(uint16_t t, uint32_t *data);                   /* $08385A a5 -> -, a4 */
int SoundCmdYmChannel(uint16_t t, uint32_t *data);                   /* $08385E a5 -> -, a4 */
int SoundCmdYm(uint16_t t, uint32_t *data);                          /* $083862 a5 -> -, a4 */
int SoundCmdVoice(uint16_t t, uint32_t *data);                       /* $083866 a5 -> -, a4 */
int SoundCmdModulation(uint16_t t, uint32_t *data);                  /* $08386A a5 -> -, a4 */
int SoundCmdEnvelopeFmPsg(uint16_t t, uint32_t *data);               /* $08386E a5 -> -, a4 */
int SoundCmdStopTrack(uint16_t t, uint32_t *data);                   /* $083872 a5 -> -, a4 */
int SoundCmdNoise(uint16_t t, uint32_t *data);                       /* $083876 a5 -> -, a4 */
int SoundCmdEnvelope(uint16_t t, uint32_t *data);                    /* $08387A a5 -> -, a4 */
int SoundCmdVolEnvelope(uint16_t t, uint32_t *data);                 /* $08387E a5 -> -, a4 */
int SoundCmdJump(uint16_t t, uint32_t *data);                        /* $083882 a5 -> -, a4 */
int SoundCmdLoop(uint16_t t, uint32_t *data);                        /* $083886 a5 -> -, a4 */
int SoundCmdCall(uint16_t t, uint32_t *data);                        /* $08388A a5 -> -, a4 */
int SoundCmdReturn(uint16_t t, uint32_t *data);                      /* $08388E a5 -> -, a4 */
int SoundCmdDivider(uint16_t t, uint32_t *data);                     /* $083892 a5 -> -, a4 */
int SoundCmdTranspose(uint16_t t, uint32_t *data);                   /* $083896 a5 -> -, a4 */
int SoundCmdModOn(uint16_t t, uint32_t *data);                       /* $08389A a5 -> -, a4 */
int SoundCmdModOff(uint16_t t, uint32_t *data);                      /* $08389E a5 -> -, a4 */
int SoundCmdFm3(uint16_t t, uint32_t *data);                         /* $0838A2 a5 -> -, a4 */
