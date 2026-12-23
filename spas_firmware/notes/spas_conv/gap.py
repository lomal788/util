# fill MOVB/MOVW gaps in cg.pkl
import cg,pickle
F=open('E:/programming/python/util/spas_firmware/org/P-Flash.bin','rb').read()
def off(g): pg=(g>>14)&0xff; return (pg-0xE0 if pg<0xE8 else pg-0xF0+8)*0x4000+(g&0x3fff)
def rd(g,n): o=off(g); return F[o:o+n]
R=['IX','IY','SP','PC']
def idx(g):
    b=rd(g,1)[0]
    if b&0xE7 in(0xE0,0xE1): v=rd(g+1,1)[0]-(256 if b&1 else 0); return 2,'%s0x%x, %s'%('-' if v<0 else '',abs(v),R[b>>3&3])
    if b&0xE7==0xE2: v=int.from_bytes(rd(g+1,2),'big'); return 3,'0x%x, %s'%(v,R[b>>3&3])
    if b&0xE7==0xE3: v=int.from_bytes(rd(g+1,2),'big'); return 3,'[0x%x, %s]'%(v,R[b>>3&3])
    if b&0xE7 in(0xE4,0xE5,0xE6): return 1,'%s, %s'%('ABD'[b&3],R[b>>3&3])
    if b&0xE7==0xE7: return 1,'[D, %s]'%R[b>>3&3]
    if not b&0x20: v=b&0x1f; v-=32 if v&16 else 0; return 1,'%s0x%x, %s'%('-' if v<0 else '',abs(v),R[b>>6])
    n=b&0xf; n=n-16 if n&8 else n+1; r=R[b>>6]; return 1,'%s%d, %s%s'%('' ,abs(n),('' if b&0x10 else ('-' if n<0 else '+'))+r,('-' if n<0 else '+') if b&0x10 else '')
def dec(g):
    a=rd(g,2)
    if a[0]!=0x18 or a[1] not in(0,1,2,3,4,5,8,9,10,11,12,13): return None
    w=2 if a[1]<8 else 1; k=a[1]&7; p=g+2; nm='MOVW' if w==2 else 'MOVB'
    im=lambda p:(w,'#0x%x'%int.from_bytes(rd(p,w),'big')); ex=lambda p:(2,'0x%x'%int.from_bytes(rd(p,2),'big'))
    if k in(0,1): n,d=idx(p);p+=n; n,s=(im if k==0 else ex)(p);p+=n
    elif k==2: n,s=idx(p);p+=n;n,d=idx(p);p+=n
    elif k==5: n,s=idx(p);p+=n;n,d=ex(p);p+=n
    else: n,s=(im if k==3 else ex)(p);p+=n;n,d=ex(p);p+=n
    return '%s %s, %s'%(nm,s,d),p-g
if __name__=='__main__':
    I=cg.load();n=0;bad=0
    for g in sorted(I):
        t,l=I[g];
        if t.startswith(('BRA','LBRA','RT','JMP')): continue
        q=g+l
        while q not in I and q&0x3fff:
            try: r=dec(q)
            except IndexError: r=None
            if not r: bad+=1; break
            I[q]=r;n+=1;q+=r[1]
    # verify decoder against known
    ok=ng=0
    for g,(t,l) in list(I.items()):
        if t.startswith(('MOVB','MOVW')):
            r=dec(g)
            if r and r[1]==l: ok+=1
            else: ng+=1
    print('added',n,'stuck',bad,'check',ok,ng)
    pickle.dump(I,open('cg.pkl','wb'))
