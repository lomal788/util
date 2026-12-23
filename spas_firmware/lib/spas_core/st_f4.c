/* 조향 경로와 조향각: 원본 F4 의 함수 19개 (F4:88AD–F4:ACC6). 주석의 주소가 원본 자리다. 지도는 notes/steer_map.md */
#include "geo.h"

/* F4:88AD */
void f4_88ad(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p) spas_bgnd(0x7D08B2u);
	if (p) {
		q1 = km(0x113C);
		q2 = p;
		k = 15;
		for (;;) {
			b16s(q2, b16(q1));
			if (k == 1) return;
			q1 += 2;
			q2 += 2;
			k--;
		}
	}
}

/* F4:8A4E */
void f4_8a4e(uint8_t a, uint8_t b)
{
	int16_t n1;
	uint16_t n2, n3;
	uint8_t k, k2, k3;
	if (us_min_rear() >= 30) k = 0;
	else k = 1;
	if (a != 0) {
		if (a != 1) {
			k3 = 0;
			spas_bgnd(0x7D0A82u);
			goto L1;
		}
		if ((int8_t)kb(kw(0x2A44) + 3) < 0) goto L2;
	} else if ((int16_t)kw(kw(0x2A44) + 3) > 0) goto L2;
	k2 = 0;
	goto L3;
L2:;
	k2 = 1;
L3:;
	k3 = k2;
L1:;
	n1 = -(kw(0xAE83) >> 1);
	if (f4_9a26() == 1 && kb(0xAE87) & 0x10 && b == 0 && n1 < (int16_t)kw(kw(0x2A44) + 1) && (int16_t)kw(kw(0x2A44) + 1) < 800 && k3 != 0 && k != 0) {
		n2 = f7_af8e();
		if ((uint16_t)(kw(0xAE83) + n2 + 400) <= kw(kw(0x2A44) + 19)) n3 = -400;
		else n3 = kw(0xAE83) + n2 - kw(kw(0x2A44) + 19);
		e7_9b8c(n3);
	}
}

/* F4:8AE9 */
void f4_8ae9(uint8_t *p)
{
	uint8_t f[16];
	f5_9a1d(f);
	f5_9a0b(f + 10);
	b16s(p, b16(f));
	b16s(p + 2, b16(f + 2));
	b16s(p + 6, b16(f + 4));
	if ((int16_t)b16(f + 12) >= 0) b16s(p + 4, b16(f + 12));
	else b16s(p + 4, 0);
}

/* F4:8B19 */
void f4_8b19(void)
{
	ksb(0xAE85, 0);
}

/* F4:8B1F */
void f4_8b1f(uint8_t a, uint8_t b, uint16_t c, uint16_t d, uint8_t e, uint8_t g)
{
	uint8_t k, k2, k3, k4, k5, k6;
	uint8_t *q1;
	if (b != 0) {
		q1 = km(f7_ac8a(a, f7_af3f(a)));
		ksw(0x2A44, km_at(q1));
		if ((int8_t)q1[1] < 0) kset(0xAE87, 0x04);
		f4_8a4e(a, e);
		if (kb(0xAE85) != 0 || e != 0) {
			if (kb(0xAE85) == 0 || e == 0) goto L1;
			k3 = 0;
		} else {
			e7_9b72(km(kw(0x2A44)));
			k3 = 1;
		}
		ksb(0xAE85, k3);
L1:;
		if (!f9_b371()) k4 = e7_bcb5();
		else k4 = e6_bf19();
		k5 = k4;
		if (a != 1) k6 = 1;
		else k6 = 2;
		e7_9a8a(k5, km(kw(0x2A44)), k6, e);
		e7_9b84();
		ksw(0x2A2C, e7_9b80());
		e7_be3b(km(kw(0x2A2C)), c, d, e, g);
		ksb(0xAE8E, e7_bcb9());
		ksb(0xAE8D, 0);
		ksb(0xAE8C, 0);
		ksb(0xAE8B, 0);
		ksb(0xAE8A, 0);
	} else {
		kclr(0xAE87, 0x20);
		ksb(0x2A33, 0);
		k = f7_aeff(a);
		k2 = f7_af1d(a);
		ksw(0x2A44, f7_ac8a(a, k2));
		e7_be3b(km(kw(0x2A44)), c, d, e, g);
		ksb(0xAE8C, e7_bcb9());
		if (kb(0xAE8C) != 0) {
			f7_af5b(a, k2);
			f7_abec(a, k);
		} else {
			ksw(0x2A44, f7_ac8a(a, k));
			e7_be3b(km(kw(0x2A44)), c, d, e, g);
			ksb(0xAE8D, e7_bcb9());
			f7_af5b(a, k);
		}
		if (kb(0xAE8D) != 0 || kb(0xAE8C) != 0) e7_9b63(km(kw(0x2A44)));
	}
}

/* F4:8C91 */
void f4_8c91(void)
{
	uint8_t f[163];
	uint16_t n1;
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	ksw(0x2A44, f7_ac8a(0, 0));
	ksw(0x2A2C, 0);
	q1 = km(0x2A35);
	n1 = 7;
	for (;;) {
		b16s(q1, 0);
		if (n1 == 1) break;
		q1 += 2;
		n1--;
	}
	q1[2] = 0;
	ksb(0x2A34, 0);
	ksb(0x2A33, 0);
	ksb(0xAE90, 0);
	ksb(0x2A32, 0);
	ksb(0xAE8E, 0);
	ksb(0xAE8D, 0);
	ksb(0xAE8C, 0);
	ksb(0xAE8B, 0);
	ksb(0xAE8A, 0);
	ksw(0xAE88, 0);
	ksb(0xAE87, 0);
	ksb(0xAE8F, 0);
	ksl(0x2A2E, 0);
	f4_8b19();
	ksw(0xAE83, 0);
	k = cfg_92d4();
	if (k == 0) {
		k3 = k;
	} else {
		f[111] = 0;
		k2 = 0;
		for (;;) {
			b16s(f + k2 * 2 + 67, n8(n16(NV_BASEP) + f[111] + 1428) * 10);
			b16s(f + f[111] * 2 + 77, n16(n16(NV_BASEP) + f[111] * 2 + 1433));
			f[111]++;
			if (f[111] >= 5) break;
			k2 = f[111];
		}
		q2 = nv_mem(n16(NV_BASEP));
		b16s(f + 59, n16(n16(NV_BASEP) + 1421));
		b16s(f + 61, b16(q2 + 1423));
		b16s(f + 63, q2[1425] * 10);
		b16s(f + 65, b16(q2 + 1426));
		b16s(f + 87, b16(q2 + 1443));
		f[89] = q2[1445];
		b16s(f + 90, b16(q2 + 1446));
		f[92] = q2[1448];
		b16s(f + 93, b16(q2 + 1449));
		b16s(f + 95, b16(q2 + 1451));
		b16s(f + 97, b16(q2 + 1453));
		b16s(f + 99, b16(q2 + 1455));
		b16s(f + 101, b16(q2 + 1457));
		b16s(f + 103, b16(q2 + 1459));
		b16s(f + 105, b16(q2 + 1461));
		b16s(f + 107, b16(q2 + 1463));
		b16s(f + 109, b16(q2 + 1465));
		e7_bc49(f + 59);
		q3 = nv_mem(n16(NV_BASEP));
		b16s(f + 153, n16(n16(NV_BASEP) + 860) + n16(n16(NV_BASEP) + 848));
		b16s(f + 155, b16(q3 + 862) + b16(q3 + 856));
		b16s(f + 157, b16(q3 + 854));
		b16s(f + 159, b16(q3 + 848) - b16(q3 + 852) - b16(q3 + 854));
		b16s(f + 161, b16(q3 + 852));
		e7_bc63(f + 153);
		ksw(0xAE83, n16(n16(NV_BASEP) + 862) + n16(n16(NV_BASEP) + 856));
		e7_bd4d();
		q4 = nv_mem(n16(NV_BASEP));
		b16s(f + 112, n8(n16(NV_BASEP) + 1467) * 100);
		b16s(f + 114, b16(q4 + 1468));
		b16s(f + 116, b16(q4 + 1470));
		f[118] = q4[1472];
		f[119] = q4[1473];
		b16s(f + 120, q4[1474] * 10);
		b16s(f + 122, q4[1475] * 10);
		b16s(f + 124, q4[1476] * 10);
		b16s(f + 126, q4[1477] * 100);
		b16s(f + 128, b16(q4 + 1478));
		b16s(f + 130, b16(q4 + 1480));
		b16s(f + 132, b16(q4 + 1482));
		b16s(f + 134, b16(q4 + 1484));
		b16s(f + 136, b16(q4 + 1486));
		e6_bde6(f + 112);
		e6_bdc8(f + 153);
		e6_ba2d();
		q5 = nv_mem(n16(NV_BASEP));
		b16s(f + 138, n8(n16(NV_BASEP) + 1488) * 10);
		b16s(f + 140, q5[1489] * 10);
		b16s(f + 142, b16(q5 + 1490));
		b16s(f + 144, b16(q5 + 1492));
		b16s(f + 146, b16(q5 + 1494));
		b16s(f + 148, b16(q5 + 854));
		b16s(f + 150, q5[1496] * 10);
		f[152] = q5[1497];
		f5_9917(f + 138);
		f5_9852();
		q6 = nv_mem(n16(NV_BASEP));
		b16s(f, 0 - n16(n16(NV_BASEP) + 894));
		b16s(f + 2, b16(q6 + 896));
		b16s(f + 4, 0 - b16(q6 + 898));
		f[6] = q6[900];
		f[7] = q6[901];
		b16s(f + 8, 0 - b16(q6 + 902));
		b16s(f + 10, b16(q6 + 904));
		b16s(f + 12, 0 - b16(q6 + 906));
		f[14] = q6[908];
		f[15] = q6[909];
		b16s(f + 16, 0 - b16(q6 + 910));
		b16s(f + 18, b16(q6 + 912));
		b16s(f + 20, 0 - b16(q6 + 914));
		f[22] = q6[916];
		f[23] = q6[917];
		b16s(f + 24, b16(q6 + 910));
		b16s(f + 26, b16(q6 + 912));
		b16s(f + 28, b16(q6 + 914));
		f[30] = q6[916];
		f[31] = q6[917];
		b16s(f + 32, b16(q6 + 902));
		b16s(f + 34, b16(q6 + 904));
		b16s(f + 36, b16(q6 + 906));
		f[38] = q6[908];
		f[39] = q6[909];
		b16s(f + 40, b16(q6 + 894));
		b16s(f + 42, b16(q6 + 896));
		b16s(f + 44, b16(q6 + 898));
		f[46] = q6[900];
		f[47] = q6[901];
		b16s(f + 48, q6[1498] * 10);
		b16s(f + 50, b16(q6 + 848) * 75 / 100);
		q7 = nv_mem(n16(NV_BASEP));
		b16s(f + 52, n8(n16(NV_BASEP) + 1405) * 10);
		b16s(f + 54, q7[1499] * 10);
		b16s(f + 56, b16(q7 + 1403));
		e7_9a31(f);
		e7_9a6b(f + 153);
		e7_9a7e();
		ksb(0xAE90, n8(n16(NV_BASEP) + 1420));
		k3 = 1;
	}
	ksb(0xAE86, k3);
}

/* F4:9029 */
void f4_9029(void)
{
	uint8_t f[27];
	int16_t n1, n3;
	uint16_t n2, n4;
	uint8_t k, k2, k3, k4, k5, k6;
	if (kb(0xAE86) == 0) {
		f4_8c91();
	} else if (kb(0xAE86) == 1) {
		kclr(0xAE87, 0x04);
		f[22] = f7_bc73();
		if (f[22] == 3 || f[22] == 5) {
			f[22] = f6_a8e0();
			f[25] = f9_b38f();
			f[21] = f9_b385();
			b16s(f + 23, f7_bc9a());
			f[11] = f7_bcbf();
			n1 = f9_969a(0);
			if ((!(kb(0xAE87) & 2) && f[11] != 0) || (kb(0xAE87) & 2 && f[11] == 0)) {
				kset(0xAE87, 0x01);
				kset(0xAE87, 0x10);
			}
			ksb(0xAE8E, 0);
			k = f[21];
			k2 = f[11];
			n2 = b16(f + 23);
			k3 = f[25];
			f4_8b1f(f7_b974(), k3, n1, n2, k2, k);
			if (kb(0xAE8A) == 0 && kb(0xAE8D) != 0 && kb(0xAE8C) != 0 && kb(0xAE8B) == 0) ksb(0xAE8B, 15);
			if (kb(0xAE8B) == 0) ksb(0xAE8E, kb(0xAE8D) | kb(0xAE8C));
			else ksb(0xAE8B, kb(0xAE8B) - 1);
			if (kb(0xAE8D) == 0 || kb(0xAE8C) == 0) k4 = 0;
			else k4 = 1;
			ksb(0xAE8A, k4);
			f[0] = f9_b376();
			b16s(f + 1, b16(f + 23));
			b16s(f + 1, b16(f + 1) * (int8_t)f[22]);
			f[3] = f7_bcc4();
			f[4] = f[11];
			if (n1 >> 8 >= 0) f[21] = 1;
			else f[21] = 255;
			if (n1 >= 0) n3 = n1;
			else n3 = -n1;
			n4 = f7_a1a9(n3 * 18, km(0x2F12), km(0x2F5E), 38);
			b16s(f + 5, (int8_t)f[21] * n4);
			b16s(f + 7, e7_9b96());
			b16s(f + 9, kw(0x2A44) + 1);
			e6_be04(f);
			f[12] = f9_b376();
			b16s(f + 13, b16(f + 9));
			b16s(f + 15, b16(f + 23));
			b16s(f + 15, b16(f + 15) * (int8_t)f[22]);
			f[17] = e6_bf05();
			b16s(f + 18, e6_bf15());
			f[20] = f7_bcc4();
			f5_993d(f + 12);
			if (kb(0xAE87) & 0x10) ksw(0xAE88, f4_99f0());
			if (f[11] != 0) k5 = kb(0xAE87) | 2;
			else k5 = kb(0xAE87) & 0xFD;
			ksb(0xAE87, k5);
			if (!f9_b371()) {
				e7_bcbd(km(0x2A35));
				e7_bcf7(f + 26, km(0x2A32), km(0x2A34));
				ksb(0xAE8F, e7_bcf3());
				if (!(kb(0xAE87) & 0x20) && kb(0xAE8F) == 2) {
					e7_bd81(km(0x2A2E));
					kset(0xAE87, 0x20);
				}
				if (!e7_bcb1()) goto L1;
			} else {
				f4_8ae9(km(0x2A35));
				ksb(0x2A34, 4);
				ksb(0xAE8F, 2);
				if (!e6_bf09()) goto L1;
			}
			k6 = kb(0xAE87) | 0x40;
			goto L2;
L1:;
			k6 = kb(0xAE87) & 0xBF;
L2:;
			ksb(0xAE87, k6);
			if (f[25] != 0) {
				if (kb(0xAE87) & 0x10) {
					if (kb(0xAE90) <= kb(0x2A33)) {
						if (kb(0x2A33) < 255) ksb(0x2A33, kb(0x2A33) + 1);
					} else {
						if (f7_bcc4()) goto L3;
						f[21] = kb(0x2A33) & 1;
						if ((f[11] != 0 && f[21] == 0) || (f[11] == 0 && f[21] != 0)) ksb(0x2A33, kb(0x2A33) + 1);
					}
					kclr(0xAE87, 0x10);
				}
L3:;
				if (kb(0xAE90) < kb(0x2A33)) {
					e7_bd61(0);
					e6_bee9(0);
				}
			}
		} else {
			e7_bd4d();
			e6_ba2d();
			f5_9852();
			ksw(0xAE88, 0);
			ksl(0x2A2E, 0);
			kclr(0xAE87, 0x20);
			ksb(0xAE8D, 0);
			ksb(0xAE8C, 0);
			ksb(0xAE8B, 0);
			ksb(0xAE8A, 0);
			e7_9a7e();
			f4_8b19();
		}
	} else {
		spas_bgnd(0x7D1035u);
	}
}

/* F4:9319 */
void f4_9319(void)
{
	if (kb(0xAE8F) == 3 || kb(0xAE8F) == 255) {
		e7_bd4d();
		e2_85dd();
		ksl(0x2A2E, 0);
		kclr(0xAE87, 0x20);
		e7_9a7e();
		f4_8b19();
	}
}

/* F4:9980 */
uint16_t f4_9980(void)
{
	return kw(0x2A35);
}

/* F4:9984 */
uint16_t f4_9984(void)
{
	return kw(0x2A37);
}

/* F4:9988 */
uint16_t f4_9988(void)
{
	return kw(0x2A3B);
}

/* F4:998C */
uint16_t f4_998c(void)
{
	uint16_t n1;
	if (!f9_b371()) n1 = e7_bceb();
	else n1 = f5_9a30();
	return n1;
}

/* F4:9A7E */
uint8_t f4_9a7e(void)
{
	uint8_t k;
	if (!f9_b371()) k = e7_bcef();
	else k = f5_9a3c();
	return k;
}

/* F4:9B1A */
void f4_9b1a(void)
{
	f7_82f4();
}

/* F4:9B3C */
uint16_t f4_9b3c(uint8_t a)
{
	uint16_t n1, n2;
	n1 = e4_9108(a);
	if (n1 >= 0xFFFF) n2 = n1;
	else n2 = n1 * 10;
	return n2;
}

/* F4:A261 */
void f4_a261(uint8_t *p, uint8_t *p2)
{
	b16s(p, can_net.mag392a);
	p2[0] = can_net.sign392a;
}

/* F4:A30D */
uint16_t f4_a30d(void)
{
	return can_net.tcnt_hi_4b1;
}

/* F4:ACC1 */
uint16_t f4_acc1(void)
{
	return can_net.tcnt_hi_392;
}

/* F4:ACC6 */
uint8_t f4_acc6(void)
{
	uint8_t k;
	k = 0;
	if (can_net.wheel_upd == 15) k = 1;
	return k;
}
