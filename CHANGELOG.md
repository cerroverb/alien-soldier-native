# Changelog

## Unreleased

**New**

- Run-ahead (Esc, Options, Run-ahead, 0 to 8 frames), 2 by default, the game's own input delay
  (1 frame for A, B and Start, 2 for the directions and C, measured in play) taken away. The game
  runs as without it, its sound and its frames' pacing the same.
- Save states can be taken while graphics load in the background (a stage's start, a boss's
  arrival), not only between them.
- A Low-pass setting (Esc, Sound, `--lowpass on`), off by default, the muffled sound of a Model 1
  console, BlastEm's filter (a one-pole low-pass at 3,390 Hz, its coefficient the same).
