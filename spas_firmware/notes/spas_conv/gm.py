import re,glob,collections
R='E:/programming/python/util/spas_firmware/lib/spas_core/'
W=collections.defaultdict(set); RD=collections.defaultdict(set); NV=collections.defaultdict(set); F={}
for f in glob.glob(R+'*.c'):
    b=f.replace('\\','/').split('/')[-1]; s=open(f,encoding='utf-8').read()
    for m in re.finditer(r'^(?:static )?[\w\*]+ \**(\w+)\(([^\n;]*)\)\n?\{(.*?)^\}',s,re.M|re.S):
        n,bd=m[1],m[3]; F[n]=(b,bd)
        for w,a in re.findall(r'\b(ks[bwl]|kset|kclr)\((0x[0-9A-F]{4})\b',bd):
            for i in range({'ksb':1,'ksw':2,'ksl':4}.get(w,1)): W[int(a,16)+i].add(n)
        for w,a in re.findall(r'(?<!s)\b(k[bwl])\((0x[0-9A-F]{4})\b',bd): RD[int(a,16)].add(n)
        for a in re.findall(r'\*?\*?km\((0x[0-9A-F]{4})\)',bd): W[int(a,16)].add(n+'*')
        for a in re.findall(r'NV_BASEP\)(?: \+ k\d* \* \d)? \+ (\d+)',bd): NV[n].add(int(a))
def nm(n):
    p=re.match(r'([a-z]\d)_([0-9a-f]{4})',n); return (p[1]+':'+p[2]).upper()+n[7:] if p else n
if __name__=='__main__':
    A='242E 242B 242C 2430 330C 3293 31A1 30AF BB4F BB50 BB4D BB4E BB51 BB52 BB53 BB54 BB55 BB56 2435 2437 2439 243B 2404 AEC6 AEC7 AEC8 AEC4 AE86 AE87 AE88 AE8E AE8F 18C9 18CA 18D1 18D4 1B85 1BC7 1BDA 1BDF 1BE8 1BE9 2A33 BB4A BB48 BB38 BB43 33BB BB44 AEB3 A42A BB61 BB47 BB4C BB73 A437 A436 33F4 AC5A 359C BB6F BB71 BB5D BB57 26F6 2CB7 2A44'.split()
    for a in A: print(a,', '.join(nm(x) for x in sorted(W[int(a,16)])))
    print(sorted((nm(k),sorted(v)[:12]) for k,v in NV.items() if re.match('[a-z]\d_',k) and F[k][0][:2] in('pd','st','ge')))
