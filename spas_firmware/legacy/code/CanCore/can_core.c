#include "../DiagnosticStudy/diagnostic.h"
#include "can_core.h"
#include "../Gear/spas_gear.h"
#include "../StockStudy2/spas_more.h"
#include "../StockStudy3/search.h"
#include "../StockStudy4/odometry.h"
#include <string.h>
typedef uint8_t B;
typedef uint16_t W;
static W be(const B *q){return (W)(q[0]*256u+q[1]);}
static void put(B *q,unsigned v){q[0]=(B)(v>>8);q[1]=(B)v;}
#define R(i) be(m+(i))
#define S(i,v) put(m+(i),(v))
#define LOG(id,v) do{W event_value=(W)(((id)<<8)|(B)(v)); *t++=event_value; \
    if(hook && hook(ctx,0xf0bc28,event_value)<0)return -1;}while(0)
int spas_xirq_snapshot(B *m,W *t);

/* FD:422C, configuration 0. Model the two hardware acknowledgements as
   immediate. Mirror the interrupt masks when the caller deferred them. */
static void configure(B *m){
    S(0x3722,0);
    m[0x140]=1;m[0x141]=(B)((m[0x7ead]|128)&254);
    m[0x142]=m[0x7eae];m[0x143]=m[0x7eaf];m[0x14b]=m[0x7eb1];
    memcpy(m+0x150,m+0x7eb2,16);
    int deferred=R(0x3714)==1;
    m[deferred?0x3725:0x147]=0;
    m[0x140]=(B)(m[0x7eac]&254);
    S(0x3728,65535);
    m[deferred?0x3724:0x145]=0xc5;
}
/* FD:7E56 callbacks (table in FD). t records the boundary to diagnostics. */
static int consume(B *m,unsigned i,W *t,SpasCanEvent hook,void *ctx){
    unsigned x,y;
    switch(i){
    case 2:case 7:{
        GearRx s={m[0x2a60],m[0x2a7f],m[0x2a62]};
        gear_receive(&s,i==2?0x690:0x43f,m+(i==2?0x36ad:0x36ab),
                     i==2?6:2,m[0x136a],m[0x1371]);
        m[0x2a60]=s.gear;m[0x2a7f]=s.reverse;m[0x2a62]=s.source;
        if(i==2)LOG(0x4b,(m[0x36b2]&24)==24);
        else LOG(0x53,(m[0x36ac]&15)==15);
        break;}
    case 3:
        x=m[0x36bb];m[0x2a79]=(B)((x|(x>>2))&1);
        LOG(0x4d,x&1);if(!(x&1))LOG(0x5d,0);break;
    case 4:m[0x2a4a]=m[0x3679]&1;break;
    case 5:{
        const B *v=m+0x36b3;
        unsigned sum=0;
        for(unsigned k=0;k<7;k++)sum+=v[k];
        odo_receive(m);
        LOG(0x4f,(B)sum!=v[7] || memchr(v,255,4)!=NULL ||
            (v[4]&48)==48 || (v[4]&192)==192);break;}
    case 6:m[0x2a4b]=(m[0x367a]>>2)&7;break;
    case 8:if(m[0x1179]!=255)++m[0x1179];break;
    case 9: /* RX 914 (0x392), F4:AB20. Payload health is separate from RXF. */
        LOG(0x55,mdps_frame(m+0x36cc,m+0x2a82,m+0x2a5e,m[0x44]));
        break;
    case 10:{
        B sum=0;
        for(unsigned k=0;k<7;k++)sum^=m[0x36bc+k];
        (void)temp_frame(m+0x36bc,m+0x2a94,0,0);
        LOG(0x57,sum!=m[0x36c3] || m[0x36bf]==255);break;}
    case 11:{
        unsigned bad=0;
        if(m[0x36c7]&64)m[0x2a73]=0;
        else{
            x=m[0x36c6]+256u*(m[0x36c7]&7);
            if(x==2047)bad=1;
            else{S(0x2a74,((int)x-1023)*32/100);m[0x2a73]=1;}
        }
        if(!(m[0x36cb]&64)){
            y=m[0x36ca]+256u*(m[0x36cb]&31);
            if(y==8191)bad=1;
            else{m[0x2a90]=(B)(y<4095);S(0x2a8e,y<4095?4095-y:y-4095);}
        }
        if(bad)m[0x2a5f]=1;
        LOG(0x5b,bad);break;}
    case 12:LOG(0x59,!search_wheel_receive(m));break;
    case 13:
        m[0x2a7c]=(B)(((m[0x3694]>>6)|(m[0x3694]>>1)|
                       (m[0x3693]>>7)|(m[0x3694]>>2))&1);
        m[0x2a93]=m[0x3699]>>4;
        LOG(0x5d,m[0x3693]>>7);if(!(m[0x3693]&128))LOG(0x4d,0);
        break;
    }
    return 0;
}
/* FD:4711,4798,482D. RXF is acknowledged before callback execution.
   Model the last write to W1C locations, not the next hardware read. */
static int receive(B *m,B accept,W *t,SpasCanEvent hook,void *ctx){
    static const B gate[14]={0,0,0x4a,0x4c,0,0x4e,0,0x52,0,0x54,0x56,0x5a,0x58,0x5c};
    unsigned i=0;
    if(m[0x161]&16)goto drop;
    S(0x371c,0x160);S(0x371e,0x164);S(0x372c,0x164);S(0x3720,65535);
    if(m[0x161]&24)goto drop;
    while(i<14 && R(0x7dd8+2*i)!=(R(0x160)&0xffe0))++i;
    if(i==14)goto drop;
    S(0x3720,i);
    unsigned n=m[0x7df4+i],dst=R(0x7e02+2*i);
    if((m[0x16c]&15u)<n)goto drop;
    if(gate[i]){
        LOG(gate[i],0);LOG(gate[i],1);LOG(0x49,1);
        if(i==3)m[0x116f]=1;
        if(i==11)m[0x1170]=1;
    }
    if(i<2){
        S(0x3732,i);*t++=R(0x7e1e +4*i);
        if(hook){
            int reply=hook(ctx,i?0xf692ef:0xf69a74,0x371a);
            if(reply<0)return reply;
            accept=(B)reply;
        }
        if(!accept)goto drop;
    }
    if(dst){
        if(n>8 || dst<0x3600 || dst+n>0x3714)return -1;
        memcpy(m+dst,m+0x164,n);
    }
    m[0x144]=1;
    m[0x372e +m[0x7e8e +i]]|=m[0x7e9c+i];
    if(consume(m,i,t,hook,ctx)<0)return -1;
    return (int)i+1;
drop:
    m[0x144]=1;return 0;
}
/* 45E7. Pending requests store an index bit, never a frozen payload.
   Copy the latest eight bytes when a mailbox actually becomes available. */
static int load_box(B *m,unsigned box,unsigned i){
    if(i>=11 || box<1 || box>2)return -1;
    unsigned src=R(0x7d75+2*i),slot=0x3728+2*(box-1);
    B bit=m[0x7ef5+box];
    m[0x14a]=bit;
    S(0x170,R(0x7d54+2*i));m[0x17d]=2;m[0x17c]=m[0x7d6a+i];
    if(src){
        if(src<0x3600 || src+8>0x3714)return -1;
        for(int k=7;k>=0;k--)m[0x174+k]=m[src+k];
    }
    if(R(slot)!=i || !(m[0x3716]&1)){S(slot,65535);return 0;}
    m[0x146]=bit;m[0x14a]=4;
    m[R(0x3714)==1?0x3725:0x147]|=bit;
    return 1;
}
static int request(B *m,unsigned i){
    if(i>=11)return -1;
    if(!(m[0x3716]&1))return 0;
    if(m[0x3717]&m[0x7db7+i])return 2;
    if(R(0x3728)!=65535){S(0x3718,R(0x3718)|R(0x7ec2+2*i));return 1;}
    if(!(m[0x146]&2))return 0;
    S(0x3728,i);return load_box(m,1,i);
}
static int complete(B *m,unsigned box,W *t,SpasCanEvent hook,void *ctx){
    if(box==255){m[0x14a]=(B)(~m[0x14a]&6);return 0;}
    if(box!=1 && box!=2)return -1;
    unsigned slot=0x3728+2*(box-1),i=R(slot),mask=m[0x7ef5+box];
    m[0x147]&=(B)~mask;m[0x14a]=(B)mask;
    if(i!=65535){
        if(m[0x3519]==1){m[0x3519]=0;m[0x351c]=0;m[0x351b]=0;m[0x351a]=0;}
        if(i!=65534){
            if(i>=11)return -1;
            m[0x3730+m[0x7dc2+i]]|=m[0x7dcd+i];
            if(!i){*t++=0x98b3;if(hook){int rc=hook(ctx,0xf698b3,0);if(rc<0)return rc;}}
            else LOG(0x47,0);
        }
        unsigned pending=R(0x3718);
        if(pending){
            if(pending>=2048)return -1;
            unsigned next=0;
            while(pending>>(next+1))++next;
            S(0x3718,pending&~(1u<<next));S(slot,next);
            if(load_box(m,box,next)<0)return -1;
        }else S(slot,65535);
    }
    m[0x14a]=(B)(~m[0x14a]&6);return 0;
}
int spas_core_event(B *m,unsigned entry,unsigned arg,W *trace,SpasCanEvent hook,void *ctx){
    if(!m||!trace||!hook)return -1;
    memset(trace,0,8*sizeof *trace);
    if(entry==0x4711)return receive(m,0,trace,hook,ctx);
    if(entry==0x4872)return complete(m,arg,trace,hook,ctx);
    return -1;
}
/* F9:A99A after A861 updates its input flags. This is a scheduled
   operation (slot 1), not a side effect of receiving a single 914 frame.
   Record whether A610 ran on this cycle. */
static int mode_914_to_912(B *m,W *trace){
    evaluate_cycle_from_ram(m);
    if(m[0x1333]==6)trace[0]=0xa610;
    return 0;
}
/* F4:9E88. F9:A69F selects status, A6E5 selects sample, A68F mode.
   The request result is exposed by this model for inspection. */
static int publish_912(B *m,W normal_sample){
    B mode=test_flag(m),status=profile_status_nibble(m,m[0x35ad]);
    W sample=angle_source(m[0x1332],normal_sample,R(0x1334));
    tx_fields(m+0x36d4,m+0x2a8d,status,mode,sample,0);
    int result=request(m,10); /* 7D54[10] = 0x390 << 5 */
    if(result==1)++m[0x2a8d];
    return result;
}
int spas_tx_912(B *m,size_t size){
    if(!m || size!=65536)return -1;
    return publish_912(m,R(0xbb48));
}
int spas_rx_914(B *m,size_t size,W t[8]){
    if(!m || size!=65536 || !t || (R(0x160)&0xffe0)!=(914u<<5))return -1;
    return spas_core(m,size,0x4207,0,0,t);
}
int spas_core(B *m,size_t size,unsigned entry,unsigned arg,B accept,W t[8]){
    if(!m || size!=65536 || !t)return -1;
    memset(t,0,8*sizeof *t);
    switch(entry){
    case 0x49e7:m[0x3716]|=1;return 0;
    case 0x49fb:m[0x3716]&=254;S(0x3718,0);return 0;
    case 0x4a13:m[0x3717]|=(B)arg;return 0;
    case 0x4a2b:m[0x3717]&=(B)arg;return 0;
    case 0x4a43:return m[0x3717];
    case 0x4a47:{
        B s=m[0x3716],v=m[0x144];
        if(m[0x141]&2)return s|128;
        if(m[0x141]&1)return s|2;
        if((v&12)==12)return s|64;
        if((v&12)==8 || (v&48)==32)return s|32;
        if((v&12)==4 || (v&48)==16)return s|16;
        return s&1;}
    case 0x9e88:return publish_912(m,(W)arg); /* compatibility: explicit sample */
    case 0x82e8:S(0xbb48,R(0x33f4));return 0; /* F8:9413, then GSTD */
    case 0x82f9:return R(0xbb48);
    case 0x969a:return feedback(m[0x2a87],R(0x2a88),R(0x359d),m[0xbb72],(B)arg);
    case 0xa610:return profile_step(m);
    case 0xa99a:return mode_914_to_912(m,t);
    case 0xa623:return request(m,9);
    case 0x9333:{
        /* F9:9333 with the setup parameters seen at E5:8042. */
        if(!(m[0x25a]&8))*t++=0x9339;
        if(!(m[0x258]&8))*t++=0x9340;
        m[0x3576]=(B)arg;S(0x3574,0x6aa8);S(0x3572,0x6b28);
        S(0x3570,0);S(0x356e,0);S(0x357c,0x16e3);S(0x3578,0x1768);
        m[0x1026]=0;S(0x357e,0x1761);S(0x1024,0);m[0x3581]=81;
        m[2]=m[0x24a]=m[0x244]=255;m[0]=m[0x248]=m[0x245]=0;
        m[0x305]|=32;m[0x302]|=8;m[0x301]|=8;m[0x309]=96;
        S(0x316,5120);S(0x31e,5119);m[0x300]|=8;return 0;}
    case 0x4445:
        m[0x3386]=0;S(0x3384,0);
        S(0x372e,0);S(0x3730,0);S(0x3714,0);S(0x372c,0x164);
        m[0x3716]=0;S(0x371a,0);S(0x3726,0);m[0x3717]=0;S(0x3718,0);
        configure(m);m[0x3716]|=5;return 0;
    case 0x422c:configure(m);return 0;
    case 0x44b3:
        if(arg>=11)return -1;
        S(0x3718,R(0x3718)&~(1u<<arg));
        if(R(0x3728)==arg)S(0x3728,65534);
        return 0;
    case 0x4514:return request(m,arg);
    case 0x420e:arg=m[0x7ef8+(m[0x146]&m[0x147]&6)]; /* fall through */
    case 0x4872:return complete(m,arg,t,NULL,NULL);
    case 0x4207:case 0x4711:return receive(m,accept,t,NULL,NULL);
    case 0x4227:case 0x46fb:
        if((m[0x144]&0x4c)==0x4c && m[0x351f]==3){
            m[0x3716]&=254;S(0x3718,0);configure(m);m[0x3519]=1;
            m[0x3518]=4;
        }
        m[0x144]=0x42;return 0;
    case 0x4222:case 0x41f9:
        m[0x140]&=253;if(m[0x141]&2)return -2;
        m[0x144]=128;return 0;
    case 0xc000:return spas_xirq_snapshot(m,t);
    case 0xcfc3:case 0xcfd5:
        m[0x3a]&=127;t[0]=(W)(entry+4);return (m[0x7c36]&64)?2:1;
    default:return -1;
    }
}
