# alien-soldier-native

Alien Soldier (Mega Drive, 1995) ported to C. You need your own dump of the Japanese cartridge,
`Alien Soldier (J) [!].bin` (2 MB). The ROM isn't included.

The whole game plays. Exact slowdown is still in progress (see Slowdown below). Maintainers are
wanted.

**Install**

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

**Slowdown (work in progress)**

The cartridge slows down when its logic takes longer than a frame. The port doesn't by default.
`--slowdown on` adds it back by timing the game the way the console would, checked against
BlastEm. It matches BlastEm through the logos, the title, most of each stage and the attract demo
up to pass 3474, where BlastEm slows down and the port doesn't.

Most routines are charged an average time per call instead of the time of the instructions that
call ran, so the timing is right on average but off by about 1,200 master clocks on a typical
frame. Matching exactly would mean timing all 2,668 averaged routines instruction by instruction.
The tools are in `tools/slowdown/`.

`--slowdown exact` runs the cartridge's own code instead, turned into C from your ROM as the game
builds (`tools/recomp/gen.py`, into `build/`, never committed) and timed instruction by
instruction. Its work RAM matches BlastEm's frame for frame through the logos and the title. Its
lag frames match BlastEm's within 1 on 7 of the 8 boss rush stages checked and 8 off on the
other, and the attract demo has BlastEm's 15, with 3 of them at other passes. It has no save
states, rewind, run-ahead or netplay yet. A build without the ROM in the folder, or
`make RECOMP=0`, leaves it out.

**Credits**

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

**License**

The code written for this project is GPL v3 (`LICENSE`). It started from the gunstars authors' code,
which is MIT, and their notice is kept in `LICENSE-MIT`. Neither license gives any rights to Alien
Soldier itself, its name or its data, which belong to Sega and Treasure. pulseman is MIT. Its FM
cores are Nuked-OPN2 (LGPL-2.1) and ymfm (BSD-3), and its MMPX and xBR upscalers follow their
authors' MIT-licensed code.
