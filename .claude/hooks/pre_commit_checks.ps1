# PreToolUse hook for `git commit`: run the fast static checks and block the commit (exit 2)
# when one fails. Only runs the checks relevant to the files this commit will contain.
$ErrorActionPreference = 'Continue'
$root = $env:CLAUDE_PROJECT_DIR
if (-not $root) { exit 0 }
Set-Location $root

$cmd = ''
try { $cmd = ([Console]::In.ReadToEnd() | ConvertFrom-Json).tool_input.command } catch { }
if (-not $cmd) { $cmd = '' }

$changed = @(git status --porcelain 2>$null | ForEach-Object { $_.Substring(3).Trim('"') -replace '^.* -> ', '' })
if ($changed.Count -eq 0) { exit 0 }

$everything = $cmd -match 'add\s+(-A|--all|\.)(\s|$)' -or $cmd -match 'commit\s+(.*\s)?-[a-zA-Z]*a'
$staged = @(git diff --cached --name-only 2>$null)
$scope = if ($everything) { $changed } else { @($staged) + @($changed | Where-Object { $_ -and $cmd.Contains($_) }) }
$scope = @($scope | Select-Object -Unique)
if ($scope.Count -eq 0) { exit 0 }

$failures = @()
function Run-Check([string]$name, [string[]]$extra) {
    $out = & pwsh -NonInteractive -File "tests/scripts/$name" @extra 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { $script:failures += "$name failed:`n$out" }
}

if ($scope | Where-Object { $_ -match '\.(h|hpp|cc|cpp|mm)$' }) {
    Run-Check 'check-comment-refs.ps1' @('-Quiet')
    Run-Check 'check-boundaries.ps1' @()
}
if ($scope | Where-Object { $_ -match '^lambda-[^\\/]+[\\/]CMakeLists\.txt$' }) {
    Run-Check 'check-boundaries.ps1' @()
}
if ($scope | Where-Object { $_ -eq 'backlog.md' -or $_ -eq 'backlog-closed.md' }) {
    Run-Check 'check-backlog.ps1' @()
}

if ($failures.Count -gt 0) {
    [Console]::Error.WriteLine(($failures -join "`n"))
    exit 2   # exit 2 blocks the tool call and feeds stderr back to Claude
}
exit 0
