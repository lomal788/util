/* 진단 RAM (원본 주소 그대로) — diag_tp.c, diag_svc.c 가 같이 쓴다
 *
 * 원본 진단 코드는 RAM 안의 구조체를 16비트 주소로 서로 가리킨다(채널 2E16, 인자 2CF3, 요청 버퍼 2D15, 송신 버퍼 36A3 …).
 * 그 뜻을 그대로 두려고 진단 RAM 을 원본 주소의 바이트 블록으로 두고 m8/m16/w8/w16 으로 읽고 쓴다.
 * 16비트 값은 원본처럼 큰 끝(big-endian)이다. 블록 밖 주소는 dmem 이 CAN 버퍼(3676–3713)로 보낸다.
 *   2CEA–2E23  서비스 분배·세션·채널 (F5:B2D9–BFE3). 2D15–2E13 은 요청·응답 버퍼
 *   2E58–2E7C  ISO-TP (F6:922E–9C1E), 2E7B 기능 주소 표시, 2E7C 85 진입 단계
 *   1000       부트로더 진입 표시(85 → A5A5), 100A 앱 표시(11 01 → 0)
 *   2E38–2E42  3B 뒤처리 자료: B1 의 네 값, 새 사양 부호 3바이트, B0·BB 자료 주소
 *   11A3–11A7  3B 뒤처리 요청(F6:895E 가 읽는다), 11A8 사양 부호 바꾸기 상태
 *   11AA       30 출력 시험 (0 꺼짐, 1 켬, 2 끔)
 *   11AB–11B4  27: 시드 4바이트, (11AF 안 씀), 11B0 b1 풀림 b5 시드 내줌, 11B1 남은 횟수, 11B3 지연(F6:A38D 가 줄인다). 2E7A 시드 하위 기능
 */
#ifndef SPAS_DIAG_MEM_H
#define SPAS_DIAG_MEM_H

#include <stdint.h>

#define DIAG_SVC_LO 0x2CEAu
#define DIAG_SVC_HI 0x2E24u
#define DIAG_TP_LO  0x2E58u
#define DIAG_TP_HI  0x2E7Du

extern uint8_t diag_svc_ram[DIAG_SVC_HI - DIAG_SVC_LO];
extern uint8_t diag_tp_ram[DIAG_TP_HI - DIAG_TP_LO];
extern uint8_t diag_boot_flag[2];  /* 1000 */
extern uint8_t diag_app_flag[4];   /* 100A 100C  켜져 있던 표시: C3A5, C814 (F9:8F0F) */
extern uint8_t diag_jobs[6];       /* 11A3–11A8 */
extern uint8_t diag_wr_ram[11];    /* 2E38–2E42 */
extern uint8_t diag_io_ram[1];     /* 11AA */
extern uint8_t diag_sec_ram[10];   /* 11AB–11B4 */

uint8_t *dmem(uint16_t a);         /* 원본 로컬 주소 → 저장 위치 */

static inline uint8_t m8(uint16_t a) { return *dmem(a); }
static inline uint16_t m16(uint16_t a) { return (uint16_t)(*dmem(a) << 8 | *dmem((uint16_t)(a + 1u))); }
static inline void w8(uint16_t a, uint8_t v) { *dmem(a) = v; }
static inline void w16(uint16_t a, uint16_t v) { *dmem(a) = (uint8_t)(v >> 8); *dmem((uint16_t)(a + 1u)) = (uint8_t)v; }
static inline void mset(uint16_t a, uint8_t m) { *dmem(a) |= m; }
static inline void mclr(uint16_t a, uint8_t m) { *dmem(a) &= (uint8_t)~m; }

#endif
