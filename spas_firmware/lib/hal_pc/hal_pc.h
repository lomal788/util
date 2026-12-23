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

/* 초음파: 출력은 부른 순서대로 기록하고, 인터럽트와 선 값은 시험이 넣는다 */
typedef enum { HAL_PC_US_START = 1, HAL_PC_US_PERIOD, HAL_PC_US_DRIVE, HAL_PC_US_SENSE, HAL_PC_US_CAPTURE, HAL_PC_US_EDGE } hal_pc_us_kind;
typedef struct { hal_pc_us_kind kind; uint16_t a, b; } hal_pc_us_op;
#define HAL_PC_US_LOG 1024
void hal_pc_us_lines_set(uint16_t v);                        /* hal_us_lines 가 돌려줄 값. 리셋 FFFF */
void hal_pc_us_timer(void);                                  /* 타이머 콜백 한 번 */
void hal_pc_us_edge(uint8_t ch, uint16_t tcnt);              /* 캡처 콜백 한 번 */
const hal_pc_us_op *hal_pc_us_log(uint32_t *n);              /* n 은 전체 건수(기록은 처음 HAL_PC_US_LOG 건) */
void hal_pc_us_log_clear(void);

/* 아날로그 입력: 원본 8비트 ATD 코드. 리셋 값은 측정이 도는 정상 상태(0x7D ≈ 원본 시험의 12비트 2000) */
void hal_pc_ain_set(hal_ain_ch ch, uint8_t code);

/* 디지털 입출력 (true = 눌림) */
void hal_pc_din_set(hal_input in, bool v);
bool hal_pc_dout_get(hal_output out);

/* 부저: 부른 순서대로 기록한다 */
typedef enum { HAL_PC_SND_INIT = 1, HAL_PC_SND_PITCH, HAL_PC_SND_OUT } hal_pc_snd_kind;
typedef struct { hal_pc_snd_kind kind; uint8_t v; } hal_pc_snd_op;
#define HAL_PC_SND_LOG 1024
const hal_pc_snd_op *hal_pc_snd_log(uint32_t *n);            /* n 은 전체 건수(기록은 처음 HAL_PC_SND_LOG 건) */
void hal_pc_snd_log_clear(void);

/* 비휘발 */
uint8_t *hal_pc_nv_image(void);              /* HAL_NV_SIZE 바이트 */
uint32_t hal_pc_nv_write_count(void);
void hal_pc_nv_set_state(hal_nv_state s);    /* hal_nv_poll 이 돌려줄 값 (끝나지 않음·오류 흉내). ERR 는 다음 명령까지, BUSY 는 다시 바꿀 때까지 */
void hal_pc_nv_fail_after(uint32_t k);       /* 지금부터 k 번째 쓰기·지우기 명령이 오류로 끝난다 (내용은 바뀐다). 0 = 없음 */
typedef struct { uint8_t cmd; uint16_t addr; uint8_t len; uint8_t data[8]; } hal_pc_nv_op;   /* cmd 11 쓰기, 12 지우기 */
#define HAL_PC_NV_LOG 8192
const hal_pc_nv_op *hal_pc_nv_log(uint32_t *n);
void hal_pc_nv_log_clear(void);

/* 워치독 */
uint32_t hal_pc_wdt_last_kick_ms(void);

/* 프로그램 ROM. 처음(과 hal_pc_reset 뒤)에는 0 으로 찬 300 KiB 이미지다 */
typedef bool (*hal_pc_rom_fn)(uint8_t page, uint16_t addr, void *buf, uint16_t len);
void hal_pc_rom_set(const uint8_t *tab, uint16_t n, hal_pc_rom_fn read);   /* 표(원본 형식)와 읽기 함수. tab 은 복사하지 않는다 */
void hal_pc_rom_image(const uint8_t *img, uint32_t file_len);              /* ESP32 이미지 파일(꼬리표 포함)을 hal_esp32 처럼 */

#endif
