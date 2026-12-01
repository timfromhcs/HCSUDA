$ErrorActionPreference = 'Stop'

$cmake = Get-Content CMakeLists.txt -Raw
$hdr = Get-Content include/hcsuda/hcsuda_version.h -Raw
$pyproj = Get-Content python/pyproject.toml -Raw
$pyinit = Get-Content python/hcsuda/__init__.py -Raw

$vCmake = ([regex]::Match($cmake, 'project\(HCSUDA\s+VERSION\s+(\S+)')).Groups[1].Value
$vHdr = ([regex]::Match($hdr, '#define\s+HCS_VERSION_STRING\s+"([^"]+)"')).Groups[1].Value
$vPyproj = ([regex]::Match($pyproj, 'version\s*=\s*"([^"]+)"')).Groups[1].Value
$vPyinit = ([regex]::Match($pyinit, '__version__\s*=\s*"([^"]+)"')).Groups[1].Value

$versions = @($vCmake, $vHdr, $vPyproj, $vPyinit)
if (($versions | Select-Object -Unique).Count -ne 1 -or [string]::IsNullOrWhiteSpace($vCmake)) {
    throw "Version drift detected: CMake=$vCmake Header=$vHdr PyProject=$vPyproj PyInit=$vPyinit"
}

Write-Output "VERSION_MANIFEST_PASS version=$vCmake"
