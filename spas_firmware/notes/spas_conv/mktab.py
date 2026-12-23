# 저장소 시험이 쓰는 함수 표 만들기: thunk.inc → test/test_vs_emu/geo_tab.inc. 흔든 입력에서 C 지역 배열 밖을 건드린 적이 있는 함수는 모은 입력만 견준다
import re,glob
s=open('thunk.inc',encoding='utf-8').read(); d={}
for f in glob.glob('r_flat.*.txt'):
    for l in open(f,encoding='utf-8',errors='replace'):
        m=re.match(r'[OX] (\S+) .*배열밖 (\d+)',l)
        if m: d[m[1]]=d.get(m[1],0)+int(m[2])
bad={k for k in d if d[k]}; print(len(d),len(bad),' '.join(sorted(bad)))
i=s.index('static const struct'); th=s[:i]; tb=s[i:]
th=th.replace('(ctx *c)','(gc_ctx *c)'); th=re.sub(r'\bt(\d+)\(',r'gc_t\1(',th); th=th.replace('(void)c; ','')
th=re.sub(r'\bP\(','GP(',th); th=re.sub(r'\bS([BWL])\((\d+)\)',r'GS\1(\2)',th)
th='\n'.join(l.replace('{ ','{ (void)c; ',1) if l.startswith('static void gc_t') and 'c->' not in l and 'GS' not in l else l for l in th.split('\n'))
def row(m):
    g=int(m[1],16); pg=g>>14&0xFF; pa='%02X:%04X'%(pg,(g&0x3FFF)|(0x4000 if pg==0xFD else 0x8000))
    return '{ 0x%06X, %s, %s, %s, %d, %s, gc_t%s },'%(g,m[2],m[3],m[4],int(pa in bad),m[5],m[6])
tb=re.sub(r'\{ (0x[0-9A-F]+), (\d+), (\d+), (\d+), ("[^"]*"), t(\d+) \},',row,tb)
tb=tb.replace('uint8_t ret, rw, rp;','uint8_t ret, rw, rp, only;').replace('(*fn)(ctx *); } fn[]','(*fn)(gc_ctx *); } gc_fn[]').replace('FN_N','GC_FN')
h='''/* 탐지·조향 함수 %d개를 원본 주소로 부르는 표 (notes/spas_conv/mktab.py 가 만든다. geo_cases.inc 가 쓴다)
 * 인자 자리: GSB/GSW/GSL = 스택, c->d = D, c->x = X. GP = 원본 주소를 C 포인터로.
 * 표: 원본 주소, 돌아가는 주소의 크기, 반환 비트 수, 포인터 반환, 모은 입력만, 인자, 부르기 */
'''%len(re.findall('gc_t\\d+ },',tb))
th=re.sub(r'\n\{ [^\n]*','',th)
open('E:/programming/python/util/spas_firmware/test/test_vs_emu/geo_tab.inc','w',encoding='utf-8',newline='\n').write(h+th+tb)
