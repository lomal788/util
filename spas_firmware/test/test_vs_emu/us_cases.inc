/* 초음파(us_*.c) ↔ 원본 비교 (test_main.c 가 포함한다)
 *
 * 함수 단위: 센서 구성·거리·상태를 무작위로 만들어 원본(emu_call)과 C 에 똑같이 넣고, RAM 대응표 전체·돌려준 값·BGND·DEM 을 견준다.
 * 상태를 만들 때 C 의 초기화 함수로 구조(패턴 표·주소)를 채운다. 그 함수들도 아래 표에서 원본과 견주므로 입력일 뿐이다.
 * 목록 밖 주소를 건드리는 상태(us_far)는 원본이라면 다른 모듈 RAM 을 읽는 경우라 빼고 센다.
 */
#include "mod_ram.h"
#include "pas.h"
#include "pas_mem.h"
#include "us.h"
#include "us_mem.h"

static void test_us_tables(void)
{
	for (unsigned i = 0; i < sizeof us_rom1; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(US_ROM1_LO + i))[0], us_rom1[i]);
	for (unsigned i = 0; i < sizeof us_rom2; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(US_ROM2_LO + i))[0], us_rom2[i]);
	for (unsigned i = 0; i < sizeof us_rom3; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(US_ROM3_LO + i))[0], us_rom3[i]);
	printf("초음파 ROM 표 %u 바이트 같음\n", (unsigned)(sizeof us_rom1 + sizeof us_rom2 + sizeof us_rom3));
}

/* ------------------------------------------------------------ 무작위 상태 */

static int uz_mid;                            /* 이 사례의 가운데 거리: 문턱 둘레에 모이게 */
static uint8_t rb(void)
{
	switch (rnd() % 8) {
	case 0: return 0;
	case 1: return 0xFF;
	case 2: return (uint8_t)(rnd() % 4);
	case 3: case 4: return (uint8_t)(uz_mid + (int)(rnd() % 25) - 12);
	case 5: return (uint8_t)(rnd() % 0x40);
	default: return (uint8_t)rnd();
	}
}
static int uz_tie;                            /* 1: 값이 몇 가지로 모이는 사례. 같음·문턱 바로 위아래를 자주 만든다 */
static uint16_t rw(void)
{
	static const uint8_t gap[] = { 0, 0, 0, 1, 5, 6, 7, 10, 14, 15, 19, 20, 21 };
	if (uz_tie && rnd() % 8) return (uint16_t)(uz_mid + gap[rnd() % sizeof gap]);
	switch (rnd() % 10) {
	case 0: case 1: case 2: return 0xFFFF;
	case 3: return (uint16_t)(rnd() % 24);
	case 4: case 5: return (uint16_t)(rnd() % 300);
	case 6: return (uint16_t)(rnd() % 5 ? rnd() % 0x400 : rnd());
	default: { int v = uz_mid + (int)(rnd() % 31) - 15; return (uint16_t)(v < 0 ? 0 : v); }
	}
}
static void u_to_emu(void)
{
#define X(a, n, name) emu_write_block(e, G(0x##a), us_ram.name, n);
	US_RAM_LIST(X)
#undef X
}
static void rwords(uint16_t a, int n) { for (int i = 0; i < n; i++) sw((uint16_t)(a + 2 * i), rw()); }
static void rbytes(uint16_t a, int n) { for (int i = 0; i < n; i++) sb((uint16_t)(a + i), rb()); }
static void rsmall(uint16_t a, int n, int m) { for (int i = 0; i < n; i++) sb((uint16_t)(a + i), (uint8_t)(rnd() % (unsigned)m)); }

/* 사양 한 줄 (15DA 줄 0, 15C7 줄 1) */
static void u_spec_row(uint16_t p)
{
	for (int i = 0; i < 3; i++) {
		sb((uint16_t)(p + i), (uint8_t)(20 + rnd() % 80));
		sb((uint16_t)(p + 3 + i), (uint8_t)(20 + rnd() % 200));
		sb((uint16_t)(p + 8 + i), (uint8_t)(20 + rnd() % 200));
		sb((uint16_t)(p + 0xB + i), (uint8_t)(20 + rnd() % 200));
		sb((uint16_t)(p + 0xE + i), (uint8_t)(20 + rnd() % 230));
	}
	for (int i = 0; i < 2; i++) { sb((uint16_t)(p + 6 + i), (uint8_t)(rnd() % 120)); sb((uint16_t)(p + 0x11 + i), (uint8_t)(rnd() % 120)); }
	if (rnd() % 12 == 0) sb((uint16_t)(p + 5), 0);
	if (rnd() % 4 == 0) sb((uint16_t)(p + 8), 0);
	if (rnd() % 4 == 0) sb((uint16_t)(p + 9), 0);
	if (rnd() % 4 == 0) sb((uint16_t)(p + 0xA), 0);
}
static void u_seq(void)
{
	us_seq_init((uint8_t)(rnd() % 5));
	for (uint16_t a = 0x35B0; a <= 0x35C4; a++) if (rnd() % 3 == 0) sb(a, (uint8_t)(rnd() % 6));
	if (rnd() % 2) sb(0x35B0, (uint8_t)(rnd() & 0x3F));
	if (rnd() % 2) sb(0x35C3, (uint8_t)(rnd() & 0x1F));
	if (rnd() % 2) sb(0x35C4, (uint8_t)(rnd() & 0x1F));
	for (uint16_t a = 0x35B1; a <= 0x35B5; a++) if (ub(a) > 2) sb(a, (uint8_t)(rnd() % 3));
	if (rnd() % 8) sb(0x35C0, (uint8_t)(rnd() % 5));
	sb(0x35BE, (uint8_t)(rnd() % 4));       /* 요청이 0–3 만 받으므로 늘 그 안이다 */
	if (rnd() % 8) sb(0x35B9, (uint8_t)(rnd() % 4));
	if (rnd() % 8) sb(0x35B8, (uint8_t)(rnd() % 4));
	sb(0x35B6, 0xA); sb(0x35B7, 2);
}
static void u_track(void)                    /* 센서 추적 1C28–20CD */
{
	rwords(0x1C30, 4); rwords(0x1C38, 32);
	for (int i = 0; i < 32; i++) sb((uint16_t)(0x1C78 + i), rnd() % 3 ? 0xFF : rb());
	for (int i = 0; i < 0x24; i++)
		for (int j = 0; j < 2; j++) {
			uint16_t p = j ? FOE(i) : TRK(i);
			uint8_t v = 0;
			int n = (int)(rnd() % 6);
			for (int k = 0; k < 5; k++) { v = (uint8_t)(v + 1 + rnd() % 40); sb((uint16_t)(p + k), k < n ? v : 0); }
			if (rnd() % 4 == 0) sb(p, (uint8_t)uz_mid);
			sb((uint16_t)(p + 5), rb());
			sw((uint16_t)(p + 6), rw());
			sb((uint16_t)(p + 8), rnd() % 4 ? (uint8_t)(rnd() % 120) : 0xFF);
			sb((uint16_t)(p + 9), (uint8_t)(rnd() % 2));
			sb((uint16_t)(p + 0xA), rnd() % 3 ? (uint8_t)(rnd() & 0x7F) : (uint8_t)(rnd() & 0xF));
		}
	rsmall(0x1CA5, 32, 3);
	if (rnd() % 2) for (int i = 0; i < 32; i++) sb((uint16_t)(0x1CA5 + i), 0);
	rbytes(0x1C9E, 6); rbytes(0x1C2A, 6);
	for (int i = 0; i < 32; i++) { sb((uint16_t)(0x1FDF + i), (uint8_t)(rnd() % 16)); sb((uint16_t)(0x204E + i), (uint8_t)(rnd() % 5)); sb((uint16_t)(0x206E + i), rnd() % 2 ? 0 : 0xFF); }
	rbytes(0x1FDD, 2); sb(0x1FFF, rb());
	for (int r = 0; r < 2; r++) {
		uint16_t p = r ? 0x2010 : 0x2000;
		sb(p, (uint8_t)(rnd() % 3 ? 0xC9 + rnd() % 16 : 20 + rnd() % 180)); sb((uint16_t)(p + 1), rb()); sb((uint16_t)(p + 2), (uint8_t)(rnd() % 5));
		sb((uint16_t)(p + 3), rnd() % 2 ? 0 : rb()); sb((uint16_t)(p + 4), (uint8_t)(rnd() % 3 ? 0 : rnd() % 32)); sb((uint16_t)(p + 5), (uint8_t)(rnd() & 7));
		static const uint16_t w[] = { 0, 1, 0xC8, 0xC9, 0xFE, 0xFF, 0x100, 0xFEFF, 0xFF00, 0xFFFF };
		for (int k = 6; k <= 0xA; k += 2) sw((uint16_t)(p + k), rnd() % 3 ? w[rnd() % 10] : (uint16_t)(rnd() % 0x200));
		sb((uint16_t)(p + 0xC), (uint8_t)(rnd() % 3)); sb((uint16_t)(p + 0xD), (uint8_t)(rnd() % 15)); sw((uint16_t)(p + 0xE), (uint16_t)(rnd() & rnd() & rnd()));
	}
	sb(0x2020, (uint8_t)(rnd() % 6 ? 0x3C + rnd() % 0x7E : rnd() % 3 ? 0 : rnd()));
	for (uint16_t a = 0x2021; a <= 0x2026; a++) sb(a, (uint8_t)(rnd() % 2 ? 0 : rnd() % 2 ? (uint8_t)uz_mid : rnd()));
	sb(0x2027, rb());
	rbytes(0x2028, 12); sw(0x2040, (uint16_t)(rnd() & 0xFFF));
	for (int i = 0; i < 12; i++) sb((uint16_t)(0x2042 + i), rnd() % 3 ? (uint8_t)(20 + rnd() % 40) : rb());
	rwords(0x208E, 32);
	sw(0x185E, (uint16_t)(rnd() % 3 ? rnd() % 4 : 0xFFFF - rnd() % 2));
}
static void u_fault(void)
{
	for (int i = 0; i < 12; i++) {
		static const uint16_t c[] = { 0, 0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x44, 0x4C, 0x0C };
		sw((uint16_t)(0x16A8 + 3 * i), c[rnd() % 12]); sb((uint16_t)(0x16AA + 3 * i), (uint8_t)(rnd() % 3 ? rnd() % 7 : 0xFD + rnd() % 3));
		sb((uint16_t)(0x3582 + 2 * i), (uint8_t)(rnd() % 2 ? 0 : rnd() % 4)); sb((uint16_t)(0x3583 + 2 * i), (uint8_t)(rnd() % 3 ? rnd() % 7 : 0xFD + rnd() % 3));
	}
	sw(0x16CC, (uint16_t)rnd()); sb(0x16CC, (uint8_t)(rnd() % 8 ? rnd() % 12 : 0xFF)); sb(0x1603, (uint8_t)(rnd() % 13));
	rsmall(0x103E, 20, 256);
	for (int i = 0; i < 10; i++) { static const uint8_t f[] = { 0, 1, 2, 4, 0x10, 0x20, 0x40, 0x80 }; sb((uint16_t)(0x1048 + i), f[rnd() % 8]); }
	sb(0x16DD, (uint8_t)(rnd() % 2 ? 0 : rnd() % 64));
}
static void u_echo_now(uint8_t id)           /* 처리 중인 센서 하나 */
{
	sb(E_ID, id);
	int n = (int)(rnd() % 7);
	uint8_t v = 0;
	for (int i = 0; i < 8; i++) { v = (uint8_t)(v + 1 + rnd() % 30); sb((uint16_t)(E_BUF + i), i < n ? (rnd() % 12 ? v : rb()) : 0); }
	if (n && rnd() % 4 == 0) sb(E_BUF, rb());
	sb(E_CNT, (uint8_t)(rnd() % 10 ? n : rnd() % 9));
	sb(E_W0, (uint8_t)(rnd() % 3 ? rnd() % 0x60 : rb())); sb(E_W1, rb()); sb(E_W2, rb());
	sb(E_RING, rnd() % 3 ? 0 : rb());
	us_echo_kind();
	if (id >= 0x20 && rnd() % 2) { sb(E_FLG, ub(E_FLG) ^ 2); sw(E_ROW, (uint16_t)(uw(E_ROW) ^ 0x10)); }
	sb(E_DIV, rnd() % 4 == 0 ? 0x12 : 6);
}
static void u_caps(uint16_t r)               /* 기록 하나의 캡처 8채널 */
{
	for (int c = 0; c < 8; c++) {
		uint16_t p = (uint16_t)(r + 7 + 8 * c);
		int n = (int)(rnd() % 10);
		uint8_t v = 0;
		for (int k = 0; k < 7; k++) sb((uint16_t)(p + k), 0);
		if (rnd() % 4 == 0) {                /* 진단 응답 모양 */
			sb(p, (uint8_t)(rnd() % 0x38)); sb((uint16_t)(p + 1), (uint8_t)(0xD + rnd() % 14)); sb((uint16_t)(p + 2), (uint8_t)(0x1B + rnd() % 24));
			sw((uint16_t)(p + 3), (uint16_t)(rnd() % 4 ? 0x1F0 + rnd() % 0x104 : (rnd() % 2 ? 0x1F2 : 0x2F0) + rnd() % 3 - 1)); sb((uint16_t)(p + 5), rb()); sb((uint16_t)(p + 6), (uint8_t)(rnd() % 0x38)); sb((uint16_t)(p + 7), (uint8_t)(rnd() % 8 ? 4 : 5));
			continue;
		}
		if (n) sb(p, (uint8_t)(rnd() % 4 ? 0x10 + rnd() % 0x50 : rb()));
		for (int k = 1; k <= n && k < 7; k++) { v = (uint8_t)(v + rnd() % 40); sb((uint16_t)(p + k), rnd() % 16 ? v : rb()); }
		sb((uint16_t)(p + 7), (uint8_t)(n < 8 ? n : 8 + rnd() % 248));
	}
}
static void u_zone(void)                     /* 구역 계산 중간 상태 */
{
	for (int side = 0; side < 2; side++) {
		(side ? us_zone_front_init : us_zone_rear_init)();
		int n = (int)(rnd() % 3);
		for (int i = 0; i < n; i++) { rwords(side ? 0x20AE : 0x208E, 16); (side ? us_zone_front : us_zone_rear)(); }
	}
	if (rnd() % 2) { us_zone_rear_init(); us_zone_rear(); }
	rwords(0x2472, 21);
	for (int i = 0; i < 16; i++) if (rnd() % 2) sw((uint16_t)(0x24A0 + 2 * i), rw());
	for (int i = 0; i < 5; i++) {
		sw((uint16_t)(0x1120 + 3 * i), rw()); sb((uint16_t)(0x1122 + 3 * i), (uint8_t)(rnd() % (rnd() % 3 ? 2 : 4)));
		sw((uint16_t)(0x2444 + 3 * i), rw()); sb((uint16_t)(0x2446 + 3 * i), (uint8_t)(rnd() % 2));
	}
	rwords(0x2453, 5);
	for (int i = 0; i < 20; i++) {
		uint16_t a = (uint16_t)(0x24BF + rnd() % (0x254E - 0x24BF));
		if (a == 0x24D6 || a == 0x24D5) continue;
		sb(a, rb());
	}
	if (rnd() % 2) sb(0x24BF, (uint8_t)rnd());
	if (rnd() % 2) sb(0x24C0, (uint8_t)rnd());
	if (rnd() % 2) sb(0x24CC, (uint8_t)(rnd() % 8));
	if (rnd() % 2) sb(0x24D0, (uint8_t)rnd());
	if (rnd() % 2) sb(0x249E, (uint8_t)(rnd() % 2 ? rnd() % 8 : 0xFF));
	if (rnd() % 2) sb(0x24CD, (uint8_t)rnd());
	for (int i = 0; i < 7; i++) if (rnd() % 2) { sb((uint16_t)(0x24FF + 5 * i), (uint8_t)(rnd() % 3)); sw((uint16_t)(0x2501 + 5 * i), rw()); sb((uint16_t)(0x2503 + 5 * i), (uint8_t)(rnd() % 32)); }
	for (int i = 0; i < 2; i++) if (rnd() % 2) { sb((uint16_t)(0x2522 + 5 * i), (uint8_t)(rnd() % 3)); sw((uint16_t)(0x2524 + 5 * i), rw()); }
	for (uint16_t p = 0x24FF; p < 0x252C; p = (uint16_t)(p + 5)) if (rnd() % 2) sb((uint16_t)(p + 1), (uint8_t)(rnd() % 6));
	for (int side = 0; side < 2; side++)                               /* 뒤·앞 사본의 붙들기 시계 아홉 */
		for (int i = 0; i < 9; i++) if (rnd() % 2) { sb((uint16_t)((side ? 0x261D : 0x258E) + 5 * i), (uint8_t)(rnd() % 6)); sb((uint16_t)((side ? 0x261E : 0x258F) + 5 * i), (uint8_t)(rnd() % 6)); }
	if (rnd() % 2) sb(0x245D, (uint8_t)(rnd() % 0x65));
	uint16_t q = uw(0x254E);                                          /* 앞 회 값의 사본 */
	for (int i = 0; i < 10; i++) if (rnd() % 2) sw((uint16_t)(q + 0x10 + 2 * i), rw());
	if (rnd() % 2) sb((uint16_t)(q + 0x24), (uint8_t)rnd());
}
static void u_flat(void)
{
	for (int k = 0; k < 2; k++) {
		uint16_t p = k ? 0x349C : 0x348A;
		if (rnd() % 2) { sw(p, (uint16_t)rnd()); sw((uint16_t)(p + 2), (uint16_t)rnd()); }
		uint16_t q = k ? 0x12D2 : 0x12F0;                                  /* 세는 문턱(센서 수에 따라 15–98) 바로 옆 값 */
		for (int i = 4; i < 14; i++) sb((uint16_t)(p + i), (uint8_t)(rnd() % 4 ? ub((uint16_t)(q + 0x1B + rnd() % 3)) + rnd() % 4 - 1 : rnd() % 100));
		if (rnd() % 2) { sw((uint16_t)(p + 0xE), (uint16_t)rnd()); sw((uint16_t)(p + 0x10), (uint16_t)rnd()); }
	}
}

#define CMD_SLOT 0x359Au
/* 센서 구성부터 새로. 짧은 되풀이에서는 구성은 두고 값만 바꾼다 */
static void u_base(int k)
{
	uz_mid = (int)(rnd() % 3 ? 10 + rnd() % 110 : rnd() % 256);
	uz_tie = rnd() % 3 == 0;
	if (uz_tie && rnd() % 6 == 0) uz_mid += 220;                      /* 제곱이 16비트를 넘는 먼 거리 */
	if (k % 8 == 0) {
		for (unsigned i = 0; i < sizeof us_ram; i++) ((uint8_t *)&us_ram)[i] = 0;
		emu_read_block(e, G(0x1104), us_ram.near, sizeof us_ram.near);     /* 처음 값이 있는 표 */
		sb(M_READY, 3);
		u_spec_row(0x15DA); u_spec_row(0x15C7);
		for (uint16_t a = 0x15ED; a <= 0x15F0; a++) sb(a, (uint8_t)(rnd() % 200));
		sb(0x15C5, (uint8_t)(rnd() % 3 ? 0 : rnd()));
		us_spec_load();
		us_track_init(0x167E);
		us_drv_init(PAT(0), 2, 0x6AA8, 0x6B28);
		us_zone_front_init(); us_zone_rear_init();
	}
	sw(CMD_SLOT, 0);
	sb(M_SEL, (uint8_t)(rnd() % 3 ? 3 : rnd() % 6)); sb(M_ACT, (uint8_t)(rnd() % 32)); sb(M_READY, (uint8_t)(rnd() % 4 ? 3 : rnd() % 4));
	sb(M_TEST, (uint8_t)(rnd() % 6 ? 0 : rnd() & 0xF)); sb(M_FLAG, (uint8_t)(rnd() % 4));
	sb(M_VSTAT, (uint8_t)(rnd() % 6)); sb(M_WAIT, (uint8_t)(rnd() % 6 ? rnd() % 4 : 0xFF)); sb(M_SPEED, (uint8_t)(rnd() % 5)); sb(M_RANGE, (uint8_t)(rnd() % 5));
	sb(M_IN_LOCK, (uint8_t)(rnd() % 4 == 0)); sb(M_VOLT, (uint8_t)(rnd() % 2)); sb(M_DIR_F, (uint8_t)(rnd() % 3)); sb(M_DIR_R, (uint8_t)(rnd() % 3));
	for (uint16_t p = 0x15B6; p <= 0x15C1; p = (uint16_t)(p + 0xB)) {
		static const uint8_t q[] = { 0, 1, 2, 4, 0x10, 0x12, 0x14, 0x18, 0x1C, 8, 3 };
		sb(p, (uint8_t)(rnd() % 10 ? rnd() % 11 : rnd() % 14)); sb((uint16_t)(p + 1), q[rnd() % 11]); sb((uint16_t)(p + 2), q[rnd() % 11]);
	}
	for (uint16_t a = 0x15AE; a <= 0x15B5; a++) sb(a, (uint8_t)(rnd() % 3 ? 0 : rnd()));
	sb(G_KIND, (uint8_t)(rnd() % 5)); sb(G_NOW, (uint8_t)(rnd() % 5)); sb(G_DIST, rb()); sb(G_LAST, (uint8_t)(rnd() % 8)); sw(G_PAT, PAT(6));
	static const uint8_t lv[] = { 0x14, 0x28, 0x3C, 0x50 };
	for (uint16_t a = 0x16CD; a <= 0x16D0; a++) sb(a, lv[rnd() % 4]);
	for (uint16_t a = 0x16DE; a <= 0x16E0; a++) sb(a, lv[rnd() % 4]);
	sb(0x16E2, (uint8_t)(rnd() & 0xF));
	sb(0x15F2, (uint8_t)(rnd() % 3));
	sw(0x16A2, (uint16_t)(rnd() % 2 ? 0xF0FF : rnd())); sw(0x16A4, (uint16_t)(rnd() % 2 ? 0xF93F : rnd()));
	sb(0x16A6, rb()); sb(0x16A7, rb());
	for (int i = 0; i < 4; i++) { sw((uint16_t)(0x15F3 + 4 * i), (uint16_t)rnd()); sw((uint16_t)(0x15F5 + 4 * i), (uint16_t)(rnd() % 3 ? rnd() : 0xFFFF)); }
	u_seq(); u_track(); u_fault(); u_zone(); u_flat();
	for (int i = 0; i < 3; i++) {
		uint16_t r = REC(i), s = (uint16_t)(rnd() % 3 ? 0xF0FF : rnd());
		sb(r, (uint8_t)((rnd() % 4) << 6 | rnd() % 7)); sw((uint16_t)(r + 1), (uint16_t)rnd()); sw((uint16_t)(r + 3), s); sw((uint16_t)(r + 5), (uint16_t)(rnd() % 3 ? 0xF93F : rnd()));
		u_caps(r);
	}
	sb(T_SLOT, (uint8_t)(rnd() % 3));
	u_echo_now((uint8_t)(rnd() % 32));
}

/* ------------------------------------------------------------ 함수 표 */

#define COMMA ,
#define SCR 0x3E00u                          /* 결과를 받을 자리 (대응표 밖) */
static struct { uint8_t pg; uint16_t ad, d; uint8_t ar[24]; int n; uint32_t cd; int rk; uint8_t *out; int on; } uc;
static uint8_t uo[16];
static uint32_t ua[8];
static void ab(uint32_t v) { uc.ar[uc.n++] = (uint8_t)v; }
static void aw(uint32_t v) { ab(v >> 8); ab(v); }
static void rtb(uint8_t v) { uc.rk = 1; uc.cd = v; }
static void rtw(uint16_t v) { uc.rk = 2; uc.cd = v; }
static void ow(int i, uint16_t v) { uo[i] = (uint8_t)(v >> 8); uo[i + 1] = (uint8_t)v; }
static uint8_t rid(void) { return (uint8_t)(rnd() % 32); }
static uint8_t rcross(void) { uint8_t i; do i = rid(); while (!uw(SPECW(i))); return i; }
static uint8_t rself(void) { uint8_t i; do i = rid(); while (uw(SPECW(i))); return i; }
static uint16_t rrec(void) { return REC(rnd() % 3); }
static us_shot ush;
static int ush_push(void) { aw(ush.t0); ab(ush.side); for (int i = 0; i < 4; i++) ab(ush.id[i]); aw(ush.cap); return 0; }
static void ush_make(void)
{
	uint8_t p = (uint8_t)(rnd() % 7);
	uint16_t r = rrec();
	ush = (us_shot){ (uint16_t)rnd(), (uint8_t)(rnd() % 2), { 0 }, (uint16_t)(r + 7) };
	for (int i = 0; i < 4; i++) ush.id[i] = ub((uint16_t)(PAT(p) + 9 + 4 * ush.side + i));
	if (rnd() % 8 == 0) ush.id[rnd() % 4] = 0xFF;
}
static void u_word_scr(uint16_t v) { ew16(SCR, v); }

#define UF(id, PG, AD, SET, RUN) static void us_s##id(void) { uc.pg = PG; uc.ad = AD; SET; } static void us_r##id(void) { RUN; }
/* 구동·차례 (단계 3) */
UF(93AD, 0xF9, 0x93AD, uc.d = ua[0] = rnd() % 4; aw(ua[1] = rnd() % 20 ? 0x3582 + 2 * (rnd() % 12) : 0x3582), us_line_count(ua[0], ua[1]))
UF(93CF, 0xF9, 0x93CF, uc.d = 0x15B9; for (int i = 0; i < 8; i++) sb(0x15B9 + i, rnd()); aw(ua[0] = rrec()); ab(ua[1] = 1u << rnd() % 8), us_cmd_build(0x15B9, ua[0], ua[1]))
UF(949B, 0xF9, 0x949B, uc.d = 0x15B9; for (int i = 0; i < 8; i++) sb(0x15B9 + i, rnd() % 3 ? 0xFF ^ (rnd() % 4 ? 0 : 1u << rnd() % 8) : rnd()), rtb(us_cmd_level(0x15B9)))
UF(9333, 0xF9, 0x9333, uc.d = ua[0] = PAT(rnd() % 7); ab(ua[1] = rnd()); aw(ua[2] = rnd()); aw(ua[3] = rnd()), us_drv_init(ua[0], ua[1], ua[2], ua[3]))
UF(A2D5, 0xF9, 0xA2D5, uc.d = ua[0] = rnd() % 5, us_seq_init(ua[0]))
UF(A319, 0xF9, 0xA319, uc.d = SCR; aw(SCR + 1), us_seq_next(&uo[0], &uo[1]); uc.on = 2)
UF(A3FE, 0xF9, 0xA3FE, if (rnd() % 8 == 0) sb(0x35BE, 4 + rnd() % 3), us_seq_step())
UF(A45A, 0xF9, 0xA45A, if (rnd() % 8 == 0) sb(0x35BE, 4 + rnd() % 3), us_seq_sum())
UF(A4B8, 0xF9, 0xA4B8, uc.d = ua[0] = rnd() % 7; ab(ua[1] = rnd() % 4), us_seq_set(ua[0], ua[1]))
UF(A4F2, 0xF9, 0xA4F2, , us_seq_try())
UF(A540, 0xF9, 0xA540, , us_seq_apply())
UF(A5A5, 0xF9, 0xA5A5, uc.d = SCR; ua[0] = rnd() % 5; ua[1] = rnd() % 4; ua[2] = rnd() % 8 ? 4 : rnd() % 6; ua[3] = rnd() % 2; for (int i = 0; i < 4; i++) ew8(SCR + i, ua[i]),
	for (int i = 0; i < 4; i++) uo[i] = (uint8_t)ua[i]; us_seq_req(uo))
UF(A5E8, 0xF9, 0xA5E8, uc.d = SCR, us_seq_get(uo); uc.on = 4)
UF(8000, 0xE5, 0x8000, , us_run())
UF(8192, 0xE5, 0x8192, uc.d = ua[0] = rnd() % 3 ? (uint16_t)(rnd() & rnd()) : (uint16_t)~uw(0x16A2), us_block(ua[0]))
UF(8299, 0xE5, 0x8299, uc.d = ua[0] = rnd() % 3, us_rec_new(ua[0]))
UF(8374, 0xE5, 0x8374, , rtb(us_running()))
UF(8380, 0xE5, 0x8380, uc.d = ua[0] = rnd() % 2 ? 0x166B : 0x1658; for (int i = 5; i < 11; i++) sb(ua[0] + i, rnd() % 2 * (rnd() % 99)), rtb(us_spec_kind(ua[0])))
UF(83DD, 0xE5, 0x83DD, static const uint16_t t[] = { 0x68C8 COMMA 0x688C COMMA 0x6904 COMMA 0x697C COMMA 0x6940 COMMA 0x69B8 COMMA 0 }; uc.d = ua[0] = t[rnd() % 7]; ab(ua[1] = rnd() % 5); ab(ua[2] = 1 + rnd() % 6); ab(ua[3] = rnd() % 10 ? rnd() % 2 : 2),
	us_pat_add(ua[0], ua[1], ua[2], ua[3]))
UF(85D7, 0xE5, 0x85D7, for (int i = 0; i < 10; i++) sb(0x16D1 + i, rnd() % 3 ? rnd() % 3 : 0xFF), us_pat_pick())
UF(8641, 0xE5, 0x8641, , us_pat_clear())
UF(86A8, 0xE5, 0x86A8, sb(0x16DC, rnd() % 8); sb(0x16DB, rnd() % 8), us_ofs_load())
UF(86E0, 0xE5, 0x86E0, us_pat_clear(); sb(0x16DC, rnd() % 8); sb(0x16DB, rnd() % 8), us_pat_load())
UF(87A8, 0xE5, 0x87A8, u_spec_row(0x15DA); u_spec_row(0x15C7), us_spec_load())
UF(88BD, 0xE5, 0x88BD, , rtb(us_cmd_all()))
UF(913D, 0xE5, 0x913D, uc.d = ua[0] = rnd() % 6; if (rnd() % 2) { sb(0x16DB, 6); sb(0x16DC, 6); } ab(ua[1] = rnd() % 3 ? (uint8_t)(ub(0x16CD + rnd() % 4) + rnd() % 5 - 1) : rb()), us_kind_set(ua[0], ua[1]))
UF(924E, 0xE5, 0x924E, , rtb(us_kind_now()))
UF(92A1, 0xE5, 0x92A1, if (rnd() % 2) sb(0x165B, 0), us_pat_fix())
UF(92D3, 0xE5, 0x92D3, if (rnd() % 2) sb(0x165B, rnd() % 2 ? rnd() : 0xDD + rnd() % 3); if (rnd() % 2) sb(0x166E, rnd() % 2 ? rnd() : 0xDD + rnd() % 3); if (rnd() % 2) { sb(0x16DB, 6); sb(0x16DC, 6); }, us_level_fix())
UF(9363, 0xE5, 0x9363, uc.d = ua[0] = rnd() % 7, us_side_swap(ua[0]))
UF(9033, 0xE5, 0x9033, , rtw(us_nbr_load()))
UF(90AB, 0xE5, 0x90AB, uc.d = 0x167E, us_tri_load(0x167E))
/* 켜기·모드 */
UF(m000, 0xE4, 0x8000, uc.d = SCR; aw(SCR + 1), us_want(&uo[0], &uo[1]); uc.on = 2)
UF(806A, 0xE4, 0x806A, , us_spec_read())
UF(820E, 0xE4, 0x820E, uc.d = ua[0] = rnd() % 3; ab(ua[1] = rnd() % 60 - 20); ab(ua[2] = ua[1] - rnd() % 6); ab(ua[3] = ua[1] + rnd() % 40); ab(ua[4] = ua[3] - rnd() % 6); ab(ua[5] = ua[rnd() % 2 ? 1 : 3] + rnd() % 13 - 6),
	rtb(us_dir_pick(ua[0], ua[5], ua[1], ua[2], ua[3], ua[4])))
UF(8237, 0xE4, 0x8237, , us_dir())
UF(8283, 0xE4, 0x8283, , us_temp_set())
UF(8BB6, 0xE4, 0x8BB6, , us_temp())
UF(830C, 0xE4, 0x830C, uc.d = ua[0] = rnd() % 6; ab(ua[1] = rnd() % 6), rtb(us_on_pair(ua[0], ua[1])))
UF(8328, 0xE4, 0x8328, uc.d = 0x15C1; ab(ua[0] = rnd() % 6); if (rnd() % 3 == 0) { sb(M_VSTAT, 4); sb(M_IN_LOCK, 0); } for (int i = 1; i < 4; i++) ab(ua[i] = rnd() % 3 ? rnd() % 6 : rnd()), us_mode_step(0x15C1, ua[0], ua[1], ua[2], ua[3]))
UF(8679, 0xE4, 0x8679, uc.d = ua[0] = rnd() % 5, rtb(us_range(ua[0])))
UF(86DE, 0xE4, 0x86DE, , us_mask())
UF(881A, 0xE4, 0x881A, , rtb(us_volt()))
UF(895F, 0xE4, 0x895F, , us_init())
UF(89BC, 0xE4, 0x89BC, , us_main())
UF(8CE1, 0xE4, 0x8CE1, uc.d = rnd() % 2; ab(ua[0] = rnd() % 3), rtb(us_not0(ua[0])))
UF(8E26, 0xE4, 0x8E26, uc.d = ua[0] = rnd() % 3, rtb(us_dir_get(ua[0])))
UF(9304, 0xE4, 0x9304, uc.d = ua[0] = rnd() % 2; ab(ua[1] = rnd() % 8 ? rnd() % 3 : 3), rtw(us_cmd_spec(ua[0], ua[1])))
UF(B4A1, 0xE0, 0xB4A1, uc.d = ua[0] = rnd() % 9; ab(ua[1] = rnd() % 4); ab(ua[2] = rnd() % 8 ? rnd() % 2 : 2); aw(ua[3] = rnd() % 8 ? 0x15B9 : 0), us_cfg_row(ua[0], ua[1], ua[2], ua[3]))
UF(BCB7, 0xE0, 0xBCB7, uc.d = ua[0] = rnd() % 8, rtb(us_cfg_a(ua[0])))
UF(BD8A, 0xE0, 0xBD8A, uc.d = ua[0] = rnd() % 8, rtb(us_cfg_b(ua[0])))
UF(BE27, 0xE0, 0xBE27, uc.d = ua[0] = rnd() % 8, rtb(us_cfg_c(ua[0])))
UF(BEC4, 0xE0, 0xBEC4, uc.d = ua[0] = rnd() % 9, rtb(us_cfg_d(ua[0])))
UF(BF38, 0xE0, 0xBF38, uc.d = ua[0] = rnd() % 9, rtb(us_cfg_e(ua[0])))
UF(854F, 0xE0, 0x854F, uc.d = ua[0] = rnd() % 5; ab(ua[1] = rnd() % 2), rtb(us_cfg_f(ua[0], ua[1])))
UF(859D, 0xE0, 0x859D, uc.d = ua[0] = rnd() % 5, rtb(us_cfg_g(ua[0])))
UF(A1xx, 0xE0, 0xA1A6, ua[0] = rnd() % 8; uc.ad = 0xA1A6 + 0xF * ua[0], rtb(us_cfg_lim(ua[0])))
/* 측정 (단계 4) */
UF(8086, 0xF0, 0x8086, uc.d = ua[0] = rw(), rtw(us_narrow(ua[0])))
UF(809D, 0xF0, 0x809D, uc.d = ua[0] = rb(), rtw(us_widen(ua[0])))
UF(80AD, 0xF0, 0x80AD, uc.d = 0x167E, us_track_init(0x167E))
UF(81D7, 0xF0, 0x81D7, uc.d = ua[0] = rnd() % 2 ? 0x2000 : 0x2010, us_row_init(ua[0]))
UF(81F3, 0xF0, 0x81F3, uc.d = ua[0] = rid(), rtb(us_cross(ua[0])))
UF(8275, 0xF0, 0x8275, for (int i = 0; i < 7; i++) ab(rnd()); ab(ua[0] = rid()); aw(ua[1] = rrec() + 7), rtb(us_foe(ua[0], ua[1])))
UF(83B6, 0xF0, 0x83B6, ush_make(); ush_push(), us_shot_run(&ush))
UF(8679f, 0xF0, 0x8679, uc.d = ua[0] = rnd() % 9, us_dist_copy(ua[0]))
UF(87A3, 0xF0, 0x87A3, uc.d = ua[0] = rnd() % 0x24; aw(ua[1] = rrec() + 7 + 8 * (rnd() % 8)), us_echo_get(ua[0], ua[1]))
UF(884A, 0xF0, 0x884A, , us_echo_kind())
UF(888C, 0xF0, 0x888C, if (rnd() % 2) for (int i = 0; i < 32; i++) sw(DIST(i), 0x33 + rnd() % 200); if (rnd() % 2) { sb(E_W0, 0x1D + rnd() % 5); sb(uw(E_NOISE), rnd() % 3 ? 0x1D + rnd() % 0x20 : 0xF9 + rnd() % 4); }, us_noise())
UF(8926, 0xF0, 0x8926, , us_ringing())
UF(89CA, 0xF0, 0x89CA, uc.d = ua[0] = rb(), rtb(us_ring_len(ua[0])))
UF(8A0E, 0xF0, 0x8A0E, , us_floor())
UF(8ADF, 0xF0, 0x8ADF, uc.d = ua[0] = rcross(); if (rnd() % 2) for (int i = 0; i < 32; i++) sw(DIST(i), 1 + rnd() % 60), rtb(us_nbr_near(ua[0])))
UF(8B8A, 0xF0, 0x8B8A, uc.d = ua[0] = rself(); ab(ua[1] = rself()); ab(ua[2] = rcross()), rtb(us_nbr_sum(ua[0], ua[1], ua[2])))
static void u_ghost_in(void)                 /* 정한 거리와 지난 거리를 이번 에코 바로 둘레로 */
{
	uint8_t id = ub(E_ID), r = ub((uint16_t)(0x6EE7 + id)), v = (uint8_t)us_cm(ub((uint16_t)(E_BUF + rnd() % 2)));
	if (us_cross(id)) { if (rnd() % 2) sb(uw(SPECW(id)), 0xFF); return; }
	if (r > 5 || rnd() % 4 == 0) return;
	sb((uint16_t)(0x2021 + r), (uint8_t)(((v + rnd() % 19 - 9) & 0x7F) | (rnd() % 3 ? 0 : 0x80)));
	sb((uint16_t)(0x1C9E + r), (uint8_t)(v + (rnd() % 2 ? 5 + rnd() % 3 : 0 - 5 - rnd() % 3)));
}
UF(8BD2, 0xF0, 0x8BD2, u_ghost_in(), us_ghost())
UF(8CEA, 0xF0, 0x8CEA, sb(E_DIV, 0x12), us_div_near())
UF(8D0C, 0xF0, 0x8D0C, , us_match())
UF(8DB6, 0xF0, 0x8DB6, uc.d = ua[0] = rid(), us_put(ua[0]))
UF(8E1A, 0xF0, 0x8E1A, if (rnd() % 6 == 0) { sb(E_BUF, 1 + rnd() % 2); if (rnd() % 2) { sw(TRK(ub(E_ID)) + 6, 0xFFFF); sw(DIST(ub(E_ID)), 0xFFFF); } }, us_choose())
UF(8F97, 0xF0, 0x8F97, , rtb(us_hold()))
UF(8FF6, 0xF0, 0x8FF6, if (rnd() % 2) { sw(0x185E, 2); for (int i = 0; i < 32; i++) sw(TRK(i) + 6, 200 + rnd() % 99); sw(DIST(ub(E_ID)), 100 + rnd() % 200); }, us_far_drop())
UF(90AE, 0xF0, 0x90AE, uc.d = ua[0] = rid(), rtw(us_nbr_min(ua[0])))
UF(911E, 0xF0, 0x911E, uc.d = ua[0] = rid(), rtw(us_nbr_dist(ua[0])))
UF(9170, 0xF0, 0x9170, uc.d = ua[0] = rw(), us_smooth(ua[0]))
UF(924F, 0xF0, 0x924F, uc.d = ua[0] = rw(), rtw(us_step(ua[0])))
UF(926F, 0xF0, 0x926F, uc.d = ua[0] = rb(), us_avg(ua[0]))
UF(932F, 0xF0, 0x932F, uc.d = SCR; ua[0] = rnd() & 0xFFFF; ew16(SCR, ua[0]); if (rnd() % 4 == 0) sw(0x1FDD, 0), us_time(ua[0]))
UF(9389, 0xF0, 0x9389, uc.d = ua[0] = rw(), rtw(us_cm(ua[0])))
UF(93D6, 0xF0, 0x93D6, uc.d = ua[0] = E_BUF + rnd() % 8, rtw(us_cm_at(ua[0])))
UF(93FF, 0xF0, 0x93FF, uc.d = ua[0] = rw(); ab(ua[1] = rb()), rtw(us_height(ua[0], ua[1])))
UF(9459, 0xF0, 0x9459, uc.d = ua[0] = rnd() % 8, us_drop(ua[0]))
UF(9486, 0xF0, 0x9486, uc.d = ua[0] = rnd() % 9, us_cut(ua[0]))
UF(94BF, 0xF0, 0x94BF, uc.d = ua[0] = rrec() + 7 + 8 * (rnd() % 8); if (rnd() % 2) sb(ua[0] + 1, 0), rtb(us_quiet(ua[0])))
UF(94CE, 0xF0, 0x94CE, uc.d = ua[0] = rnd() % 2 ? 0x2000 : 0x2010; ab(ua[1] = rb()), us_row_time(ua[0], ua[1]))
UF(954B, 0xF0, 0x954B, u_echo_now(0x20 + rnd() % 4); ua[0] = us_cm_i(rnd() % 2); if (rnd() % 2 && ua[0] < 0x7F) sb(0x1C9C + ((ub(E_FLG) & 2) >> 1), ua[0] * (1 + rnd() % 2) + rnd() % 2), us_corner())
UF(96A2, 0xF0, 0x96A2, uc.d = ua[0] = rb(), us_trim(ua[0]))
UF(970D, 0xF0, 0x970D, uc.d = ua[0] = rnd() % 2 ? 0x15DA : 0x15C7; if (rnd() % 2) sb(ua[0] + 9, rb()), rtb(us_gap_spec(ua[0])))
UF(9736, 0xF0, 0x9736, uc.d = ua[0] = rnd() % 2; for (int i = 0; i < 32; i++) if (rnd() % 8) sb(0x1CA5 + i, 0), rtb(us_foe_any(ua[0])))
UF(97AE, 0xF0, 0x97AE, uc.d = ua[0] = rnd() % 2, rtb(us_corner_near(ua[0])))
UF(97F4, 0xF0, 0x97F4, uc.d = ua[0] = rnd() % 8, rtw(us_cm_i(ua[0])))
UF(9810, 0xF0, 0x9810, uc.d = ua[0] = rnd() % 0x22; aw(ua[1] = rrec() + 7); aw(ua[2] = rnd() % 2 ? 0x164E : 0x1644), us_wall(ua[0], ua[1], ua[2]))
UF(98BA, 0xF0, 0x98BA, , us_life())
UF(9995, 0xF0, 0x9995, uc.d = ua[0] = rid(), rtb(us_nbr_agree(ua[0])))
UF(9A7B, 0xF0, 0x9A7B, uc.d = ua[0] = rnd() % 2 * 16; for (int i = 0; i < 32; i++) if (rnd() % 8) bclr(TRK(i) + 0xA, 3), us_block_find(ua[0]))
UF(9B37, 0xF0, 0x9B37, , us_seen_init())
UF(9B4E, 0xF0, 0x9B4E, , us_seen())
UF(BF01, 0xE4, 0xBF01, uc.d = ua[0] = rb(); ab(ua[1] = rb()), rtb(us_addsat(ua[0], ua[1])))
UF(BF0F, 0xE4, 0xBF0F, uc.d = ua[0] = rb(); ab(ua[1] = rb()), rtb(us_subsat(ua[0], ua[1])))
UF(BF1C, 0xE4, 0xBF1C, uc.d = ua[0] = rnd() & 0xFFFF, rtb(us_sqrt(ua[0])))
UF(8C43, 0xE5, 0x8C43, uc.d = ua[0] = rnd() % 3; if (rnd() % 2) sw(0x185E, rnd() % 2 ? 0xFFFF : (rnd() << 8 | 0xFF)), us_shot_count(ua[0]))
UF(8C57, 0xE5, 0x8C57, uc.d = ua[0] = rnd() % 2, us_act_count(ua[0]))
UF(8CB2, 0xE5, 0x8CB2, ush_make(); ush_push(), us_park_feed(0, &ush))
UF(8D03, 0xE5, 0x8D03, ush_make(); ush_push(), us_park_feed(1, &ush))
UF(8D55, 0xE5, 0x8D55, ush_make(); ush_push(), us_park_feed(2, &ush))
UF(8DA7, 0xE5, 0x8DA7, ush_make(); ush_push(), us_park_feed(3, &ush))
UF(89C2, 0xE5, 0x89C2, uc.d = ua[0] = rnd() % 3; ab(ua[1] = rnd() % 5), us_rec_done(ua[0], ua[1]))
/* 구역 */
UF(8DF9, 0xE5, 0x8DF9, ab(rnd()); ab(ua[0] = rnd() % 5), us_zone_run(ua[0]))
UF(9F8B, 0xF8, 0x9F8B, , us_zone_rear())
UF(A02E, 0xF8, 0xA02E, , us_zone_front())
UF(A0D1, 0xF8, 0xA0D1, , us_zone_rear_init())
UF(A181, 0xF8, 0xA181, , us_zone_front_init())
UF(A231, 0xF8, 0xA231, uc.d = ua[0] = rb(), us_zone_time(ua[0]))
UF(A26F, 0xF8, 0xA26F, ua[1] = rnd() % 2; uc.d = ua[0] = ua[1] ? 0x15DA : 0x15C7; aw(ua[2] = ua[1] ? 0x264A : 0x25BB), us_zone_spec(ua[0], ua[2]))
UF(A470, 0xF8, 0xA470, , rtw(us_zone_max()))
UF(A4C2, 0xF8, 0xA4C2, uc.d = SCR; ua[0] = rnd() % 0x130; u_word_scr(ua[0]), uint16_t v = ua[0]; us_far_cm(&v); ow(0, v); uc.on = 2)
UF(A4DB, 0xF8, 0xA4DB, uc.d = ua[0] = rnd() % 2 ? 0x15DA : 0x15C7, rtb(us_zone_kind(ua[0])))
UF(9F37, 0xF8, 0x9F37, uc.d = ua[0] = rnd() % 2 ? 0x208E : 0x20AE, rtb(us_flat_near(ua[0])))
UF(AB69, 0xF8, 0xAB69, uc.d = 0x208E, rtw(us_flat_rear()))
UF(AB50, 0xF8, 0xAB50, uc.d = 0x20AE, rtw(us_flat_front()))
UF(A826, 0xF8, 0xA826, ua[0] = rnd() % 2; uc.d = ua[0] ? 0x12D2 : 0x12F0; aw(ua[1] = ua[0] ? 0x349C : 0x348A); aw(ua[2] = ua[0] ? 0x20AE : 0x208E), us_flat_run(uc.d, ua[1], ua[2]))
UF(A9F2, 0xF8, 0xA9F2, ua[0] = rnd() % 2; uc.d = SCR; for (int i = 0; i < 6; i++) ew8(SCR + i, uo[i] = rnd() % 8 ? 20 + rnd() % 200 : rb()); aw(ua[0] ? 0x12D2 : 0x12F0); aw(ua[0] ? 0x349C : 0x348A),
	us_flat_init(uo, ua[0] ? 0x12D2 : 0x12F0, ua[0] ? 0x349C : 0x348A))
UF(8199, 0xF2, 0x8199, , us_zone_all())
UF(A1ED, 0xF7, 0xA1ED, uc.d = ua[0] = rw(); aw(0x781D); aw(0x791F); aw(0x81), rtw(us_interp(ua[0], 0x781D, 0x791F, 0x81)))
UF(A231s, 0xF7, 0xA231, uc.d = ua[0] = rnd() % 2 ? rw() : (uint16_t)rnd(), rtw(us_sqrt16(ua[0])))
UF(z8208, 0xF2, 0x8208, , uz_8208())
static void z_under(void)                    /* 교차 센서가 두 센서보다 3 이나 6 남짓 먼 문턱 */
{
	uint8_t n = rnd() % 5;
	uint16_t a = 20 + rnd() % 200, b = a + rnd() % 7 - 3, m = (a > b ? a : b) + (rnd() % 2 ? 3 : 6) + rnd() % 3 - 1;
	if (rnd() % 3 == 0) return;
	sw(0x2472 + 6 * n, a); sw(0x2478 + 6 * n, b);
	sw(0x2474 + 6 * n, m); sw(0x2476 + 6 * n, rnd() % 2 ? 0xFFFF : m + rnd() % 3);
	if (rnd() % 4) bset(0x24CF, 1u << n);
}
static void z_mid_in(void)                   /* C 로 먼저 돌려 문턱에 걸린 입력을 고른다: 가운데 물체의 옆 위치 6·7·C, 교차 센서가 직접 센서와 같은 거리 */
{
	static us_ram_t in, best;
	int want = rnd() % 3;
	in = us_ram;
	for (int i = 0; i < 400; i++) {
		us_ram = in;
		uint16_t v = 15 + rnd() % 120, l, r;
		for (uint16_t a = 0x2472; a < 0x24B0; a += 2) if (rnd() % 8) sw(a, v + rnd() % 14);
		l = uw(0x247E); r = uw(0x2484);
		if (want) { uint16_t x = want == 1 ? l : r; sw(rnd() % 2 ? 0x2480 : 0x2482, x); sw(rnd() % 2 ? 0x2480 : 0x2482, x + rnd() % 3); }
		sb(0x24D0, rnd()); sb(0x24D1, rnd());
		best = us_ram;
		uz_8588();
		uint16_t t = uw(0x1126);
		uint8_t d0 = ub(0x24D0), f2 = ub(0x1128);
		us_ram = best;
		if (want == 0 && (t == 6 || t == 7 || t == 0xB || t == 0xC) && (ub(0x24D0) & 0xC)) return;
		if (want == 0 || (f2 & 2) || uw(0x2480) < (want == 1 ? l : r) || uw(0x2482) < (want == 1 ? l : r)) continue;
		if ((d0 & 0xC) == 0xC && rnd() % 2) return;
		if (want == 1 ? (d0 & 0xC) == 4 || ((d0 & 0x1C) == 0x10 && !(f2 & 1)) : (d0 & 0xC) == 8 || ((d0 & 0x1C) == 0x10 && (f2 & 1))) return;
	}
}
UF(z825C, 0xF2, 0x825C, z_under(), uz_825c())
UF(z8588m, 0xF2, 0x8588, z_mid_in(), uz_8588())
UF(z842A, 0xF2, 0x842A, , uz_842a())
UF(z8469, 0xF2, 0x8469, , uz_8469())
UF(z8588, 0xF2, 0x8588, , uz_8588())
UF(z89A7, 0xF2, 0x89A7, ua[0] = rnd() % 5; aw(0x1120 + 3 * ua[0]); ab(ua[0]), uz_89a7(0x1120 + 3 * ua[0], ua[0]))
UF(z9228, 0xF2, 0x9228, uc.d = ua[0] = rnd() % 16; ab(ua[1] = rnd() % 5); ab(ua[2] = rnd() % 2), rtb(uz_9228(ua[0], ua[1], ua[2])))
UF(z9321, 0xF2, 0x9321, , uz_9321())
UF(z94BC, 0xF2, 0x94BC, , uz_94bc())
UF(z95BF, 0xF2, 0x95BF, , uz_95bf())
UF(z963D, 0xF2, 0x963D, , rtb(uz_963d()))
UF(z96D7, 0xF2, 0x96D7, aw(SCR); aw(ua[0] = rw()); aw(ua[1] = rw()); aw(ua[2] = rb()); ab(ua[3] = rnd() % 2); ew16(SCR, 0x5555); ew8(SCR + 2, 0x55),
	uint16_t d = 0x5555; uint8_t f = 0x55; uz_96d7(&d, &f, ua[0], ua[1], ua[2], ua[3]); ow(0, d); uo[2] = f; uc.on = 3)
UF(z977C, 0xF2, 0x977C, uc.d = ua[0] = rw(); aw(ua[1] = rw()); ab(ua[2] = rb()); aw(ua[3] = rnd() % 3 ? rnd() % 0x50 : rw()), rtw(uz_977c(ua[0], ua[1], ua[2], ua[3])))
UF(z97F2, 0xF2, 0x97F2, uc.d = ua[0] = rw(); aw(ua[1] = rnd() % 30 ? rnd() % 200 : 0xFFFB + rnd() % 5); aw(ua[2] = rw()), rtb(uz_97f2(ua[0], ua[1], ua[2])))
UF(z985F, 0xF2, 0x985F, uc.d = 0x249E; ua[0] = rnd() % 21; ew8(SCR, ua[0]); aw(SCR), uo[0] = ua[0]; uz_985f(0x249E, uo); uc.on = 1)
UF(z9892, 0xF2, 0x9892, uc.d = ua[0] = rnd() % 21, uz_9892(ua[0]))
UF(z98E4, 0xF2, 0x98E4, ua[1] = rnd() % 8; uc.d = ua[0] = 0x24A0 + 2 * ua[1]; aw(ua[2] = 0x2540 + 2 * (rnd() % 5)); ab(ua[1]), uz_98e4(ua[0], ua[2], ua[1]))
UF(z995F, 0xF2, 0x995F, , uz_995f())
UF(z9944, 0xF2, 0x9944, uc.d = 7, uz_9944())
UF(z9BBD, 0xF2, 0x9BBD, uc.d = ua[0] = rnd() % 8, uz_9bbd(ua[0]))
UF(z9C11, 0xF2, 0x9C11, , uz_9c11())
UF(z9CB3, 0xF2, 0x9CB3, uc.d = ua[0] = rnd() % 5, rtb(uz_9cb3(ua[0])))
UF(z9D0F, 0xF2, 0x9D0F, uc.d = ua[0] = rnd() % 5, uz_9d0f(ua[0]))
UF(z9E68, 0xF2, 0x9E68, , uz_9e68())
UF(9D66, 0xF9, 0x9D66, , uz_hold())
UF(9F89, 0xF9, 0x9F89, , uz_hold_time())
/* 고장 판정 (단계 5) */
UF(85EF, 0xF0, 0x85EF, ush_make(); for (int i = 0; i < 4; i++) ush.id[i] = rnd() % 3 ? rself() : 0xFF; ush_push(), us_fault_shot(&ush))
UF(92AF, 0xF0, 0x92AF, uc.d = ua[0] = rrec() + 7 + 8 * (rnd() % 8), rtb(us_echo_class(ua[0])))
UF(8653, 0xF0, 0x8653, uc.d = ua[0] = rrec() + 7 + 8 * (rnd() % 8); ab(ua[1] = rnd() % 6), rtb(us_echo_freq(ua[0], ua[1])))
UF(8E23, 0xE5, 0x8E23, , us_fault_init())
UF(8E4B, 0xE5, 0x8E4B, uc.d = ua[0] = rself(); ab(ua[1] = rnd() % 6), us_fault_one(ua[0], ua[1]))
UF(8F41, 0xE5, 0x8F41, ua[0] = rself(); ua[1] = ub(0x6AA8 + ua[0]); uc.d = 0x16A8 + 3 * ua[1]; aw(0x3582 + 2 * ua[1]); ab(ua[0]), us_fault_hold(0x16A8 + 3 * ua[1], 0x3582 + 2 * ua[1], ua[0]))
UF(8FBD, 0xE5, 0x8FBD, uc.d = ua[0] = rid(), rtb(us_line_pair(ua[0])))
UF(8FE0, 0xE5, 0x8FE0, uc.d = ua[0] = rnd() % 12, rtb(us_no_cmd(ua[0])))
UF(8FF8, 0xE5, 0x8FF8, , rtb(us_noise_all()))
UF(91CB, 0xE4, 0x91CB, uc.d = ua[0] = rnd() % 13; ab(ua[1] = rnd() % 3 ? 0xFF : rnd() % 2 ? 1u << rnd() % 8 : rnd()); ab(ua[2] = rnd()); ab(ua[3] = rnd() % 2 ? ua[2] : rnd()), us_fault_dem(ua[0], ua[1], ua[2], ua[3]))

typedef struct { const char *name; void (*set)(void), (*run)(void); int seen, far; } ufn;
#define E(id) { #id, us_s##id, us_r##id, 0, 0 }
static ufn us_t3[] = {
	E(93AD), E(93CF), E(949B), E(9333), E(A2D5), E(A319), E(A3FE), E(A45A), E(A4B8), E(A4F2), E(A540), E(A5A5), E(A5E8), E(8192), E(8299), E(8374), E(8380), E(83DD), E(85D7),
	E(8641), E(86A8), E(86E0), E(87A8), E(88BD), E(913D), E(924E), E(92A1), E(92D3), E(9363), E(9033), E(90AB),
	E(m000), E(806A), E(820E), E(8237), E(8283), E(8BB6), E(830C), E(8328), E(8679), E(86DE), E(881A), E(895F), E(8CE1), E(8E26), E(9304), E(B4A1), E(BCB7), E(BD8A), E(BE27), E(BEC4), E(BF38),
	E(854F), E(859D), E(A1xx),
};
static ufn us_t4[] = {
	E(8086), E(809D), E(80AD), E(81D7), E(81F3), E(8275), E(8679f), E(87A3), E(884A), E(888C), E(8926), E(89CA), E(8A0E), E(8ADF), E(8B8A), E(8BD2), E(8CEA), E(8D0C), E(8DB6), E(8E1A), E(8F97),
	E(8FF6), E(90AE), E(911E), E(9170), E(924F), E(926F), E(932F), E(9389), E(93D6), E(93FF), E(9459), E(9486), E(94BF), E(94CE), E(954B), E(96A2), E(970D), E(9736), E(97AE), E(97F4), E(9810), E(98BA),
	E(9995), E(9A7B), E(9B37), E(9B4E), E(BF01), E(BF0F), E(BF1C), E(83B6), E(8C43), E(8C57), E(8CB2), E(8D03), E(8D55), E(8DA7), E(89C2),
};
static ufn us_tz[] = {
	E(A231), E(A26F), E(A470), E(A4C2), E(A4DB), E(9F37), E(AB69), E(AB50), E(A826), E(A9F2), E(A1ED), E(A231s), E(z8208), E(z825C), E(z842A), E(z8469), E(z8588), E(z89A7), E(z9228), E(z9321),
	E(z94BC), E(z95BF), E(z963D), E(z96D7), E(z977C), E(z97F2), E(z985F), E(z9892), E(z98E4), E(z995F), E(z9944), E(z9BBD), E(z9C11), E(z9CB3), E(z9D0F), E(z9E68), E(9D66), E(9F89), E(8199),
	E(9F8B), E(A02E), E(A0D1), E(A181), E(8DF9),
};
static ufn us_t5[] = { E(85EF), E(92AF), E(8653), E(8E23), E(8E4B), E(8F41), E(8FBD), E(8FE0), E(8FF8), E(91CB) };
static ufn us_tm[] = { E(8000), E(89BC) };
static ufn us_tm2[] = { E(z825C), E(z8588), E(z8588m), E(z89A7), E(A826) };
#undef E

/* 다른 모듈의 값: 속도·온도·사양·전압·DEM */
static void c_us_other(int k)
{
	ew16(0x2A7D, (uint16_t)(rnd() % 3 ? rnd() % 2200 : rnd()));       /* 바퀴 속도 0.01 km/h */
	ew8(0x2A61, (uint8_t)(rnd() % 4 == 0)); ew8(0x2A94, (uint8_t)(rnd() % 8 ? rnd() % 0xC9 : rnd()));
	ew8(0x34FA, (uint8_t)(rnd() % 4 ? 2 : rnd() % 4));
	ew8(0x136A, (uint8_t)(rnd() % 12 != 0)); ew8(0x1372, (uint8_t)(rnd() % 3 == 0)); ew8(0x1373, (uint8_t)(rnd() % 2)); ew8(0x134A, (uint8_t)(rnd() % 6 == 0));
	ew8(0x136A, (uint8_t)(rnd() % 12 != 0));                          /* 사양 준비: 0 이면 읽는 함수마다 BGND */
	ew8(0x2118, (uint8_t)(rnd() % 8 != 0));                           /* DEM 켜짐과 활성 마스크: 꺼져 있으면 보고가 아무 일도 안 한다 */
	for (int i = 0; i < 4; i++) ew8((uint16_t)(0x2108 + i), (uint8_t)(rnd() % 8 ? 0xFF : rnd()));
	if (k % 4 == 0) for (uint16_t a = 0x20B; a <= 0x212; a++) ew8((uint16_t)(NV_IMG_LO + a), (uint8_t)(rnd() % 100 - 40));
	if (k % 4 == 0) for (int i = 0; i < 24; i++) ew8((uint16_t)(NV_IMG_LO + 0x234 + rnd() % (0x2E4 - 0x234)), rb());
	if (k % 4 == 0) { ew8(NV_IMG_LO + 0x34B, (uint8_t)(rnd() % 40)); ew8(NV_IMG_LO + 0x32D, rb()); }
	for (uint8_t v = 0; v < 0x80; v++) if (rnd() % 4 == 0) { ew8((uint16_t)(0x225F + 3 * v), (uint8_t)(rnd() % 5)); ew8((uint16_t)(0x2260 + 3 * v), (uint8_t)(rnd() % 5)); ew8((uint16_t)(0x2261 + 3 * v), (uint8_t)(rnd() & 0x6F)); }
}

/* BGND 의 주소와 차례 (에뮬레이터가 처음 EMU_BGND_LOG 건만 적으므로 그동안만. 건수는 bgnd_diff 가 늘 견준다) */
static int u_bgnd(const char *ctx)
{
	size_t en, n, k = bgnd_seen;
	uint32_t total;
	const emu_bgnd_event *ev = emu_bgnd_log(e, &en, &total);
	const ext_call *x = ext_stub_log(&n);
	if (total > en) return 0;
	for (size_t i = 0; i < n; i++) {
		if (x[i].fn != EXT_BGND) continue;
		if (k < en && ev[k].pc != x[i].a) { printf("  [%s] BGND 주소: 원본 %06X, C %06X\n", ctx, (unsigned)ev[k].pc, (unsigned)x[i].a); return 1; }
		k++;
	}
	return 0;
}

/* 상태를 만들고 양쪽을 돌린다. 1 = 다름, -1 = 뺌 */
static uint8_t us_in[0x290];                  /* US_FN=이름: 그 함수만 돌리고 첫 차이의 입력을 보인다 */
static int u_one(ufn *f, int k)
{
	char ctx[64];
	memset(&uc, 0, sizeof uc);
	u_base(k);
	c_us_other(k);
	f->set();
	u_to_emu();
	snprintf(ctx, sizeof ctx, "%02X:%04X #%d", uc.pg, uc.ad, k);
	stubs_reset();
	emu_write_global(e, 0x146, 0x07);
	c_from_emu();
	us_far_n = 0;
	hal_pc_us_log_clear();
	if (getenv("US_FN")) emu_read_block(e, G(0x2444), us_in, 0x28C);
	f->run();
	if (us_far_n) { f->far++; return -1; }
	emu_regs o;
	int r = ocall(uc.pg, uc.ad, uc.d, 0, uc.ar, (size_t)uc.n, &o), bad = 0;
	if (r != EMU_CALL_RETURNED) { printf("  [%s] 원본 실행 실패 %d\n", ctx, r); return 1; }
	bad += after_ocall(ctx) + u_bgnd(ctx) + l_cmp(ctx);
	uint16_t od = (uint16_t)(o.a << 8 | o.b);
	if (uc.rk == 1) bad += l_ret(ctx, o.b, (uint8_t)uc.cd);
	if (uc.rk == 2 && od != uc.cd) { printf("  [%s] 돌려준 값: 원본 %04X, C %04X\n", ctx, od, uc.cd); bad++; }
	for (int i = 0; i < uc.on; i++) if (eb((uint16_t)(SCR + i)) != uo[i]) { printf("  [%s] 결과 +%d: 원본 %02X, C %02X\n", ctx, i, eb((uint16_t)(SCR + i)), uo[i]); bad++; }
	f->seen++;
	if (bad) {
		printf("  [%s] 인자 D %04X, 스택", ctx, uc.d);
		for (int i = 0; i < uc.n; i++) printf(" %02X", uc.ar[i]);
		printf("\n");
		if (getenv("US_FN")) { for (int i = 0; i < 15; i++) printf(" %02X", eb((uint16_t)(0x1120 + i))); printf("  ← 1120\n"); }
		if (getenv("US_FN")) for (uint16_t a = 0x2444; a < 0x26D0; a += 16) { printf("%04X:", a); for (int i = 0; i < 16; i++) printf(" %02X", us_in[a - 0x2444 + i]); printf("\n"); }
	}
	return bad != 0;
}
/* 무작위 상태의 색인·포인터가 목록 밖을 가리킬 수 있는 함수. 나머지가 목록 밖을 읽으면 C 의 주소가 틀린 것이다 */
static const char us_far_ok[] = " 9995 89C2 8DF9 9F37 z995F z9944 z9E68 9D66 9F8B A02E 8199 A319 8299 8000 89BC ";
static void u_run(ufn *t, int nt, int each)
{
	emu_t *keep;
	id_begin(&keep);
	const char *one = getenv("US_FN");
	long total = 0, far = 0, badn = 0;
	uint32_t start = rng;
	for (int i = 0; i < nt; i++) {
		if (one && strcmp(one, t[i].name)) continue;
		int bad = 0;
		rng = start + (uint32_t)i * 7919u;
		snap_load(&ids[i % 3]);
		for (int k = 0; k < each && bad < (one ? 1 : 2); k++) if (u_one(&t[i], k) == 1) bad++;
		total += t[i].seen; far += t[i].far; badn += bad;
		if (bad || t[i].far) printf("  %s: 견줌 %d, 뺌 %d, 차이 %d\n", t[i].name, t[i].seen, t[i].far, bad);
		if (!bad && t[i].seen < each / 4) badn++;
		char nm[16];
		snprintf(nm, sizeof nm, " %s ", t[i].name);
		if (t[i].far && !strstr(us_far_ok, nm)) { printf("  %s: 목록 밖을 %d 번 읽음\n", t[i].name, t[i].far); badn++; }
	}
	printf("함수 %d 개, 비교 %ld 건, 목록 밖이라 뺀 것 %ld, 차이 %ld\n", nt, total, far, badn);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, badn);
}
#define UR(t, n) u_run(t, (int)(sizeof t / sizeof t[0]), n)
static void test_us_fn_drive(void) { UR(us_t3, 400); }
static void test_us_fn_echo(void) { UR(us_t4, 600); }
static void test_us_fn_zone(void) { UR(us_tz, 1500); }
static void test_us_fn_mid(void) { UR(us_tm2, 12000); }     /* 가운데 구역은 갈래가 많아 따로 더 돌린다 */
static void test_us_fn_fault(void) { UR(us_t5, 1500); }
static void test_us_fn_main(void) { UR(us_tm, 4000); }

/* ------------------------------------------------------------ 인터럽트 (XIRQ FF:C000, ECT FF:C51D–)
 * RTI 로 끝나는 루틴이라 RAM 3E80 의 작은 틀이 인터럽트 프레임을 쌓고 뛰어든다. 레지스터 쓰기와 HAL 호출을 견준다. */

#define TRAMP 0x3E80u
static int isr_call(uint16_t at)
{
	const uint16_t l = TRAMP + 14;
	const uint8_t c[] = { 0xCD, l >> 8, l & 0xFF, 0x35, 0x35, 0x35, 0x3B, 0x3B, 0x06, at >> 8, at & 0xFF, 0xA7, 0xA7, 0xA7, 0x0A };
	emu_write_block(e, G(TRAMP), c, sizeof c);
	emu_regs r;
	emu_get_regs(e, &r);
	r.ccr |= 0x50; r.sp = 0x3F00; r.a = 0; r.b = 0x50; r.x = 0; r.y = 0;
	emu_stub_clear(e);
	emu_mem_trace_range(e, true, 0, TR_RAM);
	int k = emu_call(e, 0xFF, TRAMP, true, &r, NULL, 0, &r, 1000000);
	emu_mem_trace(e, false);
	return k;
}
typedef struct { uint16_t drive, per; uint8_t sense, tie, edge[8], on; char seq[64]; } us_regs;
static void ur_add(us_regs *u, const char *t) { if (strlen(u->seq) + strlen(t) < sizeof u->seq) strcat(u->seq, t); }
static void ur_drive(us_regs *u) { char t[8]; size_t n = strlen(u->seq); if (n >= 5 && u->seq[n - 5] == 'D') u->seq[n - 5] = 0; snprintf(t, sizeof t, "D%04X", u->drive); ur_add(u, t); }
static void ur_load(us_regs *u)
{
	memset(u, 0, sizeof *u);
	u->drive = (uint16_t)(emu_port_output(e, 0x248) << 8 | emu_port_output(e, 0));
	u->per = (uint16_t)(emu_port_output(e, 0x316) << 8 | emu_port_output(e, 0x317));
	u->sense = emu_port_output(e, 3);
	u->tie = emu_port_output(e, 0x4C);
	for (int c = 0; c < 8; c++) u->edge[c] = emu_port_output(e, c < 4 ? 0x4B : 0x4A) >> 2 * (c & 3) & 3;
}
/* 원본의 쓰기 차례 */
static void ur_orig(us_regs *u, uint16_t *lines, int *nline)
{
	size_t n;
	const emu_mem_access *m = emu_mem_log(e, &n, NULL);
	*nline = 0;
	for (size_t i = 0; i < n; i++) {
		uint32_t a = m[i].addr;
		if (!m[i].write) {
			if (a == 0x240) { *lines = (uint16_t)((*lines & 0xFF00) | m[i].value); (*nline)++; }
			if (a == 1) *lines = (uint16_t)((*lines & 0xFF) | m[i].value << 8);
			continue;
		}
		if (a == 0) { u->drive = (uint16_t)((u->drive & 0xFF00) | m[i].value); ur_drive(u); }
		if (a == 0x248) { u->drive = (uint16_t)((u->drive & 0xFF) | m[i].value << 8); ur_drive(u); }
		if (a == 3) { char t[8]; snprintf(t, sizeof t, "S%02X", m[i].value); ur_add(u, t); }
		if (a == 0x4C) ur_add(u, m[i].value ? "C1" : "C0");
		if (a == 0x316) ur_add(u, "P");
	}
}
static void ur_c(us_regs *u)
{
	uint32_t n;
	const hal_pc_us_op *o = hal_pc_us_log(&n);
	char t[8];
	for (uint32_t i = 0; i < n; i++) switch (o[i].kind) {
	case HAL_PC_US_START:                      /* 주기 레지스터는 늘 쓴다. 다음 시각을 정하는지(b)는 시간을 재는 시험이 본다 */
	case HAL_PC_US_PERIOD: u->per = o[i].a; ur_add(u, "P"); break;
	case HAL_PC_US_DRIVE: u->drive = o[i].a; ur_drive(u); break;
	case HAL_PC_US_SENSE: u->sense = (uint8_t)o[i].a; snprintf(t, sizeof t, "S%02X", o[i].a); ur_add(u, t); break;
	case HAL_PC_US_CAPTURE: u->tie = o[i].a ? 0xFF : 0; ur_add(u, o[i].a ? "C1" : "C0"); if (o[i].a) memset(u->edge, 2, 8); break;
	case HAL_PC_US_EDGE: u->edge[o[i].a & 7] = o[i].b == HAL_US_EDGE_NONE ? 0 : o[i].b == HAL_US_EDGE_FALL ? 2 : 3; break;
	}
}
static int ur_cmp(const char *ctx, const us_regs *o, const us_regs *c)
{
	if (o->drive == c->drive && o->per == c->per && o->sense == c->sense && o->tie == c->tie && !memcmp(o->edge, c->edge, 8) && !strcmp(o->seq, c->seq)) return 0;
	printf("  [%s] HAL: 원본 구동 %04X 주기 %04X 듣기 %02X TIE %02X 에지", ctx, o->drive, o->per, o->sense, o->tie);
	for (int i = 0; i < 8; i++) printf(" %d", o->edge[i]);
	printf(" 차례 %s\n        C 구동 %04X 주기 %04X 듣기 %02X TIE %02X 에지", o->seq, c->drive, c->per, c->sense, c->tie);
	for (int i = 0; i < 8; i++) printf(" %d", c->edge[i]);
	printf(" 차례 %s\n", c->seq);
	return 1;
}
static void isr_ports(void)
{
	emu_us_enable(e, false);
	emu_port_input(e, 0x240, 0xFF, (uint8_t)rnd());
	emu_port_input(e, 1, 0xFF, (uint8_t)rnd());
	static const uint8_t dd[] = { 0xFF, 0xF6, 0x9F, 0x6F, 0x00 };
	emu_write_global(e, 3, dd[rnd() % 5]); emu_write_global(e, 1, (uint8_t)rnd());
	emu_write_global(e, 0x242, 0); emu_write_global(e, 2, 0xFF); emu_write_global(e, 0x24A, 0xFF);
	uint8_t a = (uint8_t)(rnd() % 3 ? 0 : rnd()), t = (uint8_t)(rnd() % 3 ? 0 : rnd());
	emu_write_global(e, 0, a); emu_write_global(e, 0x248, t);
	emu_write_global(e, 0x4C, rnd() % 2 ? 0xFF : 0); emu_write_global(e, 0x4A, (uint8_t)(0xAA | (rnd() & 0x55))); emu_write_global(e, 0x4B, (uint8_t)(0xAA | (rnd() & 0x55)));   /* 캡처가 오는 채널은 하강(2)이나 양쪽(3)뿐이다. 원본은 그 비트만 켜고 끈다 */
	emu_write_global(e, 8, (uint8_t)(emu_read_global(e, 8) | 1));      /* PE0 = XIRQ 핀이 풀려 있다 */
	us_out = (uint16_t)(t << 8 | a);
}
/* 한 번. ch < 0 이면 XIRQ, 아니면 ECT 채널 */
static int isr_one(const char *ctx, int ch, uint16_t tc)
{
	us_regs o, c;
	uint16_t lines = 0xFFFF;
	int nl, bad = 0;
	uint16_t at = 0xC000;
	if (ch >= 0) {
		const uint8_t *v = pf + 0x5C000 + (0xFFEE - 2 * ch - 0xC000);
		at = (uint16_t)(v[0] << 8 | v[1]);
		emu_write_global(e, 0x50 + 2u * ch, (uint8_t)(tc >> 8)); emu_write_global(e, 0x51 + 2u * ch, (uint8_t)tc);
	}
	ur_load(&o); c = o;
	stubs_reset();
	c_from_emu();
	int r = isr_call(at);
	if (r != EMU_CALL_RETURNED) { printf("  [%s] 원본 실행 실패 %d\n", ctx, r); return 1; }
	ur_orig(&o, &lines, &nl);
	char seq[64];
	memcpy(seq, o.seq, sizeof seq);
	ur_load(&o);
	memcpy(o.seq, seq, sizeof seq);
	if (((uint16_t)(emu_port_output(e, 0x31E) << 8 | emu_port_output(e, 0x31F))) != (uint16_t)(o.per - 1) && ch < 0) { printf("  [%s] 듀티가 주기 - 1 이 아님\n", ctx); bad++; }
	bad += after_ocall(ctx);
	hal_pc_us_lines_set(lines);
	hal_pc_us_log_clear();
	us_far_n = 0;
	if (ch < 0) us_timer_isr(); else us_capture_isr((uint8_t)ch, tc);
	if (us_far_n) { size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); return -1; }
	ur_c(&c);
	return (bad + ur_cmp(ctx, &o, &c) + l_cmp(ctx)) != 0;
}
static void test_us_isr(void)
{
	emu_t *keep;
	char ctx[64];
	int bad = 0, far = 0, step[8] = { 0 }, cmd = 0, chk = 0, edges[10] = { 0 };
	id_begin(&keep);
	for (int k = 0; k < 12000 && bad < 6; k++) {
		if (k % 500 == 0) snap_load(&ids[k / 500 % 3]);
		memset(&uc, 0, sizeof uc);
		u_base(k);
		int s = (int)(rnd() % 14);
		sw(0x3572, 0x6B28); sw(0x3574, 0x6AA8);
		sb(T_STEP, (uint8_t)(s < 6 ? 1 : s < 11 ? s - 4 : rnd() % 9));
		if (rnd() % 6 == 0) { sw(0x359A, (uint16_t)(REC(0) + rnd() % 72)); if (rnd() % 8) sb(T_STEP, (uint8_t)(rnd() % 4 ? 0x84 + rnd() % 0x48 : 0x7F + rnd() % 5)); if (ub(T_STEP) == 0xCB) sb(0x3580, 2); }
		if (ub(T_STEP) != 0xCB || rnd() % 2) sb(0x3580, (uint8_t)(rnd() % 3));
		if (rnd() % 4) sb(M_SEL, 3);
		sb(0x3581, 0x51);
		uint8_t t = (uint8_t)(rnd() % 3);
		sb(T_SLOT, t); sw(0x357E, REC(t)); sw(0x3578, (uint16_t)(REC(t) + 7));
		sw(0x357A, rnd() % 12 ? PAT(rnd() % 7) : 0);
		if (rnd() % 3) sb(REC(t), (uint8_t)(0xC0 | rnd() % 7));
		if (ub(T_STEP) > 1 && uw(0x357A) == 0) sw(0x357A, PAT(0));         /* 단계 2 부터는 고른 패턴이 있다 */
		for (int i = 0; i < 3; i++) if (rnd() % 10) { sb((uint16_t)(REC(i) + 1), (uint8_t)(rnd() % 40)); sb((uint16_t)(REC(i) + 2), (uint8_t)(8 + rnd() % 72)); }
		static const uint16_t dl[] = { 0xF0FF, 0x300F, 0xC0F0, 0xF93F, 0xFFFF };
		sw(T_DRIVE, (uint16_t)(rnd() % 4 ? dl[rnd() % 5] : rnd())); sw(T_SENSE, (uint16_t)(rnd() % 4 ? dl[rnd() % 5] : rnd()));
		sb(T_GAP, (uint8_t)(rnd() % 8 ? 8 + rnd() % 72 : rnd())); sb(T_WIN, (uint8_t)(rnd() % 6 ? 1 + rnd() % 30 : 0)); sb(T_PAT, (uint8_t)(rnd() % 7)); sb(0x3577, (uint8_t)rnd());
		sw(0x356E, (uint16_t)rnd()); sw(0x3570, (uint16_t)rnd()); sw(T_T0, (uint16_t)rnd()); sw(T_OUT, (uint16_t)rnd());
		sw(T_LIMIT, (uint16_t)(rnd() % 4 ? 0x3300 : (ub(T_GAP) << 8) - 0x14)); sb(T_W, (uint8_t)rnd()); sw(T_D, (uint16_t)rnd());
		if (rnd() % 8 == 0 && uw(0x357A)) { static const uint8_t at[] = { 9, 0xA, 0xD, 0xE }; sb((uint16_t)(uw(0x357A) + at[rnd() % 4]), (uint8_t)(0x1F + rnd() % 3)); }
		if (rnd() % 40 == 0) { sw(rnd() % 2 ? 0x3572 : 0x3574, 0); sb(uw(0x357E), (uint8_t)(rnd() % 8)); }   /* 표 주소가 없음: BGND */
		else if (rnd() % 40 == 0) { sb(T_SLOT, (uint8_t)(3 + rnd() % 2)); bclr(uw(0x357E), 0x40); }
		isr_ports();
		int ch = k & 1 ? (int)(rnd() % 8) : -1;
		uint16_t tc = 0;
		if (ch >= 0) {
			uint16_t p = (uint16_t)(uw(0x3578) + 8 * ch), w = (uint16_t)(rnd() % 3 ? rnd() % 0x1400 : rnd() % 0x3500);
			if (rnd() % 12 == 0) w = (uint16_t)(rnd() % 0x18);
			if (rnd() % 8 == 0) { const uint16_t at[] = { uw(T_LIMIT), 0x15 + 0xC80, 0x15 + 0x3340 }; w = (uint16_t)(at[rnd() % 3] + rnd() % 3 - 1); }
			sb((uint16_t)(p + 7), (uint8_t)(rnd() % 10 ? rnd() % 9 : rnd()));
			tc = (uint16_t)(uw(T_T0) + w);
			if (rnd() % 2) { sw((uint16_t)(p + 3), (uint16_t)(w - 0x15 - rnd() % 0x900)); sw((uint16_t)(p + 5), (uint16_t)(w - 0x15 - rnd() % 0x900)); sw((uint16_t)(p + 4), (uint16_t)(w - 0x15 - rnd() % 0x900)); }
			if (ub(0x359A)) { if (rnd() % 4) sw(0x359A, 0); }
			edges[ub((uint16_t)(p + 7)) > 8 ? 9 : ub((uint16_t)(p + 7))]++;
		} else if (uw(0x359A)) cmd++;
		else { step[ub(T_STEP) < 7 ? ub(T_STEP) : 7]++; chk += ub(T_STEP) == 1 && (ub(uw(0x357E)) & 0x40) && (ub(M_READY) & 1); }
		u_to_emu();
		snprintf(ctx, sizeof ctx, "%s%d #%d 단계 %02X 명령 %04X", ch < 0 ? "XIRQ " : "ECT", ch, k, ub(T_STEP), uw(0x359A));
		int r = isr_one(ctx, ch, tc);
		if (r < 0) far++; else bad += r;
	}
	printf("구동 인터럽트: 단계마다"); for (int i = 0; i < 8; i++) printf(" %d", step[i]);
	printf(" (선 검사 %d), 명령 %d | 캡처: 에지 수마다", chk, cmd); for (int i = 0; i < 10; i++) printf(" %d", edges[i]);
	printf(" | 뺌 %d\n", far);
	hal_pc_reset();
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	for (int i = 1; i < 7; i++) TEST_ASSERT_TRUE(step[i] > 100);
	for (int i = 0; i < 9; i++) TEST_ASSERT_TRUE(edges[i] > 100);
	TEST_ASSERT_TRUE(far < 600 && cmd > 300 && chk > 300);
}
