/* Stock 98 event descriptors, F0:BC28 input and BB92 periodic pass.
   Only a scratch model. No CAN, EEPROM or device interfaces. */
#include "faults.h"
#include <string.h>
/* F5:AAD0..AB15. BF44 status per slot, prior to the BC28 call. */
int spas_fault_66(const uint8_t result[6]){
    if(!result)return -1;
    int invalid=0,fail=0;
    for(unsigned i=0;i<6;++i){
        if(result[i]>5)return -1;
        if(result[i]==1||result[i]==5)fail=1;
        else if(result[i]!=0)invalid=1;
    }
    return invalid?2:fail;
}
/* F9:90CD. completion is the low byte returned by F9:8E09. */
int spas_fault_65(uint8_t *m,uint8_t completion){
    if(!m)return -1;
    if(m[0x355a]==255||!completion)return 2;
    int fail=m[0x355b]!=0;
    m[0x3559]=m[0x355a]=m[0x355b]=0;
    return fail;
}
static unsigned word_at(const uint8_t *p){return (unsigned)p[0]*256+p[1];}
static const uint8_t *bank(const uint8_t *p,unsigned addr){return p+0x18000+addr;}
static unsigned padded(unsigned n){return n?1+n:0;}
int spas_fault_rule(const uint8_t *p,unsigned i,SpasFaultRule *out){
    if(!p||!out||i>=98)return -1;
    const uint8_t *d=bank(p,0x9e81+i*12);
    SpasFaultRule r={0};
    r.enable=(word_at(d)<<16)|word_at(d+2);
    r.key=(uint16_t)word_at(d+8);
    r.family=d[4]>>4;
    unsigned ref=bank(p,0x9e1f)[i];
    if(ref!=255){
        if(ref>=24)return -1;
        const uint8_t *v=bank(p,0x9dd7+3*ref);
        unsigned pos=word_at(v);
        if(v[2]>3||pos<0x9d9e||pos+v[2]>0x9dd7)return -1;
        r.ref_count=v[2];memcpy(r.refs,bank(p,pos),v[2]);
    }
    for(unsigned j=0;j<33;++j)if(bank(p,0xa339)[j]==i)r.cycle=1;
    switch(r.family){
    case 1: /* B39F, B447. Saturating weighted reports. */
        r.first=(uint16_t)((d[4]&15)*2+(d[5]>>7));
        r.second=(d[5]>>3)&15;r.limit=(uint16_t)(word_at(d+5)&2047);break;
    case 2: /* B51E, B660, B5D4. Reload followed by two countdowns. */
        r.first=(uint16_t)((word_at(d+4)>>4)&255);
        r.second=(uint16_t)(word_at(d+5)&4095);
        if(r.first)++r.first;else if(r.second)++r.second;
        break;
    case 4:{ /* B6D9, B7C9. No direct effect at B920. */
        if(d[5]>=5)return -1;
        const uint8_t *v=bank(p,0xa32a+3*d[5]);
        unsigned pos=word_at(v);
        if(v[2]>5||pos<0xa319||pos+v[2]>0xa32a)return -1;
        r.members=v[2];memcpy(r.child,bank(p,pos),v[2]);break;
    }
    case 5: /* B921, B947. Policy, transform and destination. */
        r.first=(d[4]>>2)&3;r.second=d[4]&3;
        r.members=1;r.child[0]=d[5];break;
    case 6: /* B9A5, BA90, BA24. Rising/falling countdowns. */
        r.first=(uint16_t)padded(((word_at(d+4)&4095)<<1)|(d[6]>>7));
        r.second=(uint16_t)padded(d[6]&127);break;
    default:return -1;
    }
    *out=r;return 0;
}
int spas_fault_references(const uint8_t *m,const SpasFaultRule *r){
    if(!m||!r||r->ref_count>3)return -1;
    int result=0;
    for(unsigned j=0;j<r->ref_count;++j){
        if(r->refs[j]>=98)return -1;
        unsigned f=m[0x2261+3*r->refs[j]];
        if(f&4)return 2;
        if(f&8)result=1; /* all stock references point to lower indices */
    }
    return result;
}
static int ready(SpasNetwork *net){
    return net&&net->m&&net->rom&&
        memcmp(net->m+0x9d00,bank(net->rom,0x9d00),0x72c)==0;
}
/* B119 and the shared log routines are left to the CPU12X translation.
   The functions below select and call the actual converted handlers. */
static int dispatch(SpasNetwork *net,unsigned event,unsigned value,unsigned depth){
    if(event>=98||value>1||depth>1)return -1;
    uint8_t *m=net->m;
    if(!m[0x2118])return 0;
    unsigned alias=m[0x9d3c+event],pos=0x9d3c+event,n=1;
    if(alias>=245){
        unsigned addr=0x9d1e+(255-alias)*3;
        pos=word_at(m+addr);n=m[addr+2];
        if(pos<0x9d00||pos+n>0x9d1e||n!=3)return -1;
    }
    unsigned enabled=(word_at(m+0x2108)<<16)|word_at(m+0x210a);
    for(unsigned j=0;j<n;++j){
        unsigned i=m[pos+j],a=0x9e85+12*i;
        SpasFaultRule rule;
        if(spas_fault_rule(net->rom,i,&rule)<0)return -1;
        if((rule.enable&enabled)!=rule.enable)continue;
        unsigned target;
        switch(rule.family){
        case 1:target=0xf0b447;break;
        case 2:target=0xf0b660;break;
        case 4:continue;
        case 5:
            if(rule.first!=2||rule.second!=3)return -1;
            if(value&&dispatch(net,rule.child[0],0,depth+1)<0)return -1;
            continue;
        case 6:target=0xf0ba90;break;
        default:return -1;
        }
        uint8_t args[16]={(uint8_t)(a>>8),(uint8_t)a,(uint8_t)value,(uint8_t)i};
        if(spas_net_run(net,target,(uint16_t)(0x225f+i*3),args)<0)return -1;
    }
    return 0;
}
int spas_fault_input(SpasNetwork *net,unsigned event,unsigned value){
    return ready(net)?dispatch(net,event,value,0):-1;
}
static int tick(SpasNetwork *net,unsigned i){
    SpasFaultRule r;
    if(spas_fault_rule(net->rom,i,&r)<0||!r.cycle)return -1;
    uint8_t *m=net->m;
    unsigned mask=(word_at(m+0x2108)<<16)|word_at(m+0x210a);
    if(!m[0x2118]||(r.enable&mask)!=r.enable)return 0;
    unsigned a=0x9e85+i*12;
    unsigned target=r.family==1?0xf0b428:r.family==2?0xf0b5d4:r.family==4?0xf0b7c9:0xf0ba24;
    uint8_t args[16]={(uint8_t)(a>>8),(uint8_t)a,(uint8_t)i};
    return spas_net_run(net,target,(uint16_t)(0x225f+i*3),args)<0?-1:0;
}
int spas_fault_tick_row(SpasNetwork *net,unsigned i){return ready(net)?tick(net,i):-1;}
int spas_fault_cycle(SpasNetwork *net){
    if(!ready(net))return -1;
    int rc=spas_net_run(net,0xf0abdd,0,NULL);
    if(rc<0)return rc;
    for(unsigned j=0;j<33;++j)if(tick(net,net->m[0xa339+j])<0)return -1;
    return 0;
}
