"""Refresh documentation from completed StockStudy2 and Coverage runs (offline)."""
import csv
import hashlib
import shutil
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
dest = here.parents[1] / 'docs' / 'StockStudy2'
inputs = here.parent / 'input'
archive = Path(sys.argv[1]) if len(sys.argv) > 1 else inputs
for name, digest in [('P-Flash.bin','2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'),
                     ('D-Flash.bin','4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d')]:
    raw = (archive/name).read_bytes()
    if raw != (inputs/name).read_bytes() or hashlib.sha256(raw).hexdigest() != digest:
        raise ValueError(name)
    print(name, digest)
p = (archive/'P-Flash.bin').read_bytes()
d = (archive/'D-Flash.bin').read_bytes()
b = (here/'fragments.bin').read_bytes()
hits = set()
for line in (here.parent/'Coverage/StockStudy2.ranges').read_text().splitlines():
    hits.update(range(*(int(v,16) for v in line.split())))
names = {(':'.join(line.split()[1:3]).upper(),line.split()[3]) for line in (here/'choices.s12').read_text().splitlines() if line.startswith('@ ')}
rows, focus, extra = [], [], []
extra_names = {(':'.join(line.split()[1:3]).upper(),line.split()[3]) for line in (here/'source.s12').read_text().splitlines() if line.startswith('@ ')}
origin_names={(':'.join(line.split()[1:3]).upper(),line.split()[3]) for line in (here/'origin.s12').read_text().splitlines() if line.startswith('@ ')}
origin=[]
decision=[]
peripheral=[]
peripheral_names={(':'.join(line.split()[1:3]).upper(),line.split()[3]) for line in (here/'peripheral.s12').read_text().splitlines() if line.startswith('@ ')}

followup=[]
followup_names={(':'.join(line.split()[1:3]).upper(),line.split()[3]) for line in (here/'followup.s12').read_text().splitlines() if line.startswith('@ ')}
decision_names={(':'.join(line.split()[1:3]).upper(),line.split()[3]) for line in (here/'decision.s12').read_text().splitlines() if line.startswith('@ ')}
total = 0
def report(name, addr, start, size, j):
    end = start + size
    old, new = p[start:end], b[j:j+size]
    if len(old) != size or old != new:
        raise ValueError(name)
    reached = len(hits.intersection(range(start,end)))
    return dict(name=name,page_pc=addr,offset_hex=f'{start:06X}',length=size,joined_offset=j,
                rom_sha256=hashlib.sha256(old).hexdigest(),rebuilt_sha256=hashlib.sha256(new).hexdigest(),
                differing_bytes=0,executed=reached,not_executed=size-reached)
with (here/'regions.csv').open() as f:
    for r in csv.DictReader(f):
        a, n, j = int(r['offset_hex'],16), int(r['length']), int(r['joined_offset'])
        row = report(r['name'],r['page_pc'],a,n,j)
        total += n
        if (r['page_pc'],r['name']) in peripheral_names:peripheral.append(row)
        if (r['page_pc'],r['name']) in followup_names:followup.append(row)
        if (r['page_pc'],r['name']) in decision_names:decision.append(row)
        if (r['page_pc'],r['name']) in origin_names:origin.append(row)
        if (r['page_pc'],r['name']) in extra_names:extra.append(row)
        if (r['page_pc'],r['name']) in names:
            rows.append(row)
        if r['page_pc'] in ('F1:AA42','F1:B048'):
            focus.append(row)
        if r['page_pc'] == 'F1:B1C5':
            delta = 0xb31d-0xb1c5
            focus.append(report('fit_decision','F1:B31D',a+delta,0xb397-0xb31d,j+delta))
if len(origin)!=len(origin_names) or len(extra)!=len(extra_names) or len(focus)!=3 or len(rows)!=len(names) or total!=len(b):
    raise ValueError('incomplete record set')
with (here/'config_slots.csv').open() as f:
    for r in csv.DictReader(f):
        offsets = r['physical_candidates'].split()
        if not offsets or any(d[int(o,16)]!=int(r['byte'],16) for o in offsets):
            raise ValueError(r)
print('All fragments match',total)
for file,table in [('choices_bytes.csv',rows),('choices_focus.csv',focus),('source_bytes.csv',extra),('origin_bytes.csv',origin),('decision_bytes.csv',decision),('peripheral_bytes.csv',peripheral),('followup_bytes.csv',followup)]:
    with (dest/file).open('w',newline='') as f:
        w = csv.DictWriter(f,fieldnames=list(table[0]),lineterminator='\n')
        w.writeheader()
        w.writerows(table)
    print(file,len(table),sum(r['length'] for r in table),sum(r['executed'] for r in table))
for file in ('verification.txt','regions.csv','config_slots.csv','choices_trace.csv','source_history.csv','rx_source.csv'):
    shutil.copyfile(here/file,dest/file)


# Resolve unobserved instructions by bank:PC. Jump table bytes are data.
import lower_decision as ld
from flow_encode import encode
from machine import off
unseen=[]
checked=set()
for name in ('decision','source','peripheral','followup'):
    for (pg,pc),start,tag,op,args in ld.parse(name):
        if name=='decision' and pg not in (230,231):continue
        if name=='source' and pg!=226:continue
        at=off(pg,pc)
        encoded=encode(pc,op,args)
        assert p[at:at+len(encoded)]==encoded
        if (pg,pc) in checked:raise ValueError('duplicate instruction start')
        checked.add((pg,pc))
        if at in hits:continue
        unseen.append([name,tag,f'{pg:02X}:{pc:04X}',f'{at:06X}',encoded.hex(),
                       'table' if op=='targets' else 'marker' if op=='marker' else 'instruction',
                       op,' '.join(f'{arg:02x}' for arg in args)])
with (dest/'peripheral_unseen.csv').open('w',newline='',encoding='utf8') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow(['listing','block','page_pc','offset_hex','bytes','kind','op','args'])
    w.writerows(unseen)
print('Unobserved starts (including data)',len(unseen))



# Distinguish isolated branch checks from normal entry-point traces.
import lower_gap
assert len(followup_names)==len(followup)
lookup={}
for group in lower_gap.blocks():
    for pg,pc,_,op,_ in group:
        lookup[pg,pc+(2 if op=='jmp.dpc' else 0)]=group[0][1]
with (dest/'candidate_636.csv').open('w',newline='',encoding='utf8') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow(['address','offset','kind','mnemonic','original','encoded','differing_bytes','local_entry','validation'])
    for pg,pc,op,a,data,kind in lower_gap.baseline():
        at=off(pg,pc)
        assert p[at:at+len(data)]==data
        start=lookup.get((pg,pc))
        result={'instruction':'interior block','table':f'{len(a)} destinations','marker':'static only'}[kind]
        w.writerow([f'{pg:02X}:{pc:04X}',f'{at:06X}',kind,op,data.hex(),encode(pc,op,a).hex(),0,f'{start:04X}' if start else '',result])
from machine import fixture,word
m=fixture(p)
with (dest.parent/'SensorMap/sensor_map.csv').open(encoding='utf-8-sig') as f:
    locations={int(r[2]):r for r in list(csv.reader(f))[1:]}
with (dest/'ultrasonic_dispatch.csv').open('w',newline='',encoding='utf-8-sig') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow(['location','connector','channel','mask_hex','id_dec','state_ram','status_ram','descriptor','required_hex','rise','fall','threshold','callback','code'])
    for j in range(10):
        channel=m[0x67a2+2*j];idx=m[0x67a3+2*j]
        for k in range(4):
            mask=m[0x67b6+13*k];key=m[0x67b7+13*k+idx]
            adr=0x9e81+12*key
            rec=p[off(240,adr):off(240,adr)+12]
            cb=off(240,0xa3c8+16*(rec[4]>>4))
            assert p[cb:cb+3]==bytes.fromhex('b447f0')
            w.writerow([*locations[channel][:2],channel,f'{mask:02X}',key,f'{0x225f+key*3:04X}',f'{0x2261+key*3:04X}',f'F0:{adr:04X}',rec[:4].hex(),(rec[4]&15)*2+(rec[5]>>7),(rec[5]>>3)&15,word(rec,5)&2047,'F0:B447',rec[8:10].hex()])

