import cg,pickle,cov,gap,collections
I=pickle.load(open('inst.pkl','rb')); cov.I=I
F=gap.F; off=gap.off
def s8(b): return b-256 if b>127 else b
def dec(g):
    o=off(g); b=F[o]
    r8=lambda: '0x%x'%(g+2+s8(F[o+1]))
    ex=lambda: '0x%x'%(F[o+1]<<8|F[o+2])
    if b==0x06: return 'JMP '+ex(),3
    if b in(0x20,0x26,0x27,0x25,0x24,0x2c,0x2d,0x2e,0x2f): return {0x20:'BRA',0x26:'BNE',0x27:'BEQ',0x25:'BCS',0x24:'BCC',0x2c:'BGE',0x2d:'BLT',0x2e:'BGT',0x2f:'BLE'}[b]+' '+r8(),2
    if b==0x4a: return 'CALL %s, 0x%x'%(ex(),F[o+3]),4
    if b==0x3d: return 'RTS',1
    if b==0x0a: return 'RTC',1
    if b==0xA7: return 'NOP',1
    if b==0x37: return 'PSHB',1
    if b==0x3b: return 'PSHD',1
    if b in(0xc1,0xc6,0x86): return {0xc1:'CMPB',0xc6:'LDAB',0x86:'LDAA'}[b]+' #0x%x'%F[o+1],2
    if b in(0xcc,0xce,0xcd,0xc3,0x8c): return {0xcc:'LDD',0xce:'LDX',0xcd:'LDY',0xc3:'ADDD',0x8c:'CPD'}[b]+' #'+ex(),3
    T={0xe6:'LDAB',0xec:'LDD',0xee:'LDX',0xed:'LDY',0x6b:'STAB',0x6c:'STD',0x6d:'STY',0x6e:'STX',0x69:'CLR',0xe3:'ADDD',0xa3:'SUBD',0xac:'CPD',0xe1:'CMPB',0x1b:'LEAS',0x19:'LEAY',0x1a:'LEAX',0x62:'INC',0xeb:'ADDB'}
    if b in T: n,x=gap.idx(g+1); return T[b]+' '+x,1+n
    T={0xf6:'LDAB',0xfc:'LDD',0xfe:'LDX',0xfd:'LDY',0x7b:'STAB',0x7c:'STD',0x7d:'STY',0x7e:'STX',0x79:'CLR',0xf3:'ADDD',0xb3:'SUBD',0xbc:'CPD',0xf7:'TST'}
    if b in T: return T[b]+' '+ex(),3
    T={0x87:'CLRA',0xc7:'CLRB',0x59:'ASLD',0x49:'LSRD',0x53:'DECB',0x52:'INCB',0x12:'MUL',0x13:'EMUL'}
    if b in T: return T[b],1
    if b==0xb7: 
        p=F[o+1]; t={0x4d:'SEX D, IX',0x45:'TFR D, IX',0x46:'TFR D, IY',0x54:'TFR IX, D',0x64:'TFR IY, D',0x65:'TFR IY, IX',0x56:'TFR IX, IY',0x14:'SEX B, D',0x16:'SEX B, IY'}.get(p)
        if t: return t,2
    if b==0x04:
        p=F[o+1]; n={0:'DBEQ',2:'DBNE',4:'TBEQ',6:'TBNE',8:'IBEQ',10:'IBNE'}[p>>4&14]; r={0:'A',1:'B',4:'D',5:'IX',6:'IY'}[p&7]
        return '%s %s, 0x%x'%(n,r,g+3+(F[o+2]-(256 if p&16 else 0))),3
    if b==0x18:
        d=gap.dec(g)
        if d: return d
        c=F[o+1]
        if c==0x13 : return 'EMULS',2
        if 0x20<=c<=0x2f: 
            v=F[o+2]<<8|F[o+3]; v-=65536 if v&0x8000 else 0
            return {0x20:'LBRA',0x22:'LBHI',0x23:'LBLS',0x24:'LBCC',0x25:'LBCS',0x26:'LBNE',0x27:'LBEQ',0x2c:'LBGE',0x2d:'LBLT',0x2e:'LBGT',0x2f:'LBLE'}[c]+' 0x%x'%(g+4+v),4
        T={0x82:('SBEX',2),0x89:('ADEX',2),0xa2:('SBEX',0),0xb2:('SBEX',1),0xe2:('SBEX',0),0xb9:('ADEX',1),0xe9:('ADEX',0)}
    return None
if __name__=='__main__':
    for it in range(40):
        s,_=cov.scope(cov.P1+cov.P2); n=0;bad=[]
        for g,(b,c) in s.items():
            for a in b:
                t,l=I[a]
                if t.split()[0] in('BRA','LBRA','RTS','RTC','JMP','RTI') or a+l in I: continue
                d=dec(a+l)
                if d: I[a+l]=d;n+=1
                else: bad.append((cg.pa(a+l),t,F[off(a+l):off(a+l)+8].hex(' ')))
        if not n: break
    print(it,bad); pickle.dump(I,open('inst.pkl','wb'))
    # 해독기 대조
    ok=ng=0;ex=[]
    for a,(t,l) in I.items():
        if a<0x780000: continue
        try: d=dec(a)
        except Exception: d=None
        if d is None: continue
        if (d[0].replace(' ','')==t.replace(' ','') or t.startswith(('MOV','LEA')) ) and d[1]==l: ok+=1
        else: ng+=1; ex.append((cg.pa(a),t,d))
    print('대조',ok,ng,ex[:15])
    print(len(s),sum(len(x[0]) for x in s.values()))
