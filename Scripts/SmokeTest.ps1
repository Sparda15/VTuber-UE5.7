param([Parameter(Mandatory=$true)][string]$EngineRoot)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$log = Join-Path $projectRoot 'Saved\Logs\VTuberSmoke.log'
New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
$args = @('"'+$projectRoot+'\VTuberLab.uproject"', '/Engine/Maps/Entry', '-game', '-nullrhi', '-nosound', '-unattended', '-VTuberSmokeTest', '"-abslog='+$log+'"')
$process = Start-Process -FilePath $exe -ArgumentList $args -PassThru -WindowStyle Hidden
if (-not $process.WaitForExit(180000)) {
    Stop-Process -Id $process.Id -Force
    throw 'La prueba supero los 180 segundos.'
}
$process.Refresh()
if ($process.ExitCode -ne 0 -or -not (Select-String -Path $log -SimpleMatch 'VTuberLab: smoke=PASS' -Quiet)) {
    throw "Prueba fallida; ver $log"
}
Write-Output "PASS: carga de plugins y tracking Fake. Log: $log"
