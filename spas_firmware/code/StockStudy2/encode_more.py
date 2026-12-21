"""Small HCS12X encoder for the explicit forms in more.s12. No ROM input.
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
def opmap(target,names,opcodes):
    target.update(zip(names.split(),map(bytes.fromhex,opcodes.split()),strict=True))
opmap(simple,'tfr.b.a sex.b.d tfr.x.d tfr.y.x sex.d.x emuls idiv idivs lsrb lslb rora rorb lsrx clrx lsly tsta lsrd rtc',
             'b710 b714 b754 b765 b74d 1813 1810 1815 54 58 46 56 1844 1887 1858 97 49 0a')
opmap(ext,'jsr subd staa sty stx aslw clrw cpy.i andy.i','16 b3 7a 7d 7e 1878 1879 8d 18c4')
opmap(idx,'staa.s addb.s subb.s orab.s ory.s adcy.s adcx.s lsr.s lsrw.s aslw.s leay.s cpy.s','6a eb e0 ea 18ea 18e9 18a9 64 1864 1868 19 ad')
imm.update({'bita.i':0x85})
opmap(branches,'bpl dbeq.b','2a 0401')
def yoff(n):
    if -16<=n<16: return b(0x40+(n&31))
    if -256<=n<256: return bytes([0xe8+(n<0),n&255])
    return b(0xea)+u16(n)
idx['leax.s']=b'\x1a'
simple['rola']=b'\x45'
simple['zext.a.d']=bytes.fromhex('b784')
opmap(simple,'sex.b.y sex.a.d tfr.a.b','b716 b704 b701')
opmap(idx,'clrw.s','1869')
idx['eorb.s']=b(0xe8)
branches['ibne.b']=bytes.fromhex('04a1')
opmap(simple,'comx coma comb inx std.pre','1841 41 51 08 6cae')
opmap(idx,'sbcx.s cpcx.s ldaa.s','18a2 18ae a6')
opmap(branches,'tbeq.y dbne.y ibne.d','0446 0426 04a4')
opmap(simple,'movw.dx.dy movw.revinc','1802e6ee 18023171')
opmap(ext,'cpcx.i','188e')
opmap(simple,'rolx tfr.x.y ldd.dy ldd.xr0 movw.xr0.yr0 movw.sp.xr0',
             '1845 b756 ecee ec00 18020040 18028000')
opmap(ext,'clrw.si addd.si','1869f3 e3f3')
opmap(idx,'cpcy.s','18ad')
def emit(pc,m,v):
    if m=='leax.x': return bytes.fromhex('1ae2')+u16(*v)
    if m=='movw.yr.s':return bytes.fromhex('1802')+yoff(v[0])+sp(v[1])
    if m=='bset.s': return b(12)+sp(v[0])+b(v[1])
    if m=='sty.si':return bytes.fromhex('6df3')+u16(*v)
    if m=='stab.si': return bytes.fromhex('6bf3')+u16(*v)
    if m=='clr.si': return bytes.fromhex('69f3')+u16(*v)
    if m=='movb.ext.s': return bytes.fromhex('1809')+sp(v[1])+u16(v[0])
    if m=='movb.s.s': return bytes.fromhex('180a')+sp(v[0])+sp(v[1])
    if m=='std.si': return bytes.fromhex('6cf3')+u16(*v)
    if m=='ldd.si': return bytes.fromhex('ecf3')+u16(*v)
    if m=='movb.yr.ext': return bytes.fromhex('180d')+yoff(v[0])+u16(v[1])
    if m=='movw.s.ext': return bytes.fromhex('1805')+sp(v[0])+u16(v[1])
    if m=='movw.ext.s': return bytes.fromhex('1801')+sp(v[1])+u16(v[0])
    if m=='ldab.indY': return bytes.fromhex('e6eb')+u16(*v)
    if m in ('ldd.yr','subd.yr','ldab.yr','leay.yr','std.yr','stab.yr','addd.yr','ldx.yr','cpd.yr'):
        return b(dict(ldd=0xec,subd=0xa3,ldab=0xe6,leay=0x19,std=0x6c,stab=0x6b,addd=0xe3,ldx=0xee,cpd=0xac)[m.split('.')[0]])+yoff(*v)
    if m=='std.xr': return b(0x6c)+b(*v)
    if m=='ldab.dy': return bytes.fromhex('e6ee')
    if m=='subd.si': return bytes.fromhex('a3f3')+u16(*v)
    if m=='ldab.si': return bytes.fromhex('e6f3')+u16(*v)
    if m=='movw.yr.ext': return bytes.fromhex('1805')+yoff(v[0])+u16(v[1])
    if m=='movb.ext': return bytes.fromhex('180c')+u16(v[0])+u16(v[1])
    if m=='movw.x.y': return bytes.fromhex('1802')+b(v[0])+yoff(v[1])
    if m=='movw.s.yr': return bytes.fromhex('1802')+sp(v[0])+yoff(v[1])
    if m=='brset': return b(0x1e)+u16(v[0])+b(v[1])+(v[2]-pc-5).to_bytes(1,'big',signed=True)
    if m=='bclr.s': return b(0x0d)+sp(v[0])+b(v[1])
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
    for line in (line for name in ('more.s12','targets.s12')
                 for line in Path(__file__).with_name(name).read_text(encoding='utf8').splitlines()):
        fields=line.partition('#')[0].split()
        if not fields: continue
        if fields[0]=='@':
            pg,pc=map(lambda s:int(s,16),fields[1:3])
            blocks.append((pg,pc,fields[3],bytearray()))
        else:
            data=emit(pc,fields[0],[int(s,16) for s in fields[1:]])
            blocks[-1][3].extend(data)
            pc+=len(data)
    import runpy
    flow=runpy.run_path(str(Path(__file__).with_name("flow_encode.py")))
    base=blocks+flow["blocks"]()+flow["blocks"]("choices.s12")+flow["blocks"]("source.s12")+flow["blocks"]("origin.s12")
    # Some helpers already have a listing in the older notation. Compare both encodings.
    for pg,pc,tag,data in flow["blocks"]("decision.s12")+flow["blocks"]("peripheral.s12")+flow["blocks"]("followup.s12"):
        old=next((v[pc-a:pc-a+len(data)] for g,a,_,v in base if g==pg and a<=pc<a+len(v)),None)
        if old is None:base.append((pg,pc,tag,data))
        elif old!=data:raise ValueError('inconsistent helper '+tag)
    return base

