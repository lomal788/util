# yd_can_control — YD K3 2014 CAN/UDS 분석 모음 (인덱스)

기아 K3 쿱(YD, 2014, 버튼시동) 차량의 OBD CAN 캡처를 분석해, 자작 ESP32로
재현할 수 있는 UDS 거래들을 기록한 폴더. **이 파일은 전체 인덱스/요약**이고,
동작별 상세는 아래 개별 문서를 본다.

## 📄 상세 문서
- [`uds_door_lock_unlock.md`](uds_door_lock_unlock.md) — **도어 잠금/해제** (BCM `0x771`, 서비스 `2F`, DID BC00/BC20/BC11)
- [`uds_cluster_clu.md`](uds_cluster_clu.md) — **계기판(CLU)** 보안접근+설정 DID 읽기/쓰기 (`0x7C6`/`0x7CE`)

---

## 1. 공통 정보
| 항목 | 값 |
|---|---|
| 차량 | 기아 K3 쿱 YD, 2014, 푸시스타트 |
| 버스 | OBD-II 포트 **C-CAN 500 kbit/s** (candle0 인터페이스) |
| OBD 핀 | 6번 CAN-H / 14번 CAN-L, 4·5 GND, 16 +12V |
| 프로토콜 | UDS(ISO 14229) over ISO-TP(ISO 15765-2) |
| 원본 로그 | `../../TWAI_S3_LISEN-master/car_logs/` *(읽기 전용, 수정 금지)* |
| 참고 DBC | `../../TWAI_S3_LISEN-master/kia_forte_koup_2013.dbc` |

> ⚠️ C-CAN 버스라 바디 게이트웨이 상태 메시지(CGW 0x541/0x553/0x559)는 이 캡처에 없음.
> 문 잠금 "상태" 전체를 신호 이름으로 읽으려면 바디 B-CAN 캡처가 추가로 필요.

---

## 2. 로그 파일별 UDS 유무

| 로그 파일 | 내용 | UDS |
|---|---|---|
| `dtc_car_test.candump` | 진단 세션·DTC삭제·도어·계기판 | ✅ **모든 UDS가 여기 있음** |
| `can_spas_mdps_test_engine_on_off_one_time.candump` | 엔진 ON/OFF 실데이터 | ⚠️ OBD-II Mode01 PID 폴링(`7DF#02 01 xx`)뿐, UDS 액추에이션 아님 |
| `acc_on_ign_not_on.asc` / `test.asc` | 바디 브로드캐스트 | ❌ 7xx 진단 ID 없음 |
| `car_off_door_open_close_.candump` | 물리적 문 여닫기 | ❌ 진단 아님(바디 상태 확인용) |
| 그 외 candump | 주행/상태 캡처 | ❌ 진단 거의 없음 |

---

## 3. `dtc_car_test.candump` UDS 전수 인벤토리

### 3-A. 상세 문서가 있는 거래
| 모듈 | 요청/응답 | 서비스 | 요약 | 문서 |
|---|---|---|---|---|
| BCM/IGPM(도어) | `771`/`779` | `2F` | DID BC00/BC20 = 잠금/해제, BC11 = 순간동작 | door 문서 |
| 계기판 CLU | `7C6`/`7CE` | `10·22·27·2E` | 보안접근 후 DID0060 읽기/쓰기(값 1840 불변) | cluster 문서 |

### 3-B. 남은 UDS (별도 상세문서는 불필요)

**① 전(全) 모듈 DTC 삭제 스윕** — 스캐너의 "코드 전체 삭제"
- 패턴: 모듈마다 `10 03`(확장세션) → `14 FF FF FF`(ClearDTC 전체그룹), 기능주소 `7DF`로 일괄도 시도.
- 대상 요청 ID: `771, 7A0, 7A5, 7B1, 7B3, 7C6, 7D1, 7D2, 7D4, 7E0, 7E1`, 그리고 `7DF`(functional).
- `14 40 00 / 60 00 / 20 00`(그룹 지정)은 대부분 `7F 14 13`(길이오류)로 거부, `14 FF FF FF`만 긍정(`54`).

**② 산발 데이터 읽기 (ReadDataByID 0x22)**
- `7E0`(엔진 EMS) `DID E024`
- `7A0` `DID B001`

**③ 세션 서브펑션**
- `10 03`(확장): 거의 전 모듈.
- `10 81` / `10 90`(HKMC 제조사 특수 세션): `796, 7A4, 7A7, 7C5, 7D2, 7E0, 7E7` — 스캐너 모듈 인식/웨이크용 추정.

**④ OBD-II (UDS 아님, 참고)**
- `can_spas_mdps_...candump`: `7DF#02 01 xx` = Mode 01 현재데이터 폴링(엔진 ON/OFF 실측).

---

## 4. ECU 진단 ID 맵 (응답 = 요청 + 8)

| 요청 | 응답 | 모듈 | 확신도 | 비고 |
|---|---|---|---|---|
| `7E0` | `7E8` | 엔진 EMS | 확실 | OBD-II·DID E024·세션·DTC삭제 |
| `7E1` | `7E9` | 변속기 TCU | 확실 | 세션·DTC삭제 |
| `7DF` | — | 기능주소(전체) | 확실 | OBD-II / 전체 DTC삭제 |
| `771` | `779` | BCM/IGPM(도어) | 확실 | 도어 2F |
| `7C6` | `7CE` | **계기판 CLU** | 확실(사용자 확인) | 보안접근+DID0060 쓰기 |
| `7A0/7A4/7A5/7A7` | `7A8/7AC/7AD/7AF` | 바디/편의 계열 | 추정 | 세션·DTC삭제 |
| `7B1/7B3` | `7B9/7BB` | 섀시(ABS/ESC 등) | 추정 | 세션·DTC삭제 |
| `7D1/7D2/7D4` | `7D9/7DA/7DC` | 바디/안전 계열 | 추정 | 세션·DTC삭제 |
| `796/7C5/7E7/743` | `79E/7CD/7EF/74B` | 미확정 | 낮음 | 세션 |

---

## 5. 공통 재현 메모 (ESP32 TWAI)
- 500 kbit/s, 11bit 표준 ID. 요청은 보통 **단일프레임**(앞 1바이트 = 길이).
- 응답이 8바이트 넘으면 **ISO-TP 멀티프레임** → First Frame(`1x`) 받으면 **Flow Control `30 00 00`** 송신.
- `7F ss 78`(responsePending)은 에러 아님 — 최종응답까지 대기.
- 세션 유지 필요 시 2~3초 주기 `3E 00`(TesterPresent).
- **읽기(22)·세션(10)·TesterPresent(3E)** 는 안전. **쓰기(2E)·루틴(31)·IO제어(2F)** 는 신중히(원값 백업).

---

## 6. 미확정 / 할 일
- [ ] 도어 BC00 vs BC20 = 잠금/해제 라벨 최종 확정(실차 1회 테스트 or 조작 순서).
- [ ] 계기판 DID 0060(1840)/0070(0040) 의미, Seed→Key 알고리즘.
- [ ] `7A0 DID B001`, `7E0 DID E024` 내용.
- [ ] 바디 B-CAN 캡처 확보 시 잠금 "상태" 신호 DBC 라벨링.
- [ ] 미확정 모듈 ID(796/7C5/7E7/743) 정체.

---

*출처: `TWAI_S3_LISEN-master/car_logs/dtc_car_test.candump` 외. 상세 타임스탬프·프레임은 각 상세 문서 참조.*
