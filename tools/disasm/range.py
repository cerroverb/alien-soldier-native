#!/usr/bin/env python3
"""The cartridge's instructions from START to END (hex), one a line.
usage, tools/disasm/range.py ROM START END"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
import m68k  # noqa, E402
rom = open(sys.argv[1], 'rb').read()
addr, end = int(sys.argv[2], 16), int(sys.argv[3], 16)
while addr < end:
    i = m68k.decode(rom, addr)
    print('  %06X %-8s %s' % (addr, i.mnem, ' '.join(str(o) for o in i.ops)))
    addr += i.size
