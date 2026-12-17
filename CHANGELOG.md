# Changelog

## 0.3.0 (17 December 2026)

Bring your own ROM of Alien Soldier (J), the 2 MB retail cartridge.

**Downloads**

| | |
|---|---|
| `aliensoldier-0.3.0-linux-x64.tar.gz` | x86-64 Linux with glibc 2.28 or later, needs SDL3 (`libSDL3.so.0`) |
| `aliensoldier-0.3.0-linux-arm64.tar.gz` | 64-bit ARM Linux with glibc 2.28 or later, needs SDL3 (`libSDL3.so.0`) |
| `SHA256SUMS` | the files' checksums |

**Changed**

- The license is GPL v3 (`LICENSE`). The gunstars authors' MIT notice for the code this project
  started from is kept in `LICENSE-MIT`.
- `--slowdown on` follows BlastEm much more closely. The game's routines are timed by their
  68000 instructions instead of averaged costs, the bus refresh and the H-interrupt's start
  follow BlastEm, and routines that were charged twice or after the work they call are fixed.
  Lag frames per stage now match BlastEm's within 10 on all but four stages.
- Drawing fixes found against BlastEm's pictures, stage 9's bottom band (the wrong H-interrupt
  handler ran), a one-line seam where an H-interrupt handler's writes landed in the line's
  horizontal blank, and a flipped sprite cut by the sprite dot limit on the wrong side.

## 0.2.0 (25 November 2026)

Bring your own ROM of Alien Soldier (J), the 2 MB retail cartridge.

**Downloads**

| | |
|---|---|
| `aliensoldier-0.2.0-linux-x64.tar.gz` | x86-64 Linux with glibc 2.28 or later, needs SDL3 (`libSDL3.so.0`) |
| `aliensoldier-0.2.0-linux-arm64.tar.gz` | 64-bit ARM Linux with glibc 2.28 or later, needs SDL3 (`libSDL3.so.0`) |
| `SHA256SUMS` | the files' checksums |

**Changed**

- The Linux build runs on SDL3 instead of SDL2. Input to frame, frame pacing and sound measured the
  same as on SDL2. `make SDL=2` still builds on SDL2, and Windows and macOS stay on SDL2.
- The README explains where `--slowdown on` stops matching BlastEm and why.

## 0.1.0 (20 November 2026), the first release

Bring your own ROM of Alien Soldier (J), the 2 MB retail cartridge.

**Downloads**

| | |
|---|---|
| `aliensoldier-0.1.0-linux-x64.tar.gz` | x86-64 Linux from about 2018 on (glibc 2.28), needs SDL2 (`libsdl2-2.0-0`, `SDL2`, `sdl2`) |
| `SHA256SUMS` | the files' checksums |

**Fixed**

- Graphics, found by comparing every picture with BlastEm's over the attract demo, a whole game and
  every stage, a stage's bottom band showed the wrong plane (the H-interrupt's plane swap took
  another effect's handler, stages 9, 10, 11 and others), a one-line seam at H-interrupt splits,
  a flipped sprite on an overfull line lost the wrong side (explosions and busy lines in most
  stages). The attract demo, a whole game and stages 1, 14 and 15 now match BlastEm picture for
  picture.

**Changed**

- Record is Alt+Enter (it no longer presses Start), full screen F11. A settings file with
  Record on F11 moves it.

**New**

- Run-ahead (Esc, Options, Run-ahead, 0 to 8 frames), 2 by default, the game's own input delay
  (1 frame for A, B and Start, 2 for the directions and C, measured in play) taken away. The game
  runs as without it, its sound and its frames' pacing the same.
- Vsync is off by default (the least delay). Esc, Video has Frame pacing (sound, or display, each
  frame run from the screen's refresh and shown at the next, with vsync, on a ~60 Hz screen, the
  sound stretched to follow) and Late input (the controls read up to 12 ms after the refresh).
- A ROM can be dropped on the window, it loads, is remembered, and the game starts again with it.
- Double buffering on the Linux console (KMSDRM) and the Raspberry Pi, a frame sooner on screen
  there than their third buffer. SDL_VIDEO_DOUBLE_BUFFER=0 in the environment turns it off.
- Save states can be taken while graphics load in the background (a stage's start, a boss's
  arrival), not only between them.
- A Low-pass setting (Esc, Sound, `--lowpass on`), off by default, the muffled sound of a Model 1
  console, BlastEm's filter (a one-pole low-pass at 3,390 Hz, its coefficient the same).

**Not done yet**

- Exact slowdown (`--slowdown on`), the lag frames follow BlastEm's through most of the attract
  demo and the stages, then part (README, Work in progress, slowdown). Off by default.
- Online play is in the menu but not tested with this game.
- Windows and macOS builds are not made for this release.

## 0.1.0-pre3 (15 November 2026), slowdown closer to BlastEm's, loads at the console's pace

A third pre-release, for testing before 0.1.0. Bring your own ROM of Alien Soldier (J), the 2 MB
retail cartridge.

**Downloads**

| | |
|---|---|
| `aliensoldier-0.1.0-pre3-linux-x64.tar.gz` | x86-64 Linux from about 2018 on (glibc 2.28), needs SDL2 (`libsdl2-2.0-0`, `SDL2`, `sdl2`) |
| `SHA256SUMS` | the files' checksums |

**Changed**

- Slowdown (`--slowdown on`), the time the Z80's sample reads take from the 68k is charged while
  the game's logic runs, as on BlastEm, not after it, stage 19's lag frames from pass 1700, 71
  against BlastEm's 74 (47 in pre2). Stages 3 and 7 lag on the same frames as BlastEm throughout
  the runs checked.
- Stage 21's load no longer pays one DMA twice (both settings, with slowdown on it now lasts as
  long as on BlastEm, within 0.006%).
- Slowdown off keeps the cartridge's lag frames everywhere but in play (StageMode), the intro,
  the title, the menus and the loads take as long as on a console, so their sound falls where it
  does on BlastEm.
- `--wav FILE` records the sound as made.

## 0.1.0-pre2 (14 November 2026), native drum samples, a Slowdown setting

A second pre-release, for testing before 0.1.0. Bring your own ROM of Alien Soldier (J), the 2 MB
retail cartridge.

**Downloads**

| | |
|---|---|
| `aliensoldier-0.1.0-pre2-linux-x64.tar.gz` | x86-64 Linux from about 2018 on (glibc 2.28), needs SDL2 (`libsdl2-2.0-0`, `SDL2`, `sdl2`) |
| `SHA256SUMS` | the files' checksums |

**New**

- The Z80's drum and voice samples are played natively with slowdown off (the default), every
  DAC level and every YM2612 write the same, at the same master clock, as the instruction port
  and the original's recorded traces.
- The menu (Esc) has a Game page with Slowdown, kept in settings.ini, `--slowdown` overrides it.
- The release build charges the game's time as the test build does (0.1.0-pre1's first build
  did not), the 28 golden runs identical on both, and states go on as the runs did.

## 0.1.0-pre1 (13 November 2026), a pre-release for testing

Alien Soldier, Treasure's 1995 Mega Drive run-and-gun, rebuilt in C on
[pulseman](https://github.com/1nputs/pulseman). Bring your own ROM of Alien Soldier (J), the 2 MB
retail cartridge. This is a pre-release, for testing before 0.1.0.

**Downloads**

| | |
|---|---|
| `aliensoldier-0.1.0-pre1-linux-x64.tar.gz` | x86-64 Linux from about 2018 on (glibc 2.28), needs SDL2 (`libsdl2-2.0-0`, `SDL2`, `sdl2`) |
| `SHA256SUMS` | the files' checksums |

**What it holds**

- The whole cartridge in C, every routine the game was seen to run (3,619 of 3,864, the rest
  never ran or do nothing), each checked against the original's recorded calls (59,155 of them,
  all matching).
- The music, effects and the Z80's drum and voice samples, through pulseman's YM2612 and PSG.
- Played through headless, the attract mode, a game from the title, every stage and every boss
  rush (52 runs) to their ends, with slowdown off and with it on, save states go on as the runs
  did.
- No slowdown by default. `--slowdown on` gives the cartridge's lag frames as the clock model has
  them, close to the original's but not exact yet (see the README).

**Not done yet**

- Exact slowdown, verified against BlastEm.
- Online play is in the menu but not tested with this game.
- Windows and macOS builds are not made for this release.
