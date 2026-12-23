/* NV 작업 관리자 (원본 F5:8465–8F2B, F9:97E3)
 *
 * 블록마다 요청 하나(2 읽기, 3 모두 읽기, 4 쓰기)를 두고 한 번에 하나씩 조금씩 처리한다. 한 번 부르면 약 1 ms 까지 돈다.
 * 요청 1 = 마운트(처음 한 번), 5 = 쉬는 동안의 페이지 옮기기. 단계 [2BF7] = 18 이 끝이다.
 */
#include <string.h>

#include "nv_mem.h"

#include "hal.h"
#include "spas_ext.h"

uint8_t nv_img[NV_IMG_HI - NV_IMG_LO];
uint8_t nv_job[NV_JOB_HI - NV_JOB_LO];
uint8_t nv_pgw[NV_PGW_HI - NV_PGW_LO];
/* 원본 .data 처음 값 (에뮬레이터에서 F9:8F0F 에 들어갈 때의 RAM) */
uint8_t nv_mgr[NV_MGR_HI - NV_MGR_LO] = { 0x37, 0x34, 0, 0, 0, 0, 0, 0, 0x7E, 0x00, 0, 0x06, 0x00, 0 };
uint8_t nv_scan[1] = { 6 };
uint8_t nv_tmr[4];
uint8_t nv_sta[3];
uint8_t nv_fmt[4];
uint8_t nv_raw[8];
uint8_t nv_g[NV_G_HI - NV_G_LO];

uint8_t *nv_mem(uint16_t a)
{
	static uint8_t none;
	if (a >= NV_IMG_LO && a < NV_IMG_HI) return &nv_img[a - NV_IMG_LO];
	if (a >= NV_JOB_LO && a < NV_JOB_HI) return &nv_job[a - NV_JOB_LO];
	if (a >= NV_PGW_LO && a < NV_PGW_HI) return &nv_pgw[a - NV_PGW_LO];
	if (a >= NV_MGR_LO && a < NV_MGR_HI) return &nv_mgr[a - NV_MGR_LO];
	if (a >= NV_T0 && a < NV_T0 + 4u) return &nv_tmr[a - NV_T0];
	if (a >= NV_FILLED && a < NV_FILLED + 3u) return &nv_sta[a - NV_FILLED];
	if (a >= NV_F_ONE && a < NV_F_ONE + 4u) return &nv_fmt[a - NV_F_ONE];
	if (a >= NV_R_MASK && a < NV_R_MASK + 8u) return &nv_raw[a - NV_R_MASK];
	if (a == NV_SCAN) return nv_scan;
	spas_bgnd(0xD1A60000u | a);     /* 옮긴 코드의 잘못 (원본에는 없는 표시) */
	return &none;
}

uint8_t *nv_gmem(uint16_t a)
{
	if (a >= NV_G_LO && a < NV_G_HI) return &nv_g[a - NV_G_LO];
	return nv_mem((uint16_t)(a - 0xC000u));     /* 로컬 1000–3FFF = 글로벌 0F:D000–FFFF */
}

/* ------------------------------------------------------------ 상태 */

uint16_t nvj_status(void)
{
	uint16_t v = (uint16_t)(n16(NV_STAT) & 0x7FFFu);
	uint8_t busy = n8(NV_COP) != 0;
	for (uint8_t b = 0; b < NV_BLOCKS && !busy; b++) busy = n8(NV_JB(b, 0)) != 0;
	return busy ? (uint16_t)(v | 0x8000u) : v;
}

uint16_t nvj_result(uint8_t b)
{
	if (b >= NV_BLOCKS) return 0;
	return (uint16_t)(n8(NV_JB(b, 3)) << 8 | n8(NV_JB(b, 2)));
}

/* 8000 요청 있음, 4000 아직 값을 읽지 않음(지금 바꿔도 됨) */
uint16_t nvj_busy(uint8_t b)
{
	uint8_t op = n8(NV_COP);
	if (b >= NV_BLOCKS) return 0;
	if (n8(NV_CBLK) == b && op != 0) {
		if (op == 2 || op == 3 || (op == 4 && n8(NV_STEP) <= 1)) return 0xC000;
		return 0x8000;
	}
	return n8(NV_JB(b, 0)) != 0 ? 0xC000 : 0;
}

/* F5:8479: 요청을 받을 수 있나. 0 됨, 1 페이지를 못 씀, 2 번호 틀림, 4 바쁨 */
static uint8_t req_check(uint8_t b)
{
	if (b >= NV_BLOCKS) return 2;
	uint16_t s = n16(NV_STAT);
	if (s & 0x3000u) return 4;
	if ((s & 3u) && nt8(NVT_PAGED, b) != 0) return 1;
	return n8(NV_JB(b, 0)) != 0 ? 4 : 0;
}

/* ------------------------------------------------------------ 요청 */

uint8_t nvj_req_read(uint8_t b, uint16_t ram)
{
	uint8_t e = req_check(b);
	if (e != 0) return e;
	if (ram == 0) {
		if (nt16(NVT_RAM, b) == 0) return 6;
		ram = nt16(NVT_RAM, b);
	}
	nw16(NV_JB(b, 4), ram);
	nw16(NV_JB(b, 1), 0);
	nw8(NV_JB(b, 0), 2);
	return 0;
}

/* 모두 읽기에서 b 부터 읽을 수 있는 다음 블록 (없으면 6) */
static uint8_t next_block(uint8_t b)
{
	while (b < NV_BLOCKS && (nt16(NVT_RAM, b) == 0 || ((n8(NV_STAT2) & 3) != 0 && nt8(NVT_PAGED, b) != 0))) b++;
	return b;
}

uint8_t nvj_req_read_all(void)
{
	if (n8(NV_COP) != 0) return 4;
	uint8_t b = next_block(0);
	if (b >= NV_BLOCKS) return 6;
	uint8_t e = req_check(b);
	if (e != 0) return e;
	nw16(NV_JB(b, 1), 0);
	nw16(NV_JB(b, 4), nt16(NVT_RAM, b));
	nw8(NV_JB(b, 0), 3);
	nset(NV_STAT, 0x20);
	return 0;
}

/* FD:504C 의 결과 모양: 글로벌 0F:(C000 + 주소) 를 {낮은 16비트, 페이지, 0} 으로. NV 영상(2000–3FFF)만 온다 */
static void set_src(uint8_t b, uint16_t src)
{
	nw16(NV_JB(b, 6), (uint16_t)(src | 0xC000u));
	nw16(NV_JB(b, 8), 0x0F00);
}

uint8_t nvj_req_write(uint8_t b, uint16_t src)
{
	uint8_t e = req_check(b);
	if (e != 0) return e;
	if (nt8(NVT_RO, b) != 0) return 3;
	if (src == 0) {
		if (nt16(NVT_RAM, b) == 0) return 5;
		src = nt16(NVT_RAM, b);
	}
	nw16(NV_JB(b, 12), 0);
	set_src(b, src);
	nw8(NV_JB(b, 1), 0);
	nw8(NV_JB(b, 3), 0);
	nw8(NV_JB(b, 0), 4);
	return 0;
}

uint8_t nvj_req_write_part(uint8_t b, uint16_t src, uint16_t off, uint16_t len)
{
	uint8_t e = req_check(b);
	if (e != 0) return e;
	if (nt8(NVT_RO, b) != 0) return 3;
	if (src == 0) {
		if (nt16(NVT_RAM, b) == 0) return 5;
		src = nt16(NVT_RAM, b);
	}
	uint16_t o = 0, n = 0;
	if (nt8(NVT_PAGED, b) != 0 && !(n8(NV_JB(b, 3)) & 0x40)) {   /* 고정 블록이나 읽지 못한 블록은 모두 쓴다 */
		if (nt16(NVT_LEN, b) <= off) return 0x16;
		if ((uint16_t)(off + len) > nt16(NVT_LEN, b)) return 0x17;
		o = off & 0xFFF8u;
		n = (uint16_t)(off - o + len);
	}
	set_src(b, src);
	nw16(NV_JB(b, 12), n);
	nw16(NV_JB(b, 10), o);
	nw8(NV_JB(b, 1), 0);
	nw8(NV_JB(b, 3), 0);
	nw8(NV_JB(b, 0), 4);
	return 0;
}

/* ------------------------------------------------------------ 읽기 (F5:84F9) */

static void load_copy(uint16_t ad, uint16_t g, uint16_t words)     /* F5:8968 */
{
	nv_cpu(C_GCOPY, words);
	for (uint16_t i = 0; i < words; i++) ngw16((uint16_t)(g + 2u * i), nvf_word((uint16_t)(ad + 2u * i)));
}

static uint8_t copy_ok(uint8_t b, uint16_t g, uint16_t w)
{
	if (nt8(NVT_CRC, b) != 1) return 1;
	uint16_t crc = nvp_crc(2, g, nt16(NVT_LEN, b));
	return ng16((uint16_t)(g + 2u * (w - 1u))) == crc;
}

static void read_step(void)
{
	uint8_t b = n8(NV_CBLK), step = n8(NV_STEP), next = step;
	uint16_t len = nt16(NVT_LEN, b), w = (uint16_t)((len >> 1) + 1u);
	switch (step) {
	case 1:
		nw8(NV_RD_FLG, 0x80);
		if (nt8(NVT_PAGED, b) == 0) {
			nv_cpu(C_RD_RAW, 1);
			load_copy(nt16(NVT_AD1, b), NV_BUF, w);
			nset(NV_RD_FLG, 1);
			if (nt16(NVT_AD2, b) != 0xFFFF) {
				nv_cpu(C_RD_RAW2, 1);
				load_copy(nt16(NVT_AD2, b), NV_BUF2, w);
				nset(NV_RD_FLG, 2);
			}
			next = 6;
		} else {
			nv_cpu(C_RD_SET, 1);
			nw16(NV_RD_CNT, (uint16_t)((uint16_t)(len + 9u) >> 3));
			nw16(NV_RD_ID, (uint16_t)(nt16(NVT_AD1, b) >> 3));
			nw8(NV_RD_OK, 1);
			nw16(NV_RD_BUF, NV_BUF);
			nw16(NV_RD_POS, 0);
			next = 4;
		}
		break;
	case 4:
	case 5:
		while (!nvp_budget(2) && n16(NV_RD_CNT) != 0) {
			uint16_t g = (uint16_t)(n16(NV_RD_BUF) + 2u * n16(NV_RD_POS));
			nv_cpu(C_RD_REC, 1);
			if (nvp_read(n16(NV_RD_ID), nv_gmem(g), 0, 0) != 0) {
				memset(nv_gmem(g), 0, 8);
				nw8(NV_RD_OK, 0);
			}
			nw16(NV_RD_ID, (uint16_t)(n16(NV_RD_ID) + 1u));
			nw16(NV_RD_CNT, (uint16_t)(n16(NV_RD_CNT) - 1u));
			nw16(NV_RD_POS, (uint16_t)(n16(NV_RD_POS) + 4u));
		}
		if (n16(NV_RD_CNT) != 0) break;
		nset(NV_RD_FLG, n8(NV_RD_OK));
		next = 6;
		if (step == 4 && nt16(NVT_AD2, b) != 0xFFFF) {
			nv_cpu(C_RD_NEXT, 1);
			nw16(NV_RD_CNT, (uint16_t)((uint16_t)(len + 9u) >> 3));
			nw16(NV_RD_ID, (uint16_t)(nt16(NVT_AD2, b) >> 3));
			nw16(NV_RD_BUF, NV_BUF2);
			nset(NV_RD_OK, 2);
			nw16(NV_RD_POS, 0);
			next = 5;
		}
		break;
	case 6: {
		nv_cpu(C_RD_END, 1);
		if ((n8(NV_RD_FLG) & 1) && copy_ok(b, NV_BUF, w)) nset(NV_RD_FLG, 0x10);
		if (n8(NV_RD_FLG) & 2) {
			if (copy_ok(b, NV_BUF2, w)) nset(NV_RD_FLG, 0x20);
			uint16_t i = 0;                       /* F5:84BA */
			while (i < w - 1u && ng16((uint16_t)(NV_BUF + 2u * i)) == ng16((uint16_t)(NV_BUF2 + 2u * i))) i++;
			nv_cpu(C_RD_EQ, i);
			if (i == w - 1u) nset(NV_RD_FLG, 0x40);
		}
		uint16_t src = 0;
		if (n8(NV_RD_FLG) & 0x10) src = NV_BUF;
		else if (n8(NV_RD_FLG) & 0x20) src = NV_BUF2;
		nw8(NV_RD_OK, src != 0);
		if (src != 0) {
			uint16_t dst = n16(NV_JB(b, 4));
			nv_cpu(C_LCOPY, (uint16_t)(w - 1u));
			for (uint16_t i = 0; i < w - 1u; i++) nw16((uint16_t)(dst + 2u * i), ng16((uint16_t)(src + 2u * i)));
		} else {
			/* 원본은 표 +11(7468) 의 처음 값 ROM 이 있으면 옮긴다. 이 펌웨어의 표에는 모두 0 이다 (시험이 확인) */
			if (nt16(0x746C, b) != 0 || nt16(0x746E, b) != 0) {
				nv_fill_check();       /* 표 +15 = F6:B6AF */
				nset(NV_RD_FLG, 8);
			}
			nset(NV_JB(b, 3), 0x40);
		}
		if (nt8(NVT_CRC, b) == 0) nclr(NV_RD_FLG, 0x30);
		nw8(NV_JB(b, 2), n8(NV_RD_FLG));
		nw8(NV_JB(b, 1), 0);
		next = 0x18;
		break;
	}
	default:
		return;
	}
	nw8(NV_STEP, next);
}

/* ------------------------------------------------------------ 고정 자리 블록 쓰기 (F9:97E3): 비교 → 지우기 → 쓰기 → 비교 */

static uint8_t raw_done(uint8_t b)
{
	nw8(NV_JB(b, 3), n8(NV_R_FLG));
	return 0x18;
}

static void raw_step(void)
{
	uint8_t b = n8(NV_CBLK), step = n8(NV_STEP), s;
	uint16_t len = nt16(NVT_LEN, b), w = (uint16_t)((len >> 1) + 1u);
	nv_cpu(C_RAW, 1);
	switch (step) {
	case 1: {
		uint16_t src = n16(NV_JB(b, 6));
		nv_cpu(C_GCOPY, (uint16_t)(w - 1u));
		for (uint16_t i = 0; i < w - 1u; i++) ngw16((uint16_t)(NV_BUF + 2u * i), ng16((uint16_t)(src + 2u * i)));
		ngw16((uint16_t)(NV_BUF - 2u + 2u * w), nt8(NVT_CRC, b) == 1 ? nvp_crc(2, NV_BUF, len) : 0);
		if (nt8(NVT_CRC, b) != 1) nv_cpu(C_RAW_SET, 1);
		nvf_timer(5);
		nw8(NV_R_FLG, 0x80);
		nw16(NV_R_LEFT, w);
		nw8(NV_R_MASK, 1);
		nw16(NV_R_BASE, nt16(NVT_AD1, b));
		nw16(NV_R_AD, nt16(NVT_AD1, b));
		step = 9;
		break;
	}
	case 9:
	case 0xC: {                                   /* 같은지 비교. 다르면 지우러 간다 */
		uint16_t i = 0;
		while (i < w && ng16((uint16_t)(NV_BUF + 2u * i)) == nvf_word((uint16_t)(n16(NV_R_BASE) + 2u * i))) i++;
		nv_cpu(C_RAW_EQ, i);
		if (i < w) {
			nv_cpu(C_RAW_NE, 1);
			step = step == 9 ? 7 : 0xA;
		} else if (nt16(NVT_AD2, b) != 0xFFFF && step != 0xC) {
			step = 0xC;
			nw16(NV_R_BASE, nt16(NVT_AD2, b));
			nw16(NV_R_AD, nt16(NVT_AD2, b));
			nw16(NV_R_LEFT, w);
		} else {
			nw8(NV_JB(b, 3), 0x80);
			nw8(NV_JB(b, 1), 0);
			step = 0x18;
		}
		break;
	}
	case 7:
	case 0xA:                                     /* 섹터 지우기 */
		s = nvf_status(0);
		if (s == 4) break;
		if (s != 0) { nw8(NV_JB(b, 1), s); step = raw_done(b); break; }
		if (n16(NV_R_LEFT) != 0) {
			nvf_erase(n16(NV_R_AD));
			nw16(NV_R_AD, (uint16_t)(n16(NV_R_AD) + 0x100u));
			nw16(NV_R_LEFT, n16(NV_R_LEFT) > 0x80 ? (uint16_t)(n16(NV_R_LEFT) - 0x80u) : 0);
			break;
		}
		nw16(NV_R_AD, n16(NV_R_BASE));
		nw16(NV_R_LEFT, w);
		step = step == 7 ? 8 : 0xB;
		break;
	case 8:
	case 0xB:                                     /* 4워드씩 쓰기 */
		s = 0;
		while (!nvp_budget(2) && n16(NV_R_LEFT) != 0 && s == 0) {
			uint16_t left = n16(NV_R_LEFT), n = left <= 4 ? left : 4;
			nvf_program(n16(NV_R_AD), nv_gmem((uint16_t)(NV_BUF + 2u * (uint16_t)(w - left))), (uint8_t)n);
			nw16(NV_R_AD, (uint16_t)(n16(NV_R_AD) + 2u * n));
			nw16(NV_R_LEFT, (uint16_t)(left - n));
			s = nvf_wait();
		}
		if (s != 0) { nw8(NV_JB(b, 1), s); step = raw_done(b); break; }
		if (n16(NV_R_LEFT) != 0) break;
		if (step == 8 && nt16(NVT_AD2, b) != 0xFFFF) {
			nw16(NV_R_BASE, nt16(NVT_AD2, b));
			nw16(NV_R_AD, nt16(NVT_AD2, b));
			nw16(NV_R_LEFT, w);
			nset(NV_R_MASK, 2);
			step = 0xC;
		} else {
			nset(NV_R_FLG, n8(NV_R_MASK));
			nw8(NV_JB(b, 1), 0);
			step = raw_done(b);
		}
		break;
	default:
		return;
	}
	nw8(NV_STEP, step);
}

/* ------------------------------------------------------------ 처음·주기 */

void nvj_init(uint8_t format_ok)
{
	nw8(NV_FMT_OK, format_ok);
	nw8(NV_FMTED, 0);
	nw16(NV_STAT, 0x1001);
	if (nvf_init() != 0) nset(NV_STAT2, 4);
	nw8(NV_CBLK, NV_BLOCKS);
	nw8(NV_STEP, 0);
	nw16(NV_COP, 0);
	nw8(NV_PERR, 0);
	for (uint8_t b = 0; b < NV_BLOCKS; b++) {
		nw8(NV_JB(b, 0), 0);
		nw16(NV_JB(b, 1), 0);
		nw8(NV_JB(b, 3), 0);
		nw16(NV_JB(b, 12), 0);
	}
	nv_cpu(C_INIT, 1);
	nvp_index_clear();
	if (n8(NV_COP) == 0) {              /* F5:8465: 마운트 시작 */
		nw8(NV_CBLK, NV_BLOCKS);
		nw8(NV_STEP, 1);
		nw8(NV_COP, 1);
	}
	/* F6:BFF5 는 빈 함수 */
}

/* 요청이 없을 때: 다음 블록 요청을 찾고, 없으면 500번(5 s) 쉰 뒤 빈 페이지가 4쪽보다 적을 때 페이지를 옮긴다 */
static void idle_step(void)
{
	uint8_t n = 0, b;
	do {
		nv_cpu(C_SCAN, 1);
		b = (uint8_t)(n8(NV_SCAN) + 1u);
		if (b >= NV_BLOCKS) b = 0;
		nw8(NV_SCAN, b);
		if (n8(NV_JB(b, 0)) != 0) break;
		n++;
	} while (n < NV_BLOCKS);
	if (n < NV_BLOCKS) {
		nw8(NV_CBLK, b);
		nw8(NV_COP, n8(NV_JB(b, 0)));
		nw8(NV_STEP, 1);
		return;
	}
	/* F6:BFF6 은 늘 0 */
	if (n8(NV_STAT2) & 3) { nw16(NV_IDLE, 0); return; }
	if (n16(NV_IDLE) < 0x1F4) { nw16(NV_IDLE, (uint16_t)(n16(NV_IDLE) + 1u)); return; }
	nv_cpu(C_IDLE_L, 1);
	uint8_t last = nvp_prev(n8(NV_FREE));
	uint16_t left = (uint16_t)(last - n8(NV_PAGE) + (last < n8(NV_PAGE) ? NV_PAGES : 0u));
	if (left < 4) {
		nw8(NV_CBLK, NV_BLOCKS);
		nw8(NV_STEP, 0x10);
		nw8(NV_COP, 5);
		nset(NV_STAT, 0x40);
	}
}

/* 단계 18: 요청을 마무리한다 */
static void finish(void)
{
	uint8_t next = 0, b = n8(NV_CBLK);
	nw8(NV_STEP, 0);
	switch (n8(NV_COP)) {
	case 1:
		nv_cpu(C_END1, 1);
		nclr(NV_STAT, 0x10);
		break;
	case 2:
	case 4:
		if (n8(NV_COP) == 4) nv_cpu(C_END4, 1);
		if (b < NV_BLOCKS) nw8(NV_JB(b, 0), 0);     /* 표 +19 의 완료 콜백은 모두 0 */
		break;
	case 3:
		nv_cpu(C_END3, 1);
		if (b < NV_BLOCKS) { nw8(NV_JB(b, 0), 0); b++; } else b = NV_BLOCKS;
		b = next_block(b);
		if (b < NV_BLOCKS) {
			nw16(NV_JB(b, 1), 0);
			nw16(NV_JB(b, 4), nt16(NVT_RAM, b));
			nw8(NV_JB(b, 0), 3);
			nw8(NV_CBLK, b);
			nw8(NV_STEP, 1);
			next = 3;
		} else {
			nclr(NV_STAT, 0x20);                 /* F6:BFF4 는 빈 함수 */
		}
		break;
	case 5:
		nv_cpu(C_END5, 1);
		nclr(NV_STAT, 0x40);
		break;
	default:
		break;
	}
	nw8(NV_COP, next);
}

void nvj_main(uint8_t mode)
{
	nw8(NV_MODE, mode);
	nw16(NV_MT0, nvf_now());
	do {
		uint8_t idle = n8(NV_COP) == 0;
		switch (n8(NV_COP)) {
		case 0: idle_step(); break;
		case 1: nvp_mount_step(); nw16(NV_IDLE, 0); break;
		case 2:
		case 3: nv_cpu(C_RD_COP, 1); read_step(); nw16(NV_IDLE, 0); break;
		case 4:
			if (nt8(NVT_PAGED, n8(NV_CBLK)) == 1) nvp_write_step();
			else raw_step();
			nw16(NV_IDLE, 0);
			break;
		case 5: nvp_write_step(); nw16(NV_IDLE, 0x190); break;
		default:
			if (n8(NV_CBLK) < NV_BLOCKS) nw8(NV_JB(n8(NV_CBLK), 0), 0);
			nw8(NV_COP, 0);
			break;
		}
		if (n8(NV_STEP) == 0x18) finish();
		else nv_cpu(idle ? C_IDLE_S : C_STEP, 1);
	} while (!nvp_budget(2) && n8(NV_COP) != 0);
}
