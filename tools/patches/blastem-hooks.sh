#!/bin/sh
# BlastEm's libretro core (github.com/libretro/blastem) with routine hooks, for timing against the
# native game and Genesis Plus GX, BLASTEM_HOOKS=FILE:ADDR,ADDR,... (hex 68k addresses) logs each
# time the 68k reaches one, three uint32 a hit, the frame (retro_run calls), the address, and the
# 68k context's cycle count (master clocks, BlastEm rebases it each frame, so compare hits within
# a frame). The hooks are BlastEm's own breakpoints (m68k_core.c insert_breakpoint), which cost
# the emulated 68k no time. Each hit is followed by a record with the address's bit 30 set and
# the refresh delays' running total (master clocks), then one with bit 29 set and the Z80's
# accesses to the 68k's bus so far, then one with bit 28 set and the level 4 interrupts taken so
# far, and each frame starts with one at $FFFFFFFF
# (that total) and one at $FFFFFFFE (the Z80's accesses to the 68k's bus so far, each holding
# the 68k 8 cycles) and one at $FFFFFFFD (level 4 interrupts taken so far).
#   tools/patches/blastem-hooks.sh BLASTEM_DIR     (then, make -C BLASTEM_DIR -f Makefile.libretro)
set -eu
D=${1:?the BlastEm source directory}
F=$D/libblastem.c
grep -q BLASTEM_HOOKS "$F" && { echo "already patched (git -C $D checkout libblastem.c genesis.c first)"; exit 0; }
python3 - "$F" <<'EOF'
import sys
p = sys.argv[1]; s = open(p).read()
hook = r'''
/* ---- timing hooks (tools/patches/blastem-hooks.sh) ---- */
static void hook_hit(void *context, uint32_t pc)
{
	m68k_context *m = context;
	uint32_t rec[12] = { hook_frame, pc, m->cycles, hook_frame, pc | 0x40000000u, (uint32_t)blastem_refresh_total, hook_frame, pc | 0x20000000u, (uint32_t)blastem_bank_accesses, hook_frame, pc | 0x10000000u, (uint32_t)blastem_hint_count };
	fwrite(rec, 4, 12, hook_file);                     /* (and the refresh's delays so far: the address with bit 30; the Z80's bank accesses so far: bit 29; level 4 interrupts so far: bit 28) */
}
static void hooks_install(void)
{
	extern FILE *blastem_slot_log;
	if (getenv("BLASTEM_SLOTS")) blastem_slot_log = fopen(getenv("BLASTEM_SLOTS"), "w");
	const char *spec = getenv("BLASTEM_HOOKS");
	if (!spec || current_system->type != SYSTEM_GENESIS) return;
	char path[512];
	const char *colon = strchr(spec, ':');
	if (!colon || colon - spec >= (int)sizeof(path)) return;
	memcpy(path, spec, colon - spec);
	path[colon - spec] = 0;
	if (!(hook_file = fopen(path, "wb"))) return;
	genesis_context *gen = (genesis_context *)current_system;
	for (const char *a = colon + 1; *a; ) {
		char *end;
		uint32_t addr = strtoul(a, &end, 16);
		if (end == a) break;
		insert_breakpoint(gen->m68k, addr, hook_hit);
		a = *end ? end + 1 : end;
	}
}
'''
anchor = 'RETRO_API bool retro_load_game(const struct retro_game_info *game)\n{'
assert anchor in s
s = s.replace(anchor, hook + '\n' + anchor, 1)
old = '\tif (load_game(game)) {\n\t\treturn 1;\n\t}'
assert old in s
s = s.replace(old, '\tif (load_game(game)) {\n\t\thooks_install();\n\t\treturn 1;\n\t}', 1)
old = '\tpoll_input();\n\tframe_presented = 0;'
assert old in s
s = s.replace(old, '\tpoll_input();\n\tframe_presented = 0;\n'
              '\tif (hook_file) { uint32_t rec[9] = { hook_frame, 0xFFFFFFFFu, (uint32_t)blastem_refresh_total, hook_frame, 0xFFFFFFFEu, (uint32_t)blastem_bank_accesses, hook_frame, 0xFFFFFFFDu, (uint32_t)blastem_hint_count }; fwrite(rec, 4, 9, hook_file); }\n'
              '\thook_frame++;', 1)
s = 'static FILE *hook_file;\nstatic uint32_t hook_frame;\nextern uint64_t blastem_refresh_total, blastem_bank_accesses, blastem_hint_count;\n' + s
for inc in ('#include "genesis.h"', '#include "m68k_core.h"', '#include <string.h>', '#include <stdlib.h>', '#include <stdio.h>', '#include <stdint.h>'):
    if inc not in s:
        s = inc + '\n' + s
open(p, 'w').write(s)
print('patched', p)
EOF
# genesis.c, the refresh's delays counted, at each frame's start the hook file gets a record with
# the address $FFFFFFFF and their running total in master clocks (low 32 bits)
python3 - "$D/genesis.c" <<'EOF'
import sys
p = sys.argv[1]; s = open(p).read()
old = '\t\tdelay += REFRESH_DELAY * MCLKS_PER_68K;'
assert old in s
s = s.replace(old, old + '\n\t\tblastem_refresh_total += REFRESH_DELAY * MCLKS_PER_68K;', 1)
anchor = 'static uint32_t refresh_advance(genesis_context *gen, uint32_t elapsed)'
assert anchor in s
s = s.replace(anchor, 'uint64_t blastem_refresh_total;\nuint64_t blastem_bank_accesses;\n' + anchor, 1)
# the Z80's accesses to the 68k's bus, each holding the 68k 8 cycles (z80_read_bank, z80_write_bank)
old = '\tgen->m68k->cycles += 8 * MCLKS_PER_68K;'
assert s.count(old) >= 2
s = s.replace(old, old + '\n\tblastem_bank_accesses++;')
# the interrupts taken, level 4 (the H-interrupt) counted
old = '\t\tvdp_int_ack(v_context);'
assert old in s
s = s.replace(old, old + '\n\t\tif (context->int_num == 4) blastem_hint_count++;', 1)
s = s.replace('uint64_t blastem_bank_accesses;\n', 'uint64_t blastem_bank_accesses;\nuint64_t blastem_hint_count;\n', 1)
open(p, 'w').write(s)
print('patched', p)
EOF
# vdp.c, with BLASTEM_SLOTS=FILE, each external access slot of lines 100-102 logged as text
# (vcounter, hslot, master clock), where the slots fall in a line
python3 - "$D/vdp.c" <<'PYEOF'
import sys
p = sys.argv[1]; s = open(p).read()
old = 'static void external_slot(vdp_context * context)\n{'
assert old in s
add = '\n\tif (blastem_slot_log && context->vcounter >= 100 && context->vcounter < 103) fprintf(blastem_slot_log, "%u %u %u\\n", context->vcounter, context->hslot, context->cycles);'
s = s.replace(old, 'FILE *blastem_slot_log;\n' + old + add, 1)
open(p, 'w').write(s)
print('patched', p)
PYEOF
# genesis.c, with BLASTEM_BANKLOG=FILE, the 68k address of each read the Z80 makes through its
# bank window, as hex text, and "F n" at each frame's start (libblastem.c)
python3 - "$D/genesis.c" <<'PYEOF'
import sys
p = sys.argv[1]; s = open(p).read()
anchor = 'static uint8_t z80_read_bank(uint32_t location, void * vcontext)'
assert anchor in s
s = s.replace(anchor, 'FILE *blastem_bank_log;\n' + anchor, 1)
i = s.index(anchor)
old = '\tlocation &= 0x7FFF;\n'
j = s.index(old, i)
s = s[:j + len(old)] + '\tif (blastem_bank_log) fprintf(blastem_bank_log, "%X\\n", gen->z80_bank_reg << 15 | location);\n' + s[j + len(old):]
open(p, 'w').write(s)
print('patched', p, '(bank log)')
PYEOF
python3 - "$D/libblastem.c" <<'PYEOF'
import sys
p = sys.argv[1]; s = open(p).read()
old = '\textern FILE *blastem_slot_log;'
assert old in s
s = s.replace(old, old + '\n\textern FILE *blastem_bank_log;\n\tif (getenv("BLASTEM_BANKLOG")) blastem_bank_log = fopen(getenv("BLASTEM_BANKLOG"), "w");', 1)
old = '\thook_frame++;'
assert old in s
s = s.replace(old, '\t{ extern FILE *blastem_bank_log; if (blastem_bank_log) fprintf(blastem_bank_log, "F %u\\n", hook_frame); }\n' + old, 1)
open(p, 'w').write(s)
print('patched', p, '(bank log)')
PYEOF
