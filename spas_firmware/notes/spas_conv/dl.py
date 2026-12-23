import cg,sys
import pickle; I=pickle.load(open('inst.pkl','rb'))
G=lambda s:0x400000|int(s.split(':')[0],16)<<14|(int(s.split(':')[1],16)&0x3fff)
def show(a):
    s,c=cg.fn(I,G(a)); out=[];p=None
    for g in sorted(s):
        out.append(('\n%04X: '%int(cg.pa(g)[3:],16) if p!=g or not out else ' | ')+I[g][0].replace('0x','')); p=g+I[g][1]
        if I[g][0].split()[0] in('BRA','RTS','RTC','JMP') or I[g][0][0]=='B' and I[g][0][:3] not in('BSE','BCL','BIT') or I[g][0].startswith(('LB','DB','TB','IB')): p=None
    print('==',a,''.join(out))
if __name__=='__main__':
    for a in sys.argv[1:]: show(a)
