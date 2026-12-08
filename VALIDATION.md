# Validación — 8 de diciembre de 2026

## Compilación del proyecto

**PASS**: VTuberLabEditor / Win64 / Development, Unreal Engine 5.7.4. MSVC 14.44.35228 y Windows SDK 10.0.22621.0. Se compilaron el proyecto, los dos módulos VTuber y los ocho módulos VRM4U (41 acciones). Resultado de UnrealBuildTool: Succeeded.

## Ejecución

**PASS**: `Scripts/SmokeTest.ps1` abrió el proyecto con UnrealEditor-Cmd en modo `-game -nullrhi`, cargó los plugins, arrancó el GameMode y comprobó un frame Fake con cara válida. El log contiene `VTuberLab: smoke=PASS`; el proceso terminó automáticamente con código 0.

## Dependencias

**PASS**: 1303 archivos de dependencias coinciden con `dependencies.lock.json` mediante SHA-256. Los atributos Git conservan exactamente los bytes del proveedor.

## Límites

Estas pruebas no validan webcam real, tracking OpenSeeFace/MediaPipe, importación o renderizado de VRM, Blueprints del proyecto anterior ni empaquetado Shipping. La prueba sin RHI no valida shaders o materiales. Persisten advertencias del código original y de APIs obsoletas de VRM4U.

Los logs locales están en Saved/Logs y no se publican porque incluyen información de la máquina. Las pruebas se pueden repetir con los scripts del repositorio.
