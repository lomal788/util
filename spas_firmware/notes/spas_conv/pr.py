# IR → C
import be,opt,hc,cg,collections,re,typ
NV=0x11F6
from be import *
from ex import *
RNG={('s',64):(-2**63,2**63-1),('u',24):(0,2**24-1),('u',8):(0,255),('s',8):(-128,127),('u',16):(0,65535),('s',16):(-32768,32767),('s',32):(-2**31,2**31-1),('u',32):(0,2**32-1),('u',1):(0,1)}
P_=dict(at=20,un=15,mul=13,add=12,sh=11,rel=10,eq=9,band=8,bxor=7,bor=6,land=5,lor=4)
def nm(g): return cg.pa(g).lower().replace(':','_')
class V:
    """C 식: s 글, p 우선순위, lo–hi 정확한 값의 범위(값 ≡ e mod 2^w), u 부호 없는 32비트 형인가"""
    def __init__(v,s,p,lo,hi,u=False): v.s=s;v.p=p;v.lo=lo;v.hi=hi;v.u=u
    def at(v,p): return v.s if v.p>=p else '('+v.s+')'
def num(x):
    if -10000<x<10000 : return str(x) if x>=0 else '-%d'%-x
    return '0x%X'%x if x>=0 else ('-0x%X'%-x if x>-2**31 else 'INT32_MIN')
FOR={}   # 주소 → (폭, 읽는 C 식)
class Pr:
    def __init__(p,f):
        p.f=f; p.g=f.g; p.names(); p.out=[]; p.used=set()
    # ---- 변수
    def names(p):
        f=p.f; vs=[]; 
        for a in f.args: vs.append(a)
        for b in f.B:
            for q in f.B[b]:
                if q[0]in('=','call') and q[1] and q[1] not in vs: vs.append(q[1])
        for b,q in f.stm():
            for e in f.rds(q):
                for x in walk(e):
                    if x[0]=='v' and x not in vs: vs.append(x)
        for t in f.T.values():
            if len(t)>1 and t[1]:
                for x in walk(t[1]):
                    if x[0]=='v' and x not in vs: vs.append(x)
        sc=collections.Counter(); ptr=typ.PV[p.g]
        def look(e,ctx):
            t=e[0]
            if t=='v': sc[e]+=ctx; return
            if t=='m':
                a=e[3]
                look(a,1 if e[3][1]==16 else 0); return
            if t in('sx','lts','les','>>s','/s','%s','ldiv','neg'): c=-2
            elif t in('zx','ltu','leu','>>','/u','%u','ldivu','/e','%e','sqrt','lmodu','hi','cat'): c=2
            elif t in('+','-','*','tr','<<') : c=ctx
            else: c=0
            for i,x in enumerate(kids(e)):
                if t in('>>s','<<','>>') and i==1: look(x,1)
                else: look(x,c)
        for b,q in f.stm():
            if q[0]=='=': look(q[2],0)
            elif q[0]=='st': look(('m',8,0,q[2]),0); look(q[3],0)
            elif q[0]=='call':
                for a in q[3]: look(a,0)
        for t in f.T.values():
            if len(t)>1 and t[1]: look(t[1],0)
        # 같은 부호로 옮기는 사이도 본다
        for _ in range(3):
            for b,q in f.stm():
                if q[0]=='=' and q[2][0]=='v' and not sc[q[1]]: sc[q[1]]=sc[q[2]]
        p.sg={v:(sc[v]<0 and v not in ptr) for v in vs}; p.nm={}
        for v in vs:
            if v[1]==32 and sc[v]<=0: p.sg[v]=True
        used=set(); n=collections.Counter()
        def fresh(c):
            while True:
                n[c]+=1; x=c+str(n[c]) if n[c]>1 or c in'nqr' else c
                if x not in used: used.add(x); return x
        for i,v in enumerate(vs):
            if v in f.args: x=fresh('p') if v in ptr and v[1]==16 else fresh('abcdeghi'[min(7,sum(1 for a in f.args[:i] if a not in ptr))])
            elif v in ptr and v[1]==16: x=fresh('q')
            else: x=fresh({8:'k',16:'n',32:'l'}[v[1]] if v[1] in(8,16,32) else 'n')
            p.nm[v]=x
        p.vs=vs
    def ty(p,v): return 'uint8_t *' if v in typ.PV[p.g] else ('int' if p.sg[v] else 'uint')+'%d_t'%v[1]
    # ---- 식
    def cast(p,v,k,w):
        lo,hi=RNG[k,w]
        if lo<=v.lo and v.hi<=hi: return v
        return V('(%sint%d_t)'%('' if k=='s' else 'u',w)+v.at(P_['un']),P_['un'],lo,hi,k=='u' and w==32)
    def E(p,e,k=None):
        """k: 'u' 's' 정확한 값, None 은 2^w 로 같으면 된다"""
        w=e[1]; v=p.E0(e,k)
        if k is None:
            return v
        return p.cast(v,k,w)
    def bin(p,a,o,b,pr,lo,hi,right=0): 
        return V('%s %s %s'%(a.at(pr),o,b.at(pr+1 if right else pr)),pr,lo,hi)
    def E0(p,e,k):
        t,w=e[0],e[1]; I32=(-2**31,2**31-1)
        if t=='k':
            u=e[2]; s=sg(e) if w>1 else u
            if k=='s' or k is None and (w==32 or abs(s)<=0x1000 and s<0 and w==16) : x=s
            else: x=u
            if k=='u' and w==32 and u>=2**31: return V('0x%Xu'%u,20,u,u,True)
            return V(num(x),20 if x>=0 else 15,x,x)
        if t=='v':
            if e in typ.PV[p.g]: return V('km_at(%s)'%p.nm[e],20,0,65535)
            r=RNG['s' if p.sg.get(e) else 'u',w]; return V(p.nm[e],20,*r,u=w==32 and not p.sg.get(e))
        if t=='fp':
            return V('km_at(%s)'%p.A(e),20,0,65535)
        if t=='m':
            a=e[3]
            if isk(a) and a[2] in FOR:
                fw,x,s_=FOR[a[2]]
                assert fw==w,(hex(a[2]),fw,w,hex(p.g)); return V(x,20,*RNG[s_,w])
            s=p.M(w,a)
            if w==32: return V(s,20,*RNG['s',32])
            if k=='s': return V('(int%d_t)%s'%(w,s),15,*RNG['s',w])
            return V(s,20,*RNG['u',w])
        if t in CMP or t in('and','or','not'): return V(p.C(e),1,0,1)
        if t=='call':
            x=p.callx(e[2],e[3:])
            if typ.PR.get(e[2]): x='km_at(%s)'%x
            return V(x,20,*(RNG['s',32] if w==32 else RNG['u',w]))
        if t=='zx': v=p.E(e[2],'u') if e[2][1]>1 else p.E0(e[2],None); return v
        if t=='sx':
            v=p.E(e[2],'s')
            return V('(int64_t)'+v.at(15),15,v.lo,v.hi) if w==64 else v
        if t=='tr':
            v=p.E0(e[2],None); return v
        if t=='hi':
            h=w
            x=p.E(e[2],k or ('s' if e[2][1]==32 else 'u')); return V('%s >> %d'%(x.at(12),h),11,x.lo>>h,x.hi>>h)
        if t=='cat':
            h=e[2]; l=p.E(e[3],'u')
            if w==32:
                x=p.E(h,'u'); return V('(int32_t)((uint32_t)%s << 16 | %s)'%(x.at(15),l.at(12)),15,*I32)
            x=p.E(h,k or 'u'); 
            if l.s=='0': return V('%s << %d'%(x.at(12),w//2),11,x.lo<<w//2,x.hi<<w//2)
            return V('%s << %d | %s'%(x.at(12),w//2,l.at(12)),6,x.lo<<w//2,(x.hi<<w//2)+l.hi)
        if t in('+','-'):
            if w==64: a,b=p.E(e[2],'s'),p.E(e[3],'s'); return p.bin(a,t,b,12,*RNG['s',64],t=='-')
            if w==32:
                a,b=p.E(e[2],'s'),e[3]
                if isk(b) and sg(b)<0 and t=='+': t='-'; b=p.E(K(32,-sg(b)),'s')
                else: b=p.E(b,'s')
                lo,hi=(a.lo+b.lo,a.hi+b.hi) if t=='+' else (a.lo-b.hi,a.hi-b.lo)
                if I32[0]<=lo and hi<=I32[1]: return p.bin(a,t,b,12,lo,hi,t=='-')
                return V('%s32(%s, %s)'%('add' if t=='+' else 'sub',a.s,b.s),20,*I32)
            a,b=e[2],e[3]
            if isk(b) and t=='+' and (sg(b)<0 and (abs(sg(b))<0x1000 or k=='s' or w==8)): t='-'; b=V(num(-sg(b)),20,-sg(b),-sg(b))
            else: b=p.E0(b,k if not isk(b) else None)
            a=p.E0(a,k if not isk(a) else ('s' if k!='u' else None)); 
            a=p.lim(a,k,w); b=p.lim(b,k,w)
            lo,hi=(a.lo+b.lo,a.hi+b.hi) if t=='+' else (a.lo-b.hi,a.hi-b.lo)
            return p.bin(a,t,b,12,lo,hi,t=='-')
        if t=='*':
            if w==32: a,b=p.E(e[2],'s'),p.E(e[3],'s')
            else:
                a,b=p.E(e[2],k),p.E(e[3],k)
                if max(abs(x*y) for x in(a.lo,a.hi) for y in(b.lo,b.hi))>I32[1]: a,b=p.E(e[2],'s'),p.E(e[3],'s')
            c=[x*y for x in(a.lo,a.hi) for y in(b.lo,b.hi)]
            if I32[0]<=min(c) and max(c)<=I32[1]: return p.bin(a,'*',b,13,min(c),max(c))
            return V('mul32(%s, %s)'%(a.s,b.s),20,*I32)
        if t in('&','|','^'):
            a,b=p.E(e[2],'u' if w<32 else 's'),p.E(e[3],'u' if w<32 else 's'); pr={'&':8,'|':6,'^':7}[t]
            if isk(e[3]) and w<32: b=V(('0x%X'%b.lo) if b.lo>9 else str(b.lo),20,b.lo,b.lo)
            o=lambda v:v.s if v.p in(pr,) or v.p>=15 else '('+v.s+')'
            return V('%s %s %s'%(o(a),t,o(b)),pr,*((0,min(a.hi,b.hi)) if t=='&' and w<32 else RNG['u',w] if w<32 else I32))
        if t=='~': a=p.E0(e[2],k and {'u':'s','s':'s'}[k]); a=p.lim(a,k,w); return V('~'+a.at(15),15,-a.hi-1,-a.lo-1)
        if t=='neg':
            a=p.E(e[2],'s')
            if w==32: return V('sub32(0, %s)'%a.s,20,*I32)
            return V('-'+a.at(16),15,-a.hi,-a.lo)
        if t=='<<':
            if not isk(e[3]): a=p.E(e[2],'s'); return V('shl32(%s, %s)'%(a.s,p.E(e[3],'u').s),20,*I32)
            n=e[3][2]
            a=p.E(e[2],'s') if w==32 else p.lim(p.E0(e[2],k),k,w)
            if I32[0]<=a.lo<<n and a.hi<<n<=I32[1]:
                if n<=3 or a.lo<0: return V('%s * %d'%(a.at(13),1<<n),13,a.lo<<n,a.hi<<n)
                return V('%s << %d'%(a.at(12),n),11,a.lo<<n,a.hi<<n)
            return V('shl32(%s, %d)'%(a.s,n),20,*I32)
        if t=='>>':
            a=p.E(e[2],'u')
            if not isk(e[3]): 
                b=p.E(e[3],'u')
                if w==32: return V('shr32(%s, %s)'%(a.s,b.s),20,*RNG['u',32],u=True)
                return V('(%s >> min8(%s, 31))'%(a.at(12),b.s),20,0,a.hi)
            return V('%s >> %d'%(a.at(12),e[3][2]),11,a.lo>>e[3][2],a.hi>>e[3][2],a.u)
        if t=='>>s':
            a=p.E(e[2],'s')
            if not isk(e[3]): return V('sar32(%s, %s)'%(a.s,p.E(e[3],'u').s),20,a.lo if a.lo<0 else 0,max(a.hi,0))
            return V('%s >> %d'%(a.at(12),e[3][2]),11,a.lo>>e[3][2],a.hi>>e[3][2])
        if t in('/u','%u','/s','%s','ldiv','ldivu','lmodu'):
            k2='u' if t in('/u','%u','ldivu','lmodu') else 's'
            a=p.E(e[2],k2); b=p.E(e[3],k2); o='/' if t in('/u','/s','ldiv','ldivu') else '%'
            if isk(e[3]) and e[3][2] and not(w==32 and sg(e[3])==-1):
                d=b.lo
                if o=='/': c=sorted((int(a.lo/d) if abs(a.lo)<2**52 else a.lo,int(a.hi/d))); lo,hi=min(c[0],0) if a.lo<=0<=a.hi else c[0],c[1]
                else: lo,hi=(0 if a.lo>=0 else -abs(d)+1),(abs(d)-1 if a.hi>0 else 0)
                return V('%s %s %s'%(a.at(13),o,b.at(14)),13,lo,hi,a.u)
            f={'/u':'udiv16','%u':'umod16','/s':'sdiv16','%s':'smod16','ldiv':'div32','ldivu':'udiv32','lmodu':'umod32'}[t]
            return V('%s(%s, %s)'%(f,a.s,b.s),20,*RNG[k2,w],u=k2=='u' and w==32)
        if t in('/e','%e'):
            a=p.E(e[2],'u'); b=p.E(e[3],'u'); return V('%s(%s, %s)'%('ediv' if t=='/e' else 'emod',a.s,b.s),20,0,65535)
        if t=='sqrt': return V('isqrt32(%s)'%p.E(e[2],'u').s,20,0,65535)
        raise Exception('식 '+t)
    def lim(p,v,k,w):
        return v if -2**29<=v.lo and v.hi<=2**29 else p.cast(v,k or 's',w)
    def split(p,a):
        """주소 식 → (종류, 바탕 글, 더하는 항들의 글, 상수). 종류: k RAM 상수, r 표 상수, n NV, m RAM 에 든 주소, p 포인터"""
        fs=typ.flat(a); i=typ.base(p.g,a)
        if i is None: return 'm',p.E(a,'u').s,'',0
        x=fs.pop(i); off=0; o=''
        if isk(x): t,s=('k' if x[2]<0x4000 or x[2]>=0x8000 else 'r'),x[2]
        elif x[0]=='fp': t,s='p','f'; off=x[2]-p.f.obj[0][0]
        elif x[0]=='v' and x in typ.PV[p.g]: t,s='p',p.nm[x]
        elif x[0]=='call' and typ.PR.get(x[2]): t,s='p',p.callx(x[2],x[3:])
        elif x[0]=='m' and x[3]==K(16,NV): t,s='n','n16(NV_BASEP)'
        else: t,s='m',p.E(x,'u').s
        for y in fs:
            if isk(y): off+=sg(y); continue
            v=p.E0(y,None)
            if not(-32768<=v.lo and v.hi<=65535): v=p.cast(v,p.nat(y),16)
            o+=(' + ' if o else '')+v.at(12)
        if t in'kr': s+=off; s='0x%04X'%s; off=0
        return t,s,o,off
    @staticmethod
    def join(*L):
        s=' + '.join(str(x) for x in L if x not in('',0)); return s.replace('+ -','- ') or '0'
    def A(p,a):
        """주소 식 → uint8_t * 식"""
        if isk(a) and a[2]==0: return '0'
        t,s,o,off=p.split(a)
        if t=='p': return p.join(s,o,off)
        return {'k':'km','r':'geo_rom','n':'nv_mem','m':'km'}[t]+'(%s)'%p.join(s,o,off)
    def M(p,w,a):
        t,s,o,off=p.split(a)
        if t=='p' and w==8: return '%s[%s]'%(s,p.join(o,off))
        if t in'km': return {8:'kb',16:'kw',32:'kl'}[w]+'(%s)'%p.join(s,o,off)
        if t=='n' and w<32: return {8:'n8',16:'n16'}[w]+'(%s)'%p.join(s,o,off)
        if t=='r' and w==8: return '*'+p.A(a)
        return {16:'b16',32:'b32'}[w]+'(%s)'%p.A(a)
    def W(p,w,a,v):
        t,s,o,off=p.split(a)
        if t=='p' and w==8: return '%s[%s] = %s;'%(s,p.join(o,off),v)
        if t in'km': return {8:'ksb',16:'ksw',32:'ksl'}[w]+'(%s, %s);'%(p.join(s,o,off),v)
        if t=='p': return {16:'b16s',32:'b32s'}[w]+'(%s, %s);'%(p.A(a),v)
        raise Exception('쓰기 '+t)
    # ---- 조건
    def C(p,e,pr=0):
        t=e[0]
        if t in('and','or'):
            q=5 if t=='and' else 4; s=(' && ' if t=='and' else ' || ').join(p.C(x,q if x[0]==t else 6) for x in e[2:]); return '('+s+')' if pr>q else s
        if t=='not':
            x=e[2]
            return '!'+p.C(x,15)
        if t=='k': return str(e[2])
        if t in CMP:
            a,b=e[2],e[3]; w=a[1]
            if t in('eq','ne'):
                if isk(b) and b[2]==0 and a[0]=='v' and a in typ.PV[p.g]: s=('!' if t=='eq' else '')+p.nm[a]; return s
                if isk(b) and b[2]==0 and w<32:
                    x=p.E(a,p.nat(a)); 
                    if a[0]in('&','call') : s='!'+x.at(15) if t=='eq' else x.s; q=15 if t=='eq' else x.p
                    else: s='%s %s 0'%(x.at(10),'==' if t=='eq' else '!='); q=9
                    return '('+s+')' if pr>q else s
                k='s' if w==32 else p.nat(a) if isk(b) else 's' if p.nat(a)=='s' or p.nat(b)=='s' else 'u'
                x,y=p.E(a,k),p.E(b,k); o='==' if t=='eq' else '!='; q=9
            else:
                k='u' if t in('ltu','leu') else 's'; o='<' if t in('ltu','lts') else '<='; q=10
                if isk(a) and not isk(b): a,b=b,a; o={'<':'>','<=':'>='}[o]
                if isk(b) and o=='<=' and False: pass
                x,y=p.E(a,k),p.E(b,k)
                if x.u!=y.u:
                    if not x.u and x.lo<0: x=p.cast(x,'u',32)
                    if not y.u and y.lo<0: y=p.cast(y,'u',32)
            s='%s %s %s'%(x.at(q+1),o,y.at(q+1)); return '('+s+')' if pr>q else s
        v=p.E0(e,None); return v.at(pr)
    def nat(p,e):
        if e[0]=='v': return 's' if p.sg.get(e) else 'u'
        if e[0] in('sx','/s','%s','neg','ldiv','>>s') : return 's'
        if e[0] in('+','-') and e[1]>8: 
            if 's' in(p.nat(e[2]),p.nat(e[3])): return 's'
        return 'u'
    # ---- 문장
    def callx(p,g,a):
        if g in be.EXT:
            if be.EXT[g][2].startswith('nv_write'): return 'nv_write(%s, %s, %s)'%(p.A(a[0]),p.E(a[1],None).s,p.E(a[2],None).s)
            return be.EXT[g][2].format(*[p.E(x,None if x[1]<32 else 's').s for x in a])
        p.used.add(g); return '%s(%s)'%(nm(g),', '.join(p.A(x) if typ.PA[g][i] else p.E(x,None if x[1]<32 else 's').s for i,x in enumerate(a)))
    def S(p,q):
        if q[0]=='=':
            v,e=q[1],q[2]; n=p.nm[v]
            if v in typ.PV[p.g]:
                if e[0]=='+' and e[2]==v and isk(e[3]): return '%s %s= %d;'%(n,'+' if sg(e[3])>0 else '-',abs(sg(e[3])))
                return '%s = %s;'%(n,p.A(e))
            for o in('+','-','&','|','^','>>'):
                if e[0]==o and e[2]==v and (not isk(e[3]) or 1) and not(o in'+-' and v[1]==32) :
                    if o in'+-':
                        c=e[3]
                        if isk(c):
                            s=sg(c); s=-s if o=='-' else s
                            if s in(1,-1): return n+('++;' if s==1 else '--;')
                            return '%s %s= %d;'%(n,'+' if s>0 else '-',abs(s))
                        return '%s %s= %s;'%(n,o,p.E(c,None).s)
                    if o=='>>' and p.sg[v] or o!='>>' and p.sg[v]: break
                    return '%s %s= %s;'%(n,o,p.E(e[3],'u').s)
            return '%s = %s;'%(n,p.asg(e,v[1],p.sg[v]))
        if q[0]=='st':
            w,ad,e=q[1:]; kk=typ.isp0(p,ad)
            if isk(ad) and ad[2] in FOR: raise Exception('남의 RAM 쓰기 %04X'%ad[2])
            m=('m',w,0,ad); m1=('m',w,1,ad)
            if e[0] in('|','&') and w==8 and e[2] in(m,m1) and isk(e[3]):
                x=e[3][2] if e[0]=='|' else e[3][2]^255
                if kk: return ('%s |= 0x%02X;' if e[0]=='|' else '%s &= (uint8_t)~0x%02Xu;')%(p.M(8,ad),x)
                return ('kset(%s, 0x%02X);' if e[0]=='|' else 'kclr(%s, 0x%02X);')%(p.join(*p.split(ad)[1:]),x)
            if e[0]=='+' and e[2] in(m,m1) and isk(e[3]) and sg(e[3]) in(1,-1) and w==8 and kk: return p.M(8,ad)+('++;' if sg(e[3])>0 else '--;')
            return p.W(w,ad,p.E(e,None if w<32 else 's').s)
        if q[0]=='call':
            c=p.callx(q[2],q[3])
            if q[1] and typ.PR.get(q[2]) and q[1] not in typ.PV[p.g]: c='km_at(%s)'%c
            if q[1] and not typ.PR.get(q[2]) and q[1] in typ.PV[p.g]: c='km(%s)'%c
            return ('%s = %s;'%(p.nm[q[1]],c) if q[1] else c+';')
        if q[0]=='bg': return 'spas_bgnd(0x%06Xu);'%q[1]
        if q[0]=='sei': return '/* 원본은 여기부터 인터럽트를 막는다. C 는 CAN 을 같은 작업에서 받으므로 막을 것이 없다 */'
        if q[0]=='cli': return '/* 여기까지 */'
        raise Exception(q[0])
    def asg(p,e,w,s):
        x=p.E(e,None if w<32 else 's' if s else 'u'); 
        return x.s
