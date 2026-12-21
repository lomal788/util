/* spas_core 바깥 경계 (아직 옮기지 않은 원본 함수)
 *
 * CAN 계층(can_drv, can_net)이 부르는 원본 함수 가운데 CAN 바깥에 있는 것들이다. 함수 이름 뒤 주석이 원본 주소다.
 * 지금은 spas_ext_stub.c 가 대역이다: 부른 순서와 인자를 기록하고, 정해 둔 값을 돌려준다.
 * 각 기능을 옮기면 그 함수를 실제 구현으로 바꾸고 대역에서 뺀다 (notes/can_map.md).
 */
#ifndef SPAS_EXT_H
#define SPAS_EXT_H

#include <stdint.h>

/* ---- F0 진단 이벤트 관리(DEM) */
void dem_report(uint8_t ev, uint8_t status);  /* F0:BC28  B = 이벤트, 스택 = 상태(0 정상, 1 고장) */
uint8_t dem_state(uint8_t ev);                /* F0:BD6A */
uint8_t dem_bd72(uint8_t ev);                 /* F0:BD72 */
void dem_mask_set(uint32_t mask);             /* F0:BEE9  X:D */
void dem_mask_clear(uint32_t mask);           /* F0:BEFA  X:D */
uint8_t dem_bfd5(void);                       /* F0:BFD5 */

/* ---- E0 사양 값 (D-Flash 사양 블록에서 온 RAM) */
uint8_t cfg_92d4(void);                       /* E0:92D4  [136A] */
uint8_t cfg_9775(void);                       /* E0:9775  [1371] */
uint8_t cfg_98d4(void);                       /* E0:98D4  [1364] */
uint8_t cfg_a294(void);                       /* E0:A294  [136A] ? [[11F6]+227h] : 0  (65C–68D 송신 허가) */
uint8_t cfg_8473(void);                       /* E0:8473 */

/* ---- 타이머: 원본 TCNT(0044) 16비트. 1 = 2 µs */
uint16_t spas_tcnt(void);

/* ---- 진단 (F5, F6) */
uint8_t diag_pre_7df(const uint8_t *data, uint8_t dlc); /* F6:9A74  0 이면 버림 */
uint8_t diag_pre_7b1(const uint8_t *data, uint8_t dlc); /* F6:92EF  0 이면 버림 */
void diag_tx_7b9_done(void);                  /* F6:98B3 */
void diag_isotp_init(void);                   /* F6:922E */
void diag_srv_init(uint8_t b);                /* F5:BB1B */
void diag_isotp_timers(void);                 /* F6:9688 */
void diag_service(void);                      /* F5:BB53 */

/* ---- 통신 (F9) 빈 함수 자리 */
uint8_t comm_rx_accept(void);                 /* F9:911B  원본은 늘 1 */
void comm_rx_unknown(void);                   /* F9:911A  원본은 빈 함수 */
void comm_error(uint8_t code);                /* F9:911E  원본은 빈 함수 */

/* ---- 송신 값을 만드는 상위 함수 (안쪽은 나중에) */
uint8_t up_390_state(void);                   /* F9:A69F  390 B0 b0–3 */
uint16_t up_390_steer(void);                  /* F9:A6E5  390 B1(하위)·B2(상위) */
uint8_t up_390_mode(void);                    /* F9:A68F  390 B0 b4–5 (<<4) */
void up_6xx_build(uint8_t n, uint8_t out[8]); /* n = 0..7: E3:80C2 82C3 8451 860F 87A4 8A7B 8CCC 8D98 */
void up_choices_poll(void);                   /* F4:9BC7 */
void up_hmi(void);                            /* F4:9F70 → F4:BECB (505 B0, [2A56] b0–1 은 can_net 함수로 쓴다) */
void up_a1cb(void);                           /* F4:A1CB */
void up_9b4e(void);                           /* F4:9B4E */
void up_8236(void);                           /* F8:8236 */

/* ---- 원본 BGND(디버그 정지) 자리. 에뮬레이터는 기록하고 다음 명령으로 간다. 같은 동작을 한다 */
void spas_bgnd(uint32_t gaddr);
/* 원본 제자리 루프 F4:AC99·AC9B (BRA *): 워치독 리셋을 기다린다.
 * spas_hang 은 spas_hang.c 에 있고 돌아오지 않는다. 그 안에서 먼저 spas_hang_enter 를 부른다(대역은 기록, 시험은 빠져나옴). */
void spas_hang(uint32_t gaddr);
void spas_hang_enter(uint32_t gaddr);

#endif
