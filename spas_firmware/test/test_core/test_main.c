/* spas_core 골격·hal_pc 시험 (pio test -e native, gcc 필요)
 * CAN 수신·송신은 원본과 비교하는 test/test_vs_emu 에 있다 (can_drv·can_net·can_comm). */
#include <unity.h>

#include "can_comm.h"
#include "hal_pc.h"
#include "hal_rx_time.h"
#include "hal_rom_img.h"
#include "rom_check.h"
#include "sched.h"
#include "spas.h"

void setUp(void) { hal_pc_reset(); }
void tearDown(void) {}

static int runs[SCHED_SLOTS + 1];
#define R(i) static void run##i(void) { runs[i]++; } static const sched_call l##i[] = { { run##i, 0 }, { 0, 0 } };
R(0) R(1) R(2) R(3) R(4) R(5) R(6) R(7) R(8) R(9) R(10) R(11) R(12) R(13) R(14) R(15) R(16) R(17) R(18) R(19) R(20)
static const sched_call *const run_table[] = { l0, l1, l2, l3, l4, l5, l6, l7, l8, l9, l10, l11, l12, l13, l14, l15, l16, l17, l18, l19, l20 };

/* 1 초 = 200 틱: 앞 슬롯 50번씩, 4–7 은 처음 한 번 + 4틱마다, 8–11 은 10틱마다, 12–15 는 20틱마다 */
/* CAN 수신 인터럽트 시각과 프레임의 짝 (hal_rx_time.h) */
static void rp(const uint16_t *t, unsigned n, unsigned k, int tx, uint16_t from, const uint16_t *want)
{
	uint16_t o[8] = { 0 };
	hal_rx_pair(t, n, k, tx, from, 9999, o);
	for (unsigned i = 0; i < k; i++) TEST_ASSERT_EQUAL_UINT16(want[i], o[i]);
}
static void test_rx_pair(void)
{
	static const uint16_t a[] = { 100, 220, 340, 460 }, w[] = { 65500, 20, 140 };
	rp(a, 4, 4, 0, 0, a);                                       /* 쌓인 프레임 넷: 차례대로 */
	rp(a, 4, 4, 1, 150, a);                                     /* 송신 완료를 지난번에 이미 셌다 */
	rp(a, 4, 3, 1, 150, (const uint16_t[]){ 100, 340, 460 });   /* 가운데 220 이 송신 완료 */
	rp(a, 4, 3, 1, 50, a + 1);                                  /* 맨 앞이 송신 완료 */
	rp(a, 4, 3, 1, 450, a);                                     /* 맨 뒤가 송신 완료 */
	rp(a, 4, 2, 0, 0, a + 2);                                   /* 오류 인터럽트가 섞였다: 뒤의 둘 */
	rp(a, 4, 2, 1, 150, a + 2);
	rp(a, 2, 4, 0, 0, (const uint16_t[]){ 100, 220, 220, 220 });/* 한 인터럽트에 여럿 */
	rp(a, 1, 1, 1, 50, a);
	rp(a, 0, 2, 0, 0, (const uint16_t[]){ 9999, 9999 });
	rp(w, 3, 2, 1, 65530, (const uint16_t[]){ 65500, 140 });    /* 시각이 16비트를 넘을 때 */
	rp(w, 3, 3, 0, 0, w);
	rp(a, 3, 0, 1, 0, a);
}

static void test_sched_period(void)
{
	hal_pc_advance_ms(77);          /* 켠 때의 TCNT 가 0 이 아니다: sched_start 가 읽는다 */
	spas_start();
	sched_table = run_table;
	for (uint32_t ms = 0; ms < 1000; ms++) { spas_tick(ms); hal_pc_advance_ms(1); }
	TEST_ASSERT_EQUAL_INT(200, runs[SCHED_COMMON]);
	for (int i = 0; i < 4; i++) TEST_ASSERT_EQUAL_INT(50, runs[i]);
	for (int i = 4; i < 8; i++) TEST_ASSERT_EQUAL_INT(51, runs[i]);
	for (int i = 8; i < 12; i++) TEST_ASSERT_EQUAL_INT(21, runs[i]);
	for (int i = 12; i < 16; i++) TEST_ASSERT_EQUAL_INT(11, runs[i]);
	for (int i = 16; i < 20; i++) TEST_ASSERT_INT_WITHIN(1, 3750, runs[i]);   /* 1 ms 에 쉬는 슬롯 15번 */
	/* 23 ms 늦게 부르면 밀린 틱을 다 따라잡는다 */
	hal_pc_advance_ms(23);
	int n = runs[SCHED_COMMON];
	spas_tick(0);
	TEST_ASSERT_INT_WITHIN(1, 5, runs[SCHED_COMMON] - n);
	sched_table = sched_slots;
}

/* 통신 감시가 동작(3)이 되기 전에 버스 오프가 나도 복구된다 (원본 MSCAN 은 BORM=0 자동 복구) */
static void test_bus_off_recovery(void)
{
	spas_start();
	hal_pc_can_set_state(HAL_CAN_BUS_OFF);
	for (uint32_t ms = 0; ms < 20; ms++) { spas_tick(ms); hal_pc_advance_ms(1); }
	TEST_ASSERT_EQUAL_INT(HAL_CAN_ACTIVE, hal_can_status(NULL));
	TEST_ASSERT_EQUAL_UINT8(3, can_comm_get_state());
}

static void test_nv_roundtrip(void)
{
	uint8_t w[4] = { 0xA5, 0x96, 0x00, 0x11 }, r[4];
	TEST_ASSERT_TRUE(hal_nv_write(100, w, 4));
	TEST_ASSERT_TRUE(hal_nv_read(100, r, 4));
	TEST_ASSERT_EQUAL_UINT8_ARRAY(w, r, 4);
	TEST_ASSERT_FALSE(hal_nv_write(HAL_NV_SIZE - 2, w, 4));
	TEST_ASSERT_EQUAL_INT(HAL_NV_ERR, hal_nv_poll());
	uint8_t z[2] = { 0x0F, 0xFF };                          /* 쓰기는 1 → 0 만 */
	TEST_ASSERT_TRUE(hal_nv_write(100, z, 2));
	TEST_ASSERT_EQUAL_INT(HAL_NV_OK, hal_nv_poll());
	TEST_ASSERT_TRUE(hal_nv_read(100, r, 2));
	TEST_ASSERT_EQUAL_HEX8(0x05, r[0]);
	TEST_ASSERT_EQUAL_HEX8(0x96, r[1]);
	TEST_ASSERT_TRUE(hal_nv_erase(101));                    /* 섹터 0000–00FF */
	TEST_ASSERT_TRUE(hal_nv_read(102, r, 2));
	TEST_ASSERT_EQUAL_HEX8(0xFF, r[1]);
}

static void test_inputs(void)
{
	TEST_ASSERT_EQUAL_HEX8(0x7D, hal_ain(HAL_AIN_POWER));   /* 리셋 값: 측정이 도는 상태 */
	hal_pc_ain_set(HAL_AIN_POWER, 0);
	TEST_ASSERT_EQUAL_HEX8(0, hal_ain(HAL_AIN_POWER));
	TEST_ASSERT_EQUAL_HEX8(0, hal_ain(HAL_AIN_COUNT));      /* 범위 밖 */
	TEST_ASSERT_FALSE(hal_din(HAL_IN_PAS_SWITCH));
	hal_pc_din_set(HAL_IN_PAS_SWITCH, true);
	TEST_ASSERT_TRUE(hal_din(HAL_IN_PAS_SWITCH));
	TEST_ASSERT_FALSE(hal_din(HAL_IN_SPAS_SWITCH));
}

static unsigned us_t, us_c;
static void us_on_timer(void) { us_t++; hal_us_period(0x1400); }
static void us_on_edge(uint8_t ch, uint16_t tc) { us_c = (unsigned)ch << 16 | tc; hal_us_edge(ch, HAL_US_EDGE_BOTH); }
static void test_us_multi_echo(void)
{
	uint32_t n;
	hal_pc_us_timer();                                      /* hal_us_start 전에는 아무 일도 없다 */
	hal_pc_us_log(&n);
	TEST_ASSERT_EQUAL_UINT32(0, n);
	hal_us_start(us_on_timer, us_on_edge, 0x1400);
	hal_us_drive(0x8001);
	hal_pc_us_timer();
	hal_pc_us_edge(7, 0x1234);
	TEST_ASSERT_EQUAL_UINT(1, us_t);
	TEST_ASSERT_EQUAL_HEX32(0x71234, us_c);
	const hal_pc_us_op *o = hal_pc_us_log(&n);
	TEST_ASSERT_EQUAL_UINT32(4, n);
	TEST_ASSERT_EQUAL_INT(HAL_PC_US_START, o[0].kind);
	TEST_ASSERT_EQUAL_HEX16(0x1400, o[0].a);
	TEST_ASSERT_EQUAL_UINT16(1, o[0].b);                    /* 서 있던 타이머를 건다 */
	TEST_ASSERT_EQUAL_HEX16(0x8001, o[1].a);
	TEST_ASSERT_EQUAL_HEX16(0x1400, o[2].a);
	TEST_ASSERT_EQUAL_INT(HAL_PC_US_EDGE, o[3].kind);
	TEST_ASSERT_EQUAL_UINT16(HAL_US_EDGE_BOTH, o[3].b);
	hal_us_start(us_on_timer, us_on_edge, 0x1400);          /* 도는 중에 다시: 다음 시각을 바꾸지 않는다 */
	o = hal_pc_us_log(&n);
	TEST_ASSERT_EQUAL_UINT32(5, n);
	TEST_ASSERT_EQUAL_UINT16(0, o[4].b);
	TEST_ASSERT_EQUAL_HEX16(0xFFFF, hal_us_lines());
	hal_pc_us_lines_set(0xFFFE);
	TEST_ASSERT_EQUAL_HEX16(0xFFFE, hal_us_lines());
}

/* ESP32 앱 이미지 + 꼬리표를 원본 형식의 표로 바꿔 검사 (hal_rom_img.h, scripts/rom_sum.py) */
static uint8_t img[400000];
static int rom_turn(uint8_t *diff)
{
	uint8_t *s = &sched_ram[0x3559 - 0x354C];
	int k = 1;
	s[0] = s[1] = s[2] = 0;
	while (!rom_check_step()) if (++k > 5000) break;
	*diff = s[2];
	return k;
}
static void test_rom_image(void)
{
	static const uint32_t lens[] = { 16, 1024, 1040, 64512, 64528, 315680, 399984 };
	uint8_t d, tab[HAL_ROM_TAB], w = 0;
	for (unsigned i = 0; i < sizeof lens / sizeof lens[0]; i++) {
		uint32_t n = lens[i], r = n;
		int want = 0;
		uint8_t s = 0;
		for (uint32_t k = 0; k < n; k++) { r = r * 1103515245u + 12345u; img[k] = (uint8_t)(r >> 16); s = (uint8_t)((s << 1 | s >> 7) ^ img[k]); }
		uint8_t t[HAL_ROM_TAIL] = { 'S', 'P', 'A', 'S', (uint8_t)n, (uint8_t)(n >> 8), (uint8_t)(n >> 16), (uint8_t)(n >> 24), s, (uint8_t)~s };
		memcpy(img + n, t, sizeof t);
		for (uint32_t k = 0; k < n; k += HAL_ROM_PAGE) want += (int)((n - k < HAL_ROM_PAGE ? n - k : HAL_ROM_PAGE) + 1023u) / 1024;
		hal_pc_rom_image(img, n + HAL_ROM_TAIL);
		TEST_ASSERT_EQUAL_INT(want, rom_turn(&d));
		TEST_ASSERT_EQUAL_HEX8(0, d);
		const uint32_t at[] = { 0, n - 1, n / 2, n > HAL_ROM_PAGE ? HAL_ROM_PAGE : 1, n > HAL_ROM_PAGE ? HAL_ROM_PAGE - 1 : 2, n > 1024 ? 1023 : 3 };
		for (unsigned k = 0; k < 6; k++) {
			img[at[k]] ^= 0x20;
			TEST_ASSERT_EQUAL_INT(want, rom_turn(&d));
			TEST_ASSERT_TRUE(d != 0);
			img[at[k]] ^= 0x20;
		}
	}
	/* 꼬리표가 없거나 깨지면 첫 조각에서 고장으로 끝난다 */
	static const uint8_t bad[] = { 0, 4, 7, 8, 9 };
	for (unsigned k = 0; k < sizeof bad; k++) {
		img[399984 + bad[k]] ^= 1;
		hal_pc_rom_image(img, 399984 + HAL_ROM_TAIL);
		TEST_ASSERT_EQUAL_INT(1, rom_turn(&d));
		TEST_ASSERT_EQUAL_HEX8(1, d);
		img[399984 + bad[k]] ^= 1;
	}
	TEST_ASSERT_TRUE(hal_rom_tab(tab, 2u * 1024u * 1024u, true, w));          /* 앱 파티션 2 MB 까지 */
	TEST_ASSERT_FALSE(hal_rom_tab(tab, 37u * HAL_ROM_PAGE, true, w));
	TEST_ASSERT_EQUAL_HEX8(0xFF, tab[0]);
}

int main(void)
{
	UNITY_BEGIN();
	RUN_TEST(test_rx_pair);
	RUN_TEST(test_sched_period);
	RUN_TEST(test_bus_off_recovery);
	RUN_TEST(test_nv_roundtrip);
	RUN_TEST(test_inputs);
	RUN_TEST(test_us_multi_echo);
	RUN_TEST(test_rom_image);
	return UNITY_END();
}
