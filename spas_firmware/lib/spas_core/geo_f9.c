/* 탐지와 조향이 같이 쓰는 함수: 원본 F9 의 함수 1개 (F9:969A–F9:969A). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F9:969A */
uint16_t f9_969a(uint8_t a)
{
	uint8_t f[3];
	int16_t n1;
	uint8_t k;
	f4_a276(f, f + 2);
	n1 = b16(f);
	if (f[2] != 0) n1 = -n1;
	if (kb(0xBB72) == 0) n1 -= kw(0x359D);
	if (a != 0) {
		if (a != 2) return n1;
		k = 2;
	} else {
		k = 20;
	}
	n1 = sdiv16((int16_t)(n1 * 3), k);
	return n1;
}
