/* 조향 경로와 조향각: 원본 E7 의 함수 96개 (E7:80FC–E7:BE3B). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* E7:80FC */
void e7_80fc(uint8_t *p)
{
	b16s(p + 8, 0);
	b32s(p, 0);
	b32s(p + 4, 0);
	b32s(p + 10, 0);
}

/* E7:8110 */
void e7_8110(uint8_t *p)
{
	uint8_t k, k2;
	p[2] = 0;
	k = 0;
	k2 = 0;
	for (;;) {
		p[k2 + 97] = 0;
		b16s(p + k2 * 14 + 21, 0);
		b32s(p + k2 * 14 + 13, 0);
		b32s(p + k2 * 14 + 17, 0);
		b32s(p + k2 * 14 + 23, 0);
		k++;
		if (k >= 6) break;
		k2 = k;
	}
	b16s(p + 7, 0);
	b32s(p + 3, 0);
	b32s(p + 9, 0);
	b16s(p, 0);
	b16s(p + 107, 0);
	b32s(p + 103, 0);
}

/* E7:8161 */
void e7_8161(uint8_t *p)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p + k2 * 4, 0);
		b16s(p + k * 4 + 2, 0);
		p[k + 23] = 0;
		k++;
		if (k >= 5) break;
		k2 = k;
	}
	p[22] = 0;
	p[20] = 0;
	p[21] = 0;
	p[28] = 0;
}

/* E7:81A6 */
void e7_81a6(uint8_t *p)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p + k2 * 4, 0);
		b16s(p + k * 4 + 2, 0);
		p[k + 62] = 0;
		k++;
		if (k >= 15) break;
		k2 = k;
	}
	p[60] = 0;
	p[61] = 0;
	b16s(p + 77, 0x7FFF);
}

/* E7:81EA */
void e7_81ea(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t k;
	uint8_t *q1;
	if (p2[61] <= a) {
		b32s(p, 0);
	} else {
		k = a - p2[61] + 16;
		q1 = p2 + (p2[60] + k) % 15 * 4;
		b16s(p, b16(p2 + (p2[60] + k) % 15 * 4));
		b16s(p + 2, b16(q1 + 2));
	}
}

/* E7:8248 */
void e7_8248(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1;
	if (p[60] == 14 || p[61] == 0) k = 0;
	else k = p[60] + 1;
	p[60] = k;
	if (p[61] >= 15) {
		q1 = p;
	} else {
		p[61]++;
		q1 = p;
	}
	q1[q1[60] + 62] = 0;
	b16s(p + q1[60] * 4, 0);
	b16s(p + p[60] * 4 + 2, 0);
}

/* E7:82A6 */
void e7_82a6(uint8_t *p, uint8_t *p2)
{
	uint8_t k, k2, k3, k4;
	k = p[61];
	while (p2[0] < k) {
		k2 = e7_8370(p, k);
		k3 = e7_8370(p, k - 1);
		p[k2 + 62] = p[k3 + 62];
		b16s(p + k2 * 4, b16(p + k3 * 4));
		b16s(p + k2 * 4 + 2, b16(p + k3 * 4 + 2));
		k--;
	}
	p[60]++;
	if (p[60] >= 15) p[60] = 0;
	if (p[61] >= 15) {
		if (p2[0] != 0) p2[0]--;
		else p2[0] = 14;
	} else {
		p[61]++;
	}
	k4 = e7_8370(p, p2[0]);
	p[k4 + 62] = 0;
	b32s(p + k4 * 4, 0);
}

/* E7:8370 */
uint8_t e7_8370(uint8_t *p, uint8_t a)
{
	return (p[60] + a + 15 - p[61] + 1) % 15;
}

/* E7:83A5 */
void e7_83a5(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint8_t f[4];
	b16s(p, b16(p2));
	b16s(p + 2, b16(p2 + 2));
	b16s(f, b16(p2 + 6) + b16(p3));
	b16s(f + 2, b16(p3 + 2));
	e7_83e0(p, f);
}

/* E7:83E0 */
void e7_83e0(uint8_t *p, uint8_t *p2)
{
	int16_t n1, n2;
	uint16_t n3;
	n1 = f7_a3d1(b16(p2));
	n2 = f7_a398(b16(p2));
	n3 = (uint32_t)(b16(p2 + 2) * n2) >> 14;
	b16s(p, b16(p) + ((uint32_t)(b16(p2 + 2) * n1) >> 14));
	b16s(p + 2, b16(p + 2) + n3);
}

/* E7:843C */
uint8_t e7_843c(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a, int16_t b)
{
	int32_t l;
	uint16_t n1;
	uint32_t l2, l3;
	uint8_t k, k2;
	uint8_t *q1;
	k = 0;
	if ((int16_t)((int16_t)b16(p2 + 2) * (int16_t)kw(0xAB56)) <= (int16_t)((int16_t)b16(p3 + 2) * (int16_t)kw(0xAB56))) {
		b16s(p, b16(p2) - (int16_t)(a * b));
		q1 = p2;
	} else {
		if ((int16_t)((int16_t)((int16_t)b16(p2) - (int16_t)b16(p3)) * b) <= (int16_t)((int16_t)((int16_t)b16(p2 + 2) - (int16_t)b16(p3 + 2)) * (int16_t)kw(0xAB56))) goto L1;
		l = (int16_t)b16(p2 + 2) - (int16_t)b16(p3 + 2);
		l2 = (uint32_t)mul32(l, l);
		l3 = (uint32_t)mul32(a, a);
		if (l3 <= l2) goto L1;
		n1 = f7_a247(sub32((int32_t)l3, (int32_t)l2));
		b16s(p, b16(p2) - (int16_t)(n1 * b));
		q1 = p3;
	}
	b16s(p + 2, b16(q1 + 2));
	k = 1;
L1:;
	if (k != 0) {
		k2 = k;
	} else {
		b16s(p, k);
		b16s(p + 2, b16(p));
		k2 = p[3];
	}
	return k2;
}

/* E7:84F5 */
uint8_t e7_84f5(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint16_t a)
{
	uint8_t f[11];
	uint16_t n1;
	if (p5[17] != 2) b16s(f + 9, b16(p5 + 39));
	else b16s(f + 9, 0);
	f[6] = 0;
	p2[0] = 0;
	e7_83a5(f, p3, p4);
	b16s(f + 4, b16(p4 + 4) + b16(p3 + 6));
	if (p5[0] != 2) {
		b16s(f + 7, b16(f + 4) - 1820);
		n1 = b16(f + 4) + 1820;
	} else {
		b16s(f + 7, b16(f + 4) + 1820);
		n1 = b16(f + 4) - 1820;
	}
	b16s(f + 4, n1);
	if (b16(f + 7) <= p4[6] * 91 + 0x8000 && 0x8000 - p4[6] * 91 <= b16(f + 7) && (int16_t)((int16_t)((int16_t)b16(f + 2) - (int16_t)b16(f + 9)) * (int16_t)kw(0xAB56)) >= -1000 && (p5[42] != 1 || (int16_t)((int16_t)kw(0xAB56) * (int16_t)b16(f + 2)) <= -1500) && (p5[17] != 2 || (int16_t)((int16_t)kw(0xAB56) * (int16_t)b16(f + 2)) <= -1500)) f[6] = e7_843c(p, f, p5 + 37, a, 1);
	if ((b16(f + 4) <= p4[6] * 91 || (uint16_t)(-1 - p4[6] * 91) <= b16(f + 4)) && (int16_t)((int16_t)((int16_t)b16(f + 2) - (int16_t)b16(p5 + 53)) * (int16_t)kw(0xAB56)) >= -1000 && (p5[60] != 1 || (int16_t)((int16_t)kw(0xAB56) * (int16_t)b16(f + 2)) <= -1500) && (p5[17] != 3 || (int16_t)((int16_t)kw(0xAB56) * (int16_t)b16(f + 2)) <= -1500)) {
		f[6] = e7_843c(p, f, p5 + 51, a, -1);
		if (f[6] == 1) p2[0] = 1;
	}
	return f[6];
}

/* E7:8685 */
uint8_t e7_8685(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	uint8_t f[4];
	int16_t n1;
	uint8_t k, k2;
	uint8_t *q1;
	k = 0;
	n1 = b16(p2 + 77);
	p3[0] = 0;
	while ((int16_t)b16(p + 2) < (int16_t)(n1 - (int16_t)kw(0xA030))) {
		n1 -= kw(0xA030);
	}
	b16s(f + 2, 0x7FFF);
	while (p3[0] < p2[61] && (int16_t)(n1 - (int16_t)kw(0xA030)) <= (int16_t)b16(f + 2)) {
		e7_81ea(f, p2, p3[0]);
		p3[0]++;
	}
	if (p2[61] == 0) {
		q1 = p2;
	} else if (p3[0] != 1) {
		q1 = p2;
	} else if (p2[61] != 15) {
		q1 = p2;
	} else if ((int16_t)(n1 - (int16_t)kw(0xA030)) <= (int16_t)b16(f + 2)) {
		q1 = p2;
	} else {
		k = 1;
		q1 = p2;
	}
	if (k == 0 && p3[0] == q1[61] && n1 < (int16_t)b16(f + 2)) {
		k = 4;
		e7_8248(q1);
		if (p3[0] > 14) p3[0] = 14;
	}
	if (k == 0 && (int16_t)b16(f + 2) < (int16_t)(n1 - (int16_t)kw(0xA030))) {
		if (p3[0] <= 1) {
			p3[0] = 0;
		} else {
			e7_81ea(f, p2, p3[0] - 2);
			if ((int16_t)b16(f + 2) <= n1) {
				p3[0] = p3[0] - 2;
				k2 = 2;
				goto L1;
			}
			p3[0]--;
		}
		e7_82a6(p2, p3);
		k2 = 3;
L1:;
		k = k2;
	}
	if (k == 0) {
		if (p3[0] != p2[61]) {
			if (p3[0] <= 1) return k;
			p3[0] = p3[0] - 2;
		} else {
			if (p3[0] == 0) return k;
			p3[0]--;
		}
		k = 2;
	}
	return k;
}

/* E7:87D1 */
void e7_87d1(uint8_t *p, uint8_t a)
{
	int16_t n1, n2, n3;
	uint8_t k, k2, k3, k4;
	uint8_t *q1;
	q1 = km(0xAC0D + a * 29);
	if ((kb(0xAB58) == 0 && (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(q1 + kb(0xAC21 + a * 29) * 4 + 2)) > 10) || (kb(0xAB58) == 1 && (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(q1 + kb(0xAC22 + a * 29) * 4 + 2)) < -10) || q1[22] != 5) {
		if (q1[22] != 5) {
			k2 = q1[22];
			n1 = 0x7FFF;
			b16s(q1 + k2 * 4, b16(p));
			b16s(q1 + k2 * 4 + 2, b16(p + 2));
			q1[k2 + 23] = 0;
			q1[22]++;
		} else {
			if (kb(0xAB58) != 0) k = q1[20];
			else k = q1[21];
			k2 = k;
			n1 = b16(q1 + k2 * 4);
			b16s(q1 + k2 * 4, b16(p));
			b16s(q1 + k2 * 4 + 2, b16(p + 2));
			q1[k2 + 23] = 0;
		}
		q1[20] = 0;
		q1[21] = 0;
		n2 = 0x8000;
		n3 = 0x7FFF;
		k3 = 0;
		k4 = 0;
		while (k4 < q1[22]) {
			if (n2 < (int16_t)b16(q1 + k4 * 4 + 2)) {
				n2 = b16(q1 + k4 * 4 + 2);
				q1[20] = k4;
			}
			if ((int16_t)b16(q1 + k4 * 4 + 2) < n3) {
				n3 = b16(q1 + k4 * 4 + 2);
				q1[21] = k4;
			}
			if (k4 != k2) {
				if (n1 < (int16_t)b16(q1 + k4 * 4)) q1[k4 + 23]--;
				if ((int16_t)b16(p) < (int16_t)b16(q1 + k4 * 4)) q1[k4 + 23]++;
				if ((int16_t)b16(q1 + k4 * 4) < (int16_t)b16(p)) q1[k2 + 23]++;
				if (k3 <= q1[k4 + 23] && q1[k4 + 23] < (q1[22] + 1) / 2) {
					k3 = q1[k4 + 23];
					q1[28] = k4;
				}
			}
			k4++;
		}
		if (k3 <= q1[k2 + 23] && q1[k2 + 23] < (q1[22] + 1) / 2) q1[28] = k2;
	}
}

/* E7:89DA */
void e7_89da(uint8_t *p, uint8_t a)
{
	uint8_t f[4];
	int16_t n1;
	uint8_t *q1;
	q1 = km(0xAC29 + a * 29);
	if ((int16_t)b16(p) <= (int16_t)kw(0xAC0D + q1[0] * 4 + a * 29)) {
		n1 = kw(0xAC0D + q1[0] * 4 + a * 29) - b16(p);
	} else if ((uint16_t)(kw(0xAC0D + q1[0] * 4 + a * 29) - b16(p)) != 0x8000) n1 = b16(p) - kw(0xAC0D + q1[0] * 4 + a * 29);
	else n1 = 0x7FFF;
	if (n1 < 75) {
		f[1] = e7_8685(p, km(0xAB6F + a * 79), f);
		if (f[1] == 0) spas_bgnd(0x79CA7Au);
		if (f[1] != 1 && f[1] != 0) {
			f[0] = e7_8370(km(0xAB6F + a * 79), f[0]);
			if (kb(0xAB61 + a) != f[0] || f[1] != 2) {
				ksw(0xAB67 + a * 2, kw(0xAB6F + f[0] * 4 + a * 79) * kb(0xABAD + a * 79 + f[0]));
				ksw(0xAB63 + a * 2, kw(0xAB71 + f[0] * 4 + a * 79));
				ksw(0xAB6B + a * 2, 0);
				ksb(0xAB61 + a, f[0]);
			}
			b16s(f + 2, b16(p + 2) - kw(0xAB63 + a * 2));
			if ((int16_t)b16(p) > 0) {
				if ((int16_t)b16(p) < 0) goto L1;
			} else {
				if ((int16_t)(-0x8000 - (int16_t)b16(p)) <= (int16_t)kw(0xAB67 + a * 2)) goto L2;
				if ((int8_t)p[0] < 0) goto L1;
			}
			if ((int16_t)(0x7FFF - (int16_t)b16(p)) < (int16_t)kw(0xAB67 + a * 2)) goto L1;
L2:;
			if ((int16_t)b16(f + 2) > 0) {
				if ((int16_t)b16(f + 2) < 0) goto L1;
			} else {
				if ((int16_t)(-0x8000 - (int16_t)b16(f + 2)) <= (int16_t)kw(0xAB6B + a * 2)) goto L3;
				if ((int8_t)f[2] < 0) goto L1;
			}
			if ((int16_t)(0x7FFF - (int16_t)b16(f + 2)) < (int16_t)kw(0xAB6B + a * 2)) goto L1;
L3:;
			if (kb(0xABAD + a * 79 + f[0]) < 255) {
				ksw(0xAB67 + a * 2, kw(0xAB67 + a * 2) + b16(p));
				if (kb(0xABAD + a * 79 + f[0]) != 0) {
					ksw(0xAB6B + a * 2, kw(0xAB6B + a * 2) + b16(f + 2));
				} else {
					ksw(0xAB6B + a * 2, 0);
					ksw(0xAB63 + a * 2, b16(p + 2));
				}
				ksb(0xABAD + a * 79 + f[0], kb(0xABAD + a * 79 + f[0]) + 1);
				ksw(0xAB6F + f[0] * 4 + a * 79, sdiv16((int16_t)kw(0xAB67 + a * 2), kb(0xABAD + a * 79 + f[0])));
				ksw(0xAB71 + f[0] * 4 + a * 79, sdiv16((int16_t)kw(0xAB6B + a * 2), kb(0xABAD + a * 79 + f[0])) + kw(0xAB63 + a * 2));
				ksb(0xAB5F + a, 1);
			}
		}
	}
L1:;
	if (kb(0xABAC + a * 79) == 1 && kb(0xABAD + a * 79) < 3) ksb(0xAB5F + a, 0);
}

/* E7:8CB8 */
void e7_8cb8(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a)
{
	uint8_t f[10];
	int16_t n1;
	uint16_t n2, n3, n4;
	uint8_t *q1, *q2;
	f[1] = e7_84f5(f + 2, f, p, p2, p3, a);
	if (f[0] == 0 && f[1] == 1) b16s(f + 2, b16(f + 2) + b16(p3 + 19));
	if (f[1] == 1) {
		if ((int16_t)b16(f + 2) >= 0) {
			n2 = b16(f + 2);
		} else {
			if (b16(f + 2) == 0x8000) {
				n1 = 0x7FFF;
				goto L1;
			}
			n2 = -((int16_t)b16(f + 2));
		}
		n1 = n2;
L1:;
		if (n1 < (int16_t)kw(0x1B23)) {
			b16s(f + 4, (int16_t)b16(f + 4) * (int16_t)kw(0xAB56));
			e7_87d1(f + 2, f[0]);
			if (kb(0xAC23 + f[0] * 29) >= 3) {
				if (kb(0xABAC + f[0] * 79) == 0) {
					n3 = kb(0xAC29 + f[0] * 29) * 4;
					q1 = km(0xAC0D + f[0] * 29 + n3);
					b16s(f + 6, kw(0xAC0D + f[0] * 29 + n3));
					b16s(f + 8, b16(q1 + 2));
					e7_89da(f + 6, f[0]);
					f[1] = 0;
					for (;;) {
						if (kb(0xAC23 + f[0] * 29) <= f[1]) return;
						if (kb(0xAC29 + f[0] * 29) != f[1]) {
							n4 = f[1] * 4;
							q2 = km(0xAC0D + f[0] * 29 + n4);
							b16s(f + 6, kw(0xAC0D + f[0] * 29 + n4));
							b16s(f + 8, b16(q2 + 2));
							e7_89da(f + 6, f[0]);
						}
						f[1]++;
					}
				}
				e7_89da(f + 2, f[0]);
			}
		}
	}
}

/* E7:8DE0 */
void e7_8de0(void)
{
	uint16_t n1;
	ksw(0xAB50, 0);
	if (kb(0xAB5E) == 1) ksw(0xAB50, kw(0x1B0D) + 0xC000);
	if (kb(0xAB5D) == 1) ksw(0xAB50, kw(0xAB50) + kw(0x1B1B) + 0x4000);
	if (kb(0xAB5E) == 1 && kb(0xAB5D) == 1) {
		if (kw(0xAB50) <= 0x8000) n1 = kw(0xAB50) >> 1;
		else n1 = -1 - ((uint16_t)(-1 - kw(0xAB50)) >> 1);
		ksw(0xAB50, n1);
	}
}

/* E7:8E40 */
void e7_8e40(uint8_t a, uint8_t *p, uint16_t b)
{
	if (a != 2) {
		ksw(0x1B1B, -0x4000 - b);
		ksw(0x1B1D, f7_a3d1(kw(0x1B1B)));
		ksw(0x1B1F, f7_a398(kw(0x1B1B)));
		ksw(0x1B13, b16(p));
		ksw(0x1B15, b16(p + 2));
		ksw(0x1B17, (int16_t)kw(0x1B1D) * 4000 / 0x4000 + kw(0x1B13));
		ksw(0x1B19, (int16_t)kw(0x1B1F) * 4000 / 0x4000 + kw(0x1B15));
	} else {
		ksw(0x1B1B, b + 0xC000);
		ksw(0x1B1D, f7_a3d1(kw(0x1B1B)));
		ksw(0x1B1F, f7_a398(kw(0x1B1B)));
		ksw(0x1B17, b16(p));
		ksw(0x1B19, b16(p + 2));
		ksw(0x1B13, kw(0x1B17) - (int16_t)kw(0x1B1D) * 4000 / 0x4000);
		ksw(0x1B15, kw(0x1B19) - (int16_t)kw(0x1B1F) * 4000 / 0x4000);
	}
}

/* E7:8EF5 */
void e7_8ef5(uint8_t a, uint8_t *p, uint16_t b)
{
	if (a != 2) {
		ksw(0x1B0D, 0x4000 - b);
		ksw(0x1B0F, f7_a3d1(kw(0x1B0D)));
		ksw(0x1B11, f7_a398(kw(0x1B0D)));
		ksw(0x1B09, b16(p));
		ksw(0x1B0B, b16(p + 2));
		ksw(0x1B05, kw(0x1B09) - (int16_t)kw(0x1B0F) * 4000 / 0x4000);
		ksw(0x1B07, kw(0x1B0B) - (int16_t)kw(0x1B11) * 4000 / 0x4000);
	} else {
		ksw(0x1B0D, b + 0x4000);
		ksw(0x1B0F, f7_a3d1(kw(0x1B0D)));
		ksw(0x1B11, f7_a398(kw(0x1B0D)));
		ksw(0x1B05, b16(p));
		ksw(0x1B07, b16(p + 2));
		ksw(0x1B09, (int16_t)kw(0x1B0F) * 4000 / 0x4000 + kw(0x1B05));
		ksw(0x1B0B, (int16_t)kw(0x1B11) * 4000 / 0x4000 + kw(0x1B07));
	}
}

/* E7:8FAA */
void e7_8faa(uint8_t *p)
{
	int16_t n7, n8;
	uint16_t n1, n2, n3, n4, n5, n6;
	uint8_t k, k2, k3, k4, k5;
	k = 0;
	k2 = 0;
	for (;;) {
		ksb(0xAB5F + k2, 0);
		k++;
		if (k >= 2) break;
		k2 = k;
	}
	n1 = f4_9b3c(3);
	if (n1 != 0xFFFF && n1 <= 1000) e7_8cb8(p + 1, km(0xA008), p, n1);
	n2 = f4_9b3c(6);
	if (n2 != 0xFFFF && n2 <= 1000) e7_8cb8(p + 1, km(0xA010), p, n2);
	n3 = f4_9b3c(9);
	if (n3 != 0xFFFF && n3 <= 1000) e7_8cb8(p + 1, km(0xA018), p, n3);
	n4 = f4_9b3c(12);
	if (n4 != 0xFFFF && n4 <= 1000) e7_8cb8(p + 1, km(0xA020), p, n4);
	n5 = f4_9b3c(15);
	if (n5 != 0xFFFF) e7_8cb8(p + 1, km(0xA028), p, n5);
	n6 = f4_9b3c(0);
	if (n6 != 0xFFFF) e7_8cb8(p + 1, km(0xA000), p, n6);
	k3 = 0;
	f8_b229(p[17]);
	if (p[17] == 2 && kb(0xABAC) != 0) {
		k4 = 0;
		while (k4 < kb(0xABAC)) {
			n7 = e7_9170(kw(0xAB6F + k4 * 4) - b16(p + 19), (int16_t)kw(0xAB71 + k4 * 4) * (int16_t)kw(0xAB56), km(0x1B05));
			if (n7 < (int16_t)kw(0xA038)) k3++;
			k4++;
		}
		if (k3 >= 2) f8_b229(1);
	}
	if (p[17] == 3 && kb(0xABFB) != 0) {
		k5 = 0;
		while (k5 < kb(0xABFB)) {
			n8 = e7_9170(kw(0xABBE + k5 * 4), (int16_t)kw(0xABC0 + k5 * 4) * (int16_t)kw(0xAB56), km(0x1B13));
			if (n8 < (int16_t)kw(0xA038)) k3++;
			k5++;
		}
		if (k3 >= 2) f8_b229(1);
	}
}

/* E7:9170 */
uint16_t e7_9170(int16_t a, int16_t b, uint8_t *p)
{
	int32_t l, l2;
	uint16_t n1, n2;
	l = a - (int16_t)b16(p);
	l2 = b - (int16_t)b16(p + 2);
	n1 = f7_a525(l2, l);
	n2 = f7_a247(add32(mul32(l2, l2), mul32(l, l)));
	return n2 * (int16_t)f7_a398(n1 - b16(p + 8)) >> 14;
}

/* E7:91F2 */
void e7_91f2(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[75];
	int16_t n3, n4;
	uint16_t n1, n2, n5, n6;
	uint32_t l, l2, l3, l4, l5;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3;
	q1 = km(0xAB6F + a * 79);
	q2 = km(0xABAC + a * 79);
	b16s(p2, 0);
	f[46] = q2[0];
	f[8] = f[46];
	if (f[8] != 0) {
		do {
			e7_81ea(f + 38, q1, f[8] - 1);
			if ((int16_t)b16(f + 40) < (int16_t)((int16_t)b16(p + 2) - 300)) f[46] = f[8] - 1;
			f[8]--;
		} while (f[8] != 0);
	}
	if (q2[0] - f[46] >= 7) {
		f[70] = 0;
		f[66] = q2[0] - 1;
		f[8] = 0;
		for (;;) {
			b16s(f + 6, f[8]);
			if ((int16_t)(((int8_t)f[6] << 8 | f[66]) - f[46]) <= (int16_t)b16(f + 6)) break;
			f[47] = 0;
			e7_81ea(f + 38, q1, f[8] + f[46]);
			e7_81ea(f + 42, q1, f[8] + f[46] + 1);
			l = (uint32_t)((int16_t)((int16_t)b16(f + 42) - (int16_t)b16(f + 38)) * 1024);
			b16s(f + 50, (b16(f + 42) - b16(f + 38)) * 1024);
			b16s(f + 48, (int32_t)l >> 16);
			l2 = (uint32_t)(int16_t)b16(f + 40);
			n1 = b16(f + 48);
			b16s(f + 6, b16(f + 40));
			b16s(f + 4, (int32_t)l2 >> 16);
			l3 = (uint32_t)sub32((int16_t)b16(f + 44), b32(f + 4));
			b16s(f + 2, b16(f + 44) - b16(f + 6));
			b16s(f, (int32_t)l3 >> 16);
			b16s(f + 67, div32((int32_t)((uint32_t)n1 << 16 | b16(f + 50)), b32(f)));
			f[37] = 0;
			while (f[37] < f[8]) {
				if ((int16_t)b16(f + 67) <= (int16_t)b16(f + f[37] * 2 + 9)) f[f[37] + 52]++;
				else f[47]++;
				f[37]++;
			}
			k = f[8];
			f[f[8] + 52] = f[47];
			b16s(f + k * 2 + 9, b16(f + 67));
			f[8]++;
		}
		f[37] = 0;
		f[47] = 0;
		f[69] = (int16_t)(((int8_t)f[47] << 8 | f[66]) - f[46]) / 2;
		f[8] = 1;
		k2 = 1;
		for (;;) {
			b16s(f + 6, k2);
			if ((int16_t)(((int8_t)f[6] << 8 | f[66]) - f[46]) <= (int16_t)b16(f + 6)) break;
			if (f[f[8] + 52] == f[69]) f[37] = f[8];
			b16s(f + 6, f[69] - 1);
			if (f[f[8] + 52] == b16(f + 6)) f[47] = f[8];
			f[8]++;
			k2 = f[8];
		}
		if ((f[66] - f[46]) % 2 == 0) {
			if ((int16_t)b16(f + (uint16_t)((((uint16_t)((f[66] - f[46]) % 2) >> 8) << 8 | f[47]) * 2) + 9) >= 0) {
				n2 = b16(f + f[47] * 2 + 9);
			} else if (b16(f + f[47] * 2 + 9) != 0x8000) n2 = -((int16_t)b16(f + f[47] * 2 + 9));
			else n2 = 0x7FFF;
			b16s(f + 6, n2);
			if ((int16_t)b16(f + f[37] * 2 + 9) >= 0) {
				n3 = b16(f + f[37] * 2 + 9);
			} else if (b16(f + f[37] * 2 + 9) != 0x8000) n3 = -((int16_t)b16(f + f[37] * 2 + 9));
			else n3 = 0x7FFF;
			if ((int16_t)b16(f + 6) < n3) f[37] = f[47];
		}
		f[8] = 0;
		for (;;) {
			b16s(f + 6, f[8]);
			if ((int16_t)(((int8_t)f[6] << 8 | f[66]) - f[46]) <= (int16_t)b16(f + 6)) break;
			if ((int16_t)b16(f + f[37] * 2 + 9) <= (int16_t)b16(f + f[8] * 2 + 9)) {
				q3 = f + f[37] * 2;
				k3 = f[8];
			} else {
				if ((uint16_t)(b16(f + f[8] * 2 + 9) - b16(f + f[37] * 2 + 9)) == 0x8000) {
					n4 = 0x7FFF;
					goto L1;
				}
				q3 = f + f[8] * 2;
				k3 = f[37];
			}
			n4 = b16(f + k3 * 2 + 9) - b16(q3 + 9);
L1:;
			if (n4 < 90) {
				if ((int16_t)b16(f + f[8] * 2 + 9) >= 0) {
					b16s(f + 6, 0x7FFF - b16(f + f[8] * 2 + 9));
					if ((int16_t)b16(p2) <= (int16_t)b16(f + 6)) goto L2;
				}
				if ((int16_t)b16(f + f[8] * 2 + 9) >= 0) goto L3;
				b16s(f + 6, -0x8000 - b16(f + f[8] * 2 + 9));
				if ((int16_t)b16(p2) < (int16_t)b16(f + 6)) goto L3;
L2:;
				b16s(p2, b16(f + f[8] * 2 + 9) + b16(p2));
				f[70]++;
			}
L3:;
			f[8]++;
		}
		if (f[70] != 0) {
			b16s(p2, sdiv16((int16_t)b16(p2), f[70]));
			ksb(0xAB5D + a, 1);
		}
	}
	if (kb(0xAB5D + a) != 0) {
		e7_81ea(f + 38, q1, 0);
		l4 = (uint32_t)((int16_t)b16(p2) * (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(f + 40)) / 1024);
		b16s(f + 50, (int16_t)b16(p2) * (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(f + 40)) / 1024);
		n5 = b16(f + 50);
		b16s(f + 48, (int32_t)l4 >> 16);
		b16s(p, n5 + b16(f + 38));
		f[8] = 1;
		for (;;) {
			if (q2[0] <= f[8]) return;
			e7_81ea(f + 38, q1, f[8]);
			l5 = (uint32_t)((int16_t)b16(p2) * (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(f + 40)) / 1024);
			b16s(f + 50, (int16_t)b16(p2) * (int16_t)((int16_t)b16(p + 2) - (int16_t)b16(f + 40)) / 1024);
			n6 = b16(f + 50);
			b16s(f + 48, (int32_t)l5 >> 16);
			b16s(f + 42, n6 + b16(f + 38));
			if (a == 1 && (int16_t)b16(f + 42) < (int16_t)b16(p)) b16s(p, b16(f + 42));
			if (a == 0 && (int16_t)b16(p) < (int16_t)b16(f + 42)) b16s(p, b16(f + 42));
			f[8]++;
		}
	}
	if (kb(0xABAD + a * 79 + kb(0xABAB + a * 79)) >= 3) k4 = q2[0] - 1;
	else k4 = q2[0] - 2;
	e7_81ea(f + 71, q1, k4);
	b16s(p, b16(f + 71));
}

/* E7:9617 */
void e7_9617(uint8_t *p)
{
	uint8_t f[8];
	uint8_t k;
	if (p[17] != 2) b16s(f + 6, b16(p + 39));
	else b16s(f + 6, 0);
	if (kb(0xAB5B) == 0) {
		k = kb(0xAB5B);
		b16s(f, -((int16_t)b16(p + 19)));
		b16s(f + 2, b16(f + 6));
		ksw(0xAB52, k);
		e7_8e40(p[0], f, kw(0xAB52));
		ksw(0xABBC, (int16_t)((int16_t)b16(f + 6) * (int16_t)kw(0xAB56)) + (kw(0xA030) >> 1));
	}
	if (kb(0xAB5C) == 0) {
		b16s(f, b16(p + 51) + kw(0xAB46));
		b16s(f + 2, b16(p + 53));
		ksw(0xAB54, kw(0xAB46));
		e7_8ef5(p[0], f, 0);
		ksw(0xAC0B, (int16_t)((int16_t)b16(p + 53) * (int16_t)kw(0xAB56)) + (kw(0xA030) >> 1));
	}
	e7_8de0();
	ksw(0xAB4E, kw(0xAB54) - (int16_t)((int16_t)b16(p + 19) + (int16_t)kw(0xAB54) + (int16_t)kw(0xAB52)) / 2);
	if (kb(0xAB5B) == 0 || kb(0xAB5C) == 0) f8_ad79(km(0x1A20), p, km(0x1B13), km(0x1B05), kw(0xA032) - kw(0xAB4C) - kw(0xAB48), kw(0xAB4A), kw(0xA034), kw(0xA036));
}

/* E7:9725 */
void e7_9725(uint8_t *p)
{
	uint8_t f[8];
	int16_t n1;
	uint16_t n2, n3;
	if (p[17] != 2) b16s(f + 4, b16(p + 39));
	else b16s(f + 4, 0);
	if (kb(0xAB5F) == 1) {
		b16s(f + 2, (int16_t)b16(f + 4) * (int16_t)kw(0xAB56));
		e7_91f2(f, f + 6, 0);
		if ((int16_t)b16(f) >= 0) {
			n2 = b16(f);
		} else {
			if (b16(f) == 0x8000) {
				n1 = 0x7FFF;
				goto L1;
			}
			n2 = -((int16_t)b16(f));
		}
		n1 = n2;
L1:;
		if (n1 <= (int16_t)kw(0x1B21)) ksb(0xAB5B, 1);
		if (kb(0xAB5B) == 1) {
			ksw(0xAB52, -((int16_t)b16(f)));
			b16s(f, b16(f) - b16(p + 19));
			b16s(f + 2, b16(f + 4));
			n3 = f7_a4ad(b16(f + 6));
			b16s(f + 4, n3);
			e7_8e40(p[0], f, n3);
		}
		e7_8de0();
		ksw(0xAB4E, kw(0xAB54) - (int16_t)((int16_t)b16(p + 19) + (int16_t)kw(0xAB54) + (int16_t)kw(0xAB52)) / 2);
	}
}

/* E7:97DC */
void e7_97dc(uint8_t *p)
{
	uint8_t f[8];
	int16_t n1;
	uint16_t n2;
	if (kb(0xAB60) == 1) {
		b16s(f + 2, (int16_t)b16(p + 53) * (int16_t)kw(0xAB56));
		e7_91f2(f, f + 4, 1);
		if ((int16_t)b16(f) >= 0) {
			n2 = b16(f);
		} else {
			if (b16(f) == 0x8000) {
				n1 = 0x7FFF;
				goto L1;
			}
			n2 = -((int16_t)b16(f));
		}
		n1 = n2;
L1:;
		if (n1 <= (int16_t)kw(0x1B21)) ksb(0xAB5C, 1);
		if (kb(0xAB5C) == 1) {
			b16s(f + 2, b16(p + 53));
			b16s(f + 6, f7_a4ad(b16(f + 4)));
			ksw(0xAB54, b16(f));
			ksw(0xAB46, 0);
			e7_8ef5(p[0], f, b16(f + 6));
		}
		e7_8de0();
		ksw(0xAB4E, kw(0xAB54) - (int16_t)((int16_t)b16(p + 19) + (int16_t)kw(0xAB54) + (int16_t)kw(0xAB52)) / 2);
	}
	if (kb(0xAB60) == 1 || kb(0xAB5F) == 1) f8_ad79(km(0x1A20), p, km(0x1B13), km(0x1B05), kw(0xA032) - kw(0xAB4C) - kw(0xAB48), kw(0xAB4A), kw(0xA034), kw(0xA036));
}

/* E7:98CA */
void e7_98ca(uint8_t *p)
{
	int16_t n1, n2;
	uint16_t n3;
	if (kw(0xAB48) == 0) {
		if ((int16_t)b16(p + 1) <= (int16_t)kw(0x1A23)) {
			n1 = kw(0x1A23) - b16(p + 1);
		} else if ((uint16_t)(kw(0x1A23) - b16(p + 1)) != 0x8000) n1 = b16(p + 1) - kw(0x1A23);
		else n1 = 0x7FFF;
		if (n1 < 500) {
			if ((int16_t)b16(p + 3) <= (int16_t)kw(0x1A25)) {
				n2 = kw(0x1A25) - b16(p + 3);
			} else if ((uint16_t)(kw(0x1A25) - b16(p + 3)) != 0x8000) n2 = b16(p + 3) - kw(0x1A25);
			else n2 = 0x7FFF;
			if (n2 < 1000) {
				if (kw(0x1A27) <= b16(p + 7)) n3 = b16(p + 7) - kw(0x1A27);
				else n3 = kw(0x1A27) - b16(p + 7);
				if (n3 < 2731) {
					ksw(0xAB48, (int16_t)div32((int16_t)((int16_t)b16(p + 3) - (int16_t)kw(0x1A25)) * 0x4000, (int16_t)kw(0x1A2B)) + 200);
					if ((int16_t)kw(0xAB48) < 0) ksw(0xAB48, 0);
					f8_ad79(km(0x1A20), p, km(0x1B13), km(0x1B05), kw(0xA032) - kw(0xAB4C) - kw(0xAB48), kw(0xAB4A), kw(0xA034), kw(0xA036));
				}
			}
		}
	}
}

/* E7:99A5 */
void e7_99a5(void)
{
	uint8_t k, k2;
	ksb(0x1B25, 0);
	k = 0;
	k2 = 0;
	for (;;) {
		e7_8161(km(0xAC0D + k2 * 29));
		e7_81a6(km(0xAB6F + k * 79));
		ksb(0xAB5F + k, 0);
		ksb(0xAB5D + k, 0);
		ksb(0xAB5B + k, 0);
		ksw(0xAB67 + k * 2, 0);
		ksw(0xAB6B + k * 2, 0);
		ksw(0xAB63 + k * 2, 0);
		ksb(0xAB61 + k, 15);
		k++;
		if (k >= 2) break;
		k2 = k;
	}
	e7_80fc(km(0x1B13));
	e7_80fc(km(0x1B05));
	e7_8110(km(0x1A20));
	ksl(0xAB52, 0);
	ksl(0xAB4E, 0);
	ksw(0xAB48, 0);
	ksb(0xAB58, 0);
	ksw(0xAB46, 0);
}

/* E7:9A31 */
void e7_9a31(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x79DA36u);
	if (p) {
		q1 = km(0xA000);
		q2 = p;
		k = 58;
		for (;;) {
			q1[0] = q2[0];
			if (k == 1) {
				e7_9a7e();
				return;
			}
			q1 += 1;
			q2 += 1;
			k--;
		}
	}
	e7_9a7e();
}

/* E7:9A6B */
void e7_9a6b(uint8_t *p)
{
	ksw(0xAB4C, b16(p + 6));
	ksw(0xAB4A, b16(p + 2));
}

/* E7:9A7E */
void e7_9a7e(void)
{
	e7_99a5();
	ksw(0xAB59, -1);
}

/* E7:9A8A */
void e7_9a8a(uint8_t a, uint8_t *p, uint8_t b, uint8_t c)
{
	uint16_t n1;
	uint8_t k, k2, k3;
	if (b != 2) n1 = 1;
	else n1 = -1;
	ksw(0xAB56, n1);
	if (kw(0xAB59) != 0xFFFF && kw(0xAB59) != b16(p + 19)) e7_99a5();
	ksw(0xAB59, b16(p + 19));
	if (kb(0xAB58) == 1 && c == 0 && a != 1) e7_98ca(p);
	ksb(0xAB58, c);
	ksl(0x1B21, 0x3E804B0);
	if (p[17] == 2 || p[17] == 3) {
		ksw(0x1B23, kw(0xA038) - b16(p + 19));
		ksw(0x1B21, kw(0xA038) - b16(p + 19));
	}
	if (kb(0x1B25) != 0) {
		ksb(0x1B25, kb(0x1B25) - 1);
		if (kb(0x1B25) != 0) {
			k = kb(0x1B25);
		} else {
			e7_8faa(p);
			k = kb(0x1B25);
		}
	} else {
		ksb(0x1B25, 5);
		k = 5;
	}
	if (k != 5) {
		k2 = k;
	} else {
		e7_9617(p);
		k2 = kb(0x1B25);
	}
	if (k2 != 4) {
		k3 = k2;
	} else {
		e7_9725(p);
		k3 = kb(0x1B25);
	}
	if (k3 == 3) e7_97dc(p);
}

/* E7:9B47 */
uint16_t e7_9b47(void)
{
	return kw(0xAB52);
}

/* E7:9B4C */
uint16_t e7_9b4c(void)
{
	return kw(0xAB54);
}

/* E7:9B56 */
uint16_t e7_9b56(void)
{
	return kw(0xAB50);
}

/* E7:9B63 */
void e7_9b63(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x1A8D);
	q2 = p;
	k = 60;
	for (;;) {
		b16s(q1, b16(q2));
		if (k == 1) return;
		q1 += 2;
		q2 += 2;
		k--;
	}
}

/* E7:9B72 */
void e7_9b72(uint8_t *p)
{
	f8_ac43(p, km(0x1A8D));
}

/* E7:9B80 */
uint16_t e7_9b80(void)
{
	return 6797;
}

/* E7:9B84 */
void e7_9b84(void)
{
	f3_9d80(km(0x1A8E));
}

/* E7:9B8C */
void e7_9b8c(uint16_t a)
{
	ksw(0xAB46, a);
}

/* E7:9B91 */
uint16_t e7_9b91(void)
{
	return kw(0xAB46);
}

/* E7:9B96 */
uint16_t e7_9b96(void)
{
	return 6688;
}

/* E7:9B9A */
void e7_9b9a(void)
{
	ksb(0x1B84, 0);
	ksb(0x1BE9, 0);
	ksw(0x1BE0, 0);
	ksb(0x1BE8, 0);
	ksb(0x1B85, 0);
	ksb(0x1BC7, 0);
	ksb(0x1BDE, 0);
	ksb(0x1BC6, 0);
	ksb(0x1BDD, 0);
	ksb(0x1BDC, 0);
	ksb(0x1B43, 0);
	ksw(0x1BDA, 0);
	ksw(0x1BD6, kw(0x1BC8));
	ksw(0x1BD8, kw(0x1BCA));
	ksw(0x1B86, kw(0x1BC8));
	ksw(0x1B88, kw(0x1BCA));
	ksb(0x1084, 0);
	ksb(0x1085, 0);
	ksw(0x1082, 0);
}

/* E7:9BE3 */
uint8_t e7_9be3(void)
{
	int16_t n1, n2;
	uint8_t k, k2, k3, k4, k5, k6;
	if (kw(0x1BEE) == 0 || kw(0x1BF4) == 0) k = 0;
	else k = 1;
	k2 = k;
	if (kb(kw(0x1B2F) + 18) != 2) k3 = 0;
	else k3 = 1;
	k4 = k3;
	n1 = kw(0x1BF4) - kw(0x1BF8) - kw(0x1B82);
	n2 = (int16_t)kw(0x1BEC) / 2 + kw(0x1BF4);
	if (n1 * n1 <= add32(n2 * n2, (int16_t)kw(0x1BF0) * (int16_t)kw(0x1BF0))) k5 = 0;
	else k5 = 1;
	if (k4 == 0 || k5 == 0 || k2 == 0) k6 = 0;
	else k6 = 1;
	return k6;
}

/* E7:9C67 */
uint8_t e7_9c67(void)
{
	uint8_t k;
	k = 0;
	if (kb(0x1BC7) != 2) spas_bgnd(0x79DC72u);
	if (kb(0x1BE8) == 255 && kb(0x1C12) * 100 < (uint16_t)(kw(kw(0x1B2F) + 5) - kw(0x1B2D))) k = 1;
	return k;
}

/* E7:9C9B */
uint8_t e7_9c9b(uint8_t a, uint8_t b, uint8_t c, int16_t d, uint8_t e)
{
	int16_t n1, n2;
	uint8_t k, k2, k3;
	k = a;
	ksb(0x1B44, 0);
	switch (k) {
	case 0:
		if (b != 1) return k;
		k2 = 1;
		break;
	case 1:
		if (b == 0) {
			k = 0;
			return k;
		}
		if (kb(0x1B84) == 0 || c == 0) return k;
		k = 2;
		ksb(0x1BC7, 1);
		return k;
	case 2:
		if (c != 0) {
			if (kb(0x1B43) != 1) {
				if (kb(0x1BC6) == 7) {
					if ((int16_t)((int16_t)kw(0x1BCC) - 0x4000) < 0) n2 = 0x4000 - kw(0x1BCC);
					else n2 = kw(0x1BCC) + 0xC000;
					if (n2 <= (int16_t)kw(0x1C13)) ksb(0x1B43, 1);
				}
			} else {
				k3 = kb(0x1C15);
				if (d >= 0) n1 = d;
				else n1 = -d;
				if (n1 <= k3) k = 3;
			}
		} else {
			k = 0;
		}
		if (k != 2 || kb(0x1B43) != 0) return k;
		k2 = e7_9d4a(e);
		break;
	case 255: default:
		k2 = a;
		break;
	}
	k = k2;
	return k;
}

/* E7:9D4A */
uint8_t e7_9d4a(uint8_t a)
{
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4;
	k = 2;
	if (kb(0x1BC7) == 1) {
		if (a == 1) {
			if (e6_97c2() == 1 || (int16_t)kw(0x1BC8) < (int16_t)kw(0x1B82)) {
				e7_b66e();
				return k;
			}
			e7_b455();
			return k;
		}
		ksw(0x1082, kw(0x1BCA));
		ksb(0x1BC7, 0);
		if (e6_97c2() == 1 || (int16_t)kw(0x1BC8) < (int16_t)kw(0x1B82)) e7_b66e();
		else e7_b455();
		if (kb(0x1B45) != 0) ksb(0x1B44, 1);
		q1 = km(0x1B84);
		q2 = km(0x1B44);
		k2 = 32;
		for (;;) {
			b16s(q1, b16(q2));
			if (k2 == 1) break;
			q1 += 2;
			q2 += 2;
			k2--;
		}
		if (kb(0x1B84) != 0) {
			ksb(0x1BC7, 2);
			ksb(0x1BC6, 1);
			f4_9b1a();
			ksb(0x1BE8, 1);
			ksb(0x1B44, 0);
			return k;
		}
	} else if (kb(0x1BC7) == 2) {
		if (e7_9c67() != 1) {
			if (a != 0) {
				ksw(0x1082, kw(0x1BCA));
				ksb(0x1BC7, 0);
				e6_97f2(1);
				if (kb(0x1B44) != 1 || (kw(0x1BCC) >= 0x4000 && kw(0x1BCC) <= 0xC000) || (int16_t)kw(0x1BC8) <= (int16_t)kw(0x1B82)) {
					ksb(0x1B85, 1);
					ksw(0x1B86, kw(0x1BB6));
					ksw(0x1B88, kw(0x1BB8));
					ksw(0x1B8A, kw(0x1BBA));
					ksw(0x1B92, kw(0x1BC2));
					ksw(0x1B94, kw(0x1BBE));
					ksw(0x1B96, 0x4000);
					ksw(0x1B8C, kw(0x1BBC));
					ksw(0x1B8E, kw(0x1BBE));
					ksw(0x1B90, kw(0x1BC0));
					ksw(0x1B5E, kw(0x1B52));
					ksw(0x1B60, kw(0x1B54));
					ksw(0x1B62, kw(0x1B56));
					if (kw(0x1BC2) != kw(0x1B82)) k4 = 0;
					else k4 = 1;
					ksb(0x1B84, k4);
				} else {
					q3 = km(0x1B84);
					q4 = km(0x1B44);
					k3 = 32;
					for (;;) {
						b16s(q3, b16(q4));
						if (k3 == 1) break;
						q3 += 2;
						q4 += 2;
						k3--;
					}
					f4_9b1a();
				}
				ksb(0x1BC7, 1);
				ksb(0x1BC6, 1);
				if (kb(0x1B84) == 0) k = 255;
				ksb(0x1BE8, 255);
				ksb(0x1B44, 0);
				return k;
			}
			if (kw(0x1BCC) < 0x4000 || kw(0x1BCC) >= 0xC000 || (kb(0x1BC6) != 3 && kb(0x1BC6) != 4 && kb(0x1BC6) != 5)) {
				e6_97f2(0);
				return k;
			}
			ksb(0x1B44, 1);
			return k;
		}
	} else {
		if (kb(0x1BC7) != 3 || a != 0) return k;
		e6_9998(km(0x1B84));
	}
	k = 255;
	return k;
}

/* E7:9EE1 */
void e7_9ee1(uint8_t a)
{
	uint8_t k, k2, k3, k4, k5;
	k = a;
	if (kb(0x1BDE) == 0) {
		k = 1;
		ksb(0x1BDE, 1);
	}
	if (k != 0) k2 = 0;
	else k2 = 1;
	k3 = k2;
	if (!(kb(0x1BDE) & 1)) k4 = 0;
	else k4 = 1;
	if (k4 == k3) ksb(0x1BDE, kb(0x1BDE) + 1);
	if (kb(0x1BC6) < 8) {
		switch (kb(0x1BC6)) {
		case 0:
			goto L1;
		case 1:
			k5 = 1;
			goto L2;
		case 2: case 4: case 6:
			k5 = 3;
			goto L2;
		case 3: case 7:
			if (k != 1) {
				k5 = 2;
				goto L2;
			}
			break;
		case 5:
			if (k == 1) {
				k5 = 1;
				goto L2;
			}
			break;
		}
		k5 = 4;
L2:;
		ksb(0x1BDD, k5);
		return;
	}
L1:;
	ksb(0x1BDD, 0);
}

/* E7:9F4C */
void e7_9f4c(void)
{
	uint16_t n1;
	uint8_t k, k2;
	if (kb(0x1BC6) < 8) {
		switch (kb(0x1BC6)) {
		case 0:
			goto L1;
		case 1:
			k = 134;
			e7_9fbb(km(27 << 8 | k));
			return;
		case 2:
			k2 = 140;
			e7_a027(km(27 << 8 | k2));
			return;
		case 3:
			k = 146;
			e7_9fbb(km(27 << 8 | k));
			return;
		case 4:
			e7_a027(km(0x1BAA));
			n1 = kw(0x1BE6) + 0x8000;
			break;
		case 5:
			k = 176;
			e7_9fbb(km(27 << 8 | k));
			return;
		case 6:
			k2 = 188;
			e7_a027(km(27 << 8 | k2));
			return;
		case 7: default:
			ksw(0x1BE2, kw(0x1BC2));
			ksw(0x1BE4, kw(0x1BCA));
			n1 = 0x4000;
			break;
		}
		ksw(0x1BE6, n1);
		return;
	}
L1:;
	ksw(0x1BE2, kw(0x1BC8));
	ksw(0x1BE4, kw(0x1BCA));
	ksw(0x1BE6, kw(0x1BCC));
}

/* E7:9FBB */
void e7_9fbb(uint8_t *p)
{
	int16_t n3, n4, n5;
	uint16_t n1, n2;
	n1 = kw(0x1BC8) - b16(p);
	n2 = kw(0x1BCA) - b16(p + 2);
	n3 = f7_a3d1(b16(p + 4));
	n4 = f7_a398(b16(p + 4));
	n5 = e6_96b9(n1, n2, n3, n4) / 0x4000;
	ksw(0x1BE2, n5 * n3 / 0x4000 + b16(p));
	ksw(0x1BE4, n5 * n4 / 0x4000 + b16(p + 2));
	ksw(0x1BE6, b16(p + 4));
}

/* E7:A027 */
void e7_a027(uint8_t *p)
{
	int16_t n1, n2, n4, n5, n6, n7, n11, n12, n13;
	uint16_t n3, n8, n9, n10;
	uint8_t k;
	n1 = kw(0x1BC8) - b16(p);
	n2 = kw(0x1BCA) - b16(p + 2);
	if (n1 != 0) {
		if (n2 != 0) {
			if (n2 >= 0) n4 = n2;
			else n4 = -n2;
			n5 = n4;
			if (n1 >= 0) n6 = n1;
			else n6 = -n1;
			n7 = n6;
			if (n7 <= n5) n8 = 0x4000 - f7_a4ad(div32((int32_t)((uint32_t)(uint16_t)n7 << 16 | 0), n5) / 64);
			else n8 = f7_a4ad(div32((int32_t)((uint32_t)(uint16_t)n5 << 16 | 0), n7) / 64);
			n3 = n8;
			if (n2 >= 0) {
				if (n1 >= 0) {
					n10 = n8;
					goto L1;
				}
				if (n2 >= 0 && n1 <= 0) {
					n9 = -0x8000 - n3;
					goto L2;
				}
			}
			if (n2 > 0) {
				n13 = n8;
			} else {
				if (n1 <= 0) {
					n9 = n8 + 0x8000;
					goto L2;
				}
				n13 = n8;
			}
			n3 = -n13;
			n10 = n3;
			goto L1;
L2:;
			n3 = n9;
			n10 = n9;
L1:;
			ksw(0x1BE6, n10 + 0xC000);
			goto L3;
		}
		if (n1 > 0) goto L4;
		k = 128;
	} else {
		if (n2 == 0) goto L4;
		if (n2 <= 0) k = 192;
		else k = 64;
	}
	n3 = k << 8;
	goto L3;
L4:;
	n3 = 0;
L3:;
	n11 = f7_a398(n3);
	n12 = f7_a3d1(n3);
	ksw(0x1BE2, n12 * (int16_t)b16(p + 4) / 0x4000 + b16(p));
	ksw(0x1BE4, n11 * (int16_t)b16(p + 4) / 0x4000 + b16(p + 2));
}

/* E7:A134 */
void e7_a134(uint16_t a, uint8_t b)
{
	uint8_t f[4];
	uint8_t k;
	if (b != 1) k = 1;
	else k = 255;
	e7_a162(f, k, a);
	e7_a270(f);
}

/* E7:A162 */
void e7_a162(uint8_t *p, int8_t a, uint16_t b)
{
	uint8_t f[20];
	int16_t n1;
	uint16_t n2, n3, n4, n5;
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(f + k2 * 2, kw(0x1BFC + k2 * 2));
		b16s(f + k2 * 2 + 10, kw(0x1C06 + k2 * 2));
		k++;
		if (k >= 5) break;
		k2 = k;
	}
	n1 = f7_a1ed(b, f, f + 10, 5);
	n2 = n1 * (int16_t)kw(0x1BD0) / 0x4000 * a;
	n3 = n1 * (int16_t)kw(0x1BCE) / 0x4000 * a;
	b16s(p, kw(0x1BC8) + n2);
	b16s(p + 2, kw(0x1BCA) + n3);
	if (kb(0x1BC6) < 8) {
		switch (kb(0x1BC6)) {
		case 0:
			goto L1;
		case 1:
			ksw(0x1BD6, kw(0x1B86) - n2);
			n4 = kw(0x1B88);
			goto L2;
		case 2:
			break;
		case 3:
			if (kb(0x1BC7) != 1) {
				ksw(0x1BD6, kw(0x1BA4) - n2);
				n4 = kw(0x1BA6);
				goto L2;
			}
			break;
		case 4: case 5:
			if (kb(0x1BC7) != 2) {
				ksw(0x1BD6, kw(0x1BB6) - n2);
				n4 = kw(0x1BB8);
				goto L2;
			}
			ksw(0x1BD6, kw(0x1BB0) - n2);
			n4 = kw(0x1BB2);
			goto L2;
		case 6: case 7:
			ksw(0x1BD6, kw(0x1BC2));
			n5 = kw(0x1BBE) + n1;
			goto L3;
		}
		ksw(0x1BD6, kw(0x1B92) - n2);
		n4 = kw(0x1B94);
L2:;
		n5 = n4 - n3;
L3:;
		ksw(0x1BD8, n5);
		return;
	}
L1:;
	ksw(0x1BD6, kw(0x1BC8));
	ksw(0x1BD8, kw(0x1BCA));
}

/* E7:A270 */
void e7_a270(uint8_t *p)
{
	uint8_t f[1];
	uint16_t n1;
	ksb(0x1B26, kb(0x1BC6));
	if (kb(0x1B26) == 1) {
		e7_a3ae(kb(0x1B26), p, f);
		e7_a532(km(0x1B26), f[0]);
	}
	if (kb(0x1B26) == 2) {
		e7_a3ae(kb(0x1B26), p, f);
		e7_a532(km(0x1B26), f[0]);
	}
	if (kb(0x1B26) == 3) {
		e7_a3ae(kb(0x1B26), p, f);
		e7_a532(km(0x1B26), f[0]);
	}
	if (kb(0x1B26) == 4) {
		e7_a3ae(kb(0x1B26), p, f);
		e7_a532(km(0x1B26), f[0]);
	}
	if (kb(0x1B26) == 5) {
		e7_a3ae(kb(0x1B26), p, f);
		e7_a532(km(0x1B26), f[0]);
	}
	if (kb(0x1B26) == 6) {
		e7_a3ae(kb(0x1B26), p, f);
		e7_a532(km(0x1B26), f[0]);
	}
	if ((uint8_t)(kb(0x1B26) - 1) < 7) {
		switch ((uint8_t)(kb(0x1B26) - 1)) {
		case 0: case 2: case 4: case 6:
			goto L1;
		case 1:
			n1 = kw(0x1B90);
			break;
		case 3:
			ksw(0x1BE0, f7_a4ad(udiv32((uint32_t)((int16_t)kw(0x1BEE) * 1024), kw(0x1BAE))));
			return;
		case 5: default:
			n1 = kw(0x1BC0);
			break;
		}
		ksw(0x1BE0, -((int16_t)f7_a4ad(udiv32((uint32_t)((int16_t)kw(0x1BEE) * 1024), n1))));
		return;
	}
L1:;
	ksw(0x1BE0, 0);
}

/* E7:A3AE */
void e7_a3ae(uint8_t a, uint8_t *p, uint8_t *p2)
{
	uint16_t n1, n2, n3, n4, n5, n6, n7, n8, n9, n10, n11, n12;
	uint8_t k;
	if (kb(0x1BC7) == 1) {
		switch (a) {
		case 1:
			n1 = f7_a398(kw(0x1B8A));
			n2 = f7_a3d1(kw(0x1B8A));
			n3 = b16(p + 2) - kw(0x1B88);
			n4 = b16(p) - kw(0x1B86);
			break;
		case 2:
			n1 = f7_a398(kw(0x1B96));
			n2 = f7_a3d1(kw(0x1B96));
			n3 = b16(p + 2) - kw(0x1B94);
			n4 = b16(p) - kw(0x1B92);
			break;
		case 0: default:
			goto L1;
		}
	} else if (kb(0x1BC7) == 2) {
		switch (a) {
		case 1:
			n5 = f7_a398(kw(0x1B8A));
			n6 = f7_a3d1(kw(0x1B8A));
			if (e6_96b9(b16(p) - kw(0x1B86), b16(p + 2) - kw(0x1B88), n6, n5) <= 0) goto L2;
			goto L3;
		case 2:
			n7 = f7_a398(kw(0x1B96));
			n8 = f7_a3d1(kw(0x1B96));
			if (e6_96b9(b16(p) - kw(0x1B92), b16(p + 2) - kw(0x1B94), n8, n7) <= 0) goto L2;
			goto L3;
		case 3:
			n9 = f7_a398(kw(0x1B96));
			n10 = f7_a3d1(kw(0x1B96));
			if (e6_96b9(b16(p) - kw(0x1BA4), b16(p + 2) - kw(0x1BA6), n10, n9) > 0) goto L3;
			goto L2;
		case 4:
			n11 = f7_a398(kw(0x1BB4));
			n12 = f7_a3d1(kw(0x1BB4));
			if (e6_96b9(b16(p) - kw(0x1BB0), b16(p + 2) - kw(0x1BB2), n12, n11) <= 0) goto L2;
			goto L3;
		default:
			goto L1;
		}
	} else {
		if (a != 5) {
			if (a != 6) goto L1;
			if ((int16_t)kw(0x1BBE) <= (int16_t)b16(p + 2)) goto L2;
			goto L3;
		}
		n1 = f7_a398(kw(0x1BB4));
		n2 = f7_a3d1(kw(0x1BB4));
		n3 = b16(p + 2) - kw(0x1BB8);
		n4 = b16(p) - kw(0x1BB6);
	}
	if (e6_96b9(n4, n3, n2, n1) >> 16 < 0) goto L3;
L2:;
	k = 0;
	goto L4;
L3:;
	k = 1;
L4:;
	p2[0] = k;
	return;
L1:;
	p2[0] = 0;
}

/* E7:A532 */
void e7_a532(uint8_t *p, uint8_t a)
{
	uint8_t k;
	if (p[0] < 7) {
		switch (p[0]) {
		case 0:
			k = 1;
			goto L1;
		case 1:
			if (a != 1) return;
			k = 2;
			goto L1;
		case 2:
			if (a == 0 || (kb(0x1B85) != 1 && kb(0x1B85) != 3 && kb(0x1B85) != 4 && kb(0x1B85) != 2)) {
				if (a != 1) return;
				k = 3;
				goto L1;
			}
			break;
		case 3:
			if (kb(0x1BC7) != 2 || a == 0) return;
			k = 4;
			goto L1;
		case 4:
			if (a != 1) return;
			k = 5;
			goto L1;
		case 5:
			if (kb(0x1BC7) != 3 || a == 0) return;
			k = 6;
			goto L1;
		case 6:
			if (a != 1) return;
			break;
		}
		k = 7;
L1:;
		p[0] = k;
	}
}

/* E7:A5AE */
void e7_a5ae(uint8_t a)
{
	switch (kb(0x1BC7)) {
	case 1:
		if (kb(0x1B85) == 1 || kb(0x1B85) == 3 || kb(0x1B85) == 4 || kb(0x1B85) == 2) goto L1;
		if ((kb(0x1B44) != 1 || (int16_t)kw(0x1B82) <= (int16_t)kw(0x1BC8)) && (kb(0x1084) != 1 || (int16_t)kw(0x1BDA) > 200 || (kb(0x1B45) != 25 && kb(0x1B45) != 31))) {
			if (kb(0x1BE8) == 1) return;
			goto L1;
		}
		break;
	case 2:
		if (kb(0x1BE8) == 1) ksw(0x1B2D, kw(kw(0x1B2F) + 5));
		if (kb(0x1B44) == 1 || (int16_t)kw(0x1BDA) <= -200) goto L1;
		if (kb(0x1BE8) == 255) return;
		break;
	case 3:
		goto L1;
	case 0: default:
		if (a == 1) goto L1;
		ksb(0x1BE8, 0);
		return;
	}
	ksb(0x1BE8, 1);
	return;
L1:;
	ksb(0x1BE8, 255);
}

/* E7:A63B */
void e7_a63b(uint8_t a)
{
	int16_t n1;
	n1 = kw(0x1BF4) - kw(0x1BC4);
	if (a != 1) {
		ksl(0x1B3F, 0);
		ksl(0x1B3B, 0);
	} else {
		ksw(0x1B3F, kw(0x1BF4) + kw(0x1B82));
		ksw(0x1B41, -((int16_t)f7_a247(n1 * n1 - (int16_t)((int16_t)kw(0x1BF4) + (int16_t)kw(0x1B82)) * (int16_t)kw(0x1B3F))));
		ksw(0x1B3B, kw(0x1B82) + kw(0x1BF4) - 100);
		ksw(0x1B3D, -((int16_t)f7_a247(n1 * n1 - (int16_t)((int16_t)kw(0x1B82) + (int16_t)kw(0x1BF4) - 100) * (int16_t)kw(0x1B3B))));
	}
}

/* E7:A6BB */
uint16_t e7_a6bb(uint8_t *p, uint8_t *p2, uint16_t a)
{
	uint16_t n1, n2, n3;
	n1 = b16(p2) - b16(p);
	n2 = b16(p2 + 2) - b16(p + 2);
	n3 = f7_a398(a);
	return e6_96b9(n1, n2, f7_a3d1(a), n3) / 0x4000;
}

/* E7:A6F2 */
uint16_t e7_a6f2(int16_t a, int16_t b, int16_t c)
{
	return a * (int16_t)(c - b) / 0x10000 * 0xC910 / 8192;
}

/* E7:A72A */
void e7_a72a(void)
{
	ksw(0x1BDA, 0);
	if (kb(0x1BDF) == 2) {
		if (kb(0x1BC7) == 0 || kb(0x1BC7) == 1) {
			e7_a757();
			return;
		}
		if (kb(0x1BC7) == 2) {
			e7_a818();
			return;
		}
		if (kb(0x1BC7) != 3) {
			ksw(0x1BDA, 0);
			return;
		}
		e7_a8cc();
	}
}

/* E7:A757 */
void e7_a757(void)
{
	uint16_t n1, n2, n3, n4, n5, n6;
	uint8_t k, k2;
	uint8_t *q1;
	if (kb(0x1BC6) == 0 || kb(0x1BC6) == 1) {
		n1 = e7_a6bb(km(0x1B86), km(0x1BE2), kw(0x1B8A));
		ksw(0x1BDA, n1 + kw(0x1BDA));
		n2 = e7_a6f2(kw(0x1B90), kw(0x1B8A), kw(0x1BA2));
		ksw(0x1BDA, n2 + kw(0x1BDA));
		if (kb(0x1B85) != 11 && kb(0x1B85) != 12) return;
	} else {
		if (kb(0x1BC6) != 2) {
			if (kb(0x1B85) == 11 || kb(0x1B85) == 12) {
				n4 = kw(0x1B96);
				k = 226;
				goto L1;
			}
			n5 = e7_a6f2(kw(0x1B90), kw(0x1B96), kw(0x1BA2));
			ksw(0x1BDA, n5 + kw(0x1BDA));
			n4 = kw(0x1B96);
			q1 = km(0x1BE2);
			k2 = 146;
			goto L2;
		}
		n3 = e7_a6f2(kw(0x1B90), kw(0x1BE6), kw(0x1BA2));
		ksw(0x1BDA, n3 + kw(0x1BDA));
		if (kb(0x1B85) != 11 && kb(0x1B85) != 12) return;
	}
	n4 = kw(0x1B96);
	k = 146;
L1:;
	q1 = km(27 << 8 | k);
	k2 = 158;
L2:;
	n6 = e7_a6bb(km(27 << 8 | k2), q1, n4);
	ksw(0x1BDA, n6 + kw(0x1BDA));
}

/* E7:A818 */
void e7_a818(void)
{
	uint16_t n1, n2, n3, n4, n5, n6, n7, n8, n9;
	uint8_t k;
	uint8_t *q1;
	switch (kb(0x1BC6)) {
	case 1:
		n1 = e7_a6bb(km(0x1BE2), km(0x1B86), kw(0x1B8A));
		ksw(0x1BDA, n1 + kw(0x1BDA));
		n2 = kw(0x1B8A);
		break;
	case 2:
		n2 = kw(0x1BE6);
		break;
	case 3:
		n4 = kw(0x1BA8);
		q1 = km(0x1BA4);
		k = 226;
		goto L1;
	case 4:
		n6 = kw(0x1BA2);
		n7 = kw(0x1BE6);
		goto L2;
	default:
		n9 = e7_a6f2(kw(0x1BAE), kw(0x1BB4), kw(0x1BA2));
		ksw(0x1BDA, n9 + kw(0x1BDA));
		n8 = e7_a6bb(km(0x1BE2), km(0x1BB0), kw(0x1BB4));
		ksw(0x1BDA, n8 + kw(0x1BDA));
		return;
	}
	n3 = e7_a6f2(kw(0x1B90), kw(0x1B96), n2);
	ksw(0x1BDA, n3 + kw(0x1BDA));
	n4 = kw(0x1BA8);
	q1 = km(0x1BA4);
	k = 146;
L1:;
	n5 = e7_a6bb(km(27 << 8 | k), q1, n4);
	ksw(0x1BDA, n5 + kw(0x1BDA));
	n6 = kw(0x1BA2);
	n7 = kw(0x1BA8);
L2:;
	n8 = e7_a6f2(kw(0x1BAE), n7, n6);
	ksw(0x1BDA, n8 + kw(0x1BDA));
}

/* E7:A8CC */
void e7_a8cc(void)
{
	uint16_t n1, n2, n3, n4;
	if (kb(0x1BC6) == 5) {
		n1 = e7_a6bb(km(0x1BB0), km(0x1BE2), kw(0x1BB4));
		ksw(0x1BDA, n1 + kw(0x1BDA));
		n2 = 0x4000;
		n3 = kw(0x1BB4);
	} else {
		if (kb(0x1BC6) != 6) {
			n4 = kw(0x1BE4) - kw(0x1BBE);
			ksw(0x1BDA, n4 + kw(0x1BDA));
			return;
		}
		n2 = 0x4000;
		n3 = kw(0x1BE6);
	}
	n4 = e7_a6f2(kw(0x1BC0), n3, n2);
	ksw(0x1BDA, n4 + kw(0x1BDA));
}

/* E7:A91B */
void e7_a91b(void)
{
	int16_t n1, n2, n3, n4, n5, n6, n7, n9, n11, n12, n13, n14;
	uint16_t n8, n10;
	n1 = kw(0x1B3B) - kw(0x1B4C);
	n2 = kw(0x1B3D) - kw(0x1B4E);
	if (n1 != 0) {
		if (n1 >= 0) n4 = n1;
		else n4 = -n1;
		n5 = n4;
		if (n2 >= 0) n6 = n2;
		else n6 = -n2;
		n7 = n6;
		if (n5 <= n6) n8 = 0x4000 - f7_a4ad(div32(n5 * 1024, n7));
		else n8 = f7_a4ad(div32(n6 * 1024, n5));
		n3 = n8;
		if (n1 <= 0) {
			if (n1 >= 0) goto L1;
		} else {
			if (n2 >> 8 < 0) goto L2;
			if (n1 >> 8 >= 0) goto L1;
		}
		if (n2 <= 0) goto L1;
L2:;
		n3 = -n3;
	} else if (n2 != 0) n3 = 0x4000;
	else n3 = 0;
L1:;
	n9 = f7_a247(sub32(mul32(kw(0x1BF4) * 2, kw(0x1BF4) * 2), add32(n1 * n1, n2 * n2) / 4));
	n10 = 0x4000 - f7_a61d(div32(n9 * 0x4000, (uint16_t)(kw(0x1BF4) * 2)));
	n11 = f7_a398(n3);
	ksw(0x1B6A, (int16_t)((int16_t)kw(0x1B4C) + (int16_t)kw(0x1B3B)) / 2 - n11 * n9 / 0x4000);
	n12 = f7_a3d1(n3);
	ksw(0x1B6C, (int16_t)((int16_t)kw(0x1B4E) + (int16_t)kw(0x1B3D)) / 2 + n12 * n9 / 0x4000);
	ksw(0x1B6E, kw(0x1BF4));
	ksw(0x1B74, n3 + n10);
	ksw(0x1B35, f7_a3d1(kw(0x1B74)));
	ksw(0x1B33, f7_a398(kw(0x1B74)));
	ksw(0x1B70, (int16_t)kw(0x1B6E) * (int16_t)kw(0x1B33) / 0x4000 + kw(0x1B6A));
	ksw(0x1B72, kw(0x1B6C) - (int16_t)kw(0x1B6E) * (int16_t)kw(0x1B35) / 0x4000);
	ksw(0x1B76, kw(0x1B70));
	ksw(0x1B78, kw(0x1B72));
	ksw(0x1B7A, kw(0x1B74));
	ksw(0x1B68, n3 - n10);
	n13 = f7_a398(kw(0x1B68));
	ksw(0x1B64, n13 * (int16_t)kw(0x1B6E) / 0x4000 + kw(0x1B6A));
	n14 = f7_a3d1(kw(0x1B68));
	ksw(0x1B66, kw(0x1B6C) - n14 * (int16_t)kw(0x1B6E) / 0x4000);
	ksw(0x1B52, kw(0x1B64));
	ksw(0x1B54, kw(0x1B66));
	ksw(0x1B56, kw(0x1B68));
	ksw(0x1B7C, kw(0x1B3B));
	ksw(0x1B7E, kw(0x1B3D));
	ksw(0x1B80, kw(0x1BF4));
	if ((int16_t)kw(0x1B64) < (int16_t)kw(0x1B46)) {
		ksb(0x1B44, 1);
		ksb(0x1B45, 8);
	}
}

/* E7:AB4A */
void e7_ab4a(void)
{
	int16_t n2;
	uint16_t n1;
	uint8_t *q1;
	if (kb(0x1B45) < 32) {
		switch (kb(0x1B45)) {
		case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 14: case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24: case 26: case 27: case 28: case 29: case 30: case 31:
			break;
		case 13: case 25:
			ksw(0x1B5E, (int16_t)((int16_t)kw(0x1B6A) + (int16_t)kw(0x1B6E) + (int16_t)kw(0x1B82)) / 2);
			n1 = f7_a61d(div32((int16_t)((int16_t)kw(0x1B5E) - (int16_t)kw(0x1B6A)) * 0x4000, (int16_t)kw(0x1B6E)));
			ksw(0x1B62, n1);
			n2 = f7_a3d1(n1);
			ksw(0x1B60, kw(0x1B6C) - n2 * (int16_t)kw(0x1B6E) / 0x4000);
			return;
		case 15:
			q1 = km(0x1B76);
			goto L1;
		}
	}
	q1 = km(0x1B70);
L1:;
	ksw(0x1B5E, b16(q1));
	ksw(0x1B60, b16(q1 + 2));
	ksw(0x1B62, b16(q1 + 4));
}

/* E7:AC0A */
void e7_ac0a(uint8_t *p, uint8_t *p2, int16_t a)
{
	uint16_t n1;
	uint32_t l;
	l = (uint32_t)sub32(a, (uint32_t)(int16_t)kw(0x1BEC) >> 1);
	n1 = kw(0x1BEA) - kw(0x1BF0);
	b16s(p2, f7_a4ad(udiv32((uint32_t)(int32_t)((uint32_t)((n1 << 10) >> 16) << 16 | ((uint8_t)(n1 * 4) << 8)), l)));
	b16s(p, f7_a247(add32(mul32((int32_t)l, (int32_t)l), mul32(n1, n1))));
}

/* E7:AC77 */
void e7_ac77(void)
{
	uint8_t f[4];
	int16_t n2, n4, n5;
	uint16_t n1, n3;
	uint8_t k;
	e7_ac0a(f, f + 2, kw(0x1B6E));
	n1 = f7_a61d(div32((int16_t)((int16_t)kw(0x1BD4) - (int16_t)kw(0x1B6C)) * 0x4000, (int16_t)b16(f)));
	ksw(0x1B5C, n1 - b16(f + 2) + 0x4000);
	n2 = f7_a398(kw(0x1B5C));
	n3 = n2 * (int16_t)kw(0x1B6E) / 0x4000;
	n4 = f7_a3d1(kw(0x1B5C));
	ksw(0x1B58, kw(0x1B6A) + n3);
	ksw(0x1B5A, kw(0x1B6C) - n4 * (int16_t)kw(0x1B6E) / 0x4000);
	n5 = kw(0x1B58) + n3;
	if (n5 < (int16_t)kw(0x1B3B)) {
		if (n5 < (int16_t)((int16_t)kw(0x1BF4) + (int16_t)kw(0x1BC4) - (int16_t)kw(kw(0x1B2F) + 19))) ksb(0x1B45, 0);
	} else {
		ksb(0x1B44, 1);
	}
	if ((uint8_t)(kb(0x1B45) - 13) < 17) {
		switch ((uint8_t)(kb(0x1B45) - 13)) {
		case 0:
			k = 14;
			break;
		case 1: case 3: case 5: case 7: case 9: case 11: case 13: case 15:
			goto L1;
		case 2:
			k = 16;
			break;
		case 4:
			k = 18;
			break;
		case 6:
			k = 20;
			break;
		case 8:
			k = 22;
			break;
		case 10:
			k = 24;
			break;
		case 12:
			k = 26;
			break;
		case 14:
			k = 28;
			break;
		case 16: default:
			k = 30;
			break;
		}
		ksb(0x1B45, k);
		return;
	}
L1:;
	ksb(0x1B45, 0);
}

/* E7:AD6E */
uint16_t e7_ad6e(void)
{
	int16_t n4, n5, n7;
	int32_t l, l2;
	uint16_t n1, n2, n3, n6;
	uint8_t k;
	ksw(0x1B6A, kw(0x1B82) - kw(0x1BF4));
	n1 = f7_a247(add32(sub32(shl32(mul32(kw(0x1BF4), kw(0x1BF4)), 2), mul32((int16_t)kw(0x1B4C) - (int16_t)kw(0x1B6A), (int16_t)kw(0x1B4C) - (int16_t)kw(0x1B6A))), 0x15F90));
	ksw(0x1B6C, n1 + kw(0x1B4E));
	ksw(0x1B56, f7_a4ad(div32(0x4B000, (int16_t)((int16_t)kw(0x1BF4) * 2))));
	n2 = f7_a4ad(div32((int16_t)((int16_t)kw(0x1B4C) - (int16_t)kw(0x1B6A)) * 1024, (int16_t)((int16_t)kw(0x1B6C) - (int16_t)kw(0x1B4E))));
	ksw(0x1B56, n2 + kw(0x1B56));
	n3 = kw(0x1B6C);
	if (kw(0x1BCC) <= kw(0x1B56)) {
		ksw(0x1B52, kw(0x1BC8));
		ksw(0x1B54, kw(0x1BCA));
		ksw(0x1B56, kw(0x1BCC));
		ksw(0x1B37, kw(0x1BCE));
		ksw(0x1B39, kw(0x1BD0));
	} else {
		ksw(0x1B39, f7_a3d1(kw(0x1B56)));
		ksw(0x1B37, f7_a398(kw(0x1B56)));
		ksw(0x1B54, (int16_t)kw(0x1B39) * (int16_t)kw(0x1B50) / 0x4000 + kw(0x1B4E));
		ksw(0x1B52, kw(0x1B4C) - (int16_t)kw(0x1B37) * (int16_t)kw(0x1B50) / 0x4000);
	}
	l = kw(0x1BF4) - (int16_t)kw(0x1BC4);
	l2 = add32((int16_t)kw(0x1B4C) * (int16_t)kw(0x1B4C), (int16_t)kw(0x1B4E) * (int16_t)kw(0x1B4E));
	if (mul32(l, l) <= l2) {
		n5 = f7_a247(l2);
		n6 = f7_a61d(div32((int16_t)((int16_t)kw(0x1BF4) - (int16_t)kw(0x1BC4)) * 0x4000, n5));
		n4 = f7_a61d(div32((int16_t)kw(0x1B4C) * 0x4000, n5)) + 0x4000 - n6;
	} else {
		n4 = kw(0x1B56);
	}
	n7 = n4;
	if ((int16_t)kw(0x1BCC) < n4) {
		n7 = kw(0x1BCC);
		ksb(0x1B45, 21);
	}
	if (n7 <= (int16_t)kw(0x1B56)) {
		if (kb(0x1B45) == 21) return n3;
		k = 17;
	} else {
		ksw(0x1B56, n7);
		ksw(0x1B37, f7_a398(n7));
		ksw(0x1B39, f7_a3d1(kw(0x1B56)));
		ksw(0x1B52, kw(0x1B4C) - (int16_t)kw(0x1B37) * (int16_t)kw(0x1B50) / 0x4000);
		ksw(0x1B54, (int16_t)kw(0x1B39) * (int16_t)kw(0x1B50) / 0x4000 + kw(0x1B4E));
		if (kb(0x1B45) == 21) return n3;
		k = 19;
	}
	ksb(0x1B45, k);
	return n3;
}

/* E7:AFA3 */
void e7_afa3(void)
{
	int16_t n1;
	int32_t l, l2;
	uint16_t n2, n3;
	uint8_t k;
	ksw(0x1B46, kw(0x1BC8));
	ksw(0x1B48, kw(0x1BCA));
	ksw(0x1B4A, kw(0x1BCC));
	ksw(0x1B52, kw(0x1BC8));
	ksw(0x1B54, kw(0x1BCA));
	ksw(0x1B56, kw(0x1BCC));
	ksw(0x1B64, kw(0x1BC8));
	ksw(0x1B66, kw(0x1BCA));
	ksw(0x1B68, kw(0x1BCC));
	l = kw(0x1BF4) * 2;
	l2 = add32(mul32((int16_t)kw(0x1B3F) - (int16_t)kw(0x1B6A), (int16_t)kw(0x1B3F) - (int16_t)kw(0x1B6A)), mul32((int16_t)kw(0x1B41) - (int16_t)kw(0x1B6C) + 50, (int16_t)kw(0x1B41) - (int16_t)kw(0x1B6C) + 50));
	if (mul32(l, l) <= l2) {
		n1 = f7_a247(l2);
		n2 = f7_a61d(div32((uint16_t)(kw(0x1BF4) * 2) * 0x4000, n1));
		n3 = f7_a61d(div32((int16_t)((int16_t)kw(0x1B3F) - (int16_t)kw(0x1B6A)) * 0x4000, n1)) + 0x4000 - n2;
		ksw(0x1B74, n3);
		ksw(0x1B33, f7_a398(n3));
		ksw(0x1B35, f7_a3d1(kw(0x1B74)));
		ksw(0x1B70, (int16_t)kw(0x1B6E) * (int16_t)kw(0x1B33) / 0x4000 + kw(0x1B6A));
		ksw(0x1B72, kw(0x1B6C) - (int16_t)kw(0x1B6E) * (int16_t)kw(0x1B35) / 0x4000);
		ksw(0x1B7C, kw(0x1B3F));
		ksw(0x1B7E, kw(0x1B41) + 50);
		ksw(0x1B80, kw(0x1BF4));
		ksw(0x1B76, kw(0x1B7C) - (int16_t)kw(0x1B80) * (int16_t)kw(0x1B33) / 0x4000);
		ksw(0x1B78, (int16_t)kw(0x1B80) * (int16_t)kw(0x1B35) / 0x4000 + kw(0x1B7E));
		ksw(0x1B7A, kw(0x1B74));
		k = 25;
	} else {
		ksw(0x1B70, kw(0x1BC8));
		ksw(0x1B72, kw(0x1BCA));
		ksw(0x1B74, kw(0x1BCC));
		ksw(0x1B33, kw(0x1BCE));
		ksw(0x1B35, kw(0x1BD0));
		ksw(0x1B80, kw(0x1BF4));
		ksw(0x1B7C, kw(0x1B80) + kw(0x1B82));
		ksw(0x1B7A, kw(0x1BCC));
		ksw(0x1B76, kw(0x1B7C) - (int16_t)kw(0x1B80) * (int16_t)kw(0x1B33) / 0x4000);
		ksw(0x1B78, ((int16_t)kw(0x1B76) - (int16_t)kw(0x1B46)) * (int16_t)kw(0x1B31) / 1024 + kw(0x1B48));
		ksw(0x1B7E, kw(0x1B78) - (int16_t)kw(0x1B80) * (int16_t)kw(0x1B35) / 0x4000);
		k = 15;
	}
	ksb(0x1B45, k);
}

/* E7:B216 */
void e7_b216(void)
{
	ksw(0x1B6E, kw(0x1BF4));
	ksw(0x1B6A, kw(0x1BC8) - (int16_t)kw(0x1BCE) * (int16_t)kw(0x1B6E) / 0x4000);
	ksw(0x1B6C, (int16_t)kw(0x1BD0) * (int16_t)kw(0x1B6E) / 0x4000 + kw(0x1BCA));
}

/* E7:B24C */
void e7_b24c(void)
{
	ksw(0x1B50, kw(0x1BF4));
	ksw(0x1B4C, (int16_t)kw(0x1BCE) * (int16_t)kw(0x1B50) / 0x4000 + kw(0x1BC8));
	ksw(0x1B4E, kw(0x1BCA) - (int16_t)kw(0x1BD0) * (int16_t)kw(0x1B50) / 0x4000);
}

/* E7:B282 */
void e7_b282(uint8_t *p, uint8_t *p2)
{
	int32_t l, l2;
	b16s(p2, kw(0x1B82) - (kw(0x1B6A) + kw(0x1B6E)));
	l = (int16_t)b16(p2) * (int16_t)kw(0x1B31) / 1024;
	b16s(p2 + 2, l);
	l2 = add32((int16_t)kw(0x1B6C), l);
	if (l2 <= 0x2710) {
		b16s(p, b16(p2) + kw(0x1B6A));
		b16s(p + 2, l2);
		b16s(p + 4, kw(0x1B6E));
	} else {
		b32s(p2, 0);
		b32s(p, 0);
		b16s(p + 4, 0);
	}
}

/* E7:B2E8 */
void e7_b2e8(void)
{
	int16_t n1;
	uint16_t n2, n3;
	ksw(0x1B6E, kw(0x1BF4));
	ksw(0x1B6A, kw(0x1B52) - (int16_t)kw(0x1B37) * kw(0x1B6E) / 0x4000);
	ksw(0x1B6C, (int16_t)kw(0x1B39) * kw(0x1BF4) / 0x4000 + kw(0x1B54));
	n1 = kw(0x1B82) - (kw(0x1BF4) + kw(0x1B6A));
	if (n1 <= 0) {
		n1 = 0;
		n2 = 0;
	} else {
		n2 = (int16_t)f7_a425(kw(0x1B56)) * n1 / 1024;
	}
	n3 = n2;
	ksw(0x1B6A, kw(0x1B6A) + n1);
	ksw(0x1B6C, kw(0x1B6C) + n3);
	ksw(0x1B68, kw(0x1B56));
	ksw(0x1B64, kw(0x1B52) + n1);
	ksw(0x1B66, kw(0x1B54) + n3);
}

/* E7:B374 */
uint16_t e7_b374(void)
{
	uint16_t n1;
	n1 = e7_ad6e();
	e7_b2e8();
	return n1;
}

/* E7:B383 */
void e7_b383(void)
{
	uint8_t k, k2, k3, k4;
	e7_b24c();
	e7_a91b();
	ksw(0x1B46, kw(0x1BC8));
	ksw(0x1B48, kw(0x1BCA));
	ksw(0x1B4A, kw(0x1BCC));
	if (e6_96d6(km(0x1B7C), kw(0x1BEA) - kw(0x1BF0), kw(0x1B74), 0x4000) != 1) k = 0;
	else k = 1;
	k2 = k;
	if (e6_96d6(km(0x1B4C), kw(0x1BEA) - kw(0x1BF0), kw(0x1B56), kw(0x1B4A)) != 1) k3 = 0;
	else k3 = 1;
	if (k2 == 0 || k3 == 0 || (int16_t)kw(0x1BD4) <= (int16_t)(((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)) * (int16_t)kw(0x1B33) / 0x4000 + (int16_t)kw(0x1B72) + (int16_t)kw(0x1BEC) / 2 * (int16_t)kw(0x1B35) / 0x4000)) k4 = 0;
	else k4 = 1;
	if (k4 != 1) {
		ksw(0x1B44, 0);
	} else {
		ksb(0x1B44, 1);
		ksb(0x1B45, 31);
	}
}

/* E7:B455 */
void e7_b455(void)
{
	int16_t n1, n4, n5;
	int32_t l, l2;
	uint16_t n2, n3;
	uint8_t *q1;
	n1 = kw(0x1BF4) - kw(0x1BC4);
	e7_b24c();
	if (kb(kw(0x1B2F) + 119) != 0) {
		n3 = f7_a247(add32((int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)) * (int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)), (int16_t)((int16_t)kw(0x1BEC) / 2 + (int16_t)kw(0x1BF4)) * (int16_t)((int16_t)kw(0x1BEC) / 2 + (int16_t)kw(0x1BF4))));
		n2 = kw(0x1BD4) - n3;
	} else {
		n2 = kw(0x1B41);
	}
	n4 = n2 - kw(0x1B4E);
	if (n4 <= 0 || kw(0x1B31) == 0) {
		l = 0;
		n4 = 0;
	} else {
		l = div32(n4 * 1024, (int16_t)kw(0x1B31));
		if (l > 3000) {
			n5 = (int16_t)kw(0x1BF0) * (int16_t)kw(0x1BCE) / 0x4000 + (int16_t)kw(0x1BEC) / 2 * (int16_t)kw(0x1BD0) / 0x4000 - kw(0x1BCA);
			l = 3000;
			n4 = (int16_t)kw(0x1B31) * 3000 / 1024;
			if (n4 < n5) {
				n4 = n5;
				l = div32(n4 * 1024, (int16_t)kw(0x1B31));
			}
		}
	}
	ksw(0x1B4C, kw(0x1B4C) + (int16_t)l);
	ksw(0x1B4E, kw(0x1B4E) + n4);
	ksw(0x1B46, kw(0x1BC8));
	ksw(0x1B48, kw(0x1BCA));
	ksw(0x1B4A, kw(0x1BCC));
	ksw(0x1B46, kw(0x1B46) + (int16_t)l);
	ksw(0x1B48, kw(0x1B48) + n4);
	ksw(0x1B56, 0);
	ksw(0x1B52, kw(0x1B4C));
	ksw(0x1B54, kw(0x1B4E) + kw(0x1B50));
	ksw(0x1B64, kw(0x1B52));
	ksw(0x1B66, kw(0x1B54));
	ksw(0x1B68, kw(0x1B56));
	ksw(0x1B6E, kw(0x1B50));
	ksw(0x1B6A, kw(0x1B4C));
	ksw(0x1B6C, kw(0x1B50) * 2 + kw(0x1B4E));
	ksw(0x1B70, kw(0x1B64));
	ksw(0x1B72, kw(0x1B66));
	ksw(0x1B74, kw(0x1B68));
	ksw(0x1B80, kw(0x1B50));
	ksw(0x1B7E, kw(0x1B4E));
	l2 = n1 * n1 - (int16_t)kw(0x1B7E) * (int16_t)kw(0x1B7E);
	if (l2 <= 0) ksw(0x1B7C, 0);
	else ksw(0x1B7C, f7_a247(l2));
	if ((int16_t)((int16_t)kw(0x1B82) + (int16_t)kw(0x1B80)) < (int16_t)kw(0x1B7C) || (int16_t)kw(0x1B7E) > 0) ksw(0x1B7C, kw(0x1B82) + kw(0x1B80));
	ksw(0x1B7A, 0);
	ksw(0x1B76, kw(0x1B7C));
	ksw(0x1B78, kw(0x1B72));
	if ((int16_t)kw(0x1B70) <= (int16_t)kw(0x1B76)) q1 = km(0x1B76);
	else q1 = km(0x1B70);
	ksw(0x1B5E, b16(q1));
	ksw(0x1B60, b16(q1 + 2));
	ksw(0x1B62, b16(q1 + 4));
	ksw(0x1B58, kw(0x1B5E));
	ksw(0x1B5A, kw(0x1B60));
	ksw(0x1B5C, kw(0x1B62));
	ksb(0x1B44, 0);
	ksb(0x1B45, 32);
}

/* E7:B66E */
void e7_b66e(void)
{
	uint8_t f[64];
	int16_t n1, n2, n3;
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4;
	e7_b794();
	if (kb(kw(0x1B2F) + 119) == 1 && kb(0x1B45) != 0 && kb(0x1B45) != 13 && kb(0x1B45) != 27 && kb(0x1B45) != 15) {
		ksw(0x1B27, kw(0x1B7C));
		ksw(0x1B29, kw(0x1B7E));
		ksw(0x1B2B, kw(0x1B80));
		if (kw(0x1B5E) != kw(0x1B70) || kw(0x1B60) != kw(0x1B72) || kw(0x1B62) != kw(0x1B74)) ksw(0x1B29, kw(0x1B60) - kw(0x1B6C) + kw(0x1B60));
		k = e6_96d6(km(0x1B27), kw(0x1BEA) - kw(0x1BF0), kw(0x1B62), 0x4000);
		n1 = f7_a3d1(kw(0x1B62));
		n2 = (int16_t)kw(0x1BEC) / 2 * n1 / 0x4000;
		n3 = f7_a398(kw(0x1B62));
		if (k != 1 || (int16_t)kw(0x1BD4) <= (int16_t)((int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)) * n3 / 0x4000 + (int16_t)kw(0x1B60) + n2)) {
			ksb(0x1B44, 0);
			e7_ac77();
			if (kb(0x1B44) == 0) {
				q1 = km(0x1B44);
				q2 = f;
				k2 = 32;
				for (;;) {
					b16s(q2, b16(q1));
					if (k2 == 1) break;
					q1 += 2;
					q2 += 2;
					k2--;
				}
				e6_9998(km(0x1B44));
				e7_b383();
				ksw(0x1B5E, kw(0x1B70));
				ksw(0x1B60, kw(0x1B72));
				ksw(0x1B62, kw(0x1B74));
				ksw(0x1B58, kw(0x1B5E));
				ksw(0x1B5A, kw(0x1B60));
				ksw(0x1B5C, kw(0x1B62));
				if (kb(0x1B44) == 0) {
					q3 = km(0x1B44);
					q4 = f;
					k3 = 32;
					for (;;) {
						b16s(q3, b16(q4));
						if (k3 == 1) return;
						q3 += 2;
						q4 += 2;
						k3--;
					}
				}
			}
		}
	}
}

/* E7:B794 */
void e7_b794(void)
{
	uint8_t f[16];
	int16_t n1, n2;
	int32_t l;
	uint8_t k;
	b16s(f + 14, 1000);
	e7_b216();
	e7_b24c();
	if ((int16_t)((int16_t)kw(0x1BCC) - 0x4000) >= 0) {
		if ((int16_t)kw(0x1B82) < (int16_t)((int16_t)kw(0x1B4C) - (int16_t)kw(0x1B50))) {
			n2 = kw(0x1B82) - (kw(0x1B4C) - kw(0x1B50));
			l = n2 * (int16_t)kw(0x1B31) / 1024;
			if (l >= 3000) {
				ksw(0x1B46, kw(0x1BC8));
				ksw(0x1B48, kw(0x1BCA));
				ksw(0x1B4A, kw(0x1BCC));
				ksw(0x1B52, kw(0x1BC8));
				ksw(0x1B54, kw(0x1BCA));
				ksw(0x1B56, kw(0x1BCC));
				ksw(0x1B64, kw(0x1BC8));
				ksw(0x1B66, kw(0x1BCA));
				ksw(0x1B68, kw(0x1BCC));
				ksw(0x1B70, kw(0x1BC8));
				ksw(0x1B72, kw(0x1BCA));
				ksw(0x1B74, kw(0x1BCC));
				ksw(0x1B76, kw(0x1BC8));
				ksw(0x1B78, kw(0x1BCA));
				ksw(0x1B7A, kw(0x1BCC));
				ksw(0x1B7C, kw(0x1B4C));
				ksw(0x1B7E, kw(0x1B4E));
				ksw(0x1B80, kw(0x1B50));
				k = 27;
			} else {
				ksw(0x1B4E, kw(0x1B4E) + (int16_t)l);
				ksw(0x1B4C, kw(0x1B4C) + n2);
				ksw(0x1B46, kw(0x1BC8) + n2);
				ksw(0x1B48, (int16_t)l + kw(0x1BCA));
				ksw(0x1B4A, kw(0x1BCC));
				ksw(0x1B52, kw(0x1B82));
				ksw(0x1B54, kw(0x1B4E));
				ksw(0x1B56, 0x4000);
				ksw(0x1B64, kw(0x1B52));
				ksw(0x1B66, kw(0x1B54));
				ksw(0x1B68, kw(0x1B56));
				ksw(0x1B70, kw(0x1B52));
				ksw(0x1B72, kw(0x1B54));
				ksw(0x1B74, kw(0x1B56));
				ksw(0x1B76, kw(0x1B52));
				ksw(0x1B78, kw(0x1B54));
				ksw(0x1B7A, kw(0x1B56));
				ksw(0x1B7C, kw(0x1B4C));
				ksw(0x1B7E, kw(0x1B4E));
				ksw(0x1B80, kw(0x1B50));
				ksw(0x1B6A, kw(0x1B82) - kw(0x1B6E));
				ksw(0x1B6C, kw(0x1B4E));
				k = 29;
			}
			ksb(0x1B45, k);
			goto L1;
		}
		ksb(0x1B44, 1);
		e7_b374();
	} else {
		if ((int16_t)kw(0x1B82) < (int16_t)((int16_t)kw(0x1B6A) + (int16_t)kw(0x1B6E))) {
			e7_afa3();
			goto L1;
		}
		ksb(0x1B44, 1);
		e7_b282(f, f + 10);
		n1 = e7_b374();
		if ((int16_t)((int16_t)b16(f + 2) - n1) < (int16_t)b16(f + 14) && b16(f + 4) != 0 && (kb(kw(0x1B2F) + 119) == 0 || (int16_t)b16(f + 2) < (int16_t)((int16_t)kw(0x1BD4) - ((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0))))) {
			ksw(0x1B52, kw(0x1BC8));
			ksw(0x1B54, kw(0x1BCA));
			ksw(0x1B56, kw(0x1BCC));
			ksw(0x1B68, kw(0x1BCC));
			ksw(0x1B64, kw(0x1B52) + b16(f + 10));
			ksw(0x1B66, kw(0x1B54) + b16(f + 12));
			ksw(0x1B6A, b16(f));
			ksw(0x1B6C, b16(f + 2));
			ksw(0x1B6E, b16(f + 4));
			if (kb(0x1B45) != 21) ksb(0x1B45, 23);
		}
	}
	ksw(0x1B46, kw(0x1BC8));
	ksw(0x1B48, kw(0x1BCA));
	ksw(0x1B4A, kw(0x1BCC));
	ksw(0x1B74, 0x4000);
	ksw(0x1B70, kw(0x1B6A) + kw(0x1B6E));
	ksw(0x1B72, kw(0x1B6C));
	ksw(0x1B76, kw(0x1B70));
	ksw(0x1B78, kw(0x1B72));
	ksw(0x1B7A, kw(0x1B74));
	ksw(0x1B80, kw(0x1BF4));
	ksw(0x1B7C, kw(0x1B80) + kw(0x1B76));
	ksw(0x1B7E, kw(0x1B78));
L1:;
	ksw(0x1B33, f7_a398(kw(0x1B74)));
	ksw(0x1B35, f7_a3d1(kw(0x1B74)));
	e7_ab4a();
	ksw(0x1B58, kw(0x1B5E));
	ksw(0x1B5A, kw(0x1B60));
	ksw(0x1B5C, kw(0x1B62));
}

/* E7:BA0D */
void e7_ba0d(uint8_t *p)
{
	if (!p) spas_bgnd(0x79FA14u);
	if (b16(p + 115) != 0) spas_bgnd(0x79FA1Bu);
	e7_bb41(km(0x1B44));
	if (!p || b16(p + 115) != 0) {
		e7_bb1f(km(0x1BC8));
	} else {
		ksw(0x1B2F, km_at(p));
		ksw(0x1BC8, b16(p + 1));
		ksw(0x1BCA, b16(p + 3));
		ksw(0x1BCC, b16(p + 7));
		ksw(0x1BD4, b16(p + 117));
		if (p[25] == 0 || p[32] != 1) {
			ksw(0x1BD2, 0);
		} else if ((int16_t)b16(p + 28) <= 0) ksw(0x1BD2, ((uint32_t)((int16_t)(0 - (int16_t)b16(p + 28)) * b16(p + 19)) >> 10) + b16(p + 30));
		else ksw(0x1BD2, b16(p + 30) - ((uint32_t)((int16_t)b16(p + 28) * b16(p + 19)) >> 10));
		if (p[0] == 2) {
			ksw(0x1BCC, -((int16_t)kw(0x1BCC)));
			ksw(0x1BCA, -((int16_t)kw(0x1BCA)));
			ksw(0x1BD4, -((int16_t)kw(0x1BD4)));
			ksw(0x1BD2, -((int16_t)kw(0x1BD2)));
			e7_bc2c();
		}
		ksw(0x1BCE, f7_a398(kw(0x1BCC)));
		ksw(0x1BD0, f7_a3d1(kw(0x1BCC)));
		ksw(0x1B31, f7_a425(kw(0x1BCC)));
		ksw(0x1BD4, kw(0x1BD4) - kw(0x1C16));
		ksw(0x1BD2, kw(0x1BD2) + kw(0x1BF8));
		ksw(0x1BC4, (int16_t)kw(0x1BEC) / 2 + kw(0x1BF8));
		ksw(0x1B82, -(kw(kw(0x1B2F) + 19) >> 1));
	}
}

/* E7:BB1F */
void e7_bb1f(uint8_t *p)
{
	uint8_t f[14];
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4;
	q1 = geo_rom(0x6C78);
	q2 = f;
	k = 7;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	q3 = f;
	q4 = p;
	k2 = 7;
	for (;;) {
		b16s(q4, b16(q3));
		if (k2 == 1) return;
		q3 += 2;
		q4 += 2;
		k2--;
	}
}

/* E7:BB41 */
void e7_bb41(uint8_t *p)
{
	b32s(p, 0);
	b16s(p + 4, 0);
	b16s(p + 6, 0);
	b16s(p + 8, 0);
	b16s(p + 10, 0);
	b16s(p + 12, 0);
	b16s(p + 14, 0);
	b16s(p + 16, 0);
	b16s(p + 18, 0);
	b16s(p + 20, 0);
	b16s(p + 22, 0);
	b16s(p + 24, 0);
	b16s(p + 26, 0);
	b16s(p + 28, 0);
	b16s(p + 30, 0);
	b16s(p + 32, 0);
	b16s(p + 34, 0);
	b16s(p + 36, 0);
	b16s(p + 38, 0);
	b16s(p + 40, 0);
	b16s(p + 42, 0);
	b16s(p + 44, 0);
	b16s(p + 46, 0);
	b16s(p + 48, 0);
	b16s(p + 50, 0);
	b16s(p + 52, 0);
	b16s(p + 54, 0);
	b16s(p + 56, 0);
	b16s(p + 58, 0);
	b16s(p + 60, 0);
	b16s(p + 62, 0);
}

/* E7:BC2C */
void e7_bc2c(void)
{
	ksw(0x1BD8, -((int16_t)kw(0x1BD8)));
	ksw(0x1B88, -((int16_t)kw(0x1B88)));
	ksw(0x1B94, -((int16_t)kw(0x1B94)));
	ksw(0x1BA6, -((int16_t)kw(0x1BA6)));
	ksw(0x1BB2, -((int16_t)kw(0x1BB2)));
	ksw(0x1BB8, -((int16_t)kw(0x1BB8)));
	ksw(0x1BBE, -((int16_t)kw(0x1BBE)));
}

/* E7:BC49 */
void e7_bc49(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x79FC4Eu);
	if (p) {
		q1 = km(0x1BF4);
		q2 = p;
		k = 26;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) return;
			q1 += 2;
			q2 += 2;
			k--;
		}
	}
}

/* E7:BC63 */
void e7_bc63(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x79FC68u);
	if (p) {
		q1 = km(0x1BEA);
		q2 = p;
		k = 5;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) return;
			q1 += 2;
			q2 += 2;
			k--;
		}
	}
}

/* E7:BCB1 */
uint8_t e7_bcb1(void)
{
	return kb(0x1BE9);
}

/* E7:BCB5 */
uint8_t e7_bcb5(void)
{
	return kb(0x1BE8);
}

/* E7:BCB9 */
uint8_t e7_bcb9(void)
{
	return kb(0x1B84);
}

/* E7:BCBD */
void e7_bcbd(uint8_t *p)
{
	uint16_t n1;
	uint8_t *q1;
	if (!p) spas_bgnd(0x79FCC2u);
	if (p) {
		q1 = p;
		n1 = 7;
		for (;;) {
			b16s(q1, 0);
			if (n1 == 1) break;
			q1 += 2;
			n1--;
		}
		q1[2] = 0;
		b16s(p, kw(0x1BE2));
		b16s(p + 2, kw(0x1BE4));
		b16s(p + 6, kw(0x1BE6));
	}
}

/* E7:BCEB */
uint16_t e7_bceb(void)
{
	return kw(0x1BE0);
}

/* E7:BCEF */
uint8_t e7_bcef(void)
{
	return kb(0x1BDC);
}

/* E7:BCF3 */
uint8_t e7_bcf3(void)
{
	return kb(0x1BDF);
}

/* E7:BCF7 */
void e7_bcf7(uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	if (!p) spas_bgnd(0x79FCFCu);
	if (!p2) spas_bgnd(0x79FD02u);
	if (!p3) spas_bgnd(0x79FD08u);
	if (p) p[0] = kb(0x1BDE);
	if (p2) p2[0] = kb(0x1BC6);
	if (p3) p3[0] = kb(0x1BDD);
}

/* E7:BD4D */
void e7_bd4d(void)
{
	ksl(0x1BE2, 0);
	ksw(0x1BE6, 0);
	e7_9b9a();
	ksb(0x1BDF, 0);
}

/* E7:BD61 */
void e7_bd61(uint8_t a)
{
	if (kb(0x1BDF) == 2) {
		if (a != 1) ksb(0x1BDF, 3);
		else ksb(0x1B43, 1);
	}
}

/* E7:BD81 */
void e7_bd81(uint8_t *p)
{
	if (!p) spas_bgnd(0x79FD86u);
	if (p) {
		if (kb(0x1BC6) < 8) {
			switch (kb(0x1BC6)) {
			case 0:
				break;
			case 1:
				goto L1;
			case 2: case 3:
				if (kb(0x1BC7) != 1) {
					b16s(p, kw(0x1BA4));
					b16s(p + 2, kw(0x1BA6));
					return;
				}
				b16s(p, kw(0x1B92));
				b16s(p + 2, kw(0x1B94));
				return;
			case 4: case 5:
				if (kb(0x1BC7) != 2) {
					b16s(p, kw(0x1BB6));
					b16s(p + 2, kw(0x1BB8));
					return;
				}
				b16s(p, kw(0x1BB0));
				b16s(p + 2, kw(0x1BB2));
				return;
			case 6: case 7:
				b16s(p, kw(0x1BC2));
				b16s(p + 2, kw(0x1BBE));
				return;
			}
		}
		if (kb(0x1BDF) != 2) {
			b16s(p, kw(0x1BD6));
			b16s(p + 2, kw(0x1BD8));
			return;
		}
L1:;
		b16s(p, kw(0x1B86));
		b16s(p + 2, kw(0x1B88));
	}
}

/* E7:BE3B */
void e7_be3b(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d)
{
	uint8_t f[5];
	uint8_t k, k2;
	uint8_t *q1, *q2;
	ksb(0x1BDC, 0);
	e7_ba0d(p);
	k = e7_9be3();
	e7_a63b(k);
	ksb(0x1BDF, e7_9c9b(kb(0x1BDF), k, d, a, c));
	if (kb(0x1BDF) == 1) ksw(0x1BD4, kw(0x1BD4) - 5);
	switch (kb(0x1BDF)) {
	case 255: case 3:
		e7_9b9a();
		ksw(0x1BE2, kw(0x1BC8));
		ksw(0x1BE4, kw(0x1BCA));
		ksw(0x1BE6, kw(0x1BCC));
		break;
	case 1:
		e7_9b9a();
		e6_97f2(1);
		if (kb(0x1B45) == 7 || kb(0x1B45) == 10 || (kw(0x1BCC) >= 0x4000 && kw(0x1BCC) <= 0xC000)) ksb(0x1B44, 0);
		q1 = km(0x1B84);
		q2 = km(0x1B44);
		k2 = 32;
		for (;;) {
			b16s(q1, b16(q2));
			if (k2 == 1) break;
			q1 += 2;
			q2 += 2;
			k2--;
		}
		ksw(0x1BE2, kw(0x1BC8));
		ksw(0x1BE4, kw(0x1BCA));
		ksw(0x1BE6, kw(0x1BCC));
		if (d != 1) ksb(0x1BE8, 0);
		else ksb(0x1BE8, 255);
		ksb(0x1BE9, kb(0x1B84));
		break;
	case 2:
		if (kb(0x1B43) != 1) {
			b16s(f + 1, kw(0x1BC8));
			b16s(f + 3, kw(0x1BCA));
			e7_a3ae(kb(0x1BC6), f + 1, f);
			e7_a532(km(0x1BC6), f[0]);
			e7_9f4c();
			e7_a134(b, c);
			e7_a72a();
			e7_a5ae(d);
			ksb(0x1BE9, 1);
		} else {
			ksb(0x1BDC, 1);
			ksw(0x1BE0, 0);
			ksb(0x1BE9, 1);
			ksb(0x1BE8, 255);
			ksw(0x1BE2, kw(0x1BC8));
			ksw(0x1BE4, kw(0x1BCA));
			ksw(0x1BE6, kw(0x1BCC));
			e7_a134(b, c);
		}
		e7_9ee1(c);
		if (kb(0x1BC7) != 2 || (int16_t)((int16_t)kw(0x1082) + 40) < (int16_t)kw(0x1BCA)) {
			if (kb(0x1BDE) > 2 && (int16_t)((int16_t)kw(0x1082) - 40) <= (int16_t)kw(0x1BCA)) ksb(0x1BDC, 1);
		} else {
			ksb(0x1BDC, 1);
		}
		break;
	case 0: default:
		e7_9b9a();
		ksw(0x1BE2, kw(0x1BC8));
		ksw(0x1BE4, kw(0x1BCA));
		ksw(0x1BE6, kw(0x1BCC));
		ksb(0x1BDF, 0);
		break;
	}
	if (p[0] == 2) {
		ksw(0x1BE4, -((int16_t)kw(0x1BE4)));
		ksw(0x1BE6, 0 - kw(0x1BE6));
		ksw(0x1BE0, 0 - kw(0x1BE0));
		e7_bc2c();
	}
}
