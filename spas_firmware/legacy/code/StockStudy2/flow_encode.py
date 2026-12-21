"""CPU12X subset for flow.s12. X suffixes use an explicit indexed postbyte
(hex, followed by its displacement as needed). Branch operands are addresses.
This encoder never opens a firmware image."""
from pathlib import Path
ops={}
def add(fmt,seq):
    for x in seq.split():
        prefix,name=x.split(':')
        ops[name]=(bytes.fromhex(prefix),fmt)
add('',"""0a:rtc 37:pshb 3b:pshd 34:pshx 35:pshy 30:pulx 31:puly 3a:puld 87:clra c7:clrb
52:incb 53:decb 97:tsta d7:tstb 48:lsla 49:lsrd 59:lsld 54:lsrb 55:rolb 56:rorb 46:rora 47:asra 12:mul 13:emul
02:iny 1846:rorx 03:dey 08:inx 41:coma 51:comb 1813:emuls 1815:idivs 1810:idiv 1840:negx 1850:negy
1841:comx 1845:rolx 1844:lsrx 1847:asrx 1854:lsry 1858:lsly 18c7:clry 1887:clrx 05ff:jmp.dpc""")
add('b','00:marker b7:tfr 86:ldaa.i c6:ldab.i c1:cmpb.i c0:subb.i cb:addb.i c5:bitb.i c4:andb.i ca:orab.i')
add('w','''18f0:suby 18b2:sbcx b3:subd f3:addd fc:ldd f6:ldab fe:ldx fd:ldy bc:cpd f1:cmpb f7:tst 79:clr 72:inc 7b:stab 7c:std 7a:staa 7d:sty
cc:ldd.i cd:ldy.i ce:ldx.i c3:addd.i 83:subd.i 8c:cpd.i 8d:cpy.i 188d:cpcy.i 188e:cpcx.i
1879:clrw 187b:gstab 18f6:gldab 187c:gstd 18fc:gldd 06:jmp 16:jsr''')
add('i','''1a:leax 19:leay 1b:leas ee:ldx.x ed:ldy.x ec:ldd.x e6:ldab.x a6:ldaa.x ac:cpd.x ae:cpx.x ad:cpy.x
6b:stab.x 6c:std.x 6d:sty.x 6e:stx.x 69:clr.x 62:inc.x 1863:decw.x 1869:clrw.x 1860:negw.x
18a9:adcx.x 18a2:sbcx.x 18e3:adcd.x 18a3:sbcd.x 1862:incw.x 6a:staa.x 18e9:adcy.x 18eb:addy.x 18e0:suby.x 18e2:sbcy.x 18ae:cpcx.x a3:subd.x e7:tst.x e1:cmpb.x e8:eorb.x e3:addd.x''')
add("ib","0d:bclr.x")
add('ii','1802:movw.xx 180a:movb.xx')
add('iw','1801:movw.ex 1809:movb.ex 1805:movw.xe 180d:movb.xe')
add('ww','180c:movb.ee 1804:movw.ee')
add('wb','4a:call 1c:bset 1d:bclr')
add('wbr','1e:brset 1f:brclr')
add('r','20:bra 22:bhi 23:bls 24:bhs 25:blo 26:bne 27:beq 2b:bmi 2a:bpl 2c:bge 2d:blt 2e:bgt 2f:ble')
add('l','1822:lbhi 1823:lbls 182d:lblt 182c:lbge 1824:lbhs 1825:lblo 1826:lbne 1827:lbeq')
add('d','0421:dbne.b 0426:dbne.y 0401:dbeq.b 0404:dbeq.d 0441:tbeq.b 0444:tbeq.d 0446:tbeq.y 0464:tbne.d 0461:tbne.b 04a4:ibne.d 04a1:ibne.b')
add('w','7e:stx 18cb:addy.i 188b:addx.i fa:orab 1872:incw 1873:decw 18b9:adcx')
add('i','18ab:addx.x 18ec:gldd.x 186c:gstd.x 186b:gstab.x 18e6:gldab.x 63:dec.x ea:orab.x 1868:lslw.x')
add('b','85:bita.i 84:anda.i 8a:oraa.i')
add('ib','0c:bset.x')
add('ibr','0f:brclr.x 0e:brset.x')
add('','1851:comy 1848:lslx')
add('bw','180b:movb.ie')
add('d','0484:ibeq.d 0424:dbne.d')
add('l','182e:lbgt 182f:lble 182b:lbmi 182a:lbpl')
add("i","18ed:gldy.x 18ee:gldx.x 186e:gstx.x 4b:call.ind")
add("w","b6:ldaa")
add('i','a8:eora.x 18e7:tstw.x e4:andb.x')
add('w','bd:cpy 18fa:ory')
add('','1852:incy')
add('w','18fb:addy 73:dec')
add("w","be:cpx f0:subb")
add('b','89:adca.i 82:sbca.i')
add('i','a9:adca.x')
add("w","18fd:gldy 187d:gsty")
add("i","18ea:ory.x eb:addb.x e0:subb.x")
add("","180f:tba")
add("","45:rola 50:negb")
add("i","18a4:andx.x 18ad:cpcy.x")
def disp(t):
    return 1+(t&3>=2) if t>=224 and t&7<4 else 0
def encode(pc,name,args):
    if name=='targets':return b''.join(x.to_bytes(2,'big') for x in args)
    first,fmt=ops[name];out=bytearray(first);it=iter(args)
    for f in fmt:
        v=next(it)
        if f=='i':
            out.append(v)
            n=disp(v)
            if n:out+=next(it).to_bytes(n,'big')
        elif f=='d':
            n=v-pc-3
            assert -256<=n<=255
            if n<0:out[-1]|=16
            out.append(n&255)
        elif f in 'rl':
            k=1+(f=='l')
            out+=(v-pc-len(out)-k).to_bytes(k,'big',signed=True)
        else:out+=v.to_bytes(1+(f=='w'),'big')
    assert not list(it)
    return out
def blocks(name='flow.s12'):
    result=[]
    for row in Path(__file__).with_name(name).read_text(encoding='utf8').splitlines():
        fields=row.partition('#')[0].split()
        if not fields:continue
        if fields[0]=='@':
            pg,pc=(int(s,16) for s in fields[1:3])
            result.append((pg,pc,fields[3],bytearray()))
        else:
            data=encode(pc,fields[0],[int(v,16) for v in fields[1:]])
            result[-1][3].extend(data)
            pc+=len(data)
    return result

add('w','1870:negw')
add('b','d6:ldab.dp dd:ldy.dp de:ldx.dp')
add('bbr','4e:brset.dp 4f:brclr.dp')

add('d','0481:ibeq.b')
add('','58:lslb')


add('','09:dex')


add('w','18bb:addx')
add('i','64:lsr.x 1864:lsrw.x')


add('','1855:roly')


add('w','18f9:adcy')


add('bb','4c:bset.dp 4d:bclr.dp')
add('b','5c:std.dp 5b:stab.dp dc:ldd.dp d1:cmpb.dp')


add('w','fb:addb')
add('i','18a8:eorx.x')


add('w','8e:cpx.i 18f4:andy')


add('d','0440:tbeq.a')


add('w','f4:andb')


add('w','1884:andx.i')
add('i','18aa:orx.x')


add('i','aa:oraa.x a4:anda.x')
add('','42:inca')


add('w','b4:anda 18b4:andx')


add('w','1885:bitx.i')


add('','1857:asry')


add('i','18e4:andy.x')


add('d','0420:dbne.a')


add('','180e:tab')


add('w','18c4:andy.i ba:oraa 18ba:orx')


add('w','18be:cpcx')


add('w','18fe:gldx')


add('w','18f7:tstw')
