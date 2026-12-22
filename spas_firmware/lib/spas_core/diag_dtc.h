/* 진단 DTC 서비스 14·17·18 (원본 F6:9B5B–9BD5, 9CA0–A078)과 정지 화면 값·운전 주기 번호 (F4:A152–A217, F1:8002–80B6) */
#ifndef SPAS_DIAG_DTC_H
#define SPAS_DIAG_DTC_H

#include <stdint.h>

/* 처리기. arg = 2CF3: +0 요청 자료 주소, +2 길이, +4 응답 자리, +6 응답 길이 */
void diag_h_14(uint16_t arg);                 /* F6:9CA0  clearDiagnosticInformation */
void diag_h_17(uint16_t arg);                 /* F6:9D89  readStatusOfDTC */
void diag_h_18(uint16_t arg);                 /* F6:9F1D  readDTCByStatus */

/* 정지 화면 값. 값을 만드는 다른 모듈의 RAM 은 아직 대역이다: ff_src 를 그 모듈을 옮길 때 이어 준다 */
typedef struct {
	uint8_t v34fd;                        /* F9:8156  [34FD] */
	uint8_t v338a;                        /* F8:83A0  [338A] */
	uint8_t v2cd1;                        /* F5:B1E5  [2CD1] */
	uint8_t v2abb;                        /* F4:BA53  [2ABB] */
} ff_source;
extern ff_source ff_src;
extern uint8_t ff_seq[4];                     /* 1171–1174  정지 화면 차례 번호 32비트 */
void ff_capture(uint8_t *dst);                /* F4:A152  10바이트 가운데 +0–+6 을 채운다 */
void ff_seq_init(void);                       /* F4:A1CB  저장된 레코드의 가장 큰 번호 + 1 */

extern uint8_t cyc_ram[2];                    /* 2386 단계, 2387 운전 주기 번호 (FF 모름) */
void cyc_init(void);                          /* F1:8002 */
void cyc_start(void);                         /* F1:800B  새 운전 주기 */
uint8_t cyc_age(uint8_t c);                   /* F1:8015 */
void cyc_periodic(void);                      /* F1:802C  sched_slot4 */

#endif
