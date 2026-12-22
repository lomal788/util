/* 초음파 켜기와 모드 (원본 E4:8000–8BB6, 9304, E0 사양 값) — 슬롯 1·3 마다
 *
 * 줄마다 모드 하나(15C1 줄 0, 15B6 줄 1)와 다른 모듈의 요청(15C3, 15B8)이 있다. 모드 7 이상이면 그 줄을 쏜다.
 *   0 꺼짐 1 끝 2 아직 3 전압 기다림 4 준비 5 끝내는 중 6 끝남 7–10 켜짐(요청에 따라)
 */
#include "can_net.h"
#include "cfg.h"
#include "nv_mem.h"
#include "spas_ext.h"
#include "us.h"
#include "us_mem.h"

static uint8_t nv(uint16_t o) { return n8((uint16_t)(n16(NV_BASEP) + o)); }

/* ------------------------------------------------------------ 사양 값 (E0). i 0–2 줄 0, 4–6 줄 1. 3·7 은 없는 칸(BGND) */

static uint8_t no_slot(uint8_t i) { return i >= 7 || i == 3; }

uint8_t us_cfg_a(uint8_t i)
{
	uint8_t a = 0, b = 0;
	if (cfg_92d4() == 0) spas_bgnd(0x783CC0u);
	if (no_slot(i)) {
		spas_bgnd(0x783CDCu);
	} else {
		a = nv((uint16_t)(0x2B4 + i));
		b = nv((uint16_t)(0x2CC + i));
	}
	uint8_t v = cfg_977d() ? b : a;
	if (cfg_9779() != 0 && i == 2) return (uint8_t)(v + 5u);
	if (cfg_ram[0x134A - CFG_LO] != 0) {
		uint8_t off = nv(0x34B);
		v = v < off ? 0 : (uint8_t)(v - off);
		if (v <= 0xA) spas_bgnd(0x783D83u);
	}
	return v;
}

static uint8_t pick2(uint8_t i, uint16_t lo, uint16_t hi, uint32_t bg_init, uint32_t bg_i)
{
	uint8_t a = 0, b = 0;
	if (cfg_92d4() == 0) spas_bgnd(bg_init);
	if (no_slot(i)) {
		spas_bgnd(bg_i);
	} else {
		a = nv((uint16_t)(lo + i));
		b = nv((uint16_t)(hi + i));
	}
	return cfg_977d() ? b : a;
}
uint8_t us_cfg_b(uint8_t i) { return pick2(i, 0x2C4, 0x2D4, 0x783D93u, 0x783DAFu); }
uint8_t us_cfg_c(uint8_t i) { return pick2(i, 0x2C4, 0x2DC, 0x783E30u, 0x783E4Cu); }

static uint8_t one8(uint8_t i, uint16_t o, uint32_t bg_init, uint32_t bg_i)
{
	if (cfg_92d4() == 0) spas_bgnd(bg_init);
	if (i < 8) return nv((uint16_t)(o + i));
	spas_bgnd(bg_i);
	return 0;
}
uint8_t us_cfg_d(uint8_t i) { return one8(i, 0x2AC, 0x783ECDu, 0x783EE9u); }
uint8_t us_cfg_e(uint8_t i) { return one8(i, 0x2A4, 0x783F41u, 0x783F5Du); }

uint8_t us_cfg_f(uint8_t i, uint8_t w)
{
	uint8_t v = 0;
	if (i < 4) v = nv((uint16_t)(0x2BC + i));
	else spas_bgnd(0x780563u);
	if (w > 1) { spas_bgnd(0x780592u); return 0; }      /* 부르는 곳은 0·1 뿐 */
	return v;
}

uint8_t us_cfg_g(uint8_t i)
{
	if (i < 4) return nv((uint16_t)(0x2C0 + (i ^ 2)));
	spas_bgnd(0x7805ADu);
	return 0;
}

uint8_t us_cfg_lim(uint8_t i)
{
	if (cfg_92d4() == 0) spas_bgnd(0x7821ABu + 0xFu * i);
	return nv((uint16_t)(0x20B + i));
}

/* E0:B4A1 센서 설정 명령 8바이트. d = 온도 구간(0 2 / 1), alt = 1 이면 줄 4 의 두 번째 묶음 */
void us_cfg_row(uint8_t row, uint8_t d, uint8_t alt, uint16_t dst)
{
	if (cfg_92d4() == 0) spas_bgnd(0x7834A9u);
	if (!(row == 4 && alt == 1) && alt != 0) spas_bgnd(0x7834BAu);
	if (row >= 8) { spas_bgnd(0x7834D6u); row = 2; }
	if (row == 7) row = 6;
	if (alt > 1) spas_bgnd(0x7835C1u);
	if (d > 2) spas_bgnd(alt == 1 ? 0x7835EBu : 0x7835D9u);
	uint16_t o = cfg_row_addr(row, d == 0 || d == 2 ? 0 : 1, alt == 1);
	if (dst == 0) return;
	for (uint8_t i = 0; i < 8; i++) sb(AT(dst, i), nv((uint16_t)(o + i)));
}

/* ------------------------------------------------------------ E4 */

void us_want(uint8_t *a, uint8_t *b)
{
	uint8_t on = ub(M_ACT) & 0x1F, st = ub(M_SEL);
	if (st != 3) {
		*a = *b = on == 0 && st == 0 ? 0 : 3;
		return;
	}
	*a = ub(M_ACT) & 5 ? 5 : 4;
	*b = ub(M_ACT) & 0xA ? 5 : 4;
}

void us_spec_read(void)
{
	static uint8_t (*const get[5])(uint8_t) = { us_cfg_a, us_cfg_b, us_cfg_c, us_cfg_d, us_cfg_e };
	static const uint16_t to[2][5] = { { 0x15DA, 0x15DD, 0x15E8, 0x15E5, 0x15E2 }, { 0x15C7, 0x15CA, 0x15D5, 0x15D2, 0x15CF } };
	for (uint8_t r = 0; r < 2; r++)               /* 읽는 차례도 원본대로: 사양이 준비되지 않으면 값마다 BGND 가 난다 */
		for (uint8_t k = 0; k < 5; k++)
			for (uint8_t i = 0; i < 3; i++) sb(AT(to[r][k], i), get[k]((uint8_t)(i + 4u * r)));
	for (uint8_t i = 0; i < 2; i++) sb(AT(0x15E0, i), us_cfg_f(i, 0));
	for (uint8_t i = 0; i < 2; i++) sb(AT(0x15EB, i), us_cfg_f(i, 1));
	for (uint8_t i = 0; i < 2; i++) sb(AT(0x15CD, i), us_cfg_f((uint8_t)(i + 2u), 0));
	for (uint8_t i = 0; i < 2; i++) sb(AT(0x15D8, i), us_cfg_f((uint8_t)(i + 2u), 1));
	for (uint8_t i = 0; i < 2; i++) sb(AT(0x15EF, i), us_cfg_g((uint8_t)(i + 2u)));
	for (uint8_t i = 0; i < 2; i++) sb(AT(0x15ED, i), us_cfg_g(i));
	sb(0x15C5, cfg_9779() ? nv(0x32D) : 0);      /* E0:BFAC */
}

/* E4:820E 온도 t 의 구간 0–2. 경계가 둘씩이라 지금 구간을 쉽게 벗어나지 않는다 (a > b, c > d) */
uint8_t us_dir_pick(uint8_t cur, uint8_t t, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	int8_t s = (int8_t)t;
	if (s <= (int8_t)b || (s < (int8_t)a && cur == 0)) return 0;
	if (s >= (int8_t)c || (s > (int8_t)d && cur == 2)) return 2;
	return 1;
}

void us_dir(void)
{
	uint8_t t = can_9e29(), v[4];
	for (uint8_t k = 0; k < 2; k++) {
		for (int i = 3; i >= 0; i--) v[i] = us_cfg_lim((uint8_t)(4 * k + i));
		uint16_t p = k ? M_DIR_F : M_DIR_R;
		sb(p, us_dir_pick(ub(p), t, v[0], v[1], v[2], v[3]));
	}
}

void us_temp_set(void)
{
	uint8_t v = (uint8_t)(can_9e29() + 0x64u);
	sb(0x2020, v > 0xB9 ? 0xB9 : v < 0x3C ? 0x3C : v);
}
void us_temp(void) { us_temp_set(); }

uint8_t us_on_pair(uint8_t a, uint8_t want) { return want != 4 && a == 4; }

/* 모드 하나를 한 걸음. want 상태 기계가 바라는 값(0 3 4 5), own 요청, own0 앞 호출의 요청, other 다른 줄의 요청 */
void us_mode_step(uint16_t p, uint8_t want, uint8_t own, uint8_t own0, uint8_t other)
{
	uint8_t v = ub(M_VSTAT), m = ub(p);
	if (want == 1) {
		if (m != 2) m = 1;
	} else if (cfg_92d4() == 0 || !((own | other) & 0xFE) || (v == 0 && m != 3) || v == 1 || ub(M_IN_LOCK) != 0) {
		m = 0;
	}
	if (m > 2 && v != 1 && (want == 0 || want == 2)) m = 3;
	switch (m) {
	case 0:
		if (cfg_92d4() != 0 && ((own | other) & 0xFE) && want == 0 && v != 1) m = 3;
		break;
	case 1:
		break;
	case 2:
		if (want == 0) m = 0;
		break;
	case 3:
		if (v == 4) m = 4;
		break;
	case 4:
		if (us_on_pair(own0, own) || v != 4) m = 5;
		else if (want == 4) m = own <= 2 ? 7 : 8;
		break;
	case 5:
		if (want == 4) m = 6;
		break;
	case 6:
		if (want == 3 && v == 4) m = 4;
		break;
	case 7:
	case 8:
	case 9:
	case 10:
		if (want == 3) m = 4;
		else if (us_on_pair(own0, own) || (v != 4 && ub(M_WAIT) == 0)) m = 6;
		else if (want == 4 && m != 7 && m != 8) m = 8;
		else if (want == 5) m = own <= 2 ? 7 : own == 4 ? 9 : 10;
		else if (m == 7 && (own & 0xFC)) m = 8;
		break;
	default:
		spas_bgnd(0x7903A9u);
		m = 7;
	}
	sb(p, m);
}

/* E4:8679 차속(km/h) → 거리 묶음 */
uint8_t us_range(uint8_t cur)
{
	uint16_t v = can_a2c8();
	if (v >= 0x11) return ub(M_SPEED);
	if (v >= 8) return (cur == 4 || cur == 0) && v > 0xF ? ub(M_SPEED) : 3;
	if (v >= 6) return cur == 3 && v > 6 ? 3 : 2;
	if (can_net.wheel_stuck) return 0;           /* F4:9E81 [2A61] */
	return cur == 2 && v > 4 ? 2 : 1;
}

/* E4:86DE 쓸 센서 비트를 정해 E5:8192 에 넘긴다. 15B2–15B5 는 센서마다 2비트(1 = 쓰지 않음, E4:8C38) */
void us_mask(void)
{
	uint32_t w = (uint32_t)uw(0x15B2) << 16 | uw(0x15B4);
	uint16_t en = 0, off = 0, m = 0;
	for (unsigned i = 0; i < 16; i++) if ((w >> 2 * i & 3) != 1) en |= (uint16_t)(1u << i);
	en &= 0xF0FF;
	if (ub(0x15C3) & 0xC) m |= 0x300F;
	if (ub(0x15C3) & 0x10) m |= 0x3000;
	if (ub(0x15B8) & 0xC) m |= 0xC0F0;
	if (ub(0x15B8) & 0x10) m |= 0xC000;
	en &= m;
	if (!(en & 0x300F)) {
		if (ub(M_REAR) > 6) sb(M_REAR, 7);
		off |= 0x300F;
	}
	if (!(en & 0xC0F0)) {
		if (ub(M_FRONT) > 6) sb(M_FRONT, 7);
		off |= 0xC0F0;
	}
	if ((off | en) != 0xF0FF && !(en & 0xFF)) {
		sb(M_RANGE, 4);
		off |= 0xFF;
	}
	if ((off | en) != 0xF0FF) {
		uint16_t r = (uint16_t)~(en | off) & 0xF0FF;
		if ((r & 0xC000) != 0xC000 && (r & 0xC000)) spas_bgnd(0x7907ECu);
		if (r & 0x30FF) spas_bgnd(0x7907F4u);
		us_block(r);
		off |= r;
	} else {
		us_block(0);
	}
	if ((off | en) != 0xF0FF) spas_bgnd(0x790815u);
}

/* E4:881A 전압 판정 → DEM 3D(높음) 3C(낮음) */
uint8_t us_volt(void)
{
	uint8_t v = pwr_8209();
	if (v > 1) {
		sb(M_VOLT, 0);
		bset(M_READY, 1);
		dem_report(0x3D, 0);
		dem_report(0x3C, 0);
		return 4;
	}
	sb(M_VOLT, 1);
	bclr(M_READY, 1);
	dem_report(0x3D, v);
	dem_report(0x3C, v == 0);
	return 3;
}

void us_init(void)
{
	us_zone_rear_init();
	us_zone_front_init();
	sb(0x15C3, 1);
	sb(0x15C2, 1);
	sb(M_REAR, 0);
	sb(0x15B8, 1);
	sb(0x15B7, 1);
	sb(M_FRONT, 0);
	sw(0x15B2, 0);
	sw(0x15B4, 0);
	sw(0x15AE, 0);
	sw(0x15B0, 0);
	us_temp_set();
	sb(0x15AD, 1);
	sb(0x15AC, 1);
	sb(M_READY, 0);
	sb(M_RANGE, 4);
	sb(0x15A8, 1);
	sb(M_SPEED, 4);
	sb(M_VSTAT, 0);
	sb(M_WAIT, 0);
	sb(M_VOLT, 0);
	sb(M_DIR_R, 1);
	sb(M_DIR_F, 1);
	sb(M_IN_LOCK, 0);
}

static void act_rear(void)
{
	switch (ub(M_REAR)) {
	case 0: case 1: case 2: case 6: bclr(M_ACT, 0x15); break;
	case 3: case 4: case 5: case 7: bclr(M_ACT, 0x05); break;
	case 8: case 9: bclr(M_ACT, 1); bset(M_ACT, 4); break;
	case 10: bset(M_ACT, 5); break;
	default: spas_bgnd(0x790AE5u); sb(M_REAR, 0);
	}
}
static void act_front(void)
{
	switch (ub(M_FRONT)) {
	case 0: case 1: case 2: case 6: bclr(M_ACT, 0x1A); break;
	case 3: case 4: case 5: case 7: bclr(M_ACT, 0x0A); break;
	case 8: case 9: bclr(M_ACT, 2); bset(M_ACT, 8); break;
	case 10: bset(M_ACT, 0xA); break;
	default: spas_bgnd(0x790B38u); sb(M_FRONT, 0);
	}
}

void us_main(void)
{
	uint8_t range = ub(M_RANGE), a, b;
	sb(M_VSTAT, us_volt());
	if (ub(M_VOLT) == 0) sb(M_WAIT, 0xA);
	else if (ub(M_WAIT) != 0 && ub(M_WAIT) != 0xFF) sb(M_WAIT, (uint8_t)(ub(M_WAIT) - 1u));
	if (cfg_92d4() == 0) {
		bclr(M_READY, 2);
	} else if (!(ub(M_READY) & 2)) {
		bset(M_READY, 2);
		us_spec_read();
		us_dir();
	}
	uint16_t kmh = can_a2c8();
	sb(M_KMH, kmh <= 0x7F ? (uint8_t)kmh : 0x7F);
	us_want(&a, &b);
	us_mode_step(M_REAR, a, ub(0x15C3), ub(0x15C2), ub(0x15B8));
	us_mode_step(M_FRONT, b, ub(0x15B8), ub(0x15B7), ub(0x15C3));
	if (ub(M_REAR) == 6 || ub(M_FRONT) == 6) {
		sb(M_REAR, 6);
		sb(M_FRONT, 6);
	}
	sb(M_IN_LOCK, 0);
	/* 원본은 ANDB #8 뒤에 DBNE B 로 견준다: 값이 0 이나 8 이라 1 이 될 수 없어 F0:8679 는 여기서 불리지 않는다 */
	uint8_t r = ub(0x15C3) & 8, f = ub(0x15B8) & 8;
	if ((r == 1 && !(ub(0x15C2) & 8)) || (f == 1 && !(ub(0x15B7) & 8))) {
		us_dist_copy(0);
		us_dist_copy(2);
	}
	if (!((ub(0x15B8) | ub(0x15C3)) & 0x10)) sb(M_RANGE, 0);
	else sb(M_RANGE, (ub(0x15B8) | ub(0x15C3)) & 8 ? us_range(range) : 4);
	us_mask();
	uint8_t was = ub(M_ACT) & 0x10;
	bset(M_ACT, 0x10);
	act_rear();
	act_front();
	if (!was && (ub(M_ACT) & 0x10)) {            /* 다시 켜질 때 사양을 새로 읽는다 */
		us_spec_read();
		us_dir();
	}
	if (ub(M_RANGE) != range) us_kind_set(ub(M_RANGE), 0x50);
	us_run();
	sb(0x15C2, ub(0x15C3));
	sb(0x15B7, ub(0x15B8));
	sw(0x15B0, uw(0x15B4));
	sw(0x15AE, uw(0x15B2));
	sb(0x15AD, 1);
	sb(0x15AC, 1);
	sb(0x15AB, 1);
	sb(0x15A8, 1);
}

uint8_t us_not0(uint8_t v) { return v == 0; }
uint8_t us_dir_get(uint8_t side)
{
	if (side > 1) spas_bgnd(0x790E2Eu);
	return ub(side == 1 ? M_DIR_F : M_DIR_R);
}

/* E4:9304 센서 묶음 (줄 side, 묶음 i)의 설정 8바이트를 15B9 에 읽어 그 주소를 준다. 0 = 사양이 아직 없음.
 * 원본은 E4:8E26 을 앞 함수가 돌려준 값(alt)이 든 B 로 부른다: 온도 구간이 줄이 아니라 묶음(가운데면 줄 1 의 구간)에 따라 골라진다 */
uint16_t us_cmd_spec(uint8_t side, uint8_t i)
{
	uint8_t alt = us_not0(i), d = us_dir_get(alt);
	if (cfg_92d4() == 0) return 0;
	if (i > 2) { spas_bgnd(0x79136Cu); return 0; }
	us_cfg_row((uint8_t)(i + (side ? 4 : 0)), d, alt, 0x15B9);
	return 0x15B9;
}
