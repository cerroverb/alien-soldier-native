#!/usr/bin/env bash
# aliensoldier for Linux as the release has it, build/linux-x64/aliensoldier (ARCH=aarch64
# build/linux-arm64/aliensoldier), built with Zig's Clang
# against glibc 2.28 with the C++ runtime linked in, on pulseman's SDL3 platform, so it needs only
# the system's SDL3 (libSDL3.so.0). tools/package_release.sh packs it,
# make golden-cross plays the golden runs with it (a Clang build against the GCC one's, netplay's
# peers may be either). Needs Zig (`zig`, or `pip install ziglang`, ZIG= names another) and SDL3's
# development files (the headers and libSDL3.so.0 to link against, libsdl3-dev, SDL3-devel, sdl3).
# For another architecture than the host's, SDL3_LIB names a libSDL3.so.0 built for it (any
# build, only its symbols are linked against, the system's SDL3 is the one that runs).
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -z "${ZIG:-}" ]; then
  if command -v zig > /dev/null; then ZIG=zig
  elif python3 -c "import ziglang" 2> /dev/null; then ZIG="python3 -m ziglang"
  else echo "no Zig: install it (or pip install ziglang), or give ZIG=..."; exit 1; fi
fi
# SDL3's headers alone (not the system's C headers, which would override Zig's glibc 2.28 ones)
# its SDL3 directory, linked into a directory of its own
ARCH=${ARCH:-x86_64}
case "$ARCH" in
  x86_64) B=build/linux-x64 ;;
  aarch64) B=build/linux-arm64 ;;
  *) echo "ARCH: x86_64 or aarch64"; exit 1 ;;
esac
rm -rf "$B"
mkdir -p "$B/obj" "$B/sdlinc"
INC=$(pkg-config --variable=includedir sdl3)
LIBDIR=$(pkg-config --variable=libdir sdl3)
ln -s "$INC/SDL3" "$B/sdlinc/SDL3"
SDLLIB=${SDL3_LIB:-$(ls "$LIBDIR"/libSDL3.so.0 2> /dev/null || ls "$LIBDIR"/libSDL3.so)}
T="-target $ARCH-linux-gnu.2.28"
SDLC="-I$PWD/$B/sdlinc -D_REENTRANT"
CFLAGS="-std=c11 -O2 -Wall -Wextra -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Werror"
make -s -C ext/pulseman MODE=release B=$B CC="$ZIG cc $T" CXX="$ZIG c++ $T" AR="$ZIG ar" \
  SDL3CFLAGS="$SDLC" $B/libmdrt.a $B/libmdrt_sdl3.a
make -s build/ports_gen.inc build/build_id.h build/cycles_gen.inc
# the game's code instrumented for the clock model (native/cycles.c charges each routine's cost at
# its entry and return), as the Makefile's CYCLEFLAGS, src/ only (Clang has no
# -finstrument-functions-exclude-file-list, native/ and pulseman are left out by not passing it)
ls src/*.c | xargs -P "$(nproc)" -I{} sh -c \
  "$ZIG cc $T $CFLAGS -finstrument-functions -Isrc -Ibuild -Inative -Iext/pulseman/include $SDLC -c {} -o $B/obj/\$(basename {} .c).o"
ls native/*.c | xargs -P "$(nproc)" -I{} sh -c \
  "$ZIG cc $T $CFLAGS -Isrc -Ibuild -Inative -Iext/pulseman/include $SDLC -c {} -o $B/obj/\$(basename {} .c).o"
# (--allow-shlib-undefined, a newer distribution's libSDL3 names glibc 2.34's dlopen and the like,
# which the 2.28 stubs lack, at run time they come from the system's own libc, as the library's do)
$ZIG c++ $T -s -Wl,--allow-shlib-undefined -o "$B/aliensoldier" "$B"/obj/*.o ext/pulseman/$B/libmdrt_sdl3.a \
  ext/pulseman/$B/libmdrt.a "$SDLLIB" -lm
echo "$B/aliensoldier"
