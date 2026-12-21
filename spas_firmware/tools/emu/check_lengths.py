"""에뮬레이터가 실행한 명령 길이를 Ghidra 디스어셈블과 대조한다.

  python tools/emu/check_lengths.py build/insns.csv build/emu/lens.csv [build/emu/exec_gaps.csv]

insns.csv: tools/ghidra/SpasExportInsns.java 출력. lens.csv: emu_run -L 출력(P-Flash 오프셋, 관찰한 길이 비트마스크,
호출·인터럽트 진입 여부).
세 번째 인자를 주면 디스어셈블되지 않은 곳에서 실행한 주소를 csv(address,entry)로 쓴다. tools/ghidra/SpasAddExecEntries.java 입력.
- 순차 명령(flow=0): 관찰한 길이가 Ghidra 길이 하나뿐이어야 한다.
- 분기 명령(flow=1)은 분기한 거리와 길이를 구분할 수 없어 건너뛴다.
- Ghidra 명령 시작이 아닌 곳을 실행했으면 따로 보고한다. 다른 Ghidra 명령의 중간이면 'inside', 디스어셈블되지 않은 곳이면 'gap'.
"""
import sys


def glob_of(off):
    if off < 0x20000:
        page, a = 0xE0 + off // 0x4000, off % 0x4000
    else:
        page, a = 0xF0 + (off - 0x20000) // 0x4000, (off - 0x20000) % 0x4000
    return 0x400000 | page << 14 | a


def main(insns_path, lens_path, gaps_path=None):
    ins = {}
    lines = open(insns_path, encoding='utf-8').read().splitlines()
    if not lines[-1].startswith('# complete'):
        sys.exit(f'{insns_path}: incomplete export')
    for ln in lines[1:-1]:
        a, n, flow, _, mn = ln.split(',', 4)
        ins[int(a, 16)] = (int(n), int(flow), mn)
    bad, unknown, checked = [], [], 0
    entry = set()
    for ln in open(lens_path, encoding='utf-8').read().splitlines()[1:]:
        f = ln.split(',')
        o, m = int(f[0], 16), int(f[1], 16)
        g = glob_of(o)
        if len(f) > 2 and f[2] == '1':
            entry.add(g)
        seen = {k + 1 for k in range(8) if m >> k & 1}
        if g not in ins:
            unknown.append((g, seen))
            continue
        n, flow, mn = ins[g]
        checked += 1
        if flow == 0 and seen != {n}:
            bad.append((g, mn, n, seen))

    print(f'checked {checked} instructions, mismatches {len(bad)}, not an instruction start in Ghidra {len(unknown)}')
    for g, mn, n, seen in bad[:40]:
        print(f'  {g:06X} {mn:8s} ghidra={n} emu={sorted(seen)}')
    starts = sorted(ins)
    import bisect
    inside = []
    for g, seen in unknown:
        i = bisect.bisect_right(starts, g) - 1
        if i >= 0 and starts[i] + ins[starts[i]][0] > g:
            inside.append((g, starts[i], ins[starts[i]], seen))
    print(f'  of those inside another Ghidra instruction: {len(inside)}, in undisassembled gaps: {len(unknown) - len(inside)}')
    for g, s0, (n, flow, mn), seen in inside[:20]:
        print(f'  {g:06X} inside {s0:06X} {mn} len {n}, emu={sorted(seen)}')
    gaps = [g for g, _ in unknown if g not in {x[0] for x in inside}]
    if gaps_path:
        with open(gaps_path, 'w', encoding='utf-8') as f:
            f.write('address,entry\n')
            for g in sorted(gaps):
                f.write(f'{g:06X},{1 if g in entry else 0}\n')
        print(f'  wrote {len(gaps)} gap addresses ({sum(g in entry for g in gaps)} call/interrupt entries) to {gaps_path}')
    runs = []
    for g in gaps:
        if runs and g - runs[-1][1] <= 8:
            runs[-1][1] = g
        else:
            runs.append([g, g])
    print('  gap runs: ' + ' '.join(f'{a:06X}-{b:06X}' for a, b in runs[:40]))
    return 1 if bad or unknown else 0


if __name__ == '__main__':
    sys.exit(main(*sys.argv[1:4]))
