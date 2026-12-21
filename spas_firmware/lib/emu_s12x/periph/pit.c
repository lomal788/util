/* PIT: 주기 인터럽트 타이머 8채널.
 * 레지스터: PITCFLMT 340, PITFLT 341, PITCE 342, PITMUX 343, PITINTE 344, PITTF 345,
 *          PITMTLD0–1 346–347, PITLD0/PITCNT0 348–34B, … PITLD7/PITCNT7 364–367.
 * 주기 = (PITMTLD[mux]+1) × (PITLD+1) 사이클. PITCNT 읽기는 남은 값을 근사한다.
 */
#include "../emu_int.h"

#define PITCFLMT 0x340
#define PITCE    0x342
#define PITMUX   0x343
#define PITTF    0x345

static uint64_t period(emu_t *e, int ch)
{
	int mt = (e->regs[PITMUX] >> ch) & 1;
	uint32_t m = (uint32_t)e->regs[0x346 + mt] + 1;
	uint32_t ld = (uint32_t)(e->regs[0x348 + 4 * ch] << 8 | e->regs[0x349 + 4 * ch]) + 1;
	return (uint64_t)m * ld;
}

static void restart(emu_t *e, int ch)
{
	e->pit.period[ch] = period(e, ch);
	e->pit.next[ch] = e->cycles + e->pit.period[ch];
}

void pit_reset(emu_t *e)
{
	for (int ch = 0; ch < 8; ch++) e->pit.next[ch] = e->pit.period[ch] = 0;
}

void pit_update(emu_t *e)
{
	if (!(e->regs[PITCFLMT] & 0x80)) return;
	uint8_t ce = e->regs[PITCE];
	for (int ch = 0; ce && ch < 8; ch++) {
		if (!(ce & (1u << ch)) || !e->pit.period[ch]) continue;
		while (e->cycles >= e->pit.next[ch]) {
			e->regs[PITTF] |= (uint8_t)(1u << ch);
			e->pit.next[ch] += e->pit.period[ch];
		}
	}
}

bool pit_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a >= 0x348 && (a & 2)) { /* PITCNT */
		int ch = (a - 0x348) >> 2;
		uint16_t cnt = 0;
		if (e->pit.period[ch] && e->pit.next[ch] > e->cycles) {
			int mt = (e->regs[PITMUX] >> ch) & 1;
			cnt = (uint16_t)((e->pit.next[ch] - e->cycles) / ((uint32_t)e->regs[0x346 + mt] + 1));
		}
		*v = (a & 1) ? (uint8_t)cnt : (uint8_t)(cnt >> 8);
		return true;
	}
	*v = e->regs[a];
	return true;
}

bool pit_write(emu_t *e, uint16_t a, uint8_t v)
{
	switch (a) {
	case PITTF:
		e->regs[a] &= (uint8_t)~v;
		return true;
	case 0x341: /* PITFLT: 강제 재적재 */
		for (int ch = 0; ch < 8; ch++) if (v & (1u << ch)) restart(e, ch);
		return true;
	case PITCE: {
		uint8_t on = (uint8_t)(v & ~e->regs[a]);
		e->regs[a] = v;
		for (int ch = 0; ch < 8; ch++) if (on & (1u << ch)) restart(e, ch);
		return true;
	}
	case PITCFLMT:
		e->regs[a] = v & 0xE0;
		if (v & 0x01) for (int ch = 0; ch < 8; ch++) restart(e, ch); /* PFLMT0 */
		return true;
	}
	if (a >= 0x348 && (a & 2)) return true; /* PITCNT 는 읽기 전용 */
	e->regs[a] = v;
	return true;
}
