
param(
    [string]$Folder = ".\results\PartE\Verified_Natural_Extinction"
)

$ErrorActionPreference = "Stop"

$ManifestPath = Join-Path $Folder "MT26009_E_verified_manifest.csv"

if (!(Test-Path $ManifestPath)) {
    throw "Verified manifest not found: $ManifestPath"
}

$Manifest = @(Import-Csv $ManifestPath)

if ($Manifest.Count -ne 70) {
    throw "Expected 70 runs, found $($Manifest.Count)."
}

$ExpectedSettings = @(
    "Baseline", "LowBeta", "HighBeta", "Vaccination",
    "Masks", "Lockdown", "Combined"
)

foreach ($setting in $ExpectedSettings) {
    $runs = @($Manifest | Where-Object Setting -eq $setting)

    if ($runs.Count -ne 10) {
        throw "$setting must contain exactly 10 runs."
    }

    if (@($runs | Select-Object -ExpandProperty Seed -Unique).Count -ne 10) {
        throw "$setting must contain 10 distinct seeds."
    }
}

function Get-Mean {
    param([double[]]$Values)
    return ($Values | Measure-Object -Average).Average
}

function Get-SampleSD {
    param([double[]]$Values)

    if ($Values.Count -lt 2) {
        throw "At least two observations are required."
    }

    $mean = Get-Mean $Values
    $sum = 0.0

    foreach ($value in $Values) {
        $sum += [math]::Pow(($value - $mean), 2)
    }

    return [math]::Sqrt($sum / ($Values.Count - 1))
}

$Metrics = @("S", "I", "R", "V", "D")
$Aggregate = [System.Collections.Generic.List[object]]::new()
$RunSummary = [System.Collections.Generic.List[object]]::new()

foreach ($Group in ($Manifest | Group-Object Setting)) {

    $Setting = $Group.Name
    $Runs = @($Group.Group)

    Write-Host "Processing $Setting..." -ForegroundColor Cyan

    $RunData = [System.Collections.Generic.List[object]]::new()
    $MaximumDay = 0

    foreach ($Run in $Runs) {

        if (!(Test-Path $Run.CSV)) {
            throw "Missing run CSV: $($Run.CSV)"
        }

        $Rows = @(Import-Csv $Run.CSV)

        if ($Rows.Count -lt 2) {
            throw "Insufficient rows: $($Run.CSV)"
        }

        if ([int]$Rows[-1].I -ne 0) {
            throw "Run has not reached extinction: $($Run.CSV)"
        }

        if ([int]$Rows[-1].day -ne [int]$Run.Days) {
            throw "Manifest duration mismatch: $($Run.CSV)"
        }

        for ($i = 0; $i -lt $Rows.Count; $i++) {

            if ([int]$Rows[$i].day -ne $i) {
                throw "Missing or unordered day in $($Run.CSV)"
            }

            $population = [int64]$Rows[$i].S +
                          [int64]$Rows[$i].I +
                          [int64]$Rows[$i].R +
                          [int64]$Rows[$i].V +
                          [int64]$Rows[$i].D

            if ($population -ne 250000) {
                throw "Population conservation failure: $($Run.CSV), day $i"
            }
        }

        if ([int]$Rows[-1].day -gt $MaximumDay) {
            $MaximumDay = [int]$Rows[-1].day
        }

        $RunData.Add([PSCustomObject]@{
            Seed = [int]$Run.Seed
            Rows = $Rows
            Final = $Rows[-1]
        })

        $PeakRow = $Rows |
            Sort-Object { [double]$_.I } -Descending |
            Select-Object -First 1

        $Final = $Rows[-1]

        $RunSummary.Add([PSCustomObject]@{
            Setting = $Setting
            Seed = [int]$Run.Seed
            Days = [int]$Final.day
            PeakInfected = [int64]$PeakRow.I
            PeakDay = [int]$PeakRow.day
            FinalS = [int64]$Final.S
            FinalI = [int64]$Final.I
            FinalR = [int64]$Final.R
            FinalV = [int64]$Final.V
            FinalD = [int64]$Final.D
            TotalEverInfected = [int64]$Final.I +
                                [int64]$Final.R +
                                [int64]$Final.D
        })
    }

    # Carry forward the final state after natural extinction.
    for ($Day = 0; $Day -le $MaximumDay; $Day++) {

        $Output = [ordered]@{
            Setting = $Setting
            Day = $Day
            SeedCount = $Runs.Count
        }

        foreach ($Metric in $Metrics) {

            $Values = [double[]]@(
                foreach ($Run in $RunData) {
                    if ($Day -lt $Run.Rows.Count) {
                        [double]$Run.Rows[$Day].$Metric
                    }
                    else {
                        [double]$Run.Final.$Metric
                    }
                }
            )

            $Output["${Metric}_Mean"] = Get-Mean $Values
            $Output["${Metric}_SD"] = Get-SampleSD $Values
        }

        $Aggregate.Add([PSCustomObject]$Output)
    }

    Write-Host "$Setting : 10 runs, maximum day $MaximumDay"
}

$AggregatePath = Join-Path $Folder "MT26009_E_daily_aggregate.csv"
$RunSummaryPath = Join-Path $Folder "MT26009_E_run_summary.csv"
$SettingPath = Join-Path $Folder "MT26009_E_setting_summary.csv"

$Aggregate | Export-Csv $AggregatePath -NoTypeInformation
$RunSummary | Export-Csv $RunSummaryPath -NoTypeInformation

$SettingSummary = foreach ($Group in ($RunSummary | Group-Object Setting)) {

    $Items = @($Group.Group)

    $Peaks = [double[]]@($Items | ForEach-Object { $_.PeakInfected })
    $PeakDays = [double[]]@($Items | ForEach-Object { $_.PeakDay })
    $Deaths = [double[]]@($Items | ForEach-Object { $_.FinalD })
    $EverInfected = [double[]]@($Items | ForEach-Object { $_.TotalEverInfected })
    $Durations = [double[]]@($Items | ForEach-Object { $_.Days })

    [PSCustomObject]@{
        Setting = $Group.Name
        Seeds = $Items.Count
        MeanPeakInfected = [math]::Round((Get-Mean $Peaks), 2)
        SDPeakInfected = [math]::Round((Get-SampleSD $Peaks), 2)
        MeanPeakDay = [math]::Round((Get-Mean $PeakDays), 2)
        MeanFinalDeaths = [math]::Round((Get-Mean $Deaths), 2)
        SDDeaths = [math]::Round((Get-SampleSD $Deaths), 2)
        MeanTotalEverInfected = [math]::Round((Get-Mean $EverInfected), 2)
        SDTotalEverInfected = [math]::Round((Get-SampleSD $EverInfected), 2)
        MeanDaysToExtinction = [math]::Round((Get-Mean $Durations), 2)
        SDDaysToExtinction = [math]::Round((Get-SampleSD $Durations), 2)
    }
}

$SettingSummary | Export-Csv $SettingPath -NoTypeInformation

Write-Host "`nNATURAL-EXTINCTION AGGREGATION COMPLETE" -ForegroundColor Green
Write-Host "Daily aggregate: $AggregatePath"
Write-Host "Run summary: $RunSummaryPath"
Write-Host "Setting summary: $SettingPath"

$SettingSummary | Format-Table -AutoSize
