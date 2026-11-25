# Changelog

## Unreleased

**Changed**

- Linux builds run on SDL3 (pulseman's SDL3 platform), the release needs `libSDL3.so.0` (a
  distribution that ships SDL3). Input to frame, the frames' pacing and the sound
  measured the same as on SDL2. `make SDL=2` builds on SDL2, Windows and macOS stay on SDL2.
