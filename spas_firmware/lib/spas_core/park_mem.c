/* 주차 상태 기계의 RAM (park_mem.h) */
#include "park.h"
#include "park_mem.h"
#include "spas_ext.h"

/* 처음 값이 0 이 아닌 곳 (원본의 초기화 표가 넣는다). lim 은 사양을 읽으면 바뀐다 */
park_ram_t park_ram = { .hmi1 = { 0xFF }, .lim = { 0x0A, 0x07, 0x05, 0x28, 0x27, 0x10, 0xD8, 0xF0, 0x0A, 0x00, 0x0A, 0x03 } };
int16_t park_stale[5];

uint8_t *park_find(uint16_t a)
{
#define X(b, n, name) if (a >= 0x##b && a < 0x##b + (n)) return &park_ram.name[a - 0x##b];
	PARK_RAM_LIST(X)
#undef X
	return 0;
}
uint8_t *park_none(uint16_t a)
{
	static uint8_t none;
	spas_bgnd(0xD1AA0000u | a);
	return &none;
}
