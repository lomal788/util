// TPMS ESP32-S3 수신기 — 엔트리.
// 듀얼코어 분담: CORE_RF = CC1101 펄스 캡처/디코드, CORE_APP = 등록+BLE(+CAN).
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
#include "ble_service.h"
#if STAGE2_CAN
#include "can_bus.h"
#endif

static const char *TAG = "tpms";
static QueueHandle_t s_rf_queue;
static tpms_reading_t s_wheel[4];   // 바퀴별 최신값(FL,FR,RL,RR)

static void app_task(void *arg)
{
    tpms_reading_t r;
    for (;;) {
        if (xQueueReceive(s_rf_queue, &r, portMAX_DELAY) == pdTRUE) {
            reg_feed(&r);                    // 자동학습 + 공기압변화 감지(등록용)
            wheel_t w = reg_lookup(r.id);
            if (w <= WHEEL_RR) {
                s_wheel[w] = r;
                ble_notify(s_wheel);         // 폰 전송
#if STAGE2_CAN
                can_emit_tpms(s_wheel);      // (선택) 순정 계기판 송신
#endif
            } else {
                ESP_LOGI(TAG, "unmapped id=%08lx %.0fkPa %.0fC",
                         (unsigned long)r.id, r.pressure_kPa, r.temperature_C);
            }
        }
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    reg_begin();
    ble_begin();
#if STAGE2_CAN
    can_begin();
#endif
    s_rf_queue = xQueueCreate(16, sizeof(tpms_reading_t));
    rf_begin(s_rf_queue);                                       // CORE_RF
    xTaskCreatePinnedToCore(app_task, "app", 4096, NULL, 5, NULL, CORE_APP);
    ESP_LOGI(TAG, "TPMS 수신기 시작 (RF=core%d, APP=core%d)", CORE_RF, CORE_APP);
}
