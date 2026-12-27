param(
    [string]$TopicsDir = "Writerside\topics",
    [string]$ManifestPath = "Scripts\Docs\bugs-manifest.json"
)

$ErrorActionPreference = "Stop"
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)

function ConvertTo-KebabCase([string]$Name) {
    $s = [regex]::Replace($Name, '([a-z0-9])([A-Z])', '$1-$2')
    $s = [regex]::Replace($s, '([A-Z]+)([A-Z][a-z])', '$1-$2')
    return $s.ToLowerInvariant()
}

function Normalize-KeyText([string]$Text) {
    return (($Text.ToLowerInvariant() -replace '\s+', ' ').Trim())
}

# Build module slug lookup table sorted longest-first to avoid prefix collisions
$ModuleMap = New-Object System.Collections.Generic.List[PSCustomObject]
$Plugins = Get-ChildItem -Filter "*.uplugin" -Recurse -Depth 1 | Sort-Object { $_.Directory.Name }

foreach ($Uplugin in $Plugins) {
    $Plugin = $Uplugin.Directory.Name
    $SourcePath = Join-Path $Plugin "Source"
    if (-not (Test-Path $SourcePath)) { continue }

    Get-ChildItem -Path $SourcePath -Directory | ForEach-Object {
        $ModuleMap.Add([PSCustomObject]@{
            Plugin = $Plugin
            Module = $_.Name
            Slug   = (ConvertTo-KebabCase $_.Name)
        })
    }
}

$SortedModules = $ModuleMap | Sort-Object { $_.Slug.Length } -Descending

function Resolve-ModuleFromTopic([string]$FileName) {
    foreach ($Entry in $SortedModules) {
        if ($FileName.StartsWith("$($Entry.Slug)-", [System.StringComparison]::OrdinalIgnoreCase)) {
            return $Entry
        }
    }
    return $null
}

# Load existing manifest if present
$ExistingBugs = New-Object System.Collections.Generic.List[PSCustomObject]
$KnownRawKeys = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
$MaxIdNum = 0

if (Test-Path $ManifestPath) {
    $RawJson = [System.IO.File]::ReadAllText((Resolve-Path $ManifestPath).Path)
    if (-not [string]::IsNullOrWhiteSpace($RawJson)) {
        $Parsed = $RawJson | ConvertFrom-Json
        if ($Parsed.bugs) {
            foreach ($B in $Parsed.bugs) {
                $ExistingBugs.Add($B)
                if ($B.id -match '^BUG-(\d+)$') {
                    $Num = [int]$Matches[1]
                    if ($Num -gt $MaxIdNum) { $MaxIdNum = $Num }
                }
                if ($B.PSObject.Properties['rawKeys'] -and $B.rawKeys) {
                    foreach ($K in $B.rawKeys) { [void]$KnownRawKeys.Add($K) }
                }
            }
        }
    }
}

# Scan topics for <!-- BUG ... --> markers
$AddedCount = 0
Get-ChildItem -Path $TopicsDir -Filter "*.md" | Sort-Object Name | ForEach-Object {
    $File = $_
    $Text = [System.IO.File]::ReadAllText($File.FullName)
    $BugMatches = [regex]::Matches($Text, '(?si)<!--\s*BUG\b(.*?)-->')
    if ($BugMatches.Count -eq 0) { return }

    $Owner = Resolve-ModuleFromTopic $File.Name
    $PluginName = if ($Owner) { $Owner.Plugin } else { "UNKNOWN" }
    $ModuleName = if ($Owner) { $Owner.Module } else { "UNKNOWN" }

    foreach ($m in $BugMatches) {
        $LineNum = ($Text.Substring(0, $m.Index) -split "\r?\n").Count
        $Body = ($m.Groups[1].Value -replace '^\s*[:\-]\s*', '').Trim()

        if (-not $Body) {
            $After = $Text.Substring($m.Index + $m.Length)
            $NextLine = ($After -split "\r?\n" | Where-Object { $_.Trim() -ne "" } | Select-Object -First 1)
            $Body = if ($NextLine) { $NextLine.Trim() } else { "(bare BUG marker at line ${LineNum})" }
        } else {
            $Body = ($Body -replace '\s+', ' ')
        }

        $RawKey = "$($File.Name)|$(Normalize-KeyText $Body)"
        if ($KnownRawKeys.Contains($RawKey)) { continue }

        $MaxIdNum++
        $BugId = "BUG-{0:D3}" -f $MaxIdNum
        $DocRef = "$($File.Name):${LineNum}"

        $ExistingBugs.Add([PSCustomObject]@{
            id                = $BugId
            plugin            = $PluginName
            module            = $ModuleName
            docRefs           = @($DocRef)
            rawKeys           = @($RawKey)
            sourceFiles       = @()
            summary           = $Body
            severity          = ""
            apiImpact         = ""
            proposal          = ""
            suggestedDecision = ""
            decision          = "pending"
            guidance          = ""
            status            = "open"
            commit            = ""
            triaged           = $false
        })
        [void]$KnownRawKeys.Add($RawKey)
        $AddedCount++
    }
}

$ManifestObj = [PSCustomObject]@{
    schemaVersion = 1
    updatedAt     = (Get-Date).ToString("o")
    bugs          = @($ExistingBugs.ToArray())
}

$OutDir = Split-Path -Parent $ManifestPath
if ($OutDir -and -not (Test-Path $OutDir)) {
    New-Item -ItemType Directory -Path $OutDir | Out-Null
}

$FullOutPath = Join-Path (Get-Location).Path $ManifestPath
$JsonOut = ($ManifestObj | ConvertTo-Json -Depth 10) + "`n"
[System.IO.File]::WriteAllText($FullOutPath, $JsonOut,$Utf8NoBom)

Write-Host "Exported manifest: $ManifestPath (added$AddedCount new, total $($ExistingBugs.Count))." -ForegroundColor Cyan