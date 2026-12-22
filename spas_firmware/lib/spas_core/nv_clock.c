/* NV 의 가상 시계 (nv_clock.h) */
#include "nv_clock.h"

#include "sched.h"
#include "spas_ext.h"

#define TICK_TCNT 2500u        /* 5 ms */
#define FIRST_DUE 6u           /* 원본이 전원을 켠 뒤 첫 틱을 정한 때의 TCNT ([3557] 의 처음 값) */
#define BUS_PER_TCNT 96u       /* 48 MHz, 타이머 나눔 96 */

#define X(n, c) c,
static const uint16_t cost[NV_CPU_N] = { NV_CPU_LIST(X) };
#undef X

/* 틱의 예정 시각에서 F6:BDC9 까지(TCNT): 돌던 한가한 슬롯이 끝나기를 기다린 시간 + 공통. 원본은 틱마다 흔들리고 버스 내용에 따라서도
 * 달라지므로(nv_map.md 9절) 어느 한 번의 순서를 흉내 내지 않고 평균에 가까운 값 하나로 둔다. */
#define REACH 56u
uint16_t nv_reach_fix;

static uint32_t spent;

void nv_cpu(uint8_t what, uint16_t n) { spent += (uint32_t)cost[what] * n; }
void nv_clock_start(void) { spent = BUS_PER_TCNT / 2u; }   /* 늦음을 TCNT 정수로 잴 때 버린 나머지의 평균 */

uint16_t nv_clock_base(void)
{
	uint16_t tick = (uint16_t)(sched_tick[0] << 8 | sched_tick[1]);
	return (uint16_t)(FIRST_DUE + (nv_reach_fix != 0 ? nv_reach_fix : REACH) + (uint32_t)TICK_TCNT * tick);
}

uint16_t nv_clock(void) { return spas_tcnt_model((uint16_t)(nv_clock_base() + spent / BUS_PER_TCNT)); }
