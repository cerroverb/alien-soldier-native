# alien-soldier-native

Alien Soldier (Mega Drive, 1995) ported to C. You need your own dump of the Japanese cartridge,
`Alien Soldier (J) [!].bin` (2 MB). The ROM isn't included.

## Install

The game runs on [pulseman](https://github.com/1nputs/pulseman), a Mega Drive runtime. This repo
uses my fork, [cerroverb/pulseman](https://github.com/cerroverb/pulseman), which adds a low-pass
filter, as a git submodule in `ext/pulseman`, so clone with `--recursive` or run `git submodule
update --init` afterwards. To build you need a C and C++ compiler, `make`, `pkg-config` and SDL3.
If you want SDL2 instead, build with `make SDL=2`.

On Linux.

```
sudo apt install build-essential pkg-config libsdl3-dev          # Debian, Ubuntu (releases that ship SDL3)
sudo dnf install gcc gcc-c++ make pkgconf-pkg-config SDL3-devel  # Fedora
sudo pacman -S --needed base-devel sdl3                          # Arch
git clone --recursive https://github.com/cerroverb/alien-soldier-native.git
cd alien-soldier-native
make aliensoldier
./build/aliensoldier --rom "/path/to/Alien Soldier (J) [!].bin"
```

If you start it without `--rom` the first time, it asks for the ROM and remembers where it is. You
can also drop the ROM file on the window.

The macOS build is a universal app cross-built from Linux with Zig's Clang, and also needs
`llvm-lipo`, `7z` and `zip`.

```
make macos          # build/mac/pkg/aliensoldier/aliensoldier.app and build/aliensoldier-macos-universal.zip
```

To build on the Mac itself.

```
brew install sdl2 pkg-config
make SDL=2 aliensoldier
```

The Windows build is also cross-built from Linux with [Zig](https://ziglang.org) (`pip install
ziglang`).

```
make windows        # build/win/aliensoldier.exe with SDL2.dll, and build/aliensoldier-windows-x64.zip
```

To build on Windows, use the UCRT64 shell of [MSYS2](https://www.msys2.org).

```
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-SDL2
make CC=gcc CXX=g++ SDL=2 aliensoldier
```

If a newer compiler stops on a warning, `make WERROR= aliensoldier` builds anyway. Settings go in
`settings.ini` and save states in `states/`, in whatever folder you run the game from.

## Slowdown (work in progress)

On the real cartridge the game slows down when its logic takes longer than a frame, and that frame
just shows the previous picture again. The port runs the same logic without that limit, so by
default it never slows down. `--slowdown on` puts the slowdown back by timing the game the way the
console would. It's optional and not finished.

I check the timing against BlastEm. Given the same input, the port and BlastEm slow down on the
same frames through the logos, the title, the attract demo up to pass 3473 and most of each stage.
At pass 3474 of the attract demo BlastEm slows down and the port doesn't, and the later
differences all follow from that.

What happens there is that BlastEm's sound CPU (the Z80) picks up a drum request just in time and
keeps the FM chip busy for about 10,700 master clocks, while the port's Z80 picks it up one loop
later, so the main CPU waits less and the frame finishes in time. The Z80 gets paused briefly every
time the main CPU writes to the FM chip, so I first suspected those pauses. I tried matching
BlastEm's FM chip busy timing, its Z80 restart after a pause and its bus refresh delays during a
pause, and none of them changed pass 3474.

The real problem is bigger. Measured frame by frame, the port's Z80 is up to about 4,000 master
clocks away from BlastEm's, and the gap jumps around by about 1,000 between frames, which isn't
what a small error per pause would look like. It follows the main CPU's timing, and the port's game
logic is off from BlastEm's by a median of 1,246 master clocks a pass (4,739 at the 90th
percentile). That's because most routines are charged an average time per call, measured in
advance, instead of the time of the instructions that call actually ran. It's right on average and
wrong on any single pass.

Getting it exact would mean timing every routine by its instructions at each branch, the way a few
already are (2,668 routines still use an average from `tools/hybrid/costs.txt`), checking each one
call by call against BlastEm starting with the ones that cause the most error, and then placing
the bus refresh delays the way BlastEm does. That's a big job and it might still not match, since
the VDP's FIFO, DMA and interrupt timing would all have to be exact too. It only affects
`--slowdown on`. The tools I used to measure all this are in `tools/slowdown/`.

I also tried Nuked-MD as a second reference and dropped it. It models an NMOS 68000 with the FC1004
chip, a combination no console shipped with, and it didn't agree with either BlastEm or the port on
the frames in question.

## Credits

- **Treasure**, who made Alien Soldier, and **Sega**, who published it.
- **[BlastEm](https://www.retrodev.com/blastem/)** by Michael Pavone, the timing reference for
  slowdown. Used for development only, not shipped.
- **[Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX)** by Eke-Eke, after Charles
  MacDonald's Genesis Plus, which every routine was checked against. Used for development only, not
  shipped.
- **[Nuked-OPN2](https://github.com/nukeykt/Nuked-OPN2)** by nukeykt and
  **[ymfm](https://github.com/aaronsgiles/ymfm)** by Aaron Giles for the YM2612.
- **[SDL](https://www.libsdl.org)** for the window, sound and controllers.
- **MMPX** by Morgan McGuire and Mara Gagiu, **xBR** by Hyllian, and **Scale2x / Scale3x** by Andrea
  Mazzoleni after Eric Johnston's EPX, for the upscalers.
- **[libretro](https://www.libretro.com)**, which the reference emulators were run through.
- **[MAME](https://www.mamedev.org)**, used as another reference.
- **oranguthang's [alien_soldier_src](https://github.com/oranguthang/alien_soldier_src)**, looked
  at for addresses and data formats only.
- Charles MacDonald (`genvdp.txt`), [Plutiedev](https://plutiedev.com),
  [Sega Retro](https://segaretro.org), [SMS Power](https://www.smspower.org) and the
  [SpritesMind](https://gendev.spritesmind.net) forum for documenting the hardware.
- **[gunstars](https://github.com/1nputs/gunstars)** and
  **[ninety-four](https://github.com/1nputs/ninety-four)**, which this port's method, tools and
  runtime come from.

## License

The code written for this project is MIT (`LICENSE`). That doesn't give any rights to Alien Soldier
itself, its name or its data, which belong to Sega and Treasure. pulseman is MIT too. Its FM cores
are Nuked-OPN2 (LGPL-2.1) and ymfm (BSD-3), and its MMPX and xBR upscalers follow their authors'
MIT-licensed code.
