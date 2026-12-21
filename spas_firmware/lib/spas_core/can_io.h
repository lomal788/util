/* CAN 수신 분배와 송신 (골격)
 * 메시지별 해석은 원본 CAN 처리(legacy CanCore, 에뮬레이터 대조 완료)를 옮길 때 채운다.
 */
#ifndef SPAS_CAN_IO_H
#define SPAS_CAN_IO_H

#include "hal.h"

typedef void (*can_rx_handler)(const hal_can_frame *f, uint32_t now_ms);

#define CAN_RX_HANDLERS_MAX 32

void can_io_init(void);
bool can_io_register(uint32_t id, can_rx_handler h);   /* 같은 ID 를 다시 등록하면 바꾼다 */
uint32_t can_io_poll(uint32_t now_ms);                 /* 받은 프레임을 모두 분배하고 개수를 돌려준다 */
bool can_io_send(uint32_t id, uint8_t dlc, const uint8_t *data);
uint32_t can_io_unhandled(void);                       /* 처리기 없는 수신 프레임 수 */

#endif
