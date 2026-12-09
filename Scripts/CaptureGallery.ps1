param([Parameter(Mandatory=$true)][string]$EngineRoot)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$log = Join-Path $projectRoot 'Saved\Logs\GalleryCapture.log'
New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
$args = @('"'+$projectRoot+'\VTuberLab.uproject"', '/Game/VTuberTests/L_ExpressionGallery',
    '-game', '-RenderOffscreen', '-unattended', '-nosound', '-NoLiveCoding', '-VTuberCapture',
    '-ResX=1600', '-ResY=900', '-ForceRes', '-windowed', '"-abslog='+$log+'"')
$process = Start-Process -FilePath (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') -ArgumentList $args -PassThru -WindowStyle Hidden
if (-not $process.WaitForExit(240000)) {
    Stop-Process -Id $process.Id -Force
    throw 'La captura supero los 240 segundos.'
}
$process.Refresh()
if ($process.ExitCode -ne 0) { throw "Unreal termino con codigo $($process.ExitCode). Ver $log" }
foreach ($name in @('01_neutral.png', '02_wink_smile.png', '03_mouth_pose.png')) {
    $file = Join-Path $projectRoot "artifacts\VTuberGallery\$name"
    if (-not (Test-Path $file)) { throw "Falta la captura $name" }
    Write-Output $file
}
