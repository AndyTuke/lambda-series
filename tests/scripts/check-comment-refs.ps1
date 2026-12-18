# No backlog issue numbers in source comments. Put "ref-ok" in the comment for a
# legitimate "#N" (for example a link to an upstream issue).
param([switch]$Quiet)
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$bad = @()
Get-ChildItem -Path $root -Recurse -File -Include *.h, *.hpp, *.cc, *.cpp, *.mm, *.nitro, *.sksl |
    Where-Object { $_.FullName -notmatch '[\\/](third_party|build|out|\.git)[\\/]' } |
    ForEach-Object {
        $n = 0
        foreach ($line in Get-Content -LiteralPath $_.FullName) {
            $n++
            if ($line -match '//.*#\d+' -and $line -notmatch 'ref-ok') { $bad += "$($_.FullName):$n  $($line.Trim())" }
        }
    }
if ($bad.Count -gt 0) { $bad | ForEach-Object { Write-Host "FAIL: $_" }; exit 1 }
if (-not $Quiet) { Write-Host 'PASS: no backlog numbers in source comments' }
