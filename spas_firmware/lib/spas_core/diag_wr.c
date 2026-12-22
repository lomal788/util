/* 진단 3B 쓰기와 뒤처리 (diag_id.h) */
#include <string.h>

#include "cfg.h"
#include "dem.h"
#include "diag_id.h"
#include "diag_mem.h"
#include "diag_svc.h"
#include "mod_ram.h"
#include "pas_mem.h"
#include "nv.h"
#include "nv_mem.h"
#include "spas_ext.h"

#define NVA(o) ((uint16_t)(nv_base() + (o)))
#define J_BB 0x11A3u
#define J_B0 0x11A4u
#define J_CODE 0x11A5u
#define J_ROW 0x11A6u
#define J_B1 0x11A7u
#define CODE_ST 0x11A8u
#define B1_V 0x2E38u      /* 2E38–2E3B  B1 의 네 값 */
#define CODE 0x2E3Cu      /* 2E3C–2E3E  새 사양 부호 */
#define P_B0 0x2E3Fu      /* B0 자료 주소 */
#define P_BB 0x2E41u      /* BB 자료 주소 */

static uint8_t put1(uint8_t v, uint16_t off) { return nv_write(&v, NVA(off), 1); }

/* ------------------------------------------------------------ NV 에 바로 쓰는 것 */

typedef struct { uint8_t to, n, from; } part;    /* 자료 from 부터 n 바이트 → 덩어리 to */

/* 쓰고 나서 0 으로 만드는 "다시 읽기 표시" */
enum { F_A42A = 1, F_AEB3 = 2, F_BB47 = 4, F_BB4C = 8, F_1182 = 16, F_AE86 = 32, F_BB74 = 64, F_BB44 = 128, F_BB61 = 256, F_AC64 = 512, F_BB73 = 1024 };
static void reload(uint16_t f)
{
	uint8_t *const p[] = { mod_ram.rA42A, mod_ram.rAEB3, mod_ram.rBB47, mod_ram.rBB4C, pm(0x1182), mod_ram.rAE86,
	                       &mod_ram.rBB73[1], mod_ram.rBB44, mod_ram.rBB61, mod_ram.rAC64, mod_ram.rBB73 };
	for (unsigned i = 0; i < sizeof p / sizeof p[0]; i++)
		if ((f >> i & 1) && (*p[i] == 1 || (p[i] == mod_ram.rAC64 && *p[i] == 2))) *p[i] = 0;
}

typedef struct row row;
typedef uint8_t (*writer)(const row *r, uint16_t d, uint8_t len);   /* d 자료의 원본 주소 → NRC */
struct row {
	uint8_t id, sess, len;     /* len 0 = 길이를 보지 않는다 */
	uint16_t orig;
	writer fn;
	uint16_t off;              /* NV 자리 */
	uint8_t n;                 /* 쓰는 길이 */
	uint8_t np;
	const part *part;          /* 없으면 자료 앞 n 바이트를 그대로 */
	uint16_t flags;
	uint8_t p, d, e;
};

static uint8_t w_nv(const row *r, uint16_t d, uint8_t len)
{
	(void)len;
	uint8_t b[0x98];
	if (r->part) {
		for (uint8_t i = 0; i < r->n; i++) b[i] = n8((uint16_t)(NVA(r->off) + i));   /* 빈칸은 있던 값 (diag_id.h) */
		for (uint8_t k = 0; k < r->np; k++)
			for (uint8_t i = 0; i < r->part[k].n; i++) b[r->part[k].to + i] = m8((uint16_t)(d + r->part[k].from + i));
	} else {
		for (uint8_t i = 0; i < r->n; i++) b[i] = m8((uint16_t)(d + i));
	}
	if (nv_write(b, NVA(r->off), r->n) == 0) return 0x21;
	reload(r->flags);
	return 0;
}

static const part p_c1[] = {                          /* F6:AB5B: 21 C1 의 거꾸로 */
	{ 0x00, 1, 0 }, { 0x09, 1, 1 }, { 0x01, 4, 2 }, { 0x0A, 10, 7 }, { 0x17, 14, 17 }, { 0x07, 2, 31 }, { 0x14, 2, 33 },
	{ 0x25, 3, 35 }, { 0x05, 2, 38 }, { 0x16, 1, 40 }, { 0x28, 2, 41 },
};
static const part p_c2[] = {                          /* E2:8835 */
	{ 0x00, 4, 0x00 }, { 0x04, 2, 0x05 }, { 0x06, 5, 0x09 }, { 0x0B, 4, 0x10 }, { 0x10, 1, 0x14 }, { 0x11, 2, 0x19 },
	{ 0x13, 2, 0x1D }, { 0x15, 2, 0x21 }, { 0x0F, 1, 0x23 }, { 0x17, 2, 0x24 },
};
static const part p_c3[] = { { 0, 2, 0 }, { 2, 5, 3 } };                /* E2:8984 */
static const part p_c5[] = { { 0, 2, 0 }, { 2, 0x48, 6 } };            /* F8:B837 */
static const part p_c6[] = { { 0x08, 2, 0x04 }, { 0x0D, 1, 0x1C } };   /* F2:80C5: 나머지 43바이트는 채우지 않는다 */
static const part p_c8[] = {                          /* F4:96DF: 덩어리 끝 4바이트(+50–+53)는 채우지 않는다 */
	{ 0x08, 15, 0 }, { 0x01, 7, 15 }, { 0x17, 2, 22 }, { 0x19, 34, 25 }, { 0x3E, 0, 0 }, { 0x3B, 0, 0 },
	{ 0x44, 12, 64 }, { 0x40, 4, 76 }, { 0x00, 1, 80 }, { 0x34, 5, 52 }, { 0x39, 7, 57 },
};

/* E0:85D7: +5DC–+5DF 네 칸에 쓰려던 것 같지만, 그 칸의 "값"을 주소로 쓴다. 주소 00xx 는 NV 영상이 아니라 늘 실패한다(BGND) */
static void w_85d7(uint16_t d)
{
	for (uint8_t i = 0; i < 4; i++) {
		uint8_t v = m8((uint16_t)(d + i));
		nv_write(&v, n8((uint16_t)(NVA(0x5DC) + i)), 1);
	}
}
static uint8_t w_c8(const row *r, uint16_t d, uint8_t len)
{
	if (w_nv(r, d, len) != 0) return 0x21;
	w_85d7(d);                                 /* 실패해도 답은 긍정이다 (F6:8781) */
	return 0;
}

static uint8_t w_31(const row *r, uint16_t d, uint8_t len) { (void)r; (void)d; (void)len; return 0x31; }

static uint8_t w_d0(const row *r, uint16_t d, uint8_t len)     /* E0:A702 */
{
	(void)r; (void)len;
	if (cfg_92d4() == 0) spas_bgnd(0x782708u);
	return put1(m8(d), 0x227) == 1 ? 0 : 0x21;
}

static uint8_t w_d2(const row *r, uint16_t d, uint8_t len)     /* F6:8866: 사양 부호 이상 보고 켜고 끄기 */
{
	(void)r; (void)len;
	switch (m8(d)) {
	case 0: cfg_942a(1); return 0;
	case 1: cfg_942a(0); dem_clear_row(0x44); return 0;
	default: return 0x31;
	}
}

/* ------------------------------------------------------------ 뒤처리가 답하는 것 */

static uint8_t later(uint16_t job)
{
	w8(job, 1);
	return 0x78;
}

static uint8_t w_e0(const row *r, uint16_t d, uint8_t len)     /* F6:820B: 부호 2·3번째 바이트만 */
{
	(void)r; (void)len;
	uint8_t b[3];
	if (cfg_code_now(b) != 0) return 0x22;
	w8(CODE, b[0]);
	w8(CODE + 1u, m8(d));
	w8(CODE + 2u, m8((uint16_t)(d + 1u)));
	diag_pending();
	return later(J_CODE);
}
static uint8_t w_d1(const row *r, uint16_t d, uint8_t len)     /* F6:87C5 */
{
	(void)r; (void)len;
	for (uint8_t i = 0; i < 3; i++) w8((uint16_t)(CODE + i), m8((uint16_t)(d + i)));
	diag_pending();
	return later(J_CODE);
}
static uint8_t w_b0(const row *r, uint16_t d, uint8_t len) { (void)r; (void)len; w16(P_B0, d); return later(J_B0); }
static uint8_t w_b1(const row *r, uint16_t d, uint8_t len)     /* F6:83B9 */
{
	(void)r; (void)len;
	diag_pending();
	for (uint8_t i = 0; i < 2; i++) {
		uint8_t v = m8((uint16_t)(d + i));
		w8((uint16_t)(B1_V + 2u * i), v & 0x0F);
		w8((uint16_t)(B1_V + 1u + 2u * i), v >> 4);
	}
	return later(J_B1);
}
static uint8_t w_bb(const row *r, uint16_t d, uint8_t len) { (void)r; (void)len; w16(P_BB, d); diag_pending(); return later(J_BB); }

/* F6:81D5: 13바이트를 5비트 12개와 4비트 하나로 묶어(F6:8146, 요청 버퍼 안에서) 줄에 쓴다 (E0:B7E3) */
static uint8_t w_row(const row *r, uint16_t d, uint8_t len)
{
	(void)len;
	if (!cfg_row_used(r->p)) return 0x22;
	uint64_t v = 0;
	for (uint8_t i = 0; i < 12; i++) v = v << 5 | (m8((uint16_t)(d + i)) & 0x1Fu);
	v = v << 4 | (m8((uint16_t)(d + 12u)) & 0x0Fu);
	uint8_t b[8];
	for (uint8_t i = 0; i < 8; i++) { b[i] = (uint8_t)(v >> (56 - 8 * i)); w8((uint16_t)(d + i), b[i]); }
	if (cfg_92d4() == 0) spas_bgnd(0x7837EBu);
	if (nv_write(b, NVA(cfg_row_addr(r->p, r->d, r->e)), 8) == 0) return 0x21;
	return later(J_ROW);
}

/* ------------------------------------------------------------ 390 시험 요청 (F9:A697, A76F) */

#define T390 mod_ram.r1332
#define T390_W(a) (&mod_ram.r35C6[(a) - 0x35C6u])

void up_a697(uint8_t b)
{
	if (b != 0) return;
	T390[0] &= (uint8_t)~0x66u;                /* F9:A859 */
	T390[1] = 0;
}

/* 자료 = (각도 16비트, 시간 8비트 × 1000) × 2–10. 각도 ±72 밖이거나 시간이 앞보다 크지 않으면 31 (0 은 넘어간다) */
static uint8_t w_e1(const row *r, uint16_t d, uint8_t len)
{
	(void)r;
	uint8_t nrc = 0;
	up_a697(0);
	int16_t n = (int16_t)(len - 1);
	int bad = n % 3 != 0;
	if (!bad) {
		*T390_W(0x35CB) = (uint8_t)(n / 3);
		bad = *T390_W(0x35CB) > 10 || *T390_W(0x35CB) < 2;
	}
	if (bad) {
		nrc = 0x79;
	} else {
		uint16_t last = 0;
		for (uint8_t i = 0; i < *T390_W(0x35CB); i++) {
			uint8_t *c = T390_W(0x35CCu + 4u * i);
			uint16_t at = (uint16_t)(d + 3u * i);
			int16_t ang = (int16_t)m16(at);
			uint16_t t = (uint16_t)(m8((uint16_t)(at + 2u)) * 1000u);   /* 16비트로 잘린다: 66 이상이면 되돌아간다 */
			c[2] = (uint8_t)((uint16_t)ang >> 8);
			c[3] = (uint8_t)ang;
			c[0] = (uint8_t)(t >> 8);
			c[1] = (uint8_t)t;
			if (ang > 72 || ang < -72) nrc = 0x31;
			if (i != 0 && t <= last && t != 0 && last != 0) nrc = 0x31;
			last = t;
		}
		*T390_W(0x35CA) = 0;
		*T390_W(0x35C6) = *T390_W(0x35C7) = 0;
	}
	if (nrc == 0) T390[0] |= 0x02;
	T390[0] &= (uint8_t)~0x40u;
	return nrc;
}

/* ------------------------------------------------------------ 표와 처리기 */

#define NP(x) (sizeof(x) / sizeof(x[0])), x
static const row t_3b[DIAG_N_3B] = {
	{ .id = 0xE0, .sess = 0x14, .len = 0x01, .orig = 0x820B, .fn = w_e0 },
	{ .id = 0xE1, .sess = 0x14, .len = 0x00, .orig = 0x823F, .fn = w_e1 },
	{ .id = 0x91, .sess = 0x10, .len = 0x0B, .orig = 0x824C, .fn = w_nv, .off = 0x026, .n = 0x0B },
	{ .id = 0x92, .sess = 0x10, .len = 0x07, .orig = 0x8260, .fn = w_nv, .off = 0x034, .n = 7 },
	{ .id = 0x93, .sess = 0x10, .len = 0x01, .orig = 0x8274, .fn = w_nv, .off = 0x03B, .n = 1 },
	{ .id = 0x94, .sess = 0x10, .len = 0x07, .orig = 0x8288, .fn = w_nv, .off = 0x03C, .n = 7 },
	{ .id = 0xB0, .sess = 0x10, .len = 0x20, .orig = 0x833E, .fn = w_b0 },
	{ .id = 0xB1, .sess = 0x10, .len = 0x02, .orig = 0x83B9, .fn = w_b1 },
	{ .id = 0xB2, .sess = 0x10, .len = 0x0A, .orig = 0x83EF, .fn = w_nv, .off = 0x064, .n = 0x0A },
	{ .id = 0xB3, .sess = 0x10, .len = 0x0A, .orig = 0x8411, .fn = w_nv, .off = 0x06E, .n = 0x0A },
	{ .id = 0xB4, .sess = 0x10, .len = 0x0D, .orig = 0x8448, .fn = w_row, .p = 0, .d = 1 },
	{ .id = 0xB5, .sess = 0x10, .len = 0x0D, .orig = 0x8455, .fn = w_row, .p = 1, .d = 1 },
	{ .id = 0xB6, .sess = 0x10, .len = 0x0D, .orig = 0x8463, .fn = w_row, .p = 2, .d = 1 },
	{ .id = 0xB7, .sess = 0x10, .len = 0x0D, .orig = 0x8472, .fn = w_row, .p = 4, .d = 1, .e = 1 },
	{ .id = 0xB8, .sess = 0x10, .len = 0x0D, .orig = 0x8480, .fn = w_row, .p = 4, .d = 1 },
	{ .id = 0xB9, .sess = 0x10, .len = 0x0D, .orig = 0x848F, .fn = w_row, .p = 5, .d = 1 },
	{ .id = 0xBA, .sess = 0x10, .len = 0x0D, .orig = 0x849E, .fn = w_row, .p = 6, .d = 1 },
	{ .id = 0xBB, .sess = 0xFF, .len = 0x15, .orig = 0x8653, .fn = w_bb },
	{ .id = 0xBC, .sess = 0x10, .len = 0x46, .orig = 0x8662, .fn = w_nv, .off = 0x350, .n = 0x46,
	  .flags = F_A42A | F_AEB3 | F_BB47 | F_BB4C | F_1182 | F_AE86 },
	{ .id = 0xBD, .sess = 0x10, .len = 0x0A, .orig = 0x8678, .fn = w_nv, .off = 0x407, .n = 0x0A, .flags = F_BB74 },
	{ .id = 0xBE, .sess = 0x10, .len = 0x66, .orig = 0x868E, .fn = w_nv, .off = 0x411, .n = 0x66, .flags = F_AEB3 },
	{ .id = 0xBF, .sess = 0x10, .len = 0x61, .orig = 0x86A4, .fn = w_nv, .off = 0x477, .n = 0x5F, .flags = F_BB47 },
	{ .id = 0xC0, .sess = 0x10, .len = 0x98, .orig = 0x86BA, .fn = w_nv, .off = 0x4D6, .n = 0x98, .flags = F_BB47 },
	{ .id = 0xC1, .sess = 0x10, .len = 0x2B, .orig = 0x86D0, .fn = w_nv, .off = 0x60E, .n = 0x2A, NP(p_c1), .flags = F_BB44 },
	{ .id = 0xC2, .sess = 0x10, .len = 0x26, .orig = 0x86E6, .fn = w_nv, .off = 0x396, .n = 0x19, NP(p_c2), .flags = F_A42A },
	{ .id = 0xC3, .sess = 0x10, .len = 0x08, .orig = 0x86FC, .fn = w_nv, .off = 0x3AF, .n = 7, NP(p_c3), .flags = F_A42A },
	{ .id = 0xC4, .sess = 0x10, .len = 0x07, .orig = 0x8712, .fn = w_nv, .off = 0x3B6, .n = 7, .flags = F_A42A },
	{ .id = 0xC5, .sess = 0x10, .len = 0x4E, .orig = 0x8728, .fn = w_nv, .off = 0x3BD, .n = 0x4A, NP(p_c5), .flags = F_BB61 },
	{ .id = 0xC6, .sess = 0x10, .len = 0x1D, .orig = 0x873E, .fn = w_nv, .off = 0x5E0, .n = 0x2E, NP(p_c6), .flags = F_AC64 | F_A42A | F_BB44 },
	{ .id = 0xC7, .sess = 0x10, .len = 0x11, .orig = 0x8754, .fn = w_nv, .off = 0x56E, .n = 0x11, .flags = F_BB4C },
	{ .id = 0xC8, .sess = 0x10, .len = 0x51, .orig = 0x876A, .fn = w_c8, .off = 0x58C, .n = 0x54, NP(p_c8), .flags = F_AE86 },
	{ .id = 0xC9, .sess = 0x10, .len = 0x00, .orig = 0x8791, .fn = w_31 },
	{ .id = 0xCA, .sess = 0x10, .len = 0x00, .orig = 0x8794, .fn = w_31 },
	{ .id = 0xCB, .sess = 0x10, .len = 0x05, .orig = 0x8797, .fn = w_nv, .off = 0x638, .n = 5, .flags = F_BB73 },
	{ .id = 0xD0, .sess = 0x10, .len = 0x01, .orig = 0x87AD, .fn = w_d0 },
	{ .id = 0xD1, .sess = 0x10, .len = 0x02, .orig = 0x87C5, .fn = w_d1 },
	{ .id = 0xD2, .sess = 0x10, .len = 0x01, .orig = 0x8866, .fn = w_d2 },
	{ .id = 0xD4, .sess = 0x10, .len = 0x0D, .orig = 0x84AD, .fn = w_row, .p = 0 },
	{ .id = 0xD5, .sess = 0x10, .len = 0x0D, .orig = 0x84B8, .fn = w_row, .p = 1 },
	{ .id = 0xD6, .sess = 0x10, .len = 0x0D, .orig = 0x84C4, .fn = w_row, .p = 2 },
	{ .id = 0xD7, .sess = 0x10, .len = 0x0D, .orig = 0x84D1, .fn = w_row, .p = 4, .e = 1 },
	{ .id = 0xD8, .sess = 0x10, .len = 0x0D, .orig = 0x84DF, .fn = w_row, .p = 4 },
	{ .id = 0xD9, .sess = 0x10, .len = 0x0D, .orig = 0x84EC, .fn = w_row, .p = 5 },
	{ .id = 0xDA, .sess = 0x10, .len = 0x0D, .orig = 0x84F9, .fn = w_row, .p = 6 },
};

diag_id_info diag_wr_row(uint8_t i);
diag_id_info diag_wr_row(uint8_t i) { return (diag_id_info){ t_3b[i].id, t_3b[i].sess, 0x7D8000u + (t_3b[i].orig & 0x3FFFu), t_3b[i].len }; }

void diag_h_3b(uint16_t arg)
{
	uint8_t nrc = 0x79;
	uint16_t n = m16((uint16_t)(arg + 2u));
	if (n >= 2) {
		uint8_t id = m8(m16(arg));
		nrc = 0x12;
		for (uint8_t i = 0; i < DIAG_N_3B; i++) {
			const row *r = &t_3b[i];
			if (r->id != id) continue;
			nrc = diag_sec_check(r->sess);
			if (nrc == 0) {
				if (n == r->len + 1u || r->len == 0) {
					nrc = r->fn(r, (uint16_t)(m16(arg) + 1u), n == r->len + 1u ? r->len : (uint8_t)n);
					w16((uint16_t)(arg + 6u), 1);
				} else {
					nrc = 0x79;
				}
			}
			break;
		}
	}
	/* 길이가 모자랄 때 원본은 채우지 않은 스택 바이트를 78 과 견준다(78 이면 응답이 없다). 여기서는 늘 답한다 */
	if (nrc == 0x78) return;                       /* 답은 뒤처리가 한다 */
	if (nrc) diag_nrc_set(nrc);
	diag_respond();
}

/* ------------------------------------------------------------ 뒤처리 (F6:895E 가 10 ms 마다 부른다) */

void diag_job_8506(void)                       /* BB: 자료 한 바이트씩 */
{
	static const uint16_t off[11] = { 0, 0x33E, 0x341, 0x342, 0x343, 0x344, 0x345, 0, 0x33D, 0x347, 0x348 };   /* 자료 자리 → NV (0 과 7 은 버린다) */
	uint8_t s = m8(J_BB);
	if (s == 0 || s > 11) { spas_bgnd(0x7D8528u); w8(J_BB, 1); return; }
	if (s == 1 || s == 8) w8(J_BB, ++s);           /* 자료 0·7 은 건너뛴다. 준비 전이어도 단계는 넘어간다 */
	if (cfg_92d4() == 0) return;
	uint8_t v = m8((uint16_t)(m16(P_BB) + s - 1u));
	if (!(s == 7 && v > 1) && put1(v, off[s - 1u]) == 0) return;   /* +345 는 0·1 만, 다른 값은 쓰지 않고 넘어간다 */
	if (s != 11) { w8(J_BB, (uint8_t)(s + 1u)); return; }
	w8(J_BB, 0);
	reload(F_A42A | F_BB74);
	diag_respond();
}

void diag_job_829c(void)                       /* B0: 8바이트 × 4 */
{
	static const uint16_t off[4] = { 0x2A4, 0x2AC, 0x2B4, 0x2C4 };
	uint8_t s = m8(J_B0);
	if (s == 0 || s > 4) { spas_bgnd(0x7D82ABu); w8(J_B0, 1); return; }
	if (cfg_92d4() == 0) return;
	uint16_t p = m16(P_B0);
	uint8_t b[8];
	for (uint8_t i = 0; i < 8; i++) b[i] = m8((uint16_t)(p + i));
	if (nv_write(b, NVA(off[s - 1u]), 8) != 1) return;
	w16(P_B0, (uint16_t)(p + 8u));
	if (s != 4) { w8(J_B0, (uint8_t)(s + 1u)); return; }
	w8(J_B0, 0);
	diag_respond();
}

void diag_job_87e6(void)                       /* D1 E0: 부호 확인 → NV 세 사본 → 사양 다시 읽기 → 이름 다시 쓰기 */
{
	uint8_t v[3], st;
	switch (m8(J_CODE)) {
	case 1:
		w8(J_CODE, 2);
		return;
	case 2:
		w8(CODE + 2u, mod_ram.r1176[0] != 2 ? 0 : mod_ram.r1176[1] == 1 ? 1 : 2);   /* F4:ACA7 */
		for (uint8_t i = 0; i < 3; i++) v[i] = m8((uint16_t)(CODE + i));
		st = m8(CODE_ST);
		cfg_code_change(v, &st);
		w8(CODE_ST, st);
		if (st == 2 || st == 3) return;
		if (st == 4) { w8(CODE_ST, 0); w8(J_CODE, 3); return; }
		if (st > 4) { spas_bgnd(0x7D8822u); w8(CODE_ST, 0); diag_nrc_set(0x22); break; }
		if (st == 0) spas_bgnd(0x7D882Fu);
		diag_nrc_set(st == 0 ? 0x22 : 0x31);
		diag_respond();
		w8(J_CODE, 0);
		w8(CODE_ST, 0);
		return;
	case 3:
		w8(J_CODE, 4);
		return;
	case 4: {                                  /* E0:8443 */
		uint8_t b[0x1D];
		for (uint8_t i = 0; i < 0x1D; i++) b[i] = n8((uint16_t)(NVA(0x47) + i));
		diag_name(b);
		if (nv_write(b, NVA(0x47), 0x1D) == 1) w8(J_CODE, 5);
		return;
	}
	case 5:
		break;
	default:
		return;
	}
	diag_respond();
	w8(J_CODE, 0);
}

void diag_job_8433(void)                       /* B4–BA D4–DA: 답만 */
{
	if (m8(J_ROW) != 1 || cfg_92d4() == 0) return;
	w8(J_ROW, 0);
	diag_respond();
}

void diag_job_8349(void)                       /* B1: 지금 줄의 네 값 (1–9 만) */
{
	static const uint8_t from[4] = { 1, 0, 3, 2 };
	uint8_t s = m8(J_B1);
	if (s == 0 || s > 4) { spas_bgnd(0x7D8358u); w8(J_B0, 1); return; }   /* 원본이 [11A7] 대신 [11A4] 를 1 로 만든다 */
	if (cfg_92d4() == 0) return;
	if (cfg_row_put((uint8_t)((s - 1u) & 1u), s >= 3, m8((uint16_t)(B1_V + from[s - 1u]))) != 1) return;
	if (s != 4) { w8(J_B1, (uint8_t)(s + 1u)); return; }
	w8(J_B1, 0);
	diag_respond();
}
