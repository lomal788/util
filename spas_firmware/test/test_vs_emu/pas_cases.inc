/* 전압 판정·PAS 켜기 요청·PAS 경고(pwr.c, pas_mode.c, pas_warn.c) ↔ 원본 비교 (test_main.c 가 포함한다)
 *
 * 함수 단위: 이 모듈의 RAM 과 읽는 값(초음파 구역 거리·모드, 기어·차속, 사양, DEM, ADC, 스위치)을 무작위로 만들어 원본과 C 에 똑같이 넣고
 * RAM 대응표 전체·돌려준 값·부른 대역(소리 F3, 탐지·조향)과 인자·BGND 주소를 견준다.
 */
#include "hal_pc.h"
#include "slots.h"

static void test_pas_tables(void)
{
	for (unsigned i = 0; i < sizeof lvl_rom; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(0x7CA7 + i))[0], lvl_rom[i]);
	printf("경고 단계 표 %u 바이트 같음\n", (unsigned)sizeof lvl_rom);
}

/* ------------------------------------------------------------ 무작위 상태 */

static uint8_t p_ain[2], p_open;
#define PICK(...) p_pick((const uint16_t[]){ __VA_ARGS__ }, sizeof (uint16_t[]){ __VA_ARGS__ } / 2)
static uint16_t p_pick(const uint16_t *t, size_t n) { return t[rnd() % n]; }
static uint8_t p_edge(uint16_t v) { return (uint8_t)(v + rnd() % 3 - 1); }      /* 문턱 바로 옆 */
static uint8_t p_an0(void) { return rnd() % 4 ? p_edge(PICK(0x52, 0x58, 0x72, 0x78, 0xC4, 0xCA, 0xD1, 0xD7)) : (uint8_t)rnd(); }
static uint8_t p_an2(void) { return rnd() % 4 ? p_edge(PICK(0x32, 0x38, 0x6B, 0x71)) : (uint8_t)rnd(); }
static uint8_t p_lim[5];
static uint16_t p_cm(void)
{
	switch (rnd() % 6) {
	case 0: return 0xFFFF;
	case 1: return (uint16_t)(rnd() % 260);
	case 2: return (uint16_t)(rnd() % 3 ? 0xFF : rnd());
	default: return (uint16_t)(p_lim[rnd() % 4] + (rnd() % 2 ? 5 : 0) + rnd() % 3 - 1) & 0x1FF;
	}
}
static void p_nv(uint16_t o, uint8_t v) { ew8((uint16_t)(NV_IMG_LO + o), v); }

static void p_base(int k)
{
	c_us_other(k);
	if (k % 6 == 0) nv_mood(rnd() % 5 != 0, rnd() % 8 == 0);
	for (uint8_t v = 0; v < DEM_ROWS; v++) if (rnd() % 3 == 0) ew8((uint16_t)(0x2261 + 3 * v), (uint8_t)(rnd() % 3 ? 0 : 4));
#define X(a, n, name) for (int i = 0; i < (n); i++) ew8((uint16_t)(0x##a + i), (uint8_t)(rnd() % 12 ? rnd() % 4 : rnd()));
	PAS_RAM_LIST(X)
#undef X
	/* 사양 */
	ew8(0x1364, (uint8_t)(rnd() % 5 == 0)); ew8(0x1363, (uint8_t)(rnd() % 6));
	ew8(0x1371, (uint8_t)(rnd() % 12 ? rnd() % 2 : rnd() % 4)); ew8(0x1372, (uint8_t)(rnd() % 2)); ew8(0x1373, (uint8_t)(rnd() % 2)); ew8(0x1375, (uint8_t)(rnd() % 3 == 0)); ew8(0x1378, (uint8_t)(rnd() % 3));
	p_nv(0x200, (uint8_t)(rnd() % 4)); p_nv(0x203, (uint8_t)(rnd() % 4 ? rnd() % 4 : rnd())); p_nv(0x204, (uint8_t)(rnd() % 4 ? rnd() % 4 : rnd()));
	for (uint16_t o = 0x209; o <= 0x20A; o++) p_nv(o, (uint8_t)(rnd() % 4));
	p_nv(0x228, (uint8_t)(rnd() % 5)); p_nv(0x229, (uint8_t)(rnd() % 5)); p_nv(0x22B, (uint8_t)(rnd() % 5)); p_nv(0x22E, p_an0()); p_nv(0x22F, (uint8_t)(rnd() % 3 ? rnd() % 3 : 0x7E + rnd() % 4));
	p_nv(0x31E, (uint8_t)(rnd() % 3));
	if (rnd() % 3 == 0) { ew8(0x34FF, 1); ew8(0x3500, 2); ew8(0x136A, 1); p_nv(0x209, 1); ew8(0x11A0, 0); }
	for (uint16_t o = 0x32F; o <= 0x331; o++) p_nv(o, (uint8_t)(8 + rnd() % 8));
	p_nv(0x33D, (uint8_t)(10 + rnd() % 20));
	for (uint16_t o = 0x354; o <= 0x357; o++) p_nv(o, (uint8_t)rnd());
	p_lim[0] = (uint8_t)(80 + rnd() % 60); p_lim[1] = (uint8_t)(40 + rnd() % 40); p_lim[2] = (uint8_t)(rnd() % 40); p_lim[3] = 0;
	if (rnd() % 6 == 0) p_lim[rnd() % 3] = (uint8_t)(rnd() % 2 ? 0xF9 + rnd() % 3 : rnd() % 3 ? 0 : rnd());
	for (int i = 0; i < 4; i++) { ew8((uint16_t)(0x1336 + i), p_lim[i]); p_nv((uint16_t)(0x336 + i), i < 3 ? (uint8_t)rnd() : 0); }
	p_nv(0x33A, (uint8_t)rnd());
	p_nv(0x63F, (uint8_t)(rnd() % 4)); p_nv(0x1FB, (uint8_t)(rnd() % 3 ? 0xFC + rnd() % 4 : rnd()));
	ew8(0x1003, (uint8_t)(rnd() % 4 == 0)); ew8(0x1006, (uint8_t)(rnd() % 4));
	/* CAN: 기어·후진·차속 (사양의 두 속도 바로 옆) */
	ew8(0x2A60, (uint8_t)(rnd() % 6 ? PICK(0, 5, 6, 7, 8) : rnd() % 18)); ew8(0x2A7F, (uint8_t)(rnd() % 3)); ew8(0x2A4A, (uint8_t)(rnd() % 3)); ew8(0x2A5B, (uint8_t)(rnd() % 8)); ew8(0x2A5C, (uint8_t)(rnd() % 2));
	ew16(0x2A7D, (uint16_t)(rnd() % 8 ? 100 * (8 + rnd() % 24) + (rnd() % 2 ? 49 + rnd() % 3 : rnd() % 100) : rnd()));
	for (uint16_t a = 0x2A56; a <= 0x2A5A; a++) ew8(a, (uint8_t)(rnd() % 4));
	/* 초음파: 모드·요청·구역 거리 */
	for (uint16_t p = 0x15B6; p <= 0x15C1; p = (uint16_t)(p + 0xB)) ew8(p, (uint8_t)(rnd() % 2 ? 0x0A : rnd() % 12));
	ew8(0x15B8, (uint8_t)(rnd() % 8 ? PICK(0, 1, 2, 4, 8, 0x10, 0x18) : rnd())); ew8(0x15C3, (uint8_t)(rnd() % 8 ? PICK(0, 1, 2, 4, 8, 0x10, 0x18) : rnd()));
	ew8(0x15AB, (uint8_t)(rnd() % 2)); ew8(0x15AC, (uint8_t)(rnd() % 2)); ew8(0x15AD, (uint8_t)(rnd() % 2)); ew8(0x15A2, 0);
	for (uint16_t a = 0x15B2; a <= 0x15B5; a++) ew8(a, (uint8_t)(rnd() % 3 ? 0 : rnd()));
	ew8(0x26AD, (uint8_t)(rnd() % 4)); ew8(0x2688, (uint8_t)(rnd() % 4));
	for (uint16_t a = 0x268A; a <= 0x26CC; a = (uint16_t)(a + 2)) if (a != 0x26AC) ew16(a, p_cm());
	for (uint16_t a = 0x26AF; a <= 0x26CB; a = (uint16_t)(a + 2)) ew16(a, p_cm());
	ew8(0x26AD, (uint8_t)(rnd() % 4));
	ew8(0x2005, (uint8_t)(rnd() % 4 ? 0 : rnd())); ew8(0x2015, (uint8_t)(rnd() % 4 ? 0 : rnd()));
	/* 전압·전원 */
	ew8(0x34FA, (uint8_t)(rnd() % 12 ? rnd() % 3 : 3)); ew8(0x34FB, (uint8_t)(rnd() % 12 ? rnd() % 5 : 5)); ew8(0x34FC, p_an2()); ew8(0x34FD, p_an0());
	ew8(0x34FF, (uint8_t)(rnd() % 12 != 0)); ew8(0x3500, (uint8_t)(rnd() % 12 ? 1 + rnd() % 4 : 0)); ew8(0x3501, (uint8_t)(rnd() % 6));
	ew8(0x2E36, p_an0()); ew8(0x2E34, p_an2()); ew8(0x1312, (uint8_t)(rnd() % 8 != 0));
	p_ain[0] = (uint8_t)(rnd() % 8 ? p_an0() - 6 : rnd()); p_ain[1] = (uint8_t)(p_an2() - 6);
	for (uint16_t a = 0x2E27; a <= 0x2E35; a++) if (a != 0x2E34) ew8(a, 0);
	ew8(0x2E26, (uint8_t)(rnd() % 8 == 0));
	ew8(0x2E25, (uint8_t)(rnd() % 6 ? 0 : 2 + rnd() % 254));          /* 1 로 들어가는 일은 없다: 쓰는 곳이 F6:8047 뿐이고 1 은 나가기 전에 0 이 된다 */
	/* PAS 모드 */
	ew8(P_WANT, (uint8_t)(rnd() % 24 ? rnd() % 4 : 4)); ew8(P_MODE, (uint8_t)(rnd() % 24 ? rnd() % 5 : 5)); ew8(P_PREV, (uint8_t)(rnd() % 3 ? eb(P_MODE) : rnd() % 5));
	ew8(0x2CCB, (uint8_t)(rnd() % 3 ? 0 : rnd() % 5)); ew8(P_FAULT, (uint8_t)(rnd() % 4 == 0)); ew8(P_KEY, (uint8_t)(rnd() % 4));
	for (uint16_t a = P_F2; a <= P_SW; a++) ew8(a, (uint8_t)(rnd() & (rnd() % 2 ? 0xFF : rnd())));
	if (rnd() % 2) ew8(P_SW, (uint8_t)((eb(P_SW) & 0xF0) | 7));
	ew16(P_BOOT, PICK(0xC814, 0xA4C2, 0x281E, 0x82E1, 0xA6C8, 0x1234)); ew16(0x2CC3, PICK(0xC814, 0xA4C2, 0x281E, 0x82E1, 0xA6C8, 0));
	ew16(0x2CC9, (uint16_t)(rnd() % 3 ? rnd() % 3 : rnd()));
	ew8(0x2CC6, (uint8_t)(rnd() % 3 == 0)); ew8(P_NVCNT, (uint8_t)(rnd() % 3 ? 0xFC + rnd() % 4 : rnd())); ew8(P_NVST, (uint8_t)(rnd() % 16 ? rnd() % 3 : 3));
	ew8(0x11A0, (uint8_t)(rnd() % 2));
	p_open = (uint8_t)(rnd() & 1);
	for (uint16_t a = 0x361C; a <= 0x361D; a++) ew8(a, (uint8_t)(rnd() % 16 ? rnd() % 5 : 5));
	for (uint16_t a = 0x1382; a <= 0x1383; a++) ew8(a, (uint8_t)(rnd() % 3 ? rnd() % 3 : (rnd() % 3) << 4 | rnd() % 3));
	for (uint16_t a = 0x1384; a <= 0x1389; a++) ew8(a, (uint8_t)(rnd() % 3 ? 0 : a < 0x1388 ? rnd() % 3 : 4));
	ew8(0xAC5E, (uint8_t)(rnd() % 14)); ew8(0xAC5F, (uint8_t)(rnd() % 14)); ew8(0x2388, (uint8_t)rnd()); ew8(0x238C, (uint8_t)rnd()); ew8(0xAC48, (uint8_t)rnd()); ew8(0xAC56, (uint8_t)rnd());
	/* 경고 */
	ew8(W_READ, (uint8_t)(rnd() % 10 ? 1 : rnd() % 3)); ew8(0x1183, (uint8_t)(rnd() % 3 == 0)); ew8(0x1184, (uint8_t)(rnd() % 2)); ew8(0x1186, (uint8_t)(rnd() % 4 == 0)); ew8(0x1187, (uint8_t)(rnd() % 2));
	ew8(W_ON, (uint8_t)(rnd() % 4 != 0)); ew8(P_REV, (uint8_t)(rnd() % 3 != 0));
	for (uint16_t a = 0x2AB4; a <= 0x2AB6; a++) ew8(a, (uint8_t)(rnd() % 3 == 0));
	ew8(0x2AB7, (uint8_t)(rnd() % 7)); ew8(0x2AB8, (uint8_t)(rnd() % 14)); ew8(0x1188, (uint8_t)(rnd() % 3 ? 0x1F : rnd() % 32));
	ew8(W_B0, (uint8_t)rnd()); ew8(W_B1, (uint8_t)rnd());
	for (uint16_t a = 0xAEA2; a <= 0xAEAC; a = (uint16_t)(a + 2)) ew16(a, (uint16_t)(rnd() % 3 ? rnd() % 3 : rnd()));
	for (uint16_t a = W_REAR; a < 0x2AB4; a = (uint16_t)(a + 2)) ew16(a, p_cm());
	for (uint16_t a = 0x35F7; a <= 0x360E; a++) ew8(a, (uint8_t)(rnd() % 16 ? rnd() % 4 : rnd() % 9));
	ew8(0x26D6, (uint8_t)(rnd() % 3)); ew8(0x26D7, (uint8_t)(rnd() % 3)); ew8(0x26E6, (uint8_t)(rnd() % 2 ? 0 : 3)); ew8(0x26F3, (uint8_t)(rnd() % 6 == 0));     /* 소리가 나는 중인가 */
	/* 모드 정하기(F5:ACA3)·입력(AB1A)이 끝까지 가려면 조건이 겹쳐야 한다 */
	if (rnd() % 3) { ew8(0x34FF, 1); ew8(0x3500, 2); ew8(0x136A, 1); p_nv(0x209, (uint8_t)(rnd() % 2)); p_nv(0x20A, (uint8_t)(rnd() % 2)); }
}
static void p_ports(void)
{
	for (int c = 0; c < 16; c++) emu_atd_set(e, c, 0);
	emu_atd_set(e, 0, (uint16_t)(p_ain[0] << 4)); emu_atd_set(e, 2, (uint16_t)(p_ain[1] << 4));
	for (uint32_t c = 0; c < 16; c++) emu_write_global(e, 0x2D0 + 2 * c, c == 0 ? p_ain[0] : c == 2 ? p_ain[1] : 0);      /* 앞 틱에 끝난 변환 결과 (왼쪽 정렬 8비트) */
	emu_write_global(e, 0x2C6, 0x80);
	emu_port_input(e, 0x08, 0x08, p_open ? 0x08 : 0);
	hal_pc_ain_set(HAL_AIN_PAS_LED, 0); hal_pc_ain_set(HAL_AIN_SPAS_LED, 0); hal_pc_ain_set(HAL_AIN_SND, 0);
	hal_pc_ain_set(HAL_AIN_POWER, p_ain[0]); hal_pc_ain_set(HAL_AIN_VOLT, p_ain[1]);
	hal_pc_din_set(HAL_IN_PAS_SWITCH, !p_open);
}

/* ------------------------------------------------------------ 함수 표 */

/* 센서 고장은 DEM 행 00–17 이 마스크 b0, 18–2F 가 b1 이다. 무작위로는 늘 둘 다 서므로 한쪽을 지운다 */
static void p_row(void)
{
	unsigned w = rnd() % 4;
	for (unsigned v = 0; v < 0x30; v++) if (w >> (v >= 0x18) & 1) ew8((uint16_t)(0x2261 + 3 * v), 0);
}
static void rtl(uint32_t v) { uc.rk = 4; uc.cd = v; }
#define PF(id, PG, AD, SET, RUN) UF(p_##id, PG, AD, SET, RUN)
#define P0(id, PG, AD, FN) PF(id, PG, AD, , FN())                 /* 인자 없음 */
#define PR(id, PG, AD, FN) PF(id, PG, AD, , rtb(FN()))            /* B 를 돌려줌 */
#define PB(id, PG, AD, FN, M) PF(id, PG, AD, uc.d = ua[0] = rnd() % 16 ? rnd() % (M) : (M) + rnd() % 3, FN((uint8_t)ua[0]))
/* 전압·전원 */
P0(8000, 0xF6, 0x8000, adc_init) P0(8029, 0xF6, 0x8029, adc_start) P0(8047, 0xF6, 0x8047, adc_read)
P0(8120, 0xF9, 0x8120, pwr_init) P0(812D, 0xF9, 0x812D, pwr_judge) P0(815E, 0xF9, 0x815E, pwr_power) P0(820D, 0xF9, 0x820D, pwr_volt)
PR(8156, 0xF9, 0x8156, pwr_8156) PR(815A, 0xF9, 0x815A, pwr_815a) PR(81EB, 0xF9, 0x81EB, pwr_81eb) PR(8205, 0xF9, 0x8205, pwr_8205) PR(8209, 0xF9, 0x8209, pwr_8209)
P0(8250, 0xF9, 0x8250, pwr_dem_init) P0(8266, 0xF9, 0x8266, pwr_dem_mask) P0(82A8, 0xF9, 0x82A8, pwr_dem) P0(A32E, 0xF4, 0xA32E, pwr_can_mask)
P0(8304, 0xF9, 0x8304, pwr_latch) P0(8314, 0xF9, 0x8314, pwr_stop) PF(8367, 0xF9, 0x8367, , rtl(pwr_allow()))
P0(8381, 0xF9, 0x8381, st_init) P0(83AD, 0xF9, 0x83AD, st_slot4) PB(83BA, 0xF9, 0x83BA, st_83ba, 2) PB(83CD, 0xF9, 0x83CD, st_83cd, 2) PR(83E0, 0xF9, 0x83E0, st_83e0)
PB(83F8, 0xF9, 0x83F8, st_83f8, 9) PR(83FC, 0xF9, 0x83FC, st_83fc) PB(8400, 0xF9, 0x8400, st_8400, 9) PR(8404, 0xF9, 0x8404, st_8404) P0(8408, 0xF9, 0x8408, st_8408) P0(840C, 0xF9, 0x840C, st_840c)
PR(8412, 0xF9, 0x8412, st_8412) PB(8416, 0xF9, 0x8416, st_8416, 9) PR(841A, 0xF9, 0x841A, st_841a) PB(841E, 0xF9, 0x841E, st_841e, 9) PR(8422, 0xF9, 0x8422, st_8422)
PF(8426, 0xF9, 0x8426, uc.d = ua[0] = rnd() % 4; ab(ua[1] = rnd() % 4); ab(ua[2] = rnd() % 2), st_8426(ua[0], ua[1], ua[2]))
PF(845C, 0xF9, 0x845C, uc.d = ua[0] = rnd() % 2, rtb(st_845c(ua[0]))) PB(8491, 0xF9, 0x8491, st_8491, 8) PR(84A5, 0xF9, 0x84A5, st_84a5) P0(84B6, 0xF9, 0x84B6, st_84b6)
PF(84BA, 0xF9, 0x84BA, uc.d = ua[0] = p_cm(); ab(ua[1] = rnd() % 3), rtb(st_84ba(ua[0], ua[1])))
/* 허가 비트와 모드 */
PF(8034, 0xF9, 0x8034, uc.d = ua[0] = rnd() & 0xFFFF; for (int i = 1; i < 5; i++) aw(ua[i] = rnd() & 0xFFFF), rtl(mask_make(ua[0], ua[2], ua[3])))
PF(807B, 0xF9, 0x807B, , rtl(mask_807b())) PF(80A3, 0xF9, 0x80A3, , rtl(mask_80a3())) PF(80DA, 0xF9, 0x80DA, , rtl(mask_80da())) PF(978D, 0xF1, 0x978D, if (rnd() % 2) ew8(0xAC5F, 7); p_row(), rtl(park_978d()))
PF(B127, 0xF5, 0xB127, , rtl(pas_b127())) PF(B152, 0xF5, 0xB152, , rtl(pas_b152()))
P0(A639, 0xF5, 0xA639, pas_a639) P0(A664, 0xF5, 0xA664, pas_a664) PF(A6A5, 0xF5, 0xA6A5, uc.d = ua[0] = PICK(0xA4C2, 0x281E, 0x82E1), pas_a6a5(ua[0])) PR(A6B7, 0xF5, 0xA6B7, pas_a6b7)
P0(A6CA, 0xF5, 0xA6CA, pas_a6ca) P0(A6DB, 0xF5, 0xA6DB, pas_a6db) P0(A6E4, 0xF5, 0xA6E4, pas_a6e4) P0(A6F8, 0xF5, 0xA6F8, pas_a6f8) P0(A70C, 0xF5, 0xA70C, pas_a70c)
PB(A7BA, 0xF5, 0xA7BA, pas_a7ba, 9) PB(A7F8, 0xF5, 0xA7F8, pas_a7f8, 3) P0(A7FF, 0xF5, 0xA7FF, pas_a7ff) PR(A81B, 0xF5, 0xA81B, pas_a81b)
P0(A843, 0xF5, 0xA843, pas_init) P0(A8D2, 0xF5, 0xA8D2, pas_common) P0(A9B5, 0xF5, 0xA9B5, pas_slot4) P0(AA26, 0xF5, 0xAA26, pas_slot13) P0(AB1A, 0xF5, 0xAB1A, pas_inputs) P0(ACA3, 0xF5, 0xACA3, pas_step) 
PF(AF45, 0xF5, 0xAF45, if (rnd() % 4 == 0) { ew8(P_MODE, 3); ew8(P_F3, (uint8_t)((eb(P_F3) & ~5) | 2)); }, pas_act())        /* 후진이 막 끝난 갈래는 무작위로 거의 오지 않는다 */

P0(B1BD, 0xF5, 0xB1BD, pas_b1bd) P0(B1D8, 0xF5, 0xB1D8, pas_b1d8) PR(B1E1, 0xF5, 0xB1E1, pas_b1e1) PR(B1E5, 0xF5, 0xB1E5, pas_b1e5) PR(B20F, 0xF5, 0xB20F, pas_b20f) P0(B231, 0xF5, 0xB231, pas_b231)
PR(B237, 0xF5, 0xB237, pas_b237) PB(B241, 0xF5, 0xB241, pas_b241, 2) P0(B27E, 0xF5, 0xB27E, pas_b27e) P0(B284, 0xF5, 0xB284, pas_b284) PR(B288, 0xF5, 0xB288, pas_b288) PR(B28C, 0xF5, 0xB28C, pas_b28c) P0(B290, 0xF5, 0xB290, pas_b290)
/* 요청·표시등 */
P0(E6, 0xE6, 0x8003, pas_e6) PF(82A3, 0xE4, 0x82A3, uc.d = ua[0] = rnd() % 32, rtb(us_req_ok(ua[0])))
PF(82BF, 0xE4, 0x82BF, uc.d = ua[0] = rnd() % 8; ab(ua[1] = rnd() % 32); ab(ua[2] = rnd() % 2), rtb(us_req_bit(ua[0], ua[1], ua[2])))
PB(8BBB, 0xE4, 0x8BBB, us_req_rear, 6) PB(8BE3, 0xE4, 0x8BE3, us_req_front, 6) PF(8C38, 0xE4, 0x8C38, uc.d = ua[0] = rnd() & 0xFFFF; ab(ua[1] = rnd() % 8 ? rnd() % 2 : 2), us_req_mask(ua[0], ua[1]))
PR(8E3C, 0xE4, 0x8E3C, us_kind_rear) PR(8E6E, 0xE4, 0x8E6E, us_kind_front) PF(8F13, 0xE4, 0x8F13, , rtw(us_min_rear())) PF(8FA8, 0xE4, 0x8FA8, , rtw(us_min_front())) PF(9049, 0xE4, 0x9049, uc.d = ua[0] = rnd() % 12, rtw(us_zone_cm(ua[0])))
P0(8188, 0xE1, 0x8188, led_init) P0(81AD, 0xE1, 0x81AD, led_step) PF(led8000, 0xE1, 0x8000, uc.d = ua[0] = rnd() % 6; ab(ua[1] = rnd() % 8 ? rnd() % 2 : 2), rtb(led_may(ua[0], ua[1])))
PF(8139, 0xE1, 0x8139, uc.d = ua[0] = rnd() % 5; ab(ua[1] = rnd() % 8 ? rnd() % 2 : 2); ab(ua[2] = rnd() % 6), led_8139(ua[0], ua[1], ua[2])) PF(8089, 0xE1, 0x8089, uc.d = ua[0] = rnd() % 2, led_8089(ua[0]))
PF(80FA, 0xE1, 0x80FA, uc.d = ua[0] = rnd() % 3, rtb(led_80fa(ua[0]))) PB(8214, 0xE1, 0x8214, led_8214, 2) PB(8230, 0xE1, 0x8230, led_8230, 2) PF(8251, 0xE1, 0x8251, uc.d = ua[0] = rnd() % 3; ab(ua[1] = rnd() % 5), led_8251(ua[0], ua[1]))
PB(827C, 0xE1, 0x827C, led_827c, 2) PF(82C7, 0xE1, 0x82C7, uc.d = ua[0] = rnd() % 3, rtb(led_82c7(ua[0]))) PB(82DE, 0xE1, 0x82DE, e1_82de, 2) PB(82FA, 0xE1, 0x82FA, e1_82fa, 2)
P0(s8001, 0xF9, 0x8001, slot_8001) PF(s8012, 0xF9, 0x8012, ew8(0xAC5F, 0), slot_8012()) PF(8DCE, 0xF1, 0x8DCE, ew8(0xAC5F, 0), park_8dce()) P0(s8023, 0xF9, 0x8023, slot_8023)
/* 경고 */
static const uint8_t *p_tab(uint32_t a) { return &lvl_rom[a - 0x7CA7]; }
static uint16_t p_st(void) { return (uint16_t)(0x35F7 + 6 * (rnd() % 4)); }
static uint16_t p_dist(void) { return rnd() % 2 ? W_FRONT : W_REAR; }
static void p_v(void) { for (int i = 0; i < 2; i++) ew8((uint16_t)(SCR + i), uo[i] = (uint8_t)(rnd() & 0x3F)); }
static void p_side(void) { aw(SCR); ab(ua[1] = rnd() % 2); ab(ua[2] = rnd() % 3); aw(ua[3] = p_dist()); uc.on = 2; }
static void p_far0(void) { for (int i = 0; i < 6; i++) if (ew((uint16_t)(ua[0] + 2 * i)) >= 0xFF) ew8((uint16_t)(ua[1] + i), 0); }
PF(A9A3, 0xF9, 0xA9A3, uc.d = ua[0] = p_dist(); aw(ua[1] = p_st()), lvl_a9a3(ua[0], ua[1])) PF(A9D0, 0xF9, 0xA9D0, uc.d = ua[0] = p_cm(); ab(ua[1] = rnd() % 5), rtb(lvl_a9d0(ua[0], ua[1])))
PF(AA32, 0xF9, 0xAA32, uc.d = ua[0] = p_st(); aw(ua[1] = 0x7CAB + 12 * (rnd() % 12)), lvl_aa32(ua[0], p_tab(ua[1])))
PF(AA9B, 0xF9, 0xAA9B, uc.d = ua[0] = p_dist(); aw(ua[1] = p_st()); aw(SCR); uc.on = 2; p_far0(), rtb(lvl_aa9b(ua[0], ua[1], uo)))
PF(AB01, 0xF9, 0xAB01, uc.d = ua[0] = rnd() % 9; ab(ua[1] = rnd() % 9), rtb(lvl_ab01(ua[0], ua[1]))) PF(AB15, 0xF9, 0xAB15, aw(SCR); aw(ua[0] = p_st()); uc.on = 2, lvl_ab15(pm(ua[0]), uo))
P0(AB63, 0xF9, 0xAB63, lvl_init) PF(AB76, 0xF9, 0xAB76, uc.d = ua[0] = rnd() % 2, lvl_ab76(ua[0])) PF(ABBC, 0xF9, 0xABBC, p_side(), lvl_rear(uo, ua[1], ua[2], ua[3])) PF(AC27, 0xF9, 0xAC27, p_side(), lvl_front(uo, ua[1], ua[2], ua[3]))
PF(AC92, 0xF9, 0xAC92, uc.d = SCR; p_v(), rtb(lvl_ac92(uo))) P0(ACDC, 0xF9, 0xACDC, lvl_acdc) P0(ACE2, 0xF9, 0xACE2, lvl_ace2) PR(ACE6, 0xF9, 0xACE6, lvl_ace6) PR(ACEE, 0xF9, 0xACEE, lvl_acee) PR(ACF2, 0xF9, 0xACF2, lvl_acf2)
P0(ACF6, 0xF9, 0xACF6, lvl_limits) P0(ABB3, 0xF9, 0xABB3, lvl_abb3)
P0(B77D, 0xF4, 0xB77D, warn_init) P0(B85C, 0xF4, 0xB85C, warn_b85c) P0(B866, 0xF4, 0xB866, warn_slot3) P0(B2E7, 0xF4, 0xB2E7, warn_run) P0(ACD9, 0xF4, 0xACD9, warn_acd9)
PF(B1B0, 0xF4, 0xB1B0, uc.d = ua[0] = rnd() % 18; aw(SCR); uc.on = 1, rtb(warn_gear(ua[0], uo)))
PF(B1FE, 0xF4, 0xB1FE, uc.d = SCR; p_v(); aw(SCR + 2); uc.on = 7, warn_unpack(uo, uo + 2)) PF(B553, 0xF4, 0xB553, uc.d = SCR; p_v(); ab(ua[0] = rnd() % 2); uc.on = 2, warn_fault(uo, ua[0]))
PF(B5CD, 0xF4, 0xB5CD, uc.d = ua[0] = rnd() % 256; for (int i = 1; i < 4; i++) ab(ua[i] = rnd() % 4), warn_beep(ua[0], ua[1], ua[2], ua[3])) PF(B23F, 0xF4, 0xB23F, uc.d = ua[0] = rnd() % 36, warn_hmi(ua[0]))
#define PT(i, A, G_, D) PF(A, 0xF4, 0x##A, uc.d = ua[0] = rnd() & 0xFFFF, warn_tmr(i, ua[0])) PF(G_, 0xF4, 0x##G_, , rtb(warn_go(i))) PF(D, 0xF4, 0x##D, , rtb(warn_done(i)))
PT(0, BA69, BE0B, B9C7) PT(1, BA7E, BE2B, B9DB) PT(2, BA93, BE4B, B9EF) PT(3, BAA8, BE6B, BA03) PT(4, BABD, BE8B, BA17) PT(5, BAD2, BEAB, BA3F)
PR(BA2B, 0xF4, 0xBA2B, warn_ba2b) PR(BA57, 0xF4, 0xBA57, warn_ba57) P0(BAE7, 0xF4, 0xBAE7, warn_bae7) P0(BF99, 0xF4, 0xBF99, warn_bf99) P0(BF9F, 0xF4, 0xBF9F, warn_bf9f) PB(BFA5, 0xF4, 0xBFA5, warn_bfa5, 2)
/* 사양 */
PR(8484, 0xE0, 0x8484, cfg_8484) PB(9440, 0xE0, 0x9440, cfg_9440, 6) PR(9758, 0xE0, 0x9758, cfg_9758) PR(9A16, 0xE0, 0x9A16, cfg_9a16) PR(A02D, 0xE0, 0xA02D, cfg_a02d) PR(A049, 0xE0, 0xA049, cfg_a049) PR(A0CC, 0xE0, 0xA0CC, cfg_a0cc)
PR(A176, 0xE0, 0xA176, cfg_a176) PR(A185, 0xE0, 0xA185, cfg_a185) PR(A266, 0xE0, 0xA266, cfg_a266) PR(A2B7, 0xE0, 0xA2B7, cfg_a2b7) PR(A2E8, 0xE0, 0xA2E8, cfg_a2e8) PR(A2FE, 0xE0, 0xA2FE, cfg_a2fe)
PF(AAD0, 0xE0, 0xAAD0, , rtw(cfg_aad0())) PF(AAEB, 0xE0, 0xAAEB, , rtw(cfg_aaeb()))

#define E(id) { #id, us_sp_##id, us_rp_##id, 0, 0 }
static ufn pas_t1[] = {
	E(8000), E(8029), E(8047), E(8120), E(812D), E(815E), E(820D), E(8156), E(815A), E(81EB), E(8205), E(8209), E(8250), E(8266), E(82A8), E(A32E), E(8304), E(8314), E(8367),
	E(8381), E(83AD), E(83BA), E(83CD), E(83E0), E(83F8), E(83FC), E(8400), E(8404), E(8408), E(840C), E(8412), E(8416), E(841A), E(841E), E(8422), E(8426), E(845C), E(8491), E(84A5), E(84B6), E(84BA),
	E(8484), E(9440), E(9758), E(9A16), E(A02D), E(A049), E(A0CC), E(A176), E(A185), E(A266), E(A2B7), E(A2E8), E(A2FE), E(AAD0), E(AAEB),
};
static ufn pas_t2[] = {
	E(8034), E(807B), E(80A3), E(80DA), E(978D), E(8DCE), E(B127), E(B152), E(A639), E(A664), E(A6A5), E(A6B7), E(A6CA), E(A6DB), E(A6E4), E(A6F8), E(A7BA), E(A7F8), E(A7FF), E(A81B), E(A843),
	E(B1BD), E(B1D8), E(B1E1), E(B1E5), E(B20F), E(B231), E(B237), E(B241), E(B27E), E(B284), E(B288), E(B28C), E(B290),
	E(E6), E(82A3), E(82BF), E(8BBB), E(8BE3), E(8C38), E(8E3C), E(8E6E), E(8F13), E(8FA8), E(9049), E(8188), E(81AD), E(led8000), E(8139), E(8089), E(80FA), E(8214), E(8230), E(8251), E(827C), E(82C7), E(82DE), E(82FA),
};
static ufn pas_t3[] = { E(A70C), E(A8D2), E(A9B5), E(AA26), E(AB1A), E(AF45), E(s8001), E(s8012), E(s8023) };
static ufn pas_t3b[] = { E(ACA3) };
static ufn pas_t4[] = {
	E(A9A3), E(A9D0), E(AA32), E(AA9B), E(AB01), E(AB15), E(AB63), E(AB76), E(ABBC), E(AC27), E(AC92), E(ACDC), E(ACE2), E(ACE6), E(ACEE), E(ACF2), E(ACF6), E(ABB3),
	E(B77D), E(B85C), E(ACD9), E(B1B0), E(B1FE), E(B553), E(B23F),
	E(BA69), E(BA7E), E(BA93), E(BAA8), E(BABD), E(BAD2), E(BE0B), E(BE2B), E(BE4B), E(BE6B), E(BE8B), E(BEAB), E(B9C7), E(B9DB), E(B9EF), E(BA03), E(BA17), E(BA3F), E(BA2B), E(BA57), E(BAE7), E(BF99), E(BF9F), E(BFA5),
};
static ufn pas_t5[] = { E(B866), E(B2E7), E(B5CD) };
#undef E

/* 원본을 먼저 돌리고(TCNT 를 읽은 차례를 얻으려고) C 를 돌린다 */
static void (*p_state)(int) = p_base, (*p_port)(void) = p_ports;
static int (*p_after)(const char *ctx);
static int p_one(ufn *f, int k)
{
	char ctx[64];
	memset(&uc, 0, sizeof uc);
	stubs_reset();
	p_state(k);
	f->set();
	p_port();
	snprintf(ctx, sizeof ctx, "%02X:%04X #%d", uc.pg, uc.ad, k);
	emu_write_global(e, 0x146, 0x07);
	c_from_emu();
	us_far_n = 0;
	emu_regs o;
	int r = ocall(uc.pg, uc.ad, uc.d, 0, uc.ar, (size_t)uc.n, &o), bad = 0;
	if (r != EMU_CALL_RETURNED) { printf("  [%s] 원본 실행 실패 %d\n", ctx, r); return 1; }
	bad += after_ocall(ctx);
	park_stale[4] = (int16_t)ew(0x3EFD - 0x26 + 0x10);             /* F9:B177 의 10,SP */
	f->run();
	bad += u_bgnd(ctx) + l_cmp(ctx) + (p_after ? p_after(ctx) : 0);
	if (us_far_n) { printf("  [%s] 목록 밖 %u\n", ctx, us_far_n); bad++; }
	uint16_t od = (uint16_t)(o.a << 8 | o.b);
	uint32_t ol = (uint32_t)o.x << 16 | od;
	if (uc.rk == 1) bad += l_ret(ctx, o.b, (uint8_t)uc.cd);
	if ((uc.rk == 2 && od != uc.cd) || (uc.rk == 4 && ol != uc.cd)) { printf("  [%s] 돌려준 값: 원본 %08X, C %08X\n", ctx, ol, uc.cd); bad++; }
	for (int i = 0; i < uc.on; i++) if (eb((uint16_t)(SCR + i)) != uo[i]) { printf("  [%s] 결과 +%d: 원본 %02X, C %02X\n", ctx, i, eb((uint16_t)(SCR + i)), uo[i]); bad++; }
	f->seen++;
	if (bad) {
		printf("  [%s] 인자 D %04X, 스택", ctx, uc.d);
		for (int i = 0; i < uc.n; i++) printf(" %02X", uc.ar[i]);
		printf("\n");
	}
	return bad != 0;
}
static void p_run(ufn *t, int nt, int each)      /* US_MUL=n: n 배로 오래 */
{
	emu_t *keep;
	id_begin(&keep);
	const char *one = getenv("US_FN"), *mul = getenv("US_MUL");
	int p_mul = mul ? atoi(mul) : 1;
	long total = 0, badn = 0;
	uint32_t start = rng;
	for (int i = 0; i < nt; i++) {
		if (one && strcmp(one, t[i].name)) continue;
		int bad = 0;
		rng = start + (uint32_t)i * 7919u;
		snap_load(&ids[i % 3]);
		for (int k = 0; k < each * p_mul && bad < 2; k++) if (p_one(&t[i], k)) bad++;
		total += t[i].seen; badn += bad;
	}
	printf("함수 %d 개, 비교 %ld 건, 차이 %ld\n", nt, total, badn);
	hal_pc_reset();
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, badn);
}
#define PRUN(t, n) p_run(t, (int)(sizeof t / sizeof t[0]), n)
static void test_pas_fn_power(void) { PRUN(pas_t1, 400); }
static void test_pas_fn_req(void) { PRUN(pas_t2, 400); }
static void test_pas_fn_mode(void) { PRUN(pas_t3, 3000); }
static void test_pas_fn_step(void) { PRUN(pas_t3b, 25000); }
static void test_pas_fn_level(void) { PRUN(pas_t4, 500); }
static void test_pas_fn_warn(void) { PRUN(pas_t5, 8000); }
