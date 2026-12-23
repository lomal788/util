# 목록에서 빠진 곳을 메운다: BGND 뒤의 NOP, 그 밖 → inst.pkl
import cg,pickle,cov,gap,re
I=dict(cg.load())
import clos
def off(g): return gap.off(g)
F=gap.F
pend=[]
for it in range(6):
    s,_=cov.scope(cov.P1+cov.P2) if it==0 else scope()
    def scope(): 
        cov.I=I; return cov.scope(cov.P1+cov.P2)
    cov.I=I; s,_=cov.scope(cov.P1+cov.P2)
    n=0;pend=[]
    for g,(b,c) in s.items():
        for a in b:
            t,l=I[a]
            if t.split()[0] in('BRA','LBRA','RTS','RTC','JMP','RTI') or a+l in I: continue
            q=a+l; x=F[off(q)]
            if x==0xA7: I[q]=('NOP',1);n+=1
            else:
                d=gap.dec(q)
                if d: I[q]=d;n+=1
                else: pend.append((cg.pa(q),t,F[off(q):off(q)+8].hex(' ')))
    print(it,n,len(pend),pend[:10])
    if not n: break
pickle.dump(I,open('inst.pkl','wb'))
import collections
ops=collections.Counter()
for g,(b,c) in s.items():
    for a in b:
        t,l=I[a]; op,_,x=t.partition(' ')
        ops[(op,re.sub(r'-?0x[0-9a-f]+','n',re.sub(r'0x7[0-9a-f]{5}','T',x)))]+=1
print(len(ops)); 
print(' '.join('%s:%s=%d'%(k[0],k[1].replace(' ',''),v) for k,v in sorted(ops.items())))
