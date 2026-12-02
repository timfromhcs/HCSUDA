param([Parameter(Mandatory = $true)][string]$ServerExe)

$ErrorActionPreference = 'Stop'
$python = Get-Command python -ErrorAction SilentlyContinue
if (-not $python) {
    Write-Host 'SKIP: python is not available for the keyboard traversal check'
    exit 0
}

$probePreference = $ErrorActionPreference
$ErrorActionPreference = 'SilentlyContinue'
& python -c 'import websocket' 2>$null | Out-Null
$websocketProbe = $LASTEXITCODE
$ErrorActionPreference = $probePreference
if ($websocketProbe -ne 0) {
    Write-Host 'SKIP: websocket-client is not installed'
    exit 0
}

$browser = @(
    'C:\Program Files\Google\Chrome\Application\chrome.exe',
    'C:\Program Files (x86)\Google\Chrome\Application\chrome.exe',
    'C:\Program Files\Microsoft\Edge\Application\msedge.exe',
    'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
) | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (-not $browser) {
    Write-Host 'SKIP: no supported browser for the keyboard traversal check'
    exit 0
}

& python (Join-Path $PSScriptRoot 'check_keyboard.py') $ServerExe $browser
exit $LASTEXITCODE
