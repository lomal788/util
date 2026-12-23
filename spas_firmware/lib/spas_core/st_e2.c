/* 조향 경로와 조향각: 원본 E2 의 함수 6개 (E2:86B0–E2:8E58). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* E2:86B0 */
void e2_86b0(void)
{
	uint16_t n1;
	uint8_t *q1;
	q1 = km(0x1406);
	n1 = 60;
	for (;;) {
		b16s(q1, 0);
		if (n1 == 1) return;
		q1 += 2;
		n1--;
	}
}

/* E2:86C3 */
void e2_86c3(void)
{
	uint16_t n1;
	uint8_t *q1;
	q1 = km(0x138E);
	n1 = 60;
	for (;;) {
		b16s(q1, 0);
		if (n1 == 1) return;
		q1 += 2;
		n1--;
	}
}

/* E2:8820 */
uint8_t e2_8820(void)
{
	return kb(0xA437);
}

/* E2:8E4E */
uint16_t e2_8e4e(void)
{
	return kw(0xA3F8);
}

/* E2:8E53 */
uint16_t e2_8e53(void)
{
	return kw(0xA3F6);
}

/* E2:8E58 */
uint16_t e2_8e58(void)
{
	return kw(0xA3F4);
}
