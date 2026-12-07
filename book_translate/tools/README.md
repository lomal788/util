# epubtr — 범용 EPUB 번역 도구

파이썬 3 표준 라이브러리만 사용해요(추가 설치 없음). 어떤 EPUB이든 원본의 파일 구조, 스타일, 이미지, 링크, id는 그대로 두고 **문단 같은 말단 블록의 안쪽 텍스트만** 번역문으로 바꿔 끼웁니다.

## 폴더 구성

```
tools/
  epubtr.py               도구 본체
  css/ko.css              한국어 조판 기본값 (빌드할 때 모든 CSS 끝에 자동으로 덧붙임)
  css/bilingual.css       대역판 스타일 (--bilingual 일 때만)
  TRANSLATION_GUIDE_ko.md 영→한 번역 지침 (번역할 때 매번 참고)
<프로젝트>/
  project.json            파일 목록, 대상 언어
  source/                 원본 EPUB을 푼 것 (수정하지 않음)
  segments/*.json         세그먼트 위치와 태그 정보 (도구 내부용)
  src/*.txt               원문, 읽기용
  tr/*.txt                번역문, 여기에 작성
  glossary.tsv            용어집 (영어<TAB>한국어[|대안]<TAB>메모)
  notes.md                책 개요, 문체 결정 사항, 인물 목록
  extra.css               (선택) 이 책에만 덧붙일 CSS
  out/                    결과 EPUB
```

## 작업 순서

```powershell
python -I tools/epubtr.py init 책.epub 프로젝트폴더     # 1. 추출
python -I tools/epubtr.py status 프로젝트폴더           # 2. 진행률
python -I tools/epubtr.py check 프로젝트폴더            # 3. 검증
python -I tools/epubtr.py build 프로젝트폴더 프로젝트폴더/out/책_ko.epub              # 4. 한국어판
python -I tools/epubtr.py build 프로젝트폴더 프로젝트폴더/out/책_대역.epub --bilingual  #    대역판
python -I tools/epubtr.py show 프로젝트폴더 002_ --start 1 --end 10                  # 원문과 번역 나란히 보기
python -I tools/epubtr.py grep 프로젝트폴더 "pseudo-environment" --brief             # 원문에서 용어 검색 (번역문은 --tr)
```

여러 사람이나 에이전트가 장을 나눠 번역했다면, 마지막에 `grep`으로 핵심 용어가 장마다 같은 한국어로 옮겨졌는지 확인하세요.

- `init --force`로 다시 추출해도 `tr/`, `glossary.tsv`, `notes.md`는 그대로 남아요. 다만 원본 EPUB이 바뀌어 세그먼트 번호가 달라지면 번역 파일과 번호가 어긋날 수 있어요.
- 아직 번역하지 않은 세그먼트는 원문 그대로 빌드돼요. 그래서 일부만 번역한 상태로도 샘플 EPUB을 만들 수 있어요.
- `check`에서 오류가 난 세그먼트는 빌드할 때 원문으로 남기고 경고를 출력해요.

## 번역 파일 형식 (`src/`와 `tr/`가 같음)

```
# file: OEBPS/Text/chapter0002.html

@@ 3
번역문 한 문단. 줄바꿈 없이 한 줄로 쓰는 것을 권장.

@@ 4
<g1>굵은 제목</g1> <g2> : 설명 부분</g2>
```

- `@@ 번호`는 `src/`의 번호와 같아야 해요. 번호 순서는 상관없고, 빠진 번호는 미번역으로 처리돼요.
- `<g1>…</g1>`, `<x2/>`는 원문의 인라인 태그(굵게, 기울임, 링크, 줄바꿈 등)를 나타내는 **자리표시**예요. 번역문에도 같은 종류와 개수를 반드시 넣어야 해요. 순서는 한국어 어순에 맞게 바꿔도 돼요.
- `&`, `<` 같은 문자는 그냥 쓰면 돼요. 이스케이프는 빌드가 처리해요.

## 용어집 (`glossary.tsv`)

```
# 영어	한국어(대안은 |로 구분)	메모
crowd	군중
pseudo-environment	의사 환경|유사 환경	리프먼의 개념
```

`check`는 원문에 영어 용어가 나왔는데 번역문에 지정한 한국어가 없으면 경고해요. 대소문자는 구분하지 않고 단어 단위로 찾아요.

## 알려진 한계

- 이미지 안의 글자와 `alt` 속성은 번역하지 않아요.
- 블록 태그가 다른 블록을 품으면서 동시에 맨 텍스트도 직접 가지는 드문 구조에서는 그 맨 텍스트가 빠질 수 있어요. 이런 경우 `init`이 `[주의] 세그먼트 밖 텍스트`로 알려줘요.
- EPUB 3의 `nav.xhtml` 목차는 일반 HTML처럼 처리하고, EPUB 2의 `toc.ncx`와 OPF의 제목·설명은 따로 처리해요.
