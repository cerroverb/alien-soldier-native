#!/usr/bin/env python3
"""The native game's pictures against BlastEm's, logic pass by logic pass (the input by pass on
both, as passlags.py, the native with --slowdown off and --picture-log). Colours are compared as
the console's level indexes 0-7 (the nearest in each core's own table). A pass's picture is the
first frame showing it, passes one core shows and the other does not are counted as unmatched.
The first differing pictures are saved as PNGs (OUTDIR/n_sSEG_pPASS.png) and listed in
OUTDIR/diffs.txt (segment, pass, native frame, BlastEm frame).

    tools/oracle/piccmp.py ROM SCRIPT FRAMES OUTDIR [--hold A=V,..] [--hold-if WA=WV:A=V] [--keep N]

BlastEm is BLASTEM (default /home/user/refs/blastem/libblastem.so), the native build/aliensoldier."""
import argparse, hashlib, os, struct, subprocess, sys, zlib
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, ROOT + '/tools/oracle')
import retro
from retro import Core
from script import Player
ap = argparse.ArgumentParser()
ap.add_argument('rom'); ap.add_argument('script'); ap.add_argument('frames', type=int); ap.add_argument('out')
ap.add_argument('--hold', default=''); ap.add_argument('--hold-if', default=None); ap.add_argument('--offset', type=int, default=0)
ap.add_argument('--keep', type=int, default=6)
a = ap.parse_args()
os.makedirs(a.out, exist_ok=True)
def table(levels):
    t = bytearray(256)
    for v in range(256): t[v] = min(range(8), key=lambda i: abs(levels[i] - v))
    return bytes(t)
NT = table([0, 36, 73, 109, 146, 182, 219, 255])
BT = table([0, 49, 87, 119, 146, 174, 206, 255])
def png(path, w, h, idx):
    raw = b''.join(b'\0' + bytes(min(255, v * 36) for v in idx[y * w * 3:(y + 1) * w * 3]) for y in range(h))
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
# BlastEm, pass -> (frame, hash, idx picture kept only on demand via a re-run)
J = retro.JOY
retro.GENESIS.update({'A': J['B'], 'B': J['A'], 'C': J['R'], 'X': J['Y'], 'Y': J['X'], 'Z': J['L']})
c = Core(os.environ.get('BLASTEM', '/home/user/refs/blastem/libblastem.so')); c.load(a.rom)
p = Player(open(a.script).read())
holds = [(int(k, 16), int(v, 16)) for k, v in (kv.split('=') for kv in a.hold.split(',') if kv)]
cond = None
if a.hold_if:
    w_, _, rest = a.hold_if.partition(':'); wa, wv = w_.split('='); k, v = rest.split('=')
    cond = (int(wa, 16), int(wv, 16), int(k, 16), int(v, 16))
seg = 0; last = -1
B = {}
def bpic():
    buf, w, h, pitch = c.frame
    rows = []
    for y in range(h):
        line = buf[y * pitch:y * pitch + w * 4]
        # XRGB8888 little-endian, B G R X
        r = bytearray(w * 3); r[0::3] = line[2::4]; r[1::3] = line[1::4]; r[2::3] = line[0::4]
        rows.append(bytes(r).translate(BT))
    return w, h, b''.join(rows)
for f in range(a.frames):
    n = c.peek_w(0xFFA280) + 1 if f else 0
    p.at(c, n)
    for ad, v in holds: c.poke_w(ad, v)
    if cond and c.peek_w(cond[0]) == cond[1]: c.poke_w(cond[2], cond[3])
    c.run()
    ps = c.peek_w(0xFFA280)
    if ps < last - 5: seg += 1
    last = ps
    key = (seg, ps)
    if key not in B and c.frame:
        w, h, idx = bpic()
        B[key] = (f, hashlib.md5(idx).digest(), None, w, h)
del c
# native stream
fifo = os.path.join(a.out, 'n.fifo')
if os.path.exists(fifo): os.unlink(fifo)
os.mkfifo(fifo)
cmd = [ROOT + '/build/aliensoldier', '--headless', '--slowdown', 'off', '--frames', str(a.frames), '--rom', a.rom,
       '--input', a.script, '--input-by-pass', '--picture-log', fifo]
if a.hold: cmd += ['--hold', a.hold]
if a.hold_if: cmd += ['--hold-if', a.hold_if]
proc = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
fi = open(fifo, 'rb')
seg = 0; last = -1; same = diff = miss = 0; firsts = []
while True:
    hd = fi.read(16)
    if len(hd) < 16: break
    fr, ps, w, h = struct.unpack('<4I', hd)
    idx = fi.read(w * h * 3).translate(NT)
    if ps < last - 5: seg += 1
    last = ps
    key = (seg, ps + a.offset)
    if key not in B: miss += 1; continue
    bf, bh, _, bw, bh_ = B.pop(key)
    if (w, h) == (bw, bh_) and hashlib.md5(idx).digest() == bh: same += 1
    else:
        diff += 1
        if len(firsts) < 200: firsts.append((seg, ps, fr, bf))
        if diff <= a.keep: png(os.path.join(a.out, 'n_s%d_p%d.png' % (seg, ps)), w, h, idx)
proc.wait(); os.unlink(fifo)
print('same', same, 'differ', diff, 'unmatched', miss)
for x in firsts[:40]: print('differs: segment %d pass %d (native frame %d, blastem frame %d)' % x)
open(os.path.join(a.out, 'diffs.txt'), 'w').write(''.join('%d %d %d %d\n' % x for x in firsts))
