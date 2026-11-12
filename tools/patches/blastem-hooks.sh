#!/bin/sh
# BlastEm's libretro core (github.com/libretro/blastem) with routine hooks, for timing against the
# native game and Genesis Plus GX, BLASTEM_HOOKS=FILE:ADDR,ADDR,... (hex 68k addresses) logs each
# time the 68k reaches one, three uint32 a hit, the frame (retro_run calls), the address, and the
# 68k context's cycle count (master clocks, BlastEm rebases it each frame, so compare hits within
# a frame). The hooks are BlastEm's own breakpoints (m68k_core.c insert_breakpoint), which cost
# the emulated 68k no time.
#   tools/patches/blastem-hooks.sh BLASTEM_DIR     (then, make -C BLASTEM_DIR -f Makefile.libretro)
set -eu
D=${1:?the BlastEm source directory}
F=$D/libblastem.c
grep -q 'BLASTEM_HOOKS' "$F" && { echo "already patched"; exit 0; }
python3 - "$F" <<'EOF'
import sys
p = sys.argv[1]; s = open(p).read()
hook = r'''
/* ---- timing hooks (tools/patches/blastem-hooks.sh) ---- */
static void hook_hit(void *context, uint32_t pc)
{
	m68k_context *m = context;
	uint32_t rec[3] = { hook_frame, pc, m->cycles };
	fwrite(rec, 4, 3, hook_file);
}
static void hooks_install(void)
{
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
s = s.replace(old, '\tpoll_input();\n\tframe_presented = 0;\n\thook_frame++;', 1)
s = 'static FILE *hook_file;\nstatic uint32_t hook_frame;\n' + s
for inc in ('#include "genesis.h"', '#include "m68k_core.h"', '#include <string.h>', '#include <stdlib.h>', '#include <stdio.h>', '#include <stdint.h>'):
    if inc not in s:
        s = inc + '\n' + s
open(p, 'w').write(s)
print('patched', p)
EOF
