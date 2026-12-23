/* 진단 30 ioControlByLocalId 비교 (test_main.c 가 포함한다) */

static int io_seen[3];                        /* 원본이 들어간 소리 시험 함수: F3:8CD1 8CF5 8D5E. [26F3] 을 건드린 PC 로 안다 */
static void io_count(void)
{
	size_t n;
	uint32_t total;
	const emu_mem_access *m = emu_mem_log(e, &n, &total);
	for (size_t i = 0; i < n; i++) {
		uint32_t pc = m[i].pc;
		if (m[i].addr != G(0x26F3)) continue;
		io_seen[0] += m[i].write && pc >= 0x7CCCD1 && pc < 0x7CCCF5; io_seen[1] += m[i].write && pc >= 0x7CCCF5 && pc < 0x7CCD5E; io_seen[2] += !m[i].write && pc >= 0x7CCD5E && pc < 0x7CCD6B;
	}
}

static void io_state(void)
{
	ew8(0x11AA, (uint8_t)(rnd() % 12 ? rnd() % 3 : rnd()));
	ew8(0x1332, (uint8_t)rnd());
	ew8(0x1333, (uint8_t)(rnd() % 12 ? rnd() % 11 : rnd()));
}

static void test_io_funcs(void)
{
	emu_t *keep;
	id_begin(&keep);
	TEST_ASSERT_EQUAL_HEX8_ARRAY(fd(0x66F9), cfg_vol_rom, 10);
	int bad = 0, n[7] = { 0 }, st[6] = { 0 };
	uint32_t vols = 0;
	char ctx[80];
	memset(io_seen, 0, sizeof io_seen);
	for (int k = 0; k < 12000 && !bad; k++) {
		emu_regs out;
		int op = (int)(rnd() % 7);
		uint8_t b = (uint8_t)(rnd() % 4 ? rnd() % 9 : rnd());
		io_state();
		if (k % 4 == 0) {
			ew8(0x136A, rnd() % 6 != 0);
			ew8(0x1363, (uint8_t)(rnd() % 7));
			for (uint16_t a = 0x213; a < 0x230; a++) ew8((uint16_t)(NV_IMG_LO + a), rnd() % 4 ? (uint8_t)(rnd() % 12) : (uint8_t)rnd());
			for (uint16_t a = 0x332; a < 0x336; a++) ew8((uint16_t)(NV_IMG_LO + a), rnd() % 4 ? (uint8_t)(rnd() % 12) : (uint8_t)rnd());
		}
		snprintf(ctx, sizeof ctx, "30 함수 #%d 동작 %d B %02X", k, op, b);
		n[op]++;
		switch (op) {
		case 0: bad += l_call(ctx, 0xF6, 0x9BD6, b, NULL, 0, &out); diag_io_set(b); break;
		case 1: bad += l_call(ctx, 0xF6, 0x9BF2, b, NULL, 0, &out); diag_io_stop(); break;
		case 2: bad += l_call(ctx, 0xF6, 0x9BFA, b, NULL, 0, &out); bad += l_ret(ctx, out.b, diag_io_active()); break;
		case 3: bad += l_call(ctx, 0xF9, 0xA6FC, b, NULL, 0, &out); bad += l_ret(ctx, out.b, up_a6fc()); if (out.b < 6) st[out.b]++; break;
		case 4: bad += l_call(ctx, 0xF9, 0xA746, b, NULL, 0, &out); bad += l_ret(ctx, out.b, up_a746(b)); break;
		case 5: bad += l_call(ctx, 0xE0, 0xAC48, 0, NULL, 0, &out); bad += l_ret(ctx, out.b, cfg_ac48(0));
			for (int i = 0; i < 10; i++) if (cfg_vol_rom[i] == out.b) vols |= 1u << i;
			break;
		default: bad += l_call(ctx, 0xF9, 0xA697, b, NULL, 0, &out); up_a697(b); break;
		}
		io_count();
		bad += l_cmp(ctx);
	}
	printf("30 함수: 12000 회 같음 (켬 8CD1 %d, 끔 8CF5 %d, 끝냄 8D5E %d, 조향 상태 0–5:", io_seen[0], io_seen[1], io_seen[2]);
	for (int i = 0; i < 6; i++) printf(" %d", st[i]);
	printf(", 켬 값 %03X)\n", (unsigned)vols);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	for (int i = 0; i < 6; i++) TEST_ASSERT_TRUE(st[i] > 20);
	for (int i = 0; i < 3; i++) TEST_ASSERT_TRUE(io_seen[i] > 100);
	TEST_ASSERT_EQUAL_HEX32(0x3FF, vols);
}

/* 세션마다: (가) 식별자 00–FF × 자료 길이 0–5, (나) 식별자 00·01 × 제어 00–FF × 길이 1–4 */
static void io_scan(int si)
{
	static const char *sn[4] = { "81", "85", "90", "FA" };
	emu_t *keep;
	id_begin(&keep);
	rng = 0x3000u + (uint32_t)si;
	int bad = 0, hung, nrc[256] = { 0 }, pos = 0, none = 0, n = 0;
	dcase c;
	memset(io_seen, 0, sizeof io_seen);
	for (int k = 0; k < 256 * 6 + 2 * 256 * 4 + 900 && !bad; k++) {
		uint8_t rq[8] = { 0x30 };
		int len, j = k - 256 * 6, m = j - 2 * 256 * 4;
		static const uint8_t ctl[] = { 0, 1, 7 };
		for (int i = 1; i < 8; i++) rq[i] = (uint8_t)rnd();
		if (j < 0) { rq[1] = (uint8_t)(k / 6); len = k % 6; rq[2] = ctl[rnd() % 3]; }
		else if (m < 0) { rq[1] = (uint8_t)(j & 1); rq[2] = (uint8_t)(j >> 3); len = 1 + (j >> 1 & 3); }
		else { rq[1] = (uint8_t)(rnd() % 2); rq[2] = ctl[rnd() % 3]; len = (rq[2] == 7 ? 3 : 2) + (rnd() % 12 == 0); }
		rq[3] = (uint8_t)(rnd() % 6 ? (rq[1] ? 6 : rnd() % 2) : rnd() % 9);
		snap_load(&ids[si == 2 ? 1 : si == 3 ? 2 : 0]);
		if (si == 1) ew8(0x2D03, (uint8_t)((eb(0x2D03) & ~0x1F) | 2));
		io_state();
		for (uint16_t a = 0x2D16; a < 0x2D40; a++) ew8(a, (uint8_t)(rnd() % 3 ? rnd() % 8 : rnd()));   /* 짧은 요청에서 읽히는 남은 값 */
		snap_save(&idx_);
		dcase_init(&c, "", k % 11 == 4 ? 0x7DF : 0x7B1, 8);
		snprintf(c.name, sizeof c.name, "세션 %s 30 %02X %02X %02X 길이 %d", sn[si], rq[1], rq[2], rq[3], len);
		c.req[0] = rq; c.n[0] = (uint16_t)(1 + len); c.nreq = 1;
		bad += run_case(&c, &idx_, NULL, &hung);
		n++;
		if (!id_first()) none++;
		else if (id_nrc()) nrc[id_nrc()]++;
		else pos++;
	}
	printf("30 세션 %s: %d 사례 같음. 긍정 %d, 응답 없음 %d, NRC", sn[si], n, pos, none);
	for (int i = 0; i < 256; i++) if (nrc[i]) printf(" %02X:%d", i, nrc[i]);
	printf("\n");
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	if (si >= 2) TEST_ASSERT_TRUE(pos > 300 && nrc[0x12] > 500 && nrc[0x31] > 500 && nrc[0x79] > 300 && nrc[0x22] > 30);
	else TEST_ASSERT_TRUE(pos == 0 && nrc[0x80] > 1000);
}
static void test_io_scan81(void) { io_scan(0); }
static void test_io_scan85(void) { io_scan(1); }
static void test_io_scan90(void) { io_scan(2); }
static void test_io_scanFA(void) { io_scan(3); }

/* 이어지는 흐름. nrc 0 = 긍정, data 는 네 번째 바이트(-1 = 안 봄) */
static int io_ask(const char *what, const uint8_t *rq, uint16_t n, int nrc, int data)
{
	int len = sys_req(what, rq, n), bad = len < 0;
	printf("  %-34s", what);
	for (int i = 0; i < n && i < 8; i++) printf(" %02X", rq[i]);
	printf(" →");
	for (int i = 0; i < len && i < 8; i++) printf(" %02X", sy_rsp[i]);
	printf("  [11AA] %02X [1332] %02X %02X\n", eb(0x11AA), eb(0x1332), eb(0x1333));
	if (!bad && nrc) bad = !(sy_rsp[0] == 0x7F && sy_rsp[2] == nrc);
	else if (!bad) bad = sy_rsp[0] != (rq[0] | 0x40) || (data >= 0 && sy_rsp[3] != data);
	if (bad && len >= 0) printf("  [%s] 기대한 답이 아님\n", what);
	return bad;
}
#define ASK(w, r, nr, da) do { if (!bad) bad += io_ask(w, r, sizeof r, nr, da); } while (0)
#define WANT(x) do { if (!bad && !(x)) { printf("  기대와 다름: %s\n", #x); bad++; } } while (0)

static void test_io_flow(void)
{
	static const uint8_t s90[] = { 0x10, 0x90 }, sFA[] = { 0x10, 0xFA }, s81[] = { 0x10, 0x81 }, tp[] = { 0x3E, 0x00 }, r1a[] = { 0x1A, 0x80 };
	static const uint8_t on[] = { 0x30, 0, 7, 1 }, off[] = { 0x30, 0, 7, 0 }, st[] = { 0x30, 0, 1 }, stop[] = { 0x30, 0, 0 };
	static const uint8_t t0[] = { 0x30, 1, 0 }, t1[] = { 0x30, 1, 1 }, t7[] = { 0x30, 1, 7, 6 }, seed[] = { 0x27, 1 };
	static const uint8_t e1[] = { 0x3B, 0xE1, 0, 10, 2, 0xFF, 0xF6, 4, 0, 0, 6 };
	emu_t *keep;
	id_begin(&keep);
	nv_timer_regs[0] = emu_read_global(e, 0x46); nv_timer_regs[1] = emu_read_global(e, 0x4D); nv_timer_regs[2] = emu_read_global(e, 0x6E);
	int bad = 0, hung;
	snap_load(&ids[0]);
	d_slots = NULL;
	ASK("기본 세션", on, 0x80, -1);
	for (int si = 0; si < 2 && !bad; si++) {
		const uint8_t *s = si ? sFA : s90;
		bad += io_ask(si ? "세션 FA" : "세션 90", s, 2, 0, -1);
		ASK("상태 (안 켬)", st, 0, 0);
		ASK("켜기", on, 0, -1); WANT(eb(0x11AA) == 1);
		ASK("상태 (켬)", st, 0, 1);
		ASK("시험 가운데 3E", tp, 0, -1); WANT(eb(0x11AA) == 1);
		ASK("시험 가운데 1A", r1a, 0, -1); WANT(eb(0x11AA) == 1);
		ASK("끄기", off, 0, -1); WANT(eb(0x11AA) == 2);
		ASK("상태 (끔)", st, 0, 0);
		ASK("끝내기", stop, 0, -1); WANT(eb(0x11AA) == 0);
		ASK("켜기", on, 0, -1);
		if (!bad) bad += io_ask("세션 바꾸면 끝남", si ? s90 : sFA, 2, 0, -1);
		if (!bad) bad += sys_run("응답 뒤 세션 바뀜", 2);      /* 세션은 응답을 다 보낸 뒤에 바뀐다 */
		WANT(eb(0x11AA) == 0);
		ASK("켜기", on, 0, -1);
		if (!bad) bad += sys_run("S3 시간 초과", 520);
		WANT(eb(0x11AA) == 0 && (eb(0x2D03) & 0x1F) == 1);
	}
	/* 3B E1 이 세운 조향 시험 상태를 30 과 세션 바뀜이 지운다. F9:A8A4 는 옮기지 않아 [1333] 은 손으로 넣는다 */
	for (int v = 0; v < 4 && !bad; v++) {
		dcase c;
		static dsnap at;
		bad += io_ask("세션 FA", sFA, 2, 0, -1);
		snap_save(&at);
		dcase_init(&c, "3B E1", 0x7B1, 40); c.req[0] = e1; c.n[0] = sizeof e1; c.nreq = 1;
		bad += run_case(&c, &at, &at, &hung);
		WANT(id_nrc() == 0 && (eb(0x1332) & 2));
		ASK("준비 전 시작", t7, 0x22, -1);
		ew8(0x1333, 2); ew8(0x1332, (uint8_t)(eb(0x1332) | 0x44));
		ASK("상태", t1, 0, 0);
		ASK("시작", t7, 0, -1); WANT(eb(0x1332) & 0x20);
		if (v == 0) { ASK("30 01 00 이 지움", t0, 0, -1); }
		if (v == 1) { ASK("세션 90 이 지움", s90, 0, -1); }
		if (v == 2 && !bad) bad += sys_run("S3 시간 초과가 지움", 520);
		if (v == 3) { ASK("기본 세션이 지움", s81, 0, -1); }
		if (!bad) bad += sys_run("응답 뒤", 2);
		printf("  → [1332] %02X %02X\n", eb(0x1332), eb(0x1333));
		WANT((eb(0x1332) & 0x66) == 0 && eb(0x1333) == 0);
	}
	/* 보안: 풀기 전에도 켜졌다(위). 풀고 난 뒤도 같다 */
	ASK("세션 90", s90, 0, -1);
	ew16(0x11B3, 0);
	ASK("시드", seed, 0, -1);
	if (!bad) bad += sys_req("키", sec_answer(1), 6) < 0;
	WANT(eb(0x11B0) & 2);
	ASK("풀린 뒤 켜기", on, 0, -1);
	ASK("풀린 뒤 상태", st, 0, 1);
	d_slots = sys_slots; sy_feed = 0;
	for (int warm = 0; warm < 2 && !bad; warm++) {
		ew8(0x11AA, 1); ew8(0x1332, 0x26); ew8(0x1333, 7);
		bad += power_cycle(warm ? "리셋" : "전원 끊기", warm);
		printf("  %s 뒤 [11AA] %02X [1332] %02X %02X\n", warm ? "리셋" : "전원 끊기", eb(0x11AA), eb(0x1332), eb(0x1333));
		WANT(eb(0x11AA) == 0);
	}
	d_slots = NULL;
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
}
