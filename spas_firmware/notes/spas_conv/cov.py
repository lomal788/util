import cg,collections,pickle,re
I=cg.load()
import clos
G1=set(clos.done)
P1=[0x7DA832,0x78844B,0x7885B9,0x7DEB55,0x78C09B,0x788E99,0x788EB8,0x788ED7,0x788EF6,0x7E38C1,0x7885DD,0x7887A3,0x7887AE,0x788619]
P2=[0x7E55F0,0x7E3516,0x7D5DF5,0x7D1029,0x7DC1B6,0x7D5F0B,0x7D5FB4,0x7D6059,0x7D1319,0x79FD61,0x7E55D4]
stop=G1-set(P1)-set(P2)
def scope(r):
    seen={};st=list(r);bad=[]
    while st:
        g=st.pop()
        if g in seen: continue
        s,c=cg.fn(I,g); seen[g]=(s,c)
        for x in c:
            if isinstance(x,str): bad.append((cg.pa(g),x))
            elif x not in stop: st.append(x)
    return seen,bad
if __name__=='__main__':
    for nm,r in (('1',P1),('2',P2),('all',P1+P2)):
        s,b=scope(r); print(nm,len(s),sum(len(x[0]) for x in s.values()),b[:20],len(b))
        # gaps
        gp=[]
        for g,(x,c) in s.items():
            for a in x:
                t,n=I[a]
                if t.split()[0] not in('BRA','LBRA','RTS','RTC','JMP') and a+n not in I: gp.append((cg.pa(g),cg.pa(a),t))
        print(' gaps',len(gp),gp[:20])
    C=collections.Counter(I[a][0].split()[0] for g,(x,c) in s.items() for a in x)
    print(C)
    ext=collections.Counter(x for g,(b,c) in s.items() for x in c if isinstance(x,int) and x in stop)
    print('밖으로',[(cg.pa(k),v) for k,v in sorted(ext.items())])
