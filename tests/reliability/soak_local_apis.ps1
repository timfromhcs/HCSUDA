param(
    [Parameter(Mandatory = $true)][string]$RestExe,
    [Parameter(Mandatory = $true)][string]$McpExe,
    [ValidateRange(1, 100)][int]$Iterations = 20,
    [string]$OutJson = ''
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$token = 'cd' * 32

function Get-FreePort {
    $listener = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Loopback, 0)
    $listener.Start()
    $port = $listener.LocalEndpoint.Port
    $listener.Stop()
    return $port
}

function Wait-ForPort([int]$port, [int]$timeoutMs = 10000) {
    $deadline = [DateTime]::UtcNow.AddMilliseconds($timeoutMs)
    while ([DateTime]::UtcNow -lt $deadline) {
        try {
            $client = [System.Net.Sockets.TcpClient]::new()
            $client.Connect('127.0.0.1', $port)
            $client.Close()
            return
        } catch {
            Start-Sleep -Milliseconds 100
        }
    }
    throw "REST server did not listen on 127.0.0.1:$port"
}

if (-not (Test-Path -LiteralPath $RestExe)) { throw "REST binary not found: $RestExe" }
if (-not (Test-Path -LiteralPath $McpExe)) { throw "MCP binary not found: $McpExe" }

$restSamples = @()
for ($i = 1; $i -le $Iterations; $i++) {
    $port = Get-FreePort
    $server = Start-Process -FilePath $RestExe `
        -ArgumentList @('--port', "$port", '--token', $token) `
        -PassThru -WindowStyle Hidden
    try {
        Wait-ForPort $port
        $process = Get-Process -Id $server.Id
        $codes = @()
        for ($request = 0; $request -lt 3; $request++) {
            $response = Invoke-WebRequest -UseBasicParsing -TimeoutSec 5 `
                -Uri "http://127.0.0.1:$port/api/v1/health" `
                -Headers @{ Authorization = "Bearer $token" }
            $codes += $response.StatusCode
        }
        $workingSetMib = [Math]::Round((Get-Process -Id $server.Id).WorkingSet64 / 1MB, 2)
        $restSamples += [pscustomobject]@{
            iteration      = $i
            requests       = 3
            status_codes   = ($codes -join ',')
            working_set_mib = $workingSetMib
            process_id     = $server.Id
        }
    } finally {
        if (-not $server.HasExited) { Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue }
        Get-Process -Name 'hcsbridge-rest' -ErrorAction SilentlyContinue |
            Where-Object { $_.Path -eq $RestExe } |
            ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue }
    }
}

$mcpRounds = [Math]::Min(10, $Iterations)
$mcpSamples = @()
$mcpScript = Join-Path $repo 'tests/mcp/test_stdio.py'
for ($i = 1; $i -le $mcpRounds; $i++) {
    $watch = [System.Diagnostics.Stopwatch]::StartNew()
    & python $mcpScript $McpExe 2>&1 | Out-Null
    $code = $LASTEXITCODE
    $watch.Stop()
    $mcpSamples += [pscustomobject]@{
        iteration = $i
        exit_code = $code
        elapsed_ms = $watch.ElapsedMilliseconds
        pass = ($code -eq 0)
    }
}

$lateCount = [Math]::Min(10, $Iterations)
$late = @($restSamples | Select-Object -Last $lateCount)
$sorted = @($late | ForEach-Object { [double]$_.working_set_mib } | Sort-Object)
$medianMib = [double]$sorted[[int][Math]::Floor($sorted.Count / 2)]
$lastMib = [double]$restSamples[-1].working_set_mib
$growthPct = if ($medianMib -gt 0) { ($lastMib - $medianMib) / $medianMib * 100.0 } else { 0.0 }
$plateau = $growthPct -le 10.0
$restOk = @($restSamples | Where-Object { $_.status_codes -ne '200,200,200' }).Count -eq 0
$mcpOk = @($mcpSamples | Where-Object { -not $_.pass }).Count -eq 0

$result = [ordered]@{
    commit = 'd4aae3e'
    date = '2026-12-01'
    rest_lifecycles = $Iterations
    requests_per_lifecycle = 3
    plateau_rule = 'last working set <= 110% of median of last 10 samples'
    median_last10_mib = [Math]::Round($medianMib, 2)
    last_mib = $lastMib
    growth_pct = [Math]::Round($growthPct, 2)
    plateau = $plateau
    rest_all_200 = $restOk
    mcp_sessions = $mcpRounds
    mcp_all_pass = $mcpOk
    rest_samples = @($restSamples)
    mcp_samples = @($mcpSamples)
}

if ($OutJson) {
    $parent = Split-Path -Parent $OutJson
    if ($parent -and -not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    $result | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $OutJson -Encoding UTF8
}

Write-Host ("SOAK_REST_LIFECYCLES={0} median_last10_mib={1:N2} last_mib={2:N2} growth_pct={3:N2} plateau={4} all_200={5}" -f `
    $Iterations, $medianMib, $lastMib, $growthPct, $plateau, $restOk)
Write-Host ("SOAK_MCP_SESSIONS={0} all_pass={1}" -f $mcpRounds, $mcpOk)

if (-not $plateau -or -not $restOk -or -not $mcpOk) { exit 1 }
exit 0
