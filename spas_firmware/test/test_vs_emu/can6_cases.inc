/* 65C–68D 의 내용(can_6xx.c) ↔ 원본 E3:80C2 82C3 8451 860F 87A4 8A7B 8CCC 8D98, 그리고 응답 고리 버퍼 F5:BF3C (test_main.c 가 포함한다)
 *
 * 상위 모듈의 결과를 읽기만 하는 함수라 그 RAM 을 무작위로 채우고 8바이트와 쪽 번호를 견준다.
 */
#define C6_OUT 0x3E00u
static uint16_t c6_r(uint16_t a, uint16_t n, int m)     /* n 바이트. m: 0 아무 값, 그 밖 % m */
{
	for (uint16_t i = 0; i < n; i++) ew8((uint16_t)(a + i), (uint8_t)(m ? rnd() % (unsigned)m : rnd()));
	return a;
}
static void c6_base(int k)
{
	static const uint16_t rows[] = { 0x330C, 0x3293, 0x30AF, 0x3128, 0x31A1, 0x321A, 0x138E, 0x1406 };
	p_base(k);
	p_nv(0x227, (uint8_t)((rnd() % 12 ? 1 + rnd() % 2 : rnd() % 16) | (rnd() % 16) << 4));
	ew8(0x136A, (uint8_t)(rnd() % 16 != 0));
	for (unsigned i = 0; i < sizeof rows / 2; i++) c6_r(rows[i], i < 6 ? 0x79 : 0x78, 0);
	for (int i = 0; i < 2; i++) { uint16_t p = i ? 0x1406 : 0x138E; if (p + 0x44 < 0x1490) { ew8((uint16_t)(p + 0x44), (uint8_t)(rnd() % 4)); } ew8((uint16_t)(p + 0x56), (uint8_t)(rnd() % 4)); ew8(p, (uint8_t)(rnd() % 4)); ew8((uint16_t)(p + 0x4F), (uint8_t)(rnd() % 4)); }
	c6_r(0x1491, 6, 0); ew8(0x1491, (uint8_t)(rnd() % 0x13)); ew8(0x1492, (uint8_t)(rnd() % 7)); ew8(0x1493, (uint8_t)(rnd() % 7)); ew8(0x1494, (uint8_t)(rnd() % 9)); ew8(0x1495, (uint8_t)(rnd() % 14)); ew8(0x1496, (uint8_t)(rnd() % 2));
	c6_r(0x147E, 0x13, 0); if (rnd() % 3 == 0) ew8(0x147E, 0);
	c6_r(0x208E, 64, 0); for (int i = 0; i < 64; i += 2) if (rnd() % 3) ew8((uint16_t)(0x208E + i), (uint8_t)(rnd() % 4));
	ew8(0x15AA, (uint8_t)(rnd() % 20 ? rnd() % 5 : rnd())); c6_r(0x15A3, 2, 0); ew8(0x15B6, (uint8_t)(rnd() % 20 ? rnd() % 11 : rnd())); ew8(0x15C1, (uint8_t)(rnd() % 20 ? rnd() % 11 : rnd()));
	for (uint16_t a = 0x15AE; a <= 0x15B1; a++) ew8(a, (uint8_t)(rnd() % 4 ? 0x55 : rnd() % 2 ? 0x55 ^ 1u << rnd() % 8 : rnd()));
	c6_r(0x2042, 12, 0); ew8(0x1836, (uint8_t)rnd()); ew8(0x2005, (uint8_t)rnd()); ew8(0x2015, (uint8_t)rnd());
	ew8(0x2CD1, (uint8_t)(rnd() % 20 ? rnd() % 6 : rnd())); ew8(0x2CD2, (uint8_t)rnd()); ew8(0x2CA7, (uint8_t)rnd());
	/* 주차 종류와 단계 */
	ew8(0xBB58, (uint8_t)(rnd() % 6)); ew8(0xBB5F, (uint8_t)rnd()); ew8(0xBB60, (uint8_t)rnd()); ew8(0xBB76, (uint8_t)(rnd() % 3)); ew8(0xBB77, (uint8_t)rnd());
	c6_r(0xBB4F, 2, 2);                       /* 직각에서 줄 번호가 2 이상이면 65D 는 넣지 않은 스택 값을 싣는다 */
	if (eb(0xBB58) != 3 && eb(0xBB58) != 5) c6_r(0xBB4F, 2, rnd() % 4 ? 2 : 0);
	ew8(0xBB43, (uint8_t)(rnd() % 5)); ew8(0xBB38, (uint8_t)(rnd() % 3)); ew8(0xAC48, (uint8_t)rnd()); ew8(0xAC52, (uint8_t)rnd()); ew8(0xAC63, (uint8_t)(rnd() % 4 ? 14 : rnd()));
	ew8(0x3404, (uint8_t)(rnd() % 2)); ew8(0x342D, (uint8_t)rnd()); ew8(0x342E, (uint8_t)rnd()); c6_r(0x3475, 8, 0); c6_r(0x3096, 2, 0); c6_r(0x3540, 3, 0);
	if (rnd() % 3 == 0) { ew8(0x3097, 0); ew8(0x3096, 0); ew8(0x3542, 0); ew8(0x3540, 0); ew8(0x3475, 0); ew8(0x3476, 0); }
	c6_r(0x359C, 3, 0); if (rnd() % 2) ew8(0x359C, 0);
	c6_r(0x330B, 1, 0); c6_r(0x3292, 1, 0); c6_r(0x30AE, 1, 0); c6_r(0x3127, 1, 0); c6_r(0x31A0, 1, 0); c6_r(0x3219, 1, 0);
	c6_r(0x27AD, 4, 0); c6_r(0x27C3, 4, 0); c6_r(0x2882, 4, 0); c6_r(0x2915, 4, 0); ew8(0xA436, (uint8_t)rnd());
	c6_r(0xAC65, 0x60, 0); c6_r(0xAEB3, 22, rnd() % 2 ? 3 : 0); c6_r(0x2398, 172, 0); ew8(0x242E, (uint8_t)(rnd() % 2));
	/* 직각 */
	c6_r(0x1A20, 0x120, 0); c6_r(0x1B84, 2, 6); ew8(0x1BC7, (uint8_t)(rnd() % 5)); ew8(0x1BE8, (uint8_t)(rnd() % 3 ? rnd() % 3 : 0xFF)); ew8(0x18C4, (uint8_t)rnd()); ew8(0x18CA, (uint8_t)(rnd() % 2)); ew8(0x18CB, (uint8_t)(rnd() % 2));
	ew8(0x18D1, (uint8_t)(rnd() % 3 ? rnd() % 3 : 0xFF)); ew8(0x2A34, (uint8_t)rnd()); ew8(0xAE8E, (uint8_t)(rnd() % 2)); ew8(0xAE8F, (uint8_t)rnd()); c6_r(0xAB52, 4, 0);
	/* 조향 계산의 값, 바퀴 거리, 350 */
	c6_r(0x2CA8, 8, 0); c6_r(0x2A35, 8, 0); c6_r(0xAE7B, 6, 0); ew8(0x1A03, (uint8_t)rnd()); ew8(0x2A94, (uint8_t)(rnd() % 3 ? rnd() % 201 : rnd())); ew8(0x2A95, (uint8_t)rnd());
}
static void c6_ports(void) { p_ports(); for (int i = 0; i < 8; i++) ew8((uint16_t)(C6_OUT + i), 0xAA); }
static uint8_t c6_o[8];
static long c6_mode[3], c6_name;
static void c6_put(uint8_t n) { if (n == 7 && kb(0x147E) == 0) { can_6xx_left = eb(0x1490); c6_name++; } can_6xx_build(n, c6_o); can_6xx_left = 0; }
static int c6_after(const char *ctx)
{
	int bad = 0;
	uint8_t o[8];
	emu_read_block(e, G(C6_OUT), o, 8);
	for (int i = 0; i < 8; i++) if (o[i] != c6_o[i]) { printf("  [%s] %d 바이트: 원본 %02X C %02X (방식 %02X)\n", ctx, i, o[i], c6_o[i], cfg_a294()); bad++; }
	c6_mode[(cfg_a294() & 0x0F) == 1 ? 0 : (cfg_a294() & 0x0F) == 2 ? 1 : 2]++;
	return bad;
}
#define C6(id) PF(id, 0xE3, 0x##id, uc.d = C6_OUT, c6_put(c6_n_##id))
enum { c6_n_80C2, c6_n_82C3, c6_n_8451, c6_n_860F, c6_n_87A4, c6_n_8A7B, c6_n_8CCC, c6_n_8D98 };
C6(80C2) C6(82C3) C6(8451) C6(860F) C6(87A4) C6(8A7B) C6(8CCC) C6(8D98)
#define E(id) { #id, us_sp_##id, us_rp_##id, 0, 0 }
static ufn c6_t[] = { E(80C2), E(82C3), E(8451), E(860F), E(87A4), E(8A7B), E(8CCC), E(8D98) };
#undef E

/* F5:BF3C: 고리 버퍼를 읽는 자리와 양을 끝 가까이·넘침까지 */
static void c6_copy(void)
{
	long two = 0, whole = 0, wrap = 0;
	for (int k = 0; k < 20000; k++) {
		uint8_t n = (uint8_t)(rnd() % 3 ? rnd() % 8 : rnd());
		uint16_t rd = (uint16_t)(rnd() % 3 ? rnd() % 0xFF : 0xF7 + rnd() % 8), used = (uint16_t)(rnd() % 2 ? n + rnd() % 3 : rnd() % 0xFF), wr = (uint16_t)((rd + used) % 0xFF);
		emu_regs out;
		char ctx[48];
		uint8_t ar[3] = { 0x36, 0xA4, n };
		snprintf(ctx, sizeof ctx, "BF3C #%d", k);
		stubs_reset();
		for (uint16_t i = 0; i < 0xFF; i++) ew8((uint16_t)(0x2D15 + i), (uint8_t)rnd());
		ew16(0x2CEA, rd); ew16(0x2CEC, wr); ew16(0x2E16 + 0x0A, 0x2D15);
		if (n > 80) ar[0] = 0x2C, ar[1] = 0xEE;    /* 긴 것은 진단 RAM 안에: 겹치면 뒤의 바이트가 다시 읽힌다 */
		c_from_emu();
		if (ocall(0xF5, 0xBF3C, 0x2E16, 0, ar, 3, &out) != EMU_CALL_RETURNED) TEST_FAIL_MESSAGE(ctx);
		uint8_t r = diag_stream_copy(0x2E16, (uint16_t)(ar[0] << 8 | ar[1]), n);
		int bad = after_ocall(ctx) + ram_diff(ctx);
		if (r != out.b) { printf("  [%s] 반환 원본 %02X C %02X\n", ctx, out.b, r); bad++; }
		if (bad) TEST_FAIL_MESSAGE(ctx);
		if (r) two++; else if (rd + n >= 0xFF) wrap++; else whole++;
	}
	printf("응답 고리 버퍼: 20000 회 같음 (모자람 %ld, 이어짐 %ld, 끝을 넘음 %ld)\n", two, whole, wrap);
	TEST_ASSERT_TRUE(two > 1000 && whole > 1000 && wrap > 1000);
}
static void test_can6_fn(void)
{
	memset(c6_mode, 0, sizeof c6_mode);
	p_state = c6_base; p_port = c6_ports; p_after = c6_after;
	p_run(c6_t, 8, 4000);
	p_state = p_base; p_port = p_ports; p_after = NULL;
	printf("65C–68D: 센서 거리 %ld, 주차 %ld, 그 밖 %ld 번 같음, 이름표를 만든 것 %ld\n", c6_mode[0], c6_mode[1], c6_mode[2], c6_name);
	c6_copy();
}
