#include "sensor_display.h"
#include "../StockStudy/stock_model.h"

static uint16_t read16(const uint8_t *p) {
    return (uint16_t)(256u*p[0]+p[1]);
}
static uint8_t max8(uint8_t a, uint8_t b) { return a>b?a:b; }

/* E4:9219..922F selects the event. The rest is a host-side view of
   descriptors, not a reconstruction of the whole DTC state machine. */
int spas_sensor_fault(const uint8_t *p, size_t length, unsigned row,
                      unsigned group, SpasSensorFault *out) {
    if (!p || !out || length!=393216 || row>=10 || group>=4) return 0;
    const uint8_t *map=p+0x567a2+2*row;
    if (map[1]>=12 || map[0]>=12) return 0;
    uint8_t index=p[0x567b7+13*group+map[1]];
    if (index>=48 || p[0x21d3c+index]!=index) return 0;
    const uint8_t *rec=p+0x21e81+12*index;
    out->code=read16(rec+8);
    out->mask=read16(rec+2)&0x0ffc;
    out->channel=map[0];
    out->index=index;
    out->kind=rec[10];
    return 1;
}

/* F9:A9A3, AA32, AB15, ABBC, AC27, F4:B553, B1FE.
   Only the first display pass (selector zero) uses this path.
   The working levels are retained after gating for hysteresis. */
static void group_levels(uint8_t *m, unsigned front, unsigned mode, uint16_t faults) {
    static const uint16_t flags[2][4]={{8,4,16,32},{0x100,0xc0,0x200,0xc00}};
    static const unsigned column[6]={8,4,0,0,4,8};
    uint8_t *history=m+(front?0x35fd:0x35f7);
    const uint8_t *src=m+(front?0x2aa8:0x2a9c);
    const uint8_t *gate=m+(front?0x7cf3:0x7cab)+12*mode;
    for (unsigned i=0;i<6;i++) {
        uint8_t level=bucket(read16(src+2*i),history[i],m+0x1336);
        history[i]=gate[column[i]+level]?level:0;
    }
    uint8_t *out=m+(front?0x2a4c:0x2a51);
    out[0]=history[2];
    out[1]=max8(history[0],history[1]);
    out[2]=history[3];
    out[3]=max8(history[4],history[5]);
    for (unsigned i=0;i<4;i++) if (faults&flags[front][i]) out[i]=7;
    out[4]=max8(out[0],out[2]);
}

/* F4:A4FD..A5B4. Update only the observed local display fields.
   The two high bits of bytes 2..5 and the remaining bytes are preserved. */
static void merge_fields(uint8_t *m) {
    const uint8_t *v=m+0x2a4c;
    uint8_t *q=m+0x368b;
    q[1]=(uint8_t)((m[0x2a56]&3)|((v[0]&7)<<2)|((v[2]&7)<<5));
    static const unsigned order[8]={1,3,5,7,6,8,4,9};
    for (unsigned i=0;i<4;i++)
        q[2+i]=(uint8_t)((q[2+i]&192)|(v[order[2*i]]&7)|((v[order[2*i+1]]&7)<<3));
}

int spas_display_step(uint8_t *m, size_t length, unsigned mode, uint16_t faults) {
    if (!m || length!=65536 || mode>2 || m[0x1339]!=0) return 0;
    display_distances(m);
    group_levels(m,1,mode,faults);
    group_levels(m,0,mode,faults);
    merge_fields(m);
    return 1;
}
