#!/usr/bin/env python3
"""Work RAM of the native game against the oracle's, frame by frame.

The native side, a directory of ALIENSOLDIER_RAMDUMP=DIR dumps (work RAM as each vertical blank
interrupt is entered, DIR/FRAME.ram). The oracle side, a VBlank capture (tools/hybrid/capture.py
--fn VBlank, --no-calls is enough), whose records hold the RAM at each entry. Prints the frames
that differ (the differing bytes, named, grouped in runs), the 68k's stack ($FE00-$FEFF) left out,
and any address ranges given as hex LO-HI (the decoders' buffers, B400-B47F F730-F733, when only
the game's state matters).

usage, ramdiff.py VBLANK.cap DUMPDIR FIRST LAST MAXSHOWN [LO-HI ...]
Example (rush0), ALIENSOLDIER_RAMDUMP=out/cycles/ramn build/aliensoldier --headless --frames 1100
  --input out/scripts/rush0.txt --hold FFA216=0200 --hold-if FFA284=0074:FFA204=0000
  python3 tools/hybrid/ramdiff.py out/cycles/vb_rush0_early.cap out/cycles/ramn 45 1100 12 B400-B47F F730-F733
"""
import os, struct, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle import open_capture, Record
names={}
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
for l in open(os.path.join(ROOT, 'src', 'symbols_gen.h')):
    l=l.strip()
    if l.startswith('{ 0x') and 'u, "v_' in l:
        a=int(l[4:8],16); names[a]=l.split('"')[1]
def nm(a):
    for k in range(a,a-0x600,-1):
        if k in names: return '%s+%X'%(names[k],a-k) if a!=k else names[k]
    return '%04X'%a
cap,d,lo,hi,maxshow=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5])
excl=[tuple(int(x,16) for x in r.split('-')) for r in sys.argv[6:]]   # address ranges left out (hex LO-HI)
with open_capture(cap) as f: data=f.read()
o=0; shown=0; same=[]; seen=0
while o+24<=len(data) and shown<maxshow:
    size=struct.unpack_from('<6I',data,o)[1]; r=Record(data[o:o+size]); o+=size
    fr=r.time[2] if r.time else r.frame
    if fr<lo or fr>hi: continue
    p='%s/%06d.ram'%(d,fr)
    if not os.path.exists(p): continue
    seen+=1
    nat=np.frombuffer(open(p,'rb').read(),dtype=np.uint8); ora=np.frombuffer(bytes(r.ram_in),dtype=np.uint8)
    dd=np.array(nat!=ora); dd[0xFE00:0xFF00]=False   # the 68k's stack
    for a,b in excl: dd[a:b+1]=False
    diff=np.nonzero(dd)[0].tolist()
    if not diff:
        same.append(fr); continue
    shown+=1
    runs=[]
    for a in diff:
        if runs and a-runs[-1][1]<=2: runs[-1][1]=a
        else: runs.append([a,a])
    print('frame',fr,'differing bytes',len(diff),'in',len(runs),'runs:',' '.join('%s%s'%(nm(a),'' if a==b else '..%X'%b) for a,b in runs[:14]), flush=True)
print('records compared:',seen,'the same:',len(same), same[:12], '...' if len(same)>12 else '')
