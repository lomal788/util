"""Ghidra 가 디스어셈블한 명령 전부를 에뮬레이터에서 하나씩 실행해 디코딩을 대조한다.

  python tools/emu/check_static.py [build/insns.csv]

명령마다 PPAGE 창(8000–BFFF)에 PC 를 두고, 레지스터를 고정값(X=Y=2100, SP=3F00, D=0, CCR=D0)으로 둔 채 한 단계 실행한다.
- 순차 명령(Ghidra flow=0): 실행 뒤 PC - 시작 PC 가 Ghidra 길이와 같아야 한다.
- 정적 대상이 있는 분기·호출(flow=1): NZVC 16가지 × A/B/X/Y 값 3가지로 실행해, 도착한 글로벌 PC 가 모두
  {다음 명령, Ghidra 대상} 안에 있어야 한다. 대상에 한 번도 가지 않았으면(메모리 조건 분기 등) unreached 로만 센다.
- 간접 분기·복귀(대상 없음), 인덱스 JMP/JSR/CALL 은 도착지가 상태에 달려 있어 실행만 한다.
- SWI 는 Ghidra 가 벡터 주소(FFF6)를 대상으로 두므로 벡터에 든 주소와 비교한다.
- BGND 는 BDM 이 꺼진 실차처럼 다음 바이트로 진행하는지 따로 센다(Ghidra 는 흐름 끝으로 둔다).
- 멈춤 이유로 미구현을 센다: undefined opcode / unimplemented ....
- 상태에 따라 나는 멈춤(Flash 명령 등)은 runtime 으로 따로 센다.
결과는 니모닉별 표로 build/emu/static_check.csv 에 쓴다.
"""
import collections
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import ROOT, Emu, Regs, HALT, pflash_offset  # noqa: E402


def main(path):
    lines = Path(path).read_text(encoding='utf-8').splitlines()
    if not lines[-1].startswith('# complete'):
        sys.exit(f'{path}: incomplete export')
    e = Emu()
    stats = collections.defaultdict(lambda: collections.Counter())
    bad_len, bad_flow, unimpl, runtime = [], [], [], []
    base = Regs(a=0, b=0, x=0x2100, y=0x2100, sp=0x3F00, ccr=0xD0, rpage=0xFD, epage=0xFE, gpage=0x0F, direct=0x10)
    for ln in lines[1:-1]:
        a, n, flow, tg, mn = ln.split(',', 4)
        g, n, flow = int(a, 16), int(n), int(flow)
        targets = {int(t, 16) for t in tg.split()}
        r = Regs.from_buffer_copy(base)
        r.ppage = (g >> 14) & 0xFF
        r.pc = 0x8000 | (g & 0x3FFF)
        s = stats[mn]
        s['total'] += 1
        op = e.pflash[pflash_offset(g)]
        if mn == 'SWI':
            # Ghidra 는 SWI 의 흐름을 벡터 주소(FFF6)로 둔다. 실제 도착지는 벡터에 든 주소다.
            vec = e.pflash[pflash_offset(0x7FFFF6)] << 8 | e.pflash[pflash_offset(0x7FFFF7)]
            targets = {e.l2g(vec)}
        elif op in (0x05, 0x15) or (op == 0x4B):
            # 인덱스 JMP/JSR/CALL: 도착지가 레지스터·메모리에 달려 있다. Ghidra 대상은 점프 표 분석 결과라 비교하지 않는다.
            targets = set()
        if flow == 1 and targets:
            allowed, seen, why = targets | {g + n}, set(), None
            for v8, v16 in ((0, 0), (1, 1), (0xFF, 0xFFFF)):
                for nzvc in range(16):
                    q = Regs.from_buffer_copy(r)
                    q.a = q.b = v8
                    q.x = q.y = v16
                    q.ccr = 0xD0 | nzvc
                    e.set_regs(q)
                    e.step()
                    if e.state() == HALT:
                        if e.halt_reason().startswith('branch to self'):
                            seen.add(g)     # 자기 자신으로 가는 분기: 에뮬레이터가 COP 리셋 대기로 멈춘다
                            continue
                        why = e.halt_reason()
                        break
                    seen.add(e.gpc())
                if why:
                    break
            if why:
                s['unimplemented'] += 1
                unimpl.append((g, mn, why))
            elif not seen <= allowed:
                s['flow_bad'] += 1
                bad_flow.append((g, mn, sorted(allowed), sorted(seen - allowed)))
            else:
                s['flow_ok'] += 1
                if not seen & targets:
                    s['unreached'] += 1
            continue
        e.set_regs(r)
        e.step()
        if e.state() == HALT:
            why = e.halt_reason()
            if why.startswith(('undefined', 'unimplemented fuzzy', 'unimplemented MEM', 'BGND', 'unimplemented TFR',
                               'bad loop')):
                s['unimplemented'] += 1
                unimpl.append((g, mn, why))
            else:
                s['runtime'] += 1
                runtime.append((g, mn, why))
            continue
        if mn == 'BGND':
            # Ghidra 는 BGND 를 흐름 끝으로 둔다. 에뮬레이터는 BDM 이 꺼진 실차처럼 다음 바이트로 진행한다.
            got = (e.regs().pc - r.pc) & 0xFFFF
            s['bgnd_pass' if got == 1 else 'len_bad'] += 1
            if got != 1:
                bad_len.append((g, mn, 1, got))
            continue
        if flow == 0:
            got = (e.regs().pc - r.pc) & 0xFFFF
            if got == n:
                s['len_ok'] += 1
            else:
                s['len_bad'] += 1
                bad_len.append((g, mn, n, got))
        else:
            s['indirect'] += 1
    out = ROOT / 'build/emu/static_check.csv'
    cols = ['total', 'len_ok', 'len_bad', 'flow_ok', 'flow_bad', 'unreached', 'indirect', 'bgnd_pass', 'unimplemented',
            'runtime']
    with out.open('w', encoding='utf-8') as f:
        f.write('mnemonic,' + ','.join(cols) + '\n')
        for mn in sorted(stats):
            f.write(mn + ',' + ','.join(str(stats[mn][c]) for c in cols) + '\n')
    tot = collections.Counter()
    for s in stats.values():
        tot.update(s)
    print(f"instructions {tot['total']}, mnemonics {len(stats)}")
    print(f"  sequential length match {tot['len_ok']}, mismatch {tot['len_bad']}")
    print(f"  static branch/call target match {tot['flow_ok']}, mismatch {tot['flow_bad']} "
          f"(target never taken with test states {tot['unreached']})")
    print(f"  indirect jump/return (executed only) {tot['indirect']}")
    print(f"  BGND passed through to next byte (BDM disabled) {tot['bgnd_pass']}")
    print(f"  unimplemented {tot['unimplemented']}, runtime halt {tot['runtime']}")
    by = collections.Counter(mn for _, mn, _ in unimpl)
    print('  unimplemented by mnemonic: ' + ', '.join(f'{k} {v}' for k, v in by.most_common()))
    for g, mn, n, got in bad_len[:30]:
        print(f'  len {g:06X} {mn} ghidra={n} emu={got}')
    for g, mn, allowed, extra in bad_flow[:30]:
        print(f'  flow {g:06X} {mn} allowed={[hex(x) for x in allowed]} emu={[hex(x) for x in extra]}')
    for g, mn, why in runtime[:10]:
        print(f'  runtime {g:06X} {mn}: {why}')
    print(f'table -> {out}')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else str(ROOT / 'build/insns.csv'))
