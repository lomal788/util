/* hal_pc: 가상 시간, 입력 주입, 출력 기록 */
#include <string.h>

#include "hal_pc.h"
#include "hal_rom_img.h"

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
static void (*us_timer)(void);
static void (*us_cap)(uint8_t ch, uint16_t tcnt);
static uint16_t us_lines;
static hal_pc_us_op us_log[HAL_PC_US_LOG];
static uint32_t us_log_n;
static uint8_t ain[HAL_AIN_COUNT];
static bool din[HAL_IN_COUNT];
static bool dout[HAL_OUT_COUNT];
static hal_pc_snd_op snd_log[HAL_PC_SND_LOG];
static uint32_t snd_log_n;
static uint8_t nv[HAL_NV_SIZE];
static uint32_t nv_writes;
static hal_pc_nv_op nv_log[HAL_PC_NV_LOG];
static uint32_t nv_log_n;
static hal_nv_state nv_state;
static uint32_t nv_fail;      /* 0 아니면 이만큼 뒤의 명령이 오류로 끝난다 */
static uint32_t wdt_kick;

static uint8_t rom_tab_buf[HAL_ROM_TAB];
static const uint8_t *rom_tab;
static uint16_t rom_tab_n;
static hal_pc_rom_fn rom_read;
static const uint8_t *rom_img;

static bool rom_read_zero(uint8_t page, uint16_t addr, void *buf, uint16_t len) { (void)page; (void)addr; memset(buf, 0, len); return true; }
static bool rom_read_img(uint8_t page, uint16_t addr, void *buf, uint16_t len) { memcpy(buf, rom_img + page * HAL_ROM_PAGE + addr, len); return true; }
void hal_pc_rom_set(const uint8_t *tab, uint16_t n, hal_pc_rom_fn read) { rom_tab = tab; rom_tab_n = n; rom_read = read; }
static void rom_zero(void)
{
	hal_rom_tab(rom_tab_buf, 300u * 1024u, true, 0);
	hal_pc_rom_set(rom_tab_buf, sizeof rom_tab_buf, rom_read_zero);
}
void hal_pc_rom_image(const uint8_t *img, uint32_t file_len)
{
	uint8_t want = 0;
	uint32_t len = file_len - HAL_ROM_TAIL;
	bool ok = hal_rom_tail(img + len, len, &want);
	rom_img = img;
	hal_rom_tab(rom_tab_buf, len, ok, want);
	hal_pc_rom_set(rom_tab_buf, sizeof rom_tab_buf, rom_read_img);
}
uint8_t hal_rom_table(uint16_t off) { return off < rom_tab_n ? rom_tab[off] : 0; }
bool hal_rom_read(uint8_t page, uint16_t addr, void *buf, uint16_t len) { return rom_read && rom_read(page, addr, buf, len); }

void hal_pc_reset(void)
{
	now_us = 0;
	rx_head = rx_n = tx_head = tx_n = 0;
	rx_overrun = tx_overrun = 0;
	can_state = HAL_CAN_ACTIVE;
	us_timer = NULL;
	us_cap = NULL;
	us_lines = 0xFFFF;
	us_log_n = 0;
	memset(ain, 0x7D, sizeof ain);
	memset(din, 0, sizeof din);
	memset(dout, 0, sizeof dout);
	snd_log_n = 0;
	ain[HAL_AIN_SND] = 0x28;                 /* 부저 되읽기 정상 */
	memset(nv, 0xFF, sizeof nv);
	nv_writes = 0;
	nv_log_n = 0;
	nv_state = HAL_NV_OK;
	nv_fail = 0;
	wdt_kick = 0;
	rom_zero();
}

bool hal_init(void) { return true; }

void hal_pc_advance_us(uint32_t us) { now_us += us; }
uint32_t hal_tick_ms(void) { return (uint32_t)(now_us / 1000u); }
uint32_t hal_time_us(void) { return (uint32_t)now_us; }

/* ---------------------------------------------------------------- CAN */

/* 프레임은 구조체째 복사하므로 ext·rtr·dlc·data 가 그대로 넘어간다. 받은 시각(tcnt)은 시험이 준 값, 0 이면 넣은 때 */
bool hal_pc_can_inject(const hal_can_frame *f)
{
	if (rx_n == HAL_PC_CAN_QUEUE) { rx_overrun++; return false; }
	hal_can_frame *q = &rxq[(rx_head + rx_n++) % HAL_PC_CAN_QUEUE];
	*q = *f;
	if (!q->tcnt) q->tcnt = (uint16_t)(now_us / 2u);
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

static void us_rec(hal_pc_us_kind k, uint16_t a, uint16_t b)
{
	if (us_log_n < HAL_PC_US_LOG) us_log[us_log_n] = (hal_pc_us_op){ k, a, b };
	us_log_n++;
}

void hal_us_start(void (*timer)(void), void (*capture)(uint8_t ch, uint16_t tcnt), uint16_t first)
{
	bool idle = us_timer == NULL;
	us_timer = timer;
	us_cap = capture;
	us_rec(HAL_PC_US_START, first, idle);
}
void hal_us_period(uint16_t n) { us_rec(HAL_PC_US_PERIOD, n, 0); }
void hal_us_drive(uint16_t out) { us_rec(HAL_PC_US_DRIVE, out, 0); }
void hal_us_sense(uint8_t v) { us_rec(HAL_PC_US_SENSE, v, 0); }
uint16_t hal_us_lines(void) { return us_lines; }
void hal_us_capture(bool on) { us_rec(HAL_PC_US_CAPTURE, on, 0); }
void hal_us_edge(uint8_t ch, hal_us_edge_t m) { us_rec(HAL_PC_US_EDGE, ch, (uint16_t)m); }

void hal_pc_us_lines_set(uint16_t v) { us_lines = v; }
void hal_pc_us_timer(void) { if (us_timer) us_timer(); }
void hal_pc_us_edge(uint8_t ch, uint16_t tcnt) { if (us_cap) us_cap(ch, tcnt); }
const hal_pc_us_op *hal_pc_us_log(uint32_t *n) { *n = us_log_n; return us_log; }
void hal_pc_us_log_clear(void) { us_log_n = 0; }

/* ---------------------------------------------------------------- 아날로그 입력 */

void hal_pc_ain_set(hal_ain_ch ch, uint8_t code) { if (ch < HAL_AIN_COUNT) ain[ch] = code; }
uint8_t hal_ain(hal_ain_ch ch) { return ch < HAL_AIN_COUNT ? ain[ch] : 0; }

/* ---------------------------------------------------------------- 디지털 입출력 */

void hal_pc_din_set(hal_input in, bool v) { if (in < HAL_IN_COUNT) din[in] = v; }
bool hal_din(hal_input in) { return in < HAL_IN_COUNT && din[in]; }
void hal_dout(hal_output out, bool on) { if (out < HAL_OUT_COUNT) dout[out] = on; }
bool hal_pc_dout_get(hal_output out) { return out < HAL_OUT_COUNT && dout[out]; }

/* ---------------------------------------------------------------- 부저 */

static void snd_rec(hal_pc_snd_kind k, uint8_t v)
{
	if (snd_log_n < HAL_PC_SND_LOG) snd_log[snd_log_n] = (hal_pc_snd_op){ k, v };
	snd_log_n++;
}
void hal_snd_init(void) { snd_rec(HAL_PC_SND_INIT, 0); }
void hal_snd_pitch(uint8_t n) { snd_rec(HAL_PC_SND_PITCH, n); }
void hal_snd_out(uint8_t v) { snd_rec(HAL_PC_SND_OUT, v); }
const hal_pc_snd_op *hal_pc_snd_log(uint32_t *n) { *n = snd_log_n; return snd_log; }
void hal_pc_snd_log_clear(void) { snd_log_n = 0; }

/* ---------------------------------------------------------------- 비휘발
 *
 * 원본 D-Flash 처럼: 쓰기는 AND, 지우기는 256바이트 섹터. 명령은 그 자리에서 끝난다(에뮬레이터 Flash 모델과 같다). */

/* BUSY(시험이 넣은 것)면 명령을 받지 않고 그대로 둔다: 원본도 CCIF = 0 이면 명령이 시작되지 않는다 */
bool hal_nv_init(void) { return true; }
void hal_nv_eee_off(void) { if (nv_state != HAL_NV_BUSY) nv_state = HAL_NV_OK; }

bool hal_nv_read(uint16_t addr, void *buf, uint16_t len)
{
	if ((uint32_t)addr + len > HAL_NV_SIZE) return false;
	memcpy(buf, nv + addr, len);
	return true;
}

static void nv_rec(uint8_t cmd, uint16_t addr, const uint8_t *d, uint8_t len)
{
	if (nv_log_n < HAL_PC_NV_LOG) {
		hal_pc_nv_op *o = &nv_log[nv_log_n];
		memset(o, 0, sizeof *o);
		o->cmd = cmd;
		o->addr = addr;
		o->len = len;
		if (d) memcpy(o->data, d, len);
	}
	nv_log_n++;
}

bool hal_nv_write(uint16_t addr, const void *buf, uint16_t len)
{
	const uint8_t *d = buf;
	if (nv_state == HAL_NV_BUSY) return false;
	if ((addr & 1) || (len & 1) || len == 0 || len > 8 || (uint32_t)addr + len > HAL_NV_SIZE) { nv_state = HAL_NV_ERR; return false; }
	for (uint16_t i = 0; i < len; i++) nv[addr + i] &= d[i];
	nv_rec(0x11, addr, d, (uint8_t)len);
	nv_writes++;
	nv_state = nv_fail && --nv_fail == 0 ? HAL_NV_ERR : HAL_NV_OK;
	return true;
}

bool hal_nv_erase(uint16_t addr)
{
	if (nv_state == HAL_NV_BUSY) return false;
	if (addr >= HAL_NV_SIZE) { nv_state = HAL_NV_ERR; return false; }
	addr &= (uint16_t)~(HAL_NV_SECTOR - 1u);
	memset(nv + addr, 0xFF, HAL_NV_SECTOR);
	nv_rec(0x12, addr, NULL, 0);
	nv_state = nv_fail && --nv_fail == 0 ? HAL_NV_ERR : HAL_NV_OK;
	return true;
}

hal_nv_state hal_nv_poll(void) { return nv_state; }
void hal_nv_ecc_clear(uint8_t mask) { (void)mask; }
uint8_t hal_nv_ecc(void) { return 0; }

uint8_t *hal_pc_nv_image(void) { return nv; }
uint32_t hal_pc_nv_write_count(void) { return nv_writes; }
void hal_pc_nv_set_state(hal_nv_state s) { nv_state = s; }
void hal_pc_nv_fail_after(uint32_t k) { nv_fail = k; }
const hal_pc_nv_op *hal_pc_nv_log(uint32_t *n) { *n = nv_log_n; return nv_log; }
void hal_pc_nv_log_clear(void) { nv_log_n = 0; }

/* ---------------------------------------------------------------- 워치독 */

void hal_wdt_kick(void) { wdt_kick = hal_tick_ms(); }
uint32_t hal_pc_wdt_last_kick_ms(void) { return wdt_kick; }
