/* hal_pc: 가상 시간, 입력 주입, 출력 기록 */
#include <string.h>

#include "hal_pc.h"

typedef struct {
	hal_can_frame f;
	uint32_t tick;
} tx_rec;

static uint64_t now_us;
static hal_can_frame rxq[HAL_PC_CAN_QUEUE];
static size_t rx_head, rx_n;
static tx_rec txq[HAL_PC_CAN_QUEUE];
static size_t tx_head, tx_n;
static uint32_t rx_overrun, tx_overrun;
static hal_can_state can_state;
static hal_us_echo us_next[HAL_US_SENSORS];
static bool us_ready[HAL_US_SENSORS];
static uint32_t us_count[HAL_US_SENSORS];
static uint8_t ain[HAL_AIN_COUNT];
static bool din[HAL_IN_COUNT];
static bool dout[HAL_OUT_COUNT];
static uint8_t nv[HAL_NV_SIZE];
static uint32_t nv_writes;
static uint32_t wdt_kick;

void hal_pc_reset(void)
{
	now_us = 0;
	rx_head = rx_n = tx_head = tx_n = 0;
	rx_overrun = tx_overrun = 0;
	can_state = HAL_CAN_ACTIVE;
	memset(us_next, 0, sizeof us_next);
	memset(us_ready, 0, sizeof us_ready);
	memset(us_count, 0, sizeof us_count);
	memset(ain, 0x7D, sizeof ain);
	memset(din, 0, sizeof din);
	memset(dout, 0, sizeof dout);
	memset(nv, 0xFF, sizeof nv);
	nv_writes = 0;
	wdt_kick = 0;
}

bool hal_init(void) { return true; }

void hal_pc_advance_us(uint32_t us) { now_us += us; }
uint32_t hal_tick_ms(void) { return (uint32_t)(now_us / 1000u); }
uint32_t hal_time_us(void) { return (uint32_t)now_us; }

/* ---------------------------------------------------------------- CAN */

/* 프레임은 구조체째 복사하므로 ext·rtr·dlc·data 가 그대로 넘어간다 */
bool hal_pc_can_inject(const hal_can_frame *f)
{
	if (rx_n == HAL_PC_CAN_QUEUE) { rx_overrun++; return false; }
	rxq[(rx_head + rx_n++) % HAL_PC_CAN_QUEUE] = *f;
	return true;
}

bool hal_can_recv(hal_can_frame *f)
{
	if (rx_n == 0) return false;
	*f = rxq[rx_head];
	rx_head = (rx_head + 1) % HAL_PC_CAN_QUEUE;
	rx_n--;
	return true;
}

bool hal_can_send(const hal_can_frame *f)
{
	if (can_state == HAL_CAN_BUS_OFF || can_state == HAL_CAN_STOPPED) return false;
	if (tx_n == HAL_PC_CAN_QUEUE) { tx_overrun++; return false; }
	tx_rec *r = &txq[(tx_head + tx_n++) % HAL_PC_CAN_QUEUE];
	r->f = *f;
	r->tick = hal_tick_ms();
	return true;
}

bool hal_pc_can_take_tx(hal_can_frame *f, uint32_t *tick_ms)
{
	if (tx_n == 0) return false;
	if (f) *f = txq[tx_head].f;
	if (tick_ms) *tick_ms = txq[tx_head].tick;
	tx_head = (tx_head + 1) % HAL_PC_CAN_QUEUE;
	tx_n--;
	return true;
}

size_t hal_pc_can_tx_count(void) { return tx_n; }
void hal_pc_can_set_state(hal_can_state s) { can_state = s; }

hal_can_state hal_can_status(hal_can_status_t *st)
{
	if (st) {
		memset(st, 0, sizeof *st);
		st->state = can_state;
		st->tx_pending = 0; /* 가상 버스: 송신은 즉시 끝난다 */
		st->rx_pending = (uint32_t)rx_n;
		st->rx_overrun = rx_overrun;
	}
	return can_state;
}

void hal_can_recover(void)
{
	if (can_state == HAL_CAN_BUS_OFF) can_state = HAL_CAN_ACTIVE;
}

/* ---------------------------------------------------------------- 초음파 */

void hal_pc_us_set(uint8_t sensor, const hal_us_echo *echo)
{
	if (sensor >= HAL_US_SENSORS) return;
	us_next[sensor] = *echo;
}

uint32_t hal_pc_us_trigger_count(uint8_t sensor) { return sensor < HAL_US_SENSORS ? us_count[sensor] : 0; }

void hal_us_trigger(uint8_t sensor)
{
	if (sensor >= HAL_US_SENSORS) return;
	us_count[sensor]++;
	us_ready[sensor] = true;
}

bool hal_us_result(uint8_t sensor, hal_us_echo *out)
{
	if (sensor >= HAL_US_SENSORS || !us_ready[sensor]) return false;
	us_ready[sensor] = false;
	*out = us_next[sensor];
	return true;
}

/* ---------------------------------------------------------------- 아날로그 입력 */

void hal_pc_ain_set(hal_ain_ch ch, uint8_t code) { if (ch < HAL_AIN_COUNT) ain[ch] = code; }
uint8_t hal_ain(hal_ain_ch ch) { return ch < HAL_AIN_COUNT ? ain[ch] : 0; }

/* ---------------------------------------------------------------- 디지털 입출력 */

void hal_pc_din_set(hal_input in, bool v) { if (in < HAL_IN_COUNT) din[in] = v; }
bool hal_din(hal_input in) { return in < HAL_IN_COUNT && din[in]; }
void hal_dout(hal_output out, bool on) { if (out < HAL_OUT_COUNT) dout[out] = on; }
bool hal_pc_dout_get(hal_output out) { return out < HAL_OUT_COUNT && dout[out]; }

/* ---------------------------------------------------------------- 비휘발 */

bool hal_nv_read(uint16_t addr, void *buf, uint16_t len)
{
	if ((uint32_t)addr + len > HAL_NV_SIZE) return false;
	memcpy(buf, nv + addr, len);
	return true;
}

bool hal_nv_write(uint16_t addr, const void *buf, uint16_t len)
{
	if ((uint32_t)addr + len > HAL_NV_SIZE) return false;
	memcpy(nv + addr, buf, len);
	nv_writes++;
	return true;
}

uint8_t *hal_pc_nv_image(void) { return nv; }
uint32_t hal_pc_nv_write_count(void) { return nv_writes; }

/* ---------------------------------------------------------------- 워치독 */

void hal_wdt_kick(void) { wdt_kick = hal_tick_ms(); }
uint32_t hal_pc_wdt_last_kick_ms(void) { return wdt_kick; }
