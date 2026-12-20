"""Limited branch interpreter for the exact dump and selected routines.
No machine code from the dump is executed. External getters use test inputs.
Pass the path to the freshly built native C DLL (see verify.ps1).
"""
import ctypes as ct
from pathlib import Path
from itertools import product
from hashlib import sha256
from random import Random
import sys

p = (Path(__file__).resolve().parent.parent/'input'/'P-Flash.bin').read_bytes()
if sha256(p).hexdigest() != '2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b':
    raise ValueError("Unexpected P-Flash")
def offset(bank, pc):
    return 0x30000 + (bank-0xf4)*0x4000 + pc-0x8000
def word(i):
    return (p[i]<<8) | p[i+1]
for index, mid, buf, fn in [(2,0x690,0x36ad,0xa731),(5,0x4b1,0x36b3,0xa9f2),
                             (7,0x43f,0x36ab,0xa6b7),(6,0x47f,0x367a,0xaac6),
                             (3,0x580,0x36bb,0xa9b1),(4,0x4f1,0x3676,0xaad1)]:
    assert word(0x57dd8+2*index)>>5 == mid and word(0x57e02+2*index) == buf
    assert word(0x57e56+4*index) == fn and p[0x57e58+4*index] == 0xf4
print("PASS: RX table, 6 entries")
dll=ct.CDLL(str(Path(sys.argv[1]).resolve()))
u=ct.c_uint8
class Pair(ct.Structure):
    _fields_=[('group',u),('accepted',u)]
dll.gear_class.restype=Pair
for name in ('gear_receive','gear_get','reverse_get','gear_branch_b395','gear_bit_ab82',
             'direction_mode3','wheel_receive','field_47f','predicate_a37c','field_4f1','field_580'):
    getattr(dll,name).restype=u
dll.gear_tick.restype=None
def arr(*v):
    return (u*len(v))(*v)

def run(bank, start, ram, external, stop=(), b=0, stack=None):
    # Local stack slots are relative to the prologue. Only opcodes used here.
    pc=start
    s={} if stack is None else stack
    y=d=0
    z=carry=False
    def byte():
        nonlocal pc
        pc+=1
        return p[offset(bank,pc-1)]
    def addr():
        return (byte()<<8)|byte()
    def branch(taken):
        nonlocal pc
        rel=byte()
        if taken: pc += rel if rel < 128 else rel-256
    for _ in range(300):
        if pc in stop: return pc,b
        at=pc
        op=byte()
        if op==0x0a: return at,b
        if at==0xa4d5: s[4]=s[3]  # extra pushed byte before the nested call
        if op in (0x37,0x3b,0x31): continue
        if op==0x1b: byte()
        elif op==0x4a:
            sub,pg=addr(),byte()
            if (pg,sub)==(0xf6,0xa611): run(pg,sub,ram,external)
            elif (pg,sub)==(0xf6,0xa5d5): run(pg,sub,ram,external,b=s[3],stack={0:s[3],4:s[2]})
            elif pg==0xf4 and sub in (0xa633,0xa637): d=external[pg,sub]
            else: b=external[pg,sub]
        elif op in (0xc6,0xf6,0xe6,0xc4,0xca,0x53,0x54,0x52,0xc7):
            if op==0xc6: b=byte()
            elif op==0xf6: b=ram[addr()]
            elif op==0xe6:
                n=byte()
                b=s[byte() if n==0xf0 else n-0x80]
            elif op==0xc4: b &= byte()
            elif op==0xca: b |= byte()
            elif op==0x53: b=(b-1)&255
            elif op==0x52: b=(b+1)&255
            elif op==0x54: b >>= 1
            else: b=0
            z=b==0
        elif op==0x7b: ram[addr()]=b; z=b==0
        elif op==0x6b: s[byte()-0x80]=b; z=b==0
        elif op==0x69: s[byte()-0x80]=0; z=True
        elif op==0x79: ram[addr()]=0; z=True
        elif op==0x72:
            a=addr()
            ram[a]=(ram[a]+1)&255
            z=ram[a]==0
        elif op in (0xc1,0xf1,0xac,0x8c):
            lhs=b if op in (0xc1,0xf1) else d
            rhs=byte() if op==0xc1 else ram[addr()] if op==0xf1 else s[byte()-0x80] if op==0xac else addr()
            z,carry=lhs==rhs,lhs<rhs
        elif op==0xc5: z=(b & byte())==0
        elif op in (0x20,0x23,0x24,0x25,0x26,0x27):
            branch({0x20:True,0x23:carry or z,0x24:not carry,0x25:carry,0x26:not z,0x27:z}[op])
        elif op==0x04:
            mode=byte()
            assert mode in (0x01,0x21,0x41,0x61)
            if mode<0x40: b=(b-1)&255
            branch((b!=0)==bool(mode&32))
        elif op==0x18:
            sub=byte()
            if sub==0x0c:
                src,dst=addr(),addr()
                ram[dst]=ram[src]
            elif sub==0xf6: b=ram[addr()]; z=b==0
            elif sub==0x7b: ram[addr()]=b; z=b==0
            elif sub==0xfc: d=ram[addr()]
            elif sub==0xfd: y=ram[addr()]
            elif sub==0x7c: ram[addr()]=d
            elif sub==0x7d: ram[addr()]=y
            else: raise ValueError((hex(at),hex(sub)))
        elif op==0x19:
            v=byte()
            assert v==0x43 or (v==0xe9 and byte()==1)
            y+=3 if v==0x43 else -255
        elif op==0x6c:
            pos=byte()-0x80
            if at==0xb1f1: s[pos],s[pos+1]=0,b
            else: s[pos]=d
        elif op==0x87: d=b   # clra, A:B becomes B
        elif op==0x7c: ram[addr()]=d
        elif op==0xea: b |= s[byte()-0x80]
        elif op==0x1e:
            v,mask=ram[addr()],byte()
            branch((v&mask)==mask)
        elif op==0x55:
            carry,b=bool(b&128),((b<<1)|int(carry))&255
        elif op==0x59: d=b*2
        elif op==0x05:
            assert byte()==0xff
            pc=word(offset(bank,pc+d))
        elif op in (0x1c,0x1d):
            a,mask=addr(),byte()
            ram[a]=ram[a]|mask if op==0x1c else ram[a]&~mask
        else: raise ValueError((hex(at),hex(op)))
    raise ValueError("unexpected loop")

def compare():
    for raw,ready,cfg,prev in product(range(256), range(3), range(3), (0,7,14,15)):
        ext={(0xe0,0x92d4):ready,(0xe0,0x9775):cfg}
        m={0x36ac:raw,0x2a60:prev,0x2a7f:2}
        obj=arr(prev,2,0)
        run(0xf4,0xa6b7,m,ext,(0xa716,))
        assert dll.gear_receive(obj,0x43f,arr(0,raw),2,ready,cfg)
        assert obj[:2]==[m[0x2a60],m[0x2a7f]]
        m[0x36b2]=raw
        m[0x2a62]=1
        run(0xf4,0xa731,m,ext,(0xa74e,))
        assert dll.gear_receive(obj,0x690,arr(0,0,0,0,0,raw),6,ready,cfg)
        assert list(obj)==[m[0x2a60],m[0x2a7f],m[0x2a62]]
    print('PASS: 9216 pairs of 43F / 690 handler inputs')
    for raw in range(256):
        s={}
        run(0xf4,0xb1b0,{}, {}, (0xb1f3,),raw,s)
        c=dll.gear_class(raw)
        assert (s[0],s[1])==(c.group,c.accepted)
    for g,r,flag in product(range(16),range(4),range(4)):
        obj=arr(g,r,1)
        _,v=run(0xf4,0xa365,{0x2a60:g},{(0xf0,0xbd6a):flag})
        assert dll.gear_get(obj,flag)==v
        _,v=run(0xf4,0xa289,{0x2a7f:r},{(0xe0,0x98d4):flag})
        assert dll.reverse_get(obj,flag)==v
    print('PASS: 256 dispatch inputs and 256 getter pairs')
    for g,cfg,r,sr,sn,slow in product(range(16),range(2),*([range(2)]*4)):
        c=dll.gear_class(g)
        st={16:c.group if cfg else r,20:g,21:cfg,22:c.accepted}
        pc,_=run(0xf4,0xb35f,{}, {(0xf5,0xb288):sr,(0xf5,0xb28c):sn},(0xb387,0xb395),stack=st)
        assert dll.gear_branch_b395(g,cfg,r,sr,sn)==(pc==0xb395),(g,cfg,r,sr,sn,hex(pc),st)
        m={0x2cde:sr,0x2ce0:r,0x2ce3:0}
        run(0xf5,0xab82,m,{},(0xabaa,),stack={2:slow,7:g,8:cfg})
        assert dll.gear_bit_ab82(g,cfg,r,sr,slow)==bool(m[0x2ce3]&4)
    print('PASS: 512 pairs of downstream decisions')
    for v in range(256):
        m={0x367a:v,0x3679:v,0x36bb:v}
        run(0xf4,0xaac6,m,{})
        run(0xf4,0xaad1,m,{})
        run(0xf4,0xa9b1,m,{},(0xa9c6,))
        _,check=run(0xf4,0xa37c,m,{})
        assert dll.field_47f(v)==m[0x2a4b] and dll.predicate_a37c(m[0x2a4b])==check
        assert dll.field_4f1(v)==m[0x2a4a] and dll.field_580(v)==m[0x2a79]
        for invalid in range(16):
            pulses=[255 if invalid&(1<<j) else j+40 for j in range(4)]
            m={0x2a49:0,0x36b7:v}
            for j in range(4):
                m[0x36b3+j]=pulses[j]
                m[0x2a6e-2*j]=0
            s={0:0}
            run(0xf4,0xaa19,m,{},(0xaab4,),stack=s)
            w=arr(*([0]*7))
            ok=dll.wheel_receive(w,arr(*pulses,v,0,0,0),8,1)
            assert list(w)==[m[a] for a in (0x2a65,0x2a64,0x2a6e,0x2a6c,0x2a6a,0x2a68,0x2a49)]
            assert ok==(s[0]==0)
    print('PASS: 256 auxiliary input sets and 4096 wheel cases after integrity check')
    rng=Random(483)
    t=arr(*([0]*7))
    slots=(0x2ce1,0x2cde,0x2cda,0x2cdb,0x338c,0x338a,0x2cdd)
    m=dict.fromkeys(slots,0)
    for i in range(4000):
        g,cfg,r,lim=(rng.choice(x) for x in ((6,6,7,0),(1,1,0),(0,1,1),(0,1,2,5,255)))
        ext={(0xe0,0xa266):lim,(0xf4,0xa365):g,(0xe0,0x9775):cfg,(0xf4,0xa289):r}
        for pg,pc in ((0xf5,0xa639),(0xf5,0xa664),(0xf8,0x828b)): run(pg,pc,m,ext)
        dll.gear_tick(t,g,cfg,r,lim,lim)
        assert list(t)==[m[k] for k in slots],(i,list(t),m)
    print('PASS: 4000 timer steps')
    for left,right,r in product(range(4),range(4),range(2)):
        ext={(0xf4,0xa312):left,(0xf4,0xa316):right,(0xf7,0xbcbf):r}
        run(0xf6,0xa43c,m,ext)
        assert (dll.direction_mode2(left,right,r)&255)==m[0xbb38]
    print('PASS: all 32 mode 2 combinations')
    state=arr(1,1,0,0,0,0)
    slots=(0xbb37,0xbb38,0xbb41,0xbb42,0xbb3b,0xbb39)
    m=dict(zip(slots,state))
    for i in range(5000):
        left,right,r,flag=(rng.randrange(n) for n in (4,4,2,2))
        l,h=rng.randrange(255),rng.randrange(255)
        ext={(0xf4,0xa312):left,(0xf4,0xa316):right,(0xf7,0xbcbf):r,
             (0xf4,0xa633):l,(0xf4,0xa637):h,(0xf7,0xbcc4):flag}
        run(0xf6,0xa473,m,ext)
        assert dll.direction_mode3(state,arr(left,right,0,0,l,h,15),r,flag)
        assert list(state)==[m[k] for k in slots],(i,list(state),m)
    print('PASS: 5000 mode 3 transitions')

if __name__=='__main__':
    if not __debug__: raise RuntimeError("Run without -O")
    compare()

