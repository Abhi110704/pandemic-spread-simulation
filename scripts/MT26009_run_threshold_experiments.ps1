
param(
    [int]$N = 500,
    [int]$Days = 10000,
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
$OutputRoot = Join-Path $ProjectRoot "results\PartE\Threshold_Experiment_$Timestamp"
$RawDir = Join-Path $OutputRoot "raw"
$LogDir = Join-Path $OutputRoot "logs"

New-Item -ItemType Directory -Force -Path $RawDir, $LogDir | Out-Null

# Only new parameter values are run.
# Existing beta 0.04, 0.08 and 0.12 data will be reused.
# Existing baseline beta 0.08, vaccination 0.0 will also be reused.

$Experiments = @(
    [pscustomobject]@{ Type="Beta"; Name="Beta_0.02"; Beta="0.02"; Vaccinated="0" },
    [pscustomobject]@{ Type="Beta"; Name="Beta_0.06"; Beta="0.06"; Vaccinated="0" },
    [pscustomobject]@{ Type="Beta"; Name="Beta_0.10"; Beta="0.10"; Vaccinated="0" },

    [pscustomobject]@{ Type="Vaccination"; Name="Vaccination_0.20"; Beta="0.08"; Vaccinated="0.20" },
    [pscustomobject]@{ Type="Vaccination"; Name="Vaccination_0.40"; Beta="0.08"; Vaccinated="0.40" },
    [pscustomobject]@{ Type="Vaccination"; Name="Vaccination_0.60"; Beta="0.08"; Vaccinated="0.60" },
    [pscustomobject]@{ Type="Vaccination"; Name="Vaccination_0.80"; Beta="0.08"; Vaccinated="0.80" }
)

$Manifest = [System.Collections.Generic.List[object]]::new()
$Completed = 0
$Failed = 0
$Extinct = 0
$Censored = 0

$TotalRuns = $Experiments.Count * $SeedCount

Write-Host "`nCONTROLLED PART E THRESHOLD EXPERIMENTS" -ForegroundColor Cyan
Write-Host "Grid: $N x $N"
Write-Host "Maximum days: $Days"
Write-Host "Seeds per setting: $SeedCount"
Write-Host "New runs: $TotalRuns"
Write-Host "Output: $OutputRoot"

foreach ($Experiment in $Experiments) {

    Write-Host "`nExperiment: $($Experiment.Name)" -ForegroundColor Yellow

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
            "--mask", "1",
            "--lockdown", "1",
            "--lockdown-on", "0.02",
            "--lockdown-off", "0.005",
            "--seed", "$Seed",
            "--output", $CsvPath
        )

        & $Exe @Arguments *> $LogPath
        $ExitCode = $LASTEXITCODE

        $ActualDays = $null
        $FinalS = $null
        $FinalI = $null
        $FinalR = $null
        $FinalD = $null
        $Status = "FAILED"

        if (Test-Path $LogPath) {
            $LogText = Get-Content $LogPath -Raw

            $m = [regex]::Match($LogText, 'Days simulated:\s*(\d+)')
            if ($m.Success) { $ActualDays = [int]$m.Groups[1].Value }

            $m = [regex]::Match($LogText, 'Final S:\s*(\d+)')
            if ($m.Success) { $FinalS = [int64]$m.Groups[1].Value }

            $m = [regex]::Match($LogText, 'Final I:\s*(\d+)')
            if ($m.Success) { $FinalI = [int64]$m.Groups[1].Value }

            $m = [regex]::Match($LogText, 'Final R:\s*(\d+)')
            if ($m.Success) { $FinalR = [int64]$m.Groups[1].Value }

            $m = [regex]::Match($LogText, 'Final D:\s*(\d+)')
            if ($m.Success) { $FinalD = [int64]$m.Groups[1].Value }
        }

        if ($ExitCode -eq 0 -and
            (Test-Path $CsvPath) -and
            $null -ne $ActualDays -and
            $null -ne $FinalI) {

            if ($FinalI -eq 0) {
                $Status = "EXTINCT"
                $Extinct++
            }
            elseif ($ActualDays -ge $Days) {
                $Status = "CENSORED_AT_MAX_DAYS"
                $Censored++
            }
            else {
                $Status = "INCOMPLETE"
            }

            if ($Status -ne "INCOMPLETE") {
                $Completed++
            }
            else {
                $Failed++
            }
        }
        else {
            $Failed++
        }

        $Manifest.Add([PSCustomObject]@{
            Type = $Experiment.Type
            Setting = $Experiment.Name
            N = $N
            MaxDays = $Days
            ActualDays = $ActualDays
            Seed = $Seed
            Beta = $Experiment.Beta
            Vaccinated = $Experiment.Vaccinated
            Mask = 1
            Lockdown = 1
            FinalS = $FinalS
            FinalI = $FinalI
            FinalR = $FinalR
            FinalD = $FinalD
            ExitCode = $ExitCode
            Status = $Status
            CSV = $CsvPath
            Log = $LogPath
        })

        Write-Host "[$($Completed + $Failed)/$TotalRuns] $RunName : $Status"
    }
}

$ManifestPath = Join-Path $OutputRoot "MT26009_E_threshold_manifest.csv"

$Manifest |
    Export-Csv $ManifestPath -NoTypeInformation

Write-Host "`nTHRESHOLD EXPERIMENT SUMMARY" -ForegroundColor Cyan
Write-Host "Total runs: $TotalRuns"
Write-Host "Completed: $Completed"
Write-Host "Natural extinction: $Extinct"
Write-Host "Censored at maximum days: $Censored"
Write-Host "Failed/incomplete: $Failed"
Write-Host "Manifest: $ManifestPath"

if ($Failed -gt 0) {
    throw "Some experiments failed. Inspect their logs."
}
