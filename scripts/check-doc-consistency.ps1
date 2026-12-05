# Durable-state consistency gate.
# Checks that the release identity, current test count and published artifact checksum agree
# across the documents the endless loop updates. Fails closed on drift.
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo

function Read-Text([string]$relative) {
    $path = Join-Path $repo $relative
    if (-not (Test-Path -LiteralPath $path)) { throw "missing document: $relative" }
    return Get-Content -LiteralPath $path -Raw
}

$versionHeader = Read-Text 'include\hcsuda\hcsuda_version.h'
if ($versionHeader -match '#define\s+HCS_VERSION_STRING\s+"([^"]+)"') {
    $version = $Matches[1]
} else { throw 'HCS_VERSION_STRING not found' }

$releaseNotes = Read-Text 'docs\release\RELEASE_NOTES.md'
if ($releaseNotes -match '^# HCSUDA (\S+) - release notes') {
    $identity = $Matches[1]
} else { throw 'release notes title has no identity' }
if ($identity -ne $version -and $identity -notmatch ('^' + [regex]::Escape($version) + '-rc\.[1-9]\d*$')) {
    throw "release identity $identity does not match product version $version"
}
$tag = "v$identity"

$matrix = Read-Text 'docs\TEST_MATRIX.md'
if ($matrix -match 'Last result: \*\*\d+/\d+ CTest targets passed; (\d+ C\+\+ tests passed, 0 failed|\d+/\d+ HCS tests passed)\*\*') {
    $canonicalTests = $Matches[1]
} else { throw 'current test count not found in TEST_MATRIX' }

$readme = Read-Text 'README.md'
$readmeCounts = [regex]::Matches($readme, '(\d+/\d+)(?:\*\*)?\s+(?:HCS-Tests\b|tests,)', 'IgnoreCase')
if ($readmeCounts.Count -eq 0) {
    throw 'current HCS test count not found in README'
}
$canonicalPair = $canonicalTests
if ($canonicalTests -match '^(\d+) C\+\+ tests passed, 0 failed$') {
    $canonicalPair = "$($Matches[1])/$($Matches[1])"
}
foreach ($match in $readmeCounts) {
    $value = $match.Groups[1].Value
    $expected = if ($canonicalPair) { $canonicalPair } else { $canonicalTests }
    if ($value -ne $expected) {
        throw "README has stale test count $value (expected $expected)"
    }
}

foreach ($relative in @('README.md', 'docs\AGENT_STATUS.md',
                        'docs\release\STABLE_GATE_STATUS.md', 'docs\KNOWN_LIMITATIONS.md')) {
    $text = Read-Text $relative
    if ($text.IndexOf($tag) -lt 0) {
        throw "$relative does not mention the current release $tag"
    }
}

$checksumFile = Join-Path $repo 'artifacts\HCSUDA-Setup-x64.exe.sha256'
if (Test-Path -LiteralPath $checksumFile) {
    $expected = (Get-Content -LiteralPath $checksumFile).Split(' ')[0].Trim().ToLowerInvariant()
    $checklist = Read-Text 'docs\release\RELEASE_CHECKLIST.md'
    if ($checklist.IndexOf($expected, [StringComparison]::OrdinalIgnoreCase) -lt 0) {
        throw 'RELEASE_CHECKLIST does not contain the current artifact checksum'
    }
    $notes = Read-Text 'docs\release\RELEASE_NOTES.md'
    if ($notes.IndexOf($expected, [StringComparison]::OrdinalIgnoreCase) -lt 0) {
        throw 'RELEASE_NOTES does not contain the current artifact checksum'
    }
}

Write-Host "DOC_CONSISTENCY_PASS version=$version tag=$tag tests=$canonicalTests"
