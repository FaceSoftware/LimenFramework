param(
    [string]$ManifestPath = "Scripts\Bugs\bugs-manifest.json",
    [string]$Model = "claude-sonnet-5-6",
    [string[]]$IncludePlugins = @(),
    [string[]]$IncludeModules = @(),
    [string[]]$BugIds = @(),
    [string]$EngineRoot = $env:UE_ROOT,
    [string]$UProjectPath = "",
    [string]$Target = "",
    [string]$Platform = "Win64",
    [string]$Configuration = "Development",
    [string]$BuildCommand = "",
    [int]$MaxBuildRetries = 1,
    [int]$MaxJunieRetries = 1,
    [switch]$CommitPerPlugin,
    [switch]$AutoApprove,
    [switch]$AllowProtectedBranch,
    [switch]$NoCommit,
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)

function Invoke-GitLines {
    param([Parameter(Mandatory = $true)][string[]]$GitArgs)
    $PrevEAP = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $Lines = New-Object System.Collections.Generic.List[string]
    $Errors = New-Object System.Collections.Generic.List[string]
    try {
        $global:LASTEXITCODE = 0
        & git -c core.quotepath=false @GitArgs 2>&1 | ForEach-Object {
            if ($_ -is [System.Management.Automation.ErrorRecord]) {
                $Errors.Add($_.Exception.Message)
            } else {
                $Lines.Add("$_")
            }
        }
        return [PSCustomObject]@{
            ExitCode = $LASTEXITCODE
            Lines    = @($Lines.ToArray())
            Errors   = @($Errors.ToArray())
        }
    } finally {
        $ErrorActionPreference = $PrevEAP
    }
}

$TopLevelRes = Invoke-GitLines -GitArgs @('rev-parse', '--show-toplevel')
if ($TopLevelRes.ExitCode -ne 0 -or $TopLevelRes.Lines.Count -eq 0) {
    throw "Run this script from inside the LimenFrameworkPlugins git repository."
}

$RepoRoot = ($TopLevelRes.Lines[0].Trim() -replace '/', '\')
$FullManifestPath = if ([System.IO.Path]::IsPathRooted($ManifestPath)) {
    $ManifestPath
} else {
    Join-Path $RepoRoot $ManifestPath
}

if (-not (Test-Path -LiteralPath $FullManifestPath)) {
    throw "Manifest not found: $FullManifestPath"
}

$LogDir = Join-Path $PSScriptRoot "logs"
$RepoPrefix = $RepoRoot.TrimEnd('\', '/')
$LogDirRel = if ($LogDir.StartsWith($RepoPrefix, [System.StringComparison]::OrdinalIgnoreCase)) {
    $LogDir.Substring($RepoPrefix.Length).TrimStart('\', '/') -replace '\\', '/'
} else {
    "Scripts/Bugs/logs"
}

$ScriptExcludes = @(':(exclude)Scripts/Docs', ':(exclude)Scripts/Bugs')
if (-not ($LogDirRel -match '^Scripts/(Docs|Bugs)(/|$)')) {
    $ScriptExcludes += ":(exclude)$LogDirRel"
}

$JunieData = if ($env:JUNIE_DATA_DIR) { $env:JUNIE_DATA_DIR } elseif ($env:JUNIE_DATA) { $env:JUNIE_DATA } else { Join-Path $env:USERPROFILE ".local\share\junie" }
$JunieVersion = (Get-Content (Join-Path $JunieData "current") -Raw).Trim()
$JunieExe = Join-Path $JunieData "versions\$JunieVersion\junie\junie.exe"
if (-not (Test-Path -LiteralPath $JunieExe)) {
    throw "Junie binary not found: $JunieExe"
}

# Branch and working tree guards
$BranchRes = Invoke-GitLines -GitArgs @('rev-parse', '--abbrev-ref', 'HEAD')
$CurrentBranch = ($BranchRes.Lines -join '').Trim()
if (-not $DryRun -and -not $AllowProtectedBranch -and $CurrentBranch -in @("main", "master", "docs-v2")) {
    throw "Refusing to apply C++ fixes on protected branch '$CurrentBranch'. Create a branch first (e.g. 'git checkout -b fix/doc-audit') or pass -AllowProtectedBranch."
}

$DirtyRes = Invoke-GitLines -GitArgs (@('status', '--porcelain', '--untracked-files=all', '--', '.') + $ScriptExcludes)
$DirtyTree = @($DirtyRes.Lines | Where-Object { $_ })
if (-not $DryRun -and $DirtyTree.Count -gt 0) {
    throw "Working tree has uncommitted changes outside Scripts/Docs and Scripts/Bugs. Commit or stash them before running fix-bugs.ps1.`n$($DirtyTree -join "`n")"
}

# Validate optional build gate
$UseBuildGate = (-not [string]::IsNullOrWhiteSpace($BuildCommand)) -or (-not [string]::IsNullOrWhiteSpace($UProjectPath))
$BuildBat = ""
if (-not [string]::IsNullOrWhiteSpace($UProjectPath)) {
    if (-not (Test-Path -LiteralPath $UProjectPath)) { throw "UProject not found: $UProjectPath" }
    if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
        throw "Provide -EngineRoot (or set `$env:UE_ROOT) when using -UProjectPath."
    }
    $BuildBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
    if (-not (Test-Path -LiteralPath $BuildBat)) { throw "Unreal Build.bat not found: $BuildBat" }
    if ([string]::IsNullOrWhiteSpace($Target)) {
        $Target = "$([System.IO.Path]::GetFileNameWithoutExtension($UProjectPath))Editor"
    }
}

$Manifest = ([System.IO.File]::ReadAllText($FullManifestPath)) | ConvertFrom-Json
$SchemaVersion = if ($null -ne $Manifest.schemaVersion) { $Manifest.schemaVersion } else { 1 }
$AllBugs = @($Manifest.bugs)

$Approved = @($AllBugs | Where-Object {
    ($_.decision -eq "fix") -and
            ($_.status -eq "open") -and
            ($_.plugin -ne "UNKNOWN") -and
            ($_.module -ne "UNKNOWN") -and
            ($IncludePlugins.Count -eq 0 -or $IncludePlugins -contains $_.plugin) -and
            ($IncludeModules.Count -eq 0 -or $IncludeModules -contains $_.module -or $IncludeModules -contains "$($_.plugin)/$($_.module)") -and
            ($BugIds.Count -eq 0 -or $BugIds -contains $_.id)
})

$PluginGroups = @($Approved | Group-Object plugin | Sort-Object Name)

if ($PluginGroups.Count -eq 0) {
    Write-Host "No approved open bugs (decision='fix', status='open') match your filter." -ForegroundColor DarkGray
    exit 0
}

if ($DryRun) {
    $CommitMode = if ($NoCommit) { "none" } elseif ($CommitPerPlugin) { "per-plugin" } else { "per-module" }
    $ModCount = @($Approved | Group-Object { "$($_.plugin)|$($_.module)" }).Count
    Write-Host "`n[DRY RUN] Plugins=$($PluginGroups.Count) | Modules=$ModCount | Bugs=$($Approved.Count) | CommitMode=$CommitMode | Model=$Model | BuildGate=$UseBuildGate | Interactive=$(-not $AutoApprove) | LogDir=$LogDirRel" -ForegroundColor Yellow
    foreach ($PG in $PluginGroups) {
        Write-Host "  [PLUGIN] $($PG.Name) ($($PG.Count) bug(s))" -ForegroundColor Yellow
        $ModGroups = @($PG.Group | Group-Object module | Sort-Object Name)
        foreach ($G in $ModGroups) {
            $Ids = ($G.Group | ForEach-Object { $_.id }) -join ", "
            Write-Host "    - $($G.Name): $Ids" -ForegroundColor DarkYellow
        }
    }
    exit 0
}

if (-not (Test-Path -LiteralPath $LogDir)) {
    New-Item -ItemType Directory -Path $LogDir -Force | Out-Null
}

function Save-Manifest {
    $OutObj = [PSCustomObject]@{
        schemaVersion = $SchemaVersion
        updatedAt     = (Get-Date).ToString("o")
        bugs          = $AllBugs
    }
    [System.IO.File]::WriteAllText($FullManifestPath, ($OutObj | ConvertTo-Json -Depth 10) + "`n", $Utf8NoBom)
}

function Get-OutOfBoundsState([string]$RelModulePath) {
    $BaseArgs = @('--', '.') + $ScriptExcludes + @(":(exclude)$RelModulePath")
    $Unstaged = @((Invoke-GitLines -GitArgs (@('diff', '--name-only') + $BaseArgs)).Lines | Where-Object { $_ })
    $Staged = @((Invoke-GitLines -GitArgs (@('diff', '--cached', '--name-only') + $BaseArgs)).Lines | Where-Object { $_ })
    $Untracked = @((Invoke-GitLines -GitArgs (@('ls-files', '--others', '--exclude-standard') + $BaseArgs)).Lines | Where-Object { $_ })

    return [PSCustomObject]@{
        Unstaged  = $Unstaged
        Staged    = $Staged
        Untracked = $Untracked
    }
}

function Revert-OutOfBounds($StagedFiles, $UnstagedFiles, $NewUntrackedFiles) {
    foreach ($F in @($StagedFiles)) {
        if (-not $F) { continue }
        [void](Invoke-GitLines -GitArgs @('reset', '-q', 'HEAD', '--', $F))
    }

    $TrackedToRestore = @(@($StagedFiles) + @($UnstagedFiles) | Where-Object { $_ } | Select-Object -Unique)
    foreach ($F in $TrackedToRestore) {
        $RestoreRes = Invoke-GitLines -GitArgs @('checkout', '--', $F)
        if ($RestoreRes.ExitCode -ne 0) {
            # Newly added file that was staged (not present in HEAD)
            $AbsF = Join-Path $RepoRoot ($F -replace '/', '\')
            if (Test-Path -LiteralPath $AbsF) {
                Remove-Item -LiteralPath $AbsF -Force
            }
        }
    }

    foreach ($F in @($NewUntrackedFiles)) {
        if (-not $F) { continue }
        $AbsF = Join-Path $RepoRoot ($F -replace '/', '\')
        if (Test-Path -LiteralPath $AbsF) {
            Remove-Item -LiteralPath $AbsF -Force
        }
    }
}

function Revert-ModuleChanges([string]$RelModulePath) {
    [void](Invoke-GitLines -GitArgs @('reset', '-q', 'HEAD', '--', $RelModulePath))
    [void](Invoke-GitLines -GitArgs @('checkout', '--', $RelModulePath))
    [void](Invoke-GitLines -GitArgs @('clean', '-fd', '--', $RelModulePath))
}

function Invoke-JunieLogged([string]$Prompt, [string]$PromptFileRel, [string]$LogPath) {
    $PromptFileAbs = Join-Path $RepoRoot ($PromptFileRel -replace '/', '\')
    [System.IO.File]::WriteAllText($PromptFileAbs, $Prompt + "`n", $Utf8NoBom)
    $CliArg = "Read $PromptFileRel and execute all instructions inside it exactly."

    Push-Location $RepoRoot
    $env:EJ_RUNNER_PWD = $RepoRoot
    $PrevEAP = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        $global:LASTEXITCODE = 0
        & $JunieExe --auth="$env:JUNIE_API_KEY" --trust-project --model $Model --log-prompt-usage $CliArg 2>&1 |
                ForEach-Object {
                    $Line = if ($_ -is [System.Management.Automation.ErrorRecord]) { $_.Exception.Message } else { "$_" }
                    Write-Host $Line
                    $Line
                } | Out-File -FilePath $LogPath -Append -Encoding UTF8
        return $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $PrevEAP
        Pop-Location
    }
}

function Invoke-CompileGate([string]$BuildLogPath) {
    Push-Location $RepoRoot
    $PrevEAP = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        $global:LASTEXITCODE = 0
        if (-not [string]::IsNullOrWhiteSpace($BuildCommand)) {
            $Output = Invoke-Expression $BuildCommand 2>&1 | ForEach-Object { "$_" }
        } else {
            $Output = & $BuildBat $Target $Platform $Configuration "-Project=$UProjectPath" "-WaitMutex" "-FromMsBuild" 2>&1 | ForEach-Object { "$_" }
        }
        $ExitCode = $LASTEXITCODE
        ($Output -join "`n") | Out-File -FilePath $BuildLogPath -Encoding UTF8
        return [PSCustomObject]@{
            Success = ($ExitCode -eq 0)
            Output  = $Output
        }
    } finally {
        $ErrorActionPreference = $PrevEAP
        Pop-Location
    }
}

function Show-ModuleDiff([string]$RelModulePath) {
    $PrevEAP = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        Write-Host "`n--- Diff Summary ($RelModulePath) ---" -ForegroundColor Yellow
        & git --no-pager diff --stat -- $RelModulePath
        Write-Host "`n--- Full Diff ($RelModulePath) ---" -ForegroundColor Yellow
        & git --no-pager diff -- $RelModulePath
    } finally {
        $ErrorActionPreference = $PrevEAP
    }
}

$FixedModules = New-Object System.Collections.Generic.List[PSCustomObject]
$FailedModules = New-Object System.Collections.Generic.List[string]

foreach ($PG in $PluginGroups) {
    $Plugin = $PG.Name
    $ModuleGroups = @($PG.Group | Group-Object module | Sort-Object Name)
    $PluginBaseSha = ((Invoke-GitLines -GitArgs @('rev-parse', 'HEAD')).Lines -join '').Trim()
    $PluginCommittedCount = 0
    $PluginBugRecords = New-Object System.Collections.Generic.List[PSCustomObject]
    $PluginModuleNames = New-Object System.Collections.Generic.List[string]
    $PauseRequested = $false
    $QuitRequested = $false

    foreach ($G in $ModuleGroups) {
        $Module = $G.Name
        $RelModulePath = "$Plugin/Source/$Module"
        $IdsList = ($G.Group | ForEach-Object { $_.id }) -join ", "
        $FixLog = Join-Path $LogDir "fix-$Plugin-$Module.log"
        $BuildLog = Join-Path $LogDir "build-$Plugin-$Module.log"
        $FixPromptRel = "$LogDirRel/fix-prompt-$Plugin-$Module.txt"

        if (Test-Path -LiteralPath $FixLog) { Remove-Item -LiteralPath $FixLog -Force }

        # Snapshot pre-existing untracked out-of-bounds files before Junie runs
        $PreUntracked = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
        foreach ($F in (Get-OutOfBoundsState $RelModulePath).Untracked) {
            [void]$PreUntracked.Add($F)
        }

        Write-Host "`n================================================================" -ForegroundColor Magenta
        Write-Host "Fixing $Plugin / $Module ($IdsList)" -ForegroundColor Magenta
        Write-Host "================================================================" -ForegroundColor Magenta

        $BugSpec = ($G.Group | ForEach-Object {
            $Src = if ($_.sourceFiles -and $_.sourceFiles.Count -gt 0) { ($_.sourceFiles -join ", ") } else { "(locate in $RelModulePath)" }
            $Guide = if (-not [string]::IsNullOrWhiteSpace($_.guidance)) { $_.guidance } else { "(none - follow proposal and preserve existing public API)" }
            @"
### $($_.id) [apiImpact: $($_.apiImpact)]
- Source: $Src
- Problem: $($_.summary)
- Approved Proposal: $($_.proposal)
- MANDATORY USER GUIDANCE: $Guide
"@
        }) -join "`n"

        $FixPrompt = @"
Fix ONLY the approved C++ bugs below inside Unreal Engine module '$Module' (plugin '$Plugin').

$BugSpec

Hard Rules:
1. Follow every MANDATORY USER GUIDANCE instruction verbatim.
2. Keep edits minimal, idiomatic Unreal C++, and strictly scoped to these bugs. Do NOT perform unrelated refactors or formatting sweeps.
3. Preserve public UFUNCTION/UPROPERTY/Blueprint signatures unless explicitly allowed by the proposal or guidance.
4. STRICT WRITE BOUNDARY: You may ONLY modify files under '$RelModulePath/'. Do NOT modify other modules, .uplugin files, Scripts/, or Writerside/ documentation files.
5. STRICT READ AND TOOL BOUNDARY: Read '$FixPromptRel' and files inside '$RelModulePath/' (you may read Public/ headers of other modules in this repo ONLY when needed to verify a cross-module type or method signature). Do NOT inspect Scripts/, Tests.md, .uplugin files, Writerside/, or ANY folder or repository outside this checkout (including sibling game projects or scratch directories). Do NOT run git write commands (add, commit, checkout, reset, clean).
6. NO BUILDING OR RUNNING TESTS: Do NOT run Build.bat, RunUAT, UnrealEditor, Run-LimenTests.ps1, or create any temporary/scratch .uproject or host project. Writing or updating C++ automation tests under '$RelModulePath/Private/Tests/' IS allowed when the Approved Proposal calls for it—just write the code and exit so building and test execution happen outside this session.
"@

        $JunieExit = 1
        for ($JunieAttempt = 0; $JunieAttempt -le $MaxJunieRetries; $JunieAttempt++) {
            if ($JunieAttempt -gt 0) {
                Write-Host "[RETRY $JunieAttempt/$MaxJunieRetries] Cleaning workspace and retrying $Plugin / $Module in 5s..." -ForegroundColor Yellow
                Revert-ModuleChanges $RelModulePath
                $OobPreRetry = Get-OutOfBoundsState $RelModulePath
                $NewUntrackedPreRetry = @($OobPreRetry.Untracked | Where-Object { -not $PreUntracked.Contains($_) })
                Revert-OutOfBounds $OobPreRetry.Staged $OobPreRetry.Unstaged $NewUntrackedPreRetry
                Start-Sleep -Seconds 5
            }
            "--- Junie attempt $($JunieAttempt + 1) ---" | Out-File -FilePath $FixLog -Append -Encoding UTF8
            $JunieExit = Invoke-JunieLogged -Prompt $FixPrompt -PromptFileRel $FixPromptRel -LogPath $FixLog
            if ($JunieExit -eq 0) { break }
        }

        if ($JunieExit -ne 0) {
            Write-Host "[ERROR] Junie failed for $Plugin/$Module (exit $JunieExit). Reverting..." -ForegroundColor Red
            Revert-ModuleChanges $RelModulePath
            $OobFail = Get-OutOfBoundsState $RelModulePath
            $NewUntrackedFail = @($OobFail.Untracked | Where-Object { -not $PreUntracked.Contains($_) })
            Revert-OutOfBounds $OobFail.Staged $OobFail.Unstaged $NewUntrackedFail
            foreach ($B in $G.Group) { $B.status = "failed" }
            Save-Manifest
            $FailedModules.Add("$Plugin/$Module (exit $JunieExit)")
            continue
        }

        # Check strict write boundary
        $Oob = Get-OutOfBoundsState $RelModulePath
        $NewUntracked = @($Oob.Untracked | Where-Object { -not $PreUntracked.Contains($_) })
        $AllOob = @(@($Oob.Staged) + @($Oob.Unstaged) + @($NewUntracked) | Where-Object { $_ } | Select-Object -Unique)

        if ($AllOob.Count -gt 0) {
            Write-Host "[ERROR] Out-of-bounds edits detected outside ${RelModulePath}:" -ForegroundColor Red
            $AllOob | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
            if ($AutoApprove) {
                Revert-OutOfBounds $Oob.Staged $Oob.Unstaged $NewUntracked
                Revert-ModuleChanges $RelModulePath
                foreach ($B in $G.Group) { $B.status = "failed" }
                Save-Manifest
                $FailedModules.Add("$Plugin/$Module (out-of-bounds)")
                continue
            }
        }

        # Optional Unreal compile gate + compiler-error repair retry
        $BuildOk = $true
        $RanBuildRetry = $false
        if ($UseBuildGate -and ($AllOob.Count -eq 0)) {
            $Attempt = 0
            while ($true) {
                Write-Host "`nRunning compile check (attempt $($Attempt + 1))..." -ForegroundColor Cyan
                $BuildRes = Invoke-CompileGate -BuildLogPath $BuildLog
                if ($BuildRes.Success) {
                    Write-Host "Compile check PASSED." -ForegroundColor Green
                    $BuildOk = $true
                    break
                }

                Write-Host "Compile check FAILED. See $BuildLog" -ForegroundColor Red
                $ErrorSnippet = ($BuildRes.Output | Where-Object { $_ -match 'error\s+(C|LNK)\d+|Error:|fatal error' } | Select-Object -First 40) -join "`n"
                if (-not $ErrorSnippet) {
                    $ErrorSnippet = ($BuildRes.Output | Select-Object -Last 40) -join "`n"
                }

                if ($Attempt -ge $MaxBuildRetries) {
                    $BuildOk = $false
                    break
                }

                $Attempt++
                $RanBuildRetry = $true
                Write-Host "Feeding compiler errors back to Junie (retry $Attempt/$MaxBuildRetries)..." -ForegroundColor Yellow
                $RetryPromptRel = "$LogDirRel/fix-retry-$Plugin-$Module-$Attempt.txt"
                $RetryPrompt = @"
Your previous C++ fix in '$RelModulePath/' failed to compile. Fix the build errors without violating the original bug requirements or user guidance.

Compiler errors:
$ErrorSnippet

Hard Rules:
1. STRICT WRITE BOUNDARY: Modify ONLY files under '$RelModulePath/'. Do NOT touch other modules, .uplugin files, Scripts/, or Writerside/.
2. STRICT READ BOUNDARY: Do NOT inspect Scripts/, Tests.md, .uplugin files, or external repositories/folders. Only read files inside '$RelModulePath/' and Public/ headers of dependency modules in this repo if needed.
3. NO BUILDING OR RUNNING TESTS: Do NOT run Build.bat, RunUAT, UnrealEditor, Run-LimenTests.ps1, or create scratch projects. Editing C++ automation test files under '$RelModulePath/Private/Tests/' IS allowed to fix compiler errors; make the C++ edits only and exit.
"@
                "--- Build retry $Attempt ---" | Out-File -FilePath $FixLog -Append -Encoding UTF8
                $RetryExit = Invoke-JunieLogged -Prompt $RetryPrompt -PromptFileRel $RetryPromptRel -LogPath $FixLog
                if ($RetryExit -ne 0) {
                    $BuildOk = $false
                    break
                }
            }
        }

        if ($RanBuildRetry) {
            $Oob = Get-OutOfBoundsState $RelModulePath
            $NewUntracked = @($Oob.Untracked | Where-Object { -not $PreUntracked.Contains($_) })
            $AllOob = @(@($Oob.Staged) + @($Oob.Unstaged) + @($NewUntracked) | Where-Object { $_ } | Select-Object -Unique)
            if ($AllOob.Count -gt 0) {
                Write-Host "[ERROR] Out-of-bounds edits detected after build retry:" -ForegroundColor Red
                $AllOob | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
                if ($AutoApprove) {
                    Revert-OutOfBounds $Oob.Staged $Oob.Unstaged $NewUntracked
                    Revert-ModuleChanges $RelModulePath
                    foreach ($B in $G.Group) { $B.status = "failed" }
                    Save-Manifest
                    $FailedModules.Add("$Plugin/$Module (out-of-bounds after retry)")
                    continue
                }
            }
        }

        if (-not $BuildOk) {
            Write-Host "[ERROR] Build failed for $Plugin/$Module after retries." -ForegroundColor Red
            if ($AutoApprove) {
                Revert-OutOfBounds $Oob.Staged $Oob.Unstaged $NewUntracked
                Revert-ModuleChanges $RelModulePath
                foreach ($B in $G.Group) { $B.status = "build-failed" }
                Save-Manifest
                $FailedModules.Add("$Plugin/$Module (build-failed)")
                continue
            }
        }

        Show-ModuleDiff $RelModulePath

        $Action = "a"
        if (-not $AutoApprove) {
            $PromptLabel = if ($AllOob.Count -gt 0) {
                "`n[$Plugin/$Module] [a]ccept module (reverts out-of-bounds), [r]evert all, [k]eep unstaged & pause, [q]uit (revert all & exit)"
            } else {
                "`n[$Plugin/$Module] [a]ccept & commit, [r]evert, [k]eep unstaged & pause, [q]uit (revert & exit)"
            }
            do {
                $Action = (Read-Host $PromptLabel).Trim().ToLowerInvariant()
            } while ($Action -notin @("a", "r", "k", "q"))
        }

        switch ($Action) {
            "a" {
                if ($AllOob.Count -gt 0) {
                    Revert-OutOfBounds $Oob.Staged $Oob.Unstaged $NewUntracked
                }
                $CommitSha = ""
                if (-not $NoCommit) {
                    $ModChanges = @((Invoke-GitLines -GitArgs @('status', '--porcelain', '--', $RelModulePath)).Lines | Where-Object { $_ })
                    if ($ModChanges.Count -gt 0) {
                        $AddRes = Invoke-GitLines -GitArgs @('add', '--', $RelModulePath)
                        if ($AddRes.ExitCode -ne 0) {
                            throw "git add failed for $Plugin/${Module}: $($AddRes.Errors -join ' ')"
                        }
                        $ModCommitRes = Invoke-GitLines -GitArgs @('commit', '-m', "fix($Module): resolve $IdsList")
                        if ($ModCommitRes.ExitCode -ne 0) {
                            throw "git commit failed for $Plugin/${Module}: $($ModCommitRes.Errors -join ' ')"
                        }
                        $CommitSha = ((Invoke-GitLines -GitArgs @('rev-parse', '--short', 'HEAD')).Lines -join '').Trim()
                        $PluginCommittedCount++
                        $PluginModuleNames.Add($Module)
                        foreach ($B in $G.Group) { $PluginBugRecords.Add($B) }
                    } else {
                        Write-Host "No C++ changes detected in $RelModulePath." -ForegroundColor DarkGray
                    }
                }
                foreach ($B in $G.Group) {
                    $B.status = "fixed"
                    $B.commit = $CommitSha
                }
                Save-Manifest
                $FixedModules.Add([PSCustomObject]@{ Plugin = $Plugin; Module = $Module })
                Write-Host "[ACCEPTED] $Plugin / $Module ($IdsList)" -ForegroundColor Green
            }
            "r" {
                if ($AllOob.Count -gt 0) { Revert-OutOfBounds $Oob.Staged $Oob.Unstaged $NewUntracked }
                Revert-ModuleChanges $RelModulePath
                foreach ($B in $G.Group) { $B.status = "reverted" }
                Save-Manifest
                Write-Host "[REVERTED] $Plugin / $Module" -ForegroundColor Yellow
            }
            "k" {
                Write-Host "Left changes unstaged in $RelModulePath. Exiting so you can edit manually in Rider." -ForegroundColor Cyan
                $PauseRequested = $true
            }
            "q" {
                if ($AllOob.Count -gt 0) { Revert-OutOfBounds $Oob.Staged $Oob.Unstaged $NewUntracked }
                Revert-ModuleChanges $RelModulePath
                Write-Host "Reverted $RelModulePath and exited." -ForegroundColor Yellow
                $QuitRequested = $true
            }
        }

        if ($PauseRequested -or $QuitRequested) { break }
    }

    # Squash this plugin's temp module commits into a single plugin commit
    if ($CommitPerPlugin -and -not $NoCommit -and -not $PauseRequested -and -not $QuitRequested -and $PluginCommittedCount -gt 0) {
        $CurrentSha = ((Invoke-GitLines -GitArgs @('rev-parse', 'HEAD')).Lines -join '').Trim()
        if ($CurrentSha -and $CurrentSha -ne $PluginBaseSha) {
            $UniqueModules = @($PluginModuleNames | Select-Object -Unique)
            $AllIds = @($PluginBugRecords | ForEach-Object { $_.id })
            $ModuleLines = ($PluginBugRecords | Group-Object module | Sort-Object Name | ForEach-Object {
                $ModIds = ($_.Group | ForEach-Object { $_.id }) -join ', '
                "- $($_.Name): $ModIds"
            }) -join "`n"

            $CommitMsgFile = Join-Path $LogDir "commit-msg-$Plugin.txt"
            $CommitMsg = @"
fix($Plugin): resolve $($AllIds.Count) bug(s) across $($UniqueModules.Count) module(s)

$ModuleLines
"@
            [System.IO.File]::WriteAllText($CommitMsgFile, $CommitMsg + "`n", $Utf8NoBom)

            $ResetRes = Invoke-GitLines -GitArgs @('reset', '--soft', $PluginBaseSha)
            if ($ResetRes.ExitCode -ne 0) {
                throw "git reset --soft failed for ${Plugin}: $($ResetRes.Errors -join ' ')"
            }

            $CommitRes = Invoke-GitLines -GitArgs @('commit', '-F', $CommitMsgFile)
            if ($CommitRes.ExitCode -ne 0) {
                throw "Squashed commit failed for ${Plugin}: $($CommitRes.Errors -join ' ')"
            }

            $PluginSha = ((Invoke-GitLines -GitArgs @('rev-parse', '--short', 'HEAD')).Lines -join '').Trim()
            foreach ($B in $PluginBugRecords) {
                $B.commit = $PluginSha
            }
            Save-Manifest
            Write-Host "[SQUASHED] $Plugin -> $PluginSha ($($UniqueModules.Count) module(s), $($AllIds.Count) bug(s))" -ForegroundColor Green
        }
    }

    if ($PauseRequested -or $QuitRequested) { exit 0 }
}

if ($FailedModules.Count -gt 0) {
    Write-Host "`n=== Modules Requiring Attention ($($FailedModules.Count)) ===" -ForegroundColor Red
    $FailedModules | ForEach-Object { Write-Host "  - $_" -ForegroundColor Red }
}

if ($FixedModules.Count -gt 0) {
    Write-Host "`n=== Next: Refresh Writerside Docs for Fixed Modules ===" -ForegroundColor Cyan
    foreach ($M in $FixedModules) {
        Write-Host ".\Scripts\Docs\doc-module.ps1 -Plugin `"$($M.Plugin)`" -Module `"$($M.Module)`" -ParallelSafe"
    }
    Write-Host ".\Scripts\Docs\sync-docs.ps1"
}