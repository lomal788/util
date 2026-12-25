#pragma once
#include <stdint.h>

// 디코드된 TPMS 1건
typedef struct {
    uint32_t    id;             // 32비트 센서 ID
    float       pressure_kPa;
    float       temperature_C;
    int8_t      rssi;           // 가능할 때(디버그/위치추정용)
    uint32_t    ts_ms;          // 수신 시각(ms)
    const char *model;          // "Hyundai-VDO" / "Kia" / "TRW"
} tpms_reading_t;
