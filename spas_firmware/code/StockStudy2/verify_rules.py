"""Independent re-expression of three complete interior branches, PC tests only."""
from verify_choices import *
import sys,hashlib,itertools
if not __debug__:raise RuntimeError('Assertions required')
root=Path(__file__).resolve().parent
p=(root.parent/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
dll=c.CDLL(sys.argv[1])
cases=Counter()
def test(pg,pc,ends,fields):
    m=fixture(p)
    m[0x1b30:0x1c10]=bytes(range(224))
    m[0x33c8:0x33d9]=bytes([255])*17
    for at,val in fields.items():
        if at in (0x1b45,0x1be8):m[at]=val
        else:put(m,at,val)
    a=m[:]
    end=run(p,pg,pc,m,stop={(pg,x):0 for x in ends})[1]
    nextpc=dll.candidate_rule(buf.from_buffer(a),pg*65536+pc,word(a,0x3f04))
    assert end==nextpc,(pc,fields,end,nextpc)
    check(m,a,(pc,fields))
    cases[f'{pg:02X}:{pc:04X} -> {end:04X}']+=1
bounds=(-32768,-1,0,1,32767)
for value,x,y in itertools.product((0,0x3fff,0x4000,0x4001,0xbfff,0xc000,0xc001,0xffff),bounds,bounds):
    test(231,0x9e2f,[0x9e59,0x9eb6],{0x1bcc:value,0x1bc8:x,0x1b82:y})
for value,kind,flag in itertools.product((-32768,-1,0,199,200,201,32767),range(256),(0,1,2,255)):
    test(231,0xa5e6,[0xa638],{0x1bda:value,0x1b45:kind,0x1be8:flag})
for x,y,denom,base in itertools.product(bounds,bounds,(-32768,-99,-1,1,99,32767),bounds):
    test(230,0x83ff,[0x8485],{0x3f04:x,0x1bf4:y,0x1b39:denom,0x1b41:base})
print(cases)
print('PASS',sum(cases.values()),'independent C cases. Excluded from main coverage.')

