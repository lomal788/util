"""Boot-specific CPU12X assembly, independent of the dump. Hex operands."""
import runpy
from pathlib import Path
here=Path(__file__).resolve().parent
base=runpy.run_path(str(here.parent/'StockStudy2/encode_more.py'))
w=base['u16']
simple=dict(zip('std.xpost2 ldy.x jmp.y pulx rts rti exg.d.y bgnd nop stop inca leay.dy rolb exg.d.x eorb.yinc'.split(),
                '6c31 ed00 0540 30 3d 0b b7c6 00 a7 183e 42 19ee 55 b7c5 e870'.split(),strict=True))
ext={'lds':0xcf,'cpx.i':0x8e,'andb':0xf4,'subd.i':0x83}
byte={'orcc':0x14,'andcc':0x10,'cmpa.i':0x81}
def emit(pc,op,v):
    if op=='lsla':return bytes([72])
    if op=='ibne.b':return bytes([4,161,v[0]-pc-3])
    if op in simple:
        assert not v
        return bytes.fromhex(simple[op])
    if op in ext:return bytes([ext[op]])+w(*v)
    if op in byte:return bytes([byte[op],*v])
    if op=='incw':return b'\x18\x72'+w(*v)
    if op=='movbi':return bytes([24,11,v[0]])+w(v[1])
    if op in ('call.ptr','jsr.ptr'):
        return bytes([75 if op=='call.ptr' else 21,251])+w((v[0]-pc-4)&65535)
    if op=='write':return bytes([198,v[0],123])+w(v[1])
    if op=='zero':return b''.join(b'\x79'+w(a) for a in v)
    if op=='calls':return b''.join(b'\x4a'+w(a&65535)+bytes([a>>16]) for a in v)
    if op=='copyloop':
        # Shared startup descriptor interpreter. Relative branches here and
        # below are internal to each macro, both instances are checked.
        return bytes.fromhex('ed31 a634 2737 2a02 1a02 8560 2604 ed1e 20f0 34 97 2b10 b764 a31e ee1c 180a7030 04b4f9 30 20dc ec1e 3b 180d1b0010 ee1c e670 186b30 ad80 25f7 30 30 20c5')
    if op=='fill55':return bytes.fromhex('cc5555 6c3e 0436fb')
    if op.startswith('check'):
        first=op.startswith('check55')
        prefix=bytes.fromhex('ec00 8c')+w(0x5555 if first else 0xaaaa)
        short=op.endswith('.short')
        br=base['emit'](pc+5,'bne' if short else 'lbne',v)
        return prefix+br+bytes.fromhex('4151' if first else 'c787')+bytes([108,62,4,54,242 if short else 240])
    if op=='failclear':return bytes.fromhex('c787 6c3e 0436f9 1c1006ff')
    if op in ('lbra','lblo'):
        return bytes([24,32 if op=='lbra' else 37])+w((v[0]-pc-4)&65535)
    if op in ('dbne.x','ibeq.b'):
        delta=v[0]-pc-3
        return bytes([4,(37 if op=='dbne.x' else 129)|(16 if delta<0 else 0),delta&255])
    if op=='release':
        age,index,n=v
        return (b'\xf6'+w(age)+bytes([193,n,37,18,246])+w(index)+bytes([193,4,37,11,246])+
                w(age)+bytes([192,n,123])+w(age)+b'\x79'+w(index))
    if op=='select':
        index,table=v
        return b'\xf6'+w(index)+bytes([193,4,36,8,205])+w(table)+b'\x72'+w(index)+bytes([32,0x8df0-pc-15])
    return base['emit'](pc,op,v)

def assemble():
    blocks=[]
    for line in (here/'boot.s12').read_text(encoding='utf8').splitlines():
        a=line.partition('#')[0].split()
        if not a:continue
        if a[0]=='@':
            pg,pc=map(lambda x:int(x,16),a[1:3])
            blocks.append((pg,pc,a[3],bytearray()))
        else:
            raw=emit(pc,a[0],[int(x,16) for x in a[1:]])
            blocks[-1][3].extend(raw)
            pc+=len(raw)
    stubs=b''.join(emit(0,'ldab.i',[i])+emit(0,'jmp',[0xead6]) for i in range(16,248,2))
    blocks.append((255,0xe886,'irq_stubs',stubs))
    blocks.extend(runpy.run_path(str(here/'encode_capture.py'))['handlers']())
    return blocks
