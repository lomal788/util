"""CPU12X mnemonic listing assembler. Operands hexadecimal. Branches
use absolute destinations. Indexed operands use the Motorola postbyte
plus an optional displacement. No image access in this module."""
from pathlib import Path
ops={}
for line in """
- 00:bgnd 02:iny 03:dey 0a:rtc 0b:rti 12:mul 13:emul 34:pshx 31:puly 37:pshb 3b:pshd 45:rola 46:rora 49:lsrd 51:comb 52:incb 53:decb 54:lsrb 55:rolb 56:rorb 58:lslb 59:lsld 87:clra 97:tsta a7:nop c7:clrb 1810:idiv 1815:idivs 183e:stop 1841:comx 1844:lsrx 1848:lslx 1850:negy 1851:comy 1858:lsly 1887:clrx 18c7:clry 18d7:tsty
b 10:andcc 5b:stab.d 5c:std.d 5d:sty.d 5e:stx.d 82:sbca.i 85:bita.i 86:ldaa.i 96:ldaa.d b7:tfr c0:subb.i c1:cmpb.i c4:andb.i c5:bitb.i c6:ldab.i ca:orab.i cb:addb.i d6:ldab.d db:addb.d 1894:andx.d 18d4:andy.d 
w 06:jmp 16:jsr 72:inc 73:dec 79:clr 7a:staa 7b:stab 7c:std 7d:sty 7e:stx 8c:cpd.i 8d:cpy.i b3:subd b6:ldaa c3:addd.i cc:ldd.i cd:ldy.i ce:ldx.i f0:subb f3:addd f4:andb f7:tst f6:ldab fa:orab fc:ldd fd:ldy fe:ldx 18fc:gldd 187c:gstd 18f6:gldab 1872:incw 18c4:andy.i 1878:lslw 1879:clrw 1884:andx.i
x 05:jmp.x 1a:leax 19:leay 1b:leas 62:inc.x 69:clr.x 6a:staa.x 6b:stab.x 6c:std.x 6d:sty.x 6e:stx.x a6:ldaa.x ac:cpd.x ad:cpy.x e1:cmpb.x e6:ldab.x e8:eorb.x ea:orab.x eb:addb.x ec:ldd.x ed:ldy.x ee:ldx.x e3:addd.x 1860:negw.x 1862:incw.x 1863:decw.x 1864:lsrw.x 1869:clrw.x 18a4:andx.x 18a9:adex.x 18aa:orx.x 18e4:andy.x 18ea:ory.x
r 20:bra 22:bhi 23:bls 24:bhs 25:blo 26:bne 27:beq 2a:bpl 2c:bge 2d:blt 2e:bgt 2f:ble
R 1824:lbhs 1826:lbne 1827:lbeq 182c:lbge
dr 04:loop
wb 1c:bset 1d:bclr 4a:call
wbr 1e:brset 1f:brclr
xbr 0f:brclr.x
xb 0c:bset.x 0d:bclr.x
p 4b:call.ptr
ww 180c:movb
xw 1805:movw.xe 180d:movb.xe 1801:movw.ex 1809:movb.ex
xx 1802:movw.xx 180a:movb.xx
""".strip().splitlines():
    form,*items=line.split()
    for it in items:
        k,op=it.split(':');ops[op]=(bytes.fromhex(k),form)
ops['vector']=(b'','w')
def width(t):
    if t in (0xe0,0xe8,0xf0,0xf1,0xf8):return 1
    if t in (0xe2,0xea,0xf2,0xfa,0xe3,0xeb,0xf3,0xfb):return 2
    return 0
def emit(pc,name,v):
    prefix,fmt=ops[name];out=bytearray(prefix)
    for kind in fmt.strip('-'):
        a=v.pop(0)
        if kind=='d':a=(a&239)|(16 if v[0]<pc+3 else 0)
        if kind in 'rR':
            n=1 if kind=='r' else 2
            delta=a-pc-len(out)-n
            if fmt=='dr':assert -256<=delta<256;delta&=255
            out.extend(delta.to_bytes(n,'big',signed=fmt!='dr'))
        elif kind=='p':
            assert a in (0xe3,0xeb)
            out.append(a);out.extend(v.pop(0).to_bytes(2,'big'))
        elif kind=='x':
            out.append(a)
            if width(a):out.extend(v.pop(0).to_bytes(width(a),'big'))
        else:out.extend(a.to_bytes(2 if kind=='w' else 1,'big'))
    assert not v
    return out
def assemble():
    result=[]
    for row in Path(__file__).with_name('core.s12').read_text().splitlines():
        item=row.partition('#')[0].split()
        if not item:continue
        if item[0]=='@':
            start=int(item[1],16);pg=start>>16;pc=start&65535
            data=bytearray();result.append((pg,pc,item[2],data))
        else:
            assert int(item[0],16)==pc
            data.extend(emit(pc,item[1],[int(q,16) for q in item[2:]]))
            pc=(start&65535)+len(data)
    return [(g,a,k,bytes(x)) for g,a,k,x in result]
