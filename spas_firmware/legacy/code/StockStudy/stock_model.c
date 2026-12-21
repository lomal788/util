#include "stock_model.h"
#include <string.h>
static u16 word(const u8 *a) { return (u16)(a[0]*256u+a[1]); }
static void put(u8 *a,u16 n) { a[0]=(u8)(n>>8); a[1]=(u8)n; }
static int signed16(u16 n) { return n<32768 ? (int)n : (int)n-65536; }

/* E3:BA2A, B758. Only the defined in-range path, no wrap on invalid input. */
bool record_slice(unsigned id,unsigned rel,unsigned count,u16 *local) {
    if(id>=NUM_REC || rel<0x234 || rel>0x63e || count>255 || count>0x63e-rel) return false;
    *local=(u16)(0x924f+id*REC_BYTES+rel-0x234);
    return true;
}
/* Decode only this dump's observed series of records. Reject holes and duplicates. */
bool dcopy(const u8 raw[32768],unsigned logical,u8 out[REC_BYTES]) {
    u8 seen[REC_BYTES]={0};
    unsigned taken=0;
    if(logical!=0x364 && logical!=0x7bc) return false;
    for(unsigned j=0x1200;j<0x2800;j+=256){
        if(word(raw+j)!=0xf93f || word(raw+j+2)!=6 || word(raw+j+4)!=0xe5+(j-0x1200)/256) return false;
        for(unsigned k=j+6;k<j+256;k+=10){
            unsigned pos=8u*word(raw+k);
            for(unsigned b=0;b<8;b++){
                unsigned offset=pos+b-logical;
                if(offset>=REC_BYTES) continue;
                if(seen[offset]) return false;
                seen[offset]=1; taken++;
                out[offset]=raw[k+2+b];
            }
        }
    }
    return taken==REC_BYTES;
}
/* E4:9049, 8F13, 8FA8. Enables represent the E0:972D results.
   Supply zero for the second group if E0:9758 returns zero. */
u16 sensor_addr(u8 i) {
    if(i>=12) return 0;
    return (u16)((i<6?0x26af:0x267e)+2*i);
}
u16 minimum(const u16 v[12],unsigned bank,u8 enables) {
    u16 best=0xffff;
    if(bank>1) return best;
    for(unsigned j=0;j<3;j++){
        if(!(enables & (1u<<(bank*4+j)))) continue;
        unsigned a=6*bank+j,b=6*bank+5-j;
        if(v[b]<best) best=v[b];
        if(v[a]<best) best=v[a];
    }
    return best;
}
/* F9:A9D0. FD:7CA7 is the identity map 0..3. Last threshold must be 0.
   With no match the original reads an uninitialized stack slot. */
u8 bucket(u16 sample,u8 prev,const u8 thresholds[4]) {
    for(u8 i=0;i<4;i++){
        unsigned t=thresholds[i];
        if(prev<4 && prev==i+1 && t && t<250) t+=5;
        if(sample>=t) return i;
    }
    return 0xff; /* out of model */
}
/* F1:B6F2. a[0..4] are stack bytes +5..+9 after prologue. */
u8 space_state(u8 *m,u8 s,const u8 a[5]) {
    switch(s){
    case 0: return (u8)(a[0]==1);
    case 1: case 4:
        if(!a[0]) return 0;
        if(a[1] && a[2] && !a[3]) return 2;
        break;
    case 2:
        if(!a[0]) return 0;
        if(!a[2] || (!m[0x2430] && !a[4] && m[0x242c]!=6)) return 5;
        if(m[0x2432]==1) return 3;
        break;
    case 5:
        if(!a[0]) return 0;
        if(m[0x2434]==1){ m[0x2434]=0; return 4; }
        break;
    }
    return s;
}
/* F5:9F0B. Caller supplies the reference selected by B974.
   REJECT marks the call to F1:B782, its RAM initialization is outside this model. */
int candidate(u8 phase,u8 ready,u8 valid,u8 side,u16 ry,u16 oy,
              u16 ra,u16 oa,u8 neg,u8 pos,u16 aux) {
    if(phase!=5) return INACTIVE;
    if(!ready || !valid) return REJECT;
    int dy=signed16((u16)(side?oy-ry:ry-oy)); /* STD sets N and clears V */
    int limit=10*(dy<0?neg:pos);
    if(dy<0) dy=signed16((u16)-dy);
    int delta=signed16(ra)-signed16(oa);
    if(delta<0) delta=-delta;
    return dy<limit && delta<aux ? ACCEPT : REJECT;
}
/* F1:8BBE. side represents the resolved stack byte at 8BE4. */
void mode_hmi(u8 *m,u8 mode,u8 side,u8 a023,u8 b99) {
    bool g0=mode==2 || mode==4, g1=mode==3 || mode==5;
    m[0x238e]=(u8)g1;
    if(g0 || g1) m[0xac5a]=(u8)((m[0xac5a]&0xfd)|((g0?a023:b99)?2:0));
    m[0x238d]=(u8)(side==1);
}
/* F8:8307 and 8347. Event bits stay set until consumed elsewhere. */
u8 debounce(u8 s,u8 high) {
    if((s>>7)==(high!=0)) return (u8)(s&0xf0);
    s++;
    if(s&8){
        s^=0x88;
        s|=(s&0x80)?0x40:0x20;
    }
    return s;
}
void button_sample(u8 *m) {
    m[0x3393]=debounce(m[0x3393],m[8]&8);
    m[0x3392]=debounce(m[0x3392],m[0x250]&128);
}
void switch_masks(u8 *m) {
    m[0x3388]=(u8)((m[0x3388]&0xf0)|((m[0x3389]&16)?5:0)|((m[0x3389]&32)?10:0));
}
void indicators(u8 *m) {
    m[0x258]=(u8)((m[0x258]&63)|((!m[0x3613] && m[0x3616]<128)?128:0)
                                   |((!m[0x3617] && m[0x361a]<128)?64:0));
    if(!m[0x361b]) m[0x133c]=0;
}

static void restart_a(u8 *m) { /* BA93 then BE4B */
    put(m+0xaea6,100);
    m[0xaeb1]=(u8)((m[0xaeb1]&0x9f)|0x20);
}
static void restart_b(u8 *m) { put(m+0xaeaa,100); m[0xaeb0]&=0x9f; }
static void to3(u8 *m) { m[0xae9d]=3; m[0x1185]=1; }
/* F4:BDAE. HMI state has no assumed one-to-one mapping to parking modes.
   A later assignment can supersede an earlier one in the same invocation. */
void hmi_step(u8 *m,u16 bc9a) {
    u8 *x=m+0x2abb, *state=m+0xae9d, *code=m+0x2aba;
    u8 old=*state, variant=(u8)(1+(x[5]==1)+2*(x[6]!=1));
    bool show=x[6]!=2, gate=(m[0xaeb1]&64)!=0, active=gate && bc9a!=0;
    switch(old) {
    default: /* AD05 */
        *code=m[0xaeaf]=m[0xaeae]=0;
        if(!x[0]){ restart_a(m); return; }
        if(x[7]){ *state=9; return; }
        *state=x[2]?6:x[1]?5:2;
        if(x[4]) to3(m);
        if(x[15]){ *state=1; *code=0x21; }
        return;
    case 1:
        if(show) *code=0x21;
        if(x[7]){ *state=9; restart_b(m); }
        else if((m[0xaeb0]&64) || !(m[0xaeb0]&32)){ *state=2; restart_a(m); }
        return;
    case 2:
        m[0xaeae]=m[0xaeaf];
        if(show) *code=m[0xaeaf]=variant;
        if(x[7]) *state=9;
        else if(active) {
            *state=x[2]?6:x[1]?5:4;
            if(x[4]) to3(m);
        }
        return;
    case 3:
        if(show) {
            m[0xaeae]=variant;
            *code=variant;
            if(active){
                if(m[0x1185]==1) m[0x1185]=0;
                else *code=0x20;
            }
        }
        if(x[7]) *state=9;
        else if(!x[4] && gate) *state=x[2]?6:x[1]?5:4;
        return;
    case 4: case 5: case 6:
        if(show){
            m[0xaeaf]=variant;
            *code=(u8)((old==6?16:6)+variant);
        }
        if(old==6){
            if(x[3]) *state=7;
            else if(!x[2]) *state=x[1]?5:4;
        } else {
            if(!show && x[3]) *state=7;
            if(old==4){ if(x[1]) *state=5; }
            else if(x[2]) *state=6;
            else if(!x[1]) *state=4;
        }
        if(x[4]) to3(m);
        if(x[7]) *state=9;
        if(m[0xaeaf]!=m[0xaeae]){ *state=2; m[0xaeaf]=m[0xaeae]; }
        return;
    case 7:
        *code=0x17;
        if(x[8]) *state=8;
        if(x[7]) *state=9;
        return;
    case 8:
        *code=x[9]==1?0x1a:0x19;
        if(x[3] && !x[8]) *state=7;
        if(x[7]) *state=9;
        return;
    case 9:
        *code=0;
        if(x[7] && x[7]!=2 && x[7]!=m[0xae9f]){
            put(m+0xaea0,x[7]==6?203:13);
            m[0xae9f]=x[7];
        }
        if(!word(m+0xaea0)) x[7]=m[0xae9f]=m[0xae9e]=*state=0;
        return;
    }
}
void hmi_cycle(u8 *m,u16 bc9a) {
    memcpy(m+0x2abb,m+0x2388,16);
    u16 n=word(m+0xaea0);
    if(n){ put(m+0xaea0,(u16)(n-1)); m[0xae9e]=1; }
    if(m[0x2ac2]){ m[0xae9d]=9; restart_b(m); }
    hmi_step(m,bc9a);
}
static void merge(u8 *m) {
    m[0x368c]=(u8)((m[0x368c]&0xfc)|(m[0x2a56]&3));
}
void display(u8 *m,u8 code) {
    m[0x368b]=code;
    m[0x116c]=0;
    if(code) m[0x2a56]|=2; else m[0x2a56]&=1;
    merge(m);
}
void timed(u8 *m,u8 code,u8 duration) {
    if(duration<255 && !m[0x116c]){ m[0x116c]=1; m[0x116d]=duration; }
    if(m[0x116c]==1){
        if(m[0x116d]){ m[0x116d]--; m[0x368b]=code; m[0x2a56]|=2; }
        else { m[0x368b]=0; m[0x2a56]&=1; m[0x3389]&=0xfe; }
    } else m[0x368b]=code;
    merge(m);
}
/* BECB to BF93, return value is B at the boundary of B23F. */
u8 display_route(u8 *m) {
    u8 x=m[0x2ac2], code=0;
    if(x && x!=2 && x<34){
        if(x==3) code=0x20;
        else if(x==6){ code=0x22; m[0x1189]=255; }
        else {
            code=(x==20 || x==21 || x==32)?0x1c:
                 (x==9 || x==10 || x==24 || x==25)?0x1f:0x1e;
            m[0x1189]=3;
        }
    }
    if(m[0xaeb2]){
        if(m[0x3389]&1){ code=0x1e; m[0x1189]=3; }
        else {
            code=m[0x2aba]=m[0xae9d]=0;
            if(m[0xaeb2]==1) m[0xaeb2]=0;
            put(m+0xaea6,100);
            m[0xaeb1]&=0x9f;
        }
    }
    if(code) timed(m,code,m[0x1189]);
    else { code=m[0x2aba]; display(m,code); }
    return code;
}
/* F4:B395 to B3EC. Take a stable snapshot of both groups before classification. */
void display_distances(u8 *m) {
    for(unsigned k=0;k<2;k++){
        unsigned src=k?0x26bf:0x269a, dst=k?0x2a9c:0x2aa8;
        memcpy(m+dst,m+src,12);
        for(unsigned j=4;j<=6;j+=2)
            if(word(m+dst+j)>word(m+src+12))
                put(m+dst+j,word(m+src-16+j));
    }
}
/* F4:BFA9 */
u8 key_class(u8 h) {
    if((h>=1 && h<=4) || h==0x21) return 1;
    return h?255:0;
}
/* F8:80E2. E0:8140 returns zero for this ROM. The previous bit 3
   is consumed before the current PTM7 input is sampled. */
void button_events(u8 *m) {
    u8 *f=m+0x3389, group=key_class(m[0x2aba]);
    *f&=0xef;
    if(m[0x3394]){
        if(m[0x3393]&32){ *f|=16; m[0x3393]&=0x9f; }
        if(m[8]&8) *f&=0xfb; else *f|=4;
    }
    if((*f&8) && group==1){
        if(m[0x3390]<75){ *f&=0xbf; m[0x3390]++; }
        else { m[0x3390]=75; *f|=64; }
    } else m[0x3390]=0;
    m[0x338f]=0;
    *f&=0xdf;
    if(m[0x3394]){
        if(m[0x3392]&32){ *f|=32; m[0x3392]&=0x9f; }
        if(m[0x250]&128){ *f&=0xf7; m[0x338d]=0; }
        else { *f|=8; m[0x338d]++; }
        if((*f&32) && group>1){ m[0x3390]=0; *f|=0x41; }
        if((*f&8) && m[0x338a]==1) *f|=0x41;
    }
    switch_masks(m);
}
/* F5:9D17 -> F1:B82A. Selected fields only. SP+1 maps to 1088.
   rec begins at [11F6]+0234, e.g. [11F6]+045B is rec+0227. */
void space_calibration(u8 *m,const u8 rec[REC_BYTES]) {
    memcpy(m+0x10d6,rec+0x225,4);
    memcpy(m+0x10da,rec+0x229,9);
    put(m+0x10e3,(u16)(10*rec[0x232]));
    memcpy(m+0x10ef,rec+0x238,4);
    put(m+0x10f3,(u16)(10*rec[0x23c]));
}
/* F1:B492 branch classification only. first,second are BE structures.
   Return the code after the sticky override. Geometry helpers still run
   in the ROM even if the returned code is forced to 6. */
u8 space_region(u16 raw,const u8 *first,const u8 *second,u8 previous) {
    int x=signed16(raw);
    if(previous==6) return 6;
    if(x>signed16(word(first+8))) return 1;
    if(x>signed16(word(first+12))) return 2;
    if(x>signed16(word(second+12))) return 3;
    if(x>signed16(word(second+8))) return 4;
    return 5;
}
/* F1:B56E only up to B5BD or the branch to B650. */
bool space_latch(u8 *m,u8 arg) {
    if(signed16(word(m+0x243d))<signed16(word(m+0x10d8)) && m[0x242c]>=4)
        m[0x2430]=1;
    else m[0x2430]=(u8)(m[0x2430]==1);
    if((m[0x2430] && !arg) || m[0x242c]==6){
        m[0x242c]=6;
        return true;
    }
    return false;
}
u8 space_error(u16 raw,u8 threshold) {
    int v=signed16(raw);
    return (u8)((v<0?-v:v)>threshold);
}
/* F1:B673. -1 means control would reach the 00 A7 marker.
   Do not assume the continuation for this input. */
int space_window(const u8 *m) {
    u16 bound=word(m+0x23f0),lo=word(m+0x10d6);
    int sample=signed16(word(m+0x23fa));
    if(bound<=0x0e39 || bound>=0x1c72) return -1;
    if(lo<0xe38e) lo=0xe38e;
    if(bound>0x1555) bound=0x1555;
    return signed16(lo)<=sample && sample<=signed16(bound);
}
