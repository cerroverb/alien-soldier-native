# Changelog

## 0.4.0 (23 December 2026)

Bring your own ROM of Alien Soldier (J), the 2 MB retail cartridge.

- `--slowdown exact` runs the cartridge's own code, turned into C from the ROM and timed
  instruction by instruction. Its timing follows BlastEm's more closely than `--slowdown on`.
- Exact has no save states, rewind, run-ahead or netplay yet.
- `make RECOMP=0` builds without the code made from the ROM.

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
