"""Local cross-check. This compares definitions, never sends CAN frames."""
import csv,hashlib,re
from pathlib import Path
here=Path(__file__).resolve().parent
docs=here.parents[1]/'docs'
p=(here.parent/'input/P-Flash.bin').read_bytes()
if hashlib.sha256(p).hexdigest()!='2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b':
    raise ValueError('unexpected firmware')
def be(t):return int.from_bytes(p[t:t+2],'big')
rx={be(0x57dd8+2*i)>>5:(p[0x57df4+i],be(0x57e02+2*i)) for i in range(14)}
if len(rx)!=14 or rx.get(0x4f1)!=(4,0x3676):raise ValueError(rx)
signals={'CF_Clu_PasSpkrLvNValueSet','CF_Gway_PasSpkrLvRValue','CF_Spas_PasVol','CF_Clu_CluInfo'}
rows=[]
for name in ('hyundai_2015_ccan','hyundai_can'):
    source=docs/'SensorMap'/(name+'.dbc')
    matched=set()
    for line in source.read_text(errors='replace').splitlines():
        msg=re.match(r'BO_ (\d+) (\w+): (\d+) (\w+)',line)
        if msg:mid,frame,dlc,sender=msg.groups()
        sig=re.match(r'\s*SG_ (\w+)\s*:\s*(\d+)\|(\d+)@',line)
        if sig and sig[1] in signals:
            matched.add(sig[1])
            key=int(mid)
            entry=rx.get(key)
            rows.append([source.name,f'{key:03X}',frame,sender,dlc,*sig.groups(),
                         entry[0] if entry else '',f'{entry[1]:04X}' if entry else '',
                         'same ID and length' if entry and entry[0]==int(dlc) else 'length differs' if entry else 'absent'])
    if matched!=signals:raise ValueError((name,signals-matched))
with (docs/'StockStudy2/menu_comparison.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow('file ID message sender dbc_DLC signal start width firmware_RX_DLC RAM comparison'.split())
    w.writerows(rows)
for r in rows:print(*r)
