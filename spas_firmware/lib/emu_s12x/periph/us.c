/* 초음파 센서 선 모델(보드 배선). 근거와 측정 순서는 notes/emu.md 8절.
 *
 * 1. PWM 채널 3 → XIRQ: 원본은 PWM 3(채널 2:3 연결, 클럭 SB)의 듀티를 늘 주기 - 1 로 둔다. 극성 1 이면 주기 끝에서 한 클럭 동안
 *    Low 가 되고, 이 펄스가 XIRQ 핀으로 이어져 송신 상태 기계(FF:C000)를 한 단계씩 진행시킨다고 본다.
 *    주기 레지스터는 주기 끝에서 새 값을 읽는다(하드웨어 이중 버퍼). 펄스는 XIRQ 에 들어가면 내린다(한 펄스 = 한 번).
 * 2. 에코: 채널 n(ECT IOC n = PTT 핀 n)의 TIE 비트가 0 → 1 이 되는 순간을 측정 시작 t0 로 본다. emu_us_set_echo 로 정한
 *    시각에 PTT 핀을 내리고(에코 시작) 올린다(에코 끝). 채널의 TCTL 에지 설정이 맞으면 그 시각의 TCNT 를 TCn 에 넣고
 *    TFLG1 비트를 세운다(인터럽트는 int.c 가 TIE 와 함께 본다).
 * 3. 센서 선 되읽기(단선·단락 검사): 센서마다 송신 출력 1개와 수신 선 1개가 1:1 로 이어져 있다고 본다. 송신 출력이 켜지면 수신 선이
 *    Low 로 읽힌다. isr_xirq 는 단계 5(FF:C3BC)에서 송신 전 선이 High 인지(아니면 상태 0x02), 단계 6(FF:C3F1)에서 송신 중 선이
 *    Low 인지(아니면 0x01) 본다. 대응: PORTA 비트 0–5 → PTT 비트 0–5, PORTA 비트 6·7 → PORTB 비트 5·6, PTS 비트 6·7 → PORTB 비트 4·7.
 *    PORTB 비트 4–7 은 평소 High(풀업). notes/emu.md §8.7.
 * 4. 진단 주기: isr_xirq 는 패턴 5·6 에서만 단계 2 에 명령 펄스를 한 번 더 보낸다(패턴 표 +4 워드). 이 주기의 기록은 FUN_7c12af 가
 *    센서 자기 진단 응답으로 분류하고, 나머지 패턴(0–4)의 기록은 거리로 쓴다. TIE 를 모두 끈 뒤(단계 1) 송신 출력이 두 번 이상 켜졌으면
 *    진단 주기로 보고, 그때 무장하는 채널은 emu_us_set_echo_diag 로 정한 에코를 쓴다(정하지 않았으면 보통 에코). notes/emu.md §8.9.
 * 5. 측면 주기: 패턴 4 는 측면 센서(id 10·1F, 수신 선 PORTB b4·b7)를 재며 기록 ch6·7 을 거리로 읽는다. 이 패턴과 진단 패턴 6 만
 *    PORTB 바이트(= DDRB)가 6F 라 PORTB b4·b7 이 둘 다 입력이다. 진단 주기가 아니고 무장 순간 DDRB b4·b7 이 0 이면 측면 주기로 보고
 *    emu_us_set_echo_side 의 에코를 쓴다.
 * 시간 변환: 사이클 = µs × 버스 클럭 / 10^6. 에뮬레이터는 버스 접근 1 회를 1 사이클로 세므로, 이 값은 TCNT 와 같은 척도다.
 */
#include <string.h>

#include "../emu_int.h"

#define PWME     0x300
#define PWMPOL   0x301
#define PWMCLK   0x302
#define PWMPRCLK 0x303
#define PWMCTL   0x305
#define PWMSCLB  0x309
#define PWMCNT3  0x30F
#define PWMPER2  0x316
#define PWMPER3  0x317
#define TIOS     0x40
#define TCTL3    0x4A
#define TCTL4    0x4B
#define TFLG1    0x4E
#define TC0      0x50
#define PTT      0x240

#define PORTA    0x000
#define PORTB    0x001
#define DDRA     0x002
#define DDRB     0x003
#define PTS      0x248
#define DDRS     0x24A

/* port_read 가 부른다: 초음파 모델이 켜져 있으면 센서 수신 선(PTT 0–5, PORTB 4–7)의 핀 값을 송신 출력에 맞춰 바꾼다 */
uint8_t us_line_pins(const emu_t *e, uint16_t data, uint8_t pins)
{
	if (!e->us.on) return pins;
	uint8_t a = (uint8_t)(e->regs[PORTA] & e->regs[DDRA]);
	uint8_t s = (uint8_t)(e->regs[PTS] & e->regs[DDRS]);
	if (data == PTT) return (uint8_t)(pins & ~(a & 0x3F));
	if (data == PORTB) {
		uint8_t low = (uint8_t)((a & 0x40 ? 0x20 : 0) | (a & 0x80 ? 0x40 : 0) | (s & 0x40 ? 0x10 : 0) | (s & 0x80 ? 0x80 : 0));
		return (uint8_t)((pins & 0x0F) | (0xF0 & ~low));
	}
	return pins;
}

uint32_t emu_bus_hz(const emu_t *e)
{
	const uint8_t *r = e->regs;
	uint64_t osc = e->us.osc_hz;
	if (!(r[0x39] & 0x80)) return (uint32_t)(osc / 2); /* CLKSEL.PLLSEL 이 꺼져 있으면 오실레이터 / 2 */
	uint64_t vco = 2 * osc * ((r[0x34] & 0x3F) + 1) / ((r[0x35] & 0x3F) + 1);
	uint8_t post = r[0x36] & 0x1F;
	uint64_t pll = post ? vco / (2u * post) : vco;
	return (uint32_t)(pll / 2);
}

void emu_set_osc_hz(emu_t *e, uint32_t hz) { e->us.osc_hz = hz ? hz : 8000000u; }

static uint64_t us_cycles(const emu_t *e, uint32_t us) { return (uint64_t)us * emu_bus_hz(e) / 1000000u; }

void us_reset(emu_t *e)
{
	bool on = e->us.on;
	uint32_t osc = e->us.osc_hz;
	emu_us_echo echo[EMU_US_CHANNELS];
	emu_us_echo diag[EMU_US_CHANNELS], side[EMU_US_CHANNELS];
	memcpy(echo, e->us.echo, sizeof echo);
	memcpy(diag, e->us.diag, sizeof diag);
	memcpy(side, e->us.side, sizeof side);
	memset(&e->us, 0, sizeof e->us);
	e->us.on = on;
	e->us.osc_hz = osc ? osc : 8000000u;
	memcpy(e->us.echo, echo, sizeof echo);
	memcpy(e->us.diag, diag, sizeof diag);
	memcpy(e->us.side, side, sizeof side);
	if (on) e->port.value[PTT] = 0xFF; /* 센서 선 해제: High */
}

void emu_us_enable(emu_t *e, bool on)
{
	e->us.on = on;
	if (!on) { e->us.armed = 0; e->us.xirq_pulse = false; e->us.pwm_running = false; }
	else e->port.value[PTT] = 0xFF;
}

void emu_us_set_echo(emu_t *e, uint8_t ch, const emu_us_echo *echo)
{
	if (ch >= EMU_US_CHANNELS) return;
	if (echo) {
		e->us.echo[ch] = *echo;
		if (e->us.echo[ch].count > EMU_US_PULSES) e->us.echo[ch].count = EMU_US_PULSES;
	}
	else memset(&e->us.echo[ch], 0, sizeof e->us.echo[ch]);
}

void emu_us_set_echo_diag(emu_t *e, uint8_t ch, const emu_us_echo *echo)
{
	if (ch >= EMU_US_CHANNELS) return;
	if (echo) {
		e->us.diag[ch] = *echo;
		if (e->us.diag[ch].count > EMU_US_PULSES) e->us.diag[ch].count = EMU_US_PULSES;
	}
	else memset(&e->us.diag[ch], 0, sizeof e->us.diag[ch]);
}

void emu_us_set_echo_side(emu_t *e, uint8_t ch, const emu_us_echo *echo)
{
	if (ch >= EMU_US_CHANNELS) return;
	if (echo) {
		e->us.side[ch] = *echo;
		if (e->us.side[ch].count > EMU_US_PULSES) e->us.side[ch].count = EMU_US_PULSES;
	}
	else memset(&e->us.side[ch], 0, sizeof e->us.side[ch]);
}

/* 이번 측정에 쓰는 에코 */
static const emu_us_echo *cur(const emu_t *e, int ch)
{
	if (e->us.use_diag & (1u << ch)) return &e->us.diag[ch];
	if (e->us.use_side & (1u << ch)) return &e->us.side[ch];
	return &e->us.echo[ch];
}

/* port_write 가 부른다: PORTA·PTS 쓰기마다 송신 출력이 새로 켜졌는지 센다 */
void us_port_write(emu_t *e, uint16_t a)
{
	if (!e->us.on || (a != PORTA && a != PTS)) return;
	uint16_t drv = (uint16_t)((e->regs[PTS] & e->regs[DDRS] & 0xC0) << 8 | (e->regs[PORTA] & e->regs[DDRA]));
	bool on = drv != 0;
	e->us.drive_or |= drv;
	if (on && !e->us.drive_on && e->us.bursts < 255) e->us.bursts++;
	e->us.drive_on = on;
}

void emu_us_get_stats(const emu_t *e, emu_us_stats *s) { *s = e->us.st; }

/* PWM 3 의 한 클럭(버스 사이클 수) */
static uint64_t pwm3_clock(const emu_t *e)
{
	const uint8_t *r = e->regs;
	uint64_t b = 1ull << ((r[PWMPRCLK] >> 4) & 7);
	if (!(r[PWMCLK] & 0x08)) return b;
	uint32_t scl = r[PWMSCLB] ? r[PWMSCLB] : 256;
	return b * 2 * scl;
}

static uint32_t pwm3_period(const emu_t *e)
{
	const uint8_t *r = e->regs;
	if (r[PWMCTL] & 0x20) return (uint32_t)(r[PWMPER2] << 8 | r[PWMPER3]);
	return r[PWMPER3];
}

/* PWMCNT 쓰기: 계수기 0, 주기·듀티 버퍼 즉시 적재(S12XPWM). 채널 3 이면 그 순간부터 새 주기를 센다.
 * isr_xirq 는 PER·DTY 를 쓴 뒤 PWMCNT23 = 0 을 써서 다음 XIRQ 까지의 시간을 정한다(FF:C4C6–C4D0). */
void us_pwm_cnt_write(emu_t *e, uint16_t a)
{
	us_t *u = &e->us;
	bool con23 = (e->regs[PWMCTL] & 0x20) != 0;
	if (!u->on || !(a == PWMCNT3 || (con23 && a == PWMCNT3 - 1))) return;
	if (!(e->regs[PWME] & 0x08)) return;
	uint32_t per = pwm3_period(e);
	u->pwm_running = per != 0;
	u->pwm_next = e->cycles + per * pwm3_clock(e);
}

static void schedule(emu_t *e, int ch)
{
	us_t *u = &e->us;
	int k = u->next[ch];
	const emu_us_pulse *p = &cur(e, ch)->p[k >> 1];
	uint32_t at = p->start_us + ((k & 1) ? p->width_us : 0);
	u->edge_at[ch] = u->t0[ch] + us_cycles(e, at);
}

void us_tie_write(emu_t *e, uint8_t old, uint8_t v)
{
	us_t *u = &e->us;
	if (!u->on) return;
	if (!v) { u->bursts = 0; u->drive_or = 0; return; }    /* 단계 1: TIE 를 모두 끔 = 새 주기 */
	bool diag = u->bursts >= 2;
	bool side = !diag && !(e->regs[DDRB] & 0x90);
	uint8_t rise = (uint8_t)(v & ~old);
	for (int ch = 0; rise && ch < EMU_US_CHANNELS; ch++) {
		uint8_t bit = (uint8_t)(1u << ch);
		if (!(rise & bit)) continue;
		u->st.arms++;
		e->port.value[PTT] |= bit;
		if (diag && u->diag[ch].count) u->use_diag |= bit;
		else u->use_diag &= (uint8_t)~bit;
		if (side && u->side[ch].count) u->use_side |= bit;
		else u->use_side &= (uint8_t)~bit;
		if (u->use_diag & bit) u->st.diag_arms++;
		if (u->use_side & bit) u->st.side_arms++;
		if (!cur(e, ch)->count) { u->armed &= (uint8_t)~bit; continue; }
		u->t0[ch] = e->cycles;
		u->next[ch] = 0;
		schedule(e, ch);
		u->armed |= bit;
	}
}

static void edge(emu_t *e, int ch)
{
	us_t *u = &e->us;
	uint8_t bit = (uint8_t)(1u << ch);
	int k = u->next[ch];
	bool fall = !(k & 1);
	if (fall) e->port.value[PTT] &= (uint8_t)~bit;
	else e->port.value[PTT] |= bit;
	u->st.edges++;
	uint8_t tctl = ch >= 4 ? e->regs[TCTL3] : e->regs[TCTL4];
	uint8_t edg = (uint8_t)((tctl >> (2 * (ch & 3))) & 3); /* 비트 1 = 하강(EDGnB), 비트 0 = 상승(EDGnA) */
	if (!(e->regs[TIOS] & bit) && (fall ? (edg & 2) : (edg & 1))) {
		uint16_t t = ect_tcnt_at(e, u->edge_at[ch]);
		e->regs[TC0 + 2 * ch] = (uint8_t)(t >> 8);
		e->regs[TC0 + 2 * ch + 1] = (uint8_t)t;
		e->regs[TFLG1] |= bit;
		u->st.captures++;
	}
	u->next[ch] = (uint8_t)(k + 1);
	if (u->next[ch] >= 2 * cur(e, ch)->count) u->armed &= (uint8_t)~bit;
	else schedule(e, ch);
}

void us_update(emu_t *e)
{
	us_t *u = &e->us;
	if (!u->on) return;

	/* PWM 3 → XIRQ */
	if (e->regs[PWME] & 0x08) {
		uint64_t clk = pwm3_clock(e);
		if (!u->pwm_running) {
			uint32_t per = pwm3_period(e);
			if (per) { u->pwm_running = true; u->pwm_next = e->cycles + per * clk; }
		}
		while (u->pwm_running && e->cycles + clk >= u->pwm_next) { /* 주기의 마지막 한 클럭이 Low */
			u->xirq_pulse = true;
			u->pulse_end = u->pwm_next;
			u->st.xirq_pulses++;
			uint32_t per = pwm3_period(e);
			if (!per) { u->pwm_running = false; break; }
			u->pwm_next += per * clk;
		}
	}
	else u->pwm_running = false;
	if (u->xirq_pulse && e->cycles >= u->pulse_end) u->xirq_pulse = false;

	/* 에코 에지 */
	for (int ch = 0; u->armed && ch < EMU_US_CHANNELS; ch++)
		while ((u->armed & (1u << ch)) && e->cycles >= u->edge_at[ch]) edge(e, ch);
}
