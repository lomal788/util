"""Small HCS12X encoder for the explicit forms in stock.s12. No ROM input.
Operands are hex. .s = SP indexed, .i = immediate, .y = 16-bit Y index.
words is a list of 16-bit local destinations for a jump table.
"""
from pathlib import Path
def u16(v): return v.to_bytes(2,'big')
def b(v): return bytes([v])
def sp(x):
    if -16<=x<16: return b(0x80+(x&31))
    if -256<=x<256: return bytes([0xf0+(x<0),x&255])
    raise ValueError(x)

simple=dict(zip('clra clrb pshb pshd puly rtc lsld decb mul emul tstb tfr.d.y tfr.d.x tfr.sp.d zext.b.y jmp.ind movb.dx.dy'.split(),
    map(bytes.fromhex,'87 c7 37 3b 31 0a 59 53 12 13 d7 b746 b745 b774 b796 05ff 180ae6ee'.split()),strict=True))
ext=dict(zip('ldab stab ldd std ldd.i ldy.i addd.i gldab gstab gldd inc dec clr tst eorb orab'.split(),
    map(bytes.fromhex,'f6 7b fc 7c cc cd c3 18f6 187b 18fc 72 73 79 f7 f8 fa'.split()),strict=True))
idx=dict(zip('leas ldab.s stab.s ldd.s std.s ldy.s addd.s subd.s cpd.s cmpb.s inc.s clr.s negw.s'.split(),
    map(bytes.fromhex,'1b e6 6b ec 6c ed e3 a3 ac e1 62 69 1860'.split()),strict=True))
imm=dict(zip('ldaa.i ldab.i cmpb.i subb.i addb.i andb.i orab.i bitb.i marker'.split(),bytes.fromhex('86 c6 c1 c0 cb c4 ca c5 00'),strict=True))
branches=dict(zip('bra bne beq bhs blo bge blt bhi dbne.b tbeq.b tbne.b'.split(),
    map(bytes.fromhex,'20 26 27 24 25 2c 2d 22 0421 0441 0461'.split()),strict=True))

ext.update(**{'ldx.i':b'\xce'})
ext['cpd.i']=b'\x8c'
branches['bgt']=b'\x2e'
ext.update(cpd=b'\xbc',gstd=bytes.fromhex('187c'),ldaa=b'\xb6',ldx=b'\xfe',ldy=b'\xfd')
simple.update(**{'pshx':b'\x34','dey':b'\x03'})
ext.update(gldy=bytes.fromhex('18fd'),gsty=bytes.fromhex('187d'))
idx.update(**{'sty.s':b'\x6d','ldx.s':b'\xee','stx.s':b'\x6e'})
simple['incb']=b'\x52'
branches.update(bls=b'\x23',**{'tbeq.d':b'\x04\x44'})
simple.update({k:bytes.fromhex(v) for k,v in zip(
    'pshy tfr.y.d negy negx movw.x10.y2 clrw.y4 movw.243d.y0 negw.y2 ldx.y4 stx.y4 movw.inc movb.xy'.split(),
    '35 b764 1850 1840 18020a42 186944 180140243d 186042 ee44 6e44 18027131 180a4000'.split(),strict=True)})
branches['ble']=b'\x2f'
def emit(pc,m,v):
    if m in simple and not v: return simple[m]
    if m=='words': return b''.join(map(u16,v))
    if m in ext: return ext[m]+u16(*v)
    if m in idx: return idx[m]+sp(*v)
    if m in imm: return b(imm[m])+b(*v)
    if m in branches:
        a=branches[m]
        rel=v[0]-pc-len(a)-1
        if len(a)==2:
            if not -256<=rel<=255: raise ValueError(rel)
            return bytes([4,a[1]|(16 if rel<0 else 0),rel&255])
        return a+rel.to_bytes(1,'big',signed=True)
    if m in ('lbne','lbeq'): return b'\x18'+branches[m[1:]]+(v[0]-pc-4).to_bytes(2,'big',signed=True)
    if m=='jmp': return b(6)+u16(*v)
    if m in ('cpd.y8','leay.y8'): return b(0xac if m=='cpd.y8' else 0x19)+b(0x40+v[0])
    if m=='movw.y.s': return bytes.fromhex('1802ea')+u16(v[0])+sp(v[1])
    if m=='addd.y': return bytes.fromhex('e3ea')+u16(v[0])
    if m=='movw.y.y': return bytes.fromhex('1802ea')+u16(v[0])+b(0xea)+u16(v[1])
    if m=='movw.ext': return bytes.fromhex('1804')+u16(v[0])+u16(v[1])
    if m=='movb.x.y': return bytes.fromhex('180ae2')+u16(v[0])+b(0xea)+u16(v[1])
    if m=='movb.y.ext': return bytes.fromhex('180dea')+u16(v[0])+u16(v[1])
    if m=='call': return b(0x4a)+u16(v[1])+b(v[0])
    if m=='brclr': return b(0x1f)+u16(v[0])+b(v[1])+(v[2]-pc-5).to_bytes(1,'big',signed=True)
    if m in ('bclr','bset'): return b(0x1d if m=='bclr' else 0x1c)+u16(v[0])+b(v[1])
    if m in ('ldab.y','ldd.y'): return b(0xe6 if m=='ldab.y' else 0xec)+b(0xea)+u16(*v)
    if m=='movb.y.s': return bytes.fromhex('180aea')+u16(v[0])+sp(v[1])
    if m=='movw.s.s': return bytes.fromhex('1802')+sp(v[0])+sp(v[1])
    if m=='movb.s.ext': return bytes.fromhex('180d')+sp(v[0])+u16(v[1])
    raise ValueError((m,v))

def assemble():
    blocks=[]
    for line in Path(__file__).with_name('stock.s12').read_text(encoding='utf8').splitlines():
        fields=line.partition('#')[0].split()
        if not fields: continue
        if fields[0]=='@':
            pg,pc=map(lambda s:int(s,16),fields[1:3])
            blocks.append((pg,pc,fields[3],bytearray()))
        else:
            data=emit(pc,fields[0],[int(s,16) for s in fields[1:]])
            blocks[-1][3].extend(data)
            pc+=len(data)
    return blocks

