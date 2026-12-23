/* 주차 상태 기계의 RAM (park_mem.h) */
#include "nv_mem.h"
#include "park.h"
#include "park_mem.h"
#include "spas_ext.h"

/* 처음 값이 0 이 아닌 곳 (원본의 초기화 표가 넣는다). lim 은 사양을 읽으면 바뀐다 */
park_ram_t park_ram = { .hmi1 = { 0xFF }, .lim = { 0x0A, 0x07, 0x05, 0x28, 0x27, 0x10, 0xD8, 0xF0, 0x0A, 0x00, 0x0A, 0x03 } };
int16_t park_stale[5];

typedef struct { uint16_t lo, n; uint8_t *p; } seg;
static const seg park_seg[] = {              /* 주소 차례 */
#define X(a, n, name) { 0x##a, n, park_ram.name },
	PARK_RAM_LIST(X)
#undef X
}, mod_seg[] = {
#define X(a, n) { 0x##a, n, mod_ram.r##a },
	MOD_RAM_LIST(X)
#undef X
};
#define N(t) (sizeof t / sizeof t[0])
static uint8_t *look(const seg *t, unsigned n, uint16_t a)
{
	unsigned lo = 0;
	while (n > 1) { unsigned h = n / 2; if (a >= t[lo + h].lo) { lo += h; n -= h; } else n = h; }
	return a >= t[lo].lo && a - t[lo].lo < t[lo].n ? t[lo].p + (a - t[lo].lo) : 0;
}
uint8_t *park_find(uint16_t a)
{
	uint8_t *p = look(mod_seg, N(mod_seg), a);
	return p ? p : look(park_seg, N(park_seg), a);
}
uint8_t *park_none(uint16_t a)
{
	static uint8_t none[128];
	uint8_t *p = park_find(a);
	if (!p) p = a >= NV_IMG_LO && a < NV_IMG_HI ? nv_mem(a) : geo_rom_find(a);
	if (p) return p;
	spas_bgnd(0xD1AA0000u | a);
	return none;
}
uint16_t km_at(const uint8_t *p)
{
	uintptr_t v = (uintptr_t)p;
	if (!p) return 0;
	for (unsigned i = 0; i < N(mod_seg); i++) if (v >= (uintptr_t)mod_seg[i].p && v < (uintptr_t)mod_seg[i].p + mod_seg[i].n) return (uint16_t)(mod_seg[i].lo + (v - (uintptr_t)mod_seg[i].p));
	for (unsigned i = 0; i < N(park_seg); i++) if (v >= (uintptr_t)park_seg[i].p && v < (uintptr_t)park_seg[i].p + park_seg[i].n) return (uint16_t)(park_seg[i].lo + (v - (uintptr_t)park_seg[i].p));
	spas_bgnd(0xD1AC0000u);
	return 0;
}
uint8_t *km_off(const uint8_t *p, int off)
{
	static uint8_t zero[4];
	uint8_t *q = park_find((uint16_t)(km_at(p) + off));
	if (q) return q;
	zero[0] = zero[1] = zero[2] = zero[3] = 0;
	return zero;
}
