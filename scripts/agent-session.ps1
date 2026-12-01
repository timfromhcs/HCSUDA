#Requires -Version 7.2
param(
    [ValidateSet('windows-tests', 'windows-cpu-only', 'windows-validation', 'windows-release', 'linux-cpu')]
    [string]$Profile = 'windows-tests',
    [ValidateRange(1, 86400)][int]$MaxSessionSeconds = 1800,
    [ValidateRange(1, 20)][int]$MaxIterations = 3,
    [ValidateRange(1, 86400)][int]$CommandTimeoutSeconds = 600,
    [ValidateRange(1, 120)][int]$HeartbeatSeconds = 120,
    [switch]$ExitWhenIdle
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$logDir = Join-Path $repo 'logs'
New-Item -ItemType Directory -Force $logDir | Out-Null
$statusPath = Join-Path $logDir "agent-session-$Profile.json"
$stopPath = Join-Path $logDir 'limitless-loop.stop'
$session = [guid]::NewGuid().ToString('N')
$events = Join-Path $logDir 'agent-session-events.jsonl'
$resume = 'docs/agent-scratchpad/SESSION.md'
$started = [DateTimeOffset]::UtcNow
$deadline = $started.AddSeconds($MaxSessionSeconds)
$lastCheckpoint = $started
$active = $null
$lock = $null
$exitCode = 0
$state = [ordered]@{
    sessionId = $session
    profile = $Profile
    workItem = $resume
    branch = ''
    commit = ''
    state = 'idle'
    buildStatus = 'pending'
    processId = $null
    lastAction = 'Session opened'
    nextAction = 'Check source changes'
    blocker = ''
    lastSuccessfulCommit = ''
    lastSuccessfulFingerprint = ''
}

function Write-Checkpoint {
    $script:lastCheckpoint = [DateTimeOffset]::UtcNow
    $state.timestamp = $script:lastCheckpoint.ToString('o')
    $json = $state | ConvertTo-Json -Compress
    $temporary = "$statusPath.$session.tmp"
    [IO.File]::WriteAllText($temporary, "$json`n")
    [IO.File]::Move($temporary, $statusPath, $true)
    Add-Content -LiteralPath $events -Value $json -Encoding utf8
}

function Get-SourceFingerprint {
    $paths = @('CMakeLists.txt', 'CMakePresets.json', 'cmake', 'include', 'src', 'shaders',
               'tools', 'ui', 'tests', 'installer', 'README.md', 'LICENSE', 'NOTICE',
               'THIRD_PARTY_NOTICES.md')
    $changed = @(git -c core.quotepath=false ls-files --modified --others --exclude-standard -- @paths)
    if ($LASTEXITCODE -ne 0) { throw 'git ls-files failed' }
    $staged = @(git -c core.quotepath=false diff --cached --name-only -- @paths)
    if ($LASTEXITCODE -ne 0) { throw 'git diff failed' }
    $tree = @(git ls-tree HEAD -- @paths)
    if ($LASTEXITCODE -ne 0) { throw 'git ls-tree failed' }
    $entries = foreach ($path in ($changed + $staged | Sort-Object -Unique -CaseSensitive)) {
        $file = Join-Path $repo $path
        $hash = if (Test-Path -LiteralPath $file -PathType Leaf) {
            (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
        } else { 'deleted' }
        "$hash $path"
    }
    $bytes = [Text.Encoding]::UTF8.GetBytes(($tree + $entries -join "`n"))
    return [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
}

try {
    # Share the legacy build lock and preserve its stop-file contract.
    $lock = [IO.File]::Open((Join-Path $logDir 'limitless-loop.lock'), 'OpenOrCreate', 'Write', 'None')
    Push-Location $repo
    try {
        if (Test-Path -LiteralPath $statusPath) {
            $previous = Get-Content -LiteralPath $statusPath -Raw | ConvertFrom-Json
            $state.lastSuccessfulCommit = $previous.lastSuccessfulCommit
            $state.lastSuccessfulFingerprint = $previous.lastSuccessfulFingerprint
        }
        $state.branch = git branch --show-current
        if ($LASTEXITCODE -ne 0) { throw 'git branch failed' }
        $state.commit = git rev-parse HEAD
        if ($LASTEXITCODE -ne 0) { throw 'git rev-parse failed' }
        Write-Checkpoint

        $failures = 0
        $iterations = 0
        $retryAfter = $started
        while ($iterations -lt $MaxIterations -and [DateTimeOffset]::UtcNow -lt $deadline) {
            if (Test-Path -LiteralPath $stopPath) { break }
            $state.commit = git rev-parse HEAD
            if ($LASTEXITCODE -ne 0) { throw 'git rev-parse failed' }
            $fingerprint = Get-SourceFingerprint
            $now = [DateTimeOffset]::UtcNow
            $current = $fingerprint -eq $state.lastSuccessfulFingerprint
            if ($current -or $now -lt $retryAfter) {
                if ($current -and $ExitWhenIdle) { break }
                if (($now - $lastCheckpoint).TotalSeconds -ge $HeartbeatSeconds) { Write-Checkpoint }
                Start-Sleep -Seconds 1
                continue
            }

            $iterations++
            $state.state = 'running'
            $state.blocker = ''
            $steps = @(
                @{ Name = 'configure'; Exe = 'cmake'; Args = @('--preset', $Profile) },
                @{ Name = 'build'; Exe = 'cmake'; Args = @('--build', '--preset', $Profile, '--parallel', '4') },
                @{ Name = 'test'; Exe = 'ctest'; Args = @('--preset', $Profile, '--output-on-failure') }
            )
            foreach ($step in $steps) {
                if ((Test-Path -LiteralPath $stopPath) -or [DateTimeOffset]::UtcNow -ge $deadline) {
                    $state.blocker = 'Stop file or session deadline'
                    break
                }
                $stepLog = Join-Path $logDir "agent-$session-$iterations-$($step.Name)"
                $startOptions = @{
                    FilePath = $step.Exe
                    ArgumentList = $step.Args
                    PassThru = $true
                    RedirectStandardOutput = "$stepLog.out.log"
                    RedirectStandardError = "$stepLog.err.log"
                }
                if ($IsWindows) { $startOptions.WindowStyle = 'Hidden' }
                $active = Start-Process @startOptions
                $state.processId = $active.Id
                $state.buildStatus = $step.Name
                $state.nextAction = "Wait for $($step.Name)"
                Write-Checkpoint
                $commandDeadline = [DateTimeOffset]::UtcNow.AddSeconds($CommandTimeoutSeconds)
                while (-not $active.HasExited) {
                    $now = [DateTimeOffset]::UtcNow
                    if ((Test-Path -LiteralPath $stopPath) -or $now -ge $deadline -or $now -ge $commandDeadline) {
                        $state.blocker = "$($step.Name) stopped by deadline or stop file"
                        if (-not $active.HasExited) { $active.Kill($true) }
                        break
                    }
                    if (($now - $lastCheckpoint).TotalSeconds -ge $HeartbeatSeconds) { Write-Checkpoint }
                    [void]$active.WaitForExit(1000)
                }
                $active.WaitForExit()
                if (-not $state.blocker -and $active.ExitCode -ne 0) {
                    $state.blocker = "$($step.Name) exit $($active.ExitCode)"
                }
                $state.processId = $null
                $active.Dispose()
                $active = $null
                if ($state.blocker) { break }
                $state.lastAction = "$($step.Name) passed"
            }

            if ($state.blocker) {
                $failures++
                $exitCode = 1
                $state.state = 'blocked'
                $state.buildStatus = 'incomplete'
                $retryAfter = [DateTimeOffset]::UtcNow.AddSeconds([Math]::Min(60, [Math]::Pow(2, $failures)))
                $state.nextAction = 'Retry after backoff'
            } else {
                $state.commit = git rev-parse HEAD
                if ($LASTEXITCODE -ne 0) { throw 'git rev-parse failed' }
                if ((Get-SourceFingerprint) -eq $fingerprint) {
                    $state.lastSuccessfulCommit = $state.commit
                    $state.lastSuccessfulFingerprint = $fingerprint
                }
                $failures = 0
                $exitCode = 0
                $state.state = 'idle'
                $state.buildStatus = 'passed'
                $state.nextAction = 'Check source changes'
            }
            Write-Checkpoint
        }
    } finally {
        Pop-Location
    }
} catch {
    $state.blocker = $_.Exception.Message
    $exitCode = 1
    Write-Error -Message $state.blocker -ErrorAction Continue
} finally {
    if ($active) {
        if (-not $active.HasExited) { $active.Kill($true) }
        $active.Dispose()
    }
    if ($lock) {
        try {
            $state.processId = $null
            $state.state = 'stopped'
            $state.nextAction = "Resume from $resume"
            Write-Checkpoint
        } finally {
            $lock.Dispose()
        }
    }
}
exit $exitCode
