/* 주차 공간 탐지: 원본 F7 의 함수 31개 (F7:9000–F7:BC9F). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F7:9000 */
void f7_9000(void)
{
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9, k10, k11, k12;
	ksb(0x2FDE, 0);
	ksb(0x3060, 0);
	ksw(0x3081, 0);
	ksl(0x308E, 0);
	ksl(0x308A, 0);
	ksb(0x3085, 0);
	ksw(0x3083, 0);
	ksb(0x305F, 0);
	k = 0;
	k2 = 0;
	for (;;) {
		ksb(0x3061 + k2, 0);
		k++;
		if (k >= 30) break;
		k2 = k;
	}
	ksl(0x3092, 0);
	k3 = 0;
	k4 = 0;
	for (;;) {
		ksw(0x304D + k4 * 2, 0);
		k3++;
		if (k3 >= 8) break;
		k4 = k3;
	}
	ksw(0x304B, 0);
	ksl(0x3047, 0);
	k5 = 0;
	k6 = 0;
	for (;;) {
		ksw(0x3027 + k6 * 2, 0);
		k5++;
		if (k5 >= 16) break;
		k6 = k5;
	}
	ksw(0x3025, 0);
	ksl(0x3021, 0);
	k7 = 0;
	k8 = 0;
	for (;;) {
		ksw(0x3011 + k8 * 2, 0);
		k7++;
		if (k7 >= 8) break;
		k8 = k7;
	}
	ksw(0x300F, 0);
	ksl(0x300B, 0);
	k9 = 0;
	k10 = 0;
	for (;;) {
		ksw(0x2FFB + k10 * 2, 0);
		k9++;
		if (k9 >= 8) break;
		k10 = k9;
	}
	ksw(0x2FF9, 0);
	ksl(0x2FF5, 0);
	k11 = 0;
	k12 = 0;
	for (;;) {
		ksw(0x2FE5 + k12 * 2, 0);
		k11++;
		if (k11 >= 8) break;
		k12 = k11;
	}
	ksw(0x2FE3, 0);
	ksl(0x2FDF, 0);
	ksb(0x3099, 0);
	ksb(0x3098, 0);
}

/* F7:90DF */
uint16_t f7_90df(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint16_t b)
{
	int32_t l, l2;
	uint16_t n1;
	uint32_t l3;
	n1 = b - 1;
	l = (int16_t)b16(p + (uint16_t)(((uint16_t)(b16(p2) - n1) & n1) * 2));
	l2 = a;
	l3 = (uint32_t)sub32(add32(b32(p3), l2), l);
	b16s(p3 + 2, b16(p3 + 2) + (int16_t)l2 - (int16_t)l);
	b16s(p3, (int32_t)l3 >> 16);
	b16s(p2, (uint16_t)(b16(p2) + 1) & n1);
	b16s(p + (uint16_t)(b16(p2) * 2), a);
	return div32(b32(p3), (uint16_t)(n1 + 1));
}

/* F7:914E */
uint16_t f7_914e(int16_t a)
{
	uint16_t n1;
	uint8_t k, k2;
	n1 = 0;
	k = 29;
	for (;;) {
		ksb(0x3061 + k, kb(0x3060 + k));
		n1 = kb(0x3061 + k) + n1;
		k2 = k;
		k = k2 - 1;
		if (k2 == 1) {
			ksb(0x3061, (uint8_t)f7_93a6(kw(0x30A3) - a / 32) >> 2);
			return n1 / 30 * 4;
		}
	}
}

/* F7:9192 */
void f7_9192(uint8_t a)
{
	ksb(0x3096, kb(0x3098));
	ksb(0x309F, a);
	ksb(0x2FDE, 0);
	ksb(0x3060, 1);
	ksw(0x307F, 0);
}

/* F7:91AD */
uint8_t f7_91ad(void)
{
	int16_t n2, n3;
	uint16_t n1;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9, k10, k11, k12, k13, k14, k15, k16, k17;
	n1 = f7_90df(km(0x3027), km(0x3025), km(0x3021), kw(0x30A3) << 5, 16);
	n2 = n1 - (kw(0x30A3) << 5);
	if (n2 >= 0) n3 = n2;
	else n3 = -n2;
	ksw(0x3094, kw(0x3094) + 1);
	if (n3 > 50) ksw(0x3094, 0);
	if ((uint16_t)(kw(0x3094) * 20) <= kw(0x1234)) k = 0;
	else k = 1;
	k2 = k;
	if (kw(0x308C) == kw(0x30AB)) k3 = 0;
	else k3 = 1;
	k4 = k3;
	if (kw(0x308A) == kw(0x30A9)) k5 = 0;
	else k5 = 1;
	k6 = k5;
	if (kw(0x3088) == kw(0x30A7)) k7 = 0;
	else k7 = 1;
	k8 = k7;
	if (kw(0x3086) == kw(0x30A5)) k9 = 0;
	else k9 = 1;
	ksw(0x3092, kw(0x3092) + 1);
	if (k4 != 0 || k6 != 0 || k8 != 0 || k9 != 0) ksw(0x3092, 0);
	if ((uint16_t)(kw(0x3092) * 20) <= kw(0x1236)) k10 = 0;
	else k10 = 1;
	k11 = k10;
	if (k2 == 0 || k11 == 0) k12 = 0;
	else k12 = 1;
	k13 = k12;
	if (kb(0x3085) == kb(0x30A2)) k14 = 0;
	else k14 = 1;
	if (k14 == 0 || k11 == 0) k15 = 0;
	else k15 = 1;
	k16 = k15;
	if (k13 != 0 || k16 != 0) k17 = 1;
	else k17 = k16;
	return k17;
}

/* F7:92AB */
uint16_t f7_92ab(uint8_t a, uint8_t b, uint16_t c)
{
	uint16_t n1, n2, n3, n4, n5, n6, n7;
	uint8_t k;
	k = 0;
	n1 = (c - kw(0x3090)) * 50;
	if (kw(0x3090) == 0 || c == 0) {
		n1 = 0;
		k = 1;
	}
	n2 = f7_90df(km(0x3011), km(0x300F), km(0x300B), n1, 8);
	n3 = f7_90df(km(0x2FFB), km(0x2FF9), km(0x2FF5), kw(0x30A3) << 5, 8);
	n4 = n3 - n2;
	if (k != 0) n4 = kw(0x308E);
	n5 = f7_90df(km(0x2FE5), km(0x2FE3), km(0x2FDF), n4, 8);
	if (a == 0) {
		if (b == 0) {
			n6 = kw(0x308E);
			n7 = n6;
		} else {
			n6 = n3;
			ksb(0x2FDE, 0);
			ksw(0x307F, 0);
			n7 = n3;
		}
	} else {
		n6 = n5;
		ksl(0x307F, 0);
		n7 = n6;
	}
	ksw(0x308E, n7);
	return n3 - n6;
}

/* F7:935E */
uint16_t f7_935e(int16_t a)
{
	return a * 1024 / 360;
}

/* F7:9370 */
uint16_t f7_9370(int16_t a, uint8_t b, uint16_t c)
{
	uint16_t n1;
	if (b == 0) n1 = a * 20 / 1000 + kw(0x3083);
	else n1 = c;
	ksw(0x3083, n1);
	return n1;
}

/* F7:939E */
uint8_t f7_939e(int8_t a)
{
	if (a < 0) return 0;
	return 1;
}

/* F7:93A6 */
uint16_t f7_93a6(int16_t a)
{
	int16_t n1;
	if (a <= 0) n1 = -a;
	else n1 = a;
	return n1;
}

/* F7:93B8 */
void f7_93b8(uint16_t a, uint16_t b, int16_t c, uint16_t d)
{
	int16_t n4;
	uint16_t n1, n2, n3;
	uint8_t k, k2;
	n1 = kw(0x123E) / 20;
	if (d >= 250) n2 = n1 + 750;
	else n2 = d * 3 + n1;
	n3 = n2;
	if (kb(0x3099) == 0) k = kb(0x123B);
	else k = kb(0x123C);
	k2 = k;
	if (c <= (int16_t)kw(0x305D) && n3 < b) {
		n4 = k2 * (int16_t)kw(0x305D) / 100;
		if (n4 < (int16_t)f7_93a6(a)) ksb(0x2FDE, 1);
	}
}

/* F7:9418 */
uint16_t f7_9418(int16_t a)
{
	uint16_t n1, n2, n3, n4;
	n1 = 0;
	n2 = kb(0x1242) * 50 / 10;
	if (kw(0x3081) <= n2) n3 = kw(0x3081);
	else n3 = n2;
	n4 = n3;
	if (kw(0x3081) != 0) n1 = div32(a * 50, n4);
	return n1;
}

/* F7:9457 */
uint16_t f7_9457(int16_t a)
{
	uint16_t n1, n2, n3, n4;
	if (-((int8_t)kb(0x309B)) >= -20) n1 = -((int8_t)kb(0x309B));
	else n1 = -20;
	n2 = n1;
	n3 = kw(0x1240);
	if (kb(0x309C) != 0) n4 = (int16_t)(a * (int16_t)((int16_t)kw(0x1232) - (int16_t)kw(0x1240))) / 512 + n3 + n2;
	else n4 = 1000;
	return n4;
}

/* F7:9495 */
uint16_t f7_9495(uint16_t a)
{
	uint16_t n1, n2;
	n1 = 200 / 20;
	if (kb(0x309C) != 0) n2 = (uint16_t)(a * 3) / 20 + n1;
	else n2 = 5;
	return n2;
}

/* F7:94BB */
void f7_94bb(uint8_t *p, uint8_t *p2, uint8_t a)
{
	int16_t n1, n2, n3, n4, n5, n9, n10;
	uint16_t n6, n7, n8, n11;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9, k10, k11, k12;
	n1 = 0;
	n2 = 0;
	k = 0;
	n3 = f7_93a6(b16(p2));
	k2 = f7_939e(p2[0]);
	if (f7_939e(kb(0x2FDC)) == k2) k3 = 0;
	else k3 = 1;
	k4 = k3;
	if (k4 == 0) n4 = n3 - kw(0x305D);
	else n4 = -((int16_t)(n3 + (int16_t)kw(0x305D)));
	k5 = kb(0x123D);
	if (k5 <= (int16_t)f7_93a6(n4)) {
		if (n4 <= 0) n6 = kb(0x123D) + n4;
		else n6 = n4 - kb(0x123D);
		n5 = n6;
	} else {
		n5 = 0;
	}
	n7 = f7_914e(b16(p));
	if (n3 <= (int16_t)kw(0x305D)) k6 = 0;
	else k6 = 1;
	k7 = k6;
	if (umod16(kw(0x3081), 100 / 20) != 100 / 20 - 1) k8 = 0;
	else k8 = 1;
	k9 = k8;
	n8 = f7_9495(n7);
	if (kw(0x3081) < n8) k9 = 0;
	n9 = f7_9457(n7);
	if (kb(0x3060) != 0) {
		n9 = kw(0x305D);
		k9 = 1;
	}
	if (k9 != 0 || k4 != 0) {
		if (k7 == 0) {
			if (n9 <= (int16_t)kw(0x305D) && kw(0x3081) != 0) {
				if (k4 == 0) {
					n1 = -n5;
					n10 = n5;
				} else {
					n5 = n3 + kw(0x305D);
					n1 = -n5;
					if (kw(0x3081) <= 200 / 20) goto L1;
					n10 = 0 - n5;
				}
				n2 = f7_9418(n10);
				k = 1;
L1:;
				f7_93b8(n5, kw(0x3081), n9, n7);
			}
		} else {
			n2 = f7_9418(n5);
			n1 = -n5;
			k = 1;
		}
	}
	if (k == 0) ksw(0x307F, kw(0x307F) + 1);
	else ksw(0x307F, 0);
	if (kb(0x3096) != 0) {
		if ((int16_t)kw(0x305D) <= (int16_t)kw(0x1240)) k10 = 0;
		else k10 = 1;
		if (f7_96a1(k10)) k11 = 0;
		else k11 = 1;
		ksb(0x3096, k11);
		if (kb(0x2FDE) != 0) k12 = 0;
		else k12 = 1;
		ksb(0x3096, k12 & kb(0x3096));
	}
	if (kb(0x3098) == 0) ksb(0x3096, 0);
	if ((int16_t)b16(p2) > 0) {
		n2 = -n2;
		n1 = -n1;
	}
	if (kb(0x3060) == 0) {
		if (a == 0) goto L2;
		b16s(p, b16(p) - n2);
		b16s(p2, b16(p2) - n1);
		n11 = kw(0x3083) - n1;
	} else {
		ksb(0x3060, 0);
		b16s(p2, kw(0x305D) * (int8_t)kb(0x309F));
		n11 = b16(p2);
	}
	ksw(0x3083, n11);
L2:;
	ksw(0x2FDC, b16(p2));
	ksw(0x3081, kw(0x3081) + 1);
}

/* F7:96A1 */
uint8_t f7_96a1(uint8_t a)
{
	uint8_t k;
	if (a != 0) ksw(0x307F, 0);
	if (kw(0x307F) <= kw(0x1239) / 20) k = 0;
	else k = 1;
	return k;
}

/* F7:96BE */
void f7_96be(void)
{
	uint8_t f[3];
	int16_t n2, n4;
	uint16_t n1, n3, n5, n6;
	uint8_t k, k2, k3, k4, k5, k6;
	ksw(0x305D, f7_90df(km(0x304D), km(0x304B), km(0x3047), f7_935e(kw(0x309D)), 8));
	k = f7_91ad();
	if (k != 0) f7_9192(1);
	if ((int16_t)kw(0x30A0) < (int16_t)kw(0x1232)) n1 = kw(0x305D);
	else n1 = f7_935e(kw(0x30A0));
	n2 = n1;
	n3 = (int8_t)kb(0x309F) * n2;
	if (n2 < (int16_t)kw(0x1232)) ksb(0x305F, 1);
	if (n2 <= 2048) {
		n4 = n2;
	} else {
		ksb(0x305F, 0);
		n4 = n2;
	}
	if (kb(0x305F) == 0) {
		if (n4 < (int16_t)kw(0x1232)) goto L1;
	} else if (n4 < 2048) goto L1;
	k2 = 0;
	goto L2;
L1:;
	k2 = 1;
L2:;
	k3 = k2;
	n5 = n3;
	k4 = k;
	if (k3 != 0) k5 = 0;
	else k5 = 1;
	n6 = f7_92ab(k5, k4, n5);
	if (k3 == 0 || k != 0) k6 = 1;
	else k6 = k;
	f[2] = k6;
	b16s(f, f7_9370(n6, f[2], n3));
	f7_94bb(km(0x308E), f, k3);
	if ((int8_t)f[0] >= 0) ksb(0x3097, 1);
	else ksb(0x3097, 255);
	if ((int16_t)kw(0x1230) < (int16_t)kw(0x30A0) || kb(0x1238) == 1) {
		ksb(0x3097, kb(0x30A2));
		ksb(0x3096, 1);
		ksb(0x2FDE, 0);
	}
	ksb(0x309F, kb(0x3097));
	ksw(0x3090, n3);
	ksw(0x308C, kw(0x30AB));
	ksw(0x308A, kw(0x30A9));
	ksw(0x3088, kw(0x30A7));
	ksw(0x3086, kw(0x30A5));
	ksb(0x3085, kb(0x30A2));
}

/* F7:A68B */
uint16_t f7_a68b(uint16_t a)
{
	return f7_a425(a);
}

/* F7:A690 */
int32_t f7_a690(uint32_t a, uint32_t b)
{
	uint32_t l;
	if (b >> 16 != 0 || (uint16_t)b != 0) l = udiv32(a, b);
	else l = 0xFFFFFFFFu;
	if ((uint8_t)a & 4) {
		l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | (uint16_t)((uint16_t)l + 1));
		if ((uint16_t)l == 0) l = (uint32_t)(int32_t)((uint32_t)(uint16_t)((l >> 16) + 1) << 16 | (uint16_t)l);
	}
	return l;
}

/* F7:A6C7 */
uint16_t f7_a6c7(uint16_t a)
{
	uint16_t n1, n2;
	uint32_t l;
	n1 = 1;
	l = f7_a690(a * 2400, 4369);
	if (l <= 0x4650) {
		n2 = l;
	} else {
		n1 = -1;
		n2 = -0x7360 - (int16_t)l;
	}
	return (int16_t)n2 * (int16_t)n1;
}

/* F7:A725 */
uint16_t f7_a725(uint16_t a)
{
	int32_t l;
	if ((int16_t)a >> 8 >= 0) {
		l = (int16_t)a;
	} else if ((uint16_t)(a + 0x8CA0) >= 0x8CA0) l = (int32_t)((uint32_t)((uint32_t)(int16_t)a >> 16) << 16 | (uint16_t)(a + 0x8CA0));
	else l = (int32_t)((uint32_t)(uint16_t)(((uint32_t)(int16_t)a >> 16) + 1) << 16 | (uint16_t)(a + 0x8CA0));
	return f7_a690(mul32(l, 4369), 2400);
}

/* F7:A7AC */
void f7_a7ac(uint8_t *p, uint8_t *p2, uint16_t a)
{
	uint16_t n1;
	if (!p2) spas_bgnd(0x7DE7B7u);
	if (!p) spas_bgnd(0x7DE7BDu);
	if (a == 0) spas_bgnd(0x7DE7C3u);
	n1 = 0;
	for (;;) {
		if (a <= n1) return;
		p2[n1] = p[n1];
		n1++;
	}
}

/* F7:A7DE */
uint8_t f7_a7de(void)
{
	uint16_t n1;
	uint8_t k;
	n1 = f7_bc9a();
	k = 0;
	if (n1 < (cfg_9a00() + 1) * 100) k = 1;
	return k;
}

/* F7:A801 */
void f7_a801(uint8_t a)
{
	uint8_t f[121];
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4;
	f[120] = f4_89c2(f);
	if (f[18] == 1) {
		if (a != 0) {
			if (a != 1) {
				spas_bgnd(0x7DE885u);
				return;
			}
			ksb(0x330B, f[120]);
			q3 = km(0x330C);
			q4 = f;
			k3 = 60;
			for (;;) {
				b16s(q3, b16(q4));
				if (k3 == 1) break;
				q3 += 2;
				q4 += 2;
				k3--;
			}
			if (kw(0xBB56) < b16(f + 19)) k2 = kb(0xBB55) & 0xFE;
			else k2 = kb(0xBB55) | 1;
		} else {
			ksb(0x3292, f[120]);
			q1 = km(0x3293);
			q2 = f;
			k = 60;
			for (;;) {
				b16s(q1, b16(q2));
				if (k == 1) break;
				q1 += 2;
				q2 += 2;
				k--;
			}
			if (kw(0xBB56) < b16(f + 19)) k2 = kb(0xBB55) & 0xFD;
			else k2 = kb(0xBB55) | 2;
		}
		ksb(0xBB55, k2);
	}
}

/* F7:A88B */
void f7_a88b(uint8_t a)
{
	uint8_t f[121];
	uint8_t k;
	f[120] = f4_8a08(f);
	if (f[18] == 2) {
		if (f[16] != 1) {
			if ((a == 0 && kb(0xBB55) & 8) || (a == 1 && kb(0xBB55) & 4)) f7_a92f(a, f, f[120]);
		} else if (!f7_a7de()) {
			if (a != 0) {
				if (a != 1) spas_bgnd(0x7DE8FCu);
				else kclr(0xBB55, 0x04);
			} else {
				kclr(0xBB55, 0x08);
			}
		} else {
			if (a != 0) {
				if (a != 1) {
					spas_bgnd(0x7DE8CAu);
					goto L1;
				}
				k = kb(0xBB55) | 4;
			} else {
				k = kb(0xBB55) | 8;
			}
			ksb(0xBB55, k);
L1:;
			f7_a98b(a, f, f[120]);
		}
	}
}

/* F7:A92F */
void f7_a92f(uint8_t a, uint8_t *p, uint8_t b)
{
	if (a != 0) {
		if (a != 1) {
			spas_bgnd(0x7DE986u);
		} else {
			f7_a7ac(p, km(0x31A1 + kb(0xBB53) * 121), 120);
			ksb(0x31A0 + kb(0xBB53) * 121, b);
		}
	} else {
		f7_a7ac(p, km(0x30AF + kb(0xBB54) * 121), 120);
		ksb(0x30AE + kb(0xBB54) * 121, b);
	}
}

/* F7:A98B */
void f7_a98b(uint8_t a, uint8_t *p, uint8_t b)
{
	uint8_t k;
	if (a != 0) {
		if (a == 1) {
			f7_a7ac(p, km(0x31A1 + kb(0xBB51) * 121), 120);
			ksb(0x31A0 + kb(0xBB51) * 121, b);
			ksb(0xBB4D, kb(0xBB53));
			if (kb(0xBB51) != 0) {
				if (kb(0xBB51) != 1) goto L1;
				ksb(0xBB51, kb(0xBB51) - 1);
				k = kb(0xBB51) + 1;
			} else {
				ksb(0xBB51, 1);
				k = 0;
			}
			ksb(0xBB53, k);
			return;
		}
	} else {
		f7_a7ac(p, km(0x30AF + kb(0xBB52) * 121), 120);
		ksb(0x30AE + kb(0xBB52) * 121, b);
		ksb(0xBB4E, kb(0xBB54));
		if (kb(0xBB52) == 0) {
			ksb(0xBB52, 1);
			ksb(0xBB54, 0);
			return;
		}
		if (kb(0xBB52) == 1) {
			ksb(0xBB52, kb(0xBB52) - 1);
			ksb(0xBB54, kb(0xBB52) + 1);
			return;
		}
	}
L1:;
	spas_bgnd(0x7DEA2Cu);
}

/* F7:AA31 */
void f7_aa31(void)
{
	uint8_t f[40];
	uint8_t k, k2;
	uint8_t *q1, *q2;
	f7_abac();
	f7_abcc();
	f7_ac33(1);
	f7_ac33(0);
	ksw(0xBB56, 0);
	ksb(0xBB55, 0);
	k = cfg_92d4();
	if (k == 0) {
		k2 = k;
	} else {
		q1 = nv_mem(n16(NV_BASEP));
		b16s(f, n8(n16(NV_BASEP) + 1390) * 10);
		b16s(f + 2, b16(q1 + 1391));
		b16s(f + 4, q1[1393] * 10);
		b16s(f + 6, q1[1394] * 10);
		b16s(f + 8, q1[1395] * 10);
		b16s(f + 10, q1[1396] * 10);
		b16s(f + 12, q1[1397] * 10);
		b16s(f + 14, q1[1398] * 10);
		b16s(f + 16, q1[1399] * 10);
		b16s(f + 18, q1[1400] * 10);
		b16s(f + 20, q1[1401] * 10);
		b16s(f + 22, q1[1402] * 10);
		b16s(f + 24, b16(q1 + 1403));
		b16s(f + 26, q1[1405] * 10);
		b16s(f + 28, q1[1406] * 10);
		f4_888f(f);
		q2 = nv_mem(n16(NV_BASEP));
		b16s(f + 30, n16(n16(NV_BASEP) + 860) + n16(n16(NV_BASEP) + 848));
		b16s(f + 32, b16(q2 + 862) + b16(q2 + 856));
		b16s(f + 34, b16(q2 + 854));
		b16s(f + 36, b16(q2 + 848) - b16(q2 + 852) - b16(q2 + 854));
		b16s(f + 38, b16(q2 + 852));
		f4_88c7(f + 30);
		ksw(0xBB56, n16(n16(NV_BASEP) + 841) + n16(n16(NV_BASEP) + 848));
		k2 = 1;
	}
	ksb(0xBB4C, k2);
}

/* F7:AB55 */
void f7_ab55(void)
{
	if (kb(0xBB4C) == 0) {
		f7_aa31();
	} else if (kb(0xBB4C) != 1) {
		spas_bgnd(0x7DEB5Eu);
		return;
	}
}

/* F7:AB66 */
void f7_ab66(uint8_t a)
{
	uint8_t k;
	if (kb(0xBB4C) != 0) {
		if (kb(0xBB4C) == 1) {
			if (a != 1) {
				if (a != 2) goto L1;
				f4_8922(e2_8e95());
				f7_a801(1);
				k = 1;
			} else {
				f4_8922(e2_8e91());
				f7_a801(0);
				k = 0;
			}
			f7_a88b(k);
			return;
		}
L1:;
		spas_bgnd(0x7DEBA7u);
	}
}

/* F7:BC9F */
uint16_t f7_bc9f(void)
{
	return kw(0xBB59) / 100;
}
