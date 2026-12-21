"""Read-only comparison with a separately stored P-Flash backup."""
import csv
import hashlib
from pathlib import Path
import sys
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'StockStudy2'))
from flow_encode import blocks
from machine import off, word

def main(original):
    archive = original.read_bytes()
    work = (here.parent / 'input/P-Flash.bin').read_bytes()
    digest = hashlib.sha256(archive).hexdigest()
    if len(archive)!=393216 or digest!='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b':
        raise ValueError('Unexpected archive size or hash')
    if archive != work:
        raise ValueError('Study image differs from the archive')
    print('PASS archive and working P-Flash.bin',len(work),'bytes',digest)
    covered=set()
    listing=blocks('network.s12')
    for g,a,name,data in listing:
        pos=off(g,a)
        if archive[pos:pos+len(data)]!=data:raise ValueError(name)
        for offset in range(pos,pos+len(data)):
            if offset in covered:raise ValueError('duplicate byte '+hex(offset))
            covered.add(offset)
    print('PASS reassembled regions',len(listing),'distinct bytes',len(covered))
    for g,pc,end in [(245,0xbbd5,0xbca4),(245,0xb6e8,0xb731),(245,0xb8c0,0xba13),(245,0xb690,0xb6cd),(245,0xb7dd,0xb889)]:
        start=off(g,pc)
        if not set(range(start,start+end-pc))<=covered:raise ValueError(hex(pc))
        print(f'{g:02X}:{pc:04X}  {start:06X}..{start+end-pc-1:06X}  {end-pc} bytes  PASS')
    rows=[['row','address','raw','length','mask','mode_mask','mode_index','callback_index','handler','completion']]
    for row in range(25):
        addr=0x71e5+row*10
        record=archive[0x50000+addr:0x5000a+addr]
        slot=record[5]
        desc=0x571d9+4*slot
        target=off(record[8],word(record,6))
        done=off(archive[desc+2],word(archive,desc))
        if slot>=3 or target not in covered or done not in covered:raise ValueError(row)
        rows.append([row,f'{addr:04X}',record.hex(),word(record,0),f'{record[2]:02X}',f'{record[3]:02X}',
                     record[4],slot,f'{record[8]:02X}:{word(record,6):04X}',f'{archive[desc+2]:02X}:{word(archive,desc):04X}'])
    entries={(g,pc) for g,pc,_,_ in listing}
    secondary=set()
    for offset,stride,count in [(0x572e5,8,44),(0x57bca,7,14),(0x57a22,7,45)]:
        for i in range(count):
            addr=offset+stride*i
            target=(archive[addr+5],word(archive,addr+3))
            if target not in entries:raise ValueError(hex(addr))
            secondary.add(target)
    if len(secondary)!=103:raise ValueError('secondary table alias')
    print('PASS all 103 secondary ROM targets point to distinct translated entries')
    [(g,a,name,raw)]=blocks('fault66.s12')
    first=off(g,a)
    if len(raw)!=70 or raw!=archive[first:first+70] or covered.intersection(range(first,first+70)):
        raise ValueError(name)
    print('PASS extra 70 bytes for row 66 incl. separate 12-byte switch')
    frozen=0
    with (here/'gaps634.csv').open(encoding='utf-8-sig') as f:
        for r in csv.DictReader(f):
            pos=off(*(int(x,16) for x in r['pc'].split(':')))
            raw=bytes.fromhex(r['hex'])
            if archive[pos:pos+len(raw)]!=raw or not set(range(pos,pos+len(raw)))<=covered:
                raise ValueError(r['pc'])
            frozen+=len(raw)
    if frozen!=634:raise ValueError(frozen)
    print('PASS frozen 634 bytes compared directly with archive')
    frozen282=set()
    with (here/'gaps282.csv').open() as f:
        for row in csv.DictReader(f):
            pos=off(*(int(x,16) for x in row['pc'].split(':')))
            span=set(range(pos,pos+int(row['size'])))
            if pos!=int(row['offset'],16) or span & frozen282 or not span<=covered:
                raise ValueError(row['pc'])
            frozen282.update(span)
    if len(frozen282)!=282:raise ValueError('282-byte scope')
    print('PASS 282 distinct bytes in reassembled archive regions, including 205 static access bytes')
    from lower_decision import parse
    old=set()
    with (here/'network711.csv').open(encoding='utf-8-sig') as f:
        baseline=list(csv.DictReader(f))
    for r in baseline:
        start=int(r['file_offset'],16)
        end=start+int(r['bytes'])
        if hashlib.sha256(archive[start:end]).hexdigest()!=r['sha256']:raise ValueError(r['block'])
        old.update(range(start,end))
    if len(baseline)!=711 or len(old)!=40670 or not old<=covered:raise ValueError('baseline')
    missed=set()
    with (here/'miss3523.csv').open(encoding='utf-8-sig') as f:
        for r in csv.DictReader(f):
            pos=off(*(int(x,16) for x in r['bank:pc'].split(':')))
            raw=bytes.fromhex(r['hex'])
            if pos!=int(r['offset'],16) or archive[pos:pos+len(raw)]!=raw:raise ValueError(r['bank:pc'])
            missed.update(range(pos,pos+len(raw)))
    listing_ops={k:(op,v) for k,_,_,op,v in parse('network')}
    tables=set()
    for (g,a),(op,v) in listing_ops.items():
        if op!='targets':continue
        pos=off(g,a)
        for i,dest in enumerate(v):
            if word(archive,pos+2*i)!=dest or listing_ops[g,dest][0]=='targets':raise ValueError(hex(a))
        tables.update(range(pos,pos+len(v)*2))
    if len(missed)!=3523 or len(tables)!=318 or missed&tables or not (missed|tables)<=old:
        raise ValueError('frozen scope')
    print('PASS 711 baseline regions, 3523 instruction bytes and 318 distinct jump bytes')
    for pos,width,num in [(0x21e81,12,98),(0x572e5,8,44)]:
        data=archive[pos:pos+width*num]
        if data!=work[pos:pos+width*num]:raise ValueError(pos)
        print(f'PASS table {pos:06X} rows {num} x {width} bytes {hashlib.sha256(data).hexdigest()}')
    docs=here.parent.parent/'docs/CanCore'
    if docs.is_dir():
        with (docs/'diagnostic_services.csv').open('w',newline='',encoding='utf-8-sig') as out:
            csv.writer(out).writerows(rows)
    print('PASS all 25 descriptor targets and completion addresses fall in translated regions')

if __name__=='__main__':
    if len(sys.argv)!=2:raise SystemExit('Usage: python -B verify_backup.py path-to-original-P-Flash.bin')
    main(Path(sys.argv[1]))
