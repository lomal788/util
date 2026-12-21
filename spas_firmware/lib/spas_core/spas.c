#include "spas.h"

#include "can_io.h"
#include "hal.h"
#include "sched.h"

/* CAN 상태 감시: 버스 오프면 복구를 시작한다. 원본의 버스 오프 정책을 옮기면 바꾼다. */
static void task_can_state(uint32_t now_ms)
{
	(void)now_ms;
	if (hal_can_status(NULL) == HAL_CAN_BUS_OFF) hal_can_recover();
}

static const sched_task tasks[] = {
	{ task_can_state, 10, 0 },
};

void spas_init(void)
{
	can_io_init();
	sched_init(tasks, sizeof tasks / sizeof tasks[0]);
}

void spas_tick(uint32_t now_ms)
{
	can_io_poll(now_ms);
	sched_run(now_ms);
}
