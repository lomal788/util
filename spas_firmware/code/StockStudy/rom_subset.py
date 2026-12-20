"""Read-only instruction subset for regression. No host execution of ROM.
Only implements forms reached in the selected test cases. Calls use a private
stack or explicitly named stubs. PC-relative jumps use the original ROM table.
"""
def s8(x): return x if x<128 else x-256
def s16(x): return x if x<32768 else x-65536
def get(w,i): return 256*w[i]+w[i+1]
def put(w,i,n): w[i]=n>>8; w[i+1]=n&255
def run(p,page,pc,m,b=0,args=(),stubs=None,stop=None,a0=0,initsp=None):
    base=(page-(224 if page<240 else 232))*16384-32768
    z=lt=lo=False
    a=a0; y=x=0
    stack=bytearray(512)
    sp=256
    stack[259:259+len(args)]=bytes(args)
    if initsp:
        for offset,val in initsp.items(): stack[sp+offset]=val
    calls=[]
    for _ in range(3000):
        if isinstance(stop,tuple) and pc in stop: return pc
        if pc==stop: return b
        i=base+pc
        op=p[i]
        v=p[i+1]
        addr=get(p,i+1)
        if op==10:
            if not calls: return 256*a+b
            pc,sp=calls.pop()
        elif op==0x4a:
            bank=p[i+3]
            if stubs and (bank,addr) in stubs:
                ret=stubs[bank,addr]
                if callable(ret): ret=ret(stack,sp,a*256+b)
                a,b=divmod(ret,256)
                pc+=4
            else:
                if bank!=page: raise ValueError(('call',hex(bank),hex(addr)))
                calls.append((pc+4,sp))
                sp-=3
                pc=addr
        elif op==0x37: sp-=1; stack[sp]=b; pc+=1
        elif op==0x3b: sp-=2; put(stack,sp,a*256+b); pc+=1
        elif op==0x31: y=get(stack,sp); sp+=2; pc+=1
        elif op==0x1b:
            if v in (0xf0,0xf1): sp+=p[i+2]-(v&1)*256; pc+=3
            else: sp+=v-128-(32 if v&16 else 0); pc+=2
        elif op==0x87: a=0; z=True; lt=False; pc+=1
        elif op==0xc7: b=0; z=True; lt=False; pc+=1
        elif op==0x59:
            a,b=divmod((a*256+b)*2&65535,256); pc+=1
        elif op==5 and v==255: pc=get(p,i+2+256*a+b)
        elif op==6: pc=addr
        elif op==4:
            if v==0x21: b=(b-1)&255
            take={0x21:b!=0,0x41:b==0,0x61:b!=0,0x44:(a|b)==0}[v]
            pc+=3+(s8(p[i+2]) if take else 0)
        elif op==0x18 and v in (0x26,0x27):
            pc+=4+(s16(get(p,i+2)) if z==(v==0x27) else 0)
        elif op in (32,34,35,36,37,38,39,44,45,46,47):
            take={32:True,34:not(lo or z),35:lo or z,36:not lo,37:lo,
                  38:not z,39:z,44:not lt,45:lt,46:not(lt or z),47:lt or z}[op]
            pc+=2+(s8(v) if take else 0)
        elif op==0x1f: pc+=5+(s8(p[i+4]) if m[addr]&p[i+3]==0 else 0)
        elif op in (0x1c,0x1d):
            mask=p[i+3]
            m[addr]=m[addr]|mask if op==0x1c else m[addr]&~mask
            z=m[addr]==0; pc+=4
        elif op in (0xc1,0xe1):
            t=v if op==0xc1 else stack[sp+v-128]
            z=b==t; lo=b<t; lt=s8(b)<s8(t); pc+=2
        elif op==0x18 and v in (0xf6,0x7b,0xfc,0x7c,0xfd,0x7d):
            ad=get(p,i+2)
            if v==0xf6: b=m[ad]
            elif v==0x7b: m[ad]=b
            elif v==0xfc: a,b=m[ad:ad+2]
            elif v==0x7c: put(m,ad,a*256+b)
            elif v==0xfd: y=get(m,ad)
            else: put(m,ad,y)
            val=b if v in (0xf6,0x7b) else get(m,ad)
            z=val==0; lt=val>=(128 if v in (0xf6,0x7b) else 32768); pc+=4
        elif op==0x18 and v==0x0d: m[get(p,i+3)]=stack[sp+p[i+2]-128]; pc+=5
        elif op==0x18 and v==0x0a and p[i+2]==0xea:
            stack[sp+p[i+5]-128]=m[y+get(p,i+3)]; pc+=6
        elif op==0x18 and v==0x0a and p[i+2:i+4]==b'\xe6\xee':
            m[y+256*a+b]=m[x+256*a+b]; pc+=4
        elif op==0x18 and v==2 and p[i+2]==0xea:
            put(m,y+get(p,i+6),get(m,y+get(p,i+3))); pc+=8
        elif op==0x18 and v==4:
            put(m,get(p,i+4),get(m,get(p,i+2))); pc+=6
        elif op==0xfc: a,b=m[addr:addr+2]; lt=a>=128; pc+=3
        elif op==0x35: sp-=2; put(stack,sp,y); pc+=1
        elif op==0x19: y+=v-64; pc+=2
        elif op==0xac and v in (0x48,0x4c):
            t=get(m,y+v-64); val=a*256+b
            z=val==t; lt=s16(val)<s16(t); pc+=2
        elif op==0x18 and v==0x50: y=(-y)&65535; pc+=2
        elif op==0x18 and v==2 and p[i+2]==10:
            put(m,y+2,get(m,x+10)); pc+=4
        elif op==0x18 and v==0x69: put(m,y+4,0); pc+=3
        elif op==0x18 and v==1: put(m,y,get(m,get(p,i+3))); pc+=5
        elif op in (0x8c,0xbc):
            t=addr if op==0x8c else get(m,addr); val=a*256+b
            z=val==t; lo=val<t; lt=s16(val)<s16(t); pc+=3
        elif op==0x18 and v==2:
            pc+=2
            loc=[]
            for k in range(2):
                t=p[base+pc]; pc+=1
                if t==240: loc.append(sp+p[base+pc]); pc+=1
                else: loc.append(sp+t-128)
            put(stack,loc[1],get(stack,loc[0]))
        elif op==0x18 and v==0x60:
            pos=sp+p[i+2]-128; put(stack,pos,-get(stack,pos)&65535); pc+=3
        elif op in (0x86,0xb6):
            a=v if op==0x86 else m[addr]; z=a==0; pc+=2+(op==0xb6)
        elif op in (0xcc,0xcd,0xc3):
            if op==0xcd: y=addr
            else: a,b=divmod((addr+(a*256+b if op==0xc3 else 0))&65535,256)
            pc+=3
        elif op in (0xec,0xac,0xa3,0x6c,0x6d,0x6e,0xee,0xed):
            pos=sp+(p[i+2] if v==240 else v-128)
            val=a*256+b
            if v==0xea and op==0xec:
                a,b=m[y+get(p,i+2):y+get(p,i+2)+2]; pc+=4; continue
            t=get(stack,pos)
            if op==0x6c: put(stack,pos,val); z=val==0; lt=s16(val)<0
            elif op==0xec: a,b=divmod(t,256); lt=a>=128
            elif op==0x6d: put(stack,pos,y)
            elif op==0x6e: put(stack,pos,x)
            elif op==0xee: x=t
            elif op==0xed: y=t
            else:
                z=val==t; lt=s16(val)<s16(t); lo=val<t
                if op==0xa3: a,b=divmod((val-t)&65535,256)
            pc+=2+(v==240)
        elif op==0xb7:
            if v==0x64: a,b=divmod(y,256)
            elif v==0x96: y=b
            elif v==0x46: y=a*256+b
            elif v==0x74: a,b=divmod(sp,256)
            else: raise ValueError(hex(v))
            pc+=2
        elif op==0x12: a,b=divmod(a*b,256); pc+=1
        elif op==3: y=(y-1)&65535; pc+=1
        elif op in (0x62,0x69,0x6b):
            pos=sp+v-128
            stack[pos]={0x62:(stack[pos]+1)&255,0x69:0,0x6b:b}[op]
            z=not stack[pos]; pc+=2
        elif op in (0x79,0x7b,0x72,0x73,0xf7):
            t=m[addr]
            m[addr]={0x79:0,0x7b:b,0x72:(t+1)&255,0x73:(t-1)&255,0xf7:t}[op]
            z=m[addr]==0; pc+=3
        elif op==0xc5: z=not(b&v); pc+=2
        else:
            if op==0xf6: b=m[addr]; pc+=3
            elif op==0xe6 and v==0xea: b=p[0x54000+get(p,i+2)-0x4000+y]; pc+=4
            elif op==0xe6 and v==240: b=stack[sp+p[i+2]]; pc+=3
            elif op==0xe6: b=stack[sp+v-128]; pc+=2
            elif op==0x53: b=(b-1)&255; pc+=1
            elif op==0x52: b=(b+1)&255; pc+=1
            elif op==0xc0: b=(b-v)&255; pc+=2
            elif op==0xcb: b=(b+v)&255; pc+=2
            elif op==0xc6: b=v; pc+=2
            elif op==0xc4: b&=v; pc+=2
            elif op==0xca: b|=v; pc+=2
            elif op==0xfa: b|=m[addr]; pc+=3
            elif op==0xf8: b^=m[addr]; pc+=3
            elif op==0xd7: pc+=1
            else: raise ValueError(('unsupported',hex(pc),hex(op),hex(v)))
            z=b==0; lt=b>=128
    raise RuntimeError('Step limit')

