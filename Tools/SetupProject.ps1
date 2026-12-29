# Opens Unreal, runs SetupProject.py and closes it. Run it with SetupProject.bat.
# A commandlet is not enough: importing textures needs the content browser.

$ErrorActionPreference = 'Stop'

$Editor = 'M:\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe'
$Root = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$Project = Join-Path $Root 'FourFacingFear.uproject'
$Script = (Join-Path $PSScriptRoot 'SetupProject.py').Replace('\', '/')
$Result = Join-Path $Root 'Saved\SetupProject.txt'

if (-not (Test-Path -LiteralPath $Editor)) {
    Write-Host "Unreal was not found: $Editor"
    exit 1
}
if (Get-Process -Name 'UnrealEditor' -ErrorAction SilentlyContinue) {
    Write-Host 'Close Unreal first, then run this again.'
    exit 1
}
if (Test-Path -LiteralPath $Result) { Remove-Item -LiteralPath $Result }

Write-Host 'Creating the meshes, sounds and levels. Unreal opens, then closes by itself: do not touch it. It takes a few minutes.'
$Arguments = "`"$Project`" -ExecutePythonScript=`"$Script`" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities " +
    "-dpcvars=Interchange.FeatureFlags.Import.FBX=0 -unattended -nosplash -nosteam -abslog=`"$(Join-Path $Root 'Saved\Logs\SetupProject.log')`""
$Process = Start-Process -FilePath $Editor -ArgumentList $Arguments -PassThru

# Unreal has one minute to close once the result is written
$CloseBefore = $null
while (-not $Process.HasExited) {
    Start-Sleep -Seconds 1
    if (-not $CloseBefore -and (Test-Path -LiteralPath $Result)) { $CloseBefore = (Get-Date).AddMinutes(1) }
    if ($CloseBefore -and (Get-Date) -gt $CloseBefore) {
        Stop-Process -Id $Process.Id -Force
        break
    }
}

Write-Host ''
if (Test-Path -LiteralPath $Result) {
    Get-Content -LiteralPath $Result
} else {
    Write-Host 'FAILED: the script did not run. See Saved\Logs\SetupProject.log'
}
