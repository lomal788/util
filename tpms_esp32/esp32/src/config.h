#pragma once
// ===== TPMS ESP32-S3 수신기 설정 =====
// 안전핀만 사용: 스트래핑(0,3,45,46)·USB(19,20)·옥탈 PSRAM(일부 N8R8 등) 핀 회피.
// 실제 보드의 free-pin 맵을 확인하고 필요시 조정할 것.

// ---- CC1101 (SPI) : 배선과 일치시킬 것 ----
#define PIN_CC1101_SCK   12
#define PIN_CC1101_MISO  13
#define PIN_CC1101_MOSI  11
#define PIN_CC1101_CS    10
#define PIN_CC1101_GDO0   4   // RX 펄스 인터럽트(필수)
#define PIN_CC1101_GDO2   5   // (선택)

// ---- CAN (TWAI) : 2단계 ----
#define PIN_CAN_TX       17
#define PIN_CAN_RX       18

// ---- 수신 주파수 ----
#define RF_FREQUENCY_HZ  433920000UL   // 433.92MHz (국내/EU)

// ---- 코어 배치 (듀얼코어 분담) ----
#define CORE_RF   0   // CC1101 펄스 캡처 전담 (타이밍 민감)
#define CORE_APP  1   // BLE + CAN + 등록/표시

// ---- 바퀴 ----
typedef enum {
    WHEEL_FL = 0, WHEEL_FR = 1, WHEEL_RL = 2, WHEEL_RR = 3,
    WHEEL_UNKNOWN = 255
} wheel_t;
