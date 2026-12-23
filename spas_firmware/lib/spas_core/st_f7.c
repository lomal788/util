/* 조향 경로와 조향각: 원본 F7 의 함수 21개 (F7:809A–F7:AF8E). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F7:809A */
void f7_809a(void)
{
	uint8_t f[98];
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1;
	ksl(0xBB48, 0);
	k = cfg_92d4();
	if (k == 0) {
		k6 = k;
	} else {
		k2 = 0;
		k3 = 0;
		for (;;) {
			b16s(f + k3 * 2, n16(n16(NV_BASEP) + k3 * 2 + 1143));
			b16s(f + k3 * 2 + 10, n16(n16(NV_BASEP) + k3 * 2 + 1153));
			b16s(f + k3 * 2 + 20, n16(n16(NV_BASEP) + k3 * 2 + 1163));
			b16s(f + k3 * 2 + 32, n16(n16(NV_BASEP) + k3 * 2 + 1173));
			b16s(f + k3 * 2 + 42, n16(n16(NV_BASEP) + k3 * 2 + 1183));
			b16s(f + k3 * 2 + 52, n16(n16(NV_BASEP) + k3 * 2 + 1193));
			b16s(f + k3 * 2 + 72, n16(n16(NV_BASEP) + k3 * 2 + 1203));
			b16s(f + k3 * 2 + 82, n16(n16(NV_BASEP) + k3 * 2 + 1213));
			k2++;
			if (k2 >= 5) break;
			k3 = k2;
		}
		q1 = nv_mem(n16(NV_BASEP));
		b16s(f + 30, n16(n16(NV_BASEP) + 1223));
		b16s(f + 62, b16(q1 + 1225));
		b16s(f + 66, b16(q1 + 1227));
		b16s(f + 68, b16(q1 + 1229));
		b16s(f + 70, b16(q1 + 1231));
		b16s(f + 92, q1[1233] * 10);
		b16s(f + 94, b16(q1 + 1234));
		b16s(f + 96, b16(q1 + 1236));
		b16s(f + 64, b16(q1 + 864));
		k4 = 0;
		k5 = 0;
		for (;;) {
			ksw(0x2F5E + k5 * 2, n16(n16(NV_BASEP) + k5 * 2 + 1238));
			ksw(0x2F12 + k5 * 2, n16(n16(NV_BASEP) + k5 * 2 + 1314));
			k4++;
			if (k4 >= 38) break;
			k5 = k4;
		}
		f8_9249(f);
		f8_9226();
		k6 = 1;
	}
	ksb(0xBB47, k6);
}

/* F7:81B6 */
void f7_81b6(void)
{
	uint8_t f[50];
	int8_t k;
	uint16_t n1, n2;
	uint8_t k2;
	if (kb(0xBB47) == 0) {
		f7_809a();
	} else if (kb(0xBB47) == 1) {
		f[0] = f9_b38f();
		n1 = f9_969a(2);
		b16s(f + 48, n1);
		b16s(f + 37, n1);
		f[34] = f7_bcc4();
		b16s(f + 48, f7_bc9a());
		k = f6_a8e0();
		b16s(f + 48, b16(f + 48) * k);
		b16s(f + 35, b16(f + 48));
		f[47] = f7_bc73();
		if (f[47] != 0 && f[47] != 2) {
			switch (f[47]) {
			case 3: case 5:
				b16s(f + 32, f4_998c());
				b16s(f + 16, f4_9980());
				b16s(f + 18, f4_9984());
				b16s(f + 20, 0);
				b16s(f + 22, f4_9988());
				f[31] = f4_9a7e();
				k2 = f7_b974();
				if (k2 != 0) {
					f[47] = f7_af3f(1);
					f8_b7ab(f[47], f + 39);
				} else {
					f[47] = f7_af3f(k2);
					f8_b7d7(f[47], f + 39);
				}
				b16s(f + 1, b16(f + 39));
				b16s(f + 3, b16(f + 41));
				b16s(f + 5, b16(f + 43));
				b16s(f + 7, b16(f + 45));
				n2 = 0;
				goto L1;
			case 4:
				break;
			default:
				spas_bgnd(0x7DC214u);
				goto L2;
			}
		}
		b16s(f + 32, f5_9fd0());
		b16s(f + 16, f5_9fc4());
		b16s(f + 18, f5_9fc8());
		b16s(f + 20, 0);
		b16s(f + 22, f5_9fcc());
		f[31] = f5_a61d();
		if (f7_b974()) f8_b76d(f + 39);
		else f8_b78c(f + 39);
		b16s(f + 1, b16(f + 39));
		b16s(f + 3, b16(f + 41));
		b16s(f + 5, b16(f + 43));
		b16s(f + 7, b16(f + 45));
		n2 = b16(f + 18) - b16(f + 3);
L1:;
		ksw(0xBB4A, n2);
L2:;
		f8_935e(f);
		ksw(0xBB48, f8_9413());
	} else {
		spas_bgnd(0x7DC1C2u);
	}
}

/* F7:82F4 */
void f7_82f4(void)
{
	f8_9238();
}

/* F7:97D2 */
uint16_t f7_97d2(int16_t a, int16_t b)
{
	int32_t l;
	uint16_t n1;
	l = a + b;
	if (l > -0x8000) {
		if (l < 0x7FFF) n1 = l;
		else n1 = 0x7FFF;
	} else {
		n1 = 0x8000;
	}
	return n1;
}

/* F7:9807 */
int32_t f7_9807(int32_t a, int32_t b)
{
	uint16_t n1, n2;
	uint32_t l;
	l = (uint32_t)add32(a, b);
	if (b <= 0 || a <= (int32_t)l) {
		if ((b >> 16) >> 8 >= 0) {
			n2 = (int32_t)l >> 16;
			return (uint32_t)(int32_t)((uint32_t)n2 << 16 | (uint16_t)l);
		}
		if ((int32_t)l <= a) {
			n2 = (int32_t)l >> 16;
			return (uint32_t)(int32_t)((uint32_t)n2 << 16 | (uint16_t)l);
		}
		l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | 0);
		n1 = 0x8000;
	} else {
		l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | 0xFFFF);
		n1 = 0x7FFF;
	}
	n2 = n1;
	return (uint32_t)(int32_t)((uint32_t)n2 << 16 | (uint16_t)l);
}

/* F7:9849 */
uint16_t f7_9849(int16_t a, int16_t b)
{
	int32_t l;
	uint16_t n1;
	l = a - b;
	if (l > -0x8000) {
		if (l < 0x7FFF) n1 = l;
		else n1 = 0x7FFF;
	} else {
		n1 = 0x8000;
	}
	return n1;
}

/* F7:98E6 */
int32_t f7_98e6(int16_t a, int16_t b)
{
	return (uint32_t)(a * b);
}

/* F7:9B3E */
int32_t f7_9b3e(uint32_t a, uint32_t b)
{
	uint16_t n1, n2, n3, n4;
	uint32_t l = 0, l2, l3, l4;
	if (b >> 16 != 0 || (uint16_t)b != 0) {
		l = (uint32_t)div32((int32_t)a, (int32_t)b);
		if (((int32_t)a >> 16) >> 8 < 0) {
			if (((int32_t)b >> 16) >> 8 < 0) goto L1;
			if (((int32_t)a >> 16) >> 8 < 0) goto L2;
		}
		if (((int32_t)b >> 16) >> 8 >= 0) goto L1;
L2:;
		n2 = -1;
		n3 = -1;
		goto L3;
L1:;
		n2 = 1;
		n3 = 0;
L3:;
		n4 = n3;
		if ((int32_t)a >> 16 >= 0) {
			l2 = a;
		} else if (a >> 16 != 0x8000 || (uint16_t)a != 0) l2 = (uint32_t)sub32(0, (int32_t)a);
		else l2 = 0x7FFFFFFF;
		l3 = l2;
		if ((int32_t)b >> 16 >= 0) {
			l4 = b;
		} else if (b >> 16 != 0x8000 || (uint16_t)b != 0) l4 = (uint32_t)sub32(0, (int32_t)b);
		else l4 = 0x7FFFFFFF;
		if (l4 <= (uint32_t)shl32((int32_t)umod32(l3, l4), 1)) l = f7_9807((int32_t)l, (int32_t)((uint32_t)n4 << 16 | n2));
	} else {
		if (((int32_t)a >> 16) >> 8 >= 0) {
			l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | 0xFFFF);
			n1 = 0x7FFF;
		} else {
			l = (uint32_t)(int32_t)((uint32_t)(l >> 16) << 16 | (((uint16_t)b >> 8) << 8));
			n1 = 128 << 8 | (uint8_t)l;
		}
		l = (uint32_t)(int32_t)((uint32_t)n1 << 16 | (uint16_t)l);
	}
	return l;
}

/* F7:9C2C */
uint16_t f7_9c2c(uint32_t a, uint32_t b)
{
	uint16_t n1;
	if (b >> 16 != 0 || (uint16_t)b != 0) n1 = udiv32(a, b);
	else n1 = -1;
	return n1;
}

/* F7:9CDD */
uint16_t f7_9cdd(int32_t a, uint16_t b, uint16_t c)
{
	int32_t l;
	uint16_t n1;
	l = f7_9b3e(a, (int32_t)((uint32_t)b << 16 | c));
	if (l > -0x8000) {
		if (l < 0x7FFF) n1 = l;
		else n1 = 0x7FFF;
	} else {
		n1 = 0x8000;
	}
	return n1;
}

/* F7:9D12 */
uint16_t f7_9d12(int16_t a, int16_t b, uint8_t c)
{
	int16_t n1, n2, n3, n4, n5;
	int32_t l, l2;
	uint16_t n6;
	uint8_t k, k2, k3, k4, k5;
	if (a >> 8 >= 0) k = 0;
	else k = 1;
	k2 = k;
	if (b >> 8 >= 0) k3 = 0;
	else k3 = 1;
	k4 = k3;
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
	l = n3 * n4;
	if (c == 0) {
		k5 = c;
	} else if (c < 31) k5 = c;
	else k5 = 31;
	l2 = sar32(l, k5);
	if ((k2 ^ k4) != 0) l2 = sub32(0, l2);
	if (l2 > -0x8000) {
		if (l2 < 0x7FFF) n6 = l2;
		else n6 = 0x7FFF;
	} else {
		n6 = 0x8000;
	}
	return n6;
}

/* F7:9FAF */
void f7_9faf(int16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t b)
{
	uint16_t n1;
	b16s(p2, 0);
	if (b != 0) b16s(p3, b - 1);
	else b16s(p3, 0);
	if ((int16_t)b16(p + (uint16_t)(b16(p2) * 2)) < a) {
		if (a < (int16_t)b16(p + (uint16_t)(b16(p3) * 2))) {
			for (;;) {
				if ((uint16_t)(b16(p3) - b16(p2)) <= 1) return;
				n1 = (uint16_t)(b16(p3) + b16(p2)) >> 1;
				if ((int16_t)b16(p + (uint16_t)(n1 * 2)) <= a) b16s(p2, n1);
				else b16s(p3, n1);
			}
		}
		b16s(p2, b16(p3));
	} else {
		b16s(p3, 0);
	}
}

/* F7:A07F */
uint16_t f7_a07f(int16_t a, int16_t b, int16_t c, uint16_t d, uint16_t e)
{
	uint16_t n1, n2, n3;
	n1 = d;
	if (b < c && b < a) {
		n2 = f7_9849(c, b);
		n3 = f7_9849(e, d);
		n1 = f7_97d2(n1, f7_9cdd(f7_98e6(n3, f7_9849(a, b)), ((uint16_t)((int16_t)n2 >> 8) >> 8) << 8 | ((uint16_t)((int16_t)n2 >> 8) >> 8), n2));
	}
	return n1;
}

/* F7:A1A9 */
uint16_t f7_a1a9(uint16_t a, uint8_t *p, uint8_t *p2, uint16_t b)
{
	uint8_t f[6];
	b32s(f, 0);
	f7_9faf(a, p, f, f + 2, b);
	return f7_a07f(a, b16(p + (uint16_t)(b16(f) * 2)), b16(p + (uint16_t)(b16(f + 2) * 2)), b16(p2 + (uint16_t)(b16(f) * 2)), b16(p2 + (uint16_t)(b16(f + 2) * 2)));
}

/* F7:A525 */
uint16_t f7_a525(int16_t a, int16_t b)
{
	int16_t n2, n3, n5, n6;
	uint16_t n1, n4, n7, n8, n9, n10;
	if (b != 0) {
		if (a != 0) {
			if (a >= 0) {
				n3 = a;
			} else {
				if (a == -0x8000) {
					n2 = 0x7FFF;
					goto L1;
				}
				n3 = -a;
			}
			n2 = n3;
L1:;
			n4 = n2;
			if (b >= 0) {
				n6 = b;
			} else {
				if (b == -0x8000) {
					n5 = 0x7FFF;
					goto L2;
				}
				n6 = -b;
			}
			n5 = n6;
L2:;
			n7 = n5;
			if (n7 <= n4) n8 = 0x4000 - ((int16_t)f7_a1ed(f7_9c2c((uint32_t)(int32_t)((uint32_t)n7 << 16 | 0) >> 1, n4), geo_rom(0x7767), geo_rom(0x75FB), 91) >> 1);
			else n8 = (int16_t)f7_a1ed(f7_9c2c((uint32_t)(int32_t)((uint32_t)n4 << 16 | 0) >> 1, n7), geo_rom(0x7767), geo_rom(0x75FB), 91) >> 1;
			n9 = n8;
			if (a > 0) {
				if (b > 0) {
					n1 = n8;
					return n1;
				}
				if (a > 0 && b < 0) {
					n10 = 0x8000;
					goto L3;
				}
			}
			if (a < 0 && b < 0) {
				n1 = n8 + 0x8000;
				return n1;
			}
			n10 = -1;
L3:;
			n1 = n10 - n9;
			return n1;
		}
		if (b != 0 && b <= 0) {
			n1 = 0x8000;
			return n1;
		}
	} else if (a != 0) {
		if (a <= 0) {
			n1 = 0xC000;
			return n1;
		}
		n1 = 0x4000;
		return n1;
	}
	n1 = 0;
	return n1;
}

/* F7:A61D */
uint16_t f7_a61d(int16_t a)
{
	int16_t n1, n2, n3;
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
	n3 = f7_a1ed(n1, geo_rom(0x76B1), geo_rom(0x75FB), 91);
	if (a >> 8 < 0) n3 = -n3;
	return n3;
}

/* F7:A651 */
uint16_t f7_a651(uint16_t a)
{
	return 0x3FFF - f7_a61d(a);
}

/* F7:AEFF */
uint8_t f7_aeff(uint8_t a)
{
	uint8_t k, k2;
	k = 0;
	if (a != 0) {
		if (a != 1) {
			spas_bgnd(0x7DEF17u);
			return k;
		}
		k2 = kb(0xBB4D);
	} else {
		k2 = kb(0xBB4E);
	}
	k = k2;
	return k;
}

/* F7:AF1D */
uint8_t f7_af1d(uint8_t a)
{
	uint8_t k;
	k = 0;
	if (a != 0) {
		if (a != 1) {
			spas_bgnd(0x7DEF39u);
			return k;
		}
		if (kb(0xBB4D) != 0) return k;
	} else if (kb(0xBB4E) != 0) return k;
	k = 1;
	return k;
}

/* F7:AF5B */
void f7_af5b(uint8_t a, uint8_t b)
{
	if (b < 2) {
		if (a != 0) {
			if (a != 1) spas_bgnd(0x7DEF79u);
			else ksb(0xBB4F, b);
		} else {
			ksb(0xBB50, b);
		}
	}
}

/* F7:AF8E */
uint16_t f7_af8e(void)
{
	uint8_t f[30];
	f4_88ad(f);
	return b16(f + 22);
}
