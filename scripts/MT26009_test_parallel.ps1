<#
Author: Abhiyanshu Anand
Roll Number: MT26009
Project: CSE600 Assignment 3
Description: Compares sequential CSV output with parallel output for
             required thread counts and all three grid strategies.
#>

param(
    [string]$Executable = ".\build\Release\MT26009_Assignment3.exe",
    [string]$OutputDirectory = ".\results\MT26009_parallel_validation"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $Executable)) {
    throw "Executable not found: $Executable. Build the project first."
}

New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null

$common = @(
    "--N", "100",
    "--days", "30",
    "--infected", "20",
    "--seed", "42",
    "--fixed-days"
)

$sequentialCsv = Join-Path $OutputDirectory "MT26009_sequential.csv"
& $Executable @common "--output" $sequentialCsv
if ($LASTEXITCODE -ne 0) { throw "Sequential baseline failed." }
$baselineHash = (Get-FileHash -Algorithm SHA256 $sequentialCsv).Hash

$threadCounts = @(1, 2, 3, 4, 7, 8, 16)
$strategies = @("row-strips", "square-blocks", "interleaved-rows")
$passed = 0
$failed = 0

foreach ($strategy in $strategies) {
    foreach ($threads in $threadCounts) {
        $chunks = [Math]::Max(1, 3 * $threads)
        $csv = Join-Path $OutputDirectory ("MT26009_{0}_T{1}_C{2}.csv" -f $strategy, $threads, $chunks)

        & $Executable @common `
            "--parallel" `
            "--threads" $threads `
            "--chunks" $chunks `
            "--strategy" $strategy `
            "--output" $csv

        if ($LASTEXITCODE -ne 0) {
            $failed++
            Write-Host "[FAIL] $strategy T=$threads C=$chunks (program error)" -ForegroundColor Red
            continue
        }

        $actualHash = (Get-FileHash -Algorithm SHA256 $csv).Hash
        if ($actualHash -eq $baselineHash) {
            $passed++
            Write-Host "[PASS] $strategy T=$threads C=$chunks" -ForegroundColor Green
        } else {
            $failed++
            Write-Host "[FAIL] $strategy T=$threads C=$chunks (CSV differs)" -ForegroundColor Red
        }
    }
}

Write-Host "`nParallel validation: $passed passed, $failed failed."
if ($failed -gt 0) { exit 1 }
exit 0
