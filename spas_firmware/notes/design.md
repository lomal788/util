# SPAS 대체 펌웨어 설계

대상: K3 YD SPAS 96880-A7000, MCU MC9S12XEQ384 (HCS12X), 원본 컴파일러 Cosmic CXS12X ([compiler.md](compiler.md))

## 1. 배경과 목표

- MC9S12XEQ384 는 단종됐다. 같은 부품 번호의 ECU 는 중고 시장과 폐차장 모두에서 찾지 못했다. 이 옵션이 들어간 차량 자체가 적게 팔렸다.
- 지금 ECU 가 고장 나면 대체할 방법이 없다.
- **목표: 원본과 동작, 알고리즘, 흐름이 같은 C 펌웨어를 만들어 구할 수 있는 MCU 에서 돌린다.**
  - 같은 입력(CAN, 초음파 센서, 버튼, 차속)에 대해 같은 출력(CAN 송신, 경고, DTC, 비휘발 기록)을 낸다.
  - 원본 바이너리와 바이트 단위로 같을 필요는 없다. 원본 컴파일러도 쓰지 않는다.
- 원본은 CAN 버스 1개만 쓴다.
- 개발과 검증은 ESP32-S3 (N8R2: Flash 8MB, quad PSRAM 2MB) 에서 하고, 차량에 장착할 최종 보드는 필요하면 다른 MCU(예: 자동차용 NXP S32K 계열)로 옮긴다.

## 2. 원칙

1. **로직과 하드웨어 분리.** 로직(`lib/spas_core`)은 표준 C 만 쓴다. 하드웨어 접근은 전부 HAL 을 거친다.
2. **원본이 기준.** 의미를 추측해서 고치지 않는다. 원본에 버그처럼 보이는 동작이 있어도 일단 그대로 재현하고 기록한다.
3. **검증은 에뮬레이터와의 비교.** 원본 바이너리를 HCS12X 에뮬레이터로 실행한 결과와 새 C 의 결과를 같은 입력으로 비교한다.
4. **실차는 마지막.** 로직 동일성은 PC 에서 끝낸다. 실차 시험은 HAL 과 하드웨어 확인용이다.
5. **원본 ECU 보호.** 분석 중에는 원본 ECU 에 쓰지 않는다. 읽기만 한다.

## 3. 전체 구조

```
                 ┌──────────────── 검증 (PC, pio test -e native) ────────────────┐
                 │                                                               │
 org/P-Flash.bin ┼─► HCS12X 에뮬레이터 ─► 출력·RAM·비휘발 기록 ─┐                   │
                 │        ▲                                   ├─► 비교 + 분기 커버리지 │
 입력 생성기 ──────┼────────┤                                   │                   │
                 │        ▼                                   │                   │
                 │   spas_core + hal_pc ─► 출력·상태 ───────────┘                   │
                 └───────────────────────────────────────────────────────────────┘

 차량:  spas_core + hal_esp32 (ESP-IDF)  ─►  ESP32-S3 보드 ─►  (나중에) spas_core + hal_<MCU>
```

## 4. 저장소 구조

```
spas_firmware/
├─ platformio.ini
├─ lib/
│  ├─ spas_core/       원본 로직, 순수 C. 의존성은 hal 만
│  ├─ hal/             hal.h 인터페이스
│  ├─ hal_esp32/       ESP-IDF 구현 (TWAI, GPTimer/RMT/MCPWM, NVS, 워치독)
│  └─ hal_pc/          PC 구현 (입력 주입, 출력 기록, 가상 시간)
├─ src/
│  └─ main.c           ESP32 진입점: HAL 초기화 → spas_core 스케줄러
├─ test/
│  ├─ test_core/       로직 단위 시험 (Unity)
│  └─ test_vs_emu/     원본 에뮬레이터와의 비교 시험
├─ tools/
│  ├─ ghidra/          Ghidra 프로젝트 생성·동기화 스크립트
│  └─ emu/             HCS12X 에뮬레이터, 입력 생성기, 커버리지 집계
├─ config/             symbols.csv 등 Ghidra 와 주고받는 텍스트 자료
├─ notes/              설계·분석 문서
├─ org/                원본 덤프 (수정 금지)
└─ legacy/             이전 분석 (참고 자료)
```

### platformio.ini

```ini
[platformio]
default_envs = esp32

[env]
build_flags = -std=gnu11 -Wall -Wextra

[env:esp32]
platform = espressif32
board = esp32-s3-devkitc-1  ; ESP32-S3 N8R2, TWAI 1개 (원본 CAN 1개)
board_build.flash_size = 8MB
debug_tool = esp-builtin    ; 내장 USB-JTAG
framework = espidf
lib_deps = spas_core, hal, hal_esp32
lib_ignore = hal_pc

[env:native]
platform = native
build_src_filter = -<*>     ; ESP32 main.c 제외
lib_deps = spas_core, hal, hal_pc
lib_ignore = hal_esp32
test_framework = unity
```

### 개발 보드

- **ESP32-S3 N8R2** (예: ESP32-S3-DevKitC-1 N8R2). TWAI 1개로 원본의 CAN 1개를 처리한다.
- 고른 이유: 내장 USB-JTAG 으로 프로브 없이 디버깅·업로드·로그가 되고, 쓸 수 있는 GPIO 가 많다.
- PSRAM 은 원본 기능에 필요 없다. ESP-IDF 에서는 sdkconfig 의 `CONFIG_SPIRAM` 을 꺼 둔다. quad PSRAM(R2)이라 추가 핀을 차지하지 않는다. octal PSRAM(R8) 모델은 GPIO35~37 을 차지하므로 쓰지 않는다.
- CAN 트랜시버는 3.3V 동작 제품을 쓴다(예: SN65HVD230, TJA1051T/3).
- 일반 모듈의 동작 온도는 -40~85°C 다. 차량 장착용은 나중에 자동차용 MCU 로 옮길 때 다시 정한다.

## 5. spas_core (로직)

- 표준 C(`stdint.h`, `stdbool.h`, `string.h`)와 `hal.h` 만 포함한다. ESP-IDF 헤더를 넣으면 `native` 빌드가 깨지므로 바로 드러난다.
- 원본 기능 단위로 모듈을 나눈다. 이름은 분석이 진행되면서 확정한다.

| 모듈 (예정) | 원본 기능 |
|---|---|
| `sched` | 주기 작업 스케줄러, 원본 주기 유지 |
| `can_rx` / `can_tx` | CAN 메시지 해석과 생성, 송신 주기 |
| `sensor` | 초음파 거리 계산, 센서 진단 |
| `park` | 공간 탐색, 경로 후보, 기준점, 주차 상태 머신 |
| `steer` | MDPS 조향 요청 생성 |
| `diag` | 진단 서비스, DTC 98개 발생·해제 |
| `cluster` | 계기판 표시, 경고음 |
| `nv` | 보정값·이력 저장 형식 (원본 D-Flash 레코드와 같은 의미) |

- 시간은 HAL 이 주는 틱으로만 계산한다. 원본 스케줄러 주기를 틱 단위로 들고 있는다.
- 원본 D-Flash 의 보정값은 `spas_core` 가 읽는 바이트 배열 형식을 유지한다. 저장 위치는 HAL 이 정한다.
- 원본의 RAM 전역 변수는 구조체로 묶되, 비교 시험에서 원본 RAM 주소와 대응시킬 수 있게 대응표를 둔다.

## 6. HAL 인터페이스

원본 기능 단위로 정의하고, MCU 고유 개념(TWAI, RMT 등)은 구현 안에만 둔다. 아래는 초안이고, 원본 입출력 분석 결과로 확정한다.

```c
/* 시간 */
uint32_t hal_tick_ms(void);

/* CAN */
typedef struct { uint32_t id; uint8_t dlc; uint8_t data[8]; } hal_can_frame;
/* 원본은 CAN 버스 1개만 쓴다 */
bool hal_can_send(const hal_can_frame *f);
bool hal_can_recv(hal_can_frame *f);      /* 없으면 false */
hal_can_state hal_can_status(void);       /* 버스 오프 등 */

/* 초음파 센서 */
void hal_us_trigger(uint8_t sensor);
bool hal_us_result(uint8_t sensor, hal_us_echo *out);

/* 디지털 입출력 (버튼, 표시등, 전원 유지 등) */
bool hal_din(hal_input in);
void hal_dout(hal_output out, bool on);

/* 비휘발 저장 (원본 D-Flash/EEE 대체) */
bool hal_nv_read(uint16_t addr, void *buf, uint16_t len);
bool hal_nv_write(uint16_t addr, const void *buf, uint16_t len);

/* 안전 */
void hal_wdt_kick(void);
```

- `hal_esp32`: TWAI + 외부 CAN 트랜시버, GPTimer/RMT/MCPWM 으로 초음파 타이밍, NVS 또는 전용 Flash 파티션, 태스크 워치독. Wi-Fi/BT 는 디버그 로그 용도로만, 기본은 끈다.
- `hal_pc`: 입력 큐에서 CAN·센서·버튼 값을 공급하고, 출력과 비휘발 기록을 남기며, 시간은 가상 틱으로 진행한다.

## 7. 검증

### 7.1 에뮬레이터

- 원본 `org/P-Flash.bin`, `org/D-Flash.bin` 을 그대로 실행하는 HCS12X 에뮬레이터 하나를 `tools/emu/` 에 둔다.
- legacy 의 모듈별 `cpu.py` 5개는 이것으로 통합하고 더 쓰지 않는다.
- 주변장치(MSCAN, ECT 타이머, Flash 제어기, CRG/PLL)는 HAL 과 같은 수준의 동작만 모델링한다: 같은 입력 큐에서 받고 같은 형식으로 출력을 남긴다.
- 실행한 분기를 기록한다(분기 커버리지).

### 7.2 비교

- 같은 입력 시퀀스를 원본(에뮬레이터)과 `spas_core + hal_pc` 에 넣는다.
- 비교 대상
  1. 송신 CAN 프레임: ID, 데이터, 순서, 시각(틱)
  2. 디지털 출력, 경고음, 표시
  3. 비휘발 기록: 주소, 내용, 순서
  4. 주요 RAM 상태: 대응표로 원본 주소와 새 C 변수를 짝지어 매 주기 비교
- 차이가 나면 첫 번째로 달라진 주기와 변수를 보고한다.

### 7.3 입력 생성 (실차 녹화 없이)

- CAN 메시지 값과 순서, 센서 거리, 버튼, 차속, 전원 상태를 경계값과 무작위 조합으로 만든다.
- 에뮬레이터의 분기 커버리지가 더 늘지 않을 때까지 반복한다.
- 커버리지를 늘린 입력은 회귀 시험 묶음으로 저장한다.
- 원본에서 끝까지 실행되지 않은 분기는 목록으로 남기고, 이유(도달 불가, 고장 상황 전용 등)를 기록한다.

### 7.4 완료 기준

- 기능 모듈 하나: 그 모듈의 원본 분기를 모두 밟는 입력 묶음에서 출력과 상태가 원본과 같다.
- 전체: 모든 모듈이 위 기준을 만족하고, 전체 입력 묶음으로 원본 바이너리 전체와 비교해 차이가 없다.

## 8. 진행 순서

| 단계 | 내용 | 예상 |
|---|---|---|
| 1 | Ghidra 프로젝트, legacy 이름 가져오기 ([ghidra.md](ghidra.md)) | 며칠 |
| 2 | 통합 에뮬레이터, 입력 생성기, 커버리지, `hal_pc` | 1~3주 |
| 3 | 원본 입출력 목록 확정 → HAL 인터페이스 확정 | 1주 |
| 4 | `spas_core` 기능별 재작성과 비교 검증 | 2~4개월 |
| 5 | `hal_esp32` 구현, 벤치 시험 | 2~4주 |
| 6 | 초음파·입출력 하드웨어 (센서 구동 회로, 레벨 변환, 차량 전원) | 1~2개월, 4·5와 병행 |
| 7 | 실차 시험 (조향 출력 끈 상태부터 단계적으로) | 수 주 |

합계는 대략 4~8개월이다. 2단계 다음에 기능 하나(예: CAN 수신)를 끝까지 옮겨 보고 걸린 시간으로 다시 추정한다.

## 9. 기존 자료 활용

- **쓴다:** legacy 의 주소별 분석 결과(CAN ID와 버퍼, DTC 98개, 점프표, D-Flash 레이아웃, 스케줄러, 인터럽트 분배, RAM 변수 의미). Ghidra 이름·주석으로 가져오고, 모듈 설계의 근거로 쓴다.
- **안 쓴다:** legacy 의 C 코드(`.inc` 등). 어셈블리를 명령 단위로 옮긴 에뮬레이터 코드라 의미 단위 C 의 출발점이 될 수 없다.
- **Ghidra 결과:** 함수 경계, 호출 규약, 시그니처, 타입. `spas_core` 를 쓸 때 원본 흐름을 읽는 기본 도구다.

## 10. 위험과 대응

| 위험 | 대응 |
|---|---|
| 초음파 센서 신호 방식을 모름 | 원본 ECT 타이머 코드 분석, 필요하면 원본 ECU 동작 중 신호를 오실로스코프로 측정 (읽기만) |
| 3.3V ESP32 와 5V/12V 차량 신호 | 모든 입출력에 레벨 변환과 보호 회로 |
| 차량 환경(온도, 크랭킹 전압 강하, 잡음) | 시제품은 ESP32, 장착용은 자동차용 MCU 와 차량용 전원 설계로 옮김 |
| 조향 제어 오동작 | 에뮬레이터 비교에서 조향 관련 분기 커버리지 100% 를 요구하고, 실차는 조향 출력 차단 상태부터 시험 |
| 원본 ECU 고장 | 백업을 다른 매체에도 보관, 기판 사진과 회로 기록, 보드 수리를 1차 대응으로 |

## 11. 미정 사항

- 원본 입출력 전체 목록: CAN 속도, 초음파 센서 수와 구동 방식, 그 밖의 디지털·아날로그 입출력
- 장착용 최종 MCU
- 비휘발 데이터 이전 방식 (원본 D-Flash 의 보정·이력 레코드를 새 저장소 형식으로)
