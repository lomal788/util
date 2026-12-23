/* 조향 경로와 조향각: 원본 F8 의 함수 47개 (F8:84E5–F8:B68A). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F8:84E5 */
uint8_t f8_84e5(uint8_t *p, uint16_t a)
{
	uint8_t k;
	if ((int16_t)a >> 8 < 0) {
		k = 255;
		b16s(p, -((int16_t)a));
	} else {
		k = 1;
		b16s(p, a);
	}
	return k;
}

/* F8:8507 */
uint16_t f8_8507(int16_t a)
{
	int16_t n1;
	if (a <= 0) n1 = -a;
	else n1 = a;
	return n1;
}

/* F8:8517 */
uint16_t f8_8517(int16_t a, int16_t b, uint8_t c)
{
	int32_t l, l2;
	l = a * b;
	if (l <= 0) l2 = sub32(0, (int32_t)shr32((uint32_t)sub32(0, l), c));
	else l2 = (int32_t)shr32((uint32_t)l, c);
	return f8_8655(l2, -0x8000, 0x7FFF);
}

/* F8:857A */
uint16_t f8_857a(int16_t a, int16_t b)
{
	return f8_8655(a * b, -0x8000, 0x7FFF);
}

/* F8:859E */
uint16_t f8_859e(int16_t a, int16_t b)
{
	return f8_8655(a - b, -0x8000, 0x7FFF);
}

/* F8:85CE */
uint16_t f8_85ce(int16_t a, int16_t b)
{
	return f8_8655(a + b, -0x8000, 0x7FFF);
}

/* F8:8640 */
uint16_t f8_8640(int16_t a, int16_t b, int16_t c)
{
	int16_t n1;
	if (b <= a) {
		if (a <= c) n1 = a;
		else n1 = c;
	} else {
		n1 = b;
	}
	return n1;
}

/* F8:8655 */
uint16_t f8_8655(int32_t a, int32_t b, int32_t c)
{
	uint16_t n1;
	if (b <= a) {
		if (a <= c) n1 = a;
		else n1 = c;
	} else {
		n1 = b;
	}
	return n1;
}

/* F8:868A */
uint16_t f8_868a(uint16_t a, int16_t b, uint16_t c, int16_t d)
{
	int16_t n1;
	n1 = a - c;
	return f7_a247(add32(n1 * n1, (int16_t)(b - d) * (int16_t)(b - d)));
}

/* F8:86BA */
uint16_t f8_86ba(uint16_t a)
{
	uint16_t n1, n2;
	if (a < 0x8000) {
		n1 = a;
	} else {
		if (a != 0x8000) {
			n2 = a;
			return n2;
		}
		n1 = 0x8000;
	}
	n2 = n1;
	return n2;
}

/* F8:86D8 */
uint16_t f8_86d8(uint16_t a)
{
	return a;
}

/* F8:86D9 */
uint16_t f8_86d9(uint16_t a)
{
	return 0 - a;
}

/* F8:86E2 */
void f8_86e2(uint8_t *p, uint16_t a)
{
	uint8_t f[2];
	int8_t k;
	k = f8_84e5(f, f8_86ba(a));
	b16s(p, f8_8517(k * f7_a1a9(b16(f), km(0x2F5E), km(0x2F12), 38), 0x479F, 15));
}

/* F8:8780 */
void f8_8780(uint8_t *p)
{
	int16_t n6, n7, n9;
	int32_t l;
	uint16_t n1, n2, n3, n4, n5, n8, n10, n11, n12, n13, n14, n15;
	n1 = f8_8640(b16(p), -((int16_t)kw(0x120C)), kw(0x120C));
	n2 = f8_859e(n1, kw(0x3396));
	ksw(0x339C, n2);
	if (p[6] != 1) {
		n3 = f8_8517(n2, kw(0x1206), 10);
		ksw(0x33A4, n3);
		n4 = f8_8517(b16(p + 2), kw(0x120A), 10);
		ksw(0x33A6, n4);
		n5 = f8_85ce(n3, n4);
		ksw(0x33A8, n5);
		n6 = f7_a1a9(b16(p + 4), km(0x1222), km(0x120E), 5);
		n7 = f8_8507(kw(0x3396));
		if ((int16_t)kw(0x122E) < n7) n6 = f8_8517(n6, kw(0x122C), 10);
		ksw(0x33A0, n6);
		n8 = f8_8640(n5, -n6, n6);
		n9 = f8_859e(n8, kw(0x3398));
		ksw(0x339E, n9);
		l = n9 * (int16_t)kw(0x1208);
		n10 = f7_a1a9(b16(p + 4), km(0x1222), km(0x1218), 5);
		ksw(0x33A2, n10);
		n11 = f8_8655(l, (int32_t)((uint32_t)(((uint16_t)((int16_t)-((int16_t)n10) >> 8) >> 8) << 8 | ((uint16_t)((int16_t)-((int16_t)n10) >> 8) >> 8)) << 16 | (uint16_t)-((int16_t)n10)), (int32_t)((uint32_t)(((uint16_t)((int16_t)n10 >> 8) >> 8) << 8 | ((uint16_t)((int16_t)n10 >> 8) >> 8)) << 16 | n10));
		ksw(0x339A, n11);
		n12 = f8_8517(n11, 20, 10);
		n13 = f8_8640(f8_85ce(n12, kw(0x3398)), -n6, n6);
		ksw(0x3398, n13);
		n14 = f8_8517(n13, 20, 10);
		n15 = f8_85ce(n14, kw(0x3396));
		ksw(0x3396, f8_8640(n15, -((int16_t)kw(0x120C)), kw(0x120C)));
	} else {
		ksw(0x3398, (uint8_t)(p[6] - 1));
		ksw(0x339E, kw(0x3398));
		ksw(0x339A, 0);
	}
}

/* F8:8900 */
void f8_8900(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x1206);
	q2 = p;
	k = 21;
	for (;;) {
		b16s(q1, b16(q2));
		if (k == 1) return;
		q1 += 2;
		q2 += 2;
		k--;
	}
}

/* F8:890F */
void f8_890f(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x1206);
	q2 = p;
	k = 21;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) return;
		q1 += 2;
		q2 += 2;
		k--;
	}
}

/* F8:891E */
void f8_891e(void)
{
	f8_8923();
}

/* F8:8923 */
void f8_8923(void)
{
	ksl(0x3396, 0);
}

/* F8:892C */
void f8_892c(uint16_t a)
{
	ksw(0x3396, a);
	ksw(0x3398, 0);
}

/* F8:8934 */
uint16_t f8_8934(void)
{
	return kw(0x3396);
}

/* F8:8938 */
uint16_t f8_8938(void)
{
	return kw(0x3398);
}

/* F8:8EA9 */
void f8_8ea9(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t k;
	k = 0;
	for (;;) {
		if (a <= k) return;
		b16s(p + k * 2, b16(p2 + k * 2));
		k++;
	}
}

/* F8:8EC4 */
void f8_8ec4(uint8_t *p, uint16_t a, uint16_t b, int8_t c)
{
	int16_t n6;
	uint16_t n1, n2, n3, n4, n5;
	n1 = f7_a1a9(b, km(0x1264), km(0x126E), 5);
	ksw(0x33D1, n1);
	n2 = f8_8517(n1, a, 10);
	ksw(0x33CD, n2);
	n3 = f7_a1a9(b, km(0x1264), km(0x1278), 5) * 50;
	ksw(0x33D3, n3);
	if (kb(0x33C8) != 1) n4 = f8_859e(a, kw(0x33C9));
	else n4 = 0;
	ksw(0x33C9, a);
	n5 = f8_8517(n3, n4, 10);
	ksw(0x33CF, n5);
	n6 = f8_85ce(n2, n5);
	b16s(p, f8_8640(-((int16_t)(n6 * c)), -((int16_t)kw(0x1282)), kw(0x1282)));
}

/* F8:8F72 */
void f8_8f72(uint8_t *p, uint16_t a, uint16_t b, int8_t c)
{
	uint16_t n1, n2, n3, n4, n5, n6, n7, n8, n9, n10;
	n1 = f7_a1a9(b, km(0x1264), km(0x1284), 5);
	ksw(0x33DB, n1);
	n2 = f8_8517(n1, a, 10);
	ksw(0x33DD, n2);
	n3 = f7_a1a9(b, km(0x1264), km(0x1298), 5) * 50;
	ksw(0x33DF, n3);
	if (kb(0x33C8) != 1) n4 = f8_859e(a, kw(0x33D5));
	else n4 = 0;
	ksw(0x33D5, a);
	n5 = f8_8517(n3, n4, 10);
	ksw(0x33E1, n5);
	n6 = f7_a1a9(b, km(0x1264), km(0x128E), 5);
	ksw(0x33E3, n6);
	n7 = f8_8517(f8_8517(a, n6, 10), 20, 10);
	n8 = f8_85ce(n7, kw(0x33D7));
	n9 = f8_8640(n8, -((int16_t)kw(0x12A2)), kw(0x12A2));
	ksw(0x33E5, n9);
	ksw(0x33D7, n9);
	n10 = f8_85ce(f8_85ce(n2, n5), n9);
	b16s(p, f8_8640(n10 * c, -((int16_t)kw(0x12A4)), kw(0x12A4)));
}

/* F8:908E */
void f8_908e(uint8_t *p)
{
	uint8_t f[13];
	int16_t n1, n2, n3, n4, n5, n6;
	uint16_t n7, n8, n9, n10, n11;
	ksw(0x33EC, f8_8507(b16(p + 35)));
	if ((int16_t)b16(p + 35) >= 0) {
		if ((int16_t)b16(p + 35) > 0) ksb(0x33EB, 1);
	} else {
		ksb(0x33EB, 255);
	}
	n1 = b16(p + 1) - b16(p + 16);
	n2 = b16(p + 3) - b16(p + 18);
	n3 = f8_868a(b16(p + 1), b16(p + 3), b16(p + 16), b16(p + 18));
	n4 = f7_a398(b16(p + 22));
	if (add32((int16_t)-n4 * n1, (int16_t)f7_a3d1(b16(p + 22)) * n2) <= 0) {
		n5 = -n3;
		n6 = n5;
	} else {
		n5 = n3;
		n6 = n3;
	}
	ksw(0x33E7, n6);
	f8_8ec4(f + 7, n5, kw(0x33EC), kb(0x33EB));
	ksw(0x33CB, b16(f + 7));
	if ((int16_t)kw(0x33CB) <= 0) n7 = b16(p + 22) + kw(0x33CB);
	else n7 = b16(p + 22) + kw(0x33CB);
	ksw(0x33EE, n7);
	n8 = f8_86ba(n7 - b16(p + 7));
	ksw(0x33E9, n8);
	f8_8f72(f + 9, n8, kw(0x33EC), kb(0x33EB));
	ksw(0x33D9, b16(f + 9));
	n9 = f8_86ba(b16(p + 32));
	n10 = f8_86d8(f8_85ce(b16(f + 9), n9));
	ksw(0x33F0, n10);
	if (kb(0x33C8) != 1) n11 = f8_857a(f8_859e(n9, kw(0x33F8)), 50);
	else n11 = 0;
	ksw(0x33F8, n9);
	ksw(0x33FA, n11);
	f8_86e2(f + 11, n10);
	ksw(0x33F2, b16(f + 11));
	b16s(f + 4, kw(0x33EC));
	b16s(f, b16(f + 11));
	b16s(f + 2, n11);
	f[6] = 0;
	f8_8780(f);
	ksw(0x33F4, f8_8934());
	ksw(0x33F6, f8_8938());
	ksb(0x33C8, 0);
}

/* F8:9226 */
void f8_9226(void)
{
	ksw(0x33C6, 0);
	ksb(0x33EB, 1);
	f8_9238();
	f8_891e();
}

/* F8:9238 */
void f8_9238(void)
{
	ksw(0x33C9, 0);
	ksl(0x33D5, 0);
	ksb(0x33C8, 1);
}

/* F8:9249 */
void f8_9249(uint8_t *p)
{
	uint8_t f[54];
	uint16_t n1;
	uint32_t l;
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x1264);
	q2 = p;
	k = 49;
	for (;;) {
		b16s(q1, b16(q2));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	f8_890f(f);
	b16s(f, b16(p + 66));
	b16s(f + 2, b16(p + 68));
	b16s(f + 44, 1820);
	f8_86e2(f + 46, 1820);
	n1 = f8_86d9(b16(f + 44));
	b16s(f + 42, n1);
	f8_86e2(f + 48, n1);
	b16s(f + 44, f8_86ba(b16(f + 44) - b16(f + 42)));
	b16s(f + 42, b16(f + 46) - b16(f + 48));
	l = (uint32_t)((int16_t)b16(f + 42) * 1024);
	b16s(f + 52, b16(f + 42) * 1024);
	b16s(f + 50, (int32_t)l >> 16);
	b16s(f + 42, udiv32((uint32_t)b32(f + 50), (uint32_t)(int16_t)b16(f + 44)));
	b16s(f + 4, f8_8517(b16(f + 42), b16(p + 70), 10));
	f8_86e2(f + 6, b16(p + 64));
	f8_8ea9(f + 8, p + 72, 5);
	f8_8ea9(f + 18, p + 82, 5);
	f8_8ea9(f + 28, p, 5);
	b16s(f + 40, b16(p + 96));
	b16s(f + 38, b16(p + 94));
	f8_8900(f);
}

/* F8:935E */
void f8_935e(uint8_t *p)
{
	uint8_t f[7];
	int16_t n2;
	uint16_t n1;
	if (kb(0x33C6) == 0 && p[0] == 1) {
		f8_9238();
		f8_892c(b16(p + 37));
	}
	ksb(0x33C6, p[0]);
	if (kb(0x33C7) != 0 && p[31] == 0) f8_9238();
	ksb(0x33C7, p[31]);
	if (kb(0x33C6) != 1) {
		ksw(0x33F4, b16(p + 37));
		ksw(0x33F6, 0);
	} else if (p[31] != 0) {
		ksw(0x33F0, b16(p + 32));
		f8_86e2(km(0x33F2), kw(0x33F0));
		n1 = f8_8934();
		n2 = f8_8507(n1 - b16(p + 37));
		if ((int16_t)kw(0x12C0) <= n2) f[6] = 1;
		else f[6] = 0;
		b16s(f + 4, f8_8507(b16(p + 35)));
		b16s(f, kw(0x33F2));
		b16s(f + 2, 0);
		f8_8780(f);
		ksw(0x33F4, f8_8934());
		ksw(0x33F6, f8_8938());
	} else if (p[34] == 0) f8_908e(p);
}

/* F8:9413 */
uint16_t f8_9413(void)
{
	return kw(0x33F4);
}

/* F8:998F */
uint8_t f8_998f(void)
{
	return kb(0x3405);
}

/* F8:9993 */
uint8_t f8_9993(void)
{
	return kb(0x3404);
}

/* F8:999B */
uint8_t f8_999b(void)
{
	return kb(0x3402);
}

/* F8:AB92 */
uint16_t f8_ab92(int32_t a, int32_t b, int32_t c)
{
	uint16_t n1;
	if (b <= a) {
		if (a <= c) n1 = a;
		else n1 = c;
	} else {
		n1 = b;
	}
	return n1;
}

/* F8:ABC7 */
uint16_t f8_abc7(int16_t a, int16_t b, uint8_t c)
{
	int32_t l, l2;
	l = a * b;
	if (l <= 0) l2 = sub32(0, (int32_t)shr32((uint32_t)sub32(0, l), c));
	else l2 = (int32_t)shr32((uint32_t)l, c);
	return f8_ab92(l2, -0x8000, 0x7FFF);
}

/* F8:AC2A */
void f8_ac2a(uint8_t *p)
{
	b16s(p + 6, f7_a3d1(b16(p + 4)));
	b16s(p + 8, f7_a398(b16(p + 4)));
}

/* F8:AC43 */
void f8_ac43(uint8_t *p, uint8_t *p2)
{
	int16_t n1, n2, n4, n10;
	uint16_t n3, n5, n6, n7, n8, n9;
	n1 = 0;
	n2 = 0;
	switch (kb(0x34AE)) {
	case 1:
		n1 = e7_9b4c();
		break;
	case 2:
		n1 = e7_9b4c();
		goto L1;
	case 3:
		break;
	default:
		spas_bgnd(0x7E2C58u);
		goto L1;
	}
	n2 = e7_9b47();
L1:;
	n3 = e7_9b91();
	if (n3 == 0) {
		if (n1 == 0 || n2 == 0) {
			if (n1 == 0) {
				if (n2 == 0) {
					n9 = b16(p + 1);
					n4 = b16(p + 19);
					goto L2;
				}
				if (n2 <= 0) {
					if (kb(0x34AE) != 1) {
						n4 = b16(p + 19);
						n5 = b16(p + 1) + n2;
						goto L3;
					}
					n4 = b16(p + 19);
					n5 = n2 / 2 + b16(p + 1);
					goto L3;
				}
				if (kb(0x34AE) != 1) {
					n8 = n2 * 2 + b16(p + 19);
					goto L4;
				}
				n8 = b16(p + 19) + n2;
				goto L4;
			}
			if (n1 > 0) {
				if (kb(0x34AE) != 1) {
					n6 = b16(p + 19);
					goto L5;
				}
				n6 = b16(p + 19) + n1;
				goto L5;
			}
			if (kb(0x34AE) != 1) {
				n8 = b16(p + 19) - n1 * 2;
				goto L4;
			}
			n7 = b16(p + 19);
		} else {
			if (n1 > 0) {
				n6 = b16(p + 19) + n1 + n2;
				goto L5;
			}
			n7 = b16(p + 19) + n2;
		}
		n8 = n7 - n1;
L4:;
		n4 = n8;
		n5 = b16(p + 1);
		goto L3;
L5:;
		n4 = n6;
		n5 = b16(p + 1) - n1;
	} else if (kb(0x34AE) != 1) {
		n4 = b16(p + 19);
		n5 = b16(p + 1) - n3;
	} else {
		n4 = b16(p + 19) + n3;
		n5 = b16(p + 1) - n3;
	}
L3:;
	n9 = n5;
L2:;
	if (n4 >= 2000) {
		n10 = n4;
	} else {
		n9 -= (int16_t)(2000 - n4) / 2;
		n10 = 2000;
	}
	b16s(p2 + 1, n9);
	b16s(p2 + 19, n10);
}

/* F8:AD79 */
void f8_ad79(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
	int16_t n10, n11, n12, n13;
	uint16_t n1, n2, n3, n4, n5, n6, n7, n8, n9, n14, n15, n16, n17, n18, n19, n20, n21;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	q1 = p + 3;
	k = 0;
	k2 = 0;
	for (;;) {
		p[k2 + 97] = 0;
		k++;
		if (k >= 6) break;
		k2 = k;
	}
	p[0] = p2[0];
	p[1] = p2[16];
	p[2] = p2[18];
	b32s(p + 103, 0x320000);
	b16s(p + 107, 0);
	if (kb(0x34AE) != 3) {
		q2 = p4;
		q3 = p + 55;
		k3 = 7;
		for (;;) {
			b16s(q3, b16(q2));
			if (k3 == 1) break;
			q2 += 2;
			q3 += 2;
			k3--;
		}
		p[100] = 1;
		n1 = f8_abc7(b16(p4 + 10), d, 14);
		n2 = f8_abc7(b16(p4 + 12), d, 14);
		b16s(p + 55, b16(p + 55) - (n1 + n2));
		b16s(p + 57, b16(p + 57) - (n2 - n1));
		b16s(p + 59, n1 - n2 + b16(p + 59));
		b16s(p + 61, n2 + n1 + b16(p + 61));
	}
	if (kb(0x34AE) != 2) {
		q4 = p3;
		q5 = p + 27;
		k4 = 7;
		for (;;) {
			b16s(q5, b16(q4));
			if (k4 == 1) break;
			q4 += 2;
			q5 += 2;
			k4--;
		}
		p[98] = 1;
		n3 = f8_abc7(b16(p3 + 10), d, 14);
		n4 = f8_abc7(b16(p3 + 12), d, 14);
		b16s(p + 27, b16(p + 27) - (n3 + n4));
		b16s(p + 29, b16(p + 29) - (n4 - n3));
		b16s(p + 31, n3 - n4 + b16(p + 31));
		b16s(p + 33, n4 + n3 + b16(p + 33));
	}
	n5 = 0;
	n6 = 0;
	if (kb(0x34AE) == 1) {
		if (p2[0] != 1) {
			b16s(q1 + 4, e7_9b56() + 0xC000);
			q6 = p3;
			p3 = p4;
			p4 = q6;
		} else {
			b16s(q1 + 4, e7_9b56() + 0x4000);
		}
		f8_ac2a(q1);
		n7 = f7_a525(b16(p4 + 6) - b16(p3 + 2), b16(p4 + 4) - b16(p3));
		n8 = b16(p3 + 8) - n7;
		n9 = b16(p4 + 8) - n7;
		if ((int16_t)f7_a398(n9) >> 8 >= 0) {
			n10 = f7_a398(n9);
		} else if (f7_a398(n9) != 0x8000) n10 = -((int16_t)f7_a398(n9));
		else n10 = 0x7FFF;
		n11 = n10 / 2;
		if ((int16_t)f7_a398(n8) >> 8 >= 0) {
			n12 = f7_a398(n8);
		} else if (f7_a398(n8) != 0x8000) n12 = -((int16_t)f7_a398(n8));
		else n12 = 0x7FFF;
		if ((int16_t)(n12 / 2 + n11) != 0) {
			n13 = n12 / 2 + n11;
		} else {
			n11 = 1;
			n13 = 2;
		}
		n5 = (int16_t)div32(n11 * (int16_t)((int16_t)b16(p4 + 4) - (int16_t)b16(p3)), n13) + b16(p3);
		n6 = (int16_t)div32(n11 * (int16_t)((int16_t)b16(p4 + 6) - (int16_t)b16(p3 + 2)), n13) + b16(p3 + 2);
	}
	if (kb(0x34AE) == 3) {
		if (p2[0] != 2) {
			b16s(q1 + 4, b16(p3 + 8) + 0x8000);
			f8_ac2a(q1);
			n17 = b16(p3);
			n6 = b16(p3 + 2);
			if (b16(q1 + 4) < 0x4000) {
				n15 = (int16_t)div32((uint16_t)((b >> 1) + c) * 0x4000, (int16_t)b16(q1 + 8)) + n17;
				goto L1;
			}
			n5 = f8_abc7((b >> 1) + c, b16(q1 + 8), 14) + n17;
			n16 = n6 - f8_abc7((b >> 1) + c, b16(q1 + 6), 14);
		} else {
			b16s(q1 + 4, b16(p3 + 8));
			f8_ac2a(q1);
			n14 = b16(p3 + 4);
			n6 = b16(p3 + 6);
			if (b16(q1 + 4) > 0xC000) {
				n15 = n14 - (int16_t)div32((uint16_t)((b >> 1) + c) * 0x4000, (int16_t)b16(q1 + 8));
				goto L1;
			}
			n5 = n14 - f8_abc7((b >> 1) + c, b16(q1 + 8), 14);
			n16 = f8_abc7((b >> 1) + c, b16(q1 + 6), 14) + n6;
		}
		n6 = n16;
		goto L2;
L1:;
		n5 = n15;
	}
L2:;
	if (kb(0x34AE) == 2) {
		if (p2[0] != 2) {
			b16s(q1 + 4, b16(p4 + 8));
			f8_ac2a(q1);
			n21 = b16(p4 + 4);
			n6 = b16(p4 + 6);
			if (b16(q1 + 4) > 0x4000) {
				n19 = n21 - (int16_t)div32((uint16_t)((b >> 1) + c) * 0x4000, (int16_t)b16(q1 + 8));
				goto L3;
			}
			n5 = n21 - f8_abc7((b >> 1) + c, b16(q1 + 8), 14);
			n20 = f8_abc7((b >> 1) + c, b16(q1 + 6), 14) + n6;
		} else {
			b16s(q1 + 4, b16(p4 + 8) + 0x8000);
			f8_ac2a(q1);
			n18 = b16(p4);
			n6 = b16(p4 + 2);
			if (b16(q1 + 4) < 0xC000) {
				n19 = (int16_t)div32((uint16_t)((b >> 1) + c) * 0x4000, (int16_t)b16(q1 + 8)) + n18;
				goto L3;
			}
			n5 = f8_abc7((b >> 1) + c, b16(q1 + 8), 14) + n18;
			n20 = n6 - f8_abc7((b >> 1) + c, b16(q1 + 6), 14);
		}
		n6 = n20;
		goto L4;
L3:;
		n5 = n19;
	}
L4:;
	b16s(q1, n5 - f8_abc7(a, b16(q1 + 6), 14));
	b16s(q1 + 2, n6 - f8_abc7(a, b16(q1 + 8), 14));
}

/* F8:B229 */
void f8_b229(uint8_t a)
{
	ksb(0x34AE, a);
}

/* F8:B22D */
uint8_t f8_b22d(uint16_t a, uint16_t b)
{
	uint8_t k, k2;
	k = a;
	if (a < b) k2 = -1 - b + k;
	else k2 = a - b;
	return k2;
}

/* F8:B242 */
void f8_b242(void)
{
	int16_t n1;
	uint8_t *q1, *q2;
	n1 = e2_8e4e();
	if (e2_8820() && n1 > 0) {
		if (!f9_b38f()) {
			q1 = f7_ac7a();
			if (q1[16] != 0 && n1 < (int16_t)b16(q1 + 1)) {
				e2_86c3();
				f7_abac();
			}
			q2 = f7_ac7e();
			if (q2[16] != 0 && n1 < (int16_t)b16(q2 + 1)) {
				e2_86b0();
				f7_abcc();
			}
		}
	}
}

/* F8:B295 */
void f8_b295(void)
{
	int16_t n1;
	uint8_t k;
	uint8_t *q1, *q2, *q3, *q4;
	n1 = e2_8e53();
	if (e2_8820() && n1 > 0) {
		k = f9_b38f();
		if (k == 0) {
			q1 = km(f7_ac8a(k + 1, k));
			if (q1[16] != 0 && n1 < (int16_t)b16(q1 + 1)) {
				e2_86c3();
				f7_abec(1, 0);
			}
			q2 = km(f7_ac8a(1, 1));
			if (q2[16] != 0 && n1 < (int16_t)b16(q2 + 1)) {
				e2_86c3();
				f7_abec(1, 1);
			}
			q3 = km(f7_ac8a(0, 0));
			if (q3[16] != 0 && n1 < (int16_t)b16(q3 + 1)) {
				e2_86b0();
				f7_abec(0, 0);
			}
			q4 = km(f7_ac8a(0, 1));
			if (q4[16] != 0 && n1 < (int16_t)b16(q4 + 1)) {
				e2_86b0();
				f7_abec(0, 1);
			}
		}
	}
}

/* F8:B34B */
void f8_b34b(void)
{
	uint16_t n1;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	n1 = e2_8e58();
	if (e2_8820() && n1 != 0) {
		if (!f9_b38f()) {
			q1 = f7_ac7a();
			if (q1[16] != 0 && n1 < b16(q1 + 5)) {
				e2_86c3();
				f7_abac();
			}
			q2 = km(f7_ac8a(1, 0));
			if (q2[16] != 0 && n1 < b16(q2 + 5)) {
				e2_86c3();
				f7_abec(1, 0);
			}
			q3 = km(f7_ac8a(1, 1));
			if (q3[16] != 0 && n1 < b16(q3 + 5)) {
				e2_86c3();
				f7_abec(1, 1);
			}
			q4 = f7_ac7e();
			if (q4[16] != 0 && n1 < b16(q4 + 5)) {
				e2_86b0();
				f7_abcc();
			}
			q5 = km(f7_ac8a(0, 0));
			if (q5[16] != 0 && n1 < b16(q5 + 5)) {
				e2_86b0();
				f7_abec(0, 0);
			}
			q6 = km(f7_ac8a(0, 1));
			if (q6[16] != 0 && n1 < b16(q6 + 5)) {
				e2_86b0();
				f7_abec(0, 1);
			}
		}
	}
}

/* F8:B438 */
void f8_b438(uint8_t *p)
{
	f3_9d80(p + 1);
}

uint8_t f8_b440_left;                 /* 마지막에 돈 F8:B440 의 준비 표시 (E2:829D 를 보라) */
/* F8:B440 */
void f8_b440(void)
{
	uint8_t f[9];
	uint8_t k, k2, k3, k4;
	uint8_t *q1;
	f[8] = 0;
	f8_b440_left = 0;
	if (cfg_92d4()) {
		q1 = nv_mem(n16(NV_BASEP));
		f[6] = n8(n16(NV_BASEP) + 957);
		f[7] = q1[958];
		f3_9ac1(f + 6);
		k = f2_811b(f);
		if (k != 0) k = f2_811b(f + 2);
		b16s(f + 4, n16(n16(NV_BASEP) + 959));
		k2 = 0;
		k3 = 0;
		for (;;) {
			ksw(0x34B0 + k3 * 2, n16(n16(NV_BASEP) + k3 * 2 + 961));
			k2++;
			if (k2 >= 35) break;
			k3 = k2;
		}
		ksb(0xBB63, 0);
		ksb(0xBB62, 0);
		if (f4_acc6()) {
			ksw(0xBB6B, f4_a637());
			ksw(0xBB69, f4_a633());
			ksw(0xBB67, f4_a62f());
			ksw(0xBB65, f4_a62b());
			f[8] = 1;
			f8_b440_left = 1;
		}
		ksb(0xBB64, 0);
		if (k != 0 && f[8] != 0) {
			f3_9aef(f);
			spas_tcnt();
			f3_9b44();
			k4 = 1;
			ksb(0xBB61, k4);
			return;
		}
	}
	k4 = 0;
	ksb(0xBB61, k4);
}

/* F8:B516 */
void f8_b516(void)
{
	uint8_t f[18];
	uint16_t n1;
	if (kb(0xBB61) == 0) {
		f8_b440();
	} else if (kb(0xBB61) == 1) {
		/* 원본은 여기부터 인터럽트를 막는다. C 는 CAN 을 같은 작업에서 받으므로 막을 것이 없다 */
		b16s(f + 12, f4_a637());
		b16s(f + 14, f4_a633());
		b16s(f + 16, f4_a62f());
		n1 = f4_a62b();
		b16s(f + 4, f4_a30d());
		/* 여기까지 */
		f[3] = f8_b22d(b16(f + 12), kw(0xBB6B));
		f[2] = f8_b22d(b16(f + 14), kw(0xBB69));
		f[1] = f8_b22d(b16(f + 16), kw(0xBB67));
		f[0] = f8_b22d(n1, kw(0xBB65));
		f[6] = f6_a8e0();
		f[3] = f[3] * f[6];
		f[2] = f[2] * f[6];
		f[1] = f[1] * f[6];
		f[0] = f[0] * f[6];
		ksw(0xBB6B, b16(f + 12));
		ksw(0xBB69, b16(f + 14));
		ksw(0xBB67, b16(f + 16));
		ksw(0xBB65, n1);
		f3_9980(f);
		/* 원본은 여기부터 인터럽트를 막는다. C 는 CAN 을 같은 작업에서 받으므로 막을 것이 없다 */
		b16s(f + 7, f9_969a(0));
		b16s(f + 9, f4_acc1());
		f[11] = 1;
		/* 여기까지 */
		f3_9a25(f + 7);
		f3_9d27(spas_tcnt() >> 8);
		ksb(0xBB63, f7_bcab());
		if (kb(0xBB64) == 0) {
			f8_b68a();
		} else {
			if (kb(0xBB62) == 0 && kb(0xBB63) != 0) ksb(0xBB62, kb(0xBB63));
			if (kb(0xBB63) == 0) ksb(0xBB62, kb(0xBB63));
			f8_b438(f7_ac7e());
			f8_b438(f7_ac7a());
			f8_b438(km(f7_ac8a(0, 0)));
			f8_b438(km(f7_ac8a(1, 0)));
			f8_b438(km(f7_ac8a(0, 1)));
			f8_b438(km(f7_ac8a(1, 1)));
			f8_b242();
			f8_b295();
			f8_b34b();
		}
	} else {
		spas_bgnd(0x7E3522u);
	}
}

/* F8:B68A */
void f8_b68a(void)
{
	uint8_t f[9];
	f3_a2b3(f + 3);
	f[2] = f2_811b(f);
	if (f[2] == 1) b16s(f + 3, b16(f));
	f[2] = f2_811b(f);
	if (f[2] == 1) b16s(f + 5, b16(f));
	f3_9aef(f + 3);
	spas_tcnt();
	f3_9b44();
	ksb(0xBB64, 0);
}
