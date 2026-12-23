import subprocess,os,glob,sys
from concurrent.futures import ThreadPoolExecutor as P
S=os.path.dirname(os.path.abspath(__file__)).replace('\\','/'); R='E:/programming/python/util/spas_firmware/'; B=S+'/ostep/'; os.makedirs(B,exist_ok=True)
os.environ['PATH']='C:/msys64/mingw64/bin;'+os.environ['PATH']; U=R+'.pio/libdeps/native/Unity/src'
I=['-I'+R+d for d in ('lib/spas_core','lib/hal','lib/hal_pc','lib/emu_s12x','test/test_vs_emu')]+['-I'+U]
core=glob.glob(R+'lib/spas_core/*.c'); src=core+glob.glob(R+'lib/hal_pc/*.c')+glob.glob(R+'lib/emu_s12x/**/*.c',recursive=True)+[S+'/crash.c',S+'/steps.c',U+'/unity.c',R+'test/test_vs_emu/test_main.c']
def cc(s):
    o=B+s[-40:].replace(':','_').replace('\\','_').replace('/','_')+'.o'
    r=subprocess.run(['gcc','-O2','-std=gnu11',*(['-fsanitize-coverage=trace-pc'] if s in core else []),*I,'-c',s,'-o',o],capture_output=True,text=True,errors='replace')
    if r.returncode: print(r.stderr[:2000]); os._exit(1)
    return o
with P(6) as p: objs=list(p.map(cc,src))
r=subprocess.run(['gcc','-Wl,--wrap=spas_tick','-o',B+'t.exe',*objs,'-lm'],capture_output=True,text=True)
if r.returncode: print(r.stderr[:2000]); sys.exit(1)
def run(n):
    q=subprocess.run([B+'t.exe'],cwd=R,env=dict(os.environ,VS_ONLY=n,VS_COV=B+n+'.cov',STEPH=B+n+'.h'),capture_output=True,timeout=400); return n,[l for l in q.stderr.decode('utf-8','replace').splitlines() if '걸음' in l], b'0 Failures' in q.stdout
if 0: pass


import struct,array,bisect
nm=subprocess.run(['nm','-n',B+'t.exe'],capture_output=True,text=True).stdout.split('\n'); sy=[(int(l[:16],16)&0xFFFFFF if 0 else int(l[:16],16),l[19:]) for l in nm if len(l)>19 and l[17] in 'tT']
b0=[int(l[:16],16) for l in nm if l.endswith('__ImageBase') or l.endswith('__image_base__')][0]; ad=[a-b0 for a,_ in sy]
for t in sys.argv[1:]:
    a=array.array('I'); a.frombytes(open(B+t+'.h','rb').read()); m=len(a)//2
    for w in (0,1):
        d={}
        for i in range(m):
            v=a[w*m+i]
            if v: q=sy[bisect.bisect_right(ad,i)-1][1]; d[q]=d.get(q,0)+v
        T=sum(d.values()); print(t,'11초 뒤 모두' if w==0 else '11초 뒤 최악 틱',T,' '.join('%s %.0f%%'%(k,100*v/T) for k,v in sorted(d.items(),key=lambda x:-x[1])[:14]))
