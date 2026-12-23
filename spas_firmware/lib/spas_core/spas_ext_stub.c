/* spas_ext.h 의 바탕 함수와 시험 장치: 시각(TCNT), 원본 BGND·제자리 루프 자리의 기록. 원본 함수를 대신하는 것은 없다 */
#include <setjmp.h>
#include <string.h>

#include "hal.h"
#include "spas_ext.h"
#include "spas_ext_stub.h"

static ext_call log_[EXT_LOG_MAX];
static size_t log_n;
#define TQ_MAX 16384
static uint16_t tq[TQ_MAX];
static unsigned tq_head, tq_n;
static int tq_under;
static uint16_t md_v, md_r;                   /* 가상 시각과 넣어 둔 시각의 첫 짝 */
static int md_n, md_max, md_last;

static void rec(uint32_t fn, uint32_t a, uint32_t b)
{
	if (log_n < EXT_LOG_MAX) log_[log_n] = (ext_call){ fn, a, b };
	log_n++;
}

void ext_stub_reset(void)
{
	log_n = 0;
	tq_head = tq_n = 0;
	tq_under = 0;
	md_n = md_max = 0;
}

void ext_stub_tcnt_push(uint16_t v)
{
	if (tq_n < TQ_MAX) tq[(tq_head + tq_n++) % TQ_MAX] = v;
}

void ext_stub_model_from(uint16_t v, uint16_t r) { md_v = v; md_r = r; md_n = 1; md_max = md_last = 0; }
int ext_stub_model_err(void) { return md_max; }
int ext_stub_model_last(void) { return md_last; }
void ext_stub_tcnt_clear(void) { tq_head = tq_n = 0; }
/* 원본은 수신 인터럽트 하나에서 TCNT 를 두 번 읽는다(두 바이트, 위 바이트). C 는 시각이 하나라 그 사이에 위 바이트가 넘어가면 뒤의 것을 쓴다. 그때 앞의 것을 묻는 함수 */
static uint32_t tq_split;
int ext_stub_tcnt_split(uint16_t *v) { if (!tq_split) return 0; *v = (uint16_t)tq_split; tq_split = 0; return 1; }
uint16_t ext_stub_tcnt_take(void)
{
	uint16_t v = tq_n ? tq[tq_head] : 0, w = tq_n > 1 ? tq[(tq_head + 1) % TQ_MAX] : v;
	ext_stub_tcnt_clear();
	tq_split = (v ^ w) & 0xFF00 ? 0x10000u | v : 0;
	return tq_split ? w : v;
}
int ext_stub_tcnt_left(void) { return tq_n ? (int)tq_n : -tq_under; }

const ext_call *ext_stub_log(size_t *n) { *n = log_n < EXT_LOG_MAX ? log_n : EXT_LOG_MAX; return log_; }
int ext_stub_log_lost(void) { return log_n > EXT_LOG_MAX; }
void ext_stub_log_clear(void) { log_n = 0; }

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
		int d = (int16_t)(uint16_t)((uint16_t)(v - md_v) - (uint16_t)(r - md_r)), s = d < 0 ? -1 : 1;
		d *= s;
		if (d > 128 && ((r & 0xFFu) == 0 || (md_r & 0xFFu) == 0)) d = d > 256 ? d - 256 : 256 - d;   /* 에뮬레이터는 TCNT 두 바이트를 따로 읽어, 사이에 자리올림이 나면(아래 바이트가 막 0 이 된 때) 256 어긋난다 */
		if (d > md_max) md_max = d;
		md_last = s * d;
		return r;
	}
	if (tq_under < 1000000) tq_under++;
	return v;
}

void spas_note(uint32_t gaddr, uint32_t v) { rec(gaddr, v, 0); }
void spas_bgnd(uint32_t gaddr) { rec(EXT_BGND, gaddr, 0); }
static jmp_buf *hang_jb;
void ext_stub_hang_escape(jmp_buf *jb) { hang_jb = jb; }
void spas_hang_enter(uint32_t gaddr, uint32_t info)
{
	rec(EXT_F4_AC9B, gaddr, info);
	if (hang_jb) longjmp(*hang_jb, 1);   /* 시험만: 제자리 루프 대신 돌아간다 */
}
