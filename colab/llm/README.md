# cllm (Colab LLM 런처)

`cllm.cmd`를 실행하면 Google Colab 런타임(G4, L4, v6e-1 TPU 등)을 할당받고, vLLM으로 오픈 모델을 띄우고, 코딩 에이전트(OpenCode, Codex CLI, Claude Code)를 그 모델에 연결해 실행합니다. 에이전트를 끝내면 런타임을 반납해서 CU 소모를 멈춥니다.

```
cllm.cmd
  1. colab usage                CU 잔액 표시 (첫 실행이면 Google 로그인)
  2. colab new -s cllm --gpu G4 런타임 할당 (여기서부터 CU 차감)
  3. colab exec remote/serve.py vLLM 설치, 모델 다운로드, 서버와 cloudflared 터널 시작
  4. 에이전트 실행               OpenCode / Codex / Claude Code
  5. colab stop -s cllm         에이전트 종료 후 런타임 반납
```

## 구성

| 파일 | 역할 |
|---|---|
| `cllm.cmd` | 실행 파일. `cllm.ps1`을 부름 |
| `cllm.ps1` | 메뉴, 런타임 할당, 에이전트 실행, 종료 |
| `colab_info.py` | Colab CLI로 CU 잔액, 요청 가능한 가속기, 실행 중인 런타임을 조회 |
| `accel_history.json` | 가속기별 마지막 할당 시도 결과 (자동 생성, git 제외) |
| `remote/serve.py` | Colab 커널 안에서 실행되는 부트스트랩 (vLLM, 터널, 유휴 감시) |
| `models.json` | 모델 프리셋. 모델 추가·수정은 여기서 |
| `cllm.json` | 설정 저장 (자동 생성, git 제외) |
| `state.json` | 실행 중인 서버의 주소와 키 (자동 생성, git 제외) |
| `.venv/` | Colab CLI(`google-colab-cli`) 설치 위치 (자동 생성, git 제외) |

## 처음 한 번

1. Python 3.10 이상이 PATH에 있어야 합니다. Colab CLI는 첫 실행 때 `.venv`에 자동 설치됩니다.
2. 브라우저에서 https://colab.research.google.com 에 한 번 접속해 약관 동의가 되어 있는지 확인합니다.
3. `cllm.cmd` → `[1] 시작`. 처음에는 Google 로그인 URL이 나오고, 로그인 후 받은 코드를 붙여넣습니다.
4. 쓸 에이전트(`opencode`, `codex`, `claude`)가 PATH에 설치되어 있어야 합니다.

## 사용법

```powershell
E:\programming\python\util\colab\llm\cllm.cmd        # 메뉴
E:\programming\python\util\colab\llm\cllm.cmd /y     # 저장된 설정으로 바로 시작 (원클릭)
cllm.cmd /y --some-agent-arg                          # /y 뒤 인자는 에이전트에 전달
```

바탕화면 바로가기의 대상을 `cllm.cmd /y`로 만들면 더블클릭 한 번으로 시작합니다.

### 메뉴

```
[1] 시작 (런타임 할당 + 서버 + 에이전트)
[2] 설정      모델 프리셋 / 에이전트 / 작업 폴더 / 유휴 자동 반납(분) / 할당 재시도 / 대체 사용
[3] 가속기 / CU / 런타임 정보
[4] 런타임 종료
```

에이전트를 `서버만`으로 고르면 Base URL과 API 키만 보여 주고 기다립니다. 다른 프로그램(Open WebUI, agw의 Custom 제공자 등)에서 그 주소를 쓰면 됩니다.

## 가속기 정보 (메뉴 [3])

```
  CU 잔액 399.89  |  지금 소모 0.00 CU/시간  |  활성 런타임 0개

  G4    사용 가능  |  시간당 6.7~8.9 CU(추정)  |  잔액으로 약 51시간  |  최근 시도: 재고 없음 (503) (12-14 11:36)  |  프리셋: gpt-oss-120b, ...
  H100  요금제 불가  |  시간당 ? CU(추정)
  L4    사용 가능  |  시간당 1.5~3.0 CU(추정)  |  잔액으로 약 182시간  |  프리셋: gpt-oss-20b
```

- **사용 가능 / 요금제 불가:** Colab이 계정별로 알려 주는 값입니다(`/tun/m/ccu-info`의 `eligibleGpus`, `eligibleTpus`). `colab usage`는 이 목록을 보여 주지 않아 `colab_info.py`가 같은 API를 직접 읽습니다.
- **실시간 재고는 Colab이 공개하지 않습니다.** "사용 가능"이어도 지금 남아 있는지는 할당을 시도해야 압니다. 그래서 런처가 할당을 시도할 때마다 결과를 `accel_history.json`에 남기고 "최근 시도"로 보여 줍니다.
- 시간당 CU는 공개 값이 없어 추정치입니다. 할당에 성공하면 그때 실제 소모율을 보여 줍니다.
- 시작할 때 요금제로 쓸 수 없는 가속기(예: H100)는 할당 요청 없이 건너뛰고 대체 프리셋으로 넘어갑니다.

## 진행 상황 표시

시작하면 단계마다 시각과 경과 시간이 붙은 줄이 나옵니다.

```
[11:40:45 +00:00] ▶ 2/5 런타임 준비
    시도 순서: gpt-oss-120b [G4]  →  gpt-oss-20b [L4]
    G4 할당 요청 중 (시도 1/3) ...
    ! 이 가속기의 재고가 지금 없습니다 (503). 잠시 뒤에는 될 수 있습니다.
    다음 시도까지  60초 (대기 중 CU 차감 없음, Ctrl+C = 취소)
    ! 대체 프리셋으로 전환합니다: gpt-oss-20b [L4]
    ✔ 할당 완료: L4 - 지금부터 시간당 2.10 CU 차감
[11:43:02 +02:17] ▶ 3/5 서버 준비: openai/gpt-oss-20b
    │ [cllm +00:05] GPU: NVIDIA L4, 23034 MiB
    │ [cllm +03:40] waiting for vLLM: downloading / loading weights | model files downloaded 9.8 GB
```

- 단계: 1 로그인·CU 확인 → 2 런타임 할당 → 3 서버 준비 → 4 터널 확인 → 5 에이전트 실행
- `│`로 시작하는 줄은 Colab 안에서 보낸 진행 상황입니다. 30초마다 vLLM의 현재 단계와 모델 다운로드 용량이 나옵니다.
- 할당이 실패하면 Colab CLI 로그(`%USERPROFILE%\.config\colab-cli\colab.log`)에서 HTTP 상태를 읽어 이유를 알려 줍니다. 503(재고 없음), 412(런타임 너무 많음), 403(권한·약관), 402(CU 부족), 401(로그인 만료) 등입니다.

## 할당 재시도와 대체 프리셋

- 할당이 거절되면 가속기당 `retries`번(기본 3)까지, 시도 사이에 `retry_wait`초(기본 60) 기다렸다가 다시 요청합니다. Colab CLI도 시도마다 20초, 40초 뒤 두 번 더 요청합니다. 대기 중에는 CU가 차감되지 않습니다.
- 재시도는 재고 부족이나 일시 오류(503, 502, 504, 429)일 때만 합니다. 권한, CU 부족, 로그인 문제는 바로 멈춥니다.
- 끝내 실패하면 `models.json`의 `fallback` 프리셋으로 넘어갑니다. 대체 프리셋에도 `fallback`이 있으면 이어서 시도합니다. 기본값은 G4 프리셋이 실패하면 `gpt-oss-20b [L4]`로 넘어가는 것입니다.
- 설정 `[5]`에서 횟수와 간격을, `[6]`에서 대체 사용 여부를 바꿉니다.

## CU 낭비를 막는 장치

- 에이전트를 끝내면 런타임 종료를 묻습니다 (기본값 Y).
- 서버 준비 중 실패하거나 Ctrl+C로 중단하면, 이번에 할당한 런타임을 자동으로 반납합니다.
- 창을 그냥 닫은 경우를 대비해, Colab 안의 유휴 감시가 요청이 N분(기본 20분) 동안 없으면 서버를 끄고 `runtime.unassign()`으로 런타임을 반납합니다.
- 런타임이 남아 있는지 의심되면 `[3]`으로 세션 목록을 보고 `[4]`로 끕니다.

## 모델 프리셋 (`models.json`)

| 항목 | 의미 |
|---|---|
| `id` | 메뉴와 에이전트에 보이는 모델 이름 (vLLM `--served-model-name`) |
| `accel` | `G4`, `L4`, `A100`, `H100`, `T4` 또는 TPU `V5E1`, `V6E1` |
| `model` | Hugging Face 모델 ID |
| `maxlen` | 최대 컨텍스트 (`--max-model-len`). 에이전트는 64k 이상 권장 |
| `parser` | 도구 호출 파서 (`--tool-call-parser`). gpt-oss는 `openai`, Qwen3-Coder는 `qwen3_coder`, Qwen3는 `hermes` |
| `extra` | vLLM에 추가로 넘길 인자 (예: `--gpu-memory-utilization 0.92`) |
| `pip` | vLLM 설치 인자. 비우면 최신 정식 버전(`vllm`, TPU는 `vllm-tpu`). 예: nightly가 필요한 모델 |
| `env` | vLLM 실행 시 넣을 환경변수 (`KEY=VALUE` 여러 개를 공백으로 구분) |
| `fallback` | 이 프리셋의 가속기를 할당받지 못했을 때 넘어갈 프리셋 `id` (비우면 대체 없음) |

`extra`, `pip`, `env`는 따옴표나 JSON이 들어가도 되도록 base64로 Colab에 전달됩니다.

### 기본 프리셋

| id | 가속기 | 모델 | 비고 |
|---|---|---|---|
| `gpt-oss-120b` | G4 | openai/gpt-oss-120b | 기본값. 도구 호출이 안정적 |
| `qwen4-35b-a3b` | G4 | Qwen/Qwen4-35B-A3B-FP8 | 2026-12 출시. FP8 60GB, 활성 3B, MTP 추측 디코딩. **vLLM nightly(0.36 이상) 필요**. 이미지 입력도 지원 |
| `qwen3-coder-30b` | G4 | Qwen/Qwen3-Coder-30B-A3B-Instruct | 코딩용 MoE |
| `gpt-oss-20b` | L4 | openai/gpt-oss-20b | G4 프리셋의 기본 대체 |
| `qwen3-8b-tpu` | v6e-1 | Qwen/Qwen3-8B | 실험적 |

`qwen4-35b-a3b`의 실행 옵션은 vLLM 공식 레시피(recipes.vllm.ai/Qwen/Qwen4-35B-A3B)를 따랐습니다. 다만 B300용인 `--kv-cache-dtype nvfp4`는 G4(RTX PRO 6000)에서 동작하는지 확인하지 못해 뺐고, 컨텍스트는 `auto` 대신 131072로 고정했습니다.

## 보안

- API 키는 시작할 때마다 무작위로 만들어 `state.json`에만 저장합니다. 터널 주소는 공개 URL이므로 키 없이는 접근할 수 없게 vLLM `--api-key`를 항상 켭니다.
- Claude Code 실행 시 `ANTHROPIC_API_KEY`를 비워서 기존 Anthropic 키가 Colab 서버로 전송되지 않게 합니다.

## Claude Code에 넣는 환경변수

Claude가 아닌 모델에 맞추려고 Claude Code 실행 때만 다음 값을 넣습니다 (출처: code.claude.com/docs/en/env-vars, model-config).

| 변수 | 값 | 이유 |
|---|---|---|
| `CLAUDE_CODE_MAX_CONTEXT_TOKENS` | 프리셋 `maxlen` | 모르는 모델은 1M으로 가정하므로 실제 크기를 알려 자동 압축이 제때 일어나게 함 |
| `CLAUDE_AUTOCOMPACT_PCT_OVERRIDE` | `85` | 한도의 85%에서 미리 압축 |
| `CLAUDE_CODE_EFFORT_LEVEL` | `unset` | effort 파라미터를 보내지 않음 |
| `CLAUDE_CODE_DISABLE_THINKING` | `1` | thinking 파라미터를 보내지 않음 (gpt-oss처럼 스스로 추론하는 모델은 그대로 추론함) |
| `CLAUDE_CODE_MAX_OUTPUT_TOKENS` | `maxlen/4` (최대 32000) | 출력이 컨텍스트를 다 먹지 않게 |
| `DISABLE_PROMPT_CACHING` | `1` | vLLM에 없는 Anthropic 프롬프트 캐싱 끄기 |
| `CLAUDE_CODE_DISABLE_EXPERIMENTAL_BETAS` | `1` | 게이트웨이가 모르는 베타 헤더·필드 제거 |
| `CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC` | `1` | 자동 업데이트, 텔레메트리 등 외부 통신 끄기 |

참고: Claude Code의 시스템 프롬프트 때문에 다른 모델도 자신을 Claude라고 소개할 수 있습니다. 실제로 답하는 모델은 서버의 `/metrics`나 `/v1/models`로 확인할 수 있습니다.

## 알려진 제한과 미검증 사항

- **실제 Colab 런타임에서는 아직 실행해 보지 않았습니다.** 확인한 것은 Windows에서 Colab CLI 설치와 도움말, PowerShell 문법, 설정 읽기, Codex 인자 전달까지입니다.
- Colab CLI README에는 Windows를 지원하지 않는다고 적혀 있습니다. 설치와 명령 실행은 Windows에서 되지만, 문제가 생기면 WSL에서 실행해야 할 수 있습니다.
- 런타임은 매번 빈 상태로 시작하므로 vLLM 설치와 모델 다운로드에 5~15분이 걸리고, 그동안에도 CU가 차감됩니다.
- 유휴 감시의 `runtime.unassign()`은 커널의 백그라운드 스레드에서 호출합니다. 이 방식이 항상 동작하는지는 확인하지 못했습니다. 실패하면 서버만 꺼지고 런타임은 Colab이 유휴로 회수할 때까지 남습니다.
- v6e-1 TPU 프리셋은 `vllm-tpu`를 쓰며 실험적입니다. 지원 모델이 제한적입니다.
- Claude Code는 vLLM의 Anthropic Messages(`/v1/messages`) 지원에 의존합니다. 오픈 모델에서는 도구 호출이 불안정할 수 있습니다.
- Colab 약관이 CLI 사용에도 적용됩니다. 터널로 서버를 외부에 노출하는 사용은 약관상 회색지대일 수 있습니다.
