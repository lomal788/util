"""Executed inside verify_services.py using the same C library and ROM interpreter."""
def records():
    keys=[word(p,0x21e89+12*i) for i in range(98)]
    assert len(set(keys))==33
    log=[['index','offset','key','same_key_rows','descriptor','class_if_04','reply17','reply18']]
    trials=0
    def compare(m,q):
        nonlocal trials
        before=bytes(m)
        out=(b*300)()
        n=lib.spas_dtc_read(mem.from_buffer(m),p,q,len(q),out,300)
        assert n>0 and m==before
        put(m,0x3008,len(q));m[0x3100:0x3100+len(q)]=q
        case(m,0xf5bbc7)
        actual=m[0x3100:0x3100+word(m,0x2cf9)]
        assert actual==bytes(out[:n]),(q.hex(),trials,actual.hex(),bytes(out[:n]).hex())
        trials+=1
        return actual.hex()
    def base():
        m=request(23,0,3,1)
        m[0x211b:0x225f]=bytes([255])*324
        return m
    for i,key in enumerate(keys):
        pos=0x21e81+12*i
        m=base();m[0x2261+3*i]=4
        one=compare(m[:],bytes([23])+key.to_bytes(2,'big'))
        many=compare(m,bytes.fromhex('1800ff00'))
        log.append([i,f'{pos:06X}',f'{key:04X}',keys.count(key),p[pos:pos+12].hex(),case(m,0xf69b5b,i)&255,one,many])
    # Cross-check the priority and unsigned tie-break before the reply is packed.
    rand=random.Random(170018)
    for iteration in range(4):
        m=base()
        for i in range(98):m[0x2261+3*i]=rand.randrange(256)
        m[0x2387]=(0,255,54,200)[iteration]
        for j,i in enumerate((0,6,12,18,4,10,16,22,1,1,68,97)):
            s=0x211b+27*j
            m[s:s+27]=rand.randbytes(27);m[s+23]=i;m[s+26]=iteration&1
            if iteration in (0,1):m[s+13:s+17]=bytes([0,0,0,j])
            if iteration==2:m[s+13:s+17]=bytes(4)
            if iteration==3:m[0x2261+3*i]=8
        for k in sorted(set(keys)|{0x1234}):
            got=lib.spas_dtc_select(mem.from_buffer(m),p,k)
            a=m[:]
            found=case(a,0xf69cef,k>>8,bytes([k&255,0x30,0x40])+bytes(13))&255
            assert got==(a[0x3040] if found else -1),(iteration,k,got,found,a[0x3040])
            compare(m[:],bytes([23])+k.to_bytes(2,'big'))
        for value in (0,32,64,96,1,255):
            for group in (0,0xff00,0xff01):
                compare(m[:],bytes([24,value])+group.to_bytes(2,'big'))
    for flags in range(256):
        m=base();m[0x2261]=flags
        for stored in (0,1):
            m[0x2132]=0;m[0x2135]=stored
            rank=case(m,0xf69b99,0)&255
            mask=case(m,0xf69b5b,0)&255
            assert rank==(3 if flags&4 else 2 if stored else 1 if flags&8 else 0)
            assert mask==[0,2,4,1][rank]
    m=base();m[0x2261:0x2261+3*98:3]=bytes([4])*98
    assert len(compare(m[:],bytes.fromhex('18000000')))==2*239
    assert lib.spas_dtc_read(mem.from_buffer(m),p,bytes.fromhex('18000000'),4,(b*238)(),238)==-1
    for q in ('1700','17000000','1800','1800000000'):compare(m[:],bytes.fromhex(q))
    report_csv('dtc98.csv',log)
    print('PASS',trials,'DTC replies, 136 selector comparisons, 512 rank/mask pairs')

def items():
    log=[['key','offset','handler','mask','data_length','sample_A','sample_B','sample_C','sample_D','changed_A','changed_B','changed_C','changed_D']]
    for j,r,dest,key,mask,n in sub_rows():
        if j!=23:continue
        statuses=[];deltas=[]
        for variant in range(4):
            m=seed();m[0x2d03]=mask&-mask;m[0x2cfb]=5
            put(m,0x11f6,0x3734 if variant!=1 else 0x1800)
            m[0x2f0f]=6 if variant!=1 else 0
            m[0x136a]=m[0x1369]=int(variant!=2)
            if variant==3:m[0x137c]=3;m[0x1380]=9
            count=n if p[r+7] else (2,10,13,31)[variant]
            data=bytes((i*7+3,0,1,255)[variant]&255 for i in range(count-1))
            m[0x3102:0x3102+count-1]=data
            m[0x3102+count-1]=0x5a
            alt=m[:];before=bytes(m)
            rc=case(m,dest,0x3102,bytes([count])+bytes(15))
            @hook
            def marker(buf,t,d,sp,ctx):return d if t==167 else -1
            net=Net(mem.from_buffer(alt),p,marker,None,trace())
            got=lib.spas_item44(c.byref(net),key,0x3102,count-1)
            assert got==(rc if rc<0 else rc&255) and m==alt,(hex(key),variant,rc,got,[(hex(i),m[i],alt[i]) for i in range(65536) if m[i]!=alt[i]][:10])
            if key==0xd1:assert m[0x2e3e]==0x5a
            if key==0xc8:assert got==(0x21 if variant==1 else 0)
            statuses.append(f'{got:02X}')
            deltas.append(' '.join(f'{i:04X}' for i in range(65536) if m[i]!=before[i]))
        log.append([f'{key:02X}',f'{r:06X}',label(dest),f'{mask:02X}',p[r+7] or 'variable',*statuses,*deltas])
    assert len(log)==45
    report_csv('items44.csv',log)
    print('PASS 44 handlers x 4 scratch states including result and RAM')

def fragments():
    rows=list(csv.DictReader((here/'gaps282.csv').read_text().splitlines()))
    groups=[];tally=Counter();seen=set()
    for row in rows:
        g,a=(int(x,16) for x in row['pc'].split(':'))
        raw=encode(a,*ops[g,a]);pos=off(g,a)
        assert len(raw)==int(row['size']) and int(row['offset'],16)==pos
        assert p[pos:pos+len(raw)]==raw and (g,a) not in seen
        seen.add((g,a))
        tally[row['reason']]+=len(raw)
        if row['reason']=='access_boundary':continue
        if not groups or groups[-1][1]!=pos:groups.append([g*65536+a,pos,0,row['reason']])
        groups[-1][1]+=len(raw);groups[-1][2]+=1
    assert sum(tally.values())==282 and tally['access_boundary']==205
    assert sum(n for _,_,n,_ in groups)==40
    table=[['start','end_inclusive','offset','bytes','ops','reason','next_pc','samples']]
    for entry,end,n,why in groups:
        g,a=divmod(entry,65536)
        pos=off(g,a)
        exits=set()
        for x in range(256):
            m=bytearray([x])*65536
            sp=0x3f00
            d=x*257
            m[0x2d01]=x^85;m[0x2d0e]=x^170
            m[sp+2]=255-x
            ref=m[:];regs=(u*4)(d,0,0,sp)
            want=run(p,g,a,ref,d,isolated=n,hooks={(0,167):lambda v,s:v})
            rc=lib.spas_fragment(mem.from_buffer(m),entry,regs)
            assert want==(rc,*regs) and m==ref,(hex(entry),x,want,rc,list(regs))
            exits.add(rc)
        table.append([label(entry),label(entry+end-pos-1),f'{pos:06X}',end-pos,n,why,' '.join(f'{x:04X}' if x else 'RTC' for x in sorted(exits)),256])
    report_csv('fragments77.csv',table)
    print('PASS frozen 282 reassembled; 77 bytes in',len(groups),'isolated fragments x 256; 205 access bytes static only')
    # Every source field at 85D7 is a zero-extended byte. Exercise the
    # copy gate over every such value, with all six stock regions enabled.
    m=seed();m[0x2f0f]=6
    spans=[(word(m,0x7466+23*i),word(m,0x7460+23*i)) for i in range(6)]
    assert min(x for x,n in spans)==0x3734 and all(256<x<x+n<65536 for x,n in spans)
    for x in range(256):
        a=m[:];a[0x3102]=x
        assert (case(a,0xf6be47,0x3102,bytes([0,x,1])+bytes(13))&255)==0
        assert a[0x2f10]==0
        a[0x3d10:0x3d14]=bytes([x])*4
        assert (case(a,0xe085d7,0x3102)&255)==0
    assert (246,0x878a) not in vis
    print('PASS 256 one-byte arguments and 256 calls to E0:85D7')
    # Negative responses only. Never generate credentials or provide
    # synthetic successful returns from an authentication routine.
    for size in (1,3,4,6):
        for mode in (1,2,4,8):
            a=request(39,1,size,mode);case(a,0xf5bbc7)
            code_out=lib.spas_access_rejection(p,mode,size)
            assert code_out==(128 if mode==1 else 19)
            assert a[0x3100:0x3103]==bytes([127,39,code_out])
            assert word(a,0x2cf9)==3 and a[0x2d0e]==32
    assert lib.spas_access_rejection(p,2,2)==-1
    print('PASS 16 negative access-service responses')
    assert seen.isdisjoint(vis),sorted(seen.intersection(vis))

records()
items()
fragments()
