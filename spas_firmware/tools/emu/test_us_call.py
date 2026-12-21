"""초음파 에코 모델과 함수 단위 실행(emu_call, 메모리 기록, 대역) 시험.

  python -E -P tools/emu/test_us_call.py

1. 에코: 실제 입력만 넣는다. ATD 채널 0·2 = 2000(전원 전압), PE3 = High(SPAS 스위치 놓음), 8채널 에코.
   원본 코드가 스스로 모드 [15C1]/[15B6] = 9, 센서 상태 [1836] = 3 까지 가서 XIRQ 송신·측정을 돌린다.
   원본 ECT 처리(FF:C51D–CDCD)가 센서 레코드(0FD761 + 47h*r, 결과 +7 + 8n)에 쓴 첫 에코 거리·폭을 원본 공식과 비교한다.
   거리 = d >> 5 (d ≤ 0xC80) 또는 (d >> 6) + 50 (d ≤ 0x3340), d = TCNT 차 - 21. 폭 = TCNT 차 >> 3.
   스위치: PE3 를 8 샘플 이상 Low 로 두었다 놓으면 SPAS 켜짐(상태 [ECD1] 4) ↔ 꺼짐(1). ATD0 = 0 이면 센서 상태 [15C3]/[15B8] = 1(꺼짐).
2. emu_call: FUN_794374(E5:8374, [0FD836] == 3 이면 1)를 CALL 로 실행해 반환값과 메모리 기록을 본다.
3. 대역: FUN_79081a(E4:881A)를 실행하면서 FUN_7e4209(전원 상태 읽기)를 2 를 돌려주는 대역으로, FUN_7c3c28 을 기록만 하는 대역으로
   바꾼다. 원본대로면 [0FD5C6] 비트 0 이 서고 4 를 돌려주며, 7c3c28 을 B = 3D, 3C 로 두 번 부른다.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import Emu, CALL_RETURNED, Regs  # noqa: E402

FAILS = []


def check(name, ok, detail=''):
    print(f'  {"ok  " if ok else "FAIL"} {name} {detail}')
    if not ok:
        FAILS.append(name)


def code(delta):
    d = (delta - 21) & 0xFFFF
    if d <= 0xC80:
        return d >> 5
    if d <= 0x3340:
        return ((d >> 6) + 50) & 0xFF
    return 0xFF


def boot(ticks=300, pe3=True):
    e = Emu()
    e.reset()
    e.set_hang_reset(True)
    e.atd_set(0, 2000)                       # PAD00: [34FD] → 전원 상태 [34FB] = 2 (센서·스위치 허가)
    e.atd_set(2, 2000)                       # PAD02: [34FC] → 전압 상태 [34FA] = 2 ([15C6] 비트 0)
    e.port_input(0x0008, 0x08, 0x08 if pe3 else 0)   # PE3: SPAS(PAS) 스위치, 놓은 상태 High
    for _ in range(ticks):
        e.run_ticks(1, 5_000_000)
    return e


def results(e, ticks):
    """ECT 처리(FF:C51D–CDCD)가 센서 레코드(0FD761 + 47h*r, 결과 +7 + 8n)에 쓴 값: {(r, n, k): [값...]}"""
    w = {}
    for _ in range(ticks):
        e.mem_trace(True)
        e.run_ticks(1, 5_000_000)
        e.mem_trace(False)
        log, total = e.mem_log()
        assert total == len(log), 'mem log overflow'
        for a, pc, v, wr in log:
            if wr and 0x7FC51D <= pc <= 0x7FCDCD and 0x0FD761 <= a < 0x0FD836:
                r, off = divmod(a - 0x0FD761, 0x47)
                if off >= 7:
                    n, k = divmod(off - 7, 8)
                    w.setdefault((r, n, k), []).append(v)
    return w


def test_echo():
    print('echo model (real inputs: ATD0, ATD2, PE3)')
    e = boot(0)
    pulses = {ch: [(1000 + 700 * ch, 200 + 40 * ch), (9000, 500)] for ch in range(8)}
    for ch, p in pulses.items():
        e.us_set_echo(ch, p)
    for _ in range(300):
        e.run_ticks(1, 5_000_000)
    check('bus clock 48 MHz', e.bus_hz() == 48_000_000, f'{e.bus_hz()}')
    g = e.rg
    check('mode [15C1]/[15B6] = 9, [1836] = 3', (g(0x0FD5C1), g(0x0FD5B6), g(0x0FD836)) == (9, 9, 3),
          f'{g(0x0FD5C1)} {g(0x0FD5B6)} {g(0x0FD836)}')
    st0 = e.us_stats()
    w = results(e, 20)
    st = e.us_stats()
    check('XIRQ pulses, arms, captures', all(st[k] > st0[k] for k in ('xirq_pulses', 'arms', 'captures')), str(st))
    tick_us = 96 / 48                        # TCNT 분주 96, 버스 48 MHz
    for ch in range(8):
        start, width = pulses[ch][0]
        want_d, want_w = code(round(start / tick_us)), min(0xFF, round(width / tick_us) >> 3)
        got = sorted({(w[(r, ch, 1)][0], w[(r, ch, 0)][0]) for r in range(3) if (r, ch, 1) in w and (r, ch, 0) in w})
        ok = bool(got) and all(abs(d - want_d) <= 1 and abs(wd - want_w) <= 1 for d, wd in got)
        check(f'ch{ch} first echo dist/width', ok, f'got {got} want {(want_d, want_w)}')


def test_switch():
    print('PE3 switch')
    e = boot()
    arms = lambda: e.us_stats()['arms']
    def press(low_ticks=20):
        e.port_input(0x0008, 0x08, 0)
        for _ in range(low_ticks):
            e.run_ticks(1, 5_000_000)
        e.port_input(0x0008, 0x08, 0x08)
        for _ in range(100):
            e.run_ticks(1, 5_000_000)
    check('power-up: SPAS on ([ECD1] = 4)', e.rg(0x0FECD1) == 4 and e.rg(0x0FD836) == 3, f'{e.rg(0x0FECD1)} {e.rg(0x0FD836)}')
    press()
    a = arms()
    for _ in range(50):
        e.run_ticks(1, 5_000_000)
    check('press 1: off ([ECD1] = 1, no arms)', e.rg(0x0FECD1) == 1 and e.rg(0x0FD836) == 0 and arms() == a,
          f'{e.rg(0x0FECD1)} {e.rg(0x0FD836)} arms +{arms() - a}')
    press()
    a = arms()
    for _ in range(50):
        e.run_ticks(1, 5_000_000)
    check('press 2: on again', e.rg(0x0FECD1) == 4 and arms() > a, f'{e.rg(0x0FECD1)} arms +{arms() - a}')
    press(6)
    check('6-tick press ignored (debounce 8 samples)', e.rg(0x0FECD1) == 4, f'{e.rg(0x0FECD1)}')
    e = boot(pe3=True)
    e.atd_set(0, 0)
    for _ in range(100):
        e.run_ticks(1, 5_000_000)
    check('ATD0 = 0: sensors forced off ([15C3]/[15B8] = 1)', (e.rg(0x0FD5C3), e.rg(0x0FD5B8)) == (1, 1),
          f'{e.rg(0x0FD5C3):02X} {e.rg(0x0FD5B8):02X}')


def test_call():
    print('emu_call / mem trace / stub')
    e = Emu()
    e.reset()
    for _ in range(50):
        e.run_ticks(1, 5_000_000)
    r = e.regs()
    r.ccr |= 0x10                            # I: 인터럽트 막음
    r.sp = 0x3F00
    for val, want in ((3, 1), (2, 0)):
        e.wg(0x0FD836, val)
        e.mem_trace(True)
        res, out = e.call(0xE5, 0x8374, True, r)
        e.mem_trace(False)
        log, total = e.mem_log()
        reads = [(a, v) for a, pc, v, w in log if not w and a == 0x0FD836]
        check(f'FUN_794374 [1836]={val}', res == CALL_RETURNED and out.b == want and out.sp == r.sp,
              f'res {res} B {out.b} sp {out.sp:04X} pc {out.pc:04X}')
        check(f'  mem trace read 0FD836={val}', reads == [(0x0FD836, val)], f'{reads} total {total}')

    e.stub_clear()
    e.stub(0x7E4209, 2)
    e.stub(0x7C3C28, 0)
    e.wg(0x0FD5C6, 0)
    res, out = e.call(0xE4, 0x881A, True, r)
    log, total = e.stub_log()
    calls = [(g, d & 0xFF if g == 0x7C3C28 else 0) for g, caller, d, x, y, sp, far, args in log]  # 7e4209 는 인자 없음
    check('FUN_79081a with stubs', res == CALL_RETURNED and out.b == 4 and e.rg(0x0FD5C6) & 1 == 1,
          f'res {res} B {out.b} 5C6 {e.rg(0x0FD5C6):02X}')
    check('  stub calls', calls == [(0x7E4209, 0), (0x7C3C28, 0x3D), (0x7C3C28, 0x3C)],
          ' '.join(f'{g:06X}:B={b:02X}' for g, b in calls))
    e.stub_clear()


def main():
    test_echo()
    test_switch()
    test_call()
    print(f'summary: {"all passed" if not FAILS else str(len(FAILS)) + " failed: " + ", ".join(FAILS)}')
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())
