# 구조화(if/while/switch) 와 함수 출력
import collections,sys
import be,opt,pr,cg,hc,typ
from be import *
from ex import *
from pr import nm
def first(e):
    """늘 먼저 계산되는 조각들"""
    while e[0] in('and','or','not'): e=e[2]
    return e
def inline_calls(f):
    ch=True
    while ch:
        ch=False; U,N=f.count()
        for b in f.B:
            L=f.B[b]
            for i,q in enumerate(L):
                if q[0]!='call' or not q[1] or U[q[1]]!=1 or N[q[1]]!=1: continue
                v=q[1]; c=('call',v[1],q[2])+tuple(q[3]); r=lambda x:c if x==v else x
                bad=lambda es:any(x[0] in('m','call') for e in es for x in walk(e))
                if i+1<len(L):
                    n=L[i+1]; es=f.rds(n)
                    if not any(x==v for e in es for x in walk(e)) or bad(es): continue
                    if n[0]=='=' and n[2]==v: n[0]='call'; n[2:]=[q[2],q[3]]; L.pop(i); ch=True; break
                    f.sub(n,r); L.pop(i); ch=True; break
                t=f.T[b]
                if len(t)<2 or not t[1]: continue
                a=first(t[1])
                if v not in walk(a) or bad([a]): continue
                f.T[b]=(t[0],mp(t[1],r)); L.pop(i); ch=True; break
class St:
    def __init__(s,f,p):
        s.f=f; s.p=p; s.lab={}; s.nl=0; s.irr=False
        s.sw(); s.dom(); 
        body=s.seq(f.entry,None,None,None)
        s.ast=s.clean(body)
    def sw(s):
        """x == k 가 이어지면 switch 로"""
        f=s.f; ch=True
        s.SW={}
        while ch:
            ch=False; P=collections.Counter(y for v in f.S.values() for y in v)
            for b in list(f.B):
                if b not in f.B: continue
                cs=[]; x=b; e0=None; path=[]
                while f.T[x][0]=='if' and (x==b or not f.B[x] and P[x]==1):
                    c=f.T[x][1]; fl,tg=f.S[x]
                    if c[0]=='ne': c=('eq',)+c[1:]; fl,tg=tg,fl
                    if c[0]!='eq' or not isk(c[3]) or e0 is not None and c[2]!=e0 or any(y[0]=='call' for y in walk(c)) and x!=b: break
                    if c[2][0]=='&': break
                    if any(k==c[3][2] for k,_ in cs): break
                    e0=c[2]; cs.append((c[3][2],tg)); path.append(x); x=fl
                    if x==b: break
                if len(cs)>=3 and x not in path:
                    for y in path[1:]: del f.B[y],f.T[y],f.S[y]
                    f.T[b]=('sw2',e0,[k for k,_ in cs]); f.S[b]=[t for _,t in cs]+[x]; ch=True; break
    def dom(s):
        f=s.f; po=[]; seen=set()
        def dfs(b):
            st=[(b,iter(f.S[b]))]; seen.add(b)
            while st:
                x,it=st[-1]
                for y in it:
                    if y not in seen: seen.add(y); st.append((y,iter(f.S[y]))); break
                else: po.append(x); st.pop()
        dfs(f.entry); rpo=po[::-1]; s.n={b:i for i,b in enumerate(rpo)}; P=collections.defaultdict(list)
        for b in rpo:
            for y in f.S[b]:
                if b not in P[y]: P[y].append(b)
        id_={f.entry:f.entry}; ch=True
        while ch:
            ch=False
            for b in rpo[1:]:
                n=None
                for p in P[b]:
                    if p in id_:
                        if n is None: n=p
                        else:
                            a=p
                            while a!=n:
                                while s.n[a]>s.n[n]: a=id_[a]
                                while s.n[n]>s.n[a]: n=id_[n]
                if id_.get(b)!=n: id_[b]=n; ch=True
        s.id=id_; s.P=P; s.rpo=rpo
        def dm(a,b):
            while True:
                if a==b: return True
                if b==f.entry: return False
                b=id_[b]
        s.dm=dm; s.loop={}
        for b in rpo:
            for y in f.S[b]:
                if s.n[y]<=s.n[b]:
                    if not dm(y,b): s.irr=True; continue
                    L=s.loop.setdefault(y,{y}); st=[b]
                    while st:
                        x=st.pop()
                        if x in L: continue
                        L.add(x); st+=P[x]
        s.merge=set()
        for b in rpo[1:]:
            fw=[p for p in P[b] if s.n[p]<s.n[b]]
            if len(fw)>1: s.merge.add(b)
        s.kids=collections.defaultdict(list)
        for b in rpo[1:]: s.kids[id_[b]].append(b)
        # 되풀이를 벗어나 가는 곳
        s.fol={}
        for h,L in s.loop.items():
            ex=collections.Counter()
            for x in L:
                for y in f.S[x]:
                    if y not in L: ex[y]+=1
            if not ex: s.fol[h]=None; continue
            small=lambda y:f.T[y][0]=='ret' and len(f.B[y])==0
            hd=[y for y in f.S[h] if y not in L]
            c=sorted(ex,key=lambda y:(small(y) and y not in hd,-ex[y],-s.n[y]))
            s.fol[h]=hd[0] if len(hd)==1 and len(ex)==1 else c[0]
        s.owned={}   # 되풀이 뒤로 옮긴 블록: 원래 부모에서 빼고 머리에서 낸다
        for h,y in s.fol.items():
            if y is not None and y not in s.merge and dm(h,y) and id_[y] in s.loop[h]: s.owned[y]=h
    def small(s,b): return s.f.T[b][0]=='ret' and len(s.f.B[b])<=1 and b not in s.loop
    def jump(s,t,nxt,brk,cont):
        if t==nxt: return []
        if s.small(t): return s.code(t)
        if cont is not None and t==cont: return [('continue',)]
        if brk is not None and t==brk: return [('break',)]
        if t not in s.lab: s.nl+=1; s.lab[t]='L%d'%s.nl
        return [('goto',t)]
    def code(s,b):
        o=[('s',s.p.S(q)) for q in s.f.B[b]]
        if s.f.T[b][0]=='ret': o.append(('ret',s.f.T[b][1]))
        return o
    def seq(s,b,nxt,brk,cont):
        """b 와 b 가 지배하는 것들. 끝나면 nxt 로 이어진다"""
        f=s.f; h=b in s.loop
        if h and not getattr(s,'_in',None)==b:
            L=s.loop[b]; F=s.fol[b]
            out=sorted([k for x in L for k in s.kids[x] if k not in L and k in s.merge and k!=F],key=s.n.get)
            own=F is not None and (s.owned.get(F)==b or F in s.merge and s.id[F] in L)
            tail=([F] if own else [])+[k for k in out]
            tail.sort(key=s.n.get)
            o=[]; seqn=tail+[nxt]
            s._in=b
            body=s.seq(b,b,F,b)
            o.append(('loop',body,b))
            if F is not None and (not tail or tail[0]!=F): o+=s.jump(F,tail[0] if tail else nxt,brk if brk!=F else brk,cont)
            for i,k in enumerate(tail):
                o.append(('lab',k)); o+=s.seq(k,seqn[i+1],brk,cont)
            return o
        s._in=None
        L=s.loop[b] if h else None
        ks=[k for k in s.kids[b] if k in s.merge and k not in s.owned and not(h and k not in L)]
        # b 가 되풀이 안이면 되풀이 밖의 합류는 되풀이가 낸다
        ks=[k for k in ks if not s.outside(b,k)]
        ks.sort(key=s.n.get); chain=ks+[nxt]; n0=chain[0]
        o=[('s',s.p.S(q)) for q in f.B[b]]; t=f.T[b]
        def side(y,nx,br=brk,co=cont):
            if s.id[y]==b and y not in s.merge and y not in s.owned and s.n[y]>s.n[b] and not s.outside(b,y,True): return s.seq(y,nx,br,co)
            return s.jump(y,nx,br,co)
        if t[0]=='ret': o.append(('ret',t[1]))
        elif t[0]=='go': o+=side(f.S[b][0],n0)
        elif t[0]=='if':
            fl,tg=f.S[b]; o.append(('if',t[1],side(tg,n0),side(fl,n0)))
        else:
            g=collections.OrderedDict(); ks2=t[2] if t[0]=='sw2' else range(len(f.S[b]))
            for k,y in zip(ks2,f.S[b]): g.setdefault(y,[]).append(k)
            df=f.S[b][-1] if t[0]=='sw2' else None
            cs=[]
            for y,k in g.items():
                if y==df: continue
                cs.append((k,side(y,n0,n0,cont)))
            d=side(df,n0,n0,cont) if df is not None else None
            if df is not None and df in g: cs.append((g[df]+['default'],d)); d=None
            o.append(('sw',t[1],cs,d))
        for i,k in enumerate(ks):
            o.append(('lab',k)); o+=s.seq(k,chain[i+1],brk,cont)
        return o
    def outside(s,b,k,single=False):
        """b 를 감싸는 가장 안쪽 되풀이에 b 는 있고 k 는 없으며, k 를 되풀이가 따로 내는가"""
        for h,L in s.loop.items():
            if b in L and k not in L and (k in s.merge or k==s.fol[h] and s.owned.get(k)==h): return True
        return False
    # ---- 다듬기
    def clean(s,L,tail=()):
        used=set()
        def scan(L):
            for q in L:
                if q[0]=='goto': used.add(q[1])
                for x in q[1:]:
                    if isinstance(x,list): 
                        if q[0]=='sw' and x is q[2]:
                            for _,y in x: scan(y)
                        else: scan(x)
        END=('ret','goto','break','continue')
        def neverends(q):
            if q[0] in END: return True
            if q[0]=='if': return bool(q[2]) and bool(q[3]) and ends(q[2]) and ends(q[3])
            if q[0]=='loop': return not hasbrk(q[1])
            return False
        def ends(L): return bool(L) and neverends(L[-1])
        def hasbrk(L):
            for q in L:
                if q[0]=='break': return True
                if q[0]=='if' and (hasbrk(q[2]) or hasbrk(q[3])): return True
            return False
        def go(L):
            o=[]; dead=False
            for q in L:
                if q[0]=='lab':
                    if q[1] in used: o.append(q); dead=False
                    continue
                if dead: continue
                if q[0]=='if':
                    c,a,b=q[1],go(q[2]),go(q[3])
                    if not a and not b:
                        if any(x[0]=='call' for x in walk(c)): o.append(('s','(void)(%s);'%s.p.C(c)))
                        continue
                    if not a: c,a,b=mk('not',1,c),b,[]
                    elif b and ends(b) and not ends(a) or b and ends(a) and ends(b) and len(b)<len(a) and s.sz(b)<=2: c,a,b=mk('not',1,c),b,a
                    if b and ends(a): o.append(('if',c,a,[])); o+=b; dead=ends(b); continue
                    q=('if',c,a,b)
                elif q[0]=='loop': 
                    b=go(q[1])
                    while b and b[-1]==('continue',): b=b[:-1]
                    q=('loop',b,q[2])
                elif q[0]=='sw': q=('sw',q[1],[(k,go(x)) for k,x in q[2]],go(q[3]) if q[3] is not None else None)
                o.append(q)
                if neverends(q): dead=True
            return o
        for _ in range(4):
            used.clear(); scan(L); L=go(L)
            # 라벨이 바로 뒤면 goto 를 뺀다
            def adj(L):
                for i,q in enumerate(L[:-1]):
                    if q[0]=='goto' and L[i+1]==('lab',q[1]): L[i]=('nop',)
                L[:]=[q for q in L if q!=('nop',)]
                for q in L:
                    if q[0]=='if': adj(q[2]); adj(q[3])
                    if q[0]=='loop': adj(q[1])
                    if q[0]=='sw': [adj(x) for _,x in q[2]]; q[3] is not None and adj(q[3])
            adj(L)
        s.used=used
        return L
    def sz(s,L): return sum(1+sum(s.sz(x) for x in q[1:] if isinstance(x,list) and q[0]!='sw') if q[0]!='sw' else 9 for q in L)
    def out(s):
        o=[]; p=s.p
        def blk(L,d): 
            for q in L: one(q,d)
        def body(L,d):
            """한 문장이면 중괄호 없이"""
            if len(L)==1 and L[0][0] in('s','ret','goto','break','continue'): return None
            return True
        def one(q,d,pre=''):
            T='\t'*d
            if q[0]=='s': o.append(T+q[1])
            elif q[0]=='ret': o.append(T+('return %s;'%(p.A(q[1]) if typ.PR[s.f.g] else p.asg(q[1],s.f.rw,False)) if q[1] else 'return;'))
            elif q[0]=='goto': o.append(T+'goto %s;'%s.lab[q[1]])
            elif q[0] in('break','continue'): o.append(T+q[0]+';')
            elif q[0]=='lab': o.append(s.lab[q[1]]+':;')
            elif q[0]=='if':
                c,a,b=q[1:]; h=(pre or T)+'if (%s)'%p.C(c)
                if not body(a,d) and (not b or not body(b,d)) : 
                    n=len(o); one(a[0],0); x=o.pop(); o.append(h+' '+x)
                    if b: one(b[0],0); x=o.pop(); o.append(T+'else '+x)
                    return
                o.append(h+' {'); blk(a,d+1)
                if b:
                    if len(b)==1 and b[0][0]=='if': one(b[0],d,T+'} else '); return
                    o.append(T+'} else {'); blk(b,d+1)
                o.append(T+'}')
            elif q[0]=='loop':
                b=q[1]
                if b and b[0][0]=='if' and b[0][2]==[('break',)] and not b[0][3]:
                    o.append(T+'while (%s) {'%p.C(mk('not',1,b[0][1]))); blk(b[1:],d+1); o.append(T+'}'); return
                if b and b[-1]==('break',) and len(b)>1 and b[-2][0]=='if' and b[-2][2]==[('continue',)] and not b[-2][3] and not s.hasc(b[:-2]):
                    o.append(T+'do {'); blk(b[:-2],d+1); o.append(T+'} while (%s);'%p.C(b[-2][1])); return
                if b and b[-1][0]=='if' and b[-1][2]==[('break',)] and not b[-1][3] and not s.hasc(b[:-1]):
                    o.append(T+'do {'); blk(b[:-1],d+1); o.append(T+'} while (%s);'%p.C(mk('not',1,b[-1][1]))); return
                o.append(T+'for (;;) {'); blk(b,d+1); o.append(T+'}')
            elif q[0]=='sw':
                o.append(T+'switch (%s) {'%p.E(q[1],'u').s)
                for k,L in q[2]+([(['default'],q[3])] if q[3] else []):
                    o.append(T+' '.join('case %d:'%x if x!='default' else 'default:' for x in k)); blk(L,d+1)
                    if not L or L[-1][0] not in('ret','goto','break','continue'): o.append(T+'\tbreak;')
                o.append(T+'}')
            else: raise Exception(q[0])
        L=s.ast
        if L and L[-1]==('ret',None): L=L[:-1]
        blk(L,1)
        if L and L[-1][0]=='lab': pass
        return o
    def hasc(s,L):
        for q in L:
            if q[0]=='continue': return True
            for x in q[1:]:
                if isinstance(x,list):
                    if q[0]=='sw' and x is q[2]:
                        if any(s.hasc(y) for _,y in x): return True
                    elif q[0]!='loop' and s.hasc(x): return True
        return False
RETT={0:'void',8:'uint8_t',16:'uint16_t',32:'int32_t'}
def func(f,fr):
    p=pr.Pr(f); s=St(f,p); b=s.out()
    a=', '.join((p.ty(v)+' '+p.nm[v]).replace('* ','*') for v in f.args) or 'void'
    h='%s%s(%s)'%('uint8_t *' if typ.PR[f.g] else RETT[f.rw]+' ',nm(f.g),a); o=[h,'{']
    if f.obj: n=f.obj[-1][1]-f.obj[0][0]; o.append('\tuint8_t *const f = fr_at(0x%03X);'%fr if f.g in typ.LEAK else '\tuint8_t f[%d];'%n)
    U=collections.defaultdict(list); txt='\n'.join(b)
    import re
    ids=set(re.findall(r'\b[a-z]+\d*\b',txt)); un=[v for v in p.vs if v not in f.args and p.nm[v] in ids]
    ini=f.unset(un)
    for v in un: U[p.ty(v)].append(p.nm[v]+(' = 0' if v in ini else ''))
    for t,v in sorted(U.items()): o.append('\t%s %s;'%(t,', '.join(v)) if '*' not in t else '\tuint8_t '+', '.join('*'+x for x in v)+';')
    return h,o+b+['}'],p.used,s,p
