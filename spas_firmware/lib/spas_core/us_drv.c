/* 초음파 센서 구동과 에코 캡처 (원본 FF:C000 XIRQ, FF:C51D–CCB5 ECT0–7, F9:9333 93AD 93CF 949B 9526)
 *
 * 한 번 쏘기 = 기록 하나(REC 0–2). 타이머 인터럽트의 단계(T_STEP):
 *   1 기록을 고른다. 앞 기록의 선 검사 결과를 3582 에 센 뒤 풀어 주고, 준비된 기록이면 패턴에 따라 2·4·5 로
 *   2 첫 펄스 켬(진단 패턴만, 1.25 ms)  3 끔(0.31 ms)  4 앞 구동(패턴 +2)  5 쏘기 전 선 읽기, 구동 켬(패턴 +0, 0.32 ms)
 *   6 쏘는 중의 선 읽기, 끔, t0, 측정 창 열기 → 1
 * [359A] 에 명령 자리가 있으면 그 대신 센서에 72비트 설정 명령(1761 부터 72바이트)을 보낸다. 단계 80–CB.
 * 시간 단위: 타이머 4 µs, 캡처 2 µs.
 */
#include "hal.h"
#include "spas_ext.h"
#include "us.h"
#include "us_mem.h"

#define IDLE 0x1400u                 /* 20.48 ms */
#define D_MASK  0x3572u              /* → 6B28 센서별 듣는 비트 */
#define D_MAP   0x3574u              /* → 6AA8 센서 번호 → 결과 칸 */
#define D_ROWS  0x3576u
#define D_WAIT  0x3577u
#define D_CAP   0x3578u              /* 캡처를 쓸 자리 = 기록 + 7 */
#define D_CUR   0x357Au              /* 지금 패턴 */
#define D_PAT   0x357Cu
#define D_REC   0x357Eu
#define D_PHASE 0x3580u
#define D_BURST 0x3581u              /* 51h = 324 µs */
#define D_LOW0  0x356Eu              /* 쏘기 전에 Low 인 선 */
#define D_HIGH1 0x3570u              /* 쏘는 중에 High 인 선 */
#define CMD     0x359Au

uint16_t us_out;

static void drive(uint16_t v) { us_out = v; hal_us_drive(v); }

/* F9:9333 구동부 초기화. 원본은 PP3 이 출력인지도 확인한다(25A·258 b3, 아니면 BGND) */
void us_drv_init(uint16_t pat, uint8_t rows, uint16_t map, uint16_t mask)
{
	sb(D_ROWS, rows);
	sw(D_MAP, map);
	sw(D_MASK, mask);
	sw(D_HIGH1, 0);
	sw(D_LOW0, 0);
	sw(D_PAT, pat);
	sw(D_CAP, REC(0) + 7u);
	sb(T_SLOT, 0);
	sw(D_REC, REC(0));
	sw(T_OUT, 0);
	sb(D_BURST, 0x51);
	us_out = 0;
	hal_us_start(us_timer_isr, us_capture_isr);
	hal_us_period(IDLE);
}

/* F9:93AD 같은 결과가 이어진 횟수. p +0 결과 +1 횟수(FF 까지) */
void us_line_count(uint8_t res, uint16_t p)
{
	if (p == 0) spas_bgnd(0x7E53B2u);
	if (res != ub(p)) sb(AT(p, 1), 0);
	else if (ub(AT(p, 1)) < 0xFF) sb(AT(p, 1), (uint8_t)(ub(AT(p, 1)) + 1u));
	sb(p, res);
}

/* F9:93CF 설정 8바이트(사양 묶음)를 비트마다 한 바이트인 64 + 8(CRC, 다항식 9B)개로 편다. mask = 센서 묶음 비트 */
void us_cmd_build(uint16_t src, uint16_t dst, uint8_t mask)
{
	uint8_t crc = 0;
	for (unsigned i = 0; i < 0x40; i++) {
		uint8_t bit = (uint8_t)(ub(AT(src, i >> 3)) << (i & 7) & 0x80);
		if (bit) bset(AT(dst, i), mask);
		else bclr(AT(dst, i), mask);
		crc = (uint8_t)((crc << 1) ^ (((crc ^ bit) & 0x80) ? 0x9B : 0));
	}
	for (unsigned i = 0; i < 8; i++) {
		if (crc & 0x80u >> i) bset(AT(dst, 0x40u + i), mask);
		else bclr(AT(dst, 0x40u + i), mask);
	}
}

/* F9:949B 설정의 비트 25 부터 5비트씩 묶어, 모두 1 인 묶음이 어디서 끊기는지로 0–6 을 정한다 */
uint8_t us_cmd_level(uint16_t p)
{
	if (!(ub(AT(p, 7)) & 1)) return 3;
	uint8_t bit = 0x40, idx = 3, v = ub(AT(p, 3)), pos = 0x19, ones = 0, last = 5, n = 0xFF;
	while (pos < 0x3C) {
		if (bit == 0) {
			idx++;
			bit = 0x80;
			v = idx == 7 ? ub(AT(p, 7)) & 0xF0 : ub(AT(p, idx));
		}
		if (bit & v) ones++;
		bit >>= 1;
		pos++;
		if (pos % 5) continue;
		if (ones == 5 && last != 5) {
			if (n <= 3) n--;
			return n;
		}
		n++;
		last = ones;
		ones = 0;
	}
	return n;
}

/* F9:9526 명령 비트 8개를 구동 출력에 편다. 0 과 FF 는 그대로 */
void us_cmd_out(uint8_t v)
{
	uint8_t a = v, s = v;
	if (v != 0 && v != 0xFF) {
		a = s = 0;
		for (unsigned i = 0; i < 4; i++) {
			if (v >> i & 1) a |= (uint8_t)(3u << 2 * i);
			if (v >> (4 + i) & 1) s |= (uint8_t)(3u << 2 * i);
		}

	}
	drive((uint16_t)(s << 8 | a));
}

/* 센서 id 의 선이 lines 에 있으면 결과 비트를 켠다 */
static void mark(uint8_t *res, uint8_t id, uint16_t lines, uint8_t bit)
{
	if (uw(AT(uw(D_MASK), 2u * id)) & lines) *res |= bit;
}
/* 네 센서 9 A | D E. 앞의 것이 없으면(20 이상) 뒤의 것도 보지 않는다 */
static void mark4(uint8_t res[4], const uint8_t id[4], uint16_t lines, uint8_t bit)
{
	for (unsigned k = 0; k < 4; k += 2) {
		if (id[k] >= 0x20) continue;
		mark(&res[k], id[k], lines, bit);
		if (id[k + 1] < 0x20) mark(&res[k + 1], id[k + 1], lines, bit);
	}
}
static void count(uint8_t res, uint8_t id)
{
	if (uw(AT(uw(D_MASK), 2u * id)) & uw(T_SENSE))
		us_line_count(res, (uint16_t)(0x3582u + 2u * ub(AT(uw(D_MAP), id))));
}

/* FF:C022 단계 1. 돌려주는 값 = 다음 인터럽트까지 */
static uint16_t next_shot(void)
{
	hal_us_capture(false);
	if (us_running() != 1) return IDLE;
	uint8_t res[4] = { 0, 0, 0, 0 };
	bool chk = false;
	uint16_t pat = uw(D_CUR), rec = uw(D_REC), per = IDLE;
	const uint8_t id[4] = { ub(AT(pat, 9)), ub(AT(pat, 0xA)), ub(AT(pat, 0xD)), ub(AT(pat, 0xE)) };
	uint16_t lines = uw(AT(pat, 6)) & uw(T_SENSE);
	if (rec == 0) spas_bgnd(0x7FC05Fu);
	if (uw(D_MAP) == 0) spas_bgnd(0x7FC066u);
	if (uw(D_MASK) == 0) spas_bgnd(0x7FC06Du);
	if ((ub(M_READY) & 1) && pat != 0 && uw(pat) != 0 && (ub(rec) & 0x40)) {
		chk = true;
		if (uw(D_LOW0) & lines) mark4(res, id, uw(D_LOW0) & lines, 2);
	}
	if (ub(rec) & 0x40) {                /* 앞 기록을 풀어 준다: E5:8000 이 읽는다 */
		bclr(rec, 0xC0);
		sb(T_SLOT, (uint8_t)(ub(T_SLOT) + 1u));
		if (ub(T_SLOT) >= 3) sb(T_SLOT, 0);
		rec = REC(ub(T_SLOT));
		sw(D_REC, rec);
	}
	if (ub(rec) & 0x80) {
		bset(rec, 0x40);
		sb(T_PAT, ub(rec) & 0x0F);
		uint8_t win = ub(AT(rec, 1));
		sb(T_GAP, ub(AT(rec, 2)));
		sw(T_DRIVE, uw(AT(rec, 3)));
		sw(T_SENSE, uw(AT(rec, 5)));
		if (win + ub(T_GAP) > 0xFA) spas_bgnd(0x7FC132u);
		if (win == 0) spas_bgnd(0x7FC138u);
		if (ub(T_GAP) == 0) spas_bgnd(0x7FC13Eu);
		if (ub(T_SLOT) >= 3) spas_bgnd(0x7FC146u);
		pat = (uint16_t)(uw(D_PAT) + 0x12u * ub(T_PAT));
		sw(D_CUR, pat);
		hal_us_sense(ub(AT(pat, 8)));
		uint16_t w = (uint16_t)(win << 7);       /* 앞 창 끝까지 (창 1 = 512 µs) */
		if (uw(AT(pat, 4)) != 0) {
			if (w <= 0x225) spas_bgnd(0x7FC178u);
			per = (uint16_t)(w - 0x222u);
			sb(T_STEP, 2);
		} else if (uw(AT(pat, 2)) != 0) {
			if (w <= 0x9F) spas_bgnd(0x7FC199u);
			per = (uint16_t)(w - 0x9Cu);
			sb(T_STEP, 4);
		} else if (uw(pat) != 0) {
			if (w <= 0x9F) spas_bgnd(0x7FC1BAu);
			per = (uint16_t)(w - ub(D_BURST));
			sb(T_STEP, 5);
		} else {
			sw(AT(rec, 1), spas_tcnt());
		}
	}
	if (!chk) return per;
	if (uw(D_HIGH1) & lines) mark4(res, id, uw(D_HIGH1) & lines, 1);
	for (unsigned k = 0; k < 4; k += 2) {
		if (id[k] >= 0x20) { if (k) break; continue; }
		if (uw(AT(uw(D_MASK), 2u * id[k])) == 0) spas_bgnd(k ? 0x7FC2D7u : 0x7FC267u);
		count(res[k], id[k]);
		if (id[k + 1] < 0x20) count(res[k + 1], id[k + 1]);
	}
	return per;
}

/* FF:C464 센서 설정 명령. 단계 80–83 시작 신호, 84–CB 비트 72개(켬 – 비트 – 끔), 끝나면 [359A] = 0 */
static uint16_t cmd_step(void)
{
	uint8_t st = ub(T_STEP), ph = ub(D_PHASE);
	if (st < 0x80) {
		us_cmd_out(0);
		hal_us_capture(false);
		sb(T_STEP, 0x80);
		sb(D_PHASE, 0);
		return 0x1388;                   /* 20 ms */
	}
	if (st <= 0x83) {
		us_cmd_out(st & 1 ? 0 : 0xFF);
		sb(T_STEP, (uint8_t)(st + 1u));
		return st == 0x80 || st == 0x83 ? 0x138 : 0x4E;
	}
	if (ph <= 1) {
		uint8_t v = 0xFF;
		if (ph) {
			v = ub(uw(CMD));
			sw(CMD, (uint16_t)(uw(CMD) + 1u));
		}
		us_cmd_out(v);
		sb(D_PHASE, (uint8_t)(ph + 1u));
		return 0x4E;
	}
	us_cmd_out(0);
	sb(D_PHASE, 0);
	sb(T_STEP, (uint8_t)(st + 1u));
	if (ub(T_STEP) == 0xCC) {
		sw(CMD, 0);
		sb(T_STEP, 0);
	}
	return 0x9C;
}

static uint16_t step(void)
{
	uint16_t pat = uw(D_CUR), v, lim;
	uint8_t st = ub(T_STEP);
	switch (st) {
	case 1:
		return next_shot();
	case 2:
		v = uw(AT(pat, 4)) & uw(T_DRIVE);
		sw(T_OUT, v);
		drive(v);
		sb(T_STEP, 3);
		return 0x138;
	case 3:
		drive(0);
		sb(T_STEP, 4);
		return 0x4E;
	case 4:
		v = uw(AT(pat, 4));
		if (!(ub(M_TEST) & 2)) v |= uw(AT(pat, 2));
		v &= uw(T_DRIVE);
		sw(T_OUT, v);
		drive(v);
		sb(T_STEP, uw(pat) == 0 ? 6 : 5);
		return (uint16_t)(uw(pat) == 0 ? 0x9Cu : 0x9Cu - ub(D_BURST));
	case 5:
		sw(D_LOW0, (uint16_t)~hal_us_lines());
		v = uw(pat) & uw(T_DRIVE);
		sw(T_OUT, v);
		drive(us_out | v);
		sb(T_STEP, 6);
		return ub(D_BURST);
	case 6:
		sw(D_HIGH1, hal_us_lines());
		sw(D_CAP, (uint16_t)(uw(D_REC) + 7u));
		sb(T_WIN, ub(AT(uw(D_REC), 1)));
		drive(0);
		v = spas_tcnt();
		sw(T_T0, v);
		sw(AT(uw(D_REC), 1), v);
		lim = (uint16_t)((ub(T_GAP) << 8) - 0x14);
		sw(T_LIMIT, lim > 0x3300 ? 0x3300 : lim);
		hal_us_capture(true);
		sb(T_STEP, 1);
		return (uint16_t)(ub(T_GAP) << 7);
	default:
		drive(0);
		hal_us_capture(false);
		sb(T_STEP, 1);
		return IDLE;
	}
}

/* FF:C000 */
void us_timer_isr(void)
{
	uint16_t per = uw(CMD) != 0 ? cmd_step() : step();
	hal_us_period(per);
	sb(D_WAIT, 0xFF);                    /* 원본은 XIRQ 핀이 풀리기를 기다리며 줄이고, 0 이면 BGND */
}

/* FF:C51D + n. 기록 8바이트: 0 첫 에코 폭, 1–4 에코 시작, 5 6 폭, 7 에지 수. 시간 1 = 16 µs(폭), 시작은 거리 부호 */
void us_capture_isr(uint8_t ch, uint16_t tc)
{
	if (uw(CMD) != 0) {
		hal_us_edge(ch, HAL_US_EDGE_NONE);
		return;
	}
	uint16_t d = (uint16_t)(tc - uw(T_T0));
	sw(T_D, d);
	if (d > uw(T_LIMIT) || ub(T_WIN) == 0) return;
	d = (uint16_t)(d - 0x15u);           /* 42 µs: 쏘기 끝에서 t0 까지. 이보다 이르면 넘쳐서 FF 가 된다 */
	sw(T_D, d);
	uint8_t w = d <= 0xC80 ? (uint8_t)(d >> 5) : d <= 0x3340 ? (uint8_t)((d >> 6) + 0x32u) : 0xFF;
	sb(T_W, w);
	uint16_t r = (uint16_t)(uw(D_CAP) + 8u * ch);
	uint8_t n = (uint8_t)(ub(AT(r, 7)) + 1u);
	sb(AT(r, 7), n);
#define WIDTH(from) do { d = (uint16_t)((uint16_t)(d - uw(from)) >> 3); sw(T_D, d); } while (0)
#define SAT(v) ((v) > 0xFF ? 0xFF : (uint8_t)(v))
	switch ((uint8_t)(n - 1u)) {
	case 0:
		sw(AT(r, 3), d);
		sb(AT(r, 1), w);
		hal_us_edge(ch, HAL_US_EDGE_BOTH);
		if (!(hal_us_lines() >> ch & 1)) return;
		sb(AT(r, 7), (uint8_t)(n + 1u));      /* 이미 High: 끝 에지를 놓쳤다. 폭 0 */
		/* fall through */
	case 1:
		WIDTH(AT(r, 3));
		sb(r, SAT(d));
		return;
	case 2:
		sb(AT(r, 2), w);
		sw(AT(r, 5), d);
		d = (uint16_t)(d - uw(AT(r, 3)));
		sw(T_D, d);
		sw(AT(r, 3), d);                      /* 첫 시작 → 둘째 시작. 진단 응답의 주기 */
		return;
	case 3:
		WIDTH(AT(r, 5));
		sb(AT(r, 6), SAT(d));
		return;
	case 4:
		sb(AT(r, 3), w);
		sw(AT(r, 4), d);
		return;
	case 5:
		hal_us_edge(ch, HAL_US_EDGE_FALL);
		WIDTH(AT(r, 4));
		sb(AT(r, 5), SAT(d));
		return;
	case 6:
		sb(AT(r, 4), w);
		return;
	default:
		sb(AT(r, 7), w < 8 ? 8 : w);
		hal_us_edge(ch, HAL_US_EDGE_NONE);
	}
}
