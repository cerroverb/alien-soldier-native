# Changelog

## Unreleased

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
