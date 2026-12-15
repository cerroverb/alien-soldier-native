#!/usr/bin/env python3
"""One logic pass's picture, the native game's against BlastEm's (as piccmp.py, the input by pass,
colours as level indexes 0-7), the lines that differ, with the columns and the pixels, and the
two pictures and a mask as PNGs (OUTDIR/PASS_native.png, _blastem.png, _mask.png). With --vdp,
BlastEm's VDP registers and work RAM at that frame's end against the native's (ALIENSOLDIER_VDPDUMP)
the RAM of the native frame nearest BlastEm's (of the two frames around it), the words that differ
but the stack's.

    tools/oracle/picdiff.py ROM SCRIPT PASS OUTDIR [--segment N] [--hold A=V,..] [--hold-if WA=WV:A=V] [--vdp]

BlastEm is BLASTEM (default /home/user/refs/blastem/libblastem.so), the native BIN (default
build/aliensoldier) with --slowdown off."""
import argparse, os, struct, subprocess, sys, tempfile, zlib
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, ROOT + '/tools/oracle')
import retro
from retro import Core
from script import Player

ap = argparse.ArgumentParser()
ap.add_argument('rom'); ap.add_argument('script'); ap.add_argument('pass_', type=int); ap.add_argument('out')
ap.add_argument('--segment', type=int, default=0)
ap.add_argument('--hold', default=''); ap.add_argument('--hold-if', default=None)
ap.add_argument('--vdp', action='store_true'); ap.add_argument('--max-frames', type=int, default=60000)
a = ap.parse_args()
os.makedirs(a.out, exist_ok=True)


def table(levels):
    t = bytearray(256)
    for v in range(256): t[v] = min(range(8), key=lambda i: abs(levels[i] - v))
    return bytes(t)


NT = table([0, 36, 73, 109, 146, 182, 219, 255])
BT = table([0, 49, 87, 119, 146, 174, 206, 255])


def png(path, w, h, idx, scale=36):
    raw = b''.join(b'\0' + bytes(min(255, v * scale) for v in idx[y * w * 3:(y + 1) * w * 3]) for y in range(h))
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                           chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


holds = [(int(k, 16), int(v, 16)) for k, v in (kv.split('=') for kv in a.hold.split(',') if kv)]
cond = None
if a.hold_if:
    w_, _, rest = a.hold_if.partition(':'); wa, wv = w_.split('='); k, v = rest.split('=')
    cond = (int(wa, 16), int(wv, 16), int(k, 16), int(v, 16))

# BlastEm, the first frame showing the pass
J = retro.JOY
retro.GENESIS.update({'A': J['B'], 'B': J['A'], 'C': J['R'], 'X': J['Y'], 'Y': J['X'], 'Z': J['L']})
c = Core(os.environ.get('BLASTEM', '/home/user/refs/blastem/libblastem.so')); c.load(a.rom)
p = Player(open(a.script).read())
seg, last, bpic, bregs, bframe = 0, -1, None, None, None
for f in range(a.max_frames):
    n = c.peek_w(0xFFA280) + 1 if f else 0
    p.at(c, n)
    for ad, v in holds: c.poke_w(ad, v)
    if cond and c.peek_w(cond[0]) == cond[1]: c.poke_w(cond[2], cond[3])
    c.run()
    ps = c.peek_w(0xFFA280)
    if ps < last - 5: seg += 1
    last = ps
    if seg == a.segment and ps == a.pass_ and c.frame:
        buf, w, h, pitch = c.frame
        rows = []
        for y in range(h):
            line = buf[y * pitch:y * pitch + w * 4]
            r = bytearray(w * 3); r[0::3] = line[2::4]; r[1::3] = line[1::4]; r[2::3] = line[0::4]
            rows.append(bytes(r).translate(BT))
        bpic, bframe = (w, h, b''.join(rows)), f
        if a.vdp:
            import ctypes as C
            pr = c.lib.retro_get_memory_data(0x103); nr = c.lib.retro_get_memory_size(0x103)
            bregs = C.string_at(pr, nr)[:24] if pr else None
            pr = c.lib.retro_get_memory_data(retro.RETRO_MEMORY_SYSTEM_RAM)
            r = bytearray(C.string_at(pr, 0x10000)); r[0::2], r[1::2] = r[1::2], r[0::2]
            bram = bytes(r)
        break
    if seg > a.segment: break
del c
if not bpic: sys.exit('BlastEm never showed segment %d pass %d' % (a.segment, a.pass_))

# the native game, its picture log, the first frame showing the pass
log = tempfile.NamedTemporaryFile(suffix='.pic', delete=False).name
vd = tempfile.mkdtemp()
cmd = [os.environ.get('BIN', ROOT + '/build/aliensoldier'), '--headless', '--slowdown', 'off',
       '--frames', str(bframe + 200), '--rom', a.rom, '--input', a.script, '--input-by-pass', '--picture-log', log]
if a.hold: cmd += ['--hold', a.hold]
if a.hold_if: cmd += ['--hold-if', a.hold_if]
env = dict(os.environ)
if a.vdp: env['ALIENSOLDIER_VDPDUMP'] = '%s:%d:%d' % (vd, max(0, bframe - 20), bframe + 20)
subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env)
npic, nframe, seg, last = None, None, 0, -1
with open(log, 'rb') as fi:
    while True:
        hd = fi.read(16)
        if len(hd) < 16: break
        fr, ps, w, h = struct.unpack('<4I', hd)
        idx = fi.read(w * h * 3)
        if ps < last - 5: seg += 1
        last = ps
        if seg == a.segment and ps == a.pass_:
            npic, nframe = (w, h, idx.translate(NT)), fr
            break
os.unlink(log)
if not npic: sys.exit('the native game never showed segment %d pass %d' % (a.segment, a.pass_))

(w, h, ni), (bw, bh, bi) = npic, bpic
print('pass %d: native frame %d (%dx%d), BlastEm frame %d (%dx%d)' % (a.pass_, nframe, w, h, bframe, bw, bh))
png(os.path.join(a.out, '%d_native.png' % a.pass_), w, h, ni)
png(os.path.join(a.out, '%d_blastem.png' % a.pass_), bw, bh, bi)
if (w, h) != (bw, bh): sys.exit('sizes differ')
mask = bytearray(w * h * 3)
lines = 0
for y in range(h):
    cols = [x for x in range(w) if ni[(y * w + x) * 3:(y * w + x) * 3 + 3] != bi[(y * w + x) * 3:(y * w + x) * 3 + 3]]
    if not cols: continue
    lines += 1
    for x in cols: mask[(y * w + x) * 3:(y * w + x) * 3 + 3] = b'\x07\x07\x07'
    runs, s = [], cols[0]
    for i in range(1, len(cols) + 1):
        if i == len(cols) or cols[i] != cols[i - 1] + 1: runs.append((s, cols[i - 1])); s = cols[i] if i < len(cols) else 0
    print('  line %3d: %3d pixels, columns %s' % (y, len(cols), ' '.join('%d-%d' % r if r[0] != r[1] else '%d' % r[0] for r in runs[:8])))
png(os.path.join(a.out, '%d_mask.png' % a.pass_), w, h, bytes(mask))
print('%d lines differ' % lines)
if a.vdp and not os.path.exists(os.path.join(vd, '%06d.vdp' % nframe)):
    # the native frame is outside the window dumped, run it again with the window around it
    env['ALIENSOLDIER_VDPDUMP'] = '%s:%d:%d' % (vd, max(0, nframe - 2), nframe + 2)
    cmd[cmd.index('--frames') + 1] = str(nframe + 5)
    cmd[cmd.index('--picture-log') + 1] = os.devnull
    subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env)
if a.vdp:
    f = os.path.join(vd, '%06d.vdp' % nframe)
    if os.path.exists(f) and bregs:
        nregs = open(f, 'rb').read()[:24]
        d = ['reg %d native %02X blastem %02X' % (i, nregs[i], bregs[i]) for i in range(24) if nregs[i] != bregs[i]]
        print('VDP registers at the frame\'s end:', '; '.join(d) if d else 'the same')
    best = None                                         # (the 68k's stack, $FFFC00-$FFFEFF, apart, the native game keeps none)
    for fr in range(nframe - 2, nframe + 3):
        f = os.path.join(vd, '%06d.ram' % fr)
        if not os.path.exists(f): continue
        nram = open(f, 'rb').read()
        dw = [i for i in range(0, 0x10000, 2) if nram[i:i + 2] != bram[i:i + 2] and not 0xFC00 <= i < 0xFF00]
        if best is None or len(dw) < len(best[1]): best = (fr, dw, nram)
    if best:
        fr, dw, nram = best
        print('work RAM (but the stack), native frame %d: %d words differ' % (fr, len(dw)))
        for i in dw[:64]: print('  FF%04X native %04X blastem %04X' % (i, nram[i] << 8 | nram[i + 1], bram[i] << 8 | bram[i + 1]))
