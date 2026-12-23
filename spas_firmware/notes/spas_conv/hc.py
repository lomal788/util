# HCS12X 명령 → 문장 (블록마다 기호 실행)
import re,pickle,csv,collections,sys
import cg
from ex import *
sys.setrecursionlimit(20000)
I=pickle.load(open('inst.pkl','rb')); RAW=pickle.load(open('raw.pkl','rb')); cg_I=I
import gap
B=cg.B
JTF={}
for f in('ghidra_jump_entries.csv','ghidra_jump_entries_static.csv'):
    for r in csv.DictReader(open(B+f)): JTF.setdefault(int(r['jmp'],16),{})[int(r['index'])]=int(r['target'],16)
JTF={k:[v[i] for i in sorted(v)] for k,v in JTF.items()}
NAMED={'GPAGE':0x10,'DIRECT':0x11,'RPAGE':0x16,'EPAGE':0x17,'PPAGE':0x30}
def rawb(g): return gap.F[gap.off(g):gap.off(g)+I[g][1]]
def isdir(a):
    r=rawb(a)
    if r[0]==0x18: r=r[1:]
    return len(r)==2 or (len(r)>=2 and r[0]&0xF0==0x40)
def lab(g): return (g>>28<<16)+int(cg.pa(g&0xffffff)[3:],16)
FAR16={}
def target(a,t):
    m=re.search(r'0x(7[0-9a-f]{5})\b',t)
    if m: return int(m[1],16)
    m=re.match(r'CALL 0x([0-9a-f]+), 0x([0-9a-f]+)$',t)
    if m: return 0x400000|int(m[2],16)<<14|(int(m[1],16)&0x3fff)
    m=re.match(r'(?:JMP|JSR) 0x([0-9a-f]{4})$',t)
    if m:
        x=int(m[1],16);return 0x7FC000|x&0x3fff if x>=0xC000 else 0x7F4000|x&0x3fff if x<0x8000 else a&~0x3fff|x&0x3fff
    return None
OPR=re.compile(r"#-?0x[0-9a-f]+|\[[^\]]*\]|(?:-?0x[0-9a-f]+|-?\d+|A|B|D), ?[+-]?(?:IX|IY|SP|PC)[+-]?|-?0x[0-9a-f]+|[A-Z]+")
SHL={('LSRX','RORA','RORB'):('X','>>'),('ASRX','RORA','RORB'):('X','>>s'),('ASLD','ROLX'):('X','<<'),('LSRY','RORA','RORB'):('Y','>>'),('ASLD','ROLY'):('Y','<<'),('ASRA','RORB'):('D','>>s'),('LSRA','RORB'):('D','>>'),('ASLB','ROLA'):('D','<<'),('ASRB','XGDX','RORA','RORB','XGDX'):('BX','>>s'),('LSRB','RORX','RORA'):('XA','>>'),('RORB','RORB'):('B7','<<')}
SH1={'LSRD':('D','>>'),'ASLD':('D','<<'),'LSRB':('B','>>'),'ASLB':('B','<<'),'LSRX':('RX','>>'),'ASLX':('RX','<<'),'ASLY':('RY','<<'),'LSRY':('RY','>>'),'ASRB':('B','>>s'),'ASRX':('RX','>>s'),'ASRY':('RY','>>s')}
class S:
    def __init__(s): s.A=s.B=s.X=s.Y=None; s.sp=0; s.fl=None; s.c=None
    def copy(s): n=S(); n.__dict__.update(s.__dict__); return n
    @property
    def D(s): return cat(s.A,s.B)
    def setD(s,e): s.A=hi(e); s.B=tr(8,e)
class Fn:
    def __init__(f,g,objs=()):
        f.g=g; f.objs=list(objs); f.warn=[]; f.nt=0
        seen,calls=cg.fn(I,g); f.addrs=sorted(seen); f.ret=3
        for a in f.addrs:
            if I[a][0]=='RTS': f.ret=2
        L={g}; succ={}
        for a in f.addrs:
            t,n=I[a]; op=t.split()[0]; tg=target(a,t)
            if op in('RTS','RTC','RTI'): succ[a]=[]
            elif op=='JMP' and '[' in t: succ[a]=list(JTF[a]); L|=set(succ[a])
            elif op in('BRA','LBRA','JMP'): succ[a]=[tg]; L.add(tg)
            elif op in('CALL','JSR','BSR'): succ[a]=[a+n]
            elif tg and re.match(r'(B|LB|DB|TB|IB)',op): succ[a]=[a+n,tg]; L|={a+n,tg}
            else: succ[a]=[a+n]
        bl={};cur=None;pe=True
        for a in f.addrs:
            if a in L or pe: cur=a; bl[cur]=[]
            bl[cur].append(a); sc=succ[a]; pe=not(len(sc)==1 and sc[0]==a+I[a][1])
        f.bl={b:[(a,)+f.parse(a) for a in v] for b,v in bl.items()}
        f.succ={b:list(succ[v[-1]]) for b,v in bl.items()}
        f.neg=[]; f.patt()
        f.flagdup()
        f.thread()
        f.init={}; f.run()
    def parse(f,a):
        t=I[a][0]; op,_,x=t.partition(' '); return op,x
    def preds(f):
        p={b:[] for b in f.bl}
        for b,s in f.succ.items():
            for y in s: p[y].append(b)
        return p
    def patt(f):
        p=f.preds()
        # 자리올림 분기 + INX → 32비트 덧셈
        for b in list(f.bl):
            if b not in f.bl: continue
            last=f.bl[b][-1]
            if last[1] in('BCC','BCS') and len(f.succ[b])==2:
                fall,tg=f.succ[b]
                if last[1]=='BCC' and fall in f.bl and len(f.bl[fall])==1 and p[fall]==[b] and f.succ[fall]==[tg]:
                    o=f.bl[fall][0][1]
                    m={'INX':('X',1),'DEX':('X',-1),'INY':('Y',1),'DEY':('Y',-1),'INCA':('A',1),'DECA':('A',-1)}.get(o)
                    if m:
                        f.bl[b][-1]=(last[0],'CIN',m); f.succ[b]=[tg]; del f.bl[fall]; del f.succ[fall]; p[tg].remove(fall)
        # 되풀이 밀기
        for b in list(f.bl):
            v=f.bl[b]
            if b in f.succ[b] and v[-1][1]=='DBNE':
                body=tuple(x[1] for x in v[:-1]); r=v[-1][2].split(',')[0]
                k=SHL.get(body) or (SH1.get(body[0]) if len(body)==1 else None)
                if k: f.bl[b]=[(v[-1][0],'SHN',k+({'IX':'X','IY':'Y'}.get(r,r),))]; f.succ[b]=[y for y in f.succ[b] if y!=b]
                elif v[:-1] and all(q in('LSRD','ASLD','LSRX','RORA','RORB','ASRA','ROLX','ASLB','LSRB','ASRB','ASRX','ROLA') for q in body): f.warn.append('밀기 %s'%(body,))
        # 0 번 밀기를 건너뛰는 분기는 없는 것과 같다
        p=f.preds()
        for b in list(f.bl):
            if b not in f.bl or f.bl[b][-1][1]!='TBEQ' or len(f.succ[b])!=2: continue
            fall,tg=f.succ[b]; v=f.bl.get(fall)
            if v and v[0][1]=='SHN' and len(v)==1+(len(v)==2 and v[1][1]in('BRA','LBRA')) and p[fall]==[b] and f.succ[fall]==[tg]:
                r=f.bl[b][-1][2].split(',')[0]; k=v[0][2][2]
                if {'IX':'X','IY':'Y'}.get(r,r)==k: f.bl[b][-1:]=[v[0]]; f.succ[b]=[tg]; del f.bl[fall]; del f.succ[fall]; p[tg].remove(fall)
        # COMX COMA COMB, D+1, 자리올림이면 X+1 → 32비트 부호 바꾸기
        for b in list(f.bl):
            if b not in f.bl: continue
            v=f.bl[b]
            if len(v)>=4 and [q[1] for q in v[-4:-1]]==['COMX','COMA','COMB'] and v[-1][1]=='IBNE' and v[-1][2][0]=='D' and len(f.succ[b])==2:
                fall,tg=f.succ[b]; w=f.bl.get(fall)
                if w and w[0][1]=='INX' and p[fall]==[b]:
                    if len(w)==1 and f.succ[fall]==[tg]: f.bl[b]=v[:-4]+[(v[-4][0],'NEG32','')]; f.succ[b]=[tg]; del f.bl[fall]; del f.succ[fall]; p[tg].remove(fall)
                    elif all(q[1] in('INX','BRA','LBRA') for q in w): f.neg.append((b,fall,tg))
                    else: f.neg.append((b,fall,tg))
        # 한 번 밀기 묶음
        for b in f.bl:
            v=f.bl[b]; i=0; o=[]
            while i<len(v):
                for n in(5,3,2):
                    k=SHL.get(tuple(x[1] for x in v[i:i+n]))
                    if k and len(v)>=i+n: o.append((v[i][0],'SH',k)); i+=n; break
                else: o.append(v[i]); i+=1
            f.bl[b]=o
    def flagdup(f):
        """깃발을 앞 블록에서 받는 분기만 있는 블록을 앞마다 하나씩 둔다"""
        n=0
        for b in list(f.bl):
            v=f.bl[b]; p=f.preds()[b]
            if len(p)<2 or not re.match(r'L?B(EQ|NE|CC|CS|HI|LS|GE|LT|GT|LE|PL|MI)$',v[0][1]) or len(v)!=1: continue
            for q in p:
                if len(f.succ[q])==1:
                    if f.bl[q][-1][1] in('BRA','LBRA','JMP'): f.bl[q].pop()
                    f.bl[q]=f.bl[q]+list(v); f.succ[q]=list(f.succ[b])
                else:
                    n+=1; c=b+n*0x10000000; f.bl[c]=list(v); f.succ[c]=list(f.succ[b]); f.succ[q]=[c if y==b else y for y in f.succ[q]]
            del f.bl[b]; del f.succ[b]
    def thread(f):
        """한 줄로 이어진 블록을 합친다"""
        ch=True
        while ch:
            ch=False; p=f.preds()
            for b in list(f.bl):
                if b not in f.bl or len(f.succ[b])!=1: continue
                y=f.succ[b][0]
                if y!=b and y!=f.g and len(p[y])==1:
                    f.bl[b]+=f.bl[y]; f.succ[b]=f.succ[y]; del f.bl[y]; del f.succ[y]; ch=True; break
    # ---- 주소
    def ops(f,x): return [m[0] for m in OPR.finditer(x)]
    def num(f,x): 
        n=int(x,16); return K(16,n)
    def reg(f,st,r): return {'IX':st.X,'IY':st.Y,'D':st.D,'A':st.A,'B':st.B,'SP':('fp',16,st.sp)}[r]
    def setreg(f,st,r,e):
        if r=='SP':
            assert e[0]=='fp',('SP',hex(f.g)); st.sp=e[2]
        elif r=='D': st.setD(e)
        else: setattr(st,{'IX':'X','IY':'Y'}.get(r,r),e)
    def rd(f,w,ad,G=0):
        if ad[0]=='fp' and not f.inobj(ad[2],w): return ('s',w,ad[2])
        return mem(w,G,ad)
    def inobj(f,o,w): return any(l<=o<h for l,h in f.objs)
    def romw(f,v):
        """[n,PC] 이 가리키는 상수 표"""
        F=gap.F; g=(0x7F4000|v&0x3fff) if 0x4000<=v<0x8000 else 0x7FC000|v&0x3fff if v>=0xC000 else f.g&~0x3fff|v&0x3fff
        o=gap.off(g); return F[o]<<8|F[o+1]
    def addr(f,a,o,st):
        if ',' not in o:
            if o in NAMED: n=NAMED[o]
            else: n=int(o,16)
            if isdir(a): n=0x1000|n&0xff
            return K(16,n)
        if o[0]=='[':
            x,r=[q.strip() for q in o[1:-1].split(',')]
            if r=='PC':
                nx=a+I[a][1]; v=(lab(nx)+int(x,16))&0xffff; return f.rd(16,K(16,v)) if v<0x4000 else K(16,f.romw(v))
            b=f.reg(st,r); ad=mk('+',16,b,zx(16,f.reg(st,x)) if x in('A','B','D') else f.num(x))
            return f.rd(16,ad)
        x,r=[q.strip() for q in o.split(',')]
        if r in('IX','IY','SP'):
            if x in('A','B'): return mk('+',16,f.reg(st,r),zx(16,f.reg(st,x)))
            if x=='D': return mk('+',16,f.reg(st,r),st.D)
            return mk('+',16,f.reg(st,r),f.num(x))
        rr=r.strip('+-'); n=f.num(x.lstrip('-'))
        if '-' in r: n=K(16,-n[2])
        b=f.reg(st,rr); nw=mk('+',16,b,n); f.setreg(st,rr,nw)
        return b if r[-1] in'+-' else nw
    def val(f,a,o,w,st,G=0):
        if o[0]=='#': return K(w,int(o[1:],16))
        return f.rd(w,f.addr(a,o,st),G)
    # ---- 부작용
    def tmp(f,e):
        f.nt+=1; v=('v',e[1],'t%X.%d'%(f.cur&0x3fff,f.nt)); f.out.append(['set',v,e]); return v
    def mat(f,st,bad):
        done={}
        def fix(e):
            if e is None or not any(bad(x) for x in walk(e)): return e
            if e not in done: done[e]=f.tmp(e)
            return done[e]
        d=st.D
        if d[0]!='cat' : 
            n=fix(d)
            if n is not d: st.setD(n)
        else:
            if st.A[0]=='hi' and any(bad(x) for x in walk(st.A)): st.A=hi(fix(st.A[2]))
            else: st.A=fix(st.A)
            st.B=fix(st.B)
        for r in 'XY':
            e=getattr(st,r)
            if e[0]=='hi': 
                n=fix(e[2]); setattr(st,r,hi(n))
                if tr(16,e[2])==st.D or st.D==tr(16,n): pass
            else: setattr(st,r,fix(e))
        # 32비트 짝 (X = hi(e), D = lo(e)) 을 잃지 않게: hi 쪽을 temp 로 바꿨으면 D 도 그 temp 로
        for q in('fl','c'):
            t=getattr(st,q)
            if t: setattr(st,q,tuple(fix(x) if isinstance(x,tuple) else x for x in t))
    def store(f,st,w,ad,e,G=0):
        if ad[0]=='fp' and not f.inobj(ad[2],w):
            o=ad[2]; f.mat(st,lambda x:x[0]=='s' and x[2]<o+w//8 and o<x[2]+x[1]//8); f.out.append(['sl',o,w,e])
        else:
            if isk(ad): bad=lambda x:x[0]=='m' and (not isk(x[3]) or x[3][2]<ad[2]+w//8 and ad[2]<x[3][2]+x[1]//8)
            else: bad=lambda x:x[0]=='m' and not(isk(x[3]) and 0x4000<=x[3][2]<0x8000)
            f.mat(st,bad); f.out.append(['st',w,G,ad,e])
    def push(f,st,w,e): st.sp-=w//8; f.store(st,w,('fp',16,st.sp),e)
    # ---- 실행
    def run(f):
        """합류 블록에서 앞 블록의 값이 모두 같은 레지스터는 그 식으로 시작한다"""
        base=(f.nt,list(f.warn)); ban=set()
        for it in range(30):
            f.nt,f.warn=base[0],list(base[1]); f.exec(); ch=False
            for b in f.multi:
                for r in 'ABXY':
                    vs=[getattr(f.fin[p],r) for p in f.pred[b] if p in f.fin]
                    if b==f.g: vs.append(None)
                    me=f.init.get((b,r)); own=f.own(b,r)
                    if me is not None:
                        if any(v!=me for v in vs): ban.add((b,r)); del f.init[b,r]; ch=True
                    elif (b,r) not in ban:
                        w=set(v for v in vs if v!=own)
                        if len(w)==1:
                            e=w.pop()
                            if e is not None and size(e)<8 and not any(x[0]=='v' and x[2][0]=='t' for x in walk(e)): f.init[b,r]=e; ch=True
            if not ch: break
        else: f.warn.append('init 안 멈춤')
    def own(f,b,r):
        l=lab(b)
        return hi(('v',16,'D@%04X'%l)) if r=='A' else tr(8,('v',16,'D@%04X'%l)) if r=='B' else ('v',16,'%s@%04X'%(r,l))
    def exec(f):
        p=f.preds(); f.multi={b for b in f.bl if b==f.g and p[b] or b!=f.g and len(p[b])!=1}
        spin={f.g:0}; done={}; f.code={}; f.term={}; f.fin={}; f.pred=p; f.cid=0
        todo=[f.g]; f.order=sorted(f.bl)
        while todo:
            b=todo.pop()
            if b in done: continue
            if b in f.multi or b==f.g:
                st=S(); st.sp=spin[b]
                if b in f.multi:
                    for r in 'ABXY': setattr(st,r,f.init.get((b,r)) or f.own(b,r))
                else: st.setD(('v',16,'aD')); st.X=('v',16,'aX'); st.Y=('v',16,'aY')
            else: st=f.fin[p[b][0]].copy()
            f.out=[]; f.t=None; f.b=b
            for q in f.bl[b]: f.step(q,st)
            done[b]=1; f.code[b]=f.out; f.fin[b]=st
            if f.t is None: f.t=('go',)
            f.term[b]=f.t
            for y in f.succ[b]:
                if y in spin and spin[y]!=st.sp: f.warn.append('SP %04X %d %d'%(lab(y),spin[y],st.sp))
                spin.setdefault(y,st.sp); todo.append(y)
        f.spin=spin
    def cc(f,c,st):
        l=st.fl
        if c in('CC','CS'):
            q=st.c
            if q is None: f.warn.append('C 모름'); return K(1,0)
            r=f.cbit(q); return r if c=='CS' else mk('not',1,r)
        if l is None: f.warn.append('깃발 모름 %s %04X'%(c,lab(f.cur))); return K(1,0)
        if l[0]=='sub':
            w,a,b=l[1:]
            if c=='EQ': return mk('eq',1,a,b)
            if c=='NE': return mk('ne',1,a,b)
            if c=='HI': return mk('ltu',1,b,a)
            if c=='LS': return mk('leu',1,a,b)
            if c=='GE': return mk('les',1,b,a)
            if c=='LT': return mk('lts',1,a,b)
            if c=='GT': return mk('lts',1,b,a)
            if c=='LE': return mk('les',1,a,b)
            e=mk('-',w,a,b)
            return mk('lts',1,e,K(w,0)) if c=='MI' else mk('les',1,K(w,0),e)
        w,e=l[1:3]; z=K(w,0)
        if l[0]=='add' and c in('GE','LT','GT','LE') and len(l)>3:
            e=mk('+',2*w,sx(2*w,l[3]),sx(2*w,l[4])); z=K(2*w,0); l=('log',)
        if c in('EQ','NE'): return mk('eq' if c=='EQ' else 'ne',1,e,z)
        if c=='MI': return mk('lts',1,e,z)
        if c=='PL': return mk('les',1,z,e)
        if l[0]=='log':
            if c=='GE': return mk('les',1,z,e)
            if c=='LT': return mk('lts',1,e,z)
            if c=='GT': return mk('lts',1,z,e)
            if c=='LE': return mk('les',1,e,z)
            if c in('HI','LS'):
                r=mk('or',1,f.cbit(st.c),mk('eq',1,e,z)) if st.c else None
                if st.c==('k0',): r=mk('eq',1,e,z)
                if r: return r if c=='LS' else mk('not',1,r)
        f.warn.append('조건 %s %s'%(c,l[0])); return K(1,0)
    def cbit(f,q):
        if q[0]=='k0': return K(1,0)
        if q[0]=='sub': return mk('ltu',1,q[2],q[3])
        if q[0]=='add':
            w=q[1]; return mk('ltu',1,mk('+',w,q[2],q[3]),q[3])
        if q[0]=='bit': return mk('ne',1,mk('&',q[1],q[2],K(q[1],1<<q[3])),K(q[1],0))
        f.warn.append('C '+q[0]); return K(1,0)
    def wide(f,st,H,L,c2,sub):
        """H:L 에 c2:b 를 더하거나 뺀다. 자리올림은 st.c. 결과 전체"""
        q=st.c; w=H[1]
        if q and q[0]==('sub' if sub else 'add') and q[1]==w: return mk('-' if sub else '+',2*w,cat(H,q[2]),cat(c2,q[3])),cat(H,q[2]),cat(c2,q[3])
        f.warn.append('이어진 자리올림 %s'%(q and q[0],)); return cat(H,K(w,0)),cat(H,K(w,0)),cat(c2,K(w,0))
    def step(f,q,st):
        a,op,x=q; f.cur=a
        if op=='NEG32': e=mk('neg',32,cat(st.X,st.D)); st.X=hi(e); st.setD(tr(16,e)); st.fl=st.c=None; return
        if op=='CIN':
            r,d=x; w=8 if r=='A' else 16; H=f.reg(st,{'X':'IX','Y':'IY'}.get(r,r))
            if st.c and st.c[0]==('add' if d>0 else 'sub') and st.c[1]==w: e,_,_=f.wide(st,H,None,K(w,0),d<0); H=hi(e)
            else: H=mk('+' if d>0 else '-',w,H,zx(w,f.cbit(st.c)) if st.c else K(w,0)); f.warn.append('CIN %s'%(st.c,))
            f.setreg(st,{'X':'IX','Y':'IY'}.get(r,r),H); st.fl=None; return
        if op in('SH','SHN'):
            r,o=x[:2]; n=K(8,1)
            if r=='XA':
                assert st.D==K(16,0); e=mk('>>',32,cat(st.X,K(16,0)),n); st.X=hi(e); st.setD(tr(16,e)); st.fl=st.c=None; return
            if r=='B7': st.B=mk('<<',8,st.B,K(8,7)); st.fl=st.c=None; return      # 뒤의 ANDB #80 이 남기는 한 비트
            if op=='SHN':
                n=f.reg(st,{'X':'IX','Y':'IY'}.get(x[2],x[2]))
                if isk(n): n=K(8,n[2]&0xff)
                elif n[0]=='zx' and n[2][1]==8 or n[1]==8: n=tr(8,n)
                else: f.warn.append('셀 수 없는 밀기 %s'%(n,))
            e={'BX':lambda:cat(sx(16,st.B),st.X),'X':lambda:cat(st.X,st.D),'Y':lambda:cat(st.Y,st.D),'D':lambda:st.D,'B':lambda:st.B,'RX':lambda:st.X,'RY':lambda:st.Y}[r]()
            e=mk(o,e[1],e,n)
            if r=='BX': st.X=tr(16,e); st.B=tr(8,hi(e))
            elif r in'XY': setattr(st,r,hi(e)); st.setD(tr(16,e))
            elif r=='D': st.setD(e)
            elif r=='B': st.B=e
            else: setattr(st,r[1],e)
            if op=='SHN': f.setreg(st,{'X':'IX','Y':'IY'}.get(x[2],x[2]),K(8 if x[2] in'AB' else 16,0)); st.fl=None
            else: st.fl=None
            st.c=None; return
        G=0
        if op[0]=='G' and op[1:] in('LDAB','LDD','LDX','LDY','LDAA','STAB','STD','STX','STY','STAA'): G=1; op=op[1:]
        o=f.ops(x)
        V=lambda i,w:f.val(a,o[i],w,st,G)
        R=lambda r:f.reg(st,{'X':'IX','Y':'IY'}.get(r,r)); SR=lambda r,e:f.setreg(st,{'X':'IX','Y':'IY'}.get(r,r),e)
        def log(e): st.fl=('log',e[1],e)
        if op in('LDAB','LDAA','LDD','LDX','LDY'):
            e=V(0,8 if op[2]=='A' else 16); SR(op[-1],e); log(e)
        elif op in('STAB','STAA','STD','STX','STY'):
            r=op[-1]; ad=f.addr(a,o[0],st); e=R(r); w=e[1]
            if ad[0]=='fp' and ad[2]<st.sp: log(e); return               # STD -2,SP = D 를 0 과 견준다
            f.store(st,w,ad,e,G)
            if size(e)>1 and e[0]!='fp': SR(r,f.rd(w,ad,G))       # 담아 둔 자리에서 다시 읽는다
            log(R(r))
        elif op in('MOVB','MOVW'):
            w=8 if op=='MOVB' else 16; v=V(0,w); ad=f.addr(a,o[1],st); f.store(st,w,ad,v)
        elif op in('CLRA','CLRB'): SR(op[-1],K(8,0)); log(K(8,0)); st.c=('k0',)
        elif op in('CLRX','CLRY'): SR(op[-1],K(16,0)); log(K(16,0)); st.c=('k0',)
        elif op in('CLR','CLRW'): w=8 if op=='CLR' else 16; f.store(st,w,f.addr(a,o[0],st),K(w,0)); log(K(w,0)); st.c=('k0',)
        elif op in('LEAX','LEAY','LEAS'): SR({'S':'SP'}.get(op[-1],op[-1]),f.addr(a,o[0],st))
        elif op=='INS': st.sp+=1
        elif op=='DES': st.sp-=1
        elif op=='NOP': pass
        elif op in('PSHA','PSHB'): f.push(st,8,R(op[-1]))
        elif op in('PSHD','PSHX','PSHY'):
            e=R(op[-1]); f.push(st,16,e)
        elif op in('PULD','PULX','PULY'): SR(op[-1],f.rd(16,('fp',16,st.sp))); st.sp+=2
        elif op in('TFR','EXG','SEX'):
            r1,r2=x.replace(' ','').split(','); z=lambda r:8 if r in'AB' else 16
            v=f.reg(st,r1)
            if op!='EXG':
                if z(r1)==8 and z(r2)==16: v=sx(16,v)
                elif z(r1)==16 and z(r2)==8: v=tr(8,v)
                elif op=='SEX' and r1=='D': v=hi(sx(32,v))
                f.setreg(st,r2,v)
            else:
                u=f.reg(st,r2)
                if z(r1)==8 and z(r2)==16:
                    if r2=='D': v8=v; st.setD(zx(16,v8)); 
                    else: f.setreg(st,r2,zx(16,v)); f.setreg(st,r1,tr(8,u))
                else: f.setreg(st,r1,u); f.setreg(st,r2,v)
        elif op=='TBA': st.A=st.B; log(st.B)
        elif op=='TAB': st.B=st.A; log(st.B)
        elif op in('XGDX','XGDY'): r=op[-1]; d=st.D; st.setD(R(r)); SR(r,d)
        elif op in('ABX','ABY'): r=op[-1]; SR(r,mk('+',16,R(r),zx(16,st.B)))
        elif op in('ABA','SBA'):
            t='+' if op=='ABA' else '-'; st.c=('add' if t=='+' else 'sub',8,st.A,st.B); st.A=mk(t,8,st.A,st.B); st.fl=None
        elif op in('ADDB','ADDA','SUBB','SUBA','ADDD','SUBD','ADDX','ADDY','SUBX','SUBY'):
            r=op[-1]; w=8 if r in'AB' else 16; b=V(0,w); u=R(r); t='+' if op[:3]=='ADD' else '-'
            e=mk(t,w,u,b); SR(r,e); st.c=('add' if t=='+' else 'sub',w,u,b); st.fl=('sub',w,u,b) if t=='-' else ('add',w,e,u,b)
        elif op in('ADEX','ADEY','ADED','SBEX','SBEY','SBED'):
            r=op[-1]; b=V(0,16); e,p,qq=f.wide(st,R(r),None,b,op[0]=='S'); SR(r,hi(e)); st.fl=('sub',32,p,qq) if op[0]=='S' else ('add',32,e,p,qq); st.c=None
            st.lo=tr(16,e)
        elif op in('CPEX','CPEY','CPED'):
            r=op[-1]; b=V(0,16); e,p,qq=f.wide(st,R(r),None,b,True); st.fl=('sub',32,p,qq); st.c=('sub',32,p,qq)
        elif op in('ADCA','SBCA','SBCB'):
            b=V(0,8); e,p,qq=f.wide(st,R(op[-1]),None,b,op[0]=='S'); SR(op[-1],hi(e)); st.fl=('sub',16,p,qq) if op[0]=='S' else ('add',16,e); st.c=None
        elif op in('ROLA','ROLX','ROLY'):
            r=op[-1]; H=R(r); w=H[1]
            if st.c and st.c[0]=='add' and H==K(8,0): st.setD(mk('+',16,zx(16,st.c[2]),zx(16,st.c[3])))
            elif st.c and st.c[0]=='bit' and st.c[1]!=w: SR(r,mk('|',w,mk('<<',w,H,K(8,1)),zx(w,f.cbit(st.c))))
            elif st.c and st.c[0]=='bit' and st.c[1]==w and st.c[3]==w-1: e=mk('<<',2*w,cat(H,st.c[2]),K(8,1)); SR(r,hi(e))
            else: f.warn.append('ROL %s'%(st.c and st.c[0],))
            st.fl=st.c=None
        elif op in('ASLB','ASLA','ASLD','ASLX','ASLY'):
            r=op[-1]; u=R(r); w=u[1]; e=mk('<<',w,u,K(8,1)); SR(r,e); st.fl=('shift',w,e); st.c=('bit',w,u,w-1)
        elif op in('LSRB','LSRA','LSRD','LSRX','LSRY','ASRA','ASRB','ASRX','ASRY'):
            r=op[-1]; u=R(r); w=u[1]; e=mk('>>' if op[0]=='L' else '>>s',w,u,K(8,1)); SR(r,e); st.fl=('shift',w,e); st.c=('bit',w,u,0)
        elif op in('RORA','RORB','RORX'):
            r=op[-1]; u=R(r); w=u[1]
            if st.c is None: f.warn.append('ROR C 모름'); 
            e=mk('|',w,mk('>>',w,u,K(8,1)),mk('<<',w,zx(w,f.cbit(st.c)) if st.c else K(w,0),K(8,w-1))); f.warn.append('ROR'); SR(r,e); st.fl=('shift',w,e); st.c=('bit',w,u,0)
        elif op in('ANDB','ANDA','ORAB','ORAA','EORB','EORA','ANDX','ANDY','ORX','ORY','EORX','EORY'):
            r=op[-1]; w=8 if r in'AB' else 16; t={'AN':'&','OR':'|','EO':'^'}[op[:2]]; e=mk(t,w,R(r),V(0,w)); SR(r,e); log(e)
        elif op in('BITA','BITB'): e=mk('&',8,R(op[-1]),V(0,8)); log(e)
        elif op in('COMA','COMB','COMX','COMY','NEGA','NEGB','NEGX','NEGY'):
            r=op[-1]; u=R(r); e=mk('~' if op[0]=='C' else 'neg',u[1],u); SR(r,e); log(e) if op[0]=='C' else None
            if op[0]=='N': st.fl=('sub',u[1],K(u[1],0),u)
            st.c=('sub',u[1],K(u[1],0),u) if op[0]=='N' else None
        elif op in('INCB','DECB','INCA','DECA','INX','INY','DEX','DEY'):
            r=op[-1]; u=R(r); e=mk('+' if op[0]=='I' else '-',u[1],u,K(u[1],1)); SR(r,e); st.fl=('sub',u[1],u,K(u[1],1)) if op[0]=='D' else ('add',u[1],e,u,K(u[1],1))
        elif op in('INC','DEC','INCW','DECW','ASL','LSR','ASLW','LSRW','NEG','NEGW','COM','COMW'):
            w=16 if op[-1]=='W' else 8; ad=f.addr(a,o[0],st); v=f.rd(w,ad); b=op[:3]
            e=mk('neg',w,v) if b=='NEG' else mk('~',w,v) if b=='COM' else mk({'INC':'+','DEC':'-','ASL':'<<','LSR':'>>'}[b],w,v,K(8 if b in('ASL','LSR') else w,1))
            v=f.tmp(v) if b in('INC','DEC') else v
            if b in('INC','DEC'): e=mk('+' if b=='INC' else '-',w,v,K(w,1))
            f.store(st,w,ad,e); st.fl=('log',w,f.rd(w,ad)) if b not in('INC','DEC') else ('sub',w,v,K(w,1)) if b=='DEC' else ('add',w,f.rd(w,ad),v,K(w,1)); 
            if b in('ASL','LSR','NEG','COM'): st.c=None
        elif op in('BSET','BCLR'):
            ad=f.addr(a,o[0],st); mk_=int(re.findall(r'0x([0-9a-f]+)$',x)[0],16); v=f.rd(8,ad)
            f.store(st,8,ad,mk('|' if op=='BSET' else '&',8,v,K(8,mk_ if op=='BSET' else ~mk_))); log(f.rd(8,ad))
        elif op=='MUL': st.setD(mk('*',16,zx(16,st.A),zx(16,st.B))); st.c=None
        elif op in('EMUL','EMULS'):
            z=zx if op=='EMUL' else sx; e=mk('*',32,z(32,st.D),z(32,st.Y)); st.Y=hi(e); st.setD(tr(16,e)); st.c=None; st.fl=('log',32,e)
        elif op in('IDIV','IDIVS'):
            d,v=st.D,st.X; q='u' if op=='IDIV' else 's'; st.setD(('%'+q,16,d,v)); st.X=('/'+q,16,d,v); st.fl=None; st.c=None
        elif op=='EDIV':
            n=cat(st.Y,st.D); v=st.X; st.setD(('%e',16,n,v)); st.Y=('/e',16,n,v); st.fl=None; st.c=None
        elif op in('CMPA','CMPB','CPD','CPX','CPY'):
            r=op[-1]; u=R(r); b=V(0,u[1]); st.fl=('sub',u[1],u,b); st.c=('sub',u[1],u,b)
        elif op=='TST': log(V(0,8)); st.c=('k0',)
        elif op in('TSTA','TSTB','TSTX','TSTY','TSTD'): log(R(op[-1])); st.c=('k0',)
        elif op in('BRSET','BRCLR'):
            ad=f.addr(a,o[0],st); m=int(re.findall(r'0x([0-9a-f]+)',x)[-2],16); v=f.rd(8,ad)
            c=mk('eq',1,mk('&',8,v,K(8,m)),K(8,m if op=='BRSET' else 0))
            if op=='BRSET' and m&(m-1)==0: c=mk('ne',1,mk('&',8,v,K(8,m)),K(8,0))
            f.t=('if',c)
        elif op in('DBEQ','DBNE','IBEQ','IBNE','TBEQ','TBNE'):
            r=x.split(',')[0]; u=f.reg(st,r); w=u[1]
            if op[0]!='T': u=mk('+' if op[0]=='I' else '-',w,u,K(w,1)); f.setreg(st,r,u)
            f.t=('if',mk('eq' if op.endswith('EQ') else 'ne',1,u,K(w,0)))
        elif op in('CALL','JSR','BSR'): f.call(a,target(a,I[a][0]),st)
        elif op in('RTC','RTS'):
            f.t=('ret',)
            if st.sp!=0: f.warn.append('끝 SP %d'%st.sp)
        elif op in('BRA','LBRA'): pass
        elif op=='JMP':
            if '[' in x:
                d=st.D; assert d[0]=='<<' and d[3]==K(8,1),(hex(a),d); f.t=('sw',d[2])
        elif op=='BGND': f.out.append(['bg',a])
        elif op in('SEI','CLI'): f.out.append([op.lower()])
        elif re.match(r'L?B(EQ|NE|CC|CS|HI|LS|GE|LT|GT|LE|PL|MI)$',op): f.t=('if',f.cc(op[-2:],st))
        else: f.warn.append('모르는 명령 '+op+' '+x)
    def call(f,a,g,st):
        n=lab(g) if 0x7F4000<=g<0x7F8000 else None
        XD=lambda:cat(st.X,st.D)
        def setXD(e): st.X=hi(e); st.setD(tr(16,e))
        def YL(ad=None):
            y=st.Y if ad is None else ad
            return cat(f.rd(16,y),f.rd(16,mk('+',16,y,K(16,2))))
        st.fl=None; c0=st.c; st.c=None
        def SYL(e):
            y=st.Y
            f.store(st,16,mk('+',16,y,K(16,2)),tr(16,e)); f.store(st,16,y,hi(e))
        if n==0x4ED4: setXD(('ldiv',32,XD(),YL()))
        elif n==0x4EC6: setXD(('ldivu',32,XD(),YL()))
        elif n==0x4ECD: setXD(('lmodu',32,XD(),YL()))
        elif n==0x5015: setXD(mk('*',32,XD(),YL()))
        elif n==0x4C4D: e=('*',32,zx(32,st.D),sx(32,st.Y)); st.Y=hi(e); st.setD(tr(16,e))
        elif n==0x4C4F: e=('*',32,sx(32,st.D),zx(32,st.Y)); st.Y=hi(e); st.setD(tr(16,e))
        elif n==0x4FD1: e=mk('*',32,XD(),YL()); e=f.tmp(e); SYL(e); setXD(e)
        elif n==0x4FB5: e=f.tmp(('ldiv',32,YL(),XD())); SYL(e)
        elif n==0x4FBC: e=f.tmp(('ldivu',32,YL(),XD())); SYL(e)
        elif n==0x5004: e=f.tmp(mk('-',32,YL(),XD())); SYL(e); st.setD(hi(e)); 
        elif n==0x502E: setXD(mk('neg',32,XD()))
        elif n==0x5037: e=XD(); st.fl=('log',32,e)
        elif n==0x503F: st.fl=('log',32,YL())
        elif n==0x4BC7: st.setD(('sqrt',16,XD())); st.X=('v',16,'?'); st.Y=('v',16,'?')
        elif n is not None and n!=0x41A6: f.warn.append('FD:%04X'%n)
        else:
            f.mat(st,lambda x:x[0]=='m')
            f.cid+=1; i='r%X'%(a&0x3fff)
            f.out.append(['call',i,g,st.D,st.X,st.Y,st.sp])
            st.setD(('v',16,i+'D')); st.X=('v',16,i+'X'); st.Y=('v',16,i+'Y')
if __name__=='__main__':
    import cov
    cov.I=I; s,_=cov.scope(cov.P1+cov.P2); C=collections.Counter(); ex=collections.defaultdict(list)
    FF={}
    for g in sorted(s):
        try: f=Fn(g)
        except Exception as e:
            C['예외 '+repr(e)[:60]]+=1; ex['예외 '+repr(e)[:60]].append(cg.pa(g)); continue
        FF[g]=f
        for w in f.warn: C[w]+=1; ex[w].append(cg.pa(g))
    print(len(FF)); 
    for k,v in C.most_common(60): print(v,k,ex[k][:6])
