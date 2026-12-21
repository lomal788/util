"""Synthetic RAM only. Run with verify.ps1. No device access."""
from pathlib import Path
import ctypes as c,hashlib,itertools,sys,csv
from cpu import run,off,word,put,fixture
if not __debug__:raise RuntimeError("Assertions required")
base=Path(__file__).resolve().parent
p=(base.parent/'input/P-Flash.bin').read_bytes()
sha=hashlib.sha256(p).hexdigest()
assert sha=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
print('SHA256',sha)
from encode import assemble
total=0
for pg,pc,label,b in assemble():
 a=off(pg,pc)
 assert b==p[a:a+len(b)],label
 print(f'{pg:02X}:{pc:04X} {label} {len(b)} bytes OK')
 total+=len(b)
assert total==586
print('Re-encoded',total,'bytes OK')
lib=c.CDLL(sys.argv[1])
B,W,I=c.c_uint8,c.c_uint16,c.c_int
for name,args,res in [('pwm_snapshot',[B,B,c.c_void_p],I),('profile_report',[],B),('profile_status_nibble',[B],B),('test_flag',[],B),
  ('profile_reset',[],None),('evaluate_cycle',[W],None),('refresh_inputs',[W,B],None),
  ('inspect_event',[I,I,c.c_uint,I,B],None)]:
 f=getattr(lib,name);f.argtypes=[c.c_void_p]+args;f.restype=res
def ptr(a):return (B*len(a)).from_buffer(a)
def emit(name,rows):
 with (base/name).open("w",encoding="utf-8-sig",newline="") as f:csv.writer(f).writerows(rows)
m=fixture(p)
# SID -> 7-byte service descriptor -> 10-byte local entry.
rows=[['SID','인덱스','서비스 레코드','처리기 인덱스','처리기 레코드','함수','분류']]
for sid in range(63):
 index=p[0x57100+sid]
 assert run(p,245,0xb889,m,sid)&255==index
 if index==255:continue
 record=0x5713f+7*index
 entry=p[record+5]
 sub=0x571e5+10*entry
 loc=f'{p[sub+8]:02X}:{word(p,sub+6):04X}'
 if sid==48:assert (index,entry,loc)==(14,18,'F6:A1B8')
 kind={0x10:'하위 분기 존재',0x17:'진단 조회 후보',0x18:'진단 조회 후보',
       0x30:'로컬 I/O 처리',0x31:'고정 오류 경로',0x22:'고정 오류 경로',0x3b:'별도 데이터 테이블'}.get(sid,'미분류')
 a=off(p[sub+8],word(p,sub+6))
 if p[a+2:a+11]==bytes.fromhex('4ab76cf54aba13f50a') and p[a]==0xc6:
    kind='고정 내부 오류값 0x%02X'%p[a+1]
 rows.append([f'0x{sid:02X}',index,f'0x{record:05X}',entry,f'0x{sub:05X}',loc,kind])
assert len(rows)==22 and p[0x5712f]==255
assert sum(p[0x572e8+8*j:0x572eb+8*j]==bytes.fromhex('823ff6') for j in range(44))==1
assert bytes.fromhex('4aa76ff9') in p[off(246,0x823f):off(246,0x824c)]
assert p[off(249,0xa7a8):off(249,0xa7ac)]==bytes.fromhex('1c133202')
assert p[off(244,0xab5b):off(244,0xab63)]==bytes.fromhex('f636ccc40f7b2a8c')
emit('services.csv',rows)
print('63 SID lookups, 21 entries, 0x30 -> F6:A1B8; 0x2F not mapped')
flags,state=0x1332,0x1333
n=m.copy();v=ptr(n)
status_rows=[['내부 상태','플래그 0x18 값','진단 표시','대체 경로 상태값']]
for s,f in itertools.product(range(256),range(0,32,4)):
 m[state]=n[state]=s;m[flags]=n[flags]=f
 a=run(p,249,0xa6fc,m)&255
 b=run(p,249,0xa69f,m,hooks={(249,0xb31c):13})&255
 assert a==lib.profile_report(v),(s,f,a,lib.profile_report(v))
 assert b==lib.profile_status_nibble(v,13),(s,f,b,lib.profile_status_nibble(v,13))
 assert run(p,249,0xa68f,m)&255==lib.test_flag(v)
 if f&4 and s<10:status_rows.append([s,hex(f&24),a,b])
emit('states.csv',status_rows)
print('2048 report / source / mode comparisons OK')
for f in range(256):
 m[flags]=n[flags]=f;m[state]=n[state]=9
 run(p,249,0xa859,m);lib.profile_reset(v)
 assert m[flags:state+1]==n[flags:state+1]
for health,lock,hold,initial in itertools.product([0,4096,65535,1],range(3),range(3),[0,255]):
 m[flags]=n[flags]=initial;m[0x2a61]=n[0x2a61]=hold
 run(p,249,0xa861,m,hooks={(240,0xbea1):health,(244,0xa289):lock})
 lib.refresh_inputs(v,health,lock)
 assert m[flags]==n[flags],(health,lock,hold,initial,m[flags],n[flags])
print('256 resets / 72 refreshed flag snapshots OK')
total=0
for s,f,fb in itertools.product(range(10),range(128),range(16)):
 m[state]=n[state]=s;m[flags]=n[flags]=f;m[0x2a8c]=n[0x2a8c]=fb
 put(m,0x1334,0x7a53);put(n,0x1334,0x7a53)
 run(p,249,0xa8a4,m)
 run(p,249,0xa948,m,hooks={(249,0xa610):0x738e})
 lib.evaluate_cycle(v,0x738e)
 assert m[flags:flags+4]==n[flags:flags+4],(s,f,fb,m[flags:flags+4].hex(),n[flags:flags+4].hex())
 total+=1
print(total,'cycle comparisons OK')

# Local handler test. Artificial pointers replace the ECU context. The final
# communication callback and peripheral side effects are never run.
ctx=0x2cf3;data=0x3000;reply=0x3100
put(m,ctx,data);put(m,ctx+4,reply)
hooks={(245,0xba13):0,(224,0xac48):7,(243,0x813a):0,(243,0x8156):0,(243,0x8061):0}
def compare(path,mode,amount,option,s,pwm,initial=0):
 m[data:data+3]=bytes([path,mode,option])
 put(m,ctx+2,amount);put(m,ctx+6,0)
 m[0x2cf2]=initial;m[reply+2]=0xfa
 m[0x11aa]=pwm;m[flags]=0xdf;m[state]=s;m[0x26f3]=int(bool(pwm))
 n=m.copy()
 run(p,246,0xa1b8,m,ctx,hooks=hooks)
 event={0:0,1:1,7:2}.get(mode,3)
 accepted=option<2 if path==0 else option==6
 lib.inspect_event(ptr(n),min(2,path),event,amount,accepted,1 if option else 2)
 for i in [0x2cf2,ctx+6,ctx+7,reply+2,0x11aa,flags,state,0x26f3]:
    assert m[i]==n[i],('handler',path,event,amount,s,pwm,initial,hex(i),m[i],n[i])
total=0
for path,mode,num,op,s in itertools.product(range(3),[0,1,2,7,255],range(5),[0,1,2,6,255],range(10)):
 compare(path,mode,num,op,s,s%3)
 total+=1
for i in range(256):
 for path in [0,1]:
    compare(path,i,2,0,i%10,i%3)
    compare(path,7,3,i,2,i%3)
    compare(path,7,3,i,7,i%3,17)
    total+=3
print(total,'local handler comparisons OK')

out=(B*7)()
total=0
for k,level,scale in itertools.product([0,1], [1,3,10,35,63,129,191], [4,47,75,93,187]):
 m=fixture(p);m[0x2fc6]=level
 run(p,246,0x9bd6,m,k,hooks={(224,0xac48):scale})
 assert lib.pwm_snapshot(ptr(m),m[0x11aa],scale,out)
 assert bytes(out)==m[0x2fba:0x2fc0]+bytes([m[0x2fcd]&8])
 total+=1
print(total,'PWM RAM snapshots OK')
for k in (0,1):
 m=fixture(p);m[0x2fc6]=63
 run(p,246,0x9bd6,m,k)
 assert lib.pwm_snapshot(ptr(m),m[0x11aa],75,out)
 assert bytes(out)==m[0x2fba:0x2fc0]+bytes([m[0x2fcd]&8])
print('PWM default-calibration paths (no stub) OK')
for f in (0,4):
 for v0 in (0,1,33,32767,32768,65535):
    m=fixture(p);m[flags]=f;put(m,0x1334,v0);put(m,0xbb48,0xa123)
    assert run(p,249,0xa6e5,m)==((10*v0)&65535 if f else 0xa123)
print('12 angle-source selection checks OK')

