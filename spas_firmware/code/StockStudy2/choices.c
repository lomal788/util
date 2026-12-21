/* CPU12X integer semantics used by the statically translated geometry blocks.
   No instruction fetch, bank switching or I/O. Work on copies of RAM only. */
#include "choices.h"
#include "flow.h"
#include <string.h>
typedef struct {
    U8 *mem; const U8 *rom;
    U16 d,x,y,sp;
    int zero,negative,carry,error,budget;
    const U8 *image; int fault;
} CPU;
static int s16(U16 v){return (int)(v^32768u)-32768;}
static int64_t s32(U32 v){return (int64_t)(v^0x80000000u)-2147483648LL;}
static U16 advance2(U16 *v){U16 old=*v; *v+=2; return old;}
#define X r->x
#define Y r->y
#define S r->sp
#define D r->d
#define A ((U8)(D>>8))
#define B ((U8)D)
#define C r->carry
#define N r->negative
#define Z r->zero
#define M(i) r->mem[(U16)(i)]
static U16 read16(CPU *r,U16 i){return (U16)(M(i)*256u+M(i+1));}
static void store16(CPU *r,U16 i,U16 v){M(i)=(U8)(v>>8);M(i+1)=(U8)v;}
#define W(i) read16(r,(U16)(i))
#define PUT(i,v) store16(r,(U16)(i),(U16)(v))
static U32 longword(CPU *r,U16 i){return ((U32)W(i)<<16)|W(i+2);}
static void store32(CPU *r,U16 i,U32 v){PUT(i,v>>16); PUT(i+2,v);}
static void nz(CPU *r,U16 v){Z=v==0;N=v>>15;}
static void nz8(CPU *r,U8 v){Z=v==0;N=v>>7;}
static void cmp8(CPU *r,U8 u,U8 v){Z=u==v;C=u<v;N=(u^128)<(v^128);}
static void cmp(CPU *r,U16 u,U16 v,int chain){
    int borrow=chain && C;
    N=s16(u)<s16(v)+borrow; C=u<v+borrow;
    Z=(!chain || Z) && u==v;
}
#define NZ(v) nz(r,(U16)(v))
#define NZ8(v) nz8(r,(U8)(v))
#define CMP(u,v) cmp(r,u,v,0)
#define CPC(u,v) cmp(r,u,v,1)
#define LD(g,v) do{(g)=(U16)(v);NZ(g);}while(0)
#define B8(v) do{D=(U16)((D&0xff00)|(U8)(v));NZ8(B);}while(0)
#define A8(v) do{D=(U16)(((U8)(v)<<8)|B);NZ8(A);}while(0)
#define ARITH(g,t) do{int val=(g) t; C=(U16)val!=val; LD(g,val);}while(0)
#define LEFT(g,t) do{int bit=(t);C=(g)>>15;(g)=(U16)(2*(g)+bit);}while(0)
#define RIGHT(g,t) do{int bit=(t);C=(g)&1;(g)=(U16)(((g)>>1)+32768*bit);}while(0)
#define RA(t) do{int bit=(t);C=A&1;A8((A>>1)+128*bit);}while(0)
#define RB(t) do{int bit=(t);C=B&1;B8((B>>1)+128*bit);}while(0)
#define FAIL() do{r->error=1;return;}while(0)
#define CALL(name) do{S-=3; if(S<0x3d00 || --r->budget<0)FAIL(); c_##name(r); if(r->error)return; S+=3;}while(0)
static void prod(CPU *r,int sign){
    U32 v=sign?(U32)(s16(D)*s16(Y)):(U32)D*Y;
    Y=(U16)(v>>16);D=(U16)v;
}
static void library(CPU *r,int fn){
    U32 v=((U32)X<<16)|D,u=longword(r,Y);
    switch(fn){
    case 0x4c4d:{U32 t=(U32)(s16(Y)*D);Y=(U16)(t>>16);D=(U16)t;return;}
    case 0x5004:store32(r,Y,u-v);return;
    case 0x4bc7:{
        U32 root=0;
        for(U32 b=32768;b;b>>=1)if((root+b)*(root+b)<=v)root+=b;
        v=root;break;
    }
    case 0x4c4f:prod(r,1);return;
    case 0x4fb5:if(!v)FAIL();store32(r,Y,(U32)(s32(u)/s32(v)));return;
    case 0x4fd1:store32(r,Y,u*v);return;
    case 0x4ed4:if(!u)FAIL();v=(U32)(s32(v)/s32(u));break;
    case 0x4ec6:if(!u)FAIL();v/=u;break;
    case 0x4ecd:if(!u)FAIL();v%=u;break;
    case 0x5015:v*=u;break;
    case 0x5037:Z=v==0;N=(int)(v>>31);return;
    case 0x503f:Z=u==0;N=(int)(u>>31);return;
    default:FAIL();
    }
    X=(U16)(v>>16);D=(U16)v;
}
static void fit_decision(CPU *r);
#include "choices.inc"
/* Fixed-width arguments for the original helper ABI. All addresses below are
   offsets in the synthetic snapshot. Each helper returns its status in B. */
#define PUSH(v) do{S-=2; PUT(S,v);}while(0)
#define COPY(dst,src,n) memcpy(r->mem+(dst),r->mem+(src),n)
#define U(i) longword(r,(U16)(i))

/* F1:AA42. These are ordered tests, not a sort by radius. */
static void c_candidate_search(CPU *r){
    U16 line0=D, line1=W(S+3), mid=W(S+5), out=W(S+7);
    S-=52;
    U16 first=(U16)(S+1),entry=(U16)(S+18),exit=(U16)(S+34);
    D=first; CALL(zero_geometry);
    D=entry; CALL(zero_geometry);
    D=exit; CALL(zero_geometry);
    PUSH(first); PUSH(line1); D=line0; CALL(candidate_seed); S+=4;
    M(0x2406)=3;
    if(!B){
        PUSH(first); PUSH(mid); PUSH(line1); D=line0; CALL(candidate_cross); S+=6;
        M(0x2406)=B?2:1;
    }
    U8 valid=B,result=0;
    COPY(out,first,16);
    if(s16(W(0x2413))>=s16(W(0x2417)) && M(0x2406)!=1){
        D=entry; CALL(candidate_entry);
        if(B==1 && U(entry)<=U(first)){
            COPY(out,entry,16); M(0x2406)=4; result=1;
        }else{
            D=exit; CALL(candidate_exit);
            if(B==1 && U(exit)<=U(first)){
                COPY(out,exit,16); M(0x2406)=5; result=1;
            }else if(valid==1 && s16(W(first+8))<=s16(W(0x241b)) &&
                                 s16(W(first+12))>=s16(W(0x2417))){
                result=1;
            }else M(0x2406)=1;
        }
    }
    S+=52; D=result;
}
/* F1:B129. Return the source code for the 8-byte record. */
U8 choices_limit(U32 base,U32 a,U32 b,U8 valid_a,U8 valid_b){
    if(valid_a==1 && a>b)return a>base?7:6;
    if(valid_b==1 && a!=0x7fff)return b>base?8:6;
    return 1;
}
/* F1:B048. 0x7fff denotes a bound, not necessarily a false return. */
static void c_constraint_choose(CPU *r){
    U8 variant=B;
    U16 pose=W(S+3),l0=W(S+5),l1=W(S+7),mid=W(S+9),out=W(S+11);
    S-=34;
    U16 base=(U16)(S+4),a=(U16)(S+13),b=(U16)(S+21),extra=(U16)(S+31);
    D=a; CALL(clear_line); D=b; CALL(clear_line); D=base; CALL(clear_line);
    PUSH(base); PUSH(l1); D=l0; CALL(constraint_base); S+=4;
    U8 valid=B;
    if(valid!=1)goto invalid;
    COPY(out,base,8); M(0x2405)=6;
    if(variant!=1)goto done;
    int64_t y=s32(U(pose+4));
    if(y<=s16((U16)((W(0x10fb)>>1)+W(0x241d))))goto sentinel;
    if(y-s16(W(0x23ea))>=3000){M(0x2405)=9;goto done;}
    PUSH(a); PUSH(pose); PUSH(mid); PUSH(l1); PUSH(l0);
    D=extra; CALL(constraint_a); S+=10;
    U8 valid_a=B;
    PUSH(b); PUSH(mid); PUSH(l1); D=extra; CALL(constraint_b); S+=6;
    U8 which=choices_limit(U(base),U(a),U(b),valid_a,B);
    if(which!=1){
        COPY(out,(which==7?a:which==8?b:base),8); M(0x2405)=which;
    }else{
invalid:
        valid=0;
sentinel:
        store32(r,out,0x7fff); M(0x2405)=1;
    }
done:
    S+=34;D=valid;
}
/* F1:B31D..B396. Publish before checking the two status bytes. */
static void fit_decision(CPU *r){
    U16 frame=S,arc=(U16)(S+50),limit=(U16)(S+66);
    PUSH(arc);PUSH(frame+42);PUSH(frame+17);D=(U16)(frame+9);
    CALL(candidate_search); S+=6;
    M(S+74)=B; COPY(0x23e0,arc,16);
    PUSH(limit);PUSH(frame+42);PUSH(frame+17);PUSH(frame+9);PUSH(frame);
    D=M(W(frame+76)+0x77); CALL(constraint_choose); S+=10;
    M(S+75)=B; PUT(0x2407,W(limit+2));
    if(B==1 && M(S+74)==1 && U(arc)>=U(limit) && M(S+8)==1)M(S+41)=1;
}


/* F1:B1C5 locals at B291. Source records contain signed words at +73/+75.
   Keep scratch below the boundary used by the other snapshot models. */
int choices_fit(U8 *m,const U8 *rom,U16 src){
    CPU cpu={m,rom,0,0,0,0x3e80,0,0,0,0,2048},*r=&cpu;
    U8 save[0x300];
    if(M(0x1103)!=1 || W(0x2437)!=0x23dc)return -1;
    memcpy(save,m+0x3d00,sizeof save);
    int direction=M(0x2404)==2?-1:1;
    store32(r,S,(U32)(direction*s16(W(src+0x73))*16));
    store32(r,S+4,(U32)(direction*s16(W(src+0x75))-W(0x10f3)));
    M(S+8)=1;M(S+41)=0;PUT(S+76,src);
    c_fit_dispatch(r);
    memcpy(m+0x3d00,save,sizeof save);
    return r->error?-1:B;
}
/* E7:BF20, A3AE, A532. Progress relative to a tangent, with a
   distinct sign convention on each subpath. Update before dispatch. */
static void advance_reference(CPU *r){
    U8 mode=M(0x1bc7),index=M(0x1bc6),kind=M(0x1b85);
    int base=0,heading=0,passed=0;
    if(mode==1){
        if(index==1)base=0x1b86;
        if(index==2)base=0x1b92;
    }else if(mode==2){
        if(index==1)base=0x1b86;
        if(index==2)base=0x1b92;
        if(index==3){base=0x1ba4;heading=0x1b96;}
        if(index==4)base=0x1bb0;
    }else if(index==5){
        base=0x1bb6;heading=0x1bb4;
    }else if(index==6)passed=s16(W(0x1bca))<s16(W(0x1bbe));
    if(base){
        U16 theta=W(heading?heading:base+4);
        int dx=s16((U16)(W(0x1bc8)-W(base)));
        int dy=s16((U16)(W(0x1bca)-W(base+2)));
        int projection=dx*s16(qcos(r->rom,theta))+dy*s16(qsin(r->rom,theta));
        passed=mode==2?projection>0:projection<0;
    }
    if(!index)M(0x1bc6)=1;
    else if(passed && index==2 && kind>=1 && kind<=4)M(0x1bc6)=7;
    else if(passed && (index==1 || index==2 || (index==3 && mode==2) ||
                         index==4 || (index==5 && mode==3) || index==6))
        ++M(0x1bc6);
}
int choices_reference(U8 *m,const U8 *rom,U16 entry,U16 input){
    CPU cpu={m,rom,input,0,0,0x3f00,0,0,0,0,2048},*r=&cpu;
    U8 save[0x300];
    memcpy(save,m+0x3d00,sizeof save);
    switch(entry){
    case 0xbf20:advance_reference(r);c_ref_dispatch(r);break;
    case 0x9f4c:c_ref_dispatch(r);break;
    case 0x993d:c_route_refresh(r);break;
    case 0x9a1d:c_route_export(r);break;
    default:return -1;
    }
    memcpy(m+0x3d00,save,sizeof save);
    return r->error || S!=0x3f00?-1:0;
}
/* F4 receive dispatch after the controller copied the frame to RAM.
   The raw 0x690 field also feeds the reverse getter. */
void choices_rx(U8 *m,U16 id){
    if(id==0x580)m[0x2a79]=(U8)(((m[0x36bb]>>2)|m[0x36bb])&1);
    if(id==0x47f)m[0x2a4b]=(U8)((m[0x367a]>>2)&7);
    if(id==0x428 && m[0x1179]!=255)++m[0x1179];
    if(id==0x690){
        if(m[0x136a]==1 && m[0x1371]==0)m[0x2a7f]=(U8)((m[0x36b2]>>3)&3);
        m[0x2a62]=0;
    }
    if(id==0x4f1)m[0x2a4a]=m[0x3679]&1;
}
void choices_cluster_flags(U8 *m){
    int bit=m[0x1372]!=0 && m[0x2a4a]==1;
    m[0xac5b]=(U8)((m[0xac5b]&253)|(bit?2:0));
    m[0x2ce3]=(U8)((m[0x2ce3]&127)|(!bit && (m[0x2ce4]&2)?128:0));
    m[0x2ce4]=(U8)((m[0x2ce4]&253)|(bit?2:0));
}
/* E0:8000. Preserve the destination index on rejected low nibbles.
   Mode ordering depends on fields 1 and 8, independent of byte 2. */
int choices_unpack(U8 *out,const U8 *in){
    U8 k=in[0]&15, bits=in[1], group=(bits>>3)&7;
    int ok=k>=3 && k<=6;
    out[0]=!ok?8:k==5?4:k;
    out[1]=(U8)(!(bits&4));out[2]=bits&1;out[3]=2;
    out[4]=out[5]=out[6]=0;
    out[7]=group<2?group:7;out[8]=(bits>>1)&1;
    out[9]=(in[0]>>6)&1;out[10]=0;out[11]=(U8)((in[2]&3)==1);
    if(ok){
        if(out[0]==3)out[12]=0;
        else if(out[0]==6)out[12]=(U8)(7+out[8]);
        else if(!out[7])out[12]=(U8)(1+out[8]);
        else out[12]=!out[8]?3:(U8)(4+out[1]);
    }
    return ok;
}
/* E0:8892. A successful RAM read of all three records is assumed. */
int choices_vote(U8 *out,const U8 *copies){
    int ab=!memcmp(copies,copies+3,3);
    int ac=!memcmp(copies,copies+6,3);
    int bc=!memcmp(copies+3,copies+6,3);
    if(!ab && !ac && !bc)return -1; /* 89BB marker */
    memcpy(out,copies+((ab || ac)?0:3),3);
    return ab?(ac?5:2):(ac?4:3);
}
/* E0:978C. Copy into the volatile request buffer only. */
static void request_config(U8 *m,const U8 *cfg,U8 *s){
    int ready=!m[0x136d] && !m[0x136e] && !m[0x136c] && m[0x1380]==9;
    U8 tmp[13]={0};
    if(*s==3){if(ready)*s=4;return;}
    if(*s>2)return;
    if(!choices_unpack(tmp,cfg)){*s=1;return;}
    if(!ready){*s=2;return;}
    memcpy(m+0x136f,tmp,13);memcpy(m+0x137c,cfg,3);
    m[0x136d]=1;*s=3;
}
/* F4:9BC7. The E0:9833 read is represented by its result and three bytes,
   as its recovery branch may have other side effects. */
void choices_poll(U8 *m,const U8 *cfg,U8 read_status){
    if(m[0x1176]==1){
        if(m[0x1178]<50)++m[0x1178];
        else {m[0x1176]=2;m[0x1177]=(U8)(m[0x1179]>10);}
    }else if(m[0x1176]==2){
        if(!m[0x117f]){
            memcpy(m+0x2a46,cfg,3);
            if(read_status)return;
            U8 kind=m[0x1177]==1?1:2;
            if((cfg[2]&3)==kind){m[0x117f]=2;return;}
            m[0x1180]=0;m[0x2a48]=kind;
            request_config(m,m+0x2a46,m+0x1180);m[0x117f]=1;
        }else if(m[0x117f]==1){
            request_config(m,m+0x2a46,m+0x1180);
            if(m[0x1180]==4)m[0x117f]=2;
        }
    }
}
/* E0:8E7A. Simulation of the copy into the RAM shadow on a successful
   service return. The input is a private 64 KiB buffer. No NVM access. */
int choices_queue(U8 *m,U8 ok){
    CPU cpu={m,0,0,0,0,0,0,0,0,0,0},*r=&cpu;
    U8 n=M(0x1349);
    if(n>=3 || (n==0 && M(0x1369)))return -1;
    U16 dst=(U16)(W(0x11f6)+0x1f1+3*n);
    if(dst>65533)return -1;
    if(ok){
        memcpy(m+dst,m+0x137c,3);
        if(!n)M(0x1369)=1;
        ++M(0x1349);
    }
    return dst;
}

#include "source.inc"
/* E6:B9A4 constructs a working path, B9C6 installs the first 126 bytes.
   Isolate scratch, including locals for the deeper E5 geometry functions. */
int source_route(U8 *m,const U8 *rom,U16 entry,U16 input){
    CPU cpu={m,rom,input,0,0,0x3f00,0,0,0,0,8192},*r=&cpu;
    U8 save[0x300];
    memcpy(save,m+0x3d00,sizeof save);
    switch(entry){
    case 0xbe04:c_route_cycle(r);break;
    case 0xb9a4:c_build(r);break;
    case 0xb9c6:if(M(0x18d7)>4)return -1;c_handoff(r);break;
    case 0x98b8:if(input>0xff82 || M(input+1)>4)return -1;c_install(r);break;
    case 0xa6bd: /* one arc. Input is a pose, output goes to 18D6. */
        D=0x18d6;PUT(S+3,input);PUT(S+5,W(0x300a));PUT(S+7,0x105c);PUT(S+9,W(0x300c));
        c_make_e5_a6bd(r);break;
    default:return -1;
    }
    memcpy(m+0x3d00,save,sizeof save);
    return r->error || S!=0x3f00?-1:0;
}

#include "storage.inc"

#include "../StockStudy4/odometry.h"
#include "origin.inc"

#include "origin_gc.inc"


/* RAM replay only. D-Flash bytes are read-only. Synthetic fault at one word.
   3500..3506 are fixture replies. 3510..352b record calls with final D. */
static U16 image_word(CPU *r,int address){
    U16 i=(U16)address;
    if(M(16)!=16)return W(i);
    if(i>=0x7fff||!r->image){r->error=1;return 0;}
    if(i==r->fault)M(263)|=2;
    return (U16)(256*r->image[i]+r->image[i+1]);
}
static U16 boundary(CPU *r,int key){
    int i=key==0x8079?0:key==0x80cf?1:key==0x8000?2:key==0x893b?3:key==0x8056?4:key==0x810a?5:6;
    ++M(0x3510+4*i);
    PUT(0x3511+4*i,D);
    if(i>=5){
        U16 ptr=W(S),n=W(S+2);
        M(0x3513+4*i)=(U8)n;
        PUT(0x3530,W(ptr)); PUT(0x3532,n==2?W(ptr+2):0);
    }
    return M(0x3500+i);
}
/* CPU12X ADEY. N here represents N xor V for the following signed branch. */
static void add_carry_y(CPU *r,U16 value){
    U32 sum=(U32)Y+value+C;
    N=s16(Y)+s16(value)+C<0;
    Y=(U16)sum;
    C=sum>65535;
    Z=Z && Y==0;
}
static void unsupported(CPU *r){r->error=1;}
#include "decision.inc"



int decision_field(U16 id,const U8 *data,U8 length){
    if(!data)return -1;
    if(id==0x515 && length==8)return data[6]>>5;
    if(id==0x410 && length==8)return data[5]&7;
    if(id==0x4f1 && length==4)return data[3]&1;
    return -1;
}



/* Local fixtures only. 35a0..35ab retain the indexed FCCOB words.
   35b0 = live status before a write, 35b1 = simulated completion,
   35b2 = launch count. A test may supply a busy status. */
static void bus_write(CPU *r,int reg){
    if(reg==0x106){
        U8 v=M(0x106),st=M(0x35b0);
        st&=(U8)~(v&0x30);
        if(v&128){
            if((st&0xb0)!=0x80)st|=0x20;
            else {++M(0x35b2);st=M(0x35b1);}
        }
        M(0x106)=M(0x35b0)=st;
    }else{
        if(M(0x102)>5)FAIL();
        PUT(0x35a0+2*M(0x102),W(0x10a));
    }
}
#include "peripheral.inc"

/* Conservative command effects on a disposable 32 KiB RAM image.
   No side effects for busy, failed, unsupported or out-of-pool commands. */
int peripheral_apply(const U8 *m,U8 *copy,size_t len){
    if(!m||!copy||len!=32768||m[0x35b2]!=1||m[0x106]!=128)return -1;
    unsigned cmd=m[0x35a0],addr=m[0x35a2]*256u+m[0x35a3],last=m[0x102];
    if(cmd==20 && !last)return 0;
    if(m[0x35a1]!=16||addr<0x600||addr>=0x2a00)return -1;
    if(cmd==18 && last==1 && !(addr&255)){memset(copy+addr,255,256);return 256;}
    if(cmd!=17||last<2||last>5||(addr&1))return -1;
    unsigned n=(last-1)*2;
    if((addr&255)+n>256)return -1;
    for(unsigned i=0;i<n;++i)if(copy[addr+i]!=255)return -1;
    memcpy(copy+addr,m+0x35a4,n);
    return (int)n;
}



#include "panel.inc"


#ifdef SPAS_ISOLATED_TEST
#include "gap.inc"
#endif


#include "persistence.inc"


#include "../CanCore/network.h"
typedef struct { CPU base; NetworkHook hook; void *context; } NetCPU;
static void net_service(CPU *r,U32 target){
    NetCPU *s=(NetCPU *)r;
    int result=s->hook?s->hook(r->mem,target,D,S,s->context):-1;
    if(result<0||result>65535)FAIL();
    D=(U16)result;
}
static U16 rom_f0(CPU *r,U16 address){
    if(address<0x8000 || address>=0xbfff){r->error=1;return 0;}
    const U8 *v=r->rom+0x20000+(address-0x8000);
    return (U16)(v[0]*256u+v[1]);
}
#include "network.inc"
