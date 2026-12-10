# Model picker for agw.cmd (keep ASCII-only).
# Fetches an OpenAI/OpenRouter style /models list, lets you filter and pick, writes the chosen id to -Out.
param(
  [Parameter(Mandatory=$true)][string]$Url,
  [Parameter(Mandatory=$true)][string]$Out,
  [string]$Need = ''
)

try {
  $r = Invoke-RestMethod -Uri $Url -TimeoutSec 20
} catch {
  Write-Host ("Failed to fetch the model list: " + $_.Exception.Message)
  exit 1
}

$rows = @()
foreach ($m in @($r.data)) {
  if (-not $m.id) { continue }
  if ($m.status -and $m.status -ne 'active') { continue }
  # Only list models that support the API the chosen agent speaks (messages / chat_completions / responses),
  # when the provider publishes an endpoints list.
  if ($Need -ne '' -and $m.endpoints -and ($m.endpoints -notcontains $Need)) { continue }
  if ($m.architecture -and $m.architecture.output_modalities -and ($m.architecture.output_modalities -notcontains 'text')) { continue }
  $ctx = $m.context_window
  if (-not $ctx) { $ctx = $m.context_length }
  $price = ''
  if ($m.pricing -and $m.pricing.completion) {
    try { $price = '{0:N2}' -f ([double]$m.pricing.completion * 1000000) } catch { $price = '' }
  }
  $rows += [pscustomobject]@{ id = [string]$m.id; ctx = $ctx; price = $price }
}
$rows = @($rows | Sort-Object id)

if ($rows.Count -eq 0) {
  Write-Host "No models found at $Url"
  exit 1
}

$filter = ''
while ($true) {
  $view = @($rows | Where-Object { $filter -eq '' -or $_.id -like "*$filter*" })
  Write-Host ''
  if ($filter -ne '') { Write-Host ("Models matching '" + $filter + "': " + $view.Count) } else { Write-Host ("Models: " + $view.Count) }
  $show = [Math]::Min(40, $view.Count)
  for ($i = 0; $i -lt $show; $i++) {
    $line = '{0,3}) {1,-50} ctx {2,-9} out/1M ${3}' -f ($i + 1), $view[$i].id, $view[$i].ctx, $view[$i].price
    Write-Host $line
  }
  if ($view.Count -gt $show) { Write-Host ("  ... " + ($view.Count - $show) + " more - type text to filter") }
  $in = Read-Host "Number = select, text = filter, * = reset filter, Enter = cancel"
  if ([string]::IsNullOrWhiteSpace($in)) { exit 0 }
  $in = $in.Trim()
  if ($in -eq '*') { $filter = ''; continue }
  if ($in -match '^\d+$') {
    $n = [int]$in
    if ($n -ge 1 -and $n -le $show) {
      Set-Content -Path $Out -Value $view[$n - 1].id -Encoding ascii
      Write-Host ("Selected: " + $view[$n - 1].id)
      exit 0
    }
    Write-Host "Number out of range."
    continue
  }
  $filter = $in
}
