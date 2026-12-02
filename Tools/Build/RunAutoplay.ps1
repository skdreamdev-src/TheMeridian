<#
.SYNOPSIS
  Plays the vertical slice end to end in the real game, headless (no GPU): UMeridianAutoplaySubsystem.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File Tools\Build\RunAutoplay.ps1
  powershell -ExecutionPolicy Bypass -File Tools\Build\RunAutoplay.ps1 -GameExe "D:\Builds\Meridian\Windows\Meridian.exe"
  powershell -ExecutionPolicy Bypass -File Tools\Build\RunAutoplay.ps1 -NoSound

.OUTPUTS
  Exit code 0 = every step passed. Report: Saved\Autoplay\<Label>.json; log: Saved\Logs\<Label>_autoplay.log.
  Without -GameExe the editor binaries run the game (-game); with -GameExe a packaged build is tested.
  Audio runs on the engine's non-realtime renderer (-DeterministicAudio): real audio components are created
  and mixed, but nothing is sent to the speakers. -NoSound runs without any audio device instead.
#>
param(
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [string]$GameExe = '',
    [string]$Label = ('autoplay_' + (Get-Date -Format 'yyyyMMdd_HHmmss')),
    [switch]$NoSound,
    # Render and save evidence (stills, video frames, captions in the report) to this directory.
    [string]$Capture = ''
)

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$Project = Join-Path $ProjectRoot 'Meridian.uproject'
$ReportDir = Join-Path $ProjectRoot 'Saved\Autoplay'
$Report = Join-Path $ReportDir "$Label.json"
$Log = Join-Path $ProjectRoot "Saved\Logs\${Label}_autoplay.log"
New-Item -ItemType Directory -Force $ReportDir, (Split-Path $Log) | Out-Null
Remove-Item $Report -ErrorAction SilentlyContinue

$AudioMode = $(if ($NoSound) { '-nosound' } else { '-DeterministicAudio' })
# -Capture <dir>: render (1280x720, windowed) and save evidence stills and video frames there.
# @(...) keeps a one-item list a list (a bare '-nullrhi' would turn the + below into string concatenation).
$Render = @(if ($Capture) { '-windowed', '-ResX=1280', '-ResY=720', "-MeridianCapture=$Capture" } else { '-nullrhi' })
$Common = $Render + @($AudioMode, '-unattended', '-nosplash', '-MeridianAutoplay', '-MeridianNewGame',
    '-MeridianSaveSlots=Autoplay', "-MeridianAutoplayReport=$Report", '-log', "-abslog=$Log")
if ($GameExe) {
    # A packaged game is a GUI-subsystem program: PowerShell does not wait for it with the call operator.
    $Quoted = $Common | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }
    $Process = Start-Process -FilePath $GameExe -ArgumentList $Quoted -Wait -PassThru -NoNewWindow
    $Exit = $Process.ExitCode
} else {
    & (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') $Project '-game' @Common *> $null
    $Exit = $LASTEXITCODE
}

if (-not (Test-Path $Report)) { Write-Host "NO AUTOPLAY REPORT (exit $Exit) - see $Log"; exit 2 }
$Data = Get-Content $Report -Raw -Encoding UTF8 | ConvertFrom-Json
foreach ($Step in $Data.steps) {
    Write-Host ("[{0}] {1} ({2:N1}s) {3}" -f ($(if ($Step.passed) { 'PASS' } else { 'FAIL' })), $Step.name, $Step.seconds, $Step.note)
}
Write-Host ("Autoplay: {0}/{1} steps, {2} (exit {3}) - {4}" -f $Data.stepsPassed, $Data.stepsTotal, $Data.reason, $Exit, $Report)
if ($Data.passed -and $Exit -eq 0) { exit 0 } else { exit 1 }
