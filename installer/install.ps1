param(
    [string]$InstallDir = "",
    [switch]$Quiet
)

$ErrorActionPreference = "Stop"
if ([string]::IsNullOrWhiteSpace($InstallDir)) {
    $InstallDir = Join-Path $env:LOCALAPPDATA "Programs\HCSUDA"
}

# User-mode install only. Never touch System32, DriverStore, Vulkan ICD registry keys,
# nvcuda.dll, or the graphics driver. The existing vendor driver remains authoritative.
$source = Split-Path -Parent $MyInvocation.MyCommand.Path
New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null

$items = @(
    "hcsuda.exe", "hcscoder.exe", "hcsdoctor.exe", "hcsbench.exe", "hcscc.exe", "hcsport.exe",
    "hcsgguf.exe", "hcsinfer.exe", "hcsbridge-mcp.exe", "hcsbridge-rest.exe",
    "LICENSE", "NOTICE", "THIRD_PARTY_NOTICES.md", "README.md"
)
foreach ($item in $items) {
    $candidate = Join-Path $source $item
    if (-not (Test-Path $candidate)) {
        $candidate = Join-Path (Join-Path $source "bin") $item
    }
    if (Test-Path $candidate) {
        Copy-Item -LiteralPath $candidate -Destination $InstallDir -Force
    } elseif (-not $Quiet) {
        Write-Warning "missing install item: $item"
    }
}

Copy-Item -LiteralPath (Join-Path $source "uninstall.ps1") -Destination $InstallDir -Force

# Shortcut is optional and user-scoped; Start Menu only, no desktop shortcut by default.
try {
    $startMenu = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs"
    $wsh = New-Object -ComObject WScript.Shell
    $shortcut = $wsh.CreateShortcut((Join-Path $startMenu "HCSUDA Doctor.lnk"))
    $shortcut.TargetPath = Join-Path $InstallDir "hcsdoctor.exe"
    $shortcut.WorkingDirectory = $InstallDir
    $shortcut.Description = "HCSUDA device and capability report"
    $shortcut.Save()

    $studioShortcut = $wsh.CreateShortcut((Join-Path $startMenu "HCSUDA Studio.lnk"))
    $studioShortcut.TargetPath = Join-Path $InstallDir "hcsbridge-rest.exe"
    $studioShortcut.WorkingDirectory = $InstallDir
    $studioShortcut.Description = "HCSUDA Local Control Center & AI Studio"
    $studioShortcut.Save()

    $coderShortcut = $wsh.CreateShortcut((Join-Path $startMenu "HCSUDA Coder.lnk"))
    $coderShortcut.TargetPath = Join-Path $InstallDir "hcscoder.exe"
    $coderShortcut.WorkingDirectory = $InstallDir
    $coderShortcut.Description = "HCSUDA Local Agentic Coding & Multimodal CLI"
    $coderShortcut.Save()
} catch {
    if (-not $Quiet) { Write-Warning "could not create Start Menu shortcut: $_" }
}

$config = Join-Path $env:LOCALAPPDATA "HCSUDA"
$logs = Join-Path $config "Logs"
$models = Join-Path $config "Models"
foreach ($dir in @($config, $logs, $models)) {
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
}

# Hardware auto-detect (read-only WMI/CIM + Vulkan loader check + hcsdoctor --json)
try {
    $gpus = @(Get-CimInstance -ClassName Win32_VideoController -ErrorAction SilentlyContinue | ForEach-Object { $_.Name })
    $hasVulkanDll = Test-Path (Join-Path $env:SystemRoot "System32\vulkan-1.dll")
    $doctorExe = Join-Path $InstallDir "hcsdoctor.exe"
    $doctorJson = $null
    if (Test-Path $doctorExe) {
        $doctorJson = (& $doctorExe --json 2>$null | Out-String).Trim()
    }
    $hwProfile = [ordered]@{
        gpus = $gpus
        vulkan_loader_present = $hasVulkanDll
        hcsdoctor = if ($doctorJson) { ($doctorJson | ConvertFrom-Json) } else { $null }
    }
    $hwProfile | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $config "hardware-profile.json") -Encoding utf8
} catch {
    if (-not $Quiet) { Write-Warning "hardware auto-detect skipped: $_" }
}

if (-not $Quiet) {
    Write-Host "HCSUDA installed to $InstallDir"
    Write-Host "Model directory: $models (HDD path can be selected in configuration)"
    Write-Host "No GPU driver, Vulkan loader or ICD was modified."
}
