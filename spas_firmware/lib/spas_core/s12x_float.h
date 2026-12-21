/* 원본 Cosmic float 함수(FD 페이지) 대응. IEEE 단정도 비트 형식이 같다.
 * - FD:50B1 u16 → float, FD:4E60 float → long(0 쪽으로 자름, |x| < 1 이면 0, 지수 ≥ 55 이면 0, 음수는 부호 반전)
 * - FD:4DE3 곱, FD:4D5D 나눗, FD:4C64 덧셈: C float 연산을 쓴다. 쓰는 곳(1F1 차속)의 입력 전체를 에뮬레이터와 비교해 같음을 확인했다.
 */
#ifndef SPAS_S12X_FLOAT_H
#define SPAS_S12X_FLOAT_H

#include <stdint.h>
#include <string.h>

typedef float s12x_f32;

#define S12X_F_0   0.0f    /* FD:70D1 */
#define S12X_F_1   1.0f    /* FD:70D5 */
#define S12X_F_8   8.0f    /* FD:70D9 */
#define S12X_F_100 100.0f  /* FD:70DD */

static inline s12x_f32 s12x_u16tof(uint16_t v) { return (s12x_f32)v; }
static inline s12x_f32 s12x_fmul(s12x_f32 a, s12x_f32 b) { return a * b; }
static inline s12x_f32 s12x_fdiv(s12x_f32 a, s12x_f32 b) { return a / b; }
static inline s12x_f32 s12x_fadd(s12x_f32 a, s12x_f32 b) { return a + b; }

static inline int32_t s12x_ftol(s12x_f32 f)
{
	uint32_t u;
	memcpy(&u, &f, 4);
	int e = (int)((u >> 23) & 0xFF) - 127;
	if ((u & 0x7FFFFFFFu) == 0 || e < 0 || e >= 55) return 0;
	uint64_t m = (u & 0x7FFFFFu) | 0x800000u;
	uint32_t r = (uint32_t)(e >= 23 ? (m << (e - 23)) : (m >> (23 - e)));
	if (u & 0x80000000u) r = (uint32_t)-r;
	return (int32_t)r;
}

#endif
