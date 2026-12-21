# K3 YD SPAS 96880-A7000 복원 기록

[오류 98행 발생·해제 및 CAN 미실행 3,523바이트 검증](CanCore/faults.md) · [행별 조건표](CanCore/fault98.csv) · [점프표 159항목](CanCore/jump159.csv)

[오류 기록 98행과 하위 44항목 C 복원 · 미실행 282바이트 대조](CanCore/records.md)

[CAN 634바이트 분기별 검증 · 진단 25행과 하위 103개 · 후속 처리 5개](CanCore/services.md)

[CAN 진단 서비스·정지 분기와 인터럽트 검증](CanCore/diagnostic.md)


[CAN 수신 14개·송신 11개와 처리 순서](CanCore/network.md) · [검사 결과](CanCore/network_run.txt)

[후보 636바이트·초음파 진단·설정 영구 저장](StockStudy2/followup.md) · [재기동 후 선택 순서](StockStudy2/mode_reload.csv)

**현재 단계는 PC에서 원본과 비교할 수 있는 부분 복원이다.** MC9S12XEQ384용 부팅 이미지와 교체 ECU에서의 작동 검증은 아직 없다. `build` 산출물, 재조립 조각, C 배열을 ECU에 기록하지 않는다.

[빌드와 검증](../code/README.md) · [최신 검사 결과](StockStudy2/followup_extended.txt) · [이전 결과](coverage_run.txt) · [복원율 근거](Coverage/README.md) · [주소별 대조표](../code/Coverage/ranges.csv) · [CAN 분석 보고서](SPAS_report.html) · [D-Flash 전체 보기](DFlashView/D-Flash.html)

## 고장 시 먼저 확인할 자료

- 보관 대상은 부품 번호 96880-A7000, MCU MC9S12XEQ384, 마스크 0M12S, SPAS HKM V2.51.10으로 기록된 기판이다. [식별 필드](identity_fields.csv)와 [메모리 분포](flash_map.csv)를 함께 보관한다.
- 상위 폴더의 `SPAS_20261220_173008_original.zip`을 원본으로 유지한다. `code/input`의 두 파일은 분석용 사본이다. 같은 드라이브에 있으므로 독립적인 재해 복구 사본은 별도로 필요하다.
- 원본 확인은 ECU 연결 없이 `code`에서 `python -B check_inputs.py`로 수행한다. 실패하면 보관본을 덮어쓰지 말고 차이가 난 파일을 먼저 식별한다.
- D-Flash의 물리 사본 둘이 P 파일의 0번 보정 레코드와 각각 1,034바이트 일치한다. 실제 기동 시 선택한 레코드와 중복 기록의 최신본 판정은 미확정이다. 다른 기판에서 보정·이력이 호환된다는 근거로 쓸 수 없다.

| 보관물 | SHA-256 |
|---|---|
| 원본 ZIP | `5910cbf05bfc1d9168bb3dc520226c0c61dae5ddb295200b22440636d7a2477a` |
| P-Flash, 393,216바이트 | `2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b` |
| D-Flash, 32,768바이트 | `4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d` |

## 기능에서 소스 찾기

| 기능 | 구현 | 근거와 한계 |
|---|---|---|
| CAN0 송수신과 오류 처리 | [can_core.c](../code/CanCore/can_core.c) | [분석 및 검증](CanCore/README.md) · [ID 및 버퍼](CanCore/routes.csv) · [912 송신과 914 수신](CanCore/912_914.md) |
| 후보 하위 분기·계기판·타이머·플래시 제어기 | [C](../code/StockStudy2/peripheral.inc) · [계기판](../code/StockStudy2/panel.inc) · [시험](../code/StockStudy2/verify_peripheral.py) | [분석과 검증](StockStudy2/peripheral.md) · [바이트](StockStudy2/peripheral_bytes.csv) · [미실행 주소](StockStudy2/peripheral_unseen.csv) |
| 후보 판정·센서·초기 복구·설정 | [C 구현](../code/StockStudy2/decision.inc) · [시험](../code/StockStudy2/verify_decision.py) | [분석](StockStudy2/decision.md) · [바이트](StockStudy2/decision_bytes.csv) · [키](StockStudy2/decision_index.csv) · [CAN 방향](StockStudy2/decision_menu.csv) |
| 1A20·2A44·페이지 회수·계기판 | [공간 및 위치](../code/StockStudy2/origin.inc) · [페이지 회수](../code/StockStudy2/origin_gc.inc) | [분석](StockStudy2/origin.md) · [원본 대조](StockStudy2/origin_bytes.csv) · [메뉴 대조](StockStudy2/menu_comparison.csv) |
| 설정 수신·블록 저장·2C2A 생성 | [경로 계산](../code/StockStudy2/source.inc) · [수신 및 저장](../code/StockStudy2/storage.inc) | [후속 분석](StockStudy2/source.md) · [검증](StockStudy2/source_bytes.csv) |
| 경로 후보·한계 비교, 1103, 2C00·1BE2 | [C](../code/StockStudy2/choices.c) · [계산 블록](../code/StockStudy2/choices.inc) | [분석](StockStudy2/choices.md) · [세 구간 검증](StockStudy2/choices_focus.csv) |
| 계기판 통신과 설정 보존 | [비교 시험](../code/StockStudy2/verify_choices.py) | [수신과 설정](StockStudy2/cluster_config.md) · [사본](StockStudy2/config_slots.csv) |
| 버튼부터 종료까지, 기준점과 프로파일 생성 | [flow.c](../code/StockStudy2/flow.c) · [비교 시험](../code/StockStudy2/verify_flow.py) | [분석](StockStudy2/flow.md) · [주기별 결과](StockStudy2/flow_trace.csv) · [바이트 검증](StockStudy2/flow_bytes.csv) |
| 33F4 계산과 A610 보간 | [일반 제어](../code/StockStudy2/spas_more.c#L424) · [표 보간](../code/DiagnosticStudy/diagnostic.c#L65) | [분석과 검증](StockStudy2/33F4_A610.md) · [바이트 대조](StockStudy2/target_bytes.csv) |
| XIRQ와 초음파 레코드 | [ultrasound.c](../code/CanCore/ultrasound.c) | [논리 채널과 마스크](CanCore/ultrasound.csv) |
| 부팅·메모리 초기화·스케줄러 | [boot.c](../code/Boot/boot.c) | [분석 및 검증](Boot/README.md) · [주기 작업](Boot/schedule.csv) |
| 인터럽트 분배·타이머 캡처 | [capture.c](../code/Boot/capture.c) | [벡터](Boot/vectors.csv) · [자체 검사](Boot/rom_scan.csv) |
| 기어와 실제 진행 방향 | [spas_gear.c](../code/Gear/spas_gear.c) | [변속기](Gear/README.md) |
| 차량 보정값, 버튼, 거리 후보, 표시 | [stock_model.c](../code/StockStudy/stock_model.c) | [1차 분석](StockStudy/README.md) |
| 초음파, 외기온, MDPS, 기하와 조향 계산 일부 | [spas_more.c](../code/StockStudy2/spas_more.c) | [2차 분석](StockStudy2/README.md) · [0x390](SPAS_390_flow.md) |
| 공간 경계, 차속, 모드 선택 | [search.c](../code/StockStudy3/search.c) | [공간 탐색](StockStudy3/README.md) |
| 휠 펄스, 이동량과 좌표 | [odometry.c](../code/StockStudy4/odometry.c) | [오도메트리](StockStudy4/README.md) |
| 진단 시험 상태 | [diagnostic.c](../code/DiagnosticStudy/diagnostic.c) | [상태와 미확인 항목](DiagnosticStudy/README.md) |
| 센서 고장 코드, 거리 표시 단계 | [sensor_display.c](../code/SensorMap/sensor_display.c) | [원본 구간 및 시험](SensorMap/README.md) · [위치표](SensorMap/sensor_map.html) |
| D-Flash 전체 바이트 | [spas_dflash.c](../code/DFlashView/spas_dflash.c) | [페이지와 슬롯](DFlashView/README.md) |

송수신 분석용 [send.dbc](send.dbc)와 [receive.dbc](receive.dbc)에는 추정 신호가 포함된다. [신호 대조표](signal_comparison.csv)를 함께 본다. 과거 분석 문서의 Analysis 경로는 현재 프로젝트의 code에 대응하며 세부 보고서는 docs 하위에 모았다.

## 검증 수준

9개 C 비교 시험이 실행한 원본 주소는 87,961바이트(22.37%)다. 별도로 복원 어셈블리 748개 구간의 중복 제외 99,851바이트(25.39%)가 원본과 일치했다. 이 두 수치에는 겹치는 주소가 있다. C와 원본의 모든 입출력 일치 또는 기능 완성도를 뜻하지 않는다. D-Flash 32 KiB는 원본 바이트와 일치하는 배열로 따로 보존했다.

## 교체 ECU용으로 남은 항목

1. FE:8BF2 내부 판정 및 E870 이후 경로, 실제 클록 안정화와 전체 RAM 뱅크 상태를 확인한다. 주기 작업의 호출 순서는 확인했으며 각 작업 내부의 실행 시간과 인터럽트 선점 결과는 미검증이다.
2. 실제 CAN0의 인터럽트 선점과 오류 복귀, 진단 콜백, 초음파 분배 이후 6개 함수, 센서별 물리 배선, 보정값 선택 및 비휘발성 데이터 처리 경로를 확인한다.
3. 통신 끊김, 입력 이상, 시간 초과, 감시 타이머 및 안전 복귀 조건은 전체 실행 경로에서 검증되지 않았다. 기존 비교 시험에는 외부 호출 결과를 대신 입력하는 부분이 있다.
4. 대상 MCU용 도구와 메모리 배치, 전체 이미지 검증 및 독립적인 시험대에서의 하드웨어 검증이 남았다. 이 프로젝트의 시험 통과만으로 실제 조향 장치를 대체할 수 없다.
