# SPAS 96880-A7000 · Windows용 C11 복원 프로젝트

[전체 문서](../docs/README.md) · [공개 헤더](spas_model.h) · [통합 시험](check_model.c) · [검증 기록](../docs/coverage_run.txt)

여기서 생성하는 파일은 Windows x64용 라이브러리와 오프라인 시험 실행 파일이다. MCU용 시작점과 하드웨어 입출력은 구현하지 않았다.

## 빌드

이 폴더에서 PowerShell 7을 실행한다. Python x64 3.10 이상과 Visual Studio 2022 C++ Build Tools의 x64 도구가 필요하다. 별도 파이썬 패키지는 없다.

```powershell
python -B check_inputs.py
pwsh -NoProfile -File .\build.ps1
pwsh -NoProfile -File .\build.ps1 -Full
```

첫 명령은 원본 ZIP의 해시와 두 번의 판독 결과를 작업용 파일과 비교한다. 두 번째는 같은 검사를 한 다음 라이브러리와 통합 시험을 빌드하고 실행한다. 세 번째는 앞의 검사를 포함하고 정적 분석, 센서 위치, 7개 C 비교 시험 및 재조립 대조를 추가한다. 전체 검사만 하려면 마지막 한 줄로 충분하다.

- 출력은 `build/spas_model.lib`와 `build/check_model.exe`다. C11, /fp:strict, /W4, /WX를 사용한다.
- [spas_model.h](spas_model.h)에서 모듈 헤더를 모아 제공한다. Gear의 wheel_receive는 휠 펄스를, StockStudy3의 search_wheel_receive는 차속을 처리한다. 동일 이름 충돌을 없애기 위해 후자의 이름과 해당 시험을 함께 바꿨다.
- C에 담긴 D-Flash 원본 배열이 라이브러리에 포함된다. 빌드 파일에도 원본과 같은 보관 기준을 적용한다.
- 개별 검증은 각 모듈의 verify.ps1에서 수행한다. 전체 시험은 임시 사본을 만들고 기존 작업 파일과 분리해서 실행한다. 집계 결과는 [Coverage](Coverage)에 남는다.
- [SPAS_390_math.c](SPAS_390_math.c)는 별도 main을 가진 초기 산술 검토 예제다. 라이브러리 대상은 build.ps1에 명시된 소스만 사용한다.
- 각 모듈의 원래 분석 기록은 [docs](../docs)에 모았다. 기록에서 Analysis는 현재 code에 해당한다. 해당 모듈과 이름이 같은 code 하위 폴더에서 재현한다.
