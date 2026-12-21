"""Differential tests. ROM execution and C share initial data only."""
from machine import run,fixture,word,put
import random,struct,ctypes as c
from collections import Counter
from pathlib import Path
import sys

def verify_flow(lib,p,count):
    buf=c.c_ubyte*65536
    rng=random.Random(970041)
    pick=rng.choice
    def fresh():
        m=fixture(p)
        m[0x1000:0x3c00]=rng.randbytes(0x2c00)
        m[0xae00:0xaf00]=rng.randbytes(256)
        return m
    def compare(tag,initial,m,a,x=None,y=None,n=None):
        if x!=y or a[:0x3d00]!=m[:0x3d00] or a[0x4000:]!=m[0x4000:]:
            raise ValueError((tag,n,x,y,[(hex(i),initial[i],m[i],a[i]) for i in range(65536)
                if not 0x3d00<=i<0x4000 and m[i]!=a[i]][:12]))
        count[tag]+=1
    for i in range(200):
        m=fresh()
        m[0x242b]=i&1;m[0x2431]=i>>1&1;m[0x242c]=i%7
        a=m[:];old=m[:]
        lib.flow_primary_copy(buf.from_buffer(a))
        run(p,245,0x9e69,m,stop={(245,0x9e9d)})
        compare('primary_copy',old,m,a)
        m[0x3404]=i&1;a=m[:];old=m[:]
        lib.flow_other_copy(buf.from_buffer(a))
        run(p,244,0x91f1 if i&1 else 0x920e,m,stop={(244,0x9203),(244,0x9215)})
        compare('other_copy',old,m,a)
    for i in range(512):
        m=fresh();n=i%256 if i<256 else 1+3*(i%11)
        if i>=256:
            for j in range(10):
                struct.pack_into('>hB',m,0x3000+3*j,pick([-72,0,72,73] if i%3 else [0]),j if i%2 else pick([0,1,2,63,66]))
        a=m[:];old=m[:]
        v=lib.flow_profile(buf.from_buffer(a),bytes(m[0x3000:0x3100]),n)
        r=run(p,249,0xa76f,m,0x3000,bytes([n]))&255
        compare('profile_build',old,m,a,r,v,i)
    for i in range(2048):
        m=fresh()
        m[0x35ab]=i%8;m[0x35aa]=(i//8)%3;m[0x35a9]=pick([255,0,1,5,6,7])
        m[0x2a8c]=pick([2,3,4,5,6,7]);m[0x342d]=rng.randrange(11);m[0x342e]=rng.randrange(4)
        a=m[:];old=m[:]
        lib.flow_mdps(buf.from_buffer(a))
        run(p,249,0xa027,m)
        compare('mdps_state',old,m,a,n=(i,old[0x35a9:0x35ac].hex(),old[0x2a8c],old[0x342d:0x342f].hex()))
    for i in range(3072):
        m=fresh();m[0x342c]=1+i%3;m[0x342b]=(i//12)%3;m[0x342e]=i%4
        for j in (0x340f,0x3404,0x3410,0x3406,0x340e,0x18ca,0x18c9,0xaec6,0x1be9,0x242e,0xae8e):
            m[j]=rng.randrange(2)
        m[0x340f]=1;m[0x1bdf]=2;m[0x1bc7]=rng.randrange(5);m[0x1b85]=rng.randrange(6)
        m[0x342a]=rng.randrange(3)
        for j in (0x3411,0x3417,0x341d,0x3423):
            m[j]=rng.randrange(2);m[j+3]=rng.randrange(3);put(m,j+4,pick((0,1,2)))
        for j in range(6):m[0x3000+j]=rng.randrange(3 if j==5 else 2)
        if i%5==0:
            m[0x3000:0x3011]=bytes([1,1,1,1])+bytes(13)
            m[0x340e]=m[0x3406]=0;put(m,0x12cc,0)
        a=m[:];old=m[:]
        v=lib.flow_parking(buf.from_buffer(a),bytes(a[0x3000:0x3011]))
        run(p,248,0x9790,m,0x3000)
        compare('parking_state',old,m,a,m[0x342e],v,(i,m[0x342c],m[0x1bc7],m[0x1b85],m[0xae87],m[0x3000:0x3011].hex()))
    for i in range(720):
        m=fresh();x=pick([3001,3000,2800,2000,1100,1000,800,0,-1,rng.randint(-500,4000)])
        for j,cx,ax,bx in [(0x23e0,3000,3000,2000),(0x23d0,0,0,1000)]:
            struct.pack_into('>i6H',m,j,pick([1200,5000,3000,60000]),cx,500,ax,500,bx,600)
        for j in [0x23fa,0x23f0]:struct.pack_into('>Hii',m,j,rng.randrange(65536),0,rng.randint(-64000,64000))
        struct.pack_into('>4Hh',m,0x2435,0x23d8,0x23dc,0x23ec,0x23e8,x)
        m[0x2404]=1+i%2;m[0x242c]=i%7
        struct.pack_into('>5H5H',m,0x10c0,0,100,200,1000,1500,500,800,700,850,1050)
        put(m,0x10fd,2700);put(m,0x10d4,pick([0,50,300,500]))
        speed=pick([0,127,32768,65535,1300,2000,300])
        old=m[:];a=m[:]
        v=lib.flow_reference(buf.from_buffer(a),p,speed,c.byref(buf.from_buffer(a),0x3000))
        r=run(p,241,0xb52e,m,speed,bytes.fromhex('3000'))
        compare('reference_region_'+str(m[0x242c]),old,m,a,r,v,(i,x,speed,m[0x2404],m[0x3000:0x3006].hex()))
        m=old[:];m[0x242b]=pick([2,3]);m[0x2430]=i%2;m[0x2431]=int(i%7==0)
        struct.pack_into('>3H3B',m,0x10da,0,5000,32768,4,26,10)
        m[0x10f2]=i%2;previous=i%5;di=i%3
        sp=0x3ed0;m[sp]=previous;put(m,sp+15,i);put(m,sp+17,speed);m[sp+20]=di
        a=m[:];old=m[:]
        v=lib.flow_track(buf.from_buffer(a),p,speed,i,di,previous)
        run(p,241,0xb96a,m,stack_top=sp,stop={(241,0xbaa4)})
        compare('track_update',old,m,a,m[0x242b],v,(i,x,speed,di,m[0x242c],m[0x2430]))
        m=old[:]
        m[0xaeb3]=1;m[0xbb58]=2;m[0xbb60]=i&1
        m[0x242b]=i%6;m[0x3400]=1 if i%6==1 else (i//6)%2
        m[0x2a61]=0;m[0x2a7f]=(i//12)%2;m[0x1364]=0
        m[0x2432]=i%2;m[0x2434]=(i//12)%2
        src=0x330c if i&1 else 0x3293
        m[src]=m[0x2404];m[src+16]=int(i%11!=0)
        put(m,src+1,x);put(m,0xbb59,speed)
        if i%6==0:
            pos=0xd24f+((i//6)%9)*0x40a
            lib.flow_calibrate(buf.from_buffer(m),p[pos:pos+0x40a])
            m[0x1103]=(i//12)%2;put(m,src+23,300);put(m,src+19,(i*17)%8100);put(m,src+7,[0,200,0xfff0,16000][i//6%4])
        a=m[:];old=m[:]
        v=lib.flow_route(buf.from_buffer(a),p)
        run(p,245,0x9df5,m,stop={(245,0x9e9d)})
        compare('route_'+str(v),old,m,a,m[0x242b],v,(i,old[0x242b],m[0x242b],old[0x3400]))
    for rid in range(9):
        m=fixture(p);pos=0xd24f+rid*0x40a
        put(m,0x11f6,0x1800-0x234)
        m[0x1800:0x1c0a]=p[pos:pos+0x40a];a=m[:]
        lib.flow_calibrate(buf.from_buffer(a),p[pos:pos+0x40a])
        def load(d,t):
            i,n=(0x1088,109) if d==0x3e01 else (0x10f5,14)
            m[i:i+n]=m[d:d+n];return 0
        run(p,245,0x9c3a,m,stack_top=0x3e00,stop={(245,0x9daa)},hooks={(241,0xb82a):load,(241,0xb860):load})
        for i,n in [(0x1088,50),(0x10ba,73)]:
            assert m[i:i+n]==a[i:i+n],(rid,hex(i),m[i:i+n].hex(),a[i:i+n].hex())
        count['reference_calibration']+=1
    for rid in range(9):
        for span in (3300,4500,5400,5900,6400,7200,7900,8500):
            for lateral in (150,600,1450,2100):
                m=fixture(p);pos=0xd24f+rid*0x40a
                run(p,241,0xb782,m)
                lib.flow_calibrate(buf.from_buffer(m),p[pos:pos+0x40a])
                put(m,0x3013,span);put(m,0x3017,lateral)
                assert lib.flow_fit_seed(buf.from_buffer(m),p,span)>=0
                old=m[:];a=m[:]
                tag=lib.flow_second_arc(buf.from_buffer(a),p,span,lateral)
                run(p,241,0xa0f1,m,0x3000)
                run(p,241,0xb222,m,stop={(241,0xb291)})
                assert tag in (0,1)
                compare('second_arc_'+str(tag),old,m,a,n=(rid,span,lateral,tag))
    for i in range(128):
        m=fresh();m[0xac4c]=i%6;m[0xbb58]=i%4
        for j in (0xac55,0xac5b,0x1377,0x1370):m[j]=rng.randrange(256)
        a=m[:];old=m[:]
        tag=lib.flow_switch(buf.from_buffer(a))
        run(p,241,0x8927,m,stop={(241,0x8a1b),(241,0x8a81)},hooks={(244,0xba93):0,(244,0xbe4b):0,(247,0xb7cd):0})
        for j in (0xac4c,0xac4b,0xac5a,0xbb60,0xac5b):assert a[j]==m[j],(i,tag,hex(j),a[j],m[j])
        count['event_path_'+str(tag)]+=1
    def slot(m,i,pos,limit,state=None):
        old=m[:];a=m[:] if state is None else state
        sp=0x3f00-38
        v=lib.flow_slot5(buf.from_buffer(a),pos,limit)
        def pose(d,t):
            put(m,sp+22,pos);return 0
        def boundary(d,t):
            put(m,sp+32,limit);return 0
        run(p,249,0xb177,m,hooks={(248,k):pose for k in (0xb76d,0xb78c,0xb7ab,0xb7d7)}|{(245,0x9fd9):boundary,(247,0xaf3f):0})
        compare('slot5',old,m,a,m[0x342e],v,(i,old[0xbb58],old[0x342e],old[0x35ab],old[0x342d]))
    for i in range(600):
        m=fresh();m[0xbb74]=1;m[0xbb58]=pick([0,2,3,4,5])
        m[0x342e]=i%4;m[0x342c]=i%2+1;m[0x342b]=i%3
        m[0x340f]=1;m[0x35ab]=i%8;m[0x35aa]=i%2;m[0x35ae]=i%3
        m[0x342d]=i%11;m[0x35ac]=i%10;m[0x2a8c]=pick([2,3,4,5,6,7])
        for j in (0x2a61,0x2a7f,0x1364,0xbb78,0x3404,0x1be9,0x18ca,0x18c9,0xaec6,0x242e,0xae8e):
            m[j]=rng.randrange(2)
        if i%2:m[0x2a77:0x2a7d]=bytes(6)
        slot(m,i,i*2,125)
    # Repeat the nine end conditions for equal arcs and the ROM default.
    for default in (False,True):
        trace=['scenario,cycle,rx392,stage_342E,reason_342D,enable_3400,next_35AB,status_35AD,ack_35AE,route_242B,region_242C,control_path,word_33F4,buffer_390']
        for reason in (1,2,3,4,5,6,7,8,10):
            m=fixture(p);m[0x3388]=10
            a=m[:];A=buf.from_buffer(a)
            at=lambda index:c.byref(A,index)
            assert lib.flow_switch(A)==2
            run(p,241,0x8927,m,stop={(241,0x8a3d)},hooks={(244,0xba93):0,(244,0xbe4b):0,(247,0xb7cd):0})
            a[0xbb58]=lib.mode_group(a[0xac4b]);a[0xac5b]|=32
            compare('switch_to_group',fixture(p),m,a)
            assert m[0xbb58]==2
            for b in (a,m):
                b[0xbb74]=b[0xbb78]=b[0xbb5f]=b[0x2a7f]=b[0x2a61]=1
                b[0xaeb3]=1
                b[0x35a9]=255;b[0xbb47]=b[0x33eb]=1
                for j in (0x3411,0x3417,0x341d,0x3423):put(b,j+1,1);put(b,j+4,1)
                b[0x12c6:0x12ca]=bytes([20,20,20,200]);put(b,0x12ca,32000)
                put(b,0xbb59,150)
                run(p,241,0xb782,b)
                b[0x3293]=b[0x32a3]=1
                put(b,0x3294,6000);put(b,0x3296,1500)
                put(b,0x32a6,6000);put(b,0x32aa,300)
                lib.load_record(buf.from_buffer(b),p,0)
                lib.flow_calibrate(buf.from_buffer(b),p[0xd24f:0xd659])
                if default:
                    b[0x1103]=p[0x551b6]
                    put(b,0x3294,11000);put(b,0x329a,-2469)
                    put(b,0x32a6,12569);put(b,0x32aa,87)
                    put(b,0x3306,1653);put(b,0x3308,5156);b[0x330a]=1
            run(p,245,0x9df5,m,stop={(245,0x9e9d)})
            assert lib.flow_route(A,p)==1 and a[0x242e]==a[0xaec6]==1
            if default:assert (a[0x2406],a[0x2405])==(4,8)
            compare('fitted_path',fixture(p),m,a)
            active=0;ended=False
            for i in range(1,55):
                rx={2:3,3:4,4:5}.get(m[0x35ab],2)
                v=bytearray([rx,0,8,i,0,i,0,0])
                if active>=4 and reason==4:v[2]=0
                v[7]=sum(v)&255
                for b in (a,m):
                    b[0x36cc:0x36d4]=v
                    if b[0x35ae]==1:b[0x2a61]=0
                    if active>=4 and not ended:
                        if reason==1:b[0x32a3]=0
                        if reason==2:b[0xbb78]=0
                        if reason==3:put(b,0xbb59,3000)
                        if reason==5:put(b,0xbb4a,32001)
                        if reason==6:put(b,0x12cc,1)
                        if reason==7:b[0x2a77]=1
                        if reason==8:b[0x35ae]=2
                        if reason==10:b[0x340e]=1
                run(p,244,0xab20,m,hooks={(240,0xbc28):0})
                lib.mdps_frame(bytes(v),at(0x2a82),at(0x2a5e),m[0x44])
                slot(m,(reason,i),0,0,a)
                if m[0x3400] or m[0x342e]==1:
                    if m[0x3400]:
                        active+=1
                        put(a,0x3294,200-active*50);put(m,0x3294,200-active*50)
                    run(p,245,0x9df5,m,stop={(245,0x9e9d)})
                    assert lib.flow_route(A,p)>=0
                run(p,247,0x81b6,m);path=lib.control_from_ram(A,p)&65535
                run(p,244,0x9e88,m,hooks={(253,0x4514):1})
                lib.tx_fields(at(0x36d4),at(0x2a8d),a[0x35ad],0,word(a,0xbb48),1)
                compare('joined_cycle',fixture(p),m,a,n=(reason,i))
                assert word(a,0x33f4)==word(a,0xbb48)==a[0x36d5]+256*a[0x36d6]
                trace.append(','.join(map(str,[reason,i,rx,*[a[k] for k in (0x342e,0x342d,0x3400,0x35ab,0x35ad,0x35ae,0x242b,0x242c)],path,word(a,0x33f4),a[0x36d4:0x36dc].hex()])))
                if a[0x342e]==3:
                    assert active>=4 and a[0x342d]==reason and not a[0x3400] and path==1,(reason,i,a[0x342d],active)
                    ended=True
                if ended and a[0x342e]==0:break
            else:raise AssertionError((reason,trace[-5:]))
            count['release_to_idle']+=1
        file='choices_trace.csv' if default else 'flow_trace.csv'
        Path(__file__).with_name(file).write_text('\n'.join(trace)+'\n',encoding='ascii')
    assert count['release_to_idle']==18 and count['fitted_path']==18
if __name__=='__main__':
    counts=Counter()
    verify_flow(c.CDLL(sys.argv[1]),(Path(__file__).resolve().parents[1]/'input/P-Flash.bin').read_bytes(),counts)
    print(counts)
