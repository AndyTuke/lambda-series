# core/ and adapters/ stay JUCE-free (JUCE only goes in plugin/), and nothing
# outside third_party/ may name a upstream-reserved product word in a plugin name.
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$bad = @()
foreach ($dir in 'core', 'adapters') {
    Get-ChildItem -Path (Join-Path $root $dir) -Recurse -File -Include *.h, *.hpp, *.cc, *.cpp -ErrorAction SilentlyContinue |
        ForEach-Object {
            $n = 0
            foreach ($line in Get-Content -LiteralPath $_.FullName) {
                $n++
                if ($line -match '#\s*include\s*[<"]juce' -or $line -match '\bjuce::') { $bad += "$($_.FullName):${n}  JUCE used outside plugin/" }
            }
        }
}
# Plugin-facing names must not use the upstream brand.
$names = Select-String -Path (Join-Path $root 'plugin\CMakeLists.txt') -Pattern '(PRODUCT_NAME|BUNDLE_ID|CLAP_ID)\s+"?[^\r\n]*(mutable|plaits|rings|elements|clouds|braids|warps|tides|marbles|stages|streams|peaks|veils|frames|ripples|branches|grids|edges)' -CaseSensitive:$false
foreach ($h in $names) { $bad += "$($h.Path):$($h.LineNumber)  product/plugin/bundle id uses an upstream name: $($h.Line.Trim())" }
if ($bad.Count -gt 0) { $bad | ForEach-Object { Write-Host "FAIL: $_" }; exit 1 }
Write-Host 'PASS: boundaries and naming ok'
