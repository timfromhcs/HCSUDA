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
# V33-002: brand icon for shortcuts (optional payload item).
$items += "hcsuda-icon.ico"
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

# Shortcuts are user-scoped: Start Menu plus Desktop, with explicit LAN opt-in separated.
try {
    $startMenu = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs"
    New-Item -ItemType Directory -Force -Path $startMenu | Out-Null
    $desktop = if ($env:HCSUDA_DESKTOP_DIR) { $env:HCSUDA_DESKTOP_DIR } else { [Environment]::GetFolderPath('Desktop') }
    if ($desktop) { New-Item -ItemType Directory -Force -Path $desktop | Out-Null }
    $wsh = New-Object -ComObject WScript.Shell
    $targets = @(
        @{ Name = 'HCSUDA Doctor'; Exe = 'hcsdoctor.exe'; Args = ''; Description = 'HCSUDA device and capability report' },
        @{ Name = 'HCSUDA Studio'; Exe = 'hcsbridge-rest.exe'; Args = '--open-browser'; Description = 'HCSUDA Local Control Center & AI Studio (loopback)' },
        @{ Name = 'HCSUDA Phone Connect'; Exe = 'hcsbridge-rest.exe'; Args = '--lan --open-browser'; Description = 'HCSUDA Studio with explicit LAN phone pairing' },
        @{ Name = 'HCSUDA Coder'; Exe = 'hcscoder.exe'; Args = ''; Description = 'HCSUDA Local Agentic Coding & Multimodal CLI' }
    )
    foreach ($target in $targets) {
        foreach ($dir in @($startMenu, $desktop)) {
            if (-not $dir) { continue }
            $shortcut = $wsh.CreateShortcut((Join-Path $dir ($target.Name + '.lnk')))
            $shortcut.TargetPath = Join-Path $InstallDir $target.Exe
            $shortcut.Arguments = $target.Args
            $shortcut.WorkingDirectory = $InstallDir
            $shortcut.Description = $target.Description
            $brandIcon = Join-Path $InstallDir "hcsuda-icon.ico"
            if (Test-Path -LiteralPath $brandIcon) { $shortcut.IconLocation = "$brandIcon,0" }
            $shortcut.Save()
        }
    }
} catch {
    if (-not $Quiet) { Write-Warning "could not create Start Menu/Desktop shortcuts: $_" }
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
