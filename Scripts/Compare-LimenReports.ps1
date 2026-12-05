param(
    [Parameter(Mandatory = $true)][string]$ReferenceReport,
    [Parameter(Mandatory = $true)][string]$Report
)

$ErrorActionPreference = 'Stop'
function Read-AutomationReport([string]$Path) {
    $FullPath = (Resolve-Path -LiteralPath $Path).Path
    $Data = [System.IO.File]::ReadAllText($FullPath) | ConvertFrom-Json
    if (-not $Data.tests) { throw "Report has no test inventory: $FullPath" }
    return $Data
}
$Reference = Read-AutomationReport $ReferenceReport
$Current = Read-AutomationReport $Report
$ReferenceNames = @($Reference.tests | ForEach-Object { $_.fullTestPath } | Sort-Object -Unique)
$CurrentNames = @($Current.tests | ForEach-Object { $_.fullTestPath } | Sort-Object -Unique)
Write-Host "Reference: $($ReferenceNames.Count) registered; current: $($CurrentNames.Count) registered."
$Differences = @(Compare-Object -ReferenceObject $ReferenceNames -DifferenceObject $CurrentNames)
if ($Differences.Count -eq 0) { Write-Host 'Test inventories match.' }
foreach ($Difference in $Differences) {
    $Location = if ($Difference.SideIndicator -eq '<=') { 'Reference only' } else { 'Current only' }
    Write-Host "$Location : $($Difference.InputObject)"
}
Write-Host "Current results: clean=$($Current.succeeded), warning=$($Current.succeededWithWarnings), failed=$($Current.failed), notRun=$($Current.notRun)."
if ($Current.failed -ne 0 -or $Current.notRun -ne 0 -or $Current.inProcess -ne 0 -or $Current.succeededWithWarnings -ne 0) {
    throw 'The current report is not clean.'
}
if ($Differences.Count -ne 0) { throw 'Test inventories differ.' }