/* 주차: 스위치와 조건 (원본 F8:80E2–8420, F7:B7CD–BFA3, F2:8000–8056, F4:9B4E 9BC7 A604) */
#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "hal.h"
#include "nv_mem.h"
#include "park.h"
#include "park_mem.h"
#include "pas.h"
#include "pas_mem.h"
#include "spas_ext.h"

/* ------------------------------------------------------------ 스위치 (F8)
 * 3393 PE3(PAS)·3392 PM7(SPAS): b7 걸러진 값(1 놓음) b6 놓임 b5 눌림 b0–3 세기. 공통이 여덟 번 같아야 바꾼다
 * 3389: b0 화면에 알림(505 1E) b2 PE3 눌림 b3 PM7 눌림 b4 b5 막 눌림 b6 PM7 을 오래 눌러 취소
 * 3388: b0 b2 PE3, b1 b3 PM7 이 막 눌림. 버튼 하나짜리 사양(E0:8140, 이 ROM 은 늘 0)에서는 길고 짧음으로 나눈다. b6 b7 = [1860][1861] == 2 */

#define SW_PE3  0x3393u
#define SW_PM7  0x3392u
#define SW_OUT  0x3388u
#define SW_FLG  0x3389u
#define SW_HOLD 0x3390u    /* PM7 을 누르고 있는 세기 (4B 까지) */
#define SW_LEN  0x3391u    /* PE3 을 누르고 있던 세기 (버튼 하나 사양) */

void sw_8231(void) { kclr(SW_FLG, 0x40); }
void sw_8236(void) { kclr(SW_FLG, 1); }
uint8_t sw_8215(void) { return (kb(SW_FLG) & 0x40) != 0; }
uint8_t sw_8223(void) { return kb(SW_FLG) & 1; }

static int pe3_open(void) { return !hal_din(HAL_IN_PAS_SWITCH); }
static int pm7_open(void) { return !hal_din(HAL_IN_SPAS_SWITCH); }

static void filter(uint16_t a, int open)
{
	if ((kb(a) >> 7) == open) { ksb(a, kb(a) & 0xF0); return; }
	ksb(a, (uint8_t)(kb(a) + 1u));
	if ((kb(a) & 8) == 0) return;
	ksb(a, kb(a) ^ 0x88);
	kset(a, kb(a) & 0x80 ? 0x40 : 0x20);
}
void sw_sample(void)
{
	uint8_t pw = pwr_815a();
	if (kb(0x3395) == 0) { ksb(0x3394, 0); ksb(0x3395, 1); }          /* 켠 뒤 첫 번은 전원을 믿지 않는다 */
	else ksb(0x3394, pw);
	if (kb(0x3394) == 0) return;
	filter(SW_PE3, pe3_open());
	filter(SW_PM7, pm7_open());
}

static void one_button(void)                                          /* PE3 하나로 PAS 와 SPAS 를: 닿지 않는다 */
{
	ksb(0x338E, 0);
	if (kb(SW_FLG) & 4) {
		ksb(SW_LEN, kb(SW_LEN) >= 0xFF ? 0xFF : (uint8_t)(kb(SW_LEN) + 1u));
		if (cfg_9b40() < kb(SW_LEN) && kb(0x338F) == 0) { ksb(0x338E, 2); ksb(0x338F, 1); }
	} else {
		if (kb(SW_LEN) != 0) {
			if (cfg_9b40() >= kb(SW_LEN)) ksb(0x338E, 1);
			ksb(SW_LEN, 0);
		}
		ksb(0x338F, 0);
	}
	switch (kb(0x338E)) {
	case 1: kclr(SW_OUT, 4); kset(SW_OUT, 0x0B); break;
	case 2: kclr(SW_OUT, 8); kset(SW_OUT, 7); break;
	default: kclr(SW_OUT, 0x0F); break;
	}
}
void sw_step(void)
{
	kclr(SW_FLG, 0x10);
	if (kb(0x3394) != 0) {
		if (kb(SW_PE3) & 0x20) { kset(SW_FLG, 0x10); kclr(SW_PE3, 0x60); }
		kput(SW_FLG, 4, !pe3_open());                                 /* 거르지 않은 핀을 다시 읽는다 */
	}
	if (cfg_8140() != 0) { one_button(); return; }
	if ((kb(SW_FLG) & 8) && f4_bfa9() == 1) {
		if (kb(SW_HOLD) < 0x4B) { sw_8231(); ksb(SW_HOLD, (uint8_t)(kb(SW_HOLD) + 1u)); }
		else { ksb(SW_HOLD, 0x4B); kset(SW_FLG, 0x40); }
	} else {
		ksb(SW_HOLD, 0);
	}
	ksb(0x338F, 0);
	kclr(SW_FLG, 0x20);
	if (kb(0x3394) != 0) {
		if (kb(SW_PM7) & 0x20) { kset(SW_FLG, 0x20); kclr(SW_PM7, 0x60); }
		if (pm7_open()) { kclr(SW_FLG, 8); ksb(0x338D, 0); }
		else { kset(SW_FLG, 8); ksb(0x338D, (uint8_t)(kb(0x338D) + 1u)); }
		if ((kb(SW_FLG) & 0x20) && f4_bfa9() > 1) { ksb(SW_HOLD, 0); kset(SW_FLG, 0x41); }      /* 안내가 나온 뒤에는 누르면 바로 취소 */
		if ((kb(SW_FLG) & 8) && kb(0x338A) == 1) kset(SW_FLG, 0x41);                          /* 후진 중에 누르면 취소 */
	}
	kput(SW_OUT, 5, kb(SW_FLG) & 0x10);
	kput(SW_OUT, 0x0A, kb(SW_FLG) & 0x20);
}

void sw_823b(void)                             /* 스위치가 붙었나: 이벤트 45 46 */
{
	dem_report(0x45, (kb(SW_FLG) & 4) != 0);
	if (cfg_8140() == 0) dem_report(0x46, (kb(SW_FLG) & 8) != 0);
}
void sw_8269(void)
{
	kput(SW_OUT, 0x40, xb(0x1860) == 2);
	kput(SW_OUT, 0x80, xb(0x1861) == 2);
}
void sw_828b(void)                             /* 후진을 사양 시간만큼 거른다 → 338A */
{
	ksb(0x338B, can_a289());
	if (kb(0x338B) == 1) {
		if (cfg_a266() > kb(0x338C)) { ksb(0x338C, (uint8_t)(kb(0x338C) + 1u)); return; }
		ksb(0x338A, kb(0x338B));
	} else {
		ksb(0x338A, 0);
	}
	ksb(0x338C, 0);
}
void sw_slot13(void) { sw_8269(); sw_828b(); sw_823b(); }

void sw_init(void)
{
	ksb(0x3395, 0);
	dem_mask_clear(0x00040000u);
	for (uint16_t a = 0x1860; a < 0x1864; a++) *mod_mem(a) = 0;       /* E5:BF5A */
	ksb(SW_PE3, 0x80);
	ksb(SW_PM7, 0x80);
	for (uint16_t a = 0x338B; a <= SW_LEN; a++) if (a != 0x3390) ksb(a, 0);      /* 3390 은 원본도 지우지 않는다 */
	ksb(0x338A, 0);
	ksb(SW_FLG, 0);
	ksb(SW_OUT, 0);
	sw_8236();
}
uint8_t sw_pas(uint8_t n) { return n == 1 ? kb(SW_OUT) & 1 : n == 2 ? (kb(SW_OUT) & 4) != 0 : (kb(SW_FLG) & 4) != 0; }
uint8_t sw_spas(uint8_t n) { return n == 1 ? (kb(SW_OUT) & 2) != 0 : n == 2 ? (kb(SW_OUT) & 8) != 0 : (kb(SW_FLG) & 8) != 0; }

/* ------------------------------------------------------------ 주차 종류·차속·시간 (F7) */

uint8_t f7_b974(void) { return kb(W_F60) & 1; }                       /* 찾는 쪽: 1 오른쪽 */
uint8_t f7_bc73(void) { return kb(W_KIND); }
uint8_t f7_bc78(void) { return kb(W_F5F) & 1; }                       /* 목표에 닿을 만큼 자리가 있다 */
uint8_t f7_bc89(void) { return (kb(W_F5F) & 2) != 0; }
uint16_t f7_bc9a(void) { return kw(W_SPEED); }
uint8_t f7_bcc9(void) { return kw(W_STOPT) == 0; }
uint8_t f7_bcdb(void) { return kw(W_ALLT) == 0; }
void f7_bced(void) { ksw(W_ALLT, cfg_9ad5()); kclr(W_F60, 0x10); }
void f7_bd00(void) { ksw(W_STOPT, cfg_9aa0()); }
void f7_be77(uint8_t v) { kput(W_F60, 8, v != 0); }
void f7_bf7d(uint8_t v) { ksb(W_KIND, v); }
void f7_bf82(uint8_t v)
{
	if (v == 1) kset(W_F60, 1);
	else if (v == 0) kclr(W_F60, 1);
	f7_b7cd();
}
void f7_bfa3(void) { kset(W_F60, 0x10); }                             /* 전체 시간을 세기 시작 */

/* 고른 종류의 결과 줄에 목표가 있나 → BB5F b0, 들어가기의 넓은 자리 표시 → b1 */
void f7_b7cd(void)
{
	uint8_t right = f7_b974(), wide = 0;
	uint16_t p = 0;
	switch (kb(W_KIND)) {
	case 2: case 4:
		p = right ? 0x330C : 0x3293;
		wide = right ? f7_acf8() : f7_ad09();
		break;
	case 3: case 5:
		p = f7_ac8a(right, f7_af9e(right));
		break;
	default: break;
	}
	if (p == 0 || xb((uint16_t)(p + 0x10)) == 0) { kclr(W_F5F, 1); kclr(W_F5F, 2); return; }
	kset(W_F5F, 1);
	kput(W_F5F, 2, wide);
}
void way_slot1(void)
{
	if (can_9e81() != 0) {                                            /* 서 있다 */
		if (cfg_9aa0() < 0x31CE && kw(W_STOPT) != 0) ksw(W_STOPT, (uint16_t)(kw(W_STOPT) - 1u));       /* 255 × 50 = 세지 않는다 */
	} else {
		f7_bd00();
	}
	ksw(W_SPEED, can_a2e5());
	f7_b7cd();
}
void way_slot13(void)
{
	if (cfg_9ad5() < 0x639C && (kb(W_F60) & 0x10) && kw(W_ALLT) != 0) ksw(W_ALLT, (uint16_t)(kw(W_ALLT) - 1u));
}
void way_init(void)
{
	f7_bced();
	f7_bd00();
	ksb(W_F60, 0);
	ksb(W_F5F, 0);
	ksw(W_SPEED, 0);
	ksb(W_KIND, 2);
	turn_init();
	*mod_mem(0xA42A) = 0;                                             /* E2:8439 와 아래: 모듈마다 준비 표시를 지운다 */
	*mod_mem(0xBB61) = 0;                                             /* F8:B504 */
	ksb(0xBB74, 0);                                                   /* F9:B171 */
	*mod_mem(0xAEB3) = 0;                                             /* F5:9DEF */
	*mod_mem(0xBB47) = 0;                                             /* F7:81B0 */
	*mod_mem(0xBB44) = 0;                                             /* F6:A82C */
	*mod_mem(0xBB4C) = 0;                                             /* F7:AB43 */
	*mod_mem(0xBB73) = 0;                                             /* F9:95EA */
	up_95d4();                                                        /* F9:95D4  조향각 다듬기 초기화 */
	*mod_mem(0xAE86) = 0;                                             /* F4:9023 */
}

/* ------------------------------------------------------------ F2: 회전 반경 사양 AC61 AC63, 준비 AC64 (0 아직, 1 읽음) */

static uint8_t nv8(uint16_t o) { return n8((uint16_t)(n16(NV_BASEP) + o)); }

void turn_read(void)
{
	if (cfg_92d4() == 0) { ksb(0xAC64, 0); return; }
	ksb(0xAC63, nv8(0x5ED));
	ksw(0xAC61, (uint16_t)(nv8(0x5E8) << 8 | nv8(0x5E9)));
	if (kb(0xAC63) != 0 && kw(0xAC61) != 0) ksb(0xAC64, 1);           /* 0 이면 준비되지 않은 채로 남는다 */
}
void turn_init(void)
{
	ksb(0xAC64, 0);
	ksw(0xAC61, 0);
	ksb(0xAC63, 0);
	turn_read();
}
void turn_slot3(void)
{
	if (kb(0xAC64) == 0) turn_read();
	else if (kb(0xAC64) > 2) spas_bgnd(0x7C804Eu);
}
uint8_t turn_ready(void) { return kb(0xAC64) == 1 || kb(0xAC64) == 2; }

/* ------------------------------------------------------------ F4 */

#define WP_LAST 0x117Au    /* 앞 펄스 수 */
#define WP_STOP 0x117Cu    /* 멈춘 때의 펄스 수 */
#define WP_CNT  0x117Eu

/* 4B1 뒷바퀴 펄스 [2A6A](0–FB 에서 되돌아간다)가 사양(+342)번 넘게 그대로면 서 있다 → 2A61.
 * 다시 움직일 때는 앞으로 3 펄스까지는 봐준다 (넘침까지 셈한다) */
void wheel_stuck_step(void)
{
	uint16_t v = can_a633(), at;
	if (v > 0xFE) {
		spas_bgnd(0x7D1B5Bu);
		ksw(WP_LAST, 0);
		ksw(WP_STOP, 0);
		ksb(WP_CNT, 0);
		can_net.wheel_stuck = 0;
		return;
	}
	if (v == kw(WP_LAST)) {
		if (cfg_9abd() >= kb(WP_CNT)) ksb(WP_CNT, (uint8_t)(kb(WP_CNT) + 1u));
		else { can_net.wheel_stuck = 1; ksw(WP_STOP, v); }
	} else {
		at = kw(WP_STOP);
		int same = at > 0xFB ? v >= at || v < (uint16_t)(at - 0xFCu) : v >= at && v < (uint16_t)(at + 3u);
		if (!same) can_net.wheel_stuck = 0;
		ksb(WP_CNT, 0);
	}
	ksw(WP_LAST, v);
}

#define CD_ST   0x1176u    /* 1 켠 뒤 기다림 2 정함 */
#define CD_428  0x1177u    /* 1 = 기다리는 동안 428 을 열 번 넘게 받았다 */
#define CD_TMR  0x1178u
#define CD_STEP 0x117Fu    /* 0 견줌 1 바꾸는 중 2 끝 */
#define CD_RES  0x1180u
#define CODE    0x2A46u    /* 지금 사양 부호 3바이트. 셋째의 아래 2비트가 428 이 있는 차인가를 뜻한다 */

static uint8_t code_428(void) { return kb(CD_ST) != 2 ? 0 : kb(CD_428) == 1 ? 1 : 2; }       /* F4:ACA7 */
void code_step(void)
{
	uint8_t *c = km(CODE);
	if (kb(CD_ST) == 1) {
		if (kb(CD_TMR) < 0x32) { ksb(CD_TMR, (uint8_t)(kb(CD_TMR) + 1u)); return; }
		ksb(CD_ST, 2);
		ksb(CD_428, can_net.cnt428 > 0x0A);
		return;
	}
	if (kb(CD_ST) != 2) return;
	if (kb(CD_STEP) == 0) {
		if (cfg_code_now(c) != 0) return;
		if (code_428() == (c[2] & 3)) { ksb(CD_STEP, 2); return; }
		ksb(CD_RES, 0);
		c[2] = code_428();                                            /* 원본 그대로: 위 비트까지 지운다 */
		cfg_code_change(c, km(CD_RES));
		ksb(CD_STEP, 1);
	} else if (kb(CD_STEP) == 1) {
		cfg_code_change(c, km(CD_RES));
		if (kb(CD_RES) == 4) ksb(CD_STEP, 2);
	}
}
/* 켠 뒤 사양(+22A)번 기다렸다가 통신 DTC 를 보게 한다 */
void comm_dtc_wait(void)
{
	if (cfg_a2a1() > can_net.cfg_cnt) {
		ksb(CD_ST, 1);                                                /* F4:9BC1 */
		can_net.cfg_cnt++;
	} else {
		dem_mask_set(0x00010000u);
	}
}
