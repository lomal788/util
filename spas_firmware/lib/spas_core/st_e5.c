/* 조향 경로와 조향각: 원본 E5 의 함수 37개 (E5:9466–E5:BF3C). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* E5:9466 */
uint16_t e5_9466(uint8_t *p, uint8_t *p2)
{
	int16_t n1;
	n1 = b16(p) - b16(p2);
	return f7_a247(add32(n1 * n1, (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(p2 + 2)) * (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(p2 + 2))));
}

/* E5:95DE */
uint16_t e5_95de(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	int16_t n3, n4, n5, n6;
	uint16_t n1, n2, n7, n8, n9, n10, n11, n12, n13, n14, n15, n16, n17, n18, n19, n20, n21, n22;
	uint8_t k;
	n1 = e5_bd5d(b16(p2 + 4));
	n2 = e5_bd5d(b16(p3 + 4));
	n3 = n2 + n1;
	n4 = b16(p3) - b16(p2);
	n5 = b16(p3 + 2) - b16(p2 + 2);
	n6 = f7_a247(add32(n4 * n4, (int16_t)((int16_t)b16(p3 + 2) - (int16_t)b16(p2 + 2)) * n5));
	if (n6 <= n3) {
		k = 0;
	} else {
		n7 = f7_a525(n5, n4);
		n8 = f7_a61d(udiv32((uint32_t)(n3 * 0x4000), (uint32_t)n6));
		n9 = n7 - n8 + 0x4000;
		n10 = n7 + n8 + 0xC000;
		n11 = f7_a3d1(n9);
		n12 = f7_a398(n9);
		n13 = f7_a3d1(n10);
		n14 = f7_a398(n10);
		n15 = e5_bd83(n1, n11, 14);
		n16 = e5_bd83(n1, n12, 14);
		b16s(p, b16(p2) + n15);
		b16s(p + 2, b16(p2 + 2) + n16);
		n17 = e5_bd83(n2, n11, 14);
		n18 = e5_bd83(n2, n12, 14);
		b16s(p + 4, b16(p3) - n17);
		b16s(p + 6, b16(p3 + 2) - n18);
		n19 = e5_bd83(n1, n13, 14);
		n20 = e5_bd83(n1, n14, 14);
		b16s(p + 14, b16(p2) + n19);
		b16s(p + 16, b16(p2 + 2) + n20);
		n21 = e5_bd83(n2, n13, 14);
		n22 = e5_bd83(n2, n14, 14);
		b16s(p + 18, b16(p3) - n21);
		b16s(p + 20, b16(p3 + 2) - n22);
		k = 2;
	}
	return k;
}

/* E5:99DA */
uint16_t e5_99da(uint8_t *p, uint8_t *p2)
{
	uint16_t n1, n2, n3, n4;
	n1 = e5_be0a(b16(p), b16(p2));
	n2 = e5_be0a(b16(p + 2), b16(p2 + 2));
	n3 = b16(p2 + 10);
	n4 = e5_bd83(-((int16_t)b16(p2 + 12)), n1, 14);
	return e5_be3a(n4, e5_bd83(n3, n2, 14));
}

/* E5:9A35 */
uint16_t e5_9a35(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint16_t n1, n2, n3;
	n1 = e5_be0a(b16(p2), b16(p));
	n2 = e5_be0a(b16(p2 + 2), b16(p + 2));
	n3 = e5_bd83(b16(p3), n1, 14);
	return e5_be3a(n3, e5_bd83(b16(p3 + 2), n2, 14));
}

/* E5:9A88 */
uint16_t e5_9a88(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b)
{
	uint16_t n1, n2, n3;
	n1 = e5_be0a(b16(p2), b16(p));
	n2 = e5_be0a(b16(p2 + 2), b16(p + 2));
	n3 = e5_bd83(a, n1, 14);
	return e5_be3a(n3, e5_bd83(b, n2, 14));
}

/* E5:9AD8 */
uint8_t e5_9ad8(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	int16_t n5, n6, n7, n8, n9;
	int32_t l;
	uint16_t n1, n2, n3, n4;
	uint8_t k;
	n1 = -((int16_t)b16(p2 + 12));
	n2 = b16(p2 + 10);
	n3 = -((int16_t)b16(p3 + 12));
	n4 = b16(p3 + 10);
	n5 = e5_bd83(n4, n1, 14);
	n6 = e5_bd83(n2, n3, 14);
	n7 = e5_bd83(n2, n4, 14);
	n8 = e5_bd83(n1, n3, 14);
	n9 = e5_be0a(n5, n6);
	if (n9 == 0) {
		k = 0;
	} else {
		k = 1;
		l = add32(n5 * (int16_t)b16(p3 + 2), add32(n8 * (int16_t)b16(p3), sub32(mul32(sub32(0, n8), (int16_t)b16(p2)), n6 * (int16_t)b16(p2 + 2))));
		b16s(p, e5_bec1(div32(sub32(sub32(add32(n7 * (int16_t)b16(p2 + 2), n5 * (int16_t)b16(p2)), n6 * (int16_t)b16(p3)), n7 * (int16_t)b16(p3 + 2)), n9), -0x8000, 0x7FFF));
		b16s(p + 2, e5_bec1(div32(l, n9), -0x8000, 0x7FFF));
	}
	return k;
}

/* E5:9C57 */
void e5_9c57(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint16_t n1, n2;
	n1 = e5_bef6((int16_t)b16(p3 + 8) * (int16_t)b16(p2) - (int16_t)b16(p3 + 6) * (int16_t)b16(p2 + 2), 14);
	b16s(p, n1 + b16(p3));
	n2 = e5_bef6(add32((int16_t)b16(p3 + 6) * (int16_t)b16(p2), (int16_t)b16(p3 + 8) * (int16_t)b16(p2 + 2)), 14);
	b16s(p + 2, n2 + b16(p3 + 2));
}

/* E5:9D5E */
uint8_t e5_9d5e(uint8_t *p, uint8_t *p2, int16_t a, int16_t b, uint16_t c)
{
	int16_t n1, n2;
	uint16_t n3;
	uint8_t k;
	k = 0;
	n1 = e5_bd5d(e5_9a88(p, p2, -((int16_t)b16(p + 8)), b16(p + 6)));
	n2 = e5_bd5d(e5_9a88(p, p2, b16(p + 6), b16(p + 8)));
	n3 = e5_bd5d(e5_bf3c(b16(p2 + 4) - b16(p + 4)));
	if (n1 < a && n2 < b && n3 < c) k = 1;
	return k;
}

/* E5:9DCA */
void e5_9dca(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	b16s(p, e5_9a88(p4, p5, b16(p4 + 6), b16(p4 + 8)));
	b16s(p2, e5_9a88(p4, p5, -((int16_t)b16(p4 + 8)), b16(p4 + 6)));
	b16s(p3, e5_bf3c(b16(p5 + 4) - b16(p4 + 4)));
}

/* E5:9E0D */
void e5_9e0d(uint8_t *p, uint16_t a, uint16_t b, uint16_t c)
{
	uint16_t n1, n2;
	n1 = e5_bd83(a, b, 14);
	b16s(p, n1 + b16(p));
	n2 = e5_bd83(a, c, 14);
	b16s(p + 2, n2 + b16(p + 2));
}

/* E5:9E38 */
uint16_t e5_9e38(int16_t a, int16_t b)
{
	int16_t n1;
	if (a != 0) n1 = f7_a4ad(div32(b * 1024, a));
	else n1 = a;
	return n1;
}

/* E5:9E67 */
uint16_t e5_9e67(uint16_t a, uint16_t b, int16_t c)
{
	uint16_t n1, n2;
	n1 = e5_bd5d(c);
	if (c <= 0) n2 = a - b;
	else n2 = b - a;
	return e5_bd83(e5_bec1((uint32_t)mul32(n1, n2) >> 13, -0x8000, 0x7FFF), 6434, 13);
}

/* E5:9EBF */
uint16_t e5_9ebf(uint16_t a, int16_t b)
{
	int16_t n1;
	n1 = e5_bd83(e5_bec1((uint32_t)((int16_t)e5_bd5d(a) * b) >> 13, -0x8000, 0x7FFF), 6434, 13);
	if ((int16_t)a >> 8 < 0) n1 = -n1;
	return n1;
}

/* E5:9F0F */
uint8_t e5_9f0f(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, int16_t b)
{
	uint8_t f[53];
	int16_t n1, n4, n15;
	uint16_t n2, n3, n5, n6, n7, n8, n9, n10, n11, n12, n13, n14, n16, n17, n18, n19, n20, n21, n22;
	uint32_t l;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9, k10;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12, *q13, *q14, *q15, *q16, *q17;
	n1 = e5_bd78(p2[25]);
	b16s(f + 37, e5_bd5d(b16(p2 + 25)));
	k = 1;
	n2 = 0;
	q1 = p2 + 1;
	b16s(f + 10, 0);
	q2 = p2 + 21;
	n3 = e5_99da(q2, p3);
	n4 = e5_bd5d(n3);
	b16s(f + 12, n4);
	if (a < n4) {
		q3 = p2;
		q4 = p;
		k2 = 15;
		for (;;) {
			b16s(q4, b16(q3));
			if (k2 == 1) break;
			q3 += 2;
			q4 += 2;
			k2--;
		}
		q4[2] = q3[2];
		k = 0;
	}
	if (k == 1) {
		if (b != 1) q5 = p2 + 11;
		else q5 = p2 + 1;
		q1 = q5;
		e5_bcb1(f + 39, q5);
		e5_9c57(f + 27, p4, f + 39);
		n5 = f7_a525(b16(f + 29) - b16(q2 + 2), b16(f + 27) - b16(q2));
		n6 = e5_99da(f + 27, p3);
		if ((int16_t)n3 <= 0) k3 = (uint16_t)(b16(p3 + 8) + 0x4000) >> 8;
		else k3 = (uint16_t)(b16(p3 + 8) + 0xC000) >> 8;
		b16s(f + 10, k3 << 8 | p3[9]);
		l = (uint32_t)((int16_t)b16(f + 12) * 0x4000);
		b16s(f + 51, b16(f + 12) * 0x4000);
		b16s(f + 49, (int32_t)l >> 16);
		b16s(f + 12, udiv32((uint32_t)b32(f + 49), (uint32_t)a));
		n7 = f7_a651(b16(f + 12));
		n8 = e5_bd78(n6 >> 8);
		b16s(f + 12, (int16_t)((int16_t)((int16_t)n8 * n1) * (int16_t)e5_bd78(n3 >> 8)) * (int16_t)-b);
		if ((int16_t)b16(f + 12) <= 0) n9 = b16(f + 10) - n7;
		else n9 = b16(f + 10) + n7;
		n2 = n9;
		if ((int16_t)(n1 * b) <= 0) n10 = n5 - n2;
		else n10 = n2 - n5;
		b16s(f + 10, n10);
		if (n1 <= 0) n11 = b16(p2 + 5) - b16(p2 + 15);
		else n11 = b16(p2 + 15) - b16(p2 + 5);
		if (n11 < b16(f + 10)) {
			q6 = p2;
			q7 = p;
			k4 = 15;
			for (;;) {
				b16s(q7, b16(q6));
				if (k4 == 1) break;
				q6 += 2;
				q7 += 2;
				k4--;
			}
			q7[2] = q6[2];
			k = 0;
		}
	}
	if (k == 1) {
		n12 = f7_a3d1(n2);
		b16s(f + 12, f7_a398(n2));
		n13 = e5_bd83(a, n12, 14);
		b16s(f + 33, n13 + b16(q2));
		n14 = e5_bd83(a, b16(f + 12), 14);
		b16s(f + 35, n14 + b16(q2 + 2));
		n15 = e5_9a35(p3, f + 33, p3 + 10);
		b16s(f + 12, e5_9a35(p3, p3 + 4, p3 + 10));
		if (n15 < 0 || (int16_t)b16(f + 12) < n15) {
			q8 = p2;
			q9 = p;
			k5 = 15;
			for (;;) {
				b16s(q9, b16(q8));
				if (k5 == 1) break;
				q8 += 2;
				q9 += 2;
				k5--;
			}
			q9[2] = q8[2];
			k = 0;
		}
	}
	if (k == 1) {
		if ((int16_t)(b * n1) <= 0) n16 = b16(q1 + 4) - b16(f + 10);
		else n16 = b16(q1 + 4) + b16(f + 10);
		b16s(f + 4, n16);
		if (n1 <= 0) k6 = (uint16_t)(n16 + 0x4000) >> 8;
		else k6 = (uint16_t)(n16 + 0xC000) >> 8;
		b16s(f + 10, k6 << 8 | (uint8_t)n16);
		n17 = f7_a3d1(b16(f + 10));
		b16s(f + 12, f7_a398(b16(f + 10)));
		n18 = e5_bd83(b16(f + 37), n17, 14);
		b16s(f, n18 + b16(q2));
		n19 = e5_bd83(b16(f + 37), b16(f + 12), 14);
		b16s(f + 2, n19 + b16(q2 + 2));
		b16s(f + 6, f7_a3d1(b16(f + 4)));
		b16s(f + 8, f7_a398(b16(f + 4)));
		if (b != 1) {
			q14 = f;
			q15 = p + 1;
			k9 = 5;
			for (;;) {
				b16s(q15, b16(q14));
				if (k9 == 1) break;
				q14 += 2;
				q15 += 2;
				k9--;
			}
			q16 = q1;
			q17 = p + 11;
			k10 = 5;
			for (;;) {
				b16s(q17, b16(q16));
				if (k10 == 1) break;
				q16 += 2;
				q17 += 2;
				k10--;
			}
			p[0] = 2;
			n20 = b16(q2 + 4);
			n21 = b16(q1 + 4);
			n22 = b16(f + 4);
		} else {
			q10 = q1;
			q11 = p + 1;
			k7 = 5;
			for (;;) {
				b16s(q11, b16(q10));
				if (k7 == 1) break;
				q10 += 2;
				q11 += 2;
				k7--;
			}
			q12 = f;
			q13 = p + 11;
			k8 = 5;
			for (;;) {
				b16s(q13, b16(q12));
				if (k8 == 1) break;
				q12 += 2;
				q13 += 2;
				k8--;
			}
			p[0] = 2;
			n20 = b16(q2 + 4);
			n21 = b16(f + 4);
			n22 = b16(q1 + 4);
		}
		b16s(p + 29, e5_9e67(n22, n21, n20));
		b16s(p + 21, b16(q2));
		b16s(p + 23, b16(q2 + 2));
		b16s(p + 25, b16(q2 + 4));
		b16s(p + 27, e5_a56b(b16(p + 25)));
	}
	return k;
}

/* E5:A269 */
uint8_t e5_a269(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, int16_t b, uint16_t c, int16_t d)
{
	uint8_t f[10];
	int16_t n2;
	uint16_t n1, n3, n4, n5, n6, n7, n8, n9, n10, n11, n12, n13, n14, n15, n16, n17, n18, n19, n20;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12, *q13, *q14, *q15;
	k = 1;
	q1 = p2 + 1;
	n1 = 0;
	q2 = p2 + 21;
	n2 = e5_9466(p3, q2);
	if (n2 <= a || b <= n2) {
		q3 = p2;
		q4 = p;
		k2 = 15;
		for (;;) {
			b16s(q4, b16(q3));
			if (k2 == 1) break;
			q3 += 2;
			q4 += 2;
			k2--;
		}
		q4[2] = q3[2];
		k = 0;
	}
	if (k == 1) {
		if (d != 1) q5 = p2 + 11;
		else q5 = p2 + 1;
		q1 = q5;
		if ((uint16_t)(b16(p4 + 4) - b16(p4)) != 0) {
			if ((int16_t)b16(p2 + 25) <= 0) k3 = (uint16_t)(b16(q1 + 4) + 0x4000) >> 8;
			else k3 = (uint16_t)(b16(q1 + 4) + 0xC000) >> 8;
		} else if ((int8_t)p4[0] >= 0) k3 = q1[4];
		else k3 = (uint16_t)(b16(q1 + 4) + 0x8000) >> 8;
		n3 = k3 << 8 | q1[5];
		n4 = f7_a525(b16(p3 + 2) - b16(q2 + 2), b16(p3) - b16(q2));
		n5 = f7_a651(udiv32((uint32_t)((int16_t)e5_bd5d(c) * 0x4000), (uint32_t)n2));
		if ((int16_t)b16(p2 + 25) <= 0) n6 = n3 - n5;
		else n6 = n3 + n5;
		n7 = n6;
		if ((int16_t)((int16_t)b16(p2 + 25) * d) <= 0) n8 = n7 - n4;
		else n8 = n4 - n7;
		n1 = n8;
		if ((int16_t)b16(p2 + 25) <= 0) n9 = b16(p2 + 5) - b16(p2 + 15);
		else n9 = b16(p2 + 15) - b16(p2 + 5);
		if (n9 < n1) {
			q6 = p2;
			q7 = p;
			k4 = 15;
			for (;;) {
				b16s(q7, b16(q6));
				if (k4 == 1) break;
				q6 += 2;
				q7 += 2;
				k4--;
			}
			q7[2] = q6[2];
			k = 0;
		}
	}
	if (k == 1) {
		if ((int16_t)((int16_t)b16(p2 + 25) * d) <= 0) n10 = b16(q1 + 4) - n1;
		else n10 = b16(q1 + 4) + n1;
		b16s(f + 4, n10);
		if ((int16_t)b16(p2 + 25) <= 0) {
			n11 = b16(p2 + 25);
			k5 = (uint16_t)(n10 + 0x4000) >> 8;
		} else {
			n11 = b16(p2 + 25);
			k5 = (uint16_t)(n10 + 0xC000) >> 8;
		}
		n12 = k5 << 8 | (uint8_t)n10;
		n13 = e5_bd5d(n11);
		n14 = f7_a3d1(n12);
		n15 = f7_a398(n12);
		n16 = e5_bd83(n13, n14, 14);
		b16s(f, n16 + b16(q2));
		n17 = e5_bd83(n13, n15, 14);
		b16s(f + 2, n17 + b16(q2 + 2));
		b16s(f + 6, f7_a3d1(b16(f + 4)));
		b16s(f + 8, f7_a398(b16(f + 4)));
		if (d != 1) {
			q12 = f;
			q13 = p + 1;
			k8 = 5;
			for (;;) {
				b16s(q13, b16(q12));
				if (k8 == 1) break;
				q12 += 2;
				q13 += 2;
				k8--;
			}
			q14 = q1;
			q15 = p + 11;
			k9 = 5;
			for (;;) {
				b16s(q15, b16(q14));
				if (k9 == 1) break;
				q14 += 2;
				q15 += 2;
				k9--;
			}
			p[0] = 2;
			n18 = b16(q2 + 4);
			n19 = b16(q1 + 4);
			n20 = b16(f + 4);
		} else {
			q8 = q1;
			q9 = p + 1;
			k6 = 5;
			for (;;) {
				b16s(q9, b16(q8));
				if (k6 == 1) break;
				q8 += 2;
				q9 += 2;
				k6--;
			}
			q10 = f;
			q11 = p + 11;
			k7 = 5;
			for (;;) {
				b16s(q11, b16(q10));
				if (k7 == 1) break;
				q10 += 2;
				q11 += 2;
				k7--;
			}
			p[0] = 2;
			n18 = b16(q2 + 4);
			n19 = b16(f + 4);
			n20 = b16(q1 + 4);
		}
		b16s(p + 29, e5_9e67(n20, n19, n18));
		b16s(p + 21, b16(q2));
		b16s(p + 23, b16(q2 + 2));
		b16s(p + 25, b16(q2 + 4));
		b16s(p + 27, e5_a56b(b16(p + 25)));
	}
	return k;
}

/* E5:A4F1 */
uint16_t e5_a4f1(uint8_t *p, uint16_t a)
{
	int16_t n1;
	n1 = a - b16(p + 2);
	return f7_a247(add32((int16_t)b16(p) * (int16_t)b16(p), n1 * n1));
}

/* E5:A52B */
void e5_a52b(uint8_t *p, uint8_t *p2, uint16_t a)
{
	uint16_t n1, n2;
	n1 = e5_bd83(a, b16(p2 + 6), 14);
	n2 = e5_bd83(a, b16(p2 + 8), 14);
	b16s(p, b16(p2) - n2);
	b16s(p + 2, b16(p2 + 2) + n1);
	b16s(p + 4, a);
}

/* E5:A56B */
uint16_t e5_a56b(int16_t a)
{
	int16_t n1, n2;
	uint16_t n3, n4;
	if (a != 0) {
		if (a <= 0) {
			n2 = -a;
			n3 = -1;
		} else {
			n2 = a;
			n3 = 1;
		}
		n4 = n3;
		if (n2 != (int16_t)kw(0x105A)) {
			ksw(0x1058, div32(0x4000000, n2));
			ksw(0x105A, n2);
		}
		n1 = (int16_t)n4 * (int16_t)kw(0x1058);
	} else {
		n1 = a;
	}
	return n1;
}

/* E5:A5B3 */
uint8_t e5_a5b3(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint8_t f[15];
	int16_t n1, n2, n3, n4, n5;
	uint16_t n6, n7;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4, *q5;
	n1 = e5_bd5d(e5_bf3c(b16(p2 + 4) - b16(p3 + 4)));
	if (n1 < (int16_t)b16(p4 + 16)) {
		b16s(f + 11, -((int16_t)b16(p2 + 8)));
		b16s(f + 13, b16(p2 + 6));
		n2 = e5_bd5d(e5_9a35(p2, p3, f + 11));
		if (n2 < (int16_t)b16(p4 + 18)) {
			n3 = e5_9a35(p2, p3, p2 + 6);
			if ((int16_t)b16(p4 + 8) <= n3) n4 = n3;
			else n4 = b16(p4 + 8);
			n5 = n4;
			n6 = e5_bd83(b16(p2 + 6), n5, 14);
			b16s(f, n6 + b16(p2));
			n7 = e5_bd83(b16(p2 + 8), n5, 14);
			b16s(f + 2, n7 + b16(p2 + 2));
			b16s(f + 4, b16(p2 + 4));
			b16s(f + 6, b16(p2 + 6));
			b16s(f + 8, b16(p2 + 8));
			p[1] = 1;
			p[0] = 1;
			f[10] = 1;
			q1 = p + 2;
			q2 = p2;
			q3 = q1 + 1;
			k = 5;
			for (;;) {
				b16s(q3, b16(q2));
				if (k == 1) break;
				q2 += 2;
				q3 += 2;
				k--;
			}
			q4 = f;
			q5 = q1 + 11;
			k2 = 5;
			for (;;) {
				b16s(q5, b16(q4));
				if (k2 == 1) break;
				q4 += 2;
				q5 += 2;
				k2--;
			}
			q1[0] = 1;
			b16s(q1 + 29, e5_bd5d(n5));
			b32s(q1 + 21, 0);
			b32s(q1 + 25, 0);
			return f[10];
		}
	}
	p[1] = 0;
	p[0] = 1;
	f[10] = 0;
	return f[10];
}

/* E5:A6BD */
void e5_a6bd(uint8_t *p, uint8_t *p2, uint16_t a, uint8_t *p3, int16_t b)
{
	uint8_t f[22];
	int16_t n1;
	uint16_t n2, n3, n4, n5;
	uint8_t k, k2, k3, k4, k5;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9;
	n1 = b16(p3);
	if (b <= 0) n2 = b16(p2 + 4) - a;
	else n2 = a - b16(p2 + 4);
	b16s(f + 10, n2);
	if (n2 >= 0x8000) {
		b16s(f + 12, -n1);
		k = (uint16_t)(a + 0x4000) >> 8;
	} else {
		b16s(f + 12, n1);
		k = (uint16_t)(a + 0xC000) >> 8;
	}
	b16s(f + 10, k << 8 | (uint8_t)a);
	b16s(f + 18, e5_bd83(b16(f + 12), b16(p2 + 6), 14));
	b16s(f + 20, e5_bd83(b16(f + 12), b16(p2 + 8), 14));
	b16s(f + 14, b16(p2) - b16(f + 20));
	b16s(f + 16, b16(p2 + 2) + b16(f + 18));
	b16s(f + 18, f7_a3d1(b16(f + 10)));
	b16s(f + 10, f7_a398(b16(f + 10)));
	b16s(f + 20, e5_bd83(n1, b16(f + 18), 14));
	b16s(f + 18, e5_bd83(n1, b16(f + 10), 14));
	b16s(f, b16(f + 14) + b16(f + 20));
	b16s(f + 2, b16(f + 16) + b16(f + 18));
	b16s(f + 4, a);
	b16s(f + 6, f7_a3d1(a));
	b16s(f + 8, f7_a398(a));
	p[1] = 1;
	if (b <= 0) {
		p[0] = 255;
		q1 = p + 2;
		q6 = f;
		q7 = q1 + 1;
		k4 = 5;
		for (;;) {
			b16s(q7, b16(q6));
			if (k4 == 1) break;
			q6 += 2;
			q7 += 2;
			k4--;
		}
		q8 = p2;
		q9 = q1 + 11;
		k5 = 5;
		for (;;) {
			b16s(q9, b16(q8));
			if (k5 == 1) break;
			q8 += 2;
			q9 += 2;
			k5--;
		}
		q1[0] = 2;
		n3 = b16(f + 12);
		n4 = b16(p2 + 4);
		n5 = b16(f + 4);
	} else {
		p[0] = 1;
		q1 = p + 2;
		q2 = p2;
		q3 = q1 + 1;
		k2 = 5;
		for (;;) {
			b16s(q3, b16(q2));
			if (k2 == 1) break;
			q2 += 2;
			q3 += 2;
			k2--;
		}
		q4 = f;
		q5 = q1 + 11;
		k3 = 5;
		for (;;) {
			b16s(q5, b16(q4));
			if (k3 == 1) break;
			q4 += 2;
			q5 += 2;
			k3--;
		}
		q1[0] = 2;
		n3 = b16(f + 12);
		n4 = b16(f + 4);
		n5 = b16(p2 + 4);
	}
	b16s(q1 + 29, e5_9e67(n5, n4, n3));
	b16s(q1 + 21, b16(f + 14));
	b16s(q1 + 23, b16(f + 16));
	b16s(q1 + 25, b16(f + 12));
	b16s(q1 + 27, e5_a56b(b16(q1 + 25)));
}

/* E5:AB61 */
uint8_t e5_ab61(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t a)
{
	uint8_t f[69];
	int16_t n1, n3, n4, n5, n6, n7, n8, n12;
	uint16_t n2, n9, n10, n11, n13, n14, n15, n16, n17, n18, n19, n20, n21, n22, n23, n24, n25, n26, n27, n28, n29, n30, n31, n32, n33, n34, n35;
	uint32_t l;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12, *q13, *q14, *q15;
	b16s(f + 46, 0);
	b16s(f + 16, 0);
	b16s(f + 50, 0);
	n1 = b16(p4);
	f[52] = 1;
	if (a != 1) n2 = -1;
	else n2 = 1;
	n3 = n2;
	if (a != 1) n4 = n1;
	else n4 = -n1;
	e5_a52b(f + 59, p3, n4);
	b16s(f + 48, e5_9a88(p2, f + 59, -((int16_t)b16(p2 + 8)), b16(p2 + 6)));
	b16s(f + 18, (int16_t)(n3 * b16(f + 48)) + n1);
	if ((int16_t)e5_bf3c(b16(p3 + 4) - b16(p2 + 4)) >> 8 >= 0) {
		n5 = e5_bf3c(b16(p3 + 4) - b16(p2 + 4));
	} else if (e5_bf3c(b16(p3 + 4) - b16(p2 + 4)) != 0x8000) n5 = -((int16_t)e5_bf3c(b16(p3 + 4) - b16(p2 + 4)));
	else n5 = 0x7FFF;
	b16s(f + 48, n5);
	if ((int16_t)b16(p4 + 22) <= n5 || (int16_t)b16(p4 + 24) <= (int16_t)b16(f + 18) || (int16_t)b16(f + 18) <= 0) n6 = n1;
	else n6 = n1 * 2;
	b16s(f + 44, n6);
	if ((int16_t)b16(p4 + 24) <= (int16_t)b16(f + 18) || (int16_t)b16(f + 18) <= 0) n7 = n1;
	else n7 = n1 * 2;
	n8 = n7;
	if (a != 1) n9 = b16(f + 44);
	else n9 = -((int16_t)b16(f + 44));
	e5_a52b(f + 10, p3, n9);
	b16s(f + 22, e5_bd83(n3 * n8, b16(p2 + 6), 14));
	n10 = e5_bd83(n3 * n8, b16(p2 + 8), 14);
	b16s(f + 65, b16(p2) - n10);
	b16s(f + 67, b16(p2 + 2) + b16(f + 22));
	n11 = e5_9a88(f + 65, f + 10, -((int16_t)b16(p2 + 8)), b16(p2 + 6));
	b16s(f + 53, n11);
	n12 = e5_bd5d(n11);
	n13 = e5_9a88(p2, f + 10, b16(p2 + 6), b16(p2 + 8));
	b16s(f + 18, n13);
	b16s(f + 48, e5_bd5d(n13));
	b16s(f + 20, n8 + b16(f + 44));
	if (n12 < (int16_t)b16(f + 20)) {
		b16s(f + 57, n12 * 0x4000);
		b16s(f + 55, n12 * 0x4000 >> 16);
		b16s(f + 16, udiv32((uint32_t)b32(f + 55), (uint32_t)(int16_t)b16(f + 20)));
		n14 = f7_a651(b16(f + 16));
		b16s(f + 22, f7_a398(n14));
		b16s(f + 22, e5_bd83(b16(f + 20), b16(f + 22), 14));
		n15 = e5_9a35(p2, f + 10, p2 + 6);
		b16s(f + 16, n15);
		b16s(f + 50, n15 - b16(f + 22));
		if ((int16_t)b16(f + 50) <= 0) {
			l = (uint32_t)((int16_t)b16(f + 48) * 0x4000);
			b16s(f + 57, b16(f + 48) * 0x4000);
			b16s(f + 55, (int32_t)l >> 16);
			b16s(f + 16, udiv32((uint32_t)b32(f + 55), (uint32_t)(int16_t)b16(f + 20)));
			n16 = f7_a61d(b16(f + 16));
		} else {
			n16 = n14;
		}
		b16s(f + 16, n16);
		if ((int16_t)b16(f + 53) <= 0) n17 = b16(p2 + 4) + b16(f + 16) + 0x4000;
		else n17 = b16(p2 + 4) - b16(f + 16) + 0xC000;
		b16s(f + 46, n17);
		if ((int16_t)b16(f + 14) <= 0) {
			q1 = p2;
			k = (uint16_t)(n17 + 0xC000) >> 8;
		} else {
			q1 = p2;
			k = (uint16_t)(n17 + 0x4000) >> 8;
		}
		b16s(f + 28, k << 8 | (uint8_t)n17);
		if (n3 <= 0) {
			n18 = b16(q1 + 4) - b16(f + 28);
			n19 = b16(p3 + 4) - b16(f + 28);
		} else {
			n18 = b16(f + 28) - b16(q1 + 4);
			n19 = b16(f + 28) - b16(p3 + 4);
		}
		b16s(f + 22, n19);
		if (n18 > 0x8000) f[52] = 0;
		if (b16(f + 22) <= 0x8000) goto L1;
	}
	f[52] = 0;
L1:;
	if (f[52] == 1) {
		n20 = f7_a3d1(b16(f + 46));
		n21 = f7_a398(b16(f + 46));
		b16s(f + 22, e5_bd83(b16(f + 44), n20, 14));
		n22 = e5_bd83(b16(f + 44), n21, 14);
		b16s(f + 24, b16(f + 10) + b16(f + 22));
		b16s(f + 26, b16(f + 12) + n22);
		e5_bcce(f + 24);
		if ((int16_t)b16(f + 50) <= 0) {
			n25 = f7_a3d1(b16(f + 16));
			b16s(f + 20, e5_bd83(b16(f + 20), n25, 14));
			b16s(f + 4, n3 * n8);
			if ((int8_t)f[53] >= 0) {
				b16s(f, b16(f + 10));
				n30 = e5_bd83(b16(f + 20), b16(p2 + 8), 14);
				b16s(f, n30 + b16(f));
				n31 = e5_bd83(b16(f + 18), b16(p2 + 6), 14);
				b16s(f, b16(f) - n31);
				b16s(f + 2, b16(f + 12));
				n32 = e5_bd83(b16(f + 20), b16(p2 + 6), 14);
				n29 = b16(f + 2) - n32;
			} else {
				b16s(f, b16(f + 10));
				n26 = e5_bd83(b16(f + 20), b16(p2 + 8), 14);
				b16s(f, b16(f) - n26);
				n27 = e5_bd83(b16(f + 18), b16(p2 + 6), 14);
				b16s(f, b16(f) - n27);
				b16s(f + 2, b16(f + 12));
				n28 = e5_bd83(b16(f + 20), b16(p2 + 6), 14);
				n29 = n28 + b16(f + 2);
			}
			b16s(f + 2, n29);
			n33 = e5_bd83(b16(f + 18), b16(p2 + 8), 14);
			b16s(f + 2, b16(f + 2) - n33);
			q4 = p2;
			q5 = f + 34;
			k3 = 5;
			for (;;) {
				b16s(q5, b16(q4));
				if (k3 == 1) break;
				q4 += 2;
				q5 += 2;
				k3--;
			}
			n34 = e5_bd83(n8 * n3, b16(p2 + 8), 14);
			b16s(f + 34, n34 + b16(f));
			n35 = e5_bd83(n8 * n3, b16(p2 + 6), 14);
			b16s(f + 36, b16(f + 2) - n35);
		} else {
			q2 = p2;
			q3 = f + 34;
			k2 = 5;
			for (;;) {
				b16s(q3, b16(q2));
				if (k2 == 1) break;
				q2 += 2;
				q3 += 2;
				k2--;
			}
			n23 = e5_bd83(b16(f + 50), b16(p2 + 6), 14);
			b16s(f + 34, n23 + b16(f + 34));
			n24 = e5_bd83(b16(f + 50), b16(p2 + 8), 14);
			b16s(f + 36, n24 + b16(f + 36));
			e5_a52b(f, f + 34, n3 * n8);
		}
		p[1] = 2;
		p[0] = 1;
		q6 = p + 2;
		q7 = f + 34;
		q8 = q6 + 1;
		k4 = 5;
		for (;;) {
			b16s(q8, b16(q7));
			if (k4 == 1) break;
			q7 += 2;
			q8 += 2;
			k4--;
		}
		q9 = f + 24;
		q10 = q6 + 11;
		k5 = 5;
		for (;;) {
			b16s(q10, b16(q9));
			if (k5 == 1) break;
			q9 += 2;
			q10 += 2;
			k5--;
		}
		q6[0] = 2;
		b16s(q6 + 21, b16(f));
		b16s(q6 + 23, b16(f + 2));
		b16s(q6 + 25, b16(f + 4));
		b16s(q6 + 29, e5_9e67(b16(q6 + 5), b16(q6 + 15), b16(q6 + 25)));
		b16s(q6 + 27, e5_a56b(b16(q6 + 25)));
		q11 = p + 33;
		q12 = q6 + 11;
		q13 = q11 + 1;
		k6 = 5;
		for (;;) {
			b16s(q13, b16(q12));
			if (k6 == 1) break;
			q12 += 2;
			q13 += 2;
			k6--;
		}
		q14 = p3;
		q15 = q11 + 11;
		k7 = 5;
		for (;;) {
			b16s(q15, b16(q14));
			if (k7 == 1) break;
			q14 += 2;
			q15 += 2;
			k7--;
		}
		q11[0] = 2;
		b16s(q11 + 21, b16(f + 10));
		b16s(q11 + 23, b16(f + 12));
		b16s(q11 + 25, b16(f + 14));
		b16s(q11 + 29, e5_9e67(b16(q11 + 5), b16(q11 + 15), b16(q11 + 25)));
		b16s(q11 + 27, e5_a56b(b16(q11 + 25)));
	}
	return f[52];
}

/* E5:B0AD */
void e5_b0ad(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t a)
{
	uint8_t f[57];
	int16_t n1, n3, n5, n6, n7, n8, n12, n13;
	uint16_t n2, n4, n9, n10, n11, n14, n15, n16, n17, n18, n19, n20, n21, n22, n23, n24, n25, n26;
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12, *q13;
	f[36] = 1;
	b16s(f + 20, 0);
	b16s(f + 34, 0);
	n1 = b16(p4);
	if (a != 1) n2 = 1;
	else n2 = -1;
	b16s(f + 22, n2);
	if (a != 1) n3 = -n1;
	else n3 = n1;
	e5_a52b(f + 43, p2, n3);
	n4 = e5_9a88(p3, f + 43, -((int16_t)b16(p3 + 8)), b16(p3 + 6));
	b16s(f + 16, (int16_t)((int16_t)b16(f + 22) * (int16_t)n4) + n1);
	if ((int16_t)e5_bf3c(b16(p3 + 4) - b16(p2 + 4)) >> 8 >= 0) {
		n5 = e5_bf3c(b16(p3 + 4) - b16(p2 + 4));
	} else if (e5_bf3c(b16(p3 + 4) - b16(p2 + 4)) != 0x8000) n5 = -((int16_t)e5_bf3c(b16(p3 + 4) - b16(p2 + 4)));
	else n5 = 0x7FFF;
	if ((int16_t)b16(p4 + 22) <= n5 || (int16_t)b16(p4 + 24) <= (int16_t)b16(f + 16) || (int16_t)b16(f + 16) <= 0) n6 = n1;
	else n6 = n1 * 2;
	b16s(f + 18, n6);
	if ((int16_t)b16(p4 + 24) <= (int16_t)b16(f + 16) || (int16_t)b16(f + 16) <= 0) n7 = n1;
	else n7 = n1 * 2;
	n8 = n7;
	if (a != 1) n9 = -((int16_t)b16(f + 18));
	else n9 = b16(f + 18);
	e5_a52b(f + 10, p2, n9);
	n10 = e5_bd83(b16(f + 22) * n8, b16(p3 + 6), 14);
	n11 = e5_bd83(b16(f + 22) * n8, b16(p3 + 8), 14);
	b16s(f + 49, b16(p3) - n11);
	b16s(f + 51, b16(p3 + 2) + n10);
	n12 = e5_9a88(f + 49, f + 10, -((int16_t)b16(p3 + 8)), b16(p3 + 6));
	n13 = e5_bd5d(n12);
	b16s(f + 16, b16(f + 18) + n8);
	if (n13 < (int16_t)b16(f + 16)) {
		b16s(f + 55, n13 * 0x4000);
		b16s(f + 53, n13 * 0x4000 >> 16);
		b16s(f + 34, f7_a651(udiv32((uint32_t)b32(f + 53), (uint32_t)(int16_t)b16(f + 16))));
		if (n12 <= 0) n14 = b16(p3 + 4) - b16(f + 34) + 0x4000;
		else n14 = b16(p3 + 4) + b16(f + 34) + 0xC000;
		b16s(f + 20, n14);
		if ((int16_t)b16(f + 14) <= 0) k = (uint16_t)(n14 + 0xC000) >> 8;
		else k = (uint16_t)(n14 + 0x4000) >> 8;
		b16s(f + 4, k << 8 | (uint8_t)n14);
		if ((int16_t)b16(f + 22) >= 0) {
			n15 = b16(p2 + 4) - b16(f + 4);
			n16 = b16(p3 + 4) - b16(f + 4);
		} else {
			n15 = b16(f + 4) - b16(p2 + 4);
			n16 = b16(f + 4) - b16(p3 + 4);
		}
		n17 = n16;
		if (n15 > 0x8000) f[36] = 0;
		if (n17 <= 0x8000) goto L1;
	}
	f[36] = 0;
L1:;
	if (f[36] == 1) {
		n18 = f7_a3d1(b16(f + 20));
		n19 = f7_a398(b16(f + 20));
		n20 = e5_bd83(b16(f + 18), n18, 14);
		n21 = e5_bd83(b16(f + 18), n19, 14);
		b16s(f, b16(f + 10) + n20);
		b16s(f + 2, b16(f + 12) + n21);
		e5_bcce(f);
		n22 = f7_a398(b16(f + 34));
		n23 = e5_bd83(b16(f + 16), n22, 14);
		n24 = e5_9a35(p3, f + 10, p3 + 6) + n23;
		q1 = p3;
		q2 = f + 24;
		k2 = 5;
		for (;;) {
			b16s(q2, b16(q1));
			if (k2 == 1) break;
			q1 += 2;
			q2 += 2;
			k2--;
		}
		n25 = e5_bd83(n24, b16(p3 + 6), 14);
		b16s(f + 24, n25 + b16(f + 24));
		n26 = e5_bd83(n24, b16(p3 + 8), 14);
		b16s(f + 26, n26 + b16(f + 26));
		e5_a52b(f + 37, f + 24, b16(f + 22) * n8);
		p[1] = 2;
		p[0] = 1;
		q3 = p + 2;
		q4 = p2;
		q5 = q3 + 1;
		k3 = 5;
		for (;;) {
			b16s(q5, b16(q4));
			if (k3 == 1) break;
			q4 += 2;
			q5 += 2;
			k3--;
		}
		q6 = f;
		q7 = q3 + 11;
		k4 = 5;
		for (;;) {
			b16s(q7, b16(q6));
			if (k4 == 1) break;
			q6 += 2;
			q7 += 2;
			k4--;
		}
		q3[0] = 2;
		b16s(q3 + 29, e5_9e67(b16(p2 + 4), b16(f + 4), b16(f + 14)));
		b16s(q3 + 21, b16(f + 10));
		b16s(q3 + 23, b16(f + 12));
		b16s(q3 + 25, b16(f + 14));
		b16s(q3 + 27, e5_a56b(b16(q3 + 25)));
		q8 = q3;
		q9 = p + 33;
		q10 = q8 + 11;
		q11 = q9 + 1;
		k5 = 5;
		for (;;) {
			b16s(q11, b16(q10));
			if (k5 == 1) break;
			q10 += 2;
			q11 += 2;
			k5--;
		}
		q12 = f + 24;
		q13 = q9 + 11;
		k6 = 5;
		for (;;) {
			b16s(q13, b16(q12));
			if (k6 == 1) break;
			q12 += 2;
			q13 += 2;
			k6--;
		}
		q9[0] = 2;
		b16s(q9 + 29, e5_9e67(b16(q8 + 15), b16(f + 28), b16(f + 41)));
		b16s(q9 + 21, b16(f + 37));
		b16s(q9 + 23, b16(f + 39));
		b16s(q9 + 25, b16(f + 41));
		b16s(q9 + 27, e5_a56b(b16(q9 + 25)));
	}
}

/* E5:B468 */
uint8_t e5_b468(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint8_t *p4)
{
	uint8_t f[53];
	int16_t n1, n6, n8, n13, n14, n16, n18, n25, n26, n27;
	uint16_t n2, n3, n4, n5, n7, n9, n10, n11, n12, n15, n17, n19, n20, n21, n22, n23, n24, n28, n29;
	uint32_t l, l2, l3, l4;
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	k = 1;
	b32s(f, 0);
	b32s(f + 16, 0);
	b32s(f + 20, 0);
	n1 = b16(p4);
	n2 = b16(p3) - b16(p2);
	l = (uint32_t)((int16_t)b16(p2 + 6) * (int16_t)((int16_t)b16(p3 + 2) - (int16_t)b16(p2 + 2)));
	if (((uint8_t)~((int16_t)((int16_t)b16(p2 + 8) * (int16_t)n2) >> 8) << 8 | (uint8_t)~((int8_t)p2[9] * (int8_t)n2)) != 0xFFFF) l2 = (uint32_t)(int32_t)((uint32_t)(uint16_t)~((int16_t)b16(p2 + 8) * (int16_t)n2 >> 16) << 16 | (uint16_t)(((uint8_t)~((int16_t)((int16_t)b16(p2 + 8) * (int16_t)n2) >> 8) << 8 | (uint8_t)~((int8_t)p2[9] * (int8_t)n2)) + 1));
	else l2 = (uint32_t)(int32_t)((uint32_t)(uint16_t)(~((int16_t)b16(p2 + 8) * (int16_t)n2 >> 16) + 1) << 16 | (uint16_t)(((uint8_t)~((int16_t)((int16_t)b16(p2 + 8) * (int16_t)n2) >> 8) << 8 | (uint8_t)~((int8_t)p2[9] * (int8_t)n2)) + 1));
	b16s(f + 10, (int16_t)l2 + (int16_t)l);
	b16s(f + 8, add32((int32_t)l2, (int32_t)l) >> 16);
	if (b32(f + 8) <= 0) n3 = -1;
	else n3 = 1;
	n4 = n3;
	b16s(f + 24, b16(p2));
	b16s(f + 26, b16(p2 + 2));
	b16s(f + 34, b16(p2 + 6));
	b16s(f + 36, b16(p2 + 8));
	b32s(f + 28, 0);
	b16s(f + 38, b16(p3));
	b16s(f + 40, b16(p3 + 2));
	b16s(f + 48, b16(p3 + 6));
	b16s(f + 50, b16(p3 + 8));
	b32s(f + 42, 0);
	f[52] = e5_9ad8(f + 12, f + 24, f + 38);
	k2 = f[52];
	b16s(f + 6, 0);
	n5 = 0;
	n6 = 0;
	n7 = 0;
	if (k2 == 1) {
		n8 = e5_9a35(f + 12, p3, p3 + 6);
		b16s(f + 6, n8);
		if (n8 >= 0) goto L1;
	}
	k = 0;
L1:;
	if (k == 1) {
		n7 = b16(p3 + 4) - b16(p2 + 4);
		if ((int16_t)e5_bf3c(n7) >> 8 >= 0) {
			n9 = e5_bf3c(n7);
		} else if (e5_bf3c(n7) != 0x8000) n9 = -((int16_t)e5_bf3c(n7));
		else n9 = 0x7FFF;
		n10 = n9;
		n11 = f7_a425(n9 >> 1);
		if (n11 != 0) n12 = n11;
		else n12 = 1;
		n13 = n12;
		if (b16(p4 + 22) <= n10) {
			b16s(f + 4, n1);
			n5 = n4 * n1;
			n17 = e5_bd83(n13, b16(f + 4), 10);
			n6 = n17;
			n16 = n17;
		} else {
			if ((int16_t)b16(f + 6) >= 0) {
				n15 = b16(f + 6);
			} else {
				if (b16(f + 6) == 0x8000) {
					n14 = 0x7FFF;
					goto L2;
				}
				n15 = -((int16_t)b16(f + 6));
			}
			n14 = n15;
L2:;
			n6 = n14;
			b16s(f + 10, n14 * 1024);
			b16s(f + 8, n14 * 1024 >> 16);
			l3 = (uint32_t)n13;
			l4 = udiv32((uint32_t)b32(f + 8), l3);
			b16s(f + 10, udiv32((uint32_t)b32(f + 8), l3));
			b16s(f + 8, (int32_t)l4 >> 16);
			b16s(f + 4, e5_bec1(b32(f + 8), -0x8000, 0x7FFF));
			if ((int16_t)(n1 * 2) < (int16_t)b16(f + 4)) {
				b16s(f + 4, n1 * 2);
				n6 = e5_bd83(n13, b16(f + 4), 10);
			}
			if ((int16_t)e5_9a35(p2, f + 12, p2 + 6) < n6) {
				b16s(f + 4, n1);
				n6 = e5_bd83(n13, b16(f + 4), 10);
			}
			n5 = (int16_t)n4 * (int16_t)b16(f + 4);
			n16 = n6;
		}
		n18 = e5_be0a(b16(f + 6), n16);
		if ((int16_t)b16(f + 6) < n6 || a <= n18) k3 = 0;
		else k3 = 1;
		k = k3;
	}
	if (k == 1) {
		n19 = e5_bd83(n6, b16(p2 + 6), 14);
		n20 = e5_bd83(n6, b16(p2 + 8), 14);
		b16s(f, b16(f + 12) - n19);
		b16s(f + 2, b16(f + 14) - n20);
		n21 = e5_bd83(n6, b16(p3 + 6), 14);
		n22 = e5_bd83(n6, b16(p3 + 8), 14);
		b16s(f + 16, b16(f + 12) + n21);
		b16s(f + 18, b16(f + 14) + n22);
		n23 = e5_bd83(n5, b16(p2 + 6), 14);
		n24 = e5_bd83(n5, b16(p2 + 8), 14);
		b16s(f + 20, b16(f) - n24);
		b16s(f + 22, b16(f + 2) + n23);
		n25 = e5_9a35(p2, f, p2 + 6);
		if (n25 < 0) {
			n26 = f7_a3d1(n7);
			if (n26 == 0) {
				n27 = 0;
				spas_bgnd(0x797792u);
			} else {
				b16s(f + 10, (0 - n25) * 0x4000);
				b16s(f + 8, (int16_t)(0 - n25) * 0x4000 >> 16);
				n27 = div32(b32(f + 8), n26);
			}
			n28 = e5_bd83(n27, b16(p3 + 6), 14);
			n29 = e5_bd83(n27, b16(p3 + 8), 14);
			b16s(f + 20, b16(f + 20) + n28);
			b16s(f + 22, b16(f + 22) + n29);
			b16s(f, b16(f) + n28);
			b16s(f + 2, b16(f + 2) + n29);
			b16s(f + 16, b16(f + 16) + n28);
			b16s(f + 18, b16(f + 18) + n29);
			if ((int16_t)b16(f + 6) < (int16_t)(n6 + n27)) k = 0;
		}
	}
	if (k != 1) {
		p[1] = 0;
		p[0] = 1;
		k4 = 0;
	} else {
		p[1] = 2;
		p[0] = 1;
		k4 = 1;
		q1 = p + 2;
		b16s(q1 + 1, b16(f));
		b16s(q1 + 3, b16(f + 2));
		b16s(q1 + 7, b16(p2 + 6));
		b16s(q1 + 9, b16(p2 + 8));
		b16s(q1 + 5, b16(p2 + 4));
		b16s(q1 + 11, b16(f + 16));
		b16s(q1 + 13, b16(f + 18));
		b16s(q1 + 17, b16(p3 + 6));
		b16s(q1 + 19, b16(p3 + 8));
		b16s(q1 + 15, b16(p3 + 4));
		q1[0] = 2;
		b16s(q1 + 29, e5_9e67(b16(q1 + 5), b16(q1 + 15), n5));
		b16s(q1 + 21, b16(f + 20));
		b16s(q1 + 23, b16(f + 22));
		b16s(q1 + 25, n5);
		b16s(q1 + 27, e5_a56b(n5));
		q2 = p + 33;
		q3 = q1 + 11;
		q4 = q2 + 1;
		k5 = 5;
		for (;;) {
			b16s(q4, b16(q3));
			if (k5 == 1) break;
			q3 += 2;
			q4 += 2;
			k5--;
		}
		q5 = p3;
		q6 = q2 + 11;
		k6 = 5;
		for (;;) {
			b16s(q6, b16(q5));
			if (k6 == 1) break;
			q5 += 2;
			q6 += 2;
			k6--;
		}
		q2[0] = 1;
		b16s(q2 + 29, e5_bd5d(e5_bc9f(b16(q2 + 1), b16(q2 + 3), b16(q2 + 11), b16(q2 + 13), b16(q2 + 7), b16(q2 + 9))));
		b32s(q2 + 21, 0);
		b16s(q2 + 25, 0);
		b16s(q2 + 27, e5_a56b(0));
	}
	return k4;
}

/* E5:B912 */
uint8_t e5_b912(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint8_t *p4)
{
	uint8_t f[49];
	int16_t n1, n5, n6, n9, n12, n13, n14, n15, n16, n18, n20;
	uint16_t n2, n3, n4, n7, n8, n10, n11, n17, n19, n21, n22, n23, n24, n25, n26;
	uint32_t l, l2, l3, l4;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	k = 1;
	n1 = b16(p4);
	n2 = b16(p2) - b16(p3);
	l = (uint32_t)((int16_t)b16(p3 + 6) * (int16_t)((int16_t)b16(p2 + 2) - (int16_t)b16(p3 + 2)));
	if (((uint8_t)~((int16_t)((int16_t)b16(p3 + 8) * (int16_t)n2) >> 8) << 8 | (uint8_t)~((int8_t)p3[9] * (int8_t)n2)) != 0xFFFF) l2 = (uint32_t)(int32_t)((uint32_t)(uint16_t)~((int16_t)b16(p3 + 8) * (int16_t)n2 >> 16) << 16 | (uint16_t)(((uint8_t)~((int16_t)((int16_t)b16(p3 + 8) * (int16_t)n2) >> 8) << 8 | (uint8_t)~((int8_t)p3[9] * (int8_t)n2)) + 1));
	else l2 = (uint32_t)(int32_t)((uint32_t)(uint16_t)(~((int16_t)b16(p3 + 8) * (int16_t)n2 >> 16) + 1) << 16 | (uint16_t)(((uint8_t)~((int16_t)((int16_t)b16(p3 + 8) * (int16_t)n2) >> 8) << 8 | (uint8_t)~((int8_t)p3[9] * (int8_t)n2)) + 1));
	b16s(f + 6, (int16_t)l2 + (int16_t)l);
	b16s(f + 4, add32((int32_t)l2, (int32_t)l) >> 16);
	if (b32(f + 4) <= 0) n3 = -1;
	else n3 = 1;
	n4 = n3;
	b16s(f + 8, b16(p2));
	b16s(f + 10, b16(p2 + 2));
	b16s(f + 18, b16(p2 + 6));
	b16s(f + 20, b16(p2 + 8));
	b32s(f + 12, 0);
	b16s(f + 22, b16(p3));
	b16s(f + 24, b16(p3 + 2));
	b16s(f + 32, b16(p3 + 6));
	b16s(f + 34, b16(p3 + 8));
	b32s(f + 26, 0);
	f[48] = e5_9ad8(f, f + 8, f + 22);
	n5 = 0;
	if (f[48] == 1) {
		n6 = e5_9a35(p2, f, p2 + 6);
		n5 = n6;
		if (n6 >= 0) goto L1;
	}
	k = 0;
L1:;
	if (k == 1) {
		n7 = b16(p3 + 4) - b16(p2 + 4);
		if ((int16_t)e5_bf3c(n7) >> 8 >= 0) {
			n8 = e5_bf3c(n7);
		} else if (e5_bf3c(n7) != 0x8000) n8 = -((int16_t)e5_bf3c(n7));
		else n8 = 0x7FFF;
		n9 = n8;
		n10 = f7_a425(n8 >> 1);
		if (n10 != 0) n11 = n10;
		else n11 = 1;
		n12 = n11;
		if ((int16_t)b16(p4 + 22) <= n9) {
			n17 = n4 * n1;
			n19 = e5_bd83(n12, n1, 10);
			n15 = n19;
			n18 = n19;
		} else {
			if (n5 >= 0) {
				n14 = n5;
			} else {
				if (n5 == -0x8000) {
					n13 = 0x7FFF;
					goto L2;
				}
				n14 = -n5;
			}
			n13 = n14;
L2:;
			n15 = n13;
			b16s(f + 6, n13 * 1024);
			b16s(f + 4, n13 * 1024 >> 16);
			l3 = (uint32_t)n12;
			l4 = udiv32((uint32_t)b32(f + 4), l3);
			b16s(f + 6, udiv32((uint32_t)b32(f + 4), l3));
			b16s(f + 4, (int32_t)l4 >> 16);
			n16 = e5_bec1(b32(f + 4), -0x8000, 0x7FFF);
			if ((int16_t)(n1 * 2) < n16) {
				n16 = n1 * 2;
				n15 = e5_bd83(n12, n16, 10);
			}
			n17 = n4 * n16;
			n18 = n15;
		}
		n20 = e5_be0a(n5, n18);
		if (n15 <= n5 && n20 < a) {
			n21 = e5_bd83(n15, b16(p2 + 6), 14);
			n22 = e5_bd83(n15, b16(p2 + 8), 14);
			b16s(f + 36, b16(f) - n21);
			b16s(f + 38, b16(f + 2) - n22);
			n23 = e5_bd83(n15, b16(p3 + 6), 14);
			n24 = e5_bd83(n15, b16(p3 + 8), 14);
			b16s(f + 40, b16(f) + n23);
			b16s(f + 42, b16(f + 2) + n24);
			n25 = e5_bd83(n17, b16(p2 + 6), 14);
			n26 = e5_bd83(n17, b16(p2 + 8), 14);
			b16s(f + 44, b16(f + 36) - n26);
			b16s(f + 46, b16(f + 38) + n25);
			p[1] = 2;
			p[0] = 1;
			k2 = 1;
			q1 = p + 2;
			q2 = p2;
			q3 = q1 + 1;
			k3 = 5;
			for (;;) {
				b16s(q3, b16(q2));
				if (k3 == 1) break;
				q2 += 2;
				q3 += 2;
				k3--;
			}
			b16s(q1 + 11, b16(f + 36));
			b16s(q1 + 13, b16(f + 38));
			b16s(q1 + 15, b16(p2 + 4));
			b16s(q1 + 17, b16(p2 + 6));
			b16s(q1 + 19, b16(p2 + 8));
			q1[0] = 1;
			b16s(q1 + 29, e5_bd5d(e5_bc9f(b16(q1 + 1), b16(q1 + 3), b16(q1 + 11), b16(q1 + 13), b16(q1 + 7), b16(q1 + 9))));
			b32s(q1 + 21, 0);
			b16s(q1 + 25, 0);
			b16s(q1 + 27, e5_a56b(0));
			q4 = p + 33;
			q5 = q1 + 11;
			q6 = q4 + 1;
			k4 = 5;
			for (;;) {
				b16s(q6, b16(q5));
				if (k4 == 1) break;
				q5 += 2;
				q6 += 2;
				k4--;
			}
			b16s(q4 + 11, b16(f + 40));
			b16s(q4 + 13, b16(f + 42));
			b16s(q4 + 17, b16(p3 + 6));
			b16s(q4 + 19, b16(p3 + 8));
			b16s(q4 + 15, b16(p3 + 4));
			q4[0] = 2;
			b16s(q4 + 29, e5_9e67(b16(q4 + 5), b16(q4 + 15), n17));
			b16s(q4 + 21, b16(f + 44));
			b16s(q4 + 23, b16(f + 46));
			b16s(q4 + 25, n17);
			b16s(q4 + 27, e5_a56b(n17));
			return k2;
		}
	}
	p[1] = 0;
	p[0] = 1;
	k2 = 0;
	return k2;
}

/* E5:BC9F */
uint16_t e5_bc9f(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t g)
{
	uint8_t f[12];     /* 값으로 받은 점 셋 (원본은 스택에 놓인 그대로 가리킨다) */
	b16s(f, a);
	b16s(f + 2, b);
	b16s(f + 4, c);
	b16s(f + 6, d);
	b16s(f + 8, e);
	b16s(f + 10, g);
	return e5_9a35(f, f + 4, f + 8);
}

/* E5:BCB1 */
void e5_bcb1(uint8_t *p, uint8_t *p2)
{
	b16s(p + 8, b16(p2 + 6));
	b16s(p + 6, b16(p2 + 8));
	b16s(p, b16(p2));
	b16s(p + 2, b16(p2 + 2));
	b16s(p + 4, b16(p2 + 4));
}

/* E5:BCCE */
void e5_bcce(uint8_t *p)
{
	b16s(p + 6, f7_a3d1(b16(p + 4)));
	b16s(p + 8, f7_a398(b16(p + 4)));
}

/* E5:BCE7 */
void e5_bce7(uint8_t *p)
{
	uint16_t n1;
	n1 = f7_a525(b16(p + 6) - b16(p + 2), b16(p + 4) - b16(p));
	b16s(p + 8, n1);
	b16s(p + 10, f7_a3d1(n1));
	b16s(p + 12, f7_a398(n1));
}

/* E5:BD20 */
void e5_bd20(uint8_t *p)
{
	b32s(p + 21, 0);
	b32s(p + 25, 0);
	b16s(p + 5, 0);
	b32s(p + 1, 0);
	b32s(p + 7, 0);
	b16s(p + 15, 0);
	b32s(p + 11, 0);
	b32s(p + 17, 0);
	b16s(p + 29, 0);
	p[0] = 0;
}

/* E5:BD5D */
uint16_t e5_bd5d(int16_t a)
{
	int16_t n1;
	if (a >= 0) {
		n1 = a;
	} else if (a != -0x8000) n1 = -a;
	else n1 = 0x7FFF;
	return n1;
}

/* E5:BD78 */
uint16_t e5_bd78(int8_t a)
{
	if (a < 0) return -1;
	return 1;
}

/* E5:BD83 */
uint16_t e5_bd83(int16_t a, int16_t b, uint8_t c)
{
	int32_t l, l2;
	l = a * b;
	if (l <= 0) l2 = sub32(0, (int32_t)shr32((uint32_t)sub32(0, l), c));
	else l2 = (int32_t)shr32((uint32_t)l, c);
	return e5_bec1(l2, -0x8000, 0x7FFF);
}

/* E5:BE0A */
uint16_t e5_be0a(int16_t a, int16_t b)
{
	return e5_bec1(a - b, -0x8000, 0x7FFF);
}

/* E5:BE3A */
uint16_t e5_be3a(int16_t a, int16_t b)
{
	return e5_bec1(a + b, -0x8000, 0x7FFF);
}

/* E5:BEC1 */
uint16_t e5_bec1(int32_t a, int32_t b, int32_t c)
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

/* E5:BEF6 */
uint16_t e5_bef6(int32_t a, uint8_t b)
{
	uint16_t n1;
	if (a <= 0) n1 = -((int16_t)shr32((uint32_t)sub32(0, a), b));
	else n1 = shr32((uint32_t)a, b);
	return n1;
}

/* E5:BF3C */
uint16_t e5_bf3c(uint16_t a)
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
