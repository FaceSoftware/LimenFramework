param(
    [string]$TreePath = "Writerside\lf.tree",
    [string]$TopicsDir = "Writerside\topics"
)

$ErrorActionPreference = "Stop"

function ConvertTo-KebabCase([string]$Name) {
    $s = [regex]::Replace($Name, '([a-z0-9])([A-Z])', '$1-$2')
    $s = [regex]::Replace($s, '([A-Z]+)([A-Z][a-z])', '$1-$2')
    return $s.ToLowerInvariant()
}

if (-not (Test-Path $TreePath)) {
    Write-Error "Tree file not found: $TreePath"
    exit 1
}

# Preserve XML declaration + DOCTYPE header safely without triggering network DTD fetch
$RawTree = Get-Content $TreePath -Raw
$HeaderMatch = [regex]::Match($RawTree, '(?s)^(.*?)(?=<instance-profile\b)')
$XmlHeader = if ($HeaderMatch.Success) { $HeaderMatch.Groups[1].Value } else { "<?xml version=`"1.0`" encoding=`"UTF-8`"?>`n" }

$ReaderSettings = New-Object System.Xml.XmlReaderSettings
$ReaderSettings.DtdProcessing = [System.Xml.DtdProcessing]::Ignore
$ReaderSettings.XmlResolver = $null

$XmlDoc = New-Object System.Xml.XmlDocument
$XmlDoc.XmlResolver = $null
$StringReader = New-Object System.IO.StringReader($RawTree)
$XmlReader = [System.Xml.XmlReader]::Create($StringReader, $ReaderSettings)
$XmlDoc.Load($XmlReader)
$XmlReader.Close()

$Root = $XmlDoc.DocumentElement
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)

function Get-OrCreateTocElement([System.Xml.XmlElement]$Parent, [string]$AttrName, [string]$AttrValue) {
    $Existing = $Parent.ChildNodes | Where-Object { $_.NodeType -eq 'Element' -and $_.LocalName -eq 'toc-element' -and $_.GetAttribute($AttrName) -eq $AttrValue } | Select-Object -First 1
    if ($Existing) { return $Existing }
    $El = $XmlDoc.CreateElement("toc-element")
    $El.SetAttribute($AttrName, $AttrValue)
    [void]$Parent.AppendChild($El)
    return $El
}

function Sync-Group([System.Xml.XmlElement]$ModuleEl, [string]$Title, [string[]]$TopicFiles) {
    $Existing = $ModuleEl.ChildNodes | Where-Object { $_.NodeType -eq 'Element' -and $_.LocalName -eq 'toc-element' -and $_.GetAttribute("toc-title") -eq $Title } | Select-Object -First 1
    if (-not $TopicFiles -or $TopicFiles.Count -eq 0) {
        if ($Existing) { [void]$ModuleEl.RemoveChild($Existing) }
        return
    }
    if (-not $Existing) {
        $Existing = $XmlDoc.CreateElement("toc-element")
        $Existing.SetAttribute("toc-title", $Title)
        [void]$ModuleEl.AppendChild($Existing)
    }
    $Existing.RemoveAll()
    $Existing.SetAttribute("toc-title", $Title)
    foreach ($File in ($TopicFiles | Sort-Object)) {
        $Child = $XmlDoc.CreateElement("toc-element")
        $Child.SetAttribute("topic", $File)
        [void]$Existing.AppendChild($Child)
    }
}

$Plugins = Get-ChildItem -Filter "*.uplugin" -Recurse -Depth 1 | Sort-Object { $_.Directory.Name }

foreach ($UpluginFile in $Plugins) {
    $Plugin = $UpluginFile.Directory.Name
    $PluginSlug = ConvertTo-KebabCase $Plugin
    $PluginOverview = "$PluginSlug-overview.md"
    $PluginOverviewPath = Join-Path $TopicsDir $PluginOverview

    $SourcePath = Join-Path $Plugin "Source"
    if (-not (Test-Path $SourcePath)) { continue }

    $Modules = Get-ChildItem -Path $SourcePath -Directory | Select-Object -ExpandProperty Name | Sort-Object
    $DocumentedModules = @()

    foreach ($Module in $Modules) {
        $ModuleSlug = ConvertTo-KebabCase $Module
        $ModuleOverview = "$ModuleSlug-module-overview.md"

        if (-not (Test-Path (Join-Path $TopicsDir $ModuleOverview))) {
            if ($ModuleSlug -ne $PluginSlug -and (Test-Path (Join-Path $TopicsDir "$ModuleSlug-overview.md"))) {
                $ModuleOverview = "$ModuleSlug-overview.md"
            } else {
                continue
            }
        }

        $DocumentedModules += [PSCustomObject]@{
            Name     = $Module
            Slug     = $ModuleSlug
            Overview = $ModuleOverview
        }
    }

    if ($DocumentedModules.Count -eq 0) { continue }

    # Ensure plugin hub exists and links all documented modules
    if (-not (Test-Path $PluginOverviewPath)) {
        $Meta = Get-Content $UpluginFile.FullName -Raw | ConvertFrom-Json
        $Desc = if ($Meta.Description) { $Meta.Description } else { "Overview of the $Plugin plugin." }
        $Lines = @(
            "# $Plugin",
            "",
            $Desc,
            "",
            "## Modules",
            ""
        )
        foreach ($M in $DocumentedModules) {
            $Lines += "- [$($M.Name)]($($M.Overview))"
        }
        [System.IO.File]::WriteAllText((Join-Path (Resolve-Path $TopicsDir).Path $PluginOverview), ($Lines -join "`n") + "`n", $Utf8NoBom)
        Write-Host "Created plugin hub: $PluginOverview" -ForegroundColor Green
    } else {
        $HubContent = [System.IO.File]::ReadAllText((Resolve-Path $PluginOverviewPath).Path)
        $MissingLinks = @()
        foreach ($M in $DocumentedModules) {
            if ($HubContent -notmatch [regex]::Escape($M.Overview)) {
                $MissingLinks += "- [$($M.Name)]($($M.Overview))"
            }
        }
        if ($MissingLinks.Count -gt 0) {
            $Updated = $HubContent.TrimEnd() + "`n" + ($MissingLinks -join "`n") + "`n"
            [System.IO.File]::WriteAllText((Resolve-Path $PluginOverviewPath).Path, $Updated, $Utf8NoBom)
            Write-Host "Appended $($MissingLinks.Count) module link(s) to $PluginOverview" -ForegroundColor Green
        }
    }

    # Sync plugin and module entries in lf.tree
    $PluginEl = Get-OrCreateTocElement $Root "topic" $PluginOverview

    foreach ($M in $DocumentedModules) {
        $ModuleEl = Get-OrCreateTocElement $PluginEl "topic" $M.Overview

        $Systems = Get-ChildItem -Path $TopicsDir -Filter "$($M.Slug)-system-*.md" | Select-Object -ExpandProperty Name
        $QuickStarts = Get-ChildItem -Path $TopicsDir -Filter "$($M.Slug)-quickstart-*.md" | Select-Object -ExpandProperty Name
        $Apis = Get-ChildItem -Path $TopicsDir -Filter "$($M.Slug)-api-*.md" | Select-Object -ExpandProperty Name

        Sync-Group $ModuleEl "Systems" $Systems
        Sync-Group $ModuleEl "Quick Start" $QuickStarts
        Sync-Group $ModuleEl "API Reference" $Apis
    }
}

# Format and save lf.tree cleanly
$WriterSettings = New-Object System.Xml.XmlWriterSettings
$WriterSettings.Indent = $true
$WriterSettings.IndentChars = "    "
$WriterSettings.OmitXmlDeclaration = $true
$WriterSettings.NewLineChars = "`n"

$OutBuilder = New-Object System.Text.StringBuilder
$XmlWriter = [System.Xml.XmlWriter]::Create($OutBuilder, $WriterSettings)
$XmlDoc.DocumentElement.WriteTo($XmlWriter)
$XmlWriter.Flush()
$XmlWriter.Close()

$FinalXml = $XmlHeader + $OutBuilder.ToString() + "`n"
[System.IO.File]::WriteAllText((Resolve-Path $TreePath).Path, $FinalXml, $Utf8NoBom)
Write-Host "Synced $TreePath successfully." -ForegroundColor Cyan