import cg,pickle,fixj
I=pickle.load(open('inst.pkl','rb')); fixj.I=I
for it in range(40):
    n=0; new,ext=pickle.load(open('scope.pkl','rb'))
    for g in list(new)+list(ext):
        for a in cg.fn(I,g)[0]:
            if a not in I: d=fixj.dec(a); print('no',cg.pa(a),d); I[a]=d; n+=1; continue
            t,l=I[a]
            if t.split()[0] in('BRA','LBRA','RTS','RTC','JMP') or a+l in I: continue
            d=fixj.dec(a+l); I[a+l]=d; n+=1
            if d is None: print('해독 못 함',cg.pa(a+l)); raise SystemExit
    if not n: break
pickle.dump(I,open('inst.pkl','wb'))
