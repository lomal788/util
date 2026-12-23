import re,glob,pickle,cov,cg
R='E:/programming/python/util/spas_firmware/lib/spas_core/'
I=pickle.load(open('inst.pkl','rb')); cov.I=I
def g(pg,a): return 0x400000|pg<<14|a&0x3FFF
H={}
STUB={'spas_ext_stub.h','spas_ext.h','mod_ram.h','park_mem.h','spas_ext_stub.c'}
import os
for p in sorted(glob.glob(R+'*.h'))+sorted(glob.glob(R+'*.c')):
    if os.path.basename(p) in STUB: continue
    pend=[]
    for n,l in enumerate(open(p,encoding='utf-8')):
        # 정의나 선언
        m=re.match(r'\s*(?:static\s+)?(?:inline\s+)?((?:u?int\d+_t|void|int|bool)\s+\**)(\w+)\(([^)]*)\)\s*([;{])',l)
        for d in re.finditer(r'((?:u?int\d+_t|void|int)\s+\*?)(\w+)\(([^)]*)\)\s*[;{]',l) if m else ():
            q=re.fullmatch(r'([ef][0-9a-f])_([0-9a-f]{4})\w*',d[2])
            if q: H.setdefault(g(int(q[1],16),int(q[2],16)),(d[2],d[0],os.path.basename(p)))
        if m and '/*' in l:
            c=l[l.index('/*'):]
            a=re.findall(r'\b([EF][0-9A-F]):([0-9A-F]{4})((?:\s+[0-9A-F]{4}\b)*)',c); ds=[d for d in re.finditer(r'((?:u?int\d+_t|void|int)\s+\*?)(\w+)\(([^)]*)\)\s*[;{]',l)]
            ad=[]
            for pg,x,more in a: ad+= [g(int(pg,16),int(x,16))]+[g(int(pg,16),int(y,16)) for y in more.split()]
            for d,x in zip(ds,ad): H.setdefault(x,(d[2],d[0],os.path.basename(p)))
        # 바로 앞 줄의 주석
        k=re.match(r'/\* ([EF][0-9A-F]):([0-9A-F]{4})\b',l)
        if k: pend=[g(int(k[1],16),int(k[2],16)),n]
        elif m and pend and pend[1]>=n-3: H.setdefault(pend[0],(m[2],m[0].strip(),os.path.basename(p))); pend=[]
if __name__=='__main__':
    cov.G1=set(); 
    P=cov.P1+cov.P2
    seen={};st=list(P)
    while st:
        x=st.pop()
        if x in seen: continue
        s,c=cg.fn(I,x); seen[x]=(s,c)
        if x in H and x not in P: continue
        st+=[y for y in c if isinstance(y,int)]
    new=[x for x in seen if not(x in H and x not in P) and not 0x7F4000<=x<0x7F8000]
    print(len(new),sum(len(seen[x][0]) for x in new))
    for x in sorted(seen):
        if x in H and x not in P: print(cg.pa(x),len(seen[x][0]),H[x])
    pickle.dump((sorted(new),{x:H[x] for x in seen if x in H and x not in P}),open('scope.pkl','wb'))
