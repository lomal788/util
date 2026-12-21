"""legacy CanCore 검증 경로를 에뮬레이터로 대조한다.

  python -E -P tools/emu/verify_legacy_cancore.py [--quick]

legacy/code/CanCore/verify.py 는 C 모델 DLL(spas_core 등)과 legacy 해석기(legacy/code/CanCore/cpu.py)를 같은 입력으로
비교한다. 여기서는 C 모델 DLL 자리에 에뮬레이터를 넣는다. 시나리오 생성기와 판정은 verify.py 그대로 쓰고,
판정(assert)만 멈추지 않고 세도록 바꿔 실행한다(파일은 바꾸지 않고 AST 로 바꿔 실행). 마지막 verify_network.py 실행은 뺀다.

에뮬레이터 쪽 실행 규칙은 legacy cpu.run 과 맞춘다.
- 로컬 메모리 0000–3FFF 를 넣는다(RPAGE FD, EPAGE FE, DIRECT 10). legacy 는 G 명령의 주소를 64KiB 평면에 두므로
  m[A000:C000] 은 RAM 0F:A000–0F:BFFF 로 넣고 되읽는다. Flash 고정 창(4000–7FFF, C000–FFFF)을 시나리오가 바꾸면 그 바이트만 Flash 에 넣고 되돌린다.
- CALL F0:83B6, F0:85EF, E5:8CB2/8D03/8D55/8DA7 은 실행하지 않고 (대상, 스택 9바이트)를 기록한다. F0:BC28 은 B·스택 첫 바이트를 기록,
  F6:9A74/92EF/98B3 은 대상을 기록하고 D=accept, F8:80D2/80DD 는 건너뛴다. F9:A610 은 기록하고 실제로 실행한다(legacy 는 별도 모델로 계산).
- BGND 는 주소를 기록하고 다음 명령으로 간다(BDM 이 꺼진 실차 동작과 같다). 최상위 RTC/RTI 에서 끝내고 그 직전의 D 를 돌려준다.
  FF:CFD2/CFE4 의 대기 루프에서 1, STOP 에서 2 를 돌려준다.
- 그 밖의 명령, JSR(부동소수 라이브러리 포함), 주변장치 레지스터는 에뮬레이터가 실제로 처리한다. legacy 는 주변장치를 정적 메모리로 본다.
판정 실패는 메모리 차이 위치로 나눈다: 레지스터(0000–07FF), RAM, 그 밖.
"""
import ast
import collections
import ctypes as C
import importlib.util
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import ROOT, Emu, HALT  # noqa: E402

LEG = ROOT / 'legacy/code/CanCore'
sys.path.insert(0, str(LEG))
P = (ROOT / 'org/P-Flash.bin').read_bytes()
FD_COPY, FF_COPY = P[0x54000:0x58000], P[0x5C000:0x60000]

PAGE = {0x9E88: 0xF4, 0xA623: 0xF4, 0x9333: 0xF9, 0x969A: 0xF9, 0xA99A: 0xF9, 0xA610: 0xF9,
        0x82E8: 0xF7, 0x82F9: 0xF7, 0x81B6: 0xF7, 0x89C2: 0xE5}
SKIP_LOG9 = {0xF083B6, 0xF085EF, 0xE58CB2, 0xE58D03, 0xE58D55, 0xE58DA7}
ACCEPT = {0xF69A74, 0xF692EF, 0xF698B3}
IGNORE = {0xF880D2, 0xF880DD}

e = Emu()
stats = collections.Counter()


def page_of(pc):
    if pc in PAGE:
        return PAGE[pc]
    return 0xFF if pc >= 0xC000 else 0xFD


PORT_DATA = (0x000, 0x001, 0x004, 0x005, 0x008, 0x032, 0x240, 0x248, 0x250, 0x258, 0x260, 0x268,
             0x270, 0x271, 0x368, 0x370, 0x378)
PAGE_REGS = (0x10, 0x11, 0x15, 0x16, 0x17)   # GPAGE DIRECT PPAGE RPAGE EPAGE: 하네스가 정한다


def seed(m):
    e.reset()
    e.write(0x000000, m[0x0000:0x0800])
    # legacy 는 TCNT 를 정적 메모리로 본다: 타이머를 멈춘다(TSCR1.TEN=0). 코드가 TSCR1 을 바꾸지 않으면 되돌린다.
    e.wg(0x46, m[0x46] & 0x7F)
    # legacy 는 포트 데이터 레지스터도 정적 메모리로 읽는다: 입력 핀 값을 그 바이트로 준다
    for a in PORT_DATA:
        e.port_input(a, 0xFF, m[a])
    e.write(0x13F800, m[0x0800:0x1000])
    e.write(0x0FD000, m[0x1000:0x2000])
    e.write(0x0FE000, m[0x2000:0x4000])
    e.write(0x0FA000, m[0xA000:0xC000])
    patched = []
    for base, copy, g in ((0x4000, FD_COPY, 0x7F4000), (0xC000, FF_COPY, 0x7FC000)):
        cur = m[base:base + 0x4000]
        if cur != copy:
            for i in range(0x4000):
                if cur[i] != copy[i]:
                    e.wg(g + i, cur[i])
                    patched.append((g + i, copy[i]))
    return patched


def unseed(m, patched):
    loc = e.read(0, 0x800) + e.read(0x13F800, 0x800) + e.read(0x0FD000, 0x1000) + e.read(0x0FE000, 0x2000)
    tscr1 = m[0x46]
    pages = {a: m[a] for a in PAGE_REGS}
    m[0:0x4000] = loc
    if m[0x46] == tscr1 & 0x7F:
        m[0x46] = tscr1
    for a, v in pages.items():
        m[a] = v
    m[0xA000:0xC000] = e.read(0x0FA000, 0x2000)
    for g, v in patched:
        e.wg(g, v)


def local_word(a):
    return e.rg(e.l2g(a)) << 8 | e.rg(e.l2g((a + 1) & 0xFFFF))


def run(pg, pc, *, d=0, sp=0x3FE0, accept=1, limit=2_000_000):
    """legacy cpu.run 규칙으로 실행. (반환값, 이벤트 목록, 멈춘 이유)"""
    r = e.regs()
    r.ppage, r.pc, r.a, r.b, r.x, r.y, r.sp, r.ccr = pg, pc, d >> 8, d & 0xFF, 0, 0, sp, 0xD0
    r.rpage, r.epage, r.direct = 0xFD, 0xFE, 0x10
    r.gpage = 0x0F
    e.set_regs(r)
    events = []
    for _ in range(limit):
        r = e.regs()
        g = e.l2g(r.pc)
        op = e.rg(g)
        if op == 0x00:                      # BGND: 기록하고 넘어간다
            events.append(r.pc)
            r.pc = (r.pc + 1) & 0xFFFF
            e.set_regs(r)
            continue
        if op == 0x18 and e.rg(g + 1) == 0x3E:
            return 2, events, 'stop'
        if op == 0x20 and r.ppage in (0xFF, 0xFD) and r.pc in (0xCFD2, 0xCFE4) and g >= 0x7FC000:
            return 1, events, 'idle'
        top_ret = op in (0x0A, 0x0B) and r.sp >= sp
        dpre, sp0 = r.a << 8 | r.b, r.sp
        if e.step() == HALT:
            return -1, events, e.halt_reason()
        if top_ret:
            return dpre, events, 'ret'      # legacy 처럼 복귀 명령 직전의 D (RTI 가 스택에서 꺼낸 D 가 아니다)
        if op in (0x4A, 0x4B):
            n = e.regs()
            call = n.ppage << 16 | n.pc
            if call in SKIP_LOG9 | ACCEPT | IGNORE or call == 0xF0BC28:
                ret_pg = e.rg(e.l2g(n.sp))
                ret_pc = local_word((n.sp + 1) & 0xFFFF)
                n.sp, n.pc, n.ppage = sp0, ret_pc, ret_pg
                if call in SKIP_LOG9:
                    events.append((call & 0xFFFF).to_bytes(2, 'big')
                                  + bytes(e.rg(e.l2g((sp0 + i) & 0xFFFF)) for i in range(9)))
                elif call == 0xF0BC28:
                    events.append((dpre & 0xFF) * 256 + e.rg(e.l2g(sp0)))
                elif call in ACCEPT:
                    events.append(call & 0xFFFF)
                    n.a, n.b = accept >> 8, accept & 0xFF
                e.set_regs(n)
            elif call == 0xF9A610:
                events.append(0xA610)
    return -1, events, 'limit'


def caller_sp(default):
    f = sys._getframe(2)
    while f is not None:
        if f.f_code.co_name == 'compare_link':
            return 0x3F80
        f = f.f_back
    return default


def emu_call(m, pg, pc, d, sp, accept, extra=None):
    if sp != 0x3FF0:
        sp = caller_sp(sp)
    patched = seed(m)
    if extra:
        extra()
    res, events, why = run(pg, pc, d=d, sp=sp, accept=accept)
    unseed(m, patched)
    stats['run:' + why] += 1
    return res, events


def fill_log(t, events):
    k = 0
    for v in events:
        if isinstance(v, int) and k < 8:
            t[k] = v & 0xFFFF
            k += 1


class Fn:
    """ctypes 함수처럼 argtypes/restype 를 받아 두는 호출 객체"""

    def __init__(self, f):
        self.f = f

    def __call__(self, *a):
        return self.f(*a)


class FakeLib:
    """legacy C 모델 DLL 의 함수들을 에뮬레이터로 대신한다."""

    def __init__(self):
        self.spas_core = Fn(self.core)
        self.spas_echo_route = Fn(self.router)
        self.spas_tx_912 = Fn(self.tx912)
        self.spas_rx_914 = Fn(self.rx914)
        self.control_from_ram = Fn(self.control)

    @staticmethod
    def mem(b):
        return memoryview(b).cast('B')

    def core(self, b, n, pc, arg, accept, t):
        m = bytearray(bytes(b))
        pg = page_of(pc)
        d, extra = arg, None
        sp = 0x3FF0 if pc in (0xA610, 0x81B6) else 0x3FE0
        keep = None
        if pc == 0x9333:
            d = 0x16E3
            stackbytes = bytes([arg & 0xFF, 106, 168, 107, 40])

            def extra():
                for i, v in enumerate(stackbytes):
                    e.wg(e.l2g(sp + 3 + i), v)
        if pc == 0x9E88:
            keep = m[0xBB48:0xBB4A]
            m[0xBB48], m[0xBB49] = arg >> 8 & 0xFF, arg & 0xFF
        res, events = emu_call(m, pg, pc, d, sp, accept, extra)
        if keep is not None:
            m[0xBB48:0xBB4A] = keep
        for i in range(8):
            t[i] = 0
        fill_log(t, events)
        C.memmove(b, bytes(m), len(m))
        if res == -1:
            return -1
        return res & 0xFF if pc in (0x4514, 0x4A47, 0x4A43, 0xA623) else res

    def router(self, b, n, record, option, table):
        m = bytearray(bytes(b))

        def extra():
            e.wg(e.l2g(0x3FE3), option)
        res, events = emu_call(m, 0xE5, 0x89C2, record, 0x3FE0, 1, extra)
        C.memmove(b, bytes(m), len(m))
        rows = [v for v in events if isinstance(v, bytes)]
        for j, row in enumerate(rows[:6]):
            for k in range(11):
                table[j][k] = row[k]
        return len(rows)

    def tx912(self, b, n):
        m = bytearray(bytes(b))
        res, events = emu_call(m, 0xF4, 0x9E88, 0, 0x3FE0, 0)
        C.memmove(b, bytes(m), len(m))
        return res & 0xFF if res >= 0 else -1

    def rx914(self, b, n, t):
        m = bytearray(bytes(b))
        res, events = emu_call(m, 0xFD, 0x4207, 0, 0x3FE0, 0)
        for i in range(8):
            t[i] = 0
        fill_log(t, events)
        C.memmove(b, bytes(m), len(m))
        return res & 0xFF if res >= 0 else -1

    def control(self, b, p):
        m = bytearray(bytes(b))
        res, events = emu_call(m, 0xF7, 0x81B6, 0, 0x3FF0, 0)
        C.memmove(b, bytes(m), len(m))
        return res & 0xFFFF if res >= 0 else 0xFFFF


# ---------------------------------------------------------------- 판정 세기

soft_lines = collections.Counter()
soft_fail = collections.Counter()
diff_kinds = collections.Counter()
by_pc = collections.defaultdict(lambda: [0, 0])
first = {}


def classify(ref, m):
    kinds = set()
    addrs = []
    for j in range(0x10000):
        if 0x3E00 <= j < 0x4000:
            continue
        if ref[j] != m[j]:
            addrs.append(j)
            kinds.add('reg' if j < 0x800 else 'ram' if j < 0x4000 or 0xA000 <= j < 0xC000 else 'other')
    return kinds, addrs


MEM_LINES = {42, 169, 196}          # verify.py 의 메모리 비교 판정 줄
# ROM(legacy 해석기) 과 직접 비교하는 판정: 메모리, 이벤트, 반환값(D)
ROM_LINES = {42, 45, 46, 47, 168, 169, 195, 196, 199}
# 나머지는 legacy C 모델의 반환값 규약(예: rx914 → 10, 9E88 → 1)이나 시나리오 기대값을 보는 판정이다.
# 에뮬레이터는 ROM 의 D 를 돌려주므로 반환값 규약 판정은 대상이 아니고, CAN 송신 버퍼(0170–017F)를 평면 메모리로 읽는 판정도
# MSCAN 모델(TBSEL 로 고른 버퍼)과 맞지 않는다. 참고로 세기만 한다.
mem_total = collections.Counter()
mem_relaxed = collections.Counter()  # 레지스터 영역(0000-07FF)을 빼면 같은 것
reg_addrs = collections.Counter()


def reg_name(a):
    if 0x40 <= a < 0x80:
        return 'ECT'
    if 0x140 <= a < 0x180:
        return 'MSCAN0'
    if 0x2C0 <= a < 0x300:
        return 'ATD'
    if 0x300 <= a < 0x330:
        return 'PWM'
    if 0x340 <= a < 0x370:
        return 'PIT'
    if a < 0x40 or 0x240 <= a < 0x280:
        return 'PORT'
    return f'REG{a:03X}'


def _soft(ok, line):
    soft_lines[line] += 1
    f = sys._getframe(1)
    pc = f.f_locals.get('pc')
    fn = f.f_code.co_name
    key = f'{fn}:{pc:04X}' if isinstance(pc, int) else f'{fn}:line{line}'
    in_fn = fn in ('check', 'compare_link')
    if line in MEM_LINES and in_fn:
        mem_total[key] += 1
        if ok:
            mem_relaxed[key] += 1
    if not ok:
        soft_fail[line] += 1
        detail = ''
        if in_fn and 'ref' in f.f_locals and 'm' in f.f_locals:
            kinds, addrs = classify(f.f_locals['ref'], f.f_locals['m'])
            for k in kinds:
                diff_kinds[k] += 1
            if line in MEM_LINES and kinds <= {'reg'}:
                mem_relaxed[key] += 1
                for a in addrs:
                    reg_addrs[reg_name(a)] += 1
            detail = ' diff ' + ','.join(sorted(kinds)) + ' ' + ' '.join(
                f'{a:04X}:{f.f_locals["ref"][a]:02X}/{f.f_locals["m"][a]:02X}' for a in addrs[:8])
        if line == 48 and 'events' in f.f_locals and 't' in f.f_locals:
            ev = [hex(v) if isinstance(v, int) else v.hex() for v in f.f_locals['events']]
            detail += f' legacy events {ev} emu {[hex(v) for v in f.f_locals["t"] if v]}'
        first.setdefault((key, line), detail)
    return ok


class Softify(ast.NodeTransformer):
    def visit_Assert(self, node):
        call = ast.Expr(ast.Call(ast.Name('_soft', ast.Load()), [node.test, ast.Constant(node.lineno)], []))
        return ast.copy_location(call, node)

    def visit_Expr(self, node):
        # runpy.run_path(verify_network.py) 는 뺀다
        if isinstance(node.value, ast.Call) and getattr(node.value.func, 'attr', '') == 'run_path':
            return ast.Pass()
        return node


case_ok = collections.Counter()
case_all = collections.Counter()


def main():
    src = (LEG / 'verify.py').read_text(encoding='utf-8')
    if '--quick' in sys.argv:
        src = src.replace('range(2048)', 'range(64)').replace('range(4096)', 'range(128)').replace('range(512)', 'range(32)')
    tree = Softify().visit(ast.parse(src))
    ast.fix_missing_locations(tree)
    code = compile(tree, str(LEG / 'verify.py'), 'exec')
    fake = FakeLib()
    real_cdll = C.CDLL
    C.CDLL = lambda *a, **k: fake
    g = {'__name__': '__verify__', '__file__': str(LEG / 'verify.py'), '_soft': _soft}
    sys.argv = [sys.argv[0], 'fake.dll']
    try:
        exec(code, g)
    finally:
        C.CDLL = real_cdll
    total = sum(soft_lines.values())
    fails = sum(soft_fail.values())
    print(f'\nlegacy CanCore verify.py vs emulator: assertions {total}, failed {fails}')
    print('  runs: ' + ', '.join(f'{k} {v}' for k, v in sorted(stats.items())))
    mt, mr = sum(mem_total.values()), sum(mem_relaxed.values())
    print(f'  memory comparisons {mt}: match excluding registers 0000-07FF {mr}')
    print('    by PC: ' + ', '.join(f'{k} {mem_relaxed[k]}/{v}' for k, v in sorted(mem_total.items())))
    print('    register differences by block: ' + ', '.join(f'{k} {v}' for k, v in reg_addrs.most_common()))
    ev = {k: v for k, v in soft_lines.items() if k in ROM_LINES - MEM_LINES}
    print(f'  ROM comparisons of events and return values {sum(ev.values())}, failed {sum(soft_fail[k] for k in ev)}'
          + ''.join(f'; line {k} {soft_fail[k]}/{v}' for k, v in sorted(ev.items()) if soft_fail[k]))
    other = {k: v for k, v in soft_lines.items() if k not in ROM_LINES}
    print(f'  legacy C model conventions and scenario expectations (reference only) {sum(other.values())}, '
          f'failed {sum(soft_fail[k] for k in other)}')
    if fails and '-v' in sys.argv:
        print('  failed assertion lines: ' + ', '.join(f'line {k}: {v}/{soft_lines[k]}' for k, v in sorted(soft_fail.items())))
        print('  memory difference kinds in failed comparisons: ' + ', '.join(f'{k} {v}' for k, v in diff_kinds.items()))
        for (key, line), detail in list(first.items())[:40]:
            print(f'  first fail {key} line {line}:{detail}')
    rom_fail = sum(soft_fail[k] for k in ROM_LINES - MEM_LINES) + (mt - mr)
    return 1 if rom_fail else 0


if __name__ == '__main__':
    sys.exit(main())
