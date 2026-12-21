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

### 3.1 원본 P-Flash 의 두 프로그램

원본 P-Flash 에는 부트로더와 앱이 따로 들어 있다. 에뮬레이터로 리셋부터 main 이후까지 실행하고 Ghidra 디컴파일로 확인했다(2026-12-21).
둘은 서로 다른 시작 코드, 벡터 처리, GPAGE 기본값(부트로더 7F, 앱 0F)을 쓴다.
대체 펌웨어의 1차 대상은 **앱**이다. 부트로더(재프로그래밍 기능)를 새 펌웨어로 옮길지는 따로 정한다(11장).

| 구역 | 글로벌 주소 | 내용 |
|---|---|---|
| 부트로더 | FF:E000–FFFF (7FE000–7FFFFF) | 리셋 코드 E2D0, 부트 main E83B, 하드웨어 벡터 FF10–FFFE 와 분기 스텁, 플래시 드라이버 |
| 부트로더 | FE:8000–A582 (7F8000–7FA582) | 클럭·PLL 초기화(FE:8000), 진입 판단(FE:8953), 앱 검사(FE:8BF2, 8AAC) |
| 앱 | E0–E7, F0–FD 페이지, FF:C000–DBFF | 앱 시작 코드 CDD1, main F9:8D04, 앱 벡터 표 FD:7F10–7FFF |
| 앱 끝 표식 | 7FDBF8, 7FDFF8 | `A5 96` (앱 검사가 읽는 프로그램 완료 표식) |

### 3.2 부트로더

1. **리셋 → E2D0 (부트로더 시작 코드).** SP=3FFF, RPAGE=FD, PPAGE=FF. 복사 표(E2BA)로 부트로더 RAM 을 초기화하고 2386–2FFF 를 0 으로 채운다. GPAGE 를 7F 로 두고 `JSR E83B`.
2. **E83B (부트로더 main).** `SEI` 후 FE:8000 에서 클럭·PLL(SYNR C5, REFDV 80)을 맞춘다. 그다음 두 가지를 판단한다.
   - FE:8953 재프로그래밍 요청: 전원 리셋(CRGFLG.PORF)이 아니고 RAM 0FD000 이 `A5A5` 면 1 을 돌려준다. 그러면 부트로더에 머문다(E866 이후). 0FD000 은 매번 지운다.
   - FE:8BF2 앱 검사: 7FF09D 의 표(표식 B5, 2개 영역: 780000+7DC00, 7FDC00+400)에서 각 영역 끝 16바이트를 읽어 `A5 96` 표식을 확인한다. CRC 는 아니다. 모두 맞으면 1.
   - 요청이 없고 앱 검사가 통과하면 `JSR [7FFE]` 로 앱 리셋 벡터(FD:7FFE = CDD1)로 간다.
3. **인터럽트 분기.** 하드웨어 벡터 FF10–FFF6 은 모두 `LDAB #벡터 하위 바이트; JMP EAD6` 스텁이다. EAD6 은 7FF0B8 의 바이트(7F)를 상위, B 를 하위로 한
   로컬 주소(예: FF10 → 7F10)에서 처리 함수 주소를 읽어 점프한다. 즉 앱 실행 중에도 인터럽트는 부트로더 스텁을 거쳐 앱 벡터 표로 간다.
4. 부트로더에 머무는 경로(E866 이후, 재프로그래밍)는 아직 분석하지 않았다.

### 3.3 앱

1. **CDD1 (앱 시작 코드, 부트로더와 별도).** 설정 표 FD:7C36–7C44 에서 RPAGE=FD, EPAGE=FE, PPAGE=FE, IVBR=FF 를 읽고 DIRECT=10, SP=4000, COPCTL=00(7C44) 으로 둔다.
   7C36 bit7 이 켜져 있으면 RAM 시험(55/AA 패턴, RPAGE 를 바꿔 가며 전 영역)을 한다. 실패하면 7FCED8 의 BGND 트랩으로 간다.
   이어서 앱 복사 표(FD:50D6)로 초기값을 RAM 으로 복사하고(0F:D034 788바이트, 0F:A000 58바이트), 0 초기화 구역을 채운다.
   이 복사 표의 GPAGE 값이 0F 라서 main 진입 때 GPAGE=0F 가 된다.
2. **D017 → `CALL F9:8D04` (앱 main).** main 은 돌아오지 않고 F9:8D28 의 작업 루프를 돈다.
3. **앱 벡터 표 FD:7F10–7FFF.** 실제 인터럽트 처리 함수를 정한다. 쓰지 않는 104칸은 모두 D01C 를 가리키고, D01C 는 `BGND; NOP` 다(처리 함수 없는 인터럽트 트랩).
4. GPAGE 는 앱 실행 중 기본 0F 다. G 명령 앞에서 다른 값을 쓰면 끝나고 0F 로 되돌린다. D-Flash 에 24비트 포인터로 접근하는 곳은 포인터 상위 바이트를 GPAGE 에 넣는다(실행에서 본 곳 8곳, 값 10).
5. 코드 곳곳의 `B?? +2; BGND; NOP` 은 단언(assert) 트랩이다(notes/emu.md 6절). BDM 이 꺼진 실차에서는 멈추지 않고 다음 명령으로 이어진다.

### 3.4 대체 펌웨어에 주는 영향

- 앱 쪽: 앱 시작 코드(CDD1: 페이지 설정, RAM 시험, 초기값 복사)와 main 이후를 재현한다. 부트로더가 하던 클럭 설정은 HAL 초기화가 맡는다.
- 부트로더 쪽(옮길지 미정): 옮기지 않으면 진단 재프로그래밍 경로가 없어진다. 앱이 0FD000 에 `A5A5` 를 쓰고 리셋해서 부트로더로 들어가는 경로가 있을 수 있는데,
  앱 쪽에서 이 값을 쓰는 곳은 아직 찾지 않았다.
- 인터럽트: 새 펌웨어는 부트로더 스텁 없이 앱 벡터 표의 처리 함수에 바로 연결하면 된다. 처리 함수 없는 인터럽트의 동작(D01C 트랩)도 정해야 한다.

## 4. 저장소 구조

```
spas_firmware/
├─ platformio.ini
├─ lib/
│  ├─ spas_core/       원본 로직, 순수 C. 의존성은 hal 만
│  ├─ hal/             hal.h 인터페이스
│  ├─ hal_esp32/       ESP-IDF 구현 (TWAI, GPTimer/RMT/MCPWM, NVS, 워치독)
│  ├─ hal_pc/          PC 구현 (입력 주입, 출력 기록, 가상 시간)
│  └─ emu_s12x/        원본 실행용 HCS12X 에뮬레이터 (native 전용)
├─ src/
│  └─ main.c           ESP32 진입점: HAL 초기화 → spas_core 스케줄러
├─ test/
│  ├─ test_core/       로직 단위 시험 (Unity)
│  └─ test_vs_emu/     원본 에뮬레이터와의 비교 시험
├─ tools/
│  ├─ ghidra/          Ghidra 프로젝트 생성·동기화 스크립트
│  └─ emu/             입력 생성기, 커버리지 집계·보고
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
lib_ignore = hal_pc, emu_s12x

[env:native]
platform = native
build_src_filter = -<*>     ; ESP32 main.c 제외
lib_deps = spas_core, hal, hal_pc, emu_s12x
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

원본 `org/P-Flash.bin`, `org/D-Flash.bin` 을 그대로 실행하는 HCS12X 에뮬레이터 하나를 `lib/emu_s12x/` 에 C 로 둔다.
legacy 의 모듈별 `cpu.py` 5개는 이것으로 대체하고 더 쓰지 않는다.

- **C 로 작성:** 커버리지를 늘리려면 입력 조합을 수천~수만 번 돌려야 해서 Python 해석 방식은 느리다.
- **같은 프로세스:** `native` 시험에서 `spas_core` 와 한 프로세스에 띄워 틱마다 나란히 돌리고 비교한다.
- **ESP32 빌드에서 제외:** `[env:esp32]` 의 `lib_ignore` 에 넣는다.

```
lib/emu_s12x/
├─ cpu.c        HCS12X 명령어 (CPU12X 전체, 0x18 확장, CALL/RTC, G-명령)
├─ mem.c        MMC: 로컬→글로벌 변환 (PPAGE/RPAGE/EPAGE/GPAGE), Flash·RAM·EEE
├─ int.c        인터럽트: 벡터, 우선순위, I/X 마스크
├─ periph/
│  ├─ mscan.c   CAN0: 수신 버퍼, 송신 버퍼 3개, 플래그, 인터럽트
│  ├─ ect.c     타이머, 입력 캡처, 출력 비교 (초음파 타이밍)
│  ├─ pit.c     주기 타이머 / RTI (스케줄러 틱 원천)
│  ├─ crg.c     PLL 잠금, COP 워치독
│  ├─ ftm.c     Flash 명령 (D-Flash 쓰기·지우기, EEE)
│  ├─ atd.c     아날로그 입력 (사용하면)
│  └─ port.c    디지털 입출력
├─ cover.c      분기 커버리지 (명령 주소별 실행, 조건 분기 taken/not-taken)
└─ emu.h        외부 API
```

주변장치는 레지스터 동작을 전부 흉내 내지 않는다. **HAL 과 같은 경계까지만** 모델링해서 에뮬레이터와 `hal_pc` 의 입출력 형식을 같게 한다.
구현하지 않은 레지스터 접근은 주소와 PC 를 로그로 남기고, 필요한 것부터 채운다.

```c
emu_t *emu_create(const uint8_t *pflash, const uint8_t *dflash);
void   emu_reset(emu_t *e);
void   emu_run_ticks(emu_t *e, uint32_t ticks);       /* 스케줄러 틱 단위 진행 */

/* hal 과 같은 단위의 입출력 */
void   emu_can_push(emu_t *e, const hal_can_frame *f);
bool   emu_can_pop_tx(emu_t *e, hal_can_frame *f, uint32_t *tick);
void   emu_us_set_echo(emu_t *e, uint8_t sensor, const hal_us_echo *echo);
void   emu_din_set(emu_t *e, hal_input in, bool v);
bool   emu_dout_get(emu_t *e, hal_output out);

/* 검사용 */
uint8_t emu_read_global(emu_t *e, uint32_t addr);     /* RAM 비교 */
const emu_nv_log *emu_nv_log(emu_t *e);               /* D-Flash 기록 내역 */
const emu_cover  *emu_cover(emu_t *e);
```

#### 만들기 전에 확인할 것

1. **XGATE 사용 여부.** 쓴다면 XGATE 도 에뮬레이트해야 한다. XGATE 설정 레지스터 접근으로 확인한다.
2. **실제로 쓰는 주변장치.** 원본 코드가 접근하는 레지스터 주소를 모아 구현 목록을 정한다.
3. **EEE 사용 여부.** D-Flash 를 EEE 로 쓰는지, Flash 명령으로 직접 쓰는지에 따라 `ftm.c` 범위가 정해진다.

#### 에뮬레이터 자체의 검증

비교 기준이 틀리면 모든 비교가 무의미하므로 에뮬레이터부터 검증한다.

- 명령어 단위 시험: CPU12X 레퍼런스 매뉴얼의 결과와 플래그 기준.
- legacy `cpu.py` 가 검증해 둔 구간(부팅, CAN 처리 등)에 같은 입력을 넣어 레지스터·메모리 결과를 대조한다.
- 부팅을 끝까지 실행해 시작 코드의 RAM 초기화 결과와 `main` 진입 상태가 정적 분석과 맞는지 확인한다.

### 7.2 비교

두 단계로 비교한다. **함수 단위 비교가 주력**이고, 전체 실행 비교는 함수들을 합친 뒤의 마무리 확인이다.

| 단계 | 용도 | 비중 |
| --- | --- | --- |
| 7.2.1 함수 단위 | 함수를 C 로 옮길 때마다 그 함수가 원본과 같은지 | 주력 |
| 7.2.2 전체 실행 | 스케줄러, 인터럽트, 타이밍까지 합친 동작이 같은지 | 마무리 |

#### 7.2.1 함수 단위 비교

원본 함수 하나를 에뮬레이터에서 진입점부터 복귀까지만 실행하고, 같은 입력을 `spas_core` 의 대응 C 함수에 넣어 결과를 비교한다.
legacy CanCore 대조가 이 방식이었다.

```
1. 함수가 읽는 RAM 상태를 넣는다 (전역 변수, 버퍼)
2. 인자를 넣는다 (Cosmic 규약: 첫 인자 B/D/X:D, 나머지는 스택)
3. 복귀 표식을 쌓는다 (JSR 2바이트, CALL 3바이트)
4. PC = 함수 시작, PPAGE = 함수 페이지로 실행하고 표식으로 돌아오면 멈춘다
5. 결과를 모은다: 반환값(B/D/X:D), 바뀐 RAM, 호출한 함수와 인자 순서, CAN 송신, 레지스터 쓰기
```

- **장점:** 함수 하나를 짧게 실행하므로 입력을 수십만 가지로 바꿔 넣을 수 있다. 불일치가 나면 그 함수가 틀린 것이다.
  차가 주차 공간 옆을 지나가는 상황을 꾸미지 않아도, 탐지 함수에 거리 데이터를 바로 넣어 시험할 수 있다.
- **읽기·쓰기 집합:** 에뮬레이터가 함수 실행 중 메모리 읽기·쓰기 주소를 기록한다. 이것으로 그 함수의 입력(읽는 RAM)과 출력(쓰는 RAM)을
  자동으로 정하고, `config/ram_map.csv` 로 C 변수에 대응시킨다.
- **하위 호출:** 그대로 실행하거나, 호출 기록만 남기고 정해 둔 값을 돌려주는 대역(stub)으로 바꾼다. C 쪽도 같은 경계로 나눈다.
- **하드웨어 레지스터 접근:** 원본의 레지스터 쓰기와 C 쪽의 HAL 호출을 대응표로 맞춰 비교한다.
- **입력:** 함수의 분기 커버리지가 더 늘지 않을 때까지 경계값과 무작위 값을 만든다. 커버리지를 늘린 입력은 회귀 묶음으로 저장한다.
- **한계:** 인터럽트 사이의 경쟁, 타이밍, 여러 틱에 걸친 상태 변화는 함수 단위로 확인되지 않는다. 이것은 7.2.2 에서 본다.

에뮬레이터 API 추가:

```c
/* 함수 하나 실행. 표식 복귀, 최대 사이클 초과, 멈춤 중 하나로 끝난다 */
int  emu_call(emu_t *e, uint8_t page, uint16_t addr, bool far_call,
              const emu_regs *in, const uint8_t *stack_args, size_t n,
              emu_regs *out, uint32_t max_cycles);

/* 함수 실행 중 메모리 접근 기록 (읽기·쓰기, 글로벌 주소, 값, PC) */
void emu_mem_trace(emu_t *e, bool on);
const emu_mem_log *emu_mem_log(emu_t *e);

/* 하위 호출 대역: 이 주소를 호출하면 실행하지 않고 기록하고 정해 둔 값을 돌려준다 */
void emu_stub(emu_t *e, uint32_t gaddr, uint16_t ret_d);
```

#### 7.2.2 전체 실행 비교


같은 입력 이벤트 목록(시각, 종류, 값)을 에뮬레이터와 `spas_core + hal_pc` 에 넣고 틱마다 나란히 진행한다.

```
입력 이벤트 목록
   ├─► emu:       해당 틱까지 입력 주입 → emu_run_ticks(1)
   └─► spas_core: hal_pc 에 같은 입력 주입 → 스케줄러 1틱
   ▼ 매 틱 비교
송신 CAN 프레임 · 디지털 출력 · D-Flash 기록 · 대응 RAM 변수
   ▼ 첫 불일치에서 멈추고 틱, 항목, 원본 값, 새 값, 원본 PC 위치 보고
```

- 비교 대상
  1. 송신 CAN 프레임: ID, 데이터, 순서, 시각(틱)
  2. 디지털 출력, 경고음, 표시
  3. 비휘발 기록: 주소, 내용, 순서
  4. 주요 RAM 상태: `config/ram_map.csv` 의 대응표(원본 글로벌 주소 ↔ `spas_core` 변수)로 매 틱 비교. 기능을 옮길 때마다 표가 늘어난다.

### 7.3 입력 생성 (실차 녹화 없이)

- CAN 메시지 값과 순서, 센서 거리, 버튼, 차속, 전원 상태를 경계값과 무작위 조합으로 만든다.
- 에뮬레이터의 분기 커버리지가 더 늘지 않을 때까지 반복한다.
- 커버리지를 늘린 입력은 회귀 시험 묶음으로 저장한다.
- 원본에서 끝까지 실행되지 않은 분기는 목록으로 남기고, 이유(도달 불가, 고장 상황 전용 등)를 기록한다.

### 7.4 완료 기준

- 함수 하나: 그 함수의 원본 분기를 모두 밟는 입력 묶음에서 반환값, 쓴 RAM, 하위 호출, 레지스터 쓰기(HAL 호출)가 원본과 같다(7.2.1).
- 기능 모듈 하나: 소속 함수가 모두 위 기준을 만족하고, 모듈 단위 입력 묶음에서 출력과 상태가 원본과 같다(7.2.2).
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
- 부트로더(재프로그래밍)를 새 펌웨어로 옮길지, 옮긴다면 원본 진입 조건(0FD000 = A5A5, 비전원 리셋)과 진단 세션을 그대로 따를지 (3.2, 3.4)
