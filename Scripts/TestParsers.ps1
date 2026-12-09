param([Parameter(Mandatory=$true)][string]$EngineRoot)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$log = Join-Path $projectRoot 'Saved\Logs\ParserTests.log'
New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
$args = @('"'+$projectRoot+'\VTuberLab.uproject"', '-unattended', '-nullrhi', '-nosound', '-nosplash',
    '"-ExecCmds=Automation RunTests VTuber.OpenSeeFace"', '"-TestExit=Automation Test Queue Empty"', '"-abslog='+$log+'"')
$process = Start-Process -FilePath (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') -ArgumentList $args -PassThru -WindowStyle Hidden
if (-not $process.WaitForExit(180000)) {
    Stop-Process -Id $process.Id -Force
    throw 'La prueba de parsers supero los 180 segundos.'
}
$process.Refresh()
$text = Get-Content $log -Raw
if ($process.ExitCode -ne 0 -or $text -notmatch 'Result=\{Success\}.*Name=\{Expressions\}' -or $text -notmatch 'Result=\{Success\}.*Name=\{InvalidAndLost\}') {
    throw "Pruebas fallidas; ver $log"
}
Write-Output 'PASS: OpenSeeFace expressions, invalid packets and loss.'
