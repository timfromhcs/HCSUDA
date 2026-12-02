param(
    [Parameter(Mandatory = $true)][string]$ServerExe,
    [string]$ScreenshotDir = '',
    [string]$OutJson = ''
)

$ErrorActionPreference = 'Stop'
$python = Get-Command python -ErrorAction SilentlyContinue
if (-not $python) {
    Write-Host 'SKIP: python is not available for the UI route sweep'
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
    Write-Host 'SKIP: no supported browser for the UI route sweep'
    exit 0
}

$tempRoot = ''
if (-not $ScreenshotDir) {
    $tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("hcsuda-routes-" + [System.Guid]::NewGuid().ToString('N'))
    $ScreenshotDir = Join-Path $tempRoot 'routes'
    if (-not $OutJson) {
        $OutJson = Join-Path $tempRoot 'route-sweep.json'
    }
}

try {
    if ($OutJson) {
        & python (Join-Path $PSScriptRoot 'check_routes.py') $ServerExe $browser $ScreenshotDir $OutJson
    } else {
        & python (Join-Path $PSScriptRoot 'check_routes.py') $ServerExe $browser $ScreenshotDir
    }
    exit $LASTEXITCODE
} finally {
    if ($tempRoot -and (Test-Path -LiteralPath $tempRoot)) {
        Remove-Item -LiteralPath $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}
