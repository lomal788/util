# 뒷부분: 호출 인자·반환값 요구 분석, 스택 자리 → 변수, 정리
import pickle,sys,collections,re
import hc,cg,gap
from ex import *
def GA(s): p,a=s.split(':'); return 0x400000|int(p,16)<<14|int(a,16)&0x3FFF
# 이미 C 에 있는 함수: 받는 인자 [(자리, 비트)], 반환 비트, C 식
EXTC={ 'E0:92D4':([],8,'cfg_92d4()'),'E0:98D4':([],8,'cfg_98d4()'),'E0:99EA':([],8,'cfg_99ea()'),'E0:9A00':([],8,'cfg_9a00()'),
 'E4:8F13':([],16,'us_min_rear()'),'F4:99F0':([],16,'f4_99f0()'),'F4:9A26':([],8,'f4_9a26()'),'F6:A8E0':([],8,'f6_a8e0()'),
 'F7:A1ED':None,'F7:A231':([('D',16)],16,'us_sqrt16({0})'),
 'F7:AC8A':([('D',8),(3,8)],16,'f7_ac8a({0}, {1})'),'F7:AF3F':([('D',8)],8,'f7_af3f({0})'),'F7:B974':([],8,'f7_b974()'),'F7:BC73':([],8,'f7_bc73()'),'F7:BC9A':([],16,'f7_bc9a()'),
 'F8:B76D':None,'F8:B78C':None,'F8:B7AB':None,'F8:B7D7':None,'F9:B371':([],8,'f9_b371()'),'F9:B38F':([],8,'f9_b38f()'),'FD:41A6':([],16,'spas_tcnt()'),
 'F6:BE47':([('D',16),(3,16),(5,8)],8,'nv_write(ra({0}), {1}, {2})')}
EXT={GA(k):v for k,v in EXTC.items() if v}
REGW={'D':16,'X':16,'Y':16}
def romconst(e):
    if e[0]=='m' and isk(e[3]):
        a=e[3][2]; n=e[1]//8
        if 0x4000<=a<0x8000: g=0x7F4000|a&0x3fff
        elif not e[2] and a>=0xC000: g=0x7FC000|a&0x3fff
        else: return e
        o=gap.off(g); return K(e[1],int.from_bytes(gap.F[o:o+n],'big'))
    return e
def dem(e,m,D):
    """e 의 바이트 m(비트 0 = 가장 낮은 바이트)이 필요하다 → D[이름] 에 더한다"""
    if not m: return
    t=e[0]
    if t=='k': return
    if t=='fp': D['fp',e[2]]=3; return
    if t in('v','s'):
        k=(t,e[2],e[1]) if t=='s' else e[2]
        D[k]=D.get(k,0)|m; return
    if t=='tr': return dem(e[2],m&((1<<e[1]//8)-1),D)
    if t=='hi': return dem(e[2],m<<(e[1]//8),D)
    if t=='cat': n=e[3][1]//8; dem(e[3],m&((1<<n)-1),D); dem(e[2],m>>n,D); return
    if t=='zx': return dem(e[2],m&((1<<e[2][1]//8)-1) if e[2][1]>1 else 1,D)
    if t=='sx': n=e[2][1]//8; dem(e[2],m&((1<<n)-1)|(1<<n-1 if m>>n else 0),D); return
    h=(1<<m.bit_length())-1
    if t in('&','|','^'):
        if t=='&' and isk(e[3]): 
            q=0
            for i in range(e[1]//8):
                if e[3][2]>>8*i&255 and m>>i&1: q|=1<<i
            m=q
        dem(e[2],m,D); dem(e[3],m,D); return
    if t=='~': return dem(e[2],m,D)
    if t in('+','-','*','neg'): 
        for x in e[2:]: dem(x,h,D)
        return
    if t=='<<' and isk(e[3]): 
        dem(e[2],(h if e[3][2]%8 else m)>>(e[3][2]//8) if e[3][2]%8==0 else h>>(e[3][2]//8),D); return
    if t=='>>' and isk(e[3]):
        n=e[1]//8; f_=(1<<n)-1; s=e[3][2]; a=m<<(s//8)
        if s%8: a|=m<<(s//8+1)
        dem(e[2],a&f_,D); return
    for x in kids(e): dem(x,(1<<max(1,x[1]//8))-1,D)
def subst(e,M):
    return mp(e,lambda x:M.get(x,x)) 
class G:
    """한 함수의 분석 결과"""
    def __init__(s,g):
        s.g=g; s.objs=[]; s.f=None; s.par={}; s.sar={}; s.pret=0; s.sum=None
        s.build()
    def build(s):
        f=s.f=hc.Fn(s.g,s.objs)
        a=s.g; s.home=0; op=hc.I[a][0]                # 처음에 넣는 인자의 자리는 지역 배열이 아니다
        if op=='PSHB': s.home=1
        if op=='PSHD': s.home=4 if hc.I[a+1][0]=='PSHX' else 2
        fix=lambda e:mp(e,romconst)
        s.code={};s.term={}
        for b,c in f.code.items():
            o=[]
            for q in c:
                if q[0]=='st' and q[3]==K(16,0x10): assert q[4]==K(8,15); continue
                o.append([fix(x) if isinstance(x,tuple) else x for x in q])
            # 32비트 짝 저장
            i=0
            while i<len(o):
                q=o[i]
                if q[0] in('sl','st') and q[2 if q[0]=='sl' else 1]==16:
                    j=i+1
                    while j<len(o) and o[j][0]=='set' and j<i+3 and not(q[0]=='st' or any(x[0]=='s' and x[2]<q[1]+2 and q[1]<x[2]+x[1]//8 for x in walk(o[j][2]))): j+=1
                    if j<len(o) and o[j][0]==q[0]:
                        r=o[j]
                        if q[0]=='sl' and r[2]==16 and abs(r[1]-q[1])==2:
                            hq,lq=(q,r) if q[1]<r[1] else (r,q)
                            if hq is q and any(x[0]=='s' and x[2]<q[1]+2 and q[1]<x[2]+x[1]//8 for x in walk(r[3])): pass
                            else:
                                v=cat(hq[3],lq[3])
                                if v[0] not in('cat','s','m','zx','sx') or s.wide(hq[1]): o[i:j+1]=o[i+1:j]+[['sl',hq[1],32,v]]; i+=1; continue
                        if q[0]=='st' and j==i+1 and r[1]==16 and r[2]==q[2]:
                            hq,lq=(q,r) if mk('+',16,q[3],K(16,2))==r[3] else (r,q) if mk('+',16,r[3],K(16,2))==q[3] else (None,None)
                            if hq:
                                v=cat(hq[4],lq[4])
                                if v[0]!='cat' or isk(hq[4]) or hq[4][0]=='tr' or 1: 
                                    if v[0] not in('cat','s','m') or v[0]=='cat' and isk(v[2]): o[i:j+1]=[['st',32,q[2],hq[3],v]]; i+=1; continue
                i+=1
            s.code[b]=o; s.term[b]=tuple(fix(x) if isinstance(x,tuple) else x for x in f.term[b])
        s.fin={b:{r:fix(cat(st.A,st.B) if r=='D' else getattr(st,r)) for r in 'DXY'} for b,st in f.fin.items()}
        s.succ=f.succ; s.pred=f.pred; s.blocks=[b for b in sorted(f.bl) if b in f.code]
        s.multi={b for b in f.multi if b in f.code}
    def wide(s,o):
        """32비트로 읽는 곳이 있는가"""
        if not hasattr(s,'_w') or s._wf is not s.f:
            s._wf=s.f; s._w=set()
            for b in s.f.code:
                xs=[x for q in s.f.code[b] for x in q if isinstance(x,tuple)]+[x for x in s.f.term[b] if isinstance(x,tuple)]+[cat(s.f.fin[b].X,s.f.fin[b].D),cat(s.f.fin[b].Y,s.f.fin[b].D)]
                for x in xs:
                    for y in walk(x):
                        if y[0]=='s' and y[1]==32: s._w.add(y[2])
        return o in s._w
    # ---- 스택 자리: 바이트마다 도달 정의
    def exprs(s,b,q):
        """문장이 읽는 식. call 은 부르는 함수가 받는 것만"""
        if q[0]=='set': return [q[2]]
        if q[0]=='sl': return [q[3]]
        if q[0]=='st': return [q[3],q[4]]
        if q[0]=='call': return [x for x,_ in s.cargs(q)]
        return []
    def cargs(s,q):
        """부르는 함수가 받는 인자 (식, 필요한 바이트)"""
        g=q[2]; o=[]
        if g in EXT:
            for k,w in EXT[g][0]: o.append((tr(w,q[3]) if k=='D' else ('s',w,q[6]-3+k),(1<<w//8)-1))
            return o
        c=ALL[g]
        for r,i in (('D',3),('X',4),('Y',5)):
            m=c.par.get('a'+r,0)
            if m: o.append((q[i],m))
        n=c.f.ret
        for (k,w) in sorted(c.sar): o.append((('s',w,q[6]-n+k),(1<<w//8)-1))
        return o
    def webs(s):
        defs=[]; gen={}; D={}
        ent=len(defs); defs.append(None)          # 0 = 들어올 때
        for b in s.blocks:
            for i,q in enumerate(s.code[b]):
                if q[0]=='sl': D[b,i]=len(defs); defs.append((b,i))
        # 블록 단위 흐름
        IN={s.g:{}}; wl=[s.g]; OUT={}
        def tf(b,st):
            st=dict(st)
            for i,q in enumerate(s.code[b]):
                if q[0]=='sl':
                    d=frozenset([D[b,i]])
                    for k in range(q[1],q[1]+q[2]//8): st[k]=d
            return st
        E0=frozenset([0])
        seen=set()
        while wl:
            b=wl.pop(); seen.add(b); o=tf(b,IN[b])
            if OUT.get(b)==o: continue
            OUT[b]=o
            for y in s.succ[b]:
                if y not in IN: IN[y]=dict(o); wl.append(y); continue
                n=IN[y]; ch=False
                for k in set(o)|set(n):
                    u=o.get(k,E0)|n.get(k,E0)
                    if n.get(k,E0)!=u: n[k]=u; ch=True
                    elif k not in n: n[k]=u
                if ch or y not in OUT: wl.append(y)
        par=list(range(len(defs)))
        def fd(x):
            while par[x]!=x: par[x]=par[par[x]]; x=par[x]
            return x
        acc=collections.defaultdict(set); use=[]   # 웹 → {(자리, 폭)}
        entk={}                                   # 들어올 때 값의 바이트 → 가짜 정의
        def ent0(k):
            if k not in entk: entk[k]=len(par); par.append(entk[k]); defs.append(('ent',k))
            return entk[k]
        for b in s.blocks:
            st=dict(IN[b])
            def rd(e,where):
                for x in walk(e):
                    if x[0]=='s':
                        ds=set()
                        for k in range(x[2],x[2]+x[1]//8):
                            for d in st.get(k,E0): ds.add(ent0(k) if d==0 else d)
                        ds=sorted(ds); 
                        for d in ds[1:]: par[fd(d)]=fd(ds[0])
                        use.append((where,x,ds[0]))
            for i,q in enumerate(s.code[b]):
                for e in s.exprs(b,q): rd(e,(b,i))
                if q[0]=='sl':
                    d=frozenset([D[b,i]])
                    for k in range(q[1],q[1]+q[2]//8): st[k]=d
            for x in s.term[b]:
                if isinstance(x,tuple): rd(x,(b,'t'))
            if s.term[b][0]=='ret':
                if s.pret&3: rd(s.fin[b]['D'],(b,'r'))
                if s.pret&12: rd(s.fin[b]['X'],(b,'r')); rd(cat(s.fin[b]['X'],s.fin[b]['D']),(b,'r'))
            for y in s.succ[b]:
                if y in s.multi:
                    for r in 'DXY':
                        if s.need.get('%s@%04X'%(r,hc.lab(y))): rd(s.fin[b][r],(b,('e',y)))
                    for r in 'XY':
                        if s.need.get('%s@%04X'%(r,hc.lab(y))) and s.need.get('D@%04X'%hc.lab(y)): rd(cat(s.fin[b][r],s.fin[b]['D']),(b,('e',y)))
        W={}
        for w,x,d in use: acc[fd(d)].add((x[2],x[1]))
        for (b,i),d in D.items(): q=s.code[b][i]; acc[fd(d)].add((q[1],q[2]))
        s.webd={k:fd(d) for k,d in D.items()}      # sl 문장 → 웹
        s.webu={(w,x):fd(d) for w,x,d in use}
        s.wacc=acc; s.went=collections.defaultdict(list)
        for k,d in entk.items(): s.went[fd(d)].append(k)
    def analyze(s):
        """요구 분석 한 번. 바뀌면 True"""
        s.webs(); s.esc=set()
        wl=[]
        old=(dict(s.par),dict(s.sar))
        cr=collections.defaultdict(int)
        D={}
        def add(e,m,where):
            d={}; dem(e,m,d)
            for k,v in d.items():
                if k[0]=='fp': s.esc.add((k[1],None,None)); continue
                if isinstance(k,tuple): k=('w',s.webu[where,('s',k[2],k[1])])
                if D.get(k,0)|v!=D.get(k,0): D[k]=D.get(k,0)|v; wl.append(k)
        full=lambda e:(1<<max(1,e[1]//8))-1
        sets=collections.defaultdict(list)
        for b in s.blocks:
            for i,q in enumerate(s.code[b]):
                if q[0]=='st': add(q[3],3,(b,i)); add(q[4],full(q[4]),(b,i))
                elif q[0]=='call':
                    for n_,(e,m) in enumerate(s.cargs(q)):
                        if e[0]=='fp': s.esc.add((e[2],q[2],n_)); continue
                        add(e,m,(b,i))
                elif q[0]=='set': sets[q[1][2]].append((q[2],(b,i)))
                elif q[0]=='sl': sets['w',s.webd[b,i]].append((q[3],(b,i)))
            t=s.term[b]
            if t[0] in('if','sw'): add(t[1],full(t[1]),(b,'t'))
            if t[0]=='ret':
                add(s.fin[b]['D'],s.pret&3,(b,'r'))
                add(s.fin[b]['X'],s.pret>>2&3,(b,'r')); add(s.fin[b]['Y'],s.pret>>4&3,(b,'r'))
        edges=collections.defaultdict(list)
        for b in s.blocks:
            for y in s.succ[b]:
                if y in s.multi:
                    for r in 'DXY': edges['%s@%04X'%(r,hc.lab(y))].append((s.fin[b][r],(b,('e',y))))
        redo=False; nn={}
        while wl:
            k=wl.pop(); m=D[k]
            for e,w in sets.get(k,()): add(e,full(e) if isinstance(k,tuple) else m,w)
            for e,w in edges.get(k,()):
                if not s.need.get(k): redo=True; nn[k]=m; continue
                add(e,m,w)
        for k in edges:
            if D.get(k): s.need[k]=s.need.get(k,0)|D[k]
        if redo:
            for k in nn: s.need[k]=nn[k]
            return s.analyze()
        s.D=D
        # 결과
        for r in('aD','aX','aY'):
            if D.get(r): s.par[r]=s.par.get(r,0)|D[r]
        s.unin=[]; s.big=[]
        for w,a in s.wacc.items():
            lo=min(o for o,_ in a); hi_=max(o+n//8 for o,n in a)
            if hi_-lo not in(1,2,4) and lo<s.f.ret: s.big.append((lo,hi_))
        s.sar={}
        for w,ks in s.went.items():
            if D.get(('w',w)):
                lo=min(o for o,_ in s.wacc[w]); hi_=max(o+n//8 for o,n in s.wacc[w])
                if max(ks)<s.f.ret: s.unin.append((lo,hi_)); continue
                if lo<s.f.ret or hi_-lo not in(1,2,4): s.unin.append(('arg',lo,hi_)); continue
                s.sar[lo,(hi_-lo)*8]=1
        if s.g==GA('E5:BC9F'): s.sar={(k,16):1 for k in range(3,15,2)}      # 구조체 셋(4바이트)을 값으로 받아 그 자리의 주소를 넘긴다
        ch=old!=(s.par,s.sar)
        for b in s.blocks:
            for q in s.code[b]:
                if q[0]=='call' and q[2] not in EXT:
                    c=ALL[q[2]]; m=(D.get(q[1]+'D',0))|(D.get(q[1]+'X',0)<<2)|(D.get(q[1]+'Y',0)<<4)
                    if c.pret|m!=c.pret: c.pret|=m; ch=True
        return ch

def params(c):
    """받는 인자를 cargs 와 같은 순서로: 식"""
    o=[('v',16,r) for r in('aD','aX','aY') if c.par.get(r)]
    return o+[('s',w,k) for k,w in sorted(c.sar)]
def extent(g,n,memo,dep=0):
    """g 의 n 번째 인자가 포인터일 때 건드리는 바이트 (lo,hi). 모르면 None"""
    if (g,n) in memo: return memo[g,n]
    memo[g,n]=None
    if g in EXT: return None
    c=ALL[g]; p=params(c)[n]
    if p[1]!=16: return None
    AL={}                                        # 같은 포인터 + 상수인 변수 (웹 번호나 이름 → 더한 값)
    nd=collections.Counter(c.webd.values())
    if p[0]=='s':
        wb=[w for w,a in c.wacc.items() if (p[2],16) in a and any(k==p[2] for k in c.went.get(w,()))]
        if not wb or nd[wb[0]]: return None      # 다시 쓰는 인자
        AL['w',wb[0]]=0
    else: AL[p[2]]=0
    sd=collections.Counter(q[1][2] for b in c.blocks for q in c.code[b] if q[0]=='set')
    def key(e,wh):
        return ('w',c.webu.get((wh,e))) if e[0]=='s' and e[1]==16 else e[2] if e[0]=='v' and e[1]==16 else None
    def isp(e,wh): return key(e,wh) in AL
    def off(e,wh):
        k=key(e,wh)
        if k is not None: return AL.get(k)
        if e[0]=='+' and isk(e[3]): o=off(e[2],wh); return None if o is None else o+sg(e[3])
        return None
    for _ in range(3):
        for b in c.blocks:
            for i,q in enumerate(c.code[b]):
                if q[0]=='sl' and q[2]==16 and nd[c.webd[b,i]]==1 and not c.went.get(c.webd[b,i]) and c.wacc[c.webd[b,i]]=={(q[1],16)}:
                    o=off(q[3],(b,i))
                    if o is not None: AL['w',c.webd[b,i]]=o
                if q[0]=='set' and sd[q[1][2]]==1:
                    o=off(q[2],(b,i))
                    if o is not None: AL[q[1][2]]=o
    lo,hi_=0,0; bad=[0]; r=[0,0]
    def look(e,wh):
        if isp(e,wh): bad[0]=1; return
        if e[0]=='m':
            o=off(e[3],wh)
            if o is not None: r[0]=min(r[0],o); r[1]=max(r[1],o+e[1]//8); return
        if e[0]=='s' and ('w',c.webu.get((wh,e))) in AL: bad[0]=1; return
        for x in kids(e): look(x,wh)
    for b in c.blocks:
        for i,q in enumerate(c.code[b]):
            if q[0]=='st':
                o=off(q[3],(b,i))
                if o is not None: r[0]=min(r[0],o); r[1]=max(r[1],o+q[1]//8)
                else: look(q[3],(b,i))
                look(q[4],(b,i))
            elif q[0]=='sl':
                if c.D.get(('w',c.webd[b,i])) and not('w',c.webd[b,i]) in AL: look(q[3],(b,i))
            elif q[0]=='set':
                if c.D.get(q[1][2]) and q[1][2] not in AL: look(q[2],(b,i))
            elif q[0]=='call':
                for k,(e,m) in enumerate(c.cargs(q)):
                    o=off(e,(b,i))
                    if o is None: look(e,(b,i)); continue
                    x=extent(q[2],k,memo,dep+1)
                    if x is None: bad[0]=1
                    else: r[0]=min(r[0],o+x[0]); r[1]=max(r[1],o+x[1])
        t=c.term[b]
        if t[0] in('if','sw'): look(t[1],(b,'t'))
        if t[0]=='ret' and c.pret:
            for R_,sh in(('D',0),('X',2),('Y',4)):
                if c.pret>>sh&3: look(c.fin[b][R_],(b,'r'))
        for y in c.succ[b]:
            if y in c.multi:
                for R_ in 'DXY':
                    if c.D.get('%s@%04X'%(R_,hc.lab(y))): look(c.fin[b][R_],(b,('e',y)))
        if bad[0]: return None
    memo[g,n]=(r[0],r[1]); return memo[g,n]
ALL={}
CUT={}         # 함수 → 지역 배열이 아닌 것이 확실한 자리(주소를 담아 두는 변수)
def load(new):
    for g in new: ALL[g]=G(g); ALL[g].need={}
def merge(iv):
    o=[]
    for a,b in sorted(iv):
        if o and a<=o[-1][1]: o[-1][1]=max(b,o[-1][1])
        else: o.append([a,b])
    return [tuple(x) for x in o]
def fix(entry):
    for ph in range(5):
        for c in ALL.values(): c.par={}; c.sar={}; c.pret=0; c.need={}
        for g,m in entry.items(): ALL[g].pret|=m
        for it in range(60):
            n=sum(ALL[g].analyze() for g in ALL)
            if not n: break
        memo={}; k=0; new=[]
        for g,c in ALL.items():
            iv=list(set(c.objs))+c.big
            if g==GA('E5:BC9F'): iv=[(3,15)]; c.esc=set()
            for o,cal,n in c.esc:
                x=extent(cal,n,memo) if cal else None
                if x is None and any(l<=o<h for l,h in c.objs): continue
                hm=-c.home if o<-c.home else 0
                hm=min([hm]+[k for k in CUT.get(g,()) if k>o])
                iv.append((o,hm) if x is None else (o+x[0],max(o+x[1],o+1)))
            iv=merge(iv)
            if iv!=c.objs:
                if ph>2: print(cg.pa(g),c.objs,iv,c.esc)
                c.objs=iv; new.append(c); k+=1
        for c in new: c.build()
        print('단계',ph,'돌기',it,'새 객체',k,file=sys.stderr)
        if not k: break
ENTRY={GA('F5:9F0B'):1}
NOCUT={GA('E6:9FA1'),GA('E6:A1D5')}      # 부르는 함수에 통째로 넘기는 구조체 안에 주소가 들어 있다
