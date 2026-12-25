// TPMS 바이트 파서 — rtl_433 소스(../../../decoders/*.c, GPL-2)에서 파라미터 이식.
// 여기서는 "디맨체스터된 payload 바이트"의 필드 추출 + CRC 검증만 담당한다.
// (펄스→바이트 Manchester 디코드는 cc1101.c 의 몫)
#include "tpms_decoders.h"

#define PSI_TO_KPA 6.89476f

static uint8_t crc8(const uint8_t *d, int n, uint8_t poly, uint8_t init)
{
    uint8_t c = init;
    for (int i = 0; i < n; i++) {
        c ^= d[i];
        for (int b = 0; b < 8; b++)
            c = (c & 0x80) ? (uint8_t)((c << 1) ^ poly) : (uint8_t)(c << 1);
    }
    return c;
}

// Hyundai-VDO: 10B, CRC-8 poly 0x07 init 0xAA over b[0..8] == b[9]
// id=b[1..4], pressure=b[6]*1.375 kPa, temp=b[7]-50
bool tpms_parse_hyundai_vdo(const uint8_t *b, int len, tpms_result_t *out)
{
    if (len < 10) return false;
    if (crc8(b, 9, 0x07, 0xAA) != b[9]) return false;
    out->id = ((uint32_t)b[1] << 24) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 8) | b[4];
    out->pressure_kPa  = b[6] * 1.375f;
    out->temperature_C = (float)b[7] - 50.0f;
    out->model = "Hyundai-VDO";
    return true;
}

// Kia: 9B(payload 154bit), CRC 상위5bit poly 0x07 init 0x76 over b[0..7]
// pressure=(b[0]<<4|b[1]>>4)/5 PSI, temp=(b[1]<<4|b[2]>>4)-50, id=b[2..6]
bool tpms_parse_kia(const uint8_t *b, int len, tpms_result_t *out)
{
    if (len < 9) return false;
    uint8_t crc = b[8] & (uint8_t)~0x7;
    if (crc8(b, 8, 0x07, 0x76) != crc) return false;
    uint8_t p = (uint8_t)((b[0] << 4) | (b[1] >> 4));
    uint8_t t = (uint8_t)((b[1] << 4) | (b[2] >> 4));
    out->id = ((uint32_t)b[2] << 28) | ((uint32_t)b[3] << 20) | ((uint32_t)b[4] << 12)
            | ((uint32_t)b[5] << 4) | (b[6] >> 4);
    out->pressure_kPa  = (p / 5.0f) * PSI_TO_KPA;
    out->temperature_C = (float)t - 50.0f;
    out->model = "Kia";
    return true;
}

// TRW: 11B, CRC-8/SMBUS poly 0x07 init 0x00; b[9]=CRC → self-check over b[0..9]==0
// id=b[1..4], pressure=b[6]*0.4 PSI, temp=b[7]-50
bool tpms_parse_trw(const uint8_t *b, int len, tpms_result_t *out)
{
    if (len < 11) return false;
    if (crc8(b, 10, 0x07, 0x00) != 0) return false;
    out->id = ((uint32_t)b[1] << 24) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 8) | b[4];
    out->pressure_kPa  = (b[6] * 0.4f) * PSI_TO_KPA;
    out->temperature_C = (float)b[7] - 50.0f;
    out->model = "TRW";
    return true;
}
