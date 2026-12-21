"""Offline report for the specific SPAS archive. No device I/O or flash writes."""
from pathlib import Path
import csv, re, hashlib, zipfile, json, sys
from collections import defaultdict
if not __debug__: raise RuntimeError('asserts required')
base=Path(__file__).resolve().parent
root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else base.parent
p,d=[(root/'input'/name).read_bytes() for name in ('P-Flash.bin','D-Flash.bin')]
sha=lambda b:hashlib.sha256(b).hexdigest()
assert len(d)==32768 and sha(d)=='4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d'
assert len(p)==393216 and sha(p)=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
log=['P '+sha(p),'D '+sha(d)]
archive=root.parent.parent/'SPAS_20261220_173008_original.zip'
if archive.is_file():
 with zipfile.ZipFile(archive) as z:
    assert z.read('P-Flash.bin')==p and z.read('D-Flash.bin')==d
    log.append('Archive == analysis P & D: 425984 bytes OK')
def hx(a):return f'0x{a:04X}'
def asc(b):return ''.join(chr(c) if 32<=c<127 else '.' for c in b)
def emit(name,rows):
 with (base/name).open('w',encoding='utf-8-sig',newline='') as f:
    csv.writer(f).writerows(rows)
def block(a):return d[a:a+256]
assert block(0)==block(256) and block(512)==block(768)
assert all(block(a)==b'\xff\xff\x00\x07'+bytes([255])*252 for a in range(0x600,0x1200,256))
assert all(block(a)==b'\xff\xff\x00\x06'+bytes([255])*252 for a in (0x2800,0x2900))
assert set(d[0x2a00:])=={255}
pages=[['물리 오프셋','첫 6바이트','FF 이외 바이트 수','ASCII 일부']]
for a in range(0,len(d),256):
 b=block(a)
 pages.append([hx(a),b[:6].hex(' '),256-b.count(255),' / '.join(map(asc,re.findall(rb'[ -~]{5,}',b)))])
emit('pages.csv',pages)
rows=[['물리 오프셋','원본 16바이트','ASCII','BE16 × 8']]
for a in range(0,len(d),16):
 b=d[a:a+16]
 rows.append([hx(a),b.hex(' ').upper(),asc(b),' '.join(str(int.from_bytes(b[i:i+2],'big')) for i in range(0,16,2))])
emit('full.csv',rows)
slots=[['슬롯 물리 주소','페이지 순번 필드','ID','논리 시작 추정','데이터 물리 주소','원본 8바이트','ASCII','동일 ID 출현 순서 (물리순)']]
ids=defaultdict(list)
for a in range(0x1200,0x2800,256):
 seq=int.from_bytes(d[a+4:a+6],'big')
 assert d[a:a+4]==bytes.fromhex('f93f0006') and seq==0xe5+(a-0x1200)//256
 for k in range(a+6,a+256,10):
    ident=int.from_bytes(d[k:k+2],'big')
    values=d[k+2:k+10]
    if ident==65535:
        assert values==b'\xff'*8
        loc=occ=''
    else:
        ids[ident].append(k+2)
        loc=hx(ident*8);occ=len(ids[ident])
    slots.append([hx(k),hx(seq),hx(ident),loc,hx(k+2),values.hex(' '),asc(values),occ])
emit('slots.csv',slots)
assert len(ids)==376 and sum(map(len,ids.values()))==444
assert {i:len(x) for i,x in ids.items() if len(x)>1}=={48:18,49:18,99:18,100:18}
log.append('Slots 550 / populated 444 / distinct IDs 376 / repeated IDs x18: 0030 0031 0063 0064')
calrows=[['보정 상대','P 물리','A 논리','A 물리','B 논리','B 물리','공통 바이트','해석']]
def phys(i):
 [a]=ids[i//8]
 return a+i%8
for i in range(1034):
 a=0x364+i;b=0x7bc+i;t=0xd24f+i
 assert p[t]==d[phys(a)]==d[phys(b)]
 info={0x189:'상태 제어 01 01',0x18b:'15700 (BE16)',0x18d:'조향 보정표 35워드 시작',0x3b4:'1956 (BE16)',0x3b9:'47 (U8)'}.get(i,'')
 calrows.append(list(map(hx,[i,t,a,phys(a),b,phys(b),p[t]]))+[info])
emit('calibration.csv',calrows)
log.append('P 0xD24F == logical 0x0364 == logical 0x07BC: 1034 bytes each OK, SHA256 '+sha(p[0xd24f:0xd659]))
lines=['#include <stdint.h>','const uint8_t spas_dflash[32768] = {']
for a in range(0,len(d),16):
 lines.append('    /* %04X */ '%a+', '.join('0x%02X'%c for c in d[a:a+16])+',')
lines+=['};','_Static_assert(sizeof(spas_dflash)==32768,"size");']
src=base/'spas_dflash.c'
src.write_text('\n'.join(lines)+'\n',encoding='ascii')
html=base/'D-Flash.html'
html.write_text((base/'viewer.template').read_text(encoding='utf8').replace('@@HEX@@',d.hex()),encoding='utf8')
def records(f):
 with (base/f).open(encoding='utf-8-sig',newline='') as h:return list(csv.reader(h))[1:]
assert bytes.fromhex(re.search('id="dump">([a-f0-9]+)<',html.read_text(encoding='utf8'))[1])==d
assert bytes(int(i,16) for i in re.findall('0x([A-F0-9]{2})',src.read_text()))==d
assert b''.join(bytes.fromhex(row[1]) for row in records('full.csv'))==d
assert all(bytes.fromhex(row[5])==d[int(row[4],16):int(row[4],16)+8] for row in records('slots.csv'))
log.append('C initializer / HTML embedded bytes / full.csv == D 32768/32768 bytes OK')
(base/'verification.txt').write_text('\n'.join(log)+'\n',encoding='utf8')
print('\n'.join(log))

