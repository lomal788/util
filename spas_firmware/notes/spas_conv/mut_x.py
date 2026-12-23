# 손으로 고른 오류: (파일, 함수, 원래 글, 바꾼 글). 저장소 시험 → 평면 비교기
import re,os,sys,subprocess
sys.stdout.reconfigure(encoding='utf-8')
S=os.path.dirname(os.path.abspath(__file__)).replace('\\','/'); D=S+'/st/'
src=open(S+'/mut_s.py',encoding='utf-8').read(); g=open(S+'/mut_g.py',encoding='utf-8').read(); i=g.index("def go(t):")
os.environ['OBJ']='opm'
M=eval(open(sys.argv[1],encoding='utf-8').read())
import io,contextlib,glob
from concurrent.futures import ThreadPoolExecutor as P
PG={'e%d'%k:0xE0+k for k in range(8)}; PG.update({'f%x'%k:0xF0+k for k in range(16)})
jobs=[]; NS={}
for f,fn,o,n in M:
    if f not in NS:
        ns={}; sys.argv=['x',f,'36','1']; ns['__file__']=S+'/mut_g.py'
        with contextlib.redirect_stdout(io.StringIO()): exec(g[:i],ns)
        NS[f]=ns
    s=NS[f]['s']; m=re.search(r'^/\* %s:%s \*/.*?^\}'%(fn[:2].upper(),fn[3:].upper()),s,re.M|re.S); b=m[0]; assert b.count(o)>=1,(fn,o)
    jobs.append((f,s,m.start()+b.index(o),m.start()+b.index(o)+len(o),n,fn,f'{fn}: {o} → {n}',NS[f]['I'],NS[f]['objs'],NS[f]['R']))
fo=glob.glob(D+'o_flat/*.o')
k0=src.index("\ndef go(t):"); k1=src.index("# 바탕"); exec(src[k0:k1])
with P(12) as p:
    for f,w,x in p.map(go,enumerate(jobs)): print(x,w)
