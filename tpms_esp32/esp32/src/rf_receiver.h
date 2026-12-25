#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// CORE_RF 에서 CC1101 수신+디코드 태스크를 시작한다.
// 디코드된 tpms_reading_t 를 out_queue 로 보낸다.
void rf_begin(QueueHandle_t out_queue);
