"""주차 공간 탐지 입력 시나리오: 차속·바퀴 펄스·조향각 CAN 과 측면 초음파 거리(벽 → 빈 공간 → 벽)를 시간에 따라 넣는다.

  python -E -P tools/emu/run_parking.py [--side right|left] [--ch N[,N...]] [--speed KMH] [--csv 경로]

1 틱 = 5 ms(스케줄러 틱, 48 MHz 버스에서 240,000 사이클로 측정). 차량 상태는 틱마다 적분한다.

고정 입력(notes/emu.md §8.5 의 표시 허가 조건):
  ATD0 = ATD2 = 2000(전원), PE3 High(PAS 스위치 놓음), ATD ch6/ch8 = PP7/PP6 출력 피드백(emu_atd_link),
  0x4F1 B3 = 0(1 이면 센서 그룹 C 가 꺼짐), 200 틱에 KWP2000 14 FF 00 으로 D-Flash 에 저장된 DTC 삭제.
초음파(notes/emu.md §8.7, §8.9): 측정 주기 종류마다 에코를 따로 준다.
  거리 주기   모든 채널 잔향 (0, 700) µs. 잔향 640 µs 미만이면 센서 고장(종류 3).
  진단 주기   (isr_xirq 패턴 5·6) 모든 채널 (1200, 700), (2500, 300) µs. 원본 FUN_7c12af 의 정상 범위.
  측면 주기   (패턴 4, PORTB b4·b7 입력) 측면 채널에 잔향 + 거리에 맞는 에코. 오른쪽 = ch7(id 1F), 왼쪽 = ch6(id 10) 은
              패턴 표의 센서 순서에서 정한 가정이다.

시간표(기본 10 km/h):
  stop    0–300 틱      정지, 기어 0
  accel   300–400 틱    0 → 목표 속도
  pass    차량이 40 m 이동할 때까지 등속. 측면 거리는 차량 위치 x 로 정한다.
          x < 5 m: 벽 0.8 m, 5–12 m: 빈 공간(에코 없음), 12–17 m: 벽 0.8 m, 이후 빈 공간
  stopb   감속 후 정지 200 틱
  reverse 후진 기어, 조향 -400(0.1°) 으로 3 m 후진

바퀴 펄스 1 카운트 ≈ 20.81 mm(legacy/docs/StockStudy4: 둘레 1956 mm, 바퀴당 47×2 카운트).
4B1 B4 상위 니블의 방향 필드 값(전진 1, 후진 2)은 원본에서 확인하지 않은 가정이다.
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import Emu  # noqa: E402
import run_can as R  # noqa: E402

TICK_S = 0.005
PULSE_M = 0.02081
SOUND = 343.0
RING = (0, 700)
DIAG_ECHO = [(1200, 700), (2500, 300)]
DIAG_CLEAR = [0x03, 0x14, 0xFF, 0x00, 0, 0, 0, 0]


def side_distance(x):
    """차량 이동 거리 x(m) → 측면 장애물 거리(m), 없으면 None."""
    if x < 5.0 or 12.0 <= x < 17.0:
        return 0.8
    return None


class Car:
    def __init__(self):
        self.v = 0.0            # m/s, 부호 있음
        self.x = 0.0            # 이동 거리(m)
        self.angle = 0          # 조향 원시값(0.1°)
        self.gear = 0           # 43F B1 하위 니블, 7 = 후진
        self.pulse_acc = 0.0
        self.pulse = 0
        self.seq392 = 0

    def step(self):
        d = self.v * TICK_S
        self.x += d
        self.pulse_acc += abs(d) / PULSE_M
        n = int(self.pulse_acc)
        self.pulse_acc -= n
        self.pulse = (self.pulse + n) % 0xFF        # FF 는 무효값이라 건너뛴다

    def frames(self, tick):
        kmh = abs(self.v) * 3.6
        raw = min(int(kmh * 100 / 8), 0xFFE)        # 1F1: [EA7D] = raw × 12.5 (0.01 km/h)
        out = {}
        out[0x1F1] = [raw & 0xFF, (raw >> 8 & 0x0F) | (raw & 0x0F) << 4, raw >> 4 & 0xFF, 0, 0, 0, 0, 0]
        p = self.pulse
        dirs = 0xA0 if self.v < 0 else 0x50
        d = [p, p, p, p, dirs, tick & 0xFF, 0]
        out[0x4B1] = d + [sum(d) & 0xFF]
        self.seq392 = (self.seq392 + 1) & 0xFF
        aux = 2048 + self.angle // 8
        a = self.angle & 0xFFFF
        # B0 하위 니블 = MDPS 상태 [2A8C]: 실차 시동 뒤 3, SPAS 상태 1→2 는 2·3 에서만
        d = [3, aux & 0xFF, aux >> 8 & 0x0F, a & 0xFF, a >> 8, self.seq392, 0x5A]
        out[0x392] = d + [sum(d) & 0xFF]
        b = 4095 - self.angle // 4
        out[0x220] = [0, 0, (1023 + raw // 50) & 0xFF, (1023 + raw // 50) >> 8 & 7, 0, 0, b & 0xFF, b >> 8 & 0x1F]
        out[0x153] = [0, 0, 0, 0, 0, 0, 0x30, 0]
        if tick % 10 == 0:
            out[0x43F] = [0, self.gear]
            out[0x690] = [0, 0x08 if self.gear == 7 else 0, 0, 0, 0, 0]
            out[0x580] = [0]
            out[0x4F1] = [0, 0, 0, 0]
            out[0x47F] = [0x08 if self.v else 0x04]
            out[0x428] = [tick & 0xFF, 0, 0, 0, 0, 0, 0, 0]
            d = [0x10, 0x20, 0x00, 120, 0, 0, 0]
            x = 0
            for v in d:
                x ^= v
            out[0x350] = d + [x]
        return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--side', choices=('right', 'left'), default='right')
    ap.add_argument('--ch', help='측면 에코를 넣을 ECT 채널(쉼표 구분, 측면 주기에만). 기본 right=7, left=6')
    ap.add_argument('--speed', type=float, default=10.0, help='통과 속도 km/h')
    ap.add_argument('--csv', help='틱별 기록 CSV')
    ap.add_argument('--start', type=int, default=700, help='출발 틱. 100 틱 전에 기어 D, 80 틱 전에 PM7')
    ap.add_argument('--pm7', type=int, default=None, help='PM7 을 짧게(100 ms) 누르는 틱(기본 start-80), 음수면 누르지 않음')
    ap.add_argument('--gear-d', type=int, default=5, help='전진 기어 니블(43F B1). 0 이면 P 로 보고 PM7 이 막힌다')
    ap.add_argument('--no-clear', action='store_true', help='200 틱 DTC 삭제를 하지 않는다')
    a = ap.parse_args()
    if a.pm7 is None:
        a.pm7 = a.start - 80
    side_ch = [int(c) for c in a.ch.split(',')] if a.ch else [7 if a.side == 'right' else 6]

    e = Emu()
    e.reset()
    e.set_hang_reset(True)
    e.atd_set(0, 2000)
    e.atd_set(2, 2000)
    e.port_input(0x0008, 0x08, 0x08)
    e.port_input(0x0250, 0x80, 0x80)          # PM7 High = 놓임
    e.atd_link(6, 0x258, 0x80, 2000)
    e.atd_link(8, 0x258, 0x40, 2000)
    for ch in range(8):
        e.us_set_echo(ch, [RING])
        e.us_set_echo(ch, DIAG_ECHO, diag=True)
        e.us_set_echo(ch, [RING], side=True)

    car = Car()
    target = a.speed / 3.6
    phase, t0 = 'stop', 0
    last = {}
    rows = []
    prev = None
    tick = 0
    while phase != 'done' and tick < 20000:
        if phase == 'stop' and tick == a.start - 100:
            car.gear = a.gear_d
        if phase == 'stop' and tick >= a.start:
            phase, t0 = 'accel', tick
        elif phase == 'accel':
            car.v = min(target, target * (tick - t0) / 100)
            if tick - t0 >= 100:
                phase = 'pass'
        elif phase == 'pass' and car.x >= 40.0:
            phase, t0 = 'stopb', tick
        elif phase == 'stopb':
            car.v = max(0.0, car.v - target / 100)
            if car.v == 0 and tick - t0 >= 300:
                phase, t0, x0 = 'reverse', tick, car.x
                car.gear, car.angle = 7, -400
        elif phase == 'reverse':
            car.v = -min(target / 2, target / 2 * (tick - t0) / 100)
            if x0 - car.x >= 3.0:
                phase = 'done'
        car.step()
        e.port_input(0x0250, 0x80, 0x00 if 0 <= a.pm7 <= tick < a.pm7 + 20 else 0x80)

        dist = side_distance(car.x) if phase in ('pass', 'stopb') else None
        echo = [RING] + ([(int(2 * dist / SOUND * 1e6), 300)] if dist is not None else [])
        for ch in side_ch:
            e.us_set_echo(ch, echo, side=True)

        if tick >= 50:
            for cid, d in car.frames(tick).items():
                e.can_push(cid, d)
        if tick == 200 and not a.no_clear:
            e.can_push(0x7B1, DIAG_CLEAR)
        e.run_ticks(1, 5_000_000)
        while (f := e.can_pop_tx()) is not None:
            last[f[0]] = bytes(f[1])

        g = e.rg
        fr = [g(0x0FE69A + 2 * i) << 8 | g(0x0FE69B + 2 * i) for i in range(6)]
        row = dict(tick=tick, phase=phase, x=round(car.x, 3), v=round(car.v * 3.6, 2), dist='' if dist is None else dist,
                   ecd1=g(0x0FECD1), mode=g(0x0FAC5F), ac5a=g(0x0FAC5A), ac4c=g(0x0FAC4C), spas=g(0x0FF5AB), pk=g(0x0FF42E), sw=g(0x0FBB78), m15c1=g(0x0FD5C1), m15b6=g(0x0FD5B6), d837=g(0x0FD837),
                   f=' '.join(f'{v:04X}' for v in fr), tx390=last.get(0x390, b'').hex(), tx505=last.get(0x505, b'').hex())
        rows.append(row)
        key = (phase, row['mode'], row['ac5a'], row['ac4c'], row['spas'], row['pk'], row['sw'], row['ecd1'], row['m15c1'], row['m15b6'], row['d837'], row['f'], row['tx390'][:8], row['tx505'], row['dist'])
        if key != prev:
            print(f"t{tick:5} {phase:7} x={car.x:6.2f}m v={car.v * 3.6:5.1f} side={row['dist'] or '-':>4} "
                  f"모드 {row['mode']:X} AC5A {row['ac5a']:02X} AC4C {row['ac4c']} SPAS {row['spas']} 주차 {row['pk']} SW {row['sw']} ECD1 {row['ecd1']} 15C1/B6 {row['m15c1']}/{row['m15b6']} D837 {row['d837']:02X} F {row['f']} "
                  f"390 {row['tx390']} 505 {row['tx505']}")
            prev = key
        tick += 1

    bad = [k for k in range(0x62) if e.rg(0x0FE261 + 3 * k) & 4]
    print(f'끝: {tick} 틱, 이동 {car.x:.2f} m, 확정 고장 이벤트 {bad}, 상태 {e.state()}, 초음파 {e.us_stats()}')
    if a.csv:
        import csv
        with open(a.csv, 'w', newline='', encoding='utf-8') as fh:
            w = csv.DictWriter(fh, fieldnames=list(rows[0]))
            w.writeheader()
            w.writerows(rows)


if __name__ == '__main__':
    main()
