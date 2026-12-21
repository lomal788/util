"""에뮬레이터를 원본 리셋부터 main 까지 돌리고, legacy Boot 검증 경로와 같은 입력으로 대조한다.

  python tools/emu/verify_legacy_boot.py

A. 리셋 → main(F9:8D04): 전체 에뮬레이션(주변장치 모델 포함). 도달 여부, 명령 수, 시작 코드의 RAM 복사 결과.
B. legacy/code/Boot/verify.py 의 경로를 legacy/code/Boot/cpu.py 와 에뮬레이터에 같은 조건으로 넣어 비교한다.
   legacy 해석기의 조건을 그대로 맞춘다.
   - 64 KiB 로컬 메모리를 난수(시드 C483)로 채우고 Flash 고정 페이지를 복사한 base 에서 시작한다.
     에뮬레이터에는 로컬 0000–3FFF(레지스터, EEE 창, RAM)를 그대로 넣는다(RPAGE FD, EPAGE FE).
   - CALL 은 외부 호출로 보고 실행하지 않으며 D 를 0(또는 returns 값)으로 돌려준다. JSR 은 실행한다.
   - JSR E83B/D017, 인덱스 JSR, EADD 의 인덱스 JMP, 최상위 RTS/RTC/RTI, stop 주소에서 멈춘다.
   - legacy 는 TCNT 를 고정값으로 보므로 스케줄러 경로에서는 에뮬레이터의 TCNT 를 멈춘다(TSCR1.TEN=0).
   비교 범위는 legacy verify.py 가 C 와 비교한 범위와 같다. 범위 밖의 RAM 차이도 경로별 주소로 보고한다.
   (스택 꼭대기 3FFC–3FFF 차이는 예상된 것이다: 에뮬레이터는 CALL 의 복귀 프레임을 실제로 쌓고, legacy 는 쌓지 않는다.)
"""
import hashlib
import importlib.util
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import ROOT, Emu, Regs, HALT  # noqa: E402

spec = importlib.util.spec_from_file_location('legacy_boot_cpu', ROOT / 'legacy/code/Boot/cpu.py')
lcpu = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lcpu)
lrun, word, put = lcpu.run, lcpu.word, lcpu.put

P = (ROOT / 'org/P-Flash.bin').read_bytes()
assert hashlib.sha256(P).hexdigest() == '2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'


class Stop(Exception):
    pass


def seed(e, m, direct):
    """legacy 로컬 메모리 0000–3FFF 를 에뮬레이터에 넣는다."""
    e.reset()
    e.write(0x000000, m[0x0000:0x0800])
    e.write(0x13F800, m[0x0800:0x1000])
    e.write(0x0FD000, m[0x1000:0x2000])
    e.write(0x0FE000, m[0x2000:0x4000])
    r = e.regs()
    r.rpage, r.epage, r.gpage, r.direct = 0xFD, 0xFE, m[0x10], direct
    e.set_regs(r)


def dump(e):
    """에뮬레이터의 로컬 0000–3FFF (RPAGE FD, EPAGE FE)"""
    return e.read(0, 0x800) + e.read(0x13F800, 0x800) + e.read(0x0FD000, 0x1000) + e.read(0x0FE000, 0x2000)


def run_emu(e, page, pc, *, d=0, sp=0x4000, stop=(), returns=None, limit=3_000_000):
    """legacy cpu.run 과 같은 조건으로 실행. (멈춘 곳 또는 도착지, D, 호출 목록, SP)"""
    returns = returns or {}
    r = e.regs()
    r.ppage, r.pc, r.a, r.b, r.x, r.y, r.sp, r.ccr = page, pc, d >> 8, d & 0xFF, 0, 0, sp, 0xD0
    e.set_regs(r)
    calls, depth = [], 0

    def D():
        q = e.regs()
        return q.a << 8 | q.b

    for step in range(limit):
        r = e.regs()
        loc = r.pc
        if step and loc in stop:
            return loc, D(), calls, r.sp
        g = e.l2g(loc)
        op = e.rg(g)
        if op in (0x4A, 0x4B):                      # CALL: 외부 호출로 처리
            e.step()
            q = e.regs()
            key = q.ppage << 16 | q.pc
            calls.append(key)
            ret_page = e.rg(e.l2g(q.sp))
            ret = e.rg(e.l2g(q.sp + 1)) << 8 | e.rg(e.l2g(q.sp + 2))
            v = returns.get(key, 0)
            q.sp, q.pc, q.ppage, q.a, q.b = q.sp + 3, ret, ret_page, v >> 8, v & 0xFF
            e.set_regs(q)
            continue
        if op == 0x16:                              # JSR ext
            t = e.rg(g + 1) << 8 | e.rg(g + 2)
            calls.append(t)
            if t in (0xE83B, 0xD017):
                return t, D(), calls, r.sp
            depth += 1
        elif op == 0x15:                            # JSR idx: 도착지 반환
            e.step()
            return e.regs().pc, D(), calls, r.sp
        elif op == 0x05 and loc == 0xEADD:
            e.step()
            return e.regs().pc, D(), calls, r.sp
        elif op in (0x07, 0x17):
            depth += 1
        elif op == 0x3D:
            if not depth:
                return loc, D(), calls, r.sp
            depth -= 1
        elif op in (0x0A, 0x0B) and not depth:
            return loc, D(), calls, r.sp
        if e.step() == HALT:
            raise Stop(f'emu halt at {g:06X}: {e.halt_reason()}')
    raise Stop(f'limit at {e.gpc():06X}')


def diff(a, b, ranges):
    return sum(1 for lo, hi in ranges for i in range(lo, hi) if a[i] != b[i])


OUTSIDE = {}


def outside(name, a, b, ranges):
    """비교 범위 밖의 차이: 경로별 주소 집합"""
    s = OUTSIDE.setdefault(name, set())
    for lo, hi in ranges:
        s.update(i for i in range(lo, hi) if a[i] != b[i])


class Tally:
    def __init__(self):
        self.rows = []

    def add(self, name, ok, total, note=''):
        self.rows.append((name, ok, total, note))
        print(f'  {name}: {ok}/{total} {note}', flush=True)


def part_a():
    print('A. reset -> main (F9:8D04), full emulation')
    e = Emu()
    main = 0x7E4D04
    n = 0
    while e.gpc() != main and n < 5_000_000:
        if e.step() == HALT:
            print('  halt:', e.halt_reason())
            return None
        n += 1
    r = e.regs()
    reached = e.gpc() == main
    print(f'  reached={reached} instructions={e.insns()} cycles={e.cycles()} '
          f'SP={r.sp:04X} PPAGE={r.ppage:02X} RPAGE={r.rpage:02X} EPAGE={r.epage:02X} GPAGE={r.gpage:02X} DIRECT={r.direct:02X}')
    fd = lambda a: 0x54000 + (a - 0x4000)  # noqa: E731  FD 고정 페이지 파일 오프셋
    c1 = e.read(0x0FD034, 0x53FB - 0x50E7) == P[fd(0x50E7):fd(0x53FB)]
    c2 = e.read(0x0FA000, 0x5435 - 0x53FB) == P[fd(0x53FB):fd(0x5435)]
    print(f'  CF3D copy FD:50E7-53FA -> 0F:D034 ({0x53FB - 0x50E7} bytes): {"match" if c1 else "MISMATCH"}')
    print(f'  CF3D copy FD:53FB-5434 -> 0F:A000 ({0x5435 - 0x53FB} bytes): {"match" if c2 else "MISMATCH"}')
    return reached and c1 and c2, e.insns(), e.cycles()


def part_b():
    print('B. legacy Boot verify paths (legacy cpu.py vs emulator, same inputs)')
    t = Tally()
    rng = random.Random(0xC483)
    base = bytearray(rng.randbytes(65536))
    base[0x4000:0x8000] = P[0x54000:0x58000]
    base[0xC000:] = P[0x5C000:]
    e = Emu()

    # 1. 리셋 벡터 -> E83B
    m = base[:]
    seed(e, m, 0)
    dest, _, _, sp = lrun(P, 255, word(m, 0xFFFE), m)
    de, _, _, spe = run_emu(e, 255, word(base, 0xFFFE))
    em = dump(e)
    nd = diff(m, em, [(0x1000, 0x3FE0)])
    outside('reset', m, em, [(0x3FE0, 0x4000)])
    t.add('reset -> E83B (dest, SP, RAM 1000-3FDF)', int(dest == de and sp == spe and nd == 0), 1,
          f'dest {dest:04X}/{de:04X} sp {sp:04X}/{spe:04X} ram diff {nd}')

    # 2. E83B 진입 판정 27가지
    ok = 0
    for status in (0, 64, 255):
        for tag in (0, 0xA5A5, 0xA500):
            for decision in (0, 1, 255):
                m = base[:]
                m[0x37] = status
                put(m, 0x1000, tag)
                seed(e, m, 0)
                _, value, _, _ = lrun(P, 254, 0x8953, m)
                _, ve, _, _ = run_emu(e, 254, 0x8953)
                rets = {0xFE8953: value, 0xFE8BF2: decision}
                dest, _, _, _ = lrun(P, 255, 0xE83B, m, stop={0xE870}, returns=rets)
                de, _, _, _ = run_emu(e, 255, 0xE83B, stop={0xE870}, returns=rets)
                em = dump(e)
                good = value == ve and dest == de and diff(m, em, [(0x1000, 0x1005), (0x21EE, 0x21EF), (0x2283, 0x2284)]) == 0
                outside('E83B', m, em, [(0x1005, 0x21EE), (0x21EF, 0x2283), (0x2284, 0x4000)])
                ok += good
    t.add('E83B entry decisions (8953 value, dest, RAM)', ok, 27)

    # 3. CDD1 -> D017 (RAM 오류 없음)
    m = base[:]
    m[0x37] = 8
    seed(e, m, 0)
    extra = bytearray(58)
    dest, _, calls, sp = lrun(P, 255, 0xCDD1, m, extra=extra, inject=0)
    de, _, ce, spe = run_emu(e, 255, 0xCDD1)
    em = dump(e)
    nd = diff(m, em, [(0x1000, 0x3FF0)])
    gx = e.read(0x0FA000, 58)
    good = (dest, sp, calls.count(0x418D)) == (de, spe, ce.count(0x418D)) and nd == 0 and gx == bytes(extra) \
        and em[0x1006] == m[0x1006]
    t.add('CDD1 -> D017 (dest, SP, 418D calls, RAM 1000-3FEF, 0F:A000 copy)', int(good), 1,
          f'dest {dest:04X}/{de:04X} 418D {calls.count(0x418D)}/{ce.count(0x418D)} ram diff {nd} '
          f'A000 copy {"match" if gx == bytes(extra) else "differ"}')

    # 4. D017 -> main 호출
    _, _, calls, _ = lrun(P, 255, 0xD017, m)
    _, _, ce, _ = run_emu(e, 255, 0xD017)
    t.add('D017 -> CALL F9:8D04', int(calls == ce == [0xF98D04]), 1, f'{[hex(c) for c in ce]}')

    # 5. 초기화 연쇄 8F0F 24가지
    ok = 0
    for sig in (0, 0xC3A5):
        for tag in (0, 0x82E1, 0x281E, 0xC814):
            for diag in (0, 2, 255):
                m = base[:]
                put(m, 0x100A, sig)
                put(m, 0x100C, tag)
                seed(e, m, 0x10)
                _, _, ev, _ = lrun(P, 249, 0x8F0F, m, returns={0xF0BD6A: diag})
                _, _, ee, _ = run_emu(e, 249, 0x8F0F, returns={0xF0BD6A: diag})
                em = dump(e)
                ok += ev == ee and diff(m, em, [(0x100A, 0x100E), (0x3559, 0x355C)]) == 0
                outside('8F0F', m, em, [(0x1000, 0x100A), (0x100E, 0x3559), (0x355C, 0x4000)])
    t.add('init chain 8F0F (call order, RAM)', ok, 24)

    # 6. 작업 슬롯 진입 20개
    ok = 0
    for slot in range(21):
        if slot == 19:
            continue
        entry = 0x8FC4 if slot == 20 else word(base, 0x7C45 + 4 * slot)
        m = base[:]
        seed(e, m, 0x10)
        ev = lrun(P, 249, entry, m)[2]
        ee = run_emu(e, 249, entry)[2]
        ok += ev == ee
        outside('jobs', m, dump(e), [(0x1000, 0x4000)])
    t.add('scheduler job entries (call order)', ok, 20)

    # 7. 타이머 시작 8D04 -> 8D28, 스케줄러 폴링 8D28 5000회
    ok_t = n_t = ok_s = 0
    slots = set()
    srng = random.Random(1)
    for i in range(5000):
        if i % 50 == 0:
            m = base[:]
            m[0x1006] = i % 3
            m[0x3550:0x3557] = bytes([srng.randrange(4)] + [srng.randrange(8) for _ in range(3)] +
                                     [srng.randrange(256) for _ in range(3)])
            if i == 0:
                m[0x3550:0x3557] = bytes(7)
            put(m, 0x1320, srng.choice([0, 1, 65533, 65534, 65535]))
            put(m, 68, srng.choice((0, 1, 65535, 65000)))
            seed(e, m, 0x10)
            lrun(P, 249, 0x8D04, m, stop={0x8D28})
            run_emu(e, 249, 0x8D04, stop={0x8D28})
            em = dump(e)
            n_t += 1
            ok_t += diff(m, em, [(0x46, 0x6F), (0x1006, 0x1007)]) == 0
        ref = word(m, 0x3557)
        count = (ref - srng.choice([0, 1, 2499, 2500, 2501, 65535, srng.randrange(65536)])) & 65535
        if i < 20:
            count = ref
        put(m, 68, count)
        pre = m[:]
        _, _, ev, _ = lrun(P, 249, 0x8D28, m, d=ref, stop={0x8D28})
        seed(e, pre, 0x10)
        e.wg(0x46, pre[0x46] & 0x7F)                 # TCNT 고정(legacy 조건)
        e.wg(0x44, pre[0x44])
        e.wg(0x45, pre[0x45])
        _, _, ee, _ = run_emu(e, 249, 0x8D28, d=ref, stop={0x8D28})
        em = dump(e)
        good = ev == ee and diff(m, em, [(0x1006, 0x1007), (0x1320, 0x1322), (0x354C, 0x3559)]) == 0
        ok_s += good
        if good and ev:
            slots.add(ev[-1])
        m = bytearray(m)
    t.add('timer start 8D04 -> 8D28 (TSCR/PTPSR etc. 0046-006E, RAM 1006)', ok_t, n_t)
    t.add('scheduler poll 8D28 (call order, RAM 1006 1320 354C-3558)', ok_s, 5000, f'distinct slots {len(slots)}')

    # 8. 초음파 스캔 8E09 반복
    m = base[:]
    m[0x3559:0x355C] = bytes(3)
    ok = n = 0
    for _ in range(400):
        pre = m[:]
        _, v, _, _ = lrun(P, 249, 0x8E09, m)
        seed(e, pre, 0x10)
        _, ve, _, _ = run_emu(e, 249, 0x8E09)
        em = dump(e)
        n += 1
        ok += (v & 255) == (ve & 255) and em[0x3559:0x355C] == m[0x3559:0x355C]
        if v & 255:
            break
    t.add('scan 8E09 steps (return, RAM 3559-355B)', ok, n)

    # 9. 벡터 스텁 116개 -> 공통 처리기 도착지
    ok = n = 0
    for i in range(16, 248, 2):
        stub = word(base, 0xFF00 + i)
        m = base[:]
        seed(e, m, 0)
        dest = lrun(P, 255, stub, m)[0]
        de = run_emu(e, 255, stub)[0]
        n += 1
        ok += dest == de
    t.add('vector stubs -> handler (dest)', ok, n)

    for k, v in OUTSIDE.items():
        if v:
            print(f'  outside compare ranges, {k}: {len(v)} addresses ' + ' '.join(f'{a:04X}' for a in sorted(v)[:24]))
    return t


def main():
    a = part_a()
    t = part_b()
    paths = len(t.rows)
    full = sum(1 for _, ok, tot, _ in t.rows if ok == tot)
    cases = sum(tot for _, _, tot, _ in t.rows)
    oks = sum(ok for _, ok, _, _ in t.rows)
    print(f'summary: main reached+RAM copies {"OK" if a and a[0] else "FAIL"}; '
          f'legacy paths {full}/{paths} fully matching, cases {oks}/{cases}')


if __name__ == '__main__':
    main()
