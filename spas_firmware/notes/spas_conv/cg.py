# call graph from all.txt: python cg.py depth entry...
import re,sys,csv,pickle,os
import os
A=os.environ.get('SPAS_LST','all.txt')   # Ghidra 리스팅 글 (주소, 명령). README 를 본다
def load():
    if os.path.exists('cg.pkl'): return pickle.load(open('cg.pkl','rb'))
    I={}
    for l in open(A,encoding='utf-8',errors='replace'):
        m=re.match(r'\s*([0-9A-Fa-f]{6}) (\w\w):(\w{4})\s+((?:[0-9a-f]{2} ?)+?)\s{2,}(.*)$',l.rstrip('\n'))
        if m and not m[5].startswith('DATA'): I[int(m[1],16)]=(m[5].strip(),len(m[4].split()))
    pickle.dump(I,open('cg.pkl','wb')); return I
JT={}
B='E:/programming/python/util/spas_firmware/build/'
for f in('ghidra_jump_entries.csv','ghidra_jump_entries_static.csv'):
    for r in csv.DictReader(open(B+f)):
        k=int(r['jmp'],16);v=int(r['target'],16)
        if v not in JT.setdefault(k,[]): JT[k].append(v)
def pa(g): 
    if 0x7F4000<=g<0x7F8000: return 'FD:%04X'%(0x4000+(g&0x3fff))
    if g>=0x7FC000: return 'FF:%04X'%(0xC000+(g&0x3fff))
    return '%02X:%04X'%((g>>14)&0xff,0x8000+(g&0x3fff))
def fn(I,s):
    seen=set();st=[s];calls=[];ram=set()
    while st:
        g=st.pop()
        while g in I and g not in seen:
            seen.add(g);t,n=I[g];op=t.split()[0]
            tg=[int(x,16) for x in re.findall(r'0x(7[0-9a-f]{5})\b',t)]
            m=re.match(r'CALL 0x([0-9a-f]+), 0x([0-9a-f]+)$',t)
            if m: tg=[0x400000|int(m[2],16)<<14|(int(m[1],16)&0x3fff)]
            m=re.match(r'(?:JMP|JSR) 0x([0-9a-f]{4})$',t)
            if m:
                a=int(m[1],16); tg=[0x7FC000|a&0x3fff if a>=0xC000 else 0x7F4000|a&0x3fff if a<0x8000 else g&~0x3fff|a&0x3fff]
            if op=='JMP' and '[D' in t: st+=JT.get(g,[]); calls+=[] if g in JT else ['?JT@%X'%g]; break
            if op in('CALL','JSR','BSR'):
                calls+= tg or [t]
            elif op in('RTS','RTC','RTI'): break
            elif op in('BRA','LBRA','JMP'):
                if tg: st.append(tg[0])
                else: calls.append(t)
                break
            elif tg and re.match(r'(B|LB|DB|TB|IB)',op): st+=tg
            g+=n
    return seen,calls
if __name__=='__main__':
    I=load();d=int(sys.argv[1]);done={}
    def go(g,lv):
        if g in done: print('  '*lv+pa(g)+' *');return
        s,c=fn(I,g);done[g]=len(s)
        print('  '*lv+pa(g)+' n=%d'%len(s)+' '+' '.join(x for x in dict.fromkeys(c) if isinstance(x,str)))
        if lv<d:
            for x in dict.fromkeys(c):
                if isinstance(x,int): go(x,lv+1)
    for a in sys.argv[2:]:
        p,o=a.split(':');go(0x400000|int(p,16)<<14|(int(o,16)&0x3fff),0)
    print(len(done),sum(done.values()))
