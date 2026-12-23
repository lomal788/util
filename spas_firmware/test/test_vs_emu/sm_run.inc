/* 주차 상태 기계: 원본 전체를 전원 켬부터 돌리며 C 를 견준다 (test_main.c 가 포함한다)
 *
 *   나란히   원본이 아래 표의 함수에 들어갈 때마다 같은 자리에서 C 를 부른다. 이미 옮긴 표시등·PAS·주차 RAM(pas.* park.*)은 C 가 0틱부터 자기 값을
 *            이어 가고, 다른 모듈이 쓴 바이트만 원본에서 받는다. 나머지 RAM 은 들어갈 때 원본에서 받는다. RAM·대역 호출·인자·BGND·표시등 출력을 견준다.
 *   C 혼자   같은 입력(버스·스위치·전압·에코)으로 C 를 0틱부터 끝까지 따로 돌려 390·505 프레임 전부(8바이트와 보낸 틱)와 모드·표시등을 틱마다 견준다.
 *
 * 소리(부저)는 원본이 PWM·핀을 쓴 차례와 값을 두 쪽 모두에서 견준다.
 */

/* ------------------------------------------------------------ 견주는 함수 */
typedef struct { uint8_t pg; uint16_t pc; void (*fn)(void); } sr_ent;
static void sr_snd_init(void) { snd_init(0x74, 0x5D); }
static const sr_ent sr_f[] = {
	{ 0xF6, 0x8000, adc_init }, { 0xE1, 0x8188, led_init }, { 0xF9, 0x8250, pwr_dem_init }, { 0xF7, 0xB865, way_init }, { 0xF8, 0x82B1, sw_init }, { 0xF9, 0x8381, st_init },
	{ 0xF5, 0xA843, pas_init }, { 0xF1, 0x87A2, park_init }, { 0xF9, 0x8120, pwr_init }, { 0xF4, 0xB77D, warn_init }, { 0xF5, 0xB231, pas_b231 }, { 0xF5, 0xB290, pas_b290 },
	{ 0xF6, 0x8029, adc_start }, { 0xF6, 0x8047, adc_read }, { 0xF9, 0x812D, pwr_judge }, { 0xF9, 0x8266, pwr_dem_mask }, { 0xF8, 0x82E9, sw_sample }, { 0xF5, 0xA8D2, pas_common },
	{ 0xF9, 0x82A8, pwr_dem }, { 0xF7, 0xB90D, way_slot1 }, { 0xF8, 0x8389, sw_step }, { 0xF9, 0x8001, slot_8001 }, { 0xF9, 0xA996, steer_test },
	{ 0xF9, 0x8012, slot_8012 }, { 0xF9, 0x8023, slot_8023 }, { 0xF4, 0xB866, warn_slot3 }, { 0xF2, 0x8042, turn_slot3 }, { 0xF5, 0xA9B5, pas_slot4 }, { 0xF9, 0x83AD, st_slot4 },
	{ 0xF9, 0xB177, park_slot5 }, { 0xE1, 0x81AD, led_step }, { 0xF4, 0x9DAA, can_net_slot7 }, { 0xF4, 0xA5B5, can_net_slot8 },
	{ 0xF3, 0x8A8B, sr_snd_init }, { 0xF3, 0x8B16, snd_tick }, { 0xF3, 0x8B1B, snd_slot02 }, { 0xF3, 0x8B24, snd_slot3 },
	{ 0xF7, 0xB949, way_slot13 }, { 0xF8, 0x838E, sw_slot13 }, { 0xF5, 0xAA26, pas_slot13 }, { 0xF4, 0xA604, comm_dtc_wait }, { 0xF8, 0x84AB, reload_all },
};
#define SR_N ((int)(sizeof sr_f / sizeof sr_f[0]))
#define SR_G(pg, a) (0x400000u | (uint32_t)(pg) << 14 | ((a) & 0x3FFFu))

#define SR_TICK 0x7E4FC4u                     /* F9:8FC4 공통 묶음의 머리 = 새 틱 */
static uint8_t *sr_hot;                       /* 글로벌 주소 → 1 틱, 2+ 함수, FB 소리 출력, FF 스택 값을 읽는 곳 */
static int sr_ticks, sr_ct = -1;             /* C 혼자 돌 때의 틱 */

static int sr_own(const can_ram_entry *m) { return !strncmp(m->name, "pas.", 4) || !strncmp(m->name, "park.", 5); }
static const struct { uint32_t pc; uint8_t s; } sr_head[6] = { { 0x7E505A, 4 }, { 0x7E506F, 5 }, { 0x7E5084, 6 }, { 0x7E5095, 7 }, { 0x7E509E, 8 }, { 0x7E50A7, 13 } };     /* 슬롯의 머리 F9:905A … */
#define SR_B516T 0x7E35F6u                   /* F8:B516 이 TCNT 를 읽고 돌아온 자리 */
static void sr_setup(void)
{
	if (sr_hot) return;
	sr_hot = calloc(0x400000, 1);
	TEST_ASSERT_TRUE(sr_hot && SR_N < 100);
	sr_hot[SR_TICK - 0x400000] = 1;
	for (int i = 0; i < SR_N; i++) sr_hot[SR_G(sr_f[i].pg, sr_f[i].pc) - 0x400000] = (uint8_t)(2 + i);
	sr_hot[SNO_PC_INIT - 0x400000] = sr_hot[SNO_PC_PITCH - 0x400000] = sr_hot[SNO_PC_OUT - 0x400000] = 0xFB;
	sr_hot[SR_B516T - 0x400000] = 0xFD;
	for (int i = 0; i < 6; i++) sr_hot[sr_head[i].pc - 0x400000] = 0xFC;
	sr_hot[0x7C4C12 - 0x400000] = 0xFE; sr_hot[0x7C58C7 - 0x400000] = 0xFF;
}
static void c_poke(uint16_t a, uint8_t v)     /* C 쪽 RAM 한 바이트를 원본 주소로 */
{
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (a < m->addr || a >= m->addr + m->size) continue;
		uint8_t b[4096];
		if (m->kind == 2) { ((uint8_t *)m->ptr)[a - m->addr] = v; return; }
		entry_to_bytes(m, b); b[a - m->addr] = v; entry_from_bytes(m, b);
		return;
	}
	TEST_FAIL_MESSAGE("대응표에 없는 주소");
}
/* ------------------------------------------------------------ 입력 (양쪽에 똑같이) */
static struct {
	int c;                                    /* 1 = C 혼자 도는 쪽에 넣는 중 */
	int gear, kmh, temp, mdps, torque, angle, fail, yaw, esc, clu4f1, clu580;
	unsigned drop, bad;                       /* 보내지 않을 프레임, 검사값·무효 값을 틀릴 프레임 */
	unsigned seq, pulse;
	double acc;
	int pm7, pe3, pj7;                        /* 1 = Low */
	int closed;                               /* 1 = MDPS 가 390 의 상태에 맞춰 답한다 */
	int wait;
	int lamp[2];                              /* 표시등 전류 */
	int w4; uint8_t w[4];                     /* 1 = 바퀴마다 다른 펄스 */
} iv;
enum { F1F1 = 1, F43F = 2, F350 = 4, F4F1 = 8, F47F = 0x10, F690 = 0x20, F392 = 0x40, F4B1 = 0x80, F220 = 0x100, F153 = 0x200, F580 = 0x400, F428 = 0x800 };
static hal_can_frame iv_q[64];
static int iv_qn;
static void iv_wr(uint16_t a, uint8_t v) { if (iv.c) c_poke(a, v); else ew8(a, v); }
static void iv_can(unsigned bit, uint32_t id, uint8_t n, const uint8_t *d)
{
	if (iv.drop & bit) return;
	if (!iv.c) { u_can(id, n, d); return; }
	TEST_ASSERT_TRUE(iv_qn < 64);
	iv_q[iv_qn] = (hal_can_frame){ .id = id, .dlc = n };
	memcpy(iv_q[iv_qn++].data, d, n);
}
static void iv_pm7(int down) { iv.pm7 = down; if (iv.c) hal_pc_din_set(HAL_IN_SPAS_SWITCH, down); else emu_port_input(e, 0x250, 0x80, down ? 0 : 0x80); }
static void iv_pe3(int down) { iv.pe3 = down; if (iv.c) hal_pc_din_set(HAL_IN_PAS_SWITCH, down); else emu_port_input(e, 0x08, 0x08, down ? 0 : 0x08); }
static void iv_pj7(int low) { iv.pj7 = low; if (iv.c) hal_pc_din_set(HAL_IN_PJ7, low); else emu_port_input(e, 0x268, 0x80, low ? 0 : 0x80); }
static void iv_an3(int v) { if (iv.c) hal_pc_ain_set(HAL_AIN_SND, (uint8_t)v); else emu_atd_set(e, 3, (uint16_t)(v << 4)); }      /* 부저 되읽기 */
static void iv_volt(int ain, int v) { if (iv.c) hal_pc_ain_set(ain ? HAL_AIN_VOLT : HAL_AIN_POWER, (uint8_t)v); else emu_atd_set(e, ain ? 2 : 0, (uint16_t)(v << 4)); }
static void iv_lamp(int i, int on) { iv.lamp[i] = on; if (!iv.c) emu_atd_link(e, i ? 8 : 6, 0x258, i ? 0x40 : 0x80, (uint16_t)(on << 4), 0); }
static emu_us_echo iv_new[8][3];
static uint32_t iv_newm;
static void iv_put(int c, int kind, emu_us_echo x)
{
	if (iv.c) so_echo[c][kind] = x;
	else (kind == 0 ? emu_us_set_echo : kind == 1 ? emu_us_set_echo_diag : emu_us_set_echo_side)(e, (uint8_t)c, x.count ? &x : NULL);
}
/* 거리 cm + 0.5 (문턱이 cm 단위라, 딱 맞는 거리는 에코를 재는 2 µs 의 차이로 갈린다. 0 = 없음, -1 = 센서가 응답하지 않음). kind 0 앞뒤 2 옆 */
static void iv_echo(int c, int kind, int cm)
{
	emu_us_echo x = { 0 };
	if (kind == 1) { if (cm >= 0) { x.count = 2; x.p[0].start_us = 1200; x.p[0].width_us = 700; x.p[1].start_us = 2500; x.p[1].width_us = 300; } }
	else if (cm >= 0) { x.count = cm > 0 ? 2 : 1; x.p[0].width_us = 700; if (cm > 0) { x.p[1].start_us = (uint16_t)(cm * 583 / 10 + 29); x.p[1].width_us = 320; } }
	iv_new[c][kind] = x; iv_newm |= 1u << (c * 3 + kind);
}
static void iv_swap(void)                     /* so_echo_swap */
{
	for (int c = 0; iv_newm && c < 8; c++) for (int kind = 0; kind < 3; kind++) if (iv_newm >> (c * 3 + kind) & 1) iv_put(c, kind, iv_new[c][kind]);
	iv_newm = 0;
}
static void iv_all(int cm) { for (int c = 0; c < 8; c++) { iv_echo(c, 0, cm); iv_echo(c, 1, cm); iv_echo(c, 2, cm); } }
static void iv_diag(int n, const uint8_t *q)  /* 물리 주소 한 프레임 */
{
	uint8_t d[8] = { (uint8_t)n };
	memcpy(d + 1, q, (size_t)n);
	iv_can(0, 0x7B1, 8, d);
}
#define IV_DIAG(...) do { static const uint8_t q_[] = { __VA_ARGS__ }; iv_diag((int)sizeof q_, q_); } while (0)
static uint8_t iv_sum(uint8_t *d) { uint8_t s = 0; for (int i = 0; i < 7; i++) s = (uint8_t)(s + d[i]); return s; }
static void iv_reset(int c) { memset(&iv, 0, sizeof iv); iv.c = c; iv.temp = 120; iv.gear = 0; iv.mdps = 3; iv.torque = 0x800; iv.clu4f1 = 0; iv_qn = 0; }
static void iv_start(void)                    /* 첫 틱 앞 */
{
	iv_lamp(0, 0x7D); iv_lamp(1, 0x7D); iv_volt(0, 0x94); iv_volt(1, 0x7D); iv_pm7(0); iv_pe3(0); iv_pj7(0); iv_an3(0x28); iv_all(0);
}
static uint8_t sr_s35[6200 + 1];               /* 원본의 390 상태 [35AD]: C 혼자 돌 때도 이 값에 답한다 */
static void iv_mdps(int t)                     /* 실제 MDPS 처럼: 390 의 상태(35AD)를 보고 몇 번 뒤에 따라간다 */
{
	if (!iv.c && t <= 6200) sr_s35[t] = eb(0x35AD);
	int want = iv.mdps, s = sr_s35[t <= 6200 ? t : 6200];
	if (!iv.closed) return;
	want = s <= 1 ? 2 : s <= 3 ? 3 : s == 4 ? 4 : 5;
	if (want == iv.mdps) { iv.wait = 0; return; }
	if (++iv.wait > 12) { iv.mdps = want; iv.wait = 0; }
}
static void iv_bus(int t)
{
	double v = iv.kmh / 3.6;
	iv.acc += v * 0.005 / 0.02081;
	while (iv.acc >= 1) { iv.acc -= 1; iv.pulse = (iv.pulse + 1) % 0xFC; }
	if (t < 4) return;
	if (t % 4 == 0) {
		unsigned s = iv.bad & F1F1 ? 0xFFF : (unsigned)iv.kmh * 8u;
		uint8_t d[8] = { 0, 0, 0, 0, 0, (uint8_t)s, (uint8_t)((s >> 8 & 0xF) | (s & 0xF) << 4), (uint8_t)(s >> 4) };
		iv_can(F1F1, 0x1F1, 8, d);
	}
	if (t % 20 == 1) { uint8_t d[8] = { 0, (uint8_t)(iv.bad & F43F ? 0xF : iv.gear) }; iv_can(F43F, 0x43F, 8, d); }
	if (t % 20 == 3) { uint8_t d[8] = { 0x10, 0x20, 0, (uint8_t)iv.temp }; for (int i = 0; i < 7; i++) d[7] ^= d[i]; if (iv.bad & F350) d[7] ^= 0x55; iv_can(F350, 0x350, 8, d); }
	if (t % 20 == 5) { uint8_t d[4] = { (uint8_t)iv.clu4f1 }; iv_can(F4F1, 0x4F1, 4, d); }
	if (t % 20 == 7) { uint8_t d[8] = { (uint8_t)(iv.kmh ? 8 : 4) }; iv_can(F47F, 0x47F, 8, d); }
	if (t % 20 == 9) { uint8_t d[8] = { 0, 0, 0, 0, 0, (uint8_t)(iv.bad & F690 ? 0x18 : iv.gear == 7 ? 8 : 0) }; iv_can(F690, 0x690, 8, d); }
	if (t % 2 == 0) {
		iv_mdps(t);
		uint8_t d[8] = { (uint8_t)(iv.mdps | iv.fail << 4), (uint8_t)iv.torque, (uint8_t)(iv.torque >> 8 & 15), (uint8_t)iv.angle, (uint8_t)(iv.angle >> 8), (uint8_t)++iv.seq, 0x5A };
		d[7] = iv_sum(d);
		if (iv.bad & F392) d[7] ^= 0x55;
		iv_can(F392, 0x392, 8, d);
	}
	if (t % 4 == 1) {
		uint8_t p = (uint8_t)(iv.bad & F4B1 ? 0xFF : iv.pulse), *w = iv.w4 && p != 0xFF ? iv.w : (uint8_t[4]){ p, p, p, p }, d[8] = { w[0], w[1], w[2], w[3], (uint8_t)(iv.gear == 7 ? 0x60 : 0x50), (uint8_t)t };
		d[7] = iv_sum(d);
		iv_can(F4B1, 0x4B1, 8, d);
	}
	if (t % 2 == 1) { uint8_t d[8] = { 0, 0, 0xFF, (uint8_t)(iv.bad & F220 ? 7 : 3), 0, 0, 0xFF, 0x0F }; iv_can(F220, 0x220, 8, d); }
	if (t % 2 == 1) { uint8_t d[8] = { (uint8_t)(iv.bad & F153 ? 0x80 : 0), (uint8_t)iv.esc, 0, 0, 0, 0, (uint8_t)((t / 2 & 15) << 4) }; iv_can(F153, 0x153, 8, d); }
	if (t % 10 == 2) { uint8_t d[8] = { (uint8_t)iv.clu580 }; iv_can(F580, 0x580, 8, d); }
	if (t % 10 == 6) { uint8_t d[8] = { (uint8_t)t }; iv_can(F428, 0x428, 8, d); }
}

/* ------------------------------------------------------------ 소리 출력의 전체 기록 */
#define SS_MAX 60000
typedef struct { int16_t t; hal_pc_snd_op op; } ss_ent;
static ss_ent ss[2][SS_MAX];                  /* 0 원본, 1 C 혼자 */
static int ss_n[2];
static void ss_put(int w, int t, hal_pc_snd_op op) { TEST_ASSERT_TRUE(ss_n[w] < SS_MAX); ss[w][ss_n[w]++] = (ss_ent){ (int16_t)t, op }; }
static void ss_from_c(int t)
{
	uint32_t n;
	const hal_pc_snd_op *o = hal_pc_snd_log(&n);
	TEST_ASSERT_TRUE(n <= HAL_PC_SND_LOG);
	for (uint32_t i = 0; i < n; i++) ss_put(1, t, o[i]);
	hal_pc_snd_log_clear();
}
static int ss_cmp(const char *name, int ticks)       /* 차례와 값이 모두 같고, 틱은 원본이 한 틱까지 늦을 수 있다 */
{
	int bad = 0, late = 0, loud = 0, end = ticks - 2;
	for (int i = 0; ; i++) {
		int o = i < ss_n[0] && ss[0][i].t < end, c = i < ss_n[1] && ss[1][i].t < end;
		if (!o && !c) break;
		if (i < ss_n[0] && i < ss_n[1] && ss[0][i].op.kind == ss[1][i].op.kind && ss[0][i].op.v == ss[1][i].op.v && (ss[0][i].t == ss[1][i].t || ss[0][i].t == ss[1][i].t + 1)) {
			late += ss[0][i].t != ss[1][i].t; loud += ss[0][i].op.kind == HAL_PC_SND_OUT && (ss[0][i].op.v & 0x7F);
			continue;
		}
		bad++;
		for (int k = i; k < i + 4; k++) {
			printf("  [%s] 소리 %d 번째:", name, k);
			for (int w = 0; w < 2; w++) if (k < ss_n[w]) printf(" %s 틱 %d %d(%02X)", w ? "C" : "원본", ss[w][k].t, ss[w][k].op.kind, ss[w][k].op.v); else printf(" %s 없음", w ? "C" : "원본");
			printf("\n");
		}
		break;
	}
	printf("  소리 출력 %d 건(울림 %d) 견줌, 원본이 한 틱 늦음 %d, 다름 %d\n", ss_n[0], loud, late, bad);
	return bad;
}

/* ------------------------------------------------------------ 원본 쪽 */
static const uint16_t sr_w[] = { K_MODE, K_STAGE, K_PREV, K_SCREEN, K_SAY, K_WHY, K_F55, K_F56, K_F57, K_F58, K_F59, K_F5A, K_F5B, W_KIND, S_STEP, S_WHY, L_STEP, 0x35AD, L_WHY, L_GO, 0x2388, 0x238F, 0x361D, 0x361C, 0x3389,
	P_MODE, 0x116C, 0x116D, 0x1332, 0x1333, 0xA341, 0xA342, 0xA343, 0xA344, 0xA345, 0xA346, 0x26D5, 0x26D6, 0x26D7, 0x26E6, 0x26E4, 0x26E5, 0x2FB9, 0x356A, 0 };
#define SR_W ((int)(sizeof sr_w / sizeof sr_w[0]))            /* 끝 칸은 표시등 출력 PTP b7 b6 */
#define SR_TK 6200
static uint8_t sr_ow[SR_TK + 2][SR_W], sr_cw[SR_TK + 2][SR_W];
typedef struct { uint16_t t; uint16_t id; uint8_t d[8]; } sr_frame;
#define SR_FR 16000
static const uint16_t sr_id[] = { 0x390, 0x505, 0x65C, 0x65D, 0x65E, 0x65F, 0x68A, 0x68B, 0x68C, 0x68D };      /* 진단 응답 밖의 송신 전부 */
#define SR_IDN ((int)(sizeof sr_id / sizeof sr_id[0]))
static int sr_tx(uint32_t id) { for (int i = 0; i < SR_IDN; i++) if (sr_id[i] == id) return 1; return 0; }
static uint8_t sr_left;                       /* 68D 이름표의 끝 글자: 원본이 스택에서 가져온 값 (can_net.h 의 can_6xx_left) */
static uint8_t sr_on9[SR_TK + 2], sr_cn9[SR_TK + 2];           /* [1380] = 9 (사양을 다 읽음) */
static sr_frame sr_of[SR_FR], sr_cf[SR_FR];                     /* 틱은 보내는 함수가 돈 틱 (원본에서 송신이 끝나는 시각은 버스가 바쁘면 다음 틱이 된다) */
static uint32_t sr_obg[4000], sr_cbg[4000];                   /* BGND 주소. 원본의 대역 함수 안에서 난 것은 뺀다 */
static int sr_obt[4000], sr_cbt[4000];
static int sr_obn, sr_cbn;
static uint16_t sr_oang[SR_TK + 2], sr_cang[SR_TK + 2];                          /* C 가 390 에 실을 조향각 (틱 끝) */
static int sr_ofn, sr_cfn;
static struct {
	void (*in)(int);
	const char *name;
	int ticks, tick, fi, bad, started, done;
	uint16_t fsp;

	uint32_t fret, bg;
	uint8_t *shadow;
	char ctx[96];
	long cnt[SR_N], calls, irq;
	uint16_t txt[2];                          /* 390·505 를 만드는 함수가 마지막으로 시작된 틱 */
	unsigned modes, stages;
	uint8_t says[256], trans[16][16];
} sr;
static uint32_t sr_ret(const emu_regs *r)     /* CALL 이 쌓은 되돌아갈 자리: SP+0 페이지, SP+1 주소 */
{
	return SR_G(eb(r->sp), ew((uint16_t)(r->sp + 1)));
}
static void sr_shadow(void) { size_t n = 0; for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) emu_read_block(e, G(can_ram_map[i].addr), sr.shadow + n, can_ram_map[i].size); }
static void sr_enter(int fi, const emu_regs *r)
{
	static uint8_t now[0x4000], own[0x4000];
	size_t n = 0, bn;
	if (sr_f[fi].fn == can_net_slot7) sr.txt[0] = ew(0x1320);
	if (sr_f[fi].fn == can_net_slot8) sr.txt[1] = ew(0x1320);
	sr.fi = fi; sr.fsp = r->sp; sr.fret = sr_ret(r); sno_n = 0; hal_pc_snd_log_clear();
	snprintf(sr.ctx, sizeof sr.ctx, "%s 틱 %d %02X:%04X", sr.name, sr.tick, sr_f[fi].pg, sr_f[fi].pc);
	emu_bgnd_log(e, &bn, &sr.bg);
	pr_take(own);
	c_from_emu();
	for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) {
		const can_ram_entry *m = &can_ram_map[i];
		if (!sr_own(m)) continue;
		emu_read_block(e, G(m->addr), now + n, m->size);
		for (unsigned k = 0; k < m->size; k++) {
			uint8_t o = now[n + k];
			if (!sr.started && o != own[n + k]) { printf("  [켠 직후] %s %04X: C %02X, 원본 %02X\n", m->name, m->addr + k, own[n + k], o); sr.bad++; }
			if (sr.started && o != sr.shadow[n + k]) { own[n + k] = o; pr_ext[m->addr + k]++; }
		}
		entry_from_bytes(m, own + n);
	}
	sr.started = 1;
	pr_take(pr_in);
	hal_pc_ain_set(HAL_AIN_POWER, emu_read_global(e, 0x2D0)); hal_pc_ain_set(HAL_AIN_VOLT, emu_read_global(e, 0x2D4));
	hal_pc_ain_set(HAL_AIN_PAS_LED, emu_read_global(e, 0x2DC)); hal_pc_ain_set(HAL_AIN_SPAS_LED, emu_read_global(e, 0x2E0)); hal_pc_ain_set(HAL_AIN_SND, emu_read_global(e, 0x2D6));
	hal_pc_din_set(HAL_IN_PJ7, iv.pj7);
	hal_pc_din_set(HAL_IN_PAS_SWITCH, iv.pe3); hal_pc_din_set(HAL_IN_SPAS_SWITCH, iv.pm7);
	on = 0;
}
static int sr_cmp(void)
{
	size_t n = 0;
	int bad = 0;
	static uint8_t now[0x4000];
	pr_take(now);
	for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) {
		const can_ram_entry *m = &can_ram_map[i];
		uint8_t ob[4096];
		emu_read_block(e, G(m->addr), ob, m->size);
		if (!memcmp(ob, now + n, m->size)) continue;
		for (unsigned k = 0; k < m->size; k++) {
			uint8_t o = ob[k], c = now[n + k];
			if (o == c) continue;
			/* 보내는 함수(슬롯 7 8) 안에서 송신 완료 인터럽트가 난 만큼: 드라이버의 송신 대기 상태는 test_can_* 가 인터럽트를 막고 견주고,
			 * 실제로 나간 프레임은 C 혼자 도는 쪽에서 모두 견준다 */
			if (!strncmp(m->name, "can_drv.", 8) && (sr_f[sr.fi].fn == can_net_slot7 || sr_f[sr.fi].fn == can_net_slot8)) { sr.irq++; continue; }
			if (!sr_own(m) && c == pr_in[n + k]) { pr_only[m->addr + k]++; continue; }      /* 그 사이 인터럽트가 받은 값: 끝에 주소를 모두 적는다 */
			if (bad++ < 10) printf("  [%s] %s %04X: C %02X, 원본 %02X (앞 %02X)\n", sr.ctx, m->name, m->addr + k, c, o, pr_in[n + k]);
		}
	}
	return bad;
}
static void sr_leave(void)
{
	uint32_t bt;
	size_t bn;
	ext_stub_log_clear();
	can_6xx_left = eb(0x1490);
	sr_f[sr.fi].fn();
	emu_bgnd_log(e, &bn, &bt);
	int cb = ur_count(EXT_BGND, EXT_BGND), bad = sr_cmp();
	if (cb != (int)(bt - sr.bg)) { printf("  [%s] BGND 원본 %d, C %d\n", sr.ctx, (int)(bt - sr.bg), cb); bad++; }
	collect_c();
	sr.calls += (long)on;
	bad += calls_cmp(sr.ctx) + snd_ops_cmp(sr.ctx);
	if (sr_f[sr.fi].fn == led_step) {
		uint8_t o = emu_read_global(e, 0x258) & 0xC0, c = (uint8_t)(hal_pc_dout_get(HAL_OUT_PAS_LED) << 7 | hal_pc_dout_get(HAL_OUT_SPAS_LED) << 6);
		if (o != c) { printf("  [%s] PTP: 원본 %02X, C %02X\n", sr.ctx, o, c); bad++; }
	}
	{ hal_can_frame f; while (hal_pc_can_take_tx(&f, NULL)) {} }
	sr_shadow();
	sr.cnt[sr.fi]++;
	sr.bad += bad != 0;
	sr.fi = -1;
}
static uint16_t sr_od[SR_TK + 2][32], sr_cd[SR_TK + 2][32];      /* 센서 거리 */
/* 환경 변수 SR_DUMP=처음,끝: 그 틱들의 RAM 을 양쪽에서 떠 두고 처음 갈라진 곳을 보인다 */
static uint8_t *sr_dm[2][512];
static int sr_dlo = -2, sr_dhi;
static void sr_dump(int t, int c)
{
	if (sr_dlo == -2) { const char *v = getenv("SR_DUMP"); sr_dlo = -1; if (v) sscanf(v, "%d,%d", &sr_dlo, &sr_dhi); }
	if (sr_dlo < 0 || t < sr_dlo || t > sr_dhi || t - sr_dlo >= 512) return;
	size_t n = 0;
	for (unsigned i = 0; i < can_ram_map_n; i++) n += can_ram_map[i].size;
	uint8_t *b = sr_dm[c][t - sr_dlo];
	if (!b) b = sr_dm[c][t - sr_dlo] = malloc(n);
	n = 0;
	for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) if (c) entry_to_bytes(&can_ram_map[i], b + n); else emu_read_block(e, G(can_ram_map[i].addr), b + n, can_ram_map[i].size);
}
/* 원본이 4B1·392 를 받은 시각과 조향 슬롯(F8:B516)이 읽은 시각(TCNT). 위치는 그 사이에 간 거리를 더해 구하므로(F3:9D27),
 * C 혼자 돌 때도 같은 시각을 준다. C 는 틱의 머리에서 프레임을 받고 슬롯이 시간을 쓰지 않아 그냥 두면 1 ms 쯤 어긋난다 */
static struct { uint16_t t4b1, b516; uint8_t h4b1, h392; uint16_t slots; } sr_rt[SR_TK + 4];     /* slots: 원본이 그 틱에 시작한 뒤 차례 슬롯 */
/* 넣지 않은 지역 변수(park.h 의 park_stale)로 원본이 읽은 스택 값. 앞서 돈 함수가 무엇이냐에 달려 있어 C 혼자 돌 때도 같은 틱의 값을 준다 */
static int16_t sr_stale[SR_TK + 2][4];
static void sr_b516(void)
{
	if (sr_ct >= 0 && sr_ct < SR_TK) ext_stub_tcnt_push(sr_rt[sr_ct].b516);
	f8_b516();
	ext_stub_tcnt_clear();
}
/* 원본은 틱의 일이 길면 뒤 차례 슬롯(4–8, 13)이 다음 틱으로 밀린다. 그러면 다음 틱의 프레임·입력과 그 틱의 슬롯 0–3 이 먼저다.
 * C 는 그 틱의 슬롯을 그 틱에 다 돌므로, 견줄 때만 원본이 그 슬롯을 시작한 틱까지 미뤘다가 그 틱의 슬롯 0–3 바로 뒤에 돌린다 */
static sched_call sr_calls[SCHED_SLOTS + 1][24];
static uint16_t sr_wait;
static int sr_late_n;
static void sr_slot_run(int s) { for (const sched_call *c = sr_calls[s]; c->fn; c++) c->fn(); }
static void sr_slot(int s)
{
	int k = 0;
	if (sr_ct >= 0 && sr_ct < SR_TK) while (k < 3 && !(sr_rt[sr_ct + k].slots >> s & 1)) k++;
	if (k > 0 && k < 3) { sr_wait |= (uint16_t)(1u << s); sr_late_n++; return; }
	sr_slot_run(s);
}
static void sr_late_run(void)                  /* 슬롯 0–3 의 끝에 붙인다 */
{
	for (int s = 4; s < 14; s++) if (sr_wait >> s & 1 && sr_rt[sr_ct].slots >> s & 1) { sr_wait &= (uint16_t)~(1u << s); sr_slot_run(s); }
}
static void sr_slot4(void) { sr_slot(4); }
static void sr_slot5(void) { sr_slot(5); }
static void sr_slot6(void) { sr_slot(6); }
static void sr_slot7(void) { sr_slot(7); }
static void sr_slot8(void) { sr_slot(8); }
static void sr_slot13(void) { sr_slot(13); }
static void sr_rx(int t)                       /* 이 틱의 프레임을 원본이 받은 시각으로 받는다 */
{
	for (int i = 0; i < iv_qn; i++) {
		if (iv_q[i].id == 0x4B1) { ext_stub_tcnt_push(sr_rt[t].t4b1); ext_stub_tcnt_push((uint16_t)(sr_rt[t].h4b1 << 8)); iv_q[i].tcnt = ext_stub_tcnt_take(); }
		if (iv_q[i].id == 0x392) iv_q[i].tcnt = (uint16_t)(sr_rt[t].h392 << 8);
		hal_pc_can_inject(&iv_q[i]);
		can_drv_poll();
	}
	iv_qn = 0;
}
static void sr_dump_show(void)
{
	for (int t = sr_dlo; sr_dlo >= 0 && t <= sr_dhi && t - sr_dlo < 511; t++) {
		uint8_t *o = sr_dm[0][t - sr_dlo], *p = sr_dm[0][t - sr_dlo + 1], *c = sr_dm[1][t - sr_dlo];
		if (!o || !c) continue;
		size_t n = 0;
		int k = 0;
		printf("  틱 %d:", t);
		for (unsigned i = 0; i < can_ram_map_n; n += can_ram_map[i++].size) for (unsigned j = 0; j < can_ram_map[i].size; j++) if (o[n + j] != c[n + j] && k++ < 60) printf(" %04X %02X/%02X%s", can_ram_map[i].addr + j, o[n + j], c[n + j], p && p[n + j] == c[n + j] ? "+" : "");
		printf("\n");
	}
}
/* 환경 변수 SR_SHOW=주소,주소…(16진): 그 바이트들이 바뀔 때마다 양쪽에서 보인다 */
static uint8_t c_peek(uint16_t a)
{
	uint8_t b[4096];
	for (unsigned i = 0; i < can_ram_map_n; i++) if (a >= can_ram_map[i].addr && a < can_ram_map[i].addr + can_ram_map[i].size) { entry_to_bytes(&can_ram_map[i], b); return b[a - can_ram_map[i].addr]; }
	return 0;
}
static void sr_show(int t, int c)
{
	static uint8_t was[32];
	const char *v = getenv("SR_SHOW");
	uint8_t now[32] = { 0 };
	int n = 0;
	for (char *q; v && *v && n < 32; v = *q ? q + 1 : q) { uint16_t a = (uint16_t)strtoul(v, &q, 16); now[n++] = c ? c_peek(a) : eb(a); }
	if (!n || !memcmp(now, was, sizeof was)) return;
	memcpy(was, now, sizeof was);
	printf("  %s %d:", c ? "C" : "O", t);
	for (int i = 0; i < n; i++) printf(" %02X", now[i]);
	printf("\n");
}
static void sr_watch(int t, uint8_t row[][SR_W], int c)
{
	if (t < 0 || t > SR_TK) return;
	sr_dump(t, c);
	sr_show(t, c);
	if (!c) sr_oang[t] = ew(0xBB48);
	for (int i = 0; i < 32; i++) (c ? sr_cd : sr_od)[t][i] = c ? uw(DIST(i)) : ew(DIST(i));
	for (int i = 0; i < SR_W - 1; i++) {
		uint16_t a = sr_w[i];
		row[t][i] = !c ? eb(a) : a == 0x116C ? can_net.hmi_116c : a == 0x116D ? can_net.hmi_116d : park_find(a) ? kb(a) : pb(a);
	}
	row[t][SR_W - 1] = c ? (uint8_t)(hal_pc_dout_get(HAL_OUT_PAS_LED) << 7 | hal_pc_dout_get(HAL_OUT_SPAS_LED) << 6) : emu_read_global(e, 0x258) & 0xC0;
}
static void sr_bg_take(int skip)              /* 지난번 뒤에 난 BGND 를 옮겨 적는다 (skip: 대역 안이라 버린다) */
{
	static uint32_t got;
	size_t n;
	uint32_t tot;
	const emu_bgnd_event *ev = emu_bgnd_log(e, &n, &tot);
	if (skip < 0) { got = tot; return; }
	for (; got < tot; got++) if (!skip && got < n && sr_obn < 4000 && !SR_BG_SPEC(ev[got].pc)) { sr_obt[sr_obn] = sr.tick; sr_obg[sr_obn++] = ev[got].pc; }
}
static void sr_trace(void *u, emu_t *em, uint32_t pc)
{
	(void)u;

	uint8_t h = pc >= 0x400000 && pc < 0x800000 ? sr_hot[pc - 0x400000] : 0;
	rt_trace(NULL, em, pc);
	int back = sr.fi >= 0 && pc == sr.fret;
	if (sr.done || (!h && !back)) return;
	emu_regs r;
	emu_get_regs(e, &r);
	if (sr.fi >= 0 && pc == sr.fret && r.sp == (uint16_t)(sr.fsp + 3)) sr_leave();
	if (sr.bad > 2) { sr.done = 1; return; }
	if (h == 0xFB) {
		int n = sno_n;
		if (sno_pc(pc)) { printf("  [%s 틱 %d] 원본의 소리 핀\n", sr.name, sr.tick); sr.bad++; }
		if (n < SND_MAX) ss_put(0, sr.tick, sno[n]);
		return;
	}
	if (h == 0xFC) { for (int i = 0; i < 6; i++) if (pc == sr_head[i].pc && sr.tick >= 0) sr_rt[sr.tick].slots |= (uint16_t)(1u << sr_head[i].s); return; }
	if (h == 0xFD) { if (sr.tick >= 0) sr_rt[sr.tick].b516 = (uint16_t)(r.a << 8 | r.b); return; }
	if (h == 1) {
		if (sr.tick >= 0 && sr.tick <= SR_TK) memcpy(sr_stale[sr.tick + 1], park_stale, sizeof sr_stale[0]);
		int t = ew(0x1320);
		if (t > 0 && t <= SR_TK) { sr_rt[t - 1].t4b1 = ew(0x2A66); sr_rt[t - 1].h4b1 = eb(0x2A63); sr_rt[t - 1].h392 = eb(0x2A83); }
		sr_bg_take(0);
		if (t > 0 && t <= SR_TK) sr_on9[t - 1] = eb(0x1380) == 9;
		sr_watch(t - 1, sr_ow, 0);
		if (t > 0) {
			uint8_t m = eb(K_MODE) & 15, s = eb(0x238F);
			if (sr.tick >= 0 && (sr_ow[t - 1][2] & 15) != m && getenv("SR_M")) printf("  M %d: %X > %X 말 %02X\n", t, sr_ow[t - 1][2] & 15, m, s);
			if (sr.tick >= 0) sr.trans[sr_ow[t - 1][2] & 15][m] = 1;
			sr.modes |= 1u << m;
			if (m == 0x0B) sr.stages |= 1u << (eb(K_STAGE) & 7);
			sr.says[s] = 1;
		}
		emu_can_frame f;
		while (emu_can_pop_tx(e, &f, NULL)) if (sr_tx(f.id) && sr_ofn < SR_FR) { sr_of[sr_ofn] = (sr_frame){ sr.txt[f.id == 0x505], (uint16_t)f.id, { 0 } }; memcpy(sr_of[sr_ofn++].d, f.data, 8); }
		sr.tick = t;
		if (t >= sr.ticks) { sr.done = 1; return; }
		iv_bus(t);
		sr.in(t);
		return;
	}
	if (h == 0xFE) { park_stale[0] = eb((uint16_t)(r.sp + 3)); return; }
	if (h == 0xFF) { park_stale[1] = (int16_t)ew((uint16_t)(r.sp + 5)); park_stale[2] = (int16_t)ew((uint16_t)(r.sp + 7)); park_stale[3] = (int16_t)ew((uint16_t)(r.sp + 1)); return; }
	if (h >= 2 && h < 0x80 && sr.fi < 0) sr_enter(h - 2, &r);
}
static void sr_print_addrs(const char *what, const uint16_t *n)
{
	printf("  %s:", what);
	int k = 0;
	for (int a = 0; a < 0x10000; a++) if (n[a]) { if (k++ < 70) printf(" %04X", a); }
	printf(k > 70 ? " … 모두 %d 곳\n" : "\n", k);
}
/* 원본을 처음부터 돌리며 나란히 견준다 */
static int sr_orig(const char *name, int ticks, void (*in)(int))
{
	static uint8_t sh[0x4000];
	emu_t *keep = e;
	sr_setup();
	TEST_ASSERT_TRUE(ticks <= SR_TK);
	e = emu_create(pf, df);
	memset(&sr, 0, sizeof sr);
	memset(sr_rt, 0, sizeof sr_rt); memset(sr_stale, 0, sizeof sr_stale);
	sr.name = name; sr.in = in; sr.ticks = sr_ticks = ticks; sr.tick = -1; sr.fi = -1; sr.shadow = sh;
	sr_ofn = 0; ss_n[0] = 0;
	memset(pr_ext, 0, sizeof pr_ext); memset(pr_only, 0, sizeof pr_only); memset(sr_ow, 0, sizeof sr_ow); rt_reset(); memset(park_stale, 0, sizeof park_stale);
	hal_pc_reset();
	cold_boot();
	stubs_reset();
	iv_reset(0);
	iv_start();
	iv_swap();
	so_echo_swap = iv_swap;
	nv_run_to(0x7E4F0F);
	sr_obn = 0; sr_bg_take(-1);
	emu_set_trace(e, sr_trace, NULL);
	uint64_t lim = emu_cycles(e) + 40000000ull + (uint64_t)ticks * 1000000ull;
	while (!sr.done && emu_cycles(e) < lim) if (emu_run_cycles(e, 20000) == EMU_HALT) { printf("  멈춤 %s\n", emu_halt_reason(e)); sr.bad++; break; }
	emu_set_trace(e, NULL, NULL);
	so_echo_swap = NULL;
	if (sr.tick < ticks) { printf("  [%s] %d 틱에서 끝남\n", name, sr.tick); sr.bad++; }
	long tot = 0;
	for (int i = 0; i < SR_N; i++) tot += sr.cnt[i];
	int tr = 0, sy = 0;
	for (int i = 0; i < 16; i++) for (int k = 0; k < 16; k++) tr += i != k && sr.trans[i][k];
	printf("%s: %d 틱, 함수 %ld 번(대역 %ld 번) 견줌, 차이 %d. 모드", name, sr.tick, tot, sr.calls, sr.bad);
	for (int i = 0; i < 16; i++) if (sr.modes >> i & 1) printf(" %X", i);
	printf(", 0B 단계 %X, 전이 %d 가지:", sr.stages, tr);
	for (int i = 0; i < 16; i++) for (int k = 0; k < 16; k++) if (i != k && sr.trans[i][k]) printf(" %X>%X", i, k);
	printf(", 말:");
	for (int i = 1; i < 256; i++) if (sr.says[i]) { printf(" %02X", i); sy++; }
	printf(", 프레임 %d, 송신 인터럽트로 갈린 바이트 %ld, TCNT 나눠 읽기를 바로잡음 %d\n", sr_ofn, sr.irq, tr_.fixed);
	if (getenv("SR_ADDR")) { sr_print_addrs("다른 모듈이 쓴 pas·park", pr_ext); sr_print_addrs("도는 동안 원본만 바뀐 곳", pr_only); }
	int bad = sr.bad;
	sr_left = eb(0x1490);
	emu_destroy(e);
	e = keep;
	return bad;
}

/* ------------------------------------------------------------ C 혼자 */
static int8_t sr_nvadj[SR_TK + 2];             /* 그 틱의 NV 일을 쉬게 하거나(-1) 한 번 더 한다(+1) */
static void sr_nv_main(void)
{
	int a = sr_ct >= 0 && sr_ct < SR_TK ? sr_nvadj[sr_ct] : 0;
	if (a >= 0) nv_main();
	if (a > 0) nv_main();
}
static uint8_t sr_1380(void) { uint8_t b[64]; const can_ram_entry *m = NULL; for (unsigned i = 0; !m && i < can_ram_map_n; i++) if (0x1380 >= can_ram_map[i].addr && 0x1380 < can_ram_map[i].addr + can_ram_map[i].size) m = &can_ram_map[i]; TEST_ASSERT_TRUE(m && m->size <= 64); entry_to_bytes(m, b); return b[0x1380 - m->addr]; }
static int sr_gate;
static void sr_cfg_periodic(void)              /* 마지막 단계(7)만 원본이 끝낸 틱까지 기다린다 */
{
	if (sr_ct > 240 && sr_1380() == 7 && !sr_on9[sr_ct]) { sr_gate++; return; }
	cfg_periodic();
}
/* 에뮬레이터의 MSCAN 은 송신이 시간 없이 끝나, 감시(F4:9D9D)가 앞에서 보낸 진단 응답의 완료 인터럽트가 같은 함수 안의 F5:BB53 보다 먼저 온다.
 * 실제 버스는 한 프레임이 0.2 ms 넘게 걸려 다음 차례(2틱 뒤)에 보며, C(1 ms 마다 완료 확인)도 그렇다. 견줄 때만 에뮬레이터와 같게 바로 끝낸다 */
static void sr_supervise(void)
{
	diag_isotp_timers();
	if (can_drv.tx_busy != CAN_NONE) can_drv_tx_done(1);   /* 수신은 건드리지 않는다 */
	diag_service();
	can_comm_supervise();
}
static const sched_call *const *sr_slots(void)     /* 제품의 표에서 nv_main 과 cfg_periodic 만 바꾼 것 */
{
	sched_call (*c)[24] = sr_calls;
	static const sched_call w[6][2] = { { { sr_slot4, 0 } }, { { sr_slot5, 0 } }, { { sr_slot6, 0 } }, { { sr_slot7, 0 } }, { { sr_slot8, 0 } }, { { sr_slot13, 0 } } };
	static const sched_call *tab[SCHED_SLOTS + 1];
	for (int s = 0; s <= SCHED_SLOTS; s++) {
		int n = 0;
		do { TEST_ASSERT_TRUE(n < 24); c[s][n] = sched_slots[s][n]; if (c[s][n].fn == nv_main) c[s][n].fn = sr_nv_main; if (c[s][n].fn == can_net_supervise) c[s][n].fn = sr_supervise; if (c[s][n].fn == cfg_periodic) c[s][n].fn = sr_cfg_periodic; if (c[s][n].fn == f8_b516) c[s][n].fn = sr_b516; } while (c[s][n++].fn);
		if (s < 4) { c[s][n - 1].fn = sr_late_run; c[s][n].fn = NULL; }
		tab[s] = c[s];
	}
	for (int i = 0; i < 6; i++) tab[sr_head[i].s] = w[i];
	return tab;
}
/* 환경 변수 SR_STALE: C 혼자 돌 때 넣지 않은 지역 변수(park_stale)를 틱마다 무작위로 바꾼다.
 * 프레임·모드·표시등은 그대로이고 "목표를 지났다" AC56 b3 만 달라진다(그래서 이때는 시험이 실패로 끝난다): 그 값은 밖으로 나가지 않는다 */
static void sr_c_run(const char *name, int ticks, void (*in)(int))
{
	int wild = getenv("SR_STALE") != NULL;
	(void)name;
	rt_begin();
	sched_table = sr_slots();
	hal_pc_reset();
	memcpy(hal_pc_nv_image(), df, HAL_NV_SIZE);
	ext_stub_reset();
	cold_boot();
	rom_hook();
	memset(&so, 0, sizeof so);
	us_out = 0;
	memset(park_stale, 0, sizeof park_stale);
	sr_cfn = 0; ss_n[1] = 0; can_6xx_left = sr_left;
	iv_reset(1);
	iv_start();
	iv_swap();
	so_echo_swap = iv_swap;
	spas_start();
	ss_from_c(-1);
	TEST_ASSERT_EQUAL_UINT8(4, sched_step());
	hal_pc_advance_us(2);
	so_us = 2;
	so_ops();
	sr_cbn = 0; sr_wait = 0; sr_late_n = 0;
	for (int ms = 0; ms < ticks * 5; ms++) {
		int t = ms / 5;
		sr_ct = t;
		if (ms % 5 == 0) {                    /* 그 틱의 프레임은 슬롯보다 먼저 와 있다. 슬롯은 원본의 초음파 슬롯이 시작된 만큼 늦게 돈다 (틱의 경계는 0 µs 가 아니라 2 µs 뒤다) */
			if (t && rt_hd[t] < 2500) so_until((uint64_t)t * 5000u + 2u + rt_hd[t] * 2u);     /* 스케줄러는 예정 시각을 지나야 돈다: 2 를 더하지 않으면 rt_hd 가 1 인 틱이 1 ms 늦게 돈다 */
			iv_bus(t);
			in(t);
			rt_tick(t);
			sr_rx(t);
			memcpy(park_stale, sr_stale[t + 1], sizeof sr_stale[0]);
			for (int i = 0; wild && i < 5; i++) park_stale[i] = (int16_t)(rnd() % 2 ? rnd() % 1200 - 600 : rnd());
		}
		hal_pc_ain_set(HAL_AIN_PAS_LED, hal_pc_dout_get(HAL_OUT_PAS_LED) ? (uint8_t)iv.lamp[0] : 0);
		hal_pc_ain_set(HAL_AIN_SPAS_LED, hal_pc_dout_get(HAL_OUT_SPAS_LED) ? (uint8_t)iv.lamp[1] : 0);
		nv_reach_fix = (uint16_t)(rt_nv[t] + rt_isr[t]);
		spas_tick((uint32_t)ms);
		so_ops();
		so_until((uint64_t)(ms + 1) * 1000u);
		hal_can_frame f;
		uint32_t at;
		while (hal_pc_can_take_tx(&f, &at)) if (sr_tx(f.id) && sr_cfn < SR_FR) { sr_cf[sr_cfn] = (sr_frame){ (uint16_t)t, (uint16_t)f.id, { 0 } }; memcpy(sr_cf[sr_cfn++].d, f.data, 8); }
		ss_from_c(t);
		if (ms % 5 == 4) {
			sr_cn9[t] = sr_1380() == 9;
			size_t n;
			const ext_call *x = ext_stub_log(&n);
			sr_watch(t, sr_cw, 1);
			sr_cang[t] = f9_a6e5();
			for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND && sr_cbn < 4000 && !SR_BG_SPEC(x[i].a)) { sr_cbt[sr_cbn] = t; sr_cbg[sr_cbn++] = x[i].a; }
			ext_stub_log_clear();
		 }
	}
	so_fire_fix = NULL; so_phase = NULL; so_t0 = NULL;
	so_echo_swap = NULL;
	sr_ct = -1;
	sched_table = sched_slots;
	nv_reach_fix = 0;
}
/* NV 의 가상 시계는 원본의 CPU 시간을 흉내 낸 것이라 쓰기가 몰리면 한 단계(4틱)쯤 어긋난다(nv_map.md 9절). 사양을 다시 읽으면 주차 상태가 처음으로 돌아가므로
 * 그 틱이 다르면 앞의 NV 일을 그만큼 쉬게 하거나 덜 늦게 해서 맞춘 뒤 다시 돈다. 얼마나 맞췄는지 적는다 */
static int sr_alone(const char *name, int ticks, void (*in)(int))
{
	int turn = 0, slack = 0;
	sr_gate = 0;
	memset(sr_nvadj, 0, sizeof sr_nvadj);
	for (;; turn++) {
		sr_c_run(name, ticks, in);
		int t = 0;
		while (t < ticks - 6 && (sr_on9[t] == sr_cn9[t] || (sr_on9[t + 1] == sr_cn9[t] && sr_on9[t + 1] == sr_cn9[t + 1]))) t++;
		if (t >= ticks - 6 || turn == 6) break;
		int k = 0, early = sr_cn9[t] != (t ? sr_cn9[t - 1] : 0);           /* C 가 먼저 바뀌었나 */
		const uint8_t *w = early ? sr_on9 : sr_cn9;
		while (t + k < ticks - 2 && w[t + k] == w[t]) k++;
		if (k > slack) slack = k;
		if (early) break;                         /* 마지막 단계를 막아 두었으므로 이를 수 없다: 그대로 차이로 드러난다 */
		for (int i = t - 60 * (turn + 1); i < t - 60 * turn; i++) if (i >= 240) sr_nvadj[i] = 1;      /* 늦으면 앞을 당긴다 */
		if (getenv("SR_ADDR")) printf("  NV: 틱 %d 에서 C 가 %d 틱 %s\n", t, k, early ? "이르다" : "늦다");
	}
	int bad = 0, rows = 0, first = -1, fr = 0, bg = sr_obn != sr_cbn;
	for (int t = 0; t < ticks - 2; t++) if (memcmp(sr_ow[t], sr_cw[t], SR_W)) { rows++; if (first < 0) first = t; }
	for (int i = 0; i < sr_obn || i < sr_cbn; i++) if (i >= sr_obn || i >= sr_cbn || sr_obg[i] != sr_cbg[i]) {
		printf("  [%s] BGND %d 번째: 원본 %06X, C %06X (원본 %d, C %d)\n", name, i, i < sr_obn ? (unsigned)sr_obg[i] : 0, i < sr_cbn ? (unsigned)sr_cbg[i] : 0, sr_obn, sr_cbn);
		bg = 1;
		if (getenv("SR_ADDR")) for (int k = 0; k < sr_obn || k < sr_cbn; k++) printf("    %d: 원본 틱 %d %06X | C 틱 %d %06X\n", k, sr_obt[k], (unsigned)sr_obg[k], sr_cbt[k], (unsigned)sr_cbg[k]);
		break;
	}
	if (first >= 0) for (int t = first; t < first + 3 && t < ticks - 1; t++) {
		printf("  [%s] 틱 %d", name, t);
		for (int i = 0; i < SR_W; i++) if (sr_ow[t][i] != sr_cw[t][i]) printf(" %04X 원본 %02X C %02X", sr_w[i], sr_ow[t][i], sr_cw[t][i]);
		printf("\n");
	}
	for (int k = 0; k < SR_IDN; k++) {
		int i = 0, j = 0, id = sr_id[k], shown = 0;
		for (;; i++, j++) {
			while (i < sr_ofn && sr_of[i].id != id) i++;
			while (j < sr_cfn && sr_cf[j].id != id) j++;
			if (i >= sr_ofn && j >= sr_cfn) break;
			if (i >= sr_ofn || j >= sr_cfn) { int left = i < sr_ofn ? sr_of[i].t : sr_cf[j].t; if (left < ticks - 2) { bad++; printf("  [%s] %03X 장 수가 다름 (틱 %d)\n", name, id, left); } break; }
			fr++;
			if (!memcmp(sr_of[i].d, sr_cf[j].d, 8) && sr_of[i].t == sr_cf[j].t) continue;
			bad++;
			if (shown++ < 4) {
				printf("  [%s] %03X 원본 틱 %d", name, id, sr_of[i].t); for (int b = 0; b < 8; b++) printf(" %02X", sr_of[i].d[b]);
				printf(" | C 틱 %d", sr_cf[j].t); for (int b = 0; b < 8; b++) printf(" %02X", sr_cf[j].d[b]);
				if (!k) { int c = sr_cf[j].t; printf(" | C 틱마다 %04X %04X %04X %04X", sr_cang[c ? c - 1 : 0], sr_cang[c], sr_cang[c + 1], sr_cang[c + 2]); printf(" | 원본 틱마다 %04X %04X %04X %04X", sr_oang[c ? c - 1 : 0], sr_oang[c], sr_oang[c + 1], sr_oang[c + 2]); }
				printf("\n");
			}
		}
	}
	sr_dump_show();
	if (getenv("SR_DI")) { int w = (int)strtol(getenv("SR_DI"), NULL, 16); for (int t = 1; t < ticks; t++) if (sr_od[t][w] != sr_od[t - 1][w] || sr_cd[t][w] != sr_cd[t - 1][w]) printf("  D %d: %d %d\n", t, sr_od[t][w], sr_cd[t][w]); }
	int dmax = 0, dbad = 0;                   /* 거리: 원본이 초음파 슬롯 하나(2틱)까지 늦는 것은 뺀다(측정이 슬롯이 끝나기 직전에 끝나면 다음 슬롯에서 받는다) */
	for (int t = 0; t < ticks - 3; t++) for (int i = 0; i < 32; i++) {
		int d = abs((int)sr_od[t][i] - (int)sr_cd[t][i]);
		for (int k = 1; k < 3; k++) { int l = abs((int)sr_od[t + k][i] - (int)sr_cd[t][i]); if (l < d) d = l; }
		if (d > dmax && d < 60000) dmax = d;
		if (d > 0 && dbad++ < 4) printf("  [%s] 거리 틱 %d 센서 %02X: 원본 %d(다음 %d) C %d\n", name, t, i, sr_od[t][i], sr_od[t + 1][i], sr_cd[t][i]);
	}
	printf("  거리: 다른 칸 %d, 가장 큰 차이 %d\n", dbad, dmax);
	bad += dbad;
	printf("  C 혼자: %d 틱, 프레임 %d 장 견줌 다름 %d, 상태 %d 칸 × 틱 가운데 다른 틱 %d(처음 %d), 슬롯이 밀린 것 %d, BGND 원본 %d C %d\n", ticks, fr, bad, SR_W, rows, first, sr_late_n, sr_obn, sr_cbn);

	printf("  초음파 타이머 %d 번 가운데 0.5 ms 넘게 어긋남 %d, 사양을 다시 읽는 틱을 맞춘 횟수 %d(가장 크게 %d 틱)\n", so_fires, rt_slip, turn, slack);
	bad += rt_slip != 0 || slack > 12;
	hal_pc_reset();
	ext_stub_reset();
	can_6xx_left = 0;
	return bad + rows + bg + ss_cmp(name, ticks);
}
static unsigned sm_modes, sm_stages;
static void sm_case(const char *name, int ticks, void (*in)(int))
{
	int bad = sr_orig(name, ticks, in);
	sm_modes |= sr.modes; sm_stages |= sr.stages;
	if (!bad || getenv("SR_BOTH")) bad += sr_alone(name, ticks, in);
	hal_pc_reset();
	ext_stub_reset();
	TEST_ASSERT_EQUAL_INT_MESSAGE(0, bad, name);
}

/* ------------------------------------------------------------ 시나리오 */
#define CLEAR_DTC(t) if (t == 200) IV_DIAG(0x14, 0xFF, 0)      /* 저장된 고장을 지운다 */

/* 1. 켬 → P → D, SPAS 짧게 → 모드 2 → 4 → 차속 안·밖 → R → 되돌아감 → 다시 켬 → 스위치로 취소 */
static void in_sm_basic(int t)
{
	CLEAR_DTC(t);
	switch (t) {
	case 600: iv.gear = 5; break;
	case 700: iv_pm7(1); break;
	case 725: iv_pm7(0); break;
	case 850: iv.kmh = 10; break;
	case 1000: iv.kmh = 21; break;
	case 1060: iv.kmh = 24; break;
	case 1120: iv.kmh = 31; break;
	case 1200: iv.kmh = 21; break;
	case 1260: iv.kmh = 12; break;
	case 1340: iv.kmh = 0; break;
	case 1400: iv.gear = 7; break;
	case 1600: iv.gear = 5; break;
	case 1700: iv_pm7(1); break;
	case 1720: iv_pm7(0); break;
	case 1900: iv_pm7(1); break;
	case 2100: iv_pm7(0); break;
	case 2200: iv_pm7(1); break;
	case 2220: iv_pm7(0); break;
	case 2300: iv.gear = 0; break;
	default: break;
	}
}
static void test_sm_run_basic(void) { sm_case("기본 흐름", 2500, in_sm_basic); TEST_ASSERT_TRUE((sr.modes & 0x16) == 0x16); }

/* 자체 난수: 양쪽에서 같은 차례로 나오게 틱에서 바로 만든다 */
static uint32_t sm_seed;
static unsigned sm_rnd(int t, int k) { uint32_t h = sm_seed + (uint32_t)t * 2654435761u + (uint32_t)k * 40503u; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; return (h ^ h >> 15) & 0xFFFFFF; }

/* 2. 길게·여러 번 누르기, PAS 스위치와 섞기, 기어 P R N D 사이 모든 전이 */
static const uint8_t sm_gear[4] = { 0, 7, 6, 5 };
static void in_sm_press(int t)
{
	static const struct { int t, w, down; } s[] = {       /* w 0 SPAS 1 PAS */
		{ 620, 0, 1 }, { 632, 0, 0 }, { 660, 0, 1 }, { 672, 0, 0 }, { 700, 0, 1 }, { 712, 0, 0 }, { 740, 0, 1 }, { 743, 0, 0 }, { 760, 0, 1 }, { 1120, 0, 0 },      /* 이어 누르기, 너무 짧게, 아주 길게 */
		{ 1180, 1, 1 }, { 1200, 1, 0 }, { 1240, 0, 1 }, { 1250, 1, 1 }, { 1270, 1, 0 }, { 1280, 0, 0 }, { 1340, 0, 1 }, { 1340, 1, 1 }, { 1370, 0, 0 }, { 1370, 1, 0 },      /* 섞어서, 같이 */
		{ 1450, 0, 1 }, { 1465, 0, 0 }, { 1550, 1, 1 }, { 1910, 1, 0 },
	};
	CLEAR_DTC(t);
	if (t == 600) iv.gear = 5;
	for (unsigned i = 0; i < sizeof s / sizeof s[0]; i++) if (t == s[i].t) (s[i].w ? iv_pe3 : iv_pm7)(s[i].down);
	/* 12 가지 기어 전이를 모드 4 에서: 80틱마다. 사이사이에 다시 켠다 */
	static const uint8_t order[13] = { 3, 0, 1, 0, 2, 0, 3, 1, 2, 1, 3, 2, 3 };
	if (t >= 2000 && t < 2000 + 13 * 100) {
		int k = (t - 2000) / 100, at = (t - 2000) % 100;
		if (at == 0) iv.gear = sm_gear[order[k]];
		if (at == 60) iv_pm7(1);
		if (at == 75) iv_pm7(0);
	}
}
static void test_sm_run_press(void) { sm_case("누르기", 3320, in_sm_press); }
static void in_sm_mix(int t)
{
	CLEAR_DTC(t);
	if (t < 560) return;
	if (sm_rnd(t, 0) % 90 == 0) iv.gear = sm_gear[sm_rnd(t, 1) % 5 < 2 ? 3 : sm_rnd(t, 2) % 4];
	if (sm_rnd(t, 3) % 70 == 0) iv.kmh = (int)(sm_rnd(t, 4) % 3 ? sm_rnd(t, 5) % 34 : 0);
	if (iv.pm7 ? sm_rnd(t, 6) % 18 == 0 : sm_rnd(t, 6) % 60 == 0) iv_pm7(!iv.pm7);
	if (iv.pe3 ? sm_rnd(t, 7) % 18 == 0 : sm_rnd(t, 7) % 160 == 0) iv_pe3(!iv.pe3);
	iv.closed = 1;
	if (sm_rnd(t, 9) % 40 == 0) for (int c = 0; c < 8; c++) iv_echo(c, 0, sm_rnd(t, 10 + c) % 4 ? 25 + (int)(sm_rnd(t, 20 + c) % 130) : 0);
}
static void test_sm_run_mix1(void) { sm_seed = 11; sm_case("섞음 1", 3000, in_sm_mix); }
static void test_sm_run_mix2(void) { sm_seed = 22; sm_case("섞음 2", 3000, in_sm_mix); }
static void test_sm_run_mix3(void) { sm_seed = 33; sm_case("섞음 3", 3000, in_sm_mix); }

/* 3. 차속 문턱을 1 km/h 씩, 기다림 모드와 찾기 모드에서 */
static void in_sm_speed(int t)
{
	CLEAR_DTC(t);
	if (t == 600) iv.gear = 5;
	if (t == 1500) { iv_pm7(1); iv.kmh = 0; }
	if (t == 1515) iv_pm7(0);
	if (t >= 640 && t < 1480) { int k = (t - 640) / 10; iv.kmh = k < 45 ? k : 90 - k < 0 ? 0 : 90 - k; }
	if (t >= 1560 && t < 2560) { int k = (t - 1560) / 11; iv.kmh = k < 45 ? k : 90 - k < 0 ? 0 : 90 - k; }
	if (t == 2600) { iv.kmh = 29; iv_pm7(1); }            /* 빠를 때 누른다 */
	if (t == 2615) iv_pm7(0);
	if (t == 2700) { iv.kmh = 45; iv_pm7(1); }
	if (t == 2715) iv_pm7(0);
}
static void test_sm_run_speed(void) { sm_case("차속", 2800, in_sm_speed); }

/* 4. 프레임이 끊기거나 값이 틀린다. 찾기 모드에서 하나씩, 되살아난 뒤 다시 켠다 */
static int sm_bad;
static void in_sm_can(int t)
{
	static const unsigned f[] = { F392, F220, F153, F1F1, F43F, F4F1, F4B1, F350, F47F, F690, F580, F428 };
	CLEAR_DTC(t);
	if (t == 600) { iv.gear = 5; iv.kmh = 8; }
	if (t < 640) return;
	int k = (t - 640) / 270, at = (t - 640) % 270;
	if (k >= 12) return;
	if (at == 0 || at == 220) iv_pm7(1);
	if (at == 15 || at == 235) iv_pm7(0);
	if (at == 40) *(sm_bad ? &iv.bad : &iv.drop) = f[k];
	if (at == 200) iv.bad = iv.drop = 0;
}
static void test_sm_run_lost(void) { sm_bad = 0; sm_case("끊김", 3900, in_sm_can); }
static void test_sm_run_wrong(void) { sm_bad = 1; sm_case("틀린 값", 3900, in_sm_can); }

/* 5. 자리 찾기와 조향 (car_sim.inc) */
static int sm_set;
/* 사양 묶음 sm_set(0–8 이 ROM 의 아홉 묶음, 그 위는 무작위)을 NV 영상에 넣는다 */
static void in_sm_nv(int t)
{
	if (t >= 100 && t < 450 && t % 2 == 0) {
		if (sm_set < 9) { const uint8_t *p = pf + 3 * 0x4000 + 0x124F + 0x40A * sm_set; for (int i = 0x100; i < 0x40A; i++) if (p[i] != pf[3 * 0x4000 + 0x124F + i]) iv_wr((uint16_t)(NV_IMG_LO + 0x234 + i), p[i]); }
		else {
			for (int o = 0x33B; o <= 0x340; o++) iv_wr((uint16_t)(NV_IMG_LO + o), (uint8_t)(3 + sm_rnd(o, 1) % 30));
			for (int o = 0x341; o <= 0x343; o++) iv_wr((uint16_t)(NV_IMG_LO + o), (uint8_t)(1 + sm_rnd(o, 2) % 6));
			iv_wr(NV_IMG_LO + 0x345, (uint8_t)(sm_rnd(1, 3) & 1)); iv_wr(NV_IMG_LO + 0x347, (uint8_t)(sm_rnd(2, 3) % 4)); iv_wr(NV_IMG_LO + 0x22A, (uint8_t)(sm_rnd(3, 3) % 8));
			for (int o = 0x408; o <= 0x410; o++) iv_wr((uint16_t)(NV_IMG_LO + o), (uint8_t)(1 + sm_rnd(o, 4) % 9));
		}
	}
	if (sm_set >= 9 && t > 140 && t < 450) { iv_wr(0x1370, (uint8_t)(sm_rnd(4, 3) & 1)); iv_wr(0x1371, (uint8_t)(sm_rnd(5, 3) & 1)); iv_wr(0x1376, (uint8_t)(sm_rnd(6, 3) % 2)); iv_wr(0x1377, (uint8_t)(sm_rnd(7, 3) & 1)); iv_wr(0x136F, (uint8_t)(sm_rnd(8, 3) % 3)); }
}
#include "car_sim.inc"

/* 5-1. 위 시나리오가 지나지 않은 전이: 8→3 9→2 8→7 9→7 9→1. 520틱씩 (5→4 5→0B 0B→7 0B→0 은 car_sim.inc)
 * 5→7 은 한 슬롯짜리 때를 맞춰야 해서 함수 시험(test_sm_fn_mode)에만 있다 */
static void in_sm_rest(int t)
{
	CLEAR_DTC(t);
	if (t == 0) iv.closed = 1;
	if (t < 620) return;
	int k = (t - 620) / 520, at = (t - 620) % 520;
	if (at == 0) { iv.gear = 5; iv.kmh = 5; iv.mdps = 3; iv.fail = 0; iv.closed = 1; iv_all(60); iv_lamp(1, 0x7D); iv_volt(0, 0x94); }
	if (at == 30) iv_pm7(1);
	if (at == 42) iv_pm7(0);
	switch (k) {
	case 0: case 1:                                        /* 켠 뒤 두 번 더 눌러야(3 → 4 → 5) 끈다 */
		if (at == 60) iv.kmh = k ? 29 : 34;
		if (at == 90 && k) iv.kmh = 32;                    /* 4 에서 9 로는 바로 가지 않는다: 8 을 거친다 */
		if (at == 120 && k) iv.kmh = 29;
		if (at == 450 || at == 485) iv_pm7(1);      /* 처음 누른 뒤 2초(타이머 4)는 스위치를 보지 않는다 */
		if (at == 460 || at == 495) iv_pm7(0);
		break;
	case 2: case 3:
		if (at == 60) iv.kmh = 34;
		if (at == 90 && k == 3) iv.kmh = 29;
		if (at == 100) iv_lamp(1, 0);
		if (at == 360) iv_lamp(1, 0x7D);
		break;
	case 4:                                                /* 9 에서 길게 눌러 끈다 */
		if (at == 60) iv.kmh = 34;
		if (at == 90) iv.kmh = 29;
		if (at == 110) iv_pm7(1);
		if (at == 470) iv_pm7(0);
		break;
	default: break;
	}
}
static void test_sm_run_rest(void) { sm_case("남은 전이", 620 + 5 * 520, in_sm_rest); }

/* 6. 센서·표시등·전압 고장: 켜는 동안 이미 있던 것과 켜진 뒤 생긴 것 */
static int sm_kind;
static void in_sm_fault(int t)
{
	static const int a[] = { 700, 1100, 1500, 1900, 2300 };
	CLEAR_DTC(t);
	if (t == 0) {
		if (sm_kind == 1) { iv_echo(1, 0, -1); iv_echo(1, 1, -1); iv_echo(1, 2, -1); }
		if (sm_kind == 2) iv_lamp(1, 0);
		if (sm_kind == 3) iv_volt(1, 0x30);
		if (sm_kind == 4) iv_lamp(0, 0xFF);
	}
	if (t == 600) { iv.gear = 5; iv.kmh = 6; }
	if (t == 640 || t == 1060 || t == 1460 || t == 1860 || t == 2260) iv_pm7(1);
	if (t == 655 || t == 1075 || t == 1475 || t == 1875 || t == 2275) iv_pm7(0);
	if (sm_kind && t == 900) { iv_all(0); iv_lamp(0, 0x7D); iv_lamp(1, 0x7D); iv_volt(1, 0x7D); }
	if (sm_kind) return;
	if (t == a[0]) { iv_echo(6, 0, -1); iv_echo(6, 1, -1); iv_echo(6, 2, -1); }
	if (t == a[0] + 250) iv_all(0);
	if (t == a[1]) iv_lamp(1, 0);
	if (t == a[1] + 250) iv_lamp(1, 0x7D);
	if (t == a[2]) iv_volt(1, 0x2C);
	if (t == a[2] + 200) iv_volt(1, 0x7D);
	if (t == a[3]) iv_lamp(1, 0xF8);
	if (t == a[3] + 250) iv_lamp(1, 0x7D);
	if (t == a[4]) iv_volt(0, 0x40);                       /* 전원(ACC)이 꺼졌다 */
	if (t == a[4] + 150) iv_volt(0, 0x94);
	if (t == a[4] + 350) iv_volt(0, 0xD8);
	if (t == a[4] + 450) iv_volt(0, 0x94);
}
static void test_sm_run_fault(void) { sm_kind = 0; sm_case("고장", 2900, in_sm_fault); }
static void test_sm_run_fault_on(void) { for (sm_kind = 1; sm_kind < 5; sm_kind++) { char m[40]; snprintf(m, sizeof m, "켤 때 고장 %d", sm_kind); sm_case(m, 1300, in_sm_fault); } }

/* 7. 사양: 이 ROM 의 묶음 0–8 과, 주차가 보는 칸을 무작위로 바꾼 것. NV 를 읽은 뒤 모듈이 받아 가기 전(450틱까지) 영상에 넣어 둔다 */
static void in_sm_spec(int t)
{
	in_sm_nv(t);
	if (t < 600) return;
	if (t == 600) { iv.closed = 1; iv.gear = 5; iv.kmh = 6; iv_all(60); }
	if (t == 640) iv_pm7(1);
	if (t == 655) iv_pm7(0);
	if (t == 700) iv.kmh = 15;
	if (t == 740) iv.kmh = 26;
	if (t == 780) { iv.kmh = 5; }
	if (t == 820) iv.kmh = 0;
	if (t == 880) iv.gear = 7;
	if (t == 990) iv.kmh = 3;
	if (t == 1040) { iv.kmh = 0; }
}
static void test_sm_run_sets1(void) { for (sm_set = 0; sm_set < 5; sm_set++) { char m[40]; snprintf(m, sizeof m, "묶음 %d", sm_set); sm_case(m, 1200, in_sm_spec); } }
static void test_sm_run_sets2(void) { for (sm_set = 5; sm_set < 9; sm_set++) { char m[40]; snprintf(m, sizeof m, "묶음 %d", sm_set); sm_case(m, 1200, in_sm_spec); } }
static void test_sm_run_spec(void) { for (sm_set = 9; sm_set < 14; sm_set++) { char m[40]; sm_seed = 0x51u * (unsigned)sm_set; snprintf(m, sizeof m, "사양 무작위 %d", sm_set - 8); sm_case(m, 1200, in_sm_spec); } }

/* 8. 진단 중: 세션 90·FA, 30 출력 시험(소리·조향), 3B E1 조향 시험 */
static void in_sm_diag(int t)
{
	CLEAR_DTC(t);
	if (t == 0) { iv.closed = 1; }
	if (t == 600) { iv.gear = 5; iv.kmh = 0; }
	if (t == 640 || t == 1000 || t == 2100) iv_pm7(1);
	if (t == 655 || t == 1015 || t == 2115) iv_pm7(0);
	if (t > 700 && t < 2500 && t % 100 == 50) IV_DIAG(0x3E, 0);
	switch (t) {
	case 700: IV_DIAG(0x10, 0x90); break;
	case 760: IV_DIAG(0x30, 0, 7, 1); break;
	case 830: IV_DIAG(0x30, 0, 7, 0); break;
	case 900: IV_DIAG(0x10, 0xFA); break;
	case 960: IV_DIAG(0x30, 0, 7, 1); break;
	case 1100: IV_DIAG(0x30, 0, 0); break;
	case 1130: { static const uint8_t d[8] = { 0x10, 11, 0x3B, 0xE1, 0, 10, 2, 0xFF }; iv_can(0, 0x7B1, 8, d); break; }       /* 3B E1: 10 × 두 점 */
	case 1140: { static const uint8_t d[8] = { 0x21, 0xF6, 4, 0, 0, 6 }; iv_can(0, 0x7B1, 8, d); break; }
	case 1200: IV_DIAG(0x30, 1, 1); break;
	case 1260: IV_DIAG(0x30, 1, 7, 6); break;
	case 1330: IV_DIAG(0x30, 1, 1); break;
	case 1600: IV_DIAG(0x30, 1, 0); break;
	case 1650: IV_DIAG(0x10, 0x81); break;
	case 1720: IV_DIAG(0x10, 0xFA); break;
	case 1760: { static const uint8_t d[8] = { 0x10, 11, 0x3B, 0xE1, 0, 10, 2, 0xFF }; iv_can(0, 0x7B1, 8, d); break; }
	case 1770: { static const uint8_t d[8] = { 0x21, 0xF6, 4, 0, 0, 6 }; iv_can(0, 0x7B1, 8, d); break; }
	case 1830: IV_DIAG(0x30, 1, 7, 6); break;
	case 1860: iv.gear = 7; break;
	case 1900: iv.closed = 0; iv.mdps = 6; break;
	case 1960: iv.closed = 1; break;
	case 1980: iv.gear = 5; break;
	default: break;
	}
}
static void test_sm_run_diag(void) { sm_case("진단", 2600, in_sm_diag); }

/* 9. 주차 탐색: 에뮬레이터 단계의 입력(tools/emu/run_parking.py) 그대로. 벽 – 빈 곳 – 벽 옆을 10 km/h 로 */
static void in_sm_search(int t)
{
	static double x;
	CLEAR_DTC(t);
	if (t == 0) x = 0;
	if (t == 600) iv.gear = 5;
	if (t == 620) iv_pm7(1);
	if (t == 640) iv_pm7(0);
	if (t >= 700 && t < 800) iv.kmh = (t - 700) / 10;
	if (t == 800) iv.kmh = 10;
	x += iv.kmh / 3.6 * 0.005;
	int n = x > 0 && (x < 5 || (x >= 12 && x < 17));
	if (t % 4 == 0 && t < 2200) { iv_echo(7, 2, n ? 80 : 0); iv_echo(6, 2, n && x < 5 ? 80 : 0); }
	if (t == 2200) iv.kmh = 0;
	if (t == 2260) iv.gear = 7;
}
static void test_sm_run_search(void) { sm_case("주차 탐색", 2500, in_sm_search); }
