$ErrorActionPreference = 'Stop'
$Runner = Join-Path $PSScriptRoot '..\Run-LimenTests.ps1'
$Project = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..\HollowMile.uproject')).Path
$Root = Split-Path -Parent $Project
$Fixture = Join-Path $PSScriptRoot 'Fake-LimenEditor.ps1'
$CreatedReports = @()
$CreatedProfiles = @()
$Checks = 0

function Assert-True([bool]$Condition, [string]$Message) {
    if (-not $Condition) { throw $Message }
    $script:Checks++
}

function Invoke-Case([string]$Suite, [string]$Mode = 'Success', [switch]$Render, [string]$RunId = '', [string]$TestCategory = 'All') {
    if (-not $RunId) { $RunId = [guid]::NewGuid().ToString('N') }
    $script:CreatedReports += (Join-Path $Root "Saved\Automation\Limen-$RunId")
    if ($Suite -eq 'WorldPersistence') { $script:CreatedProfiles += (Join-Path $Root "Intermediate\LimenAutomation\LimenWorld_$RunId") }
    $global:LimenRunnerFixtureMode = $Mode
    & $Runner -Editor $Fixture -Project $Project -Suite $Suite -RunId $RunId -Render:$Render -TestCategory $TestCategory -AdditionalArguments '-LimenRunnerFixture'
}

try {
    $Selections = @{
        Fast = 'Standard;RunTests ^Limen.'
        Smoke = 'Smoke;RunTests ^Limen.'
        Engine = 'Engine;RunTests ^Limen.'
        Product = 'Product;RunTests ^Limen.'
        Performance = 'Perf;RunTests ^LimenPerformance.'
        Stress = 'Stress;RunTests ^LimenStress.'
        Negative = 'Negative;RunTests ^Limen'
    }
    foreach ($Suite in $Selections.Keys) {
        Invoke-Case $Suite
        Assert-True ($global:LimenRunnerCapturedArguments -contains "-ExecCmds=Automation SetFilter $($Selections[$Suite])") "$Suite selects the intended category and anchored prefix"
        Assert-True ($global:LimenRunnerCapturedArguments -contains '-nosound') "$Suite is audio-independent"
    }
    foreach ($Suite in 'Audio', 'AudioPerformance', 'AudioStress') {
        Invoke-Case $Suite
        Assert-True ($global:LimenRunnerCapturedArguments -notcontains '-nosound') "$Suite keeps real audio enabled"
        Assert-True ($global:LimenRunnerCapturedArguments -contains "-ExecCmds=Automation SetFilter All;RunTests ^LimenIntegration.$Suite.") "$Suite is isolated"
    }
    foreach ($Suite in 'Rendered', 'RenderPerformance') {
        $Rejected = $false
        try { Invoke-Case $Suite } catch { $Rejected = $_.Exception.Message -like '*requires -Render*' }
        Assert-True $Rejected "$Suite rejects NullRHI"
        Invoke-Case $Suite -Render
        Assert-True ($global:LimenRunnerCapturedArguments -contains '-RenderOffscreen') "$Suite enables offscreen rendering"
    }
    $Id = [guid]::NewGuid().ToString('N')
    foreach ($Category in 'Product', 'Stress') {
        Invoke-Case 'Travel' -RunId $Id -TestCategory $Category
        Assert-True ($global:LimenRunnerCapturedArguments -contains "-ExecCmds=Automation SetFilter $Category;RunTests ^LimenIntegration.Travel.") "Travel selects only $Category"
        Assert-True ($global:LimenRunnerCapturedArguments -contains "-ReportExportPath=$(Join-Path $Root "Saved\Automation\Limen-$Id\Travel-$Category")") 'Mixed-category suites have distinct reports'
    }
    foreach ($Mode in 'Failed', 'Warning', 'NotRun', 'InProcess', 'Empty', 'LeafFailure', 'CountMismatch', 'ExitFailure', 'Missing') {
        $Rejected = $false
        try { Invoke-Case 'Fast' $Mode } catch {
            $Rejected = $_.Exception.Message -match 'Automation was not clean|Editor failed|Missing automation report'
        }
        Assert-True $Rejected "Rejects $Mode report/process"
    }
    foreach ($Workload in 'Correctness', 'Performance', 'Stress') {
        foreach ($Role in 'Server', 'Client') {
            $Id = [guid]::NewGuid().ToString('N')
            $CreatedReports += (Join-Path $Root "Saved\Automation\Limen-$Id")
            $global:LimenRunnerFixtureMode = 'Success'
            & $Runner -Editor $Fixture -Project $Project -Suite $Role -RunId $Id -NetworkWorkload $Workload -AdditionalArguments '-LimenRunnerFixture'
            $Prefix = 'LimenIntegration.Network.Inventory'
            if ($Workload -ne 'Correctness') { $Prefix = "LimenIntegration.Network.$Workload.Inventory" }
            Assert-True ($global:LimenRunnerCapturedArguments -contains "-ExecCmds=Automation SetFilter All;RunTests ^$Prefix.$Role") "$Workload $Role selects matching peer workload"
        }
    }
    $Id = [guid]::NewGuid().ToString('N')
    $global:LimenRunnerCapturedInvocations = @()
    Invoke-Case 'WorldPersistence' -RunId $Id
    Assert-True ($global:LimenRunnerCapturedInvocations.Count -eq 3) 'World persistence launches three separate processes'
    $Profile = Join-Path $Root "Intermediate\LimenAutomation\LimenWorld_$Id"
    $Index = 0
    foreach ($Stage in 'Write', 'Read', 'Delete') {
        $Arguments = $global:LimenRunnerCapturedInvocations[$Index++]
        Assert-True ($Arguments -contains "-UserDir=$Profile") 'World persistence shares only its isolated Intermediate profile'
        Assert-True ($Arguments -contains "-ExecCmds=Automation SetFilter All;RunTests ^LimenIntegration.Persistence.World.$Stage`$") "World persistence selects exactly $Stage"
    }
    $Rejected = $false
    try { Invoke-Case 'WorldPersistence' -RunId $Id } catch { $Rejected = $_.Exception.Message -like '*fresh disposable profile*' }
    Assert-True $Rejected 'World persistence refuses reusing an existing profile'
    $Id = [guid]::NewGuid().ToString('N')
    Invoke-Case 'Fast' -RunId $Id
    $Rejected = $false
    try { Invoke-Case 'Fast' -RunId $Id } catch { $Rejected = $_.Exception.Message -like '*Report already exists*' }
    Assert-True $Rejected 'Rejects stale reports'
    Write-Host "PASS runner: $Checks checks"
}
finally {
    foreach ($Path in ($CreatedReports | Select-Object -Unique)) {
        if (Test-Path -LiteralPath $Path) { Remove-Item -LiteralPath $Path -Recurse -Force }
    }
    foreach ($Path in ($CreatedProfiles | Select-Object -Unique)) {
        if (Test-Path -LiteralPath $Path) { Remove-Item -LiteralPath $Path -Recurse -Force }
    }
    Remove-Variable -Name LimenRunnerCapturedArguments, LimenRunnerCapturedInvocations, LimenRunnerFixtureMode -Scope Global -ErrorAction SilentlyContinue
}