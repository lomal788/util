/* 주차 공간 탐지: 원본 E4 의 함수 51개 (E4:93A5–E4:BBAA). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* E4:93A5 */
uint8_t e4_93a5(uint8_t *p, uint8_t a)
{
	uint8_t k, k2, k3;
	k = a - 2;
	k2 = a - 1;
	for (;;) {
		if (k2 >= 12) return k;
		k3 = e4_b0c3(b16(p + k2 * 2 + 60), b16(p + k2 * 2 + 62), b16(p + a * 2 + 56));
		if (k3 != 0) return k;
		if ((uint16_t)(b16(p + k2 * 2 + 58) + 20) < b16(p + k2 * 2 + 60) && (uint16_t)(b16(p + k2 * 2 + 56) + 20) < b16(p + k2 * 2 + 60) && (uint16_t)(b16(p + k2 * 2 + 60) + 50) < b16(p + k2 * 2 + 62) && (uint16_t)(b16(p + k2 * 2 + 60) + 50) < b16(p + k2 * 2 + 64)) k3 = e4_b0e8(b16(p + k2 * 2 + 60), b16(p + a * 2 + 54), b16(p + a * 2 + 52), b16(p + a * 2 + 56));
		if (k3 != 0) k = k2;
		k2++;
	}
}

/* E4:94B3 */
uint8_t e4_94b3(uint8_t *p, uint8_t a)
{
	uint8_t k, k2, k3;
	k = a + 2;
	k2 = a + 1;
	for (;;) {
		if (k2 <= 4) return k;
		k3 = e4_b0c3(b16(p + k2 * 2 + 60), b16(p + k2 * 2 + 58), b16(p + a * 2 + 64));
		if (k3 != 0) return k;
		if ((uint16_t)(b16(p + k2 * 2 + 62) + 20) < b16(p + k2 * 2 + 60) && (uint16_t)(b16(p + k2 * 2 + 64) + 20) < b16(p + k2 * 2 + 60) && (uint16_t)(b16(p + k2 * 2 + 60) + 50) < b16(p + k2 * 2 + 58) && (uint16_t)(b16(p + k2 * 2 + 60) + 50) < b16(p + k2 * 2 + 56)) k3 = e4_b0e8(b16(p + k2 * 2 + 60), b16(p + a * 2 + 66), b16(p + a * 2 + 68), b16(p + a * 2 + 64));
		if (k3 != 0) k = k2;
		k2--;
	}
}

/* E4:95C2 */
void e4_95c2(uint8_t *p, uint8_t a)
{
	if (kb(0xA3EA) != 0) e4_baa0(p, 8, 13, 1, a);
	if (kb(0xA3EB) != 0) e4_baa0(p, 0, 7, 0, a);
}

/* E4:95FA */
void e4_95fa(uint8_t *p)
{
	uint8_t k, k2;
	if (b16(p + 114) != 3500 && b16(p + 106) != 3500) {
		if (e4_9c4f(p + 60, 9, 13, 0, 500)) {
			k = 12;
			k2 = 12;
			for (;;) {
				if (b16(p + k2 * 2 + 88) == 3500) b16s(p + k * 2 + 88, (b16(p + k * 2 + 90) >> 1) + (b16(p + 106) >> 1));
				if (b16(p + k * 2 + 88) < b16(p + k * 2 + 60)) b16s(p + k * 2 + 88, b16(p + k * 2 + 60));
				k--;
				if (k <= 9) return;
				k2 = k;
			}
		}
	}
}

/* E4:968C */
void e4_968c(uint8_t *p, uint8_t a)
{
	uint16_t n1, n2, n3;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	k = 0;
	if (a != 1) {
		n1 = kw(0xA3E0);
		n2 = kw(0xA3DE);
	} else {
		n1 = kw(0xA3E4);
		n2 = kw(0xA3E2);
	}
	n3 = n2;
	ksb(0xA3EB, 0);
	ksb(0xA3EA, 0);
	ksb(0xA3DD, 0);
	k2 = 1;
	k3 = 1;
	for (;;) {
		e4_a66e(p, k3);
		k4 = e4_9b5e(p + 88, k2 - 1, k2 + 1, 3500);
		if (k4 != 0 && k2 >= 10) {
			e4_9b0b(p, k2 - 1, 13, 0);
			k2 = 14;
		}
		if (k4 != 0 && k2 < 3) e4_9b0b(p, k2 - 1, k2 + 1, 0);
		if (k4 != 0 && k2 < 10) {
			if (k2 <= 2 || b16(p + k2 * 2 + 84) != 3500 || b16(p + k2 * 2 + 82) != 3500 || b16(p + k2 * 2 + 92) != 3500 || b16(p + k2 * 2 + 94) != 3500) {
				if (k2 < 9 && n1 < b16(p + 4) && k == 0) {
					k5 = e4_aa1f(p, k2 + 2, k2 + 3, k2 + 4);
					if (b16(p + k2 * 2 + 92) == 3500 && k5 != 0) k2++;
					if (k5 != 0) k2 = e4_9fe3(p, k2, a);
				}
				if (kb(0xA3EA) == 0 && k2 < 10 && k2 > 4 && n3 < b16(p + 4)) {
					k = e4_aa1f(p, k2 - 2, k2 - 3, k2 - 4);
					if (b16(p + k2 * 2 + 84) == 3500 && k != 0) k2--;
					if (k != 0) k2 = e4_9ec3(p, k2, a);
				}
				if (k != 0 || kb(0xA3EA) != 0 || k2 >= 12) goto L1;
				if (k2 == 10) {
					k6 = 0;
					k7 = k2 + 3;
					goto L2;
				}
			} else if (k2 == 7) {
				k2 = e4_a907(p, k2, a);
				goto L1;
			}
			k6 = 0;
			k7 = k2 + 1;
L2:;
			e4_9b0b(p, k2 - 1, k7, k6);
		}
L1:;
		k2++;
		if (k2 >= 13) {
			e4_af60(kb(0xA3EA), k, a);
			return;
		}
		k3 = k2;
	}
}

/* E4:9886 */
void e4_9886(uint8_t *p, uint8_t *p2, uint8_t a)
{
	int16_t n1;
	uint8_t k;
	k = 10;
	if (b16(p + 20) != 3500) {
		if (e4_9cfd(p, 9, 12, 10, 3500)) {
			b16s(p + k * 2, 3500);
			if (a != 0 && b16(p2 + k * 2 + 88) != 3500) b16s(p2 + k * 2 + 88, 3500);
		}
	}
	if (b16(p + k * 2) == 3500) {
		if (e4_9c4f(p, k - 2, k + 2, k, 300)) {
			b16s(p + k * 2, e4_9d6c(p, k - 2, k + 2, k));
			k += 2;
		}
	}
	if (k == 10) {
		if (b16(p + k * 2) == 3500 && b16(p + k * 2 - 2) != 3500 && b16(p + k * 2 + 2) != 3500 && (b16(p + k * 2 - 4) != 3500 || b16(p + k * 2 + 4) != 3500)) {
			if ((int16_t)b16(p + k * 2 - 2) < (int16_t)b16(p + k * 2 + 2)) n1 = b16(p + k * 2 + 2) - b16(p + k * 2 - 2);
			else n1 = b16(p + k * 2 - 2) - b16(p + k * 2 + 2);
			if (n1 < 100) b16s(p + k * 2, (b16(p + k * 2 - 2) >> 1) + (b16(p + k * 2 + 2) >> 1));
		}
		if (b16(p + k * 2) != 3500 && b16(p + k * 2 + 2) != 3500 && b16(p + k * 2 - 2) != 3500 && (uint16_t)(b16(p + k * 2 - 2) + 150) < b16(p + k * 2) && (uint16_t)(b16(p + k * 2 + 2) + 150) < b16(p + k * 2)) {
			if (e4_9cfd(p, k - 1, k + 2, k, 350)) {
				b16s(p + k * 2, (b16(p + k * 2 - 2) >> 1) + (b16(p + k * 2 + 2) >> 1));
				if (a != 0 && b16(p2 + k * 2 + 88) < b16(p + k * 2)) b16s(p + k * 2, b16(p2 + k * 2 + 88));
			}
		}
		if (b16(p2 + k * 2 + 88) == 3500) e4_9db1(p, k - 2, k + 1, k, k - 1, k - 2);
		if (a == 0) e4_a1cf(p, k);
	}
}

/* E4:9B0B */
void e4_9b0b(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	uint8_t k;
	k = a;
	for (;;) {
		if ((uint8_t)(b + 1) <= k) return;
		if (c == 0) b16s(p + k * 2 + 32, 3500);
		if (c == 1) b16s(p + k * 2 + 32, b16(p + k * 2 + 60));
		if (c == 2) b16s(p + k * 2 + 32, b16(p + k * 2 + 88));
		k++;
	}
}

/* E4:9B5E */
uint8_t e4_9b5e(uint8_t *p, uint8_t a, uint8_t b, uint16_t c)
{
	uint16_t n1;
	uint8_t k;
	n1 = 0;
	k = a;
	while (k < (uint8_t)(b + 1)) {
		if (c != 3500) {
			if (b16(p + k * 2) == 3500) goto L1;
		} else if (b16(p + k * 2) != 3500) goto L1;
		n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
L1:;
		k++;
	}
	if ((uint16_t)(b - a + 1) == n1 >> 8) n1 = (n1 >> 8) << 8 | 1;
	return n1;
}

/* E4:9BCA */
uint8_t e4_9bca(uint8_t *p, uint8_t a, uint8_t b, int16_t c)
{
	int16_t n2;
	uint16_t n1;
	uint8_t k, k2, k3, k4;
	k = 0;
	n1 = 0;
	k2 = a;
	k3 = a;
	while (k3 <= b) {
		k4 = k3 + 1;
		while (k4 <= b) {
			n1 = (n1 >> 8) << 8 | (uint8_t)(n1 + 1);
			if ((int16_t)b16(p + k2 * 2) < (int16_t)b16(p + k4 * 2)) n2 = b16(p + k4 * 2) - b16(p + k2 * 2);
			else n2 = b16(p + k2 * 2) - b16(p + k4 * 2);
			if (n2 <= c) n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
			k4++;
		}
		k2++;
		k3 = k2;
	}
	if (n1 >> 8 == (uint8_t)n1) k = 1;
	return k;
}

/* E4:9C4F */
uint8_t e4_9c4f(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, int16_t d)
{
	int16_t n2;
	uint16_t n1;
	uint8_t k, k2, k3, k4, k5;
	uint8_t *q1, *q2;
	k = 0;
	n1 = 0;
	k2 = a;
	k3 = a;
	while (k3 <= b) {
		if (k3 != c && b16(p + k3 * 2) != 3500) {
			k4 = k2 + 1;
			q1 = p;
			while (k4 <= b) {
				if (k4 == c) {
					k5 = k4;
				} else {
					n1 = (n1 >> 8) << 8 | (uint8_t)(n1 + 1);
					k5 = k4;
				}
				if ((int16_t)b16(q1 + k2 * 2) < (int16_t)b16(q1 + k5 * 2)) {
					q2 = p;
					n2 = b16(p + k4 * 2) - b16(p + k2 * 2);
				} else {
					q2 = q1;
					n2 = b16(q1 + k2 * 2) - b16(q1 + k4 * 2);
				}
				if (n2 <= d) n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
				k4++;
				q1 = q2;
			}
		}
		k2++;
		k3 = k2;
	}
	if (n1 >> 8 == (uint8_t)n1 && n1 >> 8 > 1) k = 1;
	return k;
}

/* E4:9CFD */
uint8_t e4_9cfd(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint16_t d)
{
	uint16_t n1;
	uint8_t k;
	n1 = 0;
	k = a;
	while (k < (uint8_t)(b + 1)) {
		if (k != c) {
			if (d != 3500) {
				if (b16(p + k * 2) == 3500) goto L1;
			} else if (b16(p + k * 2) != 3500) goto L1;
			n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
		}
L1:;
		k++;
	}
	if ((uint16_t)(b - a) == n1 >> 8) n1 = (n1 >> 8) << 8 | 1;
	return n1;
}

/* E4:9D6C */
uint16_t e4_9d6c(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	uint16_t n1;
	uint8_t k, k2;
	n1 = 0;
	k = 0;
	k2 = a;
	while (k2 < (uint8_t)(b + 1)) {
		if (k2 != c) {
			n1 = b16(p + k2 * 2) + n1;
			k++;
		}
		k2++;
	}
	if (k != 0) n1 = udiv16(n1, k);
	return n1;
}

/* E4:9DB1 */
void e4_9db1(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e)
{
	if (b16(p + c * 2) < b16(p + a * 2) && b16(p + c * 2) < b16(p + b * 2) && b16(p + c * 2) < b16(p + d * 2) && b16(p + c * 2) < b16(p + e * 2)) {
		if (e4_9c4f(p, a, b, c, 300)) {
			if (e4_9b5e(p, a, b, 0)) b16s(p + c * 2, (b16(p + d * 2) >> 1) + (b16(p + e * 2) >> 1));
		}
	}
}

/* E4:9E5A */
void e4_9e5a(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint16_t d)
{
	if (b16(p + c * 2) != d && b16(p + c * 2 + 2) != d) {
		if (e4_9b5e(p, a, c - 1, d)) {
			if (e4_9b5e(p, c + 2, b, d)) {
				b16s(p + c * 2, b16(p + c * 2 - 2));
				b16s(p + c * 2 + 2, b16(p + c * 2));
			}
		}
	}
}

/* E4:9EC3 */
uint8_t e4_9ec3(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t k, k2, k3, k4;
	k = 0;
	ksb(0xA3DD, 0);
	ksb(0xAB40, 0);
	k2 = e4_93a5(p, a);
	if ((k2 >= 8 && a < 5) || k2 < 8) {
		ksb(0xAB40, k2);
		ksb(0xA3EB, 1);
		if ((uint16_t)(a - 2) == k2) {
			if (k2 > 2) {
				if (k2 + 5 < 13) k = e4_b834(p + 60, k2 - 3, k2, k2 + 1, k2 + 5);
				if (k == 0) {
					if (e4_b571(p + 60, k2, k2 - 1, k2 - 2, k2 - 3)) {
						ksb(0xAB40, e4_b619(p + 60, k2, k2 + 1, k2 + 2, k2 + 3));
						goto L1;
					}
				}
				k3 = 0;
				goto L2;
			}
L1:;
			k3 = 1;
L2:;
			e4_b88b(p, k3);
		} else {
			e4_9b0b(p, 0, kb(0xAB40), 1);
			ksb(0xAB45, 0);
		}
		e4_b8c7(p, 0, kb(0xAB40) + 1, 13, a, b);
		e4_b92b(p + 32, kb(0xAB40), kb(0xAB40) - 1, 0, b);
		k4 = 14;
	} else {
		k4 = a + 1;
	}
	return k4;
}

/* E4:9FE3 */
uint8_t e4_9fe3(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t k, k2, k3, k4, k5, k6, k7;
	k = 0;
	k2 = e4_94b3(p, a);
	if (k2 <= 8) {
		k3 = k2;
		ksb(0xA3EA, 1);
		if (a + 2 == k2) {
			if (k2 > 4) k = e4_b834(p + 60, k2, k2 + 3, k2 - 5, k2 - 1);
			if (k == 0) {
				k2 = e4_b619(p + 60, k2, k2 - 1, k2 - 2, k2 - 3);
				k5 = 1;
				k6 = 13;
				k7 = k2;
				goto L1;
			}
			k4 = 2;
		} else {
			k4 = 1;
		}
		k5 = k4;
		k6 = 13;
		k7 = k3;
L1:;
		e4_9b0b(p, k7, k6, k5);
		e4_9b0b(p, 0, k2 - 1, 0);
		ksb(0xAB45, 0);
	}
	return e4_b6e7(p, k2, b);
}

/* E4:A099 */
void e4_a099(uint8_t *p, uint8_t a)
{
	uint16_t n1, n2;
	if (a >= 5 && a < 9) {
		if (b16(p + a * 2 + 86) == 3500) {
			if (e4_9c4f(p + 88, a + 3, a + 5, a, 300)) {
				n1 = e4_9d6c(p + 88, a + 3, a + 5, a);
				if ((uint16_t)(n1 + 800) < b16(p + a * 2 + 88)) {
					b16s(p + a * 2 + 88, 3500);
					if ((uint16_t)(n1 + 800) < b16(p + a * 2 + 90)) b32s(p + a * 2 + 88, 0xDAC0DAC);
				}
			}
		}
		if (b16(p + a * 2 + 90) == 3500) {
			if (e4_9c4f(p + 88, a - 5, a - 3, a, 300)) {
				n2 = e4_9d6c(p + 88, a - 5, a - 3, a);
				if ((uint16_t)(n2 + 800) < b16(p + a * 2 + 88)) {
					b16s(p + a * 2 + 88, 3500);
					if ((uint16_t)(n2 + 800) < b16(p + a * 2 + 86)) b32s(p + a * 2 + 86, 0xDAC0DAC);
				}
			}
		}
	}
}

/* E4:A1CF */
void e4_a1cf(uint8_t *p, uint8_t a)
{
	int16_t n1;
	uint16_t n2;
	if (b16(p + a * 2) == 3500 && b16(p + a * 2 + 2) == 3500 && b16(p + a * 2 - 2) != 3500 && b16(p + a * 2 + 4) != 3500 && (b16(p + a * 2 - 4) != 3500 || b16(p + a * 2 + 6) != 3500)) {
		if ((int16_t)b16(p + a * 2 - 2) < (int16_t)b16(p + a * 2 + 4)) n1 = b16(p + a * 2 + 4) - b16(p + a * 2 - 2);
		else n1 = b16(p + a * 2 - 2) - b16(p + a * 2 + 4);
		if (n1 > 100) {
			b16s(p + a * 2, (b16(p + a * 2 + 4) >> 1) + (b16(p + a * 2 - 2) >> 1));
			b16s(p + a * 2 + 2, (b16(p + a * 2 + 4) >> 1) + (b16(p + a * 2 - 2) >> 1));
			a += 2;
		}
	}
	if (a == 10) {
		e4_9e5a(p, a - 3, a + 3, a, 3500);
		if (b16(p + a * 2) != 3500) {
			if (e4_9c4f(p, a - 2, a + 1, a, 300)) {
				n2 = e4_9d6c(p, a - 2, a + 1, a);
				if ((uint16_t)(n2 + 800) <= b16(p + a * 2)) b16s(p + a * 2, n2);
			}
		}
	}
}

/* E4:A349 */
void e4_a349(uint8_t *p, uint8_t a)
{
	if (b16(p + a * 2) == 3500 && b16(p + a * 2 + 2) != 3500 && b16(p + a * 2 - 2) != 3500) b16s(p + a * 2, (b16(p + a * 2 + 2) >> 1) + (b16(p + a * 2 - 2) >> 1));
}

/* E4:A39D */
void e4_a39d(uint8_t *p, uint8_t a)
{
	uint16_t n1, n2;
	if (a > 2 && a < 12 && b16(p + a * 2) != 3500 && b16(p + a * 2 - 2) == 3500 && b16(p + a * 2 - 4) == 3500 && b16(p + a * 2 - 6) == 3500 && b16(p + a * 2 + 2) == 3500 && b16(p + a * 2 + 4) == 3500 && b16(p + a * 2 + 6) == 3500) b16s(p + a * 2, 3500);
	if (a > 1 && a < 12 && b16(p + a * 2) != 3500 && (uint16_t)(b16(p + a * 2 - 2) + 800) < b16(p + a * 2) && (uint16_t)(b16(p + a * 2 + 2) + 800) < b16(p + a * 2)) {
		if (b16(p + a * 2) <= (uint16_t)(b16(p + a * 2 - 4) + 800)) {
			if (b16(p + a * 2) <= (uint16_t)(b16(p + a * 2 + 4) + 800)) return;
			n1 = b16(p + a * 2 + 2) / 3;
			n2 = b16(p + a * 2 + 4);
		} else {
			n1 = b16(p + a * 2 + 2) / 3;
			n2 = b16(p + a * 2 - 4);
		}
		b16s(p + a * 2, b16(p + a * 2 - 2) / 3 + n2 / 3 + n1);
	}
}

/* E4:A4F6 */
uint8_t e4_a4f6(uint8_t *p, uint8_t a)
{
	uint8_t k, k2;
	k = e4_9b5e(p + 60, a, a + 3, 0);
	if (k == 0) k2 = k;
	else k2 = e4_a525(p, a, a + 3);
	return k2;
}

/* E4:A525 */
uint8_t e4_a525(uint8_t *p, uint8_t a, uint8_t b)
{
	uint16_t n1;
	uint8_t k, k2, k3, k4;
	n1 = 0;
	if (a < b) {
		k = b;
		k2 = b;
		while (a < k2) {
			if ((uint16_t)(b16(p + k2 * 2 + 60) + 50) <= b16(p + a * 2 + 60) && b16(p + a * 2 + 60) < (uint16_t)(b16(p + k * 2 + 60) + 450)) n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
			if (a + 1 != k && (uint16_t)(b16(p + k * 2 + 60) + 50) <= b16(p + a * 2 + 62) && b16(p + a * 2 + 62) < (uint16_t)(b16(p + k * 2 + 60) + 450)) n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
			k--;
			k2 = k;
		}
		k3 = b - a;
		if (k3 <= 2) {
			if (k3 != 2) k4 = 1;
			else k4 = 3;
		} else {
			k4 = b - a + k3 - 1;
		}
		if (n1 >> 8 != k4) b16s(p + a * 2 + 60, 3500);
		else n1 = (n1 >> 8) << 8 | 1;
	}
	return n1;
}

/* E4:A613 */
uint16_t e4_a613(uint8_t *p, uint8_t a, uint8_t b)
{
	uint16_t n1;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	n1 = 0;
	k = 0;
	k2 = a;
	q1 = p;
	while (k2 < (uint8_t)(b + 1)) {
		if (b16(q1 + k2 * 2) == 3500) {
			q2 = q1;
		} else if (k2 >= 13) {
			q2 = q1;
		} else {
			n1 = b16(q1 + k2 * 2) + n1;
			k++;
			q2 = q1;
		}
		k2++;
		q1 = q2;
	}
	if (k != 0) n1 = udiv16(n1, k);
	return n1;
}

/* E4:A66E */
void e4_a66e(uint8_t *p, uint8_t a)
{
	uint16_t n1;
	if (a < 14 && a > 3 && b16(p + a * 2 + 86) != 3500 && b16(p + a * 2 + 88) != 3500 && b16(p + a * 2 + 84) == 3500 && b16(p + a * 2 + 82) != 3500 && (uint16_t)(b16(p + a * 2 + 88) + 300) < b16(p + a * 2 + 82) && (uint16_t)(b16(p + a * 2 + 86) + 300) < b16(p + a * 2 + 88)) b16s(p + a * 2 + 82, b16(p + a * 2 + 80));
	e4_a099(p, a);
	if (a < 9 && a > 2) {
		n1 = b16(p + a * 2 + 96) / 3 + b16(p + a * 2 + 98) / 3 + b16(p + a * 2 + 100) / 3;
		if (b16(p + a * 2 + 94) == 3500 || b16(p + a * 2 + 94) < (uint16_t)(n1 + 450)) {
			if (b16(p + a * 2 + 92) != 3500 && (uint16_t)(n1 + 450) <= b16(p + a * 2 + 92)) b16s(p + a * 2 + 92, 3500);
		} else {
			b16s(p + a * 2 + 94, 3500);
		}
		if (b16(p + a * 2 + 96) == 3500 && b16(p + a * 2 + 94) == 3500 && b16(p + a * 2 + 92) != 3500 && b16(p + a * 2 + 88) == 3500 && b16(p + a * 2 + 90) == 3500 && n1 < 3000) b16s(p + a * 2 + 92, 3500);
	}
	if (a > 8 || a == 0 || b16(p + a * 2 + 88) != 3500 || b16(p + a * 2 + 90) != 3500 || b16(p + a * 2 + 86) != 3500) {
		if (a != 0 && a <= 8 && (uint16_t)(b16(p + a * 2 + 90) + 450) < b16(p + a * 2 + 88) && (uint16_t)(b16(p + a * 2 + 90) + 450) < b16(p + a * 2 + 86) && b16(p + a * 2 + 92) == 3500 && b16(p + a * 2 + 94) == 3500 && b16(p + a * 2 + 96) == 3500) b16s(p + a * 2 + 90, 3500);
	} else if (b16(p + a * 2 + 92) != 3500 && b16(p + a * 2 + 94) == 3500 && b16(p + a * 2 + 96) == 3500) e4_ad1a(p, a);
	e4_af85(p, a);
}

/* E4:A907 */
uint8_t e4_a907(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t k, k2, k3, k4;
	if (e4_9b5e(p + 60, 2, a - 1, 3500) && b16(p + a * 2 + 60) != 3500 && b16(p + 114) == 3500 && b16(p + 112) == 3500 && b16(p + 110) == 3500 && b16(p + a * 2 + 66) < 2000) {
		k = e4_a4f6(p, a);
		if (k != 0) {
			e4_9b0b(p, 0, a - 1, 0);
			e4_9b0b(p, a, 13, 1);
			ksw(0xA3F2, b16(p + a * 2 + 66));
			if (b != 1) {
				if (b16(p + a * 2 - 2) <= (uint16_t)(kw(0xA3EC) + 1000)) goto L1;
				ksb(0xAB41, 1);
			} else {
				if (b16(p + a * 2 - 2) <= (uint16_t)(kw(0xA3EE) + 1000)) goto L1;
				ksb(0xAB42, 1);
			}
			k4 = 14;
			return k4;
		}
		k2 = k;
		k3 = a + 1;
		goto L2;
	}
L1:;
	k2 = 0;
	k3 = a + 4;
L2:;
	e4_9b0b(p, a - 1, k3, k2);
	k4 = a;
	return k4;
}

/* E4:AA1F */
uint8_t e4_aa1f(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	uint8_t k, k2, k3;
	k = e4_aa56(p, a, b);
	if (k != 0) {
		k3 = k;
	} else {
		k2 = e4_aa56(p, a, c);
		if (k2 != 0) k3 = k2;
		else k3 = e4_aa56(p, b, c);
	}
	return k3;
}

/* E4:AA56 */
uint8_t e4_aa56(uint8_t *p, uint8_t a, uint8_t b)
{
	int16_t n1, n2, n3;
	uint8_t k;
	k = 0;
	if (b16(p + a * 2 + 88) != 3500 && b16(p + b * 2 + 88) != 3500) {
		if ((int16_t)b16(p + a * 2 + 88) < (int16_t)b16(p + b * 2 + 88)) n1 = b16(p + b * 2 + 88) - b16(p + a * 2 + 88);
		else n1 = b16(p + a * 2 + 88) - b16(p + b * 2 + 88);
		if (n1 <= 800) {
			if ((int16_t)b16(p + b * 2 + 60) < (int16_t)b16(p + b * 2 + 88)) n2 = b16(p + b * 2 + 88) - b16(p + b * 2 + 60);
			else n2 = b16(p + b * 2 + 60) - b16(p + b * 2 + 88);
			if (n2 <= 1100) {
				if ((int16_t)b16(p + a * 2 + 60) < (int16_t)b16(p + a * 2 + 88)) n3 = b16(p + a * 2 + 88) - b16(p + a * 2 + 60);
				else n3 = b16(p + a * 2 + 60) - b16(p + a * 2 + 88);
				if (n3 <= 1100) k = 1;
			}
		}
	}
	return k;
}

/* E4:AB9C */
uint8_t e4_ab9c(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t k, k2, k3, k4;
	k = 0;
	if (b == 0) {
		if (b16(p + a * 2) != 3500 || b16(p + a * 2 + 2) != 3500 || b16(p + a * 2 + 4) != 3500 || b16(p + a * 2 + 6) != 3500 || b16(p + a * 2 + 8) != 3500) return k;
		k2 = 0;
		k3 = 4;
		k4 = 8;
	} else {
		if (b16(p) != 3500 || b16(p + 2) != 3500 || b16(p + 4) != 3500 || b16(p + 6) != 3500 || b16(p + 8) != 3500) return k;
		k2 = 1;
		k3 = 9;
		k4 = 5;
	}
	k = e4_ac99(p, k4, k3, k2);
	return k;
}

/* E4:AC99 */
uint8_t e4_ac99(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	uint8_t k, k2, k3, k4, k5;
	uint8_t *q1, *q2, *q3, *q4;
	k = 0;
	k2 = 0;
	if (b16(p + a * 2) != 3500) {
		if (c == 0) {
			k4 = b;
			q3 = p;
			k5 = b;
			while (k5 <= a) {
				if (b16(q3 + k5 * 2) == 3500) {
					q4 = q3;
				} else {
					k++;
					q4 = q3;
				}
				k4++;
				q3 = q4;
				k5 = k4;
			}
		} else {
			k3 = a + 1;
			q1 = p;
			while (k3 <= b) {
				if (b16(q1 + k3 * 2) == 3500) {
					q2 = q1;
				} else {
					k++;
					q2 = q1;
				}
				k3++;
				q1 = q2;
			}
		}
	}
	if (k > 2) k2 = 1;
	return k2;
}

/* E4:AD1A */
void e4_ad1a(uint8_t *p, uint8_t a)
{
	int16_t n1, n2;
	if (b16(p + a * 2 + 98) != 3500) {
		if ((int16_t)b16(p + a * 2 + 92) < (int16_t)b16(p + a * 2 + 98)) n1 = b16(p + a * 2 + 98) - b16(p + a * 2 + 92);
		else n1 = b16(p + a * 2 + 92) - b16(p + a * 2 + 98);
		if (n1 < 450) {
			if ((int16_t)b16(p + a * 2 + 92) < (int16_t)b16(p + a * 2 + 98)) n2 = b16(p + a * 2 + 98) - b16(p + a * 2 + 92);
			else n2 = b16(p + a * 2 + 92) - b16(p + a * 2 + 98);
			if (n2 >= 450) return;
			b16s(p + a * 2 + 96, (b16(p + a * 2 + 92) >> 1) + (b16(p + a * 2 + 98) >> 1));
			if (b16(p + a * 2 + 96) < b16(p + a * 2 + 68)) b16s(p + a * 2 + 96, b16(p + a * 2 + 68));
			b16s(p + a * 2 + 94, (b16(p + a * 2 + 92) >> 1) + (b16(p + a * 2 + 96) >> 1));
			if (b16(p + a * 2 + 66) <= b16(p + a * 2 + 94)) return;
			b16s(p + a * 2 + 94, b16(p + a * 2 + 66));
			return;
		}
	}
	b16s(p + a * 2 + 92, 3500);
}

/* E4:AE23 */
void e4_ae23(uint8_t *p)
{
	uint8_t k, k2;
	k = 1;
	k2 = 1;
	for (;;) {
		if (b16(p + k2 * 2 - 2) != 3500) {
			if (b16(p + k * 2) == 3500 && b16(p + k * 2 + 2) != 3500) b16s(p + k * 2, (uint16_t)(b16(p + k * 2 + 2) + b16(p + k * 2 - 2)) >> 1);
			if (k < 12 && b16(p + k * 2 + 4) != 3500) {
				if (b16(p + k * 2) != 3500 && b16(p + k * 2 + 2) != 3500 && b16(p + k * 2) < (uint16_t)(b16(p + k * 2 - 2) - 150) && b16(p + k * 2) < (uint16_t)(b16(p + k * 2 + 2) - 150)) b16s(p + k * 2, (uint16_t)(b16(p + k * 2 + 2) + b16(p + k * 2 - 2)) >> 1);
				if (b16(p + k * 2) == 3500 && b16(p + k * 2 + 2) == 3500) {
					b16s(p + k * 2, (b16(p + k * 2 - 2) >> 1) + (b16(p + k * 2 + 4) >> 1));
					b16s(p + k * 2 + 2, (b16(p + k * 2) >> 1) + (b16(p + k * 2 + 4) >> 1));
				}
			}
		}
		k++;
		if (k >= 13) return;
		k2 = k;
	}
}

/* E4:AF60 */
void e4_af60(uint8_t a, uint8_t b, uint8_t c)
{
	if (c != 1) {
		if (a != 0 || b != 0) ksb(0xAB41, 0);
	} else if (a != 0 || b != 0) ksb(0xAB42, 0);
}

/* E4:AF85 */
void e4_af85(uint8_t *p, uint8_t a)
{
	if (a <= 8 && b16(p + a * 2 + 88) == 3500 && b16(p + a * 2 + 90) == 3500 && b16(p + a * 2 + 92) != 3500 && b16(p + a * 2 + 94) == 3500 && b16(p + a * 2 + 96) == 3500) {
		if (b16(p + a * 2 + 86) != 3500) {
			b16s(p + a * 2 + 88, (b16(p + a * 2 + 86) >> 1) + (b16(p + a * 2 + 92) >> 1));
			if (b16(p + a * 2 + 88) < b16(p + a * 2 + 60)) b16s(p + a * 2 + 88, b16(p + a * 2 + 60));
			b16s(p + a * 2 + 90, (b16(p + a * 2 + 92) >> 1) + (b16(p + a * 2 + 88) >> 1));
			if (b16(p + a * 2 + 90) < b16(p + a * 2 + 62)) b16s(p + a * 2 + 90, b16(p + a * 2 + 62));
		}
		if (b16(p + a * 2 + 98) != 3500) {
			b16s(p + a * 2 + 96, (b16(p + a * 2 + 92) >> 1) + (b16(p + a * 2 + 98) >> 1));
			if (b16(p + a * 2 + 96) < b16(p + a * 2 + 68)) b16s(p + a * 2 + 96, b16(p + a * 2 + 68));
			b16s(p + a * 2 + 94, (b16(p + a * 2 + 92) >> 1) + (b16(p + a * 2 + 96) >> 1));
			if (b16(p + a * 2 + 94) < b16(p + a * 2 + 66)) b16s(p + a * 2 + 94, b16(p + a * 2 + 66));
		}
	}
}

/* E4:B0C3 */
uint8_t e4_b0c3(uint16_t a, uint16_t b, uint16_t c)
{
	uint8_t k;
	k = 0;
	if ((a < c && b < c) || (a == 3500 && b == 3500)) k = 1;
	return k;
}

/* E4:B0E8 */
uint8_t e4_b0e8(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
	uint8_t k;
	k = 0;
	if ((((uint16_t)(d + 50) < a && a <= (uint16_t)(d + 300)) || ((uint16_t)(b + 100) < a && a <= (uint16_t)(b + 300) && (uint16_t)(c + 100) < a && a <= (uint16_t)(c + 300))) && d != 3500) k = 1;
	return k;
}

/* E4:B132 */
void e4_b132(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	b16s(p + a * 2, e4_b3c0(p, a, b, c, d));
	b16s(p + b * 2, e4_b2f6(p, a, b, c, d));
	b16s(p + c * 2, e4_b1b6(p, a, b, c, d));
	b16s(p + d * 2, e4_b4b0(p, b, c, d));
}

/* E4:B1B6 */
uint16_t e4_b1b6(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	uint16_t n1, n2;
	uint8_t *q1, *q2;
	n1 = b16(p + c * 2);
	if ((b16(p + c * 2) <= b16(p + b * 2) && b16(p + d * 2) <= b16(p + c * 2)) || b16(p + b * 2) < b16(p + d * 2) || b16(p + a * 2) < b16(p + b * 2) || b16(p + a * 2) < b16(p + d * 2)) {
		if (b16(p + b * 2) < b16(p + c * 2)) {
			q2 = p;
		} else {
			if (b16(p + c * 2) <= b16(p + a * 2)) return n1;
			q2 = p;
		}
		if (b16(q2 + b * 2) <= b16(q2 + d * 2)) {
			n2 = b16(q2 + b * 2);
			goto L1;
		}
		q1 = q2;
	} else {
		q1 = p;
	}
	n2 = b16(q1 + d * 2) + ((uint16_t)(b16(q1 + b * 2) - b16(q1 + d * 2)) >> 1);
L1:;
	n1 = n2;
	return n1;
}

/* E4:B2F6 */
uint16_t e4_b2f6(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	uint16_t n1, n2;
	uint8_t k;
	uint8_t *q1;
	n1 = b16(p + b * 2);
	if (b16(p + b * 2) < b16(p + c * 2) || b16(p + a * 2) < b16(p + b * 2)) {
		if (b16(p + a * 2) <= b16(p + c * 2)) {
			if (b16(p + a * 2) <= b16(p + d * 2)) return n1;
			n2 = (uint16_t)(b16(p + a * 2) - b16(p + d * 2)) >> 1;
			q1 = p;
			k = d;
		} else {
			n2 = (uint16_t)(b16(p + a * 2) - b16(p + c * 2)) >> 1;
			q1 = p;
			k = c;
		}
		n1 = b16(q1 + k * 2) + n2;
	}
	return n1;
}

/* E4:B3C0 */
uint16_t e4_b3c0(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	uint16_t n1, n2, n3;
	uint8_t k;
	uint8_t *q1;
	n1 = b16(p + a * 2);
	if (b16(p + a * 2) < b16(p + b * 2)) {
		if (b16(p + c * 2) <= b16(p + a * 2)) {
			if (b16(p + c * 2) != b16(p + a * 2)) n3 = (b16(p + c * 2) >> 1) + (b16(p + a * 2) >> 1);
			else n3 = b16(p + a * 2);
			b16s(p + b * 2, n3);
		} else {
			if (b16(p + c * 2) <= b16(p + b * 2) || b16(p + d * 2) <= b16(p + b * 2)) {
				if (b16(p + b * 2) <= b16(p + c * 2)) {
					q1 = p;
					k = d;
				} else {
					q1 = p;
					k = c;
				}
				n2 = b16(q1 + b * 2) + ((uint16_t)(b16(q1 + b * 2) - b16(q1 + k * 2)) >> 1);
			} else {
				n2 = b16(p + b * 2);
			}
			n1 = n2;
		}
	}
	return n1;
}

/* E4:B4B0 */
uint16_t e4_b4b0(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	uint16_t n1, n2, n3;
	uint8_t *q1;
	n1 = b16(p + c * 2);
	if (b16(p + a * 2) < b16(p + c * 2) || b16(p + b * 2) < b16(p + c * 2)) {
		if (b16(p + a * 2) <= b16(p + b * 2)) {
			q1 = p;
		} else {
			n2 = (uint16_t)(b16(p + a * 2) - b16(p + b * 2)) >> 1;
			if (b16(p + c * 2) < b16(p + b * 2)) {
				n3 = n2 - b16(p + b * 2);
				goto L1;
			}
			q1 = p;
		}
		n3 = b16(q1 + b * 2);
L1:;
		n1 = n3;
	}
	return n1;
}

/* E4:B571 */
uint8_t e4_b571(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	uint8_t k;
	k = 0;
	if (((b16(p + b * 2) < b16(p + a * 2) || b16(p + d * 2) < b16(p + a * 2)) && b16(p + c * 2) < b16(p + a * 2)) || (b16(p + c * 2) < b16(p + b * 2) && b16(p + d * 2) < b16(p + b * 2))) k = 1;
	return k;
}

/* E4:B619 */
uint8_t e4_b619(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	uint8_t k;
	k = a;
	if (b16(p + a * 2) < b16(p + b * 2) && b16(p + b * 2) < b16(p + c * 2) && b16(p + b * 2) < (uint16_t)(b16(p + a * 2) + 50)) k = b;
	if (b16(p + a * 2) < b16(p + c * 2) && b16(p + c * 2) < b16(p + d * 2) && b16(p + c * 2) < (uint16_t)(b16(p + a * 2) + 50)) k = c;
	return k;
}

/* E4:B6E7 */
uint8_t e4_b6e7(uint8_t *p, uint8_t a, uint8_t b)
{
	uint16_t n1, n2;
	uint8_t k;
	n1 = 0;
	k = 0;
	if (b16(p + 32) == 3500 && b16(p + 34) == 3500 && b16(p + 36) == 3500 && (uint16_t)(b16(p + 114) + 250) < b16(p + a * 2 + 88) && (uint16_t)(b16(p + 112) + 250) < b16(p + a * 2 + 88) && a <= 8) {
		k = e4_9bca(p + 32, 12, 13, 350);
		n2 = e4_a613(p + 32, 12, 13);
		n1 = n2;
		if (k != 0 && n2 < 3000 && n2 != 0) e4_b7da(p, n1, b);
	}
	if (kb(0xA3EA) != 0) {
		if (n1 == 0 || n1 > 3000 || k == 0) e4_b92b(p + 32, a, a + 1, 1, b);
		else ksw(0xA3F2, n1);
		e4_b8c7(p, 1, 0, a - 1, a - 2, b);
	}
	return 14;
}

/* E4:B7DA */
void e4_b7da(uint8_t *p, uint16_t a, uint8_t b)
{
	uint8_t k;
	if (a < 3000) {
		k = 11;
		for (;;) {
			if ((uint16_t)(a + 250) < b16(p + k * 2 + 32) && b16(p + k * 2 + 32) != 3500) {
				ksb(0xA3EA, 0);
				b16s(p + k * 2 + 32, 3500);
				b16s(p + k * 2 + 60, 3500);
				b16s(p + k * 2 + 88, 3500);
				if (b != 1) ksw(0xA3E0, 0);
				else ksw(0xA3E4, (uint8_t)(b - 1));
			}
			k--;
			if (k <= 3) return;
		}
	}
}

/* E4:B834 */
uint8_t e4_b834(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	int16_t n1, n2, n3;
	uint8_t k;
	k = 0;
	n1 = e4_a613(p, a, b);
	n2 = e4_a613(p, c, d);
	if (n1 < n2) n3 = n2 - n1;
	else n3 = n1 - n2;
	if (n3 < 75) {
		if (e4_bb7b(p, c, d) > 2) k = 1;
	}
	return k;
}

/* E4:B88B */
void e4_b88b(uint8_t *p, uint8_t a)
{
	if (a == 0) {
		ksb(0xAB45, 1);
		e4_9b0b(p, 0, kb(0xAB40), 2);
	} else {
		e4_9b0b(p, 0, kb(0xAB40), 1);
		ksb(0xA3EB, 1);
		ksb(0xA3DD, 1);
	}
}

/* E4:B8C7 */
void e4_b8c7(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e)
{
	if (a == 0) {
		e4_9b0b(p, b, c, a);
		if (e != 1) ksw(0xA3DE, b16(p + d * 2 + 2));
		else ksw(0xA3E2, b16(p + d * 2 + 2));
	} else if (e != 1) ksw(0xA3E0, b16(p + d * 2 + 8));
	else ksw(0xA3E4, b16(p + d * 2 + 8));
}

/* E4:B92B */
void e4_b92b(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	int16_t n1, n4;
	uint16_t n2, n3, n5, n6;
	uint32_t l;
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1;
	l = 0;
	if (c == 0) {
		k = 0;
		k2 = b;
	} else {
		k = a + 2;
		k2 = 14;
	}
	k3 = k2;
	if ((int16_t)b16(p + a * 2) < (int16_t)b16(p + b * 2)) n1 = b16(p + b * 2) - b16(p + a * 2);
	else n1 = b16(p + a * 2) - b16(p + b * 2);
	if (n1 >= 300) {
		q1 = p;
		k4 = a;
	} else {
		q1 = p;
		k4 = b;
	}
	n2 = b16(q1 + k4 * 2);
	n3 = n2;
	k5 = k;
	k6 = k;
	while (k6 < k3) {
		if (b16(p + k6 * 2) != 3500) {
			if ((int16_t)b16(p + k5 * 2) < (int16_t)n2) n4 = n2 - b16(p + k5 * 2);
			else n4 = b16(p + k5 * 2) - n2;
			if (n4 >= 300) {
				if (b16(p + k5 * 2) < n2) {
					l = (uint32_t)(((int32_t)l & -0xFF0001) | ((uint8_t)(((int32_t)l >> 16) + 1) << 16));
					l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | (uint16_t)(b16(p + k5 * 2) + (uint16_t)l));
				}
			} else {
				l = (uint32_t)(((int32_t)l & 0xFFFFFF) | shl32((uint8_t)(((l >> 16) >> 8) + 1), 24));
				n3 = b16(p + k5 * 2) + n3;
			}
		}
		k5++;
		k6 = k5;
	}
	if ((uint8_t)((int32_t)l >> 16) <= 3) {
		if ((l >> 16) >> 8 == 0) goto L1;
		n5 = ((l >> 16) >> 8) + 1;
		n6 = n3;
	} else {
		n5 = (uint8_t)((int32_t)l >> 16);
		n6 = l;
	}
	n3 = udiv16(n6, n5);
L1:;
	if (c == 0) {
		if (d != 1) ksw(0xA3E6, n3);
		else ksw(0xA3E8, n3);
	} else {
		ksw(0xA3F2, n3);
	}
}

/* E4:BAA0 */
uint8_t e4_baa0(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	uint16_t n1;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	k = e4_9c4f(p + 88, a, b, 14, 350);
	if (k != 0) {
		k = 0;
		n1 = e4_a613(p + 88, a, b);
		if ((uint16_t)(e4_a613(p + 60, a, b) + 800) < n1) {
			if (c == 0) {
				k2 = b - 3;
				k3 = b - 2;
				k4 = b - 1;
				k5 = b;
			} else {
				k2 = a + 3;
				k3 = a + 2;
				k4 = a + 1;
				k5 = a;
			}
			k = e4_b571(p + 60, k5, k4, k3, k2);
			if (k == 0) {
				e4_9b0b(p, a, b, 2);
				k6 = a;
				k7 = a;
				while (k7 <= b) {
					b16s(p + k7 * 2 + 60, b16(p + k7 * 2 + 88));
					k6++;
					k7 = k6;
				}
				if (c != 0) {
					ksw(0xA3F2, n1);
					if (c != 0) return k;
				}
				if (d != 1) ksw(0xA3E6, n1);
				else ksw(0xA3E8, n1);
			}
		}
	}
	return k;
}

/* E4:BB7B */
uint8_t e4_bb7b(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t k, k2, k3;
	uint8_t *q1, *q2;
	k = 0;
	k2 = a;
	q1 = p;
	k3 = a;
	for (;;) {
		if (b < k3) return k;
		if (b16(q1 + k3 * 2) == 3500) {
			q2 = q1;
		} else {
			k++;
			q2 = q1;
		}
		k2++;
		q1 = q2;
		k3 = k2;
	}
}

/* E4:BBAA */
void e4_bbaa(uint8_t *p, uint8_t a)
{
	int16_t n1, n2, n3, n4, n5, n6, n7, n8, n9;
	if ((int16_t)b16(p + a * 2 + 60) < (int16_t)b16(p + a * 2 + 88)) n1 = b16(p + a * 2 + 88) - b16(p + a * 2 + 60);
	else n1 = b16(p + a * 2 + 60) - b16(p + a * 2 + 88);
	if (n1 > 500) {
		if ((int16_t)b16(p + a * 2 + 58) < (int16_t)b16(p + a * 2 + 88)) n2 = b16(p + a * 2 + 88) - b16(p + a * 2 + 58);
		else n2 = b16(p + a * 2 + 58) - b16(p + a * 2 + 88);
		if (n2 >= 350 || b16(p + a * 2 + 86) == 3500) {
			if ((int16_t)b16(p + a * 2 + 64) < (int16_t)b16(p + a * 2 + 88)) n6 = b16(p + a * 2 + 88) - b16(p + a * 2 + 64);
			else n6 = b16(p + a * 2 + 64) - b16(p + a * 2 + 88);
			if (n6 < 350) {
				if ((int16_t)b16(p + a * 2 + 62) < (int16_t)b16(p + a * 2 + 88)) n7 = b16(p + a * 2 + 88) - b16(p + a * 2 + 62);
				else n7 = b16(p + a * 2 + 62) - b16(p + a * 2 + 88);
				if (n7 < 350) {
					if (b16(p + a * 2 + 90) == 3500 && b16(p + a * 2 + 92) == 3500) return;
					b16s(p + a * 2 + 60, b16(p + a * 2 + 88));
					return;
				}
			}
			if ((int16_t)b16(p + a * 2 + 62) < (int16_t)b16(p + a * 2 + 88)) n8 = b16(p + a * 2 + 88) - b16(p + a * 2 + 62);
			else n8 = b16(p + a * 2 + 62) - b16(p + a * 2 + 88);
			if (n8 < 350) {
				if ((int16_t)b16(p + a * 2 + 56) < (int16_t)b16(p + a * 2 + 88)) n9 = b16(p + a * 2 + 88) - b16(p + a * 2 + 56);
				else n9 = b16(p + a * 2 + 56) - b16(p + a * 2 + 88);
				if (n9 < 350) {
					b16s(p + a * 2 + 60, b16(p + a * 2 + 88));
					b16s(p + a * 2 + 58, b16(p + a * 2 + 88));
					b16s(p + a * 2 + 86, b16(p + a * 2 + 58));
				}
			}
		} else {
			if ((int16_t)b16(p + a * 2 + 56) < (int16_t)b16(p + a * 2 + 88)) n3 = b16(p + a * 2 + 88) - b16(p + a * 2 + 56);
			else n3 = b16(p + a * 2 + 56) - b16(p + a * 2 + 88);
			if (n3 >= 350) {
				if ((int16_t)b16(p + a * 2 + 62) < (int16_t)b16(p + a * 2 + 88)) n4 = b16(p + a * 2 + 88) - b16(p + a * 2 + 62);
				else n4 = b16(p + a * 2 + 62) - b16(p + a * 2 + 88);
				if (n4 >= 350) goto L1;
			}
			b16s(p + a * 2 + 60, b16(p + a * 2 + 88));
L1:;
			if ((int16_t)b16(p + a * 2 + 64) < (int16_t)b16(p + a * 2 + 88)) n5 = b16(p + a * 2 + 88) - b16(p + a * 2 + 64);
			else n5 = b16(p + a * 2 + 64) - b16(p + a * 2 + 88);
			if (n5 < 350) {
				b16s(p + a * 2 + 60, b16(p + a * 2 + 88));
				b16s(p + a * 2 + 62, b16(p + a * 2 + 88));
				b16s(p + a * 2 + 90, b16(p + a * 2 + 62));
			}
		}
	}
}
