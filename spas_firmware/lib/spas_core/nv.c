/* 비휘발 저장 관리자 (원본 F6:B67C–BFF8)
 *
 * [2F0F]: 0 처음 → 1 읽기(B7C3) → 6 준비됨. 2 백업(B8A0) → 6, 3 페이지 지우기(B968) → 4 읽기 → 5 백업 되돌리기(B9C4) → 6.
 */
#include "nv.h"

#include <string.h>

#include "cfg.h"
#include "nv_mem.h"
#include "spas_ext.h"

#define BG(a) spas_bgnd(0x7D8000u | ((a) & 0x3FFFu))
#define IDLE() ((nvj_status() & 0x8000u) == 0)

uint16_t nv_base(void) { return n16(NV_BASEP); }

/* ------------------------------------------------------------ 표 검사 (F6:BA59–BC02, BD30) */

/* F6:BA59(고정 블록, 섹터 256), BAF0(페이지 블록, 레코드 8): 블록이 차지하는 끝을 단위로 올림 */
static uint16_t span_end(uint8_t b, uint16_t acc, uint16_t unit, uint16_t bg1, uint16_t bg2)
{
	uint16_t mask = (uint16_t)(unit - 1u), len = nt16(NVT_LEN, b);
	if (nt16(NVT_AD1, b) & mask) BG(bg1);
	uint16_t a = nt16(NVT_AD2, b);
	if (a != 0xFFFF) {
		if (a & mask) BG(bg2);
		if (a >= acc) acc = (uint16_t)((len + a + 2u + mask) & ~mask);
	}
	a = nt16(NVT_AD1, b);
	if (a >= acc) acc = (uint16_t)((len + a + 2u + mask) & ~mask);
	return acc;
}

/* F6:BB89: 앞 블록과 겹치지 않는지 */
static void check_prev(uint8_t b)
{
	uint8_t p = (uint8_t)(b - 1u);
	if (nt8(NVT_PAGED, p) == 0 && nt8(NVT_PAGED, b) != 0) {
		if (nt16(NVT_AD1, b) != 0) BG(0xBBE1);
		return;
	}
	uint16_t a = nt16(NVT_AD2, p);
	if (a == 0xFFFF) a = nt16(NVT_AD1, p);
	if ((uint16_t)(nt16(NVT_LEN, p) + a + 2u) > nt16(NVT_AD1, b)) BG(0xBBE1);
}

void nv_init(void)
{
	uint16_t max = 0, fixed = 0, paged = 0;
	nw8(NV_LOCK, 0);
	for (uint8_t b = 0; b < NV_BLOCKS; b++) {
		uint16_t len = nt16(NVT_LEN, b);
		if (len >= max) max = len;
		if (nt16(NVT_RAM, b) & 1) BG(0xBD55);
		if (len & 1) BG(0xBD5B);
		if (nt8(NVT_PAGED, b) == 0) fixed = span_end(b, fixed, 0x100, 0xBA65, 0xBA74);
		else paged = span_end(b, paged, 8, 0xBAFC, 0xBB0B);
		if (b != 0) check_prev(b);
		if (nt16(NVT_AD2, b) != 0xFFFF && (uint16_t)(len + nt16(NVT_AD1, b) + 2u) > nt16(NVT_AD2, b)) BG(0xBDAD);
	}
	if (fixed != 0x600) BG(0xBBEE);
	if (max != 0x448) BG(0xBBF7);
	if (paged != 0xBD8) BG(0xBC00);
	nw8(NV_ST, 0);
}

/* ------------------------------------------------------------ 읽기 상태 기계 (F6:B7C3) */

/* F6:B6AF: 못 읽은 블록이 "한 번도 안 쓴 것"인가. 2F0E = 1 두 사본 모두 빔, 2 하나라도 값이 있음.
 * 빔 = 고정 블록은 모두 FF, 페이지 블록은 모두 0(없는 레코드는 0 으로 채운다) */
void nv_fill_check(void)
{
	uint8_t e1 = 1, e2 = 1, b = n8(NV_CBLK);
	uint16_t words = (uint16_t)(nt16(NVT_LEN, b) >> 1);
	if (b >= NV_BLOCKS) { BG(0xB6C9); return; }
	nw8(NV_FILLED, 1);
	uint16_t empty = nt8(NVT_PAGED, b) == 0 ? 0xFFFF : 0;
	for (uint16_t i = 0; i < words; i++) {
		nv_cpu(C_FILL_W, 1);
		if (empty) nv_cpu(C_FILL_R, 1);
		if (ng16((uint16_t)(NV_BUF + 2u * i)) != empty) e1 = 0;
		if (ng16((uint16_t)(NV_BUF2 + 2u * i)) != empty) e2 = 0;
		if (!e1 || !e2) { nw8(NV_FILLED, 2); break; }
	}
}

/* F6:B732: 못 읽은 블록은 영상을 FF 로 채운다. 어느 쪽이든 영상을 쓰기 요청 → 사본 하나만 맞던 블록이 여기서 고쳐진다 */
static uint8_t load_store(uint8_t b)
{
	nv_cpu(C_STORE, 1);
	if (n8(NV_FILLED) == 1 || n8(NV_FILLED) == 2) {
		uint16_t words = (uint16_t)(nt16(NVT_LEN, b) >> 1);
		nv_cpu(C_STORE_W, words);
		for (uint16_t i = 0; i < words; i++) nw16((uint16_t)(nt16(NVT_RAM, b) + 2u * i), 0xFFFF);
	}
	if (nvj_req_write(b, 0) != 0) BG(0xB77E);
	return 5;
}

static uint8_t load_run(void)
{
	uint8_t done = 0, st = n8(NV_LD_ST);
	nv_cpu(C_LOAD, 1);
	switch (st) {
	case 0:
		nvj_init(1);
		nw8(NV_LD_ST, 1);
		break;
	case 1:                                       /* 마운트 끝 (F6:B7A5) */
		if ((nvj_status() & 0x1000u) == 0) {
			if (nvj_status() & 1u) BG(0xB7B9);
			nw8(NV_LD_ST, 2);
			nv_cpu(C_LOAD_MNT, 1);
		}
		break;
	case 2:
		nw8(NV_FILLED, 0);
		nv_cpu(C_LOAD_REQ, 1);
		if (nvj_req_read(n8(NV_LD_BLK), 0) != 0) BG(0xB80D);
		nw8(NV_LD_ST, 3);
		break;
	case 3:
		if (IDLE()) { nw8(NV_LD_ST, 4); nv_cpu(C_LOAD_GO, 1); }
		break;
	case 4:
		nw8(NV_LD_ST, load_store(n8(NV_LD_BLK)));
		break;
	case 5:
		if (IDLE()) { nw8(NV_LD_ST, 6); nv_cpu(C_LOAD_GO, 1); }
		break;
	case 6:
		nv_cpu(C_LOAD_REQ, 1);
		if (nvj_req_read(n8(NV_LD_BLK), 0) != 0) BG(0xB849);
		nw8(NV_LD_ST, 7);
		break;
	case 7:                                       /* F6:B783 */
		if (IDLE()) {
			nv_cpu(C_LOAD_GO, 1);
			nw8(NV_LD_BLK, (uint8_t)(n8(NV_LD_BLK) + 1u));
			nw8(NV_LD_ST, n8(NV_LD_BLK) < NV_BLOCKS ? 2 : 8);
		}
		break;
	case 8:
		nw8(NV_LD_ST, 0);
		nw8(NV_LD_BLK, 0);
		done = 1;
		break;
	default:
		BG(0xB7E3);
		break;
	}
	nvj_main(0);
	return done;
}

/* ------------------------------------------------------------ 백업 7E00 (F6:B8A0)·페이지 지우기 (B968)·되돌리기 (B9C4) */

#define BK_RAM 0x37ACu      /* 블록 4 영상 37AC–3933 */
#define BK_END 0x3934u

static uint8_t backup_run(void)
{
	uint8_t st = n8(NV_BK_ST);
	if (n16(NV_BK_SRC) == 0) nw16(NV_BK_SRC, BK_RAM);
	switch (st) {
	case 0:
		nw8(NV_BK_ST, 1);
		break;
	case 1:
		if (n8(NV_BK_SEC) == 0) nvf_erase(n16(NV_BK_DST));
		else if (n8(NV_BK_SEC) == 1) nvf_erase((uint16_t)(n16(NV_BK_DST) + 0x100u));
		else { BG(0xB8F3); break; }
		nw8(NV_BK_ST, 2);
		break;
	case 2:                                       /* F6:B875: 두 섹터를 차례로 */
		if (nvf_status(0) == 4) break;
		if (n8(NV_BK_SEC) == 0) { nw8(NV_BK_SEC, 1); nw8(NV_BK_ST, 1); }
		else if (n8(NV_BK_SEC) == 1) { nw8(NV_BK_SEC, 0); nw8(NV_BK_ST, 3); }
		else BG(0xB89A);
		break;
	case 3: {
		uint16_t src = n16(NV_BK_SRC), n = 4;
		if ((uint16_t)(src + 8u) >= BK_END) n = (uint16_t)((BK_END - src) / 2u);
		nvf_program(n16(NV_BK_DST), nv_mem(src), (uint8_t)n);
		(void)nvf_wait();                         /* 결과는 보지 않는다 */
		nw16(NV_BK_SRC, (uint16_t)(src + 2u * n));
		nw16(NV_BK_DST, (uint16_t)(n16(NV_BK_DST) + 2u * n));
		if (n16(NV_BK_SRC) >= BK_END) nw8(NV_BK_ST, 4);
		break;
	}
	case 4:
		nw16(NV_BK_DST, NV_BACKUP);
		nw16(NV_BK_SRC, 0);
		nw8(NV_BK_SEC, 0);
		nw8(NV_BK_ST, 0);
		return 1;
	default:
		BG(0xB8F3);
		break;
	}
	return 0;
}

static uint8_t erase_run(void)
{
	switch (n8(NV_ER_ST)) {
	case 0:
		(void)nvf_init();
		nw8(NV_ER_ST, 1);
		break;
	case 1:
		nvf_erase(n16(NV_ER_AD));
		nw16(NV_ER_AD, (uint16_t)(n16(NV_ER_AD) + 0x100u));
		nw8(NV_ER_ST, 2);
		break;
	case 2:
		if (nvf_status(0) == 4) break;
		nw8(NV_ER_ST, n16(NV_ER_AD) >= 0x2A00 ? 3 : 1);
		break;
	case 3:
		nw8(NV_ER_ST, 0);
		nw16(NV_ER_AD, NV_PG_BASE);
		return 1;
	default:
		BG(0xB97A);
		break;
	}
	return 0;
}

static uint8_t restore_run(void)
{
	uint8_t done = 0;
	nv_cpu(C_LOAD, 1);
	switch (n8(NV_RS_ST)) {
	case 0:
		nw8(NV_RS_ST, 1);
		break;
	case 1:
		nv_cpu(C_BACK_W, 0xC4);
		for (uint16_t i = 0; i < 0xC4; i++) nw16((uint16_t)(BK_RAM + 2u * i), nvf_word((uint16_t)(NV_BACKUP + 2u * i)));
		nw8(NV_RS_ST, 2);
		break;
	case 2:
		nv_cpu(C_STORE, 1);
		if (nvj_req_write(4, 0) != 0) BG(0xBA33);
		nw8(NV_RS_ST, 3);
		break;
	case 3:
		if (IDLE()) { nw8(NV_RS_ST, 4); nv_cpu(C_LOAD_GO, 1); }
		break;
	case 4:
		nw8(NV_RS_ST, 0);
		done = 1;
		break;
	default:
		BG(0xB9E8);
		break;
	}
	nvj_main(0);
	return done;
}

void nv_main(void)
{
	nv_clock_start();
	nv_cpu(C_ENTER, 1);
	switch (n8(NV_ST)) {
	case 0: nw8(NV_ST, 1); break;
	case 1: if (load_run()) nw8(NV_ST, 6); break;
	case 2: if (backup_run()) nw8(NV_ST, 6); break;
	case 3: if (erase_run()) nw8(NV_ST, 4); break;
	case 4: if (load_run()) nw8(NV_ST, 5); break;
	case 5: if (restore_run()) nw8(NV_ST, 6); break;
	case 6: nvj_main(0); break;
	default: BG(0xBDE2); break;
	}
}

/* ------------------------------------------------------------ 바깥에서 쓰는 함수 */

uint8_t nv_read(uint16_t src, uint8_t *dst, uint8_t len)
{
	if (n8(NV_ST) != 6) return 0;
	for (uint8_t i = 0; i < len; i++) {
		uint16_t a = (uint16_t)(src + i);
		/* 원본은 로컬 주소를 그대로 읽는다. NV 영상 밖으로 부르는 곳은 사양 묶음 레코드(FF:DC00)뿐이다 */
		dst[i] = a >= CFG_REC_ADDR && a < CFG_REC_ADDR + CFG_REC_SIZE ? cfg_rec[a - CFG_REC_ADDR] : n8(a);
	}
	return 1;
}

/* F6:B67C: a 나 b 가 [c, d] 안이거나, a–b 가 c–d 를 덮는다 */
static uint8_t overlap(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
	return (a >= c && a <= d) || (b >= c && b <= d) || (a < c && b > d);
}

/* F6:BC04: 쓸 범위가 걸친 블록 (first–last). 1 = 써도 됨 */
static uint8_t write_check(uint16_t dst, uint8_t len, uint8_t *first, uint8_t *last)
{
	uint8_t in = 0, end_in = 0, gap = 0, idle = 1;
	uint16_t end = (uint16_t)(dst + len);
	*first = *last = NV_BLOCKS;
	for (uint8_t b = 0; b < NV_BLOCKS; b++) {
		uint16_t lo = nt16(NVT_RAM, b), hi = (uint16_t)(lo + nt16(NVT_LEN, b));
		if (dst >= lo && dst < hi) in = 1;
		if (end > lo && end <= hi) end_in = 1;
		if (b != 0) {                             /* 블록 사이 빈 곳 (이 표에는 없다) */
			uint16_t pe = (uint16_t)(nt16(NVT_LEN, (uint8_t)(b - 1u)) + nt16(NVT_RAM, (uint8_t)(b - 1u)));
			if (pe < lo && overlap(pe, (uint16_t)(lo - 1u), dst, (uint16_t)(end - 1u))) gap = 1;
		}
	}
	for (uint8_t b = 0; b < NV_BLOCKS; b++) {
		uint16_t lo = nt16(NVT_RAM, b), hi = (uint16_t)(lo + nt16(NVT_LEN, b));
		if (!overlap(dst, (uint16_t)(end - 1u), lo, (uint16_t)(hi - 1u))) continue;
		if (nvj_busy(b) & 0x8000u) { idle = 0; break; }
		if (*first == NV_BLOCKS) *first = b;
		*last = b;
	}
	if (!in || !end_in || gap) BG(0xBCF1);
	if (len == 0) BG(0xBCF8);
	return n8(NV_ST) == 6 && in && end_in && !gap && idle && len != 0 && *first < NV_BLOCKS && *last < NV_BLOCKS;
}

uint8_t nv_write(const uint8_t *src, uint16_t dst, uint8_t len)
{
	uint8_t first, last, done = 0;
	if (n8(NV_LOCK) != 0) return 0;
	nw8(NV_LOCK, 1);
	if (write_check(dst, len, &first, &last)) {
		uint16_t left = len, to = dst;
		for (uint8_t b = first; b <= last; b++) {
			uint16_t n = left, lo = nt16(NVT_RAM, b), blen = nt16(NVT_LEN, b);
			if (dst < lo) { if (blen < n) n = blen; }
			else if (n > (uint16_t)(blen + lo - dst)) n = (uint16_t)(blen + lo - dst);
			if (nvj_req_write(b, 0) == 0) {
				done = 1;
				for (uint16_t i = 0; i < n; i++) nw8(to++, *src++);
			} else {
				BG(0xBF14);
			}
			left = (uint16_t)(left - n);
		}
	}
	nw8(NV_LOCK, 0);
	return done;
}

uint8_t nv_busy(void) { return !(n8(NV_ST) == 6 && IDLE()); }

uint8_t nv_block_state(uint8_t b)
{
	if (b >= NV_BLOCKS) BG(0xBF4F);
	if (n8(NV_ST) != 6) return 2;
	uint8_t f = (uint8_t)nvj_result(b);
	if (b >= NV_BLOCKS || nt8(NVT_CRC, b) == 0 || (f & 0x10)) return 0;
	if (nt16(NVT_AD2, b) != 0xFFFF && (f & 0x20)) return 0;
	return 1;
}

uint8_t nv_req_backup(void)
{
	if (n8(NV_ST) != 6) { BG(0xBF9B); return 0; }
	if (nv_busy()) return 0;
	nw8(NV_ST, 2);
	return 1;
}

uint8_t nv_not_ready(void) { return n8(NV_ST) != 6; }

uint8_t nv_req_format(void)
{
	if (n8(NV_ST) != 0) { BG(0xBFCE); return 0; }
	nw8(NV_ST, 3);
	return 1;
}
