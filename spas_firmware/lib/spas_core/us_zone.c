/* 초음파 센서 거리 → 구역 거리 (원본 F8:9F37–AB7F, F2:8199–9F8B, F9:9CE9–9FDD, F7:9C4F A017 A0F1 A1ED A231)
 *
 * 줄 하나(센서 자리 16개)를 249C–24C0(결과)·24C1–254F(그 줄의 상태와 사양)로 옮겨 놓고 계산한 뒤 되돌린다. 뒤 25DF/26AB, 앞 2550/2686.
 * 자리 0–15 = 센서 거리(2472 +), 16–20 = 구역 다섯의 이웃 두 센서로 구한 수직 거리(2492 +). 구역 n 의 센서는 3n … 3n+3.
 * 줄에 나란한 벽인지는 F8:A826 이 이웃 센서 차이를 버스 모양(prof)과 견줘 비트로 준다.
 * 함수 이름 uz_XXXX 의 숫자는 원본 F2 쪽 주소다.
 */
#include <string.h>
#include "spas_ext.h"
#include "us.h"
#include "us_mem.h"

#define Z(i)    AT(0x2472, 2u * (i))      /* 자리 i 의 거리 */
#define NEAR(n) AT(0x1120, 3u * (n))      /* 구역 n: 두 센서 차이로 본 옆 위치(2) + 방향(b0) 등 */
#define POS(n)  AT(0x2444, 3u * (n))      /* 구역 n: 물체의 옆 위치(2) + 방향(b0) */
#define GRP(i)  ub(AT(0x6F2F, i))         /* 자리 → 거리 사양 번호 0–4 */
#define SIX(i)  ub(AT(0x6F75, i))         /* 24A0·24B0 칸 → 거리 사양 번호 */
#define ZF 0x24CCu                        /* b0 아주 가까움 b1 25EA/255B b2 가장 먼 거리 안 */

static uint8_t u8(unsigned v) { return (uint8_t)v; }
static uint16_t minw(uint16_t a, uint16_t b) { return a < b ? a : b; }
static uint16_t absd(uint16_t a, uint16_t b) { return (uint16_t)(a > b ? a - b : b - a); }
static uint16_t subsat(uint16_t a, uint16_t b) { return a > b ? (uint16_t)(a - b) : 0; }   /* F2:98D2 */
static void copy(uint16_t d, uint16_t s, uint16_t n) { for (uint16_t i = 0; i < n; i++) sb(AT(d, i), ub(AT(s, i))); }
static void zero(uint16_t a, uint16_t n) { for (uint16_t i = 0; i < n; i++) sb(AT(a, i), 0); }

/* ------------------------------------------------------------ 표 보간 (F7) */

/* F7:9C4F 반올림 나눗셈. 나누는 수 0 이면 FFFFFFFF */
static uint32_t div_round(uint32_t n, uint32_t d)
{
	if (d == 0) return 0xFFFFFFFFu;
	uint32_t q = n / d, r = n % d;
	if (q != 0xFFFFFFFFu && (uint32_t)(r << 1) >= d) q++;
	return q;
}

uint16_t us_interp(uint16_t x, uint16_t xs, uint16_t ys, uint16_t n)
{
	uint16_t lo = 0, hi = n ? (uint16_t)(n - 1u) : 0;                /* F7:A017 */
	if (uw(AT(xs, 0)) >= x) {
		hi = 0;
	} else if (uw(AT(xs, 2u * hi)) <= x) {
		lo = hi;
	} else {
		while ((uint16_t)(hi - lo) > 1) {
			uint16_t m = (uint16_t)(hi + lo) >> 1;
			if (uw(AT(xs, 2u * m)) <= x) lo = m;
			else hi = m;
		}
	}
	uint16_t x0 = uw(AT(xs, 2u * lo)), x1 = uw(AT(xs, 2u * hi)), y0 = uw(AT(ys, 2u * lo)), y1 = uw(AT(ys, 2u * hi));
	uint32_t y = y0;                                                 /* F7:A0F1 */
	if (x1 > x0 && x >= x0) {
		uint32_t t = (uint32_t)(uint16_t)(x - x0);
		if (y1 > y0) y += div_round(t * (uint32_t)(y1 - y0), (uint32_t)(x1 - x0));
		else y -= div_round(t * (uint32_t)(y0 - y1), (uint32_t)(x1 - x0));
	}
	return y > 0xFFFF ? 0xFFFF : (uint16_t)y;
}
uint16_t us_sqrt16(uint16_t v) { return us_interp(v, 0x781D, 0x791F, 0x81); }     /* √v × 256 */
static uint8_t root(uint16_t v) { return (uint8_t)((uint16_t)(us_sqrt16(v) + 0x80u) >> 8); }   /* F8:A955 */

/* ------------------------------------------------------------ 나란한 벽 (F8:A512–ABxx) */

static uint16_t near500(uint16_t v) { return v < 0x1F4 ? v : 0x7FFF; }

/* F8:A688 이어진 세 차이가 고르면(흔들림이 평균의 일정 비율 안) 그 셋의 비트를 켠다. 이미 켜져 있으면 두 배까지 봐준다 */
static uint16_t flat_bits(uint16_t prev, const uint16_t *b, uint8_t n)
{
	uint16_t w = 7, r = 0;
	if (n > 0xB) spas_bgnd(0x7E26A3u);
	for (uint8_t k = u8(n - 3u); k != 0; k--, w = (uint16_t)(w << 1), b++) {
		uint16_t lim = (prev & w) == w ? 0x3E : 0x1F;
		int16_t v0 = (int16_t)b[0], v1 = (int16_t)b[1], v2 = (int16_t)b[2], lo = v0 < v1 ? v0 : v1, hi = v0 < v1 ? v1 : v0;
		if (hi < v2) hi = v2;
		if (lo > v2) lo = v2;
		if (hi == 0x7FFF) continue;
		uint16_t range = (uint16_t)(hi - lo);
		if (range > 0x3200) continue;
		int16_t m = (int16_t)(uint16_t)(b[0] + b[1] + b[2]) / 3;
		uint16_t a = (uint16_t)(m < 0 ? -m : m);
		if (a >= 0x2A) {
			if (a < 0x180) a = (uint16_t)((uint16_t)((a + 0x80u) * 3u) >> 2);
			lim = (uint16_t)((uint32_t)(uint16_t)(a * lim) * 2u >> 8);
		}
		if (range <= lim) r |= w;
	}
	return r;
}

/* F8:A75B 비트마다 센다: 5단 아래로 내려가면 끄고 7단 위로 올라가면 켠다 */
static uint16_t flat_count(uint16_t prof, uint16_t cur, uint16_t cnt, uint16_t st)
{
	uint8_t off = ub(AT(prof, 0x1B)), on = ub(AT(prof, 0x1C)), k = u8(ub(AT(prof, 0x16)) - 1u);
	if (k > 0xA) spas_bgnd(0x7E2779u);
	for (uint16_t w = 1; k != 0; k--, w = (uint16_t)(w << 1), cnt++) {
		uint8_t c = ub(cnt);
		if (!(cur & w)) {
			if (c != 0) c--;
		} else if (c < ub(AT(prof, 0x1D))) {
			c++;
		}
		sb(cnt, c);
		if (c < off) st &= (uint16_t)~w;
		else if (c > on) st |= w;
	}
	return st;
}

/* prof: 0 버스 모양 11, B 센서 간격 10, 15 종류, 16 센서 수, 17 센서 비트, 19 간격 비트, 1B–1D 세는 문턱
 * st: 0 결과(센 뒤) 2 결과(이번) 4 세는 칸 10 E 이번 비트 10 센 뒤 비트 */
void us_flat_run(uint16_t prof, uint16_t st, uint16_t dist)
{
	uint16_t b[11], n = 0, mask = uw(AT(prof, 0x17)), cur, held, r0 = 0, r1 = 0;
	uint8_t cnt = ub(AT(prof, 0x16));
	sw(st, 0);
	sw(AT(st, 2), 0);
	if (ub(AT(prof, 0x15)) == 0) return;
	for (unsigned i = 0; i < 11; i++) {                              /* A512: 0, 교차 둘 중 가까운 것, 3, … */
		uint16_t s = AT(dist, 2u * (i / 2 * 3));
		b[i] = near500(i & 1 ? minw(uw(AT(s, 2)), uw(AT(s, 4))) : uw(s));
	}
	for (unsigned i = 0; i < 11; i++) {                              /* A5C0 */
		uint16_t p = ub(AT(prof, i));
		b[i] = 0x7FFF - p >= (int16_t)b[i] ? (uint16_t)(b[i] + p) : 0x7FFF;
	}
	for (unsigned i = 0; i < 11; i++) if (mask & (1u << i)) b[n++] = b[i];                     /* A589 */
	if (cnt > 0xB) spas_bgnd(0x7E2600u);
	for (uint8_t i = 0; i + 1 < cnt && i < 10; i++)                  /* A5F5 이웃 차이 */
		b[i] = b[i] == 0x7FFF || b[i + 1] == 0x7FFF ? 0x7FFF : (uint16_t)(b[i] - b[i + 1]);
	if (cnt > 0xB) spas_bgnd(0x7E2635u);
	for (uint8_t i = 0; i + 1 < cnt && i < 10; i++) {                /* A629 × 128 / 간격 */
		if (b[i] == 0x7FFF) continue;
		int neg = (int16_t)b[i] < 0;
		uint16_t a = (uint16_t)((neg ? 0u - b[i] : b[i]) << 7), d = ub(AT(prof, 0xBu + i));
		a = d ? (uint16_t)(a / d) : 0xFFFF;
		b[i] = neg ? (uint16_t)(0u - a) : a;
	}
	cur = flat_bits(uw(AT(st, 0xE)), b, cnt);
	held = flat_count(prof, cur, AT(st, 4), uw(AT(st, 0x10)));
	sw(AT(st, 0xE), cur);                                            /* A7C8: 센서가 없는 간격을 건너뛰어 자리를 편다 */
	sw(AT(st, 0x10), held);
	mask = uw(AT(prof, 0x19));
	for (uint16_t i = 0, v = 1; i < 10; i++) {
		if (!(mask & (1u << i))) continue;
		if (held & v) r0 |= (uint16_t)(1u << i);
		if (cur & v) r1 |= (uint16_t)(1u << i);
		v = (uint16_t)(v << 1);
	}
	sw(st, r0);
	sw(AT(st, 2), r1);
}

/* in: 앞 간격, 사이 간격, 가운데 간격, 모양 둘, 종류 0–4 */
void us_flat_init(const uint8_t in[6], uint16_t prof, uint16_t st)
{
	static const uint16_t kind[4][3] = { { 5, 0x19C, 0xCC }, { 7, 0x1FC, 0xFC }, { 9, 0x79F, 0x3CF }, { 0xB, 0x7FF, 0x3FF } };
	zero(st, 0x12);
	sb(AT(prof, 0x15), in[5]);
	if (in[5] < 1 || in[5] > 4) {
		zero(AT(prof, 0x15), 6);
	} else {
		sb(AT(prof, 0x16), u8(kind[in[5] - 1][0]));
		sw(AT(prof, 0x17), kind[in[5] - 1][1]);
		sw(AT(prof, 0x19), kind[in[5] - 1][2]);
	}
	if (ub(AT(prof, 0x15)) == 0) {
		zero(AT(prof, 0x1B), 3);
		return;
	}
	uint8_t t = u8(in[5] + 2u);
	sb(AT(prof, 0x1D), u8(0xEu * t));
	sb(AT(prof, 0x1B), u8(5u * t));
	sb(AT(prof, 0x1C), u8(7u * t));

	uint8_t p0 = in[3], p1 = in[4], top = p0 > p1 ? p0 : p1;          /* A8DB 범퍼 곡면 */
	uint8_t a = u8(top - p0), b = u8(top - p1), c = u8(top - (p1 >> 1));
	uint8_t d = u8(top - (p0 <= p1 ? ((p1 - p0) >> 1) + p0 : ((p0 - p1) >> 1) + p1));
	const uint8_t shape[11] = { a, d, b, c, top, top, top, c, b, d, a };
	for (unsigned i = 0; i < 11; i++) sb(AT(prof, i), shape[i]);

	uint16_t h = (uint16_t)(in[3] > in[4] ? in[3] - in[4] : in[4] - in[3]);                    /* A967 자동차 폭 쪽 간격 */
	uint8_t w0 = root((uint16_t)(in[0] * in[0] - h * h)) >> 1, w1 = root((uint16_t)(in[1] * in[1] - in[4] * in[4])) >> 1, w2 = in[2] >> 1;
	const uint8_t gap[10] = { w0, w0, w1, w1, w2, w2, w1, w1, w0, w0 };
	for (unsigned i = 0; i < 10; i++) sb(AT(prof, 0xBu + i), gap[i]);

	uint16_t mask = uw(AT(prof, 0x19));
	if (mask == 0x3FF) return;
	for (unsigned i = 0, j = 0; i < 11; i++)
		if (mask & (1u << i)) {
			sb(AT(prof, 0xBu + j), ub(AT(prof, 0xBu + i)));
			j++;
		}
}
uint16_t us_flat_front(void) { us_flat_run(0x12D2, 0x349C, 0x20AE); return uw(0x349C); }
uint16_t us_flat_rear(void) { us_flat_run(0x12F0, 0x348A, 0x208E); return uw(0x348A); }

/* ------------------------------------------------------------ 사양 → 거리 문턱 */

/* DE(222 cm) 넘는 사양 값은 10 cm 단위 */
void us_far_cm(uint16_t *v) { if (*v > 0xDE) *v = (uint16_t)(*v * 0xAu - 0x7D0u); }
static uint16_t far_cm(uint8_t v) { uint16_t w = v; us_far_cm(&w); return w; }

uint8_t us_zone_kind(uint16_t p)
{
	uint8_t k = ub(AT(p, 0xA)) != 0 ? 2 : ub(AT(p, 5)) != 0 ? 1 : 0;
	if (ub(AT(p, 9)) == 0) return k;
	if (k == 0) spas_bgnd(0x7E24FFu);
	return ub(AT(p, 8)) != 0 ? 5 : u8(k + 2u);
}

uint16_t us_zone_max(void)
{
	uint16_t m = 0;
	for (uint8_t i = 0; i < 5; i++) if (far_cm(ub(AT(0x15DD, i))) > m) m = far_cm(ub(AT(0x15DD, i)));
	for (uint8_t i = 0; i < 5; i++) if (far_cm(ub(AT(0x15CA, i))) > m) m = far_cm(ub(AT(0x15CA, i)));
	return m;
}

static uint8_t mid(uint8_t a, uint8_t b) { return u8((a + b) / 2u); }

/* 세 사양 s0–s2 와 덮어쓰는 사양 둘(o0 o1)로 문턱 다섯을 채운다 */
static void five(uint16_t out, const uint8_t s[3], uint8_t o0, uint8_t o1)
{
	uint16_t w[5];
	if (o0 != 0 || o1 != 0) {
		w[0] = far_cm(s[0]);
		w[1] = far_cm(o0 ? o0 : mid(s[1], s[0]));
		w[2] = far_cm(s[1]);
		w[3] = far_cm(o1 ? o1 : mid(s[2], s[1]));
		w[4] = far_cm(s[2]);
	} else {
		w[0] = far_cm(s[0]);
		w[2] = far_cm(s[1]);
		w[4] = far_cm(s[2]);
		w[1] = (uint16_t)(w[0] + w[2]) >> 1;
		w[3] = (uint16_t)(w[2] + w[4]) >> 1;
	}
	for (uint8_t i = 0; i < 5; i++) sw(AT(out, 2u * i), w[i]);
}

void us_zone_spec(uint16_t p, uint16_t out)
{
	uint8_t s[0x13];
	for (uint8_t i = 0; i < 0x13; i++) s[i] = ub(AT(p, i));
	for (uint8_t i = 0; i < 3; i++) sb(AT(out, 0x1Eu + i), s[8 + i]);
	for (uint8_t i = 0; i < 3; i++) {
		sb(AT(out, 0xFu + 2u * i), s[0xB + i]);
		sb(AT(out, 2u * i), s[i]);
		if (i == 2) break;
		sb(AT(out, 0x10u + 2u * i), mid(s[0xC + i], s[0xB + i]));
		sb(AT(out, 1u + 2u * i), mid(s[1 + i], s[i]));
	}
	five(AT(out, 5), &s[3], s[6], s[7]);
	five(AT(out, 0x14), &s[0xE], s[0x11], s[0x12]);
	sw(0x2460, us_zone_max());
}

/* ------------------------------------------------------------ 결과를 잠깐 붙드는 칸 (F9). 5바이트: 0 멀어짐 막는 시간 1 가까워짐 막는 시간 2 값 4 여유 */

static void hold_init(uint16_t p)
{
	sb(AT(p, 4), ub(0x679D));
	sw(AT(p, 2), 0xFFFF);
	sb(AT(p, 1), ub(0x67A1));
	sb(p, ub(0x67A0));
}
static void hold_init_all(uint16_t a, uint16_t b)
{
	for (uint8_t i = 0; i < 2; i++) hold_init(AT(a, 5u * i));
	for (uint8_t i = 0; i < 7; i++) hold_init(AT(b, 5u * i));
}

/* F9:9E6A. kind 1 막음 2 가까워짐 3 막음(멀어짐) 4 멀어짐 */
static uint16_t hold_step(uint16_t v, uint16_t p, uint8_t *kind, uint16_t old)
{
	uint16_t h = uw(AT(p, 2));
	uint8_t m = ub(0x679B), slack = ub(AT(p, 4));
	if (v < h) {
		*kind = 1;
		if (ub(AT(p, 1)) != 0 && m <= (uint16_t)(h - v)) return old;
		sw(AT(p, 2), v);
		*kind = 2;
		return v;
	}
	uint16_t lim = (uint16_t)(m + slack), d = (uint16_t)(v - h);
	if ((int16_t)m > (int16_t)lim) spas_bgnd(0x7E5EB9u);
	*kind = 3;
	if (slack > d) {
		*kind = 4;
		return old;
	}
	if (ub(p) != 0 && d >= lim) return old;
	sw(AT(p, 2), (uint16_t)(v - slack));
	*kind = 4;
	return v;
}

/* F9:9EF5 다음까지 막을 시간을 다시 건다. near = 가까운 구역 안 */
static void hold_timer(uint16_t p, uint8_t near, uint8_t kind)
{
	uint8_t up = kind == 2 || kind == 3 || kind == 4, dn = kind == 1 || kind == 2 || kind == 4;
	if (kind == 0) spas_bgnd(0x7E5EFAu);
	if (ub(0x67A1) > ub(0x679F)) spas_bgnd(0x7E5F04u);
	if (near == 1) {
		if (up) sb(AT(p, 1), ub(0x679F));
		if (dn) sb(p, ub(0x679E));
		sb(AT(p, 4), ub(0x679C));
		return;
	}
	if (up || ub(AT(p, 1)) > ub(0x67A1)) sb(AT(p, 1), ub(0x67A1));
	if (dn || ub(p) > ub(0x67A0)) sb(p, ub(0x67A0));
	sb(AT(p, 4), ub(0x679D));
}

static void hold_one(uint16_t p, uint16_t val, uint16_t old, uint8_t lim)
{
	uint8_t kind = 0;
	uint16_t v = hold_step(uw(val), p, &kind, uw(old));
	hold_timer(p, lim >= uw(AT(p, 2)), kind);
	sw(val, v);
}
void uz_hold(void)
{
	for (uint8_t i = 0; i < 2; i++) hold_one(AT(0x2522, 5u * i), AT(0x24AC, 2u * i), AT(uw(0x254E), 0x10u + 2u * i), ub(0x2530));
	for (uint8_t i = 0; i < 7; i++) hold_one(AT(0x24FF, 5u * i), AT(0x24B0, 2u * i), AT(uw(0x254E), 0x14u + 2u * i), ub(AT(0x252C, SIX(i))));
}

static void hold_tick(uint16_t p)
{
	if (ub(AT(p, 1)) != 0) sb(AT(p, 1), u8(ub(AT(p, 1)) - 1u));
	if (ub(p) != 0) sb(p, u8(ub(p) - 1u));
}
void uz_hold_time(void)
{
	for (uint8_t i = 0; i < 2; i++) { hold_tick(AT(0x25B1, 5u * i)); hold_tick(AT(0x2640, 5u * i)); }
	for (uint8_t i = 0; i < 7; i++) { hold_tick(AT(0x258E, 5u * i)); hold_tick(AT(0x261D, 5u * i)); }
}

/* ------------------------------------------------------------ F2 */

/* 1.024 ms 단위 시간이 100 모일 때마다 구역 시계 여섯을 올린다 */
void us_zone_time(uint8_t dt)
{
	uint16_t t = (uint16_t)(dt + ub(0x245D));
	while (t > 0x64) {
		t = (uint16_t)(t - 0x64u);
		for (uint8_t i = 0; i < 6; i++) {
			uint16_t p = uw(AT(0x6F7C, 2u * i));
			if (ub(p) != 0xFF) sb(p, u8(ub(p) + 1u));
		}
		uz_hold_time();
	}
	sb(0x245D, u8(t));
}

/* F2:9E68 두 비트씩 → 24C0 의 일곱 비트. 켜는 조건과 끄는 조건이 달라 그 사이는 앞 값 */
static void group_bits(void)
{
	uint8_t b = ub(0x24BF), v = (uint8_t)((ub(0x24C0) & 0x80) | (ub(AT(uw(0x254E), 0x24)) & 0x7F));
	uint8_t p0 = (b & 3) == 3, p1 = (b & 6) == 6, p2 = (b & 0xC) == 0xC, p3 = (b & 0x18) == 0x18;
	const uint8_t on[7] = { p0, p0 | p1, p0 | p1 | p2, p1 | p2, p1 | p2 | p3, p2 | p3, p3 };
	static const uint8_t any[7] = { 3, 7, 7, 0xE, 0xE, 0x1C, 0x18 };      /* 셋째는 F 가 아니라 7 이다 */
	for (uint8_t i = 0; i < 7; i++) {
		if (on[i]) v |= (uint8_t)(1u << i);
		else if (!(b & any[i])) v &= (uint8_t)~(1u << i);
	}
	sb(0x24C0, v);
}
void uz_9e68(void) { group_bits(); }

uint8_t us_flat_near(uint16_t d)
{
	uint16_t v = 0;
	for (uint8_t i = 0; i < 5; i++) if (d >> 2 * i & 3) v |= (uint16_t)(1u << i);
	sw(0x24BE, v);
	group_bits();
	return ub(0x24C0) & 0x7F;
}

void uz_8208(void)
{
	if (ub(0x254C) != 0) return;
	if (uw(0x2480) != 0xFFFF) spas_bgnd(0x7C8213u);
	if (uw(0x2482) != 0xFFFF) spas_bgnd(0x7C821Bu);
	if (uw(0x2474) != 0xFFFF && ub(0x254A) == 0) spas_bgnd(0x7C8228u);
	if (uw(0x248E) != 0xFFFF && ub(0x254A) == 0) spas_bgnd(0x7C8235u);
	sw(0x2484, uw(0x247E));
	sb(0x2469, ub(0x246C));
}

/* F2:96D7 간격 base 인 두 센서가 a b 를 봤을 때 물체의 옆 위치 *d = |b² - a²| / 2base 꼴, *f b0 = a 가 더 멂 b1 = 자리를 못 정함 */
void uz_96d7(uint16_t *d, uint8_t *f, uint16_t a, uint16_t b, uint16_t base, uint8_t soft)
{
	uint8_t fl = ub(0x6FA2);
	uint16_t diff;
	bool apart;
	if (b < a) {
		diff = (uint16_t)(a - b);
		fl |= 1;
		apart = (uint16_t)(b + base) < a;
	} else {
		diff = (uint16_t)(b - a);
		fl &= 0xFE;
		apart = (uint16_t)(a + base) < b;
	}
	if (apart) {
		*d = 0xFF;
		*f = fl;
		return;
	}
	if (diff > 0xFF) diff = 0xFF;
	uint16_t v = diff, r = 0xFF;
	diff = (uint16_t)(diff - (diff >> 2));
	if ((base >> 1) > diff || soft != 0) {
		if (base == 0) spas_bgnd(0x7C974Eu);
		uint16_t s = (uint16_t)((b >> 1) + (a >> 1)), q = (uint16_t)(v * s);
		q = base ? (uint16_t)(q / base) : 0xFFFF;
		if (q <= 0xFF) r = q;
	}
	*d = r;
	*f = fl & 0xFD;
}

/* F2:977C 두 거리 a b, 간격 base, 옆 위치 off → 수직 거리 */
uint16_t uz_977c(uint16_t a, uint16_t b, uint8_t base, uint16_t off)
{
	uint16_t r = 0xFFFF;
	if (a < 0x100 && b < 0x100 && off < 0x80) {
		uint16_t s = (uint16_t)(b * (b >> 1) + a * (a >> 1)), t = (uint16_t)(off * off + (base >> 1) * (base >> 1));
		r = s < t ? 0xFFFF : us_sqrt((uint16_t)(s - t));
	}
	if ((uint16_t)(a + b) < base + 5) r = 0;
	return r;
}

/* F2:825C 구역마다 양 끝 두 센서로 가운데 물체를 찾는다. 사이에 낀 교차 센서가 더 가까이 봤으면 쓰지 않는다 */
void uz_825c(void)
{
	for (uint8_t i = 0x10; i < 0x15; i++) sw(Z(i), 0xFFFF);
	for (uint8_t n = 0; n < 5; n++) {
		uint16_t a = uw(Z(3u * n)), b = uw(Z(3u * n + 3u)), d, m, c;
		uint8_t bit = u8(1u << n), was = (ub(0x24CF) & 0x1F & bit) != 0, base, f;
		sw(NEAR(n), 0xFFFF);
		bclr(AT(NEAR(n), 2), 1);
		sw(POS(n), 0xFFFF);
		bclr(AT(POS(n), 2), 1);
		bclr(0x24CF, bit);
		if (a == 0xFFFF || b == 0xFFFF) continue;
		base = ub(n == 1 || n == 3 ? 0x254B : n == 2 ? 0x254C : 0x254A);
		if (base == 0xFF) {
			sw(AT(0x2492, 2u * n), 0xFFFF);
			continue;
		}
		if (n > 3) { uint16_t t = a; a = b; b = t; }
		uz_96d7(&d, &f, a, b, base, 0);
		sw(NEAR(n), d);
		sb(AT(NEAR(n), 2), f);
		c = (uint16_t)(a + b) >> 1;
		if (base >> 1 < d) continue;
		m = minw(uw(Z(3u * n + 1u)), uw(Z(3u * n + 2u)));
		bool under = (uint16_t)(a + 3u) < m && (uint16_t)(b + 3u) < m;
		if (!under) under = (uint16_t)(a + 6u) < m && (uint16_t)(b + 6u) < m && was;
		if (under && m != 0xFFFF) continue;
		c = (uint16_t)(absd(c, m) + 5u);
		if (c <= 0xA && (c <= 8 || !was)) continue;
		bset(0x24CF, bit);
		sw(AT(0x2492, 2u * n), uz_977c(a, b, base, d));
	}
}

/* 센서가 범퍼 안쪽에 앉은 깊이를 뺀다 */
void uz_842a(void)
{
	for (uint8_t i = 0; i < 0x15; i++)
		if (uw(Z(i)) != 0xFFFF) sw(Z(i), subsat(uw(Z(i)), ub(AT(0x253B, GRP(i)))));
}

/* F2:98E4 사양 문턱 밖이면 지운다. 안에 있던 것은 5 까지 봐준다 */
void uz_98e4(uint16_t p, uint16_t lim, uint8_t bit)
{
	uint8_t m = u8(1u << bit);
	uint16_t v = uw(p), l = uw(lim);
	if (bit >= 8) { spas_bgnd(0x7C98F9u); m = 0; }
	if ((uint16_t)(l + 5u) < 5) spas_bgnd(0x7C9906u);
	if (v <= l) {
		bset(0x24CD, m);
		return;
	}
	if (v > (uint16_t)(l + 5u)) bclr(0x24CD, m);
	else if (ub(0x24CD) & m) return;
	sw(p, 0xFFFF);
}

/* F2:8244 가운데 센서 간격이 없으면 가운데 두 구역은 같은 값 */
static void join_mid(void)
{
	if (ub(0x254C) != 0) return;
	uint16_t m = minw(uw(0x24A4), uw(0x24A6));
	sw(0x24A4, m);
	sw(0x24A6, m);
}

/* F2:8469 자리 21개 → 구역 여섯 24A0–24AA */
void uz_8469(void)
{
	uint16_t v;
	if (uw(0x2492) <= uw(0x2542)) {
		sw(0x24A0, uw(0x2492));
		sw(0x24A2, uw(0x2492));
	}
	sw(0x24A4, uw(0x2496));
	sw(0x24A6, uw(0x2496));
	if (uw(0x249A) <= uw(0x2542)) {
		sw(0x24A8, uw(0x249A));
		sw(0x24AA, uw(0x249A));
	}
	v = uw(0x2494);
	if (v <= uw(0x2546)) {
		sw(0x24A2, minw(uw(0x24A2), v));
		sw(0x24A4, minw(uw(0x24A4), v));
	}
	v = uw(0x2498);
	if (v <= uw(0x2546)) {
		sw(0x24A6, minw(uw(0x24A6), v));
		sw(0x24A8, minw(uw(0x24A8), v));
	}
	for (uint8_t n = 0, k = 0; n < 6; n++, k -= 2) {
		uint8_t cnt = n == 0 || n == 5 ? 3 : 5, more = ub(0x24CD) & (1u << n) ? 5 : 0;
		uint16_t p = AT(0x24A0, 2u * n);
		for (uint8_t j = 0; j < cnt; j++, k++) {
			v = uw(Z(k));
			if ((uint16_t)(uw(AT(0x2540, 2u * GRP(k))) + more) >= v && uw(p) > v) sw(p, v);
		}
	}
	if (ub(0x254C) != 0) uz_8588();
	join_mid();
	for (uint8_t i = 0; i < 6; i++) uz_98e4(AT(0x24A0, 2u * i), AT(0x2540, 2u * SIX(i)), i);
}

/* 옆 위치 둘의 거리: 같은 쪽이면 차이, 다른 쪽이면 합. o 가 가운데 구역 */
static uint16_t apart(uint16_t v, uint8_t f, uint16_t o, uint8_t fo)
{
	if (v > 0xFFF5) return 0;
	if (((f ^ fo) & 1) == 0) return absd(v, o);
	uint16_t s = (uint16_t)(o + v);
	return o != 0xFFFF && s >= o ? s : 0xFFFF;
}
/* 24D0 의 비트 m: 가운데 물체가 옆 구역(dir 쪽) 물체와 같다. 15 안에서 켜지고 20 밖이거나 6 안이면 꺼진다 */
static void same(uint16_t dist, uint8_t m, uint8_t dir)
{
	uint16_t c = uw(0x1126);
	uint8_t s = ub(0x1128) & 1;
	if (dist <= 0xF && c >= 0xC && s == dir && !(ub(0x24D0) & m)) {
		bset(0x24D0, m);
		return;
	}
	if (dist >= 0x14 || (c <= 6 && (ub(0x24D0) & m)) || (s != dir && c != 0xFFFF)) bclr(0x24D0, m);
}
static void side_bit(void)
{
	uint16_t c = uw(0x1126);
	if (c >= 0xC) bset(0x24D0, 0x10);
	else if (c <= 6) bclr(0x24D0, 0x10);
}

/* F2:8588 가운데 두 구역(c[2] 왼쪽, c[3] 오른쪽)에 어느 쪽 물체를 남길지 정하고 24AC 24AE(왼쪽·오른쪽 가장 가까운 거리)를 낸다 */
void uz_8588(void)
{
	uint16_t c[6];
	for (uint8_t i = 0; i < 5; i++) uz_89a7(NEAR(i), i);
	for (uint8_t i = 0; i < 6; i++) c[i] = uw(AT(0x24A0, 2u * i));
	if (uw(0x24A6) != 0xFFFF && uw(0x24A4) != 0xFFFF) {
		uint16_t t1 = uw(0x1123), t2 = uw(0x1126), t3 = uw(0x1129), l = uw(0x247E), r = uw(0x2484);
		uint8_t f1 = ub(0x1125), f2 = ub(0x1128), f3 = ub(0x112B), s = f2 & 1;
		bool crossL = uw(0x2480) > l && uw(0x2482) > l, crossR = uw(0x2480) > r && uw(0x2482) > r;
		if ((t1 != 0xFFFF || t3 != 0xFFFF) && !(f2 & 2)) {
			same(apart(t1, f1, t2, f2), 4, 0);
			same(apart(t3, f3, t2, f2), 8, 1);
			if ((c[2] != 0xFFFF || c[1] != 0xFFFF) && (ub(0x24D0) & 4)) {
				if (t1 != 0xFFFF && !(f1 & 2)) c[1] = 0xFFFF;
				if (!(ub(0x24D0) & 8) && crossL && c[2] != c[3]) c[2] = l;
				else if (t2 != 0xFFF5 || !s) c[2] = 0xFFFF;
			}
			if ((c[3] != 0xFFFF || c[4] != 0xFFFF) && (ub(0x24D0) & 8)) {
				if (t3 != 0xFFFF && !(f3 & 2)) c[4] = 0xFFFF;
				if (!(ub(0x24D0) & 4) && crossR && c[2] != c[3]) c[3] = r;
				else if (t2 != 0xFFF5 || s) c[3] = 0xFFFF;
			}
			side_bit();
			if (!(ub(0x24D0) & 0xC) && t2 != 0xFFFF && (ub(0x24D0) & 0x10)) {
				if (c[3] >= c[2] && s) c[3] = crossR && c[2] != c[3] ? r : 0xFFFF;
				else if (c[2] >= c[3] && !s) c[2] = crossL && c[2] != c[3] ? l : 0xFFFF;
			}
		} else if (t2 <= 0xFFF5 && !(f2 & 2)) {
			side_bit();
			if (ub(0x24D0) & 0x10) c[s ? 3 : 2] = 0xFFFF;
		} else if (f2 & 2) {
			side_bit();
			if (ub(0x24D0) & 0x10) {
				if (c[3] >= c[2] && s) {
					if (r != 0xFFFF || c[4] != 0xFFFF) c[3] = r;
				} else if (c[2] >= c[3] && !s) {
					if (l != 0xFFFF || c[1] != 0xFFFF) c[2] = l;
				}
			}
		}
	}
	uint16_t edge = (uint16_t)(ub(0x252E) - 1u);
	if ((c[2] == uw(0x247E) || c[2] == uw(0x2494) || c[2] == uw(0x2496)) && uz_9228(6, 1, 1) != 0) {
		if (c[3] == c[2]) c[3] = edge;
		c[2] = edge;
	}
	if ((c[3] == uw(0x2484) || c[3] == uw(0x2498) || c[3] == uw(0x2496)) && uz_9228(9, 3, 0) != 0) {
		if (c[3] == c[2]) c[2] = edge;
		c[3] = edge;
	}
	for (uint8_t i = 0; i < 6; i++) {
		uint16_t lim = uw(AT(0x2540, 2u * SIX(i)));
		if (ub(0x24CD) & (1u << i)) lim = (uint16_t)(lim + 5u);
		if (c[i] > lim) c[i] = 0xFFFF;
	}
	sw(0x24AC, minw(minw(c[2], c[1]), c[0]));
	sw(0x24AE, minw(minw(c[3], c[4]), c[5]));
}

/* 부호 있는 두 위치 사이 거리 (F2:91EB). FFF5 = 모름 */
static uint16_t gap(uint16_t a, uint8_t fa, uint16_t b, uint8_t fb)
{
	if (a == 0xFFF5 && b == 0xFFF5) return 0xFFF5;
	if (((fa ^ fb) & 1) == 0) return absd(a, b);
	uint16_t s = (uint16_t)(a + b);
	return s < a ? 0xFFFF : s;
}
/* 24CE 의 비트 5–9 */
static uint8_t two(void) { return (uint8_t)(uw(0x24CE) >> 5 & 0x1F); }
static void two_set(uint8_t v)
{
	bput(0x24CF, 0xE0, u8((unsigned)v << 5));
	bput(0x24CE, 3, u8(v >> 3));
}

/* F2:89A7 구역 n 의 물체 옆 위치. 가운데 교차 센서까지 셋이 본 거리로 두 물체인지(b1) 가르고, 차 가운데에서 잰 위치로 바꿔 out 에 쓴다 */
void uz_89a7(uint16_t out, uint8_t n)
{
	uint8_t fl = ub(0x6F88), k, fp = ub(0x6F8B), f1 = ub(0x6F8E), f2 = ub(0x6F91), s = u8(3u * n), base, last;
	uint16_t p = uw(0x6F89), p1 = uw(0x6F8C), p2 = uw(0x6F8F), off = 0, off0, x, nr;
	if (n >= 5) spas_bgnd(0x7C89E2u);
	sw(AT(0x2453, 2u * n), 0xFF);
	if (n <= 2) {
		k = n;
		fl |= 1;
	} else {
		if (n > 4) spas_bgnd(0x7C8A09u);
		k = n == 3 ? 1 : 0;
		if (n <= 4) fl &= 0xFE;
	}
	for (uint8_t i = 2; i > k; i--) off = (uint16_t)(off + (ub(AT(0x254A, i)) >> 1));
	off = (uint16_t)(off + (ub(AT(0x254A, k)) >> 1));
	if (k == 2) off = 0;
	off0 = off;
	base = ub(AT(0x254A, k));
	const uint8_t half = base >> 1, quart = base >> 2;
	const uint16_t za = uw(Z(s)), zb = uw(Z(s + 3u));
	x = (uint16_t)(s + (uw(Z(s + 1u)) <= uw(Z(s + 2u)) ? 1u : 2u));     /* 더 가까이 본 교차 센서 */
	const uint16_t zx = uw(Z(x));
	if (za <= zb) {
		nr = s;
		fp |= 1;
	} else {
		nr = (uint16_t)(s + 3u);
		fp &= 0xFE;
	}
	const uint16_t zn = uw(Z(nr));

	if (za != 0xFFFF && zb != 0xFFFF) {
		fl &= 0xFD;
		if (uw(NEAR(n)) != 0xFFFF) {
			p = uw(NEAR(n));
			fp = (uint8_t)((fp & 0xFE) | (ub(AT(NEAR(n), 2)) & 1)) ^ 1;
		} else {
			p = 0xFFF5;
		}
		if ((zx < (uint16_t)(za + 0x16u) || zx < (uint16_t)(zb + 0x16u)) && zx != 0xFFFF) {
			uz_96d7(&p1, &f1, zx, za, half, 1);
			if (p1 < 5) p1 = 0;
			if (p1 != 0xFFFF) {
				if (f1 & 1) p1 = (uint16_t)(quart + p1);
				else if (quart <= p1) p1 = (uint16_t)(p1 - quart);
				else { p1 = (uint16_t)(quart - p1); f1 |= 1; }
			} else if (zx < za) {
				p1 = p;
				f1 = fp;
			} else {
				p1 = 0xFFF5;
				f1 |= 1;
			}
			uz_96d7(&p2, &f2, zb, zx, half, 1);
			if (p2 < 5) p2 = 0;
			if (p2 != 0xFFFF) {
				if (!(f2 & 1)) p2 = (uint16_t)(quart + p2);
				else if (quart <= p2) p2 = (uint16_t)(p2 - quart);
				else { p2 = (uint16_t)(quart - p2); f2 &= 0xFE; }
			} else if (zx < zb) {
				p2 = p;
				f2 = fp;
			} else {
				p2 = 0xFFF5;
				f2 &= 0xFE;
			}
			if (half + (base >> 3) < p && p < 0xFFF5) {
				if (p1 <= p2) p2 = p;
				else p1 = p;
			}
			uint16_t da = absd(za, zx), db = absd(zb, zx), g;
			if (db > da) {
				if ((uint16_t)(db - da) > 5) fl |= 8;
				fl |= 4;
				g = gap(p1, f1, p, fp);
			} else {
				if ((uint16_t)(da - db) > 5) fl |= 8;
				fl &= 0xFB;
				g = gap(p2, f2, p, fp);
			}
			g = minw(gap(p1, f1, p2, f2), g);
			if (g >= 0xA || ((two() >> n & 1) && g >= 5)) fp |= 2;
		}
		if (zx > za && zx > zb) fp |= 4;
	} else {
		fp &= 0xFD;
	}
	two_set(fp & 2 ? (uint8_t)(two() | 1u << n) : (uint8_t)(two() & ~(1u << n)));

	if ((fp & 2) || za == 0xFFFF || zb == 0xFFFF) {
		fl |= 2;
		if (za > zb) {
			fp = (uint8_t)((fp & 0xFE) | (zx < zn));
			if (k == 2) fl &= 0xFE;
			last = 0;
		} else {
			fp = (uint8_t)((fp & 0xFE) | (zx >= zn));
			if (k == 2) fl |= 1;
			last = 1;
		}
		if (last != (fl & 1)) {
			if (k == 2) {
				off = quart;
			} else {
				if (quart > off) spas_bgnd(0x7C8ED1u);
				off = (uint16_t)(off - quart);
			}
		} else {
			off = (uint16_t)(off + quart);
		}
		if (zn == 0xFFFF || zx == 0xFFFF) {
			sw(out, 0xFFFF);
			sb(AT(out, 2), fp & 0xFE);
			return;
		}
		f1 = (uint8_t)((f1 & 0xFD) | (fp & 2));
		if (s == nr) uz_96d7(&p, &fp, zx, zn, half, 1);
		else uz_96d7(&p, &fp, zn, zx, half, 1);
		fp = (uint8_t)((fp & 0xFD) | (f1 & 2));
		if (fp & 2) {
			uint16_t w = AT(0x2453, 2u * n);
			if (half >= p1 && half < p2) sw(w, (uint16_t)(s + 3u));
			if (half >= p2 && half < p1) sw(w, s);
			if (half >= p1 && half >= p2 && (fl & 8)) sw(w, (uint16_t)(fl & 4 ? s + 3u : s));
		}
		if (p < 5) p = 0;
		if (s == nr) {
			if (0xFFFF - quart <= p) { p = 0xFFFF; fp |= 1; }
			else if (fp & 1) p = (uint16_t)(quart + p);
			else if (quart <= p) p = (uint16_t)(p - quart);
			else { p = (uint16_t)(quart - p); fp |= 1; }
		} else {
			if (0xFFFF - quart <= p) { p = 0xFFFF; fp &= 0xFE; }
			else if (!(fp & 1)) p = (uint16_t)(quart + p);
			else if (quart <= p) p = (uint16_t)(p - quart);
			else { p = (uint16_t)(quart - p); fp &= 0xFE; }
		}
		if (p == 0xFFFF) p = 0xFFF5;
	}

	uint16_t sq = (uint16_t)((uint32_t)zx * zx), lim = (uint16_t)((uint32_t)zn * zn - ((base * base) >> 2));
	if (zx < zn && zn > half && lim > sq) {                              /* 교차 센서만 가까이 봤다: 구역 한가운데 */
		sw(POS(n), 0);
		p = off0;
		fp = (uint8_t)((fp & 0xFE) | (fl & 1));
	} else {
		sw(POS(n), p);
		sb(AT(POS(n), 2), fp);
		if (p != 0xFFFF && off != 0) {
			if ((fl & 1) != (fp & 1)) {                          /* 가운데 쪽 */
				if (off >= p) {
					p = (uint16_t)(off - p);
				} else {
					p = (uint16_t)(p - off);
					fp = (uint8_t)((fp & 0xFE) | (fl & 1 ? 0 : 1));
					fl ^= 1;
				}
			} else {
				p = (uint16_t)(p + off);
				if (p < off) p = 0xFFF5;
			}
			if (k != 2 || (fl & 2)) fp = (uint8_t)((fp & 0xFE) | (fl & 1));
		}
	}
	sw(out, p);
	sb(AT(out, 2), fp);
}

/* F2:9228 가운데 구역의 가까운 거리(자리 i)가 구역 n 의 것이 아니라 가운데 물체의 것이면 1 */
uint8_t uz_9228(uint8_t i, uint8_t n, uint8_t dir)
{
	uint8_t w = u8((ub(0x254C) >> 1) + ub(0x254B));
	uint16_t q = NEAR(n);
	if (ub(0x254D) <= uw(Z(i))) return 0;
	bool mid_in = (ub(0x1128) & 1) == dir && w >= uw(0x1126), side_in = (ub(AT(q, 2)) & 1) == dir && w >= uw(q);
	if (!mid_in && !side_in) return 1;
	/* 원본은 여기서 자리 번호가 아니라 거리를 2457(자리 번호)과 견준다 */
	if (i == uw(AT(0x2453, 2u * n)) && (uw(Z(i)) == uw(0x2457) || !mid_in)) return 1;
	if (i == uw(0x2457) && !side_in) return 1;
	if ((ub(AT(q, 2)) & 4) && (!mid_in || (ub(0x1128) & 4))) return 1;
	if ((ub(0x1128) & 4) && !side_in) return 1;
	return 0;
}

/* F2:93CC 끝 센서가 한 곳에 붙어 있는 것(차체, 물방울 따위)을 배운다. 4바이트: 0 단계 1 배운 거리 3 시간 */
static uint16_t learn(uint16_t p, uint8_t lo, uint16_t hi, uint16_t st)
{
	uint16_t d = uw(p), top;
	if (lo >= d || d <= uw(AT(st, 1))) sb(st, 0);
	uint8_t e = u8(d >> 3);
	uint16_t v = subsat(d, e);
	switch (ub(st)) {
	case 0:
		sb(AT(st, 3), 0);
		sw(AT(st, 1), v);
		if (d <= hi) sb(st, u8(ub(st) + 1u));
		return 0xFFFF;
	case 1:
		if (uw(AT(st, 1)) < v) sw(AT(st, 1), v);
		if (v > hi) sb(st, 0);
		else if (ub(AT(st, 3)) >= 0x1E) sb(st, u8(ub(st) + 1u));
		return 0xFFFF;
	case 2:
		sb(AT(st, 3), 0);
		top = (uint16_t)(2u * e + uw(AT(st, 1)));
		if (d > top) sb(st, u8(ub(st) + 1u));
		break;
	default:
		top = (uint16_t)(2u * e + uw(AT(st, 1)));
		if (d <= top) {
			sb(st, 2);
		} else if (ub(AT(st, 3)) >= 0x1E) {
			if (v <= hi) sw(AT(st, 1), v);
			else sb(st, 0);
		}
	}
	return uw(AT(st, 1));
}
/* F2:9481 배운 거리보다 먼 것을 끝에서 세 자리 지운다 */
static void unlearn(uint16_t v, uint16_t p)
{
	if (p < 0x2472) spas_bgnd(0x7C948Au);
	if (p > 0x2490) spas_bgnd(0x7C9491u);
	for (uint8_t i = 0; i < 3; i++) {
		if (uw(p) > v) sw(p, 0xFFFF);
		p = p >= 0x2482 ? AT(p, -2) : AT(p, 2);
	}
}
void uz_9321(void)
{
	uint8_t lo;
	uint16_t hi, a, b, r;
	if (uw(0x2531) == 0 || ub(0x254A) == 0xFF) {
		lo = ub(0x252E);
		hi = uw(0x2535);
		a = 0x2478;
		b = 0x248A;
	} else {
		lo = ub(0x252C);
		hi = uw(0x2531);
		a = 0x2472;
		b = 0x2490;
	}
	if (ub(ZF) & 1) lo = u8(lo + 5u);
	if ((uint16_t)(hi + 5u) < 5) spas_bgnd(0x7C9378u);
	if (ub(ZF) & 4) hi = (uint16_t)(hi + 5u);
	r = learn(a, lo, hi, 0x24C1);
	if (r != 0xFFFF) unlearn(r, a);
	r = learn(b, lo, hi, 0x24C5);
	if (r != 0xFFFF) unlearn(r, b);
}

/* F2:94BC 멀어지는 중([206E +] FF)인 센서는 가장 가까운 문턱 안이 아니면 버린다. 직접 센서는 양옆 교차도 멀 때만 */
void uz_94bc(void)
{
	uint8_t t[5], k = 0;
	for (uint8_t i = 0; i < 5; i++) {
		t[i] = ub(AT(0x252C, i));
		if (!(ub(ZF) & 1)) continue;
		t[i] = u8(t[i] + 5u);
		if (t[i] < 5) spas_bgnd(0x7C94DEu);
	}
	for (uint8_t i = 0; i < 0x10; i++) {
		if (ub(AT(0x2462, i)) == 0 || t[GRP(i)] >= uw(Z(i))) continue;
		if (i % 3 == 0) {
			uint8_t a = ub(AT(0x6F92, 2u * k)), b = ub(AT(0x6F93, 2u * k));
			k++;
			if (t[GRP(a)] >= uw(Z(a)) || t[GRP(b)] >= uw(Z(b))) continue;
		}
		sw(Z(i), 0xFFFF);
	}
	for (uint8_t n = 0; n < 5; n++) if (uw(Z(3u * n)) == 0xFFFF && uw(Z(3u * n + 3u)) == 0xFFFF) sw(Z(0x10u + n), 0xFFFF);
}

/* F2:95BF 가장 먼 문턱 밖을 버린다 */
void uz_95bf(void)
{
	uint8_t in = ub(0x6F9E), edge = ub(0x6F9F);
	for (uint8_t i = 0; i < 0x15; i++) {
		uint16_t l = uw(AT(0x2531, 2u * GRP(i))), v = uw(Z(i));
		if (v <= l) {
			in = 1;
			continue;
		}
		if (v <= (uint16_t)(l + 5u)) {
			if ((uint16_t)(l + 5u) <= l) spas_bgnd(0x7C9607u);
			edge = 1;
			if (ub(ZF) & 4) continue;
		}
		sw(Z(i), 0xFFFF);
	}
	if (in == 1) bset(ZF, 4);
	else if (edge == 0) bclr(ZF, 4);
}

/* F2:963D 문턱에 견줘 가장 가까운 자리. 가운데(7)부터 바깥으로 */
uint8_t uz_963d(void)
{
	int16_t best = 0x7FFF;
	uint8_t at = 8;
	for (uint8_t k = 0; k < 0x15; k++) {
		uint8_t i = k < 8 ? u8(7u - k) : k;
		if (uw(Z(i)) == 0xFFFF) continue;
		int16_t v = (int16_t)(uint16_t)(uw(Z(i)) - ub(AT(0x252C, GRP(i))));
		if (v >= best) continue;
		best = v;
		at = i;
	}
	return at;
}

/* F2:97F2 거리 → 0(가까움)–250, 255 없음 */
uint8_t uz_97f2(uint16_t d, uint16_t lo, uint16_t hi)
{
	if ((uint16_t)(lo + 5u) < 5) spas_bgnd(0x7C97FEu);
	if (d <= lo || ((uint16_t)(lo + 5u) >= d && (ub(ZF) & 1))) {
		bset(ZF, 1);
		return 0;
	}
	bclr(ZF, 1);
	if (d == 0xFFFF) return 0xFF;
	if ((ub(ZF) & 4) && d > hi) d = hi;
	uint16_t a = (uint16_t)(d - lo), b = (uint16_t)(hi - lo);
	if (a > 0xFF) { a >>= 1; b >>= 1; }
	a = b ? (uint16_t)((uint16_t)(a * 0xFAu) / b) : 0xFFFF;
	return a <= 0xFA ? u8(a) : 0xFF;
}

/* F2:985F 0(아주 가까움)이 갑자기 풀리면 5번 동안 붙든다 */
void uz_985f(uint16_t p, uint8_t *i)
{
	if (ub(p) == 0) {
		if (ub(0x24CA) != 0) sb(0x24C9, 0);
	} else if (ub(0x24C9) < 5) {
		sb(p, 0);
		*i = ub(0x24CB);
	}
	sb(0x24CA, ub(p));
	sb(0x24CB, *i);
}
void uz_9892(uint8_t i)
{
	uint8_t v = ub(0x249E);
	if (v == 0xFF) {
		sb(0x249F, 0);
	} else {
		if (i >= 0x15) spas_bgnd(0x7C98A4u);
		sb(0x249F, ub(AT(0x1104, i)));
	}
	sw(0x249C, v == 0 ? 0 : v == 0xFF ? 0xFFFF : uw(Z(i)));
}
void uz_9944(void) { copy(uw(0x245E), 0x24A0, 0xC); }

/* F2:9BBD 가운데 두 칸 24B4 24B6 */
void uz_9bbd(uint8_t k)
{
	uint16_t m = minw(minw(uw(0x2480), uw(0x2482)), uw(0x2496)), l = minw(uw(0x247E), m), r = minw(uw(0x2484), m);
	if (k > 2) spas_bgnd(0x7C9BF7u);
	if (k == 0 || k == 2) sw(0x24B4, l);
	if (k == 1 || k == 2) sw(0x24B6, r);
}

/* F2:9CB3 구역 n 의 네 센서 중 하나만 봤으면 어느 쪽인지 0 1 2, 아니면 3 */
uint8_t uz_9cb3(uint8_t n)
{
	uint8_t cnt = 0, last = 0;
	for (uint8_t j = 0; j < 4; j++) {
		if (uw(Z(u8(3u * n + j))) == 0xFFFF) continue;
		cnt++;
		if (j == 2 && last == 1) cnt--;
		last = j;
	}
	return cnt != 1 ? 3 : last < 2 ? last : u8(last - 1u);
}
void uz_9c11(void)
{
	for (uint8_t n = 0; n < 5; n++) {
		if (uw(POS(n)) != 0xFFFF) continue;
		uint8_t k = uz_9cb3(n), w = ub(n <= 2 ? AT(0x254A, n) : n == 3 ? 0x254B : 0x254A) >> 1;
		if (k == 3) continue;
		sw(POS(n), k == 1 ? 0 : w);
		if (k == 0) bset(AT(POS(n), 2), 1);
		if (k == 2) bclr(AT(POS(n), 2), 1);
	}
}

/* F2:9D0F 구역 n 의 교차 센서 거리를 물체가 있는 쪽 칸(24B0 + n 왼쪽, + n + 1 오른쪽)에, 한가운데면 양쪽에 넣는다 */
void uz_9d0f(uint8_t n)
{
	uint8_t i = u8(3u * n + 1u), bit = u8(1u << n);
	if (uw(Z(i)) > uw(Z(i + 1u))) i++;
	uint16_t d = minw(uw(Z(i)), uw(AT(0x2492, 2u * n))), w = uw(POS(n)), l = AT(0x24B0, 2u * n), r = AT(0x24B2, 2u * n);
	if (d == 0xFFFF) return;
	if (w <= 5 || w == 0xFFFF || (w <= 0xF && (ub(0x24CE) >> 2 & bit))) {
		bput(0x24CE, 0x7C, u8(ub(0x24CE) | (unsigned)bit << 2));
		if (uw(l) > d) sw(l, d);
		if (uw(r) > d) sw(r, d);
		return;
	}
	bput(0x24CE, 0x7C, u8(ub(0x24CE) & ~((unsigned)bit << 2)));
	uint8_t left = ub(AT(POS(n), 2)) & 1;
	uint16_t p = left ? l : r;
	if (uw(p) <= d) return;
	if (uw(p) == 0xFFFF && n == (left ? 3 : 1) && d >= uw(0x24BC)) return;
	sw(p, d);
}

/* 앞 계산에 보던 것이 있으면 문턱에 여유 5 (넘치면 덜) */
static uint8_t slack(uint16_t at, uint16_t lim)
{
	if (uw(at) == 0xFFFF) return 0;
	return 0xFFFF - uw(lim) >= 5 ? 5 : u8(0xFFu - ub(AT(lim, 1)));
}

/* F2:995F 줄 전체 → 표시 칸 24B0–24BC (여섯 구역과 가운데) */
void uz_995f(void)
{
	uint8_t near = 0, wall = 0, q = ub(0x254C) >> 2, w;
	uint16_t a = uw(0x24BE), b = uw(0x24D1), m;
	if ((a & 0x30) == 0x30 && (a & 0x48)) wall = 1;
	if (a & 0x30) near = 1;
	if ((b & 0x30) == 0x30 && (b & 0x48)) wall = 1;
	if (b & 0x30) near = 1;
	uz_9c11();
	m = uw(0x244A);
	for (uint8_t i = 0; i < 6; i++) if (i < 2 || i > 3) sw(AT(0x24B0, 2u * i), uw(Z(3u * i)));
	if (q >= m || wall == 1 || (q + 0xAu >= m && uw(0x24DF) != 0xFFFF)) {
		uint16_t v = uw(0x2496);
		for (uint8_t i = 6; i < 10; i++) v = minw(v, uw(Z(i)));
		sw(0x24BC, v);
	}
	w = u8((ub(0x254C) >> 1) + (ub(0x254B) >> 1));
	uint8_t f1 = ub(0x1125), f2 = ub(0x1128), f3 = ub(0x112B);
	bool split = (((f1 ^ f3) | (f3 ^ f2)) & 1) && w > uw(0x1123) && w > uw(0x1129) && uw(0x24BC) == 0xFFFF;
	if (split) {
		uz_9bbd(2);
	} else if (near == 1 || (ub(0x244C) & 2)) {
		if (ub(0x244C) & 1) {
			uz_9bbd(0);
			sw(0x24B6, uw(0x2484));
		} else {
			uz_9bbd(1);
			sw(0x24B4, uw(0x247E));
		}
	} else if (!(uw(0x24BC) != 0xFFFF && q + 0xAu > m && (q > m || (uw(0x24D7) == 0xFFFF && uw(0x24D9) == 0xFFFF)))) {
		uz_9bbd(m == 0xFFFF ? 2 : ub(0x244C) & 1 ? 0 : 1);
	}
	uz_9d0f(0);
	uz_9d0f(1);
	uz_9d0f(3);
	uz_9d0f(4);
	for (uint8_t i = 0; i < 6; i++) {
		uint16_t lim = AT(0x2540, 2u * SIX(i));
		if (uw(AT(0x24B0, 2u * i)) > (uint16_t)(uw(lim) + slack(AT(uw(0x254E), 0x14u + 2u * i), lim))) sw(AT(0x24B0, 2u * i), 0xFFFF);
	}
	if ((uint16_t)(uw(0x2548) + slack(AT(uw(0x254E), 0x20), 0x2544)) < uw(0x24BC)) sw(0x24BC, 0xFFFF);
	copy(0x24D3, 0x24B0, 0xE);                                       /* F2:9E4D */
}

void us_zone_all(void)
{
	uz_8208();
	uz_825c();
	uz_842a();
	uz_8469();
	uz_995f();
	uz_9944();
	uz_hold();
	if (ub(ZF) & 2) uz_9321();
	uz_94bc();
	uz_95bf();
	uint8_t i = uz_963d();
	sb(0x249E, uz_97f2(uw(Z(i)), ub(AT(0x252C, GRP(i))), uw(0x2460)));
	uz_985f(0x249E, &i);
	uz_9892(i);
}

/* ------------------------------------------------------------ 줄 하나 */

static void zone_row(uint16_t was, uint16_t dist, uint16_t away, uint16_t st, uint16_t six, uint16_t res, uint16_t (*flat)(void))
{
	uint16_t old = uw(was), now;
	copy(0x249C, 0x6F44, 0x25);
	copy(0x2472, dist, 0x20);
	copy(0x2462, away, 0x10);
	copy(0x24C1, st, 0x8F);
	sw(0x245E, six);
	sw(0x24D1, old);
	now = flat();
	bput(0x24C0, 0x7F, us_flat_near(now));
	sw(0x24BE, now);
	us_zone_all();
	copy(st, 0x24C1, 0x6B);
	copy(res, 0x249C, 0x25);
}
void us_zone_rear(void) { zone_row(0x26CD, 0x208E, 0x206E, 0x25DF, 0x267A, 0x26AB, us_flat_rear); }
void us_zone_front(void) { zone_row(0x26A8, 0x20AE, 0x207E, 0x2550, 0x266E, 0x2686, us_flat_front); }

static void zone_init(uint16_t spec, uint16_t other, uint16_t st, uint16_t six, uint16_t res, uint16_t h2, uint16_t h7)
{
	uint8_t kind = us_zone_kind(spec);
	us_zone_kind(other);                                             /* 원본은 읽고 쓰지 않는다 (BGND 검사는 돈다) */
	zero(st, 0x8F);
	sw(AT(st, 0x8D), res);
	sb(AT(st, 8), 0xFF);
	sb(AT(st, 0xF), 0);
	bset(AT(st, 0xB), 2);
	us_zone_spec(spec, AT(st, 0x6B));
	copy(res, 0x6F44, 0x25);
	copy(six, 0x6F69, 0xC);
	sb(AT(st, 0x8C), 0);
	hold_init_all(h2, h7);
	uint8_t in[6] = { ub(AT(spec, 8)), ub(AT(spec, 9)), ub(AT(spec, 0xA)), 0, 0, kind == 3 ? 1 : kind == 4 ? 2 : kind == 5 ? 4 : 0 };
	in[3] = ub(spec == 0x15DA ? 0x15EE : 0x15F0);
	in[4] = ub(spec == 0x15DA ? 0x15ED : 0x15EF);
	us_flat_init(in, spec == 0x15DA ? 0x12F0 : 0x12D2, spec == 0x15DA ? 0x348A : 0x349C);
}
void us_zone_rear_init(void) { zone_init(0x15DA, 0x15C7, 0x25DF, 0x267A, 0x26AB, 0x2640, 0x261D); }
void us_zone_front_init(void) { zone_init(0x15C7, 0x15DA, 0x2550, 0x266E, 0x2686, 0x25B1, 0x258E); }
