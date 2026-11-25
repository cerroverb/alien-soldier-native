# alien-soldier-native

Alien Soldier (Mega Drive, 1995) rebuilt in C. You need your own dump of the Japanese cartridge
`Alien Soldier (J) [!].bin`, 2 MB.

## Install

The Mega Drive runtime, [pulseman](https://github.com/1nputs/pulseman) (this project's fork of it,
[cerroverb/pulseman](https://github.com/cerroverb/pulseman), with the low-pass), is a git submodule in
`ext/pulseman`. Clone with `--recursive`, or run `git submodule update --init` after a plain clone.
You also need a C and C++ compiler, `make`, `pkg-config` and SDL3 (SDL2 with `make SDL=2`).

**Linux**

```
sudo apt install build-essential pkg-config libsdl3-dev          # Debian, Ubuntu (where they ship SDL3)
sudo dnf install gcc gcc-c++ make pkgconf-pkg-config SDL3-devel  # Fedora
sudo pacman -S --needed base-devel sdl3                          # Arch
git clone --recursive https://github.com/cerroverb/alien-soldier-native.git
cd alien-soldier-native
make aliensoldier
./build/aliensoldier --rom "/path/to/Alien Soldier (J) [!].bin"
```

On the first start without `--rom`, the game asks for the ROM and remembers it. A ROM file dropped
on the window loads too (and is remembered), at any time.

**macOS** (a universal app, cross-built from Linux with Zig's Clang, also needs `llvm-lipo`,
`7z` and `zip`)

```
make macos          # build/mac/pkg/aliensoldier/aliensoldier.app and build/aliensoldier-macos-universal.zip
```

Or on the Mac itself

```
brew install sdl2 pkg-config
make SDL=2 aliensoldier
```

**Windows** (cross-built from Linux with [Zig](https://ziglang.org), `pip install ziglang`)

```
make windows        # build/win/aliensoldier.exe with SDL2.dll, and build/aliensoldier-windows-x64.zip
```

Or on Windows with [MSYS2](https://www.msys2.org), in its UCRT64 shell

```
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-SDL2
make CC=gcc CXX=g++ SDL=2 aliensoldier
```

If a newer compiler stops on a warning, `make WERROR= aliensoldier` builds anyway.

Settings are kept in `settings.ini` and save states in `states/`, both in the folder you run the
game from.

## Work in progress, slowdown

The cartridge slows down when its logic takes longer than a frame, that frame shows the last
picture again (a lag frame). This port runs the same logic, so by default it never slows down
(`--slowdown off`). `--slowdown on` adds the lag frames back by timing the game the way the console
would. It is optional and not finished.

How close it is. Timing is checked against BlastEm, the reference here. With the same input, the
port and BlastEm lag on the same logic passes through the logos, the title, most of the attract
demo and most of each stage. They part after that, in the stage 2 demo the first disagreement is
at pass 3474 (BlastEm lags there and the port does not), and later ones follow from it.

Why it stops there. The sound CPU (the Z80) plays drum samples while the main CPU writes to the
FM chip, and each write holds the Z80 for a moment. The port's Z80 loses a little less time per
hold than BlastEm's (about 150 master clocks, with 10 to 30 holds a frame), so after a few
thousand frames it is at a different point in its loop. At pass 3474 BlastEm's Z80 picks up a drum
request just in time and keeps the FM chip busy for about 10,700 master clocks, the port's picks
it up a loop later, the main CPU waits less, and that frame does not lag. Matching BlastEm's
YM2612 busy timing and its Z80 restart after a hold was tried and did not move the first
disagreement, so exact slowdown is left as best effort.

Why the holds are not the real cause. BlastEm's bus refresh inside the holds (its delays paid at
the next I/O access) was tried as well and did not move it either. Measured frame by frame, the
port's Z80 is up to about 4,000 master clocks away from BlastEm's and the gap changes by about
1,000 from one frame to the next, so it is not a small error piling up. It follows the main CPU's
own timing, the port's game logic differs from BlastEm's by a median of 1,246 master clocks a
pass (4,739 at the 90th percentile). Most routines are charged a measured average per call, not
the time of the instructions that call actually ran, so their time is right on average and off on
any single pass.

What exact slowdown needs. Every routine timed by its instructions, branch by branch, as a few
already are (2,668 routines still have an average in `tools/hybrid/costs.txt`), each checked call by call against BlastEm, the
routines that cost the most error first, and then BlastEm's placement of the bus refresh. It is a
large job and may still not match exactly, since the VDP's FIFO, DMA and interrupt timing must be
exact too. It only affects `--slowdown on`. The measuring tools are in `tools/slowdown/`.

Nuked-MD was also tried as a second reference. It models an NMOS 68000 with the FC1004 chip, a
pairing no console shipped with, and it agreed with neither BlastEm nor the port on the disputed
passes, so it is not used.

## Credits

- **Treasure**, who made Alien Soldier, and **Sega**, who published it.
- **[Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX)** by Eke-Eke, after Charles
  MacDonald's Genesis Plus, the reference every routine was checked against. A development tool
  only, not shipped.
- **[Nuked-OPN2](https://github.com/nukeykt/Nuked-OPN2)** by nukeykt and
  **[ymfm](https://github.com/aaronsgiles/ymfm)** by Aaron Giles, the YM2612 cores.
- **[SDL](https://www.libsdl.org)**, the window, sound and controllers.
- **MMPX** by Morgan McGuire and Mara Gagiu, **xBR** by Hyllian, **Scale2x / Scale3x** by Andrea
  Mazzoleni after Eric Johnston's EPX, the upscalers.
- **[libretro](https://www.libretro.com)**, the API the reference emulator is hosted through.
- **[MAME](https://www.mamedev.org)**, a second reference.
- **oranguthang's [alien_soldier_src](https://github.com/oranguthang/alien_soldier_src)**
  consulted for addresses and data formats only.
- The hardware's documenters, Charles MacDonald (`genvdp.txt`), [Plutiedev](https://plutiedev.com),
  [Sega Retro](https://segaretro.org), [SMS Power](https://www.smspower.org) and the
  [SpritesMind](https://gendev.spritesmind.net) forum.
- **[gunstars](https://github.com/1nputs/gunstars)** and
  **[ninety-four](https://github.com/1nputs/ninety-four)**, the method, tools and runtime this
  port is built on.

## License

MIT (`LICENSE`), for the code written for this project. It grants nothing over Alien Soldier
itself, its name or its data, which belong to Sega and Treasure. pulseman is MIT, its FM cores are
Nuked-OPN2 (LGPL-2.1) and ymfm (BSD-3), and its MMPX and xBR upscalers follow their authors'
MIT-licensed code.
