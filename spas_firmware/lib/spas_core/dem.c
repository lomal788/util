/* 진단 이벤트 관리 DEM — 원본 F0:A4CC–BFD8 을 리스팅 기준으로 옮겼다 (RAM·표는 dem.h 머리말)
 *
 * 함수 이름 뒤 주석이 원본 주소다. 원본이 하는 일은 쓸모없어 보여도 그대로 둔다(같은 값을 두 번 읽는 것,
 * F0:B263 표 검사, 부르는 곳 없는 함수). 원본 BGND 자리는 spas_bgnd 로 표시하고 원본처럼 다음으로 간다.
 * 계열 함수는 원본처럼 D = 상태 자리(225F + 3×행), 스택 = 행 표 +4(9E85 + 12×행) 와 인자로 부른다.
 */
#include "dem.h"

#include "spas_ext.h"

uint8_t dem_ram[DEM_RAM_HI - DEM_RAM_LO];

/* ------------------------------------------------------------ RAM·ROM 접근 (원본 주소) */

#define SLOT(k)   ((uint16_t)(0x20CEu + 11u * (k)))   /* 보류 정지 화면 칸 k < 5 */
#define CYC_DONE  0x2105u
#define CYC       0x2106u
#define CYC_NV    0x2107u
#define AMASK     0x2108u   /* 활성 마스크 2108–210B */
#define BMP_DIRTY 0x210Cu
#define BMP       0x210Du   /* 저장 비트표 10바이트 */
#define NV_EN     0x2117u
#define EN        0x2118u
#define NV_OK     0x2119u
#define REC_PEND  0x211Au
#define REC(n)    ((uint16_t)(0x211Bu + 27u * (n)))   /* 정지 화면 레코드 n < 12 */
#define R_CNT   0x14u
#define R_CYC   0x15u
#define R_STATE 0x16u
#define R_ROW   0x17u
#define R_DIRTY 0x18u
#define R_MARK  0x19u
#define R_SAVED 0x1Au
#define ST(r)     ((uint16_t)(0x225Fu + 3u * (r)))    /* +0–+1 계수, +2 상태 */
#define STB(r)    ((uint16_t)(ST(r) + 2u))
#define ROW(r)    ((uint16_t)(0x9E81u + 12u * (r)))   /* 행 표 */
#define DESC(r)   ((uint16_t)(ROW(r) + 4u))

#define NV_CYC  0x1FAu      /* NV [11F6] 기준 */
#define NV_BMP  0x1E2u
#define NV_REC  0x78u

static uint8_t *dm(uint16_t a)
{
	static uint8_t junk;
	if (a >= DEM_RAM_LO && a < DEM_RAM_HI) return &dem_ram[a - DEM_RAM_LO];
	spas_bgnd(0xD0A60000u | a);   /* 옮긴 코드의 잘못 (원본 행 번호로는 닿지 않는다) */
	junk = 0;
	return &junk;
}
static uint8_t g8(uint16_t a) { return *dm(a); }
static void s8(uint16_t a, uint8_t v) { *dm(a) = v; }
static uint16_t g16(uint16_t a) { return (uint16_t)(g8(a) << 8 | g8((uint16_t)(a + 1u))); }
static void s16(uint16_t a, uint16_t v) { s8(a, (uint8_t)(v >> 8)); s8((uint16_t)(a + 1u), (uint8_t)v); }
static void bset(uint16_t a, uint8_t m) { s8(a, (uint8_t)(g8(a) | m)); }
static void bclr(uint16_t a, uint8_t m) { s8(a, (uint8_t)(g8(a) & (uint8_t)~m)); }

static uint8_t rb(uint16_t a)
{
	if (a >= DEM_ROM_BASE && a < DEM_ROM_END) return dem_rom[a - DEM_ROM_BASE];
	spas_bgnd(0xD0A70000u | a);
	return 0xFF;
}
static uint16_t rw(uint16_t a) { return (uint16_t)(rb(a) << 8 | rb((uint16_t)(a + 1u))); }

static void fill_rec(uint8_t n)   /* 레코드 +0–+23 을 FF 로 (원본 STD 2,X+ × 12) */
{
	for (uint8_t i = 0; i < 24; i++) s8((uint16_t)(REC(n) + i), 0xFF);
}

/* ------------------------------------------------------------ 계열 함수 표 (원본 F0:A3BC) */

typedef struct {
	void (*init)(uint16_t st, uint16_t desc);                               /* A3BC */
	void (*set)(uint16_t st, uint16_t desc, uint8_t state, uint8_t row);    /* A3C0 */
	void (*per)(uint16_t st, uint16_t desc, uint8_t row);                   /* A3C4 */
	void (*rep)(uint16_t st, uint16_t desc, uint8_t status, uint8_t row);   /* A3C8 */
} fam_fns;

static const fam_fns *fam(uint8_t row);
static void fam_missing(uint8_t f, uint8_t slot) { spas_bgnd(0xD0A3B000u | (uint32_t)f << 4 | slot); }   /* 원본은 빈 칸(0:0000)을 부른다 */

static void row_init(uint8_t r)
{
	const fam_fns *f = fam(r);
	if (f && f->init) f->init(ST(r), DESC(r));
	else fam_missing(rb(DESC(r)) >> 4, 0);
}

/* F0:B0E3 */
static void row_set(uint8_t r, uint8_t state)
{
	const fam_fns *f = fam(r);
	if (f && f->set) f->set(ST(r), DESC(r), state, r);
	else fam_missing(rb(DESC(r)) >> 4, 1);
}

/* ------------------------------------------------------------ 작은 조회 */

uint32_t dem_row_mask(uint8_t row) { return (uint32_t)rw(ROW(row)) << 16 | rw((uint16_t)(ROW(row) + 2u)); }   /* F0:BEDC */

static int mask_on(uint8_t r)   /* BB92·BC28: 행 마스크가 활성 마스크에 다 들어 있다 */
{
	uint32_t act = (uint32_t)g16(AMASK) << 16 | g16((uint16_t)(AMASK + 2u));
	return (dem_row_mask(r) & act) == dem_row_mask(r);
}

/* F0:B1A8 */
static uint8_t st_class(uint8_t r)
{
	uint8_t s = g8(STB(r));
	if (s & 4) return 2;
	if (s & 2) return 1;
	return 0;
}

/* F0:B247 저장 비트 번호 (마스크 X 의 200h 면 FF) */
static uint8_t bit_of(uint8_t r)
{
	if (dem_row_mask(r) & 0x02000000u) return 0xFF;
	return rb((uint16_t)(0xA35Au + r));
}

/* F0:B1CC 앞 행 상태: 앞 행 가운데 고장(04)이 있으면 2, 번호가 작은 앞 행이 보류(08)면 1 */
static uint8_t dep(uint8_t r)
{
	uint8_t idx = rb((uint16_t)(0x9E1Fu + r));
	if ((uint8_t)(idx + 1u) == 0) return 0;
	uint8_t res = 0;
	for (uint8_t i = 0; rb((uint16_t)(0x9DD9u + 3u * idx)) > i; i++) {
		uint8_t r2 = rb((uint16_t)(rw((uint16_t)(0x9DD7u + 3u * idx)) + i));
		if (g8(STB(r2)) & 4) res = 2;
		else if ((g8(STB(r2)) & 8) && r > r2 && res == 0) res = 1;
	}
	return res;
}

/* F0:B0B4 행의 레코드 번호 (없으면 FF) */
static uint8_t rec_of(uint8_t r)
{
	uint8_t res = 0xFF;
	for (uint8_t k = 0; k < 12 && res == 0xFF; k++)
		if (g8((uint16_t)(REC(k) + R_ROW)) == r) res = k;
	return res;
}

uint8_t dem_state(uint8_t row) { return st_class(row); }                         /* F0:BD6A */
uint8_t dem_bd72(uint8_t row) { return (g8(STB(row)) & 0x08) ? 1 : 0; }          /* F0:BD72 */
uint8_t dem_bd88(uint8_t row) { return (g8(STB(row)) & 0x01) ? 1 : 0; }          /* F0:BD88 */
uint8_t dem_bd9e(uint8_t row) { return (g8(STB(row)) & 0x10) ? 1 : 0; }          /* F0:BD9E */
uint8_t dem_priority(uint8_t row) { return rb((uint16_t)(ROW(row) + 7u)); }      /* F0:BF99 */

/* ------------------------------------------------------------ 보류 정지 화면 칸 (20CE) */

/* F0:A818 */
static void slots_init(void)
{
	for (uint8_t k = 0; k < 5; k++) s8(SLOT(k), 0xFF);
}

/* F0:A832 (원본은 칸 표 20CE 와 표시 자리를 스택으로 받는다. 부르는 곳은 A95E 하나라 칸 표는 늘 20CE) */
static void slot_take(uint8_t row, uint8_t *flags)
{
	uint8_t best = 0xFF, k;
	for (k = 0; k < 5; k++) {
		uint8_t s = g8(SLOT(k));
		if (s == row) break;
		if ((uint8_t)(s + 1u) == 0) best = k;
	}
	if (k < 5) return;
	if (best == 0xFF) {   /* 빈 칸 없음: 우선순위 값이 가장 큰 칸 가운데 입력(10) 없는 것, 없으면 있는 것 */
		uint8_t a = 0xFF, b = 0xFF, pr = dem_priority(row);
		for (k = 0; k < 5; k++) {
			uint8_t p = dem_priority(g8(SLOT(k)));
			if (p < pr) continue;
			if (p > pr) { pr = p; a = 0xFF; b = 0xFF; }
			if (dem_bd9e(g8(SLOT(k))) == 0) a = k;
			else b = k;
		}
		best = a != 0xFF ? a : b;
		if (best == 0xFF) return;
	}
	if ((uint8_t)(g8(SLOT(best)) + 1u) != 0) bset(STB(g8(SLOT(best))), 0x80);
	ff_capture((uint16_t)(SLOT(best) + 1u), dm((uint16_t)(SLOT(best) + 1u)));
	s8(SLOT(best), row);
	*flags |= 0x40;
}

/* F0:A90A 상태 40·80 표시 갱신 */
static void slot_upd(uint8_t row, uint8_t v)
{
	uint8_t res = 0, fl = 0;
	switch (v) {
	case 0:
		for (uint8_t k = 0; k < 5; k++) {
			if (g8(SLOT(k)) != row) continue;
			if (dem_bd72(row) == 0) { s8(SLOT(k), 0xFF); fl |= 0x80; }
			else fl |= 0x40;
			break;
		}
		res |= fl;
		break;
	case 1:
		slot_take(row, &fl);
		res |= fl;
		break;
	case 2:
	case 3:
		break;
	default:
		spas_bgnd(0x7C291Eu);   /* F0:A91E 다음 A970 */
		break;
	}
	bclr(STB(row), 0xC0);
	s8(STB(row), (uint8_t)(res | g8(STB(row))));
}

/* F0:A98B */
static void slot_drop(uint8_t row)
{
	for (uint8_t k = 0; k < 5; k++)
		if (g8(SLOT(k)) == row) { s8(SLOT(k), 0xFF); return; }
}

/* ------------------------------------------------------------ 정지 화면 레코드 (211B) */

static void rec_upd(uint8_t row, uint8_t state);
static void recs_fill_faults(void);

/* F0:A526 레코드가 지워질 때까지 남은 주기 (FF = 안 지움) */
static uint8_t rec_age(uint8_t n)
{
	if ((uint8_t)(g8(CYC) + 1u) == 0) return 0xFF;
	if (g8((uint16_t)(REC(n) + R_STATE)) == 2) return 0xFF;
	if (dem_row_mask(g8((uint16_t)(REC(n) + R_ROW))) & 0x04000000u) return 0xFF;
	uint8_t c = g8((uint16_t)(REC(n) + R_CYC));
	uint8_t d = (uint8_t)(c - g8(CYC));
	if (c < g8(CYC)) d--;
	return d;
}

/* F0:A582 레코드 주기 칸 */
static void rec_cycle(uint8_t n)
{
	uint16_t a = (uint16_t)(REC(n) + R_CYC);
	if (dem_row_mask(g8((uint16_t)(REC(n) + R_ROW))) & 0x04000000u) { s8(a, 0xFF); return; }
	uint8_t st = g8((uint16_t)(REC(n) + R_STATE));
	if (st == 2) s8(a, g8(CYC));
	else if (st == 1) {
		s8(a, (uint8_t)(g8(CYC) + 0x1Eu));
		if ((uint16_t)(g8(CYC) + 0x1Eu) >= 0xFFu) s8(a, (uint8_t)(g8(a) + 1u));
	}
}

/* F0:A5EE 행에 쓸 레코드 고르기: 4 같은 행, 3 빈 것, 2 이력 레코드, 1 고장 레코드 순 */
static uint8_t rec_pick(uint8_t row)
{
	uint8_t st = 0, bp = 0, best = 0xFF;
	for (uint8_t k = 0; k < 12 && st != 4; k++) {
		uint8_t r = g8((uint16_t)(REC(k) + R_ROW));
		if (r == row) { best = k; st = 4; continue; }
		if (g8((uint16_t)(REC(k) + R_MARK)) != 0) continue;
		if (st < 3 && (uint8_t)(r + 1u) == 0) { best = k; st = 3; continue; }
		if (dem_priority(row) > dem_priority(r)) continue;
		if (dem_row_mask(r) & 0x04000000u) continue;
		if (dem_priority(r) < bp) continue;
		bp = dem_priority(r);
		if (st > 2) continue;
		uint8_t rs = g8((uint16_t)(REC(k) + R_STATE));
		if (rs == 1) {
			if (st >= 2) {
				uint8_t a = rec_age(k);
				if (!(rec_age(best) > a) &&
				    dem_priority(r) >= dem_priority(g8((uint16_t)(REC(best) + R_ROW)))) continue;
			}
			best = k;
			st = 2;
		} else if (rs == 2) {
			if (st != 0 && dem_priority(r) <= dem_priority(g8((uint16_t)(REC(best) + R_ROW)))) continue;
			best = k;
			st = 1;
		} else {
			spas_bgnd(0x7C2718u);   /* F0:A718 다음 칸 */
		}
	}
	return best;
}

/* F0:A9AF 레코드 화면 채우기: 첫 화면은 보류 칸에서 옮기거나 새로, 확정 화면은 새로 */
static void rec_fill(uint8_t row, uint8_t n, uint8_t same)
{
	if (same == 0) {
		uint8_t k;
		for (k = 0; k < 5; k++)
			if (g8(SLOT(k)) == row) break;
		if (k < 5) {
			for (uint8_t i = 0; i < 10; i++) s8((uint16_t)(REC(n) + i), g8((uint16_t)(SLOT(k) + 1u + i)));
			s8(SLOT(k), 0xFF);
		} else {
			ff_capture(REC(n), dm(REC(n)));
		}
	}
	ff_capture((uint16_t)(REC(n) + 10u), dm((uint16_t)(REC(n) + 10u)));
	bclr(STB(row), 0xC0);
}

static void rec_write(uint8_t n)   /* AD5E–ADA5, AC0B–AC38 */
{
	if (g8(NV_EN) != 0 &&
	    nv_write(REC(n), dm(REC(n)), (uint16_t)(24u * n + nv_base() + NV_REC), 0x18) != 0) {
		s8((uint16_t)(REC(n) + R_DIRTY), 0);
		s8((uint16_t)(REC(n) + R_SAVED), 1);
	} else {
		s8(REC_PEND, 1);
	}
}

/* F0:AC72 행 상태(0 정상, 1 이력, 2 고장)를 레코드에 */
static void rec_upd(uint8_t row, uint8_t state)
{
	if (g8(NV_OK) == 0) return;
	if ((uint8_t)(bit_of(row) + 1u) == 0) return;
	uint8_t n = rec_pick(row);
	if (n == 0xFF) return;   /* 원본은 이 앞에서 [2132 + 27×FF] 를 읽어 두지만 쓰지 않는다 */
	uint8_t same = g8((uint16_t)(REC(n) + R_ROW)) == row;
	s8((uint16_t)(REC(n) + R_DIRTY), 0);
	if (state == 0) {
		if (same) {
			fill_rec(n);
			s8((uint16_t)(REC(n) + R_DIRTY), 1);
			s8((uint16_t)(REC(n) + R_SAVED), 0);
			recs_fill_faults();
		}
	} else if (!(same && g8((uint16_t)(REC(n) + R_STATE)) == state)) {
		if (state == 2) rec_fill(row, n, same);
		s8((uint16_t)(REC(n) + R_ROW), row);
		s8((uint16_t)(REC(n) + R_STATE), state);
		if (!same) {
			s8((uint16_t)(REC(n) + R_CNT), 1);
			s8((uint16_t)(REC(n) + R_SAVED), 0);
		} else if (state == 2 && g8((uint16_t)(REC(n) + R_CNT)) < 0xFE) {
			s8((uint16_t)(REC(n) + R_CNT), (uint8_t)(g8((uint16_t)(REC(n) + R_CNT)) + 1u));
		}
		rec_cycle(n);
		s8((uint16_t)(REC(n) + R_DIRTY), 1);
	}
	if (g8((uint16_t)(REC(n) + R_DIRTY)) != 0) rec_write(n);
}

/* F0:ADAB 레코드 없는 고장 행에 레코드 */
static void recs_fill_faults(void)
{
	if (g8(NV_OK) == 0) return;
	for (uint8_t r = 0; r < DEM_ROWS; r++)
		if (st_class(r) == 2 && rec_of(r) == 0xFF) rec_upd(r, 2);
}

/* ------------------------------------------------------------ 운전 주기 (2105–2107) */

/* F0:A7CF */
static void cycle_save(void)
{
	uint8_t c = g8(CYC), v = g8(CYC_NV);
	if (c == v) return;
	if ((uint8_t)(c + 1u) == 0) return;
	if ((uint8_t)(v + 1u) != 0) {
		uint8_t d = (uint8_t)(c - v);
		if (v > c) d--;
		if (d < 10) return;
	}
	if (nv_write(CYC, dm(CYC), (uint16_t)(nv_base() + NV_CYC), 1) != 0) s8(CYC_NV, g8(CYC));
}

/* F0:A72F 주기 번호가 바뀌면 다 된 이력 레코드를 지운다 */
static void cycle_set(uint8_t c)
{
	if (c == g8(CYC)) return;
	uint8_t fl = 0;
	s8(CYC, c);
	for (uint8_t n = 0; n < 12; n++) {
		if (rec_age(n) == 0 && !(dem_row_mask(g8((uint16_t)(REC(n) + R_ROW))) & 0x04000000u)) {
			fill_rec(n);
			s8((uint16_t)(REC(n) + R_DIRTY), 1);
			s8((uint16_t)(REC(n) + R_MARK), 0);
			s8(REC_PEND, 1);
			fl = 1;
		} else {
			s8((uint16_t)(REC(n) + R_MARK), 1);
		}
	}
	cycle_save();
	if (fl) recs_fill_faults();
	for (uint8_t n = 0; n < 12; n++) s8((uint16_t)(REC(n) + R_MARK), 0);
}

/* F0:A4CC */
static void cycle_init(void)
{
	s8(CYC_NV, 0xFF);
	s8(CYC, 0xFF);
	s8(CYC_DONE, 0);
}

/* F0:A4D8 */
static void cycle_load(void)
{
	if ((uint8_t)(g8(CYC_NV) + 1u) == 0 &&
	    nv_read((uint16_t)(nv_base() + NV_CYC), CYC_NV, dm(CYC_NV), 1) != 0 &&
	    (uint8_t)(g8(CYC_NV) + 1u) != 0 && (uint8_t)(g8(CYC) + 1u) == 0)
		cycle_set(g8(CYC_NV));
	if (g8(CYC_DONE) == 0 && g8(NV_OK) != 0 && g8(CYC) != 0xFF) {
		cycle_set(g8(CYC));   /* 원본도 같은 번호로 불러 바로 돌아온다 */
		s8(CYC_DONE, 1);
	}
	cycle_save();
}

/* ------------------------------------------------------------ 저장 비트표 (210D) */

/* F0:AFFA */
static void bmp_clear(uint8_t row)
{
	uint8_t b = bit_of(row);
	if (b == 0xFF) return;
	uint16_t a = (uint16_t)(BMP + (b >> 3));
	uint8_t m = (uint8_t)(1u << (b & 7));
	if (g8(a) & m) bclr(a, m);
	if (g8(NV_OK) == 0) return;
	if (nv_write(BMP, dm(BMP), (uint16_t)(nv_base() + NV_BMP), 10) != 0) s8(BMP_DIRTY, 0);
	else s8(BMP_DIRTY, 1);
}

static void bmp_set(uint8_t b)   /* AE77–AE98, AFAD–AFCE */
{
	bset((uint16_t)(BMP + (b >> 3)), (uint8_t)(1u << (b & 7)));
	s8(BMP_DIRTY, 1);
}

/* F0:B073 (BDB4) */
uint8_t dem_bdb4(uint8_t row)
{
	uint8_t b = bit_of(row);
	if (b == 0xFF) return dem_bd88(row);
	return (g8((uint16_t)(BMP + (b >> 3))) & (1u << (b & 7))) ? 0 : 1;
}

/* ------------------------------------------------------------ 상태 바뀜 (F0:B119) */

static void notify(uint8_t row, uint8_t old, uint8_t nw)
{
	if ((uint8_t)(bit_of(row) + 1u) == 0) return;
	if (!(nw & 4)) {
		if (old & 4) bset(STB(row), 0x80);
		if (nw & 0x10) {
			if (g8(STB(row)) & 0x80) slot_upd(row, (old & 2) ? 3 : 1);
		} else {
			if (g8(STB(row)) & 0x40) slot_upd(row, (old & 2) ? 2 : 0);
		}
	}
	if (old == nw) return;
	if ((old & 6) != (nw & 6)) rec_upd(row, st_class(row));
	if ((old & 1) != (nw & 1)) bmp_clear(row);
}

/* ------------------------------------------------------------ 계열 1: 계수 디바운스 (B3D4–B51D) */

static void dec1(uint16_t desc, uint8_t *up, uint8_t *down, uint16_t *lim)   /* F0:B39F */
{
	uint8_t d0 = rb(desc), d1 = rb((uint16_t)(desc + 1u)), d2 = rb((uint16_t)(desc + 2u));
	*up = (uint8_t)(((d0 << 1) & 0x1E) + (d1 >> 7));
	*down = (uint8_t)((d1 & 0x78) >> 3);
	*lim = (uint16_t)((d1 & 7) << 8 | d2);
}

static void f1_init(uint16_t st, uint16_t desc)   /* F0:B3D4 */
{
	(void)desc;
	s16(st, 0);
	s8((uint16_t)(st + 2u), 0x80);
}

static void f1_set(uint16_t st, uint16_t desc, uint8_t state, uint8_t row)   /* F0:B3E3 */
{
	uint16_t sb = (uint16_t)(st + 2u);
	(void)row;
	if (state == 2) {
		if (!(g8(sb) & 4)) {
			uint8_t up, down;
			uint16_t lim;
			dec1(desc, &up, &down, &lim);
			s16(st, lim);
			bclr(sb, 8);
		}
		bset(sb, 6);
	} else {
		if (g8(sb) & 4) { s16(st, 0); bclr(sb, 0x0C); }
		if (state == 0) { bclr(sb, 2); bset(sb, 0x80); }
		else bset(sb, 0x82);
	}
}

static void f1_per(uint16_t st, uint16_t desc, uint8_t row)   /* F0:B428 */
{
	(void)desc;
	if ((g8((uint16_t)(st + 2u)) & 0x0C) == 8 && dep(row) == 2) {
		s16(st, 0);
		bclr((uint16_t)(st + 2u), 8);
	}
}

static void f1_rep(uint16_t st, uint16_t desc, uint8_t status, uint8_t row)   /* F0:B447 */
{
	uint16_t sb = (uint16_t)(st + 2u);
	uint8_t old = g8(sb), up, down;
	uint16_t lim;
	bset(sb, 1);
	if (status != 0) {
		dec1(desc, &up, &down, &lim);
		bset(sb, 0x10);
		if (g16(st) < lim) {
			uint8_t s = dep(row);
			uint16_t diff = (uint16_t)(lim - g16(st));
			if (up < diff) {
				if (s == 2) { s16(st, 0); bclr(sb, 8); }
				else { s16(st, (uint16_t)(up + g16(st))); bset(sb, 8); }
			} else if (s == 2) {
				s16(st, 0);
				bclr(sb, 8);
			} else if (s == 1) {
				s16(st, (uint16_t)(lim - 1u));
				bset(sb, 8);
			} else {
				bclr(sb, 8);
				bset(sb, 6);
				s16(st, lim);
			}
		}
	} else {
		bclr(sb, 0x10);
		if (g16(st) != 0) {
			uint8_t k = 0;
			if (!(g8(sb) & 4) && dep(row) == 2) k = 1;
			if (k) {
				s16(st, 0);
				bclr(sb, 0x0C);
			} else {
				dec1(desc, &up, &down, &lim);
				if (down >= g16(st)) { s16(st, 0); bclr(sb, 0x0C); }
				else { s16(st, (uint16_t)(g16(st) - down)); bset(sb, 8); }
			}
		}
	}
	notify(row, old, g8(sb));
}

/* ------------------------------------------------------------ 계열 2: 보고가 끊기면 고장 (B51E–B6D8) */

static void dec2(uint16_t desc, uint16_t *a, uint16_t *b)   /* F0:B51E */
{
	uint8_t d0 = rb(desc), d1 = rb((uint16_t)(desc + 1u)), d2 = rb((uint16_t)(desc + 2u));
	*a = (uint16_t)(((d0 * 16u) & 0xF0u) + (d1 >> 4));
	*b = (uint16_t)((d1 & 0x0F) << 8 | d2);
	if (*a != 0) (*a)++;
	else if (*b != 0) (*b)++;   /* 원본: 첫 값이 0 아니면 둘째는 그대로 */
}

static void f2_init(uint16_t st, uint16_t desc)   /* F0:B55F */
{
	uint16_t a, b;
	dec2(desc, &a, &b);
	s8((uint16_t)(st + 2u), 0x80);
	s16(st, a);
}

static void f2_set(uint16_t st, uint16_t desc, uint8_t state, uint8_t row)   /* F0:B57A */
{
	uint16_t sb = (uint16_t)(st + 2u), a, b;
	(void)row;
	if (state == 2) {
		if (!(g8(sb) & 4)) {
			dec2(desc, &a, &b);
			s16(st, a);
			bclr(sb, 8);
		}
		bset(sb, 6);
	} else {
		if (g8(sb) & 4) {
			dec2(desc, &a, &b);
			s16(st, a != 0 ? a : 1);
			bclr(sb, 0x0C);
		}
		if (state == 0) { bclr(sb, 2); bset(sb, 0x80); }
		else bset(sb, 0x82);
	}
}

static void f2_per(uint16_t st, uint16_t desc, uint8_t row)   /* F0:B5D4 */
{
	uint16_t sb = (uint16_t)(st + 2u), a, b;
	uint8_t old = g8(sb);
	if (g16(st) == 0) return;
	uint8_t s = dep(row);
	if (s == 2) {
		dec2(desc, &a, &b);
		s16(st, a);
		if (!(g8(sb) & 8)) return;
		bclr(sb, 8);
	} else {
		s16(st, (uint16_t)(g16(st) - 1u));
		if (g16(st) != 0) return;
		if (g8(sb) & 8) {
			if (s == 1) { s16(st, 1); bset(sb, 8); }
			else { bclr(sb, 8); bset(sb, 6); }
		} else {
			dec2(desc, &a, &b);
			if (g8(sb) & 4) {
				bset(sb, 0x11);
			} else {
				bset(sb, 0x19);
				s16(st, b);
				if (b == 0) {
					if (s == 1) { s16(st, 1); bset(sb, 8); }
					else { bclr(sb, 8); bset(sb, 6); }
				}
			}
		}
	}
	notify(row, old, g8(sb));
}

static void f2_rep(uint16_t st, uint16_t desc, uint8_t status, uint8_t row)   /* F0:B660 */
{
	uint16_t sb = (uint16_t)(st + 2u), a, b;
	uint8_t old = g8(sb);
	if (status != 0) { bclr(sb, 0x10); bset(sb, 1); }
	bclr(sb, 4);
	dec2(desc, &a, &b);
	s16(st, a);
	if (a != 0) {
		bclr(sb, 8);
	} else {
		uint8_t s = dep(row);
		if (s == 2) {
			s16(st, 1);
			bclr(sb, 8);
		} else {
			s16(st, b);
			if (b != 0) bset(sb, 8);
			else if (s == 1) { s16(st, 1); bset(sb, 8); }
			else { bclr(sb, 8); bset(sb, 6); }
		}
	}
	notify(row, old, g8(sb));
}

/* ------------------------------------------------------------ 계열 4: 묶음 행 (B6D9–B920) */

static void dec4(uint16_t desc, uint8_t *n, uint16_t *list)   /* F0:B6D9 */
{
	uint16_t k3 = (uint16_t)(3u * rb((uint16_t)(desc + 1u)));
	*n = rb((uint16_t)(0xA32Cu + k3));
	*list = rw((uint16_t)(0xA32Au + k3));
}

static void f4_init(uint16_t st, uint16_t desc)   /* F0:B702 */
{
	uint8_t n;
	uint16_t list;
	s16(st, 0);
	s8((uint16_t)(st + 2u), 0x80);
	dec4(desc, &n, &list);
	for (uint8_t i = 0; i < n; i++) row_init(rb((uint16_t)(list + i)));
}

static void f4_set(uint16_t st, uint16_t desc, uint8_t state, uint8_t row)   /* F0:B761 */
{
	uint16_t sb = (uint16_t)(st + 2u), list;
	uint8_t n;
	(void)row;
	if (state == 2) {
		if (!(g8(sb) & 4)) { bclr(sb, 8); bset(sb, 4); }
		bset(sb, 2);
	} else {
		if (g8(sb) & 4) bclr(sb, 0x0C);
		if (state == 0) { bclr(sb, 2); bset(sb, 0x80); }
		else bset(sb, 0x82);
	}
	dec4(desc, &n, &list);
	for (uint8_t i = 0; i < n; i++) {
		uint8_t r = rb((uint16_t)(list + i));
		if (st_class(r) < state) row_set(r, state);
	}
}

static void f4_per(uint16_t st, uint16_t desc, uint8_t row)   /* F0:B7C9 */
{
	uint16_t sb = (uint16_t)(st + 2u), list;
	uint8_t old = g8(sb), n;
	dec4(desc, &n, &list);
	uint8_t acc = g8(STB(rb(list)));
	for (uint8_t i = 1; i < n; i++) {
		uint8_t x = g8(STB(rb((uint16_t)(list + i))));
		if (acc & 4) {
			if (x & 4) {
				acc = (uint8_t)((x & 0xF7) | acc);
				acc = (uint8_t)((x | 0xF7) & acc);
			} else {
				acc |= (uint8_t)(x & 1);
			}
		} else if (x & 4) {
			acc = (uint8_t)((acc & 1) | x);
		} else {
			acc |= x;
		}
	}
	acc |= (uint8_t)(old & 3);
	if (g8(st) & 1) {   /* 계열 4 는 계수 상위 바이트 b0 을 표시로 쓴다 */
		if ((old & 4) && !(acc & 4)) {
			uint8_t a = 1, b = 1;
			for (uint8_t i = 1; i < n; i++) {
				uint8_t y = g8(STB(rb((uint16_t)(list + i))));
				a = (a && (y & 1)) ? 1 : 0;
				b = (b && !(y & 0x10)) ? 1 : 0;
			}
			if (!a) acc &= (uint8_t)~1;
			if (!(a && b)) acc |= 4;
		} else {
			bclr(st, 1);
		}
	}
	if (acc & 4) {
		if (!(old & 4)) {
			uint8_t s = dep(row);
			if (s == 1) acc = (uint8_t)((acc & (uint8_t)~6) | (old & 2) | 8);
			else if (s == 2) acc = (uint8_t)((acc & (uint8_t)~0x0E) | (old & 2));
		}
	} else if ((acc & 8) && dep(row) == 2) {
		acc &= (uint8_t)~8;
	}
	if (!(old & 6) && (acc & 6) == 2) {
		s8(sb, (uint8_t)(acc | 4));
		notify(row, old, (uint8_t)(acc | 4));
	}
	s8(sb, acc);
	notify(row, old, acc);
}

static void f4_rep(uint16_t st, uint16_t desc, uint8_t status, uint8_t row) { (void)st; (void)desc; (void)status; (void)row; }   /* F0:B920 RTC */

/* ------------------------------------------------------------ 계열 5: 다른 이벤트로 넘기기 (B921–B9A4) */

static void f5_init(uint16_t st, uint16_t desc) { (void)desc; s16(st, 0); s8((uint16_t)(st + 2u), 0); }   /* F0:B93C */
static void f5_set(uint16_t st, uint16_t desc, uint8_t state, uint8_t row) { (void)st; (void)desc; (void)state; (void)row; }   /* F0:B945 RTC */
static void f5_per(uint16_t st, uint16_t desc, uint8_t row) { (void)st; (void)desc; (void)row; }   /* F0:B946 RTC */

static void f5_rep(uint16_t st, uint16_t desc, uint8_t status, uint8_t row)   /* F0:B947 (B921 풀이) */
{
	uint8_t d0 = rb(desc);
	uint8_t mode = (uint8_t)((d0 & 0x0C) >> 2), sub = (uint8_t)(d0 & 3), ev = rb((uint16_t)(desc + 1u));
	uint8_t ok;
	(void)st;
	(void)row;
	switch (mode) {
	case 0: ok = 1; break;
	case 1: ok = 0; break;
	case 2: ok = status != 0; break;
	case 3: ok = status == 0; break;
	default: spas_bgnd(0x7C3962u); ok = 0; break;   /* 2비트라 닿지 않는다 */
	}
	if (!ok) return;
	switch (sub) {
	case 0: break;
	case 1: status = status == 0 ? 1 : 0; break;
	case 2: status = 1; break;
	case 3: status = 0; break;
	default: spas_bgnd(0x7C3984u); break;
	}
	dem_report(ev, status);
}

/* ------------------------------------------------------------ 계열 6: 시간 디바운스 (B9A5–BB2F) */

static void dec6(uint16_t desc, uint16_t *a, uint16_t *b)   /* F0:B9A5 */
{
	uint8_t d0 = rb(desc), d1 = rb((uint16_t)(desc + 1u)), d2 = rb((uint16_t)(desc + 2u));
	*a = (uint16_t)(((d0 << 1) & 0x1E) << 8 | ((d1 << 1) & 0x1FE) | (d2 >> 7));
	*b = (uint16_t)(d2 & 0x7F);
	if (*a != 0) (*a)++;
	if (*b != 0) (*b)++;
}

static void f6_init(uint16_t st, uint16_t desc)   /* F0:B9E9 */
{
	(void)desc;
	s16(st, 0);
	s8((uint16_t)(st + 2u), 0x80);
}

static void f6_set(uint16_t st, uint16_t desc, uint8_t state, uint8_t row)   /* F0:B9F8 */
{
	uint16_t sb = (uint16_t)(st + 2u);
	(void)desc;
	(void)row;
	s16(st, 0);
	if (state == 2) {
		bclr(sb, 8);
		bset(sb, 6);
	} else {
		bclr(sb, 0x1C);
		if (state == 0) { bclr(sb, 2); bset(sb, 0x80); }
		else bset(sb, 0x82);
	}
}

static void f6_per(uint16_t st, uint16_t desc, uint8_t row)   /* F0:BA24 */
{
	uint16_t sb = (uint16_t)(st + 2u), a, b;
	if (g16(st) == 0) return;
	uint8_t old = g8(sb);
	if (!(g8(sb) & 0x10)) {
		s16(st, (uint16_t)(g16(st) - 1u));
		if (g16(st) == 0) bclr(sb, 0x0C);
	} else {
		uint8_t s = dep(row);
		if (s == 2) {
			dec6(desc, &a, &b);
			s16(st, a);
			bclr(sb, 8);
		} else {
			s16(st, (uint16_t)(g16(st) - 1u));
			if (g16(st) != 0) bset(sb, 8);
			else if (s == 1) s16(st, 1);
			else { bclr(sb, 8); bset(sb, 6); }
		}
	}
	notify(row, old, g8(sb));
}

static void f6_rep(uint16_t st, uint16_t desc, uint8_t status, uint8_t row)   /* F0:BA90 */
{
	uint16_t sb = (uint16_t)(st + 2u), a, b;
	uint8_t old = g8(sb);
	dec6(desc, &a, &b);
	bset(sb, 1);
	if (status != 0) {
		if (!(g8(sb) & 0x10)) {
			bset(sb, 0x10);
			if (g16(st) != 0) {
				s16(st, 0);
				bclr(sb, 8);
			} else {
				s16(st, a);
				uint8_t s = dep(row);
				if (s == 2) {
					bclr(sb, 8);
					if (g16(st) == 0) s16(st, 1);
				} else if (g16(st) != 0) {
					bset(sb, 8);
				} else if (s == 1) {
					s16(st, 1);
					bset(sb, 8);
				} else {
					bset(sb, 6);
				}
			}
		}
	} else if (g8(sb) & 0x10) {
		bclr(sb, 0x10);
		if (g16(st) != 0) {
			s16(st, 0);
			bclr(sb, 8);
		} else {
			s16(st, b);
			if (b != 0) bset(sb, 8);
			else bclr(sb, 4);
		}
	} else if ((g8(sb) & 4) && g16(st) == 0) {
		s16(st, b);
		if (b == 0) bclr(sb, 4);
		else bset(sb, 8);
	}
	notify(row, old, g8(sb));
}

/* ------------------------------------------------------------ 계열 표 */

static const fam_fns fams[8] = {
	[1] = { f1_init, f1_set, f1_per, f1_rep },
	[2] = { f2_init, f2_set, f2_per, f2_rep },
	[4] = { f4_init, f4_set, f4_per, f4_rep },
	[5] = { f5_init, f5_set, f5_per, f5_rep },
	[6] = { f6_init, f6_set, f6_per, f6_rep },
};
const uint32_t dem_fam_orig[8][4] = {
	[1] = { 0x7C33D4u, 0x7C33E3u, 0x7C3428u, 0x7C3447u },
	[2] = { 0x7C355Fu, 0x7C357Au, 0x7C35D4u, 0x7C3660u },
	[4] = { 0x7C3702u, 0x7C3761u, 0x7C37C9u, 0x7C3920u },
	[5] = { 0x7C393Cu, 0x7C3945u, 0x7C3946u, 0x7C3947u },
	[6] = { 0x7C39E9u, 0x7C39F8u, 0x7C3A24u, 0x7C3A90u },
};

static const fam_fns *fam(uint8_t row)
{
	uint8_t f = rb(DESC(row)) >> 4;
	return f < 8 && fams[f].init ? &fams[f] : 0;
}

/* ------------------------------------------------------------ 레코드 읽기·쓰기 (NV) */

/* F0:AA64 */
static void recs_load(void)
{
	s8(NV_OK, 1);
	for (uint8_t n = 0; n < 12; n++) {
		if (nv_read((uint16_t)(24u * n + nv_base() + NV_REC), REC(n), dm(REC(n)), 0x18) == 0) {
			s8(NV_OK, 0);
			continue;
		}
		s8((uint16_t)(REC(n) + R_DIRTY), 0);
		s8((uint16_t)(REC(n) + R_SAVED), 1);
		uint8_t r = g8((uint16_t)(REC(n) + R_ROW));
		if (r >= 0xFF) continue;
		if (r >= DEM_ROWS || (uint8_t)(bit_of(r) + 1u) == 0 || g8((uint16_t)(REC(n) + R_STATE)) > 2) {
			spas_bgnd(0x7C2AC4u);   /* F0:AAC4 다음: 레코드를 FF 로 */
			fill_rec(n);
			continue;
		}
		if ((g8(STB(r)) & 0x24) == 0x20 && g8((uint16_t)(REC(n) + R_STATE)) == 2) s8((uint16_t)(REC(n) + R_STATE), 1);
		row_set(r, g8((uint16_t)(REC(n) + R_STATE)));
	}
	s8(REC_PEND, 0);
	if (g8(NV_OK) != 0) {
		uint8_t loc[10];   /* 원본은 스택 칸. NV 가 채우지 못하면 쓰지 않는다 */
		s8(BMP_DIRTY, 0);
		if (nv_read((uint16_t)(nv_base() + NV_BMP), 0, loc, 10) != 0) {
			for (uint8_t i = 0; i < 10; i++) {
				uint8_t v = g8((uint16_t)(BMP + i));
				if (v == loc[i]) continue;
				if ((uint8_t)(v + 1u) != 0) s8(BMP_DIRTY, 1);
				s8((uint16_t)(BMP + i), (uint8_t)(loc[i] & g8((uint16_t)(BMP + i))));
			}
		} else {
			s8(NV_OK, 0);
		}
	} else {
		s8(BMP_DIRTY, 0);
	}
	if (g8(NV_OK) == 0) return;
	for (uint8_t r = 0; r < DEM_ROWS; r++)
		if ((g8(STB(r)) & 6) && rec_of(r) == 0xFF) rec_upd(r, (g8(STB(r)) & 4) ? 2 : 1);
}

/* F0:AA24 */
static void recs_init(void)
{
	s8(NV_OK, 1);
	for (uint8_t n = 0; n < 12; n++) {
		s8((uint16_t)(REC(n) + R_ROW), 0xFF);
		s8((uint16_t)(REC(n) + R_DIRTY), 0);
		s8((uint16_t)(REC(n) + R_MARK), 0);
		s8((uint16_t)(REC(n) + R_SAVED), 0);
	}
	for (uint8_t i = 0; i < 10; i++) s8((uint16_t)(BMP + i), 0xFF);
	recs_load();
}

/* F0:ABDD 주기마다 NV 쓰기 하나 */
static void nv_tick(void)
{
	if (g8(NV_OK) == 0) { recs_load(); return; }
	if (g8(REC_PEND) != 0 && g8(NV_EN) != 0) {
		s8(REC_PEND, 0);
		for (uint8_t n = 0; n < 12 && g8(REC_PEND) == 0; n++) {
			if (g8((uint16_t)(REC(n) + R_DIRTY)) == 0) continue;
			s8(REC_PEND, 1);
			if (nv_write(REC(n), dm(REC(n)), (uint16_t)(24u * n + nv_base() + NV_REC), 0x18) != 0) {
				s8((uint16_t)(REC(n) + R_DIRTY), 0);
				s8((uint16_t)(REC(n) + R_SAVED), 1);
			}
		}
		return;
	}
	if (g8(BMP_DIRTY) != 0) {
		if (nv_write(BMP, dm(BMP), (uint16_t)(nv_base() + NV_BMP), 10) != 0) s8(BMP_DIRTY, 0);
		return;
	}
	cycle_load();
}

/* ------------------------------------------------------------ 지우기 */

static void mark_all(uint8_t v)
{
	for (uint8_t n = 0; n < 12; n++) s8((uint16_t)(REC(n) + R_MARK), v);
}

/* F0:ADDB 한 행 지우기 */
void dem_clear_row(uint8_t row)
{
	if (g8(NV_OK) == 0) return;
	uint8_t k = rec_of(row);
	mark_all(1);
	if (k != 0xFF) {
		fill_rec(k);
		s8((uint16_t)(REC(k) + R_DIRTY), 1);
		s8((uint16_t)(REC(k) + R_MARK), 0);
		s8((uint16_t)(REC(k) + R_SAVED), 0);
		s8(REC_PEND, 1);
	}
	slot_drop(row);
	row_init(row);
	uint8_t b = bit_of(row);
	if (b != 0xFF) bmp_set(b);
	if (k != 0xFF) recs_fill_faults();
	mark_all(0);
}

/* F0:AEBB 마스크로 지우기 (X:D) */
void dem_clear_mask(uint32_t mask)
{
	uint8_t fl = 0;
	if (g8(NV_OK) == 0) return;
	mark_all(1);
	for (uint8_t n = 0; n < 12; n++) {
		uint8_t r = g8((uint16_t)(REC(n) + R_ROW));
		if (r == 0xFF) continue;
		uint32_t m = dem_row_mask(r);
		if ((m & mask) != m && (m & mask) != mask) continue;
		fill_rec(n);
		s8((uint16_t)(REC(n) + R_DIRTY), 1);
		s8((uint16_t)(REC(n) + R_MARK), 0);
		s8((uint16_t)(REC(n) + R_SAVED), 0);
		s8(REC_PEND, 1);
		fl = 1;
	}
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		if ((dem_row_mask(r) & mask) == 0) continue;
		uint8_t b = bit_of(r);
		slot_drop(r);
		row_init(r);
		if (b != 0xFF) bmp_set(b);
	}
	if (fl) recs_fill_faults();
	mark_all(0);
}

void dem_clear_all(void) { dem_clear_mask(0xFFFFFFFFu); }   /* F0:BFC6 */

/* ------------------------------------------------------------ F0:B263 표 검사 (계열 5 행이 가리키는 이벤트를 따라간다)
 * 원본은 다음 칸을 고를 때 목록의 행 대신 번호 i 의 계열을 보고, 묶음이 아닌 이벤트는 이벤트 대신 cur 로 9D3C 를 짚는다.
 * 그래서 늘 되돌아 나오고 BGND(B365)에 닿지 않는다. 그대로 둔다. */
static void table_check(void)
{
	uint8_t list[0x62], n, f, cur, ev, cnt, i, nxt = 0;
	uint16_t p;
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		n = 0;
		f = 0;
		if ((rb(DESC(r)) >> 4) == 5) { list[0] = r; n = 1; }
		while (n != 0) {
			cur = list[n - 1u];
			ev = rb((uint16_t)(ROW(cur) + 5u));
			if (rb((uint16_t)(0x9D3Cu + ev)) < 0xF5) {
				p = (uint16_t)(0x9D3Cu + cur);   /* 원본 B2AD: 이벤트가 아니라 cur 로 잡는다 */
				cnt = 1;
			} else {
				uint16_t g3 = (uint16_t)(3u * (uint8_t)(0xFFu - rb((uint16_t)(0x9D3Cu + ev))));
				p = rw((uint16_t)(0x9D1Eu + g3));
				cnt = rb((uint16_t)(0x9D20u + g3));
			}
			if (cnt == 0) {
				f = 1;
			} else {
				i = 0;
				if (f != 0) {
					i = 0;
					while (i < cnt && n < sizeof list && rb((uint16_t)(p + i)) != list[n]) i++;
					if (i < cnt) i++;
				}
				while (i < cnt && (rb(DESC(i)) >> 4) == 5) i++;
				if (i < cnt && (rb(DESC(i)) >> 4) == 5) { nxt = i; f = 0; }
				else f = 1;
			}
			if (f == 0) {
				uint8_t found = 0;
				for (uint8_t j = 0; j < n; j++)
					if (list[j] == nxt) { found = 1; spas_bgnd(0x7C3365u); }
				if (found) f = 1;
				else if (n < sizeof list) { list[n] = nxt; n++; f = 0; }
				else f = 1;   /* 원본은 스택을 넘는다 (닿지 않는다) */
			}
			if (f != 0) n--;
		}
	}
}

/* ------------------------------------------------------------ 바깥 함수 */

/* F0:BB30 */
void dem_init(void)
{
	table_check();
	s8(NV_OK, 0);
	s8(EN, 1);
	s8(NV_EN, 1);
	s16((uint16_t)(AMASK + 2u), 0xFFFF);
	s16(AMASK, 0xFFFF);
	for (uint8_t r = 0; r < DEM_ROWS; r++) row_init(r);
	recs_init();
	cycle_init();
	slots_init();
}

/* F0:BB92 */
void dem_periodic(void)
{
	nv_tick();
	if (g8(EN) == 0) return;
	for (uint8_t i = 0; i < 0x21; i++) {
		uint8_t r = rb((uint16_t)(0xA339u + i));
		if (!mask_on(r)) continue;
		const fam_fns *f = fam(r);
		if (f && f->per) f->per(ST(r), DESC(r), r);
		else fam_missing(rb(DESC(r)) >> 4, 2);
	}
}

/* F0:BC28 */
void dem_report(uint8_t ev, uint8_t status)
{
	uint16_t p;
	uint8_t n;
	uint8_t v = rb((uint16_t)(0x9D3Cu + ev));
	if (v < 0xF5) {
		p = (uint16_t)(0x9D3Cu + ev);
		n = 1;
	} else {
		uint16_t g3 = (uint16_t)(3u * (uint8_t)(0xFFu - v));
		p = rw((uint16_t)(0x9D1Eu + g3));
		n = rb((uint16_t)(0x9D20u + g3));
	}
	if (g8(EN) == 0) return;
	for (uint8_t i = 0; i < n; i++) {
		uint8_t r = rb((uint16_t)(p + i));
		if (!mask_on(r)) continue;
		const fam_fns *f = fam(r);
		if (f && f->rep) f->rep(ST(r), DESC(r), status, r);
		else fam_missing(rb(DESC(r)) >> 4, 3);
	}
}

/* F0:BCE2 (부르는 곳 없음) */
void dem_reset_event(uint8_t row)
{
	uint8_t old = g8(STB(row)), v;
	switch (dem_state(row)) {
	case 0: v = 0; break;
	case 1:
	case 2: v = 1; break;
	default: spas_bgnd(0x7C3D00u); v = 0; break;   /* 원본은 들어올 때의 A (B1A8 은 0–2 만 돌려준다) */
	}
	row_set(row, v);
	notify(row, old, g8(STB(row)));
	bset(STB(row), 0x20);
}

uint8_t dem_ff_saved(uint8_t row)   /* F0:BDBC */
{
	uint8_t k = rec_of(row);
	return k == 0xFF ? 0 : g8((uint16_t)(REC(k) + R_SAVED));
}

uint8_t dem_ff_cycle(uint8_t row)   /* F0:BDD8 */
{
	uint8_t k = rec_of(row);
	return k == 0xFF ? 0 : g8((uint16_t)(REC(k) + R_CYC));
}

static void ff_copy(uint8_t row, uint8_t off, uint8_t out[10])
{
	uint8_t k = rec_of(row);
	for (uint8_t i = 0; i < 10; i++) out[i] = k == 0xFF ? 0xFF : g8((uint16_t)(REC(k) + off + i));
}
void dem_ff_first(uint8_t row, uint8_t out[10]) { ff_copy(row, 0, out); }    /* F0:BDF2 */
void dem_ff_conf(uint8_t row, uint8_t out[10]) { ff_copy(row, 10, out); }    /* F0:BE39 */

uint8_t dem_ff_count(void)   /* F0:BE80 */
{
	uint8_t c = 0;
	for (uint8_t n = 0; n < 12; n++)
		if ((uint8_t)(g8((uint16_t)(REC(n) + R_ROW)) + 1u) != 0) c++;
	return c;
}

uint32_t dem_fault_mask(void)   /* F0:BEA1 */
{
	uint32_t m = 0;
	for (uint8_t r = 0; r < DEM_ROWS; r++)
		if (st_class(r) == 2 && (uint8_t)(bit_of(r) + 1u) != 0) m |= dem_row_mask(r);
	return m;
}

void dem_mask_set(uint32_t mask)   /* F0:BEE9 */
{
	s16((uint16_t)(AMASK + 2u), (uint16_t)(g16((uint16_t)(AMASK + 2u)) | (uint16_t)mask));
	s16(AMASK, (uint16_t)(g16(AMASK) | (uint16_t)(mask >> 16)));
}

void dem_mask_clear(uint32_t mask)   /* F0:BEFA */
{
	s16((uint16_t)(AMASK + 2u), (uint16_t)(g16((uint16_t)(AMASK + 2u)) & (uint16_t)~mask));
	s16(AMASK, (uint16_t)(g16(AMASK) & (uint16_t)~(mask >> 16)));
}

void dem_enable(void) { s8(EN, 1); }    /* F0:BF0F */
void dem_disable(void) { s8(EN, 0); }   /* F0:BF15 */

void dem_nv_on(void)   /* F0:BF19 */
{
	if (g8(NV_EN) != 0) return;
	s8(NV_EN, 1);
	for (uint8_t r = 0; r < DEM_ROWS; r++) row_init(r);
	recs_init();
}

void dem_nv_off(void) { s8(NV_EN, 0); }   /* F0:BF65 */

uint8_t dem_occurrence(uint8_t row)   /* F0:BF69 */
{
	uint8_t k = rec_of(row);
	if (k != 0xFF) return g8((uint16_t)(REC(k) + R_CNT));
	return st_class(row) != 0 && (uint8_t)(bit_of(row) + 1u) != 0 ? 1 : 0;
}

void dem_cycle(uint8_t cycle) { cycle_set(cycle); }   /* F0:BFA6 */

void dem_dtc(uint8_t row, uint8_t out[4])   /* F0:BFAB */
{
	for (uint8_t i = 0; i < 4; i++) out[i] = rb((uint16_t)(ROW(row) + 8u + i));
}

uint8_t dem_bfd5(void) { return g8(NV_OK); }   /* F0:BFD5 */
