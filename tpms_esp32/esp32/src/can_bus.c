// CAN(TWAI) — 2단계. STAGE2_CAN=1 일 때만 실제 동작.
#include "can_bus.h"
#include "config.h"

#if STAGE2_CAN
#include "driver/twai.h"
#include "esp_log.h"
static const char *TAG = "can";

void can_begin(void)
{
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_CAN_TX, PIN_CAN_RX, TWAI_MODE_NORMAL);
    twai_timing_config_t  t = TWAI_TIMING_CONFIG_500KBITS();   // TODO: 차량 버스 속도 확인(보통 500k)
    twai_filter_config_t  f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    if (twai_driver_install(&g, &t, &f) == ESP_OK && twai_start() == ESP_OK)
        ESP_LOGI(TAG, "TWAI 시작 (500k)");
    else
        ESP_LOGE(TAG, "TWAI 시작 실패");
}

// TODO(§8): 순정 계기판에 띄우려면 OEM TPMS CAN 프레임 포맷이 필요(미공개).
//           opendbc/스니핑으로 ID·바이트·스케일 확보 후 twai_transmit() 구현.
void can_emit_tpms(const tpms_reading_t wheels[4]) { (void)wheels; }

// TODO: opendbc 의 현대/기아 휠속 CAN ID 를 twai_receive() 로 읽어
//       자동위치(좌우 코너링) 보조에 사용.

#else   // STAGE2_CAN=0 : 빈 스텁
void can_begin(void) {}
void can_emit_tpms(const tpms_reading_t wheels[4]) { (void)wheels; }
#endif
