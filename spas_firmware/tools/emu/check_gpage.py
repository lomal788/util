"""Ghidra 가 G 명령마다 지정한 GPAGE(build/ghidra_gpage.csv)를 에뮬레이터 실행값과 대조한다.

  python tools/emu/check_gpage.py [명령 수, 기본 8000000]

리셋부터 실행하며 G 명령을 실행할 때의 GPAGE 를 모은다. source=dynamic 은 실행 중에 값이 정해지는 곳이라
불일치로 세지 않고 관찰값만 보여 준다.
"""
import collections
import csv
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import Emu  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]


def main(limit=8_000_000):
    gh = {int(r['address'], 16): (int(r['gpage'], 16), r['source'])
          for r in csv.DictReader(open(ROOT / 'build/ghidra_gpage.csv', encoding='utf-8'))}
    e = Emu()
    e.reset()
    obs = collections.defaultdict(set)
    for _ in range(limit):
        g = e.gpc()
        if g in gh:
            obs[g].add(e.regs().gpage)
        e.step()
    ok, bad, dyn = collections.Counter(), [], []
    for a, vals in sorted(obs.items()):
        v, src = gh[a]
        if src == 'dynamic':
            dyn.append((a, vals))
        elif vals == {v}:
            ok[src] += 1
        else:
            bad.append((a, src, v, vals))
    print(f'G instructions in Ghidra {len(gh)}, executed {len(obs)}; match {sum(ok.values())} {dict(ok)}, mismatch {len(bad)}')
    for a, src, v, vals in bad:
        print(f'  MISMATCH {a:06X} {src} ghidra={v:02X} emu={" ".join(f"{x:02X}" for x in sorted(vals))}')
    print(f'  dynamic (runtime value) executed {len(dyn)}: ' +
          ' '.join(f'{a:06X}={"/".join(f"{x:02X}" for x in sorted(vals))}' for a, vals in dyn))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(*(int(x) for x in sys.argv[1:2])))
