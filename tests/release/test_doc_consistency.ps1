$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$fixture = Join-Path ([System.IO.Path]::GetTempPath()) ('hcsuda-doc-gate-' + [guid]::NewGuid().ToString('N'))

try {
    foreach ($file in @('scripts/check-doc-consistency.ps1', 'README.md',
                        'include/hcsuda/hcsuda_version.h', 'docs/TEST_MATRIX.md',
                        'docs/AGENT_STATUS.md', 'docs/KNOWN_LIMITATIONS.md',
                        'docs/release/STABLE_GATE_STATUS.md', 'docs/release/RELEASE_NOTES.md')) {
        $target = Join-Path $fixture $file
        New-Item -ItemType Directory -Force (Split-Path -Parent $target) | Out-Null
        Copy-Item -LiteralPath (Join-Path $repo $file) -Destination $target
    }

    $gate = Join-Path $fixture 'scripts/check-doc-consistency.ps1'
    powershell -NoProfile -File $gate
    if ($LASTEXITCODE -ne 0) { throw 'Existing consistent documents failed the gate' }

    $readme = Join-Path $fixture 'README.md'
    $body = Get-Content -LiteralPath $readme -Raw
    $stale = [regex]::new('(\d+/\d+)(?=(?:\*\*)?\s+(?:HCS-Tests\b|tests,))', 'IgnoreCase')
    if (-not $stale.IsMatch($body)) { throw 'README has no test count to modify' }
    Set-Content -LiteralPath $readme -Value $stale.Replace($body, '0/0', 1) -Encoding utf8

    $failure = & {
        $ErrorActionPreference = 'Continue'
        powershell -NoProfile -File $gate 2>&1
    }
    if ($LASTEXITCODE -eq 0 -or ($failure -join ' ') -notmatch 'README has stale test count 0/0') {
        throw "The gate did not diagnose the stale README count: $failure"
    }
    Write-Output 'DOC_GATE_REGRESSION_PASS'
} finally {
    if (Test-Path -LiteralPath $fixture) {
        $resolved = (Resolve-Path -LiteralPath $fixture).Path
        if ($resolved -eq $fixture -and (Split-Path -Leaf $resolved) -match '^hcsuda-doc-gate-[0-9a-f]{32}$') {
            Remove-Item -LiteralPath $resolved -Recurse -Force
        }
    }
}
