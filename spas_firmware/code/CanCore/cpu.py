"""Bounded CPU12X oracle. ROM fetches, stack arguments, table and indirect
calls. Static peripherals, no instruction timing. See docs/CanCore."""
from struct import pack,unpack
def bits(v):return int.from_bytes(pack('>f',v),'big')
def fp(u):return unpack('>f',u.to_bytes(4,'big'))[0]
def signed(v):return (v^32768)-32768
def off(pg,pc):
    if pc>=0xc000 or 0x4000<=pc<0x8000:return 0x50000+pc
    assert 0x8000<=pc<0xc000 and (224<=pg<=231 or 240<=pg<=255)
    return (pg-(224 if pg<240 else 232))*16384+pc-32768

def word(m,i):return m[i]*256+m[i+1]
def put(m,i,v):m[i]=v>>8&255;m[i+1]=v&255

def run(p,pg,pc,m,*,d=0,accept=1,sp=0x4000,events=None,service=None,observe=None):
    x=y=0
    z=lo=neg=False
    if events is None:events=[]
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
        if t==0xf6:return (sp+d)&65535
        if t==0x6f:y-=1;return y
        if t==0x6e:y-=2;return y
        if t==0xae:sp-=2;return sp
        if t==0xe2:return (x+w())&65535
        if t==0xeb:return word(m,(y+w())&65535)
        if t==0xe6:return (x+d)&65535
        if t in (0xf0,0xf1):return sp+byte()-(256 if t==0xf1 else 0)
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
    for step in range(15000):

        loc=pc
        if observe is not None:observe(pg,loc)
        op=byte();a=d>>8;b=d&255
        if op==24:op=0x1800+byte()
        if op in (10,11):return d
        if op==0:events.append(loc)
        elif op in (0xa7,0x183e): 
            if op==0x183e:return 2
        elif op in (0x4a,0x4b):
            if op==0x4a:target=w();bank=byte()
            else:
                t=byte();assert t in (227,235)
                ptr=w()+(x if t==227 else y)
                target=word(m,ptr);bank=m[ptr+2]
            call=bank*65536+target
            if call in (0xf083b6,0xf085ef,0xe58cb2,0xe58d03,0xe58d55,0xe58da7):
                events.append(target.to_bytes(2,'big')+m[sp:sp+9])
            elif call==0xf9a610:
                events.append(0xa610)
                from machine import run as math_run
                d=math_run(p,bank,target,m,d=d,stack_top=sp-3)
            elif call==0xf0bc28:
                events.append(b*256+m[sp])
                if service:service(call,d,sp)
            elif call in (0xf69a74,0xf692ef,0xf698b3):
                events.append(target);d=accept if not service else service(call,d,sp)
            elif call in (0xf880d2,0xf880dd):pass
            else:
                assert bank in (0xfd,0xf4,0xf9,0xe0,0xe5,0xf8,0xf0,0xe4,0xf7),hex(call)
                m[sp-3]=pg;put(m,sp-2,pc)
                d=run(p,bank,target,m,d=d,accept=accept,sp=sp-3,events=events,service=service,observe=observe)
        elif op==0x16:
            fn=w();v=x*65536+d;u=int.from_bytes(m[y:y+4],'big')
            if fn==0x50b1:v=bits(d)
            elif fn==0x4de3:v=bits(fp(v)*fp(u))
            elif fn==0x4d5d:v=bits(fp(v)/fp(u))
            elif fn==0x4c64:v=bits(fp(v)+fp(u))
            elif fn==0x4e60:v=int(fp(v))
            elif fn==0x4ec6:v//=u
            else:raise ValueError(hex(fn))
            x=v>>16;d=v&65535
        elif op==5:
            assert byte()==255
            pc=word(p,off(pg,pc+d))
        elif op==6:pc=w()
        elif op==16:byte()
        elif op==19:y,d=divmod(d*y,65536)
        elif op==18:d=a*b
        elif op in (0x1810,0x1815):
            l,r=(signed(d),signed(x)) if op==0x1815 else (d,x)
            q=int(l/r);d=(l-q*r)&65535;x=q&65535
        elif op==0x34:sp-=2;put(m,sp,x)
        elif op==0x18fc:d=word(m,w());compare(d)
        elif op==0x187c:put(m,w(),d);compare(d)
        elif op==0x18f6:d=a*256+m[w()];compare(d&255)
        elif op==0x1860:i=ix();put(m,i,-word(m,i))
        elif op==0x3b:sp-=2;put(m,sp,d)
        elif op==0x37:sp-=1;m[sp]=b
        elif op==0x30:x=word(m,sp);sp+=2
        elif op==0x31:y=word(m,sp);sp+=2
        elif op==0x1b:sp=ix()
        elif op==0x1a:x=ix()
        elif op==0x19:y=ix()
        elif op==0xb7:
            t=byte()
            if t==0x74:d=sp
            elif t==0x84:d=a
            elif t==0x14:d=b if b<128 else b+65280
            elif t==0x56:y=x
            elif t==0x65:x=y
            elif t==0x45:x=d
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
            v=(v+(0 if t&64 else 1 if t&128 else -1))&(255 if reg==1 else 65535)
            if reg==1:d=256*a+v
            elif reg==4:d=v
            elif reg==5:x=v
            else:y=v
            if bool(v)==bool(t&32):pc+=delta
        elif op==32 and loc in (0xcfd2,0xcfe4):
            assert byte()==254;return 1
        elif op in (44,45,46,47,0x182c):
            branch({44:not neg,45:neg,46:not (neg or z),47:neg or z}[op&255],1+(op>255))
        elif op in (32,37,38,39,42,43,36,35,34,0x1820,0x1825,0x1826,0x1824,0x1827):
            branch({32:True,34:not(lo or z),37:lo,38:not z,39:z,42:not neg,43:neg,36:not lo,35:lo or z}[op&255],1+(op>255))
        elif loc in (0x4249,0x43eb) and op in (0x1e,0x1f):
            # peripheral acknowledges INITRQ in this snapshot
            m[321]=(m[321]&254)|(m[320]&1);w();byte();byte()
        elif op==0x1e:
            v=m[w()];mask=byte();branch(v&mask==mask)
        elif op==0x0f:branch(not(m[ix()]&byte()))
        elif op==0x0c:i=ix();m[i]|=byte()
        elif op==0x0d:i=ix();m[i]&=255-byte()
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
        elif op==0xfd:y=word(m,w());compare(y)
        elif op==0xfe:x=word(m,w());compare(x)
        elif op in (0xcd,0xed):y=w() if op==0xcd else word(m,ix());compare(x if op in (206,238) else y)
        elif op in (0xce,0xee):x=w() if op==0xce else word(m,ix());compare(x if op in (206,238) else y)
        elif op in (0xcc,0xfc,0xec):
            if op==204:d=w()
            else:
                i=w() if op==252 else ix()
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
        elif op==0x6a:m[ix()]=a
        elif op==0x6d:put(m,ix(),y);compare(y)
        elif op==0x6e:put(m,ix(),x);compare(x)
        elif op==0x7d:put(m,w(),y)
        elif op==0x5d:put(m,4096+byte(),y)
        elif op==0x5e:put(m,4096+byte(),x)
        elif op==0x96:d=m[4096+byte()]*256+b;compare(d>>8)
        elif op==0x8d:compare(y,w())
        elif op==0xac:compare(d,word(m,ix()))
        elif op==0xe1:compare(b,m[ix()],255)
        elif op==0x18c7:y=0;compare(y)
        elif op==0x1887:x=0;compare(x)
        elif op==0x18d7:compare(y)
        elif op==0x1858:y=y*2&65535
        elif op==0x1848:x=x*2&65535
        elif op==0x1844:lo=x&1;x>>=1
        elif op==0x1841:x^=65535
        elif op==0x1851:y^=65535
        elif op==0x1850:y=-y&65535
        elif op==0x18ea:y|=word(m,ix());compare(y)
        elif op==0x18aa:x|=word(m,ix());compare(x)
        elif op==0x18a9:x=(x+word(m,ix())+lo)&65535
        elif op==0x18c4:y&=w();compare(y)
        elif op==0x1884:x&=w();compare(x)
        elif op==0x1894:x&=word(m,4096+byte());compare(x)
        elif op==0x18d4:y&=word(m,4096+byte());compare(y)
        elif op==0x18a4:x&=word(m,ix());compare(x)
        elif op==0x18e4:y&=word(m,ix());compare(y)
        elif op==0x1869:put(m,ix(),0)
        elif op==0x1878:i=w();put(m,i,2*word(m,i))
        elif op in (0x1862,0x1863,0x1864):
            i=ix();v=word(m,i);put(m,i,v>>1 if op==0x1864 else v+(1 if op==0x1862 else -1));compare(word(m,i))
        elif op in (2,3):y=(y+(1 if op==2 else -1))&65535;compare(y)
        elif op==0x73:i=w();m[i]=(m[i]-1)&255;compare(m[i])
        elif op==0x58:d=256*a+(b*2&255)
        elif op==0x54:lo=b&1;d=256*a+(b>>1)
        elif op==0x46:d,lo=(a//2+128*lo)*256+b,a&1
        elif op==0x56:d,lo=256*a+b//2+128*lo,b&1
        elif op==0x45:d,lo=((2*a+lo)&255)*256+b,a>>7
        elif op==0x52:d=256*a+((b+1)&255)
        elif op in (0xea,0xfa):d|=m[ix() if op==234 else w()];compare(d&255)
        elif op in (0xeb,0xdb):
            v=b+m[ix() if op==235 else 4096+byte()]
            d=256*a+(v&255);lo=v>255
        elif op==0xf0:v=m[w()];lo=b<v;d=256*a+((b-v)&255)
        elif op==0x82:d=((a-byte()-lo)&255)*256+b
        elif op==0xf3:d=(d+word(m,w()))&65535
        elif op==0x7e:put(m,w(),x)
        elif op==0x7c:put(m,w(),d);compare(d)
        elif op==0x6c:put(m,ix(),d);compare(d)
        elif op==0x1879:put(m,w(),0)
        elif op==0x1872:i=w();put(m,i,word(m,i)+1)
        elif op==0x72:i=w();m[i]=(m[i]+1)&255
        elif op==0x79:m[w()]=0
        elif op==0x69:m[ix()]=0
        elif op==0x41:d^=65280
        elif op==0x51:d^=255
        elif op==0x42:d=((a+1)&255)*256+b
        elif op==0x53:d=256*a+((b-1)&255);compare(d&255)
        elif op==0x87:d=b
        elif op==0xc7:d=a*256
        elif op==0x49:lo=d&1;d>>=1
        elif op==0x59:d=d*2&65535
        elif op==0x48:d=(d*2&0xff00)+b
        elif op==0x55:d,lo=256*a+((b*2+lo)&255),b>>7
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
            t=d+v if op in (195,227) else d-v;d=t&65535
            compare(d);lo=t>65535
        elif op==0xc4:d&=0xff00+byte();compare(d&255)
        elif op==0xca:d|=byte()
        elif op==0xf4:d&=0xff00+m[w()];compare(d&255)
        elif op==0xc0:d=a*256+((b-byte())&255);compare(d&255)
        elif op==0xcb:v=b+byte();lo=v>=256;d=a*256+(v&255)
        elif op==0xe8:
            address=ix()
            d^=m[address]
        elif op==0xf8:d^=m[w()]
        else:raise ValueError(f'{pg:02X}:{loc:04X} opcode {op:X}')
    raise ValueError(f'limit at {pc:x}')
