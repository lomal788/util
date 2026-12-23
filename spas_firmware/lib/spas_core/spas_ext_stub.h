/* spas_ext.h 의 대역 조작 API (시험용). 함수 키는 원본 글로벌 주소다(F0:BC28 → 0x7C3C28). */
#ifndef SPAS_EXT_STUB_H
#define SPAS_EXT_STUB_H

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>

#define EXT_F4_AC9B 0x7D2C9Bu   /* spas_hang: a = 멈춘 주소, b = info */
#define EXT_F9_911E 0x7E511Eu   /* comm_error: a = 코드 (spas_note) */
#define EXT_BGND    0xB6000000u /* a = BGND 주소 */

typedef struct {
	uint32_t fn;   /* 원본 글로벌 주소 */
	uint32_t a, b; /* 인자 */
} ext_call;

#define EXT_LOG_MAX 4096

void ext_stub_hang_escape(jmp_buf *jb);           /* 시험만: spas_hang 에서 longjmp 로 빠져나온다. NULL 이면 정말 멈춘다 */
void ext_stub_reset(void);                       /* 기록 초기화 */
void ext_stub_tcnt_push(uint16_t v);             /* spas_tcnt 가 차례로 돌려줄 값. 비면 hal_time_us()/2 */
void ext_stub_tcnt_clear(void);
int ext_stub_tcnt_split(uint16_t *v);
uint16_t ext_stub_tcnt_take(void);               /* 넣어 둔 것을 비우고 첫 값을 준다: CAN 프레임의 수신 시각. 원본 F4:A9F2 가 곧이어 다시 읽은 윗바이트가 다르면 그쪽(1 = 2 µs 차이) */
int ext_stub_tcnt_left(void);                    /* 넣어 둔 TCNT 가운데 안 읽은 수, 음수는 모자란 수 (원본과 읽은 횟수가 같은지) */
int ext_stub_model_err(void);                    /* NV 의 가상 시각이 넣어 둔 TCNT 와 가장 많이 벌어진 값 (TCNT 단위, 256 을 넘으면 믿을 수 없다) */
int ext_stub_model_last(void);                   /* 마지막 읽기에서 가상 시각 - 넣어 둔 시각 */
void ext_stub_model_from(uint16_t v, uint16_t r); /* 견주기 시작점: 가상 시각 v 가 원본 시각 r 에 해당한다. 안 정하면 첫 읽기 */
const ext_call *ext_stub_log(size_t *n);
int ext_stub_log_lost(void);                     /* 1 = 기록 칸이 모자라 뒤의 것을 버렸다 */
void ext_stub_log_clear(void);

#endif
