/* 비휘발 저장 관리자 (원본 F6:B6AF–BFF8). 바깥 모듈이 쓰는 것만. 자세한 것은 notes/nv_map.md
 *
 * 다른 모듈은 D-Flash 를 직접 보지 않고 NV 영상 RAM(바탕 [11F6] = 3734, 블록 0–5)만 읽고 쓴다.
 * nv_write 는 영상을 바꾸고 블록 쓰기를 요청한다. 실제 D-Flash 쓰기는 nv_main(10 ms)이 나누어 한다.
 */
#ifndef SPAS_NV_H
#define SPAS_NV_H

#include <stdint.h>

void nv_init(void);                           /* F6:BD30  F9:8F0F 앱 초기화 */
void nv_main(void);                           /* F6:BDC9  sched_slot0·2 의 첫 호출 */
uint16_t nv_base(void);                       /* [11F6] (F6:BFF8 = 3734) */
uint8_t nv_read(uint16_t src, uint8_t *dst, uint8_t len);        /* F6:BE1E  1 복사함, 0 아직 준비 안 됨(dst 는 그대로) */
uint8_t nv_write(const uint8_t *src, uint16_t dst, uint8_t len); /* F6:BE47  1 요청함, 0 준비 안 됨·그 블록이 바쁨 */
uint8_t nv_busy(void);                        /* F6:BF29  0 쉼 */
uint8_t nv_block_state(uint8_t b);            /* F6:BF44  0 두 사본, 1 하나 이하 사본, 2 준비 안 됨 */
uint8_t nv_req_backup(void);                  /* F6:BF91  부트로더로 가기 전 블록 4 를 7E00 에 (E7:80CF) */
uint8_t nv_not_ready(void);                   /* F6:BFB3, BFE1  1 = [2F0F] ≠ 6 */
uint8_t nv_req_format(void);                  /* F6:BFC6  페이지 영역을 지우고 다시 만든다 (E7:800A) */

#endif
