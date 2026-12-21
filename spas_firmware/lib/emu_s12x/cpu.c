/* CPU12X 명령어 실행.
 *
 * 기준: NXP S12XCPU 참조 매뉴얼의 명령어 표, Ghidra HCS12X SLEIGH(HCS_HC12.sinc)의 인코딩.
 * - G 접두(0x18) 로드·스토어는 GPAGE:주소16 으로 접근한다.
 * - PC 상대 인덱스의 기준은 다음 명령의 주소다(Ghidra 와 같다). MOVB/MOVW 는 그 피연산자 바이트 직후다.
 * - ADEx, SBEx, CPEx 는 다정밀 연산용으로 Z = (결과==0) && 이전 Z 다(legacy cpu.py 의 CPEX/CPEY 와 같다).
 * - 인터럽트 스택 프레임은 S12X 형식 10바이트: SP→CCRH, CCRL, B, A, XH, XL, YH, YL, RTNH, RTNL.
 */
#include <string.h>

#include "emu_int.h"

/* ---------------------------------------------------------------- 메모리 */

static inline uint32_t gaddr(emu_t *e, uint16_t a) { return ((uint32_t)(e->regs[R_GPAGE] & 0x7F) << 16) | a; }
static inline uint8_t rd8(emu_t *e, uint32_t g) { return mem_read8(e, g); }
static inline void wr8(emu_t *e, uint32_t g, uint8_t v) { mem_write8(e, g, v); }
static inline uint16_t rd16(emu_t *e, uint32_t g) { uint16_t h = rd8(e, g); return (uint16_t)(h << 8 | rd8(e, g + 1)); }
static inline void wr16(emu_t *e, uint32_t g, uint16_t v) { wr8(e, g, (uint8_t)(v >> 8)); wr8(e, g + 1, (uint8_t)v); }
static inline uint8_t lrd8(emu_t *e, uint16_t a) { return rd8(e, mem_l2g(e, a)); }
static inline void lwr8(emu_t *e, uint16_t a, uint8_t v) { wr8(e, mem_l2g(e, a), v); }
static inline uint16_t lrd16(emu_t *e, uint16_t a) { uint16_t h = lrd8(e, a); return (uint16_t)(h << 8 | lrd8(e, (uint16_t)(a + 1))); }
static inline void lwr16(emu_t *e, uint16_t a, uint16_t v) { lwr8(e, a, (uint8_t)(v >> 8)); lwr8(e, (uint16_t)(a + 1), (uint8_t)v); }

static inline uint8_t fetch8(emu_t *e) { e->fetching = true; uint8_t v = lrd8(e, e->pc); e->fetching = false; e->pc++; return v; }
static inline uint16_t fetch16(emu_t *e) { uint16_t h = fetch8(e); return (uint16_t)(h << 8 | fetch8(e)); }

void cpu_push8(emu_t *e, uint8_t v) { e->sp--; lwr8(e, e->sp, v); }
void cpu_push16(emu_t *e, uint16_t v) { e->sp -= 2; lwr16(e, e->sp, v); }
static uint8_t pull8(emu_t *e) { uint8_t v = lrd8(e, e->sp); e->sp++; return v; }
static uint16_t pull16(emu_t *e) { uint16_t v = lrd16(e, e->sp); e->sp += 2; return v; }

/* ---------------------------------------------------------------- 레지스터와 플래그 */

#define D(e) ((uint16_t)((e)->a << 8 | (e)->b))
static inline void setD(emu_t *e, uint16_t v) { e->a = (uint8_t)(v >> 8); e->b = (uint8_t)v; }

static inline void flag(emu_t *e, uint16_t f, int on) { if (on) e->ccr |= f; else e->ccr &= (uint16_t)~f; }
static inline int fl(emu_t *e, uint16_t f) { return (e->ccr & f) != 0; }
static inline void nz8(emu_t *e, uint8_t r) { flag(e, F_N, r & 0x80); flag(e, F_Z, r == 0); }
static inline void nz16(emu_t *e, uint16_t r) { flag(e, F_N, r & 0x8000); flag(e, F_Z, r == 0); }
static inline void nz8v0(emu_t *e, uint8_t r) { nz8(e, r); flag(e, F_V, 0); }
static inline void nz16v0(emu_t *e, uint16_t r) { nz16(e, r); flag(e, F_V, 0); }

/* CCR 하위 바이트 쓰기: X 는 소프트웨어로 세울 수 없다 */
static void set_ccrl(emu_t *e, uint8_t v)
{
	uint8_t x = (uint8_t)(e->ccr & F_X);
	e->ccr = (uint16_t)((e->ccr & 0xFF00) | (v & ~F_X) | (v & x));
}
static void set_ccrw(emu_t *e, uint16_t v)
{
	uint8_t x = (uint8_t)(e->ccr & F_X);
	e->ccr = (uint16_t)((v & 0x07FF & ~F_X) | (v & x));
}

static uint8_t add8(emu_t *e, uint8_t a, uint8_t m, int c)
{
	unsigned r = (unsigned)a + m + c;
	uint8_t res = (uint8_t)r;
	flag(e, F_H, ((a & 0xF) + (m & 0xF) + c) & 0x10);
	nz8(e, res);
	flag(e, F_V, (~(a ^ m) & (a ^ res)) & 0x80);
	flag(e, F_C, r & 0x100);
	return res;
}
static uint8_t sub8(emu_t *e, uint8_t a, uint8_t m, int c)
{
	uint8_t res = (uint8_t)(a - m - c);
	nz8(e, res);
	flag(e, F_V, ((a ^ m) & (a ^ res)) & 0x80);
	flag(e, F_C, (unsigned)a < (unsigned)m + (unsigned)c);
	return res;
}
/* mz: 다정밀(Z 누적) */
static uint16_t add16(emu_t *e, uint16_t a, uint16_t m, int c, int mz)
{
	uint32_t r = (uint32_t)a + m + c;
	uint16_t res = (uint16_t)r;
	int z = res == 0 && (!mz || fl(e, F_Z));
	nz16(e, res);
	flag(e, F_Z, z);
	flag(e, F_V, (~(a ^ m) & (a ^ res)) & 0x8000);
	flag(e, F_C, r & 0x10000);
	return res;
}
static uint16_t sub16(emu_t *e, uint16_t a, uint16_t m, int c, int mz)
{
	uint16_t res = (uint16_t)(a - m - c);
	int z = res == 0 && (!mz || fl(e, F_Z));
	nz16(e, res);
	flag(e, F_Z, z);
	flag(e, F_V, ((a ^ m) & (a ^ res)) & 0x8000);
	flag(e, F_C, (uint32_t)a < (uint32_t)m + (uint32_t)c);
	return res;
}

/* 한 피연산자 연산(NEG COM INC DEC LSR ROL ROR ASR ASL CLR TST), 8비트 */
enum { U_NEG, U_COM, U_INC, U_DEC, U_LSR, U_ROL, U_ROR, U_ASR, U_ASL, U_CLR, U_TST };
static uint8_t unary8(emu_t *e, int op, uint8_t m)
{
	uint8_t r;
	int c;
	switch (op) {
	case U_NEG: r = (uint8_t)(0 - m); nz8(e, r); flag(e, F_V, r == 0x80); flag(e, F_C, r != 0); return r;
	case U_COM: r = (uint8_t)~m; nz8v0(e, r); flag(e, F_C, 1); return r;
	case U_INC: r = (uint8_t)(m + 1); nz8(e, r); flag(e, F_V, m == 0x7F); return r;
	case U_DEC: r = (uint8_t)(m - 1); nz8(e, r); flag(e, F_V, m == 0x80); return r;
	case U_LSR: c = m & 1; r = m >> 1; break;
	case U_ROL: c = m >> 7; r = (uint8_t)(m << 1 | fl(e, F_C)); break;
	case U_ROR: c = m & 1; r = (uint8_t)(m >> 1 | fl(e, F_C) << 7); break;
	case U_ASR: c = m & 1; r = (uint8_t)((m >> 1) | (m & 0x80)); break;
	case U_ASL: c = m >> 7; r = (uint8_t)(m << 1); break;
	case U_CLR: e->ccr &= (uint16_t)~(F_N | F_V | F_C); e->ccr |= F_Z; return 0;
	default: nz8v0(e, m); flag(e, F_C, 0); return m; /* TST */
	}
	nz8(e, r);
	flag(e, F_C, c);
	flag(e, F_V, fl(e, F_N) ^ c);
	return r;
}
static uint16_t unary16(emu_t *e, int op, uint16_t m)
{
	uint16_t r;
	int c;
	switch (op) {
	case U_NEG: r = (uint16_t)(0 - m); nz16(e, r); flag(e, F_V, r == 0x8000); flag(e, F_C, r != 0); return r;
	case U_COM: r = (uint16_t)~m; nz16v0(e, r); flag(e, F_C, 1); return r;
	case U_INC: r = (uint16_t)(m + 1); nz16(e, r); flag(e, F_V, m == 0x7FFF); return r;
	case U_DEC: r = (uint16_t)(m - 1); nz16(e, r); flag(e, F_V, m == 0x8000); return r;
	case U_LSR: c = m & 1; r = m >> 1; break;
	case U_ROL: c = m >> 15; r = (uint16_t)(m << 1 | fl(e, F_C)); break;
	case U_ROR: c = m & 1; r = (uint16_t)(m >> 1 | fl(e, F_C) << 15); break;
	case U_ASR: c = m & 1; r = (uint16_t)((m >> 1) | (m & 0x8000)); break;
	case U_ASL: c = m >> 15; r = (uint16_t)(m << 1); break;
	case U_CLR: e->ccr &= (uint16_t)~(F_N | F_V | F_C); e->ccr |= F_Z; return 0;
	default: nz16v0(e, m); flag(e, F_C, 0); return m;
	}
	nz16(e, r);
	flag(e, F_C, c);
	flag(e, F_V, fl(e, F_N) ^ c);
	return r;
}
/* 0x40–0x48 순서 → U_* */
static const int unary_of[9] = { U_NEG, U_COM, U_INC, U_DEC, U_LSR, U_ROL, U_ROR, U_ASR, U_ASL };

/* ---------------------------------------------------------------- 주소 지정 */

static uint16_t *ixreg(emu_t *e, int r) { return r == 0 ? &e->x : r == 1 ? &e->y : &e->sp; }

/* 인덱스 후속 바이트를 해석해 로컬 유효 주소를 돌려준다.
 * extra: 인덱스 필드 뒤에 남은 피연산자 바이트 수(PC 상대 기준 계산용).
 * 간접 모드([n16,r], [D,r])면 *ind=1 이고 포인터 주소를 돌려준다(역참조는 호출한 쪽). */
static uint16_t idx_raw(emu_t *e, int extra, int *ind)
{
	uint8_t xb = fetch8(e);
	*ind = 0;
	if (!(xb & 0x20)) { /* rr0nnnnn: 5비트 오프셋 */
		int r = xb >> 6;
		int off = (xb & 0x1F) - ((xb & 0x10) ? 32 : 0);
		uint16_t base = r == 3 ? (uint16_t)(e->pc + extra) : *ixreg(e, r);
		return (uint16_t)(base + off);
	}
	if ((xb & 0xE0) != 0xE0) { /* rr1pnnnn: 자동 증감 */
		uint16_t *rp = ixreg(e, xb >> 6);
		int n = xb & 0x0F;
		int delta = (n & 0x08) ? n - 16 : n + 1;
		if (xb & 0x10) { uint16_t ea = *rp; *rp = (uint16_t)(*rp + delta); return ea; }
		*rp = (uint16_t)(*rp + delta);
		return *rp;
	}
	int r = (xb >> 3) & 3;
	uint16_t base, off;
	switch (xb & 7) {
	case 0: case 1: /* 9비트 */
		off = fetch8(e);
		if (xb & 1) off = (uint16_t)(off - 256);
		break;
	case 2: case 3: /* 16비트, [16비트] */
		off = fetch16(e);
		if (xb & 1) *ind = 1;
		break;
	case 4: off = e->a; break;
	case 5: off = e->b; break;
	case 6: off = D(e); break;
	default: off = D(e); *ind = 1; break; /* [D,r] */
	}
	base = r == 3 ? (uint16_t)(e->pc + extra) : *ixreg(e, r);
	return (uint16_t)(base + off);
}
static uint16_t idx_local(emu_t *e, int extra)
{
	int ind;
	uint16_t a = idx_raw(e, extra, &ind);
	return ind ? lrd16(e, a) : a;
}

/* 메모리 피연산자의 글로벌 주소. mode: 1 dir, 2 idx, 3 ext */
static uint32_t ea(emu_t *e, int mode, int g, int extra)
{
	uint16_t a;
	if (mode == 1) a = (uint16_t)(e->regs[R_DIRECT] << 8 | fetch8(e));
	else if (mode == 3) a = fetch16(e);
	else a = idx_local(e, extra);
	return g ? gaddr(e, a) : mem_l2g(e, a);
}

static void branch(emu_t *e, int take, int16_t off, int cond)
{
	if (cond) { e->cond_seen = true; e->cond_taken = take != 0; }
	if (take) e->pc = (uint16_t)(e->pc + off);
}
static int cond(emu_t *e, int c)
{
	int n = fl(e, F_N), z = fl(e, F_Z), v = fl(e, F_V), cy = fl(e, F_C);
	switch (c & 15) {
	case 0x0: return 1;
	case 0x1: return 0;
	case 0x2: return !(cy | z);
	case 0x3: return cy | z;
	case 0x4: return !cy;
	case 0x5: return cy;
	case 0x6: return !z;
	case 0x7: return z;
	case 0x8: return !v;
	case 0x9: return v;
	case 0xA: return !n;
	case 0xB: return n;
	case 0xC: return !(n ^ v);
	case 0xD: return n ^ v;
	case 0xE: return !(z | (n ^ v));
	default: return z | (n ^ v);
	}
}

/* ---------------------------------------------------------------- 예외 */

static void stack_frame(emu_t *e, uint16_t ret)
{
	cpu_push16(e, ret);
	cpu_push16(e, e->y);
	cpu_push16(e, e->x);
	cpu_push8(e, e->a);
	cpu_push8(e, e->b);
	cpu_push16(e, e->ccr);
}
static void soft_vector(emu_t *e, uint8_t off)
{
	stack_frame(e, e->pc);
	e->ccr |= F_I;
	e->pc = lrd16(e, (uint16_t)(e->regs[R_IVBR] << 8 | off));
}

void int_enter(emu_t *e, uint8_t vec, uint8_t prio)
{
	if (e->state == EMU_RUNNING) stack_frame(e, e->pc); /* WAI/STOP 는 이미 쌓았다 */
	e->state = EMU_RUNNING;
	if (vec == 0xF4) { e->ccr |= F_X | F_I; e->us.xirq_pulse = false; } /* XIRQ: PWM 펄스는 한 번 들어가면 내린다 */
	else e->ccr |= F_I;
	e->ccr = (uint16_t)((e->ccr & 0xF8FF) | (prio & 7) << 8);
	e->pc = lrd16(e, (uint16_t)(e->regs[R_IVBR] << 8 | vec));
}

static void undefined(emu_t *e, int page2, uint8_t op)
{
	emu_halt(e, "undefined opcode %s%02X at %06X", page2 ? "18 " : "", op, e->gpc);
}

/* ---------------------------------------------------------------- TFR / EXG */

static int rsize(int r) { return r < 3 ? 8 : 16; }
static uint16_t rget(emu_t *e, int r)
{
	switch (r) {
	case 0: return e->a;
	case 1: return e->b;
	case 2: return (uint8_t)e->ccr;
	case 3: return e->tmp3;
	case 4: return D(e);
	case 5: return e->x;
	case 6: return e->y;
	default: return e->sp;
	}
}
static void rset(emu_t *e, int r, uint16_t v)
{
	switch (r) {
	case 0: e->a = (uint8_t)v; break;
	case 1: e->b = (uint8_t)v; break;
	case 2: set_ccrl(e, (uint8_t)v); break;
	case 3: e->tmp2 = v; break;
	case 4: setD(e, v); break;
	case 5: e->x = v; break;
	case 6: e->y = v; break;
	default: e->sp = v; break;
	}
}
static void tfr_exg(emu_t *e, uint8_t pb)
{
	int s = (pb >> 4) & 7, d = pb & 7;
	if (pb & 0x08) {
		/* S12X 확장: 펌웨어가 쓰는 것은 SEX D,X / SEX D,Y (0x4D, 0x4E) */
		if (!(pb & 0x80) && s == 4 && (d == 5 || d == 6)) { rset(e, d, (D(e) & 0x8000) ? 0xFFFF : 0); return; }
		emu_halt(e, "unimplemented TFR/EXG postbyte %02X at %06X", pb, e->gpc);
		return;
	}
	if (!(pb & 0x80)) { /* TFR */
		uint16_t v = rget(e, s);
		if (rsize(s) == 8 && rsize(d) == 16) v = (uint16_t)(int16_t)(int8_t)v; /* 부호 확장(SEX) */
		rset(e, d, v);
		return;
	}
	/* EXG */
	if (pb == 0x84) { setD(e, e->a); return; } /* EXG A,D: D = 00:A */
	if (pb == 0x94) { setD(e, e->b); return; } /* EXG B,D: D = 00:B */
	uint16_t vs = rget(e, s), vd = rget(e, d);
	if (rsize(s) == 8 && rsize(d) == 16) { rset(e, d, vs); rset(e, s, (uint8_t)vd); return; }
	if (rsize(s) == 16 && rsize(d) == 8) { rset(e, s, vd); rset(e, d, (uint8_t)vs); return; }
	rset(e, s, vd);
	rset(e, d, vs);
}

/* ---------------------------------------------------------------- 나눗셈·곱셈 */

static void op_idiv(emu_t *e, int sign)
{
	uint16_t d = D(e), x = e->x;
	flag(e, F_V, 0);
	if (x == 0) { flag(e, F_C, 1); e->x = 0xFFFF; flag(e, F_Z, 0); return; } /* 몫 FFFF, 나머지 정의되지 않음 */
	flag(e, F_C, 0);
	if (!sign) {
		e->x = d / x;
		setD(e, d % x);
		flag(e, F_Z, e->x == 0);
		return;
	}
	int32_t n = (int16_t)d, q, r;
	int32_t m = (int16_t)x;
	if (n == -32768 && m == -1) { flag(e, F_V, 1); q = -32768; r = 0; }
	else { q = n / m; r = n % m; }
	e->x = (uint16_t)q;
	setD(e, (uint16_t)r);
	nz16(e, e->x);
}
static void op_fdiv(emu_t *e)
{
	uint16_t d = D(e), x = e->x;
	flag(e, F_V, x <= d);
	if (x == 0) { flag(e, F_C, 1); e->x = 0xFFFF; flag(e, F_Z, 0); return; }
	flag(e, F_C, 0);
	uint32_t n = (uint32_t)d << 16;
	e->x = (uint16_t)(n / x);
	setD(e, (uint16_t)(n % x));
	flag(e, F_Z, e->x == 0);
}
static void op_ediv(emu_t *e, int sign)
{
	uint32_t n = (uint32_t)e->y << 16 | D(e);
	uint16_t x = e->x;
	if (x == 0) { flag(e, F_C, 1); return; }
	flag(e, F_C, 0);
	if (!sign) {
		uint32_t q = n / x, r = n % x;
		if (q > 0xFFFF) { flag(e, F_V, 1); return; }
		flag(e, F_V, 0);
		e->y = (uint16_t)q;
		setD(e, (uint16_t)r);
		nz16(e, e->y);
		return;
	}
	int64_t sn = (int32_t)n, sm = (int16_t)x;
	int64_t q = sn / sm, r = sn % sm;
	if (q > 32767 || q < -32768) { flag(e, F_V, 1); return; }
	flag(e, F_V, 0);
	e->y = (uint16_t)q;
	setD(e, (uint16_t)r);
	nz16(e, e->y);
}
static void op_emul(emu_t *e, int sign)
{
	uint32_t r;
	if (sign) r = (uint32_t)((int32_t)(int16_t)D(e) * (int32_t)(int16_t)e->y);
	else r = (uint32_t)D(e) * e->y;
	e->y = (uint16_t)(r >> 16);
	setD(e, (uint16_t)r);
	flag(e, F_N, r & 0x80000000u);
	flag(e, F_Z, r == 0);
	flag(e, F_C, r & 0x8000u);
}

static void op_daa(emu_t *e)
{
	uint8_t a = e->a, cf = 0;
	int c = fl(e, F_C), h = fl(e, F_H);
	uint8_t lo = a & 0x0F, hi = a >> 4;
	if (h || lo > 9) cf |= 0x06;
	if (c || hi > 9 || (hi >= 9 && lo > 9)) { cf |= 0x60; c = 1; }
	e->a = (uint8_t)(a + cf);
	nz8(e, e->a);
	flag(e, F_C, c);
}

/* ---------------------------------------------------------------- 산술 열(0x80–0xFF) */

/* 페이지 1 의 A/B 열. op 하위 니블과 모드로 실행한다. */
static void alu_ab(emu_t *e, uint8_t op)
{
	int mode = (op >> 4) & 3; /* 0 imm, 1 dir, 2 idx, 3 ext */
	int accb = op >= 0xC0;
	int lo = op & 0x0F;
	uint8_t *acc = accb ? &e->b : &e->a;

	/* 16비트 피연산자: x3 (SUBD/ADDD), xC–xF */
	if (lo == 3 || lo >= 0x0C) {
		uint16_t m;
		uint32_t g = 0;
		if (mode == 0) m = fetch16(e);
		else { g = ea(e, mode, 0, 0); m = rd16(e, g); }
		switch (lo) {
		case 3: setD(e, accb ? add16(e, D(e), m, 0, 0) : sub16(e, D(e), m, 0, 0)); return;
		case 0xC: if (accb) { setD(e, m); nz16v0(e, m); } else sub16(e, D(e), m, 0, 0); return;
		case 0xD: if (accb) { e->y = m; nz16v0(e, m); } else sub16(e, e->y, m, 0, 0); return;
		case 0xE: if (accb) { e->x = m; nz16v0(e, m); } else sub16(e, e->x, m, 0, 0); return;
		default:  if (accb) { e->sp = m; nz16v0(e, m); } else sub16(e, e->sp, m, 0, 0); return;
		}
	}
	if (lo == 7) {
		switch (op) {
		case 0x87: e->a = unary8(e, U_CLR, 0); return;
		case 0xC7: e->b = unary8(e, U_CLR, 0); return;
		case 0x97: unary8(e, U_TST, e->a); return;
		case 0xD7: unary8(e, U_TST, e->b); return;
		case 0xA7: return; /* NOP */
		case 0xB7: tfr_exg(e, fetch8(e)); return;
		case 0xE7: unary8(e, U_TST, rd8(e, ea(e, 2, 0, 0))); return;
		default: unary8(e, U_TST, rd8(e, ea(e, 3, 0, 0))); return; /* F7 */
		}
	}
	uint8_t m = mode == 0 ? fetch8(e) : rd8(e, ea(e, mode, 0, 0));
	switch (lo) {
	case 0x0: *acc = sub8(e, *acc, m, 0); break;
	case 0x1: sub8(e, *acc, m, 0); break;
	case 0x2: *acc = sub8(e, *acc, m, fl(e, F_C)); break;
	case 0x4: *acc &= m; nz8v0(e, *acc); break;
	case 0x5: nz8v0(e, (uint8_t)(*acc & m)); break;
	case 0x6: *acc = m; nz8v0(e, m); break;
	case 0x8: *acc ^= m; nz8v0(e, *acc); break;
	case 0x9: *acc = add8(e, *acc, m, fl(e, F_C)); break;
	case 0xA: *acc |= m; nz8v0(e, *acc); break;
	case 0xB: *acc = add8(e, *acc, m, 0); break;
	}
}

/* 0x18 페이지의 X/Y 열(S12X). G 로드는 호출 전에 걸러진다. */
static int alu_xy(emu_t *e, uint8_t op)
{
	int mode = (op >> 4) & 3;
	int isy = op >= 0xC0;
	int lo = op & 0x0F;
	uint16_t *r = isy ? &e->y : &e->x;

	if (lo == 7) {
		switch (op) {
		case 0x87: e->x = unary16(e, U_CLR, 0); return 1;
		case 0xC7: e->y = unary16(e, U_CLR, 0); return 1;
		case 0x97: unary16(e, U_TST, e->x); return 1;
		case 0xD7: unary16(e, U_TST, e->y); return 1;
		case 0xE7: unary16(e, U_TST, rd16(e, ea(e, 2, 0, 0))); return 1;
		case 0xF7: unary16(e, U_TST, rd16(e, ea(e, 3, 0, 0))); return 1;
		default: return 0;
		}
	}
	/* 정의된 하위 니블: 0 SUB, 2 SBE, 3 SBED/ADED, 4 AND, 5 BIT, 8 EOR, 9 ADE, A OR, B ADD, C–F(X 열만) CPED CPEY CPEX CPES */
	if (lo == 1 || lo == 6 || (isy && lo >= 0xC)) return 0;
	uint16_t m = mode == 0 ? fetch16(e) : rd16(e, ea(e, mode, 0, 0));
	switch (lo) {
	case 0x0: *r = sub16(e, *r, m, 0, 0); break;
	case 0x2: *r = sub16(e, *r, m, fl(e, F_C), 1); break;
	case 0x3: setD(e, isy ? add16(e, D(e), m, fl(e, F_C), 1) : sub16(e, D(e), m, fl(e, F_C), 1)); break;
	case 0x4: *r &= m; nz16v0(e, *r); break;
	case 0x5: nz16v0(e, (uint16_t)(*r & m)); break;
	case 0x8: *r ^= m; nz16v0(e, *r); break;
	case 0x9: *r = add16(e, *r, m, fl(e, F_C), 1); break;
	case 0xA: *r |= m; nz16v0(e, *r); break;
	case 0xB: *r = add16(e, *r, m, 0, 0); break;
	case 0xC: sub16(e, D(e), m, fl(e, F_C), 1); break;
	case 0xD: sub16(e, e->y, m, fl(e, F_C), 1); break;
	case 0xE: sub16(e, e->x, m, fl(e, F_C), 1); break;
	case 0xF: sub16(e, e->sp, m, fl(e, F_C), 1); break;
	}
	return 1;
}

/* 로드·스토어(G 포함). op 는 페이지 1 코드. 처리하면 1 */
static int ldst(emu_t *e, uint8_t op, int g)
{
	int lo = op & 0x0F;
	if (op >= 0x5A && op <= 0x7F && (op & 0x0F) >= 0x0A) { /* 스토어 5A–5F 6A–6F 7A–7F */
		int mode = op < 0x60 ? 1 : op < 0x70 ? 2 : 3;
		uint32_t a = ea(e, mode, g, 0);
		switch (lo) {
		case 0xA: wr8(e, a, e->a); nz8v0(e, e->a); break;
		case 0xB: wr8(e, a, e->b); nz8v0(e, e->b); break;
		case 0xC: wr16(e, a, D(e)); nz16v0(e, D(e)); break;
		case 0xD: wr16(e, a, e->y); nz16v0(e, e->y); break;
		case 0xE: wr16(e, a, e->x); nz16v0(e, e->x); break;
		default:  wr16(e, a, e->sp); nz16v0(e, e->sp); break;
		}
		return 1;
	}
	if (!g) return 0;
	int mode = (op >> 4) & 3;
	if (mode == 0) return 0;
	if (op == 0x96 || op == 0xA6 || op == 0xB6) { e->a = rd8(e, ea(e, mode, 1, 0)); nz8v0(e, e->a); return 1; }
	if (op == 0xD6 || op == 0xE6 || op == 0xF6) { e->b = rd8(e, ea(e, mode, 1, 0)); nz8v0(e, e->b); return 1; }
	if (op >= 0xD0 && (lo >= 0xC)) {
		uint16_t m = rd16(e, ea(e, mode, 1, 0));
		switch (lo) {
		case 0xC: setD(e, m); break;
		case 0xD: e->y = m; break;
		case 0xE: e->x = m; break;
		default:  e->sp = m; break;
		}
		nz16v0(e, m);
		return 1;
	}
	return 0;
}

/* ---------------------------------------------------------------- MOVB / MOVW */

static void movbw(emu_t *e, uint8_t op)
{
	int w = op < 0x06; /* 00–05 MOVW, 08–0D MOVB */
	int k = op & 7;    /* 0 imm→idx, 1 ext→idx, 2 idx→idx, 3 imm→ext, 4 ext→ext, 5 idx→ext.
	                    * 인코딩은 늘 목적지 인덱스 바이트가 원천 피연산자보다 앞이다(idx→idx 는 원천 xb 가 먼저). */
	uint16_t v = 0, dst = 0;
	switch (k) {
	case 0: dst = idx_local(e, w ? 2 : 1); v = w ? fetch16(e) : fetch8(e); break;
	case 1: { dst = idx_local(e, 2); uint16_t s = fetch16(e); v = w ? lrd16(e, s) : lrd8(e, s); break; } /* 18 01/09 xb hh ll */
	case 2: { uint16_t s = idx_local(e, 0); v = w ? lrd16(e, s) : lrd8(e, s); dst = idx_local(e, 0); break; }
	case 3: v = w ? fetch16(e) : fetch8(e); dst = fetch16(e); break;
	case 4: { uint16_t s = fetch16(e); v = w ? lrd16(e, s) : lrd8(e, s); dst = fetch16(e); break; }
	default: { uint16_t s = idx_local(e, 2); v = w ? lrd16(e, s) : lrd8(e, s); dst = fetch16(e); break; }
	}
	if (w) lwr16(e, dst, v);
	else lwr8(e, dst, (uint8_t)v);
}

/* ---------------------------------------------------------------- 페이지 2 (0x18) */

static void exec18(emu_t *e)
{
	uint8_t op = fetch8(e);

	if (op <= 0x05 || (op >= 0x08 && op <= 0x0D)) { movbw(e, op); return; }
	if (ldst(e, op, 1)) return;

	switch (op) {
	case 0x06: e->a = add8(e, e->a, e->b, 0); return;           /* ABA */
	case 0x07: op_daa(e); return;
	case 0x0E: e->b = e->a; nz8v0(e, e->b); return;              /* TAB */
	case 0x0F: e->a = e->b; nz8v0(e, e->a); return;              /* TBA */
	case 0x10: op_idiv(e, 0); return;
	case 0x11: op_fdiv(e); return;
	case 0x13: op_emul(e, 1); return;
	case 0x14: op_ediv(e, 1); return;
	case 0x15: op_idiv(e, 1); return;
	case 0x16: e->a = sub8(e, e->a, e->b, 0); return;            /* SBA */
	case 0x17: sub8(e, e->a, e->b, 0); return;                   /* CBA */
	case 0x18: case 0x19: case 0x1C: case 0x1D: {               /* MAXA MINA MAXM MINM */
		uint32_t g = mem_l2g(e, idx_local(e, 0));
		uint8_t m = rd8(e, g);
		sub8(e, e->a, m, 0);
		int amax = e->a > m;
		uint8_t r = (op == 0x18 || op == 0x1C) ? (amax ? e->a : m) : (amax ? m : e->a);
		if (op < 0x1C) e->a = r; else wr8(e, g, r);
		return;
	}
	case 0x1A: case 0x1B: case 0x1E: case 0x1F: {               /* EMAXD EMIND EMAXM EMINM */
		uint32_t g = mem_l2g(e, idx_local(e, 0));
		uint16_t m = rd16(e, g), d = D(e);
		sub16(e, d, m, 0, 0);
		int dmax = d > m;
		uint16_t r = (op == 0x1A || op == 0x1E) ? (dmax ? d : m) : (dmax ? m : d);
		if (op < 0x1E) setD(e, r); else wr16(e, g, r);
		return;
	}
	case 0x35: case 0x36: case 0x37: {                          /* BTAS */
		uint32_t g = op == 0x35 ? ea(e, 1, 0, 1) : op == 0x36 ? ea(e, 3, 0, 1) : ea(e, 2, 0, 1);
		uint8_t mask = fetch8(e), m = rd8(e, g);
		nz8v0(e, (uint8_t)(m & mask));
		wr8(e, g, (uint8_t)(m | mask));
		return;
	}
	case 0x38: set_ccrw(e, pull16(e)); return;                   /* PULCW */
	case 0x39: cpu_push16(e, e->ccr); return;                    /* PSHCW */
	case 0x3D: {                                                 /* TBL */
		uint32_t g = mem_l2g(e, idx_local(e, 0));
		int y1 = rd8(e, g), y2 = rd8(e, g + 1);
		e->a = (uint8_t)(y1 + ((y2 - y1) * e->b) / 256);
		nz8(e, e->a);
		return;
	}
	case 0x3E:                                                   /* STOP */
		if (fl(e, F_S)) return;
		stack_frame(e, e->pc);
		e->state = EMU_STOP;
		return;
	case 0x12: case 0x3A: case 0x3B: case 0x3C: case 0x3F:
		emu_halt(e, "unimplemented fuzzy/MAC opcode 18 %02X at %06X", op, e->gpc);
		return;
	}
	if (op >= 0x20 && op <= 0x2F) {                              /* 긴 분기 */
		int16_t off = (int16_t)fetch16(e);
		branch(e, cond(e, op), off, op >= 0x22);
		return;
	}
	if (op >= 0x40 && op <= 0x48) { e->x = unary16(e, unary_of[op - 0x40], e->x); return; }
	if (op >= 0x50 && op <= 0x58) { e->y = unary16(e, unary_of[op - 0x50], e->y); return; }
	if ((op >= 0x60 && op <= 0x69) || (op >= 0x70 && op <= 0x79)) { /* W 메모리 연산 */
		uint32_t g = ea(e, op < 0x70 ? 2 : 3, 0, 0);
		int k = op & 0x0F;
		if (k == 9) { wr16(e, g, unary16(e, U_CLR, 0)); return; }
		wr16(e, g, unary16(e, unary_of[k], rd16(e, g)));
		return;
	}
	if (op >= 0x80 && alu_xy(e, op)) return;
	/* 정의되지 않은 페이지 2 코드는 하드웨어에서 TRAP 이다. 에뮬레이터 오류일 가능성이 커서 멈춘다. */
	undefined(e, 1, op);
}

/* ---------------------------------------------------------------- 페이지 1 */

void cpu_exec(emu_t *e)
{
	uint8_t op = fetch8(e);

	if (op >= 0x80) { alu_ab(e, op); return; }
	if (ldst(e, op, 0)) return;

	switch (op) {
	case 0x00:                                                   /* BGND */
		if (e->bgnd_halt) { emu_halt(e, "BGND at %06X", e->gpc); return; }
		/* BDM 이 꺼져 있으면(ENBDM=0, 일반 단일 칩 리셋 상태) BDM 펌웨어가 곧바로 사용자 프로그램으로 돌아간다.
		 * PC 는 BGND 다음 바이트. 지연 사이클은 문서에 수치가 없어 명령 1개 분량만 센다. */
		if (e->bgnd_n < EMU_BGND_LOG) {
			emu_bgnd_event *b = &e->bgnd[e->bgnd_n];
			b->pc = e->gpc;
			b->cycle = e->cycles;
			b->tick = emu_tick_value(e);
		}
		e->bgnd_n++;
		return;
	case 0x01: emu_halt(e, "unimplemented MEM at %06X", e->gpc); return;
	case 0x02: e->y++; flag(e, F_Z, e->y == 0); return;          /* INY */
	case 0x03: e->y--; flag(e, F_Z, e->y == 0); return;          /* DEY */
	case 0x08: e->x++; flag(e, F_Z, e->x == 0); return;          /* INX */
	case 0x09: e->x--; flag(e, F_Z, e->x == 0); return;          /* DEX */
	case 0x04: {                                                 /* 루프 명령 */
		uint8_t pb = fetch8(e), rr = fetch8(e);
		int16_t off = (int16_t)((pb & 0x10) ? rr - 256 : rr);
		int kind = pb >> 5, reg = pb & 7;
		if (kind > 5 || reg == 2 || reg == 3) { emu_halt(e, "bad loop postbyte %02X at %06X", pb, e->gpc); return; }
		uint16_t v = rget(e, reg);
		int w = reg >= 4;
		if (kind <= 1) v--;
		else if (kind >= 4) v++;
		if (!w) v &= 0xFF;
		if (kind <= 1 || kind >= 4) rset(e, reg, v);
		int zero = v == 0;
		int take = (kind & 1) ? !zero : zero;
		branch(e, take, off, 1);
		return;
	}
	case 0x05: e->pc = idx_local(e, 0); return;                  /* JMP idx */
	case 0x06: e->pc = fetch16(e); return;                       /* JMP ext */
	case 0x07: { int8_t r = (int8_t)fetch8(e); cpu_push16(e, e->pc); e->pc = (uint16_t)(e->pc + r); return; } /* BSR */
	case 0x0A: e->regs[R_PPAGE] = pull8(e); e->pc = pull16(e); return; /* RTC */
	case 0x0B:                                                   /* RTI */
		set_ccrw(e, pull16(e));
		e->b = pull8(e);
		e->a = pull8(e);
		e->x = pull16(e);
		e->y = pull16(e);
		e->pc = pull16(e);
		return;
	case 0x0C: case 0x1C: case 0x4C: case 0x0D: case 0x1D: case 0x4D: { /* BSET BCLR */
		int mode = op < 0x10 ? 2 : op < 0x40 ? 3 : 1;
		uint32_t g = ea(e, mode, 0, 1);
		uint8_t mask = fetch8(e), m = rd8(e, g);
		m = (op & 1) ? (uint8_t)(m & ~mask) : (uint8_t)(m | mask);
		wr8(e, g, m);
		nz8v0(e, m);
		return;
	}
	case 0x0E: case 0x1E: case 0x4E: case 0x0F: case 0x1F: case 0x4F: { /* BRSET BRCLR */
		int mode = op < 0x10 ? 2 : op < 0x40 ? 3 : 1;
		uint32_t g = ea(e, mode, 0, 2);
		uint8_t mask = fetch8(e);
		int8_t r = (int8_t)fetch8(e);
		uint8_t m = rd8(e, g);
		int take = (op & 1) ? (m & mask) == 0 : (uint8_t)(~m & mask) == 0;
		branch(e, take, r, 1);
		return;
	}
	case 0x10: set_ccrl(e, (uint8_t)(e->ccr & fetch8(e))); return; /* ANDCC */
	case 0x14: set_ccrl(e, (uint8_t)(e->ccr | fetch8(e))); return; /* ORCC */
	case 0x11: op_ediv(e, 0); return;
	case 0x12: { uint16_t r = (uint16_t)(e->a * e->b); setD(e, r); flag(e, F_C, r & 0x80); return; } /* MUL */
	case 0x13: op_emul(e, 0); return;
	case 0x15: { uint16_t t = idx_local(e, 0); cpu_push16(e, e->pc); e->pc = t; return; }  /* JSR idx */
	case 0x16: { uint16_t t = fetch16(e); cpu_push16(e, e->pc); e->pc = t; return; }      /* JSR ext */
	case 0x17: { uint16_t t = (uint16_t)(e->regs[R_DIRECT] << 8 | fetch8(e)); cpu_push16(e, e->pc); e->pc = t; return; } /* JSR dir */
	case 0x18: exec18(e); return;
	case 0x19: e->y = idx_local(e, 0); return;                   /* LEAY */
	case 0x1A: e->x = idx_local(e, 0); return;                   /* LEAX */
	case 0x1B: e->sp = idx_local(e, 0); return;                  /* LEAS */
	case 0x30: e->x = pull16(e); return;
	case 0x31: e->y = pull16(e); return;
	case 0x32: e->a = pull8(e); return;
	case 0x33: e->b = pull8(e); return;
	case 0x34: cpu_push16(e, e->x); return;
	case 0x35: cpu_push16(e, e->y); return;
	case 0x36: cpu_push8(e, e->a); return;
	case 0x37: cpu_push8(e, e->b); return;
	case 0x38: set_ccrl(e, pull8(e)); return;                    /* PULC */
	case 0x39: cpu_push8(e, (uint8_t)e->ccr); return;            /* PSHC */
	case 0x3A: setD(e, pull16(e)); return;
	case 0x3B: cpu_push16(e, D(e)); return;
	case 0x3D: e->pc = pull16(e); return;                        /* RTS */
	case 0x3E: stack_frame(e, e->pc); e->state = EMU_WAIT; return; /* WAI */
	case 0x3F: soft_vector(e, 0xF6); return;                     /* SWI */
	case 0x49: { uint16_t d = D(e); int c = d & 1; d >>= 1; setD(e, d); nz16(e, d); flag(e, F_C, c); flag(e, F_V, c); return; } /* LSRD */
	case 0x59: { uint16_t d = D(e); int c = d >> 15; d = (uint16_t)(d << 1); setD(e, d); nz16(e, d); flag(e, F_C, c); flag(e, F_V, fl(e, F_N) ^ c); return; } /* ASLD */
	case 0x4A: {                                                 /* CALL ext */
		uint16_t t = fetch16(e);
		uint8_t pg = fetch8(e);
		cpu_push16(e, e->pc);
		cpu_push8(e, e->regs[R_PPAGE]);
		e->regs[R_PPAGE] = pg;
		e->pc = t;
		return;
	}
	case 0x4B: {                                                 /* CALL idx / [idx] */
		/* 간접([n16,r], [D,r])이면 페이지 피연산자가 없고 포인터의 3바이트가 주소16, 페이지다 */
		uint8_t xb = lrd8(e, e->pc);
		int indirect = (xb & 0xE7) == 0xE3 || (xb & 0xE7) == 0xE7;
		int ind;
		uint16_t a = idx_raw(e, indirect ? 0 : 1, &ind);
		uint16_t t;
		uint8_t pg;
		if (ind) {
			t = lrd16(e, a);
			pg = lrd8(e, (uint16_t)(a + 2));
		} else {
			t = a;
			pg = fetch8(e);
		}
		cpu_push16(e, e->pc);
		cpu_push8(e, e->regs[R_PPAGE]);
		e->regs[R_PPAGE] = pg;
		e->pc = t;
		return;
	}
	}
	if (op >= 0x20 && op <= 0x2F) { int8_t r = (int8_t)fetch8(e); branch(e, cond(e, op), r, op >= 0x22); return; }
	if (op >= 0x40 && op <= 0x48) { e->a = unary8(e, unary_of[op - 0x40], e->a); return; }
	if (op >= 0x50 && op <= 0x58) { e->b = unary8(e, unary_of[op - 0x50], e->b); return; }
	if ((op >= 0x60 && op <= 0x69) || (op >= 0x70 && op <= 0x79)) {
		uint32_t g = ea(e, op < 0x70 ? 2 : 3, 0, 0);
		int k = op & 0x0F;
		if (k == 9) { wr8(e, g, unary8(e, U_CLR, 0)); return; }
		wr8(e, g, unary8(e, unary_of[k], rd8(e, g)));
		return;
	}
	undefined(e, 0, op);
}

void cpu_reset(emu_t *e)
{
	e->a = e->b = 0;
	e->x = e->y = e->sp = 0;
	e->tmp2 = e->tmp3 = 0;
	e->ccr = F_S | F_X | F_I;
	e->pc = lrd16(e, 0xFFFE);
	e->state = EMU_RUNNING;
	e->halt_reason[0] = 0;
}
