$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$Lines = New-Object System.Collections.Generic.List[string]
$Lines.Add("# Flagged Bugs")
$Lines.Add("")

$Total = 0
Get-ChildItem "Writerside\topics\*.md" | Sort-Object Name | ForEach-Object {
    $File = $_
    $Text = [System.IO.File]::ReadAllText($File.FullName)
    $BugMatches = [regex]::Matches($Text, '(?si)<!--\s*BUG\b(.*?)-->')
    if ($BugMatches.Count -eq 0) { return }

    $Lines.Add("## $($File.Name)")
    $Lines.Add("")

    foreach ($m in $BugMatches) {
        $Total++
        $LineNum = ($Text.Substring(0, $m.Index) -split "\r?\n").Count
        $Body = ($m.Groups[1].Value -replace '^\s*[:\-]\s*', '').Trim()

        if (-not $Body) {
            $After = $Text.Substring($m.Index + $m.Length)
            $NextLine = ($After -split "\r?\n" | Where-Object { $_.Trim() -ne "" } | Select-Object -First 1)
            $Body = if ($NextLine) { $NextLine.Trim() } else { "(bare marker - check file)" }
        } else {
            $Body = ($Body -replace '\s+', ' ')
        }

        $Lines.Add("- [ ] **Line ${LineNum}:** $Body")
    }
    $Lines.Add("")
}

$Lines.Insert(1, "Total: **$Total** flagged item(s).")
$OutPath = Join-Path (Get-Location).Path "Scripts\Docs\bugs-report.md"
[System.IO.File]::WriteAllText($OutPath, ($Lines -join "`n") + "`n", $Utf8NoBom)
Write-Host "Wrote $Total bug(s) to $OutPath" -ForegroundColor Cyan