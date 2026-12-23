/* 조향 경로와 조향각: 원본 F2 의 함수 1개 (F2:811B–F2:811B). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F2:811B */
uint8_t f2_811b(uint8_t *p)
{
	uint16_t n1;
	uint8_t k;
	k = 0;
	n1 = 0;
	if (kb(0xAC63) != 0 && kw(0xAC61) != 0) {
		k = 3;
		n1 = kw(0xAC61);
	}
	if (k == 0 || kb(0xAC63) == 0) b16s(p, 0);
	else b16s(p, udiv32(kb(0xAC63) + n1 * 100, kb(0xAC63) * 2));
	return k;
}
