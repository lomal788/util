/* FF:C000-C51C. DIRECT=10. One interrupt, snapshot ports, no elapsed time. */
#include "can_core.h"
typedef uint8_t B;
typedef uint16_t W;
static W rd(const B *m,unsigned a){return (W)(256*m[a]+m[a+1]);}
static void wr(B *m,unsigned a,unsigned v){m[a]=(B)(v>>8);m[a+1]=(B)v;}
#define R(a) rd(m,(a))
#define S(a,v) wr(m,(a),(v))
static void timer(B *m,unsigned v){S(0x316,v);S(0x31e,v-1);}
static void ports(B *m,unsigned v){
    B a=0,b=0;
    for(unsigned j=0;j<4;j++){
        if(v&(1u<<j))a|=(B)(3u<<(2*j));
        if(v&(16u<<j))b|=(B)(3u<<(2*j));
    }
    m[0]=a;m[0x248]=b;
}
static void drive(B *m,unsigned v){
    v&=R(0x1029);S(0x1024,v);
    m[0]=(B)v;m[0x248]=(B)(v>>8);
}
static void stream(B *m,unsigned ptr){
    unsigned s=m[0x1030];
    if(s<128){
        ports(m,0);m[0x4c]=0;timer(m,5000);m[0x1030]=128;m[0x3580]=0;
    }else if(s<=131){
        ports(m,(s==128 || s==130)?255:0);
        timer(m,(s==128||s==131)?312:78);m[0x1030]++;
    }else if(m[0x3580]<2){
        B b=255;
        if(m[0x3580]){b=m[ptr];S(0x359a,ptr+1);}
        ports(m,b);timer(m,78);m[0x3580]++;
    }else{
        ports(m,0);timer(m,156);m[0x3580]=0;
        if(++m[0x1030]==204){S(0x359a,0);m[0x1030]=0;}
    }
}
/* C022: consume the preceding descriptor, then select the next of three
   71-byte records. Pointer guards bound this model to known local RAM. */
static int first(B *m,W *t){
    m[0x4c]=0;
    if(m[0x1836]!=3){timer(m,5120);return 0;}
    unsigned old=R(0x357a),buf=R(0x357e),masks=R(0x3572),map=R(0x3574);
    if(old<0x1000||old>0xfff1||buf<0x1000||buf>0x3fb9||
       !masks||masks>0xffc0||!map||map>0xffe0)return -1;
    B ids[4]={m[old+9],m[old+10],m[old+13],m[old+14]};
    B f[4]={m[0x7c95],m[0x7c96],m[0x7c97],m[0x7c98]};
    unsigned valid=R(old+6)&R(0x1027);
    int report=(m[0x15c6]&1) && R(old) && (m[buf]&64);
    unsigned low=report?(valid&R(0x356e)):0;
    if(m[buf]&64){
        m[buf]&=63;
        if(++m[0x1026]>=3)m[0x1026]=0;
        buf=0x1761+71u*m[0x1026];S(0x357e,buf);
    }
    if(m[buf]&128){
        m[buf]|=64;m[0x102d]=m[buf]&15;
        unsigned a=m[buf+1];m[0x102b]=m[buf+2];
        S(0x1029,R(buf+3));S(0x1027,R(buf+5));
        if(a+m[0x102b]>250)*t++=0xc132;
        if(!a)*t++=0xc138;
        if(!m[0x102b])*t++=0xc13e;
        if(m[0x1026]>=3)*t++=0xc146;
        unsigned slot=(W)(R(0x357c)+18u*m[0x102d]);
        if(slot<0x1000 || slot>0xffee)return -1;
        S(0x357a,slot);m[1]=m[3]=m[slot+8];
        unsigned ticks=a*128;
        if(R(slot+4)){
            if(ticks<=549)*t++=0xc178;
            timer(m,ticks-546);m[0x1030]=2;
        }else if(R(slot+2)){
            if(ticks<=159)*t++=0xc199;
            timer(m,ticks-156);m[0x1030]=4;
        }else if(R(slot)){
            if(ticks<=159)*t++=0xc1ba;
            timer(m,ticks-m[0x3581]);m[0x1030]=5;
        }else{
            S(0x316,0x1400);S(0x31e,5119);S(buf+1,R(0x44));
        }
    }else timer(m,5120);
    if(report){
        unsigned high=valid&R(0x3570);
        for(unsigned j=0;j<4;j++){
            unsigned id=ids[j];
            if(id>=32 || ((j&1) && ids[j-1]>=32))continue;
            unsigned mask=R(masks+2*id);
            if(!mask && !(j&1))*t++=(W)(j?0xc2d7:0xc267);
            if(!(mask&R(0x1027)))continue;
            unsigned pos=0x3582+2u*m[map+id];
            if(pos>=0x359a)return -1;
            f[j]|=(B)(((mask&low)?2:0)|((mask&high)?1:0));
            /* F9:93AD, repeated state age saturates at FF. */
            if(m[pos]!=f[j])m[pos+1]=0;
            else if(m[pos+1]!=255)++m[pos+1];
            m[pos]=f[j];
        }
    }
    return 0;
}
int spas_xirq_snapshot(B *m,W *t){
    unsigned ptr=R(0x359a),slot=R(0x357a),buf=R(0x357e);
    if(ptr)stream(m,ptr);
    else switch(m[0x1030]){
    case 1:if(first(m,t)<0)return -1;break;
    case 2:case 4:case 5:
        if(slot<0x1000 || slot>0xffee)return -1;
        if(m[0x1030]==2){drive(m,R(slot+4));timer(m,312);m[0x1030]=3;}
        else if(m[0x1030]==4){
            drive(m,R(slot+4)|((m[0x1839]&2)?0:R(slot+2)));
            timer(m,156u-(R(slot)?m[0x3581]:0));m[0x1030]=(B)(R(slot)?5:6);
        }else{
            S(0x356e,~(m[1]*256u+m[0x240]));
            unsigned mask=R(slot)&R(0x1029);S(0x1024,mask);
            m[0]|=(B)mask;m[0x248]|=(B)(mask>>8);
            timer(m,m[0x3581]);m[0x1030]=6;
        }
        break;
    case 3:ports(m,0);timer(m,78);m[0x1030]=4;break;
    case 6:{
        if(buf<0x1034 || buf>0x3fb9)return -1;
        m[0x4a]=m[0x4b]=170;S(0x3570,m[1]*256u+m[0x240]);
        S(0x3578,buf+7);m[0x102c]=m[buf+1];
        ports(m,0);S(0x102e,R(0x44));S(buf+1,R(0x44));
        W limit=(W)(256u*m[0x102b]-20);
        S(0x1022,limit>0x3300?0x3300:limit);
        m[0x4c]=m[0x4e]=255;timer(m,m[0x102b]*128u);m[0x1030]=1;
        break;}
    default:ports(m,0);m[0x4c]=0;timer(m,5120);m[0x1030]=1;break;
    }
    S(0x30e,0);m[0x3577]=255;
    if(!(m[8]&1)){m[0x3577]=255;for(unsigned j=0;j<8;j++)if(!t[j]){t[j]=0xc510;break;}return -2;}
    return 0;
}

/* F0:932F. First byte of the captured TCNT, unsigned wrap before /2. */
static void age(B *m,B now){
    if(!m[0x1fdd]&&!m[0x1fde])m[0x1fdd]=now;
    unsigned dt=(B)(now-m[0x1fdd])>>1;
    m[0x1fdd]=now;m[0x1fde]=(B)dt;
    for(unsigned i=0x1e51;i<0x1fdd;i+=11){
        unsigned v=m[i+8]+dt;m[i+8]=(B)(v>255?255:v);
    }
    unsigned v=m[0x2027]+dt;m[0x2027]=(B)(v>255?255:v);
}
static void scan(B *m){
    m[0x16e2]&=251;
    for(unsigned i=0x16a9;i<0x16a9+36;i+=3){
        if(!(m[i]&64))continue;
        if(m[i+1]>=5){
            m[0x16e2]|=4;
            if(m[0x16cc]!=255)++m[0x16cc];
            return;
        }
        m[0x1603]=0;
    }
    if(m[0x1603]<10)++m[0x1603];else m[0x16cc]=0;
}
static void route(B *row,unsigned fn,W time,unsigned group,B *ids,unsigned data){
    wr(row,0,fn);wr(row,2,time);row[4]=(B)group;
    for(unsigned i=0;i<4;i++)row[5+i]=ids[i];
    wr(row,9,data);
}
int spas_echo_route(B *m,size_t size,unsigned record,B option,B rows[6][11]){
    if(!m || size!=65536 || record>=3 || !rows)return -1;
    unsigned buf=0x1761+71*record,kind=m[buf],mask=R(buf+3);
    if(kind>=7)return -1;
    if(kind>=5 && option==4 && kind!=6)return 0;
    W time=R(buf+1);int count=0;
    if(kind<5)age(m,m[buf+1]);
    for(unsigned g=0;g<2;g++){
        B ids[4];
        for(unsigned j=0;j<4;j++){
            B id=m[0x16ec+18*kind+4*g+j];
            ids[j]=(kind<5 || (id<32 && (R(0x6ae8+2*id)&mask)))?id:255;
        }
        if(kind>=5){
            if(m[0x16a6+g]>10)route(rows[count++],0x85ef,time,g,ids,buf+7);
            continue;
        }
        route(rows[count++],0x83b6,time,g,ids,buf+7);
        if(!option || !(mask&(g?0xc0f0:0x300f)))continue;
        if(ids[0]==16*g || ids[1]==16*g)
            route(rows[count++],g?0x8d55:0x8cb2,time,g,ids,buf+7);
        if(ids[0]==16*g+15 || ids[1]==16*g+15)
            route(rows[count++],g?0x8da7:0x8d03,time,g,ids,buf+7);
    }
    if(kind<5){
        m[0x16e2]|=1;
        if(!kind && R(0x185e)!=65535)S(0x185e,R(0x185e)+1);
    }else scan(m);
    for(unsigned g=0;g<2;g++){
        if(!(m[0x1837]&(5<<g)))m[0x16a6+g]=0;
        else if(kind<5 && m[0x16a6+g]<255)++m[0x16a6+g];
    }
    return count;
}
