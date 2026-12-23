# 함수마다 C 에서 견주는 상수를 뽑아 시험의 경계값으로 (geo_val.inc). python mkval.py
import re,glob
R='E:/programming/python/util/spas_firmware/'; K={}
for f in glob.glob(R+'lib/spas_core/*.c'):
    if not re.search(r'(pd|st|geo)_\w+\.c$',f): continue
    s=open(f,encoding='utf-8').read()
    for m in re.finditer(r'^[\w \*]*\b([a-z]\d_[0-9a-f]{4})\([^\n;]*\)\n\{(.*?)^\}',s,re.M|re.S):
        v=[]
        for x in re.findall(r'(?:<=|>=|==|!=|<|>) (-?(?:0x[0-9A-F]+|\d+))\b',m[2]):
            n=int(x,0)
            if (n<-2 or n>2) and -0x8000<=n<=0xFFFF and n&0xFFFF not in v: v.append(n&0xFFFF)
        K[m[1]]=v[:80]
t=open(R+'test/test_vs_emu/geo_tab.inc',encoding='utf-8').read(); o=[]; ix=[]
for g in re.findall(r'^\{ (0x[0-9A-F]{6}), ',t,re.M):
    g=int(g,16); p=g>>14&0xFF; n='%s%x_%04x'%('ef'[p>=0xF0],p&15,(g&0x3FFF)|(0x4000 if p==0xFD else 0x8000)); v=K.get(n,[]); ix.append(len(o)); o+=[len(v)]+v
def wrap(a): return '\n'.join('\t'+' '.join('%d,'%x for x in a[i:i+24]) for i in range(0,len(a),24))
open(R+'test/test_vs_emu/geo_val.inc','w',encoding='utf-8',newline='\n').write('/* 함수마다 견주는 상수 (개수, 값…). geo_tab.inc 와 같은 차례. notes/spas_conv/mkval.py 가 만든다 */\nstatic const uint16_t gc_k[] = {\n%s\n};\nstatic const uint16_t gc_ki[GC_FN] = {\n%s\n};\n'%(wrap(o),wrap(ix)))
print(len(ix),len(o))
