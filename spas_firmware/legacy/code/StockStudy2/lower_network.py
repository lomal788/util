'''Translate the checked CAN listing to C with explicit service boundaries.'''
import lower_peripheral as lp
import lower_decision as ld
import lower_choices as lc
from pathlib import Path
import re

def emit(pg,pc,op,a,rows):
    if op=='andx.i':return f'LD(X,X&{a[0]});'
    if op=='lsla':return 'C=A>>7;A8(A<<1);'
    if pg!=240 and (pg,pc)!=(228,0x92eb) and op=='call' and a==[0xbc28,240]:
        return 'net_service(r,0xf0bc28);if(r->error)return;'
    if pg==240 and pc in (0xbfb8,0xbfbc,0xbee4,0xbee6):
        return {0xbfb8:'PUT(Y,rom_f0(r,X));',0xbfbc:'PUT(Y+2,rom_f0(r,X+2));',
                0xbee4:'LD(D,rom_f0(r,Y+2));',0xbee6:'LD(X,rom_f0(r,Y));'}[pc]
    # Same projected global byte window as machine.run. X post-increments.
    if op=='gldab.x' and a==[48]:return 'B8(M(X));X++;'
    if op=='bra' and a[0]==pc:return f'r->error=0x{pg:02x}{pc:04x};return;'
    if op=='std.x' and a==[174]:return 'S-=2;PUT(S,D);NZ(D);'
    if op=='jsr' and a==[0x504c]:
        # FD:504C, only the 2000..3FFF local RAM case used by F5:8E27.
        return 'if(D<0x2000||D>=0x4000)FAIL();D|=0xc000;X=0x0f00;'
    if op=='addd.x' and a==[177]:return 'ARITH(D,+W(S));S+=2;'
    if op=='anda.x' and a==[138]:return 'A8(A&M(S+10));'
    if op=='call.ind':
        # Fixed ROM contains big-endian PC, bank and padding.
        if a[0]==235 and a[1] in (0x7bcd,0x7a25,0x72e8):
            stride,count={0x7bcd:(7,14),0x7a25:(7,45),0x72e8:(8,44)}[a[1]]
            rom=(Path(__file__).parent.parent/'input/P-Flash.bin').read_bytes()
            loc='Y+'+str(a[1])
            targets=[]
            for i in range(count):
                at=0x50000+a[1]+i*stride
                k=rom[at+2],int.from_bytes(rom[at:at+2],'big')
                assert k in rows and k in lc.entry,k
                targets.append(k[0]*65536+k[1])
        elif pg==240 and a[0]==235 and a[1] in (0xa3c0,0xa3c4,0xa3c8):
            loc='Y+'+hex(a[1])
            targets={
                0xa3c0:[0xf0b3e3,0xf0b57a,0xf0b761,0xf0b945,0xf0b9f8],
                0xa3c4:[0xf0b428,0xf0b5d4,0xf0b7c9,0xf0b946,0xf0ba24],
                0xa3c8:[0xf0b447,0xf0b660,0xf0b920,0xf0b947,0xf0ba90]
            }[a[1]]
        elif pg==240 and a==[235,0xa3bc]:
            loc='Y+0xa3bc'
            targets=[0xf0b3d4,0xf0b55f,0xf0b702,0xf0b93c,0xf0b9e9]
        elif a==[227,0x71d9]:
            loc='X+0x71d9'
            targets=[0xf5bcf5,0xf6a2dd,0xf5bd94]
        else:
            assert a==[235,6]
            loc='Y+6'
            targets=[0xf5bcaf,0xf5bcbd,0xf5bccb,0xf5bcd9,0xf5bce7,0xf69c74,0xf69ca0,0xf69d89,0xf69f1d,0xf985b5,0xf5bd09,0xf7b74d,0xf6a07f,0xf6a08a,0xf5bda7,0xf5bdb1,0xf6a1a2,0xf6a1ad,0xf6a1b8,0xf6a2b1,0xf6a2bc,0xf6a2c7,0xf6a2d2,0xf68894,0xf5bd1f]
        body='{U16 i=(U16)('+loc+');U32 dest=((U32)M(i+2)<<16)|W(i);switch(dest){'
        for t in targets:
            k=t>>16,t&65535
            code='CALL('+lc.entry[k]+');' if k in rows else 'net_service(r,dest);if(r->error)return;'
            body+=f'case 0x{t:x}:'+code+'break;'
        return body+'default:FAIL();}}'
    if op in ('call','marker'):
        if op=='call' and (a[1],a[0]) in rows:return 'CALL('+lc.entry[a[1],a[0]]+');'
        service=(a[1]<<16)+a[0] if op=='call' else 0xa7
        return f'net_service(r,0x{service:06x});if(r->error)return;'
    if op=='movb.xx' and a==[48,112]:return 'M(Y++)=M(X++);'
    if (pg,pc)==(253,0x4b1a):return 'M(0x140)=B;NZ8(B);M(0x141)|=1; /* immediate INITAK */'
    if op=='tstw':return 'NZ(W(%d));'%a[0]
    if op=='movb.xx' and a==[112,48]:return 'M(X++)=M(Y++);'
    if op=='stab.x' and a==[112]:return 'M(Y++)=B;NZ8(B);'
    if op=='tab':return 'B8(A);'
    if op=='orx':return 'LD(X,X|W(%d));'%a[0]
    if op=='oraa':return 'A8(A|M(%d));'%a[0]
    if op=='andy.i':return 'LD(Y,Y&%d);'%a[0]
    if op=='gldd.x':return 'LD(D,W('+lc.ix(a[:])+'));'
    return lp.emit(pg,pc,op,a[:],rows)

def probes(rows,starts):
    """Exercise the previous gaps with the production emitter, one instruction at a time."""
    import csv
    from flow_encode import encode
    reverse={v:g*65536+a for (g,a),v in starts.items()}
    out=['#ifdef SPAS_NET_PROBE',
         'static void single_op(CPU *r,U32 id,U32 *next){switch(id){']
    seen=set()
    with (Path(__file__).parent.parent/'CanCore/unseen.csv').open() as f:
        entries=list(csv.DictReader(f))
        for pc in (0xb69e,0xb82c,0xb82e,0xb84a,0xb865,0xb866):
            name,arg=rows[245,pc]
            entries.append(dict(bank='f5',pc=hex(pc),op=name,length=len(encode(pc,name,arg))))
        for pc in (0x878a,0x9e25,0x9e26,0x9f69,0x9f6b,0x9fff,0xa000):
            name,arg=rows[246,pc]
            entries.append(dict(bank='f6',pc=hex(pc),op=name,length=len(encode(pc,name,arg))))
        have={(int(r['bank'],16),int(r['pc'],16)) for r in entries}
        with (Path(__file__).parent.parent/'CanCore/miss3523.csv').open(encoding='utf-8-sig') as frozen:
            for row in csv.DictReader(frozen):
                g,a=(int(x,16) for x in row['bank:pc'].split(':'))
                if (g,a) in have or (g==246 and (0xa08a<=a<0xa1a2 or 0x9ad5<=a<0x9b5b)):continue
                entries.append(dict(bank=hex(g),pc=hex(a),op=row['opcode'],length=row['bytes']))
        for (g,a),(op,_) in rows.items():
            if op=='targets' and (g,a-2) not in have:
                entries.append(dict(bank=hex(g),pc=hex(a-2),op='jmp.dpc',length=2))
        for rec in entries:
            g,a=int(rec['bank'],16),int(rec['pc'],16)
            op,v=rows[g,a]
            n=len(encode(a,op,v))
            assert n==int(rec['length']) and op==rec['op'] and (g,a) not in seen
            seen.add((g,a))
            line=emit(g,a,op,v,rows)
            line=re.sub(r'goto L([0-9a-f]{4});',r'*next=0x\1;',line)
            if op=='jmp.dpc':line=line.replace(';case',';break;case').replace(';default',';break;default')
            if op=='rtc':line='*next=0;'
            if op=='call.ind':
                assert v==[235,0xa3bc]
                line='*next=((U32)M(Y+0xa3be)<<16)|W(Y+0xa3bc);'
            if op in ('call','marker'):
                match=re.fullmatch(r'CALL\((\w+)\);',line)
                dest=reverse[match[1]] if match else int(re.search(r'net_service\(r,(0x\w+)\)',line)[1],16)
                line=f'*next=0x{dest:x};'
            out.append(f'case 0x{g:02x}{a:04x}:*next=0x{a+n:04x};{line}break;')
    out+=['default:FAIL();}}',
         'int net_probe(U8 *m,U32 id,U16 *regs,int flags){',
         '    CPU state={m,NULL,regs[0],regs[1],regs[2],regs[3],flags&1,0,(flags>>1)&1,0,2,NULL,-1};',
         '    CPU *r=&state;U32 next=0;single_op(r,id,&next);',
         '    regs[0]=D;regs[1]=X;regs[2]=Y;regs[3]=S;return r->error?-1:(int)next;}',
         '#endif']
    return out

def generate():
    rows={};starts={}
    for key,start,tag,op,a in ld.parse('network'):
        assert key not in rows,key
        rows[key]=op,a
        if key[1]==start:starts[key]='net_'+tag
    for op,a in rows.values():
        if op=='call' and (a[1],a[0]) in rows:
            starts.setdefault((a[1],a[0]),f'net_{a[1]:02x}_{a[0]:04x}')
    lc.entry.update(starts)
    out=['/* Generated by lower_network.py. Addresses in hex. */']
    out.extend('static void c_'+tag+'(CPU *r);' for tag in starts.values())
    groups={}
    for pg,pc in sorted(rows):
        if (pg,pc) in starts:
            group=groups[starts[pg,pc]]=[]
        op,a=rows[pg,pc]
        line=emit(pg,pc,op,a,rows)
        # Test builds only. Permit a single, explicitly requested RAM event
        # between reads without changing the production CPU or ROM.
        if (pg,pc) in {(0xe0,0x88ca),(0xe0,0x88e7),(0xf6,0x932d),
                       (0xf6,0x9378),(0xf6,0x9405),(0xfd,0x4b22)}:
            line=(f'\n#ifdef SPAS_NET_PROBE\n    if(r->fault==0x{pg:02x}{pc:04x})'
                  '{M(W(0x3f13))=M(0x3f15);r->fault=-1;}\n#endif\n    '+line)
        if pg==0xf0 and pc in (0xaddb,0xaebb):
            # No implicit bank switch in the offline model. Fail closed on stale data.
            line='if(M(0x2119)&&memcmp(r->mem+0x9e81,r->rom+0x21e81,0x63b)!=0)FAIL();'+line
        if line:group.append((pc,line))
    for tag,group in groups.items():
        labels=set(re.findall(r'goto L(....)',str(group)))
        out.append('static void c_'+tag+'(CPU *r){')
        if len(group)==1:out.append('    (void)r;')
        for pc,line in group:
            if f'{pc:04x}' in labels:
                labels.remove(f'{pc:04x}')
                out.append(f'L{pc:04x}: if(--r->budget<0)FAIL();')
            out.append(f'    /* {pc:04X} */ {line}')

        if tag=='net_net_f49daa':
            out.append('    c_net_fast_tail(r); /* fall through at 9DAE, no CALL frame */')
        else:
            assert 'return;' in group[-1][1] or group[-1][1].startswith('goto '),tag
        assert not labels,(tag,labels)
        out.append('}')
    out+=['static int network_body(U8 *m,const U8 *rom,U32 id,U16 input,const U8 *args,NetworkHook hook,void *context,int event){',
          '    NetCPU state={{m,rom,input,0,0,0x3f00,0,0,0,0,150000,NULL,event},hook,context};CPU *r=&state.base;',
          '    U8 save[0x300]; if(!m||!rom)return -1;memcpy(save,m+0x3d00,sizeof save);',
          '    if(args)memcpy(m+S+3,args,16);else memset(m+S+3,0,16);',
          '    switch(id){']
    out.extend(f'    case 0x{pg:02x}{pc:04x}:c_{tag}(r);break;' for (pg,pc),tag in starts.items())
    out+=['    default:r->error=1;}','    memcpy(m+0x3d00,save,sizeof save);',
          '    if(r->error>1)return -r->error;','    return r->error||S!=0x3f00?-1:D;','}']
    out+=['int network_exec(U8 *m,const U8 *rom,U32 id,U16 input,const U8 *args,NetworkHook hook,void *context){',
          '    return network_body(m,rom,id,input,args,hook,context,-1);','}',
          '#ifdef SPAS_NET_PROBE',
          'int net_event(U8 *m,const U8 *rom,U32 id,U16 input,int event,NetworkHook hook){',
          '    return network_body(m,rom,id,input,NULL,hook,NULL,event);','}', '#endif']
    out+=probes(rows,starts)
    return '\n'.join(line.rstrip() for line in '\n'.join(out).splitlines())+'\n'
if __name__=='__main__':Path(__file__).with_name('network.inc').write_text(generate(),encoding='utf8')

