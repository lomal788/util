import be,opt,pr,cs,typ,cg,hc,pickle,collections,sys,time,re
from be import *
from ex import *
sys.setrecursionlimit(20000)
def foreign():
    k=lambda a:{8:'kb(0x%04X)'%a,16:'kw(0x%04X)'%a}
    F={}
    for a,w in ((0x3402,8),(0x3404,8),(0x3405,8),(0xAC61,16),(0xAC63,8),(0xBB59,16),(0xBB60,8)): F[a]=(w,k(a)[w],'u')
    F[0x11F6]=(16,'n16(NV_BASEP)','u'); F[0x15AA]=(8,'ub(0x15AA)','u')
    import csv
    for r in csv.DictReader(open('E:/programming/python/util/spas_firmware/config/ram_map.csv',encoding='utf-8')):
        if r['c_name'].startswith('can_net.') and r['kind'] in'us': F[int(r['addr'],16)]=(8*int(r['size']),r['c_name'],r['kind'])
    return F
def make1():
    new,ext=pickle.load(open('scope.pkl','rb')); new=list(new)
    new+=[g for g in ext if g not in be.EXT]
    st=list(new)
    while st:                                     # 이미 있는 것 대신 만드는 함수의 하위 함수
        for y in cg.fn(hc.I,st.pop())[1]:
            if isinstance(y,int) and y not in new and y not in be.EXT and not 0x7F4000<=y<0x7F8000: new.append(y); st.append(y); print('더함',cg.pa(y))
    be.load(new); be.fix(ENTRY); pr.FOR.update(foreign())
    # 틀 자리: 부르는 함수들의 틀 뒤
    calls={g:{q[2] for b in c.code for q in c.code[b] if q[0]=='call' and q[2] in be.ALL} for g,c in be.ALL.items()}
    size={g:(c.objs[-1][1]-c.objs[0][0]+1)//2*2 if c.objs else 0 for g,c in be.ALL.items()}
    base={g:0x10 for g in new}; ch=True; n=0
    while ch:
        ch=False; n+=1; assert n<200
        for g in new:
            for y in calls[g]:
                if base[y]<base[g]+size[g]: base[y]=base[g]+size[g]; ch=True
    R={};W=collections.defaultdict(list)
    FS={}
    for g in sorted(new):
        try: FS[g]=opt.F(be.ALL[g]); cs.inline_calls(FS[g])
        except Exception as e:
            W['예외 '+repr(e)[:90]].append(cg.pa(g))
            if '-v' in sys.argv: raise
    typ.infer(FS)
    # 고정 자리는 주소를 저장하는 함수만 쓴다
    for g in new:
        if g not in typ.LEAK: size[g]=0
    base={g:0x10 for g in new}; ch=True; n=0
    while ch:
        ch=False
        for g in new:
            for y in calls[g]:
                if base[y]<base[g]+size[g]: base[y]=base[g]+size[g]; ch=True
    for g in sorted(FS):
        f=FS[g]
        try: R[g]=(f,)+cs.func(f,base[g])
        except Exception as e:
            W['예외 '+repr(e)[:90]].append(cg.pa(g))
            if '-v' in sys.argv: raise
            continue
        for w in f.warn: W[w].append(cg.pa(g))
        if R[g][4].irr: W['기약 아님'].append(cg.pa(g))
    return R,W,base,size,calls
def make():
    """주소를 담아 두는 지역 변수가 배열 안에 들어가 있으면 배열을 거기서 자르고 다시 한다"""
    import os
    if os.path.exists('cut.pkl'): be.CUT.update(pickle.load(open('cut.pkl','rb')))
    for it in range(6):
        r=make1(); n=0
        for g,x in r[0].items():
            if g in be.NOCUT: continue
            f=x[0]; rdd={y[3][2] for b,q in f.stm() for e in f.rds(q) for y in walk(e) if y[0]=='m' and y[3][0]=='fp' and y[1]==16}
            for b,q in f.stm():
                if q[0]=='st' and q[1]==16 and q[2][0]=='fp' and q[2][2] in rdd and any(y[0]=='v' and y in typ.PV[g] or y[0]=='call' and typ.PR.get(y[2]) for y in typ.flat(q[3])):
                    c=be.CUT.setdefault(g,set())
                    if q[2][2] not in c: c.add(q[2][2]); n+=1
        print('자름',n,{cg.pa(g):sorted(v) for g,v in be.CUT.items()})
        if not n: pickle.dump(be.CUT,open('cut.pkl','wb')); return r
    return r
if __name__=='__main__':
    t=time.time(); R,W,base,size,calls=make()
    for k,v in W.items(): print(k,len(v),v[:8])
    print('%.1f초'%(time.time()-t),len(R),'틀 끝 %X'%max(base[g]+size[g] for g in base))
    tx={g:'\n'.join(r[2]) for g,r in R.items()}; print('새는 함수',[cg.pa(g) for g in sorted(typ.LEAK)]); print('줄',sum(x.count('\n')+1 for x in tx.values()),'goto',sum(x.count('goto ') for x in tx.values()))
    pickle.dump(tx,open('tx.pkl','wb'))
    for a in sys.argv[1:]:
        if a!='-v': print(tx[GA(a)])
