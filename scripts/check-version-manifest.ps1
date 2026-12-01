$ErrorActionPreference = 'Stop'

$cmake = Get-Content CMakeLists.txt -Raw
$hdr = Get-Content include/hcsuda/hcsuda_version.h -Raw
$pyproj = Get-Content python/pyproject.toml -Raw
$pyinit = Get-Content python/hcsuda/__init__.py -Raw

$vCmake = ([regex]::Match($cmake, 'project\(HCSUDA\s+VERSION\s+(\S+)')).Groups[1].Value
$vHdr = ([regex]::Match($hdr, '#define\s+HCS_VERSION_STRING\s+"([^"]+)"')).Groups[1].Value
$vPyproj = ([regex]::Match($pyproj, 'version\s*=\s*"([^"]+)"')).Groups[1].Value
$vPyinit = ([regex]::Match($pyinit, '__version__\s*=\s*"([^"]+)"')).Groups[1].Value

function Get-BaseSemver([string]$v) {
    return ([regex]::Match($v, '^(\d+\.\d+\.\d+)')).Groups[1].Value
}

$bases = @((Get-BaseSemver $vCmake), (Get-BaseSemver $vHdr), (Get-BaseSemver $vPyproj), (Get-BaseSemver $vPyinit))
if (($bases | Select-Object -Unique).Count -ne 1 -or [string]::IsNullOrWhiteSpace($vCmake)) {
    throw "Base version drift detected: CMake=$vCmake Header=$vHdr PyProject=$vPyproj PyInit=$vPyinit"
}
if ($vHdr -ne $vPyinit) {
    throw "Pre-release label drift detected: Header=$vHdr PyInit=$vPyinit"
}

Write-Output "VERSION_MANIFEST_PASS base=$vCmake label=$vHdr pyproject=$vPyproj"
