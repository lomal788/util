"""CPU12X 명령 단위 플래그·결과 시험.

  python tools/emu/test_cpu.py [-q]

기준값은 이 파일의 기준 모델이 만든다. 기준 모델은 에뮬레이터 C 코드와 따로, CPU12X 참조 매뉴얼의
조건 코드 논리식(예: SUB 의 V = A7·/M7·/R7 + /A7·M7·R7)과 S12XCPU 요약표의 영향 비트로 썼다.
명령은 RAM(로컬 2000)에 두고 한 단계 실행한다. 피연산자 메모리는 로컬 2100.

시험 범위: 원본(Ghidra 120,148개)에 나오는 니모닉 214종 중 BGND·MEM·SWI 대상 외 전부와 그 밖의 S12X 확장 일부.
- 8비트 산술·논리·한 피연산자 연산: 피연산자 256 × 256(× C 2) 전체 조합.
- 16비트 연산, 곱셈·나눗셈: 경계값 조합 + 난수.
- 분기: NZVC 16가지 전부. 루프 명령: 레지스터별 경계값.

기준이 정해지지 않은 비트는 비교하지 않는다.
- ADDX/ADDY/ADEX/ADEY/ADED 의 H: 요약표가 영향(Δ)으로만 적고 규칙이 없다. 원본은 H 를 읽는 DAA 를 쓰지 않는다.
- 나눗셈의 0 나눔·넘침 때 결과 레지스터: 매뉴얼상 정의되지 않음.
ADE/SBE/CPE 의 Z 는 "결과 0 이고 이전 Z 도 1" 로 본다. 원본이 CPD 다음 CPEX 다음 BLS/BHI/BLE/BGT(Z 사용)로
32비트 비교를 하는 곳이 60곳 넘게 있고, Z 가 이어지지 않으면 이 코드가 틀리기 때문이다.
"""
import collections
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import Emu, Regs, HALT  # noqa: E402

CODE, OPER = 0x2000, 0x2100
G_CODE, G_OPER = 0x0FE000, 0x0FE100
S, X_, H, I_, N, Z, V, C = 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01
QUIET = '-q' in sys.argv

e = Emu()
results = collections.defaultdict(lambda: [0, 0])   # 니모닉 -> [통과, 실패]
examples = {}


def bt(x, n):
    return (x >> n) & 1


def run(code, a=0, b=0, x=0x2200, y=0x2300, sp=0x3F00, ccr=0xD0, mem=None, gpage=0x0F):
    e.write(G_CODE, bytes(code))
    if mem:
        for g, data in mem.items():
            e.write(g, bytes(data))
    r = Regs(a=a, b=b, x=x, y=y, sp=sp, pc=CODE, ccr=ccr, ppage=0xFE, rpage=0xFD, epage=0xFE, gpage=gpage, direct=0)
    e.set_regs(r)
    if e.step() == HALT:
        raise RuntimeError(e.halt_reason())
    return e.regs()


def check(mn, ok, desc):
    results[mn][0 if ok else 1] += 1
    if not ok and mn not in examples:
        examples[mn] = desc


def ccr_of(base, n=None, z=None, v=None, c=None, h=None):
    """base 의 NZVC/H 를 주어진 값으로 바꾼 CCR (None 이면 그대로)"""
    for bit, val in ((N, n), (Z, z), (V, v), (C, c), (H, h)):
        if val is not None:
            base = (base | bit) if val else (base & ~bit)
    return base & 0xFF


# ------------------------------------------------------------------ 기준 모델: 덧셈·뺄셈

def ref_add(a, m, c, w, ccr, mz=False, hbit=True):
    mask, n = (1 << w) - 1, w - 1
    r = (a + m + c) & mask
    A, M, R = bt(a, n), bt(m, n), bt(r, n)
    v = (A & M & ~R | ~A & ~M & R) & 1
    cy = (A & M | M & ~R | ~R & A) & 1
    zz = (r == 0) and (not mz or bool(ccr & Z))
    h = None
    if w == 8 and hbit:
        A3, M3, R3 = bt(a, 3), bt(m, 3), bt(r, 3)
        h = (A3 & M3 | M3 & ~R3 | ~R3 & A3) & 1
    return r, ccr_of(ccr, R, zz, v, cy, h)


def ref_sub(a, m, c, w, ccr, mz=False):
    mask, n = (1 << w) - 1, w - 1
    r = (a - m - c) & mask
    A, M, R = bt(a, n), bt(m, n), bt(r, n)
    v = (A & ~M & ~R | ~A & M & R) & 1
    cy = (~A & M | M & R | R & ~A) & 1
    zz = (r == 0) and (not mz or bool(ccr & Z))
    return r, ccr_of(ccr, R, zz, v, cy)


def ref_logic(r, w, ccr):
    return r, ccr_of(ccr, bt(r, w - 1), r == 0, 0)


def ref_unary(kind, m, w, ccr):
    mask, n = (1 << w) - 1, w - 1
    c = ccr & C
    if kind == 'NEG':
        r = (-m) & mask
        return r, ccr_of(ccr, bt(r, n), r == 0, r == 1 << n, r != 0)
    if kind == 'COM':
        r = ~m & mask
        return r, ccr_of(ccr, bt(r, n), r == 0, 0, 1)
    if kind == 'INC':
        r = (m + 1) & mask
        return r, ccr_of(ccr, bt(r, n), r == 0, m == (1 << n) - 1)
    if kind == 'DEC':
        r = (m - 1) & mask
        return r, ccr_of(ccr, bt(r, n), r == 0, m == 1 << n)
    if kind == 'CLR':
        return 0, ccr_of(ccr, 0, 1, 0, 0)
    if kind == 'TST':
        return m, ccr_of(ccr, bt(m, n), m == 0, 0, 0)
    if kind == 'LSR':
        r, cy = m >> 1, m & 1
    elif kind == 'ASL':
        r, cy = (m << 1) & mask, bt(m, n)
    elif kind == 'ROL':
        r, cy = ((m << 1) | c) & mask, bt(m, n)
    elif kind == 'ROR':
        r, cy = (m >> 1) | (c << n), m & 1
    else:  # ASR
        r, cy = (m >> 1) | (m & (1 << n)), m & 1
    nn = bt(r, n)
    return r, ccr_of(ccr, nn, r == 0, nn ^ cy, cy)


UNARY = ['NEG', 'COM', 'INC', 'DEC', 'LSR', 'ROL', 'ROR', 'ASR', 'ASL']


def flags_seed(*vals):
    """초기 CCR: S X I 는 1, H N Z V 는 값에 따라 섞는다"""
    h = 0
    for v in vals:
        h = (h * 31 + v) & 0xFFFF
    return 0xD0 | ((h ^ (h >> 5)) & 0x2E)


# ------------------------------------------------------------------ 8비트

def test_8bit_binary():
    ops = [  # (니모닉, 코드, 종류)
        ('ADDA', 0x8B, 'add'), ('ADCA', 0x89, 'adc'), ('SUBA', 0x80, 'sub'), ('SBCA', 0x82, 'sbc'),
        ('CMPA', 0x81, 'cmp'), ('ANDA', 0x84, 'and'), ('BITA', 0x85, 'bit'), ('ORAA', 0x8A, 'or'),
        ('EORA', 0x88, 'eor'), ('LDAA', 0x86, 'ld'),
        ('ADDB', 0xCB, 'add'), ('ADCB', 0xC9, 'adc'), ('SUBB', 0xC0, 'sub'), ('SBCB', 0xC2, 'sbc'),
        ('CMPB', 0xC1, 'cmp'), ('ANDB', 0xC4, 'and'), ('BITB', 0xC5, 'bit'), ('ORAB', 0xCA, 'or'),
        ('EORB', 0xC8, 'eor'), ('LDAB', 0xC6, 'ld'),
    ]
    for mn, op, kind in ops:
        isb = op >= 0xC0
        for acc in range(256):
            for m in range(256):
                for c in ((0, 1) if kind in ('adc', 'sbc') else (acc & 1,)):
                    ccr = flags_seed(acc, m, op) | c
                    if kind in ('add', 'adc'):
                        r, f = ref_add(acc, m, c if kind == 'adc' else 0, 8, ccr)
                    elif kind in ('sub', 'sbc', 'cmp'):
                        r, f = ref_sub(acc, m, c if kind == 'sbc' else 0, 8, ccr)
                        if kind == 'cmp':
                            r = acc
                    elif kind == 'and':
                        r, f = ref_logic(acc & m, 8, ccr)
                    elif kind == 'bit':
                        _, f = ref_logic(acc & m, 8, ccr)
                        r = acc
                    elif kind == 'or':
                        r, f = ref_logic(acc | m, 8, ccr)
                    elif kind == 'eor':
                        r, f = ref_logic(acc ^ m, 8, ccr)
                    else:
                        r, f = ref_logic(m, 8, ccr)
                    other = (acc * 7 + 3) & 0xFF
                    g = run([op, m], a=other if isb else acc, b=acc if isb else other, ccr=ccr)
                    got = g.b if isb else g.a
                    keep = g.a if isb else g.b
                    ok = got == r and (g.ccr & 0xFF) == f and keep == other
                    check(mn, ok, f'acc={acc:02X} m={m:02X} ccr={ccr:02X}: got {got:02X}/{g.ccr & 0xFF:02X} exp {r:02X}/{f:02X}')
    # 누산기끼리: ABA SBA CBA TAB TBA
    for a in range(256):
        for b in range(256):
            ccr = flags_seed(a, b)
            r, f = ref_add(a, b, 0, 8, ccr)
            g = run([0x18, 0x06], a=a, b=b, ccr=ccr)
            check('ABA', g.a == r and g.b == b and (g.ccr & 0xFF) == f, f'a={a:02X} b={b:02X}')
            r, f = ref_sub(a, b, 0, 8, ccr)
            g = run([0x18, 0x16], a=a, b=b, ccr=ccr)
            check('SBA', g.a == r and (g.ccr & 0xFF) == f, f'a={a:02X} b={b:02X}')
            g = run([0x18, 0x17], a=a, b=b, ccr=ccr)
            check('CBA', g.a == a and (g.ccr & 0xFF) == f, f'a={a:02X} b={b:02X}')
        ccr = flags_seed(a)
        _, f = ref_logic(a, 8, ccr)
        g = run([0x18, 0x0E], a=a, b=0x5A, ccr=ccr)
        check('TAB', g.b == a and (g.ccr & 0xFF) == f, f'a={a:02X}')
        g = run([0x18, 0x0F], a=0x5A, b=a, ccr=ccr)
        check('TBA', g.a == a and (g.ccr & 0xFF) == f, f'b={a:02X}')


def test_8bit_unary():
    for k, kind in enumerate(UNARY):
        for m in range(256):
            for c in (0, 1):
                ccr = flags_seed(m, k) | c
                r, f = ref_unary(kind, m, 8, ccr)
                g = run([0x40 + k], a=m, b=0x33, ccr=ccr)
                check(kind + 'A', g.a == r and g.b == 0x33 and (g.ccr & 0xFF) == f, f'm={m:02X} ccr={ccr:02X} got {g.a:02X}/{g.ccr & 0xFF:02X} exp {r:02X}/{f:02X}')
                g = run([0x50 + k], a=0x33, b=m, ccr=ccr)
                check(kind + 'B', g.b == r and (g.ccr & 0xFF) == f, f'm={m:02X}')
                g = run([0x70 + k, OPER >> 8, OPER & 0xFF], ccr=ccr, mem={G_OPER: [m]})
                check(kind, e.rg(G_OPER) == r and (g.ccr & 0xFF) == f, f'm={m:02X} got {e.rg(G_OPER):02X}/{g.ccr & 0xFF:02X} exp {r:02X}/{f:02X}')
        # CLR, TST
    for m in range(256):
        ccr = flags_seed(m) | (m & 1)
        _, f = ref_unary('CLR', m, 8, ccr)
        g = run([0x87], a=m, ccr=ccr)
        check('CLRA', g.a == 0 and (g.ccr & 0xFF) == f, f'm={m:02X}')
        g = run([0xC7], b=m, ccr=ccr)
        check('CLRB', g.b == 0 and (g.ccr & 0xFF) == f, f'm={m:02X}')
        g = run([0x79, OPER >> 8, OPER & 0xFF], ccr=ccr, mem={G_OPER: [m]})
        check('CLR', e.rg(G_OPER) == 0 and (g.ccr & 0xFF) == f, f'm={m:02X}')
        _, f = ref_unary('TST', m, 8, ccr)
        g = run([0x97], a=m, ccr=ccr)
        check('TSTA', g.a == m and (g.ccr & 0xFF) == f, f'm={m:02X}')
        g = run([0xD7], b=m, ccr=ccr)
        check('TSTB', g.b == m and (g.ccr & 0xFF) == f, f'm={m:02X}')
        g = run([0xF7, OPER >> 8, OPER & 0xFF], ccr=ccr, mem={G_OPER: [m]})
        check('TST', (g.ccr & 0xFF) == f, f'm={m:02X}')
        # STAA/STAB 플래그
        _, f = ref_logic(m, 8, ccr)
        g = run([0x7A, OPER >> 8, OPER & 0xFF], a=m, ccr=ccr)
        check('STAA', e.rg(G_OPER) == m and (g.ccr & 0xFF) == f, f'm={m:02X}')
        g = run([0x7B, OPER >> 8, OPER & 0xFF], b=m, ccr=ccr)
        check('STAB', e.rg(G_OPER) == m and (g.ccr & 0xFF) == f, f'm={m:02X}')


# ------------------------------------------------------------------ 16비트

EDGE16 = [0, 1, 2, 0x7F, 0x80, 0xFF, 0x100, 0x7FFE, 0x7FFF, 0x8000, 0x8001, 0xFFFE, 0xFFFF, 0x1234, 0xEDCB]


def pairs16(n, seed):
    rnd = random.Random(seed)
    for a in EDGE16:
        for m in EDGE16:
            yield a, m
    for _ in range(n):
        yield rnd.randrange(65536), rnd.randrange(65536)


def get16(g, reg):
    return {'D': g.a << 8 | g.b, 'X': g.x, 'Y': g.y, 'SP': g.sp}[reg]


def regs16(reg, v):
    d = {'a': 0x11, 'b': 0x22, 'x': 0x2200, 'y': 0x2300, 'sp': 0x3F00}
    if reg == 'D':
        d['a'], d['b'] = v >> 8, v & 0xFF
    else:
        d[reg.lower()] = v
    return d


def test_16bit_binary():
    ops = [  # (니모닉, 코드, 레지스터, 종류, H 비교)
        ('ADDD', [0xC3], 'D', 'add', True), ('SUBD', [0x83], 'D', 'sub', True), ('CPD', [0x8C], 'D', 'cmp', True),
        ('CPX', [0x8E], 'X', 'cmp', True), ('CPY', [0x8D], 'Y', 'cmp', True), ('CPS', [0x8F], 'SP', 'cmp', True),
        ('LDD', [0xCC], 'D', 'ld', True), ('LDX', [0xCE], 'X', 'ld', True), ('LDY', [0xCD], 'Y', 'ld', True),
        ('LDS', [0xCF], 'SP', 'ld', True),
        ('SUBX', [0x18, 0x80], 'X', 'sub', True), ('SUBY', [0x18, 0xC0], 'Y', 'sub', True),
        ('ADDX', [0x18, 0x8B], 'X', 'add', False), ('ADDY', [0x18, 0xCB], 'Y', 'add', False),
        ('ANDX', [0x18, 0x84], 'X', 'and', True), ('ANDY', [0x18, 0xC4], 'Y', 'and', True),
        ('BITX', [0x18, 0x85], 'X', 'bit', True), ('BITY', [0x18, 0xC5], 'Y', 'bit', True),
        ('ORX', [0x18, 0x8A], 'X', 'or', True), ('ORY', [0x18, 0xCA], 'Y', 'or', True),
        ('EORX', [0x18, 0x88], 'X', 'eor', True), ('EORY', [0x18, 0xC8], 'Y', 'eor', True),
        ('ADEX', [0x18, 0x89], 'X', 'ade', False), ('ADEY', [0x18, 0xC9], 'Y', 'ade', False),
        ('ADED', [0x18, 0xC3], 'D', 'ade', False),
        ('SBEX', [0x18, 0x82], 'X', 'sbe', True), ('SBEY', [0x18, 0xC2], 'Y', 'sbe', True),
        ('SBED', [0x18, 0x83], 'D', 'sbe', True),
        ('CPED', [0x18, 0x8C], 'D', 'cpe', True), ('CPEY', [0x18, 0x8D], 'Y', 'cpe', True),
        ('CPEX', [0x18, 0x8E], 'X', 'cpe', True), ('CPES', [0x18, 0x8F], 'SP', 'cpe', True),
    ]
    for mn, op, reg, kind, hcmp in ops:
        for a, m in pairs16(3000, hash(mn) & 0xFFFF):
            for c in ((0, 1) if kind in ('ade', 'sbe', 'cpe') else (a & 1,)):
                for zold in ((0, 1) if kind in ('ade', 'sbe', 'cpe') else (0,)):
                    ccr = flags_seed(a, m) | c
                    ccr = (ccr | Z) if zold else (ccr & ~Z) if kind in ('ade', 'sbe', 'cpe') else ccr
                    if kind in ('add', 'ade'):
                        r, f = ref_add(a, m, c if kind == 'ade' else 0, 16, ccr, mz=kind == 'ade')
                    elif kind in ('sub', 'sbe', 'cmp', 'cpe'):
                        r, f = ref_sub(a, m, c if kind in ('sbe', 'cpe') else 0, 16, ccr, mz=kind in ('sbe', 'cpe'))
                        if kind in ('cmp', 'cpe'):
                            r = a
                    elif kind == 'and':
                        r, f = ref_logic(a & m, 16, ccr)
                    elif kind == 'bit':
                        _, f = ref_logic(a & m, 16, ccr)
                        r = a
                    elif kind == 'or':
                        r, f = ref_logic(a | m, 16, ccr)
                    elif kind == 'eor':
                        r, f = ref_logic(a ^ m, 16, ccr)
                    else:
                        r, f = ref_logic(m, 16, ccr)
                    g = run(op + [m >> 8, m & 0xFF], ccr=ccr, **regs16(reg, a))
                    mask = 0xFF if hcmp else 0xDF
                    ok = get16(g, reg) == r and (g.ccr & mask) == (f & mask)
                    check(mn, ok, f'{reg}={a:04X} m={m:04X} ccr={ccr:02X}: got {get16(g, reg):04X}/{g.ccr & 0xFF:02X} exp {r:04X}/{f:02X}')
    # 스토어 플래그
    for mn, op, reg in (('STD', 0x7C, 'D'), ('STX', 0x7E, 'X'), ('STY', 0x7D, 'Y')):
        for v in EDGE16:
            ccr = flags_seed(v) | 1
            _, f = ref_logic(v, 16, ccr)
            g = run([op, OPER >> 8, OPER & 0xFF], ccr=ccr, **regs16(reg, v))
            check(mn, (e.rg(G_OPER) << 8 | e.rg(G_OPER + 1)) == v and (g.ccr & 0xFF) == f, f'{reg}={v:04X}')


def test_16bit_unary():
    rnd = random.Random(16)
    vals = EDGE16 + [rnd.randrange(65536) for _ in range(500)]
    for k, kind in enumerate(UNARY):
        for m in vals:
            for c in (0, 1):
                ccr = flags_seed(m, k) | c
                r, f = ref_unary(kind, m, 16, ccr)
                g = run([0x18, 0x40 + k], ccr=ccr, x=m)
                check(kind + 'X', g.x == r and (g.ccr & 0xFF) == f, f'm={m:04X} got {g.x:04X}/{g.ccr & 0xFF:02X} exp {r:04X}/{f:02X}')
                g = run([0x18, 0x50 + k], ccr=ccr, y=m)
                check(kind + 'Y', g.y == r and (g.ccr & 0xFF) == f, f'm={m:04X}')
                g = run([0x18, 0x70 + k, OPER >> 8, OPER & 0xFF], ccr=ccr, mem={G_OPER: [m >> 8, m & 0xFF]})
                got = e.rg(G_OPER) << 8 | e.rg(G_OPER + 1)
                check(kind + 'W', got == r and (g.ccr & 0xFF) == f, f'm={m:04X} got {got:04X} exp {r:04X}')
    for m in vals:
        ccr = flags_seed(m) | (m & 1)
        _, f = ref_unary('CLR', m, 16, ccr)
        g = run([0x18, 0x87], ccr=ccr, x=m)
        check('CLRX', g.x == 0 and (g.ccr & 0xFF) == f, f'm={m:04X}')
        g = run([0x18, 0xC7], ccr=ccr, y=m)
        check('CLRY', g.y == 0 and (g.ccr & 0xFF) == f, f'm={m:04X}')
        g = run([0x18, 0x79, OPER >> 8, OPER & 0xFF], ccr=ccr, mem={G_OPER: [m >> 8, m & 0xFF]})
        check('CLRW', e.rg(G_OPER) == 0 and e.rg(G_OPER + 1) == 0 and (g.ccr & 0xFF) == f, f'm={m:04X}')
        _, f = ref_unary('TST', m, 16, ccr)
        g = run([0x18, 0x97], ccr=ccr, x=m)
        check('TSTX', (g.ccr & 0xFF) == f, f'm={m:04X}')
        g = run([0x18, 0xD7], ccr=ccr, y=m)
        check('TSTY', (g.ccr & 0xFF) == f, f'm={m:04X}')
        g = run([0x18, 0xF7, OPER >> 8, OPER & 0xFF], ccr=ccr, mem={G_OPER: [m >> 8, m & 0xFF]})
        check('TSTW', (g.ccr & 0xFF) == f, f'm={m:04X}')
        # ASLD, LSRD
        for c in (0, 1):
            ccr2 = flags_seed(m, 9) | c
            r, f = ref_unary('ASL', m, 16, ccr2)
            g = run([0x59], ccr=ccr2, a=m >> 8, b=m & 0xFF)
            check('ASLD', (g.a << 8 | g.b) == r and (g.ccr & 0xFF) == f, f'd={m:04X}')
            r, f = ref_unary('LSR', m, 16, ccr2)
            g = run([0x49], ccr=ccr2, a=m >> 8, b=m & 0xFF)
            check('LSRD', (g.a << 8 | g.b) == r and (g.ccr & 0xFF) == f, f'd={m:04X}')
        # INX DEX INY DEY: Z 만
        for mn, op, reg, d in (('INX', 0x08, 'x', 1), ('DEX', 0x09, 'x', -1), ('INY', 0x02, 'y', 1), ('DEY', 0x03, 'y', -1)):
            r = (m + d) & 0xFFFF
            g = run([op], ccr=ccr, **{reg: m})
            check(mn, getattr(g, reg) == r and (g.ccr & 0xFF) == ccr_of(ccr, z=r == 0), f'{reg}={m:04X}')


# ------------------------------------------------------------------ 곱셈·나눗셈

def test_muldiv():
    rnd = random.Random(42)
    vals = EDGE16 + [rnd.randrange(65536) for _ in range(300)]
    for a in range(256):
        for b in range(0, 256, 3):
            ccr = flags_seed(a, b) | (a & 1)
            r = a * b
            g = run([0x12], a=a, b=b, ccr=ccr)
            check('MUL', (g.a << 8 | g.b) == r and (g.ccr & 0xFF) == ccr_of(ccr, c=bt(r, 7)), f'{a:02X}*{b:02X}')
    sx = lambda v: v - 0x10000 if v & 0x8000 else v  # noqa: E731
    for d in vals:
        for y in vals[:60]:
            ccr = flags_seed(d, y) | 1
            r = d * y
            g = run([0x13], a=d >> 8, b=d & 0xFF, y=y, ccr=ccr)
            check('EMUL', (g.y << 16 | g.a << 8 | g.b) == r and (g.ccr & 0xFF) == ccr_of(ccr, n=bt(r, 31), z=r == 0, c=bt(r, 15)),
                  f'{d:04X}*{y:04X}')
            r = (sx(d) * sx(y)) & 0xFFFFFFFF
            g = run([0x18, 0x13], a=d >> 8, b=d & 0xFF, y=y, ccr=ccr)
            check('EMULS', (g.y << 16 | g.a << 8 | g.b) == r and (g.ccr & 0xFF) == ccr_of(ccr, n=bt(r, 31), z=r == 0, c=bt(r, 15)),
                  f'{d:04X}*{y:04X}')
    for d in vals:
        for x in vals[:60]:
            ccr = flags_seed(d, x)
            # IDIV: N 그대로, Z, V=0, C
            g = run([0x18, 0x10], a=d >> 8, b=d & 0xFF, x=x, ccr=ccr)
            if x == 0:
                ok = g.x == 0xFFFF and (g.ccr & 0xFF) == ccr_of(ccr, z=0, v=0, c=1)
            else:
                q, rm = d // x, d % x
                ok = g.x == q and (g.a << 8 | g.b) == rm and (g.ccr & 0xFF) == ccr_of(ccr, z=q == 0, v=0, c=0)
            check('IDIV', ok, f'{d:04X}/{x:04X} got X={g.x:04X} ccr={g.ccr & 0xFF:02X}')
            # IDIVS
            g = run([0x18, 0x15], a=d >> 8, b=d & 0xFF, x=x, ccr=ccr)
            if x == 0:
                ok = (g.ccr & C) == C
            elif sx(d) == -32768 and sx(x) == -1:
                ok = (g.ccr & (V | C)) == V
            else:
                q = int(sx(d) / sx(x))
                rm = sx(d) - q * sx(x)
                ok = g.x == q & 0xFFFF and (g.a << 8 | g.b) == rm & 0xFFFF and \
                    (g.ccr & 0xFF) == ccr_of(ccr, n=q < 0, z=q == 0, v=0, c=0)
            check('IDIVS', ok, f'{d:04X}/{x:04X} got X={g.x:04X} D={g.a << 8 | g.b:04X} ccr={g.ccr & 0xFF:02X}')
            # FDIV: N 그대로, Z, V = 제수 <= 피제수, C = 제수 0
            g = run([0x18, 0x11], a=d >> 8, b=d & 0xFF, x=x, ccr=ccr)
            if x == 0:
                ok = (g.ccr & C) == C
            elif x <= d:
                ok = (g.ccr & (V | C)) == V
            else:
                q, rm = (d << 16) // x, (d << 16) % x
                ok = g.x == q and (g.a << 8 | g.b) == rm and (g.ccr & 0xFF) == ccr_of(ccr, z=q == 0, v=0, c=0)
            check('FDIV', ok, f'{d:04X}/{x:04X} got X={g.x:04X} ccr={g.ccr & 0xFF:02X}')
    for _ in range(20000):
        y, d, x = rnd.randrange(65536), rnd.randrange(65536), rnd.choice([0, 1, 2, rnd.randrange(65536), rnd.randrange(65536)])
        if rnd.random() < 0.5:
            y = rnd.randrange(max(1, x)) if x else y  # 넘치지 않는 경우를 늘린다
        n32 = y << 16 | d
        ccr = flags_seed(y, d, x)
        g = run([0x11], a=d >> 8, b=d & 0xFF, x=x, y=y, ccr=ccr)
        if x == 0:
            ok = (g.ccr & C) == C
        elif n32 // x > 0xFFFF:
            ok = (g.ccr & (V | C)) == V
        else:
            q, rm = n32 // x, n32 % x
            ok = g.y == q and (g.a << 8 | g.b) == rm and (g.ccr & 0xFF) == ccr_of(ccr, n=bt(q, 15), z=q == 0, v=0, c=0)
        check('EDIV', ok, f'{n32:08X}/{x:04X} got Y={g.y:04X} D={g.a << 8 | g.b:04X} ccr={g.ccr & 0xFF:02X}')


# ------------------------------------------------------------------ 전송·CCR

def test_transfer():
    rnd = random.Random(7)
    names = ['A', 'B', 'CCR', 'TMP', 'D', 'X', 'Y', 'SP']
    for _ in range(40):
        a, b, x, y, sp = rnd.randrange(256), rnd.randrange(256), rnd.randrange(65536), rnd.randrange(65536), rnd.randrange(65536)
        ccr = 0xD0 | rnd.randrange(0x30)
        for s in (0, 1, 4, 5, 6, 7):
            for d in (0, 1, 4, 5, 6, 7):
                if s == d:
                    continue
                exg_skip = s == 4 and d < 4   # EXG D,A / D,B: 특수 동작(SLEIGH 도 별도 정의), 원본은 쓰지 않는다
                st = {'A': a, 'B': b, 'D': a << 8 | b, 'X': x, 'Y': y, 'SP': sp}
                src = st[names[s]]
                # TFR: 8→16 은 부호 확장, 16→8 은 하위 바이트
                if s < 4 and d >= 4:
                    val = src | (0xFF00 if src & 0x80 else 0)
                else:
                    val = src & (0xFF if d < 4 else 0xFFFF)
                exp = dict(st)
                exp[names[d]] = val
                if names[d] == 'D':
                    exp['A'], exp['B'] = val >> 8, val & 0xFF
                elif names[d] in ('A', 'B'):
                    exp['D'] = exp['A'] << 8 | exp['B']
                g = run([0xB7, s << 4 | d], a=a, b=b, x=x, y=y, sp=sp, ccr=ccr)
                got = {'A': g.a, 'B': g.b, 'D': g.a << 8 | g.b, 'X': g.x, 'Y': g.y, 'SP': g.sp}
                mn = 'SEX' if s < 4 and d >= 4 else 'TFR'
                check(mn, got == exp and (g.ccr & 0xFF) == ccr, f'TFR {names[s]},{names[d]}')
                # EXG
                exp = dict(st)
                if s >= 4 and d >= 4:
                    exp[names[s]], exp[names[d]] = st[names[d]], st[names[s]]
                    if 'D' in (names[s], names[d]):
                        dv = exp['D']
                        exp['A'], exp['B'] = dv >> 8, dv & 0xFF
                elif s < 4 and d < 4:
                    exp[names[s]], exp[names[d]] = st[names[d]], st[names[s]]
                    exp['D'] = exp['A'] << 8 | exp['B']
                else:
                    r8, r16 = (s, d) if s < 4 else (d, s)
                    if names[r16] == 'D':           # EXG A,D / B,D: D = 00:r8 (SLEIGH 와 같다)
                        dv = st[names[r8]]
                        exp['D'], exp['A'], exp['B'] = dv, dv >> 8, dv & 0xFF
                    else:
                        exp[names[r16]] = st[names[r8]]
                        exp[names[r8]] = st[names[r16]] & 0xFF
                        exp['D'] = exp['A'] << 8 | exp['B']
                if exg_skip:
                    continue
                g = run([0xB7, 0x80 | s << 4 | d], a=a, b=b, x=x, y=y, sp=sp, ccr=ccr)
                got = {'A': g.a, 'B': g.b, 'D': g.a << 8 | g.b, 'X': g.x, 'Y': g.y, 'SP': g.sp}
                mn = {0xC5: 'XGDX', 0xC6: 'XGDY'}.get(0x80 | s << 4 | d, 'EXG')
                check(mn, got == exp and (g.ccr & 0xFF) == ccr, f'EXG {names[s]},{names[d]} got {got} exp {exp}')
    # SEX D,X / D,Y (TFR 4D/4E 확장)
    for dv in EDGE16:
        g = run([0xB7, 0x4D], a=dv >> 8, b=dv & 0xFF)
        check('SEX', g.x == (0xFFFF if dv & 0x8000 else 0), f'SEX D,X {dv:04X}')
    # TAP, TPA, ANDCC, ORCC: X 는 소프트웨어로 1 로 만들 수 없다
    for old in (0xD0, 0x90, 0x00, 0x10):
        for v in range(256):
            exp = (v & ~X_) | (v & old & X_)
            g = run([0xB7, 0x02], a=v, ccr=old)
            check('TAP', (g.ccr & 0xFF) == exp, f'old={old:02X} a={v:02X} got {g.ccr & 0xFF:02X}')
            g = run([0x10, v], ccr=old)
            check('ANDCC', (g.ccr & 0xFF) == (old & v), f'old={old:02X} m={v:02X}')
            g = run([0x14, v], ccr=old)
            exp = ((old | v) & ~X_) | (old & X_)
            check('ORCC', (g.ccr & 0xFF) == exp, f'old={old:02X} m={v:02X} got {g.ccr & 0xFF:02X}')
        g = run([0xB7, 0x20], ccr=old, a=0x55)
        check('TPA', g.a == old, f'ccr={old:02X}')
    check('CLI', (run([0x10, 0xEF], ccr=0xD0).ccr & 0xFF) == 0xC0, 'CLI')
    check('SEI', (run([0x14, 0x10], ccr=0xC0).ccr & 0xFF) == 0xD0, 'SEI')


# ------------------------------------------------------------------ 분기

COND = {  # 코드 하위 니블: (니모닉, 조건)
    0x0: ('BRA', lambda n, z, v, c: True), 0x1: ('BRN', lambda n, z, v, c: False),
    0x2: ('BHI', lambda n, z, v, c: not (c or z)), 0x3: ('BLS', lambda n, z, v, c: c or z),
    0x4: ('BCC', lambda n, z, v, c: not c), 0x5: ('BCS', lambda n, z, v, c: c),
    0x6: ('BNE', lambda n, z, v, c: not z), 0x7: ('BEQ', lambda n, z, v, c: z),
    0x8: ('BVC', lambda n, z, v, c: not v), 0x9: ('BVS', lambda n, z, v, c: v),
    0xA: ('BPL', lambda n, z, v, c: not n), 0xB: ('BMI', lambda n, z, v, c: n),
    0xC: ('BGE', lambda n, z, v, c: n == v), 0xD: ('BLT', lambda n, z, v, c: n != v),
    0xE: ('BGT', lambda n, z, v, c: not z and n == v), 0xF: ('BLE', lambda n, z, v, c: z or n != v),
}


def test_branches():
    for k, (mn, f) in COND.items():
        for nzvc in range(16):
            n, z, v, c = bool(nzvc & 8), bool(nzvc & 4), bool(nzvc & 2), bool(nzvc & 1)
            take = f(n, z, v, c)
            for off in (0x10, -0x10):
                g = run([0x20 + k, off & 0xFF], ccr=0xD0 | nzvc)
                exp = (CODE + 2 + off) if take else CODE + 2
                check(mn, g.pc == exp and (g.ccr & 0xFF) == 0xD0 | nzvc, f'{mn} nzvc={nzvc:X} off={off}')
                g = run([0x18, 0x20 + k, (off >> 8) & 0xFF, off & 0xFF], ccr=0xD0 | nzvc)
                exp = (CODE + 4 + off) if take else CODE + 4
                check('L' + mn, g.pc == exp, f'L{mn} nzvc={nzvc:X}')
    # 루프 명령: 종류(DBEQ DBNE TBEQ TBNE IBEQ IBNE) × 레지스터(A B D X Y SP)
    kinds = ['DBEQ', 'DBNE', 'TBEQ', 'TBNE', 'IBEQ', 'IBNE']
    for ki, mn in enumerate(kinds):
        for reg in (0, 1, 4, 5, 6, 7):
            w = 16 if reg >= 4 else 8
            for val in (0, 1, 2, 0x7F, 0x80, 0xFE, 0xFF, 0x100, 0xFFFE, 0xFFFF):
                val &= (1 << w) - 1
                for off in (0x20, -0x20):
                    nv = val - 1 if ki < 2 else val + 1 if ki >= 4 else val
                    nv &= (1 << w) - 1
                    take = (nv == 0) if ki % 2 == 0 else (nv != 0)
                    pb = ki << 5 | (0x10 if off < 0 else 0) | reg
                    kw = {0: {'a': val}, 1: {'b': val}, 4: {'a': val >> 8, 'b': val & 0xFF}, 5: {'x': val}, 6: {'y': val},
                          7: {'sp': val}}[reg]
                    g = run([0x04, pb, off & 0xFF], ccr=0xD5, **kw)
                    got = {0: g.a, 1: g.b, 4: g.a << 8 | g.b, 5: g.x, 6: g.y, 7: g.sp}[reg]
                    exp_pc = (CODE + 3 + off) if take else CODE + 3
                    check(mn, got == nv and g.pc == exp_pc and (g.ccr & 0xFF) == 0xD5,
                          f'{mn} reg={reg} val={val:X} got {got:X} pc {g.pc:04X} exp {nv:X} {exp_pc:04X}')
    # BRSET BRCLR (ext), BSET BCLR
    rnd = random.Random(3)
    for _ in range(3000):
        m, mask = rnd.randrange(256), rnd.choice([rnd.randrange(256), 0, 0xFF, 1 << rnd.randrange(8)])
        g = run([0x1E, OPER >> 8, OPER & 0xFF, mask, 0x10], mem={G_OPER: [m]})
        check('BRSET', g.pc == (CODE + 5 + 0x10 if (~m & mask) == 0 else CODE + 5), f'm={m:02X} mask={mask:02X}')
        g = run([0x1F, OPER >> 8, OPER & 0xFF, mask, 0x10], mem={G_OPER: [m]})
        check('BRCLR', g.pc == (CODE + 5 + 0x10 if (m & mask) == 0 else CODE + 5), f'm={m:02X} mask={mask:02X}')
        ccr = flags_seed(m, mask) | 1
        r = m | mask
        g = run([0x1C, OPER >> 8, OPER & 0xFF, mask], mem={G_OPER: [m]}, ccr=ccr)
        check('BSET', e.rg(G_OPER) == r and (g.ccr & 0xFF) == ccr_of(ccr, bt(r, 7), r == 0, 0), f'm={m:02X} mask={mask:02X}')
        r = m & ~mask & 0xFF
        g = run([0x1D, OPER >> 8, OPER & 0xFF, mask], mem={G_OPER: [m]}, ccr=ccr)
        check('BCLR', e.rg(G_OPER) == r and (g.ccr & 0xFF) == ccr_of(ccr, bt(r, 7), r == 0, 0), f'm={m:02X} mask={mask:02X}')


# ------------------------------------------------------------------ 스택·호출·이동·G 명령

def test_stack_and_moves():
    # PSH / PUL
    for mn, op, reg, w in (('PSHA', 0x36, 'a', 1), ('PSHB', 0x37, 'b', 1), ('PSHX', 0x34, 'x', 2), ('PSHY', 0x35, 'y', 2)):
        g = run([op], a=0x12, b=0x34, x=0x5678, y=0x9ABC)
        exp = {'a': [0x12], 'b': [0x34], 'x': [0x56, 0x78], 'y': [0x9A, 0xBC]}[reg]
        check(mn, g.sp == 0x3F00 - w and list(e.read(0x0FFF00 - w, w)) == exp and g.ccr & 0xFF == 0xD0, mn)
    g = run([0x3B], a=0x12, b=0x34)
    check('PSHD', g.sp == 0x3EFE and list(e.read(0x0FFEFE, 2)) == [0x12, 0x34], 'PSHD')
    for mn, op, w in (('PULA', 0x32, 1), ('PULB', 0x33, 1), ('PULD', 0x3A, 2), ('PULX', 0x30, 2), ('PULY', 0x31, 2)):
        g = run([op], sp=0x3EF0, mem={0x0FFEF0: [0xA5, 0x5A]}, ccr=0xD3)
        got = {'PULA': g.a, 'PULB': g.b, 'PULD': g.a << 8 | g.b, 'PULX': g.x, 'PULY': g.y}[mn]
        check(mn, got == (0xA5 if w == 1 else 0xA55A) and g.sp == 0x3EF0 + w and g.ccr & 0xFF == 0xD3, mn)
    # JSR / RTS / BSR
    g = run([0x16, 0x23, 0x45])
    check('JSR', g.pc == 0x2345 and g.sp == 0x3EFE and list(e.read(0x0FFEFE, 2)) == [0x20, 0x03], 'JSR ext')
    g = run([0x07, 0x10])
    check('BSR', g.pc == CODE + 2 + 0x10 and list(e.read(0x0FFEFE, 2)) == [0x20, 0x02], 'BSR')
    g = run([0x3D], sp=0x3EFE, mem={0x0FFEFE: [0x21, 0x00]})
    check('RTS', g.pc == 0x2100 and g.sp == 0x3F00, 'RTS')
    # CALL ext: 복귀 주소(2) 다음 PPAGE(1) 를 쌓는다 / RTC
    g = run([0x4A, 0x81, 0x23, 0xE4])
    check('CALL', g.pc == 0x8123 and g.ppage == 0xE4 and g.sp == 0x3EFD and list(e.read(0x0FFEFD, 3)) == [0xFE, 0x20, 0x04],
          f'CALL sp={g.sp:04X} stack={e.read(0x0FFEFD, 3).hex()}')
    g = run([0x0A], sp=0x3EFD, mem={0x0FFEFD: [0xE5, 0x21, 0x00]})
    check('RTC', g.pc == 0x2100 and g.ppage == 0xE5 and g.sp == 0x3F00, 'RTC')
    # SWI: S12X 프레임 10바이트, RTI
    g = run([0x3F], a=0x11, b=0x22, x=0x3344, y=0x5566, ccr=0xC5)
    frame = list(e.read(0x0FFEF6, 10))
    vec = e.rg(0x7FFFF6) << 8 | e.rg(0x7FFFF7)
    check('SWI', g.sp == 0x3EF6 and frame == [0x00, 0xC5, 0x22, 0x11, 0x33, 0x44, 0x55, 0x66, 0x20, 0x01] and g.pc == vec
          and (g.ccr & I_), f'SWI frame={bytes(frame).hex()} pc={g.pc:04X}')
    g = run([0x0B], sp=0x3EF6, mem={0x0FFEF6: [0x03, 0xC9, 0x22, 0x11, 0x33, 0x44, 0x55, 0x66, 0x21, 0x00]}, ccr=0xD0)
    check('RTI', (g.a, g.b, g.x, g.y, g.pc, g.sp, g.ccr) == (0x11, 0x22, 0x3344, 0x5566, 0x2100, 0x3F00, 0x3C9),
          f'RTI ccr={g.ccr:03X}')
    # 인터럽트 진입: ECT 채널 0 (벡터 EE), 우선순위 1 → IPL 1, I=1
    e.wg(0x4C, 0x01)
    e.wg(0x4E, 0x01)
    g = run([0xA7], ccr=0xC0)            # NOP 실행 전에 인터럽트가 들어온다
    vec = e.rg(0x7FFFEE) << 8 | e.rg(0x7FFFEF)
    frame = list(e.read(0x0FFEF6, 10))
    check('interrupt', g.pc == vec and g.sp == 0x3EF6 and (g.ccr & 0x7FF) == 0x1D0 and frame[:2] == [0x00, 0xC0]
          and frame[8:] == [0x20, 0x00], f'int pc={g.pc:04X} ccr={g.ccr:03X} frame={bytes(frame).hex()}')
    e.wg(0x4C, 0)
    e.wg(0x4E, 0)
    # LEA, ABX, ABY, INS(LEAS 1,SP): 플래그 불변
    g = run([0x1A, 0x05], x=0x1000, ccr=0xDF)
    check('LEAX', g.x == 0x1005 and g.ccr & 0xFF == 0xDF, 'LEAX')
    g = run([0x19, 0x5F], y=0x1000, ccr=0xDF)
    check('LEAY', g.y == 0x0FFF, 'LEAY -1,Y')
    g = run([0x1B, 0x81], ccr=0xDF)
    check('LEAS', g.sp == 0x3F01, 'LEAS')
    check('INS', run([0x1B, 0x81]).sp == 0x3F01, 'INS')
    g = run([0x1A, 0xE5], x=0x1000, b=0xF0, ccr=0xDF)
    check('ABX', g.x == 0x10F0 and g.ccr & 0xFF == 0xDF, 'ABX (B 는 부호 없이 더한다)')
    g = run([0x19, 0xED], y=0x1000, b=0xF0)
    check('ABY', g.y == 0x10F0, 'ABY')
    # MOVB / MOVW 6가지 형식, 플래그 불변
    src, dst = 0x2100, 0x2180
    for w, base_op, mn in ((0, 0x08, 'MOVB'), (1, 0x00, 'MOVW')):
        val = [0xA1, 0xB2][: w + 1]
        n = w + 1
        forms = [
            [0x18, base_op + 0] + [0x00] + val,                                 # imm → idx (0,X)
            [0x18, base_op + 1, 0x00, src >> 8, src & 0xFF],                     # ext → idx
            [0x18, base_op + 2, 0x40, 0x00],                                     # idx(0,Y) → idx(0,X)
            [0x18, base_op + 3] + val + [dst >> 8, dst & 0xFF],                  # imm → ext
            [0x18, base_op + 4, src >> 8, src & 0xFF, dst >> 8, dst & 0xFF],     # ext → ext
            [0x18, base_op + 5, 0x40, dst >> 8, dst & 0xFF],                     # idx(0,Y) → ext
        ]
        for k, code in enumerate(forms):
            e.write(0x0FE180, b'\0\0')
            g = run(code, x=dst, y=src, ccr=0xDF, mem={0x0FE100: val})
            check(mn, list(e.read(0x0FE180, n)) == val and g.pc == CODE + len(code) and g.ccr & 0xFF == 0xDF,
                  f'{mn} form {k} got {e.read(0x0FE180, n).hex()}')
    # G 로드·스토어: GPAGE:주소
    for gp, addr in ((0x0F, 0xA123), (0x13, 0xF040), (0x10, 0x0040), (0x7F, 0xC010)):
        gaddr = gp << 16 | addr
        saved = e.read(gaddr, 2)
        e.wg(gaddr, 0x87)
        e.wg(gaddr + 1, 0x65)
        for mn, op, kind in (('GLDAA', 0xB6, 'a'), ('GLDAB', 0xF6, 'b'), ('GLDD', 0xFC, 'd'), ('GLDX', 0xFE, 'x'),
                             ('GLDY', 0xFD, 'y')):
            g = run([0x18, op, addr >> 8, addr & 0xFF], gpage=gp, ccr=0xD7)
            v = {'a': g.a, 'b': g.b, 'd': g.a << 8 | g.b, 'x': g.x, 'y': g.y}[kind]
            ev = 0x87 if kind in 'ab' else 0x8765
            check(mn, v == ev and g.ccr & 0xFF == ccr_of(0xD7, 1, 0, 0), f'{mn} {gaddr:06X} got {v:X}')
        e.write(gaddr, saved)                 # 시험용으로 바꾼 Flash 바이트를 되돌린다
        if gp in (0x10, 0x7F):
            continue                          # D-Flash, P-Flash 는 CPU 가 쓸 수 없다
        for mn, op, regs, data in (('GSTAA', 0x7A, {'a': 0x5A}, [0x5A]), ('GSTAB', 0x7B, {'b': 0x00}, [0x00]),
                                   ('GSTD', 0x7C, {'a': 0x80, 'b': 0x01}, [0x80, 0x01]), ('GSTX', 0x7E, {'x': 0x1234}, [0x12, 0x34]),
                                   ('GSTY', 0x7D, {'y': 0xFFFF}, [0xFF, 0xFF])):
            g = run([0x18, op, addr >> 8, addr & 0xFF], gpage=gp, ccr=0xD1, **regs)
            r = int.from_bytes(bytes(data), 'big')
            wbits = 8 * len(data)
            check(mn, list(e.read(gaddr, len(data))) == data and g.ccr & 0xFF == ccr_of(0xD1, bt(r, wbits - 1), r == 0, 0),
                  f'{mn} {gaddr:06X}')
    # NOP, JMP
    check('NOP', run([0xA7], ccr=0xDF).pc == CODE + 1, 'NOP')
    check('JMP', run([0x06, 0x23, 0x45]).pc == 0x2345, 'JMP ext')


def main():
    groups = [test_8bit_binary, test_8bit_unary, test_16bit_binary, test_16bit_unary, test_muldiv, test_transfer,
              test_branches, test_stack_and_moves]
    for t in groups:
        before = sum(p + f for p, f in results.values())
        t()
        after = sum(p + f for p, f in results.values())
        if not QUIET:
            print(f'{t.__name__}: {after - before} cases', flush=True)
    total = sum(p + f for p, f in results.values())
    fails = {k: v[1] for k, v in results.items() if v[1]}
    print(f'mnemonics tested {len(results)}, cases {total}, failed cases {sum(fails.values())} in {len(fails)} mnemonics')
    for k in sorted(fails):
        print(f'  FAIL {k}: {fails[k]}/{sum(results[k])}  e.g. {examples[k]}')
    # 원본 니모닉 대비 범위
    import csv
    used = {r['mnemonic'] for r in csv.DictReader(open(Path(__file__).resolve().parents[2] / 'build/emu/static_check.csv'))}
    covered = used & set(results)
    missing = sorted(used - set(results))
    print(f'firmware mnemonics covered {len(covered)}/{len(used)}; not covered: {" ".join(missing)}')
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
