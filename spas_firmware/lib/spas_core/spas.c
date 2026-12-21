#include "spas.h"

#include "can_comm.h"
#include "can_drv.h"
#include "can_net.h"
#include "dem.h"
#include "diag_svc.h"
#include "hal.h"
#include "sched.h"

/* 원본 sched_slot0·slot2: 2틱(10 ms). 원본 순서 F6:BDC9 → F4:9D9D → F6:A38D → F6:A832 → F3:8B1B 중 옮긴 것만 */
static void task_supervise(uint32_t now_ms)
{
	(void)now_ms;
	can_net_supervise();     /* F4:9D9D */
	diag_periodic();         /* F6:A38D */
}
/* 원본 sched_slot6 F9:9084: F5:9DF5 → F4:9029 → E7:80B9 → F0:BB92 중 옮긴 것만. 원본 스케줄러는 4틱마다
 * 뒷자리 슬롯 4–7 을 차례로 돌려서 slot6 은 slot7 바로 앞에 돈다 (F9:8D6B, 표 FD:7C55) */
static void task_slot6(uint32_t now_ms) { (void)now_ms; dem_periodic(); }
static void task_slot7(uint32_t now_ms) { (void)now_ms; can_net_slot7(); }   /* 원본 sched_slot7: 4틱(20 ms) */
static void task_slot8(uint32_t now_ms) { (void)now_ms; can_net_slot8(); }   /* 원본 sched_slot8: 10틱(50 ms) */

/* 원본 스케줄러(F9:8D28)를 옮기기 전까지 고정 주기 표. 위상은 에뮬레이터 송신 시각에 맞췄다:
 * 원본은 390 이 틱 9, 13, 17…, 505 가 틱 15, 25, 35… 에 나간다. 원본은 그 앞 틱 6 에 두 슬롯을 한 번 더 돌린다(시작 직후 한 번).
 * 이 한 번은 스케줄러 동작이라 스케줄러를 옮길 때 넣는다 (test_vs_emu test_tx_timing). */
static const sched_task tasks[] = {
	{ task_supervise, 10, 0 },
	{ task_slot6, 20, 45 },
	{ task_slot7, 20, 45 },
	{ task_slot8, 50, 75 },
};

void spas_init(void)
{
	dem_init();              /* F9:8F17 → F0:BB30 (앞의 F6:BD30 NV, E0:9052 사양은 아직) */
	diag_app_init();         /* F9:8F1B → F6:A382 */
	can_net_init();          /* F9:8FA6 → F4:9CA6 */
	can_comm_start_req();    /* F9:8FAA → F9:883F */
	sched_init(tasks, sizeof tasks / sizeof tasks[0]);
}

void spas_tick(uint32_t now_ms)
{
	can_drv_poll();
	sched_run(now_ms);
}
