import re,struct
S='C:/Users/lomal/AppData/Local/Temp/claude/s/620972912818/scratchpad/'
t=open('E:/programming/python/util/spas_firmware/test/test_vs_emu/geo_tab.inc',encoding='utf-8').read(); t=t[t.index('gc_fn[] = {'):]
G=[int(x,16) for x in re.findall(r'\{ (0x[0-9A-F]+)',t)]
d=open(S+'geo2.bin','rb').read(); o=open(S+'st/corp/geo.bin','wb'); L=4+6+0x5000; c={}
for i in range(0,len(d),L):
    k,sp,x,a,b=struct.unpack('<iHHBB',d[i:i+10]); c[G[k]]=c.get(G[k],0)+1
    o.write(struct.pack('<IHBBHHI',G[k],sp,a,b,x,0,0xFFFFFFFF)+d[i+10:i+L])
print(len(d)//L,c.get(0x7CAD6C),c.get(0x7C7048))
