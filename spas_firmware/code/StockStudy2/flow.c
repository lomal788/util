#include "flow.h"
#include "choices.h"
#include <string.h>
static U16 be(const U8 *p){return (U16)(p[0]*256u+p[1]);}
static int sign16(U16 a){return (int)(a^32768u)-32768;}
static void put(U8 *p,int v){U16 x=(U16)v;p[0]=(U8)(x>>8);p[1]=(U8)x;}
#define W(i) be(m+(i))
#define S(i) sign16(W(i))
#define SET(i,v) put(m+(i),v)

/* F9:A76F. Already-decoded RAM input only. Invalid values leave the
   original partial writes intact. The status is the low return byte. */
int flow_profile(U8 *m,const U8 *local,unsigned length){
    if(!m || !local || length>255)return -1;
    m[0x1332]&=0x99;m[0x1333]=0;
    int result=0x79;
    if(length && (length-1)%3==0){
        unsigned n=(length-1)/3;
        m[0x35cb]=(U8)n;
        if(n>=2 && n<=10){
            result=0;
            for(unsigned i=0;i<n;i++){
                unsigned a=0x35cc+4*i;
                int y=sign16(be(local+3*i));
                SET(a+2,y);
                if(y< -72 || y>72)result=0x31;
                SET(a,local[3*i+2]*1000);
                if(i && W(a)<=W(a-4) && W(a) && W(a-4))result=0x31;
            }
            m[0x35ca]=0;SET(0x35c6,0);
            if(!result)m[0x1332]|=2;
        }
    }
    m[0x1332]&=0xbf;
    return result;
}

/* F9:A027. 35AD is published for the current cycle. 35AB holds the
   next state. A time gate uses FF as its initial value. */
static int late(U8 *m){
    if(m[0x35a9]==255)m[0x35a9]=0;
    return m[0x35a9]>5;
}
void flow_mdps(U8 *m){
    U8 state=m[0x35ab],rx=m[0x2a8c],reason=m[0x342d],stage=m[0x342e];
    U8 next=state,phase=m[0x35aa];
    m[0x35ad]=2;
    if(state<=7)m[0x35ae]=0;
    switch(state){
    case 0:if(rx!=6)next=1;break;
    case 1:
        if(!phase){if(late(m) && (rx==2 || rx==3))m[0x35aa]=1;}
        else if(phase==1){m[0x35a8]=1;next=2;}
        break;
    case 2:
        m[0x35ad]=3;
        if(!phase){if(late(m) && rx==3)m[0x35aa]=1;}
        else if(phase==1 && stage==1)next=3;
        if(rx==6)next=5;
        break;
    case 3:
        m[0x35ad]=4;
        if(!phase){if(late(m) && rx==4)m[0x35aa]=1;}
        else if(phase==1 && stage==1)next=4;
        if(rx==6)next=5;
        break;
    case 4:
        m[0x35ad]=5;
        if(stage==0 || stage==3)next=6;
        if(!phase){if(late(m) && rx==5)m[0x35aa]=1;}
        else if(phase==1)m[0x35ae]=1;
        if(reason==3 || reason==4 || reason==5 || reason==7)next=7;
        if(rx==6)next=5;
        if(rx==7)next=6;
        break;
    case 5:next=1;m[0x35aa]=0;break;
    case 6:m[0x35ad]=3;m[0x35ac]=0;m[0x35ae]=2;next=2;break;
    case 7:m[0x35ad]=3;if(late(m) && rx==3)next=2;break;
    default:break;
    }
    if(state!=5 && (next!=state || state>7)){m[0x35aa]=0;m[0x35a9]=255;}
    m[0x35ab]=next;
    if(m[0x35a9]<=5)++m[0x35a9];
}

/* F8:9441,948E. Six-byte filtered inputs, delay words big endian. */
static void latch(U8 *v,U8 value){v[0]=value;put(v+4,be(v+1));}
static void filter(U8 *v,U8 value){
    if(*v==value){put(v+4,be(v+1));return;}
    if(v[3]==2 || v[3]==!value){
        put(v+4,be(v+4)-1);
        if(be(v+4))return;
    }
    latch(v,value);
}
/* F8:9546,95B0. Side effects can switch reference source. */
static int finished(U8 *m){
    U8 busy=1;
    if(m[0x342c]==1)busy=m[0x340d];
    if(m[0x342c]==2){
        switch(m[0x342b]){
        case 0:
            busy=m[0x340c];
            if(m[0x3407]==1){m[0x3405]=1;m[0x342b]=1;}
            break;
        case 1:
            busy=(U8)(m[0x340b] || m[0x340c]);
            if(m[0x340b]==1){
                if(m[0x1bdf]==2)m[0x1bdf]=3;
                m[0x3402]=0;m[0x3404]=1;m[0x342b]=2;
            }
            break;
        case 2:busy=m[0x340b];break;
        }
    }
    if(m[0x342c]==3 && !m[0x340a] && !m[0x3406])return 1;
    return m[0x340f] && !busy && m[0x3410] && !m[0x3406];
}
static U8 cancel_reason(U8 *m,const U8 *in){
    if(in[5]==2 || (m[0x342a]==1 && !in[5]))return 8;
    if(m[0x340e])return 10;
    return in[0]?0:2;
}
/* F8:9790 to 9980. Input is the local structure at F9:B2D5.
   Refuse uninitialized/marker branches rather than synthesizing state. */
int flow_parking(U8 *m,const U8 *in){
    U8 group=m[0x342c],stage=m[0x342e];
    if(!group || group>3 || stage>3 || (group!=3 && m[0x340f]!=1))return -1;
    U8 threshold=m[0x12c6];
    if(group==3)threshold=m[0x12c8];
    else if(m[0x340f]==1 && sign16(be(in+11))<=sign16(be(in+15)))threshold=m[0x12c7];
    filter(m+0x3423,(U8)(be(in+7)>100*threshold));
    filter(m+0x341d,(U8)(be(in+9)>m[0x12c9]));
    filter(m+0x3417,in[3]);filter(m+0x3411,in[2]);
    m[0x340d]=m[0xaec6];m[0x340c]=m[0x1be9];m[0x340b]=m[0x18c9];
    m[0x340a]=0;m[0x3409]=m[0x242e];m[0x3408]=m[m[0x3404]?0x18ca:0xae8e];
    m[0x3407]=(U8)((m[0x1bc7]==3 || (m[0x1b85]>=1 && m[0x1b85]<=4)) && (m[0xae87]&4));
    if(!stage){
        if(m[0x3411] && in[0] && !in[5] && m[0x3417] && in[1] &&
           ((group==1 && m[0x340d]==1 && m[0x3409]==1) ||
            (group==2 && m[0x340c]==1 && m[0x3408]==1))){
            m[0x342e]=1;latch(m+0x3423,0);latch(m+0x341d,0);
            m[0x342d]=m[0x340e]=0;
        }
    }else if(stage==1){
        U8 reason=cancel_reason(m,in);
        if(reason){m[0x342e]=3;m[0x342d]=reason;}
        else if(in[5]==1){
            m[0x342e]=2;m[0x3400]=1;m[0x3404-group]=1;
            m[0x3410]=0;
        }
    }else if(stage==2){
        if(!in[2])m[0x3410]=1;
        int angle=sign16(be(in+13));
        U8 reason=S(0x12cc)>sign16(be(in+11))?6:
            m[0x341d]?4:m[0x3423]?3:in[4]?7:
            (angle<0?-angle:angle)>W(0x12ca)?5:cancel_reason(m,in);
        if(!reason && finished(m))reason=1;
        if(reason){
            m[0x342e]=3;m[0x342d]=reason;m[0x342b]=0;
            memset(m+0x3400,0,6);
        }
    }else if(!in[5]){
        m[0x342e]=0;latch(m+0x3417,0);latch(m+0x3411,0);
    }
    m[0x342a]=in[5];m[0x3429]=in[6];return m[0x342e];
}
void flow_primary_copy(U8 *m){
    memcpy(m+0x2ca8,m+0x2425,4);SET(0x2cac,0);SET(0x2cae,W(0x2429));
    m[0x2ca7]=m[0x242c];m[0x2ca6]=m[0x242d];
    m[0xaec8]=m[0x242b];
    m[0xaec7]=(U8)(m[0x242b] && (m[0x2431]==1 || m[0x242c]==6));
    m[0xaec6]=m[0x242f];SET(0xaec4,W(0x2423));
}
void flow_other_copy(U8 *m){
    if(m[0x3404]){
        memcpy(m+0x2a35,m+0x2c00,4);SET(0x2a39,S(0x2bfc)<0?0:W(0x2bfc));
        SET(0x2a3b,W(0x2c04));m[0x2a34]=4;m[0xae8f]=2;
    }else{
        memset(m+0x2a35,0,15);memcpy(m+0x2a35,m+0x1be2,4);
        SET(0x2a3b,W(0x1be6));
    }
}

extern int flow_gain(const U8 *m,int speed);
static int sat16(int v){return v>32767?32767:v<-32768?-32768:v;}
static int mag(int v){return v==-32768?32767:v<0?-v:v;}
static int mulq(int a,int b,unsigned n){
    int c=(mag(a)*mag(b))>>n;
    return sat16((a<0)!=(b<0)?-c:c);
}
/* F7:A4AD via A1ED. 91 points. Radius in F1:B47A is unsigned. */
int flow_atan(const U8 *rom,int ratio){
    int a=mag(ratio),t=a<1024?a*32:33554432/a;
    const U8 *xs=rom+0x57767,*ys=rom+0x575fb;
    int i=0;
    while(i<90 && t>=be(xs+2*i+2))++i;
    int value=be(ys+2*i);
    if(i<90){
        int x=be(xs+2*i),dx=be(xs+2*i+2)-x;
        value+=((t-x)*(be(ys+2*i+2)-value)+dx/2)/dx;
    }
    value>>=1;
    if(a>=1024)value=16384-value;
    return ratio<0?-value:value;
}
static int bend(const U8 *rom,const U8 *r,U16 base){
    U32 radius=((U32)be(r)<<16)+be(r+2);
    return flow_atan(rom,sign16((U16)((base*1024u)/radius)));
}
/* F1:9ED2. Q10 gain, Q14 cosine, Q12 correction. */
static int advance(const U8 *m,const U8 *rom,U16 speed,U16 heading,int region){
    int v=mag(sign16(speed)),da=sign16((U16)(heading-W(0x2441)));
    if(m[0x2404]==2)da=sign16((U16)-da);
    int term=da*8192/0x517d,k=4096;
    if(region>=2 && region<=4)k=sat16(k+mulq(term,S(0x10ba+2*(region-2)),12));
    int h=mulq(S(0x10d4),flow_gain(m,v>1500?1500:v),10);
    h=mulq(mulq(h,sign16(qcos(rom,heading)),14),k,12);
    return h<0?-h:h;
}
int flow_reference(U8 *m,const U8 *rom,U16 speed,U8 out[6]){
    U16 pose[3];
    if(!m || !rom || !out)return -1;
    for(int i=0x2435;i<=0x243b;i+=2)if(W(i)==65535)return -1;
    int region=reference_point(rom,W(0x243d),m+0x23e0,m+0x23d0,m+0x23fa,
                               m+0x23f0,m[0x242c],m[0x2404],pose);
    if(!region)return -1;
    for(int i=0;i<3;i++)put(out+2*i,pose[i]);
    m[0x242c]=(U8)region;
    int x=sign16((U16)(pose[0]-advance(m,rom,speed,pose[2],region)));
    int value=0;
    if(x<=S(W(0x243b))){
        if(x>S(W(0x2439))){
            if(!W(0x23e0) && !W(0x23e2))return -1;
            value=-bend(rom,m+0x23e0,W(0x10fd));
        }else if(x<=S(W(0x2437)) && x>S(W(0x2435))){
            if(!W(0x23d0) && !W(0x23d2))return -1;
            value=bend(rom,m+0x23d0,W(0x10fd));
        }
    }
    return (U16)(m[0x2404]==2?-value:value);
}

/* F1:B56E. Final correction from the absolute heading. */
static int final_bend(U8 *m,U8 direction){
    int h=S(0x2441); unsigned a=(unsigned)(h<0?-h:h);
    int i=0;
    while(i<2 && a>=W(0x10dc+2*i))++i;
    int y=m[0x10e0+i];
    if(i<2 && a>W(0x10da+2*i)){
        int dx=W(0x10dc+2*i)-W(0x10da+2*i);
        int dy=m[0x10e1+i]-y;
        int v=((int)a-W(0x10da+2*i))*(dy<0?-dy:dy);
        if(dx>0)y+=(dy<0?-1:1)*((v+dx/2)/dx);
    }
    int r=y*W(0x1101)/100;
    return (h>0)==(direction==1)?r:-r;
}
/* F1:B96A..BAA3 with an already selected geometry. SP+00 is the
   preceding state. SP+0F is the settling input. SP+11 and SP+14 are speed and direction. */
int flow_track(U8 *m,const U8 *rom,U16 speed,U16 settle,U8 direction,U8 previous){
    U8 out[6];
    int value=flow_reference(m,rom,speed,out);
    if(value<0)return -1;
    SET(0x2423,value);
    if(m[0x242b]==2 && previous!=2){
        m[0x242d]=1;memcpy(m+0x2425,m+0x243d,6);
        if(previous!=4){
            m[0x23cd]=m[0x2404];memcpy(m+0x23a9,m+0x23e0,16);
            memcpy(m+0x2399,m+0x23d0,16);memcpy(m+0x23c3,m+0x23fa,10);
            memcpy(m+0x23b9,m+0x23f0,10);m[0x2433]=1;
        }
    }else memcpy(m+0x2425,out,6);
    if((S(0x243d)<S(0x10d8) && m[0x242c]>=4) || m[0x2430]==1)m[0x2430]=1;
    else m[0x2430]=0;
    if((m[0x2430] && !direction) || m[0x242c]==6){
        m[0x242c]=6;
        memcpy(m+0x2425,m+0x243d,6);SET(0x2423,final_bend(m,direction));
        if(m[0x2398]!=direction){++m[0x242d];m[0x2398]=direction;}
    }
    int h=S(0x2441);
    if(((h<0?-h:h)<=W(0x10ef) && m[0x2430]) || m[0x2431]==1){
        if(m[0x10f2]==1){
            memcpy(m+0x2425,m+0x243d,6);SET(0x2423,0);
            int v=sign16(settle);m[0x2431]=(U8)((v<0?-v:v)>m[0x10f1]);
        }else m[0x2431]=0;
        if(!m[0x2431]){m[0x2432]=1;m[0x242b]=3;}
        m[0x242f]=m[0x2431];
    }
    m[0x242e]=0;
    return m[0x242b];
}

/* F1:8927. Selected event path ends at 8A1B. Code 1 marks the
   81EC selection reset. */
int flow_switch(U8 *m){
    if(m[0x3388]&2)m[0xac5b]|=8;else m[0xac5b]&=0xf7;
    if(!(m[0x3388]&8)){m[0xac5b]&=0x9f;return 0;}
    if(m[0xbb58]==1){m[0xac4c]=0;m[0xac5b]|=32;return 1;}
    selection_event(m);return 2;
}
/* F9:A254 */
static U8 indication(const U8 *m){
    static const U8 map[11]={0,0,0,1,2,8,10,3,7,9,11};
    U8 r=m[0x342d],v=r<11?map[r]:4;
    if(v==7){
        switch(m[0x35ac]){
        case 1:return 1;
        case 2:return 2;
        case 3:return 6;
        case 5:return 5;
        case 8:return 3;
        }
    }
    return v;
}
/* F9:B177 for initialized BB74=1. The position and boundary are
   the two words supplied by the route-specific helpers. */
int flow_slot5(U8 *m,U16 position,U16 boundary){
    U8 in[17]={0};
    if(m[0xbb74]!=1 || m[0x342e]>3)return -1;
    U8 mode=m[0xbb58];
    if(mode==1 || mode>5)return -1;
    U8 family=(mode==3 || mode==5)?2:1;
    if(!m[0x342e]){m[0x342c]=family;m[0x340f]=1;}
    in[0]=m[0xbb78];in[1]=m[0xbb5f]&1;in[2]=m[0x2a61];
    in[3]=(U8)(m[0x2a7f]==1 || m[0x1364]);
    in[4]=(U8)(m[0x2a7c] || m[0x2a7b] || m[0x2a7a] || m[0x2a79] || m[0x2a77]);
    in[5]=m[0x35ae];in[6]=0;
    put(in+7,W(0xbb59)>25000?25000:W(0xbb59));
    put(in+9,W(0x2a84)*75/512);
    put(in+11,position);put(in+13,W(0xbb4a));put(in+15,boundary);
    m[0xbb76]=family==1?m[0xaec6]:(U8)((m[0xae87]>>6)&1);
    if(flow_parking(m,in)<0)return -1;
    flow_mdps(m);
    if(!m[0xbb78])m[0x35ac]=0;
    m[0xbb77]=indication(m);
    return m[0x342e];
}

/* F5:9C3A. Selected fields of the two records passed to B82A/B860.
   r starts at [11F6]+0234. Only fields consumed in this unit. */
void flow_calibrate(U8 *m,const U8 *r){
    SET(0x10f3,r[0x23c]*10);
    memcpy(m+0x1088,r+0x1dd,50);
    memcpy(m+0x10ba,r+0x20f,6);
    for(int i=0;i<5;i++)SET(0x10c0+2*i,10*r[0x215+i]);
    memcpy(m+0x10ca,r+0x21a,10);
    SET(0x10d4,r[0x224]*10);memcpy(m+0x10d6,r+0x225,13);
    memcpy(m+0x10ef,r+0x238,4);
    SET(0x23ce,S(0x10d4)*S(0x10ce)/1024);
    SET(0x10e3,r[0x232]*10);
    for(int i=0;i<5;i++)SET(0x10e5+i*2,r[0x233+i]*10);
    SET(0x10f5,be(r+0x12e));SET(0x10f7,be(r+0x130));
    SET(0x10f9,be(r+0x128)+be(r+0x11c));
    SET(0x10fb,be(r+0x12a)+be(r+0x124));
    SET(0x10ff,be(r+0x120));SET(0x10fd,be(r+0x122));SET(0x1101,be(r+0x12c));
}
static U8 route_next(U8 *m,U8 active,U8 reverse){
    U8 state=m[0x242b],enabled=m[0x3400];
    switch(state){
    case 0:return active;
    case 1:case 4:
        if(!active)return 0;
        if(m[0x242e] && enabled && !m[0x2a61])return 2;
        break;
    case 2:
        if(!active)return 0;
        if(!enabled || (!m[0x2430] && !reverse && m[0x242c]!=6))return 5;
        if(m[0x2432]==1)return 3;
        break;
    case 5:
        if(!active)return 0;
        if(m[0x2434]==1){m[0x2434]=0;return 4;}
        break;
    }
    return state;
}
static void route_reset(U8 *m){
    SET(0x243b,0x23e8);SET(0x2439,0x23ec);SET(0x2437,0x23dc);SET(0x2435,0x23d8);
    memset(m+0x2423,0,18);memset(m+0x243d,0,6);
    memset(m+0x241b,0,8);memset(m+0x2399,0,53);memset(m+0x23d0,0,71);
    m[0x2398]=1;
}
/* F5:9E0C through 9E9C, including the B31D candidate path. */
int flow_route(U8 *m,const U8 *rom){
    U8 mode=m[0xbb58],previous=m[0x242b];
    if(m[0xaeb3]!=1 || (mode!=0 && mode!=2 && mode!=4))return -1;
    unsigned src=m[0xbb60]&1?0x330c:0x3293;
    SET(0x2cb7,src);
    U8 reverse=(U8)(m[0x2a7f]==1 || m[0x1364]);
    U16 settle=feedback(m[0x2a87],W(0x2a88),W(0x359d),m[0xbb72],0);
    SET(0x2405,0);m[0x2404]=m[src];memcpy(m+0x243d,m+src+1,4);
    SET(0x2441,W(src+7));
    m[0x242b]=route_next(m,(U8)(m[src+16]!=0),reverse);
    switch(m[0x242b]){
    case 0:route_reset(m);break;
    case 1:
        if(!m[0x3400]){
            int accepted=0;
            int fit=flow_fit_seed(m,rom,W(src+19));
            if(fit<0)return -1;
            if(fit){
                int joined=flow_second_arc(m,rom,W(src+19),W(src+23));
                if(joined<0)return -1;
                if(m[0x1103]==1){
                    accepted=choices_fit(m,rom,(U16)src);
                    if(accepted<0)return -1;
                }else{
                    accepted=flow_equal_arc(m);
                    if(accepted<0)return -1;
                }
            }
            memcpy(m+0x2425,m+0x243d,6);
            m[0x242e]=(U8)(accepted && S(0x243d)>=S(W(0x243b)));
        }
        m[0x242f]=m[0x242e];break;
    case 2:case 3:
        if(flow_track(m,rom,W(0xbb59),settle,reverse,previous)<0)return -1;
        break;
    case 4:m[0x242f]=m[0x242e]=1;break;
    case 5:m[0x242c]=0; /* fall through */
    default:memcpy(m+0x2425,m+0x243d,6);SET(0x242e,0);break;
    }
    flow_primary_copy(m);
    return m[0x242b];
}

/* F1:9FD2 unsigned tables, clamped endpoints, nearest with magnitude ties up. */
static int span_table(const U8 *m,U16 span,int axis){
    int i=0;
    while(i<4 && span>=W(0x108a+2*i))++i;
    int y=W(axis+2*i),x=W(0x1088+2*i);
    if(i==4 || span<=x)return y;
    int dy=W(axis+2*i+2)-y,dx=W(0x108a+2*i)-x;
    U32 n=(U32)(span-x)*(U32)(dy<0?-dy:dy);
    return y+(dy<0?-1:1)*(int)((n+(unsigned)dx/2)/(unsigned)dx);
}
/* BEE4 -> BF89. Cache heading, sine, cosine and signed Q14 slope. */
static void line_init(U8 *l,const U8 *rom,U16 angle){
    int sn=sign16(qsin(rom,angle)),cs=sign16(qcos(rom,angle));
    U32 slope=cs?(U32)(sn*16384/cs):sn>0?0x7fffffffu:0x80000000u;
    put(l,angle);put(l+2,sn);put(l+4,cs);put(l+6,(int)(slope>>16));put(l+8,(U16)slope);
}
int flow_fit_seed(U8 *m,const U8 *rom,U16 span){
    int boundary=span_table(m,span,0x10b0);
    SET(0x23d0,0);SET(0x23d2,span_table(m,span,0x1092));
    SET(0x241f,-span_table(m,span,0x109c));SET(0x2421,span_table(m,span,0x10a6));
    line_init(m+0x23f0,rom,(U16)boundary);
    int sign=m[0x2404]==2?-1:1;
    int angle=sign16((U16)(S(0x2441)*sign));
    if(angle>=-50 && angle<=50)angle=angle>0?50:-50;
    line_init(m+0x23fa,rom,(U16)angle);
    SET(0x241b,W(0x243d)-S(0x23fe)*S(0x23ce)/16384);
    SET(0x241d,sign*S(0x243f)-S(0x23fc)*S(0x23ce)/16384);
    if(boundary<=0x0e39 || boundary>=0x1c72)return -1;
    int lo=W(0x10d6)>0xe38e?S(0x10d6):sign16(0xe38e);
    return angle>=lo && angle<=(boundary<0x1555?boundary:0x1555);
}

/* F1:A390 -> A12C. The free-space span and lateral input are words
   at offsets 13h and 17h. The following fit expects the B782 pointers. */
static int wrap(int v){return sign16((U16)v);}
static int32_t narrow32(int64_t v){
    U32 u=(U32)v;
    return u<=0x7fffffffu?(int32_t)u:(int32_t)((int64_t)u-4294967296LL);
}
static int root_lookup(const U8 *rom,int q){
    const U8 *x=rom+0x5781d,*y=rom+0x5791f;
    int i=0;
    while(i<128 && q>=be(x+i*2+2))++i;
    int a=be(x+i*2),b=be(y+i*2);
    if(i==128 || q<=a)return b;
    int dx=be(x+i*2+2)-a,dy=be(y+i*2+2)-b;
    return b+((q-a)*dy+dx/2)/dx;
}
/* A1E1: the two squares are shifted as unsigned low 32-bit products. */
static int fit_cos(const U8 *rom,int d,int k,int delta,int *out){
    if(!d)return 0;
    int a=(int)(((int64_t)delta*65536/d)/64),b=k*1024/d;
    int t=narrow32(2LL*a-(((U32)a*(U32)a)>>10)+(((U32)b*(U32)b)>>10));
    int root=root_lookup(rom,t<0?0:(U16)t);
    int den=d+narrow32((int64_t)k*b)/1024;
    if(!den)return 0;
    int num=d-delta+k*root/8192;
    *out=wrap((int)(narrow32((int64_t)num*16384)/(int64_t)den));
    return 1;
}
int flow_second_arc(U8 *m,const U8 *rom,U16 span,U16 lateral){
    if(W(0x2435)!=0x23d8 || W(0x2437)!=0x23dc)return -1;
    int half=W(0x10fb)>>1,r=S(0x23d2);
    int across=wrap(r+half-S(0x10f7));
    int along=wrap(S(0x10fd)+S(0x10ff)-S(0x10f5));
    if(!across)return -1;
    int theta=flow_atan(rom,wrap(along*1024/across));
    int cs=sign16(qcos(rom,(U16)theta));
    if(!cs)return -1;
    int hyp=wrap(across*16384/cs);
    if(!hyp)return -1;
    int leg=wrap(r-sign16(lateral)+half-S(0x2421));
    U16 h=qasin(rom,(U16)(leg*16384/hyp));
    int dx=wrap(sign16(qcos(rom,h))*hyp/16384);
    SET(0x23da,half-lateral);SET(0x23d8,W(0x241f)-dx);
    int body=wrap(S(0x10f9)-S(0x10fd)-S(0x10ff));
    int delta=wrap(span-wrap(dx-S(0x241f)+body+S(0x10e3)));
    if(delta<0){
        if(!dx)return -1;
        int slope=wrap(leg*1024/dx);
        int d=wrap(slope*wrap(r*2)/1024-body),co;
        if(!fit_cos(rom,d,wrap(r-half),delta,&co))return -1;
        U8 line[10];line_init(line,rom,W(0x1101));
        int tan_q=narrow32(((int64_t)be(line+6)<<16)+be(line+8));
        if(!tan_q)return -1;
        int rad=narrow32(((int64_t)W(0x23d0)<<16)+W(0x23d2)+W(0x10fd)*16384/tan_q);
        int y=wrap(narrow32((int64_t)wrap(16384-co)*rad)/16384);
        int bound=sign16((U16)span_table(m,span,0x10e5));
        y=wrap(-(y>bound?bound:y));
        SET(0x23d8,W(0x23d8)+y*slope/1024);SET(0x23da,W(0x23da)+y);
    }
    /* F1:B222..B290. Center and tangency point on the second line. */
    int cy=wrap(S(0x23da)+r),sn=S(0x23f2),cosine=S(0x23f4);
    SET(0x23d4,W(0x23d8));SET(0x23d6,cy);
    SET(0x23dc,W(0x23d4)+sn*r/16384);SET(0x23de,cy-cosine*r/16384);
    SET(0x2417,W(0x23dc)+cosine*S(0x23ce)/16384);
    SET(0x2419,W(0x23de)+sn*S(0x23ce)/16384);
    return delta<0;
}

/* F1:BC72, BD56, BF03, A9C3. Intersect the two lines and
   test projected distances. The AA42 candidate search follows success. */
static int intercept(int slope,int x,int y){
    return narrow32((int64_t)y-narrow32((int64_t)slope*x)/16384);
}
static int clearance(const U8 *m,int p,int line){
    int x=wrap(S(0x241f)-S(p)),y=wrap(S(0x2421)-S(p+2));
    int32_t z=narrow32((int64_t)S(line+2)*x-(int64_t)S(line+4)*y);
    return wrap(z/16384);
}
int flow_join(U8 *m,const U8 *rom){
    if(W(0x2437)!=0x23dc || m[0x1103]!=1)return -1;
    int t=narrow32(((int64_t)W(0x2400)<<16)+W(0x2402));
    int u=narrow32(((int64_t)W(0x23f6)<<16)+W(0x23f8));
    int a=intercept(t,S(0x241b),S(0x241d));
    int b=intercept(u,S(0x23dc),S(0x23de));
    int divisor=narrow32((int64_t)t-u);
    if(!divisor)return -1;
    int x=wrap((int)((int64_t)narrow32(((int64_t)b-a)*16384)/divisor));
    SET(0x2413,x);SET(0x2415,wrap(intercept(t,-x,a)));
    int angle=(wrap(W(0x23fa)+W(0x23f0))-32768)/2;
    line_init(m+0x2409,rom,(U16)angle);
    int threshold=(W(0x10fb)>>1)+20;
    if(clearance(m,0x241b,0x23fa)<threshold || clearance(m,0x23dc,0x23f0)<threshold){
        m[0x2406]=1;return 0;
    }
    return 1;
}

/* F1:B397, BE61: parallel offsets and a common radius, 1103 != 1. */
int flow_equal_arc(U8 *m){
    if(W(0x243b)!=0x23e8 || W(0x2439)!=0x23ec || W(0x2437)!=0x23dc)return -1;
    int t=narrow32(((int64_t)W(0x2400)<<16)+W(0x2402));
    int u=narrow32(((int64_t)W(0x23f6)<<16)+W(0x23f8));
    int r=S(0x23d2),ca=S(0x23fe),cb=S(0x23f4);
    int den=narrow32((int64_t)t-u);
    if(!ca || !cb || !den)return -1;
    int a=intercept(t,S(0x241b),S(0x241d)),b=intercept(u,S(0x23dc),S(0x23de));
    int f=narrow32((int64_t)a+wrap(-r)*16384/ca);
    int g=narrow32((int64_t)b+wrap(-r)*16384/cb);
    int x=narrow32((int64_t)narrow32((int64_t)(wrap(g)-wrap(f))*16384)/den);
    int y=narrow32((int64_t)wrap(f)+narrow32((int64_t)t*wrap(x))/16384);
    SET(0x23e4,x);SET(0x23e6,y);SET(0x23e0,W(0x23d0));SET(0x23e2,W(0x23d2));
    SET(0x23e8,wrap(x)-S(0x23fc)*r/16384);SET(0x23ea,wrap(y)+ca*r/16384);
    SET(0x23ec,wrap(x)-S(0x23f2)*r/16384);SET(0x23ee,wrap(y)+cb*r/16384);
    return x==wrap(x) && y==wrap(y) && f==wrap(f) && g==wrap(g);
}
