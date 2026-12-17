# lambda-core and the module code in every lambda-<module> folder stay JUCE-free (JUCE
# only goes in lambda-shell and in each product's plugin.cc), and no plugin name,
# bundle id or CLAP id may use an upstream product name (folders and source files may).
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$bad = @()
$dirs = Get-ChildItem -Path $root -Directory -Filter 'lambda-*' | Where-Object { $_.Name -ne 'lambda-shell' }
foreach ($dir in $dirs) {
    Get-ChildItem -Path $dir.FullName -Recurse -File -Include *.h, *.hpp, *.cc, *.cpp -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -ne 'plugin.cc' } |
        ForEach-Object {
            $n = 0
            foreach ($line in Get-Content -LiteralPath $_.FullName) {
                $n++
                if ($line -match '#\s*include\s*[<"]juce' -or $line -match '\bjuce::') { $bad += "$($_.FullName):${n}  JUCE used outside lambda-shell and plugin.cc" }
            }
        }
}
# Plugin-facing names must not use the upstream brand.
$files = Get-ChildItem -Path $root -Directory -Filter 'lambda-*' | ForEach-Object { Join-Path $_.FullName 'CMakeLists.txt' } | Where-Object { Test-Path $_ }
$names = Select-String -Path $files -Pattern '(PRODUCT_NAME|BUNDLE_ID|CLAP_ID)\s+"?[^\r\n]*(mutable|plaits|rings|elements|clouds|braids|warps|tides|marbles|stages|streams|peaks|veils|frames|ripples|branches|grids|edges)' -CaseSensitive:$false
foreach ($h in $names) { $bad += "$($h.Path):$($h.LineNumber)  product/plugin/bundle id uses an upstream name: $($h.Line.Trim())" }
if ($bad.Count -gt 0) { $bad | ForEach-Object { Write-Host "FAIL: $_" }; exit 1 }
Write-Host 'PASS: boundaries and naming ok'
