import be,pickle,cg,collections
from ex import *
new,ext=pickle.load(open('scope.pkl','rb'))
import re
R='E:/programming/python/util/spas_firmware/lib/spas_core/'
own={}
def X(f,nm,acc):
    s=open(R+f,encoding='utf-8').read(); s=s[s.index(nm):]; s=s[:s.index('typedef')]
    for m in re.finditer(r'X\(([0-9A-F]{4}), (\w+), (\w+)\)',s):
        for i in range(int(m[2],0)): own[int(m[1],16)+i]=(acc,m[3])
X('park_mem.h','PARK_RAM_LIST','k')
X('pas_mem.h','PAS_RAM_LIST','p')
use=collections.defaultdict(lambda:collections.defaultdict(set))
for g in new:
    f=be.hc.Fn(g)
    for b in f.code:
        for q in f.code[b]:
            if q[0]=='st' and isk(q[3]): use[q[3][2]][q[1]].add(('w',cg.pa(g)))
            for x in q:
                if isinstance(x,tuple):
                    for y in walk(x):
                        if y[0]=='m' and isk(y[3]): use[y[3][2]][y[1]].add(('r',cg.pa(g)))
        for r in 'DXY':
            for y in walk(cat(f.fin[b].A,f.fin[b].B) if r=='D' else getattr(f.fin[b],r)):
                if y[0]=='m' and isk(y[3]): use[y[3][2]][y[1]].add(('r',cg.pa(g)))
pickle.dump({a:{w:sorted(s) for w,s in d.items()} for a,d in use.items()},open('use.pkl','wb'))
for a in sorted(use):
    if a in own or 0x11f6<=a<0x1204 or 0x15A0<=a<0x15B0 or 0x2A40<=a<0x2AA0: print('%04X'%a,own.get(a),{w:sorted(s)[:3] for w,s in use[a].items()})
