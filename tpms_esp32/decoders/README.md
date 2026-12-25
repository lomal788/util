# TPMS 디코더 소스 (rtl_433)

현대/기아 K3(433.92MHz) 센서 후보 디코더. 출처: [merbanan/rtl_433 · `src/devices`](https://github.com/merbanan/rtl_433/tree/master/src/devices).
어느 것이 내 센서에 맞는지는 **실측 캡처로 확정**한다(상위 `../README.md` §6 참조). 최우선 후보는 **Hyundai-VDO**.

| 파일 | 모델명(rtl_433) | 변조 | 대상 |
|---|---|---|---|
| `tpms_hyundai_vdo.c` | Hyundai TPMS (VDO) | FSK PCM Manchester | Continental/VDO 센서 — 현대·기아 광범위. **최우선** |
| `tpms_kia.c` | Kia TPMS (-s 1000k) | FSK PCM Manchester | Kia Rio UB 2011–17 + 일부 현대 (수신 시 `-s 1000000` 필요) |
| `tpms_trw.c` | TRW TPMS OOK/FSK | OOK & FSK Manchester-zerobit | FCC GQ4-70T = **Chrysler 2014–22**. K3 TRW와 다를 수 있음(후보) |
| `tpms_elantra2012.c` | Hyundai Elantra / Honda Civic | — | 보너스 후보 |
| `tpms_schrader_fsk.c` | Schrader FSK (Hyundai i20) | FSK Manchester | 보너스 후보 (Sensata/Schrader) |

## 라이선스
모두 **GPL-2.0-or-later** (rtl_433). 각 파일 상단의 저작권·라이선스 고지를 **삭제하지 말 것**. 수정·이식 시에도 GPL-2 조건을 따른다.

## 사용 메모
- ESP32 이식: [rtl_433_ESP](https://github.com/NorthernMan54/rtl_433_ESP) 또는 [TPMS-RTL433](https://github.com/alatekka/TPMS-RTL433)의 디코더 트리에 해당 `.c`를 넣고 `rtl_433_devices.h`에 `DECL(...)` 등록.
- PC 검증: rtl_433 빌드 후 `rtl_433 -R help`로 프로토콜 번호 확인 → `-R <num>`으로 개별 활성.
