/* spas_core 바깥 경계 (아직 옮기지 않은 원본 함수)
 *
 * CAN 계층(can_drv, can_net)이 부르는 원본 함수 가운데 CAN 바깥에 있는 것들이다. 함수 이름 뒤 주석이 원본 주소다.
 * 지금은 spas_ext_stub.c 가 대역이다: 부른 순서와 인자를 기록하고, 정해 둔 값을 돌려준다.
 * 각 기능을 옮기면 그 함수를 실제 구현으로 바꾸고 대역에서 뺀다 (notes/can_map.md).
 */
#ifndef SPAS_EXT_H
#define SPAS_EXT_H

#include <stdint.h>

/* 옮긴 것 */
#include "cfg.h"        /* E0·E7·E3 사양 값 */
#include "dem.h"        /* F0 진단 이벤트 */
#include "diag_dtc.h"   /* F6 14·17·18, F4:A152 정지 화면, F1 운전 주기 */
#include "diag_sec.h"   /* F6 27 */
#include "diag_io.h"    /* F6 30, F9:A6FC A746 */
#include "diag_id.h"    /* F9·F7·F6 1A·21·3B, F9:A697 */
#include "nv.h"         /* F6 비휘발 저장 */
#include "pas.h"        /* F9·F6·F5·E1·F4 전압, PAS 모드·경고 */

/* ---- 스케줄러 슬롯(slots.c)과 앱 초기화(spas.c)가 부르는 아직 옮기지 않은 모듈의 진입점. 모두 인자·반환값이 없다.
 * 모듈을 옮기면 목록에서 빼고 진짜 함수를 slots.c·spas.c 의 그 자리에 넣는다 */
#define SPAS_EXT_SLOTS(X) \
	X(f3_8b16, 0x7CCB16u)   /* F3:8B16  공통. F7:8E71 */ \
	X(f8_82e9, 0x7E02E9u)   /* F8:82E9  공통 */ \
	X(f6_a832, 0x7DA832u)   /* F6:A832  슬롯 0·2 */ \
	X(f3_8b1b, 0x7CCB1Bu)   /* F3:8B1B  슬롯 0·2. F3:8258 87D7 */ \
	X(f7_b90d, 0x7DF90Du)   /* F7:B90D  슬롯 1 */ \
	X(f8_8389, 0x7E0389u)   /* F8:8389  슬롯 1. F8:80E2 */ \
	X(f1_882e, 0x7C482Eu)   /* F1:882E  슬롯 1. 주차 (F9:8001 이 부른다) */ \
	X(f9_a996, 0x7E6996u)   /* F9:A996  슬롯 1. 조향 시험 F9:A861 A8A4 A948 */ \
	X(f1_8dce, 0x7C4DCEu)   /* F1:8DCE  슬롯 2. 주차 단계 1 부터 (F9:8012 → park_8dce) */ \
	X(f1_9587, 0x7C5587u)   /* F1:9587  슬롯 3. 주차 (F9:8023) */ \
	X(f3_8b24, 0x7CCB24u)   /* F3:8B24  슬롯 3 */ \
	X(f9_95f0, 0x7E55F0u)   /* F9:95F0  슬롯 3 */ \
	X(f2_8042, 0x7C8042u)   /* F2:8042  슬롯 3 */ \
	X(f8_b516, 0x7E3516u)   /* F8:B516  슬롯 4. 조향 경로 */ \
	X(e2_844b, 0x78844Bu)   /* E2:844B  슬롯 4 */ \
	X(e2_85b9, 0x7885B9u)   /* E2:85B9  슬롯 5 */ \
	X(f7_ab55, 0x7DEB55u)   /* F7:AB55  슬롯 5 */ \
	X(f9_b177, 0x7E7177u)   /* F9:B177  슬롯 5 */ \
	X(f5_9df5, 0x7D5DF5u)   /* F5:9DF5  슬롯 6 */ \
	X(f4_9029, 0x7D1029u)   /* F4:9029  슬롯 6 */ \
	X(f7_81b6, 0x7DC1B6u)   /* F7:81B6  슬롯 7. 조향각 계산 */ \
	X(f7_b949, 0x7DF949u)   /* F7:B949  슬롯 13 */ \
	X(f8_838e, 0x7E038Eu)   /* F8:838E  슬롯 13 */ \
	X(f4_a604, 0x7D2604u)   /* F4:A604  슬롯 13. 켠 뒤 한동안 센 다음 통신 DTC 마스크를 켠다 */ \
	X(f7_b865, 0x7DF865u)   /* F7:B865  초기화 */ \
	X(f8_82b1, 0x7E02B1u)   /* F8:82B1  초기화 */ \
	X(f1_87a2, 0x7C47A2u)   /* F1:87A2  초기화 */ \
	X(e3_809b, 0x78C09Bu)   /* E3:809B  초기화 */
#define X(n, g) void n(void);
SPAS_EXT_SLOTS(X)
#undef X
void f3_8a8b(uint8_t b, uint8_t s);           /* F3:8A8B  초기화. B = 74, 스택 = 5D */

/* ---- 켤 때·사양을 다시 읽을 때의 다른 모듈 */
void up_84ab(void);                           /* F8:84AB  사양을 다시 읽은 뒤 다른 모듈의 값 다시 읽기 */

/* ---- 표시등 구동 (F9:B09B, 슬롯 5 의 E1:81AD 가 먼저 부른다): 361D 361C 의 모양을 PTP b7 b6 로 내고 전류를 본다 */
void f9_b09b(void);

/* ---- 주차: 옮기지 않은 모듈 아홉(F2 E2 F8 F9:B365 F5:A611 F7:8313 F6:ACFE F7:ACEC F4:9A57)이 모두 준비됐나. 대역의 처음 값은 1(기다리지 않는다) */
uint8_t f7_b8b2(void);

/* ---- 소리 구동 (F3·F7). [1183] = 1 인 사양에서만 거리 소리를 직접 낸다 */
void f3_8b61(uint8_t on);                     /* F3:8B61  공통: 전원이 정상인가 */
void f3_8b7a(void);                           /* F3:8B7A  전원이 꺼져 멈춤 (8B8F, 8BEE 와 함께) */
void f3_8b88(void);                           /* F3:8B88  고장 소리 */
void f3_8b8f(void);                           /* F3:8B8F */
void f3_8bd5(uint8_t n);                      /* F3:8BD5  안내 소리 n (0 켤 때) */
void f3_8bee(void);                           /* F3:8BEE */
void f3_8bf5(uint8_t rear, uint8_t front);    /* F3:8BF5  거리 소리: 거리 cm, 0 이어서, FF 없음 */
uint8_t f3_8e65(void);                        /* F3:8E65  0 아니면 소리가 나는 중 */
uint8_t f3_8e76(void);                        /* F3:8E76 */

/* ---- 타이머: 원본 TCNT(0044) 16비트. 1 = 2 µs */
uint16_t spas_tcnt(void);
uint16_t spas_tcnt_model(uint16_t v);         /* NV 의 가상 시각 v 를 그대로 돌려준다. 시험이 원본의 TCNT 를 넣어 둔 때만 그 값 */

/* ---- 진단이 부르는 다른 모듈 */
uint8_t diag_stream_copy(uint16_t ch, uint16_t dst, uint8_t n); /* F5:BF3C  응답 이어 붙이기(이 펌웨어에서는 닿지 않음) */
void f3_8cd1(uint8_t v);                      /* F3:8CD1  30 00 07 01: 출력 시험 켜기, v = 세기(cfg_ac48). [26F3] = 1, F7:888F 까지 */
void f3_8cf5(void);                           /* F3:8CF5  30 00 07 00: 출력 시험 끄기. [26F3] = 1, F7:883D 까지 */
void f3_8d5e(void);                           /* F3:8D5E  시험 끝: [26F3] = 0, 원래 출력 상태로 */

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
void up_9b4e(void);                           /* F4:9B4E */
void up_8236(void);                           /* F8:8236 */

/* ---- 초음파가 부르는 주차 공간 판정 (E2 → F3). 옆 센서 한 번 쏠 때마다: n = 0–3(센서 0 F 10 1F), 첫 에코 줄 [164E](10바이트)와
 * 이웃 줄 [1644], 그 폭 [1656 1657]·[164C 164D], t0 이 넘친 수, t0 */
void up_park_echo(uint8_t n, uint32_t widths, uint16_t wraps, uint16_t t0);   /* E2:8E99 8EB8 8ED7 8EF6 */

/* ---- 원본 BGND(디버그 정지) 자리. 에뮬레이터는 기록하고 다음 명령으로 간다. 같은 동작을 한다 */
void spas_bgnd(uint32_t gaddr);
/* 원본 제자리 루프 F4:AC99·AC9B (BRA *): 워치독 리셋을 기다린다.
 * 진단은 F4:AC99(ISO-TP 원인 코드), F6:9C23(F6:9C1F 확인 실패), F6:A2E5(11 01), F6:A3CA(85) 에서 멈춘다.
 * spas_hang 은 spas_hang.c 에 있고 돌아오지 않는다. 그 안에서 먼저 spas_hang_enter 를 부른다(대역은 기록, 시험은 빠져나옴). */
void spas_hang(uint32_t gaddr);
void spas_hang_info(uint32_t gaddr, uint32_t info);   /* info: F4:AC99 은 B(원인 코드), F6:9C1F 는 코드 << 16 | 줄 */
void spas_hang_enter(uint32_t gaddr, uint32_t info);

#endif
