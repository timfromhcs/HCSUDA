$ErrorActionPreference = 'Stop'

$cmake = Get-Content CMakeLists.txt -Raw
$hdr = Get-Content include/hcsuda/hcsuda_version.h -Raw
$pyproj = Get-Content python/pyproject.toml -Raw
$pyinit = Get-Content python/hcsuda/__init__.py -Raw
$citation = Get-Content CITATION.cff -Raw
$sbom = Get-Content docs/release/sbom.json -Raw
$cargo = Get-Content Cargo.toml -Raw
$readme = Get-Content README.md -Raw

$vCmake = ([regex]::Match($cmake, 'project\(HCSUDA\s+VERSION\s+(\S+)')).Groups[1].Value
$vHdr = ([regex]::Match($hdr, '#define\s+HCS_VERSION_STRING\s+"([^"]+)"')).Groups[1].Value
$vPyproj = ([regex]::Match($pyproj, 'version\s*=\s*"([^"]+)"')).Groups[1].Value
$vPyinit = ([regex]::Match($pyinit, '__version__\s*=\s*"([^"]+)"')).Groups[1].Value
$vCitation = ([regex]::Match($citation, '(?m)^version:\s*(\S+)')).Groups[1].Value
$vSbom = ([regex]::Match($sbom, '"version"\s*:\s*"([^"]+)"')).Groups[1].Value
$vCargo = ([regex]::Match($cargo, '(?m)^version\s*=\s*"([^"]+)"')).Groups[1].Value
$vReadme = ([regex]::Match($readme, 'HCS Unified Compute Runtime · `v(\d+\.\d+\.\d+)`')).Groups[1].Value

function Get-BaseSemver([string]$v) {
    return ([regex]::Match($v, '^(\d+\.\d+\.\d+)')).Groups[1].Value
}

$bases = @((Get-BaseSemver $vCmake), (Get-BaseSemver $vHdr), (Get-BaseSemver $vPyproj),
           (Get-BaseSemver $vPyinit), (Get-BaseSemver $vCitation), (Get-BaseSemver $vSbom),
           (Get-BaseSemver $vCargo), (Get-BaseSemver $vReadme))
if (($bases | Select-Object -Unique).Count -ne 1 -or [string]::IsNullOrWhiteSpace($vCmake)) {
    throw "Base version drift detected: CMake=$vCmake Header=$vHdr PyProject=$vPyproj PyInit=$vPyinit Citation=$vCitation SBOM=$vSbom Cargo=$vCargo README=$vReadme"
}
if ($vHdr -ne $vPyinit) {
    throw "Pre-release label drift detected: Header=$vHdr PyInit=$vPyinit"
}
# CMake project(VERSION) accepts only X.Y.Z(.patch); the RC label lives in the
# header/pyproject. CMake must be the bare base, never carry a suffix.
if ($vCmake -ne (Get-BaseSemver $vCmake)) {
    throw "CMake project VERSION must be bare semver (got $vCmake); RC label belongs in the version header"
}

Write-Output "VERSION_MANIFEST_PASS base=$vCmake label=$vHdr pyproject=$vPyproj cmake_bare=$(Get-BaseSemver $vCmake)"
