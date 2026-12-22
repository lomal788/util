/* 초음파 센서 고장 판정 (원본 E5:8E23–9032, F0:85EF 8653 92AF, E4:91A9–91CB)
 *
 * 진단 패턴(5·6)으로 쏘면 센서가 정해진 펄스 넷으로 답한다. 그 모양(F0:92AF)과 거리 측정 때의 잡음 거리 [2042], 인터럽트가 센 선 검사
 * [3582]를 합쳐 센서마다 고장 비트를 정하고, 같은 결과가 4번 이어지면 DEM 에 알린다.
 *   고장 비트: 01 선 끊김 02 선 붙음(인터럽트) 04 잡음 거리 밖 08 설정 명령 오류 10 측정에 없음 20 응답 없음 40 응답 모양이 다름
 */
#include "spas_ext.h"
#include "us.h"
#include "us_mem.h"

/* 이 센서의 캡처 8바이트 */
static uint16_t cap_of(uint8_t id, uint16_t cap) { return (uint16_t)(cap + ub(AT(uw(0x1C28), id))); }
static uint16_t bit16(uint8_t n) { return n < 16 ? (uint16_t)(1u << n) : 0; }

void us_fault_shot(const us_shot *s)
{
	for (uint8_t i = 0; i < 4; i++) {
		uint8_t id = s->id[i];
		if (id >= 0x20) continue;
		if (uw(SPECW(id)) != 0) spas_bgnd(0x7C060Bu);
		uint8_t k = us_echo_class(cap_of(id, s->cap));
		sb(AT(0x2028, ub(AT(0x6AA8, id))), us_echo_freq(cap_of(id, s->cap), k));
		us_fault_one(id, k);
	}
}

/* 진단 응답의 모양. 5 없음, 0 정상(또는 에지 5개에 시작 0), 0–3 폭에 따라, 4 어긋남 */
uint8_t us_echo_class(uint16_t p)
{
	uint8_t n = ub(AT(p, 7)), a = ub(p), d = ub(AT(p, 6));
	if (n == 0) return 5;
	if (n == 5 && ub(AT(p, 1)) == 0) {
		if (ub(0x1FFF) != 0xFF) sb(0x1FFF, (uint8_t)(ub(0x1FFF) + 1u));
		return 0;
	}
	if (n != 4 || ub(AT(p, 1)) < 0x0E || ub(AT(p, 1)) > 0x19 || ub(AT(p, 2)) < 0x1D || ub(AT(p, 2)) > 0x31) return 4;
	if (a < 4 || a > 0x34 || d < 4 || d > 0x34) return 4;
	return (uint8_t)((d <= 0x1C ? 2 : 0) | (a <= 0x1C ? 1 : 0));
}

/* 응답 두 펄스 사이(첫 시작 → 둘째 시작)로 본 센서 주파수 값 */
uint8_t us_echo_freq(uint16_t p, uint8_t k)
{
	uint16_t w = uw(AT(p, 3));
	return (k == 0 || k == 2) && w < 0x2F0 && w > 0x1F2 ? (uint8_t)(w - 0x71u) : 0;
}

void us_fault_init(void)
{
	for (uint8_t i = 0; i < 0x24; i++) sb(AT(0x16A8, i), 0);
}

void us_fault_one(uint8_t id, uint8_t k)
{
	uint8_t n = ub(AT(0x6AA8, id)), c = 0, mk = 0;
	uint16_t p = AT(0x16A8, 3u * n), line = AT(0x3582, 2u * n);
	if (n >= 0x20) spas_bgnd(0x794E7Du);
	if (!(ub(M_READY) & 1)) {                    /* 전압이 정상이 아니면 세지 않는다 */
		sb(AT(p, 2), 0);
		return;
	}
	uint8_t d = ub(AT(0x2042, n));
	if (d != 0) {
		if (d < 0x28 || d == 0xFF) c |= 4;
		uint8_t bad = us_no_cmd(n);
		if (k == 0 && bad) c |= 8;
		if (k != 0 && k != 2) c |= 0x40;
	} else if (ub(line) == 0) {
		if (k == 5) {
			if (us_line_pair(id) == 0) c |= 0x20;
		} else {
			mk = 0x10;
			if (uw(0x2040) & bit16(n)) c |= 0x10;
			sw(0x2040, uw(0x2040) & (uint16_t)~bit16(n));
		}
	}
	if (c == uw(p)) {
		if (ub(AT(p, 2)) < 0xFF) sb(AT(p, 2), (uint8_t)(ub(AT(p, 2)) + 1u));
	} else if (mk == 0x10 && uw(p) == 0x10) {
		c |= 0x10;
	} else {
		sb(AT(p, 2), 0);
	}
	sw(p, c);
	us_fault_hold(p, line, id);
}

/* 응답과 선 검사가 모두 4번 이어졌으면 알린다 */
void us_fault_hold(uint16_t p, uint16_t line, uint8_t id)
{
	if (ub(AT(p, 2)) < 4 || ub(AT(line, 1)) < 4) return;
	uint8_t bits = (uint8_t)(uw(p) | ub(line));
	if ((bits & 0x40) && ub(0x16CC) <= 6) return;
	uint8_t n = id >= 0x10 ? (uint8_t)(ub(AT(0x6AA8, id - 0x10)) + 6u) : ub(AT(0x6AA8, id));
	us_fault_dem(n, 0xFF, bits, bits);           /* E4:91A9(0–5) 91BA(6–B) */
}

/* 구석 센서의 짝(같은 전원선) 선이 붙어 있으면 1 */
uint8_t us_line_pair(uint8_t id)
{
	uint8_t n = ub(AT(0x6AC8, id));
	return n < 0xC && (ub(AT(0x3582, 2u * n)) & 2);
}

uint8_t us_no_cmd(uint8_t n) { return (ub(AT(0x67EA, ub(AT(0x6B68, n)))) & ub(0x16DD)) != 0; }

/* 어느 센서든 응답 모양이 5번 이상 다르면 1. 다른 센서가 10번 이어 없으면 [16CC] 를 되돌린다 */
uint8_t us_noise_all(void)
{
	for (uint8_t i = 0; i < 0xC; i++) {
		if (!(ub(AT(0x16A9, 3u * i)) & 0x40)) continue;
		if (ub(AT(0x16AA, 3u * i)) >= 5) return 1;
		sb(0x1603, 0);
	}
	if (ub(0x1603) >= 0xA) sb(0x16CC, 0);
	else sb(0x1603, (uint8_t)(ub(0x1603) + 1u));
	return 0;
}

/* E4:91CB 센서 n 의 고장 비트(mask 안에서 set)를 적고 이벤트 넷(67B6 줄: 비트 묶음 → 센서별 이벤트 번호)을 알린다 */
void us_fault_dem(uint8_t n, uint8_t mask, uint8_t set, uint8_t val)
{
	uint8_t i = 0;
	while (i < 0xA && ub(AT(0x67A2, 2u * i)) != n) i++;
	if (i >= 0xA || mask == 0) return;
	uint16_t f = AT(0x1048, i), seen = AT(0x103E, i);
	sb(f, (uint8_t)((ub(f) & ~mask) | (mask & set)));
	sb(seen, mask | ub(seen));
	for (uint8_t r = 0; r < 4; r++) {
		uint8_t m = ub(AT(0x67B6, 0xDu * r)), ev = ub(AT(0x67B7, 0xDu * r + ub(AT(0x67A3, 2u * i))));
		if (!(m & mask)) continue;
		uint8_t st = dem_state(ev), b = ub(f);
		if (dem_bd72(ev) != 0 && !(b & val & m) && ((b | val) & m) && st != 2) continue;
		uint8_t bad = (b & mask & m) != 0;
		if (!bad && ((ub(seen) & m) != m || (m & b))) continue;
		dem_report(ev, bad);
	}
}
