#!/usr/bin/env bash
# Fetch and build the reference material this project builds on. Nothing here is committed.
#   ref/gpgx   Genesis Plus GX at the commit the oracle was checked with, patched (tools/patches)
#              and built as a libretro core with HOOK_CPU, the oracle (a development tool only,
#              its licence is non-commercial, it is never shipped)
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p ref
GPGX_COMMIT=49c5847
if [ ! -d ref/gpgx ]; then
  git clone https://github.com/ekeeke/Genesis-Plus-GX.git ref/gpgx
  git -C ref/gpgx checkout -q "$GPGX_COMMIT"
fi
tools/patches/gpgx-cpuhook-extern.sh ref/gpgx
tools/patches/gpgx-evidence-hooks.sh ref/gpgx
tools/patches/gpgx-refresh-count.sh ref/gpgx   # (the oracle shim reads gpgx_refresh_total)
if [ ! -f ref/gpgx/core/z80/z80.o ] || [ tools/patches/gpgx-evidence-hooks.sh -nt ref/gpgx/core/z80/z80.o ] ||
   [ tools/patches/gpgx-refresh-count.sh -nt ref/gpgx/core/m68k/m68kcpu.o ]; then
  touch ref/gpgx/core/z80/z80.c ref/gpgx/core/m68k/m68kcpu.c ref/gpgx/core/m68k/s68kcpu.c
  make -C ref/gpgx -f Makefile.libretro HOOK_CPU=1 -j"$(nproc)" > ref/gpgx/hook_build.log 2>&1
fi
echo "refs ready"
