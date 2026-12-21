"""Bounded CPU12X subset for the paths tested here. Execute bytes from P,
never the transcription. No devices, interrupts, cycles or exception emulation.
Only flags consumed by these paths. Global RAM is a separate synthetic fixture
at the high addresses used in this study. Unsupported ops fail closed.
"""
def off(pg,pc):
    if pg==253 and 0x4000<=pc<0x8000:return 0x50000+pc
    assert 0x8000<=pc<0xc000 and (224<=pg<=231 or 240<=pg<=255)
    return (pg-(224 if pg<240 else 232))*16384+pc-32768
def s(v): return v-65536 if v>=32768 else v
def div(a,b): return (-1 if (a<0)!=(b<0) else 1)*(abs(a)//abs(b))
def word(m,t): return m[t]*256+m[t+1]
def put(m,t,v): m[t]=v>>8&255; m[t+1]=v&255
def fixture(p):
    m=bytearray(65536)
    m[0x4000:0x8000]=p[0x54000:0x58000]
    return m
SP=0x3f00
def run(p,pg,pc,m,d=0,args=b'',stop=(),hooks=None,y=0,stack_top=SP,observe=None,image=None,fault=None,isolated=None,probe=None):
    stack=[]; sp=stack_top; x=0; z=lt=lo=False
    if probe is not None:
        assert isolated==1
        x,flags=probe;z=bool(flags&1);lo=bool(flags&2)
    m[sp+3:sp+3+len(args)]=args
    def byte():
        nonlocal pc
        if isolated is not None: # Keep block-entry tests out of the aggregate trace.
            v=p[off(pg,pc)]
        else:v=p[off(pg,pc)];pc+=1;return v
        pc+=1
        return v
    def w():return 256*byte()+byte()
    def ix():
        nonlocal x,y,sp,pc
        t=byte()
        if t in (0x6f,0x6e):y-=112-t;return y
        if t==0xae:sp-=2;return sp
        if t==0x70:y+=1;return y-1
        if t==0xfb:
            v=w();return word(m,(pc+v)&65535)
        if t==0xf6:return (sp+d)&65535
        if t==0x9e:return sp-2
        if t==0xe5:return (x+(d&255))&65535
        if t==0xb2:sp+=3;return sp-3
        if t==0xb5:sp+=6;return sp-6
        if t==0x30:x+=1;return x-1
        if t==0x31:x+=2;return x-2
        if t==0x76:y+=7;return y-7
        if t==0xb1:sp+=2;return sp-2
        if t==0xb0:sp+=1;return sp-1
        if t==0x71:y+=2;return y-2
        if t==0xe6:return (x+d)&65535
        if t==0xed:return (y+(d&255))&65535
        if t==0xee:return (d+y)&65535
        a=(x,y,sp)[(t>>6) if t<0xc0 else (t>>3)&3]
        if t<0xc0:
            assert not t&32
            return (a+(t&15)-(t&16))&65535
        v=(byte()-256*(t&1)) if t&3<2 else w()
        return word(m,(a+v)&65535) if t&3==3 else (a+v)&65535
    def cmp(u,v=0,bits=16):
        nonlocal z,lt,lo
        z=u==v
        if op in (0xd1,0x8e,0x8c,0x8d,0x188d,0x188e,0x18ae,0xc1,0xe1,0xf1,0xac,0xad,0xae,0xbc,0xbd,0xbe):lo=u<v
        lt=(u^(1<<(bits-1)))<(v^(1<<(bits-1)))
    def br(take,n=1):
        nonlocal pc
        r=int.from_bytes(bytes(byte() for _ in range(n)),'big',signed=True)
        if take:pc+=r
    for _ in range(300000):
        if isolated is not None and not stack:
            if not isolated:return pc,d,x,y,sp
            isolated-=1
        if observe is not None:observe(pg,pc,sp,d)
        if (pg,pc) in stop:return (pg,pc,d) if isinstance(stop,dict) else d
        if pg==253 and pc==0x4b1d:m[0x141]|=1 # INITAK fixture
        loc=pc;op=byte();a=d>>8;b=d&255
        if op==24:op=0x1800+byte()
        if pg==0xf0 and loc in (0xbfb8,0xbfbc,0xbee4,0xbee6):
            # Local F0 data reads in the DTC descriptor table, not global scratch.
            if op==0x1802:
                val=word(p,off(pg,ix()));put(m,ix(),val)
            elif op==0xec:d=word(p,off(pg,ix()));cmp(d)
            elif op==0xee:x=word(p,off(pg,ix()));cmp(x)
            else:raise ValueError(hex(op))
        elif op==10:
            if not stack:
                if isolated==0:return 0,d,x,y,sp
                assert sp==stack_top
                return d
            pg,pc,old=stack.pop()
            assert sp+3==old
            sp=old
        elif op==0x4b:
            post=byte();assert post in (0xe3,0xeb)
            loc=((x if post==0xe3 else y)+w())&65535;bank=m[loc+2];target=word(m,loc)
            if probe is not None:return bank*65536+target,d,x,y,sp
            if hooks and (bank,target) in hooks:
                h=hooks[bank,target];d=h(d,sp) if callable(h) else h
            else:
                stack.append((pg,pc,sp));sp-=3;pc=target;pg=bank
        elif op==0x4a:
            target=w();bank=byte()
            if probe is not None:return bank*65536+target,d,x,y,sp
            if hooks and (bank,target) in hooks:
                h=hooks[bank,target]
                d=h(d,sp) if callable(h) else h
            else:
                stack.append((pg,pc,sp));sp-=3;pc=target;pg=bank
        elif op==0x16:
            # Library ABI models. These entry points are not interpreted.
            f=w();v=(x<<16)+d;u=int.from_bytes(m[y:y+4],'big')
            if f==0x4c4d:
                prod=d*s(y);y=(prod>>16)&65535;d=prod&65535;continue
            if f==0x504c:
                assert 0x2000<=d<0x4000
                x=0x0f00;d|=0xc000;continue
            if f==0x5015:v*=u
            elif f==0x5037:lt=bool(v>>31);z=v==0;continue
            elif f in (0x4fb5,0x4fd1):
                t=u*v if f==0x4fd1 else div(u-(u>>31<<32),v-(v>>31<<32))
                put(m,y,t>>16);put(m,y+2,t);continue
            elif f==0x5004:
                val=(u-v)&0xffffffff;put(m,y,val>>16);put(m,y+2,val);continue
            elif f==0x4c4f:
                prod=s(d)*s(y);y=(prod>>16)&65535;d=prod&65535;continue
            elif f==0x4ed4:v=div(v-(v>>31<<32),u-(u>>31<<32))
            elif f==0x4ec6:v//=u
            elif f==0x4ecd:v%=u
            elif f==0x503f:lt=bool(u>>31);z=u==0;continue
            elif f==0x4bc7:
                from math import isqrt
                v=isqrt(v)
            else:raise ValueError(hex(f))
            x=(v>>16)&65535;d=v&65535
        elif op==5:
            assert byte()==255
            pc=word(p,off(pg,pc+d))
        elif op==0x180e:d=a*257;cmp(a,0,8)
        elif op==0x18fe:x=word(m,w());cmp(x)
        elif op==0x18ba:x|=word(m,w());cmp(x)
        elif op==0xba:d|=m[w()]<<8;cmp(d>>8,0,8)
        elif op==0 and hooks and (0,167) in hooks:
            assert byte()==167
            if probe is not None:return 167,d,x,y,sp
            d=hooks[0,167](d,sp)
        elif op==0x180f:
            d=b*257;cmp(b,0,8)
        elif op==6:pc=w()
        elif op==0x30:x=word(m,sp);sp+=2
        elif op==0x3a:d=word(m,sp);sp+=2
        elif op==0x53:b=(b-1)&255;d=256*a+b;cmp(b,0,8)
        elif op==0xf1:cmp(b,m[w()],8)
        elif op==31:br(not(m[w()]&byte()))
        elif op==0x47:d,lo=((a>>1)|(a&128))*256+b,a&1
        elif op==0x1857:y,lo=(y>>1)|(y&32768),y&1
        elif op==0x18e4:y&=word(m,ix());cmp(y)
        elif op==0x1847:x,lo=(x>>1)|(x&32768),x&1
        elif op==0x37:sp-=1;m[sp]=b
        elif op in (0x3b,0x34,0x35):sp-=2;put(m,sp,{59:d,52:x,53:y}[op])
        elif op==0x31:y=word(m,sp);sp+=2
        elif op==0x1b:sp=ix()
        elif op==0x19:y=ix()
        elif op==0x1a:x=ix()
        elif op==4:
            t=byte();r=byte()-256*bool(t&16)
            reg=t&7
            v={0:a,1:b,4:d,6:y}[reg]
            if not t&64:v=(v+(1 if t&128 else -1))&(255 if reg<=1 else 65535)
            if reg==0:d=256*v+b
            if reg==1:d=256*a+v
            if reg==4:d=v
            if reg==6:y=v
            if bool(v)==bool(t&32):pc+=r
        elif 0x20<=op<=0x2f or 0x1820<=op<=0x182f:
            br({32:True,34:not(lo or z),35:lo or z,36:not lo,37:lo,38:not z,39:z,42:not lt,43:lt,44:not lt,45:lt,46:not(lt or z),47:lt or z}[op&255],1+(op>255))
        elif op in (0xfc,0x18fc,0xcc,0xec):d=w() if op==0xcc else word(m,ix() if op==0xec else w());cmp(d)
        elif op in (0xf6,0x18f6,0xc6,0xe6):
            b=byte() if op==0xc6 else m[ix() if op==0xe6 else w()];d=a*256+b;cmp(b,0,8)
        elif op==0xa6:a=m[ix()];d=256*a+b;cmp(a,0,8)
        elif op in (0xb6,0x86):a=byte() if op==0x86 else m[w()];d=a*256+b;cmp(a,0,8)
        elif op in (0x7b,0x187b,0x6b):
            adr=ix() if op==0x6b else w()
            m[adr]=m[adr] & ~b if fault is not None and adr==263 else b
            cmp(b,0,8)
        elif op==0xfb:
            total=b+m[w()];lo=total>255;d=256*a+total%256;cmp(d&255,0,8)
        elif op==0xb4:a&=m[w()];d=a*256+b;cmp(a,0,8)
        elif op==0x18b4:x&=word(m,w());cmp(x)
        elif op==0x1885:cmp(x&w())
        elif op==0xf4:b&=m[w()];d=256*a+b;cmp(b,0,8)
        elif op==0x18a8:x^=word(m,ix());cmp(x)
        elif op==0x1884:x&=w();cmp(x)
        elif op==0x18aa:x|=word(m,ix());cmp(x)
        elif op==0xa4:a&=m[ix()];d=256*a+b;cmp(a,0,8)
        elif op==0xaa:a|=m[ix()];d=256*a+b;cmp(a,0,8)
        elif op==0x42:a=(a+1)&255;d=256*a+b;cmp(a,0,8)
        elif op==0x18fa:y|=word(m,w());cmp(y)
        elif op==0x18f4:y&=word(m,w());cmp(y)
        elif op==0x8e:cmp(x,w())
        elif op in (0x4c,0x4d):
            i=0x1000+byte();bits=byte()
            m[i]=m[i]|bits if op==76 else m[i]&~bits
        elif op==0x5b:m[0x1000+byte()]=b;cmp(b,0,8)
        elif op==0x5c:put(m,0x1000+byte(),d);cmp(d)
        elif op==0xdc:d=word(m,0x1000+byte());cmp(d)
        elif op==0xd1:cmp(b,m[0x1000+byte()],8)
        elif op==0xd6:b=m[0x1000+byte()];d=256*a+b;cmp(b,0,8)
        elif op==0xdd:y=word(m,0x1000+byte());cmp(y)
        elif op==0xde:x=word(m,0x1000+byte());cmp(x)
        elif op in (14,15,78,79):
            adr=ix() if op<16 else 0x1000+byte();mask=byte()
            br(not(m[adr]&mask) if op&1 else (m[adr]&mask)==mask)
        elif op==0x1870:
            i=w();put(m,i,-word(m,i)&65535);cmp(word(m,i))
        elif op==0xa9:
            t=a+m[ix()]+lo;lo=t>255;d=(t&255)*256+b;cmp(t&255,0,8)
        elif op==9:x=(x-1)&65535;cmp(x)
        elif op==0x1855:y,lo=(2*y+lo)&65535,y>>15
        elif op==0x18bb:
            t=x+word(m,w());x=t&65535;cmp(x);lo=t!=x
        elif op==0x18fb:
            t=y+word(m,w());y=t&65535;cmp(y);lo=t!=y
        elif op in (0x18e9,0x18f9):  # CPU12X ADEY. Z chains across the low word.
            v=word(m,ix() if op==0x18e9 else w())
            total=y+v+lo
            lt=s(y)+s(v)+lo<0
            y=total&65535
            z=z and y==0
            lo=total>65535
        elif op in (0x7a,0x6a):m[ix() if op==0x6a else w()]=a;cmp(a,0,8)
        elif op==0x6c and p[off(pg,pc)]==0xae:
            byte();sp-=2;put(m,sp,d);cmp(d)
        elif op in (0x7c,0x7d,0x7e,0x6c,0x6d,0x6e):
            val=(d,y,x)[(op&15)-12];put(m,ix() if op<112 else w(),val);cmp(val)
        elif op in (0xce,0xee):x=w() if op==0xce else word(m,ix());cmp(x)
        elif op==0xfe:x=word(m,w());cmp(x)
        elif op==0xfd:y=word(m,w());cmp(y)
        elif op in (0xcd,0xed):y=w() if op==0xcd else word(m,ix());cmp(y)
        elif op==0x1802:i=ix();put(m,ix(),word(m,i))
        elif op==0x1804:i=w();put(m,w(),word(m,i))
        elif op==0x1805:i=ix();put(m,w(),word(m,i))
        elif op==0x1801:i=ix();put(m,i,word(m,w()))
        elif op==0x180d:i=ix();m[w()]=m[i]
        elif op==0x180c:i=w();m[w()]=m[i]
        elif op==0x180a:i=ix();m[ix()]=m[i]
        elif op==0x1809:i=ix();m[i]=m[w()]
        elif op==0x87:d=b;cmp(0)
        elif op==0xc7:d=a*256;cmp(0)
        elif op==0x1887:x=0;cmp(0)
        elif op==0xd7:cmp(b,0,8)
        elif op==0x187c:put(m,w(),d);cmp(d)
        elif op==0xf7:cmp(m[w()],0,8)
        elif op==0x52:b=(b+1)&255;d=256*a+b;cmp(b,0,8)
        elif op==0x97:cmp(a,0,8)
        elif op==0xc5:cmp(b&byte(),0,8)
        elif op==0x85:cmp(a&byte(),0,8)
        elif op==0xe8:d^=m[ix()];cmp(d&255,0,8)
        elif op==0xc1:cmp(b,byte(),8)
        elif op==0xe1:cmp(b,m[ix()],8)
        elif op==0xbd:cmp(y,word(m,w()))
        elif op==0xbe:cmp(x,word(m,w()))
        elif op==0xbc:cmp(d,word(m,w()))
        elif op==0x8c:cmp(d,w())
        elif op==0x8d:cmp(y,w())
        elif op==0xac:cmp(d,word(m,ix()))
        elif op==0xae:cmp(x,word(m,ix()))
        elif op==0xad:cmp(y,word(m,ix()))
        elif op==0x188d:cmp(y,w()+lo)
        elif op in (0x18ad,0x18ae,0x188e,0x18be):
            h=w() if op==0x188e else word(m,w() if op==0x18be else ix())
            q=y if op==0x18ad else x
            lt=s(q)<s(h)+lo
            z=z and q==h
            lo=q<h+lo
        elif op==12:i=ix();m[i]|=byte()
        elif op==0x1c:i=w();m[i]|=byte()
        elif op in (0x1d,13):i=w() if op==29 else ix();m[i]&=255-byte()
        elif op==30:br(bool(m[w()]&byte()))
        elif op==0x1879:put(m,w(),0);cmp(0)
        elif op==0x18ea:y|=word(m,ix());cmp(y)
        elif op==0x18c4:y&=w();cmp(y)
        elif op in (0xc4,0xca,0xfa,0xea,0xeb,0xe0,0xcb,0xc0):
            v=m[ix()] if op>>4==14 else m[w()] if op==250 else byte()
            byte_before=b
            b=(b&v if op==196 else b|v if op in (202,250,234) else b-v if op in (192,224) else b+v)&255
            if op in (0xcb,0xc0,0xe0,0xeb):
                lo=(byte_before<v if op in (0xc0,0xe0) else byte_before+v>255)
            d=256*a+b;cmp(b,0,8)
        elif op in (0x18f0,0x18e0):y=(y-word(m,w() if op==0x18f0 else ix()))&65535;cmp(y)
        elif op==0x18e2:y=(y-word(m,ix())-lo)&65535;cmp(y)
        elif op==0x18b2:x=(x-word(m,w())-lo)&65535;cmp(x)
        elif op==0xf3:
            t=d+word(m,w());d=t&65535;cmp(d);lo=t!=d
        elif op in (0x83,0xc3,0xe3,0xa3,0xb3,0x18e3,0x18a3):
            v=w() if op in (131,195) else word(m,w() if op==179 else ix())
            t=d+(lo if op>255 else 0)+v if op&64 else d-v-(lo if op>255 else 0)
            d=t&65535;cmp(d);lo=t!=d
        elif op==0x18b9:x=(x+word(m,w())+lo)&65535;cmp(x)
        elif op in (0x18a9,0x18a2):
            x=(x+(1 if op==0x18a9 else -1)*(word(m,ix())+lo))&65535;cmp(x)
        elif op==3:y=(y-1)&65535;cmp(y)
        elif op==2:y=(y+1)&65535;cmp(y)
        elif op==8:x=(x+1)&65535
        elif op==0x1841:x^=65535
        elif op==0x41:d^=65280
        elif op==0x51:d^=255
        elif op==0x1850:y=(-y)&65535;cmp(y)
        elif op==0x1840:x=(-x)&65535;cmp(x)
        elif op in (0x1860,0x1864,0x1868,0x1878,0x1869,0x1863,0x1862):
            i=w() if op==0x1878 else ix();v=word(m,i)
            val={0:-v,3:v-1,4:v>>1,8:v*2,9:0,2:v+1}[op&15]&65535;put(m,i,val);cmp(val)
        elif op in (0x64,0x69,0x62,0x72,0x79):
            i=ix() if op<112 else w();m[i]=m[i]>>1 if op==100 else 0 if op&15==9 else (m[i]+1)&255;cmp(m[i],0,8)
        elif op==0x18fd:y=word(m,w());cmp(y)
        elif op==0x18ee:x=word(m,ix());cmp(x)
        elif op==0x187d:put(m,w(),y);cmp(y)
        elif op==0x186e:put(m,ix(),x);cmp(x)
        elif op==0x73:
            i=w();m[i]=(m[i]-1)&255;cmp(m[i],0,8)
        elif op==0x18a4:x&=word(m,ix());cmp(x)
        elif op==0x50:d=a*256+(-b&255);lo=b!=0;cmp(d&255,0,8)
        elif op in (0x89,0x82):
            t=a+(1 if op==0x89 else -1)*(byte()+lo)
            lo=t!=t%256;d=(t&255)*256+b;cmp(t&255,0,8)
        elif op==0xf0:
            t=b-m[w()];lo=t<0;d=a*256+(t&255);cmp(t&255,0,8)
        elif op==0x55:d,lo=a*256+((2*b+lo)&255),b>>7
        elif op==0x54:d=256*a+(b>>1);lo=b&1
        elif op==0x48:lo=a>>7;d=((a*2&255)<<8)|b;cmp(d>>8,0,8)
        elif op==0x58:d=256*a+((2*b)&255);lo=b>>7
        elif op==0x59:d=d*2&65535;lo=a>>7
        elif op==0x49:lo=d&1;d>>=1
        elif op==0x1854:lo=y&1;y>>=1
        elif op==0x1846:x,lo=(x>>1)+32768*lo,x&1
        elif op in (0x1872,0x1873):
            loc=w();val=(word(m,loc)+(1 if op==0x1872 else -1))&65535;put(m,loc,val);cmp(val)
        elif op==0x63:
            loc=ix();m[loc]=(m[loc]-1)&255;cmp(m[loc],0,8)
        elif op==0x18e7:cmp(word(m,ix()))
        elif op==0x18f7:cmp(word(m,w()))
        elif op==0x18e6:b=m[ix()];d=a*256+b;cmp(b,0,8)
        elif op==0x18ec:
            at=ix();d=word(image if image is not None and m[16]==16 else m,at);cmp(d)
            if fault==at and m[16]==16:m[263]|=2
        elif op==0x186b:m[ix()]=b;cmp(b,0,8)
        elif op==0x186c:put(m,ix(),d);cmp(d)
        elif op==0x18ed:y=word(m,ix());cmp(y)
        elif op==0x180b:v=byte();m[w()]=v
        elif op==0x1852:y=(y+1)&65535;cmp(y)
        elif op==0xa8:a^=m[ix()];d=a*256+b;cmp(a,0,8)
        elif op==0x84:a&=byte();d=a*256+b;cmp(a,0,8)
        elif op==0xe4:b&=m[ix()];d=a*256+b;cmp(b,0,8)
        elif op==0x188b:
            t=x+w();x=t&65535;lo=t>65535;cmp(x)
        elif op==0x18cb:y=(y+w())&65535;cmp(y)
        elif op==0x18ab:
            u=x+word(m,ix());x=u&65535;lo=u!=x;cmp(x)
        elif op==0x1851:y^=65535
        elif op==0x18eb:y=(y+word(m,ix()))&65535;cmp(y)
        elif op==0xe7:cmp(m[ix()],0,8)
        elif op==0x18c7:y=0;cmp(0)
        elif op==0x1858:y=y*2&65535
        elif op==0x1844:lo=x&1;x>>=1
        elif op==0x1845:x,lo=(x*2+lo)&65535,x>>15
        elif op==0x46:d,lo=((a>>1)+128*lo)*256+b,a&1
        elif op==0x56:d,lo=a*256+(b>>1)+128*lo,b&1
        elif op==0x45:d,lo=((a*2+lo)&255)*256+b,a>>7
        elif op==0x12:d=a*b
        elif op in (0x13,0x1813):
            v=d*y if op==19 else s(d)*s(y);y=v>>16&65535;d=v&65535
        elif op in (0x1810,0x1815):
            v,u=(d,x) if op==0x1810 else (s(d),s(x))
            q=div(v,u);x=q&65535;d=(v-q*u)&65535
        elif op==0xb7:
            t=byte()
            if t==0x85:a,x=x&255,a;d=a*256+b
            elif t==0xd6:x,y=y,x
            elif t==1:d=a*257
            elif t==0x81:d=b*256+a
            elif t==0x95:x=b
            elif t==0x10:d=b*257
            elif t==1:d=a*257
            elif t==4:d=(a-256*(a>=128))&65535
            elif t==0x16:y=(b-256*(b>=128))&65535
            elif t==0xc5:x,d=d,x
            elif t==0x45:x=d
            elif t==0x56:y=x
            elif t==0x54:d=x
            elif t==0x14:d=(b-256*(b>=128))&65535
            elif t==0x46:y=d
            elif t==0x96:y=b
            elif t==0x64:d=y
            elif t==0x65:x=y
            elif t==0x74:d=sp
            elif t==0x4d:x=65535 if a>=128 else 0
            elif t==0x84:d=a
            else:raise ValueError(hex(t))
        else:raise ValueError(f'{pg:02x}:{loc:04x} opcode={op:x}')
    raise ValueError("step limit")

