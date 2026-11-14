#!/usr/bin/env python3
"""A libretro core's sound as a WAV and its work RAM each frame (zlib, each with a 4-byte length),
with no input, the intro, the title and the demo play. For tools/oracle/soundcmp.py, against the
native game's `--wav FILE` (and ALIENSOLDIER_RAMDUMP for the RAM).

    tools/oracle/soundrec.py CORE ROM FRAMES OUT.wav OUT.ram [option=value ...]

Genesis Plus GX with "genesis_plus_gx_ym2612=nuked (ym2612)" uses the FM core the native game
uses by default (Nuked-OPN2)."""
import sys, wave, zlib, struct
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from retro import Core
core, rom, frames, wout, rout = sys.argv[1:6]
opts = dict(kv.split('=', 1) for kv in sys.argv[6:])
c = Core(core, options=opts)
c.load(rom)
c.audio_keep = b''
ram = open(rout, 'wb')
for f in range(int(frames)):
    c.run()
    z = zlib.compress(c.ram(), 1); ram.write(struct.pack('<I', len(z)) + z)
rate = int(round(c.av.timing.sample_rate))
w = wave.open(wout, 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(rate); w.writeframes(c.audio_keep); w.close()
print(core, 'rate', c.av.timing.sample_rate, 'samples', len(c.audio_keep) // 4)
