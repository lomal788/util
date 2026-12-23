/* 스케줄러(F9:8D04 8D28)와 슬롯 비교 (test_main.c 가 포함한다) */
#include "sched.h"
#include "slots.h"
#include "us.h"

#define SCH_LOOP 0x7E4D28u                    /* F9:8D28: 고리 머리. D = [3557] */
static uint32_t slot_g(int s) { return 0x7E4000u | (sched_addr[s] & 0x3FFFu); }

/* C 쪽 기록용 표: 슬롯이 할 일 대신 번호만 적는다 */
static uint8_t rk[64];
static int rk_n;
#define RK(i) static void rk##i(void) { if (rk_n < 64) rk[rk_n++] = i; } static const sched_call rl##i[] = { { rk##i, 0 }, { 0, 0 } };
RK(0) RK(1) RK(2) RK(3) RK(4) RK(5) RK(6) RK(7) RK(8) RK(9) RK(10) RK(11) RK(12) RK(13) RK(14) RK(15) RK(16) RK(17) RK(18) RK(19) RK(20)
static const sched_call *const rk_table[SCHED_SLOTS + 1] = { rl0, rl1, rl2, rl3, rl4, rl5, rl6, rl7, rl8, rl9, rl10, rl11, rl12, rl13, rl14, rl15, rl16, rl17, rl18, rl19, rl20 };

static int sch_cmp(const char *ctx)
{
	int bad = 0;
	for (int i = 0; i < 16; i++) if (eb((uint16_t)(0x354C + i)) != sched_ram[i]) { printf("  [%s] %04X: C %02X, 원본 %02X\n", ctx, 0x354C + i, sched_ram[i], eb((uint16_t)(0x354C + i))); bad++; }
	if (ew(0x1320) != (sched_tick[0] << 8 | sched_tick[1])) { printf("  [%s] 1320: C %02X%02X, 원본 %04X\n", ctx, sched_tick[0], sched_tick[1], ew(0x1320)); bad++; }
	if (eb(0x1006) != sched_mark[0]) { printf("  [%s] 1006: C %02X, 원본 %02X\n", ctx, sched_mark[0], eb(0x1006)); bad++; }
	return bad;
}
static void sch_from_emu(void)
{
	for (int i = 0; i < 16; i++) sched_ram[i] = eb((uint16_t)(0x354C + i));
	sched_tick[0] = eb(0x1320); sched_tick[1] = eb(0x1321); sched_mark[0] = eb(0x1006);
}

/* 표: FD:7C45 의 슬롯 주소, 슬롯마다 원본이 부르는 함수의 순서, C 함수와 원본 주소의 짝 */
static const struct { void (*fn)(void); uint32_t g; } sch_real[] = {
	{ nv_main, 0x7DBDC9 }, { can_net_supervise, 0x7D1D9D }, { diag_periodic, 0x7DA38D }, { cyc_periodic, 0x7C402C }, { cfg_periodic, 0x7810C2 },
	{ cfg_format_step, 0x79C0B9 }, { dem_periodic, 0x7C3B92 }, { can_net_slot7, 0x7D1DAA }, { can_net_slot8, 0x7D25B5 },
	{ us_main, 0x7909BC }, { us_temp, 0x790BB6 },
	{ adc_read, 0x7D8047 }, { pwr_judge, 0x7E412D }, { pwr_dem_mask, 0x7E4266 }, { adc_start, 0x7D8029 }, { pas_common, 0x7D68D2 }, { pwr_dem, 0x7E42A8 },
	{ slot_8001, 0x7E4001 }, { slot_8012, 0x7E4012 }, { slot_8023, 0x7E4023 }, { warn_slot3, 0x7D3866 }, { pas_slot4, 0x7D69B5 }, { st_slot4, 0x7E43AD },
	{ led_step, 0x7841AD }, { pas_slot13, 0x7D6A26 },
	{ sw_sample, 0x7E02E9 }, { sw_step, 0x7E0389 }, { sw_slot13, 0x7E038E }, { way_slot1, 0x7DF90D }, { way_slot13, 0x7DF949 }, { steer_test, 0x7E6996 }, { turn_slot3, 0x7C8042 },
	{ park_slot5, 0x7E7177 }, { comm_dtc_wait, 0x7D2604 },
	{ cfg_defaults_step, 0x7810D7 }, { cfg_idle, 0x7810C7 },
	{ f6_a832, 0x7DA832 }, { e2_844b, 0x78844B }, { e2_85b9, 0x7885B9 }, { f7_ab55, 0x7DEB55 },
	{ f9_95f0, 0x7E55F0 }, { f8_b516, 0x7E3516 }, { f5_9df5, 0x7D5DF5 }, { f4_9029, 0x7D1029 }, { f7_81b6, 0x7DC1B6 },
	{ snd_tick, 0x7CCB16 }, { snd_slot02, 0x7CCB1B }, { snd_slot3, 0x7CCB24 },
};
static void test_sched_tables(void)
{
	for (int i = 0; i < SCHED_SLOTS; i++) {
		TEST_ASSERT_EQUAL_HEX16(fdw((uint16_t)(0x7C45 + 4 * i)), sched_addr[i]);
		TEST_ASSERT_EQUAL_HEX16(0xF900, fdw((uint16_t)(0x7C47 + 4 * i)));
	}
	emu_t *keep;
	id_begin(&keep);
	int calls = 0;
	for (int s = 0; s <= SCHED_COMMON; s++) {
		char m[40];
		emu_regs r, out;
		size_t n;
		snprintf(m, sizeof m, "슬롯 %d", s);
		/* 슬롯 함수를 한 명령씩 돌리며 만나는 CALL 을 모두 적는다. 부른 함수는 그 자리에서 대역으로 바꿔 바로 돌아온다 */
		uint32_t o[16];
		n = 0;
		emu_get_regs(e, &r);
		r.ccr |= 0x50; r.sp = 0x3F00; r.pc = sched_addr[s]; r.ppage = 0xF9;
		emu_set_regs(e, &r);
		emu_stub_clear(e);
		if (s == 19) ew8(0x355A, 0);
		for (int k = 0; ; k++) {
			TEST_ASSERT_TRUE_MESSAGE(k < 200, m);
			emu_get_regs(e, &out);
			uint32_t g = emu_local_to_global(e, out.pc);
			if (out.ppage == 0xF9 && out.pc >= sched_addr[s] && out.pc < sched_addr[s] + 0x60) {
				uint8_t op = emu_read_global(e, g);
				if (op == 0x0A) break;                     /* RTC */
				if (op == 0x4A) {                          /* CALL opr16a, page */
					uint32_t t = 0x400000u | (uint32_t)emu_read_global(e, g + 3) << 14 | (((uint32_t)emu_read_global(e, g + 1) << 8 | emu_read_global(e, g + 2)) & 0x3FFFu);
					TEST_ASSERT_TRUE(n < 16);
					o[n++] = t;
					TEST_ASSERT_TRUE(emu_stub(e, t, 0));
				}
			}
			TEST_ASSERT_TRUE(emu_step(e) != EMU_HALT);
		}
		size_t k = 0;
		for (const sched_call *c = sched_slots[s]; c->fn; c++) {
			if (!c->orig) continue;
			TEST_ASSERT_TRUE_MESSAGE(k < n, m);
			TEST_ASSERT_EQUAL_HEX32_MESSAGE(o[k], c->orig, m);
			k++;
			int known = c->orig == 0x7D6B19;           /* F5:AB19: 빈 함수 */
			for (unsigned i = 0; i < sizeof sch_real / sizeof sch_real[0]; i++) if (sch_real[i].fn == c->fn) { TEST_ASSERT_EQUAL_HEX32_MESSAGE(sch_real[i].g, c->orig, m); known = 1; }
			TEST_ASSERT_TRUE_MESSAGE(known, m);
		}
		TEST_ASSERT_EQUAL_INT_MESSAGE(s == 19 ? 1 : (int)k, (int)n, m);   /* 19 는 F9:8E09 하나: rom_check_step */
		calls += (int)n;
	}
	printf("슬롯 20개와 공통: 부르는 순서 %d 건 같음\n", calls);
	id_end(keep);
}

/* 고리 한 바퀴를 아무 상태에서나 */
static void sch_stubs(void)
{
	emu_stub_clear(e);
	for (int s = 0; s <= SCHED_COMMON; s++) TEST_ASSERT_TRUE(emu_stub(e, slot_g(s), 0));
}
static void sch_enter(void)
{
	emu_regs r;
	emu_get_regs(e, &r);
	r.ccr |= 0x50; r.sp = 0x3FF0; r.pc = 0x8D28; r.ppage = 0xF9;
	r.a = eb(0x3557); r.b = eb(0x3558);
	emu_set_regs(e, &r);
}
static int sch_round(const char *ctx, int *slot)
{
	emu_regs r;
	size_t n;
	uint32_t total;
	sch_stubs();
	sch_enter();
	emu_mem_trace_range(e, true, 0x44, 0x45);
	int k = 0;
	do { if (emu_step(e) == EMU_HALT || ++k > 400) { printf("  [%s] 고리로 돌아오지 않음\n", ctx); return 1; } emu_get_regs(e, &r); } while (emu_local_to_global(e, r.pc) != SCH_LOOP);
	const emu_mem_access *m = emu_mem_log(e, &n, &total);
	emu_mem_trace(e, false);
	if (n != 2) { printf("  [%s] TCNT 읽기 %u\n", ctx, (unsigned)n); return 1; }
	ext_stub_tcnt_push((uint16_t)(m[0].value << 8 | m[1].value));
	const emu_stub_call *o = emu_stub_log(e, &n, NULL);
	rk_n = 0;
	int s = sched_step(), bad = 0;
	*slot = s;
	if ((int)n != rk_n) bad++;
	for (int i = 0; i < rk_n && i < (int)n; i++) if (o[i].gaddr != slot_g(rk[i])) bad++;
	if (bad) printf("  [%s] 돌린 슬롯이 다름: 원본 %06X(%u건), C %d(%d건)\n", ctx, n ? o[0].gaddr : 0, (unsigned)n, rk_n ? rk[0] : -1, rk_n);
	if (ext_stub_tcnt_left()) { printf("  [%s] TCNT 읽은 수\n", ctx); bad++; }
	return bad + sch_cmp(ctx);
}
static void test_sched_random(void)
{
	emu_t *keep;
	id_begin(&keep);
	ext_stub_reset();
	sched_table = rk_table;
	int bad = 0, cnt[20] = { 0 }, ffff = 0;
	char ctx[48];
	for (int k = 0; k < 60000 && !bad; k++) {
		int s = 0;
		if (k % 3 == 0) {
			for (uint16_t a = 0x354C; a <= 0x355B; a++) ew8(a, (uint8_t)rnd());
			/* 앞 묶음이 끝나 있고 아직 때가 안 된 경우를 넉넉히 섞는다: 그래야 뒤 묶음과 쉬는 슬롯까지 간다 */
			for (uint16_t a = 0x3551; a <= 0x3553; a++) ew8(a, (uint8_t)(rnd() % 10 ? (rnd() % 3 ? 4 : rnd() % 6) : rnd()));
			static const uint8_t lim[] = { 20, 10, 4 };
			for (uint16_t a = 0x3554; a <= 0x3556; a++) ew8(a, (uint8_t)(rnd() % 10 ? (rnd() % 3 ? rnd() % lim[a - 0x3554] : rnd() % 23) : rnd()));
			ew16(0x1320, (uint16_t)(rnd() % 8 ? rnd() : 0xFFFC + rnd() % 4));
			ew8(0x1006, (uint8_t)rnd());
		}
		/* TCNT: 다음 틱 시각 앞뒤. 읽기까지 몇 사이클 걸리므로 둘레를 넓게 잡는다 */
		static const int16_t d[] = { 0, -1, 1, 2, -2, 2499, 2500, 2501, -2500, 1200 };
		set_tcnt((uint16_t)(ew(0x3557) - (rnd() % 4 ? d[rnd() % 10] : (int)rnd())));
		snprintf(ctx, sizeof ctx, "고리 #%d", k);
		sch_from_emu();
		bad += sch_round(ctx, &s);
		cnt[s]++;
		ffff += ew(0x1320) == 0xFFFF;
	}
	printf("스케줄러 고리: 60000 바퀴 같음. 슬롯마다");
	for (int i = 0; i < 20; i++) printf(" %d", cnt[i]);
	printf(", 틱 계수 FFFF %d\n", ffff);
	/* 시작 앞부분 8D04: [1006] 과 첫 틱 시각 */
	for (int k = 0; k < 40 && !bad; k++) {
		emu_regs r;
		size_t n;
		emu_stub_clear(e);
		emu_stub(e, 0x7E4F0F, 0); emu_stub(e, 0x7E4F0E, 0);
		ew8(0x1006, (uint8_t)(k & 1 ? rnd() : 0));
		sch_from_emu();
		emu_get_regs(e, &r);
		r.ccr |= 0x50; r.sp = 0x3FF0; r.pc = 0x8D04; r.ppage = 0xF9;
		emu_set_regs(e, &r);
		emu_mem_trace_range(e, true, 0x44, 0x45);
		do { emu_step(e); emu_get_regs(e, &r); } while (emu_local_to_global(e, r.pc) != SCH_LOOP);
		const emu_mem_access *m = emu_mem_log(e, &n, NULL);
		ext_stub_tcnt_push((uint16_t)(m[0].value << 8 | m[1].value));
		emu_mem_trace(e, false);
		sched_boot();
		sched_start();
		bad += sch_cmp("시작 8D04");
	}
	sched_table = sched_slots;
	ext_stub_reset();
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	for (int i = 0; i < 20; i++) TEST_ASSERT_TRUE(cnt[i] > 100);
	TEST_ASSERT_TRUE(ffff > 100);
}

/* ------------------------------------------------------------ 슬롯 19: 프로그램 ROM 검사 (원본 F9:8E09 ↔ rom_check.c)
 * C 는 hal_rom_* 로 에뮬레이터의 P-Flash 를 읽는다. 그래서 원본 ROM 을 깨뜨리면 양쪽이 같은 깨진 ROM 을 본다. */
#include "rom_check.h"

#define ROM_TAB 0x7F4000u                     /* FD:4000 검사 표 */
#define ROM_END 154                           /* 표의 끝 표시 자리 */
static uint8_t rom_tab_o[264];
static uint32_t rom_g(uint8_t page, uint16_t a)
{
	if (a < 0x4000) return G(a);
	if (a < 0x8000) return 0x7F4000u | (a & 0x3FFFu);
	if (a >= 0xC000) return 0x7FC000u | (a & 0x3FFFu);
	return 0x400000u | (uint32_t)page << 14 | (a & 0x3FFFu);
}
static bool rom_from_emu(uint8_t page, uint16_t addr, void *buf, uint16_t len)
{
	for (uint16_t i = 0; i < len; i++) ((uint8_t *)buf)[i] = emu_read_global(e, rom_g(page, (uint16_t)(addr + i)));
	return true;
}
static void rom_hook(void)
{
	emu_read_block(e, ROM_TAB, rom_tab_o, sizeof rom_tab_o);
	hal_pc_rom_set(rom_tab_o, sizeof rom_tab_o, rom_from_emu);
}
/* 이 상태의 한 조각이 4000 아래(RAM·레지스터)를 읽는가: 표가 깨졌거나 자리가 어긋난 때만 생긴다. 레지스터 읽기는 견주지 않는다 */
static int rom_low(void)
{
	const uint8_t *t = rom_tab_o + eb(0x3559);
	if (eb(0x355A) == 0xFF || (t[0] != 1 && t[0] != 0x81)) return 0;
	if (t[0] == 0x81) t += 2;
	uint32_t st = (uint16_t)((t[1] << 8 | t[2]) + ((eb(0x355A) & 0x7F) << 10)), n = (uint16_t)((t[3] << 8 | t[4]) - st);
	if (n > 0x400) n = 0x400;
	return n && (st < 0x4000 || st + n > 0x10000);
}
static void rom_dem_open(void)               /* 이벤트 41 의 번호·상태가 DEM RAM 에 드러나게 */
{
	ew8(0x2118, 1);
	for (uint16_t a = 0; a < 4; a++) ew8((uint16_t)(0x2108 + a), 0xFF);
}
static int rom_one(const char *ctx)          /* F9:90CD 한 번 */
{
	emu_regs out;
	int bad = l_call(ctx, 0xF9, 0x90CD, 0, NULL, 0, &out);
	sched_slots[19][0].fn();
	return bad + l_cmp(ctx);
}
/* 처음부터 이벤트 41 을 보고할 때까지. 몇 번째에 보고했는지를 돌려준다(원본과 C 가 매번 같은 RAM 이므로 같은 번째다) */
static int rt_seen;
static int rom_turn(const char *ctx, int *bad, int *fault)
{
	for (uint16_t a = 0x3559; a <= 0x355B; a++) ew8(a, 0);
	rom_dem_open();
	for (uint16_t a = 0; a < 3; a++) ew8((uint16_t)(0x225F + 3 * 0x41 + a), 0);
	for (int k = 1; k <= 1200 && !*bad; k++) {
		if (rom_low()) return -1;
		*bad += rom_one(ctx);
		if (eb(0x3559) == 0 && eb(0x355A) == 0) { *fault = (eb(0x225F + 3 * 0x41 + 2) & 4) != 0; if (!rt_seen++) printf("  행 41 한 번 보고 뒤: %02X %02X %02X\n", eb(0x2322), eb(0x2323), eb(0x2324)); return k; }
	}
	return 0;
}
static void test_rom_step(void)
{
	emu_t *keep;
	char ctx[64];
	int bad = 0, rep = 0, low = 0, odd = 0, n1 = 0, f = 0;
	id_begin(&keep);
	hal_pc_reset();
	nv_load();
	rom_hook();
	/* 합 계산: 길이 0–1024, 바이트마다 하는 계산과 */
	for (int k = 0; k < 3000; k++) {
		static uint8_t b[1024];
		uint16_t n = (uint16_t)(k < 1025 ? k : (int)(rnd() % 1025));
		for (int i = 0; i < 1024; i++) b[i] = (uint8_t)rnd();
		uint8_t x = (uint8_t)rnd(), y = x;
		for (uint16_t i = 0; i < n; i++) x = (uint8_t)((x << 1 | x >> 7) ^ b[i]);
		rom_check_sum(&y, b, n);
		TEST_ASSERT_EQUAL_HEX8(x, y);
	}
	/* 아무 상태에서 한 조각 */
	for (int k = 0; k < 2500 && !bad; k++) {
		snap_load(&ids[k % 3]);
		ew8(0x3559, (uint8_t)(rnd() % 4 ? 7 * (rnd() % 23) : rnd()));
		ew8(0x355A, (uint8_t)(rnd() % 5 ? rnd() % 20 : rnd() % 2 ? rnd() : 0xFD + rnd() % 3));
		ew8(0x355B, (uint8_t)(rnd() % 2 ? 0 : rnd()));
		rom_dem_open();
		for (uint16_t a = 0; a < 6; a++) ew8((uint16_t)(0x225F + 3 * 0x40 + a), (uint8_t)(a % 3 == 2 ? rnd() & 0x6F : rnd() % 5));
		if (rom_low()) { low++; continue; }
		odd += eb(0x3559) % 7 != 0;
		n1 += rom_tab_o[eb(0x3559)] == 1;
		snprintf(ctx, sizeof ctx, "슬롯 19 #%d (%02X %02X %02X)", k, eb(0x3559), eb(0x355A), eb(0x355B));
		if (k % 5 == 0) {                          /* F9:8E09 를 바로: 돌려주는 값까지 */
			emu_regs out;
			bad += l_call(ctx, 0xF9, 0x8E09, 0, NULL, 0, &out);
			uint8_t c = rom_check_step();
			bad += l_ret(ctx, out.b, c) + l_cmp(ctx);
			continue;
		}
		bad += rom_one(ctx);
		rep += eb(0x355A) == 0 && eb(0x3559) == 0;
	}
	printf("ROM 검사 한 조각: 무작위 %d회 같음 (보고 %d, 어긋난 자리 %d, 종류 01 %d, 4000 아래를 읽어 뺀 것 %d)\n", 2500 - low, rep, odd, n1, low);
	/* 정상 ROM 한 바퀴 */
	int t = rom_turn("정상 ROM", &bad, &f);
	printf("  정상 ROM: %d 번째에 보고, 고장 %d\n", t, f);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_EQUAL_INT(304, t);
	TEST_ASSERT_EQUAL_INT(0, f);
	/* 검사 구역의 한 바이트를 깨뜨림 */
	int fault = 0;
	for (int k = 0; k < 14 && !bad; k++) {
		const uint8_t *en = rom_tab_o + 7 * (k < 4 ? k : rnd() % 22);
		uint16_t a = (uint16_t)((en[3] << 8 | en[4]) + rnd() % (((unsigned)en[5] << 8 | en[6]) - ((unsigned)en[3] << 8 | en[4])));
		if (k == 1) a = (uint16_t)(en[3] << 8 | en[4]);                /* 구역의 처음과 마지막 바이트 */
		if (k == 2) a = (uint16_t)((en[5] << 8 | en[6]) - 1);
		uint32_t g = rom_g(en[2], a);
		if ((g >= 0x7E4E09 && g < 0x7E50FC) || (g >= 0x7FCFE7 && g < 0x7FD018) || g >> 14 == 0x7C0000 >> 14) { k--; continue; }   /* 검사하는 코드와 DEM 자신은 뺀다 */
		uint8_t v = emu_read_global(e, g), x = (uint8_t)(1u << rnd() % 8);
		emu_write_global(e, g, v ^ x);
		snprintf(ctx, sizeof ctx, "%06X %02X→%02X", g, v, v ^ x);
		t = rom_turn(ctx, &bad, &f);
		if (t != 304 || !f) { printf("  [%s] %d 번째, 고장 %d\n", ctx, t, f); bad++; }
		fault += f;
		emu_write_global(e, g, v);
	}
	printf("  구역 안 한 바이트 깨짐 %d 곳: 모두 304 번째에 고장 보고\n", fault);
	/* 표의 한 바이트를 깨뜨림 (종류·쪽·시작·끝·끝 표시·기대값) */
	int tn = 0, tl = 0, tmin = 9999, tmax = 0;
	static const uint8_t fix[] = { 0, 1, 7, ROM_END, ROM_END + 1, 145, 146 };
	for (int k = 0; k < 20 && !bad; k++) {
		uint8_t o = k < (int)sizeof fix ? fix[k] : (uint8_t)(rnd() % (ROM_END + 2)), v = rom_tab_o[o];
		emu_write_global(e, ROM_TAB + o, (uint8_t)(v ^ 1u << rnd() % 8));
		rom_hook();
		snprintf(ctx, sizeof ctx, "표 %u %02X→%02X", o, v, rom_tab_o[o]);
		t = rom_turn(ctx, &bad, &f);
		if (t < 0) tl++;
		else { tn++; if (t < tmin) tmin = t; if (t > tmax) tmax = t; if (!t || f != (o % 7 != 1 || o > ROM_END)) printf("  [%s] %d 번째, 고장 %d (합이 우연히 같음, 원본도 같다)\n", ctx, t, f); }
		emu_write_global(e, ROM_TAB + o, v);
	}
	printf("  표 한 바이트 깨짐 %d 가지: 보고한 때 같음 (%d–%d 번째, 4000 아래를 읽어 뺀 것 %d)\n", tn, tmin, tmax, tl);
	/* 쪽 없는 5바이트 항목(종류 01)으로 만든 표 */
	static const uint8_t t01[] = { 0x01, 0x40, 0xB8, 0x4B, 0x00, 0x01, 0xC0, 0x00, 0xC4, 0x00, 0x81, 0x01, 0xE3, 0x80, 0x00, 0x84, 0x01, 0x00, 0x5A };
	uint8_t old[sizeof t01];
	emu_read_block(e, ROM_TAB, old, sizeof old);
	emu_write_block(e, ROM_TAB, t01, sizeof t01);
	rom_hook();
	t = rom_turn("종류 01", &bad, &f);
	emu_write_block(e, ROM_TAB, old, sizeof old);
	printf("  종류 01 항목이 든 표: %d 번째\n", t);
	TEST_ASSERT_EQUAL_INT(3 + 1 + 2, t);
	hal_pc_reset();
	id_end(keep);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(rep > 100 && n1 > 5 && tn >= 12);
}

/* 원본 전체를 전원 켬부터 돌리며, 고리에 올 때마다 읽은 TCNT 를 C 에 넣고 같은 슬롯을 고르는지 본다.
 * 슬롯 19 는 C 의 진짜 ROM 검사를 돌린다. 이벤트 41 을 보고한 바퀴·틱·상태를 양쪽에서 적어 견준다. */
#define SR_TICKS 1200
typedef struct { long round; uint16_t tick; uint8_t bad; } rep41;
static rep41 ro[400], rc[400];
static int ro_n, rc_n;
static long sr_round;

static void dem_sync(void)                   /* DEM RAM 만 원본 → C */
{
	uint8_t b[4096];
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (m->addr < 0x20CE || m->addr > 0x2384) continue;
		emu_read_block(e, G(m->addr), b, m->size);
		entry_from_bytes(m, b);
	}
}
static int dem_diff(const char *ctx)
{
	uint8_t c[4096], o[4096];
	int bad = 0;
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (m->addr < 0x20CE || m->addr > 0x2384) continue;
		emu_read_block(e, G(m->addr), o, m->size);
		entry_to_bytes(m, c);
		for (unsigned k = 0; k < m->size; k++) if (c[k] != o[k]) { printf("  [%s] DEM %04X: C %02X, 원본 %02X\n", ctx, m->addr + k, c[k], o[k]); bad++; }
	}
	return bad;
}
static void rom19(void)
{
	uint8_t *s = &sched_ram[13], done;
	uint8_t was[3] = { s[0], s[1], s[2] };
	rk19();
	/* 보고 직전의 [355B] 를 알려고 같은 조각을 미리 한 번 해 보고 되돌린다 */
	done = s[1] != 0xFF && rom_check_step();
	uint8_t sum = s[2];
	memcpy(s, was, 3);
	sched_slots[19][0].fn();
	if (done && rc_n < 400) rc[rc_n++] = (rep41){ sr_round, (uint16_t)(sched_tick[0] << 8 | sched_tick[1]), sum != 0 };
}
static const sched_call rl19r[] = { { rom19, 0 }, { 0, 0 } };

static void sched_run_case(const char *name, uint32_t broken)
{
	emu_t *keep = e;
	const sched_call *tab[SCHED_SLOTS + 1];
	memcpy(tab, rk_table, sizeof tab);
	tab[19] = rl19r;
	e = emu_create(pf, df);
	emu_atd_set(e, 0, 0x940);                  /* AN0: [34FD] = 9A → [34FB] = 2 전압 정상. 아니면 F9:8266 이 DEM 마스크 0004 0000 을 꺼서 행 41 이 기록되지 않는다 */
	emu_atd_set(e, 2, 0x7D0);                  /* AN2: [34FA] = 2 */
	if (broken) emu_write_global(e, broken, (uint8_t)(emu_read_global(e, broken) ^ 0x10));
	nv_run_to(SCH_LOOP);
	hal_pc_reset();
	ext_stub_reset();
	rom_hook();
	sched_table = tab;
	c_from_emu();
	int bad = 0, cnt[20] = { 0 }, first[24], nf = 0, late = 0, of = -1, cf = -1;   /* of, cf: 행 41 이 처음 고장(b2)이 된 틱 */
	uint8_t mx4 = 0;
	uint16_t t0 = ew(0x1320);
	ro_n = rc_n = 0;
	sr_round = 0;
	while (!bad && (uint16_t)(ew(0x1320) - t0) < SR_TICKS) {
		size_t n, at = 0;
		const emu_mem_access *m = NULL;
		emu_regs r;
		char ctx[64];
		int hit = 0;
		snprintf(ctx, sizeof ctx, "%s 바퀴 %ld 틱 %u", name, sr_round, ew(0x1320));
		if (eb(0x3550) == 2) dem_sync();       /* 다음 쉬는 슬롯이 19 */
		emu_mem_trace_range(e, true, 0x44, 0x45);
		do {
			if (emu_step(e) == EMU_HALT) { printf("  멈춤 %s\n", emu_halt_reason(e)); bad++; break; }
			emu_get_regs(e, &r);
			hit = r.ppage == 0xF9 && r.pc == 0x8D28;
			/* 고리 머리에서 인터럽트가 끼어들었다 돌아온 것은 한 바퀴가 아니다. 인터럽트도 TCNT 를 읽으므로 고리의 읽기를 고른다 */
			if (hit) {
				m = emu_mem_log(e, &n, NULL);
				for (at = 0; at < n && m[at].pc != SCH_LOOP; at++) {}
				hit = at < n;
			}
			if (r.ppage == 0xF0 && r.pc == 0xBC28 && r.b == 0x41 && ro_n < 400)   /* 스택: 쪽, 돌아갈 주소, 상태 */
				ro[ro_n++] = (rep41){ sr_round, ew(0x1320), eb((uint16_t)(r.sp + 3)) != 0 };
		} while (!hit);
		if (bad) break;
		if (at + 1 >= n || m[at + 1].pc != SCH_LOOP) { printf("  [%s] TCNT 기록이 없음\n", ctx); bad++; break; }
		ext_stub_tcnt_push((uint16_t)(m[at].value << 8 | m[at + 1].value));
		rk_n = 0;
		int s = sched_step();
		bad += sch_cmp(ctx);
		if (s == 19) bad += dem_diff(ctx);
		if (nf < 24) first[nf++] = s;
		cnt[s]++; sr_round++;
		if (of < 0 && (eb(0x2324) & 4)) of = ew(0x1320);
		if (eb(0x3556) > mx4) mx4 = eb(0x3556);
		late += s < 4 && (uint16_t)(ew(0x3557) - ((unsigned)emu_read_global(e, 0x44) << 8 | emu_read_global(e, 0x45))) > 2500;
	}
	emu_mem_trace(e, false);
	printf("%s, 원본 전체 %d 틱: %ld 바퀴 모두 같은 슬롯. 처음", name, SR_TICKS, sr_round);
	for (int i = 0; i < nf; i++) printf(" %d", first[i]);
	printf("\n  슬롯마다");
	for (int i = 0; i < 20; i++) printf(" %d", cnt[i]);
	printf(" | 공통+앞 슬롯이 5 ms 를 넘긴 틱 %d, [3556] 가장 큼 %u\n", late, mx4);
	printf("  이벤트 41: 원본 %d 번, C %d 번. 틱/상태", ro_n, rc_n);
	for (int i = 0; i < ro_n && i < 8; i++) printf(" %u/%u", ro[i].tick, ro[i].bad);
	printf(" … 끝난 뒤 원본 행 41 상태 %02X, 마스크 %04X%04X\n", eb(0x225F + 3 * 0x41 + 2), ew(0x2108), ew(0x210A));
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_EQUAL_INT(SR_TICKS, cnt[0] + cnt[1] + cnt[2] + cnt[3]);
	TEST_ASSERT_EQUAL_INT(ro_n, rc_n);
	TEST_ASSERT_TRUE(ro_n > 60);
	for (int i = 0; i < ro_n; i++) {
		TEST_ASSERT_TRUE(ro[i].round == rc[i].round && ro[i].tick == rc[i].tick);
		TEST_ASSERT_EQUAL_UINT8(broken != 0, ro[i].bad);
		TEST_ASSERT_EQUAL_UINT8(ro[i].bad, rc[i].bad);
	}
	uint8_t want41 = eb(0x225F + 3 * 0x41 + 2);

	/* 같은 ROM 을 C 가 자기 시계(spas_tick 1 ms)로 돌 때 보고하는 틱. 원본과 바퀴 수가 아니라 시간을 견준다 */
	sched_table = sched_slots;
	hal_pc_reset();
	memcpy(hal_pc_nv_image(), df, HAL_NV_SIZE);
	ext_stub_reset();
	rom_hook();
	cold_boot();
	spas_start();
	sched_step();
	hal_pc_advance_us(2);
	static int ct[400];
	int k = 0;
	for (uint32_t ms = 0; ms < SR_TICKS * 5u && k < ro_n; ms++) {
		uint8_t p = sched_ram[13];
		spas_tick(hal_tick_ms());
		hal_pc_advance_ms(1);
		if (cf < 0 && (dem_ram[0x2324 - DEM_RAM_LO] & 4)) cf = sched_tick[0] << 8 | sched_tick[1];
		if (sched_ram[13] >= p) continue;       /* 표 자리가 처음으로 돌아갔다 = 보고했다 */
		ct[k] = sched_tick[0] << 8 | sched_tick[1];
		k++;
	}
	printf("  C 가 자기 시계로: 보고 %d 번, 행 41 상태 %02X | 처음 고장이 된 틱: 원본 %d, C %d\n", k, dem_ram[0x225F + 3 * 0x41 + 2 - DEM_RAM_LO], of, cf);
	printf("  C 보고 틱"); for (int i = 0; i < 8; i++) printf(" %d", ct[i]); printf(" … 마지막 %d, 원본 마지막 %d\n", ct[k - 1], ro[ro_n - 1].tick);
	ext_stub_reset();
	hal_pc_reset();
	emu_destroy(e);
	e = keep;
	/* 처음 보고·처음 고장은 같은 틱(±1), 한 바퀴 주기는 4 % 안. 원본의 쉬는 슬롯 속도는 다른 슬롯이 쓴 시간에 따라 조금 달라진다 */
	double po = (double)(ro[ro_n - 1].tick - ro[0].tick) / (ro_n - 1), pc = (double)(ct[k - 1] - ct[0]) / (k - 1);
	printf("  한 바퀴: 원본 %.2f 틱, C %.2f 틱\n", po, pc);
	TEST_ASSERT_TRUE(k > 60 && pc > po * 0.96 && pc < po * 1.04);
	TEST_ASSERT_INT_WITHIN(1, ro[0].tick, ct[0]);
	if (broken) { TEST_ASSERT_TRUE(of > 0 && cf > 0); TEST_ASSERT_INT_WITHIN(1, of, cf); }
	else TEST_ASSERT_TRUE(of < 0 && cf < 0);
	TEST_ASSERT_EQUAL_HEX8(want41, dem_ram[0x225F + 3 * 0x41 + 2 - DEM_RAM_LO]);
}
static void test_sched_run(void) { sched_run_case("정상 ROM", 0); }
static void test_sched_run_bad(void) { sched_run_case("한 바이트 깨진 ROM", 0x7C1E30); }   /* F0:9E30, 쓰지 않는 FF 채움 */

/* 공통의 앞부분: COP·PE2 */
static void test_sched_inline(void)
{
	emu_t *keep;
	id_begin(&keep);
	hal_pc_reset();
	slot_pe2 = (uint8_t)(emu_port_output(e, 0x08) >> 2 & 1);
	for (int k = 0; k < 40; k++) {
		emu_regs r, out;
		size_t n;
		emu_get_regs(e, &r);
		r.ccr |= 0x50; r.sp = 0x3F00;
		emu_stub_clear(e);
		for (const sched_call *c = sched_slots[SCHED_COMMON]; c->fn; c++) if (c->orig) emu_stub(e, c->orig, 0);
		emu_mem_trace_range(e, true, 0x3F, 0x3F);
		TEST_ASSERT_EQUAL_INT(EMU_CALL_RETURNED, emu_call(e, 0xF9, 0x8FC4, true, &r, NULL, 0, &out, 100000));
		const emu_mem_access *m = emu_mem_log(e, &n, NULL);
		TEST_ASSERT_EQUAL_INT(2, n);
		TEST_ASSERT_TRUE(m[0].value == 0x55 && m[1].value == 0xAA);
		emu_mem_trace(e, false);
		hal_pc_advance_ms(5);
		sched_slots[SCHED_COMMON][0].fn();
		TEST_ASSERT_EQUAL_UINT32(hal_tick_ms(), hal_pc_wdt_last_kick_ms());
		TEST_ASSERT_EQUAL_INT(emu_port_output(e, 0x08) >> 2 & 1, hal_pc_dout_get(HAL_OUT_TICK));
	}
	printf("공통 앞부분 40회 같음\n");
	id_end(keep);
}

/* 전원을 켠 뒤 시작 코드(FF:8F40)가 채운 RAM ↔ C 정적 변수의 처음 값. 다른 시험은 원본 RAM 을 C 로 옮겨 와서 이 차이를 못 본다 */
static void test_cold_ram(void)
{
	emu_t *keep = e;
	e = emu_create(pf, df);
	nv_run_to(0x7E4D04);
	int bad = 0, bytes = 0;
	size_t n = 0;
	for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) {
		const can_ram_entry *m = &can_ram_map[i];
		for (unsigned k = 0; k < m->size; k++) {
			uint8_t o = emu_read_global(e, G(m->addr + k)), c = cold_img[n + k];
			bytes++;
			if (c == o) continue;
			printf("  처음 값 %s %04X: C %02X, 원본 %02X\n", m->name, m->addr + k, c, o);
			bad++;
		}
	}
	printf("전원 켬 처음 값: %d 바이트 견줌\n", bytes);
	emu_destroy(e);
	e = keep;
	TEST_ASSERT_EQUAL_INT(0, bad);
}
