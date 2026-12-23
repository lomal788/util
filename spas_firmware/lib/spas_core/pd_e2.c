/* 주차 공간 탐지: 원본 E2 의 함수 64개 (E2:829D–E2:BF86). 주석의 주소가 원본 자리다. 지도는 notes/park_detect_map.md */
#include <string.h>
#include "geo.h"

/* E2:829D */
void e2_829d(void)
{
	uint8_t f[55];
	uint16_t n1, n2, n3;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6;
	f[54] = 0;
	k = cfg_92d4();
	if (k == 0) {
		k2 = k;
	} else {
		q1 = nv_mem(n16(NV_BASEP));
		b16s(f, n16(n16(NV_BASEP) + 918));
		b16s(f + 2, b16(q1 + 920));
		b16s(f + 4, b16(q1 + 922));
		b16s(f + 6, b16(q1 + 858) + b16(q1 + 856) + b16(q1 + 862));
		b16s(f + 8, b16(q1 + 850) + b16(q1 + 848) + b16(q1 + 860));
		f[10] = q1[924];
		b16s(f + 11, b16(q1 + 925));
		b16s(f + 13, b16(q1 + 927));
		f[15] = q1[929];
		f[16] = q1[930];
		f[17] = q1[931];
		f[18] = q1[932];
		f[19] = q1[933];
		f[20] = q1[934];
		f[28] = q1[943];
		f[29] = q1[944];
		f[30] = cfg_99ea();
		q2 = nv_mem(n16(NV_BASEP));
		b16s(f + 31, n16(n16(NV_BASEP) + 945));
		b16s(f + 33, b16(q2 + 947));
		f[35] = q2[949];
		f[21] = q2[950];
		f[22] = q2[951];
		b16s(f + 23, b16(q2 + 952));
		f[25] = q2[954];
		f[26] = q2[955];
		f[27] = q2[956];
		f3_be43(f);
		q3 = nv_mem(n16(NV_BASEP));
		b16s(f + 36, 0 - n16(n16(NV_BASEP) + 870));
		b16s(f + 38, b16(q3 + 872));
		b16s(f + 40, 0 - b16(q3 + 874));
		f[42] = q3[876];
		f[43] = q3[877];
		f[52] = q3[935];
		/* 원본은 f[44]–f[51] 을 채우지 않는다. 같은 틱에 바로 앞서 돈 F8:B440 이 그 자리에 남긴 것이 쓰인다: 제 지역 변수 셋(NV +957 +958, 준비 표시)과
		 * 돌아올 주소 F8:B52B. E1:845C 가 앞의 넷을 둘째 센서의 각도와 거리로 읽으므로(거리 504 또는 248 mm) 같은 값을 넣는다. 뒤의 넷은 읽는 곳이 없다 */
		f[44] = n8(n16(NV_BASEP) + 957);
		f[45] = n8(n16(NV_BASEP) + 958);
		f[46] = f8_b440_left;
		f[47] = 0xF8;
		memset(f + 48, 0, 4);
		f3_be9b(f + 36);
		ksw(0xA3F4, n16(n16(NV_BASEP) + 937));
		ksw(0xA3F8, n16(n16(NV_BASEP) + 939));
		ksw(0xA3F6, n16(n16(NV_BASEP) + 941));
		q4 = km(0x1406);
		n1 = 60;
		for (;;) {
			b16s(q4, 0);
			if (n1 == 1) break;
			q4 += 2;
			n1--;
		}
		q5 = km(0x138E);
		n2 = 60;
		for (;;) {
			b16s(q5, 0);
			if (n2 == 1) break;
			q5 += 2;
			n2--;
		}
		ksb(0xA437, 0);
		ksb(0xA436, 0);
		q6 = km(0xA3FA);
		n3 = 24;
		for (;;) {
			b16s(q6, 0);
			if (n3 == 1) break;
			q6 += 2;
			n3--;
		}
		ksl(0xA42B, 0x1B5807D0);
		ksl(0xA42F, 3000);
		ksw(0xA433, 1500);
		ksb(0xA435, 1);
		k2 = 1;
	}
	ksb(0xA42A, k2);
}

/* E2:844B */
void e2_844b(void)
{
	uint8_t f[12];
	uint16_t n1;
	uint8_t k, k2, k3;
	if (kb(0xA42A) == 0) {
		e2_829d();
	} else if (kb(0xA42A) == 1) {
		if (kb(0xA437) == 0) {
			e2_85dd();
		} else {
			n1 = f7_bc9f();
			b16s(f + 10, n1);
			if (n1 <= 255) k = n1;
			else k = 255;
			f[9] = k;
			f[8] = f6_a8e0();
			if (f[8] != 255) {
				if (f[8] != 1) f[8] = 0;
				else f[8] = 1;
			} else {
				f[8] = 255;
			}
			f3_bdc1(f[9], f[8]);
			f[9] = f9_b38f();
			f[8] = f7_bcbf();
			if (kb(0x1416) != 0) {
				if (f[9] == 0 || f[8] == 0 || kb(0xA3FA) != 0) goto L1;
				ksw(0xA3FB, kw(0x1419));
				ksw(0xA3FD, kw(0x141D));
				ksb(0xA3FF, e2_86e2(0));
				f8_b78c(f);
				ksw(0xA400, b16(f));
				ksw(0xA402, b16(f + 2));
				ksw(0xA404, b16(f + 6));
				f8_b7d7(0, f);
				ksw(0xA406, b16(f));
				ksw(0xA40A, b16(f + 2));
				ksw(0xA40E, b16(f + 6));
				f8_b7d7(1, f);
				ksw(0xA408, b16(f));
				ksw(0xA40C, b16(f + 2));
				ksw(0xA410, b16(f + 6));
				k2 = 1;
			} else {
				k2 = 0;
			}
			ksb(0xA3FA, k2);
L1:;
			if (kb(0x139E) == 0) {
				k3 = kb(0x139E);
			} else {
				if (f[9] == 0 || f[8] == 0 || kb(0xA412) != 0) return;
				ksw(0xA413, kw(0x13A1));
				ksw(0xA415, kw(0x13A5));
				ksb(0xA417, e2_87bb(0));
				f8_b76d(f);
				ksw(0xA418, b16(f));
				ksw(0xA41A, b16(f + 2));
				ksw(0xA41C, b16(f + 6));
				f8_b7ab(0, f);
				ksw(0xA41E, b16(f));
				ksw(0xA422, b16(f + 2));
				ksw(0xA426, b16(f + 6));
				f8_b7ab(1, f);
				ksw(0xA420, b16(f));
				ksw(0xA424, b16(f + 2));
				ksw(0xA428, b16(f + 6));
				k3 = 1;
			}
			ksb(0xA412, k3);
		}
	} else {
		spas_bgnd(0x788456u);
	}
}

/* E2:85B9 */
void e2_85b9(void)
{
	if (kb(0xA42A) != 0) {
		if (kb(0xA42A) != 1) {
			spas_bgnd(0x7885C2u);
			return;
		}
		if (kb(0xA437) != 0) {
			f3_bdf8();
			ksb(0xA436, f3_bee0());
			return;
		}
		e2_85dd();
	}
}

/* E2:8619 */
void e2_8619(uint8_t a)
{
	uint16_t n1, n2;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	if (a < 10) {
		switch (a) {
		case 0:
			goto L1;
		case 1:
			k = 63;
			break;
		case 2:
			k = 42;
			break;
		case 3:
			k = 21;
			break;
		case 4:
			k = 15;
			break;
		case 5:
			k = 5;
			break;
		case 6:
			k = 10;
			break;
		case 7:
			k = 51;
			break;
		case 8:
			k = 17;
			break;
		case 9: default:
			k = 34;
			break;
		}
		k2 = k;
		goto L2;
	}
L1:;
	k2 = 0;
L2:;
	if (k2 & 1) {
		q1 = km(0x138E);
		n1 = 60;
		for (;;) {
			b16s(q1, 0);
			if (n1 == 1) break;
			q1 += 2;
			n1--;
		}
	}
	if (k2 & 2) {
		q2 = km(0x1406);
		n2 = 60;
		for (;;) {
			b16s(q2, 0);
			if (n2 == 1) break;
			q2 += 2;
			n2--;
		}
	}
	if (k2 & 4) f7_abac();
	if (k2 & 8) f7_abcc();
	if (k2 & 0x10) f7_ac33(1);
	if (k2 & 0x20) f7_ac33(0);
}

/* E2:86E2 */
uint8_t e2_86e2(uint8_t a)
{
	uint8_t k, k2;
	k = 0;
	if (a != 1) {
		if (kb(0x1443) != 1) return k;
		k2 = 1;
	} else {
		k2 = kb(0xA3FF);
	}
	k = k2;
	return k;
}

/* E2:87A3 */
void e2_87a3(void)
{
	ksb(0xA437, 1);
	f8_b8ba();
}

/* E2:87AE */
void e2_87ae(void)
{
	ksb(0xA437, 0);
}

/* E2:87BB */
uint8_t e2_87bb(uint8_t a)
{
	uint8_t k, k2;
	k = 0;
	if (a != 1) {
		if (kb(0x13CB) != 1) return k;
		k2 = 1;
	} else {
		k2 = kb(0xA417);
	}
	k = k2;
	return k;
}

/* E2:8E5D */
void e2_8e5d(uint8_t *p)
{
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4;
	if (!f7_bcab()) {
		if (p[0] != 2) {
			q3 = km(0x1406);
			q4 = p;
			k2 = 60;
			for (;;) {
				b16s(q3, b16(q4));
				if (k2 == 1) break;
				q3 += 2;
				q4 += 2;
				k2--;
			}
		} else {
			q1 = km(0x138E);
			q2 = p;
			k = 60;
			for (;;) {
				b16s(q1, b16(q2));
				if (k == 1) break;
				q1 += 2;
				q2 += 2;
				k--;
			}
		}
		f7_ab66(p[0]);
	}
}

/* E2:8E91 */
uint8_t *e2_8e91(void)
{
	return km(0x1406);
}

/* E2:8E95 */
uint8_t *e2_8e95(void)
{
	return km(0x138E);
}

/* E2:8E99 */
void e2_8e99(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e)
{
	f3_bd5a(p, a, b, p2, c, d, e >> 8);
}

/* E2:8EB8 */
void e2_8eb8(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e)
{
	f3_bcf2(p, a, b, p2, c, d, e >> 8);
}

/* E2:8ED7 */
void e2_8ed7(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e)
{
	f3_bc82(p, a, b, p2, c, d, e >> 8);
}

/* E2:8EF6 */
void e2_8ef6(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e)
{
	f3_bc12(p, a, b, p2, c, d, e >> 8);
}

/* E2:9102 */
uint8_t e2_9102(uint8_t *p)
{
	uint8_t k;
	k = 1;
	if (!p) spas_bgnd(0x78910Cu);
	if (p && p[813] + p[811] > 0) k = 0;
	return k;
}

/* E2:9138 */
uint8_t *e2_9138(uint8_t *p)
{
	uint8_t *q1, *q2;
	q1 = 0;
	if (!p) spas_bgnd(0x789141u);
	if (p) {
		if (p[810] != 0) q2 = km(0xAAE6);
		else q2 = km(0xAB13);
		q1 = q2;
	}
	return q1;
}

/* E2:9168 */
void e2_9168(uint8_t *p)
{
	uint8_t k;
	uint8_t *q1, *q2;
	if (p) {
		q1 = e2_9138(p);
		q2 = p + 765;
		k = 0;
		for (;;) {
			q1[0] = q2[0];
			q1 += 1;
			q2 += 1;
			k++;
			if (k >= 45) return;
		}
	}
}

/* E2:9197 */
uint8_t *e2_9197(uint8_t *p)
{
	uint8_t *q1, *q2;
	q1 = 0;
	if (!p) spas_bgnd(0x7891A0u);
	if (p) {
		if (p[810] != 0) q2 = km(0xAB13);
		else q2 = km(0xAAE6);
		q1 = q2;
	}
	return q1;
}

/* E2:91C7 */
void e2_91c7(uint8_t *p)
{
	if (!p) spas_bgnd(0x7891CCu);
	if (p) p[810] = p[810] ^ 1;
}

/* E2:91E1 */
uint8_t e2_91e1(uint8_t *p, uint8_t *p2)
{
	uint16_t n1;
	uint8_t k, k2, k3;
	k = 1;
	k2 = e2_9102(p);
	if (!p) spas_bgnd(0x7891F4u);
	if (p && k2 == 0) {
		n1 = b16(p2) - b16(p + p[812] * 17);
		if ((int16_t)n1 < (int16_t)kw(0xA439)) {
			if (p2[6] != 0 || (int16_t)n1 >> 8 < 0) {
				k = 0;
				return k;
			}
			k3 = e2_9243(p, p2);
		} else {
			k3 = 1;
		}
		k = k3;
	}
	return k;
}

/* E2:9243 */
uint8_t e2_9243(uint8_t *p, uint8_t *p2)
{
	int16_t n3, n4, n8;
	uint16_t n1, n2, n5, n6, n7, n9, n10;
	uint8_t k;
	uint8_t *q1, *q2;
	k = p[812];
	q1 = p + k * 17;
	if ((int16_t)b16(p2 + 2) < (int16_t)b16(q1 + 2)) n1 = b16(q1 + 2) - b16(p2 + 2);
	else n1 = b16(p2 + 2) - b16(q1 + 2);
	if (n1 > 50 || q1[10] & 0x80) {
		if (q1[10] & 0x80) {
			b16s(q1 + 2, b16(p2 + 2));
			n6 = 5;
			if ((int16_t)b16(p2 + 2) < 0) n6 = -5;
			b16s(p2 + 2, b16(p2 + 2) + n6);
			b16s(q1 + 6, (int16_t)b16(p2 + 2) / 10);
			b16s(q1 + 4, b16(p2 + 4));
			q1[9] = 1;
			q1[10] &= (uint8_t)~0x80u;
			e2_a675(p, b16(p2 + 7));
			e2_a6b0(p, p2[9]);
			if (k != 0 || p[813] > 1) {
				n7 = 0;
				if (p[813] != 0) n7 = p[813] - 1;
				if (k != 0) n7 = k - 1;
				q2 = p + (uint16_t)(n7 * 17);
				n8 = b16(p + k * 17 + 2) - b16(q2 + 2);
				n9 = kw(0xA43D);
				if (n8 >= 0) n10 = n8;
				else n10 = -n8;
				if (n9 <= n10) {
					q1[10] = (q1[10] & 0xFE) | 1;
					if (q2[10] & 1) q2[10] &= (uint8_t)~0x01u;
				}
			}
		}
	} else {
		if (q1[9] < 4) {
			n2 = b16(q1 + 6) * q1[9];
			n3 = 5;
			if ((int8_t)p2[2] < 0) n3 = -5;
			n4 = (int16_t)((int16_t)b16(p2 + 2) + n3) / 10 + n2;
			q1[9]++;
			n5 = sdiv16(n4, q1[9]);
			b16s(q1 + 6, n5);
			b16s(q1 + 2, n5 * 10);
			b16s(q1 + 4, b16(p2 + 4));
		}
		e2_a675(p, b16(p2 + 7));
		e2_a6b0(p, p2[9]);
	}
	return 0;
}

/* E2:93E2 */
void e2_93e2(uint8_t *p)
{
	uint8_t k, k2, k3;
	uint8_t *q1;
	if (p) {
		q1 = p + 765;
		k = 0;
		k2 = p[816];
		while (k2 < 45) {
			q1[k] = k2;
			if (p[k2 * 17 + 10] & 0x80) p[814] = k;
			k++;
			k2++;
		}
		k3 = 0;
		for (;;) {
			if (k >= 45) return;
			q1[k] = k3;
			if (p[k3 * 17 + 10] & 0x80) p[814] = k;
			k3++;
			k++;
		}
	}
}

/* E2:945B */
void e2_945b(uint8_t *p, uint8_t *p2)
{
	int16_t n2;
	uint16_t n1, n3, n4;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	uint8_t *q1, *q2, *q3;
	if (!p) spas_bgnd(0x789462u);
	if (p) {
		k = p[811];
		k2 = 1;
		q1 = p + k * 17;
		b16s(q1, b16(p2));
		b16s(q1 + 2, b16(p2 + 2));
		if ((int16_t)b16(p2 + 2) <= 0) n1 = b16(p2 + 2) - 5;
		else n1 = b16(p2 + 2) + 5;
		b16s(p2 + 2, n1);
		b16s(q1 + 6, (int16_t)b16(p2 + 2) / 10);
		b16s(q1 + 4, b16(p2 + 4));
		q1[14] = 0;
		q1[10] &= (uint8_t)~0x01u;
		q1[10] &= (uint8_t)~0x7Eu;
		q1[10] = (q1[10] & 0x7F) | ((uint8_t)(p2[6] << 7) & 0x80);
		if (p2[6] == 1) {
			q1[8] = 32;
		} else {
			q1[8] = 1;
			if (p2[10] == 1) {
				b16s(q1 + 12, b16(p2 + 7));
				k3 = p2[9];
				goto L1;
			}
		}
		b16s(q1 + 12, 0);
		k3 = 0;
L1:;
		q1[16] = k3;
		q1[9] = 1;
		q1[11] = 0;
		n2 = b16(p + k * 17 + 2) - b16(p + p[812] * 17 + 2);
		n3 = kw(0xA43D);
		if (n2 >= 0) n4 = n2;
		else n4 = -n2;
		if (n3 <= n4) {
			if (!(p[p[812] * 17 + 10] & 1)) {
				q2 = q1;
				k4 = (q1[10] & 0xFE) | 1;
			} else {
				q2 = p + p[812] * 17;
				k4 = p[p[812] * 17 + 10] & 0xFE;
			}
			q2[10] = k4;
		}
		p[812] = k;
		k5 = k + 1;
		if (p[813] < k5) {
			p[813] = k5;
			k2 = 0;
		}
		k6 = k5 % 45;
		p[811] = k6;
		if (k2 != 0) {
			q3 = p;
			k7 = k6;
		} else {
			q3 = p;
			k7 = 0;
		}
		q3[816] = k7;
		q3[815] = k2;
		e2_93e2(q3);
	}
}

/* E2:95B8 */
uint8_t e2_95b8(uint8_t *p, uint16_t a, uint8_t b)
{
	int16_t n1;
	int8_t k, k2;
	uint8_t *q1;
	k = 0;
	if (p) {
		k2 = p[817];
		q1 = p + 765;
		n1 = b16(p + 821) - a;
		if (n1 < 0) {
			k2 = 0;
			for (;;) {
				if ((int8_t)p[817] <= k2) return k;
				if (n1 <= (int16_t)b16(p + q1[k2] * 17) || p[q1[k2] * 17 + 10] & 1 & b) goto L1;
				k2++;
			}
		}
		for (;;) {
			if (k2 <= 0) return k;
			if ((int16_t)b16(p + q1[k2] * 17) <= n1 || p[q1[k2] * 17 + 10] & 1 & b) goto L1;
			k2--;
		}
L1:;
		k = k2;
	}
	return k;
}

/* E2:969E */
uint8_t e2_969e(uint8_t *p, int16_t a, uint8_t b)
{
	int16_t n2, n3;
	uint16_t n1;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	k = 0;
	n1 = 0;
	q1 = p + 765;
	if (p) {
		if (p[813] != 0) n1 = p[813] - 1;
		k2 = n1;
		if (b != 0) {
			while (k2 != 0) {
				if (p[q1[k2] * 17 + 10] & 1) {
					if ((int16_t)b16(p + 821) < (int16_t)b16(p + q1[k2] * 17)) n2 = b16(p + q1[k2] * 17) - b16(p + 821);
					else n2 = b16(p + 821) - b16(p + q1[k2] * 17);
					if (n2 <= 2600 && (int16_t)b16(p + q1[k2] * 17) < (int16_t)b16(p + q1[k2 - 1] * 17)) {
						n1 = k2 - 1;
						break;
					}
				}
				k2--;
			}
		}
		k = n1;
		if ((int16_t)((int16_t)b16(p + 821) - (int16_t)b16(p + q1[n1] * 17)) < a) {
			n3 = b16(p + 821) - a;
			q2 = q1;
			for (;;) {
				if ((int16_t)n1 < 0) return k;
				if ((int16_t)b16(p + q2[(uint8_t)n1] * 17) <= n3) {
					k = n1;
					return k;
				}
				n1--;
			}
		}
	}
	return k;
}

/* E2:9865 */
void e2_9865(uint8_t *p)
{
	uint8_t *q1;
	if (p) {
		q1 = e2_9138(p);
		b16s(p + 825, b16(p + q1[0] * 17));
		b16s(p + 827, b16(km_off(p, q1[p[818] - 1] * 17)));      /* 살아 있는 구간이 없으면(p[818] = 0) 원본은 표 바로 앞 바이트를 색인으로 써서 엉뚱한 RAM 을 읽는다. 그 값은 p[818] 을 보는 쪽에서 버려진다 */
		b16s(p + 835, (int16_t)((int16_t)b16(p + 825) + (int16_t)b16(p + 827)) / 2);
		b16s(p + 831, b16(p + 825));
		b16s(p + 829, b16(p + 833) - (int16_t)b16(p + 837) * (int16_t)((int16_t)b16(p + 835) - (int16_t)b16(p + 831)) / 1000);
	}
}

/* E2:98FA */
void e2_98fa(uint8_t *p, int16_t a, uint16_t b, uint8_t c)
{
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3;
	if (p) {
		e2_9168(p);
		q1 = e2_9138(p);
		q2 = e2_9197(p);
		if ((int16_t)b16(p + q1[0] * 17) < (int16_t)((int16_t)b16(p + 821) - a)) {
			p[817] = e2_969e(p, a, c);
			p[816] = e2_95b8(p, a + b, 0);
			k = 0;
			while (k < p[816]) {
				p[q1[k] * 17 + 8] = 8;
				k++;
			}
			k2 = 0;
			p[819] = 0;
			p[818] = 0;
			while (k <= p[817]) {
				q3 = p + q1[k] * 17;
				p[819]++;
				if (q3[10] & 0x80) {
					q3[8] = 32;
				} else {
					q3[8] = 1;
					q2[k2] = q1[k];
					k2++;
				}
				k++;
			}
			p[818] = k2;
			for (;;) {
				if (p[813] <= k) {
					e2_91c7(p);
					return;
				}
				p[q1[k] * 17 + 8] = 8;
				k++;
			}
		}
		p[817] = 0;
		p[816] = 0;
		p[818] = 0;
	}
	e2_91c7(p);
}

/* E2:9A2F */
void e2_9a2f(uint8_t *p, int16_t a, uint16_t b, uint8_t c, uint8_t d)
{
	uint8_t *q1;
	if (p) {
		e2_9168(p);
		q1 = e2_9138(p);
		if ((int16_t)((int16_t)b16(p + 821) - a) <= (int16_t)b16(p + q1[0] * 17)) {
			p[817] = 0;
			p[816] = 0;
			p[818] = 0;
		} else {
			p[817] = e2_969e(p, a, c);
			p[816] = e2_95b8(p, a + b, 0);
			e2_9aac(p, d);
		}
	}
	e2_91c7(p);
}

/* E2:9AAC */
void e2_9aac(uint8_t *p, uint8_t a)
{
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3;
	q1 = e2_9138(p);
	q2 = e2_9197(p);
	k = 0;
	while (k < p[816]) {
		p[q1[k] * 17 + 8] = 8;
		k++;
	}
	k2 = 0;
	p[819] = 0;
	p[818] = 0;
	while (k <= p[817]) {
		q3 = p + q1[k] * 17;
		p[819]++;
		if (a != 2) {
			if (a != 1) {
				if (!(q3[10] & 0x80)) goto L1;
			} else if (!(q3[10] & 0x80) && (int8_t)q3[11] <= 0) goto L1;
		} else if (!(q3[10] & 0x80) && (int8_t)q3[11] > 0) goto L1;
		q3[8] = 32;
		goto L2;
L1:;
		q3[8] = 1;
		q2[k2] = q1[k];
		k2++;
L2:;
		k++;
	}
	p[818] = k2;
	for (;;) {
		if (p[813] <= k) return;
		p[q1[k] * 17 + 8] = 8;
		k++;
	}
}

/* E2:9C1C */
void e2_9c1c(uint8_t *p)
{
	int32_t l, l2, l3, l4, l7, l8, l9;
	int8_t k, k2, k3;
	uint16_t n1, n2;
	uint32_t l5, l6;
	uint8_t *q1, *q2, *q3;
	if (p) {
		q1 = e2_9138(p);
		l = 0;
		l2 = 0;
		l3 = 0;
		l4 = 0;
		l5 = 0;
		if (p[818] < 4) {
			b16s(p + 837, 0);
			n2 = 0;
		} else {
			k = 0;
			k2 = 0;
			for (;;) {
				q2 = p + q1[k2] * 17;
				l = add32((int16_t)b16(q2 + 6), l);
				l5 = (uint32_t)(int32_t)((uint32_t)(l5 >> 16) << 16 | (uint16_t)((uint16_t)l5 + 1));
				if ((uint16_t)l5 == 0) l5 = (uint32_t)(int32_t)((uint32_t)(uint16_t)((l5 >> 16) + 1) << 16 | (uint16_t)l5);
				l3 = add32((int16_t)b16(q2), l3);
				k++;
				if (k >= 4) break;
				k2 = k;
			}
			if (l5 >> 16 != 0 || (uint16_t)l5 != 0) l = div32(mul32(l, 10), (int32_t)l5);
			l6 = 0;
			k3 = p[818] - 4;
			while (k3 < (int8_t)p[818]) {
				q3 = p + q1[k3] * 17;
				l2 = add32((int16_t)b16(q3 + 6), l2);
				l6 = (uint32_t)(int32_t)((uint32_t)(l6 >> 16) << 16 | (uint16_t)((uint16_t)l6 + 1));
				if ((uint16_t)l6 == 0) l6 = (uint32_t)(int32_t)((uint32_t)(uint16_t)((l6 >> 16) + 1) << 16 | (uint16_t)l6);
				l4 = add32((int16_t)b16(q3), l4);
				k3++;
			}
			if (l6 >> 16 != 0 || (uint16_t)l6 != 0) {
				l2 = div32(mul32(l2, 10), (int32_t)l6);
				l3 = div32(l3, (int32_t)l6);
				l4 = div32(l4, (int32_t)l6);
			}
			l7 = sub32(l4, l3);
			l8 = sub32(l2, l);
			if ((l7 >> 16) >> 8 < 0) l9 = sub32(0, l7);
			else l9 = l7;
			if (l9 < 100) n1 = 0;
			else n1 = div32(mul32(l8, 1000), l7);
			b16s(p + 837, n1);
			n2 = (int16_t)((int16_t)l2 + (int16_t)l) / 2;
		}
		b16s(p + 833, n2);
	}
}

/* E2:9DC7 */
void e2_9dc7(uint8_t *p)
{
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9;
	uint8_t *q1, *q2, *q3;
	k = 0;
	q1 = e2_9138(p);
	k2 = 0;
	k3 = 0;
	for (;;) {
		p[k3 * 17 + 14] = 0;
		p[k3 * 17 + 15] = 0;
		k2++;
		if (k2 >= 45) break;
		k3 = k2;
	}
	k4 = p[816];
	while (k4 <= p[817]) {
		q2 = p + q1[k4] * 17;
		if (k4 != 0) e2_a6f3(q2, p + q1[k4 - 1] * 17, 0);
		k4++;
	}
	k5 = p[816];
	for (;;) {
		if (p[817] < k5) return;
		q3 = p + q1[k5] * 17;
		switch (q3[14]) {
		case 1:
			if (k == 0) {
				k6 = p[816];
				while (k6 < k5) {
					p[q1[k6] * 17 + 15] = 2;
					k6++;
				}
			}
			q3[15] = 1;
			k7 = 1;
			goto L1;
		case 2:
			if (k == 0) {
				k8 = p[816];
				while (k8 < k5) {
					p[q1[k8] * 17 + 15] = 1;
					k8++;
				}
			}
			break;
		case 3:
			if (k == 0) {
				k9 = p[816];
				while (k9 < k5) {
					p[q1[k9] * 17 + 15] = 2;
					k9++;
				}
			}
			break;
		default:
			q3[15] = k;
			goto L2;
		}
		q3[15] = 1;
		k7 = 2;
L1:;
		k = k7;
L2:;
		k5++;
	}
}

/* E2:9F06 */
uint8_t e2_9f06(uint8_t *p)
{
	uint8_t k, k2, k3, k4, k5, k6, k7, k8;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	k = 0;
	q1 = e2_9138(p);
	q2 = e2_9197(p);
	k2 = 0;
	k3 = 0;
	k4 = p[816];
	while (k4 <= p[817]) {
		q3 = p + q1[k4] * 17;
		if (q3[8] == 1 && q3[15] == 1) k2++;
		if (q3[8] == 1 && q3[15] == 2) k3++;
		k4++;
	}
	if (kb(0xA447) <= k2) {
		q7 = p;
	} else {
		if (k3 < kb(0xA447)) return k;
		q7 = p;
	}
	if (k2 < kb(0xA447)) {
		q4 = q7;
		k5 = 2;
	} else {
		q4 = q7;
		k5 = 1;
	}
	k6 = k5;
	q4[818] = 0;
	k7 = q4[816];
	q5 = q4;
	while (k7 <= q5[817]) {
		q6 = p + q1[k7] * 17;
		if (q6[10] & 0x80) {
			k8 = 32;
		} else {
			if (q6[15] == k6) {
				q2[p[818]] = q1[k7];
				p[818]++;
				goto L1;
			}
			k8 = 0;
		}
		q6[8] = k8;
L1:;
		k7++;
		q5 = p;
	}
	k = 1;
	return k;
}

/* E2:A008 */
uint8_t e2_a008(uint8_t *p)
{
	uint8_t k;
	e2_91c7(p);
	e2_9dc7(p);
	k = e2_9f06(p);
	e2_91c7(p);
	return k;
}

/* E2:A061 */
void e2_a061(uint8_t *p, uint8_t *p2)
{
	int16_t n3;
	uint16_t n1, n2, n4, n5;
	uint8_t k;
	uint8_t *q1, *q2;
	if (!p2) spas_bgnd(0x78A06Cu);
	if (!p) spas_bgnd(0x78A072u);
	if (p && p2) {
		b16s(p + 845, 0);
		if (p[819] > 3) b16s(p + 845, sdiv16(p[818] * 100, p[819]));
		p2[6] = 1;
		if (b16(p + 845) < 30) {
			if (b16(p + 845) < 10) {
				b16s(p + 845, 50);
				p2[6] = 0;
				q2 = p;
				goto L1;
			}
			q1 = p;
			k = 85;
		} else {
			q1 = p;
			k = 100;
		}
		b16s(q1 + 845, k);
		q2 = q1;
L1:;
		n1 = f7_a6c7(f7_a4ad(b16(q2 + 837)));
		n2 = f7_a6c7(f7_a4ad(b16(p + 839)));
		b16s(p2, b16(p + 839));
		b16s(p2 + 4, b16(p + 831));
		b16s(p2 + 2, b16(p + 829));
		b16s(p2 + 9, f7_a725(n2));
		n3 = n2 - n1;
		if (n3 <= 0) n4 = -n3;
		else n4 = n3;
		if (n4 <= kw(0xA443)) {
			if (kw(0xA443) == 0) n5 = 100;
			else n5 = 100 - (uint8_t)udiv16((uint16_t)(n4 * 100), kw(0xA443));
			b16s(p2 + 7, n5);
		} else {
			b16s(p2 + 7, 0);
		}
		b16s(p2 + 7, mul32(b16(p2 + 7), b16(p + 845)) / 100);
		if (b16(p2 + 7) >= 75) p2[6] = 1;
		else p2[6] = 0;
	}
}

/* E2:A1A0 */
void e2_a1a0(uint8_t *p, uint8_t *p2)
{
	int32_t l5, l6, l7, l8, l9, l10, l11, l12, l13, l15, l16, l17;
	uint16_t n1, n2;
	uint32_t l, l2, l3, l4, l14;
	uint8_t k, k2;
	l = 0;
	l2 = 0;
	l3 = 0;
	l4 = 0;
	if (!p) spas_bgnd(0x78A1C3u);
	if (p) {
		n1 = p[820];
		if (n1 != 0) {
			do {
				n1--;
				k = p2[n1];
				l5 = (int16_t)b16(p + k * 17);
				l6 = (int16_t)b16(p + k * 17 + 2);
				l = (uint32_t)add32(l5, (int32_t)l);
				l2 = (uint32_t)add32(mul32(l5, l5), (int32_t)l2);
				l3 = (uint32_t)add32(l6, (int32_t)l3);
				l4 = (uint32_t)add32(mul32(l5, l6), (int32_t)l4);
			} while (n1 != 0);
		}
		k2 = p[820];
		if (k2 > 1) {
			l7 = div32((int32_t)l, k2);
			n2 = div32((int32_t)l3, k2);
			if ((int32_t)l <= 0) {
				l8 = sub32((int32_t)l, 5);
			} else if ((uint16_t)((uint16_t)l + 5) >= 5) l8 = (int32_t)((uint32_t)(l >> 16) << 16 | (uint16_t)((uint16_t)l + 5));
			else l8 = (int32_t)((uint32_t)(uint16_t)((l >> 16) + 1) << 16 | (uint16_t)((uint16_t)l + 5));
			l9 = l8 / 10;
			if ((int32_t)l3 <= 0) {
				l10 = sub32((int32_t)l3, 5);
			} else if ((uint16_t)((uint16_t)l3 + 5) >= 5) l10 = (int32_t)((uint32_t)(l3 >> 16) << 16 | (uint16_t)((uint16_t)l3 + 5));
			else l10 = (int32_t)((uint32_t)(uint16_t)((l3 >> 16) + 1) << 16 | (uint16_t)((uint16_t)l3 + 5));
			l11 = l10 / 10;
			l12 = (uint32_t)add32((int32_t)l2, 50) / 100;
			if ((int32_t)l4 <= 0) {
				l13 = sub32((int32_t)l4, 50);
			} else if ((uint16_t)((uint16_t)l4 + 50) >= 50) l13 = (int32_t)((uint32_t)(l4 >> 16) << 16 | (uint16_t)((uint16_t)l4 + 50));
			else l13 = (int32_t)((uint32_t)(uint16_t)((l4 >> 16) + 1) << 16 | (uint16_t)((uint16_t)l4 + 50));
			b16s(p + 843, 100);
			l14 = (uint32_t)sub32(l13 / 100, div32(mul32(l9, l11), k2));
			l15 = sub32(l12, div32(mul32(l9, l9), k2));
			l16 = (int32_t)((uint32_t)((uint32_t)shl32((int32_t)l14, 10) >> 16) << 16 | ((uint8_t)((uint8_t)l14 * 4) << 8));
			l17 = 0;
			if ((uint32_t)l15 >> 16 != 0 || (uint16_t)l15 != 0) l17 = div32(l16, l15);
			b16s(p + 839, l17);
			b16s(p + 829, mul32((int16_t)b16(p + 831), l17) / 1024 + n2 - mul32((int16_t)l17, l7) / 1024);
		}
	}
}

/* E2:A455 */
void e2_a455(uint8_t *p)
{
	uint16_t n1, n2, n3;
	uint8_t k;
	uint8_t *q1, *q2, *q3;
	if (p) {
		q1 = e2_9138(p);
		k = (p[818] * 100 / 5 + 5) / 10;
		n1 = 0;
		while (n1 < p[818]) {
			p[q1[n1] * 17 + 8] = 0;
			n1++;
		}
		n2 = 0;
		n3 = 0;
		for (;;) {
			if (p[818] <= n2) {
				q3 = p;
				goto L1;
			}
			if (n3 >= 5) break;
			q1[n3] = q1[n2];
			p[q1[n2] * 17 + 8] = 1;
			n3++;
			n2 = (uint16_t)(k * n3) / 10;
		}
		q3 = p;
L1:;
		if (n2 == 0) {
			q2 = q3;
		} else if (n2 < q3[818]) {
			q2 = q3;
		} else {
			q1[n3] = q1[p[818] - 1];
			p[q1[n3] * 17 + 8] = 1;
			n3++;
			q2 = p;
		}
		q2[820] = n3;
	}
}

/* E2:A539 */
void e2_a539(uint8_t *p, int16_t a)
{
	int16_t n1, n2;
	uint8_t k, k2;
	uint8_t *q1, *q2;
	if (p) {
		q1 = e2_9138(p);
		q2 = e2_9197(p);
		k = 0;
		k2 = 0;
		while (k2 < p[818]) {
			n1 = (int16_t)((int16_t)b16(p + q1[k2] * 17) - (int16_t)b16(p + 835)) / 100 * (int16_t)b16(p + 837) / 10 + b16(p + 833);
			if (n1 < (int16_t)b16(p + q1[k2] * 17 + 2)) n2 = b16(p + q1[k2] * 17 + 2) - n1;
			else n2 = n1 - b16(p + q1[k2] * 17 + 2);
			if (n2 <= a) {
				q2[k] = q1[k2];
				k++;
			} else {
				p[q1[k2] * 17 + 8] = 4;
			}
			k2++;
		}
		p[818] = k;
		e2_91c7(p);
	}
}

/* E2:A62F */
void e2_a62f(uint8_t *p, uint8_t a)
{
	uint8_t k;
	uint8_t *q1;
	if (p) {
		q1 = p + p[812] * 17 + 11;
		if (a != 2 || (int8_t)q1[0] >= 100) {
			if (a != 1 || (int8_t)q1[0] <= -100) return;
			k = q1[0] - 1;
		} else {
			k = q1[0] + 1;
		}
		q1[0] = k;
	}
}

/* E2:A675 */
void e2_a675(uint8_t *p, uint16_t a)
{
	uint16_t n1;
	uint8_t *q1;
	if (p) {
		q1 = p + p[812] * 17 + 12;
		if (a != 0) {
			if (b16(q1) == 0) {
				n1 = b16(q1) + a;
			} else {
				b16s(q1, b16(q1) + a);
				n1 = b16(q1) >> 1;
			}
			b16s(q1, n1);
		}
	}
}

/* E2:A6B0 */
void e2_a6b0(uint8_t *p, uint8_t a)
{
	uint8_t k;
	uint8_t *q1;
	if (p) {
		q1 = p + p[812] * 17 + 16;
		if (a != 0) {
			if (q1[0] == 0) k = a;
			else k = (uint8_t)((q1[0] + a) >> 1);
			q1[0] = k;
		}
	}
}

/* E2:A6F3 */
void e2_a6f3(uint8_t *p, uint8_t *p2, uint8_t a)
{
	int16_t n1, n5, n6, n7, n11, n12;
	uint16_t n2, n3, n4, n8, n9, n10;
	uint8_t k;
	uint8_t *q1;
	p[14] = 0;
	if (a == 0) {
		n7 = b16(p + 2) - b16(p2 + 2);
		n8 = kw(0xA43D);
		if (n7 >= 0) n9 = n7;
		else n9 = -n7;
		if (n9 < n8) return;
		if ((int16_t)b16(p2 + 2) >= 0) n10 = b16(p2 + 2);
		else n10 = -((int16_t)b16(p2 + 2));
		n11 = n10;
		if ((int16_t)b16(p + 2) >= 0) n12 = b16(p + 2);
		else n12 = -((int16_t)b16(p + 2));
		if (n12 < n11) {
			q1 = p;
			k = 1;
			goto L2;
		}
		if (p2[14] == 1) goto L1;
	} else {
		if (p[8] != 1 || p2[8] != 1) {
			if (p[8] == 1 && p2[8] == 32) {
				q1 = p;
				k = 1;
				goto L2;
			}
			if (p[8] != 32 || p2[8] != 1) return;
		} else {
			n1 = b16(p + 2) - b16(p2 + 2);
			n2 = kw(0xA43D);
			if (n1 >= 0) n3 = n1;
			else n3 = -n1;
			if (n3 < n2) return;
			if ((int16_t)b16(p2 + 2) >= 0) n4 = b16(p2 + 2);
			else n4 = -((int16_t)b16(p2 + 2));
			n5 = n4;
			if ((int16_t)b16(p + 2) >= 0) n6 = b16(p + 2);
			else n6 = -((int16_t)b16(p + 2));
			if (n6 < n5) {
				q1 = p;
				k = 1;
				goto L2;
			}
		}
		if (p2[14] == 1) goto L1;
	}
	q1 = p2;
	k = 2;
	goto L2;
L1:;
	q1 = p2;
	k = 3;
L2:;
	q1[14] = k;
}

/* E2:A7EB */
void e2_a7eb(uint8_t *p)
{
	uint16_t n1, n2;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3, *q4;
	q1 = e2_9138(p);
	k = 0;
	for (;;) {
		if (p[813] <= k) return;
		q2 = p + q1[k] * 17;
		q2[10] &= (uint8_t)~0x01u;
		if (k != 0) {
			q3 = p + q1[k - 1] * 17;
			n1 = kw(0xA43D);
			if ((int16_t)b16(q2 + 2) < (int16_t)b16(q3 + 2)) n2 = b16(q3 + 2) - b16(q2 + 2);
			else n2 = b16(q2 + 2) - b16(q3 + 2);
			if (n1 <= n2) {
				if (!(q3[10] & 1)) {
					q4 = q2;
					k2 = (q2[10] & 0xFE) | 1;
				} else {
					q4 = q3;
					k2 = q3[10] & 0xFE;
				}
				q4[10] = k2;
			}
		}
		k++;
	}
}

/* E2:A888 */
uint8_t e2_a888(uint8_t *p)
{
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2;
	k = 0;
	e2_9168(p);
	q1 = e2_9138(p);
	k2 = 0;
	k3 = 0;
	for (;;) {
		p[k3 * 17 + 14] = 0;
		k2++;
		if (k2 >= 45) break;
		k3 = k2;
	}
	k4 = p[816];
	for (;;) {
		if (p[817] < k4) return k;
		q2 = p + q1[k4] * 17;
		if (k4 != 0) {
			e2_a6f3(q2, p + q1[k4 - 1] * 17, 1);
			if (q2[14] != 0) k = 1;
		}
		k4++;
	}
}

/* E2:A908 */
uint8_t e2_a908(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b)
{
	uint8_t f[7];
	int16_t n1, n2;
	uint8_t k, k2;
	uint8_t *q1, *q2, *q3;
	k = 251;
	f[2] = 0;
	e2_9168(p);
	q1 = e2_9138(p);
	b32s(p2, 0x4E20);
	b32s(f + 3, 0);
	f[0] = 0;
	f[1] = p[816];
	while (f[1] <= p[817]) {
		q2 = p + q1[f[1]] * 17;
		switch (q2[14]) {
		case 1:
			f[0] = 1;
			e2_aabb(p, f[1], f);
			k2 = 1;
			break;
		case 2:
			f[0]++;
			e2_aabb(p, f[1], f);
			e2_ab75(p, p2, f + 3, f[0], b);
			b32s(f + 3, 0);
			f[0] = 0;
			k2 = 2;
			break;
		case 3:
			f[2] = f[1] + 2;
			if (f[2] <= p[817]) {
				q3 = p + q1[f[2]] * 17;
				if (q3[14] == 3) {
					n1 = kw(0xA43D);
					if ((int16_t)b16(q2 + 2) < (int16_t)b16(q3 + 2)) n2 = b16(q3 + 2) - b16(q2 + 2);
					else n2 = b16(q2 + 2) - b16(q3 + 2);
					if (n2 <= n1) {
						f[0] = 1;
						e2_aabb(p, f[1], f);
						f[0]++;
						e2_aabb(p, f[2], f);
						e2_ab75(p, p2, f + 3, 2, b);
						b32s(f + 3, 0);
						f[0] = 0;
					}
				}
			}
			k2 = 3;
			break;
		default:
			f[0]++;
			e2_aabb(p, f[1], f);
			goto L1;
		}
		f[2] = k2;
L1:;
		f[1]++;
	}
	if (f[2] == 1 || a == 0) e2_ab75(p, p2, f + 3, f[0], b);
	if (b16(p2 + 2) == 0x4E20) b16s(p2 + 2, 0);
	else k = 0;
	return k;
}

/* E2:AABB */
void e2_aabb(uint8_t *p, uint8_t a, uint8_t *p2)
{
	int16_t n2, n3;
	uint16_t n1;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2;
	q1 = e2_9138(p);
	q2 = e2_9197(p);
	k = p2[0] - 1;
	if (p[q1[a] * 17 + 8] != 1) {
		p2[0]--;
	} else {
		q2[k] = q1[a];
		k2 = k;
		if (k != 0) {
			k4 = k;
			for (;;) {
				if ((int16_t)b16(p + q2[k4 - 1] * 17 + 2) >= 0) n1 = b16(p + q2[k4 - 1] * 17 + 2);
				else n1 = -((int16_t)b16(p + q2[k4 - 1] * 17 + 2));
				n2 = n1;
				if ((int16_t)b16(p + q2[k2] * 17 + 2) >= 0) n3 = b16(p + q2[k2] * 17 + 2);
				else n3 = -((int16_t)b16(p + q2[k2] * 17 + 2));
				if (n2 <= n3) return;
				k3 = q2[k2];
				q2[k2] = q2[k2 - 1];
				q2[k2 - 1] = k3;
				k2--;
				if (k2 == 0) return;
				k4 = k2;
			}
		}
	}
}

/* E2:AB75 */
void e2_ab75(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t a, uint8_t b)
{
	int16_t n2, n3;
	int32_t l, l2;
	uint16_t n1;
	uint8_t k, k2, k3;
	uint8_t *q1;
	l = 0;
	l2 = 0;
	q1 = e2_9197(p);
	if (b <= a || a < 2) k = b;
	else k = a;
	k2 = k;
	if (a >= 2) {
		k3 = 0;
		while (k3 < k2) {
			l = add32((int16_t)b16(p + q1[k3] * 17), l);
			l2 = add32((int16_t)b16(p + q1[k3] * 17 + 2), l2);
			k3++;
		}
		if (k3 == k2) {
			b16s(p3, div32(l, k2));
			b16s(p3 + 2, div32(l2, k2));
			if ((int16_t)b16(p2 + 2) >= 0) n1 = b16(p2 + 2);
			else n1 = -((int16_t)b16(p2 + 2));
			n2 = n1;
			if ((int16_t)b16(p3 + 2) >= 0) n3 = b16(p3 + 2);
			else n3 = -((int16_t)b16(p3 + 2));
			if (n3 < n2) {
				b16s(p2, b16(p3));
				b16s(p2 + 2, b16(p3 + 2));
			}
		}
	}
}

/* E2:ACA3 */
uint16_t e2_aca3(uint8_t *p, uint8_t *p2, uint8_t a)
{
	int16_t n4, n5;
	int32_t l2;
	uint16_t n1, n2, n3;
	uint32_t l;
	uint8_t k, k2, k3, k4, k5, k6, k7, k8, k9;
	uint8_t *q1, *q2, *q3;
	k = 0;
	k2 = 0;
	l = 0;
	n1 = 0;
	e2_9168(p);
	q1 = e2_9138(p);
	q2 = e2_9197(p);
	k3 = p[816];
	while (k3 <= p[817]) {
		if (!(p[q1[k3] * 17 + 10] & 0x80)) {
			q3 = p + q1[k3] * 17;
			if (b16(q3 + 12) != 0 && (int8_t)q3[11] < 0) {
				n2 = b16(q3 + 12);
				if ((int16_t)b16(q3 + 2) < 0) n3 = -((int16_t)b16(p + q1[k3] * 17 + 2));
				else n3 = b16(q3 + 2);
				n4 = n3 + n2;
				if ((int16_t)e2_bed8(p2, b16(p + q1[k3] * 17)) >> 8 < 0) n5 = -((int16_t)e2_bed8(p2, b16(p + q1[k3] * 17)));
				else n5 = e2_bed8(p2, b16(p + q1[k3] * 17));
				if ((int16_t)kw(0xA43B) < (int16_t)(n4 - n5)) {
					q2[k] = q1[k3];
					k4 = k;
					if (k != 0) {
						k9 = k;
						while (b16(p + q2[k4] * 17 + 12) < b16(p + q2[k9 - 1] * 17 + 12)) {
							k5 = q2[k4];
							q2[k4] = q2[k4 - 1];
							q2[k4 - 1] = k5;
							k4--;
							if (k4 == 0) break;
							k9 = k4;
						}
					}
					k++;
				}
			}
		}
		k3++;
	}
	if (k != 0 && a <= k) {
		l2 = b16(p + q2[0] * 17 + 12);
		k6 = 1;
		k7 = 1;
		k8 = 1;
		while (k8 < k) {
			if (kw(0xA43B) < (uint16_t)(b16(p + q2[k7] * 17 + 12) - b16(p + q2[k8 - 1] * 17 + 12))) {
				if (k2 < k6 && a <= k6) {
					l = (uint32_t)l2;
					k2 = k6;
				}
				l2 = 0;
				k6 = 0;
			}
			l2 = add32(b16(p + q2[k7] * 17 + 12), l2);
			k6++;
			k7++;
			k8 = k7;
		}
		if (k2 < k6 && a <= k6) {
			l = (uint32_t)l2;
			k2 = k6;
		}
		if (k2 != 0) n1 = udiv32(l, k2);
	}
	return n1;
}

/* E2:AFBD */
void e2_afbd(uint8_t *p, uint16_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t e, uint8_t g)
{
	uint8_t f[11];
	uint8_t *q1;
	q1 = e2_8fb6(b);
	if (q1 && kb(0xA438) != 0) {
		b16s(q1 + 821, b16(p));
		b16s(q1 + 823, b16(p + 2));
		b16s(f, b16(p));
		b16s(f + 2, b16(p + 2));
		b16s(f + 4, a);
		f[6] = c;
		b16s(f + 7, e);
		f[9] = g;
		f[10] = d;
		if (e2_91e1(q1, f)) e2_945b(q1, f);
		if (c == 0) e2_a62f(q1, d);
	}
}

/* E2:B063 */
void e2_b063(uint8_t *p, uint16_t a, int16_t b, uint8_t c)
{
	int16_t n1;
	uint8_t *q1, *q2, *q3;
	q1 = e2_8fb6(c);
	if (!q1) spas_bgnd(0x78B075u);
	if (p) {
		q2 = q1;
	} else {
		spas_bgnd(0x78B07Bu);
		q2 = q1;
	}
	if (q2 && p && q1[813] != 0) {
		e2_9168(q1);
		e2_9138(q1);
		b16s(p + 7, 0);
		b32s(p + 2, 0);
		b16s(p + 9, 0);
		p[6] = 0;
		b16s(p, 0);
		b16s(q1 + 841, 0);
		e2_98fa(q1, a, b, 0);
		if (!e2_a008(q1)) {
			e2_9168(q1);
			e2_9138(q1);
			e2_98fa(q1, a, b, 1);
		}
		e2_9c1c(q1);
		e2_9865(q1);
		e2_a539(q1, kw(0xA43B));
		if ((int16_t)b16(q1 + 827) < (int16_t)b16(q1 + 825)) n1 = b16(q1 + 825) - b16(q1 + 827);
		else n1 = b16(q1 + 827) - b16(q1 + 825);
		if (b <= n1) {
			q3 = q1;
		} else {
			b = n1;
			q3 = q1;
		}
		b16s(q3 + 841, b);
		if (kw(0xA43F) <= (uint16_t)b && kb(0xA447) <= q3[818]) {
			if (q3[819] < 5) q3[820] = q3[819];
			else e2_a455(q3);
			e2_a1a0(q1, e2_9138(q1));
			e2_a061(q1, p);
		}
	}
}

/* E2:B21E */
void e2_b21e(int16_t a, int16_t b, uint16_t c, uint8_t d)
{
	int16_t n1, n2, n5;
	uint16_t n3, n4;
	uint32_t l, l2, l3, l4;
	uint8_t k;
	uint8_t *q1, *q2, *q3;
	q1 = e2_8fb6(d);
	if (q1) {
		if (!e2_9102(q1)) {
			e2_9168(q1);
			q2 = q1;
			n1 = 0;
			n2 = 0;
			l = (uint32_t)((int16_t)b16(q1 + 821) - a);
			l2 = (uint32_t)((int16_t)b16(q1 + 823) - b);
			if (c == 0) {
				b16s(q1 + 821, l);
				n3 = l2;
			} else {
				n1 = f7_a398(c);
				n2 = f7_a3d1(c);
				b16s(q1 + 821, (uint32_t)add32(mul32((int32_t)l, n2), mul32((int32_t)l2, n1)) >> 14);
				n3 = (uint32_t)sub32(mul32((int32_t)l2, n2), mul32((int32_t)l, n1)) >> 14;
			}
			b16s(q1 + 823, n3);
			k = 0;
			while (k < q1[813]) {
				l3 = (uint32_t)((int16_t)b16(q2) - a);
				l4 = (uint32_t)((int16_t)b16(q2 + 2) - b);
				if (c == 0) {
					b16s(q2, l3);
					n4 = l4;
				} else {
					b16s(q2, (uint32_t)add32(mul32((int32_t)l3, n2), mul32((int32_t)l4, n1)) >> 14);
					n4 = (uint32_t)sub32(mul32((int32_t)l4, n2), mul32((int32_t)l3, n1)) >> 14;
				}
				b16s(q2 + 2, n4);
				n5 = 5;
				if ((int16_t)b16(q2 + 2) >= 0) {
					q3 = q2;
				} else {
					n5 = -5;
					q3 = q2;
				}
				b16s(q3 + 6, (int16_t)((int16_t)b16(q3 + 2) + n5) / 10);
				b16s(q3 + 4, b16(q3 + 4) - c);
				q2 = q3 + 17;
				k++;
			}
			e2_a7eb(q1);
		}
	}
}

/* E2:B456 */
void e2_b456(int16_t a, int16_t b, uint16_t c, uint8_t *p)
{
	int16_t n1, n2;
	uint32_t l, l2;
	if (!p) spas_bgnd(0x78B464u);
	if (p && p[6] != 0) {
		b16s(p + 9, b16(p + 9) - c);
		b16s(p, e2_bf2a(b16(p + 9)));
		n1 = f7_a398(c);
		n2 = f7_a3d1(c);
		l = (uint32_t)((int16_t)b16(p + 4) - a);
		l2 = (uint32_t)((int16_t)b16(p + 2) - b);
		b16s(p + 4, (uint32_t)add32(mul32((int32_t)l, n2), mul32((int32_t)l2, n1)) >> 14);
		b16s(p + 2, (uint32_t)sub32(mul32((int32_t)l2, n2), mul32((int32_t)l, n1)) >> 14);
	}
}

/* E2:B613 */
void e2_b613(uint16_t a, uint16_t b, uint8_t c, uint8_t *p, uint8_t *p2, uint8_t *p3)
{
	int16_t n1, n2;
	uint16_t n3;
	uint32_t l;
	uint8_t k, k2, k3;
	uint8_t *q1, *q2, *q3, *q4, *q5;
	n1 = 0;
	l = 0;
	q1 = e2_8fb6(c);
	p3[0] = 0;
	p2[0] = 1;
	if (!q1) spas_bgnd(0x78B638u);
	if (q1) {
		e2_9168(q1);
		q2 = e2_9138(q1);
		e2_98fa(q1, a, b, 0);
		k = 0;
		k2 = q1[816];
		while (k2 <= q1[817]) {
			q3 = q1 + q2[k2] * 17;
			n2 = e2_bed8(p, b16(q3));
			if (n2 < (int16_t)b16(q3 + 2)) n3 = b16(q3 + 2) - n2;
			else n3 = n2 - b16(q3 + 2);
			if (n3 <= kw(0xA43B)) {
				if (q3[16] == 0) {
					q4 = q3;
				} else {
					l = (uint32_t)add32(q3[16], (int32_t)l);
					k++;
					q4 = q3;
				}
				if ((int8_t)q4[11] >= 0) {
					q5 = q4;
				} else {
					if (!(q4[10] & 0x80)) {
						n1--;
						goto L1;
					}
					q5 = q4;
				}
				if ((int8_t)q5[11] > 0 && !(q5[10] & 0x80)) n1++;
			}
L1:;
			k2++;
		}
		if (k != 0) p3[0] = udiv32(l, k);
		if (n1 > 0) k3 = 2;
		else k3 = 1;
		p2[0] = k3;
	}
}

/* E2:B840 */
uint8_t e2_b840(uint8_t *p, uint16_t a, uint16_t b, uint16_t c, uint8_t d, int16_t e)
{
	int16_t n2, n3;
	int32_t l;
	uint16_t n1;
	uint8_t k, k2, k3, k4, k5, k6, k7;
	uint8_t *q1, *q2, *q3, *q4, *q5, *q6, *q7;
	k = 251;
	q1 = e2_8fb6(d);
	if (!p) spas_bgnd(0x78B858u);
	if (q1) {
		q2 = p;
		q3 = q1;
	} else {
		spas_bgnd(0x78B85Du);
		q2 = p;
		q3 = q1;
	}
	if (q3 && q2 && c != 0) {
		k2 = 0;
		e2_9168(q3);
		q4 = e2_9138(q1);
		q5 = e2_9197(q1);
		b16s(p, 0);
		e2_98fa(q1, a, b, 0);
		if (q1[818] < c) {
			k = 249;
		} else {
			q6 = q1;
			k3 = q1[816];
			while (k3 <= q1[817]) {
				if (!(q6[q4[k3] * 17 + 10] & 0x80)) {
					q5[k2] = q4[k3];
					k4 = k2;
					if (k2 != 0) {
						k7 = k2;
						for (;;) {
							if ((int16_t)b16(q6 + q5[k7 - 1] * 17 + 2) < e) n1 = e - b16(q6 + q5[k4 - 1] * 17 + 2);
							else n1 = b16(q6 + q5[k7 - 1] * 17 + 2) - e;
							n2 = n1;
							if ((int16_t)b16(q6 + q5[k4] * 17 + 2) < e) {
								q7 = q5;
								n3 = e - b16(q6 + q5[k4] * 17 + 2);
							} else {
								q7 = q5;
								n3 = b16(q6 + q5[k4] * 17 + 2) - e;
							}
							if (n2 <= n3) break;
							k5 = q5[k4];
							q5[k4] = q7[k4 - 1];
							q5[k4 - 1] = k5;
							k4--;
							if (k4 == 0) break;
							k7 = k4;
						}
					}
					k2++;
				}
				k3++;
			}
			b16s(p, 0);
			l = 0;
			k6 = 0;
			while (k6 < (uint8_t)c) {
				l = add32((int16_t)b16(q6 + q5[k6] * 17 + 2), l);
				k6++;
			}
			if (k6 == (uint8_t)c) {
				b16s(p, div32(l, k6));
				k = 0;
			}
		}
	}
	return k;
}

/* E2:BB9C */
uint8_t e2_bb9c(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t e)
{
	uint8_t k;
	uint8_t *q1, *q2;
	k = 251;
	q1 = e2_8fb6(e);
	if (!p) spas_bgnd(0x78BBAFu);
	if (q1) {
		q2 = q1;
	} else {
		spas_bgnd(0x78BBB4u);
		q2 = q1;
	}
	if (q2 && p && d != 0) {
		e2_9a2f(q1, a, b, 0, c);
		k = e2_a908(q1, p, e2_a888(q1), d);
	}
	return k;
}

/* E2:BBF4 */
uint16_t e2_bbf4(uint16_t a, uint16_t b, uint8_t c)
{
	int32_t l;
	uint16_t n1, n2, n3;
	uint8_t k;
	uint8_t *q1, *q2, *q3;
	l = 0;
	n1 = 0;
	n2 = 0;
	q1 = e2_8fb6(c);
	if (!q1) spas_bgnd(0x78BC0Eu);
	if (q1) {
		e2_9168(q1);
		q2 = e2_9138(q1);
		k = e2_9102(q1);
		if (k == 0) {
			q3 = q1;
			e2_98fa(q1, a, b, k);
			n3 = q1[816];
			while (n3 <= q1[817]) {
				n1++;
				l = add32((int16_t)b16(q3 + q2[n3] * 17 + 4), l);
				n3++;
			}
			if (n1 != 0) n2 = div32(l, n1);
		}
	}
	return n2;
}

/* E2:BCB8 */
uint16_t e2_bcb8(uint16_t a, uint16_t b, uint8_t c, uint8_t d)
{
	uint16_t n1;
	uint8_t k, k2, k3, k4;
	uint8_t *q1, *q2;
	n1 = 0;
	q1 = e2_8fb6(d);
	if (q1) {
		q2 = q1;
		e2_9168(q1);
		k = e2_969e(q1, a, 0);
		k2 = e2_95b8(q1, a + b, 0);
		k3 = k2;
		k4 = k2;
		for (;;) {
			if (k < k4) return n1;
			if (c != 2 || !(q2[10] & 0x80)) n1++;
			k3++;
			k4 = k3;
		}
	}
	return n1;
}

/* E2:BD98 */
uint8_t e2_bd98(uint16_t a, uint16_t b, uint8_t c, uint8_t d)
{
	uint8_t k;
	uint8_t *q1;
	k = 0;
	q1 = e2_8fb6(d);
	if (!q1) spas_bgnd(0x78BDA7u);
	if (q1) {
		if (!e2_9102(q1)) {
			e2_9168(q1);
			e2_98fa(q1, a, b, 0);
			if (c <= q1[818]) k = e2_bde1(q1);
		}
	}
	return k;
}

/* E2:BDE1 */
uint8_t e2_bde1(uint8_t *p)
{
	int16_t n1;
	uint16_t n2;
	uint8_t k;
	uint8_t *q1;
	n1 = 0;
	e2_9168(p);
	q1 = e2_9138(p);
	n2 = p[816];
	while (n2 <= p[817]) {
		if ((int8_t)p[q1[n2] * 17 + 11] >= 0 || p[q1[n2] * 17 + 10] & 0x80) {
			if ((int8_t)p[q1[n2] * 17 + 11] > 0 && !(p[q1[n2] * 17 + 10] & 0x80)) n1++;
		} else {
			n1--;
		}
		n2++;
	}
	if (n1 > 0) k = 2;
	else k = 1;
	return k;
}

/* E2:BED8 */
uint16_t e2_bed8(uint8_t *p, int16_t a)
{
	uint16_t n1;
	if (!p) spas_bgnd(0x78BEE5u);
	if (!p) {
		n1 = 0;
	} else if (p[6] == 0) n1 = 0;
	else n1 = b16(p + 2) + (int16_t)b16(p) * (a - (int16_t)b16(p + 4)) / 1024;
	return n1;
}

/* E2:BF25 */
uint16_t e2_bf25(uint16_t a)
{
	return f7_a4ad(a);
}

/* E2:BF2A */
uint16_t e2_bf2a(uint16_t a)
{
	return f7_a68b(a);
}

/* E2:BF2F */
uint16_t e2_bf2f(uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t *p)
{
	uint16_t n1;
	uint8_t *q1;
	q1 = e2_8fb6(d);
	n1 = 0;
	if (!q1) spas_bgnd(0x78BF40u);
	if (q1 && b != 0) {
		if (!e2_9102(q1)) {
			e2_9168(q1);
			e2_98fa(q1, a, b, 0);
			if (c <= q1[818]) n1 = e2_aca3(q1, p, c);
		}
	}
	return n1;
}

/* E2:BF86 */
uint8_t e2_bf86(uint8_t *p)
{
	uint8_t k, k2;
	uint8_t *q1, *q2;
	k = 0;
	if (!p) spas_bgnd(0x78BF8Eu);
	if (p) {
		q1 = km(0xA441);
		q2 = p;
		k2 = 7;
		for (;;) {
			q1[0] = q2[0];
			if (k2 == 1) break;
			q1 += 1;
			q2 += 1;
			k2--;
		}
		k = e2_ac4d();
		if (k == 0) spas_bgnd(0x78BFAAu);
		if (k != 0) {
			k = e2_90c9(1);
			if (k != 0) k = e2_90c9(2);
		}
	}
	return k;
}
