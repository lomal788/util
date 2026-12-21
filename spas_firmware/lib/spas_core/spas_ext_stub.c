/* spas_ext.h 대역: 아직 옮기지 않은 원본 함수 자리. 부른 순서·인자를 기록하고 정해 둔 값을 돌려준다. */
#include <setjmp.h>
#include <string.h>

#include "hal.h"
#include "spas_ext.h"
#include "spas_ext_stub.h"

#define RET_MAX 48
typedef struct { uint32_t fn, v; } ret_ent;
static ret_ent rets[RET_MAX];
static unsigned rets_n;
static ext_call log_[EXT_LOG_MAX];
static size_t log_n;
static uint16_t tq[64];
static unsigned tq_head, tq_n;
static uint8_t six[8][8];
static uint8_t nvq[4][16], nvq_len[4], nvq_n, nvq_i;   /* F6:BE1E 가 스택 칸에 넣을 값 */

static void rec(uint32_t fn, uint32_t a, uint32_t b)
{
	if (log_n < EXT_LOG_MAX) log_[log_n] = (ext_call){ fn, a, b };
	log_n++;
}

static uint32_t rv(uint32_t fn)
{
	for (unsigned i = 0; i < rets_n; i++)
		if (rets[i].fn == fn) return rets[i].v;
	return fn == EXT_F9_911B ? 1u : 0u;
}

static uint32_t ret(uint32_t fn, uint32_t a)
{
	rec(fn, a, 0);
	return rv(fn);
}

void ext_stub_reset(void)
{
	rets_n = 0;
	log_n = 0;
	tq_head = tq_n = 0;
	memset(six, 0, sizeof six);
	nvq_n = nvq_i = 0;
}

void ext_stub_ret(uint32_t fn, uint32_t value)
{
	for (unsigned i = 0; i < rets_n; i++)
		if (rets[i].fn == fn) { rets[i].v = value; return; }
	if (rets_n < RET_MAX) rets[rets_n++] = (ret_ent){ fn, value };
}

void ext_stub_tcnt_push(uint16_t v)
{
	if (tq_n < 64) tq[(tq_head + tq_n++) % 64] = v;
}

void ext_stub_6xx(uint8_t n, const uint8_t d[8]) { if (n < 8) memcpy(six[n], d, 8); }
void ext_stub_nv_data(const uint8_t *d, uint8_t n)
{
	if (nvq_n < 4 && n <= 16) { memcpy(nvq[nvq_n], d, n); nvq_len[nvq_n++] = n; }
}
const ext_call *ext_stub_log(size_t *n) { *n = log_n < EXT_LOG_MAX ? log_n : EXT_LOG_MAX; return log_; }
void ext_stub_log_clear(void) { log_n = 0; }

uint16_t nv_base(void) { return (uint16_t)rv(EXT_NV_BASE); }   /* RAM 읽기라 기록하지 않는다 */
uint8_t nv_read(uint16_t src, uint16_t ram, uint8_t *dst, uint8_t len)
{
	rec(EXT_F6_BE1E, src, (uint32_t)ram << 8 | len);
	uint8_t r = (uint8_t)rv(EXT_F6_BE1E);
	if (ram == 0) {   /* 원본 스택 칸: 시험이 원본이 그 칸에서 읽은 값을 차례로 준다. 없으면 FF */
		for (uint8_t i = 0; i < len; i++) dst[i] = nvq_i < nvq_n && i < nvq_len[nvq_i] ? nvq[nvq_i][i] : 0xFF;
		if (nvq_i < nvq_n) nvq_i++;
	}
	return r;
}
uint8_t nv_write(uint16_t ram, const uint8_t *src, uint16_t dst, uint8_t len)
{
	(void)src;
	rec(EXT_F6_BE47, ram, (uint32_t)dst << 8 | len);
	return (uint8_t)rv(EXT_F6_BE47);
}
void ff_capture(uint16_t ram, uint8_t *dst) { (void)dst; rec(EXT_F4_A152, ram, 0); }

uint8_t cfg_92d4(void) { return (uint8_t)ret(EXT_E0_92D4, 0); }
uint8_t cfg_9775(void) { return (uint8_t)ret(EXT_E0_9775, 0); }
uint8_t cfg_98d4(void) { return (uint8_t)ret(EXT_E0_98D4, 0); }
uint8_t cfg_a294(void) { return (uint8_t)ret(EXT_E0_A294, 0); }
uint8_t cfg_8473(void) { return (uint8_t)ret(EXT_E0_8473, 0); }

uint16_t spas_tcnt(void)
{
	if (tq_n) { uint16_t v = tq[tq_head]; tq_head = (tq_head + 1) % 64; tq_n--; return v; }
	return (uint16_t)(hal_time_us() / 2u);
}

void diag_h_14(uint16_t arg) { rec(EXT_F6_9CA0, arg, 0); }
void diag_h_17(uint16_t arg) { rec(EXT_F6_9D89, arg, 0); }
void diag_h_18(uint16_t arg) { rec(EXT_F6_9F1D, arg, 0); }
void diag_h_1a(uint16_t arg) { rec(EXT_F9_85B5, arg, 0); }
void diag_h_21(uint16_t arg) { rec(EXT_F7_B74D, arg, 0); }
void diag_h_27(uint16_t arg) { rec(EXT_F6_A08A, arg, 0); }
void diag_h_30(uint16_t arg) { rec(EXT_F6_A1B8, arg, 0); }
void diag_h_3b(uint16_t arg) { rec(EXT_F6_8894, arg, 0); }
uint8_t diag_stream_copy(uint16_t ch, uint16_t dst, uint8_t n)
{
	rec(EXT_F5_BF3C, ch, (uint32_t)dst << 8 | n);
	for (unsigned i = 0; i < rets_n; i++) if (rets[i].fn == EXT_F5_BF3C) return (uint8_t)rets[i].v;
	return 0;
}
void diag_io_stop(void) { rec(EXT_F6_9BF2, 0, 0); }
void diag_sec_reset(void) { rec(EXT_F6_9B50, 0, 0); }
void up_a697(uint8_t b) { rec(EXT_F9_A697, b, 0); }
void e1_82de(uint8_t b) { rec(EXT_E1_82DE, b, 0); }
void e1_82fa(uint8_t b) { rec(EXT_E1_82FA, b, 0); }
void diag_job_8506(void) { rec(EXT_F6_8506, 0, 0); }
void diag_job_829c(void) { rec(EXT_F6_829C, 0, 0); }
void diag_job_87e6(void) { rec(EXT_F6_87E6, 0, 0); }
void diag_job_8433(void) { rec(EXT_F6_8433, 0, 0); }
void diag_job_8349(void) { rec(EXT_F6_8349, 0, 0); }
uint8_t boot_req_80cf(void) { return (uint8_t)ret(EXT_E7_80CF, 0); }
uint8_t boot_req_80d4(void) { return (uint8_t)ret(EXT_E7_80D4, 0); }

uint8_t comm_rx_accept(void) { return (uint8_t)ret(EXT_F9_911B, 0); }
void comm_rx_unknown(void) { rec(EXT_F9_911A, 0, 0); }
void comm_error(uint8_t code) { rec(EXT_F9_911E, code, 0); }

uint8_t up_390_state(void) { return (uint8_t)ret(EXT_F9_A69F, 0); }
uint16_t up_390_steer(void) { return (uint16_t)ret(EXT_F9_A6E5, 0); }
uint8_t up_390_mode(void) { return (uint8_t)ret(EXT_F9_A68F, 0); }
void up_6xx_build(uint8_t n, uint8_t out[8]) { rec(EXT_E3_6XX, n, 0); memcpy(out, six[n & 7], 8); }
void up_choices_poll(void) { rec(EXT_F4_9BC7, 0, 0); }
void up_hmi(void) { rec(EXT_F4_9F70, 0, 0); }
void up_a1cb(void) { rec(EXT_F4_A1CB, 0, 0); }
void up_9b4e(void) { rec(EXT_F4_9B4E, 0, 0); }
void up_8236(void) { rec(EXT_F8_8236, 0, 0); }

void spas_bgnd(uint32_t gaddr) { rec(EXT_BGND, gaddr, 0); }
static jmp_buf *hang_jb;
void ext_stub_hang_escape(jmp_buf *jb) { hang_jb = jb; }
void spas_hang_enter(uint32_t gaddr, uint32_t info)
{
	rec(EXT_F4_AC9B, gaddr, info);
	if (hang_jb) longjmp(*hang_jb, 1);   /* 시험만: 제자리 루프 대신 돌아간다 */
}
