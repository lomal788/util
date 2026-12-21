# SPAS 96880-A7000 · Windows용 C11 복원 프로젝트

[오류 98행 발생·해제 및 CAN 미실행 3,523바이트 검증](../docs/CanCore/faults.md) · [행별 조건표](../docs/CanCore/fault98.csv) · [점프표 159항목](../docs/CanCore/jump159.csv)

[오류 기록 98행과 하위 44항목 C 복원 · 미실행 282바이트 대조](../docs/CanCore/records.md)

[CAN 634바이트 분기별 검증 · 진단 25행과 하위 103개 · 후속 처리 5개](../docs/CanCore/services.md)

[진단 처리와 CAN 인터럽트 C](CanCore/network.c) · [검증 범위와 원본 대조](../docs/CanCore/diagnostic.md)


[CAN 통합 진입점](CanCore/network.h) · [실행 흐름](CanCore/network.c) · [주소별 C](StockStudy2/network.inc) · [검증 문서](../docs/CanCore/network.md)

[후속 분석](../docs/StockStudy2/followup.md) · [후보 규칙 C](StockStudy2/candidate_rules.c) · [저장과 재기동 C](StockStudy2/persistence.inc) · [초음파 C](StockStudy2/peripheral.inc) · [독립 시험](StockStudy2/rules.ps1)

[후보 하위 분기·타이머·플래시·계기판](../docs/StockStudy2/peripheral.md) · [C](StockStudy2/peripheral.inc) · [수신 처리](StockStudy2/panel.inc) · [시험](StockStudy2/verify_peripheral.py)

[전체 문서](../docs/README.md) · [공개 헤더](spas_model.h) · [통합 시험](check_model.c) · [검증 기록](../docs/StockStudy2/followup_extended.txt)

여기서 생성하는 파일은 Windows x64용 라이브러리와 오프라인 시험 실행 파일이다. MCU용 시작점과 하드웨어 입출력은 구현하지 않았다.

[후보 및 초기 복구 분석](../docs/StockStudy2/decision.md) · [C 구현](StockStudy2/decision.inc) · [비교 시험](StockStudy2/verify_decision.py)

## 빌드

이 폴더에서 PowerShell 7을 실행한다. Python x64 3.10 이상과 Visual Studio 2022 C++ Build Tools의 x64 도구가 필요하다. 별도 파이썬 패키지는 없다.

```powershell
python -B check_inputs.py
pwsh -NoProfile -File .\build.ps1
pwsh -NoProfile -File .\build.ps1 -Full
```

첫 명령은 원본 ZIP의 해시와 두 번의 판독 결과를 작업용 파일과 비교한다. 두 번째는 같은 검사를 한 다음 라이브러리와 통합 시험을 빌드하고 실행한다. 세 번째는 앞의 검사를 포함하고 정적 분석, 센서 위치, 9개 C 비교 시험 및 재조립 대조를 추가한다. 전체 검사만 하려면 마지막 한 줄로 충분하다.

- 출력은 `build/spas_model.lib`와 `build/check_model.exe`다. C11, /fp:strict, /W4, /WX를 사용한다.
- [spas_model.h](spas_model.h)에서 모듈 헤더를 모아 제공한다. Gear의 wheel_receive는 휠 펄스를, StockStudy3의 search_wheel_receive는 차속을 처리한다. 동일 이름 충돌을 없애기 위해 후자의 이름과 해당 시험을 함께 바꿨다.
- C에 담긴 D-Flash 원본 배열이 라이브러리에 포함된다. 빌드 파일에도 원본과 같은 보관 기준을 적용한다.
- 개별 검증은 각 모듈의 verify.ps1에서 수행한다. 전체 시험은 임시 사본을 만들고 기존 작업 파일과 분리해서 실행한다. 집계 결과는 [Coverage](Coverage)에 남는다.
- [SPAS_390_math.c](SPAS_390_math.c)는 별도 main을 가진 초기 산술 검토 예제다. 라이브러리 대상은 build.ps1에 명시된 소스만 사용한다.
- 각 모듈의 원래 분석 기록은 [docs](../docs)에 모았다. 기록에서 Analysis는 현재 code에 해당한다. 해당 모듈과 이름이 같은 code 하위 폴더에서 재현한다.

[Boot 모듈](../docs/Boot/README.md)은 시작 상태, 인터럽트 분배, 타이머 캡처와 주기 선택을 검증한다. 표 갱신은 code에서 `python -B Boot/tables.py`로 실행한다.

[공간과 위치·회수·메뉴 분석](../docs/StockStudy2/origin.md) · [C 변환](StockStudy2/origin.inc) · [회수 구현](StockStudy2/origin_gc.inc) · [대조 코드](StockStudy2/verify_origin.py)

[설정 수신과 D-Flash, 2C2A 최초 생성](../docs/StockStudy2/source.md) · [호출부와 저장 모델](StockStudy2/storage.inc) · [경로 계산](StockStudy2/source.inc) · [추가 시험](StockStudy2/verify_source.py)

[경로 후보와 기준점 생성](../docs/StockStudy2/choices.md) · [계기판 통신과 설정](../docs/StockStudy2/cluster_config.md) · [C 구현](StockStudy2/choices.c) · [원본 비교](StockStudy2/verify_choices.py)

[버튼부터 주차 종료까지](../docs/StockStudy2/flow.md) · [기준점 생성과 상태 처리](StockStudy2/flow.c) · [시험 기록](../docs/StockStudy2/flow_full.txt)

[33F4 및 F9:A610 분석](../docs/StockStudy2/33F4_A610.md)은 RAM 사본에서 제어 결과를 계산하는 [control_from_ram](StockStudy2/spas_more.c#L424)과 [profile_step](DiagnosticStudy/diagnostic.c#L65)을 다룬다.

[CanCore 모듈](../docs/CanCore/README.md)은 CAN0 내부 처리, XIRQ와 초음파 분배, PLL 분기를 다룬다. `boot_fixture`로 원본 고정 창을 적재한 로컬 배열에 사용한다. `python -B CanCore/tables.py`로 ID별 RAM 위치와 초음파 표를 대조하고 CSV를 갱신한다. [통합 시험](check_model.c)에 CAN 송수신과 XIRQ → ECT → 그룹 분배 예가 있다.
