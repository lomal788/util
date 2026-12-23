/* 주차 공간 탐지: 원본 F6 의 함수 32개 (F6:A43C–F6:B5F2). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include "geo.h"

/* F6:A43C */
void f6_a43c(void)
{
	uint8_t k, k2, k3;
	k = f4_a316();
	k2 = f4_a312();
	if (k2 != 1 || k != 1) {
		if (k2 != 2 || k != 2) {
			if (!f7_bcbf()) goto L1;
		}
		k3 = 255;
		ksb(0xBB38, k3);
		return;
	}
L1:;
	k3 = 1;
	ksb(0xBB38, k3);
}

/* F6:A473 */
void f6_a473(void)
{
	uint8_t k, k2, k3, k4, k5, k6, k7;
	k = f4_a316();
	k2 = f4_a312();
	if ((k2 == 1 && !(kb(0xBB41) & 4)) || (k2 == 2 && kb(0xBB41) & 4)) k3 = kb(0xBB41) | 1;
	else k3 = kb(0xBB41) & 0xFE;
	ksb(0xBB41, k3);
	if ((k == 1 && !(kb(0xBB41) & 8)) || (k == 2 && kb(0xBB41) & 8)) k4 = kb(0xBB41) | 2;
	else k4 = kb(0xBB41) & 0xFD;
	ksb(0xBB41, k4);
	f6_a5d5(k2, k);
	ksw(0xBB3F, f4_a633());
	ksw(0xBB3D, f4_a637());
	switch (kb(0xBB42)) {
	case 1:
		if (!f7_bcbf()) k5 = 1;
		else k5 = 255;
		ksb(0xBB38, k5);
		if (kb(0xBB41) & 1 || kb(0xBB41) & 2) {
			ksb(0xBB38, kb(0xBB37));
			ksb(0xBB42, 2);
		}
		if (kw(0xBB3B) <= kw(0xBB3F) || kw(0xBB39) <= kw(0xBB3D)) {
			ksb(0xBB38, kb(0xBB37));
			ksb(0xBB42, 2);
		}
		break;
	case 2:
		ksb(0xBB38, kb(0xBB37));
		if (f7_bcc4()) {
			ksb(0xBB42, 1);
			f6_a611();
		}
		break;
	case 0: default:
		ksb(0xBB42, 1);
		f6_a611();
		if (k2 == 1 && k == 1) ksb(0xBB37, 1);
		if (k2 == 2 && k == 2) ksb(0xBB37, 255);
		break;
	}
	if (k2 != 1) {
		if (k2 != 2) goto L1;
		k6 = kb(0xBB41) & 0xFB;
	} else {
		k6 = kb(0xBB41) | 4;
	}
	ksb(0xBB41, k6);
L1:;
	if (k != 1) {
		if (k != 2) return;
		k7 = kb(0xBB41) & 0xF7;
	} else {
		k7 = kb(0xBB41) | 8;
	}
	ksb(0xBB41, k7);
}

/* F6:A5D5 */
void f6_a5d5(uint8_t a, uint8_t b)
{
	uint8_t k, k2;
	if (kb(0xBB41) & 1) {
		if (a != 1) {
			if (a != 2) goto L1;
			k = 255;
		} else {
			k = 1;
		}
		ksb(0xBB37, k);
	}
L1:;
	if (kb(0xBB41) & 2) {
		if (b != 1) {
			if (b != 2) return;
			k2 = 255;
		} else {
			k2 = 1;
		}
		ksb(0xBB37, k2);
	}
}

/* F6:A611 */
void f6_a611(void)
{
	ksw(0xBB3B, kw(0xBB3F) + 3);
	if (kw(0xBB3B) > 254) ksw(0xBB3B, kw(0xBB3B) - 255);
	ksw(0xBB39, kw(0xBB3D) + 3);
	if (kw(0xBB39) > 254) ksw(0xBB39, kw(0xBB39) - 255);
}

/* F6:A688 */
void f6_a688(void)
{
	uint16_t n1, n2;
	uint8_t k, k2;
	k = 0;
	ksb(0xBB43, 0);
	ksb(0xBB37, 1);
	ksb(0xBB38, 1);
	ksb(0xBB42, 0);
	ksb(0xBB41, 0);
	if (cfg_92d4()) {
		ksb(0xBB43, n8(n16(NV_BASEP) + 1550));
		ksw(0x11B6, n8(n16(NV_BASEP) + 1551) * 100);
		ksw(0x11B8, n8(n16(NV_BASEP) + 1552) * 100);
		ksw(0x11BA, n8(n16(NV_BASEP) + 1553) * 100);
		ksw(0x11BC, n8(n16(NV_BASEP) + 1554) * 100);
		ksb(0x11C2, n8(n16(NV_BASEP) + 1555));
		ksb(0x11C3, n8(n16(NV_BASEP) + 1556));
		ksw(0x11BE, n8(n16(NV_BASEP) + 1557));
		ksw(0x11C0, kb(0x11BE) << 8 | n8(n16(NV_BASEP) + 1558));
		ksw(0x11C4, n8(n16(NV_BASEP) + 1560) * 100);
		ksw(0x11C6, n16(n16(NV_BASEP) + 1561));
		ksw(0x11C8, n8(n16(NV_BASEP) + 1563) * 10);
		ksw(0x11CA, n8(n16(NV_BASEP) + 1564) * 10);
		ksb(0x11CC, n8(n16(NV_BASEP) + 1565));
		ksw(0x11CD, n8(n16(NV_BASEP) + 1566) * 100);
		ksb(0x11CF, n8(n16(NV_BASEP) + 1567));
		ksw(0x11D2, n8(n16(NV_BASEP) + 1568) * 10);
		ksw(0x11D4, n8(n16(NV_BASEP) + 1569));
		ksb(0x11D0, n8(n16(NV_BASEP) + 1570));
		ksb(0x11D1, n8(n16(NV_BASEP) + 1571));
		ksb(0x11D6, n8(n16(NV_BASEP) + 1572));
		ksw(0x11D7, n8(n16(NV_BASEP) + 1573) * 10);
		ksw(0x11DB, n8(n16(NV_BASEP) + 1575));
		ksw(0x11D9, n8(n16(NV_BASEP) + 1574) * 10);
		ksw(0x11DD, n8(n16(NV_BASEP) + 1576));
		ksb(0x11DF, n8(n16(NV_BASEP) + 1577));
		ksw(0x11E0, n8(n16(NV_BASEP) + 1578) * 10);
		ksw(0x11E2, n8(n16(NV_BASEP) + 1579));
		ksw(0x11E4, kb(0x11E2) << 8 | n8(n16(NV_BASEP) + 1580));
		ksw(0x11E6, kb(0x11E4) << 8 | n8(n16(NV_BASEP) + 1581));
		ksw(0x11E8, kb(0x11E6) << 8 | n8(n16(NV_BASEP) + 1582));
		ksw(0x11EA, kb(0x11E8) << 8 | n8(n16(NV_BASEP) + 1583));
		ksw(0x11EC, kb(0x11EA) << 8 | n8(n16(NV_BASEP) + 1584));
		ksw(0x11EE, kb(0x11EC) << 8 | n8(n16(NV_BASEP) + 1585));
		ksw(0x11F0, kb(0x11EE) << 8 | n8(n16(NV_BASEP) + 1586));
		ksb(0x11F2, n8(n16(NV_BASEP) + 1587));
		ksb(0x11F3, n8(n16(NV_BASEP) + 1588));
		ksw(0x11F4, n8(n16(NV_BASEP) + 1589) * 5);
		n1 = f8_b80c();
		n2 = f8_b819();
		if (n1 == 0 || n2 == 0) {
			ksw(0x2E80, 0);
		} else {
			k = 1;
			ksw(0x2E80, (uint16_t)(n1 + n2) >> 1);
		}
		ksw(0x2E7E, n8(n16(NV_BASEP) + 1559));
		f8_8940();
		if (k != 0) {
			k2 = 1;
			ksb(0xBB44, k2);
			return;
		}
	}
	k2 = 0;
	ksb(0xBB44, k2);
}

/* F6:A832 */
void f6_a832(void)
{
	uint8_t f[22];
	uint16_t n1;
	b16s(f + 19, f4_a305());
	f[21] = f7_bcbf();
	if (kb(0xBB44) == 0) {
		f6_a688();
	} else if (kb(0xBB44) == 1) {
		b16s(f, f4_a62b());
		b16s(f + 2, f4_a62f());
		b16s(f + 4, f4_a633());
		b16s(f + 6, f4_a637());
		b16s(f + 8, f9_969a(0));
		f4_a3a9(f + 15, f + 14);
		b16s(f + 10, b16(f + 15));
		if (f[14] != 0) b16s(f + 10, -((int16_t)b16(f + 10)));
		b16s(f + 12, f4_a324());
		n1 = f4_a329();
		b16s(f + 17, n1);
		b16s(f + 12, (uint16_t)(n1 + b16(f + 12)) >> 1);
		ksb(0x33BE, f4_a4b1());
		ksw(0x33BC, f4_a3ba());
		f8_8a30(b16(f + 19), b16(f + 10), f[21], b16(f + 12), f);
		if (kb(0xBB43) != 2) {
			if (kb(0xBB43) == 3) f6_a473();
		} else {
			f6_a43c();
		}
	} else {
		spas_bgnd(0x7DA84Cu);
	}
}

/* F6:AD0C */
void f6_ad0c(void)
{
	uint8_t k, k2, k3, k4;
	k = 0;
	k2 = 0;
	for (;;) {
		ksw(0x2EB8 + k2 * 4, 0);
		ksw(0x2EAC + k2 * 4, 0);
		ksw(0x2EA0 + k2 * 4, 0);
		ksw(0x2E94 + k2 * 4, 0);
		k++;
		if (k >= 3) break;
		k2 = k;
	}
	k3 = 0;
	k4 = 0;
	for (;;) {
		ksb(0x2EE3 + k4 * 3, 0);
		ksb(0x2EE4 + k4 * 3, 0);
		k3++;
		if (k3 >= 6) break;
		k4 = k3;
	}
	ksb(0x2F05, 0);
	ksb(0x2F04, 1);
}

/* F6:AD68 */
uint16_t f6_ad68(uint16_t a, uint16_t b)
{
	uint16_t n1;
	if (a <= b) n1 = a;
	else n1 = b;
	return n1;
}

/* F6:AD73 */
uint16_t f6_ad73(uint16_t a, uint16_t b)
{
	uint16_t n1;
	if (b <= a) n1 = a;
	else n1 = b;
	return n1;
}

/* F6:AD7E */
uint16_t f6_ad7e(int16_t a, int16_t b)
{
	int16_t n1;
	if (b <= a) n1 = a;
	else n1 = b;
	return n1;
}

/* F6:AD89 */
void f6_ad89(uint8_t *p, uint16_t a)
{
	uint8_t k;
	k = 1;
	do {
		b16s(p + (3 - k) * 4, b16(p + (2 - k) * 4));
		b16s(p + (3 - k) * 4 + 2, b16(p + (2 - k) * 4 + 2));
		k++;
	} while (k < 3);
	b16s(p, kw(0x2EF5));
	b16s(p + 2, a);
}

/* F6:ADC9 */
void f6_adc9(uint8_t *p, uint8_t a)
{
	uint8_t k;
	k = 1;
	for (;;) {
		p[3 - k] = p[2 - k];
		k++;
		if (k >= 3) {
			p[0] = a;
			return;
		}
	}
}

/* F6:ADFA */
uint8_t f6_adfa(uint16_t a, uint8_t b)
{
	int8_t k3;
	uint8_t k, k2;
	k = a;
	if ((b & 1) != 1) k2 = 24;
	else k2 = 8;
	k3 = k2;
	if ((k & 1) == 1) k3 = -k3;
	return k3;
}

/* F6:AE1B */
uint8_t f6_ae1b(uint8_t a, uint8_t b, uint8_t c, uint8_t *p)
{
	uint8_t k;
	if (a != p[2] || b != p[1] || c != p[0]) k = 0;
	else k = 1;
	return k;
}

/* F6:AE36 */
uint8_t f6_ae36(uint8_t *p)
{
	uint8_t k;
	k = 0;
	if (f6_ae1b(248, 8, 248, p)) k = 1;
	if (f6_ae1b(232, 24, 232, p)) k = 2;
	if (f6_ae1b(24, 8, 24, p)) k = 4;
	if (f6_ae1b(232, 248, 232, p)) k = 8;
	if (f6_ae1b(8, 24, 8, p)) k = 16;
	if (f6_ae1b(248, 232, 248, p)) k = 32;
	if (f6_ae1b(8, 248, 8, p)) k = 64;
	if (f6_ae1b(24, 232, 24, p)) k = 128;
	return k;
}

/* F6:AEFD */
void f6_aefd(uint8_t a)
{
	ksb(0x2EC4, a | kb(0x2EC4));
}

/* F6:AF04 */
void f6_af04(uint8_t a)
{
	ksb(0x2EC4, (uint8_t)~a & kb(0x2EC4));
}

/* F6:AF0C */
void f6_af0c(uint8_t a)
{
	ksw(0x2ED1 + a * 2, kw(0x2EF5));
}

/* F6:AF18 */
uint16_t f6_af18(uint8_t a)
{
	return kw(0x2ED1 + a * 2);
}

/* F6:AF21 */
uint16_t f6_af21(uint8_t a)
{
	uint16_t n1, n2, n3, n4, n5;
	if (a >= 6) {
		n5 = 0;
	} else {
		switch (a) {
		case 0:
			n1 = kw(0x2EB8);
			n2 = kw(0x2EA0);
			goto L1;
		case 1:
			n3 = kw(0x2EB8);
			goto L2;
		case 2:
			n4 = kw(0x2EB8);
			break;
		case 3:
			n3 = kw(0x2EA0);
			goto L2;
		case 4:
			n4 = kw(0x2EA0);
			break;
		case 5: default:
			n4 = kw(0x2EAC);
			break;
		}
		n1 = n4;
		n2 = kw(0x2E94);
		goto L1;
L2:;
		n1 = n3;
		n2 = kw(0x2EAC);
L1:;
		n5 = f6_ad68(n2, n1);
	}
	return n5;
}

/* F6:AF6D */
uint8_t f6_af6d(uint8_t a)
{
	uint8_t k;
	if (a >= 6) {
		k = 0;
	} else {
		switch (a) {
		case 0:
			k = 1;
			break;
		case 1:
			k = 2;
			break;
		case 2:
			k = 4;
			break;
		case 3:
			k = 8;
			break;
		case 4:
			k = 16;
			break;
		case 5: default:
			k = 32;
			break;
		}
	}
	return k;
}

/* F6:AF9E */
uint16_t f6_af9e(uint8_t a, uint8_t b)
{
	uint16_t n1, n2, n3, n4, n5;
	if (a >= 6) {
		n5 = 0;
	} else {
		switch (a) {
		case 0:
			n1 = kw(0x2EB8 + b * 4);
			n2 = kw(0x2EA0 + b * 4);
			goto L1;
		case 1:
			n3 = kw(0x2EB8 + b * 4);
			goto L2;
		case 2:
			n4 = kw(0x2EB8 + b * 4);
			break;
		case 3:
			n3 = kw(0x2EA0 + b * 4);
			goto L2;
		case 4:
			n4 = kw(0x2EA0 + b * 4);
			break;
		case 5: default:
			n4 = kw(0x2EAC + b * 4);
			break;
		}
		n1 = n4;
		n2 = kw(0x2E94 + b * 4);
		goto L1;
L2:;
		n1 = n3;
		n2 = kw(0x2EAC + b * 4);
L1:;
		n5 = f6_ad73(n2, n1);
	}
	return n5;
}

/* F6:B034 */
void f6_b034(uint8_t a)
{
	uint16_t n1;
	ksb(0x2EDD + a, f6_ae36(km(0x2EE3 + a * 3)));
	ksw(0x2EC5 + a * 2, f6_af9e(a, 2));
	if (kb(0x2EDD + a) == 0) {
		n1 = f6_af21(a);
		if (f6_af18(a) < n1) f6_af04(f6_af6d(a));
	} else {
		f6_aefd(f6_af6d(a));
		f6_af0c(a);
	}
}

/* F6:B09C */
uint16_t f6_b09c(void)
{
	int16_t n1;
	n1 = kw(0x2E8A) - kw(0x2E92);
	return sdiv16(n1, (int16_t)f6_ad73(kw(0x2E88) - kw(0x2E90), 1));
}

/* F6:B0C3 */
uint8_t f6_b0c3(int16_t a, uint16_t b)
{
	uint8_t k, k2;
	k = 1;
	if ((uint16_t)a < 16) {
		if ((int16_t)((int16_t)((int16_t)(a * a) * 125) / 90 * (int16_t)b) / 50 <= (int16_t)kw(0x33C3) / 100) k2 = 0;
		else k2 = 1;
		k = k2;
	}
	if ((int16_t)b >> 8 < 0) k = 0;
	return k;
}

/* F6:B107 */
void f6_b107(int16_t a)
{
	int16_t n1, n2, n3, n4, n9, n12;
	int32_t l, l2;
	uint16_t n5, n6, n7, n8, n10, n11;
	uint8_t k;
	if (kw(0x2F08) != kw(0x2EF7) || kw(0x2F06) != kw(0x2EF9) || kw(0x2F0C) != kw(0x2EFB) || kw(0x2F0A) != kw(0x2EFD)) {
		n1 = kw(0x2EAE) - kw(0x2EB2);
		n2 = kw(0x2EBA) - kw(0x2EBE);
		n3 = kw(0x2E96) - kw(0x2E9A);
		n4 = kw(0x2EA2) - kw(0x2EA6);
		if (n1 < 0) n1 += 254;
		if (n2 < 0) n2 += 254;
		if (n3 < 0) n3 += 254;
		if (n4 < 0) n4 += 254;
		l = (int16_t)(n3 + n4) * (int16_t)kw(0x33C3) / 100;
		l2 = add32((int16_t)(n1 + n2) * (int16_t)kw(0x33C3) / 100, sub32(l, mul32(mul32(sdiv16(a, (int16_t)kw(0x33C1)), l), sdiv16(a, (int16_t)kw(0x33C1))) / 6566));
		n5 = f6_ad73(kw(0x2EB8) - kw(0x2EBC), kw(0x2EF5) - kw(0x2EB8));
		n6 = f6_ad73(kw(0x2EAC) - kw(0x2EB0), kw(0x2EF5) - kw(0x2EAC));
		n7 = f6_ad73(kw(0x2EA0) - kw(0x2EA4), kw(0x2EF5) - kw(0x2EA0)) + n6 + n5;
		n8 = f6_ad73(kw(0x2E94) - kw(0x2E98), kw(0x2EF5) - kw(0x2E94));
		if ((uint16_t)(n8 + n7) != 0) n9 = n8 + n7;
		else n9 = 1;
		ksw(0x2F01, div32(mul32(l2, 360), n9 * 20));
		if (kb(0x2F05) != 0) {
			n10 = kw(0x2F01);
		} else {
			if (kw(0x2EC0) == 0 || kw(0x2EB4) == 0 || kw(0x2EA8) == 0 || kw(0x2E9C) == 0) k = 0;
			else k = 1;
			ksb(0x2F05, k);
			ksw(0x2F01, 0);
			n10 = 0;
		}
		f6_ad89(km(0x2E88), n10);
		ksb(0x2F04, 0);
		ksw(0x2E82, 0);
	} else if ((int16_t)kw(0x2F01) > 0) {
		n11 = f6_b09c();
		if (!f6_b0c3(kw(0x2E82), n11)) ksw(0x2F01, f6_ad7e(0, kw(0x2F01) + n11));
		if ((int16_t)n11 >> 8 >= 0) {
			n12 = kw(0x2F01) - sdiv16((int16_t)kw(0x33C3) / 100 * 18, (int16_t)((int16_t)kw(0x2EF5) - (int16_t)kw(0x2EAC)));
			if (n12 > 0) ksw(0x2F01, f6_ad7e(0, kw(0x2F01) - n12));
		}
		ksw(0x2E82, kw(0x2E82) + 1);
		ksb(0x2F04, 1);
	}
}

/* F6:B2F3 */
void f6_b2f3(void)
{
	if (kw(0x2F08) != kw(0x2EF7)) {
		f6_ad89(km(0x2EB8), kw(0x2F08));
		f6_adc9(km(0x2EE3), f6_adfa(kw(0x2F0C), kb(0x2F09)));
		f6_adc9(km(0x2EE6), f6_adfa(kw(0x2F06), kb(0x2F09)));
		f6_adc9(km(0x2EE9), f6_adfa(kw(0x2F0A), kb(0x2F09)));
	}
	if (kw(0x2F06) != kw(0x2EF9)) {
		f6_ad89(km(0x2EAC), kw(0x2F06));
		f6_adc9(km(0x2EE6), f6_adfa(kw(0x2F06), kb(0x2F09)));
		f6_adc9(km(0x2EEC), f6_adfa(kw(0x2F06), kb(0x2F0D)));
		f6_adc9(km(0x2EF2), f6_adfa(kw(0x2F0A), kb(0x2F07)));
	}
	if (kw(0x2F0C) != kw(0x2EFB)) {
		f6_ad89(km(0x2EA0), kw(0x2F0C));
		f6_adc9(km(0x2EE3), f6_adfa(kw(0x2F0C), kb(0x2F09)));
		f6_adc9(km(0x2EEC), f6_adfa(kw(0x2F06), kb(0x2F0D)));
		f6_adc9(km(0x2EEF), f6_adfa(kw(0x2F0A), kb(0x2F0D)));
	}
	if (kw(0x2F0A) != kw(0x2EFD)) {
		f6_ad89(km(0x2E94), kw(0x2F0A));
		f6_adc9(km(0x2EE9), f6_adfa(kw(0x2F0A), kb(0x2F09)));
		f6_adc9(km(0x2EEF), f6_adfa(kw(0x2F0A), kb(0x2F0D)));
		f6_adc9(km(0x2EF2), f6_adfa(kw(0x2F0A), kb(0x2F07)));
	}
}

/* F6:B44C */
void f6_b44c(void)
{
	if (kw(0x2F06) != kw(0x2EF9)) {
		f6_b034(1);
		f6_b034(3);
		f6_b034(5);
	}
	if (kw(0x2F08) != kw(0x2EF7)) {
		f6_b034(0);
		f6_b034(1);
		f6_b034(2);
	}
	if (kw(0x2F0C) != kw(0x2EFB)) {
		f6_b034(0);
		f6_b034(3);
		f6_b034(4);
	}
	if (kw(0x2F0A) != kw(0x2EFD)) {
		f6_b034(2);
		f6_b034(4);
		f6_b034(5);
	}
}

/* F6:B4B3 */
uint8_t f6_b4b3(uint8_t *p, uint8_t *p2)
{
	uint16_t n1;
	uint8_t k;
	uint8_t *q1, *q2;
	n1 = 0;
	q1 = p;
	k = 0;
	for (;;) {
		if (b16(q1 + k * 4) != b16(p2 + k * 4)) {
			q2 = q1;
		} else {
			n1 = (n1 >> 8) << 8 | 1;
			q2 = q1;
		}
		n1 = (uint8_t)((n1 >> 8) + 1) << 8 | (uint8_t)n1;
		if (n1 >> 8 >= 3) return n1;
		q1 = q2;
		k = n1 >> 8;
	}
}

/* F6:B4DB */
uint8_t f6_b4db(void)
{
	uint8_t k, k2, k3, k4, k5;
	k = f6_b4b3(km(0x2EA0), km(0x2EB8));
	k2 = f6_b4b3(km(0x2EAC), km(0x2EB8));
	k3 = f6_b4b3(km(0x2E94), km(0x2EB8));
	k4 = f6_b4b3(km(0x2EAC), km(0x2EA0));
	k5 = f6_b4b3(km(0x2E94), km(0x2EA0));
	return f6_b4b3(km(0x2E94), km(0x2EAC)) + k5 + k4 + k3 + k2 + k;
}

/* F6:B545 */
uint8_t f6_b545(uint8_t a, uint16_t b)
{
	uint8_t k, k2, k3, k4, k5, k6, k7;
	k = 0;
	ksb(0x2E86, 0);
	ksb(0x2E85, 0);
	if ((int16_t)kw(0x2F01) <= 100) {
		f6_b44c();
		k2 = 0;
		k3 = 0;
		for (;;) {
			k4 = f6_af6d(k3);
			if (k4 & kb(0x2EC4)) {
				k5 = 60;
				if (a == 0) {
					if (k2 == 0 || k2 == 5) k6 = 1;
					else k6 = 0;
					if (k6 == 0) k5 = 195;
					if (!(kb(0x2EDD + k2) & k5)) goto L1;
				} else if (!(kb(0x2EDD + k2) & 0x3C)) goto L1;
				ksb(0x2E86, kb(0x2E86) + 1);
L1:;
				if (b <= (uint16_t)(kw(0x2EF5) - kw(0x2EC5 + k2 * 2))) ksb(0x2E85, kb(0x2E85) + 1);
			}
			k2++;
			if (k2 >= 6) break;
			k3 = k2;
		}
		ksb(0x2E84, f6_b4db());
		if ((6 - kb(0x2E84)) / 2 < kb(0x2E85)) k = 1;
		if (kb(0x2F03) == 0) {
			if (kb(0x2E86) == 0) k7 = kb(0x2E86);
			else k7 = 1;
			ksb(0x2F03, k7);
		}
	}
	return k;
}

/* F6:B5F2 */
uint8_t f6_b5f2(int16_t a)
{
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9, k10;
	f6_b2f3();
	f6_b107(a);
	if (a <= 0) k = 0;
	else k = 1;
	k2 = f6_b545(k, 20);
	if (k2 == 0) k3 = k2;
	else k3 = 1;
	k4 = k3;
	if (kb(0x2E87) == 0) k5 = kb(0x2E87);
	else k5 = 1;
	if (k5 == k4 || k2 == 0) k6 = 0;
	else k6 = 1;
	k7 = k6;
	if (k2 == 0) k8 = k2;
	else k8 = 1;
	k9 = k8;
	if (kb(0x2E87) == 0) k10 = kb(0x2E87);
	else k10 = 1;
	if (k10 != k9 && k2 == 0) ksb(0x2F03, 0);
	if (k7 != 0) ksw(0x2EFF, (int8_t)kb(0x2EE6));
	ksw(0x2EFB, kw(0x2F0C));
	ksw(0x2EFD, kw(0x2F0A));
	ksw(0x2EF7, kw(0x2F08));
	ksw(0x2EF9, kw(0x2F06));
	ksb(0x2E87, k2);
	ksw(0x2EF5, kw(0x2EF5) + 1);
	return k7;
}
