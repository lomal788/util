/* PAS 거리 경고 (원본 F4:ACD9, B1B0–B9C6, BA2B–BAF8, BE0B–BECA, F9:A9A3–AD46) — 슬롯 3
 *
 * 구역 거리(초음파 269A 앞줄, 26BF 뒷줄) → 칸마다 단계 0–3 → 구역 다섯의 단계 → 505 B1–B5([2A4C] 10칸), 소리 → 505 B6.
 *   단계: 0 없음, 1 멀다, 2 가깝다, 3 아주 가깝다, 7 센서 고장. 거리 문턱은 NV +336–339(cm), 멀어질 때 +5 cm 이력
 *   단계를 두 벌 만든다: s = 0 은 화면(칸마다), s = 1 은 소리(가장 가까운 칸 하나, 기어 방향이 볼 칸을 정한다)
 * 소리는 [1183] = 1 이면 snd.c 가 직접 내고, 아니면 505 B6 으로 내보낸다.
 */
#include <string.h>

#include "can_net.h"
#include "cfg.h"
#include "dem.h"
#include "nv_mem.h"
#include "pas.h"
#include "pas_mem.h"
#include "snd.h"
#include "spas_ext.h"
#include "us_mem.h"

#define NVA(o) ((uint16_t)(n16(NV_BASEP) + (o)))

/* FD:7CA7–7D3A. 방향 0 N, 1 R, 2 D(와 그 밖의 앞으로 가는 기어) */
const uint8_t lvl_rom[0x7D3Bu - 0x7CA7u] = {
	0, 1, 2, 3,   /* 7CA7  거리 단 → 단계 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0,   /* 7CAB 뒷줄 s0, 방향 0: 가운데 | 옆 | 끝 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 1,   /* 7CB7 뒷줄 s0, 방향 1: 가운데 | 옆 | 끝 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,   /* 7CC3 뒷줄 s0, 방향 2: 가운데 | 옆 | 끝 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0,   /* 7CCF 뒷줄 s1, 방향 0: 가운데 | 옆 | 끝 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 1,   /* 7CDB 뒷줄 s1, 방향 1: 가운데 | 옆 | 끝 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,   /* 7CE7 뒷줄 s1, 방향 2: 가운데 | 옆 | 끝 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0,   /* 7CF3 앞줄 s0, 방향 0: 가운데 | 옆 | 끝 */
	0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1,   /* 7CFF 앞줄 s0, 방향 1: 가운데 | 옆 | 끝 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0,   /* 7D0B 앞줄 s0, 방향 2: 가운데 | 옆 | 끝 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0,   /* 7D17 앞줄 s1, 방향 0: 가운데 | 옆 | 끝 */
	0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1,   /* 7D23 앞줄 s1, 방향 1: 가운데 | 옆 | 끝 */
	0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0,   /* 7D2F 앞줄 s1, 방향 2: 가운데 | 옆 | 끝 */
};
#define ROM(a) (&lvl_rom[(a) - 0x7CA7u])

/* ------------------------------------------------------------ 단계 (F9:A9A3–AD46) */

uint8_t lvl_a9d0(uint16_t cm, uint8_t old)
{
	uint8_t near = 0xFF;                      /* 지금 단계의 바깥 문턱: +5 cm */
	for (uint8_t i = 0; i < 4; i++) if (*ROM(0x7CA7u + i) == old) { if (i) near = (uint8_t)(i - 1u); break; }
	for (uint8_t i = 0; i < 4; i++) {
		uint8_t lim = pb((uint16_t)(0x1336u + i));
		if (i == near && lim != 0 && lim < 0xFA) lim = (uint8_t)(lim + 5u);
		if (lim <= cm) return *ROM(0x7CA7u + i);
	}
	return 3;                                 /* 원본은 채우지 않은 스택 값. 마지막 문턱(+339)이 0 이라 오지 않는다 */
}
void lvl_a9a3(uint16_t dist, uint16_t st)
{
	for (uint8_t i = 0; i < 6; i++) psb((uint16_t)(st + i), lvl_a9d0(pw((uint16_t)(dist + 2u * i)), pb((uint16_t)(st + i))));
}

/* 단계마다 볼 칸을 고른다. 표 0–3 가운데 두 칸, 4–7 그 옆, 8–B 양 끝 */
void lvl_aa32(uint16_t st, const uint8_t *tab)
{
	static const uint8_t at[6] = { 8, 4, 0, 0, 4, 8 };
	for (uint8_t i = 0; i < 6; i++) {
		uint16_t a = (uint16_t)(st + i);
		if (tab[at[i] + (pb(a) & 3u)] == 0) psb(a, 0);
	}
}

/* 칸 여섯 → 505 의 3비트 단계 넷: 끝 둘은 큰 쪽 */
void lvl_ab15(const uint8_t *st, uint8_t out[2])
{
	uint8_t a = st[0] > st[1] ? st[0] : st[1], b = st[5] > st[4] ? st[5] : st[4];
	out[0] = (uint8_t)((a & 7) | (st[2] & 7) << 3);
	out[1] = (uint8_t)((st[3] & 7) | (b & 7) << 3);
}

/* 가장 가까운 칸만 남긴다. 돌려주는 값은 그 거리(없으면 FF) */
uint8_t lvl_aa9b(uint16_t dist, uint16_t st, uint8_t out[2])
{
	uint8_t min = 0xFF, at = 0xFF, t[6];      /* 단계가 있는 칸은 거리가 FF 보다 작아서 at 은 늘 정해진다 */
	for (uint8_t i = 0; i < 6; i++) {
		uint16_t d = pw((uint16_t)(dist + 2u * i));
		if (pb((uint16_t)(st + i)) == 0 || min <= d) continue;
		at = i;
		min = (uint8_t)d;
	}
	for (uint8_t i = 0; i < 6; i++) t[i] = i == at ? pb((uint16_t)(st + i)) : 0;
	lvl_ab15(t, out);
	return min;
}

uint8_t lvl_ab01(uint8_t a, uint8_t b) { return b != 7 && b > a ? b : a; }
uint8_t lvl_ac92(const uint8_t v[2])          /* 고장(7)을 뺀 가장 큰 단계 */
{
	uint8_t r = lvl_ab01(0, v[0] & 7);
	r = lvl_ab01(r, v[0] >> 3 & 7);
	r = lvl_ab01(r, v[1] & 7);
	return lvl_ab01(r, v[1] >> 3 & 7);
}

static void side(uint8_t out[2], uint8_t s, uint8_t rev, uint16_t dist, uint16_t base, uint16_t tab, uint16_t min)
{
	uint16_t st = (uint16_t)(base + 12u * s);
	lvl_a9a3(dist, st);
	lvl_aa32(st, ROM(tab + 36u * s + 12u * rev));
	if (s == 1) psb(min, lvl_aa9b(dist, st, out));
	else lvl_ab15(pm(st), out);
}
void lvl_rear(uint8_t out[2], uint8_t s, uint8_t rev, uint16_t dist) { side(out, s, rev, dist, 0x35F7, 0x7CAB, 0x35F4); }
void lvl_front(uint8_t out[2], uint8_t s, uint8_t rev, uint16_t dist) { side(out, s, rev, dist, 0x35FD, 0x7CF3, 0x35F5); }

void lvl_ab76(uint8_t s)
{
	for (uint8_t i = 0; i < 12; i++) psb((uint16_t)(0x35F7u + 12u * s + i), 0);
	if (s == 1) { psb(0x35F5, 0xFF); psb(0x35F4, 0xFF); }
}
void lvl_init(void)
{
	psb(0x35F6, 0);
	lvl_ab76(0);
	lvl_ab76(1);
	lvl_limits();
}
void lvl_limits(void)
{
	if (cfg_92d4() == 0) return;
	for (uint8_t i = 0; i < 5; i++) psb((uint16_t)(0x1336u + i), n8(NVA(0x336u + i)));
}
void lvl_abb3(void) { if (pb(0x35F6) != 0) psb(0x35F6, (uint8_t)(pb(0x35F6) - 1u)); }
void lvl_acdc(void) { psb(0x35F6, 0x0A); }
void lvl_ace2(void) { psb(0x35F6, 0); }
uint8_t lvl_ace6(void) { return pb(0x35F6) != 0; }
uint8_t lvl_acee(void) { return pb(0x35F4); }
uint8_t lvl_acf2(void) { return pb(0x35F5); }

/* ------------------------------------------------------------ 소리 시간 여섯 개 (20 ms 단위, 슬롯 3) */

static const struct { uint16_t cnt, flg; uint8_t run, end; } tmr[6] = {
	{ 0xAEA2, W_B1, 0x01, 0x02 }, { 0xAEA4, W_B1, 0x04, 0x08 }, { 0xAEA6, W_B1, 0x20, 0x40 },
	{ 0xAEA8, W_B0, 0x01, 0x02 }, { 0xAEAA, W_B0, 0x20, 0x40 }, { 0xAEAC, W_B0, 0x08, 0x10 },
};
void warn_tmr(uint8_t n, uint16_t t)
{
	psw(tmr[n].cnt, t);
	pclr(tmr[n].flg, tmr[n].run | tmr[n].end);
}
uint8_t warn_go(uint8_t n)
{
	if (pb(tmr[n].flg) & tmr[n].run) return 0;
	pset(tmr[n].flg, tmr[n].run);
	pclr(tmr[n].flg, tmr[n].end);
	return 1;
}
uint8_t warn_done(uint8_t n) { return (pb(tmr[n].flg) & tmr[n].end) != 0; }
uint8_t warn_ba2b(void) { return (pb(W_B0) & 0x20) != 0; }
uint8_t warn_ba57(void) { return pw(0xAEA0) == 0; }
void warn_bae7(void)
{
	psw(0xAEA0, 0);
	psb(0xAE9E, 0);
	psb(0x2AC2, 0);
	psb(0xAE9F, 0);
}
void warn_bf99(void) { psb(0x2AB4, 1); }      /* 켤 때 소리 */
void warn_bf9f(void) { psb(0x2AB5, 1); }      /* 고장 소리 */
void warn_bfa5(uint8_t v) { psb(W_ON, v); }

/* ------------------------------------------------------------ 처음 값과 슬롯 3 */

void warn_init(void)
{
	psb(W_B1, 0);
	psb(W_B0, 0);
	psw(0xAEA0, 0);
	psb(0x1185, 0);
	psb(0xAEAF, 0);
	psb(0xAEAE, 0);
	for (uint8_t n = 0; n < 6; n++) warn_tmr(n, 0);
	for (uint16_t a = 0x2ABA; a <= 0x2ACA; a++) psb(a, 0);
	for (uint16_t a = 0xAE91; a <= 0xAE9F; a++) psb(a, 0);
	if (cfg_92d4() != 0) {
		psw(0xAE91, (uint16_t)(n16(NVA(0x354)) + n16(NVA(0x356))));
		psb(W_READ, 1);
		psb(0x1183, cfg_8473() != 0);
		psb(0x1184, cfg_8484() != 0);
	} else {
		psb(W_READ, 0);
	}
	for (uint16_t a = 0x2AB4; a <= 0x2AB9; a++) psb(a, 0);
	psb(0xAEB2, 0);
	psb(0x1186, 0);
	psb(0x1187, 0);
	lvl_init();
}
void warn_b85c(void) { if (pb(W_READ) == 1) psb(W_READ, 0); }

/* 센서 값이 없다는 표시(2005·2015 b1)가 사라진 순간에만 AEB0 b2: 거리를 모두 지우고 초음파를 다시 시작시킨다 */
void warn_acd9(void)
{
	uint8_t v = ((ub(0x2005) | ub(0x2015)) & 2) != 0;      /* E4:8EA0 */
	psb(0x1186, v);
	if (v == pb(0x1187)) { pclr(W_B0, 4); return; }
	if (v != 1) pset(W_B0, 4);
	psb(0x1187, v);
}

void warn_slot3(void)
{
	if (pb(W_READ) == 0) warn_init();
	else if (pb(W_READ) != 1) spas_bgnd(0x7D386Fu);
	for (uint8_t n = 0; n < 6; n++) {
		if ((pb(tmr[n].flg) & tmr[n].run) == 0) continue;
		uint16_t t = pw(tmr[n].cnt);
		if (t != 0) psw(tmr[n].cnt, (uint16_t)(t - 1u));
		else pset(tmr[n].flg, tmr[n].end);
	}
	warn_acd9();
	if ((pb(W_B0) & 4) == 0) { warn_run(); return; }
	for (uint16_t o = 0; o < 12; o += 2) {
		sw((uint16_t)(0x26AF + o), 0xFF);
		sw((uint16_t)(0x268A + o), 0xFF);
		psw((uint16_t)(W_FRONT + o), 0xFF);
		psw((uint16_t)(W_REAR + o), 0xFF);
	}
	for (uint16_t o = 0; o < 14; o += 2) {
		sw((uint16_t)(0x26BF + o), 0xFF);
		sw((uint16_t)(0x269A + o), 0xFF);
	}
	sb(M_IN_LOCK, 1);                         /* E4:92FE */
}

/* ------------------------------------------------------------ 거리 → 단계 (F4:B2E7) */

/* 기어 → 방향: 0 N, 1 R, 2 앞으로. 돌려주는 값 1 = 아는 기어. P 와 9–F 는 0 */
uint8_t warn_gear(uint8_t gear, uint8_t *rev)
{
	*rev = 0;
	if (gear == 0 || gear > 8) return 0;
	*rev = gear == 6 ? 0 : gear == 7 ? 1 : 2;
	return 1;
}

void warn_unpack(const uint8_t in[2], uint8_t out[5])
{
	out[0] = in[0] >> 3 & 7;
	out[1] = in[0] & 7;
	out[2] = in[1] & 7;
	out[3] = in[1] >> 3 & 7;
	out[4] = out[0] > out[2] ? out[0] : out[2];
}

/* 고장 난 센서의 칸은 7 */
void warn_fault(uint8_t v[2], uint8_t rear)
{
	uint32_t m = dem_fault_mask();
	if (rear != 0) {
		if (m & 0x04) v[0] |= 0x07;
		if (m & 0x08) v[0] |= 0x38;
		if (m & 0x20) v[1] |= 0x38;
		if (m & 0x10) v[1] |= 0x07;
	} else {
		if (m & 0x00C0) v[0] |= 0x07;
		if (m & 0x0100) v[0] |= 0x38;
		if (m & 0x0C00) v[1] |= 0x38;
		if (m & 0x0200) v[1] |= 0x07;
	}
}

static void clip(uint16_t d, uint16_t lim, uint16_t src) { if (pw(d) > uw(lim)) psw(d, uw(src)); }

void warn_run(void)
{
	uint8_t v[2], lv[10] = { 0 }, rsnd = 0xFF, fsnd = 0xFF, rl = 0, fl = 0, on, rev = 0, known = 0;
	uint8_t mode = pas_b20f(), gear = can_a365(), at = cfg_9775();
	if (pb(W_ON) == 0) {
		on = 0;
		if (mode == 2) {                      /* 앞뒤 센서 모두 고장: 화면만 */
			on = 1;
			v[0] = v[1] = 0x3F;
			warn_fault(v, 0);
			warn_unpack(v, lv);
			v[0] |= 0x3F;
			v[1] |= 0x3F;
			warn_fault(v, 1);
			warn_unpack(v, lv + 5);
		}
		goto out;
	}
	on = 1;
	if (pb(0x1186) == 1) goto out;
	if (at == 1) known = warn_gear(gear, &rev);
	else rev = can_a289() == 1;
	int go;
	if (pas_b288() == 0 && rev == 1) go = 0;  /* 후진을 아직 거르는 중 */
	else if (at != 1) go = 1;
	else if (gear == 0) go = 0;
	else if (gear == 6 && pas_b28c() == 0) go = 0;
	else go = known != 0;
	if (!go) {
		on = 0;
		goto out;
	}
	for (uint16_t o = 0; o < 12; o += 2) {
		psw((uint16_t)(W_FRONT + o), uw((uint16_t)(0x269A + o)));
		psw((uint16_t)(W_REAR + o), uw((uint16_t)(0x26BF + o)));
	}
	clip(0x2AAC, 0x26A6, 0x268E);
	clip(0x2AAE, 0x26A6, 0x2690);
	clip(0x2AA0, 0x26CB, 0x26B3);
	clip(0x2AA2, 0x26CB, 0x26B5);
	lvl_front(v, 0, rev, W_FRONT);
	warn_fault(v, 0);
	warn_unpack(v, lv);
	lvl_rear(v, 0, rev, W_REAR);
	warn_fault(v, 1);
	warn_unpack(v, lv + 5);
	lvl_front(v, 1, rev, W_FRONT);
	fl = lvl_ac92(v);
	fsnd = fl == 3 ? 0 : lvl_acf2();
	lvl_rear(v, 1, rev, W_REAR);
	rl = lvl_ac92(v);
	rsnd = rl == 3 ? 0 : lvl_acee();
	if (rl != 0 && rl != 7 && fl != 0 && fl != 7) {          /* 둘 다 있으면 단계가 큰 쪽(같으면 뒤)만 소리 */
		if (rl < fl) { rl = 0; rsnd = 0xFF; }
		else { fl = 0; fsnd = 0xFF; }
	}
out:
	can_net_a6a8(lv);
	can_net_a69a(on);
	warn_beep(rsnd, fsnd, fl, rl);
}

/* ------------------------------------------------------------ 소리 고르기 (F4:B5CD) */

static void can_beep(uint8_t hi, uint16_t t)
{
	can_net_a63f(2, 0);
	can_net_a65e(hi, 3);
	if (t == 0) return;
	warn_tmr(5, t);
	warn_go(5);
}

void warn_beep(uint8_t rsnd, uint8_t fsnd, uint8_t flvl, uint8_t rlvl)
{
	uint8_t busy = 0, own = pb(0x1183) == 1;
	if (own) busy = snd_say_busy() != 0 || snd_fault_busy() != 0;
	else if (pb(0x1184) == 1) busy = can_a667() != 0;
	if (pb(0x2AB5) != 0 && (pb(W_B0) & 1) && warn_done(3) != 1) psb(0x2AB5, 0);      /* 고장 소리는 200 ms 안에 다시 내지 않는다 */
	if (busy) return;
	if (pb(0x2AB5) != 0) {
		warn_tmr(3, 0x0A);
		warn_go(3);
		if (own) { snd_dist(0xFF, 0xFF); snd_fault(); }
		else can_beep(1, 0x4B);
		psb(0x2AB5, 0);
		return;
	}
	if (pb(0x2AB4) != 0) {
		if (warn_done(0) != 0 || (pb(W_B1) & 1) == 0) {
			if (own) { snd_dist(0xFF, 0xFF); snd_say(0); }
			else can_beep(3, 0x14);
		}
		psb(0x2AB4, 0);
		return;
	}
	if (pb(0x2AB6) != 0) {                    /* HMI 안내 소리 (warn_hmi 가 고른 것) */
		if (own) {
			snd_dist(0xFF, 0xFF);
			snd_say(pb(0x2AB7));
		} else {
			static const uint8_t len[8] = { 0x23, 0, 0, 0x17, 0x0D, 0x23, 0x17, 0x17 };
			uint8_t k = pb(0x2AB8), t = k >= 4 && k < 12 ? len[k - 4] : 0;
			can_beep(k, t);
			if (t == 0) spas_bgnd(0x7D3707u);
		}
		if (pb(0x2AB7) == 3 || pb(0x2AB8) == 9) { warn_tmr(0, 0x32); warn_go(0); }
		psb(0x2AB6, 0);
		return;
	}
	if (own) { snd_dist(rsnd, fsnd); return; }
	if (warn_done(5) == 0 && (pb(W_B0) & 8)) return;         /* 안내 소리가 끝날 때까지 거리 소리를 내지 않는다 */
	can_net_a63f(0, flvl);
	can_net_a63f(1, rlvl);
}

/* F4:B23F HMI 부호(505 B0) → 소리 번호. 부호가 바뀌어 새 소리가 있으면 2AB6 */
void warn_hmi(uint8_t code)
{
	uint8_t old = pb(0x2AB8), n8_ = 0, n7 = 0;
	switch (code) {
	case 0x0D: n8_ = 7; n7 = 2; break;
	case 0x11: case 0x12: case 0x13: case 0x14: n8_ = 8; n7 = 4; break;
	case 0x19: n8_ = 0x0B; n7 = 5; break;
	case 0x1A: n8_ = 0x0A; n7 = 6; break;
	case 0x1C: n8_ = 4; n7 = 1; break;
	case 0x1E: n8_ = 9; n7 = 3; break;
	case 0x1F:
		if (pb(0x1188) != 0x1F) psb(0x2AB5, 1);
		n8_ = old;
		break;
	default: break;
	}
	psb(0x2AB8, n8_);
	if (n7) psb(0x2AB7, n7);
	psb(0x1188, code);
	if (old != n8_ && n8_ != 0) psb(0x2AB6, 1);
}
