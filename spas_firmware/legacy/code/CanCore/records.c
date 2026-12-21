/* Structured, offline view of the stock diagnostic handlers.
   No transport or persistent I/O. See docs/CanCore/records.md. */
#include "records.h"
#include <string.h>

static unsigned be(const uint8_t *p){ return 256u*p[0]+p[1]; }
static const uint8_t absent[27]={
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255
};
/* F0:B0B4. The first matching slot wins, even for a duplicate. */
static const uint8_t *slot(const uint8_t *m,unsigned i){
    for(unsigned j=0;j<12;++j){
        const uint8_t *s=m+0x211b+27*j;
        if(s[23]==i)return s;
    }
    return absent;
}
typedef struct {
    const uint8_t *record,*descriptor;
    unsigned rank,mask;
    uint8_t status;
} Fault;
static Fault classify(const uint8_t *m,const uint8_t *rom,unsigned i){
    const uint8_t *r=rom+0x21e81+i*12, *s=slot(m,i);
    unsigned flags=m[0x2261+i*3];
    /* F6:9B99 and 9B5B use different encodings of the same priority. */
    unsigned rank=(r[0]&2)?0:(flags&4)?3:(s!=absent&&s[26])?2:(flags&8)?1:0;
    uint8_t high=(uint8_t)((rank==3 && (r[2]&16))?128:0);
    static const uint8_t masks[]={0,2,4,1}, status_bits[]={0,0x40,0x20,0x60};
    Fault f={s,r,rank,masks[rank],
             (uint8_t)(r[10]|high|status_bits[rank]|((flags&1)?0:16))};
    return f;
}
/* F6:9CEF. The comparison loads two words from the new slot, but
   retains only the low word between candidates. */
int spas_dtc_select(const uint8_t *m,const uint8_t *rom,unsigned key){
    if(!m||!rom||key>65535)return -2;
    int best=-1;
    unsigned rank=0,low=0;
    for(unsigned i=0;i<98;++i){
        if(be(rom+0x21e89+i*12)!=key)continue;
        Fault f=classify(m,rom,i);
        unsigned hi=be(f.record+13),lo=be(f.record+15);
        if(best<0||f.rank>rank||(f.rank==rank&&(hi||lo>low))){
            best=(int)i;rank=f.rank;low=lo;
        }
    }
    return best;
}
static int reject(uint8_t *out,uint8_t sid,uint8_t error){
    out[0]=127;out[1]=sid;out[2]=error;return 3;
}
int spas_dtc_read(const uint8_t *m,const uint8_t *rom,const uint8_t *q,
                  unsigned n,uint8_t *out,unsigned capacity){
    if(!m||!rom||!q||!out||!n||capacity<3)return -1;
    if(q[0]==0x17){
        if(n!=3)return reject(out,0x17,0x79);
        int i=spas_dtc_select(m,rom,be(q+1));
        if(i<0)return reject(out,0x17,0x12);
        Fault f=classify(m,rom,(unsigned)i);
        if(f.rank && capacity<9)return -1;
        out[0]=0x57;out[1]=(uint8_t)(f.rank!=0);
        if(!f.rank)return 2;
        out[2]=f.descriptor[8];out[3]=f.descriptor[9];out[4]=f.status;
        out[5]=f.record[1];out[6]=f.record[0];out[7]=f.record[2]&15;
        unsigned v=f.record==absent?0:f.record[21],ref=m[0x2387];
        out[8]=(uint8_t)(f.rank==3?30:(v>ref?v-ref:255-ref+v));
        return 9;
    }
    if(q[0]!=0x18)return -1;
    if(n!=4)return reject(out,0x18,0x79);
    if(be(q+2)!=0xff00 && be(q+2)!=0)return reject(out,0x18,0x31);
    unsigned mask;
    switch(q[1]){
    case 0:mask=7;break;
    case 0x20:mask=4;break;
    case 0x40:mask=2;break;
    case 0x60:mask=1;break;
    default:return reject(out,0x18,0x12);
    }
    uint8_t reply[2+3*98]={0x58,0};
    unsigned len=2;
    for(unsigned i=0;i<98;++i){
        Fault f=classify(m,rom,i);
        if(!(f.mask&mask))continue;
        ++reply[1];
        reply[len++]=f.descriptor[8];
        reply[len++]=f.descriptor[8]==0xaa?(uint8_t)i:f.descriptor[9];
        reply[len++]=f.status;
    }
    if(len>capacity||len>256)return -1; /* fixed stock table caps this at 239 */
    memcpy(out,reply,len);
    return (int)len;
}

/* Partial 27 error classification only. No valid authentication request,
   challenge, key, privilege change or positive result is modeled here. */
int spas_access_rejection(const uint8_t *rom,unsigned mode,unsigned size){
    if(!rom||!size||size>65535||mode>31)return -1;
    if(!(mode&rom[0x5726a]))return 0x80;
    /* Only the odd-selector, invalid-length fixture reaches this check. */
    if(size!=2)return 0x13;
    return -1;
}

/* F6:8894 after its table lookup. Direct subcalls use the translated
   routines on a fresh scratch stack. No arbitrary callback addresses. */
int spas_item44(SpasNetwork *net,unsigned k,unsigned addr,unsigned n){
    if(!net||!net->m||!net->rom||!n||n>254||addr<0x1000||addr+n>0x3d00||addr>=0x3d00)return -1;
    uint8_t *m=net->m,args[16]={0};
    uint16_t ptr=(uint16_t)addr;
    const uint8_t *r=net->rom+0x572e5;
    unsigned row=0;
    while(row<44&&r[0]!=k){++row;r+=8;}
    if(row==44)return 0x12;
    int valid=spas_net_subtarget(net->rom,23,k,n+1,m[0x2d03]);
    if(valid<0)return -valid;
    int rc;
    static const uint32_t check[]={0xe08146,0xe081f1,0xe0822f,0xe0828f};
    static const uint32_t group[]={0xf7bd09,0xf9b433,0xf5a39e,0xf78557,0xf787ac,
        0xf6ab5b,0xe28835,0xe28984,0xe2891c,0xf8b837,0xf280c5,0xf7ad1a,0xf496df};
    static const uint8_t index[]={0,1,2,4,4,5,6};
#define SUB(target,value) do{rc=spas_net_run(net,(target),(uint16_t)(value),args);if(rc<0)return rc;rc&=255;}while(0)
    if(k>=0x91&&k<=0x94){
        SUB(check[k-0x91],ptr);return rc?0:0x21;
    }
    if((k>=0xb4&&k<=0xba)||(k>=0xd4&&k<=0xda)){
        unsigned j=(k&15)-4;
        args[0]=(uint8_t)(j==3);args[1]=(uint8_t)(k<0xd4);
        args[2]=(uint8_t)(ptr>>8);args[3]=(uint8_t)ptr;
        SUB(0xf681d5,index[j]);return rc;
    }
    if(k>=0xbc&&k<=0xc8){
        SUB(group[k-0xbc],ptr);
        if(rc!=1)return 0x21;
        /* 878A clears an already-zero local. The call still has side effects. */
        if(k==0xc8){SUB(0xe085d7,ptr);}
        return 0;
    }
    switch(k){
    case 0xb0:case 0xbb:{
        unsigned dst=k==0xb0?0x2e3f:0x2e41;
        m[dst]=(uint8_t)(ptr>>8);m[dst+1]=(uint8_t)ptr;
        m[k==0xb0?0x11a4:0x11a3]=1;
        if(k==0xbb){SUB(0xf5b651,1);}
        return 0x78;
    }
    case 0xb1:
        SUB(0xf5b651,0x78);
        for(unsigned i=0;i<4;++i)m[0x2e38+i]=(uint8_t)((m[addr+i/2]>>(4*(i%2)))&15);
        m[0x11a7]=1;return 0x78;
    case 0xb2:case 0xb3:{
        unsigned dest=be(m+0x11f6)+(k==0xb2?100:110);
        args[0]=(uint8_t)(dest>>8);args[1]=(uint8_t)dest;args[2]=10;
        SUB(0xf6be47,ptr);return rc==1?0:0x21;
    }
    case 0xc9:case 0xca:return 0x31;
    case 0xcb:SUB(0xf9978b,ptr);return rc==1?0:0x21;
    case 0xd0:SUB(0xe0a702,m[addr]);return rc==1?0:0x21;
    case 0xd1:
        /* Stock copies a third byte beyond the two indicated data bytes. */
        for(unsigned i=0;i<3;++i)m[0x2e3c+i]=m[addr+i];m[0x11a5]=1;SUB(0xf5b651,1);return 0x78;
    case 0xd2:
        if(m[addr]>1)return 0x31;
        if(!m[addr]){SUB(0xe0942a,1);}
        else{SUB(0xe0942a,0);SUB(0xf0bfc1,0x44);}
        return 0;
    case 0xe0:case 0xe1:
        /* E0 uses a stack-resident result of E0:9833. Keep the original
           frame here. E1 delegates the variable length and pointer. */
        args[0]=(uint8_t)(n+1);
        SUB(k==0xe0?0xf6820b:0xf9a76f,ptr);return rc;
    default:return -1;
    }
#undef SUB
}



#ifdef SPAS_NET_PROBE
/* Isolated fragments only. Never resume a halted service. A7 is an
   observed marker with no RAM effect in this test environment. */
int spas_fragment(uint8_t *m,unsigned pc,uint16_t *regs){
    if(!m||!regs||regs[3]>65520)return -1;
    uint16_t s=regs[3],a=regs[0]&0xff00;
    switch(pc){
    case 0xe080d5:return 0x810f;
    case 0xe080ff:regs[0]=a|6;return 0x810d;
    case 0xe0895d:regs[0]=a|m[s+13];return m[s+13]?0x89bd:0x8961;
    case 0xe0987d:regs[0]=a|1;m[s+1]=1;return 0x985d;
    case 0xe38070:m[s+1]=0;return 0x807e;
    case 0xf5b2f9:regs[3]+=2;regs[2]=(uint16_t)be(m+s+2);return 0xb2fd;
    case 0xf5b315:case 0xf5b333:case 0xf5b357:case 0xf5b379:
    case 0xf5b431:case 0xf5b4f8:regs[3]+=2;return (pc&65535)+2;
    case 0xf5ba26:regs[3]+=2;regs[0]=a|m[0x2d0e];return 0xba2b;
    case 0xf5ba96:regs[3]+=2;regs[0]=a|m[0x2d01];return 0xba9b;
    case 0xf69792:return 0x97e3;
    case 0xf69806:regs[0]=1;regs[3]+=11;return 0;
    case 0xf698c7:case 0xf698e9:case 0xf698f5:return 0;
    case 0xf699e5:return 0x99f5;
    case 0xf69a25:return 0x9a41;
    case 0xf6878a:m[s]=0;return 0x878c;
    case 0xf69e25:regs[0]=a;return 0x9e32;
    case 0xf69f69:return 0x9f7d;
    case 0xf69fff:regs[0]=a;return 0xa00c;
    default:return -1;
    }
}
#endif
