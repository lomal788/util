import subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor as P
S='C:/Users/lomal/AppData/Local/Temp/claude/s/620972912818/scratchpad/'; D=S+'st/'; sec=sys.argv[1]; sds=sys.argv[2].split(',')
G=lambda s:0x400000|int(s[:2],16)<<14|(int(s[3:],16)&0x3fff)
def go(t):
    f,sd=t; x=f.replace(':','_')
    q=subprocess.run([D+'cmp_flat.exe','0','1','400',sd,D+'rc/fl.d%s_%s.cov'%(x,sd),D+'q/new_%s_%s'%(x,sd),*[D+'corp/'+c+'.bin' for c in ('st60r','steer3')]],cwd='E:/programming/python/util/spas_firmware',env=dict(os.environ,CMP_FN='0x%X'%G(f),CMP_SEC=sec,CMP_COND=D+'cond.bin'),capture_output=True)
    o=q.stdout.decode('utf-8','replace'); return f,sd,q.returncode,' / '.join(l[:220] for l in o.split('\n') if l[:2] in('O ','X ','!죽'))
with P(10) as p:
    for r in p.map(go,[(f,s) for f in sys.argv[3:] for s in sds]): print(*r,flush=True)
