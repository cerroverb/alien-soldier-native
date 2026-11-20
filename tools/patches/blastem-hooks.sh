#!/bin/sh
# BlastEm's libretro core (github.com/libretro/blastem at ec73825) with timing hooks, for timing
# against the native game and Genesis Plus GX. Applies blastem-hooks.patch (beside this script)
#
# BLASTEM_HOOKS=FILE:ADDR,ADDR,... (hex 68k addresses) logs each time the 68k reaches one, three
#   uint32 a hit, the frame (retro_run calls), the address, and the 68k context's cycle count
#   (master clocks). The hooks are BlastEm's own breakpoints (m68k_core.c insert_breakpoint),
#   which cost the emulated 68k no time. Each hit is followed by a record with the address's bit
#   30 set and the refresh delays' running total (master clocks), then one with bit 29 set and the
#   Z80's accesses to the 68k's bus so far, then one with bit 28 set and the level 4 interrupts
#   taken so far, and each frame starts with one at $FFFFFFFF (that total), one at $FFFFFFFE (the
#   Z80's accesses to the 68k's bus so far, each holding the 68k 8 cycles) and one at $FFFFFFFD
#   (level 4 interrupts taken so far).
# BLASTEM_ZHOOKS=FILE:ADDR,... (hex Z80 addresses) the same for the Z80 (zinsert_breakpoint)
#   the frame, the address with bit 31 set, the Z80 context's cycle count. BlastEm rebases the
#   Z80's count apart from the 68k's, compare a Z80 hit with 68k hits of the same frame only.
# BLASTEM_ZYMLOG=FILE, each Z80 write to the YM2612, three uint32 (the frame, the port << 8 |
#   the value, the Z80's cycle count).
# BLASTEM_BANKLOG=FILE, each Z80 read through its bank window as text (the 68k address, the
#   Z80's cycle count), and "F n" at each frame's end.
# BLASTEM_SLOTS=FILE, each external access slot of lines 100-102 (vcounter, hslot, master clock).
# retro_get_memory_data/size ids $100-$103, the VDP's VRAM, CRAM, VSRAM and registers.
#
#   tools/patches/blastem-hooks.sh BLASTEM_DIR     (then, make -C BLASTEM_DIR -f Makefile.libretro)
set -eu
D=${1:?the BlastEm source directory}
grep -q BLASTEM_HOOKS "$D/libblastem.c" && { echo "already patched (git -C $D checkout libblastem.c genesis.c vdp.c first)"; exit 0; }
git -C "$D" apply "$(cd "$(dirname "$0")" && pwd)/blastem-hooks.patch"
echo "patched $D"
