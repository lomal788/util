# TPMS ESP32-S3 펌웨어 (PlatformIO + ESP-IDF)

K3 YD TPMS 수신기 펌웨어 **골격**. 상위 빌드 플랜은 [`../README.md`](../README.md) 참조.
듀얼코어 분담: **CORE 0 = CC1101 펄스 캡처/디코드**, **CORE 1 = 등록 + BLE(+CAN)**.

## 구조

```
esp32/
├── platformio.ini            # env: esp32-s3, framework = espidf
├── CMakeLists.txt            # IDF 프로젝트
├── sdkconfig.defaults        # NimBLE 등 기본값
├── src/                      # main 컴포넌트(앱)
│   ├── CMakeLists.txt
│   ├── config.h              # 핀·주파수·코어 배치·바퀴 enum
│   ├── tpms.h                # tpms_reading_t
│   ├── main.c                # app_main: 태스크 2개(core0 RF / core1 app)
│   ├── rf_receiver.{c,h}     # CC1101→디코더→큐 (CORE_RF)
│   ├── registration.{c,h}    # ID↔바퀴 매핑 + 공기압빼기 학습 + NVS
│   ├── ble_service.{c,h}     # NimBLE GATT: 데이터 notify + 제어 write
│   └── can_bus.{c,h}         # TWAI (2단계, STAGE2_CAN=1)
└── components/
    ├── cc1101/               # CC1101 SPI 드라이버(골격)
    └── tpms_decoders/        # VDO/Kia/TRW 바이트 파서(실제 파라미터 이식)
```

## 빌드 / 플래시

```bash
# PlatformIO CLI (또는 VSCode PlatformIO)
pio run -e esp32-s3                 # 빌드
pio run -e esp32-s3 -t upload       # 플래시
pio device monitor -b 115200        # 시리얼 로그
```
- IDF 툴체인은 PlatformIO가 자동 설치.
- **2단계 CAN**은 `platformio.ini` 의 `-DSTAGE2_CAN=0` → `1` 로 켠다.

## 동작(골격)

1. `rf_task`(core0): CC1101 수신 → `cc1101_rx_packet()` 가 payload 바이트 반환 → `tpms_parse_*()` 로 디코드 → 큐.
2. `app_task`(core1): 큐 수신 → `reg_feed()`(학습) → `reg_lookup()`(ID→바퀴) → `ble_notify()`(+ 2단계 `can_emit_tpms()`).
3. 등록: 폰에서 제어 특성에 `L1`(학습 on) → **해당 바퀴 공기 빼기** → 압력 변한 ID 검출 → `A<id>,<wheel>` 로 할당(NVS 저장).

## ★ 아직 채워야 할 TODO (골격이라 비어 있음)

| 위치 | 할 일 | 비고 |
|---|---|---|
| `components/cc1101/cc1101.c` | **433.92 레지스터 테이블** + **GDO0 펄스→Manchester 바이트** (`cc1101_rx_packet`) | **핵심.** rtl_433_ESP/SmartRC 참조. 실측 튜닝 |
| `components/tpms_decoders/` | 실측으로 맞는 디코더 확정(안 맞으면 파서 추가) | 상위 §6 "표준 절차" |
| `src/ble_service.c` | NimBLE 호스트 부트스트랩 API를 IDF 버전에 맞게 확인 | bleprph 예제 기준 |
| `src/can_bus.c` | OEM TPMS CAN 프레임 포맷(미공개) 확보 후 송신 | 상위 §8 |
| `src/config.h` | 실제 보드 free-pin 으로 핀 조정 | 스트래핑/USB/PSRAM 회피 |

> 참고: 펄스→바이트(Manchester)는 CC1101+ESP32로 TPMS를 받는 가장 까다로운 부분이라, **먼저 RTL-SDR+rtl_433으로 디코더/파라미터를 확정**한 뒤 이 펌웨어의 `cc1101.c`를 채우는 것을 권장(상위 §6).

## 디코더 파라미터 출처
`components/tpms_decoders/` 의 압력/온도 스케일·CRC·필드 오프셋은 `../decoders/*.c`(rtl_433, GPL-2)에서 이식. 라이선스 동일.
