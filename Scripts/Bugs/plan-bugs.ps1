param(
    [string]$ManifestPath = "Scripts\Bugs\bugs-manifest.json",
    [string]$Model = "claude-sonnet-5-6",
    [string[]]$IncludePlugins = @(),
    [string[]]$IncludeModules = @(),
    [int]$MaxParallel = 4,
    [switch]$Force,
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$RepoRoot = (Get-Location).Path
$LogDir = Join-Path $PSScriptRoot "logs"
$FullManifestPath = Join-Path $RepoRoot $ManifestPath

if (-not (Test-Path $FullManifestPath)) {
    throw "Manifest not found: $FullManifestPath. Run export-bugs.ps1 first."
}

$JunieData = if ($env:JUNIE_DATA_DIR) { $env:JUNIE_DATA_DIR } elseif ($env:JUNIE_DATA) { $env:JUNIE_DATA } else { Join-Path $env:USERPROFILE ".local\share\junie" }
$JunieVersion = (Get-Content (Join-Path $JunieData "current") -Raw).Trim()
$JunieExe = Join-Path $JunieData "versions\$JunieVersion\junie\junie.exe"
if (-not (Test-Path $JunieExe)) {
    throw "Junie binary not found: $JunieExe"
}

$Manifest = ([System.IO.File]::ReadAllText($FullManifestPath)) | ConvertFrom-Json
$AllBugs = @($Manifest.bugs)

$ToTriage = $AllBugs | Where-Object {
    ($_.status -eq "open") -and
            ($_.plugin -ne "UNKNOWN") -and
            ($_.module -ne "UNKNOWN") -and
            ($Force -or -not $_.triaged) -and
            ($IncludePlugins.Count -eq 0 -or $IncludePlugins -contains $_.plugin) -and
            ($IncludeModules.Count -eq 0 -or $IncludeModules -contains $_.module -or $IncludeModules -contains "$($_.plugin)/$($_.module)")
}

$Groups = @($ToTriage | Group-Object { "$($_.plugin)|$($_.module)" } | Sort-Object Name)

if ($Groups.Count -eq 0) {
    Write-Host "No untriaged open bugs match your filter." -ForegroundColor DarkGray
    exit 0
}

if ($DryRun) {
    Write-Host "`n[DRY RUN] Modules=$($Groups.Count) | Bugs=$($ToTriage.Count) | Model=$Model | MaxParallel=$MaxParallel" -ForegroundColor Yellow
    foreach ($G in $Groups) {
        $Parts = $G.Name -split '\|'
        Write-Host "  [DRY RUN] $($Parts[0]) / $($Parts[1]) ($($G.Count) bug(s))" -ForegroundColor DarkYellow
    }
    exit 0
}

if (-not (Test-Path $LogDir)) {
    New-Item -ItemType Directory -Path $LogDir | Out-Null
}

$PreStatus = (@(git status --porcelain -- ':(exclude)Scripts/Docs') -join "`n")

Write-Host "`nTriaging $($ToTriage.Count) bug(s) across $($Groups.Count) module(s) (Model=$Model, MaxParallel=$MaxParallel)..." -ForegroundColor Magenta

$ActiveJobs = @()
$CompletedPlans = New-Object System.Collections.Generic.List[PSCustomObject]
$Failed = @()
$CompletedCount = 0
$SuccessCount = 0
$ConsecutiveFailures = 0
$AbortedEarly = $false
$NextIndex = 0

try {
    while ((-not $AbortedEarly -and $NextIndex -lt $Groups.Count) -or $ActiveJobs.Count -gt 0) {
        while (-not $AbortedEarly -and $NextIndex -lt $Groups.Count -and $ActiveJobs.Count -lt $MaxParallel) {
            $G = $Groups[$NextIndex]
            $NextIndex++
            $Parts = $G.Name -split '\|'
            $Plugin = $Parts[0]
            $Module = $Parts[1]

            $PromptFileRel = "Scripts/Docs/logs/prompt-$Plugin-$Module.txt"
            $PromptFileAbs = Join-Path $RepoRoot ($PromptFileRel -replace '/', '\')
            $PlanFileRel = "Scripts/Docs/logs/plan-$Plugin-$Module.json"
            $PlanFileAbs = Join-Path $RepoRoot ($PlanFileRel -replace '/', '\')
            $LogFile = Join-Path $LogDir "plan-$Plugin-$Module.log"
            if (Test-Path $PlanFileAbs) { Remove-Item $PlanFileAbs -Force }

            $BugBullets = ($G.Group | ForEach-Object {
                $Refs = ($_.docRefs -join ", ")
                "- $($_.id) [$Refs]: $($_.summary)"
            }) -join "`n"

            $Prompt = @"
Perform a READ-ONLY bug triage for Unreal Engine module '$Module' inside plugin '$Plugin'.

Candidate bugs extracted from documentation:
$BugBullets

Instructions:
1. Read ONLY this prompt file ($PromptFileRel), $Plugin/Source/$Module/, and the specific Writerside/topics/ files cited above if you need extra context.
2. Verify every candidate bug against the actual C++ headers and .cpp implementations.
3. Deduplicate candidate IDs that refer to the exact same root cause in C++ by grouping them into one item's "mergedIds".
4. Every single input bug ID listed above MUST appear in exactly one item's "mergedIds".
5. Write ONLY the JSON file '$PlanFileRel' (UTF-8, valid JSON, no markdown code fences) with this exact schema:
{
  "items": [
    {
      "mergedIds": ["BUG-001", "BUG-002"],
      "isRealBug": true,
      "severity": "high",
      "apiImpact": "internal-only",
      "sourceFiles": ["$Plugin/Source/$Module/Private/Example.cpp:42"],
      "summary": "Concise root-cause summary verified from C++",
      "proposal": "Concrete fix plan describing the exact C++ change (or why it is a false positive if isRealBug is false)"
    }
  ]
}
Allowed severity values: "high", "medium", "low".
Allowed apiImpact values: "internal-only", "header-addition", "breaking-api", "none".

STRICT BOUNDARY: Do NOT edit, create, or delete ANY .h, .cpp, .cs, .uplugin, or Writerside/ files. Only write '$PlanFileRel'.
"@

            [System.IO.File]::WriteAllText($PromptFileAbs, $Prompt + "`n", $Utf8NoBom)
            $CliArg = "Read $PromptFileRel and execute all instructions inside it exactly."

            Write-Host "[START $NextIndex/$($Groups.Count)] $Plugin / $Module ($($G.Count) bug(s))" -ForegroundColor Cyan

            $Job = Start-Job -ScriptBlock {
                param($Root, $Junie, $M, $ArgText, $Log, $PlanAbs)
                $ErrorActionPreference = "Stop"
                try {
                    Set-Location $Root
                    $env:EJ_RUNNER_PWD = $Root
                    $PrevEAP = $ErrorActionPreference
                    $ErrorActionPreference = "Continue"
                    try {
                        $global:LASTEXITCODE = 0
                        & $Junie --auth="$env:JUNIE_API_KEY" --trust-project --model $M --log-prompt-usage $ArgText 2>&1 |
                                ForEach-Object {
                                    if ($_ -is [System.Management.Automation.ErrorRecord]) {
                                        $_.Exception.Message
                                    } else {
                                        "$_"
                                    }
                                } | Out-File -FilePath $Log -Encoding UTF8
                        $ExitCode = $LASTEXITCODE
                    } finally {
                        $ErrorActionPreference = $PrevEAP
                    }

                    if ($ExitCode -ne 0) {
                        throw "Junie exited with code $ExitCode"
                    }
                    if (-not (Test-Path $PlanAbs)) {
                        throw "Expected plan JSON was not created: $PlanAbs"
                    }
                } catch {
                    ($_ | Out-String) | Out-File -FilePath $Log -Append -Encoding UTF8
                    throw
                }
            } -ArgumentList $RepoRoot, $JunieExe, $Model, $CliArg, $LogFile, $PlanFileAbs

            $ActiveJobs += [PSCustomObject]@{
                Job         = $Job
                Plugin      = $Plugin
                Module      = $Module
                LogFile     = $LogFile
                PlanFileAbs = $PlanFileAbs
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
                $SuccessCount++
                $ConsecutiveFailures = 0
                Write-Host "[DONE  $CompletedCount/$($Groups.Count)] $($Entry.Plugin) / $($Entry.Module)" -ForegroundColor Green
                $CompletedPlans.Add($Entry)
            } else {
                $ConsecutiveFailures++
                $Detail = if ($Reason) { " ($Reason)" } else { "" }
                Write-Host "[ERROR $CompletedCount/$($Groups.Count)] $($Entry.Plugin) / $($Entry.Module)$Detail -> see $($Entry.LogFile)" -ForegroundColor Red
                $Failed += "$($Entry.Plugin)/$($Entry.Module)"
            }
        }
        $ActiveJobs = $StillRunning

        if (-not $AbortedEarly -and $SuccessCount -eq 0 -and $ConsecutiveFailures -ge [Math]::Min(3, $Groups.Count)) {
            Write-Host "`n[ABORT] First $ConsecutiveFailures job(s) failed with zero successes. Stopping early so you can inspect the logs." -ForegroundColor Red
            $AbortedEarly = $true
            break
        }
    }
} finally {
    foreach ($Entry in $ActiveJobs) {
        Stop-Job $Entry.Job -ErrorAction SilentlyContinue
        Remove-Job $Entry.Job -Force -ErrorAction SilentlyContinue
    }
}

# Merge triage JSON outputs deterministically back into bugs-manifest.json
$BugById = @{}
foreach ($B in $AllBugs) { $BugById[$B.id] = $B }
$AbsorbedIds = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)

foreach ($PlanEntry in $CompletedPlans) {
    try {
        $PlanData = ([System.IO.File]::ReadAllText($PlanEntry.PlanFileAbs)) | ConvertFrom-Json
    } catch {
        Write-Host "[ERROR] Invalid JSON in $($PlanEntry.PlanFileAbs): $($_.Exception.Message)" -ForegroundColor Red
        $Failed += "$($PlanEntry.Plugin)/$($PlanEntry.Module) (invalid JSON)"
        continue
    }

    if (-not $PlanData.items) { continue }

    foreach ($Item in $PlanData.items) {
        $Ids = @($Item.mergedIds | Where-Object { $BugById.ContainsKey($_) })
        if ($Ids.Count -eq 0) { continue }

        $Primary = $BugById[$Ids[0]]
        $DocRefSet = New-Object System.Collections.Generic.List[string]
        $RawKeySet = New-Object System.Collections.Generic.List[string]

        foreach ($Id in $Ids) {
            $Src = $BugById[$Id]
            foreach ($R in @($Src.docRefs)) {
                if ($R -and -not $DocRefSet.Contains($R)) { $DocRefSet.Add($R) }
            }
            foreach ($K in @($Src.rawKeys)) {
                if ($K -and -not $RawKeySet.Contains($K)) { $RawKeySet.Add($K) }
            }
            if ($Id -ne $Primary.id) { [void]$AbsorbedIds.Add($Id) }
        }

        $Primary.docRefs = @($DocRefSet.ToArray())
        $Primary.rawKeys = @($RawKeySet.ToArray())
        $Primary.sourceFiles = @($Item.sourceFiles | Where-Object { $_ })
        if ($Item.summary) { $Primary.summary = [string]$Item.summary }
        if ($Item.severity) { $Primary.severity = [string]$Item.severity }
        if ($Item.apiImpact) { $Primary.apiImpact = [string]$Item.apiImpact }
        if ($Item.proposal) { $Primary.proposal = [string]$Item.proposal }
        $Primary.suggestedDecision = if ($Item.isRealBug -eq $false) { "false-positive" } else { "fix" }
        $Primary.triaged = $true
    }
}

$FinalBugs = @($AllBugs | Where-Object { -not $AbsorbedIds.Contains($_.id) })

$ManifestObj = [PSCustomObject]@{
    schemaVersion = 1
    updatedAt     = (Get-Date).ToString("o")
    bugs          = $FinalBugs
}

[System.IO.File]::WriteAllText($FullManifestPath, ($ManifestObj | ConvertTo-Json -Depth 10) + "`n", $Utf8NoBom)
Write-Host "`nUpdated $ManifestPath (deduplicated $($AbsorbedIds.Count) duplicate(s), remaining: $($FinalBugs.Count))." -ForegroundColor Cyan

$PostStatus = (@(git status --porcelain -- ':(exclude)Scripts/Docs') -join "`n")
if ($PostStatus -ne $PreStatus) {
    Write-Warning "Triage workers modified files outside Scripts/Docs! Inspect with 'git status'."
}

if ($Failed.Count -gt 0 -or $AbortedEarly) {
    Write-Host "Finished with $($Failed.Count) error(s): $($Failed -join ', ')" -ForegroundColor Red
    exit 1
}