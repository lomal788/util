/* hal_esp32 보드 설정 (ESP32-S3-DevKitC-1 N8R2) */
#ifndef HAL_ESP32_CONFIG_H
#define HAL_ESP32_CONFIG_H

#include "driver/gpio.h"

/* CAN 트랜시버 (3.3V, SN65HVD230 / TJA1051T/3) */
#define HAL_ESP32_CAN_TX     GPIO_NUM_4
#define HAL_ESP32_CAN_RX     GPIO_NUM_5
#define HAL_ESP32_CAN_RXQ    64     /* 수신 대기열. spas_core 가 1 ms 마다 비운다 */
#define HAL_ESP32_CAN_TXQ    32

/* NVS 저장 이름 */
#define HAL_ESP32_NV_NS      "spas"
#define HAL_ESP32_NV_KEY     "nv"

#endif
