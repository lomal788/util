from machine import run,fixture,word,put,off
from pathlib import Path
import ctypes as c,random,struct
from collections import Counter
buf=c.c_ubyte*65536
def check(m,a,n):
    if m[:0x3d00]!=a[:0x3d00] or m[0x4000:]!=a[0x4000:]:
        raise AssertionError((n,[(hex(j),m[j],a[j]) for j in range(65536) if not 0x3d00<=j<0x4000 and m[j]!=a[j]][:15]))
def geometry(lib,p,count):
    rng=random.Random(42179)
    def case(pg,pc,m,i,d=0):
        a=m[:]
        run(p,pg,pc,m,d)
        ret=lib.choices_reference(buf.from_buffer(a),p,pc,d)
        assert ret==0,(hex(pc),i,ret)
        check(m,a,(hex(pc),i))
    # Isolate B129 from the geometry solver. Include ties, sentinel and high words.
    choose=lib.choices_limit
    choose.restype=c.c_uint8
    choose.argtypes=[c.c_uint32]*3+[c.c_uint8]*2
    for flags in range(4):
        for left in [4999,5000,5001,32767,0x80000000]:
            for right in [4999,5000,5001,32767,0x80000000]:
                m=fixture(p);sp=0x3f00
                for delta,value in [(4,5000),(13,left),(21,right)]:
                    struct.pack_into('>II',m,sp+delta,value,delta)
                m[sp+12]=1;m[sp+29]=flags&1;m[sp+30]=flags>>1
                m[0x2405]=6;put(m,sp+45,0x3000)
                m[0x3000:0x3008]=m[sp+4:sp+12]
                run(p,241,0xb129,m,stop={(241,0xb1bf)},stack_top=sp)
                got=choose(5000,left,right,flags&1,flags>>1)
                expected={6:(5000,4),7:(left,13),8:(right,21),1:(32767,4)}[got]
                assert (m[0x2405],m[sp+12],struct.unpack_from('>II',m,0x3000))==(got,int(got!=1),expected)
                count['isolated_limit_'+str(got)]+=1
    for i in range(480):
        m=fixture(p);m[0x1b80:0x1bf0]=rng.randbytes(112)
        m[0x1bc6]=i%8;m[0x1bc7]=1+i//8%3;m[0x1b85]=i//24%6
        a=m[:]
        run(p,231,0xbf20,m,stop={(231,0xbf4b)})
        ret=lib.choices_reference(buf.from_buffer(a),p,0xbf20,0)
        assert ret==0,(i,ret)
        check(m,a,('transition',i))
        count['ref_progress_'+str(m[0x1bc6])]+=1
    for i in range(180):
        m=fixture(p)
        m[0x1b80:0x1bf0]=rng.randbytes(112)
        m[0x1bc6]=i%9
        case(231,0x9f4c,m,i)
        count['ref_e7_'+str(i%9)]+=1
    for i in range(160):
        m=fixture(p)
        put(m,0x1196,2600);put(m,0x1198,250);put(m,0x1190,50);put(m,0x1192,300)
        put(m,0x118c,15);put(m,0x118e,30)
        m[0x2bf9]=2;m[0x2c28]=1 if i%2 else 255;m[0x2c29]=3;m[0x2bf8]=i%3
        m[0x119a]=i%2
        for j in range(3):
            t=0x2c2a+j*31
            m[t]=1 if i%4<2 else 2
            for k,v in enumerate([j*1000,0,0,16384,0,1000*(j+1),0,0,16384,0,1200,2500,3000,20,1000]):
                put(m,t+1+2*k,v)
        struct.pack_into('>4H',m,0x3000,rng.randrange(3001),rng.randrange(100,900),120,370)
        struct.pack_into('>BHHBHB',m,0x3020,int(i>0),0x3000,200,int(i%5==0),rng.randrange(1,4000),0)
        case(245,0x993d,m,i,0x3020)
        case(245,0x9a1d,m,i,0x3100)
        count['ref_f5_'+str(m[0x2bf9])]+=1
    seq=Counter()
    for i in range(450):
        m=fixture(p);src=0x3293
        run(p,241,0xb782,m)
        m[0x1034:0x1348]=p[0x550e7:0x553fb]
        assert m[0x1103]==1 and word(m,0x11f6)==0x3734
        rid=i%9; pos=0xd24f+rid*0x40a
        lib.flow_calibrate(buf.from_buffer(m),p[pos:pos+0x40a])
        assert m[0x1103]==1
        m[0xaeb3]=1;m[0xbb58]=2;m[0x32a3]=1;m[0x3293]=rng.choice((1,2))
        put(m,src+1,11000);put(m,src+3,1500);put(m,src+7,0)
        length=rng.randrange(2200,9000);lat=rng.randrange(-800,1400)
        put(m,src+19,length);put(m,src+23,lat)
        put(m,src+0x73,rng.randrange(-500,500));put(m,src+0x75,rng.randrange(-5000,8000))
        m[src+0x77]=i%2
        a=m[:]
        run(p,245,0x9df5,m,stop={(245,0x9e9d)})
        v=lib.flow_route(buf.from_buffer(a),p)
        key=m[0x2406],m[0x2405],m[0x242e]
        assert v==m[0x242b],(i,length,lat,v,key)
        check(m,a,('fit',i,length,lat,key))
        seq[key]+=1
    # Directed branch cases. Synthetic counts chosen to hit 3,5,8 and their fallback paths.
    vectors=[(17095,2173,-629,-873,-291),
        (6708,-6297,622,2654,-11),(12845,-9384,-753,6483,-1174),
        (14005,-3328,-1248,3205,-3255),(13175,2024,-1844,-2989,-3618),
        (15379,1532,-770,6385,-3865),(11468,-7143,-405,2901,-1937),
        (12996,-7720,171,4400,36),(7268,1876,-460,3901,-3766),
        (9060,2162,1702,4880,-3564),(13892,600,1618,2738,-420),
        (12569,87,1653,5156,-2469),(7696,-424,1230,2771,-340)]
    for values in vectors:
        m=fixture(p);src=0x3293
        run(p,241,0xb782,m)
        lib.flow_calibrate(buf.from_buffer(m),p[0xd24f:0xd659])
        m[0x1103]=m[0xaeb3]=m[0x32a3]=m[src]=m[src+0x77]=1
        m[0xbb58]=2;put(m,src+1,11000);put(m,src+3,1500)
        for t,v in zip([19,23,0x73,0x75,7],values):put(m,src+t,v)
        a=m[:]
        run(p,245,0x9df5,m,stop={(245,0x9e9d)})
        v=lib.flow_route(buf.from_buffer(a),p)
        key=m[0x2406],m[0x2405],m[0x242e]
        assert v==m[0x242b],(values,v,key)
        check(m,a,(values,key))
        seq[key]+=1
    assert set(k[0] for k in seq)=={1,2,3,4,5}
    assert set(k[1] for k in seq)=={0,1,6,7,8,9}
    assert {k[2] for k in seq}=={0,1}
    for k,n in sorted(seq.items()):count['fit_candidate_limit_result_'+'_'.join(map(str,k))]+=n

def settings(lib,p,count):
    rng=random.Random(10023)
    for i in range(512):
        m=fixture(p)
        m[0x136a]=i//64%2;m[0x1371]=i//16%2;m[0x1372]=2
        m[0x1179]=i&255;m[0x2a7f]=7;m[0x2a62]=1
        m[0xac5b]=m[0x2ce4]=i&255
        m[0x36b2]=i&255;m[0x3679]=(i//2)&255
        a=m[:];A=buf.from_buffer(a)
        for idx,frame in ((2,0x690),(4,0x4f1),(8,0x428)):
            loc=word(m,0x7e56+4*idx)
            assert loc in (0xa731,0xaad1,0xa9e7)
            run(p,244,loc,m,hooks={(240,0xbc28):0})
            lib.choices_rx(A,frame)
        run(p,241,0x88b4,m,stop={(241,0x88d7)})
        run(p,245,0xac0a,m,stop={(245,0xac32)})
        lib.choices_cluster_flags(A)
        check(m,a,('cluster',i))
        count['cluster_rx_flags']+=1
    for i in range(1024):
        m=fixture(p)
        v=bytes([i%4+3+64*(i//256%2),i//4%64,i//256])
        m[0x3000:0x3003]=v
        out=bytearray(13)
        actual=run(p,224,0x8000,m,0x3000,b'\x13\x6f')&255
        q=lib.choices_unpack((c.c_ubyte*13).from_buffer(out),v)
        assert (actual,m[0x136f:0x137c])==(q,out),(i,v,actual,q,m[0x136f:0x137c].hex(),out.hex())
        count['config_fields']+=1
    for i in range(64):
        m=fixture(p)
        m[0x2f0f]=6;put(m,0x11f6,0x3734)
        copies=bytearray(bytes([0x43,i,2])*3)
        if i%4:copies[3*(i%4-1)+1]^=1
        m[0x3925:0x392e]=copies
        k=run(p,224,0x8892,m,0x137c)&255
        out=bytearray(3)
        q=lib.choices_vote((c.c_ubyte*3).from_buffer(out),bytes(copies))
        assert (k,m[0x137c:0x137f])==(q,out),(i,k,q,out)
        count['config_vote_'+str(k)]+=1
    for i in range(160):
        m=fixture(p)
        m[0x1380]=9 if i%7 else 2
        m[0x1179]=i%21
        m[0x1178]=49
        run(p,244,0x9bc1,m)
        cfg=bytes([0x43,i%32,i%4])
        def fetch(d,sp):
            m[d:d+3]=cfg
            return 0
        a=m[:];A=buf.from_buffer(a)
        for j in range(5):
            if j==3:
                m[0x136d]=a[0x136d]=0
                m[0x1380]=a[0x1380]=9
            run(p,244,0x9bc7,m,hooks={(224,0x9833):fetch})
            lib.choices_poll(A,cfg,0)
            check(m,a,('poll',i,j))
            count['config_poll']+=1
    for stage in range(3):
        for success in range(2):
            m=fixture(p);put(m,0x11f6,0x3734)
            m[0x1349]=stage;m[0x137c:0x137f]=b'\x43\1\2'
            a=m[:];target=[]
            def service(d,sp):
                dst=word(m,sp)
                assert m[sp+2]==3
                target.append(dst)
                if success:m[dst:dst+3]=m[d:d+3]
                return success
            run(p,224,0x8e7a,m,0x1349,b'\x13\x7c',hooks={(246,0xbe47):service})
            assert target==[lib.choices_queue(buf.from_buffer(a),success)]
            check(m,a,('queue',stage,success))
            count['config_queue']+=1

def evidence(lib,p,d,count):
    from lower_choices import generate
    assert Path(__file__).with_name('choices.inc').read_text()==generate()
    # Boot/boot.c, FF:CF3D. G-page 0F:D034 maps to local 1034.
    first,flags,target,end=struct.unpack_from('>HB4sH',p,0x550d6)
    assert (first,flags,target.hex(),end)==(0x50e7,0xe4,'000fd034',0x53fb)
    m=fixture(p);m[0x1034:0x1034+end-first]=m[first:end]
    assert m[0x1103]==1 and word(m,0x11f6)==0x3734
    assert p[0x551b6]==1 and p[0x552a9:0x552ab]==bytes.fromhex('3734')
    run(p,241,0xb860,m,0x3000)
    assert m[0x1103]==1 and not any(m[0x10f5:0x1103])
    count['boot_selection']+=1
    # F6:BC04 table and DFlashView's logical address hypothesis.
    size,base,mirror,ram=struct.unpack_from('>4H',m,0x7460+23*4)
    assert (size,base,mirror,ram)==(392,0,408,0x37ac)
    cells={}
    for j in range(0x1200,0x2800,256):
        for a in range(j+6,j+256,10):
            key=word(d,a)
            if key!=65535:
                for b in range(8):
                    cells.setdefault(8*key+b,[]).append((a+2+b,d[a+2+b]))
    data=['copy,record,ram,logical,physical_candidates,byte']
    for name,start in [('A',base),('B',mirror)]:
        for i in range(9):
            ptr=word(m,0x11f6)+0x1f1+i
            k=start+ptr-ram
            values={v for _,v in cells[k]}
            assert values=={[67,1,2][i%3]}
            slots=' '.join(f'{a:04X}' for a,_ in cells[k])
            data.append(f'{name},{1+i//3},{ptr:04X},{k:04X},{slots},{min(values):02X}')
            m[ptr]=min(values)
            count['stable_config_byte']+=1
    Path(__file__).with_name('config_slots.csv').write_text('\n'.join(data)+'\n',encoding='ascii')
    m[0x2f0f]=6
    assert run(p,224,0x8892,m,0x137c)&255==5
    run(p,224,0x8a6c,m,stop={(224,0x8a9a)},hooks={(224,0x86f7):0})
    assert m[0x136f:0x137c].hex()=='03010102000000000001000000'
    assert m[0x1380]==2
    run(p,224,0x8e7a,m,0x1349,b'\x13\x7c',hooks={(246,0xbe47):0})
    count['config_install']+=1
def verify_choices(lib,p,d,count):
    evidence(lib,p,d,count)
    geometry(lib,p,count)
    settings(lib,p,count)

