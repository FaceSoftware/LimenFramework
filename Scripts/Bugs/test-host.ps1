param(
    [Parameter(Mandatory = $true)][string]$Plugin,
    [Parameter(Mandatory = $true)][string]$Module,
    [string]$EngineRoot = "C:\Program Files\Epic Games\UE_5.8",
    [string]$HostRoot = "C:\Repos\LimenTestHost",
    [string]$TestFilter = "",
    [switch]$SkipTests,
    [switch]$RequireTests
)

$ErrorActionPreference = "Stop"

# Hard safety guard: never mirror into or build HollowMile
$ResolvedHost = [System.IO.Path]::GetFullPath($HostRoot).TrimEnd('\')
if ($ResolvedHost -like "C:\Repos\HollowMile*") {
    Write-Host "Error: Refusing to target HollowMile ($ResolvedHost) to protect uncommitted changes."
    exit 1
}

$HostUProject  = Join-Path $ResolvedHost "LimenTestHost.uproject"
$HostPluginDir = Join-Path $ResolvedHost "Plugins\LimenFramework"

$TopLevel = (git rev-parse --show-toplevel 2>$null)
if ($LASTEXITCODE -ne 0 -or -not $TopLevel) {
    Write-Host "Error: run from inside LimenFrameworkPlugins."
    exit 1
}
$RepoRoot = ($TopLevel.Trim() -replace '/', '\')

if (-not (Test-Path -LiteralPath $HostUProject)) {
    Write-Host "Error: LimenTestHost.uproject not found: $HostUProject"
    exit 1
}

$BuildBat  = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
$EditorCmd = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if (-not (Test-Path -LiteralPath $BuildBat)) { Write-Host "Error: Build.bat not found: $BuildBat"; exit 1 }
if (-not $SkipTests -and -not (Test-Path -LiteralPath $EditorCmd)) { Write-Host "Error: UnrealEditor-Cmd.exe not found: $EditorCmd"; exit 1 }

# 1. Mirror plugins into LimenTestHost (keeps Binaries/Intermediate/Saved warm)
$AllPlugins = @("Limen", "LimenCore", "LimenFMOD", "LimenInteraction", "LimenOnline", "LimenProceduralGeneration")
foreach ($P in $AllPlugins) {
    $Src = Join-Path $RepoRoot $P
    $Dst = Join-Path $HostPluginDir $P
    if (-not (Test-Path -LiteralPath $Src)) { continue }
    robocopy $Src $Dst /MIR /XD Binaries Intermediate Saved .git .vs /NFL /NDL /NJH /NJS /NC /NS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) {
        Write-Host "Error: robocopy failed for plugin '$P' (exit $LASTEXITCODE)."
        exit 1
    }
}

# 2. Build LimenTestHostEditor
Write-Host "Building LimenTestHostEditor for $Plugin/$Module..."
& $BuildBat LimenTestHostEditor Win64 Development "-Project=$HostUProject" "-WaitMutex" "-NoHotReloadFromIDE" 2>&1 |
        ForEach-Object { "$_" }
if ($LASTEXITCODE -ne 0) {
    Write-Host "Error: LimenTestHostEditor build failed (exit $LASTEXITCODE)."
    exit $LASTEXITCODE
}

if ($SkipTests) {
    Write-Host "Build PASSED (tests skipped)."
    exit 0
}

# 3. Collect IMPLEMENT_*_AUTOMATION_TEST names under Private/Tests if no filter given
$TestsDir = Join-Path $RepoRoot "$Plugin\Source\$Module\Private\Tests"
$FilterToRun = $TestFilter
if ([string]::IsNullOrWhiteSpace($FilterToRun) -and (Test-Path -LiteralPath $TestsDir)) {
    $Regex = 'IMPLEMENT_(?:SIMPLE|COMPLEX|CUSTOM_SIMPLE|CUSTOM_COMPLEX)_AUTOMATION_TEST\s*\(\s*\w+\s*,\s*"([^"]+)"'
    $FoundNames = New-Object System.Collections.Generic.List[string]
    Get-ChildItem -LiteralPath $TestsDir -Recurse -Include *.cpp, *.h | ForEach-Object {
        $Text = Get-Content -LiteralPath $_.FullName -Raw
        foreach ($M in [regex]::Matches($Text, $Regex)) {
            $Name = $M.Groups[1].Value
            if ($Name -and -not $FoundNames.Contains($Name)) {
                $FoundNames.Add($Name)
            }
        }
    }
    if ($FoundNames.Count -gt 0) {
        $FilterToRun = ($FoundNames -join '+')
    }
}

if ([string]::IsNullOrWhiteSpace($FilterToRun)) {
    if ($RequireTests) {
        Write-Host "Error: No automation tests found under $TestsDir (pass -TestFilter if using a spec/custom macro)."
        exit 1
    }
    Write-Host "Build PASSED (no IMPLEMENT_*_AUTOMATION_TEST entries found in $TestsDir; skipping test run)."
    exit 0
}

# 4. Run headless automation tests
$ReportDir = Join-Path $RepoRoot "Scripts\Bugs\logs\reports\$Plugin-$Module"
if (Test-Path -LiteralPath $ReportDir) { Remove-Item -LiteralPath $ReportDir -Recurse -Force }
New-Item -ItemType Directory -Path $ReportDir -Force | Out-Null

Write-Host "Running automation tests for $Plugin/$Module..."
& $EditorCmd $HostUProject -unattended -nop4 -nosplash -NullRHI `
    "-ExecCmds=Automation RunTests $FilterToRun; Quit" `
    "-TestExit=Automation Test Queue Empty" `
    "-ReportExportPath=$ReportDir" `
    -log 2>&1 | Out-Null

$ReportFile = Join-Path $ReportDir "index.json"
if (-not (Test-Path -LiteralPath $ReportFile)) {
    Write-Host "Error: Automation report index.json was not generated under $ReportDir."
    exit 1
}

$Report = Get-Content -LiteralPath $ReportFile -Raw | ConvertFrom-Json
$Failed = [int]($Report.failed)
$Succeeded = [int]($Report.succeeded) + [int]($Report.succeededWithWarnings)
$TotalRun = $Succeeded + $Failed

if ($TotalRun -eq 0) {
    Write-Host "Error: 0 automation tests executed for filter '$FilterToRun'."
    exit 1
}

if ($Failed -gt 0) {
    Write-Host "TEST FAILED: $Failed failed, $Succeeded passed ($Plugin/$Module)."
    foreach ($T in @($Report.tests | Where-Object { $_.state -eq "Fail" })) {
        Write-Host "TEST FAILED: $($T.fullTestPath)"
        foreach ($E in @($T.entries | Where-Object { $_.event -and $_.event.type -eq "Error" } | Select-Object -First 5)) {
            Write-Host "Error: $($E.event.message)"
        }
    }
    exit 1
}

Write-Host "TESTS PASSED: $Succeeded/$TotalRun passed ($Plugin/$Module)."
exit 0