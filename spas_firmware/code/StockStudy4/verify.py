from cpu import *
from pathlib import Path
import ctypes as c, sys,hashlib,random
base=Path(__file__).resolve().parent
if not __debug__:raise ValueError("Expected asserts enabled")
p=(base.parent/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
rng=random.Random(4904)
lib=c.CDLL(sys.argv[1])
P=c.c_void_p
for name,types,out in [('odo_init',[P,P,c.c_uint],c.c_int),('odo_receive',[P],None),
    ('odo_delta',[c.c_uint]*2,c.c_uint),('odo_buffer',[P,c.c_int],None),
    ('odo_motion',[P,c.c_ubyte,c.c_uint16],c.c_int),('odo_pose',[P,P,P,c.c_ubyte],None)]:
    f=getattr(lib,name);f.argtypes=types;f.restype=out
def ptr(m):return (c.c_ubyte*len(m)).from_buffer(m)
def eq(m,n,lo,hi,tag):
    if m[lo:hi]!=n[lo:hi]:
        a=next(i for i in range(lo,hi) if m[i]!=n[i])
        raise ValueError((tag,hex(a),m[a:a+8].hex(),n[a:a+8].hex()))
def setup(j=0):
 m=fixture(p);pos=0xd24f+j*0x40a;put(m,0x11f6,0x1800);m[0x1a34:0x1e3e]=p[pos:pos+0x40a]
 run(p,242,0x8000,m,hooks={(224,0x92d4):1})
 run(p,248,0xb44d,m,stop={(248,0xb4a4)})
 run(p,243,0x9aef,m,SP+2)
 run(p,243,0x9b44,m)
 return m
def chk(m,n,t):
    for l,h in [(0xac65,0xae83),(0x26f4,0x26fa),(0x34b0,0x34f6)]:eq(m,n,l,h,t)
for j in range(9):
    m=setup(j);n=fixture(p)
    assert lib.odo_init(ptr(n),p,j)
    chk(m,n,j)
    eq(m,n,0xac61,0xac65,j)
print("Calibration: 9 records OK")
assert word(p,0x57dd8+5*2)==0x4b1<<5
assert p[0x57df4+5]==8 and word(p,0x57e02+5*2)==0x36b3
assert p[0x57e56+5*4:0x57e56+6*4]==bytes.fromhex('a9f2f400')
print('RX table index 5: 4B1 8 36B3 F4:A9F2 OK')
from encode import assemble
total=0
for bank,pc,name,b in assemble():
    a=off(bank,pc)
    assert b==p[a:a+len(b)],name
    print(f"{bank:02X}:{pc:04X} {name} {len(b)} bytes OK")
    total+=len(b)
print(f"Re-encoded: {total} bytes OK")
m=fixture(p)
for prev in range(255):
    for cur in range(255):
        assert lib.odo_delta(cur,prev)==(run(p,248,0xb22d,m,cur,args=bytes([0,prev]))&255)
print('Delta 65025 OK')
for i in range(512):
    m=fixture(p)
    v=rng.randbytes(7);m[0x36b3:0x36bb]=v+bytes([(sum(v)+(i%5==0))&255])
    put(m,0x44,i*127)
    n=m.copy()
    run(p,244,0xa9f2,m,hooks={(240,0xbc28):0})
    lib.odo_receive(ptr(n))
    eq(m,n,0x2a49,0x2a70,i)
print("RX 512 OK")
for i in range(600):
    m=setup(i%9);n=m.copy()
    q=bytearray(rng.randbytes(15));m[0x3000:0x300f]=q
    for a in [0xad85,0xac85]:
        m[a:a+4]=n[a:a+4]=rng.randrange(2**32).to_bytes(4,'big')
    run(p,243,0x97d8,m,0x3000,args=b'\0')
    lib.odo_pose(ptr(n),p,ptr(q),0)
    assert q==m[0x3000:0x300f],(i,m[0x3000:0x300f].hex(),q.hex())
print('Pose 600 OK')
states=set()
for trial in range(24):
    m=setup(trial%9);m[0x130e]=8;put(m,0x130f,8192)
    q=bytearray(15)
    n=m.copy()
    for i in range(45):
        l,r=rng.randrange(6),rng.randrange(6)
        if trial%4==0:l=r=1
        sign=-1 if trial%3==0 or (trial%3==1 and i>=23) else 1
        if i>23 and trial%2==0:l=r=0
        j=m[0x26f9]
        for st in (m,n):
            if trial==2 and i==6:put(st,0xac6f,50)
            st[0x2a63]=(i*4)&255;st[0xbb38]=sign&255;st[0xbb43]=2
            for k,v in enumerate([l,r,l,r]):
                put(st,0x2a6e -2*k,(word(st,0xbb65+2*k)+v)%255)
            st[0x26f4]=1;st[0x26f5]=1;put(st,0xadd7,i*4)
            put(st,0xadf7,(i*132-2650) if trial%5 else 0)
        t=(trial,i,l,r,j,m[0xac83]);states.add(m[0xac83])
        run(p,248,0xb530,m,stop={(248,0xb5d4)})
        lib.odo_buffer(ptr(n),sign)
        eq(m,n,0xbb65,0xbb6d,t);chk(m,n,t)
        run(p,243,0x97bd,m,j,args=(i*4).to_bytes(2,'big'))
        assert lib.odo_motion(ptr(n),j,i*4)
        chk(m,n,t)
        run(p,243,0x97d8,m,0x3000,args=bytes([j]))
        lib.odo_pose(ptr(n),p,ptr(q),j)
        assert q==m[0x3000:0x300f],(t,m[0x3000:0x300f].hex(),q.hex())
print('1080 sequences/steps, states:',states)

for size in [1,2]:
    m=setup();m[0x130e]=8;put(m,0x130f,8192)
    q=bytearray(15);n=m.copy()
    print("Gain",m[0xae6b:0xae7f].hex())
    for i in range(94//size):
        j=i%16
        for st in (m,n):
            st[0xae1b+j]=1
            st[0xae4b+j]=st[0xae5b+j]=size
        run(p,243,0x97bd,m,j,args=bytes([0,i]))
        assert lib.odo_motion(ptr(n),j,i)
        chk(m,n,i)
        run(p,243,0x97d8,m,0x3000,args=bytes([j]))
        lib.odo_pose(ptr(n),p,ptr(q),j)
        assert q==m[0x3000:0x300f]
        if i in [0,94//size-1]:
            print(size,i+1,q.hex(),[word(q,k)+word(q,k+8)/65536 for k in [0,2,4]])

rng=random.Random(4904)
for i in range(1500):
    m=setup(i%9)
    m[0x130e]=8;put(m,0x130f,8192)
    j=i%16
    m[0x26f4]=m[0x26f5]=10
    for k in range(10):
        put(m,0xadd7+2*k,(i+k*4)&255); put(m,0xadf7+2*k,rng.randrange(-9800,9800))
    m[0xac83]=i%5;m[0xae18]=rng.randrange(2)
    m[0xae1b+j]=4;m[0xae1b+(j+8)%16]=4
    put(m,0xac6f,rng.randrange(-55,56))
    put(m,0xac7d,rng.randrange(25))
    put(m,0xac7b,rng.choice([0,1,8,9,10,11,16,17,18,50]))
    m[0xac79]=rng.randrange(256);m[0xac7a]=rng.randrange(256)
    sign=(-1,1)[i%2]
    l,r=sign*rng.randrange(12),sign*rng.randrange(12)
    m[0xae4b+j]=r&255;m[0xae5b+j]=l&255
    t=(i+rng.randrange(40))%256
    n=m.copy()
    run(p,243,0x97bd,m,j,args=t.to_bytes(2,'big'))
    assert lib.odo_motion(ptr(n),j,t)
    chk(m,n,(i,t,l,r))
print("Motion mixed 1500 OK")
m=setup();m[0x130e]=8;put(m,0x130f,8192)
q=bytearray(15);n=m.copy()
for i in range(310):
    j=i%16
    for st in (m,n):
        v=bytes([i%255,i%255,i%255,(i+i//9)%255,0,0,0])
        st[0x36b3:0x36bb]=v+bytes([sum(v)&255])
        put(st,0x44,(i*4%256)*256);st[0xbb43]=2;st[0xbb38]=1
    run(p,244,0xa9f2,m,hooks={(240,0xbc28):0})
    lib.odo_receive(ptr(n))
    eq(m,n,0x2a49,0x2a70,i)
    run(p,248,0xb530,m,stop={(248,0xb5d4)})
    lib.odo_buffer(ptr(n),1)
    run(p,243,0x97bd,m,j,args=bytes([0,i*4%256]))
    assert lib.odo_motion(ptr(n),j,i*4%256)
    eq(m,n,0xbb65,0xbb6d,i);chk(m,n,i)
    run(p,243,0x97d8,m,0x3000,args=bytes([j]))
    lib.odo_pose(ptr(n),p,ptr(q),j)
    assert q==m[0x3000:0x300f]
print("310 chained RX -> ring -> motion -> pose incl. wrap OK",q.hex())

