"""legacy/ 분석 자료에서 근거가 있는 이름만 골라 config/symbols.csv 에 더한다.

근거로 인정하는 것
  1. ROM 표를 추출한 legacy csv: CAN 송수신 표, 진단 서비스 표, 스케줄러 표, 벡터 표, 초음파 표
  2. legacy C 함수 바로 위 주석이 원본 주소 하나로 시작하는 경우 (범위, 목록, "after"·"to" 등은 제외)
     단어 하나짜리 이름(first, table, age 등)은 모듈 안에서만 의미가 있어 제외한다.
  3. legacy 문서 표에서 주소 하나에 역할을 적은 행 (CURATED). 이름은 그 역할을 영어로 옮긴 것이다.
     표 행에 legacy 식별자가 있으면 그 식별자를 쓴다.

규칙
  - 기존 config/symbols.csv 의 행(Ghidra 에서 붙인 이름 포함)은 바꾸지 않는다.
  - 한 주소에 서로 다른 이름이 나오면 어느 것도 넣지 않는다. 단, 3번(옮긴 이름)은 1·2번 이름이 있으면 그쪽에 양보한다.
  - 한 이름이 여러 주소에 나오면 어느 것도 넣지 않는다.
  - func 는 Ghidra 함수 경계(build/functions.csv)로 검증한다. 다른 함수의 중간 주소면
    2·3번 출처는 함수 안 라벨(kind=label)로 넣고, 1번(ROM 표) 출처는 넣지 않는다.
    legacy 는 함수 중간의 코드 조각을 별도 C 함수로 옮긴 경우가 있다. 2026-12-21 에 10개를 확인했는데
    모두 CALL·점프 표 진입이 없고 같은 함수 안의 분기나 직전 명령에서 이어지는 주소였다.
  - 넣지 않은 것은 사유와 함께 config/symbol_conflicts.csv 에 남긴다.

사용
  powershell -File tools/ghidra/sync.ps1 -Export     # Ghidra 이름 → csv, 함수 경계 → build/functions.csv
  python tools/legacy_names.py                        # legacy 이름 병합, 충돌 목록
  powershell -File tools/ghidra/sync.ps1 -Import     # csv → Ghidra
"""
from __future__ import annotations

import csv
import re
import sys
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LEGACY = ROOT / 'legacy'
SYMBOLS = ROOT / 'config' / 'symbols.csv'
CONFLICTS = ROOT / 'config' / 'symbol_conflicts.csv'
FUNCTIONS = ROOT / 'build' / 'functions.csv'

PG = re.compile(r'\b(E[0-7]|F[0-9A-F]):([0-9A-F]{4})\b')
IDENT = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')


# ---------------------------------------------------------------- 주소 변환

def flash(page: int, cpu: int) -> int:
    """페이지:CPU 주소 → 글로벌 주소."""
    return 0x400000 | (page << 14) | (cpu & 0x3FFF)


def pg(text: str) -> int:
    m = PG.fullmatch(text.strip())
    if not m:
        raise ValueError(f'not a page:address: {text!r}')
    return flash(int(m.group(1), 16), int(m.group(2), 16))


def cpu_fixed(cpu: int) -> int:
    """고정 창의 CPU 주소(FD: 4000–7FFF, FF: C000–FFFF) → 글로벌."""
    if 0x4000 <= cpu < 0x8000:
        return flash(0xFD, cpu)
    if cpu >= 0xC000:
        return flash(0xFF, cpu)
    raise ValueError(f'not a fixed-page CPU address: {cpu:04X}')


def ram(cpu: int) -> int:
    """CPU RAM 주소 → 글로벌. 1000–1FFF 는 RPAGE=FD 창, 2000–3FFF 는 고정 FE·FF."""
    if 0x1000 <= cpu < 0x2000:
        return 0x0FD000 + (cpu - 0x1000)
    if 0x2000 <= cpu < 0x4000:
        return 0x0FE000 + (cpu - 0x2000)
    raise ValueError(f'not a RAM CPU address: {cpu:04X}')


def file_offset(off: int) -> int:
    """P-Flash.bin 오프셋 → 글로벌 (E0–E7 은 0x780000, F0–FF 는 0x7C0000 부터)."""
    return (0x780000 if off < 0x20000 else 0x7A0000) + off


def local(g: int) -> str:
    if not (0x780000 <= g < 0x7A0000 or 0x7C0000 <= g < 0x800000):
        return ''
    page, off = (g >> 14) & 0xFF, g & 0x3FFF
    cpu = 0x4000 + off if page == 0xFD else 0xC000 + off if page == 0xFF else 0x8000 + off
    return f'{page:02X}:{cpu:04X}'


# ---------------------------------------------------------------- 후보

@dataclass
class Cand:
    addr: int
    kind: str      # func / data / label
    name: str
    source: str    # legacy/...:줄
    tier: int      # 1 = 표·legacy 식별자, 2 = 문서 설명을 옮긴 이름
    fragment: bool = False  # legacy C·문서 행: 함수 중간이면 라벨로 넣는다


def rel(p: Path, line: int | str) -> str:
    return f'{p.relative_to(ROOT).as_posix()}:{line}'


def read_csv(p: Path):
    with p.open(encoding='utf-8-sig', newline='') as f:
        for i, row in enumerate(csv.DictReader(f), start=2):
            yield i, row


def routes() -> list[Cand]:
    p = LEGACY / 'docs/CanCore/routes.csv'
    out, tx_cb = [], defaultdict(list)
    for i, r in read_csv(p):
        cid = r['ID_hex'].lower().removeprefix('0x')
        d = r['direction'].lower()
        if r['RAM']:
            out.append(Cand(ram(int(r['RAM'], 16)), 'data', f'can_{d}_{cid}_buf', rel(p, i), 1))
        if d == 'rx':
            h = r['pre'] or r['callback']
            if h:
                out.append(Cand(pg(h), 'func', f'can_rx_{cid}', rel(p, i), 1))
        elif r['callback']:
            tx_cb[r['callback']].append((i, cid))
    for h, rows in tx_cb.items():
        lines = [i for i, _ in rows]
        span = f'{lines[0]}' if len(lines) == 1 else f'{lines[0]}-{lines[-1]}'
        out.append(Cand(pg(h), 'func', 'can_tx_' + '_'.join(c for _, c in rows), rel(p, span), 1))
    # 플래그 바이트의 의미는 README 본문에 있다
    readme = LEGACY / 'docs/CanCore/README.md'
    for cpu, name, line, needle in ((0x372E, 'can_rx_new0', 29, '372E'), (0x372F, 'can_rx_new1', 29, '372F'),
                                    (0x3730, 'can_tx_done0', 51, '3730'), (0x3731, 'can_tx_done1', 51, '3731')):
        check_line(readme, line, needle)
        out.append(Cand(ram(cpu), 'data', name, rel(readme, line), 1))
    return out


def schedule() -> list[Cand]:
    p = LEGACY / 'docs/Boot/schedule.csv'
    out = []
    for i, r in read_csv(p):
        slot = r['슬롯']
        name = 'sched_common' if slot == '공통' else f'sched_slot{int(slot)}'
        out.append(Cand(pg(r['래퍼']), 'func', name, rel(p, i), 1))
        if slot == '0':
            out.append(Cand(cpu_fixed(int(r['테이블 위치'], 16)), 'data', 'sched_table', rel(p, i), 1))
    return out


VECTOR_NAMES = {'CAN0 수신': 'isr_can0_rx', 'CAN0 송신': 'isr_can0_tx', 'CAN0 웨이크업': 'isr_can0_wakeup',
                'CAN0 오류': 'isr_can0_error', 'XIRQ': 'isr_xirq', 'PLL LOCK': 'isr_pll_lock', '공통 처리': 'isr_common'}


def vectors() -> list[Cand]:
    p = LEGACY / 'docs/Boot/vectors.csv'
    out, seen, second = [], set(), []
    for i, r in read_csv(p):
        cls = r['분류']
        if not r['애플리케이션 진입']:
            continue
        entry = int(r['애플리케이션 진입'], 16)
        if r['두 번째 표 위치']:
            second.append((int(r['두 번째 표 위치'], 16), i))
        m = re.fullmatch(r'ECT (\d)', cls)
        name = f'isr_ect{m.group(1)}' if m else VECTOR_NAMES.get(cls)
        if name is None or name in seen:      # 리셋 계열(E2D0)은 _stext 로 이미 있다
            continue
        seen.add(name)
        out.append(Cand(cpu_fixed(entry), 'func', name, rel(p, i), 1))
    lo, line = min(second)
    out.append(Cand(cpu_fixed(lo), 'data', 'app_vector_table', rel(p, line), 1))
    return out


def services() -> list[Cand]:
    p = LEGACY / 'docs/CanCore/services25.csv'
    out, sid_of_row = [], {}
    for i, r in read_csv(p):
        sid = r['sid'].lower()
        sid_of_row[r['row']] = sid
        name = f'diag_sid{sid}_{r["selector"].lower()}' if sid == '10' else f'diag_sid{sid}'
        out.append(Cand(pg(r['target']), 'func', name, rel(p, i), 1))
        if r['row'] == '0':
            out.append(Cand(file_offset(int(r['offset'], 16)), 'data', 'diag_service_table', rel(p, i), 1))
    q = LEGACY / 'docs/CanCore/subservices103.csv'
    for i, r in read_csv(q):
        sid = sid_of_row[r['parent']]
        out.append(Cand(pg(r['target']), 'func', f'diag_sid{sid}_{r["selector"].lower()}', rel(q, i), 1))
        if i == 2:
            out.append(Cand(file_offset(int(r['offset'], 16)), 'data', 'diag_subservice_table', rel(q, i), 1))
    d = LEGACY / 'docs/CanCore/dtc98.csv'
    for i, r in read_csv(d):
        out.append(Cand(file_offset(int(r['offset'], 16)), 'data', 'dtc_descriptor_table', rel(d, i), 1))
        break
    return out


def ultrasound() -> list[Cand]:
    out = []
    p = LEGACY / 'docs/CanCore/ultrasound.csv'
    for i, r in read_csv(p):
        out.append(Cand(ram(int(r['history_RAM'], 16)), 'data', f'us_history_{int(r["logical_index"]):02d}', rel(p, i), 1))
    q = LEGACY / 'docs/StockStudy2/ultrasonic_dispatch.csv'
    for i, r in read_csv(q):
        n = int(r['id_dec'])
        out.append(Cand(ram(int(r['state_ram'], 16)), 'data', f'us_state_{n:02d}', rel(q, i), 1))
        out.append(Cand(ram(int(r['status_ram'], 16)), 'data', f'us_status_{n:02d}', rel(q, i), 1))
    return out


# legacy C: 주석이 주소 하나로 시작하고 바로 뒤에 함수 정의가 오는 경우
SINGLE = re.compile(r'^((?:E[0-7]|F[0-9A-F]):[0-9A-F]{4})(?:\s*\*/|\.(?:\s|$)|,\s+(?![0-9A-F]{4}\b)[a-z]|$)')
FUNC_DEF = re.compile(r'^\s*(?:static\s+)?(?:inline\s+)?(?:const\s+)?[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;]*$')
DECL_TRAIL = re.compile(r'^\s*[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;]*\)\s*;\s*/\*\s*(.*)$')


def legacy_c() -> list[Cand]:
    out = []
    for p in sorted((LEGACY / 'code').rglob('*')):
        if p.suffix not in ('.c', '.h'):
            continue
        lines = p.read_text(encoding='utf-8', errors='replace').splitlines()
        for i, line in enumerate(lines):
            s = line.strip()
            name = text = None
            if s.startswith('/*'):
                text = s[2:].strip()
                j = i
                while j < len(lines) and '*/' not in lines[j]:
                    j += 1
                k = j + 1
                while k < len(lines) and not lines[k].strip():
                    k += 1
                m = FUNC_DEF.match(lines[k]) if k < len(lines) else None
                name = m.group(1) if m else None
            else:
                m = DECL_TRAIL.match(line)
                if m:
                    name, text = m.group(1), m.group(2)
            if not name or not text:
                continue
            a = SINGLE.match(text)
            if not a or '_' not in name:
                continue
            out.append(Cand(pg(a.group(1)), 'func', name, rel(p, i + 1), 1, True))
    return out


# 문서 표의 주소 하나짜리 행. (파일, 줄, 주소, 이름, kind, tier)
# tier 1 은 표에 legacy 식별자가 그대로 있는 경우, tier 2 는 한국어 설명을 영어 이름으로 옮긴 경우.
CURATED = [
    ('docs/CanCore/diagnostic.md', 13, 'F5:BBC7', 'diag_poll', 'func', 2),
    ('docs/CanCore/diagnostic.md', 14, 'F5:BB5C', 'diag_timeout', 'func', 2),
    ('docs/CanCore/diagnostic.md', 15, 'F5:BBD5', 'diag_state', 'func', 2),
    ('docs/CanCore/diagnostic.md', 16, 'F5:B8C0', 'diag_select_service', 'func', 2),
    ('docs/CanCore/diagnostic.md', 17, 'F5:B7DD', 'diag_find_subitem', 'func', 2),
    ('docs/CanCore/diagnostic.md', 18, 'F5:B6E8', 'diag_mode_allowed', 'func', 2),
    ('docs/CanCore/diagnostic.md', 19, 'F5:B690', 'diag_mode_change', 'func', 2),
    ('docs/CanCore/diagnostic.md', 20, 'F5:B731', 'diag_transition_timer', 'func', 2),
    ('docs/CanCore/diagnostic.md', 21, 'F6:9C38', 'diag_mode_followup', 'func', 2),
    ('docs/CanCore/diagnostic.md', 45, 'F4:AC99', 'spas_halt_transport', 'label', 1),
    ('docs/CanCore/diagnostic.md', 46, 'F4:AC9B', 'spas_halt_bus', 'label', 1),
    ('docs/CanCore/diagnostic.md', 47, 'F6:9C23', 'spas_halt_diagnostic', 'label', 1),
    ('docs/CanCore/diagnostic.md', 48, 'F6:A2E5', 'spas_halt_completion', 'label', 1),
    ('docs/CanCore/network.md', 16, 'F4:9CA6', 'spas_net_init', 'func', 2),
    ('docs/CanCore/network.md', 18, 'F4:9D9D', 'spas_net_supervise', 'func', 2),
    ('docs/CanCore/network.md', 18, 'F6:9688', 'can_tx_timer', 'func', 2),
    ('docs/CanCore/network.md', 18, 'F5:BB53', 'diag_service', 'func', 2),
    ('docs/CanCore/network.md', 18, 'F9:8868', 'can_bus_state', 'func', 2),
    ('docs/CanCore/network.md', 19, 'F4:A604', 'spas_net_config_start', 'func', 2),
    ('docs/CanCore/network.md', 24, 'FD:4872', 'spas_net_done', 'func', 1),
    ('docs/CanCore/network.md', 30, 'FD:7DD8', 'can_rx_id_table', 'data', 2),
]


def check_line(p: Path, line: int, needle: str):
    text = p.read_text(encoding='utf-8').splitlines()[line - 1]
    if needle not in text:
        sys.exit(f'{rel(p, line)}: "{needle}" not found, update the source line')


def curated() -> list[Cand]:
    out = []
    for f, line, addr, name, kind, tier in CURATED:
        p = LEGACY / f
        check_line(p, line, addr)
        out.append(Cand(pg(addr), kind, name, rel(p, line), tier, True))
    return out


# ---------------------------------------------------------------- 병합

def load_symbols() -> list[dict]:
    if not SYMBOLS.is_file():
        return []
    with SYMBOLS.open(encoding='utf-8', newline='') as f:
        return [r for r in csv.DictReader(f) if r['address'] and not r['address'].startswith('#')]


def load_functions():
    if not FUNCTIONS.is_file():
        sys.exit(f'{FUNCTIONS} 가 없다. 먼저 tools/ghidra/sync.ps1 -Export 를 실행한다.')
    lines = FUNCTIONS.read_text(encoding='utf-8').splitlines()
    if not lines or not lines[-1].startswith('# complete'):
        sys.exit(f'{FUNCTIONS} 가 중간에 끊겼다. tools/ghidra/sync.ps1 -Export 를 다시 실행한다.')
    entries, ranges = {}, []
    with FUNCTIONS.open(encoding='utf-8', newline='') as f:
        for r in csv.DictReader(line for line in f if not line.startswith('#')):
            e = int(r['entry'], 16)
            entries[e] = r['name']
            ranges.append((int(r['start'], 16), int(r['end'], 16), e, r['name']))
    return entries, ranges


def main():
    cands = routes() + schedule() + vectors() + services() + ultrasound() + legacy_c() + curated()
    for c in cands:
        if not IDENT.match(c.name):
            sys.exit(f'bad identifier {c.name!r} from {c.source}')
    existing = load_symbols()
    by_addr_old = {int(r['address'], 16): r for r in existing}
    names_old = {r['name']: int(r['address'], 16) for r in existing}
    entries, ranges = load_functions()

    conflicts = []

    def reject(c: Cand, reason: str):
        conflicts.append((c.addr, c.name, c.kind, c.source, reason))

    # 같은 주소·같은 이름은 출처를 합친다
    merged: dict[tuple[int, str], Cand] = {}
    for c in cands:
        k = (c.addr, c.name)
        if k in merged:
            m = merged[k]
            m.source += ' ' + c.source
            m.tier = min(m.tier, c.tier)
            m.fragment = m.fragment and c.fragment
            if c.kind == 'func':
                m.kind = 'func'
        else:
            merged[k] = Cand(c.addr, c.kind, c.name, c.source, c.tier, c.fragment)

    # 주소별로 한 이름만 남긴다
    by_addr = defaultdict(list)
    for c in merged.values():
        by_addr[c.addr].append(c)
    chosen = []
    for addr, cs in by_addr.items():
        best = min(c.tier for c in cs)
        top = [c for c in cs if c.tier == best]
        for c in cs:
            if c.tier > best:
                reject(c, '대체됨: 같은 주소에 legacy 식별자 ' + '/'.join(t.name for t in top))
        if len(top) > 1:
            for c in top:
                reject(c, '같은 주소에 다른 legacy 이름: ' + '/'.join(t.name for t in top if t is not c))
            continue
        chosen.append(top[0])

    # 이름은 한 주소에만
    by_name = defaultdict(list)
    for c in chosen:
        by_name[c.name].append(c)
    unique = []
    for name, cs in by_name.items():
        if len(cs) > 1:
            for c in cs:
                reject(c, '같은 이름이 다른 주소에도 있음: ' + ' '.join(f'{o.addr:06X}' for o in cs if o is not c))
            continue
        unique.append(cs[0])

    added, kept_same, as_label = [], 0, []
    for c in sorted(unique, key=lambda c: c.addr):
        old = by_addr_old.get(c.addr)
        if old:
            if old['name'] == c.name:
                kept_same += 1
            else:
                reject(c, f'기존 이름 유지: {old["name"]} ({old.get("source") or "출처 없음"})')
            continue
        if c.name in names_old:
            reject(c, f'기존 symbols.csv 의 {names_old[c.name]:06X} 에서 이미 쓰는 이름')
            continue
        if c.kind == 'func':
            if not (0x780000 <= c.addr < 0x7A0000 or 0x7C0000 <= c.addr < 0x800000):
                reject(c, 'P-Flash 밖의 함수 주소')
                continue
            if c.addr not in entries:
                inside = [n for s, e, ent, n in ranges if s <= c.addr <= e and ent != c.addr]
                if inside and c.fragment:
                    # legacy 가 함수 중간의 코드 조각을 C 로 옮긴 경우. 함수를 쪼개지 않고 그 안의 라벨로 둔다.
                    c.kind = 'label'
                    as_label.append((c, inside[0]))
                elif inside:
                    reject(c, f'함수 중간 주소: {inside[0]} 안')
                    continue
        added.append(c)

    rows = existing + [{'address': f'{c.addr:06X}', 'local': local(c.addr), 'kind': c.kind,
                        'name': c.name, 'source': c.source} for c in added]
    rows.sort(key=lambda r: int(r['address'], 16))
    SYMBOLS.parent.mkdir(parents=True, exist_ok=True)
    with SYMBOLS.open('w', encoding='utf-8', newline='') as f:
        w = csv.DictWriter(f, ['address', 'local', 'kind', 'name', 'source'], lineterminator='\n')
        w.writeheader()
        for r in rows:
            w.writerow({k: r.get(k, '') for k in w.fieldnames})

    conflicts.sort(key=lambda r: (r[0], r[1]))
    with CONFLICTS.open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(['address', 'local', 'name', 'kind', 'source', 'reason'])
        for a, n, k, s, why in conflicts:
            w.writerow([f'{a:06X}', local(a), n, k, s, why])

    for c, fn in as_label:
        print(f'label inside {fn}: {c.addr:06X} {c.name}')
    print(f'candidates {len(cands)}, added {len(added)}, already present {kept_same}, '
          f'not added {len(conflicts)} → {CONFLICTS}')


if __name__ == '__main__':
    main()
