/* 탐지와 조향이 같이 쓰는 함수: 원본 E2 의 함수 6개 (E2:85DD–E2:AC4D). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* E2:85DD */
void e2_85dd(void)
{
	uint16_t n1, n2;
	uint8_t *q1, *q2;
	f3_bb63();
	q1 = km(0x1406);
	n1 = 60;
	for (;;) {
		b16s(q1, 0);
		if (n1 == 1) break;
		q1 += 2;
		n1--;
	}
	q2 = km(0x138E);
	n2 = 60;
	for (;;) {
		b16s(q2, 0);
		if (n2 == 1) break;
		q2 += 2;
		n2--;
	}
	f7_abcc();
	f7_abac();
	f7_ac33(0);
	f7_ac33(1);
}

/* E2:8FB6 */
uint8_t *e2_8fb6(uint8_t a)
{
	uint8_t *q1;
	q1 = km(0xA797);
	if (a == 2) q1 = km(0xA448);
	return q1;
}

/* E2:8FCD */
void e2_8fcd(uint8_t *p)
{
	uint16_t n1, n2;
	uint8_t k;
	uint8_t *q1;
	if (!p) spas_bgnd(0x788FD4u);
	if (p) {
		n1 = 0;
		q1 = p;
		for (;;) {
			b16s(q1 + (uint16_t)(n1 * 17), 0);
			b32s(p + (uint16_t)(n1 * 17) + 2, 0);
			p[(uint16_t)(n1 * 17) + 10] &= (uint8_t)~0x01u;
			p[(uint16_t)(n1 * 17) + 10] &= (uint8_t)~0x7Eu;
			p[(uint16_t)(n1 * 17) + 10] &= (uint8_t)~0x80u;
			p[(uint16_t)(n1 * 17) + 8] = 0;
			b16s(p + (uint16_t)(n1 * 17) + 6, 0);
			p[(uint16_t)(n1 * 17) + 9] = p[(uint16_t)(n1 * 17) + 7];
			p[(uint16_t)(n1 * 17) + 14] = p[(uint16_t)(n1 * 17) + 9];
			p[(uint16_t)(n1 * 17) + 15] = p[(uint16_t)(n1 * 17) + 14];
			p[(uint16_t)(n1 * 17) + 16] = p[(uint16_t)(n1 * 17) + 15];
			p[n1 + 765] = 255;
			n1++;
			if (n1 >= 45) break;
			q1 = p;
		}
		p[811] = 0;
		p[810] = 0;
		p[812] = 0;
		p[813] = 0;
		p[816] = 0;
		p[815] = 0;
		p[817] = 0;
		p[820] = 0;
		p[819] = 0;
		b32s(p + 825, 0);
		b32s(p + 829, 0);
		b32s(p + 833, 0);
		b32s(p + 837, 0);
		p[818] = 0;
		p[814] = 0;
		b32s(p + 821, -0x7FFF7FFF);
		n2 = 0;
		k = 255;
		for (;;) {
			ksb(0xAB13 + n2, k);
			ksb(0xAAE6 + n2, kb(0xAB13 + n2));
			if ((uint16_t)(n2 + 1) >= 45) return;
			k = kb(0xAAE6 + n2);
			n2++;
		}
	}
}

/* E2:90C9 */
uint8_t e2_90c9(uint8_t a)
{
	uint8_t k;
	uint8_t *q1;
	ksb(0xA438, 0);
	k = e2_ac4d();
	if (k == 0) spas_bgnd(0x7890D9u);
	if (k != 0) {
		q1 = e2_8fb6(a);
		if (!q1) spas_bgnd(0x7890E8u);
		if (q1) {
			e2_8fcd(q1);
			e2_a027();
			ksb(0xA438, 1);
		}
	}
	return kb(0xA438);
}

/* E2:A027 */
void e2_a027(void)
{
	ksw(0xA43F, kb(0xA442) * 100);
	ksw(0xA43D, kb(0xA445) * 10);
	ksw(0xA43B, kb(0xA446) * 10);
	ksw(0xA439, kb(0xA441) * 100 / 45);
}

/* E2:AC4D */
uint8_t e2_ac4d(void)
{
	uint8_t k;
	k = 0;
	if (kb(0xA441) >= 45 && kb(0xA441) <= 180 && kb(0xA442) >= 12 && kb(0xA442) <= 180 && kw(0xA443) >= 1820 && kw(0xA443) <= 5460 && kb(0xA445) >= 30 && kb(0xA445) <= 200 && kb(0xA446) >= 10 && kb(0xA446) <= 50 && kb(0xA447) >= 5 && kb(0xA447) <= 10) k = 1;
	return k;
}
