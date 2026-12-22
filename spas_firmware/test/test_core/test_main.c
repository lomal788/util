/* spas_core 골격·hal_pc 시험 (pio test -e native, gcc 필요)
 * CAN 수신·송신은 원본과 비교하는 test/test_vs_emu 에 있다 (can_drv·can_net·can_comm). */
#include <unity.h>

#include "can_comm.h"
#include "hal_pc.h"
#include "sched.h"
#include "spas.h"

void setUp(void) { hal_pc_reset(); }
void tearDown(void) {}

static int runs;
static void count_task(uint32_t now) { (void)now; runs++; }

static void test_sched_period(void)
{
	static const sched_task t[] = { { count_task, 10, 0 } };
	runs = 0;
	sched_init(t, 1);
	for (uint32_t ms = 0; ms < 100; ms++) sched_run(ms);
	TEST_ASSERT_EQUAL_INT(10, runs);
}

/* 통신 감시가 동작(3)이 되기 전에 버스 오프가 나도 복구된다 (원본 MSCAN 은 BORM=0 자동 복구) */
static void test_bus_off_recovery(void)
{
	spas_init();
	hal_pc_can_set_state(HAL_CAN_BUS_OFF);
	for (uint32_t ms = 0; ms < 20; ms++) spas_tick(ms);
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

static void test_us_multi_echo(void)
{
	hal_us_echo in = { .count = 3, .p = { { 1000, 200 }, { 2500, 120 }, { 9000, 0 } } }, out;
	hal_pc_us_set(7, &in);
	TEST_ASSERT_FALSE(hal_us_result(7, &out));              /* trigger 전에는 결과 없음 */
	hal_us_trigger(7);
	TEST_ASSERT_TRUE(hal_us_result(7, &out));
	TEST_ASSERT_EQUAL_UINT8(3, out.count);
	TEST_ASSERT_EQUAL_UINT16(2500, out.p[1].start_us);
	TEST_ASSERT_EQUAL_UINT16(120, out.p[1].width_us);
	TEST_ASSERT_EQUAL_UINT16(0, out.p[2].width_us);
	TEST_ASSERT_FALSE(hal_us_result(7, &out));              /* 한 번 읽으면 다음 trigger 까지 없음 */
	TEST_ASSERT_FALSE(hal_us_result(HAL_US_SENSORS, &out)); /* 범위 밖 */
	TEST_ASSERT_EQUAL_UINT32(1, hal_pc_us_trigger_count(7));
}

int main(void)
{
	UNITY_BEGIN();
	RUN_TEST(test_sched_period);
	RUN_TEST(test_bus_off_recovery);
	RUN_TEST(test_nv_roundtrip);
	RUN_TEST(test_inputs);
	RUN_TEST(test_us_multi_echo);
	return UNITY_END();
}
