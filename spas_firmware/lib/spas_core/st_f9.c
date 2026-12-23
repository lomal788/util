/* 조향 경로와 조향각: 원본 F9 의 함수 16개 (F9:8635–F9:B385). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F9:8635 */
void f9_8635(void)
{
	ksl(0x3513, 0);
	ksw(0x3511, 0);
	ksb(0x350C, 1);
}

/* F9:8646 */
uint16_t f9_8646(uint16_t a, int16_t b, int16_t c, int16_t d, uint8_t *p)
{
	int16_t n1, n2;
	int32_t l, l3;
	uint16_t n3, n4, n5, n6, n7, n8, n9;
	uint32_t l2, l4;
	uint8_t k;
	if (kb(0x350C) != 0) {
		if (d <= 50) n1 = d;
		else n1 = 50;
		if (n1 >= -50) n2 = n1;
		else n2 = -50;
		ksl(0x350D, n2 * 2048);
		ksb(0x350C, 0);
	}
	ksw(0x3515, (int16_t)(c * 4 - (int16_t)kw(0x3515)) / 4 + kw(0x3515));
	ksw(0x3513, (int16_t)((int16_t)(b - (int16_t)kw(0x3511)) * 50 - (int16_t)kw(0x3513)) / 4 + kw(0x3513));
	ksw(0x3511, b);
	if ((int16_t)kw(0x3515) >= 0) n3 = kw(0x3515);
	else n3 = -((int16_t)kw(0x3515));
	if (n3 <= (uint16_t)(kw(0x1324) * 4) && kw(0x1322) <= a) {
		if ((int16_t)kw(0x3513) >= 0) n4 = kw(0x3513);
		else n4 = -((int16_t)kw(0x3513));
		if (n4 <= kw(0x1326)) {
			l = sub32(b * 2048, kl(0x350D));
			n5 = kw(0x1328);
			l2 = (uint32_t)add32(div32(l, n5), kl(0x350D));
			n6 = (int16_t)div32(l, n5) + kw(0x350F);
			if ((int32_t)((uint32_t)(l2 >> 16) << 16 | n6) <= 0x19000) l3 = (int32_t)((uint32_t)(l2 >> 16) << 16 | n6);
			else l3 = 0x19000;
			n7 = l3 >> 16;
			if (l3 >= -0x19000) {
				n8 = l3;
			} else {
				n7 = -2;
				n8 = 0x7000;
			}
			ksw(0x350F, n8);
			ksw(0x350D, n7);
		}
	}
	if (kl(0x350D) < d * 2048) l4 = (uint32_t)sub32(d * 2048, kl(0x350D));
	else l4 = (uint32_t)sub32(kl(0x350D), d * 2048);
	n9 = l4;
	if (p[0] == 0) {
		if (a < kw(0x132A) || kw(0x132C) < a || (int32_t)((uint32_t)(l4 >> 16) << 16 | n9) < kl(0x132E)) k = 0;
		else k = 1;
		p[0] = k;
	}
	return kl(0x350D) / 2048;
}

/* F9:957C */
void f9_957c(void)
{
	uint16_t n1;
	uint8_t k, k2;
	ksb(0xBB72, 0);
	k = cfg_92d4();
	if (k == 0) {
		k2 = k;
	} else {
		ksb(0xBB72, n8(n16(NV_BASEP) + 1592));
		ksw(0xBB6D, n16(n16(NV_BASEP) + 1593));
		ksw(0x359D, kw(0xBB6D));
		ksw(0x1324, n8(n16(NV_BASEP) + 1595));
		n1 = kb(0x1324) << 8 | n8(n16(NV_BASEP) + 1596);
		ksl(0x132E, (int32_t)((uint32_t)((n1 << 12) >> 16) << 16 | ((uint8_t)(n1 << 4) << 8)) / 3);
		f9_8635();
		k2 = 1;
	}
	ksb(0xBB73, k2);
}

/* F9:95D4 */
void f9_95d4(void)
{
	ksb(0xBB71, 0);
	ksb(0x359C, 0);
	ksw(0x359D, 0);
	ksw(0xBB6F, 0);
	f9_957c();
}

/* F9:95F0 */
void f9_95f0(void)
{
	uint8_t f[9];
	uint16_t n1;
	if (kb(0xBB73) == 0) {
		f9_957c();
	} else if (kb(0xBB73) == 1) {
		if (kb(0x359C) != 0) {
			if (kb(0xBB71) == 0) {
				if (nv_write(km(0x359D), n16(NV_BASEP) + 1593, 2)) ksb(0xBB71, 1);
			}
		} else {
			b16s(f + 7, f7_bc9a());
			f4_a276(f + 1, f);
			b16s(f + 3, b16(f + 1));
			if (f[0] != 0) b16s(f + 3, -((int16_t)b16(f + 3)));
			f4_a261(f + 1, f);
			b16s(f + 5, b16(f + 1));
			if (f[0] != 0) b16s(f + 5, -((int16_t)b16(f + 5)));
			n1 = f9_8646(b16(f + 7), b16(f + 3), b16(f + 5), kw(0xBB6D), km(0x359C));
			ksw(0xBB6F, n1);
			if (kb(0x359C) != 0) ksw(0x359D, n1);
		}
	} else {
		spas_bgnd(0x7E55FBu);
	}
}

/* F9:9AAF */
uint16_t f9_9aaf(int16_t a)
{
	int16_t n1;
	if (a >= 0) {
		n1 = a;
	} else if (a != -0x8000) n1 = -a;
	else n1 = 0x7FFF;
	return n1;
}

/* F9:9ACA */
uint8_t f9_9aca(int8_t a)
{
	if (a < 0) return 255;
	return 1;
}

/* F9:9AD3 */
uint16_t f9_9ad3(int16_t a, int16_t b, uint8_t c)
{
	int32_t l, l2;
	l = a * b;
	if (l <= 0) l2 = sub32(0, (int32_t)shr32((uint32_t)sub32(0, l), c));
	else l2 = (int32_t)shr32((uint32_t)l, c);
	return f9_9c11(l2, -0x8000, 0x7FFF);
}

/* F9:9B36 */
uint16_t f9_9b36(int16_t a, int16_t b)
{
	return f9_9c11(a * b, -0x8000, 0x7FFF);
}

/* F9:9C11 */
uint16_t f9_9c11(int32_t a, int32_t b, int32_t c)
{
	uint16_t n1;
	if (b <= a) {
		if (a <= c) n1 = a;
		else n1 = c;
	} else {
		n1 = b;
	}
	return n1;
}

/* F9:9C46 */
uint16_t f9_9c46(int32_t a, uint8_t b)
{
	uint16_t n1;
	if (a <= 0) n1 = -((int16_t)shr32((uint32_t)sub32(0, a), b));
	else n1 = shr32((uint32_t)a, b);
	return n1;
}

/* F9:9C8C */
uint16_t f9_9c8c(uint16_t a)
{
	uint16_t n1, n2;
	if (a < 0x8000) {
		n1 = a;
	} else {
		if (a != 0x8000) {
			n2 = a;
			return n2;
		}
		n1 = 0x8000;
	}
	n2 = n1;
	return n2;
}

/* F9:9CAB */
uint16_t f9_9cab(uint16_t a, int16_t b)
{
	return div32((int32_t)((uint32_t)f7_a425(a) << 16 | 0), b);
}

/* F9:9CD0 */
uint16_t f9_9cd0(uint16_t a, uint16_t b)
{
	return f7_a4ad(f9_9ad3(a, b, 16));
}

/* F9:B376 */
uint8_t f9_b376(void)
{
	return f8_998f();
}

/* F9:B385 */
uint8_t f9_b385(void)
{
	return f8_999b();
}
