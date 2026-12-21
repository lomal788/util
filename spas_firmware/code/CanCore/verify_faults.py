"""Offline comparison of event processing and the frozen CAN scope."""
def dtc():
    m=seed()
    m[0x8000:0xc000]=p[0x20000:0x24000]
    m[0x2108:0x210c]=b'\xff'*4
    m[0x2118]=1
    m[0x211b:0x225f]=b'\xff'*324
    m[0x2134:0x225f:27]=bytes(12)
    m[0x20ce:0x2105:11]=b'\xff'*5
    return m
def state(m,i):
    return m[0x225f+3*i:0x2262+3*i].hex()
def direct(m,i,v):
    return case(m,0xf0bc28,i,bytes([v])+bytes(15))

class Rule(c.Structure):
    _fields_=[('mask',c.c_uint32),('key',u),('first',u),('second',u),('limit',u),('family',b),('nr',b),('refs',b*3),('members',b),('children',b*5),('cycle',b)]
def rule(i):
    r=Rule()
    assert lib.spas_fault_rule(p,i,c.byref(r))==0,i
    return r
def netcopy(m):
    @hook
    def marker(buf,t,d,s,ctx):return d if t==167 else -1
    return Net(mem.from_buffer(m),p,marker,None,trace())
def compare_fault(m,i=None,v=None):
    a=m[:];net=netcopy(a)
    if i is None:
        case(m,0xf0bb92)
        rc=lib.spas_fault_cycle(c.byref(net))
    elif v is not None:
        direct(m,i,v)
        rc=lib.spas_fault_input(c.byref(net),i,v)
    else:
        addr=0x9e85+12*i
        target=word(m,0xa3c4+(m[addr]&240))
        case(m,0xf00000+target,0x225f+3*i,bytes([addr>>8,addr&255,i])+bytes(13))
        rc=lib.spas_fault_tick_row(c.byref(net),i)
    assert rc==0 and a==m,(i,v,rc,[(hex(k),m[k],a[k]) for k in range(65536) if a[k]!=m[k]][:10])


def scope():
    miss={}
    for r in csv.DictReader((here/'miss3523.csv').read_text(encoding='utf-8-sig').splitlines()):
        k=tuple(int(x,16) for x in r['bank:pc'].split(':'))
        i=off(*k);raw=encode(k[1],*ops[k])
        assert i==int(r['offset'],16) and raw==p[i:i+len(raw)]==bytes.fromhex(r['hex']) and k not in miss
        miss[k]=len(raw)
    assert sum(miss.values())==3523
    return miss
def probes3523():
    tab=[['dispatch','slot','offset','high_low','target','target_visited']]
    for (g,a),(op,v) in ops.items():
        if op!='targets':continue
        assert ops[g,a-2][0]=='jmp.dpc'
        for i,target in enumerate(v):
            pos=off(g,a)+2*i
            assert word(p,pos)==target and (g,target) in ops and ops[g,target][0]!='targets'
            m=seed();regs=(u*4)(2*i,0,0,0x3f00)
            rc=lib.net_probe(mem.from_buffer(m),g*65536+a-2,regs,0)
            result=run(p,g,a-2,m,i*2,isolated=1)
            assert result==(target,*regs) and rc==target
            tab.append([label(g*65536+a-2),i,f'{pos:06X}',p[pos:pos+2].hex(),label(g*65536+target),int((g,target) in vis)])
    assert len(tab)==160
    report_csv('jump159.csv',tab)
    print('PASS 159 jump entries, 318 bytes, 15 dispatches')
    log=[['pc','offset','bytes','op','entry','isolated_cases']]
    counts2=Counter()
    for (g,a),size in scope().items():
        op,v=ops[g,a];pos=off(g,a)
        static=g==246 and (0xa08a<=a<0xa1a2 or 0x9ad5<=a<0x9b5b)
        tests=0
        if not static:
            for i,(d,x,y) in enumerate([(0,1,0x2000),(1,0x1800,0x2100),(32767,0x2400,0x2a00),(65535,0x3000,0x3100)]):
                flags=i
                m=bytearray([i*31])*65536
                if op=='call.ind':
                    y=16*(1,2,4,6)[i];m[0x8000:0xc000]=p[0x20000:0x24000]
                m[0x3f00:0x3f10]=bytes.fromhex('1930220034001234')*2
                ref=m[:];regs=(u*4)(d,x,y,0x3f00)
                want=run(p,g,a,ref,d,y=y,isolated=1,probe=(x,flags),hooks={(0,167):0})
                got=lib.net_probe(mem.from_buffer(m),g*65536+a,regs,flags)
                assert want==(got,*regs) and ref==m,(hex(g),hex(a),op,i,want,(got,*regs))
                tests+=1
        counts2['static' if static else 'isolated']+=size
        counts2['entry' if (g,a) in vis else 'missing']+=size
        log.append([label(g*65536+a),f'{pos:06X}',size,op,int((g,a) in vis),tests])
    report_csv('scope3523.csv',log)
    print('PASS frozen 3523',dict(counts2),'probes',sum(r[-1] for r in log[1:]))


def fault_labels():
    position={1:'후방 좌측 바깥 C5',4:'후방 우측 바깥 C4',2:'후방 좌측 안쪽 C3',3:'후방 우측 안쪽 C2',
              7:'전방 좌측 바깥 B5',10:'전방 우측 바깥 B8',8:'전방 좌측 안쪽 B6',9:'전방 우측 안쪽 B7',
              6:'전방 좌측 측면 B9',11:'전방 우측 측면 B10'}
    note={
        48:'F3:8D6B 선택 30/31, 상태 1',
        49:'F3:8D6B 선택 31, 상태 2. 26D5 및 F7:8FD5에 따라 0 추가 입력',
        50:'F3:8D6B 선택 32/33, 상태 1',
        51:'F3:8D6B 선택 33, 상태 2. 26D5 및 F7:8FD5에 따라 0 추가 입력',
        60:'E4:881A RAM 34FA == 0',61:'E4:881A RAM 34FA == 1',
        62:'F9:82A8 RAM 3501이 0 또는 1',63:'F9:82A8 RAM 3501이 3 또는 4',
        64:'F5:A6E4 1006 & 02 또는 F5:B290 패턴 읽기 불일치',
        65:'F9:90EA 355A != FF 및 8E09 반환 비영일 때 355B 비영 여부 (8E09 결과 대입)',
        66:'F5:AB10 6개 값 중 2/3/4 있으면 보류, 그 외 1/5 존재 시 활성 입력 (BF44 결과 대입)',
        68:'E0:86F7 137F 비영일 때 인수 비영 또는 1376 == 7',
        69:'F5:A6F8 2CE4 & 04 또는 F8:823B 3389 & 04',
        70:'F8:823B 3389 & 08, E0:8140 반환 0',
        71:'F9:9101 입력 1, F4:9C55 송신 완료 입력 0 또는 72 경유',
        72:'74~92 짝수 행의 연결 처리',73:'수신 감시 공통 재시작',
        80:'대응 수신 ID 미확인',81:'대응 수신 ID 미확인',96:'상위 입력 미확인',
        97:'F9:82A8에서 62와 63의 레벨을 순서대로 두 번 전달'}
    for sel,row in enumerate([53,52,54,56,55,57]):
        note[row]=f'E1:83C0 선택 {sel}, 입력 비영'
    for row,ident,cond in [
        (74,'690','36B2 & 18 == 18'),(76,'580','36BB bit0'),
        (78,'4B1','합계 오류, 선두 4바이트 중 FF 또는 5번째 바이트 상위 2비트 쌍 중 11'),
        (82,'43F','36AC & 0F == 0F'),(84,'392','합계, 순번, 상태 및 두 수치의 유효성'),
        (86,'350','XOR 불일치 또는 36BF == FF'),(88,'1F1','두 12비트 값 중 FFF'),
        (90,'220','유효성 게이트 통과 후 7FF 또는 1FFF'),(92,'153','3693 bit7')]:
        note[row]=f'0x{ident} 수신 감시'
        note[row+1]=f'0x{ident} '+cond
    return position,note

def test_faults():
    position,note=fault_labels()
    table=[['row','key','source','mask','family','reference_rows','child_rows','cycled','activation','release','initial','active','released','gate_blocked','dtc_candidate','detail_hex','caller_condition','offset','raw12']]
    seq=[['row','first','second','limit','input','cycles_to_active','cycles_to_release','flags_after','history_remaining']]
    linked={}
    m=dtc()
    for index in range(10):
        channel,col=m[0x67a2+index*2:0x67a4+index*2]
        for group in range(4):
            mask=m[0x67b6+group*13];event=m[0x67b7+group*13+col]
            assert event not in linked
            linked[event]=(channel,mask)
    assert len(linked)==40
    def feed(m,i,value):
        if i in linked:
            ch,mask=linked[i];v=mask if value else 0
            case(m,0xe491cb,ch,bytes([mask,v,v])+bytes(13))
        else:compare_fault(m,i,value)
    def gate(i):return 0x2261+i*3
    def enabled(m,i):return bool(m[gate(i)]&4)
    def clock(m,i,n):
        for j in range(n):
            compare_fault(m,i)
    for i in range(98):
        r=rule(i);m=dtc()
        initial=state(m,i);s=gate(i);family=r.family
        source='BC28'
        if i in linked:
            ch,mask=linked[i];source=f'E4:91CB ch={ch} bits={mask:02X}'
        elif i<48:source='no 10-channel assignment'
        ids=list(r.refs[:r.nr]);children=list(r.children[:r.members])
        assert all(x<i for x in ids)
        assert r.key==word(p,0x21e89+12*i)
        for v in (0,1):
            a=dtc();a[0x2118]=0;compare_fault(a,i,v);assert state(a,i)==initial
            a=dtc();a[0x2108:0x210c]=bytes(4);compare_fault(a,i,v);assert state(a,i)==initial
        for j in ids:
            for f,expect in ((0,0),(8,1),(4,2)):
                a=dtc();a[gate(j)]=f
                assert case(a,0xf0b1cc,i)&255==lib.spas_fault_references(mem.from_buffer(a),c.byref(r))==expect
                compare_fault(a,i,1)
                if r.cycle:compare_fault(a,i)
        ca=cr=0
        if family==1:
            rise=(r.limit+r.first-1)//r.first
            fall=(r.limit+r.second-1)//r.second
            for step in range(rise):
                assert not enabled(m,i)
                feed(m,i,1)
            assert enabled(m,i)
            active=state(m,i)
            for step in range(fall):
                assert enabled(m,i)
                feed(m,i,0)
            assert not enabled(m,i)
            on=f'입력 1마다 +{r.first}, {r.limit} 도달 ({rise}회)'
            offtext=f'입력 0마다 -{r.second}, 0 도달 ({fall}회)'
        elif family==2:
            ca=r.first+r.second;cr=0
            feed(m,i,1);assert word(m,s-2)==r.first
            clock(m,i,ca-1);assert not enabled(m,i)
            clock(m,i,1);assert enabled(m,i)
            active=state(m,i)
            feed(m,i,1);assert not enabled(m,i) and word(m,s-2)==r.first
            on=f'재입력 없이 {r.first}+{r.second}회 주기'
            offtext=f'이벤트 재입력 시 카운터 {r.first}로 재시작'
        elif family==4:
            source='F0:B7C9'
            for member in children:
                a=dtc();a[gate(member)]=0x17
                compare_fault(a,i);assert enabled(a,i)
            for member in children:m[gate(member)]=0x17
            compare_fault(m,i);assert enabled(m,i)
            active=state(m,i)
            for member in children:m[gate(member)]=3
            compare_fault(m,i);assert not enabled(m,i)
            on='하위 활성 상태를 주기 집계'
            offtext='모든 하위 행이 판정 완료, 활성과 입력 비트가 모두 0인 조건에서 해제 확인'
        elif family==5:
            source='alias 74..92 even'
            compare_fault(m,71,1);assert enabled(m,71)
            compare_fault(m,74,1)
            assert not enabled(m,71) and state(m,i)==initial
            active='relay';on='자체 활성 없음';offtext='입력 1을 71번 행의 0으로 전달'
        else:
            assert family==6
            ca=r.first;cr=r.second
            feed(m,i,1)
            clock(m,i,ca-1);assert not enabled(m,i)
            clock(m,i,1);assert enabled(m,i)
            active=state(m,i)
            feed(m,i,0)
            if cr:
                clock(m,i,cr-1);assert enabled(m,i)
                clock(m,i,1)
            assert not enabled(m,i)
            on=f'상승 후 {ca}회 주기'
            offtext=f'하강 후 {cr}회 주기' if cr else '하강 시 즉시 해제'
        addr=0x21e81+12*i
        code=f'C{r.key-0x4000:04X}' if 0x4000<=r.key<0x8000 else ''
        desc=position[linked[i][0]] if i in linked else note.get(i,source)
        table.append([i,f'{r.key:04X}',source,f'{r.mask:08X}',family,' '.join(map(str,ids)),' '.join(map(str,children)),r.cycle,on,offtext,initial,active,state(m,i),'checked',code,f'{p[addr+10]:02X}',desc,f'{addr:06X}',p[addr:addr+12].hex()])
        seq.append([i,r.first,r.second,r.limit,source,ca,cr,f'{m[s]:02X}',int(bool(m[s]&2))])
        if i in linked:
            # Independent F0 input route as well as the channel front end.
            a=dtc();compare_fault(a,i,1);compare_fault(a,i,0)
    assert len(table)==99
    report_csv('fault98.csv',table);report_csv('fault_steps.csv',seq)
    print('PASS 98 rows: activation/release, 40 channel routes, 24 reference sets, 5 aggregates')


def extra_scenarios():
    # Entry-level tests with stable projected data and no physical flash.
    for val in range(12):
        for flags in (0,1,2,4,8,16,17,255):
            m=dtc();m[0x1333]=val;m[0x1332]=flags
            m[0x136a]=1;m[0x1363]=val;m[0x2f0f]=6
            m[0x26d5]=flags;m[0x26d6]=int(flags==2);m[0x26f3]=int(flags==4)
            m[0x26e6]=val
            for k in range(0x1382,0x138a,2):m[k]=int(flags&(1<<((k-0x1382)//2)))
            for entry in (0xf9a6fc,0xf9a746,0xe18000,0xe18089,0xe0abc5,0xe0abbc,
                    0xe0834f,0xe0972d,0xe0b4a1,0xf38000,0xf38099,0xf380ca,
                    0xf383d2,0xf38435,0xf0a5ee,0xf0a526,0xf0a582,0xf0b1a8):
                if entry==0xf38435 and not flags&17:continue
                m[0x2132]=1;m[0x2131]=flags;m[0x2106]=val
                m[0x2261+3*val]=flags
                yield m[:],entry,val,bytes([flags,val,0x31,0])+bytes(12)
    for flags in (0,1,2,4,8,16,32,63,128,255):
        for j in (0,1,2,3,4,5,6,7,8,11):
            m=dtc();m[0x2119]=1;m[0x2117]=j&1;m[0x2f0f]=6
            m[0x2106]=flags;m[0x136a]=1
            for i in range(12):
                s=0x211b+i*27
                m[s+21:s+27]=bytes([i,j%3,(i+j)%24,0,0,1])
                m[0x2261+3*i]=flags
            m[0x20ce]=j
            for entry in (0xf0addb,0xf0ac72,0xf0a5ee,0xf0a9af,0xf0a582,0xf0a526,0xf0adab,0xf0bce2,0xf0a90a):
                yield m[:],entry,j,bytes([j%3,flags])+bytes(14)
            for entry in (0xf0ac72,0xf0a5ee):
                yield m[:],entry,63,bytes([j%3])+bytes(15)

def periodic_cases():
    for done in (0,1):
        m=dtc()
        m[0x2119]=1
        m[0x2118]=done
        for i in (60,74,75,95):compare_fault(m,i,1)
        for _ in range(3):compare_fault(m)

def test_sources():
    # Compare the production caller with the same sequence of explicit events.
    def check(m,addr,d,v,events):
        alt=m[:]
        case(m,addr,d,bytes([v])+bytes(15))
        for row,level in events:compare_fault(alt,row,int(level))
        assert m[0x211b:0x2385]==alt[0x211b:0x2385],(hex(addr),d,v,events)
    for x in range(16):
        m=dtc();m[0x1006]=m[0x2ce4]=m[0x3389]=x
        check(m[:],0xf5a6e4,0,0,[(64,bool(x&2))])
        check(m[:],0xf5a6f8,0,0,[(69,bool(x&4))])
        check(m[:],0xf8823b,0,0,[(69,bool(x&4)),(70,bool(x&8))])
        m[0x34fa]=x
        check(m[:],0xe4881a,0,0,[(61,x==1),(60,x==0)])
        check(m[:],0xf5b290,0,0,[(64,0)])
        m[0x137f]=1;m[0x1376]=x
        check(m[:],0xe086f7,0,0,[(68,x==7)])
        m[0x355a]=255
        check(m[:],0xf990cd,0,0,[])
        m[0x3501]=x
        check(m[:],0xf982a8,0,0,[(62,x<2),(97,x<2),(63,x in (3,4)),(97,x in (3,4))])
    for v in (0,1,2):
        for d,row in enumerate([53,52,54,56,55,57]):
            check(dtc(),0xe183c0,d,v,[(row,v!=0)])
        for d in range(48,52):
            m=dtc();ev=[]
            if d&1:ev.append((d,v==2))
            ev.append((d&254,v==1))
            if d>=50 and not (d==51 and v==2):ev.append((51,0))
            check(m,0xf38d6b,d,v,ev)
    print('PASS 10 upstream event paths including dual update of 97')

def edge_cases():
    for x in (0,1,3,4,5,6,8,255):
        m=seed();m[0x136a]=1;m[0x2f0f]=6
        m[0x3734+0x344]=x
        m[0x2d03]=1;m[0x2e7c]=1
        m[0x3000]=x
        m[0x11a8]=x;m[0x11a5]=2;m[0x2d0e]=4;m[0x2cfb]=5
        put(m,0x2d0c,0x3000);put(m,0x300a,0x3100)
        for entry,d in ((0xe087e8,11),(0xe09af2,0),(0xf6a2e8,2),(0xf6a35a,0x101),
                        (0xe085d7,0x3000),(0xf687e6,0),(0xe08000,0x3000)):
            yield m[:],entry,d,bytes([0x31,0])+bytes(14)

    # Restore status via B0E3, independently of the runtime input path.
    for i in range(98):
        for flag in (0,4,8,23):
            m=dtc()
            m[0x2261+3*i]=flag
            for level in (0,1,2):
                yield m[:],0xf0b0e3,i,bytes([level])+bytes(15)
            yield m[:],0xf0bd9e,i,bytes(16)
    for x in (0,1,2,4,8,64,255):
        m=dtc()
        m[0x2034:0x2040]=bytes([1])*12;m[0x167e]=x
        m[0x11a4]=255;m[0x11a7]=255;m[0x11a8]=x;m[0x11a5]=2
        m[0x2e7b]=x;m[0xac64]=x;m[0x26d6]=1;m[0x26f3]=1
        m[0x2e3c]=x;m[0x2f0f]=6
        for dest in (0xe48eb5,0xf6829c,0xf68349,0xf6a2e8,0xf2806e,0xf687e6,0xf38d5e):
            yield m[:],dest,2,bytes(16)
        m[0x26f3]=0
        for dest in (0xf3819f,0xf381b4):
            yield m[:],dest,3,bytes([x])+bytes(15)
        m[0x26d6]=0
        yield m[:],0xf38061,0,bytes(16)
        yield m[:],0xf6b67c,0,bytes.fromhex("001000010008")+bytes(10)
        m[0x2119]=1;m[0x2132]=53;m[0x2131]=1;m[0x212f]=x
        yield m,0xf0ac72,53,bytes([2])+bytes(15)

    for entry,addr in ((0xf4930d,0xae86),(0xf6a94e,0xbb44),(0xf7831f,0xbb47),(0xf9968e,0xbb73),
                       (0xf9b39e,0xbb74),(0xf8b50a,0xbb61),(0xe2843f,0xa42a),(0xf5a04d,0xaeb3)):
        m=seed();m[addr]=1
        yield m,entry,0,bytes(16)
    for x in (0,1,2,4,8,255):
        m=dtc();m[0x2d03]=m[0x3000]=x;m[0x11a3]=255;m[0x11a5]=2
        m[0x11a8]=x;m[0x2d0e]=2;m[0x2d02]=1
        yield m[:],0xf68506,0,bytes(16)
        yield m[:],0xf5b6cd,0x3000,bytes(16)
        yield m[:],0xf687e6,0,bytes(16)
        # Synthetic descriptor with first duration zero, no ROM mutation.
        m[0x3100:0x3103]=bytes([32,0,x])
        yield m[:],0xf0b51e,0x3100,bytes([0x30,0])+bytes(14)
        for d in (0,1,2):
            yield m[:],0xe18139,d,bytes([x,3])+bytes(14)


    for val in (0,1,2,3,4,5,6,7,8,9,15,64,255):
        for mode in (0,1,5):
            m=dtc()
            m[0x136a]=int(mode!=0);m[0x1363]=mode;m[0x136f]=val
            m[0x1377]=mode
            m[0x3a18:0x3a1c]=bytes([val,mode,val,mode])
            m[0x2f10]=int(val==4)
            m[0x2a4a]=1;m[0x338a]=1;m[0x2abb]=1;m[0x2cd1]=3
            m[0x2bf4]=val;m[0x2bf3]=mode
            m[0x2b9d]=val;m[0x2b9e]=mode
            m[0x2d02]=1;m[0x11a5]=val
            m[0x26d5]=mode;m[0x26d6]=int(val==1);m[0x26f3]=int(val==2)
            m[0x1173:0x1175]=b'\xff\xff'
            m[0x167e]=val;m[0x1182]=val;m[0xbb4c]=val
            m[0x2119]=1;m[0x2132]=val
            for entry in (0xe59428,0xe0834f,0xe08809,0xe0b7e3,0xe0aff4,0xe0b06e,0xe0ab3b,
                        0xe0abc5,0xe09d4d,0xf58479,0xf58a30,0xf5bdbb,0xf4a152,0xf687e6,
                        0xf38061,0xf0aebb,0xf4b85c,0xf7ab49,0xe085d7,0xf5b651):
                if entry==0xf38061 and val not in (1,2):continue
                d=0x2400 if entry in (0xe0834f,0xf4a152,0xe085d7) else mode if entry==0xf58a30 else val
                yield m[:],entry,d,bytes([mode,mode,0x30,0])+bytes(12)

    for addr in (0x995a,0x9972,0x998a,0x99a2,0x99ba,0x99d2,0x9a16,0x9a58,0x9a70,
                 0x9a88,0x9aa0,0x9ad5,0x9af2,0x9b28,0x9b40,0x9ba6,0x9c36,0x9c74,
                 0x9cd1,0x9cf0,0x9d0f,0x9d2e,0x9fef,0xa00e):
        m=dtc();m[0x136a]=0
        yield m,0xe00000+addr,0,bytes(16)
    for d in (0,1,2,6,64,255):
        m=dtc();m[0x2132]=64;m[0x1333]=2;m[0x2fc5]=d;m[0x2fc6]=d
        m[0x11a5]=8;m[0x26f3]=1;m[0x2108:0x210c]=b'\xff'*4
        m[0x15aa]=4;m[0x2b9d]=0x10
        for entry in (0xf0a582,0xf9a746,0xf7888f,0xf788b8,0xf687e6,0xf58479,0xf58de6,0xe48881,
                      0xf3819f,0xf381b4,0xf2_806e,0xf6be47,0xe18139):
            yield m[:],entry,d,bytes([1,2])+bytes(14)

    for val in range(6):
        for status in (0,1,2):
            m=dtc()
            m[0x3501]=val;m[0x1006]=val;m[0x2ce4]=val
            m[0x3389]=val*3;m[0x2fcc]=val
            for entry in (0xf5a6e4,0xf5a6f8,0xf8823b,0xf982a8,0xe183c0,0xf38d6b):
                yield m[:],entry,val+48 if entry==0xf38d6b else val,bytes([status])+bytes(15)

def test_rx_faults():
    data=[['rx_index','can_id','min_length','timeout_row','payload_row','invalid','active','after_valid','timeout','after_rx']]
    for i,e in [(2,74),(3,76),(5,78),(7,82),(9,84),(10,86),(11,90),(12,88),(13,92)]:
        def receive(m,bad):
            put(m,0x160,word(m,0x7dd8+2*i));m[0x16c]=8
            v=bytearray([255 if bad else 0])*8
            if i==11 and bad:v[3]=7
            if i==9 and not bad:v[5]=v[7]=(m[0x2a82]+1)&255
            m[0x164:0x16c]=v
            assert case(m,'rx')==i+1
            return state(m,e+1)
        m=dtc()
        first=receive(m,True)
        assert m[0x2261+3*(e+1)]&8,(i,first)
        for t in range(26):
            # Repeat abnormal RX before every tick. Keep parent timers reloaded.
            receive(m,True)
            compare_fault(m)
        active=state(m,e+1)
        assert m[0x2261+3*(e+1)]&4,(i,active)
        good=receive(m,False)
        assert not m[0x2261+3*(e+1)]&4,(i,good)
        r=rule(e)
        for t in range(r.first+r.second):
            compare_fault(m,73,1)
            compare_fault(m,e)
        timeout=state(m,e)
        assert m[0x2261+3*e]&4,(i,timeout)
        receive(m,False)
        assert not m[0x2261+3*e]&4
        data.append([i,f'{word(m,0x7dd8+2*i)>>5:03X}',m[0x7df4+i],e,e+1,first,active,good,timeout,state(m,e)])
    report_csv('fault_rx.csv',data)
    print('PASS 9 RX pairs, repeat invalid, valid recovery and separate timeout')

def test_tail():
    [(g,a,name,raw)]=blocks('fault66.s12')
    assert (g,a,len(raw))==(245,0xaad0,70) and raw==p[off(g,a):off(g,a)+70]
    for marker in (0,1,254,255):
        for result in (0,1,255):
            for level in (0,1,128):
                m=dtc();m[0x3559:0x355c]=bytes([11,marker,level])
                ref=m[:];events=[]
                run(p,249,0x90cd,ref,hooks={(249,0x8e09):result,
                    (240,0xbc28):lambda d,s:events.append((d&255,ref[s])) or 0})
                rc=lib.spas_fault_65(mem.from_buffer(m),result)
                assert ref[:0x3d00]==m[:0x3d00] and events==([] if rc==2 else [(65,rc)])
    from itertools import product
    # All six homogeneous sets, every position of a single and two exceptions.
    vectors={bytes([v])*6 for v in range(6)}
    for i,j,x,y in product(range(6),repeat=4):
        a=bytearray(6);a[i]=x;a[j]=y
        vectors.add(bytes(a))
    for a in sorted(vectors):
        m=bytearray(65536);events=[];reads=[]
        run(p,245,0xaad0,m,stop={(245,0xab16)},hooks={
            (246,0xbf44):lambda d,s:reads.append(d&255) or a[d&255],
            (240,0xbc28):lambda d,s:events.append((d&255,m[s])) or 0})
        rc=lib.spas_fault_66(a)
        assert reads==list(range(6)) and events==([] if rc==2 else [(66,rc)])
    print('PASS caller 65 with 36 boundary cases and 66 with',len(vectors),'sets of six statuses')

test_tail()
test_sources()
test_rx_faults()
for args in edge_cases():case(*args)
test_faults()
periodic_cases()
for args in extra_scenarios():case(*args)
probes3523()
