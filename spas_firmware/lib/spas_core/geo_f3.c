/* 탐지와 조향이 같이 쓰는 함수: 원본 F3 의 함수 18개 (F3:8E86–F3:BB63). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F3:8E86 */
int32_t f3_8e86(int32_t a, uint8_t b)
{
	int32_t l;
	if (b < 32) {
		if ((a >> 16) >> 8 < 0) l = sub32(0, sar32(sub32(0, a), b));
		else l = sar32(a, b);
	} else {
		l = 0;
	}
	return (uint32_t)l;
}

/* F3:8F05 */
int32_t f3_8f05(int32_t a)
{
	return (uint32_t)sub32(0, a);
}

/* F3:8F0E */
int32_t f3_8f0e(int32_t a)
{
	return (uint32_t)f3_8e86(a, 1);
}

/* F3:8F1C */
int32_t f3_8f1c(uint32_t a, uint16_t b)
{
	int32_t l;
	if (a >= 0x80000000u) l = f3_8f05((int32_t)udiv32((uint32_t)f3_8f05((int32_t)a), b));
	else l = (int32_t)udiv32(a, b);
	return (uint32_t)l;
}

/* F3:8F77 */
uint16_t f3_8f77(uint32_t a)
{
	return add32((int32_t)a, 0x8000) >> 16;
}

/* F3:8FEA */
void f3_8fea(uint8_t *p)
{
	p[0]++;
	if (p[0] >= 16) p[0] = 0;
}

/* F3:8FFB */
void f3_8ffb(uint8_t *p)
{
	if (p[0] != 0) p[0]--;
	else p[0] = 15;
}

/* F3:97D8 */
void f3_97d8(uint8_t *p, uint8_t a)
{
	int16_t n4, n5;
	int32_t l2;
	uint16_t n1, n2, n3, n6, n7, n8, n9, n10, n11;
	uint32_t l, l3, l4, l5, l6 = 0;
	if (kl(0xAD85 + a * 4) != 0) {
		l = (uint32_t)kl(0xAD85 + a * 4);
		n1 = kw(0xAC87 + a * 4);
		n2 = kw(0xAC85 + a * 4);
		l2 = f3_8f0e((int32_t)((uint32_t)n2 << 16 | n1));
		n3 = p[14] * 256;
		l3 = (uint32_t)add32(add32((int32_t)((uint32_t)b16(p + 6) << 16 | (uint8_t)n3), n3), l2);
		n4 = f7_a3d1(f3_8f77((int32_t)l3));
		n5 = f7_a398(f3_8f77((int32_t)l3));
		l4 = f3_8e86(mul32(f3_8e86((int32_t)l, 12), n4), 2);
		l5 = f3_8e86(mul32(f3_8e86((int32_t)l, 12), n5), 2);
		if (((int32_t)l >> 16) >> 8 < 0) l = (uint32_t)sub32(0, (int32_t)l);
		n6 = b16(p + 8);
		n7 = add32(add32((int32_t)((uint32_t)b16(p) << 16 | 0), n6), (int32_t)l4) >> 16;
		n8 = b16(p + 10);
		n9 = add32(add32((int32_t)((uint32_t)b16(p + 2) << 16 | 0), n8), (int32_t)l5) >> 16;
		n10 = b16(p + 12);
		n11 = add32(add32((int32_t)((uint32_t)b16(p + 4) << 16 | 0), n10), (int32_t)l) >> 16;
		l6 = (uint32_t)(((int32_t)l6 & -0x1000000) | ((uint32_t)add32(f3_8f0e((int32_t)((uint32_t)n2 << 16 | n1)), (int32_t)l3) >> 8));
		b16s(p + 12, n10 + (int16_t)l);
		b16s(p + 8, n6 + (int16_t)l4);
		b16s(p + 10, n8 + (int16_t)l5);
		p[14] = l6;
		b16s(p + 4, n11);
		b16s(p, n7);
		b16s(p + 2, n9);
		b16s(p + 6, l6 >> 8);
	}
}

/* F3:9D80 */
void f3_9d80(uint8_t *p)
{
	uint8_t f[1];
	if (!p) spas_bgnd(0x7CDD86u);
	if (p) {
		if (kb(0xAC84) == 0) spas_bgnd(0x7CDD91u);
		f[0] = kb(0x26F6);
		for (;;) {
			if (f[0] == kb(0x26F7)) return;
			f3_97d8(p, f[0]);
			f3_8fea(f);
		}
	}
}

/* F3:9DB3 */
void f3_9db3(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a, uint16_t b)
{
	int16_t n1, n2, n3, n4;
	int32_t l3, l6;
	uint16_t n5, n6, n7, n8;
	uint32_t l, l2, l4, l5;
	n1 = f7_a3d1(a);
	n2 = f7_a398(a);
	if (!p || !p2 || !p3) spas_bgnd(0x7CDDD8u);
	if (p && p2 && p3) {
		n3 = b16(p) - b16(p3);
		n4 = b16(p + 2) - b16(p3 + 2);
		l = (uint32_t)(b16(p + 10) * n2);
		n5 = (int16_t)(b16(p + 8) * n1) + (int16_t)l;
		l2 = (uint32_t)add32(add32(n3 * n1, n4 * n2), add32(b16(p + 8) * n1, (int32_t)l) >> 16);
		l3 = f3_8e86((int32_t)l2, 14);
		n6 = (uint32_t)add32((int32_t)((uint32_t)(uint16_t)l2 << 16 | 0), n5) >> 14;
		l4 = (uint32_t)(b16(p + 8) * n2);
		n7 = (int16_t)(b16(p + 10) * n1) - (int16_t)l4;
		l5 = (uint32_t)(n4 * n1 - n3 * n2 + (sub32(b16(p + 10) * n1, (int32_t)l4) >> 16));
		l6 = f3_8e86((int32_t)l5, 14);
		n8 = (uint32_t)add32((int32_t)((uint32_t)(uint16_t)l5 << 16 | 0), n7) >> 14;
		b16s(p2, l3);
		b16s(p2 + 2, l6);
		if (b16(p + 4) <= b) b16s(p2 + 4, 0);
		else b16s(p2 + 4, b16(p + 4) - b);
		b16s(p2 + 6, b16(p + 6) - a);
		b16s(p2 + 8, n6);
		b16s(p2 + 10, n8);
		b16s(p2 + 12, b16(p + 12));
		p2[14] = p[14];
	}
}

/* F3:A2B3 */
void f3_a2b3(uint8_t *p)
{
	if (!p) spas_bgnd(0x7CE2B8u);
	if (p) {
		b16s(p, kw(0xAE7B));
		b16s(p + 2, kw(0xAE7D));
		b16s(p + 4, kw(0xAE7F));
	}
}

/* F3:A2F8 */
void f3_a2f8(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b, uint8_t c)
{
	if (!p) spas_bgnd(0x7CE2FDu);
	if (p) {
		b16s(p, b16(p2));
		b16s(p + 2, b16(p2 + 2));
		b16s(p + 4, a);
		b16s(p + 6, b);
		if (c == 0) {
			b16s(p + 8, c);
			b16s(p + 10, b16(p + 8));
			b16s(p + 12, 0);
			p[14] = 0;
		}
	}
}

/* F3:B00C */
void f3_b00c(void)
{
	int8_t k;
	uint16_t n1, n2;
	ksw(0x2814, kw(0x365F) + 0x2710);
	ksl(0x3627, 0);
	ksb(0x3626, 0);
	ksw(0x361E, kb(0x3668) * 100 + 600);
	ksw(0x3620, kw(0x3652) * 2 + kw(0x361E));
	if ((int8_t)kb(0x3663) <= (int8_t)kb(0x3662)) {
		if ((int8_t)kb(0x3662) <= (int8_t)kb(0x3663)) {
			ksw(0x362C, 0);
			n1 = 0;
			goto L1;
		}
		ksw(0x362C, (int8_t)kb(0x3662) * 100);
		k = kb(0x3663);
	} else {
		ksw(0x362C, (int8_t)kb(0x3663) * 100);
		k = kb(0x3662);
	}
	n1 = k * 100;
L1:;
	ksl(0x362E, n1);
	ksw(0x3632, 0);
	ksw(0x2775, 127);
	ksw(0x3622, kb(0x3665) * 100);
	ksw(0x2812, kb(0x3661) * 10);
	f3_b0c2();
	if (kb(0x3650) == 0) {
		ksw(0x280E, kb(0x3650));
		ksw(0x2810, kw(0x280E));
	} else {
		n2 = kb(0x3650) * 10 - 50;
		ksl(0x280E, mul32(n2, n2));
	}
	ksb(0x2774, 2);
	ksb(0x3624, 0);
	ksb(0x2773, 2);
	ksb(0x2772, 0);
}

/* F3:B0C2 */
void f3_b0c2(void)
{
	int16_t n2, n3, n5, n6;
	uint16_t n1, n4;
	n1 = 0 - kw(0x3640);
	n2 = f7_a398(n1);
	n3 = f7_a3d1(n1);
	ksw(0x3638, (uint32_t)(kw(0x3642) * n3) >> 14);
	ksw(0x363A, (uint32_t)(kw(0x3642) * n2) >> 14);
	ksw(0x3634, -((int16_t)kw(0x3644)));
	n4 = kw(0x3640);
	n5 = f7_a398(n4);
	n6 = f7_a3d1(n4);
	ksw(0x363C, (uint32_t)(kw(0x3642) * n6) >> 14);
	ksw(0x363E, (uint32_t)(kw(0x3642) * n5) >> 14);
	ksw(0x3636, kw(0x3644));
}

/* F3:B159 */
uint8_t f3_b159(uint8_t *p)
{
	uint8_t k;
	k = 0;
	if (b16(p) <= 3000 && b16(p + 2) >= 500 && b16(p + 2) <= 5000 && b16(p + 4) <= 0x2AA8 && b16(p + 6) >= 2000 && b16(p + 6) <= 0x4E1F && (b16(p + 8) >= 2001 || b16(p + 8) == 0) && b16(p + 8) <= 0x4E1F && p[10] <= 100 && b16(p + 11) <= 3000 && b16(p + 13) >= 2000 && b16(p + 13) <= 5000 && p[15] >= 30 && p[15] <= 70 && (int8_t)p[16] >= -90 && (int8_t)p[16] <= 90 && (int8_t)p[17] >= -90 && (int8_t)p[17] <= 90 && p[18] <= 30 && p[19] <= 50 && (p[20] == 0 || p[20] == 1 || p[20] == 2)) k = 1;
	return k;
}

/* F3:B1F8 */
uint8_t f3_b1f8(uint8_t *p)
{
	uint8_t k;
	k = 0;
	if ((p[16] >= 40 && p[16] <= 60) || p[16] == 0) k = 1;
	return k;
}

/* F3:B7CC */
void f3_b7cc(uint8_t *p)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p + k2 * 2, 0);
		b16s(p + k2 * 2 + 10, 0);
		k++;
		if (k >= 4) break;
		k2 = k;
	}
	b16s(p + 8, 0);
	b32s(p + 18, 0);
}

/* F3:BB63 */
void f3_bb63(void)
{
	uint8_t k, k2, k3, k4;
	ksb(0x277B, 0);
	k = f3_b159(km(0x3652));
	k2 = f3_b1f8(km(0x3640));
	if (k != 0 && k2 != 0) {
		k3 = f2_bdf5(km(0x28A9), 1);
		k4 = f2_bdf5(km(0x2816), 2);
		if (k3 == 0 || k4 == 0) spas_bgnd(0x7CFBA7u);
		if (k3 != 0 && k4 != 0) {
			f3_b7cc(km(0x27AD));
			f3_b7cc(km(0x27C3));
			f3_b7cc(km(0x2781));
			f3_b7cc(km(0x2797));
			f2_be6c(km(0x27FF), 0);
			f2_be6c(km(0x27F0), 0);
			f2_be6c(km(0x27E1), 0);
			ksl(0x27DD, -0x13880000);
			ksl(0x27D9, -0x13880000);
			f3_b00c();
			ksb(0x362B, 0);
			ksb(0x2778, 1);
			ksb(0x277B, 1);
		}
	}
}
