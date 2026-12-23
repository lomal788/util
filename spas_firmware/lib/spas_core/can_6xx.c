/* 65C–68D 프레임의 내용 (원본 E3:8000–9191). 개발용 관찰 프레임이라 사양 NV+227 이 0 인 차에서는 나가지 않는다(E0:A294).
 *
 * NV+227 의 아래 4비트가 내용을 고른다
 *   1  초음파: 센서 거리 28개를 9비트씩 이어 붙이고, 센서 방향·상태를 68D 에 싣는다
 *   2  주차: 65C–65F 상태·목표·바퀴 각·위치, 68A–68D 는 첫 바이트가 쪽 번호이고 4틱마다 다음 쪽으로 넘어간다
 * 그 밖의 값이면 0 여덟 개를 보낸다. 68D 의 0쪽 끝 바이트는 이름표 19글자를 한 글자씩 돌린다.
 *
 * 16비트 값은 아래 바이트가 앞이다. RAM 의 결과 줄(330C 따위)은 원본 배치(큰 끝)라 바꿔 싣는다.
 */
#include <string.h>

#include "can_net.h"
#include "cfg.h"
#include "geo.h"
#include "park.h"
#include "park_mem.h"
#include "pas.h"
#include "spas_ext.h"
#include "us.h"

/* 쪽 번호와 이름표 (E3:809B 가 0 으로 만든다) */
#define NAME     0x147Eu    /* 19바이트 */
#define NAME_N   0x13u
#define NAME_AT  0x1491u    /* 다음에 보낼 글자 */
#define PG_68D   0x1492u    /* 0–5 */
#define PG_68C   0x1493u    /* 0–5 */
#define PG_68B   0x1494u    /* 0–7 */
#define PG_68A   0x1495u    /* 0–12 */
#define PG_65F   0x1496u    /* 0 위치, 1 빈 것 */

#define ROW_N    0x79u      /* 결과 줄 하나의 길이 (park_get.c) */

static uint8_t lo(uint16_t v) { return (uint8_t)v; }
static uint8_t hi(uint16_t v) { return (uint8_t)(v >> 8); }
static void le(uint8_t *o, uint16_t v) { o[0] = lo(v); o[1] = hi(v); }
static void swap(uint8_t *o, const uint8_t *p) { o[0] = p[1]; o[1] = p[0]; }
static uint8_t mode(void) { return cfg_a294() & 0x0F; }
static void next(uint16_t page, uint8_t n) { uint8_t v = (uint8_t)(kb(page) + 1); ksb(page, v < n ? v : 0); }
static int parallel(uint8_t kind) { return kind == 2 || kind == 4; }
static int square(uint8_t kind) { return kind == 3 || kind == 5; }

/* 센서 거리 n 개를 9비트씩: 앞 값의 남은 위쪽 비트 위에 다음 값을 얹는다 */
static void dist9(uint8_t *o, uint8_t first, int n)
{
	uint8_t rest = 0;
	for (int i = 0; i < n; i++) {
		uint16_t v = (uint16_t)(e4_9108((uint8_t)(first + i)) << i);
		o[i] = lo(v) | rest;
		rest = hi(v) & (uint8_t)((2u << i) - 1u);
	}
	o[n] = rest;
}

/* ------------------------------------------------------------ 이 프레임만 읽는 값 */

static uint8_t speed_zone(void)                /* E4:8DFC */
{
	uint8_t v = ub(0x15AA);
	if (v > 4) { spas_bgnd(0x790E0Eu); return 0; }
	return v;
}
static uint8_t pas_stage(void)                 /* E3:8000 */
{
	static const uint8_t t[5] = { 0, 0, 1, 2, 7 };
	uint8_t v = pas_b1e1();
	if (v > 4) { spas_bgnd(0x78C014u); return 7; }
	return t[v];
}
/* E4:84A6 */
static uint8_t temp_zone(uint8_t v)
{
	static const uint8_t t[11] = { 0, 1, 1, 2, 2, 2, 2, 3, 3, 4, 5 };
	if (v >= 11) { spas_bgnd(0x7904E2u); return 0; }
	return t[v];
}
/* E3:8036: 묶음 i(앞 가운데·앞 모서리·뒤 가운데·뒤 모서리)의 상태. 쉬거나 2 단계면 0 */
static uint8_t group(uint8_t i)
{
	uint8_t v = temp_zone(ub(i < 2 ? 0x15B6 : 0x15C1));
	return v == 0 || v == 2 ? 0 : (uint8_t)(1 + (i & 1));
}
/* E4:8D9F 8D52: 센서 16개의 2비트 상태(15AE)에서 1 이 아닌 것 가운데 볼 것이 하나도 없으면 1 */
static uint8_t all_one(uint16_t look)
{
	uint32_t st = (uint32_t)uw(0x15AE) << 16 | uw(0x15B0);
	uint16_t m = 0;
	for (int i = 0; i < 16; i++) if ((st >> (2 * i) & 3) != 1) m |= (uint16_t)(1u << i);
	return (m & look) == 0;
}
static uint8_t slot_n(uint8_t which, uint8_t i) { return kb((uint16_t)((which ? 0x31A0 : 0x30AE) + ROW_N * i)); }      /* F7:ACB9 */
static uint8_t square_seen(void)               /* F4:9AE0 */
{
	uint8_t s = kb(0x1B85);
	if (f9_b371() != 0 || e7_bcb9() == 0) return 0;
	return kb(0x1BC7) == 3 || (s >= 1 && s <= 4) ? 1 : 2;                         /* E7:BD27 */
}

/* ------------------------------------------------------------ 65C */

static void b65c(uint8_t *o)                   /* E3:80C2 */
{
	uint8_t kind = f7_bc73(), m = mode(), f;
	if (m == 1) { dist9(o, 0, 7); return; }
	if (m != 2) return;
	uint16_t v = parallel(kind) ? f5_9fd0() : square(kind) ? f4_998c() : 0;
	o[0] = lo(v >> 4);
	f = v >> 12;
	if (parallel(kind) ? f5_a61d() : square(kind) ? f4_9a7e() : 0) f |= 0x10;
	if (kb(0x18CB)) f |= 0x40;                                                  /* F4:99E3 */
	o[1] = f;
	v = (uint16_t)(e4_9108(0) * 10u);
	o[2] = lo(v);
	o[3] = (uint8_t)((hi(v) & 0x1F) | kb(S_WHY) << 5);                          /* F9:B356 */
	o[4] = (uint8_t)(f8_8c8a() << 4 | f8_8c86());
	f = 0;
	if ((int8_t)kb(0x3097) > 0) f |= 0x01;                                      /* F6:A91E */
	if (kb(0x3096)) f |= 0x02;
	if ((int8_t)kb(0x3542) > 0) f |= 0x04;                                      /* F6:A936 */
	if (kb(0x3540)) f |= 0x08;
	if (kb(0x3476)) f |= 0x10;
	if (kb(0x3475)) f |= 0x20;
	if (kb(0x359C)) f |= 0x40;                                                  /* F9:970F */
	if (parallel(kind) ? f5_a023() : square(kind) ? f4_99b3() : 0) f |= 0x80;
	o[5] = f;
	o[6] = kb(K_SCREEN);                                                        /* F1:9892 */
	o[7] = can_9e40();
}

/* ------------------------------------------------------------ 65D: 찾은 자리의 목표 */

static void b65d(uint8_t *o)                   /* E3:82C3 */
{
	uint8_t m = mode(), b[8] = { 0 };          /* 종류가 6 이상이면 원본은 넣지 않은 스택 값을 싣는다 */
	if (m == 1) { dist9(o, 7, 7); return; }
	if (m != 2) return;
	uint8_t kind = f7_bc73(), right = f7_b974();
	if (kind <= 2 || kind == 4) {
		if (right) f8_b76d(b);
		else f8_b78c(b);
	}
	if (square(kind)) {
		if (right) f8_b7ab(f7_af3f(1), b);
		else f8_b7d7(f7_af3f(0), b);
	}
	swap(o, b);
	swap(o + 2, b + 2);
	swap(o + 4, b + 6);
	uint16_t v = (uint16_t)(e4_9108(15) * 10u);
	o[6] = lo(v);
	o[7] = (uint8_t)((hi(v) & 0x1F) | (kb(S_STEP) & 3) << 5);                   /* F9:B35B */
	if (f6_a8e0() == 1) o[7] |= 0x80;
}

/* ------------------------------------------------------------ 65E */

static void b65e(uint8_t *o)                   /* E3:8451 */
{
	static const uint8_t t[6] = { 0, 3, 1, 2, 4, 5 };
	uint8_t m = mode();
	if (m == 1) { dist9(o, 14, 7); return; }
	if (m != 2) return;
	uint8_t kind = f7_bc73();
	if (kind <= 2 || kind == 4) { le(o, f5_9fc4()); le(o + 2, f5_9fc8()); le(o + 4, f5_9fcc()); }
	if (square(kind)) { le(o, f4_9980()); le(o + 2, f4_9984()); le(o + 4, f4_9988()); }
	o[6] = (uint8_t)((kb(0xBB76) != 0) | (kb(0xAE8F) & 7) << 1 | (kind < 6 ? t[kind] : 0) << 4);      /* F9:B38A F4:9ADB */
	if (f7_b974() == 1) o[6] |= 0x80;
	o[7] = kb(0xAEC8) & 7;                                                      /* F5:A048 */
	if (f7_bcc4()) o[7] |= 0x08;
	if (f9_b371()) o[7] |= 0x10;
	if (f7_bc78()) o[7] |= 0x20;
}

/* ------------------------------------------------------------ 65F: 앞뒤 거리와 위치 */

/* 12비트 값 둘. 멈춰 있으면 옆 센서의 거리, 아니면 구역 계산의 앞 두 값(rec) */
static void pair12(uint8_t *o, uint8_t still, uint8_t sensor, uint16_t rec)
{
	uint16_t a, b = 0;
	if (still) a = (uint16_t)(e4_9108(sensor) * 5u);
	else { a = kw(rec) >> 1; b = kw((uint16_t)(rec + 2)) >> 1; }                /* E2:8F1A 8F68 → F3:BF18 */
	b = (uint16_t)(b << 4);
	o[0] = lo(a);
	o[1] = (hi(a) & 0x0F) | lo(b);
	o[2] = hi(b);
}
static void b65f(uint8_t *o)                   /* E3:860F */
{
	uint8_t m = mode();
	if (m == 1) { dist9(o, 21, 7); return; }
	if (m != 2) return;
	if (kb(PG_65F) != 0) { o[7] |= 0x80; ksb(PG_65F, 0); return; }
	uint8_t still = speed_zone() == 0;
	pair12(o, still, 16, 0x27C3);
	pair12(o + 3, still, 31, 0x27AD);
	uint32_t at = (uint32_t)kl(0xAC7F) >> 17;                                   /* F8:B807 → F3:A2A1 */
	o[6] = lo((uint16_t)at);
	o[7] = hi((uint16_t)at) & 0x7F;
	ksb(PG_65F, 1);
}

/* ------------------------------------------------------------ 68A: 결과 줄 여섯과 요약 */

static void row_a(uint8_t *o, const uint8_t *p)      /* E3:897E */
{
	swap(o + 1, p + 0x15);
	swap(o + 3, p + 0x17);
	o[5] = p[0x14];
	o[6] = p[0x13];
	o[7] = p[0x11];
}
static void row_b(uint8_t *o, const uint8_t *p) { swap(o + 1, p + 0x75); }     /* E3:8A4E */

static void row_sum(uint8_t *o, uint8_t which, uint16_t len)     /* 두 줄의 상태 */
{
	o[1] = kb(len);
	o[2] = (uint8_t)(slot_n(which, 1) << 3 | (slot_n(which, 0) & 7));
	if (f7_af3f(which) == 1) o[2] |= 0x40;
}
static uint16_t way_part(uint16_t v)           /* 바퀴 펄스 × 펄스 길이 → cm */
{
	return (uint16_t)((uint32_t)v * (uint8_t)(kb(0xAC63) << 1) / 100u);         /* F2:8115, FD:4EC6, FD:6797 */
}

static void b68a(uint8_t *o)                   /* E3:87A4 */
{
	uint8_t m = mode(), pg;
	if (m == 1) { dist9(o, 28, 4); return; }
	if (m != 2) return;
	o[0] = pg = kb(PG_68A);
	switch (pg) {
	case 0:
		row_sum(o, 1, 0x330B);                                              /* F7:AC82 */
		row_sum(o + 2, 0, 0x3292);                                          /* F7:AC86 */
		o[5] = 0;
		o[6] = speed_zone();
		o[7] = kb(K_WHY);                                                   /* F1:9C4D */
		break;
	case 1: row_a(o, f7_ac7a()); break;
	case 2: row_b(o, f7_ac7a()); break;
	case 3: row_a(o, km(f7_ac8a(1, 0))); break;
	case 4: {
		uint16_t v;
		row_b(o, km(f7_ac8a(1, 0)));
		v = way_part(f8_b80c());
		o[3] = lo(v);
		o[4] = hi(v) & 0x0F;
		v = (uint16_t)(way_part(f8_b819()) << 4);
		o[4] |= lo(v);
		o[5] = hi(v);
		break;
	}
	case 5: row_a(o, km(f7_ac8a(1, 1))); break;
	case 6: row_b(o, km(f7_ac8a(1, 1))); break;
	case 7: row_a(o, f7_ac7e()); break;
	case 8: row_b(o, f7_ac7e()); break;
	case 9: row_a(o, km(f7_ac8a(0, 0))); break;
	case 10: {                                 /* 직각 계산의 결과(1A20): 14비트 셋을 이어 붙인다 */
		const uint8_t *r = km(e7_9b96());
		uint16_t v = b16(r + 7);
		row_b(o, km(f7_ac8a(0, 0)));
		o[2] = (uint8_t)((o[2] & 0x3F) | v << 6);
		o[3] = lo(v >> 2);
		o[4] = hi(v) >> 2;
		v = (uint16_t)((int16_t)b16(r + 3) / 10);
		o[4] = (uint8_t)(o[4] | v << 6);
		o[5] = lo(v >> 2);
		o[6] = (hi(v) & 0x1C) >> 2;
		v = (uint16_t)((int16_t)b16(r + 5) / 10);
		o[6] = (uint8_t)(o[6] | v << 3);
		o[7] = lo(v >> 5);
		break;
	}
	case 11: row_a(o, km(f7_ac8a(0, 1))); break;
	case 12: row_b(o, km(f7_ac8a(0, 1))); break;
	default: break;
	}
	next(PG_68A, 13);
}

/* ------------------------------------------------------------ 68B: 탐지가 재는 중인 두 옆면 (138E 오른쪽·1406 왼쪽) */

static void side_edge(uint8_t *o, const uint8_t *p)      /* E3:8BDB */
{
	swap(o + 1, p + 0x1A);
	swap(o + 3, p + 0x1C);
	swap(o + 5, p + 0x1E);
	o[7] = p[0x4D];
}
static void side_end(uint8_t *o, const uint8_t *p)       /* E3:8C19 */
{
	swap(o + 1, p + 0x2C);
	swap(o + 3, p + 0x2E);
	swap(o + 5, p + 0x30);
	o[7] = p[0x10];
}
static void side_len(uint8_t *o, uint8_t *p)             /* E3:8B2D 8C52 */
{
	swap(o + 1, p + 0x73);
	swap(o + 3, p + 0x75);
	uint16_t v = f3_bfa8(p);                                                    /* E2:86DD */
	o[5] = (uint8_t)((p[0x3D] & 3) | (p[0x4F] == 2 ? 4 : 0) | v << 3);
	o[6] = lo(v >> 5);
	o[7] = 0;
}
static void side_now(uint8_t *o, uint16_t a, uint16_t b, uint16_t c, uint16_t d) { swap(o + 1, km(a)); swap(o + 3, km(b)); swap(o + 5, km(c)); o[7] = kb(d); }

static void b68b(uint8_t *o)                   /* E3:8A7B */
{
	uint8_t m = mode(), pg;
	if (m == 1) {
		for (int i = 0; i < 6; i++) o[i] = ub((uint16_t)(0x2042 + i));      /* E4:8EBA */
		o[7] = (uint8_t)((pas_b1e5() << 4 & 0x30) | 0xC0);
		return;
	}
	if (m != 2) return;
	o[0] = pg = kb(PG_68B);
	switch (pg) {
	case 0: side_now(o, 0x13A3, 0x13A5, 0x13A1, 0x139F); break;                 /* E2:8DA7 87EB 87DA 8800 */
	case 1: side_edge(o, e2_8e95()); break;
	case 2: side_end(o, e2_8e95()); break;
	case 3: side_len(o, e2_8e95()); break;
	case 4: side_now(o, 0x141B, 0x141D, 0x1419, 0x1417); break;                 /* E2:8DAB 8712 8701 87FC */
	case 5: side_edge(o, e2_8e91()); break;
	case 6: side_end(o, e2_8e91()); break;
	case 7: side_len(o, e2_8e91()); break;
	default: break;
	}
	next(PG_68B, 8);
}

/* ------------------------------------------------------------ 68C: 자리 여섯의 목표 */

static void b68c(uint8_t *o)                   /* E3:8CCC */
{
	uint8_t m = mode(), pg, b[8] = { 0 };
	if (m == 1) {
		for (int i = 0; i < 6; i++) o[i] = ub((uint16_t)(0x2048 + i));      /* E4:8ED7 */
		o[6] = ub(0x1836);
		return;
	}
	if (m != 2) return;
	o[0] = pg = kb(PG_68C);
	switch (pg) {
	case 0: f8_b76d(b); break;
	case 1: f8_b7ab(0, b); break;
	case 2: f8_b7ab(1, b); break;
	case 3: f8_b78c(b); break;
	case 4: f8_b7d7(0, b); break;
	case 5: f8_b7d7(1, b); break;
	default: break;
	}
	swap(o + 1, b);
	swap(o + 3, b + 2);
	swap(o + 5, b + 6);
	o[7] = lo(b16(b + 4) / 200u);
	next(PG_68C, 6);
}

/* ------------------------------------------------------------ 68D */

uint8_t can_6xx_left;
static uint8_t hex(uint8_t v) { return (uint8_t)(v <= 9 ? '0' + v : 'A' - 10 + v); }
/* 이름표: 사양 부호(FD:65BF, 부호가 없는 판)와 판 번호(FD:65DC), NV+227 을 16진 두 글자로. 처음 한 번 만든다 */
static void name_make(void)
{
	if (kb(NAME) != 0) return;
	uint8_t v = cfg_a294();
	memcpy(km(NAME), "NOT_CODED  " "2.51" " ", 16);
	ksb(NAME + 16, hex(v >> 4));
	ksb(NAME + 17, hex(v & 0x0F));
	ksb(NAME + 18, can_6xx_left);
}
static void b68d_us(uint8_t *o)
{
	o[1] = (uint8_t)((us_dir_get(0) & 3) | (pas_stage() << 2 & 0x1C));          /* 나머지 칸(E3:802A–8034)은 원본도 늘 0 */
	o[4] = (uint8_t)((speed_zone() << 3 & 0x38) | group(0) << 6);
	o[5] = (uint8_t)(group(1) | group(2) << 2 | group(3) << 4);
	if (!all_one(0x80F0)) o[5] |= 0xC0;                                         /* E4:8D9F: 센서 4–7, 15 */
	if (!all_one(0x200F)) o[6] |= 0x03;                                         /* E4:8D52: 센서 0–3, 13 */
	if (ub(0x2005) & 4) o[6] |= 0x80;
	if (ub(0x2005) & 2) o[6] |= 0x40;
	if (ub(0x2015) & 4) o[7] |= 0x02;
	if (ub(0x2015) & 2) o[7] |= 0x01;
}
static void four(uint8_t *o, uint8_t a, uint8_t b, uint8_t c, uint8_t d) { o[0] = lo(e4_9108(a)); o[1] = lo(e4_9108(b)); o[2] = lo(e4_9108(c)); o[3] = lo(e4_9108(d)); }

static void b68d(uint8_t *o)                   /* E3:8D98 */
{
	uint8_t pg;
	uint16_t v;
	name_make();
	if (mode() == 1) { b68d_us(o); return; }
	if (mode() != 2) return;
	o[0] = pg = kb(PG_68D);
	switch (pg) {
	case 0:
		le(o + 1, kw(0x2884));                                              /* E2:8D99 */
		le(o + 3, kw(0x2882));                                              /* E2:87B4 */
		v = kw((uint16_t)(e7_9b80() + 0x13)) / 10u;                         /* F4:9B32 */
		o[5] = lo(v);
		o[6] = (uint8_t)((hi(v) & 0x0F) | (kb(0x18C4) << 4 & 0x70));        /* F4:9A52 */
		o[7] = kb((uint16_t)(NAME + kb(NAME_AT)));
		next(NAME_AT, NAME_N);
		break;
	case 1:
		le(o + 1, kw(0x2917));                                              /* E2:8D8B */
		le(o + 3, kw(0x2915));                                              /* E2:86D6 */
		le(o + 5, kw(0x359D));                                              /* F9:970B */
		o[7] = (uint8_t)((kb(0xA436) & 3) | (kb(0x1A03) << 4 & 0x70));      /* E2:8F15 F4:9A4D */
		break;
	case 2: break;                             /* 원본의 F2:817F–8194 는 늘 0 */
	case 3:
		four(o + 1, 0x16, 0x19, 0x13, 0x1C);
		o[5] = (uint8_t)((square_seen() & 3) << 4);
		o[6] = (uint8_t)(f4_9a26() << 4);
		o[7] = (uint8_t)((kb(0x2CA7) & 7) | (kb(0x2A34) & 7) << 4);         /* F5:A044 F4:9AD7 */
		break;
	case 4: four(o + 1, 0x06, 0x09, 0x03, 0x0C); break;
	case 5:
		if (!square(f7_bc73())) break;
		le(o + 1, e7_9b47());                                               /* F4:9B24 */
		le(o + 3, e7_9b4c());                                               /* F4:9B1F */
		le(o + 5, kw((uint16_t)(e7_9b80() + 1)));                           /* F4:9B29 */
		break;
	default: break;
	}
	next(PG_68D, 6);
}

void can_6xx_build(uint8_t n, uint8_t o[8])
{
	static void (*const f[8])(uint8_t *) = { b65c, b65d, b65e, b65f, b68a, b68b, b68c, b68d };
	memset(o, 0, 8);
	f[n & 7](o);
}
