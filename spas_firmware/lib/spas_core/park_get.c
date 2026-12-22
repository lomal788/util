/* 주차: 탐지·조향 모듈의 결과를 읽기만 하는 함수. 그 모듈을 옮기기 전에는 mod_ram 이 0 이라 "자리 없음" 이다
 *
 * 결과 줄은 79h 바이트이고 +1 부터 16비트 네 개가 목표 점, +10 이 0 이 아니면 자리가 있다.
 *   330C 오른쪽 들어가기, 3293 왼쪽 들어가기, 30AF + 79h×i 왼쪽 나가기 둘, 31A1 + 79h×i 오른쪽 나가기 둘
 */
#include "can_net.h"
#include "nv_mem.h"
#include "park.h"
#include "park_mem.h"
#include "spas_ext.h"

static void row(uint16_t a, int16_t p[4]) { for (int i = 0; i < 4; i++) p[i] = (int16_t)xw((uint16_t)(a + 1 + 2 * i)); }

uint8_t f7_acf8(void) { return xb(0xBB55) & 1; }
uint8_t f7_ad09(void) { return (xb(0xBB55) & 2) != 0; }
uint8_t f7_af3f(uint8_t which)                 /* 지금 줄 */
{
	if (which == 0) return xb(0xBB50);
	if (which == 1) return xb(0xBB4F);
	spas_bgnd(0x7DEF57u);
	return 0xFF;
}
uint8_t f7_af9e(uint8_t which)                 /* 앞 줄 */
{
	if (which == 0) return xb(0xBB54);
	if (which == 1) return xb(0xBB53);
	spas_bgnd(0x7DEFB6u);
	return 0;
}
uint16_t f7_ac8a(uint8_t which, uint8_t i)
{
	if (i >= 2) return 0;
	if (which > 1) { spas_bgnd(0x7DECB2u); return 0; }
	return (uint16_t)((which ? 0x31A1 : 0x30AF) + 0x79 * i);
}
void f8_b76d(int16_t p[4]) { row(0x330C, p); }
void f8_b78c(int16_t p[4]) { row(0x3293, p); }
void f8_b7ab(uint8_t i, int16_t p[4]) { if (i >= 2) spas_bgnd(0x7E37D2u); else row(f7_ac8a(1, i), p); }        /* i 가 틀리면 p 는 그대로 */
void f8_b7d7(uint8_t i, int16_t p[4]) { if (i >= 2) spas_bgnd(0x7E37FDu); else row(f7_ac8a(0, i), p); }

/* F1:BB1E: 만든 길에서 at 이 가리키는 점. [2404] = 2 면 왼쪽이라 옆 방향의 부호를 바꾼다 */
static void path_point(uint16_t at, int16_t o[2])
{
	uint16_t a = xw(at);
	o[0] = o[1] = 0;
	if (a < 0x2398 || a > 0x243D) return;                             /* 길 만들기 모듈(F1:B782)이 주소를 넣기 전. 원본은 켤 때 늘 넣는다 */
	o[0] = (int16_t)xw(a);
	o[1] = (int16_t)xw((uint16_t)(a + 2));
	if (xb(0x2404) == 2) o[1] = (int16_t)-o[1];
}
void f5_9fd9(int16_t o[2]) { path_point(0x243B, o); }                 /* 목표 */
void f5_9ffe(int16_t o[2]) { path_point(0x2435, o); }                 /* 마지막 점 */
uint8_t f5_a023(void) { return xb(0x242E); }                          /* 들어가는 길을 만들었다 */
uint8_t f5_a033(void) { return xb(0xAEC6); }
uint16_t f5_a622(void) { return xb(0xAEB3) == 1 ? (uint16_t)(n8((uint16_t)(n16(NV_BASEP) + 0x45Bu)) << 8 | n8((uint16_t)(n16(NV_BASEP) + 0x45Cu))) : 0; }

/* 나가기(F4). [3404] 가 1 이면 E6, 아니면 E7·F4 쪽 값을 본다 */
uint8_t f4_99a2(void) { return xb(0x2A33); }
uint8_t f4_99b3(void) { return f9_b371() ? xb(0x18CA) : xb(0xAE8E); }
uint8_t f4_99ca(void) { return (xb(0xAE87) & 0x40) != 0; }
uint8_t f4_99de(void) { return xb(0x18C9); }
uint8_t f4_99e8(void) { return xb(0x1BE9); }
uint16_t f4_99f0(void) { return f9_b371() ? xw(0x18D4) : xw(0x1BDA); }
uint16_t f4_9a06(void)                         /* 새 값이면 그 값, 읽으면 표시를 지운다 */
{
	if ((xb(0xAE87) & 1) == 0) return 0;
	*mod_mem(0xAE87) &= 0xFEu;
	return xw(0xAE88);
}
uint8_t f4_9a26(void) { uint8_t v = f9_b371() ? xb(0x18D1) : xb(0x1BE8); return v == 1 ? 2 : v == 0xFF ? 1 : 0; }
uint8_t f4_9a63(void)
{
	uint8_t s = xb(0x1B85);
	return (xb(0x1BC7) == 3 || (s >= 1 && s <= 4)) && (xb(0xAE87) & 4) != 0;          /* E7:BD27 */
}
uint8_t f4_9e85(void) { return 1; }

/* 정밀 탐지(F6). BB43 은 그 단계 */
uint8_t f6_a646(void)
{
	uint8_t k = f7_bc73(), run = f9_b38f(), v = k == 2 || k == 4 ? f5_a023() : k == 3 || k == 5 ? f4_99b3() : 0;
	return v != 0 && run == 0;
}
uint8_t f6_a3cd_2(void)
{
	uint8_t v;
	switch (xb(0xBB43)) {
	case 1: return can_a289() ? 0xFF : 1;
	case 2:
	case 3:
		v = can_a312();
		return v == 1 ? 1 : v == 2 ? 0xFF : 0;
	default: return f6_a646() ? 1 : xb(0x33BB);                        /* F8:8C4B */
	}
}
uint8_t f6_a8e0(void) { return xb(0xBB43) == 2 || xb(0xBB43) == 3 ? xb(0xBB38) : f6_a3cd_2(); }
uint8_t f6_a8fe(void) { return xb(0x33BB) != 0 || xb(0xBB43) != 0; }

/* 주차에 쓰는 모듈 아홉이 사양을 다 읽었나. 옮기지 않은 모듈의 표시는 up_ready 가 답한다(대역은 1 = 기다리지 않는다) */
uint8_t park_all_ready(void)
{
	uint8_t v = 1;
	if (turn_ready() == 0) v = 0;
	if (up_ready(0xA42A) == 0) v = 0;                                 /* E2:8804 */
	if (up_ready(0xBB61) == 0) v = 0;                                 /* F8:B826 */
	if (f9_b365() == 0) v = 0;
	if (up_ready(0xAEB3) == 0) v = 0;                                 /* F5:A611 */
	if (up_ready(0xBB47) == 0) v = 0;                                 /* F7:8313 */
	if (up_ready(0xBB44) == 0) v = 0;                                 /* F6:ACFE */
	if (up_ready(0xBB4C) == 0) v = 0;                                 /* F7:ACEC */
	if (up_ready(0xAE86) == 0) v = 0;                                 /* F4:9A57 */
	return v;
}
