# test_vs_emu

원본 에뮬레이터(`lib/emu_s12x`)와 `spas_core` 를 비교하는 시험 자리다. design.md 7.2 를 따른다.

- 7.2.1 함수 단위 비교: `emu_call` 로 원본 함수 하나를 실행하고, 같은 입력을 대응 C 함수에 넣어 반환값·쓴 RAM·하위 호출을 비교한다.
- 7.2.2 전체 실행 비교: 같은 입력 이벤트를 두 쪽에 틱마다 넣고 CAN 송신·출력·NV 기록을 비교한다.

`emu_call`·메모리 기록·대역은 준비됐다(`test/test_emu`, notes/emu.md 9절). 첫 기능을 옮길 때 시험 코드를 두고 `platformio.ini` 의 `test_ignore` 에서 뺀다.
