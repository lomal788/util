/* 소리(snd.c snd_drv.c snd_cfg.c) ↔ 원본 F3·F7·F4·F9·E0 비교 (test_main.c 가 포함한다)
 *
 * 함수 단위: 소리 RAM(1130–113A 1204 26D0–26F3 2FAA–2FDA 355C–356C)·사양·DEM 을 무작위로 만들어 원본과 C 에 똑같이 넣고
 * RAM 대응표 전체·돌려준 값·BGND 와, 원본이 쓴 PWM·핀 레지스터에서 읽어 낸 출력 차례를 HAL 호출 기록과 견준다.
 */

static long snd_op_cnt[4], snd_loud[3];
static int snd_after(const char *ctx)
{
	int bad = snd_ops_o(ctx) + snd_ops_cmp(ctx);
	for (int i = 0; i < sno_n && i < SND_MAX; i++) { snd_op_cnt[sno[i].kind]++; if (sno[i].kind == HAL_PC_SND_OUT) snd_loud[sno[i].v == 0 ? 0 : sno[i].v & 0x7F ? 2 : 1]++; }
	return bad;
}

/* ------------------------------------------------------------ 무작위 상태 */

static uint8_t sd_pin;
static uint8_t sd_cm(void) { switch (rnd() % 6) { case 0: return 0; case 1: case 2: return 0xFF; case 3: return (uint8_t)(rnd() % 8); default: return (uint8_t)(rnd() % 20 ? rnd() % 0xFB : rnd()); } }
static uint8_t sd_near(uint8_t v) { return rnd() % 4 ? (uint8_t)(v + rnd() % 9 - 4) : sd_cm(); }
static uint8_t sd_vol(void) { return (uint8_t)(rnd() % 24 ? rnd() % 0x40 : rnd()); }
static void sd_rec(uint16_t a)               /* 음 한 벌 */
{
	uint8_t per = (uint8_t)(rnd() % 3 ? 0x14 + rnd() % 0x50 : rnd() % 3 ? 0xFF : rnd());
	ew8(a, per);
	ew8((uint16_t)(a + 1), (uint8_t)(rnd() % 8 ? 0x0F : rnd() % 12 ? 1 + rnd() % 0x20 : rnd() % 2 ? rnd() : 0));
	ew8((uint16_t)(a + 2), (uint8_t)(rnd() % 8 ? 0x14 : rnd()));
	ew8((uint16_t)(a + 3), (uint8_t)((rnd() % 5 ? sd_vol() & 0x3F : 0) | (rnd() % 10 ? 0 : 0x80) | (rnd() % 12 ? 0 : 0x40)));
	ew8((uint16_t)(a + 4), (uint8_t)(rnd() % 12 ? 0x30 + rnd() % 0x40 : 0));
	ew8((uint16_t)(a + 5), (uint8_t)(rnd() % 3 ? (rnd() % 2) | (rnd() % 4 ? 0 : 4) | (rnd() % 4 ? 0 : 8) | (rnd() % 4 ? 0 : 0x10) | (rnd() % 2 ? 0x40 : 0) : rnd()));
}
static void sd_pat(uint16_t a)               /* 되풀이 한 벌 */
{
	ew8(a, (uint8_t)(rnd() % 16 ? rnd() % 4 : rnd() % 6));
	ew8((uint16_t)(a + 1), (uint8_t)(rnd() % 16 ? rnd() % 2 : rnd() % 4));
	ew8((uint16_t)(a + 2), (uint8_t)(rnd() % 3));
	for (int i = 6; i <= 8; i++) ew8((uint16_t)(a + i), (uint8_t)(rnd() % 6 ? 1 + rnd() % 60 : rnd() % 3 ? 0 : rnd()));
	ew8((uint16_t)(a + 3), (uint8_t)(rnd() % 3 ? eb((uint16_t)(a + 6 + rnd() % 3)) + rnd() % 3 - 2 : rnd()));
	ew8((uint16_t)(a + 4), (uint8_t)(rnd() % 12 ? rnd() % 2 : rnd() % 4));
	ew8((uint16_t)(a + 5), (uint8_t)(rnd() % 2));
	ew8((uint16_t)(a + 9), sd_vol()); ew8((uint16_t)(a + 10), (uint8_t)(0x30 + rnd() % 0x40));
}
static void sd_ram(void)
{
	/* 정하는 쪽 */
	ew8(0x26D0, (uint8_t)(rnd() % 5)); ew8(0x26D1, (uint8_t)(rnd() % 5)); ew8(0x26D2, (uint8_t)(rnd() % 2 ? 0 : rnd() % 2 ? 1 : rnd()));
	ew8(0x26D3, (uint8_t)(rnd() % 16 ? rnd() % 2 : rnd() % 4)); ew8(0x26D4, (uint8_t)(rnd() % 3 ? rnd() % 0x33 : rnd() % 2));
	ew8(0x26D5, (uint8_t)(rnd() % 2 ? 0 : rnd() % 4 ? 1u << rnd() % 8 | 1u << rnd() % 8 : rnd()));
	ew8(0x26D6, (uint8_t)(rnd() % 16 ? rnd() % 3 : rnd() % 6));
	sd_pat(0x26D7); sd_pat(0x26E8);
	ew8(0x26E2, (uint8_t)(0x20 + rnd() % 0x60)); ew8(0x26E3, (uint8_t)(0x20 + rnd() % 0x60));
	ew8(0x26E4, sd_cm()); ew8(0x26E5, sd_near(eb(0x26E4)));
	{ static const uint8_t s[] = { 0, 0, 3, 3, 3, 6, 6, 1, 2 }; ew8(0x26E6, (uint8_t)(rnd() % 20 ? s[rnd() % 9] : rnd() % 9)); }
	ew8(0x26E7, (uint8_t)(rnd() % 4 ? 0 : rnd() % 4)); ew8(0x26F3, (uint8_t)(rnd() % 6 == 0));
	ew8(0x1130, (uint8_t)(rnd() % 16 ? rnd() % 10 : rnd() % 13)); ew8(0x1131, (uint8_t)(rnd() % 16 ? rnd() % 7 : rnd())); ew8(0x1132, (uint8_t)(rnd() % 8 ? (rnd() % 2) * 6 : rnd()));
	ew8(0x1133, (uint8_t)(rnd() % 2 ? 0xFF : cfg_vol_rom[rnd() % 10])); ew8(0x1134, (uint8_t)(rnd() % 2 ? 0xFF : cfg_vol_rom[rnd() % 10]));
	ew8(0x1135, (uint8_t)(rnd() % 4 == 0)); ew8(0x1136, (uint8_t)(rnd() % 4 == 0)); ew8(0x1137, (uint8_t)(rnd() % 2)); ew8(0x1138, (uint8_t)(rnd() % 3));
	/* 구동하는 쪽 */
	ew8(0x113A, (uint8_t)(rnd() % 12 ? rnd() | 1 : rnd())); ew8(0x1204, (uint8_t)(rnd() % 6 ? 0x1E : rnd())); ew8(0x1205, (uint8_t)(rnd() % 3 ? 0 : rnd()));
	sd_rec(0x2FAA); sd_rec(0x2FBA); sd_rec(0x2FC7);
	if (rnd() % 2) ew8(0x2FAD, 0);
	if (rnd() % 3 == 0) ew8(0x2FC7, (uint8_t)(eb(0x2FBA) + rnd() % 5 - 2));
	if (rnd() % 12 == 0) ew8(0x2FC7, (uint8_t)(0xF9 + rnd() % 4));
	uint16_t from = (uint16_t)(rnd() % 12 ? rnd() % 200 : 0xFFFD + rnd() % 3), len = (uint16_t)(rnd() % 12 ? rnd() % 200 : rnd() % 3 ? 0 : 0xFFFF - from);
	for (int i = 0; i < 2; i++) {
		uint16_t r = (uint16_t)(0x2FCE + 6 * i);
		ew16(r, from); ew16((uint16_t)(r + 2), len);
		ew8((uint16_t)(r + 4), (uint8_t)(rnd() % 3 ? eb(0x2FCA) - rnd() % 12 : sd_vol())); ew8((uint16_t)(r + 5), (uint8_t)(rnd() % 6 ? 5 : rnd() % 3 ? 0 : rnd()));
	}
	{ int p = (int)(rnd() % 6); ew16(0x2FB0, (uint16_t)(p == 0 ? 0xFFFC + rnd() % 4 : p == 1 ? 1 + rnd() % 2 : p == 2 ? from + rnd() % 3 - 1 : p == 3 ? from + len + rnd() % 3 - 1 : rnd() % 400)); }
	ew8(0x2FB2, (uint8_t)(rnd() % 3 ? eb(0x1204) - rnd() % 3 : rnd())); ew16(0x2FB3, (uint16_t)(rnd() % 3 ? rnd() % 0x800 : rnd())); ew16(0x2FB5, (uint16_t)rnd());
	ew8(0x2FB7, (uint8_t)(rnd() % 3 ? eb(0x2FC7) + rnd() % 13 - 8 : rnd() % 3 ? 0xFF : rnd())); ew8(0x2FB8, (uint8_t)(rnd() % 3 ? 0x15 + rnd() % 6 : rnd()));
	{ int p = (int)(rnd() % 6); uint8_t at = eb(0x2FC8);
	  ew8(0x2FB9, (uint8_t)(p == 0 ? rnd() % 12 : p == 1 ? at + rnd() % 14 : p == 2 ? at + rnd() % 3 - 1 : p == 3 ? eb(0x2FC7) + rnd() % 3 - 2 : p == 4 ? eb(0x2FC9) + rnd() % 3 - 2 : rnd())); }
	ew8(0x2FC2, (uint8_t)(rnd() % 12 ? 0x30 + rnd() % 0x40 : 0)); ew8(0x2FC3, (uint8_t)(rnd() % 12 ? 0x30 + rnd() % 0x40 : 0)); ew8(0x2FC4, (uint8_t)(rnd() % 12 ? 0xFA : rnd()));
	ew8(0x2FC5, sd_vol()); ew8(0x2FC6, sd_vol());
	ew8(0x2FCD, (uint8_t)(rnd() % 3 ? rnd() & 0xF9 : rnd())); ew8(0x2FDA, (uint8_t)(rnd() % 6 != 0));
	/* 되읽기 */
	for (uint16_t a = 0x355C; a <= 0x3567; a++) ew8(a, (uint8_t)rnd());
	ew8(0x3563, (uint8_t)(rnd() % 4)); ew8(0x3566, (uint8_t)(rnd() % 3)); ew8(0x3564, (uint8_t)(rnd() % 3 ? rnd() % 3 : 0xFD + rnd() % 3)); ew8(0x3567, (uint8_t)(rnd() % 3 ? rnd() % 3 : 0xFD + rnd() % 3));
	ew8(0x3568, (uint8_t)(rnd() % 3 ? (rnd() % 2 ? 0x6D : 0xDB) + rnd() % 3 : rnd())); ew8(0x356A, (uint8_t)(rnd() % 3 ? 0 : rnd() % 4)); ew8(0x356B, (uint8_t)rnd());
	ew8(0x356C, (uint8_t)(rnd() % 3 == 0 ? 0 : rnd() % 3 ? 0x40 | rnd() % 0x40 : rnd()));
	ew8(0x2E33, (uint8_t)(rnd() % 3 ? (uint16_t[]){ 7, 0x0C, 0x12 }[rnd() % 3] + rnd() % 3 - 1 : rnd()));
	sd_pin = (uint8_t)(rnd() % 2);
}
static void sd_base(int k)
{
	p_base(k);
	sd_ram();
	/* 사양 */
	p_nv(0x202, (uint8_t)(rnd() % 4 ? rnd() % 4 : rnd() % 40));
	for (uint16_t o = 0x213; o <= 0x230; o++) if (o < 0x228 || rnd() % 3 == 0) p_nv(o, (uint8_t)(rnd() % 16 ? rnd() % 10 : rnd()));
	p_nv(0x2E4, (uint8_t)(rnd() % 4 ? 5 : rnd() % 3 ? rnd() % 12 : rnd())); p_nv(0x2E5, (uint8_t)(rnd() % 4 ? 5 : rnd() % 3 ? rnd() % 12 : rnd())); p_nv(0x2E6, (uint8_t)rnd()); p_nv(0x2E7, (uint8_t)rnd());
	p_nv(0x2E8, (uint8_t)(rnd() % 12 - 6)); p_nv(0x2E9, (uint8_t)(rnd() % 12));
	for (uint16_t o = 0x2EA; o <= 0x320; o++) p_nv(o, (uint8_t)(o >= 0x2F6 && o < 0x300 ? rnd() % 12 - 6 : o >= 0x300 && o < 0x30A ? rnd() % 12 : rnd() % 6 ? rnd() % 13 : 0x30 + rnd() % 8));
	for (uint16_t o = 0x321; o <= 0x323; o = (uint16_t)(o + 2)) { uint16_t v = (uint16_t)(rnd() % 4 ? rnd() % 60 : rnd() % 2 ? 0x3331 + rnd() % 4 : rnd()); p_nv(o, (uint8_t)(v >> 8)); p_nv((uint16_t)(o + 1), (uint8_t)v); }
	p_nv(0x325, (uint8_t)(rnd() % 10)); p_nv(0x326, (uint8_t)(rnd() % 10));
	for (uint16_t o = 0x332; o <= 0x335; o++) p_nv(o, (uint8_t)(rnd() % 16 ? rnd() % 10 : rnd()));
	ew8(0x1135, (uint8_t)(rnd() % 4 == 0));
	ew8(0x350A, (uint8_t)(rnd() % 2 ? 0 : rnd() % 4));
}
static void sd_ports(void)
{
	p_ports();
	emu_port_input(e, 0x268, 0x80, sd_pin ? 0x80 : 0);
	hal_pc_din_set(HAL_IN_PJ7, !sd_pin);
	hal_pc_snd_log_clear();
	snr_take();
}

/* ------------------------------------------------------------ 함수 표 */

static uint8_t snp(void) { return (uint8_t)(rnd() % 12 ? 0x30 + rnd() % 0x40 : 0); }
static uint8_t snv(void) { if (rnd() % 12 == 0) return (uint8_t)((rnd() % 2 ? 0x80 : 0) | (0x3E + rnd() % 4)); return (uint8_t)(rnd() % 3 ? rnd() % 2 * (0x80 | rnd() % 0x40) : rnd() % 8 ? rnd() % 0x40 : rnd()); }
PF(8A8B, 0xF3, 0x8A8B, uc.d = ua[0] = snp(); ab(ua[1] = snp()), snd_init(ua[0], ua[1])) P0(8B16, 0xF3, 0x8B16, snd_tick) P0(8B1B, 0xF3, 0x8B1B, snd_slot02) P0(8B24, 0xF3, 0x8B24, snd_slot3)
PB(8B61, 0xF3, 0x8B61, snd_power, 2) P0(8B7A, 0xF3, 0x8B7A, snd_dist_stop) P0(8B88, 0xF3, 0x8B88, snd_fault) P0(8B8F, 0xF3, 0x8B8F, snd_fault_stop) PB(8BD5, 0xF3, 0x8BD5, snd_say, 10) P0(8BEE, 0xF3, 0x8BEE, snd_say_stop)
PF(8BF5, 0xF3, 0x8BF5, uc.d = ua[0] = sd_cm(); ab(ua[1] = sd_near(ua[0])), snd_dist(ua[0], ua[1])) PR(8E76, 0xF3, 0x8E76, snd_say_busy) PR(8E65, 0xF3, 0x8E65, snd_fault_busy)
PF(8CD1, 0xF3, 0x8CD1, uc.d = ua[0] = snp(), snd_test_on(ua[0])) P0(8CF5, 0xF3, 0x8CF5, snd_test_off) P0(8D5E, 0xF3, 0x8D5E, snd_test_end)
PF(8D6B, 0xF3, 0x8D6B, uc.d = ua[0] = rnd() % 16 ? 0x30 + rnd() % 4 : rnd() & 0xFF; ab(ua[1] = rnd() % 16 ? rnd() % 3 : rnd() % 5), snd_line(ua[0], ua[1]))
P0(88E1, 0xF7, 0x88E1, drv_init) P0(883D, 0xF7, 0x883D, drv_clear) PF(888F, 0xF7, 0x888F, uc.d = ua[0] = snp(), drv_one(0, ua[0])) PF(88B8, 0xF7, 0x88B8, uc.d = ua[0] = snp(), drv_one(1, ua[0]))
PF(8957, 0xF7, 0x8957, uc.d = ua[0] = sd_cm(); ab(ua[1] = sd_near(ua[0])), drv_dist(ua[0], ua[1])) P0(8E71, 0xF7, 0x8E71, drv_tick) P0(8D41, 0xF7, 0x8D41, drv_check) PR(8FD5, 0xF7, 0x8FD5, drv_side)
PF(803C, 0xF4, 0x803C, uc.d = ua[0] = snv(); ab(ua[1] = rnd() % 8 ? 0 : snv()); if (rnd() % 2) { ua[1] = snv(); uc.ar[0] = (uint8_t)ua[1]; if (rnd() % 8) uc.d = ua[0] = 0; }, drv_out(ua[1], ua[0]))
/* 사양 값 */
PF(8809, 0xE0, 0x8809, uc.d = ua[0] = rnd() % 12 ? rnd() % 12 : rnd() & 0xFF, rtb(cfg_snd_level(ua[0]))) PF(AB3B, 0xE0, 0xAB3B, uc.d = ua[0] = rnd() % 12 ? rnd() % 2 : rnd() % 5, rtb(cfg_sel(ua[0], 0))) PF(ABC5, 0xE0, 0xABC5, uc.d = ua[0] = rnd() % 12 ? rnd() % 2 : rnd() % 5, rtb(cfg_sel(ua[0], 1)))
PR(A8F9, 0xE0, 0xA8F9, cfg_fault_vol) PR(A92E, 0xE0, 0xA92E, cfg_fault_pitch) PR(AAA2, 0xE0, 0xAAA2, cfg_say_delay) PR(AA6C, 0xE0, 0xAA6C, cfg_side_on) PR(AA87, 0xE0, 0xAA87, cfg_side_off)
#define PG1(id, FN, M) PF(id, 0xE0, 0x##id, uc.d = ua[0] = rnd() % 12 ? rnd() % (M) : (M) + rnd() % 3, rtb(FN(ua[0])))
PG1(A94C, cfg_fault_on, 6) PG1(A97C, cfg_fault_off, 6) PG1(A9A6, cfg_say_vol, 10) PG1(A9EF, cfg_say_pitch, 10) PG1(AA18, cfg_say_on, 10) PG1(AA42, cfg_say_off, 10) PG1(AC99, cfg_ramp_vol, 2)
PF(AC51, 0xE0, 0xAC51, , rtw(cfg_ramp_from())) PF(AC75, 0xE0, 0xAC75, , rtw(cfg_ramp_len()))

#define E(id) { #id, us_sp_##id, us_rp_##id, 0, 0 }
static ufn snd_t1[] = { E(8A8B), E(8B16), E(8B1B), E(8B24), E(8BF5), E(8B7A), E(8BD5), E(8BEE), E(8B88), E(8B8F), E(8D6B), E(8D5E), E(8957), E(8E71), E(8D41) };
static ufn snd_t2[] = { E(8B61), E(8E76), E(8E65), E(8CD1), E(8CF5), E(88E1), E(883D), E(888F), E(88B8), E(8FD5), E(803C), E(8809), E(AB3B), E(ABC5), E(A8F9), E(A92E), E(AAA2), E(AA6C), E(AA87),
	E(A94C), E(A97C), E(A9A6), E(A9EF), E(AA18), E(AA42), E(AC99), E(AC51), E(AC75) };
#undef E
static void snd_run(ufn *t, int nt, int each)
{
	p_state = sd_base; p_port = sd_ports; p_after = snd_after; tr_lo = 8;
	memset(snd_op_cnt, 0, sizeof snd_op_cnt); memset(snd_loud, 0, sizeof snd_loud);
	p_run(t, nt, each);
	p_state = p_base; p_port = p_ports; p_after = NULL; tr_lo = 0x44;
	printf("  소리 출력 같음: 준비 %ld, 음높이 %ld, 출력 %ld (조용 %ld, 음만 %ld, 울림 %ld)\n", snd_op_cnt[1], snd_op_cnt[2], snd_op_cnt[3], snd_loud[0], snd_loud[1], snd_loud[2]);
}
static void test_snd_fn(void)
{
	TEST_ASSERT_EQUAL_HEX8_ARRAY(((const uint8_t[]){ 0xFF, 0x0F, 0x14, 0x00, 0x5D, 0x40 }), fd(0x74E7), 6);
	snd_run(snd_t1, (int)(sizeof snd_t1 / sizeof snd_t1[0]), 12000);
}
static void test_snd_small(void) { snd_run(snd_t2, (int)(sizeof snd_t2 / sizeof snd_t2[0]), 600); }
