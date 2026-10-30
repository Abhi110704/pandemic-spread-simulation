param(
    [int]$N = 500,
    [int]$Days = 2000,
    [int]$SeedStart = 42,
    [int]$SeedCount = 10
)

$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Exe = Join-Path $ProjectRoot "build\Release\MT26009_Assignment3.exe"

if (!(Test-Path $Exe)) {
    throw "Executable not found: $Exe"
}

$Timestamp = Get-Date -Format "yyyyMMdd_HHmmss"
$OutputRoot = Join-Path $ProjectRoot "results\PartE\Experiment_$Timestamp"
$RawDir = Join-Path $OutputRoot "raw"
$LogDir = Join-Path $OutputRoot "logs"

New-Item -ItemType Directory -Force $RawDir | Out-Null
New-Item -ItemType Directory -Force $LogDir | Out-Null

$Experiments = @(
    [pscustomobject]@{
        Name="Baseline"; Beta="0.08"; Vaccinated="0"; Mask="1"; Lockdown="1"
    },
    [pscustomobject]@{
        Name="LowBeta"; Beta="0.04"; Vaccinated="0"; Mask="1"; Lockdown="1"
    },
    [pscustomobject]@{
        Name="HighBeta"; Beta="0.12"; Vaccinated="0"; Mask="1"; Lockdown="1"
    },
    [pscustomobject]@{
        Name="Vaccination"; Beta="0.08"; Vaccinated="0.3"; Mask="1"; Lockdown="1"
    },
    [pscustomobject]@{
        Name="Masks"; Beta="0.08"; Vaccinated="0"; Mask="0.5"; Lockdown="1"
    },
    [pscustomobject]@{
        Name="Lockdown"; Beta="0.08"; Vaccinated="0"; Mask="1"; Lockdown="0.3"
    },
    [pscustomobject]@{
        Name="Combined"; Beta="0.08"; Vaccinated="0.3"; Mask="0.5"; Lockdown="0.3"
    }
)

$Manifest = [System.Collections.Generic.List[object]]::new()
$TotalRuns = $Experiments.Count * $SeedCount
$Completed = 0
$Failed = 0

Write-Host "`nPART E EPIDEMIOLOGY EXPERIMENTS" -ForegroundColor Cyan
Write-Host "Grid: $N x $N"
Write-Host "Days: $Days"
Write-Host "Seeds per setting: $SeedCount"
Write-Host "Total runs: $TotalRuns"
Write-Host "Output: $OutputRoot`n"

foreach ($Experiment in $Experiments) {
    Write-Host "`nSetting: $($Experiment.Name)" -ForegroundColor Yellow

    for ($i = 0; $i -lt $SeedCount; $i++) {
        $Seed = $SeedStart + $i
        $RunName = "MT26009_E_$($Experiment.Name)_seed$Seed"

        $CsvPath = Join-Path $RawDir "$RunName.csv"
        $LogPath = Join-Path $LogDir "$RunName.log"

        $Arguments = @(
            "--N", "$N",
            "--days", "$Days",
            "--infected", "10",
            "--beta", $Experiment.Beta,
            "--vaccinated", $Experiment.Vaccinated,
            "--mask", $Experiment.Mask,
            "--lockdown", $Experiment.Lockdown,
            "--lockdown-on", "0.02",
            "--lockdown-off", "0.005",
            "--seed", "$Seed",
            "--output", $CsvPath
        )

        & $Exe @Arguments *> $LogPath
        $ExitCode = $LASTEXITCODE

        $Status = "SUCCESS"

        if ($ExitCode -ne 0 -or !(Test-Path $CsvPath)) {
            $Status = "FAILED"
            $Failed++
        }
        else {
            $Completed++
        }

        $Manifest.Add([pscustomobject]@{
            Setting = $Experiment.Name
            N = $N
            MaxDays = $Days
            ActualDays = if (Test-Path $LogPath) {
                $logText = Get-Content $LogPath -Raw
                $match = [regex]::Match($logText, 'Days simulated:\s*(\d+)')
                if ($match.Success) { [int]$match.Groups[1].Value } else { $null }
            } else { $null }
            Seed = $Seed
            Beta = $Experiment.Beta
            Vaccinated = $Experiment.Vaccinated
            Mask = $Experiment.Mask
            Lockdown = $Experiment.Lockdown
            LockdownOn = "0.02"
            LockdownOff = "0.005"
            CSV = $CsvPath
            Log = $LogPath
            ExitCode = $ExitCode
            Status = $Status
        })

        Write-Host "  [$Completed/$TotalRuns completed] $RunName : $Status"
    }
}

$ManifestPath = Join-Path $OutputRoot "MT26009_E_manifest.csv"
$Manifest | Export-Csv -Path $ManifestPath -NoTypeInformation

Write-Host "`nPART E EXPERIMENT SUMMARY" -ForegroundColor Cyan
Write-Host "Total: $TotalRuns"
Write-Host "Successful: $Completed"
Write-Host "Failed: $Failed"
Write-Host "Manifest: $ManifestPath"
Write-Host "Raw CSV files: $RawDir"

if ($Failed -gt 0) {
    throw "Some experiments failed. Inspect the corresponding log files."
}
