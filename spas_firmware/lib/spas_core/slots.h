/* 스케줄러 슬롯 (slots.c). 표는 sched.h 의 sched_slots */
#ifndef SPAS_SLOTS_H
#define SPAS_SLOTS_H

#include <stdint.h>

extern uint8_t slot_pe2;   /* PE2 출력 값. 원본은 출력 래치(0008 b2)를 읽어 뒤집는다 */

void slot_8001(void);       /* F9:8001 슬롯 1, 8012 슬롯 2, 8023 슬롯 3: 전원 멈춤 → PAS → 주차(F1) → 허가 비트 */
void slot_8012(void);
void slot_8023(void);

#endif
