import re,glob,sys,collections
sys.stdout.reconfigure(encoding='utf-8')
L='E:/programming/python/util/spas_firmware/lib/spas_core/'
F={};fl={}
for f in sorted(glob.glob(L+'*.c')):
    s=open(f,encoding='utf-8').read(); b=f.replace('\\','/').split('/')[-1]
    for m in re.finditer(r'^/\* ([E-F][0-9A-F]:[0-9A-F]{4})[^\n]*\*/\n(?:static )?[^\n;]*?\b(\w+)\(([^\n]*)\)\n\{(.*?)^\}',s,re.M|re.S): F[m[2]]=(m[1],b,m[3],m[4])
N=set(F)
C={k:[c for c in dict.fromkeys(re.findall(r'\b([a-z]\w+)\(',v[3])) if c in N] for k,v in F.items()}
R=collections.defaultdict(set)
for k,v in C.items():
    for c in v: R[c].add(k)
def tree(n,mx,d=0,seen=None):
    seen=set() if seen is None else seen
    a,b,p,t=F[n]; rep=n in seen; seen.add(n)
    print('  '*d+'- '+a+' ('+b+', %d줄)'%t.count('\n')+(' (위에 있음)' if rep and C[n] else ''))
    if rep or d>=mx: return
    for c in C[n]: tree(c,mx,d+1,seen)
if sys.argv[1]=='tree':
    for n in sys.argv[3:]: tree(n,int(sys.argv[2]))
elif sys.argv[1]=='files':
    d=collections.defaultdict(list)
    for k,v in F.items():
        if re.match(r'(pd|st|geo)_',v[1]): d[v[1]].append(v[0])
    for b in sorted(d): print('|',b,'|',len(d[b]),'|',' '.join(x[3:] for x in d[b]),'|')
elif sys.argv[1]=='nv':
    for k,v in F.items():
        if not re.match(r'(pd|st|geo)_',v[1]): continue
        o=sorted({int(x) for x in re.findall(r'NV_BASEP\) \+ (\d+)',v[3])}|{int(x) for x in re.findall(r'\bq\d+ \+ (\d{3,4})\)',v[3]) if 'NV_BASEP' in v[3]})
        if o: print(v[0],v[1],o[0],'-',o[-1],len(o))
