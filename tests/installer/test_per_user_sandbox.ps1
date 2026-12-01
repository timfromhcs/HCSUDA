param([string]$Source = (Join-Path (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path "installer"))

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$testRoot = Join-Path $env:TEMP ("hcsuda-peruser-" + [guid]::NewGuid().ToString("N"))
$installDir = Join-Path $testRoot "Programs\HCSUDA"
$sandboxLocal = Join-Path $testRoot "LOCALAPPDATA"
$sandboxRoaming = Join-Path $testRoot "APPDATA"
New-Item -ItemType Directory -Force -Path $testRoot, $sandboxLocal, $sandboxRoaming | Out-Null

$loader = Join-Path $env:WINDIR "System32\vulkan-1.dll"
$systemFiles = @()
if (Test-Path -LiteralPath $loader) { $systemFiles += $loader }
$systemFiles += @(Get-ChildItem -LiteralPath (Join-Path $env:WINDIR "System32") -Filter '*icd*.json' -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })
$before = @{}
foreach ($file in $systemFiles) { $before[$file] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash }

$oldLocal = $env:LOCALAPPDATA
$oldRoaming = $env:APPDATA
try {
    $env:LOCALAPPDATA = $sandboxLocal
    $env:APPDATA = $sandboxRoaming

    $package = Join-Path $testRoot "package"
    New-Item -ItemType Directory -Force -Path $package | Out-Null
    foreach ($file in @("install.ps1", "uninstall.ps1")) {
        Copy-Item -LiteralPath (Join-Path $Source $file) -Destination $package -Force
    }
    $buildDir = Join-Path $repoRoot "build\windows-tests\RelWithDebInfo"
    foreach ($binary in @("hcsdoctor.exe", "hcsbench.exe", "hcscc.exe", "hcsport.exe",
                          "hcsbridge-mcp.exe", "hcsbridge-rest.exe")) {
        Copy-Item -LiteralPath (Join-Path $buildDir $binary) -Destination $package -Force
    }
    foreach ($doc in @("LICENSE", "NOTICE", "THIRD_PARTY_NOTICES.md", "README.md")) {
        Copy-Item -LiteralPath (Join-Path $repoRoot $doc) -Destination $package -Force
    }

    $installScript = Join-Path $package "install.ps1"
    $uninstallScript = Join-Path $installDir "uninstall.ps1"
    & $installScript -InstallDir $installDir -Quiet

    $vault = Join-Path $testRoot "Vault"
    New-Item -ItemType Directory -Force -Path $vault | Out-Null
    $model = Join-Path $vault "fake-model.gguf"
    [System.IO.File]::WriteAllBytes($model, [System.Text.Encoding]::ASCII.GetBytes("GGUF-SANDBOX-FIXTURE"))
    $modelBefore = (Get-FileHash -LiteralPath $model -Algorithm SHA256).Hash
    Set-Content -LiteralPath (Join-Path $installDir "user-sentinel.txt") -Value "keep"

    & $installScript -InstallDir $installDir -Quiet
    if (-not (Test-Path -LiteralPath (Join-Path $installDir "user-sentinel.txt"))) {
        throw "reinstall removed user sentinel"
    }
    if ((Get-FileHash -LiteralPath $model -Algorithm SHA256).Hash -ne $modelBefore) {
        throw "reinstall changed model vault file"
    }
    $report = & (Join-Path $installDir "hcsdoctor.exe") --json 2>$null | Out-String
    if ($report -notmatch '"product":"HCSUDA"') { throw "installed hcsdoctor did not run" }

    & $uninstallScript -InstallDir $installDir
    if (Test-Path -LiteralPath (Join-Path $installDir "hcsdoctor.exe")) {
        throw "uninstall left binaries behind"
    }
    if ((Get-FileHash -LiteralPath $model -Algorithm SHA256).Hash -ne $modelBefore) {
        throw "uninstall changed model vault file"
    }

    foreach ($file in $systemFiles) {
        if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $before[$file]) {
            throw "system file changed: $file"
        }
    }

    Write-Host ("PER_USER_INSTALLER_PASS install_cycles=2 vault_hash={0} system_files_checked={1}" -f `
        $modelBefore.Substring(0, 16), $systemFiles.Count)
} finally {
    $env:LOCALAPPDATA = $oldLocal
    $env:APPDATA = $oldRoaming
    if (Test-Path -LiteralPath $testRoot) {
        Remove-Item -LiteralPath $testRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}
