import re,pickle,subprocess,os,glob,sys
from concurrent.futures import ThreadPoolExecutor as P
import cg
T=pickle.load(open('tab.pkl','rb')); S=pickle.load(open('sig.pkl','rb'))
open('ftab.inc','w').write('static const struct { uint32_t g; } ft[] = {\n'+'\n'.join('{ 0x%06X },'%g for g,a,r in T)+'\n};\n#define FT_N %d\n'%len(T))
# thunk
o=[]; tab=[]
for i,(g,a,r) in enumerate(T):
    sig,pr,rw,rp,fl=S[g]; x=[]; spec=''
    for (k,w),q in zip(pr,a):
        if isinstance(q,str): v={'L':'(uint32_t)(((uint32_t)c->x << 16) | c->d)','B':'(uint8_t)c->d','A':'(uint8_t)(c->d >> 8)','D':'c->d','X':'c->x'}[q]; spec+={'L':'L','B':'B','A':'A','D':'D','X':'X'}[q] if k=='V' else 'P'
        else: v={8:'SB(%d)',16:'SW(%d)',32:'SL(%d)'}[q[1]]%q[0]; spec+='%s%d.%d,'%('p' if k=='P' else 's',q[0],q[1])
        x.append('P(%s)'%v if k=='P' else v)
    nm='%s_%s'%(cg.pa(g)[:2].lower(),cg.pa(g)[3:].lower()); call='%s(%s)'%(nm,', '.join(x))
    o.append('static void t%d(ctx *c) { (void)c; %s }'%(i,('c->rp = '+call if rp else 'c->r = (uint32_t)'+call if rw else call)+';'))
    tab.append('{ 0x%06X, %d, %d, %d, "%s", t%d },'%(g,r,rw or 0,int(rp),spec,i))
open('thunk.inc','w').write('\n'.join(o)+'\nstatic const struct { uint32_t g; uint8_t ret, rw, rp; const char *spec; void (*fn)(ctx *); } fn[] = {\n'+'\n'.join(tab)+'\n};\n#define FN_N %d\n'%len(T))
R='E:/programming/python/util/spas_firmware/'; os.environ['PATH']='C:/msys64/mingw64/bin;'+os.environ['PATH']; U=R+'.pio/libdeps/native/Unity/src'
I=['-I'+R+d for d in ('lib/spas_core','lib/hal','lib/hal_pc','lib/emu_s12x','test/test_vs_emu')]+['-I'+U,'-I.']
def build(tag,main,flags,exe):
    B='o_'+tag+'/'; os.makedirs(B,exist_ok=True)
    HT=max(os.path.getmtime(h) for h in glob.glob(R+'lib/**/*.h',recursive=True)+glob.glob(R+'test/test_vs_emu/*.inc')+glob.glob('*.inc')+glob.glob('flat.h'))
    src=glob.glob(R+'lib/spas_core/*.c')+glob.glob(R+'lib/hal_pc/*.c')+glob.glob(R+'lib/emu_s12x/**/*.c',recursive=True)+[U+'/unity.c',main]
    def cc(s):
        d=B+os.path.basename(s)+'.o'
        if os.path.exists(d) and os.path.getmtime(d)>max(HT,os.path.getmtime(s)): return d
        f=[] if 'emu_s12x' in s or os.path.basename(s) in('park_mem.c','mod_ram.c','can_ram_map.c','geo_rom.c') else flags
        if 'flat' in tag and re.match('(pd|st|geo)_',os.path.basename(s)): f=f+['-fsanitize=bounds,object-size','-fsanitize-undefined-trap-on-error']
        r=subprocess.run(['gcc','-O2','-g1','-std=gnu11',*I,*f,'-c',s,'-o',d],capture_output=True,text=True,errors='replace')
        if r.returncode: print(r.stderr[:3000],flush=True); os._exit(1)
        return d
    with P(14) as p: ob=list(p.map(cc,src))
    r=subprocess.run(['gcc','-o',exe,*ob,'-lm'],capture_output=True,text=True)
    if r.returncode: print(r.stderr[:3000],flush=True); os._exit(1)
if __name__=='__main__':
    for w in sys.argv[1:]:
        if w=='cap': build('cap','cap.c',[],'cap.exe')
        if w=='probe': build('probe','probe.c',[],'probe.exe')
        if w=='flat': build('flat','cmp.c',['-DFLAT','-include','flat.h'],'cmp_flat.exe')
        if w=='real': build('real','cmp.c',[],'cmp_real.exe')

