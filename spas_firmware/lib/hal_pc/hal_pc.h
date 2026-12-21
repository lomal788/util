/* hal_pc: PC 시험용 HAL 구현의 조작 API.
 * 시간은 가상 시간이고, 입력은 주입하고, 출력은 기록한다. spas_core 는 이 헤더를 포함하지 않는다(시험 코드만 포함).
 */
#ifndef HAL_PC_H
#define HAL_PC_H

#include "hal.h"

#define HAL_PC_CAN_QUEUE 256

void hal_pc_reset(void);                     /* 시간 0, 대기열·기록·입력 초기화. NV 는 0xFF 로 */
void hal_pc_advance_us(uint32_t us);         /* 가상 시간 진행 */
static inline void hal_pc_advance_ms(uint32_t ms) { hal_pc_advance_us(ms * 1000u); }

/* CAN */
bool hal_pc_can_inject(const hal_can_frame *f);      /* 수신 대기열에 넣는다 */
bool hal_pc_can_take_tx(hal_can_frame *f, uint32_t *tick_ms); /* 송신된 프레임을 순서대로 꺼낸다 */
size_t hal_pc_can_tx_count(void);
void hal_pc_can_set_state(hal_can_state s);

/* 초음파 */
void hal_pc_us_set(uint8_t sensor, const hal_us_echo *echo); /* 다음 trigger 뒤 결과로 줄 값 */
uint32_t hal_pc_us_trigger_count(uint8_t sensor);

/* 아날로그 입력: 원본 8비트 ATD 코드. 리셋 값은 측정이 도는 정상 상태(0x7D ≈ 원본 시험의 12비트 2000) */
void hal_pc_ain_set(hal_ain_ch ch, uint8_t code);

/* 디지털 입출력 (true = 눌림) */
void hal_pc_din_set(hal_input in, bool v);
bool hal_pc_dout_get(hal_output out);

/* 비휘발 */
uint8_t *hal_pc_nv_image(void);              /* HAL_NV_SIZE 바이트 */
uint32_t hal_pc_nv_write_count(void);

/* 워치독 */
uint32_t hal_pc_wdt_last_kick_ms(void);

#endif
