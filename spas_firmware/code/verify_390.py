from pathlib import Path
from hashlib import sha256
from math import sin, pi
from struct import unpack_from

# Read only the two analysis copies. All offsets below are binary file offsets.
root = Path(__file__).resolve().parent / 'input'
p, d = [(root / (name + '-Flash.bin')).read_bytes() for name in ('P','D')]
def check(ok, name):
    if not ok:
        raise ValueError(name)
    print('PASS', name)

check(len(p) == 393216 and sha256(p).hexdigest() == '2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b', 'P-Flash')
check(len(d) == 32768 and sha256(d).hexdigest() == '4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d', 'D-Flash')

def u16(i):
    return unpack_from('>H',p,i)[0]

for i, mid, buf in [(9,0x505,0x368b),(10,0x390,0x36d4)]:
    check((u16(0x57d54+2*i)>>5,p[0x57d6a+i],u16(0x57d75+2*i)) == (mid,8,buf),hex(mid)+' TX')
for i, mid, buf, fn in [(9,0x392,0x36cc,0xab20),(12,0x1f1,0x367b,0xa7a9)]:
    check((u16(0x57dd8+2*i)>>5,u16(0x57e02+2*i),u16(0x57e56+4*i),p[0x57e58+4*i]) == (mid,buf,fn,0xf4),hex(mid)+' RX')

# These checks confirm locations and instruction sequences, not execution.
for loc, pattern in [
    (0x45095,'4a81b6f7 4a9daaf4'), (0x31daa,'4a9e88f4'),
    (0x31ea0,'4aa6e5f9 6c80 7b36d5 7a36d6'),
    (0x466eb,'4a82f9f7'), (0x3c2f9,'18fcbb48 0a'),
    (0x3c2e4,'4a935ef8 4a9413f8 187cbb48'), (0x41413,'fc33f4 0a'),
    (0x41406,'1805e82533f4 187933f6'), (0x3c1d4,'c602 4a969af9 6cf030 6cf025'),
    (0x32c63,'18782a88 fc2a88 ce0003 1810 7e2a88'),
    (0x456d8,'cd0003 13 ce0002 1815 6e80'),
    (0x3f93b,'4aa2e5f4 187cbb59'),(0x3fc9a,'18fcbb59 0a'),
    (0x3281c,'1844 46 56'), (0x4120d,'4a8780f8 4a8934f8 7c33f4'),
    (0x413f2,'4a8780f8 4a8934f8 7c33f4'),
    (0x40804,'ec44 4aa1a9f7'),(0x40868,'ec44 4aa1a9f7')]:
    check(p.startswith(bytes.fromhex(pattern),loc),hex(loc))
check(unpack_from('>4f',p,0x570d1) == (0,1,8,100),'float constants')
table = unpack_from('>129h',p,0x574f9)
err = max(abs(v-16384*sin(pi*i/256)) for i,v in enumerate(table))
check(err < 0.51, f'quarter sine |max error|={err:.6f}')
sets = []
for i in range(0,len(p)-0x5b8):
    if p.startswith(bytes.fromhex('0000 0064 012c 01f4 0320'),i+0x477):
        a,b= [unpack_from('>38H',p,i+j) for j in (0x4d6,0x522)]
        if all(t[0]==0 and all(l<r for l,r in zip(t,t[1:])) for t in (a,b)):
            sets.append(i)
check(len(sets)==9 and len({p[i+0x477:i+0x4c7] for i in sets})==1,'9 candidate blocks share 8 rows')
print('Static checks only. Runtime selection and physical units are not proven.')

