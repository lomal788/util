"""Check the C display model against original opcodes in a private RAM snapshot."""
from pathlib import Path
import ctypes as c, hashlib, random, sys
from sensor_cpu import SP, fixture, put, run, word

if not __debug__:
    raise RuntimeError("Assertions required")
p=(Path(__file__).resolve().parent.parent/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
class Fault(c.Structure):
    _fields_=[('code',c.c_uint16),('mask',c.c_uint16),('channel',c.c_uint8),
              ('index',c.c_uint8),('kind',c.c_uint8)]

lib=c.CDLL(sys.argv[1])
fault=lib.spas_sensor_fault
fault.argtypes=[c.c_void_p,c.c_size_t,c.c_uint,c.c_uint,c.POINTER(Fault)]
step=lib.spas_display_step
step.argtypes=[c.c_void_p,c.c_size_t,c.c_uint,c.c_uint16]
info=Fault()
assert not fault(p,len(p)-1,0,0,c.byref(info))
assert not fault(p,len(p),10,0,c.byref(info))
assert not fault(p,len(p),0,4,c.byref(info))
for row in range(10):
    for g in range(4):
        m=fixture(p)
        m[SP+5]=row
        m[SP+4]=g
        run(p,228,0x9219,m,d=g,stop={(228,0x9230)})
        e=m[SP+3]
        r=0x21e81+12*e
        assert fault(p,len(p),row,g,c.byref(info))
        assert (info.index,info.channel,info.kind,info.code,info.mask)==(
            e,p[0x567a2+2*row],(9,6,4,14)[g],word(p,r+8),word(p,r+2)&0xffc)
print("40 sensor diagnostic lookups passed")
rng=random.Random(96880)
def ptr(m):return (c.c_uint8*len(m)).from_buffer(m)
m=fixture(p)
before=m[:]
assert not step(ptr(m),65535,0,0) and not step(ptr(m),65536,3,0) and m==before
m[0x1339]=1
assert not step(ptr(m),65536,0,0)
edges=[0,20,29,30,31,34,35,59,60,61,64,65,119,120,121,124,125,254,255,256,65535]
spans=[(0x2a9c,24),(0x35f7,12),(0x2a4c,10),(0x368b,8)]
for case in range(1536):
    m=fixture(p)
    mode=case%3
    flags=((case//3)<<2) if case<96 else rng.randrange(1024)<<2
    m[0x1336:0x133a]=bytes([120,60,30,0])
    m[0x35f7:0x3603]=bytes(rng.randrange(4) for _ in range(12))
    m[0x368b:0x3693]=rng.randbytes(8)
    m[0x2a56]=rng.randrange(256)
    for base in [0x269a,0x26bf]:
        for i in [-12,-10,0,2,4,6,8,10,12]:
            put(m,base+i,rng.choice(edges))
    m[SP+16]=mode
    n=m[:]
    run(p,244,0xb395,m,stop={(244,0xb446)},hooks={(240,0xbea1):flags})
    run(p,244,0xb523,m,stop={(244,0xb536)})
    run(p,244,0xa4fd,m)
    assert step(ptr(n),len(n),mode,flags)
    for pos,size in spans:
        a,b=m[pos:pos+size],n[pos:pos+size]
        assert a==b,(case,mode,hex(flags),hex(pos),a.hex(),b.hex())
print('1536 ROM vs C display comparisons passed (54 bytes per case)')
