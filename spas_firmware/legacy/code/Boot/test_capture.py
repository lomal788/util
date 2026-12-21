"""8 channels x 10 states x 12 boundary inputs x two port states."""
import ctypes as c
from cpu import run,word,put

def test(lib,p,base,rng):
    func=lib.boot_capture
    func.argtypes=[c.c_void_p,c.c_size_t,c.c_uint]
    def buf(m):return (c.c_uint8*len(m)).from_buffer(m)
    assert func(buf(base),65536,8)==-1
    assert func(buf(base),65535,0)==-1
    count=0
    for ch in range(8):
        pc=word(base,0x7fee-2*ch)
        for stage in [0,1,2,3,4,5,6,7,8,255]:
            for delta in [0,20,21,22,3220,3221,3222,13140,13141,13142,65534,65535]:
                for port in [0,255]:
                    m=base[:]
                    m[0x240]=port
                    put(m,0x359a,0)
                    put(m,0x1022,65535)
                    put(m,0x102e,65000)
                    put(m,0x50+ch*2,65000+delta)
                    put(m,0x3578,0x3000)
                    m[0x102c]=1
                    m[0x3000:0x3040]=rng.randbytes(64)
                    m[0x3007+8*ch]=stage
                    n=m[:]
                    run(p,255,pc,m)
                    assert func(buf(n),65536,ch)==1
                    assert m==n,(ch,stage,delta,port,[(hex(i),m[i],n[i]) for i in range(len(m)) if m[i]!=n[i]][:5])
                    count+=1
        for stop,enable,limit in [(1,1,200),(0,0,200),(0,1,99)]:
            m=base[:]
            put(m,0x359a,stop);put(m,0x1022,limit);m[0x102c]=enable
            put(m,0x102e,65535);put(m,0x50+ch*2,99)
            n=m[:];run(p,255,pc,m)
            assert func(buf(n),65536,ch)==0 and m==n
            count+=1
    print(count,'ECT RAM comparisons OK')

