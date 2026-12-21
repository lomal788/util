"""Lower the frozen CPU12X listing to calls, branches and fixed-width C arithmetic.
No ROM reads. Regenerate with python -B lower_choices.py.
"""
from collections import defaultdict
from pathlib import Path
def read():
    rows={}
    for name in ('flow','choices'):
        for line in Path(__file__).with_name(name+'.s12').read_text().splitlines():
            token,_,comment=line.partition('#')
            parts=token.split()
            if not parts:continue
            if parts[0]=='@':
                _,bank,start,tag=parts
                continue
            pc=int(comment,16)
            if tag.startswith(('config_','cluster_')) or tag in ('ref_passed','ref_transition','ref_cycle') or tag=='seed_anchor' and pc>=0x9e4c or tag=='circle_anchor' and pc>=0xa0f1 or tag=='zero_geometry' and pc>=0xb6e2:continue
            if bank=='f1' and (tag in 'zero_geometry seed_anchor seed_heading slope circle_anchor tangent line_coeff intersect bisector distance_guard equal_radius paired_radius'.split() or tag=='fit_dispatch' and 0xb291<=pc<0xb397 or name=='choices') or bank in ('e7','e6','f5','f7','f9') and name=='choices':
                if pc==0x9cd0 and bank=="f9":tag="curve_atan"
                if tag=="equal_radius" and pc>=0xbe61:tag="paired_radius"
                rows[(bank,pc)]=tag,parts[0],[int(a,16) for a in parts[1:]]
    return rows
rows=read()
groups=defaultdict(list)
for (bank,pc),(tag,op,a) in rows.items():
    groups[tag].append((pc,op,a))
entry={(int(pg,16),pc):name for (pg,pc),(name,op,a) in rows.items() if groups[name][0][0]==pc}
def ix(a):
    b=a.pop(0)
    if b<192:
        if b in (49,113):return 'advance2(&'+('X' if b==49 else 'Y')+')'
        assert not b&32
        return 'XYS'[b>>6]+'%+d'%((b&15)-(b&16))
    if b==246:return 'S+D'
    if b==226:return 'X+%d'%a.pop(0)
    if b==237:return 'Y+B'
    if b==229:return 'X+B'
    if b==225:return 'X%+d'%(a.pop(0)-256)
    if b==230:return 'X+D'
    if b==235:return 'W(Y+%d)'%a.pop(0)
    if b==238:return 'Y+D'
    assert b in (224,232,234,240,241,243),hex(b)
    addr='XYS'[(b>>3)&3]+'%+d'%(a.pop(0)-(256 if b==241 else 0))
    return 'W('+addr+')' if b==243 else addr
cond={'beq':'Z','bne':'!Z','bhs':'!C','blo':'C','bhi':'!C && !Z','bls':'C || Z',
      'bpl':'!N','bmi':'N','bge':'!N','blt':'N','bgt':'!N && !Z','ble':'N || Z'}
ops={'rtc':'return;', 'clra':'A8(0);','clrb':'B8(0);','clrx':'LD(X,0);','clry':'LD(Y,0);',
 'inx':'++X;', 'iny':'++Y;', 'dey':'--Y; NZ(Y);','decb':'B8(B-1);','incb':'B8(B+1);','tsta':'NZ8(A);',
 'coma':'D^=0xff00;', 'comb':'D^=255;', 'comx':'X^=65535;', 'negy':'LD(Y,-Y);',
 'mul':'D=(U16)(A*B);', 'emul':'prod(r,0);','emuls':'prod(r,1);',
 'pshb':'M(--S)=B;', 'puly':'Y=W(S); S+=2;',
 'lsrd':'RIGHT(D,0);','lsld':'LEFT(D,0);','lsry':'RIGHT(Y,0);','lsrx':'RIGHT(X,0);',
 'rolx':'LEFT(X,C);','rorx':'RIGHT(X,C);','asra':'RA(A>>7);','rora':'RA(C);','rorb':'RB(C);','lsrb':'RB(0);',
 'marker':'FAIL();', 'targets':'','jmp.dpc':'switch(D){'+''.join('case %d: goto L%04x; '%(2*i,t) for i,t in enumerate(rows['e7',0x9f57][2]))+'default: FAIL();}'}
def lower(pc,op,args):
    a=args[:];k,_,s=op.partition('.')
    if op in ops:return ops[op]
    v=a[0] if a else None
    if op=='call':
        if v in (0xa398,0xa3d1,0xa4ad) and a[1]==247:
            return 'D=(U16)'+{0xa398:'qsin(r->rom,D)',0xa3d1:'qcos(r->rom,D)',0xa4ad:'flow_atan(r->rom,s16(D))'}[v]+';'
        fn=entry[a[1],v]
        return 'CALL('+fn+');'
    if op=='jsr':return 'library(r,0x%04x); if(r->error)return;'%v
    if op=='tfr':return {86:'Y=X;',1:'D=(U16)(A*257);',4:'D=(U16)(int8_t)A;',20:'D=(U16)(int8_t)B;',69:'X=D;',70:'Y=D;',77:'X=(D&32768)?65535:0;',84:'D=X;',100:'D=Y;',101:'X=Y;',116:'D=S;',150:'Y=B;',197:'{ U16 swap=D; D=X; X=swap; }'}[v]
    if op in ('bra','jmp'):return 'goto L%04x;'%v
    if op.lstrip('l') in cond:return 'if('+cond[op.lstrip('l')]+')goto L%04x;'%v
    if k in ('ibne','dbne','dbeq','tbeq','tbne'):
        reg=s.upper()
        inc='' if k[0]=='t' else 'B8(B+1); ' if k[0]=='i' and reg=='B' else 'B8(B-1); ' if reg=='B' else ('++' if k[0]=='i' else '--')+reg+'; '
        return inc+'if('+('!' if k.endswith('eq') else '')+reg+')goto L%04x;'%v
    if k.startswith('psh'):return 'S-=2; PUT(S,'+k[-1].upper()+');'
    if k.startswith('lea'):return k[-1].upper()+'=(U16)('+ix(a)+');'
    if k.startswith('mov'):
        src=ix(a) if s[0]=='x' else '0x%x'%a.pop(0) if s=='ee' else None
        dst=ix(a) if s[1]=='x' else '0x%x'%a.pop(0)
        if src is None:src='0x%x'%a.pop(0)
        assert not a
        return ('PUT('+dst+',W('+src+'));' if k=='movw' else 'M('+dst+')=M('+src+');')
    dst=ix(a) if s=='x' else '0x%x'%v
    val=dst if s=='i' else 'W('+dst+')'
    u=dst if s=='i' else 'M('+dst+')'
    g=k[-1].upper()
    if k in ('ldx','ldy','ldd'):return f'LD({g},{val});'
    if k in ('ldab','ldaa'):return f'{g}8({u});'
    if k in ('stx','sty','std'):return f'PUT({dst},{g}); NZ({g});'
    if k in ('stab','staa'):return f'M({dst})={g}; NZ8({g});'
    if k in ('cpd','cpx','cpy','cpcx','cpcy'):return ('CPC' if k.startswith('cpc') else 'CMP')+f'({g},{val});'
    if k=='cmpb':return f'cmp8(r,B,{u});'
    if k in ('adcd','adcx','adcy','sbcd','sbcx','sbcy','addd','addy','subd','suby'):
        return f'ARITH({g},'+('+' if k[0]=='a' else '-')+f'({val}'+('+C' if k.startswith(('adc','sbc')) else '')+'));'
    if k=='tst':return f'NZ8({u});'
    if k=='addx':return f'ARITH(X,+({val}));'
    if k=='subb':return f'B8(B-{u});'
    if k=='andb':return f'B8(B&{u});'
    if k=='clr':return f'M({dst})=0; NZ(0);'
    if k=='inc':return f'++M({dst}); NZ8({u});'
    if k in ('clrw','negw','incw'):
        return f'PUT({dst},'+{'clrw':'0','negw':'-'+val,'incw':val+'+1'}[k]+f'); NZ({val});'
    raise ValueError((pc,op,a))
def generate():
    out=['/* Generated by lower_choices.py. PC labels follow the listing. */']
    for tag in groups:out.append(f'static void c_{tag}(CPU *r);')
    for tag,block in groups.items():
        if tag in ('candidate_search','constraint_choose'):continue  # hand lifted
        labels=set()
        body=[]
        for pc,op,a in block:
            if tag=='fit_dispatch' and pc==0xb31d:
                body.append((pc,'fit_decision(r); goto Lb40a;'))
                break
            line=lower(pc,op,a)
            if 'goto L' in line:labels.update(rows['e7',0x9f57][2] if op=='jmp.dpc' else [a[0]])
            body.append((pc,line))
        if tag=='fit_dispatch':
            body.extend([(0xb397,'FAIL();'),(0xb40a,'B8(M(S+41)); return;')])
        out.append(f'\nstatic void c_{tag}(CPU *r){{')
        for pc,line in body:
            if pc in labels:out.append(f'L{pc:04x}:')
            if op=='marker':line='r->error=1;'
            if line:out.append(f'    /* {pc:04X} */ {line}')
        out.append('}')
    return '\n'.join(out)+'\n'
if __name__=='__main__':
    Path(__file__).with_name('choices.inc').write_text(generate(),encoding='utf8')

