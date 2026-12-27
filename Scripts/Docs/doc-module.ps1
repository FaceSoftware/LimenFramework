param(
    [Parameter(Mandatory=$true)]
    [string]$Plugin,

    [Parameter(Mandatory=$true)]
    [string]$Module,

    [string]$Pass1Model = "claude-sonnet-5-6",
    [string]$Pass2Model = "junie-lite",
    [switch]$SkipPass1,
    [switch]$SkipPass2,
    [switch]$NoCommit,
    [switch]$ParallelSafe
)

$ErrorActionPreference = "Stop"
$env:EJ_RUNNER_PWD = (Get-Location).Path

function ConvertTo-KebabCase([string]$Name) {
    $s = [regex]::Replace($Name, '([a-z0-9])([A-Z])', '$1-$2')
    $s = [regex]::Replace($s, '([A-Z]+)([A-Z][a-z])', '$1-$2')
    return $s.ToLowerInvariant()
}

$ModulePath = Join-Path $Plugin "Source\$Module"
if (-not (Test-Path $ModulePath)) {
    throw "Module path not found: $ModulePath"
}

$PluginSlug = ConvertTo-KebabCase $Plugin
$ModuleSlug = ConvertTo-KebabCase $Module
$PluginHubFile = "$PluginSlug-overview.md"
$ModuleHubFile = if ($ModuleSlug -eq $PluginSlug) { "$ModuleSlug-module-overview.md" } else { "$ModuleSlug-overview.md" }

$JunieData = if ($env:JUNIE_DATA_DIR) { $env:JUNIE_DATA_DIR } elseif ($env:JUNIE_DATA) { $env:JUNIE_DATA } else { Join-Path $env:USERPROFILE ".local\share\junie" }
$JunieVersion = (Get-Content (Join-Path $JunieData "current") -Raw).Trim()
$JunieExe = Join-Path $JunieData "versions\$JunieVersion\junie\junie.exe"
if (-not (Test-Path $JunieExe)) {
    throw "Junie binary not found: $JunieExe"
}

if ($ParallelSafe) {
    $NoCommit = $true
}

function Invoke-Junie {
    param(
        [Parameter(Mandatory=$true)]
        [string]$Model,

        [Parameter(Mandatory=$true)]
        [string]$Prompt,

        [Parameter(Mandatory=$true)]
        [string]$PassLabel
    )

    $PrevEAP = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        $global:LASTEXITCODE = 0
        & $JunieExe --auth="$env:JUNIE_API_KEY" --trust-project --model $Model --log-prompt-usage $Prompt 2>&1 |
                ForEach-Object {
                    if ($_ -is [System.Management.Automation.ErrorRecord]) {
                        $_.Exception.Message
                    } else {
                        "$_"
                    }
                }
        $JunieExit = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $PrevEAP
    }

    if ($JunieExit -ne 0) {
        throw "$PassLabel failed for $Plugin/$Module (exit $JunieExit)."
    }
}

if (-not $SkipPass1) {
    Write-Host "`n=== [$Plugin / $Module] Pass 1: Hubs, Systems, Quick Starts ===" -ForegroundColor Cyan

    $Pass1Exec = if ($ParallelSafe) {
        "Execute: Create/update ONLY the module hub (Writerside/topics/$ModuleHubFile), 1 System topic, and 1 Quick Start topic per distinct system inside Writerside/topics/. Do NOT edit Writerside/lf.tree, do NOT create or edit the plugin hub (Writerside/topics/$PluginHubFile), and do NOT write individual API reference files yet."
    } else {
        "Execute: Update the plugin hub (Writerside/topics/$PluginHubFile, for $Module only), create/update the module hub (Writerside/topics/$ModuleHubFile), create 1 System topic and 1 Quick Start topic per distinct system, and sync the .tree file. Do NOT write individual API reference files yet."
    }

    $Pass1Prompt = @"
Document the systems for '$Module' inside '$Plugin' following .junie/AGENTS.md.
Read only: Writerside/writerside.cfg, Writerside/lf.tree, $Plugin/$Plugin.uplugin (metadata + $Module entry), and $Plugin/Source/$Module/ (.Build.cs, Public/, Private/, and module-scoped .md files).
$Pass1Exec
Strict boundary: Do NOT glob, grep, or read files in Writerside/topics/ except files for $Module itself. Do NOT read anything outside Writerside/writerside.cfg, Writerside/lf.tree, $Plugin/$Plugin.uplugin, and $Plugin/Source/$Module/.
"@

    Invoke-Junie -Model $Pass1Model -Prompt $Pass1Prompt -PassLabel "Pass 1"
}

if (-not $SkipPass2) {
    Write-Host "`n=== [$Plugin / $Module] Pass 2: 1-File-Per-Class API Reference ===" -ForegroundColor Cyan

    $Pass2Exec = if ($ParallelSafe) {
        "Execute: Create 1 dedicated API file for every public class, struct, and interface with full purpose, properties, and method behavior traced from .cpp, and link them from the module hub (Writerside/topics/$ModuleHubFile). Do NOT edit Writerside/lf.tree or the plugin hub (Writerside/topics/$PluginHubFile)."
    } else {
        "Execute: Create 1 dedicated API file for every public class, struct, and interface with full purpose, properties, and method behavior traced from .cpp. Register them under the module's API Reference group in the .tree file and link them from the module hub (Writerside/topics/$ModuleHubFile)."
    }

    $Pass2Prompt = @"
Write the individual API reference pages for '$Module' inside '$Plugin' following .junie/AGENTS.md.
Read only: Writerside/writerside.cfg, Writerside/lf.tree, $Plugin/Source/$Module/Public/, and matching .cpp files in Private/.
$Pass2Exec
Strict boundary: Do NOT glob, grep, or read files in Writerside/topics/ except files for $Module itself. Do NOT read anything outside Writerside/writerside.cfg, Writerside/lf.tree, and $Plugin/Source/$Module/. Do not search other modules or plugins for usage references.
"@

    Invoke-Junie -Model $Pass2Model -Prompt $Pass2Prompt -PassLabel "Pass 2"
}

if (-not $NoCommit) {
    $Changes = git status --porcelain Writerside/
    if ($Changes) {
        git add Writerside/
        git commit -m "docs($Module): generate Writerside docs"
    } else {
        Write-Host "No changes in Writerside/ to commit for $Module." -ForegroundColor DarkGray
    }
}