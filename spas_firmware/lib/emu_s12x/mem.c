/* MMC: 로컬 → 글로벌 변환과 글로벌 메모리 접근 (MC9S12XEQ384).
 *
 * 로컬 64 KiB
 *   0000–07FF  레지스터                  글로벌 000000–0007FF
 *   0800–0BFF  EPAGE 창                  100000 + EPAGE*0x400
 *   0C00–0FFF  EEE/버퍼 RAM 고정(EPAGE FF) 13FC00
 *   1000–1FFF  RPAGE 창                  RPAGE*0x1000
 *   2000–3FFF  RAM 고정(RPAGE FE, FF)    0FE000
 *   4000–7FFF  P-Flash 고정(PPAGE FD)    7F4000
 *   8000–BFFF  PPAGE 창                  400000 + PPAGE*0x4000
 *   C000–FFFF  P-Flash 고정(PPAGE FF)    7FC000
 * 글로벌
 *   0FA000–0FFFFF RAM 24 KiB, 100000–107FFF D-Flash, 13F000–13FFFF EEE/버퍼 RAM,
 *   780000–79FFFF P-Flash E0–E7(파일 +0), 7C0000–7FFFFF P-Flash F0–FF(파일 +0x20000)
 */
#include <stdarg.h>
#include <stdio.h>

#include "emu_int.h"

void emu_halt(emu_t *e, const char *fmt, ...)
{
	va_list ap;
	if (e->state == EMU_HALT) return;
	va_start(ap, fmt);
	vsnprintf(e->halt_reason, sizeof e->halt_reason, fmt, ap);
	va_end(ap);
	e->state = EMU_HALT;
}

uint32_t mem_l2g(const emu_t *e, uint16_t a)
{
	if (a < 0x0800) return a;
	if (a < 0x0C00) return 0x100000u + ((uint32_t)e->regs[R_EPAGE] << 10) + (a & 0x3FF);
	if (a < 0x1000) return 0x13F000u + 0xC00 + (a & 0x3FF);
	if (a < 0x2000) return ((uint32_t)e->regs[R_RPAGE] << 12) | (a & 0xFFF);
	if (a < 0x4000) return 0x0FC000u + a; /* 2000 → 0FE000 */
	if (a < 0x8000) return 0x7F0000u + a; /* 4000 → 7F4000 */
	if (a < 0xC000) return 0x400000u + ((uint32_t)e->regs[R_PPAGE] << 14) + (a & 0x3FFF);
	return 0x7F0000u + a;                 /* C000 → 7FC000 */
}

int pflash_offset(uint32_t g)
{
	if (g < 0x400000u || g > 0x7FFFFFu) return -1;
	unsigned page = (g >> 14) & 0xFF;
	unsigned off = g & 0x3FFF;
	if (page >= 0xE0 && page <= 0xE7) return (int)((page - 0xE0) * 0x4000u + off);
	if (page >= 0xF0) return (int)(0x20000u + (page - 0xF0) * 0x4000u + off);
	return -1;
}

static void unmapped(emu_t *e, uint32_t g, int write)
{
	if (e->unmapped_n < EMU_UNMAPPED_LOG) {
		emu_unmapped *u = &e->unmapped[e->unmapped_n];
		u->g = g;
		u->pc = e->gpc;
		u->write = (uint8_t)write;
	}
	e->unmapped_n++;
}

static void reg_note(emu_t *e, uint16_t a, int write)
{
	int16_t i = e->reglog_idx[a];
	if (i < 0) {
		if (e->reglog_n >= REG_LOG) return;
		i = (int16_t)e->reglog_n++;
		e->reglog_idx[a] = i;
		e->reglog[i].addr = a;
		e->reglog[i].reads = e->reglog[i].writes = 0;
		e->reglog[i].first_pc = e->gpc;
	}
	if (write) e->reglog[i].writes++;
	else e->reglog[i].reads++;
}

/* 레지스터 주소 → 담당 모듈 */
static bool reg_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a <= 0x0F || a == 0x1E || (a >= 0x30 && a <= 0x33) || (a >= 0x240 && a <= 0x27F) || (a >= 0x368 && a <= 0x37F))
		return port_read(e, a, v);
	if (a >= 0x10 && a <= 0x17) { *v = e->regs[a]; return true; }
	if (a == 0x1A) { *v = 0xC4; return true; } /* PARTID C483 */
	if (a == 0x1B) { *v = 0x83; return true; }
	if (a >= 0x34 && a <= 0x3F) return crg_read(e, a, v);
	if (a >= 0x40 && a <= 0x7F) return ect_read(e, a, v);
	if (a >= 0x100 && a <= 0x113) return ftm_read(e, a, v);
	if (a >= 0x120 && a <= 0x12F) return int_reg_read(e, a, v);
	if (a >= 0x140 && a <= 0x17F) return mscan_read(e, a, v);
	if (a >= 0x2C0 && a <= 0x2EF) return atd_read(e, a, v);
	if (a >= 0x300 && a <= 0x327) return pwm_read(e, a, v);
	if (a >= 0x340 && a <= 0x367) return pit_read(e, a, v);
	return false;
}
static bool reg_write(emu_t *e, uint16_t a, uint8_t v)
{
	if (a <= 0x0F || a == 0x1E || (a >= 0x30 && a <= 0x33) || (a >= 0x240 && a <= 0x27F) || (a >= 0x368 && a <= 0x37F))
		return port_write(e, a, v);
	if (a >= 0x10 && a <= 0x17) { e->regs[a] = v; return true; }
	if (a >= 0x34 && a <= 0x3F) return crg_write(e, a, v);
	if (a >= 0x40 && a <= 0x7F) return ect_write(e, a, v);
	if (a >= 0x100 && a <= 0x113) return ftm_write(e, a, v);
	if (a >= 0x120 && a <= 0x12F) return int_reg_write(e, a, v);
	if (a >= 0x140 && a <= 0x17F) return mscan_write(e, a, v);
	if (a >= 0x2C0 && a <= 0x2EF) return atd_write(e, a, v);
	if (a >= 0x300 && a <= 0x327) return pwm_write(e, a, v);
	if (a >= 0x340 && a <= 0x367) return pit_write(e, a, v);
	return false;
}

uint8_t mem_peek8(emu_t *e, uint32_t g)
{
	if (g < 0x800) {
		if (g == 0x44 || g == 0x45) { uint16_t t = ect_tcnt(e); return g == 0x44 ? (uint8_t)(t >> 8) : (uint8_t)t; }
		return e->regs[g];
	}
	if (g >= G_RAM && g < G_RAM + G_RAM_N) return e->ram[g - G_RAM];
	if (g >= G_DFLASH && g < G_DFLASH + EMU_DFLASH_SIZE) return e->dflash[g - G_DFLASH];
	if (g >= G_EEE && g < G_EEE + G_EEE_N) return e->eee[g - G_EEE];
	int o = pflash_offset(g);
	if (o >= 0) return e->pflash[o];
	return 0xFF;
}

static void mtrace_note(emu_t *e, uint32_t g, uint8_t v, uint8_t w)
{
	if (g < e->mtrace_lo || g > e->mtrace_hi) return;
	if (e->mlog_n < EMU_MEM_LOG) e->mlog[e->mlog_n] = (emu_mem_access){ g, e->gpc, v, w };
	e->mlog_n++;
}

static uint8_t read8(emu_t *e, uint32_t g);

uint8_t mem_read8(emu_t *e, uint32_t g)
{
	uint8_t v = read8(e, g);
	if (e->mtrace && !e->fetching) mtrace_note(e, g, v, 0);
	return v;
}

static uint8_t read8(emu_t *e, uint32_t g)
{
	e->cycles++;
	if (g < 0x800) {
		uint8_t v;
		if (reg_read(e, (uint16_t)g, &v)) return v;
		reg_note(e, (uint16_t)g, 0);
		return e->regs[g];
	}
	if (g >= G_RAM && g < G_RAM + G_RAM_N) return e->ram[g - G_RAM];
	if (g >= G_DFLASH && g < G_DFLASH + EMU_DFLASH_SIZE) return e->dflash[g - G_DFLASH];
	if (g >= G_EEE && g < G_EEE + G_EEE_N) return e->eee[g - G_EEE];
	int o = pflash_offset(g);
	if (o >= 0) return e->pflash[o];
	unmapped(e, g, 0);
	return 0xFF;
}

void mem_write8(emu_t *e, uint32_t g, uint8_t v)
{
	if (e->mtrace) mtrace_note(e, g, v, 1);
	e->cycles++;
	if (g < 0x800) {
		if (reg_write(e, (uint16_t)g, v)) return;
		reg_note(e, (uint16_t)g, 1);
		e->regs[g] = v;
		return;
	}
	if (g >= G_RAM && g < G_RAM + G_RAM_N) { e->ram[g - G_RAM] = v; return; }
	if (g >= G_EEE && g < G_EEE + G_EEE_N) { e->eee[g - G_EEE] = v; return; }
	/* D-Flash, P-Flash 는 Flash 명령으로만 바뀐다 */
	unmapped(e, g, 1);
}
