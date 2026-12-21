"""Run through verify.ps1. Python 3.10+ x64. No device I/O."""
import csv,ctypes as c,sys,random,struct
from pathlib import Path
from hashlib import sha256
from collections import Counter
from machine import fixture,word,put,off,SP,run
from encode_more import assemble
if not __debug__: raise RuntimeError('Assertions required')
root=Path(__file__).resolve().parent
def digest(buf):return sha256(buf).hexdigest()
p,d=[(root.parent/'input'/(n+'-Flash.bin')).read_bytes() for n in 'PD']
assert len(p)==393216 and digest(p)=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
assert len(d)==32768 and digest(d)=='4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d'
report=['P '+digest(p),'D '+digest(d)]
rows=[];seen=set();blob=bytearray()
for pg,pc,name,buf in sorted(assemble()):
    start=off(pg,pc);stop=start+len(buf);raw=p[start:stop]
    assert len(raw)==len(buf)>0 and stop<=off(pg,0xbfff)+1
    delta=[i for i,(x,y) in enumerate(zip(raw,buf)) if x!=y]
    if delta:raise ValueError(f'{name} mismatch at {start+delta[0]:06x}')
    assert seen.isdisjoint(range(start,stop))
    seen.update(range(start,stop))
    rows.append([name,f'{pg:02X}:{pc:04X}',f'{start:06X}',len(buf),len(blob),digest(raw),digest(buf),len(delta)])
    blob.extend(buf)
report+=[f'{len(rows)} new regions, {len(blob)} bytes, 0 different. No padding. SHA256 '+digest(blob)]
old=root.parent/'StockStudy'
if (old/'regions.csv').is_file():
    prev=(old/'assembled_fragments.bin').read_bytes()
    earlier=set()
    for row in csv.DictReader((old/'regions.csv').open(encoding='utf-8-sig')):
        j=int(row['joined_offset']);i=int(row['offset_hex'],16);n=int(row['length'])
        assert p[i:i+n]==prev[j:j+n] and digest(prev[j:j+n])==row['rebuilt_sha256']
        earlier.update(range(i,i+n))
    assert len(earlier)==len(prev) and seen.isdisjoint(earlier)
    report.append(f'Previous fragments rechecked: {len(prev)}. Union {len(seen|earlier)}/{len(p)} bytes. Overlap 0.')
for i,mid,buf in [(9,0x505,0x368b),(10,0x390,0x36d4)]:
    assert (word(p,0x57d54+2*i)>>5,p[0x57d6a+i],word(p,0x57d75+2*i))==(mid,8,buf)
    report.append(f'TX {mid:03X} DLC 8 RAM {buf:04X}')
for i,mid,buf,fn in [(9,0x392,0x36cc,0xab20),(10,0x350,0x36bc,0xa760),(12,0x1f1,0x367b,0xa7a9)]:
    assert (word(p,0x57dd8+2*i)>>5,p[0x57df4+i],word(p,0x57e02+2*i),word(p,0x57e56+4*i),p[0x57e58+4*i])==(mid,8,buf,fn,244)
    report.append(f'RX {mid:03X} DLC 8 RAM {buf:04X} handler F4:{fn:04X}')
for pg,lo,hi in [(249,0xa610,0xa68f),(247,0xa07f,0xa0f1),(247,0x9faf,0xa017),(247,0xa1a9,0xa1ed),(248,0x84e5,0x85fe),(248,0x8640,0x8730),(244,0xab20,0xac92),(244,0xa760,0xa863),(244,0x9e88,0x9eed),(247,0x809a,0x82fe),(248,0x8780,0x893c),(248,0x8ea9,0x934f),(248,0x935e,0x941b)]:
    assert seen.issuperset(range(off(pg,lo),off(pg,hi)))
    report.append(f'Contiguous {pg:02X}:{lo:04X}..{hi-1:04X} {hi-lo} bytes')
dll=c.CDLL(sys.argv[1]);u=c.c_ubyte;w=c.c_uint16;ptr=c.c_void_p
def bind(name,signature):
    f=getattr(dll,name);f.argtypes=[dict(b=u,w=w,p=ptr)[a] for a in signature];f.restype=None if name=='tx_fields' else w
for name,sig in dict(echo_index='bb',echo_times10='bb',echo_offset='wb',mode_recode='bbb',mdps_frame='pppb',
    temp_frame='ppbb',feedback='bwwbb',wheel_mean='p',angle_source='bww',tx_fields='ppbbwb',qsin='pw',qcos='pw',qasin='pw',
    reference_point='pwppppbbp',signed_distance='pwww',mode_group='b').items():bind(name,sig)
count=Counter()
def check(name,a,b,*info):
    if a!=b:raise ValueError((name,a,b,*info))
    count[name]+=1
rng=random.Random(968807000)
B=lambda:rng.randrange(256)
W=lambda:rng.randrange(65536)
def array(v):return (u*len(v)).from_buffer_copy(v)
m=fixture(p)
for temp in [0,60,69,70,71,100,120,180,185]:
    for raw in range(256):
        m[0x2020]=temp;m[0x100f]=raw
        check('echo_index',dll.echo_index(raw,temp),run(p,240,0x97f4,m),raw,temp)
        check('echo_x10',dll.echo_times10(raw,temp),run(p,240,0x93d6,m,0x100f),raw,temp)
for spacing in [0,1,2,15,36,101,128,254,255]:
    for v in range(494):
        check('offset',dll.echo_offset(v,spacing),run(p,240,0x93ff,m,v,bytes([spacing])),spacing,v)
for a in [0,1,2,255]:
    for b in [0,1,2,255]:
        for i in range(256):
            m[0xac4c]=i
            run(p,241,0x89a0,m,stop={(241,0x89e0)},hooks={(224,0x833f):a,(224,0x9771):b})
            check('mode_pair',dll.mode_recode(i,a,b),m[0xac4c]*256+m[0xac4b],i,a,b)
for i in range(256):
    m[0xac4b]=i
    _,where,result=run(p,241,0x8a1b,m,stop=dict.fromkeys([(241,0x8aa1),(241,0x8a39),(241,0x8abb)]))
    check('mode_group',dll.mode_group(i),65535 if where==0x8aa1 else result&255,i)
for v in list(range(0,65536,65))+[1,127,128,16383,16384,16385,32767,32768,32769,49151,49152,49153,65535]:
    for name,pc in [('qsin',0xa398),('qcos',0xa3d1),('qasin',0xa61d)]:
        check(name,getattr(dll,name)(p,v),run(p,247,pc,m,v),v)
for i in range(512):
    x,y,h=W(),W(),W()
    if i<5:x,y,h=100,i-2,0
    base=0x2800
    for k,v in [(1,x),(3,y),(16,0),(18,0),(22,h)]:put(m,base+k,v)
    put(m,SP+31,base)
    run(p,248,0x90b3,m,y=base,stop={(248,0x912b)})
    check('projection',dll.signed_distance(p,x,y,h),word(m,0x33e7),x,y,h)
for i in range(512):
    x=([3001,3000,2999,2001,2000,1999,1001,1000,999,1,0,-1][i%12] if i<96 else rng.randint(-500,4000))&65535
    side=1+i%2;prev=6 if i%7==0 else 0
    def arc(cx,ax,bx):return struct.pack('>i6H',rng.choice([5000,-3000,1000,60000]),cx,W(),ax,W(),bx,W())
    def line():return struct.pack('>Hii',W(),0,rng.randint(-64000,64000))
    f,g,l,r=arc(3000,3000,2000),arc(0,0,1000),line(),line()
    for addr,data in [(0x23e0,f),(0x23d0,g),(0x23fa,l),(0x23f0,r)]:m[addr:addr+len(data)]=data
    out=(w*3)();put(m,0x243d,x);m[0x242c]=prev
    region=dll.reference_point(p,x,f,g,l,r,prev,side,out)
    ret=run(p,241,0xb492,m,side,bytes.fromhex('23fa23e023f023d03000'))
    check('reference_point',(region,*out),(ret&255,*struct.unpack_from('>3H',m,0x3000)),x,side,f,g)

for i in range(1024):
    buf=bytearray(rng.randbytes(8))
    buf[3]=i&255
    buf[7]=int(i%11==0)
    for val in buf[:7]:buf[7]^=val
    m[0x36bc:0x36c4]=buf
    state=array(rng.randbytes(2));m[0x2a94:0x2a96]=bytes(state)
    diag=2 if i%17==0 else 0
    run(p,244,0xa760,m,hooks={(240,0xbc28):0})
    run(p,228,0x8283,m,hooks={(240,0xbd6a):diag})
    t=dll.temp_frame(bytes(buf),state,diag,diag)
    check('rx350_to_2020',(t,bytes(state)),(m[0x2020],bytes(m[0x2a94:0x2a96])),buf)
for i in range(1024):
    buf=bytearray(rng.randbytes(8))
    if i%8==0:buf[5:7]=b'\xff\xff'
    if i%8==1:buf[6:8]=b'\xff\xff'
    m[0x367b:0x3683]=buf;m[0x2a5f]=0
    run(p,244,0xa7a9,m,stop={(244,0xa822)},hooks={(240,0xbc28):0})
    check('rx1f1_pre_filter',dll.wheel_mean(bytes(buf)),65535 if m[0x2a5f] else word(m,SP-8),buf)
edges=[0,1,2,3,10922,10923,16383,16384,16385,32766,32767,32768,32769,49152,65535]
for i in range(2048):
    buf=bytearray(rng.randbytes(8));timer=B()
    r=array(rng.randbytes(11));sticky=u(0)
    if i%2==0:buf[5]=(r[0]+1)&255
    if i%11==0:buf[1:3]=b'\xff\xff'
    if i%9==0:buf[0]=6
    if i<512:struct.pack_into('<H',buf,3,edges[i%len(edges)])
    buf[7]=(sum(buf[:7])+int(i%13==0))&255
    m[0x36cc:0x36d4]=buf;m[0x2a82:0x2a8d]=bytes(r);m[0x2a5e]=0;m[0x44]=timer
    run(p,244,0xab20,m,stop={(244,0xac8b)})
    err=dll.mdps_frame(bytes(buf),r,c.byref(sticky),timer)
    check('rx392_state',(err,bytes(r),sticky.value),(m[SP-9],bytes(m[0x2a82:0x2a8d]),m[0x2a5e]),buf)
    for arg in [0,1,2]:
        bypass=i%2;bias=W()
        put(m,0x359d,bias);m[0xbb72]=bypass
        check('feedback',dll.feedback(r[5],word(r,6),bias,bypass,arg),run(p,249,0x969a,m,arg),bytes(r),bias,bypass,arg)
for i in range(2048):
    buf=array(rng.randbytes(8));counter=u(i%256)
    flags=B();normal=W();alt=W();status=B();mode=B();tick=i%3
    m[0x36d4:0x36dc]=bytes(buf);m[0x2a8d]=counter.value
    m[0x1332]=flags;put(m,0xbb48,normal);put(m,0x1334,alt)
    run(p,244,0x9e88,m,hooks={(249,0xa69f):status,(249,0xa68f):mode,(253,0x4514):tick})
    dll.tx_fields(buf,c.byref(counter),status,mode,dll.angle_source(flags,normal,alt),tick)
    check('tx390_buffer_counter',(bytes(buf),counter.value),(bytes(m[0x36d4:0x36dc]),m[0x2a8d]),i)
bind('error_terms','pbwbwww')
bind('limit_step','pwwbww')
dll.limit_step.restype=None
for i in range(512):
    for heading,entry in enumerate([0x8ec4,0x8f72]):
        v=W();speed=W();di=[1,255,0][i%3]
        kp=W();kd=W();ki=W()
        m[0x33c8:0x33e7]=rng.randbytes(31);m[0x33c8]=i%3
        for addr in (0x1282,0x12a2,0x12a4):put(m,addr,W()>>1)
        state=array(m)
        def lookup(d,sp):
            assert d==speed and word(m,sp)==0x1264 and word(m,sp+4)==5
            return {0x126e:kp,0x1278:kd,0x1284:kp,0x1298:kd,0x128e:ki}[word(m,sp+2)]
        run(p,248,entry,m,0x3000,struct.pack('>HHB',v,speed,di),hooks={(247,0xa1a9):lookup})
        result=dll.error_terms(state,heading,v,di,kp,kd,ki)
        check('heading' if heading else 'lateral',(result,bytes(state[0x33c8:0x33e7]).hex()),(word(m,0x3000),m[0x33c8:0x33e7].hex()),i,v,kp,kd,ki)
    target=W();extra=W();speed=W();reset=int(i%13==0);lim1=W()>>1;lim2=W()>>1
    m[0x3396:0x33aa]=rng.randbytes(20)
    m[0x3000:0x3007]=struct.pack('>HHHB',target,extra,speed,reset)
    for addr in [0x1206,0x1208,0x120a,0x120c,0x122c,0x122e]:put(m,addr,W()>>1)
    state=array(m)
    def caps(d,sp):
        assert d==speed and word(m,sp)==0x1222 and word(m,sp+4)==5
        return {0x120e:lim1,0x1218:lim2}[word(m,sp+2)]
    run(p,248,0x8780,m,0x3000,hooks={(247,0xa1a9):caps})
    dll.limit_step(state,target,extra,reset,lim1,lim2)
    check('limiter',bytes(state[0x3396:0x33aa]).hex(),m[0x3396:0x33aa].hex(),i,target,extra,lim1,lim2)
bind('shadow_step','ppp')
for i in range(640):
    if i%10==0:
        m[0x3396:0x33fc]=rng.randbytes(102);m[0x33eb]=1
        m[0x1206:0x12c2]=rng.randbytes(188)
        for k in (0x120c,0x1282,0x12a2,0x12a4,0x122e,0x12c0):put(m,k,W()>>1)
        for axis in (0x1264,0x1222):
            for j,v in enumerate([0,100,700,2100,22000]):put(m,axis+2*j,v)
        for axis in (0x120e,0x1218):
            for j in range(5):put(m,axis+2*j,W()>>1)
        for j in range(38):
            put(m,0x2f5e+2*j,j*800);put(m,0x2f12+2*j,j*600+B())
    v=bytearray(rng.randbytes(39))
    v[0]=int(i%10!=0);v[31]=int(i%10 in (6,7));v[34]=int(i%10==8)
    put(v,35,[0,100,0,32768,32767,65535,W(),W(),0,W()][i%10])
    m[0x2800:0x2827]=v
    state=array(m)
    path=dll.shadow_step(state,p,bytes(v))
    run(p,248,0x935e,m,0x2800)
    delta=[(hex(j),state[j],m[j]) for j in range(0x3396,0x33fc) if state[j]!=m[j]]
    check('control_path_'+str(path),delta,[],i,v.hex(),m[0x33c6:0x33fc].hex(),bytes(state[0x33c6:0x33fc]).hex())
bind('selection_event','p')
bind('display_fields','pb')
dll.display_fields.restype=None
for a in [0,1,2]:
    for b in [0,1,2]:
        for flags in range(4):
            m[0x1377]=a;m[0x1370]=b;m[0xac4c]=0
            m[0xac5b]=(flags&1)<<7;m[0xac55]=(flags&2)<<5
            for i in range(9):
                state=array(m)
                dll.selection_event(state)
                run(p,241,0x896e,m,stop={(241,0x8a1b)},hooks={(244,0xba93):0,(244,0xbe4b):0,(247,0xb7cd):0})
                keys=[0xac4c,0xac4b,0xac5a,0xbb60]
                check('selection_event',[state[k] for k in keys],[m[k] for k in keys],a,b,flags,i)
for code in range(256):
    m[0x368b:0x3693]=rng.randbytes(8);m[0x2a56]=B();m[0x116c]=B()
    state=array(m)
    dll.display_fields(state,code)
    run(p,244,0x9efa,m,code)
    keys=[0x116c,0x2a56,*range(0x368b,0x3693)]
    check('tx505_display',[state[k] for k in keys],[m[k] for k in keys],code)
bind('load_record','ppb')
cal=[]
for rid in range(9):
    m=fixture(p)
    put(m,0x11f6,0x1800-0x234)
    j=0xd24f+rid*0x40a
    m[0x1800:0x1c0a]=p[j:j+0x40a]
    state=array(m)
    assert dll.load_record(state,p,rid)==1
    run(p,247,0x809a,m,hooks={(224,0x92d4):1})
    for low,high in [(0x1206,0x1230),(0x1264,0x12c6),(0x2f12,0x2faa)]:
        check('original_tables',bytes(state[low:high]).hex(),m[low:high].hex(),rid,hex(low))
    cal.append([rid,hex(j),*(word(m,k) for k in [0x1206,0x1208,0x120a,0x120c,0x12c0,0x2f5c,0x2fa8])])
    for i in range(72):
        v=bytearray(rng.randbytes(39));v[0]=1;v[31]=int(i%7==0);v[34]=0
        put(v,35,[0,1,99,100,101,200,300,499,500,800,801,65535][i%12])
        put(v,32,rng.randint(-5800,5800))
        m[0x2800:0x2827]=v
        state=array(m)
        path=dll.shadow_step(state,p,bytes(v))
        run(p,248,0x935e,m,0x2800)
        check('control_original_tables',bytes(state[0x3396:0x33fc]).hex(),m[0x3396:0x33fc].hex(),rid,i,path)
with (root/'control_tables.csv').open('w',newline='',encoding='utf8') as f:
    writer=csv.writer(f)
    writer.writerow('id rom_offset 1206 1208 120A 120C 12C0 y37 x37'.split())
    writer.writerows(cal)
bind('control_cycle','ppbbwb')
for i in range(288):
    if i%32==0:
        m=fixture(p);put(m,0x11f6,0x1800-0x234)
        j=0xd24f+(i//32)*0x40a
        m[0x1800:0x1c0a]=p[j:j+0x40a]
        run(p,247,0x809a,m,hooks={(224,0x92d4):1})
    for k in (0x330d,0x3294,0x30b0,0x3129,0x31a2,0x321b,0x2ca8,0x2a35,0x36d4):
        m[k:k+8]=rng.randbytes(8)
    m[0xbb60]=i%2;m[0xbb4f]=m[0xbb50]=i//2%2
    m[0xbb58]=[0,2,3,4,5][i//4%5]
    m[0x2a61]=int(i%13==0);m[0xaec7]=int(i%8==0)
    put(m,0xaec4,W());put(m,0xbb59,W()%1000)
    en=int(i%9!=0);direction=[1,255,0][i%3];alt=W();flag=int(i%11==0)
    status=B();mode=B();tick=i%2
    buf=bytearray(rng.randbytes(8))
    buf[5]=(m[0x2a82]+1)&255;buf[7]=sum(buf[:7])&255
    m[0x36cc:0x36d4]=buf
    state=array(m)
    run(p,244,0xab20,m,hooks={(240,0xbc28):0})
    run(p,247,0x81b6,m,hooks={(249,0xb38f):en,(246,0xa8e0):direction,(244,0x998c):alt,(244,0x9a7e):flag})
    run(p,244,0x9e88,m,hooks={(249,0xa69f):status,(249,0xa68f):mode,(253,0x4514):tick})
    R=lambda a:c.byref(state,a)
    dll.mdps_frame(bytes(buf),R(0x2a82),R(0x2a5e),m[0x44])
    assert dll.control_cycle(state,p,en,direction,alt,flag)
    dll.tx_fields(R(0x36d4),R(0x2a8d),status,mode,word(state,0xbb48),tick)
    delta=[(hex(k),state[k],m[k]) for a,b in [(0x2a82,0x2a8e),(0x3396,0x33fc),(0xbb48,0xbb4c),(0x36d4,0x36dc)] for k in range(a,b) if state[k]!=m[k]]
    check('rx392_control_tx390',delta,[],i)
# F7:81B6 full entry, including initialization and real getter bodies.
# Compare every projected state byte except the interpreter's scratch stack.
bind('control_from_ram','pp')
def ram_cycle(m,label):
    state=array(m)
    tag=dll.control_from_ram(state,p)
    run(p,247,0x81b6,m)
    actual=bytes(state)
    if m[:0x3d00]!=actual[:0x3d00] or m[SP:]!=actual[SP:]:
        raise ValueError((label,tag,[(hex(k),m[k],actual[k]) for k in range(65536)
                         if not 0x3d00<=k<SP and m[k]!=actual[k]][:12]))
    count['ram_control_path_'+str(tag)]+=1
    return tag
for rid in range(9):
    m=fixture(p)
    m[0x1000:0x3c00]=rng.randbytes(0x2c00)
    m[0xbb47]=0;m[0x136a]=0
    put(m,0x11f6,0x1800-0x234)
    start=0xd24f+rid*0x40a
    m[0x1800:0x1c0a]=p[start:start+0x40a]
    assert ram_cycle(m,(rid,'empty'))==6
    m[0x136a]=1
    assert ram_cycle(m,(rid,'init'))==5
    for n in range(192):
        group=rng.choice((0,2,3,4,5))
        m[0xbb58]=group;m[0xbb43]=rng.choice((0,1,2,3,4,255))
        m[0xbb4f]=rng.randrange(2);m[0xbb50]=rng.randrange(2)
        for k in (0x3404,0x1364,0x242e,0x18ca,0xae8e,0xbb60,0x2a87,0xbb72):
            m[k]=rng.randrange(2)
        m[0x2a7f]=rng.randrange(4);m[0x3400]=rng.choice([1,1,1,0,2])
        m[0xbb38]=rng.choice([0,1,255]);m[0x33bb]=rng.choice([0,1,255])
        m[0x2a61]=int(n%7==0)
        for k in (0x2c14,0x1bdc,0xaec7):m[k]=int(rng.randrange(4)==0)
        for k in (0x2c0c,0x1be0,0xaec4,0x359d,0x2a88):put(m,k,W())
        for k in (0x330d,0x3294,0x30b0,0x3129,0x31a2,0x321b,0x2ca8,0x2a35):
            m[k:k+8]=rng.randbytes(8)
        put(m,0xbb59,rng.choice([0,1,99,100,101,500,32767,32768,65535,W()]))
        old=m[0x33f4:0x33f8]
        tag=ram_cycle(m,(rid,n,group,m[0xbb43]))
        assert 1<=tag<=4 and word(m,0x33f4)==word(m,0xbb48)
        if tag==2:assert old==m[0x33f4:0x33f8]
for i in range(1,7):assert count['ram_control_path_'+str(i)]>0
from verify_flow import verify_flow
verify_flow(dll,p,count)
from verify_choices import verify_choices
verify_choices(dll,p,d,count)
from verify_source import verify_source
verify_source(dll,p,d,count)
from verify_origin import verify_origin
verify_origin(dll,p,d,count)
from verify_decision import verify_decision
verify_decision(dll,p,d,count)
from verify_peripheral import verify_peripheral
verify_peripheral(dll,p,d,count)
report+=['C11 vs P-based subset interpreter (synthetic state, library models and stubs)']
report+=[f'PASS {name} {n}' for name,n in count.items()]
report+=[f'Total cases {sum(count.values())}. Not a C-to-HCS12X rebuild or system-level equivalence.']
(root/'fragments.bin').write_bytes(blob)
with (root/'regions.csv').open('w',newline='',encoding='utf8') as f:
    writer=csv.writer(f)
    writer.writerow('name page_pc offset_hex length joined_offset rom_sha256 rebuilt_sha256 differing_bytes'.split())
    writer.writerows(rows)
(root/'verification.txt').write_text('\n'.join(report)+'\n',encoding='utf8')
print('\n'.join(report))

