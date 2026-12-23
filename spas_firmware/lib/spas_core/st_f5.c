/* 조향 경로와 조향각: 원본 F5 의 함수 35개 (F5:8F3B–F5:A61D). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F5:8F3B */
void f5_8f3b(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b)
{
	uint8_t k, k2;
	p[0] = a;
	if (b != 1) {
		if (a == 0) {
			k = 1;
			goto L1;
		}
		p2[0] = 2;
		k2 = a - 1;
	} else {
		if ((uint16_t)(kb(0x2C29) - 1) == a) {
			k = 3;
			goto L1;
		}
		p2[0] = 2;
		k2 = a + 1;
	}
	p[0] = k2;
	return;
L1:;
	p2[0] = k;
}

/* F5:8F82 */
uint16_t f5_8f82(uint8_t a, uint16_t b, uint16_t c)
{
	uint16_t n1, n2, n3, n4, n5;
	if (kb(0x2C14) != 1) {
		if (kb(0x2C21) != 1 || kb(0x2C1D) == 0) {
			n4 = f5_8fe2(c);
			ksw(0x2C1E, n4);
			n3 = n4;
		} else {
			n3 = kw(0x2C1E);
		}
		if ((int8_t)kb(0x2C28) <= 0) n5 = f5_91e2(a, b, n3);
		else n5 = f5_905b(a, b, n3);
		n2 = n5;
	} else {
		n1 = kw(0x2C45 + a * 31);
		ksw(0x2C17, n1);
		n2 = n1;
	}
	ksw(0x2C1B, n2);
	return f5_981b(n2);
}

/* F5:8FE2 */
uint16_t f5_8fe2(uint16_t a)
{
	int16_t n1, n3;
	uint16_t n2, n4;
	n1 = f9_9aaf(a);
	if ((int16_t)kw(0x1190) < n1) {
		if ((int16_t)kw(0x1192) <= n1) {
			n4 = kw(0x118E);
			return n4;
		}
		n3 = div32((int16_t)(n1 - (int16_t)kw(0x1190)) * 0x4000, (int16_t)((int16_t)kw(0x1192) - (int16_t)kw(0x1190)));
		n2 = f9_9c46(add32((int16_t)(0x4000 - n3) * (int16_t)kw(0x118C), n3 * (int16_t)kw(0x118E)), 14);
	} else {
		n2 = kw(0x118C);
	}
	n4 = n2;
	return n4;
}

/* F5:905B */
uint16_t f5_905b(uint8_t a, int16_t b, int16_t c)
{
	int16_t n6;
	uint16_t n1, n2, n3, n4, n5, n7, n8, n9;
	uint8_t *q1, *q2;
	q1 = km(0x2C2A + a * 31);
	if (kb(0x2BF9) != 2) {
		if (kb(0x2BF9) == 1) {
			ksb(0x2C1D, 0);
			n6 = f9_9aaf(b);
			if ((int16_t)kw(0x1198) <= n6) {
				ksw(0x2C15, 0);
				n9 = 0;
			} else {
				ksw(0x2C15, kw(0x2C17));
				n7 = div32(n6 * 0x7FFF, (int16_t)kw(0x1198));
				n8 = f9_9ad3(0x7FFF - n7, b16(q1 + 27), 15);
				n9 = f9_9ad3(n7, kw(0x2C17), 15) + n8;
			}
			n1 = n9;
			q2 = q1;
			goto L2;
		}
		ksb(0x2C1D, 0);
		ksw(0x2C15, 0);
		n1 = 0;
		if ((uint16_t)(kb(0x2C29) - 1) == a) {
			n2 = 0;
			goto L1;
		}
	} else {
		ksw(0x2C15, b16(q1 + 27));
		if ((int16_t)((int16_t)b16(q1 + 29) - c) <= b) {
			ksb(0x2C1D, 1);
			if ((uint16_t)(kb(0x2C29) - 1) != a) n3 = kw(0x2C64 + a * 31);
			else n3 = 0;
			n2 = n3;
			n4 = div32((int16_t)(b - (int16_t)b16(q1 + 29) + c) * 0x7FFF, c);
			n5 = f9_9ad3(0x7FFF - n4, b16(q1 + 27), 15);
			n1 = f9_9ad3(n4, n3, 15) + n5;
			goto L1;
		}
		ksb(0x2C1D, 0);
		n1 = b16(q1 + 27);
		if ((uint16_t)(kb(0x2C29) - 1) == a) {
			n2 = 0;
			goto L1;
		}
	}
	q2 = km(0x2C49 + a * 31);
L2:;
	n2 = b16(q2 + 27);
L1:;
	ksw(0x2C10, f9_9cd0(kw(0x2C15), kw(0x1196)));
	ksw(0x2C12, f9_9cd0(n2, kw(0x1196)));
	return n1;
}

/* F5:91E2 */
uint16_t f5_91e2(uint8_t a, int16_t b, int16_t c)
{
	int16_t n6;
	uint16_t n1, n2, n3, n4, n5, n7, n8, n9;
	uint8_t *q1, *q2;
	q1 = km(0x2C2A + a * 31);
	if (kb(0x2BF9) != 2) {
		if (kb(0x2BF9) == 3) {
			ksb(0x2C1D, 0);
			n6 = f9_9aaf(b - b16(q1 + 29));
			if ((int16_t)kw(0x1198) <= n6) {
				ksw(0x2C15, 0);
				n9 = 0;
			} else {
				ksw(0x2C15, kw(0x2C17));
				n7 = div32(n6 * 0x7FFF, (int16_t)kw(0x1198));
				n8 = f9_9ad3(0x7FFF - n7, b16(q1 + 27), 15);
				n9 = f9_9ad3(n7, kw(0x2C17), 15) + n8;
			}
			n5 = n9;
			q2 = q1;
			goto L2;
		}
		ksb(0x2C1D, 0);
		ksw(0x2C15, 0);
		n5 = 0;
		if (a == 0) goto L1;
	} else {
		ksw(0x2C15, b16(q1 + 27));
		if (b < c) {
			ksb(0x2C1D, 1);
			if (a != 0) n1 = kw(0x2C26 + a * 31);
			else n1 = a;
			n2 = n1;
			n3 = div32(b * 0x7FFF, c);
			n4 = f9_9ad3(0x7FFF - n3, n1, 15);
			n5 = f9_9ad3(n3, b16(q1 + 27), 15) + n4;
			goto L3;
		}
		ksb(0x2C1D, 0);
		n5 = b16(q1 + 27);
		if (a == 0) goto L1;
	}
	q2 = km(0x2C0B + a * 31);
L2:;
	n2 = b16(q2 + 27);
	goto L3;
L1:;
	n2 = 0;
L3:;
	ksw(0x2C10, f9_9cd0(kw(0x2C15), kw(0x1196)));
	ksw(0x2C12, f9_9cd0(n2, kw(0x1196)));
	return n5;
}

/* F5:933A */
uint8_t f5_933a(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint8_t k, k2;
	if (p3[0] == 1) {
		k2 = f5_9387(p, p2, p3, p4);
	} else {
		if (p3[0] != 2) {
			b32s(p, 0);
			b16s(p + 4, 0);
			b32s(p2, 0);
			b16s(p2 + 4, 0);
			k = 3;
			return k;
		}
		k2 = f5_9455(p, p2, p3, p4);
	}
	k = k2;
	return k;
}

/* F5:9387 */
uint8_t f5_9387(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	int16_t n4;
	uint16_t n1, n2, n3, n5, n6, n7;
	uint8_t k;
	n1 = b16(p4) - b16(p3 + 1);
	n2 = b16(p4 + 2) - b16(p3 + 3);
	n3 = f9_9ad3(b16(p3 + 9), n2, 14);
	n4 = f9_9ad3(b16(p3 + 7), n1, 14) + n3;
	b16s(p + 2, n4);
	n5 = f9_9ad3(b16(p3 + 7), n4, 14);
	b16s(p2, n5 + b16(p3 + 1));
	n6 = f9_9ad3(b16(p3 + 9), n4, 14);
	b16s(p2 + 2, n6 + b16(p3 + 3));
	b16s(p2 + 4, b16(p3 + 5));
	n7 = f9_9ad3(b16(p3 + 7), n2, 14);
	b16s(p, n7 - f9_9ad3(b16(p3 + 9), n1, 14));
	b16s(p + 4, b16(p4 + 6) - b16(p2 + 4));
	if (n4 >= 0) {
		if (n4 <= (int16_t)b16(p3 + 29)) k = 1;
		else k = 2;
	} else {
		k = 0;
	}
	return k;
}

/* F5:9455 */
uint8_t f5_9455(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	int16_t n15;
	uint16_t n1, n2, n3, n4, n5, n6, n7, n8, n9, n10, n11, n12, n13, n14;
	uint8_t k, k2;
	n1 = (int8_t)f9_9aca(p3[27]);
	n2 = f7_a525(b16(p4 + 2) - b16(p3 + 23), b16(p4) - b16(p3 + 21));
	if ((int16_t)n1 <= 0) k = (uint16_t)(n2 + 0xC000) >> 8;
	else k = (uint16_t)(n2 + 0x4000) >> 8;
	n3 = k << 8 | (uint8_t)n2;
	b16s(p2 + 4, n3);
	n4 = f9_9c8c(n3 - b16(p3 + 5));
	b16s(p + 2, (int16_t)b16(p3 + 25) * (int16_t)n4 / 0x28BE);
	n5 = f7_a3d1(n3);
	n6 = f7_a398(n3);
	b16s(p2 + 6, n5);
	b16s(p2 + 8, n6);
	n7 = n5 - b16(p3 + 7);
	n8 = f9_9ad3(b16(p3 + 25), n6 - b16(p3 + 9), 14);
	n9 = n8 + b16(p3 + 1);
	n10 = f9_9ad3(b16(p3 + 25), n7, 14);
	n11 = b16(p3 + 3) - n10;
	b16s(p2, n9);
	b16s(p2 + 2, n11);
	n12 = b16(p4) - n9;
	n13 = f9_9ad3(n5, b16(p4 + 2) - n11, 14);
	b16s(p, n13 - f9_9ad3(n6, n12, 14));
	b16s(p + 4, b16(p4 + 6) - n3);
	n14 = f9_9c8c(b16(p3 + 15) - b16(p3 + 5));
	if ((int16_t)((int16_t)n1 * (int16_t)n4) >> 8 >= 0) {
		n15 = f9_9aaf(n4);
		if (n15 <= (int16_t)f9_9aaf(n14)) k2 = 1;
		else k2 = 2;
	} else {
		k2 = 0;
	}
	return k2;
}

/* F5:95AC */
uint8_t f5_95ac(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	uint8_t f[1];
	uint16_t n1;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	f[0] = kb(0x2BF8);
	k = f[0];
	ksb(0x2BF9, 2);
	k2 = 1;
	k3 = 0;
	k4 = 1;
	while (kb(0x2BF9) == 2 && k3 == 0) {
		k5 = f5_933a(p, p2, p4 + f[0] * 31 + 2, p5);
		if (k2 == 1) {
			k4 = k5;
			k2 = 0;
		}
		if (k5 != 3) {
			if (k5 == 1 || k5 != k4) {
				k3 = 1;
			} else {
				if (k5 != 2) k6 = 255;
				else k6 = 1;
				f5_8f3b(f, km(0x2BF9), k, k6);
			}
		} else {
			spas_bgnd(0x7D55F7u);
		}
		k = f[0];
	}
	if (kb(0x2BF9) == 1) f5_96ab(p, p2, p4 + 2, p5);
	if (kb(0x2BF9) == 3) f5_975e(p, p2, p4 + p4[1] * 31 - 29, p5);
	b16s(p3, b16(p + 2));
	n1 = 0;
	k7 = 0;
	for (;;) {
		if (f[0] <= k7) {
			b16s(p + 2, b16(p + 2) + n1);
			return f[0];
		}
		n1 += b16(p4 + k7 * 31 + 31);
		k7++;
	}
}

/* F5:96AB */
void f5_96ab(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint16_t n1, n2, n3, n4, n5, n6, n7;
	n1 = b16(p4) - b16(p3 + 1);
	n2 = b16(p4 + 2) - b16(p3 + 3);
	n3 = f9_9ad3(b16(p3 + 9), n2, 14);
	n4 = f9_9ad3(b16(p3 + 7), n1, 14) + n3;
	b16s(p + 2, n4);
	n5 = f9_9ad3(b16(p3 + 7), n4, 14);
	b16s(p2, n5 + b16(p3 + 1));
	n6 = f9_9ad3(b16(p3 + 9), n4, 14);
	b16s(p2 + 2, n6 + b16(p3 + 3));
	b16s(p2 + 4, b16(p3 + 5));
	n7 = f9_9ad3(b16(p3 + 7), n2, 14);
	b16s(p, n7 - f9_9ad3(b16(p3 + 9), n1, 14));
	b16s(p + 4, b16(p4 + 6) - b16(p2 + 4));
}

/* F5:975E */
void f5_975e(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint16_t n1, n2, n3, n4, n5, n6, n7;
	n1 = b16(p4) - b16(p3 + 11);
	n2 = b16(p4 + 2) - b16(p3 + 13);
	n3 = f9_9ad3(b16(p3 + 19), n2, 14);
	n4 = f9_9ad3(b16(p3 + 17), n1, 14) + n3;
	b16s(p + 2, b16(p3 + 29) + n4);
	n5 = f9_9ad3(b16(p3 + 17), n4, 14);
	b16s(p2, n5 + b16(p3 + 11));
	n6 = f9_9ad3(b16(p3 + 19), n4, 14);
	b16s(p2 + 2, n6 + b16(p3 + 13));
	b16s(p2 + 4, b16(p3 + 15));
	n7 = f9_9ad3(b16(p3 + 17), n2, 14);
	b16s(p, n7 - f9_9ad3(b16(p3 + 19), n1, 14));
	b16s(p + 4, b16(p4 + 6) - b16(p2 + 4));
}

/* F5:981B */
uint16_t f5_981b(int16_t a)
{
	int16_t n1, n2, n3;
	if (a <= (int16_t)kw(0x2C19)) {
		if ((int16_t)kw(0x2C19) <= a) {
			n3 = a;
			ksw(0x2C19, n3);
			return n3;
		}
		n2 = kw(0x2C19) - kw(0x1194);
		if (a <= n2) {
			n3 = n2;
			ksw(0x2C19, n3);
			return n3;
		}
	} else {
		n1 = kw(0x2C19) + kw(0x1194);
		if (n1 <= a) {
			n3 = n1;
			ksw(0x2C19, n3);
			return n3;
		}
	}
	n3 = a;
	ksw(0x2C19, n3);
	return n3;
}

/* F5:9852 */
void f5_9852(void)
{
	f5_9857();
}

/* F5:9857 */
void f5_9857(void)
{
	ksl(0x2BF8, 0);
	ksl(0x2BFC, 0);
	ksl(0x2C00, 0);
	ksl(0x2C04, 0x4000);
	ksl(0x2C08, 0);
	ksl(0x2C0C, 0);
	ksb(0x2C14, 0);
	ksw(0x2C15, 0);
	ksl(0x2C10, 0);
	ksl(0x2C17, 0);
	ksw(0x2C1B, 0);
	ksb(0x2C1D, 0);
	ksw(0x2C1E, 0);
	ksb(0x2C20, 1);
	ksb(0x2C29, 0);
	ksl(0x2C22, 0);
	ksw(0x2C26, 0);
	ksb(0x2C21, 0);
}

/* F5:98B8 */
void f5_98b8(uint8_t *p)
{
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2;
	ksb(0x2C1D, 0);
	k = p[1];
	ksb(0x2C29, k);
	ksb(0x2C28, p[0]);
	k2 = 0;
	while (k2 < k) {
		q1 = p + k2 * 31 + 2;
		q2 = km(0x2C2A + k2 * 31);
		k3 = 15;
		for (;;) {
			b16s(q2, b16(q1));
			if (k3 == 1) break;
			q1 += 2;
			q2 += 2;
			k3--;
		}
		q2[2] = q1[2];
		k2++;
	}
	if (p[0] != 1) {
		ksb(0x2BF8, k - 1);
		k4 = 3;
	} else {
		ksb(0x2BF8, 0);
		k4 = 1;
	}
	ksb(0x2BF9, k4);
}

/* F5:9917 */
void f5_9917(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x118C);
	q2 = p;
	k = 7;
	for (;;) {
		b16s(q1, b16(q2));
		if (k == 1) {
			q1[2] = q2[2];
			return;
		}
		q1 += 2;
		q2 += 2;
		k--;
	}
}

/* F5:993D */
void f5_993d(uint8_t *p)
{
	uint8_t f[8];
	uint16_t n1, n2, n3, n4;
	uint8_t k;
	b16s(f + 6, b16(p + 1));
	n1 = b16(p + 3);
	if (p[0] == 1) {
		ksb(0x2C14, p[5]);
		if (kb(0x2C14) != 1) {
			if (kb(0x2BF9) != 0) {
				if (kb(0x119A) == 1 && p[8] == 1 && ((kb(0x2C28) == 1 && kb(0x2BF9) == 1) || (kb(0x2C28) == 255 && kb(0x2BF9) == 3))) ksb(0x2C14, 1);
				k = f5_95ac(km(0x2BFA), km(0x2C00), f, km(0x2C28), km(b16(f + 6)));
				n3 = f5_8f82(k, b16(f), n1);
				ksw(0x2C0A, n3);
				ksw(0x2C22, n3);
				n4 = f9_9cd0(n3, kw(0x1196));
				ksw(0x2C0C, n4);
				ksw(0x2C0E, f9_9b36(f9_9c8c(n4 - kw(0x2C0C)), 50));
				ksb(0x2BF8, k);
			}
		} else {
			ksw(0x2C0C, b16(p + 6));
			ksw(0x2C0E, 0);
			n2 = f9_9cab(b16(p + 6), kw(0x1196));
			ksw(0x2C0A, n2);
			ksw(0x2C17, n2);
			ksw(0x2C19, n2);
		}
	}
}

/* F5:9A0B */
void f5_9a0b(uint8_t *p)
{
	b16s(p, kw(0x2BFA));
	b16s(p + 2, kw(0x2BFC));
	b16s(p + 4, kw(0x2BFE));
}

/* F5:9A1D */
void f5_9a1d(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x2C00);
	q2 = p;
	k = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) return;
		q1 += 2;
		q2 += 2;
		k--;
	}
}

/* F5:9A30 */
uint16_t f5_9a30(void)
{
	return kw(0x2C0C);
}

/* F5:9A38 */
uint8_t f5_9a38(void)
{
	return kb(0x2BF9);
}

/* F5:9A3C */
uint8_t f5_9a3c(void)
{
	return kb(0x2C14);
}

/* F5:9A40 */
void f5_9a40(uint16_t a)
{
	ksw(0x2C17, f9_9cab(a, kw(0x1196)));
	if (kb(0x2C20) == 1) {
		ksw(0x2C19, kw(0x2C17));
		ksb(0x2C20, 0);
		ksw(0x2C24, kw(0x2C19));
	}
}

/* F5:9A63 */
void f5_9a63(int16_t a)
{
	uint16_t n1, n2;
	uint8_t k, k2;
	if (kb(0xAEBD) == 0 || kb(0xAEBC) == 0) {
		ksb(0xAEB5, 0);
		ksb(0xAEB6, 1);
		n2 = 0;
	} else {
		if (kw(0xAEBA) != 0 && kw(0xAEC4) == 0 && kb(0xAEC7) != 0) ksw(0xAEB8, a);
		ksw(0xAEBA, kw(0xAEC4));
		if (((kb(0xAEC8) != 3 || kb(0xAEC6) != 0) && kb(0xAEB5) == 0) || kb(0xAEB6) == 0) {
			ksb(0xAEB5, 0);
			ksb(0xAEB6, 1);
			return;
		}
		ksb(0xAEB5, 1);
		ksb(0xAEC6, 1);
		ksb(0xAEC7, 1);
		n1 = f7_a1a9(kb(0xAEBC) * 18, km(0x2F12), km(0x2F5E), 38);
		k = 0;
		if ((int16_t)kw(0xAEB8) <= 0) {
			if ((int16_t)kw(0xAEB8) >= 0) {
				ksw(0xAEC4, 0);
			} else {
				ksw(0xAEC4, n1);
				if (a < kb(0xAEBC) - kb(0xAEB7)) goto L1;
			}
		} else {
			ksw(0xAEC4, 0 - n1);
			if (kb(0xAEB7) - kb(0xAEBC) < a) goto L1;
		}
		k = 1;
L1:;
		if (k == 0) return;
		ksb(0xAEC6, 0);
		k2 = f9_b38f();
		if (k2 != 0) return;
		ksb(0xAEB5, k2);
		ksb(0xAEB6, kb(0xAEB5));
		ksb(0xAEC7, kb(0xAEB6));
		ksw(0xAEC4, kb(0xAEC7));
		n2 = kw(0xAEC4);
	}
	ksw(0xAEBA, n2);
	ksw(0xAEB8, n2);
}

/* F5:9B78 */
uint8_t f5_9b78(uint8_t a, uint8_t b, uint8_t c)
{
	uint8_t k;
	k = 0;
	if (c != 0) {
		if (kb(0x119F) != b && b == 0) ksb(0x119C, 1);
		if (kb(0x119E) != a && kb(0x119C) != 0) {
			ksb(0x119D, kb(0x119D) + 1);
			ksb(0x119C, 0);
			if (kb(0x119D) > 1) k = 1;
		}
	} else {
		ksb(0x119C, 0);
		ksb(0x119D, 1);
	}
	ksb(0x119E, a);
	ksb(0x119F, b);
	return k;
}

/* F5:9BC5 */
void f5_9bc5(void)
{
	uint8_t f[124];
	uint16_t n1, n2;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3;
	ksw(0x2CB7, km_at(f7_ac7e()));
	q1 = km(0x2CA8);
	n1 = 7;
	for (;;) {
		b16s(q1, 0);
		if (n1 == 1) break;
		q1 += 2;
		n1--;
	}
	q1[2] = 0;
	ksb(0x2CA7, 0);
	ksb(0x2CA6, 0);
	ksb(0xAEC8, 0);
	ksb(0xAEC7, 0);
	ksb(0xAEC6, 0);
	ksw(0xAEC4, 0);
	ksb(0xAEC2, 0);
	ksb(0xAEC1, 0);
	ksw(0xAEBF, 0);
	ksb(0xAEBE, 0);
	ksb(0xAEBD, 0);
	ksb(0xAEBC, 0);
	ksl(0xAEB8, 0);
	ksb(0xAEB7, 0);
	ksb(0xAEB6, 1);
	ksb(0xAEB5, 0);
	ksb(0xAEB4, 0);
	ksb(0xAEC3, 0);
	k = cfg_92d4();
	if (k == 0) {
		k4 = k;
	} else {
		f[0] = 0;
		k2 = 0;
		for (;;) {
			b16s(f + k2 * 2 + 57, n8(n16(NV_BASEP) + f[0] + 1097) * 10);
			n2 = f[0] * 2;
			b16s(f + f[0] * 2 + 67, n16(n16(NV_BASEP) + f[0] * 2 + 1102));
			b16s(f + n2 + 1, n16(n16(NV_BASEP) + n2 + 1041));
			b16s(f + n2 + 11, n16(n16(NV_BASEP) + n2 + 1051));
			b16s(f + n2 + 21, n16(n16(NV_BASEP) + n2 + 1061));
			b16s(f + n2 + 41, n16(n16(NV_BASEP) + n2 + 1081));
			b16s(f + n2 + 94, n8(n16(NV_BASEP) + f[0] + 1127) * 10);
			b16s(f + f[0] * 2 + 31, n16(n16(NV_BASEP) + f[0] * 2 + 1071));
			f[0]++;
			if (f[0] >= 5) break;
			k2 = f[0];
		}
		f[0] = 0;
		k3 = 0;
		for (;;) {
			b16s(f + k3 * 2 + 83, n16(n16(NV_BASEP) + k3 * 2 + 1117));
			f[f[0] + 89] = n8(n16(NV_BASEP) + f[0] + 1123);
			f[0]++;
			if (f[0] >= 3) break;
			k3 = f[0];
		}
		q2 = nv_mem(n16(NV_BASEP));
		b16s(f + 51, n16(n16(NV_BASEP) + 1091));
		b16s(f + 53, b16(q2 + 1093));
		b16s(f + 55, b16(q2 + 1095));
		b16s(f + 77, q2[1112] * 10);
		b16s(f + 79, b16(q2 + 1113));
		b16s(f + 81, b16(q2 + 1115));
		b16s(f + 92, q2[1126] * 10);
		f[106] = q2[1134];
		b16s(f + 104, b16(q2 + 1132));
		f[107] = q2[1135];
		b16s(f + 108, q2[1136] * 10);
		b16s(f + 1, b16(q2 + 850) + b16(q2 + 848) + b16(q2 + 860));
		f1_b82a(f + 1);
		q3 = nv_mem(n16(NV_BASEP));
		b16s(f + 110, n16(n16(NV_BASEP) + 866));
		b16s(f + 112, b16(q3 + 868));
		b16s(f + 122, b16(q3 + 864));
		b16s(f + 114, b16(q3 + 860) + b16(q3 + 848));
		b16s(f + 116, b16(q3 + 862) + b16(q3 + 856));
		b16s(f + 118, b16(q3 + 854));
		b16s(f + 120, b16(q3 + 852));
		f1_b860(f + 110);
		ksb(0xAEC2, n8(n16(NV_BASEP) + 1137));
		ksb(0xAEC1, n8(n16(NV_BASEP) + 1141));
		ksw(0xAEBF, n16(n16(NV_BASEP) + 1138));
		ksb(0xAEB4, n8(n16(NV_BASEP) + 1142));
		ksb(0xAEBD, n8(n16(NV_BASEP) + 1135));
		ksb(0xAEB7, n8(n16(NV_BASEP) + 1134));
		ksb(0xAEBC, n8(n16(NV_BASEP) + 1140));
		k4 = 1;
	}
	ksb(0xAEB3, k4);
}

/* F5:9DF5 */
void f5_9df5(void)
{
	uint16_t n1, n2, n3;
	uint8_t k, k2, k3, k4;
	uint8_t *q1;
	if (kb(0xAEB3) == 0) {
		f5_9bc5();
	} else if (kb(0xAEB3) == 1) {
		k = f7_bc73();
		if (k == 0 || k == 2 || k == 4) {
			k2 = f9_b38f();
			if (f7_b974()) q1 = f7_ac7a();
			else q1 = f7_ac7e();
			ksw(0x2CB7, km_at(q1));
			n1 = f7_bc9a();
			k3 = f7_bcbf();
			k4 = f7_bcc4();
			n2 = f9_969a(0);
			f1_b87e(km(kw(0x2CB7)), n2, n1, k4, k3, k2);
			f1_badf(km(0x2CA8));
			f1_baff(km(0x2CA6), km(0x2CA7));
			ksb(0xAEC8, f1_bba0());
			ksb(0xAEC7, f1_bbac());
			ksb(0xAEC6, f1_bba8());
			ksw(0xAEC4, f1_bb9c());
			f5_9a63(n2);
			if (kb(0xAEB4) != 0) {
				if (f5_9b78(k3, k4, k2)) {
					if (f7_b974()) n3 = kw(kw(0x2CB7) + 7) - kb(0xAEB4);
					else n3 = kb(0xAEB4) + kw(kw(0x2CB7) + 7);
					ksw(kw(0x2CB7) + 7, n3);
				}
			}
		} else {
			ksb(0xAEB5, 0);
			ksb(0xAEB6, 1);
			ksb(0xAEC6, 0);
			ksb(0xAEC7, 0);
			ksw(0xAEC4, 0);
			ksl(0xAEB8, 0);
			if (kb(0xAEC8) != 5) f1_b782();
		}
	} else {
		spas_bgnd(0x7D5E00u);
	}
}

/* F5:9F0B */
uint8_t f5_9f0b(void)
{
	uint8_t f[27];
	int16_t n1, n2, n3;
	uint16_t n4;
	uint8_t k;
	ksb(0xAEBE, 0);
	if (kb(0xAEC8) == 5) {
		if (f1_bbc4()) {
			if (f1_bc26(f + 8)) {
				if (f7_b974()) {
					f8_b76d(f);
					n1 = b16(f + 10) - b16(f + 2);
				} else {
					f8_b78c(f);
					n1 = b16(f + 2) - b16(f + 10);
				}
				n2 = n1;
				if (n1 < 0) {
					n2 = -n2;
					k = kb(0xAEC1);
				} else {
					k = kb(0xAEC2);
				}
				b16s(f + 25, k * 10);
				n3 = b16(f + 6);
				b16s(f + 23, b16(f + 14));
				if (n3 < (int16_t)b16(f + 23)) n4 = b16(f + 23) - n3;
				else n4 = n3 - b16(f + 23);
				if (n2 < (int16_t)b16(f + 25) && n4 < kw(0xAEBF)) {
					ksb(0xAEBE, 1);
					return kb(0xAEBE);
				}
			}
		}
		f1_b782();
	}
	return kb(0xAEBE);
}

/* F5:9FB4 */
void f5_9fb4(void)
{
	if (kb(0xAEBE) == 0) {
		f1_b782();
		return;
	}
	f1_bbc8();
}

/* F5:9FC4 */
uint16_t f5_9fc4(void)
{
	return kw(0x2CA8);
}

/* F5:9FC8 */
uint16_t f5_9fc8(void)
{
	return kw(0x2CAA);
}

/* F5:9FCC */
uint16_t f5_9fcc(void)
{
	return kw(0x2CAE);
}

/* F5:9FD0 */
uint16_t f5_9fd0(void)
{
	return kw(0xAEC4);
}

/* F5:A059 */
void f5_a059(void)
{
	if (kb(0xAEC8) == 3 || kb(0xAEC8) == 255) {
		f1_b782();
		e2_85dd();
	}
	if (kb(0xAEC8) == 3 || kb(0xAEC8) == 255 || kb(0xAEC8) == 5) {
		ksb(0xAEC6, 0);
		ksb(0xAEB5, 0);
		ksb(0xAEB6, 0);
		ksb(0xAEC7, 0);
		ksw(0xAEC4, 0);
		ksl(0xAEB8, 0);
		ksb(0xAEC3, 0);
	}
}

/* F5:A61D */
uint8_t f5_a61d(void)
{
	return kb(0xAEC7);
}
