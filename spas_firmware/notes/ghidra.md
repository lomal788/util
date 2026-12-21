# Ghidra 프로젝트

Ghidra 12.0.4, 언어 `HCS-12X:BE:24:default`. 프로젝트는 `ghidra/SPAS.gpr` 이고 git 에 넣지 않는다(`.gitignore`).
언제든 다시 만들 수 있게 설정은 모두 `tools/ghidra/` 의 스크립트에 둔다.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ghidra/make_project.ps1
```

`-Ghidra <설치 폴더>` 나 환경 변수 `GHIDRA_INSTALL_DIR` 로 다른 Ghidra 를 지정할 수 있다. 실행에 15~20분 걸린다.
같은 이름의 프로그램은 덮어쓴다. 이름은 `config/symbols.csv`, 타입은 `include/*.h` 에서 복원되므로
다시 만들기 전에 `sync.ps1 -Export` 로 Ghidra 의 이름을 내보내 둔다.

| 파일 | 역할 |
|---|---|
| `make_project.ps1` | analyzeHeadless 로 가져오기, 설정, 분석, 후처리를 한 번에 실행 |
| `SpasSetup.java` | (분석 전) 메모리 맵, 페이지 레지스터 문맥값, 호출 규약 등록, 벡터 |
| `cosmic_s12x.xml` | Cosmic CXS12X 호출 규약 `__cosmic`, `__cosmic_far` |
| `SpasDiscover.java` | (분석 후) 함수 탐색 |
| `SpasImportSymbols.java` | (분석 후) `config/symbols.csv` 의 이름 복원 |
| `SpasCallConv.java` | (분석 후) 함수마다 호출 규약 지정, 파라미터 식별 |
| `SpasImportHeaders.java` | (분석 후) `include/*.h` 의 타입·프로토타입·전역 변수 타입 적용 |
| `SpasExportSymbols.java` | Ghidra 의 이름 → `config/symbols.csv` |
| `SpasPaths.java` | 스크립트 공용 도우미(저장소 경로, 페이지:주소 표기) |
| `sync.ps1` | 동기화 스크립트를 headless 로 실행 |
| `SpasDecompile.java` | 검증용: 지정 주소의 함수를 디컴파일해 파일로 저장 |

## 동기화

정보마다 고치는 곳을 하나로 정한다.

| 정보 | 고치는 곳 | 반대쪽으로 보내기 |
|---|---|---|
| 함수·전역 변수·라벨 이름 | Ghidra | `SpasExportSymbols` → `config/symbols.csv` |
| 타입, 함수 프로토타입, 전역 변수 타입 | `include/*.h` | `SpasImportHeaders` → Ghidra |
| 함수 본문 | `src/*.c` | 보내지 않음 |

```powershell
# 헤더를 Ghidra 에 반영하고 이름을 내보낸다 (인자를 안 주면 이 둘)
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ghidra/sync.ps1 -Headers -Export
# csv 의 이름을 Ghidra 에 다시 넣는다
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ghidra/sync.ps1 -Import
```

여러 개를 주면 Import, Headers, Export 순서로 실행한다. Ghidra GUI 에서 프로젝트를 열어 두면 잠금 때문에 headless 로는
실행할 수 없다. 그때는 Script Manager 에서 `tools/ghidra` 를 스크립트 폴더로 추가하고 `SpasImportHeaders`,
`SpasExportSymbols` 를 직접 실행한다(SPAS 카테고리).

### config/symbols.csv

```
address,local,kind,name,source
7D23C8,F4:A3C8,func,can_tx_505,legacy/docs/CanCore/routes.csv:25
0FF6AD,,data,can_rx_690_buf,legacy/docs/CanCore/routes.csv:4
7DBE47,F6:BE47,func,flash_copy,ghidra
```

- `address`: 글로벌 주소(16진수). 가져오기는 이 열만 쓴다.
- `local`: 읽기용 `페이지:CPU 주소`. P-Flash 만 채운다.
- `kind`: `func` 는 함수가 없으면 만들고 이름을 붙인다. `data`, `label` 은 그 주소의 기본 라벨이 된다.
- `source`: 이름의 근거. `legacy/...:줄` 은 legacy 자료의 그 줄, `ghidra` 는 Ghidra 에서 붙이거나 바꾼 이름이다.
  내보내기는 같은 주소·같은 이름이면 기존 source 를 유지한다.
- 출처가 USER_DEFINED 인 이름만 내보낸다. `FUN_`, `DAT_`, 설정 스크립트가 만든 벡터 라벨(`vec_`, `isr_`, `_stext`)은 빠진다. 벡터 라벨도 이름을 바꾸면 내보내진다.
- 가져오기는 csv 에 없는 이름을 지우지 않는다. Ghidra 에서 붙인 이름이 csv 와 다르면 Ghidra 쪽을 두고 로그에 `kept ghidra name` 으로 남긴다.
  다른 함수의 중간 주소인 `func` 행은 함수를 만들지 않는다.
- 내보내기는 함수 경계도 `build/functions.csv` 로 쓴다. 마지막 줄 `# complete N functions` 가 없으면 잘린 파일이다.

### legacy 이름 가져오기

`tools/legacy_names.py` 가 legacy 분석 자료에서 근거가 있는 이름만 골라 `config/symbols.csv` 에 더한다.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ghidra/sync.ps1 -Export
python tools/legacy_names.py
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ghidra/sync.ps1 -Import
```

근거로 인정하는 것:

| 자료 | 이름 |
|---|---|
| `docs/CanCore/routes.csv` (ROM 송수신 표) | `can_rx_<ID>`, `can_tx_<ID>` 처리 함수, `can_rx_<ID>_buf` 등 버퍼, README 의 수신·완료 플래그 |
| `docs/CanCore/services25.csv`, `subservices103.csv` | `diag_sid<SID>`, `diag_sid<SID>_<선택 바이트>`, 표 시작 주소 |
| `docs/Boot/schedule.csv`, `vectors.csv` | `sched_common`, `sched_slot<N>`, `sched_table`, `isr_can0_rx`, `isr_ect<N>` 등 |
| `docs/CanCore/ultrasound.csv`, `docs/StockStudy2/ultrasonic_dispatch.csv` | `us_history_<N>`, `us_state_<N>`, `us_status_<N>` |
| legacy C 함수 바로 위 주석이 주소 하나로 시작 | 그 C 함수 이름. 범위·목록·"after"·"to" 로 시작하는 주석과 밑줄 없는 한 단어 이름은 제외 |
| 문서 표에서 주소 하나에 역할을 적은 행 | 스크립트의 `CURATED` 목록. 설명을 영어로 옮긴 이름은 legacy 식별자가 있으면 양보한다 |

넣지 않는 것은 사유와 함께 `config/symbol_conflicts.csv` 에 남는다. 매번 다시 쓴다.

- 기존 csv 행과 주소가 같고 이름이 다름 → 기존 행 유지
- 한 주소에 legacy 이름이 둘 이상 → 둘 다 넣지 않음
- 한 이름이 여러 주소 → 모두 넣지 않음
- `func` 인데 Ghidra 기준 다른 함수의 중간 주소
  - legacy C·문서 행 출처: 함수 안 라벨(`kind=label`)로 넣는다. legacy 는 함수 중간의 코드 조각을 별도 C 함수로 옮긴 경우가 있다.
  - ROM 표 출처: 넣지 않는다.

2026-12-21 에 함수 중간 주소 10개(`flow_switch`, `mode_recode`, `mode_dispatch`, `mode_hmi`, `choices_limit`, `wheel_filter`,
`hmi_step`, `flow_calibrate`, `search_calibrate`, `evaluate_cycle_from_ram`)를 확인했다. 모두 CALL 참조와 원시 CALL 바이트 패턴이
없고, legacy 자료에도 점프 표나 CALL 진입이 없으며, 같은 함수 안의 분기 대상이거나 직전 명령에서 이어지는 주소였다.
Ghidra 함수 경계가 맞다고 보고 라벨로 넣었다.

충돌을 정리하려면 고른 이름을 Ghidra 에서 붙이고 `-Export` 하거나, csv 에 직접 행을 넣는다(source 는 근거로).
기존 행은 legacy_names.py 가 바꾸지 않으므로 다음 실행에서 그 이름이 유지된다.

### include/*.h

- 헤더 파일 이름으로 된 루트 카테고리(`/spas_types.h` 등)는 헤더가 주인이다. 가져올 때마다 지우고 다시 파싱하므로 Ghidra 에서 그 안의 타입을 직접 고치면 사라진다.
- 함수 프로토타입은 같은 이름의 함수가 프로그램에 하나 있을 때 적용되고, 호출 규약(`__cosmic`/`__cosmic_far`)은 유지된다. 따라서 이름을 먼저 붙이고(symbols.csv) 그다음 프로토타입을 쓴다.
- 전역 변수는 `extern 타입 이름[...];` 형태만 인식한다. 같은 이름의 심볼이 있어야 적용된다.
- 파싱은 `-D__GHIDRA__ -Dint=short` 로 한다. Cosmic 의 int 는 2바이트인데 Ghidra HCS12X 데이터 구성은 4바이트라서다. `short int`, `long int` 는 쓰지 말고 `short`, `long` 이나 `spas_types.h` 의 `u16` 등을 쓴다.
- Cosmic 전용 키워드는 `spas_types.h` 의 `FAR`, `NEAR`, `INTERRUPT`, `DIRECT` 매크로로 쓴다. Ghidra 파싱 때는 빈 매크로가 된다.

## 메모리 맵

주소는 모두 S12X 24비트 글로벌 주소다. Ghidra HCS12X 언어가 로컬 주소(CPU 16비트)를 글로벌로 바꿔 준다.

| 블록 | 글로벌 주소 | 내용 |
|---|---|---|
| `REGS_*` | 0x000000–0x0007FF | I/O 레지스터, volatile |
| `MMC`, `PPAGE_GHIDRA` | 0x000010–0x000017, 0x000030 | 페이지 레지스터. volatile 이 아니다(아래 참고) |
| `LOCAL_0C00` | 0x000C00–0x000FFF | EEE RAM EPAGE FF 미러 |
| `LOCAL_1000` | 0x001000–0x001FFF | RAM RPAGE 창 미러 (RPAGE=FD) |
| `LOCAL_2000` | 0x002000–0x003FFF | RAM RPAGE FE·FF 미러 |
| `LOCAL_4000` | 0x004000–0x007FFF | P-Flash 페이지 FD 미러 |
| `LOCAL_C000` | 0x00C000–0x00FFFF | P-Flash 페이지 FF 미러 (벡터 포함) |
| `RAM` | 0x0FA000–0x0FFFFF | RAM 24KB |
| `DFLASH` | 0x100000–0x107FFF | `org/D-Flash.bin` |
| `EEE_RAM` | 0x13F000–0x13FFFF | EEE 버퍼 RAM 4KB |
| `PF_E0`–`PF_E7` | 0x780000–0x79FFFF | `org/P-Flash.bin` +0x00000 |
| `PF_F0`–`PF_FF` | 0x7C0000–0x7FFFFF | `org/P-Flash.bin` +0x20000 |

- 페이지 레지스터를 volatile 로 두면 Ghidra 언어 정의가 스택·인덱스 접근마다 EPAGE/RPAGE/PPAGE 를 읽는 동작이 디컴파일 결과에 그대로 남는다. 그래서 이 범위만 volatile 에서 뺐다.
- `LOCAL_*` 미러: Ghidra 포인터가 16비트라 포인터 계산 결과가 로컬 주소로 남는다. 페이지가 고정된 창만 글로벌 원본에 바이트 매핑했다. 이 글로벌 범위는 이 칩에서 쓰지 않는 영역이다. PPAGE 창(0x8000–0xBFFF)과 EPAGE 창(0x0800–0x0BFF)은 페이지에 따라 달라서 미러를 만들 수 없다.
- Ghidra HCS12X 언어는 PPAGE 를 0x0030 으로 모델링한다. S12XE 실제 PPAGE 는 0x0015 다. CALL/RTC 해석에는 영향이 없다.

## 페이지 레지스터 문맥값

| 레지스터 | 값 | 근거 |
|---|---|---|
| PPAGE | 각 페이지 블록의 페이지 번호 (FD, FF 제외) | 페이지 창 코드는 자기 페이지가 선택된 상태에서만 실행된다 |
| RPAGE | FD | 시작 코드 `movb #$FD, $0016` |
| EPAGE | FE | 시작 코드가 설정하지 않으므로 리셋값 |
| GPAGE | G 명령마다 따로 (기본: 앱 0F, 부트로더 7F) | 아래 GPAGE 절 |

### GPAGE

에뮬레이터로 확인하니 main 진입 때 GPAGE 는 0F 다. `movb #$7F, $0010`(E32A)은 부트로더 시작 코드가 부트로더 main(E83B) 앞에서 쓰는 값이고,
앱 시작 코드(CDD1)의 복사 표가 GPAGE 를 0F 로 바꾼다(notes/design.md 3.1).
Cosmic 코드는 G 명령 앞에서 GPAGE 를 쓰고 끝나면 기본값(앱 0F, 부트로더 7F)으로 되돌린다. Ghidra HCS12X 언어는 이 메모리 쓰기를 따라가지 않으므로
`SpasPageContext.java` 가 G 명령마다 앞쪽 명령을 거슬러 찾아 GPAGE 를 명령 단위 문맥으로 지정하고 다시 디스어셈블한다.

| 분류 | 개수 | 값 |
|---|---|---|
| movb_imm | 340 | 바로 앞 `MOVB #$vv,$0010` 의 vv |
| inherit / inherit_call | 3,198 / 764 | 쓰기가 보이지 않음 → 구역 기본값(분기 합류점·호출에서 멈춤) |
| dynamic | 15 | `STAA $0010`(24비트 포인터 상위 바이트), `MOVB n,SP → $0010`(복사 표) 등 실행 중에 정해짐. 기본값을 두고 목록에 남김 |

목록은 `build/ghidra_gpage.csv`. `tools/emu/check_gpage.py` 로 에뮬레이터 실행값과 대조했다: 실행된 G 명령 257곳 중 dynamic 이 아닌 246곳 모두 일치.
dynamic 11곳의 실제 값은 대부분 10(D-Flash)이다.

## 호출 규약

`notes/compiler.md` 의 분석 결과를 `cosmic_s12x.xml` 로 옮겼다.

- 첫 번째 인자만 레지스터: 1바이트 B, 2바이트 D, 4바이트 X:D (X가 상위). cspec 규칙 `<position index="0"/>` 로 표현한다.
- 나머지 인자는 스택. char 는 1바이트 그대로 들어간다.
- 반환은 B / D / X:D.
- `__cosmic` 는 JSR/RTS (복귀 주소 2바이트), `__cosmic_far` 는 CALL/RTC (3바이트).

`SpasCallConv.java` 가 함수 본문의 복귀 명령으로 규약을 고른다. RTC 는 `__cosmic_far`, RTS 는 `__cosmic`, RTI 는 인터럽트(`void(void)`)다. 판단할 수 없으면 호출 명령(CALL 또는 JSR/BSR)으로 고른다.
그다음 Decompiler Parameter ID 를 두 번 돌려 파라미터와 반환 타입을 시그니처로 확정한다. 확정하지 않으면 호출부 디컴파일에서 스택 인자가 빠진다.
고정 페이지 FD 의 런타임 함수(`c_lmul` 등)는 C 규약이 아니라 X, Y, D 레지스터를 직접 쓰므로 나중에 저장소를 직접 지정해야 한다.
규약을 정하지 못한 함수는 디컴파일러 옵션 `Prototype Evaluation = __cosmic_far` 를 따른다.
Ghidra 12.0.4 에서 `<resolveprototype>` 스펙 확장은 프로젝트를 다시 열 때 파싱에 실패해서 쓰지 않는다.

## 함수 탐색

자동 분석만 돌리면 함수가 193개만 잡힌다. HCS12X 언어에서 CALL 은 COMPUTED_CALL 참조로만 남아 대상을 따라가지 않고, 대부분의 함수는 스케줄러 표나 함수 포인터로 호출되기 때문이다.
`SpasDiscover.java` 는 다음 순서로 반복한다.

1. 원본 바이트의 CALL 패턴(`4A hh ll pp`)이 같은 대상을 두 번 이상 가리키면 진입점 후보로 넣는다.
2. 디스어셈블된 코드의 호출 참조 대상을 함수로 만든다.
3. 함수 끝 바로 다음이 비어 있으면 그 자리에서 이어지는 함수를 만든다.

1번과 3번으로 만든 함수는 복귀 명령이나 꼬리 분기로 끝나고 디스어셈블 오류가 없을 때만 남긴다. 아니면 되돌린다.

## 실행 진입점과 분기표 (에뮬레이터 결과 반영)

에뮬레이터 실행에서 나온 주소를 Ghidra 에 넣는다. 프로젝트를 고치는 스크립트는 headless 한 번에 모아서 돌린다.

```
analyzeHeadless ghidra SPAS -process P-Flash.bin -noanalysis -scriptPath tools/ghidra ^
  -postScript SpasAddExecEntries.java build/emu/run_can_gaps.csv build/ghidra_exec_entries_can.csv ^
  -postScript SpasJumpTables.java ^
  -postScript SpasDiscover.java -postScript SpasPageContext.java -postScript SpasCallConv.java ^
  -postScript SpasExportInsns.java
```

- `SpasAddExecEntries`: 실행했지만 명령이 없는 주소를 디스어셈블한다. 다른 명령 중간이면 넣지 않고 결과 csv 에 `conflict` 로 남긴다.
  입력·출력 csv 는 인자로 바꾼다(기본 `build/emu/exec_gaps.csv` → `build/ghidra_exec_entries.csv`).
- `SpasJumpTables`: `run_can.py` 가 기록한 간접 분기 중 `JMP [D,PC]`(05 FF) 를 분기표로 정의한다. 원본의 표는 모두
  `CMPB #n`(또는 `CPD #n`) → `BCC` → `ASLD` → `JMP [D,PC]` 뒤에 16비트 로컬 주소 n 개가 붙는 꼴이라, 항목 수를 비교값에서 읽는다.
  표 자리는 `word[n]` 배열(`switchD_<JMP 주소>`)로 바꾸고, 항목마다 JMP 에서 COMPUTED_JUMP, 표 칸에서 DATA 참조를 넣는다.
  실행되지 않은 항목의 도착지도 디스어셈블하되, 다른 명령 중간이면 `conflict` 로 남긴다. 결과는 `build/ghidra_jump_tables.csv`(표),
  `build/ghidra_jump_entries.csv`(항목).

2026-12-21 CAN 주입 실행(`run_can.py`) 결과 반영:

| 항목 | 결과 |
| --- | --- |
| 실행했지만 명령이 없던 주소 378곳 | 디스어셈블 47 (나머지 331은 그 흐름으로 함께 풀림), 겹침 0, 실패 0, 함수 +1 |
| `JMP [D,PC]` 분기표 | 44개 정의, 항목 386 (실행 관찰 162, 미관찰 224), 도착지 298곳 |
| 분기표 도착지 | 새로 디스어셈블 144, 이미 코드 242, 겹침 0 |
| 명령 수 | 122,030 → 124,279, 함수 3,354 → 3,356 |
| 재대조 | 실행 주소 26,477곳 모두 Ghidra 명령 시작과 일치, 정적 대조 길이 96,647·분기 대상 23,049 불일치 0 |

인덱스 CALL(4B, 함수 포인터)과 `JMP 0,Y` 등 표가 명령 뒤에 붙지 않는 간접 분기는 아직 표로 정의하지 않았다.

### 정적 분기표 (`SpasStaticJumpTables`)

Ghidra 에 디스어셈블된 `JMP [D,PC]` 를 모두 찾아 분기표를 정의한다. `verify` 는 읽기만 하고, `apply` 가 바꾼다.

- 표 크기는 JMP 바로 앞의 범위 검사에서만 정한다: `CMPB #n`/`CPD #n` 다음 `BHS`(`BCC`)·`LBHS` 면 n, `BHI`·`LBHI` 면 n+1, 그다음 `ASLD`/`ASLB`.
  이 꼴이 아니면 추정하지 않고 `no_bound` 로 목록에만 남긴다(앞 12바이트 함께 기록).
- 도착지 검사: 같은 페이지, 다른 명령 중간 아님, 정상 흐름(의사 디스어셈블로 따라가 복귀·무조건 분기·기존 코드 합류로 끝남.
  잘못된 명령·정의된 데이터·페이지 경계·400 명령 초과면 실패). 통과한 도착지만 디스어셈블한다.
- 표 자리에 실행된 명령이 있거나 표 밖에서 들어오는 참조가 있으면 `table_conflict` 로 남기고 정의하지 않는다.
- 구분 표시:

| 구분 | 표 이름 | 북마크(SPAS) |
| --- | --- | --- |
| 실행 확인 | `switchD_<JMP>` | `jump table (executed)` |
| 정적 추정 | `switchS_<JMP>` (설명 "정적 추정: 실행 미확인") | `jump table (static)`, 새로 푼 도착지에 `static jump target <JMP>` |

- 결과: `build/ghidra_jump_tables_static.csv`, `build/ghidra_jump_entries_static.csv` (verify 는 `*_verify.csv`).

2026-12-21 결과:

| 항목 | 결과 |
| --- | --- |
| `JMP [D,PC]` | 93곳 (실행 확인 44, 정적 49) |
| 실행 확인 44개와 정적 판정 대조 | 항목 수·실행 도착지 포함 44/44 일치 |
| 정적 표 | 49개 정의, `no_bound` 0, `table_conflict` 0 |
| 정적 표 항목(457) 검사 | 통과 454, 다른 페이지 0, 명령 중간 0, 흐름 실패 3 |
| 새로 디스어셈블한 도착지 | 229 |
| 명령 / 함수 | 124,279 → 126,290 / 3,356 → 3,357 |

흐름 실패 3건(디스어셈블하지 않음, 표 칸의 DATA 참조도 넣지 않음):

| JMP | 항목 | 도착지 | 이유 |
| --- | --- | --- | --- |
| FF:C014 | 0 | FF:C022 | 7FC035 의 정의된 데이터로 이어짐 |
| FF:CAD7 | 0 | FF:CAE7 | 7FCB12 의 정의된 데이터로 이어짐 |
| FF:CAD7 | 1 | FF:CB08 | 7FCB12 의 정의된 데이터로 이어짐 |

두 표 모두 앱 인터럽트 처리 함수 안에 있다: FF:C014 는 `isr_xirq`(FF:C000), FF:CAD7 은 `isr_ect5`(FF:CA7D).
부트로더 벡터(FFF4, FFE4)의 중계 코드가 앱 벡터 표(FD:BFF4, FD:BFE4)를 거쳐 들어온다. CAN 실행에서는 두 인터럽트가 걸리지 않아 실행 0.
표 크기는 맞다: 두 곳 다 `CMPB #n ; LBHS ; ASLD ; JMP [D,PC]`(n=6, 7)이고, 첫 항목 도착지(C022, CAE7)가 표 바로 다음 바이트다.
따라서 흐름을 막은 7FC035·7FCB12 의 데이터는 분석기가 명령 자리에 잘못 만든 것으로 본다(그 데이터의 출처 참조는 아직 확인하지 않음).
2026-12-21 `SpasClearBlockingData` 로 정리했다: 7FC033–7FC038 은 Ghidra switch 분석기가 만든 `switchdataD_7fc033`(사용자 정의 아님),
7FCB12 는 `DAT_7fcb12` 였다. 지우고 세 도착지를 디스어셈블했다(명령 126,290 → 126,322). 결과 `build/ghidra_cleared_data.csv`.

### 그 밖의 도구

- `SpasClearBlockingData.java <결과 csv> <도착지>...`: 도착지에서 명령을 따라가다 만나는 분석기 데이터(이름이 사용자 정의·가져오기가 아닌 것)를 지우고 디스어셈블한다.
- `SpasListing.java <출력> <시작-끝|함수 주소>...`: 범위나 함수의 명령·데이터·레이블 목록을 텍스트로 쓴다(읽기 전용 분석용).
- `SpasRedisassemble.java <결과 csv> <시작>-<끝>:<진입>[,<진입>]...`: 잘못 디코드된 명령 구간을 지우고 실행에서 확인한 시작 주소부터 다시 디스어셈블한다.

### 초음파 XIRQ 코드 정리 (2026-12-21)

초음파 측정을 실제 입력(ATD0·ATD2·PE3)으로 돌린 `run_can.py` 에서 `isr_xirq`(FF:C000–C4D0) 안 286곳이 Ghidra 명령 목록에 없었다.
남아 있던 분석기 데이터 `switchdataD_7fc033` 가 막고 있었다. 한 번의 headless 로 처리했다:
`SpasAddExecEntries`(run_can_gaps.csv → `build/ghidra_exec_entries_us.csv`: 디스어셈블 1, 이미 코드 282, 겹침 2, 실패 1, 데이터 1개 지움),
`SpasJumpTables`(표 57, 새 도착지 없음), `SpasDiscover`, `SpasPageContext`, `SpasCallConv`, `SpasExportInsns`, `SpasExportSymbols`.
명령 126,322 → 126,667.

겹침 3곳(7FC4A7·7FC4AA·7FC4AD)은 7FC4A9 에 `BRSET`(1E 79 35 80 72), 7FC4AE 에 `ANDCC` 로 잘못 디코드된 명령 때문이었다. 실행 순서는
7FC4A6 `DECB` → 7FC4A7 `STD 031E` → 7FC4AA `CLR 3580` → 7FC4AD `INC 1030` → 7FC4B0 `LDAB 30` 이다. `SpasRedisassemble` 로 7FC4A6–7FC4AF 를
지우고 7FC4A7, 7FC4A6 순으로 다시 디스어셈블했다(126,668).
- headless 가 멈추면 다른 Ghidra 가 프로젝트를 열었는지 먼저 본다: `ghidra/SPAS.lock`, `SPAS.lock~`.

## 디컴파일이 B 레지스터 인자·반환값을 놓치는 문제 (2026-12-21)

Cosmic 호출 규약은 첫 바이트 인자와 바이트 반환값을 B 에 둔다. 피호출 함수의 Ghidra 시그니처가 `void f(void)` 로 남아 있으면 디컴파일이
호출 앞의 `LDAB #n` 을 지우고, 호출 뒤 `TBEQ B`·`DBNE B`·`STAB` 가 쓰는 값을 **앞선 다른 호출의 반환값**으로 잇는다. 틀린 C 가 그럴듯하게 나온다.

| 위치 | 디컴파일 | 실제(리스팅) |
| --- | --- | --- |
| F1:8853–886E (`FUN_7c482e`) | `bVar3 = FUN_7d24a4(); FUN_781440(bVar3); FUN_7e039b(); if (bVar3 == 0) AC5B &= 0x7f` → AC5B.7 = `[EA5B]` | `F4:A4A4`(EA5B) 결과는 `E0:9440` 인자로만 쓰이고, AC5B.7 은 `F8:839B`(→ `F4:A289`, 후진 판정) 반환값이다 |
| F1:8A37·8AB9 (`FUN_7c482e`) | `FUN_7dff7d();` 인자 없음 | `LDAB #2` / `LDAB #3` / `CLRB` 뒤 `CALL F7:BF7D` = `GSTAB 0xBB58` (BB58 = B) |
| (사용자 보고, 앞선 세션) | 세 번째 사례 | 위치를 다시 찾아 이 표에 채울 것 |

같은 함수에서 `extraout_A`, `in_RAM_000fac4c` 처럼 지역 변수로 둔갑한 전역 접근(GPAGE `G*` 명령)과 "Heritage AFTER dead removal" 경고가 함께 나왔다.

### C 로 옮길 때 디컴파일을 믿어도 되는지 판단하는 기준

다음 중 하나라도 해당하면 그 부분은 리스팅(`SpasListing.java`)으로 확인하고, 값은 에뮬레이터 기록(`emu_mem_trace`)으로 확인한다.

1. 호출 직전에 `LDAB`·`CLRB`·`LDD`·`TFR x,B` 가 있는데 디컴파일 호출에 인자가 없다.
2. 호출 직후에 `TBEQ/TBNE/DBEQ/DBNE B`, `TSTB`, `CMPB`, `STAB`·`GSTAB` 가 있는데 디컴파일은 그 호출의 반환값을 쓰지 않는다(또는 반환값이 앞선 호출 변수로 이어진다).
3. 피호출 함수가 `LDAB x; RTC`(값 돌려주기) 나 `GSTAB x; RTC`(B 저장) 같은 짧은 잎 함수인데 시그니처가 `void (void)` 다.
4. 디컴파일에 `extraout_A/B`, `in_RAM_…`, `UNK_…` 지역 변수, "Heritage AFTER dead removal", "Bad instruction", `halt_baddata` 가 보인다.
5. `switch` 가 `halt_baddata` 로 잘렸거나(`JMP [D,PC]` 뒤 표), 디컴파일이 시간 초과다(`FUN_7c4dce`).

위에 해당하지 않는 산술·분기 본문은 대체로 맞았다. 해당하는 함수는 "리스팅 확인" 표시 전에는 C 의 근거로 쓰지 않는다.

남은 일: 잎 함수 시그니처 자동 지정 스크립트(본문이 B 를 먼저 읽으면 `byte` 인자, `RTC` 직전에 B 를 정하면 `byte` 반환). 지정 뒤 위 두 함수 디컴파일이 리스팅과 같아지는지 확인.
