"""초음파 에코 모델과 함수 단위 실행(emu_call, 메모리 기록, 대역) 시험.

  python -E -P tools/emu/test_us_call.py

1. 에코: 리셋 후 200 틱(전원 전압 ATD2 = 2000, CAN 정지 상태)을 돌려 PWM 3 → XIRQ 가 도는 상태를 만든다.
   XIRQ 단계 [0FD030] = 6(측정 시작), 송신 포인터 [0FF59A] = 0, 측정 창 [0FD02B], 측정 허가 [0FD762] 를 넣고 다음 XIRQ 를 기다린다. 원본 XIRQ 가 TCTL3/4 = AA,
   기준 시각 [0FD02E] = TCNT, TIE = FF 를 쓰면 모델이 정해 둔 에코 에지를 낸다. 원본 ECT 처리(FF:C51D–CDCD)가 센서 구조체
   ([0FF578] = 0x1768 + 8n)에 넣은 첫 에코 거리·폭을 원본 공식으로 계산한 값과 비교한다.
   거리 = d >> 5 (d ≤ 0xC80) 또는 (d >> 6) + 50 (d ≤ 0x3340), d = TCNT 차 - 21. 폭 = TCNT 차 >> 3.
   측정 시작은 원본 코드가 정한다(FUN_794000 상태 3 → XIRQ). 이 시험은 그 앞 조건 대신 단계 값만 넣는다.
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


def test_echo():
    print('echo model')
    e = Emu()
    e.reset()
    e.set_hang_reset(True)
    e.atd_set(2, 2000)
    for _ in range(200):
        e.run_ticks(1, 5_000_000)
    check('bus clock 48 MHz', e.bus_hz() == 48_000_000, f'{e.bus_hz()}')
    pulses = {ch: [(1000 + 700 * ch, 200 + 40 * ch), (9000, 500)] for ch in range(8)}
    for ch, p in pulses.items():
        e.us_set_echo(ch, p)
    st0 = e.us_stats()
    e.wg(0x0FD030, 6)
    e.write(0x0FF59A, b'\0\0')
    e.write(0x0FD02B, b'\x34')              # 측정 창 상위 바이트: 창 = 0x3400 - 20 (상한 0x3300)
    e.wg(0x0FD762, 1)                       # 송신 레코드(1761) 둘째 바이트 → [102C] 측정 허가. 원래 FUN_794000 상태 1 이 만든다
    for _ in range(40):                     # XIRQ 주기 20.48 ms ≈ 4 틱. 6단계는 끝에서 단계를 1 로 바꾼다
        e.run_ticks(1, 5_000_000)
        if e.us_stats()['arms'] > st0['arms']:
            break
    for _ in range(8):                      # 측정 창(다음 XIRQ 까지)이 끝나도록 40 ms 더
        e.run_ticks(1, 5_000_000)
    st = e.us_stats()
    check('XIRQ pulses', st['xirq_pulses'] > st0['xirq_pulses'], str(st))
    check('measurement armed 8 channels', st['arms'] - st0['arms'] >= 8, f"{st['arms'] - st0['arms']}")
    st = e.us_stats()
    check('edges 32, captured 32', st['edges'] - st0['edges'] == 32 and st['captures'] - st0['captures'] == 32,
          f"edges {st['edges'] - st0['edges']} captures {st['captures'] - st0['captures']}")
    base = e.rg(0x0FF578) << 8 | e.rg(0x0FF579)
    check('sensor struct pointer', base == 0x1768, f'{base:04X}')
    tick_us = 96 / 48                        # TCNT 분주 96, 버스 48 MHz
    for ch in range(8):
        blk = e.read(0x0FD000 + base - 0x1000 + 8 * ch, 8)   # 로컬 1000–1FFF = RPAGE FD
        start, width = pulses[ch][0]
        want_d, want_w = code(round(start / tick_us)), min(0xFF, round(width / tick_us) >> 3)
        got_d, got_w = blk[1], blk[0]
        check(f'ch{ch} dist/width', abs(got_d - want_d) <= 1 and abs(got_w - want_w) <= 1,
              f'got {got_d}/{got_w} want {want_d}/{want_w} count {blk[7]} raw {blk.hex(" ")}')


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
    test_call()
    print(f'summary: {"all passed" if not FAILS else str(len(FAILS)) + " failed: " + ", ".join(FAILS)}')
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())
