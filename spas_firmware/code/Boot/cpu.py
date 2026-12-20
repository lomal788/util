"""Bounded CPU12X interpreter for this image's reset, IRQ and dispatch traces.
External calls are logged. No hardware, interrupts during execution or cycle model.
Only flags read in the selected paths are implemented.
"""
def off(pg,pc):
    if pc>=0xc000 or 0x4000<=pc<0x8000:return 0x50000+pc
    assert 0x8000<=pc<0xc000 and (224<=pg<=231 or 240<=pg<=255)
    return (pg-(224 if pg<240 else 232))*16384+pc-32768

def word(m,i):return m[i]*256+m[i+1]
def put(m,i,v):m[i]=v>>8&255;m[i+1]=v&255

def run(p,pg,pc,m,*,d=0,stop=(),returns=None,inject=0,extra=None,window=None,limit=180000):
    x=y=0
    sp=window if window is not None else 0x4000
    z=lo=neg=False
    calls=[]
    returns=returns or {}
    def byte():
        nonlocal pc
        v=p[off(pg,pc)];pc+=1
        return v
    def w():return 256*byte()+byte()
    def compare(u,v=0,mask=65535):
        nonlocal z,lo,neg
        z=u==v;lo=u<v;neg=bool((u-v)&((mask+1)//2))
    def branch(take,n=1):
        nonlocal pc
        diff=int.from_bytes(bytes(byte() for _ in range(n)),'big',signed=True)
        if take:pc+=diff
    def ix():
        nonlocal x,y,sp
        t=byte()
        if t==0x31:x+=2;return x-2
        if t==0x34:x+=5;return x-5
        if t==0x30:x+=1;return x-1
        if t==0x3e:x-=2;return x+2
        if t==0x70:y+=1;return y-1
        if t==0xe8:return y+byte()
        if t==0xea:return (y+w())&65535
        if t==0xee:return (y+d)&65535
        if t==0xfb:
            n=w()
            return word(m,(pc+n)&65535)
        if t==0xf3:return word(m,(sp+w())&65535)
        assert t<192 and not t&32,hex(t)
        return ((x,y,sp)[t>>6]+(t&15)-(t&16))&65535
    for step in range(limit):
        if pc in stop and step:return pc,d,calls,sp
        loc=pc
        op=byte();a=d>>8;b=d&255
        if op==24:op=0x1800+byte()
        if op in (10,11,61):return loc,d,calls,sp
        if op in (0x4a,0x4b):
            if op==0x4a:target=w();bank=byte()
            else:
                assert byte()==251
                n=w();ptr=(pc+n)&65535
                target=word(m,ptr);bank=m[ptr+2]
            call=bank*65536+target
            calls.append(call)
            d=returns.get(call,0)
        elif op==0x16:
            target=w()
            calls.append(target)
            if target==0xcfe7:
                # Arguments supplied on the stack by F9:8E09, near return PC.
                put(m,sp-2,pc)
                _,d,_,_=run(p,255,target,m,d=d,window=sp-2,limit=6000)
            elif target in (0x40b8,0x418d,0xcf92):
                _,d,_,_=run(p,255,target,m,d=d,limit=400)
            elif target in (0xe83b,0xd017):return target,d,calls,sp
            else:raise ValueError(hex(target))
        elif op==0x15:return ix(),d,calls,sp
        elif op==5:
            if loc==0xeadd:return ix(),d,calls,sp
            assert byte()==255
            pc=word(p,off(pg,pc+d))
        elif op==6:pc=w()
        elif op in (16,20):byte()
        elif op==0xcf:sp=w()
        elif op in (0x34,0x35,0x3b):
            sp-=2;put(m,sp,{52:x,53:y,59:d}[op])
        elif op==0x37:sp-=1;m[sp]=b
        elif op==0x30:x=word(m,sp);sp+=2
        elif op==0x31:y=word(m,sp);sp+=2
        elif op==0x1b:sp=ix()
        elif op==0x1a:x=ix()
        elif op==0x19:y=ix()
        elif op==0xb7:
            t=byte()
            if t==0x45:x=d
            elif t==0x46:y=d
            elif t==0x54:d=x
            elif t==0x64:d=y
            elif t==0xc6:d,y=y,d
            elif t==0xc5:d,x=x,d
            elif t==0x96:y=b
            elif t==0x10:d=b*257
            else:raise ValueError(hex(t))
        elif op==4:
            t=byte();delta=byte()-(256 if t&16 else 0)
            reg=t&7
            v={1:b,4:d,5:x,6:y}[reg]
            v=(v+(1 if t&128 else -1))&(255 if reg==1 else 65535)
            if reg==1:d=256*a+v
            elif reg==4:d=v
            elif reg==5:x=v
            else:y=v
            if bool(v)==bool(t&32):pc+=delta
        elif op in (32,37,38,39,42,43,36,35,34,0x1820,0x1825,0x1826,0x1824,0x1827):
            branch({32:True,34:not(lo or z),37:lo,38:not z,39:z,42:not neg,43:neg,36:not lo,35:lo or z}[op&255],1+(op>255))
        elif op==0x1f:branch(not(m[w()]&byte()))
        elif op==0x1c:i=w();m[i]|=byte()
        elif op==0x1d:i=w();m[i]&=255-byte()
        elif op==0x180b:v=byte();m[w()]=v
        elif op==0x180c:v=m[w()];m[w()]=v
        elif op==0x180d:v=m[ix()];m[w()]=v
        elif op==0x1805:v=word(m,ix());put(m,w(),v)
        elif op==0x180a:v=m[ix()];m[ix()]=v
        elif op==0x1801:i=ix();put(m,i,word(m,w()))
        elif op==0x62:i=ix();m[i]=(m[i]+1)&255
        elif op==0x93:d=(d-word(m,0x1000+byte()))&65535
        elif op==0x9c:compare(d,word(m,0x1000+byte()))
        elif op==0x5c:put(m,0x1000+byte(),d)
        elif op==0x5b:m[0x1000+byte()]=b
        elif op==0xdc:d=word(m,0x1000+byte())
        elif op==0xd6:v=m[0x1000+byte()];d=256*a+v;compare(v)
        elif op==0x1802:v=word(m,ix());put(m,ix(),v)
        elif op==0x1809:i=ix();m[i]=m[w()]
        elif op==0xfd:y=word(m,w())
        elif op in (0xcd,0xed):y=w() if op==0xcd else word(m,ix())
        elif op in (0xce,0xee):x=w() if op==0xce else word(m,ix())
        elif op in (0xcc,0xfc,0xec):
            if op==204:d=w()
            else:
                i=w() if op==252 else ix()
                if inject and i==inject and word(m,i)==0x5555:
                    m[i]^=1;inject=0
                d=word(m,i)
            compare(d)
        elif op in (0x86,0xb6,0xa6):
            v=byte() if op==134 else m[w() if op==182 else ix()]
            d=256*v+b;compare(v,0,255)
        elif op in (0xc6,0xf6,0xe6):
            v=byte() if op==198 else m[w() if op==246 else ix()]
            d=256*a+v;compare(v,0,255)
        elif op==0x7a:m[w()]=a
        elif op==0x7b:m[w()]=b
        elif op==0x6b:m[ix()]=b
        elif op==0x186b:
            i=ix();assert m[16]==15
            if 0xa000<=i<0xa03a:extra[i-0xa000]=b
            elif 0xd000<=i<=0xffff:m[i-0xc000]=b
            else:raise ValueError(hex(i))
        elif op==0x7e:put(m,w(),x)
        elif op==0x7c:put(m,w(),d)
        elif op==0x6c:put(m,ix(),d)
        elif op==0x1879:put(m,w(),0)
        elif op==0x1872:i=w();put(m,i,word(m,i)+1)
        elif op==0x72:i=w();m[i]=(m[i]+1)&255
        elif op==0x79:m[w()]=0
        elif op==0x69:m[ix()]=0
        elif op==0x41:d^=65280
        elif op==0x51:d^=255
        elif op==0x42:d=((a+1)&255)*256+b
        elif op==0x53:d=256*a+((b-1)&255)
        elif op==0x87:d=b
        elif op==0xc7:d=a*256
        elif op==0x49:lo=d&1;d>>=1
        elif op==0x59:d=d*2&65535
        elif op==0x48:d=(d*2&0xff00)+b
        elif op==0x55:d=256*a+((b*2+lo)&255)
        elif op==0x97:compare(a,0,255)
        elif op==0xf7:compare(m[w()],0,255)
        elif op==0x85:compare(a&byte())
        elif op==0xc5:compare(b&byte())
        elif op==0x81:compare(a,byte(),255)
        elif op==0xc1:compare(b,byte(),255)
        elif op==0x8c:compare(d,w())
        elif op==0x8e:compare(x,w())
        elif op==0xad:compare(y,word(m,ix()))
        elif op in (0x83,0xa3,0xb3,0xc3,0xe3):
            v=w() if op in (131,195) else word(m,w() if op==179 else ix())
            d=(d+v if op in (195,227) else d-v)&65535
            compare(d)
        elif op==0xc4:d&=0xff00+byte()
        elif op==0xca:d|=byte()
        elif op==0xf4:d&=0xff00+m[w()]
        elif op==0xc0:d=a*256+((b-byte())&255)
        elif op==0xcb:v=b+byte();lo=v>=256;d=a*256+(v&255)
        elif op==0xe8:
            address=ix()
            d^=p[off(m[0x15],address)]
        elif op==0xf8:d^=m[w()]
        else:raise ValueError(f'{pg:02X}:{loc:04X} opcode {op:X}')
    raise ValueError(f'limit at {pc:x}')
