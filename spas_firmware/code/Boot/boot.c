#include "boot.h"
#include <string.h>
static uint16_t word(const uint8_t *p) {
    return (uint16_t)(256u*p[0]+p[1]);
}
static void store(uint8_t *p,unsigned n) {
    p[0]=(uint8_t)(n>>8); p[1]=(uint8_t)n;
}
int boot_fixture(uint8_t *m,size_t size,const uint8_t *p,size_t length) {
    if (!m || !p || size!=BOOT_LOCAL || length!=BOOT_ROM) return 0;
    memcpy(m+0x4000,p+0x54000,0x4000);
    memcpy(m+0x8000,p+0x44000,0x4000); /* F9 for the task wrappers */
    memcpy(m+0xc000,p+0x5c000,0x4000);
    return 1;
}
/* E2D0 and CF3D use identical copy loops. These are the three observed
   global destinations, projected into local snapshot RAM for RPAGE FD. */
uint16_t boot_reset(uint8_t *m) {
    m[0x16]=0xfd; m[0x15]=0xff;
    memcpy(m+0x2000,m+0xe2c4,12);
    memset(m+0x2386,0,0x3000-0x2386);
    m[0x10]=0x7f;
    return 0xe83b;
}
/* E83B and FE:8953. Treat FE:8BF2 as an opaque decision. The status
   parameter is sampled after earlier clock setup, not at power-on. */
uint16_t boot_route(uint8_t *m,uint8_t status37,uint8_t check_result) {
    m[0x2283]=0; m[0x21ee]=2;
    unsigned request=!(status37&0x40) && word(m+0x1000)==0xa5a5;
    if (status37&0x40) { m[0x1003]=0; m[0x1002]=0; m[0x1004]=255; }
    else m[0x1004]=0;
    store(m+0x1000,0);
    if (request) m[0x21ee]=1;
    if (!request && check_result==1) return word(m+0x7ffe);
    return 0xe870;
}
/* 40B8. Byte values written to the snapshot. No electrical pin model. */
static void port_defaults(uint8_t *m) {
    static const uint16_t regs[]={
        0x258,0x25a,0x25b,0x25c,0x25d,0x25e,0x25f,0x240,0x242,0x243,0x244,0x245,
        0x248,0x24a,0x24b,0x24c,0x24d,0x24e,0x268,0x26a,0x26b,0x26c,0x26d,0x26e,
        0x26f,0x250,0x252,0x253,0x254,0x255,0x256,0x260,0x262,0x263,0x264,0x265,
        0x266,0x267,0x270,0x272,0x274,0x276,0x271,0x273,0x275,0x277,0x278,0x27a,
        0x27c,0x27e,0,2,1,3,8,9,0x32,0x33,0x1e,0xc,0xd
    };
    static const uint8_t values[]={
        24,255,0,0,0,0,255,0,0,0,255,0,3,255,0,0,0,0,0,63,0,0,0,0,
        255,0,124,0,0,0,0,0,255,0,0,0,0,255,0,254,0,0,0,176,0,0,0,255,
        0,0,0,255,0,255,96,118,0,255,128,0,0
    };
    _Static_assert(sizeof regs/sizeof regs[0]==sizeof values,"register count");
    for (unsigned i=0;i<sizeof values;i++) m[regs[i]]=values[i];
}
/* CDD1..CF8F. Model one transient error in the first readback.
   0 means no injection. Stack scratch and clock settling time excluded. */
unsigned boot_application(uint8_t *m,uint8_t extra[58],uint16_t injected_word) {
    if (!extra) return 0;
    if (injected_word && (injected_word<0x100e || injected_word>0x3ffe ||
                          (injected_word&1))) return 0;
    m[0x16]=m[0x7c3e]; m[0x11]=0x10; m[0x17]=m[0x7c3d];
    m[0x15]=m[0x7c3f]; m[0x121]=m[0x7c40]; m[0x3c]=m[0x7c44];
    if (m[0x7c36]&128) {
        m[0x34]=m[0x7c33]; m[0x35]=m[0x7c34]; m[0x3a]=m[0x7c35];
        m[0x39]|=128; m[0x37]=16; m[0x38]|=16;
    }
    m[0x1006]=0;
    unsigned blocks=0;
    for (unsigned end=0x4000;end>0x100e;) {
        unsigned start=end>0x1100 ? end-256 : 0x100e;
        memset(m+start,0x55,end-start);
        if (injected_word>=start && injected_word<end) m[injected_word]^=1;
        for (unsigned a=end;a>start;a-=2) {
            if (word(m+a-2)!=0x5555) { m[0x1006]=255; break; }
            store(m+a-2,0xaaaa);
        }
        for (unsigned a=end;a>start;a-=2) {
            if (word(m+a-2)!=0xaaaa) { m[0x1006]=255; break; }
            store(m+a-2,0);
        }
        memset(m+start,0,end-start);
        if (!blocks) port_defaults(m);
        m[0x3f]=0xaa; m[8]^=4;
        end=start; ++blocks;
    }
    m[0x10]=15;
    memcpy(m+0x1034,m+0x50e7,0x53fb-0x50e7);
    memcpy(extra,m+0x53fb,58); /* 0F:A000..A039, outside local window */
    return blocks;
}
/* 116 hardware entries use LDAB #offset / JMP EAD6. The upper table
   also holds four direct reset/trap addresses. */
uint16_t boot_vector(const uint8_t *m,unsigned offset) {
    if (offset<16 || offset>254 || offset%2) return 0;
    unsigned stub=word(m+0xff00+offset);
    if (offset>=248) return (uint16_t)stub;
    if (stub!=0xe886+5*((offset-16)/2) || m[stub]!=0xc6 ||
        m[stub+1]!=offset || m[stub+2]!=6 || word(m+stub+3)!=0xead6) return 0;
    return word(m+256u*m[0xf0b8]+offset);
}
uint16_t boot_can_entry(const uint8_t *m,unsigned offset,uint8_t *arg) {
    if (!arg) return 0;
    switch (offset) {
        case 0xb0: *arg=m[0x7ef8+((m[0x146]&m[0x147])&6)]; return 0x4872;
        case 0xb2: *arg=0; return 0x4711;
        case 0xb4: return 0x46fb;
        case 0xb6: return 0x41f9;
        default: return 0;
    }
}
/* F9:8F0F. Observe call order, not the bodies. Diagnostic is the return
   from F0:BD6A when the retained signature differs. */
#define JOB(pg,pc) (((uint32_t)0x##pg<<16)|0x##pc)
unsigned boot_init_calls(uint8_t *m,uint8_t diagnostic,uint32_t calls[32]) {
    static const uint32_t first[]={
        JOB(f6,bd30),JOB(e0,9052),JOB(f0,bb30),JOB(f6,a382),JOB(f6,8000),
        JOB(e1,8188),JOB(f3,8a8b),JOB(e7,80b1),JOB(f9,8000),JOB(f9,8250),
        JOB(f7,b865),JOB(f8,82b1),JOB(f9,8381),JOB(f5,a843),JOB(f1,87a2),
        JOB(e6,8000),JOB(e3,809b),JOB(f1,8002)
    };
    static const uint32_t last[]={
        JOB(e3,ba85),JOB(e4,895f),JOB(f9,8120),
        JOB(f4,9ca6),JOB(f9,883f),JOB(f4,b77d),JOB(f6,8029)
    };
    memcpy(calls,first,sizeof first);
    unsigned n=sizeof first/sizeof first[0];
    if (word(m+0x100a)==0xc3a5) {
        unsigned tag=word(m+0x100c);
        if (tag==0x82e1 || tag==0x281e) calls[n++]=JOB(f5,b231);
    } else {
        calls[n++]=JOB(f0,bd6a);
        if (diagnostic!=2) calls[n++]=JOB(f5,b290);
        store(m+0x100a,0xc3a5); store(m+0x100c,0xc814);
        calls[n++]=JOB(f1,800b);
    }
    memcpy(calls+n,last,sizeof last);
    memset(m+0x3559,0,3);
    return n+sizeof last/sizeof last[0];
}
void boot_timer_start(uint8_t *m,uint16_t count) {
    if (m[0x1006]) m[0x1006]=2;
    m[0x46]=0xa8; m[0x6e]=95; store(m+0x3557,count);
}
/* F9:8D28..8E08. Single cooperative dispatch, no catch-up while loop. */
unsigned boot_poll(uint8_t *m,uint16_t count) {
    static const uint8_t periods[3]={4,10,20};
    unsigned slot=20;
    uint16_t ref=word(m+0x3557);
    if ((uint16_t)(ref-count)>=2500) {
        store(m+0x3557,ref+2500u);
        uint16_t tick=(uint16_t)(word(m+0x1320)+1);
        store(m+0x1320,tick);
        if (tick==65535) m[0x1006]|=1;
        for (unsigned j=0;j<3;j++) m[0x3556 - j]++;
        store(m+0x354c,0x8fc4); store(m+0x354e,0xf900);
        slot=tick&3u;
    } else {
        for (unsigned j=0;j<3;j++) {
            uint8_t *age=m+0x3556 - j,*index=m+0x3553 - j;
            if (*age>=periods[j] && *index>=4) {
                *age=(uint8_t)(*age-periods[j]); *index=0;
            }
        }
        for (unsigned j=0;j<3;j++) {
            uint8_t *index=m+0x3553 - j;
            if (*index<4) { slot=4*(j+1)+(*index)++; break; }
        }
        if (slot==20) { m[0x3550]=(uint8_t)((m[0x3550]+1)&3); slot=16+m[0x3550]; }
    }
    memcpy(m+0x354c,m+0x7c45+4*slot,4);
    return slot;
}
/* Expand the ROM-specific straight-line CALL/RTC wrappers. Slot 20 is the
   common tick prefix, whose watchdog writes are outside this call list. */
unsigned boot_jobs(const uint8_t *m,unsigned slot,uint32_t calls[8]) {
    if (slot>20 || slot==19 || !calls) return 0;
    unsigned pc=slot==20?0x8fdd:word(m+0x7c45+4*slot);
    if (pc<0x8fdd || pc>0x90cd) return 0;
    unsigned n=0;
    while (n<8 && m[pc]==0x4a) {
        calls[n++]=((uint32_t)m[pc+3]<<16)|word(m+pc+1);
        pc+=4;
    }
    return m[pc]==10?n:0;
}

/* This dump contains 22 paged records of type 0x81. Only those records
   are supported. Fold up to 1024 bytes per call as in FF:CFE7. */
int boot_scan(uint8_t *m,const uint8_t *p,size_t size) {
    if (!m || !p || size!=BOOT_ROM) return -1;
    unsigned i=m[0x3559],chunk=m[0x355a];
    if (i>=154 || i%7 || chunk>=16) return -1;
    const uint8_t *r=m+0x4000+i;
    unsigned pg=r[2],start=word(r+3),end=word(r+5);
    if (r[0]!=129 || !((pg>=224 && pg<=231)||pg>=240)) return -1;
    unsigned base=pg==253 ? 0x4000u : (pg==255 ? 0xc000u:0x8000u);
    start+=chunk*1024;
    if (start<base || start>=end || end>base+0x4000) return -1;
    unsigned pos=(pg-(pg<240?224u:232u))*16384+start-base;
    unsigned n=end-start>1024?1024:end-start;
    uint8_t v=m[0x355b];
    for (unsigned j=0;j<n;j++) v=(uint8_t)(((v<<1)|(v>>7))^p[pos+j]);
    m[0x355b]=v;
    if (start+n!=end) { m[0x355a]++; return 0; }
    if (r[7]) {
        m[0x3559]+=7; m[0x355a]=0; return 0;
    }
    memset(m+0x3559,0,3);
    return v==r[8]?1:2;
}
