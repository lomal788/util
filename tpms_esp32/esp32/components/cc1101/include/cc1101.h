#pragma once
#include <stdint.h>
#include "freertos/FreeRTOS.h"

typedef struct {
    int      sck, miso, mosi, cs, gdo0, gdo2;
    uint32_t freq_hz;      // 예: 433920000
} cc1101_config_t;

// SPI 버스/디바이스 설정 + CC1101 리셋 + 레지스터 초기화. 0=성공.
int  cc1101_init(const cc1101_config_t *cfg);

// 수신 모드 진입(GDO0 펄스 인터럽트 활성).
void cc1101_start_rx(void);

// GDO0 에지 타이밍을 모아 Manchester 디코드한 payload 바이트열을 반환(블로킹).
// 반환: 바이트 수(>0) 또는 0(timeout). rssi 가능할 때 채움.
int  cc1101_rx_packet(uint8_t *out, int max_len, int8_t *rssi, TickType_t timeout);
