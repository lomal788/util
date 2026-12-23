/* 초음파 캡처 → 센서 거리 (원본 F0:8086–9B4E, E5:89C2–8E1E)
 *
 * 센서 번호 0–F 줄 0, 10–1F 줄 1. 표 6EA7 의 값이 0 이 아닌 번호는 "옆 센서가 쏜 소리를 듣는 자리"(교차)다. 20–23 은 줄 끝에서 줄 끝까지.
 * 한 번 쏠 때마다 쏜 묶음의 자리 넷씩: 캡처를 에코로 → 꼬리 울림·잡음·바닥을 버리고 → 앞 에코와 맞는 것만 → 거리 하나를 골라 → 튀지 않게 고른다.
 * 거리는 두 가지다: 에코 시작 부호(100 까지 64 µs, 그 뒤 두 배)와 cm × 배율(온도 보정, 9389).
 */
#include "can_net.h"
#include "spas_ext.h"
#include "geo.h"
#include "us.h"
#include "us_mem.h"

static uint8_t u8(unsigned v) { return (uint8_t)v; }
static uint16_t row(void) { return uw(E_ROW); }
static uint16_t trk(void) { return TRK(ub(E_ID)); }
static uint8_t spec(uint8_t id) { return ub(uw(SPECW(id))); }   /* 교차 자리의 센서 간격 */
static uint8_t nbr(uint8_t id, uint8_t k) { return ub(AT(uw(0x1C9A), 2u * id + k)); }
static uint16_t bit16(uint8_t n) { return n < 16 ? (uint16_t)(1u << n) : 0; }
static uint16_t cap_of(uint8_t id, uint16_t cap) { return (uint16_t)(cap + ub(AT(uw(0x1C28), id))); }
/* 지난 시간 / 나누는 수 = 그동안 움직일 수 있는 거리 (IDIVS) */
static uint8_t moved(uint16_t p)
{
	int d = (int8_t)ub(E_DIV);
	return d ? u8((unsigned)(ub(AT(p, 8)) / d)) : 0xFF;
}

/* ------------------------------------------------------------ 계산 */

uint8_t us_addsat(uint8_t a, uint8_t b) { unsigned s = a + b; return s > 0xFF ? 0xFF : u8(s); }
uint8_t us_subsat(uint8_t a, uint8_t b) { return a < b ? 0 : u8(a - b); }
uint8_t us_sqrt(uint16_t v)
{
	uint8_t r = 0;
	for (uint8_t b = 0x80; b; b >>= 1) {
		r += b;
		if ((uint16_t)(r * r) > v) r -= b;
	}
	return r;
}

uint16_t us_narrow(uint16_t d)
{
	if (d > 0x19A) d = 0x19A;
	return d <= 0x64 ? d : (uint16_t)((d >> 1) + 0x32u);
}
uint16_t us_widen(uint8_t d) { return d <= 0x64 ? d : (uint16_t)(2u * d - 0x64u); }

/* 온도 보정: d - 4 에 (온도 + 30) / 2 / 256 을 더한다. 2020 = 온도 + 100, 0 이면 20 °C 값 */
uint16_t us_cm(uint16_t d)
{
	uint8_t add = 0, t = ub(0x2020);
	if (d > 4) d -= 4;
	if (t == 0) {
		add = u8((uint32_t)d * 0x19u >> 8);
	} else {
		int k = (int8_t)u8(t - 0x64u);
		if (k > 0x50) k = 0x50;
		k += 0x1E;
		if (k >= 0) add = u8((uint32_t)d * (u8((unsigned)k) >> 1) >> 8);
	}
	return (uint16_t)(d + add);
}
uint16_t us_cm_at(uint16_t p)
{
	uint16_t v = us_widen(ub(p));
	return v ? (uint16_t)(us_cm(v) * 10u) : 0;
}
uint16_t us_cm_i(uint8_t i)
{
	uint16_t v = us_widen(ub(AT(E_BUF, i)));
	return v ? us_cm(v) : 0xFFFF;
}
/* 센서 사이 간격 w 를 뺀 수직 거리 */
uint16_t us_height(uint16_t d, uint8_t w)
{
	w >>= 1;
	if (w >= d) return 1;
	if (d <= 0xFF) return us_sqrt((uint16_t)(d * d - w * w));
	d >>= 1;
	w >>= 1;
	return (uint16_t)(2u * us_sqrt((uint16_t)((uint32_t)d * d - (uint32_t)(w * w))));
}
uint16_t us_step(uint16_t d)
{
	d /= 10u;
	return d < 5 ? 5 : d > 0xC ? 0xC : d;
}

/* ------------------------------------------------------------ 초기화 */

static void zero(uint16_t a, uint8_t n) { for (uint8_t i = 0; i < n; i++) sb(AT(a, i), 0); }

void us_track_init(uint16_t p)
{
	sb(0x1CA4, 0x1F);
	sb(0x2027, 0);
	sw(0x2040, 0);
	us_row_init(0x2000);
	us_row_init(0x2010);
	for (uint8_t i = 0; i < 0x20; i++) {
		sb(AT(0x1C78, i), 0xFF);
		sw(DIST(i), 0xFFFF);
		sw(AT(0x1C38, 2u * i), 0xFFFF);
		sb(AT(0x206E, i), 0xFF);
		sb(AT(0x204E, i), 0);
		sb(AT(0x1CA5, i), 0);
	}
	for (uint8_t i = 0; i < 0x24; i++) {
		zero(TRK(i), 0xB);
		sb(AT(TRK(i), 8), 0xFF);
		sw(AT(TRK(i), 6), 0xFFFF);
		zero(FOE(i), 0xB);
		sb(AT(FOE(i), 8), 0xFF);
		sw(AT(FOE(i), 6), 0xFFFF);
	}
	zero(0x1C9E, 6);
	zero(0x2042, 0xC);
	zero(0x2028, 0xC);
	sw(0x1FDD, 0);
	sw(0x1C28, 0x183A);
	sw(0x1C9A, us_nbr_load());
	sb(0x1C9C, us_gap_spec(0x15DA));
	sb(0x1C9D, us_gap_spec(0x15C7));
	for (uint8_t i = 0; i < 4; i++) sw(AT(0x1C30, 2u * i), 0xFFFF);
	us_seen_init();
	sw(0x1C98, p);
	zero(0x1C2A, 6);
}
void us_row_init(uint16_t p)
{
	zero(p, 0x10);
	sb(p, 0xC9);
	sb(AT(p, 4), 0x12);
}
void us_seen_init(void) { for (uint8_t i = 0; i < 0x20; i++) sb(AT(0x1FDF, i), 0xF); }

/* 줄 끝에서 줄 끝까지의 거리 사양 */
uint8_t us_gap_spec(uint16_t p)
{
	uint8_t v = ub(AT(p, 9));
	if (v == 0) return 0;
	if (v >= 0x80) spas_bgnd(0x7C172Fu);
	return us_addsat(u8(2u * v), ub(AT(p, 0xA)));
}

uint8_t us_cross(uint8_t id) { return uw(SPECW(id)) != 0; }

/* ------------------------------------------------------------ 에코 목록 */

/* F0:87A3 캡처 8바이트 → 100E–1021. 폭은 따로 빼고 에코 시작만 가까운 순으로 남긴다 */
void us_echo_get(uint8_t id, uint16_t rec)
{
	for (uint8_t i = 0; i < 0x14; i++) sb(AT(E_ID, i), ub(AT(0x6E93, i)));
	sb(E_ID, id);
	for (uint8_t i = 0; i < 8; i++) sb(AT(E_BUF, i), ub(AT(rec, i)));
	uint8_t n = ub(0x1016);
	if (n > 8) n = 8;
	if (n >= 6) {
		sb(E_W2, ub(0x1014));
		if (n == 8) sb(0x1014, ub(0x1016));
		n--;
	}
	if (n >= 4) {
		n--;
		sb(E_W1, ub(0x1015));
	}
	if (n >= 2) {
		n--;
		sb(E_W0, ub(E_BUF));
	} else {
		sb(E_W0, 0);
	}
	sb(E_CNT, n);
	for (uint8_t i = 0; i < 8; i++) sb(AT(E_BUF, i), i < n ? ub(AT(E_BUF, i + 1u)) : 0);
}

/* 에코 i 를 빼고 당긴다. 마지막 칸이면 그 칸만 지운다 */
void us_drop(uint8_t i)
{
	if (ub(E_CNT) != 0) sb(E_CNT, u8(ub(E_CNT) - 1u));
	if (i == ub(E_CNT)) {
		sb(AT(E_BUF, i), 0);
		return;
	}
	for (; i < 7; i++) sb(AT(E_BUF, i), ub(AT(E_BUF, i + 1u)));
	sb(0x1016, 0);
}
void us_cut(uint8_t i)
{
	if (i >= 8) return;
	for (uint8_t k = i; k < 8; k++) sb(AT(E_BUF, k), 0);
	sb(E_CNT, i);
}

void us_echo_kind(void)
{
	uint8_t id = ub(E_ID);
	bput(E_FLG, 1, us_cross(id));
	bput(E_FLG, 2, id >= 0x10 ? 2 : 0);
	sw(E_ROW, id >= 0x10 ? 0x2010 : 0x2000);
	sw(E_NOISE, (uint16_t)(0x2042u + ub(AT(0x6AA8, id))));
	sb(E_DIV, 6);
}

/* F0:888C 울림이 갑자기 줄면 [줄 +3] 에 그 크기를 적는다 (바닥 문턱을 올린다) */
void us_noise(void)
{
	if (ub(E_FLG) & 1) return;
	uint16_t p = row();
	uint8_t t = ub(AT(p, 2));
	sb(AT(p, 2), u8(t - 1u));
	if (t == 0) {
		sb(AT(p, 2), 3);
		if (ub(AT(p, 3)) != 0) sb(AT(p, 3), u8(ub(AT(p, 3)) - 1u));
		if (ub(AT(p, 3)) != 0) sb(AT(p, 3), u8(ub(AT(p, 3)) - 1u));
	}
	if (ub(AT(p, 4)) != 0) sb(AT(p, 4), u8(ub(AT(p, 4)) - 1u));
	uint8_t base = ub(E_FLG) & 2 ? 0x10 : 0;
	for (uint8_t i = 0; i < 0x10; i++)
		if (uw(DIST(base + i)) <= 0x32) {
			sb(AT(p, 4), 0x1E);
			return;
		}
	if (ub(AT(p, 4)) != 0 || ub(E_W0) < 0x1F) return;
	uint8_t v = ub(uw(E_NOISE));
	if (v <= 1 || v > 0xFA) return;
	v = us_subsat(v, ub(E_W0));
	v = v < 0x10 ? u8((unsigned)v << 4) : 0xFF;
	if (v > ub(AT(p, 3))) sb(AT(p, 3), v);
}

/* F0:8926 첫 에코는 쏜 센서 자신의 울림이다: 폭을 [2042 +] 에 적고 뺀다. 울림에 물체가 겹쳤으면(폭이 길면) 첫 에코 거리로 바꿔 둔다 */
void us_ringing(void)
{
	if (ub(E_FLG) & 1) return;
	uint8_t id = ub(E_ID), n = ub(AT(0x6AA8, id)), w = ub(E_W0), r;
	if (n >= 0x10) spas_bgnd(0x7C093Eu);
	sw(0x2040, uw(0x2040) | bit16(n));
	if (ub(E_CNT) == 0) {
		sb(uw(E_NOISE), 0);
		return;
	}
	if (w == 0) {
		sb(uw(E_NOISE), 0xFE);
		us_drop(0);
		return;
	}
	if (ub(E_CNT) == 1 && w > 0x32 && w < ub(AT(0x1C78, id))) sb(AT(0x1C78, id), w);
	if (w > 0x32) us_avg(w);
	sb(uw(E_NOISE), w > 0xFA ? 0xFA : w);
	r = us_ring_len(ub(0x1010));
	if (r != 0) {
		sb(E_BUF, r);
		sb(E_RING, r);
	} else {
		us_drop(0);
	}
}

/* d = 둘째 에코. 울림이 평소보다 길면 그 절반 거리에 물체가 있다고 본다 */
uint8_t us_ring_len(uint8_t d)
{
	uint8_t a = ub(row()), b = ub(AT(0x1C78, ub(E_ID))), w = ub(E_W0);
	if (a >= b) a = b;
	a = u8(a + ub(0x1CA4));
	if (w >= a && d != 0 && (w >> 2) + 0xF > d) return d >> 1;
	return 0;
}

/* F0:926F 줄의 울림 폭 평균. 처음 16번은 더해서 나누고, 그 뒤는 1/256 씩 따라간다 */
void us_avg(uint8_t w)
{
	uint16_t p = row();
	if (ub(p) > 0xC8) {
		sb(p, u8(ub(p) + 1u));
		sb(AT(p, 1), u8((ub(E_W0) >> 4) + ub(AT(p, 1))));
		if (u8(ub(p) - 0xC9u) == 0x10) {
			sb(p, ub(AT(p, 1)));
			sb(AT(p, 1), 0);
		}
	} else {
		sw(p, (uint16_t)(uw(p) + w - ub(p)));
	}
}

/* F0:8A0E 바닥·자기 울림 문턱보다 가까운 에코를 뺀다 */
void us_floor(void)
{
	uint8_t id = ub(E_ID), lim, a;
	if (us_cross(id)) {
		a = u8((ub(E_W0) >> 3) + ub(E_BUF));
		lim = spec(id);
		if (lim & 1) lim = u8(lim + 1u);
		lim >>= 1;
		lim = u8(lim + (us_nbr_near(id) == 1 ? 6u : 0xBu));
		if (a > lim) lim = 0;
	} else {
		uint16_t p = row();
		uint8_t n = ub(AT(p, 3)), b;
		lim = u8((ub(E_W0) >> 2) + 6u);
		if (n > 0x20) {
			bset(AT(p, 5), 1);
			lim = us_addsat(lim, n >> 2 >= 0x14 ? 0x14 : n >> 2);
		} else {
			bclr(AT(p, 5), 1);
			a = ub(E_BUF);
			b = ub(0x1010) >> 1;
			if (a == b || b + 1 == a || a + 1 == b) lim = 0;     /* 둘째가 두 배 거리: 진짜 에코의 되울림 */
			if (lim > 0x11) lim = 0x11;
		}
	}
	if (lim == 0 || ub(E_RING) != 0) return;
	for (uint8_t i = 0; i < 8; i++) {
		if (ub(E_BUF) == 0 || ub(E_BUF) > lim) return;
		us_drop(0);
	}
}

/* F0:8ADF 교차 자리의 양쪽 직접 센서가 모두 가까우면 1 */
uint8_t us_nbr_near(uint8_t id)
{
	if (!us_cross(id)) spas_bgnd(0x7C0AF1u);
	uint8_t a = nbr(id, 0), b = nbr(id, 1);
	if (us_cross(a)) a = nbr(a, 0);
	if (us_cross(b)) b = nbr(b, 1);
	if (us_cross(a) || us_cross(b) || a == b) spas_bgnd(0x7C0B50u);
	return uw(DIST(a)) < 0x32 && uw(DIST(b)) < 0x32 && us_nbr_sum(a, b, id) == 1;
}
uint8_t us_nbr_sum(uint8_t a, uint8_t b, uint8_t id)
{
	uint8_t v = us_addsat(ub(AT(DIST(a), 1)), ub(AT(DIST(b), 1))) >> 1;
	return (spec(id) >> 1) + 0xE > v;
}

/* F0:8BD2 [2021–2025] 가 정한 거리(고정 물체, 견인 고리 따위)의 에코를 뺀다 */
void us_ghost(void)
{
	uint8_t id = ub(E_ID);
	if (us_cross(id)) {
		if (spec(id) != 0xFF) return;
		sb(E_CNT, 0);
		zero(E_BUF, 8);
		return;
	}
	uint8_t r = ub(AT(0x6EE7, id)), at = ub(AT(0x2021, r)), all, tol, hi, lo, was, k = 0;
	if (at == 0) return;
	all = at >> 7;
	at &= 0x7F;
	tol = ub(0x2020) != 0 ? 4 : 8;
	hi = at < 0x46 ? us_addsat(at, tol) : 0xFF;
	lo = us_subsat(at, tol);
	was = ub(AT(0x1C9E, r));
	sb(AT(0x1C9E, r), 0);
	for (uint8_t i = 0; i < 8; i++) {
		uint8_t v = u8(us_cm(ub(AT(E_BUF, k))));
		if (v <= lo) {
			k++;
			continue;
		}
		if (hi == 0xFF) {
			us_cut(k);
			return;
		}
		if (v >= hi) return;
		if (all || was == 0 || (was > v ? was - v < 6 : v - was < 6)) us_drop(k);
		sb(AT(0x1C9E, r), v);
		if (!all) return;
	}
}

void us_div_near(void)
{
	uint8_t id = ub(E_ID);
	if (uw(AT(TRK(id), 6)) != 0xFFFF && uw(DIST(id)) < 0x64) sb(E_DIV, 6);
}

/* F0:8D0C → 8D1D 앞 에코 다섯과 견줘 움직인 폭 안에서 짝이 있는 것만 남긴다. 이번 에코는 다음을 위해 적는다 */
void us_match(void)
{
	uint16_t p = trk();
	uint8_t old[5], i, j = 0, k = 0, lim = moved(p);
	for (i = 0; i < 5; i++) {
		old[i] = ub(AT(p, i));
		sb(AT(p, i), ub(AT(E_BUF, i)));
	}
	i = 0;
	do {
		uint8_t a = ub(AT(E_BUF, i)), b = old[j];
		if (a == 0 || b == 0) break;
		if ((a < b ? b - a : a - b) <= lim) {
			sb(AT(E_BUF, k), a);
			i++;
			k++;
		} else if (a < b) {
			i++;
		} else {
			j++;
		}
	} while (i < 5 && j < 5);
	sb(E_CNT, k);
	for (; k < 8; k++) sb(AT(E_BUF, k), 0);
}

/* F0:8DB6 놓친 에코 자리에 고른 에코를 다시 끼워 둔다 */
void us_put(uint8_t id)
{
	uint16_t p = TRK(id);
	uint8_t v = ub(AT(p, 5));
	for (uint8_t i = 0; i < 5; i++) {
		if (v >= ub(AT(p, i)) && ub(AT(p, i)) != 0) continue;
		for (uint8_t k = 4; k > i; k--) sb(AT(p, k), ub(AT(p, k - 1u)));
		sb(AT(p, i), v);
		return;
	}
}

static void window(uint16_t v, uint8_t st, uint16_t *lo, uint16_t *hi)
{
	*hi = (uint16_t)(st + v);
	*lo = st >= v ? 0 : (uint16_t)(v - st);
}

/* F0:8E1A 앞 에코 자리(TRK +6)나 지금 거리 둘레에 온 첫 에코로 거리를 정한다 */
void us_choose(void)
{
	uint8_t id = ub(E_ID);
	uint16_t p = TRK(id), alo = 0, ahi = 0, blo = 0, bhi = 0, v;
	uint8_t fresh = ub(AT(p, 9)), st = moved(p);
	sb(AT(p, 8), 0);
	v = uw(AT(p, 6));
	if (v != 0xFFFF) window(v, st, &alo, &ahi);
	v = uw(DIST(id));
	if (v != 0 && v != 0xFFFF) window(v, st, &blo, &bhi);
	sw(AT(p, 6), 0xFFFF);
	sb(AT(p, 9), 0);
	for (uint8_t i = 0; i < 8; i++) {
		v = us_widen(ub(AT(E_BUF, i)));
		if (v == 0) break;
		v = us_cm(v);
		if (us_cross(id)) v = us_height(v, spec(id));
		if (i == 0) sw(AT(p, 6), v);
		if (v <= ahi && v >= alo) {
			if (us_hold() != 1) return;
			sw(DIST(id), v);
			sb(AT(p, 5), ub(AT(E_BUF, i)));
			sb(AT(p, 9), 1);
			return;
		}
		if (v <= bhi && v >= blo) return;
	}
	v = uw(DIST(id));
	if ((v < ahi && v > alo) || fresh == 1) {
		us_put(id);
		return;
	}
	bclr(AT(p, 0xA), 0x70);
	sw(DIST(id), 0xFFFF);
	sb(AT(p, 5), 0);
}

/* F0:8F97 줄이 시끄러우면(줄 +C) 새 물체는 4번 이어 보여야 받는다 */
uint8_t us_hold(void)
{
	uint16_t q = AT(trk(), 0xA);
	uint8_t need = (ub(AT(row(), 0xC)) & 3) && uw(DIST(ub(E_ID))) == 0xFFFF ? 4 : 0, n = ub(q) >> 4 & 7;
	if (n < 7) bput(q, 0x70, u8((n + 1u) << 4));
	return (ub(q) >> 4 & 7) >= need;
}

/* F0:8FF6 켠 뒤 두 번째 쏘기에서만: 다른 줄의 소리를 들은 것으로 보이는 먼 거리를 버린다 */
void us_far_drop(void)
{
	uint8_t id = ub(E_ID), own = ub(E_FLG) & 2 ? 0x10 : 0, oth = own ^ 0x10;
	uint16_t o = 0xFFFF, w = 0xFFFF;
	if (uw(0x185E) != 2 || uw(DIST(id)) == 0xFFFF) return;
	for (uint8_t i = 0; i < 0x10; i++) {
		uint16_t v = uw(AT(TRK(oth + i), 6));
		if (v < o && uw(DIST(oth + i)) == 0xFFFF) o = v;
	}
	for (uint8_t i = 0; i < 0x10; i++) if (uw(AT(TRK(own + i), 6)) < w) w = uw(AT(TRK(own + i), 6));
	if (uw(DIST(id)) > o && w > o) sw(DIST(id), 0xFFFF);
}

uint16_t us_nbr_min(uint8_t id)
{
	uint16_t v = uw(AT(0x1C38, 2u * id));
	for (uint8_t k = 0; k < 2; k++) {
		uint8_t n = nbr(id, k);
		if (uw(DIST(n)) != 0xFFFF && ub(AT(0x206E, n)) != 0 && uw(AT(0x1C38, 2u * n)) < v) v = uw(AT(0x1C38, 2u * n));
	}
	return v;
}
uint16_t us_nbr_dist(uint8_t id)
{
	uint16_t v = uw(DIST(id));
	for (uint8_t k = 0; k < 2; k++) {
		uint8_t n = nbr(id, k);
		if (ub(AT(0x206E, n)) == 0 && uw(DIST(n)) < v) v = uw(DIST(n));
	}
	return v;
}

/* F0:9170 고른 거리 [1C38 +]: 가까워지면 바로, 멀어지면 거리의 1/10(5–12)만큼 늦게. [204E +] 1 그대로 2·4 멀어짐 3 가까워짐, [206E +] FF 멀어지는 중 */
void us_smooth(uint16_t pre)
{
	uint8_t id = ub(E_ID), lim = 0;
	uint16_t d = uw(DIST(id)), c = uw(AT(0x1C38, 2u * id)), far = AT(0x206E, id), st = AT(0x204E, id);
	if (d == 0xFFFF) return;
	if (d < 5) d = 5;
	if (c > d) {
		if (ub(far) != 0) {
			c = us_nbr_min(id);
			if (d < pre) d = pre;
			if (c > d) {
				c = d;
				sb(far, 0);
				sb(st, 3);
			}
		} else {
			c = d;
			sb(st, 3);
		}
	} else {
		d = us_nbr_dist(id);
		if (d > pre) {
			d = pre;
			lim = 1;
		}
		uint16_t s = us_step(d);
		if ((uint16_t)(s + c) < d) {
			c = (uint16_t)(d - s);
			sb(far, 0xFF);
			sb(st, 4);
		} else {
			if (ub(st) == 4 && !lim) sb(st, 2);
			if (ub(st) == 3) sb(st, 1);
		}
	}
	sw(AT(0x1C38, 2u * id), c);
}

/* F0:932F 앞 쏘기부터 지난 시간(1.024 ms 단위)을 모든 센서에 더한다 */
void us_time(uint16_t t0)
{
	uint8_t h = t0 >> 8, dt;
	if (ub(0x1FDD) == 0 && ub(0x1FDE) == 0) sb(0x1FDD, h);
	dt = u8(h - ub(0x1FDD)) >> 1;
	sb(0x1FDE, dt);
	sb(0x1FDD, h);
	sb(0x2027, us_addsat(ub(0x2027), dt));
	for (uint8_t i = 0; i < 0x24; i++) sb(AT(TRK(i), 8), us_addsat(ub(AT(TRK(i), 8)), dt));
}

/* ------------------------------------------------------------ 줄 전체 */

/* 울림도 없이 에코만 왔다 */
uint8_t us_quiet(uint16_t rec) { return ub(AT(rec, 1)) == 0 && ub(AT(rec, 7)) != 0; }

/* F0:94CE 줄 상태의 시간: +6 이상 표시가 남은 시간, +8 이상이 이어진 시간, +A 정상이 이어진 시간. +5 b1 = 그 줄을 버린다 */
void us_row_time(uint16_t p, uint8_t dt)
{
	if (dt == 0) return;
	uint16_t v = uw(AT(p, 6));
	v = v > 0xFE ? 0xFE : dt >= v ? 0 : (uint16_t)(v - dt);
	sw(AT(p, 6), v);
	if (v != 0) {
		v = (uint16_t)(dt + uw(AT(p, 8)));
		sw(AT(p, 8), v > 0xFF00 ? 0xFF00 : v);
	} else {
		sw(AT(p, 8), 0);
	}
	if ((uw(AT(p, 0xA)) > 0xC8 && uw(AT(p, 6)) != 0) || (ub(AT(p, 5)) & 2)) {
		sw(AT(p, 0xA), 0);
	} else {
		v = (uint16_t)(dt + uw(AT(p, 0xA)));
		sw(AT(p, 0xA), v > 0xFF00 ? 0xFF00 : v);
	}
	if (uw(AT(p, 8)) == 0 || uw(AT(p, 8)) == 0xFFFF) bclr(AT(p, 5), 2);
	else if (uw(AT(p, 0xA)) == 0) bset(AT(p, 5), 2);
}

/* F0:96A2 바로 온 소리(간격 w ± 이동 폭)를 뺀다 */
void us_trim(uint8_t w)
{
	uint8_t hi, i = 0;
	if (w <= 6) spas_bgnd(0x7C16ADu);
	hi = u8(us_narrow(u8(moved(trk()) + w + 6u)));
	uint8_t lo = u8(us_narrow((uint16_t)(w - 6)));
	for (uint8_t k = 0; k < 8; k++) {
		uint8_t v = ub(AT(E_BUF, i));
		if (v != 0 && hi > v && lo < v) us_drop(i);
		else i++;
	}
}

/* 자리 끝값(FFFF)이면 더 가까운 다른 에코 a 로 바꾼다 */
static uint16_t fallback(uint16_t v, uint8_t h, uint16_t a, uint16_t b, uint8_t ok) { return v == 0xFFFF && h > a && h > b && ok ? a : v; }

/* F0:8275 교차 자리 id 가 옆 센서의 소리를 제대로 듣고 있는지. 0 들음(정상) 1·2 막힘(가까운 에코 1개 이하 / 2개 이상) */
uint8_t us_foe(uint8_t id, uint16_t cap)
{
	if (!us_cross(id)) return 0;
	uint8_t s = spec(id), h = s >> 1, n = 0, multi;
	if (s == 0) return 0;
	us_echo_get(id, cap_of(id, cap));
	sb(E_DIV, 0x12);
	for (uint8_t i = 0; i < 8; i++) {
		uint16_t e = AT(E_BUF, i);
		if (ub(e) >= 0x46) continue;
		sb(e, u8(us_cm(ub(e))));
		if (ub(e) < h && ub(e) != 0) n++;
	}
	us_trim(h);
	multi = ub(E_CNT) > 3;
	uint16_t a = us_cm_i(0), b = us_cm_i(1), c, x, f = AT(FOE(ub(E_ID)), 6);
	sb(AT(FOE(id), 8), ub(AT(TRK(id), 8)));
	c = us_cm_i(0);
	x = !(ub(AT(row(), 5)) & 2) && (h <= a || s <= b) && uw(f) >= h ? uw(f) : c;
	sw(f, fallback(c, h, a, b, 1));
	x = fallback(x, h, a, b, multi);
	return h >= x ? (n <= 1 ? 1 : 2) : 0;
}

/* F0:954B 줄 끝에서 끝까지 듣는 자리 20–23 */
void us_corner(void)
{
	uint8_t id = ub(E_ID), k = u8(id - 0x20u), s = ub(AT(0x1C9C, (ub(E_FLG) & 2) >> 1)), h = s >> 1, multi;
	if (k >= 4) spas_bgnd(0x7C1567u);
	us_trim(h);
	multi = ub(E_CNT) > 3;
	uint16_t a = us_cm_i(0), b = us_cm_i(1), c, x, f = AT(TRK(id), 6);
	us_match();
	sb(AT(TRK(id), 8), 0);
	c = us_cm_i(0);
	x = !(ub(AT(row(), 5)) & 2) && (h <= a || s <= b) && uw(f) >= h ? uw(f) : c;
	sw(f, fallback(c, h, a, b, 1));
	sw(AT(0x1C30, 2u * k), fallback(x, h, a, b, multi));
}
uint8_t us_corner_near(uint8_t side)
{
	uint8_t h = ub(AT(0x1C9C, side)) >> 1;
	return uw(AT(0x1C30, 2u * u8(2u * side + 1u))) <= h || uw(AT(0x1C30, 2u * u8(2u * side))) <= h;
}
uint8_t us_foe_any(uint8_t side)
{
	for (uint8_t i = 0; i < 0x10; i++) if (ub(AT(0x1CA5, (side ? 0x10u : 0u) + i)) != 0) return 1;
	return 0;
}

/* F0:98BA 센서가 물체를 이어서 보는 정도: b2–3 본 횟수(0–3), b0–1 1 놓침 2 새로 */
void us_life(void)
{
	uint8_t id = ub(E_ID);
	uint16_t p = TRK(id), q = AT(p, 0xA);
	uint8_t f = ub(q) >> 2 & 3;
	if (ub(p) == 0) {
		switch (f) {
		case 0: bclr(q, 3); break;
		case 1: bput(q, 3, 1); break;
		case 2: bput(q, 3, 2); break;
		default:
			if (ub(q) & 3) bput(q, 3, 2);
			else bclr(q, 0xC);
		}
		f = ub(q) >> 2 & 3;
		if (f != 0) bput(q, 0xC, u8((f - 1u) << 2));
		return;
	}
	if (f == 1) {
		if (ub(E_BUF) == 0) bput(q, 3, 1);
	} else if (f >= 2) {
		uint8_t held = uw(DIST(id)) != 0xFFFF || (ub(q) & 0x70);
		if (f == 2 && ub(E_BUF) == 0) bput(q, 3, 2);
		else if (held) bclr(q, 3);
		else bput(q, 3, f == 2 ? 1 : 2);
	}
	if (f < 3) bput(q, 0xC, u8((f + 1u) << 2));
}

/* F0:9995 이웃이 본 거리와 맞는지. 1 맞음, 2 어긋남, 0 모름. 원본은 첫 이웃과의 차이를 그대로 둘째 이웃과 견준다 */
uint8_t us_nbr_agree(uint8_t id)
{
	uint8_t v = ub(TRK(id)), r[2] = { 0, 0 };
	if (v == 0) return 0;
	v = u8(us_cm(v));
	if (us_cross(id)) v = u8(us_height(v, spec(id)));
	for (uint8_t k = 0; k < 2; k++) {
		uint8_t n = nbr(id, k);
		uint16_t q = AT(TRK(n), 6);
		if (uw(q) == 0xFFFF || n == id) continue;
		v = v >= uw(q) ? u8(v - ub(AT(q, 1))) : u8(ub(AT(q, 1)) - v);
		uint8_t lim = spec(us_cross(id) ? id : n);
		if (lim >> 1 > v) r[k] = 1;
		else if (v > lim) r[k] = 2;
	}
	if (r[0] == 1 || r[1] == 1) return 1;
	return r[0] == 2 || r[1] == 2 ? 2 : 0;
}

/* F0:9A7B 줄에서 놓치거나 새로 나타난 자리가 자주 바뀌면 시끄러운 줄로 본다 (줄 +C 1·2, +D 0–14) */
void us_block_find(uint8_t first)
{
	uint8_t n = 0, sum = 0;
	uint16_t mask = 0, p = row(), was = uw(AT(p, 0xE));
	for (uint8_t i = 0; i < 0x10; i++) {
		uint8_t f = ub(AT(TRK(first + i), 0xA)) & 3;
		if (f == 0) continue;
		n++;
		sum += f;
		mask |= (uint16_t)(1u << i);
	}
	uint16_t d = AT(p, 0xD);
	if (n > 2 || (n == 2 && (was & mask) != mask && was != 0)) sb(d, u8(ub(d) + (sum < 4 ? 1u : 2u)));
	else if (ub(d) != 0) sb(d, u8(ub(d) - 1u));
	sw(AT(p, 0xE), mask);
	if (ub(d) > 0xE) sb(d, 0xE);
	bput(AT(p, 0xC), 3, ub(d) >= 8 ? 2 : ub(d) >= 3 ? 1 : 0);
	bput(AT(p, 5), 4, ub(d) >= 3 ? 4 : 0);
}

void us_seen(void)
{
	uint8_t id = ub(E_ID), n = ub(E_CNT);
	uint16_t q = AT(0x1FDF, id);
	if (ub(AT(row(), 5)) & 2) {
		uint8_t base = ub(E_FLG) & 2 ? 0x10 : 0;
		for (uint8_t i = 0; i < 0x10; i++) sb(AT(0x1FDF, base + i), 0);
	} else if (uw(DIST(id)) != 0xFFFF) {
		sb(q, ub(q) < 0xF ? u8(ub(q) + 1u) : 0);
	} else {
		sb(q, n == 0 ? 0xF : n == 1 ? 7 : 0);
	}
}

/* F0:83B6 한 줄의 자리 넷 처리 */
void us_shot_run(const us_shot *s)
{
	uint8_t side = s->side, id = s->id[3];
	uint16_t r = side == 1 ? 0x2010 : 0x2000;
	if (id >= 0x20 && id < 0x24 && ub(AT(0x1C9C, side)) != 0) {
		us_echo_get(id, cap_of(id, s->cap));
		bput(E_FLG, 2, side & 1 ? 2 : 0);
		sw(E_ROW, r);
		sb(E_DIV, 6);
		us_corner();
	}
	for (uint8_t i = 0; i < 4; i++) {
		id = s->id[i];
		if (id < 0x20) sb(AT(0x1CA5, id), us_foe(id, s->cap));
	}
	for (uint8_t i = 0; i < 4; i++) {
		id = s->id[i];
		if (id >= 0x20) continue;
		if (id < 0x10 ? side != 0 : side != 1) spas_bgnd(0x7C0462u);
		if (us_quiet(cap_of(id, s->cap)) == 1 || us_corner_near(side) == 1 || (us_foe_any(side) == 1 && !(ub(AT(row(), 0xC)) & 3))) {
			sw(E_ROW, r);
			sw(AT(r, 6), 0xFFFF);
		}
	}
	sw(E_ROW, r);
	us_row_time(r, ub(0x1FDE));
	for (uint8_t i = 0; i < 4; i++) {
		id = s->id[i];
		if (id >= 0x20) continue;
		us_echo_get(id, cap_of(id, s->cap));
		us_echo_kind();
		us_noise();
		us_ringing();
		us_floor();
		us_ghost();
		us_div_near();
		us_match();
		uint16_t pre = uw(DIST(id));
		if (uw(AT(TRK(id), 6)) < pre) pre = uw(AT(TRK(id), 6));
		us_choose();
		us_life();
		us_far_drop();
		us_smooth(pre);
		if (ub(AT(row(), 5)) & 2) {
			sw(DIST(id), 0xFFFF);
			sb(AT(TRK(id), 8), 0);
			if (ub(AT(row(), 0xC)) & 3) bclr(AT(TRK(id), 0xA), 0x70);
		}
		us_seen();
	}
	for (uint8_t i = 0; i < 4; i++) {
		id = s->id[i];
		if (id >= 0x20) continue;
		uint16_t p = TRK(id);
		if ((us_nbr_agree(id) == 1 && ub(p) != 0) || (ub(AT(p, 0xA)) & 0x70)) bclr(AT(p, 0xA), 0xF);
		uint8_t one = ub(E_FLG) & 2;
		if (id == (one ? 0x16 : 6)) us_block_find(one ? 0x10 : 0);
	}
}

/* F0:8679 고른 거리를 한꺼번에 다시 정한다. n: 0 4 6 → 줄 0 없음(FF), 1 5 7 → 줄 0 멀어짐, 2 4 7 → 줄 1 없음, 3 5 6 → 줄 1 멀어짐 */
void us_dist_copy(uint8_t n)
{
	static const uint8_t act[8][2] = { { 1, 0 }, { 2, 0 }, { 0, 1 }, { 0, 2 }, { 1, 1 }, { 2, 2 }, { 1, 2 }, { 2, 1 } };
	if (n >= 8) return;
	for (uint8_t i = 0; i < 0x20; i++) {
		uint8_t a = act[n][i >> 4];
		if (a == 0) continue;
		uint16_t v = uw(DIST(i));
		if (v > 5 && v != 0xFFFF) v = (uint16_t)(v - us_step(v));
		if (a == 1) v |= 0xFF;
		sw(AT(0x1C38, 2u * i), v);
		sb(AT(0x206E, i), a == 2 ? 0xFF : 0);
		sb(AT(0x204E, i), a == 2 ? 4 : 3);
	}
}

/* F0:9810 주차 공간 판정에 넘길 에코 넷(mm)과 폭 둘 */
void us_wall(uint8_t id, uint16_t cap, uint16_t out)
{
	uint16_t rec = cap_of(id, cap);
	if (id >= 0x20) spas_bgnd(0x7C1823u);
	zero(out, 0xA);
	us_echo_get(id, rec);
	uint8_t first = us_cross(id) ? 0 : 1;            /* 자기 소리면 첫 에코는 울림 */
	sb(AT(out, 8), ub(AT(E_W0, first)));
	sb(AT(out, 9), ub(AT(E_W1, first)));
	for (uint8_t i = first; i < first + 4 && i < ub(E_CNT); i++) sw(AT(out, 2u * (i - first)), us_cm_at(AT(E_BUF, i)));
}

/* ------------------------------------------------------------ 기록 하나 (E5) */

void us_park_feed(uint8_t n, const us_shot *s)
{
	static const uint8_t ids[4][2] = { { 0x00, 0x01 }, { 0x0F, 0x0E }, { 0x10, 0x11 }, { 0x1F, 0x1E } };
	uint16_t last = AT(0x15F3, 4u * n), wraps = AT(last, 2);
	if (s->t0 < uw(last)) sw(wraps, (uint16_t)(uw(wraps) + 1u));
	sw(last, s->t0);
	us_wall(ids[n][0], s->cap, 0x164E);
	us_wall(ids[n][1], s->cap, 0x1644);
	/* 첫 에코 줄과 그 폭, 이웃 줄과 그 폭, t0 (E2:8E99 8EB8 8ED7 8EF6). t0 이 넘친 수도 넘기지만 받는 쪽이 쓰지 않는다 */
	static void (*const feed[4])(uint8_t *, uint8_t, uint8_t, uint8_t *, uint8_t, uint8_t, uint16_t) = { e2_8e99, e2_8eb8, e2_8ed7, e2_8ef6 };
	feed[n](um(0x164E), ub(0x1656), ub(0x1657), um(0x1644), ub(0x164C), ub(0x164D), s->t0);
}

void us_rec_done(uint8_t slot, uint8_t now)
{
	uint16_t rec = REC(slot), pat, drv = uw(AT(rec, 3));
	uint8_t type = ub(rec);
	us_shot s = { .t0 = uw(AT(rec, 1)), .cap = AT(rec, 7) };
	pat = PAT(type);
	if (type < 5) {
		us_time(s.t0);
		for (s.side = 0; s.side < 2; s.side++) {
			uint8_t e0 = s.side ? 0x10 : 0, e1 = s.side ? 0x1F : 0xF;
			for (uint8_t i = 0; i < 4; i++) s.id[i] = ub(AT(pat, 9u + 4u * s.side + i));
			us_shot_run(&s);
			if (now == 0 || !(drv & (s.side ? 0xC0F0 : 0x300F))) continue;
			if (s.id[0] == e0 || s.id[1] == e0) us_park_feed(u8(2u * s.side), &s);
			if (s.id[0] == e1 || s.id[1] == e1) us_park_feed(u8(2u * s.side + 1u), &s);
		}
		bset(0x16E2, 1);
		us_shot_count(type);
		us_act_count(1);
		return;
	}
	if (now == 4 && type != 6) return;
	for (s.side = 0; s.side < 2; s.side++) {
		for (uint8_t i = 0; i < 4; i++) {
			uint8_t id = ub(AT(pat, 9u + 4u * s.side + i));
			s.id[i] = id < 0x20 && (uw(AT(0x6AE8, 2u * id)) & drv) ? id : 0xFF;
		}
		if (ub(AT(0x16A6, s.side)) > 0xA) us_fault_shot(&s);     /* 그 줄이 10번 넘게 쏜 뒤부터 */
	}
	bclr(0x16E2, 4);
	if (us_noise_all() == 1) {
		bset(0x16E2, 4);
		if (ub(0x16CC) != 0xFF) sb(0x16CC, u8(ub(0x16CC) + 1u));
	}
	us_act_count(0);
}

void us_shot_count(uint8_t type) { if (type == 0 && uw(0x185E) != 0xFFFF) sw(0x185E, (uint16_t)(uw(0x185E) + 1u)); }

void us_act_count(uint8_t ok)
{
	for (uint8_t i = 0; i < 2; i++) {
		uint16_t p = AT(0x16A6, i);
		if (!(ub(M_ACT) & (i ? 0xA : 5))) sb(p, 0);
		else if (ub(p) != 0xFF && ok == 1) sb(p, u8(ub(p) + 1u));
	}
}

void us_zone_run(uint8_t now)
{
	if ((ub(M_ACT) & 1) && now != 4) us_zone_rear();
	else us_zone_rear_init();
	if ((ub(M_ACT) & 2) && now != 4) us_zone_front();
	else us_zone_front_init();
}
