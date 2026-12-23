/* 전원·전압 판정 (원본 F6:8000–8145 ADC 읽기, F9:8120–84D5) — 틱마다
 *
 * AN0(전원)·AN2(전압) 두 값에 6 을 더해 이력(히스테리시스)이 있는 문턱으로 단계를 정한다.
 *   [34FB] 전원  0 ←52/58→ 1 ←72/78→ 2 ←C4/CA→ 3 ←D1/D7→ 4      2 만 정상
 *   [34FA] 전압  0 ←32/38→ 1 ←6B/71→ 2                         2 가 정상, 초음파(E4:881A)가 본다
 * 전원이 0 이면 슬롯 3 이 초음파·표시등·소리를 모두 끈다(F9:8314).
 */
#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "hal.h"
#include "pas.h"
#include "pas_mem.h"
#include "snd.h"
#include "spas_ext.h"

/* ------------------------------------------------------------ ADC (F6) */

/* ATD0 설정(채널 16개, 8비트)은 HAL 이 한다 */
void adc_init(void) { psb(0x2E25, 0); psb(0x2E24, 0); }
void adc_start(void) {}                       /* 원본은 [2E26] b0 이 0 이면 ATDCTL 을 다시 써서 변환을 새로 시작한다 */

/* F6:8047 변환이 다 끝났으면(기다리는 한도 100 TCNT = 200 µs) 값을 옮긴다. HAL 은 늘 끝나 있다.
 * AN3 은 부저 되읽기(F9:912E)다. 나머지 AN1·AN4 5 7 9–15 는 읽는 곳이 없어 옮기지 않는다 */
void adc_read(void)
{
	uint16_t t0 = spas_tcnt();
	if (pb(0x2E26) & 1) return;
	if (pb(0x2E25) == 0) {                    /* 변환이 끝나기를 기다린다 */
		(void)(uint16_t)(spas_tcnt() - t0);
		psb(0x2E25, 1);
	}
	psb(0x2E24, 1);
	if (pb(0x2E25) != 1) return;
	psb(0x2E36, hal_ain(HAL_AIN_POWER));
	psb(0x2E34, hal_ain(HAL_AIN_VOLT));
	psb(0x2E30, hal_ain(HAL_AIN_PAS_LED));
	psb(0x2E2E, hal_ain(HAL_AIN_SPAS_LED));
	psb(0x2E33, hal_ain(HAL_AIN_SND));
	psb(0x2E25, 0);
}

/* ------------------------------------------------------------ 판정 (F9:8120–8248) */

void pwr_init(void) { for (uint16_t a = V_VOLT; a <= V_AN0; a++) psb(a, 0); }

static uint8_t plus6(uint8_t v) { return v >= 0xF9 ? 0xFF : (uint8_t)(v + 6u); }

void pwr_judge(void)
{
	psb(V_AN0, plus6(pb(0x2E36)));
	pwr_power();
	psb(V_AN2, plus6(pb(0x2E34)));
	pwr_volt();
}

uint8_t pwr_8156(void) { return pb(V_AN0); }
uint8_t pwr_815a(void) { return pb(V_POWER); }
uint8_t pwr_81eb(void) { uint8_t s = pb(V_POWER); return s == 2 || s == 1 || s == 3; }
uint8_t pwr_8205(void) { return pb(V_AN2); }
uint8_t pwr_8209(void) { return pb(V_VOLT); }

/* 문턱은 지금 단계마다 다르다. 아래에서부터 견준다 */
void pwr_power(void)
{
	uint8_t s = pb(V_POWER), v = pb(V_AN0), n;
	switch (s) {
	case 0: n = v > 0xD7 ? 4 : v > 0xCA ? 3 : v > 0x78 ? 2 : v <= 0x58 ? 0 : 1; break;
	case 1: n = v < 0x52 ? 0 : v > 0xD7 ? 4 : v > 0xCA ? 3 : v > 0x78 ? 2 : 1; break;
	case 2: n = v < 0x52 ? 0 : v < 0x72 ? 1 : v > 0xD7 ? 4 : v <= 0xCA ? 2 : 3; break;
	case 3: n = v < 0x52 ? 0 : v < 0x72 ? 1 : v < 0xC4 ? 2 : v <= 0xD7 ? 3 : 4; break;
	case 4: n = v < 0x52 ? 0 : v < 0x72 ? 1 : v < 0xC4 ? 2 : v < 0xD1 ? 3 : 4; break;
	default: spas_bgnd(0x7E416Fu); return;
	}
	psb(V_POWER, n);
}

void pwr_volt(void)
{
	uint8_t s = pb(V_VOLT), v = pb(V_AN2), n;
	switch (s) {
	case 0: n = v > 0x71 ? 2 : v <= 0x38 ? 0 : 1; break;
	case 1: n = v < 0x32 ? 0 : v <= 0x71 ? 1 : 2; break;
	case 2: n = v < 0x32 ? 0 : v < 0x6B ? 1 : 2; break;
	default: spas_bgnd(0x7E4218u); return;
	}
	psb(V_VOLT, n);
}

/* ------------------------------------------------------------ DEM 마스크와 보고 (F9:8250–82F7) */

void pwr_dem_init(void)
{
	psb(V_SEEN, 0);
	psb(V_PREV, 0);
	psb(V_OK, 0);
	psb(V_OFF, 0);
	dem_mask_clear(0x00040000u);
}

/* F4:A32E 전원 단계 2·3 에서만 통신 DTC(행 마스크 00080000)를 본다. 새로 켤 때 A218 이 A604 의 세기를 다시 시작시킨다 */
void pwr_can_mask(void)
{
	uint8_t s = pwr_815a();
	if (s == 2 || s == 3) {
		dem_mask_set(0x00080000u);
		if (can_net.unk_2a5c == 0) can_net_a218();
		can_net.unk_2a5c = 1;
	} else {
		dem_mask_clear(0x00080000u);
		can_net.unk_2a5c = 0;
	}
}

void pwr_dem_mask(void)
{
	if (pb(0x1312) != 0) {
		psb(V_SEEN, pwr_815a());
	} else {
		psb(V_SEEN, 0);
		psb(0x1312, (uint8_t)(pb(0x1312) + 1u));
	}
	uint8_t on = pb(V_SEEN) == 2;
	if (on) dem_mask_set(0x00040000u);
	else dem_mask_clear(0x00040000u);
	snd_power(on);
	pwr_can_mask();
}

/* 이벤트 3E 전원 낮음, 3F 전원 높음, 61 은 두 번 다 보고한다 (뒤의 것이 이긴다) */
void pwr_dem(void)
{
	uint8_t s = pb(V_SEEN), lo = s == 0 || s == 1;
	dem_report(0x3E, lo);
	dem_report(0x61, lo);
	s = pb(V_SEEN);
	uint8_t hi = s == 4 || s == 3;
	dem_report(0x3F, hi);
	dem_report(0x61, hi);
}

/* ------------------------------------------------------------ 전원에 따른 멈춤 (F9:8304–837A) */

static uint8_t a393(void) { return 1; }       /* F4:A393 늘 1 */

void pwr_latch(void)
{
	psb(V_OK, a393());
	psb(V_PREV, pwr_815a());
}

void pwr_stop(void)
{
	if (pb(V_PREV) != 0 && pb(V_OK) != 0) {
		if (pb(V_OFF) != 0) psb(V_OFF, 0);
		return;
	}
	us_req_rear(1);
	us_req_front(1);
	led_8230(0);
	led_8230(1);
	snd_fault_stop();
	snd_say_stop();
	snd_dist_stop();
	if (st_841a() != 0) {
		st_841e(5);
		st_8416(0);
	}
	st_83f8(0);
	psb(V_OFF, 1);
}

uint32_t pwr_allow(void) { return pb(V_PREV) == 0 || pb(V_OK) == 0 ? 0 : 0xFFFFFFFFu; }

/* ------------------------------------------------------------ 모듈 사이 전달 값 (F9:8381–84D5) */

void st_init(void)
{
	psb(0x350A, 0);
	psb(0x3509, 0);
	psb(0x3508, 0);
	psb(0x3507, 1);
	psb(0x3506, 0);
	psb(0x3505, 0);
	psb(0x3502, 0);
	psb(0x3503, 0);
	psb(0x3504, 0);
}
void st_slot4(void) { if (a393() == 0) psb(0x3507, 1); }

static void bit350a(uint8_t i, uint8_t on, uint32_t bg)
{
	if (i > 1) { spas_bgnd(bg); return; }
	if (on) pset(0x350A, (uint8_t)(1u << i));
	else pclr(0x350A, (uint8_t)(1u << i));
}
void st_83ba(uint8_t i) { bit350a(i, 1, 0x7E43C0u); }
void st_83cd(uint8_t i) { bit350a(i, 0, 0x7E43D3u); }
uint8_t st_83e0(void) { return cfg_a049() != 0 && pb(0x350A) != 0; }
void st_83f8(uint8_t v) { psb(0x3509, v); }
uint8_t st_83fc(void) { return pb(0x3509); }
void st_8400(uint8_t v) { psb(0x3508, v); }
uint8_t st_8404(void) { return pb(0x3508); }
void st_8408(void) { psb(0x3507, 0); }
void st_840c(void) { psb(0x3507, 1); }
uint8_t st_8412(void) { return pb(0x3507); }
void st_8416(uint8_t v) { psb(0x3506, v); }
uint8_t st_841a(void) { return pb(0x3506); }
void st_841e(uint8_t v) { psb(0x3505, v); }
uint8_t st_8422(void) { return pb(0x3505); }

static uint8_t shl(uint8_t v, uint8_t n) { return n > 7 ? 0 : (uint8_t)(v << n); }
void st_8426(uint8_t v, uint8_t f, uint8_t side)
{
	uint16_t a = (uint16_t)(0x3502 + side);
	uint8_t n = (uint8_t)(f << 1);
	pclr(a, shl(3, n));
	pset(a, shl(v, n));
}
uint8_t st_845c(uint8_t side)
{
	uint8_t m = 0;
	for (uint8_t n = 0; n < 8; n = (uint8_t)(n + 2)) {
		uint8_t v = pb((uint16_t)(0x3502 + side)) >> n & 3;
		if (v > m) m = v;
	}
	return m;
}
void st_8491(uint8_t b) { pset(0x3504, shl(1, b)); }
uint8_t st_84a5(void) { return pb(0x3504) != 0; }
void st_84b6(void) { psb(0x3504, 0); }

/* 가까움 0 → 3, 거리가 있으면 2, 없으면 0 */
uint8_t st_84ba(uint16_t cm, uint8_t near)
{
	if (near == 0) return 3;
	return cm < 0xFFFF ? 2 : 0;
}
