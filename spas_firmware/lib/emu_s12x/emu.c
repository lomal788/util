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
	emu_reset(e);
	return e;
}

void emu_destroy(emu_t *e) { free(e); }

/* 전원 리셋. RAM·EEE 는 0, D-Flash 는 생성 때 이미지 그대로 둔다(리셋은 Flash 를 지우지 않는다). */
void emu_reset(emu_t *e)
{
	memset(e->regs, 0, sizeof e->regs);
	memset(e->ram, 0, sizeof e->ram);
	memset(e->eee, 0, sizeof e->eee);
	memset(e->port.value, 0, sizeof e->port.value);
	e->port.value[0x08] = 0x03; /* PE0 XIRQ, PE1 IRQ: 비활성(High) */
	memset(e->reglog_idx, 0xFF, sizeof e->reglog_idx);
	e->reglog_n = 0;
	e->unmapped_n = 0;
	e->nv_n = 0;
	e->cycles = e->insns = 0;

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
	cpu_reset(e);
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
		return e->state;
	}
	if (e->state == EMU_WAIT || e->state == EMU_STOP) {
		e->cycles += 8; /* 타이머가 진행하도록 시간만 흘린다 */
		return e->state;
	}

	e->ipc = e->pc;
	e->gpc = mem_l2g(e, e->pc);
	e->cond_seen = false;
	if (e->trace) e->trace(e->trace_user, e, e->gpc);
	uint8_t op = mem_peek8(e, e->gpc);
	cpu_exec(e);
	if (e->state != EMU_HALT) {
		e->insns++;
		cover_exec(e);
		/* BSR, JSR(dir/ext/idx), CALL(ext/idx): 도착 주소를 호출 진입점으로 표시 */
		if (op == 0x07 || op == 0x15 || op == 0x16 || op == 0x17 || op == 0x4A || op == 0x4B) cover_entry(e);
	}
	return e->state;
}

emu_state_t emu_run_cycles(emu_t *e, uint64_t cycles)
{
	uint64_t end = e->cycles + cycles;
	while (e->cycles < end && emu_step(e) != EMU_HALT) {}
	return e->state;
}

static uint16_t tick_value(emu_t *e)
{
	return (uint16_t)(mem_peek8(e, e->tick_addr) << 8 | mem_peek8(e, e->tick_addr + 1));
}

uint32_t emu_run_ticks(emu_t *e, uint32_t ticks, uint64_t max_cycles)
{
	uint64_t end = e->cycles + max_cycles;
	uint32_t done = 0;
	uint16_t last = tick_value(e);
	while (done < ticks && e->cycles < end) {
		if (emu_step(e) == EMU_HALT) break;
		uint16_t now = tick_value(e);
		if (now != last) { done++; last = now; }
	}
	return done;
}

void emu_set_tick_counter(emu_t *e, uint32_t g) { e->tick_addr = g; }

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
