/* 함수마다 원본(emu_call)과 C 를 견준다. cmp <일꾼 i> <일꾼 수> <바꾼 표본 수> <씨앗> <덮은 자리 파일> <새 표본 파일> <표본 파일...>   CMP_FN=주소 하나만 */
#define main tm_main
#include "test_main.c"
#undef main
#include <windows.h>
typedef struct { uint16_t d, x; uint16_t sa; uint32_t r; uint8_t *rp; } ctx;
static uint8_t stk[0x400];
#ifdef FLAT
#define P(v) ((v) ? FLT + (uint16_t)(v) : 0)
#define SA(n) FLT[(uint16_t)(c->sa + (n))]
#else
static uint8_t rompg[0x4000];
static uint8_t *P(uint16_t v) { if (!v) return 0; if (v >= 0x4000 && v < 0x8000) return rompg + v - 0x4000; if (v >= 0x15EA && v < 0x1860 && !park_find(v)) return um(v); if (v >= 0x3D7C && v < 0x4000) return stk + (v - 0x3D7C); return km(v); }
#define SA(n) stk[c->sa + (n) - 0x3D7C]
#endif
#define SB(n) SA(n)
#define SW(n) (uint16_t)(SA(n) << 8 | SA((n) + 1))
#define SL(n) ((uint32_t)SW(n) << 16 | SW((n) + 2))
#include "thunk.inc"
#include "dict.inc"
typedef struct { uint32_t fi; uint16_t sp; uint8_t a, b; uint16_t x, y; uint32_t t; uint8_t lo[0x3000], hi[0x2000]; } snap;
static uint8_t own[0x10000];                  /* 1 mod·park, 2 다른 C 변수 */
static int16_t *hot; static int have[2000], newn[2000];
static FILE *newf; static const char *curname = "-"; static volatile LONG beat; static char curinfo[200];
static uint32_t obg[256], tc[64]; static int obn, tcn, tcw; static uint16_t tcsp; static int capon; static int curk;
static uint8_t gop[0x60000], cond[0x60000], cov[0x60000];   /* 조건 분기의 길이, 견준 실행에서 지난 갈래(1 분기함 2 안 함) */
static uint32_t pb_, blist[20000]; static int bln; static uint8_t brun[0x60000];
static void cov_new(void) { for (int i = 0; i < bln; i++) brun[blist[i]] = 0; bln = 0; pb_ = 0; }
static int cov_ok(void) { int n = 0; for (int i = 0; i < bln; i++) { n += (brun[blist[i]] & ~cov[blist[i]]) != 0; cov[blist[i]] |= brun[blist[i]]; } return n; }
static uint8_t *G_(snap *s, uint16_t a) { return a < 0x4000 ? s->lo + (a - 0x1000) : s->hi + (a - 0xA000); }
static uint32_t pth[4000]; static int ptn;
static void tr2(void *u, emu_t *em, uint32_t pc)
{
	(void)u;
	if (ptn < 4000) pth[ptn++] = pc;
	if (pc >= 0x780000 && pc < 0x800000) {
		uint8_t op = pf[pc >= 0x7C0000 ? pc - 0x7C0000 + 0x20000 : pc - 0x780000];
		if (op == 0 && obn < 256) obg[obn++] = pc;
		if (pb_) { uint32_t q = pb_ - 1; uint32_t g = q >= 0x20000 ? q - 0x20000 + 0x7C0000 : q + 0x780000; if (!brun[q] && bln < 20000) blist[bln++] = q; brun[q] |= pc == g + cond[q] % 64 ? 2 : 1; pb_ = 0; }
		uint32_t o = pc >= 0x7C0000 ? pc - 0x7C0000 + 0x20000 : pc - 0x780000;
		if (cond[o] & 0x3F) pb_ = o + 1;
	}
	if (pc == 0x7F41A6) { emu_regs r; emu_get_regs(em, &r); tcw = 1; tcsp = r.sp; return; }
	if (tcw) { emu_regs r; emu_get_regs(em, &r); if (r.sp > tcsp) { tcw = 0; if (tcn < 64) tc[tcn++] = (uint32_t)(r.a << 8 | r.b); } }
	if (!capon || pc < 0x400000 || pc >= 0x800000) return;
	int k = hot[pc - 0x400000]; if (!k) return; k--;
	if (k == curk || have[k] + newn[k] >= 24 || rnd() % 3) return;
	emu_regs r; emu_get_regs(em, &r);
	static snap s; s.fi = fn[k].g; s.sp = r.sp; s.a = r.a; s.b = r.b; s.x = r.x; s.y = r.y; s.t = 0xFFFFFFFF;
	emu_read_block(em, 0xFD000, s.lo, 0x3000); emu_read_block(em, 0xFA000, s.hi, 0x2000);
	fwrite(&s, sizeof s, 1, newf); newn[k]++;
}
static void *jb[5]; static volatile int in_c, trapped;   /* 1 배열 밖(gcc 의 검사), 2 접근 오류, 3 끝나지 않음 */
static void jump_(void) { __builtin_longjmp(jb, 1); }
static LONG WINAPI veh(EXCEPTION_POINTERS *x)
{
	if (!in_c) return EXCEPTION_CONTINUE_SEARCH;
	DWORD c = x->ExceptionRecord->ExceptionCode;
	if (c != EXCEPTION_ILLEGAL_INSTRUCTION && c != EXCEPTION_ACCESS_VIOLATION && c != EXCEPTION_INT_DIVIDE_BY_ZERO && c != EXCEPTION_STACK_OVERFLOW) return EXCEPTION_CONTINUE_SEARCH;
	trapped = c == EXCEPTION_ILLEGAL_INSTRUCTION ? 1 : 2; in_c = 0;
	x->ContextRecord->Rip = (DWORD64)jump_; x->ContextRecord->Rsp = (x->ContextRecord->Rsp & ~15ull) - 0x108;
	return EXCEPTION_CONTINUE_EXECUTION;
}
static HANDLE mainth;
static LONG WINAPI crash(EXCEPTION_POINTERS *x) { printf("!죽음 %s %s 코드 %08lX\n", curname, curinfo, x->ExceptionRecord->ExceptionCode); fflush(stdout); fclose(newf); _exit(3); return 0; }
static DWORD WINAPI dog(void *u) { (void)u; LONG o = -1; int n = 0; for (;;) { Sleep(150); if (beat == o) { if (++n > 2 && in_c) { SuspendThread(mainth); if (in_c) { CONTEXT c; c.ContextFlags = CONTEXT_CONTROL; GetThreadContext(mainth, &c); if (c.Rip < 0x7FF000000000ull || 1) { in_c = 0; trapped = 3; c.Rip = (DWORD64)jump_; c.Rsp = (c.Rsp & ~15ull) - 0x108; SetThreadContext(mainth, &c); } } ResumeThread(mainth); n = 0; } if (n > 40) { printf("!멈춤 %s %s\n", curname, curinfo); fflush(stdout); _exit(4); } } else { o = beat; n = 0; } } return 0; }
static int nargs(int k);
static emu_regs base;
/* 원본을 한 번. 0 = 됨 1 = 오래 걸림·멈춤 2 = 엉뚱한 주소 */
static uint32_t raddr[4096]; static int rn; static uint16_t waddr[4096]; static int wn; static uint8_t wseen[0x10000];
static int orig(int k, const snap *s, emu_regs *o, uint8_t *lo, uint8_t *hi, int trace, uint64_t *cyc)
{
	emu_regs r = base; InterlockedIncrement(&beat);
	emu_write_block(e, 0xFD000, s->lo, 0x3000); emu_write_block(e, 0xFA000, s->hi, 0x2000);
	int ret = fn[k].ret;
	r.a = s->a; r.b = s->b; r.x = s->x; r.y = s->y; r.sp = (uint16_t)(s->sp + ret); r.ccr |= 0x50; r.gpage = 0x0F;
	cov_new(); ptn = 0; obn = tcn = tcw = 0; emu_write_global(e, 0x10, 0x0F);
	emu_mem_trace(e, trace);
	emu_set_trace(e, tr2, NULL);
	uint64_t c0 = emu_cycles(e);
	int st = emu_call(e, (uint8_t)(fn[k].g >> 14 & 0xFF), (uint16_t)((fn[k].g & 0x3FFF) | ((fn[k].g >> 14 & 0xFF) == 0xFD ? 0x4000 : 0x8000)), ret == 3, &r, NULL, 0, o, 4000000);
	*cyc = emu_cycles(e) - c0;
	emu_set_trace(e, NULL, NULL);
	if (trace) {
		size_t n; uint32_t tot; const emu_mem_access *m = emu_mem_log(e, &n, &tot);
		wn = 0; memset(wseen, 0, sizeof wseen);
		rn = 0; if (tot > n) { static int once; if (!once++) printf("기록 넘침 %s %u > %u\n", curname, (unsigned)tot, (unsigned)n); }
		for (size_t i = 0; i < n; i++) {
			uint32_t a = m[i].addr;
			int ok = (a >= 0xFD000 && a < 0x100000) || (a >= 0xFA000 && a < 0xFC000) || (a >= 0x7F4000 && a < 0x7F8000 && !m[i].write) || a == 0x10 || a == 0x44 || a == 0x45 || (a >= 0x780000 && !m[i].write && cond[m[i].pc >= 0x7C0000 ? m[i].pc - 0x7C0000 + 0x20000 : m[i].pc - 0x780000] & 0x80);
			if (a >= 0xFC000 && a < 0x100000 && m[i].pc >= 0x780000 && gop[m[i].pc >= 0x7C0000 ? m[i].pc - 0x7C0000 + 0x20000 : m[i].pc - 0x780000]) ok = 0;   /* 0F 쪽 주소가 C000 을 넘어 되감김 */
			if (ok && m[i].write && a >= 0xFFD7C && (int)(a - 0xFC000) >= s->sp + ret && (int)(a - 0xFC000) < s->sp + ret + 24 && m[i].pc >= 0x780000 && !(cond[m[i].pc >= 0x7C0000 ? m[i].pc - 0x7C0000 + 0x20000 : m[i].pc - 0x780000] & 0x40) && (int)(a - 0xFC000) < s->sp + ret + nargs(k)) ok = 0;   /* 포인터로 제 인자를 덮어씀 */
			if (ok && m[i].write && s->sp == 0x3F00 && a >= 0xFFD7C && a < 0xFFDBC && m[i].pc >= 0x780000 && !(cond[m[i].pc >= 0x7C0000 ? m[i].pc - 0x7C0000 + 0x20000 : m[i].pc - 0x780000] & 0x40)) ok = 0;   /* 가짜 버퍼를 넘쳐 스택까지 씀 */
			if (m[i].write && a >= 0xFFB00 && a < 0xFFD7C && m[i].pc >= 0x780000 && (cond[m[i].pc >= 0x7C0000 ? m[i].pc - 0x7C0000 + 0x20000 : m[i].pc - 0x780000] & 0x40) && s->sp == 0x3F00) ok = 0;   /* 가짜 SP 에서 스택이 넘침 */
			if (fn[k].g == 0x79A8D5 && !m[i].write && a >= 0xFFD00 && a < (uint32_t)0xFC000 + s->sp && !(cond[m[i].pc >= 0x7C0000 ? m[i].pc - 0x7C0000 + 0x20000 : m[i].pc - 0x780000] & 0x40)) ok = 0;
			if (fn[k].g == 0x7D022D && !m[i].write && a >= 0xFFD7C && a < 0xFFF10 && !(cond[m[i].pc - 0x7C0000 + 0x20000] & 0x40)) ok = 0;   /* 제 스택 자리까지 훑음 */
			if (fn[k].g == 0x79B9C6 && s->lo[0x8D7] > 4) ok = 0;   /* 구간 수가 넷을 넘으면 지역 배열 밖을 읽는다 */
			if (!ok) { if (getenv("CMP_WILD")) printf("  엉뚱 %06X %s pc %06X\n", (unsigned)a, m[i].write ? "쓰기" : "읽기", (unsigned)m[i].pc); emu_mem_trace(e, false); return 2; }
			static uint32_t wa; if (!wa) wa = getenv("CMP_WA") ? (uint32_t)strtoul(getenv("CMP_WA"), 0, 16) : 1; if (m[i].write && (a == wa || a == wa + 1)) printf("    쓰기 %06X = %X pc %06X\n", (unsigned)a, (unsigned)m[i].value, (unsigned)m[i].pc);
			if (a < 0x100000 && a > 0x100) {
				uint16_t l = (uint16_t)(a >= 0xFD000 ? a - 0xFC000 : a - 0xF0000);
				if (!wseen[l]) { wseen[l] = 1; if (m[i].write && wn < 4096 && !((l >= 0x3D7C && l < 0x4000 && l < s->sp + ret) || l == 0x11F6 || l == 0x11F7 || (l >= 0x2435 && l < 0x243D) || (l >= 0x1B2F && l < 0x1B31) || (l >= 0x2A44 && l < 0x2A46) || (l >= 0x2CB7 && l < 0x2CB9))) waddr[wn++] = l; }
			}
			if (!m[i].write && rn < 4096 && a < 0x100000 && a > 0x100) {
				uint16_t l = (uint16_t)(a >= 0xFD000 ? a - 0xFC000 : a - 0xF0000);
				if ((l >= 0x3D7C && l < 0x4000 && l < s->sp + ret) || l == 0x11F6 || l == 0x11F7 || (l >= 0x2435 && l < 0x243D) || (l >= 0x1B2F && l < 0x1B31) || (l >= 0x2A44 && l < 0x2A46) || (l >= 0x2CB7 && l < 0x2CB9)) continue;
				int dup = 0; for (int q = rn - 1; q >= 0 && q > rn - 200; q--) if (raddr[q] == l) { dup = 1; break; }
				if (!dup) raddr[rn++] = l;
			}
		}
		emu_mem_trace(e, false);
	}
	if (st != EMU_CALL_RETURNED) { if (st == EMU_CALL_HALTED) { emu_destroy(e); e = emu_create(pf, df); nv_run_to(0x7E4F0F); } return 1; }
	emu_read_block(e, 0xFD000, lo, 0x3000); emu_read_block(e, 0xFA000, hi, 0x2000);
	return 0;
}
static snap *cur_; static uint8_t cm_[0x10000];                  /* C 의 결과를 원본 주소로 */
static void c_load(const snap *s)
{
	uint8_t b[4096];
	for (unsigned i = 0; i < can_ram_map_n; i++) {
		const can_ram_entry *m = &can_ram_map[i];
		if (m->addr < 0x1000) continue;
		memcpy(b, G_((snap *)s, m->addr), m->size); entry_from_bytes(m, b);
	}
#ifdef FLAT
	memcpy(FLT + 0x1000, s->lo, 0x3000); memcpy(FLT + 0xA000, s->hi, 0x2000);
#else
	memcpy(stk, s->lo + 0x2D7C, 0x284);
#endif
}
static void c_take(void)
{
	for (unsigned i = 0; i < can_ram_map_n; i++) { const can_ram_entry *m = &can_ram_map[i]; if (m->addr >= 0x1000) entry_to_bytes(m, cm_ + m->addr); }
#ifdef FLAT
	for (int a = 0x1000; a < 0xC000; a++) {     /* 남의 자리는 포인터로 쓴 것만 */
		if (a == 0x4000) a = 0xA000;
		if (own[a] != 2 || FLT[a] != *G_(cur_, (uint16_t)a)) cm_[a] = FLT[a];
	}
	memcpy(cm_ + 0x3D7C, FLT + 0x3D7C, 0x284);
#else
	memcpy(cm_ + 0x3D7C, stk, 0x284);
#endif
}
static uint16_t at_(uint8_t *p) { if (!p) return 0;
#ifdef FLAT
	return (uint16_t)(p - FLT);
#else
	if (p >= stk && p < stk + sizeof stk) return (uint16_t)(p - stk + 0x3D7C); return km_at(p);
#endif
}
static int nargs(int k) { int m = 0; const char *p = fn[k].spec; for (; *p; p++) if (*p == 's' || *p == 'p') { int o = atoi(p + 1), w; const char *q = strchr(p, '.'); w = atoi(q + 1) / 8; if (o + w > m) m = o + w; p = strchr(p, ','); } return m; }
static char msg[600]; static int exact;
static int nullarg; static int wildc(int k) { (void)k; return nullarg; }     /* 빈 포인터를 준 가짜 상태에서 0 번지를 건드림 */
static long edge_n;
static int cmp1(int k, const snap *s, const emu_regs *o, const uint8_t *lo, const uint8_t *hi)
{
	ctx c = { (uint16_t)(s->a << 8 | s->b), s->x, (uint16_t)(s->sp + fn[k].ret), 0, 0 };
	size_t n; int bad = 0, w = 0;
	cur_ = (snap *)s; c_load(s); ext_stub_reset();
	for (int i = 0; i < tcn; i++) ext_stub_tcnt_push((uint16_t)tc[i]);
	InterlockedIncrement(&beat);
	trapped = 0; if (!__builtin_setjmp(jb)) { in_c = 1; fn[k].fn(&c); } in_c = 0;
	if (trapped) { snprintf(msg, sizeof msg, " C 가 %s", trapped == 1 ? "배열 밖" : trapped == 2 ? "접근 오류" : "끝나지 않음"); return !exact && (trapped == 1 || (trapped == 2 && wildc(k))) ? -1 : 1; }
	InterlockedIncrement(&beat);
	c_take();
	msg[0] = 0;
#define M(...) do { if (w < 520) w += snprintf(msg + w, sizeof msg - (size_t)w, __VA_ARGS__); } while (0)
	uint32_t ro = fn[k].rp ? (uint32_t)(o->a << 8 | o->b) : fn[k].rw == 8 ? o->b : fn[k].rw == 16 ? (uint32_t)(o->a << 8 | o->b) : fn[k].rw == 32 ? (uint32_t)o->x << 16 | (uint32_t)(o->a << 8 | o->b) : 0;
	uint32_t rc = fn[k].rp ? at_(c.rp) : fn[k].rw == 8 ? (c.r & 0xFF) : fn[k].rw == 16 ? (c.r & 0xFFFF) : fn[k].rw == 32 ? c.r : 0;
	if (ro != rc) { bad++; M(" 반환 원본 %X C %X", (unsigned)ro, (unsigned)rc); }
	int top = s->sp + fn[k].ret + nargs(k) + (fn[k].g == 0x7CB5DE ? 2 : 0);   /* F2:B5DE: 읽지 않는 셋째 인자 자리를 제 변수로 쓴다 */
	for (int a = 0x1000; a < 0xC000; a++) {
		if (a == 0x4000) a = 0xA000;
		uint8_t v = a < 0x4000 ? lo[a - 0x1000] : hi[a - 0xA000];
		if (a >= 0x3D7C && a < 0x4000) { if (a < top) continue; if (v != cm_[a]) { bad++; M(" 스택+%d %02X/%02X", a - s->sp, v, cm_[a]); } continue; }
		if (!own[a]) {
			if (v != *G_((snap *)s, (uint16_t)a) && exact) { bad++; M(" 대응표에 없는 %04X 를 원본이 씀", a); continue; }
#ifndef FLAT
			continue;
#endif
		}
		if (v != cm_[a]) { bad++; M(" %04X %02X/%02X", a, v, cm_[a]); }
	}
	const ext_call *x = ext_stub_log(&n); int cb = 0;
	if (!exact) for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND && x[i].a >> 20 == 0xD1A) return -1;
	for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND) { if (cb < obn && obg[cb] != x[i].a) { bad++; M(" BGND %06X/%06X", (unsigned)obg[cb], (unsigned)x[i].a); break; } cb++; }
	if (exact) for (size_t i = 0; i < n; i++) if (x[i].fn == EXT_BGND && x[i].a >> 20 == 0xD1A) M(" 없는주소 %08X", (unsigned)x[i].a);
	if (cb != obn && !strstr(msg, "BGND")) { bad++; M(" BGND 수 %d/%d (%06X)", obn, cb, (unsigned)(obn > cb ? obg[cb] : 0)); }
	return bad;
}
/* 흔들기: 지금 값 둘레 */
static uint16_t shake(uint16_t o, int w)
{
	uint32_t r = rnd();
	if (w == 1) switch (r % 6) { case 0: return (uint8_t)(o + 1); case 1: return (uint8_t)(o - 1); case 2: return (uint8_t)(o ^ 1u << (r >> 8) % 8); case 3: return (uint8_t)(o + (r >> 8) % 21 - 10); case 4: return (uint8_t)((r >> 8) % 8); default: return (uint8_t)(r >> 8); }
	switch (r % 9) { case 0: return (uint16_t)(o + 1); case 1: return (uint16_t)(o - 1); case 2: return (uint16_t)(o * 2); case 3: return (uint16_t)((int16_t)o / 2); case 4: return (uint16_t)(o + (r >> 8) % 200 - 100); case 5: return (uint16_t)((r >> 8) % 600 - 300); case 6: return (uint16_t)((r >> 8) % 8000); case 7: return (uint16_t)((r >> 8) % 30); default: return (uint16_t)(r >> 8); }
}
/* 경계값: 0(나누는 수도), 최대, 음수, 넘침 둘레, "없음" 표시 3500 */
static uint16_t edge(uint16_t o, int w)
{
	uint32_t r = rnd(), d = (r >> 16) % 3;
	if (w == 1) switch (r % 9) { case 0: case 1: return 0; case 2: return 1; case 3: return 0xFF; case 4: return 0x7F; case 5: return 0x80; case 6: return (uint8_t)-o; case 7: return 0xFE; default: return 0x81; }
	switch (r % 14) { case 0: case 1: return 0; case 2: return 1; case 3: return 0xFFFF; case 4: return (uint16_t)(0x7FFF - d); case 5: return (uint16_t)(0x8000 + d); case 6: return (uint16_t)-o; case 7: return 0x0DAC; case 8: return (uint16_t)(0x4000 - 1 + d); case 9: return (uint16_t)(0xC000 - 1 + d); case 10: return (uint16_t)(0xB504 + d); case 11: return (uint16_t)(0x00FF + d); case 12: return (uint16_t)(0xFF7F + d); default: return (uint16_t)(0xFFFF - d); }
}
static int how; static uint16_t val(uint16_t o, int w)
{
	if (dict_[curk].n && rnd() % 4 == 0) { uint16_t z = (uint16_t)(dict_[curk].v[rnd() % (uint32_t)dict_[curk].n] + (rnd() % 2 ? 0 : (int)(rnd() % 3) - 1)); return w == 1 ? (uint8_t)z : z; }   /* 이 함수가 견주는 상수 둘레 */
	return how ? edge(o, w) : shake(o, w); }
int main(int argc, char **argv)
{
	int wi = atoi(argv[1]), wn = atoi(argv[2]), mut = atoi(argv[3]); rng = (uint32_t)atoi(argv[4]) * 7919u + (uint32_t)wi * 104729u + 1;
	uint32_t only_fn = getenv("CMP_FN") ? (uint32_t)strtoul(getenv("CMP_FN"), 0, 16) : 0; int verb = getenv("CMP_V") != 0;
	uint32_t skip[64]; int skn = 0; { char *p = getenv("CMP_SKIP"); while (p && *p && skn < 64) { skip[skn++] = (uint32_t)strtoul(p, &p, 16); if (*p == ',') p++; } }
	double sec = getenv("CMP_SEC") ? atof(getenv("CMP_SEC")) : 45;
	SetUnhandledExceptionFilter(crash); AddVectoredExceptionHandler(1, veh); DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &mainth, 0, FALSE, DUPLICATE_SAME_ACCESS);
#ifdef FLAT
	{ HANDLE h = CreateFileMappingA(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, 0x10000, 0); for (int i = -1; i < 2; i++) if (!MapViewOfFileEx(h, FILE_MAP_ALL_ACCESS, 0, 0, 0x10000, FLT + i * 0x10000)) return 6; }
#endif
	 setvbuf(stdout, NULL, _IONBF, 0);
	pf = load("org/P-Flash.bin", EMU_PFLASH_SIZE); df = load("org/D-Flash.bin", EMU_DFLASH_SIZE);
	newf = fopen(argv[6], "wb"); setvbuf(newf, NULL, _IOFBF, 1 << 20);
	hot = calloc(0x400000, 2); for (int i = 0; i < FN_N; i++) hot[fn[i].g - 0x400000] = (int16_t)(i + 1);
	for (unsigned i = 0; i < can_ram_map_n; i++) for (unsigned q = 0; q < can_ram_map[i].size; q++) own[(uint16_t)(can_ram_map[i].addr + q)] = !strncmp(can_ram_map[i].name, "mod.", 4) || !strncmp(can_ram_map[i].name, "park.", 5) ? 1 : 2;
#ifndef FLAT
	memcpy(rompg, pf + 0x7F4000 - 0x7C0000 + 0x20000, 0x4000);
#endif
#ifdef FLAT
	memcpy(FLT + 0x4000, pf + 0x7F4000 - 0x7C0000 + 0x20000, 0x4000); for (int i = -1; i < 2; i++) { DWORD o_; VirtualProtect(FLT + i * 0x10000 + 0x4000, 0x4000, PAGE_READONLY, &o_); }
#endif
	/* 표본 읽기 */
	static snap *S[2000][64]; static int seen[2000]; static uint16_t pool[4096]; int pn = 0; static snap any[64]; int an = 0, tot = 0;
	for (int f = 7; f < argc; f++) {
		FILE *q = fopen(argv[f], "rb"); if (!q) continue;
		snap t; setvbuf(q, NULL, _IOFBF, 1 << 22);
		while (fread(&t, sizeof t, 1, q) == 1) {
			int k = hot[t.fi - 0x400000] - 1; if (k < 0) continue;
			have[k]++; seen[k]++;
			if (tot++ % 997 == wi && an < 64) any[an++] = t;
			for (const char *p = fn[k].spec; *p == 'P'; p++) if (pn < 4096 && ((t.a >= 0x10 && t.a < 0x3D) || (t.a >= 0xA0 && t.a < 0xBC))) pool[pn++] = (uint16_t)(t.a << 8 | t.b);
			if (k % wn != wi && fn[k].g != only_fn) continue;
			int slot = have[k] <= 64 ? have[k] - 1 : (int)(rnd() % (uint32_t)have[k]); if (slot >= 64) continue;
			if (!S[k][slot]) S[k][slot] = malloc(sizeof t);
			*S[k][slot] = t;
		}
		fclose(q);
	}
	hal_pc_reset(); ext_stub_reset(); e = emu_create(pf, df); nv_run_to(0x7E4F0F); emu_get_regs(e, &base); emu_us_enable(e, false);
	long kind[4] = { 0 }; { FILE *q = fopen(getenv("CMP_COND"), "rb"); if (!q || fread(cond, 1, sizeof cond, q) != sizeof cond) return 5; fclose(q); char nmg[300]; snprintf(nmg, sizeof nmg, "%.*s/gop.bin", (int)(strrchr(getenv("CMP_COND"), '/') - getenv("CMP_COND")), getenv("CMP_COND")); q = fopen(nmg, "rb"); if (!q || fread(gop, 1, sizeof gop, q) != sizeof gop) return 5; fclose(q); }
	static uint8_t lo[0x3000], hi[0x2000], lo2[0x3000], hi2[0x2000];
	CreateThread(0, 0, dog, 0, 0, 0);
	int mine = 0; for (int k = 0; k < FN_N; k++) mine += only_fn ? fn[k].g == only_fn : k % wn == wi;
	long Tr = 0, Tb = 0, Tw = 0, Tl = 0, Tu = 0, To = 0; int done = 0;
	static uint8_t low[2000]; if (getenv("CMP_ONLYLOW")) { FILE *q = fopen(getenv("CMP_ONLYLOW"), "rb"); if (q) { fread(low, 1, sizeof low, q); fclose(q); } mine = 0; for (int k = 0; k < FN_N; k++) mine += low[k] && k % wn == wi; }
	double t0 = GetTickCount() / 1000.0;
	for (int k = 0; k < FN_N; k++) {
		if (only_fn ? fn[k].g != only_fn : k % wn != wi) continue;
		int sk = 0; if (getenv("CMP_ONLYLOW") && !low[k]) continue; for (int i = 0; i < skn; i++) sk |= skip[i] == fn[k].g; if (sk) { done++; continue; }
		static char nm[20]; snprintf(nm, sizeof nm, "%02X:%04X", (unsigned)(fn[k].g >> 14 & 0xFF), (unsigned)((fn[k].g & 0x3FFF) | 0x8000)); curname = nm; curk = k;
		static snap good[256]; int gn = 0, gi = 0;
		int ns = have[k] < 64 ? have[k] : 64; long run = 0, bad = 0, wild = 0, lng = 0, un = 0, oob = 0; uint64_t mx = 0; char first[700] = "";
		if (getenv("CMP_NOFAKE") && !ns) { done++; continue; }
		double lim = GetTickCount() / 1000.0 + (sec - (GetTickCount() / 1000.0 - t0)) / (mine - done); done++;
		int syn = getenv("CMP_NOFAKE") ? 0 : ns < 6 ? 300 : 60;
		for (int i = 0; (i < ns + syn || gi < gn) && bad < 4; i++) {
			static snap s, m; int fake = i >= ns;
			if (GetTickCount() / 1000.0 > lim && run > 60) break;
			if (i >= ns + syn) { s = good[gi++]; fake = 1; nullarg = 1; }     /* 새 갈래를 지난 입력에서 다시 */
			else if (fake) {                       /* 표본이 없거나 모자라면: 아무 상태에 아무 인자 */
				if (!an) break;
				if (ns && rnd() % 2) s = *S[k][rnd() % (uint32_t)ns]; else s = any[rnd() % (uint32_t)an];
				s.sp = 0x3F00; s.t = 0xFFFFFFFFu; nullarg = 0;
				uint16_t slot = 0; for (int q = 0x3740; q < 0x3D70; q++) s.lo[q - 0x1000] = (uint8_t)(rnd() % 3 ? s.lo[rnd() % 0x2D00] : rnd() % 4); for (int q = 0x3740; q < 0x3D6E; q += 1 + (int)(rnd() % 4)) if (rnd() % 2) { uint16_t v = val((uint16_t)(rnd() % 1000), 2); s.lo[q - 0x1000] = (uint8_t)(v >> 8); s.lo[q - 0xFFF] = (uint8_t)v; }
				for (int q = 0x3F03; q < 0x3FF0; q++) s.lo[q - 0x1000] = (uint8_t)(rnd() % 3 ? s.lo[rnd() % 0x2D00] : rnd() % 4);
				for (int q = 0x3F40; q < 0x3FF0; q += 2) { uint16_t v = val((uint16_t)(rnd() % 1000), 2); if (rnd() % 2) { s.lo[q - 0x1000] = (uint8_t)(v >> 8); s.lo[q - 0xFFF] = (uint8_t)v; } }
#define PTR() (rnd() % 24 == 0 ? (uint16_t)(nullarg = 1, 0) : pn && rnd() % 4 == 0 ? pool[rnd() % (uint32_t)pn] : rnd() % 4 == 0 ? (uint16_t)(0xA000 + rnd() % 0xB00) : (uint16_t)(0x3740 + slot++ % 8 * 198 + rnd() % 6))
				static const uint16_t sp_[] = { 0x1B2F, 0x2A44, 0x2CB7 }; for (int q = 0; q < 3; q++) { uint16_t z = (uint16_t)(0x3740 + rnd() % 8 * 198); s.lo[sp_[q] - 0x1000] = (uint8_t)(z >> 8); s.lo[sp_[q] - 0xFFF] = (uint8_t)z; }   /* RAM 에 담아 두는 주소 */
				uint16_t v = val(3, rnd() % 2 ? 1 : 2);
				for (const char *p = fn[k].spec; *p; p++) {
					if (*p == 'P') v = PTR();
					if (*p == 'X' || *p == 'L') s.x = val(9, 2);
					if (*p == 's' || *p == 'p') { int off = atoi(p + 1), w = atoi(strchr(p, '.') + 1) / 8; uint8_t *at = s.lo + 0x3F00 + fn[k].ret + off - 0x1000; for (int q = 0; q < w; q += 2) { uint16_t z = *p == 'p' ? PTR() : val(3, w == 1 ? 1 : 2); if (w == 1) at[0] = (uint8_t)z; else { at[q] = (uint8_t)(z >> 8); at[q + 1] = (uint8_t)z; } } p = strchr(p, ','); }
				}
				/* 구조체 안에 주소를 담아 넘기는 함수: 그 자리에 바른 주소를 */
				static const struct { uint32_t g; uint8_t at[2]; } inp[] = { { 0x7D593D, { 1 } }, { 0x79BE04, { 7, 9 } }, { 0x79AD16, { 7, 9 } }, { 0x79A8D5, { 7 } }, { 0x79AEC2, { 7, 9 } }, { 0x79AF5C, { 7, 9 } } };
				for (unsigned q = 0; q < sizeof inp / sizeof inp[0]; q++) if (inp[q].g == fn[k].g && v >= 0x3740 && v < 0x3D70) for (int y = 0; y < 2 && inp[q].at[y]; y++) { uint16_t z = (uint16_t)(0x3740 + rnd() % 8 * 198); s.lo[v + inp[q].at[y] - 0x1000] = (uint8_t)(z >> 8); s.lo[v + inp[q].at[y] - 0xFFF] = (uint8_t)z; }
				if (fn[k].spec[0] == 'A') v = (uint16_t)(v << 8);
				s.a = (uint8_t)(v >> 8); s.b = (uint8_t)v;
			} else s = *S[k][i];
			static uint16_t w0[4096]; int wn0 = 0;
			for (int j = 0; j <= (i >= ns + syn ? mut * 12 : mut) && bad < 4; j++) {
				emu_regs o; uint64_t cy;
				m = s; how = j % 2 == 0;
				snprintf(curinfo, sizeof curinfo, "표본 %d 바꿈 %d", i, j);
				int trn = 1;
				if (j) {
					for (int q = 0; q < wn0; q++) if (rnd() % 4) *G_(&m, w0[q]) ^= (uint8_t)(1 + rnd() % 255);      /* 읽지 않고 쓰는 자리 */
					int c = 1 + (int)(rnd() % 4); 
					while (c--) {
						int q = (int)(rnd() % (uint32_t)(rn + 2));
						if (q >= rn) {
							char h = fn[k].spec[0];
							if (h == 'B') m.b = (uint8_t)val(m.b, 1); else if (h == 'D' || h == 'L' || h == 'A') { uint16_t z = val((uint16_t)(m.a << 8 | m.b), 2); m.a = (uint8_t)(z >> 8); m.b = (uint8_t)z; if (h == 'L') m.x = val(m.x, 2); }
							continue;
						}
						uint16_t l = (uint16_t)raddr[q]; int w = q + 1 < rn && raddr[q + 1] == (uint32_t)l + 1 ? 1 + (int)(rnd() % 4 != 0) : 1;
						if (l >= m.sp + fn[k].ret && l < 0x4000) { int skipit = 0; for (const char *p = fn[k].spec; *p; p++) if (*p == 's' || *p == 'p') { int off = atoi(p + 1); if (*p == 'p' && l >= m.sp + fn[k].ret + off && l < m.sp + fn[k].ret + off + 2) skipit = 1; p = strchr(p, ','); } if (skipit) continue; }
						else if (l >= 0x4000 && l < 0xA000) continue;
						uint8_t *b = G_(&m, l); uint16_t z = val(w == 1 ? b[0] : (uint16_t)(b[0] << 8 | b[1]), w);
						if (w == 2 && rn > 1 && rnd() % 5 == 0) {      /* 함께 읽은 다른 값 (± 이 함수의 상수) 의 바로 둘레 */
							uint16_t y = (uint16_t)raddr[rnd() % (uint32_t)rn];
							if (y != 0x3FFF && y != 0xBFFF && (y < 0x3FFF || y >= 0xA000)) { z = (uint16_t)((G_(&m, y)[0] << 8 | G_(&m, (uint16_t)(y + 1))[0]) + rnd() % 3 - 1); if (dict_[curk].n && rnd() % 2) { uint16_t c1 = dict_[curk].v[rnd() % (uint32_t)dict_[curk].n]; z = (uint16_t)(rnd() % 2 ? z + c1 : z - c1); } }
						}
						if (w == 1) b[0] = (uint8_t)z; else { b[0] = (uint8_t)(z >> 8); b[1] = (uint8_t)z; }
					}
				}
				if ((fn[k].g == 0x7CAD6C || fn[k].g == 0x7CB28B) && rnd() % 4) for (int bl = 0; bl < 2; bl++) {      /* 그럴듯한 벽 점 45개: 셋 넘게 이어진 물체가 있어야 가는 갈래(AF0E AF18 AF23) */
					uint8_t *q = G_(&m, bl ? 0xA448 : 0xA797); int here = (int16_t)(q[821] << 8 | q[822]), stp = 20 + (int)(rnd() % 120), wd = (int)(rnd() % 500);
					for (int z = 0; z < 45; z++) { uint8_t *r = q + z * 17; int x = here - (44 - z) * stp, y = (int)(rnd() % 120) - 60, w = wd + (int)(rnd() % 6); if (rnd() % 8 == 0) w = 0x8000 + (int)(rnd() % 0x7000); r[0] = (uint8_t)(x >> 8); r[1] = (uint8_t)x; r[2] = (uint8_t)(y >> 8); r[3] = (uint8_t)y; r[10] = 0; r[11] = 0x80; r[12] = (uint8_t)(w >> 8); r[13] = (uint8_t)w; q[765 + z] = (uint8_t)z; }
					q[810] = 0; q[811] = 0; q[813] = 45;
				}
#ifdef FLAT
				if ((fn[k].g == 0x786F1D || fn[k].g == 0x787678 || fn[k].g == 0x7CB28B || fn[k].g == 0x7E4646) && j && rnd() % 2) {      /* 딱 같은 경계: 견주는 두 값이 계산 결과라 우연히 맞지 않는다. C 로 한쪽을 구해 다른 쪽을 맞춘다 */
					uint16_t d = (uint16_t)(m.a << 8 | m.b), sa = (uint16_t)(m.sp + fn[k].ret); int t1 = (int)(rnd() % 3) - 1;
					#define PKW(l_, v_) do { uint16_t vv = (uint16_t)(v_); G_(&m, (uint16_t)(l_))[0] = (uint8_t)(vv >> 8); G_(&m, (uint16_t)((l_) + 1))[0] = (uint8_t)vv; } while (0)
					#define PKB(l_, v_) G_(&m, (uint16_t)(l_))[0] = (uint8_t)(v_)
					if (fn[k].g == 0x787678) { if (d < 3000) d = (uint16_t)(3000 + rnd() % 60000), m.a = (uint8_t)(d >> 8), m.b = (uint8_t)d; PKB(0xA395, 0); PKW(0xA3EC, d - 1000 + t1); PKW(0xA380, d - 1500); PKW(0xA37C, d - 1 - rnd() % 900); }
					else if (fn[k].g == 0x7E4646) {      /* 배운 값이 -50 에서 바로 넘는 때 */
						int bv = rnd() % 2 ? -50 : 50, lv = bv * 2048 + t1; PKB(0x350C, 0); PKW(0x350D, lv >> 16); PKW(0x350F, lv); PKW(0x1328, 100 + rnd() % 500); PKW(0x1322, 0); PKW(0x3511, bv); PKW(0x3513, 0); PKW(0x3515, 0); PKW(sa, bv); PKW(sa + 2, 0); edge_n++;
					}
					else {
						uint8_t f_[8]; c_load(&m); trapped = 0;
						if (!__builtin_setjmp(jb)) { in_c = 1;
							if (fn[k].g == 0x786F1D) { e1_aab9(f_, km(d), 1); in_c = 0; uint16_t v = b16(f_); uint8_t q_ = (uint8_t)(1 + rnd() % 2); PKB(sa + 2, q_); PKW(q_ == 1 ? 0xA390 : 0xA380, v + 3000 + t1); PKW(q_ == 1 ? 0xA38E : 0xA37E, v - 1); PKW(q_ == 1 ? 0xA38C : 0xA37C, v - 1); PKW(q_ == 1 ? 0xA38A : 0xA37A, v - 1 - rnd() % 3); edge_n++; PKW(0xA3EE, 0); PKW(0xA3EC, 0); }
							else {
								uint8_t aa = G_(&m, sa)[0], *pp = km(d); int i1 = (uint8_t)f2_bacb(pp + 1, aa), i2 = (int16_t)f2_bb64(pp + 1, aa);
								if (i2 >= 0) {
									uint8_t *q2 = pp + 1 + i1 * 35, *q3 = pp + 1 + (uint8_t)i2 * 35; q2[24] = 2; q3[24] = 1; pp[0] = (uint8_t)(1 + rnd() % 2); q2[6] = 1; b16s(q2, 0);
									uint16_t l1 = (uint16_t)(d + 1 + i1 * 35), l2 = (uint16_t)(d + 1 + (uint8_t)i2 * 35), a1, a2; b16s(f_, 0); b16s(f_ + 2, 0);
									PKB(l1 + 24, 2); PKB(l2 + 24, 1); PKB(d, pp[0]); PKB(l1 + 6, 1); PKW(l1, 0);
									f2_a699(pp, aa, 6, f_, f_ + 2); a1 = b16(f_); a2 = b16(f_ + 2);
									if ((int8_t)e2_b840(f_ + 4, a1, a2, 2, pp[0], 0) >= 0) { PKW(l1 + 2, b16(f_ + 4) + (pp[0] == 1 ? -200 : 200) + t1); edge_n++; }
								}
								in_c = 0;
							}
						} in_c = 0; trapped = 0;
					}
				}
#endif
				capon = 1;
				static uint32_t keepr[4096]; int kn = rn; if (j) memcpy(keepr, raddr, sizeof(uint32_t) * (size_t)rn);
				int st = orig(k, &m, &o, lo, hi, trn, &cy);
				capon = 0;
				if (!j) { wn0 = wn; memcpy(w0, waddr, sizeof w0); }
				if (j) { memcpy(raddr, keepr, sizeof(uint32_t) * (size_t)kn); rn = kn; }
				if (st == 1) { lng++; if (!j) break; continue; }
				if (st == 2) { wild++; if (!j) break; continue; }
				if (!fake && !j && cy > mx) mx = cy;
				run++; if (cov_ok() && gn < (getenv("CMP_NOFAKE") ? 0 : 256)) { good[gn] = m; good[gn].t = 0xFFFFFFFFu; gn++; } kind[fake ? 3 : !j ? 0 : how ? 2 : 1]++;
				exact = !fake && !j && s.t != 0xFFFFFFFFu;
				int cr = cmp1(k, &m, &o, lo, hi); if (cr < 0) { oob++; continue; }
				if (cr) {
					if (getenv("CMP_PATH") && bad == 0 && un == 0) { static uint32_t pp[4000]; memcpy(pp, pth, sizeof pp); int lp = 0; for (int q = 0; q < ptn && lp < 400; q++) { uint32_t o_ = pp[q] >= 0x7C0000 ? pp[q] - 0x7C0000 + 0x20000 : pp[q] - 0x780000; if (pp[q] >= 0x780000 && (cond[o_] & 0x3F)) { printf("%06X%c ", (unsigned)pp[q], q + 1 < ptn && pp[q + 1] == pp[q] + (cond[o_] & 0x3F) ? '-' : '+'); lp++; } } printf("\n인자"); for (int q = 0; q < 24; q++) printf(" %02X", m.lo[m.sp + fn[k].ret - 0x1000 + q]); printf("\n"); }
					char keep[600]; strcpy(keep, msg);
					/* 스택 찌꺼기에 따라 원본의 결과가 달라지나 */
					snap g = m; emu_regs o2; for (int q = 0x3D7C; q < m.sp; q++) g.lo[q - 0x1000] ^= 0x5A;
					int st2 = orig(k, &g, &o2, lo2, hi2, 0, &cy); int dif = st2 != 0 || (fn[k].rw && (o.b != o2.b || (fn[k].rw > 8 && o.a != o2.a) || (fn[k].rw > 16 && o.x != o2.x)));
					for (int a = 0; a < 0x2000; a++) dif |= hi[a] != hi2[a];
					for (int a = 0; a < 0x3000; a++) if (a < 0x2D7C || a >= m.sp - 0x1000 + fn[k].ret) dif |= lo[a] != lo2[a];
					if (dif) { un++; if (verb) printf("  찌꺼기 %s %d.%d%s\n", nm, i, j, keep); continue; }
					bad++; if (!first[0]) snprintf(first, sizeof first, "%s%d.%d%s", fake ? "가짜 " : "", i, j, keep);
					if (verb && m.a >= 0x10 && m.a < 0x3D) { printf("   인자 구조체"); for (int q = 0; q < 16; q++) printf(" %02X", *G_(&m, (uint16_t)((m.a << 8 | m.b) + q))); printf("\n"); }
					if (verb) { printf("  다름 %s %d.%d D %02X%02X X %04X SP %04X%s\n", nm, i, j, m.a, m.b, m.x, m.sp, keep); }
				}
			}
		}
		Tr += run; Tb += bad; Tw += wild; Tl += lng; Tu += un; To += oob;
		if (bad) printf("X %s 표본 %d 견줌 %ld 다름 %ld 엉뚱 %ld 김 %ld 찌꺼기 %ld 배열밖 %ld |%s\n", nm, ns, run, bad, wild, lng, un, oob, first);
		else printf("O %s 표본 %d 견줌 %ld 엉뚱 %ld 김 %ld 찌꺼기 %ld 배열밖 %ld 최대 %llu\n", nm, ns, run, wild, lng, un, oob, (unsigned long long)mx);
	}
	FILE *cf = fopen(argv[5], "wb"); fwrite(cov, 1, sizeof cov, cf); fclose(cf); fclose(newf);
	if (edge_n) printf("딱 맞춘 경계 %ld\n", edge_n);
	printf("= 견줌 %ld 다름 %ld 엉뚱 %ld 김 %ld 찌꺼기 %ld 배열밖 %ld 모은입력 %ld 흔든것 %ld 경계값 %ld 가짜 %ld\n", Tr, Tb, Tw, Tl, Tu, To, kind[0], kind[1], kind[2], kind[3]);
	return 0;
}
