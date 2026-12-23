/* 주차 공간 탐지: 원본 E1 의 함수 79개 (E1:845C–E1:BEFD). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* E1:845C */
uint8_t e1_845c(uint8_t *p, uint8_t *p2)
{
	int16_t n1, n2, n3, n4;
	int32_t l5;
	uint32_t l = 0, l2 = 0, l3 = 0, l4 = 0, l6;
	uint8_t k;
	ksw(0xA345, 0);
	ksl(0xA341, 0);
	k = 0;
	if (!p) spas_bgnd(0x784473u);
	if (!p2) spas_bgnd(0x784479u);
	if (p && p2) {
		n1 = f7_a3d1(b16(p));
		l = (uint32_t)(((int32_t)l & -0x1000000) | ((uint32_t)(b16(p + 2) * n1) >> 8));
		ksw(0xA345, (int32_t)((uint32_t)(uint16_t)(int8_t)((int32_t)l >> 16) << 16 | (uint16_t)l) >> 6);
		n2 = f7_a3d1(b16(p2));
		l2 = (uint32_t)(((int32_t)l2 & -0x1000000) | ((uint32_t)(b16(p2 + 2) * n2) >> 8));
		ksw(0xA345, kw(0xA345) - ((int32_t)((uint32_t)(uint16_t)(int8_t)((int32_t)l2 >> 16) << 16 | (uint16_t)l2) >> 6));
		n3 = f7_a398(b16(p));
		l3 = (uint32_t)(((int32_t)l3 & -0x1000000) | ((uint32_t)(b16(p + 2) * n3) >> 8));
		ksw(0xA343, (int32_t)((uint32_t)(uint16_t)(int8_t)((int32_t)l3 >> 16) << 16 | (uint16_t)l3) >> 6);
		ksw(0xA341, (int8_t)(((int32_t)((uint32_t)(uint16_t)(int8_t)((int32_t)l3 >> 16) << 16 | (uint16_t)l3) >> 6) >> 16));
		n4 = f7_a398(b16(p2));
		l4 = (uint32_t)(((int32_t)l4 & -0x1000000) | ((uint32_t)(b16(p2 + 2) * n4) >> 8));
		l5 = (int32_t)((uint32_t)(uint16_t)(int8_t)(((int32_t)((uint32_t)(uint16_t)(int8_t)((int32_t)l4 >> 16) << 16 | (uint16_t)l4) >> 6) >> 16) << 16 | (uint16_t)((int32_t)((uint32_t)(uint16_t)(int8_t)((int32_t)l4 >> 16) << 16 | (uint16_t)l4) >> 6));
		l6 = (uint32_t)sub32(kl(0xA341), l5);
		ksw(0xA343, kw(0xA343) - (int16_t)l5);
		ksw(0xA341, (int32_t)l6 >> 16);
		e1_8f76(1);
		k = e1_8f76(2);
	}
	return k;
}

/* E1:8565 */
uint8_t e1_8565(uint8_t *p)
{
	uint8_t k, k2;
	uint8_t *q1, *q2;
	k = 0;
	if (!p) spas_bgnd(0x78456Du);
	if (p) {
		q1 = km(0xA339);
		q2 = p;
		k2 = 8;
		for (;;) {
			q1[0] = q2[0];
			if (k2 == 1) break;
			q1 += 1;
			q2 += 1;
			k2--;
		}
		k = e1_956b();
		if (k == 0) spas_bgnd(0x784589u);
		if (k != 0) {
			k = e1_8f76(1);
			if (k != 0) k = e1_8f76(2);
		}
	}
	return k;
}

/* E1:85C0 */
uint16_t e1_85c0(uint8_t *p, uint8_t a)
{
	uint16_t n1;
	uint8_t k, k2, k3;
	if (a == 0) {
		k = a;
		n1 = kw(0xA3F2);
		k2 = 0;
		k3 = 7;
	} else {
		k = a;
		n1 = kw(0xA3F0);
		k2 = 12;
		k3 = 3;
	}
	e1_bd25(p, k3, k2, n1, k);
	return e1_9557(a);
}

/* E1:85EF */
void e1_85ef(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint8_t f[6];
	uint16_t n1, n2, n3, n4, n5, n6, n7, n8, n9;
	uint8_t k;
	if (p4[1] != 2) {
		e1_992f(1, p3, p2);
		k = 1;
	} else {
		e1_992f(0, p3, p2);
		k = 0;
	}
	b16s(f + 1, e1_85c0(p2, k));
	n1 = 0;
	f[0] = 0;
	if (p4[1] == 2 && b16(p2) == 3500 && b16(p2 + 2) == 3500 && b16(p2 + 4) == 3500 && b16(p2 + 6) == 3500) {
		e1_87bd(f + 3, p2, p3);
		if (f[5] == 0 || b16(p3 + 26) <= b16(f + 3)) {
			f[0] = 1;
		} else {
			f[0] = 1;
			n2 = b16(f + 3);
			if ((int16_t)kw(0xA33E) >= 0 || (uint16_t)-((int16_t)kw(0xA33E)) <= n2) {
				if ((int8_t)kb(0xA33E) >= 0) {
					if ((int8_t)kb(0xA33E) >= 0) n4 = kw(0xA33E);
					else n4 = -((int16_t)kw(0xA33E));
					n3 = n2 - n4;
				} else {
					n3 = n2 - kw(0xA33E);
				}
				n2 = n3;
			} else {
				f[5] = 0;
			}
			n5 = n2 - kw(0xA3DB);
			if (kw(0xA3D9) <= n5) goto L1;
		}
		n5 = kw(0xA3D9);
L1:;
		n1 = n5;
	}
	if (p4[1] == 1 && b16(p2 + 26) == 3500 && b16(p2 + 24) == 3500) {
		e1_888c(f + 3, p2, p3);
		if (f[5] == 0) {
			f[0] = 1;
		} else {
			f[0] = 1;
			n6 = b16(f + 3);
			if ((int16_t)kw(0xA33C) >= 0 || (uint16_t)-((int16_t)kw(0xA33C)) <= n6) {
				if ((int8_t)kb(0xA33C) >= 0) {
					if ((int8_t)kb(0xA33C) >= 0) n8 = kw(0xA33C);
					else n8 = -((int16_t)kw(0xA33C));
					n7 = n8 + n6;
				} else {
					n7 = n6 + kw(0xA33C);
				}
				n6 = n7;
			} else {
				f[5] = 0;
			}
			n9 = kw(0xA3DB) + n6;
			if (n9 <= kw(0xA3D9)) goto L2;
		}
		n9 = kw(0xA3D9);
L2:;
		n1 = n9;
	}
	ksb(0xA3DD, 0);
	b16s(p, n1);
	b16s(p + 2, b16(f));
	p[4] = f[2];
}

/* E1:87BD */
void e1_87bd(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint8_t f[13];
	uint16_t n1;
	uint8_t k, k2;
	b16s(f, 0x2710);
	b16s(f + 6, b16(p3));
	f[8] = 0;
	k = 13;
	k2 = 13;
	for (;;) {
		ksw(0xA3B3, b16(p3 + k2 * 2));
		f[5] = e1_a175(p2, k - 2, k - 1, k);
		if (f[5] != 0) {
			n1 = e1_bda5(p2, p3, k - 1, k - 2, k, 0);
			b16s(f + 3, b16(p3 + k * 2 - 4) - b16(f + 6));
			if ((uint16_t)(b16(f + 3) + n1) < b16(f) && n1 != 0xFFFF) {
				b16s(f, n1 + b16(f + 3));
				f[8] = 1;
			}
		}
		k--;
		if (k <= 1) break;
		k2 = k;
	}
	e1_bd72(f, f[8], b16(f), b16(f + 6));
	b16s(p, b16(f));
	p[2] = f[2];
}

/* E1:888C */
void e1_888c(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint8_t f[7];
	uint16_t n1, n2;
	uint8_t k, k2;
	b16s(f, 0);
	b16s(f + 4, b16(p3));
	f[6] = 0;
	k = 2;
	k2 = 2;
	for (;;) {
		ksw(0xA3B1, b16(p3 + k2 * 2));
		f[3] = e1_a175(p2, k, k - 1, k - 2);
		if (f[3] != 0) {
			n1 = e1_bda5(p2, p3, k + 1, k, k + 2, 1);
			n2 = b16(p3 + k * 2) - b16(f + 4);
			if (n1 < n2 && b16(f) < (uint32_t)(n2 - n1) && n1 != 0xFFFF) {
				b16s(f, n2 - n1);
				f[6] = 1;
			}
		}
		k++;
		if (k >= 13) break;
		k2 = k;
	}
	e1_bd72(f, f[6], b16(f), b16(f + 4));
	b16s(p, b16(f));
	p[2] = f[2];
}

/* E1:896B */
void e1_896b(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint16_t n1 = 0, n2, n3, n4, n5, n6 = 0;
	uint8_t k, k2, k3 = 0;
	k = 0;
	n1 = (uint8_t)n1;
	n2 = 0;
	n3 = 0;
	if (a == 1) {
		n3 = kw(0xA3AB);
		n2 = kw(0xA3AF);
	}
	if (a == 2) {
		n3 = kw(0xA3A9);
		n2 = kw(0xA3AD);
	}
	if (n2 <= 1000) n4 = 0;
	else n4 = n2 - 1000;
	if (n3 <= 1000) n5 = 0;
	else n5 = n3 - 1000;
	if (n4 < b16(p2 + 4) && kb(0xA3EB) == 0) {
		k = e1_8a2a(p2, a);
		if (k != 0) n1 = 2 << 8 | (uint8_t)n1;
	}
	if (k == 0 && n5 <= b16(p2 + 4)) {
		if (e1_8b7d(p2, a)) n1 = 1 << 8 | (uint8_t)n1;
	}
	if (n1 >> 8 == 2 || n1 >> 8 == 1) k2 = 1;
	else k2 = 0;
	ksw(0xA3A7, k2);
	b16s(p, n1);
	b16s(p + 2, n6);
	p[4] = k3;
}

/* E1:8A2A */
uint8_t e1_8a2a(uint8_t *p, uint8_t a)
{
	uint16_t n1;
	uint8_t k, k2;
	k = 0;
	if (kb(0xA3EA) == 0 || kw(0xA3F2) == 3500) {
		k2 = e4_baa0(p, 7, 9, 1, a);
		if (k2 != 0) {
			if (a != 1) n1 = kw(0xA3E6);
			else n1 = kw(0xA3E8);
			ksw(0xA3A1, n1);
		} else if (b16(p + 42) != 3500 && b16(p + 40) != 3500 && b16(p + 38) != 3500) k2 = e1_b7ce(p + 32, 6, 7, 8, 9, 1, a);
		ksw(0xA3F2, kw(0xA3A1));
		if (k2 != 0) {
			if (a != 1) {
				if ((uint16_t)(kw(0xA3A1) + kw(0xA3B9)) <= kw(0xA3A3)) {
					k = 1;
					ksw(0xA3F2, kw(0xA3A1));
					if (kw(0xA3F2) != 3500) ksw(0xA3E6, kw(0xA3F2));
				}
				ksw(0xA3A3, kw(0xA3A1));
			} else {
				if ((uint16_t)(kw(0xA3A1) + kw(0xA3B9)) <= kw(0xA3A5)) {
					k = 1;
					ksw(0xA3F2, kw(0xA3A1));
					if (kw(0xA3F2) != 3500) ksw(0xA3E8, kw(0xA3F2));
				}
				ksw(0xA3A5, kw(0xA3A1));
			}
		}
	} else {
		k = 1;
		if (a != 1) {
			ksw(0xA3A3, kw(0xA3F2));
			if (b16(p + 58) == 3500 && b16(p + 56) == 3500) ksw(0xA3E6, kw(0xA3A3));
		} else {
			ksw(0xA3A5, kw(0xA3F2));
			if (b16(p + 58) == 3500 && b16(p + 56) == 3500) ksw(0xA3E8, kw(0xA3A5));
		}
	}
	return k;
}

/* E1:8B7D */
uint8_t e1_8b7d(uint8_t *p, uint8_t a)
{
	uint16_t n1, n2, n3, n4;
	uint8_t k, k2;
	k = 0;
	if (kb(0xA3EB) != 0) {
		if (a != 1) n1 = kw(0xA3E6);
		else n1 = kw(0xA3E8);
		ksw(0xA3F0, n1);
		if (kb(0xA3EB) != 0 && kw(0xA3F0) != 3500) {
			k = 1;
			if (a != 1) {
				n3 = 3500;
				goto L1;
			}
			n2 = 3500;
			goto L2;
		}
	}
	ksw(0xA39F, 3500);
	k2 = e4_baa0(p, 7, 9, 0, a);
	if (k2 != 0) {
		if (a != 1) n4 = kw(0xA3E6);
		else n4 = kw(0xA3E8);
		ksw(0xA39F, n4);
	} else if (b16(p + 50) != 3500 && b16(p + 52) != 3500 && b16(p + 54) != 3500) k2 = e1_b7ce(p + 32, 6, 7, 8, 9, 0, a);
	if (k2 == 0) return k;
	if (a == 1) {
		if ((uint16_t)(kw(0xA3E8) + kw(0xA3B9)) <= kw(0xA39F)) {
			k = 1;
			ksw(0xA3F0, kw(0xA3E8));
		}
		n2 = kw(0xA39F);
		goto L2;
	}
	if ((uint16_t)(kw(0xA3E6) + kw(0xA3B9)) <= kw(0xA39F)) {
		k = 1;
		ksw(0xA3F0, kw(0xA3E6));
	}
	n3 = kw(0xA39F);
L1:;
	ksw(0xA3E6, n3);
	return k;
L2:;
	ksw(0xA3E8, n2);
	return k;
}

/* E1:8C8E */
uint8_t e1_8c8e(uint16_t a, uint16_t b, uint16_t c, uint8_t d)
{
	uint8_t k;
	k = 0;
	if (d == 1) k = e1_8cd1(a, b, c, d, km(0xA161));
	if (d == 2) k = e1_8cd1(a, b, c, d, km(0xA099));
	return k;
}

/* E1:8CD1 */
uint8_t e1_8cd1(uint16_t a, uint16_t b, uint16_t c, uint8_t d, uint8_t *p)
{
	uint8_t f[16];
	uint16_t n1, n2, n3;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3;
	f[10] = 0;
	b16s(f + 3, 0);
	b16s(f, 0);
	f[2] = 0;
	ksb(0xA392, 0);
	f[5] = 0;
	ksb(0xA03A, 100);
	if ((uint16_t)(a - b16(p + 30)) >= 160 || ((uint16_t)(a - b16(p + 30)) < 160 && c <= (uint16_t)(b + 1000) && b != 3500 && c != 3500 && b16(p + 86) != 3500 && b16(p + 114) == 3500) || b16(p + 170) != 3500) {
		f[10] = 1;
		if (d != 1) {
			b16s(f + 11, kw(0xA3C1));
			q1 = p;
			n1 = kw(0xA3BF);
		} else {
			b16s(f + 11, kw(0xA3BD));
			q1 = p;
			n1 = kw(0xA3BB);
		}
		b16s(f + 13, n1);
		f[15] = e1_9ae2(b, c, b16(f + 11), b16(f + 13), a, q1);
		b16s(p, b16(p) + 1);
		if (b16(p) > 5 && f[15] == 0) {
			b16s(p, 5);
			e1_9c6d(p, d);
			p[2] = p[3];
			ksw(0xA3A7, 0);
			if (d != 1 || kb(0xAB42) == 0) {
				if (d != 2) {
					q3 = p;
				} else {
					if (kb(0xAB41) != 0) goto L1;
					q3 = p;
				}
				e1_896b(f + 5, q3, d);
				if (f[5] == 1) p[3] = 1;
				if (f[5] != 2) goto L2;
				p[3] = 2;
				goto L2;
			}
L1:;
			p[3] = 2;
			ksw(0xA3A7, 1);
L2:;
			if (kw(0xA3A7) == 1) {
				e1_befd(f, p, f[5]);
				ksb(0xA392, f[2]);
				ksb(0xA395, f[5]);
				if (b16(f) == 0 && kb(0xA395) == 1) ksw(0xA3F0, 3500);
			}
			if (d != 1) {
				k = d;
				n2 = b16(f + 3);
				n3 = b16(f);
				q2 = p;
				k2 = 59;
			} else {
				k = d;
				n2 = b16(f + 3);
				n3 = b16(f);
				q2 = p;
				k2 = 105;
			}
			f[10] = e1_b754(km(160 << 8 | k2), q2, n3, n2, k);
		}
	}
	return f[10];
}

/* E1:8E7A */
uint16_t e1_8e7a(int16_t a, uint16_t b)
{
	uint16_t n1;
	n1 = b;
	if (a > 0 && a < 3000) n1 = a + n1;
	return n1;
}

/* E1:8E95 */
void e1_8e95(uint8_t *p, uint8_t a)
{
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4;
	if (a == 6) {
		ksw(0xA3C9, b16(p));
		ksw(0xA3C7, b16(p + 2));
		if ((uint16_t)(kw(0xA3C9) + 1100) < kw(0xA3C7)) ksl(0xA3C7, (int32_t)((uint32_t)3500 << 16 | kw(0xA3C7)));
		if (kw(0xA3C9) <= 3000) {
			q1 = p;
		} else {
			ksl(0xA3C7, 0xDAC0DAC);
			q1 = p;
		}
		if (kw(0xA3CB) == b16(q1 + 12)) {
			q2 = q1;
			k = 0;
		} else {
			q2 = q1;
			k = 1;
		}
		ksb(0xA3CF, k);
		ksw(0xA3CB, b16(q2 + 12));
	}
	if (a == 11) {
		ksw(0xA3C5, b16(p));
		ksw(0xA3C3, b16(p + 2));
		if ((uint16_t)(kw(0xA3C5) + 1100) < kw(0xA3C3)) ksl(0xA3C3, (int32_t)((uint32_t)3500 << 16 | kw(0xA3C3)));
		if (kw(0xA3C5) <= 3000) {
			q3 = p;
		} else {
			ksl(0xA3C3, 0xDAC0DAC);
			q3 = p;
		}
		if (kw(0xA3CD) == b16(q3 + 12)) {
			q4 = q3;
			k2 = 0;
		} else {
			q4 = q3;
			k2 = 1;
		}
		ksb(0xA3D0, k2);
		ksw(0xA3CD, b16(q4 + 12));
	}
	if (a == 0) {
		ksw(0xA3C1, b16(p));
		ksw(0xA3BF, b16(p + 2));
	}
	if (a == 5) {
		ksw(0xA3BD, b16(p));
		ksw(0xA3BB, b16(p + 2));
	}
}

/* E1:8FC5 */
uint8_t e1_8fc5(uint8_t a, uint16_t b, uint16_t c, uint8_t d)
{
	uint8_t k;
	k = 0;
	if (d == 1) {
		k = e1_9039(1, kw(0xA3C5), kw(0xA3C3), kw(0xA3CD), kb(0xA3D0), b, c, a, km(0xA2B1));
		ksb(0xA3D0, 0);
	}
	if (d == 2) {
		k = e1_9039(2, kw(0xA3C9), kw(0xA3C7), kw(0xA3CB), kb(0xA3CF), b, c, a, km(0xA229));
		ksb(0xA3CF, 0);
	}
	return k;
}

/* E1:9039 */
uint8_t e1_9039(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint8_t e, uint16_t g, uint16_t h, uint8_t i, uint8_t *p)
{
	uint16_t n1, n2, n3, n4;
	uint8_t k;
	k = 0;
	b16s(p + 102, e1_8e7a(g, b16(p + 102)));
	if (a != 1) {
		if (kb(0xA36E) != 0) goto L1;
	} else if (kb(0xA371) != 0) goto L1;
	n1 = 0xC350;
	goto L2;
L1:;
	n1 = 0xCD78;
L2:;
	if (n1 < b16(p + 102)) {
		e1_9e28(a);
		b16s(p + 102, b16(p + 102) + 0x8AD0);
	}
	ksw(0xA398, b16(p + 102));
	e1_9edb(p, b, c, d, h, e);
	e1_931e(p);
	e1_91f4(p);
	b16s(p + 104, e1_941d(p));
	n2 = e1_94c3((uint8_t)(p[88] - p[73]), b16(p + 104) / 100);
	if (p[73] != p[72] && n2 < 1000 && n2 != 0) {
		if (n2 <= kw(0xA3D1)) {
			n3 = kw(0xA3D1);
		} else {
			n2 -= kw(0xA3D1);
			n3 = -2;
		}
		ksw(0xA3D1, n3 - n2);
	}
	n4 = e1_91b9(p[11], b16(p + 104));
	ksw(0xA3D1, kw(0xA3D1) + n4);
	if (p[94] == 0) {
		b16s(p + 10, 3500);
		b16s(p + 30, 3500);
		ksw(0xA3D1, 0);
	}
	if (kb(0xA33B) < i || (int16_t)g >> 8 < 0) {
		e1_8f76(a);
	} else if (p[94] == 1 && p[101] >= 9) k = e1_8c8e(kw(0xA3D1), b16(p + 10), b16(p + 30), a);
	p[101]++;
	if (p[101] > 9) p[101] = 9;
	return k;
}

/* E1:91B9 */
uint16_t e1_91b9(uint16_t a, uint16_t b)
{
	uint16_t n1, n2, n3, n4;
	if (a == 3500) n1 = 0;
	else n1 = a;
	if (n1 < 3500) n2 = n1;
	else n2 = 3500;
	n3 = n2 / 340;
	if (b >> 2 <= 1250) n4 = b >> 2;
	else n4 = 1250;
	return (uint32_t)mul32(n3, n4) / 100;
}

/* E1:91F4 */
void e1_91f4(uint8_t *p)
{
	uint8_t f[67];
	uint16_t n1;
	uint8_t k, k2, k3;
	b16s(f + 5, 0);
	f[4] = 8;
	k = 8;
	for (;;) {
		b16s(f + 2, b16(p + k * 2 + 42));
		if (b16(p + k * 2 + 40) != b16(f + 2)) {
			b16s(f + 2, b16(p + k * 2 + 40));
			b16s(f + 5, b16(p + k * 2 + 42) - b16(f + 2));
		}
		if (f[4] == 0) break;
		b16s(f + f[4] * 2 + 47, b16(f + 5));
		f[4]--;
		k = f[4];
	}
	b16s(f + 5, 0);
	f[4] = 1;
	k2 = 1;
	for (;;) {
		b16s(f + 2, b16(p + k2 * 2 + 40));
		if (b16(p + f[4] * 2 + 38) != b16(f + 2)) b16s(f + 5, 0);
		else b16s(f + 5, b16(f + 5) + 1);
		b16s(f + f[4] * 2 + 7, b16(f + 5));
		f[4]++;
		if (f[4] > 9) break;
		k2 = f[4];
	}
	b16s(f + 5, 0);
	f[4] = 9;
	do {
		b16s(f + 2, b16(p + f[4] * 2 + 40));
		if (b16(p + f[4] * 2 + 38) != b16(f + 2)) b16s(f + 5, 0);
		else b16s(f + 5, b16(f + 5) + 1);
		b16s(f + f[4] * 2 + 27, b16(f + 5));
		k3 = f[4];
		f[4] = k3 - 1;
	} while (k3 != 1);
	ksw(0xA3D7, b16(f + 17));
	ksw(0xA3D5, b16(f + 37));
	ksw(0xA3D3, b16(f + 57));
	ksw(0xA3D1, b16(p + 50));
	b16s(p + 99, kw(0xA3D1));
	if (kw(0xA3D7) != 0 && kw(0xA3D7) < 25 && kw(0xA3D5) != 0 && kw(0xA3D5) < 25) {
		n1 = (int16_t)kw(0xA3D7) * (int16_t)kw(0xA3D3);
		b16s(f + 2, kw(0xA3D5));
		b16s(f, udiv16(n1, (uint16_t)(kw(0xA3D7) + b16(f + 2))));
		ksw(0xA3D1, kw(0xA3D1) + b16(f));
		b16s(p + 99, kw(0xA3D1));
	}
}

/* E1:931E */
void e1_931e(uint8_t *p)
{
	uint8_t f[39];
	uint8_t k, k2, k3;
	f[2] = 0;
	f[1] = 8;
	k = 8;
	for (;;) {
		f[0] = p[k + 79];
		if (p[k + 78] != f[0]) {
			f[0] = p[k + 79];
			f[2] = f[0] - p[k + 78];
		}
		if (f[1] == 0) break;
		f[f[1] + 27] = f[2];
		f[1]--;
		k = f[1];
	}
	f[2] = 0;
	f[1] = 1;
	k2 = 1;
	for (;;) {
		f[0] = p[k2 + 78];
		if (p[f[1] + 77] != f[0]) f[2] = 0;
		else f[2]++;
		f[f[1] + 7] = f[2];
		f[1]++;
		if (f[1] > 9) break;
		k2 = f[1];
	}
	f[2] = 0;
	f[1] = 9;
	do {
		f[0] = p[f[1] + 78];
		if (p[f[1] + 77] != f[0]) f[2] = 0;
		else f[2]++;
		f[f[1] + 17] = f[2];
		k3 = f[1];
		f[1] = k3 - 1;
	} while (k3 != 1);
	b16s(f + 5, f[12]);
	b16s(f + 3, f[5] << 8 | f[22]);
	b16s(f + 37, f[3] << 8 | f[32]);
	f[2] = p[83];
	p[88] = f[2];
	if (b16(f + 5) != 0 && b16(f + 5) < 10 && b16(f + 3) != 0 && b16(f + 3) < 10) {
		b16s(f + 3, udiv16((uint16_t)((int16_t)b16(f + 5) * (int16_t)b16(f + 37)), (uint16_t)(b16(f + 5) + b16(f + 3))));
		f[2] = f[2] + f[4];
		p[88] = f[2];
	}
}

/* E1:941D */
uint16_t e1_941d(uint8_t *p)
{
	uint16_t n1, n2, n3;
	uint8_t k, k2, k3;
	n1 = 0;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p + k2 * 2 + 106, b16(p + k2 * 2 + 108));
		p[k + 126] = p[k + 127];
		k++;
		if (k >= 9) break;
		k2 = k;
	}
	b16s(p + 124, b16(p + 99));
	p[135] = p[88];
	n2 = b16(p + 124) - b16(p + 118);
	k3 = p[135] - p[132];
	if (n2 > 1500) n2 = 1500;
	if (k3 > 40 && p[101] >= 9) {
		n3 = udiv16((uint16_t)(n2 * 10), k3 >> 1) * 10;
		n1 = n3 * 3 + (n3 >> 1);
	}
	return n1;
}

/* E1:94C3 */
uint16_t e1_94c3(uint16_t a, uint16_t b)
{
	return (uint16_t)((int16_t)a * (int16_t)b) / 7;
}

/* E1:9503 */
void e1_9503(uint8_t *p, uint8_t *p2)
{
	uint8_t k, k2, k3;
	k = 0;
	k2 = 0;
	for (;;) {
		if (k2 >= 10) {
			k3 = k2;
		} else {
			b16s(p2 + k2 * 2 + 40, b16(p2 + k2 * 2 + 40) + 0x8AD0);
			b16s(p2 + k * 2 + 106, b16(p2 + k * 2 + 106) + 0x8AD0);
			k3 = k;
		}
		b16s(p + k3 * 2 + 4, b16(p + k3 * 2 + 4) + 0x8AD0);
		b16s(p + k3 * 2 + 172, b16(p + k3 * 2 + 172) + 0x8AD0);
		k++;
		if (k > 13) return;
		k2 = k;
	}
}

/* E1:9557 */
uint16_t e1_9557(uint8_t a)
{
	uint16_t n1;
	if (a == 0) n1 = kw(0xA3F2);
	else n1 = kw(0xA3F0);
	return n1;
}

/* E1:95B7 */
void e1_95b7(uint8_t a, uint8_t b, uint8_t *p, uint16_t c)
{
	uint16_t n1;
	uint8_t k, k2, k3;
	k = 13;
	while (a < k || k <= b || ((b16(p + k * 2) != 3500 || b16(p + k * 2 + 2) != 3500) && (b16(p + k * 2) < (uint16_t)(kw(0xA3B9) + c) || b16(p + k * 2 + 2) < (uint16_t)(kw(0xA3B9) + c)))) {
		if ((int16_t)c < (int16_t)b16(p + k * 2)) n1 = b16(p + k * 2) - c;
		else n1 = c - b16(p + k * 2);
		if (n1 > 550 && b16(p + k * 2) != 3500) b16s(p + k * 2, 3500);
		k3 = k;
		k = k3 - 1;
		if (k3 == 1) return;
	}
	k2 = 0;
	for (;;) {
		if (k + 2 <= k2) return;
		b16s(p + k2 * 2, 3500);
		k2++;
	}
}

/* E1:967F */
void e1_967f(uint8_t a, uint8_t b, uint8_t *p, uint16_t c)
{
	uint16_t n1;
	uint8_t k, k2, k3, k4;
	k = 0;
	k2 = 0;
	while (k2 < a || b <= k2 || ((b16(p + k2 * 2) != 3500 || b16(p + k * 2 + 2) != 3500) && (b16(p + k * 2) < (uint16_t)(kw(0xA3B9) + c) || b16(p + k * 2 + 2) < (uint16_t)(kw(0xA3B9) + c)))) {
		if ((int16_t)c < (int16_t)b16(p + k * 2)) n1 = b16(p + k * 2) - c;
		else n1 = c - b16(p + k * 2);
		if (n1 > 550 && b16(p + k * 2) != 3500) b16s(p + k * 2, 3500);
		k++;
		if (k >= 13) return;
		k2 = k;
	}
	k3 = k;
	k4 = k;
	for (;;) {
		if (k4 >= 14) return;
		b16s(p + k4 * 2, 3500);
		k3++;
		k4 = k3;
	}
}

/* E1:9740 */
void e1_9740(uint8_t *p)
{
	uint8_t k, k2;
	k = 1;
	for (;;) {
		k2 = e1_bc07(p, k, k - 1, k + 1, k + 3, 0);
		if (b16(p + k2 * 2 + 2) == 3500 && b16(p + k2 * 2 + 4) == 3500 && b16(p + k2 * 2) != 3500 && b16(p + k2 * 2 - 2) != 3500 && k2 > 2) break;
		k = k2 + 1;
		if (k > 10) return;
	}
	e4_b132(p, k2, k2 - 1, k2 - 2, k2 - 3);
}

/* E1:97C7 */
void e1_97c7(uint8_t *p)
{
	uint8_t k, k2;
	k = 13;
	for (;;) {
		k2 = e1_bc07(p, k, k + 1, k - 1, k - 3, 1);
		if (b16(p + k2 * 2 - 2) == 3500 && b16(p + k2 * 2 - 4) == 3500 && b16(p + k2 * 2) != 3500 && b16(p + k2 * 2 + 2) != 3500 && k2 < 12) break;
		k = k2 - 1;
		if (k <= 4) return;
	}
	e4_b132(p, k2, k2 + 1, k2 + 2, k2 + 3);
}

/* E1:984C */
void e1_984c(uint8_t a, uint8_t *p)
{
	uint8_t k, k2, k3, k4, k5;
	k = 0;
	k2 = 0;
	for (;;) {
		if (b16(p + k2 * 2) == 3500 && b16(p + k * 2 + 2) == 3500) {
			if (k < 11 && b16(p + k * 2 + 4) != 3500 && b16(p + k * 2 + 6) != 3500 && a != 0) break;
			if (k > 1 && b16(p + k * 2 - 2) != 3500 && b16(p + k * 2 - 4) != 3500 && a == 0) {
				k4 = k;
				k5 = k;
				for (;;) {
					if (k5 >= 14) return;
					b16s(p + k5 * 2, b16(p + k * 2 - 2));
					k4++;
					k5 = k4;
				}
			}
		}
		k++;
		if (k >= 13) return;
		k2 = k;
	}
	k3 = 0;
	for (;;) {
		if (k + 3 <= k3) return;
		b16s(p + k3 * 2, b16(p + k * 2 + 6));
		k3++;
	}
}

/* E1:9910 */
void e1_9910(uint8_t a, uint16_t b)
{
	uint16_t n1;
	if (b <= 50) {
		n1 = 0;
	} else if (a == 0) n1 = 150;
	else n1 = 300;
	ksw(0xA3DB, n1);
}

/* E1:992F */
void e1_992f(uint8_t a, uint8_t *p, uint8_t *p2)
{
	uint8_t f[4];
	uint16_t n1, n2;
	uint8_t k, k2, k3, k4, k5;
	b32s(f, 3500);
	ksw(0xA3D9, 0);
	if (a != 0) {
		k4 = 0;
		k5 = 0;
		for (;;) {
			n1 = e1_be75(p2, f, f + 2, k5);
			if (b16(p2 + k4 * 2) != 3500) ksw(0xA3D9, b16(p + k4 * 2));
			k4++;
			if (k4 >= 13) break;
			k5 = k4;
		}
		n2 = n1;
		k3 = 1;
	} else {
		k = 13;
		k2 = 13;
		for (;;) {
			n1 = e1_be75(p2, f, f + 2, k2);
			if (b16(p2 + k * 2) != 3500) ksw(0xA3D9, b16(p + k * 2));
			k--;
			if (k <= 1) break;
			k2 = k;
		}
		n2 = n1;
		k3 = 0;
	}
	e1_9910(k3, n2);
}

/* E1:9AE2 */
uint8_t e1_9ae2(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint8_t *p)
{
	uint16_t n1, n2, n3, n4, n5;
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	n1 = 0;
	k = 0;
	ksb(0xA347, 0);
	ksb(0xA348, 0);
	k2 = 0;
	k3 = 0;
	for (;;) {
		b16s(p + k3 * 2 + 60, b16(p + k3 * 2 + 62));
		b16s(p + k3 * 2 + 88, b16(p + k2 * 2 + 90));
		if (b16(p + k3 * 2 + 88) != 3500) n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
		b16s(p + k3 * 2 + 4, b16(p + k2 * 2 + 6));
		b16s(p + k3 * 2 + 116, b16(p + k2 * 2 + 118));
		b16s(p + k3 * 2 + 144, b16(p + k2 * 2 + 146));
		if (b16(p + k3 * 2 + 144) == 3500) {
			q1 = p + k3 * 2;
			n2 = b16(p + k3 * 2 + 144);
		} else {
			n1 = (n1 >> 8) << 8 | (uint8_t)(n1 + 1);
			q1 = p + k3 * 2;
			n2 = b16(p + k3 * 2 + 144);
		}
		if (n2 != 3500 && k2 < 12 && b16(q1 + 144) == b16(q1 + 120)) b16s(q1 + 144, b16(q1 + 116));
		if ((uint16_t)(b16(p + k2 * 2 + 116) + 450) < b16(p + k2 * 2 + 144)) b16s(p + k2 * 2 + 144, 3500);
		b16s(p + k2 * 2 + 172, b16(p + k2 * 2 + 174));
		e1_ab42(p, k2);
		b16s(p + k2 * 2 + 32, b16(p + k2 * 2 + 62));
		k2++;
		if (k2 >= 13) break;
		k3 = k2;
	}
	b16s(p + 30, e);
	b16s(p + 86, a);
	if (b != b16(p + 84)) {
		n3 = b;
	} else if (b == 3500) n3 = b;
	else n3 = 3500;
	b16s(p + 114, n3);
	if (e < kw(0xA345)) {
		q2 = p;
		n4 = 0;
	} else {
		q2 = p;
		n4 = e - kw(0xA345);
	}
	b16s(q2 + 198, n4);
	if ((uint16_t)(kw(0xA34E) + 2500) <= b16(q2 + 198)) {
		q4 = q2;
	} else if (b16(q2 + 198) <= kw(0xA34E)) {
		q4 = q2;
	} else {
		if (kw(0xA34E) != 0) {
			q5 = q2;
			goto L1;
		}
		q4 = q2;
	}
	if ((uint16_t)(c + 450) < d) {
		q6 = q4;
	} else {
		if (d != 0) {
			q5 = q4;
			goto L1;
		}
		q6 = q4;
	}
	b16s(q6 + 142, 0);
	q3 = q6;
	n5 = 0;
	goto L2;
L1:;
	b16s(q5 + 142, c);
	q3 = q5;
	n5 = d;
L2:;
	b16s(q3 + 170, n5);
	b16s(q3 + 58, a);
	e1_bcdd(p);
	if (n1 >> 8 == 0 && (uint8_t)n1 == 0) k = 1;
	return k;
}

/* E1:9C6D */
void e1_9c6d(uint8_t *p, uint8_t a)
{
	int16_t n1;
	uint8_t k, k2;
	e4_95fa(p);
	e4_9886(p + 60, p, 1);
	k = 2;
	k2 = 2;
	for (;;) {
		if (k2 < 10 && b16(p + k2 * 2 + 58) != 3500 && b16(p + k * 2 + 56) != 3500 && b16(p + k * 2 + 60) == 3500 && b16(p + k * 2 + 62) == 3500 && (b16(p + k * 2 + 92) != 3500 || b16(p + k * 2 + 84) != 3500)) {
			if ((int16_t)b16(p + k * 2 + 58) < (int16_t)b16(p + k * 2 + 64)) n1 = b16(p + k * 2 + 64) - b16(p + k * 2 + 58);
			else n1 = b16(p + k * 2 + 58) - b16(p + k * 2 + 64);
			if (n1 < 200 && b16(p + k * 2 + 64) != 3500 && b16(p + k * 2 + 66) != 3500) {
				b16s(p + k * 2 + 60, (b16(p + k * 2 + 58) >> 1) + (b16(p + k * 2 + 64) >> 1));
				b16s(p + k * 2 + 62, (b16(p + k * 2 + 60) >> 1) + (b16(p + k * 2 + 64) >> 1));
			}
		}
		if (b16(p + k * 2 + 88) != 3500) e4_bbaa(p, k);
		e4_a349(p + 32, k);
		e4_a349(p + 60, k);
		e4_a39d(p + 60, k);
		k++;
		if (k >= 12) break;
		k2 = k;
	}
	e4_968c(p, a);
	e4_95c2(p, a);
	e4_9886(p + 32, p, 0);
}

/* E1:9E28 */
void e1_9e28(uint8_t a)
{
	if (a == 1) {
		e1_9503(km(0xA161), km(0xA2B1));
		e1_ba58(km(0xA3AB));
		e1_ba58(km(0xA3AF));
		e1_ba58(km(0xA38C));
		e1_ba58(km(0xA38A));
		e1_ba58(km(0xA390));
		e1_ba58(km(0xA38E));
		e1_ba58(km(0xA36F));
		e1_ba58(km(0xA3E4));
		e1_ba58(km(0xA3E2));
		e1_ba58(km(0xA39C));
	}
	if (a == 2) {
		e1_9503(km(0xA099), km(0xA229));
		e1_ba58(km(0xA3A9));
		e1_ba58(km(0xA3AD));
		e1_ba58(km(0xA37C));
		e1_ba58(km(0xA37A));
		e1_ba58(km(0xA380));
		e1_ba58(km(0xA37E));
		e1_ba58(km(0xA36C));
		e1_ba58(km(0xA3E0));
		e1_ba58(km(0xA3DE));
		e1_ba58(km(0xA39A));
	}
}

/* E1:9EDB */
void e1_9edb(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t e)
{
	uint16_t n1, n2;
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p + k2 * 2, b16(p + k2 * 2 + 2));
		b16s(p + k2 * 2 + 20, b16(p + k * 2 + 22));
		p[k + 68] = p[k + 69];
		p[k + 78] = p[k + 79];
		p[k + 89] = p[k + 90];
		b16s(p + k * 2 + 40, b16(p + k * 2 + 42));
		k++;
		if (k >= 9) break;
		k2 = k;
	}
	if (a == 0 || a >= 3500) n1 = 3500;
	else n1 = a;
	b16s(p + 18, n1);
	if (b == 0 || b >= 3500) n2 = 3500;
	else n2 = b;
	b16s(p + 38, n2);
	b16s(p + 58, b16(p + 102));
	p[87] = d;
	p[77] = c;
	p[98] = e;
}

/* E1:9F81 */
uint8_t e1_9f81(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	int16_t n1, n2, n3;
	uint8_t k;
	uint8_t *q1;
	k = 0;
	if (b16(p + a * 2) <= kw(0xA3B5) && b16(p + b * 2) <= kw(0xA3B5) && b16(p + c * 2) <= kw(0xA3B5) && kw(0xA3B7) <= b16(p + a * 2) && kw(0xA3B7) <= b16(p + b * 2) && kw(0xA3B7) <= b16(p + c * 2) && b16(p + a * 2) != 3500 && b16(p + b * 2) != 3500 && b16(p + c * 2) != 3500) {
		if ((int16_t)b16(p + a * 2) < (int16_t)b16(p + b * 2)) n1 = b16(p + b * 2) - b16(p + a * 2);
		else n1 = b16(p + a * 2) - b16(p + b * 2);
		if (n1 < 450) {
			if ((int16_t)b16(p + a * 2) < (int16_t)b16(p + c * 2)) {
				q1 = p;
				n2 = b16(p + c * 2) - b16(p + a * 2);
			} else {
				q1 = p;
				n2 = b16(p + a * 2) - b16(p + c * 2);
			}
			if (n2 < 450) {
				if ((int16_t)b16(q1 + b * 2) < (int16_t)b16(q1 + c * 2)) n3 = b16(p + c * 2) - b16(p + b * 2);
				else n3 = b16(q1 + b * 2) - b16(q1 + c * 2);
				if (n3 < 450) k = 1;
			}
		}
	}
	return k;
}

/* E1:A175 */
uint8_t e1_a175(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
	int16_t n1, n2;
	uint8_t k;
	uint8_t *q1;
	k = 0;
	if (b16(p + b * 2) <= (uint16_t)(b16(p + a * 2) + 50)) {
		if ((int16_t)b16(p + a * 2) < (int16_t)b16(p + b * 2)) n1 = b16(p + b * 2) - b16(p + a * 2);
		else n1 = b16(p + a * 2) - b16(p + b * 2);
		if (n1 < 300 && b16(p + c * 2) <= (uint16_t)(b16(p + b * 2) + 50)) {
			if ((int16_t)b16(p + b * 2) < (int16_t)b16(p + c * 2)) {
				q1 = p;
				n2 = b16(p + c * 2) - b16(p + b * 2);
			} else {
				q1 = p;
				n2 = b16(p + b * 2) - b16(p + c * 2);
			}
			if (n2 < 300 && b16(q1 + a * 2) != 3500 && b16(q1 + b * 2) != 3500 && b16(q1 + c * 2) != 3500) k = 1;
		}
	}
	return k;
}

/* E1:A2AD */
uint8_t e1_a2ad(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c)
{
	int16_t n2, n3;
	uint16_t n1;
	uint8_t k;
	uint8_t *q1;
	k = 0;
	if ((int16_t)b16(p + b * 2) < (int16_t)b16(p + c * 2)) n1 = b16(p + c * 2) - b16(p + b * 2);
	else n1 = b16(p + b * 2) - b16(p + c * 2);
	n2 = n1;
	if ((int16_t)b16(p + a * 2) < (int16_t)b16(p + b * 2)) {
		q1 = p;
		n3 = b16(p + b * 2) - b16(p + a * 2);
	} else {
		q1 = p;
		n3 = b16(p + a * 2) - b16(p + b * 2);
	}
	if (n2 <= n3 && b16(q1 + b * 2) <= b16(q1 + a * 2) && b16(q1 + c * 2) <= b16(q1 + b * 2) && b16(p2 + a * 2) != b16(p2 + b * 2)) k = 1;
	return k;
}

/* E1:A3C6 */
int32_t e1_a3c6(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c)
{
	uint16_t n1, n2;
	uint32_t l;
	uint8_t k;
	if (b16(p + a * 2) <= b16(p + b * 2)) {
		l = 0;
	} else {
		l = (uint32_t)((b16(p + a * 2) - b16(p + b * 2)) * 100);
		if (c == 0) {
			n1 = b16(p2 + a * 2);
			k = b;
		} else {
			n1 = b16(p2 + b * 2);
			k = a;
		}
		n2 = b16(p2 + k * 2) - n1;
		if (n2 != 0) l = udiv32(l, n2);
	}
	return l;
}

/* E1:A464 */
void e1_a464(uint8_t *p, uint8_t a)
{
	if (b16(p + a * 2) == 0 || b16(p + a * 2) > 3500) b16s(p + a * 2, 3500);
}

/* E1:A48C */
uint8_t e1_a48c(uint8_t a, uint8_t *p)
{
	uint8_t k;
	if (a != 1) k = e1_a84f(km(0xA03B), p, 2);
	else k = e1_a84f(km(0xA069), p, 1);
	return k;
}

/* E1:A4B5 */
void e1_a4b5(uint8_t *p, uint8_t a)
{
	b16s(p + a * 2 + 26, 0);
	p[a + 6] = 0;
	b16s(p + a * 2 + 16, 0);
	p[a + 41] = 0;
	p[5]--;
}

/* E1:A4F1 */
void e1_a4f1(uint8_t *p)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p + k2 * 2 + 26, b16(p + k2 * 2 + 28));
		p[k + 6] = p[k + 7];
		b16s(p + k * 2 + 16, b16(p + k * 2 + 18));
		p[k + 41] = p[k + 42];
		p[k + 36] = p[k + 37];
		p[k] = p[k + 1];
		k++;
		if (k >= 4) return;
		k2 = k;
	}
}

/* E1:A55B */
void e1_a55b(uint8_t *p)
{
	uint8_t k, k2;
	k = 4;
	k2 = 4;
	for (;;) {
		if (b16(p + k * 2 + 16) == b16(p + k2 * 2 + 14) && b16(p + k * 2 + 16) != 0) {
			b16s(p + k * 2 + 26, 0);
			p[k + 6] = 0;
			b16s(p + k * 2 + 16, 0);
			p[k + 41] = 0;
			p[5] = k;
		}
		k--;
		if (k <= 1) return;
		k2 = k;
	}
}

/* E1:A5BE */
void e1_a5be(uint8_t *p)
{
	uint8_t k, k2, k3, k4;
	k = 4;
	for (;;) {
		if (b16(p + k * 2 + 14) == 0 && b16(p + (uint16_t)((p[k * 2 + 14] << 8 | k) * 2) + 16) != 0) {
			k2 = k;
			k3 = k;
			while (k3 < 5) {
				b16s(p + k3 * 2 + 24, b16(p + k2 * 2 + 26));
				p[k2 + 5] = p[k2 + 6];
				b16s(p + k2 * 2 + 14, b16(p + k2 * 2 + 16));
				p[k2 + 40] = p[k2 + 41];
				p[k2 + 35] = p[k2 + 36];
				p[k2 - 1] = p[k2];
				k2++;
				k3 = k2;
			}
			p[5] = k;
			k = 5;
		}
		k4 = k;
		k = k4 - 1;
		if (k4 == 1) return;
	}
}

/* E1:A67B */
uint8_t e1_a67b(uint8_t *p, uint8_t a, uint16_t b, uint16_t c, uint8_t d, uint8_t e)
{
	uint8_t k, k2;
	uint8_t *q1;
	k = p[5];
	if (d == 11 || d == 5) k2 = kb(0xA397);
	else k2 = kb(0xA396);
	p[p[5] + 6] = k2;
	p[p[5] + 11] = e;
	b16s(p + p[5] * 2 + 16, c);
	b16s(p + p[5] * 2 + 26, b);
	q1 = p + p[5];
	p[p[5] + 36] = a;
	q1[0] = d;
	p[5]++;
	if (p[5] >= 5) p[5] = 0;
	return k;
}

/* E1:A703 */
void e1_a703(void)
{
}

/* E1:A751 */
uint8_t e1_a751(uint8_t *p, uint8_t a, uint8_t b, uint16_t c, uint16_t d)
{
	uint8_t k, k2;
	k = 0;
	if (b != 1) {
		if (a == 0) {
			ksb(0xA098, 1);
			ksw(0xA3A9, kw(0xA3B1));
		} else {
			ksb(0xA098, 2);
			ksw(0xA3AD, kw(0xA3B3));
		}
		if (b16(p + p[5] * 2 + 16) == 0) {
			k2 = 2;
			k = e1_a67b(p, a, d, c, 6, kb(0xA03A));
		} else {
			k2 = 3;
		}
		ksb(0xA396, kb(0xA396) + 1);
	} else {
		if (a == 0) {
			ksb(0xA097, 1);
			ksw(0xA3AB, kw(0xA3B1));
		} else {
			ksb(0xA097, 2);
			ksw(0xA3AF, kw(0xA3B3));
		}
		if (b16(p + p[5] * 2 + 16) == 0) {
			k2 = 2;
			k = e1_a67b(p, a, d, c, 11, kb(0xA03A));
		} else {
			k2 = 3;
		}
		ksb(0xA397, kb(0xA397) + 1);
	}
	p[k + 41] = 1;
	e1_a703();
	if (b != 1) ksb(0xA393, 0);
	else ksb(0xA394, b - 1);
	return k2;
}

/* E1:A84F */
uint8_t e1_a84f(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint16_t n1, n2, n3, n4, n5;
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1;
	k = 0;
	k2 = 0;
	n1 = 0xC350;
	k3 = 0;
	if (a != 1) n2 = kw(0xA39A);
	else n2 = kw(0xA39C);
	n3 = n2;
	k4 = 0;
	k5 = 0;
	for (;;) {
		if (n3 < b16(p + k5 * 2 + 16) && p[k4 + 41] != 0) {
			k++;
			if (b16(p + k4 * 2 + 16) < n1) {
				n1 = b16(p + k4 * 2 + 16);
				k2 = k4;
			}
		}
		k4++;
		if (k4 >= 5) break;
		k5 = k4;
	}
	if (k != 0) {
		if (a != 1) ksw(0xA39A, n1);
		else ksw(0xA39C, n1);
		if (k == 1) k3 = 1;
		if (k > 1) k3 = 2;
		p2[7] = p[k2 + 11];
		b16s(p2 + 4, b16(p + k2 * 2 + 26));
		if (kw(0xA398) <= b16(p + k2 * 2 + 16)) {
			n4 = b16(p + k2 * 2 + 16);
			n5 = 0xC350;
		} else {
			n4 = b16(p + k2 * 2 + 16);
			n5 = kw(0xA398);
		}
		b16s(p2 + 2, n5 - n4);
		if (p[k2 + 36] == 0) {
			q1 = p2;
			k6 = 1;
		} else {
			q1 = p2;
			k6 = 2;
		}
		q1[1] = k6;
		q1[0] = p[k2 + 6];
		q1[6] = p[k2];
		e1_a4b5(p, k2);
		e1_a4f1(p);
		e1_a55b(p);
		e1_a5be(p);
	}
	return k3;
}

/* E1:A98A */
uint8_t e1_a98a(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t k, k2, k3;
	e1_b479(a);
	if (a != 1) k = kb(0xA393);
	else k = kb(0xA394);
	ksb(0xA395, k);
	if (kb(0xA34B) == 0) {
		if (kb(0xA395) != 1 || kw(0xA35A) == 0 || kw(0xA35A) <= kw(0xA352) || kw(0xA34E) != 0) {
			k3 = e1_b321(p2, p, 0, a);
			return k3;
		}
		if (a != 1) {
			ksb(0xA395, kb(0xA393));
			ksw(0xA37A, kw(0xA37C));
		} else {
			ksb(0xA395, kb(0xA394));
			ksw(0xA38A, kw(0xA38C));
		}
		k2 = e1_a751(p, 0, a, kw(0xA35A), kw(0xA358));
	} else {
		k2 = e1_b379(p2, p, a);
	}
	k3 = k2;
	return k3;
}

/* E1:AA32 */
void e1_aa32(uint16_t a, uint16_t b, uint8_t c, uint8_t d)
{
	if (d != 2) {
		if (c == 0) {
			ksw(0xA386, kw(0xA388));
			ksw(0xA388, a);
			ksw(0xA38A, kw(0xA38C));
			ksw(0xA38C, b);
		} else {
			ksw(0xA382, kw(0xA384));
			ksw(0xA384, a);
			ksw(0xA38E, kw(0xA390));
			ksw(0xA390, b);
		}
	} else if (c == 0) {
		ksw(0xA376, kw(0xA378));
		ksw(0xA378, a);
		ksw(0xA37A, kw(0xA37C));
		ksw(0xA37C, b);
	} else {
		ksw(0xA372, kw(0xA374));
		ksw(0xA374, a);
		ksw(0xA37E, kw(0xA380));
		ksw(0xA380, b);
	}
}

/* E1:AAB9 */
void e1_aab9(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[3];
	uint16_t n1, n2;
	f[0] = 0;                                                   /* 원본은 넣지 않은 스택 바이트를 그대로 옮긴다 */
	e1_b9a3(p2 + 116, a);
	if (a == 0) {
		n1 = b16(p2 + 186);
		if (b16(p2 + 132) != 3500) n1 = b16(p2 + 188);
		if (e4_9bca(p2 + 116, 5, 8, 100)) n1 = b16(p2 + 184);
		n2 = kw(0xA3F0);
	} else {
		n1 = b16(p2 + 184);
		if (b16(p2 + 126) != 3500) n1 = b16(p2 + 182);
		n2 = kw(0xA3F2);
	}
	b16s(f + 1, n2);
	b16s(f + 1, kw(0xA343) + b16(f + 1));
	b16s(p, n1);
	b16s(p + 2, b16(f));
	p[4] = f[2];
}

/* E1:AB42 */
void e1_ab42(uint8_t *p, uint8_t a)
{
	uint8_t k;
	if (a != 0 && b16(p + a * 2 + 116) != 3500) {
		if (b16(p + a * 2 + 116) <= b16(p + a * 2 + 114)) {
			if (b16(p + a * 2 + 114) == 3500) goto L1;
			if (kb(0xA347) == 0) k = kb(0xA347);
			else k = kb(0xA347) - 1;
		} else {
			k = kb(0xA347) + 1;
		}
		ksb(0xA347, k);
	}
L1:;
	if (b16(p + a * 2 + 144) != 3500) ksb(0xA348, kb(0xA348) + 1);
}

/* E1:ABBD */
uint8_t e1_abbd(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[8];
	int16_t n1;
	uint8_t k, k2;
	f[7] = 1;
	e1_b479(a);
	e1_aab9(f, p, 0);
	b16s(f + 5, b16(f));
	if (kw(0xA35A) < b16(f) && kw(0xA34E) == 0 && kw(0xA35E) < b16(f)) {
		k = 8;
		k2 = 8;
		for (;;) {
			if ((int16_t)kw(0xA358) < (int16_t)b16(p + k2 * 2 + 116)) n1 = b16(p + k * 2 + 116) - kw(0xA358);
			else n1 = kw(0xA358) - b16(p + k * 2 + 116);
			if (n1 > 350 && b16(p + k * 2 + 116) != 3500 && b16(p + k * 2 + 172) <= b16(f + 5)) b16s(f, b16(p + k * 2 + 170));
			k--;
			if (k <= 3) break;
			k2 = k;
		}
		if (kw(0xA35A) < b16(f) && (uint16_t)(kw(0xA35A) + 200) < b16(f)) {
			b16s(f + 3, kw(0xA358));
			if (b16(f) < (uint16_t)(kw(0xA35A) + 600)) b16s(f, (b16(f) >> 1) + (kw(0xA35A) >> 1));
			e1_aa32(b16(f + 3), b16(f), 0, a);
			f[7] = e1_a751(p2, 0, a, b16(f), b16(f + 3));
		}
	}
	return f[7];
}

/* E1:ACDE */
uint8_t e1_acde(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[6];
	f[5] = 1;
	e1_b479(a);
	e1_aab9(f, p, 1);
	if ((uint16_t)(kw(0xA35A) + 3000) < b16(f) && (uint16_t)(kw(0xA35E) + 3000) < b16(f) && kw(0xA34E) == 0) {
		e1_aa32(b16(f + 3), b16(f), 1, a);
		f[5] = e1_a751(p2, 1, a, b16(f), b16(f + 3));
	}
	return f[5];
}

/* E1:AD46 */
uint8_t e1_ad46(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c)
{
	uint8_t k;
	k = 1;
	if (kw(0xA345) <= b16(p + 198)) {
		if (b != 0) k = e1_abbd(p, p2, c);
		if (a != 0 && b == 0) k = e1_acde(p, p2, c);
	}
	return k;
}

/* E1:AD8E */
uint8_t e1_ad8e(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[8];
	int16_t n1;
	uint8_t k;
	f[5] = 1;
	e1_b479(a);
	e1_aab9(f, p, 0);
	b16s(f + 6, b16(f));
	if ((((uint16_t)(b16(f) + 3000) < kw(0xA35A) && (uint16_t)(b16(f) + 3000) < kw(0xA35E) && (uint16_t)(kw(0xA352) + 750) < b16(f)) || ((uint16_t)(b16(f) + 3000) < kw(0xA35A) && (uint16_t)(b16(f) + 3000) < kw(0xA352))) && kw(0xA35A) < b16(f)) {
		f[5] = 8;
		k = 8;
		for (;;) {
			if ((int16_t)kw(0xA358) < (int16_t)b16(p + k * 2 + 116)) n1 = b16(p + f[5] * 2 + 116) - kw(0xA358);
			else n1 = kw(0xA358) - b16(p + f[5] * 2 + 116);
			if (n1 > 350 && b16(p + f[5] * 2 + 116) != 3500 && b16(p + f[5] * 2 + 172) <= b16(f + 6)) b16s(f, b16(p + f[5] * 2 + 170));
			f[5]--;
			if (f[5] <= 3) break;
			k = f[5];
		}
		if (kw(0xA35A) < b16(f) && (uint16_t)(kw(0xA35A) + 200) < b16(f)) {
			b16s(f + 3, kw(0xA358));
			if (b16(f) < (uint16_t)(kw(0xA35A) + 600)) b16s(f, (b16(f) >> 1) + (kw(0xA35A) >> 1));
		}
		if (b16(f) <= kw(0xA35E)) {
			if (kw(0xA352) < b16(f)) {
				if (a != 1) {
					ksw(0xA376, b16(f + 3));
					ksw(0xA37A, b16(f));
				} else {
					ksw(0xA386, b16(f + 3));
					ksw(0xA38A, b16(f));
				}
			}
		} else {
			e1_aa32(b16(f + 3), b16(f), 0, a);
		}
		f[5] = e1_a751(p2, 0, a, b16(f), b16(f + 3));
	}
	return f[5];
}

/* E1:AF1D */
uint8_t e1_af1d(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[6];
	f[5] = 1;
	e1_b479(a);
	e1_aab9(f, p, 1);
	if ((uint16_t)(b16(f) + 3000) < kw(0xA35E) && kw(0xA356) < b16(f) && (kw(0xA35A) < b16(f) || (kw(0xA35A) < b16(f) && kw(0xA352) < b16(f)) || (b16(f) < kw(0xA35A) && b16(f) < kw(0xA352) && kw(0xA352) < kw(0xA35A))) && kw(0xA352) < b16(f)) {
		if (a == 1 && kw(0xA3EE) == 0) {
			ksw(0xA382, kw(0xA384));
			ksw(0xA38E, kw(0xA390));
			f[5] = e1_a751(p2, 1, a, b16(f), b16(f + 3));
		}
		if (a == 2 && kw(0xA3EC) == 0) {
			ksw(0xA372, kw(0xA374));
			ksw(0xA37E, kw(0xA380));
			f[5] = e1_a751(p2, 1, a, b16(f), b16(f + 3));
		}
	}
	return f[5];
}

/* E1:B021 */
uint8_t e1_b021(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c)
{
	uint8_t k;
	k = 1;
	if (kw(0xA345) <= b16(p + 198)) {
		if (a != 0) k = e1_af1d(p, p2, c);
		if (b != 0 && a == 0) k = e1_ad8e(p, p2, c);
	}
	return k;
}

/* E1:B069 */
uint8_t e1_b069(uint8_t *p, uint8_t a)
{
	uint8_t k;
	e1_b479(a);
	k = e1_a751(p, 1, a, kw(0xA35E), kw(0xA35C));
	if (kw(0xA35E) < kw(0xA35A)) {
		if (kw(0xA35E) < kw(0xA352)) e1_a751(p, 0, a, kw(0xA352), kw(0xA350));
		k = e1_a751(p, 0, a, kw(0xA35A), kw(0xA358));
	}
	return k;
}

/* E1:B0DD */
uint8_t e1_b0dd(uint8_t *p, uint8_t a)
{
	uint16_t n1, n2, n3, n4;
	uint8_t k, k2, k3, k4, k5;
	e1_b479(a);
	if (kw(0xA356) != 0) e1_a751(p, 1, a, kw(0xA356), kw(0xA354));
	if (kw(0xA352) <= kw(0xA35E)) {
		if (kw(0xA352) <= kw(0xA356)) {
			if (kw(0xA35A) <= kw(0xA356)) {
				k5 = e1_a751(p, 1, a, kw(0xA35E), kw(0xA35C));
				return k5;
			}
			if (kw(0xA35E) < kw(0xA35A)) goto L1;
		} else {
			e1_a751(p, 0, a, kw(0xA352), kw(0xA350));
			if (kw(0xA35E) < kw(0xA35A)) goto L1;
		}
		e1_a751(p, 0, a, kw(0xA35A), kw(0xA358));
		n3 = kw(0xA35C);
		n4 = kw(0xA35E);
		k3 = a;
		k4 = 1;
		goto L2;
L1:;
		n1 = kw(0xA35C);
		n2 = kw(0xA35E);
		k = a;
		k2 = 1;
	} else {
		e1_a751(p, 1, a, kw(0xA35E), kw(0xA35C));
		n1 = kw(0xA350);
		n2 = kw(0xA352);
		k = a;
		k2 = 0;
	}
	e1_a751(p, k2, k, n2, n1);
	n3 = kw(0xA358);
	n4 = kw(0xA35A);
	k3 = a;
	k4 = 0;
L2:;
	k5 = e1_a751(p, k4, k3, n4, n3);
	return k5;
}

/* E1:B201 */
uint8_t e1_b201(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b)
{
	uint8_t k, k2, k3;
	k = e4_ab9c(p + 116, 9, 0);
	k2 = e4_ab9c(p + 116, 9, 1);
	if (a == 0) k3 = e1_ad46(p, p2, k2, k, b);
	else k3 = e1_b021(p, p2, k2, k, b);
	return k3;
}

/* E1:B25B */
uint8_t e1_b25b(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c)
{
	uint16_t n1, n2, n3;
	uint8_t k, k2;
	k = 1;
	if (c != 1) {
		if (b == 0) {
			n1 = kw(0xA364);
			n2 = kw(0xA360);
		} else {
			n1 = kw(0xA3EC);
			n2 = kw(0xA362);
		}
	} else if (b == 0) {
		n1 = kw(0xA36A);
		n2 = kw(0xA366);
	} else {
		n1 = kw(0xA3EE);
		n2 = kw(0xA368);
	}
	n3 = n2;
	if ((uint16_t)(n1 + 2500) <= b16(p + 172) || b16(p + 172) <= n1) {
		k2 = e1_b201(p, p2, a, c);
	} else {
		if (kb(0xA347) > 2 || kb(0xA348) >= 2) {
			ksb(0xA03A, 50);
			e1_a751(p2, 1, c, n1, n3);
			k = e1_a751(p2, 0, c, n1 + 1000, n3);
		}
		e1_b3ed(b, c);
		k2 = k;
	}
	return k2;
}

/* E1:B321 */
uint8_t e1_b321(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b)
{
	uint8_t k, k2, k3;
	e1_b479(b);
	if (kw(0xA34E) == 0) {
		k3 = e1_b201(p, p2, a, b);
	} else {
		if (kw(0xA34C) == 0 || kw(0xA34E) <= (uint16_t)(kw(0xA34C) + 1000)) {
			k = b;
			k2 = 1;
		} else {
			k = b;
			k2 = 0;
		}
		k3 = e1_b25b(p, p2, a, k2, k);
	}
	return k3;
}

/* E1:B379 */
uint8_t e1_b379(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t k, k2;
	e1_b479(a);
	if (kw(0xA398) < (uint16_t)(kw(0xA349) + 3000) || kw(0xA34E) != 0) {
		k2 = e1_b321(p, p2, 1, a);
	} else {
		if (a != 1) {
			ksb(0xA36E, 0);
			ksb(0xA393, 0);
		} else {
			ksb(0xA371, a - 1);
			ksb(0xA394, kb(0xA371));
		}
		if (kw(0xA35E) != kw(0xA349)) k = e1_b0dd(p2, a);
		else k = e1_b069(p2, a);
		k2 = k;
	}
	return k2;
}

/* E1:B3ED */
void e1_b3ed(uint8_t a, uint8_t b)
{
	if (a == 0) {
		if (b != 1) {
			ksw(0xA364, 0);
			ksw(0xA360, 0);
		} else {
			ksw(0xA36A, (uint8_t)(b - 1));
			ksw(0xA366, kw(0xA36A));
		}
	} else if (b != 1) {
		if (kw(0xA36C) < kw(0xA3EE)) {
			ksw(0xA380, kw(0xA3EC));
			ksw(0xA37C, kw(0xA380) + 1000);
			ksw(0xA374, kw(0xA362));
			ksw(0xA378, kw(0xA374));
		}
		ksw(0xA3EC, 0);
		ksw(0xA362, 0);
	} else {
		if (kw(0xA36F) < kw(0xA3EE)) {
			ksw(0xA390, kw(0xA3EE));
			ksw(0xA38C, kw(0xA390) + 1000);
			ksw(0xA384, kw(0xA368));
			ksw(0xA388, kw(0xA384));
		}
		ksw(0xA3EE, 0);
		ksw(0xA368, 0);
	}
}

/* E1:B479 */
void e1_b479(uint8_t a)
{
	uint16_t n1;
	if (a != 1) {
		ksw(0xA35E, kw(0xA380));
		ksw(0xA35C, kw(0xA374));
		ksw(0xA35A, kw(0xA37C));
		ksw(0xA358, kw(0xA378));
		ksw(0xA356, kw(0xA37E));
		ksw(0xA354, kw(0xA372));
		ksw(0xA352, kw(0xA37A));
		ksw(0xA350, kw(0xA376));
		ksw(0xA34E, kw(0xA3EC));
		ksw(0xA34C, kw(0xA364));
		ksb(0xA34B, kb(0xA36E));
		n1 = kw(0xA36C);
	} else {
		ksw(0xA35E, kw(0xA390));
		ksw(0xA35C, kw(0xA384));
		ksw(0xA35A, kw(0xA38C));
		ksw(0xA358, kw(0xA388));
		ksw(0xA356, kw(0xA38E));
		ksw(0xA354, kw(0xA382));
		ksw(0xA352, kw(0xA38A));
		ksw(0xA350, kw(0xA386));
		ksw(0xA34E, kw(0xA3EE));
		ksw(0xA34C, kw(0xA36A));
		ksb(0xA34B, kb(0xA371));
		n1 = kw(0xA36F);
	}
	ksw(0xA349, n1);
}

/* E1:B53B */
void e1_b53b(uint16_t a, uint16_t b, uint8_t c)
{
	if (c != 1) {
		ksb(0xAB41, 0);
		if ((uint16_t)(kw(0xA3EC) + 1000) < a) {
			ksw(0xA364, kw(0xA3EC));
			ksw(0xA360, kw(0xA362));
			ksw(0xA3EC, a);
			ksw(0xA362, b);
		}
	} else {
		ksb(0xAB42, c - 1);
		if ((uint16_t)(kw(0xA3EE) + 1000) < a) {
			ksw(0xA36A, kw(0xA3EE));
			ksw(0xA366, kw(0xA368));
			ksw(0xA3EE, a);
			ksw(0xA368, b);
		}
	}
}

/* E1:B59C */
void e1_b59c(uint16_t a, uint16_t b)
{
	ksb(0xA394, kb(0xA395));
	if (kb(0xA394) != 1) {
		if (((uint16_t)(kw(0xA390) + 1000) < a || (uint16_t)(b + 200) < kw(0xA384)) && kw(0xA38C) < a && (uint16_t)(kw(0xA3EE) + 1000) < a) {
			if (kb(0xA371) == 0) {
				ksw(0xA382, kw(0xA384));
				ksw(0xA384, b);
				ksw(0xA38E, kw(0xA390));
				ksw(0xA390, a);
				ksw(0xA36F, a);
				ksb(0xA371, 1);
			} else if (kw(0xA390) < a) {
				ksw(0xA382, kw(0xA384));
				ksw(0xA384, b);
				ksw(0xA38E, kw(0xA390));
				ksw(0xA390, a);
			}
		}
	} else if (kw(0xA38C) < a) {
		ksw(0xA386, kw(0xA388));
		ksw(0xA388, b);
		ksw(0xA38A, kw(0xA38C));
		ksw(0xA38C, a);
	}
	ksw(0xA3B1, kw(0xA3AB));
	ksw(0xA3B3, kw(0xA3AF));
	ksb(0xA39E, kb(0xAB44));
}

/* E1:B678 */
void e1_b678(uint16_t a, uint16_t b)
{
	ksb(0xA393, kb(0xA395));
	if (kb(0xA393) != 1) {
		if (((uint16_t)(kw(0xA380) + 1000) < a || (uint16_t)(b + 200) < kw(0xA374)) && kw(0xA37C) < a && (uint16_t)(kw(0xA3EC) + 1000) < a) {
			if (kb(0xA36E) == 0) {
				ksw(0xA372, kw(0xA374));
				ksw(0xA374, b);
				ksw(0xA37E, kw(0xA380));
				ksw(0xA380, a);
				ksw(0xA36C, a);
				ksb(0xA36E, 1);
			} else if (kw(0xA380) < a) {
				ksw(0xA372, kw(0xA374));
				ksw(0xA374, b);
				ksw(0xA37E, kw(0xA380));
				ksw(0xA380, a);
			}
		}
	} else if (kw(0xA37C) < a) {
		ksw(0xA376, kw(0xA378));
		ksw(0xA378, b);
		ksw(0xA37A, kw(0xA37C));
		ksw(0xA37C, a);
	}
	ksw(0xA3B1, kw(0xA3A9));
	ksw(0xA3B3, kw(0xA3AD));
	ksb(0xA39E, kb(0xAB43));
}

/* E1:B754 */
uint8_t e1_b754(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b, uint8_t c)
{
	uint8_t k;
	if (c != 1) {
		if (kb(0xA392) == 1) {
			if (kb(0xAB41) == 0) e1_b678(a, b);
			else e1_b53b(a, b, c);
		}
		k = e1_a98a(p, p2, c);
	} else {
		if (kb(0xA392) == 1) {
			if (kb(0xAB42) == 0) e1_b59c(a, b);
			else e1_b53b(a, b, c);
		}
		k = e1_a98a(p, p2, c);
	}
	return k;
}

/* E1:B7CE */
uint8_t e1_b7ce(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t g)
{
	uint16_t n1, n2, n3;
	uint8_t k, k2;
	k = e1_9f81(p, a, b, c);
	if (k != 0) {
		n2 = b16(p + c * 2) / 3;
		n3 = b16(p + b * 2) / 3;
		k2 = a;
	} else {
		k = e1_9f81(p, b, c, d);
		if (k == 0 && b16(p + a * 2) != 3500 && b16(p + b * 2) != 3500 && (uint16_t)(b16(p + a * 2) + 1000) < b16(p + a * 2 - 2) && (uint16_t)(b16(p + b * 2) + 1000) < b16(p + a * 2 - 4) && (uint16_t)(b16(p + a * 2) + 1000) < b16(p + b * 2 + 2) && (uint16_t)(b16(p + b * 2) + 1000) < b16(p + b * 2 + 4)) {
			n1 = (b16(p + b * 2) >> 1) + (b16(p + a * 2) >> 1);
			ksw(0xA3F0, n1);
			if (g != 1) {
				if (e == 0) goto L1;
				ksw(0xA3A3, 3500);
				ksw(0xA3E6, kw(0xA3A1));
				goto L1;
			}
			if (e == 0) goto L1;
			ksw(0xA3A5, 3500);
			ksw(0xA3E8, n1);
			goto L1;
		}
		n2 = b16(p + d * 2) / 3;
		n3 = b16(p + c * 2) / 3;
		k2 = b;
	}
	n1 = b16(p + k2 * 2) / 3 + n3 + n2;
L1:;
	if (e == 0) ksw(0xA39F, n1);
	else ksw(0xA3A1, n1);
	return k;
}

/* E1:B9A3 */
void e1_b9a3(uint8_t *p, uint8_t a)
{
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3;
	k = 0;
	if (a == 0) ksw(0xA3F0, 0);
	else ksw(0xA3F2, 0);
	k2 = 0;
	q1 = p;
	for (;;) {
		if (b16(q1 + k2 * 2) == 3500) {
			q3 = q1;
		} else {
			if (a == 0) {
				q2 = q1;
			} else if (k2 >= 9) {
				q2 = q1;
			} else if (k2 <= 4) {
				q2 = q1;
			} else if (b16(q1 + k2 * 2) == 3500) {
				q2 = q1;
			} else {
				ksw(0xA3F2, kw(0xA3F2) + b16(q1 + k2 * 2));
				k++;
				q2 = q1;
			}
			if (a != 0) {
				q3 = q2;
			} else if (k2 <= 4) {
				q3 = q2;
			} else if (k2 >= 9) {
				q3 = q2;
			} else if (b16(q2 + k2 * 2) == 3500) {
				q3 = q2;
			} else {
				ksw(0xA3F0, kw(0xA3F0) + b16(q2 + k2 * 2));
				k++;
				q3 = q2;
			}
		}
		k2++;
		if (k2 >= 14) break;
		q1 = q3;
	}
	if (k != 0) {
		if (a == 0) ksw(0xA3F0, udiv16(kw(0xA3F0), k));
		else ksw(0xA3F2, udiv16(kw(0xA3F2), k));
	}
}

/* E1:BA58 */
void e1_ba58(uint8_t *p)
{
	uint16_t n1;
	if (b16(p) > 0x7530) n1 = b16(p) + 0x8AD0;
	else n1 = 0;
	b16s(p, n1);
}

/* E1:BC07 */
uint8_t e1_bc07(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e)
{
	uint16_t n1;
	uint8_t k;
	uint8_t *q1, *q2;
	k = a;
	if (b16(p + a * 2) != 3500 && b16(p + c * 2) != 3500 && b16(p + c * 2) < b16(p + a * 2) && b16(p + d * 2) != 3500) {
		if (b16(p + b * 2) != 3500) {
			if (b16(p + c * 2) < b16(p + b * 2)) {
				b16s(p + a * 2, b16(p + c * 2));
				q1 = p + b * 2;
				goto L2;
			}
			if (b16(p + c * 2) != b16(p + b * 2)) {
				q2 = p + a * 2;
				n1 = (b16(p + c * 2) >> 1) + (b16(p + b * 2) >> 1);
				goto L1;
			}
		}
		q1 = p + a * 2;
L2:;
		q2 = q1;
		n1 = b16(p + c * 2);
L1:;
		b16s(q2, n1);
		if (e == 0) k = 0;
		else k = 13;
	}
	return k;
}

/* E1:BCDD */
void e1_bcdd(uint8_t *p)
{
	e1_a464(p + 60, 13);
	e1_a464(p + 88, 13);
	e1_a464(p + 116, 13);
	e1_a464(p + 144, 13);
	e1_a464(p + 32, 13);
}

/* E1:BD25 */
void e1_bd25(uint8_t *p, uint8_t a, uint8_t b, uint16_t c, uint8_t d)
{
	if (d == 0) {
		e1_95b7(a, b, p, c);
		e4_ae23(p);
		e1_97c7(p);
	} else {
		e1_967f(8, 13, p, c);
		e4_ae23(p);
		e1_9740(p);
	}
	e1_984c(d, p);
}

/* E1:BD72 */
void e1_bd72(uint8_t *p, uint8_t a, uint16_t b, uint16_t c)
{
	uint16_t n1, n2;
	uint8_t k;
	if (a == 0) {
		n2 = c;
		k = 0;
	} else {
		if (kb(0xA3DD) != 0) n1 = kw(0xA3D9);
		else n1 = c + b;
		n2 = n1;
		k = 1;
	}
	b16s(p, n2);
	p[2] = k;
}

/* E1:BDA5 */
uint16_t e1_bda5(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	uint16_t n1, n2;
	uint32_t l;
	uint8_t k, k2;
	n1 = 0;
	n2 = 0;
	l = 0;
	if (!e1_a2ad(p, p2, b, a, c)) {
		if (b16(p + b * 2) <= b16(p + c * 2) || b16(p2 + b * 2) == b16(p2 + c * 2)) goto L1;
		k = d;
		k2 = c;
	} else {
		k = d;
		k2 = a;
	}
	l = e1_a3c6(p, p2, b, k2, k);
	n2 = b16(p + b * 2);
L1:;
	if ((uint16_t)l != 0xFFFF && n2 != 0) n1 = (uint32_t)mul32((int32_t)l, n2) / 100;
	return n1;
}

/* E1:BE75 */
uint16_t e1_be75(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t a)
{
	uint16_t n1;
	n1 = 0;
	if (b16(p + a * 2) < b16(p3)) b16s(p3, b16(p + a * 2));
	if (b16(p + a * 2) != 3500 && b16(p2) < b16(p + a * 2)) b16s(p2, b16(p + a * 2));
	if (b16(p3) < b16(p2)) n1 = b16(p2) - b16(p3);
	return n1;
}

/* E1:BEFD */
void e1_befd(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[5];
	uint16_t n1;
	if (kb(0xA3DD) == 0) {
		if (a == 2 && b16(p2 + 58) == 3500 && b16(p2 + 56) == 3500 && b16(p2 + 54) == 3500 && b16(p2 + 44) == 3500 && b16(p2 + 42) == 3500) {
			b16s(f, b16(p2 + 20));
			f[2] = 1;
			n1 = kw(0xA3F2);
			goto L2;
		}
		if (a != 1 || kb(0xA3EB) == 0 || b16(p2 + 40) != 3500 || b16(p2 + 38) != 3500 || b16(p2 + 36) != 3500) {
			e1_85ef(f, p2 + 32, p2 + 4, p2 + 2);
			goto L1;
		}
	}
	b16s(f, b16(p2 + kb(0xAB40) * 2 + 4) + 150);
	f[2] = 1;
	n1 = kw(0xA3F0);
L2:;
	b16s(f + 3, n1);
L1:;
	b16s(p, b16(f));
	b16s(p + 2, b16(f + 2));
	p[4] = f[4];
}
