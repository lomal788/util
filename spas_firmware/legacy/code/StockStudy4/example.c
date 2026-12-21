/* Offline demonstration only. Run with the verified P-Flash.bin as argv[1]. */
#include <stdio.h>
#include <string.h>
#include "odometry.h"

static uint8_t ram[65536], rom[393216], pose[15];
static unsigned be16(const uint8_t *p) { return 256u*p[0]+p[1]; }
static double coordinate(unsigned off) {
    return ((int)(be16(pose+off)^32768u)-32768) + be16(pose+off+8)/65536.0;
}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    FILE *fp=fopen(argv[1],"rb");
    if(!fp)return 2;
    size_t got=fread(rom,1,sizeof rom,fp);
    fclose(fp);
    if(got!=sizeof rom)return 2;
    memcpy(ram+0x4000,rom+0x54000,0x4000);
    if(!odo_init(ram,rom,0))return 2;
    /* Synthetic input. Zero steering history and forward direction.
       The first packet is baseline 0. Both rear wheels then advance by 1. */
    ram[0x130e]=8;
    ram[0x130f]=32;
    puts("step,x_mm,y_mm,path_mm,heading_deg");
    for(unsigned i=0;i<=94;i++){
        uint8_t *frame=ram+0x36b3;
        for(unsigned k=0;k<4;k++)frame[k]=(uint8_t)i;
        frame[7]=(uint8_t)(4*i);
        ram[0x44]=(uint8_t)i;
        odo_receive(ram);
        uint8_t slot=ram[0x26f9];
        odo_buffer(ram,1);
        if(!odo_motion(ram,slot,(uint16_t)i))return 3;
        odo_pose(ram,rom,pose,slot);
        double path=be16(pose+4)+be16(pose+12)/65536.0;
        double heading=(be16(pose+6)+pose[14]/256.0)*360.0/65536.0;
        printf("%u,%.8f,%.8f,%.8f,%.8f\n",i,coordinate(0),coordinate(2),path,heading);
    }
    return coordinate(0)==1950.5 && coordinate(2)==0 && be16(pose+4)==1956 ? 0:4;
}

