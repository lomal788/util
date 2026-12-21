"""Additional tests loaded from verify_network.py with its independent ROM runner."""
def diag_rows():
    for j in range(25):
        r=0x571e5+10*j
        yield j,word(p,r+6)+(p[r+8]<<16)
def sub_rows():
    for base,stride,num,j in [(0x72e5,8,44,23),(0x7bca,7,14,9),(0x7a22,7,45,11)]:
        for i in range(num):
            r=0x50000+base+i*stride
            yield j,r,word(p,r+3)+(p[r+5]<<16),p[r],p[r+2],max(1,p[r+7])+1 if stride==8 else 1
def sid_for(j):
    for sid,k in enumerate(p[0x57100:0x5713f]):
        if k!=255 and (p[0x57144+7*k]==j or k==0 and j<5):return sid

def report_csv(name,data):
    folder=here.parent.parent/'docs/CanCore'
    if folder.is_dir():
        with (folder/name).open('w',newline='',encoding='utf-8-sig') as f:csv.writer(f).writerows(data)

def label(addr):return '%02X:%04X'%divmod(addr,65536)
def exercise(m,targets):
    # Keep per-case proof of the selected entries. Count only completed comparisons.
    old=vis.copy();vis.clear()
    rc=case(m,0xf5bbc7)
    for target in targets:assert divmod(target,65536) in vis,label(target)
    vis.update(old)
    return rc

def test_routes():
    parent=dict(diag_rows())
    assert len(set(parent.values()))==25
    table=[['row','sid','selector','offset','record','target','calls','bytes','hit_bytes','miss_bytes']]
    child=[['parent','selector','offset','record','target','calls','bytes','hit_bytes','miss_bytes']]
    seen=set()
    for j,dest in parent.items():
        assert lib.spas_net_service_target(p,j)==dest
        sid=sid_for(j);r=0x571e5+10*j
        assert sid is not None and (word(p,r)==2 if j<5 else word(p,r)==0)
        key=p[0x572df+j] if j<5 else 0
        m=request(sid,key,2 if j<5 else 1,p[r+3]&-p[r+3])
        exercise(m,[dest])
        table.append([j,f'{sid:02X}',f'{key:02X}' if j<5 else '',f'{r:06X}',p[r:r+10].hex(),dest])
        if j<5 or j in (9,11,13,23):continue
        for n in range(1,6):
            for k in (0,1,2,3,7,15,32,64,128,255):
                m=request(sid,k,n,p[r+3]);m[0x3102]=k if n>2 else 0
                exercise(m,[dest])
    for j,r,dest,key,mask,n in sub_rows():
        assert (j,key) not in seen
        seen.add((j,key))
        allowed=mask&p[0x571e8+10*j];mode=allowed&-allowed
        assert mode and lib.spas_net_subtarget(p,j,key,n,mode)==dest
        assert lib.spas_net_subtarget(p,j,key,0,mode)==-0x79
        assert lib.spas_net_subtarget(p,j,key,n,0)==-0x12
        child.append([j,f'{key:02X}',f'{r:06X}',p[r:r+(8 if j==23 else 7)].hex(),dest])
        for size in (n,0 if j!=23 else 1):
            active=size==n
            m=request(sid_for(j),key,size+1,mode)
            put(m,0x11f6,0x1800);m[0x136a]=1
            m[0x3102:0x3102+max(0,size-1)]=bytes((x*7+3)&255 for x in range(max(0,size-1)))
            m[0xa000:0xa03a]=bytes(range(58))
            exercise(m,[parent[j]]+([dest] if active else []))
    assert len(seen)==103
    # DTC state in projected RAM only. The 98 ROM entries select five callbacks.
    m=request(20,0,3,1);m[0x2119]=1;m[0x8000:0xc000]=p[0x20000:0x24000]
    tags={m[0x9e85+12*i]&240 for i in range(98)}
    callbacks=[word(m,0xa3bc+t)+65536*m[0xa3be+t] for t in sorted(tags)]
    assert len(set(callbacks))==5
    exercise(m,[parent[6],0xf0aebb]+callbacks)
    assert m[0x8000:0xc000]==p[0x20000:0x24000]
    print('PASS diagnostic routes through BBC7',len(parent),'service rows',len(seen),'subrows',len(callbacks),'DTC callbacks')
    return table,child

def service_stats(tables):
    for table,name in zip(tables,('services25.csv','subservices103.csv')):
        for row in table[1:]:
            dest=row.pop();pg,entry=divmod(dest,65536)
            block=next(raw for bank,a,_,raw in regions if bank==pg and a==entry)
            keys=[k for k in ops if k[0]==pg and entry<=k[1]<entry+len(block)]
            size=sum(len(encode(k[1],*ops[k])) for k in keys if k in vis)
            calls=sorted({label(a[1]*65536+a[0]) if op=='call' else 'indirect' for k in keys for op,a in [ops[k]] if op in ('call','call.ind')})
            row.extend([label(dest),' '.join(calls),len(block),size,len(block)-size])
        report_csv(name,table)
        print('PASS',name,len(table)-1,'listed blocks',sum(x[-3] for x in table[1:]),'bytes',sum(x[-2] for x in table[1:]),'hit')

def test_transitions():
    for old in range(256):
        for mode in (0,1,2,4,8,16):
            m=seed();m[0x2d03]=old;alt=m[:]
            net=Net(mem.from_buffer(alt),p,hook(),None,trace())
            rc=case(m,0xf5b690,mode)
            assert lib.spas_net_transition(c.byref(net),mode)==min(0,rc) and m==alt
            assert (rc==-0xf69c23 if not mode else m[0x2d03]==(old&224)|mode)
    assert (245,0xb69e) not in vis
    assert max(p[0x57140+7*j]&15 for j in range(21))==1
    for key in range(256):
        m=seed();m[0x3100]=key
        check_prefix(m,0x713f)
    # Distinct synthetic RAM descriptor. No change to the ROM descriptors.
    for width in (2,3,4,5):
        for eq in range(width+1):
            for value in (0,127,255):
                m=seed();m[0x3001]=0x20|width;m[0x3002]=32;m[0x300d]=width
                m[0x3100:0x3100+eq]=m[0x72df:0x72df+eq]
                if eq<width:m[0x3100+eq]=value
                check_prefix(m,0x3000)
    for pc in (0xb82c,0xb82e,0xb84a,0xb865,0xb866):assert (245,pc) in vis
    print('PASS transition',256*6,'and prefix',256+54,'structured comparisons')
def check_prefix(m,r):
    mask=u()
    match=lib.spas_net_match(mem.from_buffer(m),0x3100,r,c.byref(mask))
    rc=case(m,0xf5b7dd,0x3100,r.to_bytes(2,'big')+bytes.fromhex('3200')+bytes(12))
    assert (match,mask.value)==(rc,word(m,0x3200)),(r,m[0x3100:0x3105],match,mask.value,rc,word(m,0x3200))

def service_edges():
    # ROM DTC keys and in-memory, manufactured event records.
    for sid in (23,24):
        for state in range(6):
            i=(0,2,4,8,15,50)[state]
            k=0x21e89+12*i
            key=p[k:k+2]
            m=request(sid,0,3 if sid==23 else 4,1)
            if sid==23:m[0x3101:0x3103]=key
            else:m[0x3101:0x3104]=bytes([(0,32,64,96,0,0)[state],255,0])
            for j in (i,0,4):
                m[0x2261+3*j]=(0,8,4,5,2,3)[state]
            m[0x2132]=i;m[0x2135]=int(state in (0,1))
            m[0x2125:0x212f]=bytes(range(10))
            yield m
    for first in (0,1):
        for second in (0,1,7,8):
            for n in (3,4):
                for more in (0,1,2):
                    m=request(48,first,n,4);m[0x3102]=second;m[0x3103]=more;m[0x11aa]=more
                    yield m
    for j in (9,11,23):
        for x in (0,255,224,0xb0,0x91):
            for mask in (1,2,4,16):
                m=request(sid_for(j),x,4 if j==23 else 2,mask)
                m[0x1369]=1;put(m,0x11f6,0x1800)
                yield m
    for key in (0xe0,0xd2):
        for value in (0,1,2):
            m=request(59,key,3,16);m[0x3102]=value;m[0x1369]=1
            yield m
    for key in (0xe0,0xd1,0x20):
        for value in (1,2,3,4,5):
            m=request(33,key,2,16)
            for a in (0x1378,0x1371,0x1377,0x1379,0x338a,0x2abb,0x2005,0x2cd1,0x2015,0x2a4a):
                m[a]=value
            yield m

    for j,r,dest,key,mask,n in sub_rows():
        if j!=23:continue
        m=request(59,key,n+1,16)
        put(m,0x11f6,0x3734);m[0x136a]=1;m[0x2f0f]=6
        yield m
    yield request(59,0xc9,3,2)
    for sid in (23,24):
        m=request(sid,0,3 if sid==23 else 4,1)
        m[0x2261]=8
        if sid==23:m[0x3101:0x3103]=p[0x21e89:0x21e8b]
        else:m[0x3101:0x3104]=bytes([0,255,0])
        yield m

def competing_buffer():
    # Free the shared TX descriptor between the first test and the protected recheck.
    m=seed();m[0x3002]=1;put(m,0x2e14,0x3100);put(m,0x3008,3);put(m,0x300c,0x3200)
    ref=m[:];left=[];right=[]
    def move(buf,trace,t,v):
        if t==0xf880d2 and not trace:buf[0x2e14]=buf[0x2e15]=0
        trace.append(t)
        return v
    @hook
    def edge(buf,t,d,sp,ctx):
        return move(buf,right,t,d) if t in (0xf880d2,0xf880dd) else -1
    hooks={(248,t):lambda v,s,t=t:move(ref,left,0xf80000+t,v) for t in (0x80d2,0x80dd)}
    result=run(p,245,0xb41d,ref,0x3000,hooks=hooks,observe=lambda g,a,sp,d:vis.add((g,a)))
    rc=lib.network_exec(mem.from_buffer(m),p,0xf5b41d,0x3000,None,edge,None)
    assert rc==result and left==right and (245,0xb464) in vis
    assert ref[:0x3d00]==m[:0x3d00] and ref[0x4000:]==m[0x4000:]
    counts['competing']+=1

def gap_scenarios():
    # Explicit inputs for independent mailbox, interrupt, timeout and flag paths.
    for entry,reg,fields in [
        (0xf4a5b5,0,{0x136a:1,0x1371:1,0x1378:1,0x2a58:1,0x2a59:1}),
        (0xf49bc7,0,{0x1176:2,0x117f:2}),
        (0xf49bc7,0,{0x1176:2,0x117f:1,0x1180:4}),
        (0xf49c5c,61,{}),(0xf49c5c,0xd7,{}),
        (0xf4a68c,1,{}),(0xf4a69a,1,{}),
        (0xf49a26,0,{0x3404:1,0x18d1:1}),(0xf49a26,0,{0x3404:1,0x18d1:255}),
        (0xf49ae0,0,{0x1b84:1}),(0xf49ae0,0,{0x1b84:1,0x1bc7:3}),
        (0xf4a289,0,{0x1364:1,0x2a7f:1}),(0xf4a2c8,0,{0x1364:1}),
        (0xf98868,0,{0x351c:1,0x351f:2}),(0xf987a8,0,{0x3519:1}),
        (0xfd4b44,0,{0x3727:127,0x141:2}),(0xfd4b7d,0,{0x3727:2,0x141:2}),
        (0xf8808e,0,{0x3385:127}),(0xfd4b01,0,{0x141:2,0x3716:4}),
        (0xf3a2b3,0,{}),(0xf38ffb,0x3000,{0x3000:1}),
        (0xf7af3f,2,{}),(0xe28712,1,{}),(0xe287eb,1,{}),
        (0xf5b3b8,1,{0x2d0f:4}),(0xf69252,0,{0x2e5d:0x80,0x2e62:3}),
        (0xf5ba13,0,{0x2d0e:4,0x2cfb:10,0x2cf2:17}),
        (0xf6a3cd,0,{0xbb43:1,0x1364:1}),(0xf6a3cd,1,{0xbb43:2}),
        (0xf6a3cd,9,{0xbb43:2}),(0xf6a3cd,2,{0xbb43:2,0x2a65:2}),
        (0xf6a3cd,0,{0xbb58:2,0x242e:1}),(0xf6a3cd,0,{0xbb58:3,0xae8e:1}),
    ]:
        m=seed()
        for idx,val in fields.items():m[idx]=val
        yield m,entry,reg,bytes.fromhex('31003200')+bytes(12)
    for state in (5,6,7,8):
        m=seed();m[0x2e67]=state
        yield m,0xf69635,0x3000,bytes.fromhex('0008')+bytes(14)
        for room in (0,25):
            m=seed();m[0x2e67]=state;m[0x2e68]=1
            put(m,0x2e14,0x3000);m[0x3005]=2;put(m,0x300a,0x3200)
            put(m,0x2e69,0x3100);put(m,0x2e6b,7)
            put(m,0x2e6d,5 if state==5 else 12)
            put(m,0x2cec,room)
            yield m,0xf69691,0,bytes(16)
    for key,ptr in ((0,0),(5,0x3100),(3,0x3100)):
        yield seed(),0xf3bf18,key,ptr.to_bytes(2,'big')+bytes(14)
    for n in (1,2,3,4,5,0xab):
        for entry in (0xe380c2,0xe382c3,0xe38451,0xe3860f,0xe387a4,0xe38a7b,0xe38d98):
            m=seed();put(m,0x11f6,0x1800)
            for idx in (0x136a,0x18cb,0xaec7,0xae8e,0x18ca,0x3097,0x3096,0x3542,0x3540,
                        0x3475,0x3476,0x359c,0xbb60,0xbb5f,0xbb76,0xbb4f,0xbb50):
                m[idx]=1
            m[0x3404]=n&1;m[0xbb58]=n;m[0x1a27]=n;m[0x1491]=20
            m[0x15ae:0x15b2]=bytes([0x55])*4
            yield m,entry,0x3000,bytes(16)

    for field in (3,4,5,0x44):
        for n in (0,1,3,7,8,10,14,16):
            m=seed();m[0x3000]=field;m[0x3001]=n
            yield m,0xe08000,0x3000,bytes.fromhex('3100')+bytes(14)
    for n in (0,3):
        m=seed();m[0x3100]=n;m[0x1380]=9
        yield m,0xe0978c,0x3000,bytes.fromhex('3100')+bytes(14)
    for entry,reg,fields in [
        (0xf49dae,0,{0x2119:1}),(0xf4a1cb,0,{0x2135:1,0x212a:255,0x212b:255}),
        (0xf4a4b5,0,{0x2a58:1,0x2a59:1,0x2a57:2}),
        (0xf692a8,0,{0x2e5d:128}),(0xf5b502,3,{0x2d0f:4}),
        (0xf5ba13,0,{0x2d0e:4,0x2cfb:10,0x2cf2:17,0x2d0c:0x30,0x3002:1}),
        (0xf7ac8a,2,{}),(0xf7acb9,2,{}),(0xf8b7ab,2,{}),(0xf8b7d7,2,{}),
        (0xe38d98,0x3000,{0x147e:0,0x1a27:0xab}),
        (0xe38a7b,0x3000,{0x1494:3,0x13dd:2}),(0xe38a7b,0x3000,{0x1494:7,0x1455:2}),
        (0xf69736,0,{0x2e63:1,0x2e62:5,0x3716:0,0x146:0}),
    ]:
        m=seed();put(m,0x11f6,0x1800);m[0x136a]=1;m[0x1a27]=2
        for idx,val in fields.items():m[idx]=val
        yield m,entry,reg,bytes(16)
    for n in (1,2,3,4,5):
        for entry in (0xe380c2,0xe382c3,0xe38451,0xe38d98):
            m=seed();put(m,0x11f6,0x1800);m[0x136a]=1;m[0x1a27]=2
            m[0xbb58]=n;m[0x1492]=5;m[0xbb60]=1;m[0x3404]=1;m[0x18ca]=1
            yield m,entry,0x3000,bytes(16)
    m=seed();put(m,0x11f6,0x1800);m[0x2f0f]=6;m[0x19f7]=1
    yield m,0xe08892,0x3000,bytes(16)

    for key in (0x47,0x52):
        m=seed();m[0x2261+3*key]=4
        yield m,0xf4a2b2 if key==0x47 else 0xf4a365,0,bytes(16)
    for code in (1,3):
        m=seed();m[0x15c1]=code
        yield m,0xe38036,2,bytes(16)
    for pci,tx in ((0x10,0),(0x30,7)):
        m=seed();put(m,0x3004,0x3100);m[0x3100]=pci;m[0x3101]=10
        m[0x2e67]=tx;m[0x2e66]=1;m[0x2e1d]=1
        yield m,0xf692ef,0x3000,bytes(16)

def event_cases():
    # Changes to shared data between successive reads. One byte, one PC.
    # 3F13..15 is private test scratch above the argument frame.
    paths=set()
    for kind,pc,addr,value,pci,want_pc in (
        (0xe08892,0x88ca,0x2f0f,0,0,0x88d3),
        (0xe08892,0x88e7,0x2f0f,0,0,0x88f0),
        (0xf692ef,0x932d,0x3100,0x20,3,0x9339),
        (0xf692ef,0x9378,0x2e79,1,16,0x9386),
        (0xf692ef,0x9405,0x2e79,2,3,0x940a),
        (0xf692ef,0x9405,0x2e79,1,3,0x9415),
        (0xfd4b01,0x4b22,0x141,0,0,0x4b2f)):
        pg=kind>>16
        m=seed();m[0x2f0f]=6;put(m,0x3004,0x3100);m[0x3100]=pci;m[0x3101]=12
        put(m,0x3f13,addr);m[0x3f15]=value
        ref=m[:];path=[];left=[];right=[]
        @hook
        def side(buf,t,v,s,ctx):
            right.append(t)
            if t==0xfd4514:return lib.spas_core(buf,65536,0x4514,v,0,trace())
            return v if t in (0xf880d2,0xf880dd,167) else -1
        def service(t,v):
            left.append(t);return v
        def see(g,a,s,d):
            if (g,a)==(pg,pc) and (g,a) not in path:ref[addr]=value
            path.append((g,a))
        hooks={divmod(t,65536):lambda v,s,t=t:service(t,v) for t in (0xf880d2,0xf880dd,167)}
        def mailbox(v,s):
            left.append(0xfd4514)
            return controller(p,253,0x4514,ref,d=v,sp=s-3)
        hooks[253,0x4514]=mailbox
        stop={(244,0xac99)}
        result=run(p,pg,kind&65535,ref,0x3000,hooks=hooks,observe=see,stop=stop)
        if path[-1] in stop:result=-0xf4ac99
        rc=lib.net_event(mem.from_buffer(m),p,kind,0x3000,pg*65536+pc,side)
        assert (pg,want_pc) in path and rc==result and left==right,(hex(pc),hex(want_pc),rc,result,left,right)
        assert ref[:0x3d00]==m[:0x3d00] and ref[0x4000:]==m[0x4000:]
        paths.update(path);counts['synthetic_event']+=1
    additional=paths-vis
    vis.update(paths)
    return additional

def guard_checks(why):
    # Check predecessor instructions, not just the names assigned in a report.
    blocked={k for k,value in why.items() if value.startswith('after_')}
    starts={(g,a) for g,a,_,_ in regions}
    assert not starts.intersection(blocked)
    for (g,a),(op,v) in ops.items():
        if op=='targets':assert not any((g,t) in blocked for t in v)
        if op=='call':assert (v[1],v[0]) not in blocked
        if op.startswith(('b','lb','db','ib','tb','jmp')) and v and v[-1]>0x8000 and not op.startswith(('bclr','bset','bit')):
            assert (g,v[-1]) not in blocked
        if (g,a+len(encode(a,op,v))) in blocked and (g,a) not in blocked:
            assert (op,v)==('call',[0x9c1f,246] if g==245 else [0xac99,244])
    assert ops[246,0x9c23]==('bra',[0x9c23]) and ops[244,0xac99]==('bra',[0xac99])
    # Exhaust the first input byte of the E0:8000 decoder.
    for raw in range(256):
        m=seed();m[0x3000]=raw
        case(m,0xe08000,0x3000,bytes.fromhex('3100')+bytes(14))
        expect={3:3,4:4,5:4,6:6}.get(raw&15,8)
        assert m[0x3100]==expect
    for x in range(256):
        assert case(seed(),0xe48ce1,x,bytes([x])+bytes(15))&255 in (0,1)
    # Exhaust equality patterns, including three distinct three-byte copies.
    for a in range(3):
        for b1 in range(3):
            for c1 in range(3):
                m=seed();m[0x2f0f]=6;put(m,0x11f6,0x1800)
                m[0x19f1:0x19fa]=bytes([a])*3+bytes([b1])*3+bytes([c1])*3
                assert case(m,0xe08892,0x3000)&255 in range(1,6)
    assert (blocked|{k for k,t in why.items() if t in ('normalized_field','binary_return','out_of_return_range','equality_transitivity')}).isdisjoint(vis)

def verify_gaps():
    with (here/'gaps634.csv').open(encoding='utf-8-sig') as f:
        gap={tuple(int(x,16) for x in r['pc'].split(':')):bytes.fromhex(r['hex']) for r in csv.DictReader(f)}
    assert len(gap)==272 and sum(map(len,gap.values()))==634
    previous={(int(r['bank'],16),int(r['pc'],16)) for r in csv.DictReader((here/'unseen.csv').read_text().splitlines())}
    assert gap.keys()<=previous
    group={
        'E080D5 E080FF E08101':'normalized_field',
        'E088D3 E088F0':'repeated_flag_read',
        'E0895D E0895F':'equality_transitivity',
        'E0987D E0987F E09881 E09883':'out_of_return_range',
        'E38070 E38072 E38074':'binary_return',
        'F5B2F9 F5B2FB F5B315 F5B333 F5B357 F5B379 F5B431 F5B4F8 F5BA26 F5BA28 F5BA96 F5BA98 F5B69E':'after_9C23',
        'F69339 F6933B F6933E F69342':'repeated_pci_read',
        'F69386 F6940A F6940D F6940F F69411 F69413 F69415':'transport_status',
        'F695A8 F695AA':'completion_state',
        'F69792 F69806 F69809 F6980B F698C7 F698E9 F698F5 F699E5 F69A25':'after_AC99',
        'FD4B2F':'immediate_INITAK',
    }
    why={divmod(int(v,16),65536):cat for keys,cat in group.items() for v in keys.split()}
    table=[['set','pc','offset','hex','bytes','entry_path','evidence','isolated_cases']]
    guard_checks(why)
    ordinary=sum(len(raw) for k,raw in gap.items() if k in vis)
    injected=event_cases()
    print('PASS before additional event tests',ordinary,'/ 634 (includes B464)')
    before=sum(len(raw) for k,raw in gap.items() if k in vis)
    assert ordinary>=535 and before>=569
    print('PASS frozen 634 bytes',before,'entry hit',634-before,'remaining')
    for pc in (0xb69e,0xb82c,0xb82e,0xb84a,0xb865,0xb866):
        gap[245,pc]=encode(pc,*ops[245,pc])
    assert sum(map(len,gap.values()))==646
    for pc in (0x878a,0x9e25,0x9e26,0x9f69,0x9f6b,0x9fff,0xa000):
        gap[246,pc]=encode(pc,*ops[246,pc])
        why[246,pc]='copy_result' if pc==0x878a else 'accepted_filter' if pc in (0x9f69,0x9f6b) else 'dtc_class'
    assert sum(map(len,gap.values()))==658
    tests=[(d,x,y,f) for d,x,y in [(0,1,1),(1,0x1900,0x2300),(0x7fff,0x3000,0x3100),(0x8000,0x1800,0x2100),(0xffff,0x2000,0x2020)] for f in range(4)]
    for (g,a),raw in gap.items():
        pos=off(g,a)
        assert raw==p[pos:pos+len(raw)]==encode(a,*ops[g,a])
        for ix,(d,x,y,flags) in enumerate(tests):
            m=bytearray([ix*13])*65536
            m[0x3f00:0x3f10]=bytes.fromhex('1930220034001234')*2
            ref=m[:];regs=(u*4)(d,x,y,0x3f00)
            want=run(p,g,a,ref,d,y=y,isolated=1,probe=(x,flags),hooks={(0,167):0})
            rc=lib.net_probe(mem.from_buffer(m),g*65536+a,regs,flags)
            assert want==(rc,*regs) and m==ref,(g,a,ix,want,(rc,*regs))
        mark='entry' if (g,a) in vis else why[g,a]
        if g==245 and a in (0xb82c,0xb82e,0xb84a,0xb865,0xb866):mark='synthetic_descriptor'
        if (g,a) in injected:mark='synthetic_event_'+why[g,a]
        if (g,a)==(245,0xb464):mark='synthetic_competing_update'
        table.append(['634' if (g,a) in previous else 'F5' if g==245 else 'service',label(g*65536+a),f'{pos:06X}',raw.hex(),len(raw),int((g,a) in vis),mark,len(tests)])
    report_csv('services_gaps.csv',table)
    print('PASS',len(tests)*len(gap),'isolated comparisons on 634+12+12 bytes')

def pending():
    # Drive the continuation through its actual flag scanner. Clearing the
    # six busy flags between calls models completed work, never a duration.
    log=[['selector','state_address','sequence_decimal','final_phase','status']]
    for key,flag in [(0xbb,0x11a3),(0xb0,0x11a4),(0xe0,0x11a5),(0xb5,0x11a6),(0xb1,0x11a7)]:
        row=next(r for j,r,_,v,_,_ in sub_rows() if j==23 and v==key)
        n=max(1,p[row+7])
        m=request(59,key,n+2,16)
        m[0x3102:0x3102+n]=bytes([0x11])*n
        put(m,0x11f6,0x3734)
        m[0x136a]=m[0x1369]=1;m[0x2f0f]=6
        m[0x137c]=3;m[0x1380]=9
        case(m,0xf5bbc7)
        hist=[m[flag]]
        for _ in range(16):
            if not m[flag]:break
            alt=m[:]
            @hook
            def side(buf,t,d,sp,ctx):return d if t==167 else -1
            net=Net(mem.from_buffer(alt),p,side,None,trace())
            rc=case(m,0xf6895e)
            assert lib.spas_net_pending(c.byref(net))==min(rc,0) and alt==m
            if m[0x11a8]==3:m[0x136d]=0
            hist.append(m[flag])
            for idx in range(6):m[0x2b9f+14*idx]=0
        assert hist[0]==1 and hist[-1]==0 and m[0x2d0e]==16 and not m[0x2cf2]
        log.append([f'{key:02X}',f'{flag:04X}',' '.join(map(str,hist)),f'{m[0x2d0e]:02X}',m[0x2cf2]])
    report_csv('pending.csv',log)
    print('PASS 5 pending paths through F6:895E')

def verify_extended():
    # Local RAM arm of the fixed-page pointer converter called at F5:8E27.
    assert p[0x5504c:0x55065]==bytes.fromhex('8c0800255d8c0c0025438c100025388c200025278c4000251c')
    assert p[0x55081:0x55087]==bytes.fromhex('8ac0ce0f003d')
    tables=test_routes()
    pending()
    for m in service_edges():case(m,0xf5bbc7)
    test_transitions()
    for args in gap_scenarios():case(*args)
    for tx in (6,7):
        m=seed();put(m,0x3004,0x3100);m[0x3100]=48
        m[0x2e67]=tx;m[0x2e66]=1;m[0x2e5d]=128
        assert case(m,0xf692ef,0x3000)==-0xf4ac99
    competing_buffer()
    extra_tests=here/'verify_records.py'
    exec(compile(extra_tests.read_bytes(),str(extra_tests),'exec'),globals().copy())
    service_stats(tables)
    verify_gaps()
    more=here/'verify_faults.py'
    exec(compile(more.read_bytes(),str(more),'exec'),globals().copy())

verify_extended()

