# NV 가상 시계 오류 주입: python mut_nv.py <목적 파일 폴더> <시험> [씨앗]
# 비용마다 1.5배로 바꾼 것 하나씩, nv_cpu 를 부르는 줄을 지운 것 하나씩. 시험은 한 번에 8 TCNT 를 넘게 벌어지면 실패한다
import subprocess,os,glob,sys,re,tempfile,shutil
from concurrent.futures import ThreadPoolExecutor as P
R='E:/programming/python/util/spas_firmware/'; L=R+'lib/spas_core/'; O,T=sys.argv[1],sys.argv[2]; SEED=sys.argv[3] if len(sys.argv)>3 else ''
os.environ['PATH']='C:/msys64/mingw64/bin;'+os.environ['PATH']
I=['-I'+R+d for d in ('lib/spas_core','lib/hal','lib/hal_pc','lib/emu_s12x','test/test_vs_emu')]; objs=glob.glob(O+'/*.o'); J=[]
h=open(L+'nv_clock.h',encoding='utf-8').read(); c=open(L+'nv_clock.c',encoding='utf-8').read()
for m in re.finditer(r'X\((C_\w+), *(\d+)\)',h):
    n=int(m[2])*3//2+1; J.append(('nv_clock.c',c,h[:m.start(2)]+str(n)+h[m.end(2):],f'비용 {m[1]} {m[2]} → {n}'))
for f in ('nv.c','nv_flash.c','nv_job.c','nv_page.c'):
    s=open(L+f,encoding='utf-8').read()
    for m in re.finditer(r'nv_cpu\((?:[^()]|\([^()]*\))*\);',s): J.append((f,s[:m.start()]+';'+s[m.end():],h,f'{f} {s.count(chr(10),0,m.start())+1}: {m[0]} 지움'))
only=os.environ.get('ONLY'); J=[j for j in J if not only or any(o in j[3] for o in only.split(','))]
if os.environ.get('LIST'): k=open(os.environ['LIST'],encoding='utf-8').read(); J=[j for j in J if '못 잡음 '+j[3]+'\n' in k]          # 앞에서 못 잡은 것만
D=tempfile.mkdtemp(prefix='mutnv_'); print('일',len(J),flush=True)
def go(t):
    i,(f,s,hh,w)=t; d=f'{D}/{i}'; os.makedirs(d); open(d+'/'+f,'w',encoding='utf-8',newline='\n').write(s); open(d+'/nv_clock.h','w',encoding='utf-8',newline='\n').write(hh)
    try:
        if subprocess.run(['gcc','-O1','-std=gnu11',*I,'-c',d+'/'+f,'-o',d+'/m.o'],capture_output=True).returncode: return w,'빌드'
        o=[x for x in objs if not re.search(r'(^|_)'+re.escape(f)+r'\.o$',os.path.basename(x))]; assert len(o)==len(objs)-1
        subprocess.run(['gcc','-o',d+'/t.exe',*o,d+'/m.o','-lm'],check=True); env=dict(os.environ,VS_ONLY=T)
        if SEED: env['VS_SEED']=SEED
        q=subprocess.run([d+'/t.exe'],cwd=R,env=env,capture_output=True,timeout=600); t=q.stdout.decode('utf-8','replace'); m=re.search(r'최대 (\d+)$',t,re.M)
        return w,('잡음' if q.returncode else '*** 못 잡음')+(f' (최대 {m[1]} TCNT)' if m else '')
    except subprocess.TimeoutExpired: return w,'시간'
    finally: shutil.rmtree(d,ignore_errors=True)
with P(int(os.environ.get('J','8'))) as p: r=list(p.map(go,enumerate(J)))
shutil.rmtree(D,ignore_errors=True)
for w,x in r:
    if x[:2]!='잡음': print(x,w)
print('잡음',sum(x[:2] in ('잡음','시간') for _,x in r),'/',sum(x!='빌드' for _,x in r))
