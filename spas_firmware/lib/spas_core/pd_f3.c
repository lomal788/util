/* 주차 공간 탐지: 원본 F3 의 함수 69개 (F3:8EF6–F3:BFA8). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F3:8EF6 */
int32_t f3_8ef6(uint32_t a, uint16_t b)
{
	return (uint32_t)(int32_t)((uint32_t)((uint32_t)mul32(b, (int32_t)a) >> 16) << 16 | (((uint16_t)((int16_t)b * (int16_t)a) >> 8) << 8));
}

/* F3:9F5B */
uint8_t f3_9f5b(uint8_t *p, uint8_t *p2, int16_t a)
{
	int16_t n7, n8;
	int32_t l4;
	uint16_t n1, n2, n3, n4, n5, n6, n9, n10, n11, n12, n13, n14;
	uint32_t l, l2, l3, l5, l6, l7, l8 = 0;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	if (!p || !p2) spas_bgnd(0x7CDF69u);
	if (p && p2) {
		if (kb(0xAC84) == 0) spas_bgnd(0x7CDF7Fu);
		if (kb(0x26F8) <= 8) k = kb(0x26F8);
		else k = 8;
		if (k == 0 || kw(0xAC65) == 0) {
			q1 = p;
			q2 = p2;
			k2 = 7;
			for (;;) {
				b16s(q2, b16(q1));
				if (k2 == 1) break;
				q1 += 2;
				q2 += 2;
				k2--;
			}
			q3 = q1 + 2;
			q4 = q2 + 2;
		} else {
			if (a >= -254 && a <= 254) {
				if (a < 0) {
					n3 = -a;
					if ((int16_t)kw(0xAC6B) < 0) l = (uint32_t)mul32(n3, (int32_t)udiv32((uint32_t)sub32(0, kl(0xAC6B)), kw(0xAC65)));
					else l = (uint32_t)sub32(0, mul32(n3, (int32_t)udiv32((uint32_t)kl(0xAC6B), kw(0xAC65))));
					l3 = f3_8f05(f3_8ef6(f3_8f1c(kl(0xAC67), kw(0xAC65)), n3));
					n1 = (int32_t)l3 >> 16;
					n2 = l3;
				} else {
					if ((int16_t)kw(0xAC6B) < 0) l = (uint32_t)sub32(0, mul32((uint16_t)a, (int32_t)udiv32((uint32_t)sub32(0, kl(0xAC6B)), kw(0xAC65))));
					else l = (uint32_t)mul32((uint16_t)a, (int32_t)udiv32((uint32_t)kl(0xAC6B), kw(0xAC65)));
					l2 = f3_8ef6(f3_8f1c(kl(0xAC67), kw(0xAC65)), a);
					n1 = (int32_t)l2 >> 16;
					n2 = l2;
				}
				n4 = n2;
				n5 = n1;
				l4 = f3_8f0e((int32_t)((uint32_t)n1 << 16 | n2));
				n6 = p[14] * 256;
				l5 = (uint32_t)add32(add32((int32_t)((uint32_t)b16(p + 6) << 16 | (uint8_t)n6), n6), l4);
				n7 = f7_a3d1(f3_8f77((int32_t)l5));
				n8 = f7_a398(f3_8f77((int32_t)l5));
				l6 = f3_8e86(mul32(f3_8e86((int32_t)l, 12), n7), 2);
				l7 = f3_8e86(mul32(f3_8e86((int32_t)l, 12), n8), 2);
				if (((int32_t)l >> 16) >> 8 < 0) l = (uint32_t)sub32(0, (int32_t)l);
				if (a >> 8 < 0) {
					n12 = b16(p + 12) * 256;
					n10 = sub32(add32((int32_t)((uint32_t)b16(p + 4) << 16 | (uint8_t)n12), n12), (int32_t)l) >> 16;
					n11 = (uint8_t)n12 + n12 - (int16_t)l;
				} else {
					n9 = b16(p + 12) * 256;
					n10 = add32(add32((int32_t)((uint32_t)b16(p + 4) << 16 | (uint8_t)n9), n9), (int32_t)l) >> 16;
					n11 = (uint8_t)n9 + n9 + (int16_t)l;
				}
				b16s(p2 + 4, n10);
				b16s(p2 + 12, n11);
				n13 = b16(p + 8) * 256;
				b16s(p2, add32(add32((int32_t)((uint32_t)b16(p) << 16 | (uint8_t)n13), n13), (int32_t)l6) >> 16);
				b16s(p2 + 8, (uint8_t)n13 + n13 + (int16_t)l6);
				n14 = b16(p + 10) * 256;
				b16s(p2 + 2, add32(add32((int32_t)((uint32_t)b16(p + 2) << 16 | (uint8_t)n14), n14), (int32_t)l7) >> 16);
				b16s(p2 + 10, (uint8_t)n14 + n14 + (int16_t)l7);
				l8 = (uint32_t)(((int32_t)l8 & -0x1000000) | ((uint32_t)add32(f3_8f0e((int32_t)((uint32_t)n5 << 16 | n4)), (int32_t)l5) >> 8));
				b16s(p2 + 6, l8 >> 8);
				p2[14] = l8;
				k4 = 1;
				return k4;
			}
			q5 = p;
			q6 = p2;
			k3 = 7;
			for (;;) {
				b16s(q6, b16(q5));
				if (k3 == 1) break;
				q5 += 2;
				q6 += 2;
				k3--;
			}
			q3 = q5 + 2;
			q4 = q6 + 2;
		}
		q4[0] = q3[0];
	}
	k4 = 0;
	return k4;
}

/* F3:A287 */
uint16_t f3_a287(uint8_t a)
{
	uint8_t f[1];
	f[0] = a;
	f[0] = kb(0x26F7);
	f3_8ffb(f);
	return kw(0xAE2B + f[0] * 2);
}

/* F3:A399 */
void f3_a399(void)
{
	f3_ad46(km(0x27F0));
	f3_ae4a();
	f3_ad7e(km(0x27F0), km(0x28A9));
	f3_ad7e(km(0x27F0), km(0x2816));
}

/* F3:A3BE */
void f3_a3be(uint8_t *p)
{
	int16_t n1;
	uint8_t k;
	uint8_t *q1;
	q1 = p + 1;
	n1 = f2_bb15(q1);
	k = n1;
	if (n1 >= 0) {
		f3_a447(p, q1 + (uint8_t)f2_bacb(q1, n1) * 35, k);
		if (p[142] == 1) {
			f3_ab69(p, k, km(0x26FA));
			f2_bbb1(p, 9978);
			p[142] = 2;
		} else if (p[142] == 2) {
			f3_a499(p, k);
			if (p[140] == 0) {
				p[141] = 0;
			} else {
				p[141] = 1;
				p[140] = 0;
			}
			p[142] = 0;
			ksb(0x2772, 0);
		}
	}
}

/* F3:A447 */
void f3_a447(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t k, k2;
	uint8_t *q1;
	q1 = p + 1;
	if (p[142] == 0 && kw(0x3658) <= b16(p2 + 26)) {
		k = f3_b602(q1, a);
		if (k != 0) {
			ksb(0x270B, k);
			k2 = f3_b6a0(p, a);
			if (k2 == 1 || k2 == 3) {
				ksb(0x270A, k2);
				p[142] = 1;
				ksb(0x2772, p[0]);
			}
		}
	}
}

/* F3:A499 */
void f3_a499(uint8_t *p, uint8_t a)
{
	f3_a4ce(km(0x26FA), p, a);
	f3_b719(km(0x26FA));
	if (kw(0x3658) <= kw(0x270D)) e2_8e5d(km(0x26FA));
	f3_b57d(km(0x26FA), p[0]);
}

/* F3:A4CE */
void f3_a4ce(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[36];
	uint16_t n1;
	uint8_t *q1, *q2, *q3;
	q1 = p2 + 1;
	f2_be6c(f + 21, 0);
	f2_be6c(f, 0);
	q2 = q1 + (uint8_t)f2_bacb(q1, a) * 35;
	n1 = f2_bb87(q1, a);
	if ((int16_t)n1 >= 0) {
		q3 = q1 + (uint8_t)n1 * 35;
		p[0] = p2[0];
		b16s(f, b16(q3 + 11));
		b16s(f + 2, b16(q3 + 13));
		b32s(f + 4, f2_bd19(p2, a));
		b16s(p + 19, b16(q2 + 26));
		f3_9db3(f + 21, p + 1, f, b16(f + 6), b16(f + 4));
		f3_a8ac(p, q1, a, f);
		f3_a81b(p, q1, a, f);
		f3_a5c2(p);
		f3_abde(p2, p);
		f3_a692(p, p2, a);
	}
}

/* F3:A5C2 */
void f3_a5c2(uint8_t *p)
{
	uint16_t n1, n2;
	if (p[68] != 0) {
		if (!f3_a62a(p, 1)) {
			b16s(p + 21, 0);
		} else {
			if ((int16_t)b16(p + 71) < (int16_t)b16(p + 39)) n1 = b16(p + 39) - b16(p + 71);
			else n1 = b16(p + 71) - b16(p + 39);
			b16s(p + 21, n1);
		}
		if (!f3_a62a(p, 2)) {
			b16s(p + 23, 0);
		} else {
			if ((int16_t)b16(p + 75) < (int16_t)b16(p + 53)) n2 = b16(p + 53) - b16(p + 75);
			else n2 = b16(p + 75) - b16(p + 53);
			b16s(p + 23, n2);
		}
	}
}

/* F3:A62A */
uint8_t f3_a62a(uint8_t *p, uint8_t a)
{
	uint8_t k;
	k = 0;
	if (p[0] != 1) {
		if (a != 1) {
			if (a != 2 || p[50] == 0 || (int16_t)b16(p + 75) <= (int16_t)b16(p + 53)) return k;
		} else if (p[32] == 0 || (int16_t)b16(p + 71) <= (int16_t)b16(p + 39)) return k;
	} else if (a != 1) {
		if (a != 2 || p[50] == 0 || (int16_t)b16(p + 53) <= (int16_t)b16(p + 75)) return k;
	} else if (p[32] == 0 || (int16_t)b16(p + 39) <= (int16_t)b16(p + 71)) return k;
	k = 1;
	return k;
}

/* F3:A692 */
void f3_a692(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint16_t n1;
	uint8_t k;
	k = 1;
	if (p[17] == 3) {
		k = 0;
		if (b16(p + 66) != 0) f3_a71b(p, p2, a, b16(p + 66), 0);
	} else {
		n1 = b16(p + 75) - b16(p + 53);
		if (p2[0] != 1) {
			if ((int16_t)n1 >> 8 >= 0) goto L1;
		} else if ((int16_t)n1 <= 0) goto L1;
		if (p[68] != 0) {
			f3_a71b(p, p2, a, b16(p + 75), 1);
			k = 0;
		}
	}
L1:;
	if (k != 0 && b16(p + 48) != 0) f3_a71b(p, p2, a, b16(p + 48), 0);
}

/* F3:A71B */
void f3_a71b(uint8_t *p, uint8_t *p2, uint8_t a, uint16_t b, uint8_t c)
{
	if (c != 0) f3_a78a(p + 1, p2, a);
	f3_a7fa(p + 25, b);
	f3_a7fa(p + 61, b);
	f3_a7fa(p + 79, b);
	if (p[17] != 3) f3_a7fa(p + 43, b);
	f3_a7fa(p + 97, b);
	b16s(p + 117, b16(p + 102));
}

/* F3:A78A */
void f3_a78a(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[32];
	uint8_t *q1;
	f2_be6c(f + 17, 0);
	f2_be6c(f, 0);
	q1 = p2 + (uint8_t)f2_bacb(p2 + 1, a) * 35 + 1;
	b16s(f, b16(q1 + 19));
	b16s(f + 2, b16(q1 + 21));
	b32s(f + 4, f2_bd19(p2, a));
	f3_9db3(f + 17, p, f, b16(f + 6), 0);
}

/* F3:A7FA */
void f3_a7fa(uint8_t *p, uint16_t a)
{
	if (p[0] != 0) {
		if (p[7] != 0) b16s(p + 5, b16(p + 5) - a);
		b16s(p + 10, b16(p + 10) - a);
		b16s(p + 14, b16(p + 14) - a);
	}
}

/* F3:A81B */
void f3_a81b(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3)
{
	uint16_t n1, n2;
	f3_b5dd(p + 25);
	f3_b5dd(p + 43);
	if (p[17] == 1 || p[17] == 3) {
		f3_a9cf(p2, a - 1, p + 25, p3);
		n1 = f2_bacb(p2, a - 1);
		p[42] = p2[(uint8_t)n1 * 35 + 34];
	}
	if (p[17] == 1 || p[17] == 2) {
		f3_a9cf(p2, a + 1, p + 43, p3);
		n2 = f2_bacb(p2, a + 1);
		p[60] = p2[(uint8_t)n2 * 35 + 33];
	}
}

/* F3:A8AC */
void f3_a8ac(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3)
{
	uint8_t k, k2;
	uint8_t *q1;
	q1 = p2 + (uint8_t)f2_bacb(p2, a) * 35;
	f3_b5dd(p + 61);
	f3_b5dd(p + 79);
	f3_ab09(p, p2, a);
	k = f2_bdda(q1);
	if (k != 0) {
		f3_a9cf(p2, a, p + 61, p3);
		if (k != 0) {
			if (b16(q1 + 28) == 0) return;
			f3_a96f(p, p2, a, p3);
			return;
		}
	}
	if (b16(q1 + 7) < kb(0x365C)) {
		p[79] = q1[25];
	} else {
		k2 = q1[6];
		q1[6] = 1;
		f3_a9cf(p2, a, p + 79, p3);
		p[95] = kb(0x365C);
		p[86] = 1;
		q1[6] = k2;
		p[79] = 2;
	}
}

/* F3:A96F */
void f3_a96f(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3)
{
	uint16_t n1, n2;
	uint8_t *q1;
	q1 = p2 + (uint8_t)f2_bacb(p2, a) * 35;
	n1 = b16(q1 + 2);
	if (p[0] != 1) n2 = b16(q1 + 2) + b16(q1 + 28);
	else n2 = b16(q1 + 2) - b16(q1 + 28);
	b16s(q1 + 2, n2);
	f3_a9cf(p2, a, p + 79, p3);
	p[86] = 1;
	p[95] = kb(0x365C);
	p[79] = 2;
	b16s(q1 + 2, n1);
}

/* F3:A9CF */
void f3_a9cf(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t *p3)
{
	uint8_t f[17];
	int16_t n2;
	uint16_t n1, n3, n4;
	uint8_t *q1;
	n1 = f2_bacb(p, a);
	if ((int16_t)n1 >= 0) {
		q1 = p + (uint8_t)n1 * 35;
		b16s(f + 7, b16(q1 + 7));
		b16s(f + 2, b16(q1 + 2));
		b16s(f + 4, b16(q1 + 4));
		b16s(f + 9, b16(q1 + 9));
		f[6] = q1[6];
		b16s(f, b16(q1));
		e2_b456(b16(p3), b16(p3 + 2), b16(p3 + 6), f);
		b16s(p2 + 3, b16(f));
		n2 = b16(p2 + 3);
		b16s(p2 + 5, 0);
		if (n2 != 0) b16s(p2 + 5, b16(p2 + 5) - n2 * (int16_t)b16(f + 4) / 1024);
		b16s(p2 + 5, b16(p2 + 5) + b16(f + 2));
		p2[16] = f[8];
		p2[7] = f[6];
		p2[0] = q1[25];
		b16s(p2 + 1, b16(q1 + 26));
		n3 = f7_a398(b16(p3 + 6));
		n4 = f7_a3d1(b16(p3 + 6));
		b16s(f + 13, b16(q1 + 11));
		b16s(f + 15, b16(q1 + 13));
		f2_bf0b(f + 13, p3, f, n3, n4);
		b16s(p2 + 8, b16(f + 13));
		b16s(p2 + 10, b16(f + 15));
		b16s(f + 13, b16(q1 + 19));
		b16s(f + 15, b16(q1 + 21));
		f2_bf0b(f + 13, p3, f, n3, n4);
		b16s(p2 + 12, b16(f + 13));
		b16s(p2 + 14, b16(f + 15));
	}
}

/* F3:AADF */
uint16_t f3_aadf(uint16_t a, uint8_t b)
{
	return (uint32_t)((int16_t)f7_a3d1(e2_bbf4(0, a, b)) * a) >> 14;
}

/* F3:AB09 */
void f3_ab09(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t *q1;
	q1 = p2 + (uint8_t)f2_bacb(p2, a) * 35;
	if (!f2_bdda(q1) && (p[17] == 3 || p[17] == 2)) {
		if (p[17] == 2) {
			b16s(q1 + 13, b16(q1 + 21));
		} else if (p[17] == 3) b16s(q1 + 21, b16(q1 + 13));
		b16s(q1 + 26, f2_bd70(q1 + 11, q1 + 19));
		b16s(p + 19, b16(q1 + 26));
	}
}

/* F3:AB69 */
void f3_ab69(uint8_t *p, uint8_t a, uint8_t *p2)
{
	uint8_t f[34];
	uint16_t n1;
	uint8_t *q1, *q2;
	q1 = p + 1;
	f2_be6c(f + 19, 0);
	f2_be6c(f, 0);
	n1 = f2_bb87(q1, a);
	if ((int16_t)n1 >= 0) {
		q2 = q1 + (uint8_t)n1 * 35;
		b16s(f, b16(q2 + 11));
		b16s(f + 2, b16(q2 + 13));
		b32s(f + 4, f2_bd19(p, a));
		f3_9db3(f + 19, p2 + 1, f, b16(f + 6), 0);
	}
}

/* F3:ABDE */
void f3_abde(uint8_t *p, uint8_t *p2)
{
	uint16_t n1;
	f3_b5dd(p2 + 97);
	p2[119] = 0;
	b32s(p2 + 115, 0);
	if (b16(p + 143) != 0 || b16(p + 145) != 0) {
		p2[114] = 0;
		p2[113] = kb(0x365C);
		if ((int16_t)kw(0x362C) < (int16_t)kw(0x3630)) n1 = kw(0x3630) - kw(0x362C);
		else n1 = kw(0x362C) - kw(0x3630);
		b16s(p2 + 98, n1);
		b32s(p2 + 100, b16(p + 145));
		p2[104] = 1;
		b16s(p2 + 109, kw(0x362C));
		b16s(p2 + 111, b16(p + 145));
		b16s(p2 + 105, kw(0x3630));
		b16s(p2 + 107, b16(p + 145));
		p2[97] = 2;
		b32s(p2 + 115, b16(p + 145));
		p2[119] = 1;
	}
	b32s(p + 143, 0);
}

/* F3:AC6C */
uint8_t f3_ac6c(uint8_t *p)
{
	uint8_t f[19];
	uint16_t n1;
	uint8_t k;
	b16s(f + 11, 0);
	f[13] = 0;
	f[8] = 0;
	if (kb(0x2778) == 1) {
		f3_b832(p, f + 14, f + 13, f + 9, f + 11, f + 10);
		e2_afbd(f + 14, 0, p[0], f[9], f[13], b16(f + 11), f[10]);
		k = p[0];
		n1 = f3_a287(p[0]);
		f[8] = e1_8fc5(kb(0x277C), kw(0x277D), n1, k);
		if (f[8] != 3) {
			if (p[120] == 0) {
				f[18] = e1_a48c(p[0], f);
				if (f[18] != 0) {
					if (f[1] == 2) f3_bb1f(f);
					if (f[1] == 1) f3_badb(f);
				}
			}
		} else {
			f2_bdf5(p, p[0]);
		}
	}
	return f[8];
}

/* F3:AD21 */
void f3_ad21(uint8_t *p)
{
	f3_b44f(p);
	f3_b49d(p);
	f3_b4d2(p);
	f3_b413(p);
	f2_ba23(p);
	f2_b9e0(p);
}

/* F3:AD46 */
void f3_ad46(uint8_t *p)
{
	f2_be6c(p, 1);
	f8_b8c7(p);
	f3_b2ab();
	if (!f3_b29a(p)) {
		ksw(0x277D, 0);
	} else {
		ksw(0x277D, b16(p + 4));
		if (kb(0x2779) == 255) ksw(0x277D, -((int16_t)kw(0x277D)));
	}
}

/* F3:AD7E */
void f3_ad7e(uint8_t *p, uint8_t *p2)
{
	uint16_t n1, n2;
	uint8_t *q1;
	if (f3_b29a(p)) {
		b16s(p2 + 114, b16(p2 + 114) + b16(p + 6));
		if ((int16_t)kw(0x3656) < (int16_t)b16(p2 + 114) || (int16_t)b16(p2 + 114) < (int16_t)-((int16_t)kw(0x3656))) {
			f2_bdf5(p2, p2[0]);
		} else {
			n1 = f7_a398(b16(p + 6));
			n2 = f7_a3d1(b16(p + 6));
			e2_b21e(b16(p), b16(p + 2), b16(p + 6), p2[0]);
			f2_beb3(p2 + 1, p, n1, n2);
			f3_9db3(p2 + 123, p2 + 123, p, b16(p + 6), b16(p + 4));
			if (p2[0] == kb(0x26FA) && (kb(0x270A) == 1 || kb(0x270A) == 3)) {
				if (b16(p2 + 143) != 0) {
					q1 = p2;
				} else {
					if (b16(p2 + 145) == 0) goto L1;
					q1 = p2;
				}
				f3_b344(q1 + 143, p);
			}
L1:;
			f3_aecf(p2);
		}
	}
}

/* F3:AE4A */
void f3_ae4a(void)
{
	ksb(0x2777, kb(0x2778));
	if (kb(0x2777) == 1) {
		f3_ae68();
		return;
	}
	if (kb(0x2777) == 2) {
		f3_ae9e();
		return;
	}
	f3_bb63();
	ksb(0x2777, 0);
}

/* F3:AE68 */
void f3_ae68(void)
{
	uint16_t n1;
	if (kb(0x2779) == 255 && kw(0x277D) != 0) {
		f2_be6c(km(0x27FF), 0);
		ksw(0x27FF, kw(0x27FF) + kw(0x277D));
		if ((int16_t)kw(0x277D) >= 0) n1 = kw(0x277D);
		else n1 = -((int16_t)kw(0x277D));
		ksw(0x2803, n1);
		ksb(0x2778, 2);
		ksb(0x2777, 2);
	}
}

/* F3:AE9E */
void f3_ae9e(void)
{
	f8_b8c7(km(0x27FF));
	if (kw(0x2803) < kb(0x3664) * 200) {
		if ((int8_t)kb(0x27FF) >= 0) {
			ksw(0x277D, kw(0x277D) + kw(0x27FF));
			ksb(0x2778, 1);
			ksb(0x2777, 1);
		}
		return;
	}
	f3_bb63();
	ksb(0x2777, 0);
}

/* F3:AECF */
void f3_aecf(uint8_t *p)
{
	if (p[121] < 7) {
		switch (p[121]) {
		case 0:
			f3_af62(p + 108, kw(0x277D));
			f3_af62(p + 110, kw(0x277D));
			break;
		case 1: case 3:
			f3_af62(p + 110, kw(0x277D));
			if (b16(p + 110) > 0x2AF8 && p[120] == 0) b16s(p + 138, kw(0x3622));
			f3_af88(p, kw(0x277D));
			break;
		case 2:
			break;
		case 4: case 5: case 6:
			f3_af62(p + 108, kw(0x277D));
			if (b16(p + 108) > 0x2AF8 && p[120] == 0) b16s(p + 138, kw(0x3622));
			break;
		}
	}
}

/* F3:AF62 */
void f3_af62(uint8_t *p, int16_t a)
{
	uint32_t l;
	l = (uint32_t)(b16(p) + a);
	if ((int32_t)l >> 16 < 0) b16s(p, 0);
	else b16s(p, l);
}

/* F3:AF88 */
void f3_af88(uint8_t *p, uint16_t a)
{
	int16_t n1;
	uint16_t n2;
	uint8_t *q1;
	n1 = f2_baef(p + 1);
	if (n1 >= 0) {
		q1 = p + (uint8_t)f2_bacb(p + 1, n1) * 35 + 1;
		if (q1[24] == 2 && p[120] == 0) {
			b16s(q1 + 19, b16(q1 + 19) + a);
			if (!f2_bdda(q1)) n2 = b16(q1 + 13);
			else n2 = e2_bed8(q1, b16(q1 + 19));
			b16s(q1 + 21, n2);
		}
	}
}

/* F3:AFE8 */
void f3_afe8(void)
{
	if (kb(0x277A) != 0) f3_bb63();
	ksb(0x277A, 1);
}

/* F3:AFFB */
void f3_affb(void)
{
	if (kb(0x277A) == 0) f3_bb63();
	ksb(0x277A, 0);
}

/* F3:B21E */
void f3_b21e(uint8_t *p, uint8_t *p2, int16_t a, int16_t b)
{
	int16_t n1, n2;
	n1 = b16(p);
	n2 = b16(p + 2);
	if (a == 0 && b == 0) {
		a = f7_a398(b16(p2 + 6));
		b = f7_a3d1(b16(p2 + 6));
	}
	b16s(p, (uint32_t)(n1 * b - n2 * a) >> 14);
	b16s(p + 2, (uint32_t)add32(n1 * a, n2 * b) >> 14);
}

/* F3:B29A */
uint8_t f3_b29a(uint8_t *p)
{
	uint8_t k;
	if (b16(p) != 0 || b16(p + 2) != 0 || b16(p + 6) != 0) k = 1;
	else k = p[7];
	return k;
}

/* F3:B2AB */
void f3_b2ab(void)
{
	uint8_t f[8];
	f8_b8c7(km(0x27E1));
	ksl(0x27D9, -0x13880000);
	f3_b344(km(0x27D9), km(0x27E1));
	b16s(f, kw(0x27DD));
	b16s(f + 2, kw(0x27DF));
	f3_b344(km(0x27DD), km(0x27F0));
	b16s(f + 4, kw(0x27D9) - kw(0x27DD));
	b16s(f + 6, kw(0x27DB) - kw(0x27DF));
	f3_9db3(km(0x27F0), km(0x27F0), f + 4, 0, 0);
	f3_b344(f, km(0x27F0));
	ksw(0x27DD, b16(f));
	ksw(0x27DF, b16(f + 2));
	if (kw(0x27E5) >= 5000) {
		f2_be6c(km(0x27E1), 1);
		ksl(0x27DD, -0x13880000);
		ksl(0x27D9, -0x13880000);
	}
}

/* F3:B344 */
void f3_b344(uint8_t *p, uint8_t *p2)
{
	int16_t n1, n2;
	uint32_t l, l2;
	n1 = f7_a398(b16(p2 + 6));
	n2 = f7_a3d1(b16(p2 + 6));
	l = (uint32_t)((int16_t)b16(p) - (int16_t)b16(p2));
	l2 = (uint32_t)((int16_t)b16(p + 2) - (int16_t)b16(p2 + 2));
	b16s(p, (uint32_t)add32(mul32((int32_t)l, n2), mul32((int32_t)l2, n1)) >> 14);
	b16s(p + 2, (uint32_t)sub32(mul32((int32_t)l2, n2), mul32((int32_t)l, n1)) >> 14);
}

/* F3:B413 */
void f3_b413(uint8_t *p)
{
	if (p[118] < kb(0x3626) && p[121] == 4 && p[120] == 0 && kw(0x3627 + p[118] * 2) < b16(p + 108) && kw(0x3627 + p[118] * 2) != 0) {
		p[120] = 5;
		p[121] = 5;
		p[118]++;
	}
}

/* F3:B44F */
void f3_b44f(uint8_t *p)
{
	int16_t n1;
	uint8_t *q1, *q2;
	q1 = p + 1;
	n1 = f2_baef(q1);
	if (n1 >= 0) {
		q2 = q1 + (uint8_t)f2_bacb(q1, n1) * 35;
		if ((q2[24] == 2 && q2[32] != 0) || p[141] != 0) {
			while (q1[106] > 1) {
				f2_b9b4(q1);
			}
			p[141] = 0;
		}
	}
}

/* F3:B49D */
void f3_b49d(uint8_t *p)
{
	if (b16(p + 108) > 0x4E20 && kw(0x2814) < b16(p + 108)) {
		b16s(p + 108, kw(0x2814));
		b16s(p + 110, kw(0x3654));
		p[121] = 0;
		b16s(p + 138, kw(0x3622));
		f2_b990(p + 1);
	}
}

/* F3:B4D2 */
void f3_b4d2(uint8_t *p)
{
	int16_t n1;
	uint16_t n2;
	uint8_t *q1;
	q1 = p + 1;
	n1 = f2_baef(q1);
	if (n1 >= 0) {
		n2 = f2_bacb(q1, n1);
		if ((int16_t)n2 >= 0 && q1[(uint8_t)n2 * 35 + 24] == 2 && b16(p + 110) > 0x3A98) {
			b32s(p + 108, kw(0x3654));
			b16s(p + 121, 0);
			f2_b990(p + 1);
		}
	}
}

/* F3:B523 */
void f3_b523(void)
{
	uint8_t k;
	if (kb(0x2921) == 0) {
		if (kb(0x288E) == 0) {
			if (kb(0x2774) != 1) goto L1;
			goto L2;
		}
		if (kb(0x2921) == 0) goto L3;
	}
	if (kb(0x3624) == 2) goto L3;
L1:;
	k = 1;
	goto L4;
L3:;
	if (kb(0x288E) == 0 || kb(0x3624) == 1) return;
L2:;
	k = 2;
L4:;
	ksb(0x2774, k);
}

/* F3:B556 */
void f3_b556(void)
{
	uint8_t k;
	ksb(0x2773, kb(0x2774));
	if (kb(0x2937) == 0 || kb(0x2772) == 2) {
		if (kb(0x28A4) == 0 || kb(0x2772) == 1) return;
		k = 2;
	} else {
		k = 1;
	}
	ksb(0x2773, k);
}

/* F3:B57D */
void f3_b57d(uint8_t *p, uint8_t a)
{
	p[0] = a;
	p[17] = 0;
	b32s(p + 19, 0);
	b16s(p + 23, 0);
	p[18] = 0;
	p[16] = 0;
	b32s(p + 115, 0);
	p[119] = 0;
	f2_be6c(p + 1, 0);
	f3_b5dd(p + 43);
	f3_b5dd(p + 97);
	f3_b5dd(p + 61);
	f3_b5dd(p + 79);
	f3_b5dd(p + 25);
}

/* F3:B5DD */
void f3_b5dd(uint8_t *p)
{
	if (!p) spas_bgnd(0x7CF5E2u);
	if (p) {
		b16s(p + 1, 0);
		p[0] = 0;
		b16s(p + 16, 0);
		b32s(p + 8, 0);
		b32s(p + 12, 0);
		b32s(p + 3, 0);
		p[7] = 0;
	}
}

/* F3:B602 */
uint8_t f3_b602(uint8_t *p, uint8_t a)
{
	uint8_t f[24];
	uint16_t n1;
	uint8_t k;
	uint8_t *q1, *q2;
	f[2] = 0;
	b16s(f + 5, 0);
	q1 = geo_rom(0x6FAD);
	q2 = f + 7;
	k = 8;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	f[23] = 1;
	n1 = f2_bacb(p, a);
	b16s(f, n1);
	if (p[(uint16_t)(n1 * 35) + 24] == 1) {
		b16s(f, f2_bb64(p, a));
		b16s(f + 3, f2_bb87(p, a));
		if ((int16_t)b16(f) >= 0) f[5] = p[(uint16_t)(b16(f) * 35) + 24];
		if ((int16_t)b16(f + 3) >= 0) f[6] = p[(uint16_t)(b16(f + 3) * 35) + 24];
		f[2] = f[f[5] * 4 + f[6] + 7];
		if (f[2] == 2 && f[23] == 0) f[2] = 0;
	}
	return f[2];
}

/* F3:B6A0 */
uint8_t f3_b6a0(uint8_t *p, uint8_t a)
{
	uint16_t n1;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3 = 0;
	k = 0;
	k2 = 0;
	q1 = p + 1;
	q2 = q1 + (uint8_t)f2_bacb(q1, a) * 35;
	n1 = f2_bb87(q1, a);
	if ((int16_t)n1 >= 0) {
		q3 = q1 + (uint8_t)n1 * 35;
		k = 1;
	}
	if (q2[30] == p[119]) {
		if (k != 0 && (q2[31] != 0 || q3[31] != 0)) k2 = 3;
	} else {
		k2 = 1;
		p[119] = q2[30];
	}
	q2[31] = 0;
	if (k != 0) q3[31] = 0;
	return k2;
}

/* F3:B719 */
void f3_b719(uint8_t *p)
{
	uint16_t n1;
	if (p[79] != 2) b16s(p + 80, 0);
	if (p[61] == 0 && p[17] == 1) {
		if ((int16_t)b16(p + 51) < (int16_t)b16(p + 37)) n1 = b16(p + 37) - b16(p + 51);
		else n1 = b16(p + 51) - b16(p + 37);
		b16s(p + 19, n1);
	}
}

/* F3:B751 */
void f3_b751(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e, uint8_t *p3)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p3 + k2 * 2, b16(p + k2 * 2));
		b16s(p3 + k2 * 2 + 10, b16(p2 + k2 * 2));
		k++;
		if (k >= 4) break;
		k2 = k;
	}
	p3[8] = a;
	p3[9] = b;
	p3[18] = c;
	p3[19] = d;
	b16s(p3 + 20, e);
}

/* F3:B7F5 */
void f3_b7f5(uint8_t *p, uint8_t *p2)
{
	uint8_t k, k2;
	k = 0;
	k2 = 0;
	for (;;) {
		b16s(p2 + k2 * 2, b16(p + k2 * 2));
		b16s(p2 + k2 * 2 + 6, b16(p + k2 * 2 + 10));
		k++;
		if (k >= 2) break;
		k2 = k;
	}
	p2[4] = p[8];
	p2[5] = p[9];
	p2[10] = p[18];
	p2[11] = p[19];
	b16s(p2 + 12, b16(p + 20));
}

/* F3:B832 */
void f3_b832(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6)
{
	uint8_t f[31];
	int16_t n3;
	uint16_t n1, n2;
	uint8_t k;
	f2_be6c(f + 16, 0);
	k = f2_bdcd(p[0]);
	f3_b908(k, p3, p5);
	n1 = kw(0x27AD + k * 22);
	if (n1 == 0 || p3[0] != 1) p6[0] = 0;
	else p6[0] = f3_b9fa(n1);
	if (kb(0x277F + k) != 0 && n1 != 0) {
		f[15] = 0;
		n2 = kw(0x27C1 + k * 22);
		n3 = f3_b958(f3_a287(kb(0x27C2 + k * 22)), n2);
		if (n3 > 254) {
			spas_bgnd(0x7CF8B0u);
			if (n3 > 254) goto L1;
		}
		f[15] = f8_b8d7(f + 16, f, n3);
L1:;
		if (f[15] != 0) {
			p4[0] = 0;
			b16s(p + 116, n1);
			f3_b97b(p2, f, n1, k);
			return;
		}
	}
	f2_be6c(f, 0);
	p4[0] = 1;
	n1 = b16(p + 116);
	f3_b97b(p2, f, n1, k);
}

/* F3:B908 */
void f3_b908(uint8_t a, uint8_t *p, uint8_t *p2)
{
	uint8_t *q1, *q2;
	q1 = km(0x27AD + a * 22);
	q2 = km(0x27AF + a * 22);
	p[0] = 1;
	b16s(p2, 0);
	if (b16(q1) != 0 && b16(q2) != 0 && kb(0x277F + a) != 0 && b16(q1) <= b16(q2)) {
		b16s(p2, b16(q2) - b16(q1));
		if (b16(p2) < kw(0x2812)) {
			p[0] = 2;
			b16s(p2, 0);
		}
	}
}

/* F3:B958 */
uint16_t f3_b958(uint16_t a, uint16_t b)
{
	uint16_t n1;
	uint8_t k;
	n1 = b - a;
	if ((int16_t)n1 <= (int16_t)kw(0x2775)) {
		if ((int16_t)-((int16_t)kw(0x2775)) <= (int16_t)n1) k = n1 >> 8;
		else k = (uint16_t)(n1 + 256) >> 8;
	} else {
		n1 -= 256;
		k = n1 >> 8;
	}
	return k << 8 | (uint8_t)n1;
}

/* F3:B97B */
void f3_b97b(uint8_t *p, uint8_t *p2, uint16_t a, uint8_t b)
{
	uint8_t f[4];
	int16_t n2, n3;
	uint16_t n1;
	b16s(f, kw(0x3638 + b * 4));
	b16s(f + 2, kw(0x363A + b * 4));
	f3_b21e(f, p2, 0, 0);
	n1 = b16(p2 + 6) + kw(0x3634 + b * 2);
	b16s(p, b16(f));
	n2 = f7_a3d1(n1);
	b16s(p, ((uint32_t)(n2 * a) >> 14) + b16(p));
	b16s(p + 2, b16(f + 2));
	n3 = f7_a398(n1);
	b16s(p + 2, ((uint32_t)(n3 * a) >> 14) + b16(p + 2));
}

/* F3:B9FA */
uint8_t f3_b9fa(uint16_t a)
{
	uint32_t l, l2;
	uint8_t k, k2;
	k = 0;
	if (kw(0x280E) != 0 || kw(0x2810) != 0) {
		l = (uint32_t)mul32(a, a);
		if ((uint32_t)kl(0x280E) < l) {
			l2 = (uint32_t)(a - f7_a247(sub32((int32_t)l, kl(0x280E))));
			if (l2 < 255) k2 = l2;
			else k2 = 255;
			k = k2;
		}
	}
	return k;
}

/* F3:BA53 */
void f3_ba53(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t a)
{
	int16_t n2;
	uint16_t n1;
	uint8_t k;
	if (b16(p2 + 4) <= b16(p + 138)) {
		ksb(0x2774, f2_bea4(p[0]));
		n1 = f3_aadf(b16(p2 + 2), p[0]);
		p[120] = a;
		p[121] = a;
		b16s(p3, n1);
		n2 = b16(p4) - n1;
		if (n2 <= 0) b16s(p4, 0);
		else b16s(p4, n2);
		k = f2_bdcd(p[0]);
		b16s(p + 123, kw(0x3638 + k * 4) - n1);
		b32s(p + 125, n1);
		b16s(p + 129, 0);
		if (b16(p2 + 4) <= kw(0x3622)) b16s(p + 138, b16(p2 + 4) + 1500);
		b16s(p + 114, 0);
	}
}

/* F3:BADB */
void f3_badb(uint8_t *p)
{
	if (p[6] == 11) f3_ba53(km(0x28A9), p, km(0x2915), km(0x2917), 4);
	if (p[6] == 6) f3_ba53(km(0x2816), p, km(0x2882), km(0x2884), 4);
	ksb(0x3625, 1);
}

/* F3:BB1F */
void f3_bb1f(uint8_t *p)
{
	if (p[6] == 11) f3_ba53(km(0x28A9), p, km(0x2917), km(0x2915), 1);
	if (p[6] == 6) f3_ba53(km(0x2816), p, km(0x2884), km(0x2882), 1);
	ksb(0x3625, 1);
}

/* F3:BC12 */
void f3_bc12(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e)
{
	uint8_t f[14];
	ksb(0x277F, 0);
	if (!p || !p2) spas_bgnd(0x7CFC22u);
	if (p && p2 && kw(0x27C1) != e) {
		f3_b751(p, a, b, p2, c, d, e, km(0x27AD));
		f3_b7f5(km(0x27AD), f);
		e1_8e95(f, 11);
		ksb(0x277F, 1);
	}
}

/* F3:BC82 */
void f3_bc82(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e)
{
	uint8_t f[14];
	ksb(0x2780, 0);
	if (!p || !p2) spas_bgnd(0x7CFC92u);
	if (p && p2 && kw(0x27D7) != e) {
		f3_b751(p, a, b, p2, c, d, e, km(0x27C3));
		f3_b7f5(km(0x27C3), f);
		e1_8e95(f, 6);
		ksb(0x2780, 1);
	}
}

/* F3:BCF2 */
void f3_bcf2(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e)
{
	uint8_t f[14];
	if (!p || !p2) spas_bgnd(0x7CFCFFu);
	if (p && p2 && kw(0x2795) != e) {
		f3_b751(p, a, b, p2, c, d, e, km(0x2781));
		f3_b7f5(km(0x2781), f);
		e1_8e95(f, 5);
	}
}

/* F3:BD5A */
void f3_bd5a(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e)
{
	uint8_t f[14];
	if (!p || !p2) spas_bgnd(0x7CFD67u);
	if (p && p2 && kw(0x27AB) != e) {
		f3_b751(p, a, b, p2, c, d, e, km(0x2797));
		f3_b7f5(km(0x2797), f);
		e1_8e95(f, 0);
	}
}

/* F3:BDC1 */
void f3_bdc1(uint8_t a, uint8_t b)
{
	uint8_t k;
	if (kb(0x277B) == 0) spas_bgnd(0x7CFDC7u);
	if (kb(0x277B) != 0) {
		ksb(0x2779, b);
		ksb(0x277C, a);
		f3_affb();
		f3_a399();
		f3_b556();
		if (kb(0x2773) != 2) k = 169;
		else k = 22;
		f3_a3be(km(40 << 8 | k));
	}
}

/* F3:BDF8 */
void f3_bdf8(void)
{
	uint8_t k, k2, k3;
	if (kb(0x277B) == 0) spas_bgnd(0x7CFDFEu);
	if (kb(0x277B) != 0) {
		f3_afe8();
		k = f3_ac6c(km(0x2816));
		k2 = f3_ac6c(km(0x28A9));
		if (kb(0x3625) != 0 || k2 != 0 || k != 0) {
			ksb(0x3625, 0);
		} else {
			f3_b523();
			if (kb(0x2774) != 2) k3 = 169;
			else k3 = 22;
			f3_ad21(km(40 << 8 | k3));
		}
	}
}

/* F3:BE43 */
void f3_be43(uint8_t *p)
{
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7CFE4Cu);
	if (p) {
		q1 = km(0x3652);
		q2 = p;
		k = 18;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		k2 = f3_b159(km(0x3652));
		k3 = e2_bf86(km(0x3667));
		k4 = e1_8565(km(0x366E));
		if (k2 == 0 || k4 == 0 || k3 == 0) spas_bgnd(0x7CFE85u);
		if (k2 != 0 && k4 != 0 && k3 != 0) f3_bb63();
	}
}

/* F3:BE9B */
void f3_be9b(uint8_t *p)
{
	uint8_t k, k2;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7CFEA3u);
	if (p) {
		q1 = km(0x3640);
		q2 = p;
		k = 9;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		k2 = f3_b1f8(km(0x3640));
		if (k2 == 0) spas_bgnd(0x7CFEC1u);
		if (k2 != 0) {
			if (e1_845c(p, p + 8)) f3_bb63();
		}
	}
}

/* F3:BEE0 */
uint8_t f3_bee0(void)
{
	return kb(0x2777);
}

/* F3:BFA8 */
uint16_t f3_bfa8(uint8_t *p)
{
	uint16_t n1, n2;
	n1 = 0;
	if (!p) spas_bgnd(0x7CFFB1u);
	if (p && p[68] != 0 && p[86] != 0) {
		if (p[0] == 1) {
			n2 = b16(p + 66) - b16(p + 84);
		} else {
			if (p[0] != 2) return n1;
			n2 = b16(p + 84) - b16(p + 66);
		}
		n1 = n2;
	}
	return n1;
}
