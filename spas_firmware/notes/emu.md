# emu_s12x: 원본 실행용 HCS12X 에뮬레이터

설계는 [design.md 7.1](design.md)을 따른다. 원본 `org/P-Flash.bin`, `org/D-Flash.bin` 을 그대로 실행한다.

## 구성

```
lib/emu_s12x/
├─ emu.h        외부 API
├─ emu_int.h    내부 상태(emu_t), 모듈 간 함수
├─ emu.c        생성·리셋·실행 루프(emu_step, emu_run_ticks)·검사 API
├─ cpu.c        CPU12X 명령어: 페이지 1, 0x18 페이지, G 로드·스토어, CALL/RTC, S12X 확장(X/Y/W 연산, ADE·SBE·CPE 등)
├─ mem.c        MMC 로컬→글로벌 변환, RAM·D-Flash·EEE·P-Flash, 레지스터 주소 분배, 미모델 접근 기록
├─ int.c        인터럽트 요청원, INT_CFADDR/CFDATA 우선순위, I/X 마스크, IPL
├─ cover.c      P-Flash 바이트별 실행·조건 분기 taken/not-taken
└─ periph/      crg ect pit mscan ftm atd port pwm
tools/emu/
├─ build.ps1             MSVC 빌드: build/emu/emu_run.exe, build/emu/emu_s12x.dll
├─ emu_run.c             실행기 (-c 사이클, -t 틱, -u 정지 PC, -v 추적, -r 레지스터 기록, -L 길이 기록)
├─ emu.py                DLL 의 ctypes 바인딩
├─ check_static.py       Ghidra 명령 전부를 한 단계씩 실행해 길이·분기 대상 대조, 미구현 집계
├─ check_lengths.py      실제 실행에서 관찰한 명령 길이를 Ghidra 와 대조
├─ verify_legacy_boot.py 리셋→main 실행, legacy Boot 검증 경로와 대조
└─ verify_legacy_cancore.py legacy CanCore verify.py 를 C 모델 DLL 대신 에뮬레이터로 돌려 대조
tools/ghidra/SpasExportInsns.java  Ghidra 명령 목록 → build/insns.csv (주소, 길이, 흐름, 정적 대상, 니모닉)
```

gcc 가 없어 PlatformIO `native` 대신 MSVC 로 빌드한다. 코드는 C11 이라 gcc 가 생기면 그대로 옮긴다.

## 주변장치 모델 (HAL 경계까지만)

| 모듈 | 모델 |
| --- | --- |
| CRG | SYNR/REFDV/POSTDIV 쓰면 LOCK 해제·LOCKIF, 2000 사이클 뒤 재잠금. COP 는 기록만 |
| ECT | TCNT = 사이클 / 분주(PRNT 면 PTPSR(006E)+1). 출력 비교 플래그, TOF, TFFCA, 입력 캡처는 `emu_ect_edge()` |
| PIT | 8채널 주기 플래그 |
| MSCAN0 | 수락 필터, 수신 대기열 → 앞 버퍼, 송신 버퍼 3개(다음 갱신에서 완료, `emu_can_pop_tx`) |
| FTM | 명령 즉시 완료. 10 지움 확인, 11 D-Flash 쓰기, 12 섹터 지움, 13/14/15 EEE. 모든 명령을 nv 기록에 남김 |
| ATD0 | ATDCTL5 쓰면 시퀀스 즉시 완료 |
| 포트 | 데이터 = 래치&DDR \| 핀&~DDR. 핀은 `emu_port_input()` |
| PWM | 저장만 (초음파 구동 때마다 채널 4·5 재설정) |

시간은 버스 접근 1회 = 1 사이클로 센다. 실제 사이클과 비례할 뿐 같지 않다.
design.md 의 `emu_us_set_echo`, `emu_din_set`, `emu_dout_get` 은 HAL 입출력 분석 뒤 위 레지스터 단위 함수 위에 얹는다.

## 검증 결과 (2026-12-21)

### 1. Ghidra 대조 (`check_static.py`, `check_lengths.py`)

Ghidra 가 디스어셈블한 명령 122,030개(니모닉 216종)를 하나씩 실행했다. 실행 주소 976곳을 Ghidra 에 넣은 뒤의 수다(처음 120,148개).

| 항목 | 결과 |
| --- | --- |
| 순차 명령 길이 | 95,183 / 95,183 일치 |
| 정적 대상이 있는 분기·호출 | 22,562 / 22,562 일치 (도착 PC 가 {다음 명령, Ghidra 대상} 안) |
| 　그중 시험 상태로 대상에 못 간 것 | 223 (BRSET·BRCLR: 메모리 조건, DBEQ: D 레지스터 값) |
| 간접 점프·복귀 (실행만) | 3,611 |
| 미구현으로 멈춤 | 674 (BGND 670, MEM 4) |

- SWI 는 Ghidra 가 벡터 주소(FFF6)를 흐름 대상으로 두므로 벡터에 든 주소와 비교했다.
- 인덱스 JMP/JSR/CALL 은 Ghidra 대상이 점프 표 분석 결과라 비교하지 않았다.
- 실제 300틱 실행에서 명령 15,310곳의 관찰 길이도 Ghidra 와 모두 같았다.
- 실행했지만 Ghidra 가 디스어셈블하지 않았던 976곳은 `SpasAddExecEntries.java` 로 넣었다. 94곳에서 디스어셈블을 시작했고
  878곳은 그 흐름을 따라 함께 풀렸다. 앱 시작 코드 RAM 시험 구간(7FCE34–7FCE3C)은 분석기가 만든 ushort 데이터 4개가 막고 있어
  지우고 넣었다. 호출·인터럽트로 들어간 14곳은 함수로 만들었다(CDD1 앱 시작 코드, F9:8D04 main 등).
  지금은 Ghidra 에 없는 실행 주소가 0곳이다. 에뮬레이터는 `-L` 출력에 호출 진입 여부(EMU_COV_ENTRY)를 함께 쓴다.
- 비교한 것은 디코딩(길이·분기 대상)이다. 플래그와 결과값은 아래 실행 대조로 확인한다.
  Ghidra p-code 와의 값 비교는 하지 않았다: Ghidra HCS12X 모델이 DIRECT 를 무시하고, PPAGE 를 0030 에 두고, 인터럽트 프레임을 9바이트로 다루기 때문이다.

### 2. 리셋 → main(F9:8D04)

| 항목 | 결과 |
| --- | --- |
| 도달 | 예, 112,533 명령, 335,146 사이클 |
| main 진입 상태 | SP 3FFB, PPAGE F9, RPAGE FD, EPAGE FE, GPAGE 0F, DIRECT 10 |
| CF3D 복사 FD:50E7–53FA → 0F:D034 (788B) | 일치 |
| CF3D 복사 FD:53FB–5434 → 0F:A000 (58B) | 일치 |

이후 스케줄러 200틱까지 멈춤 없이 실행했다: CAN 0x390 송신 69개, D-Flash 명령 17건(14 EEE 끄기 1, 11 쓰기 16), 실행 명령 18,070곳.
E2:83F7 은 0F:A3FA 를 지우려는 듯한 반복에서 일반 STD 로 PPAGE 창(P-Flash)에 쓴다. 실제 칩에서도 무시되는 쓰기라 원본의 동작으로 기록만 한다(미매핑 접근 48건).

### 3. legacy Boot 검증 경로 대조 (`verify_legacy_boot.py`)

`legacy/code/Boot/verify.py` 의 경로를 같은 입력(난수 RAM, 같은 CALL 처리)으로 legacy `cpu.py` 와 에뮬레이터에 넣었다.

| 경로 | 일치 |
| --- | --- |
| 리셋 벡터 → E83B (도착지, SP, RAM 1000–3FDF) | 1/1 |
| E83B 진입 판정 (8953 반환값, 도착지, RAM) | 27/27 |
| CDD1 → D017 (도착지, SP, 418D 호출 48회, RAM, 0F:A000 복사) | 1/1 |
| D017 → CALL F9:8D04 | 1/1 |
| 초기화 연쇄 8F0F (호출 순서, RAM) | 24/24 |
| 작업 슬롯 진입 20개 (호출 순서) | 20/20 |
| 타이머 시작 8D04→8D28 (0046–006E, RAM 1006) | 100/100 |
| 스케줄러 폴링 8D28 (호출 순서, RAM; 슬롯 20개 모두) | 5000/5000 |
| 스캔 8E09 반복 (반환값, RAM 3559–355B) | 304/304 |
| 벡터 스텁 → 공통 처리기 도착지 | 116/116 |
| 합계 | 10/10 경로, 5,594/5,594 건 |

비교 범위 밖 차이는 스택 꼭대기 3FFC–3FFF 뿐이다(에뮬레이터는 CALL 복귀 프레임을 쌓고 legacy 는 쌓지 않는다).

#### CanCore (`verify_legacy_cancore.py`)

`legacy/code/CanCore/verify.py` 를 고치지 않고 그대로 실행하되, C 모델 DLL(`spas_core`, `spas_echo_route`, `spas_tx_912`,
`spas_rx_914`, `control_from_ram`) 자리에 에뮬레이터를 넣었다. 시나리오와 난수 씨앗(0xC483)은 verify.py 그대로이고,
판정(assert)은 멈추지 않고 센다. 마지막 `verify_network.py` 실행은 뺐다. 전체 규모 1회 약 6분.

에뮬레이터 쪽 실행 규칙은 legacy `cpu.run` 과 맞췄다.
- 로컬 0000–3FFF 와 G 공간 0F:A000–BFFF(legacy 평면 메모리 A000–BFFF)를 넣고 되읽는다. RPAGE FD, EPAGE FE, DIRECT 10, GPAGE 0F.
  스택은 check 3FE0, compare_link 3F80, A610·81B6 3FF0.
- legacy 가 정적 메모리로 보는 것: 타이머는 멈추고(TSCR1.TEN=0), 포트 데이터 레지스터는 입력 핀 값을 그 바이트로 준다.
- legacy 와 같은 CALL 처리(F0:83B6/85EF, E5:8CB2/8D03/8D55/8DA7 기록, F0:BC28, F6:9A74/92EF/98B3 → D=accept, F8:80D2/80DD 건너뜀).
  F9:A610 은 실제로 실행한다. BGND 는 기록하고 진행. 최상위 RTC/RTI 직전의 D 를 반환값으로 쓴다.
- 부동소수 라이브러리(JSR)와 나머지 명령은 에뮬레이터가 그대로 실행한다.

| 판정 | 건수 | 결과 |
| --- | --- | --- |
| 메모리(0000–3EFF, 4000–FFFF), 레지스터 영역 0000–07FF 제외 | 31,812 | 31,812 일치 |
| 이벤트(CALL 기록·BGND), 반환값 D, 89C2 라우터 표·메모리 | 22,808 | 0 실패 |
| legacy C 모델 규약·시나리오 기대값 (참고) | 53,012 | 6,667 불일치 |

경로별 메모리 일치: check 41F9 8, 4207 1792, 420E 36, 4227 256, 422C 8, 4445 146, 44B3 352, 4514 357, 4711 2048, 4872 2048,
49E7·49FB·4A13·4A2B·4A43 각 256, 4A47 512, 9333 256, 9E88 2048, A623 1024, C000 2048, CFC3 2, CFD5 2;
compare_link 4207 928, 420E 416, 81B6 297, 82E8 128, 82F9 128, 969A 1536, 9E88 416, A610 4096, A99A 9644. 모두 전부 일치.

레지스터 영역 차이는 주변장치 의미 차이다(legacy 는 평면 메모리, 에뮬레이터는 주변장치 모델).
- MSCAN0 (47,822 바이트·회): RFLG·TFLG 는 1 을 쓰면 지워지고, CTL0/CTL1 은 INITAK 등을 따라가며, 송신 버퍼 0170–017F 는 TBSEL 로 고른 버퍼에 들어간다.
- PWM (4,081): 계수기 030C–0313 에 쓰면 0 으로 리셋되고 읽으면 0 이다. 에뮬레이터는 쓰기를 저장하지 않아 원시 값이 다르다.
- ECT (426): 코드가 TSCR1 을 다시 켜는 경로에서 TCNT 가 움직인다.

참고 판정은 legacy C 모델의 반환값 규약(예: rx914 → 10, 9E88 → 1, 4207 → 받은 순번)과, CAN 송신 버퍼를 평면 메모리
0170–017F 로 읽는 시나리오 기대값이다. 에뮬레이터는 ROM 의 D 를 돌려주고 송신 버퍼를 MSCAN 모델에 두므로 대상이 아니다.
legacy 의 DiagnosticStudy, SensorMap, StockStudy* 검증 경로와 `verify_network.py` 는 아직 대조하지 않았다.

### 4. 원본에 나오는 명령 중 미구현

| 명령 | 원본(Ghidra) 개수 | 실행 중 도달 | 처리 |
| --- | --- | --- | --- |
| BGND | 670 | 0 | 멈추고 이유 기록. 오류 트랩 목록은 아래 6절 |
| MEM | 4 | 0 | 멈추고 이유 기록 (퍼지 명령, 데이터로 보임) |
| REV, REVW, WAV, EMACS, ETBL, TRAP | 0 | — | 멈추고 이유 기록 |

TFR/EXG 확장 후속 바이트는 펌웨어가 쓰는 4D(SEX D,X)·4E 만 구현했고, 나머지는 멈춘다(정적 실행에서 0건).

### 5. 명령 단위 플래그 시험 (`test_cpu.py`)

기준값은 `test_cpu.py` 안의 기준 모델이 만든다. CPU12X 매뉴얼의 조건 코드 논리식(예: SUB 의 V = A7·/M7·/R7 + /A7·M7·R7)과
S12XCPU 요약표의 영향 비트로 썼고, 에뮬레이터 C 코드와는 따로 작성했다. 명령은 RAM 에 두고 한 단계씩 실행한다.

| 항목 | 수 |
| --- | --- |
| 시험한 니모닉 | 232 (원본 214종 중 212종, 나머지 2종은 BGND·MEM) |
| 시험 건수 | 2,176,612 |
| 실패 | 0 |

- 8비트 산술·논리·한 피연산자 연산: 피연산자 256×256(ADC/SBC 는 C 2가지까지) 전체 조합.
- 16비트 연산(ADE/SBE/CPE 는 C·이전 Z 4가지), 곱셈·나눗셈: 경계값 조합과 난수. 분기: NZVC 16가지 전부. 루프 명령: 6종 × 레지스터 6개 × 경계값.
- 스택 프레임(CALL/RTC, SWI/RTI 10바이트, 인터럽트 진입), MOVB/MOVW 6형식, G 로드·스토어(RAM·EEE·D-Flash·P-Flash).
- 시험 중 고친 결함: IDIV·FDIV 가 0 으로 나눌 때 Z 를 그대로 두었다. 몫이 FFFF 이므로 Z=0 으로 고쳤다.
- 비교하지 않은 비트: ADDX/ADDY/ADEX/ADEY/ADED 의 H(요약표가 Δ 로만 적고 규칙이 없다. 원본은 H 를 읽는 DAA 를 쓰지 않는다),
  나눗셈의 0 나눔·넘침 때 결과 레지스터(정의되지 않음), EXG D,A / D,B(특수 동작, 원본에 없음).
- ADE/SBE/CPE 의 Z 는 "결과 0 이고 이전 Z 도 1" 로 본다. 매뉴얼 요약표로는 정해지지 않지만, 원본은 CPD → CPEX → BLS/BHI/BLE/BGT 로
  32비트 비교를 하는 곳이 60곳 넘게 있고 Z 가 이어지지 않으면 이 코드가 틀린다.

### 6. BGND 오류 트랩 (`bgnd_report.py`)

Ghidra 의 BGND 670개를 데이터로 단정하지 않고 위치와 들어오는 경로로 나눴다. 목록은 `build/bgnd_traps.csv`.
670개 중 666개는 바로 뒤에 NOP(A7)이 있는 `BGND; NOP` 관용구다. 491개 함수에 흩어져 있다.

| 분류 | 개수 | 뜻 |
| --- | --- | --- |
| assert | 568 | 조건 분기가 BGND 를 건너뛰는 자리(대부분 `B?? +2; BGND; NOP`). 조건이 거짓일 때만 밟는다 |
| error_branch | 83 | 분기로 들어오는 오류 경로 끝. 예: 앱 시작 코드 RAM 시험 실패 `LBCS` → 7FCED8 |
| fallthrough | 18 | 조건 분기가 아닌 명령 다음(STAB, CLR 등 뒤). PLL 잠금 인터럽트 7FCFC3 도 여기 |
| vector_default | 1 | 7FD01C: 앱 벡터 표 104칸이 가리키는 기본 인터럽트 처리. 처리 함수가 없는 인터럽트가 오면 온다 |

- NOP 이 뒤에 없는 4곳은 확인이 필요하다: 7FE00B(부트로더 머리 7FE000 의 0 채움 안), 7F6910·7F6E93·7F7C26(함수 범위가 FD 고정 페이지 설정 표 근처로 넘어간 곳).
- 근거: CPU12 참조 매뉴얼 6.7 BGND 항목. BDM 이 꺼져 있으면(일반 단일 칩 모드 리셋값 ENBDM=0) BGND 는 BDM 펌웨어를 거쳐 바로
  사용자 프로그램으로 돌아오고, 복귀 주소는 BGND 다음 명령이다. 그러니 실차에서는 이 트랩들이 멈추지 않고 NOP 으로 이어진다.
  S12X(S12XBDM)도 같은지는 S12X 문서로 아직 확인하지 않았다.
- 에뮬레이터는 지금 BGND 에서 멈춘다(실행 중 도달 0건). 실차 동작과 맞추려면 "기록하고 다음 명령으로 진행"으로 바꿔야 한다.

## 남은 일

- legacy DiagnosticStudy, SensorMap, StockStudy*, CanCore `verify_network.py` 대조.
- MOVB/MOVW 의 PC 상대 인덱스 기준 주소 확인(지금은 원천 xb 뒤 남은 바이트로 계산).
- HAL 단위 입출력(`emu_us_set_echo`, `emu_din_set`, `emu_dout_get`)과 `hal_can_frame` 타입 연결.
- COP 리셋, RTI, 실제 사이클 수.
