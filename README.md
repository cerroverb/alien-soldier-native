# alien-soldier-native

Alien Soldier (Mega Drive, 1995) ported to C. It needs a dump of the Japanese cartridge,
`Alien Soldier (J) [!].bin`, 2 MB. The ROM is not included.

## Install

The Mega Drive runtime is [pulseman](https://github.com/1nputs/pulseman), used here through the
fork [cerroverb/pulseman](https://github.com/cerroverb/pulseman), which adds a low-pass filter. It
is a git submodule in `ext/pulseman`. Clone with `--recursive`, or run `git submodule update
--init` after a plain clone. The build needs a C and C++ compiler, `make`, `pkg-config` and SDL3.
`make SDL=2` builds against SDL2 instead.

### Linux

```
sudo apt install build-essential pkg-config libsdl3-dev          # Debian, Ubuntu (releases that ship SDL3)
sudo dnf install gcc gcc-c++ make pkgconf-pkg-config SDL3-devel  # Fedora
sudo pacman -S --needed base-devel sdl3                          # Arch
git clone --recursive https://github.com/cerroverb/alien-soldier-native.git
cd alien-soldier-native
make aliensoldier
./build/aliensoldier --rom "/path/to/Alien Soldier (J) [!].bin"
```

Started without `--rom` for the first time, the game asks for the ROM and remembers it. A ROM file
dropped on the window also loads and is remembered.

### macOS

A universal app, cross-built from Linux with Zig's Clang. It also needs `llvm-lipo`, `7z` and
`zip`.

```
make macos          # build/mac/pkg/aliensoldier/aliensoldier.app and build/aliensoldier-macos-universal.zip
```

On the Mac itself.

```
brew install sdl2 pkg-config
make SDL=2 aliensoldier
```

### Windows

Cross-built from Linux with [Zig](https://ziglang.org), installed with `pip install ziglang`.

```
make windows        # build/win/aliensoldier.exe with SDL2.dll, and build/aliensoldier-windows-x64.zip
```

On Windows with [MSYS2](https://www.msys2.org), in its UCRT64 shell.

```
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-SDL2
make CC=gcc CXX=g++ SDL=2 aliensoldier
```

If a newer compiler stops on a warning, `make WERROR= aliensoldier` builds anyway.

Settings are kept in `settings.ini` and save states in `states/`, both in the folder the game is
run from.

## Slowdown (work in progress)

The cartridge slows down when its logic takes longer than a frame. That frame shows the previous
picture again and is called a lag frame. The port runs the same logic faster, so by default it
never slows down (`--slowdown off`). `--slowdown on` adds lag frames back by timing the game as the
console would. It is optional and not finished.

### Current state

Timing is checked against BlastEm. With the same input, the port and BlastEm lag on the same logic
passes through the logos, the title, the attract demo up to pass 3473 and most of each stage. In
the attract demo BlastEm lags at pass 3474 and the port does not. The later differences follow
from that one.

### Cause

At pass 3474 BlastEm's sound CPU (the Z80) picks up a drum request in time and keeps the FM chip
busy for about 10,700 master clocks. The port's Z80 picks it up one loop later, the main CPU waits
less, and that frame does not lag.

The Z80 is stopped for a moment each time the main CPU writes the FM chip. These stops were the
first suspect. Three changes to them were tried and none moved pass 3474.

- BlastEm's FM chip busy timing
- BlastEm's Z80 restart after a stop
- BlastEm's bus refresh delays inside a stop

Measured frame by frame, the port's Z80 is up to about 4,000 master clocks away from BlastEm's, and
the gap changes by about 1,000 from one frame to the next. A small error per stop would grow
slowly instead. The gap follows the main CPU's timing. The port's game logic differs from
BlastEm's by a median of 1,246 master clocks a pass, 4,739 at the 90th percentile. Most routines
are charged an average time per call, measured beforehand, instead of the time of the
instructions that call ran. Their time is right on average and wrong on any single pass.

### What exact slowdown needs

- Every routine timed by its instructions at each branch, as a few already are. 2,668 routines
  still use an average from `tools/hybrid/costs.txt`.
- Each one checked call by call against BlastEm, starting with the routines that cause the most
  error.
- Then BlastEm's placement of the bus refresh delays.

This is a large job and may still not match exactly, since the VDP's FIFO, DMA and interrupt
timing also have to be exact. It only affects `--slowdown on`. The measuring tools are in
`tools/slowdown/`.

Nuked-MD was tried as a second reference and dropped. It models an NMOS 68000 with the FC1004
chip, a pairing no console shipped with, and it agreed with neither BlastEm nor the port on the
passes in question.

## Credits

- **Treasure**, who made Alien Soldier, and **Sega**, who published it.
- **[BlastEm](https://www.retrodev.com/blastem/)** by Michael Pavone. The timing reference for
  slowdown. A development tool only, not shipped.
- **[Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX)** by Eke-Eke, after Charles
  MacDonald's Genesis Plus. The reference every routine was checked against. A development tool
  only, not shipped.
- **[Nuked-OPN2](https://github.com/nukeykt/Nuked-OPN2)** by nukeykt and
  **[ymfm](https://github.com/aaronsgiles/ymfm)** by Aaron Giles. The YM2612 cores.
- **[SDL](https://www.libsdl.org)**. The window, sound and controllers.
- **MMPX** by Morgan McGuire and Mara Gagiu, **xBR** by Hyllian, **Scale2x / Scale3x** by Andrea
  Mazzoleni after Eric Johnston's EPX. The upscalers.
- **[libretro](https://www.libretro.com)**. The API the reference emulators are run through.
- **[MAME](https://www.mamedev.org)**. A second reference.
- **oranguthang's [alien_soldier_src](https://github.com/oranguthang/alien_soldier_src)**.
  Consulted for addresses and data formats only.
- The hardware's documenters. Charles MacDonald (`genvdp.txt`), [Plutiedev](https://plutiedev.com),
  [Sega Retro](https://segaretro.org), [SMS Power](https://www.smspower.org) and the
  [SpritesMind](https://gendev.spritesmind.net) forum.
- **[gunstars](https://github.com/1nputs/gunstars)** and
  **[ninety-four](https://github.com/1nputs/ninety-four)**. The method, tools and runtime this
  port is built on.

## License

MIT (`LICENSE`), for the code written for this project. It grants no rights to Alien Soldier, its
name or its data, which belong to Sega and Treasure. pulseman is MIT. Its FM cores are Nuked-OPN2
(LGPL-2.1) and ymfm (BSD-3), and its MMPX and xBR upscalers follow their authors' MIT-licensed
code.
