/* 주차 모드 상태 기계 (원본 F1:80B9–9D9D). 지도는 notes/spas_sm_map.md
 *
 *   슬롯 1 park_inputs(F1:882E): 스위치·기어·차속·고장을 AC55–AC5B 의 비트로 모은다
 *   슬롯 2 park_8dce(F1:8DCE):   모드 [AC5F] 를 정한다
 *   슬롯 3 park_act(F1:9587):    모드에 맞는 부탁(탐지·초음파·표시등·조향)을 내고 화면 값을 넘긴다
 *
 *   모드 0 다른 모듈을 기다림, 1 쉼, 2 찾기 준비(찾기 차속 안), 3 준비(PAS 차속까지), 4 찾는 중, 5 찾는 중(후진), 7 고장,
 *   8 찾기 켬이지만 너무 빠름, 9 찾기 켬이지만 조금 빠름, 0B 조향(단계 0 시작 1 조향 2 끝 처리)
 */
#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "geo.h"
#include "park.h"
#include "park_mem.h"
#include "pas.h"
#include "spas_ext.h"
#include "us.h"

#define has(v, m) (((v) & (m)) == (m))
#define F55 kb(K_F55)
#define F56 kb(K_F56)
#define F58 kb(K_F58)
#define F59 kb(K_F59)
#define F5A kb(K_F5A)
#define F5B kb(K_F5B)
#define MODE kb(K_MODE)

static void say(uint8_t n) { ksb(O_SAY, n); }
static void go(uint8_t m) { ksb(K_MODE, m); }
static void unpress(void) { ksb(K_PRESS, 0); }                       /* F1:81EC */
static void hush(void) { ksb(K_SAY, 0); say(0); warn_bae7(); }       /* F1:81DF */
static void near_on(void) { kset(K_F56, 4); }                        /* F1:9C37 */
static void near_off(void) { kclr(K_F56, 4); }                       /* F1:9C42 */

/* F1:80B9 탐지 모듈에 내는 부탁 n. 0 과 0C 이상은 모두 지운다 */
void park_det(uint8_t n)
{
	static const uint8_t k[] = { 2, 3, 4, 6, 5, 7, 9, 8 };           /* 4–0B → E2:8619 의 인자 */
	switch (n) {
	case 1: f8_b8c1(); break;
	case 2: e2_87a3(); break;
	case 3: e2_87ae(); break;
	default:
		if (n >= 4 && n < 0x0C) e2_8619(k[n - 4]);
		else e2_85dd();
		break;
	}
}

/* F1:8110 평행의 목표 점, 8137 직각의 목표 점 (탐지 모듈의 결과 줄에서). which 는 쪽 */
void park_goal_in(uint8_t which, int16_t p[4])
{
	if (which == 1) goal_b76d(p);
	else if (which == 0) goal_b78c(p);
	else p[0] = p[1] = p[2] = p[3] = 0;
}
void park_goal_out(uint8_t which, int16_t p[4])
{
	if (which == 1) goal_b7ab(f7_af3f(1), p);
	else if (which == 0) goal_b7d7(f7_af3f(0), p);
	else p[0] = p[1] = p[2] = p[3] = 0;
}

/* F1:8174 방향지시등: 1 2 켜진 쪽, 0 없음 */
uint8_t park_turn(void) { return can_a2aa() ? 1 : can_a2ae() ? 2 : 0; }

/* F1:8192·81A3 초음파 구역 표를 바꿔 끼운다 ([134A] = 1 조향 끝 무렵에 쓰는 표) */
static void zones(uint8_t v)
{
	cfg_9ee1(v);
	us_spec_read();                                                   /* E4:8CBF */
	us_zone_rear_init();
	us_zone_front_init();
}
void park_8192(void) { if (cfg_9bf4() != 0) zones(0); }
void park_81a3(void) { zones(1); }

/* F1:81AE 앞줄 초음파를 쓴다고 부탁 (멈춘 지 오래면 두 센서는 뺀다) */
void park_81ae(void)
{
	if (f7_bcc9()) {
		us_req_front(5);
		us_req_mask(0xC000, 1);
	} else if (mask_80a3() & 0x40) {
		us_req_front(5);
	}
}

/* F1:81F2 찾는 쪽 [AC5A] b4. 운전석 쪽 [1370] 에 따라 처음 값과 방향지시등의 뜻이 뒤집힌다 */
void park_side(void)
{
	if (cfg_92d4() == 0) return;
	uint8_t latch = cfg_9b16();                                       /* 0 켜져 있는 동안만, 아니면 바뀔 때마다 */
	int rhd = cfg_9771() != 0;
	uint8_t a = rhd ? 1 : 2, b = rhd ? 2 : 1;                         /* a: 처음과 반대쪽으로 */
	if (latch == 0) {
		kput(K_F5A, 0x10, !rhd);
		kclr(K_F57, 1);
		kclr(K_F57, 2);
		if (park_turn() == a) { kput(K_F5A, 0x10, rhd); kset(K_F57, 1); }
		if (park_turn() == b) kset(K_F57, 2);
		return;
	}
	uint8_t l = park_turn() == a, r = park_turn() == b;
	if (kb(K_TURNL) == 0 && l) kput(K_F5A, 0x10, rhd);
	if (kb(K_TURNR) == 0 && r) kput(K_F5A, 0x10, !rhd);
	ksb(K_TURNL, l);
	ksb(K_TURNR, r);
}

/* F1:8339 화면 부호 */
void park_screen(void)
{
	uint8_t m = MODE;
	if (m == 0x0B) m = kb(K_STAGE) == 0 ? 0x19 : kb(K_STAGE) == 1 ? 0x1A : 0x1B;
	else if (m == 0x0C) m = kb(K_STAGEC) == 0 ? 0x1D : kb(K_STAGEC) == 1 ? 0x1E : 0x1F;
	ksb(K_SCREEN, m);
}

/* ------------------------------------------------------------ F1:8377 켤 수 없는 까닭과 멈춘 까닭 */

/* 켤 수 없음. 조향 중(AC5A b3)과 아닐 때 하는 말이 다르다 */
static void deny(uint8_t bits, uint8_t steering, uint8_t idle)
{
	kset(K_F58, bits);
	ksb(K_SAY, F5A & 8 ? steering : idle);
}
/* 조향이 안 잡히면 다시 시작하기를 센다: 횟수가 사양(+347)을 넘으면 그만둔다 */
static void retry(void)
{
	if ((F59 & 0x40) == 0) {
		ksb(K_TRYT, 0);
		ksb(K_TRY, 1);
		return;
	}
	kset(K_F58, 0x80);
	if (kb(K_TRY) > 0x0A) ksb(K_TRY, 0x0A);
	if (10 * kb(K_TRY) + 1 <= kb(K_TRYT)) {
		ksb(K_TRY, (uint8_t)(kb(K_TRY) + 1u));
		if (cfg_9b28() < kb(K_TRY)) {
			kclr(K_F59, 0x40);
			if (f4_9e85() == 0) { kclr(K_F58, 0x80); ksb(K_WHY, 0x0B); }
		} else if (f4_9e85() == 1) {
			kclr(K_F59, 0x40);
		}
	}
	ksb(K_TRYT, (uint8_t)(kb(K_TRYT) + 1u));
}
/* 조향을 멈춘 까닭 [BB77] → 말 번호와 까닭 번호 */
static void stopped(uint8_t why)
{
	uint8_t s, w;
	switch (why) {
	case 1:  s = 0x16; w = 0x11; ksb(K_SAY, s); kset(K_F55, 1); break;
	case 2:  s = 0x11; w = 0x12; ksb(K_SAY, s); kset(K_F55, 1); break;
	case 3:  s = 0x17; w = 0x13; break;
	case 5:  s = F58 & 0x20 ? 0x15 : 0x14; w = 0x14; break;          /* b5 는 앞에서 지워 늘 0 */
	case 6:  s = 0x15; w = 0x0F; break;
	case 7:  s = 0x11; w = 0x0D; break;
	case 8:  s = F5A & 8 ? 0x18 : 9; w = 0x10; break;
	case 9:  s = 0x18; w = 0x0E; break;
	case 10: s = 0x14; w = 0x0C; break;
	case 11: s = 0x16; w = 0x15; break;
	default: s = F5A & 8 ? 0x18 : 9; w = 8; break;
	}
	ksb(K_SAY, s);
	ksb(K_WHY, w);
}
void park_deny(void)
{
	retry();
	uint8_t det_ok = f6_a8fe() != 0;
	uint32_t m = dem_fault_mask();
	if (cfg_98d4() != 0 && (m & 0x8000u) == 0) m = 0;
	kclr(K_F5A, 0x20);
	if (m & 0x1000u) {                                                /* 고장: 모드 7 로 */
		if (m & 0x2000u) {
			unpress();
			ksb(K_LAMP, 1);
			ksb(K_SAY, F5A & 8 ? 0x18 : 9);
		} else {
			ksb(K_LAMP, 0);
		}
		if (m & 0x4000u) {
			unpress();
			ksb(K_SAY, F5A & 8 ? 0x19 : 0x0A);
		}
		if (m & 0x01000000u) kset(K_F5A, 0x20);
		ksb(K_WHY, 1);
		ksb(K_FAULT, 1);
		return;
	}
	ksb(K_FAULT, 0);
	ksb(K_LAMP, 0);
	if ((F5B & 0x80) && (F5A & 2) && kb(O_ACTIVE) != 0) f7_bfa3();
	uint8_t why = f9_b399();
	kclr(K_F58, 0x20);
	if (why != 0) {
		kset(K_F58, 8);
		stopped(why);
		return;
	}
	kclr(K_F58, 0x0E);
	if (F5B & 2) {
		kset(K_F58, 6);
		ksb(K_SAY, MODE == 1 || MODE == 2 || MODE == 3 ? 6 : 7);
	}
	if (f7_bcdb()) { deny(6, 0x13, 8); ksb(K_WHY, 0x1A); }            /* 시간이 다 됐다 */
	if (can_a301()) deny(6, 0x12, 5);
	if (can_a2e9() || can_a2ed() || can_a2f1() || can_a2f5() || can_a2f9()) deny(5, 0x17, 4);      /* ESC 가 끼어듦 */
	else kclr(K_F58, 1);
	if (can_a399()) { deny(6, 0x18, 9); ksb(K_WHY, 2); can_a39d(); }
	if (can_a3a1()) { deny(6, 0x18, 9); ksb(K_WHY, 3); can_a3a5(); }
	if (can_a2fd()) { deny(6, 0x18, 9); ksb(K_WHY, 6); }
	if (det_ok) {
		kset(K_F59, 0x10);
	} else {
		kclr(K_F59, 0x10);
		deny(4, 0x14, 1);
		ksb(K_WHY, 9);
	}
}

/* F1:878C 탐지를 쓸 수 없으면 결과를 모두 지운다 */
void park_878c(void) { if ((F58 & 1) || (F59 & 0x10) == 0) park_det(0); }

void park_init(void)                                                  /* F1:87A2 */
{
	for (uint16_t a = K_STEER; a <= K_LAMP; a++) ksb(a, 0);
	ksb(K_F59, 0x10);
	for (uint16_t a = 0x2388; a <= 0x2397; a++) ksb(a, 0);
	ksb(K_TRY, 1);
	unpress();
	ksb(K_MOVE, 3);
}

/* ------------------------------------------------------------ F1:882E 슬롯 1 */

static int slower(uint8_t kmh, uint16_t v) { return (kmh + 1) * 100 > v; }

/* 스위치를 한 번 눌렀다 뗐다: 누른 횟수로 주차 종류를 고른다. AC4C 1 → 3, 2 → 4 */
static void pick(void)
{
	if ((F5B & 0x80) == 0 && (F55 & 0x40) == 0) ksb(K_PRESS, (uint8_t)(kb(K_PRESS) + 1u));
	kput(K_F5A, 0x80, kb(K_PRESS) == 1);
	if (kb(K_PRESS) == 1) ksb(K_PRESS, 3);
	else if (kb(K_PRESS) == 2) ksb(K_PRESS, 4);
	uint8_t n = kb(K_PRESS);
	if (cfg_833f() == 1 && cfg_9771() != 1) n = n == 3 ? 4 : n == 4 ? 3 : n;
	ksb(K_PICK, n);
	if (n == 1 || n == 2) spas_bgnd(0x7C49E8u);
	if (n != 0) { warn_tmr(2, 0x64); warn_go(2); }
	n = kb(K_PICK);
	f7_bf82(n == 2 || n == 4);
	if (kb(K_PICK) > 4) unpress();
	n = kb(K_PICK);
	if (n == 3 || n == 4) {
		kset(K_F5B, 0x20);
		kclr(K_F5B, 0x40);
		f7_bf7d(2);
		if (f5_9f0b() == 0) {                                         /* 이어 할 길이 없다 */
			ksb(K_STEER, 0);
			kclr(K_F55, 1);
		} else if ((F55 & 1) && kb(K_STEER) == 0) {                   /* 방금 버린 길을 이어 한다 */
			f5_9fb4();
			ksb(K_STEER, (uint8_t)(kb(K_STEER) + 1u));
			kclr(K_F55, 1);
		} else {
			park_det(0);
			ksb(K_STEER, 0);
		}
		kclr(K_F5B, 8);
	} else if (n == 1 || n == 2) {                                    /* 닿지 않는다: 위에서 3 4 로 바뀐다 */
		spas_bgnd(0x7C4AA1u);
		kclr(K_F5B, 0x20);
		kset(K_F5B, 0x40);
		kclr(K_F5B, 8);
		f7_bf7d(3);
	} else {
		f7_bf7d(0);
	}
}

void park_inputs(void)
{
	if (MODE == 0) return;
	kput(K_F56, 0x20, pas_b1e5() == 1);
	cfg_9440(can_a4a4());
	kput(K_F5B, 0x80, can_a289() != 0);
	kput(K_F5B, 1, kb(0x338A) != 0);
	{ uint8_t spec = cfg_9775(), p = can_a365(); kput(K_F55, 0x40, spec == 1 && p == 0); }
	{ uint8_t spec = cfg_9779(), bad = can_a2a6(); kput(K_F5B, 2, bad != 0 && spec != 0); }
	kput(K_F5B, 4, sw_pas(1) != 0);
	kput(K_F5B, 0x10, sw_pas(2) != 0);
	kclr(K_F5A, 0x80);
	if (warn_done(4) == 0 && warn_ba2b() != 0) {                      /* 다시 알리는 중에는 스위치를 보지 않는다 */
		kclr(K_F5B, 0x20);
		kclr(K_F5B, 0x40);
		kclr(K_F5B, 8);
	} else {
		kput(K_F5B, 8, sw_spas(1) != 0);
		if (sw_spas(2) == 0) kclr(K_F5B, 0x60);
		else if (f7_bc73() == 1) { unpress(); kset(K_F5B, 0x20); }
		else pick();
	}

	uint16_t v = f7_bc9a();
	uint8_t kind = f7_bc73(), out = kind == 3 || kind == 5, in = kind == 2 || kind == 4;
	kput(K_F59, 1, slower(out ? cfg_9972() : cfg_995a(), v));
	kput(K_F59, 2, slower(out ? cfg_9a00() : cfg_99ea(), v));
	kput(K_F59, 4, slower(cfg_9a16(), v));
	if (!slower(cfg_9a88(), v)) kset(K_F57, 4);
	kput(K_F59, 8, can_9e81() != 0);
	kput(K_F59, 0x20, f6_a8e0() == 1);
	park_side();
	uint8_t side = (uint8_t)park_stale[0];                            /* 종류가 0 1 이면 원본은 넣지 않은 스택 값을 쓴다 */
	if (in || out) {
		ksb(0x238E, out);
		kput(K_F5A, 2, (out ? f4_99b3() : f5_a023()) != 0);
		side = f7_b974();
	} else {
		ksb(0x238E, 0);
	}
	ksb(0x238D, side == 1);
	kput(K_F5A, 1, f7_bc78() != 0);
	kput(K_F5A, 8, f9_b38f() != 0);
	if (F5A & 8) ksb(K_PRESS, 4);
	ksb(0x2389, (F5A & 1) != 0);
	ksb(0x238A, (F5A & 2) != 0);
	if ((F5A & 8) == 0) kclr(K_F59, 0x40);
	ksb(0x238B, (F5A & 8) != 0);
	ksb(0x2394, cfg_9bee());
	kput(K_F55, 0x10, cfg_9bf0() != 0);
	ksb(0x2393, 0);
	kclr(K_F55, 2);
	kclr(K_F55, 8);
	if (cfg_9bf2() != 0 && in && f7_bc89() != 0) { ksb(0x2393, 1); kset(K_F55, 2); }
	if (warn_ba57() != 0) { say(0); ksb(K_SAY, 0); }
	kput(K_F58, 0x40, f9_b394() != 0);
	park_deny();
	if (F58 & 0x0E) unpress();
	if (f9_b345() != 0) {
		unpress();
		kset(K_F58, 0x10);
		f7_be77(0);
	} else {
		kclr(K_F58, 0x10);
	}
	park_near();
	if (F5A & 0x80) {
		if (can_a37c() == 1 && kb(K_FAULT) == 0 && (F58 & 0x0E) == 0) {
			kset(K_F55, 0x80);
			warn_tmr(4, 0x64);
			warn_go(4);
		}
	} else {
		kclr(K_F55, 0x80);
	}
	if (F55 & 0x80) ksb(0x2397, 1);
	else if (warn_done(4) != 0 || warn_ba2b() == 0) ksb(0x2397, 0);
}

/* ------------------------------------------------------------ F1:8DCE 슬롯 2 */

#define SW_ON (F5B & 0x60)
#define DONE_OK ((F58 & 0x10) && (F58 & 8) == 0)                      /* 조향이 까닭 없이 끝났다 */

/* PAS 스위치를 길게(또는 후진 중에) 눌러 끈다: 어느 모드에서나 m 으로 */
static void quit(uint8_t m)
{
	if (sw_8215() == 0) return;
	unpress();
	ksb(K_SAY, 0);
	go(m);
	hush();
	f4_bfd6();
	sw_8231();
}
static void to1_if(uint8_t bit) { if (F58 & bit) { say(kb(K_SAY)); go(1); } }
static void to7(void) { if (kb(K_FAULT) != 0) { say(kb(K_SAY)); go(7); } }
static void esc_off(void)                                             /* ESC 가 끼어들면 쉼으로 */
{
	if ((F58 & 1) == 0) return;
	unpress();
	go(1);
	ksb(K_SAY, 4);
	say(4);
}
static void tail(void) { if (MODE == 7 || MODE == 1) unpress(); }

static void m_wait(void)
{
	ksb(O_ACTIVE, 0);
	ksb(0x238C, 0);
	if (cfg_92d4() != 0) {
		warn_init();
		if (park_all_ready() != 0) go(1);
	}
	warn_tmr(2, 0x64);
}
static void m_idle(void)
{
	ksb(O_ACTIVE, 0);
	if ((F5B & 1) == 0 && (F58 & 4) == 0 && (F58 & 0x40)) {
		if (F59 & 2) go(2);
		else if (F59 & 4) go(3);
	}
	if (SW_ON) {
		ksb(O_ACTIVE, 1);
		if ((F59 & 4) == 0) { ksb(O_ACTIVE, 0); unpress(); }
		if (F58 & 4) say(kb(K_SAY));
		if ((F58 & 0x40) == 0) say(0x0C);
		if (F5B & 1) {
			if ((F58 & 0x40) == 0) say(0x0C);
			else if (F58 & 4) say(kb(K_SAY));
			else { hush(); go(5); }
		}
		if (kb(O_SAY) != 0) unpress();
	}
	if (kb(K_FAULT) != 0) go(7);
}
static void m_ready(void)
{
	sw_8231();
	ksb(O_ACTIVE, 0);
	if ((F59 & 2) == 0) go(3);
	if (SW_ON) {
		ksb(O_ACTIVE, 1);
		if (F59 & 1) { hush(); go(4); ksb(K_WHY, 0); }
		else go(9);
	}
	if ((F58 & 4) || (F58 & 0x40) == 0) go(1);
	if (kb(K_FAULT) != 0) go(7);
	quit(1);
}
static void m_ready_fast(void)
{
	ksb(O_ACTIVE, 0);
	if (F59 & 2) go(2);
	if (SW_ON) { ksb(O_ACTIVE, 1); go(8); }
	if ((F59 & 4) == 0 || (F58 & 4) || (F58 & 0x40) == 0) go(1);
	quit(1);
}
static void m_too_fast(void)
{
	ksb(O_ACTIVE, 1);
	if (F59 & 2) go(9);
	if (F5B & 8) { say(2); go(3); }
	if ((F59 & 4) == 0) { say(0x10); go(1); }
	to1_if(2);
	to7();
	tail();
	quit(1);
}
static void m_fast(void)
{
	ksb(O_ACTIVE, 1);
	if (F59 & 1) go(4);
	if (F5B & 8) { say(2); go(2); }
	if ((F59 & 2) == 0) go(8);
	to1_if(2);
	to7();
	tail();
	quit(1);
}
static void m_search(void)
{
	ksb(O_ACTIVE, 1);
	ksb(0x238C, 0);
	if ((F5A & 2) == 0 && (F5A & 4) && (F5B & 0x80)) say(0x0B);       /* 찾은 자리를 후진 중에 잃었다 */
	kput(K_F5A, 4, F5A & 2);
	esc_off();
	if ((F59 & 8) && (F5A & 2) && (F5B & 0x80) && (F5A & 1)) { go(0x0B); ksb(K_STAGE, 0); }
	if (has(mask_80a3(), 0x02000840u)) {
		if (F5B & 8) { say(2); go(2); }
	} else {                                                          /* 앞줄 초음파를 못 쓰면 스위치가 화면만 켜고 끈다 */
		uint8_t was = kb(O_ACTIVE);
		if (SW_ON) {
			ksb(O_ACTIVE, kb(O_ACTIVE) == 0);
			if ((F58 & 0x40) == 0) say(0x0C);
			else if (F58 & 4) say(kb(K_SAY));
			else {
				hush();
				if ((F5B & 1) == 0) { pas_b1bd(); ksb(O_ACTIVE, 1); }
			}
		}
		if (was != 0 && kb(O_ACTIVE) == 0) say(1);
	}
	if ((F59 & 2) == 0) go(8);
	to1_if(2);
	to7();
	if (MODE != 4) kclr(K_F5A, 4);
	tail();
	quit(2);
	if ((F5A & 2) == 0 && ((F5B & 0x80) || (F55 & 0x40))) {           /* 자리를 못 찾은 채 후진이나 P */
		unpress();
		go(1);
		ksb(K_SAY, 1);
		say(1);
	}
}
static void m_search_rev(void)
{
	ksb(O_ACTIVE, 1);
	esc_off();
	if ((F5B & 1) == 0) go(4);
	if ((F59 & 8) && (F5A & 2) && (F5A & 1)) { go(0x0B); ksb(K_STAGE, 0); }
	if (F5B & 8) { say(2); go(1); }
	to1_if(2);
	to7();
	tail();
	quit(1);
}
static void steer_start(void)
{
	if (F5A & 8) { ksb(K_STAGE, 1); kset(K_F59, 0x40); }
	else if ((F5A & 2) == 0) { go(4); ksb(K_STAGE, 0); }
	if ((F5B & 8) || DONE_OK) { say(1); go(1); }
	quit(1);
}
static void steer_run(void)
{
	if ((F5A & 8) == 0) {
		say(1);
		if (DONE_OK) go(1);
		else ksb(K_STAGE, 0);
	} else if ((F59 & 8) == 0) {
		ksb(K_STAGE, 2);
		if (F55 & 2) park_81a3();
	}
	if ((F5B & 8) || (F58 & 0x80) == 0) { say(0x14); go(1); }
	quit(1);
}
static void steer_end(void)
{
	near_on();
	if (DONE_OK) {
		if (F58 & 0x20) {                                             /* b5 는 park_deny 가 늘 지운다 */
			say(0x15);
			warn_go(1);
		} else {
			uint8_t k = f7_bc73();
			say((F56 & 8) || k == 3 || k == 5 ? 0x20 : 1);
		}
		go(1);
		ksb(K_STAGE, 0);
	}
	if ((F5B & 8) || (F56 & 0x20) == 0 || (F56 & 0x40)) { say(1); go(1); ksb(K_WHY, 0x19); }
	if ((F58 & 0x80) == 0) { say(0x14); go(1); }
	quit(1);
}
static void m_steer(void)
{
	ksb(O_ACTIVE, 1);
	switch (kb(K_STAGE)) {
	case 0: steer_start(); break;
	case 1: steer_run(); break;
	case 2: steer_end(); break;
	default: break;
	}
	to1_if(0x0C);
	if (kb(K_FAULT) != 0) {
		to7();
		park_det(0);
		near_off();
	}
	if (MODE == 1) { park_det(9); near_off(); }
	if (MODE == 7 || MODE == 1) { unpress(); park_8192(); }
	if (MODE != 0x0B) f9_b304();
}
static void m_fault(void)
{
	ksb(O_ACTIVE, 0);
	ksb(0x238C, 0);
	if (kb(K_FAULT) == 0) go(1);
	if (cfg_8140() == 0 && SW_ON) { ksb(O_ACTIVE, 1); say(kb(K_SAY)); }
}

void park_8dce(void)
{
	ksb(K_PREV, MODE);
	switch (MODE) {
	case 0: m_wait(); break;
	case 1: m_idle(); break;
	case 2: m_ready(); break;
	case 3: m_ready_fast(); break;
	case 4: m_search(); break;
	case 5: m_search_rev(); break;
	case 7: m_fault(); break;
	case 8: m_too_fast(); break;
	case 9: m_fast(); break;
	case 0x0B: m_steer(); break;
	default: spas_bgnd(0x7C4DF7u); break;                             /* 6, 0A 도 원본 표가 여기를 가리킨다 */
	}
	if (!has(mask_80a3(), 0x02000800u)) { go(0); near_off(); }        /* 전원·PAS 가 막으면 처음으로 */
	park_screen();
}

/* ------------------------------------------------------------ F1:9587 슬롯 3 */

static void no_steer(void) { f9_b304(); f7_be77(0); f7_bced(); }

void park_act(void)
{
	kclr(K_F59, 0x80);
	int fresh = kb(K_PREV) != MODE;
	switch (MODE) {
	case 0:
		park_det(3);
		park_det(1);
		no_steer();
		break;
	case 1:
		ksb(0x238C, 0);
		park_det(2);
		no_steer();
		park_878c();
		break;
	case 2:
		if (fresh) f7_bd00();
		ksb(0x238C, 0);
		park_81ae();
		no_steer();
		park_det(3);
		park_det(1);
		break;
	case 3:
		if (fresh) f7_bd00();
		ksb(0x238C, 0);
		park_det(3);
		park_det(1);
		no_steer();
		break;
	case 4:
		if (fresh) { f7_bd00(); pas_b1d8(); }
		kset(K_F59, 0x80);
		park_81ae();
		if (((F5B & 1) && (F5A & 1) == 0 && kb(O_ACTIVE) == 0) || kb(K_LAMP) == 1) led_8230(1);
		else led_8214(1);
		f9_b304();
		park_det(2);
		park_878c();
		break;
	case 5:
		if (fresh) { f7_bd00(); pas_b1d8(); }
		kset(K_F59, 0x80);
		ksb(0x238C, 0);
		park_81ae();
		led_8214(1);
		f9_b304();
		park_det(2);
		park_878c();
		break;
	case 7:
		f9_b304();
		led_8230(1);
		if (dem_fault_mask() & 1) us_req_rear(3);
		if (dem_fault_mask() & 2) us_req_front(3);
		break;
	case 8:
		ksb(0x238C, 1);
		led_8214(1);
		park_det(3);
		park_det(1);
		no_steer();
		break;
	case 9:
		ksb(0x238C, 1);
		park_81ae();
		led_8214(1);
		f9_b304();
		park_det(2);
		park_878c();
		break;
	case 0x0B:
		kset(K_F59, 0x80);
		led_8214(1);
		ksb(0x238C, 0);
		f9_b2fd();
		break;
	default:
		spas_bgnd(0x7C55B6u);
		break;
	}
	park_guide();
	hmi_take();
}

/* ------------------------------------------------------------ 앞뒤 가까움과 전진·후진 안내 */

static uint16_t near2(uint16_t m, uint8_t i, uint8_t j)
{
	if (us_zone_cm(i) < m) m = us_zone_cm(i);
	if (us_zone_cm(j) < m) m = us_zone_cm(j);
	return m;
}
uint16_t park_9c52(void)                       /* 뒷줄 가운데 (줄 1 2) */
{
	uint16_t m = 0xFFFF;
	if (cfg_row_used(1)) m = near2(m, 4, 1);
	if (cfg_row_used(2)) m = near2(m, 3, 2);
	cfg_row_used(3);
	return m;
}
uint16_t park_9cbd(void)                       /* 앞줄 가운데 (줄 5 6) */
{
	uint16_t m = 0xFFFF;
	if (cfg_9758() == 0) return m;
	if (cfg_row_used(5)) m = near2(m, 0x0A, 7);
	if (cfg_row_used(6)) m = near2(m, 9, 8);
	cfg_row_used(7);
	return m;
}
uint16_t park_9d2f(void) { return cfg_row_used(0) ? near2(0xFFFF, 5, 0) : 0xFFFF; }                       /* 뒷줄 바깥 (줄 0) */
uint16_t park_9d63(void) { return cfg_9758() != 0 && cfg_row_used(4) ? near2(0xFFFF, 0x0B, 6) : 0xFFFF; } /* 앞줄 바깥 (줄 4) */

/* 가까우면 켜고 0x19 번 붙잡는다. 끌 때는 10 cm 더 멀어야 한다 */
static void near_flag(uint8_t bit, uint16_t hold, uint16_t mid, uint16_t side)
{
	if (cfg_84ed() >= mid || cfg_851e() >= side) { kset(K_F56, bit); ksb(hold, 0x19); }
	else if (cfg_84ed() + 0x0A <= mid && cfg_851e() + 0x0A <= side && kb(hold) == 0) kclr(K_F56, bit);
}
void park_near(void)                           /* F1:9897 */
{
	int16_t p[4] = { park_stale[1], park_stale[2], 0, 0 }, lim = park_stale[3];      /* 종류가 0 1 이면 원본은 넣지 않은 스택 값을 쓴다 */
	uint8_t k = f7_bc73();
	if (k == 2 || k == 4) {
		park_goal_in(f7_b974(), p);
		lim = (int16_t)f5_a622();
		ksb(K_MOVE, 3);
		ksb(K_AXIS, 0);
	} else if (k == 3 || k == 5) {
		park_goal_out(f7_b974(), p);
		uint8_t d = f4_9a26();
		ksb(K_MOVE, d == 1 || d == 2 ? d : 0);
		ksb(K_AXIS, 1);
	}
	f4_bbc9(p[0], p[1], kb(K_AXIS));
	kput(K_F56, 8, p[0] < lim);
	uint16_t mid = park_9c52(), side = park_9d2f();
	near_flag(1, 0x1086, mid, side);
	mid = park_9cbd();
	side = park_9d63();
	near_flag(2, 0x1087, mid, side);
	kput(K_F56, 0x40, us_min_rear() < 0x1E && us_min_front() < 0x1E);
	if (kb(0x1087) != 0) ksb(0x1087, (uint8_t)(kb(0x1087) - 1u));
	if (kb(0x1086) != 0) ksb(0x1086, (uint8_t)(kb(0x1086) - 1u));
}

/* 안내를 바꿀 때인가. a = AC56 b0, b = b1, rev = 후진. AC4A 는 직각의 방향 */
#define NA ((F56 & 1) != 0)
#define NB ((F56 & 2) != 0)
#define REV ((F5B & 0x80) != 0)
uint8_t park_9b29(void) { return (NB && !NA) || (REV && !NA) || (REV && NA && NB); }
uint8_t park_9b65(void) { return (NA && !NB) || (!REV && !NB) || (!REV && NB && NA); }
uint8_t park_9ba1(void)
{
	uint8_t d = kb(K_MOVE);
	return (d == 1 && NB && NA) || (d == 1 && !NA) || (d == 2 && !REV && !NA && NB);
}
uint8_t park_9bec(void)
{
	uint8_t d = kb(K_MOVE);
	return (d == 2 && NB && NA) || (d == 2 && !NB) || (d == 1 && REV && NA && !NB);
}

static void guide_clear(void)
{
	ksw(0x2390, 0);
	ksb(0x2395, 0);
	kclr(K_F56, 0x10);
	ksb(0x2392, 0);
	kclr(K_F55, 0x20);
}
void park_guide(void)                          /* F1:9A0D */
{
	uint8_t ax = kb(K_AXIS), turn = 0;
	switch (kb(K_GUIDE)) {
	case 1:
		ksb(0x2391, 1);
		if ((F56 & 4) == 0) { ksb(K_GUIDE, 0); guide_clear(); return; }
		ksb(0x2390, 1);
		f4_bbda(2);
		turn = ax == 0 ? park_9b65() : ax == 1 ? park_9bec() : 0;
		if (turn) ksb(K_GUIDE, 2);
		if (kb(K_GUIDE) == 2) f4_baf9(1);
		return;
	case 2:
		ksb(0x2391, 0);
		if ((F56 & 4) == 0) { ksb(K_GUIDE, 0); guide_clear(); return; }
		ksb(0x2390, 1);
		f4_bbda(1);
		turn = ax == 0 ? park_9b29() : ax == 1 ? park_9ba1() : 0;
		if (turn) ksb(K_GUIDE, 1);
		if (kb(K_GUIDE) == 1) f4_baf9(2);
		return;
	default: break;
	}
	guide_clear();
	if ((F56 & 4) == 0 || (F56 & 8) == 0) return;
	if (ax == 0) turn = park_9b65();
	else if (ax == 1 || ax == 2) turn = kb(K_MOVE) == 2 || park_9bec();
	if (turn) ksb(K_GUIDE, 2);
	if (kb(K_GUIDE) != 0) f4_baf9(0);
}
