[CmdletBinding()]
param(
    [string]$Editor = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Win64-DebugGame-Cmd.exe',
    [string]$Project = (Join-Path $PSScriptRoot '..\..\..\HollowMile.uproject'),
    [ValidateSet('Fast', 'Smoke', 'Engine', 'Product', 'Performance', 'Stress', 'Negative', 'Persistence', 'WorldPersistence', 'Server', 'Client', 'LateClient', 'Audio', 'AudioPerformance', 'AudioStress', 'NoAudio', 'Settings', 'Rendered', 'RenderPerformance', 'Travel')]
    [string]$Suite = 'Fast',
    [ValidateSet('Dedicated', 'Listen')]
    [string]$HostMode = 'Dedicated',
    [ValidateSet('Correctness', 'Performance', 'Stress')]
    [string]$NetworkWorkload = 'Correctness',
    [int]$Port = 17877,
    [string]$RunId = ([guid]::NewGuid().ToString('N')),
    [switch]$NetworkImpairment,
    [switch]$Packaged,
    [switch]$Render,
    [switch]$DedicatedServerBinary,
    [ValidateSet('All', 'Smoke', 'Engine', 'Product', 'Perf', 'Stress', 'Negative')]
    [string]$TestCategory = 'All',
    [string[]]$AdditionalArguments = @()
)

$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $Editor)) { throw "Editor executable not found: $Editor" }
$Project = (Resolve-Path -LiteralPath $Project).Path
$Root = Split-Path -Parent $Project
if ($RunId -notmatch '^[a-fA-F0-9]{32}$') { throw 'RunId must be a GUID with 32 hexadecimal digits.' }
if ($Port -lt 1024 -or $Port -gt 65535) { throw 'Use an unprivileged TCP/UDP port in [1024,65535].' }
if ($Suite -in 'Rendered', 'RenderPerformance' -and -not $Render) {
    throw "$Suite requires -Render and a functioning graphics device."
}
if ($Suite -eq 'Server' -and $HostMode -eq 'Dedicated' -and $Packaged -and -not $DedicatedServerBinary) {
    throw 'Dedicated mode requires an editor server or a real Server-target executable. Use the editor without -Packaged, or provide a Server-target executable with -Packaged -DedicatedServerBinary. A packaged client executable does not become a dedicated server through -server.'
}
$ReportRoot = Join-Path $Root "Saved\Automation\Limen-$RunId"
$WorldProfile = Join-Path $Root "Intermediate\LimenAutomation\LimenWorld_$RunId"
$NetworkFilter = 'LimenIntegration.Network.Inventory'
$NetworkName = 'Network'
if ($NetworkWorkload -ne 'Correctness') {
    $NetworkFilter = "LimenIntegration.Network.$NetworkWorkload.Inventory"
    $NetworkName = "Network-$NetworkWorkload"
}

function Invoke-LimenAutomation([string]$Filter, [string]$Name, [string[]]$ExtraArguments, [string]$Category = $TestCategory) {
    $Report = Join-Path $ReportRoot $Name
    $Index = Join-Path $Report 'index.json'
    if (Test-Path -LiteralPath $Index) { throw "Report already exists: $Index. Choose a fresh RunId to avoid accepting stale results." }
    $Log = Join-Path $Root "Saved\Logs\Limen-$RunId-$Name.log"
    $UserData = Join-Path $ReportRoot "$Name\UserData"
    if ($Suite -eq 'Persistence') { $UserData = Join-Path $ReportRoot 'Persistence-UserData' }
    if ($Suite -eq 'WorldPersistence') { $UserData = $WorldProfile }
    $Commands = "Automation SetFilter $Category;RunTests $Filter"
    if ($NetworkImpairment -and $Name -like 'Network-*') {
        $Commands = "NetEmulation.PktLag 75,NetEmulation.PktLoss 5,$Commands"
    }
    $ProjectArguments = @($Project)
    if ($Packaged) { $ProjectArguments = @() }
    $Arguments = $ProjectArguments + $ExtraArguments + $AdditionalArguments + @(
        '-unattended', '-nop4', '-nosplash',
        "-UserDir=$UserData",
        "-ExecCmds=$Commands", '-TestExit=Automation Test Queue Empty',
        "-ReportExportPath=$Report", "-abslog=$Log", '-stdout', '-FullStdOutLogOutput'
    )
    if ($Render) { $Arguments += '-RenderOffscreen' } else { $Arguments += '-NullRHI' }
    if ($Suite -notin 'Audio', 'AudioPerformance', 'AudioStress') { $Arguments += '-nosound' }
    & $Editor @Arguments | ForEach-Object { Write-Verbose $_ }
    if ($LASTEXITCODE -ne 0) { throw "Editor failed ($LASTEXITCODE): $Name; inspect $Log" }
    if (-not (Test-Path -LiteralPath $Index)) { throw "Missing automation report: $Index" }
    $Result = [System.IO.File]::ReadAllText($Index) | ConvertFrom-Json
    if ($Result.failed -ne 0 -or $Result.notRun -ne 0 -or $Result.inProcess -ne 0 -or
        $Result.succeededWithWarnings -ne 0 -or $Result.succeeded -lt 1 -or
        -not $Result.tests -or $Result.tests.Count -ne $Result.succeeded -or
        @($Result.tests | Where-Object { $_.state -ne 'Success' }).Count -ne 0) {
        throw "Automation was not clean: $Index (passed=$($Result.succeeded), failed=$($Result.failed), warnings=$($Result.succeededWithWarnings), notRun=$($Result.notRun))"
    }
    Write-Host "PASS $Name : $($Result.succeeded) tests; $Index"
}

switch ($Suite) {
    { $_ -in 'Fast', 'Smoke', 'Engine', 'Product', 'Performance', 'Stress', 'Negative' } {
        $FastArguments = @()
        if ($Packaged -or $Render) {
            $FastArguments = @('/Engine/Maps/Entry?game=/Script/Engine.GameModeBase', '-nosteam',
                '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance')
            if (-not $Packaged) { $FastArguments += '-game' }
        }
        $Filter = '^Limen.'
        $Category = $Suite
        if ($Suite -eq 'Fast') { $Category = 'Standard' }
        if ($Suite -eq 'Performance') { $Filter = '^LimenPerformance.'; $Category = 'Perf' }
        if ($Suite -eq 'Stress') { $Filter = '^LimenStress.' }
        if ($Suite -eq 'Negative') { $Filter = '^Limen' }
        Invoke-LimenAutomation $Filter $Suite $FastArguments $Category
    }
    { $_ -in 'Audio', 'AudioPerformance', 'AudioStress', 'NoAudio', 'Settings', 'Rendered', 'RenderPerformance', 'Travel' } {
        $Name = if ($TestCategory -eq 'All') { $Suite } else { "$Suite-$TestCategory" }
        Invoke-LimenAutomation "^LimenIntegration.$Suite." $Name @(
            '/Engine/Maps/Entry?game=/Script/Engine.GameModeBase', '-game', '-nosteam',
            '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance'
        )
    }
    'WorldPersistence' {
        if ($Packaged) { throw 'WorldPersistence currently requires the editor development-automation build.' }
        if (@($AdditionalArguments | Where-Object { $_ -match '^-(UserDir|SaveDir|SaveToUserDir|saveddirsuffix|LimenPersistenceId)(=|$)' }).Count -gt 0) {
            throw 'WorldPersistence profile and ownership arguments are controlled by the runner.'
        }
        if (Test-Path -LiteralPath $WorldProfile) { throw "World persistence requires a fresh disposable profile: $WorldProfile" }
        $Ancestor = [System.IO.Path]::GetFullPath($WorldProfile)
        while ($Ancestor) {
            if ((Test-Path -LiteralPath $Ancestor) -and
                ((Get-Item -LiteralPath $Ancestor -Force).Attributes -band [System.IO.FileAttributes]::ReparsePoint)) {
                throw "World persistence profile must not traverse a reparse point: $Ancestor"
            }
            $Ancestor = [System.IO.Path]::GetDirectoryName($Ancestor)
        }
        [void][System.IO.Directory]::CreateDirectory($WorldProfile)
        $WorldArguments = @('/Engine/Maps/Entry?game=/Script/Engine.GameModeBase', '-game', '-nosteam',
            '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance',
            '-LimenAllowGameSlotAutomation', "-LimenPersistenceId=$RunId")
        $Written = $false
        try {
            Invoke-LimenAutomation '^LimenIntegration.Persistence.World.Write$' 'WorldPersistence-Write' $WorldArguments
            $Written = $true
            Invoke-LimenAutomation '^LimenIntegration.Persistence.World.Read$' 'WorldPersistence-Read' $WorldArguments
        }
        finally {
            if ($Written) {
                Invoke-LimenAutomation '^LimenIntegration.Persistence.World.Delete$' 'WorldPersistence-Delete' $WorldArguments
            }
        }
    }
    'Persistence' {
        $Written = $false
        $PersistenceArguments = @("-LimenPersistenceId=$RunId")
        if ($Packaged) {
            $PersistenceArguments += @('/Engine/Maps/Entry?game=/Script/Engine.GameModeBase', '-nosteam',
                '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance')
        }
        try {
            Invoke-LimenAutomation 'LimenIntegration.Persistence.Write' 'Persistence-Write' $PersistenceArguments
            $Written = $true
            Invoke-LimenAutomation 'LimenIntegration.Persistence.Read' 'Persistence-Read' $PersistenceArguments
        }
        finally {
            if ($Written) {
                Invoke-LimenAutomation 'LimenIntegration.Persistence.Delete' 'Persistence-Delete' $PersistenceArguments
            }
        }
    }
    'Server' {
        $Map = '/Engine/Maps/Entry?game=/Script/Engine.GameModeBase'
        $HostArguments = @('-server')
        if ($HostMode -eq 'Listen') { $Map += '?listen'; $HostArguments = @('-game') }
        $NetworkArguments = @($Map) + $HostArguments + @("-port=$Port", '-nosteam', '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance')
        Invoke-LimenAutomation "^$NetworkFilter.Server" "$NetworkName-Server" $NetworkArguments
    }
    { $_ -in 'Client', 'LateClient' } {
        if ($Suite -eq 'LateClient') { Start-Sleep -Seconds 15 }
        $ClientArguments = @("127.0.0.1:$Port", '-game', '-nosteam', '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance')
        if ($Suite -eq 'LateClient') { $ClientArguments += '-LimenLateJoin' }
        Invoke-LimenAutomation "^$NetworkFilter.Client" "$NetworkName-$Suite" $ClientArguments
    }
}