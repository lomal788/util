/* 주기 작업 (임시)
 *
 * 원본 스케줄러는 고정 ms 주기가 아니다. F9:8D28 루프가 슬롯 20개를 그룹·진행도 조건으로 고른다
 * (legacy/docs/Boot 3장). 그 로직을 옮길 때 이 파일을 원본 구조로 바꾼다. 지금은 골격 시험용 고정 주기 표다.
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
