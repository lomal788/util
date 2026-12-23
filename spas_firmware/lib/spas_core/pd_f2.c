/* 주차 공간 탐지: 원본 F2 의 함수 65개 (F2:9FCA–F2:BF0B). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F2:9FCA */
void f2_9fca(uint8_t *p)
{
	f2_9f8c(p + (uint8_t)f2_bacb(p, f2_baef(p)) * 35);
	if (p[106] != 0) p[106]--;
}

/* F2:9FF3 */
void f2_9ff3(uint8_t *p)
{
	uint16_t n1;
	n1 = f2_bacb(p, f2_baef(p));
	if (p[(uint8_t)n1 * 35 + 24] == 3) f2_9fca(p);
}

/* F2:A01D */
uint16_t f2_a01d(uint8_t *p)
{
	uint16_t n1;
	n1 = f2_bacb(p, f2_baef(p));
	if (p[(uint8_t)n1 * 35 + 24] == 3) {
		f2_9fca(p);
	} else {
		if (p[106] == 3) p[105] = (p[105] + 1) % 3;
		if (p[106] < 3) p[106]++;
	}
	return f2_baef(p);
}

/* F2:A073 */
void f2_a073(uint8_t *p)
{
	if (!p) spas_bgnd(0x7CA078u);
	if (p && (int16_t)b16(p + p[105] * 35 + 11) < -0x4E20) {
		if ((int16_t)b16(p + p[105] * 35 + 19) >= -0x4E20) b16s(p + p[105] * 35 + 11, 0xB1E0);
		else f2_b9b4(p);
	}
}

/* F2:A0B1 */
uint8_t f2_a0b1(uint8_t *p)
{
	uint8_t f[4];
	int16_t n1;
	uint8_t k, k2;
	uint8_t *q1;
	k = 3;
	n1 = f2_baef(p + 1);
	if (n1 >= 0) {
		q1 = p + (uint8_t)f2_bacb(p + 1, n1) * 35 + 1;
		if (q1[24] == 2) {
			b16s(f, b16(q1 + 11));
			b16s(f + 2, b16(p + 125));
			if (f2_bd70(f, p + 123) >= 2000) {
				f2_a15b(p);
				ksb(0x3624, p[0]);
				if (p[107] <= 1) k2 = 3;
				else k2 = 2;
				k = k2;
			} else {
				f2_a130(p);
				k = 0;
			}
		}
	}
	return k;
}

/* F2:A130 */
void f2_a130(uint8_t *p)
{
	uint8_t f[4];
	uint8_t k;
	k = f2_bdcd(p[0]);
	b16s(f, kw(0x3638 + k * 4));
	b16s(f + 2, 0);
	f2_a499(p, 2, f, 1, 1);
}

/* F2:A15B */
void f2_a15b(uint8_t *p)
{
	uint8_t f[4];
	b16s(f, b16(p + 123));
	b16s(f + 2, 0);
	if (p[107] > 1) p[140] = 1;
	f2_a499(p, 2, f, 1, 0);
}

/* F2:A188 */
void f2_a188(uint8_t *p)
{
	uint8_t f[7];
	int16_t n1;
	uint16_t n2;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3;
	k = 0;
	b16s(f + 4, 0);
	q1 = p + 1;
	f[6] = f2_b7f3(p);
	n1 = f2_baef(q1);
	b16s(f, b16(p + 123));
	b16s(f + 2, 0);
	if (n1 >= 0) {
		if (f[6] == 0) {
			q3 = q1 + (uint8_t)f2_bacb(q1, n1) * 35;
			if (q3[24] != 2) goto L1;
			k = 1;
			f[5] = 1;
			k2 = q3[33];
		} else {
			q2 = q1 + (uint8_t)f2_bacb(q1, n1) * 35;
			n2 = b16(p + 123) - b16(q2 + 19);
			b16s(p + 110, n2);
			if (n2 >= 2000) {
				k = 0;
				goto L1;
			}
			k = 1;
			b16s(p + 110, b16(p + 110) + b16(q2 + 26));
			q2[34] = 1;
			k2 = 1;
		}
		f[4] = k2;
L1:;
		p[118] = 0;
	}
	if (k == 0) f2_a3fd(p, 2, f);
	else f2_a499(p, 2, f, f[5], f[4]);
}

/* F2:A253 */
void f2_a253(uint8_t *p)
{
	uint8_t f[14];
	int16_t n1, n3;
	uint16_t n2, n4, n5;
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4;
	q1 = p + 1;
	n1 = f2_bb15(p + 1);
	k = n1;
	if (n1 > 0) {
		n2 = f2_bacb(q1, n1);
		n3 = f2_bb64(q1, k);
		k2 = n3;
		if ((int16_t)n2 >= 0 && n3 >= 0) {
			q2 = q1 + (uint8_t)n2 * 35;
			q3 = q1 + k2 * 35;
			if (q3[24] == 2) {
				n4 = f2_a01d(q1);
				b16s(f + 11, n4);
				n5 = f2_bacb(q1, n4);
				b16s(f + 11, n5);
				q4 = q1 + (uint8_t)n5 * 35;
				q4[24] = 3;
				q4[30] = f2_b7df();
				f[13] = f2_bdda(q2);
				k3 = f[13];
				b16s(q4 + 11, b16(q2 + 19));
				if (k3 != 0) {
					b16s(q4 + 13, b16(q2 + 21));
				} else {
					b16s(f + 9, b16(q2 + 9));
					b16s(f, e2_bf2a(b16(f + 9)));
					b16s(f + 2, b16(q3 + 21));
					b16s(f + 4, b16(q3 + 19));
					b16s(f + 7, kb(0x365C));
					f[6] = 1;
					b16s(q4 + 13, e2_bed8(f, b16(q4 + 11)));
				}
				b16s(q2 + 21, b16(q4 + 13));
				b16s(q4 + 19, b16(q4 + 11) + kw(0x365F));
				b16s(q4 + 21, b16(q4 + 13));
				b16s(q4, 0);
				b16s(q4 + 4, b16(q4 + 11));
				b16s(q4 + 2, b16(q4 + 13));
				q4[6] = 1;
				b16s(q4 + 7, kb(0x365C));
			}
		}
	}
}

/* F2:A35C */
void f2_a35c(uint8_t *p)
{
	uint8_t f[4];
	int16_t n2;
	uint16_t n1;
	uint8_t k;
	uint8_t *q1, *q2;
	k = f2_bdcd(p[0]);
	q1 = p + 1;
	if (p[120] != 5) n1 = b16(p + 123);
	else n1 = kw(0x3638 + k * 4) - kw(0x365F);
	b16s(f, n1);
	b16s(f + 2, 0);
	n2 = f2_baef(q1);
	if (n2 >= 0) {
		q2 = q1 + (uint8_t)f2_bacb(q1, n2) * 35;
		if (q2[24] != 1) f2_a3fd(p, 1, f);
		else f2_a499(p, 1, f, q2[24], q2[24] - 1);
	}
}

/* F2:A3D5 */
void f2_a3d5(uint8_t *p)
{
	uint8_t f[4];
	uint8_t k;
	k = f2_bdcd(p[0]);
	b16s(f, kw(0x3638 + k * 4));
	b16s(f + 2, 0);
	f2_a3fd(p, 2, f);
}

/* F2:A3FD */
void f2_a3fd(uint8_t *p, uint8_t a, uint8_t *p2)
{
	int16_t n1;
	uint16_t n2;
	uint8_t *q1, *q2;
	q1 = p + 1;
	n1 = f2_a01d(q1);
	if (n1 >= 0) {
		q2 = q1 + (uint8_t)f2_bacb(q1, n1) * 35;
		f2_9f8c(q2);
		b16s(q2 + 19, b16(p2));
		b16s(q2 + 21, b16(p2 + 2));
		if (n1 != 0) {
			n2 = f2_bacb(q1, n1 - 1);
			b16s(q2 + 11, b16(q1 + (uint8_t)n2 * 35 + 19));
		} else if (a != 2) {
			b16s(q2 + 11, b16(p + 123) - b16(p + 108));
		} else {
			b16s(q2 + 11, b16(q2 + 19) - kw(0x3654));
			b16s(p + 110, kw(0x3654));
		}
		b32s(q2 + 13, b16(q2 + 11));
		b16s(q2 + 17, b16(q2 + 13));
		q2[24] = a;
		q2[23] = 0;
		q2[30] = f2_b7df();
	}
}

/* F2:A499 */
void f2_a499(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b, uint8_t c)
{
	int16_t n1;
	uint8_t *q1, *q2;
	q1 = p + 1;
	n1 = f2_baef(q1);
	if (n1 >= 0) {
		q2 = q1 + (uint8_t)f2_bacb(q1, n1) * 35;
		b16s(q2 + 19, b16(p2));
		b16s(q2 + 21, e2_bed8(q2, b16(q2 + 19)));
		if (p[120] != 1 || c == 0) {
			if (c != 0) goto L1;
			b16s(q2 + 15, b16(q2 + 11));
		} else {
			b16s(q2 + 15, b16(p + 123));
		}
		b16s(q2 + 17, b16(q2 + 13));
L1:;
		q2[33] = c;
		q2[24] = a;
		if (b == 0) {
			q2[32] = 1;
			q2[23] = 3;
			b16s(q2 + 26, f2_bd70(q2 + 11, q2 + 19));
		} else {
			q2[30] = f2_b7df();
			q2[23] = 0;
			q2[32] = 0;
		}
	}
}

/* F2:A53C */
void f2_a53c(uint8_t *p)
{
	uint8_t f[13];
	int16_t n1;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	q1 = p + 1;
	n1 = f2_baef(q1);
	f2_b8f3(f);
	if (n1 >= 0) {
		b16s(f + 11, f2_b77a(p, n1));
		f2_bacb(q1, n1);
		k = f2_a616(p, n1, b16(f + 11));
		if (k != 0) {
			q2 = q1 + (uint8_t)f2_bacb(q1, n1) * 35;
			if (k == 1) {
				f2_a940(p, n1, f, p[0]);
				k2 = 1;
			} else {
				if (k != 2) goto L1;
				f2_a9d5(p, n1, f, p[0]);
				k2 = 2;
			}
			q2[23] = k2;
L1:;
			if (k != 3) {
				f2_aa4d(p, f, n1, p[0]);
				f2_ab1f(p, n1, p[0]);
			}
			f2_b055(q1, n1);
		}
	}
}

/* F2:A616 */
uint8_t f2_a616(uint8_t *p, uint8_t a, uint16_t b)
{
	uint8_t k, k2;
	uint8_t *q1;
	k = 0;
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	if (q1[32] != 0) {
		if (q1[23] != 3) return k;
		k2 = 3;
	} else {
		if (q1[24] == 1) {
			q1[32] = 1;
			if (b < kw(0x3620)) {
				k2 = 4;
				goto L1;
			}
		} else {
			if (q1[24] != 2) {
				k = 0;
				return k;
			}
			if (b < kw(0x361E)) {
				if (q1[23] != 0 && q1[23] != 4) return k;
				k2 = 1;
				goto L1;
			}
			if (b >= 0x2710) {
				k = 2;
				q1[32] = 1;
				return k;
			}
		}
		if (q1[23] == 2 || q1[23] == 3) return k;
		k2 = 2;
	}
L1:;
	k = k2;
	return k;
}

/* F2:A699 */
void f2_a699(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t *p3)
{
	uint8_t f[4];
	uint16_t n1, n2;
	uint8_t *q1;
	b32s(f, 0);
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	if ((int16_t)b16(q1 + 15) < (int16_t)b16(q1 + 19)) n1 = b16(q1 + 19) - b16(q1 + 15);
	else n1 = b16(q1 + 15) - b16(q1 + 19);
	n2 = n1;
	if ((uint8_t)(b - 1) < 7) {
		switch ((uint8_t)(b - 1)) {
		case 0: case 2: case 4: case 6:
			f2_a76c(q1, n2, f, f + 2);
			break;
		case 1:
			f2_a7d8(f, f + 2);
			break;
		case 3:
			f2_a7c8(f, f + 2);
			break;
		case 5:
			f2_a7e3(q1, p2, p3);
			break;
		}
	}
	if (b != 6) {
		f2_a817(q1, n2, b16(f), b16(f + 2), p2, p3);
		if (a == 0 && q1[24] == 1 && kw(0x365A) < b16(p3) && kw(0x365A) != 0) b16s(p3, kw(0x365A));
	}
}

/* F2:A76C */
void f2_a76c(uint8_t *p, uint16_t a, uint8_t *p2, uint8_t *p3)
{
	uint16_t n1;
	if (p[24] == 1) {
		if (kw(0x3620) <= a) n1 = kw(0x3652);
		else n1 = 600;
		b16s(p2, n1);
	} else if (p[24] == 2) {
		b16s(p2, 0);
		if (a < kw(0x361E) || kw(0x3620) <= a) {
			if (a < kw(0x3620)) b16s(p2, 0);
			else b16s(p2, kw(0x3652));
		} else {
			b16s(p2, (int16_t)(a - (int16_t)kw(0x361E)) / 2);
		}
	} else {
		b16s(p2, 0);
	}
	b16s(p3, b16(p2));
}

/* F2:A7C8 */
void f2_a7c8(uint8_t *p, uint8_t *p2)
{
	b16s(p, kw(0x363C));
	b16s(p2, -((int16_t)b16(p)));
}

/* F2:A7D8 */
void f2_a7d8(uint8_t *p, uint8_t *p2)
{
	b16s(p, 0);
	b16s(p2, 0);
}

/* F2:A7E3 */
void f2_a7e3(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	int16_t n1;
	uint16_t n2;
	uint8_t k;
	k = f2_bdcd(1);
	n1 = kw(0x3638 + k * 4) - b16(p + 11) - 500;
	if (n1 < 0) {
		b16s(p2, 0);
		n2 = n1 + 1000;
	} else {
		b16s(p2, n1);
		n2 = 1000;
	}
	b16s(p3, n2);
}

/* F2:A817 */
void f2_a817(uint8_t *p, int16_t a, uint16_t b, uint16_t c, uint8_t *p2, uint8_t *p3)
{
	int16_t n1, n2;
	uint8_t k;
	k = f2_bdcd(1);
	n1 = kw(0x3638 + k * 4) - b16(p + 19) + c;
	if (n1 <= 0) {
		c -= n1;
		b16s(p2, 0);
	} else {
		b16s(p2, n1);
	}
	n2 = b + c;
	if (a <= n2) b16s(p3, 0);
	else b16s(p3, a - n2);
}

/* F2:A863 */
uint16_t f2_a863(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b)
{
	uint8_t f[12];
	int16_t n1, n2, n3;
	uint16_t n4;
	uint8_t *q1;
	n1 = 4;
	b32s(f, 0);
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	f2_a699(p, a, 2, f, f + 2);
	n2 = e2_bcb8(b16(f), b16(f + 2), 2, b);
	if (n2 < n1 && n2 >= 2) n1 = n2;
	n3 = (int8_t)e2_b840(f + 10, b16(f), b16(f + 2), (uint8_t)n1, b, 0);
	if (n3 < 0) {
		f2_b8f3(p2);
	} else {
		b16s(p2 + 4, (int16_t)((int16_t)b16(q1 + 19) + (int16_t)b16(q1 + 11)) / 2);
		b16s(p2 + 2, b16(f + 10));
		f2_a699(p, a, 4, f, f + 2);
		n4 = e2_bbf4(b16(f), b16(f + 2), b);
		b16s(p2 + 9, n4);
		b16s(p2, e2_bf2a(n4));
		b16s(p2 + 7, kb(0x365C));
		p2[6] = 1;
	}
	return n3;
}

/* F2:A940 */
void f2_a940(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b)
{
	uint8_t f[10];
	uint16_t n1;
	b32s(f, 0);
	f2_a699(p, a, 3, f, f + 2);
	b16s(f + 4, (int8_t)e2_bb9c(f + 6, b16(f), b16(f + 2), 0, 4, b));
	if ((int16_t)b16(f + 4) < 0) {
		f2_b8f3(p2);
	} else {
		b16s(p2 + 4, b16(f + 6));
		b16s(p2 + 2, b16(f + 8));
		f2_a699(p, a, 4, f, f + 2);
		n1 = e2_bbf4(b16(f), b16(f + 2), b);
		b16s(p2 + 9, n1);
		b16s(p2, e2_bf2a(n1));
		b16s(p2 + 7, kb(0x365C));
		p2[6] = 1;
	}
}

/* F2:A9D5 */
void f2_a9d5(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b)
{
	uint8_t f[4];
	b32s(f, 0);
	f2_a699(p, a, 1, f, f + 2);
	e2_b063(p2, b16(f), b16(f + 2), b);
}

/* F2:AA09 */
uint8_t f2_aa09(uint8_t *p, uint8_t *p2, uint8_t a)
{
	int16_t n2;
	uint16_t n1;
	uint8_t k;
	k = 1;
	if (f2_bdda(p)) {
		n1 = e2_bed8(p2, b16(p + 11));
		n2 = n1 - b16(p + 13);
		if ((a == 1 && n2 < -1000) || (a == 2 && n2 > 1000)) k = 0;
	}
	return k;
}

/* F2:AA4D */
void f2_aa4d(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b)
{
	uint8_t k, k2;
	uint8_t *q1;
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	if (q1[24] == 1) {
		f2_b870(p2, q1);
		f2_bdda(q1);
	} else {
		if (q1[24] != 2) return;
		k = f2_bdda(q1);
		k2 = f2_bdda(p2);
		if (k2 != 0 || k == 0) {
			if (k2 != 0 || k != 0) {
				if (!f2_aa09(q1, p2, p[0])) {
					q1[23] = 3;
					b16s(q1 + 7, kb(0x365C));
					q1[6] = 1;
					goto L1;
				}
			} else {
				if ((int16_t)f2_a863(p, a, p2, b) < 0) {
					f2_bdf5(p, b);
					return;
				}
				b16s(q1 + 7, kb(0x365C));
				q1[6] = 1;
				q1[23] = 3;
			}
			f2_b870(p2, q1);
		} else {
			q1[23] = 3;
		}
	}
L1:;
	q1[31] = 1;
}

/* F2:AB1F */
void f2_ab1f(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t *q1;
	f2_b910(p, a);
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	if (!f2_bdda(q1)) {
		f2_ad6c(p, a, b);
	} else {
		f2_abaf(p, a, b);
		b16s(q1 + 13, e2_bed8(q1, b16(q1 + 11)));
		b16s(q1 + 21, e2_bed8(q1, b16(q1 + 19)));
	}
	b16s(q1 + 26, f2_bd70(q1 + 11, q1 + 19));
	f2_b28b(p, a);
}

/* F2:ABAF */
void f2_abaf(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t f[22];
	uint8_t k;
	uint8_t *q1;
	f[15] = 0;
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	f2_a699(p, a, 1, f + 11, f + 13);
	e2_b613(b16(f + 11), b16(f + 13), b, q1, q1 + 25, f + 21);
	if (q1[24] == 1) {
		if (q1[25] != 2) {
			if (q1[25] != 1) goto L1;
			k = f2_acc3(p, q1, a, b);
		} else {
			f2_a699(p, a, 3, f + 11, f + 13);
			f[20] = e2_bb9c(f + 16, b16(f + 11), b16(f + 13), 2, 3, b);
			if ((int8_t)f[20] < 0) goto L1;
			b16s(f + 2, b16(f + 18));
			b16s(f + 4, b16(f + 16));
			b16s(f, b16(q1));
			b16s(f + 9, b16(q1 + 9));
			b16s(f + 7, kb(0x365C));
			f[6] = 1;
			b16s(q1 + 28, f2_b88d(q1, f));
			k = 1;
		}
		f[15] = k;
L1:;
		f2_af52(q1, f[21], b, f[15]);
	}
	if (q1[24] == 2 && q1[25] == 0) q1[25] = 2;
}

/* F2:ACC3 */
uint8_t f2_acc3(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b)
{
	uint8_t f[23];
	int16_t n1;
	f[17] = 0;
	f2_a699(p, a, 7, f + 11, f + 13);
	b16s(p2 + 28, e2_bf2f(b16(f + 11), b16(f + 13), 3, b, p2));
	f[22] = e2_bb9c(f + 18, b16(f + 11), b16(f + 13), 2, 3, b);
	if ((int8_t)f[22] < 0) {
		if (b16(p2 + 28) == 0) return f[17];
	} else {
		b16s(f + 2, b16(f + 20));
		b16s(f + 4, b16(f + 18));
		b16s(f, b16(p2));
		b16s(f + 9, b16(p2 + 9));
		b16s(f + 7, kb(0x365C));
		f[6] = 1;
		n1 = f2_b88d(p2, f);
		b16s(f + 15, n1);
		if ((int16_t)b16(p2 + 28) <= n1) return f[17];
		b16s(p2 + 28, n1);
	}
	f[17] = 1;
	return f[17];
}

/* F2:AD6C */
void f2_ad6c(uint8_t *p, uint8_t a, uint8_t b)
{
	uint8_t f[22];
	int16_t n1, n2, n3;
	uint16_t n4;
	uint8_t *q1;
	b32s(f + 11, 0);
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	if (q1[24] != 1) {
		b16s(f + 16, b16(q1 + 9));
		f2_b8f3(q1);
		b16s(q1 + 9, b16(f + 16));
	} else {
		b16s(q1 + 9, f2_b4e5(p, a));
		b16s(q1, e2_bf2a(b16(q1 + 9)));
		f2_a699(p, a, 5, f + 11, f + 13);
		b16s(q1 + 28, 0);
		q1[25] = e2_bd98(b16(f + 11), b16(f + 13), 3, b);
		f2_a699(p, a, 3, f + 11, f + 13);
		f[15] = e2_bb9c(f + 18, b16(f + 11), b16(f + 13), 2, 3, b);
		if ((int8_t)f[15] >= 0) {
			b16s(q1 + 2, b16(f + 20));
			b16s(q1 + 4, b16(f + 18));
			b16s(q1 + 7, kb(0x365C));
			q1[6] = 0;
		}
		b16s(f + 16, f2_b77a(p, a));
		if (b16(q1 + 7) < kb(0x365C) && b16(f + 16) < kw(0x3620) && (q1[23] == 4 || q1[23] == 0)) {
			f2_a699(p, a, 7, f + 11, f + 13);
			f[15] = e2_b840(f + 2, b16(f + 11), b16(f + 13), 4, b, 0);
			if ((int8_t)f[15] >= 0) {
				b16s(f + 4, (int16_t)((int16_t)b16(q1 + 19) + (int16_t)b16(q1 + 11)) / 2);
				b16s(f + 9, b16(q1 + 9));
				b16s(f, b16(q1));
				b16s(f + 7, kb(0x365C));
				f[6] = 1;
				f2_a699(p, a, 7, f + 11, f + 13);
				n1 = e2_bf2f(b16(f + 11), b16(f + 13), 3, b, f);
				n2 = kb(0x3661) * 10;
				if (n1 >= 0) n3 = n1;
				else n3 = -n1;
				if (n2 < n3) {
					b16s(q1 + 4, b16(f + 4));
					if (b != 1) n4 = b16(f + 2) + n1;
					else n4 = b16(f + 2) - n1;
					b16s(q1 + 2, n4);
					b16s(q1 + 7, kb(0x365C));
					q1[6] = 0;
				}
			}
		}
	}
}

/* F2:AF52 */
void f2_af52(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	int16_t n1;
	uint16_t n2, n3, n4, n5;
	uint8_t *q1;
	if (p[25] == 1) {
		n1 = f7_a398(b16(p + 9));
		n2 = (uint32_t)(a * (int16_t)f7_a3d1(b16(p + 9))) >> 14;
		b16s(p + 4, b16(p + 4) - ((uint32_t)(a * n1) >> 14));
		if (b != 1) {
			if ((int16_t)n2 >> 8 < 0) n5 = -((int16_t)n2);
			else n5 = n2;
			q1 = p;
			n4 = b16(p + 2) - n5;
		} else {
			if ((int16_t)n2 >> 8 < 0) n3 = -((int16_t)n2);
			else n3 = n2;
			q1 = p;
			n4 = n3 + b16(p + 2);
		}
		b16s(q1 + 2, n4);
		if (c != 0) b16s(p + 28, a + b16(p + 28));
	}
}

/* F2:B055 */
void f2_b055(uint8_t *p, uint8_t a)
{
	uint8_t f[4];
	uint8_t k;
	uint8_t *q1;
	if (a != 0) {
		k = f2_b0ae(p, f, f + 2, a);
		if (k == 1 || k == 4) {
			q1 = p + f[1] * 35;
			f2_b135(q1, p + f[3] * 35, k);
			b16s(q1 + 26, f2_bd70(q1 + 11, q1 + 19));
		}
	}
}

/* F2:B0AE */
uint8_t f2_b0ae(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t a)
{
	uint16_t n1, n2, n3;
	uint8_t k;
	k = 0;
	n1 = f2_bacb(p, a);
	n2 = f2_bacb(p, a - 1);
	if ((int16_t)n1 >= 0 && (int16_t)n2 >= 0) {
		if (p[(uint16_t)(n1 * 35) + 24] != 1 || p[(uint16_t)(n2 * 35) + 24] != 2) {
			if (p[(uint16_t)(n1 * 35) + 24] != 2 || p[(uint16_t)(n2 * 35) + 24] != 1) return k;
			k = 1;
			b16s(p2, n2);
			n3 = n1;
		} else {
			k = 4;
			b16s(p2, n1);
			n3 = n2;
		}
		b16s(p3, n3);
	}
	return k;
}

/* F2:B135 */
void f2_b135(uint8_t *p, uint8_t *p2, uint8_t a)
{
	int16_t n1, n4, n5, n6, n9, n10;
	uint16_t n2, n3, n7, n8;
	if (a != 1) {
		if (a == 4) {
			if (!f2_bdda(p)) {
				b16s(p + 11, b16(p2 + 19));
				b16s(p + 13, b16(p2 + 21));
			} else {
				b16s(p + 11, b16(p2 + 19));
				n6 = e2_bed8(p, b16(p + 11));
				b16s(p + 13, n6);
				if ((int16_t)b16(p2 + 21) <= n6) n7 = -((int16_t)b16(p + 9));
				else n7 = b16(p + 9);
				n8 = f2_bd70(p + 11, p2 + 19);
				n9 = f7_a398(n7);
				n10 = f7_a3d1(n7);
				b16s(p + 11, b16(p + 11) + ((uint32_t)(n10 * (int16_t)((uint32_t)(n9 * n8) >> 14)) >> 14));
				b16s(p + 13, e2_bed8(p, b16(p + 11)));
			}
		}
	} else if (!f2_bdda(p)) {
		b16s(p + 19, b16(p2 + 11));
		b16s(p + 21, b16(p2 + 13));
	} else {
		b16s(p + 19, b16(p2 + 11));
		n1 = e2_bed8(p, b16(p + 19));
		b16s(p + 21, n1);
		if ((int16_t)b16(p2 + 13) <= n1) n2 = -((int16_t)b16(p + 9));
		else n2 = b16(p + 9);
		n3 = f2_bd70(p + 19, p2 + 11);
		n4 = f7_a398(n2);
		n5 = f7_a3d1(n2);
		b16s(p + 19, b16(p + 19) + ((uint32_t)(n5 * (int16_t)((uint32_t)(n4 * n3) >> 14)) >> 14));
		b16s(p + 21, e2_bed8(p, b16(p + 19)));
	}
}

/* F2:B28B */
void f2_b28b(uint8_t *p, uint8_t a)
{
	uint8_t f[6];
	int16_t n2;
	uint16_t n1, n3;
	uint8_t k;
	uint8_t *q1, *q2, *q3 = 0;
	k = 0;
	q1 = p + 1;
	q2 = q1 + (uint8_t)f2_bacb(q1, a) * 35;
	n1 = f2_bb64(q1, a);
	if ((int16_t)n1 >= 0) {
		q3 = q1 + (uint8_t)n1 * 35;
		if (q2[24] == 2 && q3[24] == 1) k = 1;
	}
	if (k != 0) {
		b16s(q2 + 13, e2_bed8(q2, b16(q2 + 11)));
		f2_a699(p, a, 6, f, f + 2);
		if ((int8_t)e2_b840(f + 4, b16(f), b16(f + 2), 2, p[0], 0) >= 0) {
			n2 = b16(q2 + 13) - b16(f + 4);
			if ((p[0] == 1 && n2 < -200) || (p[0] == 2 && n2 > 200)) {
				n3 = b16(q3 + 9);
				if (q2[23] != 2) f2_b37a(q2, n2, n3);
				else f2_b402(q2, n2, n3);
			}
		}
	}
}

/* F2:B37A */
void f2_b37a(uint8_t *p, int16_t a, uint16_t b)
{
	int16_t n1, n2, n3;
	uint16_t n4, n5;
	n1 = f7_a398(b);
	n2 = f7_a3d1(b);
	n3 = (uint32_t)(a * n2) >> 14;
	n4 = (uint32_t)(n3 * n1) >> 14;
	n5 = (uint32_t)(n3 * n2) >> 14;
	b16s(p + 4, b16(p + 4) + n4);
	b16s(p + 2, b16(p + 2) - n5);
	b16s(p + 11, b16(p + 11) + n4);
	b16s(p + 13, b16(p + 13) - n5);
	b16s(p + 15, b16(p + 15) + n4);
	b16s(p + 17, b16(p + 17) - n5);
	b16s(p + 19, b16(p + 19) + n4);
	b16s(p + 21, b16(p + 21) - n5);
}

/* F2:B402 */
void f2_b402(uint8_t *p, int16_t a, uint16_t b)
{
	int16_t n1, n2, n3;
	uint32_t l;
	n1 = f7_a398(b);
	n2 = f7_a3d1(b);
	n3 = (uint32_t)(a * n2) >> 14;
	b16s(p + 11, ((uint32_t)(n3 * n1) >> 14) + b16(p + 11));
	b16s(p + 13, b16(p + 13) - ((uint32_t)(n3 * n2) >> 14));
	b16s(p + 21, e2_bed8(p, b16(p + 19)));
	l = (uint32_t)(int16_t)b16(p + 13);
	b16s(p, div32((int32_t)((uint32_t)((uint32_t)shl32(sub32((int16_t)b16(p + 21), (int32_t)l), 10) >> 16) << 16 | ((uint8_t)((p[22] - (uint8_t)l) * 4) << 8)), (int16_t)b16(p + 19) - (int16_t)b16(p + 11)));
	b16s(p + 9, e2_bf25(b16(p)));
	b16s(p + 2, b16(p + 13));
	b16s(p + 4, b16(p + 11));
	b16s(p + 7, kb(0x365C));
	b16s(p + 26, f2_bd70(p + 11, p + 19));
}

/* F2:B4E5 */
uint16_t f2_b4e5(uint8_t *p, uint8_t a)
{
	uint8_t f[4];
	b32s(f, 0);
	f2_a699(p, a, 4, f, f + 2);
	return e2_bbf4(b16(f), b16(f + 2), p[0]);
}

/* F2:B514 */
uint16_t f2_b514(uint8_t *p, uint8_t a)
{
	int16_t n3;
	int32_t l;
	uint16_t n1, n2;
	uint8_t k;
	uint8_t *q1;
	q1 = p + 1;
	n1 = f2_bb64(q1, a);
	k = f2_bacb(q1, a);
	n2 = f2_bb87(q1, a);
	b16s(q1 + k * 35 + 26, f2_bd70(q1 + k * 35 + 11, q1 + k * 35 + 19));
	if ((int16_t)n1 < 0 || (int16_t)n2 < 0) {
		l = (int16_t)b16(q1 + k * 35 + 26);
		n3 = 0 - b16(p + 125);
	} else {
		l = (int16_t)b16(q1 + k * 35 + 26);
		n3 = b16(q1 + (uint8_t)n2 * 35 + 21) - b16(q1 + (uint8_t)n1 * 35 + 21);
	}
	return e2_bf25(div32(n3 * 1024, l));
}

/* F2:B5DE */
void f2_b5de(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, int16_t b)
{
	int16_t n2, n3;
	uint16_t n1, n4;
	if (a == 0 && b == 0) {
		n1 = b16(p4 + 6) - b16(p3 + 6);
		b = f7_a398(n1);
		a = f7_a3d1(n1);
	}
	n2 = b16(p2) - b16(p3);
	n3 = b16(p2 + 2) - b16(p3 + 2);
	n4 = ((uint32_t)add32(n2 * b, n3 * a) >> 14) + b16(p4 + 2);
	b16s(p, ((uint32_t)(n2 * a - n3 * b) >> 14) + b16(p4));
	b16s(p + 2, n4);
}

/* F2:B67C */
void f2_b67c(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b, uint8_t c)
{
	if (a == 0 && b == 0) {
		a = f7_a398(b16(p2 + 6));
		b = f7_a3d1(b16(p2 + 6));
	}
	if (!f2_bdda(p)) b16s(p + 9, b16(p + 9) - b16(p2 + 6));
	else e2_b456(b16(p2), b16(p2 + 2), b16(p2 + 6), p);
	f2_bf0b(p + 11, p2, p, a, b);
	if (p[24] != 2 || c == 0) {
		b16s(p + 15, b16(p + 11));
		b16s(p + 17, b16(p + 13));
	} else {
		f2_bf0b(p + 15, p2, p, a, b);
	}
	f2_bf0b(p + 19, p2, p, a, b);
}

/* F2:B71F */
void f2_b71f(uint8_t *p)
{
	int16_t n1;
	uint16_t n2;
	uint8_t k;
	uint8_t *q1;
	q1 = p + 1;
	n1 = f2_bb15(q1);
	if (n1 > 0) {
		n2 = f2_bacb(q1, n1);
		k = p[118] - 1;
		if (k < kb(0x3626) && b16(q1 + (uint8_t)n2 * 35 + 26) < (uint16_t)(kw(0x3627 + k * 2) - kw(0x365F))) {
			f2_9ff3(q1);
			p[118]--;
		}
	}
}

/* F2:B77A */
uint16_t f2_b77a(uint8_t *p, uint8_t a)
{
	uint16_t n1, n2, n3;
	uint8_t *q1, *q2;
	n1 = 0;
	q1 = p + 1;
	n2 = f2_bacb(q1, a);
	if ((int16_t)n2 >= 0) {
		q2 = q1 + (uint8_t)n2 * 35;
		if (q2[24] == 1) {
			if (p[120] == 5 || p[120] == 6) n3 = b16(p + 108) - kw(0x365F);
			else n3 = b16(p + 108);
		} else {
			if (q2[24] != 2) {
				n1 = 0;
				return n1;
			}
			if (p[140] != 0) n3 = b16(q2 + 19) - b16(q2 + 11);
			else n3 = b16(p + 110);
		}
		n1 = n3;
	}
	return n1;
}

/* F2:B7DF */
uint8_t f2_b7df(void)
{
	if (kb(0x362B) >= 255) {
		ksb(0x362B, 1);
		return 1;
	}
	ksb(0x362B, kb(0x362B) + 1);
	return kb(0x362B);
}

/* F2:B7F3 */
uint8_t f2_b7f3(uint8_t *p)
{
	uint16_t n1, n2, n3;
	uint8_t k, k2;
	uint8_t *q1;
	k = 0;
	q1 = p + 1;
	if (p[122] == 4) {
		n1 = f2_baef(q1);
		k2 = n1;
		n2 = f2_bacb(q1, n1);
		if (q1[(uint8_t)n2 * 35 + 24] == 1) {
			n3 = f2_bb64(q1, k2);
			if ((int16_t)n3 >= 0 && q1[(uint8_t)n3 * 35 + 24] == 2) {
				k = 1;
				f2_9fca(q1);
			}
		} else if (q1[(uint8_t)n2 * 35 + 24] == 2) k = 1;
	}
	return k;
}

/* F2:B85B */
uint8_t f2_b85b(uint8_t *p)
{
	uint8_t k;
	k = 0;
	if (p[122] == 1) k = 1;
	return k;
}

/* F2:B870 */
void f2_b870(uint8_t *p, uint8_t *p2)
{
	b16s(p2 + 7, b16(p + 7));
	b16s(p2 + 2, b16(p + 2));
	b16s(p2 + 4, b16(p + 4));
	b16s(p2 + 9, b16(p + 9));
	p2[6] = p[6];
	b16s(p2, b16(p));
}

/* F2:B88D */
uint16_t f2_b88d(uint8_t *p, uint8_t *p2)
{
	int16_t n2, n3;
	uint16_t n1;
	if ((int16_t)e2_bed8(p, b16(p2 + 4)) >> 8 < 0) n1 = -((int16_t)e2_bed8(p, b16(p2 + 4)));
	else n1 = e2_bed8(p, b16(p2 + 4));
	n2 = n1;
	if ((int16_t)b16(p2 + 2) >= 0) n3 = b16(p2 + 2);
	else n3 = -((int16_t)b16(p2 + 2));
	return (uint32_t)((int16_t)(n3 - n2) * (int16_t)f7_a3d1(b16(p + 9))) >> 14;
}

/* F2:B910 */
void f2_b910(uint8_t *p, uint8_t a)
{
	uint8_t f[4];
	int16_t n2;
	uint16_t n1;
	uint8_t *q1;
	b32s(f, 0);
	q1 = p + (uint8_t)f2_bacb(p + 1, a) * 35 + 1;
	if (f2_bdda(q1) && q1[24] == 1) {
		f2_a699(p, a, 4, f, f + 2);
		n1 = e2_bbf4(b16(f), b16(f + 2), p[0]);
		n2 = b16(q1 + 9) - n1;
		if (n2 > 2184 || n2 < -2184) {
			f2_b8f3(q1);
			q1[23] = 0;
			q1[25] = 0;
			b16s(q1 + 28, 0);
		}
	}
}

/* F2:B9B4 */
void f2_b9b4(uint8_t *p)
{
	f2_9f8c(p + p[105] * 35);
	p[105] = (p[105] + 1) % 3;
	if (p[106] != 0) p[106]--;
}

/* F2:B9E0 */
void f2_b9e0(uint8_t *p)
{
	int16_t n1;
	uint8_t *q1, *q2;
	q1 = p + 1;
	n1 = f2_baef(q1);
	if (n1 >= 0) {
		q2 = q1 + (uint8_t)f2_bacb(q1, n1) * 35;
		if (q2[24] == 2 && kb(0x3625) != 0) b16s(q2 + 19, b16(p + 110) + b16(q2 + 11));
		f2_a53c(p);
	}
}

/* F2:BA23 */
void f2_ba23(uint8_t *p)
{
	uint8_t k;
	f2_9ff3(p + 1);
	ksb(0x3624, 0);
	if ((uint8_t)(p[120] - 1) < 6) {
		switch ((uint8_t)(p[120] - 1)) {
		case 0:
			if (!f2_b85b(p)) {
				f2_a35c(p);
				p[120] = 3;
				p[121] = 3;
				goto L1;
			}
			p[120] = f2_a0b1(p);
			break;
		case 1:
			if (p[140] != 0) return;
			p[120] = 3;
			return;
		case 2:
			f2_a3d5(p);
			p[120] = 0;
			break;
		case 3:
			f2_a188(p);
			p[120] = 0;
			k = 4;
			goto L2;
		case 4:
			f2_a35c(p);
			p[120] = 6;
			return;
		case 5:
			f2_a253(p);
			f2_b71f(p);
			p[121] = 4;
			p[120] = 0;
			goto L1;
		}
		k = 1;
L2:;
		p[122] = k;
		return;
L1:;
		ksb(0x3624, p[0]);
	}
}

/* F2:BACB */
uint16_t f2_bacb(uint8_t *p, uint8_t a)
{
	uint16_t n1;
	if (p[105] != 0 || p[106] != 0) n1 = (p[105] + a) % 3;
	else n1 = p[106];
	return n1;
}

/* F2:BAEF */
uint16_t f2_baef(uint8_t *p)
{
	uint16_t n1;
	n1 = -1;
	if (!p) spas_bgnd(0x7CBAFAu);
	if (p) {
		if (p[106] != 0) n1 = p[106] - 1;
		else n1 = 0;
	}
	return n1;
}

/* F2:BB15 */
uint16_t f2_bb15(uint8_t *p)
{
	int16_t n1, n2, n3;
	uint16_t n4;
	uint8_t k;
	n1 = -1;
	n2 = f2_baef(p);
	n3 = n2;
	if (n2 >= 0) {
		k = n2;
		for (;;) {
			n4 = f2_bacb(p, k);
			if (p[(uint8_t)n4 * 35 + 24] == 1 && (int16_t)b16(p + (uint8_t)n4 * 35 + 19) >= -0x2710) break;
			n3--;
			if (n3 < 0) return n1;
			k = n3;
		}
		n1 = n3;
	}
	return n1;
}

/* F2:BB64 */
uint16_t f2_bb64(uint8_t *p, uint8_t a)
{
	uint16_t n1;
	n1 = -1;
	if (a != 0 && a < p[106]) n1 = f2_bacb(p, a - 1);
	return n1;
}

/* F2:BB87 */
uint16_t f2_bb87(uint8_t *p, uint8_t a)
{
	uint16_t n1;
	n1 = -1;
	if (a < p[106] - 1) n1 = f2_bacb(p, a + 1);
	return n1;
}

/* F2:BBB1 */
void f2_bbb1(uint8_t *p, uint16_t a)
{
	uint8_t f[38];
	int16_t n2;
	uint16_t n1, n3, n4;
	uint8_t k;
	b16s(f + 19, a + 1);
	f2_be6c(f + 21, 0);
	b32s(p + 143, 0);
	if (kw(0x362C) != kw(0x3630)) {
		f[18] = f2_bea4(p[0]);
		n1 = -((int16_t)kw(b16(f + 19) + 6));
		b16s(f + 12, f7_a3d1(n1));
		n2 = f7_a398(n1);
		b16s(f + 14, div32(n2 * 0x4000, (int16_t)b16(f + 12)));
		f2_b5de(f + 4, km(0x362C), km(b16(f + 19)), f + 21, b16(f + 12), n2);
		f2_b5de(f + 8, km(0x3630), km(b16(f + 19)), f + 21, b16(f + 12), n2);
		n3 = ((uint32_t)((int16_t)b16(f + 14) * (int16_t)b16(f + 6)) >> 14) + b16(f + 4);
		n4 = ((uint32_t)((int16_t)b16(f + 14) * (int16_t)b16(f + 10)) >> 14) + b16(f + 8);
		k = f2_bdcd(p[0]);
		b16s(f + 16, kw(0x3638 + k * 4) - n3);
		b16s(f + 36, n3 - n4);
		if ((int16_t)b16(f + 16) < 0) {
			b16s(f + 36, b16(f + 36) + b16(f + 16));
			b16s(f + 16, 0);
		}
		f[18] = e2_bb9c(f, b16(f + 16), b16(f + 36), 0, 3, f[18]);
		if (f[18] == 0) {
			f2_b5de(f, f, f + 21, km(b16(f + 19)), b16(f + 12), -n2);
			b16s(p + 143, b16(f));
			b16s(p + 145, b16(f + 2));
		}
	}
}

/* F2:BD19 */
uint16_t f2_bd19(uint8_t *p, uint8_t a)
{
	uint16_t n1, n2;
	uint8_t *q1;
	n1 = 0;
	q1 = p + (uint16_t)(f2_bacb(p + 1, a) * 35) + 1;
	if (q1[24] == 1) {
		if (!f2_bdda(q1)) {
			if (kb(0x3666) == 0) {
				n2 = f2_b514(p, a);
				goto L1;
			}
			if (kb(0x3666) == 1) {
				n1 = 0;
				return n1;
			}
		}
		n2 = b16(q1 + 9);
L1:;
		n1 = n2;
	}
	return n1;
}

/* F2:BD70 */
uint16_t f2_bd70(uint8_t *p, uint8_t *p2)
{
	int32_t l, l2;
	l = (int16_t)b16(p2) - (int16_t)b16(p);
	l2 = (int16_t)b16(p2 + 2) - (int16_t)b16(p + 2);
	return f7_a247(add32(mul32(l2, l2), mul32(l, l)));
}

/* F2:BDCD */
uint8_t f2_bdcd(uint8_t a)
{
	uint8_t k;
	if (a != 1) k = 1;
	else k = a - 1;
	return k;
}

/* F2:BDDA */
uint8_t f2_bdda(uint8_t *p)
{
	uint8_t k;
	k = 0;
	if (kb(0x365C) <= b16(p + 7) && p[6] != 0) k = 1;
	return k;
}

/* F2:BEA4 */
uint8_t f2_bea4(uint8_t a)
{
	uint8_t k;
	if (a != 1) k = 1;
	else k = 2;
	return k;
}

/* F2:BEB3 */
void f2_beb3(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b)
{
	uint8_t k, k2;
	if (a == 0 && b == 0) {
		a = f7_a398(b16(p2 + 6));
		b = f7_a3d1(b16(p2 + 6));
	}
	k = 0;
	k2 = 0;
	for (;;) {
		if (p[k2 * 35 + 24] != 0) f2_b67c(p + k * 35, p2, a, b, p[k2 * 35 + 33]);
		k++;
		if (k >= 3) {
			f2_a073(p);
			return;
		}
		k2 = k;
	}
}

/* F2:BF0B */
void f2_bf0b(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, int16_t b)
{
	uint16_t n1;
	uint32_t l, l2;
	l = (uint32_t)((int16_t)b16(p) - (int16_t)b16(p2));
	l2 = (uint32_t)((int16_t)b16(p + 2) - (int16_t)b16(p2 + 2));
	b16s(p, (uint32_t)add32(mul32((int32_t)l, b), mul32((int32_t)l2, a)) >> 14);
	if (!f2_bdda(p3)) n1 = (uint32_t)sub32(mul32((int32_t)l2, b), mul32((int32_t)l, a)) >> 14;
	else n1 = e2_bed8(p3, b16(p));
	b16s(p + 2, n1);
}
