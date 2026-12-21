/* 주기 작업 (임시)
 *
 * 원본 스케줄러는 고정 ms 주기가 아니다. F9:8D28 루프가 슬롯 20개를 그룹·진행도 조건으로 고른다
 * (legacy/docs/Boot 3장). 그 로직을 옮길 때 이 파일을 원본 구조로 바꾼다.
 * 그때까지 spas.c 가 이 고정 주기 표로 감시(10 ms)·slot7(20 ms)·slot8(50 ms)를 돌린다.
 * 원본이 시작 직후 틱 6 에 slot7·slot8 을 한 번 더 도는 것은 아직 없다 (notes/can_map.md 9절).
 */
#ifndef SPAS_SCHED_H
#define SPAS_SCHED_H

#include <stdint.h>

typedef void (*sched_fn)(uint32_t now_ms);

typedef struct {
	sched_fn fn;
	uint16_t period_ms;
	uint16_t offset_ms;
} sched_task;

void sched_init(const sched_task *tasks, unsigned n);
void sched_run(uint32_t now_ms);   /* 마감이 지난 작업을 표 순서대로 한 번씩 실행한다 */

#endif
