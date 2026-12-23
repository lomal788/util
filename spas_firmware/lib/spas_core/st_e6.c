/* 조향 경로와 조향각: 원본 E6 의 함수 73개 (E6:8077–E6:BF25). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* E6:8077 */
void e6_8077(void)
{
	int16_t n1, n2, n3, n4, n5, n6;
	n1 = kw(0x1BD0);
	n2 = kw(0x1BCE);
	n3 = kw(0x1B39);
	n4 = kw(0x1B37);
	n5 = (n1 * (int16_t)kw(0x1BCA) - n2 * (int16_t)kw(0x1BC8)) / 0x4000 - kw(0x1B50);
	n6 = (n3 * (int16_t)kw(0x1B54) - n4 * (int16_t)kw(0x1B52)) / 0x4000 - kw(0x1B50);
	ksw(0x1B4C, -((int16_t)div32(n1 * n6 - n3 * n5, (n1 * n4 - n3 * n2) / 0x4000)));
	ksw(0x1B4E, -((int16_t)div32(n4 * n5 - n2 * n6, (n2 * n3 - n4 * n1) / 0x4000)));
}

/* E6:8195 */
void e6_8195(void)
{
	uint8_t f[6];
	int16_t n1, n3, n5, n6, n12, n14;
	int32_t l;
	uint16_t n2, n4, n7, n8, n9, n10, n11, n13;
	uint32_t l2, l3, l4, l5;
	n1 = kw(0x1BEC);
	n2 = kw(0x1BF0);
	n3 = kw(kw(0x1B2F) + 19);
	n4 = kw(0x1BFA);
	b16s(f + 4, (int16_t)n2 * (int16_t)n2);
	b16s(f + 2, (int16_t)n2 * (int16_t)n2 >> 16);
	l = add32((int16_t)(n1 / 2 + (int16_t)kw(0x1BF4)) * (int16_t)(n1 / 2 + (int16_t)kw(0x1BF4)), b32(f + 2));
	if ((int16_t)((int16_t)kw(0x1B4C) + n3 - (int16_t)kw(0x1BF8)) * (int16_t)((int16_t)kw(0x1B4C) + n3 - (int16_t)kw(0x1BF8)) < l) {
		n6 = f7_a247(l);
		n7 = kw(0x1B4C) + n3 - kw(0x1BF8);
		b32s(f + 2, n6);
		n8 = f7_a61d(div32((int32_t)((uint32_t)n7 << 16 | 0), b32(f + 2)) / 4);
		l2 = (uint32_t)(int16_t)(n1 / 2 + (int16_t)kw(0x1BF4));
		b16s(f + 4, n1 / 2 + kw(0x1BF4));
		b16s(f + 2, (int32_t)l2 >> 16);
		n9 = f7_a4ad(div32((int32_t)((uint32_t)n2 << 16 | 0), b32(f + 2)) / 64);
		l3 = (uint32_t)(int16_t)kw(0x1BF4);
		b16s(f + 4, kw(0x1BF4));
		b16s(f + 2, (int32_t)l3 >> 16);
		n10 = (int32_t)((uint32_t)((uint32_t)shl32(div32((int32_t)((uint32_t)n4 << 16 | 0), b32(f + 2)), 13) >> 16) << 16 | ((uint8_t)((uint8_t)div32((int32_t)((uint32_t)n4 << 16 | 0), b32(f + 2)) << 5) << 8)) / 0xC910;
		ksw(0x1B56, n8 - n9 - n10);
		b16s(f + 4, n1 / 2);
		l4 = (uint32_t)(int16_t)((int16_t)kw(0x1BF4) - (int16_t)b16(f + 4));
		b16s(f + 2, kw(0x1BF4) - b16(f + 4));
		b16s(f, (int32_t)l4 >> 16);
		n11 = f7_a4ad(div32((int32_t)((uint32_t)n2 << 16 | 0), b32(f)) / 64);
		n12 = kw(0x1BF8) - n3;
		if ((int16_t)((int16_t)kw(0x1BD2) - (int16_t)kw(0x1B4E)) <= 500) goto L1;
		b16s(f + 4, n10 + n11);
		l5 = (uint32_t)(int16_t)((int16_t)kw(0x1BD2) - (int16_t)kw(0x1B4E));
		b16s(f + 2, kw(0x1BD2) - kw(0x1B4E));
		b16s(f, (int32_t)l5 >> 16);
		n13 = f7_a4ad(div32((int16_t)((int16_t)kw(0x1B4C) - n12) * 1024, b32(f)));
		n14 = n13 - b16(f + 4);
		if (n14 <= (int16_t)kw(0x1B56)) goto L1;
		n5 = n14;
	} else {
		n5 = 0x4000;
	}
	ksw(0x1B56, n5);
L1:;
	ksw(0x1B37, f7_a398(kw(0x1B56)));
	ksw(0x1B39, f7_a3d1(kw(0x1B56)));
	b16s(f + 4, kw(0x1BF4) * (int16_t)kw(0x1B37) / 0x4000);
	ksw(0x1B52, kw(0x1B4C) - b16(f + 4));
	ksw(0x1B54, kw(0x1BF4) * (int16_t)kw(0x1B39) / 0x4000 + kw(0x1B4E));
}

/* E6:834B */
uint8_t e6_834b(void)
{
	uint8_t k;
	k = 1;
	if (!e6_96d6(km(0x1B4C), kw(0x1BEA) - kw(0x1BF0), kw(0x1B4A), kw(0x1B56))) k = 0;
	if (k == 1 && kb(0x1B45) != 1 && kb(0x1B45) != 3 && kb(0x1B45) != 4 && kb(0x1B45) != 2) {
		if (!e6_96d6(km(0x1B7C), kw(0x1BEA) - kw(0x1BF0), kw(0x1B74), 0x4000)) k = 0;
		if (!e6_96d6(km(0x1B7C), kw(0x1BEA) - kw(0x1BF0), kw(0x1B74), kw(0x1B74))) k = 0;
	}
	return k;
}

/* E6:83C1 */
uint8_t e6_83c1(uint8_t *p)
{
	int16_t n1;
	uint16_t n2, n3, n4;
	uint8_t k;
	ksw(0x1B68, kw(0x1B56));
	ksw(0x1B6E, kw(0x1BF4));
	ksw(0x1B80, kw(0x1B6E));
	n1 = e6_96b9(kw(0x1B3F) - b16(p), kw(0x1B41) - b16(p + 2), kw(0x1B37), -((int16_t)kw(0x1B39))) / 0x4000;
	if (n1 < (int16_t)kw(0x1BF4)) {
		ksw(0x1B33, div32((int16_t)((int16_t)kw(0x1BF4) + n1) * 0x4000, (int16_t)((int16_t)kw(0x1BF4) * 2)));
		n2 = f7_a61d(kw(0x1B33));
		ksw(0x1B74, 0x4000 - n2 + kw(0x1B56));
		ksw(0x1B35, f7_a3d1(kw(0x1B74)));
		ksw(0x1B33, f7_a398(kw(0x1B74)));
		ksw(0x1B7C, kw(0x1B3F));
		ksw(0x1B7E, kw(0x1B41));
	} else {
		ksw(0x1B33, kw(0x1B37));
		ksw(0x1B35, kw(0x1B39));
		ksw(0x1B74, kw(0x1B56));
		ksw(0x1B7C, kw(0x1B3F));
		ksw(0x1B7E, (int16_t)div32((int16_t)(n1 - (int16_t)kw(0x1BF4)) * 0x4000, (int16_t)kw(0x1B35)) + kw(0x1B41));
	}
	n3 = kw(0x1BF4) * (int16_t)kw(0x1B33) / 0x4000;
	ksw(0x1B70, kw(0x1B7C) - n3);
	ksw(0x1B6A, kw(0x1B70) - n3);
	ksw(0x1B64, kw(0x1BF4) * (int16_t)kw(0x1B37) / 0x4000 + kw(0x1B6A));
	n4 = kw(0x1BF4) * (int16_t)kw(0x1B35) / 0x4000;
	ksw(0x1B72, n4 + kw(0x1B7E));
	ksw(0x1B6C, kw(0x1B72) + n4);
	ksw(0x1B66, kw(0x1B6C) - kw(0x1BF4) * (int16_t)kw(0x1B39) / 0x4000);
	ksw(0x1B76, kw(0x1B70));
	ksw(0x1B78, kw(0x1B72));
	ksw(0x1B7A, kw(0x1B74));
	if ((int16_t)b16(p) <= (int16_t)kw(0x1B64) || kw(0x1B64) == kw(0x1B70)) k = 1;
	else k = 0;
	return k;
}

/* E6:8523 */
uint8_t e6_8523(uint8_t *p, uint8_t *p2)
{
	int16_t n1, n2, n3, n4, n6;
	uint16_t n5;
	uint8_t k;
	n1 = kw(0x1BCE);
	n2 = kw(0x1BD0);
	n3 = kw(0x1B31);
	n4 = kw(0x1BC8);
	n5 = kw(0x1BCA);
	n6 = kw(0x1BF4);
	b16s(p2, kw(0x1B3F));
	b16s(p, b16(p2) - n6 * n1 / 0x4000);
	b16s(p + 2, n5 - n3 * (int16_t)(n4 - (int16_t)b16(p)) / 1024);
	b16s(p2 + 2, b16(p + 2) - n6 * n2 / 0x4000);
	if ((int16_t)b16(p2 + 2) < (int16_t)kw(0x1B41)) k = 0;
	else k = 1;
	return k;
}

/* E6:85A7 */
uint8_t e6_85a7(void)
{
	uint8_t k;
	if (add32((int16_t)kw(0x1B4C) * (int16_t)kw(0x1B4C), (int16_t)kw(0x1B4E) * (int16_t)kw(0x1B4E)) < mul32((int16_t)kw(0x1B50) - (int16_t)kw(0x1BC4), (int16_t)kw(0x1B50) - (int16_t)kw(0x1BC4)) || ((int64_t)((int16_t)kw(0x1B4E) * (int16_t)kw(0x1B37)) + (int64_t)((int16_t)kw(0x1B4C) * (int16_t)kw(0x1B39)) > 0 && (int16_t)kw(0x1BC4) * 0x4000 < (int16_t)kw(0x1B54) * (int16_t)kw(0x1B39) - (int16_t)kw(0x1B52) * (int16_t)kw(0x1B37))) k = 1;
	else k = 0;
	return k;
}

/* E6:8651 */
uint16_t e6_8651(int16_t a)
{
	int16_t n1, n2;
	int32_t l, l2, l3;
	uint16_t n3;
	n1 = kw(0x1BC8) - a * (int16_t)kw(0x1BD0) / 0x4000;
	n2 = kw(0x1BCA) - a * (int16_t)kw(0x1BCE) / 0x4000;
	n3 = kw(0x1BCC);
	l = sub32((int16_t)kw(0x1B37) * (n1 - (int16_t)kw(0x1B52)), (int16_t)kw(0x1B39) * (n2 - (int16_t)kw(0x1B54)));
	l2 = sub32((int16_t)kw(0x1BCE) * ((int16_t)kw(0x1B52) - n1), (int16_t)kw(0x1BD0) * ((int16_t)kw(0x1B54) - n2));
	if (l2 < l) l = l2;
	if (n3 != kw(0x1B56)) {
		l3 = div32(l, 0x4000 - (int16_t)f7_a3d1(n3 - kw(0x1B56)));
		if (l3 > 0x7FFF) {
			l3 = 0x7FFF;
			return l3;
		}
		if ((l3 >> 16) >> 8 >= 0) return l3;
	}
	l3 = 0;
	return l3;
}

/* E6:87B8 */
uint16_t e6_87b8(int16_t a)
{
	int16_t n3;
	int32_t l;
	uint16_t n1, n2;
	n1 = kw(0x1BC8) - a * (int16_t)kw(0x1BD0) / 0x4000;
	n2 = kw(0x1B82);
	n3 = kw(0x1BCE);
	if (n3 != 0x4000) {
		l = div32((int32_t)((uint32_t)(uint16_t)(n1 - n2) << 16 | 0), (int16_t)(0x4000 - n3)) / 4;
		if (l > 0x7FFF) {
			l = 0x7FFF;
			return l;
		}
		if ((l >> 16) >> 8 >= 0) return l;
	}
	l = 0;
	return l;
}

/* E6:882D */
uint16_t e6_882d(void)
{
	int16_t n1, n2, n6, n7, n8, n13;
	int32_t l, l4, l5, l6;
	uint16_t n3, n4, n5, n9, n10, n11, n12, n14;
	uint32_t l2, l3;
	n1 = f7_a425(kw(0x1BCC));
	if (kw(0x1B56) != 0x4000) {
		n3 = f7_a425(kw(0x1B56));
		l = (int32_t)((uint32_t)(((uint16_t)((int16_t)n3 >> 8) >> 8) << 8 | ((uint16_t)((int16_t)n3 >> 8) >> 8)) << 16 | n3);
		l2 = (uint32_t)(int16_t)kw(0x1BCA);
		n2 = div32(add32(sub32((int32_t)((uint32_t)((uint32_t)shl32(sub32((int16_t)kw(0x1B54), (int32_t)l2), 10) >> 16) << 16 | ((uint8_t)((kb(0x1B55) - (uint8_t)l2) * 4) << 8)), mul32((int16_t)kw(0x1B52), l)), (int16_t)kw(0x1BC8) * n1), sub32(n1, l));
	} else {
		n2 = kw(0x1B52);
	}
	n4 = (kw(0x1B56) >> 1) + ((uint16_t)(kw(0x1BCC) + 0x8000) >> 1) + 0x8000;
	n5 = kw(0x1B56) - n4 + 0x8000;
	n6 = kw(0x1BD4) - (n1 * (int16_t)(n2 - (int16_t)kw(0x1BC8)) / 1024 + kw(0x1BCA));
	n7 = f7_a398(n4);
	n8 = -((int16_t)div32((int16_t)f7_a398(n5) * 1024, n7));
	n9 = f7_a247(add32((int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)) * (int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)), mul32(n8 * n6 / 1024 + (int16_t)kw(0x1BEC) / 2, n8 * n6 / 1024 + (int16_t)kw(0x1BEC) / 2)));
	l3 = (uint32_t)((int16_t)kw(0x1BEC) / 2);
	n10 = f7_a4ad(div32((int32_t)((uint32_t)((uint32_t)shl32(add32(n8 * n6 / 1024, (int32_t)l3), 10) >> 16) << 16 | ((uint8_t)((n8 * n6 / 1024 + (uint8_t)l3) * 4) << 8)), (int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0))));
	l4 = shl32(n8 * (int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)), 4);
	l5 = n9 * 0x4000;
	if ((l4 >> 16) >> 8 < 0) l6 = sub32(0, l4);
	else l6 = l4;
	if (l5 < l6) {
		n14 = 0x7FFF;
	} else {
		n11 = f7_a61d(div32(l4, n9));
		n12 = (int16_t)kw(0x1BEC) / 2;
		n13 = f7_a425(n11 - n10 + 0x4000);
		n14 = (int16_t)div32((int16_t)((int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)) * 1024, n13) - n12;
	}
	return n14;
}

/* E6:8A83 */
uint16_t e6_8a83(void)
{
	uint8_t f[6];
	int16_t n2, n3, n6, n7, n8, n11;
	uint16_t n1, n4, n5, n9, n10, n12;
	uint32_t l, l2, l3, l4;
	if ((int16_t)kw(0x1BCC) < (int16_t)kw(0x1B56)) {
		l = (uint32_t)((int16_t)kw(0x1BCE) * (int16_t)kw(0x1BC8));
		b16s(f + 4, (int16_t)kw(0x1BCE) * (int16_t)kw(0x1BC8));
		b16s(f + 2, (int32_t)l >> 16);
		n2 = sub32((int16_t)kw(0x1BD0) * (int16_t)kw(0x1BCA), b32(f + 2)) / 0x4000 - kw(0x1BC4);
		l2 = (uint32_t)((int16_t)kw(0x1B37) * (int16_t)kw(0x1B52));
		b16s(f + 4, (int16_t)kw(0x1B37) * (int16_t)kw(0x1B52));
		b16s(f + 2, (int32_t)l2 >> 16);
		n3 = sub32((int16_t)kw(0x1B39) * (int16_t)kw(0x1B54), b32(f + 2)) / 0x4000 - kw(0x1BC4);
		if (n3 < 0 || n2 >> 8 < 0) {
			n4 = 1;
			return n4;
		}
		n5 = -((uint16_t)(kw(0x1B56) - kw(0x1BCC)) >> 1);
		n6 = f7_a3d1(n5);
		n7 = f7_a398(n5);
		if (n3 < n2) {
			n8 = n3;
			n3 = n2;
			n2 = n8;
		}
		if (n3 != 0) {
			b32s(f + 2, n3);
			n9 = udiv32((uint32_t)(n2 * 0x4000), (uint32_t)b32(f + 2));
			b16s(f + 4, (uint16_t)(n9 + 0x4000) * n7 / 0x4000);
			b16s(f + 2, (uint16_t)(n9 + 0x4000) * n7 / 0x4000 >> 16);
			l3 = (uint32_t)mul32((uint16_t)(n9 + 0x4000) * n7 / 0x4000, b32(f + 2));
			b16s(f, (int16_t)((uint16_t)(n9 + 0x4000) * n7 / 0x4000) * (int16_t)b16(f + 4));
			n10 = f7_a247(add32(mul32((uint16_t)(0x4000 - n9) * n6 / 0x4000, (uint16_t)(0x4000 - n9) * n6 / 0x4000), (int32_t)((uint32_t)(l3 >> 16) << 16 | b16(f))));
			n11 = f7_a3d1(n5);
			b32s(f + 2, n10);
			b16s(f, f7_a61d(div32((uint16_t)(0x4000 - n9) * n11, b32(f + 2))));
			n12 = 0x4000 - b16(f);
			b32s(f + 2, n10);
			b16s(f, f7_a61d(div32((uint16_t)(0x4000 - n9) * 0x4000, b32(f + 2))));
			b16s(f + 4, f7_a3d1(n5 - (n12 + b16(f)) + 0x4000));
			l4 = (uint32_t)(int16_t)(0x4000 - (int16_t)b16(f + 4));
			b16s(f + 2, 0x4000 - b16(f + 4));
			b16s(f, (int32_t)l4 >> 16);
			n1 = (int16_t)div32(n3 * 0x4000, b32(f)) + kw(0x1BC4);
		} else {
			n1 = kw(0x1BC4);
		}
	} else {
		n1 = 1;
	}
	n4 = n1;
	return n4;
}

/* E6:8C45 */
uint8_t e6_8c45(void)
{
	uint8_t k, k2, k3;
	k = e6_97c2();
	if (kb(0x1BDF) != 2) {
		if ((int16_t)kw(0x1C10) <= (int16_t)kw(0x1BCC)) goto L1;
	} else if (kb(0x1B85) == 1 && (int16_t)kw(0x1C10) <= (int16_t)kw(0x1BCC)) goto L1;
	k2 = 1;
	goto L2;
L1:;
	k2 = 0;
L2:;
	if (k == 0 || k2 == 0) k3 = 0;
	else k3 = 1;
	return k3;
}

/* E6:8C7E */
uint8_t e6_8c7e(void)
{
	int16_t n2;
	uint16_t n1;
	uint8_t k;
	n1 = f7_a3d1(kw(0x1C26));
	n2 = f7_a398(kw(0x1C26));
	if (e6_96b9(kw(0x1BC8) - kw(0x1C24), kw(0x1BCA), -n2, n1) >> 16 < 0) k = 0;
	else k = 1;
	return k;
}

/* E6:8CB2 */
void e6_8cb2(uint8_t *p)
{
	int16_t n1, n2, n5, n7, n8, n9, n10, n11, n12;
	int32_t l;
	uint16_t n3, n4, n6;
	if ((int16_t)-((int16_t)(((int16_t)kw(0x1BCE) * (int16_t)((int16_t)kw(0x1B46) - (int16_t)b16(p)) - (int16_t)kw(0x1BD0) * (int16_t)((int16_t)kw(0x1B48) - (int16_t)b16(p + 2))) / 0x4000)) <= (int16_t)kw(0x1BF4)) {
		n1 = kw(0x1B4C) - b16(p);
		n2 = kw(0x1B4E) - b16(p + 2);
		l = add32(n1 * n1, (int16_t)((int16_t)kw(0x1B4E) - (int16_t)b16(p + 2)) * n2);
		if (n1 != 0) {
			n4 = f7_a4ad(div32(n2 * 1024, n1));
		} else {
			if (n2 == 0) {
				n3 = 0;
				goto L1;
			}
			n4 = 0x4000;
		}
		n3 = n4;
L1:;
		n5 = f7_a247(sub32(mul32(kw(0x1BF4) * 2, kw(0x1BF4) * 2), l / 4));
		n6 = 0x4000 - f7_a61d(div32(n5 * 0x4000, (uint16_t)(kw(0x1BF4) * 2)));
		n7 = f7_a398(n3);
		ksw(0x1B6A, (int16_t)((int16_t)b16(p) + (int16_t)kw(0x1B4C)) / 2 - n7 * n5 / 0x4000);
		n8 = f7_a3d1(n3);
		ksw(0x1B6C, (int16_t)((int16_t)b16(p + 2) + (int16_t)kw(0x1B4E)) / 2 + n8 * n5 / 0x4000);
		ksw(0x1B6E, kw(0x1BF4));
		ksw(0x1B74, n3 + n6);
		n9 = f7_a398(kw(0x1B74));
		ksw(0x1B70, n9 * (int16_t)kw(0x1B6E) / 0x4000 + kw(0x1B6A));
		n10 = f7_a3d1(kw(0x1B74));
		ksw(0x1B72, kw(0x1B6C) - n10 * (int16_t)kw(0x1B6E) / 0x4000);
		ksw(0x1B76, kw(0x1B70));
		ksw(0x1B78, kw(0x1B72));
		ksw(0x1B7A, kw(0x1B74));
		ksw(0x1B68, n3 - n6);
		n11 = f7_a398(kw(0x1B68));
		ksw(0x1B64, n11 * (int16_t)kw(0x1B6E) / 0x4000 + kw(0x1B6A));
		n12 = f7_a3d1(kw(0x1B68));
		ksw(0x1B66, kw(0x1B6C) - n12 * (int16_t)kw(0x1B6E) / 0x4000);
		ksw(0x1B7C, b16(p));
		ksw(0x1B7E, b16(p + 2));
		ksw(0x1B80, kw(0x1BF4));
		if ((int16_t)kw(0x1B64) < (int16_t)kw(0x1B46)) ksb(0x1B44, 1);
	} else {
		ksw(0x1B7E, kw(0x1B4E));
		ksw(0x1B80, kw(0x1B50));
		ksw(0x1B7C, kw(0x1B80) + kw(0x1B82));
	}
}

/* E6:8EB4 */
void e6_8eb4(void)
{
	int16_t n3, n5, n6, n8, n9, n12, n14, n16, n18, n19, n20, n21, n22, n23;
	uint16_t n1, n2, n4, n7, n10, n11, n13, n15, n17, n24, n25;
	n1 = kw(0x1B82);
	n2 = -((int16_t)kw(0x1BEA));
	n3 = 0;
	n4 = 0;
	ksb(0x1085, 0);
	n5 = e6_96b9(kw(0x1BC8), kw(0x1BCA), -((int16_t)kw(0x1BCE)), kw(0x1BD0)) / 0x4000;
	if ((int16_t)kw(0x1BC4) <= n5 && n5 < (int16_t)((int16_t)kw(0x1BF4) * 2 - (int16_t)kw(0x1BC4))) {
		n6 = kw(0x1BF4) - kw(0x1BC4);
		n7 = 0x4000 - f7_a61d(div32((int16_t)((int16_t)kw(0x1BF4) - n5) * 0x4000, n6));
		if ((uint16_t)(n7 + kw(0x1BCC)) < 0x4000) n8 = (int16_t)f7_a398(n7) * n6 / 0x4000;
		else n8 = n6;
		n9 = n8;
		n10 = add32((int16_t)kw(0x1BD0) * n9, (int16_t)kw(0x1BCE) * (int16_t)((int16_t)kw(0x1BF4) - n5)) / 0x4000;
		n11 = ((int16_t)kw(0x1BCE) * n9 - (int16_t)kw(0x1BD0) * (int16_t)((int16_t)kw(0x1BF4) - n5)) / 0x4000;
		n12 = n10 - (int16_t)kw(0x1BCE) * kw(0x1BF4) / 0x4000;
		n13 = (int16_t)kw(0x1BD0) * kw(0x1BF4) / 0x4000 + n11;
		n14 = f7_a398(0x4000);
		n15 = n10 - n14 * kw(0x1BF4) / 0x4000;
		n16 = f7_a3d1(0x4000);
		n17 = n16 * kw(0x1BF4) / 0x4000 + n11;
		n18 = f7_a3d1(0x4000);
		n19 = e6_96b9(n15 - n1, n17 - n2, f7_a398(0x4000), -n18) / 0x4000;
		if (n19 > 0) {
			n20 = f7_a398(kw(0x1BCC) + 0xC000);
			if (n20 == 0) n21 = n20;
			else n21 = div32(n19 * 0x4000, n20);
			if ((int16_t)(n21 * (int16_t)kw(0x1BD0) / 0x4000) >= 0) n22 = n21 * (int16_t)kw(0x1BD0) / 0x4000;
			else n22 = -((int16_t)(n21 * (int16_t)kw(0x1BD0) / 0x4000));
			n3 = n22;
			n4 = n22 * (int16_t)kw(0x1B31) / 1024;
			n12 -= n3;
			n13 -= n4;
		}
		if (kb(0x1BDF) != 2) {
			n23 = kw(0x1BC8) - kw(0x1C0A) * (int16_t)kw(0x1BD0) / 0x4000;
			n24 = kw(0x1BCA) - kw(0x1C0A) * (int16_t)kw(0x1BCE) / 0x4000;
		} else {
			n23 = kw(0x1BC8);
			n24 = kw(0x1BCA);
		}
		n25 = n24;
		if (n23 < n12) {
			n3 = n12 - n23 + n3;
			n4 = n13 - n25 + n4;
			n12 = n23;
			n13 = n25;
			ksb(0x1085, 1);
		}
		ksw(0x1B4C, n10 - n3);
		ksw(0x1B4E, n11 - n4);
		ksw(0x1B50, kw(0x1BF4));
		ksw(0x1B46, n12);
		ksw(0x1B48, n13);
		ksw(0x1B4A, kw(0x1BCC));
		ksw(0x1B58, n15 - n3);
		ksw(0x1B5A, n17 - n4);
		ksw(0x1B5C, 0x4000);
	}
}

/* E6:9176 */
void e6_9176(void)
{
	int16_t n2;
	uint16_t n1;
	uint8_t k;
	if (kb(0x1B45) != 1 && kb(0x1B45) != 3 && kb(0x1B45) != 4 && kb(0x1B45) != 2) {
		ksw(0x1B5E, (int16_t)((int16_t)kw(0x1B4C) - (int16_t)kw(0x1B50) + (int16_t)kw(0x1B82)) / 2);
		n1 = f7_a61d(div32((int16_t)((int16_t)kw(0x1B4C) - (int16_t)kw(0x1B5E)) * 0x4000, (int16_t)kw(0x1B50)));
		ksw(0x1B62, n1);
		n2 = f7_a3d1(n1);
		ksw(0x1B60, n2 * (int16_t)kw(0x1B50) / 0x4000 + kw(0x1B4E));
		if ((int16_t)kw(0x1BD4) <= (int16_t)(n2 * (int16_t)kw(0x1B50) / 0x4000 + (int16_t)kw(0x1B60) + (int16_t)kw(0x1BEA) - (int16_t)kw(0x1BF0)) && kb(kw(0x1B2F) + 119) != 0) {
			if (kb(0x1B45) == 6) {
				k = 7;
			} else {
				if (kb(0x1B45) != 9) goto L1;
				k = 10;
			}
			ksb(0x1B45, k);
L1:;
			ksb(0x1084, 1);
			ksw(0x1B5E, kw(0x1B64));
			ksw(0x1B60, kw(0x1B66));
			ksw(0x1B62, kw(0x1B68));
		}
	}
}

/* E6:9238 */
void e6_9238(uint8_t a, uint8_t b, uint16_t c)
{
	uint8_t f[4];
	int16_t n1, n2;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9, k10, k11;
	if (a == 1 && kb(0x1B44) == 0) {
		if (b != 1) {
			ksw(0x1B52, kw(0x1B82));
			ksw(0x1B54, kw(0x1BF0) - kw(0x1BEA));
			ksw(0x1B56, 0x4000);
			ksl(0x1B37, 0x40000000);
			ksw(0x1B64, kw(0x1B52));
			ksw(0x1B66, kw(0x1B54));
			ksw(0x1B68, kw(0x1B56));
			ksw(0x1B70, kw(0x1B52));
			ksw(0x1B72, kw(0x1B54));
			ksw(0x1B74, kw(0x1B56));
			ksw(0x1B76, kw(0x1B52));
			ksw(0x1B78, kw(0x1B54));
			ksw(0x1B7A, kw(0x1B56));
			ksw(0x1B6E, kw(0x1BF4));
			ksw(0x1B6A, kw(0x1B52) - kw(0x1B6E));
			ksw(0x1B6C, kw(0x1B54));
			ksw(0x1B80, kw(0x1BF4));
			ksw(0x1B7C, kw(0x1B80) + kw(0x1B52));
			ksw(0x1B7E, kw(0x1B54));
			ksb(0x1B45, 2);
			ksw(0x1B5E, kw(0x1B52));
			ksw(0x1B60, kw(0x1B54));
			ksw(0x1B62, kw(0x1B56));
			k6 = 1;
		} else {
			ksw(0x1B52, kw(0x1C18) + kw(0x1B3F));
			ksw(0x1B54, kw(0x1C1A) + kw(0x1B41));
			ksw(0x1B56, kw(0x1C1C));
			ksw(0x1B39, f7_a3d1(kw(0x1B56)));
			ksw(0x1B37, f7_a398(kw(0x1B56)));
			b16s(f, kw(0x1B52));
			b16s(f + 2, kw(0x1B54));
			k = e6_83c1(f);
			if (kb(kw(0x1B2F) + 119) == 1) {
				k2 = e6_96d6(km(0x1B7C), kw(0x1BEA) - kw(0x1BF0) + kw(0x1C06), kw(0x1B74), kw(0x1B74));
				if (k == 0 || k2 == 0) k3 = 0;
				else k3 = 1;
				k4 = e6_96d6(km(0x1B7C), kw(0x1BEA) - kw(0x1BF0), kw(0x1B74), 0x4000);
				if (k3 == 0 || k4 == 0) k5 = 0;
				else k5 = 1;
				k = k5;
			}
			ksb(0x1B45, 11);
			k6 = k;
		}
		if (k6 == 1) {
			n1 = e6_8651(c);
			if ((int16_t)kw(0x1BF4) < n1) {
				ksw(0x1B68, kw(0x1B56));
				ksw(0x1B6E, kw(0x1BF4));
				ksw(0x1B80, kw(0x1B6E));
				e6_958c(n1, b);
			}
		}
	}
	if (kb(0x1B44) == 0 && b == 1) {
		ksw(0x1B52, kw(0x1C1E) + kw(0x1B3F));
		ksw(0x1B54, kw(0x1C20) + kw(0x1B41));
		ksw(0x1B56, kw(0x1C22));
		ksw(0x1B39, f7_a3d1(kw(0x1B56)));
		ksw(0x1B37, f7_a398(kw(0x1B56)));
		b16s(f, kw(0x1B52));
		b16s(f + 2, kw(0x1B54));
		k7 = e6_83c1(f);
		if (kb(kw(0x1B2F) + 119) == 1) {
			k8 = e6_96d6(km(0x1B7C), kw(0x1BEA) - kw(0x1BF0) + kw(0x1C06), kw(0x1B74), kw(0x1B74));
			if (k7 == 0 || k8 == 0) k9 = 0;
			else k9 = 1;
			k10 = e6_96d6(km(0x1B7C), kw(0x1BEA) - kw(0x1BF0), kw(0x1B74), 0x4000);
			if (k9 == 0 || k10 == 0) k11 = 0;
			else k11 = 1;
			k7 = k11;
		}
		if (k7 == 1) {
			n2 = e6_8651(c);
			if ((int16_t)kw(0x1BF4) < n2) {
				ksw(0x1B68, kw(0x1B56));
				ksw(0x1B6E, kw(0x1BF4));
				ksw(0x1B80, kw(0x1B6E));
				e6_958c(n2, b);
			}
		}
		ksb(0x1B45, 12);
	}
}

/* E6:948B */
void e6_948b(uint8_t a)
{
	uint8_t *q1, *q2;
	if (a == 1) {
		e6_8eb4();
		e6_8cb2(km(0x1B3F));
		if (kb(0x1B44) == 1) ksb(0x1B45, 5);
		e6_8195();
		if ((int16_t)((int16_t)kw(0x1B56) - (int16_t)kw(0x1B68)) >= 0) {
			ksw(0x1B52, kw(0x1B58));
			ksw(0x1B54, kw(0x1B5A));
			ksw(0x1B56, kw(0x1B5C));
			if (kb(0x1BDF) != 2 && (int16_t)((int16_t)kw(0x1B82) - (int16_t)kw(0x1B52)) >= 100) return;
			ksb(0x1B44, 1);
			ksb(0x1B45, 3);
			q1 = km(0x1B5E);
			q2 = km(0x1B52);
		} else {
			e6_8cb2(km(0x1B3B));
			if (kb(0x1B44) == 1) ksb(0x1B45, 8);
			if (kw(0x1B56) < kw(0x1B68)) {
				ksw(0x1B44, 0);
				return;
			}
			q1 = km(0x1B52);
			q2 = km(0x1B58);
		}
		b16s(q1, b16(q2));
		b16s(q1 + 2, b16(q2 + 2));
		b16s(q1 + 4, b16(q2 + 4));
	}
}

/* E6:9523 */
void e6_9523(void)
{
	ksw(0x1B46, kw(0x1B4C) - (int16_t)kw(0x1B50) * (int16_t)kw(0x1BCE) / 0x4000);
	ksw(0x1B48, (int16_t)kw(0x1B50) * (int16_t)kw(0x1BD0) / 0x4000 + kw(0x1B4E));
	ksw(0x1B4A, kw(0x1BCC));
	ksw(0x1B52, kw(0x1B4C) - (int16_t)kw(0x1B50) * (int16_t)kw(0x1B37) / 0x4000);
	ksw(0x1B54, (int16_t)kw(0x1B50) * (int16_t)kw(0x1B39) / 0x4000 + kw(0x1B4E));
}

/* E6:958C */
void e6_958c(int16_t a, uint8_t b)
{
	int16_t n1, n2;
	uint8_t k, k2;
	n1 = a;
	if ((int16_t)kw(0x1BF6) < a) n1 = kw(0x1BF6);
	ksw(0x1B50, n1);
	e6_8077();
	if (!e6_85a7()) n1 = e6_8a83();
	if ((int16_t)kw(0x1BF4) <= n1) {
		ksw(0x1B50, kw(0x1BF4));
		e6_8077();
		if (kb(kw(0x1B2F) + 119) != 1) k = 1;
		else k = e6_96d6(km(0x1B4C), kw(0x1BEA) - kw(0x1BF0), kw(0x1BCC), kw(0x1B56));
		if (k != 1) {
			ksw(0x1B50, n1);
			e6_8077();
			if (kb(kw(0x1B2F) + 119) != 1) k2 = 1;
			else k2 = e6_96d6(km(0x1B4C), kw(0x1BEA) - kw(0x1BF0), kw(0x1BCC), kw(0x1B56));
			if (k2 != 1) {
				if ((int16_t)kw(0x1BCC) <= 0) return;
				n2 = e6_882d();
				if (n2 <= (int16_t)kw(0x1BF4) || n1 <= n2) return;
				ksw(0x1B50, kw(0x1BF4));
				e6_8077();
				goto L1;
			}
			ksw(0x1B50, e6_882d());
			e6_8077();
			if (b == 1) goto L1;
		} else if (b == 1) goto L1;
		ksb(0x1B44, 1);
		ksw(0x1B46, kw(0x1B4C) - (int16_t)kw(0x1B50) * (int16_t)kw(0x1BCE) / 0x4000);
		ksw(0x1B48, (int16_t)kw(0x1B50) * (int16_t)kw(0x1BD0) / 0x4000 + kw(0x1B4E));
		ksw(0x1B4A, kw(0x1BCC));
		ksw(0x1B52, kw(0x1B82));
		ksw(0x1B54, kw(0x1B4E));
		ksw(0x1B56, 0x4000);
		ksl(0x1B37, 0x4000);
		return;
L1:;
		ksb(0x1B44, 1);
		e6_9523();
	}
}

/* E6:96B9 */
int32_t e6_96b9(int16_t a, int16_t b, int16_t c, int16_t d)
{
	return (uint32_t)add32(a * c, b * d);
}

/* E6:96D6 */
uint8_t e6_96d6(uint8_t *p, int16_t a, int16_t b, int16_t c)
{
	int16_t n1, n2, n4;
	uint16_t n3;
	uint8_t k;
	n1 = kw(0x1BD4) - b16(p + 2);
	n2 = f7_a4ad(udiv32((uint32_t)(a * 1024), (uint16_t)((int16_t)kw(0x1BEC) / 2 + b16(p + 4))));
	if (b <= n2) {
		if (n2 <= c) {
			n4 = 0x4000;
			goto L1;
		}
		n3 = n2 - c;
	} else {
		n3 = b - n2;
	}
	n4 = f7_a3d1(n3);
L1:;
	if (n1 * n1 < add32(mul32((int16_t)((int16_t)kw(0x1BEC) / 2 + (int16_t)b16(p + 4)) * n4 / 0x4000, (int16_t)((int16_t)kw(0x1BEC) / 2 + (int16_t)b16(p + 4)) * n4 / 0x4000), mul32(a * n4 / 0x4000, a * n4 / 0x4000))) k = 0;
	else k = 1;
	return k;
}

/* E6:97C2 */
uint8_t e6_97c2(void)
{
	int32_t l;
	uint8_t k;
	l = e6_96b9(kw(0x1BC8), kw(0x1BCA), -((int16_t)kw(0x1BCE)), kw(0x1BD0));
	if ((int16_t)(l / 0x4000) < (int16_t)kw(0x1BC4)) k = 0;
	else k = 1;
	return k;
}

/* E6:97F2 */
void e6_97f2(uint8_t a)
{
	int16_t n2;
	uint16_t n1;
	uint8_t k, k2, k3;
	uint8_t *q1;
	k = a;
	ksb(0x1084, 0);
	if (kb(0x1BDF) != 2 || kb(0x1BC7) != 0) n1 = kw(0x1C0A);
	else n1 = 0;
	e6_9998(km(0x1B44));
	k2 = e6_8c45();
	if (k2 == 1) {
		n2 = e6_87b8(n1);
		if ((int16_t)kw(0x1BF4) <= n2) {
			if (e6_8523(km(0x1B46), km(0x1B4C)) == 1) {
				ksb(0x1B44, 1);
				ksb(0x1B45, 1);
				ksw(0x1B4A, kw(0x1BCC));
				ksw(0x1B52, kw(0x1B82));
				ksw(0x1B54, kw(0x1B4E));
				ksw(0x1B56, 0x4000);
				ksl(0x1B37, 0x40000000);
				ksw(0x1B50, kw(0x1BF4));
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
				ksw(0x1B5E, kw(0x1B52));
				ksw(0x1B60, kw(0x1B54));
				ksw(0x1B62, kw(0x1B56));
				goto L1;
			}
		}
		e6_948b(k);
	}
L1:;
	if (kb(0x1B45) == 3) {
		if (kb(0x1085) != 1) goto L2;
		k3 = 4;
	} else if (kb(0x1B45) == 5) {
		if (kb(0x1085) != 1) goto L2;
		k3 = 6;
	} else {
		if (kb(0x1B45) != 8 || kb(0x1085) != 1) goto L2;
		k3 = 9;
	}
	ksb(0x1B45, k3);
L2:;
	if (kb(0x1B44) == 1) {
		if (kb(kw(0x1B2F) + 119) == 1) {
			if (e6_834b() != 1) {
				if (kb(0x1B45) == 1) k = 0;
				e6_9998(km(0x1B44));
				goto L3;
			}
		}
		e6_9176();
	}
L3:;
	e6_9238(k2, k, n1);
	if (kb(0x1B45) == 11 || kb(0x1B45) == 12) {
		if ((int16_t)kw(0x1B64) <= (int16_t)kw(0x1B52)) q1 = km(0x1B64);
		else q1 = km(0x1B52);
		ksw(0x1B5E, b16(q1));
		ksw(0x1B60, b16(q1 + 2));
		ksw(0x1B62, b16(q1 + 4));
	}
	if (e6_8c7e() == 1 && kb(0x1BDF) == 1 && kb(0x1B45) != 1 && kb(0x1B45) != 3 && kb(0x1B45) != 4 && kb(0x1B45) != 2) e6_9998(km(0x1B44));
	if (kb(0x1B44) == 0) ksb(0x1B45, 0);
}

/* E6:9998 */
void e6_9998(uint8_t *p)
{
	b16s(p, 0);
}

/* E6:999F */
uint8_t e6_999f(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a, uint16_t b)
{
	uint8_t f[49];
	int16_t n2;
	uint16_t n1, n3, n4, n5, n6, n7;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12;
	f[20] = 1;
	n1 = e5_bd5d(a);
	n2 = e5_bd5d(b);
	n3 = 0;
	b32s(f + 6, 0);
	b32s(f + 16, 0);
	n4 = e5_bd83(n1, b16(p2 + 6), 14);
	n5 = e5_bd83(n1, b16(p2 + 8), 14);
	b16s(f, b16(p2) - n5);
	b16s(f + 2, b16(p2 + 2) + n4);
	b16s(f + 4, n1);
	n6 = e5_bd83(n2, b16(p3 + 6), 14);
	n7 = e5_bd83(n2, b16(p3 + 8), 14);
	b16s(f + 10, n7 + b16(p3));
	b16s(f + 12, b16(p3 + 2) - n6);
	b16s(f + 14, -n2);
	if (e5_95de(f + 21, f, f + 10) == 2) {
		b16s(f + 6, b16(f + 35));
		b16s(f + 8, b16(f + 37));
		b16s(f + 16, b16(f + 39));
		b16s(f + 18, b16(f + 41));
		n3 = f7_a525(b16(f + 8) - b16(f + 2), b16(f + 6) - b16(f)) + 0x4000;
		if ((uint16_t)(n3 - b16(p2 + 4)) > 0x8000) f[20] = 0;
		if ((uint16_t)(n3 - b16(p3 + 4)) <= 0x8000) goto L1;
	}
	f[20] = 0;
L1:;
	if (f[20] == 1) {
		p[1] = 3;
		p[0] = 1;
		q1 = p + 2;
		q2 = p2;
		q3 = q1 + 1;
		k = 5;
		for (;;) {
			b16s(q3, b16(q2));
			if (k == 1) break;
			q2 += 2;
			q3 += 2;
			k--;
		}
		b16s(q1 + 11, b16(f + 6));
		b16s(q1 + 13, b16(f + 8));
		b16s(q1 + 17, f7_a3d1(n3));
		b16s(q1 + 19, f7_a398(n3));
		b16s(q1 + 15, n3);
		q1[0] = 2;
		b16s(q1 + 21, b16(f));
		b16s(q1 + 23, b16(f + 2));
		b16s(q1 + 25, b16(f + 4));
		b16s(q1 + 29, e5_9e67(b16(p2 + 4), n3, b16(q1 + 25)));
		b16s(q1 + 27, e5_a56b(b16(q1 + 25)));
		q4 = q1;
		q5 = p + 33;
		q6 = q4 + 11;
		q7 = q5 + 1;
		k2 = 5;
		for (;;) {
			b16s(q7, b16(q6));
			if (k2 == 1) break;
			q6 += 2;
			q7 += 2;
			k2--;
		}
		b16s(q5 + 11, b16(f + 16));
		b16s(q5 + 13, b16(f + 18));
		b16s(q5 + 17, b16(q4 + 17));
		b16s(q5 + 19, b16(q4 + 19));
		b16s(q5 + 15, n3);
		q5[0] = 1;
		b16s(q5 + 29, e5_bd5d(e5_bc9f(b16(q5 + 1), b16(q5 + 3), b16(f + 16), b16(f + 18), b16(q5 + 7), b16(q5 + 9))));
		b32s(q5 + 21, 0);
		b32s(q5 + 25, 0);
		q8 = p + 64;
		q9 = q5 + 11;
		q10 = q8 + 1;
		k3 = 5;
		for (;;) {
			b16s(q10, b16(q9));
			if (k3 == 1) break;
			q9 += 2;
			q10 += 2;
			k3--;
		}
		q11 = p3;
		q12 = q8 + 11;
		k4 = 5;
		for (;;) {
			b16s(q12, b16(q11));
			if (k4 == 1) break;
			q11 += 2;
			q12 += 2;
			k4--;
		}
		q8[0] = 2;
		b16s(q8 + 21, b16(f + 10));
		b16s(q8 + 23, b16(f + 12));
		b16s(q8 + 25, b16(f + 14));
		b16s(q8 + 29, e5_9e67(n3, b16(p3 + 4), b16(q8 + 25)));
		b16s(q8 + 27, e5_a56b(b16(q8 + 25)));
	}
	return f[20];
}

/* E6:9C21 */
uint8_t e6_9c21(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, int16_t b)
{
	uint8_t f[49];
	int16_t n1, n2, n3, n4, n5, n6;
	uint16_t n7, n8, n9, n10, n11;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12;
	f[20] = 1;
	if (a >= 0) {
		n2 = a;
	} else {
		if (a == -0x8000) {
			n1 = 0x7FFF;
			goto L1;
		}
		n2 = -a;
	}
	n1 = n2;
L1:;
	n3 = n1;
	if (b >= 0) {
		n5 = b;
	} else {
		if (b == -0x8000) {
			n4 = 0x7FFF;
			goto L2;
		}
		n5 = -b;
	}
	n4 = n5;
L2:;
	n6 = n4;
	b32s(f + 6, 0);
	b32s(f + 16, 0);
	n7 = 0;
	n8 = e5_bd83(n3, b16(p2 + 6), 14);
	n9 = e5_bd83(n3, b16(p2 + 8), 14);
	b16s(f, n9 + b16(p2));
	b16s(f + 2, b16(p2 + 2) - n8);
	b16s(f + 4, -n3);
	n10 = e5_bd83(n6, b16(p3 + 6), 14);
	n11 = e5_bd83(n6, b16(p3 + 8), 14);
	b16s(f + 10, b16(p3) - n11);
	b16s(f + 12, b16(p3 + 2) + n10);
	b16s(f + 14, n6);
	if (e5_95de(f + 21, f, f + 10) == 2) {
		b16s(f + 6, b16(f + 21));
		b16s(f + 8, b16(f + 23));
		b16s(f + 16, b16(f + 25));
		b16s(f + 18, b16(f + 27));
		n7 = f7_a525(b16(f + 8) - b16(f + 2), b16(f + 6) - b16(f)) + 0xC000;
		if ((uint16_t)(b16(p2 + 4) - n7) > 0x8000) f[20] = 0;
		if ((uint16_t)(b16(p3 + 4) - n7) <= 0x8000) goto L3;
	}
	f[20] = 0;
L3:;
	if (f[20] == 1) {
		p[1] = 3;
		p[0] = 1;
		q1 = p + 2;
		q2 = p2;
		q3 = q1 + 1;
		k = 5;
		for (;;) {
			b16s(q3, b16(q2));
			if (k == 1) break;
			q2 += 2;
			q3 += 2;
			k--;
		}
		b16s(q1 + 11, b16(f + 6));
		b16s(q1 + 13, b16(f + 8));
		b16s(q1 + 17, f7_a3d1(n7));
		b16s(q1 + 19, f7_a398(n7));
		b16s(q1 + 15, n7);
		q1[0] = 2;
		b16s(q1 + 21, b16(f));
		b16s(q1 + 23, b16(f + 2));
		b16s(q1 + 25, b16(f + 4));
		b16s(q1 + 29, e5_9e67(b16(p2 + 4), n7, b16(q1 + 25)));
		b16s(q1 + 27, e5_a56b(b16(q1 + 25)));
		q4 = q1;
		q5 = p + 33;
		q6 = q4 + 11;
		q7 = q5 + 1;
		k2 = 5;
		for (;;) {
			b16s(q7, b16(q6));
			if (k2 == 1) break;
			q6 += 2;
			q7 += 2;
			k2--;
		}
		b16s(q5 + 11, b16(f + 16));
		b16s(q5 + 13, b16(f + 18));
		b16s(q5 + 17, b16(q4 + 17));
		b16s(q5 + 19, b16(q4 + 19));
		b16s(q5 + 15, n7);
		q5[0] = 1;
		b16s(q5 + 29, e5_bd5d(e5_bc9f(b16(q5 + 1), b16(q5 + 3), b16(f + 16), b16(f + 18), b16(q5 + 7), b16(q5 + 9))));
		b32s(q5 + 21, 0);
		b32s(q5 + 25, 0);
		q8 = p + 64;
		q9 = q5 + 11;
		q10 = q8 + 1;
		k3 = 5;
		for (;;) {
			b16s(q10, b16(q9));
			if (k3 == 1) break;
			q9 += 2;
			q10 += 2;
			k3--;
		}
		q11 = p3;
		q12 = q8 + 11;
		k4 = 5;
		for (;;) {
			b16s(q12, b16(q11));
			if (k4 == 1) break;
			q11 += 2;
			q12 += 2;
			k4--;
		}
		q8[0] = 2;
		b16s(q8 + 21, b16(f + 10));
		b16s(q8 + 23, b16(f + 12));
		b16s(q8 + 25, b16(f + 14));
		b16s(q8 + 29, e5_9e67(n7, b16(p3 + 4), b16(q8 + 25)));
		b16s(q8 + 27, e5_a56b(b16(q8 + 25)));
	}
	return f[20];
}

/* E6:9EBD */
void e6_9ebd(uint16_t a)
{
	uint16_t n1;
	ksw(0x1A15, kw(0x1A15) + 1);
	ksw(0x1A17, kb(0x18CE));
	ksw(0x1A19, a);
	ksw(0x1A1B, kw(0x18D2));
	if (kb(0x1A06) != 255) n1 = kw(0x18D2) - a;
	else n1 = a - kw(0x18D2);
	ksw(0x18D4, n1);
}

/* E6:9EEB */
void e6_9eeb(void)
{
	if (kb(0x1A06) != 255) {
		if ((int16_t)kw(0x18D4) <= 0) {
			ksb(0x18D1, 255);
			return;
		}
	} else if (kb(0x18CE) != 1) {
		if ((int16_t)kw(0x18D4) > 0) {
			ksb(0x18D1, 255);
			return;
		}
	} else if ((int16_t)kw(0x18D4) > -200) {
		ksb(0x18D1, 255);
		return;
	}
	ksb(0x18D1, 1);
}

/* E6:9FA1 */
void e6_9fa1(uint8_t *p, uint8_t *p2)
{
	uint8_t f[120];
	int16_t n4, n6;
	uint16_t n1, n2, n3, n5;
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12;
	f[119] = 1;
	e5_bd20(f + 20);
	f[79] = 1;
	q1 = p2;
	q2 = f + 51;
	k = 14;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	b16s(f + 80, km_at(p));
	q3 = p2 + 38;
	q4 = f;
	k2 = 5;
	for (;;) {
		b16s(q4, b16(q3));
		if (k2 == 1) break;
		q3 += 2;
		q4 += 2;
		k2--;
	}
	q5 = p2 + 28;
	q6 = f + 10;
	k3 = 5;
	for (;;) {
		b16s(q6, b16(q5));
		if (k3 == 1) break;
		q5 += 2;
		q6 += 2;
		k3--;
	}
	n1 = e5_bd83(b16(f + 16), kw(0x1064), 14);
	b16s(f + 10, b16(f + 10) - n1);
	n2 = e5_bd83(b16(f + 18), kw(0x1064), 14);
	b16s(f + 12, b16(f + 12) - n2);
	f[83] = e6_afce(f);
	if (f[83] == 8) f[83] = e6_b4ee(f);
	if (f[83] == 2) f[83] = e6_affc(f);
	if (f[83] == 3) f[83] = e6_b0fb(f);
	if (f[83] == 4) f[83] = e6_b215(f);
	if (f[83] == 5) f[83] = e6_b28c(f);
	if (f[83] == 6) f[83] = e6_b3b2(f);
	if (f[83] == 7) f[83] = e6_b44f(f);
	if (f[83] == 9) {
		e6_b5bd(f);
		f[119] = 0;
	}
	ksb(0x1A14, f[82]);
	q7 = p + 2;
	q8 = f + 84;
	k4 = 15;
	for (;;) {
		b16s(q8, b16(q7));
		if (k4 == 1) break;
		q7 += 2;
		q8 += 2;
		k4--;
	}
	q8[2] = q7[2];
	n3 = e5_9a88(f, f + 85, -((int16_t)b16(f + 8)), b16(f + 6));
	b16s(f + 115, n3);
	n4 = e5_bd5d(n3);
	if ((int16_t)kw(0x106E) <= n4) ksb(0x18CE, 0);
	else ksb(0x18CE, 1);
	b16s(f + 115, e5_9a35(f, f + 85, f + 6));
	if (kb(0x18CE) != 1 && kb(0x1A14) < 16) {
		switch (kb(0x1A14)) {
		case 0: case 5: case 6: case 7: case 8: case 12: case 15:
			goto L1;
		case 1: case 2: case 3:
			q9 = p + 2;
			q10 = f + 84;
			k5 = 15;
			for (;;) {
				b16s(q10, b16(q9));
				if (k5 == 1) break;
				q9 += 2;
				q10 += 2;
				k5--;
			}
			q10[2] = q9[2];
			n5 = e6_ac39(f + 84, f);
			break;
		case 4: case 9: case 10: case 11:
			q11 = p + p[1] * 31 - 29;
			q12 = f + 84;
			k6 = 15;
			for (;;) {
				b16s(q12, b16(q11));
				if (k6 == 1) break;
				q11 += 2;
				q12 += 2;
				k6--;
			}
			q12[2] = q11[2];
			n6 = e6_ac39(f + 84, f);
			b16s(f + 117, n6);
			if (n6 <= 0 || (int16_t)b16(f + 113) < n6) goto L1;
			if (p[1] != 2) n5 = b16(f + 117) + b16(p + 31) + b16(p + 62);
			else n5 = b16(f + 117) + b16(p + 31);
			break;
		case 13: case 14: default:
			n5 = 0x7D00;
			break;
		}
		ksw(0x18D2, n5);
		ksb(b16(f + 80), 255);
		return;
	}
L1:;
	ksw(0x18D2, -((int16_t)b16(f + 115)));
	ksb(b16(f + 80), 255);
}

/* E6:A1D5 */
void e6_a1d5(uint8_t *p, uint8_t *p2)
{
	uint8_t f[119];
	int16_t n2, n3, n4;
	uint16_t n1, n5;
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12;
	e5_bd20(f + 20);
	f[79] = 1;
	q1 = p2;
	q2 = f + 51;
	k = 14;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	b16s(f + 80, km_at(p));
	q3 = p2 + 28;
	q4 = f;
	k2 = 5;
	for (;;) {
		b16s(q4, b16(q3));
		if (k2 == 1) break;
		q3 += 2;
		q4 += 2;
		k2--;
	}
	q5 = p2 + 38;
	q6 = f + 10;
	k3 = 5;
	for (;;) {
		b16s(q6, b16(q5));
		if (k3 == 1) break;
		q5 += 2;
		q6 += 2;
		k3--;
	}
	e5_9e0d(f, kw(0x1064), b16(f + 6), b16(f + 8));
	f[87] = e6_b669(f);
	if (f[87] == 12) f[87] = e6_b73d(f);
	if (f[87] == 13) f[87] = e6_b773(f);
	if (f[87] == 14) f[87] = e6_b883(f);
	if (f[87] == 15) e6_b927(f);
	ksb(0x1A14, f[82]);
	q7 = p + p[1] * 31 - 29;
	q8 = f + 88;
	k4 = 15;
	for (;;) {
		b16s(q8, b16(q7));
		if (k4 == 1) break;
		q7 += 2;
		q8 += 2;
		k4--;
	}
	q8[2] = q7[2];
	n1 = e5_9a88(f + 10, f + 99, -((int16_t)b16(f + 18)), b16(f + 16));
	b16s(f + 83, n1);
	n2 = e5_bd5d(n1);
	if ((int16_t)kw(0x106E) <= n2) ksb(0x18CE, 0);
	else ksb(0x18CE, 1);
	b32s(f + 83, 0);
	while ((int16_t)b16(f + 85) < p[1]) {
		b16s(f + 83, b16(f + 83) + b16(p + (uint16_t)(b16(f + 85) * 31) + 31));
		b16s(f + 85, b16(f + 85) + 1);
	}
	if (kb(0x18CE) != 1) {
		if (kb(0x1A14) == 16) {
			q9 = p + 2;
			q10 = f + 88;
			k5 = 15;
			for (;;) {
				b16s(q10, b16(q9));
				if (k5 == 1) break;
				q9 += 2;
				q10 += 2;
				k5--;
			}
			q10[2] = q9[2];
			n3 = e6_a9d6(f + 88, f + 10, 1);
			b16s(f + 83, n3);
			if (n3 <= 0 || n3 < 1200) {
				n4 = 1200;
				ksw(0x18D2, n4);
				return;
			}
			n4 = n3;
			ksw(0x18D2, n4);
			return;
		}
		if (kb(0x1A14) != 17 && kb(0x1A14) != 18 && kb(0x1A14) != 19 && kb(0x1A14) == 20) {
			q11 = p + 33;
			q12 = f + 88;
			k6 = 15;
			for (;;) {
				b16s(q12, b16(q11));
				if (k6 == 1) break;
				q11 += 2;
				q12 += 2;
				k6--;
			}
			q12[2] = q11[2];
			n5 = e6_a9d6(f + 88, f + 10, k6 - 1);
			b16s(f + 83, n5);
			n4 = n5 + b16(p + 31);
			ksw(0x18D2, n4);
			return;
		}
	}
	n4 = b16(f + 83);
	ksw(0x18D2, n4);
}

/* E6:A497 */
uint8_t e6_a497(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint16_t n1;
	uint8_t k;
	n1 = e5_bd5d(b16(p2 + 25));
	if (n1 != kw(0x105C)) k = e6_a4e1(p, p2, p3, p4 + 12, p4 + 24);
	else k = e6_a4e1(p, p2, p3, p4, p4 + 24);
	return k;
}

/* E6:A4E1 */
uint8_t e6_a4e1(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	uint8_t f[15];
	int16_t n1, n2, n5;
	uint16_t n3, n4, n6, n7, n8;
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	q1 = p3 + 18;
	n1 = e5_bd5d(b16(p2 + 25));
	if (p2[0] != 1) {
		if ((int16_t)b16(p2 + 25) <= 0) {
			n8 = (int16_t)kw(0x1078) / 2 + n1;
			q6 = p5 + 16;
			q7 = f;
			k3 = 7;
			for (;;) {
				b16s(q7, b16(q6));
				if (k3 == 1) break;
				q6 += 2;
				q7 += 2;
				k3--;
			}
			n4 = -1;
			n5 = n8;
			n6 = b16(p4 + 8);
			n7 = n8;
			q4 = f;
			q5 = p3;
		} else {
			n2 = -((int16_t)((int16_t)kw(0x1078) / 2 + n1));
			n3 = -n2;
			q2 = p5 + 44;
			q3 = f;
			k2 = 7;
			for (;;) {
				b16s(q3, b16(q2));
				if (k2 == 1) break;
				q2 += 2;
				q3 += 2;
				k2--;
			}
			n4 = -1;
			n5 = n2;
			n6 = b16(p4 + 8);
			n7 = n3;
			q4 = f;
			q5 = q1;
		}
		k = e5_a269(p, p2, q5, q4, n7, n6, n5, n4);
	} else {
		f[14] = p2[0] - 1;
		k = f[14];
	}
	return k;
}

/* E6:A595 */
uint8_t e6_a595(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint16_t n1;
	uint8_t k;
	n1 = e5_bd5d(b16(p2 + 25));
	if (n1 != kw(0x105C)) k = e6_a5df(p, p2, p3, p4 + 12, p4 + 24);
	else k = e6_a5df(p, p2, p3, p4, p4 + 24);
	return k;
}

/* E6:A5DF */
uint8_t e6_a5df(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	uint8_t f[20];
	uint16_t n1, n2, n3, n4;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	q1 = p3 + 18;
	if (p2[0] != 1) {
		if ((int16_t)b16(p2 + 25) <= 0) {
			b16s(f + 18, b16(p3 + 8) - b16(p2 + 15) + 0x8000);
			if ((int16_t)b16(f + 18) <= (int16_t)b16(p4 + 2)) {
				k5 = 0;
			} else {
				b16s(f + 14, b16(p5 + 4));
				b16s(f + 16, b16(p5 + 6));
				k5 = e5_9f0f(p, p2, p3, f + 14, b16(p4 + 10), -1);
			}
			k6 = k5;
			if (k6 != 0) {
				k2 = k6;
				return k2;
			}
			q6 = p5 + 30;
			q7 = f;
			k7 = 7;
			for (;;) {
				b16s(q7, b16(q6));
				if (k7 == 1) break;
				q6 += 2;
				q7 += 2;
				k7--;
			}
			n1 = -1;
			n2 = kw(0x107C);
			n3 = b16(p4 + 10);
			n4 = b16(p4 + 6);
			q4 = f;
			q5 = p3;
		} else {
			b16s(f + 18, b16(p2 + 15) - b16(p3 + 22));
			if ((int16_t)b16(f + 18) <= (int16_t)b16(p4 + 2)) {
				k3 = 0;
			} else {
				b16s(f + 14, b16(p5 + 12));
				b16s(f + 16, b16(p5 + 14));
				k3 = e5_9f0f(p, p2, p3 + 14, f + 14, b16(p4 + 10), -1);
			}
			k = k3;
			if (k != 0) goto L1;
			q2 = p5 + 30;
			q3 = f;
			k4 = 7;
			for (;;) {
				b16s(q3, b16(q2));
				if (k4 == 1) break;
				q2 += 2;
				q3 += 2;
				k4--;
			}
			n1 = -1;
			n2 = kw(0x107C);
			n3 = b16(p4 + 10);
			n4 = b16(p4 + 6);
			q4 = f;
			q5 = q1;
		}
		k2 = e5_a269(p, p2, q5, q4, n4, n3, n2, n1);
		return k2;
	}
	k = p2[0] - 1;
L1:;
	k2 = k;
	return k2;
}

/* E6:A6FA */
uint8_t e6_a6fa(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint16_t n1;
	uint8_t k;
	n1 = e5_bd5d(b16(p2 + 25));
	if (n1 != kw(0x105C)) k = e6_a744(p, p2, p3, p4 + 12, p4 + 24);
	else k = e6_a744(p, p2, p3, p4, p4 + 24);
	return k;
}

/* E6:A744 */
uint8_t e6_a744(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	uint8_t f[15];
	int16_t n2, n4;
	uint16_t n1, n3, n5, n6, n7;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	q1 = p3 + 18;
	n1 = e5_bd5d(b16(p2 + 25));
	if (p2[0] != 1) {
		if ((int16_t)b16(p2 + 25) <= 0) {
			n7 = n1 - (int16_t)kw(0x1078) / 2;
			q6 = p5 + 44;
			q7 = f;
			k4 = 7;
			for (;;) {
				b16s(q7, b16(q6));
				if (k4 == 1) break;
				q6 += 2;
				q7 += 2;
				k4--;
			}
			k3 = 1;
			n4 = n7;
			n5 = b16(p4 + 4);
			n6 = n7;
			q4 = f;
			q5 = q1;
		} else {
			n2 = (int16_t)kw(0x1078) / 2 - n1;
			n3 = -n2;
			q2 = p5 + 16;
			q3 = f;
			k2 = 7;
			for (;;) {
				b16s(q3, b16(q2));
				if (k2 == 1) break;
				q2 += 2;
				q3 += 2;
				k2--;
			}
			k3 = 1;
			n4 = n2;
			n5 = b16(p4 + 4);
			n6 = n3;
			q4 = f;
			q5 = p3;
		}
		k = e5_a269(p, p2, q5, q4, n6, n5, n4, k3);
	} else {
		f[14] = p2[0] - 1;
		k = f[14];
	}
	return k;
}

/* E6:A7FB */
uint8_t e6_a7fb(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4)
{
	uint16_t n1;
	uint8_t k;
	n1 = e5_bd5d(b16(p2 + 25));
	if (n1 != kw(0x105C)) k = e6_a845(p, p2, p3, p4 + 12, p4 + 24);
	else k = e6_a845(p, p2, p3, p4, p4 + 24);
	return k;
}

/* E6:A845 */
uint8_t e6_a845(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5)
{
	uint8_t f[6];
	uint16_t n1;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	if (p2[0] != 1) {
		if ((int16_t)b16(p2 + 25) <= 0) {
			b16s(f + 4, b16(p3 + 8) - b16(p2 + 5) + 0x8000);
			if ((int16_t)b16(p4 + 2) <= (int16_t)b16(f + 4)) goto L1;
			b16s(f, b16(p5 + 4));
			b16s(f + 2, b16(p5 + 6));
			k = 1;
			n1 = b16(p4 + 10);
			q1 = f;
			q2 = p3;
		} else {
			b16s(f + 4, b16(p2 + 5) - b16(p3 + 22));
			if ((int16_t)b16(p4 + 2) <= (int16_t)b16(f + 4)) goto L1;
			b16s(f, b16(p5 + 12));
			b16s(f + 2, b16(p5 + 14));
			k = 1;
			n1 = b16(p4 + 10);
			q1 = f;
			q2 = p3 + 14;
		}
		k2 = e5_9f0f(p, p2, q2, q1, n1, k);
		return k2;
	}
L1:;
	k2 = 0;
	return k2;
}

/* E6:A8D5 */
uint8_t e6_a8d5(uint8_t *p)
{
	uint8_t f[12];
	uint8_t k, k2;
	uint8_t *q1, *q2;
	b16s(f + 10, b16(p + 7));
	k = 0;
	if (e6_a968(p) != 1) {
		k = 0;
	} else {
		if (!f5_9a38()) {
			ksb(0x1A09, 2);
			k = 1;
		}
		if (kb(0x18CD) == 1) {
			ksb(0x1A09, 6);
			ksb(0x18CD, 0);
			k = 1;
		}
		if (kb(0x1A07) == 1) {
			ksb(0x1A09, 3);
			k = 1;
		}
		if (k == 0 && (kb(0x1A08) == 1 || kb(0x1A08) == 3)) {
			q1 = km(0x1A0A);
			q2 = f;
			k2 = 5;
			for (;;) {
				b16s(q2, b16(q1));
				if (k2 == 1) break;
				q1 += 2;
				q2 += 2;
				k2--;
			}
			if (!e5_9d5e(f, km(b16(f + 10) + 3), kw(0x106E), kw(0x1070), kw(0x106C))) {
				ksb(0x1A09, 4);
				k = 1;
			}
		}
	}
	return k;
}

/* E6:A968 */
uint8_t e6_a968(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1;
	q1 = km(b16(p + 7));
	if (q1[2] != 2 || q1[0] == 0) k = 0;
	else k = 1;
	return k;
}

/* E6:A983 */
void e6_a983(uint8_t *p, uint8_t *p2)
{
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9;
	q1 = km(b16(p2 + 7));
	if (q1[0] != 2) {
		q6 = q1 + 27;
		q7 = p;
		k3 = 7;
		for (;;) {
			b16s(q7, b16(q6));
			if (k3 == 1) break;
			q6 += 2;
			q7 += 2;
			k3--;
		}
		q8 = q1 + 55;
		q9 = p + 14;
		k4 = 7;
		for (;;) {
			b16s(q9, b16(q8));
			if (k4 == 1) return;
			q8 += 2;
			q9 += 2;
			k4--;
		}
	}
	q2 = q1 + 55;
	q3 = p;
	k = 7;
	for (;;) {
		b16s(q3, b16(q2));
		if (k == 1) break;
		q2 += 2;
		q3 += 2;
		k--;
	}
	q4 = q1 + 27;
	q5 = p + 14;
	k2 = 7;
	for (;;) {
		b16s(q5, b16(q4));
		if (k2 == 1) return;
		q4 += 2;
		q5 += 2;
		k2--;
	}
}

/* E6:A9D6 */
uint16_t e6_a9d6(uint8_t *p, uint8_t *p2, uint8_t a)
{
	uint8_t f[16];
	int16_t n1, n2, n5, n6, n7, n15, n22, n23;
	uint16_t n3, n4, n8, n9, n10, n11, n12, n13, n14, n16, n17, n18, n19, n20, n21, n24, n25;
	n1 = b16(p + 25);
	n2 = e5_bd5d(n1);
	if (a != 1) {
		n18 = e5_bd83(n2, b16(p2 + 6), 14);
		n19 = e5_bd83(n2, b16(p2 + 8), 14);
		if (n1 <= 0) {
			b16s(f, b16(p + 21) - n19);
			n20 = b16(p + 23) + n18;
		} else {
			b16s(f, b16(p + 21) + n19);
			n20 = b16(p + 23) - n18;
		}
		b16s(f + 2, n20);
		n21 = e5_9a88(p2, f, b16(p2 + 6), b16(p2 + 8));
		n22 = n2 - (int16_t)e5_bd5d(e5_9a88(p2, f, -((int16_t)b16(p2 + 8)), b16(p2 + 6))) / 2;
		b16s(f + 6, n22 * 0x4000);
		b16s(f + 4, n22 * 0x4000 >> 16);
		n23 = e5_bd83(n2, f7_a398(f7_a651(udiv32((uint32_t)b32(f + 4), (uint32_t)n2))) * 2, 14) - n21;
		n24 = e5_9e67(b16(p + 5), b16(p2 + 4), b16(p + 25));
		if (n23 >= 0) {
			n25 = n24 + n23;
			return n25;
		}
		n17 = n24;
	} else {
		n3 = e5_bd83(n1, b16(p2 + 6), 14);
		n4 = e5_bd83(n1, b16(p2 + 8), 14);
		b16s(f + 8, n4 + b16(p2));
		b16s(f + 10, b16(p2 + 2) - n3);
		n5 = e5_9a88(f + 8, p + 21, -((int16_t)b16(p2 + 8)), b16(p2 + 6));
		n6 = e5_bd5d(n5);
		n7 = n2 * 2;
		if (n7 <= n6) {
			n17 = b16(p + 29);
		} else {
			b16s(f + 6, n6 * 0x4000);
			b16s(f + 4, n6 * 0x4000 >> 16);
			n8 = f7_a651(udiv32((uint32_t)b32(f + 4), (uint32_t)n7));
			if (n5 <= 0) n9 = b16(p2 + 4) + n8 + 0x4000;
			else n9 = b16(p2 + 4) - n8 + 0xC000;
			n10 = n9;
			n11 = f7_a3d1(n9);
			n12 = f7_a398(n10);
			n13 = e5_bd83(n7, n11, 14);
			n14 = e5_bd83(n7, n12, 14);
			b16s(f + 12, b16(p + 21) + n13);
			b16s(f + 14, b16(p + 23) + n14);
			n15 = e5_9a88(p2, f + 12, b16(p2 + 6), b16(p2 + 8));
			if (n15 <= 0) {
				n17 = e5_9e67(b16(p + 5), b16(p2 + 4), n1) - n15;
			} else {
				if ((int16_t)b16(p + 25) <= 0) n16 = b16(p + 5) - n10 + 0x4000;
				else n16 = n10 - b16(p + 5) + 0x4000;
				n17 = e5_9ebf(n16, n2);
			}
		}
	}
	n25 = n17;
	return n25;
}

/* E6:AC39 */
uint16_t e6_ac39(uint8_t *p, uint8_t *p2)
{
	uint8_t f[4];
	int16_t n4, n5, n6;
	uint16_t n1, n2, n3, n7, n8, n9;
	uint8_t k;
	n1 = b16(p + 25);
	n2 = e5_bd83(n1, b16(p2 + 6), 14);
	n3 = e5_bd83(n1, b16(p2 + 8), 14);
	b16s(f, n3 + b16(p2));
	b16s(f + 2, b16(p2 + 2) - n2);
	n4 = e5_9a88(f, p + 21, -((int16_t)b16(p2 + 8)), b16(p2 + 6));
	n5 = e5_bd5d(n4);
	n6 = e5_bd5d(n1) * 2;
	if (n6 <= n5) {
		n9 = 0;
	} else {
		n7 = f7_a651(udiv32((uint32_t)(n5 * 0x4000), (uint32_t)n6));
		if (n4 <= 0) n8 = b16(p2 + 4) - n7 + 0x4000;
		else n8 = b16(p2 + 4) + n7 + 0xC000;
		if ((int16_t)b16(p + 25) <= 0) k = (uint16_t)(n8 + 0xC000) >> 8;
		else k = (uint16_t)(n8 + 0x4000) >> 8;
		n9 = e5_9e67(b16(p + 5), k << 8 | (uint8_t)n8, n1);
	}
	return n9;
}

/* E6:AD16 */
uint8_t e6_ad16(uint8_t *p)
{
	uint8_t f[32];
	int16_t n1, n2, n4, n6;
	uint16_t n3, n5;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	k = 1;
	k2 = 0;
	q1 = km(0x19F9);
	q2 = f;
	k3 = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k3 == 1) break;
		q1 += 2;
		q2 += 2;
		k3--;
	}
	q3 = km(0x19EF);
	q4 = f + 10;
	k4 = 5;
	for (;;) {
		b16s(q4, b16(q3));
		if (k4 == 1) break;
		q3 += 2;
		q4 += 2;
		k4--;
	}
	if (kb(0x18C4) != kb(0x18C5)) {
		ksb(0x18C6, 1);
		ksb(0x18C7, 0);
	}
	if (!f8_9993()) {
		k = 4;
		ksb(0x1A03, 6);
	}
	if (kb(0x19D2) == 1) {
		k = 2;
		k2 = 1;
	}
	if (kb(0x19D2) == 2) {
		k = 3;
		k2 = 1;
	}
	if (k2 == 0) {
		e5_9dca(f + 28, f + 30, f + 26, f, f + 10);
		n1 = e5_bd5d(b16(f + 26));
		n2 = e5_bd5d(b16(f + 30));
		if (n1 < (int16_t)kw(0x106C) && (int8_t)f[28] < 0 && n2 < (int16_t)kw(0x106E)) {
			k = 2;
			k2 = 1;
		}
	}
	if (k2 == 0) {
		if (e6_a8d5(p) != 1) {
			f5_9a0b(f + 20);
			n5 = b16(f + 22);
		} else {
			e6_b9a4();
			ksb(0x1A03, 0);
			ksb(0x18CA, 1);
			ksb(0x1A08, 2);
			q5 = km(0x1A0A);
			q6 = f;
			k5 = 5;
			for (;;) {
				b16s(q5, b16(q6));
				if (k5 == 1) break;
				q5 += 2;
				q6 += 2;
				k5--;
			}
			e6_b9c6(p);
			if (kb(0x1A06) != 255) {
				n5 = -((int16_t)kw(0x1064));
			} else {
				n3 = (uint8_t)(kb(0x1A06) + 1);
				n4 = n3;
				while (n4 < kb(0x18D7)) {
					n3 += kw(0x18F5 + (uint16_t)(n4 * 31));
					n4++;
				}
				n5 = n3 + kw(0x1064);
			}
		}
		e6_9ebd(n5);
		if (kb(0x18D1) == kb(0x1A06) || kb(0x1A07) == 1) e6_9eeb();
		if (kb(0x18C6) == 1) {
			if (kb(0x18C6) != kb(0x18C7)) ksw(0x1A04, kw(b16(p + 9) + 4));
			if (kb(0x18D1) != kb(0x1A06)) {
				n6 = e5_bd5d(kw(b16(p + 9) + 4) - kw(0x1A04));
				if (n6 <= kb(0x1062) * 100) goto L1;
				k = 4;
				ksb(0x1A03, 4);
				k6 = 0;
				goto L2;
			}
		} else if (kb(0x18D1) != kb(0x1A06)) goto L1;
		k7 = 2;
		goto L3;
L1:;
		k7 = 1;
L3:;
		k6 = k7;
L2:;
		ksb(0x18C7, kb(0x18C6));
		ksb(0x18C6, k6);
	}
	return k;
}

/* E6:AEC2 */
uint8_t e6_aec2(uint8_t *p)
{
	int16_t n2;
	uint16_t n1, n3;
	uint8_t k, k2, k3;
	uint8_t *q1, *q2;
	ksb(0x18C8, 0);
	ksb(0x18CA, 0);
	ksb(0x18D1, 0);
	if (e6_a968(p) != 1) {
		ksb(0x18C9, 0);
	} else {
		ksb(0x18C9, 1);
		if (f8_9993() == 1) {
			k = 1;
			goto L1;
		}
	}
	k = 0;
L1:;
	k2 = k;
	if (k2 != 0) {
		e6_b9a4();
		ksb(0x1A03, 0);
		ksb(0x18CA, 1);
		ksb(0x1A08, 2);
		ksb(0x1A09, 2);
		q1 = km(0x1A0A);
		q2 = km(0x19F9);
		k3 = 5;
		for (;;) {
			b16s(q1, b16(q2));
			if (k3 == 1) break;
			q1 += 2;
			q2 += 2;
			k3--;
		}
		e6_b9c6(p);
		if (kb(0x1A06) != 255) {
			n3 = -((int16_t)kw(0x1064));
		} else {
			n1 = (uint8_t)(kb(0x1A06) + 1);
			n2 = n1;
			while (n2 < kb(0x18D7)) {
				n1 += kw(0x18F5 + (uint16_t)(n2 * 31));
				n2++;
			}
			n3 = n1 + kw(0x1064);
		}
		e6_9ebd(n3);
		e6_9eeb();
	}
	return k2;
}

/* E6:AF5C */
uint8_t e6_af5c(uint8_t *p)
{
	uint16_t n1;
	uint8_t k;
	if (kb(0x18C4) != kb(0x18C5)) {
		ksb(0x18C8, 1);
		ksb(0x18C9, 1);
		ksb(0x18D1, 0);
		ksw(0x1A04, kw(b16(p + 9) + 4));
		ksw(0x18CF, kw(0x105E));
	}
	k = 2;
	n1 = e5_bd5d(b16(p + 5) - kw(0x18CF));
	if (n1 < kw(0x1060)) k = 3;
	if (kb(0x1063) * 100 < (int16_t)((int16_t)kw(b16(p + 9) + 4) - (int16_t)kw(0x1A04))) {
		ksb(0x1A03, 3);
		k = 4;
	}
	if (!f8_9993()) k = 4;
	if (k != kb(0x18C4)) ksb(0x18C8, 0);
	return k;
}

/* E6:AFCE */
uint8_t e6_afce(uint8_t *p)
{
	uint8_t k;
	if (e5_a5b3(km(b16(p + 80)), p, p + 10, km(0x105C)) != 1) {
		k = 8;
	} else {
		p[82] = 0;
		k = 0;
	}
	return k;
}

/* E6:AFFC */
uint8_t e6_affc(uint8_t *p)
{
	uint8_t f[38];
	int16_t n1, n2;
	uint8_t k, k2, k3, k4, k5;
	uint8_t *q1, *q2, *q3;
	n1 = e5_bd5d(b16(p + 4) - b16(p + 14));
	b16s(f + 33, n1);
	if ((int16_t)kw(0x106C) <= n1) {
		e5_a6bd(km(b16(p + 80)), p + 10, b16(p + 4), km(0x105C), -1);
		q1 = km(b16(p + 80) + 2);
		q2 = f;
		k2 = 15;
		for (;;) {
			b16s(q2, b16(q1));
			if (k2 == 1) break;
			q1 += 2;
			q2 += 2;
			k2--;
		}
		q2[2] = q1[2];
		e5_9dca(f + 35, f + 31, f + 33, p, f + 1);
		k3 = e6_a595(p + 20, f, p + 51, km(0x1864));
		if ((int16_t)b16(f + 25) <= 0) p[79] = 1;
		else p[79] = 0;
		if ((int8_t)f[35] >= 0) {
			if (k3 != 1) {
				if ((int16_t)b16(f + 25) >= 0) {
					if ((int16_t)b16(f + 25) <= 0) goto L1;
				} else {
					if ((int8_t)f[31] < 0) goto L2;
					if ((int16_t)b16(f + 25) <= 0) goto L1;
				}
				if ((int16_t)b16(f + 31) > 0) goto L2;
L1:;
				k = 3;
				return k;
L2:;
				k = 4;
				return k;
			}
			k4 = 0;
			q3 = p;
			k5 = 3;
		} else {
			k4 = 0;
			q3 = p;
			k5 = 1;
		}
		q3[82] = k5;
		k = k4;
	} else {
		n2 = e5_9a88(p, p + 10, -((int16_t)b16(p + 8)), b16(p + 6));
		b16s(f + 31, n2);
		if (n2 <= 0) p[79] = 1;
		else p[79] = 0;
		k = 5;
	}
	return k;
}

/* E6:B0FB */
uint8_t e6_b0fb(uint8_t *p)
{
	uint8_t f[47];
	uint8_t k, k2, k3, k4, k5, k6, k7, k8;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9;
	b16s(f + 10, 6484);
	q1 = p;
	q2 = f;
	k = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	e5_9e0d(f, kw(0x1068), b16(f + 6), b16(f + 8));
	if (e5_ab61(km(b16(f + 10)), f, p + 10, km(0x105C), p[79]) != 1) {
		k7 = 9;
		k8 = 5;
	} else {
		q3 = km(b16(f + 10) + 33);
		q4 = f + 16;
		k2 = 15;
		for (;;) {
			b16s(q4, b16(q3));
			if (k2 == 1) break;
			q3 += 2;
			q4 += 2;
			k2--;
		}
		q4[2] = q3[2];
		if (e6_a497(p + 20, f + 16, p + 51, km(0x1864)) == 1) {
			k3 = 6;
			return k3;
		}
		q5 = km(b16(f + 10) + 3);
		q6 = f;
		k4 = 5;
		for (;;) {
			b16s(q6, b16(q5));
			if (k4 == 1) break;
			q5 += 2;
			q6 += 2;
			k4--;
		}
		e5_9e0d(f, -((int16_t)kw(0x1068)), b16(f + 6), b16(f + 8));
		q7 = km(b16(f + 10));
		b16s(f + 12, kw(b16(f + 10) + 27));
		b16s(f + 14, b16(q7 + 58));
		if ((int16_t)b16(f + 12) <= 0) k5 = e6_9c21(km(b16(p + 80)), f, p + 10, b16(f + 12), b16(f + 14));
		else k5 = e6_999f(km(b16(p + 80)), f, p + 10, b16(f + 12), b16(f + 14));
		if (k5 == 0) {
			q8 = km(b16(f + 10));
			q9 = km(b16(p + 80));
			k6 = 63;
			for (;;) {
				b16s(q9, b16(q8));
				if (k6 == 1) break;
				q8 += 2;
				q9 += 2;
				k6--;
			}
		}
		k7 = 0;
		k8 = 4;
	}
	p[82] = k8;
	k3 = k7;
	return k3;
}

/* E6:B215 */
uint8_t e6_b215(uint8_t *p)
{
	uint8_t f[37];
	int16_t n1;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	if (e5_b468(km(b16(p + 80)), p, p + 10, kw(0x106A), km(0x105C)) == 1) {
		q1 = km(b16(p + 80) + 2);
		q2 = f;
		k = 15;
		for (;;) {
			b16s(q2, b16(q1));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		q2[2] = q1[2];
		e5_9dca(f + 33, f + 31, f + 35, p, f + 1);
		n1 = e5_bd5d(b16(f + 31));
		if (n1 < (int16_t)kw(0x106E)) {
			p[82] = 6;
			k2 = 0;
			return k2;
		}
	}
	k2 = 5;
	return k2;
}

/* E6:B28C */
uint8_t e6_b28c(uint8_t *p)
{
	uint8_t f[47];
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9;
	b16s(f + 10, 6484);
	q1 = p;
	q2 = f;
	k = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	e5_9e0d(f, kw(0x1068), b16(f + 6), b16(f + 8));
	if (p[79] != 0) k2 = 0;
	else k2 = 1;
	p[79] = k2;
	if (e5_ab61(km(b16(f + 10)), f, p + 10, km(0x105C), p[79]) != 1) {
		k8 = 9;
		k9 = 8;
	} else {
		q3 = km(b16(f + 10) + 33);
		q4 = f + 16;
		k3 = 15;
		for (;;) {
			b16s(q4, b16(q3));
			if (k3 == 1) break;
			q3 += 2;
			q4 += 2;
			k3--;
		}
		q4[2] = q3[2];
		if (e6_a497(p + 20, f + 16, p + 51, km(0x1864)) == 1) {
			k4 = 6;
			return k4;
		}
		q5 = km(b16(f + 10) + 3);
		q6 = f;
		k5 = 5;
		for (;;) {
			b16s(q6, b16(q5));
			if (k5 == 1) break;
			q5 += 2;
			q6 += 2;
			k5--;
		}
		e5_9e0d(f, -((int16_t)kw(0x1068)), b16(f + 6), b16(f + 8));
		q7 = km(b16(f + 10));
		b16s(f + 12, kw(b16(f + 10) + 27));
		b16s(f + 14, b16(q7 + 58));
		if ((int16_t)b16(f + 12) <= 0) k6 = e6_9c21(km(b16(p + 80)), f, p + 10, b16(f + 12), b16(f + 14));
		else k6 = e6_999f(km(b16(p + 80)), f, p + 10, b16(f + 12), b16(f + 14));
		if (k6 == 0) {
			q8 = km(b16(f + 10));
			q9 = km(b16(p + 80));
			k7 = 63;
			for (;;) {
				b16s(q9, b16(q8));
				if (k7 == 1) break;
				q8 += 2;
				q9 += 2;
				k7--;
			}
		}
		k8 = 0;
		k9 = 7;
	}
	p[82] = k9;
	k4 = k8;
	return k4;
}

/* E6:B3B2 */
uint8_t e6_b3b2(uint8_t *p)
{
	uint8_t f[48];
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	q1 = p + 21;
	q2 = f + 31;
	k = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	e5_a6bd(km(b16(p + 80)), f + 31, b16(p + 4), km(0x105C), -1);
	q3 = km(b16(p + 80) + 2);
	q4 = f;
	k2 = 15;
	for (;;) {
		b16s(q4, b16(q3));
		if (k2 == 1) break;
		q3 += 2;
		q4 += 2;
		k2--;
	}
	q4[2] = q3[2];
	e5_9dca(f + 41, f + 44, f + 46, p, f + 1);
	ksb(b16(p + 80) + 1, 2);
	q5 = km(b16(p + 80) + 33);
	q6 = p + 20;
	k3 = 15;
	for (;;) {
		b16s(q5, b16(q6));
		if (k3 == 1) break;
		q5 += 2;
		q6 += 2;
		k3--;
	}
	q5[2] = q6[2];
	if ((int8_t)f[41] >= 0) {
		k4 = 7;
	} else {
		p[82] = 9;
		k4 = 0;
	}
	return k4;
}

/* E6:B44F */
uint8_t e6_b44f(uint8_t *p)
{
	uint8_t f[10];
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9;
	q1 = p + 21;
	q2 = f;
	k = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	if (e5_b468(km(0x1954), p, f, 0x7D00, km(0x105C)) != 1) {
		k5 = 0;
		k6 = 12;
	} else {
		q3 = km(b16(p + 80));
		ksb(b16(p + 80) + 1, 3);
		q3[0] = 255;
		q4 = km(b16(p + 80) + 2);
		q5 = km(0x1956);
		k2 = 15;
		for (;;) {
			b16s(q4, b16(q5));
			if (k2 == 1) break;
			q4 += 2;
			q5 += 2;
			k2--;
		}
		q4[2] = q5[2];
		q6 = km(b16(p + 80) + 33);
		q7 = km(0x1975);
		k3 = 15;
		for (;;) {
			b16s(q6, b16(q7));
			if (k3 == 1) break;
			q6 += 2;
			q7 += 2;
			k3--;
		}
		q6[2] = q7[2];
		q8 = km(b16(p + 80) + 64);
		q9 = p + 20;
		k4 = 15;
		for (;;) {
			b16s(q8, b16(q9));
			if (k4 == 1) break;
			q8 += 2;
			q9 += 2;
			k4--;
		}
		q8[2] = q9[2];
		k5 = 0;
		k6 = 11;
	}
	p[82] = k6;
	return k5;
}

/* E6:B4EE */
uint8_t e6_b4ee(uint8_t *p)
{
	uint8_t f[12];
	int16_t n1;
	uint8_t k, k2, k3, k4, k5;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8;
	n1 = e5_9a35(p, p + 10, p + 6);
	if ((int16_t)kw(0x1066) <= n1) {
		k5 = 2;
	} else {
		if (b16(p + 4) != b16(p + 14)) {
			e5_a6bd(km(b16(p + 80)), p + 10, b16(p + 4), km(0x105C), -1);
			f[10] = 0;
			k4 = 14;
		} else {
			q1 = p + 10;
			q2 = f;
			k = 5;
			for (;;) {
				b16s(q2, b16(q1));
				if (k == 1) break;
				q1 += 2;
				q2 += 2;
				k--;
			}
			e5_9e0d(f, -((int16_t)kw(0x1066)), b16(f + 6), b16(f + 8));
			q3 = km(b16(p + 80));
			ksb(b16(p + 80) + 1, 1);
			q3[0] = 255;
			q4 = km(b16(p + 80) + 2);
			q5 = f;
			q6 = q4 + 1;
			k2 = 5;
			for (;;) {
				b16s(q6, b16(q5));
				if (k2 == 1) break;
				q5 += 2;
				q6 += 2;
				k2--;
			}
			q7 = p + 10;
			q8 = q4 + 11;
			k3 = 5;
			for (;;) {
				b16s(q8, b16(q7));
				if (k3 == 1) break;
				q7 += 2;
				q8 += 2;
				k3--;
			}
			q4[0] = 1;
			b16s(q4 + 29, kw(0x1066));
			b32s(q4 + 21, 0);
			b32s(q4 + 25, 0);
			f[10] = 0;
			k4 = 13;
		}
		p[82] = k4;
		k5 = f[10];
	}
	return k5;
}

/* E6:B5BD */
void e6_b5bd(uint8_t *p)
{
	uint8_t f[13];
	uint16_t n1, n2;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4, *q5;
	p[82] = 15;
	f[12] = 0;
	b16s(f + 10, e5_9a35(p, p + 10, p + 6));
	n1 = e5_bd83(b16(p + 6), b16(f + 10), 14);
	b16s(f, n1 + b16(p));
	n2 = e5_bd83(b16(p + 8), b16(f + 10), 14);
	b16s(f + 2, n2 + b16(p + 2));
	b16s(f + 4, b16(p + 4));
	b16s(f + 6, b16(p + 6));
	b16s(f + 8, b16(p + 8));
	ksb(b16(p + 80) + 1, 1);
	q1 = km(b16(p + 80) + 2);
	ksb(b16(p + 80), 1);
	q2 = p;
	q3 = q1 + 1;
	k = 5;
	for (;;) {
		b16s(q3, b16(q2));
		if (k == 1) break;
		q2 += 2;
		q3 += 2;
		k--;
	}
	q4 = f;
	q5 = q1 + 11;
	k2 = 5;
	for (;;) {
		b16s(q5, b16(q4));
		if (k2 == 1) break;
		q4 += 2;
		q5 += 2;
		k2--;
	}
	q1[0] = 1;
	b16s(q1 + 29, b16(f + 10));
	b32s(q1 + 21, 0);
	b16s(q1 + 25, 0);
}

/* E6:B669 */
uint8_t e6_b669(uint8_t *p)
{
	uint8_t f[39];
	int16_t n1, n2;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4;
	n1 = e5_bd5d(b16(p + 4) - b16(p + 14));
	b16s(f + 34, n1);
	if ((int16_t)kw(0x106C) <= n1) {
		e5_a6bd(km(b16(p + 80)), p, b16(p + 14), km(0x105C), 1);
		q1 = km(b16(p + 80) + 2);
		q2 = f;
		k2 = 15;
		for (;;) {
			b16s(q2, b16(q1));
			if (k2 == 1) break;
			q1 += 2;
			q2 += 2;
			k2--;
		}
		q2[2] = q1[2];
		e5_9dca(f + 37, f + 31, f + 34, p + 10, f + 11);
		if ((int16_t)b16(f + 25) <= 0) p[79] = 0;
		else p[79] = 1;
		if ((int16_t)b16(f + 25) >= 0) {
			if ((int16_t)b16(f + 25) <= 0) {
				q4 = p;
				goto L1;
			}
			q3 = p;
		} else {
			if ((int8_t)f[31] < 0) goto L2;
			if ((int16_t)b16(f + 25) <= 0) {
				q4 = p;
				goto L1;
			}
			q3 = p;
		}
		if ((int16_t)b16(f + 31) > 0) goto L2;
		q4 = q3;
L1:;
		f[33] = 10;
		q4[82] = 16;
		return f[33];
L2:;
		k = 12;
	} else {
		n2 = e5_9a88(p + 10, p, -((int16_t)b16(p + 18)), b16(p + 16));
		b16s(f + 31, n2);
		if (n2 <= 0) p[79] = 0;
		else p[79] = 1;
		k = 13;
	}
	f[33] = k;
	return f[33];
}

/* E6:B73D */
uint8_t e6_b73d(uint8_t *p)
{
	uint8_t k;
	if (e5_b912(km(b16(p + 80)), p, p + 10, kw(0x106A), km(0x105C)) != 1) {
		k = 13;
	} else {
		p[82] = 17;
		k = 10;
	}
	return k;
}

/* E6:B773 */
uint8_t e6_b773(uint8_t *p)
{
	uint8_t f[47];
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	b16s(f + 10, 6484);
	if (p[79] != 0) k = 0;
	else k = 1;
	p[79] = k;
	e5_b0ad(km(0x1954), p, p + 10, km(0x105C), p[79]);
	q1 = km(b16(f + 10) + 2);
	q2 = f + 14;
	k2 = 15;
	for (;;) {
		b16s(q2, b16(q1));
		if (k2 == 1) break;
		q1 += 2;
		q2 += 2;
		k2--;
	}
	q2[2] = q1[2];
	if (e6_a7fb(p + 20, f + 14, p + 51, km(0x1864)) != 1) {
		if (e6_a6fa(p + 20, f + 14, p + 51, km(0x1864)) != 1) {
			q3 = km(b16(f + 10) + 44);
			q4 = f;
			k4 = 5;
			for (;;) {
				b16s(q4, b16(q3));
				if (k4 == 1) break;
				q3 += 2;
				q4 += 2;
				k4--;
			}
			e5_9e0d(f, kw(0x1068), b16(f + 6), b16(f + 8));
			q5 = km(b16(f + 10));
			b16s(f + 12, kw(b16(f + 10) + 27));
			b16s(f + 45, b16(q5 + 58));
			if ((int16_t)b16(f + 12) <= 0) k5 = e6_9c21(km(b16(p + 80)), p, f, b16(f + 12), b16(f + 45));
			else k5 = e6_999f(km(b16(p + 80)), p, f, b16(f + 12), b16(f + 45));
			if (k5 == 0) {
				q6 = km(b16(f + 10));
				q7 = km(b16(p + 80));
				k6 = 63;
				for (;;) {
					b16s(q7, b16(q6));
					if (k6 == 1) break;
					q6 += 2;
					q7 += 2;
					k6--;
				}
			}
			p[82] = 18;
			k3 = 10;
			return k3;
		}
	}
	k3 = 14;
	return k3;
}

/* E6:B883 */
uint8_t e6_b883(uint8_t *p)
{
	uint8_t f[10];
	uint8_t k, k2, k3, k4, k5;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8;
	q1 = p + 31;
	q2 = f;
	k = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	if (e5_b912(km(0x1954), f, p + 10, kw(0x106A), km(0x105C)) != 1) {
		k5 = 15;
	} else {
		ksb(b16(p + 80), 1);
		ksb(b16(p + 80) + 1, 3);
		q3 = km(b16(p + 80) + 2);
		q4 = p + 20;
		k2 = 15;
		for (;;) {
			b16s(q3, b16(q4));
			if (k2 == 1) break;
			q3 += 2;
			q4 += 2;
			k2--;
		}
		q3[2] = q4[2];
		q5 = km(b16(p + 80) + 33);
		q6 = km(0x1956);
		k3 = 15;
		for (;;) {
			b16s(q5, b16(q6));
			if (k3 == 1) break;
			q5 += 2;
			q6 += 2;
			k3--;
		}
		q5[2] = q6[2];
		q7 = km(b16(p + 80) + 64);
		q8 = km(0x1975);
		k4 = 15;
		for (;;) {
			b16s(q7, b16(q8));
			if (k4 == 1) break;
			q7 += 2;
			q8 += 2;
			k4--;
		}
		q7[2] = q8[2];
		p[82] = 19;
		k5 = 10;
	}
	return k5;
}

/* E6:B927 */
void e6_b927(uint8_t *p)
{
	uint8_t f[11];
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	q1 = p + 31;
	q2 = f;
	k = 5;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	e5_a6bd(km(0x1954), f, b16(p + 14), km(0x105C), 1);
	ksb(b16(p + 80), 1);
	ksb(b16(p + 80) + 1, 2);
	q3 = km(b16(p + 80) + 2);
	q4 = p + 20;
	k2 = 15;
	for (;;) {
		b16s(q3, b16(q4));
		if (k2 == 1) break;
		q3 += 2;
		q4 += 2;
		k2--;
	}
	q3[2] = q4[2];
	q5 = km(b16(p + 80) + 33);
	q6 = km(0x1956);
	k3 = 15;
	for (;;) {
		b16s(q5, b16(q6));
		if (k3 == 1) break;
		q5 += 2;
		q6 += 2;
		k3--;
	}
	q5[2] = q6[2];
	p[82] = 20;
}

/* E6:B9A4 */
void e6_b9a4(void)
{
	if (kb(0x1A06) != 255) e6_a1d5(km(0x18D6), km(0x19D3));
	else e6_9fa1(km(0x18D6), km(0x19D3));
}

/* E6:B9C6 */
void e6_b9c6(uint8_t *p)
{
	uint8_t f[126];
	uint16_t n1, n2;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	q1 = km(0x18D6);
	q2 = f;
	k = 63;
	for (;;) {
		b16s(q2, b16(q1));
		if (k == 1) break;
		q1 += 2;
		q2 += 2;
		k--;
	}
	f5_98b8(f);
	if (p[3] != 1) {
		n2 = b16(p + 5);
	} else {
		if (kb(0x18D6) != 1) n1 = kw(0x18D2 + kb(0x18D7) * 31);
		else n1 = kw(0x18F1);
		n2 = e5_9e38(n1, kw(0x107A));
	}
	f5_9a40(n2);
	if (kb(0x18CB) != 0) k2 = 0;
	else k2 = 1;
	ksb(0x18CB, k2);
}

/* E6:BA2D */
void e6_ba2d(void)
{
	uint8_t f[60];
	uint16_t n1, n2, n3, n4, n5;
	uint32_t l, l2, l3, l4, l5, l6, l7, l8;
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8, *q9, *q10, *q11, *q12, *q13, *q14, *q15;
	b16s(f + 22, 4214);
	b16s(f + 4, kw(0x107E) + kw(0x107A));
	b16s(f + 6, (int16_t)kw(0x1078) / 2);
	b16s(f + 8, -((int16_t)kw(0x107C)));
	b16s(f + 10, (int16_t)kw(0x1078) / 2);
	b16s(f + 12, kw(0x107E) + kw(0x107A));
	b16s(f + 14, (int16_t)(0 - (int16_t)kw(0x1078)) / 2);
	b16s(f + 16, -((int16_t)kw(0x107C)));
	b16s(f + 18, (int16_t)(0 - (int16_t)kw(0x1078)) / 2);
	b16s(f + 20, 0);
	n1 = 0;
	for (;;) {
		q1 = km(0x187C + (uint16_t)(b16(f + 20) * 4));
		ksw(0x187C + (uint16_t)(b16(f + 20) * 4), b16(f + (uint16_t)(n1 * 4) + 4));
		b16s(q1 + 2, b16(f + (uint16_t)(n1 * 4) + 6));
		b16s(f + 20, b16(f + 20) + 1);
		if ((int16_t)b16(f + 20) >= 4) break;
		n1 = b16(f + 20);
	}
	b16s(f + 24, b16(f + 4));
	b16s(f + 26, b16(f + 6));
	b16s(f + 28, b16(f + 8));
	b16s(f + 30, b16(f + 10));
	e5_bce7(f + 24);
	q2 = km(0x188C);
	q3 = f + 24;
	k = 7;
	for (;;) {
		b16s(q2, b16(q3));
		if (k == 1) break;
		q2 += 2;
		q3 += 2;
		k--;
	}
	b16s(f + 24, b16(f + 8));
	b16s(f + 26, b16(f + 10));
	b16s(f + 28, b16(f + 16));
	b16s(f + 30, b16(f + 18));
	e5_bce7(f + 24);
	q4 = km(0x189A);
	q5 = f + 24;
	k2 = 7;
	for (;;) {
		b16s(q4, b16(q5));
		if (k2 == 1) break;
		q4 += 2;
		q5 += 2;
		k2--;
	}
	b16s(f + 24, b16(f + 12));
	b16s(f + 26, b16(f + 14));
	b16s(f + 28, b16(f + 16));
	b16s(f + 30, b16(f + 18));
	e5_bce7(f + 24);
	q6 = km(0x18A8);
	q7 = f + 24;
	k3 = 7;
	for (;;) {
		b16s(q6, b16(q7));
		if (k3 == 1) break;
		q6 += 2;
		q7 += 2;
		k3--;
	}
	b16s(f + 24, b16(f + 4));
	b16s(f + 26, b16(f + 6));
	b16s(f + 28, b16(f + 12));
	b16s(f + 30, b16(f + 14));
	e5_bce7(f + 24);
	q8 = km(0x18B6);
	q9 = f + 24;
	k4 = 7;
	for (;;) {
		b16s(q8, b16(q9));
		if (k4 == 1) break;
		q8 += 2;
		q9 += 2;
		k4--;
	}
	b16s(f + 20, kw(0x105C));
	l = (uint32_t)((int16_t)((int16_t)kw(b16(f + 22) + 8) + (int16_t)kw(b16(f + 22) + 4)) * 1024);
	b16s(f + 58, (kw(b16(f + 22) + 8) + kw(b16(f + 22) + 4)) * 1024);
	b16s(f + 56, (int32_t)l >> 16);
	n2 = b16(f + 56);
	b16s(f + 42, (int16_t)kw(b16(f + 22) + 2) / 2 + b16(f + 20));
	l2 = (uint32_t)(int16_t)b16(f + 42);
	b16s(f + 2, b16(f + 42));
	b16s(f, (int32_t)l2 >> 16);
	b16s(f + 42, udiv32((uint32_t)(int32_t)((uint32_t)n2 << 16 | b16(f + 58)), (uint32_t)b32(f)));
	b16s(f + 44, f7_a4ad(b16(f + 42)));
	q10 = km(b16(f + 22));
	l3 = (uint32_t)((int16_t)kw(b16(f + 22) + 6) * 1024);
	b16s(f + 58, kw(b16(f + 22) + 6) * 1024);
	b16s(f + 56, (int32_t)l3 >> 16);
	n3 = b16(f + 56);
	b16s(f + 42, (int16_t)b16(q10 + 2) / 2 + b16(f + 20));
	l4 = (uint32_t)(int16_t)b16(f + 42);
	b16s(f + 2, b16(f + 42));
	b16s(f, (int32_t)l4 >> 16);
	b16s(f + 42, udiv32((uint32_t)(int32_t)((uint32_t)n3 << 16 | b16(f + 58)), (uint32_t)b32(f)));
	b16s(f + 46, f7_a4ad(b16(f + 42)));
	b16s(f + 38, b16(f + 4));
	b16s(f + 40, b16(f + 6));
	b16s(f + 48, e5_a4f1(f + 38, b16(f + 20)));
	b16s(f + 38, b16(f + 8));
	b16s(f + 40, b16(f + 10));
	b16s(f + 50, e5_a4f1(f + 38, b16(f + 20)));
	b16s(f + 38, b16(f + 12));
	b16s(f + 40, b16(f + 14));
	b16s(f + 52, e5_a4f1(f + 38, b16(f + 20)));
	b16s(f + 38, b16(f + 16));
	b16s(f + 40, b16(f + 18));
	b16s(f + 54, e5_a4f1(f + 38, b16(f + 20)));
	q11 = km(0x1864);
	q12 = f + 44;
	k5 = 6;
	for (;;) {
		b16s(q11, b16(q12));
		if (k5 == 1) break;
		q11 += 2;
		q12 += 2;
		k5--;
	}
	b16s(f + 20, kw(0x105C) * 2);
	l5 = (uint32_t)((int16_t)((int16_t)kw(b16(f + 22) + 8) + (int16_t)kw(b16(f + 22) + 4)) * 1024);
	b16s(f + 58, (kw(b16(f + 22) + 8) + kw(b16(f + 22) + 4)) * 1024);
	b16s(f + 56, (int32_t)l5 >> 16);
	n4 = b16(f + 56);
	b16s(f + 42, (int16_t)kw(b16(f + 22) + 2) / 2 + b16(f + 20));
	l6 = (uint32_t)(int16_t)b16(f + 42);
	b16s(f + 2, b16(f + 42));
	b16s(f, (int32_t)l6 >> 16);
	b16s(f + 42, udiv32((uint32_t)(int32_t)((uint32_t)n4 << 16 | b16(f + 58)), (uint32_t)b32(f)));
	b16s(f + 44, f7_a4ad(b16(f + 42)));
	q13 = km(b16(f + 22));
	l7 = (uint32_t)((int16_t)kw(b16(f + 22) + 6) * 1024);
	b16s(f + 58, kw(b16(f + 22) + 6) * 1024);
	b16s(f + 56, (int32_t)l7 >> 16);
	n5 = b16(f + 56);
	b16s(f + 42, (int16_t)b16(q13 + 2) / 2 + b16(f + 20));
	l8 = (uint32_t)(int16_t)b16(f + 42);
	b16s(f + 2, b16(f + 42));
	b16s(f, (int32_t)l8 >> 16);
	b16s(f + 42, udiv32((uint32_t)(int32_t)((uint32_t)n5 << 16 | b16(f + 58)), (uint32_t)b32(f)));
	b16s(f + 46, f7_a4ad(b16(f + 42)));
	b16s(f + 38, b16(f + 4));
	b16s(f + 40, b16(f + 6));
	b16s(f + 48, e5_a4f1(f + 38, b16(f + 20)));
	b16s(f + 38, b16(f + 8));
	b16s(f + 40, b16(f + 10));
	b16s(f + 50, e5_a4f1(f + 38, b16(f + 20)));
	b16s(f + 38, b16(f + 12));
	b16s(f + 40, b16(f + 14));
	b16s(f + 52, e5_a4f1(f + 38, b16(f + 20)));
	b16s(f + 38, b16(f + 16));
	b16s(f + 40, b16(f + 18));
	b16s(f + 54, e5_a4f1(f + 38, b16(f + 20)));
	q14 = km(0x1870);
	q15 = f + 44;
	k6 = 6;
	for (;;) {
		b16s(q14, b16(q15));
		if (k6 == 1) break;
		q14 += 2;
		q15 += 2;
		k6--;
	}
	ksw(0x1A15, (uint8_t)(k6 - 1));
	ksw(0x1A17, kw(0x1A15));
	ksw(0x1A19, kw(0x1A17));
	ksw(0x1A1B, kw(0x1A19));
	e6_bda1();
}

/* E6:BDA1 */
void e6_bda1(void)
{
	ksb(0x18C8, 0);
	ksw(0x18CA, 0);
	ksb(0x18C9, 0);
	ksb(0x18CC, 0);
	ksb(0x18CE, 0);
	ksb(0x18D1, 0);
	ksw(0x18D4, 0);
	ksw(0x18C4, 0);
	ksb(0x18CD, 0);
	ksb(0x1A09, 0);
	ksw(0x18D2, 0x8300);
}

/* E6:BDC8 */
void e6_bdc8(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x1076);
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

/* E6:BDE6 */
void e6_bde6(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	q1 = km(0x105C);
	q2 = p;
	k = 13;
	for (;;) {
		b16s(q1, b16(q2));
		if (k == 1) return;
		q1 += 2;
		q2 += 2;
		k--;
	}
}

/* E6:BE04 */
void e6_be04(uint8_t *p)
{
	uint8_t f[12];
	uint16_t n1;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2, *q3, *q4, *q5;
	b16s(f + 10, b16(p + 7));
	e6_bf25(p[0]);
	if (kb(0x18CC) == 1) {
		if (p[4] != 0) k = 255;
		else k = 1;
		if (kb(0x1A06) != k) ksb(0x1A07, 1);
		else ksb(0x1A07, 0);
		ksb(0x1A06, k);
		ksb(0x1A08, kb(b16(f + 10) + 1));
		e6_a983(km(0x19D3), p);
		b16s(f, kw(b16(p + 9)));
		q1 = km(b16(p + 9));
		b16s(f + 2, kw(b16(p + 9) + 2));
		b16s(f + 4, b16(q1 + 6));
		e5_bcce(f);
		q2 = km(0x19EF);
		q3 = f;
		k2 = 5;
		for (;;) {
			b16s(q2, b16(q3));
			if (k2 == 1) break;
			q2 += 2;
			q3 += 2;
			k2--;
		}
		q4 = km(b16(p + 7) + 3);
		q5 = km(0x19F9);
		k3 = 5;
		for (;;) {
			b16s(q5, b16(q4));
			if (k3 == 1) break;
			q4 += 2;
			q5 += 2;
			k3--;
		}
		switch (kb(0x18C4)) {
		case 0:
			k4 = e6_aec2(p);
			break;
		case 1:
			k4 = e6_ad16(p);
			break;
		case 2:
			k4 = e6_af5c(p);
			break;
		default:
			if (kb(0x18C4) == 3 || kb(0x18C4) != 4) {
				ksb(0x18C9, 0);
				k4 = 3;
			} else {
				ksb(0x18C9, 0);
				k4 = 4;
			}
			break;
		}
		ksb(0x18C5, kb(0x18C4));
		ksb(0x18C4, k4);
		ksb(0x19D2, 0);
		if (kb(0x18C8) != 0) n1 = kw(0x105E);
		else n1 = b16(p + 5);
		ksw(0x18CF, n1);
	}
}

/* E6:BEE9 */
void e6_bee9(uint8_t a)
{
	uint8_t k;
	if (a != 1) k = 2;
	else k = 1;
	ksb(0x19D2, k);
}

/* E6:BF05 */
uint8_t e6_bf05(void)
{
	return kb(0x18C8);
}

/* E6:BF09 */
uint8_t e6_bf09(void)
{
	return kb(0x18C9);
}

/* E6:BF15 */
uint16_t e6_bf15(void)
{
	return kw(0x18CF);
}

/* E6:BF19 */
uint8_t e6_bf19(void)
{
	return kb(0x18D1);
}

/* E6:BF25 */
void e6_bf25(uint8_t a)
{
	if (a != 1) {
		if (kb(0x18CC) == 1) e6_bda1();
	} else if (kb(0x18CC) == 0) {
		e6_bda1();
		ksb(0x18CC, 1);
		return;
	}
}
