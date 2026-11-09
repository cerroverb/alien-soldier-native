# gunstars 💥

*Gunstar Heroes, rebuilt in C.*

**Treasure's 1993 run-and-gun masterpiece, running natively on your machine, with no emulator in
sight.** Every one of the cartridge's roughly 4,400 routines, the 68000's and the Z80's, has been
rewritten in C and checked against the original call by call, wherever play reaches them, until
the two can't be told apart. The same four weapons and all ten of their combinations, the same Seven Force, the same
dice palace, the same drum samples crackling through the YM2612. Two players on one couch, at a
smooth 60 frames a second, without the cartridge's slowdown.

And things the cartridge never had, **save anywhere in a stage and load it back (eight slots in
the menu), and hold F4 to rewind** the hit you just took. Hold F6 to fast-forward, slow a boss
fight down, step through it a frame at a time. Closed the window mid-stage? **The Autosave kept
the moment**, the first line of the Load state page. Pulled off something beautiful? **F10 saves
the last 20 seconds** as a GIF to share. And **Red and Blue, online, together**, a friend at their
own machine, from the menu's Online play, with rollback netplay that answers your keys at once and
quietly puts right whatever it had to guess of theirs, save states work there too.

Bring your own cartridge dump. **Download** the release for Linux, Windows or macOS
([CHANGELOG.md](CHANGELOG.md) says what's in it), unpack it and run `gunstar` (`gunstar.exe`,
`gunstars.app`), or build it and you're shooting in a minute (what to install first is under
[Build](#build))

```
git clone --recursive https://github.com/1nputs/gunstars.git && cd gunstars
make gunstar
./build/gunstar       # the first time, it asks for your ROM, Gunstar Heroes (U), the 1 MB cartridge
```

The first time, pick your ROM in the game's file browser (or give it with `--rom FILE`), it is
remembered after that.

| | Player 1 | Player 2 |
|---|---|---|
| D-pad | arrows | I J K L |
| A / B / C | Z / X / C | Q / W / E |
| Start | Enter | Tab |

As the cartridge sets them, A changes weapon, B shoots and C jumps (the game's own Options screen
moves them). Game controllers work too (the first two are players 1 and 2).

| Key | |
|---|---|
| F1 | mute |
| F2 / F3 | volume down / up |
| F4 (held) | rewind |
| F5 | pause |
| F6 (held) | fast-forward |
| F7 | slow motion on / off |
| F8 | a frame at a time, while paused |
| F10 | save the replay, the last 20 seconds, as a GIF (in `videos/`) |
| F11 | start / stop recording a GIF |
| F12 | screenshot (a PNG in `screenshots/`) |
| Esc | the menu, save and load states there |
| Alt+Enter | full screen |

**The menu** (Esc, or a controller's Back button, arrows and Enter, or the d-pad, A and B) has the
ROM, a reset, states, the video (a pixel-art upscaler, Scale2x, Scale3x, MMPX or xBR, sharp,
integer or fit scaling, square pixels or 4:3, the colours' levels, dithering blended as a
television blended it, a picture tube's scanlines and mask, full screen), captures, the sound
(volume, and the FM core and chip, hear the difference as you play), the players'
controllers, buttons and turbo, and every key, pick one and press the new key.

**Save slots and the Autosave:** the menu's Save state and Load state pages have eight slots, each
with a picture of the moment, in `states/` beside the game. A state is taken between frames once
the game's work for the frame is done, while a stage's graphics are being unpacked (a second or so
at a stage's start) a save waits for that. Closing the game saves the moment as the Autosave
(`states/autosave.state`), the next start is a fresh one, and the Load state page's first line
takes you back.

All of it is kept in `settings.ini`, in the folder you run the game from, beside its saves (you
can also edit it while the game is closed, the Mac app opened from the Finder keeps them in
`~/Library/Application Support/gunstars`). On a Mac, hold Fn for the function keys.

## Online co-op

Two players, each at their own machine, play the whole game together from power on, with
rollback, your own player answers your keys at once, and the other's buttons are guessed until
they arrive, when a guess was wrong the game puts the last few frames right before showing the
next, so you hardly ever see it. Each of you plays with your own pad 1 controls (keys or
controller). By IP address, no server.

In the menu (Esc), **Online play**

- **Name**, what the other player sees when you join ("Sam has joined", on the bottom of the
  picture) and when you leave.
- **Role**, *host* (you are player 1, the other joins you), *join* (you are player 2), or *both
  connect* (each of you types the other's address and connects, most home routers need no setup
  then, and the two games decide who is player 1).
- **Host address** (to join), or **Their address** (both connect), the other's public address (or
  a LAN or VPN one). Type it in (Ctrl+V pastes).
- **Port** (**Host port** to join), 7000 unless you both change it. To host, your router must let
  this UDP port in to you (a forwarded port), unless you share a network or a VPN such as
  Tailscale or ZeroTier. The page's **LAN address** is yours (for a friend on the same network,
  or the address to forward the port to).
- **Input delay**, how many frames late a button press reaches the game (the host's choice, 2
  by default), more is fewer corrections, less is snappier.
- **Host game** (or **Connect**), the game starts again, waits for the other player (Esc gives
  up), and you play.

What you chose is kept for next time. The window's title shows the round trip, the delay and the
last correction. While you play together

- **Save state** works for both of you, it keeps the newest moment both games have played alike
  (and closing the game keeps one as the Autosave).
- The host's **Load state** loads a state for both, it goes to the other game, then both load it at
  the same frame and play on together from there. (Only the host loads.)
- The host's **Reset** starts the game again from power on for both, at the same frame.
- Pause, slow motion, fast-forward and rewind are off (the game's own pause, Start, pauses both),
  and the menu does not stop the game, **Leave session** is on the Online play page.

If either leaves or the connection drops, the other's game goes on alone. Both of you need the
same build (the game says so if not). On a Mac, allow gunstars to find devices on your local
network when macOS asks the first time you join, without it a Mac can host but not join.

From a terminal it is the same, `./gunstar --host [PORT]`, `./gunstar --join ADDRESS[:PORT]`, or
`./gunstar --peer ADDRESS` on both sides, with `--delay N` and `--name NAME`.

## Build

The hardware side is [pulseman](https://github.com/1nputs/pulseman), our Mega Drive runtime,
included as a git submodule in `ext/pulseman`, clone with `--recursive`, or after a plain clone
run `git submodule update --init`. `make gunstar` builds it too. Besides that you need a C and
C++ compiler, `make`, `pkg-config` and SDL2.

**Linux** (built and tested here, Debian 13, GCC 14)

```
sudo apt install build-essential pkg-config libsdl2-dev          # Debian, Ubuntu
sudo dnf install gcc gcc-c++ make pkgconf-pkg-config SDL2-devel  # Fedora
sudo pacman -S --needed base-devel sdl2                          # Arch
make gunstar
./build/gunstar --rom "/path/to/Gunstar Heroes (U) [!].gen"
```

**macOS**, an app for Apple Silicon and Intel in one, cross-built here from Linux with Zig's Clang
and SDL2's own macOS framework, which the script fetches (it also needs LLVM's `llvm-lipo`, `7z` and
`zip`)

```
make macos          # build/mac/pkg/gunstars/gunstars.app, and build/gunstars-macos-universal.zip
```

Opened from the Finder it keeps its files in `~/Library/Application Support/gunstars`. Not yet run
on a Mac, tell us how it goes. Or build on the Mac itself (not tried yet)

```
brew install sdl2 pkg-config
make gunstar
./build/gunstar --rom "/path/to/Gunstar Heroes (U) [!].gen"
```

**Windows**, cross-built here from Linux, warning-free, with [Zig](https://ziglang.org)'s Clang
(`pip install ziglang` will do) and SDL2's own MinGW package, which the script fetches

```
make windows        # build/win/gunstar.exe with SDL2.dll, and build/gunstars-windows-x64.zip
```

Unzip it anywhere on Windows 10 or later and run `gunstar.exe` (it needs only `SDL2.dll` beside
it). Not yet run on Windows itself, tell us how it goes. Or build on Windows with
[MSYS2](https://www.msys2.org), in its *UCRT64* shell (not tried yet)

```
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-SDL2
make CC=gcc CXX=g++ gunstar
./build/gunstar.exe --rom "C:/path/to/Gunstar Heroes (U) [!].gen"
```

If a compiler newer than these warns about something, `make WERROR= gunstar` builds anyway;
please tell us what it said.

**Headless** (no window, for tests and tools), `./build/gunstar --headless --frames N`
with `--input FILE` (both pads from a script, `FRAME:BUTTONS|BUTTONS` lines, as
`tools/oracle/script.py` writes them), `--shot FILE.ppm`, `--shots DIR --every N`, `--sound
FILE.sndtrace` (everything the sound chips were told, and what they played), `--save-state
FRAME:FILE`, `--load-state FILE`, `--requests FILE --state FILE` (save, load and rewind as
the menu and F4 make them), `--golden FILE` (a line of hashes a frame, `make golden`), `--fm-core
nuked|ymfm`, RAM words held or written (`--hold ADDR=VAL`, `--hold-if WADDR=WVAL:ADDR=VAL`,
`--poke FRAME:ADDR=VAL`), and netplay (`--host`, `--join`, `--peer`, `--port`, `--delay`, and
`--net-sim MS,MS,%,%` for a simulated network, each player's buttons their column of the script).
In a script, pad 1's `RESET` is the host's reset (alone, the console powers on again there as a
session does), `--load-at FRAME:FILE` loads a state at that frame as a session's host does, and
in a session `--net-load FRAME:FILE` (the host's, a state for everyone) and `--net-save FRAME:FILE`
(a state every machine played, as the window's Save state).

## Where this stands (9 November 2026)


This repository is being turned into **aliensoldier**, Alien Soldier (Mega Drive, Japanese
cartridge, 2 MB, SHA-1 `8f6eb584ed9487b8504fbc21d86783f58e6c9cd6`) rebuilt in C on pulseman,
by the method gunstars used. The text above this section is still gunstars'. Ignore the USA
Virtual Console dump (SHA-1 `a7c6e7d6b3df26a3ca381a170ad06efab0043c97`, relocated code) and the
European release (slower).

- **References.** The oracle, Genesis Plus GX 49c5847, patched, `tools/fetch_refs.sh` then `make
  oracle` (the script no longer fetches vasm or the Gunstar TAS). Its region is set to NTSC-J
  (`tools/oracle/retro.py`), on an overseas console the cartridge stops at its region screen.
  github.com/oranguthang/alien_soldier_src (no licence) is read outside the repository for
  addresses, routine boundaries and formats only, nothing of its labels, comments or code is
  copied here.
- **Done (step 1, the harness).** The tools, tests and native sources name aliensoldier and the
  ROM `Alien Soldier (J) [!].bin`, the ROM is 2 MB in the oracle shim, the disassembler, the
  evidence and `src/mem.h` (CRC32 `90FA1539`). Gunstar's game code is gone from `src/` (it is in
  git history), `src/` is the skeleton (`mem.c`, `hal.h`, `dispatch.c`, `game.h`,
  `symbols_gen.h`). `tools/disasm/names.txt` starts empty but for three RAM words.
  `tools/hybrid/evidence_all.sh` records the attract mode, a game from the title, and every
  stage 0-24 twice (StageTableIndex `$FFA204` written while the setup screens run, the health
  `$FFA216` held at `$200`), `tools/hybrid/capture_all.sh` records groups of routines (the
  vertical blank's tree, the reset's, the 68k sound driver's range, names.txt's headings) over
  those scenarios. The menu, Start ten times, a second apart, from frame 900 (the title, the
  weapon setup's slots and pages, the control test) reaches stage 1 at about frame 1700.
- **Found so far.** The vectors, reset `$200`, the vertical blank `$A7A`, the H-interrupt in work
  RAM at `$FFEE00`, as Gunstar's engine. The whole game runs under the vertical-blank interrupt,
  the main loop at `$462` runs the background jobs. The evidence (52 runs) executed 51,747
  instructions, the disassembly has 3,528 routines (3,056 ran). Code tables the disassembler follows
  (`CODE_TABLES` in `tools/disasm/build.py`), the object types' routines at `$5DC` (295, the
  object loop at `$19992`), the modes at `$C7C` (37), the H-interrupt effects at `$1360` (23),
  the command lists' at `$2650` and the jobs' at `$288C`. The engine is Treasure's, the same
  family as Gunstar's, where Alien Soldier's code matches, gunstars' C is the template.
- **Ported (step 3, done).** `make test`, 59,155 / 59,155 records pass (443 captures), 3,619 of
  the disassembly's 3,864 routines have C, every one the recorded runs executed (the 33 left of
  those are single `rts` entries or a broken table's mid-instruction targets). `native/missing.c`
  is empty.
  - The engine below `$354A`, Start and the main loop, the vertical blank, the pads, the VDP's
    registers and DMAs, the H-interrupt effects, the jobs and command lists with their decoders,
    the clears and screen resets, the sprite builder, the palette loader, Random, the sound queue.
    Not ported there, the mode 0 routine `$4BA` (the region screen). Effects no record reaches
    yet, HintBands0/3/7, HintLines1, HintLine3, HintLine3b, HintLines1c, HintScroll, HintRows1,
    HintHalf.
  - The 68k sound driver (`src/sound.c`, `src/sound.h`), its 90 routines. Inferred where no record
    reaches, FM 4 taken by the special effect while effects stop (a stale a3 on the 68k), a song
    with no DAC track, command `$E9`'s branch, the extended commands `$FF 0-4`.
  - `$354A`-`$C83D` (`src/ui_*.c`, `src/ui.h`), 133 of 185 routines (angles, the score, palette
    fades, flashes and cycles, text by DMA, the opening, the title, options, password, the
    messages over a stage, the results). Left, the message dispatcher `$A970` (its states, now
    found through `WORD_TABLES`), the mode pair `$9DD0`/`$9E88`/`$9EF6`, the barely run group
    `$86F0`-`$911A` and `$9274`-`$9320`.
  - The Z80 program (`$83E70`-`$84A6F`, `src/z80.c`), every instruction, timed as the oracle
    runs it, the bank window waiting on a DMA from the 68k's bus. `make z80test`, 11 traces
    (`tools/oracle/sndtrace.py ... --dma`, recorded into `out/snd`), every write of the player's
    to the YM2612 at the oracle's master clock (about 21 million). Never run, the single sample's
    wait on an empty ring (`$0156`-`$015C`), a request during mixing (`$0356`, `$0383`, `$05BE`).
    The traces' version 4 (DMA events, tag 8) is not read by pulseman's reader yet.
  - `$C83E`-`$13ADD` (`src/stages_*.c`, `src/stages.h`), 220 of 362 routines (the camera, the
    planes and scroll tables, fills and chunks, stage loading, the HUD, stage flows A and B).
    Left, flows B's rest, C (`$E42C`), D (`$F0F0`), stage 3's tile resampling, a few of A's.
  - `$13ADE`-`$1C3F9` (`src/player_*.c`, `src/player.h`), every routine (the object loops,
    collisions, terrain and slopes, the player's frame, input scripts, movement, its states and
    looks, the shots fired, the weapons' state and their own states, shots, the scripted player
    of stage 19, shared object helpers). Never ran, ported from the disassembly alone, the states
    `$56`, `$44`, `$50`, `$5C`, `$5E` (PlayerDashHold, PlayerDashFalling, PlayerFlyInLeft,
    PlayerStandInStart, PlayerStandIn) and PlayerDashHeld.
  - `$1C3FA`-`$2B6D3` (`src/frontend_*.c`, `src/frontend.h`), 158 routines (the stage modes, a new
    game and the stage times, the logos, game over, scores, continue, the ready screen, the weapon
    setup, the demos, the scroll layouts, the combat helpers, shots), and the messages'
    dispatcher `$A970`. Left, the cutscene modes `$68`/`$6C` (`$1E76C`-`$1ED7C`) and `$34`/`$38`,
    the stage-times screen's states (`$1FBEC`-`$205AE`), the cutscenes and raster effects
    (`$26700`-`$274CA`), and about 80 routines that never ran.
  - `$2B6D4`-`$3D0AD` (`src/enemies_*.c`, `src/enemies.h`), 670 routines (mines, pickups,
    explosions, soldiers, troopers, flies, birds, stage 10/12 enemies, skaters, gunships,
    Xi-Tiger's entrance, the shared metasprite code `$343CE`-`$348DC`, the stars and the yacht,
    the raiders, the cluster bombs and rocks, the spitters and tentacles, stage 13's two bosses,
    the asteroids and Missiray's shots, the worms, Sniper Honeyviper, stage 3's long-necked boss).
    Then the walking boss of stage 0 and the demo (`$374C6`), the stage 2-7 bosses (`$33F30`,
    `$38518`-`$3D0AD`, the stomper, the flail, the orb ring, Madam Barbar, Joker, Flying Neo),
    and two types that never ran (`$2FC26`, `$2FCF6`), every routine of `$2B6D4`-`$3D0AD`.
  - The bosses, `$3D0AE`-`$4912D` (`src/bosses_*.c`), 454 routines (the Caterpillar, Gusthead,
    Xi-Tiger, Deep Strider, Viblack, the Snake, Sharpsteel, Epsilon 1, Back Stringer's shells).
    Then Back Stringer, Sunset Sting, the five- and four-limbed bosses (`$40CEE`-`$42770`, never
    reached by the scripted runs, ported from the listing). `$45A90`'s pieces read a d3 left by
    StringerPieces or the flash (kept in a file-local, as Force1Blade's `seven_d3`).
  - The bosses, `$4912E`-`$5A43B` (`src/bosses2_*.c`), 507 routines (Jampan, Destroyer-Mk2,
    Bugmax, Shield Viper, Wolf Garopa, Z-Leo). Then Missiray and Seven Force (`$537B8`-`$5A43B`)
    every routine of the range. Dead variants kept as bytes (`$50FA6`, `$515AE`, `$51842`,
    `$53500`) are not ported.
  - Boss states the scripted player never reaches (deaths, the last phases) are ported from the
    disassembly alone, each file's comments say which.
  - d2 carried from one object's routine to the next, BirdFall (`$2DEFE`) starts its ring of sparks
    at the angle in d2, which it and the object loop never set (the previous object's routine
    leaves it). The C keeps it in the global `reg_d2` (game.h), the tests set it from each record
    and each replayed call, every ported routine that writes d2 leaves `reg_d2` as the 68k leaves
    d2, on every path (`REG_D2_CHECK=1 ./build/captest out/captures/*.cap` lists the ones that do
    not, none). A routine ported from now on keeps the rule.
- **Registers a routine leaves for the next.** Where the 68k passes on a register a routine left
  (StageMode hands HudSprites the d0 PaletteCycle left), the C returns it ("-> d0.w") and the
  records check it. a3, MetaBuild (`$343F2`) takes two bits of the caller's a3 into a part's
  attribute when the arts table's first entry is 0 (every boss root), at a boss's first frame that
  a3 is the sprite pointer BuildSprites left, so BuildSprites sets the global `reg_a3`
  (enemies.h) and the tests set it from each record. MetaUpdateD3, PartFrameD3 and AnglesTween
  take the stale d3 as a parameter.
- **A word used as an address.** `movea.w` sign-extends, a part whose parent word is still 0
  reads the ROM's vectors at `$40` and `$44` (MetaPlace), `parent_long` in enemies_meta.c does
  the same.
- **Other emulators as checks.** `tools/mame/run.py` plays the ROM in MAME 0.264 (apt's,
  `/usr/games/mame`, the Japanese Mega Drive `megadrij`) headless with the same input scripts,
  pokes and holds, and writes a line a frame with a hash of work RAM, `tools/oracle/run.py --trace`
  writes the same from the oracle, or from BlastEm's libretro core (`--core libblastem.so`, whose
  picture the host does not decode). MAME and BlastEm reach Start two frames before Genesis Plus
  GX, over 3,000 frames of the game script the three count the same game frames and vertical
  blanks (`$FFA000`, `$FFA280`) within that offset. The native game is checked against these counts.
- **Step 5, the lag frames (built, being refined).** `native/cycles.c`, every ported routine
  charges the 68k cycles the cartridge's takes (`tools/hybrid/costs.txt`, the median of its own
  time over the oracle's timed records, by GCC's `-finstrument-functions`), the DMAs where the VDP
  takes their command (33.4 master clocks a word to VRAM), the loops of CollideLists, RunObjects,
  BuildSprites, DrawMapping and the reset a fitted cost a count (`costs_fixed.txt` holds their
  fixed parts), `cpu_charge` (hal_native.c) serves the vertical blank the moment the clock reaches
  the frame's end, inside the logic, the next VBlank finds `v_frameReady` 0, a lag frame. The
  reset, the VRAM clears, DrawScreen and the RLE and tile decoders charge the 68000's instruction
  times with the bus refresh (2 cycles every 128, as the oracle's core), a DMA to VRAM costs 33.53
  master clocks a word in the blank, 67.5 while the display runs, the YM2612's busy flag holds the
  sound driver's polls. On rush0 the work RAM at every vertical blank is the oracle's from the
  first served (45) to frame 82 (the decoders' buffers aside), the lag frames the oracle's through
  the logos and the stage's loading within a frame, and in play the offline evaluator
  (`tools/hybrid/lagcheck.py`) sets the model against the oracle's frames 4000-6500 with a
  median error of 0.5% of a frame (4,461 master clocks) and 10 of its 15 lag frames predicted,
  none falsely. The frame's heavy routines (the collision lists and checks, the objects' run,
  the sprites, the mappings, the homing shots, the weapons, the sound tracks, the vertical
  blank's DMAs) charge the 68000's instruction times, every branch from the data, each checked
  against the oracle's own time call by call.
  Measured first, Every record of the oracle now carries the
  68k's master clocks at its entry and return (`tools/hybrid/oracle_shim.c`, flags bit 5), and
  `tools/hybrid/cycles.py` gives each routine's own cost from them. On the cartridge a frame's
  vertical-blank code (the game's logic) costs about 720,000 of the frame's 896,040 master clocks
  in stage 0, when it runs past the frame (1,044,153 at rush0's frame 5208) the next vertical
  blank enters with `v_frameReady` 0 and takes its short path (HintEffect, VdpWriteReg0,
  UpdateSound, about 89,000), and the interrupted frame's UpdateSound grows (the driver ran twice)
  that is a lag frame. rush0 shows 14 of them in frames 4700-6200. The native VBlank already
  follows `v_frameReady`, what is missing is the charging, each routine's 68k cycles through
  `mdrt_charge` as it runs, so a frame that would overrun does. Most routines cost nearly the
  same every call (CollideLists ~74,900, BuildSprites ~62,400, VBlankDma ~47,000, the Jetsripper
  ~57,400), the ones that vary with their data (ShotHoming 1,036 to 93,828, DrawMapping,
  SoundFmTrack) need their loops' counts in the model. Checked, then, against the lag frames the
  oracle shows in the same runs, and against BlastEm's.
- **Step 5's references.** BlastEm (github.com/libretro/blastem, the libretro core
  `libblastem.so`, built outside the repository with `make -f Makefile.libretro`) checks the cycle
  cost model and the lag frames against Genesis Plus GX. Nuked-MD (github.com/nukeykt/Nuked-MD,
  GPL-2, built outside the repository with `cmake` and SDL2) emulates the chips from their
  decapped dies, measured here at about 310 times slower than a console (192 ms of console time in
  60 s), it is for one final run at the end. The owner has a SuperStation One that runs Nuked-MD's FPGA
  core at full speed, a fallback for whole runs (the same inputs, the lag frames compared from
  its video). Genesis Plus GX stays the everyday oracle.
- **Step 4.** `make aliensoldier` builds `build/aliensoldier` on pulseman, `tools/native_sweep.sh`
  plays all 52 evidence runs to their end (the attract mode and the game script 60,000 frames,
  every stage 30,000, every rush 60,000). Golden runs, `make golden` records them, `make
  golden-check` compares a build against them frame by frame. `native/missing.c`
  stops the game at a routine not ported yet. Differences from the oracle so far, all timing
  the oracle's Start takes 45 frames before the first vertical blank is served (the checksum of
  `$60000` words, the clears) and each logo step a few frames more (the screen reset's VRAM clear
  with interrupts masked), where the native code runs at once, the lag frames of step 5. The Z80
  player is not told the vertical blank's DMAs yet (pulseman's VDP has no DMA time, a cost model
  in step 5). `tools/golden.py` and `tools/native_sweep.sh` describe this game's runs,
  `tools/netplay_check.py` still describes Gunstar's.
- **Not done yet.** Step 2 (every capture session), step 3 (the port's remaining ranges), step 5 (lag frames from a cycle cost model), step 6 (run-ahead,
  later).
- **The byte-exact check.** `tools/disasm/build.py` checks its source with vasm when `VASM=path`
  is given (or `vasmm68k_mot` is on the PATH). vasm is built outside the repository from the
  GitHub mirror StarWolf3000/vasm-mirror (commit a13e7e7, `make CPU=m68k SYNTAX=mot`). Checked
  8 November 2026, the disassembly assembles to the ROM byte for byte (61,347 instructions).
- **Rules.** As gunstars', the ROM and everything made from it stay out of git, commit and push
  after each finished job, `make test` after each routine ported. Commits are authored as
  cerroverb.

```
./tools/fetch_refs.sh                                # the oracle core (patched)
cp /path/to/rom "Alien Soldier (J) [!].bin"          # your ROM at the repo root
make oracle && make evidence && make gen             # the oracle, the evidence runs, the disassembly
tools/hybrid/capture_all.sh                          # every capture session
make test                                            # the checks
```

## Features

From the least ambitious to the most.

- [x] The whole cartridge ported, every stage, boss, weapon, mode and screen, from power on
- [x] FM and PSG music and effects, the Z80's drum and voice samples ported to C
- [x] Keyboard and two game controllers, two players on one machine
- [x] Window scaling, full screen, 4:3 aspect, hi-DPI
- [x] Smooth 60 frames a second (no cartridge slowdown)
- [x] Save states (the menu's eight slots, with pictures) and rewind (F4)
- [x] The Autosave on quit (the Load state page's first line)
- [x] FM core and chip model choice (Nuked-OPN2 or ymfm, YM2612 or YM3438), changed as you play
- [x] Headless runs, screenshots, sound traces, scripted input, states
- [x] Mute, volume, audio device and latency options
- [x] A settings file, a menu, every key rebindable, controller remapping, turbo, dead zones
- [x] Pixel-art upscalers, Scale2x, Scale3x, MMPX, xBR
- [x] Colour options, scanlines, CRT mask, composite dither blending
- [x] Screenshots, the replay (the last 20 seconds) and recordings as GIFs
- [x] Fast-forward, slow motion, frame step
- [x] Golden runs, every frame of 12 runs against a recorded build, bit for bit, states too
- [ ] Lockstep against the original at every frame
- [ ] Every corner recorded and tested (stage 5's corridor, stage 6, stage 1's maze)
- [x] A Windows build (`make windows`, cross-built with Zig)
- [x] A macOS app (`make macos`, cross-built with Zig)
- [ ] Played on Windows and on macOS
- [ ] The cartridge's slowdown as an option
- [ ] Skip the logos, boot straight into a game
- [ ] Game Genie and Action Replay codes
- [ ] Input recording and replay files
- [ ] Save states anywhere, a stage's loading included
- [ ] Debug overlay, VRAM, palettes, sprites, objects, a RAM watch
- [ ] Run-ahead for lower input latency
- [ ] Play in the browser (WebAssembly)
- [ ] Widescreen
- [ ] Lua scripting, overlays, practice tools, bots
- [x] **Rollback netplay, two players online**, by IP address, with save states and the host's reset
  (not yet played between two real machines)

## Greets

Big, big greets to everyone whose work this stands on

- **Treasure**, who made Gunstar Heroes in 1993, and **Sega**, who published it. Still the best
  run-and-gun ever made.
- **Samsara's two-player run on [TASVideos](https://tasvideos.org)** (`3274M`), its menu inputs
  start most of the recorded sessions.
- **OrangyTang's notes** on the [SpritesMind](https://gendev.spritesmind.net) forum, the first map
  of the game's H-interrupt buffer, its object table and its compression.
- **[Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX)** by Eke-Eke (after Charles
  MacDonald's Genesis Plus), the oracle. Every routine here was checked against it. A development
  tool only, never shipped.
- **[Nuked-OPN2](https://github.com/nukeykt/Nuked-OPN2)** by nukeykt and
  **[ymfm](https://github.com/aaronsgiles/ymfm)** by Aaron Giles, the YM2612 cores that make the
  music.
- **[vasm](http://sun.hasenbraten.de/vasm/)** by Volker Barthelmann and Frank Wille, the assembler
  that rebuilds the ROM byte for byte from the listing.
- **[SDL](https://www.libsdl.org)**, the window, the sound and the controllers.
- **MMPX** by Morgan McGuire and Mara Gagiu, **xBR** by Hyllian, and **Scale2x / Scale3x** by
  Andrea Mazzoleni after Eric Johnston's EPX, the upscalers in the Video menu.
- **[libretro](https://www.libretro.com)**, the API the oracle is hosted through.
- The documenters of the hardware, Charles MacDonald (`genvdp.txt`),
  [Plutiedev](https://plutiedev.com), [Sega Retro](https://segaretro.org),
  [SMS Power](https://www.smspower.org) (the SN76489) and the
  [SpritesMind](https://gendev.spritesmind.net) forum (Nemesis's YM2612 and VDP research).
- **[ninety-four](https://github.com/1nputs/ninety-four)**, NHL '94 rebuilt the same way, its
  tools, its runtime work and its method came first.

## License

MIT (`LICENSE`), for the code written for this project. It grants nothing over Gunstar Heroes
itself, its name or its data, which belong to Sega and Treasure, bring your own copy of the game.
pulseman is MIT too, its FM chip cores are Nuked-OPN2 (LGPL-2.1) and ymfm (BSD-3), and its MMPX
and xBR upscalers follow their authors' MIT-licensed code.
