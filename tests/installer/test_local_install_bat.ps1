param(
    [string]$RepoRoot = (Get-Location).Path
)

$ErrorActionPreference = 'Stop'
$sandbox = Join-Path $env:TEMP ('hcsuda-install-bat-' + [guid]::NewGuid().ToString('N'))
$local = Join-Path $sandbox 'LOCALAPPDATA'
$roaming = Join-Path $sandbox 'APPDATA'
$desktop = Join-Path $sandbox 'Desktop'
New-Item -ItemType Directory -Force -Path $local, $roaming, $desktop | Out-Null

$oldLocal = $env:HCSUDA_TEST_LOCAL
$oldRoaming = $env:HCSUDA_TEST_ROAMING
$oldDesktop = $env:HCSUDA_TEST_DESKTOP
$oldNoOpen = $env:HCSUDA_NO_OPEN
try {
    $env:HCSUDA_TEST_LOCAL = $local
    $env:HCSUDA_TEST_ROAMING = $roaming
    $env:HCSUDA_TEST_DESKTOP = $desktop
    $env:HCSUDA_NO_OPEN = '1'

    & cmd.exe /c ('"' + (Join-Path $RepoRoot 'install.bat') + '"')
    if ($LASTEXITCODE -ne 0) { throw "install.bat exited $LASTEXITCODE" }

    $installDir = Join-Path $local 'Programs\HCSUDA'
    if (-not (Test-Path -LiteralPath (Join-Path $installDir 'hcsdoctor.exe'))) {
        throw 'install.bat did not install hcsdoctor.exe'
    }
    foreach ($name in @('HCSUDA Studio.lnk', 'HCSUDA Phone Connect.lnk', 'HCSUDA Doctor.lnk', 'HCSUDA Coder.lnk')) {
        if (-not (Test-Path -LiteralPath (Join-Path $desktop $name))) { throw "missing desktop shortcut: $name" }
    }
    $apkSource = Join-Path $RepoRoot 'artifacts\SHWTY-Mobile-v10.2.0-rc.3.apk'
    $apkDesktop = Join-Path $desktop 'SHWTY-Mobile-v10.2.0-rc.3.apk'
    if (-not (Test-Path -LiteralPath $apkDesktop)) { throw 'APK was not placed on the desktop' }
    $expected = (Get-FileHash -LiteralPath $apkSource -Algorithm SHA256).Hash
    $actual = (Get-FileHash -LiteralPath $apkDesktop -Algorithm SHA256).Hash
    if ($expected -ne $actual) { throw 'desktop APK digest differs from the repository artifact' }

    Write-Host 'LOCAL_INSTALL_BAT_PASS desktop_shortcuts=4 apk_digest_match=true opened=suppressed'
} finally {
    $env:HCSUDA_TEST_LOCAL = $oldLocal
    $env:HCSUDA_TEST_ROAMING = $oldRoaming
    $env:HCSUDA_TEST_DESKTOP = $oldDesktop
    $env:HCSUDA_NO_OPEN = $oldNoOpen
    Remove-Item -Recurse -Force $sandbox -ErrorAction SilentlyContinue
}
