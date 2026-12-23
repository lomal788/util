/* spas_core CAN 계층 ↔ 원본 에뮬레이터 비교 (pio test -e native -f test_vs_emu, gcc 필요, 프로젝트 루트에서)
 *
 * 방법(design.md 7.2.1): 원본을 틱 100 까지 돌린 뒤, 시험마다
 *   1) 에뮬레이터 RAM 을 C 상태로 복사한다(can_ram_map),
 *   2) 같은 입력을 원본 함수(emu_call)와 C 함수에 넣는다,
 *   3) RAM 전체(대응표), 바깥 함수 호출 순서·인자(원본 대역 기록 ↔ spas_ext_stub 기록)를 비교한다.
 * 원본에서 TCNT(0044) 를 읽은 값은 메모리 기록에서 꺼내 C 의 spas_tcnt 에 같은 순서로 넣는다.
 */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <unity.h>

#include "boot.h"
#include "can_comm.h"
#include "can_drv.h"
#include "can_net.h"
#include "can_ram_map.h"
#include "cfg.h"
#include "diag_dtc.h"
#include "diag_mem.h"
#include "diag_svc.h"
#include "diag_tp.h"
#include "sched.h"
#include "spas.h"
#include "emu.h"
#include "emu_int.h"                      /* 초음파 측정 시작 사이클 (us_run.inc rt_ph) */
#include "geo.h"
#include "hal_pc.h"
#include "nv.h"
#include "nv_mem.h"
#include "park.h"
#include "snd.h"
#include "spas_ext.h"
#include "spas_ext_stub.h"

static emu_t *e;
static uint8_t *pf, *df;

#define G(a) ((uint32_t)(a) + ((uint32_t)(a) >= 0x8000u ? 0x0F0000u : 0x0FC000u))   /* 로컬 RAM 1000–3FFF, 글로벌 RAM 0F:8000–BFFF */
#define SCRATCH 0x3E00u                       /* getter 출력 자리 */

static uint32_t rng = 0x5EED1234u;
static uint32_t rnd(void) { rng = rng * 1103515245u + 12345u; return rng >> 8; }

/* ------------------------------------------------------------ RAM 맞추기·비교 */

static void entry_to_bytes(const can_ram_entry *m, uint8_t *b)
{
	if (m->kind == 2 || m->size == 1) memcpy(b, m->ptr, m->size);
	else { uint16_t v = *(uint16_t *)m->ptr; b[0] = (uint8_t)(v >> 8); b[1] = (uint8_t)v; }
}

static void entry_from_bytes(const can_ram_entry *m, const uint8_t *b)
{
	if (m->kind == 2 || m->size == 1) memcpy(m->ptr, b, m->size);
	else *(uint16_t *)m->ptr = (uint16_t)(b[0] << 8 | b[1]);
}

static void c_from_emu(void)
{
	uint8_t b[4096];
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		emu_read_block(e, G(can_ram_map[i].addr), b, can_ram_map[i].size);
		entry_from_bytes(&can_ram_map[i], b);
	}
	can_drv.rier = emu_read_global(e, 0x145);   /* MSCAN CANRIER·CANTIER: FD:41AA 가 3724 에 저장한다 */
	can_drv.tier = emu_read_global(e, 0x147);
}

/* C 정적 변수의 처음 값: 프로그램이 뜬 바로 뒤에 떠 둔다. 전원 켬을 흉내 낼 때 되돌린다 */
static uint8_t cold_img[0x4000];
static void cold_take(void)
{
	size_t n = 0;
	for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) {
		TEST_ASSERT_TRUE(n + can_ram_map[i].size <= sizeof cold_img);
		entry_to_bytes(&can_ram_map[i], cold_img + n);
	}
}
static void cold_boot(void)
{
	size_t n = 0;
	for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) entry_from_bytes(&can_ram_map[i], cold_img + n);
	memset(&can_drv, 0, sizeof can_drv);
}

static int ram_diff(const char *ctx)
{
	uint8_t c[4096], o[4096];
	int bad = 0;
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		entry_to_bytes(m, c);
		emu_read_block(e, G(m->addr), o, m->size);
		for (unsigned k = 0; k < m->size; k++)
			if (c[k] != o[k]) {
				if (bad < 8) printf("  [%s] %s %04X: C %02X, 원본 %02X\n", ctx, m->name, m->addr + k, c[k], o[k]);
				bad++;
			}
	}
	if (can_drv.rier != emu_read_global(e, 0x145) || can_drv.tier != emu_read_global(e, 0x147)) {
		printf("  [%s] CANRIER/CANTIER: C %02X/%02X, 원본 %02X/%02X\n", ctx, can_drv.rier, can_drv.tier,
		       emu_read_global(e, 0x145), emu_read_global(e, 0x147));
		bad++;
	}
	return bad;
}

/* ------------------------------------------------------------ 대역 (원본 쪽 emu_stub ↔ C 쪽 spas_ext_stub) */

#define DIAG_ASSERT 0x7D9C1Fu   /* F6:9C1F 확인 실패: B = 코드, 스택 = 줄. C 는 spas_hang_info(F6:9C23, 코드 << 16 | 줄) */

static const uint32_t stub_fns[] = {
	EXT_F4_AC9B, DIAG_ASSERT,      /* 제자리 루프 */
	EXT_F9_911E,                   /* 원본도 빈 함수. 받은 코드를 견준다 */
};
#define NSTUB (sizeof stub_fns / sizeof stub_fns[0])
static uint16_t stub_ret[NSTUB];

static void stubs_reset(void)
{
	memset(stub_ret, 0, sizeof stub_ret);
	ext_stub_reset();
}

typedef struct { uint32_t fn, a, b; } call;
static call ocalls[EXT_LOG_MAX], ccalls[EXT_LOG_MAX];
static size_t on, cn;

static int stubbed(uint32_t fn)
{
	for (unsigned i = 0; i < NSTUB; i++) if (stub_fns[i] == fn) return 1;
	return 0;
}

/* 원본 대역 기록을 ocalls 뒤에 붙인다 (원본 함수를 여러 번 부르는 시험용) */
static void collect_o_append(void)
{
	size_t n;
	const emu_stub_call *o = emu_stub_log(e, &n, NULL);
	for (size_t i = 0; i < n && on < EXT_LOG_MAX; i++) {
		call c = { o[i].gaddr, 0, 0 };
		if (c.fn == EXT_F9_911E) c.a = o[i].d & 0xFF;
		else if (c.fn == EXT_F4_AC9B) c.a = 0x7D2C9B;
		else if (c.fn == DIAG_ASSERT) {
			c.fn = EXT_F4_AC9B;
			c.a = 0x7D9C23;
			c.b = (uint32_t)(o[i].d & 0xFF) << 16 | (uint32_t)o[i].args[0] << 8 | o[i].args[1];
		}
		ocalls[on++] = c;
	}
}

static void collect_c(void)
{
	size_t n;
	const ext_call *x = ext_stub_log(&n);
	cn = 0;
	for (size_t i = 0; i < n; i++) {
		if (!stubbed(x[i].fn)) continue;
		call c = { x[i].fn, 0, 0 };
		if (c.fn == EXT_F9_911E || c.fn == EXT_F4_AC9B) { c.a = x[i].a; c.b = x[i].b; }
		ccalls[cn++] = c;
	}
}

static void collect_calls(void)
{
	on = 0;
	collect_o_append();
	collect_c();
}

static int calls_cmp(const char *ctx)
{
	size_t n = on > cn ? on : cn;
	for (size_t i = 0; i < n; i++) {
		if (i < on && i < cn && !memcmp(&ocalls[i], &ccalls[i], sizeof(call))) continue;
		printf("  [%s] 호출 %u 번째가 다름 (원본 %u건, C %u건)\n", ctx, (unsigned)i, (unsigned)on, (unsigned)cn);
		for (size_t k = 0; k < n && k < 12; k++)
			printf("    %2u 원본 %06X(%X,%X)  C %06X(%X,%X)\n", (unsigned)k,
			       k < on ? ocalls[k].fn : 0, k < on ? ocalls[k].a : 0, k < on ? ocalls[k].b : 0,
			       k < cn ? ccalls[k].fn : 0, k < cn ? ccalls[k].a : 0, k < cn ? ccalls[k].b : 0);
		return 1;
	}
	return 0;
}

static int calls_diff(const char *ctx)
{
	collect_calls();
	return calls_cmp(ctx);
}

/* ------------------------------------------------------------ 원본 함수 실행 */

/* 메모리 기록 범위 끝: 보통은 레지스터와 RAM(Flash 읽기는 뺀다). NV 처럼 접근이 많은 함수는 TCNT 만 (기록이 65536 건까지라서) */
#define TR_RAM  0x0FFFFFu
#define TR_TCNT 0x45u
static void ramw_take(void);
static int tr_lite;             /* 1 = TCNT 읽기만 적고(기록 칸 65536 이 넘치지 않는다) 대응표 밖 쓰기는 RAM 을 통째로 견준다. 2 = 견줄 RAM 을 떠 두었다 */
static uint32_t tr_hi = TR_RAM, tr_lo = 0x44;      /* tr_lo 8: 포트 E(부저 증폭기 핀)까지 */

static int ocall(uint8_t page, uint16_t addr, uint16_t d, uint16_t x, const uint8_t *args, size_t nargs, emu_regs *out)
{
	emu_regs r;
	emu_get_regs(e, &r);
	r.ccr |= 0x50;       /* I, X: 부르는 동안 초음파 송신 XIRQ(FF:C000)가 끼어들지 않게 한다 */
	r.sp = 0x3F00;
	r.a = (uint8_t)(d >> 8);
	r.b = (uint8_t)d;
	r.x = x;
	emu_stub_clear(e);
	for (unsigned i = 0; i < NSTUB; i++) emu_stub(e, stub_fns[i], stub_ret[i]);
	if (tr_lite == 1) { ramw_take(); tr_lite = 2; }
	emu_mem_trace_range(e, true, tr_lo, tr_lite ? TR_TCNT : tr_hi);
	emu_regs o;
	int res = emu_call(e, page, addr, true, &r, args, nargs, out ? out : &o, 8000000);
	emu_mem_trace(e, false);
	return res;
}

/* 원본이 읽은 TCNT 를 C 대역에 차례로 넣고, 대응표 밖 RAM 쓰기를 센다 */
static int nv_g_touched;        /* 원본이 글로벌 RAM 에 썼다 */
static int cov_nvr, cov_nvw, cov_ff;   /* 원본이 F6:BE1E, F6:BE47, F4:A152 에 들어간 수 */
static int tr_whole;            /* 1 = 부르기 전에 ramw_take 를 했다 */
static void ramw_take(void);
static int ramw_diff(const char *ctx);
static int after_ocall(const char *ctx)
{
	size_t n;
	uint32_t total;
	const emu_mem_access *m = emu_mem_log(e, &n, &total);
	int stray = 0;
	if (tr_lite == 2) { stray += ramw_diff(ctx); nv_g_touched = 1; tr_lite = 1; }
	if (total > n && tr_whole) stray += ramw_diff(ctx);          /* 기록이 넘치면 RAM 을 통째로 견준 것으로 대신한다 */
	else if (total > n) { printf("  [%s] 메모리 기록이 넘침 (%u)\n", ctx, total); stray++; }
	for (size_t i = 0; i < n; i++) {
		if (!m[i].write && m[i].addr == 0x44) {
			if (i + 1 < n && m[i + 1].addr == 0x45 && m[i + 1].pc == m[i].pc) {
				ext_stub_tcnt_push((uint16_t)(m[i].value << 8 | m[i + 1].value));
				i++;
			} else {
				ext_stub_tcnt_push((uint16_t)(m[i].value << 8));
			}
			continue;
		}
		if (!m[i].write) {                                          /* 넣지 않은 지역 변수를 읽은 값 (park.h) */
			int16_t w = i + 1 < n ? (int16_t)(m[i].value << 8 | m[i + 1].value) : 0;
			if (m[i].pc == 0x7C4C12) park_stale[0] = m[i].value;
			else if (i + 1 < n && m[i + 1].pc == m[i].pc && m[i + 1].addr == m[i].addr + 1) {
				if (m[i].pc == 0x7C58CC) park_stale[2] = w;
				if (m[i].pc == 0x7C58CF) park_stale[1] = w;
				if (m[i].pc == 0x7C58D9) park_stale[3] = w;
			}
		}
		if (m[i].write && i + 1 < n && m[i + 1].pc == m[i].pc) {     /* 첫 명령 PSHD 의 두 바이트 */
			cov_nvr += m[i].pc == 0x7DBE1E;
			cov_nvw += m[i].pc == 0x7DBE47;
			cov_ff += m[i].pc == 0x7D2152;
		}
		if (m[i].write && m[i].addr >= 0x0F0000u + NV_G_LO && m[i].addr < 0x0F0000u + NV_G_HI) nv_g_touched = 1;
		if (m[i].write && m[i].addr >= 0x0F8000u && m[i].addr < G(0x1000) &&
		    (m[i].addr < 0x0F0000u + NV_G_LO || m[i].addr >= 0x0F0000u + NV_G_HI)) {
			int known = 0;
			for (unsigned k = 0; k < can_ram_map_n; k++)
				if (m[i].addr >= G(can_ram_map[k].addr) && m[i].addr < G(can_ram_map[k].addr) + can_ram_map[k].size) known = 1;
			if (!known && stray++ < 4) printf("  [%s] 글로벌 RAM 밖 쓰기 %06X (PC %06X)\n", ctx, m[i].addr, m[i].pc);
		}
		if (!m[i].write || m[i].addr < G(0x1000) || m[i].addr > G(0x3FFF)) continue;
		uint16_t a = (uint16_t)(m[i].addr - 0x0FC000u);
		if (a >= NV_IMG_HI) continue;                          /* 스택·시험 자리 */
		if ((a >= 0x371A && a <= 0x371F) || a == 0x372C || a == 0x372D) continue;  /* 하드웨어 포인터 */
		if (a >= 0x3384 && a <= 0x3386) continue;                                   /* F8:808E/80B4 인터럽트 잠금 계수 */
		int known = 0;
		for (unsigned k = 0; k < can_ram_map_n; k++)
			if (a >= can_ram_map[k].addr && a < can_ram_map[k].addr + can_ram_map[k].size) known = 1;
		if (!known) {
			if (stray < 4) printf("  [%s] 대응표 밖 쓰기 %04X (PC %06X)\n", ctx, a, m[i].pc);
			stray++;
		}
	}
	return stray;
}

/* ------------------------------------------------------------ 시험 1: 표 */

static const uint8_t *fd(uint16_t a) { return pf + 0x54000 + (a & 0x3FFF); }
static uint16_t fdw(uint16_t a) { return (uint16_t)(fd(a)[0] << 8 | fd(a)[1]); }
static uint32_t fdp(uint16_t a) { const uint8_t *p = fd(a); return p[0] | p[1] ? (0x400000u | (uint32_t)p[2] << 14 | ((p[0] << 8 | p[1]) & 0x3FFF)) : 0; }

typedef struct { const void *fn; uint32_t g; } fnaddr;
static const fnaddr fnmap[] = {
	{ (const void *)diag_pre_7df, 0x7D9A74 }, { (const void *)diag_pre_7b1, 0x7D92EF },
	{ (const void *)can_rx_690, 0x7D2731 }, { (const void *)can_rx_580, 0x7D29B1 }, { (const void *)can_rx_4f1, 0x7D2AD1 },
	{ (const void *)can_rx_4b1, 0x7D29F2 }, { (const void *)can_rx_47f, 0x7D2AC6 }, { (const void *)can_rx_43f, 0x7D26B7 },
	{ (const void *)can_rx_428, 0x7D29E7 }, { (const void *)can_rx_392, 0x7D2B20 }, { (const void *)can_rx_350, 0x7D2760 },
	{ (const void *)can_rx_220, 0x7D2863 }, { (const void *)can_rx_1f1, 0x7D27A9 }, { (const void *)can_rx_153, 0x7D292A },
	{ (const void *)diag_tx_7b9_done, 0x7D98B3 },
};
static uint32_t gof(const void *fn)
{
	if (!fn) return 0;
	for (unsigned i = 0; i < sizeof fnmap / sizeof fnmap[0]; i++) if (fnmap[i].fn == fn) return fnmap[i].g;
	return 0xFFFFFFFF;
}

static void test_tables(void)
{
	for (int i = 0; i < CAN_RX_N; i++) {
		const can_rx_entry *r = &can_rx_tab[i];
		TEST_ASSERT_EQUAL_HEX16(fdw(0x7DD8 + 2 * i) >> 5, r->id);
		TEST_ASSERT_EQUAL_HEX16(fdw(0x7DD8 + 2 * i) & 0x1F, 0);
		TEST_ASSERT_EQUAL_UINT8(fd(0x7DF4 + i)[0], r->min_len);
		TEST_ASSERT_EQUAL_HEX16(fdw(0x7E02 + 2 * i), r->buf);
		TEST_ASSERT_EQUAL_HEX32(fdp(0x7E1E + 4 * i), gof((const void *)r->pre));
		TEST_ASSERT_EQUAL_HEX32(fdp(0x7E56 + 4 * i), gof((const void *)r->handler));
		TEST_ASSERT_EQUAL_UINT8(fd(0x7E8E + i)[0], r->flag_byte);
		TEST_ASSERT_EQUAL_HEX8(fd(0x7E9C + i)[0], r->flag_mask);
	}
	for (int i = 0; i < CAN_TX_N; i++) {
		const can_tx_entry *t = &can_tx_tab[i];
		TEST_ASSERT_EQUAL_HEX16(fdw(0x7D54 + 2 * i) >> 5, t->id);
		TEST_ASSERT_EQUAL_UINT8(fd(0x7D6A + i)[0], t->dlc);
		TEST_ASSERT_EQUAL_HEX16(fdw(0x7D75 + 2 * i), t->buf);
		uint32_t g = fdp(0x7D8B + 4 * i);
		if (t->done == can_net_tx_done) TEST_ASSERT_TRUE(g == 0x7D23BE || g == 0x7D23C3 || g == 0x7D23C8);
		else TEST_ASSERT_EQUAL_HEX32(g, gof((const void *)t->done));
		TEST_ASSERT_EQUAL_HEX8(fd(0x7DB7 + i)[0], t->block);
		TEST_ASSERT_EQUAL_UINT8(fd(0x7DC2 + i)[0], t->flag_byte);
		TEST_ASSERT_EQUAL_HEX8(fd(0x7DCD + i)[0], t->flag_mask);
	}
	for (int i = 0; i < 16; i++) TEST_ASSERT_EQUAL_HEX8(fd(0x7EE2 + i)[0], can_tx_prio[i]);
	for (int i = 0; i < 16; i++) TEST_ASSERT_EQUAL_HEX16(1u << i, fdw(0x7EC2 + 2 * i));
}

/* config/ram_map.csv 가 can_ram_map 과 같은지 */
static void test_ram_map_csv(void)
{
	FILE *f = fopen("config/ram_map.csv", "r");
	TEST_ASSERT_NOT_NULL(f);
	char line[256];
	unsigned n = 0;
	TEST_ASSERT_NOT_NULL(fgets(line, sizeof line, f));
	while (fgets(line, sizeof line, f)) {
		unsigned a, s;
		char name[64], kind;
		TEST_ASSERT_EQUAL_INT(4, sscanf(line, "%x,%u,%63[^,],%c", &a, &s, name, &kind));
		TEST_ASSERT_LESS_THAN_UINT(can_ram_map_n, n);
		const can_ram_entry *m = &can_ram_map[n++];
		TEST_ASSERT_EQUAL_HEX16(m->addr, a);
		TEST_ASSERT_EQUAL_UINT(m->size, s);
		TEST_ASSERT_EQUAL_STRING(m->name, name);
		TEST_ASSERT_EQUAL_CHAR(m->kind == 2 ? 'a' : m->kind ? 's' : 'u', kind);
	}
	fclose(f);
	TEST_ASSERT_EQUAL_UINT(can_ram_map_n, n);
}

/* ------------------------------------------------------------ 시험 2: 수신 경로 + 처리기 */

static int frames_run, frames_bad;

/* 프레임 하나를 원본 FD:4711 과 C can_drv_rx 에 넣고 비교한다. 0 = 같음 */
/* 4B1 의 시각은 원본이 두 번 읽은 것 가운데 앞의 것이다. C 는 뒤의 것을 썼으니(위 바이트가 넘어간 256분의 1쯤) 1칸 차이만 맞춰 준다 */
static void rx_split(void) { uint16_t v; if (ext_stub_tcnt_split(&v) && (uint16_t)(can_net.tcnt_4b1 - v) <= 256) can_net.tcnt_4b1 = v; }      /* 256: 에뮬레이터는 TCNT 두 바이트를 따로 읽어 11FF→1200 사이에서 1100 이 나온다(칩은 한 번에 읽는다) */
static int rx_compare(uint32_t id, uint8_t ext, uint8_t rtr, uint8_t dlc, const uint8_t *data, const char *ctx)
{
	stubs_reset();
	c_from_emu();
	/* MSCAN 수신 버퍼 IDR0–3 (MC9S12XE RM 표 16-27·28): 확장은 IDR1 에 SRR=1·IDE=1, RTR 은 IDR3 b0 */
	if (ext) {
		emu_write_global(e, 0x160, (uint8_t)(id >> 21));
		emu_write_global(e, 0x161, (uint8_t)(((id >> 13) & 0xE0) | 0x18 | ((id >> 15) & 0x07)));
		emu_write_global(e, 0x162, (uint8_t)(id >> 7));
		emu_write_global(e, 0x163, (uint8_t)((id << 1) | (rtr ? 1 : 0)));
	} else {
		emu_write_global(e, 0x160, (uint8_t)(id >> 3));
		emu_write_global(e, 0x161, (uint8_t)((id << 5) | (rtr ? 0x10 : 0)));
	}
	for (int i = 0; i < 8; i++) emu_write_global(e, 0x164 + i, data[i]);
	emu_write_global(e, 0x16C, dlc);
	if (ocall(0xFD, 0x4711, 0, 0, NULL, 0, NULL) != EMU_CALL_RETURNED) { printf("  [%s] 원본 실행 실패\n", ctx); return 1; }
	int bad = after_ocall(ctx);
	hal_can_frame f = { .id = id, .ext = ext != 0, .rtr = rtr != 0, .dlc = dlc, .tcnt = ext_stub_tcnt_take() };
	memcpy(f.data, data, 8);
	can_drv_rx(&f);
	rx_split();
	bad += ram_diff(ctx);
	bad += calls_diff(ctx);
	frames_run++;
	if (bad) frames_bad++;
	return bad;
}

static void fill_valid(int idx, uint8_t *d)
{
	switch (idx) {
	case RX_4B1: d[7] = can_sum(d, 8); break;
	case RX_392:
		if (rnd() & 1) d[5] = (uint8_t)(emu_read_global(e, G(0x2A82)) + 1);
		d[7] = can_sum(d, 8);
		break;
	case RX_350: d[7] = can_xor(d, 7); break;
	default: break;
	}
}

static uint8_t special(void)
{
	static const uint8_t v[] = { 0x00, 0x01, 0x06, 0x07, 0x0F, 0x3F, 0x40, 0x7F, 0x80, 0xC0, 0xC8, 0xC9, 0xF0, 0xFE, 0xFF };
	return v[rnd() % sizeof v];
}

static void test_rx_path(void)
{
	char ctx[64];
	for (int idx = 0; idx < CAN_RX_N; idx++) {
		for (int k = 0; k < 400; k++) {
			uint8_t d[8];
			for (int i = 0; i < 8; i++) d[i] = (rnd() % 3) ? (uint8_t)rnd() : special();
			if (rnd() % 4) fill_valid(idx, d);
			uint8_t dlc = (rnd() % 6) ? 8 : (uint8_t)(rnd() % 9);
			snprintf(ctx, sizeof ctx, "%03X #%d", can_rx_tab[idx].id, k);
			if (rx_compare(can_rx_tab[idx].id, 0, 0, dlc, d, ctx)) TEST_FAIL_MESSAGE(ctx);
		}
	}
	/* 표에 없는 ID, 확장 ID, RTR */
	for (int k = 0; k < 200; k++) {
		uint8_t d[8] = { 0 };
		uint32_t id = rnd() & 0x7FF;
		uint8_t kind = (uint8_t)(rnd() % 3);
		if (kind) id = can_rx_tab[rnd() % CAN_RX_N].id;
		snprintf(ctx, sizeof ctx, "기타 %03X 종류 %d", id, kind);
		if (rx_compare(id, kind == 1, kind == 2, 8, d, ctx)) TEST_FAIL_MESSAGE(ctx);
	}
	printf("수신 경로: 프레임 %d 개 비교, 다름 %d\n", frames_run, frames_bad);
}

/* 1F1 차속 float 계산: 평균 0–4094 전부 */
static void test_rx_1f1_float(void)
{
	char ctx[32];
	for (uint32_t avg = 0; avg <= 0xFFE; avg++) {
		uint8_t d[8] = { 0 };
		uint16_t s1 = (uint16_t)avg, s2 = (uint16_t)avg;
		if (avg & 1) { s1 = (uint16_t)(avg - 1); s2 = (uint16_t)(avg + 1); }
		if (s2 > 0xFFE) s2 = 0xFFE, s1 = (uint16_t)(2 * avg - s2);
		d[5] = (uint8_t)s1;
		d[6] = (uint8_t)(((s1 >> 8) & 0x0F) | ((s2 & 0x0F) << 4));
		d[7] = (uint8_t)(s2 >> 4);
		snprintf(ctx, sizeof ctx, "1F1 평균 %u", avg);
		if (rx_compare(0x1F1, 0, 0, 8, d, ctx)) TEST_FAIL_MESSAGE(ctx);
	}
	printf("1F1 float: 평균 0–4094 전부 같음 (마지막 차속 %u)\n", can_net.speed);
}

/* 392 나눗셈(FD:4EC6, IDIVS, IDIV): B1–B2 0–FFF 전부, B3–B4 는 0–FFFF 를 3 간격 + 경계 */
static void test_rx_392_math(void)
{
	char ctx[48];
	for (uint32_t v = 0; v <= 0x10000; v += 3) {
		uint16_t raw = (uint16_t)(v & 0xFFF), t = (uint16_t)(v > 0xFFFF ? 0x7FFF : v);
		if (v % 97 == 0) t = (uint16_t)(0x7FFE + v % 4);
		uint8_t d[8] = { (uint8_t)(v % 7), (uint8_t)raw, (uint8_t)(raw >> 8), (uint8_t)t, (uint8_t)(t >> 8), 0, 0, 0 };
		d[5] = (uint8_t)(emu_read_global(e, G(0x2A82)) + 1);
		d[7] = can_sum(d, 8);
		snprintf(ctx, sizeof ctx, "392 %03X/%04X", raw, t);
		if (rx_compare(0x392, 0, 0, 8, d, ctx)) TEST_FAIL_MESSAGE(ctx);
	}
	for (uint32_t raw = 0; raw <= 0xFFF; raw++) {
		uint8_t d[8] = { 0, (uint8_t)raw, (uint8_t)(raw >> 8), (uint8_t)raw, (uint8_t)(raw >> 4), 0, 0, 0 };
		d[7] = can_sum(d, 8);
		snprintf(ctx, sizeof ctx, "392 raw %03X", raw);
		if (rx_compare(0x392, 0, 0, 8, d, ctx)) TEST_FAIL_MESSAGE(ctx);
	}
}

/* ------------------------------------------------------------ 시험 3: getter */

enum { GB, GD, GV, GP2, GP1 };
typedef struct {
	uint16_t addr;
	int kind;
	union { uint8_t (*b)(void); uint16_t (*d)(void); int16_t (*sd)(void); void (*v)(void);
	        void (*p2)(uint16_t *, uint8_t *); uint8_t (*p1)(uint8_t *); } fn;
	int sd;
} getter;

#define B_(a) { 0x##a, GB, { .b = can_##a }, 0 }
#define D_(a) { 0x##a, GD, { .d = can_##a }, 0 }
#define S_(a) { 0x##a, GD, { .sd = can_##a }, 1 }
#define V_(a) { 0x##a, GV, { .v = can_##a }, 0 }
static const getter getters[] = {
	B_(a241), B_(a24f), S_(a25d), { 0xA261, GP2, { .p2 = can_a261 }, 0 }, B_(a272), { 0xA276, GP2, { .p2 = can_a276 }, 0 },
	B_(a287), B_(a289), B_(a2a6), B_(a2aa), B_(a2ae), B_(a2b2), D_(a2c8), D_(a2e5), B_(a2e9), B_(a2ed), B_(a2f1),
	B_(a2f5), B_(a2f9), B_(a2fd), B_(a301), S_(a305), D_(a309), D_(a30d), B_(a312), B_(a316), D_(a324), D_(a329),
	B_(a365), B_(a37c), B_(a399), V_(a39d), B_(a3a1), V_(a3a5), { 0xA3A9, GP2, { .p2 = can_a3a9 }, 0 }, D_(a3ba),
	B_(a4a4), B_(a4a8), B_(a4b1), D_(a62b), D_(a62f), D_(a633), D_(a637), B_(a63b), B_(a667), D_(acc1), B_(acc6),
	{ 0x9DF4, GP1, { .p1 = can_9df4 }, 0 }, B_(9e29), B_(9e40), { 0x9E4C, GP1, { .p1 = can_9e4c }, 0 }, B_(9e81),
};

static void randomize_net_ram(void)
{
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (m->addr >= 0x3676) continue;
		for (unsigned k = 0; k < m->size; k++)
			emu_write_global(e, G(m->addr + k), (rnd() & 1) ? (uint8_t)rnd() : special() % ((rnd() & 1) ? 4 : 256));
	}
	emu_write_global(e, G(0x1364), (uint8_t)(rnd() % 3 == 0));
}

/* 이 시험은 대응표의 RAM 을 모두 아무 값으로 채운다. NV·사양 값(바탕 주소 [11F6] 등)은 뒤 시험이 켠 상태 그대로 써야 해서 되돌린다 */
static void keep_nv_cfg(int save)
{
	static uint8_t keep[4096];
	size_t at = 0;
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (strncmp(m->name, "nv.", 3) && strncmp(m->name, "cfg.", 4) && strncmp(m->name, "ff.", 3) && strncmp(m->name, "cyc", 3)) continue;
		TEST_ASSERT_TRUE(at + m->size <= sizeof keep);
		if (save) emu_read_block(e, G(m->addr), keep + at, m->size);
		else emu_write_block(e, G(m->addr), keep + at, m->size);
		at += m->size;
	}
}

static void test_getters(void)
{
	char ctx[48];
	int n = 0;
	keep_nv_cfg(1);
	for (int k = 0; k < 300; k++) {
		for (unsigned g = 0; g < sizeof getters / sizeof getters[0]; g++) {
			const getter *t = &getters[g];
			randomize_net_ram();
			stubs_reset();
			for (int k2 = 0; k2 < 4; k2++) {   /* DEM 행 상태 (can_a2b2 47, can_a365 52, 56·57) */
				static const uint8_t rows[4] = { 0x47, 0x52, 0x56, 0x57 }, sv[] = { 0x00, 0x02, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x80 };
				emu_write_global(e, G(0x2261 + 3 * rows[k2]), (rnd() & 3) ? sv[rnd() % sizeof sv] : (uint8_t)rnd());
			}
			c_from_emu();
			emu_write_global(e, G(SCRATCH), 0xAA); emu_write_global(e, G(SCRATCH + 1), 0xAA); emu_write_global(e, G(SCRATCH + 2), 0xAA);
			uint8_t args[2] = { (uint8_t)((SCRATCH + 2) >> 8), (uint8_t)(SCRATCH + 2) };
			emu_regs out;
			int res = ocall(0xF4, t->addr, (t->kind == GP2 || t->kind == GP1) ? SCRATCH : 0, 0,
			                t->kind == GP2 ? args : NULL, t->kind == GP2 ? 2 : 0, &out);
			snprintf(ctx, sizeof ctx, "getter F4:%04X #%d", t->addr, k);
			if (res != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			after_ocall(ctx);
			uint16_t od = (uint16_t)(out.a << 8 | out.b), cv = 0;
			int same = 1;
			switch (t->kind) {
			case GB: cv = t->fn.b(); same = (out.b == cv); break;
			case GD: cv = t->sd ? (uint16_t)t->fn.sd() : t->fn.d(); same = (od == cv); break;
			case GV: t->fn.v(); break;
			case GP2: {
				uint16_t m = 0xAAAA; uint8_t s = 0xAA;
				t->fn.p2(&m, &s);
				same = (m == (uint16_t)(emu_read_global(e, G(SCRATCH)) << 8 | emu_read_global(e, G(SCRATCH + 1))) &&
				        s == emu_read_global(e, G(SCRATCH + 2)));
				break;
			}
			case GP1: {
				uint8_t v = 0xAA;
				cv = t->fn.p1(&v);
				same = (out.b == cv && v == emu_read_global(e, G(SCRATCH)));
				break;
			}
			}
			if (!same) printf("  [%s] 원본 D=%04X, C %04X\n", ctx, od, cv);
			if (!same || ram_diff(ctx) || calls_diff(ctx)) TEST_FAIL_MESSAGE(ctx);
			n++;
		}
	}
	printf("getter %u 개: %d 회 비교 같음\n", (unsigned)(sizeof getters / sizeof getters[0]), n);
	keep_nv_cfg(0);
}

/* ------------------------------------------------------------ 시험 4: 송신 대기열 (FD:4514, 4872, 44B3, 49E7, 49FB, 4A13, 4A2B) */

static uint32_t bgnd_seen;

/* 원본 BGND 건수와 C spas_bgnd 건수 */
static int bgnd_diff(const char *ctx)
{
	uint32_t total;
	size_t n;
	emu_bgnd_log(e, &n, &total);
	uint32_t o = total - bgnd_seen;
	bgnd_seen = total;
	const ext_call *x = ext_stub_log(&n);
	uint32_t c = 0;
	for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND) c++;
	if (o != c) {
		size_t en;
		uint32_t t2;
		const emu_bgnd_event *ev = emu_bgnd_log(e, &en, &t2);
		printf("  [%s] BGND 원본 %u (끝 %06X), C %u:", ctx, o, o && en ? (unsigned)ev[en - 1].pc : 0, c);
		for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND) printf(" %06X", (unsigned)x[i].a);
		printf("\n");
		return 1;
	}
	return 0;
}

static void drain_tx(void)
{
	emu_can_frame of;
	hal_can_frame cf;
	uint32_t t;
	while (emu_can_pop_tx(e, &of, NULL)) {}
	while (hal_pc_can_take_tx(&cf, &t)) {}
}

static int frames_sent;
static emu_can_frame seen[64];   /* frames_diff 가 맞춰 본 원본 송신 프레임 (진단 시험의 시험기가 읽는다) */
static int nseen;
static int frames_diff(const char *ctx)
{
	for (;;) {
		emu_can_frame of;
		hal_can_frame cf;
		uint32_t t;
		bool a = emu_can_pop_tx(e, &of, NULL), b = hal_pc_can_take_tx(&cf, &t);
		if (!a && !b) return 0;
		if (a != b || of.id != cf.id || of.dlc != cf.dlc || memcmp(of.data, cf.data, of.dlc)) {
			printf("  [%s] 송신 프레임 다름: 원본 %s %03X/%u, C %s %03X/%u\n", ctx, a ? "" : "없음", a ? of.id : 0, a ? of.dlc : 0,
			       b ? "" : "없음", b ? cf.id : 0, b ? cf.dlc : 0);
			return 1;
		}
		if (nseen < 64) seen[nseen++] = of;
		frames_sent++;
	}
}

/* 원본 함수 하나와 C 함수 하나를 같은 상태에서 돌려 비교한다 */
static int both(uint8_t page, uint16_t addr, uint16_t d, void (*cfn)(uint16_t), uint16_t carg, uint8_t *ob, uint8_t *cb, const char *ctx)
{
	emu_regs out;
	if (ocall(page, addr, d, 0, NULL, 0, &out) != EMU_CALL_RETURNED) { printf("  [%s] 원본 실행 실패\n", ctx); return 1; }
	int bad = after_ocall(ctx);
	if (ob) *ob = out.b;
	(void)cb;
	cfn(carg);
	return bad;
}

static uint8_t c_ret;
static void c_req(uint16_t i) { c_ret = can_drv_tx_request(i); }
static void c_done(uint16_t h) { can_drv_tx_done((uint8_t)h); }
static void c_cancel(uint16_t i) { can_drv_tx_cancel(i); }
static void c_en(uint16_t x) { (void)x; can_drv_tx_enable(); }
static void c_dis(uint16_t x) { (void)x; can_drv_tx_disable(); }
static void c_bset(uint16_t m) { can_drv_block_set((uint8_t)m); }
static void c_band(uint16_t m) { can_drv_block_and((uint8_t)m); }

static void test_tx_queue(void)
{
	char ctx[64];
	int counts[7] = { 0 };
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	for (int k = 0; k < 4000; k++) {
		stubs_reset();
		if (rnd() % 8 == 0)
			for (uint16_t a = CAN_BUF_BASE; a < CAN_BUF_END; a++) emu_write_global(e, G(a), (uint8_t)rnd());
		c_from_emu();
		emu_write_global(e, 0x146, 0x07);
		uint8_t ctl = emu_read_global(e, G(0x3716));
		unsigned op = rnd() % 100;
		uint16_t idx = (uint16_t)(rnd() % CAN_TX_N);
		if (can_tx_tab[idx].id == 0x7B9) idx = (uint16_t)((idx + 1) % CAN_TX_N);   /* 7B9 는 ISO-TP 가 보낸다(시험 8) */
		uint8_t m = (uint8_t)(rnd() & 0x05), ob = 0;
		int bad;
		if (!(ctl & 1) && rnd() % 4) op = 90;
		if (op < 50) {
			snprintf(ctx, sizeof ctx, "요청 %u #%d", idx, k);
			bad = both(0xFD, 0x4514, idx, c_req, idx, &ob, NULL, ctx);
			if (ob != c_ret) { printf("  [%s] 반환 원본 %u, C %u\n", ctx, ob, c_ret); bad++; }
			counts[0]++;
		} else if (op < 82) {
			uint16_t hw = (rnd() % 50) ? 1 : 0xFF;
			snprintf(ctx, sizeof ctx, "완료 %X #%d", hw, k);
			bad = both(0xFD, 0x4872, hw, c_done, hw, NULL, NULL, ctx);
			counts[1]++;
		} else if (op < 86) {
			snprintf(ctx, sizeof ctx, "취소 %u #%d", idx, k);
			bad = both(0xFD, 0x44B3, idx, c_cancel, idx, NULL, NULL, ctx);
			counts[2]++;
		} else if (op < 88) {
			snprintf(ctx, sizeof ctx, "금지 #%d", k);
			bad = both(0xFD, 0x49FB, 0, c_dis, 0, NULL, NULL, ctx);
			counts[3]++;
		} else if (op < 94) {
			snprintf(ctx, sizeof ctx, "허가 #%d", k);
			bad = both(0xFD, 0x49E7, 0, c_en, 0, NULL, NULL, ctx);
			counts[4]++;
		} else if (op < 97) {
			snprintf(ctx, sizeof ctx, "막기 %X #%d", m, k);
			bad = both(0xFD, 0x4A13, m, c_bset, m, NULL, NULL, ctx);
			counts[5]++;
		} else {
			m = (uint8_t)(rnd() & 0xFF);
			snprintf(ctx, sizeof ctx, "막기 해제 %X #%d", m, k);
			bad = both(0xFD, 0x4A2B, m, c_band, m, NULL, NULL, ctx);
			counts[6]++;
		}
		bad += ram_diff(ctx) + calls_diff(ctx) + frames_diff(ctx) + bgnd_diff(ctx);
		if (bad) TEST_FAIL_MESSAGE(ctx);
	}
	/* 끝에 허가·막기 해제로 돌려 둔다 */
	stubs_reset(); c_from_emu();
	both(0xFD, 0x49E7, 0, c_en, 0, NULL, NULL, "정리");
	both(0xFD, 0x4A2B, 0, c_band, 0, NULL, NULL, "정리");
	printf("송신 대기열: 요청 %d, 완료 %d, 취소 %d, 금지 %d, 허가 %d, 막기 %d/%d 회 같음, 보낸 프레임 %d\n",
	       counts[0], counts[1], counts[2], counts[3], counts[4], counts[5], counts[6], frames_sent);
}

/* ------------------------------------------------------------ 시험 5: 주기 작업 sched_slot7(F4:9DAA), sched_slot8(F4:A5B5) */


/* 송신이 다 나갈 때까지 완료를 넣으며 버스 순서를 비교한다 */
static int flush_compare(const char *ctx)
{
	int bad = 0;
	for (int i = 0; i < 16 && emu_read_global(e, G(0x3729)) != 0xFF; i++) {
		stubs_reset();
		c_from_emu();
		bad += both(0xFD, 0x4872, 1, c_done, 1, NULL, NULL, ctx);
		bad += ram_diff(ctx) + calls_diff(ctx) + frames_diff(ctx);
	}
	return bad;
}

static uint16_t saved_cfg[2];

static void test_slot7(void)
{
	char ctx[48];
	int with6 = 0;
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	saved_cfg[0] = emu_read_global(e, G(0x136A));
	/* 이름표에서 다음에 보낼 글자. 0 에서 시작해 0–18 만 돈다. 앞 시험이 남긴 무작위 값이면 원본이 이름표 밖을 읽는다 */
	emu_write_global(e, G(0x1491), (uint8_t)(rnd() % 0x13));
	for (int k = 0; k < 600; k++) {
		stubs_reset();
		for (uint16_t a = 0x1332; a <= 0x1335; a++) emu_write_global(e, G(a), (uint8_t)(a == 0x1333 ? rnd() % 11 : rnd()));      /* 390 에 싣는 상태·각도 */
		emu_write_global(e, G(0x35AD), (uint8_t)(rnd() % 8));
		emu_write_global(e, G(0xBB48), (uint8_t)rnd()); emu_write_global(e, G(0xBB49), (uint8_t)rnd());
		emu_write_global(e, G(0x2119), (uint8_t)(rnd() % 3));   /* F0:BFD5 가 읽는다 */
		uint8_t a294 = (k % 3 == 0) ? (uint8_t)(1 + rnd() % 3) : 0;
		if (a294) emu_write_global(e, G(0x147E), 'N');           /* 이름표는 만들어져 있다(can6_cases.inc 가 따로 본다) */
		emu_write_global(e, G(0x136A), k % 6 != 1);              /* E0:A294 = [136A] ? NV+227 : 0 */
		emu_write_global(e, G(NV_IMG_LO + 0x227), k % 6 == 1 ? 1 : a294);
		with6 += a294 != 0;
		emu_write_global(e, G(0x1175), (uint8_t)(rnd() % 4 == 0 ? 0 : 1));
		emu_write_global(e, G(0x116F), (uint8_t)(rnd() % 3));
		emu_write_global(e, G(0x1170), (uint8_t)(rnd() % 3));
		emu_write_global(e, G(0x2A8D), (uint8_t)(rnd() % 8 ? rnd() : 0xFF));
		c_from_emu();
		emu_regs out;
		snprintf(ctx, sizeof ctx, "slot7 #%d", k);
		if (ocall(0xF4, 0x9DAA, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
		int bad = after_ocall(ctx);
		can_net_slot7();
		bad += ram_diff(ctx) + calls_diff(ctx) + frames_diff(ctx) + bgnd_diff(ctx);
		bad += flush_compare(ctx);
		if (bad) TEST_FAIL_MESSAGE(ctx);
	}
	emu_write_global(e, G(0x136A), (uint8_t)saved_cfg[0]);
	printf("slot7: 600 회 같음(65C–68D 켬 %d 회), 보낸 프레임 %d\n", with6, frames_sent);
}

static void test_slot8(void)
{
	char ctx[48];
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	saved_cfg[1] = emu_read_global(e, G(0x1371));
	uint8_t s1378 = emu_read_global(e, G(0x1378));
	int bg = 0;
	for (int k = 0; k < 600; k++) {
		stubs_reset();
		emu_write_global(e, G(0x1378), (uint8_t)(rnd() % 3));   /* E0:8473 */
		emu_write_global(e, G(0x136A), (uint8_t)(rnd() % 3));
		emu_write_global(e, G(0x1371), (uint8_t)(rnd() % 3));
		for (uint16_t a = 0x2A4C; a <= 0x2A5A; a++) emu_write_global(e, G(a), (uint8_t)((rnd() & 1) ? rnd() % 8 : special()));
		if (rnd() & 1) emu_write_global(e, G(0x2A59), 0), emu_write_global(e, G(0x2A5A), 0);
		c_from_emu();
		emu_regs out;
		snprintf(ctx, sizeof ctx, "slot8 #%d", k);
		if (ocall(0xF4, 0xA5B5, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
		int bad = after_ocall(ctx);
		can_net_slot8();
		size_t n;
		const ext_call *x = ext_stub_log(&n);
		for (size_t i = 0; i < n; i++) bg += x[i].fn == EXT_BGND;
		bad += ram_diff(ctx) + calls_diff(ctx) + frames_diff(ctx) + bgnd_diff(ctx);
		bad += flush_compare(ctx);
		if (bad) TEST_FAIL_MESSAGE(ctx);
	}
	emu_write_global(e, G(0x136A), (uint8_t)saved_cfg[0]);
	emu_write_global(e, G(0x1371), (uint8_t)saved_cfg[1]);
	emu_write_global(e, G(0x1378), s1378);
	printf("slot8: 600 회 같음(BGND %d 회 포함), 보낸 프레임 %d\n", bg, frames_sent);
}

/* 505 값 설정 함수 */
static void test_505_setters(void)
{
	char ctx[48];
	for (int k = 0; k < 2000; k++) {
		stubs_reset();
		for (uint16_t a = 0x2A56; a <= 0x2A5A; a++) emu_write_global(e, G(a), (uint8_t)(rnd() % 4 ? rnd() % 4 : rnd()));
		emu_write_global(e, G(0x116C), (uint8_t)(rnd() % 3));
		emu_write_global(e, G(0x116D), (uint8_t)(rnd() % 3 ? rnd() % 3 : rnd()));
		c_from_emu();
		unsigned op = rnd() % 7;
		uint8_t b = (uint8_t)((rnd() & 1) ? rnd() % 4 : rnd()), s = (uint8_t)((rnd() & 1) ? rnd() : 0xFF), lv[10];
		uint8_t args[10];
		for (int i = 0; i < 10; i++) lv[i] = args[i] = (uint8_t)rnd();
		static const uint16_t addrs[7] = { 0xA63F, 0xA65E, 0xA68C, 0xA69A, 0xA6A8, 0x9EFA, 0x9F1C };
		snprintf(ctx, sizeof ctx, "F4:%04X #%d", addrs[op], k);
		emu_regs out;
		args[0] = s;
		int res = ocall(0xF4, addrs[op], b, 0, op == 4 ? lv : args, op == 4 ? 10 : 1, &out);
		if (res != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
		int bad = after_ocall(ctx);
		switch (op) {
		case 0: can_net_a63f(b, s); break;
		case 1: can_net_a65e(b, s); break;
		case 2: can_net_a68c(b); break;
		case 3: can_net_a69a(b); break;
		case 4: can_net_a6a8(lv); break;
		case 5: can_net_9efa(b); break;
		case 6: can_net_9f1c(b, s); break;
		}
		bad += ram_diff(ctx) + calls_diff(ctx) + bgnd_diff(ctx);
		if (bad) TEST_FAIL_MESSAGE(ctx);
	}
}

/* ------------------------------------------------------------ 시험 2b: 원격(RTR)·확장 프레임
 * 원본 FD:4711 은 IDR1 b4(표준 RTR / 확장 SRR) 가 1 이면 [3720] 을 쓰기 전에 버린다.
 * [3720] 을 FFFF 가 아닌 값으로 미리 두어 "쓰지 않음" 이 보이게 한다. */
static void test_rx_rtr(void)
{
	char ctx[64];
	int n = 0;
	static const uint8_t dlcs[] = { 0, 1, 2, 8 };
	for (int idx = 0; idx < CAN_RX_N; idx++)
		for (int kind = 0; kind < 4; kind++)          /* 0 표준 RTR, 1 확장 데이터, 2 확장 RTR, 3 확장(상위 비트 있음) RTR */
			for (unsigned di = 0; di < sizeof dlcs; di++) {
				uint8_t d[8];
				for (int i = 0; i < 8; i++) d[i] = (uint8_t)rnd();
				uint32_t id = can_rx_tab[idx].id;
				if (kind == 3) id |= (uint32_t)(rnd() & 0x3FFFF) << 11;
				emu_write_global(e, G(0x3720), 0);
				emu_write_global(e, G(0x3721), (uint8_t)idx);
				snprintf(ctx, sizeof ctx, "%03X 종류 %d DLC %u", can_rx_tab[idx].id, kind, dlcs[di]);
				if (rx_compare(id, kind != 0, kind != 1, dlcs[di], d, ctx)) TEST_FAIL_MESSAGE(ctx);
				TEST_ASSERT_EQUAL_HEX16(idx, can_drv.rx_idx);
				TEST_ASSERT_EQUAL_HEX16(idx, emu_read_global(e, G(0x3720)) << 8 | emu_read_global(e, G(0x3721)));
				n++;
			}
	/* hal_pc 경로: 같은 ID 의 RTR 은 버리고 데이터 프레임은 받는다 */
	hal_pc_reset();
	ext_stub_reset();
	can_drv.ctl &= (uint8_t)~2u;
	can_drv.rx_flag[0] = can_drv.rx_flag[1] = 0;
	hal_can_frame r = { .id = 0x1F1, .rtr = true, .dlc = 8 };
	hal_pc_can_inject(&r);
	can_drv_poll();
	TEST_ASSERT_EQUAL_HEX8(0, can_drv.rx_flag[0] | can_drv.rx_flag[1]);
	r.rtr = false;
	hal_pc_can_inject(&r);
	can_drv_poll();
	TEST_ASSERT_NOT_EQUAL(0, can_drv.rx_flag[0] | can_drv.rx_flag[1]);
	printf("RTR·확장: %d 프레임 원본과 같음([3720] 안 씀), hal_pc 경로 RTR 버림\n", n);
}

/* ------------------------------------------------------------ 시험 7: 통신 감시 (F9:8868, 881F, 8851, 87ED, 883F, 8845, FD:46FB) */

static void test_comm(void)
{
	char ctx[64];
	int counts[7] = { 0 }, states[8] = { 0 }, hangs = 0;
	volatile int hung;
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	for (int k = 0; k < 6000; k++) {
		stubs_reset();
		if (rnd() % 10 == 0) {     /* 상태를 흔든다 */
			static const uint8_t st[] = { 2, 3, 4, 2, 3, 4, 0, 5 }, rq[] = { 0, 0, 2, 3, 1 }, bo[] = { 0, 0, 4, 1 };
			emu_write_global(e, G(0x351F), st[rnd() % sizeof st]);
			emu_write_global(e, G(0x351E), rq[rnd() % sizeof rq]);
			emu_write_global(e, G(0x3518), bo[rnd() % sizeof bo]);
			for (uint16_t a = 0x3519; a <= 0x351B; a++) emu_write_global(e, G(a), (uint8_t)(rnd() % 3));
			emu_write_global(e, G(0x351C), (uint8_t)((rnd() & 1) ? rnd() % 4 : rnd()));
			emu_write_global(e, G(0x351D), (uint8_t)((rnd() & 1) ? rnd() % 4 : rnd()));
		}
		c_from_emu();
		states[emu_read_global(e, G(0x351F)) & 7]++;
		unsigned op = rnd() % 100;
		int bad = 0;
		emu_regs out;
		if (op < 55) {
			snprintf(ctx, sizeof ctx, "감시 #%d", k);
			if (ocall(0xF9, 0x8868, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			bad += after_ocall(ctx);
			jmp_buf jb;
			uint8_t st0 = can_comm.state;
			hung = 0;
			ext_stub_hang_escape(&jb);
			if (setjmp(jb) == 0) can_comm_supervise();
			else hung = 1;
			ext_stub_hang_escape(NULL);
			if (hung != (st0 < 2 || st0 > 4)) TEST_FAIL_MESSAGE("제자리 루프로 가는 조건이 다름");
			hangs += hung;
			counts[0]++;
		} else if (op < 70) {
			uint8_t rf = (uint8_t)((rnd() & 1) ? (0x0C | ((rnd() & 1) ? 0x40 : 0)) : rnd());
			emu_write_global(e, 0x144, rf);
			snprintf(ctx, sizeof ctx, "오류 ISR %02X #%d", rf, k);
			if (ocall(0xFD, 0x46FB, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			bad += after_ocall(ctx);
			if ((rf & 0x0C) == 0x0C && (rf & 0x40)) can_drv_error_isr();
			counts[1]++;
		} else if (op < 80) {
			snprintf(ctx, sizeof ctx, "버스 오프 #%d", k);
			if (ocall(0xF9, 0x881F, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			bad += after_ocall(ctx);
			can_comm_bus_off();
			counts[2]++;
		} else if (op < 90) {
			snprintf(ctx, sizeof ctx, "송신 완료 확인 #%d", k);
			if (ocall(0xF9, 0x8851, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			bad += after_ocall(ctx);
			can_comm_tx_confirm(0);
			counts[3]++;
		} else if (op < 95) {
			snprintf(ctx, sizeof ctx, "시작 요청 #%d", k);
			if (ocall(0xF9, 0x883F, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			bad += after_ocall(ctx);
			can_comm_start_req();
			counts[4]++;
		} else if (op < 98) {
			snprintf(ctx, sizeof ctx, "정지 요청 #%d", k);
			if (ocall(0xF9, 0x8845, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			bad += after_ocall(ctx);
			can_comm_stop_req();
			counts[5]++;
		} else {
			snprintf(ctx, sizeof ctx, "초기화 #%d", k);
			if (ocall(0xF9, 0x87ED, 0, 0, NULL, 0, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
			bad += after_ocall(ctx);
			can_comm_init();
			counts[6]++;
		}
		bad += ram_diff(ctx) + calls_diff(ctx) + frames_diff(ctx) + bgnd_diff(ctx);
		if (bad) TEST_FAIL_MESSAGE(ctx);
	}
	/* 동작 상태로 돌려 둔다 */
	emu_write_global(e, G(0x351F), 3); emu_write_global(e, G(0x351E), 0); emu_write_global(e, G(0x3518), 0);
	emu_write_global(e, G(0x3716), (uint8_t)((emu_read_global(e, G(0x3716)) | 1) & ~2));
	printf("통신 감시: 상태 값이 2·3·4 밖이라 제자리 루프로 간 감시 %d 번 (C 는 spas_hang 에서 돌아오지 않음)\n", hangs);
	TEST_ASSERT_TRUE(hangs > 0);
	printf("통신 감시: 감시 %d, 오류 ISR %d, 버스 오프 %d, 완료 확인 %d, 시작 %d, 정지 %d, 초기화 %d 회 같음 (상태 2/3/4/기타 %d/%d/%d/%d)\n",
	       counts[0], counts[1], counts[2], counts[3], counts[4], counts[5], counts[6], states[2], states[3], states[4],
	       states[0] + states[1] + states[5] + states[6] + states[7]);
}

/* C 쪽 연결: hal 이 버스 오프가 되면 송신이 멈추고, 재초기화로 복구되고, 감시 5번 뒤 다시 나간다 */
static void test_bus_off_scenario(void)
{
	hal_pc_reset();
	ext_stub_reset();
	cold_boot();
	spas_start();
	uint32_t last390 = 0, gap_max = 0, n390 = 0, off_at = 0, first_after = 0;
	for (uint32_t ms = 0; ms < 2000; ms++) {
		if (ms == 1000) { hal_pc_can_set_state(HAL_CAN_BUS_OFF); off_at = ms; }
		if (ms == 1025) {          /* 송신 재허가 대기(상태 4) 중 한 번 더: F9:881F 는 무시하고 MSCAN 자동 복구(BORM=0)로 나온다 */
			TEST_ASSERT_EQUAL_UINT8(4, can_comm.state);
			hal_pc_can_set_state(HAL_CAN_BUS_OFF);
		}
		spas_tick(hal_tick_ms());
		if (ms == 1000) {
			TEST_ASSERT_EQUAL_INT(HAL_CAN_ACTIVE, hal_can_status(NULL));   /* FD:422C 재초기화 = 복구 */
			TEST_ASSERT_EQUAL_UINT8(0, can_drv.ctl & 1);                     /* 송신 금지 */
			TEST_ASSERT_EQUAL_UINT8(1, can_comm.recovering);
		}
		hal_pc_advance_ms(1);
		hal_can_frame f;
		uint32_t t;
		while (hal_pc_can_take_tx(&f, &t)) {
			if (f.id != 0x390) continue;
			if (n390++ && t - last390 > gap_max) gap_max = t - last390;
			if (t > off_at && off_at && !first_after) first_after = t;
			last390 = t;
		}
	}
	printf("버스 오프(1000 ms): 390 다시 나감 %u ms, 최대 간격 %u ms, 회복 표시 %u, 상태 %u\n", first_after, gap_max,
	       can_comm.recovering, can_comm.state);
	TEST_ASSERT_EQUAL_UINT8(3, can_comm.state);
	TEST_ASSERT_EQUAL_UINT8(0, can_comm.recovering);
	TEST_ASSERT_TRUE(first_after >= off_at + 40 && first_after <= off_at + 80);   /* 감시 5번(50 ms) 뒤 첫 slot7 */
	TEST_ASSERT_EQUAL_INT(HAL_CAN_ACTIVE, hal_can_status(NULL));
}

/* ------------------------------------------------------------ 시험 6: 송신 시각 (원본 전체 실행 ↔ spas_tick) */

#define TT_TICKS 800
typedef struct { uint16_t n; uint16_t t[TT_TICKS]; uint8_t dlc_bad; } tx_times;

static void times_add(tx_times *x, uint16_t t, uint8_t dlc) { if (x->n < TT_TICKS) x->t[x->n++] = t; if (dlc != 8) x->dlc_bad = 1; }

static void times_print(const char *who, uint32_t id, const tx_times *x)
{
	int hist[16] = { 0 };
	for (int i = 1; i < x->n; i++) { int d = x->t[i] - x->t[i - 1]; hist[d < 15 ? d : 15]++; }
	printf("  %s %03X: %u 건, 첫 틱 %u, 간격", who, id, x->n, x->n ? x->t[0] : 0);
	for (int d = 0; d < 16; d++) if (hist[d]) printf(" %d틱×%d", d, hist[d]);
	printf(" | 앞:");
	for (int i = 0; i < x->n && i < 6; i++) printf(" %u", x->t[i]);
	printf("\n");
}

static void test_tx_timing(void)
{
	static tx_times o390, o505, c390, c505;
	emu_t *e2 = emu_create(pf, df);
	for (uint16_t t = 0; t < TT_TICKS; t++) {
		emu_run_ticks(e2, 1, 100000000ull);
		emu_can_frame f;
		while (emu_can_pop_tx(e2, &f, NULL)) {
			if (f.id == 0x390) times_add(&o390, t, f.dlc);
			if (f.id == 0x505) times_add(&o505, t, f.dlc);
		}
	}
	emu_destroy(e2);
	hal_pc_reset();
	ext_stub_reset();
	cold_boot();
	spas_start();
	/* 원본은 첫 틱 시각을 정한 바로 뒤 슬롯 4 를 돌고, 그 사이 TCNT 가 흘러 곧바로 첫 틱이 된다(test_sched_run: 4 0 5 6 …).
	 * hal_pc 의 시계는 코드가 도는 동안 멈춰 있으므로 그 시간을 여기서 흘려 준다 */
	TEST_ASSERT_EQUAL_UINT8(4, sched_step());
	hal_pc_advance_us(2);
	uint8_t cnt_prev = 0;
	int cnt_ok = 1, sum_ok = 1;
	for (uint32_t ms = 0; ms < TT_TICKS * 5u; ms++) {
		spas_tick(hal_tick_ms());
		hal_pc_advance_ms(1);
		hal_can_frame f;
		uint32_t t;
		while (hal_pc_can_take_tx(&f, &t)) {
			if (f.id == 0x390) {
				if (c390.n && f.data[4] != (uint8_t)(cnt_prev + 1)) cnt_ok = 0;
				cnt_prev = f.data[4];
				if (f.data[7] != can_sum(f.data, 8)) sum_ok = 0;
				times_add(&c390, (uint16_t)(t / 5), f.dlc);
			}
			if (f.id == 0x505) times_add(&c505, (uint16_t)(t / 5), f.dlc);
		}
	}
	times_print("원본", 0x390, &o390); times_print("C   ", 0x390, &c390);
	times_print("원본", 0x505, &o505); times_print("C   ", 0x505, &c505);
	/* 원본의 첫 프레임은 켠 직후 슬롯 7·8 이 처음 도는 때다. 거기서부터 틱이 하나하나 같아야 한다 (앞의 차이 = 부트로더와 초기화 시간) */
	uint16_t off = (uint16_t)(o390.t[0] - c390.t[0]);
	int n3 = o390.n < c390.n ? o390.n : c390.n, n5 = o505.n < c505.n ? o505.n : c505.n;
	TEST_ASSERT_INT_WITHIN(2, o390.n, c390.n);
	TEST_ASSERT_INT_WITHIN(1, o505.n, c505.n);
	for (int i = 0; i < n3; i++) TEST_ASSERT_EQUAL_UINT16(o390.t[i], c390.t[i] + off);
	for (int i = 0; i < n5; i++) TEST_ASSERT_EQUAL_UINT16(o505.t[i], c505.t[i] + off);
	TEST_ASSERT_TRUE(cnt_ok);
	TEST_ASSERT_TRUE(sum_ok);
	TEST_ASSERT_FALSE(o390.dlc_bad || c390.dlc_bad || o505.dlc_bad || c505.dlc_bad);
}

/* ------------------------------------------------------------ 시험 8: 진단 (ISO-TP F6:922E–9C1E, 서비스 F5:B2D9–BDE8, F6 세션)
 * 원본을 새로 켜 틱 120 까지 돌린 상태(기본 세션)에서 시작한다. 사례마다 원본 RAM(1000–3CFF)과 CAN 레지스터를 되돌리고,
 * 10 ms 단계마다 (시험기 프레임 → FD:4711) → (감시 F4:9D9D + F6:A38D) → (송신 끝 FD:4872, 보낼 것이 있는 동안)
 * 을 원본과 C 에 똑같이 넣어 동작마다 RAM·바깥 호출·송신 프레임(단계 = 시각)·BGND·제자리 루프를 비교한다.
 * 시험기는 원본이 보낸 7B9 프레임을 보고 흐름 제어·연속 프레임을 보낸다. */

static void test_diag_tables(void)
{
	for (unsigned i = 0; i < sizeof diag_rom; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(DIAG_ROM_BASE + i))[0], diag_rom[i]);
	for (int i = 0; i < 25; i++) TEST_ASSERT_EQUAL_HEX32(fdp((uint16_t)(0x71EB + 10 * i)), diag_handler_orig[i]);
	for (int i = 0; i < 3; i++) TEST_ASSERT_EQUAL_HEX32(fdp((uint16_t)(0x71D9 + 4 * i)), diag_callback_orig[i]);
	/* 1A 21 3B 와 대역으로 둔 처리기의 원본 주소 */
	static const struct { int i; diag_handler h; uint32_t g; } st[] = {
		{ 9, diag_h_1a, 0x7E45B5 }, { 11, diag_h_21, 0x7DF74D }, { 23, diag_h_3b, 0x7D8894 },
		{ 13, diag_h_27, 0x7DA08A }, { 18, diag_h_30, 0x7DA1B8 },
	};
	for (unsigned k = 0; k < sizeof st / sizeof st[0]; k++) {
		TEST_ASSERT_TRUE(diag_handlers[st[k].i] == st[k].h);
		TEST_ASSERT_EQUAL_HEX32(st[k].g, diag_handler_orig[st[k].i]);
	}
}

#define DS_LO 0x1000u
#define DS_HI NV_IMG_HI
typedef struct { uint8_t ram[DS_HI - DS_LO]; uint8_t reg[0x40]; uint8_t g[0x2000]; uint8_t dfl[HAL_NV_SIZE]; } dsnap;
static void nv_load(void);
static int nv_diff(const char *ctx, int full);
static void snap_save(dsnap *s) { emu_read_block(e, G(DS_LO), s->ram, sizeof s->ram); emu_read_block(e, 0x140, s->reg, sizeof s->reg); emu_read_block(e, 0x0FA000u, s->g, sizeof s->g); emu_read_block(e, 0x100000u, s->dfl, sizeof s->dfl); }
static void snap_load(const dsnap *s)
{
	emu_write_block(e, G(DS_LO), s->ram, sizeof s->ram);
	emu_write_block(e, 0x140, s->reg, sizeof s->reg);
	emu_write_block(e, 0x0FA000u, s->g, sizeof s->g);
	emu_write_block(e, 0x100000u, s->dfl, sizeof s->dfl);
	nv_load();
	drain_tx();
}
static uint8_t eb(uint16_t a) { return emu_read_global(e, G(a)); }
static uint16_t ew(uint16_t a) { return (uint16_t)(eb(a) << 8 | eb((uint16_t)(a + 1))); }

static uint8_t d_first[4][8];   /* 사례에서 원본이 처음 보낸 7B9 프레임들 (표본 출력) */
static int d_nfirst;
static int d_ops, d_hangs, d_frames_rx, d_long, d_cases;
static uint32_t d_hang_at[8];

static void dprep(void)
{
	stubs_reset();
	emu_write_global(e, 0x146, 0x07);   /* 송신 버퍼 셋 다 빔 (버스가 바로 보낸다) */
	c_from_emu();
}

typedef struct { uint8_t page; uint16_t addr; uint16_t d; } ostep;

static void hole_fill(void);       /* id_cases.inc */
/* 원본 함수들을 차례로 부르고(제자리 루프면 거기서 멈춤) 같은 일을 하는 C 함수를 부른 뒤 비교한다 */
static int dop(const char *ctx, const ostep *os, int nos, void (*cfn)(void), int *hung)
{
	int bad = 0, oh = 0;
	on = 0;
	for (int i = 0; i < nos && !oh; i++) {
		emu_regs out;
		int r = ocall(os[i].page, os[i].addr, os[i].d, 0, NULL, 0, &out);
		bad += after_ocall(ctx);
		collect_o_append();
		if (r == EMU_CALL_HALTED) {          /* 자기 자신으로 가는 분기: 워치독 리셋 대기 */
			uint32_t g = 0x400000u | (uint32_t)out.ppage << 14 | (out.pc & 0x3FFFu);
			call c = { EXT_F4_AC9B, g, g == 0x7D2C99 ? out.b : 0 };
			if (on < EXT_LOG_MAX) ocalls[on++] = c;
			oh = 1;
		} else if (r != EMU_CALL_RETURNED) {
			printf("  [%s] 원본 %02X:%04X 실행 실패 %d\n", ctx, os[i].page, os[i].addr, r);
			bad++;
		}
	}
	hole_fill();
	jmp_buf jb;
	volatile int ch = 0;
	ext_stub_hang_escape(&jb);
	if (setjmp(jb) == 0) cfn();
	else ch = 1;
	ext_stub_hang_escape(NULL);
	if (oh != ch) { printf("  [%s] 제자리 루프: 원본 %d, C %d\n", ctx, oh, ch); bad++; }
	collect_c();
	bad += calls_cmp(ctx) + ram_diff(ctx) + frames_diff(ctx) + bgnd_diff(ctx) + nv_diff(ctx, 0);
	if (oh) d_hang_at[d_hangs & 7] = ocalls[on - 1].a;
	d_hangs += oh;
	*hung = oh;
	d_ops++;
	return bad;
}

static hal_can_frame d_rx;
static void c_rx(void) { d_rx.tcnt = ext_stub_tcnt_take(); can_drv_rx(&d_rx); rx_split(); }
static void c_nv(void) { nv_main(); }
static void c_sup(void) { can_net_supervise(); diag_periodic(); }   /* spas.c task_supervise 의 NV 다음 */
static int d_nv_hold;       /* 이 단계 수 동안 NV 관리자를 돌리지 않고 블록 0 요청을 남겨 둔다 */
static int nv_step(const char *ctx, int *hung)
{
	static const ostep nm = { 0xF6, 0xBDC9, 0 };
	if (d_nv_hold > 0) { d_nv_hold--; emu_write_global(e, G(NV_JB(0, 0)), 4); return 0; }
	dprep();
	tr_hi = TR_TCNT;
	nv_g_touched = 1;
	int bad = dop(ctx, &nm, 1, c_nv, hung);
	tr_hi = TR_RAM;
	return bad;
}
static void c_txdone(void) { can_drv_tx_done(1); }
static void c_respond(void) { diag_respond(); }

static int (*d_slots)(const char *ctx);   /* 있으면 단계마다 감시 뒤에 부른다: 나머지 슬롯 (nv_cases.inc 의 시나리오) */
/* 10 ms 한 단계. frame 이 있으면 먼저 받는다 */
static int dstep(const char *ctx, const uint8_t *frame, uint16_t id, int *hung)
{
	int bad = 0;
	*hung = 0;
	nseen = 0;
	if (frame) {
		dprep();
		emu_write_global(e, 0x160, (uint8_t)(id >> 3));
		emu_write_global(e, 0x161, (uint8_t)(id << 5));
		for (int i = 0; i < 8; i++) emu_write_global(e, 0x164 + i, frame[i]);
		emu_write_global(e, 0x16C, 8);
		d_rx = (hal_can_frame){ .id = id, .dlc = 8 };
		memcpy(d_rx.data, frame, 8);
		static const ostep o = { 0xFD, 0x4711, 0 };
		bad += dop(ctx, &o, 1, c_rx, hung);
		d_frames_rx++;
		if (*hung || bad) return bad;
	}
	bad += nv_step(ctx, hung);
	dprep();
	static const ostep sup[2] = { { 0xF4, 0x9D9D, 0 }, { 0xF6, 0xA38D, 0 } };
	bad += dop(ctx, sup, 2, c_sup, hung);
	for (int k = 0; k < 4 && !*hung && !bad && eb(0x3729) != 0xFF; k++) {
		dprep();
		static const ostep td = { 0xFD, 0x4872, 1 };
		bad += dop(ctx, &td, 1, c_txdone, hung);
	}
	if (d_slots && !*hung && !bad) bad += d_slots(ctx);
	return bad;
}

typedef struct { int step; uint16_t id; uint8_t d[8]; } rawf;
typedef struct {
	char name[48];
	uint16_t id;                 /* 요청 주소 7B1/7DF */
	const uint8_t *req[3];       /* 차례로 보낼 요청 (앞 요청이 끝나 조용해지면 다음) */
	uint16_t n[3];
	int nreq;
	int gap;                     /* 요청 사이 쉬는 단계 */
	uint16_t ff_len;             /* 0 이 아니면 FF 길이 칸을 이 값으로 */
	int bad_sn_at, stop_at;      /* 이 번호의 CF 를 틀린 SN 으로 / 이 번호부터 안 보냄 (-1 없음) */
	uint8_t fc[4][3];            /* 원본 FF 에 돌려줄 흐름 제어 (차례로, 마지막 반복) */
	int nfc;                     /* 0 = 흐름 제어를 보내지 않음 */
	uint16_t long_rsp;           /* 응답 없이 돌아온 처리기(27 짝수) 뒤 응답 길이(F5:BA13 을 부른다) */
	uint8_t rsp_sess;            /* 0 아니면 긴 응답을 만들 때 세션을 이 값으로 바꾼다 (27 은 90 에서만 받는다) */
	int nv_busy;                 /* 이 단계까지 NV 관리자를 돌리지 않고 블록 0 쓰기 요청을 남겨 둔다 (E7:80CF 가 0) */
	rawf raw[4];                 /* 정해진 단계에 그대로 넣는 프레임 */
	int nraw;
	int steps;
} dcase;

static void dcase_init(dcase *c, const char *name, uint16_t id, int steps)
{
	memset(c, 0, sizeof *c);
	snprintf(c->name, sizeof c->name, "%s", name);
	c->id = id;
	c->steps = steps;
	c->bad_sn_at = c->stop_at = -1;
	c->nfc = 1;
	c->fc[0][0] = 0x30; c->fc[0][1] = 0x08; c->fc[0][2] = 0x14;
}

static int idle_now(void)
{
	return eb(0x2D0E) == 0 && eb(0x2E62) <= 1 && eb(0x2E67) <= 1 && eb(0x2E5D) == 0xFF && eb(0x3729) == 0xFF;
}

/* 사례 하나. 0 = 같음. hung_out = 제자리 루프로 끝남 */
static int run_case(const dcase *c, const dsnap *from, dsnap *save_to, int *hung_out)
{
	if (from) snap_load(from);
	d_nv_hold = c->nv_busy;
	int bad = 0, hung = 0, ri = 0, pos = 0, sn = 0, cf_no = 0, sending = 0, wait_fc = 0, bs = 0, bs_left = 0;
	int pend_fc = 0, fc_i = 0, cur_bs = 0, rx_cf = 0, quiet = 0, gap = 0, injected = 0, ecu_rx_mf = 0;
	const uint8_t *rq = NULL;
	uint16_t rn = 0;
	char ctx[96];
	d_cases++;
	d_nfirst = 0;
	for (int st = 0; st < c->steps && !hung && !bad; st++) {
		uint8_t f[8];
		memset(f, 0x55, 8);
		uint16_t fid = c->id;
		int have = 0;
		for (int k = 0; k < c->nraw; k++)
			if (c->raw[k].step == st) { memcpy(f, c->raw[k].d, 8); fid = c->raw[k].id; have = 1; }
		if (have) {
		} else if (pend_fc) {
			int k = fc_i < c->nfc ? fc_i : c->nfc - 1;
			memcpy(f, c->fc[k], 3);
			cur_bs = c->fc[k][1];
			rx_cf = 0;
			fc_i++;
			pend_fc = (c->fc[k][0] & 0x0F) == 1;     /* 기다림 뒤에는 다음 흐름 제어 */
			fid = c->id == 0x7DF ? 0x7B1 : c->id;
			have = 1;
		} else if (sending && !wait_fc) {
			if (cf_no == c->stop_at) sending = 0;
			else {
				f[0] = (uint8_t)(0x20 | (sn & 0x0F));
				if (cf_no == c->bad_sn_at) f[0] = (uint8_t)(0x20 | ((sn + 1) & 0x0F));
				for (int i = 0; i < 7; i++) f[1 + i] = pos + i < rn ? rq[pos + i] : 0x55;
				pos += 7; sn++; cf_no++; have = 1;
				if (pos >= rn) sending = 0;
				else if (bs && --bs_left == 0) wait_fc = 1;
			}
		} else if (!sending && !wait_fc && ri < c->nreq && gap <= 0 && (st == 0 || quiet >= 2)) {
			rq = c->req[ri]; rn = c->n[ri]; ri++;
			if (rn <= 7) {
				f[0] = (uint8_t)rn;
				memcpy(f + 1, rq, rn);
			} else {
				uint16_t L = c->ff_len ? c->ff_len : rn;
				f[0] = (uint8_t)(0x10 | ((L >> 8) & 0x0F));
				f[1] = (uint8_t)L;
				memcpy(f + 2, rq, 6);
				pos = 6; sn = 1; cf_no = 0;
				sending = c->id == 0x7B1;
				wait_fc = sending;
			}
			have = 1;
			gap = c->gap;
			quiet = 0;
		}
		snprintf(ctx, sizeof ctx, "%s 단계 %d", c->name, st);
		bad += dstep(ctx, have ? f : NULL, fid, &hung);
		if (hung || bad) break;
		if (gap > 0) gap--;
		/* 처리기 대역이 응답 없이 돌아온 뒤: 긴 응답을 만든다 */
		if (c->long_rsp && !injected && eb(0x2D0E) == 4 && (eb(0x2D11) & 4)) {
			injected = 1;
			if (c->rsp_sess) emu_write_global(e, G(0x2D03), (uint8_t)((eb(0x2D03) & ~0x1F) | c->rsp_sess));
			d_long++;
			uint16_t p = ew((uint16_t)(ew(0x2D0C) + 0xA));
			for (int i = 1; i < c->long_rsp && p + i < 0x2E14; i++) emu_write_global(e, G(p + i), (uint8_t)(i * 7 + 3));
			emu_write_global(e, G(0x2CF9), (uint8_t)((c->long_rsp - 2) >> 8));
			emu_write_global(e, G(0x2CFA), (uint8_t)(c->long_rsp - 2));
			dprep();
			static const ostep rs = { 0xF5, 0xBA13, 0 };
			snprintf(ctx, sizeof ctx, "%s 긴 응답", c->name);
			bad += dop(ctx, &rs, 1, c_respond, &hung);
			if (hung || bad) break;
		}
		int got = 0;
		for (int k = 0; k < nseen; k++) {
			if (seen[k].id != 0x7B9) continue;
			got = 1;
			if (d_nfirst < 4) memcpy(d_first[d_nfirst++], seen[k].data, 8);
			uint8_t pci = seen[k].data[0] >> 4;
			if (pci == 1) { ecu_rx_mf = 1; if (c->nfc) pend_fc = 1; }
			else if (pci == 2 && ecu_rx_mf) { rx_cf++; if (cur_bs && rx_cf == cur_bs && c->nfc) pend_fc = 1; }
			else if (pci == 3 && sending) {
				uint8_t fs = seen[k].data[0] & 0x0F;
				if (fs == 0) { wait_fc = 0; bs = seen[k].data[1]; bs_left = bs; }
				else if (fs != 1) sending = wait_fc = 0;
			}
		}
		if (!got && !have && !sending && !pend_fc && idle_now()) quiet++;
		else quiet = 0;
		if (ri >= c->nreq && quiet >= 3 && c->steps < 400) break;
	}
	if (hung_out) *hung_out = hung;
	if (save_to && !hung) snap_save(save_to);
	if (bad) printf("  사례 %s 다름\n", c->name);
	return bad;
}

static uint8_t rom_sid_row(uint8_t sid)
{
	if ((sid & 0x40) || sid > 0x3E) return 0x16;
	return diag_rom[0x7100 - DIAG_ROM_BASE + sid];
}

static dsnap ds1, ds90, dsfa;

static void test_diag(void)
{
	emu_t *keep = e;
	e = emu_create(pf, df);
	emu_run_ticks(e, 200, 1000000000ull);     /* NV 준비는 틱 136, 사양 값은 151 */
	nv_load();
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	d_ops = d_hangs = d_frames_rx = d_long = d_cases = 0;
	frames_sent = 0;
	snap_save(&ds1);
	TEST_ASSERT_EQUAL_HEX8(1, eb(0x2D03) & 0x1F);
	dcase c;
	int hung, fails = 0;
	static const uint8_t r1090[] = { 0x10, 0x90 }, r10fa[] = { 0x10, 0xFA };
	/* 세션 스냅숏 */
	dcase_init(&c, "10 90", 0x7B1, 60); c.req[0] = r1090; c.n[0] = 2; c.nreq = 1;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds1, &ds90, &hung));
	TEST_ASSERT_EQUAL_HEX8(4, eb(0x2D03) & 0x1F);
	dcase_init(&c, "10 FA", 0x7B1, 60); c.req[0] = r10fa; c.n[0] = 2; c.nreq = 1;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds1, &dsfa, &hung));
	TEST_ASSERT_EQUAL_HEX8(0x10, eb(0x2D03) & 0x1F);

	/* 1) 세션 × 주소 × SID 00–FF × 꼬리 */
	static const uint8_t tails[][3] = { { 0 }, { 1, 0x00 }, { 1, 0x01 }, { 1, 0x02 }, { 1, 0x03 }, { 1, 0x04 }, { 1, 0x80 },
	                                    { 1, 0x81 }, { 1, 0x85 }, { 1, 0x90 }, { 1, 0xFA }, { 1, 0xFF }, { 2, 0x01, 0x00 }, { 2, 0x00, 0x00 } };
	const dsnap *sess[3] = { &ds1, &ds90, &dsfa };
	static const char *sname[3] = { "기본", "90", "FA" };
	int n_sid = 0, sid_hang = 0;
	for (int si = 0; si < 3; si++)
		for (int ai = 0; ai < 2; ai++)
			for (int sid = 0; sid < 256; sid++) {
				int known = rom_sid_row((uint8_t)sid) < 0x16;
				if (sid == 0) { printf("  %s %03X 시작 (%.1f s)\n", sname[si], ai ? 0x7DF : 0x7B1, (double)clock() / CLOCKS_PER_SEC); fflush(stdout); }
				for (unsigned t = 0; t < (known ? sizeof tails / sizeof tails[0] : 2); t++) {
					uint8_t rq[3] = { (uint8_t)sid, tails[t][1], tails[t][2] };
					dcase_init(&c, "", ai ? 0x7DF : 0x7B1, 40);
					snprintf(c.name, sizeof c.name, "%s %03X %02X+%u(%02X)", sname[si], c.id, sid, tails[t][0], tails[t][1]);
					c.req[0] = rq; c.n[0] = (uint16_t)(1 + tails[t][0]); c.nreq = 1;
					if (run_case(&c, sess[si], NULL, &hung)) fails++;
					sid_hang += hung;
					n_sid++;
					if (fails > 3) TEST_FAIL_MESSAGE("SID 전수 비교 다름");
				}
			}
	printf("(%.1f s) ", (double)clock() / CLOCKS_PER_SEC);
	printf("진단 SID 전수: 사례 %d 개 같음 (제자리 루프로 끝남 %d: 11 01 등)\n", n_sid, sid_hang);
	if (fails) TEST_FAIL_MESSAGE("SID 전수 비교 다름");
	/* 표본: notes/diag_map.md 4절 표와 눈으로 맞춰 본다 */
	static const uint8_t smp[][3] = { { 2, 0x10, 0x90 }, { 2, 0x10, 0x04 }, { 2, 0x10, 0x85 }, { 1, 0x10 }, { 2, 0x3E, 0x00 }, { 2, 0x3E, 0x80 },
	                                  { 2, 0x22, 0x01 }, { 2, 0x2E, 0x01 }, { 2, 0x31, 0x01 }, { 2, 0x11, 0x01 }, { 2, 0x28, 0x01 }, { 1, 0x99 } };
	for (int si = 0; si < 3; si++) {
		printf("  %-4s:", sname[si]);
		for (unsigned q = 0; q < sizeof smp / sizeof smp[0]; q++) {
			dcase_init(&c, "표본", 0x7B1, 40);
			c.req[0] = smp[q] + 1; c.n[0] = smp[q][0]; c.nreq = 1;
			TEST_ASSERT_EQUAL_INT(0, run_case(&c, sess[si], NULL, &hung));
			printf(" [%02X%s%02X →", smp[q][1], smp[q][0] > 1 ? " " : "", smp[q][0] > 1 ? smp[q][2] : 0);
			for (int k = 0; k < d_nfirst && k < 2; k++) {
				for (int i = 1; i <= (d_first[k][0] & 0x0F) && i < 8; i++) printf(" %02X", d_first[k][i]);
				if (k + 1 < d_nfirst && k < 1) printf(",");
			}
			printf("]");
		}
		printf("\n");
	}

	/* 2) 세션 시간 초과·유지·85·28/29 */
	static const uint8_t r3e00[] = { 0x3E, 0x00 }, r3e80[] = { 0x3E, 0x80 }, r1085[] = { 0x10, 0x85 }, r2801[] = { 0x28, 0x01 },
	                     r2802[] = { 0x28, 0x02 }, r2901[] = { 0x29, 0x01 }, r2902[] = { 0x29, 0x02 }, r1101[] = { 0x11, 0x01 },
	                     r1081[] = { 0x10, 0x81 }, r20[] = { 0x20 };
	dcase_init(&c, "S3 90", 0x7B1, 520);
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds90, NULL, &hung));
	TEST_ASSERT_EQUAL_HEX8(1, eb(0x2D03) & 0x1F);
	dcase_init(&c, "S3 FA", 0x7B1, 520);
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &dsfa, NULL, &hung));
	TEST_ASSERT_EQUAL_HEX8(1, eb(0x2D03) & 0x1F);
	dcase_init(&c, "S3 유지 3E 00", 0x7B1, 900); c.req[0] = c.req[1] = c.req[2] = r3e00; c.n[0] = c.n[1] = c.n[2] = 2; c.nreq = 3; c.gap = 300;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds90, NULL, &hung));
	dcase_init(&c, "S3 유지 3E 80 기능", 0x7DF, 700); c.req[0] = c.req[1] = r3e80; c.n[0] = c.n[1] = 2; c.nreq = 2; c.gap = 400;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds90, NULL, &hung));
	TEST_ASSERT_EQUAL_HEX8(4, eb(0x2D03) & 0x1F);
	/* 경계: 스냅숏의 남은 S3 (단계마다 1, 0 이 되는 단계에서 기본 세션) */
	uint16_t rem = (uint16_t)(ds90.ram[0x2D06 - DS_LO] << 8 | ds90.ram[0x2D07 - DS_LO]);
	printf("세션 90 스냅숏 남은 S3 %u 단계 (다시 채움 %u)\n", rem, ds90.ram[0x2D04 - DS_LO] << 8 | ds90.ram[0x2D05 - DS_LO]);
	TEST_ASSERT_TRUE(rem > 480 && rem <= 500);
	dcase_init(&c, "S3 경계 앞", 0x7B1, rem - 1);
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds90, NULL, &hung));
	TEST_ASSERT_EQUAL_HEX8(4, eb(0x2D03) & 0x1F);
	dcase_init(&c, "S3 경계", 0x7B1, rem);
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds90, NULL, &hung));
	TEST_ASSERT_EQUAL_HEX8(1, eb(0x2D03) & 0x1F);
	for (int ai = 0; ai < 2; ai++) {
		dcase_init(&c, ai ? "85 기능 → 부트" : "85 물리 → 부트", ai ? 0x7DF : 0x7B1, 200); c.req[0] = r1085; c.n[0] = 2; c.nreq = 1;
		TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds1, NULL, &hung));
		TEST_ASSERT_EQUAL_INT(1, hung);
		TEST_ASSERT_EQUAL_HEX32(0x7DA3CA, d_hang_at[(d_hangs - 1) & 7]);
		TEST_ASSERT_EQUAL_HEX16(0xA5A5, ew(0x1000));
		dcase_init(&c, ai ? "85 두 번 기능" : "85 두 번 물리", ai ? 0x7DF : 0x7B1, 80); c.req[0] = c.req[1] = r1085; c.n[0] = c.n[1] = 2; c.nreq = 2;
		TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ds90, NULL, &hung));
		dcase_init(&c, "85 80CF 늦게", ai ? 0x7DF : 0x7B1, 200); c.req[0] = r1085; c.n[0] = 2; c.nreq = 1; c.nv_busy = 20;
		TEST_ASSERT_EQUAL_INT(0, run_case(&c, &dsfa, NULL, &hung));
	}
	const uint8_t *seqs[][3] = { { r2801, r2901 }, { r2802, r2902 }, { r2801, r2801, r2901 }, { r2901, r2801, r1081 }, { r2801, r20 },
	                             { r1101 }, { r2801, r1101 } };
	static const int nseq[] = { 2, 2, 3, 3, 2, 1, 2 };
	for (int si = 0; si < 3; si++)
		for (int ai = 0; ai < 2; ai++)
			for (unsigned q = 0; q < sizeof nseq / sizeof nseq[0]; q++) {
				dcase_init(&c, "", ai ? 0x7DF : 0x7B1, 120);
				snprintf(c.name, sizeof c.name, "%s %03X 차례 %u", sname[si], c.id, q);
				for (int k = 0; k < nseq[q]; k++) { c.req[k] = seqs[q][k]; c.n[k] = seqs[q][k] == r20 ? 1 : 2; }
				c.nreq = nseq[q];
				TEST_ASSERT_EQUAL_INT(0, run_case(&c, sess[si], NULL, &hung));
			}

	/* 3) 여러 프레임 요청 (7B1): 길이, 틀린 SN, 끊김, FF 길이 칸 이상, 7DF 의 FF */
	static uint8_t big[300];
	static const uint8_t mf_sids[] = { 0x3B, 0x2E, 0x10, 0x31, 0x21, 0x99 };
	static const uint16_t mf_len[] = { 8, 13, 14, 20, 62, 63, 64, 200, 255 };
	int n_mf = 0;
	for (int si = 0; si < 3; si++)
		for (unsigned k = 0; k < sizeof mf_sids; k++)
			for (unsigned L = 0; L < sizeof mf_len / sizeof mf_len[0]; L++)
				for (int v = 0; v < 5; v++) {
					for (int i = 0; i < 300; i++) big[i] = (uint8_t)(i * 13 + 1);
					big[0] = mf_sids[k];
					big[1] = 0x01;
					dcase_init(&c, "", v == 4 ? 0x7DF : 0x7B1, 120);
					snprintf(c.name, sizeof c.name, "%s MF %02X 길이 %u 변형 %d", sname[si], mf_sids[k], mf_len[L], v);
					c.req[0] = big; c.n[0] = mf_len[L]; c.nreq = 1;
					if (v == 1) c.bad_sn_at = 1 + (int)(L % 3);
					if (v == 2) c.stop_at = 1 + (int)(L % 2);
					if (v == 3) c.ff_len = (uint16_t)((L & 1) ? 0x100 + L : L % 8);
					if (run_case(&c, sess[si], NULL, &hung)) TEST_FAIL_MESSAGE(c.name);
					n_mf++;
				}
	printf("(%.1f s) ", (double)clock() / CLOCKS_PER_SEC);
	printf("진단 여러 프레임 요청: 사례 %d 개 같음\n", n_mf);

	/* 4) 여러 프레임 응답: 처리기 대역 뒤 긴 응답, 시험기 흐름 제어 변형 */
	static const uint8_t fcs[][4][3] = {
		{ { 0x30, 0x08, 0x14 } }, { { 0x30, 0x00, 0x00 } }, { { 0x30, 0x01, 0x00 } }, { { 0x30, 0x08, 0xF5 } },
		{ { 0x30, 0x08, 0x7F } }, { { 0x30, 0x08, 0x80 } }, { { 0x30, 0x08, 0x0A } }, { { 0x30, 0x02, 0x09 } },
		{ { 0x31, 0x00, 0x00 }, { 0x30, 0x08, 0x14 } }, { { 0x31, 0, 0 }, { 0x31, 0, 0 }, { 0x31, 0, 0 }, { 0x30, 0x03, 0x00 } },
		{ { 0x32, 0x00, 0x00 } }, { { 0x3F, 0x00, 0x00 } }, { { 0x30, 0x08, 0xF0 } }, { { 0x30, 0x08, 0xFA } },
	};
	static const uint16_t lr[] = { 7, 8, 9, 20, 62, 63, 70, 200, 254 };
	static const uint8_t r2700[] = { 0x27, 0x00 }, r2704[] = { 0x27, 0x04, 0x00 }, r27fc[] = { 0x27, 0xFC, 0x12, 0x34 }, r1700[] = { 0x17, 0xFF, 0x00 };
	const uint8_t *lreq[] = { r2700, r27fc, r2704, r1700 };
	static const uint16_t lreqn[] = { 2, 4, 3, 3 };
	static dsnap fa90;                     /* 세션 FA 에서 27 을 받게 요청 때만 90 으로 둔다 */
	snap_load(sess[2]); emu_write_global(e, G(0x2D03), (uint8_t)((eb(0x2D03) & ~0x1F) | 4)); snap_save(&fa90);
	int n_lr = 0, l0 = d_long;
	for (int si = 0; si < 3; si++)
		for (unsigned q = 0; q < 4; q++)
			for (unsigned L = 0; L < sizeof lr / sizeof lr[0]; L++)
				for (unsigned v = 0; v <= sizeof fcs / sizeof fcs[0]; v++) {
					dcase_init(&c, "", 0x7B1, 260);
					snprintf(c.name, sizeof c.name, "%s 긴 응답 %02X 길이 %u FC %u", sname[si], lreq[q][0], lr[L], v);
					c.req[0] = lreq[q]; c.n[0] = lreqn[q]; c.nreq = 1; c.long_rsp = lr[L];
					if (si == 2 && q < 3) c.rsp_sess = 0x10;
					if (v == sizeof fcs / sizeof fcs[0]) c.nfc = 0;   /* 흐름 제어 없음 → 시간 초과 */
					else { memcpy(c.fc, fcs[v], sizeof c.fc); c.nfc = 1; for (int k = 1; k < 4; k++) if (fcs[v][k][0]) c.nfc = k + 1; }
					if (run_case(&c, c.rsp_sess ? &fa90 : sess[si], NULL, &hung)) TEST_FAIL_MESSAGE(c.name);
					n_lr++;
				}
	printf("(%.1f s) ", (double)clock() / CLOCKS_PER_SEC);
	printf("진단 여러 프레임 응답: 사례 %d 개 같음 (긴 응답을 만든 것 %d)\n", n_lr, d_long - l0);
	TEST_ASSERT_EQUAL_INT(810, d_long - l0);

	/* 5) 이상한 프레임 */
	static const rawf odd[][3] = {
		{ { 0, 0x7B1, { 0x00, 0x3E, 0x00 } } }, { { 0, 0x7B1, { 0x08, 0x3E, 0x00 } } }, { { 0, 0x7DF, { 0x08, 0x3E, 0x00 } } },
		{ { 0, 0x7DF, { 0x00, 0x3E } } }, { { 0, 0x7B1, { 0x30, 0x08, 0x14 } } }, { { 0, 0x7B1, { 0x21, 1, 2, 3 } } },
		{ { 0, 0x7DF, { 0x10, 0x0A, 0x3B } } }, { { 0, 0x7DF, { 0x30, 0, 0 } } }, { { 0, 0x7B1, { 0x40, 1 } } }, { { 0, 0x7B1, { 0xF2, 0x3E, 0 } } },
		{ { 0, 0x7B1, { 0x10, 0x0A, 0x3B, 1, 2, 3, 4, 5 } }, { 2, 0x7B1, { 0x02, 0x3E, 0x00 } } },
		{ { 0, 0x7B1, { 0x10, 0x0A, 0x3B, 1, 2, 3, 4, 5 } }, { 2, 0x7DF, { 0x02, 0x3E, 0x00 } } },
		{ { 0, 0x7B1, { 0x10, 0x0A, 0x3B, 1, 2, 3, 4, 5 } }, { 2, 0x7B1, { 0x10, 0x09, 0x2E, 1, 2, 3, 4, 5 } } },
		{ { 0, 0x7B1, { 0x02, 0x3E, 0x00 } }, { 0, 0x7B1, { 0x02, 0x3E, 0x00 } }, { 1, 0x7B1, { 0x02, 0x10, 0x90 } } },
		{ { 0, 0x7B1, { 0x02, 0x10, 0x90 } }, { 1, 0x7DF, { 0x02, 0x10, 0x81 } } },
		{ { 0, 0x7DF, { 0x02, 0x3E, 0x00 } }, { 1, 0x7DF, { 0x02, 0x3E, 0x00 } }, { 1, 0x7B1, { 0x02, 0x11, 0x01 } } },
	};
	for (int si = 0; si < 3; si++)
		for (unsigned q = 0; q < sizeof odd / sizeof odd[0]; q++) {
			dcase_init(&c, "", 0x7B1, 60);
			snprintf(c.name, sizeof c.name, "%s 이상 프레임 %u", sname[si], q);
			for (int k = 0; k < 3; k++) if (odd[q][k].id) c.raw[c.nraw++] = odd[q][k];
			if (run_case(&c, sess[si], NULL, &hung)) TEST_FAIL_MESSAGE(c.name);
		}
	/* 긴 응답 보내는 중 새 요청 */
	for (int si = 0; si < 3; si++)
		for (int k = 0; k < 4; k++) {
			dcase_init(&c, "", 0x7B1, 120);
			snprintf(c.name, sizeof c.name, "%s 응답 중 끼어들기 %d", sname[si], k);
			c.req[0] = r2700; c.n[0] = 2; c.nreq = 1; c.long_rsp = 100;
			if (si == 2) c.rsp_sess = 0x10;
			static const rawf in[4] = { { 4, 0x7B1, { 0x02, 0x3E, 0x00 } }, { 5, 0x7DF, { 0x02, 0x3E, 0x00 } },
			                            { 5, 0x7B1, { 0x10, 0x0A, 0x3B, 1, 2, 3, 4, 5 } }, { 6, 0x7B1, { 0x30, 0x08, 0x14 } } };
			c.raw[0] = in[k]; c.nraw = 1;
			if (run_case(&c, c.rsp_sess ? &fa90 : sess[si], NULL, &hung)) TEST_FAIL_MESSAGE(c.name);
		}

	/* 6) 무작위 프레임 */
	int fz_hang = 0;
	for (int round = 0; round < 60; round++) {
		dcase_init(&c, "", 0x7B1, 80);
		snprintf(c.name, sizeof c.name, "무작위 %d", round);
		snap_load(sess[round % 3]);
		static const uint8_t sids[] = { 0x10, 0x11, 0x20, 0x28, 0x29, 0x3E, 0x22, 0x2E, 0x31, 0x21, 0x3B, 0x27, 0x1A, 0x14, 0x30 };
		for (int st = 0; st < 80; st++) {
			uint8_t f[8];
			for (int i = 0; i < 8; i++) f[i] = (rnd() % 3) ? (uint8_t)rnd() : special();
			unsigned kind = rnd() % 10;
			if (kind < 3) { f[0] = (uint8_t)(1 + rnd() % 3); f[1] = sids[rnd() % sizeof sids]; }
			else if (kind < 4) f[0] = (uint8_t)(0x10 | (rnd() % 2)), f[2] = sids[rnd() % sizeof sids];
			else if (kind < 6) f[0] = (uint8_t)(0x20 | (rnd() & 0x0F));
			else if (kind < 7) f[0] = (uint8_t)(0x30 | (rnd() % 3));
			uint16_t id = (rnd() % 4) ? 0x7B1 : 0x7DF;
			char ctx[64];
			snprintf(ctx, sizeof ctx, "무작위 %d 단계 %d", round, st);
			int bad = dstep(ctx, (rnd() % 3) ? f : NULL, id, &hung);
			if (bad) TEST_FAIL_MESSAGE(ctx);
			if (hung) { fz_hang++; break; }
		}
	}
	printf("진단 무작위: 60 회 × 80 단계 같음 (제자리 루프 %d)\n", fz_hang);
	printf("진단: 사례 %d, 동작 %d, 받은 프레임 %d, 보낸 프레임 %d, 제자리 루프 %d 번 모두 같음\n", d_cases, d_ops, d_frames_rx, frames_sent, d_hangs);
	emu_destroy(e);
	e = keep;
	nv_load();
}

/* ------------------------------------------------------------ 시작 */

/* ------------------------------------------------------------ 시험 8: DEM (F0:A4CC–BFD8) */

static void test_dem_tables(void)
{
	for (uint32_t a = DEM_ROM_BASE; a < DEM_ROM_END; a++)
		TEST_ASSERT_EQUAL_HEX8(pf[0x20000 + (a & 0x3FFF)], dem_rom[a - DEM_ROM_BASE]);
	for (int f = 0; f < 8; f++)
		for (int k = 0; k < 4; k++) {
			const uint8_t *p = &pf[0x20000 + ((0xA3BC + 16 * f + 4 * k) & 0x3FFF)];
			uint32_t g = (p[0] | p[1]) ? (0x400000u | (uint32_t)p[2] << 14 | ((uint32_t)(p[0] << 8 | p[1]) & 0x3FFF)) : 0;
			TEST_ASSERT_EQUAL_HEX32(g, dem_fam_orig[f][k]);
		}
}

enum { DK_V, DK_EV, DK_R, DK_RB, DK_B, DK_XD, DK_RXD, DK_MXD, DK_P10, DK_P4 };
typedef struct { uint16_t addr; uint8_t kind; } dfn;
static const dfn dfns[] = {
	{ 0xBB30, DK_V }, { 0xBB92, DK_V }, { 0xBC28, DK_EV }, { 0xBCE2, DK_R }, { 0xBD6A, DK_RB }, { 0xBD72, DK_RB },
	{ 0xBD88, DK_RB }, { 0xBD9E, DK_RB }, { 0xBDB4, DK_RB }, { 0xBDBC, DK_RB }, { 0xBDD8, DK_RB }, { 0xBDF2, DK_P10 },
	{ 0xBE39, DK_P10 }, { 0xBE80, DK_B }, { 0xBEA1, DK_XD }, { 0xBEDC, DK_RXD }, { 0xBEE9, DK_MXD }, { 0xBEFA, DK_MXD },
	{ 0xBF0F, DK_V }, { 0xBF15, DK_V }, { 0xBF19, DK_V }, { 0xBF65, DK_V }, { 0xBF69, DK_RB }, { 0xBF99, DK_RB },
	{ 0xBFA6, DK_R }, { 0xBFAB, DK_P4 }, { 0xBFC1, DK_R }, { 0xBFC6, DK_V }, { 0xBFD0, DK_MXD }, { 0xBFD5, DK_B },
};
#define NDFN (sizeof dfns / sizeof dfns[0])

static uint32_t c_dem(uint16_t addr, uint8_t b, uint8_t st, uint32_t xd, uint8_t *out)
{
	switch (addr) {
	case 0xBB30: dem_init(); return 0;
	case 0xBB92: dem_periodic(); return 0;
	case 0xBC28: dem_report(b, st); return 0;
	case 0xBCE2: dem_reset_event(b); return 0;
	case 0xBD6A: return dem_state(b);
	case 0xBD72: return dem_bd72(b);
	case 0xBD88: return dem_bd88(b);
	case 0xBD9E: return dem_bd9e(b);
	case 0xBDB4: return dem_bdb4(b);
	case 0xBDBC: return dem_ff_saved(b);
	case 0xBDD8: return dem_ff_cycle(b);
	case 0xBDF2: dem_ff_first(b, out); return 0;
	case 0xBE39: dem_ff_conf(b, out); return 0;
	case 0xBE80: return dem_ff_count();
	case 0xBEA1: return dem_fault_mask();
	case 0xBEDC: return dem_row_mask(b);
	case 0xBEE9: dem_mask_set(xd); return 0;
	case 0xBEFA: dem_mask_clear(xd); return 0;
	case 0xBF0F: dem_enable(); return 0;
	case 0xBF15: dem_disable(); return 0;
	case 0xBF19: dem_nv_on(); return 0;
	case 0xBF65: dem_nv_off(); return 0;
	case 0xBF69: return dem_occurrence(b);
	case 0xBF99: return dem_priority(b);
	case 0xBFA6: dem_cycle(b); return 0;
	case 0xBFAB: dem_dtc(b, out); return 0;
	case 0xBFC1: dem_clear_row(b); return 0;
	case 0xBFC6: dem_clear_all(); return 0;
	case 0xBFD0: dem_clear_mask(xd); return 0;
	case 0xBFD5: return dem_bfd5();
	}
	return 0;
}

static int dem_ops;

/* NV 가 준비되지 않음·잠김·블록이 바쁨을 섞는다 (nv_read/nv_write 가 0 을 돌려주는 길) */
static void nv_mood(int ready, int lock)
{
	emu_write_global(e, G(NV_ST), ready ? 6 : (uint8_t)(rnd() % 6));
	emu_write_global(e, G(NV_LOCK), lock ? 1 : 0);
	for (int b = 0; b < 6; b++)
		if (eb(NV_COP) == 0) emu_write_global(e, G(NV_JB(b, 0)), 0);
}

static void dem_prep(void)
{
	stubs_reset();
}

static int dem_kind(uint16_t addr)
{
	for (unsigned i = 0; i < NDFN; i++) if (dfns[i].addr == addr) return dfns[i].kind;
	return -1;
}

/* 원본 F0 함수 하나와 C 를 부르고 돌려준 값·출력·RAM·대역 호출·BGND 를 비교한다 (RAM 은 이미 맞춰 둔 상태) */
static int dem_op(const char *ctx, uint16_t addr, uint8_t b, uint8_t st, uint32_t xd)
{
	int kind = dem_kind(addr);
	uint8_t args[3];
	int nargs = 0;
	uint16_t d = b, x = 0;
	if (kind == DK_EV) { args[0] = st; nargs = 1; }
	if (kind == DK_P10 || kind == DK_P4) {
		args[0] = (uint8_t)(SCRATCH >> 8); args[1] = (uint8_t)SCRATCH; args[2] = b; nargs = 3;
		for (int i = 0; i < 10; i++) emu_write_global(e, G(SCRATCH + i), 0xAA);
	}
	if (kind == DK_MXD) { d = (uint16_t)xd; x = (uint16_t)(xd >> 16); }
	emu_regs out;
	int bad = 0;
	if (addr == 0xBB92) { ramw_take(); tr_whole = 1; }   /* 접근이 65536 번을 넘을 때가 있다 */
	int r = ocall(0xF0, addr, d, x, nargs ? args : NULL, (size_t)nargs, &out);
	if (r != EMU_CALL_RETURNED) { printf("  [%s] 원본 F0:%04X 실행 실패 %d\n", ctx, addr, r); bad++; }
	bad += after_ocall(ctx);
	tr_whole = 0;
	uint8_t cb[10];
	memset(cb, 0xAA, sizeof cb);
	ext_stub_log_clear();
	uint32_t cv = c_dem(addr, b, st, xd, cb);
	uint32_t ov = (uint32_t)out.x << 16 | (uint32_t)out.a << 8 | out.b;
	if ((kind == DK_RB || kind == DK_B) && out.b != (uint8_t)cv) { printf("  [%s] 돌려준 값 원본 %02X, C %02X\n", ctx, out.b, (uint8_t)cv); bad++; }
	if ((kind == DK_XD || kind == DK_RXD) && ov != cv) { printf("  [%s] X:D 원본 %08X, C %08X\n", ctx, ov, cv); bad++; }
	if (kind == DK_P10 || kind == DK_P4)
		for (int i = 0; i < (kind == DK_P10 ? 10 : 4); i++)
			if (cb[i] != eb((uint16_t)(SCRATCH + i))) { printf("  [%s] 출력 %d: 원본 %02X, C %02X\n", ctx, i, eb((uint16_t)(SCRATCH + i)), cb[i]); bad++; break; }
	collect_calls();
	bad += calls_cmp(ctx) + ram_diff(ctx) + bgnd_diff(ctx) + nv_diff(ctx, 0);
	dem_ops++;
	return bad;
}

/* 원본 RAM 의 DEM 영역을 흔든다 (행 번호는 0–61 이나 FF: 원본도 표 밖 행은 다른 RAM 을 읽는다) */
static uint8_t rrow(void)
{
	if (rnd() % 4 == 0) return (uint8_t)(0x47 + rnd() % (DEM_ROWS - 0x47));   /* 앞 행 조건이 있는 행 49–60 과 그 앞 행 47 쪽을 더 자주 */
	return (uint8_t)(rnd() % DEM_ROWS);
}

/* 계수 값: 작은 값·아무 값, 또는 행 인자(+5/+6 을 계열 1·2·6 풀이로 읽은 값) 근처 (원본 함수를 거치지 않고 ROM 에서 바로 푼다) */
static uint16_t rcount(uint8_t r)
{
	const uint8_t *d = &pf[0x20000 + ((0x9E85 + 12 * r) & 0x3FFF)];
	uint16_t cand[5] = { (uint16_t)((d[1] & 7) << 8 | d[2]), (uint16_t)((d[1] & 0x0F) << 8 | d[2]),
	                     (uint16_t)(((d[0] & 0x0F) << 4) | (d[1] >> 4)),
	                     (uint16_t)(((d[0] << 1) & 0x1E) << 8 | ((d[1] << 1) & 0x1FE) | (d[2] >> 7)), (uint16_t)(d[2] & 0x7F) };
	switch (rnd() % 6) {
	case 0: case 1: return (uint16_t)(rnd() % 8);
	case 2: return (uint16_t)rnd();
	default: return (uint16_t)(cand[rnd() % 5] + rnd() % 5 - 2);
	}
}
static void dem_rand_ram(void)
{
	uint8_t b[DEM_RAM_HI - DEM_RAM_LO];
	emu_read_block(e, G(DEM_RAM_LO), b, sizeof b);
#define RB(a) b[(a) - DEM_RAM_LO]
	for (int k = 0; k < 5; k++) {
		RB(0x20CE + 11 * k) = (rnd() % 3) ? 0xFF : rrow();
		for (int i = 1; i < 11; i++) RB(0x20CE + 11 * k + i) = (uint8_t)rnd();
	}
	RB(0x2105) = (uint8_t)(rnd() & 1);
	RB(0x2106) = (rnd() % 4) ? (uint8_t)rnd() : 0xFF;
	RB(0x2107) = (rnd() % 3) ? (uint8_t)(RB(0x2106) - rnd() % 16) : (rnd() & 1) ? 0xFF : RB(0x2106);
	uint32_t m = (rnd() % 3) ? 0xFFFFFFFFu : (uint32_t)rnd() << 8 ^ rnd();
	for (int i = 0; i < 4; i++) RB(0x2108 + i) = (uint8_t)(m >> (24 - 8 * i));
	RB(0x210C) = (uint8_t)(rnd() & 1);
	for (int i = 0; i < 10; i++) RB(0x210D + i) = (rnd() & 1) ? 0xFF : (uint8_t)rnd();
	RB(0x2117) = (uint8_t)(rnd() % 4 != 0);
	RB(0x2118) = (uint8_t)(rnd() % 6 != 0);
	RB(0x2119) = (uint8_t)(rnd() % 5 != 0);
	RB(0x211A) = (uint8_t)(rnd() & 1);
	for (int n = 0; n < 12; n++) {
		uint8_t *rec = &RB(0x211B + 27 * n);
		unsigned kind = rnd() % 4;
		if (kind == 0) { memset(rec, 0xFF, 24); }
		else {
			for (int i = 0; i < 20; i++) rec[i] = (uint8_t)rnd();
			rec[20] = (uint8_t)((rnd() & 1) ? rnd() % 4 : rnd());
			rec[21] = (uint8_t)(RB(0x2106) + rnd() % 40 - 8);
			rec[22] = (rnd() % 8) ? (uint8_t)(1 + rnd() % 2) : (uint8_t)(rnd() % 4);
			rec[23] = (kind == 1) ? 0xFF : rrow();
		}
		rec[24] = (uint8_t)(rnd() & 1);
		rec[25] = (rnd() % 8) ? 0 : 1;
		rec[26] = (uint8_t)(rnd() & 1);
	}
	static const uint8_t sv[] = { 0x00, 0x02, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x0E, 0x10, 0x11, 0x19, 0x1C, 0x80, 0x82, 0x40, 0x46 };
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		uint16_t c = rcount(r);
		RB(0x225F + 3 * r) = (uint8_t)(c >> 8);
		RB(0x2260 + 3 * r) = (uint8_t)c;
		RB(0x2261 + 3 * r) = (rnd() & 1) ? sv[rnd() % sizeof sv] : (uint8_t)rnd();
	}
#undef RB
	emu_write_block(e, G(DEM_RAM_LO), b, sizeof b);
}

static void test_dem_funcs(void)
{
	char ctx[64];
	int n = 0;
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	uint8_t keep[DEM_RAM_HI - DEM_RAM_LO];
	emu_read_block(e, G(DEM_RAM_LO), keep, sizeof keep);
	cov_nvr = cov_nvw = cov_ff = 0;
	int counts[NDFN] = { 0 };
	for (int k = 0; k < 400; k++) {
		for (unsigned f = 0; f < NDFN; f++) {
			dem_rand_ram();
			nv_mood(rnd() % 3 != 0, rnd() % 4 == 0);
			dem_prep();
			c_from_emu();
			uint8_t b = (rnd() % 8) ? rrow() : (uint8_t)(rnd() % 0x62);
			if (dfns[f].addr == 0xBFA6) b = (uint8_t)rnd();                 /* 주기 번호 */
			uint32_t xd = (rnd() % 3) ? (uint32_t)rnd() << 8 ^ rnd() : dem_row_mask(rrow());
			snprintf(ctx, sizeof ctx, "DEM F0:%04X #%d (%02X)", dfns[f].addr, k, b);
			if (dem_op(ctx, dfns[f].addr, b, (uint8_t)(rnd() % 3), xd)) TEST_FAIL_MESSAGE(ctx);
			counts[f]++;
			n++;
		}
	}
	emu_write_block(e, G(DEM_RAM_LO), keep, sizeof keep);
	printf("DEM 함수 %u 개 × 400: %d 회 같음 (NV 요청 %d 건, 정지 화면 값 %d 건)\n", (unsigned)NDFN, n, cov_nvr + cov_nvw, cov_ff);
}

/* ---- 10 ms 동시 실행 */

static uint8_t eclass(uint8_t r) { uint8_t s = eb((uint16_t)(0x2261 + 3 * r)); return (s & 4) ? 2 : (s & 2) ? 1 : 0; }
static uint8_t row_fam(uint8_t r) { return pf[0x20000 + ((0x9E85 + 12 * r) & 0x3FFF)] >> 4; }
static uint8_t seen_fault[DEM_ROWS], seen_back[DEM_ROWS];
static int dem_steps;
static uint32_t dem_cov_ev[DEM_ROWS][2];   /* 이벤트별 보고 횟수 (원본이 받은 것: 정상, 고장) */

static int dem_rec_max, dem_rec_conf;
static void cov_update(void)
{
	int used = 0, conf = 0;
	for (int n = 0; n < 12; n++) {
		used += eb((uint16_t)(0x2132 + 27 * n)) != 0xFF;
		conf += eb((uint16_t)(0x2132 + 27 * n)) != 0xFF && eb((uint16_t)(0x2131 + 27 * n)) == 2;
	}
	if (used > dem_rec_max) dem_rec_max = used;
	if (conf > dem_rec_conf) dem_rec_conf = conf;
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		uint8_t c = eclass(r);
		if (c == 2) seen_fault[r] = 1;
		else if (seen_fault[r]) seen_back[r] = 1;
	}
}

static int dem_dop(const char *ctx, const ostep *os, int nos, void (*cfn)(void))
{
	int hung;
	dem_prep();
	emu_write_global(e, 0x146, 0x07);
	c_from_emu();
	int bad = dop(ctx, os, nos, cfn, &hung);
	if (hung) { printf("  [%s] 제자리 루프\n", ctx); bad++; }
	return bad;
}

static int dem_sup(const char *ctx)
{
	static const ostep sup[2] = { { 0xF4, 0x9D9D, 0 }, { 0xF6, 0xA38D, 0 } };
	int hung;
	int bad = nv_step(ctx, &hung);
	bad += dem_dop(ctx, sup, 2, c_sup);
	for (int k = 0; k < 4 && !bad && eb(0x3729) != 0xFF; k++) {
		static const ostep td = { 0xFD, 0x4872, 1 };
		bad += dem_dop(ctx, &td, 1, c_txdone);
	}
	return bad;
}

static int dem_rx(const char *ctx, uint16_t id, const uint8_t *frame)
{
	dem_prep();
	emu_write_global(e, 0x160, (uint8_t)(id >> 3));
	emu_write_global(e, 0x161, (uint8_t)(id << 5));
	for (int i = 0; i < 8; i++) emu_write_global(e, 0x164 + i, frame[i]);
	emu_write_global(e, 0x16C, 8);
	d_rx = (hal_can_frame){ .id = id, .dlc = 8 };
	memcpy(d_rx.data, frame, 8);
	static const ostep o = { 0xFD, 0x4711, 0 };
	return dem_dop(ctx, &o, 1, c_rx);
}

static void c_busoff(void) { can_comm_bus_off(); }

static int dem_fop(const char *ctx, uint16_t addr, uint8_t b, uint8_t st, uint32_t xd)
{
	dem_prep();
	c_from_emu();
	if (addr == 0xBC28 && b < DEM_ROWS) dem_cov_ev[b][st != 0]++;
	return dem_op(ctx, addr, b, st, xd);
}
static int dem_tick(const char *ctx) { return dem_fop(ctx, 0xBB92, 0, 0, 0); }
static int dem_rep(const char *ctx, uint8_t ev, uint8_t st) { return dem_fop(ctx, 0xBC28, ev, st, 0); }

/* 행 r 의 앞 행(F0:9E1F)을 살려 둔다: 계열 2 는 보고, 그 밖은 정상 보고 */
static int keep_deps(const char *ctx, uint8_t r)
{
	uint8_t idx = pf[0x20000 + ((0x9E1F + r) & 0x3FFF)];
	if (idx == 0xFF) return 0;
	const uint8_t *t = &pf[0x20000 + ((0x9DD7 + 3 * idx) & 0x3FFF)];
	uint16_t p = (uint16_t)(t[0] << 8 | t[1]);
	int bad = 0;
	for (uint8_t i = 0; i < t[2]; i++) {
		uint8_t d = pf[0x20000 + ((p + i) & 0x3FFF)];
		if (d != r) bad += dem_rep(ctx, d, row_fam(d) == 2 ? 1 : 0);
	}
	return bad;
}

/* 행 하나를 고장으로 (want = 1) 또는 고장 아님으로 (want = 0). 계열별로 원본이 고장을 확정·해제하는 방법을 쓴다 */
static int drive_row(uint8_t r, int want, int depth)
{
	char ctx[64];
	int bad = 0;
	uint8_t f = row_fam(r);
	if (f == 4 && depth == 0) {   /* 묶음: 구성 행을 움직이고 주기 처리로 모은다 */
		snprintf(ctx, sizeof ctx, "DEM 묶음 %02X 직접 보고 %d", r, want);
		bad += dem_rep(ctx, r, (uint8_t)want);   /* 묶음 행 보고는 원본 F0:B920 에서 아무것도 안 한다 */
		uint8_t k = pf[0x20000 + ((0x9E86 + 12 * r) & 0x3FFF)];
		const uint8_t *t = &pf[0x20000 + ((0xA32A + 3 * k) & 0x3FFF)];
		uint16_t p = (uint16_t)(t[0] << 8 | t[1]);
		for (uint8_t i = 0; i < t[2] && !bad; i++) {
			uint8_t m = pf[0x20000 + ((p + i) & 0x3FFF)];
			if (want && eclass(m) == 2) continue;
			if (want && i) break;            /* 고장은 첫 구성 행 하나로 */
			bad += drive_row(m, want, 1);
		}
		for (int t2 = 0; t2 < 8 && !bad && (eclass(r) == 2) != want; t2++) {
			snprintf(ctx, sizeof ctx, "DEM 묶음 %02X %s #%d", r, want ? "고장" : "해제", t2);
			bad += dem_tick(ctx);
			cov_update();
		}
		return bad;
	}
	for (int t = 0; t < 7000 && !bad && (eclass(r) == 2) != want; t++) {
		snprintf(ctx, sizeof ctx, "DEM 행 %02X %s #%d", r, want ? "고장" : "해제", t);
		bad += keep_deps(ctx, r);
		switch (f) {
		case 1:   /* 계수: 보고 하나마다 올리고 내린다 */
			bad += dem_rep(ctx, r, (uint8_t)want);
			break;
		case 2:   /* 보고가 끊기면 고장, 보고가 오면 해제 */
			if (!want) bad += dem_rep(ctx, r, (uint8_t)(t & 1));
			break;
		case 6:   /* 고장 보고 뒤 시간이 지나면 확정, 정상 보고 뒤 시간이 지나면 해제 */
			if (t == 0 || (t % 64) == 0) bad += dem_rep(ctx, r, (uint8_t)want);
			break;
		default:
			break;
		}
		bad += dem_tick(ctx);
		cov_update();
		dem_steps++;
	}
	return bad;
}

static void test_dem(void)
{
	emu_t *keep = e;
	e = emu_create(pf, df);
	emu_run_ticks(e, 200, 1000000000ull);     /* NV 준비는 틱 136, 사양 값은 151 */
	nv_load();
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	nv_mood(1, 0);
	memset(seen_fault, 0, sizeof seen_fault);
	memset(seen_back, 0, sizeof seen_back);
	memset(dem_cov_ev, 0, sizeof dem_cov_ev);
	dem_ops = cov_nvr = cov_nvw = cov_ff = dem_steps = dem_rec_max = dem_rec_conf = 0;
	frames_sent = 0;
	char ctx[64];
	int bad = 0;
	printf("  DEM 부팅 뒤: 켬 %u, NV 허가 %u, NV 읽음 %u, 마스크 %04X%04X, 주기 %02X/%02X\n", eb(0x2118), eb(0x2117), eb(0x2119),
	       ew(0x2108), ew(0x210A), eb(0x2106), eb(0x2107));

	/* 0) 초기화를 나란히 (부팅 상태에서 한 번 더) */
	bad += dem_fop("DEM 초기화", 0xBB30, 0, 0, 0);
	TEST_ASSERT_EQUAL_INT(0, bad);

	/* 1) CAN: 수신 끊김·체크섬 오류·버스 오프. 10 ms 마다 감시(F4:9D9D, F6:A38D), 20 ms 마다 F0:BB92 */
	static const int ids[] = { RX_690, RX_580, RX_4F1, RX_4B1, RX_47F, RX_43F, RX_428, RX_392, RX_350, RX_220, RX_1F1, RX_153 };
	enum { NID = sizeof ids / sizeof ids[0] };
	uint8_t mode[NID], per[NID];
	for (int i = 0; i < NID; i++) per[i] = (uint8_t)(1 + rnd() % 5);
	for (int step = 0; step < 4000 && !bad; step++) {
		if (step % 400 == 0)
			for (int i = 0; i < NID; i++) mode[i] = step == 0 ? 0 : (uint8_t)(rnd() % 4);   /* 0 정상 1 끊김 2 체크섬 틀림 3 아무 값 */
		for (int i = 0; i < NID && !bad; i++) {
			if (mode[i] == 1 || step % per[i]) continue;
			uint8_t d[8];
			for (int j = 0; j < 8; j++) d[j] = (rnd() % 3) ? (uint8_t)rnd() : special();
			if (mode[i] == 0) fill_valid(ids[i], d);
			if (mode[i] == 2) { fill_valid(ids[i], d); d[7] ^= (uint8_t)(1 + rnd() % 255); }
			snprintf(ctx, sizeof ctx, "DEM CAN %03X #%d", can_rx_tab[ids[i]].id, step);
			bad += dem_rx(ctx, (uint16_t)can_rx_tab[ids[i]].id, d);
		}
		if (step % 1000 == 500) {
			snprintf(ctx, sizeof ctx, "DEM 버스 오프 #%d", step);
			static const ostep bo = { 0xF9, 0x881F, 0 };
			bad += dem_dop(ctx, &bo, 1, c_busoff);
		}
		snprintf(ctx, sizeof ctx, "DEM 감시 #%d", step);
		bad += dem_sup(ctx);
		if (step & 1) { snprintf(ctx, sizeof ctx, "DEM 주기 #%d", step); bad += dem_tick(ctx); }
		cov_update();
		dem_steps++;
	}
	int can_cov = 0;
	for (uint8_t r = 0; r < DEM_ROWS; r++) can_cov += seen_fault[r] && seen_back[r];
	printf("  DEM CAN 단계 %d: 고장·해제를 오간 행 %d, 보낸 프레임 %d\n", dem_steps, can_cov, frames_sent);
	TEST_ASSERT_EQUAL_INT(0, bad);

	/* 2) 행마다 고장 → 해제 (마스크 다 켬). 계열 5(행 48)는 이벤트 47 로 넘기기만 한다 */
	bad += dem_fop("DEM 마스크 켬", 0xBEE9, 0, 0, 0xFFFFFFFFu);
	for (uint8_t r = 0; r < DEM_ROWS && !bad; r++) {
		if (row_fam(r) == 5) {
			for (int t = 0; t < 3 && !bad; t++) { bad += dem_rep("DEM 48 고장", 0x48, 1); bad += dem_tick("DEM 48"); }
			for (int t = 0; t < 3 && !bad; t++) { bad += dem_rep("DEM 48 정상", 0x48, 0); bad += dem_tick("DEM 48"); }
			continue;
		}
		if (eclass(r) == 2) bad += drive_row(r, 0, 0);   /* 이미 고장이면 먼저 풀어서 고장 보고부터 다시 */
		bad += drive_row(r, 1, 0);
		bad += drive_row(r, 0, 0);
		if (!bad && (eclass(r) == 2 || !seen_fault[r])) printf("  DEM 행 %02X (계열 %u): 고장 %u, 해제 %u\n", r, row_fam(r), seen_fault[r], eclass(r) != 2);
	}
	TEST_ASSERT_EQUAL_INT(0, bad);

	/* 3) 주기 번호·지우기·NV 쓰기 실패·켬/끔 */
	for (int k = 0; k < 600 && !bad; k++) {
		unsigned op = rnd() % 100;
		snprintf(ctx, sizeof ctx, "DEM 섞기 %u #%d", op, k);
		nv_mood(rnd() % 6 != 0, rnd() % 5 == 0);
		if (op < 40) bad += dem_rep(ctx, rrow(), (uint8_t)(rnd() & 1));
		else if (op < 70) bad += dem_tick(ctx);
		else if (op < 78) bad += dem_fop(ctx, 0xBFA6, (uint8_t)(eb(0x2106) + 1 + rnd() % 40), 0, 0);
		else if (op < 82) bad += dem_fop(ctx, 0xBFC1, rrow(), 0, 0);
		else if (op < 84) bad += dem_fop(ctx, 0xBFC6, 0, 0, 0);
		else if (op < 86) bad += dem_fop(ctx, 0xBFD0, 0, 0, dem_row_mask(rrow()));
		else if (op < 88) bad += dem_fop(ctx, (rnd() & 1) ? 0xBF65 : 0xBF19, 0, 0, 0);
		else if (op < 90) bad += dem_fop(ctx, (rnd() % 4) ? 0xBF0F : 0xBF15, 0, 0, 0);
		else if (op < 94) bad += dem_fop(ctx, (rnd() & 1) ? 0xBEE9 : 0xBEFA, 0, 0, (uint32_t)1 << (rnd() % 32));
		else bad += dem_fop(ctx, dfns[rnd() % NDFN].addr, rrow(), (uint8_t)(rnd() & 1), 0);
		cov_update();
	}
	nv_mood(1, 0);
	TEST_ASSERT_EQUAL_INT(0, bad);

	int cov = 0, miss = 0;
	for (uint8_t r = 0; r < DEM_ROWS; r++) {
		if (seen_fault[r] && seen_back[r]) { cov++; continue; }
		if (row_fam(r) == 5) continue;
		printf("  DEM 행 %02X 고장·해제를 못 오감 (고장 %u 해제 %u)\n", r, seen_fault[r], seen_back[r]);
		miss++;
	}
	int ev_both = 0;
	for (uint8_t v = 0; v < DEM_ROWS; v++) {
		ev_both += dem_cov_ev[v][0] && dem_cov_ev[v][1];
		if (!(dem_cov_ev[v][0] && dem_cov_ev[v][1])) printf("  DEM 이벤트 %02X: 정상 보고 %u, 고장 보고 %u\n", v, dem_cov_ev[v][0], dem_cov_ev[v][1]);
	}
	printf("DEM 동시 실행: 단계 %d, 원본 F0 호출 %d, NV 요청 %d, 정지 화면 값 %d, 정지 화면 레코드 최대 %d 칸 (확정 %d)\n", dem_steps, dem_ops,
	       cov_nvr + cov_nvw, cov_ff, dem_rec_max, dem_rec_conf);
	printf("DEM 고장·해제를 오간 행 %d / 98 (계열 5 행 48 은 상태가 없고 이벤트 47 로 넘긴다), 정상·고장 둘 다 보고한 이벤트 %d / 98\n", cov, ev_both);
	TEST_ASSERT_EQUAL_INT(0, miss);
	TEST_ASSERT_EQUAL_INT(DEM_ROWS, ev_both);
	emu_destroy(e);
	e = keep;
	nv_load();
}

static uint8_t *load(const char *path, size_t n)
{
	FILE *f = fopen(path, "rb");
	if (!f) return NULL;
	uint8_t *b = malloc(n);
	size_t got = fread(b, 1, n, f);
	fclose(f);
	if (got != n) { free(b); return NULL; }
	return b;
}

#include "nv_cases.inc"
#include "id_cases.inc"
#include "sec_cases.inc"
#include "io_cases.inc"
#include "us_cases.inc"
#include "pas_cases.inc"
#include "snd_out.inc"
#include "sched_cases.inc"
#include "us_run.inc"
#include "sm_cases.inc"
#include "pas_run.inc"
#include "sm_run.inc"
#include "geo_cases.inc"
#include "snd_cases.inc"
#include "can6_cases.inc"
#include "snd_run.inc"
#include "can6_run.inc"
#include "boot_cases.inc"

/* VS_ONLY=이름 일부 면 그 시험만 (빠른 회귀용) */
static const char *only, *vs_exact;
static int vs_list;
#define RUN_IF(t) do { \
    if (vs_list) puts(#t); \
    else if ((!vs_exact || !strcmp(vs_exact, #t)) && (!only || strstr(#t, only))) RUN_TEST(t); \
} while (0)

/* 시험마다 쓰는 에뮬레이터가 다르므로 BGND 누적 수의 기준을 여기서 다시 잡는다 */
void setUp(void) { size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
void tearDown(void) {}

int main(void)
{
	vs_list = getenv("VS_LIST") != NULL;
	vs_exact = getenv("VS_EXACT");
	if (vs_list) goto list_tests;
	if (getenv("VS_SEED")) rng = (uint32_t)strtoul(getenv("VS_SEED"), NULL, 0);      /* 난수를 바꿔 다시 */
	pf = load("org/P-Flash.bin", EMU_PFLASH_SIZE);
	df = load("org/D-Flash.bin", EMU_DFLASH_SIZE);
	if (!pf || !df) { printf("org/P-Flash.bin, org/D-Flash.bin not found (run from project root)\n"); return 1; }
	only = getenv("VS_ONLY");
	cold_take();
	hal_pc_reset();
	e = emu_create(pf, df);
	emu_run_ticks(e, 100, 1000000000ull);
	nv_load();
	UNITY_BEGIN();
list_tests:
	RUN_IF(test_boot_reset);
	RUN_IF(test_boot_flags);
	RUN_IF(test_boot_vectors);
	RUN_IF(test_boot_config);
	RUN_IF(test_boot_markers);
	RUN_IF(test_boot_route);
	RUN_IF(test_boot_nv_selection);
	RUN_IF(test_boot_sec);
	RUN_IF(test_boot_sec27);
	RUN_IF(test_boot_disp);
	RUN_IF(test_boot_e2e);
	RUN_IF(test_boot_34);
	RUN_IF(test_boot_idle);
	RUN_IF(test_tables);
	RUN_IF(test_ram_map_csv);
	RUN_IF(test_rx_path);
	RUN_IF(test_rx_1f1_float);
	RUN_IF(test_rx_392_math);
	RUN_IF(test_getters);
	RUN_IF(test_tx_queue);
	RUN_IF(test_505_setters);
	RUN_IF(test_slot7);
	RUN_IF(test_slot8);
	RUN_IF(test_rx_rtr);
	RUN_IF(test_comm);
	RUN_IF(test_diag_tables);
	RUN_IF(test_diag);
	RUN_IF(test_dem_tables);
	RUN_IF(test_dem_funcs);
	RUN_IF(test_dem);
	RUN_IF(test_nv_tables);
	RUN_IF(test_nv);
	RUN_IF(test_nv_ready);
	RUN_IF(test_cfg);
	RUN_IF(test_spec_tables);
	RUN_IF(test_spec_funcs);
	RUN_IF(test_spec_boot);
	RUN_IF(test_dtc_funcs);
	RUN_IF(test_dtc_diag);
	RUN_IF(test_dtc_reset);
	RUN_IF(test_id_tables);
	RUN_IF(test_id_read);
	RUN_IF(test_id_scan3b);
	RUN_IF(test_id_write1);
	RUN_IF(test_id_write2);
	RUN_IF(test_id_write3);
	RUN_IF(test_id_jobs);
	RUN_IF(test_id_funcs);
	RUN_IF(test_id_e1);
	RUN_IF(test_id_reset);
	RUN_IF(test_sec_funcs);
	RUN_IF(test_sec_scan81);
	RUN_IF(test_sec_scan85);
	RUN_IF(test_sec_scan90);
	RUN_IF(test_sec_scanFA);
	RUN_IF(test_sec_key);
	RUN_IF(test_sec_flow);
	RUN_IF(test_io_funcs);
	RUN_IF(test_io_scan81);
	RUN_IF(test_io_scan85);
	RUN_IF(test_io_scan90);
	RUN_IF(test_io_scanFA);
	RUN_IF(test_io_flow);
	RUN_IF(test_us_tables);
	RUN_IF(test_us_isr);
	RUN_IF(test_us_fn_drive);
	RUN_IF(test_us_fn_echo);
	RUN_IF(test_us_fn_zone);
	RUN_IF(test_us_fn_mid);
	RUN_IF(test_us_fn_fault);
	RUN_IF(test_us_fn_main);
	RUN_IF(test_us_run_mix);
	RUN_IF(test_us_run_move);
	RUN_IF(test_us_run_park);
	RUN_IF(test_us_run_fault);
	RUN_IF(test_us_run_spec);
	RUN_IF(test_us_run_own);
	RUN_IF(test_pas_tables);
	RUN_IF(test_sm_fn_input);
	RUN_IF(test_sm_fn_small);
	RUN_IF(test_sm_fn_deny);
	RUN_IF(test_sm_fn_mode);
	RUN_IF(test_sm_fn_act);
	RUN_IF(test_sm_fn_link);
	RUN_IF(test_sm_fn_out);
	RUN_IF(test_sm_run_basic);
	RUN_IF(test_sm_run_press);
	RUN_IF(test_sm_run_mix1);
	RUN_IF(test_sm_run_mix2);
	RUN_IF(test_sm_run_mix3);
	RUN_IF(test_sm_run_speed);
	RUN_IF(test_sm_run_lost);
	RUN_IF(test_sm_run_wrong);
	RUN_IF(test_car_right);
	RUN_IF(test_car_left);
	RUN_IF(test_car_wall);
	RUN_IF(test_car_near);
	RUN_IF(test_car_noise);
	RUN_IF(test_car_noise2);
	RUN_IF(test_car_noise3);
	RUN_IF(test_car_multi1);
	RUN_IF(test_car_multi2);
	RUN_IF(test_car_early);
	RUN_IF(test_car_size);
	RUN_IF(test_car_size2);
	RUN_IF(test_car_pass1);
	RUN_IF(test_car_pass2);
	RUN_IF(test_car_pass3);
	RUN_IF(test_car_reload);
	RUN_IF(test_car_sets1);
	RUN_IF(test_car_sets2);
	RUN_IF(test_car_sets3);
	RUN_IF(test_car_end1);
	RUN_IF(test_car_end2);
	RUN_IF(test_car_end3);
	RUN_IF(test_car_end4);
	RUN_IF(test_car_end5);
	RUN_IF(test_car_end6);
	RUN_IF(test_sm_run_rest);
	RUN_IF(test_geo_rom);
	RUN_IF(test_geo_fn);
	RUN_IF(test_sm_run_fault);
	RUN_IF(test_sm_run_fault_on);
	RUN_IF(test_sm_run_sets1);
	RUN_IF(test_sm_run_sets2);
	RUN_IF(test_sm_run_spec);
	RUN_IF(test_sm_run_diag);
	RUN_IF(test_sm_run_search);
	RUN_IF(test_pas_fn_power);
	RUN_IF(test_pas_fn_req);
	RUN_IF(test_pas_fn_mode);
	RUN_IF(test_pas_fn_step);
	RUN_IF(test_pas_fn_level);
	RUN_IF(test_pas_fn_warn);
	RUN_IF(test_snd_fn);
	RUN_IF(test_snd_small);
	RUN_IF(test_can6_fn);
	RUN_IF(test_snd_run_dist);
	RUN_IF(test_snd_run_say);
	RUN_IF(test_snd_run_diag);
	RUN_IF(test_snd_run_line);
	RUN_IF(test_can6_run_basic);
	RUN_IF(test_can6_run_fault);
	RUN_IF(test_can6_run_diag);
	RUN_IF(test_can6_run_car1);
	RUN_IF(test_can6_run_car2);
	RUN_IF(test_can6_run_left);
	RUN_IF(test_pas_run_volt);
	RUN_IF(test_pas_run_gear);
	RUN_IF(test_pas_run_near);
	RUN_IF(test_pas_run_spec);
	RUN_IF(test_pas_run_ready);
	RUN_IF(test_pas_run_own);
	RUN_IF(test_cold_ram);
	RUN_IF(test_sched_tables);
	RUN_IF(test_sched_random);
	RUN_IF(test_sched_run);
	RUN_IF(test_sched_run_bad);
	RUN_IF(test_rom_step);
	RUN_IF(test_sched_inline);
	RUN_IF(test_tx_timing);
	RUN_IF(test_bus_off_scenario);
	if (vs_list) return 0;
	int rc = UNITY_END();
	cov_add();
	cov_save();
	emu_destroy(e);
	free(pf);
	free(df);
	return rc;
}
