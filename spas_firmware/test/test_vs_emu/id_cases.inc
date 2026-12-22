/* 진단 1A·21 읽기, 3B 쓰기와 뒤처리 비교 (test_main.c 가 포함한다)
 *
 * 모두 CAN 요청으로 넣고 응답 프레임·RAM·NV 영상·D-Flash 를 단계마다 견준다.
 * 21 이 읽는 다른 모듈의 RAM(mod_ram.h)과 NV 영상은 아무 값으로 채운다. */

static void test_id_tables(void)
{
	static const struct { uint8_t sid, n, step; uint16_t at; } t[] = { { 0x1A, DIAG_N_1A, 7, 0x7BCA }, { 0x21, DIAG_N_21, 7, 0x7A22 }, { 0x3B, DIAG_N_3B, 8, 0x72E5 } };
	for (unsigned k = 0; k < sizeof t / sizeof t[0]; k++)
		for (uint8_t i = 0; i < t[k].n; i++) {
			const uint8_t *p = fd((uint16_t)(t[k].at + t[k].step * i));
			diag_id_info r = diag_id_row(t[k].sid, i);
			char m[32];
			snprintf(m, sizeof m, "%02X 줄 %u", t[k].sid, i);
			TEST_ASSERT_EQUAL_HEX8_MESSAGE(p[0], r.id, m);
			TEST_ASSERT_EQUAL_HEX16_MESSAGE(p[1] << 8 | p[2], r.access, m);
			TEST_ASSERT_EQUAL_HEX32_MESSAGE(0x400000u | (uint32_t)p[5] << 14 | ((p[3] << 8 | p[4]) & 0x3FFF), r.orig, m);
			if (t[k].step == 8) TEST_ASSERT_EQUAL_HEX8_MESSAGE(p[7], r.len, m);
		}
	TEST_ASSERT_EQUAL_HEX8_ARRAY(pf + 0x5E000, diag_ver_rom, 4);
}

static void mod_rand(void)
{
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (strncmp(m->name, "mod.", 4)) continue;
		for (unsigned k = 0; k < m->size; k++) ew8((uint16_t)(m->addr + k), m->size < 3 || rnd() % 8 == 0 ? (uint8_t)(rnd() % 4) : (uint8_t)rnd());
	}
	if (rnd() & 1) ew8(0x15AA, 4);
	ew8(0x1080, 0xE0); ew8(0x1081, 0);
}

/* 사양·NV·CAN 값을 흔든다. ready 0 이면 사양 값이 아직 준비되지 않은 때 */
static void id_rand(int ready)
{
	mod_rand();
	cfg_rand();
	for (uint16_t a = 0x2D18; a < 0x2E14; a++) ew8(a, (uint8_t)rnd());   /* 응답 자리에 남아 있던 값 (쓰지 않는 칸이 그대로 나간다) */
	for (uint16_t i = 0; i < 0x640; i++)
		if (i < 0x1F1 || i >= 0x200) ew8((uint16_t)(NV_IMG_LO + i), rnd() % 6 ? (uint8_t)rnd() : (uint8_t)(rnd() % 3));
	ew8(NV_IMG_LO + 0x63E, 0xA5);
	ew8(0x136A, (uint8_t)(ready != 0));
	ew8(0x1363, (uint8_t)(rnd() % 6));
	ew8(0x1380, (uint8_t)(rnd() % 5 ? 9 : rnd() % 10));
	for (uint16_t a = 0x1369; a <= 0x136E; a++) if (a != 0x136A && a != 0x136B) ew8(a, (uint8_t)(rnd() % 12 == 0));
	for (uint16_t a = 0x136F; a <= 0x137B; a++) ew8(a, (uint8_t)(a == 0x136F && rnd() % 3 ? rnd() % 9 : rnd() % 8 ? rnd() % 4 : rnd()));
	ew16(0x2A7D, (uint16_t)(rnd() % 3 ? rnd() % 26000 : rnd()));
	ew8(0x2A4A, (uint8_t)(rnd() % 3));
	ew8(0x2A94, (uint8_t)(rnd() % 3 ? rnd() % 202 : rnd()));
	ew8(0x2A95, (uint8_t)rnd());
	ew8(0x34FD, (uint8_t)rnd());
	ew8(0x338A, (uint8_t)(rnd() % 3));
	ew8(0x2CD1, (uint8_t)(rnd() % 5));
	ew8(0x2ABB, (uint8_t)(rnd() % 3));
	ew8(0x1360, 0); ew8(0x1361, 0);
	for (uint16_t a = 0x159F; a <= 0x15A0; a++) ew8(a, rnd() % 3 ? 0xFF : (uint8_t)(rnd() % 9));   /* 9 이상은 이 ROM 에 없는 묶음 */
	nv_mood(1, 0);
}

/* 3B 가 원본에서 스택 찌꺼기를 쓰는 자리: 원본을 부른 뒤, C 를 부르기 앞에 C 의 영상에 넣어 준다 (diag_id.h 의 "원본과 다르게 둔 것") */
static int d_hole;                     /* 1 = 3B C6, 2 = 3B C8, 4 = 이름의 +56–+60 (사양 준비 전) */
static int hole_n;
static void hole_take(uint16_t lo, uint16_t hi)
{
	for (uint16_t o = lo; o < hi; o++) {
		uint8_t v = eb((uint16_t)(NV_IMG_LO + o));
		hole_n += n8((uint16_t)(NV_IMG_LO + o)) != v;
		nw8((uint16_t)(NV_IMG_LO + o), v);
	}
}
static void hole_fill(void)
{
	if (d_hole & 1) { hole_take(0x5E0, 0x5E8); hole_take(0x5EA, 0x5ED); hole_take(0x5EE, 0x60E); }
	if (d_hole & 2) hole_take(0x5DC, 0x5E0);
	if (d_hole & 4) hole_take(0x56, 0x61);
}

static dsnap ids[3], idx_;
static void id_begin(emu_t **keep)
{
	*keep = e;
	e = emu_create(pf, df);
	emu_run_ticks(e, 300, 1000000000ull);
	nv_load();
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	TEST_ASSERT_EQUAL_HEX16(0xE000, ew(0x1080));       /* 1A 8C 가 읽는 주소 */
	static const uint8_t r1090[] = { 0x10, 0x90 }, r10fa[] = { 0x10, 0xFA };
	dcase c;
	int hung;
	snap_save(&ids[0]);
	dcase_init(&c, "10 90", 0x7B1, 60); c.req[0] = r1090; c.n[0] = 2; c.nreq = 1;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ids[0], &ids[1], &hung));
	dcase_init(&c, "10 FA", 0x7B1, 60); c.req[0] = r10fa; c.n[0] = 2; c.nreq = 1;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ids[0], &ids[2], &hung));
}
static void id_end(emu_t *keep)
{
	cov_add();
	emu_destroy(e);
	e = keep;
	nv_load();
}

/* 첫 응답 프레임 (긴 요청에 돌려준 흐름 제어는 건너뛴다). 없으면 0 */
static const uint8_t *id_first(void)
{
	for (int i = 0; i < d_nfirst; i++) if (d_first[i][0] >> 4 != 3) return d_first[i];
	return NULL;
}
static uint8_t id_nrc(void) { const uint8_t *f = id_first(); return f && f[0] >> 4 == 0 && f[1] == 0x7F ? f[3] : 0; }
static int id_len(void) { const uint8_t *f = id_first(); return !f ? -1 : f[0] >> 4 == 1 ? (f[0] & 15) << 8 | f[1] : f[0]; }

/* 1A·21: 식별자 전부 × 세션 × 주소, 그리고 값을 바꿔 가며 되풀이 */
static void test_id_read(void)
{
	emu_t *keep;
	id_begin(&keep);
	dcase c;
	int hung, bad = 0, pos = 0, neg = 0, longest = 0, seen_ok[2][256] = { { 0 } }, notready = 0;
	char len_txt[1200];
	int lt = 0;
	/* 1) 표에 없는 것까지 256개 (세션 셋, 물리·기능) */
	for (int si = 0; si < 3 && !bad; si++)
		for (int s = 0; s < 4 && !bad; s++)                /* 1A·21, 물리·기능 */
			for (int id = 0; id < 256 && !bad; id++) {
				uint8_t rq[2] = { s & 1 ? 0x21 : 0x1A, (uint8_t)id };
				snap_load(&ids[si]);
				id_rand(1);
				snap_save(&idx_);
				dcase_init(&c, "", s & 2 ? 0x7DF : 0x7B1, 300);
				snprintf(c.name, sizeof c.name, "세션 %d %03X %02X %02X", si, c.id, rq[0], id);
				c.req[0] = rq; c.n[0] = 2; c.nreq = 1;
				c.fc[0][1] = 0; c.fc[0][2] = 0;
				bad += run_case(&c, &idx_, NULL, &hung);
				if (id_nrc() == 0 && id_len() > 0) {
					pos++;
					if (s < 2) seen_ok[s][id]++;
					if (id_len() > longest) longest = id_len();
					if (si == 2 && s < 2) lt += snprintf(len_txt + lt, sizeof len_txt - (size_t)lt, " %02X:%d", id, id_len());
				} else neg++;
			}
	printf("1A·21 전수: 긍정 %d, 부정·무응답 %d, 가장 긴 응답 %d. 세션 FA 응답 길이 —%s\n", pos, neg, longest, len_txt);
	/* 2) 표에 있는 것만 값·상태를 바꿔 가며 */
	int n = 0;
	for (int k = 0; k < 2600 && !bad; k++) {
		int s = rnd() % 5 != 0;
		diag_id_info r = diag_id_row(s ? 0x21 : 0x1A, (uint8_t)(k % (s ? DIAG_N_21 : DIAG_N_1A)));
		uint8_t rq[4] = { s ? 0x21 : 0x1A, r.id, (uint8_t)rnd(), 0 };
		int ready = rnd() % 5 != 0;
		notready += !ready;
		snap_load(&ids[2]);
		id_rand(ready);
		snap_save(&idx_);
		dcase_init(&c, "", 0x7B1, 300);
		snprintf(c.name, sizeof c.name, "읽기 #%d %02X %02X 준비 %d", k, rq[0], r.id, ready);
		c.req[0] = rq; c.n[0] = (uint16_t)(rnd() % 40 ? 2 : 1 + rnd() % 3); c.nreq = 1;
		c.fc[0][1] = 0; c.fc[0][2] = 0;
		bad += run_case(&c, &idx_, NULL, &hung);
		n++;
	}
	printf("1A·21 값 바꾸기: %d 사례 같음 (사양 준비 전 %d)\n", n, notready);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(pos > 80 && longest > 0xA0);
	for (uint8_t i = 0; i < DIAG_N_1A; i++) TEST_ASSERT_EQUAL_INT(3, seen_ok[0][diag_id_row(0x1A, i).id]);
}

/* 다른 슬롯 가운데 3B 뒤처리와 맞물리는 것: 사양 부호 (E0:8A08) */
static int id_slots(const char *ctx)
{
	static int n;
	if (n++ & 1) return 0;
	int bad = cfg_op(ctx, CO_PER);
	if (!bad) bad = cfg_op(ctx, CO_IDLE);
	return bad;
}

static void id_payload(uint8_t id, uint8_t *d, unsigned n)
{
	for (unsigned i = 0; i < n; i++) d[i] = rnd() % 5 ? (uint8_t)rnd() : (uint8_t)(rnd() % 3);
	static const uint8_t code[][3] = { { 0x04, 0x02, 0x01 }, { 0x45, 0x0B, 0x00 }, { 0x03, 0x00, 0x01 }, { 0x06, 0x02, 0x02 }, { 0x46, 0x04, 0x01 }, { 0x05, 0x0F, 0x01 } };
	switch (id) {
	case 0xD1: if (rnd() % 4) memcpy(d, code[rnd() % 6], 2); break;
	case 0xE0: d[0] = rnd() % 3 ? code[rnd() % 6][1] : (uint8_t)rnd(); break;
	case 0xD2: d[0] = (uint8_t)(rnd() % 3); break;
	case 0xB1: if (rnd() % 4) for (int i = 0; i < 2; i++) d[i] = (uint8_t)((1 + rnd() % 9) << 4 | (1 + rnd() % 9)); break;
	case 0xBB: if (rnd() & 1) d[7] = d[6] = (uint8_t)(rnd() % 3); break;
	case 0xE1: {                                  /* 각도 ±72 언저리, 시간 1000 배의 되돌이 언저리 */
		unsigned t = rnd() % 3;
		for (unsigned i = 0; i + 2 < n; i += 3) {
			int a = rnd() % 12 ? (int)(rnd() % 145) - 72 : (int)(rnd() % 160) - 80;
			d[i] = (uint8_t)(a >> 8); d[i + 1] = (uint8_t)a;
			d[i + 2] = (uint8_t)t;
			if (rnd() % 12) t += 1 + rnd() % 8;
		}
		break;
	}
	default: break;
	}
}

/* part 0 = 식별자 전수, 1–3 = 표에 있는 것을 값·길이·NV 상태를 바꿔 가며 (나란히 돌릴 수 있게 나눴다) */
static void id_write(int part)
{
	rng = 0x3B00u + 7919u * (uint32_t)part;
	emu_t *keep;
	id_begin(&keep);
	dcase c;
	int hung, bad = 0, ok[DIAG_N_3B] = { 0 }, ng[DIAG_N_3B] = { 0 }, nrc[256] = { 0 }, none = 0;
	uint8_t rq[260];
	hole_n = 0;
	/* 1) 식별자 256개 × 세션 (표에 없는 것, 막힌 것) */
	for (int si = 0; part == 0 && si < 3 && !bad; si++)
		for (int id = 0; id < 256 && !bad; id++) {
			snap_load(&ids[si]);
			id_rand(1);
			snap_save(&idx_);
			rq[0] = 0x3B; rq[1] = (uint8_t)id;
			id_payload((uint8_t)id, rq + 2, 5);
			dcase_init(&c, "", id % 7 == 3 ? 0x7DF : 0x7B1, 120);
			snprintf(c.name, sizeof c.name, "세션 %d 3B %02X", si, id);
			c.req[0] = rq; c.n[0] = (uint16_t)(1 + rnd() % 6); c.nreq = 1;
			d_hole = 4;
			d_slots = id_slots;
			bad += run_case(&c, &idx_, NULL, &hung);
		}
	/* 2) 표에 있는 것: 맞는 길이(가끔 틀린 길이), NV 상태·잠김, 이어서 같은 것을 21 로 읽기 */
	for (int k = 0; part != 0 && k < 44 * (getenv("VS_LONG") ? 20 : 8) && !bad; k++) {
		uint8_t i = (uint8_t)(k % DIAG_N_3B);
		diag_id_info r = diag_id_row(0x3B, i);
		unsigned n = r.len;
		if (r.id == 0xE1) n = rnd() % 8 ? 3 * (1 + rnd() % 11) : 1 + rnd() % 32;
		else if (n == 0) n = 1 + rnd() % 8;
		if (rnd() % 24 == 0) n = n > 1 && (rnd() & 1) ? n - 1 : n + 1;
		int ready = rnd() % 6 != 0;
		snap_load(&ids[r.access == 0x14 || r.access == 0xFF ? 1 + rnd() % 2 : 2]);
		id_rand(ready);
		int locked = rnd() % 10 == 0;
		if (locked) nv_mood(rnd() & 1, 1);
		snap_save(&idx_);
		rq[0] = 0x3B; rq[1] = r.id;
		id_payload(r.id, rq + 2, n);
		uint8_t rd[2] = { 0x21, r.id };
		if (r.id >= 0x91 && r.id <= 0x94) rd[0] = 0x1A;
		dcase_init(&c, "", 0x7B1, ready && !locked ? 380 : 90);
		snprintf(c.name, sizeof c.name, "쓰기 #%d 3B %02X +%u 준비 %d", k, r.id, n, ready);
		c.req[0] = rq; c.n[0] = (uint16_t)(2 + n); c.req[1] = rd; c.n[1] = 2; c.nreq = 2;
		c.fc[0][1] = 0; c.fc[0][2] = 0;
		d_hole = (r.id == 0xC6 ? 1 : 0) | (r.id == 0xC8 ? 2 : 0) | 4;
		d_slots = id_slots;
		bad += run_case(&c, &idx_, NULL, &hung);
		if (!id_first()) { none++; ng[i]++; }
		else if (id_nrc() == 0) ok[i]++;
		else { ng[i]++; nrc[id_nrc()]++; }
	}
	d_hole = 0;
	d_slots = NULL;
	printf("(%.1f s) ", (double)clock() / CLOCKS_PER_SEC);
	printf("3B: 식별자별 긍정(첫 응답)/부정·78 —");
	for (int i = 0; i < (int)DIAG_N_3B; i++) printf(" %02X:%d/%d", diag_id_row(0x3B, (uint8_t)i).id, ok[i], ng[i]);
	printf("\n  부정 응답 부호:");
	for (int i = 0; i < 256; i++) if (nrc[i]) printf(" %02X:%d", i, nrc[i]);
	printf(", 응답 없음 %d, 원본이 스택 찌꺼기를 쓴 바이트 %d\n", none, hole_n);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
}

static void test_id_scan3b(void) { id_write(0); }
static void test_id_write1(void) { id_write(1); }
static void test_id_write2(void) { id_write(2); }
static void test_id_write3(void) { id_write(3); }

/* 뒤처리 단계: 모르는 단계 값, 준비 전, NV 가 바쁨 (함수마다) */
static void test_id_jobs(void)
{
	emu_t *keep;
	id_begin(&keep);
	static const struct { uint16_t addr, st; uint8_t hi; void (*fn)(void); } j[] = {
		{ 0x8506, 0x11A3, 14, diag_job_8506 }, { 0x829C, 0x11A4, 7, diag_job_829c }, { 0x87E6, 0x11A5, 8, diag_job_87e6 },
		{ 0x8433, 0x11A6, 4, diag_job_8433 }, { 0x8349, 0x11A7, 7, diag_job_8349 },
	};
	int bad = 0, loops = 0, n[5] = { 0 }, end[5] = { 0 };
	char ctx[80];
	/* 응답을 만들 수 있는 때(요청을 받아 처리기를 부른 뒤)의 상태를 만든다: 30 01 은 대역이라 응답 없이 돌아온다 */
	static dsnap wait;
	dcase c;
	int hung;
	static const uint8_t r3001[] = { 0x30, 0x01, 0x00 };
	dcase_init(&c, "기다림", 0x7B1, 3); c.req[0] = r3001; c.n[0] = 3; c.nreq = 1;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &ids[1], &wait, &hung));
	printf("  기다림: 2D0E %02X, 2D11 %02X\n", eb(0x2D0E), eb(0x2D11));
	TEST_ASSERT_TRUE(eb(0x2D0E) == 4 && (eb(0x2D11) & 4));
	for (int k = 0; k < 6000 && !bad; k++) {
		int q = (int)(rnd() % 5);
		if (k % 6 == 0) snap_load(&wait);
		id_rand(rnd() % 5 != 0);
		nv_mood(rnd() % 6 != 0, rnd() % 8 == 0);
		for (uint16_t a = 0x11A3; a <= 0x11A7; a++) ew8(a, 0);
		uint8_t s = (uint8_t)(rnd() % 30 ? rnd() % j[q].hi : rnd());
		ew8(j[q].st, s);
		ew8(0x11A8, (uint8_t)(rnd() % 8 ? rnd() % 5 : rnd()));
		if (rnd() % 3) { static const uint8_t g[3][2] = { { 0x04, 0x02 }, { 0x45, 0x0B }, { 0x06, 0x02 } }; int z = (int)(rnd() % 3); ew8(0x2E3C, g[z][0]); ew8(0x2E3D, g[z][1]); }
		for (int i = 0; i < 4; i++) ew8((uint16_t)(0x2E38 + i), (uint8_t)(rnd() % 12));
		ew16(0x2E3F, (uint16_t)(0x2D20 + rnd() % 64)); ew16(0x2E41, (uint16_t)(0x2D20 + rnd() % 64));
		for (uint16_t a = 0x2D20; a < 0x2D80; a++) ew8(a, rnd() % 3 ? (uint8_t)rnd() : (uint8_t)(rnd() % 3));
		snprintf(ctx, sizeof ctx, "뒤처리 #%d F6:%04X 단계 %u", k, j[q].addr, s);
		int nr = eb(0x136A) == 0;
		const ostep os = { 0xF6, j[q].addr, 0 };
		dprep();
		ramw_take();
		tr_whole = 1;
		d_hole = nr && q == 2 ? 4 : 0;
		bad += dop(ctx, &os, 1, j[q].fn, &hung);
		tr_whole = d_hole = 0;
		loops += hung;
		n[q]++;
		end[q] += s != 0 && eb(j[q].st) == 0;
		if (hung || eb(0x2D0E) != 4) snap_load(&wait);
	}
	printf("3B 뒤처리:");
	for (int i = 0; i < 5; i++) printf(" %04X %d(끝남 %d)", j[i].addr, n[i], end[i]);
	printf(" 제자리 루프 %d, 모두 같음\n", loops);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	for (int i = 0; i < 5; i++) TEST_ASSERT_TRUE(end[i] > 20);
}

/* 사양 부호 함수(E0:9833 978C)와 3B E1 의 표 채우기 (F9:A76F), F9:A697 */
static void test_id_funcs(void)
{
	emu_t *keep;
	id_begin(&keep);
	int bad = 0, r0[3] = { 0 }, st[6] = { 0 };
	char ctx[80];
	for (int k = 0; k < 9000 && !bad; k++) {
		emu_regs out;
		id_rand(1);
		nv_mood(rnd() % 6 != 0, 0);
		ew8(0x1380, (uint8_t)(rnd() & 1 ? 9 : rnd() % 10));
		int op = (int)(rnd() % 4);
		if (rnd() & 1) dem_rand_ram();
		snprintf(ctx, sizeof ctx, "부호 #%d 동작 %d", k, op);
		if (op == 0) {
			uint8_t b[3], o[3];
			for (int i = 0; i < 3; i++) { b[i] = (uint8_t)rnd(); ew8((uint16_t)(SCRATCH + i), b[i]); }
			bad += l_call(ctx, 0xE0, 0x9833, SCRATCH, NULL, 0, &out);
			uint8_t r = cfg_code_now(b);
			bad += l_ret(ctx, out.b, r);
			if (r < 3) r0[r]++;
			emu_read_block(e, G(SCRATCH), o, 3);
			if (memcmp(b, o, 3)) { printf("  [%s] 부호: 원본 %02X%02X%02X, C %02X%02X%02X\n", ctx, o[0], o[1], o[2], b[0], b[1], b[2]); bad++; }
		} else if (op == 1) {
			static const uint8_t g[6][3] = { { 0x04, 0x02, 0x01 }, { 0x45, 0x0B, 0x00 }, { 0x03, 0x00, 0x01 }, { 0x06, 0x02, 0x02 }, { 0x46, 0x04, 0x01 }, { 0x05, 0x0F, 0x01 } };
			uint8_t v[3], s = (uint8_t)(rnd() % 10 ? rnd() % 5 : rnd()), c2 = s;
			memcpy(v, g[rnd() % 6], 3);
			if (rnd() % 3 == 0) v[rnd() % 3] = (uint8_t)rnd();
			for (int i = 0; i < 3; i++) ew8((uint16_t)(SCRATCH + i), v[i]);
			ew8(SCRATCH + 8, s);
			static const uint8_t a[2] = { (SCRATCH + 8) >> 8, (SCRATCH + 8) & 0xFF }, b2[2] = { SCRATCH >> 8, SCRATCH & 0xFF };
			(void)b2;
			bad += l_call(ctx, 0xE0, 0x978C, SCRATCH, a, 2, &out);
			cfg_code_change(v, &c2);
			bad += l_ret(ctx, eb(SCRATCH + 8), c2);
			if (c2 < 6) st[c2]++;
		} else if (op == 2) {
			uint8_t b = (uint8_t)(rnd() % 10);
			bad += l_call(ctx, 0xE0, 0x972D, b, NULL, 0, &out);
			bad += l_ret(ctx, out.b, cfg_row_used(b));
		} else {
			uint8_t b = (uint8_t)(rnd() % 3);
			bad += l_call(ctx, 0xF9, 0xA697, b, NULL, 0, &out);
			up_a697(b);
		}
		bad += l_cmp(ctx);
	}
	printf("사양 부호: 지금 부호 0/1/2 = %d/%d/%d, 바꾸기 결과 1–4 = %d %d %d %d 모두 같음\n", r0[0], r0[1], r0[2], st[1], st[2], st[3], st[4]);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(r0[0] > 100 && r0[1] > 20 && r0[2] > 50 && st[1] > 20 && st[2] > 50 && st[3] > 50 && st[4] > 50);
}

/* 3B E1: 각도 ±72, 시간 순서, 개수 1–11 의 경계. 3B E0: 지금 부호를 읽을 수 있을 때와 없을 때 */
static void test_id_e1(void)
{
	emu_t *keep;
	id_begin(&keep);
	int bad = 0, hung, n_ok = 0, n_31 = 0, n_79 = 0;
	dcase c;
	uint8_t rq[64];
	for (int k = 0; k < 900 && !bad; k++) {
		snap_load(&ids[1 + k % 2]);
		mod_rand();
		ew8(0x1332, (uint8_t)rnd()); ew8(0x1333, (uint8_t)rnd());
		snap_save(&idx_);
		int q = rnd() % 10 ? (int)(2 + rnd() % 9) : (int)(1 + rnd() % 11), n = 2 + 3 * q;
		unsigned t = rnd() % 4 ? 1 + rnd() % 60 : 0;
		rq[0] = 0x3B; rq[1] = 0xE1;
		for (int i = 0; i < q; i++) {
			int a = rnd() % 8 ? (int)(rnd() % 145) - 72 : (rnd() & 1 ? 1 : -1) * (int)(71 + rnd() % 4);
			rq[2 + 3 * i] = (uint8_t)(a >> 8); rq[3 + 3 * i] = (uint8_t)a;
			rq[4 + 3 * i] = (uint8_t)(rnd() % 20 ? t : 0);
			t += rnd() % 25 ? 1 + rnd() % 4 : 0;
		}
		if (rnd() % 12 == 0) n += (int)(rnd() % 3) - 1;
		dcase_init(&c, "", 0x7B1, 120);
		snprintf(c.name, sizeof c.name, "E1 #%d %d개 +%d", k, q, n);
		c.req[0] = rq; c.n[0] = (uint16_t)n; c.nreq = 1;
		bad += run_case(&c, &idx_, NULL, &hung);
		n_ok += id_nrc() == 0; n_31 += id_nrc() == 0x31; n_79 += id_nrc() == 0x79;
	}
	int e0[2] = { 0 };
	for (int k = 0; k < 300 && !bad; k++) {
		snap_load(&ids[1 + k % 2]);
		id_rand(1);
		snap_save(&idx_);
		rq[0] = 0x3B; rq[1] = 0xE0;
		id_payload(0xE0, rq + 2, 1);
		dcase_init(&c, "", 0x7B1, 8);
		snprintf(c.name, sizeof c.name, "E0 #%d", k);
		c.req[0] = rq; c.n[0] = 3; c.nreq = 1;
		bad += run_case(&c, &idx_, NULL, &hung);
		if (id_nrc() == 0x22) e0[0]++; else if (id_nrc() == 0x78) e0[1]++;
	}
	printf("3B E0: 22 %d, 78 %d 모두 같음\n", e0[0], e0[1]);
	printf("3B E1: 긍정 %d, 31 %d, 79 %d 모두 같음\n", n_ok, n_31, n_79);
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(n_ok > 100 && n_31 > 100 && n_79 > 30 && e0[0] > 20 && e0[1] > 100);
}

/* 뜻 확인: 쓰고, 전원을 끊었다 켜고, 다시 읽으면 쓴 값이 나온다 */
static void test_id_reset(void)
{
	emu_t *keep;
	id_begin(&keep);
	static const uint8_t w91[] = { 0x3B, 0x91, '9', '5', '7', '6', '0', 'A', '7', '0', '0', '0', 'X' };
	static const uint8_t wd1[] = { 0x3B, 0xD1, 0x04, 0x02 }, wcb[] = { 0x3B, 0xCB, 1, 2, 3, 4, 5 };
	static const uint8_t fa[] = { 0x10, 0xFA }, r91[] = { 0x1A, 0x91 }, r80[] = { 0x1A, 0x80 }, rd1[] = { 0x21, 0xD1 }, rcb[] = { 0x21, 0xCB };
	int bad = 0, hung;
	dcase c;
	snap_load(&ids[2]);
	/* 켤 때 쓰는 타이머 값 */
	nv_timer_regs[0] = emu_read_global(e, 0x46); nv_timer_regs[1] = emu_read_global(e, 0x4D); nv_timer_regs[2] = emu_read_global(e, 0x6E);
	d_slots = id_slots;
	d_hole = 4;
	const uint8_t *w[] = { w91, wd1, wcb };
	static const uint16_t wn[] = { 13, 4, 7 };
	for (int i = 0; i < 3 && !bad; i++) {
		dcase_init(&c, "쓰기", 0x7B1, 390);
		c.req[0] = w[i]; c.n[0] = wn[i]; c.nreq = 1;
		bad += run_case(&c, NULL, NULL, &hung);
		printf("  3B %02X →", w[i][1]);
		for (int k = 0; k < d_nfirst; k++) { printf(" ["); for (int b = 1; b <= (d_first[k][0] & 15) && b < 8; b++) printf("%s%02X", b > 1 ? " " : "", d_first[k][b]); printf("]"); }
		printf("\n");
	}
	d_slots = sys_slots;
	sy_feed = 1;
	if (!bad) bad += sys_run("NV 마무리", 200);
	if (!bad) bad += power_cycle("전원 끊기", 0);
	if (!bad) bad += sys_run("다시 켠 뒤", 300);
	uint8_t got[4][64] = { { 0 } };
	const uint8_t *r[] = { r91, r80, rcb, rd1 };
	if (!bad) bad += sys_req("10 FA", fa, 2) < 0;
	for (int i = 0; i < 4 && !bad; i++) {
		int n = sys_req("다시 읽기", r[i], 2);
		if (n < 0) bad++;
		else memcpy(got[i], sy_rsp, 64);
		printf("  %02X %02X → %d 바이트:", r[i][0], r[i][1], n);
		for (int b = 0; b < n && b < 32; b++) printf(" %02X", got[i][b]);
		if (i < 2) printf("  \"%.*s\"", n - 2 > 0 ? n - 2 : 0, (const char *)got[i] + 2);
		printf("\n");
	}
	d_slots = NULL;
	d_hole = sy_feed = 0;
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_EQUAL_HEX8_ARRAY(w91 + 2, got[0] + 2, 11);
	TEST_ASSERT_EQUAL_HEX8_ARRAY(wcb + 2, got[2] + 2, 5);
}
