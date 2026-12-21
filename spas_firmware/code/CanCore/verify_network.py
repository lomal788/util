"""Differential tests of combined offline CAN processing against P-Flash."""
import ctypes as c
from pathlib import Path
import sys,hashlib,random,csv
from collections import Counter
from cpu import run as controller
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'StockStudy2'))
from machine import run,off,put,word,fixture
from flow_encode import blocks,encode
import lower_network, lower_decision
if not __debug__:raise RuntimeError("enable assertions")
p=(here.parent/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
assert lower_network.generate()==(here.parent/'StockStudy2/network.inc').read_text()
lib=c.CDLL(sys.argv[1])
b=c.c_ubyte
u=c.c_uint16
mem=b*65536
trace=u*8
hook=c.CFUNCTYPE(c.c_int,c.POINTER(b),c.c_uint32,u,u,c.c_void_p)
class Net(c.Structure):
    _fields_=[('m',c.POINTER(b)),('rom',c.c_char_p),('handler',hook),('ctx',c.c_void_p),('trace',trace)]
rng=random.Random(912)
vis=set();counts=Counter()
regions=blocks('network.s12')
ops={k:(op,a) for k,_,_,op,a in lower_decision.parse('network')}
external={a[1]*65536+a[0] for op,a in ops.values() if op=='call' and (a[1],a[0]) not in ops}
for bank,start,tag,data in regions:
    i=off(bank,start)
    assert p[i:i+len(data)]==data,tag

def seed():
    m=fixture(p)
    m[0x3716]=1;m[0x146]=2
    put(m,0x3728,65535);put(m,0x372a,65535)
    put(m,0x11f6,0x3734)
    m[0x2e1d]=255;m[0x147e]=1;put(m,0x2e20,0x2d15)
    m[0x2e5d]=255
    m[0x208e:0x20ce]=rng.randbytes(64)
    return m

def case(m,kind,d=0,args=bytes(16)):
    ref=m[:];events=[];extra=[];got=[]
    @hook
    def other(buf,target,val,sp,ctx):
        got.append((target,val))
        return val if target==167 else -1
    if kind in (0xf5bbd5,0xf5b6e8,0xf5bbc7):
        alt=m[:]
        alt_net=Net(mem.from_buffer(alt),p,other,None,trace())
        if kind==0xf5b6e8:alt_rc=lib.spas_net_mode(c.byref(alt_net),d)
        elif kind==0xf5bbc7 and not alt[0x2d0e]:alt_rc=0
        else:alt_rc=lib.spas_net_diag(c.byref(alt_net),alt[0x2d0e] if kind==0xf5bbc7 else d)
        got.clear()
    net=Net(mem.from_buffer(m),p,other,None,trace())
    class Halt(Exception):pass
    def observe(bank,pc,sp,val):
        if (bank,pc) in ops:vis.add((bank,pc))
        if (bank,pc) in ((244,0xac99),(244,0xac9b),(246,0x9c23),(246,0xa2e5)):
            assert p[off(bank,pc):off(bank,pc)+2]==bytes.fromhex('20fe')
            raise Halt(-(bank*65536+pc))
    def service(target,val,sp):
        if target in (0xfd49e7,0xfd4514,0xfd44b3,0xfd422c,0xfd4445,0xfd49fb,0xfd4a2b):
            return controller(p,253,target&65535,ref,d=val,sp=sp-3)
        if target==0xf781b6:return run(p,247,0x81b6,ref,stack_top=sp-3)
        if target==0xf49e88:return controller(p,244,0x9e88,ref,sp=sp-3)
        if target in (0xf0bc28,0xf0bd6a,0xf0bd72):
            save=ref[32768:49152]
            ref[32768:49152]=p[0x20000:0x24000]
            try:return run(p,240,target&65535,ref,val&255,stack_top=sp-3)
            finally:ref[32768:49152]=save
        if target in (0xf880d2,0xf880dd):return val
        if target in (0xf69a74,0xf692ef,0xf698b3):
            return execute(target,val,sp-3)
        extra.append((target,val))
        if target==167:return val
        raise ValueError(hex(target),hex(val))
    hooks={(t>>16,t&65535):lambda v,s,t=t:service(t,v,s) for t in external|({167} if isinstance(kind,int) and (kind>>16==240 or kind==0xe491cb) else {167,0xf0bc28})}
    def execute(addr,v=0,top=0x3f00):
        return run(p,addr>>16,addr&65535,ref,v,args if top==0x3f00 else b'',hooks=hooks,observe=observe,stack_top=top)
    obj=c.byref(net)
    expect=None
    if kind in ('rx','done'):
        controller(p,253,0x4711 if kind=='rx' else 0x4872,ref,d=d,events=events,sp=0x3fe0,service=service)
        rc=lib.spas_net_rx(obj) if kind=='rx' else lib.spas_net_done(obj,d)
        assert events==[x for x in net.trace if x],(events,list(net.trace),rc)
    elif kind=='fast':
        controller(p,244,0x9e88,ref,sp=0x3fe0)
        execute(0xf49dae)
        rc=lib.spas_net_fast(obj)
    elif kind=='panel':
        run(p,241,0x88b4,ref,stop={(241,0x88d7)})
        run(p,245,0xac0a,ref,stop={(245,0xac32)})
        rc=lib.spas_net_panel(obj)
    elif kind=='slot':
        execute(0xf99095)
        rc=lib.spas_net_run(obj,0xf99095,0,None)
    elif kind=='slow':
        execute(0xf9909e)
        rc=lib.spas_net_slow(obj)
    else:
        try:expect=execute(kind,d)
        except Halt as e:expect=e.args[0]
        rc=lib.spas_net_run(obj,kind,d,args)
    if (rc<0 and rc!=expect) or extra!=got or ref[:0x3d00]!=m[:0x3d00] or ref[0x4000:]!=m[0x4000:] or expect!=None and expect!=rc:
        raise AssertionError((kind,rc,expect,extra,got,[(hex(i),ref[i],m[i]) for i in range(65536) if ref[i]!=m[i] and not 0x3d00<=i<0x4000][:16]))
    if kind in (0xf5bbd5,0xf5b6e8,0xf5bbc7):
        assert alt_rc==min(0,rc) and alt==m,(hex(kind),d,alt_rc,rc,[(hex(i),alt[i],m[i]) for i in range(65536) if alt[i]!=m[i]][:12])
    counts[kind if isinstance(kind,str) else hex(kind)]+=1
    return rc

for mode in [0,1,2,3,0x11,0x12]:
    m=seed();m[0x136a]=1;m[0x395b]=mode
    case(m,'fast')
    case(m,'slow')



def frame(m,i,payload,dlc=8):
    put(m,0x160,word(m,0x7dd8+2*i))
    m[0x16c]=dlc;m[0x164:0x16c]=payload
    return case(m,'rx')
for i in range(14):
    for dlc in range(9):
        m=seed()
        payload=bytes([0])+rng.randbytes(7)
        ret=frame(m,i,payload,dlc)
        assert ret==(i+1 if i>=2 and dlc>=m[0x7df4+i] else 0)
for i in range(2):
    for pci in [0,1,3,7,8,15,16,17,32,33,48,49,50,64,255]:
        m=seed()
        frame(m,i,bytes([pci,12,0,0,0,0,0,0]))
for n in range(256):
    m=seed()
    m[0x2aba]=n;m[0x2ac2]=n%37;m[0x136a]=n%2
    m[0x2a4c:0x2a57]=rng.randbytes(11)
    m[0x2a57]=n;m[0x2a58]=n%16
    if not m[0x2a58]:m[0x2a59:0x2a5b]=rng.randbytes(2)
    m[0x368b:0x3693]=rng.randbytes(8)
    case(m,'slow')
for mode in (1,2,3,17,18,255):
    m=seed()
    m[0x136a]=1;m[0x395b]=mode
    for n in range(32):
        m[0x15aa]=4 if n%2 else 0
        m[0x1170]=n%2;m[0x116f]=n%3
        m[0xbb43]=n%4
        m[0x3717]=n%4
        put(m,0xbb48,n*127)
        case(m,'fast')
        if n%4==0:
            for _ in range(11):
                if word(m,0x3728)==65535:break
                case(m,'done',1)
for stage in (5,6,7,8):
    for n in range(1,8):
        m=seed()
        put(m,0x2e14,0x3000)
        put(m,0x2e69,0x3100)
        m[0x3100:0x3120]=rng.randbytes(32)
        m[0x2e67]=stage;m[0x2e68]=1
        put(m,0x2e6d,n if stage==5 else 7+n)
        if stage>=7:put(m,0x2e6b,7)
        case(m,0xf69691)
        case(m,'done',1)
for s in (5,6):
    m=seed();m[0x2e62]=s;m[0x2e63]=1
    case(m,0xf69736);case(m,'done',1)
for n in (0,10,11,255):
    m=seed();m[0x1176]=1;m[0x1369]=1
    m[0x137c:0x137f]=bytes([3,1,0]);m[0x1380]=9
    for _ in range(n):frame(m,8,bytes(8))
    for _ in range(53):case(m,'slow')
    assert m[0x137e]==(1 if n>10 else 2)
    assert m[0x136d]==1
m=seed()
case(m,0xf49ca6)
assert m[0x351f]==2 and word(m,0x3728)==65535
m[0x351e]=3
case(m,0xf98868)
assert m[0x351f]==3 and m[0x3716]&1
m[0x3518]=4
for _ in range(8):case(m,0xf98868)
for length in (1,3,7,8,9,24):
    m=seed()
    m[0x3002]=1;put(m,0x3008,length);put(m,0x300c,0x3100)
    m[0x3100:0x3120]=rng.randbytes(32)
    case(m,0xf5b41d,0x3000)
    m[0x3716]=0
    case(m,0xf69688)
    assert m[0x2e68]&4
    m[0x3716]=1
    case(m,0xf69688)
    assert word(m,0x3728)==0
    case(m,'done',1)
for n in range(16):
    m=seed()
    m[0x2a4b]=n
    assert case(m,0xf4a37c)&255==int(n in (2,3))
    m[0x2a60]=n
    case(m,0xf4a365)
    m[0x2a94]=n*17
    case(m,0xf49e4c,0x3100)
    case(m,0xf49e29)
    case(m,0xf4a604)
    for pc in (0xa272,0xa2aa,0xa2ae,0xa2b2,0xa2c8,0xa2ed,0xa2f1,0xa2f9,0xa2fd,0xa301,0xa289,0xa2a6,0xa2e9,0xa2f5,0xa305,0xa309,0xa30d,0xa25d,0xa399,0xa39d,0xa3a1,0xa3a5,0xa4a4,0xa4a8,0xa4b1):case(m,0xf40000+pc)
    case(m,0xf4a261,0x3100,b'\x31\x10\0\0'+bytes(12))
    case(m,0xf4a3a9,0x3100,b'\x31\x10\0\0'+bytes(12))

for rid in range(9):
    m=seed();m[0x136a]=1;put(m,0x11f6,0x1800-0x234)
    j=0xd24f+rid*0x40a
    m[0x1800:0x1c0a]=p[j:j+0x40a]
    m[0x351f]=3
    for n in range(6):
        m[0x2a82]=255
        data=bytes([5,0,8,20*n,0,0,0x5a])
        frame(m,9,data+bytes([sum(data)&255]))
        case(m,'slot')
        case(m,'done',1)
        case(m,0xf49d9d)
for n in range(8):
    m=seed();m[0x136a]=1;m[0x395b]=2
    for k in range(12):
        m[0x2132+27*k]=k
        m[0x2135+27*k]=1
        m[0x2125+27*k:0x2125+27*k+10]=rng.randbytes(10)
    case(m,0xf4a1cb)
    for index in (0x1492,0x1493,0x1494,0x1495,0x1496):m[index]=n
    case(m,'fast')

for size in (8,12,13,14,22,60):
    m=seed();m[0x3002]=1;put(m,0x3008,size);put(m,0x300c,0x3100)
    data=rng.randbytes(size)
    m[0x3100:0x3100+size]=data
    case(m,0xf5b41d,0x3000)
    case(m,0xf69688)
    assert m[0x36a5:0x36ab]==data[:6]
    case(m,'done',1)
    frame(m,1,bytes([0x30,0,0,0,0,0,0,0]))
    assert m[0x2e67]==3
    for k in range(6,size,7):
        for _ in range(40):
            case(m,0xf69688)
            if word(m,0x3728)==0:break
        assert m[0x36a4:0x36ab]==data[k:k+7].ljust(7,b'\x00')
        case(m,'done',1)
    assert m[0x2e67]==0
    m=seed();put(m,0x2e20,0x2d15)
    frame(m,1,bytes([0x10,size])+data[:6])
    assert m[0x2e62]==5
    case(m,'done',1)
    for idx,k in enumerate(range(6,size,7),1):
        frame(m,1,bytes([32+idx])+data[k:k+7].ljust(7,b'\x00'))
    assert m[0x2d15:0x2d15+size]==data




for kind in (0,1):
    for a in (0,3,4,5,6,7):
        for wrong in (-1,0,1,2,3,4):
            m=seed();m[0x2f0f]=6;m[0x1176]=2;m[0x1177]=kind;m[0x1380]=9
            start=word(m,0x11f6)+0x1f1
            m[start:start+9]=bytes([a,wrong&255,0])*3
            if 0<=wrong<3:m[start+3*wrong]^=1
            if wrong==3:m[start+3]^=1;m[start+6]^=2
            if wrong==4:m[0x2f0f]=5
            case(m,'slow')
for idx in range(16):
    m=seed();m[0xaeb2]=idx%4;m[0x3389]=idx//4
    m[0x2aba]=17+idx;m[0x2ac2]=idx
    for _ in range(5):case(m,'slow')
    case(m,0xe28f1a);case(m,0xe28f68)
    case(m,0xe0bc38,0x3100)
    m[0x2a4a]=idx;case(m,0xf883a4)
    m[0x3002]=1;m[0x2d0e]=4;m[0x2cfb]=idx
    put(m,0x2d0c,0x3000);put(m,0x300a,0x3100)
    m[0x2cf2]=0x12 if idx%2 else 0
    case(m,0xf5ba13)
for old,end in ((0,0),(0,9),(16,24),(250,4),(251,12),(10,3)):
    m=seed();put(m,0x2cea,old);put(m,0x2cec,end)
    put(m,0x300a,0x3100);m[0x3100:0x3200]=bytes(range(256))
    case(m,0xf5bf3c,0x3000,b'\x32\x00\x07'+bytes(13))
for state in (2,3,4):
    for event in (0,2,3,4):
        m=seed();m[0x351f]=state;m[0x351e]=event;m[0x3518]=4
        m[0x3519]=1;m[0x351d]=1;m[0x351b]=1
        case(m,0xf98868)
for state in (3,5,6):
    for delay in (1,2):
        m=seed();put(m,0x2d0c,0x2e16);m[0x2e18]=1;m[0x2e62]=state;put(m,0x2e5f,delay)
        case(m,0xf699f7)
for state in (2,3,5,6,7,8):
    m=seed();put(m,0x2d0c,0x3000);m[0x3002]=1;m[0x2e67]=state;put(m,0x2e64,1)
    put(m,0x2e14,0x3000);put(m,0x2e69,0x3100);put(m,0x2e6d,20)
    case(m,0xf69990)

for cfg in (0,1):
    m=seed();m[0x1372]=cfg
    for value in [0,1,1,0,0,255,254]:
        frame(m,4,bytes([0,0,0,value,0,0,0,0]))
        case(m,'panel')
        assert (m[0xac5b]>>1)&1==cfg&(value&1)

# Diagnostic request, completion, mode transition and timer paths
for state in [0,1,2,4,8,16,32,64,68,80]:
 for j in range(25):
    m=seed();m[0x2d0e]=state;m[0x2d00]=j;m[0x2d11]=4;m[0x2d03]=1
    put(m,0x2d0c,0x3000);m[0x3002]=1;put(m,0x300a,0x3100)
    case(m,0xf5bbd5)
for mode in (1,2,4,8,16):
 for i in range(25):
    m=seed();m[0x2d03]=mode
    case(m,0xf5b6e8,i)
def request(sid,x,length,mode,kind=0):
    m=seed();m[0x2d0e]=2;m[0x2d03]=mode
    put(m,0x2d0c,0x3000);m[0x3002]=1;m[0x3004]=kind;put(m,0x300a,0x3100)
    m[0x3100:0x3104]=bytes([sid,x,0,0]);put(m,0x3008,length)
    return m
for sid in range(256):
    m=request(sid,0,1,1)
    case(m,0xf5bbc7)
for x in range(256):
    m=request(16,x,2,1)
    case(m,0xf5bbc7)

    case(m,0xf5bbc7)
for sid in range(64):
    for mode in (1,2,4,8,16):
        for length in (0,2,3,4,5,8):
            # The independent service at 9ADD is outside the network slice.
            if sid==39 and length==2:continue
            case(request(sid,1,length,mode),0xf5bbc7)
for state in (0,2,4,5,8,12):
 for flag in (0,1,2,3):
    for delay in (0,1,2):
        m=request(16,1,2,1);m[0x2d0e]=state;m[0x2d0f]=flag
        put(m,0x2d06,delay);put(m,0x2d08,delay);put(m,0x2d0a,delay)
        m[0x3005]=flag//2
        case(m,0xf5bb5c)
for entry in (0xf4ac99,0xf4ac9b,0xf69c1f,0xf5ba13,0xf5b41d,0xf698b3,0xf98868,0xf5b690):
    m=seed()
    assert case(m,entry)<-1,hex(entry)
for v in (0,1,2,3,4,5,6,7,8,16,127,128,255):
 for entry in (0xf4998c,0xf499b3,0xf49a7e,0xe7bd27,0xf3b7cc,0xf3a287,0xf38ffb,0xf6a3cd,0xf4a276,0xf69c25,0xf5b1e5,0xe38000,0xf3bfa8,0xe484a6,0xf3bf18,0xf6a646,0xe086f7,0xf4b23f,0xf49b4e,0xf5b487,0xf69635):
    m=request(16,1,2,1)
    m[0x1b85]=v;m[0xbb43]=v;m[0x2e7c]=v;m[0x2d0e]=4;m[0x2cfb]=5
    m[0x3002]=v;put(m,0x300c,0x3100)
    try:case(m,entry,0x3000,bytes([0x31,0])+bytes(14))
    except Exception:print(hex(entry),v);raise
for i in range(98):
    m=seed();case(m,0xf0bfab,0,bytes([0x32,0,i])+bytes(13))
    assert m[0x3200:0x3204]==p[0x21e89+i*12:0x21e8d+i*12]
    case(m,0xf0bedc,i)
for n in range(16):
    for addr in (0xe380c2,0xe382c3,0xe38451,0xe3860f,0xe38d98):
        m=seed();m[0x147e]=n%2
        m[0x1492:0x1497]=bytes([n])*5
        m[0x2aba]=n;m[0x2ac2]=n;m[0x136a]=n%2
        case(m,addr,0x3000)
for v in (0,1,2,5,128,254,255,256,65535):
    for old in (0,2,254,65535):
        m=seed();put(m,0x2a6a,v);put(m,0x117a,old);put(m,0x117c,old)
        case(m,0xf49b4e)
for flag in range(8):
 for state in range(9):
    for addr in (0xf698b3,0xf69736,0xf69691):
        m=request(16,1,2,1)
        m[0x2e62]=state;m[0x2e67]=state;m[0x2e63]=flag;m[0x2e68]=flag
        m[0x2e5d]=0 if flag%2 else 128
        put(m,0x2e69,0x3100);put(m,0x2e6d,9);put(m,0x2e14,0x3000)
        case(m,addr)
for j in range(25):
    for reason in (0,1,2):
        m=request(16,1,2,1)
        m[0x2d0e]=64;m[0x2d00]=j;m[0x2d11]=4
        m[0x2d10]=int(reason==1);m[0x2cf2]=int(reason==2);m[0x2cf1]=j%2
        ret=case(m,0xf5bbd5)
        if j==5 and reason==0:assert ret==-0xf6a2e5
for n in range(6):
    m=request(16,4,2,1)
    m[0x2d0e]=64;m[0x2d00]=n;m[0x2d11]=4
    case(m,0xf5bbd5)
    assert m[0x2d03]==[8,1,2,4,16,1][n]

# Error paths end at the original loop PC, without an artificial RTC.
for addr,pc in [(0xf4ac99,0xf4ac99),(0xf4ac9b,0xf4ac9b),(0xf69c1f,0xf69c23),
                (0xf5b690,0xf69c23),(0xf98868,0xf4ac9b),(0xf698b3,0xf4ac99)]:
    assert case(seed(),addr)==-pc

# Test each service row by direct entry with a short synthetic descriptor.
for j in range(25):
    r=0x71e5+10*j
    dest=word(p,0x50000+r+6)+(p[0x50000+r+8]<<16)
    assert (dest>>16,dest&65535) in ops
    m=request(0,0,1,1)
    m[0x2d0e]=4;m[0x2cfb]=5
    put(m,0x2cf3,0x3101);put(m,0x2cf5,0);put(m,0x2cf7,0x3101)
    case(m,dest,0x2cf3)
entries=[int(s,16) for s in """e08000 e08343 e08473 e086f7 e08892 e0978c e09833 e0a2a1 e28701 e287da e38000 
e38036 e380c2 e382c3 e38451 e3860f e387a4 e38a7b e38d98 e484a6 e48d52 e48dfc 
e48e26 e6bf0d e6bf19 e79b47 e79b4c f0be39 f1bba4 f38ffb f3a2b3 f3bf18 f3bfa8 
f49980 f49984 f49988 f4998c f499b3 f49a26 f49a7e f49ae0 f49b1f f49b24 f49b29 
f49bc7 f49c5c f49dae f4a1cb f4a289 f4a2b2 f4a2c8 f4a2e5 f4a312 f4a316 f4a31f 
f4a365 f4a4b5 f4a5b5 f4a604 f4a68c f4a69a f4aca7 f4b23f f59a30 f59a3c f59fd0 
f5a023 f5a61d f5b1e5 f5b2d9 f5b3b8 f5b41d f5b487 f5b4c8 f5b502 f5b5f5 f5b775 
f5b799 f5ba13 f5bb5c f69252 f692ef f69635 f69691 f69736 f697e6 f698b3 f69990 
f699f7 f6a3cd f6a646 f6a91e f6a936 f7ac8a f7af3f f7b974 f7bc78 f8808e f880b4 
f8b76d f8b802 f987a8 f9884b f98868 f99109 f9911e f9911f fd4b01 fd4b44 fd4b7d""".split()]
for entry in entries:
 for n in (0,1,2,3,4,5,6,7,8,16,31,255):
    m=request(16,4,2,1)
    put(m,0x11f6,0x1800);m[0x136a]=1;m[0x1a27]=n%3
    for a in [0xbb43,0xbb58,0x147e,0x1170,0x116f,0x2aba,0x2a4b,0x2a60,0x2a97,0x2ac2,0x351f,0x351e,0x3716,0x395b,0x2cfb,0x2d01,0x2d0a,0x2e5d,0x2e62,0x2e63,0x2e67,0x2e68,0x2e7c]:
        m[a]=n
    put(m,0x2e69,0x3100);put(m,0x2e6d,8);put(m,0x2e14,0x3000)
    put(m,0x3004,0x3200);put(m,0x300c,0x3100);m[0x3200]=(n%4)*16+1
    m[0x3002]=n;m[0x2d0e]=4;m[0x141]=0
    put(m,0x2d06,1);put(m,0x2d08,1)
    arg=0x3000 if entry not in (0xf6a3cd,0xf698b3,0xe38036,0xf4b23f) else n
    case(m,entry,arg,b'\x31\x00\x32\x00'+bytes(12))

# ISO-TP flow-control byte range and transitions on consecutive frames.
for status in (0x30,0x31,0x32,0x33):
 for sep in range(256) if status==0x30 else (0,1,255):
    m=request(16,1,2,1);m[0x2e67]=2
    put(m,0x2e14,0x3000);put(m,0x2e69,0x3100)
    frame(m,1,bytes([status,4,sep,0,0,0,0,0]))
    if status==0x30:
        expected=1 if sep<10 or 0xf1<=sep<=0xf9 else 14 if sep>=128 else (sep+9)//10+1
        assert m[0x2e70]==expected and word(m,0x2e64)==expected
for seq in (0x20,0x21,0x22,0x2f):
 for length in (8,12,13,14,24,255):
    m=seed();frame(m,1,bytes([16,length])+bytes(6))
    case(m,'done',1)
    frame(m,1,bytes([seq])+bytes(7))
for idx in (0,1):
 for sid in (0,16,17,23,62,255):
    m=seed()
    m[0x2d03]=1
    frame(m,idx,bytes([2,sid,4])+bytes(5))
    for _ in range(3):
        case(m,0xf5bbc7)
        case(m,0xf69688)
        if word(m,0x3728)!=65535:case(m,'done',1)
for entry in (0xf69990,0xf699f7,0xf69691,0xf69736,0xf698b3):
 for state in range(9):
    m=request(0,0,1,1)
    m[0x2e62]=m[0x2e67]=state
    m[0x2e5d]=0;m[0x3716]=0
    put(m,0x2e5f,1);put(m,0x2e64,1);put(m,0x2e14,0x3000)
    put(m,0x2e69,0x3100);put(m,0x2e6d,8)
    case(m,entry)
# Inject a single invalid descriptor into the scratch table, never the image.
for at,data in ((0x7110,b'\x15'),(0x7110,b'\xff'),(0x7144,b'\x19'),
                (0x7144+7*21,b'\x00'),(0x71eb,bytes(4))):
    m=seed();m[at:at+len(data)]=data
    assert case(m,0xf5b2d9)==-0xf69c23
for mode in (0,1,2,4,8,16):
    m=request(16,4,2,mode)
    m[0x2d0e]=0;put(m,0x2d06,1);put(m,0x2d0a,2)
    case(m,0xf5bb5c)
for n in (0,1,2,3):
    m=seed();m[0x3716]=n;m[0x141]=n
    case(m,0xfd4b01)

for status in (0,16):
    for n in range(4):
        m=request(16,4,2,1)
        m[0x2cf0]=status;m[0x2d0e]=16;m[0x2cf2]=n%2;m[0x3005]=n//2
        case(m,0xf5bbd5)
for length in (2,3):
    for kind in (0,1):
        m=request(16,4,length,1,kind)
        case(m,0xf5bbc7)
        m=request(16,4,length,1,kind)
        m[0x71e7]=0
        case(m,0xf5bbc7)
for n in (0,1,2,3,4,5):
    m=request(16,4,2,1);put(m,0x2e14,0x3000)
    m[0x3005]=n;put(m,0x3011,0x3200);m[0x3016]=2
    case(m,0xf5b487,0x3010)
    for reason in (0,1,3):
        m=request(16,4,2,1);m[0x3005]=n
        case(m,0xf5b5f5,0x3000,bytes([reason])+bytes(15))
for state in (0,2,3,5,6,7,8):
 for flag in (0,1,2,4):
    for pci in (0x21,0x30,0x31):
        m=request(0,0,1,1);m[0x2e62]=state;m[0x2e67]=state
        m[0x2e63]=flag;m[0x2e68]=flag;m[0x2e5d]=0;m[0x2e66]=1
        put(m,0x2e14,0x3000);put(m,0x3004,0x3100);m[0x3100]=pci
        put(m,0x2e72,0x3200);put(m,0x2e76,23);m[0x2e78]=1
        case(m,0xf692ef,0x3000)

for bank,pc in ((244,0xac99),(244,0xac9b),(246,0x9c23),(246,0xa2e5)):
    assert run(p,bank,pc,seed(),isolated=1)[0]==pc
print('PASS structured C',sum(counts[hex(addr)] for addr in (0xf5b6e8,0xf5bbd5,0xf5bbc7)),'RAM/termination comparisons')
# Drive the selector and output subranges independently of scheduler phase.
for n in range(32):
    for addr in (0xf4b23f,0xe484a6,0xe38036,0xe48e26,0xe086f7,0xe28701,0xe287da,
                 0xf4998c,0xf499b3,0xf49a7e,0xf5b1e5,0xe38000,0xf3bfa8,0xf3bf18):
        m=seed()
        m[0x137f]=1;m[0x1376]=7;m[0x3404]=n;m[0x2cd1]=n%6;m[0x2cd9]=n%2
        m[0x3000]=n;m[0x3044]=1;m[0x3056]=1
        case(m,addr,0x3000 if addr in (0xf3bfa8,0xf3bf18) and n else n,bytes([0x31,0])+bytes(14))
for n in range(6):
 for cfg in (1,2):
    for addr in (0xe380c2,0xe382c3,0xe38451,0xe3860f,0xe38d98):
        m=seed();put(m,0x11f6,0x1800);m[0x136a]=1;m[0x1a27]=cfg
        m[0x15aa]=n;m[0x2005]=6;m[0x2015]=6;m[0x2cd1]=n
        m[0x1492]=n;m[0x1491]=n;m[0x147e]=n%2
        case(m,addr,0x3000)
for n in range(9):
    m=seed();m[0x2e67]=n
    case(m,0xf69635,0x3000,bytes([0x31,0,0,8])+bytes(12))
    m=seed();m[0x2e62]=3;put(m,0x3004,0x3100);m[0x3100]=0x21
    m[0x2e61]=n;m[0x2e78]=1;put(m,0x2e72,0x3200);put(m,0x2e76,30)
    case(m,0xf692ef,0x3000)
for length in (0,1,7,8,9,255,256,4095):
    m=seed();frame(m,1,bytes([16+(length>>8),length&255])+bytes(6))
# A competing update just before masking causes the second flag test to fail.
# The same event is supplied to both implementations. No elapsed time assumed.
for addr,field,bit in [(0xf69691,0x2e68,4),(0xf69736,0x2e63,2)]:
    m=seed();m[field]=bit;ref=m[:];left=[];right=[]
    def competing(d,sp):
        ref[field]&=255-bit;left.append(0xf880d2);return d
    @hook
    def mask(buf,pc,d,sp,ctx):
        right.append(pc)
        if pc==0xf880d2:buf[field]&=255-bit
        return d if pc in (0xf880d2,0xf880dd) else -1
    result=run(p,addr>>16,addr&65535,ref,hooks={(248,0x80d2):competing,(248,0x80dd):lambda d,sp:left.append(0xf880dd) or d},
               observe=lambda g,a,sp,d:vis.add((g,a)))
    rc=lib.network_exec(mem.from_buffer(m),p,addr,0,None,mask,None)
    assert rc==result and ref[:0x3d00]==m[:0x3d00] and ref[0x4000:]==m[0x4000:]
    assert left==right==[0xf880d2,0xf880dd]
    counts['competing']+=1

# Extend the same bounded oracle and the same coverage set.
extension=here/'verify_services.py'
exec(compile(extension.read_bytes(),str(extension),'exec'),globals().copy())

# Frozen before the diagnostic extension. No isolated samples count as path coverage.
with (here/'unseen.csv').open() as f:
    prior={(int(r['bank'],16),int(r['pc'],16)):int(r['length']) for r in csv.DictReader(f)}
assert len(prior)==997 and sum(prior.values())==2349
samples=[(0,0x1700,0x2100,0),(1,1,1,1),(0x80ff,0x1500,0x2000,2),(65535,0x1fff,0x2001,3)]
for (g,a),length in prior.items():
    for idx,(d,x,y,flags) in enumerate(samples):
        m=bytearray([idx*51])*65536
        m[0x3f00:0x3f10]=bytes([0x22+idx,0x33])*8
        ref=m[:]
        regs=(u*4)(d,x,y,0x3f00)
        want=run(p,g,a,ref,d,y=y,isolated=1,probe=(x,flags),hooks={(0,167):0})
        ret=lib.net_probe(mem.from_buffer(m),g*65536+a,regs,flags)
        assert want==(ret,*regs) and ref==m,(hex(g),hex(a),ops[g,a],idx,want,(ret,*regs))
print('PASS isolated',len(prior)*len(samples),'vectors on',sum(prior.values()),'previously unseen bytes')
prior_hit=sum(n for k,n in prior.items() if k in vis)
print('PASS baseline',prior_hit,'of 2349 reached from entries,',2349-prior_hit,'isolated only')
location=here.parent.parent/'docs/CanCore'
if location.is_dir():
    with (location/'diagnostic_gaps.csv').open('w',newline='',encoding='utf-8-sig') as f:
        writer=csv.writer(f)
        writer.writerow(['bank:pc','offset','opcode','bytes','hex','entry_path','isolated_cases'])
        for k,n in prior.items():
            pos=off(*k)
            writer.writerow(['%02X:%04X'%k,f'{pos:06X}',ops[k][0],n,p[pos:pos+n].hex(),int(k in vis),len(samples)])
    with (location/'diagnostic_unreached.csv').open('w',newline='',encoding='utf-8-sig') as f:
        writer=csv.writer(f)
        writer.writerow(['bank:pc','offset','opcode','bytes','hex','in_prior'])
        for k,(op,operands) in sorted(ops.items()):
            if k in vis or op=='targets':continue
            data=encode(k[1],op,operands)
            writer.writerow(['%02X:%04X'%k,f'{off(*k):06X}',op,len(data),data.hex(),int(k in prior)])

# No implicit service success for terminal firmware paths.
m=seed();m[0x351f]=0
net=Net(mem.from_buffer(m),p,hook(),None,trace())
assert lib.spas_net_run(c.byref(net),0xf98868,0,None)==-0xf4ac9b
# Count each encoded byte once, even if several test scenarios ran it.
sizes={k:len(encode(k[1],op,a)) for k,(op,a) in ops.items()}
total=sum(len(data) for _,_,_,data in regions)
assert sum(sizes.values())==total
rows=[['bank:entry','block','file_offset','bytes','executed_instruction_bytes','other_bytes','sha256']]
hit=0
for bank,start,tag,data in regions:
    keys=[(g,a) for g,a in ops if g==bank and start<=a<start+len(data)]
    pc=start
    for key in keys:
        assert key[1]==pc
        pc+=sizes[key]
    assert pc==start+len(data)
    count=sum(sizes[k] for k in keys if k in vis)
    hit+=count
    rows.append([f'{bank:02X}:{start:04X}',tag,f'{off(bank,start):06X}',len(data),count,len(data)-count,hashlib.sha256(data).hexdigest()])
assert hit==sum(sizes[k] for k in vis)
report=here.parent.parent/'docs/CanCore'
if report.is_dir():
    with (report/'network_bytes.csv').open('w',newline='',encoding='utf-8-sig') as out:
        csv.writer(out).writerows(rows)
# No external archive or device is needed by this test.
for key,size in [((245,0xbbd5),207),((245,0xb6e8),73)]:
    assert sum(sizes[k] for k in vis if k[0]==key[0] and key[1]<=k[1]<key[1]+size)==size
# The clock parameters here are examples, not measurements.
clock=(c.c_uint32*7)()
assert lib.spas_net_clocks(p,8000000,48000000,clock)==0
assert list(clock)==[16,16,13,96,2500,8000000,48000000]
assert p[off(249,0x8d18):off(249,0x8d18)+22]==bytes.fromhex('c6a87b0046c65f7b006efc00447c3557b300448c09c4')
assert p[0x57eac:0x57eb0]==bytes.fromhex('0484802b')
assert p[0x5ead6:0x5eadf]==bytes.fromhex('b6f0b8b745ed000540') and p[0x5f0b8]==127
class Sample(c.Structure):
    _fields_=[('request',c.c_uint64),('start',c.c_uint64),('finish',c.c_uint64),('vector',c.c_uint32)]
class Result(c.Structure):
    _fields_=[('last',c.c_uint64),('latency',c.c_uint64),('duration',c.c_uint64),('entry',c.c_uint32),('box',c.c_uint32)]
timeline=[['vector','entry','test','controller_instructions','ack_ordinal','mask_call_ordinals','restore_call_ordinals','return_pc']]
for v in range(0xffb0,0xffb8,2):
    stub=word(p,0x50000+v);entry=word(p,0x57f00+(v&255))
    assert p[0x50000+stub:0x50005+stub]==bytes([198,v&255,6,234,214])
    for n in range(16):
        m=seed();m[0x140]=2;m[0x141]=0;m[0x144]=n*17;m[0x351f]=3
        m[0x146]=6;m[0x147]=(n&3)*2
        put(m,0x160,word(m,0x7dd8+2*n) if 2<=n<14 else 0xffe0)
        if v==0xffb0 and n>=4:
            put(m,0x3728,1);put(m,0x372a,2)
            if n>=8:put(m,0x3718,1<<(n%11))
        m[0x16c]=8 if n%3 or n==9 else 0
        m[0x164:0x16c]=bytes(range(8))
        net=Net(mem.from_buffer(m),p,hook(),None,trace())
        ref=m[:];path=[];events=[]
        # Run with live diagnostic callbacks for non-diagnostic RX gates.
        def svc(target,d,sp):
            assert target==0xf0bc28,hex(target)
            save=ref[32768:49152]
            ref[32768:49152]=p[0x20000:0x24000]
            try:return run(p,240,0xbc28,ref,d&255,stack_top=sp-3)
            finally:ref[32768:49152]=save
        controller(p,253,entry,ref,events=events,sp=0x3fe0,service=svc,observe=lambda bank,pc:path.append((bank,pc)))
        sample=Sample(65500,65535,65540+n,v);res=Result()
        rc=lib.spas_net_irq(c.byref(net),c.byref(sample),c.byref(res))
        assert rc>=0 and res.entry==entry and (res.latency,res.duration)==(35,5+n),(v,n,rc)
        assert ref[:0x3d00]==m[:0x3d00] and ref[0x4000:]==m[0x4000:],(v,n,[(hex(i),ref[i],m[i]) for i in range(0x3d00) if ref[i]!=m[i]][:10])
        assert events==[k for k in net.trace if k]
        assert lib.spas_net_irq(c.byref(net),c.byref(sample),c.byref(res))==-1
        def where(raw):
            return ' '.join(str(i+1) for i,k in enumerate(path) if p[off(*k):off(*k)+len(raw)]==raw)
        assert p[off(*path[-1])]==11
        timeline.append([f'{v:04X}',f'{entry:04X}',n,len(path),(' '.join(str(i+1) for i,k in enumerate(path) if k in ((253,0x4895),(253,0x49e1))) if v==0xffb0 else where(bytes.fromhex('7b0144'))),where(bytes.fromhex('4a80d2f8')),where(bytes.fromhex('4a80ddf8')),f'{path[-1][1]:04X}'])
if report.is_dir():
    with (report/'diagnostic_irq.csv').open('w',newline='',encoding='utf-8-sig') as f:csv.writer(f).writerows(timeline)
print('PASS IRQ',len(timeline)-1,'controller paths, synthetic timestamps only')
print('PASS network',len(regions),'blocks',total,'bytes reassembled',hit,'executed opcode+operand bytes',total-hit,'other incl. tables')
print('PASS network comparisons',sum(counts.values()),'rx',counts['rx'],'fast',counts['fast'],'slow',counts['slow'],'done',counts['done'],'slot',counts['slot'])

