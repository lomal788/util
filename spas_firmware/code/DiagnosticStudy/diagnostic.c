#include "diagnostic.h"
/* One byte-backed snapshot per experiment. No I/O registers are touched.
 * Addresses in the original image refer to bank:local PC. */
enum { FLAGS=0x1332, STATE=0x1333, SAMPLE=0x1334, PWM=0x11aa,
       ERROR=0x2cf2, LENGTH=0x2cf9, REPORT_BYTE=0x3102 };
enum { FAULT=1, PRESENT=2, ALT=4, WHEEL_STABLE=8, REVERSE_OR_CONFIG=16, PENDING=32, END=64 };
static void put(U8 *m,unsigned a,U16 value) {
    m[a]=(U8)(value>>8); m[a+1]=(U8)value;
}

/* F9:A6FC. Internal state and diagnostic reporting use distinct numbers. */
U8 profile_report(const U8 *m) {
    switch(m[STATE]) {
    case 1: case 8:return 3;
    case 3:return (m[FLAGS] & (WHEEL_STABLE|REVERSE_OR_CONFIG)) == REVERSE_OR_CONFIG ? 1 : 4;
    case 4: case 5: case 6:return 1;
    case 7:return 2;
    case 9:return 5;
    default:return 0;
    }
}
/* F9:A69F and A68F. Reporting only. No message packing. */
U8 profile_status_nibble(const U8 *m,U8 normal) {
    if(!(m[FLAGS]&ALT))return normal;
    switch(m[STATE]) {
    case 4:return 4;
    case 5: case 6:return 5;
    case 8:return 6;
    case 9:return 7;
    default:return 3;
    }
}
U8 test_flag(const U8 *m) {return (m[FLAGS]&ALT)!=0;}
/* F9:A859. Does not clear the previous sample immediately. */
void profile_reset(U8 *m) {
    m[FLAGS]&=(U8)~(PRESENT|ALT|PENDING|END);
    m[STATE]=0;
}
/* F9:A861. health_bits and interlock represent externally computed inputs.
 * The last input is read via F8:83B7 -> F7:BCC4 -> F4:9E81. */
void refresh_inputs(U8 *m,U16 health_bits,U8 interlock){
    U8 f=(U8)(m[FLAGS]&~(FAULT|WHEEL_STABLE|REVERSE_OR_CONFIG));
    if(health_bits&0x1000)f|=FAULT;
    if(interlock==1)f|=REVERSE_OR_CONFIG;
    if(m[0x2a61]==1)f|=WHEEL_STABLE;
    m[FLAGS]=f;
}
/* F9:A8A4 and A948. 2A8C is a stable sample for one iteration.
 * The separate F9:A610 profile generator is replaced with a captured result.
 * No profile points, angle commands or output packets are generated here. */
void evaluate_cycle(U8 *m,U16 sampled_value) {
    U8 f=m[FLAGS],s=m[STATE],feedback=m[0x2a8c];
    if(f&FAULT)s=1;
    else if(feedback==6)s=8;
    else if(feedback==7)s=9;
    else switch(s) {
        case 0: if(f&PRESENT)s=2;break;
        case 1: case 8: case 9:s=0;break;
        case 2: if(f&PENDING)s=3;break;
        case 3: if((f&(WHEEL_STABLE|REVERSE_OR_CONFIG))==WHEEL_STABLE)s=4;break;
        case 4: if(feedback==4)s=5;break;
        case 5: if(feedback==5)s=6;break;
        case 6: if(f&END){s=7;f&=(U8)~PENDING;}break;
        default: break;
    }
    m[STATE]=s;
    switch(s) {
        case 0: case 1: case 8: case 9:
            f&=(U8)~(END|PENDING|ALT);put(m,SAMPLE,0);break;
        case 2: f&=(U8)~ALT;break;
        case 6: f|=ALT;put(m,SAMPLE,sampled_value);break;
        case 3: case 4: case 5: case 7:f|=ALT;break;
        default:break;
    }
    m[FLAGS]=f;
}
static void first_error(U8 *m,U8 code) {
    if(!m[ERROR])m[ERROR]=code;
}
/* F6:A1B8 after local dispatch. Uses abstract event categories, not a
 * diagnostic transport. count is the internal handler length.
 * allowed_value classifies the observed option. seen_pwm_state is an
 * observed 11AA state (1 or 2), not a peripheral output. Report buffer
 * is placed at a synthetic address, 3100, by the comparison harness. */
void inspect_event(U8 *m,enum path path,enum trace_event event,unsigned count,
                   int allowed_value,U8 seen_pwm_state) {
    if(!count){first_error(m,0x79);return;}
    if(path==UNRECOGNIZED_PATH){first_error(m,0x12);return;}
    if(event==UNKNOWN_OPTION){first_error(m,0x31);return;}
    if(count!=(event==OBSERVED_CHANGE ? 3u:2u)){first_error(m,0x79);return;}
    if(event==REPORT){
        m[REPORT_BYTE]=path==PWM_PATH?(m[PWM]==1):profile_report(m);
        put(m,LENGTH,3);return;
    }
    if(event==RESTORE){
        if(path==PWM_PATH){m[PWM]=0;m[0x26f3]=0;}
        else profile_reset(m);
    }else if(path==PWM_PATH){
        if(!allowed_value || (seen_pwm_state!=1 && seen_pwm_state!=2)){
            first_error(m,0x31);put(m,LENGTH,2);return;
        }
        m[PWM]=seen_pwm_state;m[0x26f3]=1;
    }else{
        if(m[STATE]!=2 && m[STATE]!=7)first_error(m,0x22);
        else if(!allowed_value)first_error(m,0x31);
        else m[FLAGS]|=PENDING;
    }
    put(m,LENGTH,2);
}
/* Requested RAM image only. Source is the fixed ROM window at 74E7.
 * Last byte of the result is the newly requested refresh bit. */
int pwm_snapshot(const U8 *m,U8 observed_state,U8 supplied_scale,U8 *result) {
    if(observed_state!=1 && observed_state!=2)return 0;
    if(observed_state==1 && (!supplied_scale || !(m[0x2fc6]&127) || (m[0x2fc6]&127)>63))return 0;
    for(unsigned i=0;i<6;i++)result[i]=m[0x74e7+i];
    result[6]=(observed_state==2)?8:0;
    if(observed_state==1){
        result[3]=m[0x2fc6];result[4]=supplied_scale;result[5]|=4;
    }
    return 1;
}
