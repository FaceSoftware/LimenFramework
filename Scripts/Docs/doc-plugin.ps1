param(
    [Parameter(Mandatory=$true)]
    [string]$Plugin,

    [string]$Pass1Model = "claude-sonnet-5-6",
    [string]$Pass2Model = "junie-lite",
    [string[]]$ExcludeModules = @(),
    [switch]$SkipPass1,
    [switch]$SkipPass2,
    [switch]$NoCommit,
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"

$SourcePath = Join-Path $Plugin "Source"
if (-not (Test-Path $SourcePath)) {
    Write-Warning "No Source/ directory found in plugin '$Plugin'. Skipping."
    exit 0
}

$Modules = Get-ChildItem -Path $SourcePath -Directory |
        Select-Object -ExpandProperty Name |
        Where-Object {
            ($ExcludeModules -notcontains $_) -and
                    ($ExcludeModules -notcontains "$Plugin/$_")
        }

foreach ($Module in $Modules) {
    if ($DryRun) {
        Write-Host "  [DRY RUN] Would run: $Plugin / $Module (Pass1: $(if ($SkipPass1) {'SKIP'} else {$Pass1Model}), Pass2: $(if ($SkipPass2) {'SKIP'} else {$Pass2Model}))" -ForegroundColor DarkYellow
        continue
    }

    & "$PSScriptRoot\doc-module.ps1" `
        -Plugin $Plugin `
        -Module $Module `
        -Pass1Model $Pass1Model `
        -Pass2Model $Pass2Model `
        -SkipPass1:$SkipPass1 `
        -SkipPass2:$SkipPass2 `
        -NoCommit:$NoCommit

    if ($LASTEXITCODE -ne 0) {
        Write-Warning "Stopping plugin run '$Plugin' due to failure in '$Module'."
        exit $LASTEXITCODE
    }
}