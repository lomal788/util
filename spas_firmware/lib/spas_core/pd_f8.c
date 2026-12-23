/* 주차 공간 탐지: 원본 F8 의 함수 32개 (F8:8940–F8:B8D7). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F8:8940 */
void f8_8940(void)
{
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	ksb(0x33B0, 0);
	ksb(0x33BA, 0);
	ksb(0x33B1, 0);
	ksb(0x33BB, 0);
	ksb(0x33B9, 0);
	ksb(0x33AF, 0);
	f8_89be();
	q1 = km(0x1230);
	q2 = km(0x11C4);
	k = 9;
	for (;;) {
		b16s(q1, b16(q2));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	q1[2] = q2[2];
	f7_9000();
	q3 = km(0x1243);
	q4 = km(0x11D7);
	k2 = 5;
	for (;;) {
		b16s(q3, b16(q4));
		if (k2 == 1) break;
		q3 += 2;
		q4 += 2;
		k2--;
	}
	q3[2] = q4[2];
	f9_8929();
	q5 = km(0x1252);
	q6 = km(0x11E2);
	k3 = 8;
	for (;;) {
		b16s(q5, b16(q6));
		if (k3 == 1) break;
		q5 += 2;
		q6 += 2;
		k3--;
	}
	f9_8b07();
	ksw(0x33C3, kw(0x2E80));
	ksw(0x33C1, kw(0x2E7E));
	f6_ad0c();
	ksw(0x124E, kw(0x11F2));
	ksw(0x1250, kw(0x11F4));
	f8_9e72();
	ksb(0x33BF, 0);
	ksb(0x33AE, 0);
}

/* F8:89BE */
void f8_89be(void)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		ksb(0x33B2 + k2, 0);
		k++;
		if (k >= 7) return;
		k2 = k;
	}
}

/* F8:89D3 */
uint8_t f8_89d3(uint16_t a, uint16_t b)
{
	uint8_t k;
	if (kb(0x33AE) == 0) {
		if (b <= kw(0x11BE)) {
			k = 0;
			return k;
		}
	} else if (a < kw(0x11C0)) {
		ksb(0x33AE, 0);
		k = 0;
		return k;
	}
	k = 1;
	return k;
}

/* F8:89F6 */
void f8_89f6(uint16_t a, uint16_t b)
{
	uint8_t k;
	if (a <= 1000) {
		if (kb(0x33B2) != 0) {
			k = kb(0x33B2);
		} else if (kb(0x33B5) != 0) {
			k = kb(0x33B5);
		} else {
			if (kb(0x33B7) == 0) {
				ksb(0x33AE, 0);
				return;
			}
			if (!f8_89d3(b, a)) return;
			k = kb(0x33B7);
		}
	} else {
		k = kb(0x33B8);
	}
	ksb(0x33C0, k);
	ksb(0x33BF, 1);
}

/* F8:8A30 */
void f8_8a30(uint16_t a, uint16_t b, uint8_t c, uint16_t d, uint8_t *p)
{
	int16_t n1;
	uint16_t n2;
	uint8_t k, k2, k3, k4;
	uint8_t *q1;
	if (!p) spas_bgnd(0x7E0A37u);
	if (p) {
		ksb(0x33B0, kb(0x33B0) + 1);
		k = f8_8dbc(p, d, kb(0x33B0));
		if (kb(0x33B0) >= 2) {
			ksb(0x33B0, 0);
			f8_89be();
			if (kb(0x33AE) == 0) {
				if (d < 700) k2 = 0;
				else k2 = 1;
				ksb(0x33AE, k2);
			}
			f8_8d7f(p);
			n1 = f8_8ca1();
			f8_8d37(b, p);
			ksb(0x33B2, f8_8d6a(0));
			ksb(0x33B5, f8_8d6a(1));
			if ((int16_t)b16(p + 8) >= 0) n2 = b16(p + 8);
			else n2 = -((int16_t)b16(p + 8));
			if (n2 <= kw(0x11F4)) {
				q1 = p;
				k3 = 0;
			} else {
				q1 = p;
				k3 = 1;
			}
			ksb(0x3099, k3);
			ksb(0x33B7, f8_8cac(a, c, d, n1, q1));
			if (!f8_8b80(d, kb(0x33B9))) ksb(0x33B3, 0);
			else ksb(0x33B3, kb(0x33BB));
			ksb(0x33B4, f8_8d1b(a, d, n1));
			f8_89f6(d, n1);
			if (kb(0x33BF) == 0) {
				ksb(0x33C0, 0);
				ksb(0x33B6, 0);
			} else {
				ksb(0x33C0, f8_8c35(k, kb(0x33C0)));
				ksb(0x33B6, kb(0x33C0));
				if (kb(0x33B6) == 0) ksb(0x33BF, 0);
				if (kb(0x3475) == 0) ksb(0x33BF, 0);
				if (kb(0x11C2) * 10 < kw(0x33BC) && n1 < kb(0x11C3) && n1 != 0) ksb(0x33BF, 0);
			}
			if (c == 0) k4 = 1;
			else k4 = 255;
			ksb(0x33B8, k4);
			ksb(0x33BB, f8_8e38(kb(0x33BB), kb(0x33B2), d, c));
			ksb(0x33BB, f8_8ba7(km(0x33B2), 7));
		}
	}
}

/* F8:8B80 */
uint8_t f8_8b80(uint16_t a, uint8_t b)
{
	uint8_t k;
	k = 0;
	if ((b == 1 && kw(0x11B8) < a) || (b == 2 && kw(0x11BA) < a)) k = 1;
	return k;
}

/* F8:8BA7 */
uint8_t f8_8ba7(uint8_t *p, uint8_t a)
{
	uint8_t k, k2, k3, k4;
	k = 0;
	if (!p) spas_bgnd(0x7E0BB0u);
	if (p) {
		k2 = 0;
		while (k2 < a) {
			if (p[k2] != 0 && (*geo_rom(0x7B67 + k2) != 0 || *geo_rom(0x7B6E + k2) == 1)) {
				k = p[k2];
				break;
			}
			k2++;
		}
		if (*geo_rom(0x7B6E + k2) != 0) ksb(0x33B9, *geo_rom(0x7B6E + k2));
		k3 = 0;
		for (;;) {
			if (a <= k3) return k;
			k4 = a - k3 - 1;
			if (*geo_rom(0x7B60 + k4) != 0) {
				if (k4 == 4 && kb(0x33BF) != 0 && kb(0x3096) == 0) f8_8e6f(kb(0x33C0));
				if (k4 != 4) f8_8e6f(p[k4]);
			}
			k3++;
		}
	}
	return k;
}

/* F8:8C35 */
uint8_t f8_8c35(uint8_t a, int8_t b)
{
	int8_t k;
	if (a != 1) {
		if (a != 2) k = 0;
		else k = b;
	} else {
		k = -b;
	}
	return k;
}

/* F8:8C86 */
uint8_t f8_8c86(void)
{
	return kb(0x347C);
}

/* F8:8C8A */
uint8_t f8_8c8a(void)
{
	return (int16_t)kw(0x3477) / 50;
}

/* F8:8CA1 */
uint16_t f8_8ca1(void)
{
	if (kb(0x2F05) == 0) return kb(0x2F05);
	return kw(0x2F01);
}

/* F8:8CAC */
uint8_t f8_8cac(uint16_t a, uint8_t b, uint16_t c, uint16_t d, uint8_t *p)
{
	uint8_t k, k2;
	k = 0;
	if (!p) spas_bgnd(0x7E0CB4u);
	if (p) {
		ksw(0x30AB, b16(p + 4));
		ksw(0x30A9, b16(p + 6));
		ksw(0x30A7, b16(p));
		ksw(0x30A5, b16(p + 2));
		ksw(0x30A3, a);
		if (b == 0) k2 = 1;
		else k2 = 255;
		ksb(0x30A2, k2);
		ksw(0x30A0, c);
		ksw(0x309D, d);
		ksb(0x309C, kb(0x2F05));
		ksb(0x309B, f8_8c8a() * 5);
		ksb(0x309A, f8_8c86());
		ksb(0x3098, kb(0x33BE));
		f7_96be();
		if (kb(0x3096) != 0) k = kb(0x3097);
	}
	return k;
}

/* F8:8D1B */
uint8_t f8_8d1b(uint16_t a, uint16_t b, uint16_t c)
{
	if (kw(0x11BA) < b) f9_8b07();
	return f9_8b2a(c, a, b);
}

/* F8:8D37 */
void f8_8d37(uint16_t a, uint8_t *p)
{
	if (!p) spas_bgnd(0x7E0D3Fu);
	if (p) f9_8a37(a, 0, b16(p + 8), b16(p + 4), b16(p + 6));
}

/* F8:8D6A */
uint8_t f8_8d6a(uint8_t a)
{
	uint8_t k;
	if (kb(0x353F + a) == 0) k = kb(0x353F + a);
	else k = kb(0x3541 + a);
	return k;
}

/* F8:8D7F */
void f8_8d7f(uint8_t *p)
{
	if (!p) spas_bgnd(0x7E0D87u);
	if (p) {
		ksw(0x2F0C, b16(p));
		ksw(0x2F0A, b16(p + 2));
		ksw(0x2F08, b16(p + 4));
		ksw(0x2F06, b16(p + 6));
		ksb(0x33B1, f6_b5f2(b16(p + 8)));
	}
}

/* F8:8DBC */
uint8_t f8_8dbc(uint8_t *p, uint16_t a, uint8_t b)
{
	uint8_t k, k2, k3;
	k = 0;
	if (!p) spas_bgnd(0x7E0DC4u);
	if (p) {
		ksw(0x3487, b16(p));
		ksw(0x3485, b16(p + 2));
		ksw(0x3483, b16(p + 4));
		ksw(0x3481, b16(p + 6));
		ksw(0x347F, (int16_t)((int16_t)b16(p + 8) * 20) / 3);
		ksw(0x347D, a);
		f8_9f19();
		k2 = f8_8e77(kb(0x3476), km(0x33AF));
		if (kb(0x3475) != 0) {
			if (k2 != 1) k3 = 2;
			else k3 = 1;
			k = k3;
		}
		if (b != 1) {
			if (k == 0 || k == 2) k = kb(0x33BA);
			ksb(0x33BA, 0);
		} else {
			ksb(0x33BA, k);
		}
	}
	return k;
}

/* F8:8E38 */
uint8_t f8_8e38(uint8_t a, uint8_t b, uint16_t c, uint8_t d)
{
	uint8_t k, k2;
	k = a;
	if (k == 0) {
		if (b != 0) {
			k = b;
			ksb(0x33B9, 2);
		}
		if (k == 0 && kw(0x11B6) < c) {
			if (d == 0) k2 = 1;
			else k2 = 255;
			k = k2;
			ksb(0x33B9, 1);
		}
		f8_8e6f(k);
	}
	return k;
}

/* F8:8E6F */
void f8_8e6f(uint8_t a)
{
	if (a != 0) f7_9192(a);
}

/* F8:8E77 */
uint8_t f8_8e77(uint8_t a, uint8_t *p)
{
	uint8_t k;
	k = 0;
	if (!p) spas_bgnd(0x7E0E7Fu);
	if (p) {
		if (a != 0 && p[0] == 0) k = 1;
		if (a == 0 && p[0] != 0) k = 255;
		p[0] = a;
	}
	return k;
}

/* F8:99A7 */
void f8_99a7(uint8_t *p)
{
	int8_t k2;
	uint8_t k;
	k = 0;
	if (kw(0x3487) != kw(0x3445)) {
		p[0]++;
		k = 1;
	}
	ksw(0x3445, kw(0x3487));
	if (kw(0x3485) != kw(0x3443)) {
		p[0]++;
		k |= 2;
	}
	ksw(0x3443, kw(0x3485));
	if (kw(0x3483) != kw(0x3441)) {
		p[0]++;
		k |= 4;
	}
	ksw(0x3441, kw(0x3483));
	if (kw(0x3481) != kw(0x343F)) {
		p[0]++;
		k |= 8;
	}
	ksw(0x343F, kw(0x3481));
	if ((int8_t)p[0] + 1 > 0) {
		k2 = kb(0x344A);
		ksb(0x3467 + (int8_t)kb(0x344A), k);
		ksb(0x3459 + k2, k);
	}
	ksb(0x344B + (int8_t)kb(0x344A), p[0]);
}

/* F8:9A28 */
void f8_9a28(void)
{
	uint8_t k;
	if ((int8_t)kb(0x347C) >= 0) {
		if ((int8_t)kb(0x347C) > 5) {
			ksb(0x347C, 0);
			ksb(0x343D, 0);
			ksb(0x3449, kb(0x344A) - 1);
			if ((int8_t)kb(0x3449) < 0) ksb(0x3449, kb(0x3449) + 14);
		}
	} else {
		ksb(0x347C, 0);
	}
	ksb(0x3448, kb(0x344A) + kb(0x343E) - 4);
	if ((int8_t)kb(0x3448) >= 0) {
		if ((int8_t)kb(0x3448) <= 13) return;
		k = kb(0x3448) - 14;
	} else {
		k = kb(0x3448) + 14;
	}
	ksb(0x3448, k);
}

/* F8:9A68 */
void f8_9a68(void)
{
	int8_t k2, k3, k6, k8, k10, k11, k13;
	uint16_t n1, n2, n3;
	uint8_t k, k4, k5, k7, k9, k12;
	if (kb(0x343D) != 0 && kb(0x3467 + (int8_t)kb(0x344A)) < 15) {
		ksb(0x3435, kb(0x3467 + (int8_t)kb(0x344A)) & kb(0x343D));
		if (kb(0x3435) == 0) {
			ksb(0x3447, kb(0x3447) + 1);
		} else {
			ksb(0x3467 + (int8_t)kb(0x344A), (uint8_t)(kb(0x3467 + (int8_t)kb(0x344A)) - kb(0x3435)) & 0xF);
			ksb(0x347C, kb(0x347C) + 1);
			ksw(0x347A, kw(0x347A) - 100);
			ksb(0x3447, 0);
		}
		ksb(0x343D, 0);
	}
	if (kb(0x3467 + (int8_t)kb(0x344A)) >= 15 || kb(0x3467 + (int8_t)kb(0x3448)) != kb(0x3467 + (int8_t)kb(0x344A))) n1 = kw(0x347A) - 20;
	else n1 = kw(0x347A) + 100;
	ksw(0x347A, n1);
	ksb(0x3437, 1);
	k = 0;
	k2 = 0;
	k3 = kb(0x344A);
	k4 = 1;
	k5 = 0;
	while (k2 < 4) {
		if (kb(0x3459 + k3) == 15) k4 = 0;
		if (kb(0x3459 + k3) & k || kb(0x3459 + k3) == 15) k5++;
		k = kb(0x3459 + k3) | k;
		k2 = kb(0x344B + k3) + k2 + 1;
		k6 = k3;
		k3 = k6 - 1;
		if (k6 < 1) k3 += 14;
	}
	if (k4 != 0) {
		if (k5 != 0 || k != 15) {
			ksw(0x3439, kw(0x343B));
			n2 = kw(0x343B);
			ksw(0x343B, kw(0x3439) - 100);
			if ((int16_t)kw(0x343B) >= 0) {
				n3 = n2;
			} else if (kb(0x3430) != 0) {
				n3 = n2;
			} else {
				ksw(0x3477, kw(0x3477) - 50);
				ksw(0x343B, 0);
				n3 = n2;
			}
			if (n3 == 0 || k5 != 1) {
				if ((kw(0x3439) == 0 && kb(0x3479) != 1) || k5 != 1) {
					ksb(0x3437, 0);
					ksb(0x3479, 0);
					goto L1;
				}
				k7 = 2;
			} else {
				k7 = 1;
			}
			ksb(0x3479, k7);
		} else {
			ksw(0x3439, kw(0x343B));
			ksw(0x343B, 100);
			ksw(0x3477, kw(0x3477) + 100);
			ksb(0x3430, 0);
		}
	} else {
		if (kb(0x3430) != 0) ksw(0x3477, kw(0x3477) - 50);
		ksb(0x3430, 1);
	}
L1:;
	if (kb(0x3467 + (int8_t)kb(0x344A)) < 15 && kb(0x3467 + (int8_t)kb(0x344A)) != 0) {
		k8 = kb(0x3449);
		ksb(0x3433, kb(0x3467 + (int8_t)kb(0x3449)) ^ kb(0x3467 + (int8_t)kb(0x344A)));
		if ((int8_t)((int8_t)kb(0x3449) - 1) >= 0) k9 = kb(0x3449) - 1;
		else k9 = kb(0x3449) + 13;
		k10 = k9;
		ksb(0x3432, kb(0x3467 + k10) ^ kb(0x3467 + (int8_t)kb(0x344A)));
		ksb(0x3435, kb(0x3467 + (int8_t)kb(0x3449)) & kb(0x3467 + (int8_t)kb(0x344A)));
		if ((int8_t)((int8_t)kb(0x344A) - 1) >= 0) k11 = kb(0x344A) - 1;
		else k11 = kb(0x344A) + 13;
		ksb(0x3431, kb(0x3467 + k11) ^ kb(0x3467 + (int8_t)kb(0x344A)));
		if ((int8_t)kb(0x347C) > 0 && kb(0x3434) == kb(0x3435)) {
			if (kb(0x3436) == 0) {
				ksb(0x3436, 1);
			} else {
				ksb(0x347C, 0);
				ksw(0x3477, 0);
			}
		}
		if (kb(0x347C) == 0) ksb(0x3436, 0);
		if (kb(0x3433) != 0) {
			if (kb(0x3467 + (int8_t)kb(0x3449)) < 15 && (kb(0x3433) == 1 || kb(0x3433) == 2 || kb(0x3433) == 4 || kb(0x3433) == 8)) {
				k12 = (uint8_t)(kb(0x3467 + (int8_t)kb(0x344A)) - kb(0x3435)) & 0xF;
				if (kb(0x3467 + (int8_t)kb(0x3449)) == kb(0x3435)) {
					ksb(0x3467 + (int8_t)kb(0x344A), (uint8_t)(kb(0x3467 + (int8_t)kb(0x344A)) - kb(0x3435)) & 0xF);
					ksb(0x347C, kb(0x347C) + 1);
					ksb(0x3447, 0);
					k13 = kb(0x3449);
					ksb(0x3449, k13 - 1);
					if (k13 < 1) ksb(0x3449, kb(0x3449) + 14);
				}
				if (kb(0x3467 + (int8_t)kb(0x344A)) != kb(0x3435)) {
					if (!(kb(0x3467 + k10) & k12)) {
						ksb(0x343D, (uint8_t)(kb(0x3467 + k8) - kb(0x3435)) & 0xF);
						goto L2;
					}
					ksb(0x3467 + k10, (uint8_t)(kb(0x3467 + k10) - k12) & 0xF);
					ksb(0x347C, kb(0x347C) + 1);
					ksb(0x3447, 0);
					ksb(0x3449, kb(0x3449) - 1);
					goto L2;
				}
				ksb(0x3467 + (int8_t)kb(0x3449), (uint8_t)(kb(0x3467 + (int8_t)kb(0x3449)) - kb(0x3435)) & 0xF);
				ksb(0x347C, kb(0x347C) + 1);
				ksb(0x3447, 0);
				ksb(0x3449, kb(0x3449) - 1);
				goto L2;
			}
			if ((int8_t)kb(0x347C) <= 0 || kb(0x3432) != 0) {
				ksb(0x3447, kb(0x3447) + 1);
				goto L2;
			}
		}
		ksb(0x347C, kb(0x347C) + 1);
		ksb(0x3447, 0);
		ksb(0x3449, kb(0x3449) - 2);
L2:;
		if (kb(0x3447) > 2) {
			if ((int8_t)kb(0x347C) > 1) ksw(0x3477, 0);
			ksb(0x347C, 0);
			ksb(0x343D, 0);
			ksb(0x3447, 0);
			ksb(0x3449, kb(0x344A) - 1);
		}
	}
}

/* F8:9D9F */
void f8_9d9f(void)
{
	int8_t k;
	uint16_t n1, n2, n3;
	uint8_t k2;
	if ((int8_t)kb(0x347A) >= 0) {
		if ((int16_t)kw(0x347A) > 500) ksw(0x347A, 500);
	} else {
		ksw(0x347A, 0);
	}
	if ((int8_t)kb(0x3477) >= 0) {
		if ((int16_t)kw(0x3477) > 500) ksw(0x3477, 500);
	} else {
		ksw(0x3477, 0);
	}
	if (kb(0x124E) * 10 < (int16_t)kw(0x3477) || ((int8_t)kb(0x347C) > 2 && kb(0x124F) * 10 < (int16_t)kw(0x3477))) ksb(0x3475, 1);
	else ksb(0x3475, 0);
	ksw(0x3439, kw(0x3477));
	ksb(0x3438, kb(0x347C));
	n1 = (uint16_t)(kw(0x1250) * 20) / 3;
	if ((int16_t)kw(0x347F) >= 0) {
		n3 = kw(0x347F);
	} else {
		if (kw(0x347F) == 0x8000) {
			n2 = 0x7FFF;
			goto L1;
		}
		n3 = -((int16_t)kw(0x347F));
	}
	n2 = n3;
L1:;
	if (n1 <= n2) ksb(0x3475, 0);
	if ((int8_t)kb(0x347C) < 4 || kb(0x3475) == 0) ksb(0x3476, 0);
	else ksb(0x3476, 1);
	k = kb(0x3449);
	ksb(0x3449, k + 1);
	if (k + 1 >= 0) {
		if ((int8_t)kb(0x3449) <= 13) goto L2;
		k2 = kb(0x3449) - 14;
	} else {
		k2 = kb(0x3449) + 14;
	}
	ksb(0x3449, k2);
L2:;
	ksb(0x344A, kb(0x344A) + 1);
	if ((int8_t)kb(0x344A) > 13) ksb(0x344A, kb(0x344A) - 14);
	ksb(0x3434, kb(0x3435));
}

/* F8:9E72 */
void f8_9e72(void)
{
	uint16_t n1, n2, n3;
	uint8_t *q1, *q2, *q3;
	ksl(0x3485, 0);
	ksl(0x3481, 0);
	ksw(0x347F, 0);
	ksl(0x3443, 0);
	ksl(0x343F, 0);
	ksb(0x343D, 0);
	ksb(0x3436, 0);
	ksb(0x347C, 0);
	ksw(0x347A, 0);
	ksb(0x3479, 0);
	ksw(0x3477, 0);
	ksb(0x3476, 0);
	ksb(0x3475, 0);
	q1 = km(0x3467);
	n1 = 7;
	for (;;) {
		b16s(q1, 3855);
		if (n1 == 1) break;
		q1 += 2;
		n1--;
	}
	q2 = km(0x3459);
	n2 = 7;
	for (;;) {
		b16s(q2, 3855);
		if (n2 == 1) break;
		q2 += 2;
		n2--;
	}
	q3 = km(0x344B);
	n3 = 7;
	for (;;) {
		b16s(q3, 0);
		if (n3 == 1) break;
		q3 += 2;
		n3--;
	}
	ksb(0x344A, 0);
	ksb(0x3449, 13);
	ksb(0x3448, 10);
	ksb(0x3447, 0);
	ksb(0x343E, 255);
	ksl(0x3439, 100);
	ksb(0x3438, 0);
	ksb(0x3437, 0);
	ksb(0x3435, 0);
	ksb(0x3434, 0);
	ksb(0x3433, 0);
	ksb(0x3432, 0);
	ksb(0x3431, 0);
	ksb(0x3430, 0);
}

/* F8:9F19 */
void f8_9f19(void)
{
	ksb(0x343E, 255);
	f8_99a7(km(0x343E));
	if ((int8_t)kb(0x343E) + 1 > 0) {
		f8_9a28();
		f8_9a68();
		f8_9d9f();
	}
}

/* F8:B80C */
uint16_t f8_b80c(void)
{
	uint8_t f[6];
	f3_a2b3(f);
	return b16(f);
}

/* F8:B819 */
uint16_t f8_b819(void)
{
	uint8_t f[6];
	f3_a2b3(f);
	return b16(f + 2);
}

/* F8:B8BA */
void f8_b8ba(void)
{
	ksb(0xBB64, 1);
}

/* F8:B8C1 */
void f8_b8c1(void)
{
	ksb(0xBB64, 0);
}

/* F8:B8C7 */
void f8_b8c7(uint8_t *p)
{
	if (kb(0xBB61) == 1) f3_9d80(p);
}

/* F8:B8D7 */
uint8_t f8_b8d7(uint8_t *p, uint8_t *p2, uint16_t a)
{
	uint8_t k;
	k = 0;
	if (kb(0xBB61) == 1) k = f3_9f5b(p, p2, a);
	return k;
}
