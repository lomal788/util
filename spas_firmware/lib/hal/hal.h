/* HAL 인터페이스 (notes/design.md 6장)
 *
 * spas_core 는 이 헤더와 표준 C 만 포함한다. MCU 고유 개념(TWAI, RMT, NVS 등)은 구현(hal_esp32, hal_pc) 안에만 둔다.
 * 디지털 출력의 종류는 원본 입출력 분석 뒤 확정한다. 지금은 자리만 잡아 둔다.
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
	uint16_t tcnt;              /* 받은 시각: 수신 인터럽트가 걸린 때의 hal_time_us() / 2 (spas_tcnt 와 같은 시계). 원본은 수신 인터럽트 안에서 TCNT 를 읽는다. 보낼 때는 쓰지 않는다 */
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

/* ------------------------------------------------------------ 초음파 센서 (notes/us_map.md 2절)
 *
 * 원본은 센서를 직접 구동한다: PWM 주기 인터럽트(XIRQ, FF:C000)가 한 단계씩 진행하며 구동 출력을 켜고 끄고, 측정 창을 열면
 * ECT 입력 캡처 8채널이 센서 선의 에지 시각(TCNT, 1 = 2 µs)을 잡는다. 그 단계와 에코 판정은 모두 spas_core(us_drv.c)가 하고,
 * HAL 은 타이머 하나·구동 출력 16비트·선 읽기 16비트·에지 캡처 8채널만 맡는다. 캡처 시각은 spas_tcnt() 와 같은 시계여야 한다.
 */

#define HAL_US_CAPTURES 8       /* 원본 ECT IC0–7 = PTT 핀 0–7 */

typedef enum {
	HAL_US_EDGE_NONE = 0,
	HAL_US_EDGE_FALL,           /* 선이 Low 로 = 에코 시작 */
	HAL_US_EDGE_BOTH,
} hal_us_edge_t;

/* 콜백을 정하고 구동 출력을 모두 끈다. 도는 중에 다시 부를 수 있고(DTC 지우기 뒤 다시 초기화), 그때 켜져 있던 캡처는 원본처럼 그대로 둔다. 콜백은 서로, 또 자기 자신과 겹쳐 불리지 않는다 (원본: 인터럽트 우선순위)
 * 타이머가 서 있을 때만 first × 4 µs 뒤에 timer 를 처음 부르게 한다. 이미 돌고 있으면 정해진 다음 시각을 바꾸지 않는다: 원본 F9:9333 은 주기 레지스터만 쓰고 계수기는 0 으로 하지 않는다 */
void hal_us_start(void (*timer)(void), void (*capture)(uint8_t ch, uint16_t tcnt), uint16_t first);
void hal_us_period(uint16_t n); /* 지금부터 n × 4 µs 뒤에 timer 를 한 번 부른다 (원본 PWM 3 주기 + 계수기 0) */
void hal_us_drive(uint16_t out);/* 구동 출력: b0–7 원본 PORTA, b8–15 원본 PTS. 1 = 켬 */
void hal_us_sense(uint8_t v);   /* 원본 PORTB·DDRB 에 쓰는 값: 0 인 비트가 듣는 선 (6F = 측면 두 선까지 듣기) */
uint16_t hal_us_lines(void);    /* 센서 선: b0–7 원본 PTT, b8–15 원본 PORTB. 1 = High(쉼) */
void hal_us_capture(bool on);   /* 켬: 여덟 채널을 하강 에지로 하고 잡아 둔 에지를 지운다. 끔: capture 를 부르지 않는다 */
void hal_us_edge(uint8_t ch, hal_us_edge_t m);   /* 채널의 에지 종류 바꾸기 (capture 안에서도 부른다) */

/* ------------------------------------------------------------ 아날로그 입력 (원본 ATD0)
 *
 * 원본은 ATD 를 8비트로 변환해 쓴다(ATDCTL5 = 10, 16채널). spas_core 가 원본과 같은 문턱값을 쓰도록
 * HAL 은 "원본 ECU 핀에서 ATD 가 읽었을 8비트 코드(0–255, 기준 5 V)"를 돌려준다. 전압 환산과 분압은 구현이 맡는다.
 * 채널의 물리적 의미는 원본 동작에서 나온 추정이다 (notes/emu.md 8.2).
 */

typedef enum {
	HAL_AIN_POWER = 0,          /* 원본 PAD00(AN0). 전원 상태 [34FB]. 0 이면 센서·스위치 입력을 끈다 */
	HAL_AIN_VOLT,               /* 원본 PAD02(AN2). 전압 상태 [34FA] */
	HAL_AIN_PAS_LED,            /* 원본 AN6 [2E30]. PAS 표시등 전류. 켜져 있을 때 28h 보다 작으면 끊김 */
	HAL_AIN_SPAS_LED,           /* 원본 AN8 [2E2E]. SPAS 표시등 전류 */
	HAL_AIN_SND,                /* 원본 AN3 [2E33]. 부저 되읽기. 울리는 중에 7–12h 보다 작으면 합선(PJ7 High)이나 끊김(PJ7 Low) */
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
	HAL_IN_PJ7,                 /* 원본 PJ7. 부저 되읽기: 조용할 때 Low 면 끊김 (F9:912E) */
	HAL_IN_COUNT
} hal_input;

bool hal_din(hal_input in);

/* ------------------------------------------------------------ 디지털 출력 (종류 미정) */

typedef enum {
	HAL_OUT_PAS_LED = 0,        /* 원본 PTP b7. PAS 스위치 표시등, 1 = 켬 */
	HAL_OUT_SPAS_LED,           /* 원본 PTP b6. SPAS 스위치 표시등 */
	HAL_OUT_POWER_HOLD,         /* 전원 유지 (자리값) */
	HAL_OUT_TICK,               /* 원본 PE2: 스케줄러 틱(5 ms)마다 뒤집힌다. 바깥 감시 회로용으로 보이나 용도 미확인 */
	HAL_OUT_COUNT
} hal_output;

void hal_dout(hal_output out, bool on);

/* ------------------------------------------------------------ 부저 (notes/sound_map.md 1절)
 *
 * 원본은 PWM 두 채널로 부저 하나를 울린다: PP4 = 음(반반 사각파), PP5 = 크기(95 kHz PWM 의 듀티), PE6 = 증폭기 끔.
 * 음의 길이와 크기 변화는 spas_core(snd_drv.c)가 5 ms 틱마다 정한다.
 */

void hal_snd_init(void);        /* 원본 F4:8000: PWM 4·5 의 클럭·주기·극성과 핀 방향. 새 음마다 다시 부른다(여러 번 불러도 된다) */
void hal_snd_pitch(uint8_t n);  /* 음높이 93750 / n Hz (원본 PWMSCLA. 0 은 256) */
void hal_snd_out(uint8_t v);    /* b7 음을 켬(끄면 PP4 는 Low), b0–6 크기 0–3F(듀티 v / 63). 0 = 조용히: 음·크기 끄고 증폭기 끔(PE6 High), PP4 는 High */

/* ------------------------------------------------------------ 비휘발 저장 (원본 D-Flash 32 KiB, 글로벌 100000–107FFF)
 *
 * 원본 D-Flash 와 같은 성질의 바이트 공간이다: 256바이트 섹터를 지우면 FF 가 되고, 쓰기는 1 → 0 으로만 바꾼다.
 * 배치·순서·재시도는 spas_core(nv_*.c)가 원본대로 정한다. HAL 은 원본 E2:8000–826F 의 레지스터(FCLKDIV FSTAT FERSTAT
 * FCCOB) 다루기만 맡는다. 지우기·쓰기는 명령을 시작하고 hal_nv_poll 이 끝났는지 알려 준다(구현이 그 자리에서 끝내도 된다).
 */

#define HAL_NV_SIZE   0x8000u
#define HAL_NV_SECTOR 0x100u

typedef enum {
	HAL_NV_OK = 0,              /* 명령이 끝났다 (원본 FSTAT.CCIF = 1, 오류 없음) */
	HAL_NV_BUSY,                /* CCIF = 0 */
	HAL_NV_ERR,                 /* CCIF = 1 이고 ACCERR 나 MGSTAT0 */
} hal_nv_state;

#define HAL_NV_ECC_CORRECTED 0x01u  /* 원본 FERSTAT.SFDIF: 고쳐서 읽음 */
#define HAL_NV_ECC_LOST      0x02u  /* 원본 FERSTAT.DFDIF: 고칠 수 없음 */

bool hal_nv_init(void);         /* 원본 E2:8000 앞부분: Flash 클럭(FCLKDIV 7), 오류 표시 지움 */
void hal_nv_eee_off(void);      /* 명령 14: D-Flash 의 EEPROM 흉내를 끈다. 그런 기능이 없는 MCU 는 빈 함수 */
bool hal_nv_read(uint16_t addr, void *buf, uint16_t len);
bool hal_nv_write(uint16_t addr, const void *buf, uint16_t len); /* 명령 11: 짝수 주소, 2–8바이트. 시작하지 못하면 false (poll 도 ERR) */
bool hal_nv_erase(uint16_t addr);                                /* 명령 12: addr 이 든 256바이트 섹터 */
hal_nv_state hal_nv_poll(void);
void hal_nv_ecc_clear(uint8_t mask);
uint8_t hal_nv_ecc(void);       /* hal_nv_ecc_clear 뒤의 읽기에서 생긴 HAL_NV_ECC_* */

/* ------------------------------------------------------------ 프로그램 ROM 자기 검사 (원본 슬롯 19, F9:8E09)
 *
 * 검사 순서·속도·판정은 spas_core(rom_check.c)가 원본대로 한다. HAL 은 무엇을 읽을지와 기대값만 준다.
 * 표는 원본 FD:4000 과 같은 형식이다: 항목 `81 01 쪽 시작(2) 끝(2)` 가 이어지고(끝 주소는 들지 않는다), `00 기대값` 으로 끝난다.
 * 시작·끝은 큰 끝(big-endian). 항목 하나는 128 KiB 까지.
 */

uint8_t hal_rom_table(uint16_t off);    /* 표의 바이트. 표 밖은 0 */
bool hal_rom_read(uint8_t page, uint16_t addr, void *buf, uint16_t len);   /* 최대 1024바이트. 읽지 못하면 false */

/* ------------------------------------------------------------ 안전 */

void hal_wdt_kick(void);

#ifdef __cplusplus
}
#endif

#endif
