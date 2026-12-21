"""Re-decode each private journal after cold boot and check actual selection order."""
from verify_choices import *
from verify_followup import stock_commit
import csv,hashlib,sys
if not __debug__:raise RuntimeError('Assertions required')
root=Path(__file__).resolve().parent
p,d=[(root.parent/'input'/(x+'-Flash.bin')).read_bytes() for x in 'PD']
assert hashlib.sha256(p).hexdigest()=='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'
assert hashlib.sha256(d).hexdigest()=='4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d'
lib=c.CDLL(sys.argv[1])
def boot(raw):
    m=fixture(p);a=buf.from_buffer(m)
    copy=(c.c_ubyte*32768).from_buffer(raw)
    assert lib.follow_boot(a,p,copy)==5
    return m,a,copy
def order(raw):
    m,a,_=boot(raw)
    cfg=bytes(m[0x3200:0x3203])
    out=(c.c_ubyte*13)()
    assert run(p,224,0x8000,m,0x3200,bytes.fromhex('136f'))&255==1
    assert lib.choices_unpack(out,cfg)==1 and m[0x136f:0x137c]==bytes(out)
    result=[]
    for index in [1,2]:
        m[0xac4c]=index
        run(p,241,0x89a0,m,stop={(241,0x89e0)}) # actual E0 getters
        assert lib.mode_recode(index,out[8],out[1])&65535==m[0xac4c]*256+m[0xac4b]
        result.append(m[0xac4b])
    assert result==([4,3] if cfg[1]&6==6 else [3,4])
    return cfg.hex(),*result
journal=[];orders=[]
for setting in [None,*range(8)]:
    raw=bytearray(d);m,a,copy=boot(raw)
    if setting is None:
        for i in range(11):assert lib.peripheral_panel(a,0x428,bytes(8),8)==0
        for i in range(52):assert lib.peripheral_panel(a,0x9bc7,bytes(m[0x3200:0x3203]),3)==0
    else:
        m[0x1176]=2;m[0x1177]=1
        put(m,0x3000,0x3100);put(m,0x3002,2)
        m[0x3100:0x3103]=bytes([224,setting,255])
        assert lib.source_setting(a,0x3000,20,0x3200,0)==120
        for _ in range(3):lib.source_task(a,0)
    assert m[0x136d]==1
    ref=stock_commit(p,m[:],raw[:])
    n=lib.follow_commit(a,p,copy)
    assert raw==ref and n>0
    name='428x11' if setting is None else 'object_'+str(setting)
    orders.append([name,n,*order(raw),sum(x!=y for x,y in zip(d,raw)),0])
    pos=0x23c4
    for seq in range(n):
        if pos%256==0:pos+=6
        assert d[pos:pos+10]==b'\xff'*10
        journal.append([name,seq+1,f'{pos:04X}',word(raw,pos),raw[pos+2:pos+10].hex(),ref[pos:pos+10].hex(),0])
        pos+=10
for name,cols,rows in [('mode_journal','case seq offset id_dec data original_execution differences',journal),
                       ('mode_reload','case records config output1 output2 changed_vs_backup differences_vs_execution',orders)]:
    with (root.parents[1]/'docs'/'StockStudy2'/(name+'.csv')).open('w',newline='') as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(cols.split());w.writerows(rows)
print('PASS reboot and mode',orders)

