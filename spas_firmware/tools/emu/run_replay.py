"""실차 CAN 기록(candump)을 시간 순서대로 원본 펌웨어에 넣고, 기록 속 SPAS 출력(0x390·0x505)과 비교한다.

  python -E -P tools/emu/run_replay.py [log] [--echo model|ring|none] [--no-clear] [--until SEC] [--out build/emu/replay]

기록 형식: `(초.마이크로초) iface ID#DATA` (candump -l). 기본 기록은
car_logs/can_spas_mdps_test_engine_on_off_one_time.candump.

넣는 방법
- 기록 안 SPAS 자신의 송신(에뮬레이터가 보내는 ID, 0x390·0x505 포함)은 넣지 않는다. 나머지는 ID 를 가리지 않고
  모두 넣는다(수락 필터가 버린 수는 따로 센다).
- 각 프레임은 기록 시각에 해당하는 버스 사이클(48 MHz)까지 실행한 뒤 MSCAN0 대기열에 넣는다.
- SPAS 전원 구간: 기록에서 0x390 이 0.5 s 넘게 끊긴 곳을 전원 꺼짐으로 본다. 구간마다 emu_reset(RAM·EEE 초기화,
  D-Flash 유지) 하고, 리셋 시각은 "그 구간 첫 0x390 시각 - 에뮬레이터 부팅 뒤 첫 0x390 까지 걸린 시간" 으로 맞춘다.
- 하드웨어 입력은 run_can 과 같다(ATD0·2 전원, PE3 High, PP7·PP6 피드백). 초음파 에코는 --echo 로 고른다.
  model = 잔향 + 2500 µs 에코(기본), ring = 잔향만, none = 펄스 없음.
- --synth 로 기록에 없는 ID 를 합성 값으로 채울 수 있다(시간 초과 영향 확인용).
- --no-clear 가 아니면 구간마다 리셋 1 s 뒤 KWP 14 FF 00(저장 DTC 삭제)을 7B1 로 한 번 보낸다. 에뮬레이터
  D-Flash 에 C1105 가 저장돼 있어서다(notes/emu.md §8.5). 실차 기록에는 7B1 이 없다.

출력
  stdout                     구간, 수신 집계, 0x390·0x505 바이트별 일치율, 0.5 s 마다 상태(실차 값 / 에뮬레이터 값)
  <out>_tx.csv               에뮬레이터 송신(기록 시각, ID, 데이터)
  <out>_state.csv            0.5 s 마다 내부 상태 변수
"""
import argparse
import csv
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import ROOT, Emu  # noqa: E402
import run_can as R  # noqa: E402

BUS = 48_000_000
LOG = ROOT / 'car_logs' / 'can_spas_mdps_test_engine_on_off_one_time.candump'
RING = (0, 600)
ECHO = {'model': [RING, (2500, 300)], 'ring': [RING], 'none': []}
CLEAR = [0x03, 0x14, 0xFF, 0x00, 0, 0, 0, 0]
SPAS_OUT = (0x390, 0x505)
SPAS_DIAG = 0x7B9   # 진단 응답: 기록에 있으면 SPAS 자신의 송신이므로 넣지 않는다
# 상태 변수(글로벌 주소): notes/emu.md §8.5
STATE = [('ECD1', 0x0FECD1), ('ECD3', 0x0FECD3), ('ECD8', 0x0FECD8), ('ECD9', 0x0FECD9), ('2AB9', 0x0FEAB9),
         ('ECE3', 0x0FECE3), ('ECE4', 0x0FECE4), ('15C1', 0x0FD5C1), ('15B6', 0x0FD5B6), ('15C3', 0x0FD5C3),
         ('D837', 0x0FD837), ('EA60', 0x0FEA60), ('EA4A', 0x0FEA4A), ('EA7F', 0x0FEA7F)]
EV_BASE, EV_N = 0x0FE261, 0x62


def load_candump(path):
    pat = re.compile(r'\((\d+\.\d+)\)\s+\S+\s+([0-9A-Fa-f]+)#([0-9A-Fa-f]*)')
    out, t0 = [], None
    with open(path) as f:
        for line in f:
            m = pat.match(line)
            if not m:
                continue
            t = float(m[1])
            t0 = t if t0 is None else t0
            out.append((t - t0, int(m[2], 16), bytes.fromhex(m[3])))
    return out


def power_segments(frames, gap=0.5):
    """0x390 이 이어진 구간 = SPAS 전원 구간: [(첫 390 시각, 마지막 390 시각)]"""
    seg = []
    for t, cid, _ in frames:
        if cid != 0x390:
            continue
        if seg and t - seg[-1][1] <= gap:
            seg[-1][1] = t
        else:
            seg.append([t, t])
    return seg


def setup(e, echo):
    e.reset()
    e.set_hang_reset(True)
    e.atd_set(0, R.ATD_SUPPLY)
    e.atd_set(2, R.ATD_SUPPLY)
    e.port_input(0x0008, 0x08, 0x08)
    for ch, mask in R.FEEDBACK:
        e.atd_link(ch, 0x258, mask, R.ATD_SUPPLY)
    for ch in range(8):
        e.us_set_echo(ch, ECHO[echo])


def boot_probe(echo):
    """리셋부터 첫 0x390 송신까지 사이클과, 에뮬레이터가 보내는 ID 전부(2 s 동안)"""
    e = Emu()
    setup(e, echo)
    first, ids = None, set()
    for _ in range(400):
        e.run_ticks(1, 5_000_000)
        while (f := e.can_pop_tx()) is not None:
            ids.add(f[0])
            if f[0] == 0x390 and first is None:
                first = f[2]
    return first, ids


def snapshot(e):
    row = {k: e.rg(g) for k, g in STATE}
    row['fail'] = [k for k in range(EV_N) if e.rg(EV_BASE + 3 * k) & 4]
    row['ev'] = ' '.join(f'{k}:{v:02X}' for k in range(EV_N) if (v := e.rg(EV_BASE + 3 * k)))
    return row


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log', nargs='?', default=str(LOG))
    ap.add_argument('--echo', choices=ECHO, default='model')
    ap.add_argument('--no-clear', action='store_true')
    ap.add_argument('--until', type=float, default=None, help='기록 시각 이 초까지만')
    ap.add_argument('--synth', default='', help='기록에 없는 ID 를 run_can.Vehicle 값으로 50 ms 마다 채움 (예: 580,47F,428)')
    ap.add_argument('--out', default=str(ROOT / 'build' / 'emu' / 'replay'))
    a = ap.parse_args()

    frames = load_candump(a.log)
    if a.until is not None:
        frames = [f for f in frames if f[0] <= a.until]
    segs = power_segments(frames)
    boot, own = boot_probe(a.echo)
    own |= set(SPAS_OUT) | {SPAS_DIAG}
    if boot is None:
        sys.exit('에뮬레이터가 2 s 안에 0x390 을 보내지 않음')
    print(f'기록 {Path(a.log).name}: {len(frames)} 프레임, {frames[-1][0]:.1f} s')
    print(f'에뮬레이터 부팅 → 첫 0x390: {boot / BUS * 1000:.1f} ms, 송신 ID {" ".join(f"{i:03X}" for i in sorted(own))}')
    if not segs:
        segs = [[boot / BUS, frames[-1][0]]]
        print('기록에 0x390 없음: 처음부터 전원 켜짐으로 둔다')

    e = Emu()
    tx, states = [], []
    pushed = skipped = 0
    for n, (on, off) in enumerate(segs):
        tr = on - boot / BUS
        t_end = segs[n + 1][0] - boot / BUS if n + 1 < len(segs) else frames[-1][0] + 0.01
        t_end = min(t_end, off + 0.05) if n + 1 < len(segs) else t_end
        print(f'구간 {n}: 리셋 {tr:.3f} s, 실차 0x390 {on:.2f}~{off:.2f} s, 실행 끝 {t_end:.2f} s')
        setup(e, a.echo)
        events = [(t, 0, cid, d) for t, cid, d in frames if tr <= t < t_end and cid not in own]
        if not a.no_clear:
            events.append((tr + 1.0, 0, 0x7B1, bytes(CLEAR)))
        veh = R.Vehicle()
        for cid in (int(x, 16) for x in a.synth.split(',') if x):
            k = 0
            while tr + 0.05 * k < t_end:
                tick = round(0.05 * k / 0.005)
                events.append((tr + 0.05 * k, 0, cid, bytes(veh.frame(cid, tick)[:R.DLC.get(cid, 8)])))
                k += 1
        k = 0
        while tr + k * 0.5 < t_end:
            events.append((tr + k * 0.5, 1, None, None))
            k += 1
        events.sort(key=lambda x: (x[0], x[1]))
        skipped += sum(1 for t, cid, d in frames if tr <= t < t_end and cid in own)
        for t, kind, cid, d in events:
            target = round((t - tr) * BUS)
            if target > e.cycles():
                e.run_cycles(target - e.cycles())
            while (f := e.can_pop_tx()) is not None:
                tx.append((tr + f[2] / BUS, f[0], f[1]))
            if kind == 0:
                e.can_push(cid, list(d))
                pushed += 1
            else:
                s = snapshot(e)
                s['t'] = t
                s['seg'] = n
                states.append(s)
    acc, fil, drop = e.can_rx_stats()
    print(f'넣은 프레임 {pushed} (SPAS 자기 송신 {skipped} 제외), 마지막 구간 수락 {acc} / 필터 {fil} / 대기열 넘침 {drop}')

    out = Path(a.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    with open(f'{out}_tx.csv', 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['t', 'id', 'data'])
        for t, cid, d in tx:
            w.writerow([f'{t:.4f}', f'{cid:03X}', d.hex()])
    with open(f'{out}_state.csv', 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['t', 'seg'] + [k for k, _ in STATE] + ['fail', 'ev'])
        for s in states:
            w.writerow([f'{s["t"]:.2f}', s['seg']] + [f'{s[k]:02X}' for k, _ in STATE] + [' '.join(map(str, s['fail'])), s['ev']])

    # 비교: 실차 프레임마다 시각이 가장 가까운 에뮬레이터 같은 ID 프레임(계수기·체크섬 바이트가 한 주기 밀리지 않게)
    print('\n바이트별 일치율(실차 프레임 기준, 각 구간 첫 0x390 뒤 1 s 부터, 가장 가까운 시각의 에뮬레이터 프레임)')
    emu_by = {cid: [(t, d) for t, c, d in tx if c == cid] for cid in SPAS_OUT}
    for cid in SPAS_OUT:
        real = [(t, d) for t, c, d in frames if c == cid and any(on + 1.0 <= t <= off for on, off in segs)]
        lst, j, same, cnt, diff = emu_by[cid], 0, [0] * 8, 0, {}
        for t, d in real:
            while j + 1 < len(lst) and abs(lst[j + 1][0] - t) <= abs(lst[j][0] - t):
                j += 1
            if not lst or abs(lst[j][0] - t) > 0.05:
                continue
            ed = lst[j][1]
            cnt += 1
            for i in range(min(len(d), len(ed))):
                same[i] += d[i] == ed[i]
            if d[1:6] != ed[1:6]:
                key = (d[1:6].hex(), ed[1:6].hex())
                diff.setdefault(key, [t, t, 0])
                diff[key][1] = t
                diff[key][2] += 1
        print(f'  {cid:03X}: 비교 {cnt} 프레임, ' + ' '.join(f'B{i} {100 * same[i] / cnt:.0f}%' for i in range(8)) if cnt
              else f'  {cid:03X}: 비교할 프레임 없음')
        for (r, m), (t0, t1, c) in sorted(diff.items(), key=lambda x: -x[1][2])[:6]:
            print(f'      B1-B5 실차 {r} / 에뮬 {m}: {c} 프레임, {t0:.2f}~{t1:.2f} s')

    print('\n0.5 s 마다: 실차 390 / 에뮬 390 | 실차 505 / 에뮬 505 | 상태 변수')
    real_by = {cid: [(t, d) for t, c, d in frames if c == cid] for cid in SPAS_OUT}

    def last(lst, t):
        v = None
        for tt, d in lst:
            if tt > t:
                break
            v = d
        return v.hex() if v else '-' * 16
    prev = None
    for s in states:
        t = s['t']
        line = (f'{last(real_by[0x390], t)} / {last(emu_by[0x390], t)} | {last(real_by[0x505], t)} / '
                f'{last(emu_by[0x505], t)} | ' + ' '.join(f'{k}={s[k]:02X}' for k, _ in STATE[:11]) + f' 실패 {s["fail"]}')
        key = line
        if key != prev:
            print(f'{t:6.2f} {line}')
            prev = key


if __name__ == '__main__':
    main()
