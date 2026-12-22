/* 스케줄러 (원본 F9:8D04 8D28, 슬롯 F9:8FC4–90CD, 표 FD:7C45)
 *
 * 틱 = TCNT 2500 (5 ms). 원본 main 은 돌아오지 않는 고리이고, 한 바퀴에 둘 중 하나를 한다.
 *   틱이 됨  [1320] + 1, 셋의 계수(3556 3555 3554) + 1 → 공통(F9:8FC4) → 슬롯 [1321] & 3 (0–3)
 *   아니면  4틱마다 4–7, 10틱마다 8–11, 20틱마다 12–15 를 하나씩. 앞 묶음이 다 끝나야 다음 묶음.
 *           할 것이 없으면 쉬는 슬롯 16–19 를 하나씩 돌아가며
 * 슬롯이 오래 걸려 틱이 밀리면 밀린 틱을 하나씩 따라잡는다([3557] 에 2500 씩 더한다).
 * sched_step 이 그 한 바퀴다. RAM 은 원본 주소의 바이트 블록이다(값은 큰 끝).
 */
#ifndef SPAS_SCHED_H
#define SPAS_SCHED_H

#include <stdint.h>

typedef struct {
	void (*fn)(void);
	uint32_t orig;             /* 원본 글로벌 주소. 0 = 슬롯 안에 바로 있는 코드 */
} sched_call;

#define SCHED_SLOTS  20
#define SCHED_COMMON 20        /* sched_table 의 마지막 칸 = 공통 */
#define SCHED_TICK   0xFF

/* 354C 부른 함수 주소(2)·쪽(2, 뒤 바이트 0), 3550 쉬는 슬롯 번호, 3551 3552 3553 묶음 안 차례(12– 8– 4–),
 * 3554 3555 3556 지난 틱 수(20틱 10틱 4틱), 3557 다음 틱 시각(2), 3559 355A 355B ROM 검사 자리·쪽 번호·결과 */
extern uint8_t sched_ram[16];
extern uint8_t sched_tick[2];  /* 1320 */
extern uint8_t sched_mark[1];  /* 1006  b0 틱 계수가 FFFF 에 닿음, b1 RAM 이 남은 채 다시 켜짐 */

extern const sched_call *const sched_slots[SCHED_SLOTS + 1];   /* slots.c */
extern const uint16_t sched_addr[SCHED_SLOTS + 1];             /* 슬롯 함수의 원본 주소 (쪽 F9): FD:7C45 와 8FC4 */
extern const sched_call *const *sched_table;                   /* 지금 쓰는 표 (시험이 바꾼다) */

void sched_boot(void);         /* F9:8D04 앞부분: [1006] */
void sched_start(void);        /* F9:8D22: 첫 틱 시각 = 지금 */
uint8_t sched_pick(void);      /* 계수를 고치고 고른 것: SCHED_TICK 또는 슬롯 4–19 */
uint8_t sched_step(void);      /* 한 바퀴. 돌린 슬롯 번호 0–19 */

#endif
