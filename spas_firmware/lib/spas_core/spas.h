/* spas_core 진입점 (notes/design.md 5장)
 *
 * 표준 C 와 hal.h 만 쓴다. 원본 로직은 기능 단위 모듈로 여기에 옮긴다.
 * 지금 있는 것: CAN 드라이버(can_drv), CAN 메시지(can_net), 통신 감시(can_comm), 진단(diag_*), DEM(dem),
 * 비휘발 저장(nv_*), 사양 값(cfg), 스케줄러(sched)와 슬롯(slots).
 * 아직 옮기지 않은 원본 함수는 spas_ext.h 경계로 부른다 (notes/can_map.md 9절).
 */
#ifndef SPAS_H
#define SPAS_H

#include <stdbool.h>
#include <stdint.h>

void spas_start(void);  /* 켤 때 한 번 (원본 F9:8D04). hal_init 다음 */
void spas_init(void);   /* 그 가운데 앱 초기화 F9:8F0F. spas_start 가 부른다 (시험이 따로 부르려고 연다) */

/* 주 루프에서 1 ms 마다 부른다. 시간은 spas_tcnt() 로 재므로 now_ms 는 쓰지 않는다. */
void spas_tick(uint32_t now_ms);

#endif
