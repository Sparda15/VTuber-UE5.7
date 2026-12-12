# Modelos de prueba 2D y 3D

Dos robots mínimos, creados con geometría básica de Unreal. No requieren descargar un personaje ni instalar Blender. Sirven para comprobar visualmente el mismo `FVTuberFaceFrame` en un personaje plano y otro con volumen.

## Abrir la galería

1. Compila VTuberLabEditor con `Scripts/Build.ps1`.
2. Abre `Content/VTuberTests/L_ExpressionGallery` en el editor.
3. Pulsa Play. La galería crea ambos robots y alterna cada tres segundos neutral, guiño/sonrisa y boca abierta/giro.

Las poses de esta demostración son sintéticas y repetibles. No abren la webcam ni prueban precisión facial.

## Assets reutilizables

- `/Game/VTuberTests/BP_TestPuppet2D`: marioneta plana, con roll en su plano y pequeños desplazamientos para yaw/pitch.
- `/Game/VTuberTests/BP_TestPuppet3D`: cabeza con volumen que usa yaw/pitch/roll.
- `/Game/VTuberTests/Materials/M_Flat` y `M_Soft`: materiales de color parametrizado.

Ambos heredan de `VTuberTestAvatar`. Arrástralos a otro nivel y conecta `CameraTrackingComponent.OnFaceFrameUpdated` a `ApplyTrackingFrame` en cada actor. Usan BlinkL/BlinkR para cerrar cada ojo, JawOpen para escalar la boca y Smile para ensancharla. Se conservan los componentes separados para que puedas inspeccionarlos y cambiar sus proporciones.

Son rigs de prueba hechos con componentes: **no son Live2D, modelos VRM ni skeletal meshes con morph targets**. Su propósito es verificar el transporte y la aplicación visual de expresiones antes de integrar un avatar completo.

## OpenSeeFace en directo

Con el tracker externo enviando paquetes binarios a `127.0.0.1:11573`, inicia el mapa con `-VTuberLive`:

```powershell
& "D:\Epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\VTuberLab.uproject" /Game/VTuberTests/L_ExpressionGallery -game -VTuberLive
```

Ambos robots reciben el evento del mismo componente CameraTracking. Unreal no abre la cámara en este modo. Detener el tracker devuelve la cara a su estado neutral.

## Reproducir capturas

```powershell
powershell -ExecutionPolicy Bypass -File Scripts/CaptureGallery.ps1 -EngineRoot "D:\Epic\UE_5.7"
```

Usa render GPU fuera de pantalla a 1600×900. Guarda `01_neutral.png`, `02_wink_smile.png` y `03_mouth_pose.png` en `artifacts/VTuberGallery`. Necesita GPU/RHI; `-nullrhi` no sirve para estas capturas. La primera ejecución puede tardar mientras compila shaders.

El script `Scripts/create_test_avatars.py` permite regenerar materiales, Blueprints y mapa dentro del editor, habilitando PythonScriptPlugin y EditorScriptingUtilities. La geometría está definida en `Source/VTuberLab/VTuberTestAvatar.cpp`.

### Iniciar ambos programas juntos en Windows

Con Python 3 y el proyecto compilado, ejecuta desde la raíz del repositorio lo siguiente, ajustando las rutas.

```powershell
python Scripts/LiveGallery.py --engine-root "D:\Epic\UE_5.7" --tracker "D:\OpenSeeFace\Binary\facetracker.exe" --camera 0
```

Añade `--check` para comprobar los archivos sin abrir la cámara. Sin esa opción el lanzador activa la cámara y envía el seguimiento a Unreal por UDP local. Cierra la ventana de juego para detener el tracker. Mantén la consola abierta mientras juegas. Si tienes varias cámaras, cambia el índice de `--camera`.
