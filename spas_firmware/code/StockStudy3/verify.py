from pathlib import Path
from cpu import *
import ctypes as c,sys,hashlib,random,re
base=Path(__file__).resolve().parent
if not __debug__:raise RuntimeError('Checks require asserts')
p=(base.parent/'input/P-Flash.bin').read_bytes()
sha=hashlib.sha256(p).hexdigest()
assert sha=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
dll=c.CDLL(sys.argv[1])
for name,args,out in [('edge_event',[c.c_void_p,c.c_uint16,c.c_uint16,c.c_uint8],None),('edge_spans',[c.c_void_p],None),('gap_width',[c.c_void_p],None),('wheel_filter',[c.c_uint16]*2,c.c_uint16),('search_wheel_receive',[c.c_void_p],c.c_int),
                      ('selection_step',[c.c_void_p],None),('mode_dispatch',[c.c_void_p],c.c_int),
                      ('search_candidates',[c.c_void_p]*2,None),('search_calibrate',[c.c_void_p]*2,None)]:
    fn=getattr(dll,name);fn.argtypes=args;fn.restype=out
rng=random.Random(1410)
def ptr(m):return (c.c_ubyte*len(m)).from_buffer(m)
def check(m,n,lo,hi,tag):
    if m[lo:hi]==n[lo:hi]:return
    diff=[(hex(a),m[a],n[a]) for a in range(lo,hi) if m[a]!=n[a]]
    raise ValueError((tag,diff[:10]))
def setup(m,n=0):
 pos=0xd24f+n*0x40a
 put(m,0x11f6,0x1800)
 m[0x1a34:0x1e3e]=p[pos:pos+0x40a]
 run(p,247,0xaa5a,m,stop={(247,0xab39)})
rules=b''.join(bytes.fromhex(a+b) for a,b in re.findall(r'\{0x(....),0x(....)\}',(base/'rules.h').read_text()))
assert rules==p[0x56fbd:0x570c5]
initial=[]
for j in range(9):
    m=fixture(p);setup(m,j)
    n=fixture(p)
    dll.search_calibrate(ptr(n),p[0xd24f+j*1034:0xd24f+(j+1)*1034])
    check(m,n,0x113c,0x116c,j);check(m,n,0xbb56,0xbb58,j)
    initial.append(m)
print('Calibration 9 OK, 264 rule bytes OK, input',sha)
for i in range(256):
    for k in range(16):
        m=fixture(p);m[0xac4c]=i;m[0x1377]=k&1;m[0x1370]=(k>>1)&1
        m[0xac5b]=((k>>2)&1)*128|31;m[0xac55]=(k>>3)*64
        m[0xac5a]=rng.randrange(256);m[0xbb60]=rng.randrange(256);m[0xbb58]=6
        n=m.copy()
        dll.selection_step(ptr(n))
        run(p,241,0x896e,m,stop={(241,0x8a1b)},hooks={(244,0xba93):0,(244,0xbe4b):0,(247,0xb7cd):0})
        check(m,n,0xac4b,0xac5c,(i,k));check(m,n,0xbb60,0xbb61,(i,k))
        assert m[0xac4b] not in (1,2)
        g=dll.mode_dispatch(ptr(n))
        run(p,241,0x8a1b,m,stop={(241,0x8a3d),(241,0x8abf)})
        assert g==m[0xbb58] and g in (2,0)
        check(m,n,0xac5b,0xac5c,(i,k))
for i in (1,2):
    m=fixture(p);m[0xac4b]=i
    assert dll.mode_dispatch(ptr(m))==-1
    assert run(p,241,0x8a1b,m,stop={(241,0x8aa1):0,(241,0x8a3d):0})[1]==0x8aa1
print('4096 mode steps and 2 exceptional selections OK')
for i in range(4095):
    for prev in (0,65535,rng.randrange(65536)):
        assert dll.wheel_filter(i,prev)==100*i//8
pairs=[(i,i) for i in range(4095)]+[(i,4095) for i in (0,1,4094,4095)]+[(4095,i) for i in (0,1,4094)]
pairs.extend((rng.randrange(4095),rng.randrange(4095)) for _ in range(512))
for l,r in pairs:
    m=fixture(p);put(m,0x2a7d,rng.randrange(65536));m[0x2a5f]=rng.randrange(2)
    m[0x3680:0x3683]=(l+(r<<12)).to_bytes(3,'little')
    n=m.copy()
    assert dll.search_wheel_receive(ptr(n))==int(max(l,r)!=4095)
    run(p,244,0xa7a9,m,hooks={(240,0xbc28):0})
    check(m,n,0x2a7d,0x2a7f,(l,r));check(m,n,0x2a5f,0x2a60,(l,r))
print('Wheel filter 12285 arithmetic,',len(pairs),'RX frames OK')

assert p[0x56fad:0x56fbd]==bytes.fromhex('00000202000002000000010300000000')
events=set()
for i in range(4096):
    m=fixture(p);r=0x1500;t=0x1700;start=i%3;count=1+(i//3)%3;index=(i//9)%count
    put(m,0x3658,200);put(m,t+26,199 if i%17==0 else 200)
    m[r]=1+i%2;m[r+0x8e]=int(i%19==0)
    m[r+106]=start;m[r+107]=count
    for k in range(3):
        a=r+1+35*((start+k)%3)
        m[a+24]=(1 if i%13 else 0) if k==index else rng.randrange(4)
        m[a+30]=rng.randrange(2);m[a+31]=rng.randrange(2)
    n=m.copy()
    dll.edge_event(ptr(n),r,t,index)
    run(p,243,0xa447,m,r,bytes((t>>8,t&255,index)))
    events.add((m[0x270b],m[0x270a]))
    check(m,n,r,r+0x90,i);check(m,n,0x270a,0x270c,i);check(m,n,0x2772,0x2773,i)
    q=bytearray(rng.randbytes(120));q[0]=1+i%2
    for a in (0x20,0x32,0x44,0x3d): q[a]=rng.randrange(2)
    q[0x11]=rng.randrange(1,4);q[0x4f]=rng.randrange(3)
    m[r:r+120]=q
    for pc,fn in [(0xa5c2,dll.edge_spans),(0xb719,dll.gap_width)]:
        fn(ptr(q));run(p,243,pc,m,r)
        assert m[r:r+120]==q,(i,pc,m[r:r+120].hex(),q.hex())
print('Edge stages 4096 each, class/event pairs',sorted(events))

ids=[set(),set()];nonzero=[0,0]
for i in range(2500):
    m=initial[i%9].copy()
    q=bytearray(rng.randbytes(120))
    q[0]=i%2+1
    put(q,19,rng.choice([3000,6000,8500,11000,14000]))
    for j in (21,23):
        put(q,j,rng.randrange(4700))
    for j in (25,43,61,79,97):
        q[j]=rng.randrange(3) if j!=79 else rng.choice([0,0,1,2])
        q[j+7]=1
        put(q,j+1,rng.choice([800,1001]))
        put(q,j+14,rng.randrange(2600))
    m[0x2a03]=rng.choice([0,2])
    put(m,0x2a08,rng.randrange(6000))
    m[0x1406:0x147e]=q
    n=m.copy()
    dll.search_candidates(ptr(n),bytes(q))
    run(p,244,0x8922,m,0x1406)
    tag=(i,q.hex(),m[0x1164:0x116c].hex(),n[0x1164:0x116c].hex())
    check(m,n,0x1164,0x116c,tag)
    check(m,n,0x293c,0x2a2c,tag)
    for k in range(2):
        ids[k].add(m[0x1164+k])
        nonzero[k]+=bool(m[0x29b4-120*k+18])
print('Search',ids,nonzero)
for j in range(63):
    mask=word(p,0x56fbd+4*j)
    for d in range(2):
        m=initial[0].copy()
        q=bytearray(120); q[0]=d+1
        put(q,0x13,7000)
        for i in range(3):
            a=25+18*i
            code=(mask>>(3*i))&7
            if code!=1:
                q[a]=2 if i==2 and code==4 else 1
                q[a+7]=1;put(q,a+1,1200 if code==4 else 900)
        ref=word(m,0x115c)+(word(m,0x1148) if mask&256 else word(m,0x1146) if mask&128 else 0)
        for i in range(2):
            v=(mask>>(9+i*3))&7
            put(q,21+2*i,ref+{1:0,2:710,4:-800}.get(v,0))
        m[0x1406:0x147e]=q
        n=m.copy()
        dll.search_candidates(ptr(n),bytes(q))
        run(p,244,0x8922,m,0x1406)
        check(m,n,0x1164,0x116c,('row',j,d));check(m,n,0x293c,0x2a2c,('row',j,d))
        ids[0].add(m[0x1164])
print('Targeted tests 126, missing rows',sorted(set(range(1,64))-ids[0]))

assert ids[0]==set(range(64)) and ids[1]==set(range(4))
assert events=={(0,0)}|{(a,b) for a in (1,2,3) for b in (0,1,3)}
assert p[0x570d1:0x570e1]==bytes.fromhex('00000000 3f800000 41000000 42c80000')
for i in range(2):
    n=fixture(p);n[0x1377]=i
    cycle=[];m=n.copy()
    for j in range(3):
        dll.selection_step(ptr(n))
        run(p,241,0x896e,m,stop={(241,0x8a1b)},hooks={(244,0xba93):0,(244,0xbe4b):0,(247,0xb7cd):0})
        run(p,241,0x8a1b,m,stop={(241,0x8a3d),(241,0x8abf)})
        cycle.append((n[0xac4c],n[0xac4b],dll.mode_dispatch(ptr(n))))
        assert cycle[-1]==(m[0xac4c],m[0xac4b],m[0xbb58])
    assert cycle==[(3,3+i,2),(4,4-i,2),(0,5,0)]
    print('Index, selection, group',cycle)
print('PASS. C11 selected-output comparisons against ROM subset + modeled runtime calls.')

