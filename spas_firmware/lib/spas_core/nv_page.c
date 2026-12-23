/* D-Flash 페이지 레코드 (원본 F6:8982–922A, F8:B8F7–BFEB, F0:8000)
 *
 * 0600–29FF 를 256바이트 페이지 36개로 쓴다. 머리 6바이트 = 표시(F93F 쓰는 중, FFFF 빔), 지운 횟수, 차례 번호.
 * 레코드 칸 = 0606 + 256p + 10s: 번호 2 + 값 8. 값을 먼저, 번호를 나중에 쓴다. 같은 번호는 나중 칸이 맞다.
 */
#include <string.h>

#include "hal.h"
#include "nv_mem.h"
#include "spas_ext.h"

#define ACTIVE 0xF93Fu
#define EMPTY  0xFFFFu
#define BAD    0x5002u      /* 지워야 할 페이지 */
#define ERASED 0x5001u      /* 막 지운 페이지 */

uint8_t nvp_budget(uint16_t limit)
{
	/* 원본은 [2B98] = 1 이면 시간 대신 PIT 표시(0345 b0)를 본다. 1 로 부르는 곳은 없다(F5:8ADB 세 곳 모두 0) */
	if (n8(NV_MODE) == 1) return 0;
	nv_cpu(C_BUDGET, 1);
	if ((uint16_t)(nvf_now() - n16(NV_MT0)) >= limit) return 1;
	nv_cpu(C_ON, 1);
	return 0;
}

uint8_t nvp_next(uint8_t p) { p++; return p < NV_PAGES ? p : 0; }
uint8_t nvp_prev(uint8_t p) { return p == 0 ? (uint8_t)(NV_PAGES - 1u) : (uint8_t)(p - 1u); }

/* F6:89CC: 레코드 칸 주소 (번호 자리) */
static uint16_t slot_at(uint8_t p, uint8_t s)
{
	return (uint16_t)(0x0606u + ((uint16_t)p << 8) + 10u * s);
}

static uint16_t slot_addr(uint8_t p, uint8_t s)
{
	nv_cpu(C_SLOT, 1);
	return slot_at(p, s);
}

/* F6:89F1 */
static void slot_advance(void)
{
	nw8(NV_SLOT, (uint8_t)(n8(NV_SLOT) + 1u));
	if (n8(NV_SLOT) >= NV_SLOTS) {
		nw8(NV_PAGE, nvp_next(n8(NV_PAGE)));
		nw8(NV_SLOT, 0);
	}
}

uint16_t nvp_crc(uint16_t seed, uint16_t g, uint16_t len)
{
	const uint8_t *t1 = nv_crc_rom, *t2 = nv_crc_rom + 256;
	uint8_t hi = t1[seed & 0xFF], lo = t2[seed & 0xFF];
	uint8_t i = (uint8_t)(hi ^ (seed >> 8));
	hi = (uint8_t)(lo ^ t1[i]);
	lo = t2[i];
	nv_cpu(C_CRC, 1);
	nv_cpu(C_CRC_B, len);
	while (len--) {
		i = (uint8_t)(hi ^ ng8(g++));
		hi = (uint8_t)(lo ^ t1[i]);
		lo = t2[i];
	}
	return (uint16_t)(hi << 8 | lo);
}

void nvp_index_clear(void)
{
	for (uint16_t i = 0; i < NV_IDS; i++) { ngw8(NV_IDX(i), 0xFF); ngw8((uint16_t)(NV_IDX(i) + 1u), 0xFF); }
}

/* 레코드 하나 읽기. 0 이면 dst 에 8바이트. D 없음, E 번호가 범위 밖 */
uint8_t nvp_read(uint16_t id, uint8_t *dst, uint8_t *opg, uint8_t *oslot)
{
	uint8_t r = 0x0D;
	if (id >= NV_IDS) return 0x0E;
	nv_cpu(C_READ, 1);
	uint16_t a = 0;
	uint8_t pg = ng8(NV_IDX(id)), sl = ng8((uint16_t)(NV_IDX(id) + 1u));
	if (pg < NV_PAGES && sl < NV_SLOTS) {
		a = slot_addr(pg, sl);
		r = 0;
	} else if (!(pg == 0xFF && sl == 0)) {        /* FF 00 = 없다고 이미 확인함 */
		if (pg == 0xFF) nv_cpu(C_READ_SB, 1);
		pg = n8(NV_PAGE);
		sl = (uint8_t)(n8(NV_SLOT) + 1u);
		uint8_t n = (uint8_t)(pg - n8(NV_OLD) + 1u);
		if (pg < n8(NV_OLD)) n = (uint8_t)(n + NV_PAGES);
		while (n != 0 && r != 0) {
			while (sl != 0) {
				sl--;
				a = slot_addr(pg, sl);
				hal_nv_ecc_clear(HAL_NV_ECC_LOST);
				uint16_t w = nvf_word(a);
				if (!(hal_nv_ecc() & HAL_NV_ECC_LOST) && w == id) {
					ngw8(NV_IDX(id), pg);
					ngw8((uint16_t)(NV_IDX(id) + 1u), sl);
					r = 0;
					break;
				}
			}
			if (r == 0) break;
			pg = nvp_prev(pg);
			sl = NV_SLOTS;
			n--;
		}
	}
	if (r == 0) {
		nv_cpu(opg ? C_READ_POS : C_READ_VAL, 1);
		if (opg) { *opg = pg; *oslot = sl; }
		hal_nv_ecc_clear(HAL_NV_ECC_LOST | HAL_NV_ECC_CORRECTED);
		for (uint16_t i = 0; i < 4; i++) {
			uint16_t w = nvf_word((uint16_t)(a + 2u + 2u * i));
			dst[2 * i] = (uint8_t)(w >> 8);
			dst[2 * i + 1] = (uint8_t)w;
		}
	} else {
		ngw8(NV_IDX(id), 0xFF);
		ngw8((uint16_t)(NV_IDX(id) + 1u), 0);
	}
	return r;
}

/* F6:8C67(글로벌 원본), 8CD8(로컬 원본): 값 8바이트 → 번호 차례로 쓴다 */
static uint8_t rec_write(uint16_t id, const uint8_t *src, uint8_t pg, uint8_t sl)
{
	uint16_t a = (uint16_t)(slot_addr(pg, sl) + 2u);
	uint8_t idb[2] = { (uint8_t)(id >> 8), (uint8_t)id };
	nvf_program(a, src, 4);
	if (nvf_wait() != 0) return 0x0C;
	nv_cpu(C_REC_ID, 1);
	nvf_program((uint16_t)(a - 2u), idb, 1);
	uint8_t s = nvf_wait();
	ngw8(NV_IDX(id), s == 0 ? pg : 0xFF);
	ngw8((uint16_t)(NV_IDX(id) + 1u), s == 0 ? sl : 0xFF);
	return s;
}

/* F8:BED7: 페이지 머리 쓰기. RAM 표시가 F93F 면 차례 번호를 올려 표시부터, FFFF 면 지운 횟수만 */
static uint8_t head_write(uint8_t p, uint8_t with_count)
{
	uint16_t base = (uint16_t)(NV_PG_BASE + ((uint16_t)p << 8));
	uint16_t st = ng16(NV_PH(p, 0));
	if (st == ACTIVE) {
		uint8_t w[4];
		nv_cpu(C_HEAD_A, 1);
		if (n16(NV_F_SEQ) < 0x3FFE) nw16(NV_F_SEQ, (uint16_t)(n16(NV_F_SEQ) + 1u));
		ngw16(NV_PH(p, 4), n16(NV_F_SEQ));
		nvf_program(base, nv_gmem(NV_PH(p, 0)), 1);
		uint8_t s = nvf_wait();
		if (s != 0) return s;
		memcpy(w, nv_gmem(NV_PH(p, 2)), 4);
		if (with_count) nvf_program((uint16_t)(base + 2u), w, 2);
		else { nv_cpu(C_HEAD_A1, 1); nvf_program((uint16_t)(base + 4u), w + 2, 1); }
		return nvf_wait();
	}
	if (st == EMPTY) {
		ngw16(NV_PH(p, 4), 0xFFFF);
		nv_cpu(C_HEAD_E, 1);
		nvf_program((uint16_t)(base + 2u), nv_gmem(NV_PH(p, 2)), 1);
		return nvf_wait();
	}
	return 0x0F;
}

/* F6:898C: 지운 페이지([2E56])를 빈 페이지로 */
static uint8_t page_erased(void)
{
	uint8_t p = n8(NV_OLD);
	ngw16(NV_PH(p, 0), EMPTY);
	uint8_t s = head_write(p, 1);
	if (s != 0) ngw16(NV_PH(p, 0), BAD);
	nw8(NV_OLD, nvp_next(p));
	return s;
}

/* ------------------------------------------------------------ 마운트·형식화 (작업 1, 단계 1 12–17) */

/* F8:B8F7: 페이지 머리를 읽어 상태를 정한다 */
static uint16_t head_read(uint8_t p, uint16_t g)
{
	uint16_t a = (uint16_t)(NV_PG_BASE + ((uint16_t)p << 8));
	uint8_t bad[3];
	nv_cpu(C_HEAD_R, 1);
	for (uint16_t i = 0; i < 3; i++) {
		hal_nv_ecc_clear(HAL_NV_ECC_LOST);
		ngw16((uint16_t)(g + 2u * i), nvf_word((uint16_t)(a + 2u * i)));
		bad[i] = (hal_nv_ecc() & HAL_NV_ECC_LOST) != 0;
	}
	uint16_t st = BAD, mark = ng16(g);
	if (ng16(g) == ACTIVE) {
		if (ng16((uint16_t)(g + 4u)) > 0x3FFE || bad[2]) ngw16((uint16_t)(g + 4u), 0xFFFF);
		if (ng16((uint16_t)(g + 2u)) > 0xFFFE) ngw16((uint16_t)(g + 2u), 0);
		st = ACTIVE;
	} else if (ng16(g) == 0xFFFF && ng16((uint16_t)(g + 2u)) <= 0xFFFE && ng16((uint16_t)(g + 4u)) == 0xFFFF &&
	           !bad[0] && !bad[1] && !bad[2]) {
		st = EMPTY;
	}
	if (st == EMPTY) {                    /* 나머지도 비었는지 */
		hal_nv_ecc_clear(HAL_NV_ECC_LOST);
		for (uint16_t i = 3; i < 0x80; i++) {
			if (nvf_word((uint16_t)(a + 2u * i)) != 0xFFFF) { st = BAD; nv_cpu(C_HEAD_WB, 1); break; }
			nv_cpu(C_HEAD_W, 1);
		}
		if (hal_nv_ecc() & HAL_NV_ECC_LOST) st = BAD;
	}
	if (mark == EMPTY && st == BAD) nv_cpu(C_HEAD_FF, 1);
	ngw16(g, st);
	return st;
}

/* 형식화를 한 번 해 볼 수 있으면 그 단계로, 아니면 못 쓰는 상태로 끝낸다 */
static uint8_t try_format(uint8_t clear_page)
{
	if (n8(NV_FMT_OK) != 0 && n8(NV_FMTED) == 0) {
		nw8(NV_FMTED, 1);
		if (clear_page) nw8(NV_F_PG, 0);
		nset(NV_STAT2, 8);
		return 0x16;
	}
	nset(NV_STAT2, 2);
	nw8(NV_FERR, 0x18);
	return 0x18;
}

static uint8_t mount_heads(void)          /* F8:BAC9 */
{
	uint8_t bad = 0, act = 0;
	nw8(NV_F_ONE, 0);
	nw16(NV_F_SEQ, 0);
	nw8(NV_F_PG, 0);
	for (uint8_t p = 0; p < NV_PAGES; p++) {
		uint16_t st = head_read(p, NV_PH(p, 0));
		if (st == ACTIVE) {
			act++;
			nv_cpu(C_HEAD_ACT, 1);
			uint16_t q = ng16(NV_PH(p, 4));
			if (q > n16(NV_F_SEQ) && q <= 0x3FFE) { nw16(NV_F_SEQ, q); nv_cpu(C_HEAD_SEQ, 1); }
		} else if (st != EMPTY) {
			bad++;
		} else {
			nv_cpu(C_HEAD_EMP, 1);
		}
	}
	if (bad == 0) return 0x12;
	if (act >= NV_ACTIVE) return 0x14;
	return try_format(0);
}

static void find_write_slot(void)         /* F8:BA27: 마지막으로 쓴 칸 다음 */
{
	uint8_t found = 0, n = 0;
	nv_cpu(C_FIND, 1);
	nw8(NV_PAGE, nvp_prev(n8(NV_OLD)));
	nw8(NV_SLOT, 0x18);
	uint8_t pg = nvp_prev(n8(NV_FREE));
	do {
		uint8_t sl = NV_SLOTS;
		while (sl != 0 && !found) {
			sl--;
			uint16_t a = slot_addr(pg, sl);
			hal_nv_ecc_clear(HAL_NV_ECC_LOST);
			for (uint16_t i = 0; i < 5; i++) {
				if (nvf_word((uint16_t)(a + 2u * i)) != 0xFFFF) { found = 1; break; }
				nv_cpu(C_FIND_W, 1);
			}
			if (hal_nv_ecc() & HAL_NV_ECC_LOST) found = 1;
		}
		if (found) { nw8(NV_PAGE, pg); nw8(NV_SLOT, sl); break; }
		nv_cpu(C_FIND_PG, 1);
		pg = nvp_prev(pg);
		n++;
	} while (n < NV_ACTIVE);
	slot_advance();
}

static uint8_t mount_ring(void)           /* F8:BB5B: 쓰는 페이지 줄의 처음(2E56)과 끝(2E55) */
{
	uint8_t next = 0x18, edges = 0, act = 0;
	nw8(NV_FERR, 0);
	nw8(NV_OLD, NV_PAGES);
	nw8(NV_FREE, NV_PAGES);
	nv_cpu(C_RING, 1);
	uint16_t prev = ng16(NV_PH(NV_PAGES - 1u, 0));
	for (uint8_t p = 0; p < NV_PAGES; p++) {
		if (ng16(NV_PH(p, 0)) == ACTIVE) {
			act++;
			if (prev != ACTIVE) { edges++; nw8(NV_OLD, p); prev = ACTIVE; }
		} else if (prev == ACTIVE) {
			edges++;
			nw8(NV_FREE, p);
			prev = EMPTY;
		}
	}
	if (edges != 2) nw8(NV_FERR, 0x12);
	else if (n8(NV_OLD) >= NV_PAGES || n8(NV_FREE) >= NV_PAGES || act < NV_ACTIVE || act > NV_ACTIVE + 1u) nw8(NV_FERR, 0x13);
	if (n8(NV_FERR) == 0) {
		if (act == NV_ACTIVE + 1u) {      /* 페이지 옮기기 도중에 꺼졌다: 한쪽을 지운다 */
			if (n8(NV_F_ONE) == 0) {
				uint8_t p = nvp_prev(n8(NV_FREE));
				if (ng16(NV_PH(p, 4)) <= 0x3FFE) p = n8(NV_OLD);
				ngw16(NV_PH(p, 0), BAD);
				nw8(NV_F_PG, 0);
				next = 0x14;
				nw8(NV_F_ONE, 1);
			} else {
				nw8(NV_FERR, 0x15);
			}
		} else {
			find_write_slot();
			next = 0x13;
		}
	}
	if (n8(NV_FERR) != 0) next = try_format(1);
	return next;
}

static uint8_t mount_index(void)          /* F8:BC67: 레코드 위치 표. 새 칸부터 거꾸로, 처음 나온 것이 맞다 */
{
	uint8_t pg = n8(NV_PAGE), sl = (uint8_t)(n8(NV_SLOT) + 1u);
	uint8_t n = (uint8_t)(pg - n8(NV_OLD) + 1u);
	if (pg < n8(NV_OLD)) n = (uint8_t)(n + NV_PAGES);
	while (n != 0) {
		while (sl != 0) {
			sl--;
			hal_nv_ecc_clear(HAL_NV_ECC_LOST);
			uint16_t id = nvf_word(slot_addr(pg, sl));
			if (id < NV_IDS) nv_cpu(ng8(NV_IDX(id)) == 0xFF ? C_IDX_NEW : C_IDX_OLD, 1);
			if (!(hal_nv_ecc() & HAL_NV_ECC_LOST) && id < NV_IDS && ng8(NV_IDX(id)) == 0xFF) {
				ngw8(NV_IDX(id), pg);
				ngw8((uint16_t)(NV_IDX(id) + 1u), sl);
			}
		}
		pg = nvp_prev(pg);
		sl = NV_SLOTS;
		n--;
	}
	for (uint16_t i = 0; i < NV_IDS; i++)
		if (ng8(NV_IDX(i)) == 0xFF) { ngw8((uint16_t)(NV_IDX(i) + 1u), 0); nv_cpu(C_IDX_NONE, 1); }
	nclr(NV_STAT2, 1);
	return 0x18;
}

static uint8_t erase_bad(void)            /* F8:BD0C: 5002 페이지를 하나씩 지운다 */
{
	if (n8(NV_F_PG) != 0) {
		uint8_t s = nvf_status(0);
		if (s == 4) return 0x14;
		if (s == 0) ngw16(NV_PH(n8(NV_F_PG) - 1u, 0), ERASED);
	}
	uint8_t first = n8(NV_F_PG) == 0;
	while (n8(NV_F_PG) < NV_PAGES && ng16(NV_PH(n8(NV_F_PG), 0)) != BAD) { nw8(NV_F_PG, (uint8_t)(n8(NV_F_PG) + 1u)); nv_cpu(C_BAD_SKIP, 1); }
	uint8_t p = n8(NV_F_PG);
	if (p >= NV_PAGES) {
		if (first) return 0x12;
		nw8(NV_F_PG, 0);
		return 0x15;
	}
	if (!first) nv_cpu(C_BAD_ER, 1);
	nvf_erase((uint16_t)(NV_PG_BASE + ((uint16_t)p << 8)));
	nw8(NV_F_PG, (uint8_t)(p + 1u));
	return 0x14;
}

static uint8_t head_erased(void)          /* F8:BD97: 지운 페이지 머리 쓰기 */
{
	do {
		uint8_t p = n8(NV_F_PG);
		if (ng16(NV_PH(p, 0)) == ERASED) {
			ngw16(NV_PH(p, 0), EMPTY);
			ngw16(NV_PH(p, 2), 0);
			if (head_write(p, 1) != 0) ngw16(NV_PH(p, 0), BAD);
		} else nv_cpu(C_ER_SKIP, 1);
		nw8(NV_F_PG, (uint8_t)(n8(NV_F_PG) + 1u));
	} while (!nvp_budget(2) && n8(NV_F_PG) < NV_PAGES);
	return n8(NV_F_PG) >= NV_PAGES ? 0x12 : 0x15;
}

static uint8_t format_erase(void)         /* F8:BDFF */
{
	uint8_t p = n8(NV_F_PG);
	if (p != 0) {
		uint8_t s = nvf_status(0);
		if (s == 4) return 0x16;
		if (s != 0) { nw8(NV_FERR, 0x0A); return 0x18; }
		if (p >= NV_PAGES) { nw8(NV_F_PG, 0); return 0x17; }
	}
	nvf_erase((uint16_t)(NV_PG_BASE + ((uint16_t)p << 8)));
	nw8(NV_F_PG, (uint8_t)(p + 1u));
	return 0x16;
}

static uint8_t format_heads(void)         /* F8:BE46: 앞 22 페이지는 쓰는 중, 나머지는 빔 */
{
	uint8_t s;
	do {
		uint8_t p = n8(NV_F_PG);
		ngw16(NV_PH(p, 0), p < NV_ACTIVE ? ACTIVE : EMPTY);
		ngw16(NV_PH(p, 2), 0);
		s = head_write(p, 1);
		nw8(NV_F_PG, (uint8_t)(n8(NV_F_PG) + 1u));
	} while (!nvp_budget(2) && n8(NV_F_PG) < NV_PAGES && s == 0);
	if (s != 0) { nw8(NV_FERR, 0x0B); return 0x18; }
	return n8(NV_F_PG) >= NV_PAGES ? 0x12 : 0x17;
}

void nvp_mount_step(void)
{
	uint8_t next;
	if (n8(NV_STEP) != 1) nv_cpu(C_MOUNT_N, 1);
	switch (n8(NV_STEP)) {
	case 0x01: next = mount_heads(); break;
	case 0x12: next = mount_ring(); break;
	case 0x13: next = mount_index(); break;
	case 0x14: next = erase_bad(); break;
	case 0x15: next = head_erased(); break;
	case 0x16: next = format_erase(); break;
	case 0x17: next = format_heads(); break;
	default: return;
	}
	nw8(NV_STEP, next);
}

/* ------------------------------------------------------------ 레코드 블록 쓰기·페이지 옮기기 (F6:8D48) */

/* 사본 하나의 레코드 범위: [2E4D] 수, [2E51] 첫 번호, [2E4F] 버퍼 자리(워드), [2E4A] CRC 가 든 마지막 번호 */
static void side_range(uint8_t b, uint16_t ad)
{
	uint16_t part = n16(NV_JB(b, 12));
	if (n8(NV_STEP) != 1) nv_cpu(C_WR_SIDE2, 1);
	if (part != 0) {
		nw16(NV_W_CNT, (uint16_t)((uint16_t)(part + 7u) >> 3));
		nw16(NV_W_ID, (uint16_t)((uint16_t)(n16(NV_JB(b, 10)) + ad) >> 3));
		nw16(NV_W_POS, (uint16_t)((n16(NV_W_ID) - (ad >> 3)) << 2));
	} else {
		nw16(NV_W_CNT, (uint16_t)((uint16_t)(nt16(NVT_LEN, b) + 9u) >> 3));
		nw16(NV_W_ID, (uint16_t)(ad >> 3));
		nw16(NV_W_POS, 0);
	}
	nw16(NV_W_END, (uint16_t)((uint16_t)(nt16(NVT_LEN, b) + ad + 1u) >> 3));
}

/* 단계 1: 영상을 버퍼로 옮기고 CRC 를 붙이고 8바이트 끝까지 FF */
static void write_start(uint8_t b)
{
	uint16_t len = nt16(NVT_LEN, b), w = (uint16_t)((len >> 1) + 1u);
	nw16(NV_W_RES, NV_JB(b, 1));
	uint16_t src = n16(NV_JB(b, 6));
	nv_cpu(C_WR_START, 1);
	nv_cpu(C_GCOPY, (uint16_t)(w - 1u));
	for (uint16_t i = 0; i < w - 1u; i++) ngw16((uint16_t)(NV_BUF + 2u * i), ng16((uint16_t)(src + 2u * i)));
	uint16_t crc = nt8(NVT_CRC, b) == 1 ? nvp_crc(2, NV_BUF, len) : 0xFFFF;
	ngw16((uint16_t)(NV_BUF - 2u + 2u * w), crc);
	uint16_t pad = (uint16_t)(3u - ((w - 1u) & 3u));
	for (uint16_t i = 0; i < pad; i++) ngw16((uint16_t)(NV_BUF + 2u * (w + i)), 0xFFFF);
	nw8(NV_W_FLG, 0x80);
	nw8(NV_W_MASK, 1);
	side_range(b, nt16(NVT_AD1, b));
	nw8(NV_W_NEWP, 0);
	nw8(NV_W_SIDE, 0x0E);
	nw8(NV_STEP, 0x0E);
}

/* 단계 0E·0F: 달라진 레코드만 새 칸에 쓴다. 다음 단계를 돌려준다 */
static uint8_t write_records(uint8_t b, uint8_t step, uint8_t *err)
{
	nv_cpu(C_WR_STEP, 1);
	*err = nvf_status(0);
	if (*err != 0) return step;
	if (n8(NV_W_NEWP) == 1) {                    /* 앞 단계 0D 가 지운 페이지 */
		nw8(NV_W_NEWP, 0);
		*err = page_erased();
	}
	while (!nvp_budget(2) && n16(NV_W_CNT) != 0 && *err == 0) {
		uint8_t old[8], diff = 1;
		uint16_t id = n16(NV_W_ID), pos = n16(NV_W_POS);
		const uint8_t *now = nv_gmem((uint16_t)(NV_BUF + 2u * pos));
		if (nvp_read(id, old, 0, 0) == 0 && (hal_nv_ecc() & (HAL_NV_ECC_LOST | HAL_NV_ECC_CORRECTED)) == 0) {
			uint8_t i = 0;
			while (i < 4 && memcmp(now + 2 * i, old + 2 * i, 2) == 0) i++;
			diff = i < 4;
			nv_cpu(C_WR_CMP, 1);
			nv_cpu(C_WR_EQ, i);
		}
		if (diff) {
			uint8_t pg = n8(NV_PAGE);
			if (ng16(NV_PH(pg, 0)) != ACTIVE) {      /* 페이지가 찼다: 가장 오래된 페이지를 비우러 간다 */
				nv_cpu(C_MV_NEW, 1);
				nw8(NV_W_SLOT, 0);
				return 0x0D;
			}
			*err = rec_write(id, now, pg, n8(NV_SLOT));
			slot_advance();
		}
		nw16(NV_W_CNT, (uint16_t)(n16(NV_W_CNT) - 1u));
		nw16(NV_W_POS, (uint16_t)(n16(NV_W_POS) + 4u));
		if (n16(NV_W_CNT) == 0 && n16(NV_JB(b, 12)) != 0 && n16(NV_W_ID) < n16(NV_W_END)) {
			if (nt8(NVT_CRC, b) == 1) {              /* 일부만 쓴 뒤 CRC 레코드 */
				uint16_t ad = n8(NV_STEP) == 0x0E ? nt16(NVT_AD1, b) : nt16(NVT_AD2, b);
				nv_cpu(C_WR_CRC, 1);
				nw16(NV_W_CNT, 1);
				nw16(NV_W_ID, n16(NV_W_END));
				nw16(NV_W_POS, (uint16_t)((n16(NV_W_ID) - (ad >> 3)) << 2));
			}
		} else {
			nw16(NV_W_ID, (uint16_t)(n16(NV_W_ID) + 1u));
		}
	}
	if (*err != 0 || n16(NV_W_CNT) != 0) return step;
	nset(NV_W_FLG, n8(NV_W_MASK));
	if (n8(NV_STEP) == 0x0E && nt16(NVT_AD2, b) != 0xFFFF) {
		side_range(b, nt16(NVT_AD2, b));
		nset(NV_W_MASK, 2);
		nw8(NV_W_SIDE, 0x0F);
		return 0x0F;
	}
	nset(NV_W_FLG, n8(NV_W_MASK));
	nw8(NV_JB(b, 3), n8(NV_W_FLG));
	nw8(n16(NV_W_RES), 0);
	return 0x18;
}

/* 단계 0D: 가장 오래된 페이지에서 아직 맞는 레코드를 새 칸으로 옮기고 지운다 */
static uint8_t page_move(uint8_t step, uint8_t *err)
{
	*err = 0;
	nv_cpu(C_MV_IN, 1);
	while (!nvp_budget(2) && n8(NV_W_SLOT) < NV_SLOTS && *err == 0) {
		uint8_t v[8], pg = 0, sl = 0;
		hal_nv_ecc_clear(HAL_NV_ECC_LOST);
		nv_cpu(C_MV_SLOT, 1);
		uint16_t id = nvf_word(slot_at(n8(NV_OLD), n8(NV_W_SLOT)));
		if (id < NV_IDS) nv_cpu(C_MV_ID, 1);
		if (!(hal_nv_ecc() & HAL_NV_ECC_LOST) && id < NV_IDS && nvp_read(id, v, &pg, &sl) == 0 &&
		    pg == n8(NV_OLD) && sl == n8(NV_W_SLOT)) {
			*err = rec_write(id, v, n8(NV_PAGE), n8(NV_SLOT));
			slot_advance();
		}
		nw8(NV_W_SLOT, (uint8_t)(n8(NV_W_SLOT) + 1u));
	}
	if (*err == 0 && n8(NV_W_SLOT) >= NV_SLOTS) {
		uint8_t p = n8(NV_FREE);
		ngw16(NV_PH(p, 0), ACTIVE);
		*err = head_write(p, 0);
		if (*err != 0) ngw16(NV_PH(p, 0), BAD);
		nw8(NV_FREE, nvp_next(n8(NV_FREE)));
		if (*err == 0) {
			p = n8(NV_OLD);
			nvf_erase((uint16_t)(NV_PG_BASE + ((uint16_t)p << 8)));
			if (ng16(NV_PH(p, 2)) < 0xFFFE) ngw16(NV_PH(p, 2), (uint16_t)(ng16(NV_PH(p, 2)) + 1u));
			nw8(NV_W_NEWP, 1);
			step = n8(NV_W_SIDE);
		}
	}
	return step;
}

void nvp_write_step(void)
{
	uint8_t b = n8(NV_CBLK), step = n8(NV_STEP), err = 0;
	switch (step) {
	case 0x01:
		write_start(b);
		step = 0x0E;
		/* fallthrough */
	case 0x0E:
	case 0x0F:
		step = write_records(b, step, &err);
		break;
	case 0x0D:
		step = page_move(step, &err);
		break;
	case 0x10:                                    /* 페이지 옮기기만 (F5:8BB1 이 연다, 블록 6) */
		nw8(NV_W_NEWP, 0);
		nw16(NV_W_RES, NV_PERR);
		/* fallthrough */
	case 0x11:
		nv_cpu(C_PG_STEP, 1);
		if (n8(NV_W_NEWP) == 0) {
			nw8(NV_W_SLOT, 0);
			nw8(NV_W_SIDE, 0x11);
			step = 0x0D;
		} else if (nvf_status(0) == 0) {
			nw8(NV_W_NEWP, 0);
			nw8(n16(NV_W_RES), page_erased());
			step = 0x18;
		}
		nw8(NV_STEP, step);
		return;
	default:
		return;
	}
	if (err != 0 && err != 4) {                   /* 오류: 재시도 없이 이 작업을 끝낸다 */
		nw8(NV_JB(b, 3), n8(NV_W_FLG));
		nw8(n16(NV_W_RES), err);
		step = 0x18;
	}
	nw8(NV_STEP, step);
}
