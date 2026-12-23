/* 주차 공간 탐지: 원본 F4 의 함수 31개 (F4:80C1–F4:A4B1). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F4:80C1 */
void f4_80c1(uint8_t *p)
{
	uint16_t n1;
	if (!p) spas_bgnd(0x7D00CAu);
	n1 = 0;
	for (;;) {
		p[n1] = 0;
		if ((uint16_t)(n1 + 1) >= 120) return;
		n1++;
	}
}

/* F4:80D9 */
uint16_t f4_80d9(uint8_t *p)
{
	uint16_t n1;
	uint8_t k;
	n1 = 0;
	if (!p) spas_bgnd(0x7D00E3u);
	if (f4_82b5(p[25], b16(p + 26), p[32]) != 1) {
		k = (uint8_t)n1 | 1;
	} else if (b16(p + 26) <= kw(0x113C)) k = (uint8_t)n1 | 2;
	else k = (uint8_t)n1 | 4;
	if (f4_82b5(p[43], b16(p + 44), p[50]) != 1) {
		n1 = (n1 >> 8) << 8 | (k | 8);
	} else if (b16(p + 44) <= kw(0x113C)) n1 = (n1 >> 8) << 8 | (k | 0x10);
	else n1 = (n1 >> 8) << 8 | (k | 0x20);
	if (f4_82b5(p[61], b16(p + 62), p[68]) != 1) {
		n1 = (n1 >> 8) << 8 | ((uint8_t)n1 | 0x40);
	} else if (p[61] != 2) n1 = (n1 >> 8) << 8 | ((uint8_t)n1 | 0x80);
	else n1 = ((n1 >> 8) | 1) << 8 | (uint8_t)n1;
	return n1;
}

/* F4:818C */
void f4_818c(uint8_t *p, uint8_t *p2)
{
	uint16_t n1;
	uint8_t *q1, *q2;
	if (p[79] == 2 && (p2[1] & 0x40 || (int16_t)kw(0x116A) < (int16_t)-((int16_t)kw(0x1146)))) {
		p2[1] &= (uint8_t)~0xC0u;
		p2[0] |= 0x01;
		ksb(0x1167, 1);
		b32s(p + 21, 0);
		if (p[0] != 1 || (int16_t)b16(p + 84) >= 0) {
			if (p[0] != 2) {
				q2 = p;
			} else {
				if ((int16_t)b16(p + 84) > 0) {
					b16s(p + 23, b16(p + 84));
					q1 = p;
					goto L1;
				}
				q2 = p;
			}
			ksw(0x1168, b16(q2 + 84));
			q1 = q2;
		} else {
			b16s(p + 23, -((int16_t)b16(p + 84)));
			q1 = p;
		}
L1:;
		if (p2[1] & 6) {
			if (q1[0] != 1 || (int16_t)b16(q1 + 39) <= (int16_t)b16(q1 + 84)) {
				if (q1[0] != 2 || (int16_t)b16(q1 + 84) <= (int16_t)b16(q1 + 39)) goto L2;
				n1 = b16(q1 + 84) - b16(q1 + 39);
			} else {
				n1 = b16(q1 + 39) - b16(q1 + 84);
			}
			b16s(q1 + 21, n1);
		}
L2:;
		if (!(p2[1] & 4) && !(p2[1] & 0x20)) ksb(0x1166, 1);
	}
}

/* F4:822D */
uint16_t f4_822d(uint8_t *p, uint16_t a, uint16_t b)
{
	if (!p) spas_bgnd(0x7D0232u);
	if (a == 0) spas_bgnd(0x7D0238u);
	for (;;) {
		if (a == 0) return a;
		a--;
		if ((b16(p + (uint16_t)(a * 4)) & b) == b) {
			a++;
			return a;
		}
	}
}

/* F4:825B */
uint16_t f4_825b(uint8_t *p, int16_t a)
{
	return b16(p + 2) + a * (int16_t)b16(p) / 1024;
}

/* F4:827E */
void f4_827e(uint8_t *p, uint16_t a, uint16_t b)
{
	if (!p) spas_bgnd(0x7D0283u);
	if (a != 0) b16s(p + 2, f4_825b(p, a));
	b16s(p + 2, b16(p + 2) - b);
}

/* F4:82A0 */
void f4_82a0(uint8_t *p, uint16_t a, uint16_t b)
{
	if (!p) spas_bgnd(0x7D02A5u);
	b16s(p, b16(p) - a);
	b16s(p + 2, b16(p + 2) - b);
}

/* F4:82B5 */
uint8_t f4_82b5(uint8_t a, uint16_t b, uint8_t c)
{
	uint8_t k;
	k = 0;
	if (a != 0 && b != 0 && c == 1) k = 1;
	return k;
}

/* F4:82CD */
void f4_82cd(uint8_t *p, uint16_t a, uint16_t b)
{
	if (f4_82b5(p[0], b16(p + 1), p[7]) == 1) {
		f4_827e(p + 3, a, b);
		f4_82a0(p + 8, a, b);
		f4_82a0(p + 12, a, b);
	}
}

/* F4:831A */
void f4_831a(uint8_t *p, uint16_t a, uint16_t b)
{
	if (!p) spas_bgnd(0x7D031Fu);
	f4_82a0(p + 1, a, b);
	f4_82cd(p + 25, a, b);
	f4_82cd(p + 43, a, b);
	f4_82cd(p + 61, a, b);
	f4_82cd(p + 79, a, b);
	f4_82cd(p + 97, a, b);
	if (p[119] != 0) f4_827e(p + 115, a, b);
}

/* F4:83A1 */
uint16_t f4_83a1(uint8_t *p, uint16_t a, uint16_t b)
{
	uint16_t n1;
	uint8_t k;
	if (!p) spas_bgnd(0x7D03A7u);
	n1 = kw(0x115C) + b;
	if (!(a & 0x180)) {
		a = ((a >> 8) | 0x12) << 8 | (uint8_t)a;
	} else {
		if ((uint8_t)a & 6) {
			if (b16(p + 21) <= n1) {
				if (kw(0x1144) < (uint16_t)(n1 - b16(p + 21))) {
					k = (a >> 8) | 8;
					goto L1;
				}
			} else if (kw(0x1142) < (uint16_t)(b16(p + 21) - n1)) {
				k = (a >> 8) | 4;
				goto L1;
			}
		}
		k = (a >> 8) | 2;
L1:;
		if ((uint8_t)a & 0x30) {
			if (b16(p + 23) <= n1) {
				if (kw(0x1144) < (uint16_t)(n1 - b16(p + 23))) {
					a = (k | 0x40) << 8 | (uint8_t)a;
					goto L2;
				}
			} else if (kw(0x1142) < (uint16_t)(b16(p + 23) - n1)) {
				a = (k | 0x20) << 8 | (uint8_t)a;
				goto L2;
			}
		}
		a = (k | 0x10) << 8 | (uint8_t)a;
	}
L2:;
	if (kb(0x1167) == 1) {
		if (!((uint8_t)a & 4) || !((uint8_t)a & 0x10)) {
			if (!((uint8_t)a & 0x20) || !((uint8_t)a & 2) || !((a >> 8) & 0x40)) return a;
		} else if (!((a >> 8) & 8)) return a;
		ksb(0x1166, 1);
	}
	return a;
}

/* F4:843D */
uint16_t f4_843d(uint16_t a, uint8_t *p)
{
	uint16_t n1, n2, n3;
	n1 = kw(0x116A);
	if (p[79] == 0 || n1 <= kw(0x1146)) n1 = -1;
	if (a <= kw(0x1150)) {
		if (kw(0x114E) < a || n1 < (uint16_t)(kw(0x115C) + kw(0x1158))) {
			n2 = kw(0x115C) + a - kw(0x114C);
		} else {
			if ((uint16_t)(kw(0x1158) + kw(0x1146) + kw(0x115C)) <= n1) {
				n3 = kw(0x115C) + a + kw(0x1146);
				return n3;
			}
			n2 = a + n1 - kw(0x1158);
		}
	} else {
		n2 = kw(0x115C);
	}
	n3 = n2;
	return n3;
}

/* F4:849F */
void f4_849f(uint8_t *p, uint8_t a, uint8_t b, uint16_t c, uint8_t *p2)
{
	uint16_t n1;
	if (!p2) spas_bgnd(0x7D04A5u);
	if (b & 0x20) {
		if ((a & 1) != 1) n1 = b16(p + 39);
		else n1 = 0;
		b16s(p2, kw(0x115C) + n1);
	}
	if (b & 4) b16s(p2, kw(0x115C));
	if (b & 2) b16s(p2, b16(p + 21) - c);
}

/* F4:84EB */
void f4_84eb(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint16_t d, uint8_t *p2)
{
	uint16_t n1;
	if (!p2) spas_bgnd(0x7D04F1u);
	if (b & 8) {
		if ((a & 1) != 1) n1 = b16(p + 39);
		else n1 = 0;
		b16s(p2, kw(0x115C) - n1);
	}
	if (b & 2) b16s(p2, b16(p + 21) - d);
	if (c & 0x80) b16s(p2, kw(0x115C));
	if (c & 0x40) b16s(p2, b16(p + 23) - d);
}

/* F4:8548 */
void f4_8548(uint8_t *p, uint16_t a)
{
	uint8_t f[12];
	int16_t n7;
	uint16_t n1, n2, n3, n4, n5, n6, n8, n9, n10, n11;
	uint8_t k;
	uint8_t *q1, *q2, *q3, *q4;
	b32s(f + 8, 0);
	b16s(f + 6, 0);
	b16s(f, 0);
	if (!p) spas_bgnd(0x7D055Cu);
	n1 = kw(0x115A) + kw(0x1140);
	if (n1 <= b16(p + 19)) {
		if (((a >> 8) & 1) << 8 != 256) {
			if (((uint8_t)a & 0x80) != 128) n2 = 0;
			else n2 = kw(0x1146);
		} else if (kb(0x1167) != 1) n2 = kw(0x1148);
		else n2 = kw(0x1158);
		b16s(f + 4, n2);
		n3 = f4_83a1(p, a, n2);
		b16s(f + 2, n3);
		n4 = f4_822d(geo_rom(0x6FBD), 63, n3);
		b16s(f + 2, n4);
		ksb(0x1164, n4);
		if (kb(0x1164) != 0) {
			n5 = b16(geo_rom(0x6FBB + (uint16_t)(((n4 >> 8) << 8 | kb(0x1164)) * 4)));
			if (!((uint8_t)n5 & 1) && kb(0x1166) == 0) {
				q1 = km(0x29B4);
				q2 = p;
				k = 60;
				for (;;) {
					b16s(q1, b16(q2));
					if (k == 1) break;
					q1 += 2;
					q2 += 2;
					k--;
				}
				ksb(0x29C6, 1);
				if (b16(p + 19) < (uint16_t)(n1 + kw(0x114A))) n6 = b16(p + 19) - n1;
				else n6 = kw(0x114A);
				n7 = n6;
				if (b16(f + 2) != 13) {
					q3 = p;
				} else if (kw(0x1146) <= b16(p + 23)) {
					q3 = p;
				} else if (((a >> 8) & 1) << 8 == 256) {
					q3 = p;
				} else {
					n5 = 5120;
					q3 = p;
				}
				if (b16(f + 2) != 43) {
					q4 = q3;
				} else if (kw(0x1146) <= b16(q3 + 21)) {
					q4 = q3;
				} else if (((a >> 8) & 1) << 8 == 256) {
					q4 = q3;
				} else {
					n5 = 272;
					q4 = q3;
				}
				if (b16(f + 2) == 48 && b16(q4 + 21) < kw(0x1146) && b16(q4 + 23) < kw(0x1146) && ((a >> 8) & 1) << 8 != 256) n5 = 5128;
				f4_849f(p, a, n5, b16(f + 4), f + 6);
				f4_84eb(p, a, n5 >> 8, n5, b16(f + 4), f);
				if ((uint8_t)n5 & 0x10) b16s(f + 6, f4_843d(b16(p + 21), p));
				if ((n5 >> 8) & 4) b16s(f, f4_843d(b16(p + 23), p));
				if ((n5 >> 8) & 0x10) {
					ksw(0x29C7, kw(0x29C7) - n7);
					b16s(f + 10, -n7);
				}
				if ((n5 >> 8) & 0x20) {
					if (((uint8_t)a & 1) != 1) n8 = b16(p + 39);
					else n8 = 0;
					b16s(f + 8, n8);
				}
				if ((n5 >> 8) & 1) b16s(f, b16(f + 6) - b16(p + 21) + b16(p + 23));
				if ((uint8_t)n5 & 8) b16s(f + 6, b16(f) - b16(p + 23) + b16(p + 21));
				b16s(f + 8, b16(f + 8) + kw(0x1168));
				if ((int16_t)b16(f) >= 0) {
					ksw(0x29CB, b16(f));
				} else {
					if (kb(0x29B4) != 1) n9 = b16(f + 8) + b16(f);
					else n9 = b16(f + 8) - b16(f);
					b16s(f + 8, n9);
					ksw(0x29CB, 0);
				}
				if ((int16_t)b16(f + 6) >= 0) ksw(0x29C9, b16(f + 6));
				else ksw(0x29C9, 0);
				f4_831a(km(0x29B4), b16(f + 10), b16(f + 8));
				if (kb(0x2A03) == 2 && kb(0x1167) == 0) {
					if ((int16_t)kw(0x116A) >= 0) n10 = kw(0x116A);
					else n10 = -((int16_t)kw(0x116A));
					if (kw(0x1146) < n10) {
						if ((int16_t)kw(0x2A08) >= 0) n11 = kw(0x2A08);
						else n11 = -((int16_t)kw(0x2A08));
						if (n11 < (uint16_t)(kw(0x29CB) + kw(0x1158))) f4_80c1(km(0x29B4));
					}
				}
			}
		}
	}
}

/* F4:87A4 */
void f4_87a4(uint8_t *p, uint16_t a)
{
	uint16_t n1, n2, n3, n4, n5;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	n1 = 0;
	n2 = 0;
	if (!p) spas_bgnd(0x7D07B1u);
	n3 = kw(0x1156) * 2 + kw(0x115C);
	if ((uint16_t)(kw(0x115C) + kw(0x1152)) <= b16(p + 19)) {
		n4 = f4_822d(geo_rom(0x70B9), 3, a);
		ksb(0x1165, n4);
		if (kb(0x1165) != 0) {
			k = *geo_rom(0x70B8 + (uint16_t)(((n4 >> 8) << 8 | kb(0x1165)) * 4));
			if (!(k & 1) && !((a >> 8) & 1) && p[79] != 2) {
				q1 = km(0x293C);
				q2 = p;
				k2 = 60;
				for (;;) {
					b16s(q1, b16(q2));
					if (k2 == 1) break;
					q1 += 2;
					q2 += 2;
					k2--;
				}
				ksb(0x294E, 2);
				if (k & 2) ksw(0x294F, n3);
				if (k & 4 && kw(0x1154) <= b16(p + 19)) {
					ksw(0x294F, n3);
					ksb(0x294D, 2);
					ksw(0x2951, kw(0x2953));
				}
				if (k & 8) n1 -= b16(p + 19) - n3;
				if (k & 0x10) {
					if (((uint8_t)a & 1) != 1) n5 = b16(p + 39);
					else n5 = 0;
					n2 = n5;
					ksw(0x2953, kw(0x2951));
				}
				f4_831a(km(0x293C), n1, n2);
			}
		}
	}
}

/* F4:888F */
void f4_888f(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7D0894u);
	if (p) {
		q1 = km(0x113C);
		q2 = p;
		k = 15;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) {
				f4_88ff();
				return;
			}
			q1 += 2;
			q2 += 2;
			k--;
		}
	}
	f4_88ff();
}

/* F4:88C7 */
void f4_88c7(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7D08CCu);
	if (p) {
		q1 = km(0x115A);
		q2 = p;
		k = 5;
		for (;;) {
			b16s(q1, b16(q2));
			if (k == 1) {
				f4_88ff();
				return;
			}
			q1 += 2;
			q2 += 2;
			k--;
		}
	}
	f4_88ff();
}

/* F4:88FF */
void f4_88ff(void)
{
	ksb(0x1164, 0);
	ksb(0x1165, 0);
	f4_80c1(km(0x29B4));
	f4_80c1(km(0x293C));
	ksb(0x1166, 0);
	ksb(0x1167, 0);
	ksl(0x1168, 0);
}

/* F4:8922 */
void f4_8922(uint8_t *p)
{
	uint8_t f[122];
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7D092Bu);
	f4_88ff();
	if (p && (int16_t)kw(0x115A) > 0 && kw(0x1140) != 0) {
		ksw(0x116A, f3_bfa8(p));
		q1 = p;
		q2 = f + 2;
		k = 60;
		for (;;) {
			b16s(q2, b16(q1));
			if (k == 1) break;
			q1 += 2;
			q2 += 2;
			k--;
		}
		b16s(f, f4_80d9(f + 2));
		if (kw(0x113E) <= b16(f + 21) && f[1] & 6 && f[1] & 0x30 && (f[1] & 0x20 || b16(f) & 0x180)) {
			f[19] = 2;
			b16s(f + 23, 0);
			f[1] &= (uint8_t)~0x06u;
			f[1] |= 0x01;
		}
		f4_818c(f + 2, f);
		f4_8548(f + 2, b16(f));
		f4_87a4(f + 2, b16(f));
	}
}

/* F4:89C2 */
uint8_t f4_89c2(uint8_t *p)
{
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4;
	k = 0;
	if (!p) spas_bgnd(0x7D09CAu);
	if (p) {
		if (kw(0x115A) == 0 || kw(0x1142) == 0) {
			f4_80c1(km(0x29B4));
			q1 = km(0x29B4);
			q2 = p;
			k2 = 60;
			for (;;) {
				b16s(q2, b16(q1));
				if (k2 == 1) return k;
				q1 += 2;
				q2 += 2;
				k2--;
			}
		}
		q3 = km(0x29B4);
		q4 = p;
		k3 = 60;
		for (;;) {
			b16s(q4, b16(q3));
			if (k3 == 1) break;
			q3 += 2;
			q4 += 2;
			k3--;
		}
		k = kb(0x1164);
	}
	return k;
}

/* F4:8A08 */
uint8_t f4_8a08(uint8_t *p)
{
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4;
	k = 0;
	if (!p) spas_bgnd(0x7D0A10u);
	if (p) {
		if (kw(0x115A) == 0 || kw(0x1142) == 0) {
			f4_80c1(km(0x293C));
			q1 = km(0x293C);
			q2 = p;
			k2 = 60;
			for (;;) {
				b16s(q2, b16(q1));
				if (k2 == 1) return k;
				q1 += 2;
				q2 += 2;
				k2--;
			}
		}
		q3 = km(0x293C);
		q4 = p;
		k3 = 60;
		for (;;) {
			b16s(q4, b16(q3));
			if (k3 == 1) break;
			q3 += 2;
			q4 += 2;
			k3--;
		}
		k = kb(0x1165);
	}
	return k;
}

/* F4:A2E5 */
uint16_t f4_a2e5(void)
{
	return can_net.speed;
}

/* F4:A305 */
uint16_t f4_a305(void)
{
	return can_net.v220;
}

/* F4:A312 */
uint8_t f4_a312(void)
{
	return can_net.dir_b44;
}

/* F4:A316 */
uint8_t f4_a316(void)
{
	return can_net.dir_b46;
}

/* F4:A324 */
uint16_t f4_a324(void)
{
	return f4_a2e5();
}

/* F4:A329 */
uint16_t f4_a329(void)
{
	return f4_a2e5();
}

/* F4:A3A9 */
void f4_a3a9(uint8_t *p, uint8_t *p2)
{
	b16s(p, can_net.mag220b);
	p2[0] = can_net.sign220b;
}

/* F4:A3BA */
uint16_t f4_a3ba(void)
{
	return 4000;
}

/* F4:A4B1 */
uint8_t f4_a4b1(void)
{
	return can_net.v220_ok;
}
