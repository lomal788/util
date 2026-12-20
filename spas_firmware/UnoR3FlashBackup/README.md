# SPAS 96880-A7000 · Uno R3 백업

**⑨ RESET과 D3은 계속 빼 둡니다.** 기존 STATUS에서 PARTID C483, FSEC FE, SYNC_TICKS 517을 읽은 MC9S12XEQ384CAL 보드에 맞춘 코드입니다. 차량에서 분리한 벤치에서만 사용하세요. 실물 전체 판독은 아직 검증 전입니다.

## 실행 순서

1. ECU와 Uno 사이의 배선을 분리한 상태로 Uno만 USB에 연결합니다. Arduino IDE에서 UnoR3FlashBackup.ino를 열고 Arduino Uno, COM3을 선택해 업로드합니다. 시리얼 모니터와 플로터를 닫습니다.
2. USB를 빼고 ECU 전원도 꺼진 상태에서 아래 두 선만 연결합니다. 홀 번호는 MCU 글자를 바로 읽는 방향에서 상단 왼쪽부터 셉니다.

   | Uno R3 | SPAS |
   | --- | --- |
   | GND | ③ GND |
   | D2 | 1 kΩ 직렬 저항을 거쳐 ⑤ BKGD |

3. Uno는 PC USB로 켜고, SPAS는 기존에 STATUS에 성공한 벤치 전원과 순정 커넥터로 켭니다. 제공한 배선도상 A1은 IGN1, A8은 접지입니다. ②에는 아무것도 연결하지 않습니다. 5V 두 전원을 서로 잇거나 상단 홀에 12V를 넣지 마세요.
4. 전원이 안정된 뒤 StartBackup.cmd를 더블클릭하고 **검은 창에 BACKUP을 입력한 뒤 Enter**를 누릅니다. 시리얼 모니터는 열지 않습니다. 포트를 열면 Uno 자체가 재시작할 수 있습니다. 이 스케치는 SPAS에 리셋 신호를 보내지 않습니다.
5. 최종 안내가 표시될 때까지 USB와 벤치 전원을 유지합니다. 몇 초 기다렸다는 사실만으로 ECU의 자체 기록이 끝났다고 판단할 수 없습니다. 측정 중 전원을 끊거나 RESET을 연결하지 마세요. 작업이 끝나면 ECU의 정상 종료 절차를 따릅니다.

## 결과 확인

실행마다 이 폴더 아래 backups 안에 날짜와 시간으로 새 폴더를 만듭니다. report.json에는 진행 상태, 비교 결과와 SHA-256 값이 들어갑니다.

- P-Flash.bin은 393,216바이트입니다. 0x780000–0x79FFFF와 0x7C0000–0x7FFFFF를 순서대로 붙입니다.
- D-Flash.bin은 32,768바이트입니다. 0x100000–0x107FFF의 원시 데이터입니다. 논리 EEPROM이나 파티션 설정은 별도로 내보내지 않습니다.
- 각 영역을 두 번 읽어 길이와 내용, 기본 이상 여부를 확인합니다. 결과가 MATCH인 영역만 완료본으로 취급하세요. P 검증에 실패하면 D를 읽지 않습니다. D 검증에 실패해도 이미 비교를 통과한 P는 보존합니다.
- MISMATCH가 나오면 두 .raw 파일과 report.json의 첫 차이 주소를 보존합니다. 실행 중 ECU가 데이터를 갱신했을 수도 있고 통신 오류일 수도 있습니다. .part는 미완료입니다. 전체가 00 또는 FF이면 빈 영역과 판독 오류를 구별할 수 없어 보류합니다.
- ERR, 시간 초과, DEBUG_PAGE_UNCONFIRMED가 뜨면 작업을 중단하고 화면과 report.json을 보관하세요. 마지막 오류는 디버거 페이지가 초기값으로 돌아왔는지 확인하지 못했다는 뜻입니다. 자동 재시도나 강제 리셋은 하지 않습니다.

## 동작 범위

보안 상태와 칩 ID가 일치해야 시작합니다. 칩 ID는 여러 모델이 공유하므로 다른 모듈에 적용하지 마세요. 플래시 기록, 삭제, 잠금 해제, CPU 정지 기능은 없습니다. 디버거의 휘발성 페이지 레지스터 BDMGPR에는 값을 씁니다. 정상적으로 읽은 256바이트마다 원래 값 0으로 되돌려 확인합니다. CPU의 PPAGE와 EPAGE는 변경하지 않습니다.

각 블록 전후에 플래시 상태와 EEE 대기 기록을 확인합니다. 검사 사이에 ECU가 자체적으로 쓰는 동작까지 막을 수는 없습니다. 두 판독이 같아도 한 시점의 스냅샷이나 복원 성공을 보장하지 않습니다. PC 전송에는 주소와 순번, CRC 검사를 적용합니다.

이 PC는 Python과 pyserial이 설치되어 있습니다. 기본 포트 COM3과 Uno USB ID 2341:0043을 검사합니다. 포트가 변경됐다면 같은 폴더에서 python backup.py --port COM번호 형식으로 실제 번호를 지정합니다.

## 참고 자료

- [NXP MC9S12XE-Family Reference Manual](https://www.nxp.com/docs/en/data-sheet/MC9S12XEP100RMV1.pdf) 7장 BDM과 26장 384 KiB 플래시
- [MSkjel 원본의 RESET 처리](https://github.com/MSkjel/arduino_frm3_bdm/blob/3b7f854b6ee6a871275e396b94488f46375384fa/arduino_frm3_bdm.ino#L557-L590) 및 [플래시 파일 구성](https://github.com/MSkjel/arduino_frm3_bdm/blob/3b7f854b6ee6a871275e396b94488f46375384fa/frm3.py#L470-L521) · MIT 라이선스는 LICENSE 파일 참조
