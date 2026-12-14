# cllm - Colab에서 LLM 서버를 띄우고 코딩 에이전트를 연결하는 원클릭 런처
# cllm.cmd 가 이 파일을 실행합니다. (PowerShell 5.1, UTF-8 BOM 으로 저장할 것)
param([Parameter(ValueFromRemainingArguments = $true)][string[]]$Rest)

$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$env:PYTHONIOENCODING = 'utf-8'
# PowerShell 5.1 은 기본 TLS 가 낮아서 trycloudflare.com 접속이 실패할 수 있음
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Root      = $PSScriptRoot
$CfgPath   = Join-Path $Root 'cllm.json'
$StatePath = Join-Path $Root 'state.json'
$ModelPath = Join-Path $Root 'models.json'
$ServePy   = Join-Path $Root 'remote\serve.py'
$VenvColab = Join-Path $Root '.venv\Scripts\colab.exe'
$Session   = 'cllm'
$ColabLog  = Join-Path $env:USERPROFILE '.config\colab-cli\colab.log'
$VenvPy    = Join-Path $Root '.venv\Scripts\python.exe'
$InfoPy    = Join-Path $Root 'colab_info.py'
$HistPath  = Join-Path $Root 'accel_history.json'
# 시간당 CU 는 Colab 이 가속기별로 공개하지 않아 추정치 (할당 후에는 실제 값을 colab usage 로 보여 줌)
$RateGuess = [ordered]@{ G4 = '6.7~8.9'; A100 = '5.3~13'; H100 = '?'; L4 = '1.5~3.0'; T4 = '1.1~1.8'; V6E1 = '~4.1'; V5E1 = '~2.9' }
$RateMid   = @{ G4 = 7.8; A100 = 9.0; L4 = 2.2; T4 = 1.5; V6E1 = 4.1; V5E1 = 2.9 }
$Agents    = [ordered]@{ opencode = 'OpenCode'; codex = 'Codex CLI'; claude = 'Claude Code'; none = '서버만 (에이전트 없음)' }

# ---------- 설정 / 상태 ----------
function Read-Json($path) {
    if (Test-Path $path) { return Get-Content $path -Raw -Encoding UTF8 | ConvertFrom-Json }
    return $null
}
function Write-Json($path, $obj) {
    $json = $obj | ConvertTo-Json -Depth 10
    [IO.File]::WriteAllText($path, $json, (New-Object Text.UTF8Encoding $false))
}
$CfgDefaults = [ordered]@{
    preset = 'gpt-oss-120b'; agent = 'opencode'; workdir = ''; idle = 20
    retries = 3          # 가속기 하나당 할당 시도 횟수 (CLI 자체도 시도마다 2번 더 재요청함)
    retry_wait = 60      # 시도 사이 대기(초). 대기 중에는 CU 가 들지 않음
    use_fallback = $true # 끝내 실패하면 models.json 의 fallback 프리셋으로 넘어감
}
function Get-Cfg {
    $c = Read-Json $CfgPath
    if (-not $c) { $c = New-Object psobject }
    $changed = $false
    foreach ($k in $CfgDefaults.Keys) {
        if (-not ($c.PSObject.Properties.Name -contains $k)) {
            $c | Add-Member -NotePropertyName $k -NotePropertyValue $CfgDefaults[$k]
            $changed = $true
        }
    }
    if ($changed) { Write-Json $CfgPath $c }
    return $c
}
function Get-Presets {
    # PowerShell 5.1 의 ConvertFrom-Json 은 배열을 객체 하나로 넘기므로 한 번 풀어준다
    $list = Read-Json $ModelPath
    return @($list | ForEach-Object { $_ })
}
function Get-Preset($cfg) { return Get-Presets | Where-Object { $_.id -eq $cfg.preset } | Select-Object -First 1 }

# ---------- Colab CLI ----------
function Get-ColabExe {
    if (Test-Path $VenvColab) { return $VenvColab }
    $g = Get-Command colab -ErrorAction SilentlyContinue
    if ($g) { return $g.Source }
    Write-Host ''
    Write-Host 'Colab CLI(google-colab-cli)가 없습니다. 이 폴더의 .venv 에 설치합니다.'
    $py = Get-Command python -ErrorAction SilentlyContinue
    if (-not $py) { Write-Host 'python 이 PATH 에 없습니다. Python 3.10 이상을 설치하세요.'; return $null }
    & python -m venv (Join-Path $Root '.venv')
    & (Join-Path $Root '.venv\Scripts\python.exe') -m pip install -q google-colab-cli
    if (Test-Path $VenvColab) { return $VenvColab }
    Write-Host '설치에 실패했습니다.'
    return $null
}

function Test-SessionListed($colab) {
    $out = & $colab sessions 2>&1 | Out-String
    return ($out -match "(?m)\b$Session\b")
}

function Stop-Runtime($colab) {
    Write-Host "[cllm] Colab 런타임 종료 중 ($Session)..."
    # Out-Host: 출력이 함수 반환값에 섞이지 않게 화면으로만 보낸다
    & $colab stop -s $Session | Out-Host
    if (Test-Path $StatePath) { Remove-Item $StatePath -Force }
}

function Test-Endpoint($url, $key, [int]$tries = 1) {
    for ($i = 0; $i -lt $tries; $i++) {
        try {
            $r = Invoke-WebRequest -Uri "$url/v1/models" -Headers @{ Authorization = "Bearer $key" } -UseBasicParsing -TimeoutSec 10
            if ($r.StatusCode -eq 200) { return $true }
        } catch { }
        if ($i -lt $tries - 1) { Start-Sleep -Seconds 3 }
    }
    return $false
}

# 따옴표나 JSON 이 든 값은 PowerShell 5.1 이 네이티브 인자로 넘길 때 망가뜨리므로 base64 로 보낸다
function ConvertTo-B64($text) {
    if (-not $text) { return '' }
    return [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes([string]$text))
}

function New-ApiKey {
    $b = New-Object byte[] 24
    [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b)
    return 'cllm-' + (($b | ForEach-Object { $_.ToString('x2') }) -join '')
}

# ---------- 진행 표시 ----------
$script:T0 = Get-Date
function Get-Elapsed {
    $s = [int]((Get-Date) - $script:T0).TotalSeconds
    return '{0:00}:{1:00}' -f [int][Math]::Floor($s / 60), ($s % 60)
}
function Write-Step($n, $total, $msg) {
    Write-Host ''
    Write-Host ('[{0} +{1}] ▶ {2}/{3} {4}' -f (Get-Date).ToString('HH:mm:ss'), (Get-Elapsed), $n, $total, $msg) -ForegroundColor Cyan
}
function Write-Info($msg) { Write-Host "    $msg" }
function Write-Warn($msg) { Write-Host "    ! $msg" -ForegroundColor Yellow }
function Write-Bad($msg)  { Write-Host "    ✖ $msg" -ForegroundColor Red }
function Write-Good($msg) { Write-Host "    ✔ $msg" -ForegroundColor Green }

# ---------- 런타임 할당 ----------
function Get-LogSize {
    if (Test-Path $ColabLog) { return (Get-Item $ColabLog).Length }
    return 0
}

# colab new 가 실패했을 때, 그동안 colab.log 에 쌓인 할당 요청의 HTTP 상태를 찾아 이유로 바꾼다
function Get-AssignFailure($fromByte) {
    $text = ''
    if (Test-Path $ColabLog) {
        $fs = [IO.File]::Open($ColabLog, 'Open', 'Read', 'ReadWrite')
        try {
            if ($fromByte -le $fs.Length) { [void]$fs.Seek($fromByte, 'Begin') }
            $text = (New-Object IO.StreamReader($fs, [Text.Encoding]::UTF8)).ReadToEnd()
        } finally { $fs.Close() }
    }
    $codes = @([regex]::Matches($text, 'POST [^"\r\n]*/tun/m/assign[^"\r\n]*" (\d{3})') | ForEach-Object { $_.Groups[1].Value })
    $code = if ($codes.Count -gt 0) { $codes[-1] } else { '' }
    $why = switch ($code) {
        '503' { '이 가속기의 재고가 지금 없습니다 (503). 잠시 뒤에는 될 수 있습니다.' }
        '502' { 'Colab 서버 일시 오류 (502)' }
        '504' { 'Colab 서버 응답 시간 초과 (504)' }
        '429' { '요청이 너무 잦습니다 (429)' }
        '412' { '이미 할당된 런타임이 너무 많습니다 (412). 메뉴 [3]에서 세션 목록을 확인하세요.' }
        '403' { '권한 없음 (403). 요금제에서 쓸 수 없는 가속기이거나 Colab 약관 동의가 필요합니다.' }
        '402' { 'CU 부족 (402)' }
        '401' { '로그인 만료 (401). colab logout 후 다시 로그인하세요.' }
        default { if ($code) { "할당 요청 실패 (HTTP $code)" } else { '원인을 알 수 없습니다 (위 CLI 출력 참고)' } }
    }
    return [pscustomobject]@{ code = $code; why = $why; retry = ($code -in @('503', '502', '504', '429', '')) }
}

# 계정 정보: CU 잔액, 요금제로 요청 가능한 가속기 목록, 활성 런타임 (colab_info.py 가 Colab CLI 로 조회)
function Get-ColabInfo {
    if (-not (Test-Path $VenvPy)) { return $null }
    $out = & $VenvPy -I $InfoPy 2>$null | Out-String
    try { return ($out | ConvertFrom-Json) } catch { return $null }
}
function Get-Eligible($info) {
    if (-not $info -or -not $info.ccu) { return $null }
    return @(@($info.ccu.eligibleGpus) + @($info.ccu.eligibleTpus) | Where-Object { $_ })
}

# 가속기별 마지막 할당 시도 결과를 남겨 둔다 (Colab 은 실시간 재고를 알려 주지 않으므로)
function Save-AccelResult($accel, $result) {
    $h = Read-Json $HistPath
    if (-not $h) { $h = New-Object psobject }
    $val = [pscustomobject]@{ result = $result; at = (Get-Date).ToString('MM-dd HH:mm') }
    if ($h.PSObject.Properties.Name -contains $accel) { $h.$accel = $val } else { $h | Add-Member -NotePropertyName $accel -NotePropertyValue $val }
    Write-Json $HistPath $h
}

function Show-Accelerators {
    Write-Host ''
    Write-Host '=== 가속기 / CU / 런타임 ===' -ForegroundColor Cyan
    $info = Get-ColabInfo
    if (-not $info -or $info.error) {
        Write-Bad "조회 실패: $(if ($info) { $info.error } else { 'Colab CLI(.venv)가 없거나 로그인 전입니다. [1] 시작을 한 번 실행하세요.' })"
        return
    }
    $c = $info.ccu
    $bal = [double]$c.currentBalance
    Write-Host ('  CU 잔액 {0:N2}  |  지금 소모 {1:N2} CU/시간  |  활성 런타임 {2}개' -f $bal, [double]$c.consumptionRateHourly, $c.assignmentsCount)
    $elig = Get-Eligible $info
    $inel = @(@($c.ineligibleGpus) + @($c.ineligibleTpus) | Where-Object { $_ })
    $hist = Read-Json $HistPath
    $presets = Get-Presets
    Write-Host ''
    foreach ($a in $RateGuess.Keys) {
        if ($elig -contains $a) { $perm = '사용 가능'; $color = 'Green' }
        elseif ($inel -contains $a) { $perm = '요금제 불가'; $color = 'DarkGray' }
        else { $perm = '정보 없음'; $color = 'DarkGray' }
        Write-Host ('  {0,-5} ' -f $a) -NoNewline
        Write-Host $perm -ForegroundColor $color -NoNewline
        $line = "  |  시간당 $($RateGuess[$a]) CU(추정)"
        if ($RateMid.ContainsKey($a) -and $perm -eq '사용 가능') { $line += ('  |  잔액으로 약 {0:N0}시간' -f ($bal / $RateMid[$a])) }
        if ($hist -and ($hist.PSObject.Properties.Name -contains $a)) { $line += "  |  최근 시도: $($hist.$a.result) ($($hist.$a.at))" }
        $ps = @($presets | Where-Object { $_.accel.ToUpper() -eq $a } | ForEach-Object { $_.id })
        if ($ps.Count) { $line += "  |  프리셋: $($ps -join ', ')" }
        Write-Host $line
    }
    Write-Host ''
    if (@($info.assignments).Count) {
        Write-Host '  실행 중인 런타임:'
        foreach ($x in $info.assignments) { Write-Host "    - $($x.accelerator)  $($x.endpoint)" }
    } else {
        Write-Host '  실행 중인 런타임: 없음 (CU 차감 없음)'
    }
    Write-Host ''
    Write-Host '  ※ "사용 가능"은 요금제상 요청할 수 있다는 뜻입니다. Colab은 실시간 재고를 공개하지 않아서,' -ForegroundColor DarkGray
    Write-Host '    지금 남아 있는지는 실제로 할당을 시도해야 알 수 있습니다. "최근 시도"가 그 기록입니다.' -ForegroundColor DarkGray
}

# 가속기 하나를 retries 번까지 요청. 시도 사이에는 retry_wait 초 대기 (대기 중 CU 차감 없음)
function Request-Runtime($colab, $p, $cfg) {
    $accel = $p.accel.ToUpper()
    $flag = if ($accel.StartsWith('V')) { '--tpu' } else { '--gpu' }
    $n = [Math]::Max(1, [int]$cfg.retries)
    for ($i = 1; $i -le $n; $i++) {
        Write-Info "$accel 할당 요청 중 (시도 $i/$n). 거절되면 CLI가 20초, 40초 뒤 두 번 더 요청하므로 최대 1~2분 걸립니다."
        $pos = Get-LogSize
        & $colab new -s $Session $flag $accel 2>&1 | ForEach-Object { Write-Host "      $_" -ForegroundColor DarkGray }
        if ($LASTEXITCODE -eq 0) { Save-AccelResult $accel '성공'; return $true }
        $f = Get-AssignFailure $pos
        Write-Warn $f.why
        Save-AccelResult $accel $(if ($f.code -eq '503') { '재고 없음 (503)' } elseif ($f.code) { "실패 ($($f.code))" } else { '실패' })
        if (-not $f.retry) { return $false }
        if ($i -lt $n) {
            for ($s = [int]$cfg.retry_wait; $s -gt 0; $s--) {
                Write-Host -NoNewline ("`r    다음 시도까지 {0,3}초 (대기 중 CU 차감 없음, Ctrl+C = 취소) " -f $s)
                Start-Sleep -Seconds 1
            }
            Write-Host ''
        }
    }
    return $false
}

# 고른 프리셋 + fallback 으로 이어지는 대체 프리셋 목록
function Get-PresetChain($cfg) {
    $all = Get-Presets
    $chain = @()
    $seen = @{}
    $id = $cfg.preset
    while ($id -and -not $seen.ContainsKey($id)) {
        $seen[$id] = $true
        $p = $all | Where-Object { $_.id -eq $id } | Select-Object -First 1
        if (-not $p) { break }
        $chain += $p
        if (-not $cfg.use_fallback) { break }
        $id = $p.fallback
    }
    return , $chain
}

# ---------- 서버 시작 ----------
# 성공하면 state 객체를, 실패하면 $null 을 돌려준다. 실패 시 새로 할당한 런타임은 정리한다.
function Start-Server($colab, $cfg) {
    $chain = Get-PresetChain $cfg
    if ($chain.Count -eq 0) { Write-Bad "프리셋 '$($cfg.preset)' 을 models.json 에서 찾지 못했습니다."; return $null }

    Write-Step 2 5 '런타임 준비'
    $st = Read-Json $StatePath
    if ($st -and ($chain.id -contains $st.preset)) {
        Write-Info "이전에 띄운 서버 확인 중: $($st.url)"
        if (Test-Endpoint $st.url $st.key) { Write-Good "실행 중인 서버를 재사용합니다 ($($st.preset))"; return $st }
        Write-Info '응답이 없어 새로 준비합니다.'
    }

    $key = if ($st -and $st.key) { $st.key } else { New-ApiKey }
    $ok = $false
    $allocated = $false
    $p = $null
    try {
        if (Test-SessionListed $colab) {
            if ($st) { $p = $chain | Where-Object { $_.id -eq $st.preset } | Select-Object -First 1 }
            if (-not $p) { $p = $chain[0] }
            Write-Info "이미 할당된 런타임 '$Session' 이 있어 그대로 씁니다 (모델: $($p.id))."
        } else {
            if ($chain.Count -gt 1) { Write-Info ('시도 순서: ' + (($chain | ForEach-Object { "$($_.id) [$($_.accel)]" }) -join '  →  ')) }
            $elig = Get-Eligible (Get-ColabInfo)
            foreach ($c in $chain) {
                if ($c.id -ne $chain[0].id) { Write-Warn "대체 프리셋으로 전환합니다: $($c.id) [$($c.accel)]" }
                if ($elig -and -not ($elig -contains $c.accel.ToUpper())) {
                    Write-Warn "이 계정의 요금제로는 $($c.accel) 을(를) 요청할 수 없어 건너뜁니다."
                    continue
                }
                if (Request-Runtime $colab $c $cfg) { $p = $c; $allocated = $true; break }
            }
            if (-not $p) {
                Write-Bad '런타임을 할당받지 못했습니다. CU는 차감되지 않았습니다.'
                if (-not $cfg.use_fallback) { Write-Info '설정에서 대체 프리셋 사용을 켜면 다른 가속기로 넘어갈 수 있습니다.' }
                return $null
            }
            $u = & $colab usage 2>&1 | Out-String
            $m = [regex]::Match($u, 'Usage rate:\s*([\d.]+)')
            $rate = if ($m.Success) { " - 지금부터 시간당 $($m.Groups[1].Value) CU 차감" } else { '' }
            Write-Good "할당 완료: $($p.accel)$rate"
        }

        Write-Step 3 5 "서버 준비: $($p.model)"
        Write-Info '새 런타임이면 vLLM 설치와 모델 다운로드에 5~15분 걸립니다. 아래 │ 줄은 Colab 쪽 진행 상황입니다.'
        $envArgs = @(
            '--env', "CLLM_ACCEL=$($p.accel)",
            '--env', "CLLM_MODEL=$($p.model)",
            '--env', "CLLM_NAME=$($p.id)",
            '--env', "CLLM_KEY=$key",
            '--env', "CLLM_MAXLEN=$($p.maxlen)",
            '--env', "CLLM_PARSER=$($p.parser)",
            '--env', "CLLM_EXTRA_B64=$(ConvertTo-B64 $p.extra)",
            '--env', "CLLM_PIP_B64=$(ConvertTo-B64 $p.pip)",
            '--env', "CLLM_ENV_B64=$(ConvertTo-B64 $p.env)",
            '--env', "CLLM_IDLE_MIN=$($cfg.idle)"
        )
        $script:url = $null; $script:err = $null
        & $colab exec -s $Session -f $ServePy --timeout 0 @envArgs 2>&1 | ForEach-Object {
            $line = "$_"
            if ($line -match 'CLLM_URL=(https://\S+)') { $script:url = $Matches[1] }
            elseif ($line -match 'CLLM_ERROR=(.*)') { $script:err = $Matches[1] }
            elseif ($line -match '^\[cllm') { Write-Host "    │ $line" -ForegroundColor White }
            else { Write-Host "    │ $line" -ForegroundColor DarkGray }
        }
        if (-not $script:url) {
            Write-Bad "서버 시작 실패: $($script:err)"
            return $null
        }

        Write-Step 4 5 '터널 연결 확인'
        Write-Info $script:url
        if (-not (Test-Endpoint $script:url $key 30)) {
            Write-Bad '터널 주소로 접속되지 않습니다 (90초 동안 재시도).'
            return $null
        }
        Write-Good "외부에서 접속 확인됨 (총 소요 $(Get-Elapsed))"

        $st = [pscustomobject]@{
            preset = $p.id; name = $p.id; accel = $p.accel; maxlen = [int]$p.maxlen
            url = $script:url; key = $key; started = (Get-Date).ToString('yyyy-MM-dd HH:mm')
        }
        Write-Json $StatePath $st
        $ok = $true
        return $st
    } finally {
        # 실패했거나 Ctrl+C 로 중단되면, 이번에 할당한 런타임을 반납해서 CU 낭비를 막는다
        if (-not $ok -and $allocated) {
            Write-Warn '시작에 실패해서 할당받은 런타임을 반납합니다 (CU 낭비 방지).'
            Stop-Runtime $colab
        }
    }
}

# ---------- 에이전트 실행 ----------
function Invoke-Agent($cfg, $st, $agentArgs) {
    $agent = $cfg.agent
    $exe = @{ opencode = 'opencode'; codex = 'codex'; claude = 'claude' }[$agent]
    if (-not (Get-Command $exe -ErrorAction SilentlyContinue)) {
        Write-Host "[cllm] '$exe' 가 PATH 에 없습니다. 설치 후 다시 실행하세요."
        return
    }
    $dir = if ($cfg.workdir) { $cfg.workdir } else { (Get-Location).Path }
    $oai = "$($st.url)/v1"
    $outTok = [Math]::Min(32000, [int]($st.maxlen / 4))
    $env:CLLM_KEY = $st.key
    Push-Location $dir
    try {
        Write-Host "[cllm] $($Agents[$agent]) 실행: model=$($st.name) dir=$dir"
        switch ($agent) {
            'opencode' {
                $oc = [ordered]@{
                    '$schema' = 'https://opencode.ai/config.json'
                    model     = "cllm/$($st.name)"
                    provider  = @{ cllm = [ordered]@{
                        npm     = '@ai-sdk/openai-compatible'
                        name    = 'Colab vLLM'
                        options = @{ baseURL = $oai; apiKey = '{env:CLLM_KEY}' }
                        models  = @{ $st.name = @{ name = $st.name; tool_call = $true; limit = @{ context = $st.maxlen; output = $outTok } } }
                    } }
                }
                $ocPath = Join-Path $env:TEMP 'cllm-opencode.json'
                [IO.File]::WriteAllText($ocPath, ($oc | ConvertTo-Json -Depth 10), (New-Object Text.UTF8Encoding $false))
                $env:OPENCODE_CONFIG = $ocPath
                & opencode @agentArgs
            }
            'codex' {
                & codex -c 'model_provider=\"cllm\"' -c "model=\`"$($st.name)\`"" `
                    -c 'model_providers.cllm.name=\"ColabVLLM\"' -c "model_providers.cllm.base_url=\`"$oai\`"" `
                    -c 'model_providers.cllm.env_key=\"CLLM_KEY\"' -c 'model_providers.cllm.wire_api=\"responses\"' `
                    -c "model_context_window=$($st.maxlen)" @agentArgs
            }
            'claude' {
                # 기존 Anthropic 키가 Colab 서버로 전송되지 않도록 비운다
                $env:ANTHROPIC_API_KEY = ''
                $env:ANTHROPIC_BASE_URL = $st.url
                $env:ANTHROPIC_AUTH_TOKEN = $st.key
                $env:ANTHROPIC_MODEL = $st.name
                $env:ANTHROPIC_DEFAULT_OPUS_MODEL = $st.name
                $env:ANTHROPIC_DEFAULT_SONNET_MODEL = $st.name
                $env:ANTHROPIC_DEFAULT_HAIKU_MODEL = $st.name
                $env:CLAUDE_CODE_SUBAGENT_MODEL = $st.name
                $env:CLAUDE_CODE_MAX_OUTPUT_TOKENS = "$outTok"
                # Claude 가 아닌 모델용 (code.claude.com/docs/en/env-vars, model-config 참고)
                # 실제 컨텍스트 크기를 알려 줘야 1M 으로 착각하지 않고 제때 자동 압축함
                $env:CLAUDE_CODE_MAX_CONTEXT_TOKENS = "$($st.maxlen)"
                $env:CLAUDE_AUTOCOMPACT_PCT_OVERRIDE = '85'
                # effort/thinking 파라미터는 보내지 않음 (생각 여부는 모델 쪽 설정을 따름)
                $env:CLAUDE_CODE_EFFORT_LEVEL = 'unset'
                $env:CLAUDE_CODE_DISABLE_THINKING = '1'
                # vLLM 이 모르는 Anthropic 전용 기능과 불필요한 외부 통신 끄기
                $env:DISABLE_PROMPT_CACHING = '1'
                $env:CLAUDE_CODE_DISABLE_EXPERIMENTAL_BETAS = '1'
                $env:CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC = '1'
                & claude @agentArgs
            }
        }
    } finally {
        Pop-Location
    }
}

function Show-Endpoint($st) {
    Write-Host ''
    Write-Host '=== 서버 정보 (OpenAI 호환) ==='
    Write-Host "  Base URL : $($st.url)/v1"
    Write-Host "  API key  : $($st.key)"
    Write-Host "  Model    : $($st.name)"
    Write-Host "  (Anthropic Messages 는 Base URL 에서 /v1 을 뺀 주소)"
    Write-Host ''
}

function Start-All($agentArgs) {
    $cfg = Get-Cfg
    $colab = Get-ColabExe
    if (-not $colab) { return }
    $script:T0 = Get-Date
    Write-Step 1 5 'Colab 로그인 / CU 잔액 확인'
    # 화면에 그대로 출력되는 명령으로 먼저 호출: 첫 실행 시 Google 로그인 안내가 여기서 보인다
    & $colab usage
    if ($LASTEXITCODE -ne 0) { Write-Bad 'Colab 로그인 또는 CU 조회에 실패했습니다.'; return }
    $st = Start-Server $colab $cfg
    if (-not $st) { return }
    Show-Endpoint $st

    if ($cfg.agent -ne 'none') {
        Write-Step 5 5 "$($Agents[$cfg.agent]) 실행 (끝내면 런타임 종료 여부를 묻습니다)"
        Invoke-Agent $cfg $st $agentArgs
        $a = Read-Host '런타임을 종료할까요? [Y/n]'
        if ($a -notmatch '^[nN]') { Stop-Runtime $colab }
        else { Write-Host "[cllm] 켜둔 채 나갑니다. 요청이 $($cfg.idle)분 없으면 자동 반납됩니다." }
    } else {
        $a = Read-Host 'Enter = 런타임 종료 / K = 켜둔 채 나가기'
        if ($a -match '^[kK]') { Write-Host "[cllm] 켜둔 채 나갑니다. 요청이 $($cfg.idle)분 없으면 자동 반납됩니다." }
        else { Stop-Runtime $colab }
    }
}

# ---------- 메뉴 ----------
function Show-Header {
    $cfg = Get-Cfg
    $p = Get-Preset $cfg
    $st = Read-Json $StatePath
    Clear-Host
    Write-Host '=== cllm : Colab LLM 런처 ==='
    if ($p) { Write-Host "  모델     : $($p.id)  [$($p.accel)]  $($p.model)" } else { Write-Host "  모델     : $($cfg.preset) (models.json 에 없음)" }
    Write-Host "  에이전트 : $($Agents[$cfg.agent])"
    Write-Host "  작업폴더 : $(if ($cfg.workdir) { $cfg.workdir } else { '(실행한 위치)' })"
    Write-Host "  자동반납 : $(if ([int]$cfg.idle -gt 0) { "$($cfg.idle)분 유휴 시" } else { '끔' })"
    Write-Host "  할당재시도: 가속기당 $($cfg.retries)회, $($cfg.retry_wait)초 간격"
    $chain = Get-PresetChain $cfg
    $fb = if (-not $cfg.use_fallback) { '끔' } elseif ($chain.Count -gt 1) { (($chain | Select-Object -Skip 1 | ForEach-Object { "$($_.id) [$($_.accel)]" }) -join ' → ') } else { '켬 (이 프리셋은 대체 없음)' }
    Write-Host "  대체     : $fb"
    if ($st) { Write-Host "  런타임   : 실행 중일 수 있음 ($($st.preset), $($st.started) 시작)" } else { Write-Host '  런타임   : 없음' }
    Write-Host ''
}

function Edit-Settings {
    while ($true) {
        Show-Header
        Write-Host '[1] 모델 프리셋'
        Write-Host '[2] 에이전트'
        Write-Host '[3] 작업 폴더'
        Write-Host '[4] 유휴 자동 반납(분)'
        Write-Host '[5] 할당 재시도 (횟수, 간격)'
        Write-Host '[6] 대체 프리셋 사용 켜기/끄기'
        Write-Host '[B] 뒤로'
        $c = Read-Host '선택'
        $cfg = Get-Cfg
        switch -regex ($c) {
            '^1$' {
                $ps = Get-Presets
                for ($i = 0; $i -lt $ps.Count; $i++) { Write-Host ('{0,2}) {1,-18} [{2,-4}] {3}' -f ($i + 1), $ps[$i].id, $ps[$i].accel, $ps[$i].note) }
                Write-Host '   (모델 추가/수정은 models.json 을 편집)'
                $n = Read-Host '번호 (Enter = 취소)'
                if ($n -match '^\d+$' -and [int]$n -ge 1 -and [int]$n -le $ps.Count) { $cfg.preset = $ps[[int]$n - 1].id; Write-Json $CfgPath $cfg }
            }
            '^2$' {
                $keys = @($Agents.Keys)
                for ($i = 0; $i -lt $keys.Count; $i++) { Write-Host ('{0}) {1}' -f ($i + 1), $Agents[$keys[$i]]) }
                $n = Read-Host '번호 (Enter = 취소)'
                if ($n -match '^\d+$' -and [int]$n -ge 1 -and [int]$n -le $keys.Count) { $cfg.agent = $keys[[int]$n - 1]; Write-Json $CfgPath $cfg }
            }
            '^3$' {
                $d = Read-Host '폴더 경로 (- = 실행한 위치, Enter = 취소)'
                if ($d -eq '-') { $cfg.workdir = ''; Write-Json $CfgPath $cfg }
                elseif ($d) {
                    if (Test-Path $d -PathType Container) { $cfg.workdir = (Resolve-Path $d).Path; Write-Json $CfgPath $cfg }
                    else { Read-Host '폴더가 없습니다. Enter' | Out-Null }
                }
            }
            '^4$' {
                $n = Read-Host '분 (0 = 끔, Enter = 취소)'
                if ($n -match '^\d+$') { $cfg.idle = [int]$n; Write-Json $CfgPath $cfg }
            }
            '^5$' {
                $n = Read-Host "가속기당 시도 횟수 (현재 $($cfg.retries), Enter = 유지)"
                if ($n -match '^\d+$' -and [int]$n -ge 1) { $cfg.retries = [int]$n }
                $w = Read-Host "시도 사이 대기 초 (현재 $($cfg.retry_wait), Enter = 유지)"
                if ($w -match '^\d+$') { $cfg.retry_wait = [int]$w }
                Write-Json $CfgPath $cfg
            }
            '^6$' { $cfg.use_fallback = -not $cfg.use_fallback; Write-Json $CfgPath $cfg }
            '^[bB]$' { return }
        }
    }
}

# ---------- 진입점 ----------
if ($Rest -and $Rest[0] -eq '/y') {
    Start-All @($Rest | Select-Object -Skip 1)
    exit
}
while ($true) {
    Show-Header
    Write-Host '[1] 시작 (런타임 할당 + 서버 + 에이전트)'
    Write-Host '[2] 설정'
    Write-Host '[3] 가속기 / CU / 런타임 정보'
    Write-Host '[4] 런타임 종료'
    Write-Host '[Q] 나가기'
    $c = Read-Host '선택'
    switch -regex ($c) {
        '^1$' { Start-All $Rest; Read-Host 'Enter = 메뉴로' | Out-Null }
        '^2$' { Edit-Settings }
        '^3$' { Show-Accelerators; Read-Host 'Enter = 메뉴로' | Out-Null }
        '^4$' { $colab = Get-ColabExe; if ($colab) { Stop-Runtime $colab }; Read-Host 'Enter = 메뉴로' | Out-Null }
        '^[qQ]$' { exit }
    }
}
