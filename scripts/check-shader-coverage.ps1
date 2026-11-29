# Verifies that every HKSL shader source is part of the CMake shader list and that the list
# contains no stale entries. Read-only; exits non-zero on drift.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$shaderDir = Join-Path $root 'shaders\hksl'
$cmakePath = Join-Path $root 'CMakeLists.txt'

if (-not (Test-Path -LiteralPath $shaderDir) -or -not (Test-Path -LiteralPath $cmakePath)) {
    Write-Host 'SHADER_COVERAGE_FAIL missing shader directory or CMakeLists.txt'
    exit 1
}

$sourceNames = @(Get-ChildItem -LiteralPath $shaderDir -Filter '*.comp' -File |
                 ForEach-Object { $_.BaseName } | Sort-Object)
$cmake = [IO.File]::ReadAllText($cmakePath)
$match = [regex]::Match($cmake, 'set\(HCS_SHADERS\s+([^\)]+)\)')
if (-not $match.Success) {
    Write-Host 'SHADER_COVERAGE_FAIL HCS_SHADERS list not found'
    exit 1
}
$cmakeNames = @($match.Groups[1].Value -split '\s+' | Where-Object { $_ } | Sort-Object)

$missing = @($sourceNames | Where-Object { $cmakeNames -notcontains $_ })
$stale = @($cmakeNames | Where-Object { $sourceNames -notcontains $_ })
if ($missing.Count -gt 0 -or $stale.Count -gt 0) {
    Write-Host "SHADER_COVERAGE_FAIL missing_from_cmake=$($missing -join ',') stale=$($stale -join ',')"
    exit 1
}

Write-Host "SHADER_COVERAGE_PASS shaders=$($sourceNames.Count) build_list=$($cmakeNames.Count)"
exit 0
