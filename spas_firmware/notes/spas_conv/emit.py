# C 파일을 쓴다: python emit.py <나올 폴더>
import sys,collections,re,pickle,csv,os
import gen,be,cs,typ,cg,cov,hc,gap,opt,pr
from be import GA
from ex import *
PATCH={'E5:BC9F':[('\tuint8_t f[12];\n','\tuint8_t f[12];     /* 값으로 받은 점 셋 (원본은 스택에 놓인 그대로 가리킨다) */\n\tb16s(f, a);\n\tb16s(f + 2, b);\n\tb16s(f + 4, c);\n\tb16s(f + 6, d);\n\tb16s(f + 8, e);\n\tb16s(f + 10, g);\n')],'F3:9D80':[('\tf[0] = km_at(p);\n','')]}
OUT=sys.argv[1]
R,W,base,size,calls=gen.make()
assert not [w for w in W if w.startswith('예외')],W
# 1부·2부 나누기
def reach(P):
    s=set(); st=[g for g in P]
    while st:
        x=st.pop()
        if x in s or x not in R: continue
        s.add(x); st+=list(R[x][3])
    return s
A,B=reach(cov.P1),reach(cov.P2)
print('1부',len(A),'2부',len(B),'둘 다',len(A&B),'닿지 않음',[cg.pa(g) for g in R if g not in A|B])
def fl(g):
    pg=cg.pa(g)[:2].lower()
    return 'geo_'+pg if g in A and g in B else 'pd_'+pg if g in A else 'st_'+pg if g in B else 'geo_'+pg
F=collections.defaultdict(list)
for g in sorted(R): F[fl(g)].append(g)
TIT={'geo':'탐지와 조향이 같이 쓰는 함수','pd':'주차 공간 탐지','st':'조향 경로와 조향각'}
rom=set()
for f,gs in F.items():
    o=['/* %s: 원본 %s 의 함수 %d개 (%s–%s). 주석의 주소가 원본 자리다. 지도는 notes/%s */'%(TIT[f.split('_')[0]],f[-2:].upper(),len(gs),cg.pa(gs[0]),cg.pa(gs[-1]),'steer_map.md' if f[:2]=='st' else 'park_detect_map.md'),'#include "geo.h"','']
    for g in gs:
        t='\n'.join(R[g][2])
        for a,b in PATCH.get(cg.pa(g),[]): assert a in t,cg.pa(g); t=t.replace(a,b)
        for m in re.finditer(r'geo_rom\(0x([0-9A-F]{4})',t): rom.add(int(m[1],16))
        o+=['/* %s */'%cg.pa(g),t,'']
    open(OUT+'/'+f+'.c','w',encoding='utf-8',newline='\n').write('\n'.join(o))
# 머리 파일
h=['/* 주차 공간 탐지(pd_*.c)와 조향 계산(st_*.c), 둘이 같이 쓰는 것(geo_*.c)','','   RAM 은 park_mem.h 의 kb·kw·ksb·ksw(원본 주소), C 변수로 옮긴 RAM 은 그 변수를 쓴다. 넘겨받는 포인터는 큰 끝 바이트 줄이라 b16·b32 로 읽는다.','   원본은 정수만 쓴다. 나눗셈·밀기·넘침은 원본과 비트까지 같게 geo_math.h 에 모았다. */','#ifndef SPAS_GEO_H','#define SPAS_GEO_H','','#include "can_net.h"','#include "geo_math.h"','#include "nv_mem.h"','#include "park_mem.h"','#include "spas_ext.h"','#include "us.h"','#include "us_mem.h"','']
for f in sorted(F):
    h.append('/* ---- %s.c */'%f)
    h+=['%s;%s/* %s */'%(R[g][1],' '*max(1,60-len(R[g][1])),cg.pa(g)) for g in F[f]]; h.append('')
h.append('#endif'); open(OUT+'/geo.h','w',encoding='utf-8',newline='\n').write('\n'.join(h)+'\n')
print({f:(len(gs),sum(len(R[g][2]) for g in gs)) for f,gs in F.items()})
print('표',[hex(x) for x in sorted(rom)])
pickle.dump({g:(r[1],[( 'P' if typ.PA[g][i] else 'V',v[1]) for i,v in enumerate(r[0].args)],r[0].rw,typ.PR[g],fl(g)) for g,r in R.items()},open('sig.pkl','wb'))
# 시험 표: 인자의 자리
T=[]
for g in sorted(R):
    c=be.ALL[g]; a=[]
    if c.par.get('aX') and c.par.get('aD'): a.append('L')
    else:
        if c.par.get('aD'): a.append({1:'B',2:'A'}.get(c.par['aD'],'D'))
        if c.par.get('aX'): a.append('X')
    for k,w in sorted(c.sar): a.append((k-c.f.ret,w))
    T.append((g,a,c.f.ret))
pickle.dump(T,open('tab.pkl','wb'))
