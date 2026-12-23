/* 시험용: RAM 을 원본 주소 그대로 한 줄로 둔다 (제품은 park_mem.h) */
#define km km_real
#define kb kb_real
#define kw kw_real
#define kl kl_real
#define ksb ksb_real
#define ksw ksw_real
#define ksl ksl_real
#define kset kset_real
#define kclr kclr_real
#define kput kput_real
#include "park_mem.h"
#undef km
#undef kb
#undef kw
#undef kl
#undef ksb
#undef ksw
#undef ksl
#undef kset
#undef kclr
#undef kput
#define FLT ((uint8_t *)0x200000010000ull)     /* 같은 64K 를 앞뒤로 세 번 이어 붙여 주소가 되감기는 것도 원본과 같게 한다 */
static inline uint8_t *km(uint16_t a) { return FLT + a; }
static inline uint8_t kb(uint16_t a) { return *km(a); }
static inline uint16_t kw(uint16_t a) { return b16(km(a)); }
static inline int32_t kl(uint16_t a) { return b32(km(a)); }
static inline void ksb(uint16_t a, uint8_t v) { *km(a) = v; }
static inline void ksw(uint16_t a, uint16_t v) { b16s(km(a), v); }
static inline void ksl(uint16_t a, int32_t v) { b32s(km(a), v); }
static inline void kset(uint16_t a, uint8_t m) { *km(a) |= m; }
static inline void kclr(uint16_t a, uint8_t m) { *km(a) &= (uint8_t)~m; }
static inline void kput(uint16_t a, uint8_t m, int on) { if (on) kset(a, m); else kclr(a, m); }
static inline uint16_t flat_at(const uint8_t *p) { return p ? (uint16_t)(p - FLT) : 0; }
#define km_at flat_at
#include "geo_math.h"
#ifndef GEO_ROM_C
#define geo_rom(a) ((const uint8_t *)FLT + (uint16_t)(a))
#endif
