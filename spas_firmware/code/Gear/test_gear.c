/* Offline C11 regression tests. Compile with spas_gear.c, no device required. */
#include "spas_gear.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    GearRx s;
    gear_init(&s);
    uint8_t d[8] = {0,0xA7,0,0,0,0,0,0};
    assert(!gear_receive(&s,0x43F,d,1,1,1) && s.gear == 14);
    assert(gear_receive(&s,0x43F,d,2,1,1) && reverse_get(&s,0));
    assert(gear_get(&s,2)==15 && gear_get(&s,0)==7);
    d[1]=9;
    assert(gear_receive(&s,0x43F,d,2,1,1));
    assert(s.gear==7 && !reverse_get(&s,0));
    d[5]=8;
    assert(gear_receive(&s,0x690,d,6,1,0) && reverse_get(&s,0));
    d[5]=16;
    assert(gear_receive(&s,0x690,d,6,1,0) && !reverse_get(&s,0));
    assert(reverse_get(&s,1));
    GearTimers t = {0};
    gear_tick(&t,7,1,true,2,0);
    assert(!t.r_f5.value && t.r_f8.value);
    gear_tick(&t,7,1,true,2,0);
    assert(!t.r_f5.value);
    gear_tick(&t,7,1,true,2,0);
    assert(t.r_f5.value && !t.previous_r);
    gear_tick(&t,6,1,false,2,0);
    assert(!t.r_f5.value && t.previous_r && !t.n_f5.value);
    gear_tick(&t,6,1,false,2,0);
    gear_tick(&t,6,1,false,2,0);
    assert(t.n_f5.value);
    WheelRx w = {0};
    d[2]=252; d[3]=251; d[4]=0xA0;
    assert(!wheel_receive(&w,d,7,true));
    assert(!wheel_receive(&w,d,8,false));
    assert(wheel_receive(&w,d,8,true));
    assert(direction_mode2(w.left,w.right,false)==-1);
    assert(direction_mode2(1,1,true)==1);
    assert(direction_mode2(1,2,true)==-1);
    Motion m;
    motion_init(&m);
    assert(direction_mode3(&m,&w,false,false));
    assert(m.target_l==0 && m.target_r==254 && m.phase==1 && m.remembered==-1);
    assert(direction_mode3(&m,&w,false,false) && m.result==-1 && m.phase==2);
    d[2]=255;
    assert(!wheel_receive(&w,d,8,true) && w.pulses[2]==252 && w.updated==11);
    puts("PASS: gear memory, source selection, delays, wheel pulse retention, direction and wrap.");
    return 0;
}

