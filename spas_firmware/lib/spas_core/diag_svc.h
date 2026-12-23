/* 진단 서비스 분배·세션: 원본 F5:B2D9–BDE8 과 F6 쪽 세션 처리(9C25–9C74, A07F–A3CC)의 C 판 (notes/diag_map.md 1·3·4절)
 *
 * 흐름: ISO-TP 가 요청을 채널(2E16)에 넣으면(diag_ch_*) 감시(diag_service, 2틱)가 분배기(F5:B8C0)를 부르고,
 *   분배기는 NRC 를 11 → 22 → 80 → 79 → (하위 기능) 12 → 22 → 79 → 80 순서로 본 뒤 처리기를 부른다.
 *   처리기가 응답(F5:BA13)을 만들면 다음 감시가 ISO-TP 로 보내고, 송신이 끝나면(F5:B5F5 → BB0A) 그다음 감시가
 *   처리기 행 +5 의 콜백(11 리셋, 28·29 송신 끄기·켜기)과 +4 의 세션 전환을 한다.
 * - 처리기 안쪽 가운데 14 17 18 은 diag_dtc.c, 1A 21 3B 는 diag_id.c·diag_wr.c, 27 은 diag_sec.c, 30 은 diag_io.c 에 있다.
 * - 22 2C 2E 31 34 36 37 처리기는 NRC 11 또는 80 만 남긴다(원본 그대로).
 * - RAM 은 원본 주소 그대로(diag_mem.h). 표(FD:70F4–72E4)는 원본 바이트를 그대로 둔다.
 * F8:808E/80B4 인터럽트 잠금은 단일 실행이라 뺐다.
 */
#ifndef SPAS_DIAG_SVC_H
#define SPAS_DIAG_SVC_H

#include <stdint.h>

void diag_srv_init(uint8_t b);        /* F5:BB1B  (F4:9CA6 can_net_init 에서, b = 0) */
uint8_t diag_stream_copy(uint16_t ch, uint16_t dst, uint8_t n);   /* F5:BF3C */
void diag_service(void);              /* F5:BB53  감시 2틱: 요청 분배·응답 송신·S3·78 */
void diag_app_init(void);             /* F6:A382  (F9:8F1B 앱 초기화에서) 보안 지연 1000 */
void diag_nrc_set(uint8_t nrc);       /* F5:B76C  NRC 를 남긴다 (먼저 남긴 것이 우선) */
void diag_pending(void);              /* F5:B651  응답을 미룬다: 다음 감시가 78 을 먼저 보낸다 */
uint8_t diag_sec_check(uint16_t access); /* F6:A35A  접근 칸 → 0, 12(세션), 33(보안) */
void diag_respond(void);              /* F5:BA13  처리기가 응답을 만든다(요청 버퍼 자리에) */
void diag_periodic(void);             /* F6:A38D  sched slot 0·2, can_net 감시 다음: 보안 지연, 3B 뒤처리, 85 진입 */

/* ISO-TP 가 부르는 채널 함수 (F5:B3B8–B5F5) */
uint16_t diag_ch_rx_start(uint16_t len);   /* F5:B3B8  물리 요청 버퍼 잡기. 0 = 못 잡음 */
void diag_ch_rx_done(void);                /* F5:B3FF */
void diag_ch_rx_error(void);               /* F5:B40F */
uint8_t diag_ch_copy(uint16_t dst, uint16_t src, uint16_t n); /* F5:B487  송신 프레임으로 복사 */
void diag_ch_tx_finish(uint8_t code);      /* F5:B4C8  송신 끝(0 정상) */
uint8_t diag_ch_tx_end(uint8_t code);      /* F5:B4E0  = B4C8, 늘 0 */
uint16_t diag_ch_df_start(uint16_t len);   /* F5:B502  기능(7DF) 요청 버퍼 */
void diag_ch_df_done(void);                /* F5:B552 */

/* 원본 표 FD:70F4–72E4: 세션 전환(70F4), SID 번호(7100), 서비스 행(713F), 콜백(71D9), 처리기 행(71E5), 하위 기능(72DF) */
#define DIAG_ROM_BASE 0x70F4u
#define DIAG_ROM_END  0x72E5u
extern const uint8_t diag_rom[DIAG_ROM_END - DIAG_ROM_BASE];
typedef void (*diag_handler)(uint16_t arg);
extern const diag_handler diag_handlers[25];      /* FD:71EB 처리기 행 +6 */
typedef void (*diag_callback)(uint8_t code);
extern const diag_callback diag_callbacks[3];     /* FD:71D9 */
extern const uint32_t diag_handler_orig[25];      /* 위 표가 옮긴 원본 주소 (시험용) */
extern const uint32_t diag_callback_orig[3];

#endif
