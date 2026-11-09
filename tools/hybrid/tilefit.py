#!/usr/bin/env python3
"""The tile decoder's cost model (src/jobs.c DecodeTile) mirrored in Python over the oracle's DecodeTile
records (tools/hybrid/capture.py --fn DecodeTile --no-calls), the model's cycles against each record's span, and
the error's correlation with each path event. The mirror starts each tile from a cleared buffer, where the
68k (and the C) see the last tile's pixels, the mark counts are approximate.

usage, tilefit.py TILES.cap
"""
import sys,struct,collections
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle import open_capture, Record, load_symbols
import numpy as np
syms=load_symbols(); names={v:k for k,v in syms.items()}
rom=open(os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'Alien Soldier (J) [!].bin'),'rb').read()
FRAME=896040
def span(t): return (t[1]-t[0])+(t[3]-t[2])*FRAME
def rd16(src): return int.from_bytes(rom[src:src+2],'big') if src<len(rom) else 0
class Bits:
    def __init__(s,src,buf,left): s.src=src; s.buf=buf; s.left=left
    def next_word(s):
        w=rd16(s.src); s.src+=2; return w
    def read_bits(s,n,rotate):
        if s.left>n:
            v=s.buf>>(16-n); s.buf=((s.buf<<n)|(v if rotate else 0))&0xFFFF; s.left-=n; return v
        if s.left==n:
            v=s.buf>>(16-n); s.buf=s.next_word(); s.left=16; return v
        k=s.left; rest=n-k; w=s.next_word()
        v=((s.buf>>(16-k))<<rest)|(w>>(16-rest)); s.buf=(w<<rest)&0xFFFF; s.left=16-rest; return v
    def read2(s):
        if s.left!=1: return s.read_bits(2,1)
        old=s.buf>>15; w=s.next_word(); s.buf=((w<<1)|old)&0xFFFF; s.left=15; return (old<<1)|(w>>15)
    def read_bit(s):
        bit=s.buf>>15; s.left-=1
        if s.left: s.buf=(s.buf<<1)&0xFFFF
        else: s.buf=s.next_word(); s.left=16
        return bit
def decode(src,buf,left):
    """the C's charges, and the event counts"""
    b=Bits(src,buf,left); ev=collections.Counter(); px=0; pix=[0]*64; cyc=228
    while px<64:
        ev['head_gt5' if b.left>5 else 'head_eq5' if b.left==5 else 'head_lt5']+=1
        cyc+= 34 if b.left>5 else 68 if b.left==5 else 100
        c=b.read_bits(5,1)&0x1F; fill=c>>1; pix[px]=fill; px+=1
        if c&1:
            cyc+=58; ev['flag']+=1; at=0
            while True:
                ev['mark_gt2' if b.left>2 else 'mark_eq2' if b.left==2 else 'mark_lt2']+=1
                cyc+= 28 if b.left>2 else 62 if b.left==2 else 66
                step=b.read2()
                if step: cyc+=56; ev['step']+=1; at+=(step+6)*2
                else:
                    ev['zero_a']+=1; cyc+=18+4+(10 if b.left>1 else 36)+4
                    if not b.read_bit(): cyc+=10; ev['zero_bit0']+=1; break
                    ev['zero_bit1']+=1; cyc+=12+4+(10 if b.left>1 else 36)+4
                    far=b.read_bit(); ev['far' if far else 'near']+=1; cyc+= 42 if far else 44; at+=20 if far else 12
                i=px+at//2-1
                if 0<=i<64: pix[i]=fill|0x8000
        else: cyc+=62; ev['noflag']+=1
        cyc+=8
        n=0; length=1
        while True:
            n+=1; length<<=1
            last=b.left==1; ev['gamma_last' if last else 'gamma_mid']+=1
            cyc+= 32 if last else 26
            bit=b.read_bit()
            cyc+= (30 if bit else 28) if last else (10 if bit else 8)
            if not bit: break
        ev['len_gt' if b.left>n else 'len_eq' if b.left==n else 'len_lt']+=1; ev['len_n']+=n
        cyc+=(38 if b.left>n else 68 if b.left==n else 98)+2*n
        length+=b.read_bits(n,0)
        cyc+=8
        if length>=3:
            cyc+=12; ev['fill_long']+=1
            for k in range(length-2):
                if px>=64: break
                p=pix[px]
                if p&0x8000: ev['px_mark']+=1; cyc+=46; fill=(fill&0xFF00)|(p&0xFF)
                else: ev['px_plain']+=1; cyc+=36
                pix[px]=fill; px+=1
            cyc+=4
        else: cyc+=10; ev['fill_short']+=1
        ev['loop_more' if px<64 else 'loop_end']+=1; cyc+= 16 if px<64 else 18
    return cyc,ev
rows=[]
with open_capture(sys.argv[1]) as f: data=f.read()
o=0
while o+24<=len(data):
    size=struct.unpack_from('<6I',data,o)[1]; r=Record(data[o:o+size]); o+=size
    if r.time and names.get(r.pc)=='DecodeTile' and not r.interrupted:
        a1=r.regs_in['a1']&0xFFFFFF; buf=r.ram_in[0xF732]<<8|r.ram_in[0xF733]; left=r.ram_in[0xF730]<<8|r.ram_in[0xF731]
        cyc,ev=decode(a1,buf,left)
        rows.append((span(r.time)/7, cyc, ev))
d=np.array([o_-m for o_,m,ev in rows])
print(len(rows),'tiles; oracle-model cycles: median %.1f mean %.1f min %.0f max %.0f'%(np.median(d),d.mean(),d.min(),d.max()))
EV=sorted({k for _,_,ev in rows for k in ev})
for k in EV:
    x=np.array([ev.get(k,0) for _,_,ev in rows],float)
    if x.std()>0: print('%-11s corr %+.2f  slope %+.1f cycles per event'%(k,np.corrcoef(x,d)[0,1],np.polyfit(x,d,1)[0]))
