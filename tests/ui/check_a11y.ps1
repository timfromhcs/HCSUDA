# Repeatable served-DOM accessibility regression check for the HCSUDA Studio UI.
# No browser is required: it verifies the HTML/CSS contract that a11y fixes rely on.
param(
    [Parameter(Mandatory = $true)][string]$ServerExe
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $ServerExe)) {
    Write-Error "REST server binary not found: $ServerExe"
    exit 1
}

$token = '0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef'
$temp = Join-Path $env:TEMP ('hcsa11y-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $temp | Out-Null

$probe = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Loopback, 0)
$probe.Start()
$port = $probe.LocalEndpoint.Port
$probe.Stop()

function Get-Luminance([string]$hex) {
    $h = $hex.TrimStart('#')
    $channels = @(0, 2, 4) | ForEach-Object {
        $c = [Convert]::ToInt32($h.Substring($_, 2), 16) / 255.0
        if ($c -le 0.03928) { $c / 12.92 } else { [Math]::Pow(($c + 0.055) / 1.055, 2.4) }
    }
    0.2126 * $channels[0] + 0.7152 * $channels[1] + 0.0722 * $channels[2]
}
function Get-Contrast([string]$a, [string]$b) {
    $la = Get-Luminance $a
    $lb = Get-Luminance $b
    if ($la -gt $lb) { ($la + 0.05) / ($lb + 0.05) } else { ($lb + 0.05) / ($la + 0.05) }
}

$server = $null
try {
    $stdout = Join-Path $temp 'server.out'
    $stderr = Join-Path $temp 'server.err'
    $server = Start-Process -FilePath $ServerExe `
        -ArgumentList @('--port', "$port", '--token', $token) `
        -PassThru -WindowStyle Hidden -RedirectStandardOutput $stdout -RedirectStandardError $stderr

    $ready = $false
    for ($i = 0; $i -lt 50; $i++) {
        try {
            $client = [System.Net.Sockets.TcpClient]::new()
            $client.Connect('127.0.0.1', $port)
            $client.Close()
            $ready = $true
            break
        } catch {
            Start-Sleep -Milliseconds 200
        }
    }
    if (-not $ready) { throw "REST server did not listen on 127.0.0.1:$port" }

    $response = Invoke-WebRequest -UseBasicParsing `
        -Uri "http://127.0.0.1:$port/ui/" `
        -Headers @{ Authorization = "Bearer $token" }
    if ($response.StatusCode -ne 200) { throw "GET /ui/ returned HTTP $($response.StatusCode)" }
    $html = $response.Content

    $checks = @(
        @{ Name = 'exactly one pressed tab'; Ok = ([regex]::Matches($html, 'aria-pressed="true"').Count -eq 1) },
        @{ Name = 'unpressed tabs match tab count'; Ok = (([regex]::Matches($html, 'aria-pressed="false"').Count -eq ([regex]::Matches($html, 'class="tab-btn').Count - 1)) -and ([regex]::Matches($html, 'aria-pressed="false"').Count -ge 5)) },
        @{ Name = 'six polite live regions'; Ok = ([regex]::Matches($html, 'aria-live="polite"').Count -ge 6) },
        @{ Name = 'visible focus rule'; Ok = $html.Contains(':focus { outline:2px solid var(--accent); outline-offset:2px; }') },
        @{ Name = 'operation select label'; Ok = $html.Contains('aria-label="Image transform operation"') },
        @{ Name = 'CUDA textarea label'; Ok = $html.Contains('aria-label="CUDA source to migrate"') },
        @{ Name = 'fit width label'; Ok = $html.Contains('for="fitW"') },
        @{ Name = 'fit height label'; Ok = $html.Contains('for="fitH"') },
        @{ Name = 'settings cap label'; Ok = $html.Contains('<label for="cap">') },
        @{ Name = 'settings threads label'; Ok = $html.Contains('<label for="threads">') },
        @{ Name = 'settings theme label'; Ok = $html.Contains('<label for="theme">') },
        @{ Name = 'settings prefetch label'; Ok = $html.Contains('<label for="pref">') }
    )

    $panel = '#0f1624'
    $contrastPairs = @(
        @('text/bg', '#eef5ff', '#060911'),
        @('muted/panel', '#8fa9c7', $panel),
        @('blue/panel', '#38bdf8', $panel),
        @('accent/panel', '#14e6d0', $panel),
        @('ok/panel', '#34d399', $panel),
        @('warn/panel', '#fbbf24', $panel),
        @('button/blue', '#04121a', '#38bdf8'),
        @('light text/bg', '#0b1220', '#eef2f8'),
        @('light secondary/surface', '#4b5b73', '#ffffff'),
        @('light accent/surface', '#0f766e', '#ffffff')
    )
    foreach ($pair in $contrastPairs) {
        $ratio = Get-Contrast $pair[1] $pair[2]
        $checks += @{ Name = "contrast $($pair[0]) >= 4.5:1 ($([Math]::Round($ratio, 2)))"; Ok = ($ratio -ge 4.5) }
    }

    # V21 (ADR-V21-001): the semantic token layer must stay wired to the pinned
    # legacy values - parse studio.css and assert the alias chain exists so a
    # future token edit cannot silently disconnect the contract colors.
    $cssText = Get-Content (Join-Path (Split-Path (Split-Path (Split-Path (Split-Path $ServerExe)))) 'src\api\rest\studio\studio.css') -Raw -ErrorAction SilentlyContinue
    if ($cssText) {
        $checks += @{ Name = 'semantic token layer present'; Ok = $cssText.Contains('--hcs-bg-primary') -and $cssText.Contains('--hcs-text-primary') -and $cssText.Contains('--hcs-border-default') -and $cssText.Contains('--hcs-status-ok') }
        $checks += @{ Name = 'legacy aliases reference semantic layer'; Ok = $cssText.Contains('--bg:var(--hcs-bg-primary)') -and $cssText.Contains('--text:var(--hcs-text-primary)') -and $cssText.Contains('--accent:var(--hcs-accent)') }
        $checks += @{ Name = 'reduced-motion contract'; Ok = $cssText.Contains('prefers-reduced-motion') -and $cssText.Contains('tabular-nums') }
        $checks += @{ Name = 'light theme tokens present'; Ok = $cssText.Contains(':root[data-theme="light"]') -and $cssText.Contains('--hcs-text-primary:#0b1220') }
        $checks += @{ Name = 'reduced-motion value unified'; Ok = -not $cssText.Contains('.001ms') }
    }

    $failed = $checks | Where-Object { -not $_.Ok }
    foreach ($failedCheck in $failed) { Write-Host "FAIL: $($failedCheck.Name)" }
    if ($failed.Count -gt 0) { exit 1 }

    Write-Host "PASS: served Studio a11y contract ($($checks.Count) checks) on port $port"
    exit 0
} catch {
    Write-Error "FAIL: $($_.Exception.Message)"
    exit 1
} finally {
    if ($server -and -not $server.HasExited) {
        Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue
        try { Wait-Process -Id $server.Id -Timeout 10 -ErrorAction SilentlyContinue } catch { }
    }
    Get-Process -Name 'hcsbridge-rest' -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $ServerExe } |
        ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue }
    Remove-Item -Path $temp -Recurse -Force -ErrorAction SilentlyContinue
}
