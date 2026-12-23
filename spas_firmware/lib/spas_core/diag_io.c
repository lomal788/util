/* 진단 30 ioControlByLocalId (diag_io.h) */
#include "diag_io.h"

#include "diag_id.h"

#include "diag_mem.h"
#include "diag_svc.h"
#include "park_mem.h"
#include "snd.h"

#define IO_ST 0x11AAu        /* 출력 시험: 0 꺼짐, 1 켬, 2 끔 */
#define T390  park_ram.test  /* [1332] 표시, [1333] 단계 */

void diag_io_set(uint8_t on)
{
	if (on == 1) {
		w8(IO_ST, 1);
		snd_test_on(cfg_ac48(0));
	} else {
		w8(IO_ST, 2);
		snd_test_off();
	}
}

void diag_io_stop(void)
{
	w8(IO_ST, 0);
	snd_test_end();
}

uint8_t diag_io_active(void) { return m8(IO_ST) != 0; }

uint8_t up_a6fc(void)
{
	switch (T390[1]) {
	case 1: case 8: return 3;
	case 3: return (T390[0] & 0x10) && !(T390[0] & 0x08) ? 1 : 4;
	case 4: case 5: case 6: return 1;
	case 7: return 2;
	case 9: return 5;
	default: return 0;                         /* 0, 2, 10 이상 */
	}
}

uint8_t up_a746(uint8_t v)
{
	if (T390[1] != 2 && T390[1] != 7) return 0x22;
	if (v != 6) return 0x31;
	T390[0] |= 0x20;
	return 0;
}

#define LEN(arg) m16((uint16_t)((arg) + 2u))
#define RLEN(arg, n) w16((uint16_t)((arg) + 6u), (n))

/* 식별자 00: 출력 시험. 돌려준 값 = NRC */
static uint8_t io_out(uint16_t arg, uint16_t req, uint16_t rsp)
{
	uint8_t v;
	switch (m8((uint16_t)(req + 1u))) {
	case 0:
		if (LEN(arg) != 2) return 0x79;
		diag_io_stop();
		RLEN(arg, 2);
		return 0;
	case 1:
		if (LEN(arg) != 2) return 0x79;
		RLEN(arg, 3);
		w8((uint16_t)(rsp + 2u), m8(IO_ST) == 1);
		return 0;
	case 7:
		if (LEN(arg) != 3) return 0x79;
		RLEN(arg, 2);                          /* 31 로 끝나도 써 둔다 */
		v = m8((uint16_t)(req + 2u));
		if (v > 1) return 0x31;
		diag_io_set(v);
		return 0;
	default:
		return 0x31;
	}
}

/* 식별자 01: 조향 시험 */
static uint8_t io_steer(uint16_t arg, uint16_t req, uint16_t rsp)
{
	uint8_t nrc;
	switch (m8((uint16_t)(req + 1u))) {
	case 0:
		if (LEN(arg) != 2) return 0x79;
		up_a697(0);
		RLEN(arg, 2);
		return 0;
	case 1:
		if (LEN(arg) != 2) return 0x79;
		w8((uint16_t)(rsp + 2u), up_a6fc());
		RLEN(arg, 3);
		return 0;
	case 7:
		if (LEN(arg) != 3) return 0x79;
		nrc = up_a746(m8((uint16_t)(req + 2u)));
		RLEN(arg, 2);                          /* 원본은 NRC 를 남긴 뒤에도 쓴다 */
		return nrc;
	default:
		return 0x31;
	}
}

void diag_h_30(uint16_t arg)
{
	uint16_t req = m16(arg), rsp = m16((uint16_t)(arg + 4u));
	uint8_t nrc;
	if (LEN(arg) == 0) nrc = 0x79;
	else if (m8(req) == 0) nrc = io_out(arg, req, rsp);    /* 길이 1 이면 제어는 버퍼에 남은 바이트다 (원본 그대로) */
	else if (m8(req) == 1) nrc = io_steer(arg, req, rsp);
	else nrc = 0x12;
	if (nrc) diag_nrc_set(nrc);
	diag_respond();
}
