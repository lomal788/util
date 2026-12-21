"""Replay private images. Never opens hardware. Validate return D and non-stack RAM."""
from verify_choices import *
import lower_peripheral

def verify_peripheral(lib,p,d,count):
    assert Path(__file__).with_name('peripheral.inc').read_text()==lower_peripheral.generate()
    hit=set()
    def case(key,m,val=0,args=b'',image=d):
        args=args.ljust(16,b'\0')
        a=m[:]
        pending=None
        def step(pg,pc,s,v):
            nonlocal pending
            hit.add((pg<<16)+pc)
            if pg!=226:return
            if pending==262:
                val=m[262];status=m[0x35b0]&~(val&48)
                if val&128:
                    if status&176==128:
                        status=m[0x35b1];m[0x35b2]+=1
                    else:status|=32
                m[262]=m[0x35b0]=status
            if pending in (266,267):
                put(m,0x35a0+2*m[258],word(m,266))
            i=off(pg,pc)
            pending=word(p,i+1) if p[i] in [0x7b,0x79,0x7c,0x7d,0x7e] else word(p,i+3) if word(p,i) in (0x180d,0x1805) else None
        out=run(p,key>>16,key&65535,m,val,args,observe=step,image=image,fault=-1)
        fn=lib.peripheral_exec if key>>16 in (226,240,229,228,245,248) else lib.decision_exec
        got=fn(buf.from_buffer(a),p,key,val,args,image,-1)
        label=(hex(key),sum(count.values()),hex(out),hex(got))
        assert out==got,label
        check(m,a,label)
        count[f'extended_{key:06X}']+=1
        return got
    flash(case,lib,p,d)
    timer(case,lib,p)
    candidates(case,p)
    assert {0xe68812,0xe68a23,0xe68b27,0xe7b96e}<=hit
    cluster(lib,p,count)
    from verify_followup import verify_followup
    verify_followup(case,lib,p,d,count,hit)
    print('Peripheral instruction PCs',len(hit))

def flash(case,lib,p,d):
    def ram(status=128,final=128):
        m=fixture(p);m[262]=m[0x35b0]=status;m[0x35b1]=final
        put(m,68,2500);return m
    def apply(m,copy):return lib.peripheral_apply(buf.from_buffer(m),(c.c_ubyte*32768).from_buffer(copy),32768)
    for status in (128,129,130,144,160,161,0):
        for then in (0,5,6,10,11,260):
            m=ram(status);put(m,0x138a,then);put(m,0x138c,5)
            expected=(8 if status&33 else 0) if status&128 else (7 if then<=5 else 4)
            assert case(0xe28079,m)&255==expected
            if expected!=4:case(0xe28056,m)
    for initial in (128,129,176):
        for final in (128,160,129):
            m=ram(initial,final)
            out=case(0xe28000,m)
            assert word(m,0x35a0)==0x1400 and m[0x35b2]==1 and out&255==(9 if initial&1 else 0)
    for page in range(36):
        addr=0x600+256*page
        copy=bytearray(d);m=ram()
        case(0xe280cf,m,addr)
        assert m[0x35a0:0x35a4]==struct.pack('>HH',0x1210,addr) and word(m,0x138c)==55
        assert apply(m,copy)==256 and copy==d[:addr]+b'\xff'*256+d[addr+256:]
    for key in [0xe2810a,0xe281cd]:
        for n in range(1,5):
            for mask in range(1<<n):
                vals=[0x1530+j if mask>>j&1 else 65535 for j in range(n)]
                data=struct.pack('>'+'H'*n,*vals)
                copy=bytearray(d);copy[0x2900:0x2a00]=bytes([255])*256
                m=ram()
                # E2:810A reads GPAGE 0F shadow RAM; 81CD uses local RAM.
                ptr=0xb1bf if key==0xe2810a else 0x3020
                m[ptr:ptr+2*n]=data
                case(key,m,0x2910,struct.pack('>HH',ptr,n))
                assert m[16]==(15 if key==0xe2810a else 0)
                if not mask:
                    assert not m[0x35b2] and not word(m,0x138c)
                    continue
                lo=(mask&-mask).bit_length()-1;hi=mask.bit_length()
                assert m[0x35a0:0x35a4+2*(hi-lo)]==struct.pack('>HH',0x1110,0x2910+2*lo)+data[lo*2:hi*2]
                assert apply(m,copy)==2*(hi-lo)
                assert copy[0x2910+2*lo:0x2910+2*hi]==data[lo*2:hi*2]
                assert apply(m,copy)==-1
    for state in (0,129,144,160):
        m=ram(128,state);copy=bytearray(d)
        case(0xe280cf,m,0x1200)
        assert apply(m,copy)==-1 and copy==d

    # Cold launch & interruption at the 23rd active page, no controller stubs.
    for seq in (251,65535):
        copy=bytearray(d)
        struct.pack_into('>HHH',copy,0x2800,0xf93f,6,seq)
        target=0x1200 if seq==251 else 0x2800
        m=ram()
        case(0xf8beb7,m)
        m[0x2bf7]=1
        transactions=[]
        for tick in range(55):
            put(m,68,250*tick)
            m[0x35b2]=0
            case(0xf8bfa3,m,image=bytes(copy))
            if m[0x35b2]:
                transactions.append((word(m,0x35a0),word(m,0x35a2),apply(m,copy)))
            if m[0x2bf7]==24:break
        assert m[0x2bf7]==24 and transactions==[(0x1210,target,256),(0x1110,target+2,2)],(transactions,m[0x2bf7])
        cold=ram()
        case(0xf58a7e,cold,image=bytes(copy))
        case(0xf58adb,cold,image=bytes(copy))
        assert cold[0x2bf7]==0 and cold[0xaec9:0xb1bf]==m[0xaec9:0xb1bf]
        print('Page recovery',seq,transactions)

def timer(case,lib,p):
    from runpy import run_path
    root=Path(__file__).resolve().parents[1]
    irq=run_path(str(root/'CanCore/cpu.py'))['run']
    capture=run_path(str(root/'Boot/cpu.py'))['run']
    for i in range(64):
        m=fixture(p);put(m,0x101f,0x2500)
        m[0x2500]=(190+i);m[0x1018]=i*3
        m[0x100f:0x1017]=bytes(range(1,9));m[0x1017]=i%9
        for j in range(32):put(m,0x208e+2*j,[0,1,6,65535,200][(i+j)%5])
        for pc,arg in [(0x8679,i%9),(0x926f,i),(0x9459,i%8),(0x9486,i%9)]:
            case(0xf00000+pc,m[:],arg)
        put(m,0x2503,[497,498,499,751,752,753][i%6])
        val=case(0xf08653,m,0x2500,bytes([i%4]))
        w=word(m,0x2503)
        assert val&255==((w-113)&255 if i%4 in (0,2) and 498<w<752 else 0)
        put(m,0x2506,[0,1,254,255,65535][i%5])
        case(0xf094ce,m,0x2500,bytes([i*4]))
        m[0x15c6]=1
        case(0xe58e4b,m,(i%6)*3,bytes([i%8]))
    for channel in range(12):
        for selected in [0,128]:
            for live in (0,128):
                m=fixture(p)
                case(0xe491cb,m,channel,bytes([selected,live,255,0]))
                ids=m[0x67a2:0x67b6:2]
                if channel in ids:
                    j=ids.index(channel)
                    assert m[0x1048+j]==selected&live and m[0x103e+j]==selected
    for ch in range(8):
        for edges in range(9):
            m=fixture(p)
            put(m,0x357e,0x1761);put(m,0x44,65000);m[0x1762]=1;m[8]=1
            put(m,0x357a,0x3000);put(m,0x3000,ch&1);m[0x3581]=50
            m[0x102b]=60;m[0x1030]=2
            m[0x1030]=1;m[0x1836]=3
            m[0x1761:0x1768]=bytes.fromhex('80103cfffffffe')
            put(m,0x3572,0x2900);put(m,0x3574,0x2980);put(m,0x357c,0x3000)
            put(m,0x3004,0 if ch in (4,5,6,7) else 1)
            put(m,0x3002,0 if ch in (5,7) else 2)
            for phase in ([2,3] if ch<4 else [])+([4] if ch not in (5,7) else [])+([5] if ch&1 else [])+[6,1]:
                ref=m[:];irq(p,255,0xc000,ref,sp=0x3fe0)
                assert lib.spas_xirq_snapshot(buf.from_buffer(m),(c.c_uint16*8)())==0 and m[0x1030]==phase
                check(ref,m,('xirq',ch,phase))
            assert word(m,0x3578)==0x1768 and word(m,0x102e)==65000 and word(m,0x1022)==0x3300
            for delta in (111,200,3221,3300,5101,5511,12000,12900)[:edges]:
                put(m,0x50+2*ch,65000+delta)
                ref=m[:];capture(p,255,word(m,0x7fee-2*ch),ref)
                assert lib.boot_capture(buf.from_buffer(m),65536,ch)==1
                check(ref,m,("ect",ch,delta))
            ptr=0x1768+8*ch
            case(0xf087a3,m,ch,struct.pack('>H',ptr))
            assert m[0x100e]==ch
            put(m,0x1c28,0x2500);m[0x2500+ch]=8*ch
            m[0x16db]=ch%6;m[0x16dc]=1 if ch==1 else 0
            put(m,0x1c9a,case(0xe59033,m));put(m,0x185e,2)
            for j in range(16):
                if word(m,0x6ea7+j*2):m[word(m,0x6ea7+j*2)]=36
            args=struct.pack('>HBBBBBH',100,0,ch,255,255,255,0x1768)
            case(0xf083b6,m,0,args)
            if ch in (0,3,6):case(0xf085ef,m,0,args)
def candidates(case,p):
    # E6:8812 signed saturation, E6:8B27 zero projection, 8A23 carry.
    m=fixture(p);put(m,0x1bc8,32000);put(m,0x1bce,16383)
    assert case(0xe687b8,m)==0x7fff
    m=fixture(p);put(m,0x1b56,4000)
    assert case(0xe68a83,m)==0
    for a,v in ((0x1bea,4096),(0x1bca,4000),(0x1bd4,5000),(0x1b54,1000),(0x1bf4,3000)):put(m,a,v)
    case(0xe6882d,m)
    for n in (2999,3000,3001):
        m=fixture(p)
        for a,v in ((0x1b2f,0x3000),(0x1bcc,0x5000),(0x1b82,-3000-n),(0x1b31,-1024),(0x1bf4,3000)):put(m,a,v)
        assert case(0xe7b794,m)==(58 if n<3000 else 54)
    rng=random.Random(0x87b8)
    for i in range(96):
        m=fixture(p)
        for j in range(0x1b46,0x1bc4,2):put(m,j,rng.randrange(-2000,5000))
        for j in range(0x1bc8,0x1c14,2):put(m,j,rng.randrange(50,4000))
        put(m,0x1b2f,0x3000);m[0x3000]=1+i%2;m[0x3012]=2;m[0x3077]=1
        for j in (0x1b56,0x1bce,0x1bcc):
            if rng.randrange(4)==0:put(m,j,0x4000)
        m[0x1b45]=1+i%9;m[0x1b85]=1+i%12
        m[0x1bdf]=1+i%3;m[0x1bc7]=1+i%2;m[0x1bc6]=i%8
        m[0x1b84]=i%2;m[0x1bde]=i%4
        for key in (0xe687b8,0xe7a8cc,0xe7b66e,0xe7b455,0xe6948b,0xe79d4a):
            case(key,m[:],i*10)
        if i<24:
            case(0xe7bb1f,m[:],0x3000)
            # Supply nonparallel direction vectors to E6:8077.
            put(m,0x1bcc,1500+i*10);put(m,0x1b56,4000+i*20)
            put(m,0x1bd0,32000);put(m,0x1bce,1300);put(m,0x3013,4500)
            put(m,0x1b37,8192);put(m,0x1b39,24576)
            for key in (0xe6882d,0xe68a83,0xe685a7,0xe68cb2,0xe68eb4,0xe6958c,0xe69523,0xe68651,
                        0xe68195,0xe69238,0xe69176,0xe68c7e,0xe7a91b,0xe7ad6e,0xe7ac0a,0xe7b2e8):
                case(key,m[:],0x1b6a if key==0xe68cb2 else 1+i%3 if key==0xe69238 else 101+i*10)
def cluster(lib,p,count):
    cfg=bytes.fromhex('430102')
    def fetch(d,sp):
        m[d:d+3]=cfg
        return 0
    def event(code,data=b''):
        assert lib.peripheral_panel(buf.from_buffer(a),code,data,len(data))==0
        check(m,a,(hex(code),i))
        count['panel_%04X'%code]+=1
    for i in range(128):
        m=fixture(p);m[0x1372]=2 if i%8 else 0
        m[0xac5f]=i%6;m[0x2ce3]=32*(i%2);m[0x15ab]=i%2
        m[0x15b2:0x15b6]=bytes.fromhex('12345678')
        m[0x2cd1]=i%5;m[0x2ccb]=i%4;m[0x3509]=i//5%2
        m[0x3500]=int(i%7!=1);m[0x34ff]=int(i%11!=3)
        m[0x136a]=i//4%2;put(m,0x11f6,0x3734)
        m[0x3934]=int(i%9!=4);m[0x3938]=i
        m[0x2cc8]=i//8%2;m[0x2cc7]=i%2;put(m,0x2cc9,i)
        a=m[:]
        for j in (0,1,1,0,0):
            payload=bytes([i,i,i,2*i+j])
            m[0x3676:0x367a]=payload
            run(p,244,0xaad1,m);event(0x4f1,payload)
            run(p,241,0x88b4,m,stop={(241,0x88d7)})
            run(p,245,0xac0a,m,stop={(245,0xac32)})
            event(0x88b4)
            run(p,241,0x84fa,m,255,stop={(241,0x853e)})
            event(0x84fa,b'\xff')
            m[0x15ad]=a[0x15ad]=m[0x15ac]=a[0x15ac]=i%2
            run(p,245,0xafd0,m,stop={(245,0xafeb)})
            event(0xafd0)
            run(p,245,0xa70c,m);event(0xa70c)
    for i in (0,1,10,11,50,256):
        for x in (0,255):
            m=fixture(p);m[0x1380]=9;put(m,0x11f6,0x3734)
            run(p,244,0x9bc1,m)
            a=m[:]
            for _ in range(i):
                payload=bytes([x])*8;m[0x3683:0x368b]=payload
                run(p,244,0xa9e7,m);event(0x428,payload)
            for _ in range(52):
                run(p,244,0x9bc7,m,hooks={(224,0x9833):fetch});event(0x9bc7,cfg)
            assert m[0x1179]==min(i,255) and m[0x1177]==int(i>10)
            assert m[0x136d]==int(i>10) and m[0x2a48]==(1 if i>10 else 2)
            if i<=10:continue
            def transfer(src,sp):
                dest=word(m,sp)
                assert m[sp+2]==3 and src==0x137c
                m[dest:dest+3]=m[src:src+3]
                return 1
            for j in range(3):
                run(p,224,0x8e7a,m,0x1349,b'\x13\x7c',hooks={(246,0xbe47):transfer})
                assert lib.choices_queue(buf.from_buffer(a),1)==0x3925+3*j
                check(m,a,('three copies',i,j))
                count['panel_queue']+=1
            assert a[0x3925:0x392e]==bytes.fromhex("430101")*3


