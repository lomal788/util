# 함수마다 지난 갈래 비율: covr.py <종류> [낮은 것 몇 개]
import pickle,sys,glob,cg,os
B=pickle.load(open('brs.pkl','rb')); c=bytearray(0x60000)
fs=glob.glob('rc/%s.*.cov'%sys.argv[1]) if sys.argv[1]!='all' else glob.glob('rc/*.cov')
for f in fs:
    d=open(f,'rb').read()
    c=(int.from_bytes(c,'big')|int.from_bytes(d,'big')).to_bytes(0x60000,'big')
off=lambda g:g-0x7C0000+0x20000 if g>=0x7C0000 else g-0x780000
R=[]; t=h=0
for g,b in B.items():
    n=2*len(b); k=sum((c[off(a)]&1)+(c[off(a)]>>1&1) for a in b); t+=n; h+=k
    if n: R.append((k/n,k,n,cg.pa(g)))
R.sort(); print('갈래 %d/%d = %.1f%%, 다 지난 함수 %d/%d(분기 있는 것), 반도 못 지난 함수 %d'%(h,t,100*h/t,sum(r[0]==1 for r in R),len(R),sum(r[0]<.5 for r in R)))
if len(sys.argv)>2: print(' '.join('%s %d/%d'%(r[3],r[1],r[2]) for r in R[:int(sys.argv[2])]))
pickle.dump((c,R),open('cov_%s.pkl'%sys.argv[1],'wb'))
T=pickle.load(open('tab.pkl','rb')); L={r[3] for r in R if r[0]<1}
open('low.bin','wb').write(bytes(cg.pa(g) in L for g,_,_ in T).ljust(2000,b'\0'))
