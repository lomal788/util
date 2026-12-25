#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t    id;
    float       pressure_kPa;
    float       temperature_C;
    const char *model;
} tpms_result_t;

// 입력 b: Manchester 디코드되고 프리앰블이 제거된 payload 바이트열.
// 길이/CRC가 맞으면 out 을 채우고 true 반환.
bool tpms_parse_hyundai_vdo(const uint8_t *b, int len, tpms_result_t *out); // 10B
bool tpms_parse_kia        (const uint8_t *b, int len, tpms_result_t *out); //  9B
bool tpms_parse_trw        (const uint8_t *b, int len, tpms_result_t *out); // 11B
