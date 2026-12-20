"""Independent ROM execution vs compiled boot.c. No device I/O."""
import ctypes as c, hashlib, random, sys
from pathlib import Path
from cpu import run,word,put,off
from encode import assemble
if not __debug__:raise RuntimeError('Enable assertions')
here=Path(__file__).resolve().parent
p=(here.parent/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
lib=c.CDLL(sys.argv[1])
ptr=c.c_void_p
U,W,B=c.c_uint,c.c_uint16,c.c_uint8
def bind(name,rt,*args):
    f=getattr(lib,'boot_'+name);f.argtypes=args;f.restype=rt
    return f
fixture=bind('fixture',c.c_int,ptr,c.c_size_t,ptr,c.c_size_t)
reset=bind('reset',W,ptr)
route=bind('route',W,ptr,B,B)
app=bind('application',U,ptr,ptr,W)
vector=bind('vector',W,ptr,U)
can=bind('can_entry',W,ptr,U,ptr)
init=bind('init_calls',U,ptr,B,ptr)
timer=bind('timer_start',None,ptr,W)
poll=bind('poll',U,ptr,W)
jobs=bind('jobs',U,ptr,U,ptr)
scan=bind('scan',c.c_int,ptr,ptr,c.c_size_t)
def buf(m):return (B*len(m)).from_buffer(m)
def same(a,b,lo,hi):
    if a[lo:hi]!=b[lo:hi]:
        i=next(i for i in range(lo,hi) if a[i]!=b[i])
        raise ValueError(f'RAM {i:04X}: CPU {a[i]:02x}, C {b[i]:02x}')
seen=set()
for pg,pc,name,raw in assemble():
    i=off(pg,pc)
    assert p[i:i+len(raw)]==raw,name
    assert seen.isdisjoint(range(i,i+len(raw)))
    seen.update(range(i,i+len(raw)))
print(len(assemble()),'blocks, reassembled bytes',len(seen))
rng=random.Random(0xC483)
base=bytearray(rng.randbytes(65536))
assert not fixture(buf(base),65535,p,len(p))
assert fixture(buf(base),len(base),p,len(p))
assert base[0x4000:0x8000]==p[0x54000:0x58000] and base[0xc000:]==p[0x5c000:]
m=base[:];n=m[:]
dest,_,_,sp=run(p,255,word(m,0xfffe),m)
assert dest==reset(buf(n))==0xe83b and sp==0x3fff
same(m,n,0,0x3fe0)
for status in (0,64,255):
    for tag in (0,0xa5a5,0xa500):
        for decision in (0,1,255):
            m=base[:];m[0x37]=status;put(m,0x1000,tag);n=m[:]
            _,value,_,_=run(p,254,0x8953,m)
            dest,_,_,_=run(p,255,0xe83b,m,stop={0xe870},returns={0xfe8953:value,0xfe8bf2:decision})
            assert route(buf(n),status,decision)==dest
            same(m,n,0x1000,0x1005);same(m,n,0x21ee,0x21ef);same(m,n,0x2283,0x2284)
print('reset copy and 27 entry decisions OK')
for fault in [0x3ffe,0x3102,0x1100,0x100e,0]:
    m=base[:];m[0x37]=8;n=m[:]
    extra=bytearray(58);other=bytearray(58)
    dest,_,calls,sp=run(p,255,0xcdd1,m,extra=extra,inject=fault)
    assert dest==0xd017 and sp==0x4000 and calls.count(0x418d)==48
    assert app(buf(n),buf(other),fault)==48
    same(m,n,0,0x3ff0)
    assert extra==other==p[0x553fb:0x55435]
    assert m[0x1006]==(255 if fault else 0)
    assert run(p,255,0xd017,m)[2]==[0xf98d04]
print('application initialization, 48 blocks, four simulated RAM errors OK')
for i in range(16,256,2):
    stub=word(base,0xff00+i)
    expected=run(p,255,stub,base)[0] if i<248 else stub
    assert vector(buf(base),i)==expected,(i,expected)
for i in (0,15,17,249,256,65535):assert not vector(buf(base),i)
for i in range(0xb0,0xb8,2):
    for a in range(8):
        for b in range(8):
            m=base[:];m[0x146]=a;m[0x147]=b
            arg=B();target=can(buf(m),i,c.byref(arg))
            def capture():
                return run(p,253,vector(buf(m),i),m,stop={0x421d,0x4209,0x4222,0x4227})
            _,v,handlers,_=run(p,253,vector(buf(m),i),m)
            assert handlers==[(253<<16)|target]
            if i in (0xb0,0xb2):assert capture()[1]&255==arg.value
print('116 dispatch stubs, 4 direct entries and 256 CAN wrapper cases OK')
out=(U*32)()
for sig in [0,0xc3a5]:
    for tag in [0,0x82e1,0x281e,0xc814]:
        for diag in [0,2,255]:
            m=base[:];put(m,0x100a,sig);put(m,0x100c,tag);n=m[:]
            _,_,events,_=run(p,249,0x8f0f,m,returns={0xf0bd6a:diag})
            assert out[:init(buf(n),diag,out)]==events
            same(m,n,0x100a,0x100e);same(m,n,0x3559,0x355c)
print('24 init-chain call orders OK')
for slot in range(21):
    if slot==19:continue
    entry=0x8fc4 if slot==20 else word(base,0x7c45+4*slot)
    events=run(p,249,entry,base[:])[2]
    assert out[:jobs(buf(base),slot,out)]==events
slots=set()
for i in range(5000):
    if i%50==0:
        m=base[:];m[0x1006]=i%3
        m[0x3550:0x3557]=bytes([rng.randrange(4)]+[rng.randrange(8) for _ in range(3)]+[rng.randrange(256) for _ in range(3)])
        if i==0:m[0x3550:0x3557]=bytes(7)
        put(m,0x1320,rng.choice([0,1,65533,65534,65535]))
        count=rng.choice((0,1,65535,65000))
        put(m,68,count);n=m[:]
        run(p,249,0x8d04,m,stop={0x8d28})
        timer(buf(n),count)
        same(m,n,68,0x6f);same(m,n,0x1006,0x1007)
    ref=word(m,0x3557)
    count=(ref-rng.choice([0,1,2499,2500,2501,65535,rng.randrange(65536)]))&65535
    if i<20:count=ref
    put(m,68,count)
    _,_,events,_=run(p,249,0x8d28,m,d=ref,stop={0x8d28})
    slot=poll(buf(n),count)
    slots.add(slot)
    assert 0<=slot<20 and events[-1]==0xf90000+word(m,0x7c45+slot*4)
    assert events[:-1]==([0xf98fc4] if slot<4 else [])
    for lo,hi in [(0x1006,0x1007),(0x1320,0x1322),(0x354c,0x3559)]:same(m,n,lo,hi)
assert slots==set(range(20)),slots
print('5000 scheduler comparisons, 20 slots OK')
m=base[:];m[0x3559:0x355c]=bytes(3);n=m[:]
for step in range(400):
    _,v,_,_=run(p,249,0x8e09,m)
    state=scan(buf(n),p,len(p))
    if v&255:
        assert state==1 and m[0x355b]==0 and not any(n[0x3559:0x355c])
        break
    assert state==0
    same(m,n,0x3559,0x355c)
else:raise AssertionError('scan did not finish')
for done in (0,1,2):
    for error in (0,1):
        m[0x355a]=255 if done==2 else 0;m[0x355b]=error
        events=run(p,249,0x90cd,m,returns={0xf98e09:done})[2]
        assert events==[ [0xf98e09],[0xf98e09,0xf0bc28],[] ][done],events
print('ROM scan',step+1,'chunks match, expected 5D')


from test_capture import test
test(lib,p,base,rng)
