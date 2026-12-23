# 변수로 바꾸고 정리한다: G → IR (블록마다 문장, 끝, 다음)
import be,hc,cg,collections
from be import *
from ex import *
FULL=lambda w:(1<<w//8)-1
def part(v,W,sh,w):
    e=v
    if sh==0: return tr(w,e)
    if sh*1==W//2 and w==W//2: return hi(e)
    if W==32 and w==8 and sh in(16,24): h=hi(e); return tr(8,h) if sh==16 else hi(h)
    if W==32 and w==8 and sh==8: return hi(tr(16,e))
    return tr(w,mk('>>',W,e,K(8,sh)))
class F:
    def __init__(s,c):
        s.c=c; s.g=c.g; s.obj=c.objs; s.build()
    def build(s):
        c=s.c; D=c.D; pair={}; s.warn=list(c.f.warn)
        lo16=lambda n:n[0] in'DrXYa'
        def scan(e):
            for x in walk(e):
                if x[0]=='cat' and x[2][0]=='v' and x[3][0]=='v':
                    h,l=x[2][2],x[3][2]
                    if '@' in h and '@' in l and h[2:]==l[2:]: pair[h]=(x[2][2]+l,1); pair[l]=(x[2][2]+l,0)
        for b in c.blocks:
            for i,q in enumerate(c.code[b]):
                if q[0]=='set' and not D.get(q[1][2]) or q[0]=='sl' and not D.get(('w',c.webd[b,i])): continue
                for e in c.exprs(b,q): scan(e)
            for x in c.term[b]:
                if isinstance(x,tuple): scan(x)
            if c.term[b][0]=='ret' and c.pret&12: scan(cat(c.fin[b]['X'],c.fin[b]['D']))
            for y in c.succ[b]:
                if y in c.multi:
                    for r in 'DXY':
                        if D.get('%s@%04X'%(r,hc.lab(y))): scan(c.fin[b][r])
        # 웹의 폭: 읽는 곳만 본다
        hull={}
        for (wh,x),w in c.webu.items():
            if not D.get(('w',w)): continue
            a,b=x[2],x[2]+x[1]//8; h=hull.get(w)
            hull[w]=(min(a,h[0]),max(b,h[1])) if h else (a,b)
        for w in list(hull):
            if hull[w][1]-hull[w][0]==3: hull[w]=(hull[w][0]-1,hull[w][1]) if (hull[w][1]) in {o+n//8 for o,n in c.wacc[w]} else (hull[w][0],hull[w][1]+1)
            for lo,wd in c.sar:
                if any(lo<=k<lo+wd//8 for k in c.went.get(w,())): hull[w]=(lo,lo+wd//8)
        s.hull=hull
        def wv(w): h=hull[w]; return ('v',(h[1]-h[0])*8,'w%d'%w)
        def nv(n):
            """레지스터 이름 → 식"""
            if n in pair:
                p,h=pair[n]; v=('v',32,p); return hi(v) if h else tr(16,v)
            if n[0]=='r':
                g=s.rf[n[:-1]]; m=be.ALL[g].pret if g not in be.EXT else (1 if be.EXT[g][1]==8 else 3)
                if m&12: v=('v',32,n[:-1]); return tr(16,v) if n[-1]=='D' else hi(v)
                if n[-1]!='D': return ('v',16,n)
                if m==1: return zx(16,('v',8,n[:-1]))
                return ('v',16,n[:-1])
            if n in('aD','aX'):
                if c.par.get('aX') and c.par.get('aD'): v=('v',32,'aXD'); return tr(16,v) if n=='aD' else hi(v)
                if c.par.get(n)==1: return zx(16,('v',8,n))
                if c.par.get(n)==2: return cat(('v',8,n),K(8,0))
                return ('v',16,n)
            m=D.get(n,0)
            if m==1: return zx(16,('v',8,n))
            if m==2: return cat(('v',8,n),K(8,0))
            return ('v',16,n)
        s.rf={}
        for b in c.blocks:
            for q in c.code[b]:
                if q[0]=='call': s.rf[q[1]]=q[2]
        def rew(e,wh):
            def f(x):
                if x[0]=='s':
                    w=c.webu[wh,x]; a,b=hull[w]; W=(b-a)*8; sh=(b-(x[2]+x[1]//8))*8; v=wv(w)
                    if x[1]>W: s.warn.append('좁은 웹'); return zx(x[1],v)
                    return part(v,W,sh,x[1])
                if x[0]=='v' and x[1]==16 and (x[2][0] in'ra' or '@' in x[2]): return nv(x[2])
                return x
            return mp(e,f)
        s.B={};s.T={};s.S={}
        for b in c.blocks:
            o=[]
            for i,q in enumerate(c.code[b]):
                wh=(b,i)
                if q[0]=='set':
                    if D.get(q[1][2]): o.append(['=',q[1],rew(q[2],wh)])
                elif q[0]=='sl':
                    w=c.webd[b,i]
                    if not D.get(('w',w)): continue
                    a,z=hull[w]; W=(z-a)*8; v=wv(w); e=rew(q[3],wh); p,r=q[1],q[1]+q[2]//8
                    if p<=a and z<=r: o.append(['=',v,part(e,q[2],(r-z)*8,W)]); continue
                    if r<=a or p>=z: continue
                    x,y=max(a,p),min(z,r); e=part(e,q[2],(r-y)*8,(y-x)*8); n=(y-x)*8; sh=(z-y)*8
                    if n*2==W: o.append(['=',v,cat(e,tr(n,v)) if sh else cat(hi(v),e)])
                    else: o.append(['=',v,mk('|',W,mk('&',W,v,K(W,~(((1<<n)-1)<<sh))),mk('<<',W,zx(W,e),K(8,sh)))])
                elif q[0]=='st': o.append(['st',q[1],rew(q[3],wh),rew(q[4],wh)])
                elif q[0]=='call':
                    g=q[2]; a=[]
                    if g in be.EXT:
                        a=[rew(e,wh) for e,_ in c.cargs(q)]; m=1 if be.EXT[g][1]==8 else 3
                    else:
                        t=be.ALL[g]; m=t.pret
                        if t.par.get('aX') and t.par.get('aD'): a.append(cat(rew(q[4],wh),rew(q[3],wh)))
                        else:
                            for r,k in(('aD',3),('aX',4)):
                                if t.par.get(r)==1: a.append(tr(8,rew(q[k],wh)))
                                elif t.par.get(r)==2: a.append(hi(rew(q[k],wh)))
                                elif t.par.get(r): a.append(rew(q[k],wh))
                        for (k,w) in sorted(t.sar): a.append(rew(('s',w,q[6]-t.f.ret+k),wh))
                    W=32 if m&12 else 8 if m==1 else 16 if m else 0
                    u=any(D.get(q[1]+r) for r in 'DXY')
                    o.append(['call',('v',W,q[1]) if u and W else None,g,a])
                else: o.append(list(q))
            t=c.term[b]; wh=(b,'t')
            s.S[b]=list(c.succ[b])
            if t[0] in('if','sw'): s.T[b]=(t[0],rew(t[1],wh))
            elif t[0]=='ret':
                p=c.pret; w=(b,'r')
                if p&12: e=rew(cat(c.fin[b]['X'],c.fin[b]['D']),w)
                elif p==1: e=tr(8,rew(c.fin[b]['D'],w))
                elif p: e=rew(c.fin[b]['D'],w)
                else: e=None
                s.T[b]=('ret',e)
            else: s.T[b]=('go',)
            s.B[b]=o
        s.rw=32 if c.pret&12 else 8 if c.pret==1 else 16 if c.pret else 0
        # 합류 값
        for b in c.blocks:
            for k,y in enumerate(c.succ[b]):
                if y not in c.multi: continue
                mv=[]; seen=set()
                for r in 'XYD':
                    n='%s@%04X'%(r,hc.lab(y))
                    if not D.get(n): continue
                    e=rew(c.fin[b][r],(b,('e',y)))
                    if n in pair:
                        p=pair[n][0]
                        if p in seen: continue
                        seen.add(p); e=rew(cat(c.fin[b][p[0]],c.fin[b]['D']),(b,('e',y))); mv.append((('v',32,p),e))
                    elif D[n]==1: mv.append((('v',8,n),tr(8,e)))
                    elif D[n]==2: mv.append((('v',8,n),hi(e)))
                    else: mv.append((('v',16,n),e))
                mv=[(v,e) for v,e in mv if v!=e]
                if not mv: continue
                o=[]
                while mv:
                    for i,(v,e) in enumerate(mv):
                        if not any(v in walk(e2) for j,(_,e2) in enumerate(mv) if j!=i): o.append(['=',v,e]); mv.pop(i); break
                    else:
                        v,e=mv[0]; t=('v',v[1],'x%d'%len(o)+v[2]); o.append(['=',t,v]); mv=[(a,mp(b2,lambda x:t if x==v else x)) for a,b2 in mv]
                if len(c.succ[b])==1: s.B[b]+=o
                else:
                    n=('e',b,k); s.B[n]=o; s.T[n]=('go',); s.S[n]=[y]; s.S[b][k]=n
        # 인자
        s.args=[]
        if c.par.get('aX') and c.par.get('aD'): s.args.append(('v',32,'aXD'))
        else:
            for r in('aD','aX'):
                if c.par.get(r): s.args.append(('v',8 if c.par[r] in(1,2) else 16,r))
        for k,w in sorted(c.sar):
            ws=[x for x,ks in c.went.items() if D.get(('w',x)) and any(k<=j<k+w//8 for j in ks)]
            if len(ws)==1: s.args.append(wv(ws[0]))
            else: s.warn.append('인자 웹 %s'%ws); s.args.append(('v',w,'arg%d'%k))
        s.entry=s.g; s.opt()
    # ---- 정리
    def stm(s):
        for b in s.B:
            for q in s.B[b]: yield b,q
    @staticmethod
    def rds(q):
        if q[0]=='=': return [q[2]]
        if q[0]=='st': return [q[2],q[3]]
        if q[0]=='call': return q[3]
        return []
    def sub(s,q,f):
        if q[0]=='=': q[2]=mp(q[2],f)
        elif q[0]=='st': q[2]=mp(q[2],f); q[3]=mp(q[3],f)
        elif q[0]=='call': q[3]=[mp(e,f) for e in q[3]]
    def count(s):
        U=collections.Counter(); N=collections.Counter()
        for b,q in s.stm():
            for e in s.rds(q):
                for x in walk(e):
                    if x[0]=='v': U[x]+=1
            if q[0]in('=','call') and q[1]: N[q[1]]+=1
        for t in s.T.values():
            if len(t)>1 and t[1]:
                for x in walk(t[1]):
                    if x[0]=='v': U[x]+=1
        for a in s.args: N[a]+=1
        return U,N
    def clash(s,q,e):
        """문장 q 가 식 e 의 값을 바꿀 수 있나"""
        ms=[x for x in walk(e) if x[0]=='m']; vs={x for x in walk(e) if x[0]=='v'}
        if q[0] in('=','call') and q[1] in vs: return True
        if q[0]=='=' and q[2][0]=='call': return bool(ms)
        if q[0]=='call': return bool(ms)
        if q[0]=='st' and ms:
            if isk(q[2]): return any(not isk(x[3]) or x[3][2]<q[2][2]+q[1]//8 and q[2][2]<x[3][2]+x[1]//8 for x in ms)
            return True
        return False
    def cfg(s):
        ch=True
        while ch:
            ch=False
            P=collections.defaultdict(list)
            for b,v in s.S.items():
                for y in v: P[y].append(b)
            for b in list(s.B):
                if b not in s.B: continue
                if b!=s.entry and not P[b]:
                    for y in s.S[b]: P[y].remove(b)
                    del s.B[b],s.T[b],s.S[b]; ch=True; continue
                if s.T[b][0]=='if' and s.S[b][0]==s.S[b][1]: s.T[b]=('go',); s.S[b]=s.S[b][:1]; ch=True; break
                if s.T[b][0]=='if' and isk(s.T[b][1]): s.S[b]=[s.S[b][s.T[b][1][2]]]; s.T[b]=('go',); ch=True; break
                if s.T[b][0]=='go':
                    y=s.S[b][0]
                    if not s.B[b] and y!=b and b!=s.entry:
                        for p in set(P[b]): s.S[p]=[y if z==b else z for z in s.S[p]]
                        del s.B[b],s.T[b],s.S[b]; ch=True; break
                    if y!=b and y!=s.entry and len(P[y])==1:
                        s.B[b]+=s.B[y]; s.T[b]=s.T[y]; s.S[b]=s.S[y]; del s.B[y],s.T[y],s.S[y]; ch=True; break
            # 조건 묶기
            if ch: continue
            for b in list(s.B):
                if s.T[b][0]!='if': continue
                f_,t_=s.S[b]; c1=s.T[b][1]
                for b2,neg in((f_,0),(t_,1)):
                    if b2==b or b2==s.entry or s.B[b2] or s.T[b2][0]!='if' or P[b2]!=[b]: continue
                    o=t_ if not neg else f_          # c1(neg 이면 !c1) 이면 가는 곳
                    k=mk('not',1,c1) if neg else c1
                    f2,t2=s.S[b2]; c2=s.T[b2][1]
                    if t2==o: s.T[b]=('if',mk('or',1,k,c2)); s.S[b]=[f2,o]
                    elif f2==o: s.T[b]=('if',mk('or',1,k,mk('not',1,c2))); s.S[b]=[t2,o]
                    else: continue
                    del s.B[b2],s.T[b2],s.S[b2]; ch=True; break
                if ch: break
    def opt(s):
        for rnd in range(60):
            s.cfg(); ch=False
            U,N=s.count()
            for b in s.B:
                o=[]
                for q in s.B[b]:
                    if q[0]=='=' and (not U[q[1]] or q[1]==q[2]) : ch=True; continue
                    if q[0]=='call' and q[1] and not U[q[1]]: q[1]=None; ch=True
                    o.append(q)
                s.B[b]=o
            if ch: continue
            # 위쪽 바이트가 늘 0 인 변수는 좁힌다
            Z=collections.defaultdict(list)
            for b,q in s.stm():
                if q[0]in('=','call') and q[1]: Z[q[1]].append(q)
            nz={v for v,ds in Z.items() if v not in s.args and v[1] in(16,32) and all(q[0]=='=' and (q[2][0]=='zx' and q[2][2][1]==v[1]//2 or isk(q[2]) and q[2][2]<1<<v[1]//2) for q in ds)}
            if nz:
                for v in nz:
                    n=('v',v[1]//2,v[2]+'z')
                    for q in Z[v]: q[1]=n; q[2]=tr(v[1]//2,q[2])
                M={v:zx(v[1],('v',v[1]//2,v[2]+'z')) for v in nz}; r=lambda x:M.get(x,x)
                for b,q in s.stm(): s.sub(q,r)
                for b in s.T:
                    if len(s.T[b])>1 and s.T[b][1]: s.T[b]=(s.T[b][0],mp(s.T[b][1],r))
                continue
            # 반쪽씩만 쓰는 32비트 변수는 둘로 나눈다
            bad=set(); half=collections.defaultdict(set)
            def see(e,ctx=None):
                if e[0]=='v' and e[1]==32: (half[e].add(ctx) if ctx else bad.add(e)); return
                if e[0]=='hi': see(e[2],'h'); return
                if e[0]=='tr' and e[1]<=16: see(e[2],'l'); return
                for x in kids(e): see(x)
            for b,q in s.stm():
                for e in s.rds(q): see(e)
            for t in s.T.values():
                if len(t)>1 and t[1]: see(t[1])
            sp={v for v in half if v not in bad and v not in s.args and v in Z and all(q[0]=='=' and (half[v]=={'l'} or q[2][0] in('cat','zx','k','v')) for q in Z[v])}
            sp={v for v in sp if all(q[2][0]!='v' or q[2] in sp for q in Z[v])}
            if sp:
                M={v:cat(('v',16,v[2]+'h'),('v',16,v[2]+'l')) for v in sp}; r=lambda x:M.get(x,x)
                for b,q in s.stm(): s.sub(q,r)
                for b in s.T:
                    if len(s.T[b])>1 and s.T[b][1]: s.T[b]=(s.T[b][0],mp(s.T[b][1],r))
                for b in s.B:
                    o=[]
                    for q in s.B[b]:
                        if q[0]=='=' and q[1] in sp:
                            v=q[1]; H,L=('v',16,v[2]+'h'),('v',16,v[2]+'l'); eh,el=hi(q[2]),tr(16,q[2])
                            a=[['=',H,eh],['=',L,el]] if 'h' in half[v] else [['=',L,el]]
                            if len(a)==2 and H in walk(el):
                                if L in walk(eh): t=('v',16,v[2]+'x'); a=[['=',t,el],['=',H,eh],['=',L,t]]
                                else: a.reverse()
                            o+=a
                        else: o.append(q)
                    s.B[b]=o
                continue
            M={}
            for b,q in s.stm():
                if q[0]=='=' and N[q[1]]==1:
                    e=q[2]
                    if isk(e) or e[0]=='fp' or e[0]=='v' and N[e]==1 and (e in s.args or e[2][0] in'rtw' and s.same(b,q,e)): M[q[1]]=e
            if M:
                r=lambda x:M.get(x,x)
                for k in M:
                    n=0
                    while M[k] in M and n<50: M[k]=M[M[k]]; n+=1
                for b,q in s.stm(): s.sub(q,r)
                for b in s.B:
                    s.B[b]=[q for q in s.B[b] if not(q[0]=='=' and q[1] in M)]
                    if len(s.T[b])>1 and s.T[b][1]: s.T[b]=(s.T[b][0],mp(s.T[b][1],r))
                continue
            # 한 번 쓰는 값을 쓰는 자리로
            for b in s.B:
                L=s.B[b]; i=0
                while i<len(L):
                    q=L[i]
                    if q[0]=='=' and U[q[1]] and q[2][0]!='call':
                        v,e=q[1],q[2]; j=i+1; n=0
                        # 이 정의가 닿는 읽기가 모두 이 블록 안에 있고 하나인가
                        while j<=len(L):
                            xs=s.rds(L[j]) if j<len(L) else ([s.T[b][1]] if len(s.T[b])>1 and s.T[b][1] else [])
                            k=sum(1 for x in xs for y in walk(x) if y==v)
                            if k: break
                            if j<len(L) and s.clash(L[j],e): j=None; break
                            if j<len(L) and L[j][0]in('=','call') and L[j][1]==v: j=None; break
                            j+=1
                        if j is not None and j<=len(L) and (k==1 or size(e)<=2) and (k==U[v] and N[v]==1 or s.dead(b,j,v)):
                            f=lambda x:e if x==v else x
                            if j<len(L): s.sub(L[j],f)
                            else: s.T[b]=(s.T[b][0],mp(s.T[b][1],f))
                            U[v]-=k; N[v]-=1; L.pop(i); ch=True; 
                            for x in walk(e):
                                if x[0]=='v': U[x]+=k-1
                            continue
                    i+=1
            if not ch: ch=s.cse()
            if not ch: break
        else: s.warn.append('정리 안 멈춤')
    def cse(s):
        """뒤에서 정한 임시 변수의 식이 바로 앞 문장에도 있으면 정의를 앞으로 옮긴다. 자주 쓰는 주소 식은 변수로 둔다"""
        for b in s.B:
            L=s.B[b]
            for i,q in enumerate(L):
                if q[0]!='=' or size(q[2])<5 or any(x[0]=='call' for x in walk(q[2])): continue
                v,e=q[1],q[2]; j=i; hit=None
                while j>0:
                    r=L[j-1]
                    if s.clash(r,e) or r[0] in('=','call') and r[1]==v or any(x==v for y in s.rds(r) for x in walk(y)): break
                    j-=1
                    if any(x==e for y in s.rds(r) for x in walk(y)): hit=j
                if hit is not None:
                    for r in L[hit:i]: s.sub(r,lambda x:v if x==e else x)
                    L.pop(i); L.insert(hit,q); return True
        U,N=s.count(); C=collections.Counter()
        def cand(e):
            if e[1]!=16 or size(e)<5 or not any(x[0]=='*' for x in walk(e)): return False
            vs={x for x in walk(e) if x[0]=='v'}
            return len(vs) in(1,2) and all(N[v]==1 for v in vs) and not any(x[0]in('m','call','fp') for x in walk(e))
        def tally(e):
            if cand(e): C[e]+=1; 
            for x in kids(e): tally(x)
        for b,q in s.stm():
            for e in s.rds(q): tally(e)
        for t in s.T.values():
            if len(t)>1 and t[1]: tally(t[1])
        C={e:n for e,n in C.items() if n>=3 and not any(e!=x and e in walk(x) and m>=n for x,m in C.items())}
        for e in sorted(C,key=lambda e:-size(e)):
            vs={x for x in walk(e) if x[0]=='v'}; at=None; ok=True
            for v in vs:
                if v in s.args: continue
                d=[(b,i) for b in s.B for i,q in enumerate(s.B[b]) if q[0]in('=','call') and q[1]==v]
                if len(d)!=1 or at is not None or s.loopy(d[0][0]) and False: ok=False; break
                at=d[0]
            if not ok: continue
            s.nc=getattr(s,'nc',0)+1; t=('v',16,'q%d'%s.nc); r=lambda x:t if x==e else x
            for b,q in s.stm(): s.sub(q,r)
            for b in s.T:
                if len(s.T[b])>1 and s.T[b][1]: s.T[b]=(s.T[b][0],mp(s.T[b][1],r))
            if at is None:
                if any(s.entry in v for v in s.S.values()): n=('in',0); s.B[n]=[]; s.T[n]=('go',); s.S[n]=[s.entry]; s.entry=n
                s.B[s.entry].insert(0,['=',t,e])
            else: s.B[at[0]].insert(at[1]+1,['=',t,e])
            return True
        return False
    def same(s,b,q,e):
        """e 의 정의가 한 번뿐이고 되풀이 안에서 다시 정해지지 않나: e 를 정하는 문장이 v 를 정하는 문장보다 앞, 같은 블록"""
        L=s.B[b]; i=L.index(q)
        return any(x[0]in('=','call') and x[1]==e for x in L[:i]) and not s.loopy(b)
    def unset(s,vs):
        """정해지지 않은 채 읽힐 수 있는 변수"""
        o=set(); IN={s.entry:set(vs)}; wl=[s.entry]
        while wl:
            b=wl.pop(); u=set(IN[b])
            for q in s.B[b]:
                for e in s.rds(q):
                    for x in walk(e):
                        if x in u: o.add(x)
                if q[0]in('=','call') and q[1]: u.discard(q[1])
            if len(s.T[b])>1 and s.T[b][1] and isinstance(s.T[b][1],tuple):
                for x in walk(s.T[b][1]):
                    if x in u: o.add(x)
            for y in s.S[b]:
                n=IN.get(y)
                if n is None: IN[y]=set(u); wl.append(y)
                elif not u<=n: n|=u; wl.append(y)
        return o
    def loopy(s,b):
        seen=set(); st=list(s.S[b])
        while st:
            x=st.pop()
            if x==b: return True
            if x in seen: continue
            seen.add(x); st+=s.S[x]
        return False
    def dead(s,b,j,v):
        """블록 b 의 문장 j 다음에는 v 를 읽지 않고 다시 정하기만 하나"""
        L=s.B[b]
        for q in (L[j:j+1] if j<len(L) else []):
            if q[0]in('=','call') and q[1]==v: return True
        for q in L[j+1:]:
            if any(x==v for e in s.rds(q) for x in walk(e)): return False
            if q[0]in('=','call') and q[1]==v: return True
        if j<len(L) and len(s.T[b])>1 and s.T[b][1] and v in walk(s.T[b][1]): return False
        seen=set(); st=list(s.S[b])
        while st:
            x=st.pop()
            if x in seen: continue
            seen.add(x); hit=False
            for q in s.B[x]:
                if any(y==v for e in s.rds(q) for y in walk(e)): return False
                if q[0]in('=','call') and q[1]==v: hit=True; break
            if hit: continue
            if len(s.T[x])>1 and s.T[x][1] and v in walk(s.T[x][1]): return False
            st+=s.S[x]
        return True
if __name__=='__main__':
    import pickle,sys,time
    new,ext=pickle.load(open('scope.pkl','rb')); new=list(new)
    new+=[g for g in ext if g not in be.EXT]
    be.load(new); be.fix(ENTRY)
    t=time.time(); R={}
    W=collections.defaultdict(list)
    for g in new:
        try: R[g]=F(be.ALL[g])
        except Exception as e: W['예외 '+repr(e)[:70]].append(cg.pa(g)); continue
        for w in R[g].warn: W[w].append(cg.pa(g))
    for k,v in W.items(): print(k,len(v),v[:6])
    print(time.time()-t)
    for a in sys.argv[1:]:
        f=R[GA(a)]; print('==',a,f.args,f.rw)
        for b in f.B: print(b,f.T[b],f.S[b]); [print('    ',q) for q in f.B[b]]
