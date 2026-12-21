/* Offline scheduler slices. No timers, sockets, controller or disk I/O. */
#include "network.h"
#include "can_core.h"
#include "../StockStudy2/choices.h"
#include <string.h>

/* Project F0's constant tables temporarily. The high scratch window also
   holds projected global variables for other banks, so restore it on exit. */
static int diagnostic(SpasNetwork *net,unsigned entry,uint16_t key,uint8_t arg){
    uint8_t save[16384],args[16]={arg};
    uint8_t *window=net->m+0x8000;
    memcpy(save,window,sizeof save);
    memcpy(window,net->rom+0x20000,sizeof save);
    int rc=entry==0xf0bc28 ? spas_net_run(net,entry,key,args)
                           : peripheral_exec(net->m,net->rom,entry,key,args,NULL,-1);
    memcpy(window,save,sizeof save);
    return rc;
}
static int service(uint8_t *m,uint32_t id,uint16_t d,uint16_t sp,void *ctx){
    SpasNetwork *net=ctx;
    uint16_t trace[8];
    switch(id){
    case 0xfd49e7:case 0xfd422c:case 0xfd4445:case 0xfd49fb:case 0xfd4a2b:
    case 0xfd4514:case 0xfd44b3:
        return spas_core(m,65536,id&65535,d,0,trace);
    case 0xf781b6:
        return control_from_ram(m,net->rom)?0:-1; /* return value unused by 9095 */
    case 0xf49e88:return spas_tx_912(m,65536);
    case 0xf0bc28:case 0xf0bd6a:case 0xf0bd72:
        return diagnostic(net,id,d&255,m[sp]);
    case 0xf880d2:case 0xf880dd:
        /* Single-threaded replay. Interrupt masking has no competing ISR. */
        return d;
    default:
        return net->service?net->service(m,id,d,sp,net->context):-1;
    }
}
int spas_net_run(SpasNetwork *net,uint32_t entry,uint16_t d,const uint8_t *args){
    if(!net||!net->rom||!net->m)return -1;
    return network_exec(net->m,net->rom,entry,d,args,service,net);
}
static int event(void *ctx,unsigned id,uint16_t data){
    SpasNetwork *net=ctx;
    if(id==0xf0bc28)return diagnostic(net,id,data>>8,(uint8_t)data);
    return spas_net_run(net,id,data,NULL);
}
int spas_net_rx(SpasNetwork *net){
    if(!net||!net->rom)return -1;
    return spas_core_event(net->m,0x4711,0,net->trace,event,net);
}
int spas_net_done(SpasNetwork *net,unsigned box){
    if(!net||!net->rom)return -1;
    return spas_core_event(net->m,0x4872,box,net->trace,event,net);
}
int spas_net_fast(SpasNetwork *net){
    /* F4:9DAA. Publish the already scheduled BB48 sample, then run
       conditional producers, reception checks and counter supervision. */
    if(!net||!net->rom)return -1;
    int result=spas_tx_912(net->m,65536);
    if(result<0||spas_net_run(net,0xf49dae,0,NULL)<0)return -1;
    return result;
}
int spas_net_slow(SpasNetwork *net){
    /* F9:909E -> F4:A5B5. Pack, poll, resolve HMI, request, update masks. */
    return spas_net_run(net,0xf9909e,0,NULL)<0?-1:0;
}


int spas_net_panel(SpasNetwork *net){
    if(!net||!net->m)return -1;
    choices_cluster_flags(net->m); /* F1:88B4 and F5:AC0A */
    return 0;
}

/* Replay one observed CAN0 interrupt on scratch RAM. There is no implied
   arbitration priority or interrupt latency. Reject nested or unordered
   timestamps, which need an instruction-level interleaving model. */
int spas_net_irq(SpasNetwork *net,const SpasIrqSample *sample,SpasIrqResult *result){
    static const uint16_t entries[4]={0x420e,0x4207,0x4227,0x4222};
    if(!net||!net->m||!net->rom||!sample||!result)return -1;
    unsigned v=sample->vector;
    if(v<0xffb0||v>0xffb6||(v&1)||sample->request>sample->start||
       sample->start>=sample->finish||sample->start<result->previous_finish)return -1;
    const uint8_t *ptr=net->rom+0x50000+v-0x8000;
    unsigned entry=ptr[0]*256u+ptr[1],box=0;
    unsigned stub=net->rom[0x50000+v]*256u+net->rom[0x50001+v];
    if(stub!=0xea16u+(v-0xffb0u)/2u*5u||net->rom[0x5f0b8]!=0x7f)return -1;
    if(entry!=entries[(v-0xffb0)/2])return -1;
    int rc;
    if(entry==0x4207)rc=spas_net_rx(net);
    else if(entry==0x420e){
        /* FD:420E selects exactly one pending TX buffer. */
        box=net->m[0x7ef8+(net->m[0x146]&net->m[0x147]&6)];
        rc=spas_net_done(net,box);
    }else rc=spas_core(net->m,65536,entry,0,0,net->trace);
    if(rc<0)return rc;
    result->previous_finish=sample->finish;
    result->latency=sample->start-sample->request;
    result->duration=sample->finish-sample->start;
    result->entry=entry;result->mailbox=box;
    return rc;
}
/* FD:422C configuration 0 and F9:8D18 timer setup. The caller supplies
   clock frequencies. The scheduler comparison is not an interrupt period. */
int spas_net_clocks(const uint8_t *rom,uint32_t oscillator_hz,uint32_t bus_hz,SpasClocks *out){
    if(!rom||!out||!oscillator_hz||!bus_hz)return -1;
    const uint8_t *can=rom+0x57eac,*init=rom+0x44d18;
    if(init[0]!=0xc6||(init[1]&0x88)!=0x88||init[5]!=0xc6||init[19]!=0x8c)return -1;
    out->sample_tq=2u+(can[3]&15);
    out->tq_per_bit=out->sample_tq+1u+((can[3]>>4)&7);
    out->clocks_per_bit=out->tq_per_bit*(1u+(can[2]&63));
    out->can_clock_hz=(can[1]&64)?bus_hz:oscillator_hz;
    out->bus_clock_hz=bus_hz;
    out->ect_divisor=1u+init[6];
    out->poll_threshold=init[20]*256u+init[21];
    return 0;
}

/* F5:B6E8. A row index is not a SID. The two ROM tables are addressed
   through the fixed page projection, as in the instruction translation. */
#define STEP(entry,input) do { int rc_=spas_net_run(net,entry,(uint16_t)(input),NULL); if(rc_<0)return rc_; } while(0)
static unsigned be16(const uint8_t *m,unsigned i){return m[i]*256u+m[i+1];}
/* F5:B690. Only the low five bits are replaced. Keep the two intermediate
   calls in order, including any termination before the final store. */
int spas_net_transition(SpasNetwork *net,uint16_t next){
    if(!net||!net->rom||!net->m)return -1;
    uint8_t *m=net->m;
    if(!next)return SPAS_HALT_DIAGNOSTIC; /* 9C1F ends at 9C23 */
    uint8_t args[16]={0,(uint8_t)(m[0x2d03]&31)};
    int rc=spas_net_run(net,0xf5b731,next,args);
    if(rc<0)return rc;
    args[1]=m[0x2d03]&31;
    rc=spas_net_run(net,0xf69c38,next,args);
    if(rc<0)return rc;
    m[0x2d03]=(uint8_t)((m[0x2d03]&224)|(next&31));
    return 0;
}

/* F5:B7DD. Index 25 means no match. The assembly keeps the largest
   matching prefix length on failed rows and stops on a smaller key.
   Output is the low byte of 2 shifted left by that saved length. */
int spas_net_match(const uint8_t *m,uint16_t request,uint16_t descriptor,uint16_t *prefix_mask){
    if(!m||!prefix_mask||descriptor>65522)return -1;
    const uint8_t *r=m+descriptor;
    unsigned width=r[1]&15,step=width+((r[2]&32)?0:(r[1]>>4));
    if(!width||request+width>65536)return -1;
    unsigned best=0,choice=25;
    for(unsigned pos=r[6],i=0;;pos+=step,++i){
        unsigned n=0;
        while(n<width && m[request+n]==m[0x72df+pos+n])++n;
        if(n==width){choice=r[5]+i;break;}
        if(n>best)best=n;
        if(m[request+n]<m[0x72df+pos+n]||pos+step>=r[13])break;
    }
    *prefix_mask=(uint8_t)(2u<<best);
    return (int)choice;
}

/* This is an independent, side-effect-free prediction of both ROM
   dispatches. It never invokes an address supplied by the caller. */
int spas_net_service_target(const uint8_t *rom,unsigned row){
    if(!rom||row>=25)return -1;
    unsigned at=0x571e5+row*10+6;
    return (int)(be16(rom,at)+65536u*rom[at+2]);
}
int spas_net_subtarget(const uint8_t *rom,unsigned row,unsigned key,unsigned length,unsigned state){
    if(!rom||key>255||length>65535)return -1;
    unsigned base,count,stride=7;
    switch(row){
    case 9:base=0x57bca;count=14;break;
    case 11:base=0x57a22;count=45;break;
    case 23:base=0x572e5;count=44;stride=8;break;
    default:return -1;
    }
    if(row==23?length<2:length!=1)return -0x79;
    for(unsigned i=0;i<count;++i){
        const uint8_t *r=rom+base+i*stride;
        if(r[0]!=key)continue;
        if(!(r[2]&state&31))return -0x12;
        if(r[1])return -0x33; /* F6:A353 returns the masked mode with A=0 */
        if(stride==8&&r[7]&&length!=1u+r[7])return -0x79;
        return (int)(be16(r,3)+65536u*r[5]);
    }
    return -0x12;
}

int spas_net_mode(SpasNetwork *net,uint16_t row){
    if(!net||!net->rom||!net->m||row>=25)return -1;
    uint8_t *m=net->m;
    unsigned index=m[0x71e9+10*row];
    if(index==6)return 0;
    if(index>5)return -1;
    unsigned pair=0x70f4+index*2;
    STEP(0xf8808e,pair);
    if(m[pair]&m[0x2d03]&31){
        /* B690 first updates timers, then calls 9C38, then stores mode. */
        int rc=spas_net_transition(net,m[pair+1]&31);
        if(rc<0)return rc;
    }
    STEP(0xf880b4,0);
    return 0;
}
/* F5:BBD5. A callback may update state, so each phase rereads the RAM. */
int spas_net_diag(SpasNetwork *net,uint16_t initial_d){
    if(!net||!net->rom||!net->m)return -1;
    uint8_t *m=net->m;
    if(m[0x2d0e]&64){
        STEP(0xf8808e,initial_d);
        m[0x2d0e]&=191;
        STEP(0xf880b4,0);
        STEP(0xf5bde8,0);
        unsigned status=m[0x2d10]?4:1;
        if(m[0x2cf2])status=(status&~1u)|2;
        if(m[0x2d11]&4){
            unsigned row=m[0x2d00];
            if(row>=25)return -1;
            unsigned slot=m[0x71ea+10*row];
            if(slot>=3)return -1;
            unsigned desc=0x71d9+4*slot;
            unsigned target=be16(m,desc)+((unsigned)m[desc+2]<<16);
            if(target!=0xf5bcf5 && target!=0xf6a2dd && target!=0xf5bd94)return -1;
            STEP(target,status);
        }
        if(status&1){
            int result=spas_net_mode(net,m[0x2d00]);
            if(result<0)return result;
        }
    }
    if(m[0x2d0e]==2){
        unsigned buf=be16(m,0x2d0c);
        if(buf>65522)return -1;
        m[0x2d0e]=4;
        m[0x2cfb]=(uint8_t)((m[0x2cfb]&252)|(m[buf+4]==1?2:1));
        m[0x2d13]=m[be16(m,buf+10)];
        memmove(m+0x2cf5,m+buf+8,2);
        m[0x2cf2]=0;
        STEP(0xf5b8c0,m[0x2d13]);
    }
    if(m[0x2d0e]==16){
        unsigned buf=be16(m,0x2d0c);
        if(buf>65522)return -1;
        if(m[buf+5])return 0;
        m[0x2d08]=m[0x2d09]=0;
        m[0x2d0e]=32;
        memmove(m+buf+8,m+0x2cf9,2);
        m[buf+5]=(m[0x2cf0]&16)?2:(m[0x2cf2]?3:1);
        memcpy(m+buf+12,m+buf+10,2);
        STEP(0xf5b41d,buf);
    }
    return 0;
}
/* F6:895E. Each continuation is optional. Read the next flag after the
   previous call because a completion can change the diagnostic state. */
int spas_net_pending(SpasNetwork *net){
    static const uint32_t entry[]={0xf68506,0xf6829c,0xf687e6,0xf68433,0xf68349};
    if(!net||!net->rom||!net->m)return -1;
    for(unsigned i=0;i<5;++i){
        unsigned flag=net->m[0x11a3+i];
        if(flag)STEP(entry[i],flag);
    }
    return 0;
}
#undef STEP
