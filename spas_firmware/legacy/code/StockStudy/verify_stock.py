"""Compare reconstructed fragments and behavioral C model separately."""
from pathlib import Path
from hashlib import sha256
from random import Random
from itertools import product
import ctypes as ct
import sys,csv
from encode_s12 import assemble
from rom_subset import run,put

if not __debug__: raise RuntimeError('Tests need assertions enabled')
here=Path(__file__).resolve().parent
p,d=[(here.parent/'input'/f'{k}-Flash.bin').read_bytes() for k in 'PD']
def sha(x): return sha256(x).hexdigest()
assert len(p)==393216 and sha(p)=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
assert len(d)==32768 and sha(d)=='4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d'
report=[]
def log(s):
    print(s,flush=True)
    report.append(s)
log('P-Flash SHA256 '+sha(p))
log('D-Flash SHA256 '+sha(d))
rows=[]
reassembled=bytearray()
original=bytearray()
covered=set()
for pg,pc,name,data in sorted(assemble()):
    assert 224<=pg<=231 or 240<=pg<=255
    assert len(data) and 0x8000<=pc<pc+len(data)<=0xc000
    loc=(pg-(224 if pg<240 else 232))*16384+pc-32768
    real=p[loc:loc+len(data)]
    assert not covered.intersection(range(loc,loc+len(data)))
    covered.update(range(loc,loc+len(data)))
    if real!=data:
        raise ValueError((name,[hex(loc+i) for i,(x,y) in enumerate(zip(real,data)) if x!=y]))
    rows.append([name,f'{pg:02X}:{pc:04X}',f'{loc:06X}',len(data),len(original),sha(real),sha(data),0])
    reassembled.extend(data); original.extend(real)
assert original==reassembled
log(f'PASS  {len(rows)} non-overlapping assembled regions, {len(original)}/{len(p)} P bytes, zero differences')
log('Joined fragments SHA256 '+sha(reassembled))
dll=ct.CDLL(str(Path(sys.argv[1]).resolve()))
U,W=ct.c_uint8,ct.c_uint16
for name in ('bucket','space_state','debounce','display_route'): getattr(dll,name).restype=U
for name in ('sensor_addr','minimum'): getattr(dll,name).restype=W
for name in ('record_slice','dcopy'): getattr(dll,name).restype=ct.c_bool
for name in ('hmi_step','hmi_cycle','mode_hmi','button_sample','switch_masks','indicators','display','timed'):
    getattr(dll,name).restype=None
def arr(v): return (U*len(v))(*v)
def mem(v): return (U*len(v)).from_buffer(v)
buf=(U*1034)()
tab=[]
for j in (0x364,0x7bc):
    assert dll.dcopy(arr(d),j,buf)
    counts=[]
    for n in range(9):
        for rel in range(1034):
            out=W()
            assert dll.record_slice(n,0x234+rel,1,ct.byref(out))
            assert out.value==0x924f+1034*n+rel
        start=0xd24f+n*1034
        segment=p[start:start+1034]
        counts.append(sum(a!=b for a,b in zip(buf,segment,strict=True)))
        tab.append([hex(j),n,hex(start),counts[-1],sha(segment),segment[258:262].hex(' '),int.from_bytes(segment[0x227:0x229],'big',signed=True),segment[0x23a]])
    assert counts==[0,334,333,292,325,335,315,284,285]
    log(f'PASS  C decoded D logical {j:#x}, P records 0..8 difference counts {counts}')
for n,r,l in [(9,0x234,1),(0,0x233,1),(0,0x63e,1),(0,0x63d,2),(0,0x234,256)]:
    assert not dll.record_slice(n,r,l,ct.byref(out))
assert bytes(buf)==p[0xd24f:0xd24f+1034]
assert covered.isdisjoint(range(0xd24f,0xd24f+1034))
assert p[0x57ca7:0x57cab]==bytes(range(4))
threshold=bytes(buf[258:262])
assert threshold==bytes([120,60,30,0])
rng=Random(96880)
r=lambda:rng.randrange(256)
pick=rng.choice
def same(m,c,case):
    if m!=c: raise ValueError((case,[(hex(i),u,v) for i,(u,v) in enumerate(zip(m,c)) if u!=v][:12]))
def simulate(pg,pc,m,**kw): return run(p,pg,pc,m,**kw)&255
m=bytearray(65536)
m[0x1336:0x133a]=threshold
th=arr(threshold)
n=0
for prev,sample in product([0,1,2,3,4,255],list(range(257))+[32767,32768,65535]):
    v=simulate(249,0xa9d0,m,b=sample&255,args=[prev],a0=sample>>8)
    assert dll.bucket(sample,prev,th)==v,(prev,sample,v)
    n+=1
log(f'PASS  range ROM/C {n} cases')
for bank,mask in product((0,1),range(256)):
    values=[rng.randrange(65536) for _ in range(12)]
    for j,t in enumerate(values):
        ad=(0x26af if j<6 else 0x267e)+2*j
        assert dll.sensor_addr(j)==ad
        put(m,ad,t)
    hooks={(224,0x972d):lambda s,t,b: (mask>>(b&7))&1,(224,0x9758):1}
    v=run(p,228,0x8fa8 if bank else 0x8f13,m,stubs=hooks)
    assert v==dll.minimum((W*12)(*values),bank,mask),(bank,mask,v)
log('PASS  sensor minima ROM/C 512 cases (pair enable getter stubbed)')
n=0
for state,flags in product([0,1,2,3,4,5,6,255],product((0,1),repeat=9)):
    f=list(flags)
    m[0x2430],m[0x2432],m[0x2434],m[0x242c]=f[5],f[6],f[7],f[8]*6
    c=m.copy()
    v=simulate(241,0xb6f2,m,b=state,args=f[:5])
    assert v==dll.space_state(mem(c),state,arr(f[:5])),(state,flags,v)
    same(m,c,(state,flags))
    n+=1
log(f'PASS  space state ROM/C {n} cases')

for i in range(2400):
    phase=5 if i%10 else 4
    ready,valid,side=int(i%11!=0),int(i%13!=0),i&1
    neg,pos,aux=r(),r(),rng.randrange(65536)
    ry,ra=rng.randrange(65536),rng.randrange(65536)
    oy=(ry+pick([-10*neg,10*pos,-32768,10*neg-1,1,0,rng.randrange(65536)]))&65535
    oa=(ra+pick([0,aux,aux-1,rng.randrange(65536)]))&65535
    def fill(st,sp,ptr,v,w):
        put(st,ptr+2,v);put(st,ptr+6,w)
        return valid
    reset=[]
    hooks={(241,0xbbc4):ready,(241,0xbc26):lambda *a:fill(*a,oy,oa),
           (247,0xb974):side,(248,0xb76d if side else 0xb78c):lambda *a:fill(*a,ry,ra),
           (241,0xb782):lambda *a:reset.append(True) or 0}
    m[0xaec8]=phase
    m[0xaec1]=neg; m[0xaec2]=pos; put(m,0xaebf,aux)
    v=simulate(245,0x9f0b,m,stubs=hooks)
    inputs=(phase,ready,valid,side,ry,oy,ra,oa,neg,pos,aux)
    assert (2 if v else int(bool(reset)))==dll.candidate(*inputs),(inputs,v)
log('PASS  space candidate ROM/C 2400 cases (getters/geometry/reset calls stubbed)')
for bit,s in product(range(2),range(256)):
    m[0x3393]=s; m[0x3392]=255-s; m[8]=8*bit; m[0x250]=128*(1-bit)
    c=m.copy()
    simulate(248,0x8307,m,stop=0x8387)
    dll.button_sample(mem(c))
    same(m,c,(s,bit))
for j in range(512):
    for reg in (0x3388,0x3389,0x258,0x3613,0x3616,0x3617,0x361a,0x361b,0x133c):
        m[reg]=pick([0,r()])
    c=m.copy()
    simulate(248,0x81f7,m)
    simulate(249,0xad72,m)
    dll.switch_masks(mem(c));dll.indicators(mem(c))
    same(m,c,j)
log('PASS  input pair ROM/C 512 cases, event masks and indicator bits 512 cases')
for i in range(4096):
    m=bytearray(65536)
    state=i%12
    m[0xae9d]=state
    for reg in (0xaeb0,0xaeb1,0x1185,0xaeaf,0xaeae,0xae9e,0xae9f,0x2aba):
        m[reg]=pick([0,1,2,3,4,6,r(),r()])
    put(m,0xaea0,pick([0,1,2,10,256]))
    for j in range(16): m[0x2abb+j]=pick([0,1,2]) if j in (5,6,9) else r()%2
    m[0x2ac2]=pick([0,0,0,0,0,2,6,r()])
    bc=pick([0,1,1200])
    c=m.copy()
    kw=dict(stubs={(248,0x83c1):bc})
    simulate(244,0xbdae,m,**kw)
    dll.hmi_step(mem(c),bc)
    same(m,c,('HMI',i,state,list(m[0x2abb:0x2acb]),bc))
    m[0x2388:0x2398]=c[0x2388:0x2398]=m[0x2abb:0x2acb]
    simulate(244,0xbd65,m,a0=0x23,b=0x88,**kw)
    dll.hmi_cycle(mem(c),bc)
    same(m,c,('cycle',i))
log('PASS  HMI handlers ROM/C 4096 cases, input copy and pre-dispatch 4096 cases (BC9A value stubbed)')
for i in range(2048):
    for reg in (0x116c,0x116d,0x1189,0x368b,0x368c,0x2a56,0xaeb2,0x3389,0x2aba,0xae9d):
        m[reg]=pick([0,0,0,1,2,3,r()])
    m[0x2ac2]=i%256
    c=m.copy()
    v=simulate(244,0xbecb,m,stop=0xbf93,stubs={(248,0x8223):m[0x3389]&1,
                  (248,0x8236):lambda *a:m.__setitem__(0x3389,m[0x3389]&254) or 0})
    val=dll.display_route(mem(c))
    assert v==val,(i,v,val)
    same(m,c,('route',i))
log('PASS  HMI display route ROM/C 2048 cases through BF93 (3389 bit 0 helpers stubbed)')
for mode,side,a,b in product(range(8),range(3),range(2),range(2)):
    m[0xac5a]=r()
    c=m.copy()
    simulate(241,0x8bbe,m,stop=0x8c19,stubs={(245,0xa023):a,(244,0x99b3):b,(247,0xb974):side},
             initsp={0:mode,3:side})
    dll.mode_hmi(mem(c),mode,side,a,b)
    same(m,c,('mode',mode,side,a,b))
log('PASS  mode to HMI ROM/C 96 cases (side and status getters stubbed)')
dll.key_class.restype=U
dll.button_events.restype=dll.display_distances.restype=None
for i in range(256):
    m[0x2aba]=i
    assert dll.key_class(i)==simulate(244,0xbfa9,m)
for i in range(1536):
    for addr in range(0x3388,0x3396): m[addr]=r()
    m[0x3394]=r()%2; m[0x338a]=r()%2
    m[8]=r();m[0x250]=r();m[0x2aba]=pick([0,1,4,5,33,r()])
    m[0x3390]=pick([0,74,75,r()])
    c=m.copy()
    hooks={(224,0x8140):simulate(224,0x8140,m),(244,0xbfa9):simulate(244,0xbfa9,m)}
    simulate(248,0x80e2,m,stubs=hooks)
    dll.button_events(mem(c))
    same(m,c,('buttons',i))
log('PASS  key classification ROM/C 256 cases, event processing 1536 cases')
for i in range(1024):
    for j in range(0x268a,0x26cd): m[j]=r()
    if i%3==0: m[0x269e:0x26a0]=m[0x26a6:0x26a8]
    c=m.copy()
    simulate(244,0xb395,m,stop=0xb3ec)
    dll.display_distances(mem(c))
    same(m,c,('source selection',i))
log('PASS  twelve-channel display sources ROM/C 1024 cases')
dll.space_calibration.restype=None
dll.space_latch.restype=ct.c_bool
dll.space_error.restype=dll.space_region.restype=U
for j in range(9):
    rec=p[0xd24f+j*1034:][:1034]
    dll.space_calibration(mem(m),arr(rec))
    assert m[0x10d8:0x10da]==rec[0x227:0x229] and m[0x10f1]==rec[0x23a]
    limit=int.from_bytes(rec[0x227:0x229],'big')
    for region,latch,flag,step in product(range(7),[0,1,2],[0,1,2],[-1,0,1]):
        put(m,0x243d,limit+step); m[0x242c]=region; m[0x2430]=latch
        c=m.copy()
        dest=run(p,241,0xb56e,m,b=flag,stop=(0xb5bd,0xb650))
        assert dll.space_latch(mem(c),flag)==(dest==0xb5bd)
        same(m,c,(j,region,latch,flag,step))
    for x in range(-128,129):
        v=simulate(241,0xb654,m,a0=(x>>8)&255,b=x&255)
        assert v==dll.space_error(x,m[0x10f1])
log('PASS  space latch ROM/C 1701 cases and signed error ROM/C 2313 cases across 9 records')
for i in range(1000):
    vals=[rng.randrange(65536) for _ in range(4)]
    for loc,val in zip((0x23e8,0x23ec,0x23dc,0x23d8),vals): put(m,loc,val)
    x=pick(vals+[rng.randrange(65536)]*4)
    put(m,0x243d,x)
    m[0x242c]=i%7
    v=simulate(241,0xb492,m,b=1,args=bytes.fromhex('23fa 23e0 23f0 23d0 3000'),stubs={(241,0x9da1):0,(241,0x9dcd):0})
    assert v==dll.space_region(x,arr(m[0x23e0:0x23f0]),arr(m[0x23d0:0x23e0]),i%7)
log('PASS  region return code ROM/C 1000 cases, geometry calls stubbed')
count=0
for bound,lo,t in product([0xe3a,0x1554,0x1555,0x1556,0x1c71],[0xe000,0xe38e,0xeaaa],
                          [-32768,-7283,-7282,-5463,-5462,0,3642,3643,5461,5462,32767]):
    put(m,0x23f0,bound); put(m,0x10d6,lo); put(m,0x23fa,t&65535)
    assert simulate(241,0xb673,m)==dll.space_window(mem(m))
    count+=1
log(f'PASS  window ROM/C {count} cases excluding 00 A7 marker')
assert int.from_bytes(p[0x57d66:0x57d68],'big')>>5==0x505
assert p[0x57d73]==8 and p[0x57d87:0x57d89]==bytes.fromhex('368b')
log('PASS  TX table index 9, ID 0x505, DLC 8, buffer 0x368B')
for filename,fields,data in [('regions.csv','name page_pc offset_hex length joined_offset rom_sha256 rebuilt_sha256 differing_bytes',rows),
    ('calibration.csv','d_logical p_id p_offset mismatches p_sha256 thresholds_hex signed_10d8 byte_10f1',tab)]:
    with (here/filename).open('w',newline='',encoding='utf8') as f:
        w=csv.writer(f); w.writerow(fields.split()); w.writerows(data)
(here/'assembled_fragments.bin').write_bytes(reassembled)
(here/'record0_from_D.bin').write_bytes(bytes(buf))
log('No full C rebuild. The data record and the assembled fragments are separate results.')
(here/'verification.txt').write_text('\n'.join(report)+'\n',encoding='utf8')

