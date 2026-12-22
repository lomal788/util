/* 스케줄러 (sched.h) */
#include "sched.h"

#include "spas_ext.h"

#define PERIOD 2500u           /* 09C4: TCNT 2 us × 2500 = 5 ms */

uint8_t sched_ram[16];
uint8_t sched_tick[2] = { 0xFF, 0xFF };   /* 시작 코드(FF:8F40)가 넣는 처음 값: 첫 틱이 0 이 되어 슬롯 0 부터 돈다 */
uint8_t sched_mark[1];
const sched_call *const *sched_table = sched_slots;

#define S(a) sched_ram[(a) - 0x354Cu]
static uint16_t r16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static void w16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }

void sched_boot(void)
{
	if (sched_mark[0] != 0) sched_mark[0] = 2;
}

void sched_start(void)
{
	w16(&S(0x3557), spas_tcnt());
}

uint8_t sched_pick(void)
{
	uint16_t next = r16(&S(0x3557));
	if ((uint16_t)(next - spas_tcnt()) >= PERIOD) {        /* 지났다: 뺀 값이 음수로 넘친다 */
		w16(&S(0x3557), (uint16_t)(next + PERIOD));
		w16(sched_tick, (uint16_t)(r16(sched_tick) + 1u));
		if (r16(sched_tick) == 0xFFFF) sched_mark[0] |= 1;
		S(0x3556)++;
		S(0x3555)++;
		S(0x3554)++;
		return SCHED_TICK;
	}
	if (S(0x3556) >= 4 && S(0x3553) >= 4) { S(0x3556) -= 4; S(0x3553) = 0; }
	if (S(0x3555) >= 10 && S(0x3552) >= 4) { S(0x3555) -= 10; S(0x3552) = 0; }
	if (S(0x3554) >= 20 && S(0x3551) >= 4) { S(0x3554) -= 20; S(0x3551) = 0; }
	if (S(0x3553) < 4) return (uint8_t)(4 + S(0x3553)++);
	if (S(0x3552) < 4) return (uint8_t)(8 + S(0x3552)++);
	if (S(0x3551) < 4) return (uint8_t)(12 + S(0x3551)++);
	S(0x3550) = (uint8_t)((S(0x3550) + 1) & 3);
	return (uint8_t)(16 + S(0x3550));
}

static void run(uint8_t s)
{
	w16(&S(0x354C), sched_addr[s]);
	w16(&S(0x354E), 0xF900);
	for (const sched_call *c = sched_table[s]; c->fn; c++) c->fn();
}

uint8_t sched_step(void)
{
	uint8_t s = sched_pick();
	if (s == SCHED_TICK) {
		run(SCHED_COMMON);
		s = sched_tick[1] & 3;
	}
	run(s);
	return s;
}
