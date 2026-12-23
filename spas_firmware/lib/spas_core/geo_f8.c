/* 탐지와 조향이 같이 쓰는 함수: 원본 F8 의 함수 4개 (F8:B76D–F8:B7D7). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F8:B76D */
void f8_b76d(uint8_t *p)
{
	uint8_t *q1;
	q1 = f7_ac7a();
	b16s(p, b16(q1 + 1));
	b16s(p + 2, b16(q1 + 3));
	b16s(p + 4, b16(q1 + 5));
	b16s(p + 6, b16(q1 + 7));
}

/* F8:B78C */
void f8_b78c(uint8_t *p)
{
	uint8_t *q1;
	q1 = f7_ac7e();
	b16s(p, b16(q1 + 1));
	b16s(p + 2, b16(q1 + 3));
	b16s(p + 4, b16(q1 + 5));
	b16s(p + 6, b16(q1 + 7));
}

/* F8:B7AB */
void f8_b7ab(uint8_t a, uint8_t *p)
{
	uint8_t *q1;
	if (a >= 2) {
		spas_bgnd(0x7E37D2u);
	} else {
		q1 = km(f7_ac8a(1, a));
		b16s(p, b16(q1 + 1));
		b16s(p + 2, b16(q1 + 3));
		b16s(p + 4, b16(q1 + 5));
		b16s(p + 6, b16(q1 + 7));
	}
}

/* F8:B7D7 */
void f8_b7d7(uint8_t a, uint8_t *p)
{
	uint8_t *q1;
	if (a >= 2) {
		spas_bgnd(0x7E37FDu);
	} else {
		q1 = km(f7_ac8a(0, a));
		b16s(p, b16(q1 + 1));
		b16s(p + 2, b16(q1 + 3));
		b16s(p + 4, b16(q1 + 5));
		b16s(p + 6, b16(q1 + 7));
	}
}
