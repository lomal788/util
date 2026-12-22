/* 주차(SPAS) 상태 기계(park_*.c) ↔ 원본 비교: 함수 단위 (test_main.c 가 포함한다)
 *
 * pas_cases.inc 의 무작위 상태에 주차 쪽 RAM(모드·조향 진행·MDPS·화면)과 탐지·조향 모듈의 결과 RAM(mod_ram)을 더해 원본과 C 에 똑같이 넣고,
 * RAM 대응표 전체·대응표 밖 쓰기·돌려준 값·부른 대역(탐지·조향 모듈)과 인자·BGND 주소·표시등 출력(PTP b7 b6)을 견준다.
 */
#include "park.h"
#include "park_mem.h"

static uint8_t s_open, s_led[2];              /* PM7, AN6 AN8 */
static uint8_t few(void) { return (uint8_t)(rnd() % 10 ? rnd() % 4 : rnd()); }
static uint8_t flag(unsigned n) { return (uint8_t)(rnd() % n == 0); }
static void mask_dem(void)                    /* 고장은 많아야 셋. 무작위 행이 많으면 마스크가 늘 꽉 찬다 */
{
	for (unsigned v = 0; v < DEM_ROWS; v++) ew8((uint16_t)(0x2261 + 3 * v), 0);
	if (rnd() % 2) return;
	for (unsigned n = 1 + rnd() % 3; n; n--) ew8((uint16_t)(0x2261 + 3 * (rnd() % DEM_ROWS)), 4);
}
static void s_base(int k)
{
	static const uint8_t way[] = { 0, 2, 2, 3, 3, 4, 4, 5, 5, 1 };
	p_base(k);
	mask_dem();
#define X(a, n, name) for (int i = 0; i < (n); i++) ew8((uint16_t)(0x##a + i), few());
	PARK_RAM_LIST(X)
#undef X
	/* 사양: 차속 문턱·시간 */
	ew8(0x136A, (uint8_t)(rnd() % 16 != 0));
	ew8(0x1376, (uint8_t)(rnd() % 3)); ew8(0x1377, (uint8_t)(rnd() % 12 ? rnd() % 2 : 2)); ew8(0x136F, (uint8_t)(rnd() % 3)); ew8(0x1370, (uint8_t)(rnd() % 2)); ew8(0x1364, flag(8));
	for (uint16_t o = 0x33B; o <= 0x340; o++) p_nv(o, (uint8_t)(rnd() % 24 ? 3 + rnd() % 28 : 0xFA + rnd() % 6));
	for (uint16_t o = 0x341; o <= 0x343; o++) p_nv(o, (uint8_t)(rnd() % 3 ? rnd() % 8 : 0xFC + rnd() % 4));
	p_nv(0x345, (uint8_t)(rnd() % 2)); p_nv(0x347, (uint8_t)(rnd() % 6)); p_nv(0x22A, (uint8_t)(rnd() % 6));
	for (uint16_t o = 0x5DC; o <= 0x5DF; o++) p_nv(o, (uint8_t)(20 + rnd() % 60));
	for (uint16_t o = 0x407; o <= 0x410; o++) p_nv(o, few());
	p_nv(0x45B, (uint8_t)(rnd() % 3 ? 0xFF : 0)); p_nv(0x45C, (uint8_t)rnd());
	p_nv(0x5E8, few()); p_nv(0x5E9, few()); p_nv(0x5ED, few());
	/* CAN */
	static const uint16_t cb[] = { 0x2A4A, 0x2A5E, 0x2A5F, 0x2A76, 0x2A77, 0x2A78, 0x2A79, 0x2A7A, 0x2A7B, 0x2A7C };
	for (unsigned i = 0; i < sizeof cb / 2; i++) ew8(cb[i], flag(12));
	ew8(0x2A4B, (uint8_t)(rnd() % 5)); ew8(0x2A60, (uint8_t)(rnd() % 6 ? PICK(0, 5, 6, 7, 8) : rnd() % 18)); ew8(0x2A61, (uint8_t)(rnd() % 2)); ew8(0x2A7F, (uint8_t)(rnd() % 2));
	ew8(0x2A80, (uint8_t)(rnd() % 3 == 0)); ew8(0x2A81, (uint8_t)(rnd() % 3 == 0)); ew8(0x2A8C, (uint8_t)(rnd() % 9)); ew8(0x2A65, (uint8_t)(rnd() % 4));
	ew16(0x2A84, (uint16_t)(rnd() % 3 ? rnd() % 0x400 : rnd())); ew16(0x2A88, (uint16_t)(rnd() % 3 ? rnd() % 0x400 : rnd())); ew8(0x2A97, (uint8_t)(rnd() % 7));
	{ unsigned v = rnd() % 0x360; ew8(0x2A7D, (uint8_t)(rnd() % 3 ? v * 10 >> 8 : rnd() % 40 << 2)); }
	if (rnd() % 2) ew16(0x2A7D, (uint16_t)(100 * (eb((uint16_t)(NV_IMG_LO + 0x33B + rnd() % 6)) + rnd() % 5) + rnd() % 3 - 1));
	/* 스위치 */
	s_open = (uint8_t)(rnd() & 1); s_led[0] = (uint8_t)(rnd() % 3 ? p_edge(PICK(0x28, 0x58, 0x5E)) : rnd()); s_led[1] = (uint8_t)(rnd() % 3 ? p_edge(PICK(0x28, 0x58, 0x5E)) : rnd());
	for (uint16_t a = 0x3392; a <= 0x3393; a++) ew8(a, (uint8_t)((rnd() & 0xE0) | (rnd() % 3 ? 7 : rnd() % 9)));
	ew8(0x3388, (uint8_t)rnd()); ew8(0x3389, (uint8_t)(rnd() % 2 ? rnd() : rnd() & rnd())); ew8(0x338A, (uint8_t)(rnd() % 3 == 0)); ew8(0x3390, (uint8_t)(rnd() % 3 ? rnd() % 4 : 0x49 + rnd() % 4));
	ew8(0x3394, (uint8_t)(rnd() % 6 != 0)); ew8(0x3395, (uint8_t)(rnd() % 6 != 0)); ew8(0x338B, (uint8_t)(rnd() % 2));
	for (uint16_t a = 0x1860; a <= 0x1863; a++) ew8(a, few());
	/* 모드 */
	ew8(K_MODE, (uint8_t)(rnd() % 24 ? PICK(0, 1, 2, 3, 4, 4, 5, 5, 7, 8, 9, 0x0B, 0x0B, 0x0B) : rnd() % 13)); ew8(K_PREV, (uint8_t)(rnd() % 3 ? eb(K_MODE) : rnd() % 12));
	for (uint16_t a = K_F55; a <= K_F5B; a++) ew8(a, (uint8_t)(rnd() % 2 ? rnd() : rnd() & rnd()));
	if (rnd() % 2) ew8(K_F58, (uint8_t)(eb(K_F58) & 0xD0));
	ew8(K_STAGE, (uint8_t)(rnd() % 12 ? rnd() % 3 : 3)); ew8(K_STAGEC, (uint8_t)(rnd() % 3)); ew8(K_PRESS, (uint8_t)(rnd() % 8 ? rnd() % 5 : rnd())); ew8(K_GUIDE, (uint8_t)(rnd() % 4)); ew8(K_AXIS, (uint8_t)(rnd() % 3));
	ew8(K_TRY, (uint8_t)(rnd() % 13)); ew8(K_TRYT, (uint8_t)(10 * eb(K_TRY) + rnd() % 4 - 1)); ew8(K_MOVE, (uint8_t)(rnd() % 4)); ew8(K_STEER, (uint8_t)(rnd() % 2));
	ew8(K_FAULT, flag(6)); ew8(K_LAMP, flag(4)); ew8(K_SAY, (uint8_t)(rnd() % 0x23));
	ew8(0x2388, (uint8_t)(rnd() % 2)); ew8(0x238F, (uint8_t)(rnd() % 3 ? 0 : rnd() % 0x23));
	for (uint16_t a = 0x2389; a <= 0x2397; a++) if (a != 0x238F) ew8(a, (uint8_t)(rnd() % 16 ? rnd() % 2 : rnd() % 4));
	if (rnd() % 6 == 0) ew8(0x238E, 2);                                /* 나가기 표시: 상태 기계는 0 1 만 넣지만 화면 쪽은 2 도 본다 */
	ew8(0x1086, (uint8_t)(rnd() % 3)); ew8(0x1087, (uint8_t)(rnd() % 3));
	/* 종류와 시간 */
	ew8(W_KIND, way[rnd() % (rnd() % 16 ? 9 : 10)]); ew16(W_SPEED, (uint16_t)(rnd() % 4 ? ew(0x2A7D) : rnd() % 2 ? rnd() % 3 : rnd()));
	ew8(W_F60, (uint8_t)(rnd() & 0x1F)); ew8(W_F5F, (uint8_t)(rnd() % 4)); ew16(W_STOPT, (uint16_t)(rnd() % 3 ? rnd() % 3 : rnd())); ew16(W_ALLT, (uint16_t)(rnd() % 3 ? 1 + rnd() % 3 : 0));
	/* 조향 진행과 MDPS */
	ew8(S_STEP, (uint8_t)(rnd() % 16 ? rnd() % 4 : rnd() % 6)); ew8(S_WHY, (uint8_t)(rnd() % 13)); ew8(S_KIND, (uint8_t)(rnd() % 12 ? 1 + rnd() % 2 : rnd() % 5)); ew8(0x342B, (uint8_t)(rnd() % 12 ? rnd() % 3 : 3)); ew8(0x342A, (uint8_t)(rnd() % 3)); ew8(0x340E, flag(6));
	ew8(0x340F, (uint8_t)(rnd() % 8 != 0));
	for (uint16_t a = 0x3411; a <= 0x3423; a = (uint16_t)(a + 6)) { ew8(a, (uint8_t)(rnd() % 2)); ew16((uint16_t)(a + 1), (uint16_t)(1 + 5 * (rnd() % 3))); ew8((uint16_t)(a + 3), (uint8_t)(rnd() % 3)); ew16((uint16_t)(a + 4), (uint16_t)(1 + rnd() % 3)); }
	for (uint16_t a = 0x12C6; a <= 0x12C9; a++) ew8(a, (uint8_t)(rnd() % 14));
	ew16(0x12CA, (uint16_t)(rnd() % 600)); ew16(0x12CC, (uint16_t)(rnd() % 400 - 200));
	for (uint16_t a = 0x12CE; a <= 0x12D1; a++) ew8(a, (uint8_t)(rnd() % 6));
	ew8(L_STEP, (uint8_t)(rnd() % 16 ? rnd() % 8 : rnd() % 10)); ew8(L_SUB, (uint8_t)(rnd() % 10 ? rnd() % 2 : 2)); ew8(L_TMR, (uint8_t)(rnd() % 4 ? rnd() % 8 : 0xFF)); ew8(0x35AC, (uint8_t)(rnd() % 11)); ew8(0x35AE, (uint8_t)(rnd() % 3)); ew8(0x35A8, (uint8_t)(rnd() % 4 != 0));
	ew8(L_WHY, (uint8_t)(rnd() % 3 ? 0 : rnd() % 14)); ew8(L_GO, (uint8_t)(rnd() % 3 != 0)); ew8(0xBB74, (uint8_t)(rnd() % 12 ? 1 : rnd() % 3)); ew8(0xAC64, (uint8_t)(rnd() % 12 ? rnd() % 3 : 3));
	/* 조향 시험 */
	ew8(0x1332, (uint8_t)(rnd() & 0x7F)); ew8(0x1333, (uint8_t)(rnd() % 11)); ew16(0x1334, (uint16_t)rnd());
	{
		unsigned n = 2 + rnd() % 9, t = 0;
		ew8(0x35CB, (uint8_t)n); ew8(0x35CA, (uint8_t)(rnd() % (n - 1)));
		for (unsigned i = 0; i < 10; i++) { ew16((uint16_t)(0x35CC + 4 * i), (uint16_t)t); ew16((uint16_t)(0x35CE + 4 * i), (uint16_t)(rnd() % 4 ? rnd() % 9000 - 4500 : rnd())); t += rnd() % 12 ? rnd() % 200 : 0; }
		ew16(0x35C6, (uint16_t)(ew((uint16_t)(0x35CC + 4 * eb(0x35CA))) + rnd() % 210)); ew16(0x35C8, (uint16_t)rnd());
	}
	/* 다른 모듈의 결과 */
	for (int r = 0; r < 6; r++) {
		uint16_t p = (uint16_t)(r < 4 ? 0x30AF + 0x79 * r : r == 4 ? 0x3293 : 0x330C);
		for (int i = 0; i < 4; i++) ew16((uint16_t)(p + 1 + 2 * i), (uint16_t)(rnd() % 1200 - 600));
		ew8((uint16_t)(p + 0x10), (uint8_t)(rnd() % 2));
	}
	for (uint16_t a = 0xBB4F; a <= 0xBB54; a++) ew8(a, (uint8_t)(rnd() % 12 ? rnd() % 2 : rnd() % 4));
	ew8(0xBB55, (uint8_t)rnd()); ew16(0xBB48, (uint16_t)rnd()); ew16(0xBB4A, (uint16_t)(rnd() % 3 ? rnd() % 1200 - 600 : rnd())); ew8(0x33BB, (uint8_t)(rnd() % 2)); ew8(0xBB43, (uint8_t)(rnd() % 5)); ew8(0xBB38, (uint8_t)(rnd() % 3));
	for (uint16_t a = 0x2398; a <= 0x2440; a++) ew8(a, few());
	for (uint16_t a = 0x23D8; a <= 0x23EC; a = (uint16_t)(a + 2)) ew16(a, (uint16_t)(rnd() % 1200 - 600));
	ew16(0x243B, 0x23E8); ew16(0x2439, 0x23EC); ew16(0x2437, 0x23DC); ew16(0x2435, 0x23D8);
	ew8(0x2404, (uint8_t)(rnd() % 3)); ew8(0x242E, (uint8_t)(rnd() % 2)); ew8(0xAEC6, (uint8_t)(rnd() % 3 ? 1 : 0));
	for (uint16_t a = 0x18C9; a <= 0x18D5; a++) ew8(a, few());
	for (uint16_t a = 0x1B85; a <= 0x1BE9; a++) ew8(a, few());
	ew8(0x18D1, (uint8_t)PICK(0, 1, 0xFF, 2)); ew8(0x1BE8, (uint8_t)PICK(0, 1, 0xFF, 2)); ew8(0x1BE9, (uint8_t)(rnd() % 2)); ew8(0x18C9, (uint8_t)(rnd() % 3)); ew8(0x18CA, (uint8_t)(rnd() % 2)); ew8(0x2A33, (uint8_t)(rnd() % 4));
	ew16(0x18D4, (uint16_t)(rnd() % 3 ? rnd() % 900 : rnd())); ew16(0x1BDA, (uint16_t)(rnd() % 3 ? rnd() % 900 : rnd())); ew16(0xAE88, (uint16_t)(rnd() % 3 ? rnd() % 900 : rnd()));
	if (rnd() % 6 == 0) { ew16(0x18D4, (uint16_t)(rnd() % 3)); ew16(0x1BDA, (uint16_t)(rnd() % 3)); ew16(0xAE88, (uint16_t)(rnd() % 3)); }
	ew8(0xAE87, (uint8_t)rnd()); ew8(0xAE8E, (uint8_t)(rnd() % 2)); ew8(0xAE8F, few());
	static const uint16_t rd[] = { 0xA42A, 0xBB61, 0xAEB3, 0xBB47, 0xBB44, 0xBB4C, 0xAE86 };
	{ int all = rnd() % 2; for (int i = 0; i < 7; i++) ew8(rd[i], (uint8_t)(all || rnd() % 6 ? 1 : rnd() % 3)); if (all) { ew8(0xBB74, 1); ew8(0xAC64, 1); } }
	/* 화면 */
	ew8(0xAE9D, (uint8_t)(rnd() % 11)); ew8(0x2ABA, (uint8_t)(rnd() % 3 ? rnd() % 6 : rnd() % 0x24));
	for (uint16_t a = 0x2ABB; a <= 0x2ACA; a++) ew8(a, (uint8_t)(rnd() % 12 ? rnd() % 2 : rnd() % 4));
	ew8(0x2AC2, (uint8_t)(rnd() % 3 ? 0 : rnd() % 0x24)); ew8(0x2AC7, (uint8_t)(rnd() % 6 != 0));
	ew16(0xAEA0, (uint16_t)(rnd() % 3 ? rnd() % 3 : rnd())); ew8(0xAE9F, (uint8_t)(rnd() % 4 ? eb(0x2AC2) : rnd() % 8)); ew8(0xAE9E, (uint8_t)(rnd() % 2)); ew8(0xAEB2, (uint8_t)(rnd() % 8 ? rnd() % 2 : 2)); ew8(0xAEAF, (uint8_t)(rnd() % 5)); ew8(0xAEAE, (uint8_t)(rnd() % 5)); ew8(0x1185, (uint8_t)(rnd() % 2));
	ew8(0xAE93, (uint8_t)(rnd() % 8 ? rnd() % 2 : rnd() % 4));
	for (uint16_t a = 0xAE91; a <= 0xAE9A; a = (uint16_t)(a + (a == 0xAE91 ? 3 : 2))) ew16(a, (uint16_t)(rnd() % 1200 - (a >= 0xAE98 ? 0 : 600)));
	if (rnd() % 8 == 0) ew16(0xAE9A, 0);
	ew8(0x116C, (uint8_t)(rnd() % 3)); ew8(0x116D, (uint8_t)(rnd() % 3 ? rnd() % 3 : 0xFF));
	/* 사양 부호·펄스 */
	ew8(0x1176, (uint8_t)(rnd() % 3)); ew8(0x1177, (uint8_t)(rnd() % 2)); ew8(0x1178, (uint8_t)(rnd() % 3 ? 0x30 + rnd() % 4 : rnd())); ew8(0x1179, (uint8_t)(rnd() % 3 ? 9 + rnd() % 4 : rnd()));
	ew8(0x117F, (uint8_t)(rnd() % 4)); ew8(0x1180, (uint8_t)(rnd() % 6));
	ew16(0x2A6A, (uint16_t)(rnd() % 12 ? rnd() % 4 ? rnd() % 0xFF : 0xF8 + rnd() % 7 : rnd()));
	ew16(0x117A, (uint16_t)(rnd() % 2 ? ew(0x2A6A) : rnd() % 0xFF)); ew16(0x117C, (uint16_t)((ew(0x2A6A) + (rnd() % 2 ? 0xFC : 0) - rnd() % 6) & 0x1FF)); ew8(0x117E, (uint8_t)(rnd() % 3 ? eb(NV_IMG_LO + 0x342) + rnd() % 3 - 1 : rnd()));
	/* 표시등 */
	ew8(0x361B, (uint8_t)(rnd() % 4 ? rnd() & 0xFC : rnd())); ew8(0x3611, (uint8_t)(rnd() % 6 != 0)); ew8(0x3612, (uint8_t)(rnd() % 3)); ew8(0x3613, flag(3)); ew8(0x3617, flag(3));
	ew8(0x3614, (uint8_t)(rnd() % 2)); ew8(0x3618, (uint8_t)(rnd() % 2)); ew8(0x3615, (uint8_t)(rnd() % 5)); ew8(0x3619, (uint8_t)(rnd() % 5));
	ew8(0x3616, (uint8_t)(rnd() % 2 ? 0xF0 + rnd() % 32 : PICK(0xE6, 0xE7, 0xE8, 0xF2, 0xF3, 0xF4, 0xF7, 0xF8, 0xF9))); ew8(0x361A, (uint8_t)(rnd() % 2 ? 0xF0 + rnd() % 32 : PICK(0xE6, 0xE7, 0xE8, 0xF2, 0xF3, 0xF4, 0xF7, 0xF8, 0xF9)));
	ew8(0x361C, (uint8_t)(rnd() % 12 ? rnd() % 5 : 5)); ew8(0x361D, (uint8_t)(rnd() % 12 ? rnd() % 5 : 5));
	if (rnd() % 3) ew8(0x2E36, (uint8_t)(0x82 + rnd() % 12));
	ew8(0x2E30, s_led[0]); ew8(0x2E2E, s_led[1]);
	if (rnd() % 8) { ew8(0x34FA, 2); ew8(0x34FB, 2); ew8(0x34FF, 1); ew8(0x3500, 2); }      /* mask_80a3 이 주차를 막지 않게 */
	if (rnd() % 2) ew8(P_MODE, (uint8_t)(1 + rnd() % 3));
	set_ret(EXT_F5_9F0B, (uint16_t)(rnd() % 2));
}
static void s_ports(void)
{
	p_ports();
	emu_atd_set(e, 6, (uint16_t)(s_led[0] << 4)); emu_atd_set(e, 8, (uint16_t)(s_led[1] << 4));
	emu_write_global(e, 0x2D0 + 2 * 6, s_led[0]); emu_write_global(e, 0x2D0 + 2 * 8, s_led[1]);
	hal_pc_ain_set(HAL_AIN_PAS_LED, s_led[0]); hal_pc_ain_set(HAL_AIN_SPAS_LED, s_led[1]);
	emu_port_input(e, 0x250, 0x80, s_open ? 0x80 : 0);
	hal_pc_din_set(HAL_IN_SPAS_SWITCH, !s_open);
}
static int s_after(const char *ctx)            /* 표시등 출력 */
{
	if (uc.ad != 0xB09B && uc.ad != 0xAD72 && uc.ad != 0x81AD) return 0;
	uint8_t o = emu_read_global(e, 0x258), c = (uint8_t)(hal_pc_dout_get(HAL_OUT_PAS_LED) << 7 | hal_pc_dout_get(HAL_OUT_SPAS_LED) << 6);
	if ((o & 0xC0) == c) return 0;
	printf("  [%s] PTP: 원본 %02X, C %02X\n", ctx, o & 0xC0, c);
	return 1;
}

/* ------------------------------------------------------------ 함수 표 */

static void op4(const int16_t *p, int n) { for (int i = 0; i < n; i++) ow(2 * i, (uint16_t)p[i]); }
static stop_in s_in;
static void s_stop(void)                       /* 입력 묶음 17바이트를 SCR 에 */
{
	stop_in *i = &s_in;
	i->go = (uint8_t)(rnd() % 5 != 0); i->near_end = (uint8_t)(rnd() % 3 != 0); i->still = (uint8_t)(rnd() % 2); i->rev = (uint8_t)(rnd() % 2); i->esc = flag(10); i->link = (uint8_t)(rnd() % 3); i->z6 = few();
	i->speed = (uint16_t)(rnd() % 3 ? 100 * eb((uint16_t)(0x12C6 + rnd() % 3)) + rnd() % 3 - 1 : rnd() % 3000); i->steer = (uint16_t)(rnd() % 20);
	i->x = (int16_t)(rnd() % 500 - 250); i->ang = (int16_t)(rnd() % 1500 - 750); i->goal = (int16_t)(rnd() % 2 ? i->x + (int)(rnd() % 3) - 1 : (int)(rnd() % 500) - 250);
	if (rnd() % 4 == 0) i->ang = (int16_t)((rnd() % 2 ? 1 : -1) * ((int)ew(0x12CA) + (int)(rnd() % 3) - 1));      /* 각도 한계의 바로 앞뒤 */
	if (rnd() % 40 == 0) i->ang = -32768;
	uint8_t b[17] = { i->go, i->near_end, i->still, i->rev, i->esc, i->link, i->z6, (uint8_t)(i->speed >> 8), (uint8_t)i->speed, (uint8_t)(i->steer >> 8), (uint8_t)i->steer,
		(uint8_t)((uint16_t)i->x >> 8), (uint8_t)i->x, (uint8_t)((uint16_t)i->ang >> 8), (uint8_t)i->ang, (uint8_t)((uint16_t)i->goal >> 8), (uint8_t)i->goal };
	for (int k = 0; k < 17; k++) ew8((uint16_t)(SCR + k), b[k]);
	uc.d = SCR;
}
/* F9:B177 의 절반: 조향 중이고 멈출 까닭이 없는 상태에서 ESC 신호만 하나(또는 없음) 켠다 */
static void s_calm(void)
{
	static const uint16_t esc[] = { 0x2A76, 0x2A77, 0x2A78, 0x2A79, 0x2A7A, 0x2A7B, 0x2A7C };
	if (rnd() % 2) return;
	ew8(S_STEP, 2); ew8(S_KIND, 1); ew8(0x340F, 1); ew8(0xBB74, 1); ew8(L_GO, 1); ew8(0x340E, 0); ew8(0x35AE, 1); ew8(0x342A, 1);
	ew16(0x12CC, 0x8000); ew16(0x12CA, 0x7FFF);
	for (uint16_t a = STOP_DB_STILL; a <= STOP_DB_SPEED; a = (uint16_t)(a + 6)) { ew8(a, 0); ew16((uint16_t)(a + 1), 9); ew8((uint16_t)(a + 3), 2); ew16((uint16_t)(a + 4), 9); }
	for (int i = 0; i < 7; i++) ew8(esc[i], 0);
	if (rnd() % 8) ew8(esc[rnd() % 7], 1);
}
#define SP2(id, PG, AD, FN) PF(id, PG, AD, aw(SCR); uc.on = 4, { int16_t p[2]; FN(p); op4(p, 2); })
#define SGOAL(id, PG, AD, SET, CALL) PF(id, PG, AD, SET; for (int i = 0; i < 8; i++) ew8((uint16_t)(SCR + i), 0xA5); uc.on = 8, { int16_t p[5]; memset(p, 0xA5, sizeof p); CALL; op4(p, 4); TEST_ASSERT_EQUAL_HEX16_MESSAGE(0xA5A5, p[4] & 0xFFFF, "네 개만 쓴다"); })
/* 스위치·조건 */
P0(82B1, 0xF8, 0x82B1, sw_init) P0(82E9, 0xF8, 0x82E9, sw_sample) P0(8389, 0xF8, 0x8389, sw_step) P0(838E, 0xF8, 0x838E, sw_slot13) P0(8269, 0xF8, 0x8269, sw_8269) P0(828B, 0xF8, 0x828B, sw_828b) P0(823B, 0xF8, 0x823B, sw_823b)
PR(8215, 0xF8, 0x8215, sw_8215) PR(8223, 0xF8, 0x8223, sw_8223) P0(8231, 0xF8, 0x8231, sw_8231) P0(8236, 0xF8, 0x8236, sw_8236) PF(83F6, 0xF8, 0x83F6, uc.d = ua[0] = rnd() % 3, rtb(sw_pas(ua[0]))) PF(8420, 0xF8, 0x8420, uc.d = ua[0] = rnd() % 3, rtb(sw_spas(ua[0])))
P0(B865, 0xF7, 0xB865, way_init) P0(B90D, 0xF7, 0xB90D, way_slot1) P0(B949, 0xF7, 0xB949, way_slot13) P0(B7CD, 0xF7, 0xB7CD, f7_b7cd) PR(B974, 0xF7, 0xB974, f7_b974) PR(BC73, 0xF7, 0xBC73, f7_bc73) PR(BC78, 0xF7, 0xBC78, f7_bc78) PR(BC89, 0xF7, 0xBC89, f7_bc89)
PF(BC9A, 0xF7, 0xBC9A, , rtw(f7_bc9a())) PR(BCC9, 0xF7, 0xBCC9, f7_bcc9) PR(BCDB, 0xF7, 0xBCDB, f7_bcdb) P0(BCED, 0xF7, 0xBCED, f7_bced) P0(BD00, 0xF7, 0xBD00, f7_bd00) PB(BE77, 0xF7, 0xBE77, f7_be77, 2) PB(BF7D, 0xF7, 0xBF7D, f7_bf7d, 6) PB(BF82, 0xF7, 0xBF82, f7_bf82, 2) P0(BFA3, 0xF7, 0xBFA3, f7_bfa3)
P0(F2_8000, 0xF2, 0x8000, turn_read) P0(F2_8042, 0xF2, 0x8042, turn_slot3) PR(F2_8056, 0xF2, 0x8056, turn_ready) P0(9B4E, 0xF4, 0x9B4E, wheel_stuck_step) P0(9BC7, 0xF4, 0x9BC7, code_step) P0(A604, 0xF4, 0xA604, comm_dtc_wait)
/* 모드 */
PB(80B9, 0xF1, 0x80B9, park_det, 13) SGOAL(8110, 0xF1, 0x8110, uc.d = ua[0] = rnd() % 3; aw(SCR), park_goal_in((uint8_t)ua[0], p)) SGOAL(8137, 0xF1, 0x8137, uc.d = ua[0] = rnd() % 3; aw(SCR), park_goal_out((uint8_t)ua[0], p))
PR(8174, 0xF1, 0x8174, park_turn) P0(8192, 0xF1, 0x8192, park_8192) P0(81A3, 0xF1, 0x81A3, park_81a3) P0(81AE, 0xF1, 0x81AE, park_81ae) P0(81F2, 0xF1, 0x81F2, park_side) P0(8339, 0xF1, 0x8339, park_screen) PF(8377, 0xF1, 0x8377, uc.d = rnd() & 0xFFFF, park_deny())
P0(878C, 0xF1, 0x878C, park_878c) P0(87A2, 0xF1, 0x87A2, park_init) P0(882E, 0xF1, 0x882E, park_inputs) P0(m8DCE, 0xF1, 0x8DCE, park_8dce) P0(9587, 0xF1, 0x9587, park_act) P0(9897, 0xF1, 0x9897, park_near) P0(9A0D, 0xF1, 0x9A0D, park_guide)
PR(9B29, 0xF1, 0x9B29, park_9b29) PR(9B65, 0xF1, 0x9B65, park_9b65) PR(9BA1, 0xF1, 0x9BA1, park_9ba1) PR(9BEC, 0xF1, 0x9BEC, park_9bec) PF(9C52, 0xF1, 0x9C52, , rtw(park_9c52())) PF(9CBD, 0xF1, 0x9CBD, , rtw(park_9cbd())) PF(9D2F, 0xF1, 0x9D2F, , rtw(park_9d2f())) PF(9D63, 0xF1, 0x9D63, , rtw(park_9d63()))
/* 조향 진행·MDPS */
PF(94D0, 0xF8, 0x94D0, s_stop(), rtb(stop_may_start(&s_in))) PR(9546, 0xF8, 0x9546, stop_path_done) PR(95B0, 0xF8, 0x95B0, stop_done) PF(95E8, 0xF8, 0x95E8, s_stop(), rtb(stop_why_run(&s_in))) PF(9648, 0xF8, 0x9648, s_stop(), rtb(stop_why(&s_in)))
PF(9685, 0xF8, 0x9685, uc.d = SCR; for (int i = 0; i < 12; i++) ew8((uint16_t)(SCR + i), uo[i] = few()), stop_limits(uo)) PF(96B7, 0xF8, 0x96B7, uc.d = ua[0] = rnd() % 5; if (rnd() % 2) ew8(S_STEP, 0), stop_kind((uint8_t)ua[0])) P0(96FE, 0xF8, 0x96FE, stop_reset) PF(9790, 0xF8, 0x9790, s_stop(), stop_step(&s_in))
P0(A00C, 0xF9, 0xA00C, link_reset) P0(A027, 0xF9, 0xA027, link_step) PR(A254, 0xF9, 0xA254, link_why) P0(B0F8, 0xF9, 0xB0F8, link_ready) PF(B177, 0xF9, 0xB177, s_calm(), park_slot5()) P0(B2FD, 0xF9, 0xB2FD, f9_b2fd) P0(B304, 0xF9, 0xB304, f9_b304)
PR(A244, 0xF9, 0xA244, f9_a244) PR(A248, 0xF9, 0xA248, f9_a248) PR(B321, 0xF9, 0xB321, f9_b321) PR(B345, 0xF9, 0xB345, f9_b345) PR(B365, 0xF9, 0xB365, f9_b365) PR(B371, 0xF9, 0xB371, f9_b371) PR(B38F, 0xF9, 0xB38F, f9_b38f) PR(B394, 0xF9, 0xB394, f9_b394) PR(B399, 0xF9, 0xB399, f9_b399)
PF(A610, 0xF9, 0xA610, , rtw(steer_test_angle())) P0(A996, 0xF9, 0xA996, steer_test) PR(A68F, 0xF9, 0xA68F, f9_a68f) PR(A69F, 0xF9, 0xA69F, f9_a69f) PF(A6E5, 0xF9, 0xA6E5, , rtw(f9_a6e5())) P0(84AB, 0xF8, 0x84AB, reload_all)
/* 화면 */
PF(BD65, 0xF4, 0xBD65, uc.d = 0x2388, hmi_take()) P0(BECB, 0xF4, 0xBECB, hmi_send) PB(BAF9, 0xF4, 0xBAF9, f4_baf9, 3) PB(BBDA, 0xF4, 0xBBDA, f4_bbda, 3) PR(BFA9, 0xF4, 0xBFA9, f4_bfa9) P0(BFD6, 0xF4, 0xBFD6, f4_bfd6) P0(BFE2, 0xF4, 0xBFE2, f4_bfe2)
PF(BBC9, 0xF4, 0xBBC9, uc.d = ua[0] = rnd() & 0xFFFF; aw(ua[1] = rnd() & 0xFFFF); ab(ua[2] = rnd() % 3), f4_bbc9((int16_t)ua[0], (int16_t)ua[1], (uint8_t)ua[2]))
/* 다른 모듈의 결과 읽기 */
PR(99A2, 0xF4, 0x99A2, f4_99a2) PR(99B3, 0xF4, 0x99B3, f4_99b3) PR(99CA, 0xF4, 0x99CA, f4_99ca) PR(99DE, 0xF4, 0x99DE, f4_99de) PR(99E8, 0xF4, 0x99E8, f4_99e8) PF(99F0, 0xF4, 0x99F0, , rtw(f4_99f0())) PF(9A06, 0xF4, 0x9A06, , rtw(f4_9a06())) PR(9A26, 0xF4, 0x9A26, f4_9a26) PR(9A63, 0xF4, 0x9A63, f4_9a63) PR(9E85, 0xF4, 0x9E85, f4_9e85)
PR(A023, 0xF5, 0xA023, f5_a023) PR(A033, 0xF5, 0xA033, f5_a033) PF(A622, 0xF5, 0xA622, , rtw(f5_a622())) SP2(9FD9, 0xF5, 0x9FD9, f5_9fd9) SP2(9FFE, 0xF5, 0x9FFE, f5_9ffe)
PR(ACF8, 0xF7, 0xACF8, f7_acf8) PR(AD09, 0xF7, 0xAD09, f7_ad09) PF(AF3F, 0xF7, 0xAF3F, uc.d = ua[0] = rnd() % 3, rtb(f7_af3f((uint8_t)ua[0]))) PF(AF9E, 0xF7, 0xAF9E, uc.d = ua[0] = rnd() % 3, rtb(f7_af9e((uint8_t)ua[0]))) PF(AC8A, 0xF7, 0xAC8A, uc.d = ua[0] = rnd() % 3; ab(ua[1] = rnd() % 3), rtw(f7_ac8a((uint8_t)ua[0], (uint8_t)ua[1])))
SGOAL(B76D, 0xF8, 0xB76D, uc.d = SCR, f8_b76d(p)) SGOAL(B78C, 0xF8, 0xB78C, uc.d = SCR, f8_b78c(p)) SGOAL(B7AB, 0xF8, 0xB7AB, uc.d = ua[0] = rnd() % 3; aw(SCR), f8_b7ab((uint8_t)ua[0], p)) SGOAL(B7D7, 0xF8, 0xB7D7, uc.d = ua[0] = rnd() % 3; aw(SCR), f8_b7d7((uint8_t)ua[0], p))
PR(A8E0, 0xF6, 0xA8E0, f6_a8e0) PR(A8FE, 0xF6, 0xA8FE, f6_a8fe) PR(B8B2, 0xF7, 0xB8B2, park_all_ready)
/* 표시등 */
P0(B09B, 0xF9, 0xB09B, lamp_step) P0(AD72, 0xF9, 0xAD72, lamp_ad72) P0(ADA3, 0xF9, 0xADA3, lamp_ada3) P0(ADC1, 0xF9, 0xADC1, lamp_adc1) P0(AE9C, 0xF9, 0xAE9C, lamp_ae9c) P0(AF91, 0xF9, 0xAF91, lamp_af91) P0(B016, 0xF9, 0xB016, lamp_b016)
PF(83C0, 0xE1, 0x83C0, uc.d = ua[0] = rnd() % 7; ab(ua[1] = rnd() % 3), lamp_event((uint8_t)ua[0], (uint8_t)ua[1]))
/* 사양 */
PR(8140, 0xE0, 0x8140, cfg_8140) PR(84ED, 0xE0, 0x84ED, cfg_84ed) PR(851E, 0xE0, 0x851E, cfg_851e) PR(995A, 0xE0, 0x995A, cfg_995a) PR(9972, 0xE0, 0x9972, cfg_9972) PR(99EA, 0xE0, 0x99EA, cfg_99ea) PR(9A00, 0xE0, 0x9A00, cfg_9a00) PR(9A58, 0xE0, 0x9A58, cfg_9a58) PR(9A70, 0xE0, 0x9A70, cfg_9a70) PR(9A88, 0xE0, 0x9A88, cfg_9a88)
PF(9AA0, 0xE0, 0x9AA0, , rtw(cfg_9aa0())) PR(9ABD, 0xE0, 0x9ABD, cfg_9abd) PF(9AD5, 0xE0, 0x9AD5, , rtw(cfg_9ad5())) PF(9B16, 0xE0, 0x9B16, ew8(0x136A, 1), rtb(cfg_9b16())) PR(9B28, 0xE0, 0x9B28, cfg_9b28) PR(9B40, 0xE0, 0x9B40, cfg_9b40)
PR(9BEE, 0xE0, 0x9BEE, cfg_9bee) PR(9BF0, 0xE0, 0x9BF0, cfg_9bf0) PR(9BF2, 0xE0, 0x9BF2, cfg_9bf2) PR(9BF4, 0xE0, 0x9BF4, cfg_9bf4) PB(9EE1, 0xE0, 0x9EE1, cfg_9ee1, 2) PR(A2A1, 0xE0, 0xA2A1, cfg_a2a1)
/* 묶음 */
P0(z8001, 0xF9, 0x8001, slot_8001) P0(z8012, 0xF9, 0x8012, slot_8012) P0(z8023, 0xF9, 0x8023, slot_8023) P0(z81AD, 0xE1, 0x81AD, led_step)

#define E(id) { #id, us_sp_##id, us_rp_##id, 0, 0 }
static ufn sm_t1[] = {
	E(82B1), E(82E9), E(8389), E(838E), E(8269), E(828B), E(823B), E(8215), E(8223), E(8231), E(8236), E(83F6), E(8420), E(B865), E(B90D), E(B949), E(B7CD), E(B974), E(BC73), E(BC78), E(BC89), E(BC9A), E(BCC9), E(BCDB), E(BCED), E(BD00), E(BE77), E(BF7D), E(BF82), E(BFA3),
	E(F2_8000), E(F2_8042), E(F2_8056), E(9B4E), E(9BC7), E(A604),
	E(8140), E(84ED), E(851E), E(995A), E(9972), E(99EA), E(9A00), E(9A58), E(9A70), E(9A88), E(9AA0), E(9ABD), E(9AD5), E(9B16), E(9B28), E(9B40), E(9BEE), E(9BF0), E(9BF2), E(9BF4), E(9EE1), E(A2A1),
};
static ufn sm_t2[] = {
	E(80B9), E(8110), E(8137), E(8174), E(8192), E(81A3), E(81AE), E(81F2), E(8339), E(878C), E(87A2), E(9B29), E(9B65), E(9BA1), E(9BEC), E(9C52), E(9CBD), E(9D2F), E(9D63),
	E(99A2), E(99B3), E(99CA), E(99DE), E(99E8), E(99F0), E(9A06), E(9A26), E(9A63), E(9E85), E(A023), E(A033), E(A622), E(9FD9), E(9FFE), E(ACF8), E(AD09), E(AF3F), E(AF9E), E(AC8A), E(B76D), E(B78C), E(B7AB), E(B7D7), E(A8E0), E(A8FE), E(B8B2),
};
static ufn sm_t3[] = { E(8377), E(882E), E(9897), E(9A0D) };
static ufn sm_t4[] = { E(m8DCE) };
static ufn sm_t5[] = { E(9587), E(z8001), E(z8012), E(z8023) };
static ufn sm_t6[] = {
	E(94D0), E(9546), E(95B0), E(95E8), E(9648), E(9685), E(96B7), E(96FE), E(9790), E(A00C), E(A027), E(A254), E(B0F8), E(B177), E(B2FD), E(B304), E(A244), E(A248), E(B321), E(B345), E(B365), E(B371), E(B38F), E(B394), E(B399),
	E(A610), E(A996), E(A68F), E(A69F), E(A6E5), E(84AB),
};
static ufn sm_t7[] = { E(BD65), E(BECB), E(BAF9), E(BBDA), E(BFA9), E(BFD6), E(BFE2), E(BBC9), E(B09B), E(AD72), E(ADA3), E(ADC1), E(AE9C), E(AF91), E(B016), E(83C0), E(z81AD) };
#undef E
static void s_run(ufn *t, int nt, int each)
{
	p_state = s_base; p_port = s_ports; p_after = s_after;
	p_run(t, nt, each);
	p_state = p_base; p_port = p_ports; p_after = NULL;
}
#define SRUN(t, n) s_run(t, (int)(sizeof t / sizeof t[0]), n)
static void test_sm_fn_input(void) { SRUN(sm_t1, 600); }
static void test_sm_fn_small(void) { SRUN(sm_t2, 500); }
static void test_sm_fn_deny(void) { SRUN(sm_t3, 6000); }
static void test_sm_fn_mode(void) { SRUN(sm_t4, 25000); }
static void test_sm_fn_act(void) { SRUN(sm_t5, 6000); }
static void test_sm_fn_link(void) { SRUN(sm_t6, 1500); }
static void test_sm_fn_out(void) { SRUN(sm_t7, 2500); }
