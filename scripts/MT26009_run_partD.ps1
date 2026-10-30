<#
Author: Abhiyanshu Anand
Roll Number: MT26009
CSE600 Assignment 3 - Part D reproducible performance experiments.
Run from the project root after building Release.
#>
[CmdletBinding()]
param(
    [ValidateSet('D1','D2','D3','D4','D5','ALL')]
    [string]$Experiment = 'D1',
    [ValidateRange(1,1000)]
    [int]$Repetitions = 5,
    [ValidateRange(1,100000)]
    [int]$N = 1000,
    [ValidateRange(1,100000)]
    [int]$Days = 200,
    [int]$PhysicalCores = 0,
    [switch]$SmokeTest
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2.0

$script:Repetitions = $Repetitions
$script:exe = Join-Path (Get-Location) 'build\Release\MT26009_Assignment3.exe'
if (-not (Test-Path -LiteralPath $script:exe -PathType Leaf)) {
    throw "Executable not found: $script:exe. Build Release first."
}
$script:root = Join-Path (Get-Location) 'results\PartD'
New-Item -ItemType Directory -Force -Path $script:root | Out-Null
$script:rawPath = Join-Path $script:root 'MT26009_PartD_raw.csv'
$script:summaryPath = Join-Path $script:root 'MT26009_PartD_summary.csv'
$script:raw = [System.Collections.Generic.List[object]]::new()

$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$logical = [int]$cpu.NumberOfLogicalProcessors
if ($PhysicalCores -le 0) { $PhysicalCores = [int]$cpu.NumberOfCores }
$ramGB = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 2)
$os = (Get-CimInstance Win32_OperatingSystem).Caption
$hardware = [pscustomobject]@{
    CPU = $cpu.Name.Trim(); PhysicalCores = $PhysicalCores; LogicalCores = $logical
    RAM_GB = $ramGB; OS = $os; Compiler = 'MSVC (CMake / Visual Studio)'; Build = 'Release'
}
$hardware | Format-List | Out-Host
$hardware | ConvertTo-Json | Set-Content -Encoding UTF8 (Join-Path $script:root 'MT26009_PartD_hardware.json')
Write-Host "Experiment=$Experiment | Repetitions=$script:Repetitions | Executable=$script:exe" -ForegroundColor Yellow

function Invoke-MT26009Simulation {
    param([string]$Label, [string[]]$CliArguments, [string]$TimingKind = 'SimulationLoop')
    Write-Host "  Starting $Label" -ForegroundColor DarkGray
    $timer = [Diagnostics.Stopwatch]::StartNew()
    $captured = & $script:exe @CliArguments 2>&1
    $exitCode = $LASTEXITCODE
    $timer.Stop()
    $output = ($captured | Out-String)
    if ($exitCode -ne 0) { throw "Run failed ($Label), exit=$exitCode`n$output" }
    if ($TimingKind -eq 'SimulationLoop') {
        $match = [regex]::Match($output, 'Simulation loop duration \(seconds\):\s*([0-9.eE+-]+)')
        if (-not $match.Success) { throw "Simulation-loop timing missing ($Label). Program output:`n$output" }
        $seconds = [double]::Parse($match.Groups[1].Value, [Globalization.CultureInfo]::InvariantCulture)
    } else { $seconds = $timer.Elapsed.TotalSeconds }
    return [pscustomobject]@{ Seconds = $seconds; Output = $output }
}

function Add-MT26009Measurement {
    param([string]$ExperimentName, [string]$Configuration, [int]$Rep, [double]$Seconds, [string]$Metric)
    $script:raw.Add([pscustomobject]@{
        Experiment=$ExperimentName; Configuration=$Configuration; Repetition=$Rep
        Seconds=[math]::Round($Seconds,6); Metric=$Metric
    })
    Write-Host ("{0} | {1} | repetition {2}/{3} | {4:N4} sec" -f $ExperimentName,$Configuration,$Rep,$script:Repetitions,$Seconds) -ForegroundColor Green
}

function Invoke-MT26009Repeated {
    param([string]$ExperimentName, [string]$Configuration, [string[]]$CliArguments, [string]$TimingKind = 'SimulationLoop')
    if ($script:Repetitions -lt 1) { throw 'Repetitions must be at least 1; refusing to silently skip the benchmark.' }
    for ($rep = 1; $rep -le $script:Repetitions; $rep++) {
        Write-Host "  Repetition ${rep}/${script:Repetitions}: $Configuration"
        $runArguments = @($CliArguments) + @('--output', (Join-Path $script:root 'MT26009_benchmark_daily.csv'))
        $measurement = Invoke-MT26009Simulation $Configuration $runArguments $TimingKind
        Add-MT26009Measurement $ExperimentName $Configuration $rep $measurement.Seconds $TimingKind
    }
}

function Get-MT26009PowersOfTwo {
    param([int]$Maximum)
    $values = [System.Collections.Generic.List[int]]::new()
    $value = 1
    while ($value -le $Maximum) { $values.Add($value); $value *= 2 }
    return ,($values.ToArray())
}

$selectedParts = if ($Experiment -eq 'ALL') { @('D1','D2','D3','D4','D5') } else { @($Experiment) }
foreach ($part in $selectedParts) {
    Write-Host "`n========== $part ==========" -ForegroundColor Cyan
    switch ($part) {
        'D1' {
            $gridN = 4000; $gridDays = 200
            if ($SmokeTest) { $gridN = 80; $gridDays = 10; $threadCounts = @(1,2,4) }
            else { $threadCounts = Get-MT26009PowersOfTwo (2 * $logical) }
            Write-Host "D1 configurations: $($threadCounts -join ', ') | N=$gridN | days=$gridDays"
            foreach ($threadCount in $threadCounts) {
                $configuration = "N${gridN}_T${threadCount}"
                if ($threadCount -eq 1) {
                    $cli = @('--N',"$gridN",'--days',"$gridDays",'--fixed-days','--seed','42')
                } else {
                    $cli = @('--N',"$gridN",'--days',"$gridDays",'--fixed-days','--seed','42','--parallel','--threads',"$threadCount",'--chunks',"$([math]::Max(1,4*$threadCount))")
                }
                Invoke-MT26009Repeated 'D1_StrongScaling' $configuration $cli
            }
        }
        'D2' {
            $threadCounts = Get-MT26009PowersOfTwo $PhysicalCores
            foreach ($threadCount in $threadCounts) {
                $grid = [int][math]::Round(1000 * [math]::Sqrt($threadCount))
                $configuration = "N${grid}_T${threadCount}_cellsPerThread_$([math]::Round(($grid*$grid)/$threadCount))"
                if ($threadCount -eq 1) { $cli=@('--N',"$grid",'--days',"$Days",'--fixed-days','--seed','42') }
                else { $cli=@('--N',"$grid",'--days',"$Days",'--fixed-days','--seed','42','--parallel','--threads',"$threadCount",'--chunks',"$(4*$threadCount)") }
                Invoke-MT26009Repeated 'D2_WeakScaling' $configuration $cli
            }
        }
        'D3' {
            $threadCount=$PhysicalCores
            foreach ($factor in @(1,2,4,8,16,32,64)) { foreach ($strategy in @('row-strips','square-blocks','interleaved-rows')) {
                $chunks=$threadCount*$factor; $configuration="N${N}_T${threadCount}_C${chunks}_${strategy}"
                $cli=@('--N',"$N",'--days',"$Days",'--fixed-days','--seed','42','--parallel','--threads',"$threadCount",'--chunks',"$chunks",'--strategy',$strategy)
                Invoke-MT26009Repeated 'D3_ChunkAndDistribution' $configuration $cli
            } }
            foreach ($grid in @(50,100,250,500,1000)) { foreach ($mode in @('sequential','thread-per-day','thread-pool')) {
                $configuration="N${grid}_${mode}_T${threadCount}"
                if ($mode -eq 'sequential') { $cli=@('--N',"$grid",'--days',"$Days",'--fixed-days','--seed','42') }
                elseif ($mode -eq 'thread-per-day') { $cli=@('--N',"$grid",'--days',"$Days",'--fixed-days','--seed','42','--thread-per-day','--chunks',"$(4*$threadCount)") }
                else { $cli=@('--N',"$grid",'--days',"$Days",'--fixed-days','--seed','42','--parallel','--threads',"$threadCount",'--chunks',"$(4*$threadCount)") }
                Invoke-MT26009Repeated 'D3_ThreadCreationVsPool' $configuration $cli
            } }
        }
        'D4' {
            $processorCount=$PhysicalCores; $pairs=[System.Collections.Generic.List[object]]::new()
            for ($runCount=1; $runCount -le $processorCount; $runCount++) { if (($processorCount % $runCount) -eq 0) { $pairs.Add([pscustomobject]@{R=$runCount;T=[int]($processorCount/$runCount)}) } }
            foreach ($pair in $pairs) { $configuration="R$($pair.R)_T$($pair.T)_P${processorCount}"
                for ($rep=1; $rep -le $script:Repetitions; $rep++) {
                    $out=Join-Path $script:root "MT26009_D4_${configuration}_rep${rep}.csv"
                    $cli=@('--N',"$N",'--days',"$Days",'--seed','42','--sweep','--sweep-beta','0.08','--sweep-vaccinated','0','--sweep-seeds','32','--sweep-concurrency',"$($pair.R)",'--sweep-run-threads',"$($pair.T)",'--sweep-run-chunks',"$(4*$pair.T)",'--sweep-output',$out)
                    $measurement=Invoke-MT26009Simulation $configuration $cli 'WallClock'
                    Add-MT26009Measurement 'D4_WithinVsAcrossRuns' $configuration $rep $measurement.Seconds 'WallClock'
                }
            }
        }
        'D5' {
            $latencies=@(0,50,100,250); $intervals=@(5,20); $queues=@(1,2,4)
            $base=@('--N',"$N",'--days',"$Days",'--fixed-days','--seed','42')
            Invoke-MT26009Repeated 'D5_IO' 'NoSnapshots' $base 'WallClock'
            foreach ($interval in $intervals) { foreach ($latency in $latencies) {
                $configuration="blocking_K${interval}_lat${latency}"; $prefix=Join-Path $script:root "snap_${configuration}"
                $cli=@($base)+@('--snapshot-every',"$interval",'--snapshot-mode','blocking','--io-latency',"$latency",'--snapshot-prefix',$prefix)
                Invoke-MT26009Repeated 'D5_IO' $configuration $cli 'WallClock'
                foreach ($queue in $queues) {
                    $configuration="async_K${interval}_lat${latency}_Q${queue}"; $prefix=Join-Path $script:root "snap_${configuration}"
                    $cli=@($base)+@('--snapshot-every',"$interval",'--snapshot-mode','async','--io-latency',"$latency",'--max-pending',"$queue",'--snapshot-prefix',$prefix)
                    Invoke-MT26009Repeated 'D5_IO' $configuration $cli 'WallClock'
                }
            } }
        }
    }
}

if ($script:raw.Count -eq 0) { throw "No benchmark measurements were recorded for $Experiment. Aborting instead of writing empty result files." }
$script:raw | Export-Csv -NoTypeInformation -Path $script:rawPath
$summary = $script:raw | Group-Object Experiment,Configuration | ForEach-Object {
    $values=@($_.Group | ForEach-Object {[double]$_.Seconds} | Sort-Object)
    $count=$values.Count; $median=if ($count%2) {$values[[int]($count/2)]} else {($values[$count/2-1]+$values[$count/2])/2}
    $mean=($values | Measure-Object -Average).Average; $sd=0.0
    if ($count -gt 1) { $sum=0.0; foreach($value in $values){$sum += [math]::Pow(($value-$mean),2)}; $sd=[math]::Sqrt($sum/($count-1)) }
    [pscustomobject]@{Experiment=$_.Group[0].Experiment;Configuration=$_.Group[0].Configuration;Repetitions=$count;MedianSeconds=[math]::Round($median,6);MinSeconds=[math]::Round($values[0],6);MaxSeconds=[math]::Round($values[-1],6);StdDevSeconds=[math]::Round($sd,6);SpreadSeconds=[math]::Round(($values[-1]-$values[0]),6)}
}
$summary | Export-Csv -NoTypeInformation -Path $script:summaryPath
Write-Host "`nRecorded $($script:raw.Count) measurements." -ForegroundColor Green
Write-Host "Raw measurements: $script:rawPath" -ForegroundColor Green
Write-Host "Median/spread summary: $script:summaryPath" -ForegroundColor Green
Write-Host 'Hardware metadata: results\PartD\MT26009_PartD_hardware.json' -ForegroundColor Green
