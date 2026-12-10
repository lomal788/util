# agw (agent gateway)

코딩 에이전트(Claude Code, OpenCode, Codex CLI)를 OpenGateway, OpenRouter 같은 AI API 게이트웨이에 **임시로** 연결해서 실행하는 Windows용 런처입니다.

- 에이전트 자체의 설정 파일(`~/.claude`, `~/.codex`, 기존 `opencode.json`)은 수정하지 않습니다.
- 환경변수와 임시 파일은 그 실행에만 적용되므로, 평소처럼 `claude`, `opencode`, `codex`를 그대로 쓸 수 있습니다.
- 에이전트, 제공자, 모델, 작업공간을 메뉴에서 번호로 고릅니다.

## 구성

| 파일 | 역할 |
|---|---|
| `agw.cmd` | 메인 런처 (메뉴, 환경변수 설정, 에이전트 실행) |
| `agw-models.ps1` | 제공자의 `/models` API에서 모델 목록을 가져와 고르게 하는 도우미 |
| `agw.cfg` | 처음 실행하면 자동 생성되는 설정 저장 파일 (모델, 작업공간 등) |

`agw.cmd`와 `agw-models.ps1`은 **같은 폴더**에 있어야 합니다.

## 요구 사항

- Windows 10/11 (cmd, PowerShell 5.1 이상. 추가 설치 없음)
- 사용할 에이전트가 PATH에 설치되어 있을 것: `claude`, `opencode`, `codex` 중 쓰는 것
- 사용할 제공자의 API 키
- 인터넷 연결 (모델 목록을 실시간으로 가져옴)

Mac, Linux에서는 동작하지 않습니다.

## 사용법

```powershell
E:\programming\python\util\agent_gateway\agw.cmd
```

에이전트에 넘길 인자를 뒤에 붙일 수 있습니다.

```powershell
agw.cmd --print "Reply with OK"
```

첫 인자로 `/y`를 주면 메뉴 없이 저장된 설정으로 바로 실행합니다.

```powershell
agw.cmd /y
agw.cmd /y --print "Reply with OK"
```

폴더를 PATH에 추가하면 어느 위치에서든 `agw`만 입력해서 실행할 수 있습니다. 새 터미널부터 적용됩니다.

```powershell
[Environment]::SetEnvironmentVariable("Path", [Environment]::GetEnvironmentVariable("Path","User") + ";E:\programming\python\util\agent_gateway", "User")
```

## 처음 설정하기

1. `agw.cmd`를 실행합니다.
2. `[2] Change settings`를 고릅니다.
3. `[5] API key`에서 사용할 제공자의 키를 입력합니다. (제공자를 바꾸려면 먼저 `[2] Provider`)
4. `[3] Model`에서 `[1]`을 눌러 목록에서 모델을 고르거나, `[2]`로 모델 ID를 직접 입력합니다.
5. `B`로 돌아와 `[1] Run`을 누릅니다.

## 메뉴

### 메인 메뉴

```
[1] Run
[2] Change settings
[Q] Quit
```

현재 설정(에이전트, 제공자, 모델, 작업공간, 마스킹된 API 키)이 항상 위에 표시됩니다.

### Run

실행하기 전에 작업공간을 한 번 더 확인합니다.

- `[1]` 저장된 작업공간 그대로 실행
- `[2]` 다른 폴더로 실행 (이번 실행에만 적용, 저장되지 않음)

### Change settings

번호를 누르면 그 항목만 수정하고 바로 저장합니다. 엔터를 치면 취소됩니다.

| 번호 | 항목 | 설명 |
|---|---|---|
| 1 | Agent | Claude Code / OpenCode / Codex CLI |
| 2 | Provider | OpenGateway / OpenRouter / Custom |
| 3 | Model | 목록에서 선택(번호, 텍스트로 필터) 또는 ID 직접 입력 |
| 4 | Workspace | 에이전트를 실행할 폴더 (`-` 입력 시 현재 폴더, 없는 폴더는 만들지 물어봄) |
| 5 | API key | 현재 제공자의 키를 사용자 환경변수로 저장 |

모델은 **에이전트와 제공자 조합마다 따로** 저장되므로, 에이전트나 제공자를 바꾸면 그 조합의 모델이 자동으로 적용됩니다.

## 지원 조합

### 에이전트

| 에이전트 | 쓰는 API | 연결 방식 |
|---|---|---|
| Claude Code | Anthropic Messages | `ANTHROPIC_*` 환경변수 |
| OpenCode | OpenAI Chat Completions | 임시 설정 파일을 만들고 `OPENCODE_CONFIG`로 지정 |
| Codex CLI | OpenAI Responses | `-c` 옵션으로 제공자와 모델을 한 번만 지정 |

### 제공자

| 제공자 | Base URL | 키 환경변수 |
|---|---|---|
| OpenGateway | `https://apis.opengateway.ai` | `OPENGATEWAY_API_KEY` |
| OpenRouter | `https://openrouter.ai/api` | `OPENROUTER_API_KEY` |
| Custom | 직접 입력 (끝에 `/v1`을 붙이지 않음) | `CUSTOM_API_KEY` |

OpenCode와 Codex는 위 Base URL 뒤에 `/v1`을 붙인 주소를 사용합니다.

모델 목록은 에이전트가 쓰는 API를 지원하는 모델만 보여줍니다. (OpenGateway는 제공자가 지원 엔드포인트 목록을 공개하므로 필터링되고, OpenRouter와 Custom은 전체 목록이 나옵니다.)

## 보안

- **API 키는 파일에 저장하지 않습니다.** 사용자 환경변수(`setx`)에만 저장되고, 코드나 `agw.cfg`에는 들어가지 않습니다.
- OpenCode용 임시 설정 파일(`%TEMP%\agw-opencode.json`)에는 키 대신 `{env:AGW_KEY}`가 들어갑니다.
- Claude Code 실행 시 `ANTHROPIC_API_KEY`를 그 실행 안에서만 비워서, 기존에 설정해 둔 Anthropic 키가 외부 게이트웨이로 전송되지 않게 합니다.
- 이 폴더를 git에 올린다면 `.gitignore`에 `agw.cfg`를 추가하세요. 키는 없지만 컴퓨터마다 다른 경로가 들어 있습니다.

## 다른 컴퓨터에서 쓰기

1. `agw.cmd`와 `agw-models.ps1`을 같은 폴더에 복사합니다. (`agw.cfg`는 복사하지 않습니다)
2. 쓸 에이전트가 설치되어 있는지 확인합니다.
3. 처음 설정하기의 3번처럼 API 키를 그 컴퓨터에서 한 번 입력합니다.

## 문제 해결

| 증상 | 확인할 것 |
|---|---|
| `401 Invalid or missing API key` | 설정 메뉴에서 현재 제공자의 키가 맞는지 확인합니다. 키 표시가 `NOT SET`이거나 앞뒤 글자가 다르면 `[5] API key`로 다시 입력합니다. 키는 새 터미널에서만 환경변수로 읽히지만, 이 도구는 레지스트리에서 직접 읽으므로 같은 터미널에서도 동작합니다. |
| `"opencode" was not found in PATH` | 해당 에이전트를 설치하고 새 터미널에서 다시 실행합니다. |
| `No model chosen` | OpenRouter, Custom은 처음에 모델이 비어 있습니다. 설정에서 `[3] Model`을 선택합니다. |
| 모델 목록이 안 나옴 | 인터넷 연결과 PowerShell 실행 제한을 확인합니다. 모델 ID 직접 입력은 항상 쓸 수 있습니다. |
| `429 concurrency_limit_exceeded` | OpenGateway UltraFast 모델의 키당 동시 요청 한도를 넘었습니다. 병렬 작업을 줄이거나 잠시 기다립니다. |
| 화면 문구가 영어임 | 한글이 포함되면 cmd가 파일을 잘못 해석해 줄이 깨지므로, `agw.cmd`는 의도적으로 ASCII만 사용합니다. 수정할 때도 한글을 넣지 마세요. |

## 알려진 제한과 미검증 사항

- 실제 OpenCode와 Codex CLI를 서버에 연결한 실행은 검증하지 못했습니다. 가짜 실행 파일로 환경변수, 인자, 임시 설정 파일의 내용만 확인했습니다.
- Codex는 OpenGateway 문서가 권장하는 `model_context_window`를 지정하지 않습니다.
- Codex와 OpenRouter 조합은 OpenRouter의 Responses API 지원 범위를 확인하지 못했습니다.
- OpenRouter에서 Claude가 아닌 모델은 Claude Code의 도구 호출이 제대로 변환되지 않아 실패할 수 있다는 보고가 있습니다. Claude 계열 모델이 가장 안전합니다.
- Claude Code를 Claude가 아닌 모델에 게이트웨이로 연결하는 것은 Anthropic이 공식 지원하지 않는다고 OpenGateway 문서에 명시되어 있습니다.
- Custom 제공자는 실제 서버로 확인하지 못했습니다.

## 참고 문서

- [OpenGateway - Claude Code](https://opengateway.ai/docs/coding-agents/claude-code)
- [OpenGateway - OpenCode](https://opengateway.ai/docs/coding-agents/opencode)
- [OpenGateway - Codex CLI](https://opengateway.ai/docs/coding-agents/codex)
- [OpenRouter - Claude Code integration](https://openrouter.ai/docs/guides/coding-agents/claude-code-integration)
- [OpenCode - Config](https://opencode.ai/en/docs/config)
