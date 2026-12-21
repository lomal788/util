/* spas_core 진입점 (notes/design.md 5장)
 *
 * 표준 C 와 hal.h 만 쓴다. 원본 로직은 기능 단위 모듈로 여기에 옮긴다.
 * 지금은 골격뿐이다: CAN 수신을 비워 ID 별 처리기로 넘기는 틀과 임시 주기 작업 표만 있다.
 */
#ifndef SPAS_H
#define SPAS_H

#include <stdbool.h>
#include <stdint.h>

void spas_init(void);

/* 주 루프에서 1 ms 마다 부른다. now_ms 는 hal_tick_ms() 값이다. */
void spas_tick(uint32_t now_ms);

#endif
