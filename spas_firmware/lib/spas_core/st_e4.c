/* 조향 경로와 조향각: 원본 E4 의 함수 1개 (E4:9108–E4:9108). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* E4:9108 */
uint16_t e4_9108(uint8_t a)
{
	uint16_t n1;
	n1 = uw(DIST(a));      /* 센서 거리: 초음파 모듈의 RAM 이다 */
	if (ub(0x15AA) == 4 && a != 0 && a != 15 && a != 16 && a != 31) n1 = -1;
	return n1;
}
