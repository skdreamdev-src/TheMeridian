<#
.SYNOPSIS
  Release-candidate smoke test for a packaged Shipping build (decision 0020): launches it headless, waits for the
  main menu (the game writes a marker file when it is up, then quits on its own) and checks the exit code.

.DESCRIPTION
  Shipping builds compile the autoplay out, so this is the check that the release configuration boots, loads the
  main menu map and its content (the original gate prop included) and exits cleanly. It does not replace the
  full-campaign autoplay, which runs on the Development package.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File Tools\Build\RunShippingSmoke.ps1 -GameExe D:\Builds\MeridianShipping\Windows\Meridian.exe
#>
param(
    [Parameter(Mandatory = $true)][string]$GameExe,
    [int]$TimeoutSeconds = 300
)

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$Marker = Join-Path $ProjectRoot 'Saved\Smoke\shipping_smoke.txt'
New-Item -ItemType Directory -Force (Split-Path $Marker) | Out-Null
Remove-Item $Marker -ErrorAction SilentlyContinue

$Arguments = @('-nullrhi', '-nosound', '-unattended', '-nosplash', '-MeridianSmokeQuit', "-MeridianSmokeFile=`"$Marker`"")
$Started = Get-Date
$Process = Start-Process -FilePath $GameExe -ArgumentList $Arguments -PassThru -NoNewWindow
$null = $Process.Handle  # PowerShell 5.1 keeps ExitCode only if the handle was opened while the process ran
if (-not $Process.WaitForExit($TimeoutSeconds * 1000)) {
    $Process.Kill()
    Write-Host "Shipping smoke: FAILED (no exit within $TimeoutSeconds s)"
    exit 1
}
$Seconds = [int]((Get-Date) - $Started).TotalSeconds
$Text = if (Test-Path $Marker) { (Get-Content $Marker -Raw).Trim() } else { '' }
if ($Process.ExitCode -eq 0 -and $Text -like 'main menu shown*') {
    Write-Host "Shipping smoke: PASSED in $Seconds s (exit 0; marker: $Text)"
    exit 0
}
Write-Host "Shipping smoke: FAILED (exit $($Process.ExitCode); marker: '$Text')"
exit 1
