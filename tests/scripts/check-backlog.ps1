# Checks the structure of backlog.md and backlog-closed.md.
#   pwsh tests/scripts/check-backlog.ps1            check only
#   pwsh tests/scripts/check-backlog.ps1 -FixTally  also rewrite the Tally line from the real counts
param([switch]$FixTally)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$open = Join-Path $root 'backlog.md'
$closed = Join-Path $root 'backlog-closed.md'
$errors = New-Object System.Collections.Generic.List[string]
function Fail([string]$m) { $script:errors.Add($m) }

# Reads one file and returns its rows as objects tagged with the section they sit in.
function Read-Rows([string]$path) {
    $rows = @(); $section = ''
    $n = 0
    foreach ($line in Get-Content -LiteralPath $path -Encoding UTF8) {
        $n++
        if ($line -match '^##\s') {
            if ($line -match 'On Hold') { $section = 'OnHold' }
            elseif ($line -match 'Open') { $section = 'Open' }
            elseif ($line -match 'Closed') { $section = 'Closed' }
            else { $section = '' }
            continue
        }
        if ($line -notmatch '^\|\s*\d+\s*\|') { continue }
        $cells = $line.Split('|')
        if ($cells.Count -ne 6) { Fail "$(Split-Path $path -Leaf):$n row must have exactly 4 cells (no '|' inside text)"; continue }
        $rows += [pscustomobject]@{
            File = (Split-Path $path -Leaf); Line = $n; Section = $section
            Number = [int]$cells[1].Trim(); Desc = $cells[2].Trim(); Status = $cells[3].Trim(); Build = $cells[4].Trim()
        }
    }
    return $rows
}

if (-not (Test-Path $open)) { Fail 'backlog.md is missing' }
if (-not (Test-Path $closed)) { Fail 'backlog-closed.md is missing' }
if ($errors.Count -gt 0) { $errors | ForEach-Object { Write-Host "FAIL: $_" }; exit 1 }

$all = @(Read-Rows $open) + @(Read-Rows $closed)

# Section order and where each group lives.
$headings = @(Get-Content -LiteralPath $open -Encoding UTF8 | Where-Object { $_ -match '^##\s' })
if ($headings.Count -ne 2 -or $headings[0] -notmatch 'Open' -or $headings[1] -notmatch 'On Hold') { Fail 'backlog.md must have exactly "## Open" then "## On Hold"' }
if (@(Get-Content -LiteralPath $closed -Encoding UTF8 | Where-Object { $_ -match '^##\s.*Closed' }).Count -ne 1) { Fail 'backlog-closed.md must have one "## Closed" heading' }

foreach ($r in $all) {
    $where = "$($r.File):$($r.Line) #$($r.Number)"
    $expected = @{ Open = 'Open'; OnHold = 'On Hold'; Closed = 'Closed' }[$r.Section]
    if (-not $expected) { Fail "$where is outside a group"; continue }
    if ($r.Status -notmatch "$expected$") { Fail "$where status '$($r.Status)' does not match its group ($expected)" }
    if ($r.Section -eq 'Open' -and $r.File -ne 'backlog.md') { Fail "$where Open rows belong in backlog.md" }
    if ($r.Section -eq 'Closed' -and $r.File -ne 'backlog-closed.md') { Fail "$where Closed rows belong in backlog-closed.md" }
    if ($r.Section -ne 'Closed' -and $r.File -eq 'backlog-closed.md') { Fail "$where only Closed rows belong in backlog-closed.md" }
    if ($r.Desc -notmatch '^\*\*\[[^\]]+\][^*]*\*\*') { Fail "$where description must start with a bold **[area] Title.**" }
}

# Numbers are unique across both files.
$all | Group-Object Number | Where-Object { $_.Count -gt 1 } | ForEach-Object { Fail "issue number $($_.Name) appears $($_.Count) times" }

# On Hold and Closed run highest number first.
foreach ($sec in 'OnHold', 'Closed') {
    $nums = @($all | Where-Object { $_.Section -eq $sec } | ForEach-Object { $_.Number })
    for ($i = 1; $i -lt $nums.Count; $i++) {
        if ($nums[$i] -ge $nums[$i - 1]) { Fail "$sec is not highest-number-first near #$($nums[$i])"; break }
    }
}

# Tally line.
$counts = @{
    Open = @($all | Where-Object Section -eq 'Open').Count
    OnHold = @($all | Where-Object Section -eq 'OnHold').Count
    Closed = @($all | Where-Object Section -eq 'Closed').Count
}
$total = $counts.Open + $counts.OnHold + $counts.Closed
$tally = "**Tally (updated $(Get-Date -Format 'yyyy-MM-dd')): Open $($counts.Open) · On Hold $($counts.OnHold) · Closed $($counts.Closed) · Total $total**"
$text = Get-Content -LiteralPath $open -Raw -Encoding UTF8
$m = [regex]::Match($text, '\*\*Tally \(updated [0-9-]+\): Open (\d+) · On Hold (\d+) · Closed (\d+) · Total (\d+)\*\*')
if (-not $m.Success) { Fail 'Tally line is missing from backlog.md' }
else {
    $same = ([int]$m.Groups[1].Value -eq $counts.Open) -and ([int]$m.Groups[2].Value -eq $counts.OnHold) -and ([int]$m.Groups[3].Value -eq $counts.Closed) -and ([int]$m.Groups[4].Value -eq $total)
    if (-not $same) {
        if ($FixTally) {
            $text = $text.Replace($m.Value, $tally)
            [System.IO.File]::WriteAllText($open, $text, (New-Object System.Text.UTF8Encoding($false)))
            Write-Host "Tally rewritten: Open $($counts.Open), On Hold $($counts.OnHold), Closed $($counts.Closed)"
        } else { Fail "Tally says $($m.Value) but the rows count Open $($counts.Open), On Hold $($counts.OnHold), Closed $($counts.Closed). Run with -FixTally." }
    }
}

if ($errors.Count -gt 0) { $errors | ForEach-Object { Write-Host "FAIL: $_" }; exit 1 }
Write-Host "PASS: backlog ok (Open $($counts.Open), On Hold $($counts.OnHold), Closed $($counts.Closed))"
