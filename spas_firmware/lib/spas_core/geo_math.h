/* 원본과 비트까지 같은 정수 계산 (탐지·조향이 쓴다)
 *
 * 원본에는 부동소수점이 없다. 32비트 더하기·곱하기는 넘치면 아래 32비트만 남고, 나눗셈은 0 쪽으로 자른다.
 * 0 으로 나눌 때의 값은 원본 명령·라이브러리의 것이다: 16비트 IDIV·IDIVS 는 몫 FFFF·나머지 = 나뉘는 수, 32비트(FD:4ED4 4EC6 4ECD)는 나뉘는 수 그대로.
 */
#ifndef SPAS_GEO_MATH_H
#define SPAS_GEO_MATH_H

#include <stdint.h>

static inline int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static inline int32_t sub32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }
static inline int32_t mul32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a * (uint32_t)b); }
/* 미는 수는 한 바이트다. 32 이상이면 다 밀려 나간다 */
static inline int32_t shl32(int32_t a, uint8_t n) { return n > 31 ? 0 : (int32_t)((uint32_t)a << n); }
static inline uint32_t shr32(uint32_t a, uint8_t n) { return n > 31 ? 0 : a >> n; }
static inline int32_t sar32(int32_t a, uint8_t n) { return a >> (n > 31 ? 31 : n); }
static inline uint8_t min8(uint8_t a, uint8_t b) { return a < b ? a : b; }

static inline uint16_t udiv16(uint16_t a, uint16_t b) { return b ? (uint16_t)(a / b) : 0xFFFF; }
static inline uint16_t umod16(uint16_t a, uint16_t b) { return b ? (uint16_t)(a % b) : a; }
static inline int16_t sdiv16(int16_t a, int16_t b) { return b ? (int16_t)(a / b) : -1; }      /* −32768 / −1 = −32768 */
static inline int32_t div32(int32_t a, int32_t b) { return b == 0 ? a : b == -1 ? (int32_t)(0u - (uint32_t)a) : a / b; }
static inline uint32_t udiv32(uint32_t a, uint32_t b) { return b ? a / b : a; }
static inline uint32_t umod32(uint32_t a, uint32_t b) { return b ? a % b : a; }

uint16_t isqrt32(uint32_t v);          /* FD:4BC7 √v 의 정수 부분 */

/* 포인터로 넘겨받은 값: 큰 끝 바이트 줄 */
static inline uint16_t b16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static inline int32_t b32(const uint8_t *p) { return (int32_t)((uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]); }
static inline void b16s(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static inline void b32s(uint8_t *p, int32_t v) { p[0] = (uint8_t)((uint32_t)v >> 24); p[1] = (uint8_t)((uint32_t)v >> 16); p[2] = (uint8_t)((uint32_t)v >> 8); p[3] = (uint8_t)v; }

/* ROM 표 (원본 FD 쪽 주소). geo_rom.c */
uint8_t *geo_rom(uint16_t a);          /* 읽기만 한다 */
uint8_t *geo_rom_find(uint16_t a);     /* 표에 없으면 0 */

#endif
