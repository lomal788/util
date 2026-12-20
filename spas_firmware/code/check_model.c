/* Integration test. The RAM fixture and test order belong to the host. */
#include <stdio.h>
#include <string.h>
#include "spas_model.h"
static uint8_t rom[SPAS_P_BYTES], data[SPAS_D_BYTES], m[SPAS_RAM_BYTES];
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"Failed line %d: %s\n",__LINE__,#expr); return 1; } } while(0)
static int read_image(const char *name,uint8_t *out,size_t length) {
    FILE *f=fopen(name,"rb");
    if (!f) return 0;
    int ok=fread(out,1,length,f)==length && fgetc(f)==EOF && !ferror(f);
    fclose(f);
    return ok;
}
int main(int argc,char **argv) {
    CHECK(argc==3);
    CHECK(read_image(argv[1],rom,sizeof rom));
    CHECK(read_image(argv[2],data,sizeof data));
    CHECK(memcmp(data,spas_dflash,sizeof data)==0);
    uint8_t a[REC_BYTES],b[REC_BYTES];
    CHECK(dcopy(data,0x364,a) && dcopy(data,0x7bc,b));
    CHECK(!memcmp(a,b,sizeof a) && !memcmp(a,rom+0xd24f,sizeof a));
    puts("PASS D-Flash 32768 bytes and two 1034-byte copies of calibration 0");
    memcpy(m+0x4000,rom+0x54000,0x4000);
    CHECK(load_record(m,rom,0) && odo_init(m,rom,0));
    CHECK(!load_record(m,rom,9) && !odo_init(m,rom,9));
    space_calibration(m,a);
    search_calibrate(m,a);
    GearRx gear;
    gear_init(&gear);
    CHECK(gear.gear==14);
    CHECK(odo_delta(0,254)==1);
    CHECK(wheel_filter(8,0)==100);
    CHECK(profile_report(m)==0);
    puts("PASS calibration load, odometry, gear, speed and diagnostic samples");
    /* Synthetic front inner-left observation, followed by a fault. */
    memset(m+0x269a,255,14);
    memset(m+0x26bf,255,14);
    m[0x1336]=120; m[0x1337]=60; m[0x1338]=30; m[0x1339]=0;
    m[0x269e]=0; m[0x269f]=20;
    CHECK(spas_display_step(m,sizeof m,0,0));
    CHECK(m[0x2a4c]==3 && m[0x2a50]==3);
    SpasSensorFault entry={0};
    for (unsigned i=0;i<10;i++) {
        CHECK(spas_sensor_fault(rom,sizeof rom,i,0,&entry));
        if(entry.channel==8) break;
    }
    CHECK(entry.channel==8 && entry.code==0x5374 && entry.mask==0x100);
    CHECK(spas_display_step(m,sizeof m,0,entry.mask));
    CHECK(m[0x2a4c]==7 && m[0x2a50]==7 && (m[0x368c]&28)==28);
    puts("PASS channel 8 C1374 and display level 3 -> 7");
    return 0;
}
