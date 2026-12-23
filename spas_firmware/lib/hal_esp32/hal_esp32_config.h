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
/* 표시등 전류(원본 AN6 AN8). ADC1 핀 열 개(GPIO1–10)를 다른 데 다 써서 아직 붙이지 않았다: -1 이면 hal_ain 이 28h 를 돌려준다.
 * 켜져 있을 때(28h 이상)도 꺼져 있을 때(28h 이하)도 정상으로 보는 값이라 표시등 고장(이벤트 34–39)이 나지 않는다 */
#define HAL_ESP32_AIN_PAS_LED_CH  (-1)
#define HAL_ESP32_AIN_SPAS_LED_CH (-1)
#define HAL_ESP32_AIN_SND_CH      (-1)           /* 부저 되읽기(원본 AN3): 28h 면 합선도 끊김도 아니다 */
#define HAL_ESP32_AIN_NC_CODE     0x28
#define HAL_ESP32_AIN_DIV_NUM    5000            /* 자리값: 3.1 V 를 원본 5 V 로 늘린다 */
#define HAL_ESP32_AIN_DIV_DEN    3100

/* 디지털 입력. 원본과 같이 누르면 Low, 내부 풀업 */
#define HAL_ESP32_IN_PAS_SWITCH      GPIO_NUM_6      /* 원본 PE3 */
#define HAL_ESP32_IN_SPAS_SWITCH    GPIO_NUM_7      /* 원본 PM7 */
#define HAL_ESP32_IN_PJ7         GPIO_NUM_15     /* 원본 PJ7 */

/* 초음파 센서 핀 — 모두 임시. 센서 구동 회로와 핀 배정이 정해지면 고친다. GPIO_NUM_NC = 붙이지 않음
 * 구동 출력 b0–7 = 원본 PORTA 0–7, b8–15 = 원본 PTS 0–7 (쓰는 것은 6·7 뿐). 센서 선은 원본 ECT IC0–7(PTT) 순서,
 * 보조 선은 원본 PORTB 0–7 순서 (쓰는 것은 4–7: 앞 옆·가운데 센서의 선 읽기) */
#define HAL_ESP32_US_OUT_PINS { GPIO_NUM_17, GPIO_NUM_18, GPIO_NUM_21, GPIO_NUM_38, GPIO_NUM_39, GPIO_NUM_40, GPIO_NUM_41, GPIO_NUM_42, \
                                GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_47, GPIO_NUM_48 }
#define HAL_ESP32_US_IN_PINS  { GPIO_NUM_8, GPIO_NUM_9, GPIO_NUM_10, GPIO_NUM_11, GPIO_NUM_12, GPIO_NUM_13, GPIO_NUM_14, GPIO_NUM_16 }
#define HAL_ESP32_US_AUX_PINS { GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_35, GPIO_NUM_36, GPIO_NUM_37, GPIO_NUM_3 }
#define HAL_ESP32_US_RMT_RX   4      /* 임시: RMT 수신으로 바꿀 때 쓸 첫 채널(S3 는 4–7 넷뿐). 지금은 GPIO 에지 인터럽트를 쓴다 */

/* 부저 — 임시. 남은 핀이 부팅 스트랩(0 45 46)뿐이라 부팅 때의 풀업·풀다운을 거스르지 않게 붙인다
 * AMP_OFF 는 원본 PE6 처럼 High = 증폭기 끔이고 GPIO0 은 부팅 때 High 다 */
#define HAL_ESP32_SND_TONE    GPIO_NUM_45     /* 원본 PP4: 음(사각파) */
#define HAL_ESP32_SND_LEVEL   GPIO_NUM_46     /* 원본 PP5: 크기(95 kHz PWM) */
#define HAL_ESP32_SND_AMP_OFF GPIO_NUM_0      /* 원본 PE6 */

/* 비휘발 저장 파티션 (partitions.csv): 원본 D-Flash 섹터 128개 × 4 KiB = 512 KiB */
#define HAL_ESP32_NV_PART    "spas_nv"
#define HAL_ESP32_NV_STRIDE  0x1000u

#endif
