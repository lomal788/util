#include "spas_more.h"

static int s(U16 v) { return v<32768?(int)v:(int)v-65536; }
static U16 be16(const U8 *p) { return (U16)(p[0]*256u+p[1]); }
static U16 isqrt_floor(U32 n) {
    U32 root=0;
    for(U32 mask=32768;mask;mask>>=1) {
        U32 trial=root|mask;
        if(trial*trial<=n) root=trial;
    }
    return (U16)root;
}

/* F0:809D,9392,97F4,93D6. Caller must supply the actual 2020 byte. */
U16 echo_expand(U8 code) { return code<=100?code:(U16)(2*code-100); }
U16 echo_compensate(U16 n,U8 temp) {
    unsigned d=n>4?n-4u:n;
    int t=(U8)(temp-100);
    if(t>=128) t-=256;
    if(t>80) t=80;
    unsigned k=temp==0?25u:(t<-30?0u:(unsigned)(t+30)/2u);
    return (U16)(d+(U8)((d*k)>>8));
}
U16 echo_index(U8 code,U8 temp) {
    return code?echo_compensate(echo_expand(code),temp):0xffff;
}
U16 echo_times10(U8 code,U8 temp) {
    return (U16)(10*echo_compensate(echo_expand(code),temp));
}
/* F0:93FF, E4:BF1C. Domain is the expanded and corrected byte sample. */
U16 echo_offset(U16 d,U8 spacing) {
    U32 h=spacing>>1;
    if(h>=d) return 1;
    unsigned shift=d>255;
    U32 a=(U32)d>>shift,b=h>>shift;
    return (U16)(isqrt_floor((U16)(a*a-b*b))<<shift);
}
U16 temp_encoded(U8 value) { /* E4:8283, input B from F4:9E29 */
    U8 t=(U8)(value+100);
    return t<60?60:t>185?185:t;
}

/* F1:89A0. High byte = AC4C, low byte = AC4B. */
U16 mode_recode(U8 index,U8 config1377,U8 config1370) {
    if(index==1 || index==2) index+=2;
    U8 picked=index;
    if(config1377==1 && config1370!=1 && (index==3 || index==4))
        picked=(U8)(7-index);
    return (U16)(index*256+picked);
}
U16 mode_group(U8 selected) {
    /* F1:8A1B and 8A99. 0xFFFF = marker path, outcome unknown. */
    if(selected==1 || selected==2) return 0xffff;
    return (selected==3 || selected==4)?2:0;
}

/* F4:ABEB..AC71; invalid sentinel leaves all three outputs untouched. */
U16 mdps_rx(U16 raw,U8 *sign,U16 *mag,U16 *tenth) {
    if(raw==0x7fff) return 0;
    int v=s(raw);
    *sign=(U8)(v<0);
    *mag=(U16)((U16)(2*(v<0?-v:v))/3);
    *tenth=(U16)(v/10);
    return 1;
}
/* F9:969A, argument 2 at F7:81D4. IDIVS consumes only low D. */
U16 feedback(U8 sign,U16 mag,U16 bias,U8 bypass,U8 arg) {
    U16 a=(U16)((sign?-mag:mag)-(bypass?0:bias));
    if(arg==0 || arg==2) return (U16)(s((U16)(3*a))/(arg==2?2:20));
    return a;
}
U16 wheel_mean(const U8 *data) { /* F4:A7A9. 0xFFFF denotes rejected sample. */
    unsigned a=data[5]+((data[6]&15u)<<8),b=(data[6]>>4)+16u*data[7];
    return a==4095 || b==4095 ? 0xffff : (U16)((a+b)>>1);
}
U16 angle_source(U8 flags,U16 normal,U16 alternate) {
    return (flags&4)?(U16)(alternate*10):normal;
}
/* F4:9E88. Local shadow of the eight bytes before and after one call.
   Bytes 3, 5 and 6 are prior state. Tick is FD:4514's return byte. */
void tx_fields(U8 *v,U8 *counter,U8 status,U8 mode,U16 sample,U8 tick) {
    v[4]=*counter;
    v[0]=(U8)((v[0]&0xc0)|(status&15)|((mode&3)<<4));
    v[1]=(U8)sample; v[2]=(U8)(sample>>8);
    unsigned sum=0;
    for(int i=0;i<7;i++) sum+=v[i];
    v[7]=(U8)sum;
    if(tick==1) *counter=(U8)(*counter+1);
}

/* F7:A357, A398, A3D1. Flash at FD:74F9 is used verbatim as data. */
static U16 quarter(const U8 *rom,unsigned a) {
    const U8 *at=rom+0x574f9+2*((a&16383)>>7);
    int y=be16(at);
    return (U16)(y+((int)(a&127)*(be16(at+2)-y))/128);
}
U16 qsin(const U8 *rom,U16 angle) {
    unsigned t=angle&32767;
    U16 v=t==16384?16384:quarter(rom,t>16384?32768-t:t);
    return (U16)(angle>=32768?-v:v);
}
U16 qcos(const U8 *rom,U16 a) {
    if(a==0) return 16384;
    if(a==32768) return 49152;
    if(a<16384) return quarter(rom,16384-a);
    if(a<32768) return (U16)-quarter(rom,a-16384);
    if(a<49152) return (U16)-quarter(rom,49152-a);
    return quarter(rom,a+16384);
}
/* F7:A61D, A1ED, A017, A0F1, 9C4F. Unsigned piecewise interpolation
   rounds half up. The input axis is 76B1, the output axis 75FB. */
U16 qasin(const U8 *rom,U16 q) {
    int v=s(q);
    int a=v==-32768?32767:v<0?-v:v;
    const U8 *xs=rom+0x576b1,*ys=rom+0x575fb;
    unsigned i=0;
    while(i<90 && a>=be16(xs+2*i+2)) i++;
    int r=be16(ys+2*i);
    if(i<90){
        int x=be16(xs+2*i),dx=be16(xs+2*i+2)-x;
        r+=((a-x)*(be16(ys+2*i+2)-r)+dx/2)/dx;
    }
    return (U16)(v<0?-r:r);
}
/* F8:868A and F8:90B3. Differences wrap before squaring. */
U16 distance16(U16 x,U16 y,U16 x0,U16 y0) {
    int dx=s((U16)(x-x0)),dy=s((U16)(y-y0));
    return isqrt_floor((U32)(dx*dx)+(U32)(dy*dy));
}
U16 signed_distance(const U8 *rom,U16 dx,U16 dy,U16 heading) {
    int p=s(dy)*s(qcos(rom,heading))-s(dx)*s(qsin(rom,heading));
    U16 d=distance16(dx,dy,0,0);
    return (U16)(p>0?d:-d);
}
/* F1:9DA1, 9DCD. XY and angle are words. Signed 32-bit math helpers
   are modeled, including multiplication modulo 2^32. No physical unit implied. */
static int64_t signed32(U32 n) { return n<0x80000000u?(int64_t)n:(int64_t)n-4294967296LL; }
static int64_t read32(const U8 *p) { return signed32(((U32)be16(p)<<16)|be16(p+2)); }
static int scale(U16 v,int64_t factor) {
    return (int)(signed32((U32)(s(v)*factor))/16384);
}
U16 line_xy(U16 x,const U8 *line,const U8 *anchor,U16 *out) {
    out[0]=x;
    out[1]=(U16)(be16(anchor+2)+scale((U16)(x-be16(anchor)),read32(line+6)));
    out[2]=be16(line);
    return 1;
}
U16 arc_xy(const U8 *rom,U16 x,const U8 *a,U8 first,U16 *out) {
    int64_t radius=read32(a);
    if(!radius) return 0;
    U16 cx=be16(a+4),cy=be16(a+6);
    int dx=s((U16)(first==1?cx-x:x-cx));
    U16 q=(U16)((dx*16384)/radius);
    U16 theta=qasin(rom,q);
    int delta=scale(qcos(rom,theta),radius);
    out[0]=x; out[1]=(U16)(first==1?cy+delta:cy-delta); out[2]=theta;
    return 1;
}
/* F1:B492. Argument pairs at B52E are 23E0,23D0 and 23FA,23F0.
   Return 0 on undefined division. 'previous' forces the code after geometry. */
U16 reference_point(const U8 *rom,U16 x,const U8 *first,const U8 *second,
                    const U8 *line1,const U8 *line2,U8 previous,U8 side,U16 *out) {
    int pos=s(x);
    U16 region;
    if(pos>s(be16(first+8))){ region=1; line_xy(x,line1,first+8,out); }
    else if(pos>s(be16(first+12))){ region=2; if(!arc_xy(rom,x,first,1,out)) return 0; }
    else if(pos>s(be16(second+12))){ region=3; line_xy(x,line2,second+12,out); }
    else if(pos>s(be16(second+8))){ region=4; if(!arc_xy(rom,x,second,0,out)) return 0; }
    else { region=5; out[0]=x; out[1]=be16(second+10); out[2]=0; }
    if(side==2){ out[1]=(U16)-out[1]; out[2]=(U16)-out[2]; }
    return previous==6?6:region;
}
static void put16(U8 *m,U16 v){m[0]=(U8)(v>>8);m[1]=(U8)v;}
/* Mutable state is an offline copy of 2A82..2A8C. Sticky 2A5E separate.
   Return the error indicator passed to BC28, not a bus response. */
U16 mdps_frame(const U8 *v,U8 *r,U8 *sticky,U8 timer) {
    unsigned sum=0;
    for(int i=0;i<7;i++) sum+=v[i];
    if((U8)sum!=v[7])return 1;
    U8 error=(U8)((U8)(r[0]+1)!=v[5]);
    r[0]=v[5];
    r[10]=v[0]&15;
    if(r[10]==6)error=1;
    int u=v[1]+256*(v[2]&15);
    if(u==4095) {error=1;*sticky=1;}
    else {
        r[4]=(U8)(u>2048);
        put16(r+2,(U16)((u>2048?u-2048:2048-u)*256/375));
    }
    U16 mag,tenth;
    if(!mdps_rx((U16)(v[3]+256*v[4]),r+5,&mag,&tenth)) {
        *sticky=1;
        return 1;
    }
    put16(r+6,mag);put16(r+8,tenth);r[1]=timer;
    return error;
}
/* F4:A760 and F4:9DF4. v is the private 8-byte buffer for 350.
   state is a copy of 2A94..95. diag codes are the two BD6A returns. */
U16 temp_frame(const U8 *v,U8 *state,U8 diag56,U8 diag57) {
    U8 sum=0;
    for(int i=0;i<7;i++)sum^=v[i];
    if(sum==v[7]){
        state[0]=v[3];
        if(v[3]<=200)state[1]=(U8)((v[3]>>1)-40);
    }
    return temp_encoded(state[0]>200 || diag56==2 || diag57==2 ? 0:state[1]);
}

/* F8:8517,859E,85CE,8640,8655. Only the observed 10-bit shift here.
   Arithmetic after the narrowing points is deliberately modular. */
static int bound(int v,int low,int high) {return v<low?low:v>high?high:v;}
static int sat(int v) {return bound(v,-32768,32767);}
static int qmul(int v,int k) {return sat((v*k)/1024);}
static int sym(int v,int k) {return bound(v,s((U16)-k),k);}
static int get(const U8 *m,int i) {return s(be16(m+i));}
static void set(U8 *m,int i,int v) {put16(m+i,(U16)v);}

/* m is a caller-owned 64 KiB simulation. kp, kd, ki and lim are
   F7:A1A9 return words, not assumptions about actual vehicle calibration. */
U16 error_terms(U8 *m,U8 heading,U16 error,U8 direction,U16 kp,U16 kd,U16 ki) {
    int e=s(error),dir=direction<128?direction:(int)direction-256;
    int prev=heading?0x33d5:0x33c9;
    int delta=m[0x33c8]==1?0:sat(e-get(m,prev));
    set(m,prev,e);
    int k=s((U16)(kd*50u)),a=qmul(e,s(kp)),b=qmul(delta,k);
    int ab=sat(a+b);
    if(!heading) {
        set(m,0x33d1,kp);set(m,0x33d3,k);
        set(m,0x33cd,a);set(m,0x33cf,b);
        return (U16)sym(s((U16)(-ab*dir)),get(m,0x1282));
    }
    set(m,0x33db,kp);set(m,0x33dd,a);set(m,0x33df,k);
    set(m,0x33e1,b);set(m,0x33e3,ki);
    int acc=sym(sat(get(m,0x33d7)+qmul(qmul(e,s(ki)),20)),get(m,0x12a2));
    set(m,0x33e5,acc);set(m,0x33d7,acc);
    return (U16)sym(s((U16)(sat(ab+acc)*dir)),get(m,0x12a4));
}
void limit_step(U8 *m,U16 target,U16 extra,U8 reset,U16 lim1,U16 lim2) {
    int old=get(m,0x3396),rate=get(m,0x3398),max=get(m,0x120c);
    int err=sat(sym(s(target),max)-old);
    set(m,0x339c,err);
    if(reset==1){
        set(m,0x3398,0);set(m,0x339e,0);set(m,0x339a,0);
        return;
    }
    int a=qmul(err,get(m,0x1206)),b=qmul(s(extra),get(m,0x120a));
    int v=sat(a+b),k=s(lim1);
    set(m,0x33a4,a);set(m,0x33a6,b);set(m,0x33a8,v);
    if(s((U16)(old<0?-old:old))>get(m,0x122e))k=qmul(k,get(m,0x122c));
    set(m,0x33a0,k);set(m,0x33a2,lim2);
    int delta=sat(sym(v,k)-rate);
    set(m,0x339e,delta);
    int acc=sym(delta*get(m,0x1208),s(lim2));
    set(m,0x339a,acc);
    rate=sym(sat(qmul(acc,20)+rate),k);
    set(m,0x3398,rate);
    set(m,0x3396,sym(sat(qmul(rate,20)+old),max));
}

/* F7:A1A9 on strictly increasing signed axes. 9849 and 97D2
   saturate, 9B3E rounds ties away from zero. */
static int table(const U8 *m,int x,int axis,int vals,int n){
    if(x<=get(m,axis))return get(m,vals);
    int i=1;
    while(i<n && x>=get(m,axis+2*i))i++;
    int j=(i-1)*2,v=get(m,vals+j);
    if(i==n)return v;
    int span=sat(get(m,axis+j+2)-get(m,axis+j));
    if(span<=0)return v; /* invalid table, outside modeled inputs */
    int num=sat(x-get(m,axis+j))*sat(get(m,vals+j+2)-v);
    return sat(v+sat((num+(num>=0?span/2:-span/2))/span));
}
int route_lookup(const U8 *m,int x){return table(m,x,0x2f12,0x2f5e,38);}
int flow_gain(const U8 *m,int speed){return table(m,speed,0x10c0,0x10ca,5);}
static int absword(int a){return s((U16)(a<0?-a:a));}
static int convert(const U8 *m,int a){
    int mag=table(m,absword(a),0x2f5e,0x2f12,38);
    return sat(s((U16)(a<0?-mag:mag))*0x479f/32768);
}
static void clear_terms(U8 *m){
    set(m,0x33c9,0);set(m,0x33d5,0);set(m,0x33d7,0);m[0x33c8]=1;
}
/* F8:935E. Synthetic RAM only. in = big-endian input struct (>=39 B).
   Return value is a model path tag, not an MCU register or a CAN frame.
   Input tables, history and prior output must be supplied by the caller. */
U16 shadow_step(U8 *m,const U8 *rom,const U8 *in) {
    int measured=get(in,0x25),speed=get(in,0x23),v=absword(speed);
    if(!m[0x33c6] && in[0]==1){
        clear_terms(m);set(m,0x3396,measured);set(m,0x3398,0);
    }
    m[0x33c6]=in[0];
    if(m[0x33c7] && !in[0x1f])clear_terms(m);
    m[0x33c7]=in[0x1f];
    if(in[0]!=1){set(m,0x33f4,measured);set(m,0x33f6,0);return 1;}
    int base=get(in,0x20),extra=0,reset=0;
    if(in[0x1f]){
        int diff=s((U16)(get(m,0x3396)-measured));
        reset=absword(diff)>=get(m,0x12c0);
    }else{
        if(in[0x22])return 2;
        set(m,0x33ec,v);
        if(speed)m[0x33eb]=speed<0?255:1;
        U8 dir=m[0x33eb];
        U16 dx=(U16)(get(in,1)-get(in,16)),dy=(U16)(get(in,3)-get(in,18));
        U16 angle=be16(in+22);
        U16 e=signed_distance(rom,dx,dy,angle);
        set(m,0x33e7,e);
        U16 lat=error_terms(m,0,e,dir,(U16)table(m,v,0x1264,0x126e,5),
                  (U16)table(m,v,0x1264,0x1278,5),0);
        set(m,0x33cb,lat);
        U16 ref=(U16)(angle+lat);
        set(m,0x33ee,ref);
        U16 diff=(U16)(ref-be16(in+7));
        set(m,0x33e9,diff);
        U16 hd=error_terms(m,1,diff,dir,(U16)table(m,v,0x1264,0x1284,5),
                  (U16)table(m,v,0x1264,0x1298,5),(U16)table(m,v,0x1264,0x128e,5));
        set(m,0x33d9,hd);
        if(m[0x33c8]!=1)extra=sat(50*sat(base-get(m,0x33f8)));
        set(m,0x33f8,base);set(m,0x33fa,extra);
        base=sat(base+s(hd));m[0x33c8]=0;
    }
    set(m,0x33f0,base);
    int t=convert(m,base);
    set(m,0x33f2,t);
    limit_step(m,(U16)t,(U16)extra,(U8)reset,(U16)table(m,v,0x1222,0x120e,5),
               (U16)table(m,v,0x1222,0x1218,5));
    set(m,0x33f4,get(m,0x3396));set(m,0x33f6,get(m,0x3398));
    return in[0x1f]?3:4;
}

/* F1:896E -> 8A1B. Call when the upstream event path has reached 896E.
   B7CD secondary flags and all other effects of service calls excluded.
   Return AC4B, leave BB58 to the separate mode_group step. */
U16 selection_event(U8 *m) {
    if(!(m[0xac5b]&128) && !(m[0xac55]&64))m[0xac4c]++;
    m[0xac5a]=(U8)((m[0xac5a]&127)|(m[0xac4c]==1?128:0));
    U16 v=mode_recode(m[0xac4c],m[0x1377],m[0x1370]);
    U8 pick=(U8)v;
    m[0xac4b]=pick;
    m[0xac4c]=pick>4?0:(U8)(v>>8);
    m[0xbb60]=(U8)((m[0xbb60]&254)|(pick==2 || pick==4));
    return pick;
}
/* F4:9EFA. 368B and 368C only. */
void display_fields(U8 *m,U8 code) {
    m[0x368b]=code;
    m[0x116c]=0;
    if(code)m[0x2a56]|=2;
    else m[0x2a56]&=1;
    m[0x368c]=(U8)((m[0x368c]&252)|(m[0x2a56]&3));
}

/* F7:809A, F8:9249. Load a specific P-Flash record into an offline
   address space. Do not infer that the installed variant selected this ID. */
static void block(U8 *dst,const U8 *src,int n){for(int i=0;i<n;i++)dst[i]=src[i];}
static void control_tables(U8 *m,const U8 *r) {
    block(m+0x1264,r+0x243,30);
    block(m+0x1284,r+0x261,30);
    block(m+0x12ac,r+0x27f,20);
    block(m+0x1282,r+0x293,2);
    block(m+0x12a2,r+0x295,2);
    block(m+0x12a4,r+0x12c,2);
    block(m+0x12a6,r+0x297,6);
    set(m,0x12c0,r[0x29d]*10);
    block(m+0x12c2,r+0x29e,4);
    block(m+0x2f5e,r+0x2a2,76);
    block(m+0x2f12,r+0x2ee,76);
    block(m+0x1206,m+0x12a6,4);
    int gain=(convert(m,1820)-convert(m,-1820))*1024/3640;
    set(m,0x120a,qmul(gain,get(m,0x12aa)));
    set(m,0x120c,convert(m,get(m,0x12a4)));
    block(m+0x120e,m+0x12ac,20);
    block(m+0x1222,m+0x1264,10);
    block(m+0x122c,m+0x12c2,4);
}
U16 load_record(U8 *m,const U8 *rom,U8 id) {
    if(id>=9)return 0;
    control_tables(m,rom+0xd24f+id*0x40a);
    return 1;
}

/* One isolated F7:81B6 update for BB47==1. External getter results:
   enabled (F9:B38F), direction (F6:A8E0), alt and alt_flag
   (F4:998C and F4:9A7E). Invalid/marker paths are not modeled. */
U16 control_cycle(U8 *m,const U8 *rom,U8 enabled,U8 direction,U16 alt,U8 alt_flag) {
    U8 in[39]={0};
    U8 group=m[0xbb58],side=m[0xbb60]&1;
    if(m[0xbb47]!=1)return 0;
    in[0]=enabled;in[34]=m[0x2a61];
    set(in,35,get(m,0xbb59)*(direction<128?direction:(int)direction-256));
    set(in,37,feedback(m[0x2a87],be16(m+0x2a88),be16(m+0x359d),m[0xbb72],2));
    if(group==0 || group==2 || group==4){
        block(in+1,m+(side?0x330d:0x3294),8);
        block(in+16,m+0x2ca8,4);block(in+22,m+0x2cae,2);
        in[31]=m[0xaec7];block(in+32,m+0xaec4,2);
        set(m,0xbb4a,get(in,18)-get(in,3));
    }else if(group==3 || group==5){
        U8 idx=m[side?0xbb4f:0xbb50];
        if(idx>1)return 0;
        block(in+1,m+(side?0x31a2:0x30b0)+121*idx,8);
        block(in+16,m+0x2a35,4);block(in+22,m+0x2a3b,2);
        in[31]=alt_flag;set(in,32,alt);set(m,0xbb4a,0);
    }else return 0;
    U16 tag=shadow_step(m,rom,in);
    set(m,0xbb48,get(m,0x33f4));
    return tag;
}


/* F6:A8E0, A3CD with B=2, A646. The two wheel-source cases in
   A3CD cannot be entered through this caller (A8E0 reads BB38 first). */
static U8 control_direction(const U8 *m){
    U8 mode=m[0xbb43],group=m[0xbb58];
    if(mode==2 || mode==3)return m[0xbb38];
    if(mode==1)return (m[0x2a7f]==1 || m[0x1364])?255:1;
    U8 pending=0;
    if(group==2 || group==4)pending=m[0x242e];
    if(group==3 || group==5)pending=m[m[0x3404]?0x18ca:0xae8e];
    return pending && !m[0x3400]?1:m[0x33bb];
}

/* F7:81B6 to 82F3. Read the RAM selected by the stock getters.
   The first call only initializes. 11F6 points 234h before record data.
   Guard malformed fixture pointers and stop before ambiguous marker paths. */
U16 control_from_ram(U8 *m,const U8 *rom){
    if(!m || !rom)return 0;
    if(!m[0xbb47]){
        unsigned r=be16(m+0x11f6)+0x234u;
        if(m[0x136a] && (r<0x12c6 || r+0x33a>0x2f12))return 0;
        set(m,0xbb4a,0);set(m,0xbb48,0);
        if(!m[0x136a])return 6;
        control_tables(m,m+r);
        set(m,0x33c6,0);m[0x33eb]=1;clear_terms(m);
        set(m,0x3396,0);set(m,0x3398,0);m[0xbb47]=1;
        return 5;
    }
    U8 sel=m[0x3404];
    return control_cycle(m,rom,m[0x3400],control_direction(m),
                         be16(m+(sel?0x2c0c:0x1be0)),m[sel?0x2c14:0x1bdc]);
}
