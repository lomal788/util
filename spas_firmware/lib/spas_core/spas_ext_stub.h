/* spas_ext.h 의 대역 조작 API (시험용). 함수 키는 원본 글로벌 주소다(F0:BC28 → 0x7C3C28). */
#ifndef SPAS_EXT_STUB_H
#define SPAS_EXT_STUB_H

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>

#define EXT_F9_85B5 0x7E45B5u
#define EXT_F7_B74D 0x7DF74Du
#define EXT_F6_A08A 0x7DA08Au
#define EXT_F6_A1B8 0x7DA1B8u
#define EXT_F6_8894 0x7D8894u
#define EXT_F5_BF3C 0x7D7F3Cu   /* a = 채널, b = 대상 << 8 | 길이 */
#define EXT_F6_9BF2 0x7D9BF2u
#define EXT_F6_9B50 0x7D9B50u
#define EXT_F9_A697 0x7E6697u   /* a = B */
#define EXT_E1_82DE 0x7842DEu   /* a = B */
#define EXT_E1_82FA 0x7842FAu   /* a = B */
#define EXT_F6_8506 0x7D8506u
#define EXT_F6_829C 0x7D829Cu
#define EXT_F6_87E6 0x7D87E6u
#define EXT_F6_8433 0x7D8433u
#define EXT_F6_8349 0x7D8349u
#define EXT_F4_AC9B 0x7D2C9Bu   /* spas_hang: a = 멈춘 주소, b = info */
#define EXT_F9_911B 0x7E511Bu
#define EXT_F9_911A 0x7E511Au
#define EXT_F9_911E 0x7E511Eu
#define EXT_F9_A69F 0x7E669Fu
#define EXT_F9_A6E5 0x7E66E5u
#define EXT_F9_A68F 0x7E668Fu
#define EXT_E3_6XX  0x78C000u   /* up_6xx_build: a = n */
#define EXT_F4_9BC7 0x7D1BC7u
#define EXT_F4_9F70 0x7D1F70u
#define EXT_F4_9B4E 0x7D1B4Eu
#define EXT_F8_8236 0x7E0236u
#define EXT_F8_84AB 0x7E04ABu
#define EXT_F5_B231 0x7D7231u
#define EXT_F5_B290 0x7D7290u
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
void ext_stub_6xx(uint8_t n, const uint8_t d[8]);
const ext_call *ext_stub_log(size_t *n);
void ext_stub_log_clear(void);

#endif
