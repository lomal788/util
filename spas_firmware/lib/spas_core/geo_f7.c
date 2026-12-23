/* 탐지와 조향이 같이 쓰는 함수: 원본 F7 의 함수 21개 (F7:9B0C–F7:BCC4). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F7:9B0C */
int32_t f7_9b0c(int32_t a, uint32_t b)
{
	int32_t l;
	uint16_t n1, n2;
	if (b >> 16 != 0 || (uint16_t)b != 0) {
		l = div32(a, (int32_t)b);
	} else {
		if ((a >> 16) >> 8 >= 0) {
			n1 = -1;
			n2 = 0x7FFF;
		} else {
			n1 = ((uint16_t)b >> 8) << 8;
			n2 = 128 << 8 | (uint8_t)n1;
		}
		l = (int32_t)((uint32_t)n2 << 16 | n1);
	}
	return (uint32_t)l;
}

/* F7:9C4F */
int32_t f7_9c4f(uint32_t a, uint32_t b)
{
	uint32_t l;
	if (b >> 16 != 0 || (uint16_t)b != 0) {
		l = udiv32(a, b);
		if (l < 0xFFFFFFFFu && b <= (uint32_t)shl32((int32_t)umod32(a, b), 1)) {
			l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | (uint16_t)((uint16_t)l + 1));
			if ((uint16_t)l == 0) l = (uint32_t)(int32_t)((uint32_t)(uint16_t)((l >> 16) + 1) << 16 | (uint16_t)l);
		}
	} else {
		l = 0xFFFFFFFFu;
	}
	return l;
}

/* F7:9CA8 */
uint16_t f7_9ca8(int32_t a, uint16_t b, uint16_t c)
{
	int32_t l;
	uint16_t n1;
	l = f7_9b0c(a, (int32_t)((uint32_t)b << 16 | c));
	if (l > -0x8000) {
		if (l < 0x7FFF) n1 = l;
		else n1 = 0x7FFF;
	} else {
		n1 = 0x8000;
	}
	return n1;
}

/* F7:A017 */
void f7_a017(uint16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t b)
{
	uint16_t n1;
	b16s(p2, 0);
	if (b != 0) b16s(p3, b - 1);
	else b16s(p3, 0);
	if (b16(p + (uint16_t)(b16(p2) * 2)) < a) {
		if (a < b16(p + (uint16_t)(b16(p3) * 2))) {
			for (;;) {
				if ((uint16_t)(b16(p3) - b16(p2)) <= 1) return;
				n1 = (uint16_t)(b16(p3) + b16(p2)) >> 1;
				if (b16(p + (uint16_t)(n1 * 2)) <= a) b16s(p2, n1);
				else b16s(p3, n1);
			}
		}
		b16s(p2, b16(p3));
	} else {
		b16s(p3, 0);
	}
}

/* F7:A0F1 */
uint16_t f7_a0f1(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e)
{
	int32_t l2;
	uint16_t n1, n2, n3, n4, n5, n6;
	uint32_t l, l3;
	uint8_t k;
	l = d;
	if (b < c && b <= a) {
		n1 = c - b;
		n2 = a - b;
		if (e <= d) {
			l2 = d - e;
			k = 0;
		} else {
			l2 = e - d;
			k = 1;
		}
		l3 = f7_9c4f(mul32(n2, l2), n1);
		if (k == 0) {
			n5 = l;
			l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | (uint16_t)((uint16_t)l - (uint16_t)l3));
			n4 = sub32((int32_t)((uint32_t)(l >> 16) << 16 | n5), (int32_t)l3) >> 16;
		} else {
			n3 = l;
			l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | (uint16_t)((uint16_t)l + (uint16_t)l3));
			n4 = add32((int32_t)((uint32_t)(l >> 16) << 16 | n3), (int32_t)l3) >> 16;
		}
		l = (uint32_t)(int32_t)((uint32_t)n4 << 16 | (uint16_t)l);
	}
	if (l >> 16 != 0 || (uint16_t)l != 0) {
		if (l < 0xFFFF) n6 = l;
		else n6 = -1;
	} else {
		n6 = l;
	}
	return n6;
}

/* F7:A1ED */
uint16_t f7_a1ed(uint16_t a, uint8_t *p, uint8_t *p2, uint16_t b)
{
	uint8_t f[6];
	b32s(f, 0);
	f7_a017(a, p, f, f + 2, b);
	return f7_a0f1(a, b16(p + (uint16_t)(b16(f) * 2)), b16(p + (uint16_t)(b16(f + 2) * 2)), b16(p2 + (uint16_t)(b16(f) * 2)), b16(p2 + (uint16_t)(b16(f + 2) * 2)));
}

/* F7:A247 */
uint16_t f7_a247(uint32_t a)
{
	return isqrt32(a);
}

/* F7:A357 */
uint16_t f7_a357(uint16_t a)
{
	uint16_t n1, n2;
	n1 = a & 0x3FFF;
	n2 = (n1 & 0x8000) << 8 | ((uint16_t)(n1 * 2) >> 8);
	return b16(geo_rom(0x74F9 + (uint16_t)(n2 * 2))) + (int16_t)(((uint8_t)n1 & 0x7F) * (int16_t)((int16_t)b16(geo_rom(0x74FB + (uint16_t)(n2 * 2))) - (int16_t)b16(geo_rom(0x74F9 + (uint16_t)(n2 * 2))))) / 128;
}

/* F7:A398 */
uint16_t f7_a398(uint16_t a)
{
	uint16_t n1, n2, n3, n4;
	n1 = 1;
	if (!((a >> 8) & 0x80)) {
		n2 = a;
	} else {
		n1 = -1;
		n2 = ((a >> 8) & 0x7F) << 8 | (uint8_t)a;
	}
	if (n2 != 0x4000) {
		if (n2 <= 0x4000) n4 = n2;
		else n4 = -0x8000 - a;
		n3 = f7_a357(n4);
	} else {
		n3 = 0x4000;
	}
	return (int16_t)n3 * (int16_t)n1;
}

/* F7:A3D1 */
uint16_t f7_a3d1(uint16_t a)
{
	uint16_t n1, n2, n3, n4, n5;
	n1 = 1;
	if (a != 0) {
		if (a >= 0x4000) {
			if (a == 0x8000) {
				n2 = 0xC000;
				return n2;
			}
			if (a >= 0x8000) {
				if (a >= 0xC000) {
					n3 = a + 0x4000;
					goto L1;
				}
				n4 = -0x4000 - a;
			} else {
				n4 = a + 0xC000;
			}
			n1 = -1;
			n5 = n4;
			goto L2;
		}
		n3 = 0x4000 - a;
L1:;
		n5 = n3;
L2:;
		n2 = (int16_t)f7_a357(n5) * (int16_t)n1;
	} else {
		n2 = 0x4000;
	}
	return n2;
}

/* F7:A425 */
uint16_t f7_a425(uint16_t a)
{
	uint16_t n1, n2, n3, n4;
	uint8_t k, k2;
	n1 = 1;
	if (a > 0x4000) {
		if (a > 0x8000) {
			if (a <= 0xC000) {
				k2 = (uint16_t)(a + 0x8000) >> 8;
				goto L1;
			}
			k = 0;
		} else {
			k = 128;
		}
		n2 = (k << 8) - a;
		n1 = -1;
		goto L2;
	}
	k2 = a >> 8;
L1:;
	n2 = k2 << 8 | (uint8_t)a;
L2:;
	if (n2 >= 8192) {
		n4 = f7_a1ed((0x4000 - n2) * 2, geo_rom(0x75FB), geo_rom(0x7767), 91);
		n3 = f7_9ca8(0x2000000, ((uint16_t)((int16_t)n4 >> 8) >> 8) << 8 | ((uint16_t)((int16_t)n4 >> 8) >> 8), n4);
	} else {
		n3 = (int16_t)f7_a1ed(n2 * 2, geo_rom(0x75FB), geo_rom(0x7767), 91) >> 5;
	}
	return (int16_t)n3 * (int16_t)n1;
}

/* F7:A4AD */
uint16_t f7_a4ad(uint16_t a)
{
	int16_t n4;
	uint16_t n1, n2, n3;
	if ((int16_t)a >> 8 >= 0) {
		n1 = a;
	} else if (a != 0x8000) n1 = -((int16_t)a);
	else n1 = 0x7FFF;
	n2 = n1;
	if (n1 >= 1024) n3 = 0x4000 - ((int16_t)f7_a1ed(f7_9ca8(0x2000000, 0, n1), geo_rom(0x7767), geo_rom(0x75FB), 91) >> 1);
	else n3 = (int16_t)f7_a1ed(n2 << 5, geo_rom(0x7767), geo_rom(0x75FB), 91) >> 1;
	n4 = n3;
	if ((int16_t)a >> 8 < 0) n4 = -n4;
	return n4;
}

/* F7:ABAC */
void f7_abac(void)
{
	uint16_t n1;
	uint8_t *q1;
	q1 = km(0x330C);
	n1 = 60;
	for (;;) {
		b16s(q1, 0);
		if (n1 == 1) break;
		q1 += 2;
		n1--;
	}
	ksb(0x330B, 0);
	kclr(0xBB55, 0x01);
}

/* F7:ABCC */
void f7_abcc(void)
{
	uint16_t n1;
	uint8_t *q1;
	q1 = km(0x3293);
	n1 = 60;
	for (;;) {
		b16s(q1, 0);
		if (n1 == 1) break;
		q1 += 2;
		n1--;
	}
	ksb(0x3292, 0);
	kclr(0xBB55, 0x02);
}

/* F7:ABEC */
void f7_abec(uint8_t a, uint8_t b)
{
	uint16_t n1, n2;
	uint8_t *q1, *q2, *q3;
	if (b < 2) {
		if (a != 0) {
			if (a != 1) {
				spas_bgnd(0x7DEC2Eu);
				return;
			}
			q3 = km(0x31A0 + b * 121);
			n2 = 60;
			for (;;) {
				b16s(q3, 0);
				if (n2 == 1) break;
				q3 += 2;
				n2--;
			}
			q2 = q3 + 2;
		} else {
			q1 = km(0x30AE + b * 121);
			n1 = 60;
			for (;;) {
				b16s(q1, 0);
				if (n1 == 1) break;
				q1 += 2;
				n1--;
			}
			q2 = q1 + 2;
		}
		q2[0] = 0;
	}
}

/* F7:AC33 */
void f7_ac33(uint8_t a)
{
	if (a != 0) {
		if (a != 1) {
			spas_bgnd(0x7DEC62u);
		} else {
			ksb(0xBB53, a - 1);
			ksb(0xBB51, kb(0xBB53) + 1);
			ksb(0xBB4F, 0);
			ksb(0xBB4D, 0);
		}
	} else {
		ksb(0xBB54, a);
		ksb(0xBB52, kb(0xBB54) + 1);
		ksb(0xBB50, 0);
		ksb(0xBB4E, 0);
	}
	f7_abec(a, 0);
	f7_abec(a, 1);
}

/* F7:AC7A */
uint8_t *f7_ac7a(void)
{
	return km(0x330C);
}

/* F7:AC7E */
uint8_t *f7_ac7e(void)
{
	return km(0x3293);
}

/* F7:BCAB */
uint8_t f7_bcab(void)
{
	uint8_t k;
	k = 0;
	if (kb(0xBB60) & 8) k = 1;
	return k;
}

/* F7:BCBF */
uint8_t f7_bcbf(void)
{
	return f4_a289();
}

/* F7:BCC4 */
uint8_t f7_bcc4(void)
{
	return f4_9e81();
}
