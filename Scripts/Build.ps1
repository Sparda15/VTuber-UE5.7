param([Parameter(Mandatory=$true)][string]$EngineRoot)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$version = Get-Content (Join-Path $EngineRoot 'Engine\Build\Build.version') -Raw | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 7 -or $version.PatchVersion -ne 4) {
    throw 'Este proyecto se ha validado con Unreal Engine 5.7.4.'
}
& (Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat') VTuberLabEditor Win64 Development "-Project=$projectRoot\VTuberLab.uproject" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw "La compilacion fallo: $LASTEXITCODE" }
