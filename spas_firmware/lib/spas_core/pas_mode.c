/* PAS 모드와 초음파 켜기 요청 (원본 F5:A639–B2D8, F9:8034–811C, F1:978D, E6:8003, E4:82A3–8CBE 8E3C–9067, E1:8000–82DC)
 *
 *   스위치(PE3)·기어·차속·센서 고장 → [2CD3] 갈 모드 → [2CD1] 지금 모드 → 요청 15C3(뒷줄)·15B8(앞줄), 경고 허가 2AB9
 *   모드 0 사양을 기다림, 1 꺼짐, 2 대기(후진 중에 껐거나 너무 빨라 꺼짐), 3 켜짐, 4 켜짐이지만 앞뒤 센서 모두 고장
 *   요청 값은 비트다: 01 꺼라 02 04 낮은 차례 08 켜라 10. 15AD·15AC 가 1 이면 새로 쓰고 0 이면 더한다 (E4:82BF)
 * 슬롯 1 에서 입력을 모으고(AB1A), 슬롯 2 에서 모드를 정하고(ACA3), 슬롯 3 에서 요청을 낸다(AF45).
 */
#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "diag_mem.h"
#include "hal.h"
#include "mod_ram.h"
#include "nv.h"
#include "nv_mem.h"
#include "pas.h"
#include "pas_mem.h"
#include "sched.h"
#include "spas_ext.h"
#include "us.h"
#include "us_mem.h"

#define NVA(o) ((uint16_t)(n16(NV_BASEP) + (o)))
#define has(v, m) (((v) & (m)) == (m))
#define ALL 0xFFFFFFFFu

static uint8_t one(void) { return 1; }        /* F4:A393 늘 1 */
static uint8_t two(void) { return 2; }        /* F4:A396 늘 2 */
static uint8_t sw_open(void) { return !hal_din(HAL_IN_PAS_SWITCH); }   /* PE3 = 1: 놓음 */

/* ------------------------------------------------------------ 허가 비트 (32비트, X:D)
 * b0 뒷줄 요청을 꺼도 된다 … 값의 뜻은 notes/pas_map.md. 원본은 네 값을 넘기지만 아래 둘째·셋째만 쓴다 */

uint32_t mask_make(uint16_t lo, uint16_t clr, uint16_t hi)
{
	uint16_t d = (uint16_t)(((lo & 0x01FFu) | 0x1E00u) & (uint16_t)~(clr & 0x1E00u));
	return (uint32_t)(hi & 0xFF00u) << 16 | d;
}
uint32_t mask_807b(void) { return pwr_allow() & pas_b127(); }
uint32_t mask_80a3(void) { return mask_807b() & pas_b152(); }
uint32_t mask_80da(void) { return mask_80a3() & park_978d(); }

uint32_t park_978d(void)
{
	uint8_t s = mod_ram.rAC5E[1];
	switch (s) {
	case 0: case 1: case 3: return ALL;
	case 2:
		return has(mask_80a3(), 0x02000840u) ? mask_make(0x1D7, 0, 0xFF00) : mask_make(0xFFFF, 0, 0xFF00);
	case 4: case 5: case 9: case 10:
		return mask_make(has(mask_80a3(), 0x02000840u) ? 0x1D7 : 0xFFFF, 0x0800, 0xFF00);
	case 7: {
		uint16_t d = 0x1FF;
		if ((dem_fault_mask() & 3) == 0) break;
		if (dem_fault_mask() & 2) d = (uint16_t)((d & 0xFE07u) | 0x20u);
		if (dem_fault_mask() & 1) d = (uint16_t)((d & 0xFFF8u) | 0x04u);
		return mask_make(d, 0x0800, 0xFF00);
	}
	case 8: case 11: case 12: break;
	default:                                  /* 6 도 원본 표가 BGND 자리를 가리킨다 */
		spas_bgnd(0x7C57B5u);
		return ALL;
	}
	return mask_make(0xFFFF, 0x0800, 0xFF00);
}

/* F1:8DCE  슬롯 2. 단계 0(다른 모듈이 모두 준비되기를 기다림)만 옮겼다: 기다리는 동안 부를 때마다 PAS 경고를 처음으로 되돌린다.
 * 그래서 이때는 거리 소리·안내 소리 시간이 이어지지 않는다. 단계 1 부터는 주차 모듈(대역)이 한다. */
void park_8dce(void)
{
	uint8_t *s = mod_ram.rAC5E;
	if (s[1] != 0) { f1_8dce(); return; }
	s[0] = 0;
	mod_ram.r2388[0] = 0;
	mod_ram.r238C[0] = 0;
	if (cfg_92d4() != 0) {
		warn_init();
		if (f7_b8b2() != 0) s[1] = 1;
	}
	warn_tmr(2, 0x64);
	if ((mask_80a3() & 0x02000800u) != 0x02000800u) {        /* 전원이나 PAS 가 주차를 막으면 도로 0 */
		s[1] = 0;
		mod_ram.rAC56[0] &= (uint8_t)~4u;
	}
	mod_ram.rAC48[0] = s[1];
}

/* ------------------------------------------------------------ 초음파 요청 (E4) */

uint8_t us_req_ok(uint8_t v) { return v == 1 || v == 2 || (v & 0xE7) == 0 || v == 4; }

uint8_t us_req_bit(uint8_t b, uint8_t old, uint8_t fresh)
{
	static const uint8_t bit[6] = { 0, 1, 2, 4, 8, 0x10 };
	uint8_t v = 0;
	if (b < 6) v = bit[b];
	else spas_bgnd(0x7902D5u);
	if (fresh != 0) return v;
	v |= old;
	if (us_req_ok(v)) return v;
	spas_bgnd(0x790306u);
	return old;
}

static void req_mask_clear(void)
{
	if (ub(0x15AB) == 0) return;
	sb(0x15AB, 0);
	sw(0x15B2, 0);
	sw(0x15B4, 0);
}
void us_req_rear(uint8_t b)
{
	sb(0x15C3, us_req_bit(b, ub(0x15C3), ub(0x15AD)));
	sb(0x15AD, 0);
	req_mask_clear();
}
void us_req_front(uint8_t b)
{
	sb(0x15B8, us_req_bit(b, ub(0x15B8), ub(0x15AC)));
	sb(0x15AC, 0);
	req_mask_clear();
}

/* 쓰지 않을 센서: ids 의 비트마다 15B2–15B5 의 2비트 칸에 3(k = 0) 이나 1(k = 1) */
void us_req_mask(uint16_t ids, uint8_t k)
{
	uint8_t c = k == 0 ? 3 : 1;
	uint32_t v = 0;
	if (k > 1) { spas_bgnd(0x790C48u); c = 0; ids = 0; }
	for (uint8_t i = 0; i < 16; i++) if (ids >> i & 1) v |= (uint32_t)c << (2u * i);
	if (ub(0x15AB) != 0) sb(0x15AB, 0);
	else v |= (uint32_t)uw(0x15B2) << 16 | uw(0x15B4);
	sw(0x15B4, (uint16_t)v);
	sw(0x15B2, (uint16_t)(v >> 16));
}

uint8_t us_kind_rear(void) { return ub(M_REAR) == 0x0A ? ub(0x26AD) : 0xFF; }
uint8_t us_kind_front(void) { return ub(M_FRONT) == 0x0A ? ub(0x2688) : 0xFF; }
uint16_t us_zone_cm(uint8_t i) { return uw((uint16_t)((i < 6 ? 0x26AFu : 0x267Eu) + 2u * i)); }

static void take(uint16_t *m, uint8_t i) { if (us_zone_cm(i) < *m) *m = us_zone_cm(i); }
uint16_t us_min_rear(void)
{
	uint16_t m = 0xFFFF;
	if (cfg_row_used(0)) { take(&m, 5); take(&m, 0); }
	if (cfg_row_used(1)) { take(&m, 4); take(&m, 1); }
	if (cfg_row_used(2)) { take(&m, 3); take(&m, 2); }
	return m;                                 /* cfg_row_used(3) 도 부르지만 결과를 쓰지 않는다 */
}
uint16_t us_min_front(void)
{
	uint16_t m = 0xFFFF;
	if (cfg_9758() == 0) return m;
	if (cfg_row_used(4)) { take(&m, 0xB); take(&m, 6); }
	if (cfg_row_used(5)) { take(&m, 0xA); take(&m, 7); }
	if (cfg_row_used(6)) { take(&m, 9); take(&m, 8); }
	return m;
}

/* ------------------------------------------------------------ 표시등 모양 (E1:8000–835x)
 * 표시등 i(0 PAS, 1 SPAS)마다 까닭이 겹치면 센 것이 이긴다: 4 시험(1384) > 3 켜짐(1386) > 2 부트(1388) > 1 고장(1382) > 0
 * 낼 모양 361D(i = 0) 361C(i = 1): 0 끔 1 켬 2–4 깜빡임. 실제 출력은 F9:B09B(아직 대역) */

#define L_TEST 0x1384u
#define L_ON   0x1386u
#define L_BOOT 0x1388u
#define L_BAD  0x1382u
#define LI(a, i) ((uint16_t)((a) + (i)))

uint8_t led_may(uint8_t w, uint8_t i)          /* E1:8000  까닭 w 가 지금 이기는가 */
{
	if (i > 1) return w;                      /* 원본은 B 를 그대로 돌려준다 */
	if (w > 4) { spas_bgnd(0x784018u); return 0; }
	if (w == 4) return 1;
	if (pb(LI(L_TEST, i)) != 0) return 0;
	if (w == 3) return 1;
	if (pb(LI(L_ON, i)) != 0) return 0;
	if (w == 2) return 1;
	if (pb(LI(L_BOOT, i)) != 0) return 0;
	if (w == 1) return 1;
	return (pb(LI(L_BAD, i)) & 0x0F) != 2 && pb(LI(L_BAD, i)) >> 4 != 2;
}

void led_8139(uint8_t w, uint8_t i, uint8_t v)
{
	if (led_may(w, i) == 0) return;
	if (v > 4) { spas_bgnd(0x784159u); v = 0; }
	if (i == 0) psb(0x361D, v);
	else if (i == 1) psb(0x361C, v);
	else spas_bgnd(0x784176u);
}

void led_8089(uint8_t i)                       /* 이긴 까닭의 모양을 다시 낸다 */
{
	if (led_may(0, i)) { led_8139(0, i, 0); return; }
	if (led_may(1, i)) { led_8139(1, i, 1); return; }
	if (led_may(2, i)) { led_8139(2, i, pb(LI(L_BOOT, i))); return; }
	if (led_may(3, i)) led_8139(3, i, pb(LI(L_ON, i)));
}

uint8_t led_80fa(uint8_t i)
{
	uint8_t v = 0;
	if (i == 0) v = pb(0x361D);
	else if (i == 1) v = pb(0x361C);
	else spas_bgnd(0x784104u);
	if (v > 4) { spas_bgnd(0x784122u); v = 0; }
	return v;
}

/* F9:AD47 표시등 구동부 처음 값. 포트(PTP b7 b6)를 끄는 것은 HAL 의 처음 상태가 대신한다 */
static void lamp_init(void)
{
	psb(0x361B, 0);
	psb(0x133C, 0);
	psb(0x3612, 0x32);
	psb(0x361D, 0);
	pset(0x3616, 0xFF);
	psb(0x3613, 0);
	psb(0x361C, 0);
	pset(0x361A, 0xFF);
	psb(0x3617, 0);
	psb(0x3611, 0);
}

void led_init(void)
{
	lamp_init();
	for (uint16_t a = L_BAD; a <= 0x1389; a++) psb(a, 0);
}

/* 이벤트 34(PAS)·37(SPAS) 표시등 고장이면 까닭 1 을 켠다. 지우고 켜는 비트: 1382 b0 정상, b1 고장 */
void led_step(void)
{
	f9_b09b();
	for (uint8_t i = 0; i < 2; i++) {
		pclr(LI(L_BAD, i), 0x0F);
		if (dem_state(i ? 0x37 : 0x34) == 2) {
			pset(LI(L_BAD, i), 2);
			led_8139(1, i, 1);
		} else {
			pset(LI(L_BAD, i), 1);
			if (pb(LI(L_BAD, i)) >> 4 != 2) led_8089(i);
		}
	}
}

void led_8214(uint8_t i)
{
	if (i > 1) return;
	psb(LI(L_ON, i), 1);
	led_8139(3, i, 1);
}
void led_8251(uint8_t i, uint8_t v)
{
	if (i > 1) return;
	psb(LI(L_ON, i), v);
	led_8139(3, i, v);
	if (pb(LI(L_ON, i)) == 0) led_8089(i);
}
void led_8230(uint8_t i) { led_8251(i, 0); }
void led_827c(uint8_t i)                       /* 켜고 끄기 바꿈 */
{
	if (i > 1) return;
	uint8_t v = pb(LI(L_ON, i));
	if (v <= 1) led_8251(i, v == 0);
}
uint8_t led_82c7(uint8_t i)
{
	return i > 1 ? 0 : pb(LI(L_ON, i));       /* 1388 도 보지만 어느 쪽이든 0 이다 */
}
void e1_82de(uint8_t i)                        /* E1:82DE */
{
	if (i > 1) return;
	psb(LI(L_BOOT, i), 4);
	led_8139(2, i, 4);
}
void e1_82fa(uint8_t i)                        /* E1:82FA */
{
	if (i > 1) return;
	psb(LI(L_BOOT, i), 0);
	led_8139(2, i, 0);
	led_8089(i);
}

/* ------------------------------------------------------------ PAS 모드의 작은 함수 (F5:A639–A842) */

void pas_a639(void)                            /* 후진 거르기: 들어갈 때만 기다린다 */
{
	uint8_t r = can_a289();
	psb(0x2CE0, r);
	psb(0x2CDD, pb(P_REV));
	if (r != 0) {
		if (cfg_a266() > pb(0x2CE1)) { psb(0x2CE1, (uint8_t)(pb(0x2CE1) + 1u)); return; }
		psb(P_REV, pb(0x2CE0));
	} else {
		psb(P_REV, 0);
	}
	psb(0x2CE1, 0);
}

void pas_a664(void)                            /* 기어 6(N) 거르기 → 2CDB. 자동변속기 사양만 */
{
	uint8_t g = can_a365();
	psb(0x2CDC, 0);
	if (cfg_9775() == 1 && g == 6) psb(0x2CDC, 1);
	if (pb(0x2CDC) != 0) {
		if (cfg_a266() > pb(0x2CDA)) { psb(0x2CDA, (uint8_t)(pb(0x2CDA) + 1u)); return; }
		psb(0x2CDB, pb(0x2CDC));
	} else {
		psb(0x2CDB, 0);
	}
	psb(0x2CDA, 0);
}

void pas_a6a5(uint16_t v)
{
	if (v != m16(P_BOOT) && pb(0x2CC6) == 0) w16(P_BOOT, v);
}
uint8_t pas_a6b7(void) { return pb(P_MODE) == 3; }
void pas_a6ca(void)
{
	psb(P_WARN, 0);
	if (pb(0x2CD7) == 0) return;
	psb(0x2CD7, 0);
	warn_bfa5(0);
}
void pas_a6db(void) { psb(P_WARN, 1); psb(0x2CD7, 1); }
void pas_a6e4(void) { dem_report(0x40, (uint8_t)((sched_mark[0] & 2) != 0)); }
void pas_a6f8(void) { dem_report(0x45, (uint8_t)((pb(P_F4) & 4) != 0)); }

/* [2CC9] 시간을 정하고 도는 동안 350A b0 을 켠다. 원본 갈래를 그대로 두었다: cfg_9758 이 늘 1 이라 쓰지 않는 길이 있다 */
void pas_a70c(void)
{
	if (cfg_a049() != 0 && has(mask_807b(), 0x01001636u)) {
		uint8_t k = cfg_9758();
		if (pb(0x2CC7) != 0) { psw(0x2CC9, 0); psb(0x2CC7, 0); }
		int set = 0;
		if (pas_a6b7() != 0) {
			if (st_83fc() != 0) {
				if (pb(0x11A0) == 0) psw(0x2CC9, 0);
			} else if (k != 0) {
				psw(0x2CC9, 1);
			} else if ((pb(P_F4) & 2) == 0 || pb(0x11A0) != 0) {
				set = 1;
			} else {
				psw(0x2CC9, 0);
			}
		} else if (k == 0 && (pb(P_F4) & 2) != 0 && pb(0x11A0) == 0) {
			psw(0x2CC9, 0);
		}
		if (set) { uint16_t t = cfg_aad0(); psw(0x2CC9, t ? t : 1); }
		if (pb(0x2CC8) != 0) {
			uint16_t t = cfg_aaeb();
			psb(0x11A0, 1);
			psw(0x2CC9, t ? t : 1);
		}
	} else {
		psb(0x2CC7, 0);
		psw(0x2CC9, 0);
	}
	if (pw(0x2CC9) != 0) {
		st_83ba(0);
		psw(0x2CC9, (uint16_t)(pw(0x2CC9) - 1u));
	} else {
		st_83cd(0);
		psb(0x11A0, 0);
	}
}

/* 켜고 끈 상태를 NV +63F 에 남긴다: 1 켬, 2 끔 */
void pas_a7f8(uint8_t v) { psb(0x2CBF, v); psb(0x2CC0, 0); }
void pas_a7ff(void) { if (pb(0x2CC0) == 0) psb(0x2CC0, nv_write(pm(0x2CBF), NVA(0x63F), 1)); }
void pas_a7ba(uint8_t v)
{
	uint8_t old;
	if (nv_read(NVA(0x63F), &old, 1) != 1) return;
	uint8_t want = v == 0 || (v & 2) ? 1 : 2;
	if (want == old) return;
	pas_a7f8(want);
	pas_a7ff();
}
uint8_t pas_a81b(void)
{
	uint8_t v;
	return nv_read(NVA(0x63F), &v, 1) == 1 && v == 1 ? 1 : 2;
}

/* ------------------------------------------------------------ 처음 값과 주기 작업 */

void pas_init(void)                            /* F5:A843 */
{
	psb(P_WANT, 0);
	psb(P_LAST, 0);
	psb(P_MODE, 0);
	psb(P_PREV, 0);
	psb(P_F4, 0);
	psb(P_F3, 0);
	psb(P_F2, 0);
	pas_a6e4();
	for (uint16_t a = 0x2CD7; a <= 0x2CE1; a++) psb(a, 0);
	psb(0x2CC6, 0);
	psb(0x2CCC, 0);
	psb(0x2CCD, 0);
	psw(0x2CC3, m16(P_BOOT));
	psb(0x2CC5, 0);
	psb(0x2CC2, 0);
	dem_mask_clear(0x00020000u);
	psb(0x2CBE, 0);
	psb(0x2CD4, 2);
	psw(0x2CC9, 0);
	psb(0x2CC8, 0);
	psb(0x2CC7, 0);
	psb(P_KEY, 0);
	psb(P_SW, 0x80);
	psb(P_NVST, 0);
	psb(0x2CCB, 0);
	psb(0x2CC0, 1);
	psb(0x2CC1, 0);
	psb(0x2CBD, 0);
	psb(0x2CBC, 0);
}

/* 틱마다: 전원 상태를 옮기고 스위치를 거른다(8번 이어 다르면 바뀐 것) */
void pas_common(void)
{
	uint8_t pwr = pwr_815a(), v = pwr_8156();
	if (pb(0x2CC2) != 0) {
		psb(P_PWR, pwr);
	} else {
		psb(P_PWR, 0);
		v = 0;
		psb(0x2CC2, (uint8_t)(pb(0x2CC2) + 1u));
	}
	psb(0x2CCD, one());
	int off = 0;
	if (pb(0x2CCD) == 0) {
		psw(0x2CC3, 0xA4C2);
		off = 1;
	} else {
		uint8_t lim = cfg_a2e8(), k = two();
		if (v < lim && k == 1) {              /* two() 가 늘 2 라 오지 않는다 */
			if (cfg_a2fe() > pb(0x2CC5)) {
				psb(0x2CC5, (uint8_t)(pb(0x2CC5) + 1u));
			} else if (pb(0x2CC6) != 0) {
				psb(0x2CC5, (uint8_t)(pb(0x2CC5) + 1u));
			} else {
				psw(0x2CC3, m16(P_BOOT));
				off = 1;
			}
		} else {
			psb(0x2CC5, 0);
			uint8_t was = pb(0x2CC6);
			psb(0x2CC6, 0);
			if (was != 0) pas_a6a5(pw(0x2CC3));
		}
	}
	if (off) {
		pas_a6a5(0xA4C2);
		psb(0x2CC6, 1);
	}
	if (pb(P_PWR) != 0) {
		uint8_t s = sw_open();
		if (s == (pb(P_SW) >> 7)) {
			pclr(P_SW, 0x0F);
		} else {
			psb(P_SW, (uint8_t)(pb(P_SW) + 1u));
			if (pb(P_SW) & 8) {
				psb(P_SW, (uint8_t)(pb(P_SW) ^ 0x88u));
				pset(P_SW, pb(P_SW) & 0x80 ? 0x40 : 0x20);
			}
		}
	}
	if (pb(P_PWR) != 2) {
		dem_mask_clear(0x00020000u);
		psb(0x2CBE, 0);
	}
}

/* 켜져 있던 시간 2CBD, 꺼져 있던 시간 2CBC (사양 값까지만 센다) */
void pas_slot4(void)
{
	if (pb(P_PWR) != pb(0x2CD4)) psb(0x2CD4, pb(P_PWR));
	pas_a70c();
	pas_a7ff();
	uint8_t s = pas_b1e5();
	if (s == 1) {
		if (cfg_92d4() != 0 && cfg_a176() > pb(0x2CBD)) psb(0x2CBD, (uint8_t)(pb(0x2CBD) + 1u));
		psb(0x2CBC, 0);
	} else if (s == 0) {
		if (cfg_92d4() != 0 && cfg_a185() > pb(0x2CBC)) psb(0x2CBC, (uint8_t)(pb(0x2CBC) + 1u));
		psb(0x2CBD, 0);
	} else if (s == 2) {
		if (cfg_92d4() != 0) {
			psb(0x2CBD, cfg_a176());
			psb(0x2CBC, cfg_a185());
		}
	} else {
		spas_bgnd(0x7D6A21u);
	}
}

/* 켠 횟수 [2CCF](NV +1FB)를 한 번 올리고, NV 블록 상태를 이벤트 42 로 보고한다 */
void pas_slot13(void)
{
	if (cfg_a2b7() > pb(0x2CBE)) psb(0x2CBE, (uint8_t)(pb(0x2CBE) + 1u));
	else dem_mask_set(0x00020000u);
	switch (pb(P_NVST)) {
	case 0:
		if (nv_read(NVA(0x1FB), pm(P_NVCNT), 1) == 0) break;
		psb(P_NVST, 1);
		if (pb(P_NVCNT) == 0xFF) psb(P_NVCNT, 0);
		if (cfg_fmt_req[0] != 0) {            /* E7:80BE → E7:8000 */
			psb(0x2CBA, 0);
		} else if (pb(0x2CC1) != 0) {         /* 리셋으로 다시 켜졌으면 세지 않는다 */
			psb(0x2CC1, 0);
			psb(0x2CBA, 0);
		} else {
			psb(0x2CBA, 1);
		}
		break;
	case 1:
		if (pb(P_NVCNT) < 0xFE && pb(0x2CBA) != 0) {
			psb(P_NVCNT, (uint8_t)(pb(P_NVCNT) + 1u));
			if (nv_write(pm(P_NVCNT), NVA(0x1FB), 1) == 0) { psb(P_NVCNT, (uint8_t)(pb(P_NVCNT) - 1u)); break; }
		}
		psb(P_NVST, 2);
		break;
	case 2: break;
	default: spas_bgnd(0x7D6A4Au); break;
	}
	pas_a639();
	pas_a664();
	pas_a6f8();
	uint8_t bad = 0, known = 1;
	for (uint8_t b = 0; b < 6; b++) {
		switch (nv_block_state(b)) {
		case 0: break;
		case 1: case 5: bad = 1; break;
		case 2: case 3: case 4: known = 0; break;
		default: spas_bgnd(0x7D6AF1u); known = 0; break;
		}
	}
	if (known) dem_report(0x42, bad);
}

/* F5:AB1A 슬롯 1: 입력을 2CE2–2CE4 비트로 */
void pas_inputs(void)
{
	uint32_t m = dem_fault_mask();
	pclr(P_F4, 8);
	if (cfg_98d4() != 0 && (m & 0x8000u) == 0) m = 0;
	psb(P_FAULT, has(m, 0x01001000u));

	uint8_t gear = can_a365(), at = cfg_9775();
	uint16_t kmh = can_a2c8();
	uint8_t slow = cfg_a0cc() >= kmh;
	int mute;
	if (pb(P_REV) == 0) mute = (gear == 0 && at == 1) || !slow || pb(0x2CE0) == 1;
	else mute = !slow;
	if (mute) pset(P_F3, 4);
	else pclr(P_F3, 4);

	cfg_9440(can_a4a4());
	if (pb(P_REV) == 0) {
		pclr(P_F4, 1);
		st_840c();
	} else {
		pset(P_F4, 1);
	}
	if (pb(0x2CE0) != pb(0x2CDF)) {
		if (pb(0x2CDF) == 1) { pclr(P_F3, 1); pset(P_F3, 2); }
		else { pclr(P_F3, 2); pset(P_F3, 1); }
		psb(0x2CDF, pb(0x2CE0));
	} else {
		pclr(P_F3, 3);
	}
	if (cfg_9a16() >= can_a2c8()) pclr(P_F2, 1);
	else pset(P_F2, 1);

	uint8_t f = cfg_9779();
	pclr(P_F3, 0x80);
	if (can_a2a6() == 1 && f != 0) {
		pset(P_F4, 2);
	} else {
		if (pb(P_F4) & 2) pset(P_F3, 0x80);
		pclr(P_F4, 2);
	}
	kmh = can_a2c8();
	if (cfg_a0cc() >= kmh) pset(P_F3, 0x20);
	else pclr(P_F3, 0x20);

	pset(P_F4, 0x80);
	int down = 0;
	if (pb(P_PWR) != 0) {
		if (pb(P_SW) & 0x20) { pset(P_F4, 0x18); pclr(P_SW, 0x60); }
		if (pb(P_SW) & 0x40) { pclr(P_F4, 0x10); pclr(P_SW, 0x60); }
		down = !sw_open();
	}
	if (down) pset(P_F4, 4);
	else pclr(P_F4, 4);

	if (pb(0x2CCB) == 1) { psb(0x2CBB, pb(P_WANT)); psb(0x2CCB, 2); }
	else if (pb(0x2CCB) == 3) { psb(P_WANT, pb(0x2CBB)); psb(0x2CCB, 0); }
}

/* ------------------------------------------------------------ 모드 정하기 (F5:ACA3 슬롯 2) */

static int test_on(void) { return pb(0x2CCB) == 2; }     /* 시험 중: 리셋 표시와 조건을 건너뛴다 */
static void mark(uint16_t v) { if (!test_on()) pas_a6a5(v); }
static int off_long(void) { return cfg_a185() <= pb(0x2CBC); }
static int on_long(void) { return cfg_a176() <= pb(0x2CBD); }

static void want_start(void)
{
	if (cfg_92d4() == 0) return;
	if (pb(P_F4) & 0x40) {
		pclr(P_F4, 0x40);
		st_8408();
		psb(0x2CCC, 0);
		if (m16(P_BOOT) == 0x281E) { psb(P_KEY, 1); mark(0x281E); }
		else { psb(P_KEY, 2); mark(0x82E1); }
		psb(P_WANT, 3);
		return;
	}
	if (m16(P_BOOT) == 0xA6C8 || pw(0x2CC3) == 0xA6C8) {
		psb(P_WANT, 2);
		psb(P_REV, 1);
		pset(P_F4, 1);
	} else {
		psb(P_WANT, 1);
	}
	if (pas_a81b() == 1) psb(P_WANT, 3);
}

static void want_off(void)
{
	pas_a7ba(8);
	mark(0xA4C2);
	psb(P_KEY, 0);
	if (pb(P_F2) & 1) return;
	if ((pb(P_F4) & 1) || test_on()) {
		if (!off_long()) return;
		psb(P_WANT, 3);
		psb(P_KEY, 1);
		mark(0x281E);
		return;
	}
	if ((pb(P_F4) & 0x80) == 0) return;
	if ((pb(P_F4) & 8) == 0 && (pb(P_F3) & 0x10) == 0) return;
	if (!off_long()) return;
	psb(P_WANT, 3);
	psb(P_KEY, 2);
	mark(0x82E1);
	psb(0x2CCC, 0);
	if (pb(P_F3) & 0x10) pclr(P_F3, 0x10);
}

static void want_wait(void)
{
	pas_a7ff();
	mark(0xA6C8);
	psb(P_KEY, 0);
	if ((pb(P_F4) & 1) == 0) psb(P_WANT, 1);
	if (pb(P_F2) & 1) return;
	if ((pb(P_F4) & 8) == 0 && !test_on()) return;
	if (!off_long()) return;
	psb(P_KEY, 2);
	mark(0x82E1);
	psb(0x2CCC, 0);
	psb(P_WANT, 3);
}

static void want_on(void)
{
	if (pb(P_F3) & 0x40) {
		uint8_t v = 0, f = pb(P_F4);
		if (f & 0x10) v |= 2;
		if (f & 0x01) v |= 1;
		if (f & 0x20) v |= 4;
		pas_a7ba(v);
	}
	pclr(P_F3, 0x10);
	if (!test_on()) {
		pas_a6a5(pb(P_KEY) == 1 ? 0x281E : 0x82E1);
		if (pb(P_F2) & 1) {
			if (on_long()) { pas_a7ba(8); psb(P_WANT, 2); }
		} else if ((pb(P_F4) & 8) && on_long()) {
			psb(P_WANT, pb(P_F4) & 1 ? 2 : 1);
			psb(P_KEY, 0);
			st_841e(3);
		}
		if ((pb(P_F4) & 0x81) == 0 && on_long()) {
			psb(P_WANT, 1);
			psb(P_KEY, 0);
			st_841e(2);
		}
	}
	if (pb(P_WANT) != 3) pclr(P_F4, 0x20);
}

void pas_step(void)
{
	if (has(mask_807b(), 0x01001636u)) {
		switch (pb(P_WANT)) {
		case 0: want_start(); break;
		case 1: want_off(); break;
		case 2: want_wait(); break;
		case 3: want_on(); break;
		default: spas_bgnd(0x7D6CD2u); break;
		}
		psb(P_PREV, pb(P_MODE));
		if (pb(P_FAULT) != 0 && pb(P_WANT) == 3) {
			psb(P_MODE, 4);
			mark(pb(P_KEY) == 1 ? 0x281E : 0x82E1);
			st_841e(7);
		} else {
			psb(P_MODE, pb(P_WANT));
		}
	}
	if (pb(P_LAST) != pb(P_WANT)) pset(P_F3, 0x40);
	else pclr(P_F3, 0x40);
	psb(P_LAST, pb(P_WANT));
}

/* ------------------------------------------------------------ 요청 내기 (F5:AF45 슬롯 3) */

static void near_put(uint8_t rear, uint8_t front) { st_8426(front, 0, 1); st_8426(rear, 0, 0); }

static void act_on(void)
{
	if (pb(P_PREV) != 3) {
		led_8230(0);
		if (pb(0x2CCC) != 0 && cfg_a02d() != 0) { warn_bf99(); psb(0x2CCC, 0); }
		psb(0x2CDD, pb(P_REV));
	} else if (pb(0x2CDD) != pb(P_REV)) {
		if (pb(P_REV) != 0 && cfg_a02d() != 0) { psb(0x2CCC, 1); warn_bf99(); psb(0x2CCC, 0); }
		psb(0x2CDD, pb(P_REV));
	}
	led_8214(0);
	if (pb(P_F3) & 0x20) {
		us_req_rear(pb(P_F4) & 2 ? 1 : 4);
		us_req_front(4);
	}
	us_req_mask(0xC0F0, 0);
	if (pb(P_F3) & 4) {
		us_dist_copy(3);
		us_dist_copy(1);
		pas_a6ca();
	} else {
		if (pb(P_F3) & 1) { us_dist_copy(3); us_dist_copy(1); }
		else if (pb(P_F3) & 2) { us_dist_copy(1); us_dist_copy(3); }
		pas_a6db();
	}
	st_8400(0);
	st_841e(0);
	st_840c();
	uint8_t r = us_kind_rear();
	r = st_84ba(us_min_rear(), r);
	uint8_t f = us_kind_front();
	f = st_84ba(us_min_front(), f);
	near_put(r, f);
}

static void act_fault(void)
{
	pas_a6ca();
	int say;
	if (pb(P_PREV) != 4 && (st_8412() != 0 || (pb(P_F4) & 8) || (pb(P_F3) & 0x10))) say = 1;
	else say = st_8412() != 0 && (pb(P_F4) & 1);
	if (say) { warn_bf9f(); st_8408(); }
	us_req_rear(3);
	us_req_front(3);
	st_8400(1);
	led_8251(0, 2);
	st_8426(0, 0, 0);
	st_8426(0, 0, 1);
}

void pas_act(void)
{
	if (!has(mask_807b(), 0x01001636u)) {
		st_8426(0, 0, 0);
		st_8426(0, 0, 1);
		return;
	}
	switch (pb(P_MODE)) {
	case 1: case 2:
		psb(0x2CCC, 1);
		/* fall through */
	case 0:
		pas_a6ca();
		st_8426(0, 0, 0);
		st_8426(0, 0, 1);
		break;
	case 3: act_on(); break;
	case 4: act_fault(); break;
	default: spas_bgnd(0x7D6F73u); break;
	}
	st_8416(pb(P_MODE) == 4 ? 7 : pb(P_KEY));
	st_83f8((pb(P_F3) & 4) && pas_a6b7() != 0 && pb(0x2CC8) == 0);
	if (pb(P_WARN) != 0) warn_bfa5(1);
	else if (pb(P_MODE) == 3) warn_bfa5(0);
}

/* ------------------------------------------------------------ 다른 모듈이 보는 것 (F5:B127–B2D8) */

uint32_t pas_b127(void) { return pb(0x2CCB) == 2 ? mask_make(0x1FF, 0, 0x0100) : ALL; }
uint32_t pas_b152(void)
{
	if (!has(mask_807b(), 0x01001636u)) return ALL;
	if (pb(P_MODE) == 3) return mask_make(pb(P_F3) & 0x20 ? 0x52 : 0xFFFF, 0x1600, 0xFF00);
	if (pb(P_MODE) == 4) return mask_make(0x24, 0x1600, 0xFF00);
	return ALL;
}
void pas_b1bd(void)                            /* 주차가 PAS 를 끈다 */
{
	if (pb(P_F4) & 1) return;
	if (pb(P_MODE) == 3) st_841e(4);
	psb(P_WANT, 1);
	psb(P_MODE, 1);
}
void pas_b1d8(void) { pset(P_F3, 0x10); pset(P_F4, 0x20); }      /* 주차가 PAS 를 켠다 */
uint8_t pas_b1e1(void) { return pb(P_MODE); }
uint8_t pas_b1e5(void)
{
	uint8_t m = pb(P_MODE);
	if (m < 3) return pb(P_FAULT) != 0 ? 2 : 0;
	return m == 3 ? 1 : 2;
}
uint8_t pas_b20f(void) { uint8_t m = pb(P_MODE); return m < 3 ? 0 : m == 3 ? 1 : 2; }
void pas_b231(void) { psb(0x2CC1, 1); }
uint8_t pas_b237(void) { return (pb(P_F4) & 4) != 0; }
void pas_b241(uint8_t v)                       /* 시험 상태 2CCB. 부르는 곳이 없다 */
{
	uint8_t n;
	switch (pb(0x2CCB)) {
	case 0: if (v == 0) return; n = 1; break;
	case 1: if (v != 0) return; n = 0; break;
	case 2: if (v != 0) return; n = 3; break;
	case 3: if (v == 0) return; n = 2; break;
	default: psb(0x2CCB, 3); spas_bgnd(0x7D7255u); return;
	}
	psb(0x2CCB, n);
}
void pas_b27e(void) { psb(0x2CC8, 1); }
void pas_b284(void) { psb(0x2CC8, 0); }
uint8_t pas_b288(void) { return pb(P_REV); }
uint8_t pas_b28c(void) { return pb(0x2CDB); }

static uint8_t ram_try(uint16_t v)
{
	w16(0x100A, v);
	w16(0x100C, v);
	return m16(0x100A) != v || m16(0x100C) != v;
}
void pas_b290(void)
{
	uint8_t bad = ram_try(0x5555);
	bad |= ram_try(0xAAAA);
	dem_report(0x40, bad);
}

/* ------------------------------------------------------------ E6:8003 슬롯 3: 허가된 것을 모두 끈다 */

void pas_e6(void)
{
	uint32_t m = mask_80da();
	if (m & 0x0001) us_req_rear(1);
	if (m & 0x0008) us_req_front(1);
	if (m & 0x0200) f3_8bf5(0xFF, 0xFF);
	if (m & 0x0400) led_8230(0);
	if (m & 0x0800) led_8230(1);
	if (m & 0x1000) { st_8416(0); st_83f8(0); }
}
