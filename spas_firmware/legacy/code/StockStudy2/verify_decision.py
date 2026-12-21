"""Offline ROM execution vs translated decision paths, no physical I/O."""
from verify_choices import *
import lower_decision

def verify_decision(lib,p,d,count):
    assert Path(__file__).with_name('decision.inc').read_text()==lower_decision.generate()
    rng=random.Random(0xBE3B)
    hits=set()
    def case(key,m,val=0,args=b'',image=d,fault=-1):
        a=m[:]
        def boundary(i,v,s):
            addr=0x3510+4*i
            m[addr]=(m[addr]+1)&255
            put(m,addr+1,v)
            if i>=5:
                ptr,n=word(m,s),word(m,s+2)
                m[addr+3]=n
                put(m,0x3530,word(m,ptr));put(m,0x3532,word(m,ptr+2) if n==2 else 0)
            return m[0x3500+i]
        hooks={(k>>16,k&65535):lambda v,s,i=i:boundary(i,v,s)
               for i,k in enumerate([0xe28079,0xe280cf,0xe28000,0xf5893b,0xe28056,0xe2810a,0xe281cd])}
        args=args.ljust(16,b'\0')
        def mark(pg,pc,s,v):hits.add(pg*65536+pc)
        out=run(p,key>>16,key&65535,m,val,args,hooks=hooks,observe=mark,image=image,fault=fault,stop={(240,0x8578)} if key==0xf0850a else ())
        got=lib.decision_exec(buf.from_buffer(a),p,key,val,args,image,fault)
        assert got==out,(hex(key),sum(count.values()),hex(out),hex(got))
        check(m,a,(hex(key),sum(count.values())))
        count[f'decision_{key:06X}']+=1
        return out
    def boot(image=d,fault=-1,allow=0,n=3):
        m=fixture(p);m[0x2b9c]=allow
        case(0xf8beb7,m)
        m[0x2bf7]=1
        trace=[]
        for _ in range(n):
            case(0xf8bfa3,m,image=bytes(image),fault=fault)
            trace.append(m[0x2bf7])
            if trace[-1]==24:break
        return m,trace
    m,t=boot()
    print('D-Flash boot',t,m[0x2e53:0x2e57].hex(),word(m,0x34f8),sum(x!=255 for x in m[0xaec9:0xb1bf:2]))
    assert t==[18,19,24] and m[0x2e53:0x2e57].hex()=='131d220c'
    assert word(m,0x34f8)==250
    for key in range(379):
        addr=0xaec9+key*2
        places=[(page,j) for page in range(12,34) for j in range(25) if word(d,0x606+page*256+j*10)==key]
        assert tuple(m[addr:addr+2])==(places[-1] if places else (255,0)),(key,m[addr:addr+2],places)
    for reply in (0,1):
        init=fixture(p);init[0x3502]=reply
        case(0xf58a7e,init,0)
        assert init[0x2bf4]==init[0x2bf7]==1
        case(0xf58adb,init)
        assert init[0x2bf4]==init[0x2bf7]==0 and init[0xaec9:0xb1bf]==m[0xaec9:0xb1bf]
        assert not init[0x2b9d]&16
    for start in [0,15,30,35]:
        for length in [21,22,23,24]:
            copy=bytearray(b'\xff'*32768)
            for j in range(36):
                off=0x600+256*((start+j)%36)
                struct.pack_into('>HHH',copy,off,0xf93f if j<length else 65535,2,j if j<length else 65535)
            m,t=boot(copy,n=2)
            assert t==[18,{21:24,22:19,23:20,24:24}[length]],(t,length)
            if length==23:
                assert word(m,0xb1bf+start*6)==0x5002
                put(copy,0x604+256*((start+22)%36),65535)
                m,t=boot(copy,n=2)
                assert word(m,0xb1bf+((start+22)%36)*6)==0x5002
            if start:continue
            for allow in range(2):
                for bad in [0x600,0x602,0x604,0x606]:
                    boot(copy,bad,allow)
    for reply in (0,1,4):
        for state in (20,21,22,23):
            for j in (0,1,21,35):
                m=fixture(p);m[0x2bf7]=state;m[0x34f7]=j
                put(m,0xb1bf+j*6,0x5002 if state==20 else 0x5001)
                m[0x3500:0x3504]=bytes([reply]*4)
                case(0xf8bfa3,m)
    for i in range(160):
        m=fixture(p);m[0x100e]=i%32;m[0x101e]=i&2;put(m,0x101f,0x2301);m[0x1021]=1+i%18
        put(m,0x185e,2);put(m,0x1c9a,0x2500);m[0x230d]=i%4
        for j in range(32):
            put(m,0x208e+2*j,rng.choice([0,65535,3,rng.randrange(5,500)]))
            put(m,0x1c38+2*j,rng.randrange(500))
            m[0x206e+j]=rng.choice([0,255])
            m[0x204e+j]=rng.randrange(5)
            m[0x2500+j*2:0x2502+j*2]=bytes([(j+31)%32,(j+1)%32])
            put(m,0x1e57+11*j,rng.randrange(200));m[0x1e59+11*j]=rng.randrange(256)
            m[0x1e5a+11*j]=i%2;m[0x1e5b+11*j]=(i%8)<<4
        m[0x2020]=i%230
        m[0x100f:0x1017]=bytes(rng.randrange(255) for _ in range(i%9)).ljust(8,b'\0')
        m[0x2306]=2 if i%4==1 else 0
        case(0xf0850a,m[:])
        case(0xf08e1a,m)
        case(0xf08ff6,m)
        case(0xf09170,m,rng.randrange(500))
    accepted=Counter()
    for i in range(640):
        m=fixture(p)
        side=1+(i%2)
        for k,v in [(0x1bee,1800),(0x1bec,1600),(0x1bf0,1000),(0x1bf4,4200),(0x1bf8,500),
                    (0x1c10,0x4000),(0x1c13,100),(0x1c0a,50),(0x1b2f,0x3000)]:
            put(m,k,v)
        for base in [0x3000,0x30af,0x3128,0x31a1,0x321a]:
            m[base]=side
            m[base+0x12]=2 if i%11 else 1
            m[base+0x77]=i%3
            put(m,base+1,rng.randrange(300,6000))
            put(m,base+3,rng.randrange(1000,7500))
            put(m,base+7,rng.choice([0,1,0x4000,0x3fff,0xc000,0xc001,0xff00,1000]))
            put(m,base+0x13,rng.randrange(2000,6800))
        for j in range(0x1b86,0x1bc4,2):put(m,j,20*(j-0x1b84))
        m[0x1bdf]=(i//2)%4
        m[0x1bc7]=1+i%3
        m[0x1bc6]=i%8
        m[0x1b84]=i%2
        m[0x1b85]=i%12+1
        m[0x1c15]=30
        m[0x1b43]=i//4%2 if i<320 else 0
        if i>=320:
            m[0x1bde]=3
            put(m,0x1bea,2300)
            m[0x1bc6]=i//3%8
            for base in [0x3000,0x30af,0x3128,0x31a1,0x321a]:
                put(m,base+7, (355+i*169)%65536)
                m[base+0x19]=m[base+0x20]=1
                put(m,base+0x1c,200 if i%2 else 65530)
            if i%17==0:m[0x1bdf]=4
        if i>=320 and i%4==0:
            m[0x3404]=i//4%2
            case(0xf49a26,m[:])
        if i%9==0:
            m[0x34ae]=1
            case(0xf48b1f,m,i%2,struct.pack('>BHHBB',0,50,120,i%2,1))
        else:
            case(0xe7be3b,m,0x3000,struct.pack('>HHBB',i,100,i%2 if i<320 else (i//8)%2,int(i%5!=0)))
        accepted[(m[0x1bdf],m[0x1b84],m[0x1b85])]+=1
    assert accepted[(1,1,1)] and accepted[(1,0,0)]
    assert {0xe7be3b,0xe7beba,0xe7bf20,0xe697f2,0xe79be3,0xf48b8c}<=hits
    assert {0xe79d4a,0xe79c67,0xe7b66e,0xe7b455,0xe7be89,0xe7bf8c,0xe7ab4a,0xe68617}<=hits
    for v in range(256):
        m=fixture(p);m[0x100e]=2;m[0x100f]=v>>7
        m[0x1e51+22]=v>>6&1
        m[0x1e5b+22]=v&63
        put(m,0x2092,0xffff if v%2 else 55)
        case(0xf098ba,m)


    # Signed square compare. Boundary equality must fail (3,4,5 triangle).
    for width in [4,5,6]:
        for ready in (0,1):
            for kind in (1,2):
                m=fixture(p);put(m,0x1b2f,0x3000);m[0x3012]=kind
                for a,v in [(0x1bee,ready),(0x1bf4,4),(0x1bf0,3),(0x1b82,4-width)]:put(m,a,v&65535)
                got=case(0xe79be3,m)
                assert (got&255)==int(ready and kind==2 and width>5)
    rx={word(p,0x57dd8+2*i)>>5 for i in range(14)}
    assert len(rx)==14 and 0x4f1 in rx and rx.isdisjoint({0x515,0x410})
    for v in range(256):
        raw=bytes([v])*8
        assert lib.decision_field(0x515,raw,8)==v>>5
        assert lib.decision_field(0x410,raw,8)==v&7
        assert lib.decision_field(0x515,raw,7)==-1
        m=fixture(p);m[0x3676:0x367a]=raw[:4]
        run(p,244,0xaad1,m)
        assert lib.decision_field(0x4f1,raw,4)==m[0x2a4a]==v&1
        m[0x36da]=v
        run(p,244,0x9e88,m,hooks={(249,0xa69f):0,(249,0xa68f):0,(253,0x4514):0})
        assert m[0x36da]==v
        count['decision_cluster_rx_tx']+=1


    # Interrupt right after activating a 23rd page, or after only writing its tag.
    # Complete each controller request on a temporary bytearray only.
    for seq in (251,65535):
        copy=bytearray(d)
        struct.pack_into('>HHH',copy,0x2800,0xf93f,6,seq)
        target=0x1200 if seq==251 else 0x2800
        state,t=boot(copy,n=2)
        assert t==[18,20]
        state[0x3503]=1
        for _ in range(48):
            before=state[0x3510:0x352c:4]
            case(0xf8bfa3,state,image=bytes(copy))
            if state[0x3514]!=before[1]:
                assert word(state,0x3515)==target
                copy[target:target+256]=bytes([255])*256
            if state[0x3524]!=before[5]:
                assert word(state,0x3525)==target+2 and state[0x3527]==1
                copy[target+2:target+4]=state[0x3530:0x3532]
            if state[0x2bf7]==24:break
        assert state[0x2bf7]==24 and state[0x2bf5]==0 and state[0x3514]==state[0x3524]==1
        cold,trace=boot(copy)
        assert trace==[18,19,24] and cold[0xaec9:0xb1bf]==state[0xaec9:0xb1bf]
        print('Synthetic 23 pages',seq,hex(target),cold[0x2e53:0x2e57].hex())

