"""Isolated replay of stock images only."""
from verify_choices import *

def diagnostics(case,lib,p,d,count,hit):
    base=fixture(p)
    i=off(240,32768)
    base[32768:49152]=p[i:i+16384]
    base[0x2108:0x210c]=b'\xff'*4
    base[0x2118]=1
    for ch in base[0x67a2:0x67b6:2]:
        for mask in (1,2,32,92,127):
            for live in (0,255):
                for gate in (1,0,2):
                    m=base[:]
                    if gate==0:m[0x2118]=0
                    if gate==2:m[0x2108:0x210c]=bytes(4)
                    for j in range(4):
                        case(0xe491cb,m,ch,bytes([mask,live,255,0]))
    print('diag', [hex(k) for k in [0xf0bc28,0xf0bd6a,0xf0bd72,0xf0b447,0xf0b119,0xf0ac72] if k in hit])



def gap(case,lib,p,d,count,hit):
    import lower_gap as g
    assert (g.here/'gap.inc').read_text()==g.generate()
    sizes=Counter();tables={};locs=set()
    for pg,pc,op,a,data,kind in g.baseline():
        i=off(pg,pc)
        assert p[i:i+len(data)]==data
        sizes[kind]+=len(data)
        if kind=='table':tables[pg,pc-2]=a
        elif kind=='instruction':locs.add((pg,pc))
        else:assert data==b'\x00\xa7'
    assert sizes==dict(instruction=486,table=144,marker=6)
    done=set();branches={}
    for group in g.blocks():
        pg,start=group[0][:2]
        ends=set()
        tab=tables.get((pg,start))
        for i in (range(len(tab)) if tab else range(16)):
            m=fixture(p)
            val=2*i if tab else (0,1,2,3,4,6,7,8,9,12,100,0x7fff,0x8000,0xffff,0xfffe,0x4000)[i]
            rng=random.Random(start*100+i)
            for j in range(0x1b31,0x1c16):m[j]=rng.randrange(256) if i or start in (0x9467,0x96a3,0x9627) else 0
            put(m,0x1b2f,0x3000)
            m[0x3000]=1+i%2;m[0x3012]=2;m[0x3077]=1
            m[0x3f00:0x3f16]=rng.randbytes(22) if i else bytes(22)
            put(m,0x3f06,0x3200)
            if start==0x83ff and not i:put(m,0x1b39,1)
            if i==1:
                if start==0xa5ee:m[0x1b45]=25
                if start==0xa5f5:val=31
                if start==0xa7a6:m[0x1b85]=11
                if start==0xa62a:m[0x3f00]=1
                if start==0x9627:m[0x3f0a]=1
            a=m[:]
            label=(hex(pg),hex(start),i)
            try:ref=run(p,pg,start,m,val,y=0x3100,isolated=len(group)+(62 if start==0x9e44 else 0))
            except Exception as exc:raise ValueError(label) from exc
            out=(c.c_uint16*5)()
            assert lib.gap_test(buf.from_buffer(a),p,(pg<<16)+start,val,out)==0,label
            assert tuple(out)==ref,(label,tuple(out),ref)
            m[0x3d00:ref[4]]=a[0x3d00:ref[4]] # Discard popped stack scratch only
            assert m==a,(label,[(hex(k),m[k],a[k]) for k in range(65536) if m[k]!=a[k]][:10])
            ends.add(ref[0])
            if start==0x9e44:assert m[0x1b84:0x1bc4]==m[0x1b44:0x1b84] and ref[0]==0x9e53
            if tab:assert ref[0]==tab[i]
            count['gap_table' if tab else 'gap_local']+=1
        if not tab:
            done.update((pg,row[1]) for row in group)
            if 'goto' in group[-1][-1] and 'if(' in group[-1][-1]:branches[hex(start)]=len(ends)
    assert done==locs and len(branches)==21 and all(n==2 or k=='0x9e44' for k,n in branches.items())
    print("Local blocks",len(done),sizes,branches)



def crc4(data):
    crc=0
    for b in b'\x02\x00'+data:
        crc^=b<<8
        for _ in range(8):
            crc=((crc<<1)^(0x90d9 if crc&32768 else 0))&65535
    return crc

def persistence(case,lib,p,d,count,hit):
    def boot(raw,status=5):
        m=fixture(p);a=buf.from_buffer(m)
        copy=(c.c_ubyte*32768).from_buffer(raw)
        assert lib.follow_boot(a,p,copy)==status
        return m,a,copy
    def commit(raw,m,a,copy,cfg):
        # Independent expected journal with two 50-record views.
        before=raw[:];block=m[0x37ac:0x3934]
        page=m[0x2e54];slot=m[0x2e53]
        assert bytes(m[0x137c:0x137f])==cfg and m[0x136d]==1
        keys=[]
        for j in range(3):
            old=block+struct.pack('>H',crc4(block))+b'\xff'*6
            block[377+3*j:380+3*j]=cfg
            new=block+struct.pack('>H',crc4(block))+b'\xff'*6
            for offset in (0,51):
                for k in range(50):
                    v=new[k*8:k*8+8]
                    if v==old[k*8:k*8+8]:continue
                    at=0x606+page*256+slot*10
                    assert before[at:at+10]==bytes([255])*10
                    before[at:at+10]=struct.pack('>H',offset+k)+v
                    keys.append(offset+k)
                    slot+=1
                    if slot==25:page+=1;slot=0
        reference=stock_commit(p,m[:],raw[:])
        assert reference==before,[(hex(k),reference[k],before[k]) for k in range(len(raw)) if reference[k]!=before[k]][:12]
        n=lib.follow_commit(a,p,copy)
        assert n==len(keys) and before==raw and m[0x1380]==4,(n,keys)
        reboot,_,_=boot(raw)
        assert reboot[0x37ac:0x3934]==block and reboot[0x3200:0x3203]==cfg
        assert reboot[0x2e53:0x2e55]==bytes([slot,page])
        count['persist_reboot']+=1
    for bit in (0,1):
        raw=bytearray(d)
        for n in (0,10,11,255,10,11):
            m,a,copy=boot(raw)
            old=bytes(m[0x3200:0x3203])
            for x in (0,1,1,0,bit):
                assert lib.peripheral_panel(a,0x4f1,bytes([0,0,0,x]),4)==0
                assert lib.peripheral_panel(a,0x88b4,b'',0)==0
                assert m[0x2a4a]==x and not m[0x136d]
            for _ in range(n):assert lib.peripheral_panel(a,0x428,bytes([bit*255])*8,8)==0
            for _ in range(52):assert lib.peripheral_panel(a,0x9bc7,old,3)==0
            cfg=b'\x43\x01'+bytes([1 if n>10 else 2])
            if old==cfg:
                assert not m[0x136d]
                count['persist_no_change']+=1
            else:commit(raw,m,a,copy,cfg)
    # Independent configuration-service boundary, no assumption about sender.
    for key in (224,209):
        for kind in (1,2):
            raw=bytearray(d);m,a,copy=boot(raw)
            m[0x1176]=2;m[0x1177]=int(kind==1)
            put(m,0x3000,0x3100);put(m,0x3002,2 if key==224 else 3)
            m[0x3100:0x3104]=bytes([key,6,255,0] if key==224 else [key,68,6,255])
            assert lib.source_setting(a,0x3000,20,0x3200,0)==120
            for _ in range(3):lib.source_task(a,0)
            cfg=bytes([67 if key==224 else 68,6,kind])
            commit(raw,m,a,copy,cfg)
    raw=bytearray(d);m,a,copy=boot(raw)
    raw[0x23c6:0x23ce]=bytes(8)  # payload only, ID remains erased
    after,_,_=boot(raw)
    assert after[0x3200:0x3203]==m[0x3200:0x3203]
    raw[0x23c4:0x23c6]=b'\x00\x2f'
    boot(raw,-5)
    count['persist_torn']+=2

def verify_followup(case,lib,p,d,count,hit):
    gap(case,lib,p,d,count,hit)
    diagnostics(case,lib,p,d,count,hit)
    statuses(case,lib,p,d,count,hit)
    persistence(case,lib,p,d,count,hit)



def statuses(case,lib,p,d,count,hit):
    base=fixture(p)
    i=off(240,32768);base[32768:49152]=p[i:i+16384]
    base[0x2108:0x210c]=b'\xff'*4
    base[0x2118]=1
    for j,ch in enumerate([1,4,2,3,7,10,8,9,6,11]):
        assert base[0x67a2+2*j]==ch
        idx=base[0x67a3+2*j]
        assert [base[0x67b7+13*k+idx] for k in range(4)]==[j+(0 if j<4 else 20)+k*6 for k in range(4)]
    # Group identifiers use three descriptors. Exercise the real group
    # table with all admission masks closed. No unsupported handler is faked.
    for key in range(74,94,2):
        m=base[:];m[0x2108:0x210c]=bytes(4)
        case(0xf0bc28,m,key,b'\x01')
        assert not any(m[0x225f:0x2379])
    for key in range(48):
        ptr=0x225f+key*3
        spec=0x9e81+key*12
        assert base[0x9d3c+key]==key and base[spec+4]>>4==1
        for flags in range(256):
            m=base[:];m[ptr+2]=flags
            assert case(0xf0bd6a,m,key)&255==(2 if flags&4 else 1 if flags&2 else 0)
            assert case(0xf0bd72,m,key)&255==int(bool(flags&8))
        for mode in (0,2,3):
            for slot in (0,4,5):
                m=base[:];m[0x20ce:0x2105]=bytes([255])*55
                if slot<5:m[0x20ce+11*slot]=key
                if slot==4:m[ptr+2]=8
                case(0xf0a90a,m,key,bytes([mode]))
        required=int.from_bytes(base[spec:spec+4],'big')
        for mask in (0,required,required&(required-1),0xffffffff):
            m=base[:];m[0x2108:0x210c]=mask.to_bytes(4,'big')
            for active in (1,)*8+(0,)*8:
                case(0xf0bc28,m,key,bytes([active]))
                if mask&required!=required:assert m[ptr:ptr+3]==bytes(3)
                elif active:assert m[ptr+2]&16
        assert m[ptr:ptr+2]==bytes(2)
    import lower_decision
    for (pg,pc),start,tag,op,a in lower_decision.parse('followup'):
        if tag in ('dispatch','diag_bits','diag_pending','diag_level','diag_key'):
            assert (pg<<16)+pc in hit,(tag,hex(pc))
    assert {0xf0bc28,0xf0bd6a,0xf0bd72,0xf0b447,0xf0b119,0xf0ac72}<=hit



def stock_commit(p,m,raw):
    """Second, ROM-driven oracle. Mock ready pages, scheduler ticks and peripheral status."""
    pending=None;packet=[0]*6
    def step(pg,pc,s,v):
        nonlocal pending
        if pg!=226:return
        if pending==262:
            if m[262]&128:
                addr=packet[1];n=m[258]-1
                assert packet[0]==0x1110 and 1<=n<=4 and 0x600<=addr<=0x29fe
                assert raw[addr:addr+2*n]==b'\xff'*(2*n)
                for j in range(n):put(raw,addr+2*j,packet[j+2])
            m[262]=128
        if pending in (266,267):packet[m[258]]=word(m,266)
        i=off(pg,pc)
        pending=word(p,i+1) if p[i] in [0x7b,0x79,0x7c,0x7d,0x7e] else word(p,i+3) if word(p,i) in (0x180d,0x1805) else None
    def shadow(dest,s):
        m[dest:dest+392]=m[0x37ac:0x3934];return 0
    run(p,224,0x8dbe,m,stop={(224,0x8e76)})
    for j in range(4):
        run(p,224,0x8d9f,m,stop={(224,0x8d9c),(224,0x8e76)},hooks={(227,0xbce0):0})
        if j==3:break
        m[0x2bf3]=4;m[0x2bf7]=1;m[262]=128
        for side in range(2):
            run(p,246,0x8d48,m,hooks={(245,0x8968):shadow,(245,0x893b):0},
                observe=step,image=raw,fault=-1)
        m[0x2bd7]=0
    assert m[0x1380]==4
    return raw

