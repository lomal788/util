"""리셋부터 CAN 프레임을 넣어 원본을 끝까지 실행하고 커버리지를 잰다.

  python -E -P tools/emu/run_can.py [--ticks-scale N] [--out build/emu/run_can]

legacy 검증처럼 CALL 을 건너뛰거나 함수 하나만 떼어 돌리지 않는다. 리셋 벡터에서 시작해 부트로더 → 앱 → 스케줄러를
그대로 돌리고, 스케줄러 틱마다 수신 프레임을 MSCAN0 대기열에 넣는다. BGND 는 기록하고 진행한다(BDM 꺼진 실차 동작).

단계(틱 수는 --ticks-scale 배):
  silent    버스 무신호 (수신 감시 만료)
  idle      수신 12개 ID 정상, 정차, P 단
  drive     전진·후진 속도, 휠 펄스, MDPS 각 변화
  faults    ID 별 내용 이상(합계·XOR·FFF·7FFF·순번·상태 6) 을 번갈아
  switch    PE3(SPAS 스위치) 눌러 끄고 켜기, 전원 전압(ATD0) 낮췄다 복귀 (진단의 리셋 요청 앞에 둔다)
  diag      7DF/7B1 진단 요청(UDS 단일 프레임, 다중 프레임 응답에 흐름 제어)
  dropout   버스 무신호 뒤 복귀

하드웨어 입력(처음부터): ATD 채널 0·2 = 2000(전원 전압, 0.1 V 단위로 보면 약 13 V), PE3 = High(스위치 놓음),
ATD 채널 6·8 = PP7·PP6 출력 피드백(켜면 2000, 끄면 0),
초음파 8채널 에코(emu_us_set_echo). 에코는 50 틱마다 바꾼다(가까움 → 멂 → 없음). notes/emu.md 8절.

프레임 내용 규칙은 legacy/docs/CanCore(network.md, faults.md, 912_914.md)와 legacy/code/CanCore/can_core.c 에서 가져왔다.
실제 차량의 송신 주기는 모른다. 빠른 프레임(392 220 1F1 4B1 153)은 틱마다, 나머지는 10틱마다 보낸다.

출력
  build/emu/run_can_summary.txt   단계별 결과(수신·송신·BGND·커버리지)
  build/emu/run_can_functions.csv 함수별 실행 명령 수 / Ghidra 명령 수
  build/emu/run_can_tx.csv        송신 프레임(틱, ID, 데이터)
  build/emu/run_can_gaps.csv      실행했지만 Ghidra 명령 목록에 없는 주소(SpasAddExecEntries 입력 형식)
  build/emu/run_can_exec.txt      실행한 명령 시작 주소 전부(글로벌, 한 줄에 하나)
  build/emu/run_can_indirect.csv  인덱스 JMP/JSR/CALL 의 (출발, 도착, 횟수, 출발 명령 바이트)

자기 자신으로 가는 무조건 분기(원본이 COP 리셋을 기다리는 곳)는 기본으로 전원이 아닌 리셋을 한다(--hang-halt 면 멈춤).
앱 틱 계수기가 멈추면(부트로더로 넘어간 경우 등) 그 뒤는 틱당 240,000 사이클로 진행한다.
"""
import argparse
import bisect
import collections
import csv
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import ROOT, Emu, HALT, pflash_offset  # noqa: E402

COV_EXEC, COV_TAKEN, COV_NOT, COV_COND = 0x01, 0x02, 0x04, 0x08

# 수신 처리기(legacy/docs/CanCore/network.md): 도달 여부를 따로 본다
RX_HANDLERS = {
    0x7DF: 'F6:9A74', 0x7B1: 'F6:92EF', 0x690: 'F4:A731', 0x580: 'F4:A9B1', 0x4F1: 'F4:AAD1', 0x4B1: 'F4:A9F2',
    0x47F: 'F4:AAC6', 0x43F: 'F4:A6B7', 0x428: 'F4:A9E7', 0x392: 'F4:AB20', 0x350: 'F4:A760', 0x220: 'F4:A863',
    0x1F1: 'F4:A7A9', 0x153: 'F4:A92A',
}
FAST = (0x392, 0x220, 0x1F1, 0x4B1, 0x153)
SLOW = (0x690, 0x580, 0x4F1, 0x47F, 0x43F, 0x428, 0x350)
DLC = {0x690: 6, 0x580: 1, 0x4F1: 4, 0x47F: 1, 0x43F: 2}
DIAG_TX = 0x7B9   # 진단 응답 후보(송신 표 0번)


def g_of(bank_addr):
    page, addr = bank_addr.split(':')
    page, addr = int(page, 16), int(addr, 16)
    return 0x400000 | page << 14 | (addr & 0x3FFF)


class Vehicle:
    """단계마다 바뀌는 차량 상태로 수신 프레임을 만든다."""

    def __init__(self):
        self.seq392 = 0
        self.pulse = 0
        self.speed = 0          # 0.01 km/h 정도의 원시 단위(해석 미확정)
        self.angle = 0          # MDPS 각 원시값(0.1°)
        self.gear = 0           # 43F 하위 니블 값
        self.reverse = False
        self.fault = None       # (ID, 종류)

    def frame(self, cid, tick):
        f = self.fault if self.fault and self.fault[0] == cid else None
        kind = f[1] if f else None
        if cid == 0x392:
            self.seq392 = (self.seq392 + 1) & 0xFF
            seq = self.seq392 if kind != 'seq' else (self.seq392 + 5) & 0xFF
            status = 6 if kind == 'status6' else 4
            aux = 0xFFF if kind == 'fff' else 2048 + (self.angle // 8)
            raw = 0x7FFF if kind == '7fff' else self.angle & 0xFFFF
            d = [status, aux & 0xFF, aux >> 8 & 0x0F, raw & 0xFF, raw >> 8, seq, 0x5A]
            s = sum(d) & 0xFF
            return d + [(s + 1) & 0xFF if kind == 'sum' else s]
        if cid == 0x4B1:
            self.pulse = (self.pulse + max(1, self.speed // 200) if self.speed else self.pulse) & 0xFF
            p = self.pulse
            d = [p, p, p, p, 0x05 if not self.reverse else 0x0A, tick & 0xFF, 0]
            if kind == 'ff':
                d[0] = 0xFF
            s = sum(d) & 0xFF
            return d + [(s + 1) & 0xFF if kind == 'sum' else s]
        if cid == 0x350:
            d = [0x10, 0x20, 0x00, 0xFF if kind == 'ff' else 120, 0, 0, 0]
            x = 0
            for v in d:
                x ^= v
            return d + [x ^ 1 if kind == 'xor' else x]
        if cid == 0x220:
            a = 0x7FF if kind == 'fff' else 1023 + self.speed // 50
            b = 4095 - self.angle // 4
            return [0, 0, a & 0xFF, a >> 8 & 7, 0, 0, b & 0xFF, b >> 8 & 0x1F]
        if cid == 0x1F1:
            v = 0xFFF if kind == 'fff' else min(self.speed, 0xFFE)
            return [v & 0xFF, (v >> 8 & 0x0F) | (v & 0x0F) << 4, v >> 4 & 0xFF, 0, 0, 0, 0, 0]
        if cid == 0x153:
            return [0x80 if kind == 'bit7' else 0x00, 0, 0, 0, 0, 0, 0x30, 0]
        if cid == 0x43F:   # 기어 니블은 B1 하위 4비트(can_rx_43f 가 36AC 를 읽음), 7 = 후진
            return [0, 0x0F if kind == 'nibble' else (0x07 if self.reverse else self.gear)]
        if cid == 0x690:
            return [0, 0x18 if kind == 'mask' else (0x08 if self.reverse else 0), 0, 0, 0, 0]
        if cid == 0x580:
            return [1 if kind == 'bit0' else 0]
        if cid == 0x4F1:
            return [0, 0, 0, 1]
        if cid == 0x47F:
            return [0x08 if self.speed else 0x04]
        if cid == 0x428:
            return [tick & 0xFF, 0, 0, 0, 0, 0, 0, 0]
        raise ValueError(cid)


FAULTS = [(0x392, 'sum'), (0x392, 'seq'), (0x392, 'status6'), (0x392, 'fff'), (0x392, '7fff'), (0x4B1, 'sum'),
          (0x4B1, 'ff'), (0x350, 'xor'), (0x350, 'ff'), (0x220, 'fff'), (0x1F1, 'fff'), (0x153, 'bit7'),
          (0x43F, 'nibble'), (0x690, 'mask'), (0x580, 'bit0')]

# UDS 요청(7B1 물리, 7DF 기능). 각 요청 뒤 응답이 다중 프레임이면 흐름 제어를 보낸다.
DIAG = [
    (0x7DF, [0x02, 0x10, 0x01]), (0x7DF, [0x02, 0x3E, 0x00]), (0x7B1, [0x02, 0x10, 0x03]),
    (0x7B1, [0x03, 0x22, 0xF1, 0x90]), (0x7B1, [0x03, 0x22, 0xF1, 0x87]), (0x7B1, [0x03, 0x22, 0xF1, 0x00]),
    (0x7B1, [0x02, 0x1A, 0x87]), (0x7B1, [0x02, 0x21, 0x01]), (0x7B1, [0x03, 0x19, 0x02, 0xFF]),
    (0x7B1, [0x03, 0x19, 0x01, 0xFF]), (0x7B1, [0x04, 0x14, 0xFF, 0xFF, 0xFF]), (0x7B1, [0x02, 0x27, 0x01]),
    (0x7B1, [0x02, 0x11, 0x01]), (0x7B1, [0x02, 0x10, 0x02]), (0x7B1, [0x02, 0x3E, 0x00]),
    (0x7B1, [0x02, 0x85, 0x02]), (0x7B1, [0x03, 0x28, 0x01, 0x01]), (0x7B1, [0x02, 0x31, 0x01]),
    (0x7B1, [0x02, 0x10, 0x81]), (0x7B1, [0x02, 0x10, 0x85]), (0x7B1, [0x02, 0x10, 0x01]),
]


def load_insns():
    addrs = []
    with (ROOT / 'build/insns.csv').open(encoding='utf-8') as f:
        for row in csv.DictReader(line for line in f if not line.startswith('#')):
            addrs.append(int(row['address'], 16))
    return sorted(addrs)


def load_functions():
    """[(entry, name, [(start, end)])]"""
    funcs = collections.OrderedDict()
    with (ROOT / 'build/functions.csv').open(encoding='utf-8') as f:
        for row in csv.DictReader(line for line in f if not line.startswith('#')):
            ent = int(row['entry'], 16)
            funcs.setdefault(ent, [row['name'], []])[1].append((int(row['start'], 16), int(row['end'], 16)))
    return funcs


class Coverage:
    def __init__(self):
        self.insns = load_insns()
        self.funcs = load_functions()
        self.idx = {g: i for i, g in enumerate(self.insns)}

    def stats(self, cov):
        hit = [g for g in self.insns if (o := pflash_offset(g)) is not None and cov[o] & COV_EXEC]
        bank = collections.Counter()
        bank_all = collections.Counter()
        for g in self.insns:
            b = 'FE/FF' if (g >> 14) & 0xFF >= 0xFE else f'{(g >> 14) & 0xFF:02X}'
            bank_all[b] += 1
        for g in hit:
            b = 'FE/FF' if (g >> 14) & 0xFF >= 0xFE else f'{(g >> 14) & 0xFF:02X}'
            bank[b] += 1
        cond = both = one = 0
        for o, v in enumerate(cov):
            if v & COV_COND:
                cond += 1
                t = v & (COV_TAKEN | COV_NOT)
                if t == COV_TAKEN | COV_NOT:
                    both += 1
                elif t:
                    one += 1
        hitset = set(hit)
        fn_hit = 0
        rows = []
        for ent, (name, ranges) in self.funcs.items():
            tot = got = 0
            for s, e in ranges:
                i = bisect.bisect_left(self.insns, s)
                while i < len(self.insns) and self.insns[i] <= e:
                    tot += 1
                    got += self.insns[i] in hitset
                    i += 1
            if got:
                fn_hit += 1
            rows.append((ent, name, got, tot))
        return dict(insns=len(hit), insns_all=len(self.insns), bank=bank, bank_all=bank_all, cond=cond, both=both,
                    one=one, fn_hit=fn_hit, fn_all=len(self.funcs), rows=rows, hitset=hitset)


def trace_one_tick(e, depth, maxc, skip=()):
    ring = collections.deque(maxlen=depth)
    end = e.cycles() + maxc
    tick0 = e.rg(0x0FD320) << 8 | e.rg(0x0FD321)
    while e.cycles() < end:
        r = e.regs()
        g = e.l2g(r.pc)
        ring.append('%06X %-20s A=%02X B=%02X X=%04X Y=%04X SP=%04X CCR=%02X PP=%02X GP=%02X' % (
            g, e.read(g, 6).hex(' '), r.a, r.b, r.x, r.y, r.sp, r.ccr & 0xFF, r.ppage, r.gpage))
        if e.rg(g) == 0x00 and g not in skip:
            print('\n'.join(ring))
            print('first BGND at %06X, cycle %d' % (g, e.cycles()))
            return
        if e.step() == HALT:
            print('\n'.join(ring)); print('halt', e.halt_reason()); return
        if (e.rg(0x0FD320) << 8 | e.rg(0x0FD321)) != tick0 and depth < 0:
            return
    print('\n'.join(list(ring)[-80:]))
    print('COPCTL=%02X ARMCOP=%02X RAM D000=%02X%02X' % (e.rg(0x3C), e.rg(0x3F), e.rg(0x0FD000), e.rg(0x0FD001)))
    print('no BGND within tick; cycles exhausted' if e.cycles() >= end else '')


ATD_SUPPLY = 2000              # ATD0·ATD2 (12비트 입력, 원본은 8비트로 읽음)
PE3 = (0x0008, 0x08)           # PORTE 비트 3: SPAS 스위치, 놓은 상태 High
FEEDBACK = ((6, 0x80), (8, 0x40))  # ATD ch6 ← PTP 비트 7, ch8 ← PTP 비트 6 (notes/emu.md §8.5)


def set_echoes(e, step):
    """에코 패턴: 가까움(0.6–1.8 ms) → 멂(6–12 ms) → 두 개 → 없음"""
    kind = step % 4
    for ch in range(8):
        if kind == 0:
            p = [(600 + 150 * ch, 250)]
        elif kind == 1:
            p = [(6000 + 800 * ch, 400)]
        elif kind == 2:
            p = [(1200 + 300 * ch, 200), (8000, 500)]
        else:
            p = []
        e.us_set_echo(ch, p)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--ticks-scale', type=float, default=1.0)
    ap.add_argument('--bgnd-halt', action='store_true', help='BGND 에서 멈춘다')
    ap.add_argument('--hang-halt', action='store_true', help='자기 분기 대기(COP 리셋 대기)에서 멈춘다(기본: 리셋)')
    ap.add_argument('--trace-tick', type=int, default=-1, help='이 틱은 한 명령씩 실행해 첫 BGND 직전 명령을 출력한다')
    ap.add_argument('--trace-depth', type=int, default=300)
    ap.add_argument('--trace-skip', default='', help='추적에서 건너뛸 BGND 주소(16진, 쉼표)')
    a = ap.parse_args()
    sc = a.ticks_scale
    phases = [('silent', 100), ('idle', 500), ('drive', 600), ('faults', 15 * 40), ('switch', 500),
              ('diag', len(DIAG) * 30), ('dropout', 300), ('recover', 300)]
    phases = [(n, max(1, int(t * sc))) for n, t in phases]

    e = Emu()
    e.reset()
    e.set_bgnd_halt(a.bgnd_halt)
    e.set_hang_reset(not a.hang_halt)
    e.atd_set(0, ATD_SUPPLY)
    e.atd_set(2, ATD_SUPPLY)
    e.port_input(PE3[0], PE3[1], PE3[1])
    for ch, mask in FEEDBACK:                                  # PP7·PP6 출력 피드백(없으면 고장 52·55)
        e.atd_link(ch, 0x258, mask, ATD_SUPPLY)
    cov = Coverage()
    veh = Vehicle()
    traps = {}
    tp = ROOT / 'build/bgnd_traps.csv'
    if tp.exists():
        with tp.open(encoding='utf-8') as f:
            for row in csv.DictReader(f):
                traps[int(row['address'], 16)] = (row['local'], row['kind'], row['function'])

    tick = 0
    tx_all, tx_rows = collections.Counter(), []
    lines = []
    sent = collections.Counter()
    prev_hit = set()
    handler_g = {cid: g_of(h) for cid, h in RX_HANDLERS.items()}
    diag_pending = []
    halted = None
    MAXC = 5_000_000   # 틱 하나의 사이클 상한(정상은 약 24만)
    TICK_CYCLES = 240_000
    tick_mode = True
    lines_mode = []
    hang0 = 0

    def pump_tx(phase_tx):
        while (fr := e.can_pop_tx()) is not None:
            cid, data, cyc = fr
            tx_all[cid] += 1
            phase_tx[cid] += 1
            tx_rows.append((tick, f'{cid:03X}', data.hex(' ')))
            if cid == DIAG_TX and data and data[0] >> 4 == 1:     # 다중 프레임 응답의 첫 프레임 → 흐름 제어
                e.can_push(0x7B1, [0x30, 0x00, 0x00, 0, 0, 0, 0, 0])
                sent[0x7B1] += 1

    for name, nt in phases:
        phase_tx = collections.Counter()
        rx0 = e.can_rx_stats()
        b0 = e.bgnd_log()[1]
        c0 = e.cycles()
        for k in range(nt):
            # 차량 상태
            if name == 'drive':
                f = k / nt
                veh.reverse = f > 0.6
                veh.speed = int(1500 * (f if f < 0.3 else 0.3 if f < 0.6 else (1 - f)))
                veh.angle = int(4000 * ((k % 200) / 100 - 1))
            elif name in ('idle', 'recover'):
                veh.speed, veh.reverse, veh.angle = 0, False, 0
            veh.fault = FAULTS[k // 40] if name == 'faults' else None
            if k % 50 == 0:
                set_echoes(e, tick // 50)
            if name == 'switch':
                if k in (0, 150):
                    e.port_input(PE3[0], PE3[1], 0)            # 누름(Low 20 틱)
                elif k in (20, 170):
                    e.port_input(PE3[0], PE3[1], PE3[1])
                elif k == 300:
                    e.atd_set(0, 1100)                         # [34FD] = 4A → 전원 상태 0, 센서 꺼짐
                elif k == 400:
                    e.atd_set(0, ATD_SUPPLY)
            bus_on = name not in ('silent', 'dropout')
            if bus_on:
                for cid in FAST:
                    e.can_push(cid, veh.frame(cid, tick))
                    sent[cid] += 1
                if tick % 10 == 0:
                    for cid in SLOW:
                        e.can_push(cid, veh.frame(cid, tick)[:DLC.get(cid, 8)])
                        sent[cid] += 1
            if name == 'diag' and k % 30 == 0:
                cid, req = DIAG[k // 30]
                e.can_push(cid, (req + [0] * 8)[:8])
                sent[cid] += 1
            if tick == a.trace_tick:
                trace_one_tick(e, a.trace_depth, MAXC * 10,
                               {int(x, 16) for x in a.trace_skip.split(',') if x})
                return 2
            if tick_mode:
                done = e.run_ticks(1, MAXC)
                if done == 0 and e.state() != HALT:
                    # 앱 스케줄러 틱이 멈췄다(부트로더로 넘어간 경우 등): 이후는 평균 틱 길이만큼 사이클로 진행한다
                    tick_mode = False
                    r = e.regs()
                    lines_mode.append(f'tick counter stopped at tick {tick}, PC {e.l2g(r.pc):06X}; '
                                      f'continuing by {TICK_CYCLES:,} cycles per tick')
            else:
                e.run_cycles(TICK_CYCLES)
            tick += 1
            pump_tx(phase_tx)
            if e.state() == HALT:
                halted = e.halt_reason()
                break
        st = cov.stats(e.cover())
        new = len(st['hitset'] - prev_hit)
        prev_hit = st['hitset']
        rx1 = e.can_rx_stats()
        bl, btot = e.bgnd_log()
        hl, htot = e.hang_log()
        lines.append(f'[{name}] ticks {nt}, cycles {e.cycles() - c0:,}, rx accepted {rx1[0] - rx0[0]}, '
                     f'filtered {rx1[1] - rx0[1]}, queue full {rx1[2] - rx0[2]}, BGND {btot - b0}, '
                     f'reset waits {htot - hang0}')
        for pc, cyc, tk in hl[hang0:htot]:
            lines.append(f'    reset wait (branch to self) at {pc:06X}, cycle {cyc:,}, tick counter {tk} -> warm reset')
        hang0 = htot
        lines.extend('    ' + x for x in lines_mode)
        lines_mode.clear()
        lines.append('    tx ' + (', '.join(f'{c:03X}x{n}' for c, n in sorted(phase_tx.items())) or 'none'))
        lines.append(f'    coverage {st["insns"]:,}/{st["insns_all"]:,} instructions (+{new:,}), '
                     f'functions {st["fn_hit"]}/{st["fn_all"]}, conditional both ways {st["both"]}/{st["cond"]}')
        if halted:
            lines.append(f'    HALT: {halted}')
            break

    st = cov.stats(e.cover())
    out = ROOT / 'build/emu'
    # 실행했지만 Ghidra 명령 목록에 없는 시작 주소 → SpasAddExecEntries 입력 형식(address,entry)
    cmap = e.cover()
    known = set(cov.insns)
    gaps, executed = [], []
    for o, v in enumerate(cmap):
        if v & COV_EXEC:
            page = 0xE0 + o // 0x4000 if o < 0x20000 else 0xF0 + (o - 0x20000) // 0x4000
            g = 0x400000 | page << 14 | (o & 0x3FFF)
            executed.append(g)
            if g not in known:
                gaps.append((g, 1 if v & 0x10 else 0))
    (out / 'run_can_exec.txt').write_text(''.join(f'{g:06X}\n' for g in executed), encoding='utf-8')
    ind = e.indirect_log()
    with (out / 'run_can_indirect.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['src', 'dst', 'count', 'src_bytes'])
        for src, dst, n in ind:
            w.writerow([f'{src:06X}', f'{dst:06X}', n, e.read(src, 4).hex(' ')])
    with (out / 'run_can_gaps.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['address', 'entry'])
        w.writerows((f'{g:06X}', ent) for g, ent in gaps)
    with (out / 'run_can_functions.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['entry', 'name', 'executed', 'instructions'])
        for ent, name, got, tot in sorted(st['rows'], key=lambda r: r[0]):
            w.writerow([f'{ent:06X}', name, got, tot])
    with (out / 'run_can_tx.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['tick', 'id', 'data'])
        w.writerows(tx_rows)

    hdr = [f'run_can: {tick} ticks, {e.cycles():,} cycles, {e.insns():,} instructions, state '
           f'{["running", "wait", "stop", "halt"][e.state()]}']
    hdr.append('sent rx frames: ' + ', '.join(f'{c:03X}x{n}' for c, n in sorted(sent.items())))
    hdr.append('tx frames: ' + ', '.join(f'{c:03X}x{n}' for c, n in sorted(tx_all.items())))
    reached = [f'{cid:03X}' for cid, g in handler_g.items() if e.cover()[pflash_offset(g)] & COV_EXEC]
    missed = [f'{cid:03X}({RX_HANDLERS[cid]})' for cid, g in handler_g.items()
              if not e.cover()[pflash_offset(g)] & COV_EXEC]
    hdr.append(f'rx handlers reached {len(reached)}/{len(handler_g)}: {" ".join(reached)}'
               + (f'; not reached {" ".join(missed)}' if missed else ''))
    bl, btot = e.bgnd_log()
    hdr.append(f'BGND hit {btot}')
    seen = collections.OrderedDict()
    for pc, cyc, tk in bl:
        if pc not in seen:
            seen[pc] = [0, tk, cyc]
        seen[pc][0] += 1
    for pc, (n, tk, cyc) in seen.items():
        loc, kind, fn = traps.get(pc, ('?', 'unlisted', ''))
        hdr.append(f'  BGND {pc:06X} {loc} {kind} x{n} first tick-counter {tk} cycle {cyc:,} {fn}')
    hdr.append(f'coverage: instructions {st["insns"]:,}/{st["insns_all"]:,} ({100 * st["insns"] / st["insns_all"]:.1f}%), '
               f'functions {st["fn_hit"]}/{st["fn_all"]}, conditional branches both ways {st["both"]}/{st["cond"]} '
               f'(one way {st["one"]})')
    hdr.append(f'executed instruction starts not in Ghidra: {len(gaps)} '
               f'(call/interrupt entries {sum(x for _, x in gaps)}) -> build/emu/run_can_gaps.csv')
    hl, htot = e.hang_log()
    hdr.append(f'reset waits (branch to self, warm reset): {htot}')
    hdr.append('  by bank: ' + ', '.join(f'{b} {st["bank"][b]}/{n}' for b, n in sorted(st['bank_all'].items())))
    text = '\n'.join(hdr + [''] + lines)
    print(text)
    (out / 'run_can_summary.txt').write_text(text + '\n', encoding='utf-8')
    return 1 if halted else 0


if __name__ == '__main__':
    sys.exit(main())
