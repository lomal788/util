"""Offline C differential checks against instructions fetched from the archive copy."""
from verify_choices import fixture,run,word,put,check,buf
from pathlib import Path
from collections import Counter
import csv,ctypes as c,random,struct
import lower_source
base=Path(__file__).resolve().parent
def pose(m,a,x,y,t):
 import math
 angle=t*math.pi/32768
 for j,v in enumerate([x,y,t,round(16384*math.cos(angle)),round(16384*math.sin(angle))]):put(m,a+2*j,v)
def routes(lib,p,count):
 rng=random.Random(200)
 seq=Counter()
 for j in range(130):
  m=fixture(p);m[0x1034:0x1348]=p[0x550e7:0x553fb]
  for i in range(18):put(m,0x105c+2*i, [4800,2000,3500,4000,2000,5100,1000,250,50,20,300][i%11])
  put(m,0x1196,2650)
  m[0x3000]=1;m[0x3004]=j%2
  put(m,0x3007,0x3100);put(m,0x3009,0x3200);m[0x3100]=1;m[0x3102]=2
  m[0x3404]=1
  pose(m,0x3103,rng.randrange(-5000,5000),rng.randrange(-4000,4000),rng.randrange(-15000,15000))
  put(m,0x3200,100);put(m,0x3202,50);put(m,0x3206,0)
  a=m[:]
  try:
   run(p,230,0xbe04,m,0x3000)
   ret=lib.source_route(buf.from_buffer(a),p,0xbe04,0x3000)
   assert ret==0,(j,ret)
   check(m,a,('cycle',j))
  except Exception as err:raise AssertionError(j) from err
  seq[m[0x1a06],m[0x1a14],m[0x2c29],m[0x2c2a]]+=1
  count['route_cycle_dir_%02x_count_%d'%(m[0x1a06],m[0x2c29])]+=1
 assert any(k[2] for k in seq)
 for j in range(100):
  m=fixture(p);m[0x3000:0x307e]=rng.randbytes(126)
  m[0x3000]=1 if j%2 else 255;m[0x3001]=1+j//2%4
  m[0x2c2a:0x2ca6]=bytes([0xab])*124
  a=m[:]
  run(p,245,0x98b8,m,0x3000)
  assert lib.source_route(buf.from_buffer(a),p,0x98b8,0x3000)==0
  check(m,a,('install',j))
  n=m[0x3001]*31
  assert m[0x2c2a:0x2c2a+n]==m[0x3002:0x3002+n] and m[0x2c2a+n:0x2ca6]==bytes([0xab])*(124-n)
  count['install_31B']+=1
 for j in range(100):
  m=fixture(p);put(m,0x105c,3800);put(m,0x105e,5000)
  pose(m,0x3000,100,20,j*260)
  put(m,0x300a,j*300);put(m,0x300c,1 if j%2 else 65535)
  a=m[:]
  run(p,229,0xa6bd,m,0x18d6,struct.pack('>HHHH',0x3000,j*300,0x105c,word(m,0x300c)))
  assert lib.source_route(buf.from_buffer(a),p,0xa6bd,0x3000)==0
  check(m,a,('arc',j));count['make_arc']+=1

def receive(lib,p,count):
 rng=random.Random(3894)
 with (base/'rx_source.csv').open('w',newline='') as f:
  w=csv.writer(f);w.writerow(['slot','ID','DLC','RAM','pre','post'])
  for i in range(14):
   def fn(pos):
    a=pos+i*4
    return f'{p[a+2]:02X}:{word(p,a):04X}'
   w.writerow([i,'%03X'%(word(p,0x57dd8+i*2)>>5),p[0x57df4+i],'%04X'%word(p,0x57e02+i*2),fn(0x57e1e),fn(0x57e56)])
 for i in [3,6]:
  for val in range(256):
   m=fixture(p);m[word(m,0x7e02+i*2)]=val;a=m[:]
   run(p,244,word(m,0x7e56+i*4),m,hooks={(240,0xbc28):0})
   lib.choices_rx(buf.from_buffer(a),word(m,0x7dd8+2*i)>>5)
   gate=run(p,244,0xa2f5 if i==3 else 0xa37c,m)
   assert (gate&255)==lib.source_gate(buf.from_buffer(a),word(m,0x7dd8+2*i)>>5)
   check(m,a,('rx',i,val));count['rx_slot_'+str(i)]+=1
 for i in [0,1]:
  for n in range(16):
   for dest in (0,0x3300):
    m=fixture(p);put(m,0x3004,0x3100);m[0x3100]=n;m[0x3101:0x3108]=rng.randbytes(7);a=m[:]
    run(p,246,word(m,0x7e1e+i*4),m,0x3000,hooks={(245,0xb3b8):dest,(245,0xb502):dest,(246,0x9c09):0,(246,0x9c11):0,(246,0x9a4b):0})
    assert lib.source_frame(buf.from_buffer(a),word(m,0x7dd8+2*i)>>5,0x3100,dest)==int(bool(dest) and 0<n<=7)
    check(m,a,('frame',i,n,dest));count['single_frame']+=1
 for key in (224,209):
  for n in range(6):
   for access in (0,4,16,20):
    for err in (0,1):
     m=fixture(p);put(m,0x3000,0x3100);put(m,0x3002,n)
     m[0x3100:0x3104]=bytes([key,67,6,17]);m[0x3200]=68;a=m[:];errors=[]
     def read(ptr,sp):m[ptr]=m[0x3200];return err
     def error(d,sp):errors.append(d&255);return 0
     run(p,246,0x8894,m,0x3000,hooks={(246,0xa353):access,(224,0x9833):read,(245,0xb651):0,(245,0xba13):0,(245,0xb76c):error})
     status=lib.source_setting(buf.from_buffer(a),0x3000,access,0x3200,err)
     assert status==(errors or [120])[0],(status,errors,key,n,access,err)
     check(m,a,('stage',key,n));count['stage_%02X'%status]+=1
 for j in range(240):
  m=fixture(p);m[0x11a5]=1;m[0x1176]=j%3;m[0x1177]=j//3%2
  m[0x2e3c:0x2e3f]=bytes([j%8,rng.randrange(256),255])
  a=m[:]
  for t in range(9):
   if t in (2,4):m[0x1380]=a[0x1380]=9;m[0x136d]=a[0x136d]=0
   run(p,246,0x87e6,m,hooks={(245,0xba13):0,(245,0xb76c):0,(224,0x8443):t%2})
   lib.source_task(buf.from_buffer(a),t%2)
   check(m,a,('task',j,t));count['config_task_'+str(m[0x11a5])]+=1


def records(lib,p,count):
 rng=random.Random(192)
 for pc in (0x8c67,0x8cd8):
  for j in range(144):
   m=fixture(p);key=rng.randrange(379);pg=rng.randrange(36);slot=rng.randrange(25)
   m[0x2e53]=slot;m[0x2e54]=pg
   data=b''.join(bytes([255,255]) if (j>>i)&1 else rng.randbytes(2) for i in range(4))
   m[0x3000:0x3008]=data;put(m,0xaec9+2*key,0x0203)
   a=m[:];trace=(c.c_ubyte*24)();seen=bytearray(24)
   faults=[j//16%3,j//48];pending=faults[:]
   def observe(bank,loc,sp,d):
    if bank!=226:return
    at=12*(2-len(pending))
    if loc in (0x8199,0x8246):
     seen[at:at+2]=m[0x10a:0x10c]
    if loc in (0x81b6,0x8258):
     i=at+4+2*seen[at+2];seen[i:i+2]=m[0x10a:0x10c];seen[at+2]+=1
    if loc in (0x8193,0x8240):seen[at+3]=m[0x10a]
   status=run(p,246,pc,m,key,struct.pack('>HHH' if pc==0x8c67 else '>HBB',0x3000,pg,slot),hooks={(226,0x8056):lambda d,s:pending.pop(0)},observe=observe)
   result=lib.source_record(buf.from_buffer(a),key,0x3000,*faults,trace)
   assert seen==bytes(trace),(hex(pc),j,seen.hex(),bytes(trace).hex())
   assert result==(status&255) and m[0xaec9:0xb1bf]==a[0xaec9:0xb1bf]
   count['storage_words_status_'+str(result)]+=1
 for i in range(900):
  m=fixture(p);m[0x2e54],m[0x2e53]=divmod(i,25);a=m[:]
  run(p,246,0x89f1,m);lib.source_cursor(buf.from_buffer(a))
  check(m,a,('cursor',i));count['cursor']+=1

def history(lib,p,d,count):
 mem=bytearray([255]*4096);slots={}
 for i in range(0x1200,0x2800,256):
  assert d[i:i+4]==bytes.fromhex('f93f0006') and word(d,i+4)==0xe5+(i-0x1200)//256
  for j in range(i+6,i+256,10):
   k=word(d,j)
   if k<379:
    mem[k*8:k*8+8]=d[j+2:j+10];slots.setdefault(k,[]).append(j)
 lib.source_crc.restype=c.c_uint16
 with (base/'source_history.csv').open('w',newline='') as f:
  w=csv.writer(f);w.writerow(['block','mirror','revision','payload_slot','trailer_slot','last_8_bytes','stored','ROM','C'])
  for index,z in enumerate((0,408,816,1928)):
   n=392 if z<816 else 1096
   key=(z+n)//8-1
   assert len(slots[key])==len(slots[key+1])
   if not index:assert len(slots[key])==18
   if index%2:assert mem[z:z+n+8]==mem[z-n-16:z-8]
   for rev,(x,y) in enumerate(zip(slots[key],slots[key+1])):
    m=fixture(p);m[0x3000:0x3000+n]=mem[z:z+n-8]+d[x+2:x+10]
    got=lib.source_crc(buf.from_buffer(m),0x3000,n)
    expected=run(p,240,0x8000,m,2,struct.pack('>HH',0x3000,n))
    assert expected==got==word(d,y+2),(index,rev,expected,got,word(d,y+2))
    w.writerow([4+index//2,index%2,rev+1,f'{x:04X}',f'{y:04X}',d[x+2:x+10].hex(),f'{word(d,y+2):04X}',f'{expected:04X}',f'{got:04X}'])
    count['crc_backup_block_'+str(4+index//2)]+=1
 assert mem[377:386]==bytes.fromhex('430102'*3)
 return mem,slots

def commit(lib,p,d,count):
 mem,slots=history(lib,p,d,count)
 for i in range(3):
  m=fixture(p);m[0x2f0f]=6;m[0x137c:0x137f]=mem[377:380];a=m[:]
  dst=0x3925+3*i
  ret=run(p,246,0xbe47,m,0x137c,struct.pack('>HB',dst,3))
  assert lib.source_shadow(buf.from_buffer(a),dst)==(ret&255)==1
  check(m,a,('shadow',i));count['shadow_request']+=1
 for i in range(22):
  k=4 if i<20 else 5
  n=392 if k==4 else 1096
  z=0 if k==4 else 816
  src=word(p,0x50000+0x7466+23*k)
  m=fixture(p);m[0x2bf3]=k;m[0x2bf7]=1;put(m,0x2ba5+14*k,src|0xc000)
  m[src:src+n]=mem[z:z+n];m[0x2e53]=24;m[0x2e54]=35
  if i<17:
   x=slots[48][i+1];m[src+n-8:src+n]=d[x+2:x+10]
   m[0x2e54],r=divmod(x-0x606,256);m[0x2e53]=r//10
  else:
   m[src+20]^=i
   if i in (18,21):put(m,0x2ba9+14*k,16);put(m,0x2bab+14*k,8)
  for j in range(36):put(m,0xb1bf+6*j,0xf93f)
  def copy(dest,s):
   length=word(m,s+4)*2;start=word(m,s)&16383
   m[dest:dest+length]=m[start:start+length];return 0
  def old(key):
   if i<17 and key in (48,49,99,100):
    off=slots[key][i];return bytes(d[off+2:off+10])
   return bytes(mem[key*8:key*8+8])
  def lookup(key,s):
   addr=word(m,s);m[addr:addr+8]=old(key);return 0
  a=m[:];A=buf.from_buffer(a)
  assert lib.source_prepare(A,0)==0
  for mirror in range(2):
   run(p,246,0x8d48,m,hooks={(245,0x8968):copy,(226,0x8079):0,(246,0x8b47):lookup,(245,0x893b):0,(226,0x8056):0})
   changed=[]
   while word(a,0x2e4d):
    key=word(a,0x2e51);trace=(c.c_ubyte*24)()
    result=lib.source_step(A,old(key),trace)
    assert result in (0,1)
    if result:
     changed.append(key)
     if i<17:
      out=bytearray([255]*10);at=slots[key][i+1]
      for h in (0,12):
       start=word(trace,h)-word(trace,12);size=trace[h+2]*2
       if size:out[start:start+size]=bytes(trace[h+4:h+4+size])
      assert out==d[at:at+10],(i,mirror,key,out.hex())
      count['slot_content_10B']+=1
      assert at==word(trace,12) and (not trace[2] or at+2<=word(trace,0)<=at+8)
      count['slot_address_match']+=1
   if i<17:assert changed==[48+mirror*51,49+mirror*51]
   assert lib.source_finish(A)==0
   for x,y in [(0x2b9f,0x2bf8),(0x2e44,0x2e55),(0xaec9,0xb1bf),(0xb6e7,0xb6e7+n+8)]:
    assert a[x:y]==m[x:y],(i,mirror,[(hex(j),a[j],m[j]) for j in range(x,y) if a[j]!=m[j]][:12])
   count['commit_pass']+=1

def verify_source(lib,p,d,count):
 assert lower_source.generate()==(base/'source.inc').read_text(encoding='utf8')
 receive(lib,p,count)
 records(lib,p,count)
 commit(lib,p,d,count)
 routes(lib,p,count)
 bridge(lib,p,count)
 replicate(lib,p,d,count)

def bridge(lib,p,count):
 rng=random.Random(100)
 for j in range(80):
  m=fixture(p);m[0x1034:0x1348]=p[0x550e7:0x553fb]
  for i in range(18):put(m,0x105c+2*i,[4800,2000,3500,4000,2000,5100,1000,250,50,20,300][i%11])
  put(m,0x1196,2650)
  for i in range(38):
   put(m,0x2f12+2*i,i*500);put(m,0x2f5e+2*i,i*110)
  m[0x3405]=int(j%8!=7);m[0x3404]=int(j%8!=6);m[0x2a61]=j%2
  m[0x1a20]=1+j%2;m[0x1a22]=2;put(m,0x2a44,0x31ff)
  pose(m,0x1a23,rng.randrange(-5000,5000),rng.randrange(-4000,4000),rng.randrange(-15000,15000))
  put(m,0x3200,100);put(m,0x3202,50);put(m,0x3206,0)
  s=0x3f00
  put(m,s+1,rng.randrange(-1500,1500));m[s+14]=j%2;m[s+25]=255 if j%3 else 1;put(m,s+26,j*5)
  a=m[:]
  run(p,244,0x9116,m,stop={(244,0x9189)})
  assert lib.source_input(buf.from_buffer(a),p,s)==0
  assert m[s+1:s+28]==a[s+1:s+28],(j,m[s+1:s+28].hex(),a[s+1:s+28].hex())
  check(m,a,('bridge',j));count['F4_to_route']+=1

def replicate(lib,p,d,count):
 # Boot pointer and 428 classification. Explicit service boundaries.
 logical=bytearray([255]*816)
 for page in range(0x1200,0x2800,256):
  for pos in range(page+6,page+256,10):
   key=word(d,pos)
   if key<102:logical[key*8:key*8+8]=d[pos+2:pos+10]
 for freq in (10,11):
  m=fixture(p);put(m,0x11f6,0x3734);m[0x2f0f]=6;m[0x1380]=9;m[0x1176]=1
  m[0x37ac:0x3934]=logical[:392]
  a=m[:];A=buf.from_buffer(a)
  for i in range(freq):
   run(p,244,0xa9e7,m);lib.choices_rx(A,0x428)
  def fetch(ptr,s):m[ptr:ptr+3]=m[0x3925:0x3928];return 0
  for i in range(52):
   run(p,244,0x9bc7,m,hooks={(224,0x9833):fetch})
   lib.choices_poll(A,bytes.fromhex('430102'),0)
   check(m,a,('poll',freq,i))
  assert m[0x136d]==(freq==11)
  if freq==10:continue
  run(p,224,0x8dbe,m,stop={(224,0x8e76)})
  assert lib.source_replicate(A)==0
  check(m,a,'pending')
  for i in range(4):
   run(p,224,0x8d9f,m,stop={(224,0x8d9c),(224,0x8e76)},hooks={(227,0xbce0):0})
   assert lib.source_replicate(A)==(i==3)
   check(m,a,('replicate',i))
   if i==3:break
   # Supply the scheduler's job selection and successful ready-page services.
   for t in (m,a):
    t[0x2bf3]=4;t[0x2bf7]=1
    for page in range(36):put(t,0xb1bf+6*page,0xf93f)
   def copy(dest,s):m[dest:dest+392]=m[0x37ac:0x3934];return 0
   def lookup(key,s):
    ptr=word(m,s);m[ptr:ptr+8]=logical[8*key:8*key+8];return 0
   assert lib.source_prepare(A,0)==0
   for mirror in range(2):
    run(p,246,0x8d48,m,hooks={(245,0x8968):copy,(226,0x8079):0,(246,0x8b47):lookup,(245,0x893b):0,(226,0x8056):0})
    while word(a,0x2e4d):
     k=word(a,0x2e51);ptr=0xb6e7+2*word(a,0x2e4f)
     changed=lib.source_step(A,bytes(logical[k*8:k*8+8]),(c.c_ubyte*24)())
     assert changed in (0,1)
     if changed:logical[8*k:8*k+8]=a[ptr:ptr+8]
    assert lib.source_finish(A)==0
    for x,y in [(0x2b9f,0x2bf8),(0x2e44,0x2e55),(0xaec9,0xb1bf),(0xb6e7,0xb877)]:assert m[x:y]==a[x:y]
    # Only the instruction emulator changes the mock registers.
    for x,y in [(0,0x200),(0x138a,0x138e)]:m[x:y]=a[x:y]
   for t in (m,a):t[0x2bd7]=0
  assert m[0x3925:0x392e]==bytes.fromhex('430101'*3) and m[0x1380]==4
  assert logical[:400]==logical[408:808] and logical[377:386]==bytes.fromhex('430101'*3)
  count['poll_to_vote']+=1
