/* hal_esp32 보드 설정 (ESP32-S3-DevKitC-1 N8R2) */
#ifndef HAL_ESP32_CONFIG_H
#define HAL_ESP32_CONFIG_H

#include "driver/gpio.h"

/* CAN 트랜시버 (3.3V, SN65HVD230 / TJA1051T/3) */
#define HAL_ESP32_CAN_TX     GPIO_NUM_4
#define HAL_ESP32_CAN_RX     GPIO_NUM_5
#define HAL_ESP32_CAN_RXQ    64     /* 수신 대기열. spas_core 가 1 ms 마다 비운다 */
#define HAL_ESP32_CAN_TXQ    32

/* 아날로그 입력 (ADC1, 12 dB 감쇠: 핀 0–약 3.1 V)
 * hal_ain 은 원본 ECU 핀 전압을 5 V 기준 8비트 코드로 돌려준다.
 * 원본 핀 전압 = ESP32 핀 전압 × DIV_NUM / DIV_DEN. 외부 분압이 정해지면 고친다.
 */
#define HAL_ESP32_AIN_POWER_CH   ADC_CHANNEL_0   /* GPIO1 */
#define HAL_ESP32_AIN_VOLT_CH    ADC_CHANNEL_1   /* GPIO2 */
#define HAL_ESP32_AIN_DIV_NUM    5000            /* 자리값: 3.1 V 를 원본 5 V 로 늘린다 */
#define HAL_ESP32_AIN_DIV_DEN    3100

/* 디지털 입력. 원본과 같이 누르면 Low, 내부 풀업 */
#define HAL_ESP32_IN_PAS_SWITCH      GPIO_NUM_6      /* 원본 PE3 */
#define HAL_ESP32_IN_SPAS_SWITCH    GPIO_NUM_7      /* 원본 PM7 */
#define HAL_ESP32_IN_PJ7         GPIO_NUM_15     /* 원본 PJ7 */

/* 비휘발 저장 파티션 (partitions.csv): 원본 D-Flash 섹터 128개 × 4 KiB = 512 KiB */
#define HAL_ESP32_NV_PART    "spas_nv"
#define HAL_ESP32_NV_STRIDE  0x1000u

#endif
