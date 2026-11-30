<#
.SYNOPSIS
  Compiles the Meridian editor target and runs the project's automation tests headless (no GPU needed).

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File Tools\Build\BuildAndTest.ps1
  powershell -ExecutionPolicy Bypass -File Tools\Build\BuildAndTest.ps1 -Filter Meridian.Save -Label save-only

.OUTPUTS
  Exit code 0 = build succeeded and every test passed. Logs and the JSON/HTML test report go to
  Saved\Logs\<Label>_*.log and Saved\Automation\<Label>\.
#>
param(
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [string]$Filter = 'Meridian',
    [string]$Label = (Get-Date -Format 'yyyyMMdd_HHmmss'),
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$Project = Join-Path $ProjectRoot 'Meridian.uproject'
$LogDir = Join-Path $ProjectRoot 'Saved\Logs'
$ReportDir = Join-Path $ProjectRoot "Saved\Automation\$Label"
New-Item -ItemType Directory -Force $LogDir | Out-Null

if (-not $SkipBuild) {
    $BuildLog = Join-Path $LogDir "${Label}_build.log"
    Write-Host "Building MeridianEditor (log: $BuildLog)"
    & (Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat') MeridianEditor Win64 Development "-Project=$Project" -WaitMutex *> $BuildLog
    $BuildExit = $LASTEXITCODE
    Get-Content $BuildLog | Select-String -Pattern 'error C|warning C|: error|: warning|Result:' | ForEach-Object { $_.Line }
    if ($BuildExit -ne 0) { Write-Host "BUILD FAILED (exit $BuildExit)"; exit $BuildExit }
}

$TestLog = Join-Path $LogDir "${Label}_tests.log"
Write-Host "Running automation tests matching '$Filter' (log: $TestLog)"
& (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') $Project "-ExecCmds=Automation RunTests $Filter" `
    '-TestExit=Automation Test Queue Empty' -unattended -nullrhi -nosplash -nosound -log "-abslog=$TestLog" "-ReportExportPath=$ReportDir" *> $null

$IndexPath = Join-Path $ReportDir 'index.json'
if (-not (Test-Path $IndexPath)) { Write-Host "NO TEST REPORT at $IndexPath - see $TestLog"; exit 2 }

$Report = Get-Content $IndexPath -Raw -Encoding UTF8 | ConvertFrom-Json
$Failed = @($Report.tests | Where-Object { $_.state -ne 'Success' })
foreach ($Test in $Failed) {
    Write-Host ("FAILED: {0}" -f $Test.fullTestPath)
    foreach ($Entry in $Test.entries) {
        if ($Entry.event.type -eq 'Error') { Write-Host ("    {0}" -f $Entry.event.message) }
    }
}
Write-Host ("Tests: {0} passed, {1} failed, {2} total (report: {3})" -f ($Report.tests.Count - $Failed.Count), $Failed.Count, $Report.tests.Count, $ReportDir)
if ($Failed.Count -gt 0 -or $Report.tests.Count -eq 0) { exit 1 }
exit 0
