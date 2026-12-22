/* 주차: 화면 부호 (원본 F4:AD05–B15F, BAF9–BFE2, BECB)
 *
 * 상태 기계가 2388–2397 에 놓은 값을 2ABB–2ACA 로 옮기고, 장면 [AE9D] 0–9 에 맞는 화면 부호 [2ABA] 를 정한다.
 * 말 [2AC2] 가 있으면 화면 부호보다 앞선다. 505 B0 = 화면 부호나 말 부호, 소리는 warn_hmi 가 고른다.
 */
#include "can_net.h"
#include "park.h"
#include "park_mem.h"
#include "pas.h"
#include "pas_mem.h"

#define PIC     0x2ABAu    /* 화면 부호 */
#define I_ACT   0x2ABBu    /* 여기부터 상태 기계가 준 값 16개 */
#define I_FULL  0x2ABCu    /* 목표에 닿을 자리 */
#define I_SLOT  0x2ABDu    /* 자리를 찾음 */
#define I_STEER 0x2ABEu
#define I_FAST  0x2ABFu
#define I_SIDE  0x2AC0u
#define I_OUT   0x2AC1u    /* 0 들어가기 1 나가기 */
#define I_SAY   0x2AC2u
#define I_GUIDE 0x2AC3u
#define I_FWD   0x2AC4u
#define I_DIST  0x2AC7u    /* 1 = 남은 거리를 낸다 */
#define I_AGAIN 0x2ACAu
#define SCENE   0xAE9Du
#define NOW_ID  0xAEAFu    /* 지금 고른 쪽·종류 1–4 */
#define WAS_ID  0xAEAEu
#define FAST_ON 0x1185u    /* 1 = 빠르다는 화면(20)을 한 번 보였다 */

static void scene(uint8_t s) { psb(SCENE, s); }
static uint8_t pick4(uint8_t rn, uint8_t ro, uint8_t ln, uint8_t lo)  /* 오른쪽 나가기·들어가기, 왼쪽 나가기·들어가기 */
{
	int out = pb(I_OUT) == 1;
	return pb(I_SIDE) == 1 ? (out ? rn : ro) : (out ? ln : lo);
}
static void see_slot(void)
{
	if (pb(I_FULL)) scene(5);
	if (pb(I_SLOT)) scene(6);
}
static void see_fast(void) { if (pb(I_FAST)) { scene(3); psb(FAST_ON, 1); } }
static void see_say(void) { if (pb(I_SAY)) scene(9); }
static void see_change(void)
{
	if (pb(NOW_ID) == pb(WAS_ID)) return;
	scene(2);
	psb(NOW_ID, pb(WAS_ID));
}
static void restart2(void) { warn_tmr(2, 0x64); warn_go(2); }

static void s_none(void)                       /* F4:AD05 */
{
	psb(PIC, 0);
	psb(NOW_ID, 0);
	psb(WAS_ID, 0);
	if (pb(I_ACT) == 0) { restart2(); return; }
	if (pb(I_SAY)) { scene(9); return; }
	scene(2);
	see_slot();
	see_fast();
	if (pb(I_AGAIN)) { scene(1); psb(PIC, 0x21); }
}
static void s_start(void)                      /* F4:AD6B */
{
	psb(WAS_ID, pb(NOW_ID));
	if (pb(I_OUT) != 2) { psb(PIC, pick4(2, 4, 1, 3)); psb(NOW_ID, pb(PIC)); }
	if (pb(I_SAY)) { scene(9); return; }
	if (warn_done(2) == 0 || f7_bc9a() == 0) return;
	scene(4);
	see_slot();
	see_fast();
}
static void s_again(void)                      /* F4:ADEA */
{
	if (pb(I_OUT) != 2) psb(PIC, 0x21);
	if (pb(I_SAY)) { scene(9); warn_tmr(4, 0x64); return; }
	if (warn_done(4) == 0 && warn_ba2b() != 0) return;
	scene(2);
	restart2();
}
static void s_fast(void)                       /* F4:AE29 */
{
	if (pb(I_OUT) != 2) {
		uint8_t id = pick4(2, 4, 1, 3);
		psb(WAS_ID, id);
		if (warn_done(2) != 0 && f7_bc9a() != 0) {
			if (pb(FAST_ON) == 1) { psb(PIC, id); psb(FAST_ON, 0); }
			else psb(PIC, 0x20);
		} else {
			psb(PIC, id);
		}
	}
	if (pb(I_SAY)) { scene(9); return; }
	if (pb(I_FAST) != 0 || warn_done(2) == 0) return;
	scene(4);
	see_slot();
}
static void s_search(void)                     /* F4:AF17 */
{
	if (pb(I_OUT) != 2) { psb(PIC, pick4(8, 0x0A, 7, 9)); psb(NOW_ID, pick4(2, 4, 1, 3)); }
	else if (pb(I_STEER)) scene(7);
	if (pb(I_FULL)) scene(5);
	see_fast();
	see_say();
	see_change();
}
static void s_full(void)                       /* F4:AFAF */
{
	if (pb(I_OUT) != 2) { psb(PIC, pick4(8, 0x0A, 7, 9)); psb(NOW_ID, pick4(2, 4, 1, 3)); }
	else if (pb(I_STEER)) scene(7);
	if (pb(I_SLOT)) scene(6);
	else if (pb(I_FULL) == 0) scene(4);
	see_fast();
	see_say();
	see_change();
}
static void s_slot(void)                       /* F4:B050 */
{
	if (pb(I_OUT) != 2) { psb(PIC, pick4(0x12, 0x14, 0x11, 0x13)); psb(NOW_ID, pick4(2, 4, 1, 3)); }
	if (pb(I_STEER)) scene(7);
	else if (pb(I_SLOT) == 0) scene(pb(I_FULL) ? 5 : 4);
	see_fast();
	see_say();
	see_change();
}
static void s_steer(void)                      /* F4:B0E8 */
{
	psb(PIC, 0x17);
	if (pb(I_GUIDE)) scene(8);
	see_say();
}
static void s_guide(void)                      /* F4:B104: 전진 1A 후진 19 (원본은 쪽·종류로도 나누지만 값이 같다) */
{
	psb(PIC, pb(I_FWD) == 1 ? 0x1A : 0x19);
	if (pb(I_STEER) && pb(I_GUIDE) == 0) scene(7);
	see_say();
}
static void s_say(void)                        /* F4:B15F: 말 하나를 [AEA0] 번 보인다 */
{
	uint8_t s = pb(I_SAY);
	psb(PIC, 0);
	if (s != 0 && s != 2 && s != pb(0xAE9F)) {
		psw(0xAEA0, s == 6 ? 0xCB : 0x0D);
		psb(0xAE9F, s);
	}
	if (pw(0xAEA0) != 0) return;
	psb(I_SAY, 0);
	psb(0xAE9F, 0);
	psb(0xAE9E, 0);
	scene(0);
}

void hmi_take(void)
{
	for (uint16_t i = 0; i < 16; i++) psb((uint16_t)(I_ACT + i), kb((uint16_t)(0x2388u + i)));
	if (pw(0xAEA0) != 0) { psw(0xAEA0, (uint16_t)(pw(0xAEA0) - 1u)); psb(0xAE9E, 1); }
	if (pb(I_SAY)) { scene(9); warn_tmr(4, 0x64); }
	switch (pb(SCENE)) {
	case 1: s_again(); break;
	case 2: s_start(); break;
	case 3: s_fast(); break;
	case 4: s_search(); break;
	case 5: s_full(); break;
	case 6: s_slot(); break;
	case 7: s_steer(); break;
	case 8: s_guide(); break;
	case 9: s_say(); break;
	default: s_none(); break;
	}
}

/* ------------------------------------------------------------ 남은 거리 [AE9C] 0–F */

#define D_Y0    0xAE91u    /* 기준 옆 거리 (탐지 모듈이 넣는다) */
#define D_AXIS  0xAE93u
#define D_Y     0xAE94u
#define D_X     0xAE96u
#define D_LEFT  0xAE98u    /* 남은 거리 */
#define D_ALL   0xAE9Au    /* 처음 거리 */

static int16_t ps(uint16_t a) { return (int16_t)pw(a); }
static uint16_t gap(int16_t a, int16_t b) { return (uint16_t)(a < b ? b - a : a - b); }
static uint16_t side_left(void)                /* 옆으로 남은 거리: 같은 쪽이면 차이, 다른 쪽이면 합 */
{
	return pb(I_SIDE) == 1 ? gap(ps(D_Y), ps(D_Y0)) : (uint16_t)(pw(D_Y0) + pw(D_Y));
}
static int16_t back_line(void) { return (int16_t)(uint16_t)(0u - pw(D_Y0) - 0x12Cu); }

void f4_bbc9(int16_t x, int16_t y, uint8_t axis) { psw(D_X, (uint16_t)x); psw(D_Y, (uint16_t)y); psb(D_AXIS, axis); }

void f4_baf9(uint8_t move)                     /* 새 도막: 처음 거리를 잡는다. move 1 전진 2 후진 0 첫 도막 */
{
	uint16_t d;
	pclr(W_B1, 0x10);
	if (pb(D_AXIS) == 1) {
		if (move == 1) d = 0xFA0;
		else if (move == 2) d = side_left();
		else { d = f4_99f0(); pset(W_B1, 0x10); }
	} else if (pb(D_AXIS) == 2) {
		d = 0;
	} else {
		int16_t e[2], to;
		f5_9ffe(e);
		to = move == 1 || move == 2 ? back_line() : (int16_t)f5_a622();
		d = gap(e[0], to);
	}
	psw(D_ALL, d);
	psw(D_LEFT, d);
}
static void left_out(uint8_t move)
{
	if (move == 1) {
		uint16_t v = f4_9a06();
		if ((int16_t)v > 0) { psw(D_ALL, v); pset(W_B1, 0x10); }
	} else if (move == 2) {
		if (f4_99a2() > 1) {
			psw(D_LEFT, side_left());
			if (pw(D_LEFT) > pw(D_ALL)) psw(D_LEFT, pw(D_ALL));
			pclr(W_B1, 0x10);
		}
	} else {
		pset(W_B1, 0x10);
	}
	if (pb(W_B1) & 0x10) {
		uint16_t v = f4_99f0();
		psw(D_LEFT, (int16_t)v > 0 ? v : 0);
	}
}
static void left_in(uint8_t move)
{
	int16_t e[2], x = ps(D_X), b;
	f5_9ffe(e);
	b = back_line();
	psw(D_LEFT, 0);
	if (move == 1) {
		if (x < b) psw(D_LEFT, gap(b, x));
		if (x < e[0]) psw(D_LEFT, pw(D_ALL));
	} else if (move == 2) {
		if (x > e[0]) psw(D_LEFT, gap(x, e[0]));
		if (x > b) psw(D_LEFT, pw(D_ALL));
	} else if (x > e[0]) {
		psw(D_LEFT, gap(x, e[0]));
	}
}
void f4_bbda(uint8_t move)
{
	if (pb(I_DIST) == 0) return;
	if (pb(D_AXIS) == 1) left_out(move);
	else if (pb(D_AXIS) == 2) psw(D_LEFT, 0);
	else left_in(move);
	psb(0xAE9C, pw(D_ALL) == 0 ? 0 : (uint8_t)(pw(D_LEFT) * 0x0Fu / pw(D_ALL)));
}

/* ------------------------------------------------------------ 505 B0 (F4:BECB) */

uint8_t f4_bfa9(void)                          /* 화면의 단계: 1 처음 화면, FF 그 뒤, 0 없음 */
{
	uint8_t p = pb(PIC);
	return p == 0x21 || (p >= 1 && p <= 4) ? 1 : p > 4 ? 0xFF : 0;
}
void f4_bfd6(void) { psb(0xAEB2, 1); }         /* 취소했다 */
void f4_bfe2(void) { if (pb(0xAEB2) == 1) psb(0xAEB2, 0); }

void hmi_send(void)
{
	/* 말 번호 → 505 부호. FF = 계속, 3 = 네 번 */
	static const uint8_t code[0x22] = {
		0, 0x1E, 0, 0x20, 0x1E, 0x1E, 0x22, 0x1E, 0x1E, 0x1F, 0x1F, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E,
		0x1E, 0x1E, 0x1E, 0x1C, 0x1C, 0x1E, 0x1E, 0x1F, 0x1F, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1C, 0x1E };
	uint8_t pic = pb(PIC), say = pb(I_SAY), c = say < 0x22 ? code[say] : 0;
	if (c == 0x22) ksb(0x1189, 0xFF);
	else if (c != 0 && c != 0x20) ksb(0x1189, 3);
	if (pb(0xAEB2) != 0) {
		if (sw_8223() == 0) {                                         /* 취소 알림이 끝났다 */
			psb(PIC, 0);
			scene(0);
			pic = c = 0;
			f4_bfe2();
			warn_tmr(2, 0x64);
		} else {
			c = 0x1E;
			ksb(0x1189, 3);
		}
	}
	if (c != 0) { can_net_9f1c(c, kb(0x1189)); warn_hmi(c); }
	else { can_net_9efa(pic); warn_hmi(pic); }
}
