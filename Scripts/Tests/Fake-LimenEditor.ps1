if ($args -notcontains '-LimenRunnerFixture') { throw 'This fixture is only for Test-RunLimenTests.ps1.' }
$global:LimenRunnerCapturedArguments = @($args)
$global:LimenRunnerCapturedInvocations += ,@($args)
$ReportArgument = @($args | Where-Object { $_ -like '-ReportExportPath=*' })[0]
$Report = $ReportArgument.Substring('-ReportExportPath='.Length)
if ($global:LimenRunnerFixtureMode -eq 'Missing') { $global:LASTEXITCODE = 0; return }
[void][System.IO.Directory]::CreateDirectory($Report)
$Result = @{
    succeeded = 1; failed = 0; notRun = 0; inProcess = 0; succeededWithWarnings = 0
    tests = @(@{ state = 'Success' })
}
switch ($global:LimenRunnerFixtureMode) {
    'Failed' { $Result.failed = 1 }
    'Warning' { $Result.succeededWithWarnings = 1 }
    'NotRun' { $Result.notRun = 1 }
    'InProcess' { $Result.inProcess = 1 }
    'Empty' { $Result.succeeded = 0; $Result.tests = @() }
    'LeafFailure' { $Result.tests[0].state = 'Fail' }
    'CountMismatch' { $Result.succeeded = 2 }
}
[System.IO.File]::WriteAllText((Join-Path $Report 'index.json'), ($Result | ConvertTo-Json -Depth 4))
$global:LASTEXITCODE = 0
if ($global:LimenRunnerFixtureMode -eq 'ExitFailure') { $global:LASTEXITCODE = 3 }