/* CAN 드라이버: 원본 FD 페이지 MSCAN0 드라이버의 C 판 (notes/can_map.md 1–2, 4절)
 *
 * 수신 표 14개(FD:7DD8…)와 송신 표 11개(FD:7D54…)를 원본 그대로 둔다. 하드웨어 접근은 hal_can_* 로 바꿨다.
 * - 수신: 원본은 수신 ISR(FD:4711), 여기서는 can_drv_poll 이 hal_can_recv 로 꺼낸 프레임마다 can_drv_rx 를 부른다.
 *   받은 시각은 HAL 이 수신 인터럽트에서 잰 값(hal_can_frame.tcnt)을 쓴다.
 * - 송신: 원본처럼 하드웨어 버퍼 하나에 한 프레임만 싣고, 나머지는 대기 비트(3718)에 두었다가 완료 때 우선순위로 싣는다.
 *   원본 완료 ISR(FD:420E → 4872) 대신 can_drv_poll 이 "실은 프레임이 나갔는지"(hal 송신 대기 0)를 보고 can_drv_tx_done 을 부른다.
 * RAM 이름 뒤 주석은 원본 주소다. 버퍼는 원본 RAM 3676–3713 을 그대로 한 덩어리로 둔다.
 */
#ifndef SPAS_CAN_DRV_H
#define SPAS_CAN_DRV_H

#include <stdbool.h>
#include <stdint.h>

#include "hal.h"

#define CAN_RX_N 14
#define CAN_TX_N 11
#define CAN_BUF_BASE 0x3676u
#define CAN_BUF_END  0x3714u
#define CAN_BUF(addr) (&can_buf[(addr) - CAN_BUF_BASE])
#define CAN_NONE 0xFFFFu

/* 수신 인덱스 (FD:7DD8 순서) */
enum { RX_7DF, RX_7B1, RX_690, RX_580, RX_4F1, RX_4B1, RX_47F, RX_43F, RX_428, RX_392, RX_350, RX_220, RX_1F1, RX_153 };
/* 송신 인덱스 (FD:7D54 순서) */
enum { TX_7B9, TX_68D, TX_68C, TX_68B, TX_68A, TX_65F, TX_65E, TX_65D, TX_65C, TX_505, TX_390 };

typedef struct {
	uint16_t id;
	uint8_t min_len;                                    /* FD:7DF4  최소 DLC = 복사 길이 */
	uint16_t buf;                                       /* FD:7E02  RAM 주소, 0 = 없음 */
	uint8_t (*pre)(const uint8_t *data, uint8_t dlc);   /* FD:7E1E  사전 처리, 0 을 돌려주면 버림 */
	void (*handler)(void);                              /* FD:7E56 */
	uint8_t flag_byte, flag_mask;                       /* FD:7E8E, FD:7E9C → 372E/372F */
} can_rx_entry;

typedef struct {
	uint16_t id;
	uint8_t dlc;                                        /* FD:7D6A */
	uint16_t buf;                                       /* FD:7D75 */
	void (*done)(void);                                 /* FD:7D8B */
	uint8_t block;                                      /* FD:7DB7  & [3717] 이면 막힘 */
	uint8_t flag_byte, flag_mask;                       /* FD:7DC2, FD:7DCD → 3730/3731 */
} can_tx_entry;

extern const can_rx_entry can_rx_tab[CAN_RX_N];
extern const can_tx_entry can_tx_tab[CAN_TX_N];
extern const uint8_t can_tx_prio[16];                   /* FD:7EE2  4비트 → 가장 높은 비트 번호 */

typedef struct {
	uint16_t mode;        /* 3714  0 = 인터럽트 방식 */
	uint8_t ctl;          /* 3716  b0 송신 허가, b1 MSCAN init 모드(정지), b2 초기화 때 켬 */
	uint8_t block;        /* 3717  송신 막기 마스크 */
	uint16_t pending;     /* 3718  송신 대기 비트(1 << 인덱스) */
	uint16_t rx_idx;      /* 3720  처리 중 수신 인덱스, FFFF = 없음 */
	uint16_t init_arg;    /* 3722 */
	uint8_t irq_save[2];  /* 3724  잠글 때 저장한 CANRIER·CANTIER (잠긴 동안 송신을 실으면 [3725] 에 켠다) */
	uint16_t irq_lock;    /* 3726  CAN 인터럽트 잠금 깊이 (FD:4B44/4B7D) */
	uint16_t tx_busy;     /* 3728  하드웨어 버퍼에 실린 송신 인덱스, FFFF = 비었음, FFFE = 실린 채 취소됨 */
	uint8_t rx_flag[2];   /* 372E  수신 표시 (원본도 읽는 곳 없음) */
	uint8_t tx_flag[2];   /* 3730  송신 완료 표시 */
	uint16_t pre_idx;     /* 3732  사전 처리에 넘긴 인덱스 */
	uint8_t rier, tier;   /* MSCAN CANRIER(0145)·CANTIER(0147) 의 값. 레지스터라 RAM 대응표 밖이다 */
} can_drv_state;

extern can_drv_state can_drv;
extern uint8_t can_buf[CAN_BUF_END - CAN_BUF_BASE];

void can_drv_init(void);                                 /* FD:4445 */
void can_drv_hw_init(uint16_t arg);                      /* FD:422C  MSCAN 재초기화: 버스 오프면 hal_can_recover */
uint8_t can_drv_stop(void);                              /* FD:4B01  init 모드로(수신·송신 멈춤) */
uint8_t can_drv_restart(void);                           /* FD:4B33  재초기화하고 init 모드에서 나옴 */
void can_drv_error_isr(void);                            /* FD:46FB  버스 오프로 바뀌면 F9:881F */
uint16_t can_drv_rx_tcnt(void);                         /* 지금 다루는 프레임이 들어온 시각(TCNT 단위). can_rx_4b1·can_rx_392 가 쓴다 */
void can_drv_rx(const hal_can_frame *f);                /* FD:4711 수신 하나 */
uint8_t can_drv_tx_request(uint16_t idx);                /* FD:4514  0 실패, 1 접수, 2 막힘 */
void can_drv_tx_cancel(uint16_t idx);                    /* FD:44B3 */
void can_drv_tx_done(uint8_t hw);                        /* FD:4872  hw = 하드웨어 버퍼 번호(1), FF = 없음 */
void can_drv_tx_enable(void);                            /* FD:49E7 */
void can_drv_tx_disable(void);                           /* FD:49FB */
void can_drv_block_set(uint8_t m);                       /* FD:4A13  3717 |= m */
void can_drv_block_and(uint8_t m);                       /* FD:4A2B  3717 &= m */
uint8_t can_drv_block_get(void);                         /* FD:4A43 */
void can_drv_irq_lock(void);                             /* FD:4B44  CAN 인터럽트 끄기(깊이 셈) */
void can_drv_irq_unlock(void);                           /* FD:4B7D */
void can_drv_poll(void);                                 /* 버스 오프 변화 → 오류 ISR, hal 수신(정지 중이면 버림), 실린 송신이 끝났으면 완료 */

#endif
