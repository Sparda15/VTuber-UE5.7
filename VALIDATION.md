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


# Continuación OpenSeeFace — 9 de diciembre de 2026

## Compilación

PASS: VTuberLabEditor Win64 Development con Unreal Engine 5.7.4 tras los cambios del parser, suavizado y calibración.

## Parser

PASS: VTuber.OpenSeeFace.Expressions y VTuber.OpenSeeFace.InvalidAndLost. Verifican offsets del protocolo, selección del primer rostro, boca/sonrisa, parpadeos independientes, alias, límites, truncamiento, NaN, infinito y pérdida explícita de tracking. Script reproducible: Scripts/TestParsers.ps1.

## Integración UDP

PASS: Scripts/test_openseeface_udp.py envía datagramas sintéticos al receptor real en 127.0.0.1:11574; el componente verifica boca, sonrisa, parpadeos, recalibración repetida y pérdida de señal. Unreal termina con código 0. No se abrió la cámara.

## Dependencias

Los 1303 archivos de dependencias siguen coincidiendo con sus SHA-256. No se cambiaron bibliotecas externas.

## Pendiente

La precisión de las expresiones con una persona, los signos de giro en cada rig y la conexión a los morph targets del VRM requieren prueba visual. MediaPipe nativo, vocales y captura real quedan fuera de este paso.


# Galería 2D / 3D — 9 de diciembre de 2026

## Assets y compilación

PASS: compilación VTuberLabEditor con las clases de marioneta/galería. Generación de dos Blueprints, dos materiales y L_ExpressionGallery mediante Python de Unreal: 0 errores y 0 advertencias en la ejecución final.

## Render GPU

PASS: tres PNG diferentes a 1600×900, renderizados por Unreal 5.7.4 con D3D12 fuera de pantalla. Se revisaron las capturas y se ajustó el relleno del material 3D para mantener visibles las zonas en sombra. Poses: neutral, guiño/sonrisa y apertura de boca/giro. Copias de referencia en Docs/Images.

Las imágenes usan FVTuberFaceFrame sintéticos, no seguimiento de webcam. La entrada OpenSeeFace en directo queda conectada a ambos actores pero no se ha probado visualmente con una persona. Los modelos no validan importación VRM, huesos ni morph targets; animan componentes geométricos.
