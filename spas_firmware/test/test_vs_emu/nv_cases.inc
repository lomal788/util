/* 비휘발 저장·사양 값·DTC 서비스 비교 (test_main.c 가 포함한다)
 *
 * 로컬 RAM 은 다른 시험처럼 can_ram_map 으로 맞추고, 글로벌 RAM(0F:AEC9–BB36)과 D-Flash 32 KiB 는 nv_load 로 한 번 맞춘 뒤
 * 양쪽이 나란히 바꿔 가게 두고 비교한다. Flash 명령은 종류·주소·값·순서까지 비교한다. */

#define NVB 0x3D80u                      /* nv_read/nv_write 바깥 버퍼 자리 (192바이트까지) */
static size_t nv_evt0;
static uint32_t nv_erases, nv_programs;
static uint8_t nv_tmpd[HAL_NV_SIZE];

static void nv_load(void)
{
	emu_read_block(e, 0x100000u, hal_pc_nv_image(), HAL_NV_SIZE);
	emu_read_block(e, 0x0F0000u + NV_G_LO, nv_g, sizeof nv_g);
	hal_pc_nv_log_clear();
	emu_nv_log(e, &nv_evt0);
	hal_pc_nv_set_state(emu_read_global(e, 0x106) & 0x80 ? HAL_NV_OK : HAL_NV_BUSY);
}

static int nv_diff(const char *ctx, int full)
{
	int bad = 0;
	size_t n;
	uint32_t cn2;
	const emu_nv_event *ev = emu_nv_log(e, &n);
	const hal_pc_nv_op *op = hal_pc_nv_log(&cn2);
	uint32_t k = 0;
	if (n < 4096) {
		for (size_t i = nv_evt0; i < n; i++) {
			if (ev[i].cmd == 0x14) continue;               /* EEE 끄기: hal_nv_init 안쪽 */
			uint8_t d[8] = { 0 };
			for (int w = 0; w < ev[i].nwords && w < 4; w++) { d[2 * w] = (uint8_t)(ev[i].data[w] >> 8); d[2 * w + 1] = (uint8_t)ev[i].data[w]; }
			if (k >= cn2 || op[k].cmd != ev[i].cmd || op[k].addr != (uint16_t)(ev[i].addr - 0x100000u) ||
			    op[k].len != (ev[i].cmd == 0x11 ? 2 * ev[i].nwords : 0) || memcmp(op[k].data, d, 8)) {
				printf("  [%s] Flash 명령 %u: 원본 %02X %04X %d워드 %04X, C %02X %04X %d바이트\n", ctx, k, ev[i].cmd, (unsigned)(ev[i].addr & 0xFFFF),
				       ev[i].nwords, ev[i].data[0], k < cn2 ? op[k].cmd : 0, k < cn2 ? op[k].addr : 0, k < cn2 ? op[k].len : 0);
				bad++;
				break;
			}
			k++;
			if (ev[i].cmd == 0x12) nv_erases++; else nv_programs++;
		}
		if (!bad && k != cn2) { printf("  [%s] Flash 명령 수: 원본 %u, C %u\n", ctx, k, cn2); bad++; }
	} else full = 1;
	if (full || cn2 != 0) {
		emu_read_block(e, 0x100000u, nv_tmpd, HAL_NV_SIZE);
		for (unsigned i = 0; i < HAL_NV_SIZE; i++)
			if (nv_tmpd[i] != hal_pc_nv_image()[i]) {
				printf("  [%s] D-Flash %04X: 원본 %02X, C %02X\n", ctx, i, nv_tmpd[i], hal_pc_nv_image()[i]);
				bad++;
				break;
			}
	}
	nv_evt0 = n;
	hal_pc_nv_log_clear();
	if (full || nv_g_touched) {
		static uint8_t g[sizeof nv_g];
		nv_g_touched = 0;
		emu_read_block(e, 0x0F0000u + NV_G_LO, g, sizeof g);
		for (unsigned i = 0; i < sizeof g; i++)
			if (g[i] != nv_g[i]) { printf("  [%s] 글로벌 RAM %04X: 원본 %02X, C %02X\n", ctx, NV_G_LO + i, g[i], nv_g[i]); bad++; break; }
	}
	return bad;
}

static void test_nv_tables(void)
{
	for (unsigned i = 0; i < sizeof nv_tab_rom; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(NV_TAB_BASE + i))[0], nv_tab_rom[i]);
	for (unsigned i = 0; i < sizeof nv_crc_rom; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(NV_CRC_BASE + i))[0], nv_crc_rom[i]);
	for (unsigned i = 0; i < sizeof cfg_rom; i++) TEST_ASSERT_EQUAL_HEX8(fd((uint16_t)(CFG_ROM_BASE + i))[0], cfg_rom[i]);
	TEST_ASSERT_EQUAL_HEX16(0x0010, fdw(0x7BC6));             /* D-Flash 페이지 영역 바탕 00100600 */
	TEST_ASSERT_EQUAL_HEX16(0x0600, fdw(0x7BC8));
	uint16_t ram = NV_IMG_LO;
	for (uint8_t b = 0; b < NV_BLOCKS; b++) {
		TEST_ASSERT_EQUAL_HEX16(ram, nt16(NVT_RAM, b));       /* 영상은 빈틈없이 이어진다 */
		ram = (uint16_t)(ram + nt16(NVT_LEN, b));
		TEST_ASSERT_EQUAL_HEX32(0, (uint32_t)nt16(0x7468, b) << 16 | nt16(0x746A, b));   /* 처음 값 ROM 없음 */
		TEST_ASSERT_EQUAL_HEX32(0, (uint32_t)nt16(0x7470, b) << 16 | nt16(0x7472, b));   /* 완료 콜백 없음 */
		uint32_t cb = fdp((uint16_t)(0x746C + 23 * b));
		TEST_ASSERT_TRUE(b == 2 || b == 3 ? cb == 0 : cb == 0x7DB6AF);
	}
	TEST_ASSERT_EQUAL_HEX16(NV_IMG_HI, ram);
}

/* 메모리 기록 없이 부를 때의 대응표 밖 쓰기 검사: 부르기 앞뒤의 RAM 을 통째로 견준다 */
#define RAMW_LO 0x0F8000u
#define RAMW_HI (G(NVB))
static uint8_t ramw[RAMW_HI - RAMW_LO];
static uint8_t ramw_map[RAMW_HI - RAMW_LO];   /* 1 = 대응표에 있음·보지 않음 */
static void ramw_take(void)
{
	emu_read_block(e, RAMW_LO, ramw, sizeof ramw);
	if (ramw_map[NV_G_LO - 0x8000u]) return;
	memset(ramw_map + (NV_G_LO - 0x8000u), 1, NV_G_HI - NV_G_LO);
	for (unsigned k = 0; k < can_ram_map_n; k++) memset(ramw_map + (G(can_ram_map[k].addr) - RAMW_LO), 1, can_ram_map[k].size);
	memset(ramw_map + (G(0x371A) - RAMW_LO), 1, 6);      /* after_ocall 이 빼는 것과 같다: 하드웨어 포인터, 인터럽트 잠금 계수 */
	memset(ramw_map + (G(0x372C) - RAMW_LO), 1, 2);
	memset(ramw_map + (G(0x3384) - RAMW_LO), 1, 3);
}
static int ramw_diff(const char *ctx)
{
	int bad = 0;
	for (uint32_t i = 0; i < sizeof ramw; i++) {
		if (ramw_map[i]) continue;
		uint8_t v = emu_read_global(e, RAMW_LO + i);
		if (v != ramw[i] && bad++ < 4) printf("  [%s] 대응표 밖 쓰기 글로벌 %06X: %02X → %02X\n", ctx, RAMW_LO + i, ramw[i], v);
	}
	return bad;
}

/* 원본을 전원 켬에서 앱 초기화(F9:8F0F) 바로 앞까지 돌린다 */
static void nv_run_to(uint32_t g)
{
	emu_regs r;
	for (uint32_t i = 0; i < 60000000u; i++) {
		emu_get_regs(e, &r);
		if (emu_local_to_global(e, r.pc) == g) return;
		if (emu_step(e) == EMU_HALT) break;
	}
	TEST_FAIL_MESSAGE("원본이 정한 자리에 오지 않음");
}

/* 원본 실행 범위 모으기: VS_COV=파일 이면 P-Flash 오프셋마다 실행 여부를 파일로 남긴다 (지나가지 않은 원본 코드를 찾을 때) */
static uint8_t cov_acc[EMU_PFLASH_SIZE];
static void cov_add(void)
{
	size_t n;
	const uint8_t *m = emu_cover_map(e, &n);
	for (size_t i = 0; i < n && i < sizeof cov_acc; i++) cov_acc[i] |= m[i];
}
static void cov_save(void)
{
	const char *p = getenv("VS_COV");
	FILE *f = p ? fopen(p, "wb") : NULL;
	if (f) { fwrite(cov_acc, 1, sizeof cov_acc, f); fclose(f); }
}

static uint8_t nv_timer_regs[3];          /* 부팅이 끝난 원본의 TSCR1 TSCR2 PTPSR */
static void nv_power_on(const uint8_t *img)
{
	cov_add();
	emu_destroy(e);
	e = emu_create(pf, img);
	nv_run_to(0x7E4F0F);
	/* 타이머는 앱 초기화 뒤에 켜진다. NV 함수만 따로 부르는 시험이라 여기서 켠다 (분주 96, 1 = 2 us) */
	emu_write_global(e, 0x4D, nv_timer_regs[1]);
	emu_write_global(e, 0x6E, nv_timer_regs[2]);
	emu_write_global(e, 0x46, nv_timer_regs[0]);
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	stubs_reset();
	c_from_emu();
	nv_load();
}

/* 원본의 k 번째 Flash 명령을 오류로 끝낸다 (hal_pc_nv_fail_after 와 같은 뜻): 명령이 실행된 바로 뒤 FSTAT 에 오류 비트를 세운다 */
static int nf_k, nf_hits;
static size_t nf_n;
static void nf_trace(void *u, emu_t *em, uint32_t pc)
{
	(void)u; (void)pc;
	size_t n;
	const emu_nv_event *ev = emu_nv_log(em, &n);
	while (nf_k > 0 && nf_n < n) {
		if (ev[nf_n++].cmd == 0x14) continue;
		if (--nf_k == 0) { emu_write_global(em, 0x106, 0x81); nf_hits++; }
	}
}

enum { NO_INIT, NO_MAIN, NO_READ, NO_WRITE, NO_BUSY, NO_STATE, NO_BACKUP, NO_NOTRDY, NO_FORMAT, NO_BFE1,
       NO_JSTAT, NO_JRES, NO_JBUSY, NO_JREAD, NO_JALL, NO_JWRITE, NO_JPART, NO_BASE, NO_N };
static int no_cnt[NO_N], no_acc[NO_N];
/* 들어올 때의 상태(NV 상태, 작업·단계, 읽기 상태)마다 벌어진 값의 합: 작은 비용 하나가 빠지면 한 번에는 1 TCNT 도 안 되지만 평균이 치우친다 */
#define NM_G 0x20000
static int nm_gn[NM_G], nm_gs[NM_G];
static void ew8(uint16_t a, uint8_t v) { emu_write_global(e, G(a), v); }
static void ew16(uint16_t a, uint16_t v) { ew8(a, (uint8_t)(v >> 8)); ew8((uint16_t)(a + 1), (uint8_t)v); }
static int nm_hist[64], nm_max, nm_n, nm_skip;   /* nv_main 한 번에 가상 시계가 원본에서 벌어진 값 (TCNT) */

/* NV 함수 하나를 양쪽에서 부르고 돌려준 값, 로컬·글로벌 RAM, D-Flash, Flash 명령, TCNT 읽은 횟수, BGND 를 비교한다 */
static int nv_op(const char *ctx, int op, uint8_t b, uint16_t a, uint16_t off, uint16_t len)
{
	static const struct { uint8_t page; uint16_t addr; uint8_t ret; } fn[NO_N] = {
		{ 0xF6, 0xBD30, 0 }, { 0xF6, 0xBDC9, 0 }, { 0xF6, 0xBE1E, 1 }, { 0xF6, 0xBE47, 1 }, { 0xF6, 0xBF29, 1 }, { 0xF6, 0xBF44, 1 },
		{ 0xF6, 0xBF91, 1 }, { 0xF6, 0xBFB3, 1 }, { 0xF6, 0xBFC6, 1 }, { 0xF6, 0xBFE1, 1 }, { 0xF5, 0x89DD, 2 }, { 0xF5, 0x8A0C, 2 },
		{ 0xF5, 0x8A30, 2 }, { 0xF5, 0x8D35, 1 }, { 0xF5, 0x8D7F, 1 }, { 0xF5, 0x8DE6, 1 }, { 0xF5, 0x8E64, 1 }, { 0xF6, 0xBFF8, 2 },
	};
	uint8_t args[8] = { 0 }, buf[256], o[256];
	int nargs = 0, bad = 0;
	uint16_t d = b, cv = 0;
	uint8_t n = (uint8_t)len;
	switch (op) {
	case NO_READ: d = a; args[0] = NVB >> 8; args[1] = NVB & 0xFF; args[2] = n; nargs = 3; break;
	case NO_WRITE: d = NVB; args[0] = (uint8_t)(a >> 8); args[1] = (uint8_t)a; args[2] = n; nargs = 3; break;
	case NO_JREAD: args[0] = (uint8_t)(a >> 8); args[1] = (uint8_t)a; nargs = 2; break;
	case NO_JWRITE:
	case NO_JPART:
		if (a) { args[0] = (uint8_t)((a | 0xC000) >> 8); args[1] = (uint8_t)a; args[2] = 0x0F; }
		args[4] = (uint8_t)(off >> 8); args[5] = (uint8_t)off; args[6] = (uint8_t)(len >> 8); args[7] = (uint8_t)len;
		nargs = op == NO_JPART ? 8 : 4;
		break;
	default: break;
	}
	if (op == NO_READ) memset(buf, 0xAA, sizeof buf);
	else for (int i = 0; i < 256; i++) buf[i] = (rnd() % 3) ? (uint8_t)rnd() : 0xFF;
	emu_write_block(e, G(NVB), buf, 192);
	stubs_reset();
	c_from_emu();
	emu_regs out;
	int whole = rnd() % 8 == 0;
	if (whole) ramw_take();
	tr_hi = TR_TCNT;
	uint16_t at0 = (uint16_t)(emu_read_global(e, 0x44) << 8 | emu_read_global(e, 0x45));
	int r = ocall(fn[op].page, fn[op].addr, d, 0, nargs ? args : NULL, (size_t)nargs, &out);
	tr_hi = TR_RAM;
	nv_g_touched = 1;
	if (whole) bad += ramw_diff(ctx);
	if (r != EMU_CALL_RETURNED) {
		size_t tn; uint32_t tt;
		emu_mem_log(e, &tn, &tt);
		printf("  [%s] 원본 실행 실패 %d: PC %06X FSTAT %02X 작업 %u 블록 %u 단계 %02X 시각 %04X/%04X TCNT 읽음 %u\n", ctx, r,
		       emu_local_to_global(e, out.pc), emu_read_global(e, 0x106), eb(NV_COP), eb(NV_CBLK), eb(NV_STEP), ew(NV_T0), ew(NV_TLIM), tt / 2);
		return 1;
	}
	bad += after_ocall(ctx);
	switch (op) {
	case NO_INIT: nv_init(); break;
	case NO_MAIN: {
		/* '끝나지 않음' 을 흉내 낸 부름(기다리는 반복은 비용을 맞추지 않았다)과 백업·지우기(8ADB 에 가지 않는다)는 뺀다 */
		int skip = n8(NV_ST) == 0 || n8(NV_ST) == 2 || n8(NV_ST) == 3 || hal_nv_poll() == HAL_NV_BUSY;
		int g = (n8(NV_ST) & 7) << 14 | (n8(NV_COP) & 7) << 11 | (n8(NV_STEP) & 0x3F) << 5 | (n8(n8(NV_ST) == 5 ? NV_RS_ST : NV_LD_ST) & 0x1F);
		ext_stub_model_from(nv_clock_base(), at0);
		nv_main();
		if (skip) { nm_skip++; break; }
		int m = ext_stub_model_err();
		nm_gn[g]++; nm_gs[g] += ext_stub_model_last();
		nm_n++;
		nm_hist[m < 63 ? m : 63]++;
		if (m > nm_max) { nm_max = m; if (getenv("NM_TRACE")) printf("  [%s] 가상 시계 차이 %d TCNT\n", ctx, m); }
		break;
	}
	case NO_READ: cv = nv_read(a, buf, n); break;
	case NO_WRITE: cv = nv_write(buf, a, n); break;
	case NO_BUSY: cv = nv_busy(); break;
	case NO_STATE: cv = nv_block_state(b); break;
	case NO_BACKUP: cv = nv_req_backup(); break;
	case NO_NOTRDY:
	case NO_BFE1: cv = nv_not_ready(); break;
	case NO_FORMAT: cv = nv_req_format(); break;
	case NO_JSTAT: cv = nvj_status(); break;
	case NO_JRES: cv = nvj_result(b); break;
	case NO_JBUSY: cv = nvj_busy(b); break;
	case NO_JREAD: cv = nvj_req_read(b, a); break;
	case NO_JALL: cv = nvj_req_read_all(); break;
	case NO_JWRITE: cv = nvj_req_write(b, a); break;
	case NO_JPART: cv = nvj_req_write_part(b, a, off, len); break;
	case NO_BASE: cv = nv_base(); break;
	default: break;
	}
	uint16_t ov = (uint16_t)(out.a << 8 | out.b);
	if (fn[op].ret == 1) ov &= 0xFF;
	if (fn[op].ret && ov != cv) { printf("  [%s] 돌려준 값: 원본 %04X, C %04X\n", ctx, ov, cv); bad++; }
	if (op == NO_READ) {
		emu_read_block(e, G(NVB), o, 192);
		if (memcmp(o, buf, 192)) { printf("  [%s] 읽은 값이 다름\n", ctx); bad++; }
	}
	if (ext_stub_tcnt_left() != 0) { printf("  [%s] TCNT 읽은 횟수 차이 %d\n", ctx, -ext_stub_tcnt_left()); bad++; }
	bad += ram_diff(ctx) + nv_diff(ctx, 0) + bgnd_diff(ctx);
	no_cnt[op]++;
	no_acc[op] += fn[op].ret && ov != 0;
	return bad;
}

/* D-Flash 를 망가뜨린다: 페이지 머리·레코드·고정 블록 사본 */
static const char *nv_mutate(uint8_t *d, int kind)
{
	switch (kind) {
	case 0: return "원본";
	case 1: memset(d, 0xFF, HAL_NV_SIZE); return "빈 Flash";
	case 2: memset(d, 0, HAL_NV_SIZE); return "모두 0";
	case 3: for (int i = 0; i < 3; i++) d[0x600 + 256 * (rnd() % 36) + rnd() % 2] ^= (uint8_t)(1 + rnd() % 255); return "페이지 표시";
	case 4: for (int i = 0; i < 6; i++) { unsigned p = rnd() % 36; d[0x604 + 256 * p] = (uint8_t)rnd(); d[0x602 + 256 * p] = (uint8_t)rnd(); } return "차례 번호";
	case 5: for (int i = 0; i < 40; i++) { unsigned a = 0x606 + 256 * (rnd() % 36) + 10 * (rnd() % 25); memset(d + a, rnd() & 1 ? 0 : 0xFF, 10); } return "레코드 지움";
	case 6: for (int i = 0; i < 30; i++) d[0x606 + 256 * (rnd() % 36) + rnd() % 250] = (uint8_t)rnd(); return "레코드 바이트";
	case 7: d[rnd() % 0x28] ^= 0x55; d[0x300 + rnd() % 0x40] ^= 0x11; return "고정 블록 한 사본";
	case 8: d[rnd() % 0x28] ^= 0x55; d[0x100 + rnd() % 0x28] ^= 0x11; return "고정 블록 두 사본";
	case 9: memset(d, 0xFF, 0x600); return "고정 블록 빔";
	case 10: memset(d + 0x600, 0xFF, 0x2400); return "페이지 영역 빔";
	case 11: for (int i = 0x600; i < 0x2A00; i++) d[i] = (uint8_t)rnd(); return "페이지 영역 쓰레기";
	case 12: { /* 쓰는 페이지 하나 더 */
		for (int p = 0; p < 36; p++)
			if (d[0x600 + 256 * p] == 0xF9 && d[0x600 + 256 * ((p + 1) % 36)] != 0xF9) {
				uint8_t *q = d + 0x600 + 256 * ((p + 1) % 36);
				q[0] = 0xF9; q[1] = 0x3F;
				if (rnd() & 1) { q[4] = 0x01; q[5] = 0x20; }
				break;
			}
		return "쓰는 페이지 23";
	}
	case 13: d[0x600 + 256 * (rnd() % 36) + 6 + rnd() % 250] &= (uint8_t)rnd(); return "빈 페이지 한 바이트";
	default: return "끊긴 영상";
	}
}

/* E2:8079: 끝났나. 시작 시각·제한·지금 시각을 마구 (TCNT/250 이 되돌아간 경우 포함) */
static void nv_status_cases(void)
{
	int r[4] = { 0 };
	for (int k = 0; k < 3000; k++) {
		uint16_t lim = (uint16_t)(rnd() % 3 ? 0 : rnd() % 80), t = (uint16_t)rnd();
		uint8_t st = rnd() % 3 ? 0x00 : rnd() & 1 ? 0x80 : 0x81;
		emu_write_global(e, 0x44, (uint8_t)(t >> 8)); emu_write_global(e, 0x45, (uint8_t)t);
		uint16_t t0 = (uint16_t)(rnd() % 3 ? t / 250 + rnd() % 120 - 60 : rnd() % 263), tl = (uint16_t)(rnd() % 90);
		emu_write_global(e, G(NV_T0), (uint8_t)(t0 >> 8)); emu_write_global(e, G(NV_T0 + 1), (uint8_t)t0);
		emu_write_global(e, G(NV_TLIM), 0); emu_write_global(e, G(NV_TLIM + 1), (uint8_t)tl);
		emu_write_global(e, 0x106, st);
		hal_pc_nv_set_state(st == 0 ? HAL_NV_BUSY : st == 0x80 ? HAL_NV_OK : HAL_NV_ERR);
		stubs_reset();
		c_from_emu();
		emu_regs out;
		TEST_ASSERT_EQUAL_INT(EMU_CALL_RETURNED, ocall(0xE2, 0x8079, lim, 0, NULL, 0, &out));
		TEST_ASSERT_EQUAL_INT(0, after_ocall("NV 명령 상태"));
		uint8_t c = nvf_status(lim);
		if (c != out.b) printf("  NV 명령 상태 #%d: TCNT %04X 시작 %04X 제한 %u/%u FSTAT %02X → 원본 %u, C %u\n", k, t, t0, lim, tl, st, out.b, c);
		TEST_ASSERT_EQUAL_HEX8(out.b, c);
		r[c == 0 ? 0 : c == 4 ? 1 : c == 7 ? 2 : 3]++;
	}
	emu_write_global(e, 0x106, 0x80);
	hal_pc_nv_set_state(HAL_NV_OK);
	printf("NV 명령 상태: 3000 회 같음 (끝남 %d, 기다림 %d, 시간 초과 %d, 오류 %d)\n", r[0], r[1], r[2], r[3]);
}

/* 씨앗은 고정하지 않는다(VS_SEED 로 바꾼다). 가상 시계가 벌어지던 까닭 셋은 nv_map.md 9.4 에 있다 */
static void test_nv(void)
{
	nv_status_cases();
	emu_t *keep = e;
	nv_timer_regs[0] = emu_read_global(e, 0x46);
	nv_timer_regs[1] = emu_read_global(e, 0x4D);
	nv_timer_regs[2] = emu_read_global(e, 0x6E);
	TEST_ASSERT_TRUE(nv_timer_regs[0] & 0x80);
	e = emu_create(pf, df);
	static uint8_t img[HAL_NV_SIZE];
	char ctx[96];
	nf_hits = 0;
	int pg_err = 0;
	int steps = 0, cuts = 0, backs = 0, forms = 0, inj = 0, ready = 0, bad = 0;
	memset(no_cnt, 0, sizeof no_cnt);
	memset(no_acc, 0, sizeof no_acc);
	nv_erases = nv_programs = 0;
	for (int im = 0; im < 48 && !bad; im++) {
		int kind = im < 14 ? im : (im % 3 == 0 ? 99 : (int)(rnd() % 14));
		if (kind != 99) memcpy(img, df, sizeof img);     /* 99: 앞 영상을 쓰던 도중에 전원을 끊은 그대로 */
		else cuts++;
		const char *name = nv_mutate(img, kind);
		nv_power_on(img);
		snprintf(ctx, sizeof ctx, "NV %d %s 초기화", im, name);
		bad += nv_op(ctx, NO_INIT, 0, 0, 0, 0);
		if (im % 7 == 5) { bad += nv_op(ctx, NO_FORMAT, 0, 0, 0, 0); forms++; }
		int want = 260 + (int)(rnd() % 400), run = 0, t;
		int busy = 0;
		for (t = 0; t < 6000 && run < want && !bad; t++) {
			int op = NO_MAIN;
			uint16_t a = 0, off = 0, len = 0;
			uint8_t b = (uint8_t)(rnd() % 8);
			int st = eb(NV_ST);
			if (st == 6) run++;
			unsigned q = rnd() % 100;
			if (st == 6 ? q >= 60 : q >= 97) {
				static const uint8_t ops[] = { NO_WRITE, NO_WRITE, NO_WRITE, NO_WRITE, NO_WRITE, NO_WRITE, NO_READ, NO_READ, NO_BUSY, NO_STATE, NO_STATE,
				                               NO_NOTRDY, NO_BFE1, NO_JSTAT, NO_JRES, NO_JBUSY, NO_JREAD, NO_JALL, NO_JWRITE, NO_JPART, NO_JPART, NO_BASE };
				op = ops[rnd() % sizeof ops];
				a = (uint16_t)(NV_IMG_LO + rnd() % (NV_IMG_HI - NV_IMG_LO));
				if (rnd() % 12 == 0) a = (uint16_t)(NV_IMG_LO - 8 + rnd() % 16 + (rnd() & 1) * (NV_IMG_HI - NV_IMG_LO));
				len = (uint16_t)(rnd() % 3 ? 1 + rnd() % 24 : rnd() % 190);
				if (op == NO_READ) {              /* 원본도 부르는 쪽이 늘 영상 안만 읽는다 */
					if (a < NV_IMG_LO) a = NV_IMG_LO;
					if (a + len > NV_IMG_HI) a = (uint16_t)(NV_IMG_HI - len);
				}
				if (op == NO_JREAD || op == NO_JWRITE) a = rnd() % 3 ? 0 : (b < 6 ? nt16(NVT_RAM, b) : 0);
				if (op == NO_JPART) { a = 0; off = (uint16_t)(rnd() % 0x480); len = (uint16_t)(rnd() % 80); }
				if (rnd() % 40 == 0) emu_write_global(e, G(NV_LOCK), 1);
			}
			if (rnd() % 400 == 0 && st == 6) { op = NO_BACKUP; backs++; }
			if (rnd() % 60 == 0) { emu_write_global(e, G(NV_IDLE), 1); emu_write_global(e, G(NV_IDLE + 1), 0xF2); }   /* 쉰 횟수 1F2: 페이지 옮기기로 */
			if (busy == 0 && op == NO_MAIN && rnd() % (eb(NV_COP) == 5 && eb(NV_STEP) == 0x11 ? 2u : 45u) == 0) {   /* Flash 가 끝나지 않음·오류 */
				int er = rnd() & 1;
				emu_write_global(e, 0x106, er ? 0x81 : 0x00);
				hal_pc_nv_set_state(er ? HAL_NV_ERR : HAL_NV_BUSY);
				busy = er ? 0 : 1 + (int)(rnd() % 3);
				inj++;
			} else if (busy > 0 && --busy == 0) {
				emu_write_global(e, 0x106, 0x80);
				hal_pc_nv_set_state(HAL_NV_OK);
			}
			if (busy > 0) {
				/* TCNT/250 이 되돌아가면 원본도 시간 초과까지 최대 131 ms 를 돈다(기록이 넘친다). 되돌아가지 않을 때로 맞춘다 */
				emu_write_global(e, 0x44, 0x04); emu_write_global(e, 0x45, 0x00);
				emu_write_global(e, G(NV_T0), 0); emu_write_global(e, G(NV_T0 + 1), 4);
			}
			snprintf(ctx, sizeof ctx, "NV %d %s #%d 상태 %d 동작 %d", im, name, t, st, op);
			emu_nv_log(e, &nf_n);
			nf_k = busy == 0 && op == NO_MAIN && nf_n < 4000 && rnd() % (eb(NV_STEP) == 0x0D || eb(NV_W_NEWP) == 1 ? 2 : st == 6 ? 12 : 25) == 0 ? 1 + (int)(rnd() % 4) : 0;
			hal_pc_nv_fail_after((uint32_t)nf_k);
			if (nf_k) emu_set_trace(e, nf_trace, NULL);
			bad += nv_op(ctx, op, b, a, off, len);
			if (nf_k >= 0) emu_set_trace(e, NULL, NULL);
			hal_pc_nv_fail_after(0);
			nf_k = 0;
			emu_write_global(e, G(NV_LOCK), 0);
			steps++;
		}
		bad += nv_diff(ctx, 1);
		if (eb(NV_ST) == 6) ready++;
		else printf("  NV %d %s: 준비 상태에 못 감 (상태 %u, 읽기 %u, 작업 %04X)\n", im, name, eb(NV_ST), eb(NV_LD_ST), ew(NV_STAT));
		/* 페이지 옮기기만 하는 작업이 지우기 오류로 남음: 한도까지 단계 11 을 되풀이한다. 저절로 이 자리에서 끊기는 일은 드물어 상태를 만들어 넣는다 */
		if (eb(NV_ST) == 6 && !bad) {
			ew8(NV_COP, 5); ew8(NV_CBLK, 6); ew8(NV_STEP, 0x11); ew8(NV_W_NEWP, 1); ew16(NV_W_RES, NV_PERR);
			emu_write_global(e, 0x106, 0x81);
			hal_pc_nv_set_state(HAL_NV_ERR);
			bad += nv_op("페이지 옮기기 오류", NO_MAIN, 0, 0, 0, 0);
			pg_err += eb(NV_COP) == 5 && eb(NV_STEP) == 0x11;
			emu_write_global(e, 0x106, 0x80);
			hal_pc_nv_set_state(HAL_NV_OK);
			for (int k = 0; k < 4 && !bad; k++) bad += nv_op("페이지 옮기기 오류 뒤", NO_MAIN, 0, 0, 0, 0);
		}
		emu_read_block(e, 0x100000u, img, sizeof img);
		if (im % 3 == 2) {                               /* 다음 차례를 위해 쓰는 도중에 끊는다 */
			for (int k = 0; k < 3 && !bad; k++) bad += nv_op("끊기 앞", NO_WRITE, 0, (uint16_t)(0x3934 + rnd() % 900), 0, 40);
			for (int k = (int)(rnd() % 4); k >= 0 && !bad; k--) bad += nv_op("끊기 앞", NO_MAIN, 0, 0, 0, 0);
			emu_read_block(e, 0x100000u, img, sizeof img);
			if (rnd() & 1) img[0x600 + rnd() % 0x2400] = 0;
		}
	}
	printf("NV: 영상 48 가지(끊긴 영상 %d, 다시 만들기 %d), 준비됨 %d, 걸음 %d, Flash 쓰기 %u·지우기 %u 명령, 끝나지 않음·오류 %d, 명령 실패 %d, 백업 %d\n",
	       cuts, forms, ready, steps, nv_programs, nv_erases, inj, nf_hits, backs);
	printf("  가상 시계: nv_main %d 번(뺀 것 %d), 원본과 벌어진 값이 0–1 TCNT %d, 2 이하 %d, 4 이하 %d, 최대 %d\n", nm_n, nm_skip, nm_hist[0] + nm_hist[1],
	       nm_hist[0] + nm_hist[1] + nm_hist[2], nm_hist[0] + nm_hist[1] + nm_hist[2] + nm_hist[3] + nm_hist[4], nm_max);
	if (getenv("NM_GROUP")) for (int g = 0; g < NM_G; g++) if (nm_gn[g] >= 10) printf("  G %d/%d %02X %X: %d %.2f\n", g >> 14, g >> 11 & 7, g >> 5 & 0x3F, g & 0x1F, nm_gn[g], (double)nm_gs[g] / nm_gn[g]);
	int lean = 0;                                    /* 평균이 치우친 상태. 표본이 적으면 넓게 본다 */
	for (int g = 0; g < NM_G; g++) if (nm_gn[g] >= 5) {
		double m = (double)nm_gs[g] / nm_gn[g], lim = 0.8 + 1.5 / sqrt(nm_gn[g]);
		if (fabs(m) > lim) { printf("  상태 %d 작업 %d 단계 %02X 읽기 %X: %d 번의 평균이 %.2f TCNT 치우침\n", g >> 14, g >> 11 & 7, g >> 5 & 0x3F, g & 0x1F, nm_gn[g], m); lean++; }
	}
	printf("  부른 수(0 아닌 값):");
	for (int i = 0; i < NO_N; i++) printf(" %d(%d)", no_cnt[i], no_acc[i]);
	printf("\n");
	cov_add();
	emu_destroy(e);
	e = keep;
	nv_load();
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_EQUAL_INT(0, lean);
	TEST_ASSERT_TRUE(pg_err > 20);
	TEST_ASSERT_TRUE(nm_n > 12000 && nm_max <= 6 && nm_hist[0] + nm_hist[1] + nm_hist[2] > nm_n * 98 / 100);
	TEST_ASSERT_TRUE(nv_erases > 100 && nv_programs > 3000);
}

/* 전원을 켠 때부터 NV 가 준비될 때까지 틱마다의 진행을 0틱부터 견준다. 원본은 에뮬레이터에서 통째로, C 는 넣어 주는 TCNT 없이 돈다.
 * 가 원본이 틱마다 NV 에 늦게 들어간 만큼을 C 에도 넣음: 일의 비용(nv_clock.h)이 맞으면 영상이 무엇이든 같아야 한다
 * 나 C 혼자(제품과 같음): 늦음은 nv_clock.c 의 고정값
 * 다 나와 같은데 실제 시계를 ESP32 처럼 흔든다(켠 시각이 다르고 1 ms 부름이 들쭉날쭉하고 함수 안에서도 시간이 흐름): 나와 한 틱도 다르지 않아야 한다 */
#define NR_TICKS 240
typedef struct { uint8_t st, ld, blk, cop, step, job; int left; uint8_t at[5]; } nr_row;     /* at: 다음에 쓸 페이지·칸, 쓰는 줄의 처음·끝, 옮기는 칸 */
static void nr_take(nr_row *r, uint8_t (*rd)(uint16_t))
{
	uint8_t cop = rd(NV_COP);
	uint16_t a = cop == 2 ? NV_RD_CNT : NV_W_CNT;
	*r = (nr_row){ rd(NV_ST), rd(NV_LD_ST), rd(NV_LD_BLK), cop, rd(NV_STEP), rd(NV_CBLK), cop == 2 || cop == 4 ? rd(a) << 8 | rd((uint16_t)(a + 1u)) : 0, { rd(NV_PAGE), rd(NV_SLOT), rd(NV_OLD), rd(NV_FREE), cop == 4 || cop == 5 ? rd(NV_W_SLOT) : 0 } };
}
static uint8_t nr_o(uint16_t a) { return eb(a); }
static uint8_t nr_c(uint16_t a) { return n8(a); }
static uint16_t nr_late[NR_TICKS];            /* 원본이 그 틱의 예정 시각에서 F6:BDC9 까지 걸린 TCNT */
/* 원본을 지켜보는 것은 us_run.inc 의 rt_trace: 늦음, 끼어든 인터럽트의 시간, 두 바이트로 나뉘어 읽힌 TCNT 바로잡기 */
#define RT_TK 6202
static uint16_t rt_nv[RT_TK], rt_isr[RT_TK];
static void rt_reset(void);
static void rt_trace(void *u, emu_t *em, uint32_t pc);
static void nr_late_print(const char *who)     /* 켠 뒤 NV 가 일하는 틱 0–132 의 늦음 */
{
	int lo = 65535, hi = 0, n = 0, sum = 0;
	for (int t = 0; t <= 132; t++) if (nr_late[t]) { int v = nr_late[t]; if (v < lo) lo = v; if (v > hi) hi = v; sum += v; n++; }
	printf("  %s: 늦음 %d–%d TCNT, 평균 %.1f (%d 번)\n", who, lo, hi, n ? (double)sum / n : 0.0, n);
}
static int nr_ready(const nr_row *r) { for (int t = 0; t < NR_TICKS; t++) if (r[t].st == 6) return t; return -1; }
static void nr_run_c(const uint8_t *img, nr_row *c, int feed, int shake)
{
	hal_pc_reset();
	memcpy(hal_pc_nv_image(), img, HAL_NV_SIZE);
	ext_stub_reset();
	cold_boot();
	hal_pc_ain_set(HAL_AIN_POWER, 0x94); hal_pc_ain_set(HAL_AIN_VOLT, 0x7D);
	nv_reach_fix = 0;
	if (shake) hal_pc_advance_us(1000u + rnd() % 200000u);
	spas_start();
	TEST_ASSERT_EQUAL_UINT8(4, sched_step());
	hal_pc_advance_us(2);
	nr_row was = { 0 };
	for (int t = -1; t < NR_TICKS;) {
		int tk = (int16_t)(sched_tick[0] << 8 | sched_tick[1]);
		if (tk != t) {                                 /* 새 틱의 일은 아래 spas_tick 이 이미 했다: 앞 틱은 그 앞에 떠 둔 값 */
			if (t >= 0) c[t] = was;
			t = tk;
		}
		nr_take(&was, nr_c);
		if (feed && t + 1 < NR_TICKS) nv_reach_fix = nr_late[t + 1];
		spas_tick(hal_tick_ms());
		hal_pc_advance_us(shake ? 300u + rnd() % 1400u : 1000u);
	}
	nv_reach_fix = 0;
}
/* 다른 틱 수. near 가 0 이면 모두 같아야 하고, 아니면 단계가 같고 남은 레코드 수가 near 이하로 다른 것은 세지 않는다 */
static int nr_diff(const nr_row *a, const nr_row *b, int end, int near, int *first)
{
	int n = 0;
	*first = -1;
	for (int t = 0; t <= end; t++) {
		if (a[t].st == b[t].st && a[t].ld == b[t].ld && a[t].blk == b[t].blk && a[t].cop == b[t].cop && a[t].step == b[t].step && a[t].job == b[t].job && abs(a[t].left - b[t].left) <= near && (near || !memcmp(a[t].at, b[t].at, sizeof a[t].at))) continue;
		if (*first < 0) *first = t;
		n++;
	}
	return n;
}
/* 비용 표는 한 번 부를 때 NR_NUDGE TCNT 까지 어긋날 수 있다(test_nv 의 한도는 8). 한도를 재는 눈금(250 TCNT)의 바로 옆이면 그만큼으로도 작은 일 하나가 다음 부름으로 넘어간다.
 * 그런 틱을 찾아 늦음을 NR_NUDGE 안에서만 옮겨 본다. 그래도 진행(남은 레코드 수까지)이 하나라도 다르면 모형이 틀린 것이다. 옮긴 횟수를 돌려준다 (못 맞추면 -1) */
#define NR_NUDGE 4
static const uint8_t *nr_img;
static void nr_go_img(nr_row *a) { nr_run_c(nr_img, a, 1, 0); }
static int nr_fit(void (*go)(nr_row *), const nr_row *o, nr_row *a, int end)
{
	int f, g, n = 0;
	go(a);
	while (nr_diff(o, a, end, 0, &f) != 0) {
		int t = -1, best = 0;
		uint16_t was = 0;
		for (int at = f; at >= f - 3 && at >= 0 && t < 0; at--) {
			if (!nr_late[at]) continue;                    /* 원본이 그 틱에 NV 에 가지 않았다 */
			was = nr_late[at];
			for (int k = 1; k <= NR_NUDGE && t < 0; k++) for (int s = -1; s <= 1 && t < 0; s += 2) {
				nr_late[at] = (uint16_t)(was + s * k);
				go(a);
				if (nr_diff(o, a, end, 0, &g) == 0 || g > f) { t = at; best = s * k; }
			}
			if (t < 0) nr_late[at] = was;
		}
		if (t < 0) { go(a); return -1; }
		if (getenv("NR_TRACE")) printf("   틱 %d (다른 틱 %d, 작업 %d 블록 %d 단계 %02X, 상태 %d 읽기 %d 블록 %d): 늦음 %d 을 %+d\n", t, f, o[f].cop, o[f].job, o[f].step, o[f].st, o[f].ld, o[f].blk, was, best);
		n++;
	}
	return n;
}
static void test_nv_ready(void)
{
	emu_t *keep = e;
	static uint8_t img[HAL_NV_SIZE];
	static nr_row o[NR_TICKS + 1], a[NR_TICKS + 1], b[NR_TICKS + 1], c[NR_TICKS + 1];
	int bad = 0;
	for (int kind = 0; kind < 14; kind++) {
		memcpy(img, df, sizeof img);
		const char *name = nv_mutate(img, kind);
		e = emu_create(pf, img);
		emu_atd_set(e, 0, 0x940); emu_atd_set(e, 2, 0x7D0);
		nv_run_to(0x7E4D04);                               /* 스케줄러 앞: 틱 [1320] = FFFF */
		rt_reset();
		emu_set_trace(e, rt_trace, NULL);
		for (int t = 0; t < NR_TICKS; t++) {               /* 틱 t 의 일이 끝나고 다음 틱이 시작된 때 */
			while (ew(0x1320) != t + 1) emu_run_ticks(e, 1, 100000000ull);
			nr_take(&o[t], nr_o);
		}
		emu_destroy(e);
		for (int t = 0; t < NR_TICKS; t++) nr_late[t] = rt_nv[t] ? (uint16_t)(rt_nv[t] + rt_isr[t]) : 0;
		if (getenv("NR_TRACE")) for (int t = 0; t < NR_TICKS; t++) if (rt_isr[t]) printf("   틱 %d: 끼어든 인터럽트 %d\n", t, rt_isr[t]);
		nr_late_print(name);
		nr_img = img;
		int or = nr_ready(o), fit = nr_fit(nr_go_img, o, a, or < 0 ? NR_TICKS - 1 : or);
		nr_run_c(img, b, 0, 0);
		nr_run_c(img, c, 0, 1);
		int fa, fz, fb, fc, ar = nr_ready(a), br = nr_ready(b), cr = nr_ready(c);
		int da = nr_diff(o, a, or, 2, &fa), dz = nr_diff(o, a, or, 0, &fz), db = nr_diff(o, b, or, 2, &fb), dc = nr_diff(b, c, NR_TICKS - 1, 0, &fc);
		printf("NV 준비 %2d %s: 눈금 옆이라 옮긴 틱 %d, 준비 틱 원본 %d, 가 %d, 나 %d, 다 %d | 원본과 다른 틱: 가 %d (남은 수 1–2 차이까지 세면 %d, 처음 %d), 나 %d (처음 %d) | 나와 다: %d\n",
		       kind, name, fit, or, ar, br, cr, da, dz, fz, db, fb, dc);
		if (getenv("NR_TRACE") && da != 0)
			for (int t = fa - 4 < 0 ? 0 : fa - 4; t < fa + 6; t += 2) printf("   틱 %d 늦음 %d 원본 %d %d %d %d %02X %d 남은 %d | C %d %d %d %d %02X %d 남은 %d\n", t, nr_late[t],
			       o[t].st, o[t].ld, o[t].blk, o[t].cop, o[t].step, o[t].job, o[t].left, a[t].st, a[t].ld, a[t].blk, a[t].cop, a[t].step, a[t].job, a[t].left);
		if (getenv("NR_DUMP") && da != 0) { char p[300]; snprintf(p, sizeof p, "%s/bad%d.bin", getenv("NR_DUMP"), kind); FILE *f = fopen(p, "wb"); fwrite(img, 1, sizeof img, f); fclose(f); }
		int wild = kind == 5 || kind == 6;                 /* 레코드를 아무 데나 망가뜨린 영상: 다시 읽기가 이어져 레코드 1개 차이가 쌓일 수 있다 */
		bad += or < 0 || dc != 0 || fit < 0 || fit > 12 || or != ar || dz != 0;
		bad += abs(or - br) > (wild ? 16 : kind ? 8 : 6);  /* C 혼자: 늦음이 고정값이라 NV 가 도는 틱(짝수) 서너 번까지 어긋난다. 넓어지면 알게 하는 한도 */
	}
	e = keep;
	hal_pc_reset();
	ext_stub_reset();
	TEST_ASSERT_EQUAL_INT(0, bad);
}

/* ------------------------------------------------------------ 사양 값, DTC 서비스 */

/* 원본 함수 하나. RAM 은 부르기 전에 맞춘다 */
static int l_call(const char *ctx, uint8_t page, uint16_t addr, uint16_t d, const uint8_t *args, size_t nargs, emu_regs *out)
{
	dprep();
	int r = ocall(page, addr, d, 0, args, nargs, out);
	if (r != EMU_CALL_RETURNED) { printf("  [%s] 원본 %02X:%04X 실행 실패 %d\n", ctx, page, addr, r); return 1; }
	return after_ocall(ctx);
}
static int l_cmp(const char *ctx)
{
	int left = ext_stub_tcnt_left();
	if (left) printf("  [%s] TCNT 읽은 횟수 차이 %d\n", ctx, -left);
	collect_calls();
	return (left != 0) + calls_cmp(ctx) + ram_diff(ctx) + bgnd_diff(ctx) + nv_diff(ctx, 0);
}
static int l_ret(const char *ctx, uint8_t o, uint8_t c)
{
	if (o != c) printf("  [%s] 돌려준 값: 원본 %02X, C %02X\n", ctx, o, c);
	return o != c;
}


enum { CO_INIT, CO_PER, CO_DEF, CO_IDLE, CO_SET, CO_FINIT, CO_FSTEP, CO_GET, CO_N };
static int cfg_op(const char *ctx, int op)
{
	static const struct { uint8_t page; uint16_t addr; void (*fn)(void); } f[CO_GET] = {
		{ 0xE0, 0x9052, cfg_init }, { 0xE0, 0x8A08, cfg_periodic }, { 0xE0, 0x90D7, cfg_defaults_step }, { 0xE0, 0x90C7, cfg_idle },
		{ 0xE3, 0xBA85, cfg_set_init }, { 0xE7, 0x80B1, cfg_format_init }, { 0xE7, 0x80B9, cfg_format_step },
	};
	static const struct { uint8_t page; uint16_t addr; uint8_t (*fn)(void); } g[] = {
		{ 0xE0, 0x92D4, cfg_92d4 }, { 0xE0, 0x976D, cfg_976d }, { 0xE0, 0x9771, cfg_9771 }, { 0xE0, 0x9775, cfg_9775 }, { 0xE0, 0x9779, cfg_9779 },
		{ 0xE0, 0x977D, cfg_977d }, { 0xE0, 0x9781, cfg_9781 }, { 0xE0, 0x9785, cfg_9785 }, { 0xE0, 0x833F, cfg_833f }, { 0xE0, 0x8343, cfg_8343 },
		{ 0xE0, 0x8347, cfg_8347 }, { 0xE0, 0x834B, cfg_834b }, { 0xE0, 0x98D4, cfg_98d4 }, { 0xE0, 0xA294, cfg_a294 }, { 0xE0, 0x8473, cfg_8473 },
		{ 0xE7, 0x80CF, boot_req_80cf }, { 0xE7, 0x80D4, boot_req_80d4 },
	};
	emu_regs out;
	int bad;
	if (op < CO_GET) {
		uint8_t st0 = eb(0x1380);
		bad = l_call(ctx, f[op].page, f[op].addr, 0, NULL, 0, &out);
		/* 모르는 핸들 부호: 137B 는 스택 찌꺼기다. 따로 부르면 달라지므로 실제로 켰을 때의 값으로 맞춘다 */
		uint8_t v[9];
		emu_read_block(e, G(NV_IMG_LO + 0x1F1), v, 9);
		int differ = memcmp(v, v + 3, 3) && memcmp(v, v + 6, 3) && memcmp(v + 3, v + 6, 3);   /* 셋 다 다르면 풀지 않는다 */
		if (op == CO_PER && st0 == 1 && !differ && eb(0x1380) == 4 && eb(0x136F) == 8) ew8(0x137B, 0x82);
		if (!bad) f[op].fn();
	} else {
		unsigned k = rnd() % (sizeof g / sizeof g[0] + 1);
		if (k == sizeof g / sizeof g[0]) {
			uint8_t v = (uint8_t)rnd();
			bad = l_call(ctx, 0xE0, 0x9956, v, NULL, 0, &out);
			cfg_9956(v);
		} else {
			bad = l_call(ctx, g[k].page, g[k].addr, 0, NULL, 0, &out);
			if (!bad) bad += l_ret(ctx, out.b, g[k].fn());
		}
	}
	return bad + l_cmp(ctx);
}

/* 사양 값 RAM·NV 영상을 흔든다 */
static void cfg_rand(void)
{
	const uint16_t im = NV_IMG_LO;
	static const uint8_t good[][3] = { { 0x04, 0x02, 0x01 }, { 0x45, 0x0B, 0x00 }, { 0x03, 0x00, 0x01 }, { 0x06, 0x02, 0x02 }, { 0x46, 0x04, 0x01 }, { 0x05, 0x0F, 0x01 } };
	uint8_t c[3];
	memcpy(c, good[rnd() % 6], 3);
	if (rnd() % 4 == 0) for (int i = 0; i < 3; i++) c[i] = (uint8_t)rnd();
	for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) ew8((uint16_t)(im + 0x1F1 + 3 * k + i), c[i]);
	if (rnd() % 3 == 0) ew8((uint16_t)(im + 0x1F1 + rnd() % 9), (uint8_t)rnd());
	if (rnd() % 6 == 0) ew8((uint16_t)(im + 0x1F1 + rnd() % 9), (uint8_t)rnd());
	ew8(im, (uint8_t)rnd()); ew8(im + 1, (uint8_t)rnd());
	for (uint16_t i = 0x31; i < 0x47; i++) ew8((uint16_t)(im + i), (uint8_t)rnd());
	ew8(im + 0x1FF, (uint8_t)(rnd() % 4 ? rnd() % 14 : rnd()));
	ew8(im + 0x63E, rnd() % 3 ? 0xA5 : (uint8_t)rnd());
	ew8(0x1380, (uint8_t)(rnd() % 24 ? rnd() % 10 : rnd()));
	ew8(0x1036, (uint8_t)(rnd() % 8));
	ew8(0x1037, (uint8_t)(rnd() % 4));
	ew8(0x1038, (uint8_t)(rnd() % 3));
	ew8(0x1039, (uint8_t)(rnd() % 14));
	ew8(0x103A, (uint8_t)(rnd() % 10 ? rnd() % 4 : rnd()));
	ew8(0x1349, (uint8_t)(rnd() % 20 ? rnd() % 4 : rnd()));
	ew8(0x1360, 0);
	ew8(0x1361, (uint8_t)(rnd() % 4 ? 0 : 1 + rnd() % 2));
	for (uint16_t a = 0x1369; a <= 0x136E; a++) ew8(a, (uint8_t)(rnd() % (a >= 0x136C ? 8 : 2) == 0));
	for (int i = 0; i < 3; i++) ew8((uint16_t)(0x137C + i), rnd() % 3 ? c[i] : (uint8_t)rnd());
	ew8(0x137F, (uint8_t)(rnd() % 4 != 0));
	if (rnd() % 3 == 0) for (uint16_t a = 0x136F; a <= 0x137B; a++) ew8(a, (uint8_t)(rnd() % 9));
	if (rnd() & 1) for (uint16_t i = 0; i < 20; i++) ew8((uint16_t)(0x134C + i), rnd() % 6 ? eb((uint16_t)(im + 0x213 + i)) : (uint8_t)rnd());
	ew8(0x159F, rnd() % 3 ? 0xFF : (uint8_t)(rnd() % 12));
	ew8(0x15A0, rnd() % 3 ? 0xFF : (uint8_t)(rnd() % 4 ? rnd() % 12 : 0xF9 + rnd() % 7));
	ew8(0x15A1, (uint8_t)(rnd() % 4 ? rnd() % 2 : 0));
	ew8(0x1003, (uint8_t)(rnd() % 4 == 0));
	ew8(0x1A1E, (uint8_t)(rnd() % 3 ? 8 : rnd() % 10));
	uint8_t s = eb(0x2261 + 3 * 0x44);
	ew8(0x2261 + 3 * 0x44, (uint8_t)((s & ~6u) | (rnd() % 3 ? 0 : 4)));
	if (rnd() % 3 == 0) {               /* 처음 값을 넣을 빈 칸 */
		const uint8_t *t = fd((uint16_t)(0x6643 + 6 * (rnd() % 13)));
		uint16_t a = (uint16_t)((t[0] << 8 | t[1]) - 0x134B + im);
		for (int i = 0; i < t[2]; i++) ew8((uint16_t)(a + i), 0xFF);
	}
}

static void test_cfg(void)
{
	emu_t *keep = e;
	e = emu_create(pf, df);
	emu_run_ticks(e, 200, 1000000000ull);
	nv_load();
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	char ctx[80];
	int bad = 0, n[CO_N] = { 0 }, st[10] = { 0 };
	for (int k = 0; k < 9000 && !bad; k++) {
		if (k % 3 == 0) { cfg_rand(); nv_mood(rnd() % 6 != 0, rnd() % 8 == 0); }
		static const uint8_t w[] = { CO_PER, CO_PER, CO_PER, CO_PER, CO_PER, CO_DEF, CO_DEF, CO_IDLE, CO_IDLE, CO_SET, CO_FINIT, CO_FSTEP, CO_FSTEP, CO_GET, CO_GET, CO_INIT };
		int op = w[rnd() % sizeof w];
		uint8_t s = eb(0x1380);
		if (op == CO_PER && s < 10) st[s]++;
		snprintf(ctx, sizeof ctx, "사양 #%d 동작 %d 상태 %u", k, op, s);
		bad += cfg_op(ctx, op);
		n[op]++;
	}
	printf("사양 값: 초기화 %d 주기 %d 처음 값 %d 쉼 %d 묶음 %d 형식화 %d/%d getter %d 모두 같음\n  주기 상태별:",
	       n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7]);
	for (int i = 0; i < 10; i++) printf(" %d", st[i]);
	printf("\n");
	cov_add();
	emu_destroy(e);
	e = keep;
	nv_load();
	TEST_ASSERT_EQUAL_INT(0, bad);
	for (int i = 0; i < 10; i++) TEST_ASSERT_TRUE(st[i] > 50);
}

/* ------------------------------------------------------------ 사양 묶음 (E3) */

#define REC_G 0x7FDC00u
static void test_spec_tables(void)
{
	const uint8_t *t = &pf[3 * 0x4000 + (CFG_SPEC_ADDR & 0x3FFF)], *r = &pf[23 * 0x4000 + (CFG_REC_ADDR & 0x3FFF)];
	TEST_ASSERT_EQUAL_INT(0, memcmp(t, cfg_spec_rom, sizeof cfg_spec_rom));
	TEST_ASSERT_EQUAL_INT(0, memcmp(r, cfg_rec_rom, sizeof cfg_rec_rom));
	TEST_ASSERT_EQUAL_HEX8(cfg_rec_rom[4], emu_read_global(e, REC_G + 4));
	TEST_ASSERT_EQUAL_HEX16(CFG_REC_ADDR, ew(0x1034));
}

/* 덧붙임 레코드 자리를 만든다: 레코드(묶음 0–15), 건너뛰기, 채움, 끝, 깨진 꼬리. 레코드 머리 자리를 sp_at 에 */
static uint8_t sp_area[CFG_REC_SIZE];
static uint16_t sp_at[200];
static int sp_n;
static void spec_area(int maxlen)
{
	static const uint8_t tails[] = { 0xFF, 0xFE, 0x3F, 0x00, 0xFC, 0xFD };
	memcpy(sp_area, cfg_rec_rom, sizeof sp_area);           /* DFEE 부터는 그대로: DFF8 의 A5 96 이 없으면 부트로더가 앱을 켜지 않는다 */
	for (int i = 0; i < 4; i++) sp_area[i] = (uint8_t)rnd();
	uint8_t *w = sp_area + 4;
	int pos = 0, items = (int)(rnd() % 14);
	sp_n = 0;
	for (int k = 0; k < items && pos < 0x3E0; k++) {
		unsigned t = rnd() % 10;
		if (t < 6) {
			int len = (int)(rnd() % 8 ? rnd() % (unsigned)maxlen : 0), off = (int)(rnd() % 6 ? rnd() % 0x40A : rnd() % 0x1000);
			if (rnd() % 8 && off + len > 0x40A) off = 0x40A - len;
			if (pos + len + 4 > 0x3EA) break;
			w[pos] = (uint8_t)(rnd() % 3 ? rnd() % 9 : 9 + rnd() % 7);
			w[pos + 1] = (uint8_t)(off >> 4); w[pos + 2] = (uint8_t)(off << 4 | len >> 8); w[pos + 3] = (uint8_t)len;
			for (int i = 0; i < len; i++) w[pos + 4 + i] = (uint8_t)rnd();
			sp_at[sp_n++] = (uint16_t)pos;
			pos += len + 4;
		} else if (t == 6) {
			int len = (int)(rnd() % 40);
			if (pos + len + 4 > 0x3EA) break;
			w[pos] = 0xFC; w[pos + 1] = (uint8_t)rnd(); w[pos + 2] = (uint8_t)(rnd() << 4); w[pos + 3] = (uint8_t)len;
			for (int i = 0; i < len; i++) w[pos + 4 + i] = (uint8_t)rnd();
			pos += len + 4;
		} else if (t == 7) {
			if (pos + 4 > 0x3EA) break;
			w[pos] = 0xFD; for (int i = 1; i < 4; i++) w[pos + i] = (uint8_t)rnd();
			pos += 4;
		} else {
			for (int n = 1 + (int)(rnd() % 9); n && pos < 0x3EA; n--) w[pos++] = 0xFE;
		}
	}
	if (maxlen > 80 && rnd() % 8 == 0) {                  /* 자리 끝을 넘는 레코드 (첫 자리이거나 뒤쪽) */
		if (rnd() & 1) { pos = 0; sp_n = 0; }
		w[pos] = (uint8_t)(rnd() % 12); w[pos + 1] = (uint8_t)(rnd() % 0x40); w[pos + 2] = (uint8_t)(rnd() << 4 | (4 + rnd() % 12)); w[pos + 3] = (uint8_t)rnd();
		sp_at[sp_n++] = (uint16_t)pos;
		pos += 4;
	} else if (maxlen > 80 && rnd() % 8 == 0) {           /* 끝 1–3바이트에 걸친 FD, 또는 끝에 딱 맞는 FD */
		while (pos < 0x3E6 + (int)(rnd() % 4)) w[pos++] = 0xFE;
		if (pos < 0x3EA) w[pos++] = 0xFD;
	}
	uint8_t tail = tails[rnd() % 3 ? 0 : rnd() % 6];
	if (rnd() % 4 == 0) { while (pos < 0x3EA - (int)(rnd() % 6)) w[pos++] = 0xFE; }
	for (; pos < 0x3EA; pos++) w[pos] = tail;
	emu_write_block(e, REC_G, sp_area, sizeof sp_area);
	cfg_rec = sp_area;
}

static void test_spec_funcs(void)
{
	emu_t *keep = e;
	e = emu_create(pf, df);
	emu_run_ticks(e, 200, 1000000000ull);
	nv_load();
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	char ctx[96];
	int bad = 0, fr[4] = { 0 }, rr[2] = { 0 }, st[14] = { 0 }, to[14] = { 0 }, bg = 0;
	for (int k = 0; k < 16000 && !bad; k++) {
		if (k % 6 == 0) spec_area(k % 12 ? 81 : 500);
		nv_mood(rnd() % 8 != 0, rnd() % 8 == 0);
		uint32_t b0 = bgnd_seen;
		ramw_take(); tr_whole = 1;                     /* 채움이 길면 접근이 65536 번을 넘는다 */
		emu_regs out;
		uint8_t set = (uint8_t)(rnd() % 5 ? rnd() % 17 : rnd());
		if (sp_n && rnd() % 3 == 0) set = sp_area[4 + sp_at[rnd() % (unsigned)sp_n]];
		int op = (int)(rnd() % 10);
		if (op == 0) {
			snprintf(ctx, sizeof ctx, "묶음 #%d 찾기 %02X", k, set);
			bad += l_call(ctx, 0xE3, 0xBD2C, set, NULL, 0, &out);
			uint8_t c = cfg_spec_find(set);
			bad += l_ret(ctx, out.b, c);
			fr[c & 3]++;
		} else if (op < 5) {
			uint8_t len = (uint8_t)(rnd() % 12 ? 1 + rnd() % 60 : rnd() % 193), o[256], c[256];   /* 192 까지: 그 위는 원본 스택(3F00–)에 닿는다 */
			uint16_t addr = (uint16_t)(NV_IMG_LO + 0x234 + rnd() % 0x40A);
			if (sp_n && rnd() & 1) {                       /* 레코드에 걸치게 */
				const uint8_t *h = sp_area + 4 + sp_at[rnd() % (unsigned)sp_n];
				addr = (uint16_t)(NV_IMG_LO + 0x234 + (h[1] << 4 | h[2] >> 4) + rnd() % 80 - 40);
				if (rnd() % 4) set = h[0];
			}
			if (rnd() % 10 && addr + len > NV_IMG_LO + 0x63E) addr = (uint16_t)(NV_IMG_LO + 0x63E - len);
			if (rnd() % 30 == 0) addr = (uint16_t)rnd();
			if (addr + len > 0x10000) addr = (uint16_t)(addr - 0x200);      /* 64K 를 되감으면 원본의 범위 검사(E3:BD91)를 지나 코드·레지스터를 읽는다. 부르는 곳은 정해진 자리만 준다 */
			ew8(0x15A1, (uint8_t)(rnd() % 8 ? 1 + rnd() % 11 : 0));
			for (int i = 0; i < 256; i++) o[i] = c[i] = (uint8_t)rnd();
			uint8_t a[5] = { (uint8_t)(addr >> 8), (uint8_t)addr, NVB >> 8, NVB & 0xFF, len };
			snprintf(ctx, sizeof ctx, "묶음 #%d 읽기 %02X %04X+%u", k, set, addr, len);
			emu_write_block(e, G(NVB), o, len);
			bad += l_call(ctx, 0xE3, 0xBD91, set, a, 5, &out);
			uint8_t r = cfg_spec_read(set, addr, c, len);
			bad += l_ret(ctx, out.b, r);
			emu_read_block(e, G(NVB), o, len);
			if (memcmp(o, c, len)) { printf("  [%s] 읽은 값이 다름\n", ctx); bad++; }
			rr[r & 1]++;
		} else {
			uint8_t s = (uint8_t)(rnd() % 30 ? 1 + rnd() % 11 : rnd());
			uint16_t p = (uint16_t)(rnd() % 0x3EB);
			if (sp_n && rnd() % 3) p = sp_at[rnd() % (unsigned)sp_n];
			if (rnd() % 5 == 0) p = 0;
			if ((s == 8 || s == 9) && p == 0x3EA) p = 0;   /* 원본이 스택 찌꺼기를 머리로 읽는 자리. 상태 기계는 여기로 오지 않는다 */
			if (s == 7 && rnd() % 20 == 0) p = (uint16_t)(0x3EB + rnd() % 100);
			ew8(0x1A1E, 8);
			ew8(0x15A1, s);
			ew8(0x159F, set);
			ew8(0x15A0, rnd() & 1 ? 0xFF : (uint8_t)(rnd() % 4 ? rnd() % 16 : 0xF8 + rnd() % 8));
			ew8(0x14A0, (uint8_t)rnd());
			ew16(0x149E, p);
			if (s == 6) {
				uint16_t d = (uint16_t)(rnd() % 3 ? 255 * (rnd() % 5) : rnd() % 0x40B);
				ew16(0x149C, (uint16_t)(CFG_SPEC_ADDR + 0x40A * (rnd() % 9) + d));
				ew16(0x149A, (uint16_t)(NV_IMG_LO + 0x234 + d));
				ew16(0x1498, (uint16_t)(0x40A - d));
				if (rnd() % 8 == 0) ew16(0x1498, (uint16_t)(rnd() % 0x500));
				if (rnd() % 12 == 0) ew16(0x149A, (uint16_t)(NV_IMG_LO + 0x234 + rnd() % 0x420 - 8));
				if (d > 0x40A - 255 && ew(0x1498) > 0x40A - d && ew(0x149C) > CFG_SPEC_ADDR + 8 * 0x40A) ew16(0x1498, (uint16_t)(0x40A - d));   /* 표 끝을 넘지 않게 */
			} else {
				uint16_t off = (uint16_t)(rnd() % 0x40A), len = (uint16_t)(rnd() % 100), q = (uint16_t)(rnd() % 0x380);
				ew16(0x149C, (uint16_t)(rnd() % 12 ? CFG_REC_ADDR + 4 + q : rnd()));
				ew16(0x149A, (uint16_t)(rnd() % 12 ? NV_IMG_LO + 0x234 + off : CFG_REC_ADDR + rnd() % 0x400));
				ew16(0x1498, (uint16_t)(rnd() % 6 ? len : rnd() % 0x400));
				if (ew(0x149C) + ew(0x1498) > 0x10000) ew16(0x149C, (uint16_t)(ew(0x149C) - 0x400));      /* 위와 같은 되감김 (E3:B86A) */
			}
			snprintf(ctx, sizeof ctx, "묶음 #%d 단계 %X 묶음 %02X 자리 %03X", k, s, set, p);
			bad += l_call(ctx, 0xE0, 0x90C7, 0, NULL, 0, &out);
			cfg_idle();
			if (s < 14) st[s]++;
			if (cfg_set[2] < 14 && cfg_set[2] != s) to[cfg_set[2]]++;
		}
		bad += l_cmp(ctx);
		bg += bgnd_seen != b0;
	}
	printf("사양 묶음: 찾기 없음 %d 있음 %d 아직 %d, 읽기 실패 %d 성공 %d, BGND 를 지난 부름 %d, 모두 같음\n  단계별:", fr[0], fr[1], fr[2], rr[0], rr[1], bg);
	for (int i = 1; i < 12; i++) printf(" %X:%d", i, st[i]);
	printf("\n  넘어간 단계:");
	for (int i = 1; i < 12; i++) printf(" %X:%d", i, to[i]);
	printf("\n");
	cfg_rec = cfg_rec_rom;
	cov_add();
	emu_destroy(e);
	e = keep;
	nv_load();
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(fr[0] > 50 && fr[1] > 50 && fr[2] > 50 && rr[0] > 200 && rr[1] > 200);
	static const uint8_t reach[] = { 1, 2, 3, 4, 6, 7, 8, 9, 10, 11 };
	for (unsigned i = 0; i < sizeof reach; i++) TEST_ASSERT_TRUE(to[reach[i]] > 10);
}

/* 정지 화면 값·차례 번호·운전 주기 */
static void test_dtc_funcs(void)
{
	char ctx[64];
	int bad = 0;
	uint8_t keep[DEM_RAM_HI - DEM_RAM_LO];
	emu_read_block(e, G(DEM_RAM_LO), keep, sizeof keep);
	for (int k = 0; k < 4000 && !bad; k++) {
		emu_regs out;
		dem_rand_ram();
		nv_mood(rnd() % 4 != 0, rnd() % 5 == 0);
		ew8(0x2386, (uint8_t)(rnd() % 6 ? rnd() % 4 : rnd()));
		ew8(0x2387, (uint8_t)(rnd() % 3 ? rnd() : 0xFD + rnd() % 3));
		ew8(NV_IMG_LO + 0x1FA, (uint8_t)(rnd() % 3 ? rnd() : 0xFF));
		ew8(0x34FD, (uint8_t)rnd());
		ew8(0x338A, (uint8_t)(rnd() % 3));
		ew8(0x2CD1, (uint8_t)(rnd() % 6 ? rnd() % 5 : rnd()));
		ew8(0x2ABB, (uint8_t)(rnd() % 3));
		ew8(0x2A4A, (uint8_t)(rnd() % 3));
		ew8(0x2A7D, (uint8_t)rnd()); ew8(0x2A7E, (uint8_t)rnd());
		ew8(0x1364, (uint8_t)(rnd() % 4 == 0));
		for (uint16_t a = 0x1171; a < 0x1175; a++) ew8(a, rnd() & 1 ? 0xFF : (uint8_t)rnd());
		int op = (int)(rnd() % 6);
		uint8_t b = (uint8_t)rnd(), buf[10], o[10];
		snprintf(ctx, sizeof ctx, "정지 화면·주기 #%d 동작 %d", k, op);
		switch (op) {
		case 0:
			for (int i = 0; i < 10; i++) { buf[i] = (uint8_t)rnd(); ew8((uint16_t)(SCRATCH + i), buf[i]); }
			bad += l_call(ctx, 0xF4, 0xA152, SCRATCH, NULL, 0, &out);
			ff_capture(buf);
			emu_read_block(e, G(SCRATCH), o, 10);
			if (memcmp(o, buf, 10)) {
				printf("  [%s] 정지 화면 값:", ctx);
				for (int i = 0; i < 10; i++) printf(" %02X/%02X", o[i], buf[i]);
				printf(" (원본/C)\n");
				bad++;
			}
			break;
		case 1: bad += l_call(ctx, 0xF4, 0xA1CB, 0, NULL, 0, &out); ff_seq_init(); break;
		case 2: bad += l_call(ctx, 0xF1, 0x8015, b, NULL, 0, &out); bad += l_ret(ctx, out.b, cyc_age(b)); break;
		case 3: bad += l_call(ctx, 0xF1, 0x8002, 0, NULL, 0, &out); cyc_init(); break;
		case 4: bad += l_call(ctx, 0xF1, 0x800B, 0, NULL, 0, &out); cyc_start(); break;
		default: bad += l_call(ctx, 0xF1, 0x802C, 0, NULL, 0, &out); cyc_periodic(); break;
		}
		tr_whole = 0;
		bad += l_cmp(ctx);
	}
	emu_write_block(e, G(DEM_RAM_LO), keep, sizeof keep);
	nv_mood(1, 0);
	TEST_ASSERT_EQUAL_INT(0, bad);
}

/* 14 17 18 을 CAN 요청으로: DEM RAM 을 마구 흔든 상태에서 세 세션, 물리·기능 주소, 길이·값 변형, 긴 응답 */
static uint32_t rsp_n[4];              /* 14, 17, 18 긍정 응답과 부정 응답 */
static int rsp_max;
static void rsp_count(void)
{
	if (d_nfirst == 0) return;
	const uint8_t *f = d_first[0];
	int mf = f[0] >> 4 == 1;
	uint8_t sid = mf ? f[2] : f[1];
	int len = mf ? (f[0] & 15) << 8 | f[1] : f[0];
	if (len > rsp_max) rsp_max = len;
	if (sid == 0x7F) rsp_n[3]++;
	else if (sid == 0x54) rsp_n[0]++;
	else if (sid == 0x57) rsp_n[1]++;
	else if (sid == 0x58) rsp_n[2]++;
}

static void test_dtc_diag(void)
{
	emu_t *keep = e;
	e = emu_create(pf, df);
	emu_run_ticks(e, 200, 1000000000ull);
	nv_load();
	drain_tx();
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	static dsnap base[3], dx;
	static const uint8_t r1090[] = { 0x10, 0x90 }, r10fa[] = { 0x10, 0xFA };
	dcase c;
	int hung;
	snap_save(&base[0]);
	dcase_init(&c, "10 90", 0x7B1, 60); c.req[0] = r1090; c.n[0] = 2; c.nreq = 1;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &base[0], &base[1], &hung));
	dcase_init(&c, "10 FA", 0x7B1, 60); c.req[0] = r10fa; c.n[0] = 2; c.nreq = 1;
	TEST_ASSERT_EQUAL_INT(0, run_case(&c, &base[0], &base[2], &hung));
	memset(rsp_n, 0, sizeof rsp_n);
	rsp_max = 0;
	int full = 0, dups = 0;
	for (int k = 0; k < 1500; k++) {
		snap_load(&base[k % 3]);
		dem_rand_ram();
		if (k % 10 == 0) {                 /* 거의 모든 행이 고장·보류: 응답 자리 8비트가 되돌아가는 곳까지 */
			for (uint8_t r = 0; r < DEM_ROWS; r++) ew8((uint16_t)(0x2261 + 3 * r), rnd() % 12 ? (uint8_t)(rnd() & 1 ? 0x05 : 0x08) : 0);
			full++;
		}
		ew8(0x2387, (uint8_t)rnd());
		int dup = -1;
		if (k % 5 == 1) {                  /* 같은 DTC 를 쓰는 네 행: 순위가 같고 정지 화면 차례 번호만 다르게 (16비트 넘는 값, 같은 값 포함) */
			static const uint8_t first[] = { 0x00, 0x01, 0x02, 0x03, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D };
			static const uint32_t sq[] = { 1, 2, 3, 3, 0x10001, 0x10002, 0x1FFFF, 0x20000, 0xFFFF, 0x5 };
			dup = first[rnd() % sizeof first];
			uint8_t cls = rnd() & 1 ? 0x04 : 0x08;
			for (int i = 0; i < 4; i++) {
				uint16_t rec = (uint16_t)(0x211B + 27 * i);
				uint32_t q = sq[rnd() % 10];
				ew8((uint16_t)(0x2261 + 3 * (dup + 6 * i)), rnd() % 5 ? cls : 0);
				for (int j = 0; j < 4; j++) ew8((uint16_t)(rec + 13 + j), (uint8_t)(q >> (24 - 8 * j)));
				ew8((uint16_t)(rec + 23), (uint8_t)(dup + 6 * i));
				ew8((uint16_t)(rec + 26), 1);
			}
			dups++;
		}
		snap_save(&dx);
		uint8_t rq[6] = { 0 };
		uint16_t n;
		static const uint8_t sel[] = { 0, 0x20, 0x40, 0x60 };
		switch (dup >= 0 ? 1 : rnd() % 5) {
		case 0: rq[0] = 0x14; n = 3; if (rnd() % 3) rq[1] = 0xFF; break;
		case 1:
		case 2: {
			const uint8_t *d = &pf[0x20000 + ((0x9E89 + 12 * (dup >= 0 ? dup : rrow())) & 0x3FFF)];
			rq[0] = 0x17; rq[1] = d[0]; rq[2] = d[1]; n = 3;
			break;
		}
		default: rq[0] = 0x18; rq[1] = sel[rnd() % 4]; rq[2] = rnd() % 3 ? 0xFF : 0; rq[3] = 0; n = 4; break;
		}
		if (dup < 0 && rnd() % 8 == 0) rq[1 + rnd() % 3] = (uint8_t)rnd();
		if (rnd() % 10 == 0) n = (uint16_t)(1 + rnd() % 6);
		if (k % 10 == 0) { rq[0] = 0x18; rq[1] = 0; rq[2] = 0xFF; rq[3] = 0; n = 4; }
		dcase_init(&c, "", rnd() % 5 ? 0x7B1 : 0x7DF, 300);
		snprintf(c.name, sizeof c.name, "DTC #%d %02X %02X%02X%02X+%u", k, rq[0], rq[1], rq[2], rq[3], n);
		c.req[0] = rq; c.n[0] = n; c.nreq = 1;
		if (rnd() & 1) { c.fc[0][1] = (uint8_t)(rnd() % 9); c.fc[0][2] = (uint8_t)(rnd() % 30); }
		if (run_case(&c, &dx, NULL, &hung)) TEST_FAIL_MESSAGE(c.name);
		rsp_count();
	}
	printf("DTC 서비스: 1500 사례 같음 (행을 거의 다 채운 것 %d, 같은 DTC 여러 행 %d), 긍정 응답 14 %u, 17 %u, 18 %u, 부정 %u, 가장 긴 응답 %d 바이트\n", full, dups, rsp_n[0], rsp_n[1],
	       rsp_n[2], rsp_n[3], rsp_max);
	cov_add();
	emu_destroy(e);
	e = keep;
	nv_load();
	TEST_ASSERT_TRUE(rsp_n[0] > 50 && rsp_n[1] > 100 && rsp_n[2] > 200 && rsp_n[3] > 50 && rsp_max > 200);
}

/* ------------------------------------------------------------ 전원 켬부터: DTC 저장 → 전원 끊기 → 18/17 → 14 → 다시 읽기 */

static int boot_pair(const char *ctx)
{
	emu_regs r, out;
	int bad = 0;
	for (uint16_t a = 0x3559; a <= 0x355B; a++) ew8(a, (uint8_t)(rnd() | 1));   /* 초기화가 지우는지 보이게 */
	dprep();
	emu_get_regs(e, &r);
	r.ccr |= 0x50;
	r.sp = 0x3F00;
	emu_stub_clear(e);
	for (unsigned i = 0; i < NSTUB; i++) emu_stub(e, stub_fns[i], 0);
	emu_mem_trace_range(e, true, 0x44, TR_TCNT);
	int res = emu_call(e, 0xF9, 0x8F0F, true, &r, NULL, 0, &out, 20000000);
	emu_mem_trace(e, false);
	if (res != EMU_CALL_RETURNED) { printf("  [%s] 원본 초기화 실행 실패 %d\n", ctx, res); return 1; }
	bad += after_ocall(ctx);
	spas_init();
	on = 0;
	collect_o_append();
	collect_c();
	return bad + calls_cmp(ctx) + ram_diff(ctx) + bgnd_diff(ctx) + nv_diff(ctx, 1);
}

/* 전원을 끊었다 켠다(warm = 0) 또는 리셋(1). D-Flash 는 양쪽이 그대로 가지고 간다 */
static int power_cycle(const char *ctx, int warm)
{
	int bad = nv_diff(ctx, 1);
	if (warm) emu_reset_warm(e); else emu_reset(e);
	nv_run_to(0x7E4F0F);
	emu_us_enable(e, false);
	emu_write_global(e, 0x4D, nv_timer_regs[1]);
	emu_write_global(e, 0x6E, nv_timer_regs[2]);
	emu_write_global(e, 0x46, nv_timer_regs[0]);
	{ size_t bn; emu_bgnd_log(e, &bn, &bgnd_seen); }
	drain_tx();
	if (!warm) memset(&can_drv, 0, sizeof can_drv);
	stubs_reset();
	c_from_emu();                                  /* 시작 코드가 채운 RAM */
	emu_read_block(e, 0x0F0000u + NV_G_LO, nv_g, sizeof nv_g);
	hal_pc_nv_log_clear();
	emu_nv_log(e, &nv_evt0);
	bad += nv_diff(ctx, 1);                        /* 다시 켜는 동안 Flash 는 바뀌지 않는다 */
	return bad + boot_pair(ctx);
}

static int sy_n, sy_feed;
static int sys_slots(const char *ctx)
{
	int bad = 0;
	emu_regs out;
	if (sy_n++ & 1) {                              /* 20 ms 슬롯 4, 5, 6 */
		if (!(bad += l_call(ctx, 0xF1, 0x802C, 0, NULL, 0, &out))) { cyc_periodic(); bad += l_cmp(ctx); }
		if (!bad) bad += cfg_op(ctx, CO_PER);
		if (!bad) bad += cfg_op(ctx, CO_FSTEP);
		if (!bad) bad += dem_tick(ctx);
	}
	if (!bad) bad += cfg_op(ctx, CO_DEF);
	if (!bad) bad += cfg_op(ctx, CO_IDLE);
	if (sy_feed && !bad) {                         /* 정상 CAN 수신: 수신 끊김 DTC 가 새로 생기지 않게 */
		static const int ids[] = { RX_690, RX_580, RX_4F1, RX_4B1, RX_47F, RX_43F, RX_428, RX_392, RX_350, RX_220, RX_1F1, RX_153 };
		for (unsigned i = 0; i < sizeof ids / sizeof ids[0] && !bad; i++) {
			if ((unsigned)sy_n % 4 != i % 4) continue;
			uint8_t d[8] = { 0 };
			fill_valid(ids[i], d);
			bad += dem_rx(ctx, (uint16_t)can_rx_tab[ids[i]].id, d);
		}
	}
	return bad;
}

static int sys_run(const char *name, int steps)
{
	char ctx[80];
	int bad = 0, hung = 0;
	for (int i = 0; i < steps && !bad; i++) {
		snprintf(ctx, sizeof ctx, "%s 단계 %d", name, i);
		bad += dstep(ctx, NULL, 0, &hung);
		if (hung) { printf("  [%s] 제자리 루프\n", ctx); bad++; }
	}
	return bad;
}

/* 요청 하나를 양쪽에 보내고 원본(= C, 비교함)이 낸 응답 전체를 돌려준다. 음수 = 다름 */
static uint8_t sy_rsp[600];
static int sys_req(const char *name, const uint8_t *rq, uint16_t n)
{
	int bad = 0, hung = 0, len = 0, got = 0, fc = 0;
	char ctx[80];
	memset(sy_rsp, 0, sizeof sy_rsp);
	for (int st = 0; st < 400 && !bad; st++) {
		uint8_t f[8];
		memset(f, 0x55, 8);
		if (st == 0) { f[0] = (uint8_t)n; memcpy(f + 1, rq, n); }
		if (fc) { f[0] = 0x30; f[1] = 0; f[2] = 0; }
		snprintf(ctx, sizeof ctx, "%s 요청 단계 %d", name, st);
		bad += dstep(ctx, st == 0 || fc ? f : NULL, 0x7B1, &hung);
		fc = 0;
		if (hung) return -1;
		for (int k = 0; k < nseen; k++) {
			if (seen[k].id != 0x7B9) continue;
			const uint8_t *d = seen[k].data;
			if (d[0] >> 4 == 0) { len = d[0]; memcpy(sy_rsp, d + 1, 7); got = len; }
			else if (d[0] >> 4 == 1) { len = (d[0] & 15) << 8 | d[1]; memcpy(sy_rsp, d + 2, 6); got = 6; fc = 1; }
			else if (d[0] >> 4 == 2 && got + 7 < (int)sizeof sy_rsp) { memcpy(sy_rsp + got, d + 1, 7); got += 7; }
		}
		if (len && got >= len && sy_rsp[0] != 0x7F) break;
		if (len && sy_rsp[0] == 0x7F && sy_rsp[2] != 0x78) break;
	}
	return bad ? -1 : len;
}

typedef struct { int n; uint8_t d[98][3]; } dtc_list;
static int sys_list(const char *name, dtc_list *l)
{
	static const uint8_t rq[] = { 0x18, 0x00, 0xFF, 0x00 };
	int len = sys_req(name, rq, 4);
	l->n = 0;
	if (len < 2 || sy_rsp[0] != 0x58) { printf("  %s: 응답 %d 바이트 %02X %02X %02X\n", name, len, sy_rsp[0], sy_rsp[1], sy_rsp[2]); return 1; }
	l->n = sy_rsp[1];
	if (l->n > 80) return 1;
	for (int i = 0; i < l->n; i++) memcpy(l->d[i], sy_rsp + 2 + 3 * i, 3);
	printf("  %s: DTC %d 개", name, l->n);
	for (int i = 0; i < l->n && i < 14; i++) printf(" %02X%02X/%02X", l->d[i][0], l->d[i][1], l->d[i][2]);
	printf("%s\n", l->n > 14 ? " …" : "");
	return 0;
}
static int dtc_find(const dtc_list *l, const uint8_t *d)
{
	for (int i = 0; i < l->n; i++) if (l->d[i][0] == d[0] && l->d[i][1] == d[1]) return i;
	return -1;
}

/* C 가 쓴 D-Flash 로 원본 펌웨어 전체를 그대로 켜서(대역 없음) 18 로 읽는다 */
static int nat_list(const uint8_t *img, dtc_list *l)
{
	static uint8_t cp[HAL_NV_SIZE];
	memcpy(cp, img, sizeof cp);
	emu_t *k = emu_create(pf, cp);
	emu_run_ticks(k, 200, 1000000000ull);
	emu_can_frame f = { .id = 0x7B1, .dlc = 8, .data = { 0x04, 0x18, 0x00, 0xFF, 0x00 } }, t;
	uint8_t r[600];
	int len = 0, got = 0;
	while (emu_can_pop_tx(k, &t, NULL)) {}
	emu_can_push(k, &f);
	for (int i = 0; i < 400 && (len == 0 || got < len); i++) {
		emu_run_ticks(k, 1, 100000000ull);
		while (emu_can_pop_tx(k, &t, NULL)) {
			if (t.id != 0x7B9) continue;
			if (t.data[0] >> 4 == 0) { len = t.data[0]; memcpy(r, t.data + 1, 7); got = len; }
			else if (t.data[0] >> 4 == 1) {
				len = (t.data[0] & 15) << 8 | t.data[1]; memcpy(r, t.data + 2, 6); got = 6;
				emu_can_frame fc = { .id = 0x7B1, .dlc = 8, .data = { 0x30, 0, 0 } };
				emu_can_push(k, &fc);
			} else if (t.data[0] >> 4 == 2 && got + 7 < 600) { memcpy(r + got, t.data + 1, 7); got += 7; }
		}
	}
	emu_destroy(k);
	l->n = len >= 2 && got >= len && r[0] == 0x58 ? r[1] : -1;
	if (l->n > 98) l->n = 98;
	for (int i = 0; i < l->n; i++) memcpy(l->d[i], r + 2 + 3 * i, 3);
	return l->n < 0;
}

static void test_dtc_reset(void)
{
	emu_t *keep = e;
	nv_timer_regs[0] = emu_read_global(e, 0x46);
	nv_timer_regs[1] = emu_read_global(e, 0x4D);
	nv_timer_regs[2] = emu_read_global(e, 0x6E);
	e = emu_create(pf, df);
	nv_load();
	d_slots = sys_slots;
	sy_n = sy_feed = 0;
	d_nv_hold = 0;
	nv_erases = nv_programs = 0;
	static const uint8_t r14[] = { 0x14, 0xFF, 0x00 };
	static dtc_list a, b, c0;
	char nm[64];
	int bad = 0, cycles = 0;

	/* 1) 켜고 CAN 이 없는 채로 둔다: 수신 끊김 DTC 가 저절로 생긴다 */
	bad += power_cycle("켬 1", 0); cycles++;
	if (!bad) bad += sys_run("켬 1", 500);
	printf("  켬 1: NV 상태 %u 읽기 %u/%u 작업 %04X 요청 %u 단계 %02X 방식 %u 사양 상태 %u 틱 %u bad %d\n", eb(NV_ST), eb(NV_LD_ST), eb(NV_LD_BLK), ew(NV_STAT), eb(NV_COP), eb(NV_STEP), eb(NV_MODE), eb(0x1380), sy_n, bad);
	TEST_ASSERT_EQUAL_HEX8(6, eb(NV_ST));
	TEST_ASSERT_EQUAL_HEX8(9, eb(0x1380));
	TEST_ASSERT_EQUAL_HEX8(1, eb(0x136A));
	/* 2) 여러 행을 고장으로 */
	if (!bad) bad += dem_fop("마스크 켬", 0xBEE9, 0, 0, 0xFFFFFFFFu);
	static const uint8_t rows[] = { 0x02, 0x10, 0x1B, 0x25, 0x31 };
	for (unsigned i = 0; i < sizeof rows && !bad; i++) if (row_fam(rows[i]) != 5) bad += drive_row(rows[i], 1, 0);
	if (!bad) bad += sys_run("저장", 300);
	if (!bad) bad += sys_list("저장한 뒤 18", &a);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(a.n > 3);

	/* 3) 전원을 끊었다 켜고 18, 행마다 17 */
	sy_feed = 1;
	bad += power_cycle("켬 2", 0); cycles++;
	if (!bad) bad += sys_run("켬 2", 110);
	if (!bad) bad += sys_list("전원을 껐다 켠 뒤 18", &b);
	TEST_ASSERT_EQUAL_INT(0, bad);
	int kept = 0;
	for (int i = 0; i < b.n; i++) kept += dtc_find(&a, b.d[i]) >= 0;
	for (int i = 0; i < b.n && !bad; i++) {
		uint8_t rq[] = { 0x17, b.d[i][0], b.d[i][1] };
		snprintf(nm, sizeof nm, "17 %02X%02X", rq[1], rq[2]);
		int len = sys_req(nm, rq, 3);
		if (len < 0) bad++;
		else if (i < 3) { printf("  %s →", nm); for (int k = 0; k < len; k++) printf(" %02X", sy_rsp[k]); printf("\n"); }
	}
	printf("  전원을 끊어도 남은 DTC %d / %d\n", kept, a.n);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(kept > 3);
	/* C 가 쓴 Flash 를 원본 펌웨어 전체가 읽는다 */
	TEST_ASSERT_EQUAL_INT(0, nat_list(hal_pc_nv_image(), &c0));
	int nat = 0;
	for (int i = 0; i < b.n; i++) nat += dtc_find(&c0, b.d[i]) >= 0;
	printf("  C 가 쓴 D-Flash 로 원본 전체를 켜서 18: DTC %d 개, 위 %d 개 가운데 %d 개가 있음\n", c0.n, b.n, nat);
	TEST_ASSERT_EQUAL_INT(b.n, nat);

	/* 4) 14 FF 00 → 바로 18 → NV 쓰기가 끝날 때까지 → 18 → 전원 → 18 */
	int len = sys_req("14 FF 00", r14, 3);
	TEST_ASSERT_EQUAL_INT(3, len);
	TEST_ASSERT_EQUAL_HEX8(0x54, sy_rsp[0]);
	bad += sys_list("지운 바로 뒤 18", &a);
	int an = a.n;
	if (!bad) bad += sys_run("지운 뒤", 300);
	if (!bad) bad += sys_list("지우고 3초 뒤 18", &a);
	bad += power_cycle("켬 3", 0); cycles++;
	if (!bad) bad += sys_run("켬 3", 110);
	if (!bad) bad += sys_list("지우고 전원을 껐다 켠 뒤 18", &b);
	TEST_ASSERT_EQUAL_INT(0, bad);
	int hist = 0;
	for (int i = 0; i < b.n; i++) hist += (b.d[i][2] & 0x60) == 0x20;
	TEST_ASSERT_TRUE(an <= 2);
	TEST_ASSERT_TRUE(b.n <= 2);
	(void)hist;

	/* 5) 저장·지우기 도중에 전원을 끊거나 리셋한다 */
	for (int k = 0; k < 14 && !bad; k++) {
		snprintf(nm, sizeof nm, "끊기 %d", k);
		sy_feed = (int)(rnd() & 1);
		bad += dem_fop("마스크 켬", 0xBEE9, 0, 0, 0xFFFFFFFFu);
		for (int i = 0; i < 6 && !bad; i++) {
			uint8_t r = rrow();
			if (row_fam(r) != 5 && row_fam(r) != 4) bad += drive_row(r, (int)(rnd() % 4 != 0), 0);
		}
		if (!bad && rnd() % 3 == 0 && sys_req("도중 14", r14, 3) < 0) bad++;
		if (!bad) bad += sys_run(nm, (int)(rnd() % 40));
		if (!bad) bad += power_cycle(nm, (int)(k % 3 == 2));
		cycles++;
		if (!bad) bad += sys_run(nm, 90 + (int)(rnd() % 40));
		if (!bad) bad += sys_list(nm, &a);
	}
	printf("전원·리셋 시나리오: 다시 켬 %d 번, Flash 쓰기 %u·지우기 %u 명령, D-Flash 32 KiB·RAM·응답 모두 같음\n", cycles, nv_programs, nv_erases);
	d_slots = NULL;
	cov_add();
	emu_destroy(e);
	e = keep;
	nv_load();
	TEST_ASSERT_EQUAL_INT(0, bad);
}

/* ------------------------------------------------------------ 빈 D-Flash 로 켜기: 처음 값 → 사양 묶음 옮기기 → 사양 준비됨 */

/* 원본 펌웨어 전체를 이 D-Flash·레코드 자리로 켜고 NV 영상과 사양 RAM 을 가져온다 */
static void nat_cfg(const uint8_t *dfl, const uint8_t *rec, int ticks, uint8_t *img, uint8_t *cr)
{
	emu_t *k = emu_create(pf, dfl);
	emu_write_block(k, REC_G, rec, CFG_REC_SIZE);
	emu_run_ticks(k, (uint32_t)ticks, 30000000000ull);
	emu_read_block(k, G(NV_IMG_LO), img, NV_IMG_HI - NV_IMG_LO);
	emu_read_block(k, G(CFG_LO), cr, CFG_HI - CFG_LO);
	emu_destroy(k);
}

/* 사양이 준비될 때까지 (steps 단계 안에). 걸린 단계 수, 못 되면 -1 */
static int spec_up(const char *name, int steps, int *bad)
{
	for (int i = 0; i < steps && !*bad; i += 5) {
		*bad += sys_run(name, 5);
		if (eb(0x1380) == 9 && eb(0x15A1) == 1 && eb(0x159F) == 0xFF && eb(0x15A0) == 0xFF) return i + 5;
	}
	return -1;
}

static int spec_same(const char *name, uint8_t set)   /* NV +234 이 "표 + 레코드" 와 같은가 (원본과의 비교와 따로, 뜻을 확인) */
{
	uint8_t want[0x40A], got[0x40A];
	memcpy(want, cfg_spec_rom + set * 0x40Au, sizeof want);
	int over = 0;
	for (int i = 0; i < sp_n; i++) {
		const uint8_t *h = cfg_rec + 4 + sp_at[i];
		if (h[0] != set) continue;
		memcpy(want + (h[1] << 4 | h[2] >> 4), h + 4, (size_t)((h[2] & 15) << 8 | h[3]));
		over++;
	}
	emu_read_block(e, G(NV_IMG_LO + 0x234), got, sizeof got);
	int same = memcmp(want, got, sizeof want) == 0 && eb(NV_IMG_LO + 0x1FF) == set && eb(NV_IMG_LO + 0x63E) == 0xA5;
	printf("  %s: 묶음 %u, 레코드 %d 개 덮음, NV +234 %s\n", name, set, over, same ? "맞음" : "틀림");
	return !same;
}

static void test_spec_boot(void)
{
	tr_lite = 1;                                      /* 레코드가 긴 표에서는 원본이 한 번에 65536 번 넘게 메모리를 건드린다 */
	static uint8_t blank[EMU_DFLASH_SIZE], img[NV_IMG_HI - NV_IMG_LO], cimg[NV_IMG_HI - NV_IMG_LO];
	uint8_t cr[CFG_HI - CFG_LO];
	emu_t *keep = e;
	nv_timer_regs[0] = emu_read_global(e, 0x46);
	nv_timer_regs[1] = emu_read_global(e, 0x4D);
	nv_timer_regs[2] = emu_read_global(e, 0x6E);
	memset(blank, 0xFF, sizeof blank);
	e = emu_create(pf, blank);
	nv_run_to(0x7E4F0F);                           /* 부트로더(FF 페이지)가 앱에 앞서 D-Flash 0000–01FF 를 만든다: 옮기는 범위 밖 */
	nv_load();
	d_slots = sys_slots;
	sy_n = 0; sy_feed = 1;
	d_nv_hold = 0;
	nv_erases = nv_programs = 0;
	int bad = 0, n;

	/* 1) 빈 D-Flash, 원본 그대로의 (빈) 레코드 자리 */
	sp_n = 0;
	bad += power_cycle("빈 D-Flash", 0);
	n = spec_up("빈 D-Flash", 700, &bad);
	printf("  빈 D-Flash: %d 단계(10 ms) 뒤 사양 준비됨 %u\n", n, eb(0x136A));
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(n > 0);
	TEST_ASSERT_EQUAL_HEX8(1, eb(0x136A));
	TEST_ASSERT_EQUAL_INT(0, spec_same("빈 D-Flash", 0));
	nat_cfg(blank, cfg_rec_rom, 1000, img, cr);
	emu_read_block(e, G(NV_IMG_LO), cimg, sizeof cimg);
	TEST_ASSERT_EQUAL_INT(0, memcmp(img + 0x1F1, cimg + 0x1F1, 9));
	TEST_ASSERT_EQUAL_INT(0, memcmp(img + 0x1FF, cimg + 0x1FF, 0x63F - 0x1FF));
	TEST_ASSERT_EQUAL_INT(0, memcmp(cr + (0x136F - CFG_LO), cfg_ram + (0x136F - CFG_LO), 13));
	printf("  원본 전체를 빈 D-Flash 로 켠 것과 사양 부호·NV +1FF–+63E·136F–137B 가 같음\n");

	/* 2) 껐다 켠다. 사양 부호가 비어 있어 줄 값(+213)은 켤 때마다 다시 쓰지만 묶음은 옮기지 않는다 */
	bad += sys_run("저장", 60);
	bad += power_cycle("다시 켬", 0);
	int moved = 0;
	for (n = 0; n < 500 && !bad && eb(0x1380) != 9; n += 5) { bad += sys_run("다시 켬", 5); moved += eb(0x15A1) > 1; }
	printf("  다시 켬: %d 단계 뒤 준비됨, 묶음 옮기기 %d\n", n, moved);
	TEST_ASSERT_EQUAL_INT(0, bad);
	TEST_ASSERT_TRUE(n < 500 && moved == 0);

	/* 3) 레코드가 있는 P-Flash: 묶음을 바꾸고, 옮기는 도중에 전원을 끊는다 */
	int over = 0, cut = 0;
	for (int ok = 0; !ok; ) {                             /* 묶음 0–8 가운데 셋 이상에 레코드가 있는 표 하나. P-Flash 라 도중에 바뀌지 않는다 */
		unsigned sets = 0;
		spec_area(80);
		for (int i = 0; i < sp_n; i++) {
			uint8_t *h = sp_area + 4 + sp_at[i];
			if ((h[1] << 4 | h[2] >> 4) + ((h[2] & 15) << 8 | h[3]) > 0x40A) { h[1] = 0; h[2] &= 0x0F; }
			if (h[0] < 9 && h[3]) sets |= 1u << h[0];
		}
		ok = __builtin_popcount(sets) >= 3;
	}
	emu_write_block(e, REC_G, sp_area, sizeof sp_area);
	for (int k = 0, at_rec = 0; k < 6 && !bad; k++) {
		char nm[64];
		uint8_t was = eb(NV_IMG_LO + 0x1FF), set = was;
		for (; set == was || set > 8; at_rec++) set = sp_area[4 + sp_at[at_rec % sp_n]];
		snprintf(nm, sizeof nm, "묶음 %u 로", set);
		ew8(0x15A0, set);
		if (k & 1) {
			static const uint8_t at[] = { 6, 0xB, 4 };     /* 통째 표를 옮기는 중, 다 옮기고 표시만 남음, 번호를 쓰기 전 */
			for (n = 0; n < 1000 && !bad && eb(0x15A1) != at[k / 2]; n++) bad += sys_run(nm, 1);      /* 레코드가 긴 표는 200 단계를 넘긴다 */
			if (n == 1000) { printf("  %s: 단계 %X 를 못 봄\n", nm, at[k / 2]); bad++; }
			cut++;
			if (k != 3) bad += sys_run(nm, 40 * (k / 2));      /* 일부가 D-Flash 에 내려간 뒤에 */
			bad += power_cycle(nm, k == 3);
		}
		n = spec_up(nm, 1000, &bad);
		if (bad || n < 0) { printf("  %s: 끝나지 않음 (단계 %X, 준비 %u)\n", nm, eb(0x15A1), eb(0x1380)); bad++; break; }
		uint8_t now = eb(NV_IMG_LO + 0x1FF);
		if (!(k & 1) && now != set) { printf("  %s: 묶음 번호 %u\n", nm, now); bad++; }
		bad += spec_same(nm, now);
		over++;
	}
	tr_lite = 0;
	printf("빈 D-Flash·묶음 바꾸기 부팅: 묶음 %d 번 바꿈(도중에 끊음 %d), Flash 쓰기 %u·지우기 %u 명령, 모두 같음\n", over, cut, nv_programs, nv_erases);
	d_slots = NULL;
	cfg_rec = cfg_rec_rom;
	cov_add();
	emu_destroy(e);
	e = keep;
	nv_load();
	TEST_ASSERT_EQUAL_INT(0, bad);
}
