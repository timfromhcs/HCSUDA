# End-to-end test of a real single-file HCSUDA setup EXE in a per-user sandbox.
# Installs, verifies the installed doctor runs, checks user data survives, uninstalls,
# and confirms no system Vulkan loader/ICD file changed.
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [string]$Variant = "unknown"
)

$ErrorActionPreference = 'Stop'
$Exe = (Resolve-Path -LiteralPath $Exe).Path
$testRoot = Join-Path $env:TEMP ("hcsuda-setup-exe-" + [guid]::NewGuid().ToString("N"))
$sandboxLocal = Join-Path $testRoot "LOCALAPPDATA"
$sandboxRoaming = Join-Path $testRoot "APPDATA"
$sandboxDesktop = Join-Path $testRoot "Desktop"
New-Item -ItemType Directory -Force -Path $testRoot, $sandboxLocal, $sandboxRoaming, $sandboxDesktop | Out-Null

$systemFiles = @()
$loader = Join-Path $env:WINDIR "System32\vulkan-1.dll"
if (Test-Path -LiteralPath $loader) { $systemFiles += $loader }
$systemFiles += @(Get-ChildItem -LiteralPath (Join-Path $env:WINDIR "System32") `
        -Filter '*icd*.json' -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })
$before = @{}
foreach ($file in $systemFiles) { $before[$file] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash }

$oldLocal = $env:LOCALAPPDATA
$oldRoaming = $env:APPDATA
$oldDesktop = $env:HCSUDA_DESKTOP_DIR
try {
    $env:LOCALAPPDATA = $sandboxLocal
    $env:APPDATA = $sandboxRoaming
    $env:HCSUDA_DESKTOP_DIR = $sandboxDesktop

    $proc = Start-Process -FilePath $Exe -Wait -PassThru -WindowStyle Hidden -ArgumentList '/q'
    if ($proc.ExitCode -ne 0) { throw "installer exited $($proc.ExitCode)" }

    $installDir = Join-Path $sandboxLocal "Programs\HCSUDA"
    $doctor = Join-Path $installDir "hcsdoctor.exe"
    if (-not (Test-Path -LiteralPath $doctor)) { throw "hcsdoctor.exe was not installed" }
    $report = (& $doctor --json 2>&1 | Out-String)
    if ($report -notmatch 'HCSUDA') { throw "hcsdoctor --json did not report HCSUDA" }
    $installedExes = (Get-ChildItem -LiteralPath $installDir -Filter *.exe | Measure-Object).Count

    $wsh = New-Object -ComObject WScript.Shell
    $expectedShortcuts = @(
        @{ Name = 'HCSUDA Studio.lnk'; Exe = 'hcsbridge-rest.exe'; Args = '--open-browser' },
        @{ Name = 'HCSUDA Phone Connect.lnk'; Exe = 'hcsbridge-rest.exe'; Args = '--lan --open-browser' },
        @{ Name = 'HCSUDA Doctor.lnk'; Exe = 'hcsdoctor.exe'; Args = '' },
        @{ Name = 'HCSUDA Coder.lnk'; Exe = 'hcscoder.exe'; Args = '' }
    )
    foreach ($entry in $expectedShortcuts) {
        foreach ($dir in @($sandboxDesktop, (Join-Path $sandboxRoaming "Microsoft\Windows\Start Menu\Programs"))) {
            $lnk = Join-Path $dir $entry.Name
            if (-not (Test-Path -LiteralPath $lnk)) { throw "missing shortcut: $lnk" }
            $parsed = $wsh.CreateShortcut($lnk)
            if ($parsed.TargetPath -ne (Join-Path $installDir $entry.Exe) -or $parsed.Arguments -ne $entry.Args) {
                throw "shortcut mismatch: $lnk -> '$($parsed.TargetPath)' '$($parsed.Arguments)'"
            }
        }
    }

    # User data must survive a reinstall/upgrade.
    $vault = Join-Path $sandboxLocal "HCSUDA\Models"
    New-Item -ItemType Directory -Force -Path $vault | Out-Null
    $sentinel = Join-Path $vault "user-model.gguf"
    Set-Content -LiteralPath $sentinel -Value "USER-DATA-SENTINEL" -Encoding ascii
    $proc2 = Start-Process -FilePath $Exe -Wait -PassThru -WindowStyle Hidden -ArgumentList '/q'
    if ($proc2.ExitCode -ne 0) { throw "reinstall exited $($proc2.ExitCode)" }
    if (-not (Test-Path -LiteralPath $sentinel)) { throw "reinstall removed user model data" }

    $uninstall = Join-Path $installDir "uninstall.ps1"
    if (Test-Path -LiteralPath $uninstall) {
        & powershell -NoProfile -ExecutionPolicy Bypass -File $uninstall -Quiet | Out-Null
        if (Test-Path -LiteralPath $doctor) { throw "uninstall left hcsdoctor.exe in place" }
        foreach ($entry in $expectedShortcuts) {
            $lnk = Join-Path $sandboxDesktop $entry.Name
            if (Test-Path -LiteralPath $lnk) { throw "uninstall left desktop shortcut: $lnk" }
        }
    } else {
        throw "uninstall.ps1 was not installed"
    }
    if (-not (Test-Path -LiteralPath $sentinel)) { throw "uninstall removed user model data" }

    foreach ($file in $systemFiles) {
        $after = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
        if ($after -ne $before[$file]) { throw "system file changed by installer: $file" }
    }

    $bytes = (Get-Item -LiteralPath $Exe).Length
    $hash = (Get-FileHash -LiteralPath $Exe -Algorithm SHA256).Hash.ToLowerInvariant()
    Write-Host ("SETUP_EXE_PASS variant={0} bytes={1} sha256={2} installed_exes={3} desktop_shortcuts={4} user_data_preserved=true system_files_checked={5}" `
            -f $Variant, $bytes, $hash.Substring(0, 16), $installedExes, $expectedShortcuts.Count, $systemFiles.Count)
}
finally {
    $env:LOCALAPPDATA = $oldLocal
    $env:APPDATA = $oldRoaming
    $env:HCSUDA_DESKTOP_DIR = $oldDesktop
    Remove-Item -Recurse -Force $testRoot -ErrorAction SilentlyContinue
}
