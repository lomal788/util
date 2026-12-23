/* 조향 경로와 조향각: 원본 F3 의 함수 22개 (F3:8EDB–F3:9D27). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F3:8EDB */
int32_t f3_8edb(uint32_t a, int8_t b)
{
	uint32_t l;
	l = (uint32_t)(int32_t)((uint32_t)(uint16_t)(b >> 8) << 16 | (uint16_t)b);
	return (uint32_t)(int32_t)((uint32_t)((uint32_t)mul32((int32_t)a, (int32_t)l) >> 16) << 16 | (((uint16_t)((int16_t)a * (int16_t)l) >> 8) << 8));
}

/* F3:8F60 */
int32_t f3_8f60(uint16_t a)
{
	return (uint32_t)(int32_t)((uint32_t)(a >> 8) << 16 | ((uint8_t)a << 8));
}

/* F3:8F80 */
int32_t f3_8f80(uint32_t a)
{
	return (uint32_t)(int32_t)((uint32_t)((uint32_t)mul32((int32_t)udiv32(0x80000000u, a), 200) >> 16) << 16 | (((uint16_t)((uint16_t)udiv32(0x80000000u, a) * 200) >> 8) << 8));
}

/* F3:8F98 */
uint16_t f3_8f98(uint16_t a, uint16_t b)
{
	uint16_t n1;
	if (a < b) n1 = a + 255 - b + 1;
	else n1 = a - b;
	return n1;
}

/* F3:8FB6 */
uint8_t f3_8fb6(uint16_t a, uint16_t b)
{
	uint8_t k;
	if ((int16_t)(a - b) >= 255 && (int16_t)(b - a) >= 255) spas_bgnd(0x7CCFC8u);
	if (b <= a) {
		if ((uint16_t)(a - b) < 127) goto L1;
	} else if ((uint16_t)(b - a) >= 127) goto L1;
	k = 1;
	return k;
L1:;
	k = 0;
	return k;
}

/* F3:9010 */
uint8_t f3_9010(uint8_t a, uint8_t b)
{
	uint8_t k;
	if (a < b) k = 16 - b + a;
	else k = a - b;
	return k;
}

/* F3:9024 */
uint16_t f3_9024(uint16_t a)
{
	uint8_t f[1];
	uint16_t n1;
	uint8_t k;
	f[0] = kb(0x26F5);
	f3_8ffb(f);
	k = kb(0x26F4);
	n1 = 0;
	for (;;) {
		if (k == 0) return n1;
		n1 = kw(0xADF7 + f[0] * 2);
		if (f3_8fb6(kw(0xADD7 + f[0] * 2), a)) return n1;
		k--;
		f3_8ffb(f);
	}
}

/* F3:9073 */
int32_t f3_9073(int8_t a, int8_t b)
{
	return (uint32_t)f3_8e86(mul32(kl(0xAE77), add32((int32_t)((uint32_t)(uint16_t)(a >> 8) << 16 | (uint16_t)a), (int32_t)((uint32_t)(uint16_t)(b >> 8) << 16 | (uint16_t)b))), 1);
}

/* F3:90AA */
int32_t f3_90aa(uint8_t a, uint8_t b)
{
	int32_t l;
	uint16_t n1, n2;
	n1 = kw(0xAE71);
	n2 = kw(0xAE6F);
	l = f3_8edb(kl(0xAE73), a);
	return (uint32_t)sub32(f3_8edb((int32_t)((uint32_t)n2 << 16 | n1), b), l);
}

/* F3:90EF */
uint16_t f3_90ef(uint8_t *p, uint16_t a)
{
	uint16_t n1, n2, n3, n4, n5, n6, n7, n8, n9;
	if (kb(0x130E) == 0) n1 = a;
	else n1 = (a >> min8(kb(0x130E), 31));
	n2 = n1;
	if ((int16_t)b16(p + (uint16_t)(n2 * 2)) < 0) n3 = -((int16_t)b16(p + (uint16_t)(n2 * 2)));
	else n3 = b16(p + (uint16_t)(n2 * 2));
	n4 = n3;
	if (kb(0x130E) == 0) n5 = n2;
	else n5 = shl32((int16_t)n2, kb(0x130E));
	n6 = a - n5;
	if (n6 != 0) {
		if ((int16_t)b16(p + (uint16_t)(n2 * 2) + 2) < 0) n7 = -((int16_t)b16(p + (uint16_t)(n2 * 2) + 2));
		else n7 = b16(p + (uint16_t)(n2 * 2) + 2);
		n8 = f3_8e86(mul32((uint16_t)(n7 - n4), n6), kb(0x130E));
		if ((int16_t)b16(p + (uint16_t)(n2 * 2)) >= 0 || (int8_t)p[(uint16_t)(n2 * 2) + 2] >= 0) n9 = n4 + n8;
		else n9 = n4 - n8;
		n4 = n9;
	}
	return n4;
}

/* F3:918C */
void f3_918c(int8_t a, int16_t b, uint8_t *p, uint8_t *p2)
{
	int16_t n1, n2;
	int8_t k;
	uint32_t l, l2, l3, l4, l5;
	if ((int16_t)kw(0x130F) < b) b = kw(0x130F);
	if (b < (int16_t)-((int16_t)kw(0x130F))) b = -((int16_t)kw(0x130F));
	if (b >= 0) n1 = b;
	else n1 = -b;
	l = f3_8f60(f3_90ef(km(0x34B0), n1));
	b16s(p + 2, l);
	b16s(p, (int32_t)l >> 16);
	if (b >= 0) n2 = b;
	else n2 = -b;
	l2 = f3_8f60(f3_90ef(geo_rom(0x7B80), n2));
	b16s(p2 + 2, l2);
	b16s(p2, (int32_t)l2 >> 16);
	l3 = f3_8edb(b32(p), a);
	b16s(p + 2, l3);
	b16s(p, (int32_t)l3 >> 16);
	if (a >= 0) k = a;
	else k = -a;
	l4 = f3_8edb(b32(p2), k);
	b16s(p2 + 2, l4);
	b16s(p2, (int32_t)l4 >> 16);
	if (b >> 8 < 0) {
		l5 = f3_8f05(b32(p));
		b16s(p + 2, l5);
		b16s(p, (int32_t)l5 >> 16);
	}
}

/* F3:9229 */
uint8_t f3_9229(uint8_t a, uint8_t *p)
{
	uint8_t k;
	if (a == 0) {
		b16s(p, b16(p) + 1);
		if (b16(p) > 17) {
			k = 1;
			return k;
		}
	} else {
		b16s(p, 0);
	}
	k = 0;
	return k;
}

/* F3:924E */
void f3_924e(uint8_t a, uint16_t b)
{
	uint8_t f[8];
	int32_t l, l4;
	int8_t k2;
	uint16_t n1, n2, n3;
	uint32_t l2, l3, l5, l6;
	uint8_t k;
	uint8_t *q1, *q2;
	k = f3_9010(a, 8);
	if (kb(0xAE1B + k) != 0) {
		l = kl(0xAD85 + k * 4);
		l2 = (uint32_t)sub32(kl(0xAC6B), l);
		ksw(0xAC6D, kw(0xAC6D) - (int16_t)l);
		ksw(0xAC6B, (int32_t)l2 >> 16);
	}
	q1 = km(0xAD85 + a * 4);
	l3 = f3_9073(kb(0xAE5B + a), kb(0xAE4B + a));
	b16s(q1 + 2, l3);
	b16s(q1, (int32_t)l3 >> 16);
	if (kb(0xAE1B + a) != 0) {
		l4 = kl(0xAD85 + a * 4);
		l5 = (uint32_t)add32(kl(0xAC6B), l4);
		ksw(0xAC6D, kw(0xAC6D) + (int16_t)l4);
		ksw(0xAC6B, (int32_t)l5 >> 16);
	}
	q2 = km(0xAD45 + a * 4);
	l6 = f3_90aa(kb(0xAE5B + a), kb(0xAE4B + a));
	b16s(q2 + 2, l6);
	b16s(q2, (int32_t)l6 >> 16);
	n1 = f3_9024(b);
	ksw(0xAC65, kw(0xAC65) - kb(0xAE1B + k));
	ksw(0xAC65, kw(0xAC65) + kb(0xAE1B + a));
	k2 = kb(0xAE4B + a) + kb(0xAE5B + a);
	f3_918c(k2, n1, f, f + 4);
	n2 = b16(f);
	ksw(0xAD07 + a * 4, b16(f + 2));
	ksw(0xAD05 + a * 4, n2);
	n3 = b16(f + 4);
	ksw(0xACC7 + a * 4, b16(f + 6));
	ksw(0xACC5 + a * 4, n3);
	if (k2 <= 0 || kb(0xAE18) != 0) {
		if (k2 >= 0 || kb(0xAE18) == 0) {
			ksb(0xAE17, 0);
			return;
		}
		ksb(0xAE17, 1);
		ksb(0xAE18, 0);
	} else {
		ksb(0xAE17, 1);
		ksb(0xAE18, 1);
	}
	ksl(0xAC7F, 0);
}

/* F3:93E0 */
void f3_93e0(uint8_t a)
{
	int32_t l, l4, l5, l7;
	int8_t k, k2, k4;
	uint16_t n1;
	uint32_t l2, l3, l6, l8;
	uint8_t k3;
	k = kb(0xAE5B + a);
	k2 = kb(0xAE4B + a);
	switch (kb(0xAC83)) {
	case 0:
		ksw(0xAC7D, kb(0xAC83));
		ksw(0xAC7B, kw(0xAC7D));
		ksb(0xAC7A, kb(0xAC7C));
		ksb(0xAC79, kb(0xAC7A));
		ksw(0xAC75, kb(0xAC7B) << 8 | kb(0xAC79));
		ksw(0xAC77, kw(0xAC75));
		ksw(0xAC71, kw(0xAC77));
		ksw(0xAC73, kw(0xAC71));
		ksw(0xAC7F, kw(0xAC73));
		ksw(0xAC81, kw(0xAC7F));
		k3 = kb(0xAC82) + 1;
		goto L1;
	case 1:
		if (k == 0 || k2 == 0) {
			if (k + k2 == 0) {
				if (kw(0xAC7B) == 0 || kw(0xAC7B) >= 0xFFFF) return;
				ksw(0xAC7B, kw(0xAC7B) + 1);
				return;
			}
			if (kw(0xAC7B) == 0) {
				ksw(0xAC7B, 1);
				return;
			}
			if (kb(0xAE17) != 0) goto L2;
			if (kw(0xAC7B) >= 10) {
				ksw(0xAC7B, 1);
				return;
			}
		}
		ksw(0xAC7B, 0);
		k3 = 2;
		goto L1;
	case 2:
		if (kb(0xAE17) != 0) goto L2;
		l = kl(0xAC85 + a * 4);
		l2 = (uint32_t)add32(kl(0xAC71), l);
		ksw(0xAC73, kw(0xAC73) + (int16_t)l);
		ksw(0xAC71, (int32_t)l2 >> 16);
		k4 = k + k2;
		if (k4 < 0) n1 = -k4;
		else n1 = k4;
		ksw(0xAC7D, kw(0xAC7D) + n1);
		ksb(0xAC7A, kb(0xAC7A) + k2 - k);
		ksb(0xAC79, kb(0xAC79) + kb(0xAC7A));
		ksw(0xAC7B, kw(0xAC7B) + 1);
		if ((int16_t)kw(0xAC6F) > 45 || (int16_t)kw(0xAC6F) < -45) {
			ksw(0xAC7B, 0);
			k3 = 4;
			goto L1;
		}
		if (kw(0xAC7B) >= 10 && kw(0xAC7D) >= 6) {
			l3 = f3_8f0e(kl(0xAC71));
			ksw(0xAC73, l3);
			ksw(0xAC71, (int32_t)l3 >> 16);
			l4 = f3_8f1c(kl(0xAE6B), kw(0xAC7B));
			l5 = f3_8edb(l4, kb(0xAC79));
			l6 = (uint32_t)sub32(l5, kl(0xAC71));
			ksw(0xAC77, l6);
			ksw(0xAC75, (int32_t)l6 >> 16);
			l7 = f3_8f05((int32_t)l6);
			l8 = (uint32_t)add32(kl(0xAC7F), l7);
			ksw(0xAC81, kw(0xAC81) + (int16_t)l7);
			ksw(0xAC7F, (int32_t)l8 >> 16);
			goto L3;
		}
		if (kw(0xAC7B) <= 50) return;
		break;
	case 3:
		if (kb(0xAE81) == 0) return;
		if (!f3_9229(k + k2, km(0xAC7B))) return;
		break;
	case 4:
		if ((int16_t)kw(0xAC6F) >= 30 || (int16_t)kw(0xAC6F) <= -30) {
			if (!f3_9229(k + k2, km(0xAC7B))) return;
		}
		break;
	default:
		return;
	}
	k3 = 0;
	goto L1;
L2:;
	ksl(0xAC75, 0);
L3:;
	ksw(0xAC7B, 0);
	k3 = 3;
L1:;
	ksb(0xAC83, k3);
}

/* F3:9617 */
void f3_9617(uint8_t a)
{
	int32_t l, l3, l4, l5, l6;
	uint16_t n1, n2, n3, n4;
	uint32_t l2, l7;
	uint8_t k;
	k = f3_9010(a, 8);
	if (kb(0xAE1B + k) != 0) {
		l = kl(0xAC85 + k * 4);
		l2 = (uint32_t)sub32(kl(0xAC67), l);
		ksw(0xAC69, kw(0xAC69) - (int16_t)l);
		ksw(0xAC67, (int32_t)l2 >> 16);
	}
	if (kb(0xAC83) == 0 || kb(0xAC83) == 1) {
		n1 = kw(0xAD05 + a * 4);
		n2 = kw(0xAD07 + a * 4);
	} else {
		if (kb(0xAE82) == 1) {
			l3 = add32(kl(0xAD45 + a * 4), kl(0xAC7F));
			l4 = sub32(kl(0xAD05 + a * 4), kl(0xACC5 + a * 4));
			l5 = add32(kl(0xACC5 + a * 4), kl(0xAD05 + a * 4));
			if (l4 <= l3) {
				if (l3 <= l5) {
					n3 = l3 >> 16;
					n4 = l3;
				} else {
					n3 = l5 >> 16;
					n4 = l5;
				}
			} else {
				n3 = l4 >> 16;
				n4 = l4;
			}
			ksw(0xAC87 + a * 4, n4);
			ksw(0xAC85 + a * 4, n3);
			ksl(0xAC7F, sub32(l3, kl(0xAC85 + a * 4)));
			goto L1;
		}
		n1 = kw(0xAD45 + a * 4);
		n2 = kw(0xAD47 + a * 4);
	}
	ksw(0xAC87 + a * 4, n2);
	ksw(0xAC85 + a * 4, n1);
L1:;
	if (kb(0xAE1B + a) != 0) {
		l6 = kl(0xAC85 + a * 4);
		l7 = (uint32_t)add32(kl(0xAC67), l6);
		ksw(0xAC69, kw(0xAC69) + (int16_t)l6);
		ksw(0xAC67, (int32_t)l7 >> 16);
	}
}

/* F3:97BD */
void f3_97bd(uint8_t a, uint16_t b)
{
	f3_924e(a, b);
	f3_9617(a);
	f3_93e0(a);
}

/* F3:9980 */
void f3_9980(uint8_t *p)
{
	uint8_t k, k2;
	if (!p) spas_bgnd(0x7CD986u);
	if (p) {
		if (kb(0xAC84) == 0) spas_bgnd(0x7CD994u);
		if (((int8_t)p[0] > 0 || (int8_t)p[1] > 0 || (int8_t)p[2] > 0 || (int8_t)p[3] > 0) && ((int8_t)p[0] < 0 || (int8_t)p[1] < 0 || (int8_t)p[2] < 0 || (int8_t)p[3] < 0)) spas_bgnd(0x7CD9B8u);
		k = kb(0x26F9);
		ksb(0xAE5B + kb(0x26F9), p[2]);
		ksb(0xAE4B + k, p[3]);
		if (kb(0x26F8) != 0) {
			k2 = f3_8f98(b16(p + 4), kw(0xAE19));
			if (kb(0x26F8) < 16) ksb(0x26F8, kb(0x26F8) + 1);
		} else {
			ksb(0x26F8, kb(0x26F8) + 1);
			k2 = 0;
		}
		ksw(0xAE2B + kb(0x26F9) * 2, b16(p + 4));
		ksb(0xAE1B + kb(0x26F9), k2);
		ksw(0xAE19, b16(p + 4));
		f3_8fea(km(0x26F9));
	}
}

/* F3:9A25 */
void f3_9a25(uint8_t *p)
{
	int16_t n2, n3;
	uint16_t n1;
	uint8_t k, k2;
	uint8_t *q1;
	if (!p) spas_bgnd(0x7CDA2Cu);
	if (p) {
		if (kb(0xAC84) == 0) spas_bgnd(0x7CDA3Au);
		ksw(0xADF7 + kb(0x26F5) * 2, b16(p));
		if (kb(0x26F4) != 0) {
			k = f3_8f98(b16(p + 2), kw(0xADC5));
			if (kb(0x26F4) < 16) ksb(0x26F4, kb(0x26F4) + 1);
		} else {
			ksb(0x26F4, kb(0x26F4) + 1);
			k = 0;
		}
		k2 = kb(0x26F5);
		ksb(0xADC7 + kb(0x26F5), k);
		ksw(0xADD7 + k2 * 2, b16(p + 2));
		ksw(0xADC5, b16(p + 2));
		if ((int16_t)b16(p) >= 0) n1 = b16(p);
		else n1 = -((int16_t)b16(p));
		n2 = n1;
		if ((int16_t)kw(0xAC6F) >= 0) {
			q1 = p;
			n3 = kw(0xAC6F);
		} else {
			q1 = p;
			n3 = -((int16_t)kw(0xAC6F));
		}
		if (n3 < n2) ksw(0xAC6F, b16(q1));
		f3_8fea(km(0x26F5));
	}
}

/* F3:9AC1 */
void f3_9ac1(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7CDAC7u);
	if (p) {
		if (p[0] != 1) {
			q2 = p;
		} else {
			if (p[1] == 0) {
				q1 = p;
				k = 1;
				goto L1;
			}
			q2 = p;
		}
		q1 = q2;
		k = 0;
L1:;
		if (k != 0) spas_bgnd(0x7CDADFu);
		ksw(0xAE81, b16(q1));
		ksb(0xAC84, 0);
	}
}

/* F3:9AEF */
void f3_9aef(uint8_t *p)
{
	uint16_t n1, n2, n3;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	if (!p) spas_bgnd(0x7CDAF4u);
	if (p) {
		if (b16(p) >= 1000) {
			q1 = p;
			n1 = b16(p);
		} else {
			spas_bgnd(0x7CDB02u);
			q1 = p;
			n1 = b16(p);
		}
		if (n1 <= 4999) {
			q2 = q1;
		} else {
			spas_bgnd(0x7CDB09u);
			q2 = q1;
		}
		if (b16(q2 + 2) >= 1000) {
			q3 = q2;
			n2 = b16(q2 + 2);
		} else {
			spas_bgnd(0x7CDB12u);
			q3 = q2;
			n2 = b16(q2 + 2);
		}
		if (n2 <= 4999) {
			q4 = q3;
		} else {
			spas_bgnd(0x7CDB19u);
			q4 = q3;
		}
		if (b16(q4 + 4) >= 5000) {
			q5 = q4;
			n3 = b16(q4 + 4);
		} else {
			spas_bgnd(0x7CDB22u);
			q5 = q4;
			n3 = b16(q4 + 4);
		}
		if (n3 <= 0x752F) {
			q6 = q5;
		} else {
			spas_bgnd(0x7CDB29u);
			q6 = q5;
		}
		ksw(0xAE7B, b16(q6));
		ksw(0xAE7D, b16(q6 + 2));
		ksw(0xAE7F, b16(q6 + 4));
		ksb(0xAC84, 0);
	}
}

/* F3:9B44 */
void f3_9b44(void)
{
	uint32_t l, l2, l3;
	uint8_t k, k2, k3, k4;
	if (kb(0xAE81) != 1 || kb(0xAE82) != 0) k = 0;
	else k = 1;
	if (k != 0) spas_bgnd(0x7CDB5Du);
	if (kw(0xAE7B) < 1000) spas_bgnd(0x7CDB68u);
	if (kw(0xAE7B) > 4999) spas_bgnd(0x7CDB6Fu);
	if (kw(0xAE7D) < 1000) spas_bgnd(0x7CDB7Au);
	if (kw(0xAE7D) > 4999) spas_bgnd(0x7CDB81u);
	if (kw(0xAE7F) < 5000) spas_bgnd(0x7CDB8Cu);
	if (kw(0xAE7F) > 0x752F) spas_bgnd(0x7CDB93u);
	ksl(0xAE77, (uint32_t)(int32_t)((uint32_t)(uint16_t)(kw(0xAE7D) + kw(0xAE7B)) << 16 | 0) / 200);
	l = f3_8f80((int32_t)udiv32((uint32_t)mul32(kw(0xAE7F), 0xF56E), kw(0xAE7B) * 10));
	ksw(0xAE75, l);
	ksw(0xAE73, (int32_t)l >> 16);
	l2 = f3_8f80((int32_t)udiv32((uint32_t)mul32(kw(0xAE7F), 0xF56E), kw(0xAE7D) * 10));
	ksw(0xAE71, l2);
	ksw(0xAE6F, (int32_t)l2 >> 16);
	l3 = f3_8f0e(add32(kl(0xAE73), (int32_t)l2));
	ksw(0xAE6D, l3);
	ksw(0xAE6B, (int32_t)l3 >> 16);
	k2 = 0;
	k3 = 0;
	for (;;) {
		ksb(0xAE5B + k3, 0);
		ksb(0xAE4B + k3, 0);
		ksb(0xAE1B + k3, 0);
		ksw(0xAE2B + k3 * 2, 0);
		ksw(0xADF7 + k3 * 2, 0);
		ksb(0xADC7 + k2, 0);
		ksw(0xADD7 + k2 * 2, 0);
		ksl(0xAD85 + k2 * 4, 0);
		ksl(0xAD45 + k2 * 4, 0);
		ksl(0xAD05 + k2 * 4, 0);
		ksl(0xACC5 + k2 * 4, 0);
		ksl(0xAC85 + k2 * 4, 0);
		k2++;
		if (k2 >= 16) break;
		k3 = k2;
	}
	ksb(0x26F9, 0);
	ksb(0x26F8, 0);
	ksb(0x26F7, 0);
	ksb(0x26F6, 0);
	ksw(0xAE19, 0);
	ksb(0x26F5, 0);
	ksb(0x26F4, 0);
	ksw(0xADC5, 0);
	if (kb(0xAE81) == 0) k4 = 3;
	else k4 = 0;
	ksb(0xAC83, k4);
	ksw(0xAC6F, 0);
	ksl(0xAC7F, 0);
	ksl(0xAC6B, 0);
	ksl(0xAC67, 0);
	ksw(0xAC65, 0);
	ksl(0xAC75, 0);
	ksb(0xAC84, 1);
	ksb(0xAE18, 1);
	ksb(0xAE17, 0);
}

/* F3:9D27 */
void f3_9d27(uint16_t a)
{
	uint8_t k;
	if (kb(0xAC84) == 0) spas_bgnd(0x7CDD2Eu);
	ksb(0x26F6, kb(0x26F7));
	k = kb(0x26F6);
	for (;;) {
		if (k == kb(0x26F9)) {
			ksw(0xAC6F, 0);
			return;
		}
		if (!f3_8fb6(kw(0xAE2B + kb(0x26F7) * 2) - 1, a)) {
			ksw(0xAC6F, 0);
			return;
		}
		f3_97bd(kb(0x26F7), kw(0xAE2B + kb(0x26F7) * 2));
		f3_8fea(km(0x26F7));
		k = kb(0x26F7);
	}
}
