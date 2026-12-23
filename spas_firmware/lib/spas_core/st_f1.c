/* 조향 경로와 조향각: 원본 F1 의 함수 57개 (F1:9DA1–F1:BF89). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F1:9DA1 */
void f1_9da1(int16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	b16s(p3 + 2, b16(p2 + 2) + mul32((int16_t)(a - (int16_t)b16(p2)), b32(p + 6)) / 0x4000);
	b16s(p3 + 4, b16(p));
}

/* F1:9DCD */
void f1_9dcd(uint8_t *p, uint8_t a, uint8_t *p2)
{
	int16_t n1, n3;
	uint16_t n2, n4, n5;
	if (a != 1) n1 = kw(0x243D) - b16(p + 4);
	else n1 = b16(p + 4) - kw(0x243D);
	n2 = f7_a61d(div32(n1 * 0x4000, b32(p)));
	n3 = f7_a3d1(n2);
	n4 = mul32(n3, b32(p)) / 0x4000;
	b16s(p2 + 4, n2);
	if (a != 1) n5 = b16(p + 6) - n4;
	else n5 = b16(p + 6) + n4;
	b16s(p2 + 2, n5);
}

/* F1:9E2E */
uint16_t f1_9e2e(uint16_t a)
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

/* F1:9E4C */
void f1_9e4c(void)
{
	int16_t n3, n4;
	uint16_t n1, n2, n5, n6;
	if (kb(0x2404) != 2) n1 = 1;
	else n1 = -1;
	n2 = n1;
	n3 = (int16_t)kw(0x2441) * (int16_t)n2;
	n4 = f1_9e2e(n3);
	if (n4 >= 0) n5 = n4;
	else n5 = -n4;
	if (n5 <= 50) {
		if (n3 <= 0) n6 = -50;
		else n6 = 50;
		n3 = n6;
	}
	f1_bee4(n3, km(0x23FA));
	ksw(0x241B, kw(0x243D) - (int16_t)kw(0x23FE) * kw(0x23CE) / 0x4000);
	ksw(0x241D, (int16_t)((int16_t)n2 * (int16_t)kw(0x243F)) - (int16_t)kw(0x23FC) * kw(0x23CE) / 0x4000);
}

/* F1:9ED2 */
uint16_t f1_9ed2(int16_t a, uint16_t b, uint8_t c, uint16_t d, uint8_t e)
{
	uint8_t f[26];
	int16_t n3, n9, n10;
	uint16_t n1, n2, n4, n5, n6, n7, n8;
	uint8_t k, k2, k3;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(f + k2 * 2, kw(0x10C0 + k2 * 2));
		b16s(f + k2 * 2 + 10, kw(0x10CA + k2 * 2));
		k++;
		if (k >= 5) break;
		k2 = k;
	}
	if (a >= 0) n1 = a;
	else n1 = -a;
	if (n1 <= 1500) n2 = n1;
	else n2 = 1500;
	b16s(f + 20, f7_a1a9(n2, f, f + 10, 5));
	b16s(f + 22, f7_a3d1(d));
	n3 = d - b;
	if (e == 2) n3 = -n3;
	n4 = f7_9b0c(n3 * 8192, 0x517D);
	switch (c) {
	case 2:
		k3 = 12;
		n6 = kw(0x10BA);
		break;
	case 3:
		k3 = 12;
		n6 = kw(0x10BC);
		break;
	case 4:
		k3 = 12;
		n6 = kw(0x10BE);
		break;
	default:
		n5 = 0;
		goto L1;
	}
	n5 = f7_9d12(n4, n6, k3);
L1:;
	b16s(f + 24, f7_97d2(4096, n5));
	n7 = f7_9d12(kw(0x10D4), b16(f + 20), 10);
	n8 = f7_9d12(n7, b16(f + 22), 14);
	n9 = f7_9d12(n8, b16(f + 24), 12);
	if (n9 >= 0) n10 = n9;
	else n10 = -n9;
	return n10;
}

/* F1:9FD2 */
void f1_9fd2(uint16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint8_t f[20];
	uint8_t k, k2, k3, k4, k5, k6, k7, k8;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(f + k2 * 2 + 10, kw(0x1088 + k2 * 2));
		b16s(f + k2 * 2, kw(0x10B0 + k2 * 2));
		k++;
		if (k >= 5) break;
		k2 = k;
	}
	b16s(p, f7_a1ed(a, f + 10, f, 5));
	k3 = 0;
	k4 = 0;
	for (;;) {
		b16s(f + k4 * 2, kw(0x1092 + k4 * 2));
		k3++;
		if (k3 >= 5) break;
		k4 = k3;
	}
	b32s(p2, f7_a1ed(a, f + 10, f, 5));
	k5 = 0;
	k6 = 0;
	for (;;) {
		b16s(f + k6 * 2, kw(0x109C + k6 * 2));
		k5++;
		if (k5 >= 5) break;
		k6 = k5;
	}
	b16s(p3, -((int16_t)f7_a1ed(a, f + 10, f, 5)));
	k7 = 0;
	k8 = 0;
	for (;;) {
		b16s(f + k8 * 2, kw(0x10A6 + k8 * 2));
		k7++;
		if (k7 >= 5) {
			b16s(p3 + 2, f7_a1ed(a, f + 10, f, 5));
			return;
		}
		k8 = k7;
	}
}

/* F1:A0A0 */
void f1_a0a0(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3)
{
	uint16_t n1, n2, n3;
	n1 = mul32((int16_t)b16(p + 4), b32(p2)) / 0x4000;
	n2 = mul32((int16_t)b16(p + 2), b32(p2)) / 0x4000;
	if (a != 1) {
		b16s(p3, b16(p2 + 4) + n2);
		n3 = b16(p2 + 6) - n1;
	} else {
		b16s(p3, b16(p2 + 4) - n2);
		n3 = b16(p2 + 6) + n1;
	}
	b16s(p3 + 2, n3);
}

/* F1:A0F1 */
void f1_a0f1(uint8_t *p)
{
	uint8_t f[4];
	b32s(f, 0);
	ksw(kw(0x2435) + 2, (kw(0x10FB) >> 1) - b16(p + 23));
	f1_a390(b16(p + 23), f);
	ksw(kw(0x2435), kw(0x241F) - b16(f));
	f1_a12c(b16(p + 19), f);
}

/* F1:A12C */
void f1_a12c(uint16_t a, uint8_t *p)
{
	uint8_t f[12];
	uint16_t n1, n2, n3;
	uint32_t l;
	uint8_t *q1;
	b32s(f, 0);
	n1 = kw(0x10F9) - kw(0x10FD) - kw(0x10FF);
	b16s(f + 4, a - (b16(p) - kw(0x241F) + n1 + kw(0x10E3)));
	if ((int16_t)b16(f + 4) < 0) {
		b16s(f + 6, div32((int16_t)b16(p + 2) * 1024, (int16_t)b16(p)));
		n2 = kw(0x23D2) * 2;
		l = (uint32_t)((int16_t)b16(f + 6) * n2);
		b16s(f + 10, (int16_t)b16(f + 6) * (int16_t)n2);
		b16s(f + 8, (int32_t)l >> 16);
		n3 = f1_a1e1(b32(f + 8) / 1024 - n1, kw(0x23D2) - (kw(0x10FB) >> 1), b16(f + 4));
		f1_a2fa(a, b16(f + 6), n3, f);
		q1 = km(kw(0x2435));
		ksw(kw(0x2435), kw(kw(0x2435)) + b16(f));
		b16s(q1 + 2, b16(q1 + 2) + b16(f + 2));
	}
}

/* F1:A1E1 */
uint16_t f1_a1e1(int16_t a, int16_t b, uint16_t c)
{
	uint16_t n1;
	uint32_t l, l2, l3, l4, l5;
	l = (uint32_t)(div32((int32_t)((uint32_t)c << 16 | 0), a) / 64);
	l2 = (uint32_t)div32(b * 1024, a);
	l3 = (uint32_t)mul32((int32_t)l, (int32_t)l) >> 10;
	l4 = (uint32_t)mul32((int32_t)l2, (int32_t)l2) >> 10;
	if (add32(sub32(shl32((int32_t)l, 1), (int32_t)l3), (int32_t)l4) >> 16 >= 0) n1 = (int16_t)l * 2 - (int16_t)l3 + (int16_t)l4;
	else n1 = 0;
	l5 = (uint32_t)(a - (int16_t)c + b * us_sqrt16(n1) / 8192);
	return div32((int32_t)((uint32_t)((uint32_t)shl32((int32_t)l5, 14) >> 16) << 16 | ((uint8_t)((uint8_t)l5 << 6) << 8)), a + mul32(b, (int32_t)l2) / 1024);
}

/* F1:A2DE */
int32_t f1_a2de(uint16_t a)
{
	int32_t l;
	l = f1_bf6b(a);
	return (uint32_t)div32(kw(0x10FD) * 0x4000, l);
}

/* F1:A2FA */
void f1_a2fa(uint16_t a, int16_t b, uint16_t c, uint8_t *p)
{
	uint8_t f[24];
	int32_t l;
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(f + k2 * 2, kw(0x1088 + k2 * 2));
		b16s(f + k2 * 2 + 10, kw(0x10E5 + k2 * 2));
		k++;
		if (k >= 5) break;
		k2 = k;
	}
	b16s(f + 20, f7_a1ed(a, f, f + 10, 5));
	b16s(f + 22, 0x4000 - c);
	l = f1_a2de(kw(0x1101));
	b16s(p + 2, mul32((int16_t)b16(f + 22), add32(kl(0x23D0), l)) / 0x4000);
	if ((int16_t)b16(f + 20) < (int16_t)b16(p + 2)) b16s(p + 2, b16(f + 20));
	b16s(p + 2, -((int16_t)b16(p + 2)));
	b16s(p, (int16_t)b16(p + 2) * b / 1024);
}

/* F1:A390 */
void f1_a390(uint16_t a, uint8_t *p)
{
	int16_t n1, n2;
	n1 = (kw(0x10FB) >> 1) + kw(0x23D2) - kw(0x10F7);
	n2 = div32(n1 * 0x4000, (int16_t)f7_a3d1(f7_a4ad(div32((int16_t)((int16_t)kw(0x10FD) + (int16_t)kw(0x10FF) - (int16_t)kw(0x10F5)) * 1024, n1))));
	b16s(p + 2, kw(0x23D2) - a + (kw(0x10FB) >> 1) - kw(0x2421));
	b16s(p, (int16_t)f7_a3d1(f7_a61d(div32((int16_t)b16(p + 2) * 0x4000, n2))) * n2 / 0x4000);
}

/* F1:A42F */
uint8_t f1_a42f(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	int16_t n1, n3, n4, n5;
	int32_t l, l2, l3, l4, l5;
	uint16_t n2;
	uint32_t l6, l7, l8, l9;
	uint8_t k, k2;
	k = 0;
	l = b32(p3) / 16;
	l2 = ((int16_t)kw(0x23F2) - mul32((int16_t)kw(0x23F4), l) / 1024) / 16;
	l3 = mul32((int16_t)kw(0x23F4), sub32(b32(p2 + 4), b32(p3 + 4))) / 0x4000 - (kw(0x10FB) >> 1);
	l4 = sub32(b32(p3 + 4), (int16_t)kw(0x2421));
	l5 = sub32(mul32(l, l), mul32(l2, l2)) / 1024 + 1024;
	l6 = (uint32_t)(sub32(mul32(l, l4), mul32(l2, l3)) / 1024 - (int16_t)kw(0x241F));
	n1 = div32((int32_t)((uint32_t)((uint32_t)shl32((int32_t)l6, 10) >> 16) << 16 | ((uint8_t)((uint8_t)l6 * 4) << 8)), l5);
	l7 = (uint32_t)div32(add32(mul32(add32(l4, l3), sub32(l4, l3) / 4), (int16_t)kw(0x241F) * (int16_t)kw(0x241F) / 4), l5);
	l8 = (uint32_t)sub32(n1 * n1, (int32_t)((uint32_t)((uint32_t)shl32((int32_t)l7, 12) >> 16) << 16 | ((uint8_t)((uint8_t)l7 << 4) << 8)));
	if ((int32_t)l8 >> 16 >= 0) {
		n2 = f7_a247((int32_t)l8);
		n3 = n2 - n1;
		n4 = -n1 - n2;
		if (n4 < n3) n5 = n3;
		else n5 = n4;
		b16s(p4 + 4, n5);
		k2 = f1_bd04(p3, p4 + 4);
		l9 = (uint32_t)((int16_t)kw(0x23F2) * (int16_t)b16(p4 + 4) / 0x4000 + mul32((int16_t)kw(0x23F4), sub32(b32(p2 + 4), (int16_t)b16(p4 + 6))) / 0x4000);
		if ((int32_t)l9 >> 16 >= 0 && k2 != 0) {
			b16s(p4 + 2, l9);
			b16s(p4, (int32_t)l9 >> 16);
			if (l9 > 0x61A8) k2 = f1_be61(p, p2, km(0x23FA), km(0x23F0), 0x9E58, p4);
			f1_a0a0(km(0x23FA), p4, 1, p4 + 8);
			f1_a0a0(km(0x23F0), p4, 1, p4 + 12);
			if ((uint32_t)b32(p4) > 0x61A8 || k2 != 1) return k;
			k = 1;
			return k;
		}
	}
	b32s(p4, 100);
	return k;
}

/* F1:A712 */
uint8_t f1_a712(uint8_t *p)
{
	int16_t n1;
	int32_t l;
	uint16_t n2, n3;
	uint8_t k;
	k = 0;
	n1 = div32((int16_t)((int16_t)kw(0x2413) - (int16_t)kw(0x2417)) * 0x4000, (int16_t)kw(0x23F4));
	l = mul32(n1, f1_bf6b(kw(0x2409) - kw(0x23FA)) / 16) / 1024;
	if (l >> 16 >= 0) {
		n2 = l >> 16;
		n3 = l;
	} else {
		n2 = sub32(0, l) >> 16;
		n3 = -((int16_t)l);
	}
	b16s(p + 2, n3);
	b16s(p, n2);
	b16s(p + 4, mul32((int16_t)kw(0x23F2), b32(p)) / 0x4000 + kw(0x2417));
	b16s(p + 6, kw(0x2419) - mul32((int16_t)kw(0x23F4), b32(p)) / 0x4000);
	f1_a0a0(km(0x23FA), p, 1, p + 8);
	if ((int16_t)b16(p + 8) < (int16_t)kw(0x241B) && (uint32_t)b32(p) <= 0x61A8) k = 1;
	b16s(p + 12, kw(0x2417));
	b16s(p + 14, kw(0x2419));
	return k;
}

/* F1:A7F9 */
uint8_t f1_a7f9(uint8_t *p)
{
	int16_t n1;
	int32_t l;
	uint8_t k;
	k = 0;
	n1 = div32((int16_t)((int16_t)kw(0x241B) - (int16_t)kw(0x2413)) * 0x4000, (int16_t)kw(0x23FE));
	l = mul32(n1, f1_bf6b(kw(0x2409) - kw(0x23FA)) / 16) / 1024;
	b16s(p + 2, -((int16_t)l));
	b16s(p, sub32(0, l) >> 16);
	b16s(p + 4, mul32((int16_t)kw(0x23FC), b32(p)) / 0x4000 + kw(0x241B));
	b16s(p + 6, kw(0x241D) - mul32((int16_t)kw(0x23FE), b32(p)) / 0x4000);
	f1_a0a0(km(0x23F0), p, 1, p + 12);
	if ((int16_t)kw(0x2417) < (int16_t)b16(p + 12) && (uint32_t)b32(p) <= 0x61A8) k = 1;
	b16s(p + 8, kw(0x241B));
	b16s(p + 10, kw(0x241D));
	return k;
}

/* F1:A8DE */
uint8_t f1_a8de(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	int16_t n1, n2;
	uint8_t k, k2;
	k = f1_be61(p, p2, km(0x23FA), km(0x23F0), 0x9E58, p3);
	n1 = kw(0x2421) - b16(p3 + 6);
	n2 = div32(n1 * 0x4000, (int16_t)f7_a3d1(f7_a4ad(div32((int16_t)((int16_t)kw(0x241F) - (int16_t)b16(p3 + 4)) * 1024, n1))));
	f1_a0a0(km(0x23FA), p3, 1, p3 + 8);
	f1_a0a0(km(0x23F0), p3, 1, p3 + 12);
	b16s(p3 + 2, 0x61A8);
	b16s(p3, 0);
	if ((0x61A8 - (kw(0x10FB) >> 1) <= n2 && (int16_t)((int16_t)kw(0x23F2) * (kw(0x10FB) >> 1) / 0x4000 + (int16_t)b16(p3 + 12)) <= (int16_t)kw(0x241F)) || n2 <= 0 || k != 1) k2 = 0;
	else k2 = 1;
	return k2;
}

/* F1:A9C3 */
uint8_t f1_a9c3(void)
{
	uint8_t k;
	k = 1;
	if ((int16_t)(((int16_t)kw(0x23FC) * (int16_t)((int16_t)kw(0x241F) - (int16_t)kw(0x241B)) - (int16_t)kw(0x23FE) * (int16_t)((int16_t)kw(0x2421) - (int16_t)kw(0x241D))) / 0x4000) < (int16_t)((kw(0x10FB) >> 1) + 20) || (int16_t)(((int16_t)kw(0x23F2) * (int16_t)((int16_t)kw(0x241F) - (int16_t)kw(kw(0x2437))) - (int16_t)kw(0x23F4) * (int16_t)((int16_t)kw(0x2421) - (int16_t)kw(kw(0x2437) + 2))) / 0x4000) < (int16_t)((kw(0x10FB) >> 1) + 20)) {
		k = 0;
		ksb(0x2406, 1);
	}
	return k;
}

/* F1:AA42 */
uint8_t f1_aa42(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint8_t f[49];
	uint8_t k, k2, k3, k4, k5, k6, k7;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8;
	f1_b6cd(f);
	f1_b6cd(f + 17);
	f1_b6cd(f + 33);
	f[16] = f1_a8de(p, p2, f);
	ksb(0x2406, 3);
	if (f[16] == 0) {
		f[16] = f1_a42f(p, p2, p3, f);
		if (f[16] != 0) k = 2;
		else k = 1;
		ksb(0x2406, k);
	}
	q1 = f;
	q2 = p4;
	k2 = 8;
	for (;;) {
		b16s(q2, b16(q1));
		if (k2 == 1) break;
		q1 += 2;
		q2 += 2;
		k2--;
	}
	if ((int16_t)kw(0x2413) < (int16_t)kw(0x2417) || kb(0x2406) == 1) {
		k3 = 0;
	} else {
		k3 = f1_a712(f + 17);
		if (k3 != 1 || (uint32_t)b32(p4) < (uint32_t)b32(f + 17)) {
			k3 = f1_a7f9(f + 33);
			if (k3 != 1 || (uint32_t)b32(p4) < (uint32_t)b32(f + 33)) {
				if (f[16] == 1 && (int16_t)b16(f + 8) <= (int16_t)kw(0x241B) && (int16_t)kw(0x2417) <= (int16_t)b16(f + 12)) {
					q7 = f;
					q8 = p4;
					k7 = 8;
					for (;;) {
						b16s(q8, b16(q7));
						if (k7 == 1) break;
						q7 += 2;
						q8 += 2;
						k7--;
					}
					k3 = 1;
					return k3;
				}
				k3 = 0;
				k5 = 1;
			} else {
				q5 = f + 33;
				q6 = p4;
				k6 = 8;
				for (;;) {
					b16s(q6, b16(q5));
					if (k6 == 1) break;
					q5 += 2;
					q6 += 2;
					k6--;
				}
				k5 = 5;
			}
		} else {
			q3 = f + 17;
			q4 = p4;
			k4 = 8;
			for (;;) {
				b16s(q4, b16(q3));
				if (k4 == 1) break;
				q3 += 2;
				q4 += 2;
				k4--;
			}
			k5 = 4;
		}
		ksb(0x2406, k5);
	}
	return k3;
}

/* F1:AB53 */
uint8_t f1_ab53(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6)
{
	int16_t n1, n2;
	int32_t l, l2, l3, l4, l7, l8, l9;
	uint16_t n3, n4, n5, n6, n7, n8;
	uint32_t l5, l6, l10, l11, l12, l13;
	uint8_t k, k2;
	k = 0;
	n1 = kw(0x10FD) + kw(0x10FF);
	l = mul32((int16_t)kw(0x23FE), sub32(b32(p2), b32(p4)) / 16) / 0x4000;
	l2 = (kw(0x10FB) >> 1) + mul32((int16_t)kw(0x23FE), sub32(b32(p2 + 4), b32(p4 + 4))) / 0x4000;
	l3 = sub32(b32(p5 + 4), b32(p4 + 4));
	l4 = b32(p4) / 16;
	l5 = (uint32_t)(sub32(mul32(l4, l4), mul32(l, l)) / 1024);
	l6 = (uint32_t)sub32(0, add32(mul32(l3, b32(p4) / 16), mul32(l, l2)) / 512);
	l7 = sub32(sub32(mul32(l3, l3), n1 * n1), mul32(l2, l2));
	n2 = f1_9e2e(kw(0x23FA));
	if (n2 >= 0) n3 = n2;
	else n3 = -n2;
	if (n3 <= 20) {
		if ((int8_t)kb(0x23FA) >= 0) {
			l5 = (uint32_t)(int32_t)((uint32_t)(l5 >> 16) << 16 | 0xFFEC);
			n4 = -1;
		} else {
			l5 = (uint32_t)(int32_t)((uint32_t)(l5 >> 16) << 16 | 20);
			n4 = 0;
		}
		l5 = (uint32_t)(int32_t)((uint32_t)n4 << 16 | (uint16_t)l5);
	}
	l8 = div32((int32_t)((uint32_t)((uint32_t)shl32((int32_t)l6, 10) >> 16) << 16 | ((uint8_t)((uint8_t)l6 * 4) << 8)), (int32_t)l5);
	l9 = l8 / 16;
	l10 = (uint32_t)sub32(mul32(l9, l9), shl32(div32(l7, (int32_t)l5), 4));
	if ((int32_t)l10 >> 16 < 0) {
		b32s(p6, 0x7FFF);
	} else {
		n5 = f7_a247((int32_t)l10) * 8;
		n6 = n5 - (int16_t)(l8 / 2);
		n7 = -((int16_t)(l8 / 2)) - n5;
		if ((int16_t)kw(0x23FA) > 0) n8 = n7;
		else n8 = n6;
		b16s(p6 + 4, n8);
		k2 = f1_bd04(p4, p6 + 4);
		l11 = (uint32_t)((int16_t)kw(0x23F2) * (int16_t)b16(p6 + 4) / 0x4000);
		l12 = (uint32_t)(mul32((int16_t)kw(0x23F4), sub32(b32(p3 + 4), (int16_t)b16(p6 + 6))) / 0x4000);
		b16s(p6 + 2, (int16_t)l12 + (int16_t)l11);
		b16s(p6, add32((int32_t)l12, (int32_t)l11) >> 16);
		l13 = (uint32_t)sub32(sub32(b32(p5 + 4), b32(p3 + 4)), div32((kw(0x10FB) >> 1) * 0x4000, (int16_t)kw(0x23F4)));
		b16s(p, div32((int32_t)((uint32_t)((uint32_t)shl32((int32_t)l13, 14) >> 16) << 16 | ((uint8_t)((uint8_t)l13 << 6) << 8)), b32(p3)));
		if ((int16_t)kw(0x241B) < (int16_t)((int16_t)b16(p6 + 4) - mul32((int16_t)kw(0x23FC), b32(p6)) / 0x4000)) b32s(p6, 0x7FFF);
		if ((int16_t)b16(p6 + 4) < (int16_t)b16(p) || k2 != 1) return k;
	}
	k = 1;
	return k;
}

/* F1:AEA1 */
uint8_t f1_aea1(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint8_t f[25];
	int16_t n1, n3, n5;
	uint16_t n2, n4, n6;
	uint32_t l;
	uint8_t k, k2, k3;
	n1 = kw(0x10FD) + kw(0x10FF);
	n2 = f7_a4ad(div32((kw(0x10FB) >> 1) * 1024, n1));
	b16s(f + 18, n2);
	n3 = f7_a3d1(n2);
	n4 = f7_a3d1(b16(f + 18) + kw(0x23F0));
	b16s(f + 20, b16(p) - mul32((int16_t)div32(n1 * 0x4000, n3), (int32_t)((uint32_t)(((uint16_t)((int16_t)n4 >> 8) >> 8) << 8 | ((uint16_t)((int16_t)n4 >> 8) >> 8)) << 16 | n4)) / 0x4000);
	f1_bd04(p2, f + 20);
	b16s(f, kw(0x23F0) + 0xC000);
	f1_bee4(b16(f), f);
	f[24] = f1_bc72(f, f + 20, f + 10);
	l = (uint32_t)sub32(b32(f + 14), b32(p3 + 4));
	b16s(p4 + 4, div32((int32_t)((uint32_t)((uint32_t)shl32((int32_t)l, 14) >> 16) << 16 | ((uint8_t)((uint8_t)l << 6) << 8)), sub32(b32(p3), b32(f + 10))));
	k = f1_bd04(f + 10, p4 + 4);
	if (f[24] == 0 || k == 0) k2 = 0;
	else k2 = 1;
	k3 = k2;
	n5 = mul32((int16_t)kw(0x23F4), add32(sub32(b32(p2 + 4), (int16_t)b16(p4 + 6)), mul32(b32(p2), (int16_t)b16(p4 + 4)) / 0x4000)) / 0x4000;
	if (n5 < (int16_t)kw(0x1092)) n6 = kw(0x1092);
	else n6 = n5;
	b32s(p4, n6);
	return k3;
}

/* F1:B014 */
uint8_t f1_b014(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint8_t k;
	if (kw(0x1092) < 1000 || kw(0x1092) > 0x2710) k = 0;
	else k = f1_be61(p, p2, km(0x23FA), km(0x23F0), -((int16_t)kw(0x1092)), p3);
	return k;
}

/* F1:B048 */
uint8_t f1_b048(uint8_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	uint8_t f[29];
	uint8_t k, k2, k3, k4, k5, k6, k7, k8;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12;
	f1_b6c0(f + 9);
	f1_b6c0(f + 17);
	f1_b6c0(f);
	f[8] = f1_b014(p2, p3, f);
	if (f[8] == 1) {
		q1 = f;
		q2 = p5;
		k = 4;
		for (;;) {
			b16s(q2, b16(q1));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		ksb(0x2405, 6);
		if (a != 1) return f[8];
		if (b32(p + 4) <= (int16_t)((kw(0x10FB) >> 1) + (int16_t)kw(0x241D))) {
			b32s(p5, 0x7FFF);
			goto L3;
		}
		if (sub32(b32(p + 4), (int16_t)kw(0x23EA)) < 3000) {
			f[25] = f1_ab53(f + 27, p2, p3, p4, p, f + 9);
			f[26] = f1_aea1(f + 27, p3, p4, f + 17);
			if (f[25] != 1 || (uint32_t)b32(f + 9) <= (uint32_t)b32(f + 17)) {
				if (f[26] != 1 || (b16(f + 9) == 0 && b16(f + 11) == 0x7FFF)) goto L1;
				if ((uint32_t)b32(f + 17) <= (uint32_t)b32(f)) {
					q11 = f;
					q12 = p5;
					k8 = 4;
					for (;;) {
						b16s(q12, b16(q11));
						if (k8 == 1) return f[8];
						q11 += 2;
						q12 += 2;
						k8--;
					}
				}
				q9 = f + 17;
				q10 = p5;
				k7 = 4;
				for (;;) {
					b16s(q10, b16(q9));
					if (k7 == 1) break;
					q9 += 2;
					q10 += 2;
					k7--;
				}
				k5 = 8;
			} else {
				if ((uint32_t)b32(f + 9) <= (uint32_t)b32(f)) {
					q7 = f;
					q8 = p5;
					k6 = 4;
					for (;;) {
						b16s(q8, b16(q7));
						if (k6 == 1) return f[8];
						q7 += 2;
						q8 += 2;
						k6--;
					}
				}
				q5 = f + 9;
				q6 = p5;
				k4 = 4;
				for (;;) {
					b16s(q6, b16(q5));
					if (k4 == 1) break;
					q5 += 2;
					q6 += 2;
					k4--;
				}
				k5 = 7;
			}
			ksb(0x2405, k5);
			f[8] = 1;
			return f[8];
		}
		q3 = f;
		q4 = p5;
		k2 = 4;
		for (;;) {
			b16s(q4, b16(q3));
			if (k2 == 1) break;
			q3 += 2;
			q4 += 2;
			k2--;
		}
		k3 = 9;
		goto L2;
	}
L1:;
	b32s(p5, 0x7FFF);
	f[8] = 0;
L3:;
	k3 = 1;
L2:;
	ksb(0x2405, k3);
	return f[8];
}

/* F1:B1C5 */
uint8_t f1_b1c5(uint8_t *p)
{
	uint8_t f[76];
	uint32_t l, l2, l3, l4;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	f[41] = 0;
	f[8] = 1;
	l = (uint32_t)((int16_t)b16(p + 115) * 16);
	b16s(f + 2, b16(p + 115) * 16);
	b16s(f, (int32_t)l >> 16);
	l2 = (uint32_t)(int16_t)b16(p + 117);
	b16s(f + 6, b16(p + 117));
	b16s(f + 4, (int32_t)l2 >> 16);
	if (kb(0x2404) == 2) {
		l3 = (uint32_t)sub32(0, b32(f));
		b16s(f + 2, -((int16_t)b16(f + 2)));
		b16s(f, (int32_t)l3 >> 16);
		l4 = (uint32_t)sub32(0, b32(f + 4));
		b16s(f + 6, -((int16_t)b16(f + 6)));
		b16s(f + 4, (int32_t)l4 >> 16);
	}
	b32s(f + 4, sub32(b32(f + 4), kw(0x10F3)));
	f1_a0f1(p);
	q1 = km(kw(0x2435));
	b16s(f + 29, kw(kw(0x2435)));
	b16s(f + 31, b16(q1 + 2) + kw(0x23D2));
	b16s(f + 27, kw(0x23D2));
	b16s(f + 25, kw(0x23D0));
	q2 = km(0x23D0);
	q3 = f + 25;
	k = 4;
	for (;;) {
		b16s(q2, b16(q3));
		if (k == 1) break;
		q2 += 2;
		q3 += 2;
		k--;
	}
	f1_a0a0(km(0x23F0), f + 25, 0, km(kw(0x2437)));
	ksw(0x2417, (int16_t)kw(0x23F4) * kw(0x23CE) / 0x4000 + kw(kw(0x2437)));
	ksw(0x2419, (int16_t)kw(0x23F2) * kw(0x23CE) / 0x4000 + kw(kw(0x2437) + 2));
	if (!f1_bc72(km(0x23FA), km(0x241B), f + 9) || f[8] == 0) k2 = 0;
	else k2 = 1;
	f[8] = k2;
	if (!f1_bc72(km(0x23F0), km(kw(0x2437)), f + 17) || f[8] == 0) k3 = 0;
	else k3 = 1;
	f[8] = k3;
	if (kb(0x1103) != 1) {
		if (!f1_be61(f + 9, f + 17, km(0x23FA), km(0x23F0), -((int16_t)kw(0x23D2)), f + 33) || f[8] == 0) k7 = 0;
		else k7 = 1;
		f[41] = k7;
		f1_a0a0(km(0x23FA), f + 33, 1, km(kw(0x243B)));
		f1_a0a0(km(0x23F0), f + 33, 1, km(kw(0x2439)));
		q6 = km(0x23E0);
		q7 = f + 33;
		k8 = 4;
		for (;;) {
			b16s(q6, b16(q7));
			if (k8 == 1) break;
			q6 += 2;
			q7 += 2;
			k8--;
		}
		ksw(0x23E2, kw(0x23D2));
		ksw(0x23E0, kw(0x23D0));
	} else {
		if (!f1_bf03(f + 9, f + 17, km(0x23FA), km(0x23F0), f + 42, km(0x2409), km(0x2413)) || f[8] == 0) k4 = 0;
		else k4 = 1;
		f[8] = k4;
		f1_bee4(kw(0x2409), km(0x2409));
		if (f1_a9c3() == 1) {
			f[74] = f1_aa42(f + 9, f + 17, f + 42, f + 50);
			q4 = km(0x23E0);
			q5 = f + 50;
			k5 = 8;
			for (;;) {
				b16s(q4, b16(q5));
				if (k5 == 1) break;
				q4 += 2;
				q5 += 2;
				k5--;
			}
			f[75] = f1_b048(p[119], f, f + 9, f + 17, f + 42, f + 66);
			k6 = f[75];
			ksw(0x2407, b16(f + 68));
			if (k6 == 1 && f[74] == 1 && (uint32_t)b32(f + 66) <= (uint32_t)b32(f + 50) && f[8] == 1) f[41] = 1;
		}
	}
	return f[41];
}

/* F1:B411 */
uint16_t f1_b411(uint8_t *p, uint16_t a)
{
	int16_t n2;
	uint16_t n1, n3, n4;
	n1 = f1_9ed2(a, kw(0x2441), kb(0x242C), b16(p + 4), kb(0x2404));
	n2 = b16(p) - n1;
	if (n2 <= (int16_t)kw(kw(0x243B))) {
		if ((int16_t)kw(kw(0x2439)) < n2) {
			n3 = -((int16_t)f1_b47a(kl(0x23E0)));
			return n3;
		}
		if (n2 <= (int16_t)kw(kw(0x2437))) {
			if (n2 <= (int16_t)kw(kw(0x2435))) n4 = 0;
			else n4 = f1_b47a(kl(0x23D0));
			n3 = n4;
			return n3;
		}
	}
	n3 = 0;
	return n3;
}

/* F1:B47A */
uint16_t f1_b47a(uint32_t a)
{
	return f7_a4ad(udiv32(kw(0x10FD) * 1024, a));
}

/* F1:B492 */
uint8_t f1_b492(uint8_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	uint8_t k, k2;
	if ((int16_t)kw(0x243D) <= (int16_t)b16(p2 + 8)) {
		if ((int16_t)kw(0x243D) <= (int16_t)b16(p2 + 12)) {
			if ((int16_t)kw(0x243D) <= (int16_t)b16(p4 + 12)) {
				if ((int16_t)kw(0x243D) <= (int16_t)b16(p4 + 8)) {
					b16s(p5 + 2, b16(p4 + 10));
					b16s(p5 + 4, 0);
					k = 5;
				} else {
					f1_9dcd(p4, 0, p5);
					k = 4;
				}
			} else {
				f1_9da1(kw(0x243D), p3, p4 + 12, p5);
				k = 3;
			}
		} else {
			f1_9dcd(p2, 1, p5);
			k = 2;
		}
	} else {
		f1_9da1(kw(0x243D), p, p2 + 8, p5);
		k = 1;
	}
	k2 = k;
	b16s(p5, kw(0x243D));
	if (kb(0x242C) == 6) k2 = 6;
	if (a == 2) {
		b16s(p5 + 2, -((int16_t)b16(p5 + 2)));
		b16s(p5 + 4, -((int16_t)b16(p5 + 4)));
	}
	return k2;
}

/* F1:B52E */
uint16_t f1_b52e(uint16_t a, uint8_t *p)
{
	int16_t n1;
	ksb(0x242C, f1_b492(kb(0x2404), km(0x23FA), km(0x23E0), km(0x23F0), km(0x23D0), p));
	n1 = f1_b411(p, a);
	if (kb(0x2404) == 2) n1 = -n1;
	return n1;
}

/* F1:B56E */
void f1_b56e(uint8_t a)
{
	uint8_t f[16];
	uint16_t n1;
	uint8_t k, k2, k3, k4, k5;
	if (((int16_t)kw(0x243D) < (int16_t)kw(0x10D8) && kb(0x242C) >= 4) || kb(0x2430) == 1) k = 1;
	else k = 0;
	ksb(0x2430, k);
	if ((kb(0x2430) == 1 && a == 0) || kb(0x242C) == 6) k2 = 1;
	else k2 = 0;
	f[1] = k2;
	if ((int16_t)kw(0x2441) >= 0) n1 = kw(0x2441);
	else n1 = -((int16_t)kw(0x2441));
	b16s(f + 2, n1);
	if (f[1] == 1) {
		ksb(0x242C, 6);
		f[1] = 0;
		k3 = 0;
		for (;;) {
			b16s(f + k3 * 2 + 10, kw(0x10DA + k3 * 2));
			b16s(f + k3 * 2 + 4, kb(0x10E0 + f[1]));
			f[1]++;
			if (f[1] >= 3) break;
			k3 = f[1];
		}
		b16s(f + 2, f7_a1ed(b16(f + 2), f + 10, f + 4, 3));
		b16s(f + 2, (uint32_t)mul32(kw(0x1101), b16(f + 2)) / 100);
		ksw(0x2425, kw(0x243D));
		ksw(0x2427, kw(0x243F));
		ksw(0x2429, kw(0x2441));
		if ((int16_t)kw(0x2441) <= 0) k4 = 0;
		else k4 = 1;
		f[0] = k4;
		if (a != 1) k5 = 0;
		else k5 = 1;
		if (k5 != f[0]) ksw(0x2423, -((int16_t)b16(f + 2)));
		else ksw(0x2423, b16(f + 2));
		if (kb(0x2398) != a) {
			ksb(0x242D, kb(0x242D) + 1);
			ksb(0x2398, a);
		}
	}
}

/* F1:B654 */
uint8_t f1_b654(int16_t a)
{
	uint16_t n1;
	uint8_t k;
	if (a >= 0) n1 = a;
	else n1 = -a;
	if (n1 <= kb(0x10F1)) k = 0;
	else k = 1;
	return k;
}

/* F1:B673 */
uint8_t f1_b673(void)
{
	int16_t n2, n3;
	uint16_t n1;
	uint8_t k;
	if (kw(0x23F0) >= 7282 || kw(0x23F0) <= 3641) spas_bgnd(0x7C7682u);
	if (kw(0x23F0) > 7282 || kw(0x23F0) < 3641) ksb(0x242B, 255);
	if (kw(0x10D6) > 0xE38E) n1 = kw(0x10D6);
	else n1 = 0xE38E;
	n2 = n1;
	if (kw(0x23F0) < 5461) n3 = kw(0x23F0);
	else n3 = 5461;
	if (n3 < (int16_t)kw(0x23FA) || (int16_t)kw(0x23FA) < n2) k = 0;
	else k = 1;
	return k;
}

/* F1:B6C0 */
void f1_b6c0(uint8_t *p)
{
	b32s(p + 4, 0);
	b32s(p, 0);
}

/* F1:B6CD */
void f1_b6cd(uint8_t *p)
{
	b32s(p + 4, 0);
	b32s(p, 0);
	b32s(p + 8, 0);
	b32s(p + 12, 0);
}

/* F1:B6E2 */
void f1_b6e2(uint8_t *p)
{
	b32s(p, 0);
	b32s(p + 4, 0);
	b16s(p + 8, 0);
}

/* F1:B6F2 */
uint8_t f1_b6f2(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t g)
{
	uint8_t k, k2;
	k = a;
	if ((uint8_t)(k + 1) < 7) {
		switch ((uint8_t)(k + 1)) {
		case 0: case 4:
			goto L1;
		case 1:
			if (b != 1) return k;
			k2 = 1;
			goto L2;
		case 2:
			if (b != 0) {
				if (c == 0 || d == 0 || e != 0) return k;
				k2 = 2;
				goto L2;
			}
			break;
		case 3:
			if (b != 0) {
				if (d == 0 || (kb(0x2430) == 0 && g == 0 && kb(0x242C) != 6)) {
					k2 = 5;
					goto L2;
				}
				if (kb(0x2432) != 1) return k;
				k2 = 3;
				goto L2;
			}
			break;
		case 5:
			if (b != 0) {
				if (c == 0 || d == 0 || e != 0) return k;
				k2 = 2;
				goto L2;
			}
			break;
		case 6:
			if (b != 0) {
				if (kb(0x2434) != 1) return k;
				ksb(0x2434, 0);
				k2 = 4;
				goto L2;
			}
			break;
		}
		k = 0;
		return k;
	}
L1:;
	k2 = a;
L2:;
	k = k2;
	return k;
}

/* F1:B782 */
void f1_b782(void)
{
	ksl(0x2439, 0x23EC23E8);
	ksl(0x2435, 0x23D823DC);
	ksl(0x2425, 0);
	ksw(0x2429, 0);
	ksw(0x2423, 0);
	ksl(0x243D, 0);
	ksw(0x2441, 0);
	ksl(0x242B, 0);
	ksb(0x242F, 0);
	ksw(0x2431, 0);
	ksb(0x2430, 0);
	ksw(0x2433, 0);
	ksl(0x241F, 0);
	ksl(0x241B, 0);
	ksl(0x2413, 0);
	f1_b6e2(km(0x2409));
	ksw(0x2407, 0);
	ksb(0x2406, 0);
	ksb(0x2405, 0);
	ksb(0x2404, 0);
	f1_b6e2(km(0x23FA));
	f1_b6e2(km(0x23F0));
	f1_b6cd(km(0x23E0));
	f1_b6cd(km(0x23D0));
	ksb(0x23CD, 0);
	f1_b6e2(km(0x23C3));
	f1_b6e2(km(0x23B9));
	f1_b6cd(km(0x23A9));
	f1_b6cd(km(0x2399));
	ksb(0x2398, 1);
}

/* F1:B82A */
void f1_b82a(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7C782Fu);
	if (p) {
		q1 = km(0x1088);
		q2 = p;
		k = 54;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		q1[2] = q2[2];
		f1_b782();
		ksw(0x23CE, kw(0x10D4) * (int16_t)kw(0x10CE) / 1024);
	}
}

/* F1:B860 */
void f1_b860(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7C7865u);
	if (p) {
		q1 = km(0x10F5);
		q2 = p;
		k = 7;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		f1_b782();
	}
}

/* F1:B87E */
void f1_b87e(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t e)
{
	uint8_t f[6];
	int16_t n1;
	uint16_t n2;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9, k10, k11;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8;
	if (!p) spas_bgnd(0x7C7885u);
	if (p) {
		k = 0;
		ksb(0x2406, 0);
		ksb(0x2405, 0);
		ksb(0x2404, p[0]);
		ksw(0x243D, b16(p + 1));
		ksw(0x243F, b16(p + 3));
		ksw(0x2441, b16(p + 7));
		k2 = kb(0x242B);
		k3 = kb(0x242E);
		if (p[16] == 0) k4 = p[16];
		else k4 = 1;
		ksb(0x242B, f1_b6f2(kb(0x242B), k4, k3, e, c, d));
		if ((uint8_t)(kb(0x242B) + 1) < 7) {
			switch ((uint8_t)(kb(0x242B) + 1)) {
			case 0:
				break;
			case 1:
				f1_b782();
				return;
			case 2:
				if (e == 0) {
					f1_9fd2(b16(p + 19), km(0x23F0), km(0x23D0), km(0x241F));
					f1_bee4(kw(0x23F0), km(0x23F0));
					f1_9e4c();
					k5 = f1_b673();
					if (k5 == 1) k = f1_b1c5(p);
					ksw(0x2425, kw(0x243D));
					ksw(0x2427, kw(0x243F));
					ksw(0x2429, kw(0x2441));
					if ((int16_t)kw(0x243D) < (int16_t)kw(kw(0x243B)) || k5 == 0 || k == 0) k6 = 0;
					else k6 = 1;
					ksb(0x242E, k6);
				}
				ksb(0x242F, kb(0x242E));
				return;
			case 3: case 4:
				ksw(0x2423, f1_b52e(b, f));
				if (kb(0x242B) != 2 || k2 == 2) {
					ksw(0x2425, b16(f));
					ksw(0x2427, b16(f + 2));
					ksw(0x2429, b16(f + 4));
				} else {
					ksb(0x242D, 1);
					ksw(0x2425, kw(0x243D));
					ksw(0x2427, kw(0x243F));
					ksw(0x2429, kw(0x2441));
					if (k2 != 4) {
						ksb(0x23CD, kb(0x2404));
						q1 = km(0x23A9);
						q2 = km(0x23E0);
						k7 = 8;
						for (;;) {
							b16s(q1, b16(q2));
							if (k7 == 1) break;
							q1 += 2;
							q2 += 2;
							k7--;
						}
						q3 = km(0x2399);
						q4 = km(0x23D0);
						k8 = 8;
						for (;;) {
							b16s(q3, b16(q4));
							if (k8 == 1) break;
							q3 += 2;
							q4 += 2;
							k8--;
						}
						q5 = km(0x23C3);
						q6 = km(0x23FA);
						k9 = 5;
						for (;;) {
							b16s(q5, b16(q6));
							if (k9 == 1) break;
							q5 += 2;
							q6 += 2;
							k9--;
						}
						q7 = km(0x23B9);
						q8 = km(0x23F0);
						k10 = 5;
						for (;;) {
							b16s(q7, b16(q8));
							if (k10 == 1) break;
							q7 += 2;
							q8 += 2;
							k10--;
						}
						ksb(0x2433, 1);
					}
				}
				f1_b56e(d);
				n1 = f1_9e2e(kw(0x2441));
				if (n1 >= 0) n2 = n1;
				else n2 = -n1;
				if ((n2 <= kw(0x10EF) && kb(0x2430) == 1) || kb(0x2431) == 1) {
					if (kb(0x10F2) != 1) {
						k11 = 0;
					} else {
						ksw(0x2425, kw(0x243D));
						ksw(0x2427, kw(0x243F));
						ksw(0x2429, kw(0x2441));
						ksw(0x2423, 0);
						k11 = f1_b654(a);
					}
					ksb(0x2431, k11);
					if (kb(0x2431) == 0) {
						ksb(0x2432, 1);
						ksb(0x242B, 3);
					}
					ksb(0x242F, kb(0x2431));
				}
				ksb(0x242E, 0);
				return;
			case 5:
				ksb(0x242F, 1);
				ksb(0x242E, 1);
				return;
			case 6:
				ksw(0x2425, kw(0x243D));
				ksw(0x2427, kw(0x243F));
				ksw(0x2429, kw(0x2441));
				ksw(0x242E, 0);
				ksb(0x242C, 0);
				return;
			}
		}
		ksw(0x2425, kw(0x243D));
		ksw(0x2427, kw(0x243F));
		ksw(0x2429, kw(0x2441));
		ksw(0x242E, 0);
	}
}

/* F1:BADF */
void f1_badf(uint8_t *p)
{
	if (!p) spas_bgnd(0x7C7AE4u);
	if (p) {
		b16s(p, kw(0x2425));
		b16s(p + 2, kw(0x2427));
		b32s(p + 4, kw(0x2429));
	}
}

/* F1:BAFF */
void f1_baff(uint8_t *p, uint8_t *p2)
{
	if (!p2 || !p) spas_bgnd(0x7C7B08u);
	if (p2 && p) {
		p2[0] = kb(0x242C);
		p[0] = kb(0x242D);
	}
}

/* F1:BB9C */
uint16_t f1_bb9c(void)
{
	return kw(0x2423);
}

/* F1:BBA0 */
uint8_t f1_bba0(void)
{
	return kb(0x242B);
}

/* F1:BBA8 */
uint8_t f1_bba8(void)
{
	return kb(0x242F);
}

/* F1:BBAC */
uint8_t f1_bbac(void)
{
	if (kb(0x242B) == 0 || (kb(0x2431) != 1 && kb(0x242C) != 6)) return 0;
	return 1;
}

/* F1:BBC4 */
uint8_t f1_bbc4(void)
{
	return kb(0x2433);
}

/* F1:BBC8 */
void f1_bbc8(void)
{
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8;
	if (kb(0x2433) == 1 && kb(0x242B) == 5) {
		ksb(0x2404, kb(0x23CD));
		q1 = km(0x23E0);
		q2 = km(0x23A9);
		k = 8;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		q3 = km(0x23D0);
		q4 = km(0x2399);
		k2 = 8;
		for (;;) {
			b16s(q3, b16(q4));
			if (k2 == 1) break;
			q3 += 2;
			q4 += 2;
			k2--;
		}
		q5 = km(0x23FA);
		q6 = km(0x23C3);
		k3 = 5;
		for (;;) {
			b16s(q5, b16(q6));
			if (k3 == 1) break;
			q5 += 2;
			q6 += 2;
			k3--;
		}
		q7 = km(0x23F0);
		q8 = km(0x23B9);
		k4 = 5;
		for (;;) {
			b16s(q7, b16(q8));
			if (k4 == 1) break;
			q7 += 2;
			q8 += 2;
			k4--;
		}
		ksb(0x2434, 1);
	}
}

/* F1:BC26 */
uint8_t f1_bc26(uint8_t *p)
{
	uint8_t f[7];
	f[6] = 0;
	if (!p) spas_bgnd(0x7C7C2Fu);
	if (p && kb(0x2433) == 1) {
		f1_b492(kb(0x23CD), km(0x23C3), km(0x23A9), km(0x23B9), km(0x2399), f);
		b16s(p, b16(f));
		b16s(p + 2, b16(f + 2));
		b32s(p + 4, b16(f + 4));
		f[6] = 1;
	}
	return f[6];
}

/* F1:BC72 */
uint8_t f1_bc72(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	int32_t l;
	uint32_t l2;
	uint8_t k;
	uint8_t *q1, *q2;
	k = 0;
	b16s(p3, b16(p + 6));
	b16s(p3 + 2, b16(p + 8));
	l = mul32(b32(p3), (int16_t)b16(p2)) / 0x4000;
	l2 = (uint32_t)sub32((int16_t)b16(p2 + 2), l);
	b16s(p3 + 6, l2);
	b16s(p3 + 4, (int32_t)l2 >> 16);
	if ((int8_t)p3[0] < 0 || (int16_t)b16(p2) < 0 || (l >> 16) >> 8 < 0) {
		if (b32(p3) > 0) {
			q2 = p3;
		} else if ((int16_t)b16(p2) > 0) {
			q2 = p3;
		} else {
			if ((l >> 16) >> 8 >= 0) goto L1;
			q2 = p3;
		}
		if ((int8_t)q2[0] < 0) {
			q1 = q2;
		} else if ((int16_t)b16(p2) > 0) {
			q1 = q2;
		} else {
			if (l <= 0) goto L1;
			q1 = p3;
		}
		if (b32(q1) > 0 || (int16_t)b16(p2) < 0 || l > 0) return k;
	}
L1:;
	k = 1;
	return k;
}

/* F1:BD04 */
uint8_t f1_bd04(uint8_t *p, uint8_t *p2)
{
	int32_t l;
	uint32_t l2;
	uint8_t k;
	k = 0;
	l = mul32(b32(p), (int16_t)b16(p2)) / 0x4000;
	b16s(p2 + 2, b16(p + 6) + (int16_t)l);
	l2 = (uint32_t)add32(b32(p + 4), l);
	if ((uint32_t)(int16_t)b16(p2 + 2) >> 16 == l2 >> 16 && b16(p2 + 2) == (uint16_t)l2) k = 1;
	return k;
}

/* F1:BD56 */
uint8_t f1_bd56(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	int16_t n1;
	int32_t l2;
	uint16_t n2, n3;
	uint32_t l, l3, l4, l5;
	uint8_t k;
	k = 0;
	l = (uint32_t)sub32(b32(p2 + 4), b32(p + 4));
	l2 = sub32(b32(p), b32(p2));
	n1 = div32((int32_t)((uint32_t)((uint32_t)shl32((int32_t)l, 14) >> 16) << 16 | ((uint8_t)((uint8_t)l << 6) << 8)), l2);
	b16s(p3, n1);
	l3 = (uint32_t)(mul32(b32(p), n1) / 0x4000);
	n2 = add32(b32(p + 4), (int32_t)l3) >> 16;
	n3 = b16(p + 6) + (int16_t)l3;
	b16s(p3 + 2, n3);
	l4 = (uint32_t)(int16_t)b16(p3);
	if ((uint32_t)div32((int32_t)((uint32_t)((uint32_t)shl32((int32_t)l, 14) >> 16) << 16 | ((uint8_t)((uint8_t)l << 6) << 8)), l2) >> 16 == l4 >> 16 && n1 == (int16_t)l4) {
		l5 = (uint32_t)(int16_t)b16(p3 + 2);
		if (n2 == l5 >> 16 && n3 == (uint16_t)l5) k = 1;
	}
	return k;
}

/* F1:BDF8 */
uint8_t f1_bdf8(uint8_t *p, uint8_t *p2, int16_t a, uint8_t *p3)
{
	int32_t l;
	uint32_t l2;
	uint8_t k;
	k = 0;
	l = div32(a * 0x4000, (int16_t)b16(p2 + 4));
	b16s(p3 + 6, b16(p + 6) + (int16_t)l);
	b16s(p3 + 4, ((uint16_t)(int8_t)p3[6] >> 8) << 8 | ((uint16_t)(int8_t)p3[6] >> 8));
	l2 = (uint32_t)add32(b32(p + 4), l);
	if (b16(p3 + 4) == l2 >> 16 && b16(p3 + 6) == (uint16_t)l2) k = 1;
	b16s(p3, b16(p));
	b16s(p3 + 2, b16(p + 2));
	return k;
}

/* F1:BE61 */
uint8_t f1_be61(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, uint8_t *p5)
{
	uint8_t f[16];
	uint16_t n1;
	uint8_t k, k2, k3;
	if (a >= 0) n1 = a;
	else n1 = -a;
	b32s(p5, n1);
	if (!f1_bdf8(p, p3, a, f) || 0) k = 0;
	else k = 1;
	if (!f1_bdf8(p2, p4, a, f + 8) || k == 0) k2 = 0;
	else k2 = 1;
	if (!f1_bd56(f, f + 8, p5 + 4) || k2 == 0) k3 = 0;
	else k3 = 1;
	return k3;
}

/* F1:BEE4 */
void f1_bee4(uint16_t a, uint8_t *p)
{
	b16s(p, a);
	b16s(p + 2, f7_a398(a));
	b16s(p + 4, f7_a3d1(a));
	f1_bf89(p);
}

/* F1:BF03 */
uint8_t f1_bf03(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6, uint8_t *p7)
{
	uint8_t k, k2;
	if (!f1_bd56(p, p2, p7) || 0) k = 0;
	else k = 1;
	f1_bee4(((int16_t)((int16_t)b16(p3) + (int16_t)b16(p4)) - 0x8000) / 2, p6);
	if (!f1_bc72(p6, p7, p5) || k == 0) k2 = 0;
	else k2 = 1;
	return k2;
}

/* F1:BF6B */
int32_t f1_bf6b(uint16_t a)
{
	uint8_t f[10];
	b16s(f + 2, f7_a398(a));
	b16s(f + 4, f7_a3d1(a));
	f1_bf89(f);
	return (uint32_t)b32(f + 6);
}

/* F1:BF89 */
void f1_bf89(uint8_t *p)
{
	int32_t l;
	uint16_t n1;
	uint32_t l2;
	uint8_t *q1;
	if (b16(p + 4) != 0) {
		l = (int16_t)b16(p + 4);
		l2 = (uint32_t)div32((int16_t)b16(p + 2) * 0x4000, l);
		b16s(p + 8, div32((int16_t)b16(p + 2) * 0x4000, l));
		b16s(p + 6, (int32_t)l2 >> 16);
	} else {
		if ((int16_t)b16(p + 2) <= 0) {
			b16s(p + 8, 0);
			q1 = p;
			n1 = 0x8000;
		} else {
			b16s(p + 8, -1);
			q1 = p;
			n1 = 0x7FFF;
		}
		b16s(q1 + 6, n1);
	}
}
