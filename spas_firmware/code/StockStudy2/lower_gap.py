"""Finite basic blocks, test only. Stop at either successor, including fall-through."""
from pathlib import Path
import csv,re
import lower_decision as ld
from flow_encode import encode
here=Path(__file__).parent
def baseline():
    rows={k:(op,a) for k,_,_,op,a in ld.parse('decision')}
    with (here/'candidate_gap.csv').open() as fp:
        for r in csv.DictReader(fp):
            pg,pc=[int(x,16) for x in r['page_pc'].split(':')]
            op,a=rows[pg,pc]
            data=bytes.fromhex(r['bytes'])
            assert data==encode(pc,op,a)
            yield pg,pc,op,a,data,r['kind']

def blocks():
    rows={k:(op,a) for k,_,_,op,a in ld.parse('decision')}
    ld.generate()
    group=[];prev=None
    for pg,pc,op,a,data,kind in baseline():
        if kind=='marker':continue
        if kind=='table':
            pc-=2;op,a=rows[pg,pc];assert op=='jmp.dpc'
        s=ld.emit(pg,pc,op,a,rows)
        if group and prev!=(pg,pc):yield group;group=[]
        prev=pg,pc+len(data)
        group.append((pg,pc,prev[1],op,s))
        if 'goto L' in s or op=='rtc':
            yield group;group=[]
    if group:yield group

def generate():
    out=['/* Generated isolated interior tests. No function-entry claim. */',
         'static void local_block(CPU *r,U32 id,U16 *next){switch(id){']
    for group in blocks():
        pg,start=group[0][:2]
        out.append(f'case 0x{pg:02x}{start:04x}:')
        for pg,pc,end,op,line in group:
            if pc==0x9e4c:out.append('L9e4c: if(--r->budget<0)FAIL();')
            if pc!=0x9e50:line=re.sub(r'goto L(....);',r'{*next=0x\1;return;}',line)
            out.append(f'    /* {pc:04X} */ {line}')
        if op not in ('rtc','bra','jmp','jmp.dpc'):out.append(f'    *next=0x{end:04x};return;')
    out+=['default:FAIL();}}',
          'int gap_test(U8 *m,const U8 *rom,U32 id,U16 value,U16 *result){',
          '    CPU cpu={m,rom,value,0,0x3100,0x3f00,0,0,0,0,150000,NULL,-1},*r=&cpu;',
          '    result[0]=0;local_block(r,id,result);',
          '    result[1]=D;result[2]=X;result[3]=Y;result[4]=S;return r->error;','}']
    return '\n'.join(out)+'\n'
if __name__=='__main__':(here/'gap.inc').write_text(generate(),encoding='utf8')

