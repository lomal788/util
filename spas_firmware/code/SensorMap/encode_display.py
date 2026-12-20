"""Assemble the display and DTC transcriptions. No firmware file access."""
from pathlib import Path
import runpy

folder=Path(__file__).resolve().parent
backend=runpy.run_path(str(folder.parent/'StockStudy2/encode_more.py'))
emit=backend['emit']

def assemble():
    blocks=[]
    for line in (folder/'display.s12').read_text(encoding='utf8').splitlines():
        fields=line.partition('#')[0].split()
        if not fields:
            continue
        if fields[0]=='@':
            pg,pc=(int(s,16) for s in fields[1:3])
            blocks.append((pg,pc,fields[3],bytearray()))
            continue
        op=fields[0]
        args=[int(v,16) for v in fields[1:]]
        if op=='ldab.x16':
            data=bytes([0xe6,0xe2])+backend['u16'](*args)
        elif op=='leay.by':
            data=bytes([0x19,0xed])
        elif op=='stab.xr':
            data=bytes([0x6b,*args])
        elif op=='tfr.x.y':
            data=bytes([0xb7,0x56])
        elif op=='cmpb.yr':
            data=bytes([0xe1])+backend['yoff'](*args)
        elif op=='movb.y.y':
            data=bytes([0x18,0x0a])+b''.join(backend['yoff'](v) for v in args)
        elif op=='movb.xr.yr':
            data=bytes([0x18,0x0a,args[0]])+backend['yoff'](args[1])
        else:
            data=emit(pc,op,args)
        blocks[-1][3].extend(data)
        pc+=len(data)
    return blocks
