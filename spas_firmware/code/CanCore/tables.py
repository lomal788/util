"""Emit the wire/RAM cross-reference only after checking independently
constructed table bytes. Data counts are separate from instruction coverage."""
import csv,hashlib
from pathlib import Path
if not __debug__:raise RuntimeError('enable assertions')
root=Path(__file__).resolve().parents[1]
p=(root/'input/P-Flash.bin').read_bytes()
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
rx=[0x7df,0x7b1,0x690,0x580,0x4f1,0x4b1,0x47f,0x43f,0x428,0x392,0x350,0x220,0x1f1,0x153]
dlc=[8,8,6,1,4,8,1,2,8,8,8,8,8,8]
dst=[0,0,0x36ad,0x36bb,0x3676,0x36b3,0x367a,0x36ab,0x3683,0x36cc,0x36bc,0x36c4,0x367b,0x3693]
pre=[0xf69a74,0xf692ef]+[0]*12
after=[0,0,0xf4a731,0xf4a9b1,0xf4aad1,0xf4a9f2,0xf4aac6,0xf4a6b7,0xf4a9e7,0xf4ab20,0xf4a760,0xf4a863,0xf4a7a9,0xf4a92a]
tx=[0x7b9,0x68d,0x68c,0x68b,0x68a,0x65f,0x65e,0x65d,0x65c,0x505,0x390]
src=[0x36a3,0x370c,0x3704,0x36fc,0x369b,0x36f4,0x36ec,0x36e4,0x36dc,0x368b,0x36d4]
done=[0xf698b3]+[0xf4a3be]*8+[0xf4a3c8,0xf4a3c3]
def words(vals):return b''.join(v.to_bytes(2,'big') for v in vals)
def far(vals):return b''.join(words([v&65535])+bytes([v>>16,0]) for v in vals)
def flags(n,k):return bytes(max(i-k,0)//8 for i in range(n))+bytes([0]*k+[1<<(i%8) for i in range(n-k)])
data=words(v<<5 for v in tx)+bytes([8]*11)+words(src)+far(done)+bytes([4]+[1]*10)+flags(11,1)
assert len(data)==0x7dd8-0x7d54
data+=words(v<<5 for v in rx)+bytes(dlc)+words(dst)+far(pre)+far(after)+flags(14,2)
assert len(data)==0x7eaa-0x7d54
data+=bytes.fromhex('00 01 04 84 80 2b 85 20 ff ff ff 8f 00 00 00 00 72 90 04 0a 89 66 d3 f4')
data+=words(1<<i for i in range(16))+bytes([255]+[i.bit_length()-1 for i in range(1,16)])
data+=bytes([5,7,3,1,2,4,255,0,1,0,2,0,1,0])
assert len(data)==0x7f00-0x7d54 and data==p[0x57d54:0x57f00]
rows=[['direction','index','ID_hex','DLC_or_RX_min_and_copy','RAM','flag_byte','flag_mask','pre','callback']]
def fmt(v):return f'{v>>16:02X}:{v&65535:04X}' if v else ''
for typ,ids,lens,buffers,callbacks,k,base in [('RX',rx,dlc,dst,after,2,0x372e),('TX',[*tx],[8]*11,src,done,1,0x3730)]:
    for i,v in enumerate(ids):
        j=i-k
        rows.append([typ,i,f'0x{v:03X}',lens[i],f'0x{buffers[i]:04X}' if buffers[i] else '',
                     f'0x{base+j//8:04X}' if j>=0 else '',f'0x{1<<(j%8):02X}' if j>=0 else '',
                     fmt(pre[i]) if typ=='RX' else '',fmt(callbacks[i])])
with (root.parent/'docs/CanCore/routes.csv').open('w',newline='',encoding='utf-8-sig') as f:csv.writer(f).writerows(rows)
print('PASS FD:7D54-7EFF',len(data),'table bytes',hashlib.sha256(data).hexdigest())
slots=[0,3,6,9,12,15,16,19,22,25,28,31]
wires=[8,0,2,3,1,11,12,4,13,14,5,15]
mapping=bytes(slots.index(i) if i in slots else 0 for i in range(32))
masks=words(1<<wires[slots.index(i)] if i in slots else 0 for i in range(32))
assert mapping==p[0x56aa8:0x56ac8] and masks==p[0x56b28:0x56b68]
with (root.parent/'docs/CanCore/ultrasound.csv').open('w',newline='',encoding='utf-8-sig') as f:
    w=csv.writer(f);w.writerow(['descriptor_ID','logical_index','mask','history_RAM'])
    for j,i in enumerate(slots):w.writerow([i,j,f'0x{1<<wires[j]:04X}',f'0x{0x3582+2*j:04X}'])
print('PASS FD:6AA8,6B28',len(mapping+masks),'descriptor bytes')
