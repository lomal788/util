/* ESP32-S3 진입점: HAL 초기화 → spas_core 를 1 ms 마다 실행 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "hal.h"
#include "spas.h"

static const char *TAG = "main";

void app_main(void)
{
	if (!hal_init()) ESP_LOGE(TAG, "hal_init 일부 실패, 계속 진행");
	spas_start();
	ESP_LOGI(TAG, "spas start");

	TickType_t last = xTaskGetTickCount();
	for (;;) {
		spas_tick(hal_tick_ms());
		hal_wdt_kick();
		vTaskDelayUntil(&last, pdMS_TO_TICKS(1));   /* CONFIG_FREERTOS_HZ=1000 */
	}
}
