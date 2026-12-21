# 원본 컴파일러 식별

대상: `org/P-Flash.bin` (SHA-256 `2f1b8495…ab1b`), MC9S12XEQ384 (HCS12X)

## 결론

**COSMIC C Cross Compiler for HCS12X (CXS12X)** 로 판단한다. 버전은 미확정.

NXP/Freescale CodeWarrior 는 아니다. 근거는 시작 코드가 Cosmic `crtsx.s` 와 명령 단위로 같다는 점이다.

## 근거 1: 리셋 시작 코드 (FF:E2D0)

리셋 벡터 `FF:FFFE → E2D0`.

```
FF:E2D0  lds   #$3FFF          ; __stack
FF:E2D3  movb  #$FD, $0016     ; RPAGE   (S12X 전용 추가분)
FF:E2D8  movb  #$FF, $0015     ; PPAGE   (S12X 전용 추가분)
FF:E2DD  ldx   #$E2BA          ; __idesc__
FF:E2E0  ldy   2,x+            ; ROM 데이터 시작
ibcl:
FF:E2E2  ldaa  5,x+            ; 플래그 바이트
FF:E2E4  beq   zbss
FF:E2E6  bpl   nopg
FF:E2E8  leax  2,x             ; 페이지 정보 건너뜀
nopg:
FF:E2EA  bita  #$60            ; 이동 대상 코드 세그먼트 검사
FF:E2EC  bne   dseg
FF:E2EE  ldy   -2,x
FF:E2F0  bra   ibcl
dseg:    pshx / tsta / bmi(글로벌 복사: GPAGE + gstab) / movb 1,y+,1,x+ / ibne d
zbss:
FF:E31D  ldx   #$2386          ; __sbss
FF:E320  clrb
FF:E323  std   2,x+
FF:E325  cpx   #$3000          ; __memory
FF:E32A  movb  #$7F, $0010     ; GPAGE
FF:E32F  jsr   $E83B           ; _main
FF:E332  bra   *               ; _exit
```

- `ldy 2,x+ / ldaa 5,x+ / beq / bpl / leax 2,x / bita #$60` 로 이어지는 descriptor(`__idesc__`) 순회, `std 2,x+ ~ cpx #__memory` 로 BSS를 지우는 루프, `jsr _main` 다음 `_exit: bra _exit` 까지 Cosmic `crtsx.s` 구조와 같다.
- CodeWarrior `start12.c` 는 `_startupData` 구조체(`nofZeroOuts`, `pZeroOut`, `toCopyDownBeg`)로 ZeroOut/CopyDown을 하므로 형태가 다르다.
- RPAGE/PPAGE/GPAGE 초기화 3줄은 원본 `crtsx.s` 를 프로젝트에서 고친 부분으로 보인다. 매칭할 때 시작 파일도 이 내용대로 다시 써야 한다.

## 근거 2: 호출 규약

`F6:BE47` (호출 132회) 호출부 예:

```
E0:814A  ldab #11 / pshb        ; 1바이트 인자 push
E0:814D  ldd  $11F6 / addd #38 / pshd   ; 포인터 인자 push
E0:8154  ldd  4,s               ; D 레지스터 인자
E0:8156  call $BE47, $F6
E0:815A  leas 3,s               ; 호출자가 정리
E0:815C  tbeq b, ...            ; 반환값 B
```

피호출부는 `pshd / leas -21,s` 로 시작하고, `26,s` 에서 포인터를, `28,s` 에서 바이트를 읽는다(지역 21 + pshd 2 + CALL 복귀주소·페이지 3).

- Cosmic: 첫 번째 인자는 D, 나머지는 오른쪽부터 push → `f(D, ptr, u8)`
- CodeWarrior: 마지막 인자는 D, 나머지는 왼쪽부터 push → `f(u8, ptr, D)`

바이트 열만 보면 두 해석 모두 가능하므로 이것만으로는 판별할 수 없다. 다만 Cosmic 규약으로 일관되게 해석된다.

## 근거 3: 런타임 라이브러리 위치

고정 페이지 FD(0x4000–0x7FFF)에 런타임 함수가 모여 있다.

| 주소 | JSR 횟수 | 내용 |
|---|---|---|
| FD:4ED4 | 306 | 스택 프레임 확보 후 공통 루틴 호출, 부호 비트 검사 (long/float 계열 추정) |
| FD:5015 | 105 | `emul` 3회로 32비트 곱셈 (long 값은 X:D 레지스터 쌍) |
| FD:4EC6 | 43 | 공통 루틴 래퍼 |
| FD:5037 | 30 | `cpd #0 / cpx #0` : X:D 의 32비트 값이 0인지 검사 |
| FD:4FB5… | 11, 9 | `pshd / ldd #핸들러 / jmp $4FF0` 트램펄린 (메모리 대상 long 연산) |

이름(`c_lmul`, `c_lzmp` 등)은 Cosmic 라이브러리 오브젝트와 바이트를 대조한 뒤에 붙인다.

## 미확정 사항

- **정확한 버전.** 바이너리에 버전 문자열이 없다. Cosmic 라이브러리(`libis.h12` 계열)와 `crtsx.s` 를 버전별로 구해서 FD 페이지 런타임과 바이트를 대조해야 한다. 최신 버전은 CXS12X V4.9.3이다.
- **메모리 모델과 옵션.** 대부분 `CALL`/`RTC` 를 쓰는 banked 함수이고, `main` 은 고정 페이지에서 `jsr` 로 호출된다. 이 구성에 맞는 컴파일 옵션(`+modf` 같은 옵션)은 컴파일러를 확보한 뒤에 확인한다.

## 컴파일러 확보

- Cosmic CXS12X는 상용 제품이다. 무료 무제한 라이선스는 확인되지 않았다. 평가판을 쓰거나 Cosmic에 직접 문의해야 한다.
  - https://cosmic-software.com/s12x_compiler_des.php
  - https://cosmic-software.com/versions.php
- 원본과 같은 버전을 구하지 못하면 바이트 일치를 이루기 어렵다.
