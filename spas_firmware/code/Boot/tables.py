"""Regenerate documentary tables using only the hashed local copy."""
import csv, hashlib
from pathlib import Path
from cpu import word,off
from encode import assemble
here=Path(__file__).resolve().parent
docs=here.parents[1]/'docs/Boot'
p=(here.parent/'input/P-Flash.bin').read_bytes()
if not __debug__ or hashlib.sha256(p).hexdigest()!='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b':
    raise RuntimeError('Expected the reviewed dump with assertions enabled')
def save(name,rows):
    with (docs/name).open('w',encoding='utf-8-sig',newline='') as out:
        csv.writer(out).writerows(rows)
def hx(n):return f'0x{n:04X}'
def fixed(a):return word(p,0x50000+a)
names={0xb0:'CAN0 송신',0xb2:'CAN0 수신',0xb4:'CAN0 오류',0xb6:'CAN0 웨이크업',
       0xc6:'PLL LOCK',0xf4:'XIRQ',0xf8:'미구현 명령 트랩',0xfa:'COP 리셋',
       0xfc:'클록 감시 리셋',0xfe:'리셋'}
names.update({0xee-2*i:'ECT '+str(i) for i in range(8)})
irq=[['벡터','원본 첫 진입','두 번째 표 위치','애플리케이션 진입','분류']]
for i in range(16,256,2):
    start=fixed(0xff00+i)
    if i<248:
        assert start==0xe886+(i-16)//2*5
        target=fixed(0x7f00+i)
        assert (target==0xd01c)==(i not in names)
        entry=hx(0x7f00+i)
    else:
        assert start==0xe2d0
        entry='';target=start
    irq.append([hx(0xff00+i),hx(start),entry,hx(target),names.get(i,'공통 처리')])
save('vectors.csv',irq)
schedule=[['슬롯','선택 조건','테이블 위치','래퍼','직접 CALL 대상 (페이지:PC)']]
blocks={label:(pc,b) for pg,pc,label,b in assemble()}
for i in [20,*range(20)]:
    pc,b=blocks['tick' if i==20 else 'slot%02d'%i]
    if i==20:
        b=b[0x8fdd-pc:]
        loc=''
    else:
        loc=hx(0x7c45+i*4)
        assert p[0x57c45+4*i:0x57c49+4*i]==pc.to_bytes(2,'big')+bytes([249,0])
    if i==19:targets='F9:8E09 및 F0:BC28 (조건부)'
    else:
        assert b[-1]==10 and len(b)%4==1 and all(b[j]==74 for j in range(0,len(b)-1,4))
        targets=' → '.join(f'{b[j+3]:02X}:{word(b,j+1):04X}' for j in range(0,len(b)-1,4))
    schedule.append(['공통' if i==20 else i,['tick 하위 2비트','4 tick','10 tick','20 tick','유휴','tick 갱신'][i//4],loc,f'F9:{pc:04X}',targets or 'RTC'])
save('schedule.csv',schedule)
ranges=[['인덱스','페이지','시작','끝 제외','파일 시작','바이트','분할 수','누적 검사값']]
total=chunks=v=0
for i in range(22):
    j=0x54000+i*7
    assert p[j:j+2]==bytes([129,1])
    pg=p[j+2];lo=word(p,j+3);hi=word(p,j+5)
    start=off(pg,lo);n=hi-lo
    assert start+n==off(pg,hi-1)+1
    total+=n;chunks+=(n+1023)//1024
    for x in p[start:start+n]:v=(((v*2)&255)|(v>>7))^x
    ranges.append([i,f'{pg:02X}',hx(lo),hx(hi),hx(start),n,(n+1023)//1024,f'{v:02X}'])
assert (total,chunks,v,p[0x5409a:0x5409c])==(307015,304,93,bytes([0,93]))
save('rom_scan.csv',ranges)
print('PASS 120 vectors / 20 slots + tick / 22 ROM ranges, 304 chunks, 307015 bytes, 5D')

