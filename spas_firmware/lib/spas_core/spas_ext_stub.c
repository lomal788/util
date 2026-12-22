/* spas_ext.h 대역: 아직 옮기지 않은 원본 함수 자리. 부른 순서·인자를 기록하고 정해 둔 값을 돌려준다. */
#include <setjmp.h>
#include <string.h>

#include "hal.h"
#include "mod_ram.h"
#include "spas_ext.h"
#include "spas_ext_stub.h"

#define RET_MAX 48
typedef struct { uint32_t fn, v; } ret_ent;
static ret_ent rets[RET_MAX];
static unsigned rets_n;
static ext_call log_[EXT_LOG_MAX];
static size_t log_n;
#define TQ_MAX 16384
static uint16_t tq[TQ_MAX];
static unsigned tq_head, tq_n;
static int tq_under;
static uint16_t md_v, md_r;                   /* 가상 시각과 넣어 둔 시각의 첫 짝 */
static int md_n, md_max;
static uint8_t six[8][8];

void (*ext_stub_hook)(uint32_t fn);
static void rec(uint32_t fn, uint32_t a, uint32_t b)
{
	if (log_n < EXT_LOG_MAX) log_[log_n] = (ext_call){ fn, a, b };
	log_n++;
	if (ext_stub_hook) ext_stub_hook(fn);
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
	tq_under = 0;
	md_n = md_max = 0;
	memset(six, 0, sizeof six);
	ext_ready_ram = 0;
}

void ext_stub_ret(uint32_t fn, uint32_t value)
{
	for (unsigned i = 0; i < rets_n; i++)
		if (rets[i].fn == fn) { rets[i].v = value; return; }
	if (rets_n < RET_MAX) rets[rets_n++] = (ret_ent){ fn, value };
}

void ext_stub_tcnt_push(uint16_t v)
{
	if (tq_n < TQ_MAX) tq[(tq_head + tq_n++) % TQ_MAX] = v;
}

void ext_stub_model_from(uint16_t v, uint16_t r) { md_v = v; md_r = r; md_n = 1; md_max = 0; }
int ext_stub_model_err(void) { return md_max; }
int ext_stub_tcnt_left(void) { return tq_n ? (int)tq_n : -tq_under; }

void ext_stub_6xx(uint8_t n, const uint8_t d[8]) { if (n < 8) memcpy(six[n], d, 8); }
const ext_call *ext_stub_log(size_t *n) { *n = log_n < EXT_LOG_MAX ? log_n : EXT_LOG_MAX; return log_; }
void ext_stub_log_clear(void) { log_n = 0; }

#define X(n, g) void n(void) { rec(g, 0, 0); }
SPAS_EXT_SLOTS(X)
#undef X
void f3_8a8b(uint8_t b, uint8_t s) { rec(EXT_F3_8A8B, b, s); }

void up_b8c1(void) { rec(EXT_F8_B8C1, 0, 0); }
void up_85dd(void) { rec(EXT_E2_85DD, 0, 0); }
void up_87a3(void) { rec(EXT_E2_87A3, 0, 0); }
void up_87ae(void) { rec(EXT_E2_87AE, 0, 0); }
void up_8619(uint8_t n) { rec(EXT_E2_8619, n, 0); }
uint8_t up_9f0b(void) { return (uint8_t)ret(EXT_F5_9F0B, 0); }
void up_9fb4(void) { rec(EXT_F5_9FB4, 0, 0); }
void up_a059(void) { rec(EXT_F5_A059, 0, 0); }
void up_9319(void) { rec(EXT_F4_9319, 0, 0); }
void up_bd61(uint8_t v) { rec(EXT_E7_BD61, v, 0); }
void up_95d4(void) { rec(EXT_F9_95D4, 0, 0); }
int ext_ready_ram;
uint8_t up_ready(uint16_t flag) { return ext_ready_ram ? *mod_mem(flag) == 1 : 1; }
void f3_8b61(uint8_t on) { rec(EXT_F3_8B61, on, 0); }
void f3_8b7a(void) { rec(EXT_F3_8B7A, 0, 0); }
void f3_8b88(void) { rec(EXT_F3_8B88, 0, 0); }
void f3_8b8f(void) { rec(EXT_F3_8B8F, 0, 0); }
void f3_8bd5(uint8_t n) { rec(EXT_F3_8BD5, n, 0); }
void f3_8bee(void) { rec(EXT_F3_8BEE, 0, 0); }
void f3_8bf5(uint8_t rear, uint8_t front) { rec(EXT_F3_8BF5, rear, front); }
uint8_t f3_8e65(void) { return (uint8_t)ret(EXT_F3_8E65, 0); }
uint8_t f3_8e76(void) { return (uint8_t)ret(EXT_F3_8E76, 0); }

uint16_t spas_tcnt(void)
{
	if (tq_n) { uint16_t v = tq[tq_head]; tq_head = (tq_head + 1) % TQ_MAX; tq_n--; return v; }
	if (tq_under < 1000000) tq_under++;
	return (uint16_t)(hal_time_us() / 2u);
}

uint16_t spas_tcnt_model(uint16_t v)
{
	if (tq_n) {
		uint16_t r = spas_tcnt();
		if (md_n++ == 0) { md_v = v; md_r = r; }
		int d = (int16_t)(uint16_t)((uint16_t)(v - md_v) - (uint16_t)(r - md_r));
		if (d < 0) d = -d;
		if (d > 128) d = d > 256 ? d - 256 : 256 - d;      /* 에뮬레이터는 TCNT 두 바이트를 따로 읽어, 사이에 자리올림이 나면 256 어긋난다 */
		if (d > md_max) md_max = d;
		return r;
	}
	if (tq_under < 1000000) tq_under++;
	return v;
}

uint8_t diag_stream_copy(uint16_t ch, uint16_t dst, uint8_t n)
{
	rec(EXT_F5_BF3C, ch, (uint32_t)dst << 8 | n);
	for (unsigned i = 0; i < rets_n; i++) if (rets[i].fn == EXT_F5_BF3C) return (uint8_t)rets[i].v;
	return 0;
}
void f3_8cd1(uint8_t b) { rec(EXT_F3_8CD1, b, 0); }
void f3_8cf5(void) { rec(EXT_F3_8CF5, 0, 0); }
void f3_8d5e(void) { rec(EXT_F3_8D5E, 0, 0); }

uint8_t comm_rx_accept(void) { return (uint8_t)ret(EXT_F9_911B, 0); }
void comm_rx_unknown(void) { rec(EXT_F9_911A, 0, 0); }
void comm_error(uint8_t code) { rec(EXT_F9_911E, code, 0); }

void up_6xx_build(uint8_t n, uint8_t out[8]) { rec(EXT_E3_6XX, n, 0); memcpy(out, six[n & 7], 8); }

void up_park_echo(uint8_t n, uint32_t widths, uint16_t wraps, uint16_t t0) { rec(EXT_E2_8E99 + 0x1Fu * n, widths, (uint32_t)wraps << 16 | t0); }

void spas_bgnd(uint32_t gaddr) { rec(EXT_BGND, gaddr, 0); }
static jmp_buf *hang_jb;
void ext_stub_hang_escape(jmp_buf *jb) { hang_jb = jb; }
void spas_hang_enter(uint32_t gaddr, uint32_t info)
{
	rec(EXT_F4_AC9B, gaddr, info);
	if (hang_jb) longjmp(*hang_jb, 1);   /* 시험만: 제자리 루프 대신 돌아간다 */
}
