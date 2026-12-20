#include "odometry.h"
#include <string.h>
typedef uint8_t B;
typedef uint16_t W;
typedef uint32_t U;
static W rd(const B *q){return (W)((q[0]<<8)|q[1]);}
static U wide(const B *q){return ((U)rd(q)<<16)|rd(q+2);}
static void wr(B *q,U v){q[0]=(B)(v>>8);q[1]=(B)v;}
static void wr32(B *q,U v){wr(q,v>>16);wr(q+2,v);}
static int s8(U x){return ((B)x^128)-128;}
static int s16(U x){return ((W)x^32768)-32768;}
static int64_t s32(U x){return (int64_t)(x^0x80000000u)-2147483648LL;}
static U shr(U v,int n){return (U)(s32(v)/(1LL<<n));}
static U prod(U v,int b){return (v*(U)b)&0xffffff00u;}
#define R(a) rd(m+(a))
#define V(a) wide(m+(a))
#define S(a,b) wr(m+(a),(U)(b))
#define L(a,b) wr32(m+(a),(U)(b))

/* F2:8000,811B / F8:B44D / F3:9AEF,9B44. Only calibration-success path. */
int odo_init(B *m,const B *p,unsigned record){
    if(record>=9) return 0;
    const B *r=p+0xd24f+record*1034;
    unsigned n=r[0x3b9],c=rd(r+0x3b4),w=rd(r+0x18b);
    if(!n || !c || !w) return 0;
    unsigned k=(100*c+n)/(2*n);
    if(k<1000 || k>=5000 || w<5000 || w>=30000) return 0;
    S(0xac61,c);m[0xac63]=(B)n;m[0xac64]=1;
    memcpy(m+0x34b0,r+0x18d,70);
    S(0xae81,rd(r+0x189));S(0xae7b,k);S(0xae7d,k);S(0xae7f,w);
    L(0xae77,((k+k)<<16)/200);
    U den=(w*62830u)/(10*k);
    U gain=(0x80000000u/den*200u)&0xffffff00u;
    L(0xae73,gain);L(0xae6f,gain);L(0xae6b,shr(gain+gain,1));
    memset(m+0xac85,0,0xae6b-0xac85);
    memset(m+0x26f4,0,6);
    memset(m+0xac65,0,0xac79-0xac65);
    L(0xac7f,0);m[0xac83]=m[0xae81]?0:3;m[0xac84]=1;m[0xae18]=1;
    return 1;
}
/* F4:A9F2 plus AADA. External diagnostic event 4F excluded. */
void odo_receive(B *m){
    B *b=m+0x36b3;unsigned sum=0;
    for(int i=0;i<7;i++) sum+=b[i];
    if((B)sum!=b[7])return;
    S(0x2a66,R(0x44));m[0x2a63]=m[0x44];
    for(int i=0;i<4;i++){
        if(b[i]==255){m[0x2a5f]=1;continue;}
        S(0x2a6e -2*i,b[i]);m[0x2a49]|=(B)(1<<i);
    }
    m[0x2a65]=(b[4]>>4)&3;m[0x2a64]=b[4]>>6;
    if(m[0x2a65]==3 || m[0x2a64]==3)m[0x2a5f]=1;
}
/* F8:B22D, F8:B530 and F3:9980. sign supplied by F6:A8E0, already resolved. */
unsigned odo_delta(unsigned current,unsigned previous){
    return (current+(current<previous?255:0)-previous)&255;
}
void odo_buffer(B *m,int sign){
    int slot=m[0x26f9]&15;
    for(int i=0;i<4;i++){
        unsigned now=R(0x2a6e -2*i);
        B d=(B)(odo_delta(now,R(0xbb65+2*i))*(U)sign);
        S(0xbb65+2*i,now);
        if(i>=2)m[(i==2?0xae5b:0xae4b)+slot]=d;
    }
    unsigned t=m[0x2a63];
    m[0xae1b+slot]=m[0x26f8]?(B)(t-R(0xae19)):0;
    if(m[0x26f8]<16)m[0x26f8]++;
    S(0xae2b+2*slot,t);S(0xae19,t);m[0x26f9]=(B)((slot+1)&15);
}
/* F3:9024,90EF,918C. Runtime RAM 130E/130F must be supplied. */
static W steering(const B *m,W t){
    int k=(m[0x26f5]-1)&15;
    W a=0;
    for(int n=m[0x26f4];n>0;n--,k=(k-1)&15){
        a=R(0xadf7+2*k);
        int diff=s16(R(0xadd7+2*k)-t);
        if((R(0xadd7+2*k)>=t && (W)diff>=127) ||
           (R(0xadd7+2*k)<t && (W)(-diff)<127))break;
    }
    return a;
}
static int interp(const B *m,int table,int x,int shift){
    int i=x>>shift,f=x-(i<<shift);
    int a=s16(R(table+i*2)),b=s16(R(table+i*2+2));
    int left=a<0?-a:a,right=b<0?-b:b;
    unsigned adj=((W)(right-left)*(U)f)>>shift;
    return !f?left:(W)(left+((a<0 && b>=0)?0u-adj:adj));
}
static void window(B *m,int j,W time){
    int old=(j+8)&15;
    int l=s8(m[0xae5b+j]),r=s8(m[0xae4b+j]),n=s8(l+r);
    U dist=shr((U)(l+r)*V(0xae77),1);
    U diff=prod(V(0xae6f),r)-prod(V(0xae73),l);
    if(m[0xae1b+old])L(0xac6b,V(0xac6b)-V(0xad85+4*old));
    L(0xad85+4*j,dist);L(0xad45+4*j,diff);
    if(m[0xae1b+j])L(0xac6b,V(0xac6b)+dist);
    S(0xac65,R(0xac65)-m[0xae1b+old]+m[0xae1b+j]);
    int a=s16(steering(m,time)),limit=R(0x130f);
    if(a>limit)a=limit;
    if(a< -limit)a= -limit;
    int x=a<0?-a:a;
    U turn=prod((U)interp(m,0x34b0,x,m[0x130e])<<8,n);
    U band=prod((U)interp(m,0x7b80,x,m[0x130e])<<8,n<0?-n:n);
    L(0xad05+4*j,a<0?0u-turn:turn);L(0xacc5+4*j,band);
    m[0xae17]=0;
    if(n && ((n>0)!=!!m[0xae18])){
        m[0xae17]=1;m[0xae18]=(B)(n>0);L(0xac7f,0);
    }
}
/* F3:9617 selects the angular increment BEFORE the state transition. */
static void yaw(B *m,int j){
    int old=(j+8)&15;
    U mid=V(0xad05+4*j),band=V(0xacc5+4*j),ang=V(0xad45+4*j);
    if(m[0xae1b+old])L(0xac67,V(0xac67)-V(0xac85+4*old));
    if(m[0xac83]<=1)ang=mid;
    else if(m[0xae82]==1){
        U raw=ang+V(0xac7f);
        ang=s32(raw)<s32(mid-band)?mid-band:s32(raw)>s32(mid+band)?mid+band:raw;
        L(0xac7f,raw-ang);
    }
    L(0xac85+4*j,ang);
    if(m[0xae1b+j])L(0xac67,V(0xac67)+ang);
}

static void state(B *m,int j){
    int l=s8(m[0xae5b+j]),r=s8(m[0xae4b+j]),n=s8(l+r);
    int movement=s16(R(0xac6f));
    unsigned count=R(0xac7b);
    switch(m[0xac83]){
    case 0:
        memset(m+0xac71,0,18);m[0xac83]=1;break;
    case 1:
        if(!n){S(0xac7b,count && count<65535 ? count+1:count);break;}
        if(!l || !r){
            if(!count){S(0xac7b,1);break;}
            if(m[0xae17]){L(0xac75,0);S(0xac7b,0);m[0xac83]=3;break;}
            if(count>=10){S(0xac7b,1);break;}
        }
        S(0xac7b,0);m[0xac83]=2;break;
    case 2:
        if(m[0xae17]){L(0xac75,0);S(0xac7b,0);m[0xac83]=3;break;}
        L(0xac71,V(0xac71)+V(0xac85+4*j));
        S(0xac7d,R(0xac7d)+(n<0?-n:n));
        m[0xac7a]=(B)(m[0xac7a]+r-l);
        m[0xac79]=(B)(m[0xac79]+m[0xac7a]);
        count=(W)(count+1);S(0xac7b,count);
        if(movement>45 || movement< -45){S(0xac7b,0);m[0xac83]=4;break;}
        if(count>=10 && R(0xac7d)>=6){
            U half=shr(V(0xac71),1);
            U error=prod(V(0xae6b)/count,s8(m[0xac79]))-half;
            L(0xac71,half);L(0xac7f,V(0xac7f)-error);
            L(0xac75,error);S(0xac7b,0);m[0xac83]=3;
        } else if(count>50)m[0xac83]=0;
        break;
    case 3:case 4:
        if(m[0xac83]==3 && !m[0xae81])break;
        if(m[0xac83]==4 && movement<30 && movement> -30){m[0xac83]=0;break;}
        count=n?0:(W)(count+1);S(0xac7b,count);
        if(count>17)m[0xac83]=0;
        break;
    }
}
int odo_motion(B *m,B slot,W time){
    if(slot>15 || m[0x130e]>14 || (R(0x130f)>>m[0x130e])>33 || m[0x26f4]>16)return 0;
    window(m,slot,time);yaw(m,slot);state(m,slot);
    return 1;
}
/* F7:A357,A398,A3D1. Interpolate the quarter sine table in P. */
static int sine(const B *p,W angle){
    int t=angle&32767;
    if(t>16384)t=32768-t;
    const B *pt=p+0x574f9+2*(t>>7);
    int v=t==16384?16384:rd(pt)+(rd(pt+2)-rd(pt))*(t&127)/128;
    return angle>=32768?-v:v;
}
/* F3:97D8. Big endian integer fields x,y,path,theta then x/y/path
   fractions and the upper eight bits of the angle fraction. */
void odo_pose(const B *m,const B *p,B *q,B slot){
    if(slot>15)return;
    U d=V(0xad85+4*slot);
    if(!d)return;
    U half=shr(V(0xac85+4*slot),1);
    U mid=((U)rd(q+6)<<16)+((U)q[14]<<8)+half;
    W a=(W)((mid+32768)>>16);
    for(int i=0;i<3;i++){
        U step=i==2?(s32(d)<0?0u-d:d):
            shr(shr(d,12)*(U)sine(p,(W)(a+(i?0:16384))),2);
        U sum=((U)rd(q+2*i)<<16)+rd(q+8+2*i)+step;
        wr(q+2*i,sum>>16);wr(q+8+2*i,sum);
    }
    U h=mid+half;wr(q+6,h>>16);q[14]=(B)(h>>8);
}

