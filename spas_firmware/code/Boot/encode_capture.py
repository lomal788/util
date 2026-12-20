"""Assemble eight unrolled capture handlers from their common structure."""
def handlers():
    for ch,address in enumerate([0xc51d,0xc623,0xc729,0xc845,0xc961,0xca7d,0xcb99,0xccb5]):
        blob=bytearray()
        marks={}
        patch=[]
        def emit(*xs):blob.extend(xs)
        def word(v):blob.extend(v.to_bytes(2,'big'))
        def mark(name):marks[name]=len(blob)
        def branch(op,name,long=False):
            if long:emit(24)
            emit(op)
            patch.append((len(blob),2 if long else 1,name))
            emit(0)
            if long:emit(0)
        def idx(i):
            k=ch*8+i
            if k<16:emit(64+k)
            else:emit(232,k)
        def ack():emit(0xc6,1<<ch,0x7b,0,0x4e)
        def edge(setbit,mask=1):
            emit(28 if setbit else 29,0,0x4b-ch//4,mask<<(2*(ch%4)))
        def save(i,wide=False):
            emit(24,1 if wide else 9)
            idx(i);word(0x1032 if wide else 0x1031)
        def delta(src,dest):
            emit(0xdc,0x32,0xa3);idx(src)
            emit(73,73,73,0x5c,0x32,0x8c,0,255)
            branch(35,'fit'+str(dest))
            emit(198,255,107);idx(dest);emit(11)
            mark('fit'+str(dest))
            emit(107);idx(dest);emit(11)
        emit(0xfc,0x35,0x9a);branch(38,'disabled',True)
        emit(0xfc,0,0x50+2*ch,0x93,0x2e,0x5c,0x32,0x9c,0x22)
        branch(34,'skip');emit(0xd6,0x2c);branch(38,'compute')
        mark('skip');ack();emit(11)
        mark('compute');emit(0xdc,0x32,0xc3);word(65536-21)
        emit(0x5c,0x32,0x8c);word(3200);branch(34,'large')
        emit(*([73]*5));branch(32,'store')
        mark('large');emit(0x8c);word(13120);branch(34,'limit')
        emit(*([73]*6),0xc3,0,50);branch(32,'store')
        mark('limit');emit(198,255)
        mark('store');emit(0x5b,0x31);ack()
        emit(0xfd,0x35,0x78,98);idx(7);emit(230);idx(7)
        emit(135,83,193,7);branch(36,'default',True)
        emit(89,5,255)
        for j in range(7):
            patch.append((len(blob),0,j));word(0)
        mark(0);save(3,True);save(1);edge(True)
        emit(0xf6,2,64,197,1<<ch);branch(39,'end',True)
        emit(98);idx(7);ack()
        mark(1);delta(3,0)
        mark(2);save(2);emit(0xdc,0x32,108);idx(5)
        emit(163);idx(3);emit(92,50,108);idx(3);emit(11)
        mark(3);delta(5,6)
        mark(4);save(3);save(4,True);emit(11)
        mark(5);edge(False);delta(4,5)
        mark(6);save(4);emit(11)
        mark('default');emit(214,49,193,8);branch(36,'high')
        emit(198,8);mark('high');emit(107);idx(7);edge(False,3);emit(11)
        mark('disabled');edge(False,3);ack();mark('end');emit(11)
        for pos,n,label in patch:
            if n:blob[pos:pos+n]=(marks[label]-pos-n).to_bytes(n,'big',signed=True)
            else:blob[pos:pos+2]=(address+marks[label]).to_bytes(2,'big')
        yield 255,address,'ect_channel_'+str(ch),blob
