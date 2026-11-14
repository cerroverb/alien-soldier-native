#!/usr/bin/env bash
# The oracle's 68k bus refresh delays counted (m68kcpu.c m68k_run, 2 cycles when an instruction
# starts at or past the refresh's time), for comparing them with BlastEm's (tools/patches/
# blastem-hooks.sh counts its own), gpgx_refresh_total, master clocks since power on, read through
# the oracle shim's oracle_refresh_total. Then rebuild core/m68k/m68kcpu.o (its line in
# ref/gpgx/hook_build.log) and `make oracle`.
set -e
C="$1/core/m68k/m68kcpu.c"
grep -q 'gpgx_refresh_total' "$C" && { echo "m68kcpu.c already patched"; exit 0; }
python3 - "$C" <<'EOF'
import sys
p = sys.argv[1]; s = open(p).read()
old = '      m68k.refresh_cycles = m68k.cycles + (128*7);\n      m68k.cycles += (2*7);'
assert old in s
s = s.replace(old, old + '\n      gpgx_refresh_total += 2*7;', 1)
anchor = 'void m68k_run(unsigned int cycles)'
assert anchor in s
s = s.replace(anchor, 'unsigned long long gpgx_refresh_total;\n\n' + anchor, 1)
open(p, 'w').write(s)
print('m68kcpu.c patched')
EOF
