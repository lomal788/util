/* CRG: PLL 잠금, 플래그, COP.
 * - SYNR/REFDV/POSTDIV 를 쓰면 잠금이 풀리고(LOCK=0, LOCKIF=1) LOCK_DELAY 사이클 뒤 다시 잠긴다(LOCK=1, LOCKIF=1).
 *   부팅 코드(FE:8000)는 LOCKIF 를 지운 뒤 다시 서기를, 이어서 LOCK 을 기다린다.
 * - COP 는 ARMCOP(55, AA) 기록만 받고 리셋하지 않는다. RTI 는 쓰지 않으므로 주기를 만들지 않는다.
 */
#include "../emu_int.h"

#define CRGFLG 0x37
#define LOCK_DELAY 2000

void crg_update(emu_t *e)
{
	if (e->crg_lock_at && e->cycles >= e->crg_lock_at) {
		e->crg_lock_at = 0;
		e->regs[CRGFLG] |= 0x18;
	}
}

void crg_reset(emu_t *e)
{
	e->regs[CRGFLG] = 0x40 | 0x08; /* PORF, LOCK */
	e->crg_lock_at = 0;
}

bool crg_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a == CRGFLG) { crg_update(e); *v = e->regs[a]; return true; }
	if (a == 0x3F) { *v = 0; return true; }
	*v = e->regs[a];
	return true;
}

bool crg_write(emu_t *e, uint16_t a, uint8_t v)
{
	switch (a) {
	case CRGFLG:
		/* 1 을 쓰면 지워지는 비트: RTIF PORF LVRF LOCKIF ILAF SCMIF */
		e->regs[a] = (uint8_t)(e->regs[a] & ~(v & 0xF6));
		return true;
	case 0x34: case 0x35: case 0x36:
		e->regs[a] = v;
		e->regs[CRGFLG] = (uint8_t)((e->regs[CRGFLG] & ~0x08) | 0x10);
		e->crg_lock_at = e->cycles + LOCK_DELAY;
		return true;
	case 0x3F:
		e->regs[a] = v;
		return true;
	default:
		e->regs[a] = v;
		return true;
	}
}
