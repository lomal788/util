/* 표시등 구동과 전류 감시 (원본 F9:AD72–B09B, E1:83C0)
 *
 *   PAS 표시등: 모양 361D → PTP b7, 전류 AN6 [2E30]      SPAS 표시등: 모양 361C → PTP b6, 전류 AN8 [2E2E]
 *   모양 0 끔 1 켬 2 3 4 깜빡임(주기 0C–F3 따위의 차). 3616·361A 가 0 이상이면 켠다(부호 있는 세기)
 *   고장이면 3613·3617 = 1 로 끄고 32h 번 뒤에 다시 켜 본다. 이벤트 34–39
 */
#include "dem.h"
#include "hal.h"
#include "park.h"
#include "pas.h"
#include "pas_mem.h"

typedef struct {
	uint16_t off, changed, was, tmr, ain, want;
	uint8_t open, low, mid;                      /* 361B 의 비트 */
	uint8_t e_open, e_low, e_mid;                /* E1:83C0 의 번호 */
} lamp_t;
static const lamp_t L[2] = {
	{ 0x3613, 0x3614, 0x3615, 0x3616, 0x2E30, 0x361D, 4, 8, 0x10, 1, 0, 2 },
	{ 0x3617, 0x3618, 0x3619, 0x361A, 0x2E2E, 0x361C, 0x20, 0x40, 0x80, 4, 3, 5 },
};
#define TOP 0x3610u        /* 전원 전압 AN0 / 3 × 2 */

/* E1:83C0 표시등 고장 이벤트. 켜서 못 켠 것(1, 4)은 표시등 상태 [1382] 에도 남긴다 */
void lamp_event(uint8_t n, uint8_t on)
{
	static const uint8_t ev[6] = { 0x35, 0x34, 0x36, 0x38, 0x37, 0x39 };
	if (n > 5) return;
	dem_report(ev[n], on != 0);
	if (n != 1 && n != 4) return;
	uint8_t i = n == 4;
	uint16_t a = (uint16_t)(0x1382u + i);
	pclr(a, 0xF0);
	if (on == 0) {
		pset(a, 0x10);
		if ((pb(a) & 0x0F) != 2) led_8089(i);
	} else {
		pset(a, 0x20);
		led_8139(1, i, 1);
	}
}

/* 고장으로 끈 표시등을 다시 켜 본다 */
void lamp_ada3(void)
{
	if (pb(0x3613) == 0 && pb(0x3617) == 0) return;
	if (pb(0x3612) == 0) { psb(0x3613, 0); psb(0x3617, 0); psb(0x3612, 0x32); }
	psb(0x3612, (uint8_t)(pb(0x3612) - 1u));
}
static void bad(const lamp_t *p, uint8_t bit, uint8_t e)
{
	pset(0x361B, bit);
	psb(p->off, 1);
	psb(0x133C, 1);
	lamp_event(e, 1);
	pset(p->tmr, 0xFF);
}
static void good(uint8_t bit, uint8_t e)
{
	pclr(0x361B, bit);
	psb(0x133C, 0);
	lamp_event(e, 0);
}
static void check(const lamp_t *p)
{
	uint8_t v = pb(p->ain);
	psb(TOP, (uint8_t)(pb(0x2E36) / 3u << 1));
	int top = pb(TOP);
	if ((pb(p->tmr) & 0x80) == 0) {                                   /* 켜져 있는 동안: 전류가 흘러야 한다 */
		if (v < 0x28) bad(p, p->open, p->e_open);
		else good(p->open, p->e_open);
		return;
	}
	if (pb(0x361B) & p->low ? top - 6 <= v : v > top) bad(p, p->low, p->e_low);
	else good(p->low, p->e_low);
	v = pb(p->ain);
	if (pb(0x361B) & p->mid ? v >= 0x28 && v <= top : v > 0x28 && v < top) bad(p, p->mid, p->e_mid);
	else good(p->mid, p->e_mid);
}
void lamp_adc1(void) { check(&L[0]); }
void lamp_ae9c(void) { check(&L[1]); }

static void shape(const lamp_t *p)
{
	static const uint8_t top[3] = { 0x0C, 0x11, 0x19 };
	static const int8_t end[3] = { -13, -8, -25 };                    /* F3 F8 E7 */
	uint8_t w = pb(p->want);
	if (pb(p->off) != 0) { pset(p->tmr, 0xFF); return; }
	if (w == 1) {
		psb(p->tmr, 5);
	} else if (w >= 2 && w <= 4) {
		if (pb(p->changed) == 0) {
			if ((int8_t)pb(p->tmr) <= end[w - 2]) psb(p->tmr, top[w - 2]);
		} else if (pb(p->was) == 0) {
			psb(p->tmr, top[w - 2]);
		} else if (pb(p->was) == 1) {
			pset(p->tmr, 0xFF);
		}
	} else {
		pset(p->tmr, 0xFF);
	}
	psb(p->tmr, (uint8_t)(pb(p->tmr) - 1u));
}
void lamp_af91(void) { shape(&L[0]); }
void lamp_b016(void) { shape(&L[1]); }

void lamp_ad72(void)
{
	hal_dout(HAL_OUT_PAS_LED, pb(0x3613) == 0 && (pb(0x3616) & 0x80) == 0);
	hal_dout(HAL_OUT_SPAS_LED, pb(0x3617) == 0 && (pb(0x361A) & 0x80) == 0);
	if (pb(0x361B) == 0) psb(0x133C, 0);
}
void lamp_step(void)
{
	for (int i = 0; i < 2; i++) psb(L[i].changed, pb(L[i].was) != pb(L[i].want));
	if (pb(0x3611) != 0 && (pb(0x361B) & 3) == 0) {
		lamp_ada3();
		lamp_adc1();
		lamp_ae9c();
	}
	psb(0x3611, 1);
	lamp_af91();
	lamp_b016();
	lamp_ad72();
	for (int i = 0; i < 2; i++) psb(L[i].was, pb(L[i].want));
}
