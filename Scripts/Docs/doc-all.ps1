param(
    [string]$Pass1Model = "claude-sonnet-5-6",
    [string]$Pass2Model = "junie-lite",
    [string[]]$IncludePlugins = @(),
    [string[]]$ExcludePlugins = @(),
    [string[]]$ExcludeModules = @(),
    [int]$MaxParallel = 3,
    [switch]$SkipPass1,
    [switch]$SkipPass2,
    [switch]$NoCommit,
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Get-Location).Path
$DocModuleScript = Join-Path $PSScriptRoot "doc-module.ps1"
$SyncScript = Join-Path $PSScriptRoot "sync-docs.ps1"
$LogDir = Join-Path $PSScriptRoot "logs"

# Build flat work queue of (Plugin, Module)
$Queue = New-Object System.Collections.Generic.List[PSCustomObject]
$Plugins = Get-ChildItem -Filter "*.uplugin" -Recurse -Depth 1 |
        ForEach-Object { $_.Directory.Name } |
        Where-Object {
            ($IncludePlugins.Count -eq 0 -or $IncludePlugins -contains $_) -and
                    ($ExcludePlugins -notcontains $_)
        } |
        Sort-Object

foreach ($Plugin in $Plugins) {
    $SourcePath = Join-Path $Plugin "Source"
    if (-not (Test-Path $SourcePath)) { continue }

    $Modules = Get-ChildItem -Path $SourcePath -Directory |
            Select-Object -ExpandProperty Name |
            Where-Object {
                ($ExcludeModules -notcontains $_) -and
                        ($ExcludeModules -notcontains "$Plugin/$_")
            } |
            Sort-Object

    foreach ($Module in $Modules) {
        $Queue.Add([PSCustomObject]@{ Plugin = $Plugin; Module = $Module })
    }
}

if ($DryRun) {
    Write-Host "`n[DRY RUN] Modules=$($Queue.Count) | MaxParallel=$MaxParallel | Pass1=$Pass1Model | Pass2=$Pass2Model | NoCommit=$NoCommit" -ForegroundColor Yellow
    foreach ($Item in $Queue) {
        Write-Host "  [DRY RUN] $($Item.Plugin) / $($Item.Module)" -ForegroundColor DarkYellow
    }
    exit 0
}

# Sequential fallback if MaxParallel <= 1
if ($MaxParallel -le 1) {
    foreach ($Item in $Queue) {
        & $DocModuleScript `
            -Plugin $Item.Plugin `
            -Module $Item.Module `
            -Pass1Model $Pass1Model `
            -Pass2Model $Pass2Model `
            -SkipPass1:$SkipPass1 `
            -SkipPass2:$SkipPass2 `
            -NoCommit:$NoCommit
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    exit 0
}

if (-not (Test-Path $LogDir)) {
    New-Item -ItemType Directory -Path $LogDir | Out-Null
}

Write-Host "`nStarting parallel run: $($Queue.Count) modules (MaxParallel=$MaxParallel). Logs: $LogDir" -ForegroundColor Magenta

$ActiveJobs = @()
$Failed = @()
$CompletedCount = 0
$NextIndex = 0

try {
    while ($NextIndex -lt $Queue.Count -or $ActiveJobs.Count -gt 0) {
        # Launch jobs up to throttle limit
        while ($NextIndex -lt $Queue.Count -and $ActiveJobs.Count -lt $MaxParallel) {
            $Item = $Queue[$NextIndex]
            $NextIndex++
            $LogFile = Join-Path $LogDir "$($Item.Plugin)-$($Item.Module).log"

            Write-Host "[START $NextIndex/$($Queue.Count)] $($Item.Plugin) / $($Item.Module)" -ForegroundColor Cyan

            $Job = Start-Job -ScriptBlock {
                param($Root, $Script, $Plugin, $Module, $P1, $P2, $Skip1, $Skip2, $Log)
                $ErrorActionPreference = "Stop"
                try {
                    Set-Location $Root
                    $global:LASTEXITCODE = 0
                    & $Script `
                        -Plugin $Plugin `
                        -Module $Module `
                        -Pass1Model $P1 `
                        -Pass2Model $P2 `
                        -SkipPass1:$Skip1 `
                        -SkipPass2:$Skip2 `
                        -ParallelSafe *>&1 | Out-File -FilePath $Log -Encoding UTF8

                    if ($LASTEXITCODE -ne 0) {
                        throw "doc-module.ps1 exited with code $LASTEXITCODE"
                    }
                } catch {
                    ($_ | Out-String) | Out-File -FilePath $Log -Append -Encoding UTF8
                    throw
                }
            } -ArgumentList $RepoRoot, $DocModuleScript, $Item.Plugin, $Item.Module, $Pass1Model, $Pass2Model, $SkipPass1.IsPresent, $SkipPass2.IsPresent, $LogFile

            $ActiveJobs += [PSCustomObject]@{
                Job     = $Job
                Plugin  = $Item.Plugin
                Module  = $Item.Module
                LogFile = $LogFile
            }
        }

        Start-Sleep -Seconds 2

        $StillRunning = @()
        foreach ($Entry in $ActiveJobs) {
            if ($Entry.Job.State -in @('Running', 'NotStarted')) {
                $StillRunning += $Entry
                continue
            }

            $CompletedCount++
            $ChildJob = if ($Entry.Job.ChildJobs.Count -gt 0) { $Entry.Job.ChildJobs[0] } else { $null }
            $HasReason = ($null -ne $ChildJob) -and ($null -ne $ChildJob.JobStateInfo.Reason)
            $HasErrors = ($null -ne $ChildJob) -and ($ChildJob.Error.Count -gt 0)
            $Ok = ($Entry.Job.State -eq 'Completed') -and (-not $HasReason) -and (-not $HasErrors)

            $Reason = if ($HasReason) {
                $ChildJob.JobStateInfo.Reason.Message
            } elseif ($HasErrors) {
                $ChildJob.Error[0].Exception.Message
            } else {
                $null
            }

            Remove-Job $Entry.Job -Force

            if ($Ok) {
                Write-Host "[DONE  $CompletedCount/$($Queue.Count)] $($Entry.Plugin) / $($Entry.Module)" -ForegroundColor Green
            } else {
                $Detail = if ($Reason) { " ($Reason)" } else { "" }
                Write-Host "[ERROR $CompletedCount/$($Queue.Count)] $($Entry.Plugin) / $($Entry.Module)$Detail -> see $($Entry.LogFile)" -ForegroundColor Red
                $Failed += "$($Entry.Plugin)/$($Entry.Module)"
            }
        }
        $ActiveJobs = $StillRunning
    }
} finally {
    # Clean up background jobs if interrupted with Ctrl+C
    foreach ($Entry in $ActiveJobs) {
        Stop-Job $Entry.Job -ErrorAction SilentlyContinue
        Remove-Job $Entry.Job -Force -ErrorAction SilentlyContinue
    }
}

Write-Host "`nRunning deterministic Writerside tree & plugin hub sync..." -ForegroundColor Magenta
& $SyncScript

if (-not $NoCommit) {
    $Changes = git status --porcelain Writerside/
    if ($Changes) {
        git add Writerside/
        git commit -m "docs: generate Writerside docs (parallel batch)"
    } else {
        Write-Host "No changes in Writerside/ to commit." -ForegroundColor DarkGray
    }
}

if ($Failed.Count -gt 0) {
    Write-Host "`nFinished with $($Failed.Count) error(s): $($Failed -join ', ')" -ForegroundColor Red
    exit 1
}