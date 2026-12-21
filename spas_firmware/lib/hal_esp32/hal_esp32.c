/* hal_esp32: ESP-IDF 위의 HAL 구현 (TWAI, esp_timer, NVS, 태스크 워치독)
 *
 * TWAI 설정은 E:/programming/python/TWAI_S3_LISEN-master 의 twai_base.cpp 를 참고했다
 * (500 kbit/s, ESP_INTR_FLAG_IRAM, 모두 받는 필터).
 * 초음파와 디지털 출력은 원본 입출력 분석 뒤 구현한다. 지금은 아무 일도 하지 않는다.
 */
#include <string.h>

#include "driver/gpio.h"
#include "driver/twai.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"

#include "hal.h"
#include "hal_esp32_config.h"

static const char *TAG = "hal";

static uint32_t rx_overrun_seen;
static uint32_t bus_off_count;
static bool can_ok;
static bool recovering;

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t adc_cali;
static const adc_channel_t ain_ch[HAL_AIN_COUNT] = { HAL_ESP32_AIN_POWER_CH, HAL_ESP32_AIN_VOLT_CH };
static const gpio_num_t din_pin[HAL_IN_COUNT] = { HAL_ESP32_IN_PAS_SWITCH, HAL_ESP32_IN_SPAS_SWITCH, HAL_ESP32_IN_PJ7 };

static uint8_t nv_mirror[HAL_NV_SIZE];
static nvs_handle_t nv_handle;
static bool nv_ok;

/* ---------------------------------------------------------------- 초기화 */

static bool can_init(void)
{
	twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(HAL_ESP32_CAN_TX, HAL_ESP32_CAN_RX, TWAI_MODE_NORMAL);
	g.rx_queue_len = HAL_ESP32_CAN_RXQ;
	g.tx_queue_len = HAL_ESP32_CAN_TXQ;
	g.intr_flags = ESP_INTR_FLAG_IRAM;   /* sdkconfig CONFIG_TWAI_ISR_IN_IRAM 필요 */
	g.alerts_enabled = TWAI_ALERT_BUS_OFF | TWAI_ALERT_BUS_RECOVERED | TWAI_ALERT_RX_QUEUE_FULL;
	twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
	twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

	esp_err_t err = twai_driver_install(&g, &t, &f);
	if (err != ESP_OK) { ESP_LOGE(TAG, "twai install: %s", esp_err_to_name(err)); return false; }
	err = twai_start();
	if (err != ESP_OK) { ESP_LOGE(TAG, "twai start: %s", esp_err_to_name(err)); return false; }
	return true;
}

static bool nv_init(void)
{
	esp_err_t err = nvs_flash_init();
	if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		err = nvs_flash_init();
	}
	if (err != ESP_OK) return false;
	if (nvs_open(HAL_ESP32_NV_NS, NVS_READWRITE, &nv_handle) != ESP_OK) return false;

	memset(nv_mirror, 0xFF, sizeof nv_mirror);  /* 지운 Flash 처럼 0xFF 로 시작 */
	size_t len = sizeof nv_mirror;
	err = nvs_get_blob(nv_handle, HAL_ESP32_NV_KEY, nv_mirror, &len);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) return false;
	return true;
}

static bool io_init(void)
{
	adc_oneshot_unit_init_cfg_t u = { .unit_id = ADC_UNIT_1 };
	if (adc_oneshot_new_unit(&u, &adc) != ESP_OK) return false;
	adc_oneshot_chan_cfg_t c = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };
	for (int i = 0; i < HAL_AIN_COUNT; i++)
		if (adc_oneshot_config_channel(adc, ain_ch[i], &c) != ESP_OK) return false;
	adc_cali_curve_fitting_config_t k = { .unit_id = ADC_UNIT_1, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };
	if (adc_cali_create_scheme_curve_fitting(&k, &adc_cali) != ESP_OK) adc_cali = NULL;  /* 보정 없으면 원시값 환산 */

	gpio_config_t g = { .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE };
	for (int i = 0; i < HAL_IN_COUNT; i++) g.pin_bit_mask |= 1ULL << din_pin[i];
	return gpio_config(&g) == ESP_OK;
}

bool hal_init(void)
{
	bool io_ok = io_init();
	if (!io_ok) ESP_LOGE(TAG, "io init failed");
	nv_ok = nv_init();
	if (!nv_ok) ESP_LOGE(TAG, "nv init failed");
	can_ok = can_init();
	esp_task_wdt_add(NULL);   /* 호출한 태스크(메인 루프)를 감시한다 */
	return nv_ok && can_ok && io_ok;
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

bool hal_can_send(const hal_can_frame *f)
{
	if (!can_ok || f->dlc > 8) return false;
	twai_message_t m = {0};
	m.identifier = f->id;
	m.extd = f->ext;
	m.rtr = f->rtr;
	m.data_length_code = f->dlc;
	if (!f->rtr) memcpy(m.data, f->data, f->dlc);
	return twai_transmit(&m, 0) == ESP_OK;
}

bool hal_can_recv(hal_can_frame *f)
{
	if (!can_ok) return false;
	twai_message_t m;
	if (twai_receive(&m, 0) == ESP_OK) {
		f->id = m.identifier;
		f->ext = m.extd;
		f->rtr = m.rtr;                   /* 원격 프레임도 넘긴다. 버리는 것은 spas_core(can_drv_rx)가 한다 */
		f->dlc = m.data_length_code > 8 ? 8 : m.data_length_code;
		memset(f->data, 0, sizeof f->data);
		if (!m.rtr) memcpy(f->data, m.data, f->dlc);
		return true;
	}
	return false;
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

/* ---------------------------------------------------------------- 초음파 (미구현) */

void hal_us_trigger(uint8_t sensor) { (void)sensor; }
bool hal_us_result(uint8_t sensor, hal_us_echo *out) { (void)sensor; (void)out; return false; }

/* ---------------------------------------------------------------- 아날로그 입력 */

uint8_t hal_ain(hal_ain_ch ch)
{
	int raw, mv;
	if (ch >= HAL_AIN_COUNT || !adc || adc_oneshot_read(adc, ain_ch[ch], &raw) != ESP_OK) return 0;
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

/* ---------------------------------------------------------------- 비휘발 */

bool hal_nv_read(uint16_t addr, void *buf, uint16_t len)
{
	if ((uint32_t)addr + len > HAL_NV_SIZE) return false;
	memcpy(buf, nv_mirror + addr, len);
	return true;
}

bool hal_nv_write(uint16_t addr, const void *buf, uint16_t len)
{
	if (!nv_ok || (uint32_t)addr + len > HAL_NV_SIZE) return false;
	if (memcmp(nv_mirror + addr, buf, len) == 0) return true;   /* 같은 값이면 Flash 를 쓰지 않는다 */
	memcpy(nv_mirror + addr, buf, len);
	return nvs_set_blob(nv_handle, HAL_ESP32_NV_KEY, nv_mirror, sizeof nv_mirror) == ESP_OK
	    && nvs_commit(nv_handle) == ESP_OK;
}

/* ---------------------------------------------------------------- 워치독 */

void hal_wdt_kick(void) { esp_task_wdt_reset(); }
