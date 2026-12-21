"""Independent key lookup for this backup. Also list the comparison DBC endpoints."""
import csv
from pathlib import Path
import menu_audit as menu
from hashlib import sha256
from machine import fixture
from verify_choices import buf
import ctypes as c
import sys

def index(lib,d):
    m=fixture(menu.p)
    for key in [0xf58a7e,0xf58adb]:
        rc=lib.decision_exec(buf.from_buffer(m),menu.p,key,0,bytes(16),d,-1)
        if rc<0:raise ValueError(hex(key))
    if m[0x2bf4:0x2bf8]!=bytes(4):raise ValueError('boot result')
    pages=[i for i in range(36) if d[0x600+256*i:0x602+256*i]==b'\xf9\x3f']
    if pages!=list(range(12,34)):raise ValueError('layout needs a different ring ordering')
    records={}
    for page in pages:
        for slot in range(25):
            offset=0x606+256*page+10*slot
            key=int.from_bytes(d[offset:offset+2],'big')
            if key<379:records.setdefault(key,[]).append((page,slot,offset))
    for key in range(379):
        items=records.get(key,[])
        a=0xaec9+key*2
        page,slot,offset=items[-1] if items else (255,0,None)
        if (page,slot)!=tuple(m[a:a+2]):raise ValueError((key,page,slot))
        yield [f'{key:04X}',f'{a:04X}',m[a:a+2].hex(),len(items),f'{offset:04X}' if items else '', 'match' if items else 'absent']

def signals():
    for file,mid,name,sender,length,field,start,width,*rest in menu.rows:
        lines=(menu.docs/'SensorMap'/file).read_text(errors='replace').splitlines()
        signal,=[ln for ln in lines if ln.strip().startswith('SG_ '+field+' ')]
        receivers=signal.split('"')[-1].strip()
        if '@1+' not in signal:raise ValueError(signal)
        key=int(mid,16)
        slot=list(menu.rx).index(key) if key in menu.rx else None
        handler=menu.p[0x57e56+4*slot:0x57e59+4*slot] if slot is not None else None
        tx=next((i for i in range(11) if menu.be(0x57d54+2*i)>>5==key),None)
        yield [file,mid,name,sender,receivers,length,field,start,width,
               f'{handler[2]:02X}:{handler[:2].hex().upper()}' if handler else '',
               menu.p[0x57d6a+tx] if tx is not None else '']

if __name__=='__main__':
    lib=c.CDLL(str(Path(sys.argv[1]).resolve()))
    d=(menu.here.parent/'input/D-Flash.bin').read_bytes()
    if sha256(d).hexdigest()!='4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d':raise ValueError('D')
    for name,header,rows in [('decision_index','key RAM result occurrences D_offset comparison',list(index(lib,d))),
                              ('decision_menu','file ID frame sender receivers dbc_DLC field start width RX_handler TX_DLC',list(signals()))]:
        with (menu.docs/'StockStudy2'/(name+'.csv')).open('w',newline='') as f:
            w=csv.writer(f);w.writerow(header.split());w.writerows(rows)
        print(name,len(rows))

