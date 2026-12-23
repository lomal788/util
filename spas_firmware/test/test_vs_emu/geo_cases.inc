/* 탐지·조향 함수 961개를 하나씩 원본(emu_call)과 견준다 (task_park_detect.md 5절, task_steer.md 5절)
 *
 * 1. 원본 전체를 차 모형(car_sim.inc)으로 돌리며 함수 입구의 RAM·레지스터·스택을 모은다.
 * 2. 함수마다 모은 입력 그대로, 그것을 흔든 것, 경계값(0, 최대, 음수, 넘침 둘레, "없음" 3500, 90°)을 넣은 것을 원본과 C 에 준다.
 *    바꾸는 자리는 원본이 그 입력에서 읽은 바이트와 레지스터·스택 인자다.
 * 3. 반환값, 대응표의 모든 C 변수, 스택으로 받은 자리, BGND 를 견준다.
 * 흔든 입력 가운데 원본이 그 함수가 평소 닿지 않는 자리를 건드린 것(엉뚱한 색인)과 결과가 스택 찌꺼기로 달라지는 것은 빼고 수를 센다. 모은 입력은 찌꺼기로 갈린 것만 빼고 이름을 적는다.
 * 환경 변수 GEO_N 함수·입력마다 바꿔 볼 수 (기본 6), GEO_SEED 씨앗, GEO_FN 함수 하나만 (글로벌 주소), GEO_CACHE 모은 입력을 둘 파일, GEO_V 차이 자세히. 더 많이 돌린 결과는 progress_park_detect.md */
typedef struct { uint16_t d, x, sa; uint32_t r; uint8_t *rp; } gc_ctx;
typedef struct { uint16_t sp, x; uint8_t a, b; uint8_t lo[0x3000], hi[0x2000]; } gc_snap;
#define GC_PER 10                             /* 시나리오마다 함수 하나에서 모으는 수 */
#define GC_MAX 40
static uint8_t gc_stk[0x284];
static uint8_t gc_rom[0x20000];                /* FD 쪽. 원본은 16비트로 되감기므로 64K 뒤에도 같은 것을 둔다 */
static uint8_t *GP(uint16_t v)
{
	if (!v) return NULL;
	if (v >= 0x4000 && v < 0x8000) return gc_rom + v;
	if (v >= 0x3D7C && v < 0x4000) return gc_stk + v - 0x3D7C;
	if (v >= 0x15EA && v < 0x1860 && !park_find(v)) return um(v);
	return km(v);
}
static uint16_t gc_at(uint8_t *p)
{
	if (!p) return 0;
	if (p >= gc_stk && p < gc_stk + sizeof gc_stk) return (uint16_t)(p - gc_stk + 0x3D7C);
	return km_at(p);
}
#define GSB(n) gc_stk[(uint16_t)(c->sa + (n) - 0x3D7C)]
#define GSW(n) (uint16_t)(GSB(n) << 8 | GSB((n) + 1))
#define GSL(n) ((uint32_t)GSW(n) << 16 | GSW((n) + 2))
#include "geo_tab.inc"
#include "geo_val.inc"

static gc_snap **gc_s[GC_FN];
static uint32_t gc_hit[GC_FN], gc_next[GC_FN];
static int gc_n[GC_FN], gc_cap[GC_FN];
static int16_t *gc_hot;
static int gc_tick, gc_end, gc_done;
static void (*gc_in)(int);
static uint16_t gc_own[0x10000];              /* 대응표의 몇 번째 칸인가 + 1 */
static void gc_trace(void *u, emu_t *em, uint32_t pc)
{
	(void)u;
	if (pc < 0x400000 || pc >= 0x800000 || gc_done) return;
	if (pc == SR_TICK) {
		emu_can_frame f;
		while (emu_can_pop_tx(em, &f, NULL)) {}
		gc_tick = ew(0x1320);
		if (gc_tick >= gc_end) { gc_done = 1; return; }
		iv_bus(gc_tick); gc_in(gc_tick);
		return;
	}
	int k = gc_hot[pc - 0x400000];
	if (!k) return;
	k--;
	if (++gc_hit[k] < gc_next[k] || gc_n[k] >= gc_cap[k]) return;
	gc_next[k] = gc_hit[k] < 4 ? gc_hit[k] + 1 : gc_hit[k] * 2;
	emu_regs r;
	emu_get_regs(em, &r);
	gc_snap *s = malloc(sizeof *s);
	TEST_ASSERT_NOT_NULL(s);
	*s = (gc_snap){ .sp = r.sp, .x = r.x, .a = r.a, .b = r.b };
	emu_read_block(em, 0xFD000, s->lo, 0x3000); emu_read_block(em, 0xFA000, s->hi, 0x2000);
	gc_s[k][gc_n[k]++] = s;
}
static void gc_collect(const car_set *tab, int ticks)
{
	car_tab = tab; gc_in = in_car; gc_end = ticks; gc_done = 0; gc_tick = 0;
	for (int k = 0; k < GC_FN; k++) { gc_hit[k] = 0; gc_next[k] = 1; gc_cap[k] = gc_n[k] + GC_PER < GC_MAX ? gc_n[k] + GC_PER : GC_MAX; }
	hal_pc_reset();
	cov_add();
	emu_destroy(e); e = emu_create(pf, df);
	iv_reset(0); iv_start(); iv_swap(); so_echo_swap = iv_swap; rt_reset();
	nv_run_to(0x7E4F0F);
	emu_set_trace(e, gc_trace, NULL);
	uint64_t lim = emu_cycles(e) + 40000000ull + (uint64_t)ticks * 600000ull;
	for (int sw = 0; !gc_done && emu_cycles(e) < lim; ) {
		TEST_ASSERT_NOT_EQUAL(EMU_HALT, emu_run_cycles(e, 20000));
		if (gc_tick != sw) { sw = gc_tick; iv_swap(); }
	}
	emu_set_trace(e, NULL, NULL);
	so_echo_swap = NULL;
	TEST_ASSERT_TRUE(gc_done);
}

static uint32_t gc_bg[64], gc_rd[2048];
static uint16_t gc_wr[4096];                  /* 그 함수가 읽지 않고 쓰는 자리: 흔든 판에서는 다른 값을 미리 넣어 두어야 쓰기가 빠진 것이 드러난다 */
static uint8_t gc_seen[0x10000];
static int gc_bn, gc_rn, gc_wn, gc_tc_n, gc_tcw;
static uint16_t gc_tc[64], gc_tcsp;
static uint8_t gc_tabok[0x4000], gc_pcok[0x80000], gc_ran[0x80000];      /* gc_ran: 모은 입력에서 지난 명령 */
static int gc_learn, gc_tn;
static uint32_t gc_tm[2048];                  /* 흔든 판이 새로 읽거나(1<<16 없음) 쓴 자리. 새 갈래가 열리면 이것도 흔든다 */
static int gc_ptr(uint16_t l) { return (l >= 0x2435 && l < 0x243D) || l == 0x1B2F || l == 0x1B30 || l == 0x2A44 || l == 0x2A45 || l == 0x2CB7 || l == 0x2CB8 || l == 0x11F6 || l == 0x11F7; }      /* 주소를 담아 두는 자리는 흔들지 않는다 */
static uint8_t gc_reg[4096], gc_reg0[4096];   /* 이번에 원본이 건드린 대응표 칸, 그 함수가 평소 건드리는 칸 */
static void gc_step(void *u, emu_t *em, uint32_t pc)
{
	(void)u;
	if (gc_learn && pc >= 0x780000 && pc < 0x800000) gc_ran[pc - 0x780000] = 1;
	if (pc >= 0x780000 && pc < 0x800000 && pf[pc >= 0x7C0000 ? pc - 0x7C0000 + 0x20000 : pc - 0x780000] == 0 && gc_bn < 64) gc_bg[gc_bn++] = pc;
	if (pc != 0x7F41A6 && !gc_tcw) return;
	emu_regs r;
	emu_get_regs(em, &r);
	if (pc == 0x7F41A6) { gc_tcw = 1; gc_tcsp = r.sp; return; }
	if (r.sp > gc_tcsp) { gc_tcw = 0; if (gc_tc_n < 64) gc_tc[gc_tc_n++] = (uint16_t)(r.a << 8 | r.b); }
}
/* 명령마다 평소(모은 입력) 건드리는 대응표 칸 여덟까지. 흔든 색인이 다른 칸으로 넘어가면 1: 원본에서는 이어진 RAM 이지만 C 에서는 다른 변수다 */
static uint16_t gc_pcreg[0x80000][8];
static int gc_newreg(uint32_t pc, uint16_t reg, int learn)
{
	if (pc < 0x780000) return 0;
	uint16_t *q = gc_pcreg[pc - 0x780000];
	for (int i = 0; i < 8; i++) {
		if (q[i] == reg) return 0;
		if (!q[i]) { if (learn) q[i] = reg; return i > 0; }
	}
	return 0;
}
/* 0 됨, 1 끝나지 않음·멈춤, 2 엉뚱한 자리 */
static int gc_orig(int k, const gc_snap *s, const emu_regs *base, emu_regs *o, uint8_t *lo, uint8_t *hi, int trace, uint32_t *cyc)
{
	emu_regs r = *base;
	uint32_t g = gc_fn[k].g;
	int ret = gc_fn[k].ret, wild = 0;
	emu_write_block(e, 0xFD000, s->lo, 0x3000); emu_write_block(e, 0xFA000, s->hi, 0x2000);
	emu_write_global(e, 0x10, 0x0F);
	r.a = s->a; r.b = s->b; r.x = s->x; r.y = 0; r.sp = (uint16_t)(s->sp + ret); r.ccr |= 0x50; r.gpage = 0x0F;
	gc_bn = gc_tc_n = gc_tcw = gc_tn = 0;
	gc_learn = trace == 1;
	emu_mem_trace(e, trace != 0);
	emu_set_trace(e, gc_step, NULL);
	uint64_t c0 = emu_cycles(e);
	uint8_t pg = (uint8_t)(g >> 14);
	int st = emu_call(e, pg, (uint16_t)((g & 0x3FFF) | (pg == 0xFD ? 0x4000 : 0x8000)), ret == 3, &r, NULL, 0, o, 2000000);
	*cyc = (uint32_t)(emu_cycles(e) - c0);
	emu_set_trace(e, NULL, NULL);
	emu_mem_trace(e, false);
	if (st == EMU_CALL_HALTED) { cov_add(); emu_destroy(e); e = emu_create(pf, df); nv_run_to(0x7E4F0F); emu_us_enable(e, false); return 1; }
	if (st != EMU_CALL_RETURNED) return 1;
	if (trace) {
		size_t n;
		uint32_t tot;
		const emu_mem_access *m = emu_mem_log(e, &n, &tot);
		if (trace == 1) { gc_rn = gc_wn = 0; memset(gc_seen, 0, sizeof gc_seen); }
		memset(gc_reg, 0, sizeof gc_reg);
		for (size_t i = 0; i < n; i++) {
			uint32_t a = m[i].addr;
			if (a == 0x10 || a == 0x44 || a == 0x45) continue;
			if (a >= 0x7F4000 && a < 0x7F8000 && !m[i].write) {      /* 표. 흔든 색인이 표 밖을 읽으면 뺀다. 라이브러리(FD)가 제 표를 읽는 자리는 모은 입력에서 배운다 */
				if (trace == 1) gc_tabok[a - 0x7F4000] = 1;
				uint16_t q = (uint16_t)(a - 0x7F4000 + 0x4000);
				if (geo_rom_find(q)) gc_reg[4090 + (q >= 0x6FA4) + (q >= 0x74F9) + (q >= 0x7B60)] = 1;      /* 네 표 가운데 어느 것. 평소 안 읽는 표로 넘어가면 아래에서 뺀다 */
				else if (!gc_tabok[a - 0x7F4000]) wild = 1;
				continue;
			}
			if (a >= 0x780000 && !m[i].write && m[i].pc >= 0x780000 && (a >> 14) == (m[i].pc >> 14)) {      /* 제 쪽의 표. 평소 읽지 않는 명령이 읽으면 흔든 색인이 넘친 것 */
				if (trace == 1) gc_pcok[m[i].pc - 0x780000] = 1; else if (!gc_pcok[m[i].pc - 0x780000] && gc_ran[m[i].pc - 0x780000]) wild = 1;
				continue;
			}
			uint16_t l = a >= 0xFD000 && a < 0x100000 ? (uint16_t)(a - 0xFC000) : a >= 0xFA000 && a < 0xFC000 ? (uint16_t)(a - 0xF0000) : 0;
			if (!l) { wild = 1; continue; }
			if (trace == 1 && !gc_seen[l]) {
				gc_seen[l] = 1;
				int stk = l >= 0x3D7C && l < 0x4000, ptr = gc_ptr(l);
				if (m[i].write && gc_wn < 4096 && (stk ? l >= s->sp + ret : gc_own[l] && !ptr)) gc_wr[gc_wn++] = l;
			}
			if (trace == 2 && !gc_seen[l] && gc_tn < 2048 && !gc_ptr(l) && (l < 0x3D7C || l >= 0x4000 ? gc_own[l] != 0 : l >= s->sp + ret)) gc_tm[gc_tn++] = l | (uint32_t)(m[i].write != 0) << 16;
			if (l >= 0x3D7C && l < 0x4000) {
				if (l >= s->sp + ret && trace == 1 && !m[i].write && gc_rn < 2048) gc_rd[gc_rn++] = l;
				continue;
			}
			if (!gc_own[l]) { wild = 1; continue; }
			gc_reg[gc_own[l]] = 1;
			wild |= gc_newreg(m[i].pc, gc_own[l], trace == 1);
			if (trace == 1 && !m[i].write && gc_rn < 2048) {
				if (gc_ptr(l)) continue;
				int dup = 0;
				for (int q = gc_rn - 1; q >= 0 && q > gc_rn - 200; q--) if (gc_rd[q] == l) { dup = 1; break; }
				if (!dup) gc_rd[gc_rn++] = l;
			}
		}
	}
	emu_read_block(e, 0xFD000, lo, 0x3000); emu_read_block(e, 0xFA000, hi, 0x2000);
	return wild ? 2 : 0;
}
static const uint8_t *gc_b(const uint8_t *lo, const uint8_t *hi, uint16_t a) { return a < 0x4000 ? lo + (a - 0x1000) : hi + (a - 0xA000); }
static int gc_args(int k)
{
	int m = 0;
	for (const char *p = gc_fn[k].spec; *p; p++) if (*p == 's' || *p == 'p') {
		int o = atoi(p + 1), w = atoi(strchr(p, '.') + 1) / 8;
		if (o + w > m) m = o + w;
		p = strchr(p, ',');
	}
	return m;
}
static uint8_t gc_c[0x10000];
static char gc_msg[300];
static int gc_cmp(int k, const gc_snap *s, const emu_regs *o, const uint8_t *lo, const uint8_t *hi)
{
	uint8_t b[4096];
	int bad = 0, w = 0, rw = gc_fn[k].rw;
	gc_msg[0] = 0;
#define GM(...) do { bad++; if (w < 240) w += snprintf(gc_msg + w, sizeof gc_msg - (size_t)w, __VA_ARGS__); } while (0)
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (m->addr < 0x1000) continue;
		memcpy(b, gc_b(s->lo, s->hi, m->addr), m->size); entry_from_bytes(m, b);
	}
	memcpy(gc_stk, s->lo + 0x2D7C, sizeof gc_stk);
	ext_stub_reset();
	for (int i = 0; i < gc_tc_n; i++) ext_stub_tcnt_push(gc_tc[i]);
	gc_ctx c = { (uint16_t)(s->a << 8 | s->b), s->x, (uint16_t)(s->sp + gc_fn[k].ret), 0, NULL };
	gc_fn[k].fn(&c);
	for (unsigned i = 0; i < can_ram_map_n; i++) if (can_ram_map[i].addr >= 0x1000) entry_to_bytes(&can_ram_map[i], gc_c + can_ram_map[i].addr);
	memcpy(gc_c + 0x3D7C, gc_stk, sizeof gc_stk);
	uint32_t d = (uint32_t)(o->a << 8 | o->b), ro = gc_fn[k].rp ? d : rw == 8 ? o->b : rw == 16 ? d : rw == 32 ? (uint32_t)o->x << 16 | d : 0;
	uint32_t rc = gc_fn[k].rp ? gc_at(c.rp) : rw == 8 ? c.r & 0xFF : rw == 16 ? c.r & 0xFFFF : rw == 32 ? c.r : 0;
	if (ro != rc) GM(" 반환 %X/%X", (unsigned)ro, (unsigned)rc);
	int top = s->sp + gc_fn[k].ret + gc_args(k) + (gc_fn[k].g == 0x7CB5DE ? 2 : 0);      /* F2:B5DE: 읽지 않는 셋째 인자 자리를 제 변수로 쓴다 */
	for (int a = 0x1000; a < 0xC000; a++) {
		if (a == 0x4000) a = 0xA000;
		uint8_t v = *gc_b(lo, hi, (uint16_t)a);
		if (a >= 0x3D7C && a < 0x4000) { if (a >= top && v != gc_c[a]) GM(" 스택+%d %02X/%02X", a - s->sp, v, gc_c[a]); continue; }
		if (!gc_own[a]) { if (v != *gc_b(s->lo, s->hi, (uint16_t)a)) GM(" 대응표 밖 %04X", a); continue; }
		if (v != gc_c[a]) GM(" %04X %02X/%02X", a, v, gc_c[a]);
	}
	size_t n;
	const ext_call *x = ext_stub_log(&n);
	int cb = 0;
	for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND) { if (cb >= gc_bn || gc_bg[cb] != x[i].a) { GM(" BGND %06X", (unsigned)x[i].a); break; } cb++; }
	if (cb < gc_bn) GM(" BGND 원본만 %06X", (unsigned)gc_bg[cb]);
#undef GM
	return bad;
}
static uint16_t gc_val(uint16_t o, int w, int edge)
{
	uint32_t r = rnd(), q = r >> 8;
	static const uint16_t e1[] = { 0, 0, 1, 0xFF, 0x7F, 0x80, 0xFE, 0x81 };
	static const uint16_t e2[] = { 0, 0, 1, 0xFFFF, 0x7FFF, 0x7FFE, 0x8000, 0x8001, 3500, 0x3FFF, 0x4000, 0x4001, 0xC000, 0x00FF };
	if (w == 1) return edge ? (r % 9 == 8 ? (uint8_t)-o : e1[r % 8]) : r % 4 == 0 ? (uint8_t)(o + 1) : r % 4 == 1 ? (uint8_t)(o - 1) : r % 4 == 2 ? (uint8_t)(o ^ 1u << q % 8) : (uint8_t)(q % 8);
	if (edge) return r % 15 == 14 ? (uint16_t)-o : e2[r % 14];
	switch (r % 7) {
	case 0: return (uint16_t)(o + 1);
	case 1: return (uint16_t)(o - 1);
	case 2: return (uint16_t)(o * 2);
	case 3: return (uint16_t)((int16_t)o / 2);
	case 4: return (uint16_t)(o + q % 200 - 100);
	case 5: return (uint16_t)(q % 600 - 300);
	default: return (uint16_t)(q % 8000);
	}
}
static int gc_slot(uint16_t l) { return (l >= 0xA752 && l < 0xA77F) || (l >= 0xAA94 && l < 0xAAC1) || (l >= 0xAAE6 && l < 0xAB40); }      /* 구간 표의 차례 */
static void gc_shake(int k, gc_snap *m, int edge)
{
	char h = gc_fn[k].spec[0];
	for (int q = 0; q < gc_wn; q++) if (!gc_slot(gc_wr[q]) && rnd() % 4) *(uint8_t *)gc_b(m->lo, m->hi, gc_wr[q]) ^= (uint8_t)(1 + rnd() % 255);
	/* 읽거나 쓴 자리의 바로 옆 (한 칸 더 읽거나 쓰는 잘못). 그 앞뒤가 이 모듈의 RAM 일 때만 바꾼다 */
	static uint8_t mk[0x10000];                /* 원본이 읽거나 쓰는 자리 (읽는 자리는 아래에서 따로 흔든다) */
	memset(mk, 0, sizeof mk);
	for (int q = 0; q < gc_wn; q++) mk[gc_wr[q]] = 1;
	for (int q = 0; q < gc_rn; q++) mk[(uint16_t)gc_rd[q]] = 1;
	for (int q = 0; q < gc_wn + gc_rn; q++) for (int d = -2; d <= 2; d++) {
		uint16_t a = (uint16_t)((q < gc_wn ? gc_wr[q] : gc_rd[q - gc_wn]) + (uint32_t)d);
		if (mk[a] || gc_ptr(a) || gc_slot(a) || rnd() % 2 || (a >= 0x3D7C && a < 0x4000) || !gc_own[a]) continue;
		*(uint8_t *)gc_b(m->lo, m->hi, a) ^= (uint8_t)(1 + rnd() % 255);
	}
	for (int c = rnd() % 3 ? 1 : 2 + (int)(rnd() % 3); c > 0; c--) {
		int q = (int)(rnd() % (uint32_t)(gc_rn + 2));
		if (q >= gc_rn) {
			if (h == 'B') m->b = (uint8_t)gc_val(m->b, 1, edge);
			else if (h == 'D' || h == 'L' || h == 'A') { uint16_t z = gc_val((uint16_t)(m->a << 8 | m->b), 2, edge); m->a = (uint8_t)(z >> 8); m->b = (uint8_t)z; if (h == 'L') m->x = gc_val(m->x, 2, edge); }
			continue;
		}
		uint16_t l = (uint16_t)gc_rd[q];
		int w = q + 1 < gc_rn && gc_rd[q + 1] == (uint32_t)l + 1 && rnd() % 4 ? 2 : 1, ptr = 0;
		if (l >= 0x3D7C && l < 0x4000) for (const char *p = gc_fn[k].spec; *p; p++) if (*p == 's' || *p == 'p') {      /* 주소 인자는 그대로 둔다 */
			int off = m->sp + gc_fn[k].ret + atoi(p + 1);
			ptr |= *p == 'p' && l + w > off && l < off + 2;
			p = strchr(p, ',');
		}
		if (ptr) continue;
		/* 구간 표의 차례(칸 번호 45개씩)는 흔들지 않는다: 큰 번호는 표를 넘어 다른 모듈의 RAM 을 읽고 쓰는데 C 에는 거기가 다른 변수다 */
		if (gc_slot(l)) continue;
		uint8_t *b = (uint8_t *)gc_b(m->lo, m->hi, l);
		uint16_t z = gc_val(w == 1 ? b[0] : (uint16_t)(b[0] << 8 | b[1]), w, edge);
		const uint16_t *kv = gc_k + gc_ki[k];
		if (edge && kv[0] && rnd() % 2) z = (uint16_t)(kv[1 + rnd() % kv[0]] + rnd() % 3 - 1);       /* 그 함수가 견주는 상수의 바로 둘레 */
		else if (edge && rnd() % 3 == 0) {        /* 함께 읽은 다른 값의 바로 둘레 */
			uint16_t a = (uint16_t)gc_rd[rnd() % (uint32_t)gc_rn];
			if (a != 0x3FFF && a != 0xBFFF) {
				const uint8_t *y = gc_b(m->lo, m->hi, a);
				z = (uint16_t)((w == 1 ? y[0] : (y[0] << 8 | y[1])) + rnd() % 3 - 1);
				if (kv[0] && rnd() % 2) { uint16_t c1 = kv[1 + rnd() % kv[0]]; z = (uint16_t)(rnd() % 2 ? z + c1 : z - c1); }      /* a + 상수 와 견주는 곳의 같음 */
			}
		}
		if (w == 1) b[0] = (uint8_t)z; else { b[0] = (uint8_t)(z >> 8); b[1] = (uint8_t)z; }
	}
}
static void gc_run(int k, const emu_regs *base, int mut, long *cnt, int *fails)
{
	static gc_snap m, g;
	static uint8_t lo[0x3000], hi[0x2000], lo2[0x3000], hi2[0x2000];
	emu_regs o, o2;
	uint32_t cy;
	int bad = 0, wild;
	memset(gc_reg0, 0, sizeof gc_reg0);
	for (int i = 0; i < gc_n[k] && bad < 3; i++) for (int j = 0; j <= (gc_fn[k].only ? 0 : mut) && bad < 3; j++) {
		static gc_snap fr;
		static int hf;
		if (!j) hf = 0;
		m = hf && rnd() % 2 ? fr : *gc_s[k][i];
		if (j) {
			gc_shake(k, &m, j % 2);
			/* 표의 크기(인자)가 부르는 쪽이 주는 것보다 크거나 칸 번호(F3:90EF, 130F 가 묶는다)가 표를 넘으면 표 밖을 읽는다: C 에는 거기가 다른 변수다. 고리(F7:90DF F9:8987)는 크기가 2 의 거듭제곱일 때만 뜻이 있다 */
			static const struct { uint32_t g; uint8_t at, ring; } siz[] = { { 0x7DE1A9, 4, 0 }, { 0x7DE1ED, 4, 0 }, { 0x7DDFAF, 6, 0 }, { 0x7DE017, 6, 0 }, { 0x7D022D, 2, 0 }, { 0x7DD0DF, 6, 1 }, { 0x7E4987, 6, 1 } };
			const uint8_t *a = m.lo + (m.sp + gc_fn[k].ret - 0x1000), *a0 = gc_s[k][i]->lo + (m.sp + gc_fn[k].ret - 0x1000);
			int big = b16(m.lo + 0x30F) > b16(gc_s[k][i]->lo + 0x30F) || (gc_fn[k].g == 0x7CD0EF && b16(a) >> m.lo[0x30E] > 34) ||
				m.lo[0x1880] > 3 || m.lo[0x1913] > 3 ||
				m.hi[0x790] > 44 || m.hi[0x791] > 44 || m.hi[0xAC2] > 44 || m.hi[0xAC3] > 44 || m.hi[0x792] > 45 || m.hi[0xAC4] > 45;        /* 2880 2913: 세 칸 고리에 든 수, A790 A791 AAC2 AAC3: 점 45칸 고리의 다음·지금 칸, A792 AAC4: 든 수 */
			for (unsigned q = 0; q < sizeof siz / sizeof siz[0]; q++) if (siz[q].g == gc_fn[k].g) big |= b16(a + siz[q].at) > b16(a0 + siz[q].at) || (siz[q].ring && b16(a + siz[q].at) != b16(a0 + siz[q].at));
			if (big) { cnt[3]++; continue; }
		}
		int st = gc_orig(k, &m, base, &o, lo, hi, j ? 2 : 1, &cy);
		if (getenv("GEO_W")) { fprintf(stderr, "%d %06X %d %d\n", k, (unsigned)gc_fn[k].g, i, j); fflush(stderr); }      /* C 가 끝나지 않는 함수 찾기 */
		wild = st == 2;
		if (!j) for (unsigned q = 0; q < sizeof gc_reg; q++) gc_reg0[q] |= gc_reg[q];
		else for (unsigned q = 0; q < sizeof gc_reg; q++) wild |= q >= 4090 && gc_reg[q] & ~gc_reg0[q];
		if (st == 1 || (j && wild)) { cnt[3]++; if (!j) { printf("  %06X 표본 %d: 원본이 끝나지 않음\n", (unsigned)gc_fn[k].g, i); bad++; break; } continue; }
		cnt[!j ? 0 : j % 2 ? 2 : 1]++;
		if (j && gc_tn) {        /* 새 갈래: 거기서 읽는 자리도 흔들고, 다음 판의 반은 여기서 이어 간다 */
			for (int q = 0; q < gc_tn; q++) {
				uint16_t l = (uint16_t)gc_tm[q];
				if (gc_seen[l]) continue;
				gc_seen[l] = 1;
				if (gc_tm[q] >> 16) { if (gc_wn < 4096) gc_wr[gc_wn++] = l; } else if (gc_rn < 2048) { gc_rd[gc_rn++] = l; hf = 2; }
			}
			if (hf == 2) { fr = m; hf = 1; }
		}
		if (!j && cy > (uint32_t)cnt[5]) cnt[5] = (long)cy;
		if (!gc_cmp(k, &m, &o, lo, hi)) continue;
		/* 흔든 칸 번호로 만든 주소가 C 의 그 모듈에 없는 자리다: 견주지 않는다. 원본이 모은 입력으로도 읽던 구역이면 옮긴 코드가 잘못 읽은 것이라 견준다 */
		{
			const char *w = strstr(gc_msg, "BGND D1AA");
			if (j && w && !gc_reg0[gc_own[strtoul(w + 9, NULL, 16)]]) { cnt[3]++; continue; }
		}
		char keep[sizeof gc_msg];
		memcpy(keep, gc_msg, sizeof keep);
		{
			g = m;
			for (int q = 0x3D7C; q < m.sp; q++) g.lo[q - 0x1000] ^= 0x5A;
			int dif = gc_orig(k, &g, base, &o2, lo2, hi2, 0, &cy) != 0 || o.b != o2.b || o.a != o2.a || memcmp(hi, hi2, sizeof hi) != 0;
			for (int a = 0; a < 0x3000; a++) if (a < 0x2D7C || a >= m.sp - 0x1000 + gc_fn[k].ret) dif |= lo[a] != lo2[a];
			if (dif) { cnt[j ? 4 : 6]++; if (!j) printf("  %02X:%04X 표본 %d: 모은 입력이지만 원본의 결과가 스택 찌꺼기로 달라짐%s\n", (unsigned)(gc_fn[k].g >> 14 & 0xFF), (unsigned)(gc_fn[k].g & 0x3FFF) | 0x8000u, i, keep); continue; }
		}
		if (getenv("GEO_V")) {
			printf("  D %02X%02X X %04X SP %04X 스택", m.a, m.b, m.x, m.sp);
			for (int q = 0; q < 16; q++) printf(" %02X", m.lo[m.sp + gc_fn[k].ret + q - 0x1000]);
			printf("%s\n   바꾼 곳", keep);
			for (int a = 0x1000; a < 0xC000; a++) { if (a == 0x4000) a = 0xA000; uint8_t x = *gc_b(gc_s[k][i]->lo, gc_s[k][i]->hi, (uint16_t)a), y = *gc_b(m.lo, m.hi, (uint16_t)a); if (x != y) printf(" %04X %02X→%02X", a, x, y); }
			printf("\n");
			if (strtol(getenv("GEO_V"), NULL, 0) > 1) { size_t n; uint32_t tot; gc_orig(k, &m, base, &o, lo, hi, 2, &cy); const emu_mem_access *x = emu_mem_log(e, &n, &tot); for (size_t q = 0; q < n; q++) printf("    %06X %c %06X %02X\n", (unsigned)x[q].pc, x[q].write ? 'W' : 'R', (unsigned)x[q].addr, (unsigned)x[q].value); }
		}
		if (!bad++ && (*fails)++ < 20) printf("  %02X:%04X 표본 %d 바꿈 %d (원본/C)%s\n", (unsigned)(gc_fn[k].g >> 14 & 0xFF), (unsigned)(gc_fn[k].g & 0x3FFF) | 0x8000u, i, j, keep);
	}
}
/* 차 모형으로는 모이지 않는 입력을 더한다. 사양이 준비된 뒤의 상태(F8:B516 의 마지막 표본)를 빌려,
 * (1) 준비 표시를 0 으로 하여 초기화가 끝까지 가게 (2) 고른 종류를 3·5(직각, 원본에서도 고를 수 없다)로 (3) 인자 없는 함수는 그 상태 그대로 */
static void gc_more(void)
{
	static const struct { uint32_t g; uint16_t flag; } init[] = {
		{ 0x78829D, 0xA42A }, { 0x7D5BC5, 0xAEB3 }, { 0x7D0C91, 0xAE86 }, { 0x7DEA31, 0xBB4C }, { 0x7DC09A, 0xBB47 }, { 0x7E3440, 0xBB61 }, { 0x7E557C, 0xBB73 }, { 0x7DA688, 0xBB44 } };
	int d = gc_hot[0x7E3516 - 0x400000] - 1, n = gc_n[d];
	TEST_ASSERT_TRUE(n > 4);
	const gc_snap *from[3] = { gc_s[d][n - 1], gc_s[d][n / 2], gc_s[d][n - 3] };
	for (int k = 0; k < GC_FN; k++) {
		if (gc_fn[k].spec[0]) continue;
		uint16_t flag = 0;
		for (unsigned i = 0; i < sizeof init / sizeof init[0]; i++) if (init[i].g == gc_fn[k].g) flag = init[i].flag;
		int kind = gc_fn[k].g == 0x7D1029 || gc_fn[k].g == 0x7DC1B6;
		if (!flag && !kind && gc_n[k]) continue;
		for (int i = 0; i < (kind ? 6 : 3) && gc_n[k] < GC_MAX; i++) {
			gc_snap *q = malloc(sizeof *q);
			TEST_ASSERT_NOT_NULL(q);
			*q = *from[i % 3];
			static const uint16_t blk[3] = { 0x31A0, 0x3219, 0x30AE };          /* E7:BA0D 가 [1B2F] 에 넣는 직각 결과 자리. 0 이면 원본이 레지스터를 읽는다 */
			uint8_t *bp = (uint8_t *)gc_b(q->lo, q->hi, 0x1B2F);
			if (!bp[0] && !bp[1]) { bp[0] = (uint8_t)(blk[i % 3] >> 8); bp[1] = (uint8_t)blk[i % 3]; }
			if (flag) *(uint8_t *)gc_b(q->lo, q->hi, flag) = 0;
			if (kind) *(uint8_t *)gc_b(q->lo, q->hi, 0xBB58) = i < 3 ? 3 : 5;
			gc_s[k][gc_n[k]++] = q;
		}
	}
}
static void test_geo_fn(void)
{
	static const car_set r[] = { { 1, 60, 100, 285, 20, 3, 0, 3400, 1 }, { 1, 50, 60, 0, 20, 3, 12, 1300, 0 }, { 0 } }, l[] = { { 2, 55, 80, 0, 20, 4, 0, 3400, 0 }, { 0 } };
	long cnt[7] = { 0 };
	int fails = 0, got = 0, mut = getenv("GEO_N") ? atoi(getenv("GEO_N")) : 6;
	uint32_t only = getenv("GEO_FN") ? (uint32_t)strtoul(getenv("GEO_FN"), NULL, 16) : 0;
	if (!gc_hot) gc_hot = calloc(0x400000, sizeof *gc_hot);
	TEST_ASSERT_NOT_NULL(gc_hot);
	for (int i = 0; i < 2; i++) memcpy(gc_rom + 0x4000 + i * 0x10000, pf + 0x7F4000 - 0x7C0000 + 0x20000, 0x4000);
	for (int k = 0; k < GC_FN; k++) { gc_hot[gc_fn[k].g - 0x400000] = (int16_t)(k + 1); gc_s[k] = calloc(GC_MAX, sizeof **gc_s); }
	for (unsigned i = 0; i < can_ram_map_n; i++) for (unsigned q = 0; q < can_ram_map[i].size; q++) gc_own[(uint16_t)(can_ram_map[i].addr + q)] = (uint16_t)(i + 1);
	const char *cache = getenv("GEO_CACHE");      /* 모은 입력을 적어 두고 다시 쓰는 파일 (오류 주입처럼 여러 번 돌릴 때) */
	FILE *cf = cache ? fopen(cache, "rb") : NULL;
	if (cf) {
		int32_t k;
		while (fread(&k, sizeof k, 1, cf) == 1) { gc_snap *q = malloc(sizeof *q); TEST_ASSERT_TRUE(q && fread(q, sizeof *q, 1, cf) == 1); gc_s[k][gc_n[k]++] = q; }
		fclose(cf);
	} else {
		sm_seed = 5;
		gc_collect(r, 5800);
		gc_collect(l, 4500);
		if (cache && (cf = fopen(cache, "wb"))) {
			for (int32_t k = 0; k < GC_FN; k++) for (int i = 0; i < gc_n[k]; i++) { fwrite(&k, sizeof k, 1, cf); fwrite(gc_s[k][i], sizeof(gc_snap), 1, cf); }
			fclose(cf);
		}
	}
	gc_more();
	cov_add();
	emu_destroy(e); e = emu_create(pf, df); nv_run_to(0x7E4F0F); emu_us_enable(e, false);
	emu_regs base;
	emu_get_regs(e, &base);
	rng = getenv("GEO_SEED") ? (uint32_t)atoi(getenv("GEO_SEED")) : 20261223u;
	for (int k = 0; k < GC_FN; k++) {
		got += gc_n[k] > 0;
		if (!only || gc_fn[k].g == only) gc_run(k, &base, mut, cnt, &fails);
	}
	printf("탐지·조향 함수: %d 개 가운데 입력을 모은 것 %d, 견줌 %ld (모은 것 %ld, 흔든 것 %ld, 경계값 %ld), 다름 %d 개. 뺀 것: 엉뚱·끝나지 않음 %ld, 스택 찌꺼기 %ld(모은 입력 %ld). 가장 긴 함수 %ld 사이클\n",
	       GC_FN, got, cnt[0] + cnt[1] + cnt[2], cnt[0], cnt[1], cnt[2], fails, cnt[3], cnt[4], cnt[6], cnt[5]);
	for (int k = 0; k < GC_FN; k++) { for (int i = 0; i < gc_n[k]; i++) free(gc_s[k][i]); free(gc_s[k]); gc_n[k] = 0; }
	cov_add();
	emu_destroy(e); e = emu_create(pf, df);
	hal_pc_reset(); ext_stub_reset();
	TEST_ASSERT_EQUAL_INT(0, fails);
}
/* ROM 표가 원본 P-Flash 와 같은가 (geo_rom.c 와 같이 쓰는 us_mem.c 의 표) */
static void test_geo_rom(void)
{
	int n = 0;
	for (int a = 0x4000; a < 0x8000; a++) {
		const uint8_t *p = geo_rom_find((uint16_t)a);
		if (!p) continue;
		TEST_ASSERT_EQUAL_HEX8_MESSAGE(fd((uint16_t)a)[0], *p, "ROM 표");
		n++;
	}
	printf("탐지·조향 ROM 표: %d 바이트 같음\n", n);
	TEST_ASSERT_GREATER_THAN(3000, n);
}
