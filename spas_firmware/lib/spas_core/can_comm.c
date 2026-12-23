/* CAN 통신 감시 (원본 F9:87A8–8928). 설명은 can_comm.h */
#include "can_comm.h"
#include "can_drv.h"
#include "spas_ext.h"

can_comm_state can_comm;
#define C can_comm

/* F8:808E / F8:80B4 인터럽트 잠금은 C 에서 할 일이 없다(수신·완료를 주 루프에서 처리). F4:AC93·AC96·AC97·AC98, F9:9108·9111 은 빈 함수다 */

/* 드라이버가 부르지만 원본에서도 속이 빈 자리 */
uint8_t comm_rx_accept(void) { return 1; }
void comm_rx_unknown(void) {}
void comm_error(uint8_t code) { spas_note(0x7E511Eu, code); }      /* 기록은 시험이 코드를 견주는 데만 쓴다 */

/* F9:87A8 (F9:8800 도 같은 일을 한다) */
static void stop_87a8(void)
{
	C.win_tmr = 0;
	C.win_over = 0;
	C.evt_sent = 0;
	C.recovering = 0;
	can_drv_tx_disable();      /* FD:49FB */
	can_drv_hw_init(0);        /* FD:422C */
	can_drv_stop();            /* FD:4B01 */
}

void can_comm_init(void)
{
	C.state = 2;
	C.busoff = 0;
	C.req = 0;
	C.retx_tmr = 0;
	stop_87a8();               /* F9:87F2 는 F9:8800 으로 이어진다 */
}

/* F9:87D5 */
static void clear_87d5(void)
{
	C.retx_tmr = 0;
	C.win_tmr = 0;
	C.win_over = 0;
	C.evt_sent = 0;
	C.recovering = 0;
}

void can_comm_start_req(void) { C.req = 3; }
void can_comm_stop_req(void) { C.req = 2; }
uint8_t can_comm_get_state(void) { return C.state; }

void can_comm_supervise(void)
{
	if (C.win_tmr != 0 && --C.win_tmr == 0) C.win_over = 1;
	switch (C.state) {
	case 2:
		if (C.req != 3) return;
		can_drv_restart();     /* FD:4B33 */
		can_drv_tx_enable();   /* FD:49E7 */
		C.state = 3;
		C.req = 0;
		return;
	case 3:
		if (C.busoff == 4) {
			if (C.win_over == 0) {
				C.retx_tmr = 5;
				if (C.win_tmr == 0) C.win_tmr = 0x2D;
			} else {
				C.retx_tmr = 10;
				if (C.evt_sent == 0) {
					C.evt_sent = 1;
					dem_report(0x47, 1);   /* F9:90FC */
				}
			}
			C.state = 4;
			C.busoff = 0;
		}
		if (C.req != 2) return;
		if (C.state == 4) clear_87d5();
		stop_87a8();
		C.state = 2;
		C.req = 0;
		return;
	case 4:
		if (C.req == 2) {
			clear_87d5();
			stop_87a8();
			C.state = 2;
			C.req = 0;
			return;
		}
		if (C.retx_tmr != 0 && --C.retx_tmr == 0) {
			can_drv_tx_enable();
			C.state = 3;
		}
		return;
	default:
		spas_hang(0x7D2C9B);   /* F4:AC9B: 제자리 루프(워치독 리셋을 기다림) */
		return;
	}
}

void can_comm_bus_off(void)
{
	if (C.state == 3) {
		can_drv_tx_disable();
		can_drv_hw_init(0);
		C.recovering = 1;
		C.busoff = 4;
	}
	/* F9:9109 는 상태를 읽기만 한다 */
}

void can_comm_tx_confirm(uint8_t hw)
{
	(void)hw;
	if (C.recovering != 1) return;
	C.recovering = 0;
	C.win_tmr = 0;
	C.win_over = 0;
	C.evt_sent = 0;
}
