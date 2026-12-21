"""Compare the translated slice with ROM execution on identical synthetic RAM."""
from verify_choices import *
import lower_origin

def verify_origin(lib,p,d,count):
    assert Path(__file__).with_name('origin.inc').read_text()==lower_origin.generate()
    import importlib.util
    spec=importlib.util.spec_from_file_location('motion',Path(__file__).resolve().parents[1]/'StockStudy4/cpu.py')
    motion=importlib.util.module_from_spec(spec);spec.loader.exec_module(motion)
    rng=random.Random(0x1a202a44)
    hits=set()
    def case(key,m,val=0,params=b'',status=False):
        a=m[:]
        def observe(pg,pc,s,v):
            hits.add(pg*65536+pc)
            if pg==244 and pc in (0x8b5f,0x8b8c,0x8c6f):
                m[0x1b84]=m[0x35f2 if pc==0x8b8c else 0x35f1]
        def integrate(v,s):
            scratch=m[:]
            motion.run(p,243,0x97d8,scratch,v,args=bytes([m[s]]))
            m[v:v+15]=scratch[v:v+15]
            return v
        hooks={(231,0xbe3b):lambda v,s:v,(243,0x97d8):integrate,(240,0xbc28):0,(244,0xaada):0}
        for k,id in enumerate((0xe48f13,0xf49a26,0xf7af8e,0xf9b371,0xe6bf19)):
            hooks[id>>16,id&65535]=m[0x35f3+k]
        params=params.ljust(16,b'\0')
        ref=run(p,key>>16,key&65535,m,val,params,hooks=hooks,observe=observe,stop={(244,0x8c9f)} if key==0xf48c91 else ())
        result=lib.origin_exec(buf.from_buffer(a),p,key,val,params)
        assert result>=0 and (not status or result==ref),(hex(key),i,ref,result)
        check(m,a,(hex(key),i))
        count[f'origin_{key:06X}']+=1
    for i in (0,0xffff):
        m=fixture(p);put(m,0x2a44,i)
        case(0xf48c91,m,i)
        assert word(m,0x2a44)==0x30af
    for i in range(32):
        m=fixture(p);side=i%2
        put(m,0xa030,200);put(m,0xab56,1);m[0x34ae]=1+i%3
        put(m,0x3000,i);put(m,0x3002,50+i*30)
        put(m,0x3200,55);put(m,0x3202,40)
        case(0xe79170,m,2*i,struct.pack('>HH',i,0x3200),True)
        case(0xe78248,m,0xab6f)
        m[0xabac]=i%15+1;m[0x3300]=i%(i%15+1)
        case(0xe782a6,m,0xab6f,b'\x33\0')
        case(0xe78685,m,0x3000,b'\xab\x6f\x33\0')
        case(0xe787d1,m,0x3000,bytes([side]))
        case(0xe789da,m,0x3000,bytes([side]))
        case(0xe7843c,m,0x3000,struct.pack('>4H',0x3000,0x3200,0x3300,0x3400))
        m[0x34ae]=2+i%2
        put(m,0x1a2b,16384);put(m,0x3001,(i%4)*250);put(m,0x3003,75*i-500)
        case(0xe798ca,m,0x3000)
        case(0xe79b8c,m,i)
    for i in range(48):
        m=fixture(p);m[0x3000:0x3078]=rng.randbytes(120)
        m[0x304f]=0;m[0x3010]=1
        put(m,0x3013,650);put(m,0x1156,200)
        case(0xf487a4,m,0x3000,struct.pack('>H',[0x1f6,0x1ce,0x004,0,0x1f1,0xffff][i%6]))
        assert (m[0x294e]==2)==(i%6 in (2,3))
        side=i%2
        m[0xabac+79*side]=i%16
        for j in range(15):
            put(m,0xab6f+79*side+4*j,100+20*j)
            put(m,0xab71+79*side+4*j,100+25*j)
        put(m,0x3002,150);put(m,0xab56,1)
        case(0xe791f2,m,0x3000,struct.pack('>HB',0x3300,side))
    for i in range(64):
        for pc in (0xa6b7,0xa863,0xa92a):
            m=fixture(p);m[0x3680:0x36d0]=rng.randbytes(80)
            if i==0:m[0x36c6:0x36cc]=bytes.fromhex('ff070000ff1f')
            m[0x36ac]=i;m[0x136a]=i>>4&1;m[0x1371]=i>>5
            case(0xf40000+pc,m)
    for i in range(9):
        m=fixture(p);m[0x1a20:0x1b26]=rng.randbytes(262)
        case(0xe78110,m,0x1a20)
        case(0xe79a7e,m)
        put(m,0x3013,700+i)
        m[0x3011]=i%4;m[0x15aa]=4 if i%2 else 0
        for k in range(16):put(m,0x208e+k*2,rng.choice([0,55,80,125,65535]))
        for tick in range(8):
            if tick==1:m[0xab5f]=1
            if tick==2:m[0xab60]=1
            if tick==6 and i%2:put(m,0x3013,900)
            case(0xe79a8a,m,i%3,struct.pack('>HBB',0x3000,1+i%2,i//3%2))
    for i in range(96):
        m=fixture(p);m[0x34ae]=1+i%3;m[0x3000:0x3078]=rng.randbytes(120)
        m[0x3010]=1+i%2;m[0x3012]=2
        for k in (0x1b13,0x1b05):
            struct.pack_into('>HHHHHHH',m,k,1000+i,750,0 if i<24 else i*125,200,300,400,500)
        case(0xf8ad79,m,0x1a20,struct.pack('>7H',0x3000,0x1b13,0x1b05,50,150,70,90))
    # Replay all start/end pairs including a wrap and the empty range.
    for i in range(256):
        m=fixture(p);m[0xac84]=1;m[0x26f6]=i//16;m[0x26f7]=i%16
        m[0x1a8e:0x1a9d]=rng.randbytes(15)
        for j in range(16):
            struct.pack_into('>i',m,0xad85+4*j,rng.randrange(-500000,500000))
            struct.pack_into('>i',m,0xac85+4*j,rng.randrange(-50000,50000))
        case(0xe79b84,m)
    for i in range(128):
        m=fixture(p);side=i%2;m[0x34ae]=1+i%3;m[0xbb55]=12
        m[0x293c:0x29b4]=rng.randbytes(120)
        m[0x294e]=2;m[0x294c]=1+(i>>1&1)
        m[0x1165]=i%3+1
        if i%15:put(m,0x115a,1);put(m,0x1142,1)
        m[0xbb4e-side]=i>>2&1
        m[0x136a]=i%2;put(m,0x11f6,0x3734);m[0x3a70]=i%8
        m[0xac84]=1;m[0x26f6]=i%16;m[0x26f7]=(i+i//16)%16
        for j in range(16):
            struct.pack_into('>i',m,0xad85+4*j,rng.randrange(-200000,200000))
            struct.pack_into('>i',m,0xac85+4*j,rng.randrange(-50000,50000))
        put(m,0xbb59,rng.choice([0,99,100,101,400,999]))
        case(0xf7a88b,m,side)
        m[0x35f1]=i>>3&1;m[0x35f2]=i>>4&1
        m[0xae85]=i>>5&1
        m[0x1b25]=2
        case(0xf48b1f,m,side,struct.pack('>BHHBB',i>>6,0,0,i%2,0))
        assert word(m,0x2a44) in (0x30af+side*242,0x3128+side*242)
    assert {0xe791f2,0xe79b19,0xe7971b,0xe798c0,0xf7a98b,0xf7a92f,0xf8ac43,
            0xf39d9d,0xf38ff5,0xf48b7a,0xf48be6,0xf487d9,0xf48810} <= hits

    verify_gc(lib,p,d,count)

def verify_gc(lib,p,d,count):
    Event=c.CFUNCTYPE(c.c_int,c.c_int,c.c_int,c.c_int,c.c_void_p)
    def compare(m,image,key=None,fail=0,busy=0,limit=99,bad=(),global_copy=False):
        a=m[:];trace=[];other=[];n=0;yields=0;cursor=0
        def event(kind,addr,nbytes,data):
            nonlocal n,yields
            trace.append((kind,addr,data))
            if kind==1:
                n+=1;return 8 if n==fail else 0
            if kind==4:
                yields+=1;return int(yields>limit)
            if kind==3:return busy
            if kind==0:return 2 if addr in bad else 0
            return 0
        def observe(pg,pc,s,v):
            nonlocal cursor
            if pg==246 and pc in (0x9118,0x8be7,0x8ac7):
                cursor=word(m,s+(6 if pc==0x9118 else 2))
                m[263]=event(0,cursor,2,image[cursor:cursor+2])
        def payload(v,s):
            loc=word(m,s);assert 0x608<=loc<0x2a00
            m[v:v+8]=image[loc:loc+8];return 0
        def program(v,s):
            nonlocal rc
            start=word(m,s);size=2*word(m,s+2)
            rc=event(1,v,size,bytes(m[start:start+size]))
            return 0
        hooks={(245,0x8968):payload,(245,0x89a3):payload,(245,0x893b):lambda v,s:event(4,v,0,b''),
               (226,0x810a):program,(226,0x81cd):program,(226,0x8056):lambda v,s:rc,
               (226,0x80cf):lambda v,s:event(2,v,0,b''),(226,0x8079):lambda v,s:event(3,v,0,b'')}
        rc=0
        args=b'\x3e\x00\x3e\x10' if key is not None else b''
        ref=run(p,246,(0x8a27 if global_copy else 0x8b47) if args else 0x8d48,m,key or 0,args,hooks=hooks,observe=observe,image=image)
        other=trace[:];trace.clear();n=yields=0
        cb=Event(lambda k,t,l,src:event(k,t,l,c.string_at(src,l) if l else b''))
        if args:
            result=lib.origin_lookup(buf.from_buffer(a),image,key,cb)
            assert result==ref&255,(key,result,ref)
        else:
            result=lib.origin_gc(buf.from_buffer(a),image,cb)
            assert result>=0
        assert other==trace,(other[:8],trace[:8])
        # GPAGE and flash status are device registers outside the RAM model.
        a[16]=m[16];a[263]=m[263]
        check(m,a,(key,fail,limit,trace[-4:]))
        count['origin_lookup' if args else 'origin_gc_state_'+str(m[0x2bf7])]+=1
    for index in (0xff00,0xffff,0x0102,0x2424):
        for k in (0,3,378,379):
            m=fixture(p);m[0x2e56]=35;m[0x2e54]=0;m[0x2e53]=5
            put(m,0xaec9+k*2,index)
            image=bytearray([255])*32768
            for pos in (0x606+256*35+240,0x606+50):put(image,pos,3)
            compare(m,bytes(image),k,bad=(0x606+50,))
    for page in range(36):
        m=fixture(p);m[0x2e56]=page;m[0x2e54]=page;m[0x2e53]=24
        k=word(d,0x606+256*page)
        put(m,0xaec9+2*(k%379),65535)
        compare(m,d,k%379,global_copy=True)
    for i in range(80):
        m=fixture(p);old=(0,35,3,7)[i%4];head=(old+3)%36
        m[0x2bf3]=4;m[0x2bf7]=16;m[0x2e48]=123
        m[0x2e54]=m[0x2e55]=head;m[0x2e53]=24;m[0x2e56]=old
        put(m,0x34f8,(0,0x3ffe,0x3ffd)[i%3])
        put(m,0xb1c1+6*old,(0xfffe,0xfffd,10)[i%3])
        image=bytearray([255])*32768
        base=0x606+256*old
        for slot,k in ((0,4),(1,4),(3,22),(5,378),(23,379)):
            struct.pack_into('>H8s',image,base+10*slot,k,b'ABCDEFGH')
            if k<379:put(m,0xaec9+k*2,256*old+slot)
        image=bytes(image)
        compare(m,image)
        if i%3==0:compare(m,image,limit=1)
        compare(m,image,fail=i//4%9,bad=(base+30,) if i%5==1 else ())
        if m[0x2bf7]==17:
            compare(m,image,busy=4)
            compare(m,image,fail=i%2)
        assert m[0x2bf7]==24
