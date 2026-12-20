"""Offline review of a specific SPAS build. Run using python -B verify.py."""
from pathlib import Path
import csv, hashlib, re
from functools import reduce
from operator import xor
from sensor_cpu import SP, fixture, put, run, word

if not __debug__:
    raise RuntimeError("Run without -O")
base = Path(__file__).resolve().parent
p = (base.parent / "input/P-Flash.bin").read_bytes()
digest = hashlib.sha256(p).hexdigest()
assert digest == '2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
for name, number in [('hyundai_i30_2014',848), ('hyundai_2015_ccan',899), ('hyundai_can',899)]:
    dbc = (base.parents[1]/'docs'/'SensorMap'/f'{name}.dbc').read_text(encoding="latin1")
    block = re.split(r'(?m)^BO_ ',dbc)
    msg, = [s for s in block if s.startswith(f'{number} FATC')]
    for suffix,start in [('',24),('Sns',32)]:
        assert re.search(r'SG_ CR_Fatc_OutTemp'+suffix+r'\s*:\s*'+str(start)+r'\|8@1\+\s*\(0\.5,-40(?:\.0)?\)\s*\[-40(?:\.0)?\|60(?:\.0)?\]',msg)
    print(name,hex(number),'OutTemp B3, OutTempSns B4')
i=10
assert (word(p,0x57dd8+2*i)>>5,p[0x57df4+i],word(p,0x57e02+2*i),word(p,0x57e56+4*i),p[0x57e58+4*i]) == (0x350,8,0x36bc,0xa760,244)
assert [word(p,0x21e81+12*j+8) for j in (86,87)] == [0x5694,0x5695]
for raw in range(256):
    for other in (0,255):
        for bad in (0,1):
            m=fixture(p)
            m[0x2a94:0x2a96]=bytes((raw^255,85))
            v=bytes((23,69,91,raw,other,18,4))
            m[0x36bc:0x36c4]=v+bytes((reduce(xor,v)^bad,))
            run(p,244,0xa760,m,hooks={(240,0xbc28):0})
            assert m[0x2a94]==(raw^255 if bad else raw)
            t=raw//2-40
            assert m[0x2a95]==(85 if bad or raw>200 else t&255)
            if not bad:
                run(p,228,0x8283,m,hooks={(240,0xbd6a):0})
                assert m[0x2020]==(100+t if raw<=200 else 100)
print('0x350 1024 RX cases OK. Diagnostic service hooks stubbed.')
assert (word(p,0x57d54+18)>>5,p[0x57d6a+9],word(p,0x57d75+18))==(0x505,8,0x368b)

def display(ch,mode,fault=0):
    m=fixture(p)
    m[0x269a:0x26a8]=b'\xff'*14
    m[0x26bf:0x26cd]=b'\xff'*14
    m[0x1336:0x133a]=bytes([120,60,30,0])
    m[SP+16]=mode
    if ch>=0:put(m,(0x26bf if ch<6 else 0x269a)+2*(ch%6),20)
    run(p,244,0xb395,m,stop={(244,0xb446)},hooks={(240,0xbea1):fault})
    run(p,244,0xb523,m,stop={(244,0xb536)})
    run(p,244,0xa4fd,m)
    return m[0x2a4c:0x2a56].hex(),m[0x368b:0x3693].hex()

# DTC position labels externally cross-referenced. Pins from user's harness table.
# Remaining fields are hypotheses about the display tested against ROM below.
by_dtc={
 'C1376':('전방 좌측 측면','B9',16,0x2a4d),
 'C1375':('전방 좌측 바깥','B5',16,0x2a4d),
 'C1374':('전방 좌측 안쪽','B6',10,0x2a4c),
 'C1373':('전방 우측 안쪽','B7',13,0x2a4e),
 'C1372':('전방 우측 바깥','B8',19,0x2a4f),
 'C1377':('전방 우측 측면','B10',19,0x2a4f),
 'C1368':('후방 좌측 바깥','C5',32,0x2a52),
 'C1369':('후방 좌측 안쪽','C3',24,0x2a51),
 'C1370':('후방 우측 안쪽','C2',27,0x2a53),
 'C1371':('후방 우측 바깥','C4',35,0x2a54)}
rows=[]
for i in range(10):
    ch,sel=p[0x567a2+2*i:0x567a4+2*i]
    slot=16*(ch//6)+3*(ch%6)
    assert p[0x56aa8+slot%16]+6*(slot//16)==ch
    m=fixture(p)
    m[SP+11]=slot
    put(m,SP+1,0xff00)
    run(p,229,0x8f88,m,stop={(228,0x9230)})
    assert (m[SP-19+6],m[SP-19+5],m[SP-19+3])==(ch,i,p[0x567b7+sel])
    codes=set()
    for j,kind in enumerate([9,6,4,14]):
        m=fixture(p)
        m[SP+5]=i
        m[SP+4]=j
        run(p,228,0x9219,m,d=j,stop={(228,0x9230)})
        e=m[SP+3]
        assert e==p[0x567b7+13*j+sel]==p[0x21d3c+e]
        rec=0x21e81+12*e
        dc=word(p,rec+8)
        assert dc>>14==1 and p[rec+10]==kind
        codes.add(f'C{dc&0x3fff:04X}')
        if j==0: mask=word(p,rec+2)&0xffc
    dtc,=codes
    name,pin,bit,addr=by_dtc[dtc]
    assert mask==1<<(ch+int(ch<6))
    mode=int(ch in (6,11))
    for (key,flags,level) in [(ch,0,3),(-1,mask,7)]:
        a,b=display(key,mode if key>=0 else 0,flags)
        assert bytes.fromhex(a)[addr-0x2a4c]==level
        value=level<<bit
        if ch in (8,9): value|=level<<40
        if ch in (2,3): value|=level<<43
        assert int.from_bytes(bytes.fromhex(b),'little')==value
    if ch in (6,11):assert int(display(ch,0)[1],16)==0
    ram=(0x26bf if ch<6 else 0x269a)+2*(ch%6)
    rows.append((name,pin,ch,dtc,slot,f'0x{ram:04X}',f'0x{addr:04X}',bit,f'B{bit//8}.{bit%8}–{bit%8+2}'))
assert {r[2] for r in rows}=={1,2,3,4,6,7,8,9,10,11}
assert {r[3] for r in rows}==set(by_dtc)
rows.sort(key=lambda r:(r[2]<6,r[2]))
with (base/'sensor_map.csv').open('w',encoding='utf-8-sig',newline='') as f:
    w=csv.writer(f)
    w.writerow(['차량 기준 위치(진단표 대조)','커넥터(제공 핀표)','논리 채널','DTC','대표 경로 인덱스','표시 입력 RAM','표시 단계 RAM','0x505 시작 비트','0x505 표시 필드(0부터)'])
    w.writerows(rows)
print('10 channels / 40 DTC records / 10 display + 10 fault injections OK')
print(digest)
