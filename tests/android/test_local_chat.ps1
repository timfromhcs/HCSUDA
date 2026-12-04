param(
    [string]$RepoRoot = (Get-Location).Path,
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Stop'
$adb = Join-Path $env:LOCALAPPDATA 'Android\Sdk\platform-tools\adb.exe'
if (-not (Test-Path -LiteralPath $adb)) { throw "adb not found: $adb" }
if (-not $SkipBuild) {
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $RepoRoot 'scripts\build_android_apk.ps1')
    if ($LASTEXITCODE -ne 0) { throw "APK build failed ($LASTEXITCODE)" }
}
$apk = Join-Path $RepoRoot 'artifacts\SHWTY-Mobile-v10.0.0.apk'
if (-not (Test-Path -LiteralPath $apk)) { throw "missing APK: $apk" }
& $adb install -r $apk | Out-Null
if ($LASTEXITCODE -ne 0) { throw "adb install failed ($LASTEXITCODE)" }

function Invoke-AppIntent([string]$extraName, [string]$extraValue, [string]$proofFile, [int]$timeoutMinutes) {
    & $adb shell am force-stop com.hcsuda.shwty
    & $adb shell "run-as com.hcsuda.shwty rm -f files/$proofFile 2>/dev/null" | Out-Null
    & $adb shell am start -n com.hcsuda.shwty/.MainActivity --es $extraName $extraValue | Out-Null
    $deadline = (Get-Date).AddMinutes($timeoutMinutes)
    do {
        $content = & $adb shell "run-as com.hcsuda.shwty cat files/$proofFile 2>/dev/null"
        if ($LASTEXITCODE -eq 0 -and $content) { return ($content -join "`n") }
        Start-Sleep -Seconds 10
    } while ((Get-Date) -lt $deadline)
    throw "timeout waiting for $proofFile"
}

$selftest = Invoke-AppIntent 'selftest' '1' 'selftest.json' 8 | ConvertFrom-Json
if ($selftest.result -ne 'SELFTEST_PASS') { throw "selftest failed: $($selftest.result)" }
if ($selftest.model.ok -ne $true -or $selftest.model.streamed_chars -lt 1) { throw 'local model did not stream tokens' }
if ($selftest.calc.ok -ne $true -or $selftest.image.ok -ne $true -or $selftest.train.ok -ne $true) { throw 'tool demo failed' }

$rsi = Invoke-AppIntent 'rsi' 'test' 'rsi.json' 15 | ConvertFrom-Json
if ($rsi.ok -ne $true -or $rsi.cycles.Count -ne 2 -or -not $rsi.checkpoint_hash) { throw 'RSI loop did not complete' }

$answer = Invoke-AppIntent 'prompt' 'Hello' 'last_answer.txt' 8
if (-not $answer.Trim()) { throw 'chat answer is empty' }

$shotDir = Join-Path $RepoRoot 'docs\screenshots\android'
New-Item -ItemType Directory -Force -Path $shotDir | Out-Null
& $adb shell screencap -p /sdcard/hcsuda-proof.png | Out-Null
& $adb pull /sdcard/hcsuda-proof.png (Join-Path $shotDir 'emulator-chat.png') | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'adb pull screenshot failed' }
$bytes = [System.IO.File]::ReadAllBytes((Join-Path $shotDir 'emulator-chat.png'))
if ($bytes.Length -lt 4096 -or $bytes[0] -ne 0x89 -or $bytes[1] -ne 0x50) { throw 'invalid screenshot' }

Write-Host ("ANDROID_LOCAL_CHAT_PASS selftest=PASS rsi_cycles={0} answer_chars={1} screenshot_bytes={2}" -f $rsi.cycles.Count, $answer.Length, $bytes.Length)
