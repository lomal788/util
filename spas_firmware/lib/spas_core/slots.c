/* 스케줄러 슬롯 20개와 공통 (원본 F9:8FC4–90FA). 부르는 순서는 원본 그대로다.
 * f?_???? 는 아직 옮기지 않은 모듈의 대역이다(spas_ext.h SPAS_EXT_SLOTS). 모듈을 옮기면 그 줄을 실제 함수로 바꾼다. */
#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "diag_dtc.h"
#include "diag_svc.h"
#include "geo.h"
#include "hal.h"
#include "nv.h"
#include "pas.h"
#include "rom_check.h"
#include "sched.h"
#include "slots.h"
#include "spas_ext.h"
#include "us.h"

uint8_t slot_pe2;

/* F9:8FC4 앞: COP 를 풀고(003F ← 55 AA) PE2 를 뒤집는다 */
static void tick_out(void)
{
	hal_wdt_kick();
	slot_pe2 ^= 1;
	hal_dout(HAL_OUT_TICK, slot_pe2);
}

/* F9:90CD: 프로그램 ROM 을 한 조각씩 검사하고(F9:8E09), 다 보면 이벤트 41 을 보고하고 처음부터 */
static void rom_scan(void)
{
	uint8_t *s = &sched_ram[0x3559 - 0x354C];
	uint8_t done = 0;
	if (s[1] != 0xFF) done = rom_check_step();
	if (!done) return;
	dem_report(0x41, s[2] != 0);
	s[0] = s[1] = s[2] = 0;
}

/* 요청을 다루는 모듈의 묶음 (F9:8001 8012 8023). F1 은 주차이고, 빈 함수 F9:8313 E6:8001 E6:8002 는 뺐다 */
void slot_8001(void) { pwr_latch(); pas_inputs(); park_inputs(); }
void slot_8012(void) { pas_step(); park_8dce(); }
void slot_8023(void) { pwr_stop(); pas_act(); park_act(); pas_e6(); }

static void nop(void) {}       /* 원본도 RTC 뿐인 함수 */

#define F(pg, a) (0x400000u | (uint32_t)(pg) << 14 | ((a) & 0x3FFFu))
#define END { 0, 0 }

static const sched_call common[] = {                       /* 8FC4  틱마다 */
	{ tick_out, 0 }, { adc_read, F(0xF6, 0x8047) }, { pwr_judge, F(0xF9, 0x812D) }, { pwr_dem_mask, F(0xF9, 0x8266) },
	{ adc_start, F(0xF6, 0x8029) }, { f3_8b16, F(0xF3, 0x8B16) }, { sw_sample, F(0xF8, 0x82E9) }, { pas_common, F(0xF5, 0xA8D2) }, END };
static const sched_call s0[] = {                           /* 8FFA  4틱마다, 2 와 번갈아 = 2틱 */
	{ nv_main, F(0xF6, 0xBDC9) }, { can_net_supervise, F(0xF4, 0x9D9D) }, { diag_periodic, F(0xF6, 0xA38D) },
	{ f6_a832, F(0xF6, 0xA832) }, { f3_8b1b, F(0xF3, 0x8B1B) }, END };
static const sched_call s1[] = {                           /* 900F  4틱 */
	{ pwr_dem, F(0xF9, 0x82A8) }, { us_main, F(0xE4, 0x89BC) }, { way_slot1, F(0xF7, 0xB90D) }, { sw_step, F(0xF8, 0x8389) },
	{ slot_8001, F(0xF9, 0x8001) }, { steer_test, F(0xF9, 0xA996) }, END };
static const sched_call s2[] = {                           /* 9028  4틱 */
	{ nv_main, F(0xF6, 0xBDC9) }, { can_net_supervise, F(0xF4, 0x9D9D) }, { diag_periodic, F(0xF6, 0xA38D) },
	{ f6_a832, F(0xF6, 0xA832) }, { f3_8b1b, F(0xF3, 0x8B1B) }, { slot_8012, F(0xF9, 0x8012) }, END };
static const sched_call s3[] = {                           /* 9041  4틱 */
	{ us_main, F(0xE4, 0x89BC) }, { slot_8023, F(0xF9, 0x8023) }, { warn_slot3, F(0xF4, 0xB866) }, { f3_8b24, F(0xF3, 0x8B24) },
	{ f9_95f0, F(0xF9, 0x95F0) }, { turn_slot3, F(0xF2, 0x8042) }, END };
static const sched_call s4[] = {                           /* 905A  4틱 */
	{ f8_b516, F(0xF8, 0xB516) }, { e2_844b, F(0xE2, 0x844B) }, { pas_slot4, F(0xF5, 0xA9B5) }, { st_slot4, F(0xF9, 0x83AD) },
	{ cyc_periodic, F(0xF1, 0x802C) }, END };
static const sched_call s5[] = {                           /* 906F */
	{ e2_85b9, F(0xE2, 0x85B9) }, { f7_ab55, F(0xF7, 0xAB55) }, { park_slot5, F(0xF9, 0xB177) }, { led_step, F(0xE1, 0x81AD) },
	{ cfg_periodic, F(0xE0, 0x90C2) }, END };
static const sched_call s6[] = {                           /* 9084 */
	{ f5_9df5, F(0xF5, 0x9DF5) }, { f4_9029, F(0xF4, 0x9029) }, { cfg_format_step, F(0xE7, 0x80B9) }, { dem_periodic, F(0xF0, 0xBB92) }, END };
static const sched_call s7[] = { { f7_81b6, F(0xF7, 0x81B6) }, { can_net_slot7, F(0xF4, 0x9DAA) }, END };   /* 9095 */
static const sched_call s8[] = { { can_net_slot8, F(0xF4, 0xA5B5) }, END };                                 /* 909E  10틱 */
static const sched_call none[] = { END };                  /* 90A3–90A6 90BC 90BD 90CB 90CC: RTC 뿐 */
static const sched_call s13[] = {                          /* 90A7  20틱 */
	{ us_temp, F(0xE4, 0x8BB6) }, { way_slot13, F(0xF7, 0xB949) }, { sw_slot13, F(0xF8, 0x838E) }, { pas_slot13, F(0xF5, 0xAA26) },
	{ comm_dtc_wait, F(0xF4, 0xA604) }, END };
static const sched_call s16[] = {                          /* 90BE  쉴 때 */
	{ cfg_defaults_step, F(0xE0, 0x90D7) }, { nop, F(0xF5, 0xAB19) }, { cfg_idle, F(0xE0, 0x90C7) }, END };
static const sched_call s19[] = { { rom_scan, 0 }, END };  /* 90CD */

const sched_call *const sched_slots[SCHED_SLOTS + 1] = {
	s0, s1, s2, s3, s4, s5, s6, s7, s8, none, none, none, none, s13, none, none, s16, none, none, s19, common,
};
const uint16_t sched_addr[SCHED_SLOTS + 1] = {
	0x8FFA, 0x900F, 0x9028, 0x9041, 0x905A, 0x906F, 0x9084, 0x9095, 0x909E, 0x90A3, 0x90A4, 0x90A5, 0x90A6, 0x90A7, 0x90BC, 0x90BD,
	0x90BE, 0x90CB, 0x90CC, 0x90CD, 0x8FC4,
};
