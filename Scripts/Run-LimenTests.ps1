param(
    [string]$Editor = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Win64-DebugGame-Cmd.exe',
    [string]$Project = (Join-Path $PSScriptRoot '..\..\..\HollowMile.uproject'),
    [ValidateSet('Fast', 'Persistence', 'Server', 'Client', 'LateClient', 'Audio')]
    [string]$Suite = 'Fast',
    [ValidateSet('Dedicated', 'Listen')]
    [string]$HostMode = 'Dedicated',
    [int]$Port = 17877,
    [string]$RunId = ([guid]::NewGuid().ToString('N')),
    [switch]$NetworkImpairment,
    [switch]$Packaged,
    [switch]$Render,
    [switch]$DedicatedServerBinary
)

$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $Editor)) { throw "Editor executable not found: $Editor" }
$Project = (Resolve-Path -LiteralPath $Project).Path
$Root = Split-Path -Parent $Project
if ($RunId -notmatch '^[a-fA-F0-9]{32}$') { throw 'RunId must be a GUID with 32 hexadecimal digits.' }
if ($Port -lt 1024 -or $Port -gt 65535) { throw 'Use an unprivileged TCP/UDP port in [1024,65535].' }
if ($Suite -eq 'Server' -and $HostMode -eq 'Dedicated' -and $Packaged -and -not $DedicatedServerBinary) {
    throw 'Dedicated mode requires an editor server or a real Server-target executable. Use the editor without -Packaged, or provide a Server-target executable with -Packaged -DedicatedServerBinary. A packaged client executable does not become a dedicated server through -server.'
}
$ReportRoot = Join-Path $Root "Saved\Automation\Limen-$RunId"

function Invoke-LimenAutomation([string]$Filter, [string]$Name, [string[]]$ExtraArguments) {
    $Report = Join-Path $ReportRoot $Name
    $Index = Join-Path $Report 'index.json'
    if (Test-Path -LiteralPath $Index) { throw "Report already exists: $Index. Choose a fresh RunId to avoid accepting stale results." }
    $Log = Join-Path $Root "Saved\Logs\Limen-$RunId-$Name.log"
    $UserData = Join-Path $ReportRoot "$Name\UserData"
    if ($Suite -eq 'Persistence') { $UserData = Join-Path $ReportRoot 'Persistence-UserData' }
    $Commands = "Automation RunTests $Filter"
    if ($NetworkImpairment -and $Name -like 'Network-*') {
        $Commands = "NetEmulation.PktLag 75,NetEmulation.PktLoss 5,$Commands"
    }
    $ProjectArguments = @($Project)
    if ($Packaged) { $ProjectArguments = @() }
    $Arguments = $ProjectArguments + $ExtraArguments + @(
        '-unattended', '-nop4', '-nosplash',
        "-UserDir=$UserData",
        "-ExecCmds=$Commands", '-TestExit=Automation Test Queue Empty',
        "-ReportExportPath=$Report", "-abslog=$Log", '-stdout', '-FullStdOutLogOutput'
    )
    if ($Render) { $Arguments += '-RenderOffscreen' } else { $Arguments += '-NullRHI' }
    if ($Suite -ne 'Audio') { $Arguments += '-nosound' }
    & $Editor @Arguments | Out-Host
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
    'Fast' {
        $FastArguments = @()
        if ($Packaged -or $Render) {
            $FastArguments = @('/Engine/Maps/Entry?game=/Script/Engine.GameModeBase', '-nosteam',
                '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance')
            if (-not $Packaged) { $FastArguments += '-game' }
        }
        Invoke-LimenAutomation 'Limen.' 'Fast' $FastArguments
    }
    'Audio' {
        Invoke-LimenAutomation 'LimenIntegration.Audio' 'Audio' @(
            '/Engine/Maps/Entry?game=/Script/Engine.GameModeBase', '-game', '-nosteam',
            '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance'
        )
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
        Invoke-LimenAutomation 'LimenIntegration.Network.Inventory.Server' 'Network-Server' $NetworkArguments
    }
    { $_ -in 'Client', 'LateClient' } {
        if ($Suite -eq 'LateClient') { Start-Sleep -Seconds 15 }
        $ClientArguments = @("127.0.0.1:$Port", '-game', '-nosteam', '-ini:Engine:/Script/EngineSettings.GameMapsSettings:GameInstanceClass=/Script/Engine.GameInstance')
        if ($Suite -eq 'LateClient') { $ClientArguments += '-LimenLateJoin' }
        Invoke-LimenAutomation 'LimenIntegration.Network.Inventory.Client' "Network-$Suite" $ClientArguments
    }
}