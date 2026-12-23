/* CAN 통신 감시: 원본 F9:87A8–8928 의 C 판 (버스 오프 감지 뒤 재초기화, 송신 허가·막기)
 *
 * 상태 [351F]: 2 = 정지(MSCAN init 모드, 송신 금지), 3 = 동작, 4 = 버스 오프 뒤 송신 재허가 대기.
 * 요청 [351E]: 3 = 시작(F9:883F, 앱 초기화 F9:8FAA 에서 한 번), 2 = 정지(F9:8845, 부르는 곳 없음).
 * 버스 오프: 오류 ISR(FD:46FB) → F9:881F 가 송신을 끄고 MSCAN 을 다시 초기화한다. 다음 감시에서 상태 4 로 가서
 * [351D] 번 감시 뒤 송신을 다시 허가한다. 첫 송신 완료(F9:8851)가 회복 표시를 지운다.
 * 버스 오프가 [351C] 창(45번 감시) 밖에서 다시 나면 대기를 10 으로 늘리고 이벤트 47 고장을 한 번 보고한다.
 */
#ifndef SPAS_CAN_COMM_H
#define SPAS_CAN_COMM_H

#include <stdint.h>

typedef struct {
	uint8_t busoff;     /* 3518  4 = 버스 오프 재초기화함(F9:881F), 감시가 지운다 */
	uint8_t recovering; /* 3519  1 = 재초기화 뒤 아직 송신 완료 없음 */
	uint8_t evt_sent;   /* 351A  1 = 이벤트 47 고장 보고함 */
	uint8_t win_over;   /* 351B  1 = 창 타이머가 끝남 */
	uint8_t win_tmr;    /* 351C  창 타이머(감시 횟수) */
	uint8_t retx_tmr;   /* 351D  송신 재허가까지 남은 감시 횟수 */
	uint8_t req;        /* 351E  요청 */
	uint8_t state;      /* 351F  상태 */
} can_comm_state;

extern can_comm_state can_comm;

void can_comm_init(void);              /* F9:87ED → 87F2, 8800 */
void can_comm_start_req(void);         /* F9:883F */
void can_comm_stop_req(void);          /* F9:8845 */
uint8_t can_comm_get_state(void);      /* F9:884B */
void can_comm_supervise(void);         /* F9:8868  감시마다(2틱) */
void can_comm_bus_off(void);           /* F9:881F  오류 ISR 이 부른다 */
uint8_t comm_rx_accept(void);          /* F9:911B  받은 프레임을 처리할지. 늘 1 */
void comm_rx_unknown(void);            /* F9:911A  표에 없는 ID. 하는 일이 없다 */
void comm_error(uint8_t code);         /* F9:911E  드라이버 오류 코드. 하는 일이 없다 */
void can_comm_tx_confirm(uint8_t hw);  /* F9:8851  송신 완료마다 */

#endif
