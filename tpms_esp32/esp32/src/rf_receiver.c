#include "rf_receiver.h"
#include "config.h"
#include "tpms.h"
#include "cc1101.h"
#include "tpms_decoders.h"

#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "rf";
static QueueHandle_t s_out;

// 디맨체스터된 payload 바이트열을 받아 디코더들을 순서대로 시도.
// (어느 센서인지 모르므로 VDO→Kia→TRW 순으로; 실측 후 맞는 것만 남겨도 됨)
static void try_decode(const uint8_t *bytes, int len, int8_t rssi)
{
    tpms_result_t res;
    bool ok = tpms_parse_hyundai_vdo(bytes, len, &res)
           || tpms_parse_kia(bytes, len, &res)
           || tpms_parse_trw(bytes, len, &res);
    if (!ok) return;

    tpms_reading_t r = {
        .id            = res.id,
        .pressure_kPa  = res.pressure_kPa,
        .temperature_C = res.temperature_C,
        .rssi          = rssi,
        .ts_ms         = (uint32_t)(esp_timer_get_time() / 1000),
        .model         = res.model,
    };
    xQueueSend(s_out, &r, 0);
}

static void rf_task(void *arg)
{
    cc1101_config_t cfg = {
        .sck = PIN_CC1101_SCK, .miso = PIN_CC1101_MISO, .mosi = PIN_CC1101_MOSI,
        .cs = PIN_CC1101_CS, .gdo0 = PIN_CC1101_GDO0, .gdo2 = PIN_CC1101_GDO2,
        .freq_hz = RF_FREQUENCY_HZ,
    };
    if (cc1101_init(&cfg) != 0) {
        ESP_LOGE(TAG, "CC1101 init 실패 — 배선/모듈/433버전 확인");
        vTaskDelete(NULL);
        return;
    }
    cc1101_start_rx();
    ESP_LOGI(TAG, "CC1101 RX 시작 @ %.3f MHz", RF_FREQUENCY_HZ / 1e6);

    uint8_t buf[16];
    int8_t  rssi = 0;
    for (;;) {
        // TODO(핵심): cc1101_rx_packet() 은 GDO0 펄스를 모아 Manchester 디코드한
        //            payload 바이트열을 돌려주도록 cc1101.c 에서 구현해야 함.
        int len = cc1101_rx_packet(buf, sizeof(buf), &rssi, pdMS_TO_TICKS(1000));
        if (len > 0) try_decode(buf, len, rssi);
        else vTaskDelay(1);
    }
}

void rf_begin(QueueHandle_t out_queue)
{
    s_out = out_queue;
    xTaskCreatePinnedToCore(rf_task, "rf", 8192, NULL, 10, NULL, CORE_RF);
}
