/* spas_ext.h 의 대역 조작 API (시험용). 함수 키는 원본 글로벌 주소다(F0:BC28 → 0x7C3C28). */
#ifndef SPAS_EXT_STUB_H
#define SPAS_EXT_STUB_H

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>

#define EXT_F5_BF3C 0x7D7F3Cu   /* a = 채널, b = 대상 << 8 | 길이 */
#define EXT_F3_8A8B 0x7CCA8Bu   /* a = B, b = 스택 */
#define EXT_F3_8CD1 0x7CCCD1u   /* a = B */
#define EXT_F3_8CF5 0x7CCCF5u
#define EXT_F3_8D5E 0x7CCD5Eu
#define EXT_E2_8E99 0x788E99u   /* + 1F × n */
#define EXT_F4_AC9B 0x7D2C9Bu   /* spas_hang: a = 멈춘 주소, b = info */
#define EXT_F9_911B 0x7E511Bu
#define EXT_F9_911A 0x7E511Au
#define EXT_F9_911E 0x7E511Eu
#define EXT_E3_6XX  0x78C000u   /* up_6xx_build: a = n */
#define EXT_F8_B8C1 0x7E38C1u
#define EXT_E2_85DD 0x7885DDu
#define EXT_E2_87A3 0x7887A3u
#define EXT_E2_87AE 0x7887AEu
#define EXT_E2_8619 0x788619u   /* a = B */
#define EXT_F5_9F0B 0x7D5F0Bu
#define EXT_F5_9FB4 0x7D5FB4u
#define EXT_F5_A059 0x7D6059u
#define EXT_F4_9319 0x7D1319u
#define EXT_E7_BD61 0x79FD61u
#define EXT_F9_95D4 0x7E55D4u
#define EXT_READY   0xD0000000u  /* up_ready: a = 표시 주소 (기록하지 않는다) */
#define EXT_F3_8B61 0x7CCB61u   /* a = B */
#define EXT_F3_8B7A 0x7CCB7Au
#define EXT_F3_8B88 0x7CCB88u
#define EXT_F3_8B8F 0x7CCB8Fu
#define EXT_F3_8BD5 0x7CCBD5u   /* a = B */
#define EXT_F3_8BEE 0x7CCBEEu
#define EXT_F3_8BF5 0x7CCBF5u   /* a = B, b = 스택 */
#define EXT_F3_8E65 0x7CCE65u
#define EXT_F3_8E76 0x7CCE76u
#define EXT_BGND    0xB6000000u /* a = BGND 주소 */

typedef struct {
	uint32_t fn;   /* 원본 글로벌 주소 */
	uint32_t a, b; /* 인자 */
} ext_call;

#define EXT_LOG_MAX 4096

void ext_stub_hang_escape(jmp_buf *jb);           /* 시험만: spas_hang 에서 longjmp 로 빠져나온다. NULL 이면 정말 멈춘다 */
void ext_stub_reset(void);                       /* 기록·돌려줄 값 초기화 (911B = 1, 나머지 0) */
void ext_stub_ret(uint32_t fn, uint32_t value);  /* 그 함수가 돌려줄 값 */
void ext_stub_tcnt_push(uint16_t v);             /* spas_tcnt 가 차례로 돌려줄 값. 비면 hal_time_us()/2 */
int ext_stub_tcnt_left(void);                    /* 넣어 둔 TCNT 가운데 안 읽은 수, 음수는 모자란 수 (원본과 읽은 횟수가 같은지) */
int ext_stub_model_err(void);                    /* NV 의 가상 시각이 넣어 둔 TCNT 와 가장 많이 벌어진 값 (TCNT 단위, 256 을 넘으면 믿을 수 없다) */
void ext_stub_model_from(uint16_t v, uint16_t r); /* 견주기 시작점: 가상 시각 v 가 원본 시각 r 에 해당한다. 안 정하면 첫 읽기 */
extern void (*ext_stub_hook)(uint32_t fn);       /* 시험만: 대역이 불릴 때마다. 원본의 그 모듈이 바꾼 RAM 을 넣어 주는 자리 */
extern int ext_ready_ram;                         /* 시험만: 1 이면 up_ready 가 그 RAM 표시 == 1 을 답한다 (처음은 0 = 늘 1) */
void ext_stub_6xx(uint8_t n, const uint8_t d[8]);
const ext_call *ext_stub_log(size_t *n);
void ext_stub_log_clear(void);

#endif
