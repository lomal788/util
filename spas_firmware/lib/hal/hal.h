/* HAL 인터페이스 (notes/design.md 6장)
 *
 * spas_core 는 이 헤더와 표준 C 만 포함한다. MCU 고유 개념(TWAI, RMT, NVS 등)은 구현(hal_esp32, hal_pc) 안에만 둔다.
 * 초음파·디지털 입출력의 종류와 형식은 원본 입출력 분석 뒤 확정한다. 지금은 자리만 잡아 둔다.
 */
#ifndef HAL_H
#define HAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------ 초기화 */

bool hal_init(void);

/* ------------------------------------------------------------ 시간 */

uint32_t hal_tick_ms(void);     /* 부팅 뒤 경과 ms. 32비트로 돌아간다 */
uint32_t hal_time_us(void);     /* 짧은 구간 측정용 µs. 32비트로 돌아간다 */

/* ------------------------------------------------------------ CAN (원본은 버스 1개) */

#define HAL_CAN_BITRATE 500000u /* 원본 CANBTR 04/84 → 8 MHz 기준 500 kbit/s (legacy/docs/CanCore/diagnostic.md) */

typedef struct {
	uint32_t id;
	bool ext;                   /* 29비트 ID */
	uint8_t dlc;
	uint8_t data[8];
} hal_can_frame;

typedef enum {
	HAL_CAN_STOPPED = 0,
	HAL_CAN_ACTIVE,
	HAL_CAN_WARNING,            /* 오류 계수 96 이상 */
	HAL_CAN_PASSIVE,            /* 오류 계수 128 이상 */
	HAL_CAN_BUS_OFF,
	HAL_CAN_RECOVERING,
} hal_can_state;

typedef struct {
	hal_can_state state;
	uint8_t tx_err;
	uint8_t rx_err;
	uint32_t tx_pending;        /* 송신 대기 프레임 수 */
	uint32_t rx_pending;        /* 수신 대기 프레임 수 */
	uint32_t rx_overrun;        /* 대기열이 차서 버린 프레임 수 */
	uint32_t bus_off_count;
} hal_can_status_t;

bool hal_can_send(const hal_can_frame *f);  /* 대기열에 넣으면 true. 기다리지 않는다 */
bool hal_can_recv(hal_can_frame *f);        /* 받은 프레임이 없으면 false. 기다리지 않는다 */
hal_can_state hal_can_status(hal_can_status_t *st); /* st 는 NULL 가능 */
void hal_can_recover(void);                 /* 버스 오프 복구 시작 (원본의 복구 정책은 spas_core 가 정한다) */

/* ------------------------------------------------------------ 초음파 센서 (형식 미정) */

#define HAL_US_SENSORS 8        /* 원본: ECT 입력 캡처 8채널이 센서 8개를 하나씩 맡는다 (notes/emu.md 8절) */

typedef struct {
	bool valid;
	uint16_t first_us;          /* 송신부터 첫 에코까지 */
	uint16_t width_us;          /* 첫 에코 폭 */
	uint8_t count;              /* 에코 개수 */
} hal_us_echo;

void hal_us_trigger(uint8_t sensor);
bool hal_us_result(uint8_t sensor, hal_us_echo *out);

/* ------------------------------------------------------------ 디지털 입출력 (종류 미정) */

typedef enum {
	HAL_IN_IGN = 0,             /* 점화 */
	HAL_IN_SWITCH,              /* SPAS 스위치 */
	HAL_IN_COUNT
} hal_input;

typedef enum {
	HAL_OUT_SWITCH_LED = 0,     /* 스위치 표시등 */
	HAL_OUT_POWER_HOLD,         /* 전원 유지 */
	HAL_OUT_COUNT
} hal_output;

bool hal_din(hal_input in);
void hal_dout(hal_output out, bool on);

/* ------------------------------------------------------------ 비휘발 저장 (원본 D-Flash/EEE 대체) */

#define HAL_NV_SIZE 4096u       /* 원본 EEE RAM 4 KiB 와 같은 크기의 바이트 공간 */

bool hal_nv_read(uint16_t addr, void *buf, uint16_t len);
bool hal_nv_write(uint16_t addr, const void *buf, uint16_t len); /* 바로 영구 저장한다 */

/* ------------------------------------------------------------ 안전 */

void hal_wdt_kick(void);

#ifdef __cplusplus
}
#endif

#endif
