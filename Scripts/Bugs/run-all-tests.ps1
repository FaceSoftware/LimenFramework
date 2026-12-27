param(
    [string]$EngineRoot = "C:\Program Files\Epic Games\UE_5.8",
    [string]$HostRoot = "C:\Repos\LimenTestHost",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

# Hard safety guard: never mirror into or build HollowMile
$ResolvedHost = [System.IO.Path]::GetFullPath($HostRoot).TrimEnd('\')
if ($ResolvedHost -like "C:\Repos\HollowMile*") {
    Write-Host "Error: Refusing to target HollowMile ($ResolvedHost)." -ForegroundColor Red
    exit 1
}

$TopLevel = (git rev-parse --show-toplevel 2>$null)
if ($LASTEXITCODE -ne 0 -or -not $TopLevel) {
    Write-Host "Error: Run this script from inside LimenFrameworkPlugins." -ForegroundColor Red
    exit 1
}
$RepoRoot      = ($TopLevel.Trim() -replace '/', '\')
$HostUProject  = Join-Path $ResolvedHost "LimenTestHost.uproject"
$HostPluginDir = Join-Path $ResolvedHost "Plugins\LimenFramework"
$BuildBat      = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
$EditorCmd     = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$AllPlugins    = @("Limen", "LimenCore", "LimenFMOD", "LimenInteraction", "LimenOnline", "LimenProceduralGeneration")

if (-not (Test-Path -LiteralPath $HostUProject)) { Write-Host "Error: Missing $HostUProject" -ForegroundColor Red; exit 1 }
if (-not (Test-Path -LiteralPath $EditorCmd))    { Write-Host "Error: Missing $EditorCmd" -ForegroundColor Red; exit 1 }

# 1. Optional sync + incremental build (skip if you haven't edited C++ since the last build)
if (-not $SkipBuild) {
    if (-not (Test-Path -LiteralPath $BuildBat)) { Write-Host "Error: Missing $BuildBat" -ForegroundColor Red; exit 1 }

    foreach ($P in $AllPlugins) {
        $Src = Join-Path $RepoRoot $P
        $Dst = Join-Path $HostPluginDir $P
        if (-not (Test-Path -LiteralPath $Src)) { continue }
        robocopy $Src $Dst /MIR /XD Binaries Intermediate Saved .git .vs /NFL /NDL /NJH /NJS /NC /NS /NP | Out-Null
        if ($LASTEXITCODE -ge 8) {
            Write-Host "Error: robocopy failed for '$P' (exit $LASTEXITCODE)." -ForegroundColor Red
            exit 1
        }
    }

    Write-Host "Building LimenTestHostEditor..." -ForegroundColor Cyan
    $PrevEAP = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        & $BuildBat LimenTestHostEditor Win64 Development "-Project=$HostUProject" "-WaitMutex" "-NoHotReloadFromIDE"
        $BuildExit = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $PrevEAP
    }
    if ($BuildExit -ne 0) {
        Write-Host "Error: Build failed (exit $BuildExit)." -ForegroundColor Red
        exit $BuildExit
    }
}

# 2. Discover all IMPLEMENT_*_AUTOMATION_TEST and DEFINE_SPEC tests across all 6 plugins
$Regex = '(?:IMPLEMENT_(?:SIMPLE|COMPLEX|CUSTOM_SIMPLE|CUSTOM_COMPLEX)_AUTOMATION_TEST|(?:BEGIN_)?DEFINE_SPEC)\s*\(\s*\w+\s*,\s*"([^"]+)"'
$NormalTests  = New-Object System.Collections.Generic.List[string]
$NoAudioTests = New-Object System.Collections.Generic.List[string]
$Seen         = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)

foreach ($P in $AllPlugins) {
    $PluginDir = Join-Path $RepoRoot $P
    if (-not (Test-Path -LiteralPath $PluginDir)) { continue }

    Get-ChildItem -LiteralPath $PluginDir -Recurse -Filter "*.cpp" -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match '\\Tests\\' } |
            ForEach-Object {
                $Text = [System.IO.File]::ReadAllText($_.FullName)
                foreach ($M in [regex]::Matches($Text, $Regex)) {
                    $Name = $M.Groups[1].Value
                    if (-not $Name -or -not $Seen.Add($Name)) { continue }
                    if ($Name -match '(^|\.)NoAudio(\.|$)') {
                        $NoAudioTests.Add($Name)
                    } else {
                        $NormalTests.Add($Name)
                    }
                }
            }
}

if ($NormalTests.Count -eq 0 -and $NoAudioTests.Count -eq 0) {
    Write-Host "Error: No automation tests found." -ForegroundColor Red
    exit 1
}

Write-Host "Discovered $($NormalTests.Count) standard test(s) and $($NoAudioTests.Count) NoAudio test(s)." -ForegroundColor Cyan

function Build-FilterBatches([string[]]$TestNames, [int]$MaxChars = 8000) {
    $Filters = New-Object System.Collections.Generic.List[string]
    $Current = New-Object System.Collections.Generic.List[string]
    $Len = 0
    foreach ($Name in $TestNames) {
        $AddLen = $Name.Length + 1
        if ($Current.Count -gt 0 -and ($Len + $AddLen) -gt $MaxChars) {
            $Filters.Add(($Current -join '+'))
            $Current.Clear()
            $Len = 0
        }
        $Current.Add($Name)
        $Len += $AddLen
    }
    if ($Current.Count -gt 0) { $Filters.Add(($Current -join '+')) }
    return @($Filters)
}

$Script:TotalPassed   = 0
$Script:TotalWarnings = 0
$Script:TotalFailed   = 0
$Script:FailedList    = New-Object System.Collections.Generic.List[PSCustomObject]

function Invoke-TestPass([string]$PassName, [string[]]$TestNames, [string[]]$ExtraArgs) {
    if ($TestNames.Count -eq 0) { return }

    $Batches = @(Build-FilterBatches -TestNames $TestNames)
    for ($i = 0; $i -lt $Batches.Count; $i++) {
        $BatchTag  = if ($Batches.Count -gt 1) { "$PassName-$($i + 1)" } else { $PassName }
        $ReportDir = Join-Path $RepoRoot "Scripts\Bugs\logs\reports\AllPlugins\$BatchTag"
        if (Test-Path -LiteralPath $ReportDir) { Remove-Item -LiteralPath $ReportDir -Recurse -Force }
        New-Item -ItemType Directory -Path $ReportDir -Force | Out-Null

        Write-Host "`nRunning $BatchTag pass..." -ForegroundColor Yellow
        $PrevEAP = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        try {
            & $EditorCmd $HostUProject -unattended -nop4 -nosplash -NullRHI @ExtraArgs `
                "-ExecCmds=Automation RunTests $($Batches[$i]); Quit" `
                "-TestExit=Automation Test Queue Empty" `
                "-ReportExportPath=$ReportDir" `
                -log 2>&1 | Out-Null
        } finally {
            $ErrorActionPreference = $PrevEAP
        }

        $ReportFile = Join-Path $ReportDir "index.json"
        if (-not (Test-Path -LiteralPath $ReportFile)) {
            Write-Host "Error: Report index.json missing for $BatchTag ($ReportDir)." -ForegroundColor Red
            $Script:TotalFailed++
            continue
        }

        $Report = Get-Content -LiteralPath $ReportFile -Raw | ConvertFrom-Json
        $Script:TotalPassed   += [int]$Report.succeeded
        $Script:TotalWarnings += [int]$Report.succeededWithWarnings
        $Script:TotalFailed   += [int]$Report.failed

        foreach ($T in @($Report.tests | Where-Object { $_.state -eq "Fail" })) {
            $Errors = @($T.entries | Where-Object { $_.event -and $_.event.type -eq "Error" } | ForEach-Object {
                $Loc = if ($_.filename) { " ($($_.filename):$($_.lineNumber))" } else { "" }
                "$($_.event.message)$Loc"
            })
            $Script:FailedList.Add([PSCustomObject]@{
                Pass   = $BatchTag
                Test   = $T.fullTestPath
                Errors = $Errors
            })
        }
    }
}

Invoke-TestPass -PassName "Standard" -TestNames $NormalTests.ToArray()  -ExtraArgs @()
Invoke-TestPass -PassName "NoAudio"  -TestNames $NoAudioTests.ToArray() -ExtraArgs @("-nosound")

Write-Host "`n================================================================" -ForegroundColor Cyan
Write-Host ("TOTAL  Passed: {0} | Passed w/ Warnings: {1} | Failed: {2}" -f $Script:TotalPassed, $Script:TotalWarnings, $Script:TotalFailed) -ForegroundColor $(if ($Script:TotalFailed -eq 0) { "Green" } else { "Red" })
Write-Host "================================================================" -ForegroundColor Cyan

if ($Script:FailedList.Count -gt 0) {
    foreach ($F in $Script:FailedList) {
        Write-Host "`n[$($F.Pass)] FAIL: $($F.Test)" -ForegroundColor Red
        foreach ($Err in ($F.Errors | Select-Object -First 8)) {
            Write-Host "  - $Err" -ForegroundColor DarkRed
        }
    }
    exit 1
}

exit 0