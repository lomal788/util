"""Measure actual ROM byte fetches in a disposable copy of the comparison suites."""
from pathlib import Path
import os,hashlib,sys,subprocess,shutil,re,tempfile
if not __debug__:raise RuntimeError('Enable assertions')
here=Path(__file__).resolve().parent
root=here.parent
suites=dict(Gear='compare_gear.py',StockStudy='rom_subset.py',StockStudy2='machine.py',StockStudy3='cpu.py',StockStudy4='cpu.py',DiagnosticStudy='cpu.py',SensorMap='sensor_cpu.py',Boot='cpu.py',CanCore='cpu.py')
p=(root/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
header="""import atexit as _atexit
from pathlib import Path as _P
_trace=bytearray(393216)
_output_path=_P(__file__).resolve().with_name("trace.dat")
def _flush():
    _output_path.write_bytes(_trace)
_atexit.register(_flush)
def _fetch(i,size):
    _trace[i:i+size]=bytes([1])*size
    return size
"""
with tempfile.TemporaryDirectory(prefix='spas_cov_') as t:
    work=Path(t)
    shutil.copytree(root/'input',work/'input',ignore=shutil.ignore_patterns('*.zip'))
    for name,file in suites.items():
        folder=work/name
        shutil.copytree(root/name,folder,ignore=shutil.ignore_patterns('__pycache__'))
        path=folder/file
        text=path.read_text(encoding='utf8')
        if name=='StockStudy':
            text=text.replace('op=p[i]','_trace[i]=1;op=p[i]').replace('bank=p[i+3]','_fetch(i,4);bank=p[i+3]').replace('pc=get(p,i+2+256*a+b)','_fetch(i,2);pc=get(p,i+2+256*a+b)').replace('op==6: pc=addr','op==6: _fetch(i,3);pc=addr')
            text=re.sub(r'pc\+=(\d+)',r'pc+=_fetch(i,\1)',text)
            text=text.replace('pc+=_fetch(i,','pc+=_fetch(base+pc,')
            for cond in ('op==0xb6','v==240'):
                text=text.replace('pc+=_fetch(base+pc,2)+('+cond+')','pc+=_fetch(base+pc,2+('+cond+'))')
        elif name=='Gear':
            text=text.replace('return p[offset(bank,pc-1)]','j=offset(bank,pc-1);_trace[j]=1;return p[j]')
        else:
            text=text.replace('v=p[off(pg,pc)];pc+=1','j=off(pg,pc);_trace[j]=1;v=p[j];pc+=1')
        if name=='Boot':assert 'j=off(pg,pc);_trace[j]=1' in text
        assert '_trace[' in text
        path.write_text(header+text+('\n_flush()\n' if name=='Gear' else ''),encoding='utf8')
    for name in suites:
        if len(sys.argv)>1 and name not in sys.argv[1:]:continue
        if name=='CanCore':
            (work/'StockStudy2'/'trace.dat').unlink(missing_ok=True)
        print('Running',name,flush=True)
        result=subprocess.run(['pwsh','-NoProfile','-NonInteractive','-File',str(work/name/'verify.ps1')],capture_output=True,cwd=work/name,env=dict(os.environ, TEMP=str(work), TMP=str(work), PYTHONUTF8='1'))
        if result.returncode or not (work/name/'trace.dat').is_file():
            print(result.stdout.decode('utf8','replace')[-850:],result.stderr.decode('utf8','replace')[-1200:])
            raise SystemExit(1)
        if name=="CanCore":
            for line in result.stdout.decode("utf8","replace").splitlines():
                if line.startswith(("PASS ","ROM mnemonic")):print(line,flush=True)
        trace=(work/name/'trace.dat').read_bytes()
        if name=='CanCore':
            # CanCore also executes banked functions using StockStudy2.machine.
            # This process has its own atexit trace, independent of the previous suite.
            extra=(work/'StockStudy2'/'trace.dat').read_bytes()
            trace=bytes(a|b for a,b in zip(trace,extra,strict=True))
        assert len(trace)==len(p) and sum(trace)>0
        bits=[m.span() for m in re.finditer(b'\x01+',trace)]
        (here/(name+'.ranges')).write_text(''.join(f'{a:06X} {b:06X}\n' for a,b in bits),encoding='ascii')
        print(name,'PASS',sum(trace),'unique ROM bytes',flush=True)
subprocess.run([sys.executable,'-B',str(here/'report.py')],check=True)

