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
    memset(m,0,sizeof m);
    uint8_t extra[58];
    CHECK(boot_fixture(m,sizeof m,rom,sizeof rom));
    CHECK(boot_reset(m)==0xe83b);
    CHECK(boot_route(m,0,1)==0xcdd1);
    CHECK(boot_application(m,extra,0)==48);
    CHECK(boot_vector(m,0xb2)==0x4207);
    CHECK(boot_capture(m,sizeof m,8)==-1);
    uint32_t jobs[32];
    CHECK(boot_init_calls(m,0,jobs)>0);
    boot_timer_start(m,0xffff);
    CHECK(boot_poll(m,0)<4);
    int result=0;
    for (unsigned i=0;!result && i<400;i++) result=boot_scan(m,rom,sizeof rom);
    CHECK(result==1);
    puts("PASS reset, application RAM, CAN vector, dispatch and ROM scan");
    uint16_t trace[8];
    CHECK(spas_core(m,sizeof m,0x4445,0,0,trace)==0);
    /* 914 RX -> state update -> control result handoff -> 912 TX snapshot. */
    m[0x160]=0x72;m[0x161]=0x40;m[0x16c]=8;
    memset(m+0x164,0,8);m[0x164]=4;m[0x166]=8;m[0x16b]=12;m[0x2a82]=255;
    CHECK(spas_rx_914(m,sizeof m,trace)==10 && trace[3]==0x5500);
    CHECK(m[0x2a8c]==4 && m[0x2a82]==0);
    m[0x1332]=0;m[0x1333]=4;
    CHECK(spas_core(m,sizeof m,0xa99a,0,0,trace)==0 && m[0x1333]==5);
    CHECK(m[0x1332]&4);
    m[0x1332]=0x24;m[0x1333]=10;m[0x2a8c]=0;
    CHECK(spas_core(m,sizeof m,0xa99a,0,0,trace)==0 && m[0x1332]==0);
    /* Derive a known feedback value from the RAM fixture, with no supplied target. */
    memcpy(m+0x1800,a,REC_BYTES);
    m[0x11f6]=0x15;m[0x11f7]=0xcc;m[0x136a]=1;m[0xbb47]=0;
    CHECK(control_from_ram(m,rom)==5);
    m[0xbb58]=0;m[0x3400]=0;m[0xbb72]=1;m[0x2a87]=0;
    m[0x2a88]=0x0c;m[0x2a89]=0x23;
    CHECK(control_from_ram(m,rom)==1 && m[0x33f4]==0x12 && m[0x33f5]==0x34);
    m[0x146]=6;
    CHECK(spas_tx_912(m,sizeof m)==1);
    CHECK(m[0x170]==0x72 && m[0x171]==0 && m[0x17c]==8);
    CHECK(memcmp(m+0x174,m+0x36d4,8)==0 && m[0x175]==0x34 && m[0x176]==0x12);
    puts("PASS RX 914 (392), state, control word handoff, TX 912 (390)");
    m[0x1333]=5;m[0x2a8c]=5;m[0x1332]=0;
    memset(m+0x35c6,0,14);m[0x35cb]=2;m[0x35d1]=40;m[0x35d3]=3;
    CHECK(spas_core(m,sizeof m,0xa99a,0,0,trace)==0 && trace[0]==0xa610);
    CHECK(m[0x1335]==0 && m[0x35c7]==20);
    evaluate_cycle_from_ram(m);CHECK(m[0x1335]==2 && m[0x35c7]==40);
    evaluate_cycle_from_ram(m);CHECK(m[0x1335]==3 && (m[0x1332]&64));
    evaluate_cycle_from_ram(m);CHECK(m[0x1333]==7 && m[0x35c7]==60);
    puts("PASS 33F4 from RAM and A610 interpolation, final point and exit");
    m[0x160]=0x96;m[0x161]=0x20;m[0x16c]=8;
    memset(m+0x164,0,8);m[0x164]=m[0x16b]=42;
    CHECK(spas_core(m,sizeof m,0x4207,0,0,trace)==6);
    CHECK(m[0x36b3]==42 && m[0x2a6f]==42);
    m[0x359a]=m[0x359b]=0;m[0x357e]=0x17;m[0x357f]=0x61;
    m[0x1762]=4;m[0x1030]=6;m[0x102b]=32;m[8]|=1;
    m[0x44]=m[0x45]=0;
    CHECK(spas_core(m,sizeof m,0xc000,0,0,trace)==0);
    memset(m+0x1768,0,64);m[0x50]=0;m[0x51]=85;m[0x240]=0;
    CHECK(boot_capture(m,sizeof m,0)==1 && m[0x1769]==2);
    uint8_t echo[6][11];
    m[0x1761]=0;
    CHECK(spas_echo_route(m,sizeof m,0,0,echo)==2);
    CHECK(echo[0][0]==0x83 && echo[0][1]==0xb6 && echo[1][4]==1);
    CHECK(echo[0][9]==0x17 && echo[0][10]==0x68);
    puts("PASS CAN init, TX 390, RX 4B1 and XIRQ -> ECT -> echo router");
    memset(m,0,sizeof m);
    memcpy(m+0x4000,rom+0x54000,0x4000);
    m[0x3394]=1;m[0x3392]=32;m[0x250]=128;m[0x2aba]=1;
    button_events(m);
    CHECK((m[0x3388]&10)==10 && flow_switch(m)==2);
    CHECK(m[0xac4b]==3 && mode_group(m[0xac4b])==2);
    button_events(m);CHECK(flow_switch(m)==0);
    m[0xbb74]=m[0xbb78]=m[0xbb5f]=m[0x2a61]=m[0x2a7f]=1;
    m[0xbb58]=2;m[0x242e]=m[0xaec6]=1;m[0x35a9]=255;
    m[0x3411]=m[0x3417]=1;
    CHECK(flow_slot5(m,0,0)==1);
    CHECK(m[0x342c]==1 && m[0x35ab]==1 && m[0x35ad]==2);
    puts("PASS switch event, selection and parking/MDPS entry");
    const uint8_t points[7]={0,0,0,0,3,1,0};
    CHECK(flow_profile(m,points,sizeof points)==0 && m[0x35cb]==2);
    CHECK(profile_step(m)==0 && m[0x35c7]==20);
    for(int i=1;i<50;i++)(void)profile_step(m);
    CHECK(profile_step(m)==3 && (m[0x1332]&64));
    puts("PASS local profile producer through A610 endpoint");
    return 0;
}
