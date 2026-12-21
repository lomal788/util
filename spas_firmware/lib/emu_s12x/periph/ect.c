/* ECT: 자유 계수기 TCNT, 입력 캡처, 출력 비교.
 *
 * 스케줄러 틱은 이 TCNT 를 폴링해서 만든다(F9:8D18 이 TSCR1=A8, PTPSR=5F 를 쓴다).
 * TCNT = 기준값 + (사이클 - 기준 사이클) / 분주. 분주는 TSCR1.PRNT 면 PTPSR+1, 아니면 2^TSCR2.PR.
 * 사이클은 에뮬레이터의 버스 접근 수이므로 실제 시간과 비례할 뿐 같지 않다.
 *
 * 레지스터: TIOS 40, CFORC 41, OC7M 42, OC7D 43, TCNT 44–45, TSCR1 46, TTOV 47, TCTL1–4 48–4B,
 *          TIE 4C, TSCR2 4D, TFLG1 4E, TFLG2 4F, TC0–7 50–5F, PACTL 60 …, PTPSR 6E, PTMCPSR 6F.
 * 입력 캡처는 emu_ect_edge() 로 직접 일으키거나, 초음파 모델(us.c)이 센서 선 에지 시각의 TCNT 로 일으킨다.
 */
#include "../emu_int.h"

#define TIOS  0x40
#define CFORC 0x41
#define TSCR1 0x46
#define TIE   0x4C
#define TSCR2 0x4D
#define TFLG1 0x4E
#define TFLG2 0x4F
#define TC0   0x50
#define PTPSR 0x6E

static uint32_t prescale(emu_t *e)
{
	if (e->regs[TSCR1] & 0x08) return (uint32_t)e->regs[PTPSR] + 1;
	return 1u << (e->regs[TSCR2] & 7);
}

uint16_t ect_tcnt(emu_t *e)
{
	if (!(e->regs[TSCR1] & 0x80)) return e->ect.base_tcnt;
	return (uint16_t)(e->ect.base_tcnt + (e->cycles - e->ect.base_cycle) / prescale(e));
}

/* 지나간(또는 조금 뒤) 사이클의 TCNT. 같은 분주 구간 안에서만 정확하다(초음파 에지 캡처용) */
uint16_t ect_tcnt_at(emu_t *e, uint64_t cycle)
{
	if (!(e->regs[TSCR1] & 0x80)) return e->ect.base_tcnt;
	if (cycle >= e->ect.base_cycle) return (uint16_t)(e->ect.base_tcnt + (cycle - e->ect.base_cycle) / prescale(e));
	return (uint16_t)(e->ect.base_tcnt - (e->ect.base_cycle - cycle + prescale(e) - 1) / prescale(e));
}

/* 분주·동작 설정이 바뀌기 직전에 부른다 */
void ect_rebase(emu_t *e)
{
	e->ect.base_tcnt = ect_tcnt(e);
	e->ect.base_cycle = e->cycles;
}

void ect_reset(emu_t *e)
{
	e->ect.base_cycle = 0;
	e->ect.base_tcnt = 0;
	e->ect.last_tcnt = 0;
}

static uint16_t tc(emu_t *e, int ch) { return (uint16_t)(e->regs[TC0 + 2 * ch] << 8 | e->regs[TC0 + 2 * ch + 1]); }

/* 지난 검사 이후 TCNT 가 지나간 출력 비교 값, 오버플로를 플래그로 */
void ect_update(emu_t *e)
{
	if (!(e->regs[TSCR1] & 0x80)) return;
	uint16_t now = ect_tcnt(e), last = e->ect.last_tcnt;
	if (now == last) return;
	uint16_t span = (uint16_t)(now - last);
	uint8_t oc = e->regs[TIOS];
	for (int ch = 0; oc && ch < 8; ch++) {
		if (!(oc & (1u << ch))) continue;
		if ((uint16_t)(tc(e, ch) - last - 1) < span) e->regs[TFLG1] |= (uint8_t)(1u << ch);
	}
	/* TCRE: TC7 일치에서 TCNT 를 0 으로 */
	if ((e->regs[TSCR2] & 0x08) && (oc & 0x80) && (uint16_t)(tc(e, 7) - last - 1) < span) {
		e->ect.base_tcnt = (uint16_t)(now - tc(e, 7));
		e->ect.base_cycle = e->cycles;
		now = e->ect.base_tcnt;
	} else if (now < last) {
		e->regs[TFLG2] |= 0x80; /* TOF */
	}
	e->ect.last_tcnt = now;
}

bool ect_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a == 0x44 || a == 0x45) {
		uint16_t t = ect_tcnt(e);
		*v = a == 0x44 ? (uint8_t)(t >> 8) : (uint8_t)t;
		if ((e->regs[TSCR1] & 0x10) && a == 0x44) e->regs[TFLG2] &= 0x7F; /* TFFCA: TCNT 읽기로 TOF 지움 */
		return true;
	}
	if (a >= TC0 && a <= 0x5F) {
		*v = e->regs[a];
		if ((e->regs[TSCR1] & 0x10) && !(a & 1)) e->regs[TFLG1] &= (uint8_t)~(1u << ((a - TC0) >> 1));
		return true;
	}
	if (a <= 0x4F || a == PTPSR) { *v = e->regs[a]; return true; }
	return false; /* 펄스 누산기, 모듈러스 계수기, 지연 계수기 등: 기록만 */
}

bool ect_write(emu_t *e, uint16_t a, uint8_t v)
{
	switch (a) {
	case 0x44: case 0x45:
		return true; /* 일반 모드에서 TCNT 쓰기는 무시된다 */
	case TSCR1:
		ect_rebase(e);
		e->regs[a] = v;
		e->ect.last_tcnt = ect_tcnt(e);
		return true;
	case TSCR2: case PTPSR:
		ect_rebase(e);
		e->regs[a] = v;
		return true;
	case CFORC:
		e->regs[TFLG1] |= v; /* 강제 출력 비교: 플래그만 */
		return true;
	case TIE:
		us_tie_write(e, e->regs[TIE], v); /* 초음파 측정 시작(채널 TIE 0 → 1) */
		e->regs[TIE] = v;
		return true;
	case TFLG1: case TFLG2:
		if (!(e->regs[TSCR1] & 0x10)) e->regs[a] &= (uint8_t)~v;
		return true;
	}
	if (a >= TC0 && a <= 0x5F) {
		e->regs[a] = v;
		if (e->regs[TSCR1] & 0x10) e->regs[TFLG1] &= (uint8_t)~(1u << ((a - TC0) >> 1));
		return true;
	}
	if (a <= 0x4F) { e->regs[a] = v; return true; }
	return false;
}

void emu_ect_edge(emu_t *e, int ch)
{
	if (ch < 0 || ch > 7 || (e->regs[TIOS] & (1u << ch))) return;
	uint16_t t = ect_tcnt(e);
	e->regs[TC0 + 2 * ch] = (uint8_t)(t >> 8);
	e->regs[TC0 + 2 * ch + 1] = (uint8_t)t;
	e->regs[TFLG1] |= (uint8_t)(1u << ch);
}
