"""BGND(0x00) 명령을 오류 트랩으로 분류한다. 데이터로 단정하지 않는다.

  python tools/emu/bgnd_report.py

입력: build/bgnd.csv (tools/ghidra/SpasExportBgnd.java), build/insns.csv, org/P-Flash.bin(에뮬레이터 경유)
출력: build/bgnd_traps.csv  (address,local,kind,function,via,next_byte)

분류(kind):
- vector_default : 앱 벡터 표(FD:7F10-7FFF)가 가리키는 기본 처리 함수. 처리 함수가 없는 인터럽트가 오면 여기로 온다.
- assert         : 조건 분기(또는 루프 명령)가 BGND 를 건너뛰는 자리. 조건이 거짓일 때만 BGND 를 밟는다.
                   대부분 `B?? +2; 00(BGND); A7(NOP)` 꼴이다.
- error_branch   : 분기(BRA/Bcc/JMP 등)로 들어오는 BGND. 오류 경로의 끝(예: 앱 시작 코드의 RAM 시험 실패 7FCED8).
- fallthrough    : 조건 분기가 아닌 명령 다음에 흘러 들어오는 BGND.
- unreferenced   : 들어오는 흐름이나 참조를 찾지 못한 BGND.

참고(CPU12 참조 매뉴얼 6.7 BGND): BDM 이 꺼져 있으면(일반 단일 칩 모드의 리셋값 ENBDM=0) BGND 는 BDM 펌웨어를 거쳐
바로 사용자 프로그램으로 돌아오고, 복귀 주소는 BGND 다음 명령이다. 즉 실차에서는 멈추지 않고 지나간다.
디버거가 붙어 BDM 이 켜져 있을 때만 멈춘다.
"""
import collections
import csv
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emu import Emu  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
COND = {'BNE', 'BEQ', 'BCC', 'BCS', 'BHI', 'BLS', 'BGE', 'BLT', 'BGT', 'BLE', 'BPL', 'BMI', 'BVC', 'BVS',
        'BRSET', 'BRCLR', 'DBEQ', 'DBNE', 'TBEQ', 'TBNE', 'IBEQ', 'IBNE'}


def main():
    e = Emu()
    ins = {}
    for ln in open(ROOT / 'build/insns.csv', encoding='utf-8').read().splitlines()[1:-1]:
        a, n, f, t, mn = ln.split(',', 4)
        ins[int(a, 16)] = (int(n), t, mn)
    vec = e.read(0x7F7F10, 0xF0)
    vec_targets = collections.Counter(0x7F0000 | vec[i] << 8 | vec[i + 1] for i in range(0, 0xF0, 2))

    out, kinds = [], collections.Counter()
    for r in csv.DictReader(open(ROOT / 'build/bgnd.csv', encoding='utf-8')):
        a = int(r['address'], 16)
        nb = e.rg(a + 1)
        via = ''
        if a in vec_targets:
            kind, via = 'vector_default', f'{vec_targets[a]} vectors'
        elif r['fall_from'] and r['prev_mnemonic'].upper().lstrip('L') in COND | {'BRSET', 'BRCLR'} | {m[1:] for m in COND}:
            p = int(r['fall_from'], 16)
            kind = 'assert'
            via = f'{r["prev_mnemonic"]}@{p:06X}'
        elif r['flow_refs']:
            kind, via = 'error_branch', 'from ' + r['flow_refs']
        elif r['fall_from']:
            kind, via = 'fallthrough', f'{r["prev_mnemonic"]}@{r["fall_from"]}'
        else:
            kind = 'unreferenced'
        # 조건 분기 뒤인데 다른 곳에서도 분기해 들어오면 함께 적는다
        if kind == 'assert' and r['flow_refs']:
            via += ' +from ' + r['flow_refs']
        kinds[kind] += 1
        out.append((r['address'], r['local'], kind, r['function'], via, f'{nb:02X}'))

    with open(ROOT / 'build/bgnd_traps.csv', 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['address', 'local', 'kind', 'function', 'via', 'next_byte'])
        w.writerows(out)
    funcs = {o[3] for o in out if o[3]}
    print(f'BGND {len(out)} in {len(funcs)} functions: ' + ', '.join(f'{k} {v}' for k, v in kinds.most_common()))
    nop_after = sum(1 for o in out if o[5] == 'A7')
    print(f'  followed by NOP(A7): {nop_after}')
    by_kind_nop = collections.Counter(o[2] for o in out if o[5] == 'A7')
    print('  NOP-after by kind: ' + ', '.join(f'{k} {v}' for k, v in by_kind_nop.most_common()))
    print('  vector_default: ' + ' '.join(f'{o[0]}({o[4]})' for o in out if o[2] == 'vector_default'))
    print('  -> build/bgnd_traps.csv')


if __name__ == '__main__':
    main()
