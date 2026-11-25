#!/usr/bin/env python3
"""SoundYm1/SoundYm2's hold of the Z80's bus, call by call, BlastEm against the native, by part
the request to the flag's read, the flag's read to the address's write (the YM2612's polls), the
address's write to the data's, the data's write to the release, and request to release. BlastEm
a BLASTEM_HOOKS log (tools/patches/blastem-hooks.sh) with 835D2,835E4,835FA,835FE,83608,8360C,
8363A,8364C,83662,83666,83670,83674, the native, ALIENSOLDIER_BUSTRACE=FILE:FIRST:LAST. Frames
are BlastEm's, the native's are 2 on. Calls are paired in order in frames with as many on both.
The native logs the address's write at the move.b's end and the release at its move.w's start,
BlastEm at the instructions' starts, the parts' offsets (+91, -91) cancel in request to release.

    tools/slowdown/holdseg.py BLASTEM.hooks NATIVE.bus FIRST LAST"""
import struct,sys,statistics,collections
B13,NB,F0,F1=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
d=open(B13,'rb').read()
hits=collections.defaultdict(list)
for i in range(0,len(d)-11,12):
    f,pc,c=struct.unpack_from('<3I',d,i)
    if pc&0xF0000000: continue
    hits[f].append((pc,c))
def bcalls(f):
    out=[];cur={}
    for pc,c in hits.get(f,[]):
        if pc in (0x835D2,0x8363A): cur={'req':c}
        elif pc in (0x835E4,0x8364C): cur['flag']=c
        elif pc in (0x835FA,0x83662): cur.setdefault('poll',c); cur['np']=cur.get('np',0)+1
        elif pc in (0x835FE,0x83666): cur['aw']=c
        elif pc in (0x83608,0x83670): cur['dw']=c
        elif pc in (0x8360C,0x83674) and 'req' in cur: cur['rel']=c; out.append(cur); cur={}
    return out
d=open(NB,'rb').read()
ev=collections.defaultdict(list)
for i in range(0,len(d)-11,12):
    f,t,c=struct.unpack_from('<3I',d,i); ev[f].append((t,c))
def ncalls(f):
    e=ev.get(f,[]); out=[]
    for i,(t,c) in enumerate(e):
        if c in (0x40A04001,0x40A04003):
            j=i+1
            while j<len(e) and e[j][1]!=0x40A11100: j+=1
            if j>=len(e): continue
            k=i-1
            while k>=0 and e[k][1] not in (0x40A04000,0x40A04002): k-=1
            fl=k
            while fl>=0 and e[fl][1]!=0x80A01F2A: fl-=1
            r=fl
            while r>=1 and not (e[r][1]==0x40A11100 and e[r-1][1]!=0x80A11100 ): r-=1
            # r, lone write before the bset pair
            out.append({'req':e[r][0],'flag':e[fl][0],'aw':e[k][0],'dw':t,'rel':e[j][0]})
    return out
segs=['req-flag','flag-aw','aw-dw','dw-rel','req-rel']
def seg(x):
    return [x['flag']-x['req'],x['aw']-x['flag'],x['dw']-x['aw'],x['rel']-x['dw'],x['rel']-x['req']]
B=[];N=[];P=[]
for bf in range(F0,F1):
    b=bcalls(bf); n=ncalls(bf+2)
    if len(b)==len(n):
        for x,y in zip(b,n): P.append((seg(x),seg(y)))
print('paired calls',len(P))
for i,s in enumerate(segs):
    bb=[p[0][i] for p in P]; nn=[p[1][i] for p in P]; dd=[q-p for p,q in zip(bb,nn)]
    print('%-9s blastem mean %7.1f  native mean %7.1f  diff mean %6.1f median %5d  top b %s n %s'%(s,statistics.mean(bb),statistics.mean(nn),statistics.mean(dd),statistics.median(dd),
      collections.Counter(bb).most_common(4),collections.Counter(nn).most_common(4)))
