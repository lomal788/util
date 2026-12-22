#include "diag_dtc.h"

#include "park_mem.h"

#include "can_net.h"
#include "dem.h"
#include "diag_mem.h"
#include "diag_svc.h"
#include "nv.h"
#include "pas.h"
#include "pas_mem.h"
#include "spas_ext.h"

/* ------------------------------------------------------------ DTC 상태 */

/* F6:9B5B: 1 고장, 4 이력(정지 화면 있음), 2 보류. 행 마스크 02000000 인 행은 진단에 안 보인다 */
static uint8_t row_class(uint8_t row)
{
	if (dem_row_mask(row) & 0x02000000u) return 0;
	if (dem_state(row) == 2) return 1;
	if (dem_ff_saved(row) != 0) return 4;
	return dem_bd72(row) != 0 ? 2 : 0;
}

/* F6:9B99: 같은 판단, 순위 3 고장, 2 이력, 1 보류 */
static uint8_t row_rank(uint8_t row)
{
	if (dem_row_mask(row) & 0x02000000u) return 0;
	if (dem_state(row) == 2) return 3;
	if (dem_ff_saved(row) != 0) return 2;
	return dem_bd72(row) != 0 ? 1 : 0;
}

/* F6:9CEF: DTC 두 바이트 → 행. 여러 행이면 순위가 높은 것, 같으면 확정 화면 차례 번호가 큰 것.
 * 원본은 지금까지의 번호를 아래 16비트만 기억하고 32비트와 견준다 */
static uint8_t find_row(uint8_t hi, uint8_t lo, uint8_t *out)
{
	uint8_t found = 0, d[4], ff[10];
	int16_t best = -1;
	uint16_t seq = 0;
	*out = 0;
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		dem_dtc(r, d);
		if (d[0] != hi || d[1] != lo) continue;
		int16_t rank = row_rank(r);
		dem_ff_conf(r, ff);
		uint32_t s = (uint32_t)ff[3] << 24 | (uint32_t)ff[4] << 16 | (uint32_t)ff[5] << 8 | ff[6];
		if (rank > best || (rank == best && s > seq) || !found) {
			found = 1;
			best = rank;
			seq = (uint16_t)s;
			*out = r;
		}
	}
	return found;
}

/* 상태 바이트 b5–b6: 고장 60, 보류 40, 이력 20 */
static uint8_t status_bits(uint8_t cls) { return cls == 1 ? 0x60 : cls == 2 ? 0x40 : cls == 4 ? 0x20 : 0; }
static uint8_t warn_bit(uint8_t row, uint8_t st) { return st == 0x60 && (dem_row_mask(row) & 0x1000u) ? 0x80 : 0; }

/* ------------------------------------------------------------ 처리기 */

void diag_h_14(uint16_t arg)
{
	if (m16((uint16_t)(arg + 2u)) != 2) {
		diag_nrc_set(0x79);
	} else {
		uint16_t g = m16(m16(arg));
		if (g == 0xFF00 || g == 0) {
			dem_clear_all();
			w16((uint16_t)(arg + 6u), 2);
			w8(m16((uint16_t)(arg + 4u)), m8(m16(arg)));
			w8((uint16_t)(m16((uint16_t)(arg + 4u)) + 1u), m8((uint16_t)(m16(arg) + 1u)));
		} else {
			diag_nrc_set(0x31);
		}
	}
	diag_respond();
}

void diag_h_17(uint16_t arg)
{
	uint8_t row = 0;
	if (m16((uint16_t)(arg + 2u)) != 2) { diag_nrc_set(0x79); diag_respond(); return; }
	w16((uint16_t)(arg + 6u), 1);
	uint8_t hi = m8(m16(arg)), lo = m8((uint16_t)(m16(arg) + 1u));
	if (find_row(hi, lo, &row) != 1) { diag_nrc_set(0x12); diag_respond(); return; }
	uint16_t rsp = m16((uint16_t)(arg + 4u));
	uint8_t cls = row_class(row);
	if (cls == 0) {
		w8(rsp, 0);
		w16((uint16_t)(arg + 6u), 1);
	} else {
		uint8_t d[4], ff[10];
		dem_dtc(row, d);
		w8((uint16_t)(rsp + 1u), d[0]);
		w8((uint16_t)(rsp + 2u), d[1]);
		uint8_t tested = dem_bd88(row) == 1 ? 0 : 0x10;
		uint8_t st = status_bits(cls);
		w8((uint16_t)(rsp + 3u), (uint8_t)(d[2] | st | tested | warn_bit(row, st)));
		dem_ff_first(row, ff);
		w8((uint16_t)(rsp + 4u), ff[1]);
		w8((uint16_t)(rsp + 5u), ff[0]);
		w8((uint16_t)(rsp + 6u), ff[2] & 0x0F);
		uint8_t age = dem_ff_cycle(row);
		w8((uint16_t)(rsp + 7u), st == 0x60 ? 0x1E : cyc_age(age));
		dem_ff_conf(row, ff);             /* 원본도 읽기만 하고 쓰지 않는다 */
		w16((uint16_t)(arg + 6u), (uint16_t)(m16((uint16_t)(arg + 6u)) + 7u));
		w8(rsp, 1);
	}
	diag_respond();
}

void diag_h_18(uint16_t arg)
{
	uint16_t req = m16(arg), rsp;
	uint8_t nrc = 0, sel = 0, count = 0, pos = 1;
	if (m16((uint16_t)(arg + 2u)) != 3) {
		nrc = 0x79;
	} else {
		uint16_t g = m16((uint16_t)(req + 1u));
		sel = m8(req);
		if (g != 0xFF00 && g != 0) nrc = 0x31;
		else if (sel != 0 && sel != 0x20 && sel != 0x40 && sel != 0x60) nrc = 0x12;
	}
	if (nrc) { diag_nrc_set(nrc); diag_respond(); return; }
	uint8_t mask = sel == 0 ? 7 : sel == 0x20 ? 4 : sel == 0x40 ? 2 : 1;
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		rsp = m16((uint16_t)(arg + 4u));
		uint8_t cls = row_class(r);
		if (cls & mask) {
			uint8_t d[4];
			count++;
			dem_dtc(r, d);
			w8((uint16_t)(rsp + pos), d[0]);
			w8((uint16_t)(rsp + pos + 1u), d[0] == 0xAA ? r : d[1]);   /* DTC AAxx: 행 번호를 낸다 */
			uint8_t tested = dem_bd88(r) == 1 ? 0 : 0x10;
			uint8_t st = status_bits(cls);
			w8((uint16_t)(rsp + pos + 2u), (uint8_t)(d[2] | st | tested | warn_bit(r, st)));
			pos = (uint8_t)(pos + 3u);        /* 원본도 8비트: 85개를 넘으면 되돌아온다 */
		}
		w8(rsp, count);
		w16((uint16_t)(arg + 6u), pos);
	}
	diag_respond();
}

/* ------------------------------------------------------------ 정지 화면 값 */

uint8_t ff_seq[4];

static uint32_t seq_get(void) { return (uint32_t)ff_seq[0] << 24 | (uint32_t)ff_seq[1] << 16 | (uint32_t)ff_seq[2] << 8 | ff_seq[3]; }
static void seq_set(uint32_t v) { for (int i = 0; i < 4; i++) ff_seq[i] = (uint8_t)(v >> (24 - 8 * i)); }

void ff_capture(uint8_t *dst)
{
	dst[0] = (uint8_t)can_a2c8();                              /* 차속 */
	dst[1] = (uint8_t)((uint16_t)(pwr_8156() * 0xC8u) / 0xFDu);
	uint8_t f = dst[2] & 0xF0;                                 /* 위 4비트는 그대로 둔다 */
	if (can_a2a6() == 1) f |= 4;
	if (kb(0x338A) == 1) f |= 8;
	if (pas_b1e5() == 1) f |= 2;                             /* F5:B1E5 */
	if (pb(0x2ABB) == 1) f |= 1;
	dst[2] = f;
	for (int i = 0; i < 4; i++) dst[3 + i] = ff_seq[i];
	seq_set(seq_get() + 1u);
}

void ff_seq_init(void)
{
	uint32_t max = 0;
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		uint8_t ff[10];
		if (dem_ff_saved(r) != 1) continue;
		dem_ff_conf(r, ff);
		uint32_t s = (uint32_t)ff[3] << 24 | (uint32_t)ff[4] << 16 | (uint32_t)ff[5] << 8 | ff[6];
		if (s > max) max = s;
	}
	seq_set(max + 1u);
}

/* ------------------------------------------------------------ 운전 주기 번호 */

uint8_t cyc_ram[2];
#define CYC_ST cyc_ram[0]    /* 0 켬(같은 주기), 1 새 주기, 2 끝, 3 NV 에 쓰기 */
#define CYC_N  cyc_ram[1]

void cyc_init(void) { CYC_N = 0xFF; CYC_ST = 0; }
void cyc_start(void) { CYC_ST = 1; }

uint8_t cyc_age(uint8_t c)
{
	return c > CYC_N ? (uint8_t)(c - CYC_N) : (uint8_t)(0xFFu - CYC_N + c);
}

void cyc_periodic(void)
{
	uint16_t a = (uint16_t)(nv_base() + 0x1FAu);
	if (CYC_N == 0xFF) {
		uint8_t v;
		if (nv_read(a, &v, 1)) CYC_N = v == 0xFF ? 0 : v;
		return;
	}
	switch (CYC_ST) {
	case 0:
		CYC_ST = 2;
		dem_cycle(CYC_N);
		return;
	case 1:
		if (dem_ff_count() != 0) {            /* 저장된 정지 화면이 있을 때만 번호를 올린다 (0–FE) */
			CYC_N = CYC_N < 0xFE ? (uint8_t)(CYC_N + 1u) : 0;
			CYC_ST = 3;
		}
		dem_cycle(CYC_N);
		return;
	case 3:
		if (nv_write(&CYC_N, a, 1)) CYC_ST = 2;
		return;
	default:
		return;
	}
}
