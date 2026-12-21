"""Summarise the frozen scope after verify.ps1, without promoting probe-only results."""
import csv
from pathlib import Path
from collections import Counter, defaultdict

here = Path(__file__).resolve().parent
docs = here.parent.parent/'docs/CanCore'

def read(path):
    with path.open(encoding='utf-8-sig',newline='') as f:
        return list(csv.DictReader(f))

def main():
    old=read(here/'network711.csv')
    spans={}
    for record in old:
        a=int(record['file_offset'],16)
        for i in range(a,a+int(record['bytes'])):
            assert i not in spans
            spans[i]=record['bank:entry']
    stats=Counter()
    groups=defaultdict(list)
    data=read(docs/'scope3523.csv')
    for r in data:
        n=int(r['bytes'])
        a=int(r['offset'],16)
        assert spans[a]==spans[a+n-1]
        if int(r['entry']):typ='entry'
        elif int(r['isolated_cases']):typ='probe'
        else:typ='static'
        stats[typ]+=n
        if typ!='entry':groups[spans[a],typ].append(r)
    assert sum(stats.values())==3523
    jumps=read(docs/'jump159.csv')
    assert len(jumps)==159 and len({j['offset'] for j in jumps})==159
    assert len({j['dispatch'] for j in jumps})==15
    print('dispatches 15, words 159, distinct targets',len(set(r['target'] for r in jumps)))
    print('target entries visited',sum(int(r['target_visited']) for r in jumps))
    print(dict(stats))
    notes={
        'E0:8000':'변환된 선택값의 기본 분기와 선택값 5 분기',
        'E0:85D7':'BE47 반환에 따른 바이트별 성공 누적 및 전체 성공',
        'E0:87E8':'입력 10 이상을 9로 제한',
        'E0:8809':'E0:813C는 CLRB, RTC이므로 이 호출에서 비영 반환 분기 미진입',
        'E0:8892':'세 복사본의 일치 관계로 선택하는 경로',
        'E0:9AF2':'10배 값의 FF 포화',
        'F3:8061':'88BA 또는 8435로 분기, 하위 호출 전체 미검증',
        'F3:8435':'26D5의 11 마스크가 0인 경우 8156과 8061 호출',
        'F3:88BA':'8835와 85D4 하위 호출 미포함',
        'F5:8DE6':'고정 표의 745F 비영 또는 7466 영 조건 불충족',
        'F5:B889':'3E 이하 검사 통과 후 80 비트 설정 분기는 양립 불가',
        'F6:876A':'동일한 스택 바이트를 다시 지우는 경로',
        'F6:87E6':'11A8 분류 예외 또는 후속 정리',
        'F6:BC04':'연속 구역의 끝이 다음 시작보다 작은 간격 분기, 고정 표는 연속',
        'F6:BE47':'구역 경계 조정 또는 실패 표시',
    }
    out=[['block','class','bytes','instruction_starts','assessment']]
    for (block,typ),items in sorted(groups.items()):
        ops={r['op'] for r in items}
        if typ=='static':note='보안 접근 범위, 정적 원문 대조'
        elif block in notes:note=notes[block]
        elif 'marker' in ops:note='예외 표시 또는 그 직후 분기'
        elif block.startswith('F5:'):note='진단 처리 후속 경로, 정상 복귀 여부 미확인'
        elif block in ('F6:9736','F6:98B3'):note='F4:AC99 정지 호출 다음 명령'
        else:note='시험 진입점에서 경로 미확인'
        out.append([block,typ,sum(int(r['bytes']) for r in items),' '.join(r['pc'][-4:] for r in items),note])
    with (docs/'fault_gaps.csv').open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f).writerows(out)

if __name__=='__main__':
    main()

