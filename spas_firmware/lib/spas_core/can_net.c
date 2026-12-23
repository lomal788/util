/* CAN 망 계층 (원본 F4:9C51–ACC6). 설명은 can_net.h, notes/can_map.md */
#include <string.h>

#include "can_comm.h"
#include "can_drv.h"
#include "can_net.h"
#include "diag_svc.h"
#include "diag_tp.h"
#include "s12x_float.h"
#include "spas_ext.h"

can_net_state can_net = { .hmi_116d = 0xFF, .diag_116e = 1 };   /* 시작 코드가 넣는 처음 값 */
#define N can_net

/* ------------------------------------------------------------ 도움 함수 */

uint8_t can_sum(const uint8_t *p, uint8_t n)
{
	uint8_t s = 0;
	for (int i = 0; i < (int)n - 1; i++) s = (uint8_t)(s + p[i]);
	return s;
}

uint8_t can_xor(const uint8_t *p, uint8_t n)
{
	uint8_t x = 0;
	for (uint8_t i = 0; i < n; i++) x ^= p[i];
	return x;
}

/* F4:A45D: 수신 확인 이벤트. 4798 이 DLC ≥ 최소 길이일 때만 부르므로 늘 뒤쪽 경로다 */
static uint8_t rx_event(uint16_t idx, uint8_t dlc, uint8_t ev)
{
	if (dlc < can_rx_tab[idx].min_len) {
		dem_report(ev, 1);
		dem_report(0x49, 1);
		return 0;
	}
	dem_report(ev, 0);
	dem_report(ev, 1);
	dem_report(0x49, 1);
	return 1;
}

uint8_t can_net_rx_check(uint16_t idx, uint8_t dlc)
{
	uint8_t r;
	switch (idx) {
	case RX_7DF: case RX_7B1: case RX_4F1: case RX_47F: case RX_428: return 1;
	case RX_690: return rx_event(idx, dlc, 0x4A);
	case RX_580: r = rx_event(idx, dlc, 0x4C); N.flag580 = 1; return r;
	case RX_4B1: return rx_event(idx, dlc, 0x4E);
	case RX_43F: return rx_event(idx, dlc, 0x52);
	case RX_392: return rx_event(idx, dlc, 0x54);
	case RX_350: return rx_event(idx, dlc, 0x56);
	case RX_220: r = rx_event(idx, dlc, 0x5A); N.flag220 = 1; return r;
	case RX_1F1: return rx_event(idx, dlc, 0x58);
	case RX_153: return rx_event(idx, dlc, 0x5C);
	default: spas_bgnd(0x7D2456); return 0;
	}
}

void can_net_tx_done(void) { dem_report(0x47, 0); }   /* F4:9C51 */

void can_net_9c5c(int8_t t)
{
	if (t < -40 || t > 60) t = 0;
	N.v350 = (uint8_t)(t * 2 + 0x50);
}

void can_net_9c72(void)
{
	if (N.flag580 == 1) {
		N.flag580 = 0;
		dem_report(0x5A, 1);
		dem_report(0x5C, 1);
	}
	if (N.flag220 == 1) {
		N.flag220 = 0;
		dem_report(0x4C, 1);
	}
}

void can_net_a218(void)
{
	dem_mask_clear(0x00010000u);
	N.cfg_cnt = 0;
}

/* ------------------------------------------------------------ 초기화 F4:9CA6 */

void can_net_init(void)
{
	can_drv_init();          /* FD:4445 */
	diag_isotp_init();       /* F6:922E */
	can_comm_init();         /* F9:87ED */
	diag_srv_init(0);        /* F5:BB1B */
	can_drv_block_and(0);    /* FD:4A2B */
	can_net_tx_done();       /* F4:9C51 */
	can_net_9c5c(0);
	dem_mask_clear(0xB8000000u);
	N.unk_2a5d = 0; N.unk_2a5c = 0; N.unk_2a92 = 0; N.unk_2a91 = 0;
	N.div392b = 0; N.mag392b = 0; N.sign392b = 0; N.sign392a = 0; N.mag392a = 0; N.mdps = 0;
	N.unk_2a81 = 0; N.unk_2a80 = 0; N.reverse = 0; N.speed = 0; N.v153 = 0; N.unk_2a7b = 0;
	N.unk_2a7a = 0; N.v580 = 0; N.unk_2a77 = 0; N.unk_2a78 = 0; N.unk_2a76 = 0; N.v220 = 0; N.v220_ok = 0;
	N.wheel0 = 0; N.wheel1 = 0; N.wheel2 = 0; N.wheel3 = 0; N.tcnt_4b1 = 0; N.dir_b44 = 0; N.dir_b46 = 0;
	N.tcnt_hi_392 = 0; N.tcnt_hi_4b1 = 0; N.sign220b = 0; N.mag220b = 0;
	can_net_a218();
	N.cnt390 = 0;
	N.gear = 0x0E;
	N.cnt392 = 0xFF;
	N.cnt153 = 0x0F;
	N.inv_chs = 0;
	N.inv392 = 0;
	/* F4:A4A3 빈 함수 */
	N.unk_2a5b = 1;
	N.b6lo505 = 0; N.b6mid505 = 0; N.b6hi505 = 0; N.tmr505 = 0;
	can_net_a69a(0);
	can_net_a68c(0);
	memset(N.lvl505, 0, sizeof N.lvl505);
	N.wheel_stuck = 0; N.v47f = 0; N.sens_off = 0; N.wheel_upd = 0;
}

/* ------------------------------------------------------------ 수신 처리기 */

void can_rx_690(void)
{
	const uint8_t *b = CAN_BUF(0x36AD);
	if (cfg_92d4() == 1 && cfg_9775() == 0) N.reverse = (uint8_t)((b[5] & 0x18) >> 3);
	N.rev_src = 0;
	dem_report(0x4B, (b[5] & 0x18) == 0x18);
}

void can_rx_580(void)
{
	uint8_t b0 = *CAN_BUF(0x36BB);
	N.v580 = (uint8_t)(((b0 & 4) >> 2) | (b0 & 1));
	if (b0 & 1) {
		dem_report(0x4D, 1);
	} else {
		dem_report(0x4D, 0);
		dem_report(0x5D, 0);
	}
}

void can_rx_4f1(void) { N.sens_off = *CAN_BUF(0x3679) & 1; }
void can_rx_47f(void) { N.v47f = (uint8_t)((*CAN_BUF(0x367A) & 0x1C) >> 2); }
void can_rx_428(void) { if (N.cnt428 < 0xFF) N.cnt428++; }

void can_rx_4b1(void)
{
	const uint8_t *b = CAN_BUF(0x36B3);
	uint8_t bad = 0;
	if (b[7] != can_sum(b, 8)) {
		bad = 1;
	} else {
		N.tcnt_4b1 = can_drv_rx_tcnt();                     /* 원본은 수신 인터럽트 안에서 TCNT 를 읽는다. 여기서는 모아서 받으므로 HAL 이 잰 시각을 쓴다 */
		N.tcnt_hi_4b1 = (uint8_t)(can_drv_rx_tcnt() >> 8);
		uint16_t *w[4] = { &N.wheel0, &N.wheel1, &N.wheel2, &N.wheel3 };
		for (int i = 0; i < 4; i++) {
			if (b[i] == 0xFF) { bad = 1; N.inv_chs = 1; }
			else { *w[i] = b[i]; N.wheel_upd |= (uint8_t)(1u << i); }
		}
		N.dir_b44 = (uint8_t)((b[4] & 0x30) >> 4);
		if ((b[4] & 0x30) == 0x30) { bad = 1; N.inv_chs = 1; }
		N.dir_b46 = (uint8_t)(b[4] >> 6);
		if ((b[4] & 0xC0) == 0xC0) { bad = 1; N.inv_chs = 1; }
	}
	dem_report(0x4F, bad == 1);
}

void can_rx_43f(void)
{
	uint8_t n = *CAN_BUF(0x36AC) & 0x0F;
	if (n < 9 || n > 0x0E) N.gear = n;
	if (cfg_92d4() == 1 && cfg_9775() == 1) N.reverse = n == 7;
	dem_report(0x53, n == 0x0F);
	N.rev_src = 1;
}

void can_rx_392(void)
{
	const uint8_t *b = CAN_BUF(0x36CC);
	uint8_t bad = 0;
	if (b[7] != can_sum(b, 8)) {
		bad = 1;
		goto out;
	}
	if ((uint8_t)((N.cnt392 + 1u) % 0x100u) != b[5]) bad = 1;
	N.cnt392 = b[5];
	N.mdps = b[0] & 0x0F;
	if (N.mdps == 6) bad = 1;
	uint16_t raw = (uint16_t)(((b[2] & 0x0F) << 8) | b[1]);
	if (raw == 0x0FFF) {
		N.inv392 = 1;
		bad = 1;
	} else {
		uint16_t d;
		N.mag392a = raw;
		if (N.mag392a > 0x800) { N.sign392a = 1; d = (uint16_t)(N.mag392a + 0xF800); }
		else { N.sign392a = 0; d = (uint16_t)(0x800 - N.mag392a); }
		N.mag392a = d;
		N.mag392a = (uint16_t)(((uint32_t)d * 0x100u) / 375u);   /* FD:4EC6, 나눗수 FD:70CD */
	}
	uint16_t t = (uint16_t)((b[4] << 8) | b[3]);
	if (t == 0x7FFF) {
		N.inv392 = 1;
		bad = 1;
		goto out;
	}
	N.div392b = (int16_t)((int16_t)t / 10);
	if (t <= 0x7FFF) { N.sign392b = 0; N.mag392b = t; }
	else { N.sign392b = 1; N.mag392b = (uint16_t)-t; }
	N.mag392b = (uint16_t)(N.mag392b << 1);
	N.mag392b = (uint16_t)(N.mag392b / 3u);
	N.tcnt_hi_392 = (uint8_t)(can_drv_rx_tcnt() >> 8);
out:
	dem_report(0x55, bad == 1);
}

void can_rx_350(void)
{
	const uint8_t *b = CAN_BUF(0x36BC);
	uint8_t bad = 0;
	if (can_xor(b, 7) == b[7]) {
		N.v350 = b[3];
		if (b[3] <= 200) N.v350_t = (uint8_t)((b[3] >> 1) + 0xD8);
		else if (b[3] == 0xFF) bad = 1;
	} else {
		bad = 1;
	}
	dem_report(0x57, bad == 1);
}

void can_rx_220(void)
{
	const uint8_t *b = CAN_BUF(0x36C4);
	uint8_t bad = 0;
	if (!(b[3] & 0x40)) {
		uint16_t v = (uint16_t)(((b[3] & 7) << 8) | b[2]);
		if (v >= 0x7FF) {
			N.inv_chs = 1;
			bad = 1;
			N.v220_ok = 0;
		} else {
			N.v220 = (int16_t)((int16_t)((v - 0x3FF) << 5) / 100);
			N.v220_ok = 1;
		}
	} else {
		N.v220_ok = 0;
	}
	if (!(b[7] & 0x40)) {
		uint16_t v = (uint16_t)(((b[7] & 0x1F) << 8) | b[6]);
		if (v >= 0x1FFF) {
			N.inv_chs = 1;
			bad = 1;
		} else {
			N.mag220b = v;
			if (v < 0x0FFF) { N.sign220b = 1; N.mag220b = (uint16_t)(0x0FFF - N.mag220b); }
			else { N.sign220b = 0; N.mag220b = (uint16_t)(v + 0xF001); }
		}
	}
	dem_report(0x5B, bad == 1);
}

void can_rx_1f1(void)
{
	const uint8_t *b = CAN_BUF(0x367B);
	uint16_t s1 = (uint16_t)(((b[6] & 0x0F) << 8) | b[5]);
	uint16_t s2 = (uint16_t)((b[7] << 4) | (b[6] >> 4));
	if (s1 == 0x0FFF || s2 == 0x0FFF) {
		N.inv_chs = 1;
		dem_report(0x59, 1);
		return;
	}
	uint16_t avg = (uint16_t)(((uint32_t)s1 + s2) >> 1);
	/* 원본 순서: u16→float(FD:50B1), ×100.0(70DD, FD:4DE3), ÷8.0(70D9, FD:4D5D), float→long(FD:4E60) 하위 16비트 */
	s12x_f32 t = s12x_u16tof((uint16_t)s12x_ftol(s12x_fdiv(s12x_fmul(s12x_u16tof(avg), S12X_F_100), S12X_F_8)));
	s12x_f32 old = s12x_fmul(s12x_u16tof(N.speed), S12X_F_0);   /* 이전 값 × 0.0 (70D1) */
	N.speed = (uint16_t)s12x_ftol(s12x_fadd(s12x_fmul(t, S12X_F_1), old));   /* × 1.0 (70D5), FD:4C64 */
	dem_report(0x59, 0);
}

void can_rx_153(void)
{
	const uint8_t *b = CAN_BUF(0x3693);
	uint8_t bad = 0;
	N.v153 = (uint8_t)(((b[1] & 4) >> 2) | (b[0] >> 7) | ((b[1] & 2) >> 1) | ((b[1] >> 6) & 1));
	(void)can_sum(b, 8);                                        /* 원본도 결과를 쓰지 않는다 */
	volatile uint8_t same = (uint8_t)(((N.cnt153 + 1) % 16) == (b[6] >> 4)); /* 원본도 비교 결과를 쓰지 않는다 */
	(void)same;
	N.cnt153 = b[6] >> 4;
	if (b[0] & 0x80) bad = 1;
	if (bad == 1) {
		dem_report(0x5D, 1);
	} else {
		dem_report(0x5D, 0);
		dem_report(0x4D, 0);
	}
}

/* ------------------------------------------------------------ 송신 */

void can_net_tx390(void)
{
	uint8_t *b = CAN_BUF(0x36D4);
	b[4] = N.cnt390;
	b[0] = (uint8_t)((b[0] & 0xF0) | (f9_a69f() & 0x0F));
	uint16_t s = f9_a6e5();
	b[1] = (uint8_t)s;
	b[2] = (uint8_t)(s >> 8);
	b[0] = (uint8_t)((b[0] & ~0x30) | ((uint8_t)(f9_a68f() << 4) & 0x30));
	b[7] = can_sum(b, 8);
	if (can_drv_tx_request(TX_390) == 1) {
		if (N.cnt390 < 0xFF) N.cnt390++;
		else N.cnt390 = 0;
	}
}

void can_net_tx6xx(uint8_t n)
{
	static const struct { uint16_t buf; uint8_t idx; } t[8] = {
		{ 0x36DC, TX_65C }, { 0x36E4, TX_65D }, { 0x36EC, TX_65E }, { 0x36F4, TX_65F },
		{ 0x369B, TX_68A }, { 0x36FC, TX_68B }, { 0x3704, TX_68C }, { 0x370C, TX_68D },
	};
	uint8_t tmp[8];
	can_6xx_build(n, tmp);
	memcpy(CAN_BUF(t[n].buf), tmp, 8);
	can_drv_tx_request(t[n].idx);
}

void can_net_a678(void)
{
	if (N.tmr505 != 0 && N.tmr505 != 0xFF) { N.tmr505--; return; }
	if (N.tmr505 == 0) N.b6hi505 = 0;
}

static void setbits(uint8_t *p, uint8_t mask, uint8_t v) { *p = (uint8_t)((*p & ~mask) | (v & mask)); }

void can_net_a4b5(void)
{
	uint8_t *b = CAN_BUF(0x368B);
	setbits(&b[6], 0x03, N.b6lo505);
	setbits(&b[6], 0x0C, (uint8_t)(N.b6mid505 << 2));
	can_net_a678();
	setbits(&b[6], 0xF0, (uint8_t)(N.b6hi505 << 4));
	if (N.b6hi505 != 0 && (N.b6lo505 != 0 || N.b6mid505 != 0)) spas_bgnd(0x7D24FB);
	setbits(&b[1], 0x03, N.b1_505);
	setbits(&b[1], 0x1C, (uint8_t)(N.lvl505[0] << 2));          /* 2A4C */
	setbits(&b[1], 0xE0, (uint8_t)(N.lvl505[2] << 5));          /* 2A4E */
	setbits(&b[2], 0x07, N.lvl505[1]);                          /* 2A4D */
	setbits(&b[2], 0x38, (uint8_t)(N.lvl505[3] << 3));          /* 2A4F */
	setbits(&b[3], 0x07, N.lvl505[5]);                          /* 2A51 */
	setbits(&b[3], 0x38, (uint8_t)(N.lvl505[7] << 3));          /* 2A53 */
	setbits(&b[4], 0x07, N.lvl505[6]);                          /* 2A52 */
	setbits(&b[4], 0x38, (uint8_t)(N.lvl505[8] << 3));          /* 2A54 */
	setbits(&b[5], 0x07, N.lvl505[4]);                          /* 2A50 */
	setbits(&b[5], 0x38, (uint8_t)(N.lvl505[9] << 3));          /* 2A55 */
}

void can_net_9eed(uint8_t v) { setbits(CAN_BUF(0x368C), 0x03, v); }

void can_net_9efa(uint8_t b0)
{
	*CAN_BUF(0x368B) = b0;
	N.hmi_116c = 0;
	if (b0) N.b1_505 |= 2;
	else N.b1_505 &= 0x01;
	can_net_9eed(N.b1_505);
}

void can_net_9f1c(uint8_t b0, uint8_t t)
{
	if (t < 0xFF && N.hmi_116c == 0) {
		N.hmi_116c = 1;
		N.hmi_116d = t;
	}
	if (N.hmi_116c == 1 && N.hmi_116d != 0) {
		N.hmi_116d--;
		*CAN_BUF(0x368B) = b0;
		N.b1_505 |= 2;
	} else if (N.hmi_116c == 1 && N.hmi_116d == 0) {
		*CAN_BUF(0x368B) = 0;
		N.b1_505 &= 0x01;
		sw_8236();
	} else {
		*CAN_BUF(0x368B) = b0;
	}
	can_net_9eed(N.b1_505);
}

void can_net_a63f(uint8_t which, uint8_t v)
{
	switch (which) {
	case 0: N.b6lo505 = v; break;
	case 1: N.b6mid505 = v; break;
	case 2: N.b6lo505 = v; N.b6mid505 = v; break;
	default: spas_bgnd(0x7D2648); break;
	}
}

void can_net_a65e(uint8_t b6hi, uint8_t tmr) { N.b6hi505 = b6hi; N.tmr505 = tmr; }
void can_net_a68c(uint8_t on) { if (on == 1) N.b1_505 |= 2; else N.b1_505 &= (uint8_t)~2u; }
void can_net_a69a(uint8_t on) { if (on == 1) N.b1_505 |= 1; else N.b1_505 &= (uint8_t)~1u; }
void can_net_a6a8(const uint8_t lvl[10]) { memcpy(N.lvl505, lvl, 10); }
void can_net_ac9d(void) { N.diag_116e = 0; }
void can_net_aca1(void) { N.diag_116e = 1; }

/* ------------------------------------------------------------ 주기 작업 */

void can_net_supervise(void)
{
	diag_isotp_timers();     /* F6:9688 */
	diag_service();          /* F5:BB53 */
	can_comm_supervise();    /* F9:8868 */
}

void can_net_slot7(void)
{
	can_net_tx390();
	if (cfg_a294() != 0)
		for (uint8_t n = 0; n < 8; n++) can_net_tx6xx(n);
	can_net_9c72();
	if (N.bfd5_done == 0) {
		if (dem_bfd5() == 1) N.bfd5_done = 1;
		ff_seq_init();           /* F4:A1CB */
	}
	wheel_stuck_step();
}

void can_net_slot8(void)
{
	can_net_a4b5();
	code_step();
	hmi_send();
	can_drv_tx_request(TX_505);   /* F4:A623 */
	if (cfg_92d4() != 1) return;
	if (cfg_9775() == 0) {
		dem_mask_set(0x10000000u);
		dem_mask_clear(0x08000000u);
	} else {
		dem_mask_clear(0x10000000u);
		dem_mask_set(0x08000000u);
	}
	if (cfg_8473() == 1) dem_mask_set(0x80000000u);
}

/* ------------------------------------------------------------ getter */

uint8_t can_a241(void) { return N.unk_2a92 == 0; }
uint8_t can_a24f(void) { return N.unk_2a91 == 0; }
int16_t can_a25d(void) { return N.div392b; }
void can_a261(uint16_t *mag, uint8_t *sign) { *mag = N.mag392a; *sign = N.sign392a; }
uint8_t can_a272(void) { return N.mdps; }
void can_a276(uint16_t *mag, uint8_t *sign) { *mag = N.mag392b; *sign = N.sign392b; }
uint8_t can_a287(void) { return 0; }
uint8_t can_a289(void)
{
	uint8_t r = 0;
	if (N.reverse == 1) r = 1;
	if (cfg_98d4() != 0) r = 1;
	return r;
}
uint8_t can_a2a6(void) { return N.sens_off; }
uint8_t can_a2aa(void) { return N.unk_2a81; }
uint8_t can_a2ae(void) { return N.unk_2a80; }
uint8_t can_a2b2(void) { return dem_state(0x47) == 2 || dem_bd72(0x47) != 0; }
uint16_t can_a2c8(void)
{
	uint16_t v = (uint16_t)((uint16_t)(N.speed + 50u) / 100u);
	if (cfg_98d4() != 0) v = 0;
	return v;
}
uint16_t can_a2e5(void) { return N.speed; }
uint8_t can_a2e9(void) { return N.v153; }
uint8_t can_a2ed(void) { return N.unk_2a7b; }
uint8_t can_a2f1(void) { return N.unk_2a7a; }
uint8_t can_a2f5(void) { return N.v580; }
uint8_t can_a2f9(void) { return N.unk_2a77; }
uint8_t can_a2fd(void) { return N.unk_2a76; }
uint8_t can_a301(void) { return N.unk_2a78; }
int16_t can_a305(void) { return N.v220; }
uint16_t can_a309(void) { return N.tcnt_4b1; }
uint16_t can_a30d(void) { return N.tcnt_hi_4b1; }
uint8_t can_a312(void) { return N.dir_b44; }
uint8_t can_a316(void) { return N.dir_b46; }
uint16_t can_a324(void) { return can_a2e5(); }
uint16_t can_a329(void) { return can_a2e5(); }
uint8_t can_a365(void) { return dem_state(0x52) == 2 ? 0x0F : N.gear; }
uint8_t can_a37c(void) { return N.v47f == 2 || N.v47f == 3; }
uint8_t can_a399(void) { return N.inv_chs; }
void can_a39d(void) { N.inv_chs = 0; }
uint8_t can_a3a1(void) { return N.inv392; }
void can_a3a5(void) { N.inv392 = 0; }
void can_a3a9(uint16_t *mag, uint8_t *sign) { *mag = N.mag220b; *sign = N.sign220b; }
uint16_t can_a3ba(void) { return 0x0FA0; }
uint8_t can_a4a4(void) { return N.unk_2a5b; }
uint8_t can_a4a8(void) { return N.v220_ok != 1; }
uint8_t can_a4b1(void) { return N.v220_ok; }
uint16_t can_a62b(void) { return N.wheel0; }
uint16_t can_a62f(void) { return N.wheel1; }
uint16_t can_a633(void) { return N.wheel2; }
uint16_t can_a637(void) { return N.wheel3; }
uint8_t can_a63b(void) { return N.rev_src; }
uint8_t can_a667(void) { return N.b6hi505 != 0; }
uint16_t can_acc1(void) { return N.tcnt_hi_392; }
uint8_t can_acc6(void) { return N.wheel_upd == 0x0F; }

uint8_t can_9df4(uint8_t *out)
{
	if (N.v350 > 200 || dem_state(0x56) == 2 || dem_state(0x57) == 2) { *out = 0; return 0; }
	*out = N.v350_t;
	return 1;
}
uint8_t can_9e4c(uint8_t *out) { return can_9df4(out); }   /* 원본도 같은 코드 */
uint8_t can_9e29(void) { uint8_t v; return can_9df4(&v) ? v : 0; }
uint8_t can_9e40(void) { uint8_t v; can_9df4(&v); return v; }
uint8_t can_9e81(void) { return N.wheel_stuck; }
