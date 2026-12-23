# 살아남은 오류만 다시: 저장소 시험(GEO_N=40, 그 함수만) → 평면 비교기(MT 60, 씨앗 셋). python mut_s.py > mg3.txt
import re,os,sys,subprocess,glob
from concurrent.futures import ThreadPoolExecutor as P
S=os.path.dirname(os.path.abspath(__file__)).replace('\\','/'); D=S+'/st/'
g=open(S+'/mut_g.py',encoding='utf-8').read(); i=g.index("def go(t):")
os.environ['OBJ']='opm'
PG={'e%d'%k:0xE0+k for k in range(8)}; PG.update({'f%x'%k:0xF0+k for k in range(16)})
jobs=[]
SFX=os.environ.get('SFX','')
for t in sorted(glob.glob(S+'/sv_*.txt')):
    f=re.search(r'sv_(.*)\.txt',t)[1]; sv=[l.rstrip('\n') for l in open(t,encoding='utf-8') if l.startswith('*** 못 잡음')]
    if not sv: continue
    ns={}; sys.argv=['x',f,'36',os.environ.get('SEED','1')]; ns['__file__']=S+'/mut_g.py'; exec(g[:i],ns); s=ns['s']
    for a,b,n in ns['C']:
        fn=re.findall(r'^\w[^;\n]*?\b([a-z]\d_[0-9a-f]{4})\(',s[:a],re.M); fn=fn[-1] if fn else '?'; ln=s.count('\n',0,a)+1; line=s.split('\n')[ln-1].strip(); w=f'{fn} {ln}: {s[a:b]} → {n}   | {line[:150]}'
        if any(fn+' ' in l and w.split(': ',1)[1] in l for l in sv): jobs.append((f,s,a,b,n,fn,w,ns['I'],ns['objs'],ns['R']))
print('일',len(jobs),flush=True)
fo=glob.glob(D+'o_flat/*.o')
def go(t):
    k,(f,s,a,b,n,fn,w,I,objs,R)=t; d=S+'/ms/'+str(k); os.makedirs(d,exist_ok=True); open(d+'/'+f,'w',encoding='utf-8',newline='\n').write(s[:a]+n+s[b:])
    ad=int(fn[3:],16); G='%X'%(0x400000|PG[fn[:2]]<<14|ad&0x3FFF); x='*** 못 잡음'
    try:
        if subprocess.run(['gcc','-O1','-std=gnu11',*I,'-c',d+'/'+f,'-o',d+'/m.o'],capture_output=True).returncode: return f,w,'빌드'
        o=[q for q in objs if not q.replace('\\','/').endswith('lib_spas_core_'+f+'.o')]
        subprocess.run(['gcc','-o',d+'/t.exe',*o,d+'/m.o','-lm'],check=True)
        q=subprocess.run([d+'/t.exe'],cwd=R,env=dict(os.environ,VS_ONLY='test_geo_fn',VS_COV=d+'/c',GEO_CACHE=S+'/geo.bin',GEO_FN=G,GEO_N=os.environ.get('GN','80'),GEO_SEED=os.environ.get('GS','7')),capture_output=True,timeout=900)
        if q.returncode and b'0 Failures' not in q.stdout: return f,w,'잡음1'
        if subprocess.run(['gcc','-O1','-std=gnu11',*I,'-I'+D,'-DFLAT','-include',D+'flat.h','-fsanitize=bounds,object-size','-fsanitize-undefined-trap-on-error','-c',d+'/'+f,'-o',d+'/m.o'],capture_output=True).returncode: return f,w,'빌드'
        o=[q for q in fo if os.path.basename(q)!=f+'.o']; subprocess.run(['gcc','-o',d+'/t.exe',*o,d+'/m.o','-lm'],check=True)
        ran=0
        for sd in (3,4,5):
            q=subprocess.run([d+'/t.exe','0','1','60',str(sd),d+'/c',d+'/n',*[D+'corp/'+c+'.bin' for c in ('st60r','steer3')]],cwd=R,env=dict(os.environ,CMP_FN='0x'+G,CMP_SEC='20',CMP_COND=D+'cond.bin'),capture_output=True,timeout=200); t=q.stdout.decode('utf-8','replace')
            ran|=bool(re.search(r'^O',t,re.M))
            if re.search(r'^(X|!)',t,re.M) or '죽음' in t or q.returncode: return f,w,'잡음2'
        return f,w,x if ran else '안 돎'
    except subprocess.TimeoutExpired: return f,w,'시간 초과'
    finally:
        import shutil; shutil.rmtree(d,ignore_errors=True)
# 바탕: 고치지 않은 코드가 같은 씨앗에서 통과하는 함수만 '잡음' 으로 친다
def base(g):
    q=subprocess.run([S+'/op/t.exe'],cwd=jobs[0][9],env=dict(os.environ,VS_ONLY='test_geo_fn',GEO_CACHE=S+'/geo.bin',GEO_FN=g,GEO_N=os.environ.get('GN','80'),GEO_SEED=os.environ.get('GS','7')),capture_output=True,timeout=900); return g,b'0 Failures' in q.stdout
GS={'%X'%(0x400000|PG[j[5][:2]]<<14|int(j[5][3:],16)&0x3FFF) for j in jobs}
with P(12) as p: print('바탕이 틀린 함수:',[g for g,o in p.map(base,GS) if not o],flush=True)
import collections; c=collections.Counter()
with P(12) as p:
    for f,w,x in p.map(go,enumerate(jobs)):
        c[x]+=1
        if x[:2]!='잡음': print(x,f,w,flush=True)
print(dict(c))
