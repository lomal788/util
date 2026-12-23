/* 탐지와 조향이 같이 쓰는 함수: 원본 E1 의 함수 4개 (E1:8F76–E1:BA76). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* E1:8F76 */
uint8_t e1_8f76(uint8_t a)
{
	uint8_t k, k2;
	k = 0;
	k2 = e1_956b();
	if (k2 == 0) spas_bgnd(0x784F83u);
	if (k2 != 0) {
		e1_ba76(a);
		k = 1;
		if (a == 1) e1_99ef(km(0xA2B1), km(0xA161), km(0xA069));
		if (a == 2) e1_99ef(km(0xA229), km(0xA099), km(0xA03B));
	}
	return k;
}

/* E1:956B */
uint8_t e1_956b(void)
{
	uint8_t k;
	k = 0;
	if (kb(0xA340) >= 30 && kb(0xA340) <= 100 && kb(0xA33A) <= 50 && kb(0xA33B) <= 50 && kb(0xA339) <= 10 && (int16_t)kw(0xA33C) >= -1000 && (int16_t)kw(0xA33C) <= 1000 && (int16_t)kw(0xA33E) >= -1000 && (int16_t)kw(0xA33E) <= 1000) k = 1;
	return k;
}

/* E1:99EF */
void e1_99ef(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p2 + k2 * 2 + 60, 3500);
		b16s(p2 + k2 * 2 + 88, 3500);
		b16s(p2 + k2 * 2 + 116, 3500);
		b16s(p2 + k2 * 2 + 144, 3500);
		b16s(p2 + k2 * 2 + 172, 0);
		b16s(p2 + k2 * 2 + 32, 3500);
		b16s(p2 + k2 * 2 + 4, 0);
		if (k < 10) {
			b16s(p + k * 2, 3500);
			b16s(p + k * 2 + 20, 3500);
			p[k + 68] = 0;
			p[k + 78] = 0;
			p[k + 89] = 0;
			b16s(p + k * 2 + 40, 0);
			b16s(p + k * 2 + 106, 0);
			p[k + 126] = 0;
		}
		if (k < 5) {
			p3[k + 6] = 0;
			p3[k + 11] = 0;
			b16s(p3 + k * 2 + 16, 0);
			b16s(p3 + k * 2 + 26, 0);
			p3[k + 36] = 0;
			p3[k + 41] = 0;
		}
		k++;
		if (k > 13) break;
		k2 = k;
	}
	b16s(p + 102, 0);
	b16s(p + 102, 0);
	p[101] = 0;
	b16s(p + 104, 0);
	b16s(p + 99, 0);
	p[88] = 0;
	b16s(p2, 0);
	p2[3] = 0;
	p2[2] = 0;
}

/* E1:BA76 */
void e1_ba76(uint8_t a)
{
	uint8_t k, k2;
	ksw(0xA3A7, 0);
	ksb(0xA395, 0);
	if (kb(0xA340) <= 50) k = kb(0xA340);
	else k = 50;
	if (k >= 30) k2 = k;
	else k2 = 30;
	ksb(0xA3EB, 0);
	ksb(0xA3EA, 0);
	ksl(0xA35C, 0);
	ksl(0xA358, 0);
	ksl(0xA354, 0);
	ksl(0xA350, 0);
	ksw(0xA398, 0);
	ksw(0xA3B9, k2 * 10);
	ksw(0xA3B7, kb(0xA339) * 100);
	ksw(0xA3B5, kb(0xA33A) * 100);
	ksb(0xAB45, 0);
	ksb(0xAB42, 0);
	ksb(0xAB41, 0);
	ksb(0xA3DD, 0);
	ksl(0xA3D5, 0);
	ksl(0xA3D1, 0);
	ksl(0xA39F, 0);
	ksl(0xA3F0, 0);
	if (a != 1) {
		ksb(0xA098, 0);
		ksl(0xA3DE, 0);
		ksb(0xA36E, 0);
		ksw(0xA36C, 0);
		ksl(0xA376, 0);
		ksl(0xA372, 0);
		ksb(0xA393, 0);
		ksw(0xA380, 0);
		ksl(0xA37C, 0);
		ksw(0xA37A, 0);
		ksl(0xA360, 0);
		ksw(0xA3EC, 0);
		ksw(0xA364, 0);
		ksw(0xA3A3, 3500);
		ksw(0xA3E6, 3500);
		ksl(0xA3B1, 0);
		ksw(0xA3A9, 0);
		ksw(0xA3AD, 0);
		ksb(0xAB43, 0);
		ksw(0xA39A, 0);
		ksb(0xA396, 0);
		ksb(0xA040, 0);
	} else {
		ksb(0xA097, a - 1);
		ksw(0xA3E4, kb(0xA097));
		ksw(0xA3E2, kw(0xA3E4));
		ksb(0xA371, kb(0xA3E3));
		ksw(0xA36F, kb(0xA3E2) << 8 | kb(0xA371));
		ksw(0xA388, kw(0xA36F));
		ksw(0xA386, kw(0xA388));
		ksw(0xA384, kw(0xA386));
		ksw(0xA382, kw(0xA384));
		ksb(0xA394, kb(0xA383));
		ksw(0xA390, kb(0xA382) << 8 | kb(0xA394));
		ksw(0xA38C, kw(0xA390));
		ksw(0xA38E, kw(0xA38C));
		ksw(0xA38A, kw(0xA38E));
		ksw(0xA368, kw(0xA38A));
		ksw(0xA366, kw(0xA368));
		ksw(0xA3EE, kw(0xA366));
		ksw(0xA36A, kw(0xA3EE));
		ksw(0xA3A5, 3500);
		ksw(0xA3E8, 3500);
		ksl(0xA3B1, 0);
		ksw(0xA3AB, 0);
		ksw(0xA3AF, 0);
		ksb(0xAB44, 0);
		ksw(0xA39C, 0);
		ksb(0xA397, 0);
		ksb(0xA06E, 0);
	}
}
