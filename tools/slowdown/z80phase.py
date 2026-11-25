#!/usr/bin/env python3
"""The Z80 sample player's phase, the native against BlastEm, frame by frame, its loop's $0134,
the first in each frame from the frame's start, and the nearest BlastEm one's offset. BlastEm, a
BLASTEM_HOOKS log with A7A (the frames' starts) and a BLASTEM_ZHOOKS log with 0134, the native
ALIENSOLDIER_Z80TRACE=FILE:FIRST:LAST. Frames are the native's, BlastEm's are 2 before.

    tools/slowdown/z80phase.py BLASTEM.hooks BLASTEM.zhooks NATIVE.z80 FIRST LAST"""
import struct,sys,collections
BH,BZ,NZ=sys.argv[1:4]; F0,F1=int(sys.argv[4]),int(sys.argv[5])
d=open(BH,'rb').read()
base={}
for i in range(0,len(d)-11,12):
    f,pc,c=struct.unpack_from('<3I',d,i)
    if pc==0xa7a: base.setdefault(f,c)
bz=collections.defaultdict(list)
d=open(BZ,'rb').read()
for i in range(0,len(d)-11,12):
    f,pc,c=struct.unpack_from('<3I',d,i)
    if pc&0xFFFF==0x134: bz[f].append(c)
nz=collections.defaultdict(list)
d=open(NZ,'rb').read()
for i in range(0,len(d)-11,12):
    f,t,pc=struct.unpack_from('<3I',d,i)
    if pc==0x134: nz[f].append(t)
# absolute, blastem c, native, frame start... use per-frame first 0x134 rel vint (blastem c-base, native t-788)
for nf in range(F0,F1):
    bf=nf-2
    if bf not in base: continue
    b=[c-base[bf] for c in bz[bf]]; n=[t-788 for t in nz[nf]]
    if not b or not n: print(nf,'b',len(b),'n',len(n)); continue
    # nearest pairing of first native event
    d0=min((x-n[0] for x in b),key=abs)
    print(nf,'nb %d nn %d first b %d n %d  delta(n-b nearest) %d'%(len(b),len(n),b[0],n[0],-d0))
