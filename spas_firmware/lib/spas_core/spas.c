#include "spas.h"

#include "can_comm.h"
#include "can_drv.h"
#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "diag_dtc.h"
#include "diag_mem.h"
#include "diag_svc.h"
#include "geo.h"
#include "hal.h"
#include "nv.h"
#include "pas.h"
#include "sched.h"
#include "snd.h"
#include "spas_ext.h"
#include "us.h"

/* F9:8F0F 앱 초기화 (원본 순서) */
void spas_init(void)
{
	nv_init();               /* F6:BD30 */
	cfg_init();              /* E0:9052 */
	dem_init();              /* F0:BB30 */
	diag_app_init();         /* F6:A382 */
	adc_init();              /* F6:8000 */
	led_init();              /* E1:8188 */
	snd_init(0x74, 0x5D);    /* F3:8A8B */
	cfg_format_init();       /* E7:80B1 */
	/* F9:8000 은 빈 함수 */
	pwr_dem_init();          /* F9:8250 */
	way_init();                /* F7:B865 */
	sw_init();                 /* F8:82B1 */
	st_init();               /* F9:8381 */
	pas_init();              /* F5:A843 */
	park_init();               /* F1:87A2 */
	/* E6:8000 은 빈 함수 */
	e3_809b();
	cyc_init();              /* F1:8002 */
	if (m16(0x100A) == 0xC3A5) {        /* RAM 이 남아 있다: 전원이 아니라 리셋으로 다시 켜짐 */
		if (m16(0x100C) == 0x82E1 || m16(0x100C) == 0x281E) pas_b231();   /* F5:B231 */
	} else {
		if (dem_state(0x40) != 2) pas_b290();
		w16(0x100A, 0xC3A5);
		w16(0x100C, 0xC814);
		cyc_start();             /* 새 운전 주기 */
	}
	cfg_set_init();          /* E3:BA85 */
	us_init();               /* E4:895F */
	pwr_init();              /* F9:8120 */
	can_net_init();          /* F4:9CA6 */
	can_comm_start_req();    /* F9:883F */
	warn_init();             /* F4:B77D */
	adc_start();             /* F6:8029 */
	sched_ram[0x3559 - 0x354C] = sched_ram[0x355A - 0x354C] = sched_ram[0x355B - 0x354C] = 0;
}

/* F9:8D04 앱 main 가운데 고리 앞까지 (F9:8F0E 는 빈 함수, TCNT 분주는 HAL 몫) */
void spas_start(void)
{
	sched_boot();
	spas_init();
	sched_start();
}

/* 원본 고리(F9:8D28)는 쉬지 않고 돈다. 여기서는 부를 때마다 밀린 틱과 슬롯을 다 하고, 쉬는 슬롯을 IDLE_PER_MS 번 돌고 나온다.
 * 15 = 원본이 1 ms 에 쉬는 슬롯을 도는 수(에뮬레이터 1200틱: 전압 정상 14.6, 꺼짐 15.0). ROM 검사 한 바퀴(슬롯 19, 304번)는 원본 83 ms, C 81 ms 다 */
#define IDLE_PER_MS 15
void spas_tick(uint32_t now_ms)
{
	(void)now_ms;
	can_drv_poll();
	for (unsigned idle = 0; idle < IDLE_PER_MS;)
		if (sched_step() >= 16) idle++;
}
