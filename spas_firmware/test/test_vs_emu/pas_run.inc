/* 전압 판정·PAS 켜기 요청·PAS 경고 전체 시나리오 (test_main.c 가 포함한다)
 *
 * 원본 펌웨어 전체를 전원 켬부터 돌리고 C 는 이 모듈의 함수만 자기 RAM(pas_ram)으로 따라간다. pas_ram 은 원본에서 옮겨 오지 않는다.
 *  - 원본이 pr_f 의 함수에 들어가면 나머지 RAM 을 원본에서 받아 두고, 나올 때 C 함수를 부른 뒤 pas_ram 전체, DEM, BGND 수를 견준다.
 *  - 그 밖의 RAM(15B8 15C3 요청, 505 버퍼 등)은 C 가 바꾼 바이트가 원본과 같은지 본다. 원본만 바뀐 것(인터럽트)은 주소를 모아 보여 준다.
 *  - 다른 모듈(HMI, 진단)이 pas_ram 에 쓴 값은 다음 함수 앞에서 C 에도 쓰고 주소를 모아 보여 준다.
 */
static uint8_t pr_b;
static void pr_hmi(void) { warn_hmi(pr_b); }
static const struct { uint8_t pg; uint16_t pc; void (*fn)(void); } pr_f[] = {
	{ 0xF6, 0x8000, adc_init }, { 0xF6, 0x8029, adc_start }, { 0xF6, 0x8047, adc_read }, { 0xF9, 0x8120, pwr_init }, { 0xF9, 0x812D, pwr_judge }, { 0xF9, 0x8250, pwr_dem_init },
	{ 0xF9, 0x8266, pwr_dem_mask }, { 0xF9, 0x82A8, pwr_dem }, { 0xF9, 0x8304, pwr_latch }, { 0xF9, 0x8314, pwr_stop }, { 0xF9, 0x8381, st_init }, { 0xF9, 0x83AD, st_slot4 },
	{ 0xF5, 0xA843, pas_init }, { 0xF5, 0xA8D2, pas_common }, { 0xF5, 0xA9B5, pas_slot4 }, { 0xF5, 0xAA26, pas_slot13 }, { 0xF5, 0xAB1A, pas_inputs }, { 0xF5, 0xACA3, pas_step },
	{ 0xF5, 0xAF45, pas_act }, { 0xF5, 0xB231, pas_b231 }, { 0xF5, 0xB290, pas_b290 }, { 0xE6, 0x8003, pas_e6 }, { 0xF1, 0x8DCE, park_8dce }, { 0xE1, 0x8188, led_init }, { 0xE1, 0x81AD, led_step },
	{ 0xF4, 0xB77D, warn_init }, { 0xF4, 0xB866, warn_slot3 }, { 0xF4, 0xB23F, pr_hmi },
};
#define PR_N ((int)(sizeof pr_f / sizeof pr_f[0]))
static long pr_cnt[PR_N];
static uint16_t pr_ext[0x10000], pr_only[0x10000];
static struct { unsigned mode, pow, volt, lvl_f, lvl_r, b6; int frames, n505; uint8_t seq[4000][8]; uint16_t at[4000]; } pr_s;
static uint8_t pr_pe3;

static void pr_505(uint8_t *seq, int *n, uint16_t *at, const uint8_t *d, int t)     /* B1–B6 가 바뀔 때마다 적는다 */
{
	if (*n && !memcmp(seq + 8 * (*n - 1) + 1, d + 1, 6)) return;
	if (*n >= 4000) return;
	memcpy(seq + 8 * *n, d, 8); at[(*n)++] = (uint16_t)t;
}
static void pr_orig(pas_ram_t *r)
{
#define X(a, n, name) emu_read_block(e, G(0x##a), r->name, n);
	PAS_RAM_LIST(X)
#undef X
}
static uint16_t pr_addr(size_t off)
{
#define X(a, n, name) if (off >= offsetof(pas_ram_t, name) && off < offsetof(pas_ram_t, name) + (n)) return (uint16_t)(0x##a + (off - offsetof(pas_ram_t, name)));
	PAS_RAM_LIST(X)
#undef X
	return 0;
}
static int pr_diff(const char *ctx)
{
	pas_ram_t o;
	int bad = 0;
	pr_orig(&o);
	for (size_t i = 0; i < sizeof o; i++) {
		uint8_t c = ((uint8_t *)&pas_ram)[i], v = ((uint8_t *)&o)[i];
		if (c != v && bad++ < 12) printf("  [%s] %04X: C %02X, 원본 %02X\n", ctx, pr_addr(i), c, v);
	}
	return bad;
}
static uint8_t pr_in[0x4000];
static void pr_take(uint8_t *b) { size_t n = 0; for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) entry_to_bytes(&can_ram_map[i], b + n); }
static int pr_rest(const char *ctx)
{
	static uint8_t now[0x4000];
	size_t n = 0;
	int bad = 0;
	pr_take(now);
	for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) {
		const can_ram_entry *m = &can_ram_map[i];
		if (!strncmp(m->name, "pas.", 4)) continue;
		uint8_t ob[4096];
		emu_read_block(e, G(m->addr), ob, m->size);
		if (!memcmp(ob, now + n, m->size)) continue;
		for (unsigned k = 0; k < m->size; k++) {
			uint8_t o = ob[k], c = now[n + k];
			if (o == c) continue;
			if (c == pr_in[n + k]) { pr_only[m->addr + k]++; continue; }
			if (bad++ < 8) printf("  [%s] %s %04X: C %02X, 원본 %02X (앞 %02X)\n", ctx, m->name, m->addr + k, c, o, pr_in[n + k]);
		}
	}
	return bad;
}

static void pr_case(const char *name, int ticks, void (*input)(int tick), void (*spec)(int tick))
{
	emu_t *keep = e;
	e = emu_create(pf, df);
	emu_atd_set(e, 0, 0x940); emu_atd_set(e, 2, 0x7D0);
	emu_atd_link(e, 6, 0x258, 0x80, 0x7D0, 0); emu_atd_link(e, 8, 0x258, 0x40, 0x7D0, 0);     /* 표시등 전류 정상 */
	pr_pe3 = 1;
	emu_port_input(e, 0x08, 0x08, 0x08);
	emu_port_input(e, 0x250, 0x80, 0x80);
	snd_in_ok();
	nv_run_to(0x7E4F0F);
	hal_pc_reset();
	cold_boot();
	stubs_reset();
	memset(pr_cnt, 0, sizeof pr_cnt); memset(pr_ext, 0, sizeof pr_ext); memset(pr_only, 0, sizeof pr_only); memset(&pr_s, 0, sizeof pr_s);
	int bad = 0, tick = -1, fi = -1, started = 0;
	uint16_t fsp = 0;
	uint32_t bg = 0;
	static pas_ram_t shadow;
	char ctx[96] = "";
	while (!bad && tick < ticks) {
		emu_regs r;
		if (emu_step(e) == EMU_HALT) { printf("  멈춤 %s\n", emu_halt_reason(e)); bad++; break; }
		emu_get_regs(e, &r);
		int t = ew(0x1320);
		if (fi < 0 && t != tick && t < 0x8000) {
			tick = t;
			input(tick);
			if (spec) spec(tick);
			if (started) { uint8_t m = eb(P_MODE), p = eb(V_POWER), v = eb(V_VOLT); pr_s.mode |= 1u << (m & 7); pr_s.pow |= 1u << (p & 7); pr_s.volt |= 1u << (v & 7); }
			emu_can_frame f;
			while (emu_can_pop_tx(e, &f, NULL)) if (f.id == 0x505) {
				pr_s.frames++;
				pr_505(pr_s.seq[0], &pr_s.n505, pr_s.at, f.data, tick);
				for (int i = 0; i < 5; i++) { uint8_t x = eb((uint16_t)(0x35F7 + i)), y = eb((uint16_t)(0x35FD + i)); pr_s.lvl_r |= 1u << (x & 7); pr_s.lvl_f |= 1u << (y & 7); }
				pr_s.b6 |= 1u << (f.data[6] & 31);
			}
		}
		if (fi < 0) {
			for (int i = 0; i < PR_N && fi < 0; i++) if (r.pc == pr_f[i].pc && r.ppage == pr_f[i].pg) fi = i;
			if (fi < 0) continue;
			if (pr_f[fi].fn == park_8dce && eb(0xAC5F) != 0) { fi = -1; continue; }                    /* 단계 1 부터는 주차 모듈의 몫 */
			fsp = r.sp; pr_b = r.b; sno_n = 0; hal_pc_snd_log_clear();
			snprintf(ctx, sizeof ctx, "%s 틱 %d %02X:%04X", name, tick, r.ppage, r.pc);
			size_t bn;
			emu_bgnd_log(e, &bn, &bg);
			if (!started) { bad += pr_diff("켠 직후") != 0; pr_orig(&shadow); started = 1; }
			pas_ram_t o, own = pas_ram;
			pr_orig(&o);
			for (size_t i = 0; i < sizeof o; i++) if (((uint8_t *)&o)[i] != ((uint8_t *)&shadow)[i]) { ((uint8_t *)&own)[i] = ((uint8_t *)&o)[i]; pr_ext[pr_addr(i)]++; }
			c_from_emu();
			pas_ram = own;
			pr_take(pr_in);
			hal_pc_ain_set(HAL_AIN_POWER, emu_read_global(e, 0x2D0)); hal_pc_ain_set(HAL_AIN_VOLT, emu_read_global(e, 0x2D4)); hal_pc_ain_set(HAL_AIN_PAS_LED, emu_read_global(e, 0x2DC)); hal_pc_ain_set(HAL_AIN_SPAS_LED, emu_read_global(e, 0x2E0)); hal_pc_ain_set(HAL_AIN_SND, emu_read_global(e, 0x2D6));
			hal_pc_din_set(HAL_IN_PAS_SWITCH, !pr_pe3);
			continue;
		}
		if ((r.ppage == 0xF4 || r.ppage == 0xF7) && sno_pc(emu_local_to_global(e, r.pc))) { printf("  [%s] 원본의 소리 핀\n", ctx); bad++; }
		if (r.ppage == 0xF1 && r.pc == 0x8C12) park_stale[0] = eb((uint16_t)(r.sp + 3));           /* 넣지 않은 지역 변수 (park.h) */
		if (r.ppage == 0xF1 && r.pc == 0x98C7) { park_stale[1] = (int16_t)ew((uint16_t)(r.sp + 5)); park_stale[2] = (int16_t)ew((uint16_t)(r.sp + 7)); park_stale[3] = (int16_t)ew((uint16_t)(r.sp + 1)); }
		if (r.sp != (uint16_t)(fsp + 3)) continue;
		ext_stub_log_clear();
		pr_f[fi].fn();
		uint32_t bt;
		size_t bn;
		emu_bgnd_log(e, &bn, &bt);
		int cb = ur_count(EXT_BGND, EXT_BGND);
		bad += pr_diff(ctx) != 0;
		bad += pr_rest(ctx) != 0;
		bad += snd_ops_cmp(ctx);
		if (cb != (int)(bt - bg)) { printf("  [%s] BGND 원본 %d, C %d\n", ctx, (int)(bt - bg), cb); bad++; }
		pr_orig(&shadow);
		pr_cnt[fi]++;
		fi = -1;
	}
	long tot = 0;
	for (int i = 0; i < PR_N; i++) tot += pr_cnt[i];
	printf("%s: %d 틱, 함수 %ld 번. 전원 상태 %02X, 전압 %02X, 모드 %02X, 단계 뒤 %02X 앞 %02X, 505 %d 장(바뀜 %d), B6 종류 %08X\n", name, tick, tot, pr_s.pow, pr_s.volt, pr_s.mode, pr_s.lvl_r, pr_s.lvl_f, pr_s.frames, pr_s.n505, pr_s.b6);
	printf("  다른 모듈이 쓴 값:");
	for (int a = 0; a < 0x10000; a++) if (pr_ext[a]) printf(" %04X×%u", a, pr_ext[a]);
	printf("\n  함수가 도는 동안 원본만 바뀐 곳:");
	int k = 0;
	for (int a = 0; a < 0x10000; a++) if (pr_only[a] && k++ < 60) printf(" %04X", a);
	printf("\n");
	emu_destroy(e);
	e = keep;
	hal_pc_reset();
	ext_stub_reset();
	TEST_ASSERT_EQUAL_INT_MESSAGE(0, bad, name);
}

/* ---- 입력 */
static void pr_sw(int down) { pr_pe3 = (uint8_t)!down; emu_port_input(e, 0x08, 0x08, down ? 0 : 0x08); }
static void pr_far(int cm) { for (int c = 0; c < 8; c++) { int d[1] = { cm + 7 * (c & 3) }; ue_dist(c, 0, cm > 0, d); ue_dist(c, 2, cm > 0, d); } }

/* 1. 전원(AN0)·전압(AN2)이 문턱을 오르내린다 */
static void in_volt(int t)
{
	if (t == 0) { u_good(); uv_kmh = 0; uv_gear = 7; uv_temp = 120; pr_far(70); }
	u_bus(t);
	if (t < 300) return;
	static const uint8_t v0[] = { 0x94, 0x74, 0x60, 0x50, 0x4A, 0x00, 0x55, 0x6A, 0x74, 0x94, 0xC2, 0xC8, 0xD0, 0xD8, 0xF8, 0xCE, 0xC0, 0xBA, 0x94, 0x00, 0x94 };
	static const uint8_t v2[] = { 0x7D, 0x68, 0x62, 0x40, 0x34, 0x2D, 0x2A, 0x00, 0x30, 0x40, 0x68, 0x7D };
	int k = (t - 300) / 60;
	if (k < (int)sizeof v0) emu_atd_set(e, 0, (uint16_t)(v0[k] << 4));
	else if (k - (int)sizeof v0 < (int)sizeof v2) emu_atd_set(e, 2, (uint16_t)(v2[k - (int)sizeof v0] << 4));
}
/* 2. 기어·차속·스위치. 물체는 다가왔다 멀어진다 */
static void in_gear(int t)
{
	static const struct { int t, gear, kmh, sw; } s[] = {
		{ 0, 0, 0, 0 }, { 300, 7, 0, 0 }, { 700, 6, 0, 0 }, { 800, 5, 0, 0 }, { 1000, 5, 0, 1 }, { 1040, 5, 0, 0 }, { 1300, 5, 8, 0 }, { 1450, 5, 15, 0 }, { 1600, 5, 32, 0 }, { 1750, 5, 6, 0 },
		{ 2000, 5, 3, 1 }, { 2050, 5, 3, 0 }, { 2200, 7, 3, 0 }, { 2350, 7, 3, 1 }, { 2380, 7, 3, 0 }, { 2600, 0, 0, 0 }, { 2750, 7, 12, 0 }, { 2900, 5, 0, 0 }, { 3000, 5, 0, 1 }, { 3300, 5, 0, 0 },
	};
	if (t == 0) { u_good(); uv_temp = 120; }
	for (unsigned i = 0; i < sizeof s / sizeof s[0]; i++) if (t == s[i].t) { uv_gear = s[i].gear; uv_kmh = s[i].kmh; pr_sw(s[i].sw); }
	if (t % 8 == 0) { int p = t % 700; pr_far(p < 350 ? 200 - p / 2 : 25 + (p - 350) / 2); }
	u_bus(t);
}
/* 3. 후진: 센서마다 다른 거리, 센서 고장 */
static void in_near(int t)
{
	if (t == 0) { u_good(); uv_temp = 120; uv_kmh = 0; uv_gear = 7; }
	u_bus(t);
	if (t == 1500) uv_gear = 5;
	if (t == 1540) pr_sw(1);
	if (t == 1580) pr_sw(0);
	if (t == 2100) for (int c = 0; c < 4; c++) { ue(c, 0, 0, NULL); ue(c, 1, 0, NULL); ue(c, 2, 0, NULL); }
	if (t == 2500) for (int c = 4; c < 8; c++) { ue(c, 0, 0, NULL); ue(c, 1, 0, NULL); ue(c, 2, 0, NULL); }
	if (t == 2900) u_good();
	if (t >= 2100 && t < 2920) return;
	if (t % 50 == 0) for (int c = 0; c < 8; c++) {
		int w = (int)(rnd() % 5), d[1] = { w == 0 ? 20 + (int)(rnd() % 10) : w == 1 ? 32 + (int)(rnd() % 25) : w == 2 ? 60 + (int)(rnd() % 30) : w == 3 ? 100 + (int)(rnd() % 40) : 0 };
		ue_dist(c, 0, w < 4, d); ue_dist(c, 2, w < 4, d);
	}
}
/* 4. 사양을 바꿔 가며: 소리를 직접 내는 것 [1183], 기어로 방향 정하기 [1371], 거리·속도 문턱 */
static uint32_t pr_seed;
static void pr_spec(int t)
{
	if (t > 450) return;
	uint32_t was = rng;
	rng = pr_seed;
	for (int i = 0; i < 3; i++) p_nv((uint16_t)(0x336 + i), (uint8_t)(120 - 40 * i + rnd() % 30));
	p_nv(0x203, (uint8_t)(rnd() % 3)); p_nv(0x204, (uint8_t)(rnd() % 3)); p_nv(0x209, (uint8_t)(rnd() % 2)); p_nv(0x20A, (uint8_t)(rnd() % 2)); p_nv(0x200, (uint8_t)(rnd() % 3));
	for (uint16_t o = 0x228; o <= 0x22B; o++) p_nv(o, (uint8_t)(rnd() % 4));
	for (uint16_t o = 0x32F; o <= 0x331; o++) p_nv(o, (uint8_t)(8 + rnd() % 8));
	uint8_t o71 = (uint8_t)(rnd() % 2), o63 = (uint8_t)(rnd() % 6), o64 = (uint8_t)(rnd() % 3 == 0);
	if (t > 40) { ew8(0x1371, o71); ew8(0x1363, o63); ew8(0x1364, o64); }
	rng = was;
}
static void test_pas_run_volt(void)
{
	pr_case("전압·전원", 2500, in_volt, NULL);
	TEST_ASSERT_EQUAL_HEX(0x1F, pr_s.pow);
	TEST_ASSERT_EQUAL_HEX(0x07, pr_s.volt);
}
static void test_pas_run_gear(void) { pr_case("기어·속도·스위치", 3500, in_gear, NULL); }
static void test_pas_run_near(void) { pr_case("거리와 고장", 3400, in_near, NULL); }
static void test_pas_run_spec(void) { for (int k = 0; k < 4; k++) { char m[24]; snprintf(m, sizeof m, "사양 %d", k); pr_seed = 0x77u + 991u * (uint32_t)k; pr_case(m, 1700, in_gear, pr_spec); } }

/* 주차 쪽 모듈까지 모두 준비되게 하는 프레임 (in_park 와 같다): 주차 단계가 1 로 넘어가고 경고가 되돌아가지 않는다 */
static void pr_bus(int t)
{
	static unsigned seq;
	if (t == 0) seq = 0;
	if (t < 50) return;
	uint8_t a[8] = { 3, 0, 8, 0, 0, (uint8_t)++seq, 0x5A }, b[8] = { 0, 0, 0, 0, 0x50, (uint8_t)t };
	for (int i = 0; i < 7; i++) { a[7] = (uint8_t)(a[7] + a[i]); b[7] = (uint8_t)(b[7] + b[i]); }
	u_can(0x392, 8, a); u_can(0x4B1, 8, b);
	{ uint8_t c[8] = { 0, 0, 0xFF, 3, 0, 0, 0xFF, 0x0F }; u_can(0x220, 8, c); }
	{ uint8_t c[8] = { 0, 0, 0, 0, 0, 0, 0x30 }; u_can(0x153, 8, c); }
	if (t % 10 == 0) { uint8_t c[8] = { (uint8_t)t }; u_can(0x580, 1, c + 1); u_can(0x428, 8, c); }
	if (t == 200) { uint8_t c[8] = { 3, 0x14, 0xFF, 0 }; u_can(0x7B1, 8, c); }
}

/* 5. C 전체가 자기 시계로 돈다. 다른 모듈의 값을 하나도 넣어 주지 않고, 버스·스위치·전압·에코만 원본과 같게 준다.
 * 0틱부터 505 의 B1–B6 이 바뀐 차례를 하나도 빼지 않고 바뀐 틱까지 견준다. B0(HMI 부호)는 아직 대역이라 뺀다. */
static int po_ready;                          /* 원본의 주차 단계가 0 을 벗어난 틱 */
#define SR_BG_SPEC(g) ((g) == 0x78F84Au || (g) == 0x78FBD3u)     /* 쉬는 시간에 사양 레코드를 훑는 E3: NV 와 같이 몇 틱 어긋난다. test_spec_* 가 견준다 */
static int po_obg[2];                         /* 원본의 BGND: 그 E3 두 곳, 나머지 */
static int po_bgnd(int spec)                  /* C 의 BGND */
{
	size_t n;
	const ext_call *x = ext_stub_log(&n);
	int c = 0;
	TEST_ASSERT_FALSE_MESSAGE(ext_stub_log_lost(), "기록이 넘침");
	for (size_t i = 0; i < n; i++) c += x[i].fn == EXT_BGND && SR_BG_SPEC(x[i].a) == spec;
	return c;
}
static int nr_oready;                         /* 원본의 NV 가 준비된 틱 ([1320]) */

static int po_k, po_end;                      /* 경우 번호, 견주는 끝 틱 */
static void in_own(int t)
{
	static const int cm[4][8] = { { 45, 45, 45, 45, 45, 45, 45, 45 }, { 100, 70, 70, 100, 100, 70, 70, 100 }, { 0, 0, 0, 0, 28, 75, 0, 0 }, { 75, 28, 0, 0, 0, 0, 0, 105 } };
	if (t == 0) { uv_kmh = 0; uv_gear = 7; uv_temp = 120; }
	if (t == 900) uv_gear = 0;
	if (t == 1100) uv_gear = 5;
	if (t == 1300 || t == 1340) { if (u_can_c) hal_pc_din_set(HAL_IN_PAS_SWITCH, t == 1300); else pr_sw(t == 1300); }
	if (t == 1600) uv_gear = 7;
	if (t == 0) for (int c = 0; c < 8; c++) for (int k = 0; k < 3; k++) {
		emu_us_echo x = { 0 };
		int d = cm[po_k][c];
		x.count = k == 1 || d ? 2 : 1; x.p[0].width_us = 700;
		if (k == 1) { x.p[0].start_us = 1200; x.p[1].start_us = 2500; x.p[1].width_us = 300; }
		else if (d) { x.p[1].start_us = (uint16_t)(d * 583 / 10); x.p[1].width_us = 320; }
		so_echo[c][k] = x;
		if (!u_can_c) (k == 0 ? emu_us_set_echo : k == 1 ? emu_us_set_echo_diag : emu_us_set_echo_side)(e, (uint8_t)c, &x);
	}
	u_bus(t);
	if (po_k & 1) pr_bus(t);
}
#define PO_WATCH { 0x136A, V_POWER, V_VOLT, 0x34FF, P_MODE, P_WANT, P_KEY, 0x2CCB, W_READ, W_ON, 0x2AB4, 0x2AB5, P_NVST, P_FAULT, P_REV, W_B0 }
static void po_trace(const char *who, int t, uint8_t (*rd)(uint16_t), uint8_t *was)
{
	static const uint16_t w[] = PO_WATCH;
	uint8_t v[sizeof w / 2 + 4];
	for (unsigned i = 0; i < sizeof w / 2; i++) v[i] = w[i] == 0x136A && rd == pb ? 0 : rd(w[i]);
	{ static const uint16_t nw[] = { NV_ST, NV_LD_ST, NV_LD_BLK, NV_STEP }; for (unsigned i = 0; i < 4; i++) v[sizeof w / 2 + i] = rd == pb ? n8(nw[i]) : eb(nw[i]); }
	if (!memcmp(v, was, sizeof v)) return;
	memcpy(was, v, sizeof v);
	printf("  %s %4d:", who, t);
	for (unsigned i = 0; i < sizeof v; i++) printf(" %04X=%02X", i < sizeof w / 2 ? w[i] : (unsigned)(i - sizeof w / 2), v[i]);
	printf("\n");
}
#define PO_LABEL 1                            /* 원본 쪽 틱 번호는 첫 틱 앞의 부팅 구간을 0 으로 세어 늘 1 크다 */
static nr_row po_no[NR_TICKS + 1], po_na[NR_TICKS + 1];     /* 틱마다 NV 의 진행: 원본, C */
static void po_orig(int ticks, void (*input)(int tick))
{
	emu_t *keep = e;
	uint8_t was[32] = { 0xEE };
	e = emu_create(pf, df);
	emu_atd_set(e, 0, 0x940); emu_atd_set(e, 2, 0x7D0);
	emu_atd_link(e, 6, 0x258, 0x80, 0x7D0, 0); emu_atd_link(e, 8, 0x258, 0x40, 0x7D0, 0);
	emu_port_input(e, 0x08, 0x08, 0x08);
	emu_port_input(e, 0x250, 0x80, 0x80);
	snd_in_ok();
	nv_run_to(0x7E4F0F);
	memset(&pr_s, 0, sizeof pr_s);
	po_ready = nr_oready = -1;
	rt_reset();
	emu_set_trace(e, rt_trace, NULL);
	for (int t = 0; t < ticks; t++) {
		input(t);
		emu_run_ticks(e, 1, 1000000000ull);
		if (po_ready < 0 && eb(0xAC5F)) po_ready = t;
		if (nr_oready < 0 && eb(NV_ST) == 6) nr_oready = t - 1;
		if (t >= PO_LABEL && t - PO_LABEL < NR_TICKS) nr_take(&po_no[t - PO_LABEL], nr_o);
		emu_can_frame f;
		while (emu_can_pop_tx(e, &f, NULL)) if (f.id == 0x505) { pr_s.frames += t - 1 < po_end; pr_505(pr_s.seq[0], &pr_s.n505, pr_s.at, f.data, t); }
		if (getenv("PO_TRACE")) po_trace("원본", t, eb, was);
	}
	for (int t = 0; t < NR_TICKS; t++) nr_late[t] = rt_nv[t] ? (uint16_t)(rt_nv[t] + rt_isr[t]) : 0;
	{ size_t n; uint32_t tot; const emu_bgnd_event *ev = emu_bgnd_log(e, &n, &tot); TEST_ASSERT_TRUE(tot == n); po_obg[0] = po_obg[1] = 0; for (size_t i = 0; i < n; i++) po_obg[!SR_BG_SPEC(ev[i].pc)]++; }
	emu_destroy(e);
	e = keep;
}
/* 주차 쪽 모듈이 모두 준비된 상태. 기어를 D 로 바꾸면 대역 모듈이 경고(F4:B85C)와 초음파를 다시 시작시킨다 */
static void test_pas_run_ready(void)
{
	po_k = 3;
	pr_case("주차 준비됨", 1900, in_own, NULL);
	TEST_ASSERT_TRUE(pr_ext[W_READ] > 0);
}
/* C 를 처음부터 돈다. feed: 원본이 그 틱에 NV 에 늦게 들어간 만큼(nr_late)을 넣는다. 돌려주는 값은 NV 가 준비된 틱 */
static uint8_t po_cs[4000][8];
static uint16_t po_ct[4000];
/* 주차가 준비되는 경우(po_k 1 3)는 1050틱쯤 사양을 다시 읽고 센서를 다시 켠다. 다시 읽기가 끝나는 틱은 NV 일의 차례에 달려 몇 틱 어긋나고,
 * 원본은 일이 밀린 틱에 505 를 한 틱 늦게 보낸다. 그래서 그 뒤의 505 는 값의 차례와 한 주기(10틱) + 1틱까지만 판정한다(nv_map.md 9.5). 그 틱까지 맞추어 끝까지 견주는 시험은 sm_run.inc 의 sr_c_run (test_car_*, test_sm_run_*) */
#define PO_RELOAD 1050
static int po_c(int ticks, int feed, int *n505, int *frames)
{
	uint8_t was[32] = { 0xEE };
	int ready = -1;
	*n505 = *frames = 0;
	sched_table = sched_slots;
	hal_pc_reset();
	memcpy(hal_pc_nv_image(), df, HAL_NV_SIZE);
	ext_stub_reset();
	cold_boot();
	rom_hook();
	memset(&so, 0, sizeof so);
	us_out = 0;
	hal_pc_ain_set(HAL_AIN_POWER, 0x94); hal_pc_ain_set(HAL_AIN_VOLT, 0x7D);
	spas_start();
	TEST_ASSERT_EQUAL_UINT8(4, sched_step());              /* 원본처럼 첫 틱 앞에 슬롯 4 (test_tx_timing 과 같다) */
	hal_pc_advance_us(2);
	so_us = 2;
	if (feed) { rt_begin(); rt_end = (uint64_t)(po_k & 1 ? PO_RELOAD : po_end) * 5000u; }
	so_ops();
	for (int ms = 0; ms < ticks * 5; ms++) {
		int next = (int16_t)(sched_tick[0] << 8 | sched_tick[1]) + 1;
		u_can_c = true;
		if (ms % 5 == 0) in_own(ms / 5);
		if (feed && ms % 5 == 0) rt_tick(ms / 5);
		u_can_c = false;
		nv_reach_fix = feed && next < NR_TICKS ? nr_late[next] : 0;
		so_lamps();
		spas_tick(hal_tick_ms());
		if (ready < 0 && n8(NV_ST) == 6) ready = ms / 5;
		so_ops();
		so_until((uint64_t)(ms + 1) * 1000u);
		if (ms % 5 == 4 && ms / 5 < NR_TICKS) nr_take(&po_na[ms / 5], nr_c);
		if (getenv("PO_TRACE") && ms % 5 == 4) po_trace(feed ? "C" : "C 혼자", ms / 5, pb, was);
		hal_can_frame f;
		uint32_t at;
		while (hal_pc_can_take_tx(&f, &at)) if (f.id == 0x505) { *frames += ms / 5 < po_end; pr_505(po_cs[0], n505, po_ct, f.data, ms / 5); }
	}
	nv_reach_fix = 0;
	so_fire_fix = NULL; so_phase = NULL; so_t0 = NULL;
	so_bgnd("C 혼자");
	return ready;
}
/* 0틱부터 505 의 바뀜을 차례로 견준다. 값이 다른 줄 수를 돌려주고, 바뀐 틱의 가장 큰 차이는 late 에 */
static int po_cmp(const uint8_t (*os)[8], const uint16_t *ot, int on_, int cn_, int end, int show, int *late)
{
	int wrong = 0;
	*late = 0;
	while (on_ > 0 && ot[on_ - 1] - PO_LABEL >= end) on_--;
	while (cn_ > 0 && po_ct[cn_ - 1] >= end) cn_--;
	for (int i = 0; i < on_ || i < cn_; i++) {
		int d = i >= on_ || i >= cn_ || memcmp(os[i] + 1, po_cs[i] + 1, 6) != 0, dt = d ? 0 : abs((int)ot[i] - PO_LABEL - (int)po_ct[i]);
		if (dt > *late) *late = dt;
		wrong += d;
		if (!show) continue;
		printf("   %c", d || dt ? '*' : ' ');
		if (i < on_) printf(" 원본 %4d %02X %02X %02X %02X %02X %02X", ot[i] - PO_LABEL, os[i][1], os[i][2], os[i][3], os[i][4], os[i][5], os[i][6]);
		if (i < cn_) printf(" | C %4u %02X %02X %02X %02X %02X %02X", po_ct[i], po_cs[i][1], po_cs[i][2], po_cs[i][3], po_cs[i][4], po_cs[i][5], po_cs[i][6]);
		printf("\n");
	}
	return wrong;
}
static void po_go(nr_row *a) { int n, fr; po_c(NR_TICKS, 1, &n, &fr); memmove(a, po_na, NR_TICKS * sizeof *a); }
static void test_pas_run_own(void)
{
	enum { TK = 1900 };
	int bad = 0, kinds = 0;
	for (po_k = 0; po_k < 4; po_k++) {
		static uint8_t os[4000][8];
		static uint16_t ot[4000];
		int cn_, frames, late, wrong, end = po_end = TK;
		po_orig(TK + PO_LABEL, in_own);
		int on_ = pr_s.n505, oready = nr_oready;
		memcpy(os, pr_s.seq, sizeof os); memcpy(ot, pr_s.at, sizeof ot);
		nr_late_print("버스·초음파");
		int fit = nr_fit(po_go, po_no, po_na, oready), ready = po_c(TK, 1, &cn_, &frames);
		wrong = po_cmp((const uint8_t (*)[8])os, ot, on_, cn_, end, 1, &late);
		printf("C 단독 %d (원본의 틱별 늦음): 505 원본 %d C %d 장, 0–%d틱 값이 다름 %d, 틱 차이 최대 %d, NV 준비 원본 %d C %d, 쏨 %d, 모드 %u, BGND 원본 %d+%d C %d+%d, 원본의 주차 준비 틱 %d, 눈금 옆이라 옮긴 틱 %d\n",
		       po_k, pr_s.frames, frames, end, wrong, late, oready, ready, so.shots, pb(P_MODE), po_obg[0], po_obg[1], po_bgnd(1), po_bgnd(0), po_ready, fit);
		if (rt_slip) printf("  초음파 타이머 어긋남 %d\n", rt_slip);
		int far = 0, early = po_cmp((const uint8_t (*)[8])os, ot, on_, cn_, po_k & 1 ? PO_RELOAD : TK, 0, &far) + far;
		bad += (fit < 0) + rt_slip + wrong + early + (late > (po_k & 1 ? 11 : 0)) + (ready != oready) + (abs(frames - pr_s.frames) > (po_k & 1)) + (po_bgnd(0) != po_obg[1]) + ((po_bgnd(1) > 0) != (po_obg[0] > 0));
		kinds += cn_;
		/* 제품처럼 늦음도 C 의 고정값으로: NV 준비가 몇 틱 어긋나고, 505 는 10틱마다라 한두 장까지 밀린다. 얼마나인지 적고 NV 준비만 판정한다 */
		ready = po_c(TK, 0, &cn_, &frames);
		wrong = po_cmp((const uint8_t (*)[8])os, ot, on_, cn_, end, 0, &late);
		printf("C 단독 %d (C 의 고정 늦음): NV 준비 원본 %d C %d, 505 값이 다름 %d, 틱 차이 최대 %d\n", po_k, oready, ready, wrong, late);
		bad += abs(ready - oready) > 10 || po_bgnd(0) != po_obg[1] || (po_bgnd(1) > 0) != (po_obg[0] > 0);
	}
	hal_pc_reset();
	ext_stub_reset();
	TEST_ASSERT_TRUE(kinds >= 40);
	TEST_ASSERT_EQUAL_INT(0, bad);
}
