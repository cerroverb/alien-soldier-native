#!/usr/bin/env bash
# The release files, in build/release/ (the version is ALIENSOLDIER_VERSION in native/main.c)
#   aliensoldier-VERSION-linux-x64.tar.gz    aliensoldier for x86-64 Linux, built with Zig's Clang against
#                                        glibc 2.28 (so it runs on distributions from 2018 on) with
#                                        the C++ runtime linked in, it needs only the system's SDL3
#   aliensoldier-VERSION-linux-arm64.tar.gz  the same for 64-bit ARM Linux, with SDL3_LIB_AARCH64
#                                        naming a libSDL3.so.0 built for aarch64 to link against
# LINUX_ARCHES picks the Linux packages, x86_64, aarch64 or both (default x86_64, and aarch64 too
# when SDL3_LIB_AARCH64 is given). On an aarch64 machine LINUX_ARCHES=aarch64 builds the arm64
# package alone against the system's SDL3.
#   aliensoldier-VERSION-windows-x64.zip     aliensoldier.exe and SDL2.dll (tools/build_windows.sh)
#   aliensoldier-VERSION-macos-universal.zip aliensoldier.app for macOS 11 or later, Apple Silicon and
#                                        Intel in one, SDL2.framework inside (tools/build_macos.sh)
#   SHA256SUMS
#   release-notes.md                     this version's section of CHANGELOG.md, unwrapped
# Needs Zig (`zig`, or `pip install ziglang`, ZIG= names another), SDL3's development files
# (the headers and libSDL3.so.0 to link against, libsdl3-dev), and for macOS LLVM's llvm-lipo,
# 7z and zip.
set -euo pipefail
cd "$(dirname "$0")/.."
VERSION=$(sed -n 's/^#define ALIENSOLDIER_VERSION "\(.*\)"/\1/p' native/main.c)
[ -n "$VERSION" ] || { echo "no ALIENSOLDIER_VERSION in native/main.c"; exit 1; }
if [ -z "${ZIG:-}" ]; then
  if command -v zig > /dev/null; then ZIG=zig
  elif python3 -c "import ziglang" 2> /dev/null; then ZIG="python3 -m ziglang"
  else echo "no Zig: install it (or pip install ziglang), or give ZIG=..."; exit 1; fi
fi
export ZIG
OUT=build/release
rm -rf "$OUT"
mkdir -p "$OUT"

# ---- Linux ---------------------------------------------------------------------------------
linux() {   # ARCH, the package's name, the machine named in its README
ARCH=$1
case "$ARCH" in x86_64) B=build/linux-x64 ;; aarch64) B=build/linux-arm64 ;; esac
if [ "$ARCH" = aarch64 ]; then ARCH=aarch64 SDL3_LIB="${SDL3_LIB_AARCH64:-}" tools/build_linux.sh > /dev/null
else tools/build_linux.sh > /dev/null; fi
P=$B/pkg/aliensoldier
mkdir -p "$P"
cp "$B/aliensoldier" "$P/"
cp LICENSE "$P/LICENSE.txt"
cp LICENSE-MIT "$P/LICENSE-MIT.txt"
cat > "$P/README.txt" <<EOF
aliensoldier $VERSION: Alien Soldier, rebuilt in C (https://github.com/cerroverb/alien-soldier-native).

Run ./aliensoldier. The first time it asks for your ROM: Alien Soldier (J), the 2 MB retail
cartridge; pick it in the file browser, drop the file on the window, or run
./aliensoldier --rom "/path/to/the.bin".
It needs SDL3, from the distribution:
  sudo apt install libsdl3-0         (Debian, Ubuntu)
  sudo dnf install SDL3              (Fedora)
  sudo pacman -S sdl3                (Arch)
and a $3 Linux with glibc 2.28 or later.

Keys: pad 1 arrows, Z / X / C = A / B / C, Enter = Start (A weapon, B shoot, C jump);
pad 2 I J K L, Q / W / E, Tab. Esc opens the menu (save slots, video, sound, controls).
F4 held rewinds, F5 pauses, F6 held fast-forwards, F10 saves the last 20 seconds as a GIF,
Alt+Enter records (again: stops), F11 full screen, F12 a screenshot.

Closing the game keeps the moment as the Autosave: Esc, Load state, its first line.

Slowdown: in play the game runs without the cartridge's slowdown (no lag frames); the intro,
the menus and the loads keep the cartridge's pace. To have the slowdown in play too, run
./aliensoldier --slowdown on (or Esc, Game, Slowdown): the lag frames as the clock model has
them, close to the cartridge's but not exact yet.

Run-ahead (Esc, Options, Run-ahead; 2 frames by default): what you press shows on the next
frame, the game's own delay taken away. Off gives the cartridge's delay; more than 2 skips
pictures. It costs little (the frames ahead are run without their sound): set it lower only on
a very slow machine.

Video (Esc, Video): vsync is off by default (each frame shown as soon as it is made: the least
delay; it may tear). Frame pacing "display" (with vsync, on a ~60 Hz screen) runs each frame from
the screen's refresh and shows it at the next one; Late input reads the controls up to 12 ms after
the refresh for less delay (too much and frames are late: lower it if the game stutters).

Low-pass (Esc, Sound, Low-pass; off by default): the muffled sound of a Model 1 Mega Drive, as
BlastEm has it (3390 Hz). ./aliensoldier --lowpass on gives it for one run.

Online play (Esc, Online play) is in the menu but not yet tested with this game.

Settings, saves and screenshots go in the folder you run it from.
The game's code is GPL v3 (LICENSE.txt), with parts from gunstars under MIT (LICENSE-MIT.txt);
Alien Soldier itself belongs to Sega and Treasure.
EOF
tar -C "$B/pkg" --owner=0 --group=0 -czf "$OUT/aliensoldier-$VERSION-$2.tar.gz" aliensoldier
}
for a in ${LINUX_ARCHES:-x86_64${SDL3_LIB_AARCH64:+ aarch64}}; do
  case "$a" in
    x86_64) linux x86_64 linux-x64 "64-bit x86" ;;
    aarch64) linux aarch64 linux-arm64 "64-bit ARM" ;;
    *) echo "LINUX_ARCHES: x86_64, aarch64"; exit 1 ;;
  esac
done

# ---- Windows and macOS, only with ALL_PLATFORMS=1 (Linux is the platform this project ships) --
if [ "${ALL_PLATFORMS:-0}" = 1 ]; then
  tools/build_windows.sh > /dev/null
  cp build/aliensoldier-windows-x64.zip "$OUT/aliensoldier-$VERSION-windows-x64.zip"
  tools/build_macos.sh > /dev/null
  cp build/aliensoldier-macos-universal.zip "$OUT/aliensoldier-$VERSION-macos-universal.zip"
fi

(cd "$OUT" && sha256sum aliensoldier-* > SHA256SUMS)

# the release's notes, this version's section of CHANGELOG.md, for the GitHub release
python3 - "$VERSION" "$OUT/release-notes.md" <<'PYEOF'
import re, sys
version, out = sys.argv[1:3]
text = open('CHANGELOG.md').read()
m = re.search(r'^## ' + re.escape(version) + r'\b.*?(?=^## |\Z)', text, re.M | re.S)
if not m:
    sys.exit(f'no section for {version} in CHANGELOG.md')
# unwrapped, a paragraph or a list item on one line (GitHub shows every line break in a release's
# notes), headings, tables, code and blank lines as they are
lines, code = [], False
for line in m.group(0).rstrip().split('\n'):
    starts = line.startswith(('#', '|', '- ', '* ', '> ')) or re.match(r'\d+\. ', line)
    if line.startswith('```'):
        code = not code
        lines.append(line)
    elif (not code and line.strip() and not starts and lines and lines[-1].strip()
          and not lines[-1].startswith(('#', '|', '```'))):
        lines[-1] += ' ' + line.strip()
    else:
        lines.append(line)
open(out, 'w').write('\n'.join(lines) + '\n')
PYEOF
ls -l "$OUT"
