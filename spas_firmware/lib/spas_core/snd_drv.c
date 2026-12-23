/* 소리 구동부 (원본 F7:8830–8FFF, F4:8000–80C0, F9:9120–9335) — 5 ms 틱으로 울림과 쉼을 센다
 *
 * 음 한 벌은 6바이트: +0 한 바퀴 틱(FF 되풀이 없음) +1 울림 틱 +2 그 값의 사본 자리 +3 크기(0–3F, b7 끊김 없이) +4 음높이 +5 표시
 *   +5 b0 앞쪽 b2 끊김 없는 소리 b3 거리 둘 다 0(번갈아) b4 번갈 차례가 됨 b6 아직 넘기지 않음
 *   2FAA 미뤄 둔 것, 2FBA 다음 것, 2FC7 지금 울리는 것
 *   2FB0 지금 거리가 이어진 횟수, 2FB2 거리가 없어진 뒤, 2FB3–2FB6 크기를 바꿔 가는 셈, 2FB7 앞 거리, 2FB8 번갈기 세기, 2FB9 바퀴 안의 틱
 *   2FC2 2FC3 뒤·앞 음높이, 2FC4 거리 FA, 2FC5 앞 크기, 2FC6 뒤 크기, 2FCD 표시, 2FCE 2FD4 크기를 바꿔 가는 길 두 벌, 2FDA 전원 정상
 *   113A b0 초기화함 b3 소리가 가라앉음(재도 됨) b4 b5 조용함 b6 큰 소리, 1204 = 1E, 1205 앞서 낸 값
 *   355C–356C 출력 고장 재기: 비켜 둔 음, 3562 3565 (번호·답·이어진 횟수), 3568, 3569 문턱, 356A b0 합선 b1 시험 소리(쓰는 곳 없음), 356C 비켜 둔 크기
 */
#include <string.h>

#include "hal.h"
#include "park_mem.h"
#include "pas_mem.h"
#include "snd.h"
#include "spas_ext.h"

#define NEXT  0x2FBAu
#define NOW   0x2FC7u
#define HELD  0x2FAAu
#define NEXTF 0x2FBFu
#define NOWF  0x2FCCu
#define NOWV  0x2FCAu
#define AT    0x2FB9u
#define DRV   0x2FCDu
#define RUN   0x2FB0u
#define LINEF 0x113Au

static const uint8_t blank[6] = { 0xFF, 0x0F, 0x14, 0x00, 0x5D, 0x40 };     /* FD:74E7 */

static void copy(uint16_t to, const uint8_t *from) { memcpy(km(to), from, 6); }

/* ------------------------------------------------------------ 핀 */

/* F4:803C  부저는 하나라 뒤와 앞을 OR 한다. b7 음, b0–6 크기 */
void drv_out(uint8_t rear, uint8_t front)
{
	if (rear != 0 && front != 0) spas_bgnd(0x7D0046u);
	if ((front & 0x7F) > 0x3F) spas_bgnd(0x7D0050u);
	if ((rear & 0x7F) > 0x3F) spas_bgnd(0x7D005Au);
	uint8_t v = rear | front;
	kclr(LINEF, 0xF0);
	if (v == 0) kset(LINEF, 0x30);
	else if ((front & 0x7F) > 8 || (rear & 0x7F) > 8) kset(LINEF, 0x40);
	hal_snd_out(v);
}

void drv_init(void)
{
	ksw(0x2FC0, 0);
	ksb(0x2FC2, 0x5D);
	ksb(0x2FC3, 0x3F);
	ksb(0x2FC4, 0xFA);
	kset(LINEF, 1);
	ksb(0x356C, 0); ksb(0x356B, 0); ksb(0x3568, 0); kclr(0x356A, 3);        /* F9:9120 */
	ksb(AT, 0xFF);
	copy(NEXT, blank);
	drv_out(0, 0);
	hal_snd_init();                           /* F4:8034 */
	if (kb(DRV) & 6) ksw(RUN, 0xFFFF);
	ksb(0x2FB7, 0xFF);
	if (kb(0x2FD3) == 0) ksb(0x2FD3, 5);
	if (kb(0x2FD9) == 0) ksb(0x2FD9, 5);
}

/* ------------------------------------------------------------ 부탁 */

void drv_clear(void)
{
	copy(NEXT, blank);
	kset(DRV, 8);
}

/* F7:888F 88B8 */
void drv_one(uint8_t side, uint8_t pitch)
{
	uint8_t v = kb(side ? 0x2FC5 : 0x2FC6);
	if (pitch == 0) spas_bgnd(side ? 0x7DC8BDu : 0x7DC894u);
	if ((uint8_t)(v << 1) > 0x7E) spas_bgnd(side ? 0x7DC8C7u : 0x7DC89Eu);
	copy(NEXT, blank);
	ksb(NEXT + 4, pitch);
	kset(NEXTF, side ? 5 : 4);
	ksb(NEXT + 3, v);
	if ((uint8_t)(v << 1) == 0) spas_bgnd(side ? 0x7DC8DCu : 0x7DC8B3u);
}

/* F7:8D12  거리 cm → 한 바퀴 틱. 0 이어서 */
static uint8_t cycle(uint8_t cm)
{
	if (cm == 0) return 0;
	int16_t d = (int16_t)(uint16_t)(kb(0x2FC4) - 1), n = (int16_t)((cm - 1) * 0x50);
	uint16_t q = d == 0 ? 0xFFFFu : (uint16_t)(n / d);
	q = q > 0xFF ? 0xFF : q;
	return q + 0x14 > 0xFF ? 0xFF : (uint8_t)(q + 0x14);
}

/* 거리가 정한 값 바뀐 채로 이어지면 크기를 차츰 r[4] 까지 줄인다 (2FCD b1 b2 를 켰을 때만. 이 펌웨어에서는 켜는 곳이 없다) */
static void drv_ramp(const uint8_t *r)
{
	if (!(kb(DRV) & 6)) return;
	if (kb(NOWV) < r[4]) {
		if (kb(DRV) & 0x08) { kclr(DRV, 0x08); kset(DRV, 0x80); }
		if (kb(DRV) & 0x40) {
			kclr(DRV, 0x41);
			ksw(RUN, 0);
			copy(NOW, km(NEXT));
			ksb(0x2FB7, 0xFF);
		}
		return;
	}
	uint16_t from = b16(r), len = b16(r + 2), end = (uint16_t)(from + len);
	if (r[4] <= 3) spas_bgnd(0x7DCB27u);
	if (from == 0xFFFF) spas_bgnd(0x7DCB36u);
	if (end == 0xFFFF) spas_bgnd(0x7DCB47u);
	if (r[4] > 0x3F) spas_bgnd(0x7DCB4Fu);
	if ((kb(DRV) & 0x88) && !(kb(DRV) & 0x20)) { kclr(DRV, 0x88); kset(DRV, 0x20); }
	if (kb(DRV) & 0x40) {
		kclr(DRV, 0x41);
		ksw(RUN, 0);
		copy(NOW, km(NEXT));
		ksb(0x2FB7, 0xFF);
	}
	uint8_t other = (kb(NOWF) ^ kb(NEXTF)) & 1, now = kb(NOW), run = 0;
	if (other) kset(DRV, 8);
	if (kw(RUN) < 2 || (kw(RUN) >= from && kb(0x2FB7) + r[5] < now && now <= 0xFA)) ksb(0x2FB7, (uint8_t)(now - r[5]));
	else if (kw(RUN) >= from && now < kb(0x2FB7) && now <= 0xFA) ksb(0x2FB7, now);
	/* 같은 쪽이거나 번갈아 우는 중이고, 거리가 다시 가까워지지 않았다 */
	if (!other || (kb(NEXTF) & 8)) run = kb(0x2FB7) <= kb(NEXT) && !(kb(NOWF) & 4) && !(kb(NEXT + 3) & 0x80) && kw(RUN) != 0xFFFF;
	if (!run) run = (kb(DRV) & 4) && kw(RUN) != 0xFFFF;
	if (!run) {
		ksw(RUN, 0);
		kclr(DRV, 1);
		return;
	}
	if (!(kb(DRV) & 1)) { kclr(DRV, 0x10); kset(DRV, 1); }
	if (kw(RUN) < from) return;
	if (!(kb(DRV) & 0x10)) {
		ksb(0x2FB7, (uint8_t)(now - r[5]));
		uint16_t span = (uint16_t)((uint8_t)((kb(NOWV) - r[4]) << 2) << 8), rem;
		ksw(0x2FB3, len ? span / len : 0xFFFF);
		rem = len ? span % len : span;
		if (rem > 0x400) rem = 0x400;
		if (kb(NOWV) != r[4]) ksw(0x2FB5, (uint16_t)(((uint8_t)(kb(NOWV) << 2) << 8) + 0x400 - rem));
		else ksw(0x2FB5, 0);
		kset(DRV, 0x10);
	}
	uint16_t v = kw(0x2FB5), d = kw(0x2FB3);
	v = v < d ? 0 : (uint16_t)(v - d);        /* F7:8830 */
	ksw(0x2FB5, v);
	ksb(NEXT + 3, (uint8_t)(v >> 10));
	if (end > kw(RUN) && kb(NEXT + 3) >= r[4]) return;
	ksb(NEXT + 3, r[4]);
}

/* F7:8957 */
void drv_dist(uint8_t rear, uint8_t front)
{
	uint8_t slack = 3;
	copy(NEXT, blank);
	if (front > 0xFA && front != 0xFF) spas_bgnd(0x7DC975u);
	if (rear > 0xFA && rear != 0xFF) spas_bgnd(0x7DC980u);
	if (kb(NOW) == 0xFF || rear == 0xFF || front == 0xFF) slack = 0;
	if (front > 0xFA && rear > 0xFA) {        /* 없어졌다: 1E 번까지는 울리던 것을 기억해 둔다 */
		if (kb(0x2FB2) < kb(0x1204)) ksb(0x2FB2, (uint8_t)(kb(0x2FB2) + 1));
		if (kb(NOWV) != 0 && !(kb(NOWF) & 4) && kb(NOW) != 0xFF) copy(HELD, km(NOW));
		if ((kb(DRV) & 6) && kb(0x2FB2) >= kb(0x1204)) {
			ksw(RUN, 0xFFFF);
			ksb(0x2FB7, 0xFF);
			copy(HELD, blank);
		}
		return;
	}
	ksb(0x2FB2, 0);
	if (kb(HELD + 3) != 0) {
		copy(NOW, km(HELD));
		copy(HELD, blank);
	}
	if ((kb(DRV) & 6) && kw(RUN) < 0xFFFD) ksw(RUN, (uint16_t)(kw(RUN) + 1));
	front = cycle(front);
	rear = cycle(rear);
	uint8_t was = kb(NOWF) & 1, side;
	if (front == 0 && rear == 0) {
		kset(NEXTF, 8);
		side = (kb(NOWF) & 0x18) == 0x18 ? !was : was;
	} else if (front == 0) {
		side = 1;
	} else if (rear == 0) {
		side = 0;
	} else if (rear >= front) {
		side = was || rear - front > slack;
	} else {
		side = was && front - rear <= slack;
	}
	if (side) kset(NEXTF, 1);
	if (kb(side ? 0x2FC3 : 0x2FC2) == 0) spas_bgnd(side ? 0x7DCAB2u : 0x7DCAD3u);
	uint8_t v = kb(side ? 0x2FC5 : 0x2FC6), n = side ? front : rear;
	if ((uint8_t)(v << 1) > 0x7E) spas_bgnd(side ? 0x7DCABCu : 0x7DCADDu);
	ksb(NEXT + 4, kb(side ? 0x2FC3 : 0x2FC2));
	ksb(NEXT + 3, v);
	if (n == 0) {
		kset(NEXTF, 4);
		n = 0xFF;
	}
	ksb(NEXT, n);
	drv_ramp(km(0x2FCE) + (kb(NOWF) & 1 ? 6 : 0));
}

/* ------------------------------------------------------------ 틱 */

/* F7:8D94  울리는 틱: 처음 세 틱은 크기를 1/4 1/2 3/4 로 올린다 */
static uint8_t sound_on(void)
{
	uint8_t v = kb(NOWV), at = kb(AT);
	kput(LINEF, 8, at >= (v & 0x80 ? 3 : 0x0A));
	if (v & 0x80) return v & 0x7F;
	switch (at) {
	case 0: v = (uint8_t)((v >> 1) - (v >> 2)); break;
	case 1: v >>= 1; break;
	case 2: v = (uint8_t)(v - (v >> 2)); break;
	default: break;
	}
	return v | 0x80;
}

/* F7:8DEF  쉬는 틱: 세 틱에 걸쳐 내리고, 그 뒤 네 틱은 크기 0 으로 음만 낸다 */
static uint8_t sound_off(void)
{
	uint8_t v = kb(NOWV), n = (uint8_t)(kb(AT) - kb(NOW + 1) - 1);
	kput(LINEF, 8, n >= (v & 0x80 ? 3 : 0x0A));
	if (v & 0x80) return 0;
	if (n >= v) return 0;
	kclr(LINEF, 8);
	switch (n) {
	case 0: return (uint8_t)(0x80 + v - (v >> 2));
	case 1: return (uint8_t)(0x80 + (v >> 1));
	case 2: return (uint8_t)(0x80 + (v >> 1) - (v >> 2));
	case 3: case 4: case 5: case 6: return 0x80;
	default: return 0;
	}
}

/* 다음 것을 넘겨받는다 (F7:8F1C–8F75) */
static void take_next(void)
{
	if (kb(NEXT + 4) == 0) spas_bgnd(0x7DCF26u);
	if (kb(NEXT + 1) == 0) spas_bgnd(0x7DCF2Du);
	if (kb(NEXT + 2) > kb(NEXT)) spas_bgnd(0x7DCF37u);
	hal_snd_init();                           /* F4:8000 */
	/* 크기를 바꿔 가는 중이면 drv_dist 가 넘긴다 */
	if (!(kb(DRV) & 6) || !(kb(DRV) & 0x40) || kb(NEXT) == 0xFF || (kb(NOWF) & 4)) copy(NOW, km(NEXT));
	kclr(NOWV, 0x40);
	hal_snd_pitch(kb(NEXT + 4));
}

void drv_tick(void)
{
	uint8_t now = kb(NOW), v;
	if (!(kb(LINEF) & 1)) spas_bgnd(0x7DCE77u);
	/* 새 거리가 더 짧으면 지금 쉬는 구간을 그만큼 줄인다 */
	ksb(NOW + 2, now != 0xFF && now > kb(NEXT) ? (uint8_t)(kb(NEXT) - kb(NEXT + 1) + kb(NOW + 1)) : 0x14);
	if (kb(AT) < 0xFF) ksb(AT, (uint8_t)(kb(AT) + 1));
	if ((kb(DRV) & 6) && (kb(DRV) & 0x20)) {
		uint8_t end = 0xFF;
		if (now != 0xFF) {
			if (now < kb(NOW + 1)) spas_bgnd(0x7DCEBDu);
			end = (uint8_t)(kb(NEXT) - kb(NEXT + 1) + kb(NOW + 1));
		}
		if (kb(AT) >= end || (kb(NOWF) & 4)) { kclr(DRV, 0x20); kset(DRV, 0x40); }
	}
	if (kb(NEXTF) & 0x40) {
		if (kb(AT) >= kb(NOW + 2)) kclr(NEXTF, 0x40);
		if (kb(NEXTF) & 4) {                  /* 끊김 없는 소리: 같은 쪽이 울리는 중이면 바로 이어 붙인다 */
			if (kb(NOW + 1) >= kb(AT)) {
				if (!((kb(NOWF) ^ kb(NEXTF)) & 1)) kclr(NEXTF, 0x40);
			} else if (!(kb(NEXTF) & 0x40)) {
				ksb(AT, 0);
			}
		}
		if (!(kb(NEXTF) & 0x40)) take_next();
	}
	if (kb(AT) >= kb(NOW) && kb(NOW) != 0xFF) ksb(AT, 0);
	if ((kb(NOWF) & 4) && !(kb(NEXTF) & 0x40) && kb(AT) >= kb(NOW + 1)) ksb(AT, (uint8_t)(kb(NOW + 1) - 1));
	v = kb(NOW + 1) >= kb(AT) ? sound_on() : sound_off();
	if (v == kb(0x1205)) return;
	if (kb(NOWF) & 1) drv_out(0, v);
	else drv_out(v, 0);
	ksb(0x1205, v);
}

/* F7:8FD5 */
uint8_t drv_side(void)
{
	uint8_t f = kb(NOWF);
	if (kb(NOW) == 0xFF && !(f & 6)) return 0;
	if ((f & 2) && kb(NOW + 1) < kb(AT)) return 0;
	return f & 1 ? 2 : 1;
}

/* ------------------------------------------------------------ 출력 고장 재기 (F9:912E) */

static void line_count(uint16_t rec, uint8_t ev, uint8_t st)
{
	uint8_t *p = km(rec);
	p[0] = ev;
	if (p[1] == st) { if (p[2] < 0xFF) p[2]++; }                 /* 92DD */
	else p[2] = 0;
	p[1] = st;
	if (p[2] != 0) snd_line(ev, st);                             /* 92FF  두 번 이어져야 알린다 */
}

/* 큰 소리일 때 전류가 문턱보다 작고 핀이 High 면 합선, 조용할 때 핀이 Low 면 끊김 */
static void line_check(void)
{
	uint8_t f = kb(0x356A), st = 0, pin = !hal_din(HAL_IN_PJ7);
	if (!(kb(LINEF) & 1)) spas_bgnd(0x7E513Au);
	int side = -1;                            /* 새로 넘길 소리의 쪽. [356A] b1 은 켜는 곳이 없다 */
	if ((f & 3) == 3 && kb(NEXT + 3) != 0) {
		uint8_t n = (uint8_t)(kb(0x3568) + 1);
		ksb(0x3568, n);
		if (n <= 0x6E) side = 0;
		else if (n <= 0xDC) side = 1;
		else ksb(0x3568, 0);
	} else {
		ksb(0x3568, 0);
		if (kb(NEXT + 3) != 0) {
			if ((f & 3) == 1) side = 0;                           /* 합선인 동안은 울리던 것과 상관없이 뒤쪽 소리로 계속 잰다 */
			else if ((f & 3) == 2 && (kb(NEXTF) & 1)) side = 1;
		}
	}
	if (side >= 0) {
		copy(NEXT, blank);
		if (side) kset(NEXTF, 1);
		ksb(NEXT + 4, kb(side ? 0x2FC3 : 0x2FC2));
		ksb(NEXT + 3, kb(side ? 0x2FC5 : 0x2FC6));
		ksb(NEXT, 0x64);
	}
	if (!(kb(LINEF) & 8)) return;
	uint8_t v = kb(NOWV), min = v < 0x0C ? 7 : v < 0x23 ? 0x0C : 0x12;
	ksb(0x3569, min);
	if (kb(LINEF) & 0x40) {
		uint8_t low = pb(0x2E33) < min, kept = kb(0x356C);
		if (pin && low) {                     /* 합선: 울리던 것을 비켜 두고 크기를 0F 로 줄인다 */
			st |= 2;
			kset(0x356A, 1);
			if (!(kept & 0x40)) {
				ksb(0x356C, kb(0x2FC6) | 0x40);
				copy(0x355C, km(NEXT));
			}
			ksb(0x2FC6, 0x0F);
		} else if (!pin && !(kept & 0x80) && low) {
			st |= 1;
		} else if (kept & 0x40) {             /* 풀렸다 */
			ksb(0x2FC6, kept & 0xBF);
			ksb(0x356C, 0);
			copy(NEXT, km(0x355C));
			kset(NEXTF, 0x40);
			kclr(0x356A, 1);
		}
		line_count(0x3562, 0x31, st);
	}
	if (kb(LINEF) & 0x10) {
		if (!pin) st |= 1;
		line_count(0x3565, 0x30, st);
	}
}

/* F7:8D41  4틱마다 */
void drv_check(void)
{
	if (!(kb(LINEF) & 1)) spas_bgnd(0x7DCD46u);
	if (kb(NOWF) & 8) {                       /* 앞뒤 거리가 모두 0 이면 25번(500 ms)마다 번갈아 울린다 */
		ksb(0x2FB8, (uint8_t)(kb(0x2FB8) + 1));
		if (kb(0x2FB8) >= 0x19) {
			kset(NOWF, 0x10);
			if (!(kb(NEXTF) & 0x40) || (kb(NEXTF) & 8)) drv_dist(0, 0);
			ksb(0x2FB8, 0);
		}
	} else {
		ksb(0x2FB8, 0);
	}
	if (kb(0x2FDA) != 0) line_check();
}
