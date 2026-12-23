/* 주차 공간 탐지: 원본 E3 의 함수 1개 (E3:809B–E3:809B). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* E3:809B */
void e3_809b(void)
{
	uint8_t k, k2;
	ksb(0x1496, 0);
	ksb(0x1495, 0);
	ksb(0x1494, 0);
	ksb(0x1493, 0);
	ksb(0x1492, 0);
	ksb(0x1491, 0);
	k = 0;
	k2 = 0;
	for (;;) {
		ksb(0x147E + k2, 0);
		k++;
		if (k >= 19) return;
		k2 = k;
	}
}
