/* ISO-TP (ISO 15765-2): 원본 F6:922E–9C1E 의 C 판 (notes/diag_map.md 2절)
 *
 * - 물리 7B1: 단일·첫·연속 프레임과 흐름 제어. 기능 7DF: 단일 프레임만.
 * - ECU 가 보내는 흐름 제어는 30 08 14 (블록 8, STmin 20 ms). 응답 첫 프레임 뒤 흐름 제어가 안 오면 다시 보내지 않고 끝낸다.
 * - 송신은 7B9 (CAN 송신 인덱스 0, 버퍼 36A3) 한 프레임씩. 완료(F6:98B3)에서 다음 단계로 간다.
 * - RAM 은 원본 2E58–2E7C 를 그대로 쓴다(diag_mem.h). 타이머는 감시 슬롯(F4:9D9D, 2틱)마다 하나씩 줄어든다.
 * F8:808E/80B4 인터럽트 잠금은 단일 실행이라 뺐다. FD:4B44/4B7D(CAN 인터럽트 잠금)는 can_drv 에 있다.
 */
#ifndef SPAS_DIAG_TP_H
#define SPAS_DIAG_TP_H

#include <stdint.h>

void diag_isotp_init(void);                              /* F6:922E */
uint8_t diag_pre_7df(const uint8_t *data, uint8_t dlc);  /* F6:9A74  늘 0 (버퍼 없이 여기서 처리) */
uint8_t diag_pre_7b1(const uint8_t *data, uint8_t dlc);  /* F6:92EF  늘 0 */
void diag_tx_7b9_done(void);                             /* F6:98B3 */
void diag_isotp_timers(void);                            /* F6:9688 */

/* 서비스 쪽(diag_svc)이 부르는 것 */
uint8_t diag_tp_tx_start(uint16_t len, uint16_t ptr);    /* F6:9635  0 접수, 1 길이 오류, 3 송신 중 */
void diag_tp_rx_release(void);                           /* F6:9A4B */
void diag_tp_df_release(void);                           /* F6:9ACD */
void diag_tp_rx_err(uint8_t e);                          /* F6:9A56  [2E79] b0–1 */

#endif
