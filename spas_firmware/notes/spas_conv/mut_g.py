# 탐지·조향 오류 주입: 연산자·상수·부르는 줄을 하나씩 바꾸고 test_geo_fn 으로 본다. python mut_g.py <파일> <개수> [씨앗] 
import subprocess,os,glob,sys,re,random
from concurrent.futures import ThreadPoolExecutor as P
S=os.path.dirname(os.path.abspath(__file__)).replace('\\','/'); R='E:/programming/python/util/spas_firmware/'; B=S+'/'+os.environ.get('OBJ','op')+'/'; M=S+'/mu/'
os.environ['PATH']='C:/msys64/mingw64/bin;'+os.environ['PATH']; U=R+'.pio/libdeps/native/Unity/src'
I=['-I'+R+d for d in ('lib/spas_core','lib/hal','lib/hal_pc','lib/emu_s12x','test/test_vs_emu')]+['-I'+U]
objs=glob.glob(B+'*.o')+glob.glob(B+'.*.o'); L='lib/spas_core/'
f,N=sys.argv[1],int(sys.argv[2]); seed=int(sys.argv[3]) if len(sys.argv)>3 else 1; TS=['test_geo_fn']
s=open(R+L+f,encoding='utf-8').read()
# 주석·문자열은 뺀다
code=re.sub(r'/\*.*?\*/|"[^"\n]*"|\'[^\'\n]*\'|#include[^\n]*',lambda m:' '*len(m[0]) if '\n' not in m[0] else re.sub(r'[^\n]',' ',m[0]),s,flags=re.S|re.M)
C=[]
for m in re.finditer(r'(?<![<>=!-])(<=|>=|==|!=|<|>|&&|\|\||\+|-|&|\|)(?![=<>&|+-])',code):
    o=m[0]; a,b=m.span(1)
    if code[a-1] in '&|+-<>' or code[b:b+1] in '&|+-<>=': continue
    if code[a-1]!=' ' or code[b]!=' ': continue
    C.append((a,b,{'<':'<=','<=':'<','>':'>=','>=':'>','==':'!=','!=':'==','&&':'||','||':'&&','+':'-','-':'+','&':'|','|':'&'}[o]))
for m in re.finditer(r'(?<![\w.])(0x[0-9A-F]+|\d+)(u?)(?![\w.])',code):
    if re.match(r'0x7[0-9A-F]{5}$',m[1]): continue   # BGND 주소
    if re.search(r'uz_\w*$|<<\s*$',code[:m.start()][-12:]) : pass
    v=int(m[1],0); C.append((m.start(),m.end(),('0x%X'%(v+1) if m[1][:2]=='0x' else str(v+1))+m[2]))
for m in re.finditer(r'\n\t+([a-z_]\w*\([^\n{}]*\);)(?=\s*\n)',code): C.append((m.start(1),m.end(1),';'))
LN=os.environ.get('LINES'); C=[c for c in C if not LN or str(s.count('\n',0,c[0])+1) in LN.split(',')]; random.Random(seed).shuffle(C); print(f,'후보',len(C)); C=sorted(C[:N])
def go(t):
    i,(a,b,n)=t; d=M+os.environ.get('OBJ','')+f+str(seed)+'_'+str(i); os.makedirs(d,exist_ok=True); open(d+'/'+f,'w',encoding='utf-8',newline='\n').write(s[:a]+n+s[b:])
    fn=re.findall(r'^\w[^;\n]*?\b([a-z]\d_[0-9a-f]{4})\(',s[:a],re.M); fn=fn[-1] if fn else '?'; ln=s.count('\n',0,a)+1; line=s.split('\n')[ln-1].strip(); w=f'{fn} {ln}: {s[a:b]} → {n}   | {line[:150]}'
    r=subprocess.run(['gcc','-O1','-std=gnu11',*I,'-c',d+'/'+f,'-o',d+'/m.o'],capture_output=True)
    if r.returncode: return w,'빌드'
    o=[x for x in objs if not x.replace('\\','/').endswith('lib_spas_core_'+f+'.o')]; assert len(o)==len(objs)-1
    subprocess.run(['gcc','-o',d+'/t.exe',*o,d+'/m.o','-lm'],check=True); x=0
    for q in TS:
        try: x=subprocess.run([d+'/t.exe'],cwd=R,env=dict(os.environ,VS_ONLY=q,VS_COV=d+'/c',GEO_CACHE=S+'/geo.bin'),capture_output=True,timeout=150).returncode
        except subprocess.TimeoutExpired: x='t'
        if x: break
    try: os.remove(d+'/t.exe')
    except OSError: pass
    return w,'시간' if x=='t' else '잡음' if x else '*** 못 잡음'
with P(int(os.environ.get('J','13'))) as p: r=list(p.map(go,enumerate(C)))
for w,x in r:
    if x in ('*** 못 잡음','시간'): print(x,w)
print(f,'잡음',sum(x in ('잡음','시간') for _,x in r),'/',sum(x!='빌드' for _,x in r),'(빌드 안 됨',sum(x=='빌드' for _,x in r),')')
