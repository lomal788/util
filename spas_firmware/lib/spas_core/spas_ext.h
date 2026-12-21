/* spas_core 바깥 경계 (아직 옮기지 않은 원본 함수)
 *
 * CAN 계층(can_drv, can_net)이 부르는 원본 함수 가운데 CAN 바깥에 있는 것들이다. 함수 이름 뒤 주석이 원본 주소다.
 * 지금은 spas_ext_stub.c 가 대역이다: 부른 순서와 인자를 기록하고, 정해 둔 값을 돌려준다.
 * 각 기능을 옮기면 그 함수를 실제 구현으로 바꾸고 대역에서 뺀다 (notes/can_map.md).
 */
#ifndef SPAS_EXT_H
#define SPAS_EXT_H

#include <stdint.h>

#include "dem.h"   /* DEM 은 옮겼다 (F0:A4CC–BFD8) */

/* ---- F6 비휘발 관리자 (DEM 이 부르는 것). 원본은 [11F6] 이 가리키는 NV 영상 RAM 과 E2 Flash 쓰기 큐다 */
uint16_t nv_base(void);                       /* [11F6] NV 영상 바탕 주소 (NV 관리자 RAM) */
uint8_t nv_read(uint16_t src, uint16_t ram, uint8_t *dst, uint8_t len);
                                              /* F6:BE1E  D = NV 주소, 스택 = 대상 RAM·길이. [2F0F] = 6 이면 복사하고 1. ram 0 = 원본 스택 칸 */
uint8_t nv_write(uint16_t ram, const uint8_t *src, uint16_t dst, uint8_t len);
                                              /* F6:BE47  D = 원본 RAM, 스택 = NV 주소·길이. [2F10] 이 비어 있으면 요청을 받고 1 */
/* ---- F4 정지 화면 값 */
void ff_capture(uint16_t ram, uint8_t *dst);  /* F4:A152  D = 10바이트 자리 (F4:A2C8 F9:8156 F8:83A4 83A0 F5:B1E5 F4:BA53 [1171] [1173]) */

/* ---- E0 사양 값 (D-Flash 사양 블록에서 온 RAM) */
uint8_t cfg_92d4(void);                       /* E0:92D4  [136A] */
uint8_t cfg_9775(void);                       /* E0:9775  [1371] */
uint8_t cfg_98d4(void);                       /* E0:98D4  [1364] */
uint8_t cfg_a294(void);                       /* E0:A294  [136A] ? [[11F6]+227h] : 0  (65C–68D 송신 허가) */
uint8_t cfg_8473(void);                       /* E0:8473 */

/* ---- 타이머: 원본 TCNT(0044) 16비트. 1 = 2 µs */
uint16_t spas_tcnt(void);

/* ---- 진단 서비스 안쪽 (아직 옮기지 않음). 처리기는 D = 2CF3(인자 구조체) 로 불린다 */
void diag_h_14(uint16_t arg);                 /* F6:9CA0  clearDiagnosticInformation */
void diag_h_17(uint16_t arg);                 /* F6:9D89  readStatusOfDTC */
void diag_h_18(uint16_t arg);                 /* F6:9F1D  readDTCByStatus */
void diag_h_1a(uint16_t arg);                 /* F9:85B5  readEcuIdentification */
void diag_h_21(uint16_t arg);                 /* F7:B74D  readDataByLocalId */
void diag_h_27(uint16_t arg);                 /* F6:A08A  securityAccess */
void diag_h_30(uint16_t arg);                 /* F6:A1B8  ioControlByLocalId */
void diag_h_3b(uint16_t arg);                 /* F6:8894  writeDataByLocalId */
uint8_t diag_stream_copy(uint16_t ch, uint16_t dst, uint8_t n); /* F5:BF3C  응답 이어 붙이기(이 펌웨어에서는 닿지 않음) */
void diag_io_stop(void);                      /* F6:9BF2  [11AA]=0, F3:8D5E */
void diag_sec_reset(void);                    /* F6:9B50  [11B0] &= ~22h, [11B1]=2 */
void up_a697(uint8_t b);                      /* F9:A697 */
void e1_82de(uint8_t b);                      /* E1:82DE */
void e1_82fa(uint8_t b);                      /* E1:82FA */
void diag_job_8506(void);                     /* F6:8506  3B 뒤처리 ([11A3]) */
void diag_job_829c(void);                     /* F6:829C  [11A4] */
void diag_job_87e6(void);                     /* F6:87E6  [11A5] */
void diag_job_8433(void);                     /* F6:8433  [11A6] */
void diag_job_8349(void);                     /* F6:8349  [11A7] */
uint8_t boot_req_80cf(void);                  /* E7:80CF → F6:BF91  85 진입 1단계, 0 이 아니면 다음 */
uint8_t boot_req_80d4(void);                  /* E7:80D4 → F6:BFB3  2단계 */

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
 * 진단은 F4:AC99(ISO-TP 원인 코드), F6:9C23(F6:9C1F 확인 실패), F6:A2E5(11 01), F6:A3CA(85) 에서 멈춘다.
 * spas_hang 은 spas_hang.c 에 있고 돌아오지 않는다. 그 안에서 먼저 spas_hang_enter 를 부른다(대역은 기록, 시험은 빠져나옴). */
void spas_hang(uint32_t gaddr);
void spas_hang_info(uint32_t gaddr, uint32_t info);   /* info: F4:AC99 은 B(원인 코드), F6:9C1F 는 코드 << 16 | 줄 */
void spas_hang_enter(uint32_t gaddr, uint32_t info);

#endif
