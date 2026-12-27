$m = ([System.IO.File]::ReadAllText((Resolve-Path "Scripts\Docs\bugs-manifest.json").Path)) | ConvertFrom-Json
$bugs = @($m.bugs)

Write-Host "Total: $($bugs.Count) | Untriaged: $(($bugs | Where-Object { -not $_.triaged }).Count)" -ForegroundColor Cyan

Write-Host "`nBy suggestedDecision:" -ForegroundColor Yellow
$bugs | Group-Object suggestedDecision | Sort-Object Count -Descending | Format-Table Name, Count -AutoSize

$real = @($bugs | Where-Object { $_.suggestedDecision -eq "fix" })
Write-Host "Real bugs by severity:" -ForegroundColor Yellow
$real | Group-Object severity | Sort-Object Count -Descending | Format-Table Name, Count -AutoSize

Write-Host "Real bugs by apiImpact:" -ForegroundColor Yellow
$real | Group-Object apiImpact | Sort-Object Count -Descending | Format-Table Name, Count -AutoSize

Write-Host "Top 10 modules (real bugs):" -ForegroundColor Yellow
$real | Group-Object { "$($_.plugin)/$($_.module)" } | Sort-Object Count -Descending | Select-Object -First 10 | Format-Table Name, Count -AutoSize