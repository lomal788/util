# tpms_decoders (ESP-IDF 컴포넌트)

`../../../decoders/*.c`(rtl_433, GPL-2)에서 **프로토콜 파라미터(프리앰블·필드 오프셋·스케일·CRC)**를 이식한 **바이트 파서**.

- 담당: "Manchester 디코드되고 프리앰블 제거된 payload 바이트" → `{id, 압력, 온도}` + CRC 검증.
- **담당 아님**: 펄스→바이트(Manchester 디코드)는 `components/cc1101/cc1101.c` 의 `cc1101_rx_packet()`에서 한다(현재 TODO).

| 함수 | 길이 | 압력 | 온도 | CRC |
|---|---|---|---|---|
| `tpms_parse_hyundai_vdo` | 10B | `b[6]×1.375` kPa | `b[7]−50` | poly 0x07 init 0xAA, b[0..8]==b[9] |
| `tpms_parse_kia` | 9B | `(…/5)` PSI→kPa | `−50` | poly 0x07 init 0x76, 상위5bit |
| `tpms_parse_trw` | 11B | `b[6]×0.4` PSI→kPa | `b[7]−50` | SMBUS poly 0x07, self-check=0 |

실측 후 자기 센서에 맞는 1개만 남겨도 되고, 안 맞으면 상위 문서 §6 "디코더 맞추는 표준 절차"로 새 파서를 추가한다.

## 라이선스
파라미터 출처가 rtl_433(GPL-2-or-later)이므로, 이 컴포넌트도 동일 조건으로 취급한다. 원본 고지는 `../../../decoders/` 참조.
