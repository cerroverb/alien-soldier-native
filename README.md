# alien-soldier-native

Alien Soldier (Mega Drive, 1995) rebuilt in C. You need your own dump of the Japanese cartridge
`Alien Soldier (J) [!].bin`, 2 MB.

## Install

The Mega Drive runtime, [pulseman](https://github.com/1nputs/pulseman) (this project's fork of it,
[cerroverb/pulseman](https://github.com/cerroverb/pulseman), with the low-pass), is a git submodule in
`ext/pulseman`. Clone with `--recursive`, or run `git submodule update --init` after a plain clone.
You also need a C and C++ compiler, `make`, `pkg-config` and SDL2.

**Linux**

```
sudo apt install build-essential pkg-config libsdl2-dev          # Debian, Ubuntu
sudo dnf install gcc gcc-c++ make pkgconf-pkg-config SDL2-devel  # Fedora
sudo pacman -S --needed base-devel sdl2                          # Arch
git clone --recursive https://github.com/cerroverb/alien-soldier-native.git
cd alien-soldier-native
make aliensoldier
./build/aliensoldier --rom "/path/to/Alien Soldier (J) [!].bin"
```

On the first start without `--rom`, the game asks for the ROM and remembers it.

**macOS** (a universal app, cross-built from Linux with Zig's Clang, also needs `llvm-lipo`,
`7z` and `zip`)

```
make macos          # build/mac/pkg/aliensoldier/aliensoldier.app and build/aliensoldier-macos-universal.zip
```

Or on the Mac itself

```
brew install sdl2 pkg-config
make aliensoldier
```

**Windows** (cross-built from Linux with [Zig](https://ziglang.org), `pip install ziglang`)

```
make windows        # build/win/aliensoldier.exe with SDL2.dll, and build/aliensoldier-windows-x64.zip
```

Or on Windows with [MSYS2](https://www.msys2.org), in its UCRT64 shell

```
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-SDL2
make CC=gcc CXX=g++ aliensoldier
```

If a newer compiler stops on a warning, `make WERROR= aliensoldier` builds anyway.

Settings are kept in `settings.ini` and save states in `states/`, both in the folder you run the
game from.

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
