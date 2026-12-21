/* 외부 API: 생성, 리셋, 실행 루프, 검사. */
#include <stdlib.h>
#include <string.h>

#include "emu_int.h"

emu_t *emu_create(const uint8_t *pflash, const uint8_t *dflash)
{
	emu_t *e = (emu_t *)calloc(1, sizeof *e);
	if (!e) return NULL;
	if (pflash) memcpy(e->pflash, pflash, EMU_PFLASH_SIZE);
	else memset(e->pflash, 0xFF, EMU_PFLASH_SIZE);
	if (dflash) memcpy(e->dflash, dflash, EMU_DFLASH_SIZE);
	else memset(e->dflash, 0xFF, EMU_DFLASH_SIZE);
	e->tick_addr = 0x0FD320; /* 로컬 1320 (RPAGE FD): 스케줄러 틱 계수기 */
	e->us.on = true;
	e->us.osc_hz = 8000000u;
	emu_reset(e);
	return e;
}

void emu_destroy(emu_t *e) { free(e); }

static void reset_cpu_periph(emu_t *e)
{
	memset(e->regs, 0, sizeof e->regs);
	e->regs[R_PPAGE] = 0xFE;
	e->regs[R_RPAGE] = 0xFD;
	e->regs[R_EPAGE] = 0xFE;
	e->regs[R_GPAGE] = 0x00;
	e->regs[R_DIRECT] = 0x00;

	int_reset(e);
	crg_reset(e);
	ect_reset(e);
	pit_reset(e);
	mscan_reset(e);
	ftm_reset(e);
	atd_reset(e);
	us_reset(e);
	cpu_reset(e);
	e->last_call = 0;
}

/* 전원 리셋. RAM·EEE 는 0, D-Flash 는 생성 때 이미지 그대로 둔다(리셋은 Flash 를 지우지 않는다). */
void emu_reset(emu_t *e)
{
	memset(e->ram, 0, sizeof e->ram);
	memset(e->eee, 0, sizeof e->eee);
	memset(e->port.value, 0, sizeof e->port.value);
	e->port.value[0x08] = 0x03; /* PE0 XIRQ, PE1 IRQ: 비활성(High) */
	memset(e->reglog_idx, 0xFF, sizeof e->reglog_idx);
	e->reglog_n = 0;
	e->unmapped_n = 0;
	e->bgnd_n = 0;
	e->pwmlog_n = 0;
	e->hang_n = 0;
	memset(e->indirect, 0, sizeof e->indirect);
	e->nv_n = 0;
	e->cycles = e->insns = 0;
	reset_cpu_periph(e);
}

/* 전원이 아닌 리셋(COP 등): RAM·EEE·핀 입력·기록·사이클은 그대로 두고 CPU 와 레지스터만 초기화한다. PORF 는 0.
 * MSCAN 수신 집계는 이어서 센다. 모든 리셋 벡터(FFFA/FFFC/FFFE)가 E2D0 이라 같은 시작점이다. */
void emu_reset_warm(emu_t *e)
{
	uint32_t acc = e->can.rx_accepted, fil = e->can.rx_filtered, drop = e->can.rx_dropped;
	reset_cpu_periph(e);
	e->regs[0x37] &= (uint8_t)~0x40; /* CRGFLG.PORF */
	e->can.rx_accepted = acc;
	e->can.rx_filtered = fil;
	e->can.rx_dropped = drop;
}

emu_state_t emu_state(const emu_t *e) { return e->state; }
const char *emu_halt_reason(const emu_t *e) { return e->halt_reason; }
uint64_t emu_cycles(const emu_t *e) { return e->cycles; }
uint64_t emu_instructions(const emu_t *e) { return e->insns; }

static void periph_update(emu_t *e)
{
	crg_update(e);
	ect_update(e);
	pit_update(e);
	mscan_update(e);
	us_update(e);
}

/* 대역 함수에 도착: 기록하고 D 를 정해 둔 값으로 바꾼 뒤 들어온 방식대로 복귀한다 */
static void stub_return(emu_t *e, int i)
{
	if (!e->last_call) { emu_halt(e, "stub %06X reached without a call", e->gpc); return; }
	bool far = e->last_call == 2;
	if (e->stublog_n < EMU_STUB_LOG) {
		emu_stub_call *c = &e->stublog[e->stublog_n];
		c->gaddr = e->gpc;
		c->caller = e->last_call_pc;
		c->d = (uint16_t)(e->a << 8 | e->b);
		c->x = e->x;
		c->y = e->y;
		c->sp = e->sp;
		c->far_call = far;
		for (int k = 0; k < 8; k++) c->args[k] = mem_peek8(e, mem_l2g(e, (uint16_t)(e->sp + (far ? 3 : 2) + k)));
	}
	e->stublog_n++;
	e->a = (uint8_t)(e->stub_ret[i] >> 8);
	e->b = (uint8_t)e->stub_ret[i];
	uint16_t sp = e->sp;
	if (far) e->regs[R_PPAGE] = mem_peek8(e, mem_l2g(e, sp++));
	e->pc = (uint16_t)(mem_peek8(e, mem_l2g(e, sp)) << 8 | mem_peek8(e, mem_l2g(e, (uint16_t)(sp + 1))));
	e->sp = (uint16_t)(sp + 2);
	e->cycles += 4;
	e->last_call = 0;
}

static void indirect_note(emu_t *e, uint32_t src, uint32_t dst)
{
	uint32_t h = (src * 2654435761u ^ dst * 40503u) & (EMU_INDIRECT_MAX - 1);
	for (uint32_t i = 0; i < EMU_INDIRECT_MAX; i++) {
		emu_indirect *t = &e->indirect[(h + i) & (EMU_INDIRECT_MAX - 1)];
		if (t->count && t->src == src && t->dst == dst) { t->count++; return; }
		if (!t->count) { t->src = src; t->dst = dst; t->count = 1; return; }
	}
}

const emu_indirect *emu_indirect_log(const emu_t *e, size_t *n)
{
	*n = EMU_INDIRECT_MAX;
	return e->indirect;
}

emu_state_t emu_step(emu_t *e)
{
	if (e->state == EMU_HALT) return e->state;
	periph_update(e);

	uint8_t prio = 0;
	uint8_t vec = int_pending(e, &prio);
	if (vec) {
		e->gpc = mem_l2g(e, e->pc);
		int_enter(e, vec, prio);
		cover_entry(e);
		e->last_call = 0;
		return e->state;
	}
	if (e->state == EMU_WAIT || e->state == EMU_STOP) {
		e->cycles += 8; /* 타이머가 진행하도록 시간만 흘린다 */
		return e->state;
	}

	e->ipc = e->pc;
	e->gpc = mem_l2g(e, e->pc);
	e->cond_seen = false;
	for (int i = 0; i < e->stub_n; i++)
		if (e->stub_addr[i] == e->gpc) { stub_return(e, i); return e->state; }
	if (e->trace) e->trace(e->trace_user, e, e->gpc);
	uint8_t op = mem_peek8(e, e->gpc);
	cpu_exec(e);
	if (e->state != EMU_HALT) {
		e->insns++;
		cover_exec(e);
		/* BSR, JSR(dir/ext/idx), CALL(ext/idx): 도착 주소를 호출 진입점으로 표시 */
		if (op == 0x07 || op == 0x15 || op == 0x16 || op == 0x17 || op == 0x4A || op == 0x4B) {
			cover_entry(e);
			e->last_call = (op == 0x4A || op == 0x4B) ? 2 : 1;
			e->last_call_pc = e->gpc;
		}
		else e->last_call = 0;
		if (op == 0x05 || op == 0x15 || op == 0x4B) indirect_note(e, e->gpc, mem_l2g(e, e->pc));
		/* 자기 자신으로 가는 무조건 분기(BRA/LBRA/JMP): 인터럽트 말고는 빠져나갈 수 없는 대기. 원본은 이 뒤 COP 리셋을 기다린다. */
		if (e->pc == e->ipc && (op == 0x20 || op == 0x06 || (op == 0x18 && mem_peek8(e, e->gpc + 1) == 0x20))) {
			if (e->hang_n < EMU_HANG_LOG) {
				e->hang[e->hang_n].pc = e->gpc;
				e->hang[e->hang_n].cycle = e->cycles;
				e->hang[e->hang_n].tick = emu_tick_value(e);
			}
			e->hang_n++;
			if (e->hang_reset) emu_reset_warm(e);
			else emu_halt(e, "branch to self at %06X (waiting for COP reset)", e->gpc);
		}
	}
	return e->state;
}

emu_state_t emu_run_cycles(emu_t *e, uint64_t cycles)
{
	uint64_t end = e->cycles + cycles;
	while (e->cycles < end && emu_step(e) != EMU_HALT) {}
	return e->state;
}

uint16_t emu_tick_value(emu_t *e)
{
	return (uint16_t)(mem_peek8(e, e->tick_addr) << 8 | mem_peek8(e, e->tick_addr + 1));
}

uint32_t emu_run_ticks(emu_t *e, uint32_t ticks, uint64_t max_cycles)
{
	uint64_t end = e->cycles + max_cycles;
	uint32_t done = 0;
	uint16_t last = emu_tick_value(e);
	while (done < ticks && e->cycles < end) {
		if (emu_step(e) == EMU_HALT) break;
		uint16_t now = emu_tick_value(e);
		if (now != last) { done++; last = now; }
	}
	return done;
}

void emu_set_tick_counter(emu_t *e, uint32_t g) { e->tick_addr = g; }

void emu_set_bgnd_halt(emu_t *e, bool halt) { e->bgnd_halt = halt; }

void emu_set_hang_reset(emu_t *e, bool reset) { e->hang_reset = reset; }

const emu_bgnd_event *emu_hang_log(const emu_t *e, size_t *n, uint32_t *total)
{
	*n = e->hang_n < EMU_HANG_LOG ? e->hang_n : EMU_HANG_LOG;
	if (total) *total = e->hang_n;
	return e->hang;
}

const emu_bgnd_event *emu_bgnd_log(const emu_t *e, size_t *n, uint32_t *total)
{
	*n = e->bgnd_n < EMU_BGND_LOG ? e->bgnd_n : EMU_BGND_LOG;
	if (total) *total = e->bgnd_n;
	return e->bgnd;
}

uint32_t emu_pwm_log(const emu_t *e, emu_pwm_write *out, size_t max, size_t *n)
{
	uint32_t have = e->pwmlog_n < EMU_PWM_LOG ? e->pwmlog_n : EMU_PWM_LOG;
	uint32_t first = e->pwmlog_n - have;
	size_t k = 0;
	for (uint32_t i = 0; i < have && k < max; i++) out[k++] = e->pwmlog[(first + i) % EMU_PWM_LOG];
	if (n) *n = k;
	return e->pwmlog_n;
}

void emu_xirq(emu_t *e, bool level_low) { e->xirq_low = level_low; }

uint8_t emu_read_global(emu_t *e, uint32_t g) { return mem_peek8(e, g); }

void emu_write_global(emu_t *e, uint32_t g, uint8_t v)
{
	if (g == 0x44 || g == 0x45) { /* TCNT: 계수기 값을 바로 바꾼다 */
		uint16_t t = ect_tcnt(e);
		t = g == 0x44 ? (uint16_t)(v << 8 | (t & 0xFF)) : (uint16_t)((t & 0xFF00) | v);
		e->ect.base_tcnt = e->ect.last_tcnt = t;
		e->ect.base_cycle = e->cycles;
		return;
	}
	if (g < 0x800) e->regs[g] = v;
	else if (g >= G_RAM && g < G_RAM + G_RAM_N) e->ram[g - G_RAM] = v;
	else if (g >= G_DFLASH && g < G_DFLASH + EMU_DFLASH_SIZE) e->dflash[g - G_DFLASH] = v;
	else if (g >= G_EEE && g < G_EEE + G_EEE_N) e->eee[g - G_EEE] = v;
	else {
		int o = pflash_offset(g);
		if (o >= 0) e->pflash[o] = v;
	}
}

void emu_write_block(emu_t *e, uint32_t g, const uint8_t *buf, size_t n)
{
	for (size_t i = 0; i < n; i++) emu_write_global(e, g + (uint32_t)i, buf[i]);
}

void emu_read_block(emu_t *e, uint32_t g, uint8_t *buf, size_t n)
{
	for (size_t i = 0; i < n; i++) buf[i] = mem_peek8(e, g + (uint32_t)i);
}

uint32_t emu_local_to_global(const emu_t *e, uint16_t a) { return mem_l2g(e, a); }

void emu_get_regs(const emu_t *e, emu_regs *r)
{
	r->a = e->a;
	r->b = e->b;
	r->x = e->x;
	r->y = e->y;
	r->sp = e->sp;
	r->pc = e->pc;
	r->ccr = e->ccr;
	r->ppage = e->regs[R_PPAGE];
	r->rpage = e->regs[R_RPAGE];
	r->epage = e->regs[R_EPAGE];
	r->gpage = e->regs[R_GPAGE];
	r->direct = e->regs[R_DIRECT];
}

void emu_set_regs(emu_t *e, const emu_regs *r)
{
	e->a = r->a;
	e->b = r->b;
	e->x = r->x;
	e->y = r->y;
	e->sp = r->sp;
	e->pc = r->pc;
	e->ccr = r->ccr;
	e->regs[R_PPAGE] = r->ppage;
	e->regs[R_RPAGE] = r->rpage;
	e->regs[R_EPAGE] = r->epage;
	e->regs[R_GPAGE] = r->gpage;
	e->regs[R_DIRECT] = r->direct;
	e->state = EMU_RUNNING;
	e->halt_reason[0] = 0;
}

const emu_nv_event *emu_nv_log(const emu_t *e, size_t *n)
{
	*n = e->nv_n < NV_LOG ? e->nv_n : NV_LOG;
	return e->nv;
}

const emu_reg_use *emu_reg_log(const emu_t *e, size_t *n)
{
	*n = e->reglog_n;
	return e->reglog;
}

const emu_unmapped *emu_unmapped_log(const emu_t *e, size_t *n, uint32_t *total)
{
	*n = e->unmapped_n < EMU_UNMAPPED_LOG ? e->unmapped_n : EMU_UNMAPPED_LOG;
	if (total) *total = e->unmapped_n;
	return e->unmapped;
}

void emu_set_trace(emu_t *e, emu_trace_fn fn, void *user)
{
	e->trace = fn;
	e->trace_user = user;
}

/* ---------------------------------------------------------------- 함수 단위 실행 (design.md 7.2.1) */

int emu_call(emu_t *e, uint8_t page, uint16_t addr, bool far_call,
             const emu_regs *in, const uint8_t *stack_args, size_t n,
             emu_regs *out, uint64_t max_cycles)
{
	emu_regs r;
	if (in) r = *in;
	else emu_get_regs(e, &r);
	r.ppage = page;
	r.pc = addr;
	emu_set_regs(e, &r);
	e->state = EMU_RUNNING;
	uint16_t sp = (uint16_t)(r.sp - n);
	for (size_t i = 0; i < n; i++) emu_write_global(e, mem_l2g(e, (uint16_t)(sp + i)), stack_args[i]);
	if (far_call) {
		sp = (uint16_t)(sp - 3);
		emu_write_global(e, mem_l2g(e, sp), page);
		emu_write_global(e, mem_l2g(e, (uint16_t)(sp + 1)), (uint8_t)(EMU_CALL_MARKER >> 8));
		emu_write_global(e, mem_l2g(e, (uint16_t)(sp + 2)), (uint8_t)EMU_CALL_MARKER);
	}
	else {
		sp = (uint16_t)(sp - 2);
		emu_write_global(e, mem_l2g(e, sp), (uint8_t)(EMU_CALL_MARKER >> 8));
		emu_write_global(e, mem_l2g(e, (uint16_t)(sp + 1)), (uint8_t)EMU_CALL_MARKER);
	}
	e->sp = sp;
	uint16_t sp_ret = (uint16_t)(sp + (far_call ? 3 : 2));
	e->last_call = far_call ? 2 : 1;
	e->last_call_pc = 0;
	uint64_t end = e->cycles + max_cycles;
	int res;
	for (;;) {
		if (e->pc == EMU_CALL_MARKER && e->sp == sp_ret) { res = EMU_CALL_RETURNED; break; }
		if (e->state == EMU_HALT) { res = EMU_CALL_HALTED; break; }
		if (e->cycles >= end) { res = EMU_CALL_TIMEOUT; break; }
		emu_step(e);
	}
	if (out) emu_get_regs(e, out);
	return res;
}

void emu_mem_trace(emu_t *e, bool on)
{
	emu_mem_trace_range(e, on, 0, 0xFFFFFFFFu);
}

void emu_mem_trace_range(emu_t *e, bool on, uint32_t lo, uint32_t hi)
{
	e->mtrace = on;
	e->mtrace_lo = lo;
	e->mtrace_hi = hi;
	if (on) e->mlog_n = 0;
}

const emu_mem_access *emu_mem_log(const emu_t *e, size_t *n, uint32_t *total)
{
	*n = e->mlog_n < EMU_MEM_LOG ? e->mlog_n : EMU_MEM_LOG;
	if (total) *total = e->mlog_n;
	return e->mlog;
}

bool emu_stub(emu_t *e, uint32_t gaddr, uint16_t ret_d)
{
	for (int i = 0; i < e->stub_n; i++)
		if (e->stub_addr[i] == gaddr) { e->stub_ret[i] = ret_d; return true; }
	if (e->stub_n >= EMU_STUB_MAX) return false;
	e->stub_addr[e->stub_n] = gaddr;
	e->stub_ret[e->stub_n] = ret_d;
	e->stub_n++;
	return true;
}

void emu_stub_clear(emu_t *e)
{
	e->stub_n = 0;
	e->stublog_n = 0;
}

const emu_stub_call *emu_stub_log(const emu_t *e, size_t *n, uint32_t *total)
{
	*n = e->stublog_n < EMU_STUB_LOG ? e->stublog_n : EMU_STUB_LOG;
	if (total) *total = e->stublog_n;
	return e->stublog;
}
