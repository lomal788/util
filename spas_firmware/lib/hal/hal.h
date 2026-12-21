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
	bool rtr;                   /* 원격 프레임(데이터 없음). 원본은 받으면 버린다 */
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

/* ------------------------------------------------------------ 초음파 센서
 *
 * 원본: ECT 입력 캡처 8채널이 센서 8개를 하나씩 맡는다. 측정 시작(t0) 뒤 첫 하강 에지를 잡고,
 * 이어서 하강(에코 시작)과 상승(에코 끝)을 번갈아 최대 7번 캡처한다 → 에코 최대 4개 (notes/emu.md 8절).
 * HAL 은 t0 기준 µs 로 돌려주고, 거리·폭 환산(원본 TCNT 1 = 2 µs)은 spas_core 가 원본 공식대로 한다.
 * 에뮬레이터 emu_us_echo 와 같은 모양이다.
 */

#define HAL_US_SENSORS 8        /* 원본: ECT 입력 캡처 8채널 */
#define HAL_US_ECHOES  4        /* 원본: 캡처 최대 7번 = 에코 4개(마지막은 끝 에지 없음 가능) */

typedef struct {
	uint16_t start_us;          /* t0 부터 에코 시작(선 Low)까지 */
	uint16_t width_us;          /* 에코 폭(선 Low 유지). 0 이면 측정 창 안에서 끝 에지를 못 잡음 */
} hal_us_pulse;

typedef struct {
	uint8_t count;              /* 0 이면 에코 없음 */
	hal_us_pulse p[HAL_US_ECHOES];   /* start_us 오름차순 */
} hal_us_echo;

void hal_us_trigger(uint8_t sensor);
bool hal_us_result(uint8_t sensor, hal_us_echo *out);

/* ------------------------------------------------------------ 아날로그 입력 (원본 ATD0)
 *
 * 원본은 ATD 를 8비트로 변환해 쓴다(ATDCTL5 = 10, 16채널). spas_core 가 원본과 같은 문턱값을 쓰도록
 * HAL 은 "원본 ECU 핀에서 ATD 가 읽었을 8비트 코드(0–255, 기준 5 V)"를 돌려준다. 전압 환산과 분압은 구현이 맡는다.
 * 채널의 물리적 의미는 원본 동작에서 나온 추정이다 (notes/emu.md 8.2).
 */

typedef enum {
	HAL_AIN_POWER = 0,          /* 원본 PAD00(AN0). 전원 상태 [34FB]. 0 이면 센서·스위치 입력을 끈다 */
	HAL_AIN_VOLT,               /* 원본 PAD02(AN2). 전압 상태 [34FA] */
	HAL_AIN_COUNT
} hal_ain_ch;

uint8_t hal_ain(hal_ain_ch ch);

/* ------------------------------------------------------------ 디지털 입력
 *
 * 값은 "눌림 = true" 다. 원본 핀 극성(누르면 Low)은 구현이 맡는다. 디바운스(원본 8샘플)는 spas_core 가 한다.
 */

typedef enum {
	HAL_IN_PAS_SWITCH = 0,          /* 원본 PE3. PAS(주차 거리 경고) 스위치, 누르면 Low. 누를 때마다 켜짐/꺼짐 */
	HAL_IN_SPAS_SWITCH,         /* 원본 PM7. SPAS(주차 보조) 버튼. 기어 D 에서 짧게 누르면 시스템 모드 2→4 */
	HAL_IN_PJ7,                 /* 원본 PJ7. 설정 [D13A] 에 따라서만 읽는다. 용도 미확인 */
	HAL_IN_COUNT
} hal_input;

bool hal_din(hal_input in);

/* ------------------------------------------------------------ 디지털 출력 (종류 미정) */

typedef enum {
	HAL_OUT_SWITCH_LED = 0,     /* 스위치 표시등 (자리값) */
	HAL_OUT_POWER_HOLD,         /* 전원 유지 (자리값) */
	HAL_OUT_COUNT
} hal_output;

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
