/* ATD0 (02C0–02EF): ATDCTL5 를 쓰면 변환 시퀀스가 즉시 끝난다.
 * 레지스터: ATDCTL0–5 2C0–2C5, ATDSTAT0 2C6, ATDCMPE 2C8–2C9, ATDSTAT2 2CA–2CB, ATDDIEN 2CC–2CD,
 *          ATDCMPHT 2CE–2CF, ATDDR0–15 2D0–2EF.
 * 입력값은 emu_atd_set() 의 오른쪽 정렬 12비트 값. ATDCTL1.SRES 로 8/10/12비트로 줄이고 DJM 으로 정렬한다.
 * emu_atd_link() 로 묶은 채널은 변환 순간의 출력 래치(포트 데이터 레지스터 & mask)로 on/off 값을 고른다.
 * 앱은 PP7·PP6 출력 피드백을 ch6·ch8 로 감시한다(notes/emu.md §8.5).
 */
#include "../emu_int.h"

#define CTL1  0x2C1
#define CTL3  0x2C3
#define CTL5  0x2C5
#define STAT0 0x2C6
#define STAT2 0x2CA

void atd_reset(emu_t *e)
{
	for (int i = 0; i < 16; i++) e->atd.value[i] = 0;
	/* link 는 시험 설정이라 리셋에서 유지한다 */
	e->atd.done_cycle = 0;
	e->regs[0x2C3] = 0x20;
	e->regs[0x2C4] = 0x05;
	e->regs[CTL1] = 0x2F;
}

static uint16_t result(emu_t *e, uint16_t raw)
{
	int bits = 8;
	switch ((e->regs[CTL1] >> 5) & 3) {
	case 1: bits = 10; break;
	case 2: case 3: bits = 12; break;
	}
	uint16_t v = (uint16_t)(raw >> (12 - bits));
	if (e->regs[CTL3] & 0x80) return v;          /* 오른쪽 정렬 */
	return (uint16_t)(v << (16 - bits));        /* 왼쪽 정렬 */
}

static void convert(emu_t *e)
{
	uint8_t c5 = e->regs[CTL5];
	int n = (e->regs[CTL3] >> 3) & 0x0F;
	if (n == 0) n = 16;
	int ch = c5 & 0x0F;
	int mult = (c5 & 0x10) != 0;
	uint16_t ccf = 0;
	for (int i = 0; i < n; i++) {
		int src = mult ? (ch + i) & 0x0F : ch;
		const atd_link_t *l = &e->atd.link[src];
		uint16_t raw = e->atd.value[src];
		if (l->addr) raw = (e->regs[l->addr] & l->mask) ? l->on : l->off;
		uint16_t v = result(e, raw);
		e->regs[0x2D0 + 2 * i] = (uint8_t)(v >> 8);
		e->regs[0x2D1 + 2 * i] = (uint8_t)v;
		ccf |= (uint16_t)(1u << i);
	}
	e->regs[STAT2] = (uint8_t)(ccf >> 8);
	e->regs[STAT2 + 1] = (uint8_t)ccf;
	e->regs[STAT0] |= 0x80; /* SCF */
}

void atd_update(emu_t *e) { (void)e; }

bool atd_read(emu_t *e, uint16_t a, uint8_t *v)
{
	*v = e->regs[a];
	return true;
}

bool atd_write(emu_t *e, uint16_t a, uint8_t v)
{
	if (a == STAT0) { e->regs[a] &= (uint8_t)~(v & 0xB0); return true; } /* SCF ETORF FIFOR */
	if (a == STAT2 || a == STAT2 + 1 || a >= 0x2D0) return true;
	e->regs[a] = v;
	if (a == CTL5) {
		e->regs[STAT0] &= 0x7F;
		convert(e);
	}
	return true;
}

void emu_atd_set(emu_t *e, int ch, uint16_t value)
{
	if (ch >= 0 && ch < 16) e->atd.value[ch] = value & 0x0FFF;
}

void emu_atd_link(emu_t *e, int ch, uint16_t addr, uint8_t mask, uint16_t on, uint16_t off)
{
	if (ch < 0 || ch >= 16) return;
	atd_link_t *l = &e->atd.link[ch];
	l->addr = addr;
	l->mask = mask;
	l->on = on & 0x0FFF;
	l->off = off & 0x0FFF;
}
