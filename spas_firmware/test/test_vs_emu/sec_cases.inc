/* 진단 27 securityAccess 비교 (test_main.c 가 포함한다) */

#define SEC_BUF 0x2D40u                       /* 함수 시험에서 시드·키를 두는 자리 (요청 버퍼 안) */

static void set_tcnt(uint16_t t) { emu_write_global(e, 0x44, (uint8_t)(t >> 8)); emu_write_global(e, 0x45, (uint8_t)t); }

/* 시험기 쪽 키 계산. C 의 계산(diag_sec.c)과 따로 둔다 */
static uint32_t sec_key(const uint8_t *seed)
{
	uint32_t v = (uint32_t)seed[2] << 24 | (uint32_t)seed[3] << 16 | (uint32_t)seed[0] << 8 | seed[1];
	return v % 50435u;
}

static void test_sec_funcs(void)
{
	emu_t *keep;
	id_begin(&keep);
	TEST_ASSERT_EQUAL_HEX8_ARRAY(fd(0x744C), diag_sec_rom, 4);
	int bad = 0, ok = 0, ng = 0;
	char ctx[80];
	for (int k = 0; k < 9000 && !bad; k++) {
		emu_regs out;
		int op = (int)(rnd() % 8);
		for (uint16_t a = 0x11AB; a <= 0x11B4; a++) ew8(a, (uint8_t)rnd());
		if (rnd() % 6 == 0) ew16(0x11AD, (uint16_t)(rnd() % 3));          /* 나누는 값의 위 16비트가 0 인 갈래 */
		snprintf(ctx, sizeof ctx, "27 함수 #%d 동작 %d", k, op);
		if (op < 3) {
			static const uint16_t edge[] = { 0, 1, 0xFE, 0xFF, 0x100, 0x7FFF, 0xFFFD, 0xFFFE, 0xFFFF };
			set_tcnt(rnd() % 4 ? (uint16_t)rnd() : edge[rnd() % 9]);
			bad += l_call(ctx, 0xF6, 0x9ADD, SEC_BUF, NULL, 0, &out);
			bad += l_ret(ctx, out.b, diag_sec_seed(SEC_BUF));
		} else if (op < 7) {
			uint8_t sd[4];
			emu_read_block(e, G(0x11AB), sd, 4);
			uint32_t key = sec_key(sd);
			unsigned m = rnd() % 5;
			if (m == 0) key = rnd();
			if (m == 1) key ^= 1u << (rnd() % 32);
			if (m == 2) key = ((uint32_t)sd[0] << 24 | (uint32_t)sd[1] << 16 | (uint32_t)sd[2] << 8 | sd[3]) % 50435u;
			for (int i = 0; i < 4; i++) ew8((uint16_t)(SEC_BUF + i), (uint8_t)(key >> (24 - 8 * i)));
			bad += l_call(ctx, 0xF6, 0x9B15, SEC_BUF, NULL, 0, &out);
			bad += l_ret(ctx, out.b, diag_sec_key_ok(SEC_BUF));
			if (out.b == 1) ok++; else ng++;
		} else {
			bad += l_call(ctx, 0xF6, 0x9B50, 0, NULL, 0, &out);
			diag_sec_reset();
		}
		bad += l_cmp(ctx);
	}
	printf("27 시드·키 함수: 9000 회 같음 (맞는 키 %d, 틀린 키 %d)\n", ok, ng);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(ok > 1000 && ng > 1000);
}

/* 세션 81 85 90 FA × 하위 기능 00–FF × 자료 길이 0–8, 보안 상태를 바꿔 가며. 85 는 앱이 머무르지 않는 세션이라 값만 넣는다 */
static void sec_scan(int si)
{
	static const char *sn[4] = { "81", "85", "90", "FA" };
	emu_t *keep;
	id_begin(&keep);
	rng = 0x2700u + (uint32_t)si;
	int bad = 0, hung, nrc[256] = { 0 }, pos[2] = { 0 }, none = 0, n = 0;
	dcase c;
	for (int sub = 0; sub < 256 && !bad; sub++)
		for (int len = 0; len <= 8 && !bad; len++) {
			snap_load(&ids[si == 2 ? 1 : si == 3 ? 2 : 0]);
			if (si == 1) ew8(0x2D03, (uint8_t)((eb(0x2D03) & ~0x1F) | 2));
			for (uint16_t a = 0x11AB; a <= 0x11AE; a++) ew8(a, (uint8_t)rnd());
			ew8(0x11B0, rnd() % 4 ? 0x20 : (uint8_t)rnd());
			ew16(0x11B1, (uint16_t)(1 + rnd() % 2));
			ew16(0x11B3, rnd() % 5 ? 0 : (uint16_t)(1 + rnd() % 6));
			ew8(0x2E7A, rnd() % 3 ? (uint8_t)(sub - 1) : rnd() & 1 ? 1 : (uint8_t)rnd());
			for (uint16_t a = 0x2D16; a < 0x2D40; a++) ew8(a, (uint8_t)rnd());   /* 길이 0 일 때 하위 기능으로 읽히는 남은 값 */
			set_tcnt((uint16_t)rnd());
			uint8_t rq[10] = { 0x27, (uint8_t)sub }, sd[4];
			for (int i = 2; i < 10; i++) rq[i] = (uint8_t)rnd();
			emu_read_block(e, G(0x11AB), sd, 4);
			if (len == 5 && rnd() % 3) { uint32_t key = sec_key(sd); for (int i = 0; i < 4; i++) rq[2 + i] = (uint8_t)(key >> (24 - 8 * i)); }
			snap_save(&idx_);
			dcase_init(&c, "", (sub + len) % 9 == 4 ? 0x7DF : 0x7B1, 24);
			snprintf(c.name, sizeof c.name, "세션 %s 27 %02X 길이 %d", sn[si], sub, len);
			c.req[0] = rq; c.n[0] = (uint16_t)(1 + len); c.nreq = 1;
			bad += run_case(&c, &idx_, NULL, &hung);
			n++;
			const uint8_t *f = id_first();
			if (!f) none++;
			else if (id_nrc()) nrc[id_nrc()]++;
			else pos[sub & 1 ? 0 : 1]++;
		}
	printf("27 세션 %s: %d 사례 같음. 시드 %d, 풀림 %d, 응답 없음 %d, NRC", sn[si], n, pos[0], pos[1], none);
	for (int i = 0; i < 256; i++) if (nrc[i]) printf(" %02X:%d", i, nrc[i]);
	printf("\n");
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	if (si == 1 || si == 2) TEST_ASSERT_TRUE(none > 700 && nrc[0x13] > 100 && nrc[0x79] > 100 && nrc[0x22] > 10 && nrc[0x33] > 10 && nrc[0x37] > 10);
}
static void test_sec_scan81(void) { sec_scan(0); }
static void test_sec_scan85(void) { sec_scan(1); }
static void test_sec_scan90(void) { sec_scan(2); }
static void test_sec_scanFA(void) { sec_scan(3); }

/* 하위 기능 02 에 몰아서: 상태 × 키 × 길이 */
static void test_sec_key(void)
{
	emu_t *keep;
	id_begin(&keep);
	int bad = 0, hung, r[256] = { 0 }, ok = 0, seed = 0, zero = 0;
	dcase c;
	for (int k = 0; k < 4000 && !bad; k++) {
		uint8_t sd[4], rq[8] = { 0x27, (uint8_t)(rnd() % 3 ? 2 : 1) };
		snap_load(&ids[1]);
		for (uint16_t a = 0x11AB; a <= 0x11AE; a++) ew8(a, (uint8_t)rnd());
		ew8(0x11B0, (uint8_t)((rnd() % 5 ? 0x20 : 0) | (rnd() % 4 ? 0 : 2) | (rnd() % 4 ? 0 : rnd() & 0xDD)));
		ew16(0x11B1, (uint16_t)(rnd() % 8 ? 1 + rnd() % 2 : rnd() % 3));
		ew16(0x11B3, rnd() % 10 ? 0 : (uint16_t)(1 + rnd() % 3));
		ew8(0x2E7A, rnd() % 10 ? 1 : (uint8_t)rnd());
		set_tcnt((uint16_t)rnd());
		emu_read_block(e, G(0x11AB), sd, 4);
		uint32_t key = sec_key(sd);
		if (rnd() % 2) key ^= 1u << (rnd() % 32);
		for (int i = 0; i < 4; i++) rq[2 + i] = (uint8_t)(key >> (24 - 8 * i));
		int n = rq[1] == 2 ? 6 : 2;
		if (rnd() % 20 == 0) n += (int)(rnd() % 3) - 1;
		snap_save(&idx_);
		dcase_init(&c, "", 0x7B1, 24);
		snprintf(c.name, sizeof c.name, "27 %02X #%d", rq[1], k);
		c.req[0] = rq; c.n[0] = (uint16_t)n; c.nreq = 1;
		bad += run_case(&c, &idx_, NULL, &hung);
		const uint8_t *f = id_first();
		if (id_nrc()) r[id_nrc()]++;
		else if (f && f[2] == 2) ok++;
		else if (f && f[3] | f[4] | f[5] | f[6]) seed++;
		else zero++;
	}
	printf("27 키: 4000 사례 같음. 풀림 %d, 시드 %d, 이미 풀려 0 네 개 %d, NRC", ok, seed, zero);
	for (int i = 0; i < 256; i++) if (r[i]) printf(" %02X:%d", i, r[i]);
	printf("\n");
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(ok > 300 && seed > 300 && zero > 50 && r[0x35] > 300 && r[0x37] > 100 && r[0x22] > 100);
}

/* 요청 하나와 그 답을 표로 남기고 기대값(원본을 읽은 뜻)과 맞춘다. want: 0 = 긍정, 아니면 NRC */
static int sec_ask(const char *what, const uint8_t *rq, uint16_t n, int want)
{
	int len = sys_req(what, rq, n), nrc = len < 0 ? -1 : sy_rsp[0] == 0x7F ? sy_rsp[2] : 0;
	printf("  %-28s", what);
	for (int i = 0; i < n; i++) printf(" %02X", rq[i]);
	printf(" →");
	for (int i = 0; i < len && i < 8; i++) printf(" %02X", sy_rsp[i]);
	printf("  [11B0] %02X 횟수 %u 지연 %u\n", eb(0x11B0), ew(0x11B1), ew(0x11B3));
	if (len < 0) return 1;
	if (nrc != want) { printf("  [%s] 기대한 답이 아님 (%02X)\n", what, want); return 1; }
	return 0;
}
static const uint8_t *sec_answer(int right)      /* 방금 받은 시드에 대한 27 02 */
{
	static uint8_t rq[6];
	uint32_t key = sec_key(sy_rsp + 2) + (right ? 0 : 1);
	rq[0] = 0x27; rq[1] = 2;
	for (int i = 0; i < 4; i++) rq[2 + i] = (uint8_t)(key >> (24 - 8 * i));
	return rq;
}

/* 이어지는 흐름: 켠 뒤 지연, 풀기, 틀리기, 다시 잠기는 때, 끝나지 않는 78 */
static void test_sec_flow(void)
{
	static const uint8_t s90[] = { 0x10, 0x90 }, sFA[] = { 0x10, 0xFA }, s81[] = { 0x10, 0x81 }, seed[] = { 0x27, 0x01 },
	                     k0[] = { 0x27, 0x02, 0, 0, 0, 0 };
	static const uint8_t zero4[4] = { 0 };
	emu_t *keep;
	id_begin(&keep);
	nv_timer_regs[0] = emu_read_global(e, 0x46); nv_timer_regs[1] = emu_read_global(e, 0x4D); nv_timer_regs[2] = emu_read_global(e, 0x6E);
	int bad = 0;
	snap_load(&ids[0]);
	d_slots = NULL;
	bad += sec_ask("기본 세션 시드", seed, 2, 0x80);
	bad += sec_ask("세션 90", s90, 2, 0);
	if (!bad) bad += sec_ask("켠 뒤 지연 중", seed, 2, 0x37);
	while (!bad && ew(0x11B3) > 1) { bad += sys_run("지연", 1); if (eb(0x2D03) == 1) bad += sys_req("90 유지", s90, 2) < 0; }
	if (!bad) bad += sys_run("지연 끝", 2);
	if (!bad) bad += sys_req("90", s90, 2) < 0;
	if (!bad) bad += sec_ask("시드 없이 키", k0, 6, 0x22);
	if (!bad) bad += sec_ask("시드", seed, 2, 0);
	if (!bad) bad += sec_ask("틀린 키 1", sec_answer(0), 6, 0x35);
	if (!bad) bad += sec_ask("시드 다시 안 받고 키", k0, 6, 0x22);
	if (!bad) bad += sec_ask("시드", seed, 2, 0);
	if (!bad) bad += sec_ask("틀린 키 2", sec_answer(0), 6, 0x35);
	if (!bad) bad += sec_ask("지연 중 시드", seed, 2, 0x37);
	if (!bad) bad += sec_ask("지연 중 키", k0, 6, 0x37);
	int w = 0;
	while (!bad && ew(0x11B3) > 0) { bad += sys_run("지연", 1); w++; if (eb(0x2D03) == 1) bad += sys_req("FA", sFA, 2) < 0; }
	printf("  지연이 끝날 때까지 감시 %d 번 더\n", w);
	if (!bad) bad += sys_req("90", s90, 2) < 0;
	if (!bad) bad += sec_ask("시드", seed, 2, 0);
	if (!bad) bad += sec_ask("맞는 키", sec_answer(1), 6, 0);
	if (!bad) { bad += sec_ask("풀린 뒤 시드", seed, 2, 0); bad += memcmp(sy_rsp + 2, zero4, 4) != 0; }
	if (!bad) bad += sec_ask("세션 FA", sFA, 2, 0);
	if (!bad) { bad += sec_ask("FA 에서는 27 을 안 받음", seed, 2, 0x80); bad += (eb(0x11B0) & 2) == 0; }
	if (!bad) bad += sec_ask("기본 세션", s81, 2, 0);
	if (!bad) bad += (eb(0x11B0) & 2) == 0;
	if (!bad) bad += sec_ask("세션 FA", sFA, 2, 0);
	if (!bad) bad += sys_run("S3 시간 초과", 520);
	if (!bad) { printf("  S3 시간 초과 뒤 세션 %02X [11B0] %02X\n", eb(0x2D03) & 0x1F, eb(0x11B0)); bad += (eb(0x2D03) & 0x1F) != 1 || (eb(0x11B0) & 2) == 0; }
	if (!bad) bad += sec_ask("세션 90 (잠김)", s90, 2, 0);
	if (!bad) { bad += sec_ask("시드", seed, 2, 0); bad += memcmp(sy_rsp + 2, zero4, 4) == 0; }
	if (!bad) bad += sec_ask("맞는 키", sec_answer(1), 6, 0);
	if (!bad) bad += sys_run("90 에서 S3 시간 초과", 520);
	if (!bad) { printf("  90 S3 시간 초과 뒤 세션 %02X [11B0] %02X\n", eb(0x2D03) & 0x1F, eb(0x11B0)); bad += (eb(0x2D03) & 0x1F) != 1 || (eb(0x11B0) & 2) == 0; }
	d_slots = sys_slots; sy_feed = 0;
	for (int warm = 0; warm < 2 && !bad; warm++) {
		bad += power_cycle(warm ? "리셋" : "전원 끊기", warm);
		printf("  %s 뒤 [11B0] %02X 횟수 %u 지연 %u\n", warm ? "리셋" : "전원 끊기", eb(0x11B0), ew(0x11B1), ew(0x11B3));
		if (!bad) bad += (eb(0x11B0) & 0x22) != 0 || ew(0x11B1) != 2 || ew(0x11B3) != 1000;
	}
	d_slots = NULL;
	/* 짝수 하위 기능: 78 이 되풀이되고 새 요청·S3 시간 초과로도 빠져나오지 못한다. 1700 단계 동안 보낸 단계까지 같다(프레임은 단계마다 견준다) */
	static const uint8_t in[2][8] = { { 0x02, 0x3E, 0x00 }, { 0x02, 0x10, 0x81 } };
	static const uint8_t evens[] = { 0x00, 0x04, 0xFC, 0x90 };              /* 90: 길이 0 인 27 (버퍼에 남은 바이트를 읽는다) */
	for (int si = 0; si < 4 && !bad; si++) {
		int n78 = 0, hung, last = 0, gap = 0;
		snap_load(&ids[1]);
		for (int st = 0; st < 1700 && !bad; st++) {
			char ctx[64];
			uint8_t f[8] = { (uint8_t)(si == 3 ? 1 : 2), 0x27, evens[si] };
			snprintf(ctx, sizeof ctx, "27 %02X 되풀이 단계 %d", evens[si], st);
			const uint8_t *fr = st == 0 ? f : st == 700 ? in[0] : st == 1000 ? in[1] : NULL;
			bad += dstep(ctx, fr, 0x7B1, &hung) + hung;
			for (int k = 0; k < nseen; k++) if (seen[k].id == 0x7B9) {
				if (seen[k].data[1] != 0x7F || seen[k].data[2] != 0x27 || seen[k].data[3] != 0x78) { printf("  [%s] 78 이 아닌 답\n", ctx); bad++; }
				if (n78++) gap = st - last;
				last = st;
			}
		}
		printf("  세션 90 27 %02X%s: 1700 단계에 78 %d 번 (사이 %d 단계), 끝 세션 %02X\n", evens[si], si == 3 ? " (길이 0)" : "", n78, gap, eb(0x2D03) & 0x1F);
		bad += n78 < 3;
	}
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
}
