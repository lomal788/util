/* 주차 공간 탐지: 원본 F9 의 함수 9개 (F9:8929–F9:8C63). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F9:8929 */
void f9_8929(void)
{
	uint8_t k, k2, k3, k4;
	k = 0;
	k2 = 0;
	for (;;) {
		ksb(0x3541 + k2, 0);
		ksb(0x353F + k2, 0);
		k++;
		if (k >= 2) break;
		k2 = k;
	}
	ksw(0x353D, 0);
	k3 = 0;
	k4 = 0;
	for (;;) {
		ksw(0x352D + k4 * 2, 0);
		k3++;
		if (k3 >= 8) break;
		k4 = k3;
	}
	ksw(0x352B, 0);
	ksl(0x3527, 0);
}

/* F9:8987 */
uint16_t f9_8987(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint16_t b)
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

/* F9:89F6 */
uint8_t f9_89f6(uint16_t a, uint16_t b)
{
	uint8_t k, k2, k3;
	k = 0;
	if (a == kw(0x3522)) k2 = 0;
	else k2 = 1;
	k3 = k2;
	if (b != kw(0x3520)) k3 |= 1;
	ksw(0x3520, b);
	ksw(0x3522, a);
	ksw(0x353D, kw(0x353D) + kw(0x1262));
	if (kw(0x124C) <= kw(0x353D)) k = 1;
	if (k3 != 0) ksw(0x353D, 0);
	return k;
}

/* F9:8A37 */
void f9_8a37(uint16_t a, uint8_t b, int16_t c, uint16_t d, uint16_t e)
{
	int16_t n2, n3, n4, n6;
	uint16_t n1, n5;
	uint8_t k, k2, k3, k4;
	n1 = f9_8987(km(0x352D), km(0x352B), km(0x3527), a, 8);
	if (f9_89f6(d, e)) ksw(0x3525, n1);
	n2 = n1 - kw(0x3525);
	if (b != 0) {
		k3 = 0;
		k4 = 0;
		for (;;) {
			ksb(0x353F + k4, 0);
			ksb(0x3541 + k4, 0);
			k3++;
			if (k3 >= 2) return;
			k4 = k3;
		}
	}
	if (c >= 0) n3 = c;
	else n3 = -c;
	n4 = n3;
	k = 0;
	k2 = 0;
	for (;;) {
		n5 = k2 * 2;
		if (n2 >= 0) n6 = n2;
		else n6 = -n2;
		if (n6 < (int16_t)kw(0x1243 + n5) || n4 < (int16_t)kw(0x1247 + k * 2) || kb(0x3524) != 0) {
			ksb(0x353F + k, 0);
			ksb(0x3541 + k, 0);
		} else {
			ksb(0x353F + k, 1);
			if (n2 <= 0) {
				if (n2 >= 0) goto L1;
			} else {
				if (c > 0) goto L2;
				if (n2 >> 8 >= 0) goto L1;
			}
			if (c >> 8 < 0) goto L2;
L1:;
			ksb(0x3541 + k, 255);
			goto L3;
L2:;
			ksb(0x3541 + k, 1);
		}
L3:;
		k++;
		if (k >= 2) return;
		k2 = k;
	}
}

/* F9:8B07 */
void f9_8b07(void)
{
	ksl(0x3548, 0);
	ksl(0x3544, 0);
	ksb(0x1314, 1);
	ksb(0x1315, 0);
	ksb(0x1316, 0);
	ksb(0x1317, 0);
	ksl(0x1318, 0);
}

/* F9:8B2A */
uint8_t f9_8b2a(uint16_t a, uint16_t b, int16_t c)
{
	uint16_t n1;
	uint8_t k;
	ksw(0x354A, kw(0x354A) + 1);
	if ((int16_t)kw(0x1254) < c) {
		if ((int16_t)kw(0x1256) < c) ksb(0x1316, 0);
		else ksw(0x3544, f9_8c63(b, c));
		ksb(0x1314, 0);
		ksw(0x354A, 0);
		ksb(0x1315, 0);
		ksb(0x1317, 0);
		k = kb(0x3545);
	} else {
		n1 = f9_8b8b(a, b);
		ksw(0x3544, n1);
		k = n1;
	}
	return k;
}

/* F9:8B72 */
uint16_t f9_8b72(int16_t a, int16_t b)
{
	uint16_t n1, n2;
	if (a <= b) {
		if (b <= a) {
			n2 = 0;
			return n2;
		}
		n1 = -1;
	} else {
		n1 = 1;
	}
	n2 = n1;
	return n2;
}

/* F9:8B8B */
uint16_t f9_8b8b(int16_t a, int16_t b)
{
	int16_t n2;
	uint16_t n1, n3, n4;
	n1 = kw(0x3544);
	ksw(0x3548, kw(0x3548) + 1);
	if (kb(0x1315) == 0) {
		ksb(0x1315, 1);
		ksb(0x1317, 1);
		ksb(0x131C, 0);
		ksw(0x3544, 0);
		n1 = 0;
		ksl(0x3548, 0);
	}
	if (kb(0x1314) == 0) {
		ksb(0x1314, 1);
		ksw(0x1318, a);
	}
	if (a < (int16_t)kw(0x1318) && kw(0x1260) <= kw(0x3548)) ksw(0x1318, a);
	if (a <= (int16_t)kw(0x1252) && kb(0x1317) != 0) {
		if (b >= 0) n2 = b;
		else n2 = -b;
		n3 = n2;
		if ((int16_t)kw(0x131A) >= 0) n4 = kw(0x131A);
		else n4 = -((int16_t)kw(0x131A));
		if ((uint16_t)(n3 - n4) <= kw(0x125C)) {
			if (kw(0x354A) < kw(0x125A)) goto L1;
			ksw(0x3546, b);
			ksb(0x131C, 1);
			ksw(0x131A, b);
			ksw(0x354A, 0);
			ksb(0x1317, 0);
			goto L1;
		}
		ksw(0x131A, b);
	}
	ksw(0x354A, 0);
L1:;
	if ((int16_t)((int16_t)kw(0x1318) + (int16_t)kw(0x1258)) < a && kw(0x1260) <= kw(0x3548)) {
		ksw(0x1318, kw(0x1254));
		ksb(0x1314, 0);
		if (kb(0x131C) != 0) n1 = f9_8b72(b, kw(0x3546));
	}
	return n1;
}

/* F9:8C63 */
uint16_t f9_8c63(int16_t a, int16_t b)
{
	int16_t n3, n4, n7, n9, n10;
	uint16_t n1, n2, n5, n6, n8, n11;
	n1 = kw(0x3544);
	if ((int16_t)kw(0x3546) >= 0) n2 = kw(0x3546);
	else n2 = -((int16_t)kw(0x3546));
	n3 = n2;
	if (a >= 0) n4 = a;
	else n4 = -a;
	if (n4 < n3) {
		if (a >= 0) n9 = a;
		else n9 = -a;
		n10 = n9;
		if ((int16_t)kw(0x3546) >= 0) n11 = kw(0x3546);
		else n11 = -((int16_t)kw(0x3546));
		n8 = n11 - n10;
	} else {
		if ((int16_t)kw(0x3546) >= 0) n5 = kw(0x3546);
		else n5 = -((int16_t)kw(0x3546));
		n6 = n5;
		if (a >= 0) n7 = a;
		else n7 = -a;
		n8 = n7 - n6;
	}
	if (n8 <= kw(0x125E)) {
		ksb(0x1316, 0);
		ksw(0x131D, 0);
	} else {
		if (kb(0x1316) == 0) {
			ksb(0x1316, 1);
			ksw(0x131D, 0);
		}
		if (b < (int16_t)kw(0x131D) || kw(0x131D) == 0) ksw(0x131D, b);
		if ((int16_t)((int16_t)kw(0x131D) + (int16_t)kw(0x1258)) < b) n1 = f9_8b72(a, kw(0x3546));
	}
	return n1;
}
