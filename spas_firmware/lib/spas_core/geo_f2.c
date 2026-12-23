/* 탐지와 조향이 같이 쓰는 함수: 원본 F2 의 함수 5개 (F2:9F8C–F2:BE6C). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F2:9F8C */
void f2_9f8c(uint8_t *p)
{
	if (!p) spas_bgnd(0x7C9F91u);
	if (p) {
		b16s(p + 24, 0);
		b32s(p + 19, 0);
		b32s(p + 11, 0);
		b32s(p + 15, 0);
		b16s(p + 26, 0);
		p[30] = 0;
		b16s(p + 28, 0);
		b32s(p + 31, 0);
		p[23] = 0;
		f2_b8f3(p);
	}
}

/* F2:B8F3 */
void f2_b8f3(uint8_t *p)
{
	if (!p) spas_bgnd(0x7CB8F8u);
	if (p) {
		b32s(p, 0);
		b16s(p + 4, 0);
		p[6] = 0;
		b32s(p + 7, 0);
	}
}

/* F2:B990 */
void f2_b990(uint8_t *p)
{
	int16_t n1, n2;
	n1 = 0;
	n2 = 0;
	for (;;) {
		f2_9f8c(p + (uint16_t)(n2 * 35));
		n1++;
		if (n1 >= 3) {
			b16s(p + 105, 0);
			return;
		}
		n2 = n1;
	}
}

/* F2:BDF5 */
uint8_t f2_bdf5(uint8_t *p, uint8_t a)
{
	uint8_t k, k2, k3;
	k = 0;
	p[0] = a;
	b32s(p + 114, 0);
	p[118] = 0;
	b32s(p + 108, 0);
	b16s(p + 112, 0);
	b32s(p + 119, 0);
	b16s(p + 140, 0);
	p[142] = 0;
	f2_b990(p + 1);
	f2_be6c(p + 123, 0);
	b16s(p + 138, kw(0x3622));
	k2 = e1_8f76(p[0]);
	k3 = e2_90c9(p[0]);
	if (k2 == 0 || k3 == 0) spas_bgnd(0x7CBE5Au);
	if (k2 != 0 && k3 != 0) k = 1;
	return k;
}

/* F2:BE6C */
void f2_be6c(uint8_t *p, uint8_t a)
{
	uint8_t f[4];
	b32s(f, 0);
	if (a == 0) f3_a2f8(p, f, 0, 0, a);
	else f3_9db3(p, p, p, b16(p + 6), b16(p + 4));
}
