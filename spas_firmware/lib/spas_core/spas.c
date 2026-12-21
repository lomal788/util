#include "spas.h"

#include "can_drv.h"
#include "can_net.h"
#include "hal.h"
#include "sched.h"

/* CAN 상태 감시: 버스 오프면 복구를 시작한다. 원본의 버스 오프 정책(F9:881F, 통신 감시)을 옮기면 바꾼다. */
static void task_can_state(uint32_t now_ms)
{
	(void)now_ms;
	if (hal_can_status(NULL) == HAL_CAN_BUS_OFF) hal_can_recover();
}

static void task_slot7(uint32_t now_ms) { (void)now_ms; can_net_slot7(); }   /* 원본 sched_slot7: 4틱(20 ms) */
static void task_slot8(uint32_t now_ms) { (void)now_ms; can_net_slot8(); }   /* 원본 sched_slot8: 10틱(50 ms) */

/* 원본 스케줄러(F9:8D28)를 옮기기 전까지 고정 주기 표. 위상은 에뮬레이터 송신 시각에 맞췄다:
 * 원본은 390 이 틱 9, 13, 17…, 505 가 틱 15, 25, 35… 에 나간다. 원본은 그 앞 틱 6 에 두 슬롯을 한 번 더 돌린다(시작 직후 한 번).
 * 이 한 번은 스케줄러 동작이라 스케줄러를 옮길 때 넣는다 (test_vs_emu test_tx_timing). */
static const sched_task tasks[] = {
	{ task_can_state, 10, 0 },
	{ task_slot7, 20, 45 },
	{ task_slot8, 50, 75 },
};

void spas_init(void)
{
	can_net_init();
	sched_init(tasks, sizeof tasks / sizeof tasks[0]);
}

void spas_tick(uint32_t now_ms)
{
	can_drv_poll();
	sched_run(now_ms);
}
