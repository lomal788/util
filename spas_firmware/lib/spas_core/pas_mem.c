/* 전압 판정·PAS 모드·PAS 경고 모듈의 RAM (pas_mem.h) */
#include "pas_mem.h"

#include "spas_ext.h"

/* 시작 코드가 채우는 처음 값. 사양이 준비되면 NV 값으로 바뀐다 (lvl_limits) */
pas_ram_t pas_ram = { .lim = { 0x78, 0x3C, 0x1E, 0x00, 0x05 } };

uint8_t *pas_none(uint16_t a)
{
	static uint8_t none;
	spas_bgnd(0xD1A80000u | a);
	return &none;
}
