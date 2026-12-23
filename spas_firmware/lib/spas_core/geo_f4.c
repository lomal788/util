/* 탐지와 조향이 같이 쓰는 함수: 원본 F4 의 함수 7개 (F4:9E81–F4:A637). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F4:9E81 */
uint8_t f4_9e81(void)
{
	return can_net.wheel_stuck;
}

/* F4:A276 */
void f4_a276(uint8_t *p, uint8_t *p2)
{
	b16s(p, can_net.mag392b);
	p2[0] = can_net.sign392b;
}

/* F4:A289 */
uint8_t f4_a289(void)
{
	uint8_t k;
	k = 0;
	if (can_net.reverse == 1) k = 1;
	if (cfg_98d4()) k = 1;
	return k;
}

/* F4:A62B */
uint16_t f4_a62b(void)
{
	return can_net.wheel0;
}

/* F4:A62F */
uint16_t f4_a62f(void)
{
	return can_net.wheel1;
}

/* F4:A633 */
uint16_t f4_a633(void)
{
	return can_net.wheel2;
}

/* F4:A637 */
uint16_t f4_a637(void)
{
	return can_net.wheel3;
}
