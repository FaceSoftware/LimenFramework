param(
    [string]$ManifestPath = "Scripts\Bugs\bugs-manifest.json",
    [string[]]$Severity = @(),
    [string[]]$ApiImpact = @(),
    [string[]]$IncludePlugins = @(),
    [string[]]$IncludeModules = @(),
    [string]$SuggestedDecision = "",
    [switch]$IncludeReviewed,
    [switch]$ListOnly
)

$ErrorActionPreference = "Stop"
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$RepoRoot = (Get-Location).Path
$FullManifestPath = Join-Path $RepoRoot $ManifestPath

if (-not (Test-Path $FullManifestPath)) {
    throw "Manifest not found: $FullManifestPath"
}

$Manifest = ([System.IO.File]::ReadAllText($FullManifestPath)) | ConvertFrom-Json
$AllBugs = @($Manifest.bugs)

$SeverityRank = @{ high = 1; medium = 2; low = 3 }

$Queue = @($AllBugs | Where-Object {
    ($_.status -eq "open") -and
            ($IncludeReviewed -or $_.decision -eq "pending") -and
            ($Severity.Count -eq 0 -or $Severity -contains $_.severity) -and
            ($ApiImpact.Count -eq 0 -or $ApiImpact -contains $_.apiImpact) -and
            ($IncludePlugins.Count -eq 0 -or $IncludePlugins -contains $_.plugin) -and
            ($IncludeModules.Count -eq 0 -or $IncludeModules -contains $_.module -or $IncludeModules -contains "$($_.plugin)/$($_.module)") -and
            ([string]::IsNullOrWhiteSpace($SuggestedDecision) -or $_.suggestedDecision -eq $SuggestedDecision)
} | Sort-Object `
    { if ($SeverityRank.ContainsKey($_.severity)) { $SeverityRank[$_.severity] } else { 9 } }, `
    plugin, `
    module, `
    id)

if ($Queue.Count -eq 0) {
    Write-Host "No bugs match your filter." -ForegroundColor DarkGray
    exit 0
}

if ($ListOnly) {
    foreach ($B in $Queue) {
        $Src = if ($B.sourceFiles -and $B.sourceFiles.Count -gt 0) { $B.sourceFiles[0] } else { "(no source)" }
        Write-Host "`n[$($B.id)] $($B.plugin)/$($B.module) | sev=$($B.severity) | api=$($B.apiImpact) | suggested=$($B.suggestedDecision) | decision=$($B.decision)" -ForegroundColor Cyan
        Write-Host "  Source:   $Src" -ForegroundColor DarkGray
        Write-Host "  Summary:  $($B.summary)"
        Write-Host "  Proposal: $($B.proposal)" -ForegroundColor Gray
    }
    Write-Host "`nListed $($Queue.Count) bug(s)." -ForegroundColor Yellow
    exit 0
}

function Save-Manifest {
    $OutObj = [PSCustomObject]@{
        schemaVersion = 1
        updatedAt     = (Get-Date).ToString("o")
        bugs          = $AllBugs
    }
    [System.IO.File]::WriteAllText($FullManifestPath, ($OutObj | ConvertTo-Json -Depth 10) + "`n", $Utf8NoBom)
}

function Show-SourceSnippets([string[]]$SourceRefs) {
    if (-not $SourceRefs -or $SourceRefs.Count -eq 0) {
        Write-Host "No source files recorded for this bug." -ForegroundColor DarkGray
        return
    }
    foreach ($Ref in $SourceRefs) {
        $RelPath = $Ref
        $TargetLine = 0
        if ($Ref -match '^(.*):(\d+)$') {
            $RelPath = $Matches[1]
            $TargetLine = [int]$Matches[2]
        }
        $AbsPath = Join-Path $RepoRoot ($RelPath -replace '/', '\')
        if (-not (Test-Path $AbsPath)) {
            Write-Host "  File not found: $RelPath" -ForegroundColor Red
            continue
        }
        $Lines = [System.IO.File]::ReadAllLines($AbsPath)
        $Start = if ($TargetLine -gt 0) { [Math]::Max(1, $TargetLine - 8) } else { 1 }
        $End = if ($TargetLine -gt 0) { [Math]::Min($Lines.Count, $TargetLine + 10) } else { [Math]::Min($Lines.Count, 30) }

        Write-Host "`n--- ${RelPath} (lines ${Start}-${End}) ---" -ForegroundColor DarkCyan
        for ($i = $Start; $i -le $End; $i++) {
            $Prefix = if ($i -eq $TargetLine) { ">>> " } else { "    " }
            $Color = if ($i -eq $TargetLine) { "Yellow" } else { "Gray" }
            Write-Host ("{0}{1,4}: {2}" -f $Prefix, $i, $Lines[$i - 1]) -ForegroundColor $Color
        }
    }
}

$ReviewedThisSession = 0

for ($idx = 0; $idx -lt $Queue.Count; $idx++) {
    $B = $Queue[$idx]
    $Pos = "$($idx + 1)/$($Queue.Count)"
    $SevColor = switch ($B.severity) {
        "high"   { "Red" }
        "medium" { "Yellow" }
        default  { "Gray" }
    }

    Write-Host "`n================================================================" -ForegroundColor DarkGray
    Write-Host "[$Pos] $($B.id) | $($B.plugin) / $($B.module)" -ForegroundColor Cyan
    Write-Host "Severity: $($B.severity) | API Impact: $($B.apiImpact) | Suggested: $($B.suggestedDecision) | Current: $($B.decision)" -ForegroundColor $SevColor
    if ($B.sourceFiles -and $B.sourceFiles.Count -gt 0) {
        Write-Host "Source:   $($B.sourceFiles -join ', ')" -ForegroundColor DarkCyan
    }
    Write-Host "Docs:     $($B.docRefs -join ', ')" -ForegroundColor DarkGray
    Write-Host "`nProblem:" -ForegroundColor White
    Write-Host "  $($B.summary)"
    Write-Host "`nProposed Fix:" -ForegroundColor White
    Write-Host "  $($B.proposal)" -ForegroundColor Gray
    if (-not [string]::IsNullOrWhiteSpace($B.guidance)) {
        Write-Host "`nExisting Guidance:" -ForegroundColor Green
        Write-Host "  $($B.guidance)"
    }

    $KeepPrompting = $true
    while ($KeepPrompting) {
        $PromptText = "`n[f]ix | [g]uide+fix | [p]false-pos | [w]ontfix | [m]anual | [o]pen code | [s]kip | [q]uit"
        $Choice = (Read-Host $PromptText).Trim().ToLowerInvariant()

        switch ($Choice) {
            "o" {
                Show-SourceSnippets $B.sourceFiles
            }
            "f" {
                $B.decision = "fix"
                Save-Manifest
                $ReviewedThisSession++
                Write-Host "-> Marked: fix" -ForegroundColor Green
                $KeepPrompting = $false
            }
            "g" {
                $Guide = (Read-Host "Enter guidance for Junie").Trim()
                if (-not [string]::IsNullOrWhiteSpace($Guide)) {
                    $B.guidance = $Guide
                }
                $B.decision = "fix"
                Save-Manifest
                $ReviewedThisSession++
                Write-Host "-> Marked: fix (with guidance)" -ForegroundColor Green
                $KeepPrompting = $false
            }
            "p" {
                $B.decision = "false-positive"
                Save-Manifest
                $ReviewedThisSession++
                Write-Host "-> Marked: false-positive" -ForegroundColor DarkYellow
                $KeepPrompting = $false
            }
            "w" {
                $B.decision = "wontfix"
                Save-Manifest
                $ReviewedThisSession++
                Write-Host "-> Marked: wontfix" -ForegroundColor DarkGray
                $KeepPrompting = $false
            }
            "m" {
                $B.decision = "manual"
                Save-Manifest
                $ReviewedThisSession++
                Write-Host "-> Marked: manual" -ForegroundColor Magenta
                $KeepPrompting = $false
            }
            "s" {
                Write-Host "-> Skipped (remains $($B.decision))" -ForegroundColor DarkGray
                $KeepPrompting = $false
            }
            "q" {
                Write-Host "`nSaved $ReviewedThisSession decision(s) to $ManifestPath." -ForegroundColor Cyan
                exit 0
            }
            default {
                Write-Host "Invalid key." -ForegroundColor Red
            }
        }
    }
}

Write-Host "`nFinished reviewing queue ($ReviewedThisSession decision(s) saved)." -ForegroundColor Cyan