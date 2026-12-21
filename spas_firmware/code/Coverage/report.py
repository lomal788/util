"""Compare actual re-encodings and measured offline C vs ROM test reach."""
from pathlib import Path
from hashlib import sha256
import csv,re,runpy
if not __debug__:raise RuntimeError("Enable assertions")
here=Path(__file__).resolve().parent
root=here.parent
p=(root/'input/P-Flash.bin').read_bytes()
assert sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
enc={'StockStudy':'encode_s12','StockStudy2':'encode_more','StockStudy4':'encode','DiagnosticStudy':'encode','SensorMap':'encode_display','Boot':'encode','CanCore':'encode'}
def save(file,rows):
 with (here/file).open('w',encoding='utf-8-sig',newline='') as f:csv.writer(f).writerows(rows)
def off(pg,pc):
 if (pg==253 and 0x4000<=pc<0x8000) or (pg==255 and 0xc000<=pc<=65535):return 0x50000+pc
 assert 0x8000<=pc<0xc000 and (224<=pg<=231 or 240<=pg<=255)
 return (pg-(224 if pg<240 else 232))*16384+pc-32768
def runs(a):
 for m in re.finditer(b'\x01+',bytes(i in a for i in range(len(p)))):yield m.start(),m.end()
def loc(a):return f'0x{a:06X}'
names=['Gear','StockStudy','StockStudy2','StockStudy3','StockStudy4','DiagnosticStudy','SensorMap','Boot','CanCore']
groups=['변속 및 진행 방향','센서·공간·버튼·표시','조향·CAN·기하 계산','공간 탐색·차속 필터','휠 펄스·위치 적분','진단 시험 상태','센서 DTC·거리 표시','부팅·인터럽트·스케줄러','CAN 송수신·XIRQ·PLL']
aall=set();tall=set()
parts=[['모듈','구간명','페이지:PC','파일 시작','끝 포함','바이트','원본과 재조립 동일 SHA256']]
summary=[['모듈','내용','재조립 일치','비교 시험에서 실행','모듈 내 교집합','모듈 내 합집합','앞 모듈과 합집합 중복','신규']]
for name,g in zip(names,groups):
 a=set();t=set()
 if name in enc:
    assembler=runpy.run_path(str(root/name/(enc[name]+'.py')))
    regions=list(assembler['assemble']())
    if name=='CanCore':
        regions.extend(runpy.run_path(str(root/'StockStudy2/flow_encode.py'))['blocks']('network.s12'))
        regions.extend(runpy.run_path(str(root/'StockStudy2/flow_encode.py'))['blocks']('fault66.s12'))
    for pg,pc,label,block in regions:
        j=off(pg,pc);k=j+len(block)
        assert block==p[j:k] and len(block)>0
        parts.append([name,label,f'{pg:02X}:{pc:04X}',loc(j),loc(k-1),k-j,sha256(block).hexdigest()])
        a.update(range(j,k))
 for pair in (here/(name+'.ranges')).read_text().splitlines():
    j,k=[int(s,16) for s in pair.split()]
    assert 0<=j<k<=len(p)
    t.update(range(j,k))
 new=(a|t)-(aall|tall)
 summary.append([name,g,len(a),len(t),len(a&t),len(a|t),len(a|t)-len(new),len(new)])
 aall.update(a);tall.update(t)
u=aall|tall
both=aall&tall
padding=set()
for m in re.finditer(rb'\x3f{256,}|\xff{256,}',p):padding.update(range(*m.span()))
assert not u&padding
summary.append(['중복 제외 합계','',len(aall),len(tall),len(both),len(u),sum(row[5] for row in summary[1:])-len(u),len(u)])
save('summary.csv',summary)
save('reassembled.csv',parts)
rows=[['분류','시작 오프셋','마지막 오프셋 포함','바이트']]
for title,aset in [('재조립 및 실행',both),('재조립만',aall-tall),('실행만',tall-aall),('반복 채움 추정',padding)]:
 for i,j in runs(aset):rows.append([title,loc(i),loc(j-1),j-i])
save('ranges.csv',rows)
print('SHA256',sha256(p).hexdigest())
print(len(parts)-1,'regions',sum(r[5] for r in parts[1:]),'bytes before dedup')
for row in summary:print(*row)
print('image',len(p),'padding estimate',len(padding),'remaining',len(p)-len(padding))
for k,v in [('assembled',aall),('test',tall),('both',both),('union',u)]:
 print(k,len(v),'%.4f%% total / %.4f%% excluding estimated padding'%(len(v)*100/len(p),len(v)*100/(len(p)-len(padding))))

