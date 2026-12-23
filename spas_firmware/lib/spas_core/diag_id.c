/* 진단 1A·21 읽기 (diag_id.h) */
#include "diag_id.h"

#include "can_net.h"
#include "cfg.h"
#include "diag_dtc.h"
#include "diag_mem.h"
#include "diag_svc.h"
#include "park_mem.h"
#include "pas.h"
#include "pas_mem.h"
#include "us_mem.h"
#include "nv.h"
#include "nv_mem.h"
#include "spas_ext.h"

#define NVA(o) ((uint16_t)(nv_base() + (o)))

/* ------------------------------------------------------------ 바이트 배치 */

enum {
	E_ = 0,    /* 끝 */
	C_,        /* n 바이트 그대로 */
	U_,        /* 부호 없는 16비트 n개, 저마다 / 10 의 하위 바이트 */
	S_,        /* 부호 있는 16비트 n개, / 10 */
	H_,        /* 부호 있는 16비트 n개, / 100 */
	M_,        /* min(값, 25): 원본은 ×10, 255 에서 자르고, / 10 */
	Z_,        /* 0 하나 */
	K_,        /* n 바이트 건너뜀 (응답 자리에 남아 있던 값) */
};
typedef struct { uint8_t op, n; uint16_t a; } item;   /* a: 1000 미만은 NV 영상 오프셋, 아니면 us_ram·mod_ram 주소 */

static uint8_t rd(uint16_t a) { return a < 0x1000u ? n8(NVA(a)) : us_has(a) ? ub(a) : *km(a); }
static uint16_t rdw(uint16_t a) { return (uint16_t)(rd(a) << 8 | rd((uint16_t)(a + 1u))); }

static uint8_t emit(const item *t, uint8_t *o)
{
	uint8_t p = 0;
	for (; t->op != E_; t++) {
		uint16_t a = t->a;
		for (uint8_t i = 0; i < t->n; i++) {
			switch (t->op) {
			case C_: o[p] = rd(a); a++; break;
			case U_: o[p] = (uint8_t)(rdw(a) / 10u); a = (uint16_t)(a + 2u); break;
			case S_: o[p] = (uint8_t)((int16_t)rdw(a) / 10); a = (uint16_t)(a + 2u); break;
			case H_: o[p] = (uint8_t)((int16_t)rdw(a) / 100); a = (uint16_t)(a + 2u); break;
			case M_: { uint8_t v = rd(a); o[p] = v > 25 ? 25 : v; break; }
			case Z_: o[p] = 0; break;
			default: break;
			}
			p++;
		}
	}
	return p;
}

/* ---- 1A (NV) */
static const item l_8a[] = { { C_, 0x0A, 0x018 }, { 0 } };
static const item l_8b[] = { { C_, 4, 0x014 }, { 0 } };
static const item l_8d[] = { { C_, 1, 0x031 }, { 0 } };
static const item l_8e[] = { { C_, 2, 0x032 }, { 0 } };
static const item l_91[] = { { C_, 0x0B, 0x026 }, { 0 } };
static const item l_92[] = { { C_, 7, 0x034 }, { 0 } };
static const item l_93[] = { { C_, 1, 0x03B }, { 0 } };
static const item l_94[] = { { C_, 7, 0x03C }, { 0 } };
static const item l_95[] = { { C_, 4, 0x043 }, { 0 } };
static const item l_98[] = { { C_, 0x0A, 0x006 }, { 0 } };
static const item l_99[] = { { C_, 4, 0x002 }, { 0 } };

/* ---- 21 (NV) */
static const item l_b0[] = { { C_, 0x18, 0x2A4 }, { C_, 8, 0x2C4 }, { 0 } };
static const item l_b2[] = { { C_, 0x0A, 0x064 }, { 0 } };
static const item l_b3[] = { { C_, 0x0A, 0x06E }, { 0 } };
static const item l_db[] = { { C_, 0x49, 0x2E4 }, { 0 } };
static const item l_dc[] = { { C_, 0x15, 0x33B }, { 0 } };
static const item l_bb[] = {                              /* F7:BAF7 */
	{ C_, 1, 0x33B }, { C_, 1, 0x33E }, { C_, 3, 0x341 }, { M_, 1, 0x344 }, { C_, 2, 0x345 }, { C_, 1, 0x33D }, { C_, 2, 0x347 },
	{ C_, 2, 0x33F }, { C_, 1, 0x33C }, { C_, 7, 0x349 }, { 0 },
};
static const item l_bc[] = { { C_, 0x46, 0x350 }, { 0 } };                       /* F7:B985 */
static const item l_c1[] = {                              /* F6:A986 */
	{ C_, 1, 0x60E }, { C_, 1, 0x617 }, { C_, 4, 0x60F }, { Z_, 1, 0 }, { C_, 10, 0x618 }, { C_, 14, 0x625 }, { C_, 2, 0x615 },
	{ C_, 2, 0x622 }, { C_, 3, 0x633 }, { C_, 2, 0x613 }, { C_, 1, 0x624 }, { C_, 2, 0x636 }, { 0 },
};
static const item l_c6[] = { { K_, 4, 0 }, { C_, 2, 0x5E8 }, { K_, 22, 0 }, { C_, 1, 0x5ED }, { 0 } };   /* F2:8081 */
static const item l_cb[] = { { C_, 5, 0x638 }, { 0 } };                          /* F9:972E */

/* ---- 21 (모듈이 쓰고 있는 값) */
static const item l_bd[] = { { C_, 9, 0x12C9 }, { C_, 1, 0xBB75 }, { 0 } };      /* F9:B3B1 */
static const item l_be[] = {                              /* F5:A0B1 */
	{ C_, 0x38, 0x1088 }, { S_, 5, 0x10C0 }, { C_, 10, 0x10CA }, { U_, 1, 0x10D4 }, { C_, 13, 0x10D6 }, { U_, 6, 0x10E3 },
	{ C_, 4, 0x10EF }, { U_, 1, 0x10F3 }, { C_, 1, 0xAEC2 }, { C_, 2, 0xAEBF }, { C_, 1, 0xAEBC }, { C_, 1, 0xAEC1 }, { C_, 1, 0xAEB4 }, { 0 },
};
static const item l_bf[] = {                              /* F7:832B */
	{ C_, 30, 0x1264 }, { C_, 30, 0x1284 }, { C_, 20, 0x12AC }, { C_, 2, 0x1282 }, { C_, 2, 0x12A2 }, { C_, 6, 0x12A6 },
	{ S_, 1, 0x12C0 }, { C_, 4, 0x12C2 }, { 0 },
};
static const item l_c0[] = { { C_, 0x4C, 0x2F5E }, { C_, 0x4C, 0x2F12 }, { 0 } };   /* F7:874A */
static const item l_c2[] = {                              /* E2:8AC5 */
	{ C_, 4, 0x3652 }, { K_, 1, 0 }, { C_, 4, 0x3656 }, { C_, 5, 0x365C }, { K_, 2, 0 }, { C_, 4, 0x3661 }, { C_, 1, 0x3666 },
	{ K_, 4, 0 }, { C_, 1, 0x3650 }, { Z_, 1, 0 }, { K_, 2, 0 }, { C_, 2, 0xA3F4 }, { C_, 2, 0x365A }, { C_, 2, 0xA3F8 },
	{ C_, 1, 0x3665 }, { C_, 2, 0xA3F6 }, { 0 },
};
static const item l_c3[] = { { C_, 8, 0x366E }, { 0 } };                         /* E2:8C9B */
static const item l_c4[] = { { C_, 7, 0x3667 }, { 0 } };                         /* E2:8C28 */
static const item l_c5[] = { { C_, 2, 0xAE81 }, { C_, 6, 0xAE7B }, { C_, 0x46, 0x34B0 }, { 0 } };   /* F8:B6D7 */
static const item l_c7[] = { { U_, 1, 0x113C }, { C_, 2, 0x113E }, { U_, 10, 0x1140 }, { C_, 2, 0x1154 }, { U_, 2, 0x1156 }, { 0 } };   /* F7:ADB7 */
static const item l_c8[] = {                              /* F4:9347 */
	{ U_, 5, 0x1BFC }, { C_, 10, 0x1C06 }, { C_, 4, 0x1BF4 }, { U_, 1, 0x1BF8 }, { C_, 2, 0x1BFA }, { C_, 2, 0x1C10 }, { Z_, 1, 0 },
	{ C_, 22, 0x1C12 }, { H_, 1, 0x105C }, { C_, 6, 0x105E }, { S_, 3, 0x1064 }, { H_, 1, 0x106A }, { C_, 6, 0x106C },
	{ S_, 2, 0x118C }, { C_, 6, 0x1190 }, { S_, 1, 0x1198 }, { C_, 1, 0x119A }, { U_, 1, 0xA030 }, { U_, 1, 0xA036 },
	{ C_, 4, 0x1072 }, { C_, 1, 0xAE90 }, { 0 },
};

/* ------------------------------------------------------------ 표와 처리기 */

typedef struct row row;
typedef uint8_t (*reader)(const row *r, uint8_t *o, uint16_t at, uint8_t *err);   /* o 응답 자리, at 그 원본 주소 → 길이 */
struct row {
	uint8_t id;
	uint8_t sess;              /* 접근 칸 (상위 = 보안은 모두 0) */
	uint16_t orig;             /* 원본 처리기 주소 (페이지는 서비스마다 같다) */
	reader fn;
	const item *l;
	uint8_t p, d, e;           /* B4–DA: 줄, 앞 값, 뒤 값 (E0:B4A1 인자) */
};

static uint8_t r_list(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)at; (void)err; return emit(r->l, o); }
/* 사양이 준비되어야 읽는다. 아니면 길이가 응답 자리 주소의 하위 바이트가 된다 */
static uint8_t r_ready(const row *r, uint8_t *o, uint16_t at, uint8_t *err)
{
	(void)err;
	return cfg_92d4() != 0 ? emit(r->l, o) : (uint8_t)at;
}

/* ---- 1A */
const uint8_t diag_ver_rom[4] = { 0x30, 0x30, 0x30, 0x34 };
static uint8_t ver(uint8_t *o) { for (int i = 0; i < 4; i++) o[i] = diag_ver_rom[i]; return 4; }   /* E7:80E0 */
static uint8_t part_no(uint8_t *o) { return cfg_92d4() == 1 ? emit(l_91, o) : 0; }                 /* E0:8168 */

uint8_t diag_name(uint8_t *o)
{
	static const char kind[8][3] = { "LM", "SL", "TF", "YD", "DM", "DM", "XM", "HE" };
	static const char mid[6] = { ' ', 'S', 'P', 'A', 'S', ' ' };
	uint8_t k = cfg_976d();
	if (k >= 8) spas_bgnd(0x7803BCu);
	o[0] = k < 8 ? (uint8_t)kind[k][0] : '-';
	o[1] = k < 8 ? (uint8_t)kind[k][1] : '-';
	for (int i = 0; i < 6; i++) o[2 + i] = (uint8_t)mid[i];
	o[8] = cfg_9775() == 1 ? 'A' : 'M';
	o[9] = cfg_833f() != 0 ? 'E' : 'D';
	o[10] = cfg_9771() == 1 ? 'L' : 'R';
	o[11] = ' ';
	emit(l_93, o + 12);
	o[13] = '.';
	emit(l_8d, o + 14);
	part_no(o + 15);                          /* 준비 안 됐으면 11바이트를 안 채운다 */
	o[26] = ' ';
	emit(l_8e, o + 27);
	return 0x1D;
}

static uint8_t r_80(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)at; (void)err; return diag_name(o); }
static uint8_t r_8c(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)at; (void)err; return ver(o); }
static uint8_t r_91(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)at; (void)err; return part_no(o); }
static uint8_t r_8f(const row *r, uint8_t *o, uint16_t at, uint8_t *err)      /* F9:8511 */
{
	(void)r; (void)at; (void)err;
	uint8_t n = emit(l_8a, o);
	n = (uint8_t)(n + emit(l_8b, o + n));
	n = (uint8_t)(n + part_no(o + n));
	n = (uint8_t)(n + emit(l_98, o + n));
	n = (uint8_t)(n + emit(l_99, o + n));
	n = (uint8_t)(n + ver(o + n));
	n = (uint8_t)(n + emit(l_8d, o + n));
	n = (uint8_t)(n + emit(l_8e, o + n));
	return (uint8_t)(n + emit(l_93, o + n));
}

static const row t_1a[DIAG_N_1A] = {
	{ .id = 0x80, .sess = 0xFF, .orig = 0x84D6, .fn = r_80 },
	{ .id = 0x8A, .sess = 0xFF, .orig = 0x84E4, .fn = r_list, .l = l_8a },
	{ .id = 0x8B, .sess = 0xFF, .orig = 0x84ED, .fn = r_list, .l = l_8b },
	{ .id = 0x8C, .sess = 0xFF, .orig = 0x84F6, .fn = r_8c },
	{ .id = 0x8D, .sess = 0xFF, .orig = 0x84FF, .fn = r_list, .l = l_8d },
	{ .id = 0x8E, .sess = 0xFF, .orig = 0x8508, .fn = r_list, .l = l_8e },
	{ .id = 0x8F, .sess = 0xFF, .orig = 0x8511, .fn = r_8f },
	{ .id = 0x91, .sess = 0xFF, .orig = 0x8576, .fn = r_91 },
	{ .id = 0x92, .sess = 0xFF, .orig = 0x857F, .fn = r_list, .l = l_92 },
	{ .id = 0x93, .sess = 0xFF, .orig = 0x8588, .fn = r_list, .l = l_93 },
	{ .id = 0x94, .sess = 0xFF, .orig = 0x8591, .fn = r_list, .l = l_94 },
	{ .id = 0x95, .sess = 0xFF, .orig = 0x859A, .fn = r_list, .l = l_95 },
	{ .id = 0x98, .sess = 0xFF, .orig = 0x85A3, .fn = r_list, .l = l_98 },
	{ .id = 0x99, .sess = 0xFF, .orig = 0x85AC, .fn = r_list, .l = l_99 },
};

/* ---- 21 */

/* F7:B08C: 차속 9비트, [34FD], 외기 온도, 상태 비트 */
static uint8_t r_20(const row *r, uint8_t *o, uint16_t at, uint8_t *err)
{
	(void)r; (void)at; (void)err;
	uint16_t v = can_a2c8();
	o[0] = (uint8_t)(v >> 1);
	o[1] = (v & 1) ? 0x80 : 0;
	o[2] = (uint8_t)((uint16_t)(pwr_8156() * 0xC8u) / 0xFDu);
	can_9df4(&o[3]);
	o[4] = 0;
	if (can_a2a6() == 1) o[4] |= 0x01;
	if (kb(0x338A) == 1) o[4] |= 0x02;
	if (pas_b1e5() == 1) o[4] |= 0x04;                       /* F5:B1E5 */
	if (pb(0x2ABB) == 1) o[4] |= 0x08;
	if ((ub(0x2005) | ub(0x2015)) & 2) o[4] |= 0x10;   /* E4:8EA0 */
	return 5;
}

/* F7:B107: 거리 요약 10개의 하위 바이트 */
static uint8_t r_a0(const row *r, uint8_t *o, uint16_t at, uint8_t *err)
{
	(void)r; (void)at; (void)err;
	static const uint8_t n[10] = { 1, 2, 3, 4, 6, 7, 8, 9, 10, 11 };
	for (int i = 0; i < 10; i++) o[i] = (uint8_t)rdw((uint16_t)((n[i] < 6 ? 0x26AFu : 0x267Eu) + 2u * n[i]));   /* E4:9049 */
	return 10;
}

/* A2 A3: 거리 16개(E4:8881: 상태 4 면 양 끝만 남기고 FF)와 6바이트 */
static uint8_t dist16(uint8_t *o, uint16_t tab, uint16_t six)
{
	for (uint8_t i = 0; i < 16; i++)
		o[i] = ub(M_RANGE) == 4 && i != 0 && i != 15 ? 0xFF : (uint8_t)rdw((uint16_t)(tab + 2u * i));
	for (uint8_t i = 0; i < 6; i++) o[16 + i] = rd((uint16_t)(six + i));
	return 0x16;
}
static uint8_t r_a2(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)at; (void)err; return dist16(o, 0x208E, 0x2042); }
static uint8_t r_a3(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)at; (void)err; return dist16(o, 0x20AE, 0x2048); }
static const item l_a4[] = { { C_, 4, 0x2043 }, { C_, 6, 0x2048 }, { 0 } };

/* E0:AB3B(o = 0)·ABC5(o = 1): 지금 줄 [1363] 의 값. 4 이상이면 +332 묶음 */
uint8_t cfg_sel(uint8_t w, uint8_t o)
{
	if (w > 1) {                              /* 어느 갈래에서든 멈춤 자리를 지나 w = 0 으로 간다 */
		static const uint32_t bg[2][3] = { { 0x782BAEu, 0x782B50u, 0x782B8Au }, { 0x782C38u, 0x782BDAu, 0x782C14u } };
		spas_bgnd(bg[o != 0][cfg_92d4() == 0 ? 0 : cfg_row() < 4 ? 1 : 2]);
		w = o == 0 && cfg_92d4() == 0 ? 1 : 0;
	}
	if (cfg_92d4() == 0) return o == 0 ? 3 : w == 0 ? 7 : 4;
	uint8_t i = cfg_row();
	return rd((uint16_t)((i < 4 ? 0x213u + 5u * i : 0x332u) + 2u * w + o));
}
/* E0:87E8 의 표 (FD:66F9). 9 를 넘으면 9 */
const uint8_t cfg_vol_rom[10] = { 0x00, 0xBB, 0x8D, 0x7D, 0x74, 0x68, 0x5D, 0x4B, 0x3F, 0x2F };
uint8_t cfg_ac48(uint8_t w)
{
	uint8_t v = cfg_sel(w, 1);
	return cfg_vol_rom[v < 10 ? v : 9];
}
static uint8_t r_b1(const row *r, uint8_t *o, uint16_t at, uint8_t *err)
{
	(void)r; (void)at; (void)err;
	for (uint8_t k = 0; k < 2; k++) o[k] = (uint8_t)((cfg_sel(1, k) & 0x0F) | cfg_sel(0, k) << 4);
	return 2;
}

/* F7:B05F: 8바이트에 묶인 5비트 값 12개와 4비트 값 하나를 13바이트로 (F7:AFCD) */
static uint8_t r_row(const row *r, uint8_t *o, uint16_t at, uint8_t *err)
{
	(void)at;
	if (!cfg_row_used(r->p)) { *err = 0x31; return 0; }
	if (cfg_92d4() == 0) spas_bgnd(0x7834A9u);
	uint16_t a = cfg_row_addr(r->p, r->d, r->e);
	uint64_t v = 0;
	for (uint8_t i = 0; i < 8; i++) v = v << 8 | rd((uint16_t)(a + i));
	for (uint8_t i = 0; i < 12; i++) o[i] = (uint8_t)(v >> (59 - 5 * i)) & 0x1F;
	o[12] = (uint8_t)v & 0x0F;
	return 13;
}

static uint8_t r_c6(const row *r, uint8_t *o, uint16_t at, uint8_t *err)      /* F7:B493 */
{
	(void)at; (void)err;
	o[0x1D] = 0;
	if (cfg_92d4() == 1) emit(r->l, o);
	return 0x1D;
}

static uint8_t r_c8(const row *r, uint8_t *o, uint16_t at, uint8_t *err)      /* F4:9347 + E0:865B */
{
	(void)at; (void)err;
	uint8_t n = emit(r->l, o);
	*km(0x1348) = rd(0x5DC);
	for (uint8_t i = 0; i < 4; i++) o[n + i] = rd((uint16_t)(0x5DCu + i));
	return (uint8_t)(n + n + 4u);             /* 원본: 길이를 두 번 더한다 */
}

static uint8_t r_c9(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)o; (void)at; *err = 0x31; return 0x31; }
static uint8_t r_ca(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)o; (void)at; *err = 0x31; return 0; }
static uint8_t r_d0(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)at; (void)err; o[0] = cfg_a294(); return 1; }

static uint8_t opt_bits(void)
{
	uint8_t v = (uint8_t)(cfg_8343() << 3);
	if (cfg_9775() == 1) v |= 0x01;
	if (cfg_833f() == 1) v |= 0x02;
	if (cfg_9771() == 0) v |= 0x04;
	if (cfg_834b() == 1) v |= 0x80;
	return v;
}
static uint8_t r_d1(const row *r, uint8_t *o, uint16_t at, uint8_t *err)      /* F7:B50A */
{
	(void)r; (void)at; (void)err;
	o[0] = (uint8_t)(cfg_976d() | (cfg_8347() == 1 ? 0x40 : 0));
	o[1] = opt_bits();
	return 2;
}
static uint8_t r_e0(const row *r, uint8_t *o, uint16_t at, uint8_t *err) { (void)r; (void)at; (void)err; o[0] = opt_bits(); return 1; }

static const row t_21[DIAG_N_21] = {
	{ .id = 0x20, .sess = 0xFF, .orig = 0xB08C, .fn = r_20 },
	{ .id = 0xA0, .sess = 0xFF, .orig = 0xB107, .fn = r_a0 },
	{ .id = 0xE0, .sess = 0xFF, .orig = 0xB56E, .fn = r_e0 },
	{ .id = 0xA2, .sess = 0x10, .orig = 0xB170, .fn = r_a2 },
	{ .id = 0xA3, .sess = 0x10, .orig = 0xB182, .fn = r_a3 },
	{ .id = 0xA4, .sess = 0x10, .orig = 0xB194, .fn = r_list, .l = l_a4 },
	{ .id = 0xB0, .sess = 0x10, .orig = 0xB1CA, .fn = r_list, .l = l_b0 },
	{ .id = 0xB1, .sess = 0x10, .orig = 0xB25A, .fn = r_b1 },
	{ .id = 0xB2, .sess = 0x10, .orig = 0xB293, .fn = r_list, .l = l_b2 },
	{ .id = 0xB3, .sess = 0x10, .orig = 0xB2B2, .fn = r_list, .l = l_b3 },
	{ .id = 0xB4, .sess = 0x10, .orig = 0xB2D1, .fn = r_row, .p = 0, .d = 1 },
	{ .id = 0xB5, .sess = 0x10, .orig = 0xB2E4, .fn = r_row, .p = 1, .d = 1 },
	{ .id = 0xB6, .sess = 0x10, .orig = 0xB2F8, .fn = r_row, .p = 2, .d = 1 },
	{ .id = 0xB7, .sess = 0x10, .orig = 0xB30D, .fn = r_row, .p = 4, .d = 1, .e = 1 },
	{ .id = 0xB8, .sess = 0x10, .orig = 0xB321, .fn = r_row, .p = 4, .d = 1 },
	{ .id = 0xB9, .sess = 0x10, .orig = 0xB336, .fn = r_row, .p = 5, .d = 1 },
	{ .id = 0xBA, .sess = 0x10, .orig = 0xB34B, .fn = r_row, .p = 6, .d = 1 },
	{ .id = 0xBB, .sess = 0xFF, .orig = 0xB3E3, .fn = r_ready, .l = l_bb },
	{ .id = 0xBC, .sess = 0x10, .orig = 0xB3F3, .fn = r_ready, .l = l_bc },
	{ .id = 0xBD, .sess = 0x10, .orig = 0xB403, .fn = r_list, .l = l_bd },
	{ .id = 0xBE, .sess = 0x10, .orig = 0xB413, .fn = r_list, .l = l_be },
	{ .id = 0xBF, .sess = 0x10, .orig = 0xB423, .fn = r_list, .l = l_bf },
	{ .id = 0xC0, .sess = 0x10, .orig = 0xB433, .fn = r_list, .l = l_c0 },
	{ .id = 0xC1, .sess = 0x10, .orig = 0xB443, .fn = r_ready, .l = l_c1 },
	{ .id = 0xC2, .sess = 0x10, .orig = 0xB453, .fn = r_list, .l = l_c2 },
	{ .id = 0xC3, .sess = 0x10, .orig = 0xB463, .fn = r_list, .l = l_c3 },
	{ .id = 0xC4, .sess = 0x10, .orig = 0xB473, .fn = r_list, .l = l_c4 },
	{ .id = 0xC5, .sess = 0x10, .orig = 0xB483, .fn = r_list, .l = l_c5 },
	{ .id = 0xC6, .sess = 0x10, .orig = 0xB493, .fn = r_c6, .l = l_c6 },
	{ .id = 0xC7, .sess = 0x10, .orig = 0xB4B3, .fn = r_list, .l = l_c7 },
	{ .id = 0xC8, .sess = 0x10, .orig = 0xB4C3, .fn = r_c8, .l = l_c8 },
	{ .id = 0xC9, .sess = 0x10, .orig = 0xB4DE, .fn = r_c9 },
	{ .id = 0xCA, .sess = 0x10, .orig = 0xB4E5, .fn = r_ca },
	{ .id = 0xCB, .sess = 0x10, .orig = 0xB4ED, .fn = r_ready, .l = l_cb },
	{ .id = 0xD0, .sess = 0x10, .orig = 0xB4FD, .fn = r_d0 },
	{ .id = 0xD1, .sess = 0x10, .orig = 0xB50A, .fn = r_d1 },
	{ .id = 0xD4, .sess = 0x10, .orig = 0xB360, .fn = r_row, .p = 0 },
	{ .id = 0xD5, .sess = 0x10, .orig = 0xB371, .fn = r_row, .p = 1 },
	{ .id = 0xD6, .sess = 0x10, .orig = 0xB383, .fn = r_row, .p = 2 },
	{ .id = 0xD7, .sess = 0x10, .orig = 0xB396, .fn = r_row, .p = 4, .e = 1 },
	{ .id = 0xD8, .sess = 0x10, .orig = 0xB3AA, .fn = r_row, .p = 4 },
	{ .id = 0xD9, .sess = 0x10, .orig = 0xB3BD, .fn = r_row, .p = 5 },
	{ .id = 0xDA, .sess = 0x10, .orig = 0xB3D0, .fn = r_row, .p = 6 },
	{ .id = 0xDB, .sess = 0x10, .orig = 0xB5C0, .fn = r_list, .l = l_db },
	{ .id = 0xDC, .sess = 0x10, .orig = 0xB723, .fn = r_list, .l = l_dc },
};

static void read_id(uint16_t arg, const row *t, uint8_t n)
{
	uint8_t nrc = 0x79;
	if (m16((uint16_t)(arg + 2u)) == 1) {
		uint8_t id = m8(m16(arg));
		nrc = 0x12;
		for (uint8_t i = 0; i < n; i++) {
			if (t[i].id != id) continue;
			nrc = diag_sec_check(t[i].sess);
			if (nrc == 0) {
				uint16_t at = (uint16_t)(m16((uint16_t)(arg + 4u)) + 1u);
				uint8_t len = t[i].fn(&t[i], dmem(at), at, &nrc);
				w16((uint16_t)(arg + 6u), (uint16_t)(len + 1u));
			}
			break;
		}
	}
	if (nrc) diag_nrc_set(nrc);
	diag_respond();
}

void diag_h_1a(uint16_t arg) { read_id(arg, t_1a, DIAG_N_1A); }
void diag_h_21(uint16_t arg) { read_id(arg, t_21, DIAG_N_21); }

diag_id_info diag_wr_row(uint8_t i);          /* diag_wr.c */
diag_id_info diag_id_row(uint8_t sid, uint8_t i)
{
	if (sid == 0x3B) return diag_wr_row(i);
	const row *r = sid == 0x1A ? &t_1a[i] : &t_21[i];
	return (diag_id_info){ r->id, r->sess, (sid == 0x1A ? 0x7E4000u : 0x7DC000u) + (r->orig & 0x3FFFu), 0 };
}
