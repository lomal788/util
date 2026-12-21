/* 원본 RAM 주소 ↔ C 변수 대응 (CAN 계층). 시험이 에뮬레이터 RAM 과 맞추고 비교할 때 쓴다.
 * 16비트 값은 원본 RAM 에 큰 끝(big-endian)으로 있다. 배열(kind 2)은 바이트 그대로다. */
#ifndef SPAS_CAN_RAM_MAP_H
#define SPAS_CAN_RAM_MAP_H

#include <stdint.h>

typedef struct {
	uint16_t addr;      /* 원본 로컬 RAM 주소 */
	uint16_t size;      /* 바이트 */
	void *ptr;
	uint8_t kind;       /* 0 부호 없는 수, 1 부호 있는 수, 2 바이트 배열 */
	const char *name;
} can_ram_entry;

extern const can_ram_entry can_ram_map[];
extern const unsigned can_ram_map_n;

#endif
