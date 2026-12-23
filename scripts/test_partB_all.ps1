# Author: Abhiyanshu Anand
# Part B equivalence check: sequential vs thread-per-day vs thread pool.
$ErrorActionPreference = "Stop"
$exe = ".\build\Release\pandemic_simulation.exe"
New-Item -ItemType Directory -Force results | Out-Null
& $exe --N 50 --days 20 --infected 10 --seed 42 --fixed-days --output results\seq_partB.csv
& $exe --N 50 --days 20 --infected 10 --seed 42 --chunks 7 --thread-per-day --fixed-days --output results\thread_per_day_partB.csv
foreach ($t in 1,2,3,4,7,8,16) {
    foreach ($strategy in "row-strips","square-blocks","interleaved-rows") {
        & $exe --N 50 --days 20 --infected 10 --seed 42 --threads $t --chunks 7 --parallel --strategy $strategy --fixed-days --output "results\pool_T${t}_${strategy}.csv"
    }
}
$reference = Import-Csv results\seq_partB.csv
$files = Get-ChildItem results\*partB.csv
$files += Get-ChildItem results\pool_T*.csv
$failed = @()
foreach ($file in $files) {
    $candidate = Import-Csv $file.FullName
    $diff = Compare-Object $reference $candidate -Property day,S,I,R,V,D,'beta eff',checksum
    if ($diff) { $failed += $file.Name; Write-Host "FAIL $($file.Name)" -ForegroundColor Red }
    else { Write-Host "PASS $($file.Name)" -ForegroundColor Green }
}
if ($failed.Count) { throw "CSV mismatch: $($failed -join ', ')" }
Write-Host "All Part B CSV comparisons passed."
