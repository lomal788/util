#include "search.h"
#include <string.h>
typedef uint8_t B;
typedef uint16_t W;
static W read16(const B *q) {return (W)((q[0]<<8)|q[1]);}
static void write16(B *q,int v) {q[0]=(B)((W)v>>8);q[1]=(B)v;}
static int signed16(int x) {return ((W)x ^ 0x8000)-32768;}
#define R(a) read16(m+(a))
#define S(a,v) write16(m+(a),(v))

/* F4:A822. Positive finite domain, mean <= 4094. FD:70D1..70E0.
   Both integer conversions discard fractions. */
uint16_t wheel_filter(W mean,W previous) {
    float scaled=(float)mean * 100.0f / 8.0f;
    float current=(float)(uint32_t)scaled;
    float history=(float)previous*0.0f;
    return (W)(uint32_t)(current*1.0f + history);
}
int search_wheel_receive(B *m) {
    W l=(W)(m[0x3680]|((m[0x3681]&15)<<8));
    W r=(W)((m[0x3681]>>4)|(m[0x3682]<<4));
    if(l==4095 || r==4095) {m[0x2a5f]=1;return 0;}
    S(0x2a7d,wheel_filter((W)((l+r)/2),R(0x2a7d)));
    return 1; /* diagnostic call excluded, no write to 2A5F on valid input */
}

/* F1:896E through 8A1A. Outside services have no simulated side effects. */
void selection_step(B *m) {
    B i=m[0xac4c],sel;
    if(!(m[0xac5b]&128) && !(m[0xac55]&64)) ++i;
    if(i==1) m[0xac5a]|=128; else m[0xac5a]&=127;
    if(i==1 || i==2) i=(B)(i+2);
    sel=i;
    if(m[0x1377]==1 && m[0x1370]!=1 && (i==3||i==4)) sel=(B)(7-i);
    m[0xac4b]=sel;
    m[0xac4c]=i>4 ? 0 : i;
    if(sel==4) m[0xbb60]|=1; else m[0xbb60]&=254;
}
/* F1:8A1B, stop after first BB58 write, or at BGND. No forced continuation. */
int mode_dispatch(B *m) {
    B sel=m[0xac4b];
    if(sel==1 || sel==2) return -1;
    if(sel==3 || sel==4) {
        m[0xac5b]=(B)((m[0xac5b]|32)&191);
        m[0xbb58]=2;
    } else m[0xbb58]=0;
    return m[0xbb58];
}

/* F7:AA5A. Offsets relative to the calibration record, not [11F6]. */
void search_calibrate(B *m,const B *r) {
    S(0x113c,10*r[0x33a]); S(0x113e,read16(r+0x33b));
    for(int i=0;i<10;i++) S(0x1140+2*i,10*r[0x33d+i]);
    S(0x1154,read16(r+0x347)); S(0x1156,10*r[0x349]); S(0x1158,10*r[0x34a]);
    S(0x115a,read16(r+0x128)+read16(r+0x11c));
    S(0x115c,read16(r+0x12a)+read16(r+0x124));
    S(0x115e,read16(r+0x122));
    S(0x1160,read16(r+0x11c)-read16(r+0x120)-read16(r+0x122));
    S(0x1162,read16(r+0x120));
    S(0xbb56,read16(r+0x115)+read16(r+0x11c)); m[0xbb4c]=1;
    memset(m+0x1164,0,8);memset(m+0x293c,0,240);
}
typedef struct {W mask,action;} Rule;
#include "rules.h"
/* F4:822D searches the masks backwards, returning a one-based row. */
static B find_rule(const Rule *rules,int n,W flags) {
    while(n>0) {
        W mask=rules[n-1].mask;
        if((mask&flags)==flags) return (B)n;
        --n;
    }
    return 0;
}
static int valid(const B *q) {return q[0] && read16(q+1) && q[7]==1;}
static W features(const B *q,W threshold) {
    W f=0;
    for(int i=0;i<3;i++) {
        const B *part=q+0x19+18*i;
        int code=!valid(part) ? 1 : (i==2 ? part[0]==2 : read16(part+1)>threshold) ? 4 : 2;
        f|=(W)(code<<(3*i));
    }
    return f;
}
#define Q(a) read16(q+(a))
#define T(a,v) write16(q+(a),(v))
static void normalize(B *m,B *q,W *flags) {
    W f=*flags;
    int b=signed16(Q(0x54)), a=signed16(Q(0x27));
    if(Q(0x13)>=R(0x113e) && (f&6) && (f&48) && ((f&32)||(f&384))) {
        q[0x11]=2;T(0x15,0);f=(W)((f&~6)|1);
    }
    if(q[0x4f]==2 && ((f&64)||signed16(-R(0x1146))>signed16(R(0x116a)))) {
        f=(W)((f&~192)|256);m[0x1167]=1;
        T(0x15,0);T(0x17,0);
        if(q[0]==1 && b<0) T(0x17,-b);
        else if(q[0]==2 && b>0) T(0x17,b);
        else S(0x1168,b);
        if(f&6) {
            if(q[0]==1 && a>b) T(0x15,a-b);
            if(q[0]==2 && a<b) T(0x15,b-a);
        }
        if(!(f&36)) m[0x1166]=1;
    }
    *flags=f;
}
static W compare_edge(const B *m,W x,W ref) {
    if(x>ref && x-ref>R(0x1142)) return 4;
    if(x<=ref && ref-x>R(0x1144)) return 8;
    return 2;
}
static W refine(B *m,const B *q,W f,W extra) {
    W ref=(W)(R(0x115c)+extra);
    if(f&384) {
        if(f&6) f|=(W)(compare_edge(m,Q(0x15),ref)<<8);
        if(f&48) f|=(W)(compare_edge(m,Q(0x17),ref)<<11);
    } else f|=0x1200;
    if(m[0x1167]==1 && (((f&4)&&(f&16)&&(f&0x800)) ||
       (!(f&4)&&(f&32)&&(f&2)&&(f&0x4000)))) m[0x1166]=1;
    return f;
}
/* F4:843D */
static W adjust(const B *m,const B *q,W x) {
    W lim=R(0x116a),base=R(0x115c),delta=R(0x1158),gap=R(0x1146);
    if(!q[0x4f]||gap>=lim) lim=65535;
    if(x>R(0x1150)) return base;
    if(x>R(0x114e)||(W)(base+delta)>lim) return (W)(base+x-R(0x114c));
    if((W)(delta+gap+base)>lim) return (W)(x+lim-delta);
    return (W)(base+x+gap);
}
static void point(B *q,W dx,W dy) {T(0,Q(0)-dx);T(2,Q(2)-dy);}
static void line(B *q,W dx,W dy) {
    int offset=signed16(Q(0))*signed16(dx)/1024;
    T(2,Q(2)+offset-dy);
}
static void translate(B *q,W dx,W dy) {
    point(q+1,dx,dy);
    for(int i=0x19;i<=0x61;i+=18) if(valid(q+i)) {
        line(q+i+3,dx,dy);point(q+i+8,dx,dy);point(q+i+12,dx,dy);
    }
    if(q[0x77]) line(q+0x73,dx,dy);
}

/* F4:8548. Output +13/+15/+17 are 16-bit fields, all offsets hex. */
static void first(B *m,B *q,W f) {
    W base=R(0x115c),gap=R(0x1146),minimum=(W)(R(0x115a)+R(0x1140));
    W extra=0,x=0,y=0,dx=0,dy=0;
    if(Q(0x13)<minimum) return;
    if(f&256) extra=R(m[0x1167]==1 ? 0x1158 : 0x1148);
    else if(f&128) extra=gap;
    W full=refine(m,q,f,extra);
    B id=find_rule(rules_a,63,full);
    m[0x1164]=id;
    if(!id || m[0x1166]) return;
    W a=rules_a[id-1].action;
    if(a&1) return;
    B *out=m+0x29b4;
    memcpy(out,q,120);out[0x12]=1;
    W trim=Q(0x13)<(W)(minimum+R(0x114a)) ? (W)(Q(0x13)-minimum) : R(0x114a);
    if(!(f&256)) {
        if(id==13 && Q(0x17)<gap) a=0x1400;
        if(id==43 && Q(0x15)<gap) a=0x0110;
        if(id==48 && Q(0x15)<gap && Q(0x17)<gap) a=0x1408;
    }
    W end=(f&1) ? 0 : Q(0x27);
    if(a&32) x=(W)(base+end);
    if(a&4) x=base;
    if(a&2) x=(W)(Q(0x15)-extra);
    if(a&0x800) y=(W)(base-end);
    if(a&0x200) y=(W)(Q(0x15)-extra);
    if(a&128) y=base;
    if(a&64) y=(W)(Q(0x17)-extra);
    if(a&16) x=adjust(m,q,Q(0x15));
    if(a&0x400) y=adjust(m,q,Q(0x17));
    if(a&0x1000) {write16(out+0x13,Q(0x13)-trim); dx=(W)-trim;}
    if(a&0x2000) dy=end;
    if(a&0x100) y=(W)(x-Q(0x15)+Q(0x17));
    if(a&8) x=(W)(y-Q(0x17)+Q(0x15));
    dy=(W)(dy+R(0x1168));
    if(signed16(y)<0) {dy=(W)(dy+(out[0]==1 ? -y : y));y=0;}
    write16(out+0x17,y);write16(out+0x15,signed16(x)<0 ? 0 : x);
    translate(out,dx,dy);
    if(m[0x2a03]==2 && !m[0x1167]) {
        int t=signed16(R(0x116a)),v=signed16(R(0x2a08));
        if((t<0?-t:t)>gap && (W)(y+R(0x1158))>(v<0?-v:v)) memset(out,0,120);
    }
}
/* F4:87A4. Preserve the numerical family tag without assigning a UI name. */
static void second(B *m,B *q,W f) {
    W base=R(0x115c),dst=(W)(base+2*R(0x1156)),dx=0,dy=0;
    if(Q(0x13)<(W)(base+R(0x1152))) return;
    B id=find_rule(rules_b,3,f);
    m[0x1165]=id;
    if(!id || (f&256) || q[0x4f]==2) return;
    W a=rules_b[id-1].action;
    if(a&1) return;
    B *out=m+0x293c;
    memcpy(out,q,120);out[0x12]=2;
    if(a&2) write16(out+0x13,dst);
    if((a&4) && Q(0x13)>=R(0x1154)) {
        write16(out+0x13,dst);out[0x11]=2;write16(out+0x15,Q(0x17));
    }
    if(a&8) dx=(W)(dst-Q(0x13));
    if(a&16) {dy=(f&1)?0:Q(0x27);write16(out+0x17,read16(out+0x15));}
    translate(out,dx,dy);
}
void search_candidates(B *m,const B *record120) {
    B q[120];
    memset(m+0x1164,0,8);memset(m+0x293c,0,240);
    if(signed16(R(0x115a))<=0 || !R(0x1140)) return;
    memcpy(q,record120,120);
    if(q[0x44] && q[0x56]) {
        int delta=Q(0x42)-Q(0x54);
        if(q[0]==1) S(0x116a,delta);
        if(q[0]==2) S(0x116a,-delta);
    }
    W f=features(q,R(0x113c));
    normalize(m,q,&f);
    first(m,q,f);second(m,q,f);
}

/* F3:A447, B602, B6A0. Ring header byte then three 35-byte records.
   State codes in [0,3], count 0..3, index relative to oldest element. */
void edge_event(B *m,W ring,W sample,B index) {
    static const B table[4][4]={{0,0,2,2},{0,0,2,0},{0,0,1,3},{0,0,0,0}};
    if(ring>0xff71 || sample>0xffe4) return;
    B *buf=m+ring+1;
    if(m[ring+0x8e] || R(sample+0x1a)<R(0x3658)) return;
    int start=buf[0x69],count=buf[0x6a];
    if(count>3 || start>2 || index>=count) return;
    B *cur=buf+35*((start+index)%3);
    if(cur[0x18]!=1) return;
    B *prev=index ? buf+35*((start+index+2)%3) : NULL;
    B *next=index+1<count ? buf+35*((start+index+1)%3) : NULL;
    B x=prev?prev[0x18]:0, y=next?next[0x18]:0;
    if(x>3 || y>3 || !table[x][y]) return;
    m[0x270b]=table[x][y];
    B event=0;
    if(cur[0x1e]!=m[ring+0x77]) {
        event=1;
        m[ring+0x77]=cur[0x1e];
    } else if(next && (cur[0x1f] || next[0x1f])) event=3;
    cur[0x1f]=0;
    if(next) next[0x1f]=0;
    if(event) {
        m[0x270a]=event;m[ring+0x8e]=1;m[0x2772]=m[ring];
    }
}
/* F3:A5C2, A62A. Unsigned magnitude of a wrapped signed difference. */
static W mag(W a,W b) {int v=signed16(a-b);return (W)(v<0?-v:v);}
void edge_spans(B *q) {
    if(!q[0x44]) return;
    for(int i=0;i<2;i++) {
        W a=Q(0x47+4*i),b=Q(0x27+14*i);
        int accept=q[0]==1 ? signed16(a)<signed16(b) : signed16(a)>signed16(b);
        T(0x15+2*i, q[0x20+18*i] && accept ? mag(a,b) : 0);
    }
}
/* F3:B719 runs later, after additional record updates. */
void gap_width(B *q) {
    if(q[0x4f]!=2) T(0x50,0);
    if(!q[0x3d] && q[0x11]==1) T(0x13,mag(Q(0x33),Q(0x25)));
}

