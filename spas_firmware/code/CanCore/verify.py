"""Differential test runner. No device/serial dependencies."""
from pathlib import Path
import hashlib,ctypes as C,sys,random
from collections import Counter
from cpu import run,off,put,word
from encode import assemble
if not __debug__:raise RuntimeError("enable assertions")
here=Path(__file__).resolve().parent
p=(here.parent/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
regions=assemble()
for g,a,k,block in regions:
    j=off(g,a)
    assert block==p[j:j+len(block)],k
print('ROM mnemonic reassembly',len(regions),'blocks',sum(len(r[-1]) for r in regions),'bytes')
lib=C.CDLL(sys.argv[1]);core=lib.spas_core
buf=C.c_ubyte*65536
log=C.c_uint16*8
core.argtypes=[buf,C.c_size_t,C.c_uint,C.c_uint,C.c_ubyte,log]
core.restype=C.c_int
rng=random.Random(0xC483)
counts=Counter()
def seed():
    m=bytearray(rng.randbytes(16384))+bytearray(49152)
    m[0x4000:0x8000]=p[0x54000:0x58000];m[0xc000:]=p[0x5c000:]
    return m
def check(m,pc,arg=0,accept=1,expect=None):
    pre=m[:];ref=m[:];events=[];t=log()
    result=core(buf.from_buffer(m),len(m),pc,arg,accept,t)
    try:
        g={0x9e88:244,0xa623:244,0x9333:249}.get(pc,255 if pc>=49152 else 253)
        if pc==0x9333:
            ref[0x3fe3:0x3fe8]=bytes([arg,106,168,107,40])
        d=run(p,g,pc,ref,d=0x16e3 if pc==0x9333 else arg,sp=0x3fe0,
              accept=accept,events=events,sample=arg)
        assert ref[:0x3f00]==m[:0x3f00] and ref[0x4000:]==m[0x4000:],[
            '%04x:%02x->rom=%02x C=%02x'%(j,pre[j],ref[j],m[j]) for j in range(65536)
            if not 0x3f00<=j<0x4000 and ref[j]!=m[j]][:15]
        assert events==[v for v in t if v],(events,list(t))
        if pc in (0x4514,0x4a47,0x4a43,0xa623):assert result==d&255,(result,d)
        if pc in (0xcfc3,0xcfd5):assert result==d
        if expect!=None:assert result==expect,(result,expect)
        assert result!=-1
    except Exception:
        print('FAIL',hex(pc),arg,accept,'id',hex(word(pre,352)>>5),'dlc',pre[364],'phase',pre[4144],'events',events,'C',list(t),counts)
        raise
    counts['%04X'%pc]+=1
    return result

for flag in range(8):
    m=seed();put(m,0x3714,flag%3);m[0x141]&=253
    check(m,0x41f9);check(m,0x422c);check(m,0x4445)
    assert m[0x3716]==5 and word(m,0x3728)==65535
for flags in range(256):
    m=seed();m[0x144]=flags;m[0x351f]=3 if flags%2 else 4
    check(m,0x4227)
for i in range(14):
    for dlc in range(16):
        for case in range(8):
            m=seed();put(m,352,word(m,0x7dd8+i*2)|[0,0,0,0,0,0,8,16][case])
            m[364]=0xa0+dlc;m[0x136a]=case&1;m[0x1371]=(case>>1)&1
            if case==1:m[356:364]=bytes(8)
            if case==2:m[356:364]=bytes([255])*8
            if i in (5,9) and case in (2,3,4):m[363]=sum(m[356:363])&255
            if i==10 and case in (2,3,4):
                m[363]=0
                for v in m[356:363]:m[363]^=v
            ok=case<6 and dlc>=m[0x7df4+i] and (i>=2 or case&1)
            check(m,0x4207,accept=case&1,expect=i+1 if ok else 0)
for ident in range(2048):
    m=seed();put(m,352,ident<<5);m[364]=8
    check(m,0x4711)
for i in range(11):
    for k in range(32):
        m=seed();m[0x3716]=k&1;m[0x3717]=(k>>1&1)*5
        m[0x146]=k>>1&2
        put(m,0x3714,k>>3&1);put(m,0x3728,65535 if k&16 else i)
        check(m,0x4514,i);check(m,0x44b3,i)
for bits in range(2048):
    m=seed();put(m,0x3718,bits);m[0x3716]=1
    put(m,0x3714,bits&1);m[0x3519]=bits%3
    box=1+bits%2;put(m,0x3726+box*2,bits%11)
    check(m,0x4872,box)
    assert word(m,0x3726+box*2)==(bits.bit_length()-1)&65535
for flags in range(8):
    for idx in (65534,65535,0,10):
        m=seed();m[0x146]=flags;m[0x147]=7
        put(m,0x3728,idx);put(m,0x372a,idx);put(m,0x3718,0x401)
        check(m,0x420e)
m=seed();check(m,0x4445);m[0x146]=6
for i in (0,9,9,10,2):check(m,0x4514,i,expect=1)
assert word(m,0x3718)==0x604
m[0x36d4:0x36dc]=bytes(range(8))
for i in (10,9,2,None):
    m[0x146]=6;check(m,0x420e)
    if i!=None:
        assert word(m,0x170)==word(m,0x7d54+2*i) and m[380]==8
        src=word(m,0x7d75+2*i)
        assert m[372:380]==m[src:src+8]
    else:assert word(m,0x3728)==65535
for pc in (0xcfc3,0xcfd5):
    for bit in (0,64):
        m=seed();m[0x7c36]^=bit;check(m,pc)
for phase in range(256):
    for variant in range(5):
        m=seed();m[8]|=1;m[0x1030]=phase
        put(m,0x359a,0 if not variant else 0x2321)
        m[0x3580]=variant-1 if variant else 0
        put(m,0x357e,0x1761);put(m,0x357a,0x2800);m[0x1836]=0
        check(m,0xc000)
for it in range(512):
    m=seed();m[8]|=1;m[0x1030]=1;m[0x1836]=3
    put(m,0x359a,0);put(m,0x357a,0x2800);put(m,0x357c,0x2800)
    put(m,0x357e,0x1761);put(m,0x3572,0x2900);put(m,0x3574,0x2980)
    m[0x1026]=it%3;m[0x15c6]=it&1
    m[0x1761]=64 if it&2 else 128
    for k in (9,10,13,14):m[0x2800+k]=rng.choice([255,0,1,2,3,4,5])
    for k in range(32):m[0x2980+k]=k%10
    for k in range(16):
        for j in range(it%4):put(m,0x2800+18*k+4-2*j,0)
    check(m,0xc000)
for i in range(256):
    m=seed();m[0x144]=i;m[0x141]=0
    check(m,0x4a47)
    m[0x141]=i&3;check(m,0x4a47)
    check(m,0x4a13,i);check(m,0x4a2b,255-i);check(m,0x4a43)
    check(m,0x49fb);check(m,0x49e7)
    check(m,0x9333,i)
    for mode in [0,4]:
        for busy in [False,True]:
            m=seed();m[0x1332]=mode;m[0x1333]=i;m[0x2a8d]=i
            m[0x3716]=1;m[0x3717]=0;m[0x146]=6
            put(m,0x3728,0 if busy else 65535)
            check(m,0x9e88,rng.randrange(65536),expect=1)
            assert m[0x2a8d]==(i+1)&255 and m[0x36db]==sum(m[0x36d4:0x36db])&255
            if not busy:assert m[372:380]==m[0x36d4:0x36dc]
            check(m,0xa623)
            m[0x3717]=1;check(m,0x9e88,0xffff,expect=2)
for i in range(256):
    m=seed();m[8]|=1;put(m,0x359a,0);m[0x1030]=6
    put(m,0x357e,0x1761);m[0x102b]=i
    if i==0:m[8]&=254
    check(m,0xc000)
print('PASS',sum(counts.values()),'C vs ROM snapshot comparisons, counts by PC',dict(counts))

router=lib.spas_echo_route
rows=(C.c_ubyte*11)*6
router.argtypes=[buf,C.c_size_t,C.c_uint,C.c_ubyte,rows]
hits=Counter()
for i in range(672):
    record=i%3;kind=(i//3)%7;option=(i//21)%8
    m=seed();start=0x1761+71*record;m[start]=kind
    if i%2:
        a=0x16ec+18*kind
        m[a:a+8]=bytes([0,15,3,6,16,31,19,25])
        put(m,start+3,65535)
    if i%5==0:put(m,0x1fdd,0)
    if i%7==0:m[0x16a9:0x16cd]=bytes(36)
    ref=m[:];ref[0x3fe3]=option;events=[];table=rows()
    run(p,229,0x89c2,ref,d=record,sp=0x3fe0,events=events)
    count=router(buf.from_buffer(m),len(m),record,option,table)
    assert count==len(events) and [bytes(table[j]) for j in range(count)]==events,(i,events,[bytes(row) for row in table])
    assert m[:0x3f00]==ref[:0x3f00] and m[0x4000:]==ref[0x4000:],(i,[(hex(j),ref[j],m[j]) for j in range(0x3f00) if ref[j]!=m[j]][:8])
    hits.update(row[:2].hex() for row in events)
assert len(hits)==6
print('PASS 672 E5:89C2 echo router snapshots; calls and arguments',dict(hits))
