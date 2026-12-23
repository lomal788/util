/* 초음파 전체 시나리오 (test_main.c 가 포함한다)
 *
 * 원본 펌웨어 전체를 전원 켬부터 돌리고, C 는 초음파 모듈만 자기 RAM 으로 따라간다. C 의 초음파 RAM 은 원본에서 옮겨 오지 않는다.
 *  - 원본이 E4:895F(초기화)·89BC(슬롯 1·3)·8BB6(슬롯 13)에 들어가면 초음파가 아닌 RAM 만 원본에서 받아 C 함수를 부른다.
 *  - 구동 인터럽트(XIRQ)와 캡처 인터럽트(ECT 0–7)는 원본이 읽은 TCNT·TCn·선 값을 그대로 C 처리기에 넣는다.
 *  - 슬롯 함수 도중에 들어온 인터럽트는 C 에서 함수 앞이나 뒤로 옮겨 부른다. 순서를 지킨 채 가르는 자리 0–n 가운데 하나가 원본과 같아야 한다.
 *  - 하나(또는 한 묶음)가 끝날 때마다 초음파 RAM 전체, DEM RAM, 출력 레지스터, BGND 수, 주차 판정(E2) 부른 수를 견준다.
 *  - 다른 모듈(아직 옮기지 않은 것)이 초음파 RAM 에 쓴 값은 다음 묶음 앞에서 C 에도 쓰고, 그 주소를 모아 보여 준다.
 */
typedef struct { int ch; uint16_t sp; size_t lo, hi; } uev;
static uev ur_ev[64];
static int ur_n;
static us_regs ur_now;
static uint32_t ur_vec[9];                    /* ch + 1 → 벡터가 가리키는 곳(FF:EAxx, 여기서 앱 처리기로 뛴다) */
static uint8_t ur_shadow[sizeof(us_ram_t)];   /* 마지막으로 견준 때의 원본 초음파 RAM */
static uint16_t ur_ext[0x4000];               /* 다른 모듈이 쓴 주소 */
static uint16_t ur_cut;                       /* 끊긴 선(구동 출력 비트): 쏘는 중의 선 읽기(단계 6) 동안만 DDR 을 내려 모델이 선을 High 로 두게 한다 */
static struct { long mains, events, seqs, inside, nested, split[4], ext; int bgnd, park, far; } us_cnt;

static void ur_orig_ram(us_ram_t *r)
{
#define X(a, n, name) emu_read_block(e, G(0x##a), r->name, n);
	US_RAM_LIST(X)
#undef X
}
static uint16_t ur_addr(size_t off)            /* us_ram_t 안 자리 → 원본 주소 */
{
#define X(a, n, name) if (off >= offsetof(us_ram_t, name) && off < offsetof(us_ram_t, name) + (n)) return (uint16_t)(0x##a + (off - offsetof(us_ram_t, name)));
	US_RAM_LIST(X)
#undef X
	return 0;
}
static void ur_outside(void)
{
	us_ram_t o;
	ur_orig_ram(&o);
	for (size_t i = 0; i < sizeof o; i++) {
		uint8_t v = ((uint8_t *)&o)[i];
		if (v == ur_shadow[i]) continue;
		((uint8_t *)&us_ram)[i] = ur_shadow[i] = v;
		ur_ext[ur_addr(i)]++;
		us_cnt.ext++;
	}
}
static void ur_event(const uev *v, const emu_mem_access *m)
{
	uint32_t lo = v->ch < 0 ? 0x7FC000u : 0x7FC51Du, hi = v->ch < 0 ? 0x7FC51Du : 0x7FCDD0u;   /* 겹쳐도 XIRQ 와 ECT 는 자리가 다르다 */
	uint16_t lines = 0xFFFF, tc = 0, t = (uint16_t)(0x50 + 2 * v->ch);
	for (size_t i = v->lo; i < v->hi; i++) {
		if (m[i].write || m[i].pc < lo || m[i].pc >= hi) continue;
		uint32_t a = m[i].addr;
		if (a == 0x240) lines = (uint16_t)((lines & 0xFF00) | m[i].value);
		if (a == 1) lines = (uint16_t)((lines & 0xFF) | m[i].value << 8);
		if (a == 0x44 && i + 1 < v->hi && m[i + 1].addr == 0x45) ext_stub_tcnt_push((uint16_t)(m[i].value << 8 | m[i + 1].value));
		if (v->ch >= 0 && a == t) tc = (uint16_t)((tc & 0xFF) | m[i].value << 8);
		if (v->ch >= 0 && a == t + 1u) tc = (uint16_t)((tc & 0xFF00) | m[i].value);
	}
	hal_pc_us_lines_set(lines);
	hal_pc_us_log_clear();
	if (v->ch < 0) us_timer_isr(); else us_capture_isr((uint8_t)v->ch, tc);
	ur_c(&ur_now);
}
static void ur_main(void (*fn)(void), const emu_mem_access *m, size_t n)
{
	for (size_t i = 0; i + 1 < n; i++)
		if (!m[i].write && m[i].addr == 0x44 && m[i + 1].addr == 0x45 && m[i].pc < 0x7FC000u) ext_stub_tcnt_push((uint16_t)(m[i].value << 8 | m[i + 1].value));
	hal_pc_us_log_clear();
	fn();
	uint32_t k;
	const hal_pc_us_op *o = hal_pc_us_log(&k);
	for (uint32_t i = 0; i < k; i++) if (o[i].kind == HAL_PC_US_START) {
		if (!ur_now.on) { ur_now.tie = 0; ur_now.sense = emu_port_output(e, 3); }
		ur_now.on = 1; ur_now.drive = 0;
	}
	ur_c(&ur_now);
}
static int ur_regs_diff(const char *ctx)
{
	us_regs o;
	if (!ur_now.on) return 0;                  /* 구동부 초기화(F9:9333) 전의 레지스터는 다른 초기화가 쓴다 */
	ur_load(&o);
	int bad = ((o.drive ^ ur_now.drive) & 0xC0FF) || o.per != ur_now.per || o.sense != ur_now.sense || o.tie != ur_now.tie || (o.tie && memcmp(o.edge, ur_now.edge, 8));
	if (bad && ctx) { ur_now.seq[0] = 0; ur_cmp(ctx, &o, &ur_now); }
	return bad;
}
static int ur_ram_diff(const char *ctx)
{
	us_ram_t o;
	ur_orig_ram(&o);
	if (!memcmp(&o, &us_ram, sizeof o)) return 0;
	int bad = 0;
	for (size_t i = 0; i < sizeof o; i++) {
		uint8_t c = ((uint8_t *)&us_ram)[i], v = ((uint8_t *)&o)[i];
		if (c != v && bad++ < 12 && ctx) printf("  [%s] %04X: C %02X, 원본 %02X\n", ctx, ur_addr(i), c, v);
	}
	return bad;
}
static int ur_count(uint32_t fn, uint32_t fn2)
{
	size_t n;
	const ext_call *x = ext_stub_log(&n);
	int c = 0;
	TEST_ASSERT_FALSE_MESSAGE(ext_stub_log_lost(), "기록이 넘침");      /* 넘치면 뒤의 BGND 를 놓친다 */
	for (size_t i = 0; i < n; i++) c += x[i].fn >= fn && x[i].fn <= fn2;
	return c;
}

/* 한 묶음: 인터럽트 ur_n 개와 슬롯 함수 하나(없을 수 있다) */
static int ur_group(const char *ctx, void (*fn)(void), const us_regs *before, uint32_t bg, int park)
{
	size_t n;
	uint32_t total;
	const emu_mem_access *m = emu_mem_log(e, &n, &total);
	if (total > n) { printf("  [%s] 기록이 넘침\n", ctx); return 1; }
	static uint8_t dem0[DEM_RAM_HI - DEM_RAM_LO], demo[DEM_RAM_HI - DEM_RAM_LO];
	us_ram_t keep = us_ram;
	us_regs now = ur_now;
	uint16_t out = us_out;
	memcpy(dem0, dem_ram, sizeof dem0);
	emu_read_block(e, G(DEM_RAM_LO), demo, sizeof demo);
	size_t bn;
	uint32_t bt;
	emu_bgnd_log(e, &bn, &bt);
	int tries = fn ? ur_n + 1 : 1;
	for (int t = 0; t <= tries; t++) {
		int k = t == tries ? ur_n : t;         /* 마지막은 차이를 보이려고 다시 */
		us_ram = keep; ur_now = now; us_out = out;
		memcpy(dem_ram, dem0, sizeof dem0);
		stubs_reset();
		us_far_n = 0;
		for (int i = 0; i < k; i++) ur_event(&ur_ev[i], m);
		if (fn) ur_main(fn, m, n);
		for (int i = k; i < ur_n; i++) ur_event(&ur_ev[i], m);
		int bg_c = ur_count(EXT_BGND, EXT_BGND), left = ext_stub_tcnt_left();
		int bad = ur_ram_diff(NULL) || ur_regs_diff(NULL) || (fn && memcmp(dem_ram, demo, sizeof demo)) || left || bg_c != (int)(bt - bg);
		if (!bad) {
			us_cnt.split[!fn || !ur_n ? 0 : k == 0 ? 1 : k == ur_n ? 2 : 3]++;
			us_cnt.bgnd += bg_c; us_cnt.park += park;
			us_cnt.far += us_far_n != 0;                  /* 패턴 주소가 아직 0 일 때 0006–000E(레지스터)를 읽지만 쓰지 않는 경우 */
			if (!fn && ur_n == 1) {                       /* 레지스터 쓰기 차례까지 */
				us_regs o = *before, c = now;
				uint16_t ln;
				int nl;
				o.seq[0] = c.seq[0] = 0;
				ur_orig(&o, &ln, &nl);
				strcpy(c.seq, ur_now.seq + strlen(now.seq));
				us_cnt.seqs++;
				if (strcmp(o.seq, c.seq)) { printf("  [%s] 쓰기 차례: 원본 %s, C %s\n", ctx, o.seq, c.seq); return 1; }
			}
			ur_now.seq[0] = 0;
			return 0;
		}
		if (t < tries) continue;
		printf("  [%s] 인터럽트 %d 건과 함께 다름 (목록 밖 %u, TCNT 남음 %d, BGND 원본 %d C %d)\n", ctx, ur_n, us_far_n, left, (int)(bt - bg), bg_c);
		ur_ram_diff(ctx); ur_regs_diff(ctx); if (fn) dem_diff(ctx);
	}
	return 1;
}

static uint32_t us_dem_seen[4];                /* 고장(b2)이 된 적 있는 이벤트 0–7F */
static int ur_case(const char *name, int ticks, void (*input)(int tick), void (*spec)(int tick))
{
	static const struct { uint8_t pg; uint16_t pc; void (*fn)(void); } mf[] = { { 0xE4, 0x895F, us_init }, { 0xE4, 0x89BC, us_main }, { 0xE4, 0x8BB6, us_temp } };
	emu_t *keep = e;
	e = emu_create(pf, df);
	emu_atd_set(e, 0, 0x940); emu_atd_set(e, 2, 0x7D0);
	emu_atd_link(e, 6, 0x258, 0x80, 0x7D0, 0); emu_atd_link(e, 8, 0x258, 0x40, 0x7D0, 0);
	emu_port_input(e, 0x08, 0x08, 0x08);       /* PE3: 스위치 놓음 */
	emu_port_input(e, 0x250, 0x80, 0x80);      /* PM7 */
	snd_in_ok();
	for (int i = 0; i < 9; i++) { uint32_t v = 0x7FC000u + (i ? 0xFFF0u - 2u * i : 0xFFF4u) - 0xC000u; ur_vec[i] = 0x7FC000u + (((uint32_t)emu_read_global(e, v) << 8 | emu_read_global(e, v + 1)) - 0xC000u); }
	nv_run_to(0x7E4F0F);                       /* 앱 초기화 F9:8F0F 앞까지: 시작 코드의 RAM 시험이 끝난 뒤 */
	hal_pc_reset();
	cold_boot();
	stubs_reset();
	memset(&us_cnt, 0, sizeof us_cnt); memset(ur_ext, 0, sizeof ur_ext); memset(us_dem_seen, 0, sizeof us_dem_seen);
	memset(&ur_now, 0, sizeof ur_now);
	us_out = 0; ur_cut = 0;
	int bad = 0, tick = -1, open[4], depth = 0, park = 0, started = 0;
	void (*fn)(void) = NULL;
	bool in = false;
	uint16_t fsp = 0;
	us_regs before;
	uint32_t bg = 0;
	char ctx[80] = "";
	while (!bad && tick < ticks) {
		emu_regs r;
		if (emu_step(e) == EMU_HALT) { printf("  멈춤 %s\n", emu_halt_reason(e)); bad++; break; }
		emu_get_regs(e, &r);
		int t = ew(0x1320), ev = -2;
		if (!in && t != tick && t < 0x8000) {
			tick = t;
			input(tick);
			for (int v = 0; v < 0x80; v++) if (eb((uint16_t)(0x2261 + 3 * v)) & 4) us_dem_seen[v >> 5] |= 1u << (v & 31);
		}
		if (r.pc >= 0xC000) { for (int i = 0; i < 9; i++) if (r.pc - 0xC000u + 0x7FC000u == ur_vec[i]) ev = i - 1; }
		else if (started || r.pc == 0x895F)
			for (int i = 0; i < 3; i++) if (!fn && r.pc == mf[i].pc && r.ppage == mf[i].pg) { fn = mf[i].fn; fsp = r.sp; if (spec) spec(tick); }
		if (r.ppage == 0xE2 && in && (r.pc == 0x8E99 || r.pc == 0x8EB8 || r.pc == 0x8ED7 || r.pc == 0x8EF6)) park++;
		bool begin = !in && (fn || (ev >= -1 && started));
		if (begin) {
			in = true; ur_n = 0; park = 0;
			size_t bn;
			emu_bgnd_log(e, &bn, &bg);
			if (!started) { ur_orig_ram((us_ram_t *)ur_shadow); int d = ur_ram_diff("켠 직후"); bad += d != 0; started = 1; }
			ur_outside();
			if (fn) { us_ram_t u = us_ram; c_from_emu(); us_ram = u; }
			ur_load(&before);
			emu_mem_trace_range(e, true, 0, 0x31F);
			snprintf(ctx, sizeof ctx, "%s 틱 %d %s", name, tick, !fn ? (ev < 0 ? "XIRQ" : "ECT") : fn == us_main ? "89BC" : fn == us_temp ? "8BB6" : "895F");
		}
		if (!in) continue;
		if (ev >= -1) {
			size_t n;
			if (ev < 0 && ur_cut && eb(0x1030) == 6) { emu_write_global(e, 2, (uint8_t)~ur_cut); emu_write_global(e, 0x24A, (uint8_t)(emu_read_global(e, 0x24A) & ~(ur_cut >> 8))); }
			emu_mem_log(e, &n, NULL);
			if (ur_n >= 64) { printf("  [%s] 인터럽트가 너무 많음\n", ctx); bad++; break; }
			if (depth) us_cnt.nested++;
			ur_ev[ur_n] = (uev){ ev, r.sp, n, 0 };
			open[depth++] = ur_n++;
			us_cnt.events++;
			if (fn) us_cnt.inside++;
		} else {
			while (depth && r.sp >= ur_ev[open[depth - 1]].sp + 9) {
				size_t n;
				emu_mem_log(e, &n, NULL);
				ur_ev[open[--depth]].hi = n;
			}
		}
		if (ur_cut && !depth) { emu_write_global(e, 2, 0xFF); emu_write_global(e, 0x24A, (uint8_t)(emu_read_global(e, 0x24A) | 0xC0)); }
		if (depth || (fn && r.sp != (uint16_t)(fsp + 3))) continue;
		bad += ur_group(ctx, fn, &before, bg, park);
		emu_mem_trace(e, false);
		us_cnt.mains += fn != NULL;
		ur_orig_ram((us_ram_t *)ur_shadow);
		in = false; fn = NULL;
	}
	emu_us_stats st;
	emu_us_get_stats(e, &st);
	printf("%s: %d 틱, 슬롯 함수 %ld 번, 인터럽트 %ld 건(함수 도중 %ld, 겹침 %ld, 쓰기 차례 견줌 %ld), 묶음 자리: 앞 %ld 뒤 %ld 사이 %ld\n", name, tick,
	       us_cnt.mains, us_cnt.events, us_cnt.inside, us_cnt.nested, us_cnt.seqs, us_cnt.split[2], us_cnt.split[1], us_cnt.split[3]);
	printf("  측정 %u 채널(진단 %u, 측면 %u), 캡처 %u, BGND %d, 주차 판정 %d, 목록 밖을 읽은 묶음 %d. 다른 모듈이 쓴 값 %ld 건:", (unsigned)st.arms, (unsigned)st.diag_arms, (unsigned)st.side_arms, (unsigned)st.captures, us_cnt.bgnd, us_cnt.park, us_cnt.far, us_cnt.ext);
	for (int a = 0; a < 0x4000; a++) if (ur_ext[a]) printf(" %04X", a);
	printf("\n  고장이 된 적 있는 센서 이벤트:");
	int nev = 0;
	for (int v = 0; v < 0x30; v++) if (us_dem_seen[v >> 5] >> (v & 31) & 1) { printf(" %02X", v); nev++; }
	printf("\n");
	emu_destroy(e);
	e = keep;
	hal_pc_reset();
	ext_stub_reset();
	TEST_ASSERT_EQUAL_INT_MESSAGE(0, bad, name);
	return nev;
}

/* ---- 입력 */
static void ue(int ch, int kind, int n, const uint16_t (*p)[2])
{
	emu_us_echo x = { 0 };
	for (int i = 0; i < n && i < EMU_US_PULSES; i++) { x.p[i].start_us = p[i][0]; x.p[i].width_us = p[i][1]; x.count++; }
	(kind == 0 ? emu_us_set_echo : kind == 1 ? emu_us_set_echo_diag : emu_us_set_echo_side)(e, (uint8_t)ch, n ? &x : NULL);
}
/* 울림 700 µs 와 거리(cm) 목록 */
static void ue_dist(int ch, int kind, int n, const int *cm)
{
	uint16_t p[EMU_US_PULSES][2] = { { 0, 700 } };
	int k = 1;
	unsigned end = 760;
	for (int i = 0; i < n && k < EMU_US_PULSES; i++) {
		unsigned s = (unsigned)cm[i] * 583u / 10u, w = 250 + (unsigned)(rnd() % 250);
		if (cm[i] < 0 || s < end || s > 60000) continue;
		p[k][0] = (uint16_t)s; p[k][1] = (uint16_t)w; end = s + w + 60; k++;
	}
	ue(ch, kind, k, p);
}
static const uint16_t ue_good[2][2] = { { 1200, 700 }, { 2500, 300 } };     /* 진단 응답 정상 */
static bool u_can_c;                          /* C 의 HAL 에 넣는다 (C 가 자기 시계로 도는 시험) */
static void u_can(uint32_t id, uint8_t n, const uint8_t *d)
{
	if (u_can_c) { hal_can_frame h = { .id = id, .dlc = n }; memcpy(h.data, d, n); hal_pc_can_inject(&h); return; }
	emu_can_frame f = { .id = id, .dlc = n };
	memcpy(f.data, d, n);
	emu_can_push(e, &f);
}
static int uv_kmh, uv_gear, uv_temp = 120;
static void u_bus(int t)                       /* 차속·기어·온도와 끊기면 고장이 되는 프레임 */
{
	if (t % 4 == 0) { unsigned v = (unsigned)uv_kmh * 8u; uint8_t d[8] = { (uint8_t)v, (uint8_t)((v >> 8 & 0xF) | (v & 0xF) << 4), (uint8_t)(v >> 4) }; u_can(0x1F1, 8, d); }
	if (t % 20 == 1) { uint8_t d[2] = { 0, (uint8_t)uv_gear }; u_can(0x43F, 2, d); }
	if (t % 20 == 3) { uint8_t d[8] = { 0x10, 0x20, 0, (uint8_t)uv_temp }; for (int i = 0; i < 7; i++) d[7] ^= d[i]; u_can(0x350, 8, d); }
	if (t % 20 == 5) { uint8_t d[4] = { 0 }; u_can(0x4F1, 4, d); }
	if (t % 20 == 7) { uint8_t d[1] = { (uint8_t)(uv_kmh ? 8 : 4) }; u_can(0x47F, 1, d); }
	if (t % 20 == 9) { uint8_t d[6] = { 0, (uint8_t)(uv_gear == 7 ? 8 : 0) }; u_can(0x690, 6, d); }
}
static void u_good(void) { for (int c = 0; c < 8; c++) { ue(c, 1, 2, ue_good); ue_dist(c, 0, 0, NULL); ue_dist(c, 2, 0, NULL); } }

/* 1. 가까움·멀리·범위 밖, 에코 0–3개, 센서마다 다름. 40틱마다 바뀐다 */
static void in_mix(int t)
{
	if (t == 0) { uv_kmh = 0; uv_gear = 7; uv_temp = 120; u_good(); }
	u_bus(t);
	if (t % 40) return;
	int mode = t / 40 % 6;
	for (int c = 0; c < 8; c++) {
		int d[3], n = mode == 5 ? 0 : (int)(rnd() % 4);
		for (int i = 0; i < 3; i++) d[i] = mode == 0 ? 15 + (int)(rnd() % 40) : mode == 1 ? 100 + (int)(rnd() % 150) : mode == 2 ? 380 + (int)(rnd() % 300) : 12 + (int)(rnd() % 400);
		for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) if (d[j] > d[j + 1]) { int x = d[j]; d[j] = d[j + 1]; d[j + 1] = x; }
		if (mode == 3) { d[0] = 60 + c; n = 1; }                       /* 나란한 벽 */
		ue_dist(c, 0, n, d);
		ue_dist(c, 2, n, d);
	}
}
/* 2. 다가왔다 멀어지는 물체, 차속·기어·온도 */
static void in_move(int t)
{
	if (t == 0) { u_good(); uv_temp = 120; }
	uv_kmh = t < 500 ? 0 : t < 900 ? (t - 500) / 20 : t < 1500 ? 20 - (t - 900) / 30 : t < 1900 ? 3 : (t - 1900) / 10;
	uv_gear = t < 200 ? 0 : t < 1000 ? 5 : t < 1800 ? 7 : t < 2100 ? 6 : 5;
	if (t % 300 == 0) uv_temp = 20 + (int)(rnd() % 200);
	u_bus(t);
	if (t % 6) return;
	for (int c = 0; c < 8; c++) {
		int p = (t + c * 37) % 800, d[2] = { (p < 400 ? 420 - p : p - 380) + (int)(rnd() % 3), 0 };
		d[1] = d[0] * 2;
		ue_dist(c, 0, t % 900 < 60 ? 0 : 1 + c % 2, d);
		ue_dist(c, 2, 1, d);
	}
}
/* 3. 고장마다 센서를 바꿔 가며, 그 뒤 정상으로 */
static void in_fault(int t)
{
	if (t == 0) { u_good(); uv_kmh = 0; uv_gear = 7; uv_temp = 120; }
	u_bus(t);
	if (t < 400) return;
	int ph = (t - 400) / 450 % 8, at = (t - 400) % 450;
	if (at == 0 || at == 330) { u_good(); ur_cut = 0; emu_port_input(e, 0x240, 0x3F, 0x3F); }
	if (at >= 330) return;
	switch (ph) {
	case 0: if (at == 0) for (int c = 0; c < 8; c += 2) { ue(c, 0, 0, NULL); ue(c, 1, 0, NULL); ue(c, 2, 0, NULL); } break;                       /* 응답 없음 */
	case 1: if (at == 0) ur_cut = 0x40A5; break;          /* 선 끊김: 구동해도 선이 High */
	case 2: emu_port_input(e, 0x240, 0x15, 0); break;                                                                                             /* 선이 늘 Low */
	case 3: if (at == 0) for (int c = 0; c < 8; c++) { const uint16_t p[1][2] = { { 0, (uint16_t)(c & 1 ? 180 : 60000) } }; ue(c, 0, 1, p); ue(c, 2, 1, p); } break;   /* 짧은 펄스·늘 에코 */
	case 4: for (int c = 0; c < 8; c++) if (at % 5 == 0) { uint16_t p[4][2]; unsigned s = 0; for (int i = 0; i < 4; i++) { s += rnd() % 6000; p[i][0] = (uint16_t)s; p[i][1] = (uint16_t)(30 + rnd() % 900); s += p[i][1] + 40u; } ue(c, rnd() % 3, 4, p); } break;   /* 잡음 */
	case 5: if (at == 0) for (int c = 0; c < 8; c++) { const uint16_t p[2][2] = { { (uint16_t)(1200 + 300 * (c & 3)), (uint16_t)(400 + 200 * (c >> 2)) }, { 3900, 500 } }; ue(c, 1, 2, p); } break;   /* 응답 모양이 다름 */
	case 6: if (at % 60 == 0) { u_good(); for (int c = 0; c < 8; c++) if (rnd() % 2) { ue(c, 0, 0, NULL); ue(c, 1, rnd() % 2 ? 2 : 0, ue_good); } } break;
	default: if (at == 0) for (int c = 0; c < 8; c++) { ue(c, 0, 0, NULL); ue(c, 1, 0, NULL); ue(c, 2, 0, NULL); } break;
	}
}
/* 5. 주차 탐색: tools/emu/run_parking.py 와 같은 입력. 저장된 DTC 를 지우고 기어 D 에서 PM7 을 짧게 누른 뒤 벽 – 빈 곳 – 벽 옆을 지나간다 */
static void in_park(int t)
{
	static unsigned seq, pulse;
	static double x, acc;
	if (t == 0) { u_good(); seq = pulse = 0; x = acc = 0; uv_gear = 0; uv_temp = 120; }
	if (t == 600) uv_gear = 5;
	double v = t < 700 ? 0 : t < 800 ? (t - 700) / 36.0 : 100 / 36.0;            /* m/s */
	uv_kmh = (int)(v * 3.6 + 0.5);
	x += v * 0.005; acc += v * 0.005 / 0.02081;
	while (acc >= 1) { acc -= 1; pulse = (pulse + 1) % 0xFF; }
	emu_port_input(e, 0x250, 0x80, t >= 620 && t < 640 ? 0 : 0x80);
	int d[1] = { 80 }, n = x > 0 && (x < 5 || (x >= 12 && x < 17));
	ue_dist(7, 2, n, d);
	ue_dist(6, 2, n && x < 5, d);
	if (t < 50) return;
	u_bus(t);
	uint8_t a[8] = { 3, 0, 8, 0, 0, (uint8_t)++seq, 0x5A }, b[8] = { (uint8_t)pulse, (uint8_t)pulse, (uint8_t)pulse, (uint8_t)pulse, 0x50, (uint8_t)t };
	for (int i = 0; i < 7; i++) { a[7] = (uint8_t)(a[7] + a[i]); b[7] = (uint8_t)(b[7] + b[i]); }
	u_can(0x392, 8, a); u_can(0x4B1, 8, b);
	{ uint8_t c[8] = { 0, 0, 0xFF, 3, 0, 0, 0xFF, 0x0F }; u_can(0x220, 8, c); }
	{ uint8_t c[8] = { 0, 0, 0, 0, 0, 0, 0x30 }; u_can(0x153, 8, c); }
	if (t % 10 == 0) { uint8_t c[8] = { (uint8_t)t }; u_can(0x580, 1, c + 1); u_can(0x428, 8, c); }
	if (t == 200) { uint8_t c[8] = { 3, 0x14, 0xFF, 0 }; u_can(0x7B1, 8, c); }
}
/* 4. 사양 값·전압·전원을 바꿔 가며 짧게 여러 번 */
static uint32_t us_seed;
static void in_spec(int t)
{
	in_mix(t);
	uv_kmh = t < 500 ? 0 : t / 40;
	if (t == 560) emu_atd_set(e, 2, 0x300);
	if (t == 620) emu_atd_set(e, 2, 0xFFF);
	if (t == 680) emu_atd_set(e, 2, 0x7D0);
	if (t == 760) emu_atd_set(e, 0, 0);
	if (t == 800) emu_atd_set(e, 0, 0x940);
	if (t == 700) uv_gear = 5;
}
static void sp_poke(int t)                     /* 사양 줄이 자리 잡기 전까지 값을 바꿔 둔다 */
{
	if (t > 450) return;
	uint32_t was = rng;
	rng = us_seed;
	ew8(0x1372, (uint8_t)(rnd() % 3 == 0)); ew8(0x1373, (uint8_t)(rnd() % 2)); ew8(0x134A, (uint8_t)(rnd() % 4 == 0));
	for (int i = 0; i < 60; i++) ew8((uint16_t)(NV_IMG_LO + 0x234 + rnd() % (0x2E4 - 0x234)), (uint8_t)(rnd() % 5 ? 20 + rnd() % 100 : 0));
	for (uint16_t a = 0x20B; a <= 0x212; a++) if (rnd() % 2) ew8((uint16_t)(NV_IMG_LO + a), (uint8_t)(rnd() % 60 - 20));
	rng = was;
}
static void test_us_run_mix(void) { TEST_ASSERT_EQUAL_INT(0, ur_case("여러 거리", 1500, in_mix, NULL)); TEST_ASSERT_TRUE(us_cnt.mains > 700 && us_cnt.events > 5000); }
static void test_us_run_move(void) { ur_case("움직임", 2400, in_move, NULL); TEST_ASSERT_TRUE(us_cnt.mains > 1100); }
static void test_us_run_park(void) { TEST_ASSERT_EQUAL_INT(0, ur_case("주차 탐색", 2400, in_park, NULL)); TEST_ASSERT_TRUE(us_cnt.park > 60); }
static void test_us_run_fault(void) { TEST_ASSERT_TRUE(ur_case("고장과 복구", 4200, in_fault, NULL) >= 20); }
static void test_us_run_spec(void) { for (int k = 0; k < 5; k++) { char m[24]; snprintf(m, sizeof m, "사양 %d", k); us_seed = 0x1234u + 777u * (uint32_t)k; ur_case(m, 900, in_spec, sp_poke); } }

/* C 전체(슬롯·초기화·HAL 콜백)가 자기 시계로 돈다. 가만히 있는 물체에서 원본과 같은 센서 거리·구역 거리에 이르는지 본다.
 * 다른 모듈이 정해 주는 것(전압 상태 34FA, 켜기 요청 15B8 15C3 등)은 원본의 마지막 값을 넣어 준다. */
static emu_us_echo so_echo[8][3];
static uint64_t so_us;
static void so_to(uint64_t t) { if (t > so_us) { hal_pc_advance_us((uint32_t)(t - so_us)); so_us = t; } }
static struct { uint64_t fire, t0, edge[8]; int next[8], shots, caps, ph, ref; uint8_t mode[8], on, kind; uint16_t drive; } so;
/* 표시등 전류: 켜면 정상 값, 끄면 0 (에뮬레이터의 emu_atd_link 와 같다) */
static void so_lamps(void)
{
	hal_pc_ain_set(HAL_AIN_PAS_LED, hal_pc_dout_get(HAL_OUT_PAS_LED) ? 0x7D : 0);
	hal_pc_ain_set(HAL_AIN_SPAS_LED, hal_pc_dout_get(HAL_OUT_SPAS_LED) ? 0x7D : 0);
}
/* 아직 대역인 모듈의 BGND 는 빼고, C 에서 난 BGND 를 주소마다 센다 */
static int so_bgnd(const char *who)
{
	static int shown;
	size_t n;
	const ext_call *x = ext_stub_log(&n);
	int c = 0;
	for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND && c++ < 6 && shown++ < 20) printf("  %s: BGND %06X\n", who, (unsigned)x[i].a);
	return c;
}
static int so_fires, so_isr;
static void (*so_echo_swap)(void);             /* 타이머 인터럽트 앞에서: 앞 측정이 끝난 때라 여기서 에코를 바꾸면 재는 도중에 바뀌지 않는다 */
static uint64_t (*so_fire_fix)(uint64_t);      /* 타이머가 울릴 때를 바꾼다 (sm_run.inc: 원본의 같은 차례에 맞춘다) */
static int (*so_phase)(int);                   /* 기준 TCNT 를 읽은 때부터 캡처를 켤 때까지 (사이클, 0 = 모름). 원본의 같은 차례에서 가져온다 */
static void (*so_t0)(int);                     /* 그 인터럽트가 읽을 TCNT 를 원본의 값으로 */
static void so_ops(void)
{
	uint32_t n;
	const hal_pc_us_op *o = hal_pc_us_log(&n);
	for (uint32_t i = 0; i < n; i++) switch (o[i].kind) {
	case HAL_PC_US_SENSE: break;
	case HAL_PC_US_START: if (!o[i].b) break;
		/* fall through */
	case HAL_PC_US_PERIOD: so.fire = so_us + o[i].a * 4u; if (so_fire_fix) so.fire = so_fire_fix(so.fire); break;
	case HAL_PC_US_DRIVE: so.drive = o[i].a; break;
	case HAL_PC_US_EDGE: so.mode[o[i].a & 7] = (uint8_t)o[i].b; break;
	case HAL_PC_US_CAPTURE:
		so.on = (uint8_t)o[i].a;
		if (!so.on) { memset(so.edge, 0, sizeof so.edge); break; }
		so.shots++;
		so.t0 = so_us + 1u;
		so.ph = so_phase && so_isr ? so_phase(so_fires - 1) : 0; so.ref = uw(T_T0);
		so.kind = ub(T_PAT) >= 5 ? 1 : ub(T_PAT) == 4 ? 2 : 0;
		for (int c = 0; c < 8; c++) { so.mode[c] = HAL_US_EDGE_FALL; so.next[c] = 0; so.edge[c] = so_echo[c][so.kind].count ? so.t0 + so_echo[c][so.kind].p[0].start_us : 0; }
		break;
	}
	/* 센서마다 구동 출력이 켜져 있으면 그 선이 Low (emu periph/us.c 와 같은 대응) */
	uint16_t d = so.drive, low = (uint16_t)((d & 0x3F) | (d & 0x40 ? 0x2000 : 0) | (d & 0x80 ? 0x4000 : 0) | (d & 0x4000 ? 0x1000 : 0) | (d & 0x8000));
	for (int c = 0; c < 8; c++) if (so.next[c] & 1) low |= (uint16_t)(1u << c);
	hal_pc_us_lines_set((uint16_t)~low);
	hal_pc_us_log_clear();
}
static void so_until(uint64_t end)             /* 타이머와 에지를 시각 순서로 */
{
	for (;;) {
		uint64_t t = so.fire ? so.fire : ~0ull;
		int who = -1;
		for (int c = 0; c < 8; c++) if (so.edge[c] && so.edge[c] <= t) { t = so.edge[c]; who = c; }
		if (t > end) break;
		so_to(t);
		if (who < 0) { so.fire = 0; if (so_echo_swap) so_echo_swap(); so_fires++; so_isr = 1; if (so_t0) so_t0(so_fires - 1); hal_pc_us_timer(); ext_stub_tcnt_clear(); so_ops(); so_isr = 0; continue; }
		const emu_us_echo *x = &so_echo[who][so.kind];
		int k = so.next[who]++;
		so.edge[who] = k + 1 >= 2 * x->count ? 0 : so.t0 + x->p[(k + 1) / 2].start_us + ((k + 1) & 1 ? x->p[(k + 1) / 2].width_us : 0);      /* 재는 동안 에코를 바꾸면 에뮬레이터처럼 다음 에지부터 새 값 */
		so_ops();
		if (so.on && (so.mode[who] == HAL_US_EDGE_BOTH || (so.mode[who] == HAL_US_EDGE_FALL && !(k & 1)))) { so.caps++; hal_pc_us_edge((uint8_t)who, so.ph ? (uint16_t)(so.ref + (so.ph + (uint64_t)(so_us - so.t0) * 48u) / 96u) : (uint16_t)(so_us / 2)); so_ops(); }
	}
	so_to(end);
}
/* ---- 원본의 실제 시각을 C 혼자 도는 쪽에 넣기
 * C 는 슬롯의 일이 그 자리에서 끝나지만 원본은 CPU 시간이 든다. 그래서 두 가지가 어긋난다: 한 틱 안에서 NV·초음파 슬롯이 도는 때, 그리고 켤 때
 * 시작해 스스로 이어 도는 초음파 타이머(원본 PWM 3 = XIRQ)의 위상. 원본이 도는 동안 그 시각을 적어 두고 C 의 같은 차례에 맞춘다.
 * 인터럽트 안에서 정한 다음 시각은 0.5 ms 안(슬롯에서 다시 건 것은 한 틱 남짓 안)이어야 하고 벗어나면 rt_slip 으로 센다: 단계 사이의 간격은 C 가 낸 값이다 */
#define RT_CYC 96u                            /* TCNT 한 칸의 사이클 */
#define RT_XN 60000
static uint16_t rt_nv[RT_TK], rt_isr[RT_TK];   /* 틱의 예정 시각에서 NV 일(F6:BDC9)이 시작될 때까지, 그 일에 끼어든 인터럽트의 시간 (TCNT) */
static uint16_t rt_us[RT_TK];                  /* 예정 시각에서 초음파 슬롯(E4:89BC)이 끝날 때까지: 쏠 것을 거는 때는 끝쪽이다. 인터럽트가 끝낸 것을 보기만 하는 상태(1836 = 2)는 보는 때까지 */
static uint16_t rt_hd[RT_TK];                  /* 예정 시각에서 그 틱의 머리(F9:8FC4)까지: 입력이 바뀌는 때 */
static uint16_t rt_t0[RT_XN];                  /* 그때의 기준 TCNT. C 의 TCNT 는 켤 때부터 몇 칸 어긋나 있어, 위 바이트만 남기는 곳(에코를 받은 위치)이 256칸 경계에서 갈린다 */
static int rt_ph[RT_XN];                       /* 타이머 인터럽트마다: 기준 TCNT(T_T0)에서 캡처를 켤 때까지 사이클. 원본은 두 일 사이가 매번 조금 달라 거리의 끝자리가 흔들린다 */
static uint64_t rt_x[RT_XN], rt_cyc0;          /* 타이머 인터럽트의 사이클, 틱 0 의 예정 시각 */
static int rt_xn, rt_slip;
static uint64_t rt_end;                        /* 이 시각(us)까지만 센다. 0 = 끝까지 */
static uint8_t rt_vec[0x4000];                 /* 1 인터럽트 처리기의 처음, 2 그 가운데 XIRQ */
static struct { int nv, isr, nt, us, ut; uint16_t nsp, isp, usp, udue; uint32_t uret; uint64_t i0, icyc; } rt;
static uint16_t rt_due(emu_t *em) { return (uint16_t)((uint16_t)(emu_read_global(em, 0x44) << 8 | emu_read_global(em, 0x45)) - (uint16_t)(ew(0x3557) - 2500u)); }
static struct { uint64_t chk; uint32_t pc; int hi, fixed; uint16_t d; } tr_;
static void rt_reset(void)
{
	memset(&rt, 0, sizeof rt); memset(rt_nv, 0, sizeof rt_nv); memset(rt_isr, 0, sizeof rt_isr); memset(rt_us, 0, sizeof rt_us); memset(rt_hd, 0, sizeof rt_hd); memset(rt_vec, 0, sizeof rt_vec);
	rt_xn = 0; rt_cyc0 = 0;
	memset(&tr_, 0, sizeof tr_); tr_.hi = -1;
	for (uint32_t v = 0x7FFF10; v < 0x7FFFFA; v += 2) {
		uint32_t a = (uint32_t)emu_read_global(e, v) << 8 | emu_read_global(e, v + 1);
		if (a >= 0xC000 && a < 0xFFFF && rt_vec[a - 0xC000] != 2) rt_vec[a - 0xC000] = v == 0x7FFFF4 ? 2 : 1;
	}
}
/* 에뮬레이터는 16비트 읽기를 두 바이트로 나누어 한다(cpu.c rd16). 그 사이에 TCNT 의 아래 바이트가 FF → 00 이 되면 256 작은 값이 읽힌다. 실제 칩은 TCNT 를
 * 한 번에 읽으므로(버스 16비트) 그런 일이 없다. 원본의 스케줄러가 이 값에 걸리면 틱 26개를 몰아서 돌고 초음파는 거리가 9 cm 틀린다.
 * 넘어가는 순간에 TCNT 를 읽은 명령이면 읽은 값을 바로잡는다. 에뮬레이터는 고치지 않는다 */
static void rt_untear(emu_t *em, uint32_t pc)
{
	uint64_t c = emu_cycles(em);
	if (c < tr_.chk) return;
	int hi = emu_read_global(em, 0x44), lo = emu_read_global(em, 0x45);
	if (tr_.hi >= 0 && hi != tr_.hi) {
		uint8_t op = emu_read_global(em, tr_.pc), a = emu_read_global(em, tr_.pc + 1), b = emu_read_global(em, tr_.pc + 2);
		int ext = op == 0xFC || op == 0xB3, dir = op == 0xDC || op == 0x93;      /* LDD, SUBD */
		if ((dir && a == 0x44) || (ext && a == 0 && b == 0x44)) {
			emu_regs r;
			emu_get_regs(em, &r);
			uint16_t d = (uint16_t)(r.a << 8 | r.b), bad = (uint16_t)(tr_.hi << 8);
			int is = op == 0xDC || op == 0xFC ? d == bad : 0;
			if (op == 0x93 || op == 0xB3) is = (uint16_t)(tr_.d - d) == bad;
			if (is) {
				d = (uint16_t)(op == 0xDC || op == 0xFC ? d + 0x100 : d - 0x100);
				r.a = (uint8_t)(d >> 8); r.b = (uint8_t)d;
				emu_set_regs(em, &r);
				tr_.fixed++;
			}
		} else if (((op == 0xDE || op == 0xDD || op == 0xD3 || op == 0x9C) && a == 0x44) || (op == 0x18 && emu_read_global(em, tr_.pc + 1) == 4 && b == 0 && emu_read_global(em, tr_.pc + 3) == 0x44))
			printf("  TCNT 를 읽는 다른 명령이 넘어가는 순간에 걸림: %06X\n", (unsigned)tr_.pc);
		tr_.hi = -1;
	}
	if (lo == 0xFF) {
		emu_regs r;
		emu_get_regs(em, &r);
		tr_.hi = hi; tr_.pc = pc; tr_.d = (uint16_t)(r.a << 8 | r.b);
	} else { tr_.hi = -1; tr_.chk = c + (uint64_t)(254 - lo) * RT_CYC; }
}
static void rt_trace(void *u, emu_t *em, uint32_t pc)
{
	(void)u;
	rt_untear(em, pc);
	int v = pc >= 0x7FC000 && pc < 0x800000 ? rt_vec[pc - 0x7FC000] : 0;
	if (v == 2 && so_echo_swap) so_echo_swap();
	if (v == 2 && rt_xn < RT_XN) {
		uint64_t t0 = 0;
		for (int c = 0; c < 8; c++) if (em->us.t0[c] > t0) t0 = em->us.t0[c];
		if (rt_xn) rt_t0[rt_xn - 1] = ew(T_T0);
		if (rt_xn) rt_ph[rt_xn - 1] = t0 > rt_x[rt_xn - 1] ? (int)((uint16_t)(ect_tcnt_at(em, t0) - ew(T_T0)) * RT_CYC + (unsigned)((t0 - em->ect.base_cycle) % RT_CYC)) : 0;
		rt_x[rt_xn++] = emu_cycles(em);
	}
	if (!rt.nv && !(rt.us && (pc == rt.uret || pc == 0x794000)) && pc != 0x7909BC && pc != 0x7DBDC9 && pc != 0x7E4FC4) return;
	emu_regs r;
	emu_get_regs(em, &r);
	int t = ew(0x1320);
	if (rt.nv) {
		if (rt.isr && r.sp > rt.isp) { rt.isr = 0; rt.icyc += emu_cycles(em) - rt.i0; }
		if (!rt.isr && r.sp > rt.nsp) { rt.nv = 0; if (rt.nt < RT_TK) rt_isr[rt.nt] = (uint16_t)(rt.icyc / RT_CYC); }
		else if (!rt.isr && v) { rt.isr = 1; rt.isp = r.sp; rt.i0 = emu_cycles(em); }
	}
	if (rt.us && ((pc == 0x794000 && eb(0x1836) == 2) || (pc == rt.uret && r.sp == (uint16_t)(rt.usp + 3)))) {      /* E5:8000 이 명령이 끝났나(359A)만 보는 상태 2 는 보는 때 */
		rt.us = 0;
		if (rt.ut < RT_TK) rt_us[rt.ut] = (uint16_t)((uint16_t)(emu_read_global(em, 0x44) << 8 | emu_read_global(em, 0x45)) - rt.udue);
	}
	if (pc == 0x7909BC) { rt.us = 1; rt.usp = r.sp; rt.uret = 0x400000u | (uint32_t)eb(r.sp) << 14 | (ew((uint16_t)(r.sp + 1)) & 0x3FFFu); rt.ut = t; rt.udue = (uint16_t)(ew(0x3557) - 2500u); }
	if (pc == 0x7DBDC9) { if (t < RT_TK) rt_nv[t] = rt_due(em); rt.nv = 1; rt.nsp = r.sp; rt.nt = t; rt.isr = 0; rt.icyc = 0; }
	if (pc == 0x7E4FC4 && t < RT_TK) rt_hd[t] = rt_due(em);
	if (pc == 0x7E4FC4 && t == 1) rt_cyc0 = emu_cycles(em) - ((uint64_t)rt_due(em) + 2500u) * RT_CYC;
}
static uint64_t rt_fire(uint64_t f)
{
	int n = so_fires;
	if (n >= rt_xn || rt_x[n] < rt_cyc0) return f;
	uint64_t o = (rt_x[n] - rt_cyc0) / (RT_CYC / 2) + 2u;      /* C 의 틱 경계는 2 µs 뒤다 */
	int64_t d = (int64_t)(o - f);
	if (n && (so_isr ? d > 500 || d < -500 : d > 6000 || d < -6000)) { if (rt_end && f > rt_end) return f; if (rt_slip++ < 3) printf("  초음파 타이머 %d 번째: 원본 %llu us, C %llu us\n", n, (unsigned long long)o, (unsigned long long)f); return f; }
	return o > so_us ? o : so_us + 1;
}
static int rt_phase(int n) { return n >= 0 && n < rt_xn && !(rt_end && so_us > rt_end) ? rt_ph[n] : 0; }      /* rt_end 뒤는 차례가 원본과 맞지 않는다 */
static void rt_start(int n) { if (rt_phase(n)) ext_stub_tcnt_push(rt_t0[n]); }
static void rt_begin(void) { rt_end = 0; rt_slip = so_fires = so_isr = 0; so_fire_fix = rt_fire; so_phase = rt_phase; so_t0 = rt_start; }
/* 틱 t 의 슬롯을 돌리기 직전까지 시계를 옮긴다 (틱의 경계는 0 µs 가 아니라 2 µs 뒤다). 프레임은 이 앞에 넣는다 */
static void rt_tick(int t) { so_until((uint64_t)t * 5000u + (t < RT_TK && rt_us[t] > 2 && rt_us[t] < 2500 ? rt_us[t] * 2u : 4u)); }
static int so_far;
static void in_still(int t)
{
	if (t == 0) {
		uv_kmh = 0; uv_gear = 7; uv_temp = 120;
		for (int c = 0; c < 8; c++) for (int k = 0; k < 3; k++) {
			emu_us_echo x = { 0 };
			if (k == 1) { x.count = 2; x.p[0].start_us = 1200; x.p[0].width_us = 700; x.p[1].start_us = 2500; x.p[1].width_us = 300; }
			else { x.count = 2; x.p[0].width_us = 700; x.p[1].start_us = (uint16_t)(so_far + 400 * c); x.p[1].width_us = 320; }
			so_echo[c][k] = x;
			(k == 0 ? emu_us_set_echo : k == 1 ? emu_us_set_echo_diag : emu_us_set_echo_side)(e, (uint8_t)c, &x);
		}
	}
	u_bus(t);
}
static us_ram_t so_orig;
static void so_take(int tick) { (void)tick; ur_orig_ram(&so_orig); }
static uint8_t so_ob(uint16_t a) { us_ram_t k = us_ram; us_ram = so_orig; uint8_t v = ub(a); us_ram = k; return v; }
static void test_us_run_own(void)
{
	int bad = 0;
	for (int r = 0; r < 3; r++) {
		so_far = r == 0 ? 2600 : r == 1 ? 6000 : 13000;
		ur_case("가만히 있는 물체", 900, in_still, so_take);
		sched_table = sched_slots;
		hal_pc_reset();
		memcpy(hal_pc_nv_image(), df, HAL_NV_SIZE);
		ext_stub_reset();
		cold_boot();
		rom_hook();
		memset(&so, 0, sizeof so);
		so_us = 0;
		us_out = 0;
		spas_start();
		so_ops();
		static const uint16_t ext[] = { 0x15AB, 0x15AC, 0x15AD, 0x15B2, 0x15B3, 0x15B4, 0x15B5, 0x15B8, 0x15C3 };
		for (int ms = 0; ms < 4500; ms++) {
			psb(V_VOLT, 2);
			u_can_c = true;
			if (ms % 5 == 0) u_bus(ms / 5);
			u_can_c = false;
			for (unsigned i = 0; i < sizeof ext / sizeof ext[0]; i++) sb(ext[i], so_ob(ext[i]));
			so_lamps();
			spas_tick(hal_tick_ms());
			so_ops();
			so_until((uint64_t)(ms + 1) * 1000u);
		}
		int n = 0, z = 0, zn = 0;
		for (int i = 0; i < 32; i++) {
			uint16_t o = (uint16_t)(so_ob(DIST(i)) << 8 | so_ob(AT(DIST(i), 1))), c = uw(DIST(i));
			if (o != 0xFFFF) n++;
			int far = o == 0xFFFF || c == 0xFFFF ? o != c : abs((int)o - (int)c) > 1;
			if (far) { printf("  센서 %02X: 원본 %u, C %u\n", i, o, c); bad++; }
		}
		for (uint16_t a = 0x2686; a < 0x26D0; a = (uint16_t)(a + 2)) {
			if (a == 0x269A || a == 0x26BF) continue;
			uint16_t o = (uint16_t)(so_ob(a) << 8 | so_ob(AT(a, 1))), c = uw(a);
			z += o == c; zn++;
		}
		int bg = so_bgnd("C 자기 시계");
		printf("C 자기 시계 %d: 쏨 %d, 캡처 %d, 거리가 있는 센서 %d, 구역 값 같음 %d/%d, BGND %d, 고장 비트", r, so.shots, so.caps, n, z, zn, bg);
		for (int i = 0; i < 10; i++) printf(" %02X", ub((uint16_t)(0x1048 + i)));
		printf("\n");
		TEST_ASSERT_TRUE(so.shots > 80 && n >= 8 && bg == 0);
		for (int i = 0; i < 10; i++) TEST_ASSERT_EQUAL_HEX8(so_ob((uint16_t)(0x1048 + i)), ub((uint16_t)(0x1048 + i)));
	}
	hal_pc_reset();
	ext_stub_reset();
	TEST_ASSERT_EQUAL_INT(0, bad);
}
