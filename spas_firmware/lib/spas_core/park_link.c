/* 주차: 조향 진행과 멈춤 까닭 (원본 F8:941F–99A3), MDPS 와 주고받는 단계 (F9:9FDE–A2D1),
 * 조향 시험 3B E1 (F9:A610–A996), 슬롯 5 (F9:B0F8–B39E), 사양을 다시 읽은 뒤의 알림 (F8:84AB)
 *
 * stop_*: 모드 상태 기계가 허락([BB78])하면 조건이 맞을 때 진행 [342E] 를 0 → 1 → 2 → 3 으로 옮기고, 멈추면 까닭을 [342D] 에 남긴다.
 * link_*: 그 진행을 MDPS 에 보내는 상태(390 B0 b0–3 = [35AD])로 바꾸고 MDPS 의 답(392 [2A9C] 따위, F4:A272)을 기다린다.
 */
#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "nv_mem.h"
#include "geo.h"
#include "park.h"
#include "park_mem.h"
#include "pas.h"
#include "pas_mem.h"
#include "spas_ext.h"
#include "us_mem.h"

static uint8_t nv8(uint16_t o) { return n8((uint16_t)(n16(NV_BASEP) + o)); }

/* ------------------------------------------------------------ 거르기 (F8:941F) */

/* side: 0 켜질 때만 거른다(꺼짐은 바로), 1 꺼질 때만, 2 둘 다. n × 5 + 1 번 이어져야 바뀐다 */
void db_init(uint16_t a, uint8_t v, uint8_t n, uint8_t side)
{
	ksb(a, v);
	ksw((uint16_t)(a + 1), (uint16_t)(5u * n + 1u));
	ksw((uint16_t)(a + 4), (uint16_t)(5u * n + 1u));
	ksb((uint16_t)(a + 3), side);
}
void db_step(uint16_t a, uint8_t v)
{
	uint16_t left = (uint16_t)(a + 4), full = (uint16_t)(a + 1);
	uint8_t side = kb((uint16_t)(a + 3));
	if (kb(a) != v) {
		if (side == 2 || (v == 0) == side) {
			ksw(left, (uint16_t)(kw(left) - 1u));
			if (kw(left) != 0) return;
		}
		ksb(a, v);
	}
	ksw(left, kw(full));
}
uint8_t db_get(uint16_t a) { return kb(a); }
void db_set(uint16_t a, uint8_t v) { ksb(a, v); ksw((uint16_t)(a + 4), kw((uint16_t)(a + 1))); }

/* ------------------------------------------------------------ 조향 진행 (F8)
 * 종류 [342C]: 1 평행, 2 직각, 3 은 이 펌웨어에서 부르지 않는다
 * [3407]–[340D] 는 다른 모듈이 알려 주는 진행: 3409 3408 자리 있음, 340D 340C 340B 길 위에 있음(0 = 다 감), 3407 직각의 다음 길 */

#define LIM(i) kb((uint16_t)(0x12C6u + (i)))
#define LIMW(i) kw((uint16_t)(0x12C6u + (i)))

uint8_t stop_may_start(const stop_in *i)
{
	if (db_get(STOP_DB_STILL) == 0 || i->go == 0 || i->link != 0) return 0;
	if (kb(0x340F) == 0 && kb(0x340A) == 1) return db_get(STOP_DB_REV) != 0;
	if (db_get(STOP_DB_REV) == 0 || i->near_end == 0) return 0;
	if (kb(S_KIND) == 1 && kb(0x340D) == 1 && kb(0x3409) == 1) return 1;
	return kb(S_KIND) == 2 && kb(0x340C) == 1 && kb(0x3408) == 1;
}
/* 길을 다 갔나. 직각은 두 도막이라 [342B] 0 → 1 → 2 로 넘어간다 */
uint8_t stop_path_done(void)
{
	uint8_t r = 1;
	if (kb(S_KIND) == 1) return kb(0x340D);
	if (kb(S_KIND) != 2) return 1;
	switch (kb(0x342B)) {
	case 0:
		r = kb(0x340C);
		if (kb(0x3407) == 1) { ksb(0x3405, 1); ksb(0x342B, 1); }
		break;
	case 1:
		r = kb(0x340B) != 0 || kb(0x340C) != 0;
		if (kb(0x340B) == 1) {
			e7_bd61(0);
			ksb(0x3402, 0);
			ksb(0x3404, 1);
			ksb(0x342B, 2);
		}
		break;
	case 2: r = kb(0x340B); break;
	default: spas_bgnd(0x7E1566u); break;
	}
	return r;
}
uint8_t stop_done(void)
{
	uint8_t on = stop_path_done();
	if (kb(S_KIND) == 3 && kb(0x340A) == 0 && kb(0x3406) == 0) return 1;
	return kb(0x340F) != 0 && on == 0 && kb(0x3410) != 0 && kb(0x3406) == 0;
}
uint8_t stop_why(const stop_in *i)                                    /* F8:9648 */
{
	if (i->link == 2 || (kb(0x342A) == 1 && i->link == 0)) return 8;
	if (kb(0x340E) != 0) return 0x0A;
	return i->go == 0 ? 2 : 0;
}
uint8_t stop_why_run(const stop_in *i)                                /* F8:95E8 */
{
	if ((int16_t)LIMW(6) > i->x) return 6;
	if (db_get(STOP_DB_STEER)) return 4;
	if (db_get(STOP_DB_SPEED)) return 3;
	if (i->esc) return 7;
	uint16_t a = (uint16_t)(i->ang < 0 ? -i->ang : i->ang);
	if (a > LIMW(4)) return 5;
	return stop_why(i);
}
void stop_limits(const uint8_t v[12])
{
	for (uint16_t i = 0; i < 12; i++) ksb((uint16_t)(0x12C6u + i), v[i]);
	stop_reset();
}
void stop_kind(uint8_t k)
{
	if (kb(S_STEP) != 0) { spas_bgnd(0x7E16BDu); return; }
	if (k == 1 || k == 2) { ksb(S_KIND, k); ksb(0x340F, 1); return; }
	ksb(S_KIND, k == 3 ? 3 : 0);
	ksb(0x340F, 0);
	if (k != 3) spas_bgnd(k == 0 ? 0x7E16DFu : 0x7E16D5u);
}
void stop_reset(void)
{
	if (LIM(11) == 0) spas_bgnd(0x7E1703u);
	for (uint16_t a = 0x3429; a <= 0x342E; a++) ksb(a, 0);
	for (uint16_t a = 0x3400; a <= 0x3410; a++) ksb(a, 0);
	db_init(STOP_DB_SPEED, 0, LIM(9), 0);
	db_init(STOP_DB_STEER, 0, LIM(11), 0);
	db_init(STOP_DB_REV, 0, LIM(8), 1);
	db_init(STOP_DB_STILL, 0, LIM(10), 0);
}

static void stop_end(uint8_t why)
{
	ksb(S_STEP, 3);
	ksb(S_WHY, why);
	ksb(0x342B, 0);
	for (uint16_t a = 0x3400; a <= 0x3405; a++) ksb(a, 0);
}
void stop_step(const stop_in *i)
{
	uint8_t k = kb(S_KIND), lim, why;
	if (k == 0) { spas_bgnd(0x7E17A3u); return; }
	if (k == 3) lim = LIM(2);
	else if (kb(0x340F) == 1) lim = i->x > i->goal ? LIM(0) : LIM(1);                                /* 목표를 지나기 전과 뒤의 차속 한계 */
	else { spas_bgnd(0x7E17D7u); lim = LIM(0); }
	db_step(STOP_DB_SPEED, i->speed > 100u * lim);
	db_step(STOP_DB_STEER, i->steer > LIM(3));
	db_step(STOP_DB_REV, i->rev);
	db_step(STOP_DB_STILL, i->still);
	ksb(0x340D, f5_a033());
	ksb(0x340C, f4_99e8());
	ksb(0x340B, f4_99de());
	ksb(0x340A, 0);                                                   /* F7:807A 는 늘 0 */
	ksb(0x3409, f5_a023());
	ksb(0x3408, f4_99b3());
	ksb(0x3407, f4_9a63());
	switch (kb(S_STEP)) {
	case 0:
		if (stop_may_start(i)) {
			ksb(S_STEP, 1);
			db_set(STOP_DB_SPEED, 0);
			db_set(STOP_DB_STEER, 0);
			ksb(S_WHY, 0);
			ksb(0x340E, 0);
		}
		break;
	case 1:
		why = stop_why(i);
		if (why) { ksb(S_STEP, 3); ksb(S_WHY, why); break; }
		if (i->link != 1) break;
		ksb(S_STEP, 2);
		ksb(0x3400, 1);
		if (k == 3) ksb(0x3401, 1);
		else if (k == 1) ksb(0x3403, 1);
		else if (k == 2) ksb(0x3402, 1);
		else spas_bgnd(0x7E18F8u);
		ksb(0x3410, 0);
		break;
	case 2:
		if (i->still == 0) ksb(0x3410, 1);                            /* 한 번이라도 움직였다 */
		why = stop_why_run(i);
		if (why) stop_end(why);
		else if (stop_done()) stop_end(1);
		break;
	case 3:
		if (i->link == 0) {
			ksb(S_STEP, 0);
			db_set(STOP_DB_REV, 0);
			db_set(STOP_DB_STILL, 0);
		}
		break;
	default: spas_bgnd(0x7E1875u); break;
	}
	ksb(0x342A, i->link);
	ksb(0x3429, i->z6);
}

/* ------------------------------------------------------------ MDPS 와 주고받기 (F9)
 * [35AB] 0 기다림 1 준비 2 켬 3 부탁 4 조향 중 5 고장 6 다시 7 멈춤, [35AA] 그 안의 단계, [35A9] 시간(FF = 새로 시작)
 * [35AD] 보낼 상태, [35AE] 조향 진행에 알리는 답: 0 없음 1 조향 중 2 거절, [35AC] 거절한 까닭(F4:A287), [35A8] 1 = MDPS 준비됨 */

static void tmr_new(void) { ksb(L_TMR, 0xFF); }                       /* F9:9FDE */
static void tmr_run(void) { if (kb(L_TMR) == 0xFF) ksb(L_TMR, 0); }   /* F9:9FEF */
static int tmr_over(void) { return kb(L_TMR) > 5; }                   /* F9:9FF9 */
static void next(uint8_t s) { ksb(L_STEP, s); }

void link_reset(void)
{
	ksb(0x35AD, 1);
	ksb(0x35A8, 0);
	ksb(0x35AE, 2);
	next(0);
	ksb(L_SUB, 0);
	tmr_new();
	ksb(0x35AC, 0);
}
/* 단계 안의 0 → 1: 여섯 번 넘게 기다린 뒤 MDPS 가 그 답을 했다. 이미 1 이면 참 */
static int waited(int answer)
{
	if (kb(L_SUB) == 1) return 1;
	if (kb(L_SUB) != 0) return 0;
	tmr_run();
	if (tmr_over() && answer) ksb(L_SUB, 1);
	return 0;
}
static void link_change(uint8_t was)
{
	if (kb(L_STEP) == was) return;
	ksb(L_SUB, 0);
	tmr_new();
}
void link_step(void)
{
	uint8_t ans = can_a272(), fail = can_a287(), why = kb(S_WHY), run = kb(S_STEP), s = kb(L_STEP);
	ksb(0x35AD, 2);
	switch (s) {
	case 0:
		ksb(0x35AE, 0);
		if (ans != 6) next(1);
		link_change(0);
		break;
	case 1:
		ksb(0x35AE, 0);
		if (waited(ans == 2 || ans == 3)) { ksb(0x35A8, 1); next(2); }
		link_change(1);
		break;
	case 2:
		ksb(0x35AD, 3);
		ksb(0x35AE, 0);
		if (ans == 6) next(5);
		if (waited(ans == 3) && run == 1) next(3);
		link_change(2);
		if (ans == 6) next(5);
		break;
	case 3:
		ksb(0x35AD, 4);
		ksb(0x35AE, 0);
		if (waited(ans == 4) && run == 1) next(4);
		if (ans == 6) next(5);
		link_change(3);
		break;
	case 4:
		ksb(0x35AD, 5);
		ksb(0x35AE, 0);
		if (run == 3 || run == 0) next(6);
		if (waited(ans == 5)) {
			ksb(0x35AE, 1);
			if (ans == 7) next(6);
		}
		if (why == 3 || why == 4 || why == 5 || why == 7) next(7);    /* 빠르다·조향이 빠르다·각도·ESC: 준비를 풀지 않고 멈춘다 */
		if (ans == 6) next(5);
		if (ans == 7) next(6);
		link_change(4);
		break;
	case 5:
		next(1);
		ksb(0x35AE, 0);
		ksb(L_SUB, 0);
		break;
	case 6:
		ksb(0x35AD, 3);
		ksb(0x35AC, fail);
		ksb(0x35AE, 2);
		next(2);
		link_change(6);
		break;
	case 7:
		ksb(0x35AD, 3);
		ksb(0x35AE, 0);
		tmr_run();
		if (tmr_over() && ans == 3) next(2);
		link_change(7);
		break;
	default: break;
	}
	if (kb(L_TMR) <= 5) ksb(L_TMR, (uint8_t)(kb(L_TMR) + 1u));        /* F9:9FE4 */
}
/* 멈춘 까닭 [342D] → 상태 기계가 보는 까닭 [BB77]. MDPS 가 거절했으면 그 까닭으로 나눈다 */
uint8_t link_why(void)
{
	static const uint8_t map[11] = { 0, 0, 0, 1, 2, 8, 0x0A, 3, 7, 9, 0x0B };
	uint8_t w = kb(S_WHY), r = w < 11 ? map[w] : 4;
	if (r != 7) return r;
	switch (kb(0x35AC)) {
	case 1: return 1;
	case 2: return 2;
	case 3: return 6;
	case 5: return 5;
	case 8: return 3;
	default: return 7;
	}
}

/* ------------------------------------------------------------ 슬롯 5 (F9:B177) */

void link_ready(void)                          /* F9:B0F8 */
{
	link_reset();
	if (cfg_92d4() == 0) { ksb(0xBB74, 0); return; }
	ksb(L_GO, 0);
	ksb(L_WHY, 0);
	ksb(0xBB76, 0);
	uint8_t v[12] = { cfg_9a58(), cfg_9a70(), cfg_9a88() };
	for (uint16_t i = 3; i < 12; i++) v[i] = nv8((uint16_t)(0x404u + i));
	stop_limits(v);
	ksb(0xBB75, nv8(0x410));
	stop_kind(1);
	ksb(0xBB74, 1);
}
void park_slot5(void)
{
	stop_in i = { 0 };
	int16_t p[4] = { park_stale[4], 0, 0, 0 }, goal[2] = { 0, 0 };    /* 원본은 goal 만 FD:7D3B(0 0)로 채운다 */
	uint8_t step = kb(S_STEP), sign, k;
	uint16_t v, mag;
	if (kb(0xBB74) == 0) { link_ready(); return; }
	if (kb(0xBB74) != 1) { spas_bgnd(0x7E7197u); return; }
	v = f7_bc9a();
	i.speed = v > 0x61A8 ? 0x61A8 : v;
	i.go = kb(L_GO);
	can_a261(&mag, &sign);
	i.steer = (uint16_t)((uint32_t)mag * 0x4Bu >> 9);
	i.link = f9_a244();
	i.rev = can_a289();
	i.esc = can_a2e9() || can_a2ed() || can_a2f1() || can_a2f5() || can_a2f9();
	i.near_end = f7_bc78();
	i.still = can_9e81();
	i.ang = (int16_t)kw(0xBB4A);                                      /* F7:830E  길에서 옆으로 벗어난 거리 */
	k = f7_bc73();
	switch (k) {
	case 0: case 2: case 4:
		if (step == 0) stop_kind(1);
		ksb(0xBB76, f5_a033());
		if (f7_b974() != 0) goal_b76d(p); else goal_b78c(p);
		f5_9fd9(goal);
		break;
	case 3: case 5:
		if (step == 0) stop_kind(2);
		ksb(0xBB76, f4_99ca());
		if (f7_b974() != 0) goal_b7ab(f7_af3f(1), p); else goal_b7d7(f7_af3f(0), p);
		break;
	default: spas_bgnd(0x7E7247u); break;                             /* 1 은 고르는 곳이 없다. 이때 원본의 x 는 넣지 않은 스택 값 */
	}
	i.x = p[0];
	i.goal = goal[0];
	stop_step(&i);
	link_step();
	if (kb(L_GO) == 0) { ksb(L_WHY, 0); ksb(0x35AC, 0); }
	ksb(L_WHY, link_why());
}

uint8_t f9_a244(void) { return kb(0x35AE); }
uint8_t f9_a248(void) { return kb(0x35AD); }
void f9_b2fd(void) { ksb(L_GO, 1); }           /* 조향 허락 */
void f9_b304(void)                             /* 조향을 접는다 */
{
	ksb(L_GO, 0);
	f5_a059();
	f4_9319();
	stop_reset();
	stop_kind(1);
}
uint8_t f9_b321(void)
{
	switch (kb(S_STEP)) {
	case 0: case 1: return 1;
	case 2: return 2;
	case 3: return 3;
	default: return 0;
	}
}
uint8_t f9_b345(void) { return f9_b321() == 3; }
uint8_t f9_b365(void) { return kb(0xBB74) == 1; }
uint8_t f9_b371(void) { return kb(0x3404); }
uint8_t f9_b38f(void) { return kb(0x3400); }
uint8_t f9_b394(void) { return kb(0x35A8); }
uint8_t f9_b399(void) { return kb(L_WHY); }

/* ------------------------------------------------------------ 조향 시험 3B E1 (F9:A861 A8A4 A948)
 * 1332: b0 고장 b1 시작 부탁 b2 390 에 시험 값을 낸다 b3 서 있다 b4 후진 b5 진행 부탁 b6 표를 다 냈다
 * 1333: 0 쉼 1 고장 2 받음 3–5 MDPS 를 차례로 켬 6 각도 내기 7 끝 8 MDPS 고장 9 MDPS 멈춤 */

static int16_t sat16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
/* 두 점 사이 값 (F7:A07F). 나눗셈은 반올림 (F7:9B3E) */
static int16_t between(int16_t x, int16_t x0, int16_t x1, int16_t y0, int16_t y1)
{
	if (x1 <= x0 || x <= x0) return y0;
	int32_t d = sat16((int32_t)x1 - x0), n = (int32_t)sat16((int32_t)y1 - y0) * sat16((int32_t)x - x0);
	int32_t q = n / d, r = n % d;
	if (r < 0) r = -r;
	if (2 * r >= d) q += n < 0 ? -1 : 1;
	return sat16((int32_t)sat16(q) + y0);
}
uint16_t steer_test_angle(void)
{
	if (kb(0x1332) & 0x40) return 0;
	uint8_t *t = km(0x35C6), *idx = km(0x35CA);
	uint16_t now = kw(0x35C6), p = (uint16_t)(0x35CCu + 4u * *idx);
	uint16_t v = (uint16_t)between((int16_t)now, (int16_t)kw(p), (int16_t)kw((uint16_t)(p + 4)), (int16_t)kw((uint16_t)(p + 2)), (int16_t)kw((uint16_t)(p + 6)));
	if (kw((uint16_t)(p + 4)) <= now) {
		(*idx)++;
		if (kb(0x35CB) - 1 <= *idx) kset(0x1332, 0x40);
	}
	now = (uint16_t)(now + 0x14u);
	t[0] = (uint8_t)(now >> 8);
	t[1] = (uint8_t)now;
	return v;
}
static void test_watch(void)                   /* F9:A861 */
{
	kput(0x1332, 1, (dem_fault_mask() & 0x1000u) != 0);
	kput(0x1332, 0x10, can_a289() == 1);
	kput(0x1332, 8, can_9e81() == 1);
}
static void test_next(void)                    /* F9:A8A4 */
{
	uint8_t f = kb(0x1332), to = 0xFF;
	if (f & 1) { ksb(0x1333, 1); return; }
	if (can_a272() == 6) { ksb(0x1333, 8); return; }
	if (can_a272() == 7) { ksb(0x1333, 9); return; }
	switch (kb(0x1333)) {
	case 0: if (f & 2) to = 2; break;
	case 1: case 8: case 9: to = 0; break;
	case 2: if (f & 0x20) to = 3; break;
	case 3: if ((f & 8) && !(f & 0x10)) to = 4; break;
	case 4: if (can_a272() == 4) to = 5; break;
	case 5: if (can_a272() == 5) to = 6; break;
	case 6: if (f & 0x40) { to = 7; kclr(0x1332, 0x20); } break;
	default: break;
	}
	if (to != 0xFF) ksb(0x1333, to);
}
static void test_do(void)                      /* F9:A948 */
{
	switch (kb(0x1333)) {
	case 0: case 1: case 8: case 9:
		ksb(0x1332, kb(0x1332) & 0x9B);
		ksw(0x1334, 0);
		break;
	case 2: ksb(0x1332, kb(0x1332) & 0xFB); break;
	case 3: case 4: case 5: case 7: kset(0x1332, 4); break;
	case 6:
		kset(0x1332, 4);
		ksw(0x1334, steer_test_angle());
		break;
	default: ksb(0x1332, kb(0x1332) & 0xDB); break;
	}
}
void steer_test(void) { test_watch(); test_next(); test_do(); }

uint8_t f9_a68f(void) { return (kb(0x1332) & 4) >> 2; }
uint8_t f9_a69f(void)
{
	static const uint8_t s[10] = { 3, 3, 3, 3, 4, 5, 5, 3, 6, 7 };
	if ((kb(0x1332) & 4) == 0) return f9_a248();
	return kb(0x1333) < 10 ? s[kb(0x1333)] : 3;
}
uint16_t f9_a6e5(void) { return kb(0x1332) & 4 ? (uint16_t)(kw(0x1334) * 10u) : kw(0xBB48); }

/* ------------------------------------------------------------ F8:84AB */

static void again(uint8_t *p) { if (*p == 1) *p = 0; }
void reload_all(void)
{
	if (turn_ready()) ksb(0xAC64, 0);                                 /* F2:806E */
	again(km(0xA42A));                                           /* E2:843F */
	again(km(0xBB61));                                           /* F8:B50A */
	again(km(0xBB74));                                                /* F9:B39E */
	again(km(0xAEB3));                                           /* F5:A04D */
	again(km(0xBB47));                                           /* F7:831F */
	again(km(0xBB44));                                           /* F6:A94E */
	again(km(0xBB4C));                                           /* F7:AB49 */
	warn_b85c();                                                      /* F4:B85C */
	again(km(0xAE86));                                           /* F4:930D */
	sb(0x15A2, 1);                                                    /* E4:92FE */
}
