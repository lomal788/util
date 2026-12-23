# 소리·65C–68D·NV 시계 오류 주입: python mut_r.py <목적 파일 폴더> <바꿀 파일> <개수> <씨앗> <시험,시험…> [함수 이름 정규식]
# 시험을 앞에서부터 돌려 하나라도 실패하면 잡은 것이다. 목적 파일 폴더에는 고치지 않은 소스의 .o 가 모두 있어야 한다
import subprocess,os,glob,sys,re,random,tempfile,shutil
from concurrent.futures import ThreadPoolExecutor as P
R='E:/programming/python/util/spas_firmware/'; O,f,N,seed,TS=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),sys.argv[5].split(',')
FN=re.compile(sys.argv[6]) if len(sys.argv)>6 else None
os.environ['PATH']='C:/msys64/mingw64/bin;'+os.environ['PATH']
I=['-I'+R+d for d in ('lib/spas_core','lib/hal','lib/hal_pc','lib/emu_s12x','test/test_vs_emu')]
objs=glob.glob(O+'/*.o'); s=open(R+'lib/spas_core/'+f,encoding='utf-8').read()
own=[x for x in objs if re.search(r'(^|_)'+re.escape(f)+r'\.o$',os.path.basename(x))]; assert len(own)==1,own
code=re.sub(r'/\*.*?\*/|"[^"\n]*"|\'[^\'\n]*\'|#include[^\n]*|#define[^\n]*',lambda m:re.sub(r'[^\n]',' ',m[0]),s,flags=re.S)
def func(a):
    x=re.findall(r'^(?:static )?(?:const )?\w[\w ]*[ *](\w+)\([^;\n]*\)[^;\n]*(?:\n\{|\{)',s[:a],re.M); return x[-1] if x else '?'
C=[]
for m in re.finditer(r'(?<![<>=!-])(<=|>=|==|!=|<|>|&&|\|\||\|=|&=|\+=|-=|\+|-|&|\|)(?= )',code):
    if code[m.start()-1]!=' ': continue
    n={'<':'<=','<=':'<','>':'>=','>=':'>','==':'!=','!=':'==','&&':'||','||':'&&','+':'-','-':'+','&':'|','|':'&','|=':'&=','&=':'|=','+=':'-=','-=':'+='}[m[1]]; C.append((*m.span(1),n))
for m in re.finditer(r'(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(u?)(?![\w.])',code):
    v=int(m[1],0)
    if v>=0x400000: continue          # BGND 주소
    C.append((m.start(),m.end(),('0x%X'%(v+1) if m[1][:2]=='0x' else str(v+1))+m[2]))
for m in re.finditer(r'\n\t+([a-z_]\w*\([^\n{}]*\);|[^\n{}();]* [|&+-]?= [^\n{}]*;)(?=\s*\n)',code):
    if not re.match(r'(static|const|uint|int|return)',m[1]): C.append((m.start(1),m.end(1),';'))
LN=os.environ.get('LINES')            # 그 줄만 (쉼표로)
if LN: C=[c for c in C if str(s.count('\n',0,c[0])+1) in LN.split(',')]
if FN: C=[c for c in C if FN.search(func(c[0]))]
random.Random(seed).shuffle(C); print(f,'후보',len(C),flush=True); C=sorted(C[:N])
T=tempfile.mkdtemp(prefix='mut_')
def go(t):
    i,(a,b,n)=t; d=T+'/'+str(i); os.makedirs(d); open(d+'/'+f,'w',encoding='utf-8',newline='\n').write(s[:a]+n+s[b:])
    ln=s.count('\n',0,a)+1; w=f'{func(a)} {ln}:{a-s.rfind(chr(10),0,a)}: {s[a:b]} → {n}   | {s.split(chr(10))[ln-1].strip()[:140]}'
    try:
        if subprocess.run(['gcc','-O1','-std=gnu11',*I,'-c',d+'/'+f,'-o',d+'/m.o'],capture_output=True).returncode: return w,'빌드'
        subprocess.run(['gcc','-o',d+'/t.exe',*[x for x in objs if x not in own],d+'/m.o','-lm'],check=True)
        for q in TS:
            try:
                if subprocess.run([d+'/t.exe'],cwd=R,env=dict(os.environ,VS_ONLY=q),capture_output=True,timeout=300).returncode: return w,'잡음'
            except subprocess.TimeoutExpired: return w,'시간'
        return w,'*** 못 잡음'
    finally: shutil.rmtree(d,ignore_errors=True)
with P(int(os.environ.get('J','8'))) as p: r=list(p.map(go,enumerate(C)))
shutil.rmtree(T,ignore_errors=True)
for w,x in r:
    if x in ('*** 못 잡음','시간'): print(x,w)
print(f,'잡음',sum(x in ('잡음','시간') for _,x in r),'/',sum(x!='빌드' for _,x in r),'(빌드 안 됨',sum(x=='빌드' for _,x in r),')')
