/* 주차: 탐지·조향 모듈의 결과를 읽기만 하는 함수.
 *
 * 결과 줄은 79h 바이트이고 +1 부터 16비트 네 개가 목표 점, +10 이 0 이 아니면 자리가 있다.
 *   330C 오른쪽 평행, 3293 왼쪽 평행, 30AF + 79h×i 왼쪽 직각 둘, 31A1 + 79h×i 오른쪽 직각 둘
 */
#include "can_net.h"
#include "geo.h"
#include "nv_mem.h"
#include "park.h"
#include "park_mem.h"
#include "spas_ext.h"


uint8_t f7_acf8(void) { return kb(0xBB55) & 1; }
uint8_t f7_ad09(void) { return (kb(0xBB55) & 2) != 0; }
uint8_t f7_af3f(uint8_t which)                 /* 지금 줄 */
{
	if (which == 0) return kb(0xBB50);
	if (which == 1) return kb(0xBB4F);
	spas_bgnd(0x7DEF57u);
	return 0xFF;
}
uint8_t f7_af9e(uint8_t which)                 /* 앞 줄 */
{
	if (which == 0) return kb(0xBB54);
	if (which == 1) return kb(0xBB53);
	spas_bgnd(0x7DEFB6u);
	return 0;
}
uint16_t f7_ac8a(uint8_t which, uint8_t i)
{
	if (i >= 2) return 0;
	if (which > 1) { spas_bgnd(0x7DECB2u); return 0; }
	return (uint16_t)((which ? 0x31A1 : 0x30AF) + 0x79 * i);
}
/* 탐지 결과의 자리 네 값 (geo_f8.c 의 f8_b76d 등이 바이트 줄로 준다) */
static void val(const uint8_t b[8], int16_t p[4]) { for (int i = 0; i < 4; i++) p[i] = (int16_t)b16(b + 2 * i); }
void goal_b76d(int16_t p[4]) { uint8_t b[8]; f8_b76d(b); val(b, p); }
void goal_b78c(int16_t p[4]) { uint8_t b[8]; f8_b78c(b); val(b, p); }
void goal_b7ab(uint8_t i, int16_t p[4]) { uint8_t b[8]; for (int k = 0; k < 4; k++) b16s(b + 2 * k, (uint16_t)p[k]); f8_b7ab(i, b); val(b, p); }   /* i 가 틀리면 p 는 그대로 */
void goal_b7d7(uint8_t i, int16_t p[4]) { uint8_t b[8]; for (int k = 0; k < 4; k++) b16s(b + 2 * k, (uint16_t)p[k]); f8_b7d7(i, b); val(b, p); }

/* F1:BB1E: 만든 길에서 at 이 가리키는 점. [2404] = 2 면 왼쪽이라 옆 방향의 부호를 바꾼다 */
static void path_point(uint16_t at, int16_t o[2])
{
	uint16_t a = kw(at);
	o[0] = o[1] = 0;
	if (a < 0x2398 || a > 0x243D) return;                             /* 길 만들기 모듈(F1:B782)이 주소를 넣기 전. 원본은 켤 때 늘 넣는다 */
	o[0] = (int16_t)kw(a);
	o[1] = (int16_t)kw((uint16_t)(a + 2));
	if (kb(0x2404) == 2) o[1] = (int16_t)-o[1];
}
void f5_9fd9(int16_t o[2]) { path_point(0x243B, o); }                 /* 목표 */
void f5_9ffe(int16_t o[2]) { path_point(0x2435, o); }                 /* 마지막 점 */
uint8_t f5_a023(void) { return kb(0x242E); }                          /* 들어가는 길을 만들었다 */
uint8_t f5_a033(void) { return kb(0xAEC6); }
uint16_t f5_a622(void) { return kb(0xAEB3) == 1 ? (uint16_t)(n8((uint16_t)(n16(NV_BASEP) + 0x45Bu)) << 8 | n8((uint16_t)(n16(NV_BASEP) + 0x45Cu))) : 0; }

/* 직각(F4). [3404] 가 1 이면 E6, 아니면 E7·F4 쪽 값을 본다 */
uint8_t f4_99a2(void) { return kb(0x2A33); }
uint8_t f4_99b3(void) { return f9_b371() ? kb(0x18CA) : kb(0xAE8E); }
uint8_t f4_99ca(void) { return (kb(0xAE87) & 0x40) != 0; }
uint8_t f4_99de(void) { return kb(0x18C9); }
uint8_t f4_99e8(void) { return kb(0x1BE9); }
uint16_t f4_99f0(void) { return f9_b371() ? kw(0x18D4) : kw(0x1BDA); }
uint16_t f4_9a06(void)                         /* 새 값이면 그 값, 읽으면 표시를 지운다 */
{
	if ((kb(0xAE87) & 1) == 0) return 0;
	*km(0xAE87) &= 0xFEu;
	return kw(0xAE88);
}
uint8_t f4_9a26(void) { uint8_t v = f9_b371() ? kb(0x18D1) : kb(0x1BE8); return v == 1 ? 2 : v == 0xFF ? 1 : 0; }
uint8_t f4_9a63(void)
{
	uint8_t s = kb(0x1B85);
	return (kb(0x1BC7) == 3 || (s >= 1 && s <= 4)) && (kb(0xAE87) & 4) != 0;          /* E7:BD27 */
}
uint8_t f4_9e85(void) { return 1; }

/* 차가 가는 방향: 1 앞, FF 뒤, 0 모름. BB43 = 구하는 법(사양): 2 3 은 F6:A832 가 정한 BB38, 1 은 R 단, 0 은 바퀴로 짐작한 33BB */
uint8_t f6_a646(void)
{
	uint8_t k = f7_bc73(), run = f9_b38f(), v = k == 2 || k == 4 ? f5_a023() : k == 3 || k == 5 ? f4_99b3() : 0;
	return v != 0 && run == 0;
}
uint8_t f6_a3cd_2(void)
{
	uint8_t v;
	switch (kb(0xBB43)) {
	case 1: return can_a289() ? 0xFF : 1;
	case 2:
	case 3:
		v = can_a312();
		return v == 1 ? 1 : v == 2 ? 0xFF : 0;
	default: return f6_a646() ? 1 : kb(0x33BB);                        /* F8:8C4B */
	}
}
uint8_t f6_a8e0(void) { return kb(0xBB43) == 2 || kb(0xBB43) == 3 ? kb(0xBB38) : f6_a3cd_2(); }
uint8_t f6_a8fe(void) { return kb(0x33BB) != 0 || kb(0xBB43) != 0; }

/* 주차에 쓰는 모듈 아홉이 사양을 다 읽었나. */
uint8_t park_all_ready(void)
{
	uint8_t v = 1;
	if (turn_ready() == 0) v = 0;
	if (kb(0xA42A) != 1) v = 0;                                 /* E2:8804 */
	if (kb(0xBB61) != 1) v = 0;                                 /* F8:B826 */
	if (f9_b365() == 0) v = 0;
	if (kb(0xAEB3) != 1) v = 0;                                 /* F5:A611 */
	if (kb(0xBB47) != 1) v = 0;                                 /* F7:8313 */
	if (kb(0xBB44) != 1) v = 0;                                 /* F6:ACFE */
	if (kb(0xBB4C) != 1) v = 0;                                 /* F7:ACEC */
	if (kb(0xAE86) != 1) v = 0;                                 /* F4:9A57 */
	return v;
}
