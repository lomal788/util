# 식: ('k',w,v) ('v',w,name) ('s',w,off) ('fp',16,off) ('m',w,G,addr) 그 밖 (op,w,...)
def K(w,v): return ('k',w,v&((1<<w)-1))
def isk(e): return e[0]=='k'
def sg(e): v=e[2]; return v-(1<<e[1]) if v>>(e[1]-1) else v
CMP=('eq','ne','ltu','leu','lts','les')
def kids(e):
    t=e[0]
    if t in('k','v','s','fp'): return ()
    if t=='m': return (e[3],)
    return tuple(x for x in e[2:] if isinstance(x,tuple))
def walk(e):
    yield e
    for x in kids(e): yield from walk(x)
def mp(e,f):
    """아래부터 고쳐 짓는다"""
    t=e[0]
    if t in('k','v','s','fp'): return f(e)
    if t=='m':
        a=mp(e[3],f); return f(mem(e[1],e[2],a) if a!=e[3] else e)
    n=tuple(mp(x,f) if isinstance(x,tuple) else x for x in e[2:])
    return f(mk(t,e[1],*n) if n!=e[2:] else e)
def size(e): return 1+sum(size(x) for x in kids(e))
def mem(w,G,a): return ('m',w,G,a)
def zx(w,e):
    if e[1]==w: return e
    if isk(e): return K(w,e[2])
    if e[0]=='zx': return zx(w,e[2])
    return ('zx',w,e)
def sx(w,e):
    if e[1]==w: return e
    if isk(e): return K(w,sg(e))
    if e[0]=='sx': return sx(w,e[2])
    if e[0]=='zx': return zx(w,e[2])
    return ('sx',w,e)
def tr(w,e):
    if e[1]==w: return e
    t=e[0]
    if t=='k': return K(w,e[2])
    if t in('zx','sx'):
        i=e[2]
        if i[1]==w: return i
        return tr(w,i) if w<i[1] else (zx if t=='zx' else sx)(w,i)
    if t=='cat': return tr(w,e[3])
    if t=='m': return mem(w,e[2],mk('+',16,e[3],K(16,(e[1]-w)//8)))
    if t=='s': return ('s',w,e[2]+(e[1]-w)//8)
    if t=='tr': return tr(w,e[2])
    if t in('+','-','&','|','^') : return mk(t,w,tr(w,e[2]),tr(w,e[3]))
    if t=='*' : return mk(t,w,tr(w,e[2]),tr(w,e[3]))
    if t in('neg','~'): return mk(t,w,tr(w,e[2]))
    if t=='<<' and isk(e[3]): return K(w,0) if e[3][2]>=w else mk('<<',w,tr(w,e[2]),e[3])
    return ('tr',w,e)
def hi(e):
    w=e[1]//2;t=e[0]
    if t=='k': return K(w,e[2]>>w)
    if t=='cat': return e[2]
    if t=='m': return mem(w,e[2],e[3])
    if t=='s': return ('s',w,e[2])
    if t=='zx' and e[2][1]<=w: return K(w,0)
    if t=='<<' and isk(e[3]) and e[3][2]>=w: return tr(w,mk('<<',e[1],e[2],K(8,e[3][2]-w))) if e[3][2]>w else tr(w,e[2])
    if t=='>>' and isk(e[3]) and e[3][2]>=w: return K(w,0)
    return ('hi',w,e)
def cat(h,l):
    w=l[1]
    if isk(h) and isk(l): return K(2*w,h[2]<<w|l[2])
    if isk(h) and h[2]==0: return zx(2*w,l)
    if h[0]=='hi' and tr(w,h[2])==l: return h[2]
    if h[0]=='m' and l[0]=='m' and h[2]==l[2] and mk('+',16,h[3],K(16,w//8))==l[3]: return mem(2*w,h[2],h[3])
    if h[0]=='s' and l[0]=='s' and h[2]+w//8==l[2]: return ('s',2*w,h[2])
    if h[0]=='hi' and h[2][0]=='sx' and h[2][2]==l: return h[2]
    if h[0]=='zx' and l[0]=='tr' : pass
    return ('cat',2*w,h,l)
COM=('+','*','&','|','^')
def mk(t,w,*a):
    if t=='zx': return zx(w,a[0])
    if t=='sx': return sx(w,a[0])
    if t=='tr': return tr(w,a[0])
    if t=='hi': return hi(a[0])
    if t=='cat': return cat(*a)
    M=(1<<w)-1
    if t in CMP:
        x,y=a
        if isk(x) and isk(y):
            u,v=x[2],y[2]; p,q=sg(x),sg(y)
            return K(1,{'eq':u==v,'ne':u!=v,'ltu':u<v,'leu':u<=v,'lts':p<q,'les':p<=q}[t])
        if isk(x) and not isk(y) and t in('eq','ne'): x,y=y,x
        if t in('eq','ne') and isk(y):
            if x[0]=='+' and isk(x[3]): return mk(t,1,x[2],K(x[1],y[2]-x[3][2]))
            if x[0]=='zx' and y[2]>>x[2][1]==0: return mk(t,1,x[2],K(x[2][1],y[2]))
            if x[0]=='sx' and x[2][1]>1 and sx(x[1],K(x[2][1],y[2]))==y: return mk(t,1,x[2],K(x[2][1],y[2]))
            if x[1]==1: return x if (y[2]==1)==(t=='eq') else mk('not',1,x)
        return (t,1,x,y)
    if t in('and','or'):
        x,y=a
        if x==y: return x
        if isk(x): return y if (x[2]==1)==(t=='and') else x
        return (t,1)+a
    if t=='not':
        x=a[0]
        if x[0]=='not': return x[2]
        n={'eq':'ne','ne':'eq'}.get(x[0])
        if n: return (n,1)+x[2:]
        n={'ltu':'leu','leu':'ltu','lts':'les','les':'lts'}.get(x[0])
        if n: return (n,1,x[3],x[2])
        if x[0]=='and': return ('or',1,mk('not',1,x[2]),mk('not',1,x[3]))
        if x[0]=='or': return ('and',1,mk('not',1,x[2]),mk('not',1,x[3]))
        if isk(x): return K(1,x[2]^1)
        return ('not',1,x)
    if t in('neg','~'):
        x=a[0]
        if isk(x): return K(w,-x[2] if t=='neg' else ~x[2])
        if x[0]==t: return x[2]
        if t=='neg' and x[0]=='-' : return mk('-',w,x[3],x[2])
        return (t,w,x)
    if len(a)==1: return (t,w)+a
    x,y=a
    if t in COM and isk(x): x,y=y,x
    if t=='-' and isk(y): return mk('+',w,x,K(w,-y[2]))
    if isk(x) and isk(y):
        u,v=x[2],y[2]
        r={'+':u+v,'-':u-v,'*':u*v,'&':u&v,'|':u|v,'^':u^v,'<<':u<<v if v<64 else 0,'>>':u>>v,'>>s':sg(x)>>v}.get(t)
        if r is not None: return K(w,r)
    if isk(y):
        v=y[2]
        if v==0:
            if t in('+','|','^','<<','>>','>>s','-'): return x
            if t in('&','*'): return K(w,0)
        if t=='*' and v==1: return x
        if t=='&' and v==M: return x
        if t=='|' and v==M: return y
        if t=='^' and v==M: return mk('~',w,x)
        if t=='+':
            if x[0]=='fp': o=(x[2]+v)&0xffff; return ('fp',16,o-65536 if o&0x8000 else o)
            if x[0]=='+' and isk(x[3]): return mk('+',w,x[2],K(w,x[3][2]+v))
            if x[0]=='-' and isk(x[2]): return mk('-',w,K(w,x[2][2]+v),x[3])
        if t in('<<','>>','>>s') and x[0]==t and isk(x[3]): return mk(t,w,x[2],K(8,min(x[3][2]+v,w if t!='>>s' else w-1)))
        if t in('<<','>>') and v>=w: return K(w,0)
        if t=='&' and x[0]=='&' and isk(x[3]): return mk('&',w,x[2],K(w,x[3][2]&v))
        if t=='<<' and x[0]=='*' and isk(x[3]) : return mk('*',w,x[2],K(w,x[3][2]<<v))
    if t=='+':
        if y[0]=='fp' and x[0]!='fp': x,y=y,x
        if y[0]=='neg': return mk('-',w,x,y[2])
        if x[0]=='neg': return mk('-',w,y,x[2])
        if x[0]=='+' and isk(x[3]) : return mk('+',w,mk('+',w,x[2],y),x[3])
        if y[0]=='+' and isk(y[3]) : return mk('+',w,mk('+',w,x,y[2]),y[3])
    if t=='-':
        if x==y: return K(w,0)
        if y[0]=='neg': return mk('+',w,x,y[2])
        if x[0]=='+' and isk(x[3]): return mk('+',w,mk('-',w,x[2],y),x[3])
        if y[0]=='+' and isk(y[3]) and not isk(x): return mk('+',w,mk('-',w,x,y[2]),K(w,-y[3][2]))
    return (t,w,x,y)
