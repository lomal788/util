/* hal_esp32: ESP-IDF 위의 HAL 구현 (TWAI, esp_timer, 전용 Flash 파티션, 태스크 워치독)
 *
 * TWAI 설정은 E:/programming/python/TWAI_S3_LISEN-master 의 twai_base.cpp 를 참고했다
 * (500 kbit/s, ESP_INTR_FLAG_IRAM, 모두 받는 필터).
 * 초음파는 gptimer(단계 인터럽트)와 GPIO 에지 인터럽트로 둔다. 핀은 임시이고 보드에서 확인하지 않았다.
 * 디지털 출력은 원본 입출력 분석 뒤 구현한다. 지금은 아무 일도 하지 않는다.
 */
#include <string.h>

#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "driver/ledc.h"
#include "driver/twai.h"
#include "esp_intr_alloc.h"
#include "soc/twai_periph.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_image_format.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"

#include "hal.h"
#include "hal_esp32_config.h"
#include "hal_rx_time.h"
#include "hal_rom_img.h"

static const char *TAG = "hal";

static uint32_t rx_overrun_seen;
static uint32_t bus_off_count;
static bool can_ok;
static bool recovering;

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t adc_cali;
static const int ain_ch[HAL_AIN_COUNT] = { HAL_ESP32_AIN_POWER_CH, HAL_ESP32_AIN_VOLT_CH, HAL_ESP32_AIN_PAS_LED_CH, HAL_ESP32_AIN_SPAS_LED_CH, HAL_ESP32_AIN_SND_CH };
static const gpio_num_t din_pin[HAL_IN_COUNT] = { HAL_ESP32_IN_PAS_SWITCH, HAL_ESP32_IN_SPAS_SWITCH, HAL_ESP32_IN_PJ7 };

static uint8_t nv_mirror[HAL_NV_SIZE];
static const esp_partition_t *nv_part;
static bool nv_ok;
static hal_nv_state nv_state;

/* ---------------------------------------------------------------- 초기화 */

/* 수신 인터럽트 시각. IDF 5.2 의 TWAI 드라이버는 프레임이 들어온 시각을 주지 않는다. 그래서 인터럽트를 나눠 쓰게(SHARED) 열고
 * 같은 원천에 핸들러를 하나 더 건다. 이 핸들러는 시각만 적고 TWAI 레지스터·수신 버퍼는 건드리지 않는다.
 * 뒤에 건 것이 먼저 불리므로(esp_hw_support/intr_alloc.c) 드라이버가 버퍼를 비우기 전 시각이다. 프레임과의 짝은 hal_rx_time.h */
#define RX_T_N 128u
static volatile uint16_t rx_t[RX_T_N];
static volatile uint32_t rx_t_in;
static uint32_t rx_t_out;
static intr_handle_t rx_t_intr;

static void IRAM_ATTR can_rx_time_isr(void *arg)
{
	(void)arg;
	rx_t[rx_t_in % RX_T_N] = (uint16_t)((uint32_t)esp_timer_get_time() / 2u);    /* spas_tcnt 와 같은 시계 */
	rx_t_in = rx_t_in + 1u;
}

static bool can_init(void)
{
	twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(HAL_ESP32_CAN_TX, HAL_ESP32_CAN_RX, TWAI_MODE_NORMAL);
	g.rx_queue_len = HAL_ESP32_CAN_RXQ;
	g.tx_queue_len = HAL_ESP32_CAN_TXQ;
	g.intr_flags = ESP_INTR_FLAG_IRAM | ESP_INTR_FLAG_SHARED;   /* sdkconfig CONFIG_TWAI_ISR_IN_IRAM 필요 */
	g.alerts_enabled = TWAI_ALERT_BUS_OFF | TWAI_ALERT_BUS_RECOVERED | TWAI_ALERT_RX_QUEUE_FULL;
	twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
	twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

	esp_err_t err = twai_driver_install(&g, &t, &f);
	if (err != ESP_OK) { ESP_LOGE(TAG, "twai install: %s", esp_err_to_name(err)); return false; }
	err = esp_intr_alloc(twai_controller_periph_signals.controllers[0].irq_id, g.intr_flags, can_rx_time_isr, NULL, &rx_t_intr);
	if (err != ESP_OK) { ESP_LOGE(TAG, "twai rx time isr: %s", esp_err_to_name(err)); return false; }
	err = twai_start();
	if (err != ESP_OK) { ESP_LOGE(TAG, "twai start: %s", esp_err_to_name(err)); return false; }
	return true;
}

/* 원본 섹터(256바이트) 하나를 Flash 섹터(4 KiB) 하나의 앞 256바이트에 둔다: 섹터마다 따로 지울 수 있어야 한다 */
static uint32_t nv_off(uint16_t addr) { return (uint32_t)(addr / HAL_NV_SECTOR) * HAL_ESP32_NV_STRIDE + addr % HAL_NV_SECTOR; }

static bool nv_init(void)
{
	memset(nv_mirror, 0xFF, sizeof nv_mirror);
	nv_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, HAL_ESP32_NV_PART);
	if (!nv_part || nv_part->size < HAL_NV_SIZE / HAL_NV_SECTOR * HAL_ESP32_NV_STRIDE) return false;
	for (uint32_t a = 0; a < HAL_NV_SIZE; a += HAL_NV_SECTOR)
		if (esp_partition_read(nv_part, nv_off((uint16_t)a), nv_mirror + a, HAL_NV_SECTOR) != ESP_OK) return false;
	return true;
}

static bool io_init(void)
{
	adc_oneshot_unit_init_cfg_t u = { .unit_id = ADC_UNIT_1 };
	if (adc_oneshot_new_unit(&u, &adc) != ESP_OK) return false;
	adc_oneshot_chan_cfg_t c = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };
	for (int i = 0; i < HAL_AIN_COUNT; i++)
		if (ain_ch[i] >= 0 && adc_oneshot_config_channel(adc, (adc_channel_t)ain_ch[i], &c) != ESP_OK) return false;
	adc_cali_curve_fitting_config_t k = { .unit_id = ADC_UNIT_1, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };
	if (adc_cali_create_scheme_curve_fitting(&k, &adc_cali) != ESP_OK) adc_cali = NULL;  /* 보정 없으면 원시값 환산 */

	gpio_config_t g = { .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE };
	for (int i = 0; i < HAL_IN_COUNT; i++) g.pin_bit_mask |= 1ULL << din_pin[i];
	return gpio_config(&g) == ESP_OK;
}

/* 도는 앱 이미지를 데이터 캐시로 이어 붙여 읽는다. 길이는 이미지 헤더에서, 기대값은 이미지 바로 뒤 꼬리표에서 얻는다.
 * 실패하면 표가 깨진 것으로 만들어 검사가 고장(이벤트 41)으로 끝난다 */
static uint8_t rom_tab[HAL_ROM_TAB];
static const uint8_t *rom_img;
static uint32_t rom_len;

static bool rom_init(void)
{
	const esp_partition_t *p = esp_ota_get_running_partition();
	uint8_t want = 0;
	bool ok = false;
	if (p) {
		esp_partition_pos_t pos = { .offset = p->address, .size = p->size };
		esp_image_metadata_t m;
		esp_partition_mmap_handle_t h;
		const void *v;
		if (esp_image_get_metadata(&pos, &m) == ESP_OK && m.image_len + HAL_ROM_TAIL <= p->size
		    && esp_partition_mmap(p, 0, m.image_len + HAL_ROM_TAIL, ESP_PARTITION_MMAP_DATA, &v, &h) == ESP_OK) {
			rom_img = v;
			rom_len = m.image_len;
			ok = hal_rom_tail(rom_img + rom_len, rom_len, &want);
		}
	}
	return hal_rom_tab(rom_tab, rom_len, ok, want);
}

bool hal_init(void)
{
	bool rom_ok = rom_init();
	if (!rom_ok) ESP_LOGE(TAG, "rom check table failed (scripts/rom_sum.py)");
	bool io_ok = io_init();
	if (!io_ok) ESP_LOGE(TAG, "io init failed");
	nv_ok = nv_init();
	if (!nv_ok) ESP_LOGE(TAG, "nv init failed");
	can_ok = can_init();
	esp_task_wdt_add(NULL);   /* 호출한 태스크(메인 루프)를 감시한다 */
	return nv_ok && can_ok && io_ok && rom_ok;
}

/* ---------------------------------------------------------------- 프로그램 ROM 자기 검사 */

uint8_t hal_rom_table(uint16_t off) { return off < sizeof rom_tab ? rom_tab[off] : 0; }

bool hal_rom_read(uint8_t page, uint16_t addr, void *buf, uint16_t len)
{
	uint32_t o = page * HAL_ROM_PAGE + addr;
	if (!rom_img || o + len > rom_len) return false;
	memcpy(buf, rom_img + o, len);
	return true;
}

/* ---------------------------------------------------------------- 시간 */

uint32_t hal_tick_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
uint32_t hal_time_us(void) { return (uint32_t)esp_timer_get_time(); }

/* ---------------------------------------------------------------- CAN */

static void can_poll_alerts(void)
{
	uint32_t alerts;
	while (twai_read_alerts(&alerts, 0) == ESP_OK) {
		if (alerts & TWAI_ALERT_BUS_OFF) { bus_off_count++; recovering = false; }
		if (alerts & TWAI_ALERT_BUS_RECOVERED) { recovering = false; twai_start(); }
		if (alerts & TWAI_ALERT_RX_QUEUE_FULL) rx_overrun_seen++;
	}
}

static bool tx_wait;                    /* 보낸 것이 아직 안 끝났다 */
static uint16_t tx_from;                /* 그것이 끝날 수 있는 가장 이른 때 */

bool hal_can_send(const hal_can_frame *f)
{
	if (!can_ok || f->dlc > 8) return false;
	twai_message_t m = {0};
	m.identifier = f->id;
	m.extd = f->ext;
	m.rtr = f->rtr;
	m.data_length_code = f->dlc;
	memcpy(m.data, f->data, f->dlc);
	if (!tx_wait) tx_from = (uint16_t)(hal_time_us() / 2u + 44u + 8u * f->dlc);      /* 500 kbit/s 한 비트 = 2 µs = 시각 1 */
	if (twai_transmit(&m, 0) != ESP_OK) return false;
	tx_wait = true;
	return true;
}

static hal_can_frame rxb[HAL_ESP32_CAN_RXQ];
static unsigned rxb_n, rxb_at;

/* 드라이버 대기열을 비우고 그동안 걸린 인터럽트 시각과 짝을 맞춘다. 핸들러와 같은 코어라 시각을 적고 프레임을 넣는 사이에 끼지 않는다 */
static void can_drain(void)
{
	rxb_n = rxb_at = 0;
	uint32_t in = rx_t_in;
	twai_message_t m;
	while (rxb_n < HAL_ESP32_CAN_RXQ && twai_receive(&m, 0) == ESP_OK) {
		hal_can_frame *f = &rxb[rxb_n++];
		memset(f, 0, sizeof *f);
		f->id = m.identifier;
		f->ext = m.extd;
		f->rtr = m.rtr;                   /* 원격 프레임도 넘긴다. 버리는 것은 spas_core(can_drv_rx)가 한다 */
		f->dlc = m.data_length_code > 8 ? 8 : m.data_length_code;
		if (!m.rtr) memcpy(f->data, m.data, f->dlc);
		in = rx_t_in;
	}
	twai_status_info_t st;
	bool done = false;
	if (tx_wait && twai_get_status_info(&st) == ESP_OK && st.msgs_to_tx == 0) { done = true; tx_wait = false; }
	uint16_t t[RX_T_N], o[HAL_ESP32_CAN_RXQ];
	unsigned n = 0;
	if (in - rx_t_out > RX_T_N) rx_t_out = in - RX_T_N;
	while (rx_t_out != in) t[n++] = rx_t[rx_t_out++ % RX_T_N];
	hal_rx_pair(t, n, rxb_n, done, tx_from, (uint16_t)(hal_time_us() / 2u), o);
	for (unsigned i = 0; i < rxb_n; i++) rxb[i].tcnt = o[i];
}

bool hal_can_recv(hal_can_frame *f)
{
	if (!can_ok) return false;
	if (rxb_at == rxb_n) can_drain();
	if (rxb_at == rxb_n) return false;
	*f = rxb[rxb_at++];
	return true;
}

hal_can_state hal_can_status(hal_can_status_t *st)
{
	hal_can_state s = HAL_CAN_STOPPED;
	twai_status_info_t i;
	if (can_ok && twai_get_status_info(&i) == ESP_OK) {
		can_poll_alerts();
		switch (i.state) {
		case TWAI_STATE_RUNNING:
			s = i.tx_error_counter >= 128 || i.rx_error_counter >= 128 ? HAL_CAN_PASSIVE
			  : i.tx_error_counter >= 96 || i.rx_error_counter >= 96 ? HAL_CAN_WARNING
			  : HAL_CAN_ACTIVE;
			break;
		case TWAI_STATE_BUS_OFF: s = HAL_CAN_BUS_OFF; break;
		case TWAI_STATE_RECOVERING: s = HAL_CAN_RECOVERING; break;
		default: s = HAL_CAN_STOPPED; break;
		}
		if (st) {
			st->state = s;
			st->tx_err = (uint8_t)(i.tx_error_counter > 255 ? 255 : i.tx_error_counter);
			st->rx_err = (uint8_t)(i.rx_error_counter > 255 ? 255 : i.rx_error_counter);
			st->tx_pending = i.msgs_to_tx;
			st->rx_pending = i.msgs_to_rx;
			st->rx_overrun = i.rx_overrun_count + rx_overrun_seen;
			st->bus_off_count = bus_off_count;
		}
	} else if (st) {
		memset(st, 0, sizeof *st);
	}
	return s;
}

void hal_can_recover(void)
{
	if (!can_ok || recovering) return;
	twai_status_info_t i;
	if (twai_get_status_info(&i) == ESP_OK && i.state == TWAI_STATE_BUS_OFF) {
		if (twai_initiate_recovery() == ESP_OK) recovering = true;
	}
}

/* ---------------------------------------------------------------- 초음파 (빌드만 확인, 핀은 임시)
 *
 * 단계 인터럽트는 gptimer 1 MHz 한 번 알람, 에코 에지는 GPIO 인터럽트다. 둘은 같은 코어·같은 등급이라 겹치지 않는다.
 * 원본처럼 에지마다 바로 판정해야 하고(최대 4번째 에코까지 에지 종류를 바꾼다) S3 의 RMT 수신은 4채널뿐이라 RMT 는 쓰지 않는다. */

static const gpio_num_t us_out_pin[16] = HAL_ESP32_US_OUT_PINS;
static const gpio_num_t us_in_pin[HAL_US_CAPTURES] = HAL_ESP32_US_IN_PINS;
static const gpio_num_t us_aux_pin[8] = HAL_ESP32_US_AUX_PINS;
static gptimer_handle_t us_tmr;
static void (*us_timer_cb)(void);
static void (*us_edge_cb)(uint8_t ch, uint16_t tcnt);
static volatile bool us_on;

static bool us_alarm(gptimer_handle_t t, const gptimer_alarm_event_data_t *d, void *ctx)
{
	(void)t; (void)d; (void)ctx;
	if (us_timer_cb) us_timer_cb();
	return false;
}

static void us_gpio_isr(void *arg)
{
	uint16_t t = (uint16_t)(hal_time_us() / 2u);    /* spas_tcnt 와 같은 시계 */
	if (us_on && us_edge_cb) us_edge_cb((uint8_t)(uintptr_t)arg, t);
}

void hal_us_start(void (*timer)(void), void (*capture)(uint8_t ch, uint16_t tcnt), uint16_t first)
{
	us_timer_cb = timer;
	us_edge_cb = capture;
	hal_us_drive(0);
	if (us_tmr) return;
	for (int i = 0; i < 16; i++)
		if (us_out_pin[i] != GPIO_NUM_NC) gpio_set_direction(us_out_pin[i], GPIO_MODE_OUTPUT);
	hal_us_drive(0);
	esp_err_t err = gpio_install_isr_service(0);
	if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) ESP_LOGE(TAG, "gpio isr: %s", esp_err_to_name(err));
	for (int i = 0; i < 8; i++)
		if (us_aux_pin[i] != GPIO_NUM_NC) gpio_set_direction(us_aux_pin[i], GPIO_MODE_INPUT);
	for (int i = 0; i < HAL_US_CAPTURES; i++) {
		if (us_in_pin[i] == GPIO_NUM_NC) continue;
		gpio_set_direction(us_in_pin[i], GPIO_MODE_INPUT);
		gpio_set_intr_type(us_in_pin[i], GPIO_INTR_DISABLE);
		gpio_isr_handler_add(us_in_pin[i], us_gpio_isr, (void *)(uintptr_t)i);
	}
	gptimer_config_t c = { .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP, .resolution_hz = 1000000 };
	gptimer_event_callbacks_t cb = { .on_alarm = us_alarm };
	err = gptimer_new_timer(&c, &us_tmr);
	if (err == ESP_OK) err = gptimer_register_event_callbacks(us_tmr, &cb, NULL);
	if (err == ESP_OK) err = gptimer_enable(us_tmr);
	if (err == ESP_OK) err = gptimer_start(us_tmr);
	if (err != ESP_OK) { ESP_LOGE(TAG, "us timer: %s", esp_err_to_name(err)); us_tmr = NULL; return; }
	hal_us_period(first);
}

void hal_us_period(uint16_t n)
{
	if (!us_tmr) return;
	gptimer_alarm_config_t a = { .alarm_count = n * 4u };
	gptimer_set_raw_count(us_tmr, 0);
	gptimer_set_alarm_action(us_tmr, &a);
}

void hal_us_drive(uint16_t out)
{
	for (int i = 0; i < 16; i++)
		if (us_out_pin[i] != GPIO_NUM_NC) gpio_set_level(us_out_pin[i], out >> i & 1);
}

void hal_us_sense(uint8_t v) { (void)v; }   /* 보조 선은 늘 입력으로 둔다 */

uint16_t hal_us_lines(void)
{
	uint16_t v = 0xFFFF;                    /* 붙이지 않은 선은 High(쉼) */
	for (int i = 0; i < 8; i++) {
		if (us_in_pin[i] != GPIO_NUM_NC && !gpio_get_level(us_in_pin[i])) v &= (uint16_t)~(1u << i);
		if (us_aux_pin[i] != GPIO_NUM_NC && !gpio_get_level(us_aux_pin[i])) v &= (uint16_t)~(0x100u << i);
	}
	return v;
}

void hal_us_edge(uint8_t ch, hal_us_edge_t m)
{
	if (ch >= HAL_US_CAPTURES || us_in_pin[ch] == GPIO_NUM_NC) return;
	gpio_set_intr_type(us_in_pin[ch], m == HAL_US_EDGE_FALL ? GPIO_INTR_NEGEDGE : m == HAL_US_EDGE_BOTH ? GPIO_INTR_ANYEDGE : GPIO_INTR_DISABLE);
}

void hal_us_capture(bool on)
{
	us_on = on;
	for (uint8_t i = 0; i < HAL_US_CAPTURES; i++) hal_us_edge(i, on ? HAL_US_EDGE_FALL : HAL_US_EDGE_NONE);
}

/* ---------------------------------------------------------------- 아날로그 입력 */

uint8_t hal_ain(hal_ain_ch ch)
{
	int raw, mv;
	if (ch < HAL_AIN_COUNT && ain_ch[ch] < 0) return HAL_ESP32_AIN_NC_CODE;
	if (ch >= HAL_AIN_COUNT || !adc || adc_oneshot_read(adc, (adc_channel_t)ain_ch[ch], &raw) != ESP_OK) return 0;
	if (!adc_cali || adc_cali_raw_to_voltage(adc_cali, raw, &mv) != ESP_OK) mv = raw * 3100 / 4095;
	uint32_t ecu_mv = (uint32_t)mv * HAL_ESP32_AIN_DIV_NUM / HAL_ESP32_AIN_DIV_DEN;
	uint32_t code = ecu_mv * 255u / 5000u;
	return (uint8_t)(code > 255 ? 255 : code);
}

/* ---------------------------------------------------------------- 디지털 입출력 */

bool hal_din(hal_input in)
{
	if (in >= HAL_IN_COUNT) return false;
	return gpio_get_level(din_pin[in]) == 0;   /* 누르면 Low */
}

void hal_dout(hal_output out, bool on) { (void)out; (void)on; }  /* 출력 핀 미정 */

/* ---------------------------------------------------------------- 부저 (빌드만 확인, 핀은 임시)
 *
 * LEDC 타이머 0 = 음(93750 / n Hz 를 1 Hz 로 반올림), 타이머 1 = 크기(원본 6 MHz / 63 = 95238 Hz). 원본 크기 v / 63 을 9비트 듀티로 바꾼다 */

#define SND_MODE  LEDC_LOW_SPEED_MODE
#define SND_TONE  LEDC_CHANNEL_0
#define SND_LEVEL LEDC_CHANNEL_1

static bool snd_ok;

void hal_snd_init(void)
{
	if (snd_ok) return;                     /* 원본은 새 음마다 같은 값을 다시 쓴다 */
	gpio_set_level(HAL_ESP32_SND_AMP_OFF, 1);
	gpio_set_direction(HAL_ESP32_SND_AMP_OFF, GPIO_MODE_OUTPUT);
	ledc_timer_config_t t = { .speed_mode = SND_MODE, .timer_num = LEDC_TIMER_0, .duty_resolution = LEDC_TIMER_10_BIT, .freq_hz = 1008, .clk_cfg = LEDC_AUTO_CLK };
	ledc_timer_config_t l = { .speed_mode = SND_MODE, .timer_num = LEDC_TIMER_1, .duty_resolution = LEDC_TIMER_9_BIT, .freq_hz = 95238, .clk_cfg = LEDC_AUTO_CLK };
	ledc_channel_config_t ct = { .gpio_num = HAL_ESP32_SND_TONE, .speed_mode = SND_MODE, .channel = SND_TONE, .timer_sel = LEDC_TIMER_0 };
	ledc_channel_config_t cl = { .gpio_num = HAL_ESP32_SND_LEVEL, .speed_mode = SND_MODE, .channel = SND_LEVEL, .timer_sel = LEDC_TIMER_1 };
	esp_err_t err = ledc_timer_config(&t);
	if (err == ESP_OK) err = ledc_timer_config(&l);
	if (err == ESP_OK) err = ledc_channel_config(&ct);
	if (err == ESP_OK) err = ledc_channel_config(&cl);
	if (err != ESP_OK) { ESP_LOGE(TAG, "snd: %s", esp_err_to_name(err)); return; }
	snd_ok = true;
	hal_snd_out(0);
}

void hal_snd_pitch(uint8_t n)
{
	uint32_t d = n ? n : 256u;
	if (snd_ok) ledc_set_freq(SND_MODE, LEDC_TIMER_0, (93750u + d / 2u) / d);
}

static void snd_duty(ledc_channel_t ch, uint32_t duty)
{
	ledc_set_duty(SND_MODE, ch, duty);
	ledc_update_duty(SND_MODE, ch);         /* ledc_stop 뒤에도 다시 켠다 */
}

void hal_snd_out(uint8_t v)
{
	uint32_t vol = v & 0x7Fu;
	if (!snd_ok) return;
	gpio_set_level(HAL_ESP32_SND_AMP_OFF, v == 0);
	if (v & 0x80) snd_duty(SND_TONE, 512);
	else ledc_stop(SND_MODE, SND_TONE, v == 0);
	if (vol) snd_duty(SND_LEVEL, vol >= 63 ? 511 : (vol * 512u + 31u) / 63u);
	else ledc_stop(SND_MODE, SND_LEVEL, 0);
}

/* ---------------------------------------------------------------- 비휘발
 *
 * 전용 파티션(partitions.csv 의 spas_nv)에 원본 D-Flash 와 같은 배치로 둔다. NOR Flash 라 쓰기가 1 → 0 뿐인 것도 원본과 같다.
 * 명령은 그 자리에서 끝난다(BUSY 없음). 지우기는 수십 ms 동안 캐시가 멈춘다: CAN 수신은 IRAM 인터럽트와 대기열이 받아 둔다. */

bool hal_nv_init(void) { return nv_ok; }
void hal_nv_eee_off(void) { nv_state = nv_ok ? HAL_NV_OK : HAL_NV_ERR; }   /* 해당 기능 없음 */

bool hal_nv_read(uint16_t addr, void *buf, uint16_t len)
{
	if ((uint32_t)addr + len > HAL_NV_SIZE) return false;
	memcpy(buf, nv_mirror + addr, len);
	return true;
}

/* 명령 뒤 Flash 를 다시 읽어 거울을 맞추고, 바라던 값이 아니면 오류 (원본 MGSTAT0 의 확인 실패에 해당) */
static bool nv_check(uint16_t addr, uint16_t len, const uint8_t *want, bool ok)
{
	if (ok) ok = esp_partition_read(nv_part, nv_off(addr), nv_mirror + addr, len) == ESP_OK;
	if (ok) ok = memcmp(nv_mirror + addr, want, len) == 0;
	nv_state = ok ? HAL_NV_OK : HAL_NV_ERR;
	return ok;
}

bool hal_nv_write(uint16_t addr, const void *buf, uint16_t len)
{
	uint8_t want[8];
	if (!nv_ok || (addr & 1) || (len & 1) || len == 0 || len > sizeof want || (uint32_t)addr + len > HAL_NV_SIZE ||
	    addr % HAL_NV_SECTOR + len > HAL_NV_SECTOR) {
		nv_state = HAL_NV_ERR;
		return false;
	}
	for (uint16_t i = 0; i < len; i++) want[i] = nv_mirror[addr + i] & ((const uint8_t *)buf)[i];
	return nv_check(addr, len, want, esp_partition_write(nv_part, nv_off(addr), want, len) == ESP_OK);
}

bool hal_nv_erase(uint16_t addr)
{
	static uint8_t blank[HAL_NV_SECTOR];
	if (!nv_ok || addr >= HAL_NV_SIZE) { nv_state = HAL_NV_ERR; return false; }
	addr = (uint16_t)(addr - addr % HAL_NV_SECTOR);
	memset(blank, 0xFF, sizeof blank);
	return nv_check(addr, HAL_NV_SECTOR, blank, esp_partition_erase_range(nv_part, nv_off(addr), HAL_ESP32_NV_STRIDE) == ESP_OK);
}

hal_nv_state hal_nv_poll(void) { return nv_state; }
void hal_nv_ecc_clear(uint8_t mask) { (void)mask; }   /* ECC 표시 없음 */
uint8_t hal_nv_ecc(void) { return 0; }

/* ---------------------------------------------------------------- 워치독 */

void hal_wdt_kick(void) { esp_task_wdt_reset(); }
