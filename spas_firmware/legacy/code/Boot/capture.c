#include "boot.h"
static uint16_t be(const uint8_t *q) {return (uint16_t)(256*q[0]+q[1]);}
static void wr(uint8_t *q,uint16_t v) {q[0]=(uint8_t)(v>>8);q[1]=(uint8_t)v;}
static uint8_t duration(uint8_t *m,uint16_t t,const uint8_t *from) {
    uint16_t v=(uint16_t)(t-be(from))>>3;
    wr(m+0x1032,v);
    return (uint8_t)(v>255?255:v);
}
/* ECT channel 0..7. Local memory only. m[4E] records the last bus write,
   not the live write-one-to-clear register. Direct page is 10h.
   Return -1 for a snapshot outside the model, 0 for ignored, 1 processed. */
int boot_capture(uint8_t *m,size_t size,unsigned ch) {
    if (!m || size!=BOOT_LOCAL || ch>=8) return -1;
    unsigned reg=ch<4?0x4b:0x4a;
    uint8_t bit=(uint8_t)(1u<<ch),edge=(uint8_t)(1u<<(2*(ch%4)));
    if (be(m+0x359a)) {
        m[reg]&=(uint8_t)~(3*edge);m[0x4e]=bit;return 0;
    }
    uint16_t delta=(uint16_t)(be(m+0x50+2*ch)-be(m+0x102e));
    if (delta>be(m+0x1022) || !m[0x102c]) {
        wr(m+0x1032,delta);m[0x4e]=bit;return 0;
    }
    unsigned start=be(m+0x3578)+8u*ch;
    if (start<0x1034 || start>0x3ff8 ||
        (start<=0x359b && start+7>=0x3578)) return -1;
    uint8_t *r=m+start;
    uint16_t t=(uint16_t)(delta-21);
    wr(m+0x1032,t);
    uint8_t code=(uint8_t)(t<=3200?t/32:(t<=13120?t/64+50:255));
    m[0x1031]=code;m[0x4e]=bit;
    switch (++r[7]) {
    case 1:
        wr(r+3,t);r[1]=code;m[reg]|=edge;
        if (!(m[0x240]&bit)) break;
        r[7]++;
        r[0]=duration(m,t,r+3);break;
    case 2:r[0]=duration(m,t,r+3);break;
    case 3:
        r[2]=code;wr(r+5,t);
        t=(uint16_t)(t-be(r+3));
        wr(m+0x1032,t);wr(r+3,t);break;
    case 4:r[6]=duration(m,t,r+5);break;
    case 5:r[3]=code;wr(r+4,t);break;
    case 6:m[reg]&=(uint8_t)~edge;r[5]=duration(m,t,r+4);break;
    case 7:r[4]=code;break;
    default:r[7]=code<8?8:code;m[reg]&=(uint8_t)~(3*edge);break;
    }
    return 1;
}
