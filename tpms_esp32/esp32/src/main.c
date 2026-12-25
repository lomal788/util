// TPMS ESP32-S3 수신기 — 엔트리.
// 듀얼코어: CORE_RF = CC1101 펄스 캡처/디코드, CORE_APP = 검색/등록/BLE(+CAN).
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "config.h"
#include "tpms.h"
#include "rf_receiver.h"
#include "registration.h"
#include "sensors.h"
#include "ble_service.h"
#if STAGE2_CAN
#include "can_bus.h"
#endif

static const char *TAG = "tpms";
static QueueHandle_t s_rf_queue;
static tpms_reading_t s_wheel[4];   // (2단계 CAN용) 바퀴별 최신값

// 폰이 연결되면 현재 알려진 센서 목록을 즉시 전송(검색 결과 바로 보이게)
static void on_ble_connect(void) { sensors_replay(ble_notify_sensor); }

static void app_task(void *arg)
{
    tpms_reading_t r;
    for (;;) {
        if (xQueueReceive(s_rf_queue, &r, portMAX_DELAY) == pdTRUE) {
            reg_feed(&r);                       // 공기압 빼기 학습(학습모드일 때)
            wheel_t w = reg_lookup(r.id);       // 지정된 바퀴(없으면 UNKNOWN)
            sensors_upsert(&r, w);              // 검색 목록 갱신
            ble_notify_sensor(&r, w);           // 폰으로 이 센서 상태 알림
            if (w <= WHEEL_RR) {
                s_wheel[w] = r;
#if STAGE2_CAN
                can_emit_tpms(s_wheel);         // (선택) 순정 계기판 송신
#endif
            }
        }
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    reg_begin();
    ble_set_connect_cb(on_ble_connect);
    ble_begin();
#if STAGE2_CAN
    can_begin();
#endif
    s_rf_queue = xQueueCreate(16, sizeof(tpms_reading_t));
    rf_begin(s_rf_queue);                                       // CORE_RF
    xTaskCreatePinnedToCore(app_task, "app", 4096, NULL, 5, NULL, CORE_APP);
    ESP_LOGI(TAG, "TPMS 수신기 시작 (RF=core%d, APP=core%d)", CORE_RF, CORE_APP);
}
